#include "NyParts.h"
#include "NyElevated.h"
#include "NyLandmarksA.h"

namespace pm {
void buildNyParts(const NewYork& city, const RoadNet& net, NyDetail& out) {
    buildNyElevated(city, net, out);
    buildNyLandmarksA(city, net, out);
}
std::vector<std::unique_ptr<NyMover>> makeNyMovers() {
    std::vector<std::unique_ptr<NyMover>> all;
    all.push_back(makeNyElevated());
    return all;
}
}
