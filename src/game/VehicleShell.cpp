// =============================================================================
//  VehicleShell.cpp - see VehicleShell.h.
// =============================================================================
#include "VehicleShell.h"
#include "PanelKit.h"
#include "../render/MeshOrient.h"
#include <algorithm>
#include <chrono>

namespace pm {

Material shellMaterial(ShellLook look) {
    Material m;
    switch (look) {
    case ShellLook::Paint: m.roughness = 0.30f; m.reflectance = 0.52f; break;
    case ShellLook::Trim: m.roughness = 0.62f; break;
    case ShellLook::Metal: m.roughness = 0.42f; m.metallic = 0.75f; break;
    case ShellLook::Glass: m.roughness = 0.10f; m.reflectance = 0.65f; break;
    case ShellLook::Rubber: m.roughness = 0.88f; break;
    case ShellLook::Lens: m.roughness = 0.14f; m.reflectance = 0.6f; break;
    case ShellLook::Cloth: m.roughness = 0.90f; break;
    case ShellLook::Count: break;
    }
    return m;
}

int VehicleShell::slot(const std::string& name) const {
    for (size_t i = 0; i < m_slots.size(); ++i) if (m_slots[i].name == name) return (int)i;
    return -1;
}

void VehicleShell::build(const VehicleDef& d, const Vec3& paint) {
    release();
    m_def = d;
    m_paint = paint;
    m_slots = vehicleSlots(d);
    m_place.assign(m_slots.size(), Place());
    m_pieces.clear();
    m_coats.clear();
    m_bound = false;
    m_poseMs = m_worst = 0.0f;
    m_away.assign(m_slots.size(), 0);
    m_scratch.assign(m_slots.size(), {});
    for (size_t i = 0; i < m_slots.size(); ++i) {
        const VehicleSlot& s = m_slots[i];
        Place& p = m_place[i];
        p.origin = d.toBody(s.origin);
        p.wp = p.origin;
        if (s.part >= 0) p.parent = d.parts[(size_t)s.part].parent;
        else {
            // A wheel goes with the axle beam between it and its twin, if it is on one.
            p.parent = 0;
            for (size_t k = 0; k < d.parts.size(); ++k)
                if (d.parts[k].kind == PartKind::Axle && std::fabs(d.parts[k].center.z - s.origin.z) < 0.2f) p.parent = (int)k;
        }
        addPlain((int)i);
    }
}

void VehicleShell::addPlain(int slot) {
    const VehicleSlot& s = m_slots[(size_t)slot];
    for (PanelMesh& m : s.part >= 0 ? plainPart(m_def, s.part, m_paint) : plainWheel(m_def, s.wheel)) {
        ShellPiece p;
        p.slot = slot;
        p.mesh = std::move(m.mesh);
        if (s.part >= 0) for (SimpleVertex& v : p.mesh.verts) v.pos = m_def.toBody(v.pos);
        p.look = m.look;
        p.material = shellMaterial(m.look);
        wear(p);
        m_pieces.push_back(std::move(p));
        bindPiece(m_pieces.back());
    }
}

void VehicleShell::wear(ShellPiece& p) const {
    if (p.look == ShellLook::Count) return;
    const Coat* on = nullptr;
    for (const Coat& c : m_coats) if (c.look == p.look && (c.slot == p.slot || (c.slot < 0 && !on))) on = &c;
    if (!on) return;
    p.material = on->c.material;
    p.surface = on->c.surface;
    const float k = on->c.uv / p.uv;
    p.uv = on->c.uv;
    for (SimpleVertex& v : p.mesh.verts) { v.uv[0] *= k; v.uv[1] *= k; }
    for (SimpleVertex& v : p.shut) { v.uv[0] *= k; v.uv[1] *= k; }
    for (SimpleVertex& v : p.now) { v.uv[0] *= k; v.uv[1] *= k; }
}

void VehicleShell::coat(ShellLook look, const ShellCoat& c, int slot) {
    if (look == ShellLook::Count || c.uv <= 0.0f) return;
    m_coats.erase(std::remove_if(m_coats.begin(), m_coats.end(), [&](const Coat& o) { return o.look == look && o.slot == slot; }), m_coats.end());
    m_coats.push_back({ slot, look, c });
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        wear(m_pieces[i]);
        if (i < m_stale.size()) m_stale[i] = 1;
    }
}

bool VehicleShell::put(const std::string& name, const std::vector<ShellModel>& model) {
    const int i = slot(name);
    if (i < 0) return false;
    // The pieces shift along: what is on the GPU goes, and comes back on the
    // next upload.
    release();
    m_pieces.erase(std::remove_if(m_pieces.begin(), m_pieces.end(), [i](const ShellPiece& p) { return p.slot == i; }), m_pieces.end());
    liftScratches();
    if (model.empty()) { addPlain(i); return true; }
    const VehicleSlot& s = m_slots[(size_t)i];
    for (const ShellModel& m : model) {
        ShellPiece p;
        p.slot = i;
        p.model = true;
        p.look = m.look;
        p.mesh = m.mesh;
        p.material = m.material;
        p.surface = m.surface;
        if (s.part >= 0) for (SimpleVertex& v : p.mesh.verts) {
            v.pos = m_def.toBody(s.origin + rotate(s.rot, v.pos));
            v.nrm = rotate(s.rot, v.nrm);
        }
        if (m.painted) for (SimpleVertex& v : p.mesh.verts) v.col = v.col * m_paint;
        orientToNormals(p.mesh.verts.data(), p.mesh.verts.size(), p.mesh.idx.data(), p.mesh.idx.size());
        // Its own tangents may be missing, or another tool's idea of green.
        uvTangents(p.mesh);
        wear(p);
        m_pieces.push_back(std::move(p));
        bindPiece(m_pieces.back());
    }
    m_place[(size_t)i].bent = 0.0f;       // a new one is as coarse as it came
    return true;
}

