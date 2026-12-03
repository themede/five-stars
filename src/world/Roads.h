// =============================================================================
//  Roads.h - the road network: the graph the traffic drives on.
//
//  A road is a LINK between two NODES, and it carries a number of LANES in each
//  direction. Everything a driver needs is asked of this one object:
//
//      where is the centre of my lane, this many metres in?
//      how long is it, and which junction does it run into?
//      which lane may I move over into, and where does it go?
//      is my light green?
//
//  Two decisions make the rest of the engine small:
//
//    * a lane is addressed, not stored - LaneRef{link, direction, index} is
//      three integers, and its geometry is derived from the link on demand. A
//      car holds a LaneRef and a distance along it, so a car is a scalar on a
//      line rather than a point that has to be matched back to a road.
//
//    * a straight lane and a curve through a junction are the SAME shape - a
//      quadratic bezier (PathSpan). One piece of driving code covers both, so
//      turning left across an intersection is not a special case anywhere.
//
//  Lanes are numbered from the centre line out: index 0 runs beside oncoming
//  traffic and is the overtaking lane, the highest index is the kerbside one.
//  Traffic drives on the right, which is what puts a direction's lanes to the
//  right of the centre line and makes "pull out to overtake" mean index - 1.
//
//  The module is pure geometry and timing. Its meshes live in RoadsRender.cpp -
//  the same split the water engine uses - so the graph can be built and driven
//  on headless (see tests/traffic_flow.cpp).
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "../render/Renderer.h"

namespace pm {

constexpr int kMaxLegs = 6;        // roads meeting at one junction

// What a light shows one approach. Yellow is not decoration: it is the window a
// driver has to decide in, and the reason some of them get it wrong.
enum class Light : int { Green = 0, Yellow, Red };

// A junction, or just a point where the road bends. `radius` is how far back
// from the centre the lanes stop - the asphalt inside it belongs to every leg,
// which is why the stop line is there and not at the node itself.
struct RoadNode {
    Vec3  pos;
    int   leg[kMaxLegs] = {};
    int   legs = 0;
    float radius = 6.0f;
    bool  signalled = false;
    float phase = 0.0f;            // seconds into the cycle this one starts at
};

// One road. lanes[0] run a -> b, lanes[1] run b -> a; either may be zero for a
// one way street.
struct RoadLink {
    int   a = -1, b = -1;
    int   lanes[2] = { 1, 1 };
    float laneWidth = 3.5f;
    float speed     = 14.0f;       // limit, m/s

    // derived by finish()
    Vec3  dir   = Vec3(0, 0, 1);   // unit, a -> b
    Vec3  right = Vec3(1, 0, 0);   // cross(up, dir)
    float length = 0.0f;
    float trim[2] = { 0.0f, 0.0f };// how much the junctions eat at a and at b
    int   laneBase = 0;            // first lane id, for per-lane bookkeeping

    int   laneCount() const { return lanes[0] + lanes[1]; }
    float halfWidth() const { return 0.5f * (float)laneCount() * laneWidth; }
};

// A lane, as three integers. `dir` is 0 for a -> b and 1 for b -> a; `index` is
// 0 at the centre line.
struct LaneRef {
    int link = -1;
    int dir = 0;
    int index = 0;
    bool valid() const { return link >= 0; }
    bool sameLane(const LaneRef& o) const {
        return link == o.link && dir == o.dir && index == o.index;
    }
    bool sameRoad(const LaneRef& o) const { return link == o.link && dir == o.dir; }
};

// A stretch of path a car drives along, straight or curved, as a quadratic
// bezier. `length` is the real arc length; at() treats the parameter as if it
// were uniform, which on a lane is exact and in a junction is a few centimetres
// out at the apex - less than a tyre width, and nothing downstream can tell.
struct PathSpan {
    Vec3  p0, p1, p2;
    float length = 0.0f;

