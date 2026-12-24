// NyParking.h - the cars along the kerbs of the side streets, which is where most
// of a city's cars are at any moment.
#pragma once
#include "NyDetail.h"
#include "Roads.h"

namespace pm {
void buildNyParking(const NewYork& city, const RoadNet& net, NyDetail& out);
}