// --------------------------------------------------------------- lattice ---
void VehicleShell::bind(const SoftBody& b, const CarLattice& lat, const std::vector<Vec3>& rest) {
    m_bound = false;
    if (lat.groupOfPart.size() != m_def.parts.size()) return;
    buildSkinRig(b, rest, m_rig);
    for (size_t i = 0; i < m_slots.size(); ++i) {
        Place& p = m_place[i];
        p.nodes.clear();
        p.carrier = -1;
        const VehicleSlot& s = m_slots[i];
        if (s.wheel >= 0) {
            p.hub[0] = lat.hubIn[s.wheel];
            p.hub[1] = lat.hubOut[s.wheel];
            continue;
        }
        // Its own nodes, or those of the nearest thing it is on that has any.
        // Glass has a group and no nodes: its triangles hang on its frame's.
        for (int k = s.part; k >= 0 && p.nodes.empty(); k = m_def.parts[(size_t)k].parent) {
            p.nodes = skinNodes(b, { lat.groupOfPart[(size_t)k] });
            p.carrier = p.nodes.empty() ? -1 : k;
        }
    }
    m_bound = true;
    for (ShellPiece& p : m_pieces) bindPiece(p);
}

void VehicleShell::bindPiece(ShellPiece& p) {
    p.binds.clear();
    p.now.clear();
    p.crease.clear();
    p.built = p.mesh.verts.size();
    p.whole.clear();
    if (p.over >= 0) return;
    if (!m_bound || m_place[(size_t)p.slot].nodes.empty()) return;
    p.binds.reserve(p.mesh.verts.size());
    for (const SimpleVertex& v : p.mesh.verts) p.binds.push_back(bindVertex(m_rig, m_place[(size_t)p.slot].nodes, v.pos));
    if (sheet(p)) for (const SimpleVertex& v : p.mesh.verts) p.crease.push_back(skinCrease(v.pos));
    surfaceNormals(p.mesh.verts, p.mesh.idx, p.flat);
    findUnder(p);
}

void VehicleShell::torn(const SoftBody& b, const std::vector<int>* home) {
    if (!m_bound) return;
    dropTorn(b, m_rig, home);
    for (size_t i = 0; i < m_place.size(); ++i) m_away[i] = home && !m_place[i].nodes.empty() && (*home)[(size_t)m_place[i].nodes[0]] != 0;
}

void VehicleShell::mended(const SoftBody& b) {
    if (!m_bound) return;
    const std::vector<Vec3> rest = m_rig.rest;
    buildSkinRig(b, rest, m_rig);
    for (Place& p : m_place) p.bent = 0.0f;
    std::fill(m_away.begin(), m_away.end(), (uint8_t)0);
}

void VehicleShell::light(int slot, float glow, float left) {
    m_place[(size_t)slot].glow = glow;
    m_place[(size_t)slot].left = left;
}

void VehicleShell::crack(int slot, const Vec3* from) {
    if (!from && std::none_of(m_pieces.begin(), m_pieces.end(), [slot](const ShellPiece& p) { return p.slot == slot && p.crack; })) return;
    liftScratches();
    const size_t before = m_pieces.size();
    m_pieces.erase(std::remove_if(m_pieces.begin(), m_pieces.end(), [slot](const ShellPiece& p) { return p.slot == slot && p.crack; }), m_pieces.end());
    release();
    if (!from) return;
    for (size_t i = 0; i < before && i < m_pieces.size(); ++i) {
        if (m_pieces[i].slot != slot || m_pieces[i].look != ShellLook::Glass) continue;
        ShellPiece p;
        p.slot = slot;
        p.crack = true;
        p.mesh = crackPane(m_pieces[i].mesh, *from, 1u + (uint32_t)slot);
        if (p.mesh.idx.empty()) continue;
        p.material = shellMaterial(ShellLook::Glass);
        p.material.roughness = 0.45f;     // broken edges, not a mirror
        bindPiece(p);
        m_pieces.push_back(std::move(p));
    }
}

static constexpr float kSeen = 0.0004f;     // gone less than this, nobody sees it

