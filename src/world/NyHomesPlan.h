// =============================================================================
//  NyHomesPlan.h - eight places to live, as numbers.
//
//  Where each home is, its rooms, where furniture may stand in it, and where one
//  does something: cooks, dresses, washes, opens the door. No triangle and no
//  renderer: src/game/Homes reads this to know what a home is, NyHomes*.cpp to
//  build it, and so a sofa cannot stand where the walls are not.
//
//  A home has a frame of its own: metres east, up and north of its south-west
//  corner, y = 0 its floor. Everything handed out here is in the world's.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"

namespace pm {

enum class HomeKind : int { Walkup = 0, Railroad, Brownstone, Loft, Houseboat, OverShop, Porch, Penthouse, Count };
constexpr int kHomes = (int)HomeKind::Count;

// What may stand in a place. The first four, Wall and Top have a wall behind them:
// `at` is the middle of the back edge and the thing comes out of it along its turn.
// The others are given by their middle.
enum class HomeSlotKind : int { Bed = 0, Sofa, Side, Wall, Top, Table, Corner, Chair, Rug, Count };
const char* homeSlotName(HomeSlotKind k);
constexpr bool homeSlotBacked(HomeSlotKind k) { return k <= HomeSlotKind::Top; }

struct HomeSlot {
    HomeSlotKind kind = HomeSlotKind::Bed;
    const char* name = "";
    Vec3  at;
    int   turn = 0;                // quarters: 0 looks north, 1 east, 2 south, 3 west
    float w = 0, d = 0, h = 0;     // the most a thing here may measure, seen from its front
    int   room = 0;
    bool  ledge = false;           // Top: a shelf of its own is on the wall there
    bool  seen = false;            // looked at from `eye`, where no corner of the room will do
    Vec3  eye;
    void  box(Vec3& lo, Vec3& hi) const;       // that room, in the world
};

enum class HomeSpotKind : int { Door = 0, Kitchen, Wardrobe, Stash, Desk, Bath, Count };
struct HomeSpot {
    HomeSpotKind kind = HomeSpotKind::Door;
    Vec3  at;                      // feet
    float yaw = 0;                 // the way one stands there
};

struct HomeRoomPlan { const char* name; Vec3 lo, hi; bool outdoors; };
struct HomeView { const char* name; Vec3 eye, look; };

struct HomePlan {
    HomeKind kind = HomeKind::Walkup;
    const char* name = "";
    const char* address = "";
    const char* line = "";
    Vec3 origin;
    Vec3 street;                   // on the pavement before its door
    float streetYaw = 0;           // looking at the door
    bool  lift = false;            // up a stair or a lift: an NyUse::Lift at both ends
    Vec3  inside;                  // where one stands having come in
    std::vector<HomeRoomPlan> rooms;
    std::vector<HomeSlot> slots;
    std::vector<HomeSpot> spots;
    std::vector<HomeView> views;   // the first looks at the house from outside
    const HomeSpot& spot(HomeSpotKind k) const;
    bool  holds(const Vec3& p, float more = 0.0f) const;     // in one of its rooms, or on its terrace
};
const HomePlan& homePlan(HomeKind k);
// Where to look at a place for furniture from: a corner of its room, eye height, with
// the place a little right of the middle because the furnishing page takes the left.
bool homeSlotView(const HomePlan& p, int slot, Vec3& eye, Vec3& look);

} // namespace pm
