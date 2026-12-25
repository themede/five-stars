// NySubway.cpp - the whole of the subway put together: two lines, eight stations,
// their halls and the stairs in the pavement. What each is made of is in the other
// NySubway files; this one only says that they are there.
#include "NySubwayKit.h"

namespace pm {
void buildNySubway(const NewYork&, const RoadNet&, NyDetail& out) {
    using namespace nysub;
    Kit k(out);
    for (bool shuttle : { false, true }) layLine(k, shuttle);
    for (int i = 0; i < kStations; ++i) { layStation(k, i); layHall(k, i); }
    for (const Stair& q : stairs()) layStair(k, q);
    layTransfer(k);
    k.finish();
    // Below the avenue and the street everything one stands on is a box of ours.
    const Way line = wayOf(false), shuttle = wayOf(true);
    out.vaults.push_back(line.rect(-13.0f, -kLineEnd - 0.5f, 13.0f, kLineEnd + 0.5f));
    out.vaults.push_back(shuttle.rect(-11.5f, kX + 13.0f, 11.5f, 413.0f));
}
}
