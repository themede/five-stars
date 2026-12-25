#include "NyParts.h"
#include "KingsIn.h"
#include "NyPlay.h"
#include "Kings.h"
#include "Queens.h"
#include "NyElevated.h"
#include "NyFacades.h"
#include "NyHarbour.h"
#include "NyLandmarksA.h"
#include "NyLandmarksB.h"
#include "NyPark.h"
#include "NyRoofs.h"
#include "NyCivic.h"
#include "NyHomes.h"
#include "NyShops.h"
#include "NyShore.h"
#include "NySigns.h"
#include "NyVenue.h"
#include "NyStreet.h"
#include "NySubway.h"
#include "NyTowerStorey.h"  // towers:

namespace pm {
void buildNyParts(const NewYork& city, const RoadNet& net, NyDetail& out, unsigned without) {
    buildNyElevated(city, net, out);
    buildNySubway(city, net, out);
    buildNyTowerShell(out);  // towers:
    buildNyLandmarksA(city, net, out);
    buildNyLandmarksB(city, net, out);
    buildNyRoofs(city, net, out);
    buildNyFacades(city, net, out);
    buildNyStreet(city, net, out);
    buildNyHarbour(city, net, out);
    buildNyPark(city, net, out);
    buildKings(city, net, out);
    buildQueens(city, net, out);
    if (!(without & NyWithoutShore)) {
        buildNyShore(city, net, out);
        NewYork::partPlace = nyShorePlace;
    }
    buildNyPlay(city, net, out);
    if (!(without & NyWithoutCivic)) buildNyCivic(city, net, out);
    if (!(without & NyWithoutKingsIn)) buildKingsIn(city, net, out);
    if (!(without & NyWithoutVenues)) buildNyVenue(city, net, out);
    buildNyShops(city, net, out);        // after the rest: doors keep clear of what already stands
    if (!(without & NyWithoutHomes)) buildNyHomes(out);
    if (!(without & NyWithoutSigns)) buildNySigns(city, out);      // last: it reads what already stands
    // A lift with no light of its own is a black box at night.
    for (const NyPlace& p : out.places) {
        if (p.use != NyUse::Lift) continue;
        const Vec3 at = p.pos + Vec3(0, 2.15f, 0);
        bool has = false;
        for (const CityLamp& l : out.lamps) has = has || length(l.pos - at) < 1.6f;
        if (has) continue;
        CityLamp l;
        l.pos = at; l.color = Vec3(1.0f, .84f, .62f); l.intensity = 7.0f; l.range = 4.5f; l.outerDeg = 76.0f; l.always = true;
        out.lamps.push_back(l);
    }
}
std::vector<std::unique_ptr<NyMover>> makeNyMovers() {
    std::vector<std::unique_ptr<NyMover>> all;
    all.push_back(makeNyElevated());
    all.push_back(makeNySubway());
    all.push_back(makeNyHarbour());
    all.push_back(makeNyPark());
    all.push_back(makeKings());
    all.push_back(makeQueens());
    all.push_back(makeKingsIn());
    all.push_back(makeNyCivic());
    all.push_back(makeNySigns());
    all.push_back(makeNyVenue());
    return all;
}
}
