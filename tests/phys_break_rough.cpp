//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_rough.cpp
//       src\phys\Break.cpp src\phys\BreakNet.cpp src\phys\Shatter.cpp src\phys\PropDef.cpp src\phys\PhysMaterial.cpp
//       src\phys\Collide.cpp src\phys\World.cpp src\phys\Rigid.cpp src\phys\Soft.cpp src\phys\Static.cpp src\phys\Jobs.cpp
#include "phys_break_kit.h"
#include <atomic>
#include <cstring>
#include <thread>
using namespace pm;
using breakkit::World;
static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// Nothing that gives may first be a wall: whatever breaks takes its share, it
// does not stop a car dead between one step and the next.
static void testNoWalls() {
    std::printf("[no car stopped dead: 16 ways into each thing at each speed]\n");
    static const char* const props[] = { "fence_bay", "fence_run", "picket_fence", "brick_wall", "bench" };
    static const float speeds[] = { 4.0f, 8.33f, 14.0f, 30.0f };
    static float one[5 * 4 * 16];                       // the most of its speed it lost in one step
    std::atomic<int> next{ 0 };
    auto work = [&]() {
        for (int c; (c = next++) < 5 * 4 * 16;) {
            const int k = c % 16;
            const float v = speeds[c / 16 % 4], yaw = 0.15f * (float)(k % 3 - 1), x = -0.75f + 0.1f * (float)k;
            World w;
            w.add(props[c / 64]);
            const Vec3 dir = rotate(Quat::rotY(yaw), Vec3(0, 0, -1));
            w.addCar(Vec3(x, 0, 0) - dir * 2.8f, dir, v);
            for (int i = 0; i < (int)(240.0f * (3.0f / v + 0.15f)); ++i) {
                const float had = w.carSpeed();
                w.step();
                one[c] = std::max(one[c], (had - w.carSpeed()) / v);
            }
        }
    };
    std::thread a(work), b(work);                       // each world by itself; the suite runs others beside us
    work();
    a.join();
    b.join();
    int all = 0;
    for (int p = 0; p < 5; ++p) {
        std::printf("    %-14s", props[p]);
        for (int s = 0; s < 4; ++s) {
            const float* o = one + (p * 4 + s) * 16;
            const int dead = (int)std::count_if(o, o + 16, [](float x) { return x > 0.3f; });
            std::printf("  %4.1f m/s: %2d (%.2f)", speeds[s], dead, *std::max_element(o, o + 16));
            all += dead;
        }
        std::printf("\n");
    }
    check(all == 0, "stopped by more than 30% in one step, of 320", all);
}

// A heavy ball at everything, not in the middle: what is hit in two places at
// once and does not look like a car.
static void testBall() {
    std::printf("[800 kg in a ball of 0.6 m at 12 m/s]\n");
    int dead = 0, n = 0;
    for (const char* prop : { "fence_bay", "picket_fence", "brick_wall", "bench" })
        for (int k = 0; k < 8; ++k, ++n) {
            World w;
            w.add(prop);
            const int b = w.addBall(Vec3(-0.7f + 0.2f * (float)k, 0.5f, 1.5f), Vec3(0, 0, -12.0f), 0.3f, 800.0f);
            float one = 0.0f;
            for (int i = 0; i < 72; ++i) {
                const float had = length(w.body(b).v);
                w.step();
                one = std::max(one, (had - length(w.body(b).v)) / 12.0f);
            }
            dead += one > 0.3f;
        }
    check(dead == 0, "stopped by more than 30% in one step, of 32", dead);
}

// Everything at once: nobody waits his turn being a wall.
static void testMany() {
    std::printf("[sixty windows and sixty crates hit in one step]\n");
    World w;
    std::vector<uint32_t> ids;
    std::vector<int> balls;
    for (int i = 0; i < 60; ++i) {
        ids.push_back(w.add("window", Vec3(3.0f * (float)i, 0, 0)));
        balls.push_back(w.addBall(Vec3(3.0f * (float)i, 1.2f, 0.5f), Vec3(0, 0, -15), 0.12f, 10.0f));
    }
    for (int i = 0; i < 24; ++i) w.step();
    int whole = 0, back = 0;
    for (uint32_t id : ids) whole += !w.bw.broken(id);
    for (int b : balls) back += w.body(b).v.z > -7.0f;
    std::printf("    worst step %.2f ms\n", w.worst);
    check(whole == 0, "windows still whole", whole);
    check(back == 0, "balls that a pane stopped", back);
}

