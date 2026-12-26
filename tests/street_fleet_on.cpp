// Linked last into a test of the street, it puts the game's own cars there when OUR_CARS is
// set: the same test for both sets of cars.
#include "../src/game/StreetFleet.h"
#include <cstdlib>
static const bool g_on = (std::getenv("OUR_CARS") ? pm::streetFleet("assets") : (void)0, true);
