// =============================================================================
//  Locomotion.h - fully procedural third-person locomotion.
//
//  There are no animation clips. The gait is driven by distance travelled, feet
//  are locked to the ground while planted (so there is no sliding at any speed),
//  and the rest of the body is derived FROM the feet: the pelvis follows the
//  support centre, the spine counter-rotates against the pelvis, the arms swing
//  opposite the legs, and everything passes through critically damped springs so
//  it carries inertia instead of snapping.
//
//  Layers, in evaluation order:
//    1. gait timing            (cadence / stride / duty factor from speed)
//    2. foot placement         (plant lock, predicted touchdown, swing arc)
//    3. turn laterality        (outer/inner plants, no crossing, bowed swing)
//    4. body derivation        (support centre, pelvic rotation, arm swing)
//    5. posture               (lean, spine chain, neck/head, arms)
//    6. leg IK                 (two-bone solve + heel/toe roll)
//
//  A run is not a fast walk. Above the speed where people break into one the hips
//  ride a spring instead of being hung from the feet: they fall into the stance
//  and are thrown out of it, both feet leave the ground, the leg in the air folds
//  and drives its knee, and the arms work bent. m_run says how much of that there
//  is; at a walk it is exactly 0 and none of it is computed.
// =============================================================================
#pragma once
#include <vector>
#include "Skeleton.h"
#include "../game/Character.h"
#include "../world/Ground.h"

namespace pm {

struct LocoConfig {
    // --- gait ---
    float strideBase    = 0.75f;   // cycle length at zero speed
    float stridePerSpeed= 0.44f;   // extra cycle length per m/s
    float strideMin     = 0.80f;   // shorter only for who takes a stair tread by tread
    float strideMax     = 4.20f;
    float dutyWalk      = 0.640f;  // stance fraction, slow
    float dutyRun       = 0.360f;  // stance fraction, fast

    // How far a planted foot is allowed to travel backwards relative to the
    // body before it must leave the ground. This is the constraint that keeps
    // the legs inside their reach: exceed it and the IK has to drag the pelvis
    // down into a crouch. Shorter contact at speed is also what creates the
    // flight phase of a run.
    float contactTravelSlow = 0.80f;
    float contactTravelFast = 0.66f;
    float footLeadFraction  = 0.42f;  // share of the contact travel spent ahead of the hip

    float stepHeightMin = 0.055f;
    float stepHeightMax = 0.320f;
    float stanceWidth   = 0.020f;  // extra width on top of the hip width
    float stanceNarrow  = 0.58f;   // feet converge toward the centre line when fast
    float stanceMinHalf = 0.058f;  // never plant closer to the midline than this
    float footSepMin    = 0.145f;  // minimum XZ gap between the two plants
    float legClear      = 0.145f;  // from ankle to ankle as one leg passes the other
    float walkHalf      = 0.070f;  // a walker's plant from the middle of the body: people walk narrow
    float runWidest     = 0.300f;  // a runner's plant from the middle of the body, at most
    float swingCircumduct = 0.060f;// outward bow of a swing, metres at mid-step
    float turnStrideCut = 0.30f;   // how much a sharp turn shortens the cycle
    float plantGuardFrac= 0.48f;   // keep laterality for this fraction of stance
    float twistLift     = 0.30f;   // planted yaw error (rad) that forces a step
    float snagRise      = 0.14f;   // a lip taller than this, at speed, is a catch
    float snagSpeed     = 2.80f;   // below a jog the foot just steps up
    float toeOutAngle   = 0.12f;   // rad

    // --- idle ---
    float idleStepDist  = 0.150f;  // re-plant threshold while standing
    float idleStepAngle = 0.320f;
    float idleStepTime  = 0.300f;

    // --- body ---
    float pelvisFollowSupport = 0.42f;
    float pelvisYawFromFeet   = 0.46f;
    float spineCounterYaw     = 0.72f;
    float armSwingGain        = 0.95f;
    float elbowMin            = 0.24f;
    float elbowMax            = 1.35f;
    float leanTurnScale       = 0.55f;
    float leanTurnMax         = 0.34f;
    float leanAccelScale      = 0.055f;
    float leanSpeedBase       = 0.15f;
    float impactDip           = 0.030f;
    float crouchAtSpeed       = 0.075f;
    float crouchDrop          = 0.352f;  // reference body, scaled to the rig

