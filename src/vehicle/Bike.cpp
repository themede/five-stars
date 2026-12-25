// =============================================================================
//  Bike.cpp - see Bike.h.
// =============================================================================
#include "Bike.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

constexpr float kG = 9.81f;
constexpr float kAir = 1.225f;
constexpr float kStepsPerSecond = 480.0f;
constexpr float kDownLean = 1.10f;          // 63 degrees: nothing round is on the road any more
constexpr float kDownPitch = 1.15f;
constexpr float kStandLean = -0.19f, kFootLean = -0.05f;

inline Vec3 mirrored(const Vec3& p, int side) { return Vec3(side == 0 ? -p.x : p.x, p.y, p.z); }

} // namespace

// ----------------------------------------------------------------- made of ---
bool Bike::init(const VehicleDef& def) {
    m_ready = false;
    if (!def.singleTrack() || def.axles.size() != 2 || !def.axles[0].steered || !def.axles[1].driven ||
        !def.hasPowertrain || !(def.motor.litres > 0.0f) || !(def.mass > 0.0f)) return false;
    m_def = def;
    const RideDef& r = def.ride;
    spec = BikeSpec();
    spec.mass = def.mass;
    spec.riderMass = r.rider;
    spec.wheelbase = def.axles[0].z - def.axles[1].z;
    spec.rake = r.rake;
    spec.trail = r.trail;
    spec.steerLock = def.steerLock;
    spec.leanMax = r.leanMax;
    spec.dragArea = r.dragArea;
    spec.abs = r.abs;
    m_pt.init(motorPowertrain(def.motor), false);
    m_pt.engine().mend();                    // warm: what it can do is not what it does on the first metre
    m_pt.engine().kill();

    m_mounted = true;
    weigh();
    const float whole = m_mass * kG;
    const float front = saturate((m_centre.z - def.axles[1].z) / spec.wheelbase);
    spec.helpTorque = 0.33f * whole * m_centre.y;          // it holds what leans by 19 degrees
    spec.legTorque = 1.2f * spec.helpTorque;
    spec.brakeTorque = r.brakes * whole * def.axles[0].tyreRadius;
    spec.rearLever = 1.7f * whole * (1.0f - front) * def.axles[1].tyreRadius * r.mu[1];   // it locks

    for (int i = 0; i < BikeWheels; ++i) {
        const AxleDef& a = def.axles[(size_t)i];
        Wheel& w = m_w[i];
        w = Wheel();
        w.tyre.radius = a.tyreRadius;
        w.tyre.width = a.tyreWidth;
        // Most of the wheel is out at the rim, the hub and the disc are not.
        w.tyre.inertia = 0.60f * a.wheelMass * sq(a.tyreRadius);
        w.tyre.mu = r.mu[i];
        w.tyre.loadSens = 0.06f;
        w.tyre.camberThrust = r.camber[i];
        w.tyre.relaxLat = 0.18f;
        w.tyre.rollResist = 0.015f;
        w.crown = std::min(0.5f * a.tyreWidth, 0.45f * a.tyreRadius);
        w.hub = def.wheelAt(i);
        w.strut = i == BikeFront ? Vec3(0.0f, std::cos(r.rake), -std::sin(r.rake)) : Vec3(0, 1, 0);
        w.nominal = whole * (i == BikeFront ? front : 1.0f - front);
        const float kg = w.nominal / kG;
        w.k = kg * sq(TWO_PI * r.hz[i]);
        const float crit = 2.0f * std::sqrt(w.k * kg);
        w.c[0] = 0.32f * crit;
        w.c[1] = 0.55f * crit;
        w.stand = w.nominal / w.strut.y / w.k;
        w.travel = std::max(r.travel[i], w.stand + 0.02f);
        w.brake = spec.brakeTorque * a.brakeShare;
    }
    m_mounted = false;
    weigh();
    m_ready = true;
    place(Vec3(), 0.0f);
    return true;
}

// What turns about its centre: the machine, and the person on it as one lump.
void Bike::weigh() {
    const Vec3 I = vehicleInertia(m_def);
    m_mass = spec.mass;
    m_centre = m_def.cg;
    m_inertia = I;
    if (m_mounted) {
        const float r = spec.riderMass;
        const Vec3 at = m_def.ride.hip + Vec3(0.0f, 0.20f, 0.12f);
        m_mass += r;
        m_centre = (m_def.cg * spec.mass + at * r) / m_mass;
        auto add = [&](const Vec3& p, float m) {
            const Vec3 d = p - m_centre;
            m_inertia += Vec3(d.y * d.y + d.z * d.z, d.x * d.x + d.z * d.z, d.x * d.x + d.y * d.y) * m;
        };
        add(m_def.cg, spec.mass);
        add(at, r);
        m_inertia += Vec3(0.110f, 0.055f, 0.095f) * r;
    }
    // A pipe on one side: whoever rides it sits that much to the other.
    m_centre.x = 0.0f;
    m_high = std::max(m_centre.y, 0.2f);
}

Quat Bike::barsTurn() const {
    return Quat::axisAngle(Vec3(0.0f, std::cos(spec.rake), -std::sin(spec.rake)), m_bar);
}

// The steering axis meets the road `trail` ahead of the front patch.
static Vec3 headOf(const VehicleDef& d) {
    return Vec3(0.0f, 0.0f, d.axles[0].z + d.ride.trail);
}

Vec3 Bike::hubAt(int i, float compression) const {
    const Wheel& w = m_w[i];
    Vec3 p = w.hub;
    if (i == BikeFront) {
        const Vec3 h = headOf(m_def);
        p = h + rotate(barsTurn(), p - h);
    }
    return p + w.strut * (compression - w.stand);
}

// ------------------------------------------------------------------ put it ---
void Bike::place(const Vec3& groundPos, float yaw) {
    if (!m_def.singleTrack()) return;
    m_mounted = false;
    weigh();
    m_state = BikeState::Stand;
    m_fall = BikeFall::None;
    m_thrown = false;
    m_vel = m_angVel = Vec3();
    m_rot = Quat::rotY(yaw) * Quat::rotZ(-kStandLean);
    const float y = surface(groundPos.x, groundPos.z, groundPos.y + 0.5f);
    m_pos = Vec3(groundPos.x, y, groundPos.z) + rotate(m_rot, Vec3(0.0f, m_centre.y, m_centre.z));
    m_org = m_pos;
    m_loc = Vec3();
    m_ask = m_wantRate = m_trim = m_hang = m_brace = m_help = 0.0f;
    m_want = kStandLean;
    m_bar = -0.8f * spec.steerLock;
    m_footDown = 0.0f;
    m_gearWait = 0.0f;
    m_slid = 10.0f;
    m_scrape = m_absLit = m_paddle = false;
    m_shock = 0.0f;
    for (int i = 0; i < BikeWheels; ++i) {
        m_wheels[i] = WheelState();
        m_inWas[i] = -1.0f;
        m_ratio[i] = m_stick[i] = Vec3();
        m_abs[i] = 0.0f;
    }
    m_impacts.clear();
    finish();
}

