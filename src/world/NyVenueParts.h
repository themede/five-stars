// NyVenueParts.h - the lots of the twenty venues, and who builds on each. For
// NyVenue*.cpp and their test; nobody else needs it.
#pragma once
#include "NyCivicParts.h"
#include "NyVenueSpots.h"
#include <vector>

namespace pm { namespace nyven {

struct VenueMoves;

// The lot as the world has it; front: 0 north, 1 south, 2 west, 3 east.
struct VenueLot {
    const char* name;
    float x0, x1, z0, z1;
    int   front;
    void (*build)(const nya::Plan& plan, NyDetail& out);
    void (*moves)(VenueMoves& m);
};
const VenueLot& venueLot(NyVenue v);
nya::Plan venuePlan(NyVenue v);
constexpr int kVenues = (int)NyVenue::Count;

// The people noted down while something was built since the last call, for the test
// that holds NyVenueSpots.h to the buildings (and writes it anew).
std::vector<NyVenueSpot> takeSpots();

#define NY_VENUE(name) void name(const nya::Plan& plan, NyDetail& out); void name##Moves(VenueMoves& m)
NY_VENUE(store);   NY_VENUE(grocer);  NY_VENUE(lanes);   NY_VENUE(nightClub); NY_VENUE(comedy);
NY_VENUE(dimSum);  NY_VENUE(oldBooks); NY_VENUE(gallery); NY_VENUE(boxing);   NY_VENUE(washHouse);
NY_VENUE(garage);  NY_VENUE(roofBar); NY_VENUE(brewery); NY_VENUE(hammam);    NY_VENUE(auction);
NY_VENUE(radio);   NY_VENUE(pressHall); NY_VENUE(flowerMarket); NY_VENUE(petShop); NY_VENUE(iceRink);
#undef NY_VENUE

} } // namespace pm::nyven