void VehicleShell::pose(const std::vector<Vec3>& x, bool live) {
    if (!m_bound || x.size() != m_rig.rest.size()) return;
    const auto t0 = std::chrono::high_resolution_clock::now();
    updateSkinRig(m_rig, x);
    fold(live ? 1 : 1 << 30);
    // Most of a crumpling car is not: what has gone less than can be seen since
    // it was last worked out stays as it is.
    std::vector<float> gone(x.size(), 1.0f);
    if (m_was.size() == x.size()) for (size_t i = 0; i < x.size(); ++i) {
        const Quat &a = m_rig.q[i], &b = m_wasQ[i];
        gone[i] = length(x[i] - m_was[i]) + 1.2f * std::sqrt(std::max(0.0f, 1.0f - sq(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)));
    }
    m_was = x;
    m_wasQ = m_rig.q;
    for (Place& p : m_place) {
        float most = 0.0f;
        for (int n : p.nodes) most = std::max(most, gone[(size_t)n]);
        p.drift += most;
        p.step = most;
    }
    // What is kept under a cover is worked out anew when the cover moves.
    bool front = false;
    auto inFront = [&](size_t i) {
        if (m_slots[i].part < 0) return false;
        const PartKind k = m_def.parts[(size_t)m_slots[i].part].kind;
        return k == PartKind::Hood || k == PartKind::BumperFront || k == PartKind::FrontEnd || k == PartKind::Engine || k == PartKind::Radiator || k == PartKind::Battery || k == PartKind::Gearbox;
    };
    for (size_t i = 0; i < m_place.size(); ++i) front |= m_place[i].drift >= kSeen && inFront(i);
    if (front) for (size_t i = 0; i < m_place.size(); ++i) if (inFront(i)) m_place[i].drift = 1.0f;
    // What is inside is half hidden, and every other frame will do for it: half
    // of it in one and half in the next.
    ++m_turn;
    for (size_t i = 0; i < m_place.size(); ++i) {
        const PartKind k = m_slots[i].part < 0 ? PartKind::Count : m_def.parts[(size_t)m_slots[i].part].kind;
        const bool inside = k == PartKind::Frame || (k >= PartKind::Engine && k <= PartKind::FuelTank) || k == PartKind::Seat || k == PartKind::SteerWheel;
        // Live, so will it for a panel that has gone less than a centimetre, but
        // for the nose: a bonnet and what is under it go together.
        m_place[i].waits = ((unsigned)i + m_turn) % 2 && m_place[i].step < (inside ? 0.2f : live && !inFront(i) ? 0.01f : 0.0f);
    }
    auto still = [&](const ShellPiece& p) { return !p.now.empty() && (m_place[(size_t)p.slot].waits || m_place[(size_t)p.slot].drift < kSeen); };
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        ShellPiece& p = m_pieces[i];
        if (p.binds.empty() || !visible((int)i) || still(p)) continue;
        skinMesh(p.mesh.verts, p.mesh.idx, p.binds, p.flat, m_rig, p.now, p.crease.empty() ? nullptr : &p.crease);
        if (i < m_stale.size()) m_stale[i] = 1;
    }
    if (m_worst > 0.08f && front) keepUnder();
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        if (m_pieces[i].over < 0 || !visible((int)i) || still(m_pieces[i])) continue;
        layScratch(m_pieces[i]);
        if (i < m_stale.size()) m_stale[i] = 1;
    }
    for (Place& p : m_place) if (p.drift >= kSeen && !p.waits) p.drift = 0.0f;
    for (Place& p : m_place) {
        if (p.placed || p.hub[0] < 0 || p.hub[1] < 0) continue;
        const Vec3 &a0 = m_rig.rest[(size_t)p.hub[0]], &b0 = m_rig.rest[(size_t)p.hub[1]], &a = x[(size_t)p.hub[0]], &b = x[(size_t)p.hub[1]];
        // Two nodes give the axle's line; how far it has rolled about that,
        // the hub's surroundings do.
        const Quat& hub = m_rig.q[(size_t)p.hub[0]];
        p.wq = normalize(fromTo(rotate(hub, normalizeSafe(b0 - a0, Vec3(1, 0, 0))), normalizeSafe(b - a, Vec3(1, 0, 0))) * hub);
        p.wp = (a + b) * 0.5f + rotate(p.wq, p.origin - (a0 + b0) * 0.5f);
    }
    m_poseMs = std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
}

// --------------------------------------------------------------- damage ---
bool VehicleShell::sheet(const ShellPiece& p) const {
    const VehicleSlot& s = m_slots[(size_t)p.slot];
    if (s.part < 0 || p.crack || p.over >= 0) return false;
    switch (m_def.parts[(size_t)s.part].kind) {
    case PartKind::FrontEnd: case PartKind::Cabin: case PartKind::RearEnd: case PartKind::CargoBox: case PartKind::FlatBed: case PartKind::Tank:
    case PartKind::Hood: case PartKind::Trunk: case PartKind::Tailgate: case PartKind::Door: case PartKind::SlideDoor: case PartKind::RollDoor:
    case PartKind::BumperFront: case PartKind::BumperRear: case PartKind::Fender: case PartKind::SideSkirt: case PartKind::Spoiler: return true;
    default: return false;
    }
}

static constexpr float kFrom = 0.15f;     // bent less than this it is as smooth as it was

float VehicleShell::bentOf(int slot) const {
    float all = 0.0f;
    for (int n : m_place[(size_t)slot].nodes) all += std::max(0.0f, m_rig.bent[(size_t)n] - 0.5f * kFrom);
    return all;
}

