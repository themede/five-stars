// face.h - what the skull alone does not make: eyeballs, lids, nose cartilage,
// lips, ears, teeth, tongue, fat pads. Owner: the session "anat-face" (docs/anatomy/PLAN.md).
// FIRST SKETCH by the lead session: it only shows how a part is added.
#pragma once
#include "anatomy.h"
namespace anat { namespace face {
// Added after every bone and muscle.
inline void soft(Body& b) {
    const Vec3 c = b.at("eye"); const int s[2] = { b.rig.head, b.rig.head };
    b.pair("eyeball", Layer::Eye, s, [c](const Vec3& p) { return length(p - c) - .012f; }, c - Vec3(.014f,.014f,.014f), c + Vec3(.014f,.014f,.014f));
}
// Openings cut into the finished skin (d: its distance at p): lids, nostrils, mouth, ear canal.
inline float carve(const Body&, const Vec3&, float d) { return d; }
}} // namespace anat::face
