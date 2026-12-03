// =============================================================================
//  fire_spread.cpp - does a spark stay a spark, or become a fire?
//
//  Weather already knew rain and wind. Nothing asked whether a dry patch
//  of grass would take, whether a puddle would refuse, or whether the
//  flame would walk downwind. These checks are numbers, not screenshots.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\fire_spread.cpp ^
//         src\world\Fire.cpp /Fobuild\tobj\ /Fe:build\fire_spread.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/world/Fire.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static void step(FireField& f, float seconds, float dt = 1.0f / 60.0f) {
    int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) f.update(dt);
}

static FireField patch(FuelKind k, float wet = 0.0f) {
    FireField f;
    // 9 x 9 metres, origin at the south-west corner so cell (4,4) is the
    // middle and world (4.5, 0, 4.5) sits on it.
    f.init(9, 9, 1.0f, Vec3(0, 0, 0));
    f.fill(k, 1.0f, wet);
    return f;
}

static void testFuelTable() {
    std::printf("[fuel table]\n");
    const FuelSpec grass  = fuelSpec(FuelKind::Grass);
    const FuelSpec wood   = fuelSpec(FuelKind::Wood);
    const FuelSpec petrol = fuelSpec(FuelKind::Petrol);
    check(grass.ignite < wood.ignite, "grass lights before wood",
          wood.ignite - grass.ignite);
    check(petrol.ignite < grass.ignite * 0.55f, "petrol lights from a spark",
          petrol.ignite);
    check(wood.burn < grass.burn * 0.80f, "wood lasts longer than grass",
          wood.burn / grass.burn);
    check(petrol.spread > grass.spread, "petrol jumps further than grass",
          petrol.spread / grass.spread);
    check(wood.rain < grass.rain, "a log shrugs off rain that kills grass",
          grass.rain - wood.rain);
}

static void testDrySpread() {
    std::printf("[dry grass]\n");
    FireField f = patch(FuelKind::Grass);
    f.ignite(4, 4, 1.0f);
    check(f.cell(4, 4).lit, "a dry spark takes", f.cell(4, 4).flame);
    step(f, 1.6f);
    const int n = f.burningCount();
    check(n >= 3, "it walks onto the neighbours", (double)n);
    check(f.cell(5, 4).heat > 0.20f || f.cell(5, 4).lit,
          "the east face feels it", f.cell(5, 4).heat);
    check(f.totalLoad() < 81.0f - 0.4f, "burning spends fuel", f.totalLoad());
}

static void testWetRefuses() {
    std::printf("[wet grass]\n");
    FireField f = patch(FuelKind::Grass, 0.90f);
    f.ignite(4, 4, 1.0f);
    check(!f.cell(4, 4).lit, "soaked grass refuses a spark", f.cell(4, 4).heat);
    step(f, 1.2f);
    check(f.burningCount() == 0, "and stays out", (double)f.burningCount());
}

static void testRainKills() {
    std::printf("[rain]\n");
    FireField f = patch(FuelKind::Grass);
    f.ignite(4, 4, 1.0f);
    step(f, 0.35f);
    check(f.cell(4, 4).lit, "it is burning before the rain", f.cell(4, 4).flame);
    f.setRain(1.0f);
    step(f, 1.4f);
    check(!f.cell(4, 4).lit && f.burningCount() == 0,
          "a downpour puts the grass out", f.cell(4, 4).flame);
}

static int countLitX(const FireField& f, int xMin, int xMax) {
    int n = 0;
    for (int z = 0; z < f.nz(); ++z)
        for (int x = xMin; x <= xMax; ++x)
            if (f.cell(x, z).lit) ++n;
    return n;
}

static void testWindBias() {
    std::printf("[wind]\n");
    FireField a = patch(FuelKind::Grass);
    FireField b = patch(FuelKind::Grass);
    a.ignite(4, 4, 1.0f);
    b.ignite(4, 4, 1.0f);
    // +X is east. The flame has to walk a couple of metres before the
    // count means anything, and the cells have to still be alight.
    b.setWind(Vec3(8.0f, 0.0f, 0.0f));
    step(a, 0.70f);
    step(b, 0.70f);
    const int stillE = countLitX(a, 5, 8);
    const int windE  = countLitX(b, 5, 8);
    const int windW  = countLitX(b, 0, 3);
    check(windE > stillE, "downwind eats more cells than still air",
          (double)(windE - stillE));
    check(windE > windW, "and more than the upwind half",
          (double)(windE - windW));
}

