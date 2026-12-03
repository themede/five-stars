// =============================================================================
//  Swim.h - the swimming pose.
//
//  Locomotion derives a standing body from its feet, and Seated pins a pelvis
//  to a chair. A swimming body has neither: nothing is in contact with anything,
//  so the pose is built the other way round - the water engine says where the
//  body's centre is and how it is lying, and every limb hangs off that.
//
//  The one idea worth knowing before reading the code: the pose is built in the
//  UPRIGHT bind frame and laid flat afterwards, by the root. In that frame
//
//        local +Y  = along the spine  = FORWARD once the body is prone
//        local +Z  = out of the chest = DOWN, towards the sea bed
//
//  which is why a front crawl here reads as "the arm reaches over the head and
//  pulls down past the hip" - literally what it is, once you are lying down.
//
//  The stroke is driven by the phase the swimmer hands over, and that phase is
//  driven by DISTANCE, exactly like the walk cycle: the arms turn over faster
//  because the body is moving faster, never because a timer was told to speed up.
// =============================================================================
#pragma once
#include "Skeleton.h"
#include "../game/Swimmer.h"

namespace pm {

class SwimPose {
public:
    void init(HumanRig* rig);
    void reset();
    void update(const SwimState& s, float dt, Pose& pose);

    // Where the hands ended up, for anything that wants to throw water about.
    Vec3 handPoint(int side) const { return m_hand[side]; }

private:
    HumanRig* m_rig = nullptr;
    Vec3      m_hand[2];
    Spring1   m_headYaw, m_headPitch;
    float     m_time = 0.0f;
};

} // namespace pm
