// NyParts.h - every part of New York that is made in a file of its own, and the
// one call that makes them all. Add a part: declare it here, call it in NyParts.cpp.
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
// Everything still: called once, after NewYork::build.
void buildNyParts(const NewYork& city, const RoadNet& net, NyDetail& out);
}
