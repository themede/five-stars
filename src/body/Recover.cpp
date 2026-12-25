// =============================================================================
//  Recover.cpp - see Recover.h.
// =============================================================================
#include "Recover.h"
#include "Probe.h"

namespace pm {

void Recover::init(const HumanRig& rig, const Physique& phys, uint32_t seed, const RiseWorld* world) {
    m_rig = &rig;
    m_phys = phys;
    m_world = world;
    m_step.init(rig, phys, seed);
    m_step.core().setDrawn(true);
    m_on = false;
}

void Recover::sense(const Character& body, const Pose& now, const Pose& before, float dt) {
    const Vec3& hips = now.worldPos[(size_t)m_rig->pelvis];
    m_sense = senseFromPose(*m_rig, m_phys, now, before, dt, m_ground.at(hips));
    m_sense.world = &m_ground.world();
    m_sense.supported = true;
    m_sense.health = 100.0f * saturate(body.hurtScale());
    m_sense.strain = body.strain();
    m_sense.limp[0] = m_limp[0];
    m_sense.limp[1] = m_limp[1];
    // Up against something: nobody pushes a drawn body back, so it is looked for.
    const float v = lengthXZ(m_sense.comVel);
    if (v < 0.05f) return;
    const Vec3 d(m_sense.comVel.x / v, 0.0f, m_sense.comVel.z / v);
    PartSense& belly = m_sense.part[(int)Part::Belly];
    SurfaceHit h;
    if (!probeWorld(*m_sense.world, belly.pos, belly.pos + d * (m_phys.radius() + 0.06f), h) || std::fabs(h.normal.y) > 0.5f) return;
    const float into = -dot(m_sense.comVel, h.normal);
    if (into <= 0.0f) return;
    belly.touching = true;
    belly.touchNormal = h.normal;
    belly.touchPoint = h.point;
    belly.hitSpeed = into;
    m_sense.comVel += h.normal * into;
}

// At a walk everybody catches himself, at a run hardly anybody. What no steps can
// win is the fall it was, at once: Stumble's own measure, a little past even.
bool Recover::wants(const Character& body, float strength, float way) {
    if (m_steady) return true;
    const float k = m_phys.height / kRefHeight, speed = lengthXZ(body.state().velocity);
    const float weak = 1.0f - 0.45f * saturate((0.8f - body.hurtScale()) / 0.6f) - 0.20f * std::max(m_limp[0], m_limp[1]);
    const float share = way < 0.0f ? speed / (m_step.cfg.loseSpeed * std::sqrt(k)) * (0.62f + 0.38f * strength)
                                   : 0.34f + 0.34f * strength + 0.11f * speed / std::sqrt(k);
    return share < 1.08f * weak;
}

bool Recover::shrugs(const Character& body, float way) {
    if (!m_steady) return false;
    const float v = lengthXZ(body.state().velocity) / std::sqrt(m_phys.height / kRefHeight);
    return v > (way > 0.0f && lengthXZ(m_hurry) < 0.1f ? 2.4f : 4.4f);
}

bool Recover::begin(const Character& body, const Pose& pose, const Vec3& vel, float strength, float way) {
    if (!m_rig || pose.worldPos.size() != m_rig->skel.bones.size()) return false;
    const Vec3 hips = pose.worldPos[(size_t)m_rig->pelvis];
    if (lengthXZ(hips - body.state().pos) > 1.0f) return false;      // a pose nobody has drawn yet
    m_ground.take(m_world, hips, 5.0f, body.groundHeight());
    sense(body, pose, pose, 1.0f / 60.0f);
    for (PartSense& p : m_sense.part) p.vel = vel;
    m_sense.comVel = vel;

    BodyEvent why;
    why.kind = way < 0.0f ? BodyEventKind::Trip : BodyEventKind::Slip;
    why.strength = saturate(strength);
    // The foot that was on its way forward is the one that caught.
    const Vec3 l = pose.worldPos[(size_t)m_rig->foot[0]], r = pose.worldPos[(size_t)m_rig->foot[1]];
    const Vec3 dir = normalizeSafe(vel, yawForward(body.state().yaw));
    const int side = std::fabs(l.y - r.y) > 0.02f ? (l.y > r.y ? 0 : 1) : (dot(l - r, dir) > 0.0f ? 0 : 1);
    why.part = side == 0 ? Part::FootL : Part::FootR;
    why.point = pose.worldPos[(size_t)m_rig->foot[side]] + dir * (0.18f * m_rig->scale);
    why.point.y = m_ground.at(why.point) + 0.03f;
    m_step.begin(m_sense, why);
    m_prev = m_first = pose;
    m_offRot.clear();
    m_offPos.clear();
    m_vel = vel;
    m_came = lengthXZ(vel);
    m_time = 0.0f;
    m_on = true;
    return true;
}

// The gait's own pose goes out of the joints, not out of the place: the feet are
// where the steps have them within a tenth of a second.
void Recover::ease(Pose& p) const {
    const float w = 1.0f - smoothstep01(m_time / 0.16f);
    if (w <= 0.0f || m_offRot.size() != p.localRot.size()) return;
    for (size_t i = 0; i < p.localRot.size(); ++i) {
        p.localRot[i] = slerp(p.localRot[i], p.localRot[i] * m_offRot[i], w);
        p.localPos[i] += m_offPos[i] * w;
    }
    p.computeWorld(m_rig->skel);
}

StepHook::End Recover::update(float dt, Character& body, Pose& pose) {
    const int   n = std::max(1, (int)std::ceil(dt * 90.0f - 0.01f));
    const float h = dt / (float)n;
    m_step.core().setGoing(m_steady && lengthXZ(m_hurry) > 0.1f);
    if (m_steady && lengthXZ(m_hurry) > 0.1f) {
        const float by = wrapPi(std::atan2(m_hurry.x, m_hurry.z) - m_step.core().yaw());
        m_step.core().steer(clampf(by, -2.4f * dt, 2.4f * dt));
    }
    BodyMode m = BodyMode::Balance;
    const Vec3 was = m_prev.worldPos[(size_t)m_rig->pelvis];
    for (int i = 0; i < n && m == BodyMode::Balance; ++i) {
        m_goal.reset(m_rig->skel);
        m = m_step.update(m_sense, h, m_goal);
        if (m != BodyMode::Balance && m != BodyMode::Animated) break;
        sense(body, m_goal.pose, m_prev, h);
        m_prev = m_goal.pose;
        if (!m_offRot.empty()) continue;
        const size_t root = (size_t)m_rig->root;
        for (size_t b = 0; b < m_prev.localRot.size(); ++b) {
            m_offRot.push_back(conjugate(m_prev.localRot[b]) * m_first.localRot[b]);
            m_offPos.push_back(m_first.localPos[b] - m_prev.localPos[b] + (b == root ? m_vel * h : Vec3()));
        }
    }
    m_time += dt;
    pose = m_prev;
    ease(pose);
    const Vec3 hips = pose.worldPos[(size_t)m_rig->pelvis];
    if (dt > 0.0f) m_vel = Vec3(hips.x - was.x, 0.0f, hips.z - was.z) * (1.0f / dt);
    const StepRace& c = m_step.core();
    // With the stick held he walks out of it as soon as the body is over a foot again.
    const bool hurry = lengthXZ(m_hurry) > 0.1f && m == BodyMode::Balance;
    const bool off = hurry && (m_steady ? m_time + 0.5f * dt >= kHeld
                                        : m_time > 0.35f && c.state() != StepRace::State::Racing && (c.footCarries(0) || c.footCarries(1)));
    const bool stands = m == BodyMode::Animated;
    const Vec3 at = stands ? c.stand().state().pos : hips;
    const float g = m_ground.at(at);
    body.setGroundHeight(g);
    body.teleport(Vec3(at.x, g, at.z));
    if (m_steady) body.setYaw(c.yaw());
    body.setVelocity(stands ? Vec3() : clampLength(m_vel, 6.0f));
    if (off && m_steady && !c.against()) {             // the plan's speed, not the last frame's of the hips
        const Vec3 v = c.going();
        const float has = lengthXZ(v);
        body.setVelocity(normalizeSafe(v, yawForward(c.yaw())) * clampf(has, 0.50f * m_came, m_came));
    }
    if (stands || off) { m_on = false; return End::Stands; }
    if (m != BodyMode::Balance) { m_on = false; return End::Lost; }
    return End::Running;
}

} // namespace pm
