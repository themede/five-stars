// =============================================================================
//  RoadsLayout.h - the street as a surface, derived from the road graph.
//
//  RoadNet knows lanes. This turns the same graph into what a street is made of:
//  kerb lines with rounded corners, a gutter that falls to them, sidewalks behind
//  them, and everything that has happened to the asphalt since it was laid -
//  patches, cracks, covers, paint. Nothing is authored: move a node and the kerb,
//  the crosswalk and the manhole in front of it move with it.
//
//  Two kinds of output:
//
//    * GEOMETRY, one mesh for the whole district. Flat on top - collision and the
//      walk graph are flat and stay so - with real relief only where nobody
//      stands: the gutter falls nine centimetres to the kerb face.
//
//    * DECALS, as data rather than as polygons. A crack, a crosswalk bar or an oil
//      spot is a small oriented rectangle in a list, and the list is binned into
//      one metre cells. The pixel shader walks the handful in its own cell and
//      edits the MATERIAL before lighting it once - so paint can wear off the
//      tops of the stones under it, and a patch can cut a crack, which blended
//      quads can not do.
//
//  Pure geometry: no device, no files. Same split as Roads.cpp / RoadsRender.cpp,
//  and for the same reason - it can be built and checked headless.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "Roads.h"

namespace pm {

// An opening in the sidewalk with soil in it. A street tree stands in one.
struct RoadTreePit {
    Vec3  pos;
    float yaw = 0.0f;              // along the kerb
};

// What the sidewalk round one block is laid with, and a point inside that block.
// A block nobody names picks its own.
struct RoadPaving {
    Vec3 inside;
    int  style = 0;                // 0 concrete flags, 1 bluestone, 2 hexagonal block
};

struct V2 {
    float x = 0, z = 0;
    V2() = default;
    V2(float X, float Z) : x(X), z(Z) {}
    V2 operator+(const V2& o) const { return V2(x + o.x, z + o.z); }
    V2 operator-(const V2& o) const { return V2(x - o.x, z - o.z); }
    V2 operator*(float k) const { return V2(x * k, z * k); }
};
inline float dot(const V2& a, const V2& b) { return a.x * b.x + a.z * b.z; }
inline float cross(const V2& a, const V2& b) { return a.x * b.z - a.z * b.x; }
inline float length(const V2& a) { return std::sqrt(a.x * a.x + a.z * a.z); }
inline V2    normalize(const V2& a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : V2(1, 0); }
inline V2    leftOf(const V2& a) { return V2(-a.z, a.x); }
inline Vec3  toVec3(const V2& a, float y) { return Vec3(a.x, y, a.z); }

// What a piece of the surface is. Mirrored in shaders/road.hlsl.
enum class RoadMat : uint8_t { Asphalt = 0, Gutter, Kerb, Sidewalk, Pit, Iron };

struct RoadVertex {
    Vec3    pos;
    int8_t  nrm[4] = { 0, 127, 0, 0 };
    int8_t  tan[4] = { 127, 0, 0, 0 };
    float   uv[2]   = { 0, 0 };       // metres along the surface, for the base texture
    float   sd[2]   = { 0, 0 };       // x along the kerb, y from the kerb face (+ is the sidewalk)
    float   slab[2] = { 0, 0 };       // slab coordinates, one unit per slab
    uint8_t mat[4]  = { 0, 0, 0, 0 }; // RoadMat, paving style, seed, flags
    float   ramp = 0.0f;              // 0 full kerb, 1 dropped
};

// Decal kinds, in the order they are applied. Mirrored in shaders/road.hlsl.
enum class RoadMark : uint32_t {
    Patch = 0, Craze, Crack, Tar, Cover, Plate, Paint, Symbol, Skid, Stain
};
struct RoadDecal {
    float x = 0, z = 0;          // centre
    float dx = 1, dz = 0;        // direction of the local u axis
    float hu = 1, hv = 1;        // half extents
    uint32_t kind = 0;           // RoadMark | material mask << 8
    uint32_t seed = 0;
    float p[4] = { 0, 0, 0, 0 };
};

// Which models stand where. `node`/`link` say whose light it shows.
enum class SignalModel : uint8_t { Pole = 0, Arm, Head, Ped, Button, Cabinet, Count };
struct SignalSpot {
    SignalModel model = SignalModel::Pole;
    Vec3  pos;
    float yaw = 0.0f;
    int   node = -1, link = -1;
    uint8_t mirror = 0;
};

class RoadsLayout {
public:
    static constexpr float kSidewalk  = 4.5f;     // kerb to property line
    static constexpr float kGutter    = 0.75f;    // width of the fall
    static constexpr float kRoadY     = 0.010f;
    static constexpr float kWalkY     = 0.012f;
    static constexpr float kKerbTop   = 0.014f;
    static constexpr float kKerbWide  = 0.165f;
    static constexpr float kLidY      = 0.008f;   // what lies below is drawn as if at this height
    static constexpr float kFall      = 0.098f;   // gutter depth at the kerb face

