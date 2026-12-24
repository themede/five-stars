// =============================================================================
//  Query.h - questions about where things are: what does this line hit, how far
//  can this shape go, what is inside this volume. Of what stands still and of
//  what moves, in one answer.
//
//  The moving bodies are looked up in a tree of their bounds, which refresh()
//  builds: once a frame, after the physics step. Between that and the next
//  one any number of threads may ask at once; nothing here takes memory or
//  keeps anything while it answers. What is tested against is the body as it
//  is now, but found by where it was at refresh(): one added or carried off
//  since is not found, one taken out since is left out.
//
//  The ground is a height field, and boxes and hulls meet it with their
//  corners, as they do in the solver: a ridge sharper than the shape is long
//  can stand inside it unseen.
//
//  Soft bodies (car shells, tyres) are not in it. A car's rigid parts are.
//
//      PhysQuery q;                       // one for the world, kept
//      q.refresh(world.statics(), world.rigids());
//      QueryHit h;
//      QueryFilter f;
//      f.ignoreGroup = shooter;           // the ragdoll that holds the gun
//      if (q.ray(eye, eye + look * 200.0f, f, h)) ...
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "Collide.h"
#include "Rigid.h"
#include "Static.h"

namespace pm {

struct QueryFilter {
    uint32_t layers = 0xFFFFFFFFu;          // bodies on any of these (RigidBody::layer)
    int  ignoreBody = -1;
    int  ignoreGroup = -1;                  // all of a jointed set: a ragdoll, a chain
    bool bodies = true, statics = true, ground = true;
};

struct QueryHit {
    float   t = 1.0f;                       // the share of the way, 0..1
    Vec3    point;                          // on the skin of what was hit
    Vec3    normal = Vec3(0, 1, 0);         // out of it
    float   depth = 0.0f;                   // m, of an overlap: how far in
    int     body = -1;                      // which body, or
    int     shape = -2;                     // which static shape, -1 the ground
    int     piece = -1;                     // of the body: RigidShape::piece
    uint8_t material = 0;                   // PhysMat of that piece or shape
    bool    inside = false;                 // it began inside: t is 0, the normal is back along the way
};

class PhysQuery {
public:
    void refresh(const StaticWorld& world, const RigidSet& rigids);

    // The first thing on the way from one point to the other.
    bool ray(const Vec3& from, const Vec3& to, const QueryFilter& f, QueryHit& hit) const;
    // Everything on it, nearest first, a body once: the `max` nearest.
    int  rayAll(const Vec3& from, const Vec3& to, const QueryFilter& f, QueryHit* hits, int max) const;

    // A shape moved by `way` without turning, as far as it gets. The shape is
    // given about `at`. One that starts in touch may slide along or leave; one
    // that starts inside something is told so, at t = 0.
    bool sweep(const ConvexShape& s, const Vec3& at, const Vec3& way, const QueryFilter& f, QueryHit& hit) const;
    // What it overlaps where it is: every body once, by its deepest piece, and
    // every static shape. How many were written, at most `max`.
    int  overlap(const ConvexShape& s, const Vec3& at, const QueryFilter& f, QueryHit* hits, int max) const;

    // Shapes to ask with.
    static ConvexShape ball(float r);
    static ConvexShape capsule(const Vec3& a, const Vec3& b, float r);   // the ends about the middle
    static ConvexShape box(const Vec3& half, const Quat& q = Quat::identity());

private:
    struct Node {
        Vec3 lo, hi;
        int  left = -1, right = -1;
        int  first = 0, count = 0;          // of a leaf, into m_order
    };
    struct Item { Vec3 lo, hi; int body; };
    struct Ask;
    int  build(int first, int count);
    template <class F> void bodiesAlong(const Vec3& from, const Vec3& way, const Vec3& half, float& upto, F f) const;
    int  cast(Ask& a) const;

    const StaticWorld* m_static = nullptr;
    const RigidSet*    m_rigid = nullptr;
    std::vector<Item>  m_items;
    std::vector<Node>  m_nodes;
};

} // namespace pm
