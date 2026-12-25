// =============================================================================
//  NyRoofs.h - what stands on the roofs of the ordinary buildings of New York.
//
//    NyRoofsKit     puts the layout's boxes back together as houses; lettering
//    NyRoofsPlant   fittings, machines, gardens, aerials, washing
//    NyRoofsSigns   hoardings and letters on frames
//    NyRoofsTowers  crowns, spires, masts
//    NyRoofs        decides what goes where
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyRoofs(const NewYork& city, const RoadNet& net, NyDetail& out);
}
