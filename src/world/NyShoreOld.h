// =============================================================================
//  NyShoreOld.h - the seats of the old park next door (Kings*.cpp): the Breakwater
//  Flyer, the Great Wheel, the seahorses, the parachutes, the flying chairs.
//
//  Those rides keep their ways to themselves, inside the files that draw them. So
//  nothing is worked out a second time here: the ride itself is asked to place its
//  cars for a moment, and the seat is read off the car. What is drawn and what is
//  ridden cannot part.
// =============================================================================
#pragma once
#include "NyShoreWays.h"

namespace pm {
namespace nyshore {
enum class OldRide : int { Flyer = 0, Wheel, Seahorses, Parachutes, Chairs, Count };
constexpr int kOldRides = (int)OldRide::Count;
const RideInfo& oldRideInfo(OldRide r);
// The hips of whoever sits in seat `i`, and the way he faces.
Pose oldSeat(OldRide r, double t, int i);
// Seconds this seat can still be got into or out of; below 0: until it next can. The
// wheel never stands: there it is how long the car stays at the platform.
float oldSeatLeft(OldRide r, double t, int i);
int oldFreeSeat(OldRide r, double t);    // what somebody at the gate would get now, or -1
}    // namespace nyshore
}    // namespace pm
