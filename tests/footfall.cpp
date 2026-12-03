// =============================================================================
//  footfall.cpp - does a planted foot actually carry?
//
//  Locomotion already knew when a foot landed. Nothing turned that into a
//  bang. These checks are the numbers a pigeon would hear, not a screenshot.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\footfall.cpp ^
//         /Fobuild\tobj\ /Fe:build\footfall.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/audio/Footfall.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const Vec3 p(0, 0, 0);

    std::printf("[a stroll]\n");
    const Footfall walkDirt = makeFootfall(p, Surface::Dirt, 0.50f);
    const Footfall walkGrass = makeFootfall(p, Surface::Grass, 0.50f);
    check(walkDirt.radius > 3.0f && walkDirt.radius < 14.0f,
          "a walk on dirt carries a few metres", walkDirt.radius);
    check(walkGrass.radius < walkDirt.radius,
          "grass swallows more of the plant than dirt", walkGrass.radius);
    check(!footfallHeard(walkGrass),
          "a stroll on grass does not startle", walkGrass.strength);

    std::printf("[hard ground]\n");
    const Footfall walkStone = makeFootfall(p, Surface::Concrete, 0.50f);
    const Footfall sprintStone = makeFootfall(p, Surface::Concrete, 1.00f);
    const Footfall sprintMetal = makeFootfall(p, Surface::Metal, 1.00f);
    check(walkStone.radius > walkDirt.radius,
          "concrete throws a walk further than dirt", walkStone.radius);
    check(sprintStone.radius > walkStone.radius + 3.0f,
          "a sprint carries further than a walk", sprintStone.radius);
    check(sprintMetal.radius >= sprintStone.radius,
          "metal is at least as loud as concrete", sprintMetal.radius);
    check(footfallHeard(sprintStone),
          "a sprint on stone is heard", sprintStone.strength);

    std::printf("[sand]\n");
    const Footfall sprintSand = makeFootfall(p, Surface::Sand, 1.00f);
    check(sprintSand.radius < sprintStone.radius * 0.70f,
          "sand eats a sprint that concrete throws", sprintSand.radius);
    check(sprintSand.strength < sprintStone.strength,
          "sand startles less", sprintSand.strength);

    std::printf("[packed loudness]\n");
    // Locomotion already multiplies feel.loudness * strength. Passing that
    // in must match building it from the surface table.
    const GroundFeel dirt = groundFeel(Surface::Dirt);
    const Footfall packed = makeFootfall(p, Surface::Dirt, 0.70f, dirt.loudness * 0.70f);
    const Footfall rebuilt = makeFootfall(p, Surface::Dirt, 0.70f);
    check(std::fabs(packed.radius - rebuilt.radius) < 0.05f,
          "packed loudness agrees with the table", packed.radius);
    check(std::fabs(packed.strength - rebuilt.strength) < 0.02f,
          "packed strength agrees with the table", packed.strength);

    std::printf("[silence]\n");
    const Footfall none = makeFootfall(p, Surface::Dirt, 0.0f);
    check(!footfallHeard(none), "a body that did not plant is silent", none.strength);
    check(none.radius < 6.0f, "and it does not carry", none.radius);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
