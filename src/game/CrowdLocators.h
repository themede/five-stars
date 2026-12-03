// =============================================================================
//  CrowdLocators.h - thin wrapper: crowd NPCs share the human LocatorSet.
//
//  bindHuman() already publishes plant_l / plant_r / look / com / sit / grasp
//  plus every socket_* on the actor's own HumanRig. Do not duplicate that
//  table; just bind the actor and evaluate their pose.
// =============================================================================
#pragma once
#include "../anim/Locator.h"

namespace pm {

inline void fillCrowdLocators(LocatorSet& set, const HumanRig& rig) {
    set.bindHuman(rig);
}
inline void evaluateCrowdLocators(LocatorSet& set, const Pose& pose) {
    set.evaluate(pose);
}

} // namespace pm
