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
    float steerAngle = 0.0f;            // radians the rim is turned
    float steerNorm  = 0.0f;            // -1..1, drives where the eyes go
    float throttle = 0.0f, brake = 0.0f;
    Vec3  accel;                        // world m/s^2 of the car, for the sway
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
                   bool driverOnLeft = true);

class SeatedPose {
public:
    void init(HumanRig* rig);
    void reset();
    void update(const SeatRig& s, float dt, Pose& pose);

    // Where the hands ended up - the same rim points the wheel mesh uses, so
    // they cannot drift apart.
    Vec3 gripPoint(const SeatRig& s, bool leftHand) const;

private:
    HumanRig* m_rig = nullptr;
    Spring3   m_sway;      // body space: x sideways, z fore and aft
    Spring1   m_headYaw;
    float     m_breathe = 0.0f;
};

} // namespace pm