    Vec3 at(float s) const {
        float t = (length > 1e-4f) ? saturate(s / length) : 0.0f;
        float u = 1.0f - t;
        return p0 * (u * u) + p1 * (2.0f * u * t) + p2 * (t * t);
    }
    Vec3 tangent(float s) const {
        float t = (length > 1e-4f) ? saturate(s / length) : 0.0f;
        Vec3 d = (p1 - p0) * (2.0f * (1.0f - t)) + (p2 - p1) * (2.0f * t);
        return normalizeSafe(Vec3(d.x, 0.0f, d.z), Vec3(0, 0, 1));
    }
};

// One light cycle. A junction spends `green` on one axis, warns for `yellow`,
// clears for `allRed`, then hands over to the other axis.
// The cycle is deliberately short. City blocks are eighty metres, not eight
// hundred: a long green empties one axis and leaves the other standing, and with
// forty metres between stop lines the queue that builds in the meantime reaches
// back into the junction behind it.
struct SignalSpec {
    float green  = 8.0f;
    float yellow = 2.4f;
    float allRed = 1.8f;          // long enough for a left turner to clear
    float cycle() const { return 2.0f * (green + yellow + allRed); }
};

// An opening in the sidewalk with soil in it. A street tree stands in one.
struct RoadTreePit {
    Vec3  pos;
    float yaw = 0.0f;              // along the kerb
};

// What the sidewalk round one block is laid with, and a point inside that block.
struct RoadPaving {
    Vec3 inside;
    int  style = 0;                // 0 concrete flags, 1 bluestone, 2 hexagonal block
};

class RoadsVisual;                 // RoadsVisual.h

class RoadNet {
public:
    void clear();

    int  addNode(const Vec3& pos);
    // Returns the link id. A one way street is a link with no lanes coming back.
    int  addLink(int a, int b, int lanesAB = 1, int lanesBA = 1,
                 float laneWidth = 3.5f, float speed = 14.0f);
    // Derives every cached number: directions, lengths, junction radii, lane
    // ids and which junctions get lights. Call once the graph is complete.
    void finish(uint32_t seed = 0x120AD5u);

    // A grid of avenues: every x line crossed with every z line. The lists are
    // explicit rather than a spacing, because a real layout has to dodge what is
    // already in the world - the sea, a beach, a yard full of props.
    void buildGrid(const std::vector<float>& xs, const std::vector<float>& zs,
                   int lanesEach = 2, float laneWidth = 3.5f, float speed = 15.0f);

    // ---- signals ----------------------------------------------------------
    void  updateSignals(float dt);
    Light light(int nodeId, int fromLink) const;
    // Seconds left in whatever this approach is showing - a driver deciding
    // whether to run a yellow needs to know how long they have.
    float lightRemaining(int nodeId, int fromLink) const;

    // ---- the graph --------------------------------------------------------
    int nodeCount() const { return (int)m_nodes.size(); }
    int linkCount() const { return (int)m_links.size(); }
    int laneCount() const { return m_laneCount; }
    const RoadNode& node(int i) const { return m_nodes[i]; }
    const RoadLink& link(int i) const { return m_links[i]; }

    // ---- lanes ------------------------------------------------------------
    int   laneId(const LaneRef& r) const;
    int   lanesOn(int linkId, int dir) const { return m_links[linkId].lanes[dir]; }
    float laneWidth(const LaneRef& r) const { return m_links[r.link].laneWidth; }
    float laneLength(const LaneRef& r) const;
    float laneSpeed(const LaneRef& r) const { return m_links[r.link].speed; }
    Vec3  laneDir(const LaneRef& r) const;               // unit, way of travel
    Vec3  laneRight(const LaneRef& r) const;             // right of travel
    Vec3  lanePoint(const LaneRef& r, float s) const;    // centre of the lane
    PathSpan laneSpan(const LaneRef& r) const;
    int   nodeAhead(const LaneRef& r) const;             // junction it runs into
    int   nodeBehind(const LaneRef& r) const;
    // The lane `delta` over - negative is towards the centre line. Invalid when
    // there is no such lane on this road.
    LaneRef neighbour(const LaneRef& r, int delta) const;

