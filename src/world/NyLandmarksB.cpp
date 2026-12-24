#include "NyLandmarksB.h"
#include "NyHallsB.h"

namespace pm {
void buildNyLandmarksB(const NewYork& city, const RoadNet&, NyDetail& out) {
    nyb::cathedral(city, out);
    nyb::cathedralRooms(city, out);
    nyb::wedge(city, out);
    nyb::wedgeRooms(city, out);
    nyb::museum(city, out);
    nyb::museumRooms(city, out);
    nyb::courthouse(city, out);
    nyb::courthouseRooms(city, out);
    nyb::market(city, out);
    nyb::marketRooms(city, out);
}
} // namespace pm