// A plain panel has a vertex every hand's breadth or three, which will do until
// it is crumpled. Then it gets as many as a crease needs, where it is.
void VehicleShell::fold(int most) {
    float worst = 0.0f;
    for (float b : m_rig.bent) worst = std::max(worst, b);
    m_worst = worst;
    if (worst < kFrom) return;
    std::vector<uint8_t> again(m_place.size(), 0);
    std::vector<std::pair<float, int>> want;
    for (size_t i = 0; i < m_place.size(); ++i) {
        const float all = bentOf((int)i);
        if (all >= 1.1f * m_place[i].bent + 0.05f) want.push_back({ all - m_place[i].bent, (int)i });
    }
    std::sort(want.begin(), want.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (size_t i = 0; i < want.size() && (int)i < most; ++i) {
        const int s = want[i].second;
        m_place[(size_t)s].bent = bentOf(s);
        again[(size_t)s] = 1;
    }
    for (ShellPiece& p : m_pieces) {
        // A rolling door's slats are worked out from it as it was shut.
        // Nor is a rail inside looked at that closely.
        if (p.crease.empty() || !again[(size_t)p.slot] || p.look == ShellLook::Metal || p.mesh.idx.size() > 60000 || m_def.parts[(size_t)m_slots[(size_t)p.slot].part].kind == PartKind::RollDoor) continue;
        const size_t had = p.mesh.verts.size();
        std::vector<float> bent(had);
        float sharp = 0.0f;
        for (size_t i = 0; i < had; ++i) sharp = std::max(sharp, bent[i] = skinBent(p.binds[i], m_rig));
        if (sharp < kFrom) continue;
        if (p.whole.empty()) p.whole = p.mesh.idx;
        // The big smooth panels are what is looked at.
        const PartKind k = m_def.parts[(size_t)m_slots[(size_t)p.slot].part].kind;
        const bool panel = k == PartKind::Hood || k == PartKind::Trunk || k == PartKind::Tailgate || k == PartKind::Door || k == PartKind::Fender;
        refineMesh(p.mesh, panel ? 0.085f : 0.14f, &bent, kFrom);
        if (p.mesh.verts.size() == had) continue;
        for (size_t i = had; i < p.mesh.verts.size(); ++i) {
            p.binds.push_back(bindVertex(m_rig, m_place[(size_t)p.slot].nodes, p.mesh.verts[i].pos));
            p.crease.push_back(skinCrease(p.mesh.verts[i].pos));
        }
        surfaceNormals(p.mesh.verts, p.mesh.idx, p.flat);
        findUnder(p);
        p.now.clear();
        m_place[(size_t)p.slot].scratched = true;
    }
}

void VehicleShell::rest() {
    std::vector<int> again;
    for (ShellPiece& p : m_pieces) {
        if (p.whole.empty() || bentOf(p.slot) > 0.999f * m_place[(size_t)p.slot].bent) continue;
        p.mesh.idx.swap(p.whole);
        p.whole.clear();
        p.mesh.verts.resize(p.built);
        p.binds.resize(p.built);
        p.crease.resize(p.built);
        surfaceNormals(p.mesh.verts, p.mesh.idx, p.flat);
        findUnder(p);
        p.now.clear();
        again.push_back(p.slot);
    }
    bool behind = !again.empty();
    for (const Place& p : m_place) behind |= p.drift > 0.0f && !p.nodes.empty();
    if (!behind || m_was.empty()) return;
    for (int i : again) m_place[(size_t)i].bent = 0.0f;
    for (ShellPiece& p : m_pieces) p.now.clear();
    if (!again.empty()) { liftScratches(); release(); }
    pose(std::vector<Vec3>(m_was));
    for (Place& p : m_place) p.drift = 0.0f;
}

// The lattice's engine may go up through its bonnet and its radiator out over
// its bumper: they are held by beams that do not touch. It is not to be seen,
// so what is inside is squeezed in under what covers it.
// Which of a front end is inside goes by where it was as built, not by what it
// is made of: a model is as good as a plain one.
void VehicleShell::findUnder(ShellPiece& p) const {
    p.under.clear();
    const int part = m_slots[(size_t)p.slot].part, hood = m_def.firstOf(PartKind::Hood);
    if (part < 0 || m_def.parts[(size_t)part].kind != PartKind::FrontEnd) return;
    const PartDef& f = m_def.parts[(size_t)part];
    const float zFace = m_def.toBody(f.center).z + f.half.z - 0.09f;
    for (const SimpleVertex& v : p.mesh.verts) {
        uint8_t u = v.pos.z < zFace ? 2 : 0;
        if (hood >= 0) {
            const PartDef& h = m_def.parts[(size_t)hood];
            if (rotate(conjugate(h.rot), v.pos - m_def.toBody(h.center)).y < h.half.y - 0.005f && std::fabs(v.pos.x) < h.half.x - 0.04f) u |= 1;
        }
        p.under.push_back(u);
    }
}

void VehicleShell::keepUnder() {
    static constexpr float kCell = 0.05f, kPer = 1.0f / kCell;
    constexpr int kMany = 52;
    // Which cell, -1 for before the first: a call to floor() costs more than
    // all the rest here.
    auto cell = [](float d) { return (int)(std::max(d * kPer, -1.0f) + 1.0f) - 1; };
    // The nose first: what it pushes back may come under a lower bit of bonnet.
    for (int nose = 1; nose >= 0; --nose) {
        // Up under the bonnet, x and z across; or ahead behind the nose, x and y.
        auto split = [nose](const Vec3& p, float& u, float& v) { u = p.x; v = nose ? p.y : p.z; return nose ? p.z : p.y; };
        float lid[kMany][kMany];
        for (auto& r : lid) for (float& h : r) h = 1.0e9f;
        Vec3 mid;
        int seen = 0;
        auto covers = [&](const ShellPiece& p) {
            if (p.crease.empty() || p.now.empty() || m_away[(size_t)p.slot] || m_place[(size_t)p.slot].hidden) return false;
            const PartKind k = m_def.parts[(size_t)m_slots[(size_t)p.slot].part].kind;
            return nose ? k == PartKind::BumperFront || k == PartKind::FrontEnd : k == PartKind::Hood;
        };
        for (const ShellPiece& p : m_pieces) if (covers(p)) for (const SimpleVertex& v : p.now) { mid += v.pos; ++seen; }
        if (!seen) continue;
        mid = mid / (float)seen;
        float mu, mv;
        split(mid, mu, mv);
        const float u0 = mu - 0.5f * kCell * kMany, v0 = mv - 0.5f * kCell * kMany;
        for (const ShellPiece& p : m_pieces) {
            if (!covers(p)) continue;
            for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) {
                if (nose && !p.under.empty() && (p.under[p.mesh.idx[t]] & 2)) continue;
                // Its outer face will do; a model may have no other.
                const Vec3& face = p.mesh.verts[p.mesh.idx[t]].nrm;
                if ((nose ? face.z : face.y) < 0.1f) continue;
                P2 q[3];
                float h[3];
                for (int k = 0; k < 3; ++k) {
                    h[k] = split(p.now[p.mesh.idx[t + (size_t)k]].pos, q[k].u, q[k].v);
                    // Its corners count even if it is on edge and has no middle.
                    const int i = cell(q[k].u - u0), j = cell(q[k].v - v0);
                    if (i >= 0 && j >= 0 && i < kMany && j < kMany) lid[i][j] = std::min(lid[i][j], h[k]);
                }
                const float area = (q[1].u - q[0].u) * (q[2].v - q[0].v) - (q[1].v - q[0].v) * (q[2].u - q[0].u);
                if (std::fabs(area) < 1.0e-5f) continue;           // edge on
                const float ulo = std::min({ q[0].u, q[1].u, q[2].u }), uhi = std::max({ q[0].u, q[1].u, q[2].u });
                const float vlo = std::min({ q[0].v, q[1].v, q[2].v }), vhi = std::max({ q[0].v, q[1].v, q[2].v });
                // The cells with their middles in it; b and c are how much of
                // its second and third corner is there.
                const int i0 = cell(ulo - u0 - 0.5f * kCell) + 1, i1 = std::min(kMany - 1, cell(uhi - u0 - 0.5f * kCell));
                const int j0 = cell(vlo - v0 - 0.5f * kCell) + 1, j1 = std::min(kMany - 1, cell(vhi - v0 - 0.5f * kCell));
                const float inv = 1.0f / area, bu = (q[2].v - q[0].v) * inv, bv = -(q[2].u - q[0].u) * inv, cu = -(q[1].v - q[0].v) * inv, cv = (q[1].u - q[0].u) * inv;
                for (int i = i0; i <= i1; ++i)
                    for (int j = j0; j <= j1; ++j) {
                        const float u = u0 + ((float)i + 0.5f) * kCell - q[0].u, v = v0 + ((float)j + 0.5f) * kCell - q[0].v;
                        const float b = u * bu + v * bv, c = u * cu + v * cv;
                        if (b < -0.05f || c < -0.05f || b + c > 1.05f) continue;
                        lid[i][j] = std::min(lid[i][j], h[0] + (h[1] - h[0]) * b + (h[2] - h[0]) * c);
                    }
            }
        }
        float lowest = 1.0e9f;
        for (auto& r : lid) for (float h : r) lowest = std::min(lowest, h);
        lowest -= 0.024f;
        // The lowest of each cell and those round it.
        float mid1[kMany][kMany], top[kMany][kMany];
        for (int i = 0; i < kMany; ++i) for (int j = 0; j < kMany; ++j) mid1[i][j] = std::min(lid[i][j], std::min(lid[std::max(i - 1, 0)][j], lid[std::min(i + 1, kMany - 1)][j]));
        for (int i = 0; i < kMany; ++i) {
            top[i][0] = top[i][kMany - 1] = 1.0e9f;
            for (int j = 1; j + 1 < kMany; ++j) top[i][j] = std::min(mid1[i][j], std::min(mid1[i][j - 1], mid1[i][j + 1])) - 0.024f;
        }
        auto over = [&](float u, float v, float h) {
            const int i = cell(u - u0), j = cell(v - v0);
            if (i < 0 || j < 0 || i >= kMany || j >= kMany) return 0.0f;
            // Half a metre out it is not a matter of squeezing.
            const float out = h - top[i][j];
            return out < 0.5f ? out : 0.0f;
        };
        for (ShellPiece& p : m_pieces) {
            const int part = m_slots[(size_t)p.slot].part;
            if (part < 0 || p.over >= 0 || p.now.empty() || m_away[(size_t)p.slot]) continue;
            const PartKind k = m_def.parts[(size_t)part].kind;
            const bool frame = k == PartKind::FrontEnd;
            if (k != PartKind::Engine && k != PartKind::Radiator && k != PartKind::Battery && k != PartKind::Gearbox && !frame) continue;
            for (size_t n = 0; n < p.now.size(); ++n) {
                SimpleVertex& x = p.now[n];
                if (frame && !(p.under[n] & (nose ? 2 : 1))) continue;
                float u, v;
                float& h = nose ? x.pos.z : x.pos.y;
                if (h < lowest) continue;
                split(x.pos, u, v);
                const float out = over(u, v, h);
                if (out > 0.0f) h -= out;
            }
            // A big flat of it has its corners in and its middle out.
            const std::vector<uint32_t>& t = p.mesh.idx;
            for (size_t q = 0; q + 2 < t.size(); q += 3) {
                if (frame && !(p.under[t[q]] & p.under[t[q + 1]] & p.under[t[q + 2]] & (nose ? 2 : 1))) continue;
                Vec3 &a = p.now[t[q]].pos, &b = p.now[t[q + 1]].pos, &c = p.now[t[q + 2]].pos;
                if ((nose ? std::max({ a.z, b.z, c.z }) : std::max({ a.y, b.y, c.y })) < lowest) continue;
                const float big = std::max({ lengthSq(b - a), lengthSq(c - b), lengthSq(a - c) });
                if (big < sq(2.0f * kCell)) continue;
                const int n = std::min((int)(std::sqrt(big) * 0.6f * kPer) + 1, 9);
                float most = 0.0f;
                for (int i = 0; i <= n; ++i) for (int j = 0; i + j <= n; ++j) {
                    const Vec3 x = a + (b - a) * ((float)i / (float)n) + (c - a) * ((float)j / (float)n);
                    float u, v;
                    const float h = split(x, u, v);
                    if (h >= lowest) most = std::max(most, over(u, v, h));
                }
                if (most > 0.0f) for (Vec3* x : { &a, &b, &c }) (nose ? x->z : x->y) -= most;
            }
        }
    }
}

