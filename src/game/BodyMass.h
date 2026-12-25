// =============================================================================
//  BodyMass.h - where the kilograms of one particular person are.
//
//  Falls, blows, bumps, seats and springs ask how heavy a part is and where the
//  middle of the weight lies. A stout man has it in front and in the belly, a
//  bodybuilder in the chest and the shoulders, an old man's legs are light.
//
//      BodyMass m = bodyMassOf(fit);                 // from the state of Fitness.h
//      BodyMass m = bodyMassOf(spec, shape);         // from a picture: another player, an NPC
//      m.kg[(int)Part::ThighL];  m.share[...];       // the sixteen parts of body/BodyTypes.h
//      m.com;                                        // standing, the feet at the origin, facing +Z
//
//  Muscle lies where its group lies, fat where this person puts it, bone and
//  organs as in the measured table (de Leva 1996). Checked against that table
//  and against the volume of the finished skin: docs/anatomy/fitness.md.
//  Plain functions, nothing kept: ask when the body changed, not every frame.
//  Units: kilograms, metres.
// =============================================================================
#pragma once
#include "Fitness.h"

namespace pm {

constexpr int kMassParts = 16;               // the order of enum class Part: pelvis, belly, chest, head, then
                                             // upper arm, forearm, hand, thigh, shin, foot, left and right
struct BodyMass {
    float total = 0;                         // as massOf()
    float kg[kMassParts] = {};
    float share[kMassParts] = {};            // of the total; the sum is 1. Takes the place of partMassShare()
    Vec3  centre[kMassParts];                // of each part, standing in the bind pose
    Vec3  com;                               // of all; z > 0 in front of the ankles' plane through the hips
    float thick[kMassParts] = {};            // half thickness of a round part of that weight and length: for shapes that touch
};
BodyMass bodyMassOf(const FitBody& b, const BodyPlan& plan);
BodyMass bodyMassOf(const FitBody& b, const BodySpec& who);      // makes the plan first
BodyMass bodyMassOf(const BodySpec& who, const FigureShape& shape);

} // namespace pm
