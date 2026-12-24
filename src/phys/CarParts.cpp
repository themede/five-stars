// =============================================================================
//  CarParts.cpp - see CarParts.h.
// =============================================================================
#include "CarParts.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

const float kAir = 1.225f;            // kg/m^3
const float kPlate = 1.2f;            // drag of a flat plate square to the wind
// The air under a shut bonnet stands still and the air over it hurries: about
// this share of the head pressure lifts it. An unlatched 17 kg bonnet of 1.3
// m^2 then flies up at some 90 km/h, as they do.
const float kHoodLift = 0.35f;
const float kHingeDrag = 0.1f;        // N m of friction in the hinges per kg hung on them
const float kBentDrag = 1.0f;         // ... of a bracket that is no hinge
const float kRailDrag = 0.3f;         // m/s^2 the rollers of a sliding door slow it by
const float kRailBent = 0.03f;        // m out of line and it does not slide any more
const float kAjar = 0.03f;            // rad a door's seal pushes it open by when the latch lets go
// A frame bent in on a door holds it by its edges: past the gap there is round
// it, each place it is squeezed at rubs with this, up to what folds its flange.
const float kGap = 0.003f;            // m
const float kWedge = 0.4f, kFlange = 5.0e3f;   // N
const float kPull = 0.06f;            // m a clip or a tab is dragged out by before it lets go
const float kCorner = 0.03f;          // m a bumper's one corner is shoved by, more than the other, before its clips on the wing let go
const float kGive = 0.015f;           // m the edge of a panel folds by to get past what it catches on
const float kRammed = 0.1f;           // rad past its flange: driven into the opening it stays there
const float kStopBounce = 0.4f;       // of the speed a panel comes back from its stop with
// A panel that swings into its stop faster than this at its far edge could
// tear something: the lattice takes that blow (it is woken for it).
const float kSlam = 4.0f;             // m/s

Vec3 turned(const Vec3& u, float a, const Vec3& r) { return rotate(Quat::axisAngle(u, a), r); }

// The angle about u from a to b.
float angleAbout(const Vec3& u, const Vec3& a, const Vec3& b) {
    const Vec3 pa = a - u * dot(a, u), pb = b - u * dot(b, u);
    if (lengthSq(pa) < 1.0e-8f || lengthSq(pb) < 1.0e-8f) return 0.0f;
    return std::atan2(dot(u, cross(pa, pb)), dot(pa, pb));
}

// What the air does to one triangle moving at v through it.
Vec3 airOn(const Vec3& pa, const Vec3& pb, const Vec3& pc, const Vec3& v) {
    Vec3 n = cross(pb - pa, pc - pa);
    const float a2 = length(n);
    if (a2 < 1.0e-8f) return Vec3();
    n = n * (1.0f / a2);
    return n * (-0.25f * kAir * kPlate * a2 * length(v) * dot(v, n));
}

// ... and to one of a panel on its hinges (body axes). The air goes along the
// body, and so along the panel while it is shut: of the car's own speed there
// only what lies in the plane the panel shuts into blows on it. `shut`: the
// angle about u that would shut it; `swing`: its speed against the car.
Vec3 airOnPanel(const Vec3& pa, const Vec3& pb, const Vec3& pc, const Vec3& carV, const Vec3& swing, const Vec3& p,
                const Vec3& u, float shut, bool hood) {
    const Vec3 s = cross(pb - pa, pc - pa) * 0.5f;       // its area along its normal
    const Vec3 flush = normalizeSafe(turned(u, shut, s), Vec3());
    Vec3 f = airOn(pa, pb, pc, carV - flush * dot(carV, flush) + swing);
    const float lift = kHoodLift - kPlate * std::sin(std::max(-shut, 0.0f));
    if (hood && carV.z > 0.0f && lift > 0.0f) {
        const float up = dot(cross((pa + pb + pc) * (1.0f / 3.0f) - p, s), u) < 0.0f ? -1.0f : 1.0f;
        f += s * (up * 0.5f * kAir * carV.z * carV.z * lift);
    }
    return f;
}

} // namespace

CarParts::~CarParts() { clearPieces(); }

// ----------------------------------------------------------------- asking ---
int CarParts::itemAt(int part) const {
    if (!m_car || part < 0) return -1;
    const std::vector<PartDef>& parts = m_car->def.parts;
    for (int p = part; p >= 0; p = parts[(size_t)p].parent)
        if (m_itemOf[(size_t)p] >= 0) return m_itemOf[(size_t)p];
    return -1;
}

bool CarParts::carries(int item, int other) const {
    for (; other >= 0; other = m_items[(size_t)other].parent)
        if (other == item) return true;
    return false;
}

PartState CarParts::state(int part) const {
    const int i = itemAt(part);
    return i < 0 ? PartState::On : m_items[(size_t)i].state;
}

GlassState CarParts::glass(int part) const {
    for (const Pane& p : m_panes) if (p.part == part) return p.state;
    return GlassState::Whole;
}

float CarParts::glassStretch(int part) const {
    for (const Pane& p : m_panes) if (p.part == part) return p.stretch;
    return 0.0f;
}

float CarParts::glassJerk(int part) const {
    for (const Pane& p : m_panes) if (p.part == part) return p.jerk;
    return 0.0f;
}

bool CarParts::lampBroken(int part) const {
    for (const Lamp& l : m_lamps) if (l.part == part) return l.broken;
    return false;
}

const SoftBody* CarParts::piece(int part) const {
    const int i = itemAt(part);
    return i < 0 || m_items[(size_t)i].piece < 0 ? nullptr : m_pieces[(size_t)m_items[(size_t)i].piece].get();
}

Vec3 CarParts::nodePos(int node) const {
    const Where& w = m_where[(size_t)node];
    if (w.piece >= 0) return m_pieces[(size_t)w.piece]->pos(w.index);
    if (w.piece == kOnWheel) return m_world->rigids().body(m_wheelBody[w.index]).toWorld(w.at);
    return m_car->body.pos(node);
}

Vec3 CarParts::nodeVel(int node) const {
    const Where& w = m_where[(size_t)node];
    if (w.piece >= 0) return m_pieces[(size_t)w.piece]->v[(size_t)w.index];
    return m_car->body.v[(size_t)node];
}

Vec3 CarParts::middle(const std::vector<int>& nodes) const {
    Vec3 c;
    for (int i : nodes) c += nodePos(i);
    return nodes.empty() ? c : c / (float)nodes.size();
}

float CarParts::opening(int part) const {
    const int i = itemAt(part);
    if (i < 0 || m_items[(size_t)i].state != PartState::Loose) return 0.0f;
    std::vector<Vec3> at;
    bodyAxes(*m_car, at);
    Vec3 p, u;
    if (m_items[(size_t)i].slides) return slid(m_items[(size_t)i], at, u);
    return hingeLine(m_items[(size_t)i], at, p, u) ? -toShut(m_items[(size_t)i], at, p, u) : 0.0f;
}

// N m about its hinges that being squeezed by its frame resists with, either
// way. `shut`: it has not been let go, so what would oppose its opening is
// still there and is not to be counted.
float CarParts::wedged(const Item& it, const std::vector<Vec3>& at, const Vec3& p, const Vec3& u, bool shut) const {
    const float open = std::fabs(m_car->def.parts[(size_t)it.part].joint.open);
    float T = 0.0f;
    for (int e : it.stops) {
        const Beam& bm = m_car->body.beams[(size_t)e];
        if (bm.broken || bm.kind != BeamKind::Support) continue;
        const float in = bm.rest - length(at[bm.a] - at[bm.b]) - kGap;
        if (in <= 0.0f || (shut && opposes(it, bm, p, u, open))) continue;
        const int n = m_nodeItem[bm.a] >= 0 && carries((int)(&it - m_items.data()), m_nodeItem[bm.a]) ? bm.a : bm.b;
        T += kWedge * std::min(in / std::max(bm.compliance, 1.0e-9f), kFlange) * length(cross(u, at[(size_t)n] - p));
    }
    return T;
}

float CarParts::openingForce(int part) const {
    const int i = itemAt(part);
    if (i < 0) return 0.0f;
    const Item& it = m_items[(size_t)i];
    if (it.state == PartState::Off || it.latch.empty() || it.slides) return 0.0f;
    std::vector<Vec3> at;
    bodyAxes(*m_car, at);
    Vec3 p, u;
    if (!hingeLine(it, at, p, u) || toShut(it, at, p, u) > kRammed) return kNoOpening;
    if (it.state == PartState::Loose && it.swings && it.hi - it.ang < 0.1f && it.ang - it.shut < 0.35f) return kNoOpening;
    float reach = 0.05f;
    for (int n : it.nodes) reach = std::max(reach, length(cross(u, at[(size_t)n] - p)));
    return (kHingeDrag * it.mass + wedged(it, at, p, u, it.state == PartState::On)) / reach;
}

// --------------------------------------------------------------- building ---
void CarParts::attach(CarHybrid& car) {
    clearPieces();
    if (m_world != car.world())
        for (int& g : m_wheelGroup) g = -1;
    m_car = &car;
    m_world = car.world();
    build(car);
    addStops(car);
    addStraps(car);
    addKeepers(car);
    m_awake = car.latticeAwake();
    m_anyLoose = false;
}

void CarParts::detach(CarHybrid&) {
    clearPieces();
    m_car = nullptr;
    m_world = nullptr;
}

void CarParts::repair(CarHybrid& car) { attach(car); }

void CarParts::clearPieces() {
    if (m_world) {
        for (auto& p : m_pieces) m_world->remove(p.get());
        if (m_car)
            for (int k = 0; k < m_car->lat.wheels; ++k)
                if (m_wheelBody[k] >= 0 && m_wheelBody[k] < m_world->rigids().bodyCount())
                    m_world->rigids().removeBody(m_wheelBody[k]);
    }
    m_pieces.clear();
    m_pieceItem.clear();
    m_pieceShape.clear();
    m_pieceStill.clear();
    m_pieceHung.clear();
    for (int& b : m_wheelBody) b = -1;
}

