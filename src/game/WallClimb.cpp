#include "WallClimb.h"
#include <algorithm>
#include <cmath>

namespace pm {

void WallClimb::init(const HumanRig* rig, const Physique& phys) {
    m_rig = rig;
    m_phys = phys;
    m_climb.init(rig, phys);
    reset();
}

void WallClimb::reset() {
    m_climb.reset();
    m_box = -1;
    m_end = ClimbEnd::None;
    m_done = m_slipped = m_wasDown = false;
    m_back = 0.0f;
}

void WallClimb::setShape(float tired, float arms, float legs) {
    m_fit.strain = saturate(tired);
    for (int i = 0; i < 2; ++i) { m_fit.arm[i] = saturate(arms); m_fit.leg[i] = saturate(legs); }
}

void WallClimb::gather() {
    m_near.clear();
    if (!m_boxes) return;
    for (const Obstacle& o : *m_boxes) m_near.push_back(VaultBox{ o.center, o.half });
}

LedgeOffer WallClimb::look(const Character& me) {
    if (!m_rig) return LedgeOffer();
    gather();
    AcroWorld w;
    w.boxes = m_near.data();
    w.count = (int)m_near.size();
    w.groundY = me.groundHeight();
    const Vec3 v = me.state().velocity;
    const float yaw = me.state().yaw;
    const float in = std::max(v.x * std::sin(yaw) + v.z * std::cos(yaw), 0.0f);
    return findLedge(me.state().pos, yaw, me.groundHeight(), in, *m_rig, m_phys, w, m_fit);
}

LedgeOffer WallClimb::lookDown(const Character& me) {
    if (!m_rig) return LedgeOffer();
    gather();
    AcroWorld w;
    w.boxes = m_near.data();
    w.count = (int)m_near.size();
    return findLowering(me.state().pos, me.state().yaw, me.groundHeight(), *m_rig, w);
}

bool WallClimb::begin(const LedgeOffer& o, const Character& me, const Pose& pose) {
    if (!o.ok || active()) return false;
    m_climb.setFitness(m_fit);
    if (!m_climb.begin(o, pose, me.state().velocity)) return false;
    m_box = o.box;
    m_boxAt = m_boxes && o.box >= 0 && o.box < (int)m_boxes->size() ? (*m_boxes)[(size_t)o.box].center : Vec3();
    m_done = m_slipped = false;
    m_fresh = true;                  // and the tap that began it is not a second one
    m_wasDown = true;                // the key that brought him here is still held
    m_back = 0.0f;
    return true;
}

void WallClimb::update(float dt, const Vec3& way, bool space, bool letGo, Character& me, Pose& pose) {
    if (!active()) return;
    // The wall may be on the move, or be shot away from under his hands.
    bool gone = false;
    if (m_boxes && m_box >= 0 && m_box < (int)m_boxes->size()) {
        const Vec3 d = (*m_boxes)[(size_t)m_box].center - m_boxAt;
        if (length(d) > 0.5f) gone = true;
        else if (lengthSq(d) > 0.0f) { m_climb.carry(d); m_boxAt += d; }
    }
    const Vec3 n = m_climb.offer().normal, right = cross(Vec3(0, 1, 0), -n);
    ClimbInput in;
    const float along = dot(way, right), into = -dot(way, n);
    in.along = std::fabs(along) > 0.5f ? along : 0.0f;
    in.up = (space && !m_fresh) || into > 0.7f;
    m_fresh = false;
    m_back = into < -0.7f ? m_back + dt : 0.0f;
    in.drop = gone || (letGo && !m_wasDown) || m_back > 0.25f;
    m_wasDown = letGo;
    m_climb.update(dt, in, pose);

    const Vec3 feet = m_climb.feet();
    me.setGroundHeight(feet.y);
    me.teleport(feet);
    me.setYaw(m_climb.yaw());
    me.setVelocity(Vec3());
    if (m_climb.consumeFinished()) {
        m_end = m_climb.end();
        m_done = true;
        m_slipped = m_end == ClimbEnd::Slipped;      // a wall that is gone: down on his feet
        const Vec3 v = m_climb.velocity();
        if (m_end == ClimbEnd::Top) {
            me.setGroundHeight(m_climb.offer().lip.y);
            me.teleport(feet);
        }
        me.setVelocity(Vec3(v.x, 0.0f, v.z));
    }
}

void WallClimb::fingers(HandGoal goal[2]) const {
    if (!active()) return;
    // The palm is against the wall and the knuckles are at its edge: all the way
    // from there to the top is a bend of the fingers.
    static const HandPose hook = [] {
        const float d = PI / 180.0f;
        HandPose p = handPose(HandShape::Flat);
        const float bend[3] = { 80.0f, 16.0f, 12.0f };
        for (int f = kIndex; f < kFingers; ++f) for (int j = 0; j < 3; ++j) p.flex[f][j] = bend[j] * d;
        return p;
    }();
    const bool air = m_climb.stage() == ClimbStage::Leap;
    for (int i = 0; i < 2; ++i) {
        const float h = m_climb.hooked(i) * (air ? 0.25f : m_climb.gripping(i) ? 1.0f : 0.6f);
        goal[i].pose = lerp(handPose(HandShape::Flat), hook, h);
        goal[i].rate = 24.0f;
        goal[i].holds = !air;
    }
}

} // namespace pm
