// =============================================================================
//  street_water.cpp - does the street hold water the way a street does?
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\street_water.cpp
//       src\world\StreetWater.cpp src\world\Ground.cpp src\world\Water.cpp
//       src\world\Roads.cpp src\world\Sidewalks.cpp
//       /Fobuild\tobj\ /Fe:build\street_water.exe
// =============================================================================
#include <chrono>
#include <cmath>
#include <cstdio>
#include "../src/world/StreetWater.h"
#include "../src/world/Ground.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-58s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}
static void run(StreetWater& w, float s, const Vec3& at, float rain, float T = 15.0f) {
    for (int i = 0; i < (int)(s * 30.0f); ++i) w.update(1.0f / 30.0f, at, rain, T, 3.0f);
}

int main() {
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -120)), b = net.addNode(Vec3(0, 0, 120));
    net.addLink(a, b, 2, 2);
    net.finish();
    WalkNet walk; walk.build(net);
    Ground ground; ground.setRoads(&net); ground.setWalk(&walk);
    const float half = net.link(0).halfWidth();

    StreetWater w; w.init(&net, &ground);
    const Vec3 o(0, 0, 0);
    w.update(0.016f, o, 0, 15, 3);
    check(w.totalLitres() == 0.0, "a dry street holds nothing", w.totalLitres());

    run(w, 15, o, 34); const double early = w.totalLitres();
    run(w, 60, o, 34); const double full = w.totalLitres();
    check(early > 0 && full > early * 1.5, "puddles grow while it rains, litres", full);

    // where it stands
    double mid = 0, gut = 0; int wet = 0, n = 0;
    for (float z = -40; z < 40; z += 0.5f) {
        mid += w.depthMM(1.0f, z); gut += w.depthMM(half - 0.25f, z);
        for (float x = -half + 1.2f; x < half - 1.2f; x += 0.5f) { ++n; if (w.depthMM(x, z) > 1.0f) ++wet; }
    }
    check(gut > mid * 2.0, "the gutter is deeper than the crown, times", gut / std::max(mid, 1e-6));
    const double share = (double)wet / n;
    check(share > 0.10 && share < 0.75, "a storm leaves puddles, not a lake: share of the road", share);

    // the same place after walking away and back
    float px = 0, pz = 0, best = 0;
    for (float z = -20; z < 20; z += 0.25f) for (float x = -5; x < 5; x += 0.25f)
        if (w.depthMM(x, z) > best) { best = w.depthMM(x, z); px = x; pz = z; }
    StreetWater far1; far1.init(&net, &ground); far1.setFill(w.fill());
    far1.update(0, Vec3(30, 0, 60), 0, 15, 0); far1.update(0, o, 0, 15, 0);
    check(std::fabs(far1.depthMM(px, pz) - best) < 0.01f, "a puddle is a place: same depth after a walk, mm", far1.depthMM(px, pz));

    // a tyre through the deepest one
    const double before = w.totalLitres();
    const float still0 = w.fill();
    const float d0 = w.depthMM(px, pz);
    float thrown = 0;
    for (int i = -8; i < 8; ++i) thrown += w.push(Vec3(px, 0, pz + i * 0.25f), Vec3(px, 0, pz + (i + 1) * 0.25f), Vec3(0, 0, 14), 0.21f, WaterHitKind::Tyre, 3);
    const float d1 = w.depthMM(px, pz);
    check(d1 < d0 * 0.6f, "a tyre leaves a track, share of the depth left", d1 / d0);
    check(thrown < d0 * 0.21f * 4.0f, "not more than stood under it, share", thrown / (d0 * 0.21f * 4.0f));
    {
        float at[2]; const int steps[2] = { 4, 40 };             // 4 m in long and in short frames
        for (int k = 0; k < 2; ++k) {
            StreetWater v; v.init(&net, &ground); v.setFill(still0); v.update(0, o, 0, 15, 0);
            const float h = 4.0f / steps[k];
            for (int i = 0; i < steps[k]; ++i) v.push(Vec3(px, 0, pz - 2 + i * h), Vec3(px, 0, pz - 2 + (i + 1) * h), Vec3(0, 0, 14), 0.21f, WaterHitKind::Tyre);
            at[k] = v.depthMM(px, pz);
        }
        check(std::fabs(at[0] - at[1]) < 0.25f * d0, "the track does not depend on the frame rate, mm", at[0] - at[1]);
    }
    check(thrown > 0.2f && !w.hits().empty() && w.hits()[0].who == 3, "and throws water, litres", thrown);
    check(std::fabs(w.totalLitres() - before) < before * 0.002, "none of it is made or lost, litres", w.totalLitres() - before);
    const float still = w.fill();
    run(w, 4, o, 0, 0.0f);
    const float d2 = w.depthMM(px, pz);
    check(d2 > d1 + 0.4f * (d0 - d1), "the track closes in seconds, share back", (d2 - d1) / (d0 - d1));
    check(w.hits().empty(), "hits last one frame", (double)w.hits().size());
    check(w.fill() == still, "ice does not evaporate", w.fill());

    // speed matters: a step against a sprint
    StreetWater s; s.init(&net, &ground); s.setFill(0.9f); s.update(0, o, 0, 15, 0);
    const float slow = s.push(Vec3(px, 0, pz), Vec3(px, 0, pz + 0.1f), Vec3(0, 0, 0.8f), 0.11f, WaterHitKind::Foot);
    StreetWater q; q.init(&net, &ground); q.setFill(0.9f); q.update(0, o, 0, 15, 0);
    const float fast = q.push(Vec3(px, 0, pz), Vec3(px, 0, pz + 0.1f), Vec3(0, 0, 6.0f), 0.11f, WaterHitKind::Foot);
    check(slow < fast * 0.2f, "a slow foot splashes far less than a sprint", fast);

    run(w, 420, o, 0, 20.0f);
    check(w.totalLitres() < 1.0, "it dries in the end, litres left", w.totalLitres());

    // cost
    using clk = std::chrono::steady_clock;
    // Three times over, the best of each frame: another program taking the core
    // for a moment is not the cost of the water.
    const int frames = 600;
    std::vector<double> best3(frames, 1e9);
    double first = 1e9;
    for (int round = 0; round < 3; ++round) {
        StreetWater c; c.init(&net, &ground); c.setFill(0.9f);
        auto t0 = clk::now(); c.update(0.016f, Vec3(0, 0, -40), 34, 15, 3);
        first = std::min(first, std::chrono::duration<double, std::milli>(clk::now() - t0).count());
        for (int f = 0; f < frames; ++f) {
            const float z = -40.0f + f * 0.25f;                // 15 m/s, forty cars and their wheels
            t0 = clk::now();
            c.update(1.0f / 60.0f, Vec3(0, 0, z), 34, 15, 3);
            for (int k = 0; k < 160; ++k) {
                const float x = -6.0f + (k % 8) * 1.6f, zz = z - 30.0f + (k / 8) * 3.0f;
                c.push(Vec3(x, 0, zz), Vec3(x, 0, zz + 0.25f), Vec3(0, 0, 15), 0.21f, WaterHitKind::Tyre);
            }
            best3[f] = std::min(best3[f], std::chrono::duration<double, std::milli>(clk::now() - t0).count());
        }
    }
    double worst = 0, sum = 0;
    for (double ms : best3) { worst = std::max(worst, ms); sum += ms; }
    check(first < 250, "first fill, ms", first);
    check(sum / frames < 2.0, "a frame with forty cars, ms", sum / frames);
    check(worst < 12.0, "the worst frame, ms", worst);

    std::printf("\n%s\n", g_fail ? "FAILED" : "all good");
    return g_fail;
}
