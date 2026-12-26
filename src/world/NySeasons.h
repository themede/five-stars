// =============================================================================
//  NySeasons.h - the streets change with the calendar.
//
//  Thirteen sets of decoration go up and come down by date over both boroughs: lights
//  across the streets, wreaths, a great tree above an ice rink, snow along the kerbs,
//  blossom, parasols, bunting, leaves, pumpkins, lanterns, posters, pennants.
//
//  What is kept is a plan: some tens of thousands of places, each a line of numbers
//  (what, where, how big, from which day to which). The plan is made once, by rules,
//  from what the district already is, and never puts one thing on another. Triangles
//  exist only near the player: things are sorted into layers that are seen from different
//  distances, a layer is cut into cells of 40 to 200 m, and a worker thread builds a cell
//  when it comes near and has anything up today: roughly at first, finely from 18 to 42 m
//  on. So a year costs what a day does.
//
//  Nothing appears before the player's eyes. A thing whose day has come goes up when he
//  is not looking at it, or a crew with a ladder comes and puts it up (crew()). Snow has
//  no moment at all: it rises out of the ground and sinks back.
//
//      seasons.init(city, net, detail, tops);   // before the parts are emptied
//      each frame:  seasons.update(feed, dt);   // then each(), solids(), lamps(), crew()
//
//  relief: the plan is flat, like the district's: places(), squares() and crew() are on it.
//  Triangles, solids and lamps are lifted when a cell is built, so each(), solids() and
//  lamps() are where they are in the world. The eye in the feed is the world's too.
//
//  Units: metres, seconds, hours 0..24. Day 0 is a Monday, the first of January; a year
//  has 365 days, as in src/game/CityEvents.h.
// =============================================================================
#pragma once
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>
#include "NyDetail.h"
#include "StandTops.h"

