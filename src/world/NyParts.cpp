#include "NyParts.h"
#include "Kings.h"
#include "NyElevated.h"
#include "NyFacades.h"
#include "NyHarbour.h"
#include "NyLandmarksA.h"
#include "NyLandmarksB.h"
#include "NyPark.h"
#include "NyRoofs.h"
#include "NyShops.h"
#include "NyStreet.h"
#include "NySubway.h"

namespace pm {
void buildNyParts(const NewYork& city, const RoadNet& net, NyDetail& out) {
    buildNyElevated(city, net, out);
    buildNySubway(city, net, out);
    buildNyLandmarksA(city, net, out);
    buildNyLandmarksB(city, net, out);
    buildNyRoofs(city, net, out);
    buildNyFacades(city, net, out);
    buildNyStreet(city, net, out);
    buildNyHarbour(city, net, out);
    buildNyPark(city, net, out);
    buildKings(city, net, out);
    buildNyShops(city, net, out);        // last: doors keep clear of what already stands
}
std::vector<std::unique_ptr<NyMover>> makeNyMovers() {
    std::vector<std::unique_ptr<NyMover>> all;
    all.push_back(makeNyElevated());
    all.push_back(makeNySubway());
    all.push_back(makeNyHarbour());
    all.push_back(makeNyPark());
    all.push_back(makeKings());
    return all;
}
}
