// =============================================================================
//  KingsInLots.h - ground of the second borough kept free for houses one can enter.
//
//  Plain numbers, no other header: NewYork.cpp asks before it puts up a house, and
//  KingsHomes.cpp before it fences a yard. What stands there is made by KingsIn*.cpp.
//  Each plot is one or more whole lots of the rows as kingsRow() deals them out, so no
//  neighbour is cut and no gap is left.
// =============================================================================
#pragma once

namespace pm { namespace kingsin {

struct Plot { float x0, z0, x1, z1; };
// Houses the rules would have put here are left out (their dice are still thrown, so
// that every other house of the borough stays as it was).
constexpr Plot kKept[] = {
    // Larkin Avenue and Fern Street: the block of joined yards (2390..2528, 351..441)
    { 2509.0f, 351.0f, 2528.0f, 368.27f },          // the corner bar and its garden
    { 2509.0f, 387.7f, 2528.0f, 433.5f },           // bagels, pizza, coffee, records, the barber
    { 2422.07f, 351.0f, 2445.2f, 368.0f },          // the synagogue
    { 2460.05f, 351.0f, 2466.6f, 368.0f },          // the music teacher's
    { 2488.5f, 351.0f, 2495.0f, 368.0f },           // the horse walk into the yards
    { 2450.5f, 424.0f, 2457.8f, 441.0f },           // the parlour house
    { 2429.4f, 424.0f, 2436.5f, 441.0f },           // the boarding house
    { 2472.3f, 424.0f, 2485.8f, 441.0f },           // the garden where two houses burnt down
    // Larkin Avenue, east side, south of Dogwood Street
    { 2552.0f, 474.6f, 2571.0f, 485.1f },           // the pawnbroker
    { 2552.0f, 494.8f, 2571.0f, 513.2f },           // hardware, fish
    { 2552.0f, 523.0f, 2571.0f, 529.9f },           // the tattoo parlour
    { 2552.0f, 540.7f, 2571.0f, 548.6f },           // the pharmacy on the corner
    // Kings Parkway
    { 2390.0f, 483.6f, 2414.0f, 510.1f },           // the library
    // Fern Street west of the parkway
    { 2223.0f, 351.0f, 2243.9f, 368.0f },           // the gospel church
    { 2193.0f, 351.0f, 2200.7f, 368.0f },           // both ends of the alley behind the tenements
    { 2193.0f, 424.0f, 2200.0f, 441.0f },
    // Elder and Dogwood Streets
    { 2236.7f, 459.0f, 2280.0f, 476.0f },           // the school and its yard
    { 2214.1f, 531.6f, 2235.2f, 548.6f },           // the Dogwood garden
    // Grove Street: the pool and its bath house
    { 2228.4f, 112.0f, 2278.1f, 129.0f },
    // Ropewalk Avenue and Cooperage Street
    { 2121.0f, 404.7f, 2148.0f, 441.0f },           // the studios, with a farm on the roof
    { 2121.0f, 484.3f, 2148.0f, 517.4f },           // the trolley barn
    { 1994.0f, 74.3f, 2021.0f, 105.5f },            // the sugar works
};
// Whole insides of blocks: the yards there are ours, fences, trees, washing and all.
constexpr Plot kYards[] = {
    { 2414.0f, 368.0f, 2509.0f, 424.0f },           // the joined yards
    { 2192.0f, 368.0f, 2251.6f, 424.0f },           // behind the church; the alley
    { 2192.0f, 476.0f, 2284.5f, 531.6f },           // the school yard, the garden
    { 2221.0f, 58.4f, 2286.0f, 112.0f },            // the pool
};

inline bool kept(float x0, float z0, float x1, float z1) {
    for (const Plot& g : kKept) if (x0 < g.x1 - .3f && x1 > g.x0 + .3f && z0 < g.z1 - .3f && z1 > g.z0 + .3f) return true;
    return false;
}
inline bool yardTaken(float x, float z) {
    for (const Plot& g : kYards) if (x > g.x0 && x < g.x1 && z > g.z0 && z < g.z1) return true;
    return false;
}

} } // namespace pm::kingsin
