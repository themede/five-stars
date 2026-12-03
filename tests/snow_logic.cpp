// =============================================================================
//  snow_logic.cpp - does the snow pack behave like snow?
//
//  The flakes are easy to look at and impossible to judge by eye. What is
//  measured here is the pack: whether sleet still leaves a mark, whether a
//  thaw actually returns water, whether a gale smokes fresh powder off
//  without eating a crust, whether compaction uses the same clock as the
//  fall, and whether powder, packed snow and slush are three different
//  things underfoot.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\snow_logic.cpp
//       /Fobuild\tobj\ /Fe:build\snow_logic.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/world/Snow.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}

static snow::Pack packOf(float depth, float fresh, float density) {
    snow::Pack p;
    p.depthMM = depth;
    p.freshMM = fresh;
    p.density = density;
    return p;
}

static snow::Forcing fallAt(float intensity, float T, float wind = 0.0f,
                            float rain = 0.0f, float cloud = 0.85f) {
    snow::Forcing f;
    f.snowIntensity = intensity;
    f.temperature = T;
    f.windSpeed = wind;
    f.rainMMH = rain;
    f.cloudiness = cloud;
    f.evapScale = 1.0f;
    return f;
}

// ============================================================================
//  1. The flake
// ============================================================================
static void testFlake() {
    std::printf("\n-- flake -----------------------------------------------------\n");

    check(snow::fallDensity(-15.0f) < snow::fallDensity(0.0f),
          "cold powder is lighter than wet snow", snow::fallDensity(-15.0f));
    check(snow::fallDensity(0.0f) < snow::fallDensity(2.0f),
          "near-zero aggregates denser than 0 C", snow::fallDensity(0.0f));

    check(snow::stickFraction(-4.0f) > 0.99f,
          "a degree below freezing sticks fully", snow::stickFraction(-4.0f));
    check(snow::stickFraction(1.5f) > 0.30f && snow::stickFraction(1.5f) < 0.70f,
          "sleet at +1.5 C still leaves a mark", snow::stickFraction(1.5f));
    check(snow::stickFraction(5.0f) < 0.01f,
          "rain-warm air does not accumulate", snow::stickFraction(5.0f));

    const float cold = snow::depthRateMMH(0.60f, -8.0f);
    const float sleet = snow::depthRateMMH(0.60f, 1.5f);
    const float warm = snow::depthRateMMH(0.60f, 5.0f);
    check(cold > 15.0f && cold < 60.0f, "steady snow at -8 C is centimetres/h", cold);
    check(sleet > 1.0f && sleet < cold, "sleet accumulates, but less", sleet);
    check(warm < 0.05f, "no depth rate in +5 C air", warm);

    check(snow::flakeCd(-10.0f) > snow::flakeCd(1.0f),
          "dry flakes drag more than wet blobs", snow::flakeCd(-10.0f));
    check(snow::flutterScale(-10.0f) > snow::flutterScale(1.0f),
          "dry flakes shimmer more", snow::flutterScale(-10.0f));
    check(snow::flakeMeanRadius(0.6f, 0.0f) > snow::flakeMeanRadius(0.6f, -12.0f),
          "near-freezing flakes clump larger", snow::flakeMeanRadius(0.6f, 0.0f));
}

