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
    int   solidSlots = 2000;
    float farPlane   = 2200.0f;
    int   traffic    = 260;
    float trafficMin = 80.0f, trafficMax = 270.0f, trafficDrop = 340.0f;
    float trafficRoom = 25.0f;              // metres of lane near the eye for each car
    int   people     = 44;
    int   streetFolk = 320;      // and the light ones, who have no body to bump into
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
constexpr float kIslandX = 1480.0f, kIslandR = 72.0f, kIslandY = 10.0f;
constexpr float kIslandDeck = 17.0f;           // the bridge goes on over the rock, its loop under it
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

// The second borough, across the river: low, wide and older. Its own grid, its own
// distances, a beach at its south end. Laid out in NewYork.cpp like the first; what
// is special in it is made by Kings*.cpp. x from the quay, z from the sand.
namespace kings {
constexpr float kBankX = 1900.0f, kBeachZ = -900.0f;       // the quay, the water's edge
constexpr float kBeachLen = 110.0f;                        // the sand's fall under water
constexpr float kEastX = 3600.0f;                          // the land goes on, out of sight
constexpr int   kAvenues = 5;
constexpr float kAvenueX[kAvenues] = { 1985, 2160, 2372, 2540, 2705 };
constexpr int   kStreets = 14;
constexpr float kStreetZ[kStreets] = { 885, 780, 670, 560, 450, 342, 138, 30, -80, -190, -300, -410, -520, -655 };
constexpr int   kParkway = 2, kMarket = 3;                 // avenues: trees down the middle; the shops
constexpr int   kAbove = 5;                                // the bridge comes in between this street and the next
constexpr float kPlazaZ = 240.0f;
constexpr float kMall = 8.0f;                              // the strip of trees in the parkway
// The bridge: where the rock's ramps and the borough's leave it, and where it is down.
constexpr float kRockJoinX = 1712.0f, kJoinX = 1945.0f, kDownX = 2172.0f, kDeckY = 8.5f;
constexpr float kRampOut = 23.0f;
// The dock cut into the waterfront, and the quays round it.
constexpr float kDockX = 2058.0f, kDockZ0 = -440.0f, kDockZ1 = -272.0f;
constexpr float kQuayX1 = 2148.0f, kQuayZ0 = -511.0f, kQuayZ1 = -199.0f;
// The boardwalk, and the pier off the end of the parkway.
constexpr float kWalkY = 1.2f, kWalkZ0 = -824.0f, kWalkZ1 = -800.0f, kWalkX0 = 1932.0f, kWalkX1 = 2760.0f;
constexpr float kPierX = 2372.0f, kPierHalf = 5.0f, kPierZ = -1085.0f;
constexpr float kFairX0 = 1996.0f, kFairX1 = 2352.0f, kFairZ0 = -797.0f, kFairZ1 = -666.0f;

bool  wideStreet(int k);
float avenueKerb(int a), avenueLine(int a);                // from the centre to the kerb, to the houses
float streetKerb(int k), streetLine(int k);
bool  crossing(int a, int k);                              // do these two meet?
const char* avenueName(int a);
const char* streetName(int k);
}

enum class NyZone : int { Tower = 0, Midrise, Tenement, Brownstone, Warehouse, Park, Strip, Shore, Landmark,
                          Loft, Frame, Shops, Flats, Quay, Fair };      // the second borough's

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