void CarParts::build(CarHybrid& car) {
    const std::vector<PartDef>& parts = car.def.parts;
    const CarLattice& lat = car.lat;
    const SoftBody& b = car.body;
    m_items.clear();
    m_panes.clear();
    m_lamps.clear();
    m_itemOf.assign(parts.size(), -1);
    m_nodeItem.assign((size_t)b.nodeCount(), -1);
    m_where.assign((size_t)b.nodeCount(), Where());
    if (lat.groupOfPart.size() != parts.size()) return;

    // Whoever has nodes of its own. The root is the car itself.
    std::vector<int> owner(lat.groups.size(), -1);
    if (!parts.empty() && lat.groupOfPart[0] >= 0) owner[(size_t)lat.groupOfPart[0]] = -2;
    for (int k = 0; k < lat.wheels; ++k)
        if (lat.wheelGroup[k] >= 0) owner[(size_t)lat.wheelGroup[k]] = -2;
    for (size_t i = 1; i < parts.size(); ++i) {
        const int g = lat.groupOfPart[i];
        if (g < 0 || owner[(size_t)g] != -1) continue;
        Item it;
        it.part = (int)i;
        it.group = g;
        for (int n = 0; n < b.nodeCount(); ++n)
            if (b.ngroup[(size_t)n] == g) it.nodes.push_back(n);
        if (it.nodes.empty()) continue;
        for (int p = parts[i].parent; p >= 0 && it.parent < 0; p = parts[(size_t)p].parent) it.parent = m_itemOf[(size_t)p];
        const int at = (int)m_items.size();
        for (int n : it.nodes) m_nodeItem[(size_t)n] = at;
        owner[(size_t)g] = at;
        m_itemOf[i] = at;
        m_items.push_back(it);
    }
    for (size_t i = 0; i < m_items.size(); ++i) {
        const std::vector<int> own = m_items[i].nodes;
        for (int p = m_items[i].parent; p >= 0; p = m_items[(size_t)p].parent)
            for (int n : own) if (m_nodeItem[(size_t)n] == (int)i) m_items[(size_t)p].nodes.push_back(n);
    }
    // What ties each to the rest: the beams with one end in it (or in what it
    // carries) and the other outside.
    for (int e = 0; e < b.beamCount(); ++e) {
        const Beam& bm = b.beams[(size_t)e];
        const int ia = m_nodeItem[bm.a], ib = m_nodeItem[bm.b];
        if (ia == ib) continue;
        for (int side = 0; side < 2; ++side) {
            const int in = side ? ib : ia, out = side ? ia : ib;
            for (int x = in; x >= 0; x = m_items[(size_t)x].parent) {
                if (carries(x, out)) break;
                Item& it = m_items[(size_t)x];
                const bool mine = bm.group == it.group;
                if (bm.kind == BeamKind::Support || bm.kind == BeamKind::Limit) it.stops.push_back(e);
                else if (bm.kind == BeamKind::Latch && mine) it.latch.push_back(e);
                else if ((bm.kind == BeamKind::Hinge || bm.kind == BeamKind::Mount) && mine) it.hinge.push_back(e);
                else it.press.push_back(e);
            }
        }
    }
    for (size_t i = 0; i < m_items.size(); ++i) {
        Item& it = m_items[i];
        for (int n : it.nodes) it.mass += b.nmass[(size_t)n];
        for (size_t t = 0; t < b.tris.size(); ++t) {
            const SoftTri& tr = b.tris[t];
            if (m_nodeItem[tr.a] >= 0 && carries((int)i, m_nodeItem[tr.a]) && carries((int)i, m_nodeItem[tr.b]) &&
                carries((int)i, m_nodeItem[tr.c])) it.tris.push_back((int)t);
        }
        // Its middle is half its thickness from its skin, on the car's side.
        const PartDef& d = parts[(size_t)it.part];
        const Vec3 c = d.center - parts[0].center;
        Vec3 in(c.x > 0.0f ? -1.0f : 1.0f, 0, 0);
        float thick = d.half.x;
        if (d.half.y < thick) { thick = d.half.y; in = Vec3(0, c.y > 0.0f ? -1.0f : 1.0f, 0); }
        if (d.half.z < thick) { thick = d.half.z; in = Vec3(0, 0, c.z > 0.0f ? -1.0f : 1.0f); }
        Vec3 sum;
        float area = 0.0f;
        for (int t : it.tris) {
            const SoftTri& tr = b.tris[(size_t)t];
            const std::vector<Vec3>& at = car.factory();
            const Vec3 n = cross(at[tr.b] - at[tr.a], at[tr.c] - at[tr.a]);
            sum += n;
            area += length(n);
        }
        if (length(sum) > 0.7f * area && area > 0.0f) it.behind = dot(sum, in) > 0.0f ? thick : -thick;
        it.slides = d.joint.kind == HoldKind::Sliding && !it.latch.empty() && !it.hinge.empty();
        // Bolted on, a sheet or a bar that carries nothing: it can hang by
        // what is left. (A cab or an engine on its last mount lies where it is.)
        Vec3 p, u;
        bool carrier = false;
        for (size_t k = 0; k < m_items.size(); ++k) carrier |= m_items[k].parent == (int)i;
        for (int e : it.press) for (int n : { (int)b.beams[(size_t)e].a, (int)b.beams[(size_t)e].b }) for (int k = 0; k < lat.wheels; ++k) carrier |= b.ngroup[(size_t)n] == lat.wheelGroup[k];
        // A car's bumper has no skin of its own: its nodes are the car's front face.
        const bool sheet = !it.tris.empty() || d.kind == PartKind::BumperFront || d.kind == PartKind::BumperRear;
        it.bolted = it.latch.empty() && !it.hinge.empty() && sheet && !carrier && !hingeLine(it, car.factory(), p, u);
        if (it.bolted && it.tris.empty())
            for (int n : it.nodes) {
                const std::vector<Vec3>& at = car.factory();
                int& far = it.corner[at[(size_t)n].x > 0.0f];
                if (far < 0 || std::fabs(at[(size_t)n].x) > std::fabs(at[(size_t)far].x)) far = n;
            }
    }
    for (size_t i = 0; i < parts.size(); ++i) {
        const PartKind k = parts[i].kind;
        if (k == PartKind::Windscreen || k == PartKind::RearWindow || k == PartKind::SideWindow) addPane(car, (int)i);
        else if (k == PartKind::HeadLamp || k == PartKind::TailLamp || k == PartKind::Indicator) addLamp(car, (int)i);
    }
}

void CarParts::addPane(CarHybrid& car, int part) {
    const std::vector<PartDef>& parts = car.def.parts;
    const CarLattice& lat = car.lat;
    const std::vector<Vec3>& at = car.factory();
    const PartDef& d = parts[(size_t)part];
    Pane p;
    p.part = part;
    p.laminated = d.material == PartMaterial::Laminated;
    p.carrier = itemAt(part);
    const int g = lat.groupOfPart[(size_t)part];
    for (size_t k = 0; k < lat.glass.size() && g >= 0; ++k)
        if (lat.glass[k].group == g) p.glass = (int)k;
    if (p.glass >= 0) {
        // A side's front and rear windows may be one pane to the lattice: each
        // takes the frame nodes nearest it along the car.
        auto off = [&](int q, int n) {
            const float z = car.def.toBody(parts[(size_t)q].center).z;
            return std::max(0.0f, std::fabs(at[(size_t)n].z - z) - parts[(size_t)q].half.z);
        };
        for (int n : lat.glass[(size_t)p.glass].frame) {
            float best = 1.0e9f;
            for (size_t q = 0; q < parts.size(); ++q)
                if (lat.groupOfPart[q] == g) best = std::min(best, off((int)q, n));
            if (off(part, n) <= best + 0.05f) p.frame.push_back(n);
        }
    } else {
        // Not in the lattice: whatever nodes of its carrier are nearest its
        // corners stand in for its frame.
        Vec3 u(d.half.x, 0, 0), v(0, d.half.y, 0);
        if (d.half.x < d.half.z && d.half.x < d.half.y) u = Vec3(0, 0, d.half.z);
        else if (d.half.y < d.half.z) v = Vec3(0, 0, d.half.z);
        for (int c = 0; c < 4; ++c) {
            const Vec3 q = car.def.toBody(d.center) + rotate(d.rot, u * ((c & 1) ? 1.0f : -1.0f) + v * ((c & 2) ? 1.0f : -1.0f));
            int best = -1;
            float bd = 1.0e30f;
            for (int n = 0; n < car.body.nodeCount(); ++n) {
                if (m_nodeItem[(size_t)n] != p.carrier || !(car.body.flags[(size_t)n] & NodeSurface) ||
                    (car.body.flags[(size_t)n] & NodeHub)) continue;
                const float dd = lengthSq(at[(size_t)n] - q);
                if (dd < bd) { bd = dd; best = n; }
            }
            if (best >= 0 && std::find(p.frame.begin(), p.frame.end(), best) == p.frame.end()) p.frame.push_back(best);
        }
    }
    for (int e = 0; e < car.body.beamCount(); ++e) {
        const Beam& bm = car.body.beams[(size_t)e];
        if (bm.kind == BeamKind::Support || bm.kind == BeamKind::Limit) continue;
        if (std::find(p.frame.begin(), p.frame.end(), (int)bm.a) != p.frame.end() ||
            std::find(p.frame.begin(), p.frame.end(), (int)bm.b) != p.frame.end()) p.beams.push_back(e);
    }
    p.rel.assign(p.frame.size(), Vec3());
    m_panes.push_back(p);
}

void CarParts::addLamp(CarHybrid& car, int part) {
    const SoftBody& b = car.body;
    const std::vector<Vec3>& at = car.factory();
    Lamp l;
    l.part = part;
    int tri = -1;
    for (size_t k = 0; k < car.lat.lamps.size(); ++k)
        if (car.lat.lamps[k].id == car.def.parts[(size_t)part].name) { l.lamp = (int)k; tri = car.lat.lamps[k].tri; }
    if (tri < 0) {
        const Vec3 p = car.def.toBody(car.def.parts[(size_t)part].center);
        float bd = 1.0e30f;
        for (size_t t = 0; t < b.tris.size(); ++t) {
            const SoftTri& tr = b.tris[t];
            if (tr.material == 1) continue;   // glass
            const float dd = lengthSq((at[tr.a] + at[tr.b] + at[tr.c]) * (1.0f / 3.0f) - p);
            if (dd < bd) { bd = dd; tri = (int)t; }
        }
    }
    if (tri < 0) return;
    const SoftTri& tr = b.tris[(size_t)tri];
    l.n[0] = tr.a; l.n[1] = tr.b; l.n[2] = tr.c;
    for (int k = 0; k < 3; ++k) l.side[k] = length(at[(size_t)l.n[(k + 1) % 3]] - at[(size_t)l.n[k]]);
    m_lamps.push_back(l);
}

