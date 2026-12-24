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

} // namespace

CarHybrid::~CarHybrid() { shutdown(); }

void CarHybrid::shutdown() {
    if (!m_world) return;
    m_world->removeHook(this);
    m_world->remove(&body);
    m_world = nullptr;
}

void CarHybrid::addSystem(CarSystem* s) {
    m_systems.push_back(s);
    if (m_world) s->attach(*this);
}

void CarHybrid::removeSystem(CarSystem* s) {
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
    shutdown();
    if (!car.init(d) || !buildVehicleLattice(d, body, lat)) return false;
    def = d;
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

    const int n = body.nodeCount();
    m_rest = body.x;
    m_factory = m_rest;
    m_wheelOf.assign((size_t)n, (uint8_t)kBody);
    m_inCar.assign((size_t)n, 1);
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
        m_wheel[k] = HybridWheel();
    }
    for (int b = 0; b < body.beamCount(); ++b) {
        const Beam& bm = body.beams[(size_t)b];
        if (bm.kind != BeamKind::Mount) continue;
        const int wa = m_wheelOf[bm.a], wb = m_wheelOf[bm.b];
        if (wa < kBody && wb == kBody) m_mounts[wa].push_back(b);
        else if (wb < kBody && wa == kBody) m_mounts[wb].push_back(b);
    }
    m_mass = body.mass();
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
    m_wakeAsked = false;
    m_calm = 0.0f;
    m_c = car.position();
    m_q = car.rotation();
    m_v = Vec3();
    m_w = Vec3();
    body.placeRigid(m_q, m_c, m_rest, m_v, m_w);
    m_tyres.placed(car, body);
}

// ---------------------------------------------------------------- switches --
void CarHybrid::wake() {
    // Its nodes already move as the chassis did: afterStep put them there.
    m_awake = true;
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
    m_calm = 0.0f;
    ++sleeps;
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
    if (!m_awake && (m_wakeAsked || body.awake() || approaching(dt))) wake();
    m_wakeAsked = false;
    car.setExternalBody(m_awake);
    m_tyres.look(car, dt);
    car.update(dt, input);
    if (m_tyres.step(car, body, m_awake, dt)) m_wakeAsked = true;
    input.shiftUp = input.shiftDown = false;
    input.starter = false;
    input.gearRequest = kGearKeep;
    if (m_awake) applyForces();
}

void CarHybrid::afterStep(float dt) {
    if (!m_world) return;
    // Something woke it during the step (a body that came close): it has
    // moved on its own this step, and what the chassis did alone is dropped.
    if (!m_awake && body.awake()) wake();
    if (m_awake) {
        internal = readBack();
        updateWheels(dt);
        bool lost = false;
        for (int k = 0; k < lat.wheels; ++k) lost |= m_wheel[k].lost;
        const bool still = length(m_v) < 0.1f && length(m_w) < 0.1f;
        const bool touching = body.contactCount() > 0;
        // A wheel that came off is a body of its own now, and cannot be
        // carried by the car: such a car stays awake (Ф6 cuts it loose).
        if (allowSleep && !lost && internal < calmSpeed && (!touching || still)) m_calm += dt;
        else m_calm = 0.0f;
        if (m_calm >= sleepAfter) sleepNow(internal);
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
void CarHybrid::applyForces() {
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
    Vec3 want = F.bodyTorque, got;
    auto put = [&](int node, const Vec3& f) {
        body.addForce(node, f);
        got += cross(body.x[(size_t)node] - cl, f);
    };
    for (int k = 0; k < lat.wheels; ++k) {
        const Vec3& fs = F.spring[k];
        const Vec3& ft = F.tyre[k];
        want += cross((F.at[k] - o) - cl, fs + ft);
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
    const Vec3 lin = F.body * (1.0f / M);
    // And a drag on every node toward the rigid motion: what the metal's own
    // damping and the air would do to a panel left ringing. It adds up to
    // no force and no torque on the car - the rigid motion is defined by the
    // nodes' momentum - so it slows nothing but the shaking inside. Without
    // it a bonnet half torn off its stops flapped for seconds after a 30 km/h
    // crash, and a lattice woken in a corner rang for one and a half.
    for (int i = 0; i < n; ++i) {
        if (!m_inCar[(size_t)i]) continue;
        const Vec3 p = body.x[(size_t)i] - cl;
        const Vec3 rel = body.v[(size_t)i] - (m_v + cross(m_w, p));
        body.addForce(i, (lin + cross(alpha, p) - rel * internalDamping) * body.nmass[(size_t)i]);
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
    // A = sum m (x - xc)(r - rc)^T, by the rotation-extraction iteration of
    // Mueller et al. 2016, warm started from the last step's. Matched three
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
            float wgt = body.nmass[(size_t)i];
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
        for (int it = 0; it < 20; ++it) {
            const Vec3 e0 = rotate(q, Vec3(1, 0, 0)), e1 = rotate(q, Vec3(0, 1, 0)), e2 = rotate(q, Vec3(0, 0, 1));
            const Vec3 om = (cross(e0, a0) + cross(e1, a1) + cross(e2, a2)) *
                            (1.0f / (std::fabs(dot(e0, a0) + dot(e1, a1) + dot(e2, a2)) + 1.0e-9f));
            const float wl = length(om);
            if (wl < 1.0e-7f) break;
            q = normalize(Quat::axisAngle(om * (1.0f / wl), wl) * q);
        }
        m_xc = xc;
        m_rc = rc;
    }

    m_c = body.origin + cl;
    m_v = V;
    m_w = W;
    m_q = q;
    car.setBodyState(m_c, m_q, m_v, m_w);

    float worst = 0.0f;
    for (int i = 0; i < n; ++i) {
        if (!m_inCar[(size_t)i]) continue;
        const Vec3 rigid = V + cross(W, body.x[(size_t)i] - cl);
        const float d = lengthSq(body.v[(size_t)i] - rigid);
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
        int torn = 0;
        for (int b : m_mounts[k]) torn += body.beams[(size_t)b].broken ? 1 : 0;
        hw.mountsTorn = torn;
        if (!hw.lost && torn >= 4) {
            // Held by two beams or fewer: it is off. Its nodes meet the world
            // again, and the car is on its hub on that corner.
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
        hw.camber += (camber - hw.camber) * a;
        hw.toe += (toe - hw.toe) * a;
        car.setWheelMount(k, hw.mount);
        car.setWheelCamber(k, hw.camber);
        car.setWheelToe(k, hw.toe);
    }
}

} // namespace pm
