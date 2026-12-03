// =============================================================================
//  AnimalLocators.h - locator table for a four-legged (or winged) rig.
//
//  Plants / look / COM live on the AnimalRig as locator bones. The query
//  layer is the shared LocatorSet (bindAnimal). This file is the name list
//  and a one-line bind so wildlife does not have to know the human API.
// =============================================================================
#pragma once
#include "Locator.h"
#include "AnimalRig.h"

namespace pm {

const char* const kAnimalPlantName[4] = { "plant_fl", "plant_fr", "plant_hl", "plant_hr" };
const char* const kAnimalLookName     = "look";
const char* const kAnimalComName      = "com";
const char* const kAnimalWingtipL     = "wingtip_l";
const char* const kAnimalWingtipR     = "wingtip_r";

inline void bindAnimalLocators(LocatorSet& set, const AnimalRig& rig) {
    set.bindAnimal(rig);
}
inline void evaluateAnimalLocators(LocatorSet& set, const Pose& pose) {
    set.evaluate(pose);
}

} // namespace pm
