// =============================================================================
//  Jump.h - the airborne pose.
//
//  Locomotion derives a standing body from its feet. In the air there is
//  nothing to plant, so the gait has to let go - the same reason the swim
//  solver owns a body that is off the bottom. What this writes is the hop
//  itself: knees tuck on the way up, legs reach for the ground on the way
//  down, arms go out because that is how a body balances a flight it cannot
//  steer with its feet.
//
//  The ballistic point the jumper integrates is the FEET. The pose hangs
//  the rest of the body above that point, so a landing plants where the
//  controller said the feet would be.
// =============================================================================
#pragma once
#include "Skeleton.h"
#include "../game/Jumper.h"

namespace pm {

class JumpPose {
public:
    void init(HumanRig* rig);
    void reset();
    void update(const JumpState& hop, const CharacterState& cs, float dt, Pose& pose);

private:
    HumanRig* m_rig = nullptr;
    Spring1   m_tuck, m_lean, m_arms;
};

} // namespace pm