void Bike::roll(const Vec3& groundPos, float yaw, float speed) {
    place(groundPos, yaw);
    mount(true);
    m_state = BikeState::Riding;
    m_bar = m_footDown = m_want = 0.0f;
    m_rot = Quat::rotY(yaw);
    m_pos = Vec3(groundPos.x, surface(groundPos.x, groundPos.z, groundPos.y + 0.5f), groundPos.z) +
            rotate(m_rot, Vec3(0.0f, m_centre.y, m_centre.z));
    m_org = m_pos;
    m_loc = Vec3();
    m_vel = rotate(m_rot, Vec3(0, 0, speed));
    m_pt.engine().mend();
    const float w = speed / m_w[BikeRear].tyre.radius;
    int g = 1;
    while (g < m_pt.gearCount() && m_pt.engineRpmAt(w, g) > 0.62f * m_def.motor.limiterRpm) ++g;
    m_pt.selectGear(g);
    m_pt.engine().setSpeed(1.0f / kStepsPerSecond, std::max(rpmToRad(m_pt.engineRpmAt(w, g)), rpmToRad(m_pt.spec().engine.idleRpm)));
    for (int i = 0; i < BikeWheels; ++i) {
        m_wheels[i].omega = speed / m_w[i].tyre.radius;
        m_inWas[i] = -1.0f;
    }
    finish();
}

void Bike::mount(bool somebody) {
    if (!m_ready || somebody == m_mounted) return;
    const Vec3 machine = m_machine;
    m_mounted = somebody;
    weigh();
    m_pos = machine + rotate(m_rot, m_centre - machineCentre());
    m_loc = Vec3();
    if (m_state == BikeState::Stand && somebody) m_state = BikeState::Foot;
    if ((m_state == BikeState::Foot || m_state == BikeState::Riding) && !somebody)
        // Stepped off at a stand it stays on its stand; off a moving one, it is on its own.
        if (std::fabs(speed()) < 1.5f) m_state = BikeState::Stand; else goDown(BikeFall::Dropped);
    finish();
}

void Bike::setBodyState(const Vec3& pos, const Quat& rot, const Vec3& vel, const Vec3& angVel) {
    m_rot = rot;
    m_vel = vel;
    m_angVel = angVel;
    m_pos = pos + rotate(rot, m_centre - machineCentre());
    m_loc = Vec3();
    finish();
}

void Bike::goDown(BikeFall how) {
    if (m_state == BikeState::Down) return;
    m_state = BikeState::Down;
    m_fall = how;
    m_seatVel = pointVel(rotate(m_rot, m_def.ride.hip - m_centre));
    m_thrown = m_mounted;
    // The wreck is the machine alone: it goes on as its own centre went.
    const Vec3 off = rotate(m_rot, machineCentre() - m_centre);
    m_vel = pointVel(off);
    m_machine = m_pos + m_loc + off;
    m_mounted = false;
    weigh();
    m_pos = m_machine;
    m_loc = Vec3();
    m_org = m_pos;
    m_help = 0.0f;
    m_scrape = false;
}

void Bike::drop() { goDown(BikeFall::Dropped); }

bool Bike::consumeThrown(Vec3& seatVel) {
    if (!m_thrown) return false;
    m_thrown = false;
    seatVel = m_seatVel;
    return true;
}

void Bike::pickUp() {
    if (m_state != BikeState::Down) return;
    // On its side its facing is still along the road, unless it stands on its nose.
    Vec3 f = forward();
    if (lengthXZ(f) < 0.2f) f = rotate(m_rot, Vec3(0, -1, 0));
    const Vec3 at = m_machine;
    place(at, std::atan2(f.x, f.z));
}

// ---------------------------------------------------------------- the road ---
float Bike::surface(float x, float z, float ceiling) const {
    float best = m_heightFn ? m_heightFn(m_heightUser, x, z) : 0.0f;
    if (!m_blocks) return best;
    for (const SolidBox& b : *m_blocks) {
        const float top = b.center.y + b.half.y;
        if (top <= best || top > ceiling || std::fabs(x - b.center.x) > b.half.x || std::fabs(z - b.center.z) > b.half.z) continue;
        best = top;
    }
    return best;
}

// What is under a wheel: the slope, and how high the plane is that the tyre
// stands on. A round thing meets a kerb before it is over it, and rolls up it.
void Bike::roadUnder(int i, const Vec3& hub, const Vec3& ahead, Vec3& n, float& y) const {
    n = Vec3(0, 1, 0);
    if (m_heightFn) {
        const float e = 0.25f;
        n = heightFieldNormal(m_heightFn(m_heightUser, hub.x - e, hub.z), m_heightFn(m_heightUser, hub.x + e, hub.z),
                              m_heightFn(m_heightUser, hub.x, hub.z - e), m_heightFn(m_heightUser, hub.x, hub.z + e), e);
    }
    const float slope = -(n.x * ahead.x + n.z * ahead.z) / n.y;
    const float R = m_w[i].tyre.radius;
    const float under = surface(hub.x, hub.z, hub.y);
    y = under;
    for (float s : { -0.75f, -0.4f, 0.4f, 0.75f }) {
        const float d = s * R;
        const float there = surface(hub.x + ahead.x * d, hub.z + ahead.z * d, hub.y);
        y = std::max(y, there - slope * d + std::sqrt(R * R - d * d) - R);
    }
}

// ------------------------------------------------------------------ hits -----
float Bike::invMassAt(const Vec3& r, const Vec3& n) const {
    const Vec3 a = rotate(conjugate(m_rot), cross(r, n));
    return 1.0f / m_mass + a.x * a.x / m_inertia.x + a.y * a.y / m_inertia.y + a.z * a.z / m_inertia.z;
}

void Bike::push(const Vec3& j, const Vec3& r) {
    m_vel += j / m_mass;
    const Vec3 a = rotate(conjugate(m_rot), cross(r, j));
    m_angVel += rotate(m_rot, Vec3(a.x / m_inertia.x, a.y / m_inertia.y, a.z / m_inertia.z));
}

void Bike::addImpulse(const Vec3& j, const Vec3& worldPoint) {
    if (!m_ready) return;
    push(j, worldPoint - m_pos);
    // Four metres a second at once, all of the bike: nobody stays on that, and
    // no torque of a leg or a stand matters.
    if (m_state != BikeState::Down && length(j) > 4.0f * m_mass) goDown(BikeFall::Hit);
}