// A panel is bigger than its opening and cannot go in through it. The lattice's
// own stops are beams a few centimetres long to the edge of the opening: 5 cm
// in, a node is past them and they push it on inward. In a side hit at 60 km/h
// the far door went into the cabin that way, and tore its latch going. So the
// edge it latches at also leans on something far behind it, which stays behind
// it however the opening bends: a door on the middle of the floor and roof.
void CarParts::addStops(CarHybrid& car) {
    const std::vector<Vec3>& at = car.factory();
    for (size_t i = 0; i < m_items.size(); ++i) {
        Item& it = m_items[i];
        Vec3 p, u;
        if (car.def.parts[(size_t)it.part].joint.kind != HoldKind::Hinged || it.latch.empty() || !hingeLine(it, at, p, u)) continue;
        for (int in : latched(it, p, u)) {
            const Vec3 shuts = normalizeSafe(cross(at[(size_t)in] - p, u), Vec3());
            BeamSpec s;
            float best = 0.7f;
            for (int q = 0; q < car.body.nodeCount(); ++q) {
                if (m_nodeItem[(size_t)q] != it.parent || (car.body.flags[(size_t)q] & NodeHub)) continue;
                const Vec3 d = at[(size_t)q] - at[(size_t)in];
                const float len = length(d), along = dot(d, shuts) / std::max(len, 1.0e-4f);
                if (len > 0.3f && len < 1.2f && along > best) { best = along; s.b = q; }
            }
            if (best <= 0.7f) continue;
            s.a = in;
            s.kind = BeamKind::Support;
            s.k = 3.0e5f;                 // 3 cm to a door slammed at 5 m/s: its flange, its seal
            s.c = 30.0f;
            s.group = it.group;
            it.stops.push_back(car.body.addBeam(s));
        }
    }
}

// The nodes it is latched by, each once, leaving out what is at its hinges.
std::vector<int> CarParts::latched(const Item& it, const Vec3& p, const Vec3& u) const {
    std::vector<int> out;
    for (int e : it.latch) {
        const Beam& bm = m_car->body.beams[(size_t)e];
        const int in = m_nodeItem[bm.a] >= 0 && carries((int)(&it - m_items.data()), m_nodeItem[bm.a]) ? bm.a : bm.b;
        if (std::find(out.begin(), out.end(), in) == out.end() && length(cross(u, m_car->factory()[(size_t)in] - p)) > 0.08f) out.push_back(in);
    }
    return out;
}

// What stops a door opening past what it is made for: a strap from its latch
// edge to where it latches, slack until then. A lattice that has its own keeps
// it.
void CarParts::addStraps(CarHybrid& car) {
    const std::vector<Vec3>& at = car.factory();
    for (size_t i = 0; i < m_items.size(); ++i) {
        Item& it = m_items[i];
        const PartJoint& j = car.def.parts[(size_t)it.part].joint;
        if (j.kind != HoldKind::Hinged || it.latch.empty()) continue;
        bool has = false;
        for (int e : it.stops) has |= car.body.beams[(size_t)e].kind == BeamKind::Limit;
        Vec3 p, u;
        if (has || !hingeLine(it, at, p, u)) continue;
        for (int in : latched(it, p, u)) {
            // Of what it latches to, the one it pulls away from the most by the
            // time it is open, and is still leaving then: a strap to that one
            // goes tight there and nowhere before.
            BeamSpec s;
            float most = 0.0f;
            const Vec3 r = at[(size_t)in] - p;
            for (int e : it.latch) {
                const Beam& bm = car.body.beams[(size_t)e];
                if (bm.a != in && bm.b != in) continue;
                const int out = bm.a == in ? bm.b : bm.a;
                auto apart = [&](float share) { return length(p + turned(u, share * std::fabs(j.open), r) - at[(size_t)out]); };
                const float gain = apart(1.0f) - apart(0.0f);
                if (gain <= most || apart(0.9f) > apart(1.0f)) continue;
                most = gain;
                s.b = out;
                s.lmax = apart(1.0f) / std::max(apart(0.0f), 1.0e-4f);
            }
            if (most < 0.05f) continue;
            s.a = in;
            s.kind = BeamKind::Limit;
            s.k = 7000.0f * it.mass;      // gives a few centimetres to a door thrown open
            s.lmin = 0.0f;
            s.group = it.group;
            it.stops.push_back(car.body.addBeam(s));
        }
    }
}

// A shut panel sits on its stops and its latch, and two beams at each hinge are
// enough. Hanging, a node on two beams is still free to go round the line
// between their far ends: a door would slide out sideways by the length of its
// hinges, twice. The third beam that fixes each hinge node to the body is laid
// here, broken, so that a crash with the door shut is not changed by it, and
// is made whole as it hangs then.
void CarParts::addKeepers(CarHybrid& car) {
    SoftBody& b = car.body;
    const std::vector<Vec3>& at = car.factory();
    for (size_t i = 0; i < m_items.size(); ++i) {
        Item& it = m_items[i];
        if (it.latch.empty()) continue;
        auto inner = [&](const Beam& bm) { return m_nodeItem[bm.a] >= 0 && carries((int)i, m_nodeItem[bm.a]); };
        std::vector<int> pins;
        for (int e : it.hinge) {
            const Beam& bm = b.beams[(size_t)e];
            const int in = inner(bm) ? bm.a : bm.b;
            if (std::find(pins.begin(), pins.end(), in) == pins.end()) pins.push_back(in);
        }
        for (int pin : pins) {
            int ends[2] = { -1, -1 }, count = 0;
            BeamSpec s;
            for (int e : it.hinge) {
                const Beam& bm = b.beams[(size_t)e];
                if (bm.a != pin && bm.b != pin) continue;
                if (count < 2) ends[count] = bm.a == pin ? bm.b : bm.a;
                ++count;
                s.k = bm.compliance > 0.0f ? 1.0f / bm.compliance : 0.0f;
                s.yieldC = bm.yc; s.yieldT = bm.yt; s.harden = bm.harden; s.breakStrain = bm.brk;
            }
            if (count != 2) continue;
            const Vec3 p = at[(size_t)pin];
            const Vec3 n = normalizeSafe(cross(at[(size_t)ends[0]] - p, at[(size_t)ends[1]] - p), Vec3());
            float best = 0.0f;
            for (int q = 0; q < b.nodeCount(); ++q) {
                if (b.ngroup[(size_t)q] != b.ngroup[(size_t)ends[0]] || (b.flags[(size_t)q] & NodeHub)) continue;
                const Vec3 d = at[(size_t)q] - p;
                const float len = length(d);
                if (len > 1.0f || len < 0.03f) continue;
                const float square = std::fabs(dot(d, n)) / len;
                if (square > best) { best = square; s.b = q; }
            }
            if (best < 0.2f) continue;
            s.a = pin;
            s.kind = BeamKind::Hinge;
            s.group = it.group;
            it.keep.push_back(b.addBeam(s));
            b.beams.back().broken = 1;
        }
    }
    b.finalize();
}

// ------------------------------------------------------ coming loose, off ---
void CarParts::unlatch(int part) {
    const int i = itemAt(part);
    if (i < 0) return;
    Item& it = m_items[(size_t)i];
    if (it.state != PartState::On || it.latch.empty()) return;
    for (int e : it.latch) m_car->body.beams[(size_t)e].broken = 1;
    loosen(*m_car, it);
}

void CarParts::tearOff(int part) {
    const int i = part >= 0 ? m_itemOf[(size_t)part] : -1;
    if (i < 0) {
        breakGlass(part);
        for (Lamp& l : m_lamps) if (l.part == part) breakLamp(*m_car, l);
    }
    if (i >= 0 && m_items[(size_t)i].state != PartState::Off) leave(*m_car, m_items[(size_t)i], true);
}

void CarParts::tearWheel(int station) {
    SoftBody& b = m_car->body;
    const int g = station < m_car->lat.wheels ? m_car->lat.wheelGroup[station] : -1;
    if (g < 0) return;
    for (Beam& bm : b.beams)
        if ((b.ngroup[bm.a] == g) != (b.ngroup[bm.b] == g)) bm.broken = 1;
    b.beamsChanged();
    m_car->wakeNow();
}

void CarParts::breakGlass(int part, const Vec3* at) {
    for (Pane& p : m_panes) if (p.part == part) breakPane(*m_car, p, at);
}

void CarParts::letSwing(CarHybrid& car, Item& it) {
    SoftBody& b = car.body;
    for (int e : it.press) b.beams[(size_t)e].broken = 1;
    // A stop's damping works on its ends however far apart they are: a door
    // would open through treacle (it took 5 s in a bend that takes 0.7).
    for (int e : it.stops) b.beams[(size_t)e].damp = 0.0f;
    // And one that the panel would squeeze on its way open is no stop to it:
    // it only holds it shut (a bonnet's at the middle of the cowl, 3 cm off
    // its hinge line; a truck door's on the pillar ahead of it). By the shape
    // it was built in: bent into its frame a door does jam.
    Vec3 p, u;
    const float open = std::fabs(m_car->def.parts[(size_t)it.part].joint.open);
    if (!it.latch.empty() && !it.slides && hingeLine(it, car.factory(), p, u))
        for (int e : it.stops) {
            Beam& bm = b.beams[(size_t)e];
            if (bm.kind == BeamKind::Support && opposes(it, bm, p, u, open)) bm.broken = 1;
        }
    b.beamsChanged();
    it.rel.assign(it.nodes.size(), Vec3());
    takeShape(b, it.nodes, it.shape);
    car.setLoose(it.nodes, true);
    m_anyLoose = true;
}

// A wing, a bumper's skin and a mirror sit on clips and tabs, and a clip that
// has been dragged out of its hole holds nothing. The lattice ties each corner
// down with several beams, which would stretch one by one like gum, so a corner
// lets go of all of them at once; what is caught at one end peels off from it.
void CarParts::unzip(CarHybrid& car, Item& it) {
    SoftBody& b = car.body;
    const int self = (int)(&it - m_items.data());
    auto inner = [&](const Beam& bm) { return m_nodeItem[bm.a] == self ? (int)bm.a : (int)bm.b; };
    bool any = false;
    for (int e : it.hinge) {
        const Beam& bm = b.beams[(size_t)e];
        if (bm.broken || bm.rest - bm.rest0 < kPull) continue;
        const int n = inner(bm);
        for (const std::vector<int>* set : { &it.hinge, &it.press })
            for (int f : *set)
                if (inner(b.beams[(size_t)f]) == n) b.beams[(size_t)f].broken = 1;
        any = true;
    }
    if (any) b.beamsChanged();
}

// A bumper's end is clipped to the wing's edge. A wall that shoves that
// corner springs it off them, and the crash box on that side goes with it: it
// then hangs by the other end. A crash square on moves both ends alike.
void CarParts::cornerIn(CarHybrid& car, Item& it) {
    if (it.corner[0] < 0 || it.corner[1] < 0) return;
    SoftBody& b = car.body;
    const std::vector<Vec3>& was = car.factory();
    const Quat qi = conjugate(car.car.rotation());
    const Vec3 c = car.car.position() - b.origin;
    float by[2];
    for (int s = 0; s < 2; ++s) {
        const int n = it.corner[s];
        by[s] = length(rotate(qi, b.x[(size_t)n] - c) - was[(size_t)n]);
    }
    const int s = by[1] > by[0];
    if (by[s] - by[1 - s] < kCorner || by[s] < 2.0f * by[1 - s]) return;
    const float half = std::fabs(was[(size_t)it.corner[s]].x);
    const int self = (int)(&it - m_items.data());
    for (const std::vector<int>* set : { &it.hinge, &it.press })
        for (int e : *set) {
            Beam& bm = b.beams[(size_t)e];
            const int n = m_nodeItem[bm.a] == self ? bm.a : bm.b;
            if (was[(size_t)n].x * (s ? 1.0f : -1.0f) > -0.1f * half) bm.broken = 1;
        }
    b.beamsChanged();
}

