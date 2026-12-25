// skull.h - skull, jaw, neck bones, face and neck muscles. Owner: the session "anat-skull" (docs/anatomy/PLAN.md).
// FIRST SKETCH by the lead session: it only shows how a part is added.
#pragma once
#include "anatomy.h"
namespace anat { namespace skull {
inline void bones(Body& b) {
    const Vec3 v = b.at("vertex"), i = b.at("inion");
    const Vec3 c(0, v.y - .075f, .004f); b.add("cranium", Layer::Bone, b.rig.head, [c](const Vec3& p) { const Vec3 q = p - c; return (length(Vec3(q.x/.074f, q.y/.075f, q.z/.095f)) - 1)*.074f; }, c - Vec3(.08f,.08f,.10f), c + Vec3(.08f,.08f,.10f)); (void)i;
}
inline void muscles(Body& b) {
    const int s[2] = { b.rig.neck, b.rig.neck };
    addStrand(b, "sternocleidomastoid", Layer::Muscle, s, belly({b.at("sc_joint"), lerp(b.at("sc_joint"), b.at("mastoid"), .5f) + Vec3(.008f,0,.006f), b.at("mastoid")}, .015f, .008f));
}
}} // namespace anat::skull
