// =============================================================================
//  Static.h - the part of the world that does not move.
//
//  Everything the physics world can lean on but never push: houses, kerbs,
//  walls, posts, the ground. It is a flat list of simple shapes, sorted into
//  square CELLS of the map (64 m by default), each cell with its own tree of
//  bounding boxes. A cell is built once, when it is loaded, and rebuilt alone
//  when something in it changes; streaming a block in or out touches only
//  its own cell. A moving thing asks it two questions:
//
//    1. which shapes are near this box?            (once per outer step)
//    2. how far is this sphere inside that shape?  (every sub step, cheap)
//
//  The split is what makes the sub steps affordable: the tree walk happens at
//  240 Hz with a margin wide enough for the whole step, and the 1920 Hz inner
//  loop only ever touches the handful of shapes that walk returned.
//
//  Shapes are the ones a city is made of. An axis aligned box is the whole of
//  today's town (`SolidBox`). A turned box is a car park barrier at an angle.
//  A capsule is a lamp post or a bollard - the thing a car folds itself
//  around - and it must be a capsule rather than a box, because a crumpling
//  nose slides off a round post and catches on a square one. Triangles are
//  what the forge will bake for anything that is not a box. The ground is a
//  height function, the same (user, x, z) the gait and the chassis already
//  read, so a car rolling off a kerb onto a beach meets the same sand the
//  tyres do.
//
//  An EDGE is the top of a kerb or a step as a segment. The physics does not
//  collide with it (the box under it does that); the people do, through it:
//  it is what a swinging foot catches.
// =============================================================================
#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "../core/Math.h"

namespace pm {

struct ConvexShape;

enum class StaticKind : uint8_t { Box, OBox, Capsule, Tri };

// Surface the shape is made of. The table of what each one means lives in
// PhysMaterial.h; the shapes only carry the index.
struct StaticShape {
    // flags: bit 0 - switched off; bits 1..3 - the edge from corner k to the
    // next is a seam of the mesh, not an edge (build() finds them); bit 4 - scenery().
    StaticKind kind = StaticKind::Box;
    uint8_t    material = 0;
    uint16_t   flags = 0;
    int        user = -1;            // whatever the game wants back (a block index)
    Vec3       c;                    // centre; capsule: end A; tri: vertex A
    Vec3       h;                    // half extents; capsule: end B; tri: vertex B
    Quat       q = Quat::identity(); // OBox only
    Vec3       t;                    // tri: vertex C
    float      r = 0.0f;             // capsule radius; tri: thickness (0 = one sided)
    Vec3       lo, hi;               // world bounds, filled by StaticWorld
};

// A point's worth of contact: where the surface is, which way is out, how far
// in. `depth` > 0 means overlapping by that much.
struct SurfaceHit {
    Vec3  point;                     // on the surface
    Vec3  normal = Vec3(0, 1, 0);    // out of the solid
    float depth = 0.0f;
    int   shape = -1;                // -1 = the ground
    uint8_t material = 0;
};

struct StaticEdge {
    Vec3 a, b;                       // the top line of a kerb or step
    float height = 0.15f;            // how far it stands above the low side
    bool  alive = true;              // false once its cell is streamed out
};

class StaticWorld {
public:
    using HeightFn = float (*)(void* user, float x, float z);

    void clear();
    void setGround(float y) { m_groundY = y; m_heightFn = nullptr; }
    void setGroundFn(HeightFn fn, void* user) { m_heightFn = fn; m_heightUser = user; }
    void setGroundMaterial(uint8_t m) { m_groundMat = m; }

    int addBox(const Vec3& c, const Vec3& h, uint8_t mat = 0, int user = -1);
    int addOBox(const Vec3& c, const Vec3& h, const Quat& q, uint8_t mat = 0, int user = -1);
    int addCapsule(const Vec3& a, const Vec3& b, float r, uint8_t mat = 0, int user = -1);
    int addTri(const Vec3& a, const Vec3& b, const Vec3& c, float thickness = 0.0f,
               uint8_t mat = 0, int user = -1);
    int  addEdge(const StaticEdge& e);

    // A shape that has stopped existing (a wall that came down). It stays in
    // the list so indices do not move, and is never returned again.
    void disable(int shape);
    void enable(int shape);
    // Walls and the like: a body with `noScenery` set goes through these and
    // meets everything else.
    void scenery(int shape) { m_shapes[(size_t)shape].flags |= 16u; }
    bool enabled(int shape) const { return (m_shapes[(size_t)shape].flags & 1u) == 0; }
    // Move a box that is not really static (a crate the game re-plants).
    void moveBox(int shape, const Vec3& c, const Vec3& h);

    // Builds the trees of the cells that changed since the last build. Call
    // after adding, moveBox() or removeCell(); a cell that did not change is
    // not touched.
    void build();
    // Takes a whole cell out (streamed away): its shapes and edges stop
    // existing, and their slots are reused by the next shapes added.
    void removeCell(int ix, int iz);
    // Which cell a point is in, and how many cells have anything in them.
    void cellOf(const Vec3& p, int& ix, int& iz) const;
    int  cellCount() const { return (int)m_cells.size(); }
    int  cellsBuiltLastTime() const { return m_lastBuilt; }

