// =============================================================================
//  AnimalGait.h - procedural locomotion for four legs and for wings.
//
//  There are no animation clips here either. What a dog does with its legs is
//  decided by three things and nothing else: how fast it is going, how long its
//  legs are, and where the ground is.
//
//  * WHICH GAIT comes out of the Froude number, v^2 / (g * hipHeight). Animals
//    of every size change gait at very nearly the same Froude number - walk to
//    trot around 0.4, trot to gallop around 2.5 - which is why a mouse and a
//    horse look like the same animal in slow motion. So the transition speeds
//    are not a table per species; they fall out of leg length.
//
//  * HOW LONG THE STRIDE IS comes from the same place: Alexander's relation
//    stride / hipHeight ~ 2.3 * Fr^0.3. Feed it the leg the rig actually has
//    and a rat takes rat steps without anyone typing a rat number.
//
//  * WHICH FOOT IS DOWN WHEN is a footfall table per gait - the walk is the
//    lateral sequence (hind, fore, hind, fore), the trot is diagonal pairs,
//    the gallop is a transverse pair-and-pair with a flight phase, and the
//    bound - which is what cats do instead of galloping - throws both hind
//    feet forward past the front ones at once.
//
//  The gait is driven by DISTANCE TRAVELLED, not by a timer, exactly as the
//  human locomotion is: the cycle advances by (distance / stride), a planted
//  foot is locked to the world while it is planted, and the body is derived
//  from the feet. That is what makes a foot stop sliding at every speed and on
//  every turn, and it is the property tests/animal_ai.cpp measures.
//
//  Wings are the same machine with a different cycle: a flap phase drives the
//  humerus and the hand through a figure of eight, the legs tuck, and the tail
//  fans out to steer. On the ground a bird either walks its two legs or hops
//  them together, which is a species fact (a crow walks, a sparrow hops).
// =============================================================================
#pragma once
#include <cstdint>
#include "AnimalRig.h"

namespace pm {

enum class Gait : int { Stand = 0, Walk, Trot, Canter, Gallop, Bound, Hop, Fly, Glide };

const char* gaitName(Gait g);

// What the body is doing this frame, as the animation needs to see it. The
// mood fields are written by the AI and read only here: an animal that is
// frightened does not just run, it drops its head, flattens its ears and tucks
// its tail, and that is most of how a player reads its state from across a
// street.
struct AnimalState {
    Vec3  pos;                  // between the feet, on the ground
    float yaw = 0.0f;           // facing
    Vec3  vel;                  // world; y is used by fliers
    float speed = 0.0f;         // XZ only
    float angVel = 0.0f;        // rad/s, + = turning right
    float groundY = 0.0f;
    float sink = 0.0f;          // metres the pads sit below the crust
    Vec3  groundN = Vec3(0, 1, 0); // the plane the feet are on, same field as people
    bool  airborne = false;     // flying - the legs stop looking for the ground
    // Where the pads actually rest. Sand is not a hard crust: the body and
    // the gait both read this, so a hoof does not hover while the trunk sinks.
    float standY() const { return groundY - sink; }
    float bank = 0.0f;          // roll in radians, set by the flier
    float climb = 0.0f;         // m/s, + = going up

    float alert = 0.0f;         // 0..1 ears up, head up, tail stiff
    float fear  = 0.0f;         // 0..1 crouched, tail tucked, ears back
    float happy = 0.0f;         // 0..1 tail wag
    float tired = 0.0f;         // 0..1 head low, slower tail
    float crouch = 0.0f;        // 0..1 stalking
    bool  lying = false;        // resting on the ground
    bool  feeding = false;      // head down at the ground

