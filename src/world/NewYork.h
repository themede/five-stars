// =============================================================================
//  NewYork.h - the large district: what stands where.
//
//  City.h's districts are lists of boxes written out by hand. This one is far too
//  big for that, so it is a layout - avenues, streets, two highways, a river, a
//  bridge, a park - and rules that fill the blocks between them the way the real
//  ones were filled: narrow lots on the side streets, big ones on the avenues,
//  tall in the middle, low at the edges.
//
//  Everything here is numbers and boxes. NewYorkRender.cpp makes it visible, and
//  which parts are loaded at any moment is decided there.
//  The design, with the measurements behind it, is in docs/city/NEW_YORK.md.
// =============================================================================
#pragma once
#include <vector>
#include "City.h"
#include "Highway.h"

namespace pm {

class RoadNet;
struct Shore;

// Every budget the district has. None of them is a fact about the district; they
// are what this machine was measured to afford.
struct NewYorkSettings {
    float nearLoad   = 210.0f;   // a block's facades are built inside this
    float nearDrop   = 270.0f;   // ... and released outside this
    float shadowFar  = 190.0f;   // blocks further than this cast no shadow
    float solidLoad  = 95.0f;    // boxes to collide with, around the player
    int   solidSlots = 1400;
    float farPlane   = 2200.0f;
    int   traffic    = 90;
    float trafficMin = 90.0f, trafficMax = 330.0f, trafficDrop = 400.0f;
    int   people     = 44;
};

namespace ny {
constexpr int   kAvenues = 6;
constexpr float kAvenueX[kAvenues] = { -600, -330, -60, 200, 430, 630 };
constexpr int   kStreets = 25;                 // number 15 is the crosstown highway
constexpr float streetZ(int k) { return -960.0f + 80.0f * (float)k; }
constexpr int   kCross = 15;
constexpr float kCrossZ = 240.0f;
constexpr float kDriveX = 705.0f;              // River Drive
constexpr float kRampOut = 23.0f;              // a ramp's foot, from the highway's centre
constexpr float kRampRun = 190.0f;             // ... and how far away it joins
constexpr float kShoreX = 765.0f;
constexpr float kIslandX = 1480.0f, kIslandR = 66.0f, kIslandY = 10.0f;
constexpr float kTowerX0 = 890.0f, kTowerX1 = 1250.0f;   // the bridge's two towers
constexpr float kDeckY = 7.0f;
constexpr float kHighwayLane = 3.6f, kMedian = 1.5f;

bool  wideStreet(int k);                       // two lanes each way
float streetHalf(int k);                       // centre line to building line
constexpr float kAvenueHalf = 12.0f;
const char* avenueName(int i);
void  streetName(int k, char* out, int n);
// The elevated railway stands over Third Avenue here (NyElevated): no trees, and
// lamp posts short enough to stand under the steel.
constexpr bool underElevated(float x, float z) { return x > 418.5f && x < 441.5f && z > -936.0f && z < 149.0f; }
// The park, in place of four blocks and the three streets between them.
constexpr float kParkX0 = -318.0f, kParkX1 = -72.0f, kParkZ0 = 411.0f, kParkZ1 = 709.0f;
}

enum class NyZone : int { Tower = 0, Midrise, Tenement, Brownstone, Warehouse, Park, Strip, Shore, Landmark };

// Whole blocks that carry one named building, made by hand in NyLandmark*.cpp.
// The rules lay the pavement and the street furniture there and nothing else.
enum class NySite : int { SpireTower = 0, Terminal, Library, CrownTower, GlassPlaza, Cathedral, Wedge, Museum, Courthouse, Market, Count };
struct NySiteAt { NySite site; int avenue, street; };          // block east of the avenue, north of the street
namespace ny {
constexpr NySiteAt kSites[(int)NySite::Count] = {
    { NySite::SpireTower, 2, 11 }, { NySite::Terminal, 2, 9 },  { NySite::Library, 1, 8 }, { NySite::CrownTower, 3, 8 },
    { NySite::GlassPlaza, 1, 6 },  { NySite::Cathedral, 2, 6 }, { NySite::Wedge, 2, 13 },  { NySite::Museum, 2, 18 },
    { NySite::Courthouse, 2, 2 },  { NySite::Market, 4, 5 } };
}

// What a wall is made of. Each is one mesh per block.
enum class NySkin : int { Brick = 0, Stone, Plaster, Metal, Wood, Pavement, Asphalt, Grass, Count };

struct NyBox {
    Vec3   center, half;
    Vec3   tint;
    NySkin skin = NySkin::Brick;
    bool   solid = true;          // something to walk into, not only to look at
    bool   roof = true;           // its top is a dark flat roof, not its wall
    bool   drawn = true;          // false: something else draws it
    bool   round = false;         // a drum with a cone on it
    bool   fence = false;         // bars, not a sheet
};

struct NyTree { Vec3 pos; float height, radius; int seed; };

struct NyBlock {
    float x0, z0, x1, z1;         // building line to building line
    float px0, pz0, px1, pz1;     // the paved part: out to the kerbs
    NyZone zone = NyZone::Tenement;
    float top = 0.0f;             // the tallest thing on it
    std::vector<NyBox>       boxes;
    std::vector<CityFacade>  facades;
    std::vector<CityFixture> fixtures;
    std::vector<CityLamp>    lamps;
    std::vector<NyTree>      trees;
    Vec3 centre() const { return Vec3(0.5f * (x0 + x1), 0, 0.5f * (z0 + z1)); }
    // Distance in the ground plane from a point to the block.
    float away(const Vec3& p) const;
};

struct NyLabel { const char* text; Vec3 pos; int rank; };     // for the map

// A rectangle of ground, seen from above.
struct NyRect {
    float x0, z0, x1, z1;
    bool has(float x, float z) const { return x > x0 && x < x1 && z > z0 && z < z1; }
};
// The ground floor of a house left out of its walls: NyShops builds the front and
// the room behind it. The house stands above, from `high` up.
struct NyShopLot { NyRect at; Vec3 out; float high; };

class NewYork {
public:
    // Roads first: everything else is placed around them.
    static void layRoads(RoadNet& net);
    static void setShore(Shore& s);
    static const char* placeName(const Vec3& p);

