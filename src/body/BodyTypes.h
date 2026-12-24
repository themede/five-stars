// =============================================================================
//  BodyTypes.h - what the body modules say to each other.
//
//  A person who has lost control of their body is sixteen rigid parts and
//  fifteen joints with muscles (src/phys/Rigid). Somebody has to decide what
//  those muscles are trying to do: throw the hands out, take a step, curl up,
//  get a knee under the hips. Each of those decisions is a BEHAVIOUR, and this
//  file is the only thing a behaviour has to know about:
//
//      BodySense  in    where every part is, how it moves, what it touches,
//                       how long until the ground;
//      BodyGoal   out   the pose the muscles pull towards, how hard each one
//                       pulls, where the hands and feet want to be.
//
//  The body itself (ActiveBody) turns goals into motor torques and the
//  solver's answer back into a Pose. It is the only one that touches the
//  physics. So a behaviour can be written and tested on a BodySense made from
//  an animation pose (senseFromPose below), without a physics world at all.
//
//  Who does what, and who owns which file: docs/body/PLAN.md.
//  This file is shared: fields may be ADDED (with a default), never renamed,
//  removed or given a new meaning.
//
//  Units: metres, seconds, kilograms, radians, newton-seconds. World space
//  unless a name says local. Left-handed, Y up, a body with yaw 0 faces +Z and
//  its LEFT side is at -X (tests/phys_human.h has it the other way round).
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"
#include "../anim/Skeleton.h"
#include "../game/Physique.h"

namespace pm {

class StaticWorld;

// ---------------------------------------------------------------------------
//  The sixteen parts. 0 = left, 1 = right, as everywhere in HumanRig.
// ---------------------------------------------------------------------------
enum class Part : uint8_t {
    Pelvis, Belly, Chest, Head,
    UpperArmL, UpperArmR, ForearmL, ForearmR, HandL, HandR,
    ThighL, ThighR, ShinL, ShinR, FootL, FootR,
    Count
};
constexpr int kPartCount = (int)Part::Count;

inline int  idx(Part p) { return (int)p; }
// The left or the right one of a pair: sided(Part::HandL, 1) is the right hand.
inline Part sided(Part left, int side) { return (Part)((int)left + side); }
const char* partName(Part p);
// The part a part hangs from; Pelvis hangs from nothing (Part::Count).
Part partParent(Part p);
// Share of the body's mass. They add up to 1.
float partMassShare(Part p);
// The rig bone whose rotation is this part's rotation, and the bone the part
// reaches to (its far end).
int partBone(const HumanRig& rig, Part p);
int partEndBone(const HumanRig& rig, Part p);
// The middle of the part in a pose (world transforms valid). Not simply half
// way between the two bones above: the rig's chest bone sits high in the
// ribcage, and the trunk's mass does not.
Vec3 partCentre(const HumanRig& rig, const Pose& pose, Part p);

// ---------------------------------------------------------------------------
//  Sense: the state of the body this step.
// ---------------------------------------------------------------------------
struct PartSense {
    Vec3  pos;                       // centre of the part
    Quat  rot = Quat::identity();    // identity = bind pose, like the bone's
    Vec3  vel;
    Vec3  spin;                      // rad/s, world
    bool  touching = false;          // anything solid
    Vec3  touchPoint, touchNormal = Vec3(0, 1, 0);
    float hit = 0.0f;                // N s taken from contacts this step
    float hitSpeed = 0.0f;           // m/s into the surface when it met it
};

struct BodySense {
    PartSense part[kPartCount];
    Vec3  com, comVel;
    float mass = kRefMass, height = kRefHeight;
    Vec3  up = Vec3(0, 1, 0);        // pelvis to chest, unit
    Vec3  fwd = Vec3(0, 0, 1);       // out of the chest, unit
    float yaw = 0.0f;                // where the chest faces, flat
    // --- the ground under the centre of mass ---
    float groundY = 0.0f;
    Vec3  groundN = Vec3(0, 1, 0);
    float comAbove = 1.0f;           // com.y - groundY
    // --- how it is held ---
    int   feetDown = 2;              // feet carrying weight
    bool  supported = true;          // any part touching
    float airTime = 0.0f;            // s since the last touch
    float timeToGround = 99.0f;      // s until the lowest torso part or the head
                                     // meets the ground on its present path
    Vec3  landPoint;                 // where that will be
    // --- the race for balance (see Knockdown.h) ---
    Vec3  capture;                   // ground point where a foot stops the fall
    // --- the person ---
    float health = 100.0f;           // 0..100
    float strain = 0.0f;             // 0 fresh .. 1 spent
    float limp[2] = { 0, 0 };        // 0 sound .. 1 cannot carry weight
    bool  conscious = true;
    bool  alive = true;
    // The solid world, for probes (a wall to grab, a ledge, a kerb). Null in
    // a test that has none.
    const StaticWorld* world = nullptr;

