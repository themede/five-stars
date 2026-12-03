// =============================================================================
//  vegetation.cpp - do the plants actually live in the wind?
//
//  A field of boxes that lean a bit is easy to eyeball and easy to fake. The
//  things that cannot be faked are measured here:
//
//    * asphalt and a shed stay empty
//    * reeds stand in a few centimetres of water and nowhere else
//    * a gust that hits an upwind clump reaches the downwind one later, by
//      the distance over the wind speed - the same Taylor lag the wind
//      engine already promised
//    * a hedge becomes a leaky obstacle: the plant behind it bends less
//    * the oscillator respects its own maxBend
//
//  Build (from the repo root, inside a VS x64 developer prompt). The test
//  and Vegetation.cpp share a stem, so they need their own /Fo names:
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\vegetation.cpp /Fobuild\tobj\test_vegetation.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\world\Vegetation.cpp /Fobuild\tobj\Vegetation.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\world\Wind.cpp /Fobuild\tobj\Wind.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\world\Water.cpp /Fobuild\tobj\Water.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\world\Roads.cpp /Fobuild\tobj\Roads.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\world\Sidewalks.cpp /Fobuild\tobj\Sidewalks.obj
//      link /nologo /OUT:build\vegetation.exe build\tobj\test_vegetation.obj ^
//           build\tobj\Vegetation.obj build\tobj\Wind.obj build\tobj\Water.obj ^
//           build\tobj\Roads.obj build\tobj\Sidewalks.obj
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/world/Vegetation.h"
#include "../src/world/Water.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static WindParams breeze(float speed, float gust, float turb) {
    WindParams p;
    p.speed = speed;
    p.directionDeg = 0.0f;
    p.gustiness = gust;
    p.turbulence = turb;
    return p;
}

// ---------------------------------------------------------------------------
static void testKeepOut() {
    std::printf("[keep-out]\n");
    Vegetation v;
    v.init(11u);
    v.settings.grassChance = 1.0f;
    v.settings.hedgeChance = 0.0f;
    v.settings.treeChance = 0.0f;
    v.settings.reedChance = 0.0f;
    v.settings.grassStep = 1.4f;
    v.settings.maxPlants = 400;
    v.addKeepOut(Vec3(0, 1, 0), Vec3(4.0f, 2.0f, 4.0f));
    v.populate(Vec3(0, 0, 0), 12.0f);

    int inside = 0, total = v.count();
    for (int i = 0; i < total; ++i) {
        const Vec3& b = v.at(i).base;
        if (std::fabs(b.x) <= 4.2f && std::fabs(b.z) <= 4.2f) ++inside;
    }
    check(total > 10, "the field grew something", (double)total);
    check(inside == 0, "nothing grew through the shed", (double)inside);
}

// ---------------------------------------------------------------------------
static void testRoadway() {
    std::printf("[asphalt stays empty]\n");
    RoadNet roads;
    roads.buildGrid({ -40.0f, 0.0f, 40.0f }, { -40.0f, 0.0f, 40.0f }, 2, 3.5f, 15.0f);
    WalkNet walk;
    walk.build(roads);

    Vegetation v;
    v.init(33u);
    v.setWalk(&walk);
    v.settings.grassChance = 1.0f;
    v.settings.hedgeChance = 0.0f;
    v.settings.treeChance = 0.0f;
    v.settings.reedChance = 0.0f;
    v.settings.grassStep = 1.6f;
    v.settings.maxPlants = 400;
    v.populate(Vec3(0, 0, 0), 18.0f);

    int onRoad = 0;
    for (int i = 0; i < v.count(); ++i) {
        if (walk.onRoadway(v.at(i).base)) ++onRoad;
    }
    check(v.count() > 8, "the yards grew something", (double)v.count());
    check(onRoad == 0, "nothing grew on the asphalt", (double)onRoad);
}

// ---------------------------------------------------------------------------
static void testReeds() {
    std::printf("[reeds live in the shallows]\n");
    Water sea;
    sea.init(4u);
    Vegetation v;
    v.init(22u);
    v.setWater(&sea);
    v.settings.grassChance = 0.20f;
    v.settings.hedgeChance = 0.0f;
    v.settings.treeChance = 0.0f;
    v.settings.reedChance = 0.90f;
    v.settings.grassStep = 1.8f;
    v.settings.maxPlants = 400;
    // The default shore faces +Z and starts falling around z = 26.
    v.populate(Vec3(0, 0, 26.0f), 22.0f);

    int reeds = v.countOf(PlantKind::Reed);
    int grass = v.countOf(PlantKind::Grass);
    check(reeds > 4, "the waterline grew reeds", (double)reeds);
    check(grass > 2, "and the dry side grew grass", (double)grass);

    int wetGrass = 0, dryReed = 0;
    for (int i = 0; i < v.count(); ++i) {
        const Plant& p = v.at(i);
        const float d = sea.stillDepth(p.base.x, p.base.z);
        if (p.kind == PlantKind::Grass && d > 0.03f) ++wetGrass;
        if (p.kind == PlantKind::Reed &&
            (d < v.settings.reedMinDepth || d > v.settings.reedMaxDepth))
            ++dryReed;
    }
    check(wetGrass == 0, "no grass in the water", (double)wetGrass);
    check(dryReed == 0, "no reed on dry land or in the deep", (double)dryReed);
}

