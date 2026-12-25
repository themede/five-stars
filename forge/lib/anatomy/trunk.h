// trunk.h - spine, ribs, breastbone, pelvis and the muscles of the trunk. Owner: the session "anat-trunk" (docs/anatomy/PLAN.md).
// What it is made of and where the numbers come from: docs/anatomy/trunk.md.
#pragma once
#include <atomic>
#include <memory>
#include "anatomy.h"
namespace anat { namespace trunk {
#include "trunk_shapes.inl"
#include "trunk_bones.inl"
#include "trunk_muscles.inl"
inline void bones(Body& b) { spineAndRibs(b); pelvis(b); }
inline void muscles(Body& b) { Meat m(b); deepMuscles(m); backMuscles(m); chestAndBelly(m); outerBack(m); hipMuscles(m); }
// What fills chest, belly and the ring of the pelvis: for the skin, which must not have a hollow under it. Not a part of the Body.
inline Field inside(const Body& b) {
    const Hull h{TrunkForm(b.who)}; const float neck = 1.49f, x = b.at("j_hip").x;
    return [h,neck,x](const Vec3& p) { const float up = p.y - neck, bowl = ellipsoid(p - Vec3(0,.935f,-.012f), Vec3(x-.030f,.060f,.052f)); const float side_ = ellipsoid(Vec3(std::fabs(p.x),p.y,p.z) - Vec3(.040f,.935f,-.046f), Vec3(.034f,.050f,.036f));      // the fat beside the end gut, under the great gluteal muscle
        return smin(smin(smax(h.dist(p) + .008f, smax(up, .985f - p.y, .01f), .01f), bowl, .02f), side_, .02f); };
}
}} // namespace anat::trunk
