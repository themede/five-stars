// leg.h - leg and foot: bones and muscles. Owner: the session "anat-leg".
// What is built, where the numbers come from, what is left: docs/anatomy/leg.md.
//
//   leg_shape.inl   tools: Form (blended solids), Rope (muscle or shaft along a
//                   curve), Rings (star-shaped sections up a limb), Flesh (muscles
//                   that share the room between them without holes or overlaps)
//   leg_bones.inl   femur, kneecap, tibia, fibula
//   leg_foot.inl    the 26 bones of the foot
//   leg_flesh.inl   muscles and tendons of thigh, calf and foot
//
// Lengths in the .inl files are millimetres, x outwards, y up, z forwards.
#pragma once
#include <array>
#include <set>
#include "anatomy.h"
namespace anat { namespace leg {
#include "leg_shape.inl"
#include "leg_who.inl"
#include "leg_bones.inl"
#include "leg_foot.inl"
#include "leg_flesh.inl"
inline void bones(Body& b) { longBones(b); footBones(b); }
inline void muscles(Body& b) { flesh(b); }
}} // namespace anat::leg
