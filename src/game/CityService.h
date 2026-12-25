// =============================================================================
//  CityService.h - everybody who works on wheels in New York: deliveries, refuse,
//  sweepers, police, fire and ambulance, the school run, coaches, couriers, the
//  carriages at the park.
//
//  CityFleet knows its few vehicles by name and has them all day. This is a staff:
//  some fifty of them, each with hours, a round and a reason to stop, taken on in a
//  street the viewer is not looking at and let go in another. Each is a ServiceRider
//  with one job (enum below); the shapes come from src/world/NyWagon.h.
//
//  They live on the same roads as Traffic and the buses and are blind to nobody:
//  everything in the road is shown to them with see...() before update(), and they
//  are shown to the others with obstacles(), senses() and boxes(). Two that would
//  meet in a junction settle it before either enters.
//
//      build()    the roads, the bus lines, the staff
//      see...()   everybody else, every frame, before
//      update()   one step
//      yield()    traffic moves over for a siren
//      boxes()    solid: holdOff() for the player's car, push() for feet, ray() for a shot
//
//  Four files: CityService.cpp who does what when, CityServiceDrive.cpp the driving,
//  CityServiceContact.cpp what others feel, see and hear of it, CityServiceRider the
//  line each one follows.
// =============================================================================
#pragma once
#include <vector>
#include "CityFleet.h"
#include "CityMap.h"
#include "CityServiceRider.h"
#include "../world/NyWagon.h"
#include "../world/Roads.h"

namespace pm {

class Traffic;
struct TrafficObstacle;
struct VehicleSense;
struct PunctualLight;
struct CityCar;
struct CitySiren;

enum class ServiceJob : int {
    Haul = 0,        // from one end of town to another: articulated, tanker, flatbed, mixer, tow truck
    Deliver,         // stops at shops, double parked with its hazards on
    Collect,         // from one heap of bags to the next
    Sweep,           // slowly along the gutter
    Watch,           // waits at a post, answers calls: fire, ambulance
    Patrol,          // drives about, answers calls
    Pitch,           // stands and sells
    School,          // children at stops, red lamps
    Terminal,        // coaches
    Ride,            // motorcycles, scooters, couriers
    Park             // round the park: pedicabs, carriages
};
enum class ServiceDoing : int { Away = 0, Driving, Standing, Call, Scene, Down };

struct ServiceSeen {
    enum What : int { Person = 0, Car, Bus, Service, Other };
    Vec3  pos, vel, fwd = Vec3(0, 0, 1);
    float half = 0.4f, wide = 0.3f;
    What  what = Person;
    int   index = -1;
    bool  parked = false;                // will not pull away soon: go round it
    bool  siren = false;
    bool  behind = false;                // a trailer
};

struct ServiceUnit {
    WagonKind    kind = WagonKind::BoxLorry;
    ServiceJob   job = ServiceJob::Haul;
    ServiceDoing doing = ServiceDoing::Away;
    int          look = 0;
    ServiceManners how;
    ServiceRider ride;
    WagonState   state;                  // as it is drawn
    bool  siren = false;                 // on a call, and heard
    bool  hazards = false, beacon = false;
    bool  working = false;               // the hopper, the ladder, the door
    bool  between = false;               // on a siren's route
    float wait = 0.0f;                   // seconds of standing left, or until it comes back to work
    float stood = 0.0f;                  // how long it has been standing at all
    float stuck = 0.0f;                  // ... in traffic, for no reason of its own
    int   past = -1;                     // somebody it squeezes by, for so long
    float pastFor = 0.0f;
    float held = 0.0f;                   // ... at a junction or a lane line that was not clear
    float kerb = 0.0f;                   // how far to the right it stops
    float blocked = 1e9f;                // along its way: where the nearest thing in it begins
    int   blockedBy = -1;                // what * 1000 + its index, for a test to tell
    int   gateBy = -1;                   // the same for the one it lets go first
    float blockedFor = 0.0f;
    float aside = 0.0f;                  // seconds since it pulled over for a siren
    float squeeze = 0.0f;                // seconds of going by with a hand between
    float apart = 0.0f;                  // ... and of getting out of a tangle
    bool  tight = false;                 // no room to pull out round what is ahead
    int   inside = -1;                   // the junction it is in
    float insideTill = 0.0f;
    bool  gate = false;                  // the last answer at the junction ahead, and when to ask again
    float gateAsk = 0.0f;
    int   pile = -1;                     // the heap it is going to
    int   leg = 0;                       // on a round
    int   call = -1;                     // the way the scene is on, and the place on it
    Vec3  scene;
    Vec3  slide;                         // knocked down: how fast it is still going, and to which side it lies
    float fall = 0.0f;
    bool  called = false;                // to set off as soon as it stands straight in its lane

    bool  out() const { return doing != ServiceDoing::Away; }
    bool  standing() const { return doing == ServiceDoing::Standing || doing == ServiceDoing::Scene || doing == ServiceDoing::Down; }
    bool  towing() const { return kind == WagonKind::Artic || (kind == WagonKind::Tow && state.work > 0.02f); }
};

struct ServicePile { Vec3 pos; float yaw = 0.0f; int which = 0; int taker = -1; bool gone = false; };

struct ServiceHit { int unit = -1; float t = 0.0f; Vec3 point, normal; bool rider = false; };

struct ServiceStats {
    int out = 0, sirens = 0, calls = 0, served = 0;         // served: stops, heaps, calls
    int recovered = 0;                                      // taken away because nothing moved, out of sight
    int plans = 0, failed = 0, fallen = 0;
};

class CityService {
public:
    // `fleet` so that nobody makes a delivery in front of a bus stop; both may be null.
    void build(const RoadNet& net, const CityMap& map, const Decks* decks, const CityFleet* fleet, uint32_t seed = 0x5E21u);

