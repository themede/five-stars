// =============================================================================
//  VehicleShell.cpp - see VehicleShell.h.
// =============================================================================
#include "VehicleShell.h"
#include "PanelKit.h"
#include "../render/MeshOrient.h"
#include <algorithm>
#include <chrono>
#include <map>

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
    m_poseMs = 0.0f;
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
    p.dented.clear();
    m_dents = 0;                          // it has all of them to come
    if (!m_bound || m_place[(size_t)p.slot].nodes.empty()) return;
    p.binds.reserve(p.mesh.verts.size());
    for (const SimpleVertex& v : p.mesh.verts) p.binds.push_back(bindVertex(m_rig, m_place[(size_t)p.slot].nodes, v.pos));
    surfaceNormals(p.mesh.verts, p.mesh.idx, p.flat);
}

void VehicleShell::torn(const SoftBody& b, const std::vector<int>* home) { if (m_bound) dropTorn(b, m_rig, home); }

void VehicleShell::mended(const SoftBody& b) {
    if (!m_bound) return;
    const std::vector<Vec3> rest = m_rig.rest;
    buildSkinRig(b, rest, m_rig);
}

void VehicleShell::light(int slot, float glow, float left) {
    m_place[(size_t)slot].glow = glow;
    m_place[(size_t)slot].left = left;
}

void VehicleShell::crack(int slot, const Vec3* from) {
    const size_t before = m_pieces.size();
    m_pieces.erase(std::remove_if(m_pieces.begin(), m_pieces.end(), [slot](const ShellPiece& p) { return p.slot == slot && p.crack; }), m_pieces.end());
    if (m_pieces.size() != before) release();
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

// Splits what the dent will bend and is too coarse to: every edge near it
// longer than half its width, in the middle. Whether an edge is split is up to
// the edge alone, so its two triangles agree and no gap opens.
static bool refineFor(SimpleMeshData& m, const SkinDent& d) {
    const float most = std::max(0.06f, 0.5f * d.wide), near2 = sq(1.3f * d.wide);
    const Vec3 ab = d.b - d.a;
    const float l2 = lengthSq(ab);
    bool any = false;
    for (int go = 0; go < 4; ++go) {
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> mids;
        auto mid = [&](uint32_t a, uint32_t b) -> int {
            const Vec3 pa = m.verts[a].pos, pb = m.verts[b].pos, at = (pa + pb) * 0.5f;
            if (lengthSq(pb - pa) <= most * most) return -1;
            const Vec3 r = at - d.a, off = r - ab * (l2 > 1.0e-8f ? clampf(dot(r, ab) / l2, 0.0f, 1.0f) : 0.0f);
            const float h = dot(off, d.in);
            if (std::fabs(h) > 0.12f || lengthSq(off) - h * h > near2) return -1;
            const auto key = std::make_pair(std::min(a, b), std::max(a, b));
            const auto was = mids.find(key);
            if (was != mids.end()) return (int)was->second;
            SimpleVertex v = m.verts[a];
            const SimpleVertex& w = m.verts[b];
            v.pos = at;
            v.nrm = normalizeSafe(v.nrm + w.nrm, v.nrm);
            v.col = (v.col + w.col) * 0.5f;
            for (int k = 0; k < 2; ++k) v.uv[k] = 0.5f * (v.uv[k] + w.uv[k]);
            for (int k = 0; k < 3; ++k) v.tan[k] = (int8_t)((v.tan[k] + w.tan[k]) / 2);
            m.verts.push_back(v);
            return (int)(mids[key] = (uint32_t)m.verts.size() - 1);
        };
        std::vector<uint32_t> out;
        out.reserve(m.idx.size() * 2);
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
            uint32_t v[3] = { m.idx[t], m.idx[t + 1], m.idx[t + 2] };
            int e[3] = { mid(v[0], v[1]), mid(v[1], v[2]), mid(v[2], v[0]) };
            const int n = (e[0] >= 0) + (e[1] >= 0) + (e[2] >= 0);
            auto tri = [&](uint32_t a, uint32_t b, uint32_t c) { out.push_back(a); out.push_back(b); out.push_back(c); };
            if (n == 0) { tri(v[0], v[1], v[2]); continue; }
            // Turned until the first edge is split and, of two, the last is not.
            while (e[0] < 0 || (n == 2 && e[2] >= 0)) { std::rotate(v, v + 1, v + 3); std::rotate(e, e + 1, e + 3); }
            const uint32_t a = (uint32_t)e[0], b = (uint32_t)e[1], c = (uint32_t)e[2];
            if (n == 1) { tri(v[0], a, v[2]); tri(a, v[1], v[2]); }
            else if (n == 2) { tri(a, v[1], b); tri(v[0], a, b); tri(v[0], b, v[2]); }
            else { tri(v[0], a, c); tri(a, v[1], b); tri(c, b, v[2]); tri(a, b, c); }
        }
        if (mids.empty()) break;
        m.idx.swap(out);
        any = true;
    }
    return any;
}