static void testWoodIsSlow() {
    std::printf("[wood vs petrol]\n");
    FireField wood = patch(FuelKind::Wood);
    FireField gas  = patch(FuelKind::Petrol);
    wood.ignite(4, 4, 0.50f);
    gas.ignite(4, 4, 0.50f);
    check(!wood.cell(4, 4).lit, "half a spark does not light a log",
          wood.cell(4, 4).heat);
    check(gas.cell(4, 4).lit, "the same spark lights petrol",
          gas.cell(4, 4).flame);
    // A full spark does light wood, but the neighbours stay cold longer.
    wood.ignite(4, 4, 1.0f);
    step(wood, 0.70f);
    step(gas,  0.70f);
    check(gas.burningCount() > wood.burningCount(),
          "petrol has already jumped; wood has not",
          (double)gas.burningCount() - (double)wood.burningCount());
}

static void testBurnsOut() {
    std::printf("[burnout]\n");
    FireField f;
    f.init(3, 3, 1.0f, Vec3(0, 0, 0));
    f.setFuel(1, 1, FuelKind::Grass, 1.0f, 0.0f);
    f.ignite(1, 1, 1.0f);
    step(f, 4.0f);
    check(!f.cell(1, 1).lit, "a lone tuft burns out", f.cell(1, 1).load);
    check(f.cell(1, 1).kind == FuelKind::None, "and leaves ash",
          (double)f.cell(1, 1).kind);
    check(f.burningCount() == 0, "the field is dark", (double)f.burningCount());
}

static void testIgniteAtAndSample() {
    std::printf("[world query]\n");
    FireField f = patch(FuelKind::Grass);
    f.igniteAt(Vec3(4.5f, 0.0f, 4.5f), 0.6f, 1.0f);
    check(f.cell(4, 4).lit, "igniteAt hits the cell under the spark",
          f.cell(4, 4).flame);
    check(!f.cell(0, 0).lit, "and not the far corner", f.cell(0, 0).heat);
    step(f, 0.4f);
    const FireSample mid = f.sample(Vec3(4.5f, 0.0f, 4.5f));
    const FireSample far = f.sample(Vec3(0.5f, 0.0f, 0.5f));
    check(mid.heat > 0.25f, "heatAt on the flame is hot", mid.heat);
    check(far.heat < mid.heat * 0.45f, "heatAt a few metres off is cooler",
          far.heat);
}

static void testPetrolDiskAndReseat() {
    std::printf("[petrol disk and reseat]\n");
    FireField f;
    f.init(8, 8, 1.0f, Vec3(0, 0, 0));
    f.setFuelDisk(Vec3(4.0f, 0.0f, 4.0f), 1.6f, FuelKind::Petrol, 1.0f, 0.0f);
    check(f.cell(4, 4).kind == FuelKind::Petrol, "the splash is petrol",
          (double)f.cell(4, 4).kind);
    f.igniteAt(Vec3(4.0f, 0.0f, 4.0f), 1.2f, 1.0f);
    check(f.cell(4, 4).lit, "and a spark takes the puddle", f.cell(4, 4).flame);
    const float before = f.totalFlame();
    f.reseat(Vec3(2.0f, 0.0f, 2.0f));
    check(f.burningCount() >= 1, "a slide keeps the flame in the world",
          (double)f.burningCount());
    check(f.totalFlame() > before * 0.35f, "and some of the fire survived",
          f.totalFlame());
}

static void testEmptyDoesNotBurn() {
    std::printf("[empty]\n");
    FireField f;
    f.init(5, 5, 1.0f, Vec3(0, 0, 0));
    f.ignite(2, 2, 1.0f);
    step(f, 1.0f);
    check(f.burningCount() == 0, "dirt without fuel does not catch",
          (double)f.burningCount());
    check(f.heatAt(Vec3(2.5f, 0, 2.5f)) < 0.05f, "and stays cold",
          f.heatAt(Vec3(2.5f, 0, 2.5f)));
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testFuelTable();
    testDrySpread();
    testWetRefuses();
    testRainKills();
    testWindBias();
    testWoodIsSlow();
    testBurnsOut();
    testIgniteAtAndSample();
    testPetrolDiskAndReseat();
    testEmptyDoesNotBurn();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
