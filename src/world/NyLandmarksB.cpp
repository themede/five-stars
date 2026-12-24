#include "NyLandmarksB.h"

namespace pm {
void buildNyLandmarksB(const NewYork& city, const RoadNet&, NyDetail& out) {
    nyb::cathedral(city, out);
    nyb::wedge(city, out);
    nyb::museum(city, out);
    nyb::courthouse(city, out);
    nyb::market(city, out);
}
} // namespace pm
