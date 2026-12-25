// =============================================================================
//  NyTowerKit.h - how a storey is written down. For NyTower*.cpp and nobody else.
//
//  Storey is given a tower and a number and knows where the core, the outer walls and
//  every window are. A kind of building says which rooms there are and what stands in
//  them; walls, windows, doors, solids and the lists for the game follow from that.
//
//      Storey k(tower, number, out);
//      const int c = k.corridors(finish);           // round the core
//      k.core(services);                            // stairs, lifts, the two rooms beside them
//      for (Bay b : k.bays(0, 4.5f)) office(k, b);  // rooms along the front, cut at the piers
//      k.close();
//
//  Furniture comes from the kits of the halls, the civic buildings and the venues: they
//  take k.w. Rooms are boxes of air in plan coordinates; what lies between two is wall.
// =============================================================================
#pragma once
#include <functional>
#include "NyTowerStorey.h"
#include "NyVenueKit.h"

namespace pm { namespace nytower {
using namespace nyven;
using nyciv::Ground;
using nyshop::Dice;

constexpr float kPart = .14f;                    // a partition
constexpr float kHall = 1.85f;                   // the corridors beside the core

enum class Blind { None, Venetian, Roller, Drapes, Net, Paper };
struct RoomLook {
    Finish    f;
    TowerZone zone = TowerZone::Staff;
    float     ambient = .30f, muffle = .72f;
    Blind     blind = Blind::None;
    Vec3      cloth = Vec3(.5f, .45f, .38f);     // of the drapes, the slats
    Vec3      frame = kSteel;                    // of the windows
    float     drop = 0.0f;                       // the ceiling hangs lower than it might
    bool      bare = false;                      // no ceiling: the slab over it, pipes and all
};
struct Bay { float a, b; int wall; int first, count; };   // a stretch of outer wall between two piers: from a to b along it, its windows

struct DoorSpec {
    TowerDoorLook look = TowerDoorLook::Timber;
    float wide = .95f, high = 2.15f;
    bool  locked = false;
    const char* label = "";
    Vec3  casing = kWalnut;
    bool  leaf = true;                           // false: an opening
};

class Storey {
public:
    Storey(const TowerAt& tower, int number, TowerStorey& out);

    TowerStorey&   out;
    const TowerAt& t;
    const TowerStoreyPlan& plan;
    int    index;                                // in towers()
    int    n;                                    // its number
    float  y, top;                               // the floor, and the lowest a ceiling may hang: y + storey - slab
    float  U0, U1, V0, V1;                       // the inside of the outer walls
    float  cu, cv;                               // the middle of the core
    float  core0, core1;                         // its faces to the front and to the back, along v
    Dice   g;
    VenueHouse w;                                  // the rooms' sheet
    VenueHouse well;                                 // the stairs' and the shafts'

    // ---- rooms ----
    int  room(float u0, float u1, float v0, float v1, const RoomLook& look, const char* name);
    // The corridors before and behind the core and the two that join them round its ends.
    // `ends`: metres left between core and joining corridor. Returns the front one; +1 the back,
    // +2 the left, +3 the right.
    int  corridors(const RoomLook& look, const char* name, float ends = 0.0f);
    // Where rooms along a wall end when the corridor lies behind them.
    float frontV() const { return cv - towercore::kHalfV - kHall - kPart; }
    float backV() const { return cv + towercore::kHalfV + kHall + kPart; }
    float leftU(float ends = 0) const { return cu - towercore::kHalfU - ends - kHall - kPart; }
    float rightU(float ends = 0) const { return cu + towercore::kHalfU + ends + kHall + kPart; }
    // A wall cut into rooms about `want` wide, between from and to, at piers only.
    std::vector<Bay> bays(int wall, float want, float from = -1e9f, float to = 1e9f) const;
    float pier(int wall, float at) const;        // the nearest place where a partition misses the windows
    // The box of a room on that wall, `deep` metres in; or to the plane given.
    int  roomOn(const Bay& b, float inner, const RoomLook& look, const char* name);

    // A door out of `room` through its wall, its middle at `at` along the wall (a plan
    // coordinate), into whatever is behind. Swings into the room.
    void door(int room, int wall, float at, const DoorSpec& d = DoorSpec());
    void opening(int room, int wall, float a, float b, float high = 2.4f, const Vec3& casing = kWalnut);
    // Glass from knee to head between two rooms.
    void pane(int room, int wall, float a, float b, float y0 = .9f, float y1 = 2.3f, const Vec3& frame = kSteel, int bars = 0);
    // Both sides of a wall between two rooms left out, for one room made of several boxes.
    void bare(int room, int wall) { w.bare(room, wall); }
    void hole(int room, const Box3& b);          // no floor, no ceiling, no slab here
    // Taken out of the storey's mass without being a room.
    void carve(const Box3& b) { m_carved.push_back(b); }

