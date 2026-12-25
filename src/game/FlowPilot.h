// =============================================================================
//  FlowPilot.h - where everybody in the traffic is going, and how they mean to get there.
//
//  A car of Traffic knows its lane. Its driver (Drivers.h) has a temper. Here is the third
//  thing: an errand. To work, home, to a shop with a van full of boxes, across town to
//  somebody's birthday. From the errand come a street and a side of it, from the street a
//  way through town (FlowRoute), and from the way what Traffic needs at each junction: which
//  road out of it, and which lane to be in long before.
//
//  A driver who hears or sees that it stands ahead looks again, and goes round if that is
//  quicker. One who misses his turn finds another way from where he is.
//
//      pilot.init(net, roads, route, seed);
//      each frame, after driversTell:  pilot.update(traffic, drivers, now, hour, dt);
// =============================================================================
#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "FlowRoute.h"

namespace pm {

class Traffic;
class FlowBus;
class Drivers;
struct TrafficCar;

enum class FlowErrand : uint8_t {
    Work = 0, Home, Shop, School, Deliver, Visit, Evening, Fare, Through, Count
};
constexpr int kFlowErrands = (int)FlowErrand::Count;
const char* flowErrandName(FlowErrand e);

// What draws people to a street: houses, offices, shops... each 0..1.
struct FlowPull { float homes = 0.3f, work = 0.3f, shops = 0.3f, night = 0.1f, goods = 0.2f; };

struct FlowTrip {
    uint32_t   id = 0;
    FlowErrand errand = FlowErrand::Through;
    std::vector<int> ways;               // from where it was planned to the street of the goal
    size_t     at = 0;                   // the one it is on
    float      goalS = 0.0f;             // metres along the last
    FlowTaste  taste;
    bool       planned = false, last = false;      // last: in the street it is going to
    int        shutAt = -1;              // the street in which he saw that the next one was closed
    int        way = -1;                 // where it was a moment ago ...
    double     since = 0;                // ... and from when
    bool       whole = false;            // it has been in this street since its beginning
    float      stands = 0.0f, look = 0.0f, think = 0.0f, waits = 0.0f;
    int        rounds = 0, detours = 0, misses = 0;
    double     began = 0;
};

class FlowPilot {
public:
    const FlowBus* buses = nullptr;      // whose lane to keep out of
    void init(const RoadNet& net, const FlowRoads& roads, FlowRoute& route, uint32_t seed);
    // What is where, for the errands. Without it the districts are guessed from the map.
    void pull(int way, const FlowPull& p) { m_pull[(size_t)way] = p; m_drawn = false; }
    const FlowPull& pull(int way) const { return m_pull[(size_t)way]; }

    void update(Traffic& t, const Drivers& drivers, double now, float hour, float dt);

    const FlowTrip* trip(uint32_t id) const { const auto i = m_all.find(id); return i == m_all.end() ? nullptr : &i->second; }
    FlowTrip*       trip(uint32_t id)       { const auto i = m_all.find(id); return i == m_all.end() ? nullptr : &i->second; }
    // Somewhere else, from here: used by whoever gives them work.
    bool send(FlowTrip& t, const TrafficCar& c, int way, float s, FlowErrand e);
    FlowErrand errandAt(float hour, float dice) const;
    int   somewhere(FlowErrand e, const Vec3& from, uint32_t& dice);       // a way to go to
    // Whoever is in the last street of the way: what then is not this file's business.
    // False: it has not been dealt with, and he thinks of another errand.
    bool  (*arrive)(void* who, FlowTrip& t, TrafficCar& c, float dt) = nullptr;
    void*  arriveWho = nullptr;

    struct Counts { long long trips = 0, detours = 0, misses = 0, arrived = 0, failed = 0, early = 0; } counts;
    int   searchesPerFrame = 2;

private:
    void  order(FlowTrip& t, TrafficCar& c, const Traffic& all, float dt);
    bool  plan(FlowTrip& t, const TrafficCar& c, float hour);
    bool  replan(FlowTrip& t, const TrafficCar& c, bool must);
    int   bestLane(const FlowTrip& t, const TrafficCar& c, const Traffic& all) const;
    void  guess();
    void  draw();

    const RoadNet* m_net = nullptr;
    const FlowRoads* m_roads = nullptr;
    FlowRoute* m_route = nullptr;
    std::unordered_map<uint32_t, FlowTrip> m_all;
    std::vector<FlowPull> m_pull;
    std::vector<float> m_sum[5];                             // running sums of each pull
    bool     m_drawn = false;
    std::vector<int> m_scratch;
    double   m_now = 0;
    float    m_hour = 12;
    int      m_left = 0;                                     // searches this frame
    uint32_t m_dice = 1;
    uint32_t m_sweep = 0;
};

} // namespace pm
