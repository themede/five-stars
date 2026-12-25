// =============================================================================
//  NyTowerStorey.h - one storey of a tower as the game gets it.
//
//  Three hundred storeys are not kept anywhere. buildTowerStorey makes any one of them
//  from its tower and its number, always the same, in a few milliseconds; the director
//  (src/game/Towers) has it made on a thread when the player comes near and lets it go
//  when he leaves. What is remembered between two visits is what he did, not triangles.
//
//  A storey is two sheets: what is in the rooms, and what is in the stair wells, which
//  is seen from the storeys above and below as well. With them come the solids, the
//  rooms, the lamps, and lists that say what the place is for: where people work, sit
//  and wait, which doors there are and who may go through them, what F does where.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "NyTowerLot.h"
#include "../game/FolkPose.h"

namespace pm {

// Who may be in a room. A pass from the desk downstairs is good for Visitors on the
// storeys it names; Staff needs a badge, Private an invitation or a key.
enum class TowerZone : uint8_t { Public = 0, Visitors, Staff, Private, Shut };

// What somebody does at a place. The first are their own; the rest are shared by all.
enum class TowerUse : uint8_t {
    Work = 0,          // a desk, a counter, a bench: one person's own through the day
    Home,              // where somebody who lives or stays here spends their time
    Bed,               // ... and sleeps
    Post,              // a guard, a porter, a nurse at the station: manned day and night
    Meet, Coffee, Lunch, Copy, Wash, Wait, Chat, Gaze, Smoke,
    Clean,             // on the cleaners' round at night
    Patrol,            // on the guards' round
    Count
};
struct TowerSpot {
    Vec3      pos;                     // feet
    float     yaw = 0.0f;
    FolkAct   act = FolkAct::Stand;
    TowerUse  use = TowerUse::Work;
    float     seat = 0.46f, table = 0.0f, tableAt = 0.4f;
    float     from = 9.0f, to = 17.5f; // whose own place it is: their hours, over midnight when from > to
    int       room = -1;
    uint32_t  seed = 1;
    const char* what = "";             // "clerk", "surgeon": chooses clothes and words
    int       group = 0;               // seats of one meeting table share a number
};

enum class TowerDoorLook : uint8_t { Timber = 0, Glazed, Glass, Steel, Hotel, Flat, Ward, Count };
struct TowerDoor {
    Vec3  hinge, along, into;          // foot of the hinge; along the shut leaf; the way it swings
    float wide = 0.95f, high = 2.15f;
    TowerDoorLook look = TowerDoorLook::Timber;
    TowerZone zone = TowerZone::Public;
    bool  locked = false;              // until somebody opens it, or the right key does
    int   room = -1;                   // the room behind it
    char  label[24] = "";
    Vec3  middle() const { return hinge + along * (.5f * wide); }
};

// What the player can do. Each is played by src/game/TowerDoings.
enum class TowerAct : uint8_t {
    Read = 0,          // a board, a memo, a letter left lying
    Desk,              // reception: a pass, a room, somebody announced
    Computer,          // a screen with things on it
    Trade,             // a dealer's desk: shares by the minute
    Vend,              // a machine that takes coins
    Coffee,            // a pot that is always on
    Copier,
    Sort,              // the mail room: letters into the right holes, paid
    Cook,              // an order over the pass, paid
    Bed,               // sleep: only with a key
    Wash,
    Bath,
    Service,           // the telephone by the bed
    Bell,              // a flat's door
    Knock,             // an office's or a room's
    Safe,
    Breaker,           // the switchboard in the plant room
    AlarmPull,
    Extinguisher,
    Telescope,
    Cradle,            // the window cleaners'
    Rivet,             // the building site: work by the piece
    Hoist,
    Crane,
    Record,            // a take in the studio
    OnAir,             // the desk before the cameras
    Write,             // a story for the paper
    Press,             // the button that starts the presses
    Treat,             // a doctor
    Visit,             // somebody in bed who would like company
    Water,             // plants
    Piano,
    Exercise,
    Sew,               // a seam against the clock
    Shoes,             // the shine in the lobby
    Brief,             // a case, for the lawyers
    Count
};
struct TowerDo {
    TowerAct act = TowerAct::Read;
    Vec3     pos;                      // where the player stands
    float    yaw = 0.0f, radius = 1.0f;
    int      room = -1, id = 0;
    char     name[56] = "";
};

struct TowerRoom {
    Vec3        lo, hi;                // the air in it
    TowerZone   zone = TowerZone::Visitors;
    bool        windows = false;       // some of its light is the day's
    char        name[40] = "";
    bool        has(const Vec3& p, float m = 0.0f) const { return p.x > lo.x - m && p.x < hi.x + m && p.y > lo.y - .3f && p.y < hi.y && p.z > lo.z - m && p.z < hi.z + m; }
};

struct TowerStorey {
    int         tower = 0, number = 0; // 0 the ground floor; storeys() is the roof
    float       y = 0, high = 3.4f;    // its floor, and how far to the next
    std::string name;                  // "TWELFTH FLOOR", for the lift
    std::string tenant;                // who has it
    TowerZone   zone = TowerZone::Visitors;
    NyDetail    rooms, wells;          // the wells' solids, lamps and rooms lie in `rooms`
    std::vector<TowerRoom> places;
    std::vector<TowerSpot> spots;
    std::vector<TowerDoor> doors;
    std::vector<TowerDo>   dos;
    std::vector<Vec3>      sprinklers; // heads in the ceilings: where water comes from in a fire
    // Room of a point, -1: none. The smallest wins.
    int  roomAt(const Vec3& p) const;
};

// The storeys of a tower by number: what each is, without building any. Cheap.
struct TowerStoreyPlan {
    int       body = -1;               // which box; -1 the ground floor
    float     y = 0, high = 3.4f;
    int       use = 0;                 // the kind's own number for it: NyTower<Kind>.cpp
    char      name[28] = "";           // on the lift's panel
    char      tenant[40] = "";
    TowerZone zone = TowerZone::Visitors;
};
const std::vector<TowerStoreyPlan>& towerPlans(int tower);          // the roof last
int  towerStoreyAt(int tower, float y);                             // whose floor is under a body at y

std::unique_ptr<TowerStorey> buildTowerStorey(int tower, int number);

// What of the towers the street sees: walls, roofs, the fronts of the ground floors.
void buildNyTowerShell(NyDetail& out);
// The openings of a ground floor as they look while the storey behind them is not there.
void buildNyTowerShut(int tower, NyPart& part);

// ------------------------------------------------------------------ the core ---
// The same place on every storey. u counted from the middle of the tower's core, v too.
namespace towercore {
constexpr float kHalfU = 9.25f, kHalfV = 3.5f, kWall = 0.20f;
constexpr float kStairA0 = -9.05f, kStairA1 = -6.45f, kShaftL0 = -6.25f, kShaftL1 = -4.10f, kLobby0 = -3.80f, kLobby1 = -1.00f;
constexpr float kShaftR0 = -0.70f, kShaftR1 = 1.45f, kServe0 = 1.65f, kServe1 = 6.25f, kStairB0 = 6.45f, kStairB1 = 9.05f;
constexpr float kInV = 3.3f;           // the insides of its outer walls, along v
constexpr float kShaftWide = 2.10f, kShaftStep = 2.25f;
constexpr float kDoorWide = 1.12f, kDoorHigh = 2.20f;
constexpr int   kCars = 6;             // 0..2 on the left of the lift lobby, 3..5 on the right
constexpr float kCarU = 0.92f, kCarV = 0.92f, kCarHigh = 2.45f;       // half the inside of a car, its height
constexpr float kLand = 1.60f, kHalfLand = 1.40f;                    // the stairs' landings: at the floors, half way
}
// The middle of the core in plan coordinates.
Vec3 towerCore(const TowerAt& t);
// The middle of car i's floor when it stands at height y; +1: its doors look along +u.
Vec3 towerCar(const TowerAt& t, int car, float y, float* looks = nullptr);

} // namespace pm
