// =============================================================================
//  FlowCrash.h - after the bang.
//
//  Two cars have met. The drivers' quarrel is in Drivers.h; this is everybody else, in the
//  order in which they come. Glass on the road and people who stop on the pavement to look.
//  Somebody rings the police. A patrol car comes through the jam the crash has made, the
//  constable puts out cones and, after dark, flares, and waves the cars by one side at a
//  time. Whatever still runs is driven away; for the rest there is a tow lorry. When the
//  last cone is in the boot the street is a street again. All of it takes as long as the
//  traffic lets it: the lorry has to get there like anybody else.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "CityEvents.h"

namespace pm {

class RoadNet;
class Traffic;
class CityService;
class FlowNarrow;
struct TrafficObstacle;

struct FlowSite {
    enum Phase : uint8_t { Fresh = 0, Called, Police, Towing, Sweeping, Over } phase = Fresh;
    int      id = 0;
    uint32_t cars[4] = { 0, 0, 0, 0 };
    int      count = 0;
    Vec3     pos;
    int      link = -1, dir = 0, node = -1;                  // node: it is in a junction
    float    s0 = 0.0f, s1 = 0.0f, side = 0.0f;              // what of the lane it takes, along it
    float    clock = 0.0f, age = 0.0f;                       // of the phase, and of all
    float    energy = 0.0f;
    bool     police = false, tow = false;                    // they have been sent
    int      left = 0;                                       // wrecks still there
    float    hook = 0.0f;                                    // seconds the lorry has been at the present one
    float    cones = 0.0f;                                   // how many stand
    uint32_t seed = 1;
    struct Looker { Vec3 at; float yaw; uint32_t seed; float from, until; int does; };
    std::vector<Looker> lookers;
    std::vector<Vec3>   glass;
};

class FlowCrash {
public:
    void init(const RoadNet& net, uint32_t seed);
    // After Traffic::update of the last frame: its impacts are read here.
    void update(Traffic& t, CityService* service, FlowNarrow& narrow, const Vec3& eye, float dt);

    const std::vector<FlowSite>& sites() const { return m_sites; }
    void scene(EventScene& s, float night, float seconds) const;
    void obstacles(std::vector<TrafficObstacle>& out) const;
    struct Counts { long long sites = 0, police = 0, towed = 0, drove = 0, cleared = 0; double open = 0; } counts;
    int most = 4;                                            // at once; whatever happens beyond is as it was

private:
    void  begin(const Traffic& t, int a, int b, const Vec3& at, float energy);
    void  measure(FlowSite& s, const Traffic& t) const;
    Vec3  along(const FlowSite& s, float at, float side) const;
    Vec3  constable(const FlowSite& s) const;
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }

    const RoadNet* m_net = nullptr;
    std::vector<FlowSite> m_sites;
    int      m_number = 0;
    uint32_t m_dice = 1;
};

} // namespace pm