int Bike::feelers(Feeler out[kFeelers]) const {
    const Vec3 hf = hubAt(BikeFront, m_wheels[BikeFront].compression), hr = hubAt(BikeRear, m_wheels[BikeRear].compression);
    const float rf = m_w[BikeFront].tyre.radius, rr = m_w[BikeRear].tyre.radius;
    const RideDef& e = m_def.ride;
    const Vec3 toe = rotate(barsTurn(), Vec3(0, 0, rf - 0.06f));
    const Feeler balls[kFeelers] = {
        { hf + toe, 0.06f }, { hf + Vec3(0, 0.6f * rf, 0) + toe * 0.7f, 0.06f }, { hf, 0.07f },
        { hr - Vec3(0, 0, rr - 0.06f), 0.06f }, { hr, 0.10f },
        { mirrored(e.grip, 0), 0.05f }, { mirrored(e.grip, 1), 0.05f }, { Vec3(0, e.grip.y, e.grip.z), 0.10f },
        { mirrored(e.peg, 0), 0.05f }, { mirrored(e.peg, 1), 0.05f },
        { Vec3(0, e.knee.y, e.knee.z), 0.16f }, { Vec3(0, e.hip.y - 0.12f, m_def.zFront - m_def.length + 0.12f), 0.08f },
        { e.hip + Vec3(0, 0.45f, 0.10f), 0.20f },            // whoever is on it
    };
    for (int i = 0; i < kFeelers; ++i) out[i] = balls[i];
    return m_mounted ? kFeelers : kFeelers - 1;
}

// How deep a ball is in a box, both in the box's axes, and which way is out.
static float ballInBox(const Vec3& l, float r, const Vec3& half, Vec3& n) {
    const Vec3 in(clampf(l.x, -half.x, half.x), clampf(l.y, -half.y, half.y), clampf(l.z, -half.z, half.z));
    n = l - in;
    const float d = length(n);
    if (d >= r) return 0.0f;
    if (d > 1.0e-5f) { n = n / d; return r - d; }
    const Vec3 left(half.x - std::fabs(l.x), half.y - std::fabs(l.y), half.z - std::fabs(l.z));      // inside: out by the nearest side
    if (left.x <= left.z && left.x <= left.y) { n = Vec3(signf(l.x), 0, 0); return left.x + r; }
    if (left.z <= left.y) { n = Vec3(0, 0, signf(l.z)); return left.z + r; }
    n = Vec3(0, signf(l.y), 0);
    return left.y + r;
}

Vec3 Bike::struckBy(const Vec3& center, const Quat& rot, const Vec3& half, const Vec3& vel, float mass) {
    Vec3 all;
    if (!m_ready || m_state == BikeState::Down || length(m_pos - center) > length(half) + 1.6f) return all;
    Feeler f[kFeelers];
    const int count = feelers(f);
    const Vec3 was = m_vel;
    // The deepest first, and again: a side that meets a bumper all along it is
    // pushed at both ends, not spun about the first.
    for (int pass = 0; pass < 4; ++pass)
        for (int k = 0; k < count; ++k) {
            const Vec3 r = rotate(m_rot, f[k].at - m_centre);
            Vec3 n;
            const Vec3 l = rotate(conjugate(rot), m_pos + r - center);
            float deep = ballInBox(l, f[k].r, half, n);
            if (deep <= 0.0f) continue;
            if (std::fabs(l.x) < half.x && std::fabs(l.y) < half.y && std::fabs(l.z) < half.z) {
                // Well inside after one frame: out by the side it came in at, not
                // by the nearest, or a bumper lifts it over the bonnet.
                const Vec3 rel = rotate(conjugate(rot), pointVel(r) - vel);
                const float p[3] = { l.x, l.y, l.z }, h[3] = { half.x, half.y, half.z }, go[3] = { rel.x, rel.y, rel.z };
                float soonest = 0.25f;
                for (int a = 0; a < 3; ++a) {
                    if (std::fabs(go[a]) < 0.3f) continue;
                    const float back = h[a] + signf(go[a]) * p[a], t = back / std::fabs(go[a]);
                    if (t >= soonest) continue;
                    soonest = t;
                    deep = back + f[k].r;
                    n = Vec3(a == 0 ? -signf(go[0]) : 0.0f, a == 1 ? -signf(go[1]) : 0.0f, a == 2 ? -signf(go[2]) : 0.0f);
                }
            }
            n = rotate(rot, n);
            if (pass == 0) m_pos += n * (0.3f * deep);
            const Vec3 v = pointVel(r) - vel;
            const float vn = dot(v, n);
            if (vn >= 0.0f) continue;
            const float jn = -1.1f * vn / (invMassAt(r, n) + 1.0f / std::max(mass, 1.0f));
            Vec3 j = n * jn;
            const Vec3 t = v - n * vn;
            const float vt = length(t);
            if (vt > 1.0e-3f) j += t * (-std::min(0.35f * jn, vt / invMassAt(r, t / vt)) / vt);
            push(j, r);
            all += j;
            if (vn < -0.5f && pass == 0) {
                BodyImpact hit;
                hit.point = m_pos + r;
                hit.normal = n;
                hit.dir = -n;
                hit.energy = 0.5f * jn * -vn;
                hit.speed = -vn;
                hit.radius = 0.12f;
                m_impacts.push_back(hit);
            }
        }
    // What a leg and a shift of the hips can catch is a nudge, no more.
    m_shock += length(m_vel - was);
    if (m_shock > 1.6f) goDown(BikeFall::Hit);
    finish();
    return all;
}

void Bike::hitBoxes() {
    if (!m_blocks) return;
    Feeler balls[kFeelers];
    const int count = feelers(balls);
    const Vec3 at = m_org + m_loc;
    float worst = 0.0f;
    for (size_t bi = 0; bi < m_blocks->size(); ++bi) {
        const SolidBox& b = (*m_blocks)[bi];
        if (std::fabs(at.x - b.center.x) > b.half.x + 2.0f || std::fabs(at.z - b.center.z) > b.half.z + 2.0f ||
            std::fabs(at.y - b.center.y) > b.half.y + 2.0f) continue;
        for (int k = 0; k < count; ++k) {
            const Vec3 r = rotate(m_rot, balls[k].at - m_centre);
            const Vec3 l = m_org + m_loc + r - b.center;
            Vec3 n;
            const float deep = ballInBox(l, balls[k].r, b.half, n);
            if (deep <= 0.0f) continue;
            const Vec3 v = pointVel(r);
            const float vn = dot(v, n);
            m_loc += n * (0.4f * deep);
            if (vn >= 0.0f) continue;
            const float jn = -1.05f * vn / invMassAt(r, n);
            Vec3 t = v - n * vn;
            const float vt = length(t);
            Vec3 j = n * jn;
            if (vt > 1.0e-3f) { t = t / vt; j += t * -std::min(0.35f * jn, vt / invMassAt(r, t)); }
            const Vec3 before = m_vel;
            push(j, r);
            worst += length(m_vel - before);
            if (vn < -0.5f) {
                BodyImpact hit;
                hit.point = at + r;
                hit.normal = n;
                hit.dir = -n;
                hit.energy = 0.5f * jn * -vn;
                hit.speed = -vn;
                hit.radius = 0.12f;
                hit.block = (int)bi;
                m_impacts.push_back(hit);
            }
        }
    }
    if (worst > 3.2f) goDown(BikeFall::Hit);
}

