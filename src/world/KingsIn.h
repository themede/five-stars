// =============================================================================
//  KingsIn.h - the insides and yards of the second borough.
//
//  Twenty-six plots east of the river that one walks into from the pavement: eleven
//  shops and a bar on Larkin Avenue, houses with stoops, a synagogue, a church, a
//  library, a school, a bath with an open pool, a studio building with a farm on its
//  roof, a trolley barn, a sugar works to climb; and between the backs of one block
//  all its yards, joined by gates.
//
//  The rules of NewYork.cpp fill every lot of the borough with a solid house, so the
//  ground is reserved in KingsInLots.h, which NewYork.cpp and KingsHomes.cpp ask.
//
//  KingsInLots   ground kept free, plain numbers
//  KingsInParts  the lots and who builds on each
//  KingsInKit    a house with its book of people and moving things; shop fronts
//  KingsInOut    fences, beds, washing, fire stairs: what stands in the open
//  KingsInSpots  where people would be, plain data for whoever peoples the place
//  KingsInMove   fans, washing, pigeons, water, a trolley: only near the eye
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildKingsIn(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeKingsIn();
}
