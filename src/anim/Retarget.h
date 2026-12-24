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
//
//  And a third, between two of our own rigs: transferPose() takes a pose from
//  one person and puts it on another, an adult's on a child or back.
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

// ---------------------------------------------------------------------------
//  One person's pose on another person.
//
//  Every bone keeps its rotation; that alone is the pose, as long as the two
//  have the same proportions. A child's do not match an adult's, so three
//  things are then put right, each by as little as it takes:
//
//    hips    as high over the ankles as the legs are long, so the knees stay
//            as bent as they were; and never with the body in the floor;
//    feet    each sole at its own height over the floor (0 stays 0) and as far
//            from the root as the legs are long; it keeps its slant;
//    hands   a palm on a hip, a knee, an ear or the other hand is on the same
//            place of the same part of the new body, as deep in the skin as it
//            was, and a hand on the floor is on the floor. One far from
//            everything just goes where the arm takes it.
//
//  Steps come out as long as the legs are, so a walk that goes through here
//  covers less ground: move the root by `to.legReach / from.legReach` of the
//  way it went, or the feet slide.
//
//  Only the local transforms of `src` are read; `dst` comes out with its world
//  transforms done. The two may be the same object. Nothing is allocated once
//  `dst` has been init'ed on a human rig. It is the same function at every
//  frame, so a moving animation goes through it without steps of its own.
// ---------------------------------------------------------------------------
struct PoseTransfer {
    float groundY = 0.0f;          // the floor both stand on
    bool  hands = true;            // false = leave the arms to their rotations
    // false: another person in this pose, with steps as long as their legs.
    // true:  the same person, changed. A foot that stands stays on its spot in
    //        the world and the body grows out of it; one who lies or crawls stays
    //        on the floor. Feet too far apart for shorter legs come closer.
    bool  holdFeet = false;
    // With holdFeet: something else carries the hips (a seat, a saddle, a rope),
    // and they stay where they are. A pose alone cannot tell.
    bool  seated = false;
};

void transferPose(const HumanRig& from, const Pose& src, const HumanRig& to, Pose& dst,
                  const PoseTransfer& how = PoseTransfer());

// How surely a foot of this pose stands on the floor: 1 = its sole is on it,
// 0 = a few centimetres (at adult size) over it.
float footPlanted(const HumanRig& rig, const Pose& pose, int side, float groundY);

// The lowest point of a sole (heel, middle, ball), metres in the world.
float soleHeight(const HumanRig& rig, const Pose& pose, int side);

} // namespace pm