    bool  hasLook = false;      // head turns to a point in the world
    Vec3  lookAt;
};

// Per species knobs. Everything that is a fact about mechanics rather than
// about a particular animal is derived instead of stored.
struct AnimalGaitCfg {
    float strideFactor = 2.30f;   // stride / hipHeight at Fr = 1
    float strideExp    = 0.30f;   // ... and the Froude exponent
    float strideMinF   = 0.55f;   // clamp, in hip heights
    float strideMaxF   = 6.50f;   // a galloping dog really does cover six leg lengths
    float dutyWalk   = 0.66f;     // stance fraction
    float dutyTrot   = 0.46f;
    float dutyFast   = 0.32f;
    float walkFr     = 0.35f;     // Froude number for walk -> trot
    float trotFr     = 2.40f;     // ... trot -> gallop
    float stepHeightF = 0.18f;    // swing arc, fraction of shoulder height
    float standF      = 1.00f;    // stance height as a fraction of the bind pose
    bool  bounds      = false;    // gallops as a bound (cats, rabbits, rats)
    bool  hopsOnGround = false;   // both feet together (small birds)
    float hopLength   = 0.18f;    // metres per hop
    float flapHz      = 5.0f;     // wingbeats per second in level flight
    float glideSpeed  = 9.0f;     // above this it stops flapping and glides
    float tailFreq    = 4.0f;     // tail spring, Hz
    float tailWagHz   = 3.0f;
    float headBob     = 0.0f;     // 0..1 pigeon style head thrust while walking
    float bodyRollGain = 0.35f;   // how far it leans into a turn
    float spineFlex   = 0.20f;    // back arch through a gallop, radians
};

class AnimalGait {
public:
    void init(AnimalRig* rig, uint32_t seed = 1u);
    // Point the gait at a rig again without disturbing a step of what it is
    // doing. A body that has been COPIED - into a vector, say - carries a
    // gait that still points at the rig of the object it was copied from,
    // and that object is usually about to be destroyed.
    void setRig(AnimalRig* rig) { m_rig = rig; }
    void setConfig(const AnimalGaitCfg& c) { cfg = c; }
    void reset(const AnimalState& st);
    void update(const AnimalState& st, float dt, Pose& pose);

    AnimalGaitCfg cfg;

    Gait  gait() const { return m_gait; }
    float phase() const { return m_phase; }
    float stride() const { return m_stride; }
    float cadence() const { return m_cadence; }
    float froude() const { return m_froude; }
    float flapPhase() const { return m_flap; }
    bool  planted(int leg) const { return m_leg[leg].stance; }
    Vec3  footPos(int leg) const { return m_leg[leg].pos; }
    // The point a leg hangs from, on the ground, this frame. Debug readout.
    Vec3  anchor(int leg) const { return m_leg[leg].anchor; }
    int   legCount() const { return m_legCount; }

private:
    struct Leg {
        float offset = 0.0f;      // phase offset in the footfall table
        float side = -1.0f;       // -1 left, +1 right
        bool  front = false;
        bool  stance = true;
        float phase = 0.0f;
        Vec3  pos;                // where the foot IS, world
        Vec3  plant;              // where it is locked while planted
        // The swing, kept RELATIVE to the anchor. Interpolating a foot between
        // two world points instead makes it lag the body in the middle of the
        // swing - at a gallop by more than the leg is long.
        Vec3  fromRel, toRel;
        Vec3  anchor;             // the ground point under its own joint
        Vec3  idleFrom;           // where a standing foot is being picked up from
        Vec3  jointRef;           // where that joint would be on a rigid body
        Vec3  jointFix;           // ... and where it actually is: bob, pitch, spine
        float idleT = -1.0f;      // >= 0 while a standing foot is being replaced
    };

    void  chooseGait(const AnimalState& st, float dt);
    void  footfallTable(Gait g, float* offsets, float& duty) const;
    Vec3  bodyPoint(const AnimalState& st, float side, float z) const;
    Vec3  legAnchor(const AnimalState& st, int leg) const;
    void  stepLegs(const AnimalState& st, float dt);
    void  poseBody(const AnimalState& st, float dt, Pose& pose);
    void  poseLegs(const AnimalState& st, float dt, Pose& pose);
    void  poseWings(const AnimalState& st, float dt, Pose& pose);
    void  poseTail(const AnimalState& st, float dt, Pose& pose);
    void  poseHead(const AnimalState& st, float dt, Pose& pose);
    void  solveLeg(Pose& pose, int leg, const Vec3& foot, const Vec3& fwd);

    AnimalRig* m_rig = nullptr;
    int   m_legCount = 4;
    Leg   m_leg[LegCount];
    Gait  m_gait = Gait::Stand;
    float m_phase = 0.0f;
    float m_stride = 0.6f;
    float m_cadence = 0.0f;
    float m_froude = 0.0f;
    float m_duty = 0.65f;
    float m_flap = 0.0f;
    float m_gaitHold = 0.0f;      // hysteresis timer between gaits
    float m_time = 0.0f;
    float m_bodyY = 0.0f;
    float m_pitch = 0.0f, m_roll = 0.0f, m_yawLag = 0.0f;
    float m_headYaw = 0.0f, m_headPitch = 0.0f;
    float m_tailYaw[4] = { 0, 0, 0, 0 };
    float m_tailPitch[4] = { 0, 0, 0, 0 };
    float m_tailYawVel[4] = { 0, 0, 0, 0 };
    float m_tailPitchVel[4] = { 0, 0, 0, 0 };
    float m_earBack = 0.0f;
    float m_phaseRnd = 0.0f;
    Vec3  m_prevVel;
    Vec3  m_accel;
    uint32_t m_rng = 1u;
};

} // namespace pm
