// =============================================================================
//  FlowKerb.h - from the lane to the kerb and back again.
//
//  Whoever has come to the street he was going to looks for a place. If there is one
//  ahead on his side he stops beside the gap in front of it and backs in; that part is
//  driven by CurbCars, which the car is handed to where it stands, so nothing jumps.
//  If there is none he goes round the block, looks in the next street, and in the end
//  stands in the second row with his hazards on, or gives it up. A van with boxes does
//  not even look. In return, whoever pulls out of a parked row is handed to the traffic
//  as soon as he is straight in his lane, and has an errand of his own like all others.
// =============================================================================
#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "CurbCars.h"
#include "FlowPilot.h"

namespace pm {

class FlowKerb {
public:
    void init(const RoadNet& net, FlowPilot& pilot, uint32_t seed);
    // Each frame before the pilot. `curb` may be null: then errands end where they end.
    void update(Traffic& t, CurbCars* curb, const Vec3& eye, double now, float hour, float dt);

    enum class Doing : uint8_t { Look = 0, Beside, Round, Second };
    struct Search {
        Doing  doing = Doing::Look;
        int    place = -1;
        float  stop = 0.0f;                  // metres along the lane, for the middle of the car
        float  since = 0.0f, stood = 0.0f, dwell = 0.0f, looked = 0.0f;
        int    rounds = 0;
        double seen = 0;
    };
    const Search* search(uint32_t car) const { const auto i = m_all.find(car); return i == m_all.end() ? nullptr : &i->second; }
    bool second(uint32_t car) const { const Search* s = search(car); return s && s->doing == Doing::Second && s->stood > 0.0f; }

    struct Counts { long long looked = 0, parked = 0, round = 0, second = 0, gaveUp = 0, left = 0, invited = 0; double seconds = 0; } counts;

private:
    static bool arrived(void* me, FlowTrip& t, TrafficCar& c, float dt) { return ((FlowKerb*)me)->look(t, c, dt); }
    bool  look(FlowTrip& t, TrafficCar& c, float dt);        // false: he is done here
    int   placeFor(const TrafficCar& c, float goal) const;
    bool  goRound(FlowTrip& t, TrafficCar& c, Search& s);
    void  invite(Traffic& t, float dt);
    bool  now_(double since) const { return m_now - since < 150.0; }
    bool  secondRowFree(const TrafficCar& c, float at) const;
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }

    const RoadNet* m_net = nullptr;
    FlowPilot* m_pilot = nullptr;
    CurbCars*  m_curb = nullptr;
    Traffic*   m_traffic = nullptr;
    std::unordered_map<uint32_t, Search> m_all;
    std::unordered_map<int, uint32_t> m_meant;               // place -> who is on his way to it
    std::unordered_map<uint32_t, double> m_invited;          // who was asked over, and when
    float m_next = 0.0f;
    std::vector<uint32_t> m_gone;                            // handed over this frame
    std::vector<std::vector<int>> m_places;                  // by link * 2 + (side < 0)
    const CurbCars* m_known = nullptr;
    Vec3     m_eye;
    float    m_hour = 12;
    double   m_now = 0;
    uint32_t m_dice = 1;
};

} // namespace pm
