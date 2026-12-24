// =============================================================================
//  phys_props_push.cpp - a person among loose things: shoves them, is stopped
//  by them, stands on them and rides them.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_push.cpp
//       src\phys\Pusher.cpp src\phys\Hold.cpp src\phys\Prop.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_push.exe
// =============================================================================
#include <chrono>
#include "phys_props_kit.h"
#include "../src/phys/Pusher.h"
#include "../src/phys/Hold.h"

using namespace props;

static PropDef heavy(float kg) {
    char n[32];
    std::snprintf(n, sizeof(n), "box%g", kg);
    return block(n, Vec3(0.6f, 0.9f, 0.6f), PhysMat::Plank, kg);
}

// Walks at `pace` into a box for `seconds`; the speed both make at the end.
static void shove(float kg, float pace, float& boxV, float& manV, float& push, PhysMat ground = PhysMat::Concrete) {
    Town t(ground);
    const PropHandle b = t.props.spawn(heavy(kg), Vec3(0, 0, 1.2f));
    if (ground == PhysMat::Ice) t.body(b).friction = physFriction(PhysMat::Plank, PhysMat::Ice);
    Pusher p;
    p.init(t.props, Vec3());
    t.run(0.5f);
    p.want = Vec3(0, 0, pace);
    t.run(3.0f);
    const float z0 = t.props.pos(b).z, m0 = p.feet().z;
    push = 0.0f;
    for (int i = 0; i < 240; ++i) { t.pw.stepOnce(); push += p.pushing() / 240.0f; }
    boxV = t.props.pos(b).z - z0;
    manV = p.feet().z - m0;
    p.shutdown();
}

static void shoving() {
    std::printf("shoving\n");
    float v, m, F;
    shove(2.0f, 1.4f, v, m, F);
    within("2 kg box, walking at 1.4 m/s: it goes at", v, 1.25, 1.40);
    shove(20.0f, 1.4f, v, m, F);
    within("20 kg crate: it goes at, m/s", v, 0.6, 1.2);
    check(std::fabs(v - m) < 0.02f, "... and its pusher with it, difference m/s", v - m);
    within("... pushed with, N (friction is 88)", F, 80, 100);
    shove(60.0f, 1.4f, v, m, F);
    within("60 kg crate, m/s", v, 0.0, 0.5);
    shove(150.0f, 1.4f, v, m, F);
    check(v < 0.002f && m < 0.005f, "150 kg does not move, and stops its pusher, m/s", m);
    check(F < 400.0f && F > 150.0f, "... who leans on it with no more than legs have, N", F);
    shove(150.0f, 5.0f, v, m, F);
    check(v < 0.01f && F <= 401.0f, "... nor at a run, N", F);
    shove(60.0f, 1.4f, v, m, F, PhysMat::Ice);
    check(F <= 0.15f * 1.05f * 75 * 9.81f && v > 0.05f, "on ice the soles slip: a push of no more than, N", F);

    // A run into a crate: what the runner loses the crate gets.
    Town t;
    const PropHandle b = t.props.spawn(heavy(20.0f), Vec3(0, 0, 3.0f));
    Pusher p;
    p.init(t.props, Vec3());
    p.want = Vec3(0, 0, 5.0f);
    float fast = 0.0f, up = 0.0f;
    for (int i = 0; i < 480; ++i) { t.pw.stepOnce(); fast = std::max(fast, t.body(b).v.z); up = std::max(up, t.props.pos(b).y); }
    within("run into 20 kg at 5 m/s: it leaves at (5 x 75/95 = 3.95)", fast, 3.2, 4.4);
    check(up < 0.25f, "... and does not take off, highest m", up);
    p.shutdown();
}

