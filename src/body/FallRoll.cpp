// =============================================================================
//  FallRoll.cpp - into the middle of a roll, and out of it.
// =============================================================================
#include "FallRoll.h"
#include "Tumble.h"

namespace pm {

using namespace fallkit;

void FallRoll::init(const HumanRig& rig, const Physique& phys) {
    m_rig = &rig;
    m_path.init(&rig, phys);
    m_from.init(rig.skel);
    m_out.init(rig.skel);
    m_mix.init(rig.skel);
    m_state = State::Off;
}


float FallRoll::over(const BodySense& s, const Vec3& dir) {
    return std::atan2(dot(s.up, dir), s.up.y);
}
float FallRoll::overRate(const BodySense& s, const Vec3& dir) {
    const Vec3 d = s.at(Part::Chest).pos - s.at(Part::Pelvis).pos;
    const Vec3 v = s.at(Part::Chest).vel - s.at(Part::Pelvis).vel;
    const float len = std::max(length(d), 0.10f);
    // Along the arc the chest makes about the pelvis, in the plane of travel.
    const Vec3 tangent = dir * s.up.y - Vec3(0, dot(s.up, dir), 0);
    return dot(v, tangent) / len;
}

float FallRoll::overOf(const Pose& p) const {
    const Vec3 u = partCentre(*m_rig, p, Part::Chest) - partCentre(*m_rig, p, Part::Pelvis);
    return std::atan2(dot(u, m_dir), u.y);
}

bool FallRoll::wanted(const BodySense& s) {
    const Vec3 flat(s.comVel.x, 0, s.comVel.z);
    const float speed = length(flat);
    if (speed < 2.0f || ability(s) < 0.45f) return false;
    if (s.at(Part::Chest).touching || s.at(Part::Head).touching || s.at(Part::Pelvis).touching) return false;
    // On a knee there is no springing over it: the path would drag the body along.
    for (Part p : { Part::ShinL, Part::ShinR })
        if (s.at(p).touching && s.at(p).touchNormal.y > 0.35f) return false;
    const Vec3 dir = flat * (1.0f / speed);
    const float at = over(s, dir), rate = overRate(s, dir), t = timeToChest(s);
    if (at < 0.35f || t < 0.06f) return false;
    const float landing = at + rate * t;             // how far round it will be as it lands
    // On the front the arms can still deal with a body coming in head low; on
    // the back and the side there is only the neck.
    const bool front = dot(s.fwd, dir) > 0.5f;
    const bool turns = speed > (front ? 2.4f : 2.0f) && landing > (front ? 1.95f : 1.90f);
    const bool fast = speed > 4.0f && landing > 1.2f && dot(s.fwd, dir) > -0.3f;
    if (!turns && !fast) return false;
    // A staircase has its own way of rolling, but one may fly right over it.
    return Tumble::holds(Tumble::gradeAt(s, s.com + flat * std::min(t, 0.6f)));
}

bool FallRoll::begin(const BodySense& s, bool up) {
    m_state = State::Off;
    if (!m_rig) return false;
    const float speed = std::max(lengthXZ(s.comVel), 0.1f);
    m_dir = Vec3(s.comVel.x / speed, 0, s.comVel.z / speed);
    m_vel = s.comVel;
    m_world = AcroWorld();
    m_world.groundY = lowestAlong(s, m_dir);
    m_world.solid = s.world;
    poseFromSense(*m_rig, s, m_from);

    RollStart r;
    r.from = &m_from;
    r.comVel = s.comVel;
    r.yaw = s.yaw;
    r.heading = std::atan2(m_dir.x, m_dir.z);
    r.entry = std::fabs(wrapPi(r.yaw - r.heading)) > 2.0f ? RollEntry::Back : RollEntry::Feet;
    r.keep = 0.55f;
    r.low = true;
    r.vigour = lerpf(0.6f, 0.9f, ability(s));
    const bool back = r.entry == RollEntry::Back;

    // Once dry: when is it turned this far, and when is the trunk down?
    const float have = std::max(over(s, m_dir), 0.0f), step = 1.0f / 120.0f;
    const auto seek = [&](float until) {
        for (int i = 0; i < 120 && m_path.active() && m_path.time() < until; ++i) m_path.update(step, m_world, m_out);
    };
    if (!m_path.begin(r, m_world)) return false;
    const Vec3 com0 = m_path.com();
    float t0 = -1.0f, tRoll = -1.0f, turned = 0.0f, last = 0.0f, yRoll = 0.3f;
    Vec3 com1 = com0;
    for (int i = 0; i < 120 && m_path.active() && tRoll < 0.0f; ++i) {
        m_path.update(step, m_world, m_out);
        const float a = overOf(m_out);
        turned += wrapPi(a - last);
        last = a;
        // The start still has this body's own pose in it, so not before that is gone.
        if (t0 < 0.0f && m_path.time() > 0.10f && turned >= have) { t0 = m_path.time(); com1 = m_path.com(); }
        if (m_path.phase() == RollPhase::Roll) { tRoll = m_path.time(); yRoll = m_path.com().y; }
    }
    if (tRoll < 0.0f) { m_path.reset(); return false; }
    if (t0 < 0.0f || t0 > tRoll - 0.02f) { t0 = tRoll - 0.02f; com1 = m_path.com(); }

    // It comes down no faster than it falls.
    const float drop = std::max(s.com.y - yRoll, 0.02f), v = -s.comVel.y;
    m_land = clampf((-v + std::sqrt(std::max(v * v + 2.0f * kGravity * drop, 0.0f))) / kGravity, 0.05f, 0.6f);
    m_rate = clampf((tRoll - t0) / m_land, 0.15f, 1.3f);

    // Again, from as far back as it will have come by then: so that the two
    // are at the same place as the shoulder lands, though the path is slower.
    const Vec3 lead = com1 - com0 - m_dir * (speed * (1.0f - m_rate) * m_land);
    acro::shift(m_from, *m_rig, Vec3(-lead.x, 0, -lead.z));
    if (!m_path.begin(r, m_world)) return false;
    seek(t0);
    if (!m_path.active()) { m_path.reset(); return false; }
    acro::shift(m_from, *m_rig, Vec3(lead.x, 0, lead.z));
    m_off = s.com - m_path.com();
    m_y0 = s.com.y;
    m_com = s.com;
    m_spin = clampf(overRate(s, m_dir), -2.0f, 10.0f);
    m_turned = m_last = overOf(m_out);
    if (m_turned < 0.0f) m_turned += TWO_PI;
    // Forward: flat on the back. Backward: all the way over the shoulder, on
    // the knees and hands; half way would be standing on the neck.
    m_letGo = up ? 99.0f : back ? 3.6f : 3.5f;
    m_t = 0.0f;
    m_state = State::On;
    return true;
}

FallRoll::State FallRoll::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (m_state != State::On) return m_state = State::Off;
    m_t += dt;
    m_world.groundY = lowestAlong(s, m_dir);
    const float down = smoothstep01((m_t - m_land) / 0.10f);
    m_path.update(dt * lerpf(m_rate, 1.0f, down), m_world, m_out);
    const float a = overOf(m_out);
    m_turned += wrapPi(a - m_last);
    m_last = a;

