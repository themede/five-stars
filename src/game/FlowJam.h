// =============================================================================
//  FlowJam.h - why it stands, and who does something about it.
//
//  A queue has a head, and the head has a reason: a red light, a van in the second row, two
//  cars that have met, a street that is full beyond the junction. FlowJam walks every queue
//  to its head once a second and keeps, for each way, how long it is and what it waits for.
//  From that come three things people do about it: drivers further back go another way
//  (FlowRoute hears of it), an officer walks to a junction that is blocked and takes over
//  from the lights until it runs again, and those who listen to the wireless know the name
//  of the street.
//
//  A junction can lock: four queues, each with its tail in the way of the next. Nobody can
//  undo that by waiting. The one with the most room behind or beside gives way, and until it
//  has cleared nobody else drives in.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "CityEvents.h"
#include "../world/FlowLights.h"

namespace pm {

class Traffic;
class FlowRoute;
struct TrafficObstacle;

enum class FlowCause : uint8_t { None = 0, Light, Full, People, SecondRow, Wreck, Works, Locked, Bus, Count };
const char* flowCauseName(FlowCause c);

struct FlowQueue {                       // of one way
    int       cars = 0;                  // that stand or crawl one behind the other, in the longest lane
    FlowCause cause = FlowCause::None;
    float     since = 0.0f;              // seconds it has been a jam: eight cars or more
    int       from = -1;                 // the way it spilled over from, if it did
};

struct FlowOfficer {                     // in the middle of a junction, with a whistle
    int    node = -1;
    Vec3   pos, from, to;
    float  yaw = 0.0f, travel = 0.0f, speed = 0.0f;
    float  clock = 0.0f, calm = 0.0f;    // calm: seconds since it last stood
    enum Step : uint8_t { Coming = 0, Works, Going } step = Coming;
    uint32_t seed = 1;
};

class FlowJam {
public:
    void init(const RoadNet& net, FlowLights& lights, FlowRoute& route, uint32_t seed);
    void update(Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye, double now, float dt);

    const FlowQueue& queue(int way) const { return m_ways[(size_t)way]; }
    const std::vector<FlowOfficer>& officers() const { return m_officers; }
    void scene(std::vector<EventPerson>& people, std::vector<EventNoise>& noise) const;

    // "It stands on Broadway northbound: a van in the second row." Empty when it runs.
    int  worst() const { return m_worst; }                   // the way with the longest jam, or -1
    bool locked(int node) const { return node >= 0 && node < (int)m_locks.size() && m_locks[(size_t)node].since > kLocked; }

    struct Counts { long long jams = 0, dissolved = 0, locks = 0, officers = 0; double seconds = 0; int longest = 0; } counts;
    static constexpr float kLocked = 14.0f;                  // seconds nothing moves in a junction
    int   mostOfficers = 2;

private:
    struct Lock { float since = 0.0f, stood = 0.0f; uint32_t gives = 0; };
    void  look(Traffic& t, const std::vector<TrafficObstacle>* others, float dt);
    void  unlock(Traffic& t, float dt);
    void  walk(float dt, const Vec3& eye);
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }

    const RoadNet* m_net = nullptr;
    FlowLights* m_lights = nullptr;
    FlowRoute*  m_route = nullptr;
    std::vector<FlowQueue> m_ways;
    std::vector<Lock> m_locks;
    std::vector<FlowOfficer> m_officers;
    std::vector<int> m_head;                                 // by car: the first of its queue
    float    m_clock = 0.0f;
    double   m_now = 0;
    int      m_worst = -1;
    uint32_t m_dice = 1;
};

} // namespace pm
