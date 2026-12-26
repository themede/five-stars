// =============================================================================
//  FlowBus.h - the timetable, the people at the stop, and the lane that is theirs.
//
//  A line has a headway by the hour. People come to a stop one by one, more of them at
//  eight than at noon, and a bus stands as long as they need to get on. That is why buses
//  bunch: the late one finds more people, gets later, and the one behind finds nobody. The
//  driver who is early waits at a stop with a clock; the one with his follower on his bumper
//  lets people off and leaves the rest to him.
//
//  On an avenue of three lanes or more the kerb lane belongs to the buses by day. Most
//  drivers keep out of it until the block they turn in; some do not (FlowPilot asks here).
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "CityEvents.h"
#include "CityFleet.h"

namespace pm {

class RoadNet;

struct FlowStop {
    int   line = 0, index = 0;
    Vec3  at;                            // on the lane
    float yaw = 0.0f;
    float waiting = 0.0f;                // people; a fraction is one who is still round the corner
    float last = 0.0f;                   // seconds since a bus left
    float rate = 0.0f;                   // people a minute at noon
    uint32_t seed = 1;
};

struct FlowRide {                        // a bus, beside CityFleet::Bus
    float aboard = 0.0f;
    float late = 0.0f;                   // seconds behind the headway it should keep; negative: early
    float stood = 0.0f;                  // at this stop
    float board = 0.0f, alight = 0.0f;   // still to get on and off here
    float since = 0.0f;                  // since it left the last stop
    int   stop = -1;
    bool  was = false, holding = false, held = false, skips = false;
};

class FlowBus {
public:
    void init(const RoadNet& net, const CityFleet& fleet, uint32_t seed);
    // After CityFleet::update: how long each stands is decided here.
    void update(CityFleet& fleet, float hour, float dt);

    // How many minutes until the next one, for a board at the stop. Negative: nobody knows.
    float minutes(const CityFleet& fleet, int line, int stop) const;
    static float headway(float hour);                        // seconds between two of a line, as printed
    static float crowd(float hour);                          // 1 at noon

    // The bus lane: which one it is on this side of the street, or -1.
    int  lane(int link, int dir) const { return link >= 0 && (size_t)(link * 2 + dir) < m_lane.size() ? m_lane[(size_t)(link * 2 + dir)] : -1; }
    static bool inForce(float hour) { return hour >= 7.0f && hour < 19.0f; }

    void scene(EventScene& s, const CityFleet& fleet, const Vec3& eye, float night, float rain) const;

    const std::vector<FlowStop>& stops() const { return m_stops; }
    const std::vector<FlowRide>& rides() const { return m_rides; }
    struct Counts { long long calls = 0, boarded = 0, left = 0, held = 0, skipped = 0; double waited = 0, gap = 0, gapSq = 0; long long gaps = 0; } counts;

private:
    int stopOf(int line, int index) const;
    const RoadNet* m_net = nullptr;
    std::vector<FlowStop> m_stops;
    std::vector<int>      m_first;                           // of each line in m_stops
    std::vector<FlowRide> m_rides;
    std::vector<int8_t>   m_lane;                            // by way
};

} // namespace pm
