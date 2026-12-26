// =============================================================================
//  NyTowerRooms.h - what the twelve towers have in common: how rooms lie round the
//  core, and the rooms every house has. For NyTower*.cpp.
//
//      const Ring r = ringed(k, hall, "Corridor");            // corridors round the core
//      k.core(services(k, ...));
//      for (const Bay& b : row(k, r, 0, 4.5f)) {               // the front, cut at the piers
//          const int o = slot(k, r, b, look, "Office");
//          k.door(o, 2, doorAt(k, r, b), spec);
//          privateOffice(k, o, 0, ...);
//      }
//
//  A room is furnished from its walls: `sun` is the wall with the windows, `way` the one
//  with the door. Every piece leaves the way from the door free; the test walks it.
// =============================================================================
#pragma once
#include "NyTowerKit.h"

namespace pm { namespace nytower {

// ---- rooms round the core ----
struct Ring {
    float ends = 0;                                   // see Storey::corridors
    float u0 = 0, u1 = 0, v0 = 0, v1 = 0;             // the corridors' outline
    int   front = -1, back = -1, left = -1, right = -1;
};
// `side`: how deep the rooms at the two ends are wanted. What is left between them and
// the core becomes inner rooms (innerRooms) where there is enough of it.
Ring ringed(Storey& k, const RoomLook& hall, const char* name, float side = 7.0f);
std::vector<Bay> row(const Storey& k, const Ring& r, int wall, float want);
// The room on a bay: from the windows to the corridor, or `deep` metres in.
int   slot(Storey& k, const Ring& r, const Bay& b, const RoomLook& l, const char* name, float deep = 0);
// Where on the corridor's side a door of that bay goes: `where` 0..1 along what both share.
float doorAt(const Storey& k, const Ring& r, const Bay& b, float where = .3f);
// Rooms without a window between the core and the corridors at its ends: left, right; -1: none.
// Their doors go through wall 3 (left) and wall 1 (right).
struct Inner { int left = -1, right = -1; };
Inner innerRooms(Storey& k, const Ring& r, const RoomLook& l, const char* left, const char* right);
inline int across(int wall) { return (wall + 2) & 3; }
inline float middleOf(const Storey& k, int room, int wall) { const Box3& b = k.box(room); return wall & 1 ? .5f * (b.v0 + b.v1) : .5f * (b.u0 + b.u1); }
inline float wideOf(const Storey& k, int room, int wall) { const Box3& b = k.box(room); return wall & 1 ? b.v1 - b.v0 : b.u1 - b.u0; }
inline float deepOf(const Storey& k, int room, int wall) { return wideOf(k, room, wall + 1); }

// Several rooms on one bay: one by the corridor with the door, `count` private ones along the
// windows behind it, glazed partitions between. Too shallow for that: the one room alone.
struct Suite { int outer = -1; std::vector<int> inner; };
Suite suite(Storey& k, const Ring& r, const Bay& b, const RoomLook& outer, const RoomLook& inner_, const char* name, float privateDeep, float want, const DoorSpec& in, const DoorSpec& through);

// ---- the ground floor ----
struct GroundLook {
    RoomLook lobby, hall, back;
    float    lobbyWide = 26.0f;                       // the middle of the front; the rest are two rooms beside it
    const char *left = "Shop", *right = "Shop";
    RoomLook leftLook, rightLook;
    Vec3     metal = kBronze;
    bool     art = false;
};
struct GroundPlan {
    int lobby = -1, left = -1, right = -1;            // left and right may be missing in a narrow house
    int hall = -1;                                    // behind the core, for those who work here
    int dock = -1;                                    // where the goods come in; -1: no side door
    std::vector<int> back;                            // rooms behind the hall, doors through their wall 0
    int lifts = -1;
};
GroundPlan groundFloor(Storey& k, const GroundLook& l, const std::vector<const char*>& backRooms);
// The openings of the street front that fall into a room.
void streetFront(Storey& k, int room, const Vec3& frame);
// A desk with a guard behind it that gives out passes; the board with the tenants.
void guardDesk(Storey& k, const Face& f, float wide, const Vec3& body, const Vec3& top, const char* keeper = "guard");
void directory(Storey& k, const Face& f, float cx, const Vec3& metal);
void turnstiles(Storey& k, float u0, float u1, float v, const Vec3& metal);          // across the lobby, gaps to walk through
void newsstand(Storey& k, const Face& f, float x0, float x1);
void shoeStand(Storey& k, const Face& f, float x);

// ---- corridors ----
struct HallLook { Vec3 metal = kBrass; bool cooler = true, pictures = false, notice = true, lights = true; };
void dressHalls(Storey& k, const Ring& r, const HallLook& l = HallLook());
void alarmPoint(Storey& k, const Face& f, float x);                                    // the red handle and an extinguisher
Storey::Services washrooms(Storey& k, const RoomLook& tiled, const RoomLook& lobby, const RoomLook& stair);     // the two rooms beside the lifts

// ---- rooms ----
struct OfficeLook {
    Desk  desk = Desk::Clerk;
    Vec3  wood = kOak, chair = kLeather, cloth = Vec3(.20f, .07f, .05f);
    bool  screen = true, rug = false, sofa = false, books = false;
    const char* what = "clerk";
    float from = 9.0f, to = 17.5f;
};
void privateOffice(Storey& k, int room, int sun, int way, const OfficeLook& l);
struct DeskField {
    Desk  desk = Desk::Steel;
    float wide = 1.40f, aisle = 1.05f, between = 1.25f;                                // beside a pair of desks, behind a chair
    bool  screen = true, partitions = false;
    Vec3  chair = Vec3(.10f, .12f, .15f), cloth = Vec3(.28f, .32f, .34f);
    const char* what = "clerk";
    float from = 9.0f, to = 17.5f;
    int   most = 60;
};
// Desks in pairs over a rectangle, all looking the way `turn` says. Returns how many.
int  deskField(Storey& k, float u0, float u1, float v0, float v1, float turn, const DeskField& l);
void meetingRoom(Storey& k, int room, int way, const Vec3& wood, const Vec3& chairs, bool screen = true);
void copyRoom(Storey& k, int room, int way);
void kitchenette(Storey& k, int room, int way, const Vec3& doors = Vec3(.42f, .46f, .44f));
void washroom(Storey& k, int room, int way, bool men);
void storeRoom(Storey& k, int room, int way, int kind = 0);                            // 0 boxes, 1 linen, 2 files, 3 cleaners'
void mailRoom(Storey& k, int room, int way);
void switchRoom(Storey& k, int room, int way);
void plantRoom(Storey& k, int room, int way);
void guardRoom(Storey& k, int room, int way);
void lockerRoom(Storey& k, int room, int way, const Vec3& col);
void canteen(Storey& k, int room, int way, bool kitchen);
void loadingDock(Storey& k, int room);
void waitingRoom(Storey& k, int room, int way, const Vec3& cloth, const char* desk = nullptr, bool passed = false);      // passed: more doors in the far wall
void reception(Storey& k, const Face& f, float wide, const Vec3& body, const Vec3& top, const char* name, const char* what = "receptionist");
void bathroom(Storey& k, int room, int way, const Vec3& tile);                         // a private one: basin, toilet, tub
void vending(Storey& k, const Face& f, float x, int kind);
void coffeePot(Storey& k, const Face& f, float x, float high, float d);
void copier(Storey& k, const Face& f, float x);
void chessBoard(NyPart& q, const Face& f, float y);                    // .40 square, a game stopped in the middle
void lowTable(Storey& k, float u, float v, float hu, float hv, const Vec3& col);
void waterCooler(Storey& k, const Face& f, float x);
void rack(Storey& k, const Face& f, float x0, float x1, float high, float deep, int kind, const Vec3& metal = kSteel);        // steel shelves, full
void racks(Storey& k, float u0, float u1, float v0, float v1, bool alongU, int kind);  // rows of them with ways between
int  spotsAround(Storey& k, const Face& f, float hx, float hz, int perSide, bool heads, Seat seat, const Vec3& chairs, FolkAct act, TowerUse use, const char* what);

} } // namespace pm::nytower
