// =============================================================================
//  ground_surface.cpp - do the feet and the tyres know what they are on?
//
//  Weather traction is ice for the whole map. Until Ground existed, the beach,
//  the asphalt and the yard were the same Surface::Dirt, a parked car sat
//  level on a slope, and a round that hit the road reported dirt. These
//  checks are the ones a screenshot cannot fail: classify a point on the
//  road / the pavement / the sand / the water, make sand slower to walk on
//  than tarmac, and have a ground-plane trace pick up the Surface under the
//  hit rather than a single global default.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\ground_surface.cpp
//        src\world\Ground.cpp src\world\Water.cpp src\world\Roads.cpp
//        src\world\Sidewalks.cpp src\weapon\Ballistics.cpp
//        /Fobuild\tobj\ /Fe:build\ground_surface.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/world/Ground.h"
#include "../src/world/Water.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/weapon/Ballistics.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.3f\n", what, got);
}

static void testFeelTable() {
    const GroundFeel tarmac = groundFeel(Surface::Concrete);
    const GroundFeel sand   = groundFeel(Surface::Sand);
    const GroundFeel water  = groundFeel(Surface::Water);
    const GroundFeel dirt   = groundFeel(Surface::Dirt);

    std::printf("[feel table]\n");
    check(sand.traction < tarmac.traction * 0.75f, "sand is slipperier than tarmac",
          sand.traction / tarmac.traction);
    check(sand.sink > tarmac.sink + 0.03f, "and you sink into it, m", sand.sink);
    check(sand.stepMul > 1.2f, "sand wants a higher step", sand.stepMul);
    check(sand.roll > tarmac.roll * 2.5f, "tyres plough in sand", sand.roll);
    check(water.traction < sand.traction, "water is worse than sand", water.traction);
    check(dirt.traction < tarmac.traction, "dirt is not tarmac", dirt.traction);
    check(tarmac.stiffness > sand.stiffness + 0.4f, "concrete punches, sand swallows",
          tarmac.stiffness - sand.stiffness);
    check(combinedTraction(0.45f, sand) < 0.45f * 0.75f,
          "weather ice multiplies surface grip", combinedTraction(0.45f, sand));
}

static void testWaterAndBeach() {
    Water water;
    water.init(0x51A4Du);

    Ground g;
    g.setWater(&water);

    // Default shore: normal +Z, distance 26. Land at the origin, beach just
    // past the waterline, deep water further out.
    const GroundSample land  = g.sample(0.0f, 0.0f);
    const GroundSample beach = g.sample(0.0f, 27.0f);
    const GroundSample sea   = g.sample(0.0f, 40.0f);

    std::printf("[sea bed]\n");
    check(land.feel.surface == Surface::Dirt, "dry land is dirt",
          (double)land.feel.surface);
    check(beach.feel.surface == Surface::Sand, "the strip above the water is sand",
          (double)beach.feel.surface);
    check(sea.feel.surface == Surface::Water, "past the waterline is water",
          (double)sea.feel.surface);
    check(beach.feel.traction < land.feel.traction,
          "sand slower than the yard", beach.feel.traction / land.feel.traction);
    check(beach.height < -0.02f, "beach height is below the land plane", beach.height);
    check(sea.feel.sink > beach.feel.sink, "wading sinks deeper than wet sand",
          sea.feel.sink - beach.feel.sink);
    check(land.normal.y > 0.99f && std::fabs(land.normal.z) < 0.02f,
          "the yard is a flat plane", land.normal.y);
    check(beach.normal.z > 0.04f, "the beach normal leans out to sea",
          beach.normal.z);
    check(std::fabs(length(beach.normal) - 1.0f) < 1.0e-3f,
          "and it is a unit vector", length(beach.normal));
}

static void testTown() {
    RoadNet roads;
    roads.buildGrid({ -40.0f, 0.0f, 40.0f }, { -40.0f, 0.0f, 40.0f }, 2, 3.5f, 14.0f);
    WalkNet walk;
    walk.build(roads);

    Ground g;
    g.setRoads(&roads);
    g.setWalk(&walk);

    // A grid node at the origin is the middle of a junction - asphalt.
    const GroundSample junction = g.sample(0.0f, 0.0f);
    // Mid-block on the east-west road at z = 0, still on the asphalt.
    const GroundSample lane = g.sample(20.0f, 0.0f);
    // Off the road, next to the kerb: pavement sits ~ halfWidth + 1.7 m out.
    // 4 lanes * 3.5 / 2 = 7 m of asphalt, plus 1.7 m to the footway centre.
    const GroundSample pave = g.sample(20.0f, 8.4f);
    // Well into a block, away from both.
    const GroundSample yard = g.sample(20.0f, 22.0f);

    std::printf("[town]\n");
    check(junction.feel.surface == Surface::Concrete, "junction is asphalt",
          (double)junction.feel.surface);
    check(lane.feel.surface == Surface::Concrete, "lane centre is asphalt",
          (double)lane.feel.surface);
    check(pave.feel.surface == Surface::Stone, "beside the kerb is pavement",
          (double)pave.feel.surface);
    check(yard.feel.surface == Surface::Dirt, "the block interior is dirt",
          (double)yard.feel.surface);
    check(junction.feel.traction > yard.feel.traction,
          "asphalt grips harder than dirt",
          junction.feel.traction / yard.feel.traction);
}

static void testTraceSurface() {
    Water water;
    water.init(0x51A4Du);
    Ground g;
    g.setWater(&water);

    TestWorld world;
    world.groundY = 0.0f;
    world.groundSurface = Surface::Dirt;
    world.setGroundSurfaceFn(&Ground::surfaceCb, &g);

    std::printf("[trace]\n");
    TraceHit hit;
    const bool landHit = world.trace(Vec3(0, 2, 0), Vec3(0, -1, 0), -1, hit);
    check(landHit && hit.surface == Surface::Dirt,
          "trace on dry land reports dirt", (double)(int)hit.surface);

    const bool beachHit = world.trace(Vec3(0, 2, 27), Vec3(0, -1, 27), -1, hit);
    check(beachHit && hit.surface == Surface::Sand,
          "trace over the beach reports sand", (double)(int)hit.surface);
}

int main() {
    testFeelTable();
    testWaterAndBeach();
    testTown();
    testTraceSurface();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
