// =============================================================================
//  phys_props.cpp - a described thing in the world: what it weighs, whether its
//  handle, its state and its reset hold, and what a ray meets.
//
//  Weights are checked against real things of the same size; everything else
//  against arithmetic.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props.cpp
//       src\phys\Prop.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props.exe
// =============================================================================
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <new>
#include "phys_props_kit.h"

using namespace props;

static std::atomic<long> g_news{ 0 };
void* operator new(size_t n) { ++g_news; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

static void weights() {
    std::printf("weights\n");
    // a pallet-wood crate that size weighs about 18 to 25 kg
    within("crate 60 cm of 2 cm boards, kg", propMass(crate()).mass, 16, 26);
    within("its boards as a share of its outside", propMass(crate()).solid / propMass(crate()).outside, 0.15, 0.21);
    // 4 x 20 cm board, 2 m: 16 litres of pine
    within("board 2 m x 20 x 4 cm, kg", propMass(board()).mass, 6.5, 8.8);
    // hollow given, weight not: the shell only
    within("1 m steel box, 99.5% air, kg", propMass(block("b", Vec3(1.0f), PhysMat::Steel, 0.0f, 0.995f)).mass, 39.0, 39.2);
    // a shell turns harder than a lump: 5/3 for a thin cube
    RigidBody a, b;
    Vec3 at; Quat q;
    const PropDef lump = block("l", Vec3(0.5f), PhysMat::Wood, 10.0f), shell = block("s", Vec3(0.5f), PhysMat::Wood, 10.0f, 0.999f);
    propBody(lump, propMass(lump), Vec3(), Quat::identity(), a, at, q);
    propBody(shell, propMass(shell), Vec3(), Quat::identity(), b, at, q);
    within("a shell's inertia over a lump's", a.invI.y / b.invI.y, 1.64, 1.68);
    // the crate by its boards: between the two
    const PropDef c = crate();
    propBody(c, propMass(c), Vec3(), Quat::identity(), b, at, q);
    const float solidI = propMass(c).mass * 0.36f / 6.0f;
    within("a crate's inertia over a lump's", 1.0f / b.invI.y / solidI, 1.45, 1.67);
}

static void handles() {
    std::printf("handles, reset, state\n");
    Town t;
    const PropHandle a = t.props.spawn(crate(), Vec3(0, 0, 0), Quat::rotY(0.3f), 7);
    const PropHandle b = t.props.spawn(crate(), Vec3(0, 0.6f, 0), Quat::rotY(0.3f), 8);
    t.run(2.0f);
    check(!t.body(a).awake && !t.body(b).awake, "one crate on another, both asleep after 2 s", 1);
    within("the upper one stands at, m", t.props.pos(b).y, 0.598, 0.602);
    check(t.props.ofBody(t.props.body(b)) == b && t.props.user(b) == 8, "a body knows its prop", t.props.user(b));
    t.props.remove(a);
    check(!t.props.alive(a) && t.props.count() == 1, "taken out: the handle finds nothing", t.props.count());
    t.run(1.5f);
    within("the one that lay on it came down to, m", t.props.pos(b).y, -0.002, 0.002);
    const PropHandle c = t.props.spawn(crate(), Vec3(3, 0, 0));
    check(c.index == a.index && !t.props.alive(a) && t.props.alive(c), "its slot taken again: the old handle still finds nothing", c.index);
    const int groups = t.pw.rigids().groupCount();
    for (int i = 0; i < 500; ++i) { const PropHandle h = t.props.spawn(crate(), Vec3(6, 0, 0)); t.props.remove(h); }
    check(t.pw.rigids().groupCount() <= groups + 1, "500 put in and taken out: groups grown by", t.pw.rigids().groupCount() - groups);

    t.props.hit(b, Vec3(60, 20, 0), t.body(b).x + Vec3(0, 0.2f, 0));
    t.run(0.3f);
    // saved in the air, read back into another world: the same from there on
    const std::string text = t.props.write();
    Town u;
    u.props.define(crate());
    const bool readOk = u.props.read(text);
    check(readOk && u.props.count() == t.props.count(), "written and read back, things", u.props.count());
    check(u.props.write() == text, "and written again: the same text", (double)text.size());
    // While it flies and slides. Once it tumbles over a corner the last bit
    // of a float decides which way, and two runs of anything part.
    t.run(0.25f);
    u.run(0.25f);
    PropHandle ub;
    for (int i = 0; i < u.props.slots(); ++i) if (u.props.alive(u.props.at(i)) && u.props.user(u.props.at(i)) == 8) ub = u.props.at(i);
    const float apart = length(u.props.pos(ub) - t.props.pos(b));
    check(apart < 1.0e-4f, "0.25 s on, the two flights are apart by, m", apart);
    std::string missing;
    check(u.props.read("prop ghost 1 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0\n" + text, &missing) && missing == "ghost", "an unknown kind is named and skipped", (double)missing.size());
    check(!u.props.read("prop crate 1 0 0 nan-ish\n") && u.props.count() == t.props.count(), "a torn line: nothing is touched", u.props.count());

    t.props.reset();
    t.run(0.02f);
    within("reset: back at its mark, m", length(t.props.pos(b) - Vec3(0, 0.6f, 0)), 0.0, 0.003);
}

static void drawn() {
    std::printf("drawn between steps\n");
    // Sliding on ice at 2 m/s, seen at 144 frames a second: each frame must
    // move it by 2/144 m, not by a whole number of steps.
    for (int fps : { 30, 60, 144 }) {
        Town t(PhysMat::Ice);
        t.pw.maxStepsPerFrame = 16;
        const PropHandle h = t.props.spawn(block("puck", Vec3(0.2f, 0.05f, 0.2f), PhysMat::Plastic), Vec3());
        t.body(h).friction = 0.0f;
        t.body(h).material = 0;                 // its own number, not the table's
        t.props.airDensity = 0.0f;
        t.pw.step(0.1f);
        t.body(h).v = Vec3(2, 0, 0);
        float last = 0.0f, worst = 0.0f;
        for (int i = 0; i < fps; ++i) {
            t.pw.step(1.0f / (float)fps);
            const Mat4 m = t.props.matrix(h, t.pw.alpha());
            const float x = m.m[3][0];
            if (i > 1) worst = std::max(worst, std::fabs(x - last - 2.0f / (float)fps));
            last = x;
        }
        char s[80];
        std::snprintf(s, sizeof(s), "at %d fps, a frame's move off by at most, mm", fps);
        check(worst < 1.0e-4f, s, worst * 1000.0f);
    }
}

// The bounce in the table is a ball's. A crate keeps a share of it, whoever
// makes the contact and whatever it lands on; a ball on a crate keeps its own.
static void bounces() {
    std::printf("bounces\n");
    auto drop = [](Town& t, const PropDef& d, float y) {
        const PropHandle h = t.props.spawn(d, Vec3(0, y, 0));
        float in = 0.0f, out = 0.0f;
        for (int i = 0; i < 240; ++i) {
            const float was = t.body(h).v.y;
            t.pw.stepOnce();
            const float now = t.body(h).v.y;
            if (now - was > 1.0f && in == 0.0f) { in = -was; out = now; }
        }
        return in > 0.0f ? out / in : -1.0f;
    };
    const float table = physRestitution(PhysMat::Plank, PhysMat::Concrete);
    {
        Town t;
        within("a crate dropped flat comes back at, of its speed (0.3 of a ball's)", drop(t, crate(), 1.0f), 0.0, 0.4f * table);
    }
    {
        Town t;
        const PropHandle under = t.props.spawn(crate(), Vec3());
        t.run(1.0f);
        within("... on another crate too", drop(t, crate("upper"), 1.6f), -0.1, 0.4f * physRestitution(PhysMat::Plank, PhysMat::Plank));
        t.props.remove(under);
    }
    {
        Town t;
        within("a wooden ball on concrete", drop(t, ball("ball", 0.1f, PhysMat::Plank), 1.0f), 0.9f * table, 1.1f * table);
    }
    {
        Town t;
        t.props.spawn(block("safe", Vec3(0.8f), PhysMat::Steel, 500.0f, 0.9f), Vec3());
        t.run(1.0f);
        const float e = physRestitution(PhysMat::Rubber, PhysMat::Steel);
        within("a rubber ball on a safe: its own, not the safe's", drop(t, ball("ball", 0.1f, PhysMat::Rubber, 0.5f), 1.8f), 0.85f * e, 1.1f * e);
    }
}

static void rays() {
    std::printf("the ray\n");
    Town t;
    t.world.addBox(Vec3(5, 1, 0), Vec3(0.5f, 1, 2), (uint8_t)PhysMat::Brick);
    t.world.addOBox(Vec3(-5, 1, 0), Vec3(0.5f, 1, 2), Quat::rotY(0.5f * PI), (uint8_t)PhysMat::Steel);
    t.world.addCapsule(Vec3(0, 0, 5), Vec3(0, 3, 5), 0.1f, (uint8_t)PhysMat::Iron);
    t.world.addTri(Vec3(-1, 0, -5), Vec3(0, 2, -5), Vec3(1, 0, -5), 0.0f, (uint8_t)PhysMat::Glass);
    t.world.build();
    const PropHandle b = t.props.spawn(ball("ball", 0.11f, PhysMat::Rubber, 0.45f), Vec3(2, 0.89f, 0));
    PhysRayHit h;
    const Vec3 eye(0, 1, 0);
    bool ok = physRay(t.pw, eye, Vec3(10, 1, 0), h);
    check(ok && h.body == t.props.body(b) && std::fabs(h.t * 10.0f - 1.89f) < 1e-4f, "meets a ball in front of a wall at, m", h.t * 10.0f);
    ok = physRay(t.pw, eye, Vec3(10, 1, 0), h, t.props.body(b));
    check(ok && h.body < 0 && std::fabs(h.t * 10.0f - 4.5f) < 1e-4f && h.material == (uint8_t)PhysMat::Brick, "without the ball, the wall at, m", h.t * 10.0f);
    ok = physRay(t.pw, eye, Vec3(-10, 1, 0), h);
    check(ok && std::fabs(h.t * 10.0f - 3.0f) < 1e-3f && std::fabs(h.normal.x - 1.0f) < 1e-4f, "a turned box at, m", h.t * 10.0f);
    ok = physRay(t.pw, eye, Vec3(0, 1, 10), h);
    check(ok && std::fabs(h.t * 10.0f - 4.9f) < 1e-3f, "a post at, m", h.t * 10.0f);
    // the glass faces one way only
    const bool front = physRay(t.pw, eye, Vec3(0, 1, -10), h), back = physRay(t.pw, Vec3(0, 1, -10), Vec3(0, 1, -5.0f + 0.01f), h);
    check(front != back, "a one-sided sheet is met from one side", front);
    ok = physRay(t.pw, eye, Vec3(3, -3, 0), h);
    check(ok && h.shape == -1 && std::fabs(h.point.y) < 1e-4f && h.material == (uint8_t)PhysMat::Concrete, "the ground at y, m", h.point.y);
}

static void cost() {
    std::printf("cost\n");
    Town t;
    std::vector<PropHandle> all;
    for (int i = 0; i < 512; ++i) all.push_back(t.props.spawn(crate(), Vec3((float)(i % 32) * 1.5f, 0.0f, (float)(i / 32) * 1.5f)));
    t.run(1.5f);
    int asleep = 0;
    for (const PropHandle& h : all) asleep += t.body(h).awake ? 0 : 1;
    check(asleep == 512, "512 crates put down, asleep", asleep);
    const long before = g_news;
    double best = 1e9;
    for (int k = 0; k < 60; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int s = 0; s < 4; ++s) t.props.beforeStep(1.0f / 240.0f);
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    }
    check(best < 0.02, "512 asleep, PropWorld's own ms per 60 Hz frame", best);
    t.run(0.5f);
    check(g_news == before, "memory taken in 120 steps", (double)(g_news - before));
}