namespace {
constexpr float kLane = 0.009f, kStep = 0.03f;       // a streak's breadth, and a piece of its length

float axisOf(const Vec3& p, int a) { return a == 0 ? p.x : a == 1 ? p.y : p.z; }
// The two axes across a side, the one the streaks run along first.
void sideAxes(int side, int runs, int& along, int& across) {
    const int n = side / 2;
    along = (n + 1 + runs) % 3;
    across = (n + 2 - runs) % 3;
}
float laneChance(int a, int b) {
    uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return (float)(h & 0xffffu) / 65536.0f;
}
// The nearest point of a triangle, as shares of its corners.
Vec3 nearestShare(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a;
    const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) return Vec3(1, 0, 0);
    const Vec3 bp = p - b;
    const float d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) return Vec3(0, 1, 0);
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) { const float t = d1 / (d1 - d3); return Vec3(1 - t, t, 0); }
    const Vec3 cp = p - c;
    const float d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) return Vec3(0, 0, 1);
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) { const float t = d2 / (d2 - d6); return Vec3(1 - t, 0, t); }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { const float t = (d4 - d3) / ((d4 - d3) + (d5 - d6)); return Vec3(0, 1 - t, t); }
    const float k = 1.0f / std::max(va + vb + vc, 1.0e-12f);
    return Vec3(1 - (vb + vc) * k, vb * k, vc * k);
}
}

