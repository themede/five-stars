// arm.h - shoulder girdle, arm and hand bones and their muscles. Owner: the session "anat-arm" (docs/anatomy/PLAN.md, arm.md).
#pragma once
#include "anatomy.h"
#include "../../../src/anim/Hands.h"
namespace anat { namespace arm {
#include "arm_tools.inl"
#include "arm_bones.inl"
#include "arm_hand.inl"
#include "arm_muscles.inl"
#include "arm_flesh.inl"
inline void bones(Body& b) {
    const Size z(b); const Wrist w = wristOf(Hand(z)); const Shape h = humerusShape(z), u = ulnaShape(z, h);
    clavicleShape(b, z).give(b, "clavicle", Layer::Bone, b.rig.clav); scapulaShape(b, z).give(b, "scapula", Layer::Bone, b.rig.clav);
    h.give(b, "humerus", Layer::Bone, b.rig.upperarm); u.give(b, "ulna", Layer::Bone, b.rig.lowerarm); radiusShape(z, h, u, w.all).give(b, "radius", Layer::Bone, b.rig.lowerarm);
    handBones(b, z, w);
}
inline void muscles(Body& b) { armMuscles(b); const Size z(b); armFat(b, z, Hand(z)); }
}} // namespace anat::arm