    // --- springs (frequency in Hz) ---
    float pelvisFreq   = 3.4f;
    float leanFreq     = 1.7f;
    float armFreq      = 3.0f;
    float headFreq     = 2.0f;
    float chestFreq    = 2.4f;
};

// How far this body is from the reference one times a number: exactly 0 for
// anything build(height) makes, 1 for a child and for anybody measured. Sitting
// and swimming weigh by it whatever they do for the sake of proportions; on its
// feet everybody moves the same way.
inline float bodyOwnShape(const HumanRig& r) {
    const float inv = std::max(r.scale, 0.01f);
    const float hips = r.plan.at(BodyZone::Pelvis).x / inv, across = r.shoulderScale / inv;
    const float arm = r.armScale / inv, leg = r.legScale / inv;
    const float odd = std::max(std::max(std::fabs(hips - 1.0f), std::fabs(across - 1.0f)),
                               std::max(std::fabs(arm - 1.0f), std::fabs(leg - 1.0f)));
    const float young = 1.0f - saturate((r.plan.age - 12.0f) / 8.0f);
    return std::max(young, saturate(odd / 0.02f));
}

// How fast this body goes at an easy walk, a jog and flat out, m/s. The leg gives
// the square root of its length; age gives the rest - measured, a child of two
// walks at 0.8 and not at the 0.95 its legs alone would say. For a rig made by
// build(height) these are Character's own numbers. The gait does not decide its
// speed, it only knows it: whoever fills MoveConfig may ask here.
struct GaitPace { float walk = 1.45f, jog = 3.30f, sprint = 6.20f; };
GaitPace gaitPaceFor(const HumanRig& rig);

class Locomotion {
public:
    void init(HumanRig* rig);
    void reset(const CharacterState& cs);
    void update(const CharacterState& cs, float dt, Pose& pose);

    // Aim layer: turns the torso onto the aim line and IKs both arms onto the
    // weapon grip. Blended in and out, so it composes with the gait underneath
    // instead of replacing it.
    void setAim(bool active, const Vec3& aimDir) { m_aimActive = active; m_aimDir = aimDir; }

    // Where the eyes want to be, world space. Standing, that is the
    // camera; at a run the head comes back onto the path because that
    // is where the next plant is. The neck will not do a 180 - it
    // clamps, and the body has to turn for the rest.
    void setLook(const Vec3& worldDir);
    float lookYaw() const { return m_headYaw.value; }
    float chestYaw() const { return m_chestYaw.value; }

    // What the gait is carrying besides speed. Rain is in the clothes,
    // comfort is the core (−1 cold, +1 hot), spent is the legs, armed
    // is a gun that will not swing like an empty hand. The pose reads
    // these; the controller already spent them on speed.
    void setBurden(float rain, float comfort, float spent, float armed);
    float hunch() const { return m_hunch; }

    // A landing the feet just caught. The next plants are short and
    // the pelvis drops; the controller already spent the same hit on
    // speed.
    void absorbLand(float amount);
    float landW() const { return m_landW; }
    float aimWeight() const { return m_aimWeight; }
    const Vec3& gripPos() const { return m_gripPos; }   // world, right hand grip
    const Quat& gripRot() const { return m_gripRot; }   // +Z along the bore

    LocoConfig cfg;

    // --- debug readout ---
    struct LegDebug {
        Vec3  ankleTarget;
        Vec3  contact;             // the sole; in the air, the lowest of it
        Vec3  predicted;
        float left = 0.0f;         // seconds to the landing while it swings
        Vec3  knee;
        bool  swinging = false;
        float phase = 0;
    };
    const LegDebug& legDebug(int i) const { return m_dbg[i]; }
    float gaitPhase() const { return m_phase; }
    float cadence()   const { return m_cadence; }
    float stride()    const { return m_stride; }
    float duty()      const { return m_duty; }
    float running()   const { return m_run; }      // 0 walks, 1 runs
    float contactTravel() const { return m_contactTravel; }
    bool  moving()    const { return m_moving; }
    float gaitIntensity() const { return m_gaitIntensity; }

    // The height the feet are planted at. Zero was a safe assumption until the
    // world grew a beach to walk down; whoever owns the terrain sets it, and the
    // whole gait - plant, roll, pelvis drop - follows it as one plane.
    void  setGroundY(float y) { m_groundY = y; }
    float groundY() const { return m_groundY; }

    // What the contact patches are standing on. Weather ice is a Character
    // traction number; this is sand vs tarmac vs stone - sink, a higher step,
    // a softer landing, and a plant that is allowed to creep.
    void  setFeel(const GroundFeel& f) { m_feel = f; }
    void  setSurface(Surface s) { m_feel = groundFeel(s); }
    const GroundFeel& feel() const { return m_feel; }
    // Something on the ground to step over, this frame: no rolling walk, look at the feet.
    void  stepCarefully() { m_careful = 1.0f; }

