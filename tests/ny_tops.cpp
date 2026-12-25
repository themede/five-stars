// StandTops against a plain look through every box, over the parts of New York that
// can be climbed. Prints what is under a point when given "x z".
//   bash build_ny/part.sh ny_tops src/world/NyElevated.cpp src/world/NyElevatedStation.cpp src/world/NyElevatedTrain.cpp
#include <cstdio>
#include <cstdlib>
#include "../src/world/NyElevated.h"
#include "../src/world/Roads.h"
#include "../src/world/StandTops.h"
#include "ny_view.h"
using namespace pm;

int main(int argc, char** argv) {
    RoadNet net;
    NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d;
    buildNyElevated(city, net, d);
    if (argc >= 3) {
        const float x = (float)std::atof(argv[1]), z = (float)std::atof(argv[2]);
        for (const NewYork::Solid& s : d.solids)
            if (std::fabs(x - s.center.x) < s.half.x + 0.3f && std::fabs(z - s.center.z) < s.half.z + 0.3f)
                std::printf("x %.2f..%.2f z %.2f..%.2f y %.2f..%.2f\n", s.center.x - s.half.x, s.center.x + s.half.x, s.center.z - s.half.z,
                            s.center.z + s.half.z, s.center.y - s.half.y, s.center.y + s.half.y);
        return 0;
    }
    StandTops tops;
    for (const NewYork::Solid& s : d.solids) tops.add(s.center, s.half);
    int wrong = 0, found = 0, asked = 0;
    uint32_t r = 7;
    auto rnd = [&](float a, float b) { r = r * 1664525u + 1013904223u; return a + (b - a) * (float)(r >> 8) / 16777216.0f; };
    for (int i = 0; i < 60000; ++i, ++asked) {
        const float x = rnd(415, 445), z = rnd(-940, 150), y = rnd(0, 13);
        float best = -1e9f, got = -1e9f;
        for (const NewYork::Solid& s : d.solids) {
            const float top = s.center.y + s.half.y;
            if (x >= s.center.x - s.half.x && x <= s.center.x + s.half.x && z >= s.center.z - s.half.z && z <= s.center.z + s.half.z && top <= y) best = std::max(best, top);
        }
        const bool ok = tops.below(x, z, y, got);
        found += ok;
        if (ok != (best > -1e8f) || (ok && got != best)) ++wrong;
    }
    std::printf("%d asked, %d with something underfoot, %d wrong\n%d failed\n", asked, found, wrong, wrong != 0);
    return wrong != 0;
}
