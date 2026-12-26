// =============================================================================
//  CarWater.h - a car's wheels in the water that stands in the street.
//
//  Between the field (world/StreetWater.h) and whoever has wheels: the player's
//  car asks here once a frame before it moves and once after, the traffic
//  (TrafficWater.cpp) does both at once.
//
//      feel()    how deep each wheel is, into Vehicle::setWheelWater
//      update()  the car moves
//      push()    every wheel goes through the water between where it was and
//                where it is: a track opens behind it, the field records the hit
// =============================================================================
#pragma once
#include "../world/LandHeight.h"
#include "../vehicle/Chassis.h"

namespace pm {

class StreetWater;
class Weather;

// Weather::traction() without what it takes for puddles: the wheels feel the
// real ones, and the same water must not be taken twice. Snow, ice and the wet
// film stay in it.
float gripWithoutPuddles(const Weather& w);

namespace carwater {

// Millimetres in front of a wheel at `at` that goes `vel` for the next `dt`. Its
// own push has already emptied the cells under it, so it looks just past them,
// at the water it is about to meet.
float depthAhead(const StreetWater& w, const Vec3& at, const Vec3& vel, float width, float dt);

// A wheel goes from a to b. In pieces of a quarter of a metre, so that a long
// frame throws as much as the short ones it could have been. Litres thrown.
float roll(StreetWater& w, const Vec3& a, const Vec3& b, const Vec3& vel, float width, int who);

// The street is where the field is: not a bridge over it, not a car in the air.
inline bool onStreet(const Vec3& p) { return std::fabs(Land::over(p)) < 0.40f; }

} // namespace carwater

class WheelWater {
public:
    void feel(Vehicle& car, const StreetWater& w, float dt) const;
    // Returns the litres all of them threw. `who` goes into the hits.
    float push(const Vehicle& car, StreetWater& w, int who = -1);
    void  clear(Vehicle& car);                 // no field: dry, and nothing to follow
private:
    Vec3 m_was[kMaxWheels];
    bool m_on[kMaxWheels] = {};
};

} // namespace pm
