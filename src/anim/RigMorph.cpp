#include "RigMorph.h"
#include "Retarget.h"
#include <cstring>
#include <type_traits>

namespace pm {

// A plan is nothing but floats, on purpose (BodyPlan.h), so what is done to
// one of its numbers is done to all, also to a field added tomorrow.
static_assert(std::is_standard_layout<BodyPlan>::value && sizeof(BodyPlan) % sizeof(float) == 0,
              "BodyPlan must stay a plain row of floats");
constexpr int kPlanFloats = (int)(sizeof(BodyPlan) / sizeof(float));
struct Row { float v[kPlanFloats]; };
static_assert(sizeof(Row) == sizeof(BodyPlan), "BodyPlan must stay a plain row of floats");

static Row rowOf(const BodyPlan& p) {
    Row r;
    std::memcpy(static_cast<void*>(&r), static_cast<const void*>(&p), sizeof(r));
    return r;
}
static BodyPlan planOf(const Row& r) {
    BodyPlan p;
    std::memcpy(static_cast<void*>(&p), static_cast<const void*>(&r), sizeof(r));
    return p;
}

BodyPlan blendPlans(const BodyPlan& a, const BodyPlan& b, float t) {
    const Row x = rowOf(a), y = rowOf(b);
    Row r;
    for (int i = 0; i < kPlanFloats; ++i) r.v[i] = lerpf(x.v[i], y.v[i], t);
    return planOf(r);
}

// ---------------------------------------------------------------------------
//  Each number goes along a cubic that starts where it is, at the speed it has,
//  and arrives at rest. From rest that is an ease in and out; asked again every
//  frame it is a well damped spring. At any moment all numbers are the same
//  share of the way, so what is in between is a person as well.
// ---------------------------------------------------------------------------
void RigMorph::to(const HumanRig& rig, const BodyPlan& plan, float seconds) {
    Row speed{};
    // Going somewhere already, and nobody rebuilt the rig behind our back.
    if (m_active && rig.version == m_made && m_t > 0.0f) {
        const Row a = rowOf(m_from), b = rowOf(m_to), v = rowOf(m_speed);
        const float t = m_t / m_time;
        for (int i = 0; i < kPlanFloats; ++i)
            speed.v[i] = 6.0f * t * (1.0f - t) * (b.v[i] - a.v[i]) / m_time +
                         (1.0f - t) * (1.0f - 3.0f * t) * v.v[i];
    } else if (m_active && rig.version == m_made) {
        speed = rowOf(m_speed);
    }
    m_speed = planOf(speed);
    m_from = rig.plan;
    m_to = plan;
    m_time = std::max(seconds, 1.0e-3f);
    m_t = 0.0f;
    m_made = rig.version;
    m_was = rig;                   // makes room once; steps only move numbers
    m_active = true;
}

bool RigMorph::advance(float dt, BodyPlan& now) {
    m_t = std::min(m_t + std::max(dt, 0.0f), m_time);
    if (m_t >= m_time) { now = m_to; m_active = false; return false; }
    const Row a = rowOf(m_from), b = rowOf(m_to), v = rowOf(m_speed);
    const float t = m_t / m_time, ease = t * t * (3.0f - 2.0f * t);
    const float carry = t * (1.0f - t) * (1.0f - t) * m_time;
    Row r;
    for (int i = 0; i < kPlanFloats; ++i) r.v[i] = a.v[i] + (b.v[i] - a.v[i]) * ease + v.v[i] * carry;
    now = planOf(r);
    return true;
}

bool RigMorph::step(float dt, HumanRig& rig) {
    if (!m_active) return false;
    BodyPlan now;
    advance(dt, now);
    rig.build(now);
    m_made = rig.version;
    return m_active;
}

bool RigMorph::step(float dt, HumanRig& rig, Pose& pose, float groundY, bool seated) {
    if (!m_active) return false;
    if (m_was.version != rig.version) m_was = rig;
    BodyPlan now;
    advance(dt, now);
    rig.build(now);
    m_made = rig.version;
    PoseTransfer how;
    how.groundY = groundY;
    how.holdFeet = true;
    how.hands = false;
    how.seated = seated;
    transferPose(m_was, pose, rig, pose, how);
    m_was.build(now);
    return m_active;
}

} // namespace pm