// ============================================================================
//  2. Melt, sublimation, scour
// ============================================================================
static void testRates() {
    std::printf("\n-- rates -----------------------------------------------------\n");

    const float air = snow::meltRateMMH(5.0f, 0.0f, 0.0f);
    const float rain = snow::meltRateMMH(5.0f, 10.0f, 0.0f);
    const float sun = snow::meltRateMMH(0.0f, 0.0f, 1.0f);
    const float frozen = snow::meltRateMMH(-8.0f, 0.0f, 0.0f);
    check(air > 5.0f && air < 8.0f, "degree-day at +5 C is ~6 mm/h", air);
    check(rain > air * 1.4f, "rain-on-snow melts faster than air", rain);
    check(sun > 0.15f && sun < 0.50f, "clear sky still nibbles at 0 C", sun);
    check(frozen < 0.01f, "no air-melt at -8 C", frozen);

    const float still = snow::sublimateRateMMH(-10.0f, 0.0f, 1.0f);
    const float blown = snow::sublimateRateMMH(-10.0f, 16.0f, 1.0f);
    check(still > 0.0f && blown > still * 2.0f,
          "wind raises sublimation", blown);
    check(snow::sublimateRateMMH(2.0f, 16.0f, 1.0f) == 0.0f,
          "above freezing, melt owns it", snow::sublimateRateMMH(2.0f, 16.0f, 1.0f));

    const float dryThr = snow::saltationThreshold(-8.0f, 1.0f);
    const float wetThr = snow::saltationThreshold(1.0f, 1.0f);
    const float crust  = snow::saltationThreshold(-8.0f, 0.0f);
    check(dryThr > 5.0f && dryThr < 7.5f, "dry powder lifts around 6 m/s", dryThr);
    check(wetThr > dryThr, "wet snow needs a harder blow", wetThr);
    check(crust > dryThr, "a crust sits still in the same wind", crust);

    const float gale = snow::scourRateMMH(16.0f, 1.0f, -8.0f, 20.0f);
    const float calm = snow::scourRateMMH(2.0f, 1.0f, -8.0f, 20.0f);
    check(gale > 3.0f, "a gale smokes fresh powder", gale);
    check(calm < 0.05f, "still air does not scour", calm);

    check(snow::lofting(16.0f, 20.0f, -8.0f, 1.0f) > 0.5f,
          "blizzard loft is a ground sheet", snow::lofting(16.0f, 20.0f, -8.0f, 1.0f));
    check(snow::lofting(16.0f, 20.0f, -8.0f, 0.0f) < 0.05f,
          "packed crust does not loft", snow::lofting(16.0f, 20.0f, -8.0f, 0.0f));
    check(snow::lofting(3.0f, 20.0f, -8.0f, 1.0f) < 0.05f,
          "a breeze does not loft", snow::lofting(3.0f, 20.0f, -8.0f, 1.0f));
}

// ============================================================================
//  3. Cover and traction
// ============================================================================
static void testReadout() {
    std::printf("\n-- readout ---------------------------------------------------\n");

    check(snow::coverFromDepth(0.0f) < 0.01f, "bare ground is bare", snow::coverFromDepth(0.0f));
    const float dust = snow::coverFromDepth(4.0f);
    const float blanket = snow::coverFromDepth(30.0f);
    check(dust > 0.25f && dust < 0.55f, "a few mm is a dusting, not white", dust);
    check(blanket > 0.90f, "3 cm reads as a blanket", blanket);

    const float powder = snow::tractionLoss(25.0f, 1.0f, -8.0f);
    const float packed = snow::tractionLoss(25.0f, 0.0f, -8.0f);
    const float slush  = snow::tractionLoss(25.0f, 0.2f, 2.0f);
    const float bare   = snow::tractionLoss(0.0f, 1.0f, -8.0f);
    check(bare < 0.01f, "no snow, no snow loss", bare);
    check(powder > packed, "powder costs more grip than a crust", powder);
    check(slush > packed, "slush costs more grip than a crust", slush);
    check(powder < 0.70f, "loss stays under the engine floor", powder);
}

