// city_events_things.cpp - every model of the events and the animals: sound geometry, its
// size, and a picture of each to be looked at.
//   bash build_ny/part.sh city_events_things src/world/NyEventThings*.cpp src/world/NyAnimals*.cpp
#include "ny_view.h"
#include "../src/world/NyEventThings.h"
#include "../src/world/NyHarbourKit.h"
#include <cstdlib>
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
}

int main(int argc, char** argv) {
    const bool pictures = argc > 1;
    NyEventThings things;
    size_t tris = 0, most = 0;
    int bad = 0, empty = 0, noRange = 0;
    for (int i = 0; i < kEventThings; ++i) {
        std::vector<NyPart> one(1, things.models[(size_t)i].part);
        const NyFaults f = nyCheck(one, false);
        // A thing of its own size stands on the ground or hangs from its hand; only stretched ones are unit long.
        if (f.all()) { std::printf("  thing %d: nan %d tint %d twisted %d wide %d\n", i, f.nan, f.tint, f.twisted, f.wide); ++bad; }
        empty += one[0].empty();
        noRange += one[0].range == 0.0f;
        tris += f.tris; most = std::max(most, f.tris);
    }
    std::printf("%d things, %zu triangles, the largest %zu\n", kEventThings, tris, most);
    check(bad == 0, "every thing's geometry is sound");
    check(empty == 0, "none is missing");
    check(noRange <= 11, "only fireworks are drawn from any distance");
    check(tris < 260000 && most < 16000, "within the budget");
    const Mat4 s = eventSpan(Vec3(1, 2, 3), Vec3(4, 6, 3), .1f);
    check(length(transformPoint(s, Vec3(0, 0, 1)) - Vec3(4, 6, 3)) < 1e-4f && length(transformPoint(s, Vec3()) - Vec3(1, 2, 3)) < 1e-4f, "a rope ends where it is tied");
    if (pictures) {
        const int from = std::atoi(argv[1]);
        // A sheet of the small things in rows, by size.
        const int per = argc > 2 ? std::atoi(argv[2]) : 8;
        std::vector<NyPart> sheet(1);
        float x = 0, high = 0;
        for (int i = from; i < std::min(from + per, kEventThings); ++i) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            things.models[(size_t)i].part.bounds(lo, hi);
            // Turned a quarter of the way so that front and side both show.
            const float w = (hi.x - lo.x + hi.z - lo.z) * .72f + .25f;
            NyPart q;
            nykit::append(q, things.models[(size_t)i].part, nykit::pose(Vec3(x + .5f * w, -lo.y, 0), PI - .7f));
            for (int k = 0; k < (int)NySkin::Count; ++k) nykit::append(sheet[0].skin[k], q.skin[k], Mat4());
            nykit::append(sheet[0].glow, q.glow, Mat4());
            x += w; high = std::max(high, hi.y - lo.y);
        }
        nymesh::box(sheet[0].of(NySkin::Plaster), Vec3(.5f * x, -.06f, 0), Vec3(.5f * x, .05f, std::min(8.0f, .3f * x)), Vec3(.30f, .30f, .30f));
        const float back = std::max(.60f * x, 1.35f * high);
        char file[64];
        std::snprintf(file, 64, "build_ny/ev/things_%02d.bmp", from);
        nyPicture(sheet, Vec3(.5f * x, .45f * high + .18f * back, -back), Vec3(.5f * x, .42f * high, 0), 55.0f, file);
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