// ------------------------------------------------------------- the rider -----
// Change gear as somebody would: late with the throttle open, early without.
void Bike::gears(float dt, float throttle, CarInput& in) {
    m_gearWait = std::max(m_gearWait - dt, 0.0f);
    if (!spec.autoGear || !m_mounted) return;
    const int g = m_pt.gear(), n = m_pt.gearCount();
    in.shiftUp = in.shiftDown = false;
    if (g < 1) { in.gearRequest = 1; return; }
    if (n < 2 || m_pt.shifting() || m_gearWait > 0.0f) return;
    // By the wheel, unless it spins: then by the road.
    const WheelState& s = m_wheels[BikeRear];
    const float w = std::fabs(s.slipRatio) < 0.10f ? std::fabs(s.omega) : std::fabs(dot(m_vel, forward())) / m_w[BikeRear].tyre.radius;
    const float most = m_def.motor.limiterRpm;
    const float up = most * lerpf(0.42f, 0.955f, std::pow(throttle, 1.4f));
    const float down = most * lerpf(0.21f, 0.44f, throttle);
    const float rpm = m_pt.engineRpmAt(w, g);
    if (g < n && rpm > up) { in.shiftUp = true; m_gearWait = 0.35f; }
    else if (g > 1 && rpm < down && m_pt.engineRpmAt(w, g - 1) < 0.92f * up) { in.shiftDown = true; m_gearWait = 0.30f; }
}

// The keys ask for a lean. To lean right the wheels have to run out to the left
// from under the weight, so the bars go left first; to stop leaning they turn
// in. It is one law: the sideways pull that gives the roll wanted now, and the
// bars that give the pull.
void Bike::steer(float dt, const CarInput& in, const Vec3& ahead, float v) {
    const float run = std::fabs(v);
    const float lean = this->lean(), leanRate = -dot(m_angVel, ahead);
    m_ask = moveTowards(m_ask, clampf(in.steer, -1.0f, 1.0f), 7.0f * dt);

    const float L = spec.wheelbase, cosRake = std::cos(spec.rake);
    const float tight = std::tan(0.85f * spec.steerLock * cosRake) / L;             // 1/m, the smallest circle
    const float mu = std::min(m_w[0].tyre.mu, m_w[1].tyre.mu) * m_grip;
    // Hard on the brakes there is less left to lean on, and he stands it up some.
    const float brakes = m_mounted ? 0.90f * saturate(in.brake) : 0.0f;
    const float share = std::sqrt(1.0f - brakes * brakes);
    const float most = std::min(spec.leanMax, std::atan(0.67f * mu * share));       // he knows the road is wet
    const float dare = lerpf(0.30f, most, smoothstep01((run - 3.0f) / 10.0f));
    const float need = std::atan(sq(std::max(run - 4.5f * saturate(in.brake), 0.0f)) * tight / kG);      // braking, for the speed he will have
    const float target = m_state == BikeState::Riding ? m_ask * std::min(dare, need)
                       : m_state == BikeState::Foot ? kFootLean : kStandLean;

    // How quickly he goes there: a heavy one is slower to turn in.
    const float quick = clampf(5.2f * std::sqrt(260.0f / m_mass), 3.6f, 6.0f);
    const float accel = clampf(quick * quick * (target - m_want) - 2.0f * quick * m_wantRate, -12.0f, 12.0f);
    m_wantRate = clampf(m_wantRate + accel * dt, -1.8f, 1.8f);
    // Rolling in has to be stopped again, and what stops it is grip the corner
    // has not taken: near the edge he goes there gently.
    const float arm = (m_inertia.z + m_mass * m_high * m_high) / (m_mass * m_high);
    if (std::fabs(target) > 0.15f && m_wantRate * target > 0.0f) {
        const float spare = std::max((0.92f * mu - std::tan(std::fabs(target))) * kG / arm, 1.0f);
        const float left = std::max((target - m_want) * signf(target), 0.0f);
        const float quickest = std::sqrt(2.0f * spare * left) + 0.05f;
        m_wantRate = clampf(m_wantRate, -quickest, quickest);
    }
    m_want += m_wantRate * dt;

    const bool onRoad = m_wheels[BikeFront].contact || m_wheels[BikeRear].contact;
    const float off = m_want - lean;
    const float steering = smoothstep01((run - 1.5f) / 3.0f);
    if (steering > 0.97f && m_wheels[BikeFront].contact) m_trim = clampf(m_trim + 34.0f * off * dt, -5.0f, 5.0f);
    else m_trim = damp(m_trim, 0.0f, 2.0f, dt);
    const float rollAccel = 32.0f * off + 9.5f * (m_wantRate - leanRate) + accel + m_trim;

    // ---- the bars ----
    const float cosLean = std::max(std::cos(lean), 0.3f);
    float pull = (kG * std::sin(lean) - arm * rollAccel) / cosLean;                 // m/s^2, to the right
    pull = clampf(pull, -1.10f * mu * kG, 1.10f * mu * kG);
    const float curve = clampf(pull / std::max(run * run, 4.0f), -tight, tight);
    // The bend is about the way the rear goes, not the way it points: a rear
    // that steps out is met with opposite lock by the same line.
    const WheelState& rear = m_wheels[BikeRear];
    float slide = 0.0f;
    if (rear.contact && run > 3.0f) slide = -signf(rear.slipAngle) * clampf(std::fabs(rear.slipAngle) - 0.05f, 0.0f, 0.6f);
    const float road = std::atan(curve * L) + slide;
    float wheelTurn = road;
    // At speed he does not think in circles but in what the front pushes with:
    // its half of the pull, and what it takes to keep the machine from swinging
    // round, which on the brakes is a good deal. The bars go where the front
    // wheel travels, and that push beyond.
    const WheelState& front = m_wheels[BikeFront];
    const float byForce = front.contact ? smoothstep01((run - 4.5f) / 5.0f) : 0.0f;
    if (byForce > 0.0f && v > 0.0f) {
        const Wheel& w = m_w[BikeFront];
        const Vec3 aside = cross(Vec3(0, 1, 0), ahead);
        const Vec3 pv = pointVel(m_touch);
        const float shareF = w.nominal / (m_mass * kG);
        const float yawOff = lerpf(kG * std::tan(clampf(lean, -1.0f, 1.0f)), pull, 0.5f) / run - m_angVel.y;
        const float Fy = m_mass * pull * shareF + clampf(m_inertia.y * 60.0f * yawOff / L, -1.3f * w.nominal, 1.3f * w.nominal);
        const float N = std::max(front.load, 0.3f * w.nominal);
        const float q = clampf(Fy / (w.tyre.mu * m_grip * N) - w.tyre.camberThrust * front.camber, -0.93f, 0.93f);
        const float slip = std::tan(std::asin(q) / w.tyre.Clat) / w.tyre.Blat;
        wheelTurn = lerpf(road, std::atan2(dot(pv, aside), std::max(dot(pv, ahead), 1.0f)) + slip, byForce);
    }
    const float high = std::atan(std::tan(clampf(wheelTurn, -1.2f, 1.2f)) * cosLean / cosRake);
    const float low = std::atan(m_ask * tight * std::min(1.0f, std::tan(dare) * kG / std::max(run * run * tight, 0.01f)) * L) / cosRake;
    // Leaning more than a leg would like, they catch it, whatever the keys say.
    float bars = lerpf(low, high, std::max(steering, saturate((std::fabs(lean) - 0.12f) / 0.12f) * saturate(run - 0.3f)));
    if (m_state == BikeState::Stand) bars = -0.8f * spec.steerLock;
    bars = clampf(bars, -spec.steerLock, spec.steerLock);
    const float hands = m_state == BikeState::Riding ? 10.0f : 2.5f;                // rad/s
    m_bar += clampf((bars - m_bar) * (1.0f - std::exp(-40.0f * dt)), -hands * dt, hands * dt);

    // ---- the weight ----
    m_hang = damp(m_hang, m_state == BikeState::Riding ? clampf(0.24f * lean, -0.16f, 0.16f) * smoothstep01(run / 6.0f) : 0.0f, 5.0f, dt);

    // Back over the seat to stop, down over the tank to go.
    m_brace = damp(m_brace, m_state == BikeState::Riding ? 0.09f * saturate(in.throttle) - 0.13f * saturate(in.brake) : 0.0f, 6.0f, dt);

    // ---- what helps it stand ----
    // At walking pace there is nothing for the bars to work with: legs, hips and
    // some kindness hold it, and no more than so much of it.
    m_help = 0.0f;
    if (!onRoad) return;
    const float inertia = m_inertia.z + m_mass * m_high * m_high;
    const float turning = dot(m_angVel, Vec3(0, 1, 0)) * v;                         // m/s^2 it is pulled in with
    const float hold = inertia * (55.0f * off + 13.0f * ((m_state == BikeState::Riding ? m_wantRate : 0.0f) - leanRate)) -
                       m_mass * m_high * (kG * std::sin(lean) - turning * std::cos(lean));
    float room = 0.0f;
    if (m_state == BikeState::Riding) room = std::max(spec.helpTorque * (1.0f - smoothstep01((run - 3.0f) / 1.8f)), spec.legTorque * m_footDown);
    else room = spec.legTorque;
    m_help = clampf(hold, -room, room);
}

