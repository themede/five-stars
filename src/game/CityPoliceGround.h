// =============================================================================
//  CityPoliceGround.h - the town as somebody sees it who has to run after somebody.
//
//  An officer goes where a body goes: over pavements and roadways, up stairs, down into
//  the subway, through any door that is open. So there is one question under everything
//  here, "does a body fit with its feet there", and it has to be cheap enough to be asked
//  ten thousand times a second. Every solid box of the district lies in a grid of four
//  metre squares; a box is a wall to whom it stands in the way of and a floor to whom it
//  is no higher than a step for.
//
//      fits, floor, line      a body at a place, and along a line
//      sees                   an eye and what is between it and somebody
//      PoliceWay              a search over the squares, a little of it at a time
//      road                   the long way over WalkNet's pavements and crossings
//      doors, stations        where somebody who went in can come out again
//
//  Units: metres, seconds. The ground is y = 0, floors are what the boxes say.
//
//  relief: all of it is asked on the plan, with heights over the ground underfoot: a real
//  place goes through landDown() first (PlanLand.h). Only the eye looks through the city as
//  it stands: sees() lifts both ends and the boxes, and the hill itself is in the way.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "PlanLand.h"
#include "../world/NewYork.h"
#include "../world/NyDetail.h"
#include "../world/Sidewalks.h"

namespace pm {
class RoadNet;
class WalkNet;

struct PoliceDoor { Vec3 in, out; int room = -1; };                          // a step inside, a step outside
struct PoliceStation { Vec3 at; std::vector<Vec3> stairs; float depth = -5.0f; };   // of the subway: the heads of its stairs

class PoliceGround {
public:
    static constexpr float kBody = 0.30f;           // half of what somebody takes up
    static constexpr float kStep = 0.45f;           // as StandTops: what feet climb without hands
    static constexpr float kSquare = 0.40f;         // of the search

    void init(const NewYork& city, const RoadNet& roads, const WalkNet& walk, const NyDetail* detail);
    bool ready() const { return m_walk != nullptr; }

    // ---- a body ---------------------------------------------------------------
    // The floor under (x, z) for feet at about y; -1e9 when there is none.
    float floor(float x, float z, float y) const;
    // Feet at p.y on a floor there, nothing solid within r of it from the knee to the crown.
    bool  fits(const Vec3& p, float r = kBody) const;
    // From a to b in a straight line, the feet following the floor. `end`: how high it ends.
    bool  line(const Vec3& a, const Vec3& b, float r = kBody, float* end = nullptr) const;
    bool  settle(Vec3& p, float r, float within) const;
    bool  onRoad(const Vec3& p) const;              // a roadway, not a pavement
    bool  under(const Vec3& p) const { return p.y < -0.6f; }
    // relief: the pavement and the floor of a house beside it can be a wall apart, though the plan has both at 0.
    static bool level(float ground, float x, float z, float y) { return !Land::floor || y < -0.6f || std::fabs(Land::floorAt(x, z) - ground) < kStep; }

    // ---- an eye ---------------------------------------------------------------
    // Nothing solid between two points in space. Counts every call in `looks`.
    bool  sees(const Vec3& eye, const Vec3& what) const;
    // How much of somebody standing at `feet` can be seen: 0, 1/2 (a head over a wall), 1.
    float shown(const Vec3& eye, const Vec3& feet) const;
    mutable long looks = 0, asked = 0;

    // ---- the long way ---------------------------------------------------------
    // Over pavements, corners and crossings; `out` begins near `from` and ends at `to`.
    bool  road(const Vec3& from, const Vec3& to, std::vector<Vec3>& out) const;
    // Corners cut wherever a body fits: at most `most` lines are tried.
    void  pull(const Vec3& from, std::vector<Vec3>& way, float r, int most = 24) const;

    // ---- the inside of things ---------------------------------------------------
    int   roomAt(const Vec3& p) const;              // -1: in the open
    const std::vector<NyRoom>& rooms() const { return m_rooms; }
    const std::vector<PoliceDoor>& doors() const { return m_doors; }
    const std::vector<PoliceStation>& stations() const { return m_stations; }
    int   stationAt(const Vec3& p) const;           // whose stairs are nearest, for somebody under the ground
    // Every way out for somebody who is in `room`, or under the ground when room is -1.
    void  exits(const Vec3& p, std::vector<Vec3>& out) const;