// A blow or a rub on the skin, joules of one step: what is made of glass or
// thin plastic there breaks where it is touched, however stiff what is behind.
// A windscreen lies behind its pillars, and those take the rub.
void CarParts::touched(CarHybrid& car, const Vec3& at, float joules) {
    const SoftBody& b = car.body;
    auto near2 = [&](const std::vector<int>& nodes, float reach) {
        Vec3 lo(1.0e9f), hi(-1.0e9f);
        for (int n : nodes) { const Vec3 p = nodePos(n); lo = Vec3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)); hi = Vec3(std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)); }
        return at.x > lo.x - reach && at.y > lo.y - reach && at.z > lo.z - reach && at.x < hi.x + reach && at.y < hi.y + reach && at.z < hi.z + reach;
    };
    for (Lamp& l : m_lamps)
        if (!l.broken && joules > lampTouch && !b.gone(l.n[0]) && near2({ l.n[0], l.n[1], l.n[2] }, 0.03f)) breakLamp(car, l);
    for (Pane& p : m_panes)
        if (p.state == GlassState::Whole && !p.laminated && joules > glassTouch && !p.frame.empty() && near2(p.frame, 0.03f)) breakPane(car, p, &at);
}

// All its bolts but those in one spot have gone: the bracket there has bent and
// it hangs by one node of it, the one that holds best.
bool CarParts::byOneEnd(CarHybrid& car, Item& it) {
    SoftBody& b = car.body;
    const std::vector<Vec3>& at = car.factory();
    const int self = (int)(&it - m_items.data());
    auto pin = [&](int e) { const Beam& bm = b.beams[(size_t)e]; return m_nodeItem[bm.a] >= 0 && carries(self, m_nodeItem[bm.a]) ? (int)bm.a : (int)bm.b; };
    float size = 0.0f, spread = 0.0f, best = 0.0f;
    for (int n : it.nodes) for (int m : it.nodes) size = std::max(size, lengthSq(at[(size_t)n] - at[(size_t)m]));
    int keep = -1;
    for (int e : it.hinge) {
        if (b.beams[(size_t)e].broken) continue;
        float hold = 0.0f;
        for (int f : it.hinge) {
            if (b.beams[(size_t)f].broken) continue;
            spread = std::max(spread, lengthSq(at[(size_t)pin(e)] - at[(size_t)pin(f)]));
            if (pin(f) == pin(e)) hold += b.beams[(size_t)f].yt;
        }
        if (hold > best) { best = hold; keep = pin(e); }
    }
    if (keep < 0 || spread > sq(0.25f) * size) return false;
    for (int e : it.hinge) if (pin(e) != keep) b.beams[(size_t)e].broken = 1;
    return true;
}

bool CarParts::opposes(const Item& it, const Beam& bm, const Vec3& p, const Vec3& u, float open) const {
    const std::vector<Vec3>& at = m_car->factory();
    const bool aIn = m_nodeItem[bm.a] >= 0 && carries((int)(&it - m_items.data()), m_nodeItem[bm.a]);
    const Vec3 r = at[aIn ? bm.a : bm.b] - p, out = at[aIn ? bm.b : bm.a] - p;
    if (length(cross(u, r)) < 0.08f) return true;
    const float shut = length(r - out);
    for (int k = 1; k <= 8; ++k) if (length(turned(u, open * 0.125f * (float)k, r) - out) < shut - 0.002f) return true;
    return false;
}

void CarParts::loosen(CarHybrid& car, Item& it) {
    SoftBody& b = car.body;
    for (int e : it.keep) {
        Beam& bm = b.beams[(size_t)e];
        for (int h : it.hinge) {      // only while the hinge it is part of holds
            const Beam& o = b.beams[(size_t)h];
            if (!o.broken && (o.a == bm.a || o.b == bm.a)) bm.broken = 0;
        }
        bm.rest = bm.rest0 = std::max(length(b.x[bm.b] - b.x[bm.a]), 1.0e-4f);
    }
    letSwing(car, it);
    it.state = PartState::Loose;
    it.swings = false;
    moveGlass((int)(&it - m_items.data()));
    CrashEvent e;
    e.type = CrashEventType::PartLoose;
    e.index = it.group;
    e.part = it.part;
    e.point = middle(it.nodes);
    car.events.push_back(e);
    if (!car.latticeAwake()) hang(car, it);
    // Its seal gives it a push: enough to stand it ajar against its friction.
    Vec3 p, u;
    if (it.slides) {
        if (it.swings) it.vel += std::sqrt(2.0f * kRailDrag * 0.02f);
        return;
    }
    bodyAxes(car, m_at);
    if (it.latch.empty() || !hingeLine(it, m_at, p, u)) return;
    float I = 0.0f;
    for (int n : it.nodes) I += b.nmass[(size_t)n] * lengthSq(cross(u, m_at[(size_t)n] - p));
    const float push = std::sqrt(2.0f * kHingeDrag * it.mass * kAjar / std::max(I, 1.0e-3f));
    if (it.swings) {
        // Into its nodes now: the lattice may wake before it swings a step.
        it.vel += push;
        place(car, it, it.pushed, it.turned);
        car.pushAsleep(it.pushed * -1.0f, it.turned * -1.0f);
        return;
    }
    if (!car.latticeAwake()) return;
    const Quat q = car.car.rotation();
    Vec3 given;
    for (int n : it.nodes) {
        const Vec3 dv = rotate(q, cross(u, m_at[(size_t)n] - p)) * push;
        b.v[(size_t)n] += dv;
        given += dv * b.nmass[(size_t)n];
    }
    float rest = 0.0f;
    for (int n = 0; n < b.nodeCount(); ++n) if (!carries((int)(&it - m_items.data()), m_nodeItem[(size_t)n])) rest += b.nmass[(size_t)n];
    for (int n = 0; n < b.nodeCount(); ++n)
        if (!carries((int)(&it - m_items.data()), m_nodeItem[(size_t)n]) && !b.gone(n)) b.v[(size_t)n] -= given * (1.0f / rest);
}

void CarParts::leave(CarHybrid& car, Item& it, bool tell) {
    const int self = (int)(&it - m_items.data()), at = (int)m_pieces.size();
    std::vector<int> nodes;
    for (int n : it.nodes) if (!car.body.gone(n)) nodes.push_back(n);
    if (tell) {
        const NodeMotion r = nodeMotion(car.body, nodes);
        const Vec3 off = r.v - (car.car.velocity() + cross(car.car.angularVel(), car.body.origin + r.c - car.car.position()));
        CrashEvent e;
        e.type = CrashEventType::PartOff;
        e.index = it.group;
        e.part = it.part;
        e.point = car.body.origin + r.c;
        e.value = length(off);
        e.dir = normalizeSafe(off, Vec3(0, 1, 0));
        car.events.push_back(e);
    }
    m_pieces.push_back(std::make_unique<SoftBody>());
    m_pieceItem.push_back(self);
    car.body.cutOut(nodes, *m_pieces.back(), m_map);
    for (int n : nodes) { m_where[(size_t)n].piece = at; m_where[(size_t)n].index = m_map[(size_t)n]; }
    m_pieceShape.emplace_back();
    m_pieceStill.push_back(0.0f);
    m_pieceHung.push_back(0.0f);
    m_map.clear();
    for (int i = 0; i < m_pieces.back()->nodeCount(); ++i) m_map.push_back(i);
    takeShape(*m_pieces.back(), m_map, m_pieceShape.back());
    m_world->add(m_pieces.back().get());
    car.partLeft(nodes);
    m_anyLoose = false;
    for (size_t k = 0; k < m_items.size(); ++k) {
        Item& o = m_items[k];
        if (carries(self, (int)k) && o.state != PartState::Off) {
            o.state = PartState::Off;
            o.piece = at;
            o.swings = false;
            moveGlass((int)k);
        }
        m_anyLoose |= o.state == PartState::Loose;
    }
}

void CarParts::addWheelBody(CarHybrid& car, int k, const Vec3& x, const Quat& q, const Vec3& v, const Vec3& w) {
    const AxleDef& ax = car.def.axles[(size_t)(k / 2)];
    std::vector<int> nodes;
    float m = 0.0f;
    for (int n = 0; n < car.body.nodeCount(); ++n)
        if (car.body.ngroup[(size_t)n] == car.lat.wheelGroup[k]) {
            nodes.push_back(n);
            m += car.asBuilt().nmass[(size_t)n];
        }
    RigidBody r;
    r.shape = RigidShapeKind::Wheel;
    r.radius = ax.tyreRadius;
    r.half = Vec3(0.5f * ax.tyreWidth * (ax.dual ? 2.15f : 1.0f), 0.0f, 0.0f);
    r.x = x; r.q = q; r.v = v; r.w = w;
    r.friction = 0.8f;
    r.restitution = 0.4f;
    r.rolling = 0.025f * r.radius;        // as a lever: a tyre's 0.015 and what drags behind it
    r.group = m_wheelGroup[k];
    rigidSetMass(r, m);
    // The whole station leaves, its arms being what tears: hub, disc and
    // knuckle go with it. By weight a car's 32 kg are 9 of tyre turning at 0.87
    // of the radius, 8 of rim at 0.6, 8 of disc and hub at 0.3 and the rest not
    // turning at all: 0.34 of m r^2. The cars' chassis have 0.26 to 0.37, a
    // truck's 180 kg on a drum come to 0.36.
    const float spin = 0.33f * ax.wheelMass * r.radius * r.radius;
    const float tilt = 0.5f * spin + m * r.half.x * r.half.x / 3.0f;
    r.invI = Vec3(1.0f / spin, 1.0f / tilt, 1.0f / tilt);
    m_wheelBody[k] = m_world->rigids().addBody(r);
    m_wheelGroup[k] = m_world->rigids().body(m_wheelBody[k]).group;
    m_wheelBehind[k] = 0.0f;
    for (int n : nodes) {
        Where& at = m_where[(size_t)n];
        at.piece = kOnWheel;
        at.index = k;
        // As it was built, its axle square to it: the nodes are 11 cm apart and
        // what is bent about them stayed on the car.
        at.at = car.factory()[(size_t)n] - car.factory()[(size_t)car.lat.hubOut[k]];
        m_wheelBehind[k] += at.at.x * car.asBuilt().nmass[(size_t)n] / m;
    }
}