    void build(const RoadNet& net, const std::vector<RoadPaving>& paving);
    void clear();

    // geometry
    std::vector<RoadVertex> verts;
    std::vector<uint32_t>   idx;

    // decals and the grid they are binned into
    std::vector<RoadDecal> decals;
    std::vector<uint32_t>  cells;      // offset << 8 | count, row by row along z
    std::vector<uint32_t>  cellIndex;
    float gridX = 0, gridZ = 0, gridCell = 1.0f;
    int   gridW = 0, gridH = 0;

    // control map: r tyre polish, g oil and rubber, b age 0 fresh .. 1 old, a dust
    std::vector<uint8_t> control;
    float ctlX = 0, ctlZ = 0, ctlTexel = 0.125f;
    int   ctlW = 0, ctlH = 0;

    std::vector<SignalSpot>  signals;
    std::vector<RoadTreePit> pits;

private:
    struct KerbPt { V2 p, n; float s = 0; float ramp = 0; bool arc = false; float x = 0; V2 inner; };
    struct Corner {
        int node = -1, legA = 0, legB = 0;      // legs, A then B anticlockwise; the block is between
        V2  P; float theta = 0, R = 0, T = 0; V2 C;
        bool convex = true, straight = false, cap = false;
        float ta = 0, tb = 0;                   // tangent points, metres from the node along each leg
        V2  capA, capB;
    };
    struct Edge {                               // one side of one link, block on the left
        int link = -1, from = -1, to = -1;      // corner ids
        V2  a, e, n;                            // corner point P of `from`, direction, toward the block
        float len = 0, m0 = 0, m1 = 0;          // P to P, mitre feet
        float t0 = 0, t1 = 0;                   // tangent lengths
        int style = 0; uint32_t seed = 0; int loop = -1;
        float width = kSidewalk;
        std::vector<KerbPt> pts;
    };
    struct LegCorners { int left = -1, right = -1; };

    void buildCorners();
    void buildEdges();
    void traceLoops();
    void sampleEdge(Edge& E);
    std::vector<KerbPt> arc(const Corner& c, int half, float offset) const;
    void emitEdge(const Edge& E);
    void emitRoad();
    void markRoads();
    void markSidewalks();
    void placeSignals();
    void bakeControl();
    void binDecals();
    void growBounds(const V2& p);

    RoadDecal& mark(RoadMark k, uint32_t mask, const V2& c, const V2& u, float hu, float hv, uint32_t seed);
    void polyline(RoadMark k, uint32_t mask, const std::vector<V2>& pts, float reach, float p0, float p1, float p2, uint32_t seed);
    std::vector<V2> wander(const V2& a, const V2& b, float amp, float step, uint32_t& rng) const;
    bool nearRamp(const V2& p, float r) const;

    const RoadNet* m_net = nullptr;
    std::vector<RoadPaving> m_paving;
    std::vector<Corner> m_corners;
    std::vector<Edge>   m_edges;                // link * 2 + end it leaves from
    std::vector<LegCorners> m_leg;              // link * 2 + end
    struct Ramp { V2 p; V2 n; int node, link; };
    std::vector<Ramp>   m_ramps;
    struct Inlet { int edge; float x; };
    std::vector<Inlet>  m_inlets;
    std::vector<float>  m_trim[2];              // visual trim per link end
    V2 m_lo, m_hi;
};

} // namespace pm
