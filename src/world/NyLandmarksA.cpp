#include "NyLandmarksA.h"

namespace pm {

void buildNyLandmarksA(const NewYork& city, const RoadNet&, NyDetail& out) {
    nya::spireTower(city.site(NySite::SpireTower), out);
    nya::terminal(city.site(NySite::Terminal), out);
    nya::library(city.site(NySite::Library), out);
    nya::crownTower(city.site(NySite::CrownTower), out);
    nya::glassPlaza(city.site(NySite::GlassPlaza), out);
}

} // namespace pm