void CarParts::wheelOff(CarHybrid& car, int k, bool tell) {
    std::vector<int> nodes;
    for (int n = 0; n < car.body.nodeCount(); ++n)
        if (car.body.ngroup[(size_t)n] == car.lat.wheelGroup[k]) nodes.push_back(n);
    const NodeMotion r = nodeMotion(car.body, nodes);
    const WheelState& ws = car.car.wheel(k);
    const Vec3 x = car.body.pos(car.lat.hubOut[k]);
    const Vec3 w = car.car.angularVel() + rotate(ws.rot, Vec3(1, 0, 0)) * ws.omega;
    if (tell) {
        const Vec3 off = r.v - (car.car.velocity() + cross(car.car.angularVel(), x - car.car.position()));
        CrashEvent e;
        e.type = CrashEventType::WheelOff;
        e.index = k;
        e.point = x;
        e.value = length(off);
        e.dir = normalizeSafe(off, Vec3(0, 1, 0));
        car.events.push_back(e);
    }
    addWheelBody(car, k, x, ws.rot, r.v, w);
    car.body.retire(nodes);
    car.partLeft(nodes);
}

// --------------------------------------------------------- glass and lamps ---
void CarParts::breakPane(CarHybrid& car, Pane& p, const Vec3* at) {
    if (p.state != GlassState::Whole) return;
    p.state = p.laminated ? GlassState::Cracked : GlassState::Burst;
    CrashEvent e;
    e.type = p.laminated ? CrashEventType::GlassCracked : CrashEventType::GlassBurst;
    e.index = p.glass;
    e.part = p.part;
    // Where it started: under the stone, or at the corner of the frame that
    // took the blow.
    e.point = at ? *at : (p.from >= 0 ? nodePos(p.from) : middle(p.frame));
    e.value = p.jerk;
    car.events.push_back(e);
}

void CarParts::breakLamp(CarHybrid& car, Lamp& l) {
    if (l.broken) return;
    l.broken = true;
    CrashEvent e;
    e.type = CrashEventType::LampBroken;
    e.index = l.lamp;
    e.part = l.part;
    e.point = middle({ l.n[0], l.n[1], l.n[2] });
    car.events.push_back(e);
}

void CarParts::moveGlass(int item) {
    for (Pane& p : m_panes) {
        if (p.carrier != item) continue;
        p.frame.clear();
        for (int n : m_items[(size_t)item].nodes) if (m_nodeItem[(size_t)n] == item) p.frame.push_back(n);
        p.beams.clear();
        p.rel.assign(p.frame.size(), Vec3());
        const bool off = m_items[(size_t)item].state == PartState::Off;
        const NodeMotion& h = m_car->hull();
        for (size_t k = 0; k < p.frame.size(); ++k) {
            const int n = p.frame[k];
            p.rel[k] = nodeVel(n);
            if (!off) p.rel[k] -= h.v + cross(h.w, m_car->body.x[(size_t)n] - h.c);
        }
    }
}

void CarParts::watch(CarHybrid& car, float dt) {
    const SoftBody& b = car.body;
    const NodeMotion& h = car.hull();
    auto against = [&](int n) { return b.v[(size_t)n] - (h.v + cross(h.w, b.x[(size_t)n] - h.c)); };
    m_mean += (car.car.velocity() - m_mean) * std::min(1.0f, dt / 0.1f);
    const float blow = length(car.car.velocity() - m_mean);
    for (Pane& p : m_panes) {
        if (p.state != GlassState::Whole) continue;
        if (p.carrier >= 0 && m_items[(size_t)p.carrier].state == PartState::Off) continue;
        for (size_t k = 0; k < p.frame.size(); ++k) {
            const int n = p.frame[k];
            if (b.gone(n)) continue;
            const Vec3 now = against(n);
            const float j = length(now - p.rel[k]);
            if (j > p.jerk) { p.jerk = j; if (j > 0.5f * (p.laminated ? crackJerk : burstJerk)) p.from = n; }
            p.rel[k] = now;
        }
        for (int e : p.beams) {
            const Beam& bm = b.beams[(size_t)e];
            const float s = std::fabs(bm.rest - bm.rest0) / bm.rest0;
            if (s <= p.stretch) continue;
            p.stretch = s;
            if (p.laminated && p.jerk <= 0.5f * crackJerk)       // it starts where the frame gave most
                p.from = std::find(p.frame.begin(), p.frame.end(), (int)bm.a) != p.frame.end() ? bm.a : bm.b;
        }
        bool bent = false;
        for (size_t k = 1; k < p.frame.size() && !bent; ++k)
            for (size_t q = 0; q < k && !bent; ++q) {
                const size_t m = (size_t)p.frame[k], n = (size_t)p.frame[q];
                if (b.gone((int)m) || b.gone((int)n)) continue;
                bent = std::fabs(length(b.x[m] - b.x[n]) - length(car.factory()[m] - car.factory()[n])) > (p.laminated ? crackBend : burstBend);
                if (bent && p.from < 0) p.from = (int)m;
            }
        p.bentFor = bent ? p.bentFor + dt : 0.0f;
        if (p.jerk > (p.laminated ? crackJerk : burstJerk) || p.bentFor > burstBendTime || (p.laminated && blow > crackBlow)) breakPane(car, p);
    }
    for (Lamp& l : m_lamps) {
        if (l.broken) continue;
        bool hit = false;
        // A car's lamp is found on a triangle its bumper has a corner of: a
        // bumper hung by one end moves off with that corner, not the lamp.
        auto adrift = [&](int n) { const int i = m_nodeItem[(size_t)n]; return i >= 0 && i != l.carrier && m_items[(size_t)i].state == PartState::Loose; };
        for (int k = 0; k < 3; ++k) {
            const int n = l.n[k], o = l.n[(k + 1) % 3];
            if (b.gone(n)) { hit = true; break; }     // torn out with the bumper it sat in
            if (adrift(n) || adrift(o)) { l.rel[k] = against(n); continue; }
            const Vec3 now = against(n);
            hit |= length(now - l.rel[k]) > lampJerk;
            l.rel[k] = now;
            if (!b.gone(o)) hit |= std::fabs(length(b.x[(size_t)o] - b.x[(size_t)n]) - l.side[k]) > lampBend;
        }
        if (hit) breakLamp(car, l);
    }
}

void CarParts::watchPieces(CarHybrid& car) {
    for (Pane& p : m_panes) {
        if (p.state != GlassState::Whole || p.carrier < 0) continue;
        const Item& it = m_items[(size_t)p.carrier];
        if (it.state != PartState::Off || !m_pieces[(size_t)it.piece]->awake()) continue;
        for (size_t k = 0; k < p.frame.size(); ++k) {
            const Vec3 now = nodeVel(p.frame[k]);
            if (length(now - p.rel[k]) > p.jerk) { p.jerk = length(now - p.rel[k]); p.from = p.frame[k]; }
            p.rel[k] = now;
        }
        if (p.jerk > (p.laminated ? crackJerk : burstJerk)) breakPane(car, p);
    }
}

// ---------------------------------------------------------------- swinging ---
void CarParts::bodyAxes(const CarHybrid& car, std::vector<Vec3>& at) const {
    const Quat qi = conjugate(car.car.rotation());
    const Vec3 c = car.car.position() - car.body.origin;
    at.resize((size_t)car.body.nodeCount());
    for (size_t i = 0; i < at.size(); ++i) at[i] = rotate(qi, car.body.x[i] - c);
}

bool CarParts::hingeLine(const Item& it, const std::vector<Vec3>& at, Vec3& p, Vec3& u) const {
    const int self = (int)(&it - m_items.data());
    const PartJoint& j = m_car->def.parts[(size_t)it.part].joint;
    int n[16];
    int count = 0;
    auto collect = [&](const std::vector<int>& beams) {
        for (int e : beams) {
            const Beam& bm = m_car->body.beams[(size_t)e];
            if (bm.broken) continue;
            const int in = m_nodeItem[bm.a] >= 0 && carries(self, m_nodeItem[bm.a]) ? bm.a : bm.b;
            if (count < 16 && std::find(n, n + count, in) == n + count) n[count++] = in;
        }
    };
    collect(it.hinge);
    const bool onLatch = count == 0;
    if (onLatch) collect(it.latch);
    if (count == 0) return false;
    // Which way it opens: about the hinges as the def says, about the latch
    // (the far edge) the other way.
    Vec3 opens = j.kind == HoldKind::Hinged ? j.axis * (j.open < 0.0f ? -1.0f : 1.0f) : Vec3(0, 1, 0);
    if (onLatch) opens = opens * -1.0f;
    float far = 0.0f;
    int a = n[0], b = n[0];
    for (int i = 0; i < count; ++i)
        for (int k = i + 1; k < count; ++k) {
            const float d = length(at[(size_t)n[k]] - at[(size_t)n[i]]);
            if (d > far) { far = d; a = n[i]; b = n[k]; }
        }
    p = at[(size_t)a];
    if (far < 0.05f && j.kind != HoldKind::Hinged) {
        // By one bolt: it comes down about whatever way its weight takes it.
        Vec3 c;
        float m = 0.0f;
        for (int i : it.nodes) { c += at[(size_t)i] * m_car->asBuilt().nmass[(size_t)i]; m += m_car->asBuilt().nmass[(size_t)i]; }
        u = normalizeSafe(cross(c / std::max(m, 1.0e-4f) - p, Vec3(0, -1, 0)), Vec3(0, 0, 1));
        return true;
    }
    if (far < 0.05f) { u = normalizeSafe(opens, Vec3(0, 1, 0)); return true; }   // by one corner
    u = (at[(size_t)b] - at[(size_t)a]) * (1.0f / far);
    for (int i = 0; i < count; ++i) {
        const Vec3 r = at[(size_t)n[i]] - p;
        if (length(r - u * dot(r, u)) > 0.05f) return false;    // held at three corners
    }
    if (dot(u, opens) < 0.0f) u = u * -1.0f;
    return true;
}

// How far along its rails a sliding part is from where it was built, and which
// way they run (body axes).
float CarParts::slid(const Item& it, const std::vector<Vec3>& at, Vec3& u) const {
    const PartJoint& j = m_car->def.parts[(size_t)it.part].joint;
    u = normalizeSafe(j.axis * (j.open < 0.0f ? -1.0f : 1.0f), Vec3(0, 1, 0));
    return dot(outOfPlace(it, at), u);
}

Vec3 CarParts::outOfPlace(const Item& it, const std::vector<Vec3>& at) const {
    Vec3 d;
    for (int n : it.nodes) d += (at[(size_t)n] - m_car->factory()[(size_t)n]) * (m_car->asBuilt().nmass[(size_t)n] / it.mass);
    return d;
}

