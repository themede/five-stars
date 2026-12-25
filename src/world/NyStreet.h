// =============================================================================
//  NyStreet.h - what stands on the pavements of New York and is painted on its
//  roads: sheds, stalls, bins, shelters, signs, markings, works, and the yards on
//  the bare ground beside the expressway.
//
//    NyStreetKit    a set of drawing tools in an item's own frame, lettering, and
//                   the ground plan that says what is already taken
//    NyStreetItems  small things along the kerb
//    NyStreetFronts things that stand against the buildings
//    NyStreetCars   parked vehicles
//    NyStreetYards  whole plots
//    NyStreetMarks  paint, covers and corner signs
//    NyStreet       the walk round every block that decides what goes where
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyStreet(const NewYork& city, const RoadNet& net, NyDetail& out);
}
