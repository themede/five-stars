// =============================================================================
//  Flow.h - traffic that thinks: everything of stream `flow` behind one door.
//
//      flow.init(net, walk, seed);                      // sets the lights' plan on the net
//      each frame, after driversTell and before Traffic::update:
//          flow.update(feed, dt);
//
//  What is in it: FlowLights (the signal plan), FlowRoute and FlowPilot (errands, ways,
//  lanes), and what the later rounds add below. docs/city/flow.md has the numbers.
// =============================================================================
#pragma once
#include <cmath>
#include "../world/FlowLights.h"
#include "FlowBike.h"
#include "FlowBus.h"
#include "FlowCabby.h"
#include "FlowCrash.h"
#include "FlowFare.h"
#include "FlowJam.h"
#include "FlowKerb.h"
#include "FlowNarrow.h"
#include "FlowPilot.h"
#include "FlowSchool.h"

namespace pm {

class WalkNet;
class CityFleet;
class CityService;
struct TrafficObstacle;

struct FlowFeed {
    double seconds = 0;
    int    day = 0;
    float  hour = 12;
    Vec3   eye;
    Traffic* traffic = nullptr;
    CityFleet* fleet = nullptr;
    CityService* service = nullptr;
    Drivers* drivers = nullptr;
    CurbCars* curb = nullptr;
    std::vector<TrafficObstacle>* obstacles = nullptr;
    float  rain = 0.0f;
    // The player's ride, for whoever drives him.
    bool   hired = false, aboard = false, arrived = false, siren = false;
    float  progress = 0.0f, meter = 0.0f;
    const char* where = "";
};

class Flow {
public:
    void init(RoadNet& net, WalkNet& walk, uint32_t seed = 0xF10Fu, const CityFleet* fleet = nullptr);
    void update(const FlowFeed& f, float dt);
    // How many of the most cars there may be are about at this hour: full at the two rushes, a quarter at four in the morning.
    static float volume(float hour);
    bool enabled = true;
    bool jams = true, crashes = true;
    bool manners = true;                 // false: cars turn and cross as they did before (for comparing)

    FlowLights lights;
    FlowRoads  roads;
    FlowRoute  route;
    FlowPilot  pilot;
    FlowKerb   kerb;
    FlowNarrow narrow;
    FlowJam    jam;
    FlowCrash  crash;
    FlowBus    bus;
    FlowBike   bike;
    FlowFare   fare;
    FlowSchool school;
    FlowCabby  cabby;

    // People, cones, flares, whistles: to be drawn with the street's other scenes.
    void scene(EventScene& s, float night) const;
    // Whoever of them stands in the road. Before update().
    void obstacles(std::vector<TrafficObstacle>& out) const { if (!enabled) return; crash.obstacles(out); bike.obstacles(out); }

private:
    void sense(const FlowFeed& f);
    RoadNet* m_net = nullptr;
    WalkNet* m_walk = nullptr;
    float    m_look = 0;
    void ride(const FlowFeed& f, float dt);
    double   m_seconds = 0;
    const CityFleet* m_fleet = nullptr;
    Vec3     m_eye;
    float    m_rain = 0;
    float    m_cabSpeed = 0;
    int      m_detours = 0;
    std::vector<int> m_near;
    std::vector<uint8_t> m_count;                            // by lane: who stands there
};

} // namespace pm