// ------------------------------------------------------------------ a step ---
void Bike::step(float dt, const CarInput& input) {
    CarInput in = input;
    const Vec3 fwd = forward(), up = rotate(m_rot, Vec3(0, 1, 0)), right = rotate(m_rot, Vec3(1, 0, 0));
    const Vec3 ahead = normalizeSafe(Vec3(fwd.x, 0.0f, fwd.z), Vec3(0, 0, 1));
    const float v = dot(m_vel, ahead);
    float throttle = m_mounted ? saturate(in.throttle) : 0.0f;
    float brake = m_mounted ? saturate(in.brake) : 0.0f;

    // ---- a foot goes down, a foot comes up ----
    m_paddle = m_mounted && in.gearRequest == -1;
    if (in.gearRequest == -1) in.gearRequest = kGearKeep;
    if (m_state == BikeState::Riding && std::fabs(v) < 0.6f && throttle < 0.05f) m_state = BikeState::Foot;
    if (m_state == BikeState::Foot && !m_paddle && (throttle >= 0.05f || std::fabs(v) > 1.6f)) {
        m_state = BikeState::Riding;
        m_want = lean();
        m_wantRate = 0.0f;
    }
    m_footDown = moveTowards(m_footDown, m_state == BikeState::Foot || (std::fabs(v) < 1.8f && brake > 0.05f) ? 1.0f : 0.0f, 3.5f * dt);
    const bool stands = !m_paddle && throttle < 0.05f && (m_state == BikeState::Foot || m_state == BikeState::Stand);
    if (stands) brake = std::max(brake, 0.6f);
    // Not to a stand while it lies in a corner: up first, then the rest of it.
    else brake *= 1.0f - 0.8f * saturate((std::fabs(lean()) - 0.16f) / 0.14f) * (1.0f - smoothstep01((std::fabs(v) - 4.0f) / 5.0f));

    steer(dt, in, ahead, v);

    Vec3 F(0.0f, -m_mass * kG, 0.0f), T;
    const float leanNow = lean();

    // ---- springs ----
    Contact c[BikeWheels];
    for (int i = 0; i < BikeWheels; ++i) {
        const Wheel& w = m_w[i];
        WheelState& s = m_wheels[i];
        const Vec3 strut = rotate(m_rot, w.strut);
        const Vec3 axle = rotate(m_rot * (i == BikeFront ? barsTurn() : Quat::identity()), Vec3(1, 0, 0));
        const Vec3 hub = rotate(m_rot, hubAt(i, w.stand) - m_centre);
        const Vec3 at = m_org + m_loc + hub;
        float y = 0.0f;
        roadUnder(i, at, ahead, c[i].n, y);
        const Vec3 n = c[i].n;

        // A round tyre: its lowest point goes over to the side it leans to.
        const Vec3 flat = n - axle * dot(axle, n);
        const float cosCamber = length(flat);
        const float reach = (w.tyre.radius - w.crown) * cosCamber + w.crown;
        const float high = n.y * (at.y - y);
        const float along = std::max(dot(n, strut), 0.25f);
        const float deep = w.stand + (reach - high) / along;
        s.contact = deep > 0.0f;
        const float rate = m_inWas[i] < 0.0f ? 0.0f : clampf((deep - m_inWas[i]) / dt, -5.0f, 5.0f);
        m_inWas[i] = std::max(deep, 0.0f);
        s.compression = clampf(deep, 0.0f, w.travel + 0.06f);
        s.contactNormal = n;
        const Vec3 rel = hub + strut * (std::max(deep, 0.0f) - w.stand);
        c[i].at = rel - (cosCamber > 1.0e-3f ? flat / cosCamber : up) * (w.tyre.radius - w.crown) - n * w.crown;
        if (i == BikeFront) m_touch = c[i].at;
        c[i].fwd = normalizeSafe(cross(axle, n), ahead);
        c[i].side = cross(n, c[i].fwd);
        s.camber = -std::asin(clampf(dot(axle, n), -1.0f, 1.0f));
        s.steer = i == BikeFront ? m_bar : 0.0f;
        if (!s.contact) { s.load = 0.0f; m_ratio[i] = Vec3(); continue; }

        float push = w.k * deep + (rate > 0.0f ? w.c[0] : w.c[1]) * rate;
        if (deep > w.travel) push += 9.0f * w.k * (deep - w.travel);
        push = clampf(push, 0.0f, 14.0f * w.nominal);
        // The spring carries the road's whole push that is along it, and in a
        // corner most of that is not the load but the grip.
        s.load = push / clampf(along + dot(m_ratio[i], strut), 0.45f, 1.7f);
    }

    // ---- how high its nose is ----
    const float nose = std::asin(clampf(dot(fwd, c[BikeRear].n), -1.0f, 1.0f));
    const float noseRate = -dot(m_angVel, right);
    if (spec.antiWheelie && !m_wheels[BikeFront].contact && m_wheels[BikeRear].contact)
        throttle *= lerpf(0.35f, 1.0f, saturate(1.0f - (nose + 0.20f * noseRate - 0.10f) / 0.16f));
    if (spec.tcs) throttle *= lerpf(1.0f, 0.15f, saturate((m_wheels[BikeRear].slipRatio - 0.10f) / 0.14f));

    // ---- tyres ----
    float road[BikeWheels] = {}, stiff[BikeWheels] = {}, stop[BikeWheels] = {};
    const float used = saturate(std::tan(std::min(std::max(std::fabs(leanNow), std::fabs(m_want)), 1.0f)) / (0.92f * std::min(m_w[0].tyre.mu, m_w[1].tyre.mu) * m_grip));
    m_absLit = m_absLit && brake > 0.05f;
    for (int i = 0; i < BikeWheels; ++i) {
        const Wheel& w = m_w[i];
        WheelState& s = m_wheels[i];
        const float mu = s.contact ? tyre::friction(w.tyre, m_grip, m_wheelGrip[i], 1.0f, s.load, w.nominal) : 0.0f;
        const float limit = mu * s.load;
        const float r = w.tyre.radius - w.crown + w.crown * std::cos(s.camber);

        float bt = w.brake * brake;
        if (spec.abs && !stands) {
            // What this tyre has left over from the corner, as far as he can
            // tell: he does not see the oil. Then what the wheel itself says.
            const float bear = w.tyre.mu * m_grip * s.load * r * std::sqrt(std::max(1.0f - used * used, 0.01f)) * lerpf(0.97f, 0.85f, saturate(2.0f * used));
            if (bt > bear) { bt = bear; m_absLit = true; }
            const bool locks = s.contact && std::fabs(v) > 1.5f && s.slipRatio < lerpf(-0.20f, -0.09f, used);
            m_abs[i] = moveTowards(m_abs[i], locks ? 1.0f : 0.0f, (locks ? 30.0f : 7.0f) * dt);
            bt *= 1.0f - m_abs[i];
        }
        if (i == BikeFront && spec.antiStoppie && std::fabs(v) > 1.0f) {
            const float light = m_wheels[BikeRear].contact ? saturate(m_wheels[BikeRear].load / (0.10f * m_w[BikeRear].nominal)) : 0.0f;
            const float tip = saturate((-nose - 0.20f * noseRate - 0.16f) / 0.15f);
            const float busy = saturate(std::max({ used, 0.5f * std::fabs(m_ask), 4.0f * std::fabs(m_wheels[BikeRear].slipAngle) }));
            // In a bend the rear has to stay down: in the air it swings round.
            const float planted = m_wheels[BikeRear].contact ? saturate(m_wheels[BikeRear].load / ((0.12f + 0.75f * busy) * m_w[BikeRear].nominal)) : 0.0f;
            bt *= lerpf(0.90f, 1.0f, light) * (1.0f - tip) * lerpf(1.0f, lerpf(0.15f, 1.0f, planted), saturate(4.0f * busy));
        }
        if (i == BikeRear) bt += spec.rearLever * (m_mounted ? saturate(in.handbrake) : 0.0f);
        stop[i] = bt;

        if (!s.contact) {
            s.fx = s.fy = s.slipRatio = s.skid = 0.0f;
            s.slipAngle = damp(s.slipAngle, 0.0f, 10.0f, dt);
            m_stick[i] = Vec3();
            road[i] = -bt * clampf(s.omega * 2.0f, -1.0f, 1.0f);
            continue;
        }
        const Vec3 pv = pointVel(c[i].at);
        const float vLong = dot(pv, c[i].fwd), vLat = dot(pv, c[i].side);
        const float ref = tyre::slipFloor(vLong);
        s.slipRatio = (s.omega * r - vLong) / ref;
        tyre::relaxSlipAngle(w.tyre, vLong, vLat, dt, s.slipAngle);
        const tyre::Force f = tyre::force(w.tyre, mu, s.load, s.slipRatio, s.slipAngle, s.camber);
        float fx = f.x, fy = f.y;

        // Sliding along, rubber holds nothing across: a locked rear goes where
        // it likes, a locked front puts the machine on its side.
        const float slid = saturate((std::fabs(s.slipRatio) - 0.18f) / 0.45f);
        if (slid > 0.0f) {
            const float gx = s.omega * r - vLong, gy = -vLat;
            const float g = 0.88f * limit / std::max(std::sqrt(gx * gx + gy * gy), 0.4f);
            fx = lerpf(fx, g * gx, slid);
            fy = lerpf(fy, g * gy, slid);
        }

        // At a crawl the tread winds up like a spring and holds where it is.
        const float crawl = 1.0f - smoothstep01((std::sqrt(vLong * vLong + vLat * vLat) - 0.15f) / 0.9f);
        const bool held = stands && std::fabs(vLong) < 0.25f;
        if (crawl > 0.0f) {
            const float kg = w.nominal / kG;
            const float k = w.nominal / 0.012f, damping = 0.9f * std::sqrt(k * kg);
            Vec3& u = m_stick[i];
            u.y = clampf(u.y + vLat * dt, -limit / k, limit / k);
            fy = lerpf(fy, clampf(-k * u.y - damping * vLat, -limit, limit), crawl);
            if (held) {
                const float most = std::min(limit, bt / r);
                u.x = clampf(u.x + vLong * dt, -most / k, most / k);
                fx = clampf(-k * u.x - damping * vLong, -most, most);
                s.omega = 0.0f;
            } else u.x = 0.0f;
        } else m_stick[i] = Vec3();

        s.fx = fx;
        s.fy = fy;
        s.skid = std::max(tyre::skid(s.slipRatio, s.slipAngle), slid);
        const Vec3 grip = c[i].fwd * fx + c[i].side * fy;
        const Vec3 all = grip + c[i].n * s.load;
        F += all;
        T += cross(c[i].at, all);
        m_ratio[i] = lerp(m_ratio[i], s.load > 1.0f ? grip / s.load : Vec3(), 1.0f - std::exp(-90.0f * dt));

        stiff[i] = tyre::spinStiffness(w.tyre, mu, s.load, s.slipRatio, r, ref);
        const float slipW = std::fabs(s.omega - vLong / r);
        if (slipW > 1.0e-4f && std::fabs(vLong) < 0.5f && throttle < 0.05f)
            stiff[i] = std::max(stiff[i], std::fabs(fx) * r / slipW - w.tyre.inertia / dt);
        road[i] = held ? 0.0f : -fx * r - (w.tyre.rollResist * s.load * r + bt) * clampf(s.omega * 2.0f, -1.0f, 1.0f);
    }

    // ---- the engine, the box and the chain ----
    AxleState ax;
    ax.omega = m_wheels[BikeRear].omega;
    ax.inertia = m_w[BikeRear].tyre.inertia;
    ax.load = road[BikeRear];
    gears(dt, throttle, in);
    DriveInput di;
    di.throttle = throttle;
    di.clutch = saturate(in.clutch);
    di.autoClutch = in.autoClutch;
    if (saturate(in.handbrake) > 0.3f) { di.clutch = 1.0f; di.autoClutch = false; }    // in with the clutch, or the engine keeps it turning
    di.shiftUp = in.shiftUp;
    di.shiftDown = in.shiftDown;
    di.gearRequest = m_mounted ? in.gearRequest : 0;
    di.ignition = in.ignition && m_mounted;
    di.starter = in.starter || (di.ignition && !m_pt.engine().running() && !m_pt.engine().cranking());
    float drive = m_pt.update(dt, di, ax).rearTorque;
    if (stands) drive = std::min(drive, 0.0f);
    if (spec.antiWheelie && drive > 0.0f) {
        // The push that would just lift the front, less a little, and none once
        // it is up: the rest is let slip at the clutch.
        const float arm = std::max(m_centre.z - m_def.axles[1].z, 0.2f);
        const float tip = m_mass * kG * arm / m_high * m_w[BikeRear].tyre.radius;
        // Leaning, the bars are what holds it, so the front has to stay on the road.
        const float needed = saturate(std::max({ std::fabs(leanNow), std::fabs(m_want), 0.3f * std::fabs(m_ask), 0.3f * std::fabs(m_wantRate) }) / 0.30f);
        const float high = m_wheels[BikeFront].contact ? 0.0f : saturate((nose + 0.20f * noseRate - lerpf(0.08f, -0.02f, needed)) / lerpf(0.16f, 0.05f, needed));
        drive = std::min(drive, lerpf(1.02f, 0.76f, needed) * tip * (1.0f - high));
    }
    if (spec.tcs && drive > 0.0f && m_wheels[BikeRear].contact)       // what the corner leaves of the rear tyre
        drive = std::min(drive, 0.92f * m_w[BikeRear].tyre.mu * m_grip * m_wheels[BikeRear].load * m_w[BikeRear].tyre.radius *
                                std::sqrt(std::max(1.0f - sq(1.15f * used), 0.01f)));

    // ---- wheels ----
    for (int i = 0; i < BikeWheels; ++i) {
        WheelState& s = m_wheels[i];
        const float I = m_w[i].tyre.inertia;
        const float brakeK = std::fabs(s.omega) < 0.5f ? stop[i] * 2.0f : 0.0f;
        const float was = s.omega;
        if (!(stands && s.omega == 0.0f)) s.omega += (road[i] + (i == BikeRear ? drive : 0.0f)) / (I + (stiff[i] + brakeK) * dt) * dt;
        s.spin = wrapPi(s.spin + s.omega * dt);
        // What speeds a wheel up turns the machine the other way; and a wheel
        // that spins does not like to be tipped or turned.
        const Vec3 axle = rotate(m_rot * (i == BikeFront ? barsTurn() : Quat::identity()), Vec3(1, 0, 0));
        T -= axle * (I * (s.omega - was) / dt);
        T -= cross(m_angVel, axle * (I * s.omega));
    }

    // ---- air, the rider's weight, the help ----
    const Vec3 air = m_vel - m_wind;
    const float fast = length(air);
    if (fast > 0.05f) F += air * (-0.5f * kAir * spec.dragArea * fast);
    if (m_paddle && m_wheels[BikeRear].contact) F += ahead * clampf((-0.9f - v) * 500.0f, -170.0f, 170.0f);
    if (m_mounted) {
        const float press = kG * std::cos(leanNow) + m_angVel.y * v * std::sin(leanNow);
        T -= ahead * (spec.riderMass * m_hang * press);
        T += right * (spec.riderMass * m_brace * kG);
    }
    T -= ahead * m_help;
    // Standing, a leg also keeps it from turning on its patches.
    if (stands) T += Vec3(0, -1, 0) * (m_angVel.y * 60.0f);

    // ---- it moves ----
    m_vel += F * (dt / m_mass);
    const Vec3 t = rotate(conjugate(m_rot), T), w = rotate(conjugate(m_rot), m_angVel);
    const Vec3 turn = t - cross(w, w * m_inertia);
    m_angVel += rotate(m_rot, Vec3(turn.x / m_inertia.x, turn.y / m_inertia.y, turn.z / m_inertia.z)) * dt;
    m_angVel = clampLength(m_angVel, 25.0f);
    m_loc += m_vel * dt;
    const Quat dq(m_angVel.x * 0.5f * dt, m_angVel.y * 0.5f * dt, m_angVel.z * 0.5f * dt, 0.0f);
    const Quat add = dq * m_rot;
    m_rot = normalize(Quat(m_rot.x + add.x, m_rot.y + add.y, m_rot.z + add.z, m_rot.w + add.w));
    hitBoxes();
    if (m_state == BikeState::Down) return;

    // ---- does it still stand ----
    const WheelState& rear = m_wheels[BikeRear];
    const float leaning = lean();
    m_slid += dt;
    if (rear.contact && std::fabs(rear.slipAngle) > 0.16f && std::fabs(v) > 4.0f) { m_slid = 0.0f; m_slidLean = leaning; }
    // The pegs reach the road before the tyres give up; what holds it off from
    // there on is metal.
    m_scrape = m_state == BikeState::Riding && std::fabs(leaning) > spec.leanMax + 0.02f && rear.contact && std::fabs(v) > 1.0f;
    if (m_scrape) {
        const int side = leaning < 0.0f ? 0 : 1;
        m_scrapeAt = toWorld(mirrored(m_def.ride.peg, side) + Vec3(side ? 0.05f : -0.05f, 0, 0));
        m_scrapeAt.y = surface(m_scrapeAt.x, m_scrapeAt.z, m_scrapeAt.y + 0.3f);
    }
    if (std::fabs(leaning) > kDownLean) {
        const bool other = m_slid < 1.5f && leaning * m_slidLean < 0.0f;
        goDown(other ? BikeFall::HighSide : m_slid < 1.5f || std::fabs(v) > 4.0f ? BikeFall::LowSide : BikeFall::Dropped);
    } else if (std::fabs(nose) > kDownPitch) goDown(BikeFall::Over);
    // Thrown over the top: the machine snaps upright faster than anybody holds on.
    else if (m_slid < 0.8f && std::fabs(m_slidLean) > 0.30f && -dot(m_angVel, ahead) * m_slidLean < 0.0f &&
             std::fabs(dot(m_angVel, ahead)) > 5.0f && std::fabs(v) > 5.0f) goDown(BikeFall::HighSide);
}