namespace pm {
class RoadNet;

enum class SeasonSet : uint8_t {
    Holiday = 0,                   // lights, wreaths, firs, shop windows, the great tree and its rink
    Snow,                          // by the weather, not by the date
    YearEnd,                       // one night: a ball comes down a mast
    Lunar,                         // lanterns and red banners in the old streets of the east side
    Blossom, Rainbow, Harbour,     // spring; a week of colours; the hot months
    National,                      // bunting, fans, long tables
    Leaves, Pumpkins, Harvest,     // autumn; its last week of October; the week of the turkey
    Election, Title,               // posters; pennants, in a year the ball team has won
    Count
};
constexpr int kSeasonSets = (int)SeasonSet::Count;

struct SeasonInfo {
    const char* name;
    const char* what;              // one line, for a notebook
    int   first, last;             // days of the year; first > last: over New Year
    int   rise, fall;              // over how many days it goes up from `first`, comes down after `last`
};
const SeasonInfo& seasonInfo(SeasonSet s);

// ---- the calendar: pure functions of the day ----------------------------------------
int   seasonYearDay(int day);                          // 0..364
int   seasonYear(int day);
bool  seasonTitleYear(int year);                       // the Lanterns have won the pennant
// How much of a set is up on a day, 0..1; and whether the thing with this number is.
float seasonShare(SeasonSet s, int day);
bool  seasonUp(SeasonSet s, uint32_t seed, int day);
// What a street tree looks like: a tint for its crown and how much of it is left, 0..1.
// `tint` says it in one colour, for whoever has no better; a crown whose leaves are drawn turns
// them one by one: `green` is the tint of those still green, `turned` how far it has gone, 0..1.
struct SeasonCrown { Vec3 tint = Vec3(1, 1, 1); float full = 1.0f; Vec3 green = Vec3(1, 1, 1); float turned = 0.0f; };
SeasonCrown seasonCrown(int day, uint32_t tree);
int seasonPaint(uint32_t tree);                        // which of five colours it turns to: treeKindOf() wants it
// For Weather::setTemperatureBias: degrees against the presets' 20 C; and how much a
// day calls for snow, 0..1.
float seasonChill(int day);
float seasonSnowWish(int day);
// Invented people and what they promise. `which` 0 or 1 in any year.
struct SeasonCandidate { const char* name; const char* short_; const char* says; Vec3 a, b; };
const SeasonCandidate& seasonCandidate(int year, int which);
constexpr const char* kSeasonTeam = "LANTERNS";

// ---- the plan -----------------------------------------------------------------------
// Everything there is. The builder of each, and the space it needs, are in the file named.
enum class SeasonItem : uint8_t {
    // ---- NySeasonsWinter.cpp ----
    LightString = 0,               // across a street: x along it, size.x half its span, size.y the sag
    LightMotif,                    // the same with a figure of light in the middle
    PostGarland, PostFigure,       // round a lamp post; a figure on a bracket at 4.6 m
    DoorWreath, WallWreath,
    ShopSwag,                      // a garland over a shop front, size.x half as long
    PaneBulbs,                     // bulbs round a shop's panes
    WindowCandles, StoopFirs, TrunkLights, CrownLights, YardFigure, RoofSleigh,
    // ---- NySeasonsWindows.cpp ----
    WindowScene,                   // a lit stage against a shop's glass; seed says which of nine
    // ---- NySeasonsSquare.cpp ----
    GreatTree, GreatLights, Rink, SkateHut, MarketHut, FirLot, SingersSteps, Menorah, Kinara, GiftHeap,
    // ---- NySeasonsSnow.cpp ----
    KerbRidge, CornerHeap, WallDrift, StepSnow, SillSnow, AwningSnow, CarSnow, CapSnow, CrownSnow, Icicles, Slush, Snowman, SledTrack, SnowFort,
    // ---- NySeasonsSpring.cpp ----
    CrownBlossom, PitTulips, TulipTub, FlowerBox, OpenWindow, Petals, WashLine, CleaningCart, NestBox, RowDaffodils,
    // ---- NySeasonsSummer.cpp ----
    HydrantOpen_, CafeParasol, RoofPool, RoofLounge, RoofGrill, IceVan, LemonTable, PaddlePool, WindowFan, DeckChairs,
    BuntingAcross, WindowFanCloth, StoopFlags, PostFlags, LongTable, GrillDrum,
    ColourAcross, ColourPost, ColourSwag, BalloonArch, ColourSheet,
    // ---- NySeasonsAutumn.cpp ----
    LeafDrift, LeafCarpet, LeafHeap, LeafSacks, CrownLeaves, HayBales, CornSheaf, LeafWreath, HarvestBoard, PieTable,
    // ---- NySeasonsFright.cpp ----
    StoopPumpkins, PumpkinPile, Web, WallSpider, Bones, TreeGhosts, WallBats, YardStones, StrawMan, Cauldron,
    // ---- NySeasonsFeast.cpp ----
    LanternString, LanternPair, KnotBanner, OrangeTubs, PaperDrift, SweetStall, DrumStand,
    BallMast, YearFigures, NightPens, PartyStall,
    BannerAcross, PosterRow, YardSigns, VoteTable, VoteSign,
    PennantAcross, TeamPost, TeamSheet, KerbPaint, GiantCap, ScarfStall,
    Count
};
constexpr int kSeasonItems = (int)SeasonItem::Count;

// How far a thing is seen, and whether it lies there by degrees.
enum class SeasonLayer : uint8_t {
    Tall = 0,                      // the great tree, the mast: 900 m
    Hung,                          // over a street: 165 m
    Stand,                         // 100 m
    Small,                         // 52 m
    Ridge, Cap, Frost,             // ploughed snow, snow on things, icicles
    Fallen,                        // leaves and petals
    Count
};
constexpr int kSeasonLayers = (int)SeasonLayer::Count;
float seasonRange(SeasonLayer l);

struct SeasonPlace {
    Vec3  pos;                     // on the ground, or where it is fixed
    float yaw = 0.0f;              // its z looks this way
    Vec3  size;                    // half length along x, height, depth: each builder says which it reads
    uint32_t seed = 1;
    SeasonItem item = SeasonItem::LightString;
    SeasonSet  set = SeasonSet::Holiday;
    int8_t     leaf = -1;          // whose leaves these are: a TreeKind, -1 a street of all kinds
    Vec3 fwd() const { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
    Vec3 right() const { return Vec3(std::cos(yaw), 0, -std::sin(yaw)); }
    Vec3 p(float x, float y, float z) const { return pos + right() * x + fwd() * z + Vec3(0, y, 0); }
};
// The room a place takes, in its own axes: x0..x1, y0..y1, z0..z1.
struct SeasonRoom { float x0, x1, y0, y1, z0, z1; };
struct SeasonMake {
    const char* name;
    SeasonLayer layer;
    bool  stands;                  // on the ground, in the way of feet
    bool  onRoad;                  // hangs or lies over a roadway by right
    SeasonRoom (*room)(const Vec3& size);
};
const SeasonMake& seasonMake(SeasonItem i);
// The geometry of one place, in the world, added to `part`. Solids and lamps go to `out`.
// `day`: candles are lit one an evening, the figures of a year change with it.
// `rough`: as it looks from fifty metres off and more, for a third of the triangles.
void seasonBuild(const SeasonPlace& p, NyPart& part, NyDetail& out, int day, bool rough = false);
bool seasonDaily(SeasonItem i);                        // another day, other triangles

// The great open places, for whoever stages something on them (src/game/NySeasonsLife).
struct SeasonSquare {
    bool  good = false;
    const char* name = "";
    Vec3  at;                      // middle of the ice, or of the free floor
    float yaw = 0.0f;
    float hx = 0.0f, hz = 0.0f;    // half the floor
    Vec3 p(float x, float y, float z) const {
        return at + Vec3(std::cos(yaw), 0, -std::sin(yaw)) * x + Vec3(std::sin(yaw), 0, std::cos(yaw)) * z + Vec3(0, y, 0);
    }
};
struct SeasonSquares {
    SeasonSquare rink[2];          // Hamilton Green and Kings Plaza; the tree stands at +z of the ice
    SeasonSquare firs;             // where firs are sold
    SeasonSquare mast;             // the foot of the building the ball comes down on; `at` is in the crowd
    Vec3  ball;                    // the foot of the mast, on the roof
    SeasonSquare lunar;            // where the dragon turns
};

// ---- what comes out ------------------------------------------------------------------
struct SeasonPatch {
    NyPart   part;                 // in the world's space
    Vec3     lo, hi;
    uint32_t id = 0;               // stays while the patch is near
    uint32_t version = 0;          // another number: other triangles
    SeasonLayer layer = SeasonLayer::Stand;
    float    range = 0.0f;
    float    drop = 0.0f;          // metres it is lowered by now: snow that has not fallen yet
    bool     moves = false;        // on something that drives: `part` is in its own axes, `at` says where
    Mat4     at = Mat4::identity();
    int      day = 0;              // for whoever made it
};
// Somebody has to put this up, or take it down, in the player's sight.
struct SeasonCrew {
    int   place = -1;              // into places(); -1: nobody at work
    bool  up = true;               // false: taking down
    float done = 0.0f;             // 0..1
    Vec3  at;                      // the thing itself
    Vec3  stand;                   // the foot of the ladder
    float yaw = 0.0f;              // towards the thing
    bool  walking = false;         // on the way to the next one, 'stand' moves
};

struct SeasonFeed {
    int   day = 0;                 // whole days since the game's first
    float hour = 12.0f;
    Vec3  eye, fwd = Vec3(0, 0, 1);
    float cosView = 0.5f;          // the cosine of half the picture's diagonal, or less
    float snow = 0.0f;             // Weather::snowCover, 0..1
    float warm = 10.0f;            // degrees: how fast old ridges go
};

class NySeasons {
public:
    NySeasons();
    ~NySeasons();
    NySeasons(const NySeasons&) = delete;
    NySeasons& operator=(const NySeasons&) = delete;

