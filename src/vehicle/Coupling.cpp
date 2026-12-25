// =============================================================================
//  Coupling.cpp - see Coupling.h.
// =============================================================================
#include "Coupling.h"
#include <algorithm>
#include <cmath>
#include "VehicleDef.h"

namespace pm {

namespace {

// N m a radian a fifth wheel and the frame under it give in roll: about 45
// kN m a degree, the soft end of what is measured on tractors.
constexpr float kPlateRoll = 2.6e6f;

Vec3 perInertia(const Quat& q, const Vec3& I, const Vec3& t) {
    const Vec3 b = rotate(conjugate(q), t);
    return rotate(q, Vec3(b.x / I.x, b.y / I.y, b.z / I.z));
}

Vec3 solve3(const Vec3& c0, const Vec3& c1, const Vec3& c2, const Vec3& b) {
    const Vec3 r0 = cross(c1, c2);
    const float det = dot(c0, r0);
    if (std::fabs(det) < 1.0e-20f) return Vec3();
    return Vec3(dot(b, r0), dot(b, cross(c2, c0)), dot(b, cross(c0, c1))) * (1.0f / det);
}

// The plate's own height is where the pin sits when both stand by themselves.
int couplingPart(const VehicleDef& d, bool tows) {
    const int plate = tows ? d.firstOf(PartKind::FifthWheel) : -1;
    return plate >= 0 ? plate : d.firstOf(PartKind::Hitch);
}

// The angle at which the trailer's box and the tractor's cab first overlap,
// looking down, both about the pin.
float swingLimit(const VehicleDef& a, const VehicleDef& b) {
    const int cab = a.firstOf(PartKind::Cabin);
    if (cab < 0) return 3.0f;
    const Vec3 pa = a.parts[(size_t)couplingPart(a, true)].center, pb = b.parts[(size_t)couplingPart(b, false)].center;
    const PartDef& c = a.parts[(size_t)cab];
    const float back = c.center.z - c.half.z - pa.z, front = c.center.z + c.half.z - pa.z, half = c.half.x;
    const float nose = b.zFront - pb.z, wide = 0.5f * b.width, tail = nose - b.length;
    auto meets = [&](float t) {
        const float s = std::sin(t), k = std::cos(t);
        for (int i = 0; i <= 8; ++i) {      // along the trailer's nose, and along the cab's back
            const float u = -1.0f + 0.25f * (float)i;
            const float x = u * wide * k + nose * s, z = nose * k - u * wide * s;
            if (std::fabs(x) < half && z > back && z < front) return true;
            const float X = u * half * k - back * s, Z = u * half * s + back * k;
            if (std::fabs(X) < wide && Z < nose && Z > tail) return true;
        }
        return false;
    };
    for (float t = 0.0f; t < 3.0f; t += 0.01f) if (meets(t)) return t > 0.0f ? t : 3.0f;
    return 3.0f;
}

} // namespace

// Springs again, for what stands on them now; the aids stay as they were set.
void Coupling::stand(Vehicle& v) {
    const bool abs = v.spec.abs, tcs = v.spec.tcs, esc = v.spec.esc;
    v.rebuildFromDef();
    v.spec.abs = abs; v.spec.tcs = tcs; v.spec.esc = esc;
}

bool Coupling::join(Vehicle& tractor, Vehicle& trailer) {
    release();
    if (!tractor.m_def || !trailer.m_def || trailer.m_powered || trailer.m_coupled || tractor.m_coupled) return false;
    if (couplingPart(*tractor.m_def, true) < 0 || couplingPart(*trailer.m_def, false) < 0) return false;
    const Vec3 at(tractor.position().x, tractor.position().y - tractor.spec.cgHeight + tractor.m_sink, tractor.position().z);
    const float yaw = std::atan2(tractor.forward().x, tractor.forward().z);
    m_a = &tractor;
    m_b = &trailer;
    m_plate = tractor.m_def->firstOf(PartKind::FifthWheel) >= 0;
    m_limit = swingLimit(*tractor.m_def, *trailer.m_def);
    // The trailer first: what it leaves on the pin is what the tractor stands under.
    m_b->m_coupled = m_a->m_coupled = true;
    stand(*m_b);
    m_a->m_hitchUp = -m_b->m_hitchUp;
    stand(*m_a);
    place(at, yaw);
    return true;
}

void Coupling::release() {
    if (!m_a) return;
    m_a->m_coupled = m_b->m_coupled = false;
    m_a->m_hitchUp = 0.0f;
    stand(*m_a);
    stand(*m_b);
    m_a = m_b = nullptr;
}

void Coupling::place(const Vec3& groundPos, float yaw, float angle) {
    if (!m_a) return;
    m_a->place(groundPos, yaw);
    // Pin to plate; what the two heights differ by, the trailer takes up by
    // standing nose up or down about its axles.
    const Vec3 pin = m_a->m_pos + rotate(m_a->m_rot, m_a->m_hitch);
    const Vec3 under = pin - rotate(Quat::rotY(yaw - angle), Vec3(m_b->m_hitch.x, 0.0f, m_b->m_hitch.z));
    m_b->place(Vec3(under.x, m_b->m_heightFn ? m_b->m_heightFn(m_b->m_heightUser, under.x, under.z) : groundPos.y, under.z), yaw - angle);
    float zAxles = 0.0f;
    for (int i = 0; i < m_b->axleCount(); ++i) zAxles += m_b->m_axle[i].z / (float)m_b->axleCount();
    const Vec3 was = m_b->m_pos + rotate(m_b->m_rot, m_b->m_hitch);
    const float lift = (pin.y - was.y) / std::max(m_b->m_hitch.z - zAxles, 1.0f);
    m_b->m_rot = m_b->m_rot * Quat::rotX(-lift);
    m_b->m_pos = pin - rotate(m_b->m_rot, m_b->m_hitch);
    m_force = Vec3(0.0f, m_b->m_hitchUp, 0.0f);
    m_roll = 0.0f;
    m_touch = false;
}

float Coupling::angle() const {
    if (!m_a) return 0.0f;
    const Vec3 a = m_a->forward(), b = m_b->forward();
    return wrapPi(std::atan2(a.x, a.z) - std::atan2(b.x, b.z));
}

float Coupling::gap() const {
    if (!m_a) return 0.0f;
    return length(m_a->m_pos + rotate(m_a->m_rot, m_a->m_hitch) - m_b->m_pos - rotate(m_b->m_rot, m_b->m_hitch));
}

void Coupling::update(float dt, const CarInput& in) {
    if (!m_a) return;
    // Vehicle::update's own steps: a stiff spring on a light wheel wants them short.
    const int steps = std::min(std::max((int)std::ceil(std::max(dt, 1.0e-5f) * 240.0f), 1), 24);
    const float sub = dt / (float)steps;
    m_a->clearFrame();
    m_b->clearFrame();
    CarInput once = in, behind;
    behind.brake = in.brake;
    behind.handbrake = in.handbrake;
    for (int i = 0; i < steps; ++i) {
        Vec3 Fa, Ta, Fb, Tb;
        m_a->solveForces(sub, once, Fa, Ta);
        m_b->solveForces(sub, behind, Fb, Tb);
        m_a->moveVelocity(sub, Fa, Ta);
        m_b->moveVelocity(sub, Fb, Tb);
        solve(sub);
        // Both are parked or neither is: a trailer held still on its own while
        // the tractor pulls away would be a brake nobody asked for.
        m_b->m_drivePedal = m_a->m_drivePedal;
        m_a->movePosition(sub, once);
        m_b->movePosition(sub, behind);
        once.shiftUp = once.shiftDown = false;
        once.starter = false;
        once.gearRequest = kGearKeep;
    }
}

void Coupling::solve(float dt) {
    Vehicle &A = *m_a, &B = *m_b;
    const Vec3 ra = rotate(A.m_rot, A.m_hitch), rb = rotate(B.m_rot, B.m_hitch);
    const float inv = 1.0f / A.spec.mass + 1.0f / B.spec.mass;
    auto give = [&](const Vec3& e) {        // what the pin's two halves do about a push e, against each other
        return e * inv + cross(perInertia(A.m_rot, A.m_inertia, cross(ra, e)), ra) + cross(perInertia(B.m_rot, B.m_inertia, cross(rb, e)), rb);
    };
    const Vec3 k0 = give(Vec3(1, 0, 0)), k1 = give(Vec3(0, 1, 0)), k2 = give(Vec3(0, 0, 1));
    const Vec3 off = (B.m_pos + rb) - (A.m_pos + ra);
    const Vec3 bias = clampLength(off * (0.15f / dt), 1.5f);

    // Roll: the axis square to the plate's cross pin and to the kingpin. Zero
    // when the trailer's up is square to the tractor's side.
    const Vec3 side = A.right(), post = B.up();
    const Vec3 axis = cross(side, post);
    const float across = length(axis);
    const Vec3 n = across > 0.2f ? axis * (1.0f / across) : Vec3();
    const float lean = dot(side, post);     // + : the trailer leans to the tractor's right, about -n
    // The spring over a whole step, solved for the end of it: it cannot ring.
    const float damp = 2.0e5f;
    const float soft = 1.0f / (dt * (damp + dt * kPlateRoll));
    const float push = lean * dt * kPlateRoll * soft;
    const float kRoll = dot(n, perInertia(A.m_rot, A.m_inertia, n) + perInertia(B.m_rot, B.m_inertia, n)) + soft;

    // The yaw stop. One way only.
    const float t = angle();
    m_touch = std::fabs(t) > m_limit;
    const Vec3 up = A.up() * signf(t);
    const float kStop = dot(up, perInertia(A.m_rot, A.m_inertia, up) + perInertia(B.m_rot, B.m_inertia, up));

    Vec3 total;
    float roll = 0.0f, stop = 0.0f;
    auto twist = [&](const Vec3& j) {       // on the trailer, and back on the tractor
        B.m_angVel += perInertia(B.m_rot, B.m_inertia, j);
        A.m_angVel -= perInertia(A.m_rot, A.m_inertia, j);
    };
    for (int it = 0; it < 12; ++it) {
        const Vec3 apart = (B.m_vel + cross(B.m_angVel, rb)) - (A.m_vel + cross(A.m_angVel, ra));
        const Vec3 j = solve3(k0, k1, k2, (apart + bias) * -1.0f);
        total += j;
        B.m_vel += j * (1.0f / B.spec.mass);
        A.m_vel -= j * (1.0f / A.spec.mass);
        B.m_angVel += perInertia(B.m_rot, B.m_inertia, cross(rb, j));
        A.m_angVel -= perInertia(A.m_rot, A.m_inertia, cross(ra, j));
        if (m_plate && across > 0.2f) {
            const float dj = (push - dot(B.m_angVel - A.m_angVel, n) - soft * roll) / kRoll;
            roll += dj;
            twist(n * dj);
        }
        if (m_touch) {
            const float dj = std::max((dot(A.m_angVel - B.m_angVel, up) + 0.1f * (std::fabs(t) - m_limit) / dt) / kStop, -stop);
            stop += dj;
            twist(up * dj);
        }
    }
    m_force = total * (1.0f / dt);
    m_roll = roll / dt;
}

} // namespace pm
