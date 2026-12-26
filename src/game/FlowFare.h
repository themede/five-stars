// =============================================================================
//  FlowFare.h - cabs that look for a fare, and the ones a telephone has sent.
//
//  Somebody steps to the kerb and lifts an arm. The first free cab in the lane by the kerb
//  pulls over, a door shuts, and it is taken; further on it stops again and somebody gets
//  out. The one with the telephone in hand looks at number plates instead: his car is
//  already on its way and passes everybody else. Both stand in the lane for as long as it
//  takes, and whoever is behind has an opinion about it.
// =============================================================================
#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "../world/Roads.h"
#include "CityEvents.h"

namespace pm {

class Traffic;
class Drivers;

struct FlowFareMan {
    enum Step : uint8_t { Waits = 0, Stopping, GetsIn, Gone, GetsOut, Leaves } step = Waits;
    uint32_t seed = 1, car = 0;                              // the car that comes for him, or brings him
    bool     phone = false;
    LaneRef  lane; float s = 0.0f;                           // where the car is to stand
    Vec3     kerb, pos, door;
    float    yaw = 0.0f, clock = 0.0f, waited = 0.0f, travel = 0.0f, speed = 0.0f;
};

class FlowFare {
public:
    void init(const RoadNet& net, uint32_t seed);
    // After the pilot: it says stop, this says where.
    void update(Traffic& t, const Drivers& d, const Vec3& eye, float hour, float rain, float dt);
    void scene(EventScene& s) const;
    // Has this car a passenger?
    bool taken(uint32_t car) const { const auto i = m_cars.find(car); return i != m_cars.end() && i->second.ride > 0.0f; }
    const std::vector<FlowFareMan>& people() const { return m_men; }
    int most = 4;
    struct Counts { long long came = 0, picked = 0, dropped = 0, gaveUp = 0; double waited = 0; } counts;

private:
    struct Car { float ride = 0.0f, seen = 0.0f; bool fresh = true; };
    bool  spot(const Vec3& near_, float least, float most_, LaneRef& l, float& s);
    void  place(FlowFareMan& m) const;
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }
    const RoadNet* m_net = nullptr;
    std::vector<FlowFareMan> m_men;
    std::unordered_map<uint32_t, Car> m_cars;
    uint32_t m_dice = 1;
    float    m_next = 2.0f;
};

} // namespace pm