void Bike::update(float dt, const CarInput& in) {
    m_impacts.clear();
    if (!m_ready || !(dt > 0.0f)) return;
    if (m_state == BikeState::Down) {
        // The wreck is moved from outside; the wheels run on, the engine stalls.
        for (WheelState& w : m_wheels) {
            w.omega = damp(w.omega, 0.0f, 0.5f, dt);
            w.spin = wrapPi(w.spin + w.omega * dt);
            w.contact = false;
            w.load = w.fx = w.fy = w.skid = 0.0f;
            w.compression = damp(w.compression, 0.0f, 8.0f, dt);
        }
        AxleState ax;
        DriveInput di;
        di.gearRequest = 0;
        di.ignition = false;
        m_pt.update(std::min(dt, 0.05f), di, ax);
        finish();
        return;
    }
    dt = std::min(dt, 0.25f);
    m_shock = std::max(m_shock - 3.0f * dt, 0.0f);
    const int n = std::max(1, (int)std::ceil(dt * kStepsPerSecond - 1.0e-3f));
    m_org = m_pos;
    CarInput once = in;
    for (int i = 0; i < n && m_state != BikeState::Down; ++i) {
        step(dt / (float)n, once);
        once.shiftUp = once.shiftDown = false;
    }
    if (m_state != BikeState::Down) {
        m_pos = m_org + m_loc;
        m_loc = m_loc - (m_pos - m_org);        // what the sum was too coarse to take
    }
    finish();
}

