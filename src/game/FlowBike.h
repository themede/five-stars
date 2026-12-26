// =============================================================================
//  FlowBike.h - people on bicycles.
//
//  They ride in the strip between the moving cars and the parked ones, past the queue at
//  the light, and out into the lane when a lorry stands in their way. A courier takes the
//  red if nobody comes; somebody going to work waits with a foot on the kerb. They are there
//  near the player only, as many as the hour and the weather would have.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../world/Roads.h"
#include "CityEvents.h"

namespace pm {

class Traffic;
struct TrafficObstacle;

struct FlowCyclist {
    uint32_t id = 0;
    LaneRef  lane, next;
    float    s = 0.0f, side = 0.0f, want = 0.0f;             // to the right of the lane's middle
    float    v = 0.0f, top = 5.5f, nerve = 0.5f;             // nerve: how much of a red light is advice
    PathSpan span; float t = 0.0f;                           // across a junction, and metres along it
    bool     inside = false, waits = false, courier = false, runs = false;      // runs: this red
    float    turned = 0.0f, lean = 0.0f, yaw = 0.0f, stood = 0.0f, age = 0.0f, bell = 0.0f;
    Vec3     pos;
    int      look = 0;
};

class FlowBike {
public:
    void init(const RoadNet& net, uint32_t seed);
    void update(const Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye, float hour, float rain, float dt);
    void scene(EventScene& s, float seconds, float night) const;
    // For the cars: they leave him room, and do not queue up behind one who rides beside the lane.
    void obstacles(std::vector<TrafficObstacle>& out) const;
    static float crowd(float hour, float rain);              // 1: the most there ever are
    const std::vector<FlowCyclist>& all() const { return m_all; }
    int most = 14;
    struct Counts { long long came = 0, reds = 0, waited = 0, round = 0; double metres = 0; } counts;

private:
    bool  spawn(const Traffic& t, const Vec3& eye);
    bool  onward(FlowCyclist& c);
    float edge(const LaneRef& l) const;                      // where on this lane one rides
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }
    const RoadNet* m_net = nullptr;
    std::vector<FlowCyclist> m_all;
    uint32_t m_dice = 1, m_ids = 0;
    float    m_clock = 0.0f;
};

} // namespace pm
