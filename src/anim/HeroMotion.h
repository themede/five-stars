// =============================================================================
//  HeroMotion.h - the seams between the gait, the air and a climb.
//
//  Locomotion, JumpPose and Vault each write a whole pose, and each of them is
//  right on its own. What was wrong was the frame between two of them: the gait
//  was reset to a standing man on every frame of a jump, so a sprinter left the
//  ground in one pose, hung in another and landed at 6 m/s with his feet
//  together. Three things here put that right:
//
//    * The stride goes on in the air. A copy of the gait keeps running, only
//      slower, so that the foot which was next on the ground is next on the
//      ground: a jump off a run is a long step, not a hop.
//    * The gait is handed back in stride. It is run up out of sight at the speed
//      of the body and stopped on the frame that foot lands.
//    * What is left between two poses is carried over with its speed and dies
//      out in a few tenths of a second. The hips that came down at 4 m/s go on
//      down for a moment: that IS the landing, nobody has to author a crouch.
//      The feet are not blended through the ground, the legs are solved again.
//
//  And two about steps. The controller stands on the tread under it, so a stair
//  lifts it 17 cm in a frame: floorUnder() is the slope the hips feel. And the
//  gait asks for heights along the way of a foot, where a riser is a jump: it is
//  shown a riser a foot long, and the foot that stands is then put on its tread.
//
//  Order in a frame:
//      loco.setGroundY(motion.floorUnder(...));
//      in the air:     motion.air(...);
//      first on foot:  motion.land(...);  then loco.update(...)
//      always last:    motion.finish(mode, ...);
//      anybody else owns the body:  motion.forget();
// =============================================================================
#pragma once
#include <vector>
#include "Jump.h"
#include "Locomotion.h"

namespace pm {

enum class MoveMode : uint8_t { None = 0, Gait, Air, Vault };

class HeroMotion {
public:
    void init(HumanRig* rig, Locomotion* loco);
    void reset();
    // Something else has the body (a fall, the water, a car). The next pose
    // starts from nothing instead of from where this one left off.
    void forget() { m_mode = MoveMode::None; m_seen = 0; m_on = false; m_dip.reset(0.0f); m_flying = false;
                    m_lift[0] = m_lift[1] = m_sink[0] = m_sink[1] = 0.0f; }

    // The ground the legs reach for. Also given to the gait.
    void setHeightQuery(Locomotion::HeightFn fn, void* user);

    // The gait forgets these on a reset; they are remembered here and handed on.
    void setAim(bool on, const Vec3& dir);
    void setLook(const Vec3& dir);
    void setBurden(float rain, float comfort, float spent, float armed);

    // Height of the ground as the hips should feel it: stairs are a slope, an edge
    // is not. `groundY` is what the controller stands on.
    float floorUnder(const CharacterState& cs, float groundY, bool grounded, float dt);

    void air(const JumpState& hop, const CharacterState& cs, float dt, Pose& pose);

    // Hands the gait back, in stride. `lead` is the foot that lands now, -1 when
    // it does not matter. Call before the first loco.update() on the ground.
    void land(const CharacterState& cs, int lead, float dt);
    int  lead() const { return m_lead; }

    // `windup` is JumpState::windup: the knees going down before a standing jump.
    void finish(MoveMode mode, const CharacterState& cs, float windup, float dt, Pose& pose);

    bool blending() const { return m_on; }
    const JumpPose& hop() const { return m_hop; }

private:
    void launch(const JumpState& hop, const CharacterState& cs);
    void feed(Locomotion& loco) const;
    void begin(const Pose& pose, float dt);
    void placeFeet(bool walking, const CharacterState& cs, float dt, const Pose& pose);
    float under(const Vec3& ankle, const Quat& sole, float heave) const;   // m the sole is in the ground
    float reachable(float x, float z) const;       // the ground, but not past an edge
    static float softCb(void* self, float x, float z);
    void apply(const CharacterState& cs, float dt, Pose& pose);

    HumanRig*   m_rig = nullptr;
    Locomotion* m_loco = nullptr;
    JumpPose    m_hop;
    Locomotion::HeightFn m_fn = nullptr;
    void*       m_user = nullptr;

    bool  m_aim = false;
    Vec3  m_aimDir = Vec3(0, 0, 1), m_look = Vec3(0, 0, 1);
    float m_burden[4] = {};
    Spring1 m_floor;
    bool  m_level = true;            // nothing but flat ground about
    float m_standY = 0.0f, m_walkY = 0.0f;
    Vec3  m_standAt, m_way = Vec3(0, 0, 1);
    float   m_lift[2] = {}, m_sink[2] = {}; // held up out of the ground, and how fast it is let down
    Spring3 m_tread[2];              // from where the gait has the foot to its tread
    Vec3  m_foot[2], m_footWas[2];   // where the gait had it one and two frames ago

    // the stride that goes on in the air
    Locomotion m_ride;
    Pose  m_ridePose;
    bool  m_flying = false, m_kick = false;
    int   m_lead = -1;
    float m_rideW = 0.0f, m_rideYaw = 0.0f, m_ridePhase = 0.0f, m_rideStep = 0.0f;
    float m_flat = 0.0f;
    Vec3  m_ridePos;

    // what is left of the last pose
    struct Turn { Spring3 off; Vec3 vel; Quat was; };       // rotation vectors
    struct Place { Spring3 off; Vec3 vel; Vec3 was; };
    MoveMode m_mode = MoveMode::None;
    int   m_seen = 0;
    bool  m_on = false, m_fresh = false;
    float m_age = 0.0f, m_lastDt = 1.0f / 60.0f;
    Pose  m_last, m_before;                                 // drawn one and two frames ago
    std::vector<Turn> m_turn;                               // per bone; the pelvis in world space
    Turn  m_sole[2];
    Place m_hips, m_ankle[2], m_knee[2];
    Spring1 m_dip;
};

} // namespace pm
