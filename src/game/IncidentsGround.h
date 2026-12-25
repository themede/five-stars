// =============================================================================
//  IncidentsGround.h - where on the pavement something can happen, and the way from
//  there to anywhere else on foot.
//
//  WalkNet knows which pavement leads where, but its line runs through lamp posts and
//  stairs. Here every stretch of it is felt out once, when it is first needed: at each
//  metre the free room to either side. A way is then a line inside that room, and a
//  place for a scene is a stretch with enough of it.
//
//  Units: metres. A pavement's `in` points to the houses, `along` down the street.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "../world/NewYork.h"
#include "../world/NyDetail.h"
#include "../world/StandTops.h"

namespace pm {
class RoadNet;
class WalkNet;

// What a scene needs under it and beside it.
enum class IncidentSpot : int {
    Pavement = 0,                  // a stretch with room for a few people
    Wall,                          // ... and the flat front of a house behind it
    Kerb,                          // ... and a lane at the kerb something can stand in
    Corner,                        // at a crossing with a light: `over` is the other side
    Broad,                         // the same over a road of four lanes
    Shop,                          // before a shop of a kind asked for
    Tree,                          // under a street tree: `post` is its trunk
    Station,                       // by the stairs of the subway
    Count
};

struct IncidentPlace {
    IncidentSpot kind = IncidentSpot::Pavement;
    Vec3  at;                      // the middle of the free strip
    Vec3  along = Vec3(0, 0, 1), in = Vec3(1, 0, 0);
    float toWall = 1.0f, toKerb = 1.0f;                   // how far from `at` a body can go either way
    bool  walled = false;
    Vec3  road;                    // the middle of the lane at the kerb
    float roadYaw = 0.0f;          // the way it runs
    Vec3  over, post;
    float high = 0.0f;             // of the tree
    int   crossing = -1, shop = -1;                       // WalkNet's; a ShopKind
    NyZone zone = NyZone::Tenement;
    std::string name;              // of the shop
    Vec3 p(float a, float i) const { return at + along * a + in * i; }
    float yaw() const { return std::atan2(along.x, along.z); }
    float yawIn() const { return std::atan2(in.x, in.z); }
    float yawOut() const { return std::atan2(-in.x, -in.z); }
};

class IncidentGround {
public:
    void init(const NewYork& city, const RoadNet& roads, const StandTops& tops, const NyDetail* detail, const WalkNet& walk);
    bool ready() const { return m_walk != nullptr; }

    // A body of this radius fits here; nothing at the height of a body is in it.
    bool free(const Vec3& p, float r = kBody) const;
    bool line(const Vec3& a, const Vec3& b, float r = kBody) const;
    bool settle(Vec3& p, float r, float within) const;    // to the nearest free place
    bool paved(const Vec3& p) const;                      // not a roadway
    // On foot from one place to another: pavements, corners and crossings. `weave` 0..1 swings from side to side.
    bool path(const Vec3& from, const Vec3& to, std::vector<Vec3>& out, float weave = 0.0f);
    // Away from somebody, for about `metres`, wherever that leads.
    bool flight(const Vec3& from, const Vec3& threat, float metres, uint32_t& rng, std::vector<Vec3>& out);
    // Somewhere of this kind between two distances from `around`. Looks at a few places a call: ask again.
    bool find(IncidentSpot kind, const Vec3& around, float least, float most, uint32_t& rng, IncidentPlace& out, uint32_t shops = ~0u);
    NyZone zone(const Vec3& p) const;                     // of the nearest block
    // "44th Street, by Madison Avenue"
    std::string where(const Vec3& p) const;
    bool safeToCross(int crossing) const;                 // the cars there have a red light
    const WalkNet& walk() const { return *m_walk; }
    const RoadNet& roads() const { return *m_roads; }
    // One more stretch near here is worked out ahead, so that a long way does not have to do them all at once.
    void warm(const Vec3& p);
    size_t felt() const { return m_felt; }                // stretches worked out so far

    static constexpr float kBody = 0.30f;

private:
    struct Room { float lo, hi; };                        // to the right of the line from a to b
    struct Lane { std::vector<Room> at; float step = 1.0f; bool known = false, through = false; };
    struct Block { float x0, z0, x1, z1; };
    struct Post { Vec3 pos; float high; };
    struct Front { Vec3 pos; int kind; const char* name; };

    static int cell(float v) { return (int)std::floor(v * .25f); }
    static int64_t key(int x, int z) { return ((int64_t)x << 32) ^ (uint32_t)z; }
    void add(const Block& b);
    const Lane& lane(int edge);
    void feel(int edge, Lane& l) const;
    void ride(int edge, bool back, float weave, float& phase, std::vector<Vec3>& out, float from = 0.0f, float to = 1.0f);
    int  nearEdge(const Vec3& p, float& t) const;
    bool local(const Vec3& from, const Vec3& to, std::vector<Vec3>& out) const;
    bool route(int from, float tf, int to, float tt, const std::vector<int>& shut, std::vector<int>& nodes) const;
    bool stretch(int edge, float s, IncidentSpot kind, IncidentPlace& out);
    Vec3 inward(int edge) const;
    static void push(std::vector<Vec3>& out, const Vec3& p) { if (out.empty() || lengthXZ(out.back() - p) > .05f) out.push_back(p); }

    const NewYork* m_city = nullptr;
    const RoadNet* m_roads = nullptr;
    const StandTops* m_tops = nullptr;
    const WalkNet* m_walk = nullptr;
    std::unordered_map<int64_t, std::vector<Block>> m_cells;
    std::unordered_map<int64_t, std::vector<int>> m_edgesAt, m_blocksAt;     // by 64 m squares
    std::vector<const NyBlock*> m_blocks;
    std::vector<std::vector<int>> m_joins;                // edges at each node
    std::vector<Lane> m_lanes;
    std::vector<Post> m_trees;
    std::vector<Front> m_fronts;
    std::vector<Vec3> m_stairs;
    std::vector<int> m_cold;                              // not worked out yet, the nearest last
    int64_t m_coldAt = -1;
    size_t m_felt = 0;
};

} // namespace pm
