// =============================================================================
//  phys_city.cpp - a thousand things falling on the city at once.
//
//  Stage F3 of docs/physics/PLAN.md: the static world of the real district
//  (Greenwich Village, every block and facade the renderer draws, in cells),
//  and a thousand bodies - boxes, balls, capsules - dropped over it: eight
//  hundred scattered over the whole district and two hundred in one heap on
//  the plaza. Each check prints the number it judged:
//
//    * finding the pairs (the grid and the islands) costs under 0.5 ms an
//      outer step with all thousand awake;
//    * nothing ends under the ground or inside a building;
//    * boxes and capsules sleep within 15 s; balls that bounced off roofs
//      roll on down the streets a while longer, and sleep within 40 s;
//    * the cell trees and the kerb lines answer exactly what a linear pass
//      over every shape would; moving one box rebuilds one cell, not the
//      city; a cell taken out and put back answers as before.
//
//  The world's headers include the renderer's, which include Vulkan's: the
//  SDK's Include folder is needed (tools\phys\ctest.js adds it itself).
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_city.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       src\world\City.cpp src\world\Roads.cpp src\world\Sidewalks.cpp
//       src\world\Ground.cpp src\world\Water.cpp
//       /I src /I "%VULKAN_SDK%\Include" /Fobuild\tobj\ /Fe:build\phys_city.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include "phys_citydrop.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-62s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-62s %.6g\n", what, got);
}

static citydrop::Rng g_rng;
static float frange(float a, float b) { return g_rng.range(a, b); }
using citydrop::loadCity;
using citydrop::lowestPoint;
using citydrop::sdStatic;

// Where everything is fifteen seconds after the drop.
static void report(const RigidSet& rs, const StaticWorld& world, std::vector<int>& cand) {
    float lowest = 1e9f, deepest = 0.0f;
    int inside = 0, awake = 0;
    for (int k = 0; k < rs.bodyCount(); ++k) {
        const RigidBody& b = rs.body(k);
        if (b.awake) {
            ++awake;
            std::printf("        awake at 15 s: #%d %s at (%.2f %.2f %.2f) v %.3f w %.3f\n", k,
                        b.shape == RigidShapeKind::Box ? "box" : b.shape == RigidShapeKind::Sphere ? "ball" : "capsule",
                        b.x.x, b.x.y, b.x.z, length(b.v), length(b.w));
        }
        lowest = std::min(lowest, lowestPoint(b));
        cand.clear();
        world.query(b.x, b.x, cand);
        for (int s : cand) {
            const float d = sdStatic(world.shape(s), b.x);
            deepest = std::max(deepest, -d);
            if (d < -0.02f) ++inside;
        }
    }
    check(lowest > -0.02f, "lowest point of any body at 15 s (the ground is 0), m", lowest);
    check(inside == 0, "bodies whose centre is inside a building at 15 s", inside);
    std::printf("        deepest centre inside a building %.4f m, %d still awake at 15 s\n", deepest, awake);
}

static void testThousand(const City& city) {
    std::printf("[a thousand bodies dropped on the city]\n");
    StaticWorld world;
    Vec3 lo, hi;
    loadCity(city, world, lo, hi);
    world.build();
    std::printf("        %d static boxes in %d cells of %.0f m, district %.0f x %.0f m\n", world.count(),
                world.cellCount() - 1, world.cellSize, hi.x - lo.x, hi.z - lo.z);
    PhysWorld pw;
    pw.init(&world, -1);
    RigidSet& rs = pw.rigids();
    std::vector<int> cand;
    citydrop::dropThousand(world, lo, hi, rs, g_rng);
    double broadSum = 0.0, broadWorst = 0.0, stepSum = 0.0;
    int broadN = 0;
    int sleptAt = -1, solidsSleptAt = -1;
    const int steps = 240 * 40;
    for (int i = 0; i < steps; ++i) {
        const auto t0 = std::chrono::steady_clock::now();
        pw.stepOnce();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (i >= 24 && i < 240) {               // all awake and falling: the first second
            broadSum += pw.stats().broadMs;
            broadWorst = std::max(broadWorst, pw.stats().broadMs);
            stepSum += ms;
            ++broadN;
        }
        if (sleptAt < 0 && pw.stats().awakeRigid == 0) sleptAt = i;
        if (solidsSleptAt < 0 && (i % 24) == 0) {
            int moving = 0;
            for (int k = 0; k < rs.bodyCount(); ++k)
                if (rs.body(k).awake && rs.body(k).shape != RigidShapeKind::Sphere) ++moving;
            if (moving == 0) solidsSleptAt = i;
        }
        if (i == 240 * 15 - 1) report(rs, world, cand);
    }
    const double broadAvg = broadSum / broadN;
    std::printf("        first second, %d threads: pairs %.3f ms, the whole outer step %.2f ms (%.1f ms per 60 Hz frame)\n",
                pw.jobs().workers() + 1, broadAvg, stepSum / broadN, 4.0 * stepSum / broadN);
    check(broadAvg < 0.5, "finding pairs and islands, ms per outer step (all awake)", broadAvg);
    check(broadWorst < 1.5, "... its worst step, ms", broadWorst);
    check(solidsSleptAt > 0 && solidsSleptAt < 240 * 15, "boxes and capsules all asleep by, s", solidsSleptAt / 240.0);
    check(sleptAt > 0, "everything asleep by (balls roll on down the streets), s", sleptAt / 240.0);
    pw.shutdown();
}