static void standing() {
    std::printf("standing on things\n");
    struct { const char* what; PropDef d; } on[] = {
        { "a 1 kg cardboard box", block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 1.0f) },
        { "a 0.4 kg plastic bucket", block("bucket", Vec3(0.3f, 0.28f, 0.3f), PhysMat::Plastic, 0.4f) },
        { "a crate", crate() },
        { "a crate on a crate", crate() },
    };
    for (int k = 0; k < 4; ++k) {
        Town t;
        const PropHandle a = t.props.spawn(on[k].d, Vec3());
        const float top = propMass(on[k].d).hi.y;
        if (k == 3) t.props.spawn(on[k].d, Vec3(0, top, 0));
        const float y = k == 3 ? 2 * top : top;
        t.run(0.5f);
        Pusher p;
        p.init(t.props, Vec3(0.05f, y + 0.05f, 0.03f));
        t.run(1.5f);
        float lo = 1e9f, hi = -1e9f, fast = 0.0f;
        for (int i = 0; i < 480; ++i) {
            t.pw.stepOnce();
            lo = std::min(lo, p.feet().y);
            hi = std::max(hi, p.feet().y);
            fast = std::max(fast, length(p.vel()));
        }
        char s[96];
        std::snprintf(s, sizeof(s), "%s: feet move in 2 s by, mm", on[k].what);
        check(p.grounded() && (hi - lo) < 0.0005f, s, (hi - lo) * 1000.0f);
        std::snprintf(s, sizeof(s), "... the feet are off its top by, mm");
        check(std::fabs(hi - y) < 0.006f, s, (hi - y) * 1000.0f);
        std::snprintf(s, sizeof(s), "... the fastest they ever go, mm/s");
        check(fast < 0.002f, s, fast * 1000.0f);
        const RigidBody& b = t.body(a);
        check(std::fabs(b.x.x) + std::fabs(b.x.z) < 0.003f, "... and it stays where it was, mm", (std::fabs(b.x.x) + std::fabs(b.x.z)) * 1000.0f);
        check(!b.awake, "... asleep under them", b.awake);
        // Stepping off: it does not jump up after them.
        p.want = Vec3(1.4f, 0, 0);
        float up = 0.0f;
        for (int i = 0; i < 480; ++i) { t.pw.stepOnce(); up = std::max(up, length(b.v)); }
        check(p.feet().y < 0.01f && up < 0.4f, "... they walk off it, its fastest, m/s", up);
        p.shutdown();
    }
}

// A low heavy box in the way is a step, a low light one is kicked along.
static void lowBox() {
    std::printf("a low box in the way\n");
    for (float kg : { 40.0f, 5.0f }) {
        Town t;
        const PropHandle a = t.props.spawn(block("low", Vec3(0.7f, 0.28f, 0.7f), PhysMat::Plank, kg, 0.5f), Vec3(0, 0, 2.0f));
        t.run(0.5f);
        Pusher p;
        p.init(t.props, Vec3());
        p.want = Vec3(0, 0, 1.4f);
        float high = 0.0f, up = 0.0f;
        for (int i = 0; i < 240 * 4; ++i) {
            t.pw.stepOnce();
            high = std::max(high, p.feet().y);
            up = std::max(up, std::fabs(p.vel().y));
        }
        const float moved = t.body(a).x.z - 2.0f;
        if (kg > 20.0f) {
            within("40 kg, 28 cm high: they step on it, feet at, m", high, 0.27, 0.30);
            check(p.feet().z > 3.5f && p.feet().y < 0.01f, "... and down the other side, z, m", p.feet().z);
            check(std::fabs(moved) < 0.10f, "... it hardly moves, m", moved);
            check(up < 2.35f, "... up and down it no faster than a fall of its 28 cm (2.35), m/s", up);
        } else {
            check(high < 0.02f && moved > 0.8f, "5 kg of the same: pushed along, m", moved);
        }
        p.shutdown();
    }
}