// What a wall is made of. Each is one mesh per block. The first eight are always
// there; what comes after has a tile of its own to bake, and see nyBase without it.
enum class NySkin : int { Brick = 0, Stone, Plaster, Metal, Wood, Pavement, Asphalt, Grass,
                          Terrazzo, Carpet, Lino, WallTile, Roofing, Brownstone, FaceBrick, Hexes, Sand, Soil,
                          BrickBurnt, BrickOrange, BrickWhite, BrickIron, BrickRoman,
                          Granite, RedGranite, RockFace, Marble, Travertine, Terracotta, BoardConcrete, Pebbled,
                          WalkOld, WalkDark, Bluestone,
                          Clapboard, Shingles, Vinyl, Planks, Staves,
                          Ironwork, Patina, Bronze, Spangled, ZincSheet, TreadPlate,
                          KerbStone, SilverRoof, Ballast, Stucco, CinderBlock, Hoarding,
                          AwningCloth, Enamel, SignBoard, SheetLino, Herringbone, PressedTin, DropCeiling, HexMosaic,
                          Varnished, Softwood, Brushed, Chrome, GoldLeaf, Paper, Linen, Hide,
                          RoofShingle, BrickPave, Moulded,
                          SteelPaint, WallPaint, StripePaper, Damask, Rust, Velvet, SlateRoof, PierTimber, RoadSlab, WetSand,
                          Setts, RollGate,
                          Screed, BlackMarble, GreenMarble, QuarryTile, FigureCarpet, BrightCopper, BlackRubber, Wicker, Wainscot, DressedStone, BrushPaint,
                          FloorStrip, RugField, Baize, SlateBoard, Burlap, SienaMarble, RoseMarble, PlySheet, Tarpaulin,
                          Woods, RivetPlate, QuiltSteel, BlackBag, Pavers, Gravel, Corrugated, Count };
// Which of the first eight stands in where the tile was not baked.
constexpr NySkin nyBase(NySkin s) {
    switch (s) {
    case NySkin::Terrazzo: case NySkin::Lino:                               return NySkin::Stone;
    case NySkin::KerbStone: case NySkin::SheetLino:                         return NySkin::Stone;
    case NySkin::Hoarding: case NySkin::SignBoard: case NySkin::Herringbone: case NySkin::Varnished: case NySkin::Softwood: return NySkin::Wood;
    case NySkin::RivetPlate: case NySkin::QuiltSteel: case NySkin::Corrugated: return NySkin::Metal;
    case NySkin::Pavers: case NySkin::Gravel:                               return NySkin::Pavement;
    case NySkin::Woods:                                                     return NySkin::Grass;
    case NySkin::Brushed: case NySkin::Chrome: case NySkin::GoldLeaf:       return NySkin::Metal;
    case NySkin::SteelPaint: case NySkin::Rust: case NySkin::RollGate:      return NySkin::Metal;
    case NySkin::Setts:                                                     return NySkin::Stone;
    case NySkin::PierTimber: case NySkin::Wainscot: case NySkin::BrushPaint: case NySkin::FloorStrip: case NySkin::PlySheet: return NySkin::Wood;
    case NySkin::Screed:                                                    return NySkin::Pavement;
    case NySkin::SienaMarble: case NySkin::RoseMarble: case NySkin::DressedStone: case NySkin::BlackMarble: case NySkin::GreenMarble: case NySkin::QuarryTile: return NySkin::Stone;
    case NySkin::BrightCopper:                                              return NySkin::Metal;
    case NySkin::RugField: case NySkin::Baize: case NySkin::SlateBoard: case NySkin::Burlap: case NySkin::Tarpaulin: case NySkin::BlackBag:
    case NySkin::FigureCarpet: case NySkin::BlackRubber: case NySkin::Wicker: return NySkin::Plaster;
    case NySkin::RoadSlab:                                                  return NySkin::Asphalt;
    case NySkin::WallPaint: case NySkin::StripePaper: case NySkin::Damask: case NySkin::Velvet: case NySkin::SlateRoof: case NySkin::WetSand:
    case NySkin::Paper: case NySkin::Linen: case NySkin::Hide: case NySkin::RoofShingle: case NySkin::Moulded: return NySkin::Plaster;
    case NySkin::SilverRoof: case NySkin::Ballast: case NySkin::Stucco: case NySkin::CinderBlock: case NySkin::AwningCloth:
    case NySkin::Enamel: case NySkin::PressedTin: case NySkin::DropCeiling: case NySkin::HexMosaic:
    case NySkin::Carpet: case NySkin::WallTile: case NySkin::Roofing: case NySkin::Brownstone:
    case NySkin::Sand: case NySkin::Soil:                                   return NySkin::Plaster;
    case NySkin::FaceBrick: case NySkin::BrickBurnt: case NySkin::BrickOrange: case NySkin::BrickWhite:
    case NySkin::BrickIron: case NySkin::BrickRoman:                        return NySkin::Brick;
    case NySkin::Granite: case NySkin::RedGranite: case NySkin::RockFace: case NySkin::Marble: case NySkin::Travertine:
    case NySkin::Terracotta: case NySkin::BoardConcrete: case NySkin::Pebbled: return NySkin::Stone;
    case NySkin::Hexes: case NySkin::WalkOld: case NySkin::WalkDark: case NySkin::Bluestone: case NySkin::BrickPave: return NySkin::Pavement;
    case NySkin::Clapboard: case NySkin::Shingles: case NySkin::Vinyl: case NySkin::Planks: case NySkin::Staves: return NySkin::Wood;
    case NySkin::Ironwork: case NySkin::Patina: case NySkin::Bronze: case NySkin::Spangled: case NySkin::ZincSheet: case NySkin::TreadPlate: return NySkin::Metal;
    default:                                                                return s;
    }
}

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

