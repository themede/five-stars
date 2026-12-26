// =============================================================================
//  CityFleet.h - the vehicles that work for the city: the cab the player hires and
//  the buses on their lines.
//
//  Traffic is a crowd: any car will do and none is remembered. These few are known
//  by name for the whole session, go from stop to stop wherever the player is, and
//  can be ridden. Each is a LaneRider with a size and a job.
//
//  The rest of the game sees them as it sees any car: poses() for whoever steps
//  out of the way of cars, brakes for them, or runs into them.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "LaneRider.h"

namespace pm {

class Vehicle;
struct Mat4;

enum class FleetKind : int { Cab = 0, Bus };

struct FleetPose {
    Vec3  pos;                 // on the road, under the middle of the body
    float yaw = 0.0f, pitch = 0.0f, speed = 0.0f, spin = 0.0f;
    float halfLength = 2.3f, halfWidth = 0.9f, height = 1.45f, mass = 1500.0f;
    FleetKind kind = FleetKind::Cab;
    bool  braking = false, doors = false;
    int   blinker = 0;
    Vec3  forward() const { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
    Vec3  right() const { return Vec3(std::cos(yaw), 0, -std::sin(yaw)); }
};

struct BusStop { std::string name; Vec3 at; float yaw = 0.0f; };       // `at` is on the lane
struct BusLine {
    std::string name;                    // "M3"
    std::vector<BusStop> stops;          // round and round
    float length = 0.0f;                 // of one round, m
};

// Two boxes seen from above, for a car that runs into one of these.
struct BoxTouch { Vec3 normal, point; float depth = 0.0f; };       // normal: out of b, into a
bool boxesTouch(const Vec3& a, const Vec3& aFwd, float aHalfL, float aHalfW,
                const Vec3& b, const Vec3& bFwd, float bHalfL, float bHalfW, BoxTouch& out);

// The player's car against one of them: out of the way, and the blow. They are far
// heavier than they look, being on rails; the car takes all of it.
bool holdOffFleet(Vehicle& car, const FleetPose& p);

class CityFleet {
public:
    // `busesPerLine` spread evenly round each line.
    void build(const RoadNet& net, const CityMap& map, int busesPerLine = 2);

    // Before update(), for everybody in or on the road.
    void watch(const Vec3& at, const Vec3& vel, float halfLength, float halfWide);
    void update(float dt);

    // ---- the cab ----------------------------------------------------------
    // Brings the cab to the kerb by `player`. When it is far off it is put on a
    // road near `from` first (somewhere the player is not looking). `stand` is
    // where it will pull up.
    bool callCab(const Vec3& player, const Vec3& from, Vec3& stand);
    // Seconds the cab has stood on its way, lights included. loseCab(): that one is given up, the next call brings another.
    float cabStill() const { return m_cabStill; }
    void  loseCab() { m_cabOut = false; }
    bool sendCab(const Vec3& to);
    void parkCab(const Vec3& at);
    LaneRider&       cab() { return m_cab; }
    const LaneRider& cab() const { return m_cab; }
    bool cabOut() const { return m_cabOut; }
    int  cabNumber() const { return m_cabNumber; }           // another one, another driver

    // ---- the buses ----------------------------------------------------------
    struct Bus {
        LaneRider ride;
        int   line = 0, next = 0;        // the stop it is going to, or stands at
        float wait = 0.0f;               // seconds left at the stop
        float stood = 0.0f;              // and spent there
        bool  atStop = false;
        float spin = 0.0f;
    };
    const std::vector<BusLine>& lines() const { return m_lines; }
    const std::vector<Bus>& buses() const { return m_buses; }
    // The bus with its doors open within `reach` of p, or -1.
    int  boardable(const Vec3& p, float reach = 3.5f) const;
    // Where a passenger stands on it, and where they step off (the kerb side).
    Vec3 aboard(int bus) const;
    Vec3 stepOff(int bus) const;
    const BusStop& nextStop(int bus) const;
    float dwell = 9.0f;
    // How much longer it stands where it stands (FlowBus.h).
    void  stand(int bus, float seconds) { if (bus >= 0 && bus < (int)m_buses.size() && m_buses[(size_t)bus].atStop) m_buses[(size_t)bus].wait = seconds; }

    const std::vector<FleetPose>& poses() const { return m_poses; }    // 0 is the cab

    static constexpr float kBusHalf = 6.0f, kBusWide = 1.28f, kBusHigh = 3.1f;

private:
    void layLines();
    void depart(Bus& b);
    void refresh();

    const RoadNet* m_net = nullptr;
    const CityMap* m_map = nullptr;
    LaneRider m_cab;
    float m_cabSpin = 0.0f, m_cabStill = 0.0f;
    bool  m_cabOut = false;
    int   m_cabNumber = 1;
    std::vector<BusLine> m_lines;
    std::vector<Bus> m_buses;
    std::vector<FleetPose> m_poses;
};

} // namespace pm
