#include "NyParts.h"

namespace pm {
void buildNyParts(const NewYork& city, const RoadNet& net, NyDetail& out) {
    (void)city; (void)net; (void)out;
}
std::vector<std::unique_ptr<NyMover>> makeNyMovers() {
    std::vector<std::unique_ptr<NyMover>> all;
    return all;
}
}
