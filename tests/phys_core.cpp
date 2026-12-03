// =============================================================================
//  phys_core.cpp - does the physics core keep its promises?
//
//  Stage F1 of docs/physics/PLAN.md. Each check prints the number it judged:
//
//    * a rigid pendulum keeps its energy (XPBD with small sub steps should
//      lose very little, and must never GAIN any);
//    * a chain carrying a weight a hundred times heavier than its links
//      hangs still, and one a thousand times heavier stays bounded - the
//      mass ratio that breaks iterative solvers;
//    * a lattice cube dropped on the ground comes to rest and STAYS there:
//      nodes creeping a millimetre a minute would be a car sinking into
//      the road over a session;
//    * a beam below its yield force springs back, above it flows for good,
//      and the work it absorbs is exactly force times flow;
//    * a beam past its break strain tears and says so;
//    * one thread and eight threads give the same answer bit for bit;
//    * a step allocates nothing once warmed up.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_core.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_core.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <new>
#include <vector>
#include "../src/phys/World.h"

using namespace pm;

// ---- counting allocations -------------------------------------------------
static std::atomic<long long> g_allocs{ 0 };
void* operator new(size_t n) {
    g_allocs.fetch_add(1, std::memory_order_relaxed);
    void* p = std::malloc(n ? n : 1);
    if (!p) throw std::bad_alloc();
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-58s %.6g\n", what, got);
}

// ---------------------------------------------------------------------------
static float potential(const SoftBody& b, float g) {
    float e = 0.0f;
    for (size_t i = 0; i < b.x.size(); ++i) e += b.nmass[i] * g * b.x[i].y;
    return e;
}

static void testPendulum() {
    std::printf("[pendulum]\n");
    StaticWorld world;
    world.setNoGround();
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    b.clear();
    b.addNode(Vec3(0, 0, 0), 1.0f, 0.0f, 0, NodePinned);
    b.addNode(Vec3(1, 0, 0), 2.0f, 0.0f, 0, 0);
    BeamSpec s; s.a = 0; s.b = 1; s.k = 5.0e6f;
    b.addBeam(s);
    b.finalize();
    b.canSleep = false;
    b.collideWorld = false;
    pw.add(&b);
    const float g = 9.81f;
    const float e0 = b.kineticEnergy() + potential(b, g) + b.elasticEnergy();
    float worstGain = 0.0f, eMin = e0;
    // Energy measured relative to the bottom of the swing, so "1%" means 1%
    // of the energy actually swinging and not of an arbitrary zero.
    const float swing = 2.0f * g * 1.0f;   // m g L
    for (int i = 0; i < 2400; ++i) {
        pw.stepOnce();
        const float e = b.kineticEnergy() + potential(b, g) + b.elasticEnergy();
        worstGain = std::max(worstGain, (e - e0) / swing);
        eMin = std::min(eMin, e);
    }
    const float e1 = b.kineticEnergy() + potential(b, g) + b.elasticEnergy();
    const float lost = (e0 - e1) / swing;
    // XPBD loses energy at first order in the sub step; at 1920 Hz that is
    // under a percent of the swing a second, which nobody can see in a door
    // or a falling body. Below that the float positions themselves are the
    // limit (measured: 32 sub steps came out at +-1.7% either way).
    check(lost / 10.0f < 0.01f, "energy lost per second, share of m g L", lost / 10.0f);
    check(worstGain < 1.0e-3f, "never gains energy, worst gain share", worstGain);
    check(std::fabs(length(b.x[1] - b.x[0]) - 1.0f) < 2.0e-3f, "rod length held, m",
          length(b.x[1] - b.x[0]));
    pw.shutdown();
}

