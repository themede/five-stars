// =============================================================================
//  NyVenue.h - twenty places to go into, each entered from the pavement.
//
//  A department store with escalators, a supermarket, a bowling alley, a night club,
//  a comedy cellar, a dim sum hall, a second-hand book shop, a gallery with a loft
//  over it, a boxing gym, a laundromat, a garage, a bar on a roof, a brewery, a
//  Turkish bath, an auction house, a radio station, a newspaper's press hall, a
//  flower market, a pet shop and an ice rink. Seventeen are west of the river, three
//  in Kings, on ground the rules of NewYork.cpp and every other part left empty.
//
//  NyVenueParts   the lots, and who builds on each
//  NyVenueKit     a house that knows its people, glass fronts, escalators, tanks
//  NyVenueMove    one mover for all: what turns, swims, rolls and shines
//  NyVenueSpots   where people belong in them, as plain data
//  NyVenue<Name>  one place each: its building and what moves in it
//  They are put together with the kits of the public buildings and of the shops.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"
#include "NyVenueSpots.h"

namespace pm {
class RoadNet;
void buildNyVenue(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeNyVenue();
}
