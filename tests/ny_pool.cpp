// How many boxes the game's collision pool is asked for, over the whole district.
//
//    bash build_ny/part.sh ny_pool <every part>
#include <cstdio>
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
using namespace pm;

int main() {
    RoadNet net;
    NewYork::layRoads(net);
    NewYork city;
    city.build(net);
    NyDetail d;
    buildNyParts(city, net, d);
    city.addSolids(d.solids);
    std::vector<NewYork::Solid> close;
    int most = 0, over = 0, asked = 0;
    Vec3 at;
    for (float y : { 0.0f, -8.0f })
        for (float x = -690.0f; x < 860.0f; x += 24.0f)
            for (float z = -990.0f; z < 1000.0f; z += 24.0f) {
                city.solidsNear(Vec3(x, y, z), city.cfg.solidLoad, close);
                ++asked;
                over += (int)close.size() > city.cfg.solidSlots;
                if ((int)close.size() > most) { most = (int)close.size(); at = Vec3(x, y, z); }
            }
    std::printf("%d places: at most %d boxes within %.0f m, at %.0f %.0f %.0f; %d places over the pool's %d\n",
                asked, most, city.cfg.solidLoad, at.x, at.y, at.z, over, city.cfg.solidSlots);
    std::printf("%d failed\n", over ? 1 : 0);
    return over ? 1 : 0;
}