float CarParts::toShut(const Item& it, const std::vector<Vec3>& at, const Vec3& p, const Vec3& u) const {
    // The line as built, by whichever of the item's nodes is on it now.
    const std::vector<Vec3>& was = m_car->factory();
    int on = it.nodes[0];
    float bd = 1.0e30f;
    for (int n : it.nodes) {
        const float d = lengthSq(at[(size_t)n] - p);
        if (d < bd) { bd = d; on = n; }
    }
    Vec3 r1, r0;
    for (int n : it.nodes) {
        const float m = m_car->asBuilt().nmass[(size_t)n];
        r1 += (at[(size_t)n] - p) * m;
        r0 += (was[(size_t)n] - was[(size_t)on]) * m;
    }
    return angleAbout(u, r1, r0);
}

// The lattice has gone to sleep under a loose part: from here it is a rigid
// thing on its hinge line, moving as its nodes were.
void CarParts::hang(CarHybrid& car, Item& it) {
    const SoftBody& b = car.body;
    std::vector<Vec3>& at = car.rest();
    it.swings = it.slides || hingeLine(it, at, it.p, it.u);
    it.resting = false;
    it.still = 0.0f;
    it.ang = it.vel = 0.0f;
    it.pushed = it.turned = Vec3();
    if (!it.swings) return;
    it.base.clear();
    if (it.slides) {
        const float s = slid(it, at, it.u);
        bool whole = true;
        for (int e : it.hinge) whole = whole && !b.beams[(size_t)e].broken;
        it.swings = whole && length(outOfPlace(it, at) - it.u * s) < kRailBent;
        if (!it.swings) return;
        it.inertia = it.mass;
        for (size_t k = 0; k < it.nodes.size(); ++k) {
            it.base.push_back(at[(size_t)it.nodes[k]]);
            it.vel += dot(it.rel[k], it.u) * b.nmass[(size_t)it.nodes[k]] / it.mass;
        }
        it.lo = std::min(-s, 0.0f);
        it.hi = std::max(std::fabs(car.def.parts[(size_t)it.part].joint.open) - s, 0.0f);
        return;
    }
    float L = 0.0f;
    it.inertia = 0.0f;
    for (size_t k = 0; k < it.nodes.size(); ++k) {
        const int n = it.nodes[k];
        const Vec3 r = at[(size_t)n] - it.p, arm = cross(it.u, r);
        it.base.push_back(at[(size_t)n]);
        it.inertia += b.nmass[(size_t)n] * lengthSq(arm);
        L += b.nmass[(size_t)n] * dot(it.rel[k], arm);
    }
    if (it.inertia < 1.0e-4f) { it.swings = false; return; }
    it.vel = L / it.inertia;
    it.shut = toShut(it, at, it.p, it.u);
    // How far it can go either way: until one of the beams between it and the
    // body is squeezed or stretched past what it is now and past its slack.
    const int self = (int)(&it - m_items.data());
    if (!it.bolted && !it.latch.empty() && it.shut > kRammed) { it.swings = false; return; }
    auto opens = [&](float a) { return a > std::max(it.shut, 0.0f); };
    auto free = [&](float a) {
        const Quat q = Quat::axisAngle(it.u, a);
        for (int e : it.stops) {
            const Beam& bm = b.beams[(size_t)e];
            if (bm.broken) continue;
            const bool aIn = m_nodeItem[bm.a] >= 0 && carries(self, m_nodeItem[bm.a]);
            const Vec3 in = at[aIn ? bm.a : bm.b], out = at[aIn ? bm.b : bm.a];
            const float now = length(in - out), then = length(it.p + rotate(q, in - it.p) - out);
            const float lo = bm.kind == BeamKind::Support ? bm.rest : bm.rest0 * bm.lmin;
            if (then < std::min(lo, now) - (bm.kind == BeamKind::Support && opens(a) ? kGive : 0.002f)) return false;
            if (bm.kind == BeamKind::Limit && then > std::max(bm.rest0 * bm.lmax, now) + 0.002f) return false;
        }
        return true;
    };
    auto stop = [&](float to, float otherwise) {
        const float step = to > 0.0f ? 0.02f : -0.02f;
        for (float a = step; std::fabs(a) <= std::fabs(to); a += step) {
            if (free(a)) continue;
            float ok = a - step, no = a;
            for (int k = 0; k < 6; ++k) { const float m = 0.5f * (ok + no); (free(m) ? ok : no) = m; }
            return ok;
        }
        return otherwise;
    };
    const PartJoint& j = car.def.parts[(size_t)it.part].joint;
    if (it.bolted) {                          // hangs either way
        it.lo = stop(-1.6f, -1.6f);
        it.hi = stop(1.6f, 1.6f);
        return;
    }
    const float open = j.kind == HoldKind::Hinged ? std::fabs(j.open) : 1.2f;
    it.lo = stop(std::min(it.shut, 0.0f) - 0.3f, std::min(it.shut, 0.0f));
    it.hi = stop(std::max(it.shut + open, 0.0f) + 0.3f, std::max(it.shut + open, 0.0f));
}

// Its nodes where its angle puts them, and its momentum against the car.
void CarParts::place(CarHybrid& car, Item& it, Vec3& lin, Vec3& ang) const {
    SoftBody& b = car.body;
    const Quat q = car.car.rotation(), turn = Quat::axisAngle(it.u, it.ang);
    const Vec3 c = car.car.position() - b.origin, v = car.car.velocity(), w = car.car.angularVel(), spin = it.u * it.vel;
    lin = ang = Vec3();
    for (size_t k = 0; k < it.nodes.size(); ++k) {
        const int n = it.nodes[k];
        const Vec3 r = rotate(turn, it.base[k] - it.p);
        const Vec3 x = it.slides ? it.base[k] + it.u * it.ang : it.p + r, rel = it.slides ? spin : cross(spin, r);
        car.rest()[(size_t)n] = x;
        const Vec3 rw = rotate(q, x), relw = rotate(q, rel);
        b.x[(size_t)n] = b.xp[(size_t)n] = c + rw;
        b.v[(size_t)n] = v + cross(w, rw) + relw;
        lin += relw * b.nmass[(size_t)n];
        ang += cross(rw, relw) * b.nmass[(size_t)n];
    }
    // Its rollers hold it where it now is when the lattice next wakes.
    if (it.slides)
        for (const std::vector<int>* beams : { &it.hinge, &it.keep, &it.stops })
            for (int e : *beams) {
                Beam& bm = b.beams[(size_t)e];
                if (!bm.broken) bm.rest = std::max(length(b.x[bm.b] - b.x[bm.a]), 1.0e-4f);
            }
}

void CarParts::swing(CarHybrid& car, Item& it, const Vec3& accel, const Vec3& spinAccel, float dt) {
    if (!it.swings) return;
    const Vec3 V = car.car.velocity(), W = car.car.angularVel();
    if (it.resting) {
        if (lengthSq(V) < sq(0.02f) && lengthSq(W) < sq(0.02f)) return;
        it.resting = false;
        it.still = 0.0f;
    }
    // In the car's axes, which speed up and turn: gravity less the car's own
    // acceleration at each node. (The Coriolis pull has no moment about the
    // line the thing turns on.)
    const Quat qi = conjugate(car.car.rotation());
    const Vec3 g = rotate(qi, m_world->gravity - accel), w = rotate(qi, W), al = rotate(qi, spinAccel), vb = rotate(qi, V);
    const std::vector<Vec3>& at = car.rest();
    float T = 0.0f;
    for (int n : it.nodes) {
        const Vec3 x = at[(size_t)n];
        const Vec3 a = g - cross(al, x) - cross(w, cross(w, x));
        T += car.body.nmass[(size_t)n] * dot(it.slides ? a : cross(x - it.p, a), it.u);
    }
    const bool hood = car.def.parts[(size_t)it.part].kind == PartKind::Hood;
    Vec3 air, airT;
    if (!it.slides) for (int t : it.tris) {   // on its rails it stays flush: the air goes by
        const SoftTri& tr = car.body.tris[(size_t)t];
        const Vec3 pa = at[tr.a], pb = at[tr.b], pc = at[tr.c], m = (pa + pb + pc) * (1.0f / 3.0f);
        const Vec3 f = airOnPanel(pa, pb, pc, vb + cross(w, m), cross(it.u * it.vel, m - it.p), it.p, it.u, it.shut - it.ang, hood);
        T += dot(cross(m - it.p, f), it.u);
        air += f;
        airT += cross(m, f);
    }
    it.vel += T / it.inertia * dt;
    const float drag = it.slides ? kRailDrag * dt : ((it.bolted ? kBentDrag : kHingeDrag) * it.mass + wedged(it, at, it.p, it.u, false)) / it.inertia * dt;
    it.vel = std::fabs(it.vel) <= drag ? 0.0f : it.vel - (it.vel > 0.0f ? drag : -drag);
    it.ang += it.vel * dt;
    const bool low = it.ang < it.lo, high = it.ang > it.hi;
    if (low || high) {
        it.ang = low ? it.lo : it.hi;
        if (low ? it.vel < 0.0f : it.vel > 0.0f) {
            float reach = 0.0f;
            for (const Vec3& p : it.base) reach = std::max(reach, it.slides ? 1.0f : length(cross(it.u, p - it.p)));
            if (std::fabs(it.vel) * reach > kSlam) car.wakeNow();
            else it.vel = std::fabs(it.vel) * reach < 0.1f ? 0.0f : -kStopBounce * it.vel;
        }
    }
    it.still = std::fabs(it.vel) < 0.01f ? it.still + dt : 0.0f;
    it.resting = it.still > 0.5f;
    Vec3 lin, ang;
    place(car, it, lin, ang);
    const Quat q = car.car.rotation();
    car.pushAsleep(it.pushed - lin + rotate(q, air) * dt, it.turned - ang + rotate(q, airT) * dt);
    it.pushed = lin;
    it.turned = ang;
}

