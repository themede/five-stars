// =============================================================================
//  Seated.h - the driving pose.
//
//  Locomotion derives a standing body FROM its feet. Sitting is the opposite
//  problem: the pelvis is pinned to a seat and the limbs have to reach three
//  fixed points - two hands on a rim that turns, two feet on the pedals. So
//  this is not a gait with the legs switched off, it is its own small solver:
//  place the pelvis, curve the spine over it, then IK all four limbs onto the
//  cockpit.
//
//  It still borrows the two things that make the rest of the animation feel
//  alive: everything passes through critically damped springs, and the body is
//  pushed around by the car's real acceleration rather than by a canned lean.
//
//  Nothing in here knows what a car is - it is handed a `SeatRig` of world
//  space points. CarPlay fills that in from the chassis spec.
// =============================================================================
#pragma once
#include "Skeleton.h"
#include "WheelHands.h"

namespace pm {

struct SeatRig {
    Vec3  hip;                          // world, where the pelvis sits
    Vec3  wheelHub;                     // world, centre of the steering wheel
    Quat  wheelRot = Quat::identity();  // rim frame: local +Z is the axis, out
                                        // of the wheel toward the driver
    float wheelRadius = 0.175f;
    Vec3  pedal[2];                     // world, where the feet rest, 0 = left
    Quat  bodyRot = Quat::identity();   // the car's orientation: the driver
                                        // rolls and pitches with it
    float steerAngle = 0.0f;            // radians the rim is turned, + clockwise:
                                        // to the right, as the driver sees it
    float steerNorm  = 0.0f;            // -1..1, drives where the eyes go
    float throttle = 0.0f, brake = 0.0f;
    Vec3  accel;                        // world m/s^2 of the car, for the sway

    // The rest is for whoever is not a grown driver: a passenger, a child, a
    // chair. The defaults are the driver's seat as it has always been.
    bool  wheel = true;                 // false: nothing to hold, the hands lie
                                        // on the thighs
    float recline = 0.24f;              // how far the backrest leans, radians
    float footPitch = 0.55f;            // toes down on a pedal; 0 = flat floor
    // From the hip joints of a grown person to the front edge of the cushion.
    // Legs that do not reach `pedal` hang over it, or lie on it if the knee
    // does not get that far.
    float edge = 0.36f;
    // The hands have fingers (anim/Hands.h): the rim goes through the palm, where
    // WeaponHold puts a grip, and not along the wrist. Off for a mesh whose hand
    // is one piece.
    bool  grip = false;
    // The body of build(height) has always sat with its elbows rolled inside
    // out; true turns them the right way for it as well. Whoever moves an arm
    // on and off the wheel needs both ends of that to be the same arm.
    bool  elbows = false;
};

// Where the seat, the wheel and the pedals are, in the car's own space. Derived
// from the few chassis numbers that actually decide them, so a low sports car
// and a tall van seat their driver correctly without either one being placed by
// hand - and so the mesh, the pose and any test all read the same source.
struct Cockpit {
    Vec3  hip, wheelHub;
    Vec3  pedal[2];                     // 0 = left foot
    Quat  wheelRot = Quat::identity();  // rim frame, +Z toward the driver
    float wheelRadius = 0.175f;
};
Cockpit cockpitFor(float cgHeight, float groundClearance, float bodyWidth,
                   bool driverOnLeft = true, float cabForward = 0.f);

// A plain chair. `at` is on the floor under the backrest, `rot` faces the way
// the sitter does; the feet go flat on the floor in front, if they get there.
SeatRig chairFor(const HumanRig& rig, const Vec3& at, const Quat& rot,
                 float seatHeight = 0.45f, float seatDepth = 0.42f);

class SeatedPose {
public:
    void init(HumanRig* rig);
    void reset();
    void update(const SeatRig& s, float dt, Pose& pose);

    // Where the palms are: on the rim, turning with it, or on their way round to
    // a new hold (WheelHands). The wheel mesh is turned by the same angle.
    Vec3 gripPoint(const SeatRig& s, bool leftHand) const;
    const WheelHands& hands() const { return m_hands; }
    // The rim in the frame of the wheel, for whoever draws it.
    static Quat rimTurn(float steerAngle) { return Quat::rotZ(steerAngle); }

    // How much of each leg hangs free of the floor, 0..1.
    float dangling(int side) const { return m_hang[side]; }

private:
    HumanRig* m_rig = nullptr;
    float     m_hang[2] = { 0.0f, 0.0f };
    Spring3   m_sway;      // body space: x sideways, z fore and aft
    Spring1   m_headYaw;
    float     m_breathe = 0.0f;
    WheelHands m_hands;
};

} // namespace pm
