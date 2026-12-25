// tower_look.cpp - a storey of a tower looked at without a graphics card.
//   tower_look <tower> <storey> list                 its rooms, with where they lie
//   tower_look <tower> <storey> plan  <file.bmp>     from above, the ceilings away
//   tower_look <tower> <storey> room <n> <file.bmp>  from the corner of a room to its middle
//   tower_look <tower> <storey> at <u> <v> <degrees> <file.bmp>   0 looks into the block, 90 to the right
#include "ny_view.h"
#include "../src/world/NyTowerStorey.h"
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include <cstdlib>
#include <cstring>
using namespace pm;
int main(int argc, char** argv) {
    if (argc < 4) return 2;
    RoadNet net; NewYork::layRoads(net);
    static NewYork city; city.build(net);
    const int id = std::atoi(argv[1]), n = std::atoi(argv[2]);
    const TowerAt& t = towers()[(size_t)id];
    auto s = buildTowerStorey(id, n);
    if (!s) return 1;
    std::printf("%s, %s: %s, %zu rooms\n", t.name, s->name.c_str(), s->tenant.c_str(), s->places.size());
    std::vector<NyPart> all = s->rooms.parts;
    for (const NyPart& p : s->wells.parts) all.push_back(p);
    const std::string how = argv[3];
    if (how == "list") {
        for (size_t i = 0; i < s->places.size(); ++i) {
            const TowerRoom& r = s->places[i];
            const Vec3 a = t.inPlan(r.lo), b = t.inPlan(r.hi);
            std::printf("%3zu %-20s zone %d  u %.1f..%.1f  v %.1f..%.1f\n", i, r.name, (int)r.zone, std::min(a.x, b.x), std::max(a.x, b.x), std::min(a.z, b.z), std::max(a.z, b.z));
        }
        return 0;
    }
    const char* file = argv[argc - 1];
    if (how == "plan") {
        const Vec3 c = t.plan.at(.5f * t.plan.w, s->y, .5f * t.plan.deep);
        const float high = .95f * std::max(t.plan.w * .62f, t.plan.deep);
        return !nyPicture(all, c + Vec3(0, high, 0) - t.plan.in * (.18f * t.plan.deep), c, 60.0f, file);
    }
    if (how == "room" && argc > 5) {
        const TowerRoom& r = s->places[(size_t)std::atoi(argv[4])];
        const Vec3 e(r.lo.x + .35f, s->y + 1.75f, r.lo.z + .35f), m(.35f * r.lo.x + .65f * r.hi.x, s->y + .95f, .35f * r.lo.z + .65f * r.hi.z);
        return !nyPicture(all, e, m, 78.0f, file);
    }
    if (how == "at" && argc > 7) {
        const float a = (float)std::atof(argv[6]) * PI / 180.0f;
        const Vec3 e = t.plan.at((float)std::atof(argv[4]), s->y + 1.65f, (float)std::atof(argv[5]));
        return !nyPicture(all, e, e + t.plan.dir(std::sin(a), -.08f, std::cos(a)), 75.0f, file);
    }
    return 2;
}