static int lift(World& w, const Vec3& at, const Vec3& half, const Vec3& v) {
    RigidBody b;
    b.half = half;
    b.x = at;
    b.v = v;
    b.friction = 0.8f;
    b.kinematic = true;
    b.invMass = 0.0f;
    b.invI = Vec3();
    return w.pw.rigids().addBody(b);
}

static void testAir() {
    std::printf("[what flies or rides is not at rest]\n");
    World w;                                            // a nicked crate let go at the top of a slow throw
    const uint32_t id = w.add("crate", Vec3(0, 3.0f, 0));
    w.bw.strike({ Vec3(0, 3.3f, 0.3f), Vec3(0, 0, -1), 8.0f, 9.0f, 0.4f, 6.0e4f });
    float y = 9.0f;
    w.run(1.5f);
    w.bw.each([&](const BreakView& v) { if (v.id == id) y = std::min(y, v.pos.y); });
    check(y < 0.6f, "a crate that was kicked in the air comes down, m", y);

    for (const bool up : { false, true })
        for (const bool nicked : { false, true }) {
            World v;
            const Vec3 go = up ? Vec3(0, 0.3f, 0) : Vec3(0.4f, 0, 0);
            const int b = lift(v, Vec3(0, 0.5f, 0), Vec3(1.5f, 0.1f, 1.5f), Vec3());
            const uint32_t c = v.add("crate", Vec3(0, 0.61f, 0));
            v.run(0.5f);
            if (nicked) v.bw.strike({ Vec3(0, 1.0f, 0.3f), Vec3(0, 0, -1), 8.0f, 9.0f, 0.4f, 6.0e4f });
            v.run(1.0f);
            Vec3 from, to;
            auto where = [&](Vec3& p) { v.bw.each([&](const BreakView& e) { if (e.id == c && e.piece == 0) p = e.pos; }); };
            where(from);
            const Vec3 bed = v.body(b).x;
            v.pw.rigids().body(b).v = go;
            for (int i = 0; i < v.pw.rigids().bodyCount(); ++i) v.pw.rigids().wakeGroup(v.body(i).group);     // whoever starts a lift does that
            v.run(8.0f);
            where(to);
            const Vec3 rode = to - from, went = v.body(b).x - bed;
            char what[80];
            std::snprintf(what, sizeof what, "%s crate on a %s, left behind by, m", nicked ? "a kicked" : "a whole", up ? "lift" : "cart");
            check(length(rode - went) < 0.15f && length(went) > 2.0f, what, length(rode - went));
        }
}

// Somebody walking is no car.
static void testWalker() {
    std::printf("[a capsule the game walks about]\n");
    for (const char* prop : { "fence_bay", "door", "chair" })
        for (const float kg : { 80.0f, 1500.0f }) {
            World w;
            const uint32_t id = w.add(prop);
            RigidBody b;
            b.shape = RigidShapeKind::Capsule;
            b.radius = 0.3f;
            b.half = Vec3(0.3f, 0.6f, 0.3f);
            b.x = Vec3(0.1f, 0.95f, 1.0f);
            b.v = Vec3(0, 0, kg < 100.0f ? -1.5f : -6.0f);
            b.kinematic = true;
            b.invMass = 0.0f;
            b.invI = Vec3();
            const int me = w.pw.rigids().addBody(b);
            if (kg > 100.0f) w.bw.massOf = [me, kg](int i) { return i == me ? kg : 0.0f; };
            // The walker leans in by 10 cm, which is where the game stops him.
            for (int i = 0; i < (kg < 100.0f ? 127 : 60); ++i) {
                w.pw.rigids().body(me).x += b.v * w.pw.stepDt;
                w.pw.rigids().wakeGroup(w.body(me).group);
                w.step();
            }
            std::printf("    %-10s %5.0f kg: %s, bent %d broken %d\n", prop, kg, w.bw.broken(id) ? "broken" : "whole", w.count("bent"), w.count("gone") + w.count("broken"));
            if (kg < 100.0f) check(!w.bw.broken(id), "a person at a walk breaks nothing", w.bw.broken(id));
            else if (std::strcmp(prop, "chair")) check(w.bw.broken(id), "what weighs as much as a car, at a run, does", w.bw.broken(id));
        }
}

