// =============================================================================
//  UnderMap.h - the way by subway from here to there.
//
//  Down the nearest open stair, on whatever runs today, over to another line where
//  two stations are one, up the stair nearest to the end of it. Minutes are the
//  timetable's own; a train one has to wait for is half its headway away.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../world/NySubway.h"

namespace pm {

struct UnderLeg { int service = 0, from = 0, to = 0, bound = 0, stops = 0; double ride = 0; };
struct UnderRoute {
    bool   any = false;
    int    in = -1, out = -1;              // of nysub::allStairs(): the first and the last
    std::vector<UnderLeg> legs;
    double seconds = 0, onFoot = 0;        // door to door; and if he walked all the way
    float  after = 0;                      // metres on foot from the last stair
};
// `shut`: stairs that are closed today. Stations by the name of their whole (UnderWays::root).
UnderRoute underRoute(const Vec3& from, const Vec3& to, const std::vector<int>& shut = {});
// "K uptown to CARRIAGE GATE, change, ..." in one line.
std::string underRouteLine(const UnderRoute& r);
// What to do next for somebody who is at (or, aboard, will next be at) this station.
std::string underRouteNext(const UnderRoute& r, int station, int train, double seconds);

} // namespace pm