    // ---- before update(), every frame ---------------------------------------
    void see(const ServiceSeen& s) { m_seen.push_back(s); }
    void seePerson(const Vec3& at, const Vec3& vel);
    void seeCar(const Vec3& at, const Vec3& vel, const Vec3& fwd, float half, float wide);     // the player's; `at` on the road
    void seeTraffic(const Traffic& t);
    void seeFleet(const CityFleet& f);
    // For the buses, before CityFleet::update(). A LaneRider looks at the middle of what is
    // in its way, so a long one across its path is told to it in pieces.
    void seenBy(CityFleet& f) const;
    // `hour` 0..24. Nobody appears or vanishes within sight of `viewer`.
    void update(float dt, float hour, const Vec3& viewer);
    // After update(), before Traffic::update(): cars make way for a siren.
    void yield(Traffic& t, float dt) const;

    const std::vector<ServiceUnit>& units() const { return m_units; }
    const std::vector<ServicePile>& piles() const { return m_piles; }
    const ServiceStats& stats() const { return m_stats; }
    const ServiceRoads& roads() const { return m_roads; }
    // Something has happened there: the nearest of these goes. For the wanted system too.
    bool call(WagonKind kind, const Vec3& at);

    // ---- for everybody else (CityServiceContact.cpp) --------------------------
    // Everything solid, a trailer as a box of its own; `unit` says whose it is.
    struct Box { FleetPose pose; int unit; bool trailer; };
    const std::vector<Box>& boxes() const { return m_boxes; }
    // The player's car against all of them. True when it touched one.
    bool holdOff(Vehicle& car);
    // Somebody on foot, out of them: true when `feet` was moved.
    bool push(Vec3& feet, float radius) const;
    bool ray(const Vec3& from, const Vec3& dir, float most, ServiceHit& hit) const;
    // A hit on a rider, or on what a light one stands on: down it goes.
    void knock(int unit, const Vec3& push);
    void obstacles(std::vector<TrafficObstacle>& out) const;               // for Traffic
    void senses(std::vector<VehicleSense>& out) const;                     // for people
    void sounds(std::vector<CityCar>& cars, std::vector<CitySiren>& sirens) const;      // ids from kSoundId
    // Headlamps and beacons of the nearest, at most `most` lights. `dim` 0 by day .. 1 at night.
    void lights(const Vec3& eye, float dim, int most, std::vector<PunctualLight>& out) const;
    static constexpr int kSoundId = 4000;
    float safeSight = 180.0f;            // nobody appears nearer to the viewer than this

private:
    // CityService.cpp
    float  rnd() { m_rng = m_rng * 1664525u + 1013904223u; return (float)(m_rng >> 8) / 16777216.0f; }
    float  rnd(float a, float b) { return a + (b - a) * rnd(); }
    bool   onShift(const ServiceUnit& u) const;
    bool   bring(ServiceUnit& u);
    void   sendAway(ServiceUnit& u, float seconds);
    bool   clear(const Vec3& p, float room) const;
    bool   place(const ServiceUnit& u, const Vec3& around, float least, float most, bool stand, int& way, float& s);
    bool   head(ServiceUnit& u, int way, float s, float kerb);
    bool   headAnywhere(ServiceUnit& u, float least, bool stand, float kerb);
    bool   nextLeg(ServiceUnit& u);
    bool   collect(ServiceUnit& u);
    void   arrive(ServiceUnit& u);
    void   manage(ServiceUnit& u, float dt);
    void   dispatch(float dt);
    // CityServiceDrive.cpp
    void   look();                                   // who is where, from everybody's boxes
    void   drive(ServiceUnit& u, float dt);
    bool   mayEnter(ServiceUnit& u, const ServiceCross& c);
    bool   sweeps(ServiceUnit& u, const ServiceCross& c) const;
    void   unpick(Traffic& t, float dt) const;
    void   keepOut(Traffic& t, float dt) const;
    bool   laneFree(const ServiceUnit& u, float off, float patience) const;
    bool   clearBehind(const ServiceUnit& u) const;
    void   goRound(ServiceUnit& u, const ServiceSeen& o, float gap);
    Vec3   later(const ServiceSeen& o, float t) const;
    void   pose(ServiceUnit& u, float dt);
    void   box(const ServiceUnit& u, int i);
    int    indexOf(const ServiceUnit& u) const { return (int)(&u - m_units.data()); }

    const RoadNet* m_net = nullptr;
    const CityMap* m_map = nullptr;
    const Traffic* m_traffic = nullptr;
    const CityFleet* m_fleet = nullptr;
    RoadNet m_open;                                  // the same roads with every light green, for sirens
    CityMap m_openMap;
    ServiceRoads m_roads;
    std::vector<ServiceUnit> m_units;
    std::vector<ServicePile> m_piles;
    std::vector<ServiceSeen> m_seen, m_last;      // this frame's, and what it was
    std::vector<Box> m_boxes;
    std::vector<int> m_near;                         // scratch: of m_seen, who matters to this one
    Vec3  m_viewer;
    float m_hour = 12.0f, m_clock = 0.0f, m_nextCall = 25.0f;
    int   m_plansLeft = 1;                           // routes this frame
    uint32_t m_rng = 1;
    ServiceStats m_stats;
};

} // namespace pm