// ============================================================================
//  4. The integrator
// ============================================================================
static void testStep() {
    std::printf("\n-- step ------------------------------------------------------\n");

    // One sped-up hour of a steady snow at -8 C.
    snow::StepResult fall = snow::step(packOf(0, 0, 80), fallAt(0.60f, -8.0f), 1.0f, 3600.0f);
    check(fall.pack.depthMM > 15.0f && fall.pack.depthMM < 50.0f,
          "an hour of snow buries the pavement", fall.pack.depthMM);
    check(fall.pack.freshMM > fall.pack.depthMM * 0.8f,
          "what just fell is still fresh", fall.pack.freshMM);
    check(fall.meltWaterMM < 0.01f, "nothing melts at -8 C", fall.meltWaterMM);

    // The bug the old code had: sleet above +1 C never accumulated.
    snow::StepResult sleet = snow::step(packOf(0, 0, 80), fallAt(0.60f, 1.5f, 0.0f, 0.0f, 0.9f),
                                        1.0f, 3600.0f);
    check(sleet.pack.depthMM > 0.4f, "sleet at +1.5 C still leaves snow", sleet.pack.depthMM);

    // A thaw: 20 mm, +5 C, no fall, one hour.
    snow::StepResult thaw = snow::step(packOf(20.0f, 8.0f, 120.0f),
                                       fallAt(0.0f, 5.0f, 2.0f, 0.0f, 0.4f),
                                       1.0f, 3600.0f);
    check(thaw.pack.depthMM < 20.0f, "a thaw shrinks the pack", thaw.pack.depthMM);
    check(thaw.meltWaterMM > 0.2f, "melt returns water to the film", thaw.meltWaterMM);

    // Rain on snow eats it faster than air alone.
    snow::StepResult airOnly = snow::step(packOf(20.0f, 8.0f, 120.0f),
                                          fallAt(0.0f, 5.0f, 2.0f, 0.0f, 1.0f),
                                          1.0f, 3600.0f);
    snow::StepResult rained  = snow::step(packOf(20.0f, 8.0f, 120.0f),
                                          fallAt(0.0f, 5.0f, 2.0f, 12.0f, 1.0f),
                                          1.0f, 3600.0f);
    check(rained.pack.depthMM < airOnly.pack.depthMM,
          "rain-on-snow outruns air melt", rained.pack.depthMM);

    // Ten minutes of gale vs still, same fresh pack, no fall. Long enough
    // for the wind to lift powder, short enough that compaction has not
    // already turned it into a crust the gale cannot grab.
    snow::StepResult still = snow::step(packOf(20.0f, 18.0f, 50.0f),
                                        fallAt(0.0f, -8.0f, 1.0f), 1.0f, 600.0f);
    snow::StepResult gale  = snow::step(packOf(20.0f, 18.0f, 50.0f),
                                        fallAt(0.0f, -8.0f, 16.0f), 1.0f, 600.0f);
    check(gale.pack.depthMM < still.pack.depthMM - 0.5f,
          "a gale erodes fresh powder", still.pack.depthMM - gale.pack.depthMM);
    snow::StepResult puff = snow::step(packOf(20.0f, 18.0f, 50.0f),
                                       fallAt(0.0f, -8.0f, 16.0f), 1.0f / 60.0f, 1.0f);
    check(puff.loft > 0.5f, "a fresh pack in a gale is lofting now", puff.loft);

    // Compaction uses the accumulation clock: one real second at 1800x is
    // half an hour of settling, so most of the fresh layer should go.
    snow::StepResult compact = snow::step(packOf(20.0f, 20.0f, 50.0f),
                                          fallAt(0.0f, -10.0f, 0.0f), 1.0f, 1800.0f);
    check(compact.pack.freshMM < 8.0f, "half an hour settles the fresh layer",
          compact.pack.freshMM);
    check(compact.pack.depthMM < 20.0f && compact.pack.depthMM > 10.0f,
          "settling loses volume, not the pack", compact.pack.depthMM);
    check(compact.pack.density > 50.0f, "settled snow is denser", compact.pack.density);

    // A blizzard start already has a drift; a clear day does not.
    snow::Pack blizzard = snow::presetPack(1.0f, -12.0f);
    snow::Pack clear    = snow::presetPack(0.0f, 20.0f);
    snow::Pack light    = snow::presetPack(0.30f, -4.0f);
    check(blizzard.depthMM > 30.0f, "blizzard starts with a drift", blizzard.depthMM);
    check(clear.depthMM < 0.01f, "clear starts bare", clear.depthMM);
    check(light.depthMM > 4.0f && light.depthMM < blizzard.depthMM,
          "light snow is not all-or-nothing", light.depthMM);
}

int main() {
    std::printf("snow_logic\n");
    testFlake();
    testRates();
    testReadout();
    testStep();
    std::printf("\n%s  %d failed\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}
