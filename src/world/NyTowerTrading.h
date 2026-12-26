// =============================================================================
//  NyTowerTrading.h - what the storeys of Corliss Tower share: NyTowerTrading.cpp has
//  the lobby and everything that deals, NyTowerBank.cpp what a bank has besides.
// =============================================================================
#pragma once
#include "NyTowerRooms.h"

namespace pm { namespace nytower { namespace corliss {

enum Use { Vault = 1, Shares, Bonds, Money, Goods_, Research, Settle, Machines, Plant, Sky, Clients, Gym, Watch, School, Fund, Top };

struct Looks { RoomLook hall, lobby, stair, tiled, floor, office, soft, plain, rich; };
Looks looks(const Storey& k);
DoorSpec glassDoor(const char* label, bool locked = false);
DoorSpec steelDoor(const char* label, bool locked = false);
DoorSpec woodDoor(const char* label, bool locked = false, float wide = .95f);

// ---- a storey without corridors in front: the lifts open on the floor itself ----
struct Open {
    int  front = -1, left = -1, right = -1;      // one floor in three boxes: before the core and at its two ends
    int  hall = -1;                              // the corridor behind the core, from wall to wall
    Ring r;                                      // for doorAt(), slot() and suite() along that corridor
};
Open openStorey(Storey& k, const RoomLook& l, const RoomLook& hall, const char* name);
void dressOpen(Storey& k, const Open& o);
void join(Storey& k, int a, int wall, int b);                                  // no wall between two boxes that touch
// Bays for rooms along a wall; on the front only what is left beside a hall from a to b.
std::vector<Bay> beside(Storey& k, const Ring& r, int wall, float want, float a, float b);
void hang(Storey& k, int room, int wall, float y, float wide, float high, Picture p, const Vec3& frame);     // a painting, unless there are windows
// A glass front to the corridor with the door in it.
void glassFront(Storey& k, const Ring& r, const Bay& b, int room, const char* label, float where = .3f, bool locked = false);

// ---- light, glass, screens ----
void lightLines(Storey& k, int room, float step, float power, const Vec3& col, bool alongU = true);
void glassScreen(Storey& k, const Face& f, float x0, float x1, float high, const Vec3& metal);
void glassPod(Storey& k, const Face& f, float hx, float hz, const Vec3& metal);        // four sides round f's foot, a way in at the back on the right
void quote(Storey& k, const Face& f, float cx, float y, float wide, float high, float d, int kind);
void videoWall(Storey& k, const Face& f, float cx, float y, int cols, int rows, float wide);
void ticker(Storey& k, const Face& f, float x0, float x1, float y, uint32_t seed);
void hungBoard(Storey& k, const Face& f, float wide, int rows);                 // from the ceiling, read from both sides
void cityClocks(Storey& k, const Face& f, float cx, int n);

// ---- desks ----
struct Dealing {
    float seat = 1.60f;
    int   across = 3, tiers = 2;                 // screens before each
    bool  both = true;                           // on both sides of the bench
    bool  night = false;                         // every other place is manned from evening to morning
    Vec3  top = Vec3(.50f, .50f, .48f), body = Vec3(.16f, .17f, .19f), chair = Vec3(.07f, .08f, .10f);
    const char* what = "dealer";
    float from = 7.0f, to = 17.0f;
    int   id = 0;                                // what is dealt in there, for TowerAct::Trade
    int   every = 6;                             // one in so many is the player's to use
};
void tradeBench(Storey& k, const Face& f, int seats, const Dealing& l);
void coffeeBar(Storey& k, const Face& f, float wide, const Vec3& body);         // stands free, served from the back
void sofas(Storey& k, const Face& f, const Vec3& cloth, const Vec3& wood);      // two facing one another over a low table
void meetingPod(Storey& k, const Face& f, const Vec3& metal, const Vec3& chairs);
void lectern(Storey& k, const Face& f, const Vec3& wood);
void planterBox(Storey& k, const Face& f, float hx, float hz, float high, const Vec3& pot);

// ---- the storeys of NyTowerBank.cpp ----
void vaultStorey(Storey& k, const Looks& l);
void settleStorey(Storey& k, const Looks& l);
void machineStorey(Storey& k, const Looks& l);
void plantStorey(Storey& k, const Looks& l);
void skyStorey(Storey& k, const Looks& l);
void clientStorey(Storey& k, const Looks& l);
void gymStorey(Storey& k, const Looks& l);
void watchStorey(Storey& k, const Looks& l);
void topStorey(Storey& k, const Looks& l);

} } } // namespace pm::nytower::corliss