// Where everything is now, for whoever asks.
void Bike::finish() {
    m_machine = m_pos + rotate(m_rot, machineCentre() - m_centre);
    m_touch = rotate(m_rot, Vec3(0.0f, -m_centre.y, m_def.axles[0].z - m_centre.z));
    for (int i = 0; i < BikeWheels; ++i) {
        WheelState& s = m_wheels[i];
        const Quat turn = i == BikeFront ? barsTurn() : Quat::identity();
        s.pos = toWorld(hubAt(i, s.compression));
        s.rot = m_rot * turn * Quat::rotX(s.spin);
        s.contactPoint = s.pos - s.contactNormal * m_w[i].tyre.radius;
        if (s.contact) {
            const Vec3 axle = rotate(m_rot * turn, Vec3(1, 0, 0));
            const Vec3 flat = normalizeSafe(s.contactNormal - axle * dot(axle, s.contactNormal), s.contactNormal);
            s.contactPoint = s.pos - flat * (m_w[i].tyre.radius - m_w[i].crown) - s.contactNormal * m_w[i].crown;
        }
    }
}

// ------------------------------------------------------------------- asked ---
float Bike::speed() const { return dot(m_vel, forward()); }

float Bike::lean() const {
    return std::atan2(-rotate(m_rot, Vec3(1, 0, 0)).y, rotate(m_rot, Vec3(0, 1, 0)).y);
}

