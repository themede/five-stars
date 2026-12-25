// =============================================================================
//  Queens.h - the third borough: north of Kings, across the river from uptown.
//
//  Its land was always there - Kings' own rectangle runs to z = 2000 - with nothing
//  on it but a painted skyline. This is the plan of what stands there now: the
//  streets, the squares they cut, the houses along them, and where each named place
//  has its ground. Queens*.cpp build on that plan; none of them asks another where
//  anything is, they all ask here.
//
//  From south to north: a rail yard against Kings; stores, repair shops and a hill
//  of graves; the plaza the bridge comes down in and a green with a steel globe;
//  Meridian Avenue under its elevated railway; terraces either side of a stone
//  viaduct; film studios and wooden houses; an airfield on the bay.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
void buildQueens(const NewYork& city, const RoadNet& net, NyDetail& out);
// Trains on three lines, aeroplanes, and the smaller things that turn and swing.
std::unique_ptr<NyMover> makeQueens();

namespace queens {
constexpr float kBankX = 1900.0f, kSouthZ = 926.0f, kEastX = 3600.0f, kNorthZ = 2000.0f;
constexpr int   kCols = 10, kRows = 9;                     // streets that run north, streets that run east
constexpr float kX[kCols] = { 1985, 2150, 2320, 2490, 2660, 2830, 3000, 3170, 3340, 3510 };
constexpr float kZ[kRows] = { 1000, 1085, 1165, 1240, 1330, 1430, 1570, 1660, 1750 };
constexpr int   kPlaza = 3, kMeridian = 4;                 // rows: where the bridge comes in; the shops and the railway

// Meridian Avenue and its elevated railway. Rails run along x at kElZ.
constexpr float kElZ = 1330.0f, kElX0 = 2006.0f, kElX1 = 3486.0f, kElRailY = 9.0f, kElFloorY = 10.1f;
// The stone viaduct: from the end of the far suspension bridge (x = 2160, y = 42,
// see NyHarbourFar) down to the edge of the land.
constexpr float kHighZ = 1500.0f, kHighX0 = 2160.0f, kHighX1 = 3600.0f, kHighY0 = 42.8f, kHighY1 = 14.0f, kHighHalf = 5.2f;
constexpr float highY(float x) { return x <= kHighX0 ? kHighY0 : kHighY0 + (kHighY1 - kHighY0) * (x - kHighX0) / (kHighX1 - kHighX0); }

// Ground given whole to one maker: building line to building line.
constexpr NyRect kYard    { 1996, 926, 3600, 990 };        // the rail yard
constexpr NyRect kGantry  { 1900, 930, 1976, 1980 };       // the riverside, its old gantries
constexpr NyRect kMarket  { 1994, 1177, 2141, 1318 };      // under the bridge's approach
constexpr NyRect kGreen   { 2159, 1177, 2308, 1318 };      // where it comes down
constexpr NyRect kRepairA { 2332, 1009, 2481, 1076 }, kRepairB{ 2499, 1009, 2648, 1076 };
constexpr NyRect kGraves  { 2672, 1009, 2988, 1153 };
constexpr NyRect kFair    { 3012, 1009, 3498, 1318 };      // the great park
constexpr NyRect kLake    { 3280, 1030, 3470, 1130 };      // ... and the lake in it: no lawn is laid here
constexpr NyRect kStudios { 1994, 1582, 2308, 1738 };
constexpr NyRect kAirfield{ 2490, 1762, 3600, 2000 };
constexpr NyRect kTanks   { 1980, 1796, 2480, 1990 };      // behind the last row: oil tanks, sheds
// The runway lies along x; both ways of using it head west.
constexpr float kRunwayZ = 1945.0f, kRunwayX0 = 2560.0f, kRunwayX1 = 3570.0f, kRunwayHalf = 20.0f, kTaxiZ = 1892.0f;

// Lots kept clear in a row of houses, for a building one can walk into.
enum class Site : int { Diner = 0, Bakery, Laundry, Spices, Dumplings, Church, Temple, Mosque, Home, Count };
struct Lot { NyRect at; Vec3 out; };                       // its ground, and the way the street is
Lot site(Site s);

bool  wideX(int i), wideZ(int k);                          // two lanes each way
float kerbX(int i), kerbZ(int k), lineX(int i), lineZ(int k);   // from the middle to the kerb, to the houses
bool  roadE(int i, int k), roadN(int i, int k);            // is there a street from (i, k) to the next one east, north?
bool  node(int i, int k);                                  // ... and do two meet there?
const char* nameX(int i);
const char* nameZ(int k);

// Is this ground the borough's? What else was drawn there makes way.
constexpr bool covers(float x, float z) { return x > kBankX && z > 905.0f; }
const char* placeName(const Vec3& p);
std::vector<NyLabel> labels();

// The bridge: from the north end of River Drive out over the water. `s` metres along it.
constexpr float kBridgeZ = 1240.0f, kTurnR = 110.0f, kBridgeDown = 2318.0f;
constexpr float kRockX0 = 1400.0f, kRockX1 = 1552.0f;      // the islet it crosses, where it has columns
float deckY(float x);                                      // the road's height, east of the curve (x > 815)
// Adds the borough to a net that has the first two. The caller calls finish().
void  layRoads(RoadNet& net);
// Kings' last row of stores leaves this much open at its west end for the street through.
constexpr float kGateX = 1994.0f;

enum class Home : int { Terrace = 0, Detached, Flats, Shops, Shed };
struct House {
    Home   kind;
    NyRect at;                    // its walls
    Vec3   out;                   // the way its front looks
    float  high;                  // to the eaves
    float  front;                 // from the front wall to the building line
    Vec3   tint;
    int    look;                  // a number to choose by, 0..9999
    bool   corner;
    float  drive = 0;             // a detached house's driveway: its width, on the house's left as one faces the street
};
struct Town {
    std::vector<NyBlock> blocks;
    std::vector<House>   houses;
};
Town plan(uint32_t seed = 0x51EE45u);
} // namespace queens
} // namespace pm