    // Per-foot height. Without this both soles sit on one plane, so a slope
    // or a kerb is walked as if it were flat. The callback is the same
    // (user, x, z) shape Ground already publishes.
    using HeightFn = float (*)(void* user, float x, float z);
    void setHeightQuery(HeightFn fn, void* user) { m_heightFn = fn; m_heightUser = user; }

    // A swing that caught a lip. Same consume pattern as a footstep: the
    // gait reports it, whoever owns balance (Knockdown::trip) acts on it.
    struct Snag {
        int   side = 0;
        Vec3  pos;
        float rise = 0.0f;       // metres the lip rose under the swing
        float speed = 0.0f;
    };
    bool consumeSnag(Snag& out);

    // A hurt plant is a short one. `side` 0 is the left, 1 the right,
    // -1 both (blood, or a drop that took the ankles together). The
    // good leg stays down longer; the hurt one is picked up early and
    // put down short of where a healthy step would have gone.
    void  setLimp(float amount, int side) {
        m_limp = saturate(amount);
        m_limpSide = (side < 0) ? -1 : (side > 0 ? 1 : 0);
    }
    float limp() const { return m_limp; }
    int   limpSide() const { return m_limpSide; }

    // One landing, consumed by whoever wants a footstep (audio, dust, a HUD).
    // False when nothing new has planted since the last call.
    struct Footstep {
        int     side = 0;            // 0 left, 1 right
        Vec3    pos;
        Surface surface = Surface::Dirt;
        float   strength = 0.0f;     // 0..1 from speed
        float   loudness = 0.0f;
    };
    bool consumeFootstep(Footstep& out);

private:
    struct Leg {
        int   side = 0;            // 0 = left, 1 = right
        float sideSign = -1.0f;    // left = -1 (-X), right = +1
        float phaseOffset = 0.0f;

        bool  swinging = false;
        float swingT = 0.0f;       // 0..1
        float swingDur = 0.3f;
        float left = 0.3f;         // seconds to the landing
        float ran = 0.0f;          // the most of a run this swing has had in it
        Vec3  swingFrom;
        Vec3  swingTo;
        float turned = 0.0f;       // rad the body has turned since this foot left
        float liftPitch = 0.0f;    // actual roll at lift-off, including an early exit
        float liftPivot = 0.0f, liftPivotUp = 0.0f;

        Vec3  contact;             // world position of the foot origin on the ground
        float contactYaw = 0.0f;
        float stanceW = 1.0f;      // smoothed stance weight
        float pitch = 0.0f;        // foot pitch, + = toes down
        float pitchWas = 0.0f;     // ... a frame ago
        float stood = 0.0f;        // 0..1 through the stance
        float hurry = 1.0f;     // how much faster than planned it comes down
        float pivot = 0.0f;        // contact pivot along the foot, heel(-) .. toe(+)
        float pivotUp = 0.0f;      // ... and over the floor: the ball's own joint
        Vec3  ankle;               // solved ankle target
        float localFwd = 0.0f;     // foot position along the body forward axis
        float plantedTime = 0.0f;  // seconds since the last landing
        // The leg as angles in the plane it runs in, radians: thigh forward of
        // straight down, knee bent, toes pointed against the shank; and how fast.
        // A running swing starts from these and not from a place on the ground.
        float thigh = 0.0f, knee = 0.0f, point = 0.0f;
        float thighVel = 0.0f, kneeVel = 0.0f, pointVel = 0.0f;
        float thigh0 = 0.0f, knee0 = 0.0f, point0 = 0.0f;      // ... at lift-off
        float thighVel0 = 0.0f, kneeVel0 = 0.0f, pointVel0 = 0.0f;
        // ... and how far out from under its hip the ankle is, metres.
        float beside = 0.0f, besideVel = 0.0f, beside0 = 0.0f, besideVel0 = 0.0f;
        bool  justLanded = false;
        // Armed once the leg's phase is inside its stance and fired when the
        // phase leaves it. A latch, not an edge test: the duty factor moves
        // while the body speeds up, and a leg that had its window slide past
        // it in one frame would stay planted for a whole extra cycle - or,
        // when the speed keeps climbing, for good.
        bool  armed = true;
        // One catch per swing. The lip is judged again as the plant is
        // re-aimed, but it must not enqueue a snag every frame of the same step.
        bool  snagged = false;
    };