static void air() {
    std::printf("the air\n");
    {
        Town t;
        const PropHandle h = t.props.spawn(block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 0.8f), Vec3(0, 60.0f, 0));
        t.run(3.0f);
        const float vt = std::sqrt(2.0f * 0.8f * 9.81f / (1.2f * 1.05f * 0.16f));
        within("an empty carton falls no faster than, m/s (sqrt(2 m g / rho Cd A))", -t.body(h).v.y, vt * 0.93f, vt * 1.02f);
    }
    {
        Town t;
        const PropHandle h = t.props.spawn(block("anvil", Vec3(0.4f, 0.25f, 0.2f), PhysMat::Iron, 60.0f), Vec3(0, 20.0f, 0));
        t.run(1.9f);
        within("... an anvil hardly notices, m/s after 1.9 s (18.6 without)", -t.body(h).v.y, 18.2, 18.64);
    }
    {
        // A baseball at 40 m/s loses about a tenth of it on the way to the plate.
        Town t;
        const PropHandle h = t.props.spawn(ball("baseball", 0.0366f, PhysMat::Rubber, 0.145f), Vec3(0, 3.0f, 0));
        t.body(h).v = Vec3(40, 0, 0);
        while (t.body(h).x.x < 18.4f) t.pw.stepOnce();
        within("a baseball pitched at 40 m/s gets to the plate at, m/s", t.body(h).v.x, 33, 37.5);
    }
}