// A house of the second borough, for whoever draws its porch, its shop or its roof.
struct KingsHouse {
    NyZone kind;                  // Brownstone, Frame, Shops, Flats, Loft, Tenement
    NyRect at;                    // its walls
    Vec3   out;                   // the way its front looks
    float  high;                  // to the eaves
    float  front;                 // from the front wall to the building line
    Vec3   tint;
    int    look;                  // a number to choose by, 0..9999
    bool   corner;
    NySkin skin;                  // what its walls are of
};

class NewYork {
public:
    // Roads first: everything else is placed around them.
    static void layRoads(RoadNet& net);
    static void setShore(Shore& s);
    static const char* placeName(const Vec3& p);
    // Names of ground that a part brings along (Halcyon Shore): asked first, null where it knows nothing.
    inline static const char* (*partPlace)(const Vec3&) = nullptr;

    void build(const RoadNet& net, uint32_t seed = 0x4E59u);

    const std::vector<NyBlock>& blocks() const { return m_blocks; }
    // The flat lawn over exactly this ground is not to be drawn: a grown one is.
    void hideLawn(const NyRect& r);
    // The second borough's, kept apart: a part written for the first never sees them.
    const std::vector<NyBlock>& kings() const { return m_kings; }
    const std::vector<KingsHouse>& kingsHouses() const { return m_houses; }
    std::vector<const NyBlock*> allBlocks() const;
    // The land as rectangles, for the map and the ground under everything.
    static std::vector<NyRect> land();
    const NyBlock& site(NySite s) const { return m_blocks[(size_t)m_site[(int)s]]; }
    const Decks& decks() const { return m_decks; }
    const std::vector<CityLamp>& lamps() const { return m_lamps; }
    // Those that stand on a post of their own on the ground: the lights of a highway hang
    // from masts on its deck, and a post for them would come up through the road.
    std::vector<CityLamp> posts() const {
        std::vector<CityLamp> out;
        for (const CityLamp& l : m_lamps) if (m_decks.ceiling(l.pos.x, l.pos.z, 0.5f) > l.pos.y) out.push_back(l);
        return out;
    }
    const std::vector<NyLabel>& labels() const { return m_labels; }

    // Boxes to collide with around p: the blocks', the highway's, the bridge's.
    // `rail` boxes are for people and bullets: a car asks Decks::hold instead.
    struct Solid { Vec3 center, half; Surface surface; bool deck; bool rail = false;
                   bool thing = false; };        // stands on a foot of its own under its centre, and can be knocked off it (StreetKinds.h)
    void solidsNear(const Vec3& p, float radius, std::vector<Solid>& out) const;
    // Every fixed solid's top, for feet. Trees and posts are left out.
    void standTops(StandTops& out, bool lifted = false) const;       // lifted: on the hills of NyRelief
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
    void buildKings(uint32_t seed);
    void kingsHouse(NyBlock& b, const Lot& lot, NyZone zone, uint32_t& rng);
    void kingsRow(NyBlock& b, float from, float to, float line, const Vec3& out, NyZone zone, uint32_t& rng);
    void kingsKerbs(NyBlock& b, uint32_t& rng);
    void kingsQuays(uint32_t seed);
    bool underDeck(float x0, float z0, float x1, float z1, float top) const;

    std::vector<NyBlock> m_blocks, m_kings;
    std::vector<KingsHouse> m_houses;
    bool m_noShops = false;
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
