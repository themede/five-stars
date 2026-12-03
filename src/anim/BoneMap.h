// =============================================================================
//  BoneMap.h - stable human bone names and the aliases a DCC file arrives with.
//
//  Gameplay talks to pelvis / hand_r / socket_weapon_r. Mixamo talks to
//  mixamorig:RightHand, Unreal to hand_r, CesiumMan to Skeleton_arm_joint_R__3_.
//  This is the dictionary that lets a mesh be bound once and then forgotten
//  about when the next export uses a different naming scheme.
// =============================================================================
#pragma once
#include "Skeleton.h"
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

// Lowercase, separators folded to '_', common prefixes stripped. The thing an
// alias table actually keys on.
std::string normalizeBoneName(const char* raw);

// Engine deform name for an imported joint, or null if we do not know it.
// Sockets and locators are not deform joints and are never returned here.
const char* engineBoneName(const char* importedName);

// Index into `rig.skel` of the matching DEFORM bone, or -1.
int findEngineBone(const HumanRig& rig, const char* importedName);

struct BoneRemap {
    std::vector<int> srcToDst;   // imported joint -> engine deform index, -1 = none
    int mapped = 0;
    int unmapped = 0;
};

BoneRemap mapJointsToHuman(const std::vector<std::string>& jointNames, const HumanRig& rig);

// Rewrite one vertex's four influences onto the engine palette. Weight on an
// unmapped joint walks up `srcParent` until it finds a mapped ancestor, then
// falls back to `fallback` (usually pelvis).
void remapJointWeights(uint8_t bone[4], uint8_t weight[4],
                       const BoneRemap& map, const int* srcParent, int fallback);

} // namespace pm
