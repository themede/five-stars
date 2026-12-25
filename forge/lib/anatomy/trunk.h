// trunk.h - spine, ribs, breastbone, pelvis and the muscles of the trunk. Owner: the session "anat-trunk" (docs/anatomy/PLAN.md).
// What it is made of and where the numbers come from: docs/anatomy/trunk.md.
#pragma once
#include <memory>
#include "anatomy.h"
namespace anat { namespace trunk {
#include "trunk_shapes.inl"
#include "trunk_bones.inl"
#include "trunk_muscles.inl"
inline void bones(Body& b) { spineAndRibs(b); pelvis(b); }
inline void muscles(Body& b) { Meat m(b); deepMuscles(m); backMuscles(m); chestAndBelly(m); outerBack(m); hipMuscles(m); }
}} // namespace anat::trunk
