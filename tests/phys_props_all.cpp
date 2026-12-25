// =============================================================================
//  phys_props_all.cpp - hands, feet, water, blasts and ears at once, on things
//  that come and go: what a street does to them in ten minutes.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_all.cpp
//       src\phys\Hold.cpp src\phys\Pusher.cpp src\phys\Blast.cpp src\phys\PhysEvents.cpp
//       src\phys\Buoyancy.cpp src\phys\Prop.cpp src\phys\PhysMaterial.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_all.exe
// =============================================================================
#include "phys_props_kit.h"
#include "../src/phys/Blast.h"
#include "../src/phys/Hold.h"
#include "../src/phys/PhysEvents.h"
#include "../src/phys/Pusher.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <new>

using namespace props;

static bool   g_count = false;
static size_t g_news = 0;
void* operator new(size_t n) { if (g_count) ++g_news; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

struct Rnd {
    uint32_t s = 12345;
    float operator()() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; }
    float in(float a, float b) { return a + (b - a) * (*this)(); }
};

// A yard by the water: the ground, and to the right of x = 4 a pool 1.2 m deep
// over the same ground.
struct Yard {
    StaticWorld world;
    PhysWorld   pw;
    PropWorld   props;
    Buoyancy    water;
    PhysEvents  ears;
    struct Man { Hold hold; Pusher feet; float yaw = 0.0f, pitch = 0.0f; };
    std::vector<std::unique_ptr<Man>> men;
    Vec3 o;                                 // where it is

    static bool sea(void* u, float x, float, double t, WaterAt& w) {
        const Yard& y = *(const Yard*)u;
        if (x < y.o.x + 4.0f) return false;
        w = WaterAt();
        const float p = 0.6f * (x - y.o.x) - 2.4f * (float)std::fmod(t, 1000.0);
        w.height = y.o.y + 1.2f + 0.1f * std::sin(p);
        w.vel = Vec3(0, -0.24f * std::cos(p), 0);
        return true;
    }
    explicit Yard(int people, int workers, const Vec3& at = Vec3(), bool walls = true) : o(at) {
        world.setGround(0.0f);
        world.setGroundMaterial((uint8_t)PhysMat::Concrete);
        for (int i = 0; walls && i < 2; ++i) world.addBox(o + Vec3(0, 1.0f, i ? 9.0f : -9.0f), Vec3(9.0f, 1.0f, 0.15f), (uint8_t)PhysMat::Brick);
        world.build();
        pw.init(&world, workers);
        pw.maxStepsPerFrame = 16;
        props.init(pw);
        water.init(props, &sea, this);
        ears.init(props, &water);
        for (int i = 0; i < people; ++i) {
            men.push_back(std::make_unique<Man>());
            men.back()->hold.init(props);
            men.back()->feet.init(props, o + Vec3(-3.0f + 1.5f * (float)i, 0, -6.0f));
            men.back()->feet.setHold(&men.back()->hold);
        }
    }
    ~Yard() {
        for (auto& m : men) { m->feet.shutdown(); m->hold.shutdown(); }
        ears.shutdown();
        water.shutdown();
        props.shutdown();
        pw.shutdown();
    }
    PropDef thing(int k) const {
        switch (k % 7) {
        case 0: return crate();
        case 1: return drum();
        case 2: return block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 0.8f);
        case 3: return ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f);
        case 4: return cabinet("cabinet", 0.02f);
        case 5: return board();
        default: return block("tin", Vec3(0.17f, 0.18f, 0.17f), PhysMat::SheetSteel, 1.3f, 0.9f);
        }
    }
    PropHandle put(Rnd& r, int k) {
        return props.spawn(thing(k), o + Vec3(r.in(-6, 9), r.in(0.1f, 3.0f), r.in(-7, 7)), Quat::axisAngle(normalize(Vec3(r.in(-1, 1), 1, r.in(-1, 1))), r.in(-3, 3)));
    }
    void frame(float dt) {
        for (auto& m : men) {
            const Vec3 d(std::sin(m->yaw) * std::cos(m->pitch), std::sin(m->pitch), std::cos(m->yaw) * std::cos(m->pitch));
            m->hold.aim(m->feet.feet() + Vec3(0, 1.62f, 0), d, dt);
        }
        pw.step(dt);
    }
};