static void testBullets() {
    std::printf("[a rifle round, 8 g at 850 m/s]\n");
    struct Case { const char* prop; Vec3 at; float lo, hi; bool stops; };
    // J: a 20 mm board about 80, concrete stops it whole.
    for (const Case& c : { Case{ "fence_bay", Vec3(0.05f, 1.0f, 0.03f), 40, 400, false }, Case{ "door", Vec3(0.45f, 1.0f, 0.03f), 20, 400, false }, Case{ "concrete_block", Vec3(0.1f, 0.4f, 0.3f), 2880, 2900, true } }) {
        World w;
        w.add(c.prop);
        const BreakAnswer a = w.bw.strike({ c.at, Vec3(0, 0, -1), 0.008f, 850.0f, 0.35f, 1.0e8f });
        const float E = 0.5f * 0.008f * 850.0f * 850.0f, on = 0.5f * 0.008f * a.speedLeft * a.speedLeft;
        std::printf("    %-16s takes %.0f J, goes on at %.0f m/s\n", c.prop, a.energy, a.speedLeft);
        check(a.id && a.energy >= c.lo && a.energy <= c.hi && std::fabs(E - on - a.energy) < 5.0f, "takes what a hole costs, and no energy is lost count of, J", a.energy);
        check(w.bw.looseCount() == (c.stops ? 1 : 0) && (a.speedLeft < 1.0f) == c.stops, "nothing comes off, lumps loose (the block is one)", w.bw.looseCount());
    }
    World w;
    const uint32_t id = w.add("window");
    w.bw.strike({ Vec3(0.1f, 1.2f, 0.0f), Vec3(0, 0, -1), 0.008f, 850.0f, 0.2f, 1.0e8f });
    check(w.bw.broken(id), "but a pane goes", w.bw.broken(id));
}

static void testStreaming() {
    std::printf("[a cell of the world goes away under a fence]\n");
    World w;
    const uint32_t a = w.add("fence_bay", Vec3(10, 0, 10));
    int ix, iz;
    w.st.cellOf(Vec3(10, 0, 10), ix, iz);
    w.st.removeCell(ix, iz);
    w.st.build();
    std::vector<int> theirs;
    for (int i = 0; i < 60; ++i) theirs.push_back(w.st.addBox(Vec3(10.0f + (float)i, 0.5f, 20), Vec3(0.4f)));
    w.st.build();
    int mistaken = 0, off = 0;
    for (int s : theirs) mistaken += w.bw.ofShape(s) != 0;
    w.bw.remove(a);
    w.st.build();
    for (int s : theirs) off += !w.st.enabled(s);
    check(mistaken == 0, "somebody else's walls taken for the fence", mistaken);
    check(off == 0, "somebody else's walls gone with the fence", off);
}

