// =============================================================================
//  DriveCamera.h - what a car does to whoever watches it: the lens behind it,
//  the head at its wheel, and the pad in the hands.
//
//  All of it is read off the car's own motion - the speed it gained, the way it
//  goes, the knock of a kerb through its body - so there is nothing to trigger
//  and nothing that shakes on its own. It touches the picture only: the car does
//  not know it is there.
//
//    chase   the car runs ahead of the lens on the gas and comes back on the
//            brake; the view swings into the corner and, in a slide, to where the
//            car is going; it rolls a degree with the side force
//    head    the driver's: back on the gas, forward on the brake, out of the
//            corner by the force and round into it by the eyes
//    both    a knock from under the wheels, a tremble with speed and a rough road
// =============================================================================
#pragma once
#include "Character.h"
#include "../vehicle/Chassis.h"

namespace pm {

class DriveCamera {
public:
    // Once a frame, after the car has moved.
    void update(float dt, const Vehicle& car);
    void reset() { *this = DriveCamera(); }

    // What the camera on the arm is to follow, given CarPlay::cameraState().
    CharacterState follow(CharacterState cs) const;

    // For ThirdPersonCamera::nudge(), in the lens' own axes: right, up, ahead.
    struct Shake { Vec3 by; float yaw = 0, pitch = 0, roll = 0; };
    Shake chase() const;
    // The driver's head. `by` is in the car's axes here: add it to the eye point
    // before turning it with the car. The angles are for nudge() again.
    Shake head() const;

    // 0..1 for the two motors of a pad: the heavy one takes knocks, the light one
    // tyres that slide and brakes that pump.
    float rumbleLow() const { return m_low; }
    float rumbleHigh() const { return m_high; }

private:
    Vec3  m_was;                     // the velocity a frame ago
    Vec3  m_accel;                   // smoothed, the car's axes, m/s^2
    float m_yaw = 0.0f, m_yawRate = 0.0f;
    float m_slide = 0.0f;            // which way it goes from where it points, rad
    float m_speed = 0.0f;
    Spring1 m_back, m_side, m_headBack, m_headSide, m_look, m_roll;
    float m_bounce = 0.0f, m_bounceV = 0.0f;   // the knock, m
    float m_rough = 0.0f;            // 0..1, what the wheels are going over
    float m_squash[8] = {};          // the springs a frame ago, m
    float m_time = 0.0f;
    float m_low = 0.0f, m_high = 0.0f;
    bool  m_on = false;
};

} // namespace pm