// Ten light links (0.1 kg) under a pinned top, a heavy weight at the bottom.
// Returns the stretch after 6 s and the fastest node in the last second.
static void hangChain(float ratio, float& stretch, float& speed, bool& finite) {
    StaticWorld world;
    world.setNoGround();
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    b.clear();
    const int links = 10;
    b.addNode(Vec3(0, 0, 0), 0.1f, 0.0f, 0, NodePinned);
    for (int i = 1; i <= links; ++i)
        b.addNode(Vec3(0, -0.1f * (float)i, 0), i == links ? 0.1f * ratio : 0.1f, 0.0f, 0, 0);
    for (int i = 0; i < links; ++i) {
        BeamSpec s; s.a = i; s.b = i + 1; s.k = 1.0e8f; s.c = 30.0f;
        b.addBeam(s);
    }
    b.finalize();
    b.canSleep = false;
    b.collideWorld = false;
    pw.add(&b);
    speed = 0.0f;
    for (int i = 0; i < 240 * 6; ++i) {
        pw.stepOnce();
        if (i >= 240 * 5) speed = std::max(speed, b.maxSpeed());   // the last second
    }
    stretch = length(b.x[(size_t)links] - b.x[0]) / (0.1f * (float)links) - 1.0f;
    finite = true;
    for (const Vec3& p : b.x) finite &= std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
    pw.shutdown();
}

static void testChain() {
    // One XPBD pass per sub step makes a beam between light nodes no stiffer
    // than about m / (2 h^2), whatever its k: 0.1 kg links at 1920 Hz give
    // ~1.8e5 N/m. A weight a hundred times heavier still hangs still on that;
    // a thousand times heavier bobs on it like on a spring (period ~0.5 s),
    // which is why the car lattice keeps neighbouring node masses within
    // 1:20 (PLAN 5.1). The 1:1000 chain is asked only to stay bounded.
    std::printf("[chain 1:100 stands, 1:1000 stays bounded]\n");
    float stretch, speed;
    bool finite;
    hangChain(100.0f, stretch, speed, finite);
    check(std::fabs(stretch) < 0.005f, "1:100 stretch", stretch);
    check(speed < 0.01f, "1:100 fastest node over the last second, m/s", speed);
    check(finite, "1:100 no NaN", finite ? 1.0 : 0.0);
    hangChain(1000.0f, stretch, speed, finite);
    check(std::fabs(stretch) < 0.06f, "1:1000 stretch stays under 6%", stretch);
    check(speed < 1.0f, "1:1000 fastest node over the last second, m/s", speed);
    check(finite, "1:1000 no NaN", finite ? 1.0 : 0.0);
}

// A cube of n^3 nodes, spacing d, every neighbour within the diagonal joined.
static void buildCube(SoftBody& b, const Vec3& corner, int n, float d, float nodeMass, float k,
                      float yieldF = 0.0f) {
    b.clear();
    for (int z = 0; z < n; ++z)
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
                b.addNode(corner + Vec3((float)x * d, (float)y * d, (float)z * d), nodeMass, 0.02f, 0,
                          NodeSurface);
    const float reach = d * 1.75f;
    for (int i = 0; i < b.nodeCount(); ++i)
        for (int j = i + 1; j < b.nodeCount(); ++j) {
            const float l = length(b.x[(size_t)j] - b.x[(size_t)i]);
            if (l > reach) continue;
            BeamSpec s; s.a = i; s.b = j; s.k = k; s.c = 40.0f;
            s.yieldC = yieldF; s.yieldT = yieldF * 1.5f;
            b.addBeam(s);
        }
    b.finalize();
}

