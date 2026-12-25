// =============================================================================
//  GetUp.h - lying there for a moment, and getting up.
//
//  Two modes, one object: Lie and Rise. mode() says which it is in now, and
//  update() goes from one to the other by itself, so whoever runs behaviours
//  must not call begin() again for that.
//
//  Lie   slack, in the pose the fall left. How long is what the fall was like
//        and who it was: a third of a second after a stumble, three seconds for
//        someone half dead. setHold() keeps it down for as long as it is told.
//
//  Rise  starts in exactly the pose the physics left and is a list of what the
//        body stands on, in order; the trunk travels over it (BodyPoser):
//
//          face down   palms by the shoulders, push, a knee, the other knee
//          on a side   the forearm under the shoulder, then as above
//          on its back knees up, sit, a hand behind, one leg tucked under
//          sitting or kneeling already: from there
//                        then for everybody
//          one knee down and one foot forward -> a hand on that knee (or on a
//          wall) -> up over the front foot -> the back foot comes to its place
//          -> the gait's own standing pose
//
//        A foot, a knee, a hand that is put down stays where it is until it is
//        lifted. A hurt leg is the back one and carries nothing; a hurt arm is
//        held to the belly. A weak body takes longer, rests half way, and may
//        sink back once before it manages.
//
//  Knocked while it is at it, it is falling again: BodyMode::Fall.
// =============================================================================
#pragma once
#include "BalancePose.h"

namespace pm {

class GetUp final : public BodyBehaviour {
public:
    enum class Lying : uint8_t { Front, Back, Side, Sitting, Kneeling, Standing };

    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);
    BodyMode mode() const override { return m_mode; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    // Up now, from exactly this pose, with no physics behind it: the pose the plan
    // gives is the body. The sense has to be made of that pose every step.
    void riseFrom(const BodySense& s, const Pose& lying);

    // Something hit it (N s). While it is getting up a push of more than
    // 0.7 m/s for its weight knocks it down again; on the ground it is nothing.
    // begin() with an impulse in the event does the same during a rise. Tell it
    // before the impulse goes to the body or in the same frame.
    void hit(const BodySense& s, const Vec3& impulse);

    // Before begin(): how hard it landed, m/s into the ground.
    void setLanding(float speed) { m_land = speed; }
    // Stay down until told otherwise: shock, blood, a gun pointed at it.
    void setHold(bool on) { m_hold = on; }
    void setHurry(bool on) { m_hurry = on; }        // up as soon as it is still
    // 0 sound .. 1 no good for leaning on.
    void setWeakArm(float left, float right) { m_weakArm[0] = left; m_weakArm[1] = right; }

    Lying lying() const { return m_lying; }
    int   lead() const { return m_lead; }                // the foot it goes up on
    float pause() const { return m_pause; }              // s it means to lie there
    float riseTime() const { return m_t; }               // s of the rise so far, unstretched
    float slow() const { return m_slow; }
    float wholeTime() const { return m_end + 0.34f; }       // s of the whole of it, unstretched
    float yaw() const { return m_yaw; }
    const Vec3& standAt() const { return m_body; }       // where the body will stand
    int   failures() const { return m_failed; }
    bool  onWall() const { return m_wall; }
    const StandPose&  stand() const { return m_stand; }
    const BodyPoser&  poser() const { return m_poser; }
    Vec3  footGround() const { return m_L; }             // the front foot, under the ankle

private:
    struct Key { float t, fwd, up, pitch, bend, head; };     // s, k metres, k metres, degrees, rad, rad

    float rnd();
    void  lie(const BodySense& s, float again);
    void  rise(const BodySense& s, const Pose& from);
    void  plan(const BodySense& s);
    bool  now(float t) const { return m_t0 < t && m_t >= t; }
    void  hands(const BodySense& s);
    void  legs(const BodySense& s);
    void  trunk(float dt);
    void  fill(const BodySense& s, BodyGoal& goal, float dt);
    Vec3  at(float fwd, float side) const;                   // k metres from the origin, on the plan's floor
    Vec3  onFloor(const BodySense& s, const Vec3& p) const;
    void  findWall(const BodySense& s);

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    BodyPoser m_poser;
    StandPose m_stand;
    uint32_t  m_rng = 1;
    float     m_k = 1.0f;

    BodyMode m_mode = BodyMode::Lie;
    Lying    m_lying = Lying::Front;
    float    m_land = 0.0f, m_weakArm[2] = { 0, 0 };
    bool     m_hold = false;
    bool     m_hurry = false;
    bool     m_drawn = false;            // riseFrom(): there is no body to fall behind the plan
    // Muscles that have to carry it need longer than a body that is only drawn.
    float    tempo(float drawn, float carried) const { return m_drawn ? drawn : carried; }

    // lying
    Pose  m_still;                       // the pose it lies in
    float m_lieT = 0, m_pause = 0.5f, m_quiet = 0;
    float m_stir = 0;

    // rising
    float m_t0 = 0, m_t = 0, m_slow = 1.0f;
    float m_rest = 0, m_restAt = 0;      // s to sit there, and when in the rise
    float m_path = 0;
    int   m_lead = 0, m_failed = 0;
    float m_failAt = -1.0f, m_fail = 0;
    float m_yaw = 0;
    float m_aft = 0;                     // k metres the hands and knees are behind where it lay
    float m_roll = 0.0f;                     // +-PI: turns over from its back first, that way
    float m_front = 1.0f;                    // which way it rolls on to its front, along m_R
    float m_side0 = 0.0f;                    // m to the side of the plan it lay
    Vec3  m_O, m_F, m_R;                 // under the pelvis when it began; ahead; right
    Quat  m_q0;                          // the pelvis then
    Key   m_start;
    Key   m_key[12];
    int   m_keyN = 0;
    float m_kneel = 0, m_up = 0, m_step = 0, m_end = 0;      // when: on one knee, driving up, the back foot leaves, blend
    Vec3  m_K, m_L, m_body;              // back knee, front foot, where it will stand
    int   m_down = 0;                    // the side it lies on
    bool  m_wall = false, m_wallHand = false;
    int   m_wallSide = 0;
    Vec3  m_wallAt, m_wallN;
    float m_settle = 0, m_off = 0, m_hitch = 0, m_knock = 0;
    Vec3  m_com;                         // its speed a frame ago
    bool  m_standing = false;
    Pose  m_out;
};

} // namespace pm