    struct Services { std::function<void(int room)> first, second; RoomLook look, lobby, stair; const char *a = "Stores", *b = "Stores"; Vec3 metal = kSteel; TowerDoorLook doors = TowerDoorLook::Steel; TowerZone zone = TowerZone::Staff; bool art = false; };
    // Stairs, shafts, the lift lobby (its room is returned) and the two rooms beside the
    // lifts: `first` opens to the front corridor, `second` to the back.
    int  core(const Services& s);
    void close();

    // ---- the lists ----
    const Box3& box(int room) const { return m_rooms[(size_t)room].b; }
    int  rooms() const { return (int)m_rooms.size(); }
    Face wall(int room, int wall) const { return w.wallOf(room, wall); }
    float x(int room, int wall, float planCoord) const { return w.x(room, wall, planCoord); }
    // A Face at (u, v) of this storey's floor that looks the way `turn` says: kToFront ...
    Face at(float u, float v, float turn) const { return w.stand(u, y, v, turn); }
    // Somebody's place at (x, d) of a face, looking the way it looks (back: at it).
    TowerSpot& spot(const Face& f, float x, float d, FolkAct act, TowerUse use, const char* what, bool back = false);
    TowerDo&   act(const Face& f, float x, float d, TowerAct a, const char* name, int id = 0, float radius = 1.0f);   // looks at the face
    void solid(const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, Surface s = Surface::Wood) { solidOn(w.s, f, x0, x1, y0, y1, d0, d1, s); }
    NyPart& part(const Face& f) { return w.thing(f); }
    NyPart& part(int room) { const Box3& b = box(room); return w.h.form(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1)); }
    void lamp(float u, float up, float v, float power, float range, const Vec3& col = kWarm) { w.h.lamp(w.h.at(u, y + up, v), power, range, col); }
    void hours(TowerSpot& s, float from, float to) { s.from = from; s.to = to; }
    int  roomOf(float u, float v) const;
    float ceiling(int room) const { return m_rooms[(size_t)room].b.y1 - y; }
    // Fluorescent troughs over a whole room, every `step` metres; one in `lit` is a lamp.
    void troughs(int room, float step = 3.0f, float power = 70.0f, bool alongU = true);
    void spots(int room, float step, float power, const Vec3& col = kWarm);        // small round lights

private:
    struct Window { int wall; float a, b, y0, y1; };
    struct Hole { Box3 b; bool alongU; Vec3 casing; bool glazed; bool doorway; int bars; };
    struct Made { Box3 b; RoomLook look; std::string name; std::vector<Box3> holes; bool well = false; };
    int  place(const Box3& b, const RoomLook& look, const char* name, bool well);
    Box3 through(int room, int wall, float a, float b, float y0, float y1) const;
    void draw(size_t room);
    void windows(size_t room, std::vector<Way>& ways);
    void stairs(const RoomLook& look);
    void shafts(const Services& s);
    std::vector<Made>   m_rooms;
    std::vector<Hole>   m_holes;
    std::vector<Box3>   m_carved;
    std::vector<Window> m_windows;
    int m_group = 0;
    bool m_closed = false;
};

// ---- the kinds: which storeys a tower has, and how each is laid out ----
struct KindRule {
    void (*plans)(const TowerAt& t, std::vector<TowerStoreyPlan>& all);      // `all` has bodies, heights and numbers already
    void (*ground)(Storey& k);                                             // inside the front
    void (*floor)(Storey& k);                                              // any other storey; k.plan.use says which
};
const KindRule& ruleOf(TowerKind k);
extern const KindRule kOffices, kTrading, kGrandHotel, kCheapHotel, kNewspaper, kLawFirm, kStudio, kHospital, kGrandFlats, kPlainFlats, kLofts, kSite;

// ---- shared pieces: NyTowerRooms.cpp ----
// The ground floor's front as the street sees it is in NyTowerShell; what is behind it
// begins at the same doors: the middle of each, along u.
std::vector<float> frontDoors(const TowerAt& t);
constexpr float kFrontDoor = 1.70f;              // how wide each is
const char* ordinal(int n);                      // "TWELFTH"
void roofStorey(Storey& k);                      // the same for all: hut, machines, rails, a tank
RoomLook look(const Vec3& wall, Ground g, const Vec3& fa, const Vec3& fb, TowerZone z = TowerZone::Staff);

bool onGlass(const Storey& k, int room, int wall);     // that wall is the outer one, windows and all: nothing hangs there
} } // namespace pm::nytower