    // The places along the kerbs where a car may stand (SeasonCarSnow::kerbs), before init(): nothing
    // else is put there, and who sweeps a roof has somewhere to stand. Their snow is made in SeasonCarSnow.
    void park(std::vector<SeasonPlace> kerbs) { m_kerbs = std::move(kerbs); }
    void init(const NewYork& city, const RoadNet& net, const NyDetail& detail, const StandTops& tops, uint32_t seed = 0x5EA5u);

    void update(const SeasonFeed& f, float dt);
    // As if the player had just come here, on this day: everything where it belongs.
    void settle(const SeasonFeed& f);

    const std::vector<SeasonPlace>& places() const { return m_places; }
    const SeasonSquares& squares() const { return m_squares; }

    // The layers of cells that are near and have something up. They live until the next update.
    void each(const std::function<void(const SeasonPatch&)>& f) const;
    // Within 90 m of the eye, new whenever solidsVersion() is.
    const std::vector<NewYork::Solid>& solids() const { return m_solids; }
    uint32_t solidsVersion() const { return m_solidsVersion; }
    const std::vector<CityLamp>& lamps() const { return m_lamps; }
    const SeasonCrew& crew() const { return m_crew; }
    // Is this place dressed now? Far off it is what the date says.
    bool  isUp(int place) const;
    // The player has done it himself: bought the fir, put the head on.
    void  force(int place, bool up);
    void  release(int place);                               // the date decides again
    float ridge() const { return m_ridge; }                 // how much ploughed snow there is, 0..1
    float cap() const { return m_cap; }

