// =============================================================================
//  NyShore.h - Halcyon Shore, the pleasure ground at the sea edge of Kings.
//
//  East of the old boardwalk's end the borough's beach runs on with nothing on it. This
//  stands there, wholly in its own files: the boardwalk carried on for 370 m, the sand
//  below it, a street of shops with a railway terminus along the landward side, and
//  between the two a park with what the old one (KingsFair.cpp) has not: five rides, a
//  fun house, a midway, an arcade, an aquarium, a band shell, places to eat.
//
//  NyShorePlan    where everything stands, and its names
//  NyShoreWays    where everything that moves is at a moment: the only place that knows
//  NyShoreKit     paint, bulbs, boards, railings, roofs
//  NyShore<Name>  one place or ride each: what stands still, and its moving parts
//  NyShoreSpots   where people belong here, as plain data
//  src/game/ShoreRides*  the player aboard, and at the stalls
//
//  Ground needed: NyHarbourFar.cpp's three rows behind Kings must begin at z = -560
//  instead of -880, -800 and -700, or they stand in the park.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"
#include "NyShoreScene.h"

namespace pm {
class RoadNet;

void buildNyShore(const NewYork& city, const RoadNet& net, NyDetail& out);

// What moves. `show` is what the player is doing there (ShoreRides fills it); without
// it the park runs by itself.
struct NyShoreMover : NyMover {
    virtual void show(const ShoreScene& s) = 0;    // before update()
};
std::unique_ptr<NyShoreMover> makeNyShore();

// The name of the ground at a place, for the corner of the screen; null outside it.
const char* nyShorePlace(const Vec3& p);
}    // namespace pm
