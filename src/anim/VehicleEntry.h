// =============================================================================
//  VehicleEntry.h - getting into the car, and back out of it.
//
//  Standing and sitting are two different solvers (Locomotion derives the body
//  from its feet, Seated pins the pelvis to a seat), and this is what lies
//  between them. It starts where the walk to the door ends and stops when the
//  door is shut, on either side of it.
//
//  Nothing here is a posed animation. What is written down is when each foot
//  takes a step and to where, a curve for the pelvis, a curve for which way the
//  body faces, and what each hand holds; the joints under them are solved for
//  whatever body and whatever car there are. The places all come from the
//  doorway: how long the door is decides how far back one has to stand to let it
//  by, the roof decides how low the head goes.
//
//  In: a hand on the handle, a step back out of the door's way as it comes, the
//  outer foot beside the seat, the inner foot over the sill, down on to the seat
//  half turned outward, the outer foot in after it, the door pulled shut.
//  Out: the same the other way round, and the door thrown shut from behind it.
//
//  Three rules hold at every moment and tests/vehicle_entry.cpp measures them:
//  a foot is planted or it is stepping, and only one steps at a time while the
//  body is on its feet; a hand that holds the door is on it; the crown is under
//  the roof whenever it is inside the roof's edge.
//
//  Nothing in here knows what a car is. It is handed a `Doorway` of world
//  points and the `SeatRig` the seated solver already uses; CarPlay fills both.
// =============================================================================
#pragma once
#include "Seated.h"

namespace pm {

// The way in, in world space, WITH THE DOOR SHUT. The swing is applied here: the
// hand and the panel turn about the same hinge, so they cannot drift apart.
struct Doorway {
    Vec3  standSpot;                    // ground, where the body works the handle
    Vec3  handleOuter;                  // the handle you pull from outside
    Vec3  handleInner;                  // ... and the pull on the inside
    Vec3  sill;                         // top of the rocker, stepped over
    Vec3  roofGrab;                     // top of the door frame
    Vec3  hinge;                        // world hinge point
    Vec3  hingeAxis = Vec3(0, 1, 0);    // unit; a POSITIVE angle opens the door
    Quat  bodyRot = Quat::identity();   // the car's frame
    float groundY = 0.0f;               // where the feet stand
    float openAngle = 1.05f;            // how far it opens. 0 = there is no
                                        // door any more: the body just gets in
    bool  leftSide = true;

    float doorLen = 0.0f;               // hinge to the free edge; 0: a little past the handle
    float floorY = 0.0f;                // world, the carpet; 0: a little under the sill
    float treadY = -1.0e6f;             // world, a step under the sill of a high cab; far down: none
    float roofY = 1.0e6f;               // world, the underside of the roof; far up: open car
    float roofIn = 0.18f;               // how far in from the door's skin the roof starts
    // The ground outside, if it is not flat (a kerb): the height at x, z.
    float (*ground)(void*, float, float) = nullptr;
    void* groundUser = nullptr;
    float groundAt(const Vec3& p) const { return ground ? ground(groundUser, p.x, p.z) : groundY; }
};

// Door shut, in the same car space as `cockpitFor`. `origin` is the chassis
// origin (the point Chassis treats as the CG), so a SeatRig and a Doorway
// built from the same numbers meet at the sill. The millimetres are
// `vehicleDoorLocal` in vehicle/Locators.h (door_l / hinge_l).
Doorway doorwayFor(const Vec3& origin, const Quat& bodyRot,
                   float cgHeight, float groundClearance, float bodyWidth,
                   float bodyLength, bool leftSide = true);

// How far a door may open so that somebody in the seat can still reach the pull
// to shut it: a long door opens less.
// `hip`: where the seat beside it puts the pelvis, and `rig` whose arm it is.
float reachableOpening(const Doorway& d, const Vec3* hip = nullptr, const HumanRig* rig = nullptr);

// When things happen, seconds from the start of the move.
struct EntryTimes {
    // in
    float pull = 0.46f, open = 1.22f;       // the door comes
    float inside = 1.26f;                   // the foot goes over the sill
    float seat = 2.26f;                     // in the seat: the door is pulled
    float in = 2.88f;                       // ... and shut, hands on the wheel
    float slide = 1.25f;                    // from the far seat to the one behind the wheel
    // out
    float push = 0.18f, pushed = 0.80f;
    float out = 1.66f;                      // on both feet beside the car
    float swing = 2.04f, off = 2.64f;       // the door is thrown, and is shut
};

enum class EntryStage : uint8_t {
    None,
    OpenDoor, GetIn,  PullDoor, SlideIn,    // in
    SlideOut, PushDoor, GetOut, ShutDoor    // out
};

// Two poses of one body, mixed so that the hips travel straight from one to the
// other however each of them splits the root and the pelvis.
void blendBodies(const HumanRig& rig, const Pose& a, const Pose& b, float w, Pose& out);

// The seat beside the door, when it is not the one the body is bound for.
struct EntryVia {
    const SeatRig* rig = nullptr;
    const Pose* seated = nullptr;
};

class VehicleEntry {
public:
    void init(HumanRig* rig);
    void reset();