    const PartSense& at(Part p) const { return part[(int)p]; }
};

// ---------------------------------------------------------------------------
//  Goal: what the body is trying to do.
// ---------------------------------------------------------------------------
enum class Limb : uint8_t { HandL, HandR, FootL, FootR, Count };
constexpr int kLimbCount = (int)Limb::Count;

struct LimbReach {
    float weight = 0.0f;             // 0 = follow the pose, 1 = go to `at`
    Vec3  at;                        // world: palm or sole
    Vec3  normal = Vec3(0, 1, 0);    // surface it is meant to lie on
    // Hold on once there: the hand (or foot) is tied to the world at `at`
    // with at most this force. 0 = just touch. A grip lets go by itself when
    // the load is more than this.
    float grip = 0.0f;               // N
};

struct BodyGoal {
    // The pose the muscles pull towards: local rotations of the full rig.
    // localPos[root] / localRot[root] are used only as far as `path` says.
    Pose  pose;
    // Per part: how much of the muscle's full torque the joint above it may
    // use, 0 = slack, 1 = all of it, and how stiffly it holds.
    float strength[kPartCount];
    float stiffness = 1.0f;          // multiplies every joint, 0.2 soft .. 2 rigid
    LimbReach reach[kLimbCount];
    // A helping hand on the pelvis: a person balances with a thousand small
    // corrections nobody wants to write. A share of body weight at most.
    float aid = 0.0f;                // 0..1 of body weight, up and against tilt
    Vec3  aidVel;                    // the ground speed it steers the pelvis to
    float aidYaw = 0.0f;             // ... and the facing, used when aid > 0
    // 0 = the physics owns the body, 1 = the pose does (a climb, the last
    // half of getting up). In between the parts are drawn to the pose's world
    // places, so a hand-over is a slide of this number, not a cut.
    float path = 0.0f;

    void reset(const Skeleton& s);   // bind pose, full strength, no reaches
    void setStrength(float all);
    LimbReach& limb(Limb l) { return reach[(int)l]; }
};

// ---------------------------------------------------------------------------
//  What happened to the body, for whoever has to react to it.
// ---------------------------------------------------------------------------
enum class BodyEventKind : uint8_t {
    None,
    Push,        // a shoulder, a shove, a door
    Punch,
    Bullet,
    Blast,
    Car,         // a bumper, a bonnet
    Trip,        // a foot caught on an edge
    Drop,        // the ground is gone: a roof, a ledge, a fence
    Slip,        // the feet went, the body did not
    Dive,        // on purpose: the player asked
    Bail,        // out of a moving car
    Faint,       // shock, blood
    Death
};

struct BodyEvent {
    BodyEventKind kind = BodyEventKind::None;
    Part  part = Part::Chest;        // what was hit
    Vec3  point;                     // where, world
    Vec3  impulse;                   // N s, world
    Vec3  surfaceVel;                // the speed of whatever did it (a car)
    float strength = 1.0f;           // 0..1, a trip, a slip
    float energy = 0.0f;             // J, a bullet
};

enum class BodyMode : uint8_t {
    Animated,    // the gait owns the body, nothing here runs
    Flinch,      // still walking; an upper-body reaction on top
    Balance,     // stagger, grab, step: may still stay up
    Fall,        // lost it: protect the head, meet the ground
    Air,         // nothing underneath for more than a stumble
    Acro,        // a move on purpose: dive, roll, climb, slide
    Lie,         // on the ground, alive, not ready
    Rise,
    Limp,        // unconscious or dead
    Car          // a car has hold of them (CarHit): on the bumper, on the bonnet
};
const char* bodyModeName(BodyMode m);

// One way of using the muscles. The director (src/body/BodyDirector) runs one
// at a time and asks it every physics frame.
class BodyBehaviour {
public:
    virtual ~BodyBehaviour() = default;
    virtual BodyMode mode() const = 0;
    virtual void begin(const BodySense& s, const BodyEvent& why) = 0;
    // Fills the goal (already reset) and says which mode should run next:
    // its own mode() to carry on.
    virtual BodyMode update(const BodySense& s, float dt, BodyGoal& goal) = 0;
};

// ---------------------------------------------------------------------------
//  A sense made from animation: two poses `dt` apart (world transforms valid)
//  over flat ground at groundY. What a behaviour's test starts from, and what
//  the director reads while the gait still owns the body.
// ---------------------------------------------------------------------------
BodySense senseFromPose(const HumanRig& rig, const Physique& phys, const Pose& now,
                        const Pose& before, float dt, float groundY);
// The derived half of a sense (com, up, fwd, yaw, comAbove, feetDown, supported,
// timeToGround, landPoint, capture) from its parts, groundY and groundN. The
// core calls it after filling the parts from the solver.
void finishSense(BodySense& s);

} // namespace pm
