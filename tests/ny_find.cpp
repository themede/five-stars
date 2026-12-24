// What stands at a place in New York: ny_find x z r. Boxes of the layout, and the parts whose geometry is there.
#include <cstdio>
#include <cstdlib>
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "ny_view.h"
using namespace pm;

int main(int argc, char** argv) {
    if (argc < 4) {
        RoadNet n; NewYork c; NewYork::layRoads(n); c.build(n);
        for (const NyShopLot& s : c.shopLots()) std::printf("shop lot x %.1f..%.1f z %.1f..%.1f out %.0f\n", s.at.x0, s.at.x1, s.at.z0, s.at.z1, s.out.x);
        return 0;
    }
    const float x = (float)std::atof(argv[1]), z = (float)std::atof(argv[2]), r = (float)std::atof(argv[3]);
    RoadNet net; NewYork city; NewYork::layRoads(net); city.build(net);
    NyDetail d; buildNyParts(city, net, d);
    for (const NyBlock& b : city.blocks())
        for (const NyBox& k : b.boxes)
            if (std::fabs(k.center.x - x) < k.half.x + r && std::fabs(k.center.z - z) < k.half.z + r)
                std::printf("box %.2f %.2f %.2f half %.2f %.2f %.2f tint %.2f %.2f %.2f skin %d zone %d\n", k.center.x, k.center.y, k.center.z,
                            k.half.x, k.half.y, k.half.z, k.tint.x, k.tint.y, k.tint.z, (int)k.skin, (int)b.zone);
    for (const NyPlace& k : d.places)
        if (std::fabs(k.pos.x - x) < r && std::fabs(k.pos.z - z) < r)
            std::printf("place %d id %d at %.2f %.2f %.2f to %.2f %.2f %.2f  %s\n", (int)k.use, k.id, k.pos.x, k.pos.y, k.pos.z, k.to.x, k.to.y, k.to.z, k.name);
    for (const NewYork::Solid& k : d.solids)
        if (std::fabs(k.center.x - x) < k.half.x + r && std::fabs(k.center.z - z) < k.half.z + r)
            std::printf("solid %.2f %.2f %.2f half %.2f %.2f %.2f\n", k.center.x, k.center.y, k.center.z, k.half.x, k.half.y, k.half.z);
    std::printf("%zu solids, %zu parts, %zu lamps, %zu trees\n", d.solids.size(), d.parts.size(), d.lamps.size(), d.trees.size());
    return 0;
}