static void testBadNumbers() {
    std::printf("[numbers that are none]\n");
    const float nan = std::nanf(""), inf = INFINITY;
    World w;
    const uint32_t id = w.add("fence_bay");
    w.add("crate", Vec3(3, 0, 0));
    for (const float x : { nan, inf, 1.0e30f }) {
        for (int k = 0; k < 6; ++k) {
            BreakBlow b{ Vec3(0, 1, 0), Vec3(0, 0, -1), 3.0f, 8.0f, 0.5f, 2.0e4f };
            (k == 0 ? b.at.x : k == 1 ? b.dir.y : k == 2 ? b.mass : k == 3 ? b.speed : k == 4 ? b.reach : b.stiffness) = x;
            if (k == 4 && x > 1.0e20f) continue;
            w.bw.strike(b);
        }
        BreakMover m;
        m.x = Vec3(0, 0.6f, 2.0f);
        m.v = Vec3(0, 0, x);
        w.bw.sweep(m, w.pw.stepDt);
        w.bw.blast(Vec3(x, 0, 0), 500.0f, 5.0f);
        w.bw.blast(Vec3(0, 0, 3), x, 5.0f);
        w.bw.pull(id, Vec3(0, 1, 0), Vec3(0, x, 0));
        check(w.bw.add(propBuild("crate"), Vec3(x, 0, 0)) == 0, "a crate at no place is not added", 0);
        PropDef d = propBuild("crate");
        d.pieces[0].shapes[0].half.x = x;
        check(w.bw.add(d, Vec3(6, 0, 0)) == 0, "nor one of no size", 0);
        if (x != 1.0e30f) check(propCheck(d) > 0, "and the check says so", propCheck(d));
    }
    w.bw.strike({ Vec3(0, 1, 0), Vec3(), 3.0f, 8.0f, 0.5f, 0.0f });
    w.run(0.5f);
    int bad = 0;
    for (int i = 0; i < w.pw.rigids().bodyCount(); ++i) bad += w.body(i).alive && !std::isfinite(length(w.body(i).x) + length(w.body(i).v) + length(w.body(i).w));
    check(bad == 0, "bodies at no place after all that", bad);
}

static void testSameName() {
    std::printf("[two things under one name]\n");
    World w;
    PropDef d = propBuild("crate");
    const uint32_t a = w.bw.add(d, Vec3());
    d.pieces[0].material = PhysMat::Steel;
    const uint32_t b = w.bw.add(d, Vec3(3, 0, 0));
    int steel = 0;
    w.bw.each([&](const BreakView& v) { steel += v.id == b && v.mat == PhysMat::Steel; steel -= v.id == a && v.mat == PhysMat::Steel; });
    check(steel == 1, "the second one is what was asked for", steel);
}

// It stands badly from the first moment, nobody has to touch it.
static void testCantilever() {
    std::printf("[a shelf of bricks forty metres out]\n");
    PropDef d;
    d.name = "shelf";
    for (int i = 0; i < 40; ++i) {
        PropPiece p;
        p.name = "slab";
        p.material = PhysMat::Brick;
        PropShape s;
        s.kind = PropShapeKind::Box;
        s.c = Vec3((float)i, 3.0f, 0);
        s.half = Vec3(0.5f, 0.1f, 0.2f);
        p.shapes.push_back(s);
        d.pieces.push_back(p);
        PropBond b;
        b.a = i;
        b.b = i - 1;
        b.at = Vec3((float)i - 0.5f, 3.0f, 0);
        b.normal = Vec3(1, 0, 0);
        b.area = 0.08f;
        d.bonds.push_back(b);
    }
    World w;
    const uint32_t id = w.bw.add(d, Vec3());
    w.st.build();
    w.run(1.0f);
    check(w.bw.broken(id), "comes down by itself", w.bw.broken(id));
    for (const char* n : { "fence_run", "picket_fence", "brick_wall", "bench", "door", "window" }) {
        World v;
        const uint32_t t = v.add(n);
        v.run(0.2f);
        if (v.bw.broken(t)) check(false, n, 1);
    }
}

static void testLeaning() {
    std::printf("[leaning on a fence for ten seconds]\n");
    World w;
    w.add("fence_bay");
    const int b = w.addBall(Vec3(0, 0.6f, 0.45f), Vec3(), 0.3f, 200.0f);
    for (int i = 0; i < 2400; ++i) {
        w.pw.rigids().body(b).force += Vec3(0, 0, -400);
        w.pw.rigids().wakeGroup(w.body(b).group);
        w.step();
    }
    check(w.count("held") <= 40, "times it says that it holds, at most four a second", w.count("held"));
}

int main() {
    testNoWalls();
    testBall();
    testMany();
    testAir();
    testWalker();
    testBullets();
    testStreaming();
    testBadNumbers();
    testSameName();
    testCantilever();
    testLeaning();
    if (g_fail) std::printf("%d FAILED\n", g_fail); else std::printf("all passed\n");
    return g_fail != 0;
}