static void riding() {
    std::printf("riding\n");
    // A pallet pulled along at 1.5 m/s, turning at 0.5 rad/s.
    Town t;
    const PropHandle b = t.props.spawn(block("pallet", Vec3(1.2f, 0.15f, 1.0f), PhysMat::Plank, 25.0f), Vec3());
    Pusher p;
    p.init(t.props, Vec3(0.2f, 0.16f, 0.1f));
    t.run(1.0f);
    t.body(b).friction = 0.0f;
    const Vec3 rel0 = rotate(conjugate(t.body(b).q), p.feet() - t.body(b).x);
    float worst = 0.0f;
    for (int i = 0; i < 480; ++i) {
        RigidBody& r = t.body(b);
        r.awake = true;
        const float k = std::min(1.0f, (float)i / 120.0f);
        r.v = Vec3(1.5f * k, r.v.y, 0);
        r.w = Vec3(0, 0.5f * k, 0);
        t.pw.stepOnce();
        worst = std::max(worst, length(rotate(conjugate(r.q), p.feet() - r.x) - rel0));
    }
    check(worst < 0.05f, "a moving, turning pallet: feet slide on it by, m", worst);
    within("... it has turned them by, rad", p.carriedYaw(), 0.80, 0.90);
    // Snatched away at 2 g: rubber on wood holds 0.8 g, so they are left behind.
    const float x0 = p.feet().x;
    for (int i = 0; i < 48; ++i) { RigidBody& r = t.body(b); r.awake = true; r.v.x += 2 * 9.81f / 240.0f; t.pw.stepOnce(); }
    const float went = p.feet().x - x0;
    within("snatched away at 2 g for 0.2 s: they go, m (it goes 0.69)", went, 0.30, 0.55);
    p.shutdown();
}

static void landing() {
    std::printf("landing, kerbs, small things\n");
    {
        // Off a metre-high ledge onto a crate.
        Town t;
        const PropHandle b = t.props.spawn(crate(), Vec3());
        t.run(0.5f);
        Pusher p;
        p.init(t.props, Vec3(0, 1.6f, 0));
        float deep = 0.0f, up = 0.0f, low = 1.0f;
        bool down = false;
        for (int i = 0; i < 480; ++i) {
            t.pw.stepOnce();
            deep = std::max(deep, p.crouch());
            down |= p.grounded();
            if (down) up = std::max(up, p.vel().y);
            low = std::min(low, t.body(b).x.y);
        }
        within("a metre down onto a crate: the knees bend by, m", deep, 0.10, 0.45);
        check(p.grounded() && std::fabs(p.feet().y - 0.6f) < 0.006f, "... and they stand on it, m", p.feet().y);
        check(up < 1.6f, "... not thrown back up, m/s", up);
        check(low > 0.29f, "... the crate not pressed into the ground, its middle at, m", low);
        p.jump(2.5f);
        float top = 0.0f;
        for (int i = 0; i < 240; ++i) { t.pw.stepOnce(); top = std::max(top, p.feet().y); }
        within("a jump off it at 2.5 m/s rises, m", top - 0.6, 0.29, 0.33);
        p.shutdown();
    }
    {
        Town t;
        t.world.addBox(Vec3(0, 0.075f, 3), Vec3(2, 0.075f, 1), (uint8_t)PhysMat::Concrete);
        t.world.addBox(Vec3(0, 1.0f, 6), Vec3(2, 1.0f, 0.1f), (uint8_t)PhysMat::Brick);
        t.world.build();
        const PropHandle c = t.props.spawn(ball("ball", 0.11f, PhysMat::Rubber, 0.45f), Vec3(0, 0, 1));
        Pusher p;
        p.init(t.props, Vec3());
        p.want = Vec3(0, 0, 1.4f);
        float kick = 0.0f, bump = 0.0f;
        for (int i = 0; i < 8 * 240; ++i) {
            t.pw.stepOnce();
            if (t.body(c).x.z < 1.8f) kick = std::max(kick, std::fabs(t.body(c).v.y));
            bump = std::max(bump, std::fabs(p.vel().y));
        }
        check(p.feet().z > 5.5f && p.feet().z < 5.66f && p.feet().y < 0.01f, "over a kerb and up to a wall, stopped at z, m", p.feet().z);
        check(kick < 0.3f, "a ball in the way is walked along, not kicked up, m/s", kick);
        check(bump < 1.72f, "up and down the kerb no faster than a fall of its 15 cm (1.72), m/s", bump);
        p.shutdown();
    }
    {
        // Between a crate and a wall: nobody is pushed through anything.
        Town t;
        t.world.addBox(Vec3(0, 1.0f, 2.6f), Vec3(2, 1.0f, 0.5f), (uint8_t)PhysMat::Brick);
        t.world.build();
        const PropHandle c = t.props.spawn(crate(), Vec3(0, 0, 1.5f));
        Pusher p;
        p.init(t.props, Vec3());
        p.want = Vec3(0, 0, 1.4f);
        t.run(4.0f);
        const RigidBody& b = t.body(c);
        check(b.x.z + 0.3f < 2.105f && p.feet().z < 1.56f, "a crate shoved against a wall: its face at, m", b.x.z + 0.3f);
        const float z = p.feet().z;
        t.run(1.0f);
        check(std::fabs(p.feet().z - z) < 0.002f, "... and both stand still, mm", (p.feet().z - z) * 1000.0f);
        p.shutdown();
    }
}

