// =============================================================================
//  CurbCars.h - the cars that stand along the kerbs, as things.
//
//  Both sides of every street with room for it (RoadLink::parking) are divided into
//  places once, by the street's own number, so a street is the same each time one
//  comes back. Which car stands on a place is a function of the day and the hour:
//  half of them belong to somebody who lives there, the others change every few
//  hours, and nothing is stored about a street nobody is in.
//
//  Near the player a change is not a jump. Somebody unlocks the car, gets in, waits
//  for a gap, pulls out and drives off along the lanes; somebody else comes down the
//  street, stops past a gap and backs into it. A delivery van stands in the lane with
//  its flashers on. A car that is shot at, blown at or run into cries out, blinks and
//  keeps its broken windows and flat tyres for as long as anybody can see it.
//
//  No device here: CurbCarsRender draws it. All events go out as a list for whoever
//  has sounds and people to spare.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>
#include "../world/NewYork.h"
#include "../world/NyCars.h"
#include "../world/Roads.h"

namespace pm {

// A stretch of kerb for one car.
struct CurbPlace {
    Vec3     at;                         // its middle, on the asphalt
    float    yaw = 0;                    // the way a car on that side faces
    float    len = 4.6f;                 // no longer car than this
    float    ahead = 0;                  // free metres before the next place, or before a corner or a hydrant
    int      link = -1;
    int      side = 1;                   // of the link: +1 with its direction, -1 against it
    float    s = 0;                      // of the middle, metres along the link
    float    slope = 0;                  // the street rises this much a metre, the way a car faces
    int      group = -1;
    uint32_t seed = 1;
};
struct CurbCar {                         // who stands there
    NyCarId  model = NyCarId::Pip;
    int      look = 0;
    Vec3     paint = Vec3(.4f, .4f, .4f);
    uint32_t seed = 0;
    float    off = 0;                    // how far from the middle of its lane of parked cars, and how crooked
    float    skew = 0;
    bool     here = false;
    bool     turned = false;             // came in nose first from the other side
};

// How one looks this frame. For a parked car nobody has touched only the first six say anything.
struct CurbPose {
    int      place = -1;                 // -1: it has left its place, or stands in the road
    NyCarId  model = NyCarId::Pip;
    int      look = 0;
    Vec3     paint;
    Vec3     pos;                        // the origin of the model: under its middle, on the ground
    float    yaw = 0;
    float    pitch = 0, roll = 0;        // on a flat tyre, or rocking on its springs
    float    slope = 0;                  // of the hill it stands on, the way it faces; `pitch` has it too
    float    steer = 0, spin = 0;        // of the wheels, radians
    uint8_t  broken = 0;                 // bits by NyCarPane
    uint8_t  flat = 0;                   // bits by wheel, as in NyCarModel::wheelAt
    uint8_t  lit = 0;                    // bits by NyCarLamp
    int8_t   clamp = -1;                 // the wheel it is on
    bool     ticket = false;
    bool     moving = false;
    bool     merged = false;             // its body is in its group's mesh: only the clamp and the ticket are extra
    Mat4     world() const;
};

enum class CurbEventKind : int {
    AlarmOn = 0, AlarmOff,               // a siren under a bonnet, until AlarmOff of the same car
    Chirp,                               // locked or unlocked from the pavement, the lamps blink once
    Glass, Tyre, Metal,                  // a window bursts, a tyre hisses, a dent
    GetIn, GetOut,                       // somebody at the driver's door: `yaw` is the way he looks, `seconds` how long it takes
    Door, Engine,                        // a door falls shut; an engine starts
    PullOut, Arrive, Horn,
    Unload,                              // the driver of a delivery van carries parcels from its tail to `to`, for `seconds`
    Ticket, Clamp, Count                 // a warden stands on the pavement beside the windscreen, writing, for `seconds`
};
struct CurbEvent {
    CurbEventKind kind = CurbEventKind::Chirp;
    int      car = 0;                    // the same number for all of one car's events
    NyCarId  model = NyCarId::Pip;
    Vec3     pos, to;
    float    yaw = 0, seconds = 0;
};

// Something on the road for others to stop behind: a car pulling out, a van that unloads.
struct CurbBlock { int car = 0; Vec3 pos, vel, fwd; float halfLength = 2.2f, halfWidth = .9f; };
struct CurbSight { Vec3 pos, vel; float half = 2.2f; };        // a car of the traffic, a bus, the player's: what a driver looks out for

struct CurbFeed {
    int   day = 0;
    float hour = 12;
    Vec3  eye, look = Vec3(0, 0, 1);     // the camera
    Vec3  player;                        // on his feet, or the car he is in
    float night = 0;                     // 0..1, as the street lamps
    const std::vector<CurbSight>* road = nullptr;
};

struct CurbTrace { float t = 0; int place = -1; int mover = -1; Vec3 pos, nrm; };
struct CurbFound {                       // a car the player can reach
    int     place = -1;
    NyCarId model = NyCarId::Pip;
    int     look = 0;
    Vec3    paint, pos, door;            // door: where one stands to open it, on the ground
    float   yaw = 0;
    float   away = 0;                    // metres from the asker to its side
    bool    alarmed = false, clamped = false;
    uint8_t broken = 0, flat = 0;
};

class CurbCars {
public:
    // Once, after the roads are laid. keepClear() before it, for doors nobody may stand in front of.
    void keepClear(const Vec3& at, float radius) { m_shut.push_back({ at, radius }); }
    void survey(const NewYork& city, const RoadNet& net);
    void update(const CurbFeed& f, float dt);
    const std::vector<CurbEvent>& events() const { return m_events; }        // of the last update, and of what was done to them before it