    bool  threaded = true;           // false: builds inside update(), for a test
    struct Stats { int places = 0, cells = 0, patches = 0, jobs = 0; size_t tris = 0; float planMs = 0.0f, bakeMs = 0.0f; };
    const Stats& stats() const { return m_stats; }

private:
    struct Cell { int x = 0, z = 0, layer = 0; std::vector<int> in; };
    struct Near;                     // one layer of one cell, while it is near
    struct Job;
    void sort();
    int  cellOf(const SeasonPlace& p) const;
    float away(const Cell& c) const;
    void load(const SeasonFeed& f);
    void turn(const SeasonFeed& f, float dt);
    void ask(Near& n);
    void take(bool wait);
    void gather();
    void lower();
    void worker();
    void bake(Job& j) const;
    bool wants(int place) const;
    bool seen(const SeasonFeed& f, const SeasonPlace& p, SeasonLayer l) const;

    std::vector<SeasonPlace> m_places, m_kerbs;
    std::vector<int8_t> m_forced;                           // -1 no, 0 down, 1 up
    std::vector<Cell> m_cells;
    std::unordered_map<int64_t, int> m_cellAt;
    SeasonSquares m_squares;
    std::vector<std::unique_ptr<Near>> m_near;
    std::vector<NewYork::Solid> m_solids;
    std::vector<CityLamp> m_lamps;
    uint32_t m_solidsVersion = 1, m_nextId = 1;
    SeasonCrew m_crew;
    int   m_day = -1000000;
    float m_ridge = 0.0f, m_cap = 0.0f, m_hour = 0.0f, m_since = 0.0f, m_rest = 0.0f;
    size_t m_round = 0;
    bool  m_dirty = false;
    Vec3  m_eye;
    Stats m_stats;

    std::thread m_thread;
    std::mutex m_lock;
    std::condition_variable m_wake;
    std::deque<std::shared_ptr<Job>> m_jobs, m_ready;
    bool m_quit = false;
};

} // namespace pm