    void build(const RoadNet& net, uint32_t seed = 0x4E59u);

    const std::vector<NyBlock>& blocks() const { return m_blocks; }
    const NyBlock& site(NySite s) const { return m_blocks[(size_t)m_site[(int)s]]; }
    const Decks& decks() const { return m_decks; }
    const std::vector<CityLamp>& lamps() const { return m_lamps; }
    const std::vector<NyLabel>& labels() const { return m_labels; }

    // Boxes to collide with around p: the blocks', the highway's, the bridge's.
    // `rail` boxes are for people and bullets: a car asks Decks::hold instead.
    struct Solid { Vec3 center, half; Surface surface; bool deck; bool rail = false; };
    void solidsNear(const Vec3& p, float radius, std::vector<Solid>& out) const;
    // Every fixed solid's top, for feet. Trees and posts are left out.
    void standTops(StandTops& out) const;
    // More of them, from the parts of the district made elsewhere (NyDetail).
    void addSolids(const std::vector<Solid>& s) { m_extra.insert(m_extra.end(), s.begin(), s.end()); }
    // Holes in the pavement, and where there is room under the ground (NyDetail).
    void addUnder(const std::vector<NyRect>& cuts, const std::vector<NyRect>& vaults) { m_cuts = cuts; m_vaults = vaults; }
    const std::vector<NyRect>& cuts() const { return m_cuts; }
    const std::vector<NyRect>& vaults() const { return m_vaults; }
    const std::vector<NyShopLot>& shopLots() const { return m_shops; }
    void addLabels(const std::vector<NyLabel>& l) { m_labels.insert(m_labels.end(), l.begin(), l.end()); }
    // The bridge: towers, anchorages, the island. Drawn and collided with.
    const std::vector<NyBox>& landmarks() const { return m_marks; }

    static constexpr float kShore = ny::kShoreX;
    static Vec3  spawn();
    static float spawnYaw();
    static CityPad carPad();

    NewYorkSettings cfg;

private:
    struct Lot { float x0, z0, x1, z1; Vec3 out; bool corner; };
    void fillBlock(NyBlock& b, uint32_t seed);
    void house(NyBlock& b, const Lot& lot, NyZone zone, uint32_t& rng);
    void furnish(NyBlock& b, const RoadNet& net, uint32_t& rng);
    static void waterTower(NyBlock& b, const Vec3& at);
    void buildPark(NyBlock& b, uint32_t& rng);
    void buildStrip(NyBlock& b, uint32_t& rng);
    void buildShore(uint32_t& rng);
    void buildBridge();
    bool underDeck(float x0, float z0, float x1, float z1, float top) const;

    std::vector<NyBlock> m_blocks;
    int m_site[(int)NySite::Count] = {};
    std::vector<NyBox> m_marks;
    std::vector<Solid> m_extra;
    std::vector<NyRect> m_cuts, m_vaults;
    std::vector<NyShopLot> m_shops;
    int m_shopTurn = 0;
    std::vector<CityLamp> m_lamps;
    std::vector<NyLabel> m_labels;
    Decks m_decks;
};

} // namespace pm