static void saved() {
    std::printf("saved and loaded\n");
    Town a, b;
    PropDef d = block("wood crate 100%", Vec3(0.5f), PhysMat::Plank);
    const PropHandle h = a.props.spawn(d, Vec3(2.0f, 0, 0));
    a.props.place(h, Vec3(7.0f, 0, 0), Quat::identity());
    b.props.define(d);
    const bool ok = b.props.read(a.props.write());
    check(ok && b.props.count() == 1, "a name with spaces in it is read back", b.props.count());
    if (b.props.count() != 1) return;
    check(std::fabs(b.props.pos(b.props.at(0)).x - 7.0f) < 1e-4f, "... where it was left, m", b.props.pos(b.props.at(0)).x);
    b.props.reset();
    check(std::fabs(b.props.pos(b.props.at(0)).x - 2.0f) < 1e-4f, "... and reset puts it where it was at first, m", b.props.pos(b.props.at(0)).x);
    check(b.props.read("prop wood%20crate%20100%25 1 7 0 0 0 0 0 1 0 0 0 0 0 0 0 0\n") && b.props.count() == 1, "a line from before homes were kept is read too", b.props.count());
}

int main() {
    weights();
    handles();
    drawn();
    bounces();
    rays();
    cost();
    air();
    saved();
    return finish();
}
