// =============================================================================
//  Hull.h - convex hulls, and bodies made of several convex pieces.
//
//  A shard of glass, half a brick, a splintered board are none of them boxes.
//  Each is the convex hull of its corners: flat faces, straight edges, at most
//  32 corners. It is built once, when the thing is made or breaks, and shared
//  by every body that has that shape.
//
//  A table is not convex, but its top and its four legs are: a body carries a
//  list of convex pieces, each where it sits, and is one rigid thing with one
//  mass, one centre and one inertia worked out from all of them.
//
//  makeBody() turns the shapes a prop is described with (PropDef.h) into such
//  a body. One plain ball, capsule or box stays the plain body it always was;
//  anything else gets the list.
//
//  A body's own axes are its principal axes about its centre of mass, because
//  that is where the solver needs them; the axes the thing was modelled in are
//  RigidBody::modelAt / modelQ, and placeModel() / modelPos() / modelRot() go
//  between the two. Draw a prop's mesh at modelPos(), modelRot().
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "../core/Math.h"
#include "PropDef.h"
#include "Rigid.h"

namespace pm {

struct Hull {
    static const int kMaxVerts = 32;
    static const int kMaxFaces = 2 * kMaxVerts - 4;
    static const int kMaxEdges = 3 * kMaxVerts - 6;

    // A flat face: its plane (dot(p, n) <= d inside) and its corners, in
    // order round it, counter-clockwise about n: loop[first .. first + count).
    struct Face { Vec3 n; float d = 0.0f; uint16_t first = 0, count = 0; };
    // An edge between corners a and b, and the two faces that meet in it.
    struct Edge { uint8_t a = 0, b = 0, f0 = 0, f1 = 0; };

    std::vector<Vec3>    verts;             // about the centre of mass
    std::vector<Face>    faces;
    std::vector<uint8_t> loop;
    std::vector<Edge>    edges;
    Vec3  com;                              // where that centre is, in the axes of the points given
    float volume = 0.0f;                    // m^3
    float cov[6] = { 0, 0, 0, 0, 0, 0 };    // second moments per unit volume about the centre: xx yy zz xy xz yz
    Vec3  lo, hi;                           // bounds of verts
    float radius = 0.0f;                    // the farthest corner
    float thin = 0.0f;                      // half its smallest width across a face
    // The corners and the faces' normals once more, by coordinate: what a
    // compiler can turn and measure four at a time.
    float vs[3][kMaxVerts] = {};
    float ns[3][kMaxFaces] = {};
};

// The hull of n points. At most maxVerts corners: past that the ones that
// stick out least are left off, so the hull is never bigger than the points.
// False if they have no volume (fewer than four, or all in one plane).
bool buildHull(const Vec3* pts, int n, Hull& out, int maxVerts = Hull::kMaxVerts);
// The same, shared, for RigidShape::hull. Null if it cannot be built.
std::shared_ptr<const Hull> makeHull(const std::vector<Vec3>& pts);

// ---------------------------------------------------- a body from shapes ---
// One shape going into a body: what it is made of, what it weighs (0 = its
// volume times the material's density), and whose it is: `piece` comes back in
// contacts and queries (RigidShape::piece).
struct ShapeIn {
    const PropShape* shape = nullptr;
    PhysMat material = PhysMat::Default;
    float   mass = 0.0f;
    int     piece = -1;
};

// The body those shapes make, its model axes at pos / rot, at rest. Not yet in
// a RigidSet: set its layers, speed and so on, then addBody(). False, and an
// empty body, if no shape has any volume.
bool makeBody(const ShapeIn* in, int n, const Vec3& pos, const Quat& rot, RigidBody& out);

// One piece of a prop, or several still joined (indices into def.pieces), as
// one body. A piece's mass, when given, is shared among its shapes by volume.
bool makeBody(const PropPiece& piece, const Vec3& pos, const Quat& rot, RigidBody& out);
bool makeBody(const PropDef& def, const int* pieces, int n, const Vec3& pos, const Quat& rot, RigidBody& out);
bool makeBody(const PropDef& def, const Vec3& pos, const Quat& rot, RigidBody& out);   // all of them

// Principal moments and axes of a symmetric tensor (xx yy zz xy xz yz):
// rotate(axes, (1,0,0)) is the axis of moments.x. Already diagonal: axes stay
// the identity, so a box keeps its own.
void principalAxes(const float m[6], Vec3& moments, Quat& axes);

} // namespace pm
