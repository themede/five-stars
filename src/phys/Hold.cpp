// =============================================================================
//  Hold.cpp - the hand as a force.
// =============================================================================
#include "Hold.h"
#include "Collide.h"
#include "Hull.h"
#include <algorithm>
#include <cmath>

namespace pm {

static Vec3 rotVec(Quat q) {
    if (q.w < 0.0f) q = Quat(-q.x, -q.y, -q.z, -q.w);
    const float s = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
    if (s < 1.0e-7f) return Vec3(q.x, q.y, q.z) * 2.0f;
    return Vec3(q.x, q.y, q.z) * (2.0f * std::atan2(s, q.w) / s);
}

// How far the body sticks out from its centre of mass that way, turned to q.
static float reachAlong(const RigidBody& b, const Quat& q, const Vec3& dir) {
    RigidBody o = b;
    o.q = q;
    float far = -1.0e9f;
    for (int i = 0, n = rigidShapeCount(o); i < n; ++i) {
        ConvexShape s;
        rigidShapeAt(o, i, o.x, s);
        if (s.kind == ConvexShape::Round) {
            far = std::max(far, std::max(dot(s.a0, dir), dot(s.a1, dir)) + s.r);
        } else if (s.kind == ConvexShape::Box) {
            float e = dot(s.box.c, dir);
            for (int k = 0; k < 3; ++k) e += std::fabs(dot(s.box.ax[k], dir)) * s.box.h[k];
            far = std::max(far, e);
        } else {
            for (const Vec3& v : s.hull.h->verts)
                far = std::max(far, dot(s.hull.c + s.hull.ax[0] * v.x + s.hull.ax[1] * v.y + s.hull.ax[2] * v.z, dir));
        }
    }
    return far;
}

void Hold::init(PropWorld& props, const HoldSpec& s) {
    shutdown();
    spec = s;
    m_props = &props;
    props.phys().addHook(this);
}

void Hold::shutdown() {
    if (!m_props) return;
    m_props->phys().removeHook(this);
    m_props = nullptr;
    m_state = HoldState::Empty;
}

int Hold::body() const {
    return m_state != HoldState::Empty && m_props->alive(m_prop) ? m_props->body(m_prop) : -1;
}

Vec3 Hold::grip() const {
    const int i = body();
    if (i < 0) return m_eye;
    const RigidBody& b = m_props->phys().rigids().body(i);
    return b.x + rotate(b.q, m_grip);
}

void Hold::aim(const Vec3& eye, const Vec3& dir, float frameDt) {
    m_left = std::max(frameDt, m_props->phys().stepDt);
    // Smoothed: the eyes move by whole steps, the frame is not a whole number of them.
    const Vec3 v = m_aimed ? clampLength((eye - m_eye) / m_left, 60.0f) : Vec3();
    m_eyeVel += (v - m_eyeVel) * std::min(1.0f, m_left / 0.08f);
    m_aimed = true;
    m_eye = eye;
    m_dir = normalizeSafe(dir, m_dir);
    // Straight up or down there is no heading: keep the last.
    if (lengthXZ(m_dir) > 0.05f) m_yaw = std::atan2(m_dir.x, m_dir.z);
    if (m_state == HoldState::Empty) return;
    if (!m_props->alive(m_prop)) { let(HoldEnd::Gone); return; }       // broken in their hands since the last step
    // From wherever it has got to, to where it should be by the frame's end:
    // a frame that ran one step and one that ran two come out the same.
    // Those eyes will have moved on by then too: without it a thing carried at
    // a run is nearer the face at 30 fps than at 144.
    m_goVel = (goal() + m_eyeVel * m_left - m_go) / m_left;
}

Vec3 Hold::goal() const {
    const RigidBody& b = m_props->phys().rigids().body(m_props->body(m_prop));
    // Along the floor, whether they look at it or at the door behind it.
    if (m_state == HoldState::Drag) {
        const Vec3 at = m_eye + Vec3(std::sin(m_yaw), 0, std::cos(m_yaw)) * m_gripDist;
        return Vec3(at.x, grip().y, at.z);
    }
    const Quat q = Quat::rotY(m_yaw) * m_rel;
    const float back = reachAlong(b, q, -m_dir), deep = reachAlong(b, q, m_dir);
    // A big thing is carried lower, or there is nothing to be seen past it.
    const Vec3 low(0.0f, -clampf(0.9f * reachAlong(b, q, Vec3(0, 1, 0)), 0.05f, 0.40f), 0.0f);
    float d = std::max(0.30f + back, 0.55f);
    PhysRayHit h;
    const Vec3 from = m_eye + low;
    if (physRayStatic(m_props->phys().statics(), from, from + m_dir * (d + deep), h))
        d = std::max(h.t * (d + deep) - deep, 0.35f);
    return from + m_dir * d - Vec3(0.0f, m_low, 0.0f);
}

PropHandle Hold::look(PhysRayHit* hit) const {
    PhysRayHit h;
    if (!physRay(m_props->phys(), m_eye, m_eye + m_dir * spec.reach, h) || h.body < 0) return PropHandle();
    if (hit) *hit = h;
    return m_props->ofBody(h.body);
}

bool Hold::grab() {
    PhysRayHit h;
    const PropHandle p = look(&h);
    return m_props->alive(p) && grab(p, h.point);
}

bool Hold::grab(PropHandle h, const Vec3& at) {
    if (!m_props->alive(h)) return false;
    if (m_state != HoldState::Empty) let(HoldEnd::Dropped);
    RigidSet& rs = m_props->phys().rigids();
    RigidBody& b = rs.body(m_props->body(h));
    if (b.invMass <= 0.0f) return false;
    rs.wakeGroup(b.group);
    m_prop = h;
    m_low = m_lost = m_rest = 0.0f;
    m_swung = false;
    m_rel = conjugate(Quat::rotY(m_yaw)) * b.q;
    m_grip = rotate(conjugate(b.q), at - b.x);
    m_gripDist = std::max(lengthXZ(at - m_eye), 0.3f);
    m_state = (b.mass() - m_props->wet(h).added) * length(m_props->phys().gravity) <= spec.lift ? HoldState::Carry : HoldState::Drag;
    // The hand starts where the thing is, not where the eyes want it.
    m_go = m_at = m_state == HoldState::Drag ? at : b.x;
    m_goVel = m_atVel = Vec3();
    m_reaction = Vec3();
    return true;
}

void Hold::turn(float yaw, float pitch) {
    if (m_state != HoldState::Carry) return;
    m_rel = normalize(Quat::rotY(yaw) * Quat::rotX(pitch) * m_rel);
}

void Hold::let(HoldEnd why) {
    m_last = m_prop;
    m_state = HoldState::Empty;
    m_end = why;
    m_prop = PropHandle();
    m_reaction = Vec3();
}

void Hold::drop() { if (m_state != HoldState::Empty) let(HoldEnd::Dropped); }

void Hold::putDown() {
    if (m_state == HoldState::Carry) m_state = HoldState::PutDown;
    else if (m_state == HoldState::Drag) let(HoldEnd::SetDown);
}

float Hold::throwSpeed(float mass, float effort) const {
    // What the arms have left once they hold it up, over the length of the
    // swing, and never more than the energy a swing has.
    const float w = mass * length(m_props->phys().gravity);
    const float push = w < spec.force ? std::sqrt(spec.force * spec.force - w * w) : 0.0f;
    const float e = saturate(effort) * std::min(spec.throwEnergy, push * spec.throwStroke);
    return std::sqrt(2.0f * e / (mass + spec.throwMass));
}

void Hold::throwIt(const Vec3& dir, float effort) {
    if (m_state == HoldState::Drag) { let(HoldEnd::Dropped); return; }
    if (m_state != HoldState::Carry && m_state != HoldState::PutDown) return;
    if (!m_props->alive(m_prop)) { let(HoldEnd::Gone); return; }
    m_throwDir = normalizeSafe(dir, m_dir);
    m_throwV = throwSpeed(m_props->mass(m_prop), effort);
    if (m_throwV < 0.05f) { let(HoldEnd::Dropped); return; }
    m_throwFor = 2.0f * spec.throwStroke / m_throwV;
    m_throwT = 0.0f;
    m_state = HoldState::Throw;
}

// ------------------------------------------------------------- the force ---
void Hold::turnTo(RigidBody& b, float dt) {
    const Quat want = Quat::rotY(m_yaw) * m_rel;
    const Vec3 e = rotVec(want * conjugate(b.q));
    const float I = 1.0f / std::max(std::min(b.invI.x, std::min(b.invI.y, b.invI.z)), 1.0e-6f);
    const float w = std::sqrt(80.0f / (I + 0.15f));         // 80 N m per rad of wrist and elbow
    const Vec3 rate = clampLength(e * (0.5f * w), 6.0f);
    const Vec3 a = (rate - b.w) * (2.0f * w / (1.0f + 2.0f * w * dt));
    const Vec3 l = rotate(conjugate(b.q), a);
    const Vec3 T = rotate(b.q, Vec3(l.x / std::max(b.invI.x, 1e-6f), l.y / std::max(b.invI.y, 1e-6f),
                                    l.z / std::max(b.invI.z, 1e-6f)));
    b.torque += clampLength(T, spec.torque);
}

void Hold::carry(RigidBody& b, float dt) {
    const float m = b.mass(), g = length(m_props->phys().gravity);
    // A spring of the arms' stiffness with the arms' own weight on it: heavy
    // things come round slowly, and nothing comes round faster than a hand.
    const float w = std::sqrt(spec.stiffness / (m + spec.armMass));
    const Vec3 v = m_eyeVel + clampLength(m_atVel - m_eyeVel + (m_at - b.x) * (0.5f * w), spec.handSpeed);
    Vec3 F = (v - b.v) * (m * 2.0f * w / (1.0f + 2.0f * w * dt));
    // Hold up all but what makes it hang by weight over stiffness.
    // The water round it is in its mass but not in its weight.
    F.y += (m - m_props->wet(m_prop).added) * g * spec.armMass / (m + spec.armMass);
    F = clampLength(F, spec.force);
    b.force += F;
    m_reaction = -F;
    turnTo(b, dt);
}

void Hold::drag(RigidBody& b, float dt) {
    // By the side that was taken hold of, but low down: a wardrobe on concrete
    // pulled by its middle comes down on whoever pulls, and they know it.
    const Vec3 at = b.x + rotate(b.q, m_grip);
    const Vec3 r(at.x - b.x.x, std::min(at.y - b.x.y, -0.7f * reachAlong(b, b.q, Vec3(0, -1, 0))), at.z - b.x.z);
    const float m = b.mass();
    Vec3 e = m_at - at;
    e.y = 0.0f;
    const Vec3 v = b.pointVel(b.x + r);
    // Straight arms: all of the pull within a hand's breadth.
    const float w = 12.0f;
    Vec3 want = m_atVel + clampLength(e * (0.5f * w), 1.2f) - v;
    want.y = 0.0f;
    const Vec3 dir = normalizeSafe(want, Vec3());
    const float mAt = 1.0f / std::max(rigidInvMassAt(b, r, dir), 1.0e-6f);
    Vec3 F = clampLength(want * (mAt * 2.0f * w / (1.0f + 2.0f * w * dt)), spec.pull);
    // The same hands take a little of its weight off the floor.
    const float up = std::min(0.3f * m * length(m_props->phys().gravity),
                              std::sqrt(std::max(spec.force * spec.force - dot(F, F), 0.0f)));
    F.y += up * saturate(length(e) / 0.1f);
    b.force += F;
    b.torque += cross(r, F);
    m_reaction = -F;
}

void Hold::swing(RigidBody& b, float dt) {
    m_throwT += dt;
    const float m = b.mass();
    const Vec3 v = m_atVel + m_throwDir * (m_throwV * std::min(m_throwT / m_throwFor, 1.0f));
    Vec3 F = (v - b.v) * (m / dt) - m_props->phys().gravity * m;
    // Whatever the swing takes, and a little over; an obstacle gets no more.
    const float cap = 1.5f * (m * m_throwV / m_throwFor) + m * length(m_props->phys().gravity);
    F = clampLength(F, std::min(cap, 2.0f * spec.force));
    b.force += F;
    m_reaction = -F;
    m_swung = m_throwT >= m_throwFor - 0.5f * dt;   // out of the hand after this step
}

void Hold::beforeStep(float dt) {
    if (m_state == HoldState::Empty) return;
    if (m_state == HoldState::Throw && m_swung) { let(HoldEnd::Thrown); return; }
    if (!m_props->alive(m_prop)) { let(HoldEnd::Gone); return; }
    RigidSet& rs = m_props->phys().rigids();
    RigidBody& b = rs.body(m_props->body(m_prop));
    rs.wakeGroup(b.group);

    if (m_state == HoldState::PutDown) {
        m_low += 0.5f * dt;
        m_goVel.y = -0.5f;
    }
    // Eyes that stop reporting stop moving: one step past the frame, no more.
    if (m_left <= -dt) m_goVel = m_eyeVel = Vec3();
    m_left -= dt;
    m_go += m_goVel * dt;
    // The hand after the eyes: a second-order follower, so its speed has no
    // steps in it either.
    const float W = 60.0f;
    m_atVel += ((m_go - m_at) * (W * W) + (m_goVel - m_atVel) * (2.0f * W)) * (dt / (1.0f + 2.0f * W * dt + W * W * dt * dt));
    // Eyes flick right round in a tenth of a second; arms do not. And the hand
    // is on the thing: it cannot be far ahead of it.
    m_atVel = m_eyeVel + clampLength(m_atVel - m_eyeVel, spec.handSpeed);
    m_at += m_atVel * dt;
    const Vec3 held = m_state == HoldState::Drag ? b.x + rotate(b.q, m_grip) : b.x;
    m_at = held + clampLength(m_at - held, 0.5f);

    switch (m_state) {
    case HoldState::Carry:
    case HoldState::PutDown: carry(b, dt); break;
    case HoldState::Drag:    drag(b, dt); break;
    case HoldState::Throw:   swing(b, dt); return;
    case HoldState::Empty:   return;
    }

    // Standing on something: the hand goes on down and it does not.
    if (m_state == HoldState::PutDown) {
        const float hang = b.mass() * length(m_props->phys().gravity) / spec.stiffness;
        const bool stands = b.x.y - m_at.y > hang + 0.05f && std::fabs(b.v.y) < 0.05f;
        m_rest = stands ? m_rest + dt : 0.0f;
        if (m_rest > 0.1f) { let(HoldEnd::SetDown); return; }
        if (m_low > 3.0f) { let(HoldEnd::Dropped); return; }
    }

    Vec3 gap = m_go - held;
    if (m_state != HoldState::Carry) gap.y = 0.0f;
    // Out of reach and not coming, or on the other side of a wall.
    bool lost = length(gap) > spec.letGo && dot(b.v - m_eyeVel, normalizeSafe(gap, Vec3())) < 0.3f;
    PhysRayHit h;
    if (!lost && length(gap) > 0.3f) lost = physRayStatic(m_props->phys().statics(), m_eye, held, h) && h.t < 0.95f;
    m_lost = lost ? m_lost + dt : 0.0f;
    if (m_lost > spec.letGoTime) let(HoldEnd::OutOfReach);
}

} // namespace pm
