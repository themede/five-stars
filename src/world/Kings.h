// =============================================================================
//  Kings.h - what is special about the second borough.
//
//  Its streets, blocks and walls are laid out in NewYork.cpp with the first
//  district's machinery (namespace kings in NewYork.h). This is the rest: the
//  arch that carries the bridge over the second reach of the river, quays and a
//  dock with its cranes, gardens, porches and shop fronts, the parkway, and at the
//  south end the beach, the pier and the amusement park.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
void buildKings(const NewYork& city, const RoadNet& net, NyDetail& out);
// The coaster's train, the wheel and its cars, the parachutes, the carousel, a
// swing ride, the dock's crane.
std::unique_ptr<NyMover> makeKings();
}
