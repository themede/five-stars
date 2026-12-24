// =============================================================================
//  CarHybrid.cpp - see CarHybrid.h.
// =============================================================================
#include "CarHybrid.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "../vehicle/Locators.h"
#include "VehicleLattice.h"

namespace pm {

CarDims carDims(const ChassisSpec& c, CarKind k) {
    CarDims d;
    d.mass = c.mass;
    d.wheelbase = c.wheelbase;
    d.trackFront = c.trackFront;
    d.trackRear = c.trackRear;
    d.frontWeight = c.frontWeight;
    d.cgHeight = c.cgHeight;
    d.length = c.bodyLength;
    d.width = c.bodyWidth;
    d.height = c.bodyHeight;
    d.clearance = c.groundClearance;
    d.tyreRadius = c.tyre.radius;
    d.tyreWidth = c.tyre.width;
    d.rollInertiaScale = c.rollInertiaScale;
    d.rearSeats = chassisHasRearSeats(c);
    switch (k) {
    case CarKind::Sports: d.shape = CarShape::Saloon; d.engine = CarEngine::Mid; break;
    case CarKind::Muscle: d.shape = CarShape::Saloon; d.engine = CarEngine::Front; break;
    case CarKind::Van:    d.shape = CarShape::Van;    d.engine = CarEngine::Front; break;
    case CarKind::EV:     d.shape = CarShape::Saloon; d.engine = CarEngine::Electric; break;
    default:              d.shape = CarShape::Hatch;  d.engine = CarEngine::Front; break;
    }
    return d;
}

namespace {

// A symmetric 3x3 system M x = b, M given by its rows (= its columns).
Vec3 solveSym(const Vec3& r0, const Vec3& r1, const Vec3& r2, const Vec3& b) {
    const Vec3 c0 = cross(r1, r2), c1 = cross(r2, r0), c2 = cross(r0, r1);
    const float det = dot(r0, c0);
    if (std::fabs(det) < 1.0e-9f) return Vec3();
    return Vec3(dot(c0, b), dot(c1, b), dot(c2, b)) * (1.0f / det);
}

// The inertia rows of a point mass m at p, about the origin.
void addInertia(Vec3& r0, Vec3& r1, Vec3& r2, const Vec3& p, float m) {
    r0 += Vec3(p.y * p.y + p.z * p.z, -p.x * p.y, -p.x * p.z) * m;
    r1 += Vec3(-p.x * p.y, p.x * p.x + p.z * p.z, -p.y * p.z) * m;
    r2 += Vec3(-p.x * p.z, -p.y * p.z, p.x * p.x + p.y * p.y) * m;
}

// The turn q that best fits A = sum m x r^T (its columns a0, a1, a2): the
// rotation-extraction iteration of Mueller et al. 2016, from q as it stands.
void extractTurn(Quat& q, const Vec3& a0, const Vec3& a1, const Vec3& a2) {
    for (int it = 0; it < 20; ++it) {
        const Vec3 e0 = rotate(q, Vec3(1, 0, 0)), e1 = rotate(q, Vec3(0, 1, 0)), e2 = rotate(q, Vec3(0, 0, 1));
        const Vec3 om = (cross(e0, a0) + cross(e1, a1) + cross(e2, a2)) *
                        (1.0f / (std::fabs(dot(e0, a0) + dot(e1, a1) + dot(e2, a2)) + 1.0e-9f));
        const float wl = length(om);
        if (wl < 1.0e-7f) break;
        q = normalize(Quat::axisAngle(om * (1.0f / wl), wl) * q);
    }
}

const size_t kMostDents = 400;
const float kRibs = 80.0f;             // rad/s, a bonnet's first bending mode (13 Hz)
const float kRibGive = 0.05f;          // m

// Out of the reach of the road: a corner with no wheel on it.
const Vec3 kNoWheel(0.0f, 1.0f, 0.0f);

} // namespace

NodeMotion nodeMotion(const SoftBody& b, const std::vector<int>& nodes) {
    NodeMotion r;
    Vec3 P;
    for (int i : nodes) {
        const float m = b.nmass[(size_t)i];
        r.m += m;
        r.c += b.x[(size_t)i] * m;
        P += b.v[(size_t)i] * m;
    }
    if (r.m <= 0.0f) return r;
    r.c = r.c / r.m;
    r.v = P / r.m;
    Vec3 L, r0, r1, r2;
    for (int i : nodes) {
        const float m = b.nmass[(size_t)i];
        const Vec3 p = b.x[(size_t)i] - r.c;
        L += cross(p, b.v[(size_t)i] - r.v) * m;
        addInertia(r0, r1, r2, p, m);
    }
    r.w = solveSym(r0, r1, r2, L);
    return r;
}

void dampInside(SoftBody& b, const std::vector<int>& nodes, float rate) {
    const NodeMotion r = nodeMotion(b, nodes);
    for (int i : nodes) {
        const Vec3 rel = b.v[(size_t)i] - (r.v + cross(r.w, b.x[(size_t)i] - r.c));
        b.addForce(i, rel * (-rate * b.nmass[(size_t)i]));
    }
}

void takeShape(const SoftBody& b, const std::vector<int>& nodes, PanelShape& s) {
    const Vec3 c = nodeMotion(b, nodes).c;
    s.at.clear();
    for (int i : nodes) s.at.push_back(b.x[(size_t)i] - c);
    s.q = Quat::identity();
}

void keepShape(SoftBody& b, const std::vector<int>& nodes, PanelShape& s) {
    const NodeMotion r = nodeMotion(b, nodes);
    Vec3 a0, a1, a2;
    for (size_t k = 0; k < nodes.size(); ++k) {
        const Vec3 p = (b.x[(size_t)nodes[k]] - r.c) * b.nmass[(size_t)nodes[k]];
        a0 += p * s.at[k].x;
        a1 += p * s.at[k].y;
        a2 += p * s.at[k].z;
    }
    extractTurn(s.q, a0, a1, a2);
    const Quat qi = conjugate(s.q);
    Vec3 moved;
    for (size_t k = 0; k < nodes.size(); ++k) {
        const int i = nodes[k];
        Vec3 off = r.c + rotate(s.q, s.at[k]) - b.x[(size_t)i];
        const float d = length(off);
        if (d > kRibGive) {
            const Vec3 stays = off * (kRibGive / d);
            s.at[k] -= rotate(qi, off - stays);
            moved += rotate(qi, off - stays) * b.nmass[(size_t)i];
            off = stays;
        }
        b.addForce(i, off * (kRibs * kRibs * b.nmass[(size_t)i]));
    }
    if (lengthSq(moved) > 0.0f)               // its middle is still its middle
        for (Vec3& p : s.at) p += moved * (1.0f / r.m);
}

void twist(SoftBody& b, const std::vector<int>& nodes, const Vec3& torque) {
    const NodeMotion r = nodeMotion(b, nodes);
    Vec3 r0, r1, r2;
    for (int i : nodes) addInertia(r0, r1, r2, b.x[(size_t)i] - r.c, b.nmass[(size_t)i]);
    const Vec3 al = solveSym(r0, r1, r2, torque);
    for (int i : nodes) b.addForce(i, cross(al, b.x[(size_t)i] - r.c) * b.nmass[(size_t)i]);
}

CarHybrid::~CarHybrid() { shutdown(); }

void CarHybrid::shutdown() {
    if (!m_world) return;
    for (CarSystem* s : m_systems) s->detach(*this);
    m_world->removeHook(this);
    m_world->remove(&body);
    m_world = nullptr;
}

void CarHybrid::addSystem(CarSystem* s) {
    m_systems.push_back(s);
    if (m_world) s->attach(*this);
}

void CarHybrid::removeSystem(CarSystem* s) {
    if (m_world && std::find(m_systems.begin(), m_systems.end(), s) != m_systems.end()) s->detach(*this);
    m_systems.erase(std::remove(m_systems.begin(), m_systems.end(), s), m_systems.end());
}

void CarHybrid::init(CarKind kind, PhysWorld& world, const CarDims* lattice) {
    shutdown();
    car.init(kind);
    def = vehicleDefOf(kind);
    dims = lattice ? *lattice : carDims(car.spec, kind);
    buildCarLattice(dims, body, lat);
    nameCarParts(def, lat);
    join(world);
}

bool CarHybrid::init(const VehicleDef& d, PhysWorld& world) {
    SoftBody nodes;
    CarLattice names;
    return buildVehicleLattice(d, nodes, names) && init(d, nodes, names, world);
}

bool CarHybrid::init(const VehicleDef& d, const SoftBody& nodes, const CarLattice& names, PhysWorld& world) {
    shutdown();
    if (names.wheels != d.wheelCount() || !car.init(d)) return false;
    def = d;
    body = nodes;
    lat = names;
    dims = carDims(car.spec, d.powertrain);
    join(world);
    return true;
}

void CarHybrid::join(PhysWorld& world) {
    // The lattice meets the world; the chassis keeps the boxes only as the
    // ground under its wheels.
    car.setBodyCollisions(false);
    m_tyres.fit(car, body, lat, world.statics());
    // The hybrid decides when the lattice sleeps: it is still while it is
    // being carried, and would otherwise doze off under a moving car.
    body.canSleep = false;
    body.keepRubs = true;
    m_rubbing.clear();
    m_grooves.clear();
    dents.clear();
    // Nothing is allocated while cars crash.
    body.rubs.reserve((size_t)body.nodeCount());
    m_rubbing.reserve((size_t)body.nodeCount());
    m_grooves.reserve((size_t)body.nodeCount());
    dents.reserve(kMostDents);
    events.reserve(256);

    const int n = body.nodeCount();
    m_rest = body.x;
    m_factory = m_rest;
    m_wheelOf.assign((size_t)n, (uint8_t)kBody);
    m_inCar.assign((size_t)n, 1);
    m_loose.assign((size_t)n, 0);
    m_anyLoose = false;
    m_core.clear();
    m_wakeNodes.clear();
    for (int i = 0; i < n; ++i) {
        for (int k = 0; k < lat.wheels; ++k)
            if (body.ngroup[(size_t)i] == lat.wheelGroup[k]) m_wheelOf[(size_t)i] = (uint8_t)k;
        if (m_wheelOf[(size_t)i] < kBody) {
            body.flags[(size_t)i] |= NodeNoWorld;
            continue;
        }
        m_core.push_back(i);
        if (body.flags[(size_t)i] & NodeSurface) m_wakeNodes.push_back(i);
    }
    m_wgt.assign(m_core.size(), 0.0f);
    for (int k = 0; k < kMaxWheels; ++k) {
        m_mounts[k].clear();
        m_mountHold[k] = 0.0f;
        m_wheel[k] = HybridWheel();
    }
    for (int b = 0; b < body.beamCount(); ++b) {
        const Beam& bm = body.beams[(size_t)b];
        if (bm.kind == BeamKind::Support || bm.kind == BeamKind::Limit) continue;
        const int wa = m_wheelOf[bm.a], wb = m_wheelOf[bm.b];
        const int k = wa < kBody && wb == kBody ? wa : (wb < kBody && wa == kBody ? wb : -1);
        if (k < 0) continue;
        m_mounts[k].push_back(b);
        m_mountHold[k] += bm.yt;
    }
    // What hangs or bolts on meets the rest of the car: a bonnet the engine.
    body.panels.assign(lat.groups.size(), (uint8_t)0);
    body.hanging = body.panels;
    for (size_t p = 0; p < def.parts.size() && p < lat.groupOfPart.size(); ++p) {
        const PartKind k = def.parts[p].kind;
        const int g = lat.groupOfPart[p];
        if (k < PartKind::Hood || k > PartKind::UnderrunBar || g < 0) continue;
        bool own = true;            // not weight on a part that carries it
        for (size_t q = 0; q < p; ++q) own &= lat.groupOfPart[q] != g;
        if (own) body.panels[(size_t)g] = 1;
    }
    body.built = body.x;
    m_mass = body.mass();
    m_new = body;
    m_newMass = car.spec.mass;
    m_newInertia = car.inertia();
    m_toeSign = rotate(Quat::rotY(0.5f), Vec3(0.0f, 0.0f, 1.0f)).x > 0.0f ? 1.0f : -1.0f;
    m_world = &world;
    world.add(&body);
    world.addHook(this);
    place(Vec3(), 0.0f);
    events.clear();
    for (CarSystem* s : m_systems) s->attach(*this);
}

void CarHybrid::place(const Vec3& groundPos, float yaw) {
    car.place(groundPos, yaw);
    car.setExternalBody(false);
    body.sleep();
    m_awake = false;
    m_propped = false;
    m_wakeAsked = false;
    m_calm = 0.0f;
    m_c = car.position();
    m_q = car.rotation();
    m_v = Vec3();
    m_w = Vec3();
    body.placeRigid(m_q, m_c, m_rest, m_v, m_w);
    m_tyres.placed(car, body);
}

// ------------------------------------------------------- parts and repairs --
void CarHybrid::setLoose(const std::vector<int>& nodes, bool loose) {
    for (int i : nodes) {
        m_loose[(size_t)i] = loose ? 1 : 0;
        body.hanging[(size_t)body.ngroup[(size_t)i]] = loose ? 1 : 0;
    }
    m_hull.clear();
    m_anyLoose = std::find(m_loose.begin(), m_loose.end(), (uint8_t)1) != m_loose.end();
    if (!m_anyLoose) return;
    for (int i = 0; i < body.nodeCount(); ++i)
        if (m_inCar[(size_t)i] && !m_loose[(size_t)i]) m_hull.push_back(i);
}

void CarHybrid::partLeft(const std::vector<int>& nodes) {
    if (!m_awake) wake();
    for (int i : nodes) m_inCar[(size_t)i] = m_loose[(size_t)i] = 0;
    setLoose({}, false);
    const Vec3 before = m_c;
    readBack();
    weigh();
    // The wheels' places are kept from the centre of mass, which has just moved.
    const Vec3 moved = rotate(conjugate(m_q), m_c - before);
    for (int k = 0; k < lat.wheels; ++k) {
        HybridWheel& hw = m_wheel[k];
        if (lat.hubOut[k] >= 0 && body.gone(lat.hubOut[k])) {
            hw.lost = hw.gone = true;
            car.setWheelLost(k, true);
            car.setWheelMount(k, kNoWheel);
        } else {
            hw.mount -= moved;
            car.setWheelMount(k, hw.mount);
        }
    }
}

void CarHybrid::weigh() {
    const Quat qi = conjugate(m_q);
    const Vec3 cl = m_c - body.origin;
    float M = 0.0f;
    Vec3 I;
    for (int i = 0; i < body.nodeCount(); ++i) {
        if (!m_inCar[(size_t)i]) continue;
        const float m = body.nmass[(size_t)i];
        const Vec3 p = rotate(qi, body.x[(size_t)i] - cl);
        M += m;
        I += Vec3(p.y * p.y + p.z * p.z, p.x * p.x + p.z * p.z, p.x * p.x + p.y * p.y) * m;
    }
    car.setMass(M, I);
}

void CarHybrid::pushAsleep(const Vec3& lin, const Vec3& ang) {
    if (m_awake || m_propped) return;
    const Vec3 I = car.inertia(), a = rotate(conjugate(car.rotation()), ang);
    car.setBodyState(car.position(), car.rotation(), car.velocity() + lin * (1.0f / car.spec.mass),
                     car.angularVel() + rotate(car.rotation(), Vec3(a.x / I.x, a.y / I.y, a.z / I.z)));
}

void CarHybrid::resetWheels() {
    for (int k = 0; k < lat.wheels; ++k) {
        m_wheel[k] = HybridWheel();
        car.setWheelMount(k, Vec3());
        car.setWheelCamber(k, 0.0f);
        car.setWheelToe(k, 0.0f);
        car.setWheelLost(k, false);
        car.setTyreInflation(k, 1.0f);
    }
}

void CarHybrid::repair() {
    if (!m_world) return;
    // What it stands on, from the middle of the car down.
    const Vec3 at = car.position(), fw = car.forward();
    SurfaceHit hit;
    Vec3 ground(at.x, at.y - car.spec.cgHeight, at.z);
    if (m_world->statics().raycast(at, at - Vec3(0.0f, 4.0f, 0.0f), hit))
        ground.y = hit.point.y + hit.depth * hit.normal.y;   // the ray stops up to a step inside
    body = m_new;
    std::fill(m_inCar.begin(), m_inCar.end(), (uint8_t)1);
    std::fill(m_loose.begin(), m_loose.end(), (uint8_t)0);
    setLoose({}, false);
    m_rest = m_factory;
    m_mass = body.mass();
    resetWheels();
    car.setMass(m_newMass, m_newInertia);
    place(ground, std::atan2(fw.x, fw.z));
    events.clear();
    dents.clear();
    m_rubbing.clear();
    m_grooves.clear();
    for (CarSystem* s : m_systems) s->repair(*this);
}

namespace {
const float kSaveTag = 7304.0f;   // this layout; a new one gets a new number
}

void CarHybrid::save(std::vector<float>& out) const {
    auto put = [&](const Vec3& p) { out.push_back(p.x); out.push_back(p.y); out.push_back(p.z); };
    out.push_back(kSaveTag);
    out.push_back((float)body.nodeCount());
    out.push_back((float)m_new.beamCount());
    out.push_back(m_awake ? 1.0f : 0.0f);
    out.push_back(m_propped ? 1.0f : 0.0f);
    out.push_back(m_calm);
    const Vec3 c = m_awake ? m_c : car.position();
    const Quat q = m_awake ? m_q : car.rotation();
    put(c);
    out.push_back(q.x); out.push_back(q.y); out.push_back(q.z); out.push_back(q.w);
    put(m_awake ? m_v : car.velocity());
    put(m_awake ? m_w : car.angularVel());
    put(m_propForce);
    for (int k = 0; k < lat.wheels; ++k) {
        const HybridWheel& w = m_wheel[k];
        put(w.mount);
        out.push_back(w.camber);
        out.push_back(w.toe);
        out.push_back(w.gone ? 2.0f : (w.lost ? 1.0f : 0.0f));
        out.push_back(car.tyreInflation(k));
        out.push_back(car.wheel(k).omega);
        out.push_back(car.wheel(k).compression);
        out.push_back(car.wheel(k).slipAngle);
    }
    // Nodes in the car's own axes, so a car far from the origin loses nothing.
    const Quat qi = conjugate(q);
    for (int i = 0; i < body.nodeCount(); ++i) {
        const bool gone = body.gone(i);
        out.push_back(gone ? 1.0f : 0.0f);
        if (gone) continue;
        put(m_awake ? rotate(qi, body.x[(size_t)i] - (c - body.origin)) : m_rest[(size_t)i]);
        if (m_awake) put(rotate(qi, body.v[(size_t)i] - m_v));
    }
    // Beams: only those the car has changed.
    const size_t at = out.size();
    out.push_back(0.0f);
    int n = 0;
    for (int b = 0; b < m_new.beamCount(); ++b) {
        const Beam& now = body.beams[(size_t)b];
        const Beam& was = m_new.beams[(size_t)b];
        if (now.broken == was.broken && now.rest == was.rest && now.yc == was.yc && now.yt == was.yt) continue;
        out.push_back((float)b);
        out.push_back((float)now.broken);
        out.push_back(now.rest);
        out.push_back(now.yc);
        out.push_back(now.yt);
        ++n;
    }
    out[at] = (float)n;
    // Where its folds have slid to: a crushed bay loaded with a new one's
    // places would be pulled straight.
    for (const SoftFold& f : body.folds) {
        out.push_back(f.sb);
        out.push_back(f.sc);
        out.push_back(f.on ? 1.0f : 0.0f);
    }
    out.push_back((float)dents.size());
    for (const SkinDent& d : dents) {
        put(d.a); put(d.b); put(d.in);
        out.push_back(d.depth); out.push_back(d.wide); out.push_back(d.work); out.push_back((float)d.part);
    }
    out.push_back((float)m_systems.size());
    for (const CarSystem* s : m_systems) {
        const size_t len = out.size();
        out.push_back(0.0f);
        s->save(out);
        out[len] = (float)(out.size() - len - 1);
    }
}

bool CarHybrid::load(const float* in, int count) {
    if (!m_world) return false;
    repair();
    const float* end = in + count;
    bool ok = true;
    auto num = [&]() { if (in >= end) { ok = false; return 0.0f; } return *in++; };
    auto vec = [&]() { Vec3 p; p.x = num(); p.y = num(); p.z = num(); return p; };
    if (num() != kSaveTag || num() != (float)body.nodeCount() || num() != (float)m_new.beamCount()) return false;
    const bool awake = num() != 0.0f, propped = num() != 0.0f;
    const float calm = num();
    const Vec3 c = vec();
    Quat q;
    q.x = num(); q.y = num(); q.z = num(); q.w = num();
    q = normalize(q);
    const Vec3 v = vec(), w = vec(), prop = vec();
    for (int k = 0; k < lat.wheels; ++k) {
        HybridWheel& hw = m_wheel[k];
        hw.mount = vec();
        hw.camber = num();
        hw.toe = num();
        const float s = num();
        hw.lost = s > 0.0f;
        hw.gone = s > 1.0f;
        car.setWheelMount(k, hw.gone ? kNoWheel : hw.mount);
        car.setWheelCamber(k, hw.camber);
        car.setWheelToe(k, hw.toe);
        car.setWheelLost(k, hw.lost);
        car.setTyreInflation(k, num());
        const float omega = num(), compression = num(), slip = num();
        car.setWheelMotion(k, omega, compression, slip);
    }
    std::vector<int> gone;
    std::vector<Vec3> vrel(m_rest.size());
    for (int i = 0; i < body.nodeCount() && ok; ++i) {
        if (num() != 0.0f) { gone.push_back(i); m_inCar[(size_t)i] = 0; continue; }
        m_rest[(size_t)i] = vec();
        if (awake) vrel[(size_t)i] = vec();
    }
    const int changed = (int)num();
    for (int n = 0; n < changed && ok; ++n) {
        const int b = (int)num();
        if (b < 0 || b >= m_new.beamCount()) { ok = false; break; }
        Beam& bm = body.beams[(size_t)b];
        bm.broken = (uint8_t)num();
        bm.rest = num();
        bm.yc = num();
        bm.yt = num();
    }
    for (SoftFold& f : body.folds) { f.sb = num(); f.sc = num(); f.on = num() != 0.0f; }
    for (int n = (int)num(); n > 0 && ok; --n) {
        SkinDent d;
        d.a = vec(); d.b = vec(); d.in = vec();
        d.depth = num(); d.wide = num(); d.work = num(); d.part = (int)num();
        dents.push_back(d);
    }
    if (!ok) { repair(); return false; }
    for (int k = 0; k < lat.wheels; ++k)      // a wheel knocked off but still in the lattice meets the world
        if (m_wheel[k].lost)
            for (int i = 0; i < body.nodeCount(); ++i)
                if (m_wheelOf[(size_t)i] == k) { body.flags[(size_t)i] &= ~NodeNoWorld; m_inCar[(size_t)i] = 0; }
    body.retire(gone);                        // and beamsChanged()
    m_mass = body.mass();
    m_c = c; m_q = q; m_v = v; m_w = w;
    car.setBodyState(c, q, v, w);
    body.placeRigid(q, c, m_rest, v, w);
    if (!gone.empty()) weigh();
    if (awake) {
        for (int i = 0; i < body.nodeCount(); ++i)
            if (!body.gone(i)) body.v[(size_t)i] = v + rotate(q, vrel[(size_t)i]);
        m_awake = true;
        m_calm = calm;
        body.wake();
    }
    m_propped = propped;
    m_propForce = prop;
    m_propOff = 0;
    const int systems = (int)num();
    if (!ok || systems != (int)m_systems.size()) { repair(); return false; }
    for (CarSystem* s : m_systems) {
        const int len = (int)num();
        if (!ok || len < 0 || len > (int)(end - in) || !s->load(*this, in, len)) { repair(); return false; }
        in += len;
    }
    return in == end;
}

// ---------------------------------------------------------------- switches --
void CarHybrid::wake() {
    // Its nodes already move as the chassis did: afterStep put them there.
    m_awake = true;
    m_propped = false;
    m_calm = 0.0f;
    body.wake();
    ++wakes;
}

void CarHybrid::sleepNow(float jump) {
    // The shape it has now is the shape it keeps: about its own centre of
    // mass, in the axes the chassis drives it by, so the hand-over moves
    // nothing.
    const Quat qi = conjugate(m_q);
    const Vec3 cl = m_c - body.origin;
    for (int i = 0; i < body.nodeCount(); ++i) m_rest[(size_t)i] = rotate(qi, body.x[(size_t)i] - cl);
    lastSleepJump = jump;
    body.sleep();
    m_awake = false;
    m_calm = m_stoodFor = 0.0f;
    ++sleeps;
    // Standing, and its wheels do not carry all of it: something under the
    // body does, and that is the lattice's contact, which has just gone to
    // sleep. Hold it.
    m_propForce = unheld();
    m_propOff = 0;
    m_propped = length(m_v) < 0.1f && length(m_w) < 0.1f &&
                (length(m_propForce) > 0.03f * car.spec.mass * length(m_world->gravity) || looseLies());
    if (m_propped) car.setBodyState(m_c, m_q, Vec3(), Vec3());
}

// A bumper hanging down on to the road takes next to nothing off the wheels,
// but with that given back to the springs it would be in the road and wake it.
bool CarHybrid::looseLies() const { return m_anyLoose && body.contactCount() > 0; }

Vec3 CarHybrid::unheld() const {
    const ChassisForces& F = car.forces();
    Vec3 f = F.body + m_world->gravity * car.spec.mass;
    for (int k = 0; k < lat.wheels; ++k) f += F.spring[k] + F.tyre[k];
    return f;
}

// Is any body node moving into something, or already in it? A car resting
// against a wall is not: it would wake and fall asleep again every step.
bool CarHybrid::approaching(float dt) {
    const StaticWorld& W = m_world->statics();
    Vec3 lo, hi;
    body.bounds(lo, hi);
    const float reach = body.maxSpeed() * dt * 2.0f + 0.05f;
    m_cand.clear();
    W.query(lo - Vec3(reach), hi + Vec3(reach), m_cand);
    const Vec3 o = body.origin;
    SurfaceHit hit;
    for (int i : m_wakeNodes) {
        if (!m_inCar[(size_t)i]) continue;
        const Vec3& p = body.x[(size_t)i];
        const Vec3& vi = body.v[(size_t)i];
        const float r = body.radius[(size_t)i];
        const float m = length(vi) * dt * 2.0f + 0.03f;
        auto into = [&](const SurfaceHit& h) {
            const float in = -dot(vi, h.normal);
            return h.depth > 0.001f || (in > 0.05f && h.depth > -(0.03f + in * dt * 2.0f));
        };
        if (W.hasGround() && W.sphereVsGroundAt(o, p, r, m, hit) && into(hit)) return true;
        for (int s : m_cand) {
            const StaticShape& sh = W.shape(s);
            const Vec3 slo = sh.lo - o, shi = sh.hi - o;
            if (p.x + r + m < slo.x || p.x - r - m > shi.x || p.y + r + m < slo.y || p.y - r - m > shi.y ||
                p.z + r + m < slo.z || p.z - r - m > shi.z) continue;
            if (W.sphereVsAt(o, s, p, r, m, hit) && into(hit)) return true;
        }
    }
    return SoftContacts::tyreClosing(body, W, m_cand, dt);
}

// ------------------------------------------------------------------ steps --
void CarHybrid::beforeStep(float dt) {
    if (!m_world) return;
    for (CarSystem* s : m_systems) s->beforeStep(*this, dt);
    if (!m_awake && (m_wakeAsked || body.awake() || (!m_propped && approaching(dt)))) wake();
    m_wakeAsked = false;
    car.setExternalBody(m_awake || m_propped);
    Vec3 tyreWas[kMaxWheels];
    for (int k = 0; k < lat.wheels; ++k) tyreWas[k] = car.forces().tyre[k];
    m_tyres.look(car, dt);
    car.update(dt, input);
    if (m_tyres.step(car, body, m_awake, dt)) m_wakeAsked = true;
    input.shiftUp = input.shiftDown = false;
    input.starter = false;
    input.gearRequest = kGearKeep;
    if (m_awake) applyForces(tyreWas);
    if (m_propped) {
        const bool same = length(unheld() - m_propForce) < 0.02f * car.spec.mass * length(m_world->gravity);
        m_propOff = same ? 0 : m_propOff + 1;
        if (m_propOff > 4) m_wakeAsked = true;
    }
}

bool CarHybrid::stirred() {
    const Quat qi = conjugate(m_q);
    const Vec3 cl = m_c - body.origin;
    bool moved = m_stoodFor == 0.0f || m_stood.size() != body.x.size();
    if (moved) m_stood.resize(body.x.size());
    for (size_t i = 0; i < m_stood.size() && !moved; ++i)
        moved = m_inCar[i] && !m_loose[i] && lengthSq(rotate(qi, body.x[i] - cl) - m_stood[i]) > sq(0.001f);
    if (!moved) return false;
    for (size_t i = 0; i < m_stood.size(); ++i) m_stood[i] = rotate(qi, body.x[i] - cl);
    return m_stoodFor > 0.0f;      // the first look only takes the picture
}

// The shell is one group and many parts, a door carries its mirror: the one
// whose box is nearest.
int CarHybrid::partOf(int group, const Vec3& at) const {
    int best = -1;
    float least = 1.0e9f;
    for (size_t p = 0; p < lat.groupOfPart.size(); ++p) {
        if (lat.groupOfPart[p] != group) continue;
        const PartDef& d = def.parts[p];
        const Vec3 r = rotate(conjugate(d.rot), at - def.toBody(d.center));
        const float far2 = sq(std::max(0.0f, std::fabs(r.x) - d.half.x)) + sq(std::max(0.0f, std::fabs(r.y) - d.half.y)) +
                           sq(std::max(0.0f, std::fabs(r.z) - d.half.z));
        if (far2 < least) { least = far2; best = (int)p; }
    }
    return best;
}

// Each place rubbed draws on from the nearest groove that ended a step ago.
void CarHybrid::drawGrooves(float dt) {
    const float kStep = 0.05f, kReach = 0.25f, kLeast = 500.0f;      // m, m, N
    for (Groove& g : m_grooves) ++g.idle;
    m_grooves.erase(std::remove_if(m_grooves.begin(), m_grooves.end(), [](const Groove& g) { return g.idle > 12; }), m_grooves.end());
    const Quat qi = conjugate(m_q);
    for (const SoftRub& r : body.rubs) {
        const float N = length(r.n) / dt;
        if (N < kLeast) continue;
        Vec3 at;
        for (int k = 0; k < 3; ++k) at += m_factory[(size_t)r.id[k]] * r.b[k];
        // Body panels are 0.7-0.8 mm of mild steel on a frame: a thing 20 cm
        // across goes in a centimetre for some 2.5 kN. Deeper than a hand's
        // thickness the frame has the load, and that is the lattice's to bend.
        const float depth = std::min((N - kLeast) / (2.5e6f * r.wide), 0.35f * std::min(r.wide, 0.12f));
        Groove* g = nullptr;
        float best = kReach * kReach;
        for (Groove& o : m_grooves) if (lengthSq(o.at - at) < best) { best = lengthSq(o.at - at); g = &o; }
        SkinDent d;
        d.a = d.b = at;
        if (!g) { m_grooves.push_back({ at, 0.0f, 0.0f, 0 }); g = &m_grooves.back(); }
        else {
            g->idle = 0;
            g->work += r.work;
            if (best < kStep * kStep && depth < g->depth + 0.005f) continue;
            if (best >= kStep * kStep) d.a = g->at;
        }
        d.in = rotate(qi, normalizeSafe(r.n, Vec3(0, 1, 0)));
        d.depth = depth;
        d.wide = r.wide;
        d.work = g->work;
        d.part = partOf(body.ngroup[(size_t)r.node], at);
        g->at = at; g->depth = depth; g->work = 0.0f;
        if (dents.size() < kMostDents) dents.push_back(d);
    }
}

void CarHybrid::tellScrapes(float dt) {
    for (Rubbing& r : m_rubbing) { r.now = false; r.since += dt; }
    for (const SoftRub& r : body.rubs) {
        Rubbing* k = nullptr;
        for (Rubbing& q : m_rubbing) if (q.node == r.node) k = &q;
        if (!k) { m_rubbing.push_back({ r.node, Vec3(), Vec3(), 0.0f, 0.0f, true }); k = &m_rubbing.back(); }
        k->at = r.at; k->slid += r.slid; k->work += r.work; k->now = true;
    }
    for (size_t i = 0; i < m_rubbing.size();) {
        Rubbing& r = m_rubbing[i];
        if (r.now && r.since < 0.1f) { ++i; continue; }
        if (r.work > scrapeOver) {
            CrashEvent e;
            e.type = CrashEventType::Scrape;
            e.index = r.node;
            e.point = body.origin + r.at;
            e.dir = r.slid;
            e.value = r.work;
            e.part = partOf(body.ngroup[(size_t)r.node], m_factory[(size_t)r.node]);
            events.push_back(e);
        }
        if (r.now) { r.slid = Vec3(); r.work = r.since = 0.0f; ++i; }
        else { m_rubbing[i] = m_rubbing.back(); m_rubbing.pop_back(); }
    }
}

void CarHybrid::afterStep(float dt) {
    if (!m_world) return;
    // Something woke it during the step (a body that came close): it has
    // moved on its own this step, and what the chassis did alone is dropped.
    if (!m_awake && body.awake()) wake();
    if (m_awake) {
        internal = readBack();
        updateWheels(dt);
        tellScrapes(dt);
        drawGrooves(dt);
        bool lost = false;
        for (int k = 0; k < lat.wheels; ++k) lost |= m_wheel[k].lost && !m_wheel[k].gone;
        const bool still = length(m_v) < 0.1f && length(m_w) < 0.1f;
        const bool touching = body.contactCount() > 0;
        // A wheel that came off cannot be carried by the car: until it is
        // cut out of the lattice (CarParts) such a car stays awake.
        bool swinging = false;         // what hangs and lies on something comes to rest first
        if (looseLies() && still)
            for (size_t i = 0; i < m_loose.size() && !swinging; ++i)
                swinging = m_loose[i] && m_inCar[i] && lengthSq(body.went((int)i) - m_v) > sq(2.0f * calmSpeed);
        if (allowSleep && !lost && !swinging && internal < calmSpeed && (!touching || still)) m_calm += dt;
        else m_calm = 0.0f;
        m_stoodFor = allowSleep && !lost && !swinging && still && internal >= calmSpeed && !stirred() ? m_stoodFor + dt : 0.0f;
        // What lies against it and it go to sleep in the same step (the
        // world's islands see to that), or the first would be woken at once.
        const bool ready = m_calm >= sleepAfter || m_stoodFor >= sleepAfter;
        body.restful = ready && body.touching() > 0;
        if (!body.awake() || (ready && !body.restful)) sleepNow(m_calm >= sleepAfter ? internal : 0.001f / sleepAfter);
    }
    if (!m_awake) {
        m_c = car.position();
        m_q = car.rotation();
        m_v = car.velocity();
        m_w = car.angularVel();
        body.placeRigid(m_q, m_c, m_rest, m_v, m_w);
    }
    for (CarSystem* s : m_systems) s->afterStep(*this, dt);
}

// The chassis' forces into the lattice, for the step about to run.
void CarHybrid::applyForces(const Vec3* tyreWas) {
    const ChassisForces& F = car.forces();
    const Vec3 o = body.origin;
    const int n = body.nodeCount();
    float M = 0.0f;
    Vec3 cl;
    for (int i = 0; i < n; ++i)
        if (m_inCar[(size_t)i]) { M += body.nmass[(size_t)i]; cl += body.x[(size_t)i] * body.nmass[(size_t)i]; }
    if (M <= 0.0f) return;
    cl = cl / M;
    Vec3 r0, r1, r2;
    for (int i = 0; i < n; ++i)
        if (m_inCar[(size_t)i]) addInertia(r0, r1, r2, body.x[(size_t)i] - cl, body.nmass[(size_t)i]);

    // Each wheel's forces where a car takes them: the spring into the strut
    // top, the tyre into the hub. The spring's bump stop lands six times the
    // car's weight on a corner, which the tower is built for and a hub's
    // mounts are not. A hub that has gone takes nothing (the car is then down
    // on that corner, and the chassis knows: setWheelLost).
    Vec3 want = F.bodyTorque, got, even;
    auto put = [&](int node, const Vec3& f) {
        body.addForce(node, f);
        got += cross(body.x[(size_t)node] - cl, f);
    };
    for (int k = 0; k < lat.wheels; ++k) {
        if (m_wheel[k].gone || lat.strut[k] < 0) continue;
        const Vec3& fs = F.spring[k];
        // A standing tyre's push may change sign every step. The car as a whole
        // does not feel it, but the hub and the sill it hangs on would shake at
        // the step rate for good and the lattice never sleep: they get the mean
        // of two steps, the whole car what is over.
        const Vec3 ft = (F.tyre[k] + tyreWas[k]) * 0.5f;
        even += F.tyre[k] - ft;
        want += cross((F.at[k] - o) - cl, fs + F.tyre[k]);
        put(lat.strut[k], fs);
        if (!m_wheel[k].lost) {
            put(lat.hubIn[k], ft * 0.5f);
            put(lat.hubOut[k], ft * 0.5f);
        } else {
            put(lat.strut[k], ft);
        }
    }
    // The rest - the air, and the torque the hubs put in out of place - as
    // the whole car would take it: a rigid push and a rigid turn, which
    // bend nothing.
    const Vec3 alpha = solveSym(r0, r1, r2, want - got);
    const Vec3 lin = (F.body + even) * (1.0f / M);
    // And a drag on every node toward the rigid motion: what the metal's own
    // damping and the air would do to a panel left ringing. It adds up to
    // no force and no torque on the car - the rigid motion is defined by the
    // nodes' momentum - so it slows nothing but the shaking inside. Without
    // it a bonnet half torn off its stops flapped for seconds after a 30 km/h
    // crash, and a lattice woken in a corner rang for one and a half. What
    // hangs is left out, and has its own drag from whoever hung it: dragged
    // toward the car's motion a loose door would stand still in the air.
    NodeMotion hull;
    if (m_anyLoose) hull = nodeMotion(body, m_hull);
    else { hull.c = cl; hull.v = m_v; hull.w = m_w; }
    for (int i = 0; i < n; ++i) {
        if (!m_inCar[(size_t)i]) continue;
        Vec3 a = lin + cross(alpha, body.x[(size_t)i] - cl);
        if (!m_loose[(size_t)i])
            a -= (body.v[(size_t)i] - (hull.v + cross(hull.w, body.x[(size_t)i] - hull.c))) * internalDamping;
        body.addForce(i, a * body.nmass[(size_t)i]);
    }
}

// The rigid body out of the lattice, into the chassis. Returns the worst
// node's speed against that rigid motion.
float CarHybrid::readBack() {
    const int n = body.nodeCount();
    float M = 0.0f;
    Vec3 cl, P;
    for (int i = 0; i < n; ++i) {
        if (!m_inCar[(size_t)i]) continue;
        const float m = body.nmass[(size_t)i];
        M += m;
        cl += body.x[(size_t)i] * m;
        P += body.v[(size_t)i] * m;
    }
    if (M <= 0.0f) return 0.0f;
    cl = cl / M;
    const Vec3 V = P / M;
    Vec3 L, r0, r1, r2;
    for (int i = 0; i < n; ++i) {
        if (!m_inCar[(size_t)i]) continue;
        const float m = body.nmass[(size_t)i];
        const Vec3 p = body.x[(size_t)i] - cl;
        L += cross(p, body.v[(size_t)i] - V) * m;
        addInertia(r0, r1, r2, p, m);
    }
    const Vec3 W = solveSym(r0, r1, r2, L);

    // The turn: the rotation that best carries the rest shape of the body
    // (not the wheels, which may be bent) onto what it is now. Polar part of
    // A = sum m (x - xc)(r - rc)^T, warm started from the last step's. Matched three
    // times over, each time trusting a node less the further it is from where
    // the last turn puts it: a crushed nose otherwise drags the car's axes
    // round by a few degrees, and the chassis would then see both rear
    // wheels toed the same way and steer the car with them.
    Quat q = m_q;
    for (int pass = 0; pass < 3; ++pass) {
        float Mc = 0.0f;
        Vec3 xc, rc;
        const Quat qi = conjugate(q);
        for (size_t j = 0; j < m_core.size(); ++j) {
            const int i = m_core[j];
            float wgt = m_loose[(size_t)i] ? 0.0f : body.nmass[(size_t)i];   // 0 for what has gone
            if (pass > 0) {
                const float d = length(rotate(qi, body.x[(size_t)i] - m_xc) - (m_rest[(size_t)i] - m_rc));
                wgt /= 1.0f + sq(d / 0.02f);
            }
            m_wgt[j] = wgt;
            Mc += wgt;
            xc += body.x[(size_t)i] * wgt;
            rc += m_rest[(size_t)i] * wgt;
        }
        xc = xc / Mc;
        rc = rc / Mc;
        Vec3 a0, a1, a2;
        for (size_t j = 0; j < m_core.size(); ++j) {
            const int i = m_core[j];
            const Vec3 p = (body.x[(size_t)i] - xc) * m_wgt[j];
            const Vec3 r = m_rest[(size_t)i] - rc;
            a0 += p * r.x;
            a1 += p * r.y;
            a2 += p * r.z;
        }
        extractTurn(q, a0, a1, a2);
        m_xc = xc;
        m_rc = rc;
    }

    m_c = body.origin + cl;
    m_v = V;
    m_w = W;
    m_q = q;
    car.setBodyState(m_c, m_q, m_v, m_w);

    // Calm is the body's calm: a door may still be swinging on it.
    NodeMotion& hull = m_hullNow;
    if (m_anyLoose) hull = nodeMotion(body, m_hull);
    else { hull.m = M; hull.c = cl; hull.v = V; hull.w = W; }
    float worst = 0.0f;
    const bool pressed = body.touching() + body.selfTouching() > 0;
    for (int i = 0; i < n; ++i) {
        if (!m_inCar[(size_t)i] || m_loose[(size_t)i]) continue;
        const Vec3 rigid = hull.v + cross(hull.w, body.x[(size_t)i] - hull.c);
        const float d = lengthSq((pressed ? body.went(i) : body.v[(size_t)i]) - rigid);
        if (d > worst) { worst = d; internalNode = i; }
    }
    return std::sqrt(worst);
}

// What bent, into the chassis.
void CarHybrid::updateWheels(float dt) {
    const Quat qi = conjugate(m_q);
    const Vec3 cl = m_c - body.origin;
    const float a = std::min(1.0f, dt / 0.05f);   // a lattice still ringing is not a bent wheel
    const Vec3 up(0.0f, 1.0f, 0.0f);
    for (int k = 0; k < lat.wheels; ++k) {
        HybridWheel& hw = m_wheel[k];
        if (hw.gone || lat.hubOut[k] < 0) continue;
        int torn = 0;
        float held = 0.0f;
        for (int b : m_mounts[k]) {
            if (body.beams[(size_t)b].broken) ++torn;
            else held += m_new.beams[(size_t)b].yt;
        }
        hw.mountsTorn = torn;
        if (!hw.lost && torn > 0 && held < 0.34f * m_mountHold[k]) {
            // A third of its hold or less - one arm of three, a hub on two
            // leaves of six - does not locate a wheel: it is off. Its nodes
            // meet the world again, and the car is on its hub on that corner.
            hw.lost = true;
            for (int i = 0; i < body.nodeCount(); ++i)
                if (m_wheelOf[(size_t)i] == k) {
                    body.flags[(size_t)i] &= ~NodeNoWorld;
                    m_inCar[(size_t)i] = 0;
                }
            car.setWheelLost(k, true);
        }
        if (hw.lost) continue;
        const Vec3 bi = rotate(qi, body.x[(size_t)lat.hubIn[k]] - cl);
        const Vec3 bo = rotate(qi, body.x[(size_t)lat.hubOut[k]] - cl);
        const Vec3 mount = bo - m_factory[(size_t)lat.hubOut[k]];
        const Vec3 ax = bo - bi;
        const float al2 = lengthSq(ax);
        if (al2 < 1.0e-8f) continue;
        // The wheel stands square to its axle: its top is the up direction
        // with the axle taken out, and how far that leans toward +X is the
        // camber; the axle turned about Y is the toe.
        const Vec3 u = normalizeSafe(up - ax * (dot(up, ax) / al2), up);
        const float camber = std::asin(clampf(u.x, -1.0f, 1.0f));
        const Vec3 fwd = cross(ax * (ax.x >= 0.0f ? 1.0f : -1.0f), up);
        const float toe = m_toeSign * std::atan2(fwd.x, fwd.z);
        hw.mount += (mount - hw.mount) * a;
        // Ringing is millimetres. A nose crushing at 100 km/h moves the hub 5 cm
        // before that has caught up, and the wheel was drawn in the wall.
        const Vec3 lag = mount - hw.mount;
        const float far = length(lag);
        if (far > 0.01f) hw.mount += lag * (1.0f - 0.01f / far);
        hw.camber += (camber - hw.camber) * a;
        hw.toe += (toe - hw.toe) * a;
        car.setWheelMount(k, hw.mount);
        car.setWheelCamber(k, hw.camber);
        car.setWheelToe(k, hw.toe);
    }
}

} // namespace pm