    // ---- routing ----------------------------------------------------------
    // Where a car leaving `in` goes next. Straight on is the most likely, a
    // U-turn only happens at a dead end, and the lane it picks up is the one a
    // driver would use for that turn: the inside lane to go left, the kerb lane
    // to go right.
    LaneRef chooseExit(const LaneRef& in, uint32_t& rng) const;
    // A turn this approach can make, ignoring which lane the car is in. The
    // driver uses it to get into the right lane; chooseExit then picks the
    // actual exit once they are there. Same weights as chooseExit: straight
    // on is the most likely.  -1 left, 0 straight, +1 right.
    int      chooseTurn(const LaneRef& in, uint32_t& rng) const;
    // Which lane index on this approach that turn is taken from: the inside
    // lane for a left, the kerb lane for a right, the one they are already
    // in going straight.
    int      laneForTurn(const LaneRef& in, int turn) const;
    // The curve from the end of `in` to the start of `out`, through the junction.
    PathSpan connector(const LaneRef& in, const LaneRef& out) const;
    // Which way that turn goes: -1 left, 0 straight on, +1 right.
    int      turnSign(const LaneRef& in, const LaneRef& out) const;

    // ---- picking a spot ---------------------------------------------------
    LaneRef randomLane(uint32_t& rng) const;
    // A lane point in a ring around `p`, for spawning cars where they will not
    // be seen arriving. False when the network has nothing in that band.
    bool spotNear(const Vec3& p, float minR, float maxR, uint32_t& rng,
                  LaneRef& lane, float& s, int tries = 48) const;

    // ---- the street as a surface (RoadsLayout.cpp) ------------------------
    // Where the sidewalk has been left open for trees, derived from the graph
    // like everything else. Headless.
    void treePits(std::vector<RoadTreePit>& out) const;
    // What the sidewalk round the block containing `inside` is laid with:
    // 0 concrete flags, 1 bluestone, 2 hexagonal block. Call before
    // createMeshes; a block nobody named picks its own.
    void setPaving(const Vec3& inside, int style);

    // ---- rendering (RoadsRender.cpp, RoadsVisual.cpp) ---------------------
    // Where the painted sets live ("...\assets"). Optional: without it they
    // are looked for next to the shaders.
    void setAssetRoot(const std::string& dir) { m_assetRoot = dir; }
    // Recompiles shaders/road.hlsl - F5, next to Renderer::reloadShaders().
    bool reloadShaders(Renderer& r);
    // Why the painted street is not being drawn; empty when it is.
    const std::string& visualError() const { return m_lastVisualError; }
    const RoadsVisual* visual() const { return m_visual; }
    bool createMeshes(Renderer& r);
    void releaseMeshes();
    void setAsphaltSurface(const SurfaceTexture* s) { m_asphaltSurf = s; }
    void draw(Renderer& r, bool shadowPass) const;
    // The light heads themselves, lit by what they are showing. Drawn apart from
    // the asphalt because each one carries its own emissive material.
    void drawSignals(Renderer& r, bool shadowPass) const;
    void debugDraw(Renderer& r) const;

    SignalSpec signals;

private:
    int   axisGroup(int linkId) const;   // 0 = mostly x, 1 = mostly z
    float junctionRadius(int nodeId) const;

    std::vector<RoadNode> m_nodes;
    std::vector<RoadLink> m_links;
    int   m_laneCount = 0;
    float m_clock = 0.0f;

    // Where the light heads stand: one per signalled approach, with the leg it
    // belongs to so its state can be looked up while drawing.
    struct SignalHead { Vec3 pos; int node; int link; };
    std::vector<SignalHead> m_heads;

    GpuMesh m_asphalt;     // the road surface and the junction patches
    GpuMesh m_markings;    // lane lines, centre lines, stop lines
    GpuMesh m_headMesh;    // one light housing, drawn per approach
    GpuMesh m_poleMesh;
    const SurfaceTexture* m_asphaltSurf = nullptr;

    RoadsVisual* m_visual = nullptr;            // owned, see releaseMeshes()
    std::string  m_assetRoot;
    std::string  m_lastVisualError;
    std::vector<RoadPaving> m_paving;
};

} // namespace pm
