// arm.h - shoulder girdle, arm and hand bones and their muscles. Owner: the session "anat-arm" (docs/anatomy/PLAN.md).
// FIRST SKETCH by the lead session: it only shows how a part is added.
#pragma once
#include "anatomy.h"
namespace anat { namespace arm {
inline void bones(Body& b) {
    addStrand(b, "humerus", Layer::Bone, b.rig.upperarm, Strand({{b.at("j_shoulder"),.022f,.022f},{b.at("j_shoulder")-Vec3(0,.05f,0),.012f,.012f},{b.at("j_elbow")+Vec3(0,.05f,0),.011f,.010f},{b.at("j_elbow"),.028f,.010f}}));
}
inline void muscles(Body& b) {
    addStrand(b, "biceps", Layer::Muscle, b.rig.lowerarm, belly({b.at("coracoid"), Vec3(.175f,1.33f,.030f), Vec3(.175f,1.24f,.030f), b.at("j_elbow")+Vec3(0,-.03f,.010f)}, .022f*(1 + .15f*b.who.tense[kUpperArmMuscles]), .020f*(1 + .25f*b.who.tense[kUpperArmMuscles]), .55f));
}
}} // namespace anat::arm
