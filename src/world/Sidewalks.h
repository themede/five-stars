// =============================================================================
//  Sidewalks.h - the other network: the one people walk on.
//
//  A city has two graphs laid over the same ground, and they are not the same
//  shape. Cars have lanes, one way, with junctions that meter them. People have
//  KERBS - a strip down each side of every road - joined at the corners, and the
//  only places the two graphs touch are the CROSSINGS. Everything a pedestrian
//  does follows from that:
//
//      where may I stand              the pavement, never the asphalt
//      how do I get over there        a route over pavements and corners, with
//                                     a crossing wherever the road is in the way
//      when may I step off the kerb   the light for the traffic I am crossing,
//                                     and the gap to whatever is coming
//      what if I am wrong             what is in front of the car does not get
//                                     to be a pedestrian problem: they run
//
//  The graph is DERIVED, like a lane is. Four walk nodes per road (two sides,
//  two ends), a pavement edge down each side, a crossing across every leg at
//  every junction, and a corner edge round the outside joining what is left -
//  which falls out of sorting the corners at a junction by angle and joining
//  each neighbouring pair. Nothing is authored; move a road node and the
//  pavements move with it.
//
//  The crossings carry two live numbers - somebody is on this one, somebody
//  wants to be - written by whoever is walking and read by whoever is driving.
//  That is the whole of the handshake between the crowd and the traffic: the
//  traffic engine still has never heard the word "pedestrian", it is handed a
//  list of places in the road where it must be ready to stop.
//
//  Geometry and routing only. The drawing is in SidewalksRender.cpp, so the
//  whole thing builds and runs headless - see tests/city_life.cpp.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

// Both of these are only ever a reference here, and both of them are heavy:
// Roads.h drags in the renderer for its own drawing, and the renderer drags in
// Direct3D and windows.h. The crowd includes this header, and the crowd has to
// stay something a headless test can build.
class RoadNet;
class Renderer;

enum class WalkKind : int {
    Pavement = 0,   // down the side of a road
    Corner,         // round the outside of a junction
    Crossing,       // over the asphalt
    Plaza           // between pavements across a pedestrian-only block
};

// A point on the pavement. Everything about it is provenance - which kerb of
// which road at which junction - because that is what makes a route readable.
struct WalkNode {
    Vec3 pos;
    int  link = -1;      // the road it runs beside
    int  side = 0;       // +1 = the link's right hand side, -1 = its left
    int  node = -1;      // the junction it stands at
};

struct WalkEdge {
    int      a = -1, b = -1;
    float    length = 0.0f;
    WalkKind kind = WalkKind::Pavement;
    int      crossing = -1;     // index into crossings(), for a Crossing edge
};

// Where people are allowed into the road. It sits on the stop line, because
// that is where a lane ends: the car that stops for a red and the car that
// stops for somebody on the crossing stop in the same place.
struct Crossing {
    int   a = -1, b = -1;       // the kerb on either side
    Vec3  mid;                  // middle of the road, on the stop line
    Vec3  axis;                 // unit, from a to b - the way people walk over
    float length = 0.0f;        // kerb to kerb
    float halfRoad = 0.0f;      // half the asphalt: where the exposed part ends
    int   link = -1;            // the road being crossed
    int   node = -1;            // the junction it is at
    bool  signalled = false;    // is there a light on this approach

    // Live use, and the only two numbers the drivers ever read. They are
    // TIMERS, not flags, so that neither side has to know the frame order: a
    // pedestrian refreshes one, and it ages out on its own if nobody does.
    float occupied = 0.0f;      // somebody is in the road here, seconds left
    float waiting  = 0.0f;      // somebody at the kerb wants to be
    bool  busy() const     { return occupied > 0.0f; }
    bool  demanded() const { return waiting  > 0.0f; }
};

// One leg of a route. `crossing` is the crossing that has to be TRAVERSED to
// reach this point - which is exactly the question the walker asks at a kerb.
struct WalkStep {
    Vec3 pos;
    int  crossing = -1;
};

class WalkNet {
public:
    // `pavement` is how far the middle of the footway sits outside the asphalt.
    void build(const RoadNet& net, float pavement = 1.7f);
    bool addPlazaLink(const Vec3& start, const Vec3& end, WalkKind joinKind = WalkKind::Pavement);
    void clear();
    // Takes out every stretch of which `gone` says so. Crossings keep their numbers.
    void drop(bool (*gone)(const Vec3& a, const Vec3& b));
    // Ages the live crossing flags. Called once a frame by whoever owns it.
    void decay(float dt);

    bool valid() const { return !m_nodes.empty(); }
    int  nodeCount() const { return (int)m_nodes.size(); }
    int  edgeCount() const { return (int)m_edges.size(); }
    int  crossingCount() const { return (int)m_cross.size(); }
    const WalkNode& node(int i) const { return m_nodes[(size_t)i]; }
    const WalkEdge& edge(int i) const { return m_edges[(size_t)i]; }
    const Crossing& crossing(int i) const { return m_cross[(size_t)i]; }
    Crossing&       crossing(int i)       { return m_cross[(size_t)i]; }
    const std::vector<Crossing>& crossings() const { return m_cross; }

    // ---- where the asphalt is ---------------------------------------------
    // How far into the road this point is, in metres, and which way is out.
    // Zero when it is not in the road at all. The junction discs count: the
    // middle of a crossroads is road however you arrived in it.
    float roadwayDepth(const Vec3& p, Vec3& escape) const;
    bool  onRoadway(const Vec3& p) const { Vec3 e; return roadwayDepth(p, e) > 0.0f; }

    // The nearest point of pavement, whatever the caller is doing in the road.
    Vec3 nearestPavement(const Vec3& p) const;

    // The two kerbs of a mid-block cut: `from` on this side, `to` on the far
    // one. False at a junction (that is what a crossing is for), in the road
    // already, or when there is no road beside them to cut across.
    bool acrossRoad(const Vec3& pos, Vec3& from, Vec3& to) const;

    // A place to walk to, on the pavement, in a ring around a point. False when
    // the ring has nothing in it - a network this far away, or none at all.
    bool randomSpot(const Vec3& around, float minR, float maxR,
                    uint32_t& rng, Vec3& out) const;

    // The walk from here to there, as pavement legs and the crossings between
    // them. False when either end is nowhere near the network.
    bool route(const Vec3& from, const Vec3& to, std::vector<WalkStep>& out) const;

    // ---- rendering (SidewalksRender.cpp) -----------------------------------
    void debugDraw(Renderer& r) const;

private:
    // The edge nearest a point that is not a crossing, and how far along it the
    // point projects - the way a position joins the graph at either end.
    int  nearestEdge(const Vec3& p, float& t, float& dist) const;
    void addEdge(int a, int b, WalkKind kind, int crossing);
    // Edges by cell, only for a net too large to scan.
    void indexEdges();
    void edgesNear(const Vec3& p, float radius, std::vector<int>& out) const;
    std::vector<std::vector<int>> m_cells;
    float m_cx = 0.0f, m_cz = 0.0f;
    int   m_cw = 0, m_ch = 0;

    const RoadNet* m_net = nullptr;
    float m_pavement = 1.7f;
    std::vector<WalkNode> m_nodes;
    std::vector<WalkEdge> m_edges;
    std::vector<int> m_plazaEdges;
    std::vector<Crossing> m_cross;
    std::vector<std::vector<int>> m_adj;    // edges per node
};

} // namespace pm
