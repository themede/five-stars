// =============================================================================
//  Collide.h - where two shapes touch.
//
//  Every pair of shapes the physics world has, as contact points: a point on
//  each surface and the normal between them. The rigid solver (Rigid.cpp)
//  asks for body against body and body against the static world; the
//  answers are the same whichever side asks.
//
//  The shapes: a box (turned any way), a capsule (a segment with a radius -
//  a sphere is a capsule of zero length) and a triangle (what the forge bakes
//  for anything that is not a box; thickness 0 means one sided).
//
//  Conventions, the same in every function:
//    * A is the first shape, B the second;
//    * the normal points from B into A (the way A has to go to get out);
//    * pa[i] is on A's surface, pb[i] on B's, and dot(pa - pb, n) is the
//      separation: negative when they overlap;
//    * nothing farther apart than `margin` is reported, so a contact found
//      once per outer step still holds for the sub steps after it;
//    * a patch is at most four points, spread as wide as it is.
//
//  Why not corner samples: a box against a post tested by its corners passes
//  through the post face first, and a capsule tested as three spheres sinks
//  4 cm onto an edge between two of them. Each pair here is solved for what
//  it is.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

struct BoxPose {
    Vec3  c;          // centre
    Vec3  ax[3];      // axes, unit
    float h[3];       // half sizes along them
};
BoxPose boxPose(const Vec3& c, const Quat& q, const Vec3& half);

// Closest points between segments [p1,q1] and [p2,q2].
void segSeg(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2, Vec3& c1, Vec3& c2);

// Box A against box B: one normal for the patch. At most 4 points.
int collideBoxBox(const BoxPose& A, const BoxPose& B, float margin, Vec3& n, Vec3* pa, Vec3* pb);

// Capsule A (segment a0-a1, radius r) against box B: a normal per point.
// At most 3 points: both ends of a capsule lying on a face, and the middle of
// one lying across an edge.
int collideCapsuleBox(const Vec3& a0, const Vec3& a1, float r, const BoxPose& B, float margin,
                      Vec3* n, Vec3* pa, Vec3* pb);

// Capsule A against capsule B. Two points when they lie side by side, else
// one. A normal per point.
int collideCapsuleCapsule(const Vec3& a0, const Vec3& a1, float ra, const Vec3& b0, const Vec3& b1,
                          float rb, float margin, Vec3* n, Vec3* pa, Vec3* pb);

// Box A against triangle B (t[0..2]). thickness 0: one sided - only the side
// the winding (t1 - t0) x (t2 - t0) faces is solid, and a box that has come
// through by less than a hand's depth is pushed back out the front.
// One normal for the patch, at most 4 points.
int collideBoxTri(const BoxPose& A, const Vec3* t, float thickness, float margin, Vec3& n, Vec3* pa,
                  Vec3* pb);

// Capsule A against triangle B, the same rules. A normal per point, at most 3.
int collideCapsuleTri(const Vec3& a0, const Vec3& a1, float r, const Vec3* t, float thickness,
                      float margin, Vec3* n, Vec3* pa, Vec3* pb);

} // namespace pm