static void everywhere() {
    std::printf("30, 60, 144 fps and a kilometre out\n");
    float at[4] = {};
    for (int k = 0; k < 4; ++k) {
        const int fps[4] = { 30, 60, 144, 60 };
        const Vec3 o = k == 3 ? Vec3(1000, 0, -1000) : Vec3();
        Town t;
        t.pw.maxStepsPerFrame = 16;
        const PropHandle b = t.props.spawn(crate(), o + Vec3(0, 0, 1.0f));
        const PropHandle c = t.props.spawn(block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 1.0f), o + Vec3(5, 0, 0));
        Pusher p, q;
        p.init(t.props, o);
        q.init(t.props, o + Vec3(5, 0.31f, 0));
        for (int i = 0; i < fps[k]; ++i) t.pw.step(1.0f / (float)fps[k]);
        p.want = Vec3(0, 0, 1.4f);
        for (int i = 0; i < 3 * fps[k]; ++i) t.pw.step(1.0f / (float)fps[k]);
        at[k] = t.props.pos(b).z - o.z;
        float lo = 1e9f, hi = -1e9f;
        for (int i = 0; i < fps[k]; ++i) { t.pw.step(1.0f / (float)fps[k]); lo = std::min(lo, q.feet().y); hi = std::max(hi, q.feet().y); }
        char s[96];
        std::snprintf(s, sizeof(s), "%s%d fps: standing on a carton, feet move by, mm", k == 3 ? "1.4 km out, " : "", fps[k]);
        check(q.grounded() && hi - lo < 0.0008f, s, (hi - lo) * 1000.0f);
        (void)c;
        p.shutdown();
        q.shutdown();
    }
    check(std::fabs(at[0] - at[1]) < 0.03f && std::fabs(at[2] - at[1]) < 0.03f, "the shoved crate gets as far at every rate, m apart",
          std::max(std::fabs(at[0] - at[1]), std::fabs(at[2] - at[1])));
    check(std::fabs(at[3] - at[1]) < 0.05f, "... and a kilometre out, m apart", at[3] - at[1]);
}

static void cost() {
    std::printf("cost\n");
    Town t;
    for (int i = 0; i < 200; ++i) t.props.spawn(crate(), Vec3((float)(i % 20) * 3.0f, 0.0f, (float)(i / 20) * 3.0f));
    std::vector<std::unique_ptr<Pusher>> crowd;
    for (int i = 0; i < 100; ++i) {
        crowd.push_back(std::make_unique<Pusher>());
        crowd.back()->init(t.props, Vec3((float)(i % 20) * 3.0f + 1.5f, 0, (float)(i / 20) * 3.0f + 1.5f));
        crowd.back()->want = Vec3(std::sin((float)i), 0, std::cos((float)i)) * 1.4f;
    }
    t.run(1.0f);
    double best = 1e9;
    for (int k = 0; k < 40; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int s = 0; s < 4; ++s) for (auto& p : crowd) p->beforeStep(1.0f / 240.0f);
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    }
    check(best < 0.5, "100 people among 200 crates, ms per 60 Hz frame", best);
    for (auto& p : crowd) p->shutdown();
}

int main() {
    shoving();
    standing();
    lowBox();
    riding();
    landing();
    everywhere();
    cost();
    return finish();
}