bool VehicleShell::scratch(const Vec3& at, const Vec3& along, float width, float press, int node) {
    const float len = length(along);
    if (len < 1.0e-4f || press <= 0.0f) return false;
    float best = 0.20f;                   // further off it is something else that was touched
    const ShellPiece* hit = nullptr;
    size_t tri = 0;
    Vec3 share;
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        const ShellPiece& p = m_pieces[i];
        if (!sheet(p) || !visible((int)i)) continue;
        if (node >= 0) { const std::vector<int>& n = m_place[(size_t)p.slot].nodes; if (std::find(n.begin(), n.end(), node) == n.end()) continue; }
        const std::vector<SimpleVertex>& v = verts((int)i);
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) {
            const Vec3 &a = v[p.mesh.idx[t]].pos, &b = v[p.mesh.idx[t + 1]].pos, &c = v[p.mesh.idx[t + 2]].pos;
            if (lengthSq(a - at) > sq(best + std::sqrt(std::max(lengthSq(b - a), lengthSq(c - a))))) continue;
            // A sheet's inside is as near as its outside.
            if (dot(v[p.mesh.idx[t]].nrm, a) < 0.0f) continue;
            const Vec3 s = nearestShare(at, a, b, c);
            const float d = length(a * s.x + b * s.y + c * s.z - at);
            if (d < best) { best = d; hit = &p; tri = t; share = s; }
        }
    }
    if (!hit) return false;
    // The place and the way, on the car as built.
    const std::vector<SimpleVertex>&v0 = hit->mesh.verts, &v = hit->now.empty() ? hit->mesh.verts : hit->now;
    const uint32_t *k = &hit->mesh.idx[tri];
    const Vec3 E = v0[k[1]].pos - v0[k[0]].pos, F = v0[k[2]].pos - v0[k[0]].pos, e = v[k[1]].pos - v[k[0]].pos, f = v[k[2]].pos - v[k[0]].pos;
    const Vec3 mid = v0[k[0]].pos * share.x + v0[k[1]].pos * share.y + v0[k[2]].pos * share.z, d = along / len;
    const Vec3 n = normalizeSafe(v0[k[0]].nrm * share.x + v0[k[1]].nrm * share.y + v0[k[2]].nrm * share.z, Vec3(0, 1, 0));
    const float ee = dot(e, e), ef = dot(e, f), ff = dot(f, f), det = ee * ff - ef * ef;
    Vec3 way = d;
    if (det > 1.0e-10f) way = E * ((dot(d, e) * ff - dot(d, f) * ef) / det) + F * ((dot(d, f) * ee - dot(d, e) * ef) / det);
    way = normalizeSafe(way, d);
    auto& cells = m_scratch[(size_t)hit->slot];
    for (int a = 0; a < 3; ++a) {
        if (std::fabs(axisOf(n, a)) < 0.45f || cells.size() > 12000) continue;
        const int side = 2 * a + (axisOf(n, a) < 0.0f);
        int run, cross_;
        sideAxes(side, 0, run, cross_);
        const int runs = std::fabs(axisOf(way, run)) < std::fabs(axisOf(way, cross_));
        sideAxes(side, runs, run, cross_);
        const float slant = axisOf(way, cross_) / (std::fabs(axisOf(way, run)) > 1.0e-3f ? axisOf(way, run) : 1.0f);
        const float c0 = axisOf(mid, run), w0 = axisOf(mid, cross_), half = 0.5f * clampf(1.3f * len, 0.12f, 1.8f);
        for (int i = (int)std::floor((c0 - half) / kStep); (float)i * kStep < c0 + half; ++i) {
            const float w = w0 + slant * (((float)i + 0.5f) * kStep - c0);
            for (int j = (int)std::floor((w - 0.5f * width) / kLane); (float)j * kLane < w + 0.5f * width; ++j) {
                const float off = (((float)j + 0.5f) * kLane - w) / (0.5f * width);
                // Each streak starts and ends where its own grain does.
                const float end = (half - std::fabs(((float)i + 0.5f) * kStep - c0)) / half + 0.5f * laneChance(j, 31) - 0.25f;
                const float deep = press * (1.0f - 0.6f * sq(clampf(off, -1.0f, 1.0f))) * saturate(end / 0.55f);
                if (deep < 0.02f) continue;
                Scratch& s = cells[{ side, runs, j, i }];
                s.press = std::min(std::max(s.press, deep) + 0.03f * deep, 1.0f);
                s.level = axisOf(mid, a);
            }
        }
    }
    m_place[(size_t)hit->slot].scratched = true;
    return true;
}

void VehicleShell::polish() {
    for (auto& s : m_scratch) s.clear();
    liftScratches();
    release();
}