    void   readBody();
    void   updateGaitTiming(const CharacterState& cs, float dt);
    void   updateLegs(const CharacterState& cs, float dt);
    void   startSwing(Leg& leg, const CharacterState& cs, float duration);
    Vec3   bodyAhead(const CharacterState& cs, float time, float& yaw, Vec3& velocity) const;
    Vec3   predictPlant(const Leg& leg, const CharacterState& cs, float timeAhead) const;
    Vec3   idlePlant(const Leg& leg, const CharacterState& cs) const;
    float  idleYaw(const CharacterState& cs, int side) const;
    float  minHalfStance() const;
    float  turnSharpness(const CharacterState& cs) const;
    Vec3   keepPlantClear(Vec3 plant, const Leg& leg,
                          const Vec3& origin, float yaw) const;
    Vec3   swingGroundPos(const Leg& leg, const Leg& other,
                          const CharacterState& cs, float t) const;
    void   chooseSteppingLeg(const CharacterState& cs, float dt, float lp[2]);
    void   buildUpperBody(const CharacterState& cs, float dt, Pose& pose);
    void   planRun(const CharacterState& cs, float dt);
    void   planWalk(const CharacterState& cs, float dt);
    float  walkRise(float beat) const;
    void   rollWalkingFoot(Leg& leg, const Vec3& hip, float dt);
    float  strikePitch() const;
    // How much of the leg in the air is swung from the hip, and how much is led
    // along a line over the ground (backwards, sideways, low, up a stair).
    float  swung() const { return std::min(m_run + m_walk, 1.0f); }
    float  runBounce(float beat) const;
    float  runToeFlex(const Leg& leg) const;
    void   swingRunningLegs(const CharacterState& cs, float dt, Pose& pose);
    void   solveLegIK(const CharacterState& cs, Pose& pose);
    void   keepArmsClear(const CharacterState& cs, float dt, Pose& pose);
    void   applyAimLayer(const CharacterState& cs, Pose& pose);
    float  heelUp() const;                       // share of the stance the heel stays down
    float  footPitchStance(float u) const;
    float  footPivotStance(float u) const;
    float  sampleGround(float x, float z) const;
    float  plantYAt(const Vec3& p) const { return sampleGround(p.x, p.z) - m_feel.sink; }
    float  plantY() const { return m_groundY - m_feel.sink; }
    void   pushFootstep(int side, const Vec3& pos, const CharacterState& cs);
    void   considerSnag(Leg& leg, const CharacterState& cs);
    float  hurtOf(const Leg& leg) const;
    float  dutyFor(const Leg& leg) const;

    HumanRig* m_rig = nullptr;
    Leg   m_legs[2];
    LegDebug m_dbg[2];

    float m_phase = 0.0f;
    float m_cadence = 0.0f;
    float m_stride = 1.0f;
    float m_duty = 0.6f;
    float m_contactTravel = 0.5f;
    float m_footLead = 0.2f;
    float m_stepHeight = 0.08f;

    // The run of this body at this speed, worked out by planRun().
    float m_run = 0.0f;            // 0 = walks, 1 = runs
    // The walk forward, worked out by planWalk().
    float m_careful = 0.0f;        // there is something at his feet, 1 to 0
    float m_walkIn = 0.0f, m_walk = 0.0f;         // how much of one there is; the second is what a run leaves of it
    float m_tick = 0.0f;         // cycles a second the clock runs at: the cadence, but for the first step
    int   m_firstStep = -1;      // the leg that sets off out of a stand, while it is in the air
    float m_firstSpeed = 0.0f;   // ... and how fast he was already
    float m_walkHip = 0.0f, m_walkLift = 0.0f;    // hip joint over the ground at its lowest, and the rise from there
    float m_runBody = 0.0f;        // the same for the trunk and the arms, which take their time
    float m_runLead = 0.0f;        // touchdown ahead of the hips, metres
    float m_runTravel = 0.5f;      // contact travel a straight push-off leaves room for
    float m_runHip = 0.0f;         // hip joint over the ground as the foot lands and leaves
    float m_runStrike = 0.0f, m_runPush = 0.9f;   // sole at touchdown and at toe-off, rad
    float m_runThigh = 0.6f, m_runKneeIn = 0.27f, m_runKnee = 1.6f;    // peaks of the swing, rad
    float m_runLean = 0.1f;
    float m_runArm = 0.5f, m_runArmMid = -0.2f, m_runElbow = 1.6f, m_runElbowSwing = 0.2f;
    float m_runHips = 0.1f, m_runChest = 0.17f;   // turn of the pelvis and of the shoulders, rad
    float m_armCalm = 1.0f;        // arms go short in a cut and take a few steps to open up again
    float m_beat = 0.0f;           // the gait clock without its jumps: hips and arms go by it
    float m_hop = 0.0f;            // the same, quicker to come round: the feet need the hips in time
    float m_bounce = 0.0f;         // where the spring has the hips now, metres