// ------------------------------------------------------------------- steps ---
void CarParts::beforeStep(CarHybrid& car, float dt) {
    SoftBody& b = car.body;
    if (m_anyLoose && car.latticeAwake()) {
        bodyAxes(car, m_at);
        const Quat q = car.car.rotation(), qi = conjugate(q);
        const Vec3 vb = rotate(qi, car.car.velocity()), wb = rotate(qi, car.car.angularVel());
        // What the hinge does to the part it does to the car.
        auto rub = [&](const Item& it, const Vec3& torque) {
            twist(b, it.nodes, rotate(q, torque));
            twist(b, car.hullNodes(), rotate(q, torque * -1.0f));
        };
        for (Item& it : m_items) {
            if (it.state != PartState::Loose) continue;
            dampInside(b, it.nodes, car.internalDamping);
            if (!it.tris.empty()) keepShape(b, it.nodes, it.shape);
            Vec3 p, u;
            const bool line = !it.slides && hingeLine(it, m_at, p, u);
            const float grip = (it.bolted ? kBentDrag : kHingeDrag) * it.mass + (line ? wedged(it, m_at, p, u, false) : 0.0f);
            if (it.bolted) {
                // On one bolt of a bent bracket, which gives with friction
                // whichever way it is turned.
                Vec3 pin, L;
                float I = 0.0f;
                int held = 0;
                for (int e : it.hinge) {
                    const Beam& bm = b.beams[(size_t)e];
                    if (bm.broken) continue;
                    pin += m_at[(size_t)(m_nodeItem[bm.a] >= 0 && carries((int)(&it - m_items.data()), m_nodeItem[bm.a]) ? bm.a : bm.b)];
                    ++held;
                }
                if (held > 0) pin = pin * (1.0f / (float)held);
                for (size_t k = 0; k < it.nodes.size() && held > 0; ++k) {
                    const Vec3 arm = m_at[(size_t)it.nodes[k]] - pin;
                    I += b.nmass[(size_t)it.nodes[k]] * lengthSq(arm);
                    L += cross(arm, it.rel[k]) * b.nmass[(size_t)it.nodes[k]];
                }
                const float now = length(L);
                if (I > 1.0e-5f && now > 1.0e-6f) rub(it, L * (-std::min(now / dt, grip) / now));
            } else if (line && !it.hinge.empty()) {
                // Friction in the hinge, up to what would stop it this step.
                float I = 0.0f, L = 0.0f;
                for (size_t k = 0; k < it.nodes.size(); ++k) {
                    const Vec3 arm = cross(u, m_at[(size_t)it.nodes[k]] - p);
                    I += b.nmass[(size_t)it.nodes[k]] * lengthSq(arm);
                    L += b.nmass[(size_t)it.nodes[k]] * dot(it.rel[k], arm);
                }
                if (I > 1.0e-3f) rub(it, u * clampf(-L / dt, -grip, grip));
            }
            const float shut = line ? toShut(it, m_at, p, u) : 0.0f;
            const bool hood = car.def.parts[(size_t)it.part].kind == PartKind::Hood;
            for (int t : it.tris) {
                const SoftTri& tr = b.tris[(size_t)t];
                const Vec3 v = (b.v[tr.a] + b.v[tr.b] + b.v[tr.c]) * (1.0f / 3.0f);
                Vec3 f;
                if (line) {
                    const Vec3 pa = m_at[tr.a], pb = m_at[tr.b], pc = m_at[tr.c];
                    const Vec3 here = vb + cross(wb, (pa + pb + pc) * (1.0f / 3.0f));
                    f = rotate(q, airOnPanel(pa, pb, pc, here, rotate(qi, v) - here, p, u, shut, hood));
                } else {
                    f = airOn(b.x[tr.a], b.x[tr.b], b.x[tr.c], v);
                }
                for (int n : { (int)tr.a, (int)tr.b, (int)tr.c }) b.addForce(n, f * (1.0f / 3.0f));
            }
        }
    }
    pushWheels();
    for (auto& pp : m_pieces) {
        SoftBody& s = *pp;
        if (!s.awake()) continue;
        m_map.clear();
        for (int i = 0; i < s.nodeCount(); ++i) m_map.push_back(i);
        dampInside(s, m_map, car.internalDamping);
        // A door does not stand on its edge: its weight is behind its skin.
        const size_t at = (size_t)(&pp - m_pieces.data());
        const Item& it = m_items[(size_t)m_pieceItem[at]];
        if (!it.tris.empty()) keepShape(s, m_map, m_pieceShape[at]);
        // Hung by an edge on something it rubs there, or it swings for a minute.
        if (s.touching() > 0 && s.maxSpeed() < 0.5f)
            for (int i = 0; i < s.nodeCount(); ++i) s.addForce(i, s.v[(size_t)i] * (-0.3f * s.nmass[(size_t)i]));
        if (it.behind != 0.0f) {
            Vec3 n;
            for (const SoftTri& tr : s.tris) n += cross(s.x[tr.b] - s.x[tr.a], s.x[tr.c] - s.x[tr.a]);
            twist(s, m_map, cross(normalizeSafe(n, Vec3()) * it.behind, m_world->gravity * s.mass()));
        }
        for (const SoftTri& tr : s.tris) {
            const Vec3 f = airOn(s.x[tr.a], s.x[tr.b], s.x[tr.c], (s.v[tr.a] + s.v[tr.b] + s.v[tr.c]) * (1.0f / 3.0f));
            for (int n : { (int)tr.a, (int)tr.b, (int)tr.c }) s.addForce(n, f * (1.0f / 3.0f));
        }
    }
}

// The air takes a wheel's speed as much as its tyre does, and the hub still
// bolted to it makes it lean: it runs in a curve and falls over in the end.
void CarParts::pushWheels() {
    for (int k = 0; k < m_car->lat.wheels; ++k) {
        if (m_wheelBody[k] < 0) continue;
        RigidBody& r = m_world->rigids().body(m_wheelBody[k]);
        if (!r.awake) continue;
        const Vec3 axle = rotate(r.q, Vec3(1, 0, 0));
        r.force += r.v * (-0.5f * kAir * kPlate * 0.7f * 4.0f * r.radius * r.half.x * length(r.v));
        r.torque += cross(axle * m_wheelBehind[k], m_world->gravity * (1.0f / r.invMass));
    }
}

// Two things that lie against each other wake each other: the one still awake
// starts the other's clock again as soon as it sleeps. Counted here, over any
// waking, they are both ready in the same step sooner or later and go together.
// Those that touch are the world's to put to sleep, all of them at once.
void CarParts::settlePieces(float dt) {
    for (size_t k = 0; k < m_pieces.size(); ++k) {
        SoftBody& s = *m_pieces[k];
        if (!s.awake() || s.touching() > 0) continue;
        m_pieceStill[k] = s.maxSpeed() < s.sleepSpeed ? m_pieceStill[k] + dt : 0.0f;
        if (m_pieceStill[k] > s.sleepTime) s.sleep();
    }
}

// Is there the ground, or something level enough to lie on, under the middle of it?
bool CarParts::liesOn(const SoftBody& below, const SoftBody& piece) const {
    const Vec3 c = piece.centerOfMass() - below.origin;
    float low = c.y;
    for (int i = 0; i < piece.nodeCount(); ++i) low = std::min(low, piece.pos(i).y - below.origin.y - piece.radius[(size_t)i]);
    SurfaceHit hit;
    if (m_world->statics().raycast(piece.centerOfMass(), below.origin + Vec3(c.x, low - 0.05f, c.z), hit)) return true;
    for (const SoftTri& t : below.tris) {
        if (t.bits & TriGone) continue;
        const Vec3 &p = below.x[t.a], &q = below.x[t.b], &r = below.x[t.c];
        const Vec3 n = cross(q - p, r - p);
        if (std::fabs(n.y) < 0.5f * length(n) || n.y == 0.0f) continue;
        const float s = ((q.x - p.x) * (c.z - p.z) - (q.z - p.z) * (c.x - p.x)) / -n.y;
        const float u = ((c.x - p.x) * (r.z - p.z) - (c.z - p.z) * (r.x - p.x)) / -n.y;
        if (s < 0.0f || u < 0.0f || s + u > 1.0f) continue;
        const float y = p.y + (q.y - p.y) * u + (r.y - p.y) * s;
        if (y < c.y + 0.05f && y > low - 0.15f) return true;
    }
    return false;
}

// What has come off and hangs on the car's side by an edge that caught on
// another is let go. On the car's roof or in the road it is let be, and so is
// what a wall pins there.
void CarParts::dropHung(CarHybrid& car, float dt) {
    const float kHung = 0.2f, kAlong = 0.5f;       // s, m/s
    for (size_t k = 0; k < m_pieces.size(); ++k) {
        const SoftBody& s = *m_pieces[k];
        if (!s.awake()) continue;
        const Vec3 v = s.momentum() * (1.0f / s.mass()), at = s.centerOfMass() - car.car.position();
        const Vec3 along = car.car.velocity() + cross(car.car.angularVel(), at);
        const bool hung = s.touching() > 0 && s.contactCount() == s.touching() && lengthSq(v - along) < sq(kAlong) && !liesOn(car.body, s);
        m_pieceHung[k] = hung ? m_pieceHung[k] + dt : 0.0f;
        if (m_pieceHung[k] < kHung) continue;
        m_pieceHung[k] = 0.0f;
        m_world->skins().unhook(&car.body, &s);
    }
}

void CarParts::afterStep(CarHybrid& car, float dt) {
    const SoftBody& b = car.body;
    if (car.latticeAwake()) {
        if (!m_awake) {
            for (Pane& p : m_panes)
                if (p.carrier < 0 || m_items[(size_t)p.carrier].state != PartState::Off) p.rel.assign(p.frame.size(), Vec3());
            for (Lamp& l : m_lamps) l.rel[0] = l.rel[1] = l.rel[2] = Vec3();
            for (Item& it : m_items) if (it.state == PartState::Loose) takeShape(b, it.nodes, it.shape);
            m_awake = true;
            m_mean = car.car.velocity();
        }
        watch(car, dt);
        for (size_t k = 0; k < car.events.size(); ++k) {        // breaking adds to them
            const CrashEvent e = car.events[k];
            if (e.type == CrashEventType::Scrape || e.type == CrashEventType::Hit) touched(car, e.point, e.value);
        }
        auto torn = [&](const std::vector<int>& beams) {
            for (int e : beams) if (!b.beams[(size_t)e].broken) return false;
            return true;
        };
        for (Item& it : m_items) {
            if (it.state == PartState::Off) continue;
            const bool fastened = !it.hinge.empty() || !it.latch.empty();
            // The def gives a part one latch; the lattice lays it as half a
            // latch on each node of the shut edge. Torn off one of them it has
            // let go of its striker, and half a latch holds nothing shut.
            if (it.state == PartState::On && !torn(it.latch))
                for (int e : it.latch)
                    if (m_car->body.beams[(size_t)e].broken) { unlatch(it.part); break; }
            const bool hingeGone = torn(it.hinge), latchGone = torn(it.latch);
            if (fastened ? hingeGone && latchGone : !it.press.empty() && torn(it.press)) leave(car, it, true);
            else if (it.state == PartState::On && ((hingeGone && !it.hinge.empty()) || (latchGone && !it.latch.empty())))
                loosen(car, it);
            else if (it.bolted) {
                unzip(car, it);
                if (it.state != PartState::On) continue;
                cornerIn(car, it);
                int cut = 0;
                for (int e : it.hinge) cut += b.beams[(size_t)e].broken != 0;
                if (cut != it.cut && byOneEnd(car, it)) loosen(car, it);
                it.cut = cut;
            }
        }
        for (int k = 0; k < car.lat.wheels; ++k)
            if (car.wheel(k).lost && !car.wheel(k).gone) wheelOff(car, k, true);
        if (m_anyLoose) {
            const NodeMotion& h = car.hull();
            const Quat qi = conjugate(car.car.rotation());
            for (Item& it : m_items) {
                if (it.state != PartState::Loose) continue;
                for (size_t k = 0; k < it.nodes.size(); ++k) {
                    const int n = it.nodes[k];
                    it.rel[k] = rotate(qi, b.v[(size_t)n] - (h.v + cross(h.w, b.x[(size_t)n] - h.c)));
                }
                Vec3 all;
                for (size_t k = 0; k < it.nodes.size(); ++k) all += it.rel[k] * (b.nmass[(size_t)it.nodes[k]] / it.mass);
                it.still = lengthSq(all) < sq(0.03f) ? it.still + dt : 0.0f;
            }
        }
    } else {
        if (m_awake) {
            // The car has just gone to sleep. What lies beside it and is still
            // goes with it: two neighbours that wake each other never sleep
            // unless they do it together.
            m_awake = false;
            for (Item& it : m_items) {
                if (it.state != PartState::Loose) continue;
                // Come to rest on whatever it lies against, the road included,
                // it stays: only the lattice knows that is there.
                const bool settled = it.still > 0.2f || car.propped();
                hang(car, it);
                it.resting = settled;
            }
            for (auto& p : m_pieces) {
                if (!p->awake()) continue;
                bool still = p->maxSpeed() < 2.0f * p->sleepSpeed;
                if (!still && car.gaveUp()) still = length(p->momentum()) < 0.3f * p->mass();
                if (still) p->sleep();
            }
            RigidSet& rs = m_world->rigids();
            for (int k = 0; k < car.lat.wheels; ++k) {
                if (m_wheelBody[k] < 0) continue;
                const RigidBody& r = rs.body(m_wheelBody[k]);
                if (r.awake && length(r.v) < rs.sleepSpeed && length(r.w) < rs.sleepSpin) rs.sleepGroup(r.group);
            }
            m_pv = car.car.velocity();
            m_pw = car.car.angularVel();
        }
        if (m_anyLoose) {
            Vec3 a = (car.car.velocity() - m_pv) * (1.0f / dt), al = (car.car.angularVel() - m_pw) * (1.0f / dt);
            // No car asleep pulls 20 g: it has been put somewhere else.
            if (lengthSq(a) > sq(200.0f) || lengthSq(al) > sq(200.0f)) a = al = Vec3();
            m_pv = car.car.velocity();
            m_pw = car.car.angularVel();
            for (Item& it : m_items) if (it.state == PartState::Loose) swing(car, it, a, al, dt);
        }
    }
    if (!m_pieces.empty()) {
        watchPieces(car);
        dropHung(car, dt);
        settlePieces(dt);
    }
}

