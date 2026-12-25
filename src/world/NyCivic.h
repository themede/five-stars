// =============================================================================
//  NyCivic.h - the public buildings of New York, each entered from the pavement.
//
//  A precinct house, a hospital, a fire house, a theatre, a jazz cellar, a cinema,
//  a hotel, a school, a public bath, a post office, a bank and a television studio.
//  They stand where the rules of NewYork.cpp left a lot empty: in the gaps of the
//  rows along the crosstown expressway and on the open ground behind them, so not
//  one box of the district had to be taken away for them.
//
//  NyCivicKit    a building as volumes, spaces and the openings between them
//  NyCivicThings what offices, wards, halls and stages are furnished with
//  NyCivic<Name> one building each
//  NyCivicMove   the film, the curtain, fans, a revolving door, water
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyCivic(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeNyCivic();
}