void VehicleShell::press(const std::vector<SkinDent>& dents) {
    if (dents.size() < m_dents) {                       // repaired
        for (ShellPiece& p : m_pieces) p.dented.clear();
        m_dents = 0;
    }
    if (m_dents == dents.size()) return;
    for (size_t n = 0; n < m_pieces.size(); ++n) {
        ShellPiece& p = m_pieces[n];
        if (p.binds.empty() || !visible((int)n) || p.look == ShellLook::Glass || p.look == ShellLook::Lens) continue;
        Vec3 lo(1.0e9f), hi(-1.0e9f);
        for (const SimpleVertex& v : p.mesh.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
        std::vector<const SkinDent*> on;
        for (size_t i = m_dents; i < dents.size(); ++i) {
            const SkinDent& d = dents[i];
            const Vec3 by(3.0f * d.wide), dlo = minV(d.a, d.b) - by, dhi = maxV(d.a, d.b) + by;
            if (dlo.x <= hi.x && dhi.x >= lo.x && dlo.y <= hi.y && dhi.y >= lo.y && dlo.z <= hi.z && dhi.z >= lo.z) on.push_back(&d);
        }
        if (on.empty()) continue;
        const size_t had = p.mesh.verts.size();
        for (const SkinDent* d : on) if (p.mesh.verts.size() < 6000) refineFor(p.mesh, *d);
        if (p.mesh.verts.size() > had) {
            for (size_t k = had; k < p.mesh.verts.size(); ++k) p.binds.push_back(bindVertex(m_rig, m_place[(size_t)p.slot].nodes, p.mesh.verts[k].pos));
            surfaceNormals(p.mesh.verts, p.mesh.idx, p.flat);
            if (!p.dented.empty()) {      // the new points of a pressed sheet: where the dents before put them
                std::vector<SimpleVertex> fresh(p.mesh.verts.begin() + (ptrdiff_t)had, p.mesh.verts.end());
                for (size_t q = 0; q < m_dents; ++q) pressSkin(fresh, dents[q]);
                p.dented.insert(p.dented.end(), fresh.begin(), fresh.end());
            }
        }
        const bool before = !p.dented.empty();
        if (!before) p.dented = p.mesh.verts;
        bool any = before;
        for (const SkinDent* d : on) any |= pressSkin(p.dented, *d);
        if (!any) p.dented.clear();
    }
    m_dents = dents.size();
}

void VehicleShell::pose(const std::vector<Vec3>& x) {
    if (!m_bound || x.size() != m_rig.rest.size()) return;
    const auto t0 = std::chrono::high_resolution_clock::now();
    updateSkinRig(m_rig, x);
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        ShellPiece& p = m_pieces[i];
        if (p.binds.empty() || !visible((int)i)) continue;
        skinMesh(p.dented.empty() ? p.mesh.verts : p.dented, p.mesh.idx, p.binds, p.flat, m_rig, p.now);
        if (i < m_stale.size()) m_stale[i] = 1;
    }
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