    // The body at `feet` facing `yaw` takes the handle. `from` is the pose it
    // walked here in (null: standing), `vel` how fast it still goes: the move
    // starts from its feet where they are.
    void beginEnter(const Doorway& d, const Vec3& feet, float yaw,
                    const Pose* from = nullptr, const Vec3& vel = Vec3(), bool slide = false);
    void beginExit(const Doorway& d, const Pose* from = nullptr, bool slide = false);

    // The player thought better of it. True: the body stands outside and is free
    // at once, and the door falls shut behind it. False: it is half in already
    // and gets out again as soon as it has sat down.
    bool cancel();
    // On its feet outside with nothing but the door to see to.
    bool canWalkOff() const;

    bool       active() const { return m_stage != EntryStage::None; }
    bool       entering() const { return m_entering; }
    EntryStage stage() const { return m_stage; }
    float      time() const { return m_t; }

    // The body is in the seat it was bound for. True before the door is shut,
    // and false the moment somebody starts getting out.
    bool  inSeat() const { return m_inSeat; }

    float doorAngle() const { return m_door; }   // radians, 0 = shut
    bool  leftDoor() const { return m_left; }    // whose angle that is
    Vec3  feet() const { return m_feet; }        // ground under the body
    float yaw()  const { return m_yaw; }
    float seatWeight() const { return m_seatW; }
    float armWeight() const { return m_armW; }   // how much the door has of the near hand
    Vec3  handTarget() const { return m_handTarget; }   // where its palm belongs
    static Vec3 palm(const HumanRig& rig, const Pose& p, int side);
    bool  planted(int side) const { return m_planted[side]; }

    // True on the single frame the move finished. Clears itself.
    bool  consumeFinished() { const bool f = m_finished; m_finished = false; return f; }

    // `seated` is the pose the seated solver produced this frame for the same
    // body: the last half of getting in IS sitting down, so the move ends on the
    // real thing and cannot pop when it hands over.
    void update(float dt, const Doorway& d, const SeatRig& s,
                const Pose& seated, Pose& out, const EntryVia& via = EntryVia());

    EntryTimes cfg;

private:
    struct Frame;
    struct Body;
    void  evaluateIn(const Doorway& d, const Frame& f, const SeatRig& s, const Pose& seated, Body& b);
    void  evaluateOut(const Doorway& d, const Frame& f, const SeatRig& s, const Pose& seated, Body& b);
    void  solve(const Doorway& d, const Frame& f, const Body& b, const Pose& seated, Pose& out);
    void  slide(const Doorway& d, const SeatRig& a, const Pose& pa, const SeatRig& b, const Pose& pb, Pose& out);
    void  start(const Doorway& d, const Pose* from);
    float standY() const;
    Vec3  doorPointAt(const Doorway& d, const Vec3& shutPos, float angle) const;

    HumanRig*  m_rig = nullptr;
    EntryStage m_stage = EntryStage::None;
    bool  m_entering = true;
    bool  m_inSeat = false;
    bool  m_finished = false;
    bool  m_slide = false;     // there is a seat to cross
    bool  m_turnBack = false;  // cancelled with a leg in the car
    bool  m_holdDoor = false;  // ... before the door was pulled
    bool  m_left = true;
    float m_t = 0.0f;          // on the move's own clock
    float m_t0 = 0.0f;         // where on it this one began
    float m_slideT = 0.0f;

    // Where the move started, in the world: a planted foot stays there.
    Vec3  m_startFoot[2], m_startPelvis, m_startVel;
    float m_startFootYaw[2] = { 0, 0 };
    float m_startYaw = 0.0f, m_startDoor = 0.0f, m_startArm = 0.0f;
    float m_dt = 0.0f, m_duck = 0.0f, m_lean = 0.0f;   // the bow under the roof and to the door, radians
    Pose  m_from;              // faded out over the first moments
    float m_fade = 0.0f;       // seconds of that left

    float m_door = 0.0f;
    float m_seatW = 0.0f;      // how much of the seated pose is showing
    float m_armW = 0.0f;       // ... and how much the door owns the near arm
    bool  m_planted[2] = { true, true };
    Vec3  m_handTarget;
    Vec3  m_feet;
    float m_yaw = 0.0f;

    Vec3  m_hipWas;            // the hips a frame ago
    bool  m_hipKnown = false;
    static constexpr int kPaced = 10;
    float limbPace(const Doorway& d, const Pose& p, bool keep);
    Vec3  m_pacedAt[kPaced], m_pacedVel[kPaced];   // hands, knees, feet a frame ago, seen from the car
    int   m_paced = 0;         // how many frames of them there are
    Pose  m_own;               // the pose this module builds itself
};

} // namespace pm
