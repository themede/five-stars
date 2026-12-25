// trunk.h - spine, ribs, breastbone, pelvis and the muscles of the trunk. Owner: the session "anat-trunk" (docs/anatomy/PLAN.md).
// FIRST SKETCH by the lead session: it only shows how a part is added.
#pragma once
#include "anatomy.h"
namespace anat { namespace trunk {
inline void bones(Body& b) {
    const Vec3 a = b.at("c7") + Vec3(0,0,.035f), c = b.at("l4") + Vec3(0,0,.035f);
    addStrand(b, "spine", Layer::Bone, b.rig.spine2, Strand({{a,.012f,.012f},{Vec3(0,1.38f,-.050f),.015f,.015f},{Vec3(0,1.20f,-.030f),.020f,.018f},{c,.024f,.020f}}));
}
inline void muscles(Body& b) {
    const int s[2] = { b.rig.spine1, b.rig.spine1 };
    addStrand(b, "rectus_abdominis", Layer::Muscle, s, belly({b.at("pubis"), Vec3(.034f,1.08f,.098f), Vec3(.042f,1.25f,.100f)}, .032f, .009f, .6f));
}
}} // namespace anat::trunk