// ------------------------------------------------------------- saved games ---
void CarParts::save(std::vector<float>& out) const {
    auto put = [&](const Vec3& p) { out.push_back(p.x); out.push_back(p.y); out.push_back(p.z); };
    out.push_back((float)m_items.size());
    out.push_back((float)m_panes.size());
    out.push_back((float)m_lamps.size());
    put(m_mean);
    for (const Item& it : m_items) {
        out.push_back((float)it.state);
        out.push_back((float)it.piece);
        out.push_back(it.vel);
        out.push_back(it.resting ? 1.0f : 0.0f);
        // The shape it springs back to, as it is turned now: caught in mid
        // flutter it is not the one it has this moment.
        if (it.state == PartState::Loose && m_awake) for (const Vec3& p : it.shape.at) put(rotate(it.shape.q, p));
    }
    // The beams laid here, which the car does not know of.
    const SoftBody& b = m_car->body;
    for (int e = m_car->asBuilt().beamCount(); e < b.beamCount(); ++e) {
        out.push_back((float)b.beams[(size_t)e].broken);
        out.push_back(b.beams[(size_t)e].rest);
        out.push_back(b.beams[(size_t)e].rest0);
    }
    for (const Pane& p : m_panes) { out.push_back((float)p.state); out.push_back(p.stretch); out.push_back(p.jerk); out.push_back(p.bentFor); }
    for (const Lamp& l : m_lamps) out.push_back(l.broken ? 1.0f : 0.0f);
    out.push_back((float)m_pieces.size());
    for (size_t k = 0; k < m_pieces.size(); ++k) {
        const SoftBody& s = *m_pieces[k];
        out.push_back((float)m_pieceItem[k]);
        out.push_back(s.awake() ? 1.0f : 0.0f);
        put(s.origin);
        out.push_back((float)s.nodeCount());
        for (size_t n = 0; n < m_where.size(); ++n) {
            if (m_where[n].piece != (int)k) continue;
            out.push_back((float)n);
            put(s.x[(size_t)m_where[n].index]);
            put(s.v[(size_t)m_where[n].index]);
            put(rotate(m_pieceShape[k].q, m_pieceShape[k].at[(size_t)m_where[n].index]));
        }
        out.push_back((float)s.beamCount());
        for (const Beam& bm : s.beams) {
            out.push_back((float)bm.broken);
            out.push_back(bm.rest);
            out.push_back(bm.yc);
            out.push_back(bm.yt);
        }
        for (const SoftFold& f : s.folds) { out.push_back(f.sb); out.push_back(f.sc); out.push_back(f.gap); }
        m_world->skins().save(&m_car->body, &s, out);
        for (size_t j = 0; j < k; ++j) m_world->skins().save(m_pieces[j].get(), &s, out);
    }
    for (int k = 0; k < m_car->lat.wheels; ++k) {
        out.push_back(m_wheelBody[k] >= 0 ? 1.0f : 0.0f);
        if (m_wheelBody[k] < 0) continue;
        const RigidBody& r = m_world->rigids().body(m_wheelBody[k]);
        put(r.x);
        out.push_back(r.q.x); out.push_back(r.q.y); out.push_back(r.q.z); out.push_back(r.q.w);
        put(r.v);
        put(r.w);
        out.push_back(r.awake ? 1.0f : 0.0f);
    }
}

bool CarParts::load(CarHybrid& car, const float* in, int count) {
    const float* end = in + count;
    bool ok = true;
    auto num = [&]() { if (in >= end) { ok = false; return 0.0f; } return *in++; };
    auto vec = [&]() { Vec3 p; p.x = num(); p.y = num(); p.z = num(); return p; };
    if (num() != (float)m_items.size() || num() != (float)m_panes.size() || num() != (float)m_lamps.size()) return false;
    m_mean = vec();
    std::vector<float> vel;
    std::vector<char> rests;
    std::vector<std::vector<Vec3>> shape(m_items.size());
    for (Item& it : m_items) {
        it.state = (PartState)(int)num();
        it.piece = (int)num();
        vel.push_back(num());
        rests.push_back(num() != 0.0f);
        if (it.state == PartState::Loose && car.latticeAwake())
            for (size_t i = 0; i < it.nodes.size(); ++i) shape[(size_t)(&it - m_items.data())].push_back(vec());
    }
    for (int e = car.asBuilt().beamCount(); e < car.body.beamCount(); ++e) {
        Beam& bm = car.body.beams[(size_t)e];
        bm.broken = (uint8_t)num();
        bm.rest = num();
        bm.rest0 = num();
    }
    car.body.beamsChanged();
    for (Pane& p : m_panes) { p.state = (GlassState)(int)num(); p.stretch = num(); p.jerk = num(); p.bentFor = num(); }
    for (Lamp& l : m_lamps) l.broken = num() != 0.0f;
    const int pieces = (int)num();
    for (int k = 0; k < pieces && ok; ++k) {
        m_pieceItem.push_back((int)num());
        const bool awake = num() != 0.0f;
        const Vec3 origin = vec();
        const int n = (int)num();
        std::vector<int> nodes;
        std::vector<Vec3> x, v, shaped;
        for (int i = 0; i < n && ok; ++i) {
            nodes.push_back((int)num());
            x.push_back(vec());
            v.push_back(vec());
            shaped.push_back(vec());
            ok = ok && nodes.back() >= 0 && nodes.back() < car.body.nodeCount();
        }
        if (!ok) return false;
        // Cut from a car as built, then bent as it was.
        SoftBody whole = car.asBuilt();
        m_pieces.push_back(std::make_unique<SoftBody>());
        SoftBody& s = *m_pieces.back();
        whole.cutOut(nodes, s, m_map);
        s.origin = origin;
        for (int i = 0; i < n; ++i) {
            const int at = m_map[(size_t)nodes[(size_t)i]];
            s.x[(size_t)at] = s.xp[(size_t)at] = x[(size_t)i];
            s.v[(size_t)at] = v[(size_t)i];
            m_where[(size_t)nodes[(size_t)i]].piece = k;
            m_where[(size_t)nodes[(size_t)i]].index = at;
        }
        if (num() != (float)s.beamCount()) return false;
        for (Beam& bm : s.beams) { bm.broken = (uint8_t)num(); bm.rest = num(); bm.yc = num(); bm.yt = num(); }
        for (SoftFold& f : s.folds) { f.sb = num(); f.sc = num(); f.gap = num(); }
        s.beamsChanged();
        m_pieceShape.emplace_back();
        m_pieceStill.push_back(0.0f);
        m_pieceHung.push_back(0.0f);
        m_pieceShape.back().at.resize((size_t)n);
        for (int i = 0; i < n; ++i) m_pieceShape.back().at[(size_t)m_map[(size_t)nodes[(size_t)i]]] = shaped[(size_t)i];
        m_map.clear();
        for (int i = 0; i < n; ++i) m_map.push_back(i);
        if (!awake) s.sleep();
        m_world->add(&s);
        for (int j = -1; j < k; ++j)
            if (!(in = m_world->skins().load(j < 0 ? &car.body : m_pieces[(size_t)j].get(), &s, in, end))) return false;
    }
    for (int k = 0; k < car.lat.wheels && ok; ++k) {
        if (num() == 0.0f) continue;
        const Vec3 x = vec();
        Quat q;
        q.x = num(); q.y = num(); q.z = num(); q.w = num();
        const Vec3 v = vec(), w = vec();
        addWheelBody(car, k, x, q, v, w);
        if (num() == 0.0f) m_world->rigids().sleepGroup(m_wheelGroup[k]);
    }
    if (!ok || in != end) return false;
    for (const Item& it : m_items)
        if (it.state == PartState::Off && (it.piece < 0 || it.piece >= pieces)) return false;
    m_awake = car.latticeAwake();
    for (size_t i = 0; i < m_items.size(); ++i) {
        Item& it = m_items[i];
        if (it.state == PartState::On) continue;
        if (it.state == PartState::Loose) {
            letSwing(car, it);
            if (m_awake) it.shape.at = shape[i];
            else {
                hang(car, it);
                it.vel = vel[i];
                it.resting = rests[i] != 0;
                place(car, it, it.pushed, it.turned);
            }
        }
        moveGlass((int)i);
    }
    m_pv = car.car.velocity();
    m_pw = car.car.angularVel();
    return true;
}

} // namespace pm