// ---------------------------------------------------------------------------
static void testGustLag() {
    std::printf("[a gust arrives at the far clump later]\n");
    Wind w;
    w.init(777u);
    w.forceParams(breeze(10.0f, 0.9f, 0.15f));

    Vegetation v;
    v.init(3u);
    const int up = v.plant(PlantKind::Grass, Vec3(0, 0, 0));
    const int dn = v.plant(PlantKind::Grass, Vec3(0, 0, 26));
    check(up >= 0 && dn >= 0, "two clumps to lean", (double)(up + dn));
    // Flutter is a local crack, not a frozen gust. Off, so the lag we measure
    // is the field's, which is the claim.
    v.at(up).sway.params.flutter = 0.0f;
    v.at(dn).sway.params.flutter = 0.0f;

    const float dt = 1.0f / 50.0f;
    std::vector<float> a, b;
    for (int i = 0; i < 50 * 80; ++i) {
        w.update(dt, Vec3(0, 2, 13));
        v.update(dt, w, Vec3(0, 2, 13));
        a.push_back(v.at(up).sway.bend());
        b.push_back(v.at(dn).sway.bend());
    }

    const int lag = (int)(26.0f / 10.0f / dt + 0.5f);
    auto corr = [&](int shift) {
        double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
        int n = 0;
        for (size_t i = 0; i + (size_t)shift < a.size(); ++i) {
            const double x = a[i], y = b[i + (size_t)shift];
            sa += x; sb += y; saa += x * x; sbb += y * y; sab += x * y; ++n;
        }
        const double ca = saa - sa * sa / n, cb = sbb - sb * sb / n;
        const double cab = sab - sa * sb / n;
        return cab / std::sqrt(std::max(ca * cb, 1e-12));
    };
    const double atLag = corr(lag), atZero = corr(0);
    check(atLag > atZero + 0.08, "downwind bend lags by distance/speed",
          atLag - atZero);
    check(v.maxBend() > 0.02, "and they did actually lean", v.maxBend());
}

// ---------------------------------------------------------------------------
static void testShelter() {
    std::printf("[a hedge shelters what is behind it]\n");
    Wind w;
    w.init(9u);
    // Clean air: the wake is the only difference between the two clumps.
    w.forceParams(breeze(11.0f, 0.0f, 0.0f));

    Vegetation v;
    v.init(8u);
    // Same downwind station, one in the lee and one beside it, so they share
    // the Taylor phase and the only thing that can differ is the hedge.
    const int openI = v.plant(PlantKind::Grass, Vec3(12, 0, 2.0f));
    const int hidI  = v.plant(PlantKind::Grass, Vec3(0, 0, 2.0f));
    const int hedI  = v.plant(PlantKind::Hedge, Vec3(0, 0, 0));
    check(openI >= 0 && hidI >= 0 && hedI >= 0, "open, hidden, hedge", 3.0);
    v.at(hedI).height = 1.40f;
    v.at(hedI).radius = 1.20f;
    v.at(hedI).yaw = 0.0f;
    v.at(openI).sway.params.flutter = 0.0f;
    v.at(hidI).sway.params.flutter = 0.0f;

    v.installObstacles(w);
    check(w.obstacleCount() >= 1, "the hedge is an obstacle the wind can see",
          (double)w.obstacleCount());
    check(w.shelterAt(Vec3(0, 0.25f, 2.0f)) > 0.15,
          "and its lee is actually a wake",
          (double)w.shelterAt(Vec3(0, 0.25f, 2.0f)));

    const float dt = 1.0f / 60.0f;
    float openSum = 0.0f, hidSum = 0.0f;
    int n = 0;
    for (int i = 0; i < 60 * 10; ++i) {
        w.update(dt, Vec3(0, 2, 3));
        v.update(dt, w, Vec3(0, 2, 3));
        if (i < 60 * 3) continue;
        openSum += v.at(openI).sway.bend();
        hidSum  += v.at(hidI).sway.bend();
        ++n;
    }
    const float openB = openSum / (float)n;
    const float hidB  = hidSum  / (float)n;
    check(openB > hidB * 1.15f, "the open clump leans harder than the lee one",
          openB / std::max(hidB, 1e-4f));
}

// ---------------------------------------------------------------------------
static void testMaxBend() {
    std::printf("[a plant cannot fold through itself]\n");
    Wind w;
    w.init(1u);
    WindParams storm = breeze(24.0f, 1.0f, 0.4f);
    w.forceParams(storm);

    Vegetation v;
    v.init(5u);
    const int i = v.plant(PlantKind::Grass, Vec3(0, 0, 0));
    const float cap = plantSway(PlantKind::Grass).maxBend;
    const float dt = 1.0f / 60.0f;
    float peak = 0.0f;
    for (int n = 0; n < 60 * 6; ++n) {
        w.update(dt);
        v.update(dt, w, Vec3(0, 2, 0));
        peak = std::max(peak, v.at(i).sway.bend());
    }
    check(peak > 0.15f, "a storm actually bends it", peak);
    check(peak <= cap + 1e-3f, "and not past its own maxBend", peak);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testKeepOut();
    testRoadway();
    testReeds();
    testGustLag();
    testShelter();
    testMaxBend();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}

// Headless stub: the real destructor and draws live in VegetationRender.cpp.
// This file is never compiled into the game, so there is no second definition.
namespace pm {
struct Vegetation::Draw {};
Vegetation::~Vegetation() { delete m_draw; m_draw = nullptr; }
bool Vegetation::createMeshes(Renderer&) { return false; }
void Vegetation::releaseMeshes() {}
void Vegetation::draw(Renderer&, bool, const Vec3&) const {}
void Vegetation::debugDraw(Renderer&) const {}
}
