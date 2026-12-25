// =============================================================================
//  NyTowerSite.h - what stands about on a building site. NyTowerSite.cpp has the street
//  floor and the storeys with walls, each less finished than the one below it;
//  NyTowerSiteWork.cpp the gear, and the top of the house where there is only steel.
// =============================================================================
#pragma once
#include "NyTowerWing.h"

namespace pm { namespace nytower { namespace wing {

const Vec3 kSafety(.80f, .30f, .02f), kSiteYellow(.76f, .52f, .04f), kPly(.50f, .36f, .20f), kRawPlaster(.52f, .40f, .33f), kBlock(.36f, .36f, .35f), kBoard(.50f, .49f, .46f), kRust(.32f, .15f, .08f);

// A storey without rooms: one floor round the core, made of eight boxes of air so that the core
// keeps its walls and its doors. [0..2] the front from left to right, [3] left, [4] right, [5..7] the back.
struct Deck { int room[8]; };
Deck deck(Storey& k, const RoomLook& l, const char* name);

// ---- gear: each with its own solid ----
void ladder(Storey& k, const Face& f, float high);                       // a step ladder, climbed from +d
void trestle(Storey& k, const Face& f, float wide);                      // two legs and a plank to stand on
void bucket(Storey& k, const Vec3& at, const Vec3& col, const Vec3& in);
void boards(Storey& k, const Face& f, float wide, float deep, int count, const Vec3& col);       // a flat pile on battens
void leaning(Storey& k, const Face& f, float x, float wide, float high, int count, const Vec3& col, bool doors);
void drumOf(Storey& k, const Face& f, float r, const Vec3& cable);
void sacks(Storey& k, const Face& f, float wide, int layers, const Vec3& col);
void blockPallet(Storey& k, const Face& f, int layers);
void blockWall(Storey& k, const Face& f, float wide, float high, bool stepped);
void mixer(Storey& k, const Face& f, const Vec3& col);
void barrow(Storey& k, const Face& f);
void heap(Storey& k, const Vec3& at, float r, float high, const Vec3& col);
void scaffold(Storey& k, const Face& f, float wide, float high);         // on wheels, a deck on top
void prop(Storey& k, float u, float v, float high);
void bulbs(Storey& k, const Vec3& a, const Vec3& b, int lamps);          // a cable with cages; `lamps` of them are lights
void toolbox(Storey& k, const Face& f, const Vec3& col);
void planTable(Storey& k, const Face& f, uint32_t seed);
void hut(Storey& k, const Face& f, float wide, float deep, const Vec3& col, const char* name);  // open in front
void lavatory(Storey& k, const Face& f, const Vec3& col);
void generator(Storey& k, const Face& f, const char* ask);
void cable(Mesh& m, const Vec3& a, const Vec3& b, float sag, float r, const Vec3& col);
TowerSpot& hand(Storey& k, const Face& f, float x, float d, FolkAct a, const char* what, bool back = true);      // somebody at work here, seven to half past three

// What lies about wherever nobody has cleared up: gear on a loose grid between these planes, only
// where it keeps a way's width from all that stands there already and from everybody's place.
enum : unsigned { kBoards = 1, kPallets = 2, kSacks = 4, kDrums = 8, kSaws = 16, kSkips = 32, kTools = 64, kPlanks = 128, kBarrows = 256 };
void scatter(Storey& k, const Box3& in, float step, unsigned kinds, const std::vector<Box3>& keep = {});
Box3 square(float u0, float u1, float v0, float v1);
void stains(Storey& k, const Box3& in, int count);                       // where it has rained in, where something was spilt

void openFloor(Storey& k);                                               // the top storeys
void mastOutside(Storey& k);                                             // this storey's piece of the crane

} } } // namespace pm::nytower::wing
