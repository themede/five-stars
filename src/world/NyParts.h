// NyParts.h - every part of New York that is made in a file of its own, and the
// two calls that make them all. Add a part: call it in NyParts.cpp.
#pragma once
#include <memory>
#include <vector>
#include "NyDetail.h"

namespace pm {
class RoadNet;
// Everything still: called once, after NewYork::build.
// `without`: a test of one part asks for all the others.
enum NyPartBit : unsigned { NyWithoutCivic = 1, NyWithoutHomes = 2, NyWithoutVenues = 4, NyWithoutSigns = 8, NyWithoutShore = 16, NyWithoutScenes = 32, NyWithoutKingsIn = 64 };
void buildNyParts(const NewYork& city, const RoadNet& net, NyDetail& out, unsigned without = 0);
// Everything that moves by a timetable.
std::vector<std::unique_ptr<NyMover>> makeNyMovers();
}