    // Until it lands the body keeps the speed it had and falls as anything does.
    withinReason(*m_rig, s, m_out);
    const float left = 1.0f - saturate(m_t / m_land);
    const float y = m_y0 + m_vel.y * m_t - 0.5f * kGravity * m_t * m_t;
    const Vec3 lift(m_off.x * left, std::max(y - m_path.com().y, 0.0f), m_off.z * left);
    Vec3 wrist[2];
    Quat palm[2];
    for (int i = 0; i < 2; ++i) {
        wrist[i] = m_out.worldPos[(size_t)m_rig->hand[i]] + Vec3(lift.x, 0, lift.z);
        palm[i] = m_out.worldRot[(size_t)m_rig->hand[i]];
    }
    acro::shift(m_out, *m_rig, lift);
    // The body is still higher than the path has it, but a hand the path has on
    // the ground goes for the ground all the same: it is the first to arrive.
    if (lift.y > 0.002f)
        for (int i = 0; i < 2; ++i) {
            const float w = 1.0f - smoothstep01((wrist[i].y - s.groundY - 0.12f) / 0.30f);
            if (w <= 0.0f) continue;
            const Vec3 sh = m_out.worldPos[(size_t)m_rig->upperarm[i]], el = m_out.worldPos[(size_t)m_rig->lowerarm[i]];
            const Vec3 to = lerp(m_out.worldPos[(size_t)m_rig->hand[i]], wrist[i], w);
            acro::arm(*m_rig, m_out, i, to, normalizeSafe(el - lerp(sh, to, 0.5f), Vec3(0, 1, 0)));
            m_out.localRot[(size_t)m_rig->hand[i]] = conjugate(m_out.worldRot[(size_t)m_rig->lowerarm[i]]) * palm[i];
            m_out.computeWorld(m_rig->skel);
        }
    const float own = 1.0f - smoothstep01(m_t / 0.14f);
    if (own > 0.0f) {
        // ... and goes on turning as it was, about its own middle.
        Pose from = m_from;
        const Quat on = Quat::axisAngle(cross(Vec3(0, 1, 0), m_dir), m_spin * m_t);
        const size_t root = (size_t)m_rig->root;
        from.localPos[root] = m_com + rotate(on, from.localPos[root] - m_com) + m_vel * m_t - Vec3(0, 0.5f * kGravity * m_t * m_t, 0);
        from.localRot[root] = on * from.localRot[root];
        from.computeWorld(m_rig->skel);
        acro::blend(*m_rig, m_out, from, own, m_mix);
        goal.pose = m_mix;
    } else {
        goal.pose = m_out;
    }
    goal.path = m_path.pathWeight() * smoothstep01(m_t / 0.10f);
    goal.setStrength(1.0f);

    if (!m_path.active()) {
        const RollEnd e = m_path.end();
        m_state = e == RollEnd::Running || e == RollEnd::Crouched ? State::Up : State::Lost;
    } else if (m_turned > m_letGo) {
        m_state = State::LetGo;
        m_path.reset();
    }
    return m_state;
}

} // namespace pm
