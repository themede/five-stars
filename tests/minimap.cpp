// =============================================================================
//  minimap.cpp - does the map tell the truth about the ground?
//
//  A disc of pixels is easy to eyeball and easy to get wrong: a rotated map
//  that puts "ahead" to the right, a road that draws across a street you have
//  never walked, a car past the rim that still claims to be in range. Those
//  are numbers, so they are tested as numbers.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\minimap.cpp
//        src\game\Minimap.cpp src\world\Roads.cpp
//        /I src /Fobuild\tobj\ /Fe:build\minimap.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Minimap.h"
#include "../src/world/Roads.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

int main() {
    Minimap map;
    map.settings.range = 50.0f;
    map.settings.rotate = false;
    map.setView(Vec3(0, 0, 0), 0.0f);

    std::printf("[the body sits in the middle]\n");
    float dx = 99, dy = 99;
    check(map.worldToDisc(Vec3(0, 0, 0), dx, dy), "origin is on the disc", 1);
    check(std::fabs(dx) < 1.0e-5f && std::fabs(dy) < 1.0e-5f,
          "and projects to the centre", std::fabs(dx) + std::fabs(dy));

    std::printf("[north is up when the map is not rotating]\n");
    check(map.worldToDisc(Vec3(0, 0, 25), dx, dy), "a point 25 m ahead is on", 1);
    check(std::fabs(dx) < 1.0e-5f && std::fabs(dy - 0.5f) < 1.0e-4f,
          "ahead is +Y on the disc", dy);
    check(map.worldToDisc(Vec3(25, 0, 0), dx, dy), "a point 25 m to the right is on", 1);
    check(std::fabs(dx - 0.5f) < 1.0e-4f && std::fabs(dy) < 1.0e-5f,
          "right is +X on the disc", dx);

    std::printf("[the rim is a hard cull]\n");
    check(!map.worldToDisc(Vec3(0, 0, 80), dx, dy),
          "80 m ahead is off a 50 m disc", 0);

    std::printf("[rotate mode puts facing at the top]\n");
    map.settings.rotate = true;
    map.setView(Vec3(10, 0, 4), HALF_PI);     // facing +X
    check(map.worldToDisc(Vec3(35, 0, 4), dx, dy),
          "25 m along the facing is on", 1);
    check(std::fabs(dx) < 0.04f && std::fabs(dy - 0.5f) < 0.04f,
          "and lands at the top of the disc", dy);

    std::printf("[fog is what you have walked, not the whole grid]\n");
    Minimap fog;
    fog.settings.cell = 8.0f;
    check(fog.revealedCells() == 0, "a fresh map has seen nothing",
          (double)fog.revealedCells());
    check(!fog.revealed(Vec3(0, 0, 0)), "the spawn cell starts dark", 0);
    fog.reveal(Vec3(0, 0, 0), 12.0f);
    check(fog.revealed(Vec3(0, 0, 0)), "and lights up once you stand there", 1);
    check(fog.revealed(Vec3(6, 0, 0)), "neighbours inside the stamp light too", 1);
    check(!fog.revealed(Vec3(80, 0, 0)), "a street 80 m away stays dark", 0);
    check(fog.revealedCells() >= 4, "a 12 m stamp covers several 8 m cells",
          (double)fog.revealedCells());

    std::printf("[marks in and out of range]\n");
    Minimap marks;
    marks.settings.range = 40.0f;
    marks.settings.rotate = false;
    marks.setView(Vec3(), 0.0f);
    marks.addMark(MapMarkKind::You, Vec3(0, 0, 0));
    marks.addMark(MapMarkKind::Traffic, Vec3(10, 0, 0));
    marks.addMark(MapMarkKind::Traffic, Vec3(200, 0, 0));
    marks.addMark(MapMarkKind::Wreck, Vec3(0, 0, 15));
    marks.addMark(MapMarkKind::Cop, Vec3(8, 0, 8));
    check(marks.markCount() == 5, "every mark is kept, in range or not",
          (double)marks.markCount());
    check(marks.marksInRange(MapMarkKind::Cop) == 1, "a cop on the disc counts",
          1);
    check(marks.marksInRange(MapMarkKind::Traffic) == 1,
          "only the near traffic car counts as on the disc", 1);
    check(marks.marksInRange(MapMarkKind::Wreck) == 1,
          "a wreck 15 m ahead is on", 1);
    check(marks.marksInRange(MapMarkKind::You) == 1, "and so are you", 1);

    std::printf("[roads clip to the disc]\n");
    RoadNet net;
    net.addNode(Vec3(-80, 0, 0));
    net.addNode(Vec3( 80, 0, 0));
    net.addNode(Vec3(  0, 0, -80));
    net.addNode(Vec3(  0, 0,  80));
    net.addLink(0, 1, 1, 1);
    net.addLink(2, 3, 1, 1);
    net.finish();
    Minimap roads;
    roads.settings.range = 30.0f;
    roads.settings.rotate = false;
    roads.setRoads(&net);
    roads.setView(Vec3(0, 0, 0), 0.0f);
    std::vector<Minimap::RoadSeg> segs;
    const int n = roads.gatherRoads(segs);
    check(n == 2, "both avenues contribute a clipped segment", (double)n);
    bool finite = true;
    float maxR = 0.0f;
    for (size_t i = 0; i < segs.size(); ++i) {
        finite = finite && std::isfinite(segs[i].a.x) && std::isfinite(segs[i].b.x);
        maxR = std::max(maxR, lengthXZ(segs[i].a));
        maxR = std::max(maxR, lengthXZ(segs[i].b));
    }
    check(finite, "every clipped point is a number", finite ? 1.0 : 0.0);
    check(maxR <= 30.5f, "and nothing survives past the rim", maxR);

    // A map centred far from the cross should keep only the near piece.
    roads.setView(Vec3(200, 0, 0), 0.0f);
    const int away = roads.gatherRoads(segs);
    check(away == 0, "a disc 200 m off the grid sees no asphalt", (double)away);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
