// =============================================================================
//  BikeDemo.h - for `-bikedemo <machine>[,<what>[,<view>]]`: a motorcycle ridden
//  by a timetable, to be looked at and filmed. Nobody sits on it yet.
//
//      machine  sport, cruiser, scooter, or all three side by side: all
//      what     stand   on its stand, the camera goes round
//               ride    away, a slalom, a circle, the brakes, a foot down
//               low     the rear locked in a bend: a low side; then picked up
//               high    ... and let go of too late: a high side
//               hit     a car into its side at a crossing
//               wheelie the sport one without its aids; stoppie the same on the front wheel
//      view     0 from the side and behind, 1 from close by, 2 fixed by the road, 3 from above
//
//  It rides from the player's spawn point the way he looks; `-bikeat x,z,yawDeg`
//  puts it elsewhere. `-bikepoints` shows where a rider's hips, hands and feet go.
//
//  Self-contained: main.cpp makes one, updates it, and draws it with everything
//  else. The game's own motorcycles will want BikeModel, Bike and BikeWreck, and
//  the sparks, but nothing else of this.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../vehicle/BikeWreck.h"
#include "BikeModel.h"

namespace pm {

// Hot chips off metal on the road: they fly, bounce once or twice and go out.
class BikeSparks {
public:
    void scrape(const Vec3& at, const Vec3& vel, float power, float dt);
    void update(float dt, float ground);
    void draw(Renderer& gfx, const GpuMesh& box) const;
    bool lit(Vec3& at, float& strength) const;       // for a light of its own
    int  count() const { return (int)m_all.size(); }
private:
    struct Spark { Vec3 pos, vel; float left, life; };
    std::vector<Spark> m_all;
    uint32_t m_seed = 77u;
    float m_owed = 0.0f;
    float rnd();
};

class BikeDemo {
public:
    BikeDemo(const std::string& flag, const Vec3& start, float yawDeg);
    ~BikeDemo();
    bool on() const { return !m_rides.empty(); }
    void setWorld(Vehicle::GroundHeightFn fn, void* user, const std::vector<SolidBox>* blocks);
    void showPoints(bool on) { m_points = on; }
    void update(float dt);
    void view(Vec3& eye, Vec3& target, float& fov) const;
    void draw(Renderer& gfx, bool shadowPass);        // depth passes and the picture
    void lights(Renderer& gfx, float dark) const;
    // The car of `hit`: standing where the wheels touch the road.
    bool car(Vec3& pos, float& yaw, float& spin) const;

private:
    struct Ride {
        Bike  bike;
        BikeWreck wreck;
        BikeModel model;
        BikeModel::Look look;
        std::vector<char> gone;          // parts it has lost
        float up = 0.0f;                 // how far it has been picked up again
    };
    CarInput hands(const Bike& b) const;

    std::vector<std::unique_ptr<Ride>> m_rides;
    std::string m_what = "ride";
    int   m_view = 0;
    float m_t = 0.0f, m_yaw = 0.0f;
    Vec3  m_start;
    Vehicle::GroundHeightFn m_height = nullptr;
    void* m_heightUser = nullptr;
    const std::vector<SolidBox>* m_blocks = nullptr;
    StaticWorld m_ground;
    PhysWorld   m_world;
    bool  m_worldReady = false, m_points = false;
    BikeSparks m_sparks;
    GpuMesh m_box;
    Vec3  m_eye, m_target, m_way;
    bool  m_looked = false;
    // the car of `hit`
    Vec3  m_carPos, m_carVel;
    float m_carYaw = 0.0f, m_carSpin = 0.0f;
    int   m_carBody = -1;
};

} // namespace pm
