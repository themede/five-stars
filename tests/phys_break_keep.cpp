// =============================================================================
//  phys_break_keep.cpp - the books: nothing is made or lost when a thing comes
//  apart, the pieces are looked after, a save brings them back, and it costs
//  what it may.
//
//  Stage F10 of docs/physics/PLAN.md.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_keep.cpp
//       src\phys\Break.cpp src\phys\BreakNet.cpp src\phys\Shatter.cpp src\phys\PropDef.cpp src\phys\PhysMaterial.cpp
//       src\phys\Collide.cpp src\phys\World.cpp src\phys\Rigid.cpp src\phys\Soft.cpp src\phys\Static.cpp src\phys\Jobs.cpp
// =============================================================================
#include <atomic>
#include <cstdlib>
#include <memory>
#include <new>
#include <atomic>
#include <thread>
#include "phys_break_kit.h"
using namespace pm;
using breakkit::World;

static std::atomic<long> g_news{ 0 };
void* operator new(std::size_t n) { ++g_news; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// In the air with no weight: only the two of them, so what one loses the other has.
static void testMomentum() {
    std::printf("[momentum: a 40 kg ball at 12 m/s into a crate turning in the air]\n");
    World w;
    w.pw.gravity = Vec3();
    const uint32_t id = w.add("crate", Vec3(0, 10, 0), normalize(Quat::rotZ(0.4f) * Quat::rotX(0.3f)));
    RigidBody& c = w.pw.rigids().body(0);
    c.v = Vec3(1.0f, 0.5f, 0);
    c.w = Vec3(0.5f, 2.0f, -1.0f);
    w.addBall(Vec3(0.05f, 10.2f, 1.2f), Vec3(0, 0, -12.0f), 0.12f, 40.0f, PhysMat::Steel);
    const Vec3 at = w.body(0).x;
    Vec3 P0, L0, P, L;
    w.moves(P0, L0, at);
    const float m0 = w.mass();
    float worstP = 0.0f, worstL = 0.0f;
    for (int i = 0; i < 60; ++i) {
        w.step();
        w.moves(P, L, at);
        worstP = std::max(worstP, length(P - P0) / length(P0));
        worstL = std::max(worstL, length(L - L0) / (length(P0) * 0.3f));
    }
    check(w.bw.broken(id) && w.bw.looseCount() > 3, "it came apart, parts", w.bw.looseCount());
    check(worstP < 2.0e-3f, "momentum kept, worst share off", worstP);
    check(worstL < 2.0e-2f, "spin kept, worst share of P at 0.3 m", worstL);
    check(std::fabs(w.mass() / m0 - 1.0f) < 2.0e-3f, "weight kept", w.mass() / m0);
}

static void testHousekeeping() {
    std::printf("[looking after the pieces]\n");
    {
        // A street of windows and crates, all of it broken: far more than there is room for.
        World w;
        w.bw.pool = 48;
        for (int i = 0; i < 12; ++i) w.add(i & 1 ? "window" : "crate", Vec3(2.0f * (float)i, i & 1 ? 0.0f : 4.0f, 0), Quat::rotZ(0.1f + 0.2f * (float)i));
        for (int i = 1; i < 12; i += 2) w.addBall(Vec3(2.0f * (float)i, 1.4f, 0.6f), Vec3(0, 0, -14.0f), 0.04f, 1.0f);
        int most = 0;
        for (int i = 0; i < 480; ++i) { w.step(); most = std::max(most, w.bw.looseCount()); }
        check(most <= 48, "never more loose than there is room for (48)", most);
        check(most >= 40, "and the room is used", most);
    }
    {
        World w;
        w.add("window");
        w.addBall(Vec3(0.12f, 1.52f, 0.5f), Vec3(0, 0, -12.0f), 0.025f, 0.2f);
        w.run(5.0f);
        auto kinds = [&](int& small, int& big) {
            small = big = 0;
            w.bw.each([&](const BreakView& v) { if (v.loose) (v.shard && v.shard->tiny ? small : big)++; });
        };
        int s0, b0, s1, b1;
        kinds(s0, b0);
        for (int i = 0; i < 15 * 60; ++i) { for (int k = 0; k < 4; ++k) w.step(); w.bw.frame(1.0f / 60.0f, Vec3(0, 1.7f, 3), Vec3(0, 0, -1)); }
        kinds(s1, b1);
        check(s0 > 0 && s1 == 0, "slivers gone after a while, there were", s0);
        check(b1 == b0 && b0 > 0, "big ones stay", b1);
        w.bw.farAway = 50.0f;
        w.bw.frame(1.0f / 60.0f, Vec3(0, 1.7f, 80), Vec3(0, 0, -1));
        check(w.bw.looseCount() == b0, "80 m off but in view: they stay", w.bw.looseCount());
        w.bw.frame(1.0f / 60.0f, Vec3(0, 1.7f, 80), Vec3(0, 0, 1));
        check(w.bw.looseCount() == 0, "80 m off and behind: gone", w.bw.looseCount());
    }
}

// A picture of everything there is, to compare.
static std::vector<float> shot(const World& w) {
    std::vector<float> f;
    w.bw.each([&](const BreakView& v) {
        f.push_back((float)v.piece); f.push_back(v.loose ? 1.0f : 0.0f);
        f.push_back(v.pos.x); f.push_back(v.pos.y); f.push_back(v.pos.z);
        f.push_back(v.rot.x); f.push_back(v.rot.y); f.push_back(v.rot.z); f.push_back(v.rot.w);
        if (v.shard) for (const Vec3& c : v.shard->corners) { f.push_back(c.x); f.push_back(c.y); f.push_back(c.z); }
    });
    return f;
}
static void testSave() {
    std::printf("[saved and brought back]\n");
    for (const char* name : { "fence_bay", "window_laminated", "crate" }) {
        World w;
        const bool fence = std::string(name) == "fence_bay";
        const uint32_t id = w.add(name, Vec3(3, name[0] == 'c' ? 5.0f : 0.0f, 1), Quat::rotY(0.4f) * Quat::rotZ(name[0] == 'c' ? 0.3f : 0.0f));
        if (fence) w.addCar(Vec3(3, 0, 5.2f), Vec3(0, 0, -1), 8.33f);
        if (name[0] == 'w') w.addBall(Vec3(3.1f, 1.5f, 1.6f), Vec3(0, 0, -12.0f), 0.025f, 0.2f);
        w.run(fence ? 0.6f : 1.2f);
        const std::string text = w.bw.save(id);
        World v;
        const uint32_t jd = v.add(name, Vec3(3, name[0] == 'c' ? 5.0f : 0.0f, 1), Quat::rotY(0.4f) * Quat::rotZ(name[0] == 'c' ? 0.3f : 0.0f));
        const bool in = v.bw.load(jd, text);
        const std::vector<float> a = shot(w), b = shot(v);
        float off = a.size() == b.size() ? 0.0f : 1e9f;
        for (size_t i = 0; i < std::min(a.size(), b.size()); ++i) off = std::max(off, std::fabs(a[i] - b[i]));
        std::printf("  %s, %d bytes\n", name, (int)text.size());
        check(in && off < 1.0e-5f, "every piece where it was, worst m off", off);
        const std::string again = v.bw.save(jd);
        check(std::count(again.begin(), again.end(), '\n') == std::count(text.begin(), text.end(), '\n'), "saved again: as many lines", (double)std::count(again.begin(), again.end(), '\n'));
        check(!v.bw.load(jd, text.substr(0, text.size() / 2)), "half a save is refused", 1);
        check(v.bw.save(jd) == again, "and changes nothing", v.bw.save(jd) == again);
        v.run(8.0f);
        check(v.awake() == 0 && v.under() < 0.02f, "goes on from there and comes to rest, awake", v.awake());
    }
}

static float fenceLoss(float hz, const Vec3& at, int* loose, float aside = 0.0f) {
    World w;
    w.add("fence_bay", at);
    w.addCar(at + Vec3(aside, 0, 5.2f), Vec3(0, 0, -1), 8.33f);
    float t = 0.0f;
    while (t < 0.9f) {
        // The game's way: a frame at a time, the world takes the steps it needs.
        if (hz > 0.0f) { w.pw.step(1.0f / hz); t += 1.0f / hz; }
        else { w.step(); t += w.pw.stepDt; }
    }
    if (loose) *loose = w.bw.looseCount();
    return 1.0f - w.carSpeed() / 8.33f;
}
static void testAnywhere() {
    std::printf("[any frame rate, any place]\n");
    int n0 = 0;
    const float base = fenceLoss(0.0f, Vec3(), &n0);
    std::printf("    a step at a time: loses %.4f, %d loose\n", base, n0);
    for (float hz : { 30.0f, 60.0f, 144.0f }) {
        int n = 0;
        const float l = fenceLoss(hz, Vec3(), &n);
        std::printf("    %3.0f frames a second: loses %.4f, %d loose\n", hz, l, n);
        check(l > 0.04f && l < 0.20f && std::fabs(l - base) < 0.03f, "speed lost to the fence, share", l);
    }
    // How a board splits is a throw of the dice, and a rounding is enough to
    // throw them again. One run is off by a sixth, so the mean of eight by 6%,
    // which is all of the 8% looked for; the mean of 200 is off by 1.2%.
    const int runs = 200;
    static float one[2 * runs][2];
    std::atomic<int> next{ 0 };
    auto work = [&]() {
        for (int c; (c = next++) < 2 * runs;) {
            const float far = c < runs ? 0.0f : 1000.0f;
            int n = 0;
            one[c][0] = fenceLoss(0.0f, Vec3(far, 0, far), &n, 0.4f * ((float)(c % runs) / (float)(runs - 1) - 0.5f));
            one[c][1] = (float)n;
        }
    };
    std::thread a(work), b(work);
    work();
    a.join();
    b.join();
    float lost[2] = {}, loose[2] = {};
    for (int c = 0; c < 2 * runs; ++c) { lost[c / runs] += one[c][0] / (float)runs; loose[c / runs] += one[c][1] / (float)runs; }
    std::printf("    %d runs here: lose %.4f, %.1f loose; a kilometre away %.4f, %.1f\n", runs, lost[0], loose[0], lost[1], loose[1]);
    check(std::fabs(lost[1] / lost[0] - 1.0f) < 0.08f, "a kilometre east and north: speed lost, against here", lost[1] / lost[0]);
    check(std::fabs(loose[1] / loose[0] - 1.0f) < 0.2f, "                            loose, against here", loose[1] / loose[0]);
}

// The same run several times: the quickest of each step is what it costs, the
// rest is what else the machine was doing.
static void testCost() {
    std::printf("[what it costs]\n");
    std::vector<float> ms;
    std::vector<int> loose;
    for (int k = 0; k < 5; ++k) {
        World w;
        w.add("fence_run");
        w.addCar(Vec3(0, 0, 5.2f), Vec3(0, 0, -1), 13.9f);
        for (int i = 0; i < 480; ++i) {
            if (i == 160) w.car.brake = true;
            w.step();
            if (k == 0) { ms.push_back(w.bw.stats().ms); loose.push_back(w.bw.looseCount()); }
            else ms[(size_t)i] = std::min(ms[(size_t)i], w.bw.stats().ms);
        }
    }
    float worst = 0.0f, after = 0.0f, frame = 0.0f;
    int at = 0;
    for (int i = 0; i < 480; ++i) {
        if (ms[(size_t)i] > worst) { worst = ms[(size_t)i]; at = i; }
        if (i >= 160) after += ms[(size_t)i];
        if (i % 4 == 0) { float f = 0.0f; for (int j = i; j < i + 4; ++j) f += ms[(size_t)j]; frame = std::max(frame, f); }
    }
    std::printf("    worst step %.3f ms at %.3f s, worst frame %.3f ms, %d loose at the end\n", worst, at / 240.0, frame, loose.back());
    check(worst < 4.0f, "the step a car goes through a fence, ms", worst);
    check(after / 320.0f * 4.0f < 0.5f, "a frame while it all comes down, ms", after / 320.0f * 4.0f);

    World w;
    for (int i = 0; i < 100; ++i) {
        w.bw.add(propBuild(i % 3 == 0 ? "fence_run" : i % 3 == 1 ? "bench" : "window"), Vec3(30.0f * (float)(i % 10), 0, 12.0f * (float)(i / 10)));
    }
    w.st.build();
    float quiet = 1e9f;
    for (int i = 0; i < 100; ++i) { w.step(); quiet = std::min(quiet, w.bw.stats().ms); }
    check(quiet < 0.002f, "a hundred standing things nobody touches, ms a step", quiet);
}

static void testNoNews() {
    std::printf("[no allocations when warmed up]\n");
    World w;
    for (int i = 0; i < 6; ++i) w.add("crate", Vec3(1.5f * (float)i, 0.6f, 0), Quat::rotZ(0.3f * (float)i));
    w.add("fence_bay", Vec3(0, 0, -4));
    w.addBall(Vec3(-3, 0.3f, 0), Vec3(1.5f, 0, 0), 0.3f, 30.0f);
    w.run(1.0f);
    const long before = g_news;
    w.run(1.0f);
    check(g_news - before == 0, "news in 240 steps of crates and a ball, nothing breaking", (double)(g_news - before));
}

int main() {
    testMomentum();
    testHousekeeping();
    testSave();
    testAnywhere();
    testNoNews();
    testCost();
    std::printf(g_fail ? "\n%d FAILED\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