    int   linkAt(const Vec3& p, float reach) const;                          // RoadNet::nearestLink, which asks for a real place

    // ---- words ------------------------------------------------------------------
    std::string street(const Vec3& p) const;        // "Third Avenue", "44th Street", "Hamilton Green"
    std::string corner(const Vec3& p) const;        // "Third Avenue and 44th Street"
    const char* heading(const Vec3& v) const;       // "north", "south-east"

    const NewYork& city() const { return *m_city; }
    const RoadNet& roads() const { return *m_roads; }
    const WalkNet& walk() const { return *m_walk; }
    float highest(const Vec3& p, float reach) const;                         // the tallest thing within reach, in the game: for whoever flies
    size_t boxes() const { return m_box.size(); }

private:
    struct Box { float x0, y0, z0, x1, y1, z1; bool stand; float up = 0.0f; };          // up: how much higher it stands in the game
    struct Span { uint32_t from, count; };
    static constexpr float kCell = 4.0f;
    static int     cell(float v) { return (int)std::floor(v * (1.0f / kCell)); }
    static int64_t key(int x, int z) { return ((int64_t)x << 32) ^ (uint32_t)z; }
    const Span* at(int x, int z) const {
        if (x < m_x0 || z < m_z0 || x >= m_x0 + m_nx || z >= m_z0 + m_nz) return nullptr;
        const Span& s = m_grid[(size_t)(z - m_z0) * (size_t)m_nx + (size_t)(x - m_x0)];
        return s.count ? &s : nullptr;
    }
    void add(const Vec3& c, const Vec3& h, bool stand);
    void addOnHill(const Vec3& c, const Vec3& h, bool stand);
    static bool hillBetween(const Vec3& a, const Vec3& b);
    void sortIn();
    void findDoors();
    void findStations();
    bool cutAway(float x, float z, float y) const;

    const NewYork* m_city = nullptr;
    const RoadNet* m_roads = nullptr;
    const WalkNet* m_walk = nullptr;
    std::vector<Box> m_box;
    std::vector<Span> m_grid;
    std::vector<uint32_t> m_list;
    int m_x0 = 0, m_z0 = 0, m_nx = 0, m_nz = 0;
    std::vector<NyRect> m_cuts, m_vaults, m_land;
    std::vector<NyRoom> m_rooms;
    std::unordered_map<int64_t, std::vector<int>> m_roomsAt;                  // by 32 m squares
    std::vector<PoliceDoor> m_doors;
    std::vector<PoliceStation> m_stations;
    std::vector<const NyBlock*> m_blocks;
};

// One search from a place to a place, or away from one. It goes on where it stopped, so
// a step of the game pays for a few squares only; the answer comes some steps later.
class PoliceWay {
public:
    enum State : uint8_t { Idle = 0, Busy, Found, Failed };
    struct Avoid { Vec3 at; float radius = 0.0f, cost = 0.0f; };               // go round, not through: whoever flanks

    void begin(const Vec3& from, const Vec3& to, float r = PoliceGround::kBody, float near_ = 0.6f, int most = 6000);
    void avoid(const Avoid& a) { m_avoid = a; }
    State step(const PoliceGround& g, int squares);
    State state() const { return m_state; }
    void  stop() { m_state = Idle; }
    const std::vector<Vec3>& way() const { return m_way; }                      // from the first step to the last
    const Vec3& goal() const { return m_to; }
    int   opened() const { return m_done; }

private:
    struct Node { int x, z; float y, cost; int from; bool shut; };
    struct Open { float f; int node; bool operator<(const Open& o) const { return f > o.f; } };
    static uint64_t key(int x, int z, float y) { return ((uint64_t)(uint32_t)(x + 32768) << 40) ^ ((uint64_t)(uint32_t)(z + 32768) << 16) ^ (uint64_t)(uint32_t)((int)std::floor(y / 1.2f + 0.5f) + 512); }
    float ahead(float x, float y, float z) const;
    void  finish(const PoliceGround& g, int node);

    State m_state = Idle;
    Vec3  m_from, m_to;
    float m_r = 0.3f, m_near = 0.6f;
    int   m_most = 6000, m_done = 0, m_best = -1;
    float m_bestAway = 1e9f;
    Avoid m_avoid;
    std::vector<Node> m_node;
    std::vector<Open> m_open;
    std::unordered_map<uint64_t, int> m_by;
    std::vector<Vec3> m_way;
};

} // namespace pm
