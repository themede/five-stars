// =============================================================================
//  Collide.h - where two shapes touch.
//
//  Every pair of shapes the physics world has, as contact points: a point on
//  each surface and the normal between them. The rigid solver (Rigid.cpp)
//  asks for body against body and body against the static world; the
//  answers are the same whichever side asks.
//
//  The shapes: a box (turned any way), a capsule (a segment with a radius -
//  a sphere is a capsule of zero length), a triangle (what the forge bakes
//  for anything that is not a box; thickness 0 means one sided) and a convex
//  hull (Hull.h). ConvexShape is any of them, for callers that do not care.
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
//
//  Nothing here knows where the world's origin is. A float a kilometre out is
//  good to 0.06 mm, so callers give the shapes about a point near them (the
//  body's own centre) and get the contacts back about the same point.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

struct Hull;

// A point in double precision, for the few sums that need it.
struct Vec3d {
    double x = 0, y = 0, z = 0;
    Vec3d() = default;
    Vec3d(double X, double Y, double Z) : x(X), y(Y), z(Z) {}
    explicit Vec3d(const Vec3& v) : x(v.x), y(v.y), z(v.z) {}
    Vec3d operator+(const Vec3d& o) const { return Vec3d(x + o.x, y + o.y, z + o.z); }
    Vec3d operator-(const Vec3d& o) const { return Vec3d(x - o.x, y - o.y, z - o.z); }
    Vec3d operator*(double s) const { return Vec3d(x * s, y * s, z * s); }
    Vec3 f() const { return Vec3((float)x, (float)y, (float)z); }
};
inline double dot(const Vec3d& a, const Vec3d& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3d cross(const Vec3d& a, const Vec3d& b) {
    return Vec3d(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline double length(const Vec3d& a) { return std::sqrt(dot(a, a)); }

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
//
// `inner`: bit k set = the edge t[k] - t[k + 1] is not an edge of anything,
// the surface goes on across it, flat or rising (StaticWorld works it out for
// a mesh). Such an edge has no side to bump into: without the bits a box slid
// over a floor of triangles trips on every seam.
int collideBoxTri(const BoxPose& A, const Vec3* t, float thickness, float margin, Vec3& n, Vec3* pa,
                  Vec3* pb, unsigned inner = 0);

// Capsule A against triangle B, the same rules. A normal per point, at most 3.
int collideCapsuleTri(const Vec3& a0, const Vec3& a1, float r, const Vec3* t, float thickness,
                      float margin, Vec3* n, Vec3* pa, Vec3* pb, unsigned inner = 0);

// ------------------------------------------------------------- hulls ----
struct HullPose {
    const Hull* h = nullptr;
    Vec3 c;           // where its corners' origin is
    Vec3 ax[3];       // its axes, unit
};
HullPose hullPose(const Hull& h, const Vec3& c, const Quat& q);

// Hull A against hull B, box B, triangle B: one normal, at most 4 points.
int collideHullHull(const HullPose& A, const HullPose& B, float margin, Vec3& n, Vec3* pa, Vec3* pb);
int collideHullBox(const HullPose& A, const BoxPose& B, float margin, Vec3& n, Vec3* pa, Vec3* pb);
int collideHullTri(const HullPose& A, const Vec3* t, float thickness, float margin, Vec3& n, Vec3* pa,
                   Vec3* pb, unsigned inner = 0);
// Capsule A against hull B: a normal per point, at most 3.
int collideCapsuleHull(const Vec3& a0, const Vec3& a1, float r, const HullPose& B, float margin,
                       Vec3* n, Vec3* pa, Vec3* pb);

// The four points of a flat patch that hold it up best, the same four every
// step while it rests: points in one plane with normal L, how deep each is.
// Which they are goes in `pick`; returns how many.
int pickFour(const Vec3* p, const float* depth, int n, const Vec3& L, int* pick);
// The same, twins dropped, both arrays compacted to them.
int keepFourSteady(Vec3* p, float* depth, int n, const Vec3& L);

// ------------------------------------------------- any of the shapes ----
struct ConvexShape {
    enum Kind { Round, Box, Hull, Tri } kind = Round;
    Vec3     a0, a1;              // Round: the ends of its axis
    float    r = 0.0f;            // Round: radius; Tri: thickness
    BoxPose  box;
    HullPose hull;
    Vec3     t[3];
    unsigned inner = 0;           // Tri: edges the surface goes on across
    Vec3     centre() const;
    // Half the size of its bounds and their middle.
    void     bounds(Vec3& lo, Vec3& hi) const;
};

// Any two of them, a normal per point, at most 4 points. Two triangles do not
// meet (neither moves).
int collide(const ConvexShape& A, const ConvexShape& B, float margin, Vec3* n, Vec3* pa, Vec3* pb);

// How far apart they are: 0 if they touch or overlap. With the closest points
// and the direction from B to A when they are apart.
float distanceBetween(const ConvexShape& A, const ConvexShape& B, Vec3& pa, Vec3& pb, Vec3& n);

// A moves by d without turning. True if it meets B on the way: the share of d
// it gets to (0..1), the normal out of B and the point where they touch. A
// shape that starts in touch and slides or moves away does not meet it; one
// that starts inside meets it at 0. A one-sided triangle is met from its front
// only.
bool sweep(const ConvexShape& A, const ConvexShape& B, const Vec3& d, float& t, Vec3& n, Vec3& at);

// A straight line from `from`, all of `way` long, against B: true if it comes
// in, with the share of the way (0..1) and the normal there. One that starts
// inside comes in at 0, `inside` set and the normal back along the way. The
// same rule for one-sided triangles; between two that share an edge there is
// no crack to slip through.
bool castRay(const ConvexShape& B, const Vec3& from, const Vec3& way, float& t, Vec3& n, bool& inside);

} // namespace pm
