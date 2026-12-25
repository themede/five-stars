#include "NyVenue.h"
#include "NyVenueParts.h"

namespace pm { namespace nyven {
namespace {
// A hand's breadth is left to the neighbours so that no two walls lie in one plane. The
// three in Kings come where they fell in the list; the rest are strung from the garage
// in the far west to the laundromat by the river, and from -437 to 309 north.
const VenueLot kLots[kVenues] = {
    { "STORE",         -380.0f, -342.0f,  249.2f,  280.3f, 3, store, storeMoves },
    { "SUPERMARKET",    212.0f,  250.0f,  254.2f,  279.8f, 2, grocer, grocerMoves },
    { "BOWLING",       -318.0f, -278.0f,  200.2f,  213.3f, 2, lanes, lanesMoves },
    { "NIGHT CLUB",     -95.0f,  -72.0f,  252.7f,  284.2f, 3, nightClub, nightClubMoves },
    { "COMEDY CELLAR",   75.0f,   87.3f,  118.0f,  149.0f, 0, comedy, comedyMoves },
    { "DIM SUM",        -45.3f,  -28.0f,  120.0f,  149.0f, 0, dimSum, dimSumMoves },
    { "OLD BOOKS",     -308.1f, -298.6f, -437.0f, -411.0f, 0, oldBooks, oldBooksMoves },
    { "GALLERY",        407.1f,  415.2f, -286.5f, -248.5f, 0, gallery, galleryMoves },
    { "BOXING GYM",     384.0f,  418.0f,  199.6f,  213.4f, 3, boxing, boxingMoves },
    { "LAUNDROMAT",     642.0f,  661.0f,  248.9f,  257.6f, 2, washHouse, washHouseMoves },
    { "GARAGE",        -588.0f, -556.0f,  240.7f,  263.6f, 2, garage, garageMoves },
    { "ROOF BAR",       166.4f,  176.9f,  171.0f,  194.8f, 1, roofBar, roofBarMoves },
    { "BREWERY",       2108.0f, 2148.0f,  270.0f,  294.0f, 3, brewery, breweryMoves },
    { "TURKISH BATH",  -545.6f, -528.4f,  283.1f,  309.0f, 0, hammam, hammamMoves },
    { "AUCTION HOUSE", -361.9f, -350.1f,  282.7f,  309.0f, 0, auction, auctionMoves },
    { "RADIO STATION", -425.6f, -415.6f,  171.0f,  197.4f, 1, radio, radioMoves },
    { "PRESS HALL",    2104.0f, 2148.0f,  176.0f,  212.0f, 3, pressHall, pressHallMoves },
    { "FLOWER MARKET",  212.0f,  242.0f,  196.0f,  226.0f, 2, flowerMarket, flowerMarketMoves },
    { "PET SHOP",       -40.4f,  -29.6f,  288.0f,  309.0f, 0, petShop, petShopMoves },
    { "ICE RINK",      2306.0f, 2354.0f,  252.0f,  288.0f, 3, iceRink, iceRinkMoves },
};
}
const VenueLot& venueLot(NyVenue v) { return kLots[(int)v]; }
nya::Plan venuePlan(NyVenue v) {
    const VenueLot& l = kLots[(int)v];
    return nyciv::planOf(nyciv::Lot{ l.name, l.x0, l.x1, l.z0, l.z1, l.front, l.build });
}
} // namespace nyven

void buildNyVenue(const NewYork&, const RoadNet&, NyDetail& out) {
    for (int i = 0; i < nyven::kVenues; ++i) nyven::venueLot((NyVenue)i).build(nyven::venuePlan((NyVenue)i), out);
    nyven::takeSpots();                              // the game reads them from NyVenueSpots.h
}
} // namespace pm