static bool sane(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

// Ten minutes of everything, with things taken away out of hands and from
// under feet, bangs, pauses and frames of all lengths.
static void street(const Vec3& at) {
    std::printf(length(at) > 1.0f ? "the same 1.4 km out\n" : "ten minutes in a yard\n");
    Yard y(3, 2, at);
    Rnd r;
    std::vector<PropHandle> have;
    for (int i = 0; i < 90; ++i) have.push_back(y.put(r, i));
    float deep = 0.0f;
    int bad = 0, under = 0, wild = 0, held = 0, thrown = 0, gone = 0, stale = 0, bangs = 0;
    size_t heard = 0;
    const int frames = 60 * (length(at) > 1.0f ? 60 : 540);
    for (int f = 0; f < frames; ++f) {
        const float dt = f % 977 == 0 ? 0.0f : f % 300 < 100 ? 1.0f / 144.0f : f % 300 < 200 ? 1.0f / 60.0f : 1.0f / 30.0f;
        for (size_t i = 0; i < y.men.size(); ++i) {
            Yard::Man& m = *y.men[i];
            if (r() < 0.02f) { m.yaw = r.in(-3.1f, 3.1f); m.pitch = r.in(-1.2f, 0.4f); }
            const Vec3 p = m.feet.feet() - y.o;
            if (std::fabs(p.x) > 7.0f || std::fabs(p.z) > 7.0f) m.yaw = std::atan2(-p.x, -p.z);
            const float go = r() < 0.98f ? length(m.feet.want) : r.in(0.0f, 5.0f);
            m.feet.want = Vec3(std::sin(m.yaw), 0, std::cos(m.yaw)) * go;
            if (r() < 0.004f) m.feet.jump(3.0f);
            const float what = r();
            if (m.hold.state() == HoldState::Empty) { if (what < 0.10f && m.hold.grab()) ++held; }
            else if (what < 0.004f) { m.hold.throwIt(Vec3(std::sin(m.yaw), 0.2f, std::cos(m.yaw))); ++thrown; }
            else if (what < 0.006f) m.hold.putDown();
            else if (what < 0.008f) m.hold.drop();
            else if (what < 0.010f) { y.props.remove(m.hold.prop()); ++gone; }
        }
        // Something goes, something comes into its place.
        if (r() < 0.10f) {
            const size_t k = std::min((size_t)(r() * (float)have.size()), have.size() - 1);
            const PropHandle h = r() < 0.2f ? y.men[0]->feet.standingOn() : have[k];
            if (y.props.alive(h)) { y.props.remove(h); ++gone; if (y.props.alive(h)) ++stale; }
        }
        for (PropHandle& h : have) if (!y.props.alive(h)) { const PropHandle was = h; h = y.put(r, (int)(r() * 70.0f)); if (y.props.alive(was)) ++stale; }
        if (r() < 0.002f) { blastProps(y.props, { y.o + Vec3(r.in(-5, 5), 0.2f, r.in(-5, 5)), r.in(0.1f, 2.0f) }); ++bangs; }
        y.frame(dt);
        heard += y.ears.events().size();
        y.ears.clear();
        for (int i = 0; i < y.props.slots(); ++i) {
            const PropHandle h = y.props.at(i);
            if (h.index < 0) continue;
            const RigidBody& b = y.pw.rigids().body(y.props.body(h));
            if (!sane(b.x) || !sane(b.v) || !sane(b.w)) { ++bad; y.props.remove(h); continue; }
            if (b.x.y < -0.05f) { ++under; deep = std::max(deep, -b.x.y); }
            wild += length(b.v) > 60.0f;
        }
        for (auto& m : y.men) if (!sane(m->feet.feet()) || m->feet.feet().y < -0.05f || length(m->feet.vel()) > 30.0f) ++bad;
    }
    check(bad == 0, "not a number, or a person out of the world: times", bad);
    // A board struck on its end can go in and come out again: the solver's
    // contacts, not ours to mend (docs/physics/props.md). Lost is another matter.
    check(deep < 0.25f, "... a thing's middle under the ground by, m at most", deep);
    std::printf("        in %d frames of all things' %d\n", under, frames * 90);
    check(wild == 0, "... a thing faster than 60 m/s: times", wild);
    check(stale == 0, "... a handle to something gone that says it is there", stale);
    check(held > 20 && thrown > 3 && gone > 100 && bangs > 3, "... things picked up", held);
    std::printf("        thrown %d, taken away %d, bangs %d, things heard %zu\n", thrown, gone, bangs, heard);
}

static void cost() {
    std::printf("what it costs, all of it\n");
    for (int workers : { 0, 3 }) {
        // No walls and a long warm up: every thing keeps lists of what is
        // beside it, and grows them the first time it needs to (Rigid.cpp).
        Yard y(3, workers, Vec3(), false);
        Rnd r;
        for (int i = 0; i < 150; ++i) y.put(r, i);
        std::vector<double> all;            // the middle one counts: a stall is another program's
        size_t news = 0;
        float awake = 0.0f;
        int n = 0;
        for (int f = 0; f < 60 * 24; ++f) {
            // Kept going: every few frames some of them are thrown up again.
            for (int k = 0; k < 6; ++k) {
                RigidBody& b = y.pw.rigids().body(y.props.body(y.props.at((f * 6 + k) % 150)));
                y.pw.rigids().wakeGroup(b.group);
                b.v += Vec3(r.in(-1, 1), 2.0f, r.in(-1, 1));
            }
            for (auto& m : y.men) { m->feet.want = Vec3(std::sin(m->yaw), 0, std::cos(m->yaw)) * 2.0f; m->yaw += 0.01f; m->pitch = -0.4f; if (f % 60 == 20) m->hold.grab(); if (f % 60 == 50) m->hold.drop(); }
            g_news = 0;
            g_count = f > 1200;
            const auto a = std::chrono::steady_clock::now();
            y.frame(1.0f / 60.0f);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
            g_count = false;
            y.ears.clear();
            if (f > 1200) {
                all.push_back(ms); ++n;
                for (int i = 0; i < y.pw.rigids().bodyCount(); ++i) awake += y.pw.rigids().body(i).awake;
                news += g_news;
            }
        }
        char s[96];
        std::snprintf(s, sizeof(s), "150 things, %.0f moving, 3 people, %d threads: ms per frame", awake / (float)n, workers + 1);
        std::sort(all.begin(), all.end());
        check(all[all.size() / 2] < (workers ? 0.5 : 1.0), s, all[all.size() / 2]);
        check(news == 0, "... allocations in four seconds", (double)news);
        std::printf("        nine frames in ten under %.3f ms, the longest %.3f\n", all[all.size() * 9 / 10], all.back());
    }
}

int main() {
    street(Vec3());
    street(Vec3(1000.0f, 0, -1000.0f));
    cost();
    return finish();
}