static void testCells(const City& city) {
    std::printf("[the static world by cells]\n");
    StaticWorld world;
    Vec3 lo, hi;
    loadCity(city, world, lo, hi);
    world.build();
    // Queries against a linear pass over every shape.
    std::vector<int> a, b;
    int wrong = 0;
    for (int i = 0; i < 2000; ++i) {
        const Vec3 c(frange(lo.x, hi.x), frange(0.0f, 30.0f), frange(lo.z, hi.z));
        const Vec3 e(frange(0.1f, 8.0f), frange(0.1f, 8.0f), frange(0.1f, 8.0f));
        a.clear();
        world.query(c - e, c + e, a);
        b.clear();
        for (int s = 0; s < world.count(); ++s) {
            const StaticShape& sh = world.shape(s);
            if (world.enabled(s) && sh.lo.x <= c.x + e.x && sh.hi.x >= c.x - e.x && sh.lo.y <= c.y + e.y &&
                sh.hi.y >= c.y - e.y && sh.lo.z <= c.z + e.z && sh.hi.z >= c.z - e.z)
                b.push_back(s);
        }
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        if (a != b) ++wrong;
    }
    check(wrong == 0, "2000 random queries that differ from a linear pass", wrong);
    // Kerb lines: 400 short edges over the district, asked the same way.
    for (int i = 0; i < 400; ++i) {
        StaticEdge e;
        e.a = Vec3(frange(lo.x, hi.x), 0.15f, frange(lo.z, hi.z));
        e.b = e.a + Vec3(frange(-12.0f, 12.0f), 0.0f, frange(-12.0f, 12.0f));
        world.addEdge(e);
    }
    world.build();
    int wrongEdges = 0;
    for (int i = 0; i < 1000; ++i) {
        const Vec3 c(frange(lo.x, hi.x), 0.15f, frange(lo.z, hi.z));
        const Vec3 e(frange(0.2f, 6.0f), 0.5f, frange(0.2f, 6.0f));
        a.clear();
        world.queryEdges(c - e, c + e, a);
        b.clear();
        for (int k = 0; k < (int)world.edges().size(); ++k) {
            const StaticEdge& g = world.edges()[(size_t)k];
            const Vec3 glo = minV(g.a, g.b), ghi = maxV(g.a, g.b);
            if (glo.x <= c.x + e.x && ghi.x >= c.x - e.x && glo.z <= c.z + e.z && ghi.z >= c.z - e.z) b.push_back(k);
        }
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        if (a != b) ++wrongEdges;
    }
    check(wrongEdges == 0, "1000 kerb-line queries that differ from a linear pass", wrongEdges);
    // Moving one box rebuilds its cell only.
    const StaticShape s0 = world.shape(0);
    world.moveBox(0, s0.c + Vec3(0.5f, 0, 0), s0.h);
    const auto t0 = std::chrono::steady_clock::now();
    world.build();
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    check(world.cellsBuiltLastTime() == 1, "cells rebuilt after moving one box", world.cellsBuiltLastTime());
    std::printf("        that rebuild took %.3f ms\n", ms);
    // A cell taken out answers nothing; loaded again it answers as before.
    int ix, iz;
    world.cellOf(s0.c, ix, iz);
    const float cs = world.cellSize;
    const Vec3 clo((float)ix * cs + 1.0f, 0.0f, (float)iz * cs + 1.0f), chi = clo + Vec3(cs - 2.0f, 60.0f, cs - 2.0f);
    a.clear();
    world.query(clo, chi, a);
    std::vector<StaticShape> kept;
    for (int si : a) kept.push_back(world.shape(si));
    world.removeCell(ix, iz);
    world.build();
    b.clear();
    world.query(clo, chi, b);
    int leftover = 0;
    for (int si : b) {
        int jx, jz;
        world.cellOf((world.shape(si).lo + world.shape(si).hi) * 0.5f, jx, jz);
        if (jx == ix && jz == iz) ++leftover;
    }
    check(leftover == 0, "shapes of a removed cell still answering", leftover);
    for (const StaticShape& s : kept) {
        int jx, jz;
        world.cellOf((s.lo + s.hi) * 0.5f, jx, jz);
        if (jx != ix || jz != iz) continue;
        if (s.kind == StaticKind::OBox) world.addOBox(s.c, s.h, s.q);
        else world.addBox(s.c, s.h);
    }
    world.build();
    b.clear();
    world.query(clo, chi, b);
    check(b.size() == a.size(), "the cell loaded again: shapes answering (as many as before)", (double)b.size());
}

int main() {
    City city;
    city.buildGreenwichVillage();
    testThousand(city);
    testCells(city);
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