    // Every enabled shape whose bounds overlap [lo, hi]. Appends to `out`.
    void query(const Vec3& lo, const Vec3& hi, std::vector<int>& out) const;
    // Every kerb or step edge whose segment's bounds overlap [lo, hi]:
    // indices into edges(). Appends to `out`.
    void queryEdges(const Vec3& lo, const Vec3& hi, std::vector<int>& out) const;

    // A sphere at `p` of radius `r` against one shape. True if they touch
    // (depth > -margin), with the surface point, the normal and the depth.
    bool sphereVs(int shape, const Vec3& p, float r, float margin, SurfaceHit& out) const;
    // ... and against the ground.
    bool sphereVsGround(const Vec3& p, float r, float margin, SurfaceHit& out) const;
    // The same for a point given as `origin` + `p`, the way a soft body keeps
    // its nodes: the shape is brought to the origin first, so the sum is never
    // rounded at the size of the world (a float a kilometre out is good to
    // 0.06 mm, and a lattice node resting on a wall needs better). The hit
    // point comes back relative to `origin`.
    bool sphereVsAt(const Vec3& origin, int shape, const Vec3& p, float r, float margin, SurfaceHit& out) const;
    bool sphereVsGroundAt(const Vec3& origin, const Vec3& p, float r, float margin, SurfaceHit& out) const;
    float groundAt(float x, float z) const;
    Vec3  groundNormal(float x, float z) const;

    // Segment cast against everything (rounds, line of sight, a foot probe):
    // where it comes in, exactly. depth is 0, or 1 if it started inside.
    // Moving bodies as well: Query.h.
    bool raycast(const Vec3& from, const Vec3& to, SurfaceHit& out) const;
    // Every enabled shape whose bounds, grown by `half`, the way meets within
    // the share `upto` of it (0..1), near ones first by and large. `seen` may
    // bring `upto` nearer. Takes no memory, so any number may ask at once.
    using Seen = void (*)(void* user, int shape, float& upto);
    void along(const Vec3& from, const Vec3& way, const Vec3& half, float& upto, Seen seen, void* user) const;
    // Balls at from + pts[i], together, against the ground: the share of the
    // way where the first of them touches (within `t` as given). The point
    // comes back relative to `from`.
    bool castGround(const Vec3& from, const Vec3& way, const Vec3* pts, const float* rad, int n, float& t, SurfaceHit& out) const;

    int count() const { return (int)m_shapes.size(); }
    float cellSize = 64.0f;            // m; set before adding anything
    const StaticShape& shape(int i) const { return m_shapes[(size_t)i]; }
    // The same as a convex shape about the point `origin` (Collide.h).
    void shapeAt(int i, const Vec3& origin, ConvexShape& out) const;
    uint8_t groundMaterial() const { return m_groundMat; }
    const std::vector<StaticEdge>& edges() const { return m_edges; }
    bool hasGround() const { return m_hasGround; }
    void setNoGround() { m_hasGround = false; }

private:
    struct Node {
        Vec3 lo, hi;
        int  left = -1, right = -1;  // children, or -1 for a leaf
        int  first = 0, count = 0;   // leaf: range in order
    };
    // One square of the map: its shapes, its tree, its edges. Shapes wider
    // than a cell live in the one big cell, looked at by every query.
    struct Cell {
        int ix = 0, iz = 0;
        std::vector<int>  shapes;    // indices into m_shapes
        std::vector<int>  order;     // the tree's leaf order
        std::vector<Node> nodes;
        std::vector<int>  edges;     // indices into m_edges
        Vec3 lo, hi;                 // bounds of everything in it
        bool dirty = true;
    };
    void bounds(StaticShape& s) const;
    int  push(const StaticShape& s);
    int  cellFor(const Vec3& lo, const Vec3& hi);
    int  cellAt(int ix, int iz, bool make);
    int  buildNode(Cell& c, int first, int count, int depth);
    void buildCell(Cell& c);
    void findSeams(const std::vector<size_t>& cells);
    template <class F> void forCells(const Vec3& lo, const Vec3& hi, F f) const;

    std::vector<StaticShape> m_shapes;
    std::vector<int>         m_cellOfShape;
    std::vector<int>         m_free;          // shape slots to reuse
    std::vector<StaticEdge>  m_edges;
    std::vector<int>         m_cellOfEdge;
    std::vector<Cell>        m_cells;         // [0] is the big cell
    std::unordered_map<int64_t, int> m_cellIndex;
    float    m_reach = 0.0f;                  // how far a cell's things stick out of its square
    int      m_lastBuilt = 0;
    HeightFn m_heightFn = nullptr;
    void*    m_heightUser = nullptr;
    float    m_groundY = 0.0f;
    uint8_t  m_groundMat = 0;
    bool     m_hasGround = true;
};

// Closest point on segment [a, b] to p, as the parameter along it.
inline float segmentParam(const Vec3& a, const Vec3& b, const Vec3& p) {
    const Vec3 ab = b - a;
    const float d = dot(ab, ab);
    return d > 1.0e-12f ? clampf(dot(p - a, ab) / d, 0.0f, 1.0f) : 0.0f;
}

// A point against a box of half size h at c turned by q. Inside: the nearest
// face and a negative distance. Outside: the nearest point and the distance.
void pointVsBox(const Vec3& p, const Vec3& c, const Vec3& h, const Quat& q,
                Vec3& surf, Vec3& n, float& dist);

// Closest point on triangle (a, b, c) to p. Ericson, Real-Time Collision
// Detection 5.1.5, in our own words.
Vec3 closestOnTriangle(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c);

} // namespace pm
