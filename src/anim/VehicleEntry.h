// =============================================================================
//  VehicleEntry.h - getting into the car, and back out of it.
//
//  Standing and sitting are two different solvers (Locomotion derives the body
//  from its feet, Seated pins the pelvis to a seat), and the interesting part
//  is the second and a half in between. Cutting from one to the other is what
//  the game did before this module: press F and the body teleports into the
//  seat. Everything that reads as "getting in" happens in that gap.
//
//  It is written the way Knockdown's get-up is written, and for the same
//  reason: a scripted POSE would have to be authored per car, per door, per
//  body height. A scripted PATH does not. What is scripted here is only where
//  four points travel - the pelvis, the two feet and the hand on the door -
//  and every joint under them is the same IK the rest of the animation uses.
//  So a short driver in a tall van and a tall one in a sports car both climb
//  in correctly, and neither was posed by hand.
//
//  Two consequences worth stating, because they are what makes it look real:
//
//    * The hand does not follow the door, the door follows the hand. Both read
//      the same hinge, so the palm is on the handle by construction at every
//      angle - the same trick that keeps the driver's hands on the rim.
//    * One foot at a time. A foot is either planted at a world point or in its
//      swing window; there is no frame where both are travelling, which is the
//      whole difference between stepping into a car and skating into one.
//
//  Nothing in here knows what a car is. It is handed a `Doorway` of world
//  space points and the `SeatRig` the seated solver already uses; CarPlay
//  fills both in from the chassis and the door panel.
// =============================================================================
#pragma once
#include "Seated.h"

namespace pm {

// The way in, in world space, WITH THE DOOR SHUT. The door's own swing is
// applied here rather than by the caller: the hand has to end up on the handle
// at whatever angle the door happens to be, and there is only one way to
// guarantee that - rotate the shut position about the same hinge the door
// itself turns about.
struct Doorway {
    Vec3  standSpot;                    // ground, where the body works the door
    Vec3  handleOuter;                  // the handle you pull from outside
    Vec3  handleInner;                  // ... and the pull on the inside
    Vec3  sill;                         // top of the rocker, stepped over
    Vec3  roofGrab;                     // top of the door frame, held going in
    Vec3  hinge;                        // world hinge point
    Vec3  hingeAxis = Vec3(0, 1, 0);    // unit; a POSITIVE angle opens the door
    Quat  bodyRot = Quat::identity();   // the car's frame
    float groundY = 0.0f;               // where the feet stand
    float openAngle = 1.05f;            // how far it opens. 0 = there is no
                                        // door any more: the body just gets in
    bool  leftSide = true;
};

// Door shut, in the same car space as `cockpitFor`. `origin` is the chassis
// origin (the point Chassis treats as the CG), so a SeatRig and a Doorway
// built from the same numbers meet at the sill. The millimetres are
// `vehicleDoorLocal` in vehicle/Locators.h (door_l / hinge_l).
Doorway doorwayFor(const Vec3& origin, const Quat& bodyRot,
                   float cgHeight, float groundClearance, float bodyWidth,
                   float bodyLength, bool leftSide = true);

struct EntryConfig {
    float openTime   = 0.80f;   // reach out and pull the door open
    float getInTime  = 1.05f;   // step in and drop into the seat
    float pullTime   = 0.60f;   // reach back and pull it shut
    float pushTime   = 0.55f;   // shove it open from inside
    float getOutTime = 1.10f;   // haul yourself out of the seat
    float shutTime   = 0.70f;   // swing it shut and let go
    float stepHeight = 0.085f;  // how high a foot lifts on its way
    float duck       = 0.11f;   // how far the head drops under the roof
    float leanBack   = 0.13f;   // how far the body leans away from a door it
                                // is pulling open, metres
};

enum class EntryStage : uint8_t {
    None,
    OpenDoor, GetIn,  PullDoor,     // in
    PushDoor, GetOut, ShutDoor      // out
};

class VehicleEntry {
public:
    void init(HumanRig* rig);
    void reset();

    // The body standing at `feet` facing `yaw` starts climbing in. `d` is only
    // read for the geometry the path is laid out from, so the caller may build
    // it the same way it does every frame.
    void beginEnter(const Doorway& d, const Vec3& feet, float yaw);
    void beginExit(const Doorway& d);

    bool       active() const { return m_stage != EntryStage::None; }
    bool       entering() const { return m_entering; }
    EntryStage stage() const { return m_stage; }

    // The body is in the seat and the car can be driven. It goes true BEFORE
    // the door is shut, exactly as it does in a real car, and false the moment
    // somebody starts getting out.
    bool  inSeat() const { return m_inSeat; }

    float doorAngle() const { return m_door; }   // radians, 0 = shut
    Vec3  feet() const { return m_feet; }        // ground under the body
    float yaw()  const { return m_yaw; }
    float seatWeight() const { return m_seatW; }
    Vec3  handTarget() const { return m_handTarget; }

    // True on the single frame the move finished. Clears itself.
    bool  consumeFinished() { const bool f = m_finished; m_finished = false; return f; }

    // `seated` is the pose the seated solver produced this frame for the same
    // body: the last half of getting in IS sitting down, so rather than
    // guessing at it the move blends onto the real thing and cannot pop when
    // it hands over. The door hand is then laid over the top of the blend,
    // which is what lets a seated driver still be pulling the door shut.
    void update(float dt, const Doorway& d, const SeatRig& s,
                const Pose& seated, Pose& out);

    EntryConfig cfg;

private:
    struct Targets {
        Vec3  pelvis;
        Quat  bodyRot = Quat::identity();
        Vec3  foot[2];
        float crouch = 0.0f;       // 0 standing, 1 down on the seat
        float lookIn = 0.0f;       // 0..1, how much the head turns into the car
    };

    float stageTime() const;
    void  advance(const Doorway& d, const SeatRig& s);
    void  evaluate(const Doorway& d, const SeatRig& s, Targets& t);
    void  buildPose(const Targets& t, Pose& pose) const;
    void  applyDoorArm(const Doorway& d, Pose& pose) const;

    // Standing pelvis height above the ground, from the bones rather than from
    // a constant: a short body stands lower and has to drop less to sit down.
    float standPelvisY(float groundY) const;
    Vec3  stanceFoot(const Vec3& feet, float yaw, int side) const;
    Vec3  doorPointAt(const Doorway& d, const Vec3& shutPos, float angle) const;

    HumanRig*  m_rig = nullptr;
    EntryStage m_stage = EntryStage::None;
    bool  m_entering = true;
    bool  m_inSeat = false;
    bool  m_finished = false;
    float m_t = 0.0f;

    // Where the move started and where it is going, both frozen at begin():
    // the planted foot has to stay at a fixed world point while the body walks
    // to the door, and it cannot do that against a target that is still moving.
    Vec3  m_startFeet, m_startStance[2];
    float m_startYaw = 0.0f;
    Vec3  m_standSpot, m_standStance[2];
    float m_faceCar = 0.0f, m_faceOut = 0.0f, m_carYaw = 0.0f;

    int   m_lead = 0;          // the foot that goes in first
    float m_door = 0.0f;
    float m_seatW = 0.0f;      // how much of the seated pose is showing
    float m_armW = 0.0f;       // ... and how much the door owns the near arm
    Vec3  m_handTarget;
    Vec3  m_feet;
    float m_yaw = 0.0f;

    Pose  m_own;               // the pose this module builds itself
    Pose  m_scratch;
};

} // namespace pm
