// =============================================================================
//  NyTowerHotel.h - what the two hotels share: a stretch of outer wall as a guest's
//  room sees it, and the things that stand in such rooms. For NyTowerHotel*.cpp and
//  NyTowerCheap.cpp.
//
//  A Unit is a bay turned so that its entry is always at x = 0 and its corridor at
//  d = 0, whichever wall of the tower it lies on and whichever hand its door is.
//      Unit u = unitOf(k, r, bay, mirrored);
//      const int entry = u.room(0, 1.5f, 0, 3, look, "Entry");
//      k.door(entry, u.way, u.A(.7f), spec);
//      Face f = k.wall(entry, u.hither);  f.at(u.along(entry, u.hither, 2.0f), 0, 0)   // two metres in
// =============================================================================
#pragma once
#include "NyTowerRooms.h"

namespace pm { namespace nytower {

struct Unit {
    Storey* k = nullptr;
    int     sun = 0, way = 2, hither = 3, yonder = 1;    // walls: the windows', the corridor's, the one by the entry, the one across from it
    float   a = 0, b = 0, in = 0, deep = 0, s = 1;
    float   gate = .8f;                                  // where on its corridor side the door may go
    bool    flip = false;
    float wide() const { return b - a; }
    float A(float x) const { return flip ? b - x : a + x; }         // a plan coordinate along the windows
    float D(float d) const { return in + s * d; }                    // ... and across
    int   room(float x0, float x1, float d0, float d1, const RoomLook& l, const char* name) const;
    // Where on a wall of a room a depth (walls hither and yonder) or an x (sun and way) lies.
    float along(int room, int wall, float dOrX) const { return k->x(room, wall, (wall & 1) == (sun & 1) ? A(dOrX) : D(dOrX)); }
    // A free-standing face at (x, d) that looks toward a wall.
    Face  at(float x, float d, int toward) const { return sun & 1 ? k->at(D(d), A(x), .5f * PI * (float)toward) : k->at(A(x), D(d), .5f * PI * (float)toward); }
    // The nearest pier to x on the windows' wall, to d on the wall yonder (a corner has windows there too).
    float pierX(float x) const { const float p = k->pier(sun, A(x)); return flip ? b - p : p - a; }
    float pierD(float d) const { return s * (k->pier(yonder, D(d)) - in); }
};
Unit unitOf(Storey& k, const Ring& r, const Bay& bay, bool mirrored);
Vec3 planAt(const Unit& u, float x, float d);                         // u and v of a place in it
void rugIn(const Unit& u, float x0, float x1, float d0, float d1, const Vec3& field, const Vec3& border);
// The outer wall `s` cut into bays of so many windows each, repeated till `to`.
std::vector<Bay> byPanes(const Storey& k, int s, float from, float to, const std::vector<int>& panes);

// ---- what stands in a room ----
void nightTable(Storey& k, const Face& f, float x, const Vec3& wood, const Vec3& shade, bool telephone, bool solid = true);
void armchair(Storey& k, const Face& f, const Vec3& col, bool solid = true);                 // looks along f; solid
void teaTable(Storey& k, const Face& f, float r, const Vec3& top, bool cloth, bool solid = true);
void wardrobe(Storey& k, const Face& f, float x0, float x1, const Vec3& wood, bool open, uint32_t seed);
void dresser(Storey& k, const Face& f, float x, float wide, const Vec3& wood, bool mirror);
void writingDesk(Storey& k, const Face& f, float x, const Vec3& wood, const char* who, float from, float to);    // against a wall, with its chair
void suitcase(Storey& k, const Face& f, float x, float d, const Vec3& col, bool open, float up = 0);
void radiator(Storey& k, const Face& f, float x, float wide, const Vec3& col);
void tray(Storey& k, const Face& f, float x, float d);                    // left on the floor before a door
void shoesOut(Storey& k, const Face& f, float x, float d);
void linenCart(Storey& k, const Face& f, const Vec3& bag);                // the maid's
void keyRack(Storey& k, const Face& f, float x0, float x1, float y0, int rows, const Vec3& wood);
void coinPhone(Storey& k, const Face& f, float x, const char* order, int id);
void standLamp(Storey& k, const Face& f, float x, float d, const Vec3& shade, float power);
void basket(Storey& k, const Face& f, float x, float d, const Vec3& linen);
// Somebody asleep, on the edge of a bed whose head is at x of the wall `f`; side: +1 to the right of who looks at it.
TowerSpot& sleeper(Storey& k, const Face& f, float x, float side, float half, float top, const char* what, float from, float to);
void knockAt(Storey& k, int corridorRoom, int wall, float planAt, int number, bool answered);

// ---- where people eat, for both ----
struct Table { float r = .55f; Vec3 cloth = kLinen, wood = kGold * .8f; int chairs = 4; bool candle = true; const char* who = "dining"; float from = 18, to = 23; };
void laidTable(Storey& k, const Face& f, const Table& l);
void range(Storey& k, const Face& f, float x0, float x1, bool hood);       // a stove with pots, its front at d = 0, going back
void billiards(Storey& k, const Face& f, float lampY);

// ---- the Aldergate's floors: NyTowerHotelRooms.cpp ----
struct Theme { Vec3 wall, carpet, cloth, drape; };
Theme themeOf(int storey);
namespace grand {
enum Use { Dining = 1, Ball, Club, Laundry, Staff, Baths, Guests, Samples, Redone, Residents, Cloud, President };
struct Looks { RoomLook hall, lobby, stair, tiled, room, bath, plain, rich; };
Looks looks(const Storey& k);
void guestFloor(Storey& k, const Looks& l, const Ring& r);
void residentsFloor(Storey& k, const Looks& l, const Ring& r);
void samplesFloor(Storey& k, const Looks& l, const Ring& r);
void redoneFloor(Storey& k, const Looks& l, const Ring& r);
void presidentFloor(Storey& k, const Looks& l, const Ring& r);
void pantry(Storey& k, int room, int way, bool ice);
DoorSpec numbered(int number, bool locked, char (&text)[24]);

// ---- the storeys that are not bedrooms: NyTowerHotel.cpp, NyTowerHotelBelow.cpp ----
DoorSpec titled(const char* label, TowerDoorLook look_ = TowerDoorLook::Timber, float wide = .95f);
// One great room in the middle of a long side, a room at each corner with its door on the
// last two metres of the corridor.
struct Three { int left = -1, big = -1, right = -1; };
Three three(Storey& k, const Ring& r, int wall, const RoomLook& big, const RoomLook& side, const char* left, const char* mid, const char* right, float share = 1.9f);
int  endRoom(Storey& k, const Ring& r, int wall, const RoomLook& l, const char* name);       // the whole of a short side
void innerDoors(Storey& k, const Inner& in, const char* left, const char* right, TowerDoorLook look_ = TowerDoorLook::Timber);
void publicHalls(Storey& k, const Ring& r);
Storey::Services washServices(Storey& k, const Looks& l);
void bandstand(Storey& k, const Face& f, float half, float deep, const Vec3& front, bool big);
void danceFloor(Storey& k, float u0, float u1, float v0, float v1);
void barberChairs(Storey& k, const Face& f, int n, const Vec3& cloth, const char* who, const char* order, int id);
void clubFloor(Storey& k, const Looks& l, const Ring& r);
void laundryFloor(Storey& k, const Looks& l, const Ring& r);
void staffFloor(Storey& k, const Looks& l, const Ring& r);
void bathsFloor(Storey& k, const Looks& l, const Ring& r);
void cloudFloor(Storey& k, const Looks& l, const Ring& r);
}

} } // namespace pm::nytower