static void testRest() {
    std::printf("[a lattice cube at rest]\n");
    StaticWorld world;
    world.setGround(0.0f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    buildCube(b, Vec3(-0.25f, 0.20f, -0.25f), 3, 0.25f, 4.0f, 2.0e6f);
    b.canSleep = false;
    pw.add(&b);
    for (int i = 0; i < 240 * 2; ++i) pw.stepOnce();
    std::vector<Vec3> settled = b.x;
    float lowest = 1e9f;
    for (int i = 0; i < 240 * 60; ++i) {
        pw.stepOnce();
        for (size_t k = 0; k < b.x.size(); ++k) lowest = std::min(lowest, b.x[k].y - b.radius[k]);
    }
    float drift = 0.0f;
    for (size_t k = 0; k < b.x.size(); ++k) drift = std::max(drift, length(b.x[k] - settled[k]));
    check(drift < 1.0e-3f, "60 s without sleep: worst node drift, m", drift);
    check(lowest > -0.005f, "never sinks into the ground, lowest m", lowest);
    check(b.plasticWork() == 0.0f, "no beam yields at rest, J", b.plasticWork());

    // ... and the sleeping version goes to sleep and costs nothing.
    SoftBody c;
    buildCube(c, Vec3(2.0f, 0.20f, -0.25f), 3, 0.25f, 4.0f, 2.0e6f);
    pw.add(&c);
    int asleepAt = -1;
    for (int i = 0; i < 240 * 5; ++i) {
        pw.stepOnce();
        if (asleepAt < 0 && !c.awake()) asleepAt = i;
    }
    check(asleepAt > 0 && asleepAt < 240 * 3, "falls asleep within 3 s, s", asleepAt / 240.0);
    pw.shutdown();
}

static void testYield() {
    std::printf("[yield and flow]\n");
    StaticWorld world;
    world.setNoGround();
    world.build();
    auto column = [&](float load, float& restOut, float& workOut, float& rest0) {
        PhysWorld pw;
        pw.init(&world, 0);
        SoftBody b;
        b.clear();
        b.addNode(Vec3(0, 0, 0), 1.0f, 0.0f, 0, NodePinned);
        b.addNode(Vec3(0, 1, 0), load / 9.81f, 0.0f, 0, 0);
        BeamSpec s; s.a = 0; s.b = 1; s.k = 1.0e6f; s.c = 200.0f;
        s.yieldC = 100.0f; s.yieldT = 100.0f;
        b.addBeam(s);
        b.finalize();
        b.canSleep = false;
        b.collideWorld = false;
        pw.add(&b);
        for (int i = 0; i < 120; ++i) pw.stepOnce();
        restOut = b.beams[0].rest;
        rest0 = b.beams[0].rest0;
        workOut = b.plasticWork();
        pw.shutdown();
    };
    float r, wk, r0;
    column(49.0f, r, wk, r0);
    check(r == r0, "49 N on a 100 N beam: rest length unchanged, m", r);
    const float elastic = 49.0f / 1.0e6f;
    column(196.0f, r, wk, r0);
    check(r < 0.9f * r0, "196 N on a 100 N beam: it flows, rest m", r);
    const float expect = 100.0f * (r0 - r);
    check(std::fabs(wk - expect) < 0.02f * expect, "plastic work = yield x flow, J", wk);
    (void)elastic;

    // Hardening: the same overload flows less once the metal is work hardened.
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    b.clear();
    b.addNode(Vec3(0, 0, 0), 1.0f, 0.0f, 0, NodePinned);
    b.addNode(Vec3(0, 1, 0), 150.0f / 9.81f, 0.0f, 0, 0);
    BeamSpec s; s.a = 0; s.b = 1; s.k = 1.0e6f; s.c = 200.0f;
    s.yieldC = 100.0f; s.yieldT = 100.0f; s.harden = 4.0f;
    b.addBeam(s);
    b.finalize();
    b.canSleep = false; b.collideWorld = false;
    pw.add(&b);
    for (int i = 0; i < 480; ++i) pw.stepOnce();
    const float flowed = b.beams[0].rest0 - b.beams[0].rest;
    check(flowed > 0.05f && flowed < 0.25f, "hardening beam stops flowing, m flowed", flowed);
    check(b.maxSpeed() < 0.05f, "and comes to rest, m/s", b.maxSpeed());
    pw.shutdown();
}

static void testBreak() {
    std::printf("[tearing]\n");
    StaticWorld world;
    world.setNoGround();
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    b.clear();
    b.addNode(Vec3(0, 0, 0), 1.0f, 0.0f, 0, NodePinned);
    b.addNode(Vec3(0, -0.5f, 0), 50.0f, 0.0f, 3, 0);
    b.setGroupCount(4);
    BeamSpec s; s.a = 0; s.b = 1; s.k = 1.0e6f; s.kind = BeamKind::Latch; s.group = 3;
    s.yieldT = 300.0f; s.yieldC = 300.0f; s.breakStrain = 0.10f;
    b.addBeam(s);
    b.finalize();
    b.canSleep = false; b.collideWorld = false;
    pw.add(&b);
    int brokeAt = -1;
    for (int i = 0; i < 480 && brokeAt < 0; ++i) {
        pw.stepOnce();
        if (b.beams[0].broken) brokeAt = i;
    }
    check(brokeAt >= 0, "490 N on a 300 N latch tears it, s", brokeAt / 240.0);
    check(b.breaks().size() == 1 && b.breaks()[0].kind == BeamKind::Latch &&
          b.breaks()[0].group == 3, "the break is reported with its group", (double)b.breaks().size());
    check(b.group(3).broken == 1, "group stats count it", b.group(3).broken);
    for (int i = 0; i < 60; ++i) pw.stepOnce();
    check(b.x[1].y < -1.0f, "and the weight falls free, y", b.x[1].y);
    pw.shutdown();
}

// Twenty cubes over a staircase of boxes, run with a given number of workers.
// A cube that starts half buried in a block - a car spawned into a wall, a
// node a bigger body pushed through. It has to climb out, not be fired out.
static void testEmbedded() {
    std::printf("[a lattice that starts half inside a block]\n");
    StaticWorld world;
    world.setGround(0.0f);
    world.addBox(Vec3(0.0f, 0.5f, 0.0f), Vec3(1.0f, 0.5f, 1.0f));    // top at 1.0
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    buildCube(b, Vec3(-0.15f, 0.85f, -0.15f), 3, 0.15f, 1.0f, 8.0e5f, 900.0f);   // bottom row 15 cm in
    pw.add(&b);
    float fastest = 0.0f;
    for (int i = 0; i < 240 * 2; ++i) {
        pw.stepOnce();
        fastest = std::max(fastest, b.maxSpeed());
    }
    float lowest = 1e9f;
    for (const Vec3& p : b.x) lowest = std::min(lowest, p.y);
    check(fastest < 3.0f, "fastest node while climbing out, m/s", fastest);
    check(lowest > 1.0f - 0.03f, "out and resting on top, lowest node m", lowest);
    float strain = 0.0f;
    for (const Beam& bm : b.beams) strain = std::max(strain, std::fabs(bm.rest - bm.rest0) / bm.rest0);
    std::printf("        plastic work %.2f J\n", b.plasticWork());
    check(strain < 0.01f, "and it did not bend itself doing it, worst plastic strain", strain);
    pw.shutdown();
}

static void pile(int workers, std::vector<Vec3>& out, long long* allocsDuring) {
    StaticWorld world;
    world.setGround(0.0f);
    for (int i = 0; i < 6; ++i)
        world.addBox(Vec3(-3.0f + (float)i, 0.15f * (float)(i + 1), 0.0f),
                     Vec3(0.5f, 0.15f * (float)(i + 1), 3.0f));
    world.addCapsule(Vec3(1.5f, 0.0f, -1.5f), Vec3(1.5f, 2.0f, -1.5f), 0.08f);
    world.addOBox(Vec3(-1.0f, 0.4f, 2.0f), Vec3(1.0f, 0.1f, 0.6f), Quat::rotZ(0.4f));
    world.build();
    PhysWorld pw;
    pw.init(&world, workers);
    std::vector<SoftBody> cubes(20);
    for (int i = 0; i < 20; ++i) {
        // Above the tallest step (top 1.8 m): the pile is about landing, the
        // half-buried start has a test of its own.
        buildCube(cubes[(size_t)i], Vec3(-3.5f + 0.37f * (float)i, 2.0f + 0.13f * (float)(i % 5),
                                         -2.5f + 0.26f * (float)i), 3, 0.15f, 1.0f, 8.0e5f, 900.0f);
        cubes[(size_t)i].setVelocity(Vec3(0.6f * (float)((i % 3) - 1), -2.0f, 1.1f),
                                     Vec3(0.0f, 1.0f, 2.0f), cubes[(size_t)i].centerOfMass());
        pw.add(&cubes[(size_t)i]);
    }
    for (int i = 0; i < 240; ++i) pw.stepOnce();
    const long long a0 = g_allocs.load();
    for (int i = 0; i < 480; ++i) pw.stepOnce();
    if (allocsDuring) *allocsDuring = g_allocs.load() - a0;
    out.clear();
    for (auto& c : cubes) for (const Vec3& p : c.x) out.push_back(p);
    pw.shutdown();
}

static void testThreads() {
    std::printf("[threads]\n");
    std::vector<Vec3> one, many;
    long long allocs = -1;
    pile(0, one, nullptr);
    pile(8, many, &allocs);
    bool same = one.size() == many.size();
    for (size_t i = 0; same && i < one.size(); ++i)
        same = std::memcmp(&one[i], &many[i], sizeof(Vec3)) == 0;
    check(same, "1 thread and 8 threads agree bit for bit", same ? 1.0 : 0.0);
    check(allocs == 0, "allocations during 480 warmed up steps", (double)allocs);
    // and they landed somewhere sensible
    float lowest = 1e9f;
    for (const Vec3& p : one) lowest = std::min(lowest, p.y);
    check(lowest > -0.03f, "nothing fell through the ground or a step, lowest m", lowest);
}

static void testTiming() {
    std::printf("[cost]\n");
    StaticWorld world;
    world.setGround(0.0f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    SoftBody b;
    // 6x4x10 = 240 nodes, about the size of a car lattice.
    b.clear();
    for (int z = 0; z < 10; ++z)
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 6; ++x)
                b.addNode(Vec3((float)x * 0.3f, 0.3f + (float)y * 0.3f, (float)z * 0.4f), 5.6f, 0.03f, 0,
                          NodeSurface);
    for (int i = 0; i < b.nodeCount(); ++i)
        for (int j = i + 1; j < b.nodeCount(); ++j)
            if (length(b.x[(size_t)j] - b.x[(size_t)i]) < 0.66f) {
                BeamSpec s; s.a = i; s.b = j; s.k = 3.0e6f; s.c = 60.0f; s.yieldC = 2.0e4f;
                s.yieldT = 3.0e4f;
                b.addBeam(s);
            }
    b.finalize();
    b.canSleep = false;
    b.setVelocity(Vec3(0, -3.0f, 0));
    pw.add(&b);
    for (int i = 0; i < 60; ++i) pw.stepOnce();
    // Best of three seconds: the machine is shared with the game, the
    // compiler and other sessions, and the slowest second measures them.
    double perFrame = 1e9;
    for (int run = 0; run < 3; ++run) {
        double ms = 0.0;
        const int steps = 240;
        for (int i = 0; i < steps; ++i) { pw.step(1.0f / 240.0f); ms += pw.stats().stepMs; }
        perFrame = std::min(perFrame, ms / steps * 4.0);   // 4 outer steps per 60 Hz frame
    }
    std::printf("        %d nodes, %d beams, 8 sub steps\n", b.nodeCount(), b.beamCount());
    check(perFrame < 0.5, "awake car-sized lattice, ms per 60 Hz frame, one core", perFrame);
    pw.shutdown();
}

int main() {
    testPendulum();
    testChain();
    testRest();
    testYield();
    testBreak();
    testEmbedded();
    testThreads();
    testTiming();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
