// =============================================================================
//  NySeasonsPlan.h - where the seasons may put things. For NySeasons*.cpp only.
//
//  Two halves. A Survey reads the district the way a decorator would walk it: the fronts
//  of houses with their doors, shop windows and rows of panes, the pavements, the posts,
//  the trees, the parked cars. A Planner then takes wishes: "one of these four places, for
//  this", each with the room it needs. All wishes are held against every triangle of the
//  district at once, then granted in the order they were made. So a rule may be generous,
//  and whatever another part of the city puts somewhere tomorrow is stepped around.
// =============================================================================
#pragma once
#include <unordered_map>
#include "NySeasonsKit.h"

namespace pm {
namespace nyseason {

struct Span { float mid, half; };

// A wall that looks on a street, or into a yard.
struct Wall {
    Vec3  at, out;                 // its foot in the middle, on the plane of the wall
    float yaw = 0, half = 0, y0 = 0, high = 0;       // y0: where it begins, over a shop made elsewhere
    CityFacade::Kind kind = CityFacade::Brownstone;
    int   variant = 0;
    NyZone zone = NyZone::Tenement;
    bool  front = false;           // has the door
    bool  rear = false;
    bool  upper = false;           // no door and no shop of the usual kind
    bool  kings = false, avenue = false, dark = false;       // dark: the elevated line runs before it
    float gap = 0.0f;              // from the wall to the building line
    float pave = 4.0f;             // from the building line to the kerb
    int   cols = 0, floors = 0;    // its windows, by the rule of CityRender::facade
    float dx = 0, w = 0, h = 0, base = 0, step = 0, balcony = 1e9f;
    int   panes = 0;
    Span  pane[2] = {};            // its shop windows
    uint32_t seed = 1;
    float x(int i) const { return dx * ((float)i - .5f * (float)(cols - 1)); }
    float y(int row) const { return base + step * ((float)row + .5f); }
    Vec3  right() const { return Vec3(out.z, 0, -out.x); }
    Vec3  p(float a, float b, float c) const { return at + right() * a + out * c + Vec3(0, b, 0); }
    bool  stoop() const { return front && !upper && kind == CityFacade::Brownstone; }
};
// One side of a block: a pavement, the kerb at 0.
struct Kerb {
    const NyBlock* block = nullptr;
    Vec3  from, along, in;
    float len = 0, wide = 0;
    bool  avenue = false, kings = false, dark = false;
    uint32_t street = 0;           // the same for both sides of a road and all its blocks
    Vec3  p(float d, float i, float y = 0) const { return from + along * d + in * i + Vec3(0, y, 0); }
    float yawAlong() const { return std::atan2(along.x, along.z); }
    float yawIn() const { return std::atan2(in.x, in.z); }
    float yawOut() const { return std::atan2(-in.x, -in.z); }
};
struct Post { Vec3 at; float high = 0; int kerb = -1; };
struct Tree { Vec3 at; float high = 0, wide = 0; uint32_t seed = 1; int kerb = -1; bool park = false; int8_t kind = -1; };      // kind: a TreeKind
struct Parked { Vec3 at; float yaw = 0, high = 0, halfWide = 0, halfLong = 0; uint32_t seed = 1; };
struct Yard {
    Vec3 at, out;
    float yaw = 0, half = 0, front = 0, high = 0;
    Vec3 porch;
    uint32_t seed = 1;
}; // a house of wood in Kings, its porch and its grass
struct Roof { float x0, z0, x1, z1, y; Vec3 out; NyZone zone; uint32_t seed; };

struct Survey {
    void read(const NewYork& city, const NyDetail& detail);
    // The wall that faces a point of this one across the street, or across a yard.
    const Wall* opposite(const Wall& w, float along, float high, float most) const;
    std::vector<Wall> walls, rears;
    std::vector<Kerb> kerbs;
    std::vector<Post> posts;
    std::vector<Tree> trees;
    std::vector<Parked> cars;
    std::vector<Yard> yards;
    std::vector<Roof> roofs;
    const NewYork* city = nullptr;
private:
    std::unordered_map<int, std::vector<int>> m_byPlane;
    void wallsOf(const NyBlock& b, bool kings);
    void index();
    static int key(float plane, int axis) { return ((int)std::floor(plane / 8.0f) + 1000) * 4 + axis; }
};

// What may be in the way.
enum Bar : uint32_t {
    BarPart = 1,
    BarBody = 2,
    BarTree = 4,
    BarPost = 8,
    BarFixture = 16,
    BarDoor = 32,
    BarCut = 64,
    BarCorner = 128,
    BarCar = 256,
    BarRoad = 512,
    BarStanding = BarPart | BarBody | BarTree | BarPost | BarFixture | BarDoor | BarCut | BarCorner | BarCar | BarRoad,
    BarHanging = BarPart | BarBody,
    BarWalk = BarPart | BarBody | BarTree | BarPost | BarFixture | BarCut | BarCar | BarRoad
};
struct Space { Vec3 lo, hi; };

class Planner {
public:
    explicit Planner(const NewYork& city) : m_city(city) {}
    // Wishes made after this belong together: at most `take` of them are granted, first come first.
    void any(int take = 1);
    // `bars`: what it must be clear of. `walk`: the side a way of 1.6 m must stay free on
    // (+1 in front of it, -1 behind it, 0 none). `room`: instead of the maker's own.
    void ask(const SeasonPlace& p, uint32_t bars, int walk = 0, const SeasonRoom* room = nullptr);
    // Never mind the district: it lies on something known. Still not on our own things.
    void put(const SeasonPlace& p) { any(); ask(p, 0); }
    void bar(const Space& s, uint32_t kind);
    void grant(const Survey& s, const NyDetail& d, std::vector<SeasonPlace>& out);
    int  asked() const { return (int)m_wishes.size(); }
    static Space spaceOf(const SeasonPlace& p, const SeasonRoom& r);
private:
    struct Wish { SeasonPlace p; Space room, way; uint32_t bars; int group; bool walks, hit; };
    struct Own { Space s; SeasonSet set; bool way, stands; };
    void hold(const Vec3& lo, const Vec3& hi, uint32_t kind);
    void holdParts(const NyDetail& d);
    static int64_t cell(float x, float z) { return ((int64_t)std::floor(x / 6.0f) << 32) ^ (int64_t)(uint32_t)(int)std::floor(z / 6.0f); }
    const NewYork& m_city;
    std::vector<Wish> m_wishes;
    std::vector<int> m_take;
    std::vector<std::pair<Space, uint32_t>> m_bars;
    std::unordered_map<int64_t, std::vector<int>> m_grid;
};
// Do two sets ever hang on the same day?
bool seasonsMeet(SeasonSet a, SeasonSet b);

// The rules, set by set (NySeasonsPlaces.cpp) and the great squares (NySeasonsSquares.cpp).
void squareRules(const Survey& s, Planner& p, const NyDetail& d, SeasonSquares& out, uint32_t seed);
void streetRules(const Survey& s, Planner& p, const SeasonSquares& q, uint32_t seed);

inline uint32_t mix(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15;
    h *= 3266489917u;
    h ^= h >> 13;
    return h ? h : 1u;
}
inline float chance(uint32_t a, uint32_t b) { return (float)(mix(a, b) >> 8) / 16777216.0f; }
inline SeasonPlace placeOf(SeasonItem i, SeasonSet set, const Vec3& pos, float yaw, const Vec3& size, uint32_t seed) {
    SeasonPlace p;
    p.item = i;
    p.set = set;
    p.pos = pos;
    p.yaw = yaw;
    p.size = size;
    p.seed = seed;
    return p;
}

} // namespace nyseason
} // namespace pm
