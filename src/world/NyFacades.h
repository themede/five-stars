// =============================================================================
//  NyFacades.h - what hangs on the walls of the ordinary buildings of New York.
//
//  CityRender bakes windows, sills, doors and shops. This adds what sits between
//  and above them, and dresses the blind party walls that show over a lower
//  neighbour. NyFacadesItems makes the things, NyFacades chooses.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyFacades(const NewYork& city, const RoadNet& net, NyDetail& out);
}
