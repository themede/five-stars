// leg.h - leg and foot bones and their muscles. Owner: the session "anat-leg" (docs/anatomy/PLAN.md).
// FIRST SKETCH by the lead session: it only shows how a part is added.
#pragma once
#include "anatomy.h"
namespace anat { namespace leg {
inline void bones(Body& b) {
    addStrand(b, "femur", Layer::Bone, b.rig.thigh, Strand({{b.at("trochanter"),.017f,.017f},{b.at("trochanter")+Vec3(-.03f,-.10f,.012f),.014f,.014f},{b.at("j_knee")+Vec3(0,.08f,.004f),.016f,.014f},{b.at("j_knee"),.038f,.026f}}));
}
inline void muscles(Body& b) {
    addStrand(b, "rectus_femoris", Layer::Muscle, b.rig.calf, belly({b.at("asis")-Vec3(0,.03f,.012f), Vec3(.105f,.78f,.058f), Vec3(.098f,.65f,.056f), b.at("patella")}, .030f, .018f, .45f));
}
}} // namespace anat::leg