float Bike::pitch() const { return std::asin(clampf(forward().y, -1.0f, 1.0f)); }

Vec3 Bike::toWorld(const Vec3& p) const { return m_pos + rotate(m_rot, p - m_centre); }

Mat4 Bike::bodyMatrix() const { return matFromQuatPos(m_rot, toWorld(Vec3())); }

Mat4 Bike::forkMatrix() const {
    const Vec3 h = headOf(m_def);
    const Quat q = barsTurn();
    return matFromQuatPos(m_rot * q, toWorld(h - rotate(q, h)));
}

Mat4 Bike::sliderMatrix() const {
    const Vec3 h = headOf(m_def);
    const Quat q = barsTurn();
    const Wheel& w = m_w[BikeFront];
    return matFromQuatPos(m_rot * q, toWorld(h - rotate(q, h) + w.strut * (m_wheels[BikeFront].compression - w.stand)));
}

Mat4 Bike::armMatrix() const {
    const int part = m_def.firstOf(PartKind::SwingArm);
    const Vec3 hub = m_w[BikeRear].hub;
    Vec3 pivot = hub + Vec3(0.0f, 0.06f, 0.52f);
    if (part >= 0) {
        const PartDef& p = m_def.parts[(size_t)part];
        pivot = Vec3(0.0f, p.center.y + 0.02f, p.center.z + p.half.z);
    }
    const Vec3 was = hub - pivot, now = hubAt(BikeRear, m_wheels[BikeRear].compression) - pivot;
    const Quat q = Quat::rotX(std::atan2(now.y, -now.z) - std::atan2(was.y, -was.z));
    return matFromQuatPos(m_rot * q, toWorld(pivot - rotate(q, pivot)));
}

Mat4 Bike::wheelMatrix(int i) const { return matFromQuatPos(m_wheels[i].rot, m_wheels[i].pos); }

RiderPoints Bike::rider() const {
    RiderPoints p;
    const RideDef& e = m_def.ride;
    const Vec3 h = headOf(m_def);
    const Quat q = barsTurn();
    p.hip = toWorld(e.hip);
    for (int i = 0; i < 2; ++i) {
        p.grip[i] = toWorld(h + rotate(q, mirrored(e.grip, i) - h));
        p.peg[i] = toWorld(mirrored(e.peg, i));
        p.knee[i] = toWorld(mirrored(e.knee, i));
        const Vec3 out = normalizeSafe(projectOnPlane(rotate(m_rot, Vec3(i ? 1.0f : -1.0f, 0, 0)), Vec3(0, 1, 0)), Vec3(1, 0, 0));
        Vec3 f = toWorld(Vec3(0.0f, 0.0f, e.peg.z + 0.12f)) + out * (std::fabs(e.peg.x) + 0.14f);
        f.y = surface(f.x, f.z, m_machine.y);
        p.footDown[i] = f;
    }
    p.rot = m_rot;
    p.bars = m_rot * q;
    p.hang = m_hang;
    p.brace = m_brace;
    p.foot = m_footDown;
    return p;
}

} // namespace pm