    bool  m_moving = false;
    float m_gaitIntensity = 0.0f;   // 0 = idle, 1 = full gait
    float m_time = 0.0f;
    float m_groundY = 0.0f;
    HeightFn m_heightFn = nullptr;
    void*    m_heightUser = nullptr;
    GroundFeel m_feel;
    Footstep m_steps[2];
    int      m_stepN = 0;
    Snag     m_snags[2];
    int      m_snagN = 0;

    // The body this gait belongs to, taken from the rig so it can never drift
    // out of step with the bones: m_k is the leg, m_vk every speed. Legs are
    // pendulums, so a leg k times longer swings at the same rate at sqrt(k)
    // times the speed - which is why a tall person and a short one walking side
    // by side take the same number of steps, not the same stride.
    float m_k = 1.0f, m_vk = 1.0f;

    // The rest of the body, read whenever the rig's version changes, so a person
    // who grows takes the gait along. Lengths are over the reference rig's. For
    // build(height) every one of them is the same number as m_k and every weight
    // below is exactly 0 (or the factor exactly 1): which of them a line uses can
    // not move a body that is the reference times one number.
    struct Build {
        float hip = 1, foot = 1, trunk = 1, arm = 1, shoulder = 1;
        float young = 0;       // 1 up to twelve, 0 from twenty
        float toddle = 0;      // 1 at two, 0 from six: sways, lands flat, waddles
        float guard = 0;       // 1 at two, 0 from five: arms bent, out and quiet
        // A few numbers in here are plain metres and metres per second, tuned on
        // grown people of every height. For a child they shrink with the leg.
        float len = 1, vel = 1;
        float step = 1;        // measured step over the one the leg alone gives
        float duty = 0;        // measured extra share of the cycle on the ground
        float width = 1;       // stance against the hips
        float clear = 0;       // rad the arms open so that wide hips miss the hands
        float aimSide = 1, aimUp = 1, aimOut = 1;   // the aiming offsets
    } m_b;
    uint64_t m_seen = 0;

    // body state / springs
    Spring1 m_leanFwd, m_leanSide, m_pelvisY, m_pelvisX, m_pelvisZ;
    Spring1 m_armSwing[2], m_chestYaw, m_headYaw, m_headPitch, m_headRoll;
    Spring1 m_pelvisYaw;
    float   m_forearmFollow[2] = {};
    float   m_armOut[2] = {};      // rad the shoulder opens to pass the thigh
    Vec3    m_wristWas[2];         // against the chest, before that opening
    Vec3    m_kneeWas[2];          // in the chest's frame
    bool    m_wristSeen = false;
    float   m_brace = 0.0f;        // weight still travelling over a braking plant
    float   m_turnLead = 0.0f;     // anticipation smoothed independently of the root
    float   m_breathPhase = 0.0f;  // radians, integrated at the current effort
    float   m_winded = 0.0f;
    float   m_idleShift = 0.0f;
    float   m_idleTimer = 0.0f;
    float   m_idleHip = 1.0f;       // + right, − left - which hip is loaded
    float   m_idleHipT = 0.0f;
    float   m_ahead = 1.0f;         // the foot he stands with in front, + the right one
    bool    m_settleOffered = false; // one last plant under a dying coast
    float   m_landW = 0.0f;
    bool    m_lookOn = false;
    Vec3    m_lookDir = Vec3(0, 0, 1);
    float   m_rainIn = 0.0f, m_comfortIn = 0.0f, m_spentIn = 0.0f, m_armedIn = 0.0f;
    float   m_rainW = 0.0f, m_comfortW = 0.0f, m_spentW = 0.0f, m_armedW = 0.0f;
    float   m_hunch = 0.0f, m_shrug = 0.0f;
    float   m_pelvisYOffset = 0.0f;
    float   m_limp = 0.0f;
    int     m_limpSide = -1;

    // aim layer
    bool  m_aimActive = false;
    float m_aimWeight = 0.0f;
    Vec3  m_aimDir = Vec3(0, 0, 1);
    Vec3  m_gripPos;
    Quat  m_gripRot;
};

} // namespace pm
