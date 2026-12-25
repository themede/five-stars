// =============================================================================
//  Rise.cpp - see Rise.h.
// =============================================================================
#include "Rise.h"

namespace pm {

// s here for one of KnockdownConfig::riseTime, which was set for a body that came
// up like a plank: hands, knees and feet one after the other take longer.
static constexpr float kPace = 1.60f;

void Rise::init(const HumanRig& rig, const Physique& phys, uint32_t seed, const RiseWorld* world) {
    m_rig = &rig;
    m_phys = phys;
    m_world = world;
    m_up.init(rig, phys, seed);
    m_on = false;
}

// The ground, or the lid of a box he already lies on.
float RiseGround::floorCb(void* user, float x, float z) {
    const RiseGround& r = *static_cast<const RiseGround*>(user);
    if (!r.m_world || !r.m_world->height) return r.m_floor;
    const float g = r.m_world->height(r.m_world->heightUser, x, z);
    const float l = r.m_world->lid ? r.m_world->lid(r.m_world->lidUser, x, z) : -1.0e9f;
    return l > g && l < r.m_floor + 0.30f ? l : g;
}

void RiseGround::take(const RiseWorld* w, const Vec3& at, float r, float floor) {
    m_world = w;
    m_floor = floor;
    m_solid.clear();
    m_solid.setGroundFn(&RiseGround::floorCb, this);
    if (w && w->solids) w->solids(w->solidsUser, at, r, m_solid);
    m_solid.build();
}

void Rise::sense(const Character& body, const Pose& now, const Pose& before, float dt) {
    const Vec3& hips = now.worldPos[(size_t)m_rig->pelvis];
    m_sense = senseFromPose(*m_rig, m_phys, now, before, dt, m_ground.at(hips));
    m_sense.world = &m_ground.world();
    m_sense.supported = true;
    m_sense.health = 100.0f * saturate(body.hurtScale());
    m_sense.strain = body.strain();
    m_sense.limp[0] = m_limp[0];
    m_sense.limp[1] = m_limp[1];
}

bool Rise::begin(const Character& body, const Pose& lying, float landing) {
    if (!m_rig || lying.worldPos.size() != m_rig->skel.bones.size()) return false;
    const Vec3 hips = lying.worldPos[(size_t)m_rig->pelvis];
    if (lengthXZ(hips - body.state().pos) > 3.0f) return false;      // a pose nobody has drawn yet
    m_ground.take(m_world, hips, 2.5f, body.groundHeight());
    sense(body, lying, lying, 1.0f / 60.0f);
    m_up.setLanding(landing);
    m_up.riseFrom(m_sense, lying);
    // A hard landing knocks the breath out, wounds and tiredness slow everything,
    // and past middle age it is hands and knees with a rest in every step.
    m_pace = 1.0f + 0.35f * smoothstep01((landing - 2.5f) / 5.0f)
           + 0.45f * smoothstep01((90.0f - m_sense.health) / 80.0f)
           + 0.25f * saturate(m_sense.strain)
           + 0.70f * smoothstep01((m_phys.age - 40.0f) / 45.0f);
    m_prev = lying;
    m_at = body.state().pos;
    m_on = true;
    return true;
}

bool Rise::update(float dt, float seconds, Character& body, Pose& pose) {
    if (!m_on) return false;
    // `seconds` is what the game asks of an ordinary rise; the plan is written
    // for a sound person in no hurry. All of it runs faster or slower together,
    // springs too, in steps the plan is the same for at any frame rate.
    const float whole = dt * m_up.wholeTime() / std::max(m_quick ? kQuick * (1.0f + 0.12f * (m_pace - 1.0f)) : seconds * kPace * m_pace, 0.6f);
    const int   n = std::max(1, (int)std::ceil(whole * 90.0f));
    const float h = whole / (float)n;
    BodyMode m = BodyMode::Rise;
    for (int i = 0; i < n && m == BodyMode::Rise; ++i) {
        m_goal.reset(m_rig->skel);
        m = m_up.update(m_sense, h, m_goal);
        sense(body, m_goal.pose, m_prev, h);
        m_prev = m_goal.pose;
    }
    pose = m_goal.pose;
    m_on = m == BodyMode::Rise;

    const CharacterState& stand = m_up.stand().state();
    Vec3 at = pose.worldPos[(size_t)m_rig->pelvis];
    at = lerp(at, m_up.standAt(), smoothstep01((frac() - 0.55f) / 0.45f));
    if (!m_on) at = stand.pos;
    // The camera is on this point: from where the fall had it, over the first half.
    m_at = m_on ? lerp(m_at, at, 1.0f - std::exp(-7.0f * dt)) : at;
    const Vec3 was = body.state().pos;
    body.setGroundHeight(m_ground.at(m_at));
    body.teleport(m_at);
    body.setYaw(m_up.yaw());
    body.setVelocity(m_on && dt > 0.0f ? clampLength((m_at - was) * (1.0f / dt), 1.5f) : Vec3());
    return m_on;
}

float Rise::frac() const { return saturate(m_up.riseTime() / std::max(m_up.wholeTime(), 0.1f)); }

} // namespace pm