    // ---- what stands and what drives
    const std::vector<CurbPlace>& places() const { return m_places; }
    CurbCar  planned(int place, int day, float hour) const;                  // by the calendar alone
    CurbCar  carAt(int place) const;                                         // with whoever has driven off since
    CurbPose pose(int place, const CurbCar& c) const;
    const std::vector<CurbPose>& loose() const { return m_loose; }           // moving, damaged, blinking: draw each by itself
    bool     isLoose(int place) const { const auto k = m_state.find(place); return k != m_state.end() && k->second.apart(); }
    // Runs of up to four neighbours: what is merged into one mesh. `version` changes with what stands in them.
    struct Group { Vec3 lo, hi; int first = 0, count = 0, cell = -1; uint32_t version = 0; };
    const std::vector<Group>& groups() const { return m_groups; }
    // Eighty metres square: what is merged when it is far off. Only the awake ones know their cars.
    struct Cell { Vec3 lo, hi; std::vector<int> groups; bool awake = false; uint32_t version = 0; };
    const std::vector<Cell>& cells() const { return m_cells; }
    const std::vector<int>&  awake() const { return m_awake; }

    // ---- for the rest of the game
    void solidsNear(const Vec3& p, float radius, std::vector<NewYork::Solid>& out) const;
    const std::vector<CurbBlock>& blocks() const { return m_blocks; }        // to TrafficObstacle, each frame
    const std::vector<int>& shut() const { return m_blocked; }               // links with a van in the lane: with the events' own to RoadNet::setShut, sorted
    bool trace(const Vec3& from, const Vec3& dir, float reach, CurbTrace& hit) const;
    void shoot(const CurbTrace& hit);                                        // a round: glass, a tyre or a dent
    void bump(const Vec3& at, float radius, float speed);                    // a car, a body, a fist: m/s
    void blast(const Vec3& at, float radius);
    // The player at a door. take() leaves the place empty until tomorrow.
    bool find(const Vec3& from, float reach, CurbFound& out) const;
    bool take(int place);
    // Those a box that moves so will be in within `seconds`, and one of them let go of: it is
    // somebody else's from now on, where `out` says. `speed` is what it is hit with.
    void inTheWay(const Vec3& at, float yaw, float halfWidth, float halfLength, const Vec3& vel, float seconds, std::vector<int>& places) const;
    bool knock(int place, float speed, CurbPose& out);
    void give(int place, NyCarId model, int look, const Vec3& paint);        // he has parked one himself

    // For tests and pictures.
    // flow: the traffic parks for itself (FlowKerb.h). Whether one could back in there now; a car of the
    // traffic that has stopped kSwingIn metres before the place, `s` along its lane, does so from where it
    // stands; and one that has pulled out is offered to the traffic, which says whether it takes it.
    static constexpr float kSwingIn = 8.2f;
    bool freePlace(int place) const;
    bool adopt(int place, const CurbCar& c, float s);
    std::function<bool(const LaneRef& lane, float s, float v, const CurbCar& c)> handOver;
    bool leaveNow(int place);
    bool comeNow(int place, const CurbCar& c);
    bool unloadNow(int link, float s, int side);
    int  driving() const { return (int)m_drives.size(); }
    struct Stats { int awakeCars = 0, driving = 0; double microseconds = 0; };
    const Stats& stats() const { return m_stats; }
    float sightRange = 185.0f;           // nothing is known of streets further off

