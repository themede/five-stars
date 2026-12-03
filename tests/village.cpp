// =============================================================================
//  village.cpp - is Greenwich Village a town, and do you start in the park?
//
//  The district is authored, not a buildGrid. The checks a screenshot cannot
//  fail: the spawn sits on the park walk, no avenue cuts Washington Square,
//  the arch and the fountain are there, Ground calls the plaza grass and
//  the walks stone, and the car pad is a kerb on Waverly.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\village.cpp
//        src\world\City.cpp src\world\Roads.cpp src\world\Sidewalks.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        /I src /Fobuild\tobj\ /Fe:build\village.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/Ground.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-52s %.3f\n", what, got);
}

static bool same(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

int main() {
    City village;
    village.buildGreenwichVillage();

    RoadNet roads;
    village.installRoads(roads);
    WalkNet walk;
    walk.build(roads);

    Ground ground;
    ground.setRoads(&roads);
    ground.setWalk(&walk);
    village.installLawns(ground);
    village.installPaths(ground);

    std::printf("[district]\n");
    check(village.boxes().size() >= 80, "stacked facades and park furniture",
          (double)village.boxes().size());
    check(village.lamps().size() >= 10, "the park and the kerbs have lamps",
          (double)village.lamps().size());
    check(village.plants().size() >= 20, "the lawn has authored trees",
          (double)village.plants().size());
    check(roads.nodeCount() >= 12, "the Village has junctions",
          (double)roads.nodeCount());
    check(roads.linkCount() >= 16, "and streets between them",
          (double)roads.linkCount());
    check(walk.valid(), "pavements derive from the same graph",
          (double)walk.nodeCount());

    std::printf("[washington square]\n");
    const Vec3 spawn = village.spawn();
    check(village.inPark(spawn), "spawn is inside the park", spawn.z);
    check(village.onPath(spawn), "and on the stone walk", spawn.z);
    check(!walk.onRoadway(spawn), "and not on the asphalt",
          (double)walk.onRoadway(spawn));
    check(same(village.placeName(spawn), village.parkName()),
          "place name is the park", 1.0);

    const GroundSample walkway = ground.sample(spawn);
    check(walkway.feel.surface == Surface::Stone, "the walk is stone",
          (double)walkway.feel.surface);

    const GroundSample lawn = ground.sample(10.0f, -50.0f);
    check(lawn.feel.surface == Surface::Grass, "off the walk is grass",
          (double)lawn.feel.surface);

    const GroundSample diag = ground.sample(16.0f, -82.0f);
    check(diag.feel.surface == Surface::Stone, "a diagonal walk is stone",
          (double)diag.feel.surface);

    Vec3 escape;
    check(walk.roadwayDepth(village.fountain(), escape) <= 0.0f,
          "the fountain is not in a road",
          (double)walk.roadwayDepth(village.fountain(), escape));
    check(walk.roadwayDepth(village.arch(), escape) <= 0.0f,
          "nor is the arch",
          (double)walk.roadwayDepth(village.arch(), escape));
    check(village.onPath(village.fountain()), "the fountain sits on the plaza",
          village.fountain().z);

    int throughPark = 0;
    for (int i = 0; i < roads.linkCount(); ++i) {
        const RoadLink& L = roads.link(i);
        const Vec3 a = roads.node(L.a).pos;
        const Vec3 b = roads.node(L.b).pos;
        const Vec3 mid = (a + b) * 0.5f;
        if (village.inPark(mid) && walk.onRoadway(mid))
            ++throughPark;
    }
    check(throughPark == 0, "no avenue through the lawn", (double)throughPark);

    std::printf("[furniture]\n");
    bool haveArch = false, haveFountain = false;
    for (const CityBox& b : village.boxes()) {
        if (lengthXZ(b.center - village.arch()) < 6.0f && b.half.y > 3.5f)
            haveArch = true;
        if (lengthXZ(b.center - village.fountain()) < 1.0f && b.half.y < 0.6f)
            haveFountain = true;
    }
    check(haveArch, "the arch is a tall stone stack", haveArch ? 1.0 : 0.0);
    check(haveFountain, "the fountain is a low basin", haveFountain ? 1.0 : 0.0);

    bool haveChurch = false;
    for (const CityBox& b : village.boxes()) {
        if (std::fabs(b.center.x + 6.4f) < 2.0f &&
            std::fabs(b.center.z + 118.0f) < 4.0f && b.half.y > 8.0f)
            haveChurch = true;
    }
    check(haveChurch, "the south rim has a church tower", haveChurch ? 1.0 : 0.0);

    const GroundSample waverly = ground.sample(0.0f, -28.0f);
    check(waverly.feel.surface == Surface::Concrete, "Waverly is still asphalt",
          (double)waverly.feel.surface);
    check(same(village.placeName(Vec3(0.0f, 0.0f, -28.0f)), "Waverly Place"),
          "Waverly names itself", 1.0);

    std::printf("[car pad]\n");
    const CityPad car = village.carPad();
    check(!walk.onRoadway(car.pos), "the car is not in a lane",
          (double)walk.onRoadway(car.pos));
    check(std::fabs(car.pos.z + 28.0f) < 12.0f, "and sits on Waverly",
          car.pos.z);
    check(!village.inPark(car.pos) || car.pos.z > -37.0f,
          "on the kerb, not the lawn", car.pos.z);
    check(car.pos.x > 18.0f && car.pos.x < 32.0f,
          "near University Place", car.pos.x);

    std::printf("\n%d failed\n", g_fail);
    return g_fail ? 1 : 0;
}
