// =============================================================================
//  phys_props_events.cpp - what there is to hear: few events, the right
//  energy, both materials, and rubbing that starts and stops once.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_events.cpp
//       src\phys\PhysEvents.cpp src\phys\Buoyancy.cpp src\phys\Prop.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_events.exe
// =============================================================================
#include "phys_props_kit.h"
#include "../src/phys/PhysEvents.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <new>

using namespace props;

static bool   g_count = false;
static size_t g_news = 0;
void* operator new(size_t n) { if (g_count) ++g_news; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

struct Ears {
    Town t;
    PhysEvents ev;
    std::vector<PhysEvent> all;
    explicit Ears(PhysMat ground = PhysMat::Concrete) : t(ground) { t.pw.maxStepsPerFrame = 16; ev.init(t.props); }
    ~Ears() { ev.shutdown(); }
    void run(float s, float fps = 60.0f) {
        for (int i = 0, n = (int)std::lround(s * fps); i < n; ++i) {
            t.pw.step(1.0f / fps);
            all.insert(all.end(), ev.events().begin(), ev.events().end());
            ev.clear();
        }
    }
    int count(PhysEventKind k) const { int n = 0; for (const PhysEvent& e : all) n += e.kind == k; return n; }
    float loudest() const { float m = 0.0f; for (const PhysEvent& e : all) if (e.kind == PhysEventKind::Impact) m = std::max(m, e.energy); return m; }
};

static void thuds() {
    std::printf("thuds\n");
    {
        Ears e;
        const PropHandle h = e.t.props.spawn(crate(), Vec3(0, 1.0f, 0));
        e.run(3.0f);
        const float mgh = e.t.props.mass(h) * 9.81f * 1.0f;
        within("a crate dropped 1 m flat: energy of the thud, J (m g h)", e.loudest(), mgh * 0.95f, mgh * 1.05f);
        check(!e.all.empty() && e.all[0].mat == PhysMat::Plank && e.all[0].otherMat == PhysMat::Concrete, "... plank on concrete", e.all.empty() ? 0 : (double)e.all[0].otherMat);
        within("... on the ground, m", e.all.empty() ? 9.0f : e.all[0].at.y, -0.02, 0.05);
        within("... events in all", e.count(PhysEventKind::Impact), 1, 4);
    }
    int most = 0, least = 99, contacts = 0;
    for (int k = 0; k < 8; ++k) {
        Ears e;
        const PropHandle h = e.t.props.spawn(crate(), Vec3(0, 0.8f, 0), Quat::axisAngle(normalize(Vec3(1, 0.3f * (float)k, 0.5f)), 0.3f + 0.35f * (float)k));
        e.t.body(h).v = Vec3(1.5f, 0, 0);
        for (int i = 0; i < 240 * 5; ++i) {
            e.t.pw.stepOnce();
            for (const RigidContact& c : e.t.pw.contacts()) contacts += c.vn0 < -0.12f;
        }
        e.all = e.ev.events();
        most = std::max(most, e.count(PhysEventKind::Impact));
        least = std::min(least, e.count(PhysEventKind::Impact));
    }
    std::printf("        eight crates tumbled in anyhow: %d to %d thuds each, from %d contacts that closed in all\n", least, most, contacts);
    check(least >= 2 && most <= 9, "... thuds, the most of any", most);
    {
        // A glass and an anvil: the energy tells them apart.
        Ears e;
        e.t.props.spawn(block("glass", Vec3(0.07f, 0.12f, 0.07f), PhysMat::Glass, 0.25f, 0.8f), Vec3(0, 0.1f, 0));
        e.t.props.spawn(block("anvil", Vec3(0.4f, 0.25f, 0.2f), PhysMat::Iron, 60.0f), Vec3(3, 0.1f, 0));
        e.run(2.0f);
        float g = 0.0f, a = 0.0f;
        for (const PhysEvent& x : e.all) (x.mat == PhysMat::Glass ? g : a) = std::max(x.mat == PhysMat::Glass ? g : a, x.energy);
        within("a glass set down from 10 cm, J", g, 0.2, 0.26);
        within("... an anvil, J", a, 55, 62);
        check(physLoud(g) > 0.2f && physLoud(a) > physLoud(g) + 0.3f && physLoud(a) < 1.0f, "... loudness 0..1 of the two", physLoud(a) - physLoud(g));
    }
    {
        // One thing on another: named once, with both.
        Ears e;
        const PropHandle a = e.t.props.spawn(block("safe", Vec3(1.0f), PhysMat::Steel, 500.0f, 0.9f), Vec3());
        e.run(1.5f);
        e.all.clear();
        const PropHandle b = e.t.props.spawn(ball("golf", 0.0214f, PhysMat::Rubber, 0.046f), Vec3(0.1f, 2.0f, 0.1f));
        e.run(0.6f);
        check(!e.all.empty() && ((e.all[0].prop == a && e.all[0].other == b) || (e.all[0].prop == b && e.all[0].other == a)), "a ball dropped on a safe: both are named", (double)e.all.size());
        within("... J (m g h of the ball, not of the safe)", e.loudest(), 0.42, 0.47);
    }
}

static void rubbing() {
    std::printf("scraping and rolling\n");
    {
        Ears e;
        const PropHandle h = e.t.props.spawn(crate(), Vec3());
        e.run(1.0f);
        e.all.clear();
        e.t.pw.rigids().wakeGroup(e.t.body(h).group);
        e.t.body(h).v = Vec3(3.0f, 0, 0);
        e.run(0.1f);
        const float m = e.t.props.mass(h), mu = physFriction(PhysMat::Plank, PhysMat::Concrete), v = e.t.body(h).v.x;
        const float P = e.ev.rubs().empty() ? 0.0f : e.ev.rubs()[0].power;
        within("a crate shoved off at 3 m/s scrapes with, W (mu m g v)", P, mu * m * 9.81f * v * 0.75f, mu * m * 9.81f * v * 1.25f);
        e.run(3.0f);
        check(e.count(PhysEventKind::ScrapeStart) == 1 && e.count(PhysEventKind::ScrapeStop) == 1, "... one start, one stop", e.count(PhysEventKind::ScrapeStop));
        check(e.ev.rubs().empty() && e.count(PhysEventKind::RollStart) == 0, "... then silence", (double)e.ev.rubs().size());
        check(e.count(PhysEventKind::Impact) <= 1, "... thuds along the way", e.count(PhysEventKind::Impact));
    }
    {
        Ears e;
        const PropHandle h = e.t.props.spawn(drum(), Vec3(0, -0.2f, 0), Quat::axisAngle(Vec3(1, 0, 0), 0.5f * PI));
        e.t.props.place(h, Vec3(0, 0.291f, -0.49f), Quat::axisAngle(Vec3(1, 0, 0), 0.5f * PI));
        e.run(1.0f);
        e.all.clear();
        e.t.pw.rigids().wakeGroup(e.t.body(h).group);
        e.t.body(h).v = Vec3(2.0f, 0, 0);
        e.t.body(h).w = Vec3(0, 0, -2.0f / 0.29f);
        e.run(1.0f);
        check(e.count(PhysEventKind::RollStart) == 1 && e.count(PhysEventKind::ScrapeStart) == 0, "a drum rolling at 2 m/s rolls, and does not scrape", e.count(PhysEventKind::RollStart));
        check(!e.ev.rubs().empty() && e.ev.rubs()[0].rolling && e.ev.rubs()[0].speed > 1.2f, "... at, m/s", e.ev.rubs().empty() ? 0.0 : e.ev.rubs()[0].speed);
        // Taken away in the middle of it: whoever plays it has to hear so.
        e.t.props.remove(h);
        e.run(0.2f);
        check(e.count(PhysEventKind::RollStop) == 1 && e.ev.rubs().empty(), "... taken away, it stops", e.count(PhysEventKind::RollStop));
    }
    {
        Ears e;
        for (int i = 0; i < 10; ++i) e.t.props.spawn(crate(), Vec3((float)(i % 5) * 1.2f, 0.6f * (float)(i / 5), 0));
        e.run(2.0f);
        e.all.clear();
        e.run(5.0f);
        check(e.all.empty() && e.ev.rubs().empty(), "a stack that stands is silent, events in 5 s", (double)e.all.size());
    }
}

static bool lake(void*, float, float, double, WaterAt& w) { w.height = 2.0f; return true; }

static void wet() {
    std::printf("splashes\n");
    Town t;
    Buoyancy water;
    water.init(t.props, &lake, nullptr);
    PhysEvents ev;
    ev.init(t.props, &water);
    t.props.spawn(crate(), Vec3(0, 3.5f, 0));
    std::vector<PhysEvent> all;
    for (int i = 0; i < 300; ++i) { t.pw.step(1.0f / 60.0f); all.insert(all.end(), ev.events().begin(), ev.events().end()); ev.clear(); }
    int n = 0;
    for (const PhysEvent& e : all) n += e.kind == PhysEventKind::Splash;
    within("a crate dropped into a lake: splashes", n, 1, 3);
    check(!all.empty() && std::fabs(all[0].at.y - 2.0f) < 0.05f, "... the first at the surface, m", all.empty() ? 0 : all[0].at.y);
    ev.shutdown();
    water.shutdown();
}

static void rates() {
    std::printf("30, 60, 144 fps and a kilometre out\n");
    int n[4];
    float E[4];
    for (int k = 0; k < 4; ++k) {
        const float fps[4] = { 30, 60, 144, 60 };
        const Vec3 o = k == 3 ? Vec3(1000, 0, -1000) : Vec3();
        Ears e;
        const PropHandle h = e.t.props.spawn(crate(), o + Vec3(0, 0.7f, 0), Quat::axisAngle(Vec3(0, 0, 1), 0.4f));
        e.t.body(h).v = Vec3(2, 0, 0.5f);
        e.run(4.0f, fps[k]);
        n[k] = (int)e.all.size();
        E[k] = 0.0f;
        for (const PhysEvent& x : e.all) E[k] += x.energy;
    }
    std::printf("        events %d %d %d, and 1.4 km out %d\n", n[0], n[1], n[2], n[3]);
    check(n[0] == n[1] && n[1] == n[2] && std::fabs(E[0] - E[2]) < 0.01f * E[0], "the same events at every rate, J between them", std::fabs(E[0] - E[2]));
    check(std::abs(n[3] - n[1]) <= 3, "... and about as many a kilometre out", n[3]);
}

static void cost() {
    std::printf("what it costs\n");
    Ears e;
    for (int i = 0; i < 150; ++i) e.t.props.spawn(i % 4 ? crate() : drum(), Vec3((float)(i % 10) * 0.8f, 1.0f + 0.9f * (float)(i / 50), (float)((i / 10) % 5) * 0.8f), Quat::axisAngle(Vec3(1, 0, 0), 0.3f * (float)i));
    e.run(0.4f);
    double best = 1e9;
    size_t contacts = 0;
    for (int k = 0; k < 40; ++k) {
        e.run(1.0f / 60.0f);
        const auto a = std::chrono::steady_clock::now();
        for (int i = 0; i < 4; ++i) e.ev.afterStep(1.0f / 240.0f);
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count());
        contacts = std::max(contacts, e.t.pw.contacts().size());
        e.ev.clear();
    }
    std::printf("        %d contacts\n", (int)contacts);
    check(best < 0.1, "150 things in a heap: listening costs, ms per frame at 60", best);
    e.run(1.0f);
    g_news = 0;
    for (int i = 0; i < 240; ++i) {
        e.t.pw.stepOnce();
        g_count = true;
        e.ev.afterStep(1.0f / 240.0f);
        g_count = false;
        e.ev.clear();
    }
    check(g_news == 0, "... its allocations in 240 steps", (double)g_news);
}

int main() {
    thuds();
    rubbing();
    wet();
    rates();
    cost();
    return finish();
}