    static constexpr float kFree = 2.7f;  // metres before a car from which it can be driven straight out

private:
    struct Clear { Vec3 at; float r; };
    struct Kept {                        // of a car that is no longer like the others
        uint8_t broken = 0, flat = 0;
        int8_t  clamp = -1;
        bool    ticket = false;
        float   alarm = 0, blink = 0, clock = 0;                 // seconds left, and of its own
        float   rock = 0, rockV = 0;                             // radians on its springs
        float   hushed = 0;                                      // an alarm that has been going long enough
        bool apart() const { return broken || flat || alarm > 0 || blink > 0 || rock != 0 || rockV != 0; }
        bool plain() const { return !apart() && clamp < 0 && !ticket; }
    };
    struct Path { std::vector<Vec3> p; std::vector<float> s; float len() const { return s.empty() ? 0 : s.back(); } };
    enum class Step { Boarding, Waiting, Out, Away, Coming, Backing, Unloading };
    struct Drive {
        Step     step = Step::Boarding;
        int      id = 0, place = -1;
        CurbCar  car;
        Kept     kept;
        Path     path;                                           // of the middle of the rear axle
        float    at = 0, v = 0, wait = 0, clock = 0, spin = 0, patience = 0;
        LaneRef  lane;                                           // the one the path ends in
        struct Line { float s; int node, link; };
        std::vector<Line> lines;                                 // lights on the way
        bool     delivery = false, braking = false;
        uint32_t dice = 1;
    };

    // CurbCars.cpp
    void   wake(int cell);
    void   refresh(int cell, bool all);
    void   put(int place, const CurbCar& c);
    void   touched(int place);
    bool   seen(const Vec3& p, float half = 3) const;
    CurbCar draw(uint32_t seed, float len, float hour) const;
    Kept&  keep(int place) { Kept& k = m_state[place]; touched(place); return k; }
    void   say(CurbEventKind k, int car, NyCarId model, const Vec3& pos, float yaw = 0, float seconds = 0, const Vec3& to = Vec3());
    // CurbCarsDrive.cpp
    void   schedule(float dt);
    bool   step(Drive& d, float dt);                             // false: gone
    bool   leave(int place, const CurbCar& c, const Kept& k);
    bool   come(int place, const CurbCar& c, bool delivery);
    void   lay(Path& to, const Vec3& p) const;
    Vec3   on(const Path& p, float s, Vec3* dir = nullptr) const;
    bool   swing(int place, const CurbCar& c, const Vec3& to, Path& path) const;   // from the kerb to a point of the lane; false: it would scrape a neighbour
    void   lengthen(Drive& d) const;
    float  room(const Drive& d, float& speed) const;             // to whoever is in the way
    bool   gap(const Vec3& at, const Vec3& dir) const;           // nobody is coming
    CurbPose poseOf(const Drive& d) const;
    // CurbCarsHands.cpp
    void   alarm(int place, const CurbCar& c, float seconds);
    void   nurse(float dt);                                      // alarms, springs, wardens
    void   box(const CurbPose& p, Vec3& centre, Vec3& half, Vec3& topCentre, Vec3& topHalf) const;

    const RoadNet* m_net = nullptr;
    std::vector<Clear> m_shut;
    std::vector<CurbPlace> m_places;
    std::vector<Group> m_groups;
    std::vector<Cell>  m_cells;
    std::vector<CurbCar> m_now;                                  // by place; good for awake cells
    std::vector<uint8_t> m_held;                                 // by place: a drive has it, or it was changed by hand today
    std::unordered_map<int, Kept> m_state;
    std::unordered_map<int, std::pair<int, CurbCar>> m_hand;     // by place: until the end of that day
    std::vector<int> m_awake, m_blocked;
    std::vector<Drive> m_drives;
    std::vector<CurbPose> m_loose;
    std::vector<CurbBlock> m_blocks;
    std::vector<CurbEvent> m_events, m_later;
    bool     m_inside = false;                                   // in update(): what is said between two of them waits for the next
    CurbFeed m_feed;
    Stats  m_stats;
    size_t m_turn = 0;
    int    m_number = 0;
    float  m_next = 12, m_nextVan = 45, m_nextWarden = 50;
    uint32_t m_dice = 0x5EED1u;
    float  roll() { m_dice = m_dice * 1664525u + 1013904223u; return (float)(m_dice >> 16) / 65536.0f; }
};

} // namespace pm