void VehicleShell::layScratch(ShellPiece& p) const {
    const std::vector<SimpleVertex>& v = verts(p.over);
    p.now = p.mesh.verts;
    for (size_t i = 0; i < p.now.size(); ++i) {
        const SimpleVertex &a = v[p.on[3 * i]], &b = v[p.on[3 * i + 1]], &c = v[p.on[3 * i + 2]];
        const Vec3& s = p.share[i];
        p.now[i].nrm = normalizeSafe(a.nrm * s.x + b.nrm * s.y + c.nrm * s.z, a.nrm);
        p.now[i].pos = a.pos * s.x + b.pos * s.y + c.pos * s.z + p.now[i].nrm * 0.0015f;
    }
}

// Their pieces taken away, to be made again: what they lie on is changing places.
void VehicleShell::liftScratches() {
    m_pieces.erase(std::remove_if(m_pieces.begin(), m_pieces.end(), [](const ShellPiece& p) { return p.over >= 0; }), m_pieces.end());
    for (size_t i = 0; i < m_place.size(); ++i) m_place[i].scratched = !m_scratch[i].empty();
}

void VehicleShell::layScratches(int most) {
    for (size_t i = 0; i < m_place.size() && most > 0; ++i) {
        if (!m_place[i].scratched) continue;
        m_place[i].scratched = false;
        if (m_scratch[i].empty()) continue;
        makeScratches((int)i);
        --most;
    }
}

void VehicleShell::makeScratches(int slot) {
    const size_t count = m_pieces.size();
    for (size_t base = 0; base < count; ++base) {
        if (!sheet(m_pieces[base]) || m_pieces[base].slot != slot) continue;
        size_t at = 0;
        while (at < m_pieces.size() && m_pieces[at].over != (int)base) ++at;
        const auto& cells = m_scratch[(size_t)m_pieces[base].slot];
        // Which sides, and which ways along them, have any.
        bool any[6][2] = {};
        for (const auto& c : cells) any[c.first[0]][c.first[1]] = true;
        if (at == m_pieces.size()) {
            ShellPiece p;
            p.slot = m_pieces[base].slot;
            p.over = (int)base;
            p.material = shellMaterial(ShellLook::Metal);
            p.material.roughness = 0.55f;
            p.material.metallic = 0.35f;
            m_pieces.push_back(std::move(p));
        }
        const SimpleMeshData& m = m_pieces[base].mesh;
        ShellPiece& p = m_pieces[at];
        p.mesh.verts.clear(); p.mesh.idx.clear(); p.on.clear(); p.share.clear();
        for (size_t t = 0; t + 2 < m.idx.size() && !cells.empty(); t += 3) {
            const uint32_t* k = &m.idx[t];
            const Vec3 &a = m.verts[k[0]].pos, &b = m.verts[k[1]].pos, &c = m.verts[k[2]].pos;
            const Vec3 n = normalizeSafe(m.verts[k[0]].nrm + m.verts[k[1]].nrm + m.verts[k[2]].nrm, Vec3(0, 1, 0));
            for (int side = 0; side < 6; ++side) {
                if (axisOf(n, side / 2) * (side & 1 ? -1.0f : 1.0f) < 0.5f) continue;
                for (int runs = 0; runs < 2; ++runs) {
                    if (!any[side][runs]) continue;
                    int run, cross_;
                    sideAxes(side, runs, run, cross_);
                    Poly tri = { { axisOf(a, run), axisOf(a, cross_) }, { axisOf(b, run), axisOf(b, cross_) }, { axisOf(c, run), axisOf(c, cross_) } };
                    const P2 o = tri[0], e = { tri[1].u - o.u, tri[1].v - o.v }, f = { tri[2].u - o.u, tri[2].v - o.v };
                    const float det = e.u * f.v - e.v * f.u;
                    if (std::fabs(det) < 1.0e-8f) continue;
                    if (det < 0.0f) std::swap(tri[1], tri[2]);
                    const float level = (axisOf(a, side / 2) + axisOf(b, side / 2) + axisOf(c, side / 2)) / 3.0f;
                    const float ulo = std::min({ tri[0].u, tri[1].u, tri[2].u }), uhi = std::max({ tri[0].u, tri[1].u, tri[2].u });
                    const float vlo = std::min({ tri[0].v, tri[1].v, tri[2].v }), vhi = std::max({ tri[0].v, tri[1].v, tri[2].v });
                    const int i0 = (int)std::floor(ulo / kStep), i1 = (int)std::floor(uhi / kStep);
                    for (int j = (int)std::floor(vlo / kLane); (float)j * kLane < vhi; ++j) {
                        // How deep in it, 0: not at all, 1: the primer, 2: the metal.
                        auto depth = [&](int i) {
                            const auto s = cells.find({ side, runs, j, i });
                            if (s == cells.end() || std::fabs(s->second.level - level) > 0.10f) return 0;
                            // Streaks as long as a hand, each caught by its own grain of what went by.
                            const float need = 0.10f + 0.95f * laneChance(j, (int)std::floor((float)i / 5.0f + laneChance(j, 77)));
                            return s->second.press < need ? 0 : s->second.press < need + 0.22f ? 1 : 2;
                        };
                        auto it = cells.lower_bound({ side, runs, j, i0 });
                        if (it == cells.end() || it->first[0] != side || it->first[1] != runs || it->first[2] != j || it->first[3] > i1) continue;
                        for (int i = i0; i <= i1;) {
                            const int deep = depth(i);
                            int to = i + 1;
                            while (to <= i1 && depth(to) == deep) ++to;
                            const int from = i;
                            i = to;
                            if (!deep) continue;
                            const float thin = 0.0f + 0.35f * laneChance(j, 5) * kLane;
                            const Poly cut = clipPoly(rectPoly((float)from * kStep, (float)to * kStep, (float)j * kLane + thin, (float)(j + 1) * kLane), tri);
                            if (cut.size() < 3 || polyArea(cut) < 1.0e-7f) continue;
                            const uint32_t first = (uint32_t)p.mesh.verts.size();
                            for (const P2& q : cut) {
                                SimpleVertex x = m.verts[k[0]];
                                const float sb = ((q.u - o.u) * f.v - (q.v - o.v) * f.u) / det, sc = (e.u * (q.v - o.v) - e.v * (q.u - o.u)) / det;
                                const float shade = 0.82f + 0.30f * laneChance(j, 11);
                                x.col = (deep == 2 ? Vec3(0.60f, 0.61f, 0.63f) : Vec3(0.34f, 0.34f, 0.33f)) * shade;
                                p.mesh.verts.push_back(x);
                                for (int q3 = 0; q3 < 3; ++q3) p.on.push_back(k[q3]);
                                p.share.push_back(Vec3(1.0f - sb - sc, sb, sc));
                            }
                            for (uint32_t q = 2; q < (uint32_t)cut.size(); ++q) for (uint32_t w : { first, first + q - 1, first + q }) p.mesh.idx.push_back(w);
                        }
                    }
                }
            }
        }
        layScratch(p);
        if (at < m_stale.size()) m_stale[at] = 1;
    }
}

