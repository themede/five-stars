// skin.h - fat and skin over the finished Body, and the mesh the game wears.
// Owner: the session "anat-skin" (docs/anatomy/PLAN.md). FIRST SKETCH by the lead.
#pragma once
#include "anatomy.h"
#include "face.h"
namespace anat { namespace skin {
// Metres of fat over a point: a constant for now.
inline float fatOver(const Body& b, const Vec3&) { return lerpf(.003f, .016f, b.who.shape.fat) + (b.who.female ? .002f : 0); }
// `b` must outlive the field.
inline Field surface(const Body& b) {
    Field u = unite(b, [](const Part& q) { return q.layer != Layer::Tooth && q.layer != Layer::Eye; }, .012f);
    return [u, &b](const Vec3& p) { return face::carve(b, p, u(p) - fatOver(b, p)); };
}
}} // namespace anat::skin
