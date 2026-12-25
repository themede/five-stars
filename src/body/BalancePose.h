// =============================================================================
//  BalancePose.h - a pose made of what the body stands on.
//
//  Staggering, catching a toe and getting up are the same problem seen from the
//  outside: some of the limbs are CARRYING - a sole, a palm, a knee, a forearm
//  is on something and does not move - and the rest of the body travels over
//  them. So the pose is built that way round. The trunk is a handful of springs
//  that chase what the behaviour asks for; every limb is either free (joint
//  angles) or held at a point of the world; the hips are then moved until every
//  limb that carries really reaches what it stands on, and the limbs are solved
//  last. A planted sole stays planted because it is an input, not a result.
//
//  It starts from whatever pose it is given, exactly: what that pose had that
//  the springs cannot say is kept as an offset per bone and fades out.
//
//  Used by Balance, Stumble and GetUp. Knows nothing about the physics.
// =============================================================================
#pragma once
#include <vector>
#include "BodyTypes.h"
#include "../anim/Locomotion.h"

namespace pm {

// Exact critically damped response over a frame with a held target. The plain
// Spring1::updateCritical is explicit and blows up past about 6 Hz at 30 fps.
void springTo(Spring1& s, float target, float hz, float dt);
void springTo(Spring3& s, const Vec3& target, float hz, float dt);

struct SpringQ {
    Quat value = Quat::identity();
    Vec3 vel;                                // rad/s, world
    void reset(const Quat& q) { value = q; vel = Vec3(); }
};
void springTo(SpringQ& s, const Quat& target, float hz, float dt);

// The pose the parts are in, on the rig: the bones between two parts share the
// turn. Exact in every part's place as far as the bone lengths allow.
void poseFromSense(const HumanRig& rig, const BodySense& s, Pose& out);

// Height of whatever a hand or a foot would meet under `p`: the solid world if
// there is one, else the ground plane of the sense.
float floorUnder(const BodySense& s, const Vec3& p, float from = 0.6f);

// Where a body of this radius can stand: `at`, moved out of the walls round it.
// `away` is where to go when a wall cannot say.
Vec3 clearOfWalls(const BodySense& s, Vec3 at, float radius, float k, const Vec3& away);

// Flat directions of a facing.
inline Vec3 yawForward(float yaw) { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
inline Vec3 yawRight3(float yaw)  { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

// ---------------------------------------------------------------------------
class BodyPoser {
public:
    // A limb nobody holds.
    struct ArmShape { float raise = 0.10f, spread = 0.14f, elbow = 0.28f, turn = 0.0f; };
    struct LegShape { float hip = 0.0f, spread = 0.03f, knee = 0.06f, foot = 0.0f; };

    enum class Hold : uint8_t {
        Free,        // the shape above
        World,       // wrist or ankle at a place, bending towards `hint`
        Kneel,       // the knee is on the ground at `hint`, the shin lies to `at`
        Elbow,       // the elbow is on the ground at `hint`, the forearm lies to `at`
        Thigh        // a palm on the lead knee: `side` says whose knee
    };
    struct Place {
        Hold  kind = Hold::Free;
        Vec3  at;                            // wrist or ankle, world
        Vec3  hint;                          // elbow or knee, world
        Quat  rot = Quat::identity();        // hand or foot, world
        int   side = 0;                      // Thigh
        float carry = 0.0f;                  // 0 just there .. 1 the body rests on it
    };

    void init(const HumanRig& rig);
    bool ready() const { return m_rig != nullptr; }
    const HumanRig& rig() const { return *m_rig; }
    float k() const { return m_k; }

    // Take over from a pose: exactly there at once, its own quirks gone after
    // `fade` seconds. `vel` is what the hips are doing.
    void start(const Pose& p, const Vec3& pelvisVel, float fade);

    // ---- what is asked for (kept until changed) ----------------------------
    Vec3  pelvisAt;                          // world
    Quat  pelvisRot = Quat::identity();      // world
    float bend = 0, tip = 0, twist = 0;      // the whole spine, rad: + forward, + right, + left-to-right
    float headPitch = 0, headYaw = 0;        // + chin down
    ArmShape arm[2];
    LegShape leg[2];
    float bodyHz = 3.0f, trunkHz = 3.0f, limbHz = 3.6f;
    float floorY = 0.0f;                     // nothing of the limbs goes below it
    // On a slope: how it rises per metre, from the point where it is floorY.
    Vec3  floorTilt, floorFrom;
    bool  drawn = false;                 // nobody has to follow it with muscles: what carries is exact
    bool  heelGives = false;             // a sole under a shin bent too far comes up on its ball
    float hipLow = 0.118f;               // k: no hand pulls the hips lower than this
    float fixHz = 13.0f;                 // how fast the hips give way to what carries
    float floorAt(const Vec3& p) const { return floorY + floorTilt.x * (p.x - floorFrom.x) + floorTilt.z * (p.z - floorFrom.z); }

    // Limbs 0..1 hands, 2..3 feet (as enum Limb). Start moving one to a place;
    // it is there after `seconds`, having been lifted `lift` on the way.
    void  move(int limb, const Place& to, float seconds, float lift);
    // There at once: the caller moves it itself, frame by frame.
    void  place(int limb, const Place& p);
    // The place it is going to (or is at) moves with it: a re-aimed step.
    void  aim(int limb, const Vec3& at, const Vec3& hint);
    float progress(int limb) const { return m_limb[limb].t; }    // 1 = there
    const Place& goingTo(int limb) const { return m_limb[limb].to; }
    // A palm the shoulder has gone too far from: it is on its finger tips by now.
    bool  stretched(int i) const {
        const LimbState& l = m_limb[i];
        return l.t >= 1.0f && l.to.kind == Hold::World && length(l.to.at - m_pose.worldPos[(size_t)m_rig->upperarm[i]]) > (m_A1 + m_A2) * 0.985f + 0.004f * m_k;
    }
    bool  carrying(int limb) const { return m_limb[limb].to.carry > 0.0f && m_limb[limb].t >= 1.0f; }
    float carryOf(int limb) const;           // smooth, 0..1
    float tuck() const { return m_tuck.value; }

    void update(float dt);
    Pose&       pose()       { return m_pose; }
    const Pose& pose() const { return m_pose; }

    // ---- places ------------------------------------------------------------
    // Sole flat at `ground` (the point under the ankle), pointing along yaw.
    // `pitch` + lifts the heel, turning about the ball.
    Place footAt(int side, const Vec3& ground, float yaw, float pitch = 0.0f) const;
    // Knee on the ground, shin back along `back`, on the toes or on the instep.
    Place kneeAt(int side, const Vec3& ground, const Vec3& back, bool toesUnder = true) const;
    // Palm flat at `point`, fingers along `fingers`; the elbow bends to `elbow`.
    Place palmAt(int side, const Vec3& point, const Vec3& normal, const Vec3& fingers, const Vec3& elbow) const;
    // Forearm on the ground: elbow at `ground`, hand along `along`.
    Place elbowAt(int side, const Vec3& ground, const Vec3& along) const;
    Place onThigh(int side, int knee) const;
    // Point under the palm of a place palmAt() made.
    Vec3  palmOf(int side, const Place& p) const;

    // ---- lengths of this body ----------------------------------------------
    float thighLen() const { return m_L1; }
    float shinLen() const  { return m_L2; }
    float armLen() const   { return m_A1 + m_A2; }
    float upperArmLen() const { return m_A1; }
    float foreArmLen() const  { return m_A2; }
    float kneeThick() const { return (drawn ? 0.100f : 0.085f) * m_k; }       // the joint above the ground, flesh and cloth pressed

private:
    struct LimbState {
        Place from, to;
        float t = 1.0f, dur = 0.0f, lift = 0.0f;
    };
    struct Eval { Vec3 end, mid; Quat rot; float freeness; float knee = 0.0f; };      // knee: how much `mid` is a place on the ground
    Eval evalPlace(int limb, const Place& p, const Eval& free) const;
    Eval evalLimb(int limb, const Eval& free) const;
    void solveLimb(int limb, const Eval& e);
    void onTips(int side, Eval& e) const;
    void softArm(int side, Eval& e) const;
    void keepAboveFloor(int limb);
    void fitShoe(int limb);
    void build(float tuck, float dt);
    float hipExcess() const;

    const HumanRig* m_rig = nullptr;
    float m_k = 1.0f, m_L1 = 0, m_L2 = 0, m_A1 = 0, m_A2 = 0;

    Spring3 m_pel;
    SpringQ m_pelQ;
    Spring1 m_bend, m_side, m_twist, m_headP, m_headY;
    Spring1 m_arm[2][4], m_leg[2][4];
    LimbState m_limb[kLimbCount];
    std::vector<Quat> m_off;                 // what the start pose had beyond the springs
    float m_fade = 0.3f, m_age = 0.0f;
    Spring1 m_tuck;                          // rad the pelvis is rolled back under a high thigh
    Spring3 m_fix;                           // m the hips are off `pelvisAt` for what carries them
    Spring1 m_shoe[2];                       // m a travelling foot is lifted by, to clear the ground whole
    float m_shoeLow[2] = { 0, 0 };           // m it is still short of that
    float     m_bent[4] = { -1, -1, -1, -1 };  // rad, elbows and knees as they were drawn; -1 = not yet
    Pose  m_pose;
};

// ---------------------------------------------------------------------------
//  Where the gait would stand: its own idle pose, from its own code, at a
//  given place. Whatever ends on its feet ends in this pose, so that the
//  hand-over is not a blend between two opinions of what standing is.
// ---------------------------------------------------------------------------
class StandPose {
public:
    void init(const HumanRig& rig);
    void begin(const Vec3& at, float yaw, float groundY);
    void update(float dt);
    bool active() const { return m_on; }
    const Pose& pose() const { return m_pose; }
    const CharacterState& state() const { return m_cs; }

    // The gait's idle plants for a body at (at, yaw): the point under the
    // ankle and the way the shoe points (Locomotion::idlePlant).
    static Vec3  plant(const HumanRig& rig, int side, const Vec3& at, float yaw);
    static float plantYaw(int side, float yaw);
    // Where the body has to stand for one of its feet to be where it is.
    static Vec3  bodyFor(const HumanRig& rig, int side, const Vec3& foot, float yaw);

private:
    HumanRig       m_rig;                    // Locomotion wants one it may write to
    Locomotion     m_loco;
    CharacterState m_cs;
    Pose           m_pose;
    bool           m_on = false;
};

// Bone by bone from a to b (local rotations and the pelvis' place), world
// transforms worked out. Both on the same rig.
void blendPoses(const HumanRig& rig, const Pose& a, const Pose& b, float t, Pose& out);

} // namespace pm
