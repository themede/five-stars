// =============================================================================
//  CurbCarsRoad.h - the same models under way: which of them drives past, how the
//  traffic draws one, and what the physics has to know to let the player drive it.
//  No device.
// =============================================================================
#pragma once
#include "CurbCars.h"
#include "../vehicle/Chassis.h"

namespace pm {

// ---- the traffic
struct CurbRoadCar { NyCarId model = NyCarId::Civility; int look = 0; Vec3 paint; };
// One of those that drive about at this hour: a cab in four on the avenues, vans in working hours, few antiques.
CurbRoadCar curbRoadCar(uint32_t seed, float hour);

struct CurbRoadState {                   // the fields of a TrafficCar, by the same names
    Vec3  pos;                           // the centre of mass, curbChassis().cgHeight above the road
    float yaw = 0, pitch = 0, steer = 0, wheelSpin = 0, brakeLight = 0, damage = 0, clock = 0;
    float blinker = 0;                   // -1 left, 1 right, 2 both
    float night = 0;
};
CurbPose curbRoadPose(const CurbRoadCar& car, const CurbRoadState& s);
// Where its headlights are, in the world; `ahead` the way they shine.
Vec3 curbHeadlight(const CurbRoadCar& car, const CurbRoadState& s, Vec3& ahead);

// ---- the physics
CarKind      curbKind(NyCarId id);       // whose engine, sound and damage it borrows: the nearest of the seven
ChassisSpec  curbChassis(NyCarId id);    // its own size, weight, wheels, springs and brakes
CarSetup     curbSetup(NyCarId id);      // both, with the power it had in its year: for Vehicle::init(pt, ch, running)
// The meshes have their origin on the ground under the middle of the car, the physics in the centre of mass.
// In the car's own axes, from the centre of mass to that origin with the springs at rest.
Vec3         curbOrigin(NyCarId id);
// The driver's hip and the hub of the steering wheel are in the finest NyCarModel: `seat`, `rim`, from the same origin.

} // namespace pm
