// NyBus.h - a twelve metre city bus, inside and out, as models to be placed.
// x right (the kerb side), z forward, origin on the road under its middle.
#pragma once
#include <string>
#include <vector>
#include "NyDetail.h"

namespace pm {
namespace nybus {
constexpr float kHalf = 6.0f, kWide = 1.28f, kHigh = 3.1f, kFloor = 0.38f;
constexpr float kFrontAxle = 3.35f, kRearAxle = -2.75f, kWheel = 0.48f;
constexpr float kDoorFront = 4.95f, kDoorRear = 0.35f;        // middles, along z
constexpr float kDoorHalf = 0.62f;
constexpr float kRimR = 0.24f, kStrap = 2.12f, kStrapX = 0.42f;  // the steering wheel, lying nearly flat; the straps along the aisle
}
// Where people are in it. `at`: between the hip joints of whoever sits, under the feet of whoever stands
// (and holds the strap across from them). The first is the driver.
struct BusPlace { Vec3 at; float floor; enum What { Driver, Seat, Stands } what; };
std::vector<BusPlace> busPlaces();
inline Vec3 busRim() { return Vec3(-.68f, nybus::kFloor + .86f, 5.135f); }
NyPart makeBusBody();
NyPart makeBusWheel();                 // turns about x, origin at its hub, tread outward +x
NyPart makeBusLeaf();                  // one door leaf, hinged at the origin, reaching to +z
NyPart makeBusSign(const std::string& route, const std::string& to);      // front, side and back
NyPart makeBusLights(bool braking);    // lamp glass: head and tail, or the brake lights only
}
