// =============================================================================
//  Retarget.h - marry a foreign skeleton to the engine human rig.
//
//  Two paths, because two kinds of asset will show up:
//
//    1. A mesh authored on THIS rig (our 26 names, our bind pose). Remap any
//       Mixamo/Unreal aliases onto the deform indices and skin it with the
//       ordinary Pose::skinningMatrices palette. Clothes, hair, a new body.
//
//    2. A mesh that brought its own rest pose (CesiumMan, a marketplace
//       character). Keep its inverse-bind matrices and copy our animation
//       *rotations* onto the joints we can name. Positions stay the foreign
//       bind so the mesh does not explode. That is how `-person` walks.
//
//  Gameplay never sees the difference: it still writes a HumanRig pose.
// =============================================================================
#pragma once
#include "BoneMap.h"
#include <string>
#include <vector>

namespace pm {

struct ForeignJoint {
    std::string name;
    int   parent = -1;
    Mat4  bindWorld = Mat4::identity();
    Mat4  bindLocal = Mat4::identity();
    Mat4  inverseBind = Mat4::identity();
};

struct ForeignSkeleton {
    std::vector<ForeignJoint> joints;
};

BoneRemap mapForeignToHuman(const ForeignSkeleton& src, const HumanRig& dst);

// Build a foreign view of the engine rig itself - used to prove that a bind
// pose retargeted onto "itself" produces identity skinning matrices.
ForeignSkeleton foreignFromHuman(const HumanRig& rig);

// Apply the same affine the vertices got (scale about a point, then place).
void transformForeignSkeleton(ForeignSkeleton& sk, const Mat4& xform);

// Skinning palette for a foreign mesh, driven by an engine pose.
// Mapped joints take our world rotation (our bind is identity) composed onto
// their own bind rotation; unmapped joints keep bind-local rotation. Bind
// translations are kept, so the imported proportions stay put.
void foreignSkinningMatrices(const HumanRig& src, const Pose& srcPose,
                             const ForeignSkeleton& dst, const BoneRemap& map,
                             std::vector<Mat4>& out);

// Name-map plus a sanity check: enough of a human (spine + a limb pair) so a
// later mesh can be bound without rewriting locomotion.
bool retargetToRig(const ForeignSkeleton& src, const HumanRig& dst, BoneRemap& map);

} // namespace pm