void VehicleShell::wheel(int station, const Quat& q, const Vec3& centre) {
    Place& p = m_place[m_def.parts.size() + (size_t)station];
    p.placed = true;
    p.wq = q;
    p.wp = centre;
}

void VehicleShell::hold(int slot, const Quat& q, const Vec3& shift) {
    m_place[(size_t)slot].q = q;
    m_place[(size_t)slot].shift = shift;
}

bool VehicleShell::roll(int slot, float open) {
    if (slot < 0 || slot >= (int)m_def.parts.size() || m_def.parts[(size_t)slot].kind != PartKind::RollDoor) return false;
    const PartDef& d = m_def.parts[(size_t)slot];
    open = clampf(open, 0.0f, 2.0f * d.half.y);
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        ShellPiece& p = m_pieces[i];
        if (p.slot != slot) continue;
        if (p.shut.empty()) p.shut = p.mesh.verts;
        if (open <= 0.0f) p.mesh.verts = p.shut;
        for (size_t v = 0; v < p.shut.size() && open > 0.0f; ++v) {
            const Vec3 was = p.shut[v].pos + m_def.totalCg();
            const float y = was.y + open;
            const Vec3 at = rollTrack(d, y), up = normalizeSafe(rollTrack(d, y + 0.01f) - rollTrack(d, y - 0.01f), Vec3(0, 1, 0)), in(0, -up.z, up.y);
            SimpleVertex& to = p.mesh.verts[v];
            to = p.shut[v];
            to.pos = m_def.toBody(Vec3(was.x, 0, 0) + Vec3(0, at.y, at.z) + in * (was.z - d.center.z));
            to.nrm = Vec3(to.nrm.x, 0, 0) + up * p.shut[v].nrm.y + in * p.shut[v].nrm.z;
        }
        uvTangents(p.mesh);
        bindPiece(p);
        if (i < m_stale.size()) m_stale[i] = 1;
    }
    return true;
}

// ---------------------------------------------------------------- asking ---
const std::vector<SimpleVertex>& VehicleShell::verts(int i) const {
    const ShellPiece& p = m_pieces[(size_t)i];
    return p.now.empty() ? p.mesh.verts : p.now;
}

Mat4 VehicleShell::byHand(int slot) const {
    Mat4 m = Mat4::identity();
    for (int i = slot; i >= 0; i = m_place[(size_t)i].parent) {
        const Place& p = m_place[(size_t)i];
        m = m * matTranslate(p.origin * -1.0f) * matFromQuatPos(p.q, p.origin + p.shift);
    }
    return m;
}

Mat4 VehicleShell::matrix(int i) const {
    const int s = m_pieces[(size_t)i].slot;
    const Place& p = m_place[(size_t)s];
    if (m_slots[(size_t)s].wheel < 0) return byHand(s);
    return matFromQuatPos(p.wq * m_slots[(size_t)s].rot, p.wp) * byHand(s);
}

// ------------------------------------------------------------------- GPU ---
void VehicleShell::upload(Renderer& gfx) {
    // Pieces taken out had them all let go; what is new is at the end.
    m_gpu.resize(m_pieces.size());
    m_stale.resize(m_pieces.size(), 1);
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        if (!m_stale[i]) continue;
        gfx.updateDynamicMesh(m_gpu[i], verts((int)i), m_pieces[i].mesh.idx);
        m_stale[i] = 0;
    }
}

void VehicleShell::draw(Renderer& gfx, const Mat4& carToWorld, const Vec3& tint, bool shadow) const {
    for (size_t i = 0; i < m_gpu.size(); ++i) {
        if (!visible((int)i)) continue;
        const ShellPiece& p = m_pieces[i];
        const Place& at = m_place[(size_t)p.slot];
        const bool lens = p.look == ShellLook::Lens;
        if (clearGlass && p.look == ShellLook::Glass && !p.crack && !p.model) {
            if (!shadow) gfx.queueGlass(m_gpu[i], matrix((int)i) * carToWorld);
            continue;
        }
        if (!shadow) {
            Material m = p.material;
            if (lens) m.emissive = at.glow;
            gfx.setMaterial(m);
            gfx.setSurface(p.surface);
        }
        gfx.drawStatic(m_gpu[i], matrix((int)i) * carToWorld, lens ? tint * at.left : tint, shadow);
    }
    if (!shadow) gfx.setSurface(nullptr);
}

void VehicleShell::release() {
    for (GpuMesh& g : m_gpu) g.release();
    m_gpu.clear();
    m_stale.clear();
}

} // namespace pm
