// =============================================================================
//  phys_props_float.cpp - loose things in water: how deep, which way up, how
//  fast they bob, how they go down, and that still water lets them sleep.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_float.cpp
//       src\phys\Buoyancy.cpp src\phys\Pusher.cpp src\phys\Hold.cpp src\phys\Prop.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_float.exe
// =============================================================================
#include "phys_props_kit.h"
#include "../src/phys/Buoyancy.h"
#include "../src/phys/Pusher.h"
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

static const float kRho = 1025.0f, kG = 9.81f;

// Still, flowing, or a swell going to +X.
struct Sea {
    float level = 3.0f;
    Vec3  flow;
    float amp = 0.0f, k = 0.0f;
    bool  shore = false;                    // no water at x < 0
    int   asked = 0;
    static bool at(void* user, float x, float, double t, WaterAt& out) {
        Sea& s = *(Sea*)user;
        ++s.asked;
        if (s.shore && x < 0.0f) return false;
        out.height = s.level;
        out.vel = s.flow;
        if (s.amp > 0.0f) {
            const float w = std::sqrt(kG * s.k), p = s.k * x - (float)std::fmod((double)w * t, 2.0 * 3.14159265358979);
            out.height += s.amp * std::sin(p);
            out.vel += Vec3(s.amp * w * std::sin(p), -s.amp * w * std::cos(p), 0.0f);
        }
        return true;
    }
};

struct Pool {
    Sea      sea;
    Town     t;
    Buoyancy water;
    Pool() { t.pw.maxStepsPerFrame = 16; water.init(t.props, &Sea::at, &sea); }
    ~Pool() { water.shutdown(); }
    PropHandle put(const PropDef& d, const Vec3& pos, const Quat& q = Quat::identity()) { return t.props.spawn(d, pos, q); }
    // Under the surface, its middle, m.
    float deep(PropHandle h) { return sea.level - t.body(h).x.y; }
    float settle(PropHandle h, float most) {
        float s = 0.0f;
        while (t.body(h).awake && s < most) { t.run(0.1f); s += 0.1f; }
        return s;
    }
};

static bool swellSea(void*, float x, float, double t, WaterAt& w) {
    // 0.5 m high, 20 m long, over a bed 8 m down.
    const float k = 2.0f * PI / 20.0f, om = std::sqrt(9.81f * k), p = k * x - om * (float)t;
    w = WaterAt();
    w.height = 8.0f + 0.25f * std::sin(p);
    w.vel = Vec3(0.25f * om * std::sin(p), -0.25f * om * std::cos(p), 0);
    w.fade = k;
    return true;
}

// What a sleeper sees of the water.
static void sleepers() {
    std::printf("sleepers and the water\n");
    {
        // A football asleep on a quay a metre over 9 m of water, kicked off it.
        float low[2];
        for (int k = 0; k < 2; ++k) {
            Sea sea;
            sea.level = 9.0f;
            Town t;
            t.world.addBox(Vec3(-5.0f, 5.0f, 0), Vec3(5.0f, 5.0f, 5.0f), (uint8_t)PhysMat::Concrete);
            t.world.build();
            Buoyancy water;
            water.init(t.props, &Sea::at, &sea);
            const PropHandle h = t.props.spawn(ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(-0.3f, 10.0f, 0));
            if (k) t.run(3.0f);
            const bool slept = !t.body(h).awake;
            t.pw.rigids().wakeGroup(t.body(h).group);
            t.body(h).v = Vec3(1.5f, 0, 0);
            low[k] = 10.0f;
            for (int i = 0; i < 960; ++i) { t.pw.stepOnce(); low[k] = std::min(low[k], t.body(h).x.y); }
            if (k) check(slept, "a football asleep on a quay", slept);
            water.shutdown();
        }
        within("... kicked into the water goes as deep as one that never slept, m apart", std::fabs(low[1] - low[0]), 0, 0.10);
        within("... and that is, its middle over the bed, m of 9", low[1], 8.3, 9.1);
    }
    {
        Town t;
        Buoyancy water;
        water.init(t.props, &swellSea, nullptr);
        std::vector<PropHandle> all;
        for (int i = 0; i < 30; ++i) all.push_back(t.props.spawn(block("stone", Vec3(0.3f), PhysMat::Stone), Vec3(1.0f * (float)i, 0.05f, 0)));
        const PropHandle bin = t.props.spawn(block("bin", Vec3(0.5f), PhysMat::Plastic, 160.0f), Vec3(-3.0f, 0.05f, 0));
        t.run(5.0f);
        float fast = 0.0f;
        for (int i = 0; i < 2400; ++i) { t.pw.stepOnce(); fast = std::max(fast, length(t.body(bin).v)); }
        int awake = 0;
        for (PropHandle h : all) awake += t.body(h).awake;
        check(awake == 0, "thirty stones on the bed under a swell: awake after 15 s", awake);
        // The surface goes round at 0.44 m/s; 8 m down e^(-2 pi 8 / 20) = 0.08 of it.
        check(fast < 0.05f, "... a full bin beside them is moved by it at, m/s", fast);
        water.shutdown();
    }
}

static float tiltOf(const Quat& q, const Vec3& axis) { return std::acos(clampf(std::fabs(rotate(q, axis).y), 0.0f, 1.0f)) * RAD2DEG; }

static void drafts() {
    std::printf("how deep it sits\n");
    {
        Pool p;
        const PropHandle h = p.put(block("raft", Vec3(1.0f, 0.4f, 1.2f), PhysMat::Plank), Vec3(0, 2.7f, 0));
        p.settle(h, 30.0f);
        const float want = 0.4f * p.t.props.mass(h) / (0.4f * 1.2f) / kRho;
        within("a block of plank: its bottom under by, cm (weight over water)", (p.deep(h) + 0.2f) * 100.0f, want * 99.0f, want * 101.0f);
        within("... level, degrees", tiltOf(p.t.body(h).q, Vec3(0, 1, 0)), 0, 0.2);
        within("... under water of all of it", p.water.under(h), want / 0.4f * 0.99f, want / 0.4f * 1.01f);
    }
    {
        Pool p;
        const PropHandle h = p.put(crate(), Vec3(0, 2.7f, 0));
        p.settle(h, 30.0f);
        // Water stands inside as high as outside: the boards alone hold it up.
        const float wood = p.t.props.massOf(p.t.props.type(h)).solid, share = wood / (0.6f * 0.6f * 0.6f);
        const float want = p.t.props.mass(h) / (kRho * 0.36f * share);
        within("a crate of boards with gaps: under by, cm (as deep as solid wood)", (p.deep(h) + 0.3f) * 100.0f, want * 98.0f, want * 102.0f);
    }
    {
        Pool p;
        const PropHandle h = p.put(ball("beach", 0.2f, PhysMat::Plastic, 0.1f, 0.99f), Vec3(0, 3.2f, 0));
        p.settle(h, 30.0f);
        // pi r k^2 (roughly) of water weighs 100 g.
        float k = 0.0f;
        while (PI * k * k * (0.2f - k / 3.0f) * kRho < 0.1f) k += 1e-5f;
        within("a beach ball of 100 g: in by, mm", (p.deep(h) + 0.2f) * 1000.0f, k * 1000.0f - 1.0f, k * 1000.0f + 1.0f);
    }
    {
        Pool p;
        const PropHandle h = p.put(ball("log ball", 0.15f, PhysMat::Plank), Vec3(0, 3.0f, 0));
        p.settle(h, 30.0f);
        const float V = 4.0f / 3.0f * PI * 0.15f * 0.15f * 0.15f;
        within("a wooden ball: share under (weight over water)", p.water.under(h), p.t.props.mass(h) / (V * kRho) * 0.99f, p.t.props.mass(h) / (V * kRho) * 1.01f);
    }
}

static void whichWayUp() {
    std::printf("which way up\n");
    {
        Pool p;
        const PropHandle h = p.put(board(), Vec3(0, 3.2f, 0), Quat::axisAngle(Vec3(1, 0, 0), 1.4f));
        p.t.run(6.0f);
        within("a plank put in on its edge lies flat, degrees off", tiltOf(p.t.body(h).q, Vec3(0, 1, 0)), 0, 3);
        const PropHandle e = p.put(board(), Vec3(5, 3.0f, 0), Quat::axisAngle(Vec3(0, 0, 1), 1.5f));
        p.t.run(12.0f);
        within("... and one put in on its end", tiltOf(p.t.body(e).q, Vec3(0, 1, 0)), 0, 3);
    }
    {
        Pool p;
        const PropHandle h = p.put(drum(), Vec3(0, 2.8f, 0));
        p.t.run(12.0f);
        const float lie = 90.0f - tiltOf(p.t.body(h).q, Vec3(0, 1, 0));
        within("a drum stood dead upright in the water lies down, its axis off level by, degrees", lie, 0, 3);
        const float V = PI * 0.29f * 0.29f * (0.4f + 4.0f / 3.0f * 0.29f);
        within("... share under (18 kg over water)", p.water.under(h), 18.0f / (V * kRho) * 0.98f, 18.0f / (V * kRho) * 1.02f);
        // It is round: which stave is up is nobody's business.
        p.t.pw.rigids().wakeGroup(p.t.body(h).group);
        p.t.body(h).w = rotate(p.t.body(h).q, Vec3(0, 1, 0)) * 2.0f;
        p.t.run(0.5f);
        const float w1 = std::fabs(dot(p.t.body(h).w, rotate(p.t.body(h).q, Vec3(0, 1, 0))));
        within("... turned at 2 rad/s it goes on turning, after 0.5 s", w1, 1.0, 2.0);
    }
    {
        // A cube of half water's weight does not float flat: with a side level
        // it is top heavy, and it goes over on to an edge or a corner.
        Pool p;
        const PropHandle h = p.put(block("cube", Vec3(0.4f), PhysMat::Plank), Vec3(0, 2.8f, 0), Quat::axisAngle(normalize(Vec3(1, 0, 0.3f)), 0.05f));
        p.t.run(20.0f);
        const Quat q = p.t.body(h).q;
        const float lean = std::min(tiltOf(q, Vec3(1, 0, 0)), std::min(tiltOf(q, Vec3(0, 1, 0)), tiltOf(q, Vec3(0, 0, 1))));
        within("a wooden cube lies edge or corner up, its nearest side off level by, degrees", lean, 35, 56);
    }
    {
        // A table, top up: its legs hang, its top floats.
        PropDef d;
        d.name = "table";
        PropPiece top;
        top.material = PhysMat::Plank;
        PropShape s;
        s.half = Vec3(0.6f, 0.02f, 0.4f);
        s.c = Vec3(0, 0.73f, 0);
        top.shapes.push_back(s);
        d.pieces.push_back(top);
        for (int i = 0; i < 4; ++i) {
            PropPiece leg;
            leg.material = PhysMat::Plank;
            s.half = Vec3(0.03f, 0.355f, 0.03f);
            s.c = Vec3(i & 1 ? 0.55f : -0.55f, 0.355f, i & 2 ? 0.35f : -0.35f);
            leg.shapes.push_back(s);
            d.pieces.push_back(leg);
        }
        Pool p;
        const PropHandle h = p.put(d, Vec3(0, 2.6f, 0));
        p.t.run(15.0f);
        const float top0 = (p.t.props.pos(h) + rotate(p.t.props.rot(h), Vec3(0, 0.73f, 0))).y;
        within("a table: its top lies on the water, m over it", top0 - p.sea.level, -0.06, 0.06);
    }
}

static void bobbing() {
    std::printf("bobbing\n");
    Pool p;
    PropDef d = block("box", Vec3(0.8f, 0.3f, 0.8f), PhysMat::Plank);
    const PropHandle h = p.put(d, Vec3(0, 2.7f, 0));
    p.settle(h, 30.0f);
    const float m = p.t.props.mass(h), y0 = p.t.body(h).x.y;
    p.t.props.place(h, p.t.props.pos(h) + Vec3(0, -0.04f, 0), p.t.props.rot(h));
    // From one upward crossing to the next.
    std::vector<float> up, peak;
    float last = p.t.body(h).x.y, top = 0.0f;
    for (int i = 0; i < 240 * 8; ++i) {
        p.t.pw.stepOnce();
        const float y = p.t.body(h).x.y;
        if (last < y0 && y >= y0) { up.push_back((float)i / 240.0f); if (up.size() > 1) peak.push_back(top); top = 0.0f; }
        top = std::max(top, y - y0);
        last = y;
    }
    const float T = up.size() > 2 ? up[2] - up[1] : 0.0f;
    const float want = 2.0f * PI * std::sqrt((m + 0.64f * m) / (kRho * kG * 0.64f));
    within("a 0.8 m box of plank bobs once in, s (2 pi sqrt((m + 0.64 m) / rho g A))", T, want * 0.95f, want * 1.05f);
    within("... each time lower, by a factor", peak.size() > 1 ? peak[1] / peak[0] : 0.0f, 0.2, 0.7);
    within("... and is asleep after, s", p.settle(h, 30.0f), 0, 12);

    // Nothing gets livelier by itself, not even what weighs next to nothing.
    for (float kg : { 0.05f, 1.0f }) {
        Pool q;
        char n[32];
        std::snprintf(n, sizeof(n), "carton%g", kg);
        const PropHandle c = q.put(block(n, Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, kg, 0.98f), Vec3(0, 3.0f, 0));
        q.t.run(1.0f);
        float worst = 0.0f;
        for (int i = 0; i < 240 * 5; ++i) { q.t.pw.stepOnce(); worst = std::max(worst, length(q.t.body(c).v)); }
        check(worst < 0.15f && !q.t.body(c).awake, kg < 0.1f ? "50 g of foil box: after 1 s it moves at most, m/s, and sleeps" : "1 kg carton: the same", worst);
    }
}

static void sinking() {
    std::printf("going down, coming up\n");
    {
        Pool p;
        const PropHandle h = p.put(cabinet("tight"), Vec3(0, 2.6f, 0), Quat::axisAngle(Vec3(1, 0, 0), 0.1f));
        p.t.run(20.0f);
        within("a tight steel cabinet floats: share under", p.water.under(h), 45.0f / (0.729f * kRho) * 0.97f, 45.0f / (0.729f * kRho) * 1.03f);
        within("... on its back or side, its long way level within, degrees", 90.0f - tiltOf(p.t.body(h).q, Vec3(0, 1, 0)), 0, 5);
    }
    {
        // Gaps round the doors: 7 m of them, 2.5 mm wide.
        Pool p;
        const PropHandle h = p.put(cabinet("leaky", 0.018f), Vec3(0, 2.6f, 0), Quat::axisAngle(Vec3(1, 0, 0), 1.5f));
        p.t.run(3.0f);
        check(p.water.under(h) < 0.5f, "one with gaps: after 3 s still up, share under", p.water.under(h));
        float t = 3.0f;
        float lean = 0.0f;
        while (p.water.under(h) < 0.999f && t < 300.0f) {
            p.t.run(0.25f);
            t += 0.25f;
            lean = std::max(lean, 90.0f - tiltOf(p.t.body(h).q, Vec3(0, 1, 0)));
        }
        // The water inside is as wide as the thing, so what is left to hold it
        // level is nothing until it is half full, and it lists till a corner
        // comes out: atan(2 T / L) at a quarter full, at most the diagonal
        // atan(D / L) with D = 0.45 and L = 1.8.
        within("... listing on its way down, degrees at most", lean, 7.1, 14.1);
        // Water comes in at 0.6 a sqrt(2 g head): the head is its 45 kg over
        // 1.6 m^2, 27 mm, and 0.73 m/s. By the 0.42 of them that are under at
        // first that is 3.3 l/s, by all of them 8.
        within("... under after, s (0.68 m^3 at 3.3 to 8 l/s)", t, 85, 206);
        float fast = 0.0f;
        for (int i = 0; i < 240 * 30; ++i) { p.t.pw.stepOnce(); fast = std::max(fast, -p.t.body(h).v.y); }
        within("... goes down at, m/s", fast, 0.1, 0.8);
        within("... and lies on the bottom, its middle at, m", p.t.body(h).x.y, 0.2, 0.95);
        const float in = p.t.props.wet(h).inside;
        within("... with, m^3 of water in it", in, 0.6, 0.73);
        // Taken out of the water it runs out again.
        p.sea.level = -10.0f;
        p.t.run(120.0f);
        p.t.props.hit(h, Vec3(0, 5, 0), p.t.body(h).x);
        p.t.run(150.0f);
        check(p.t.props.wet(h).inside < 0.05f, "... which runs out when the sea has gone, m^3 left", p.t.props.wet(h).inside);
        const float left = 45.0f + kRho * p.t.props.wet(h).inside;
        within("... and it weighs its 45 kg and what is left in it", p.t.body(h).mass(), left - 0.5f, left + 0.5f);
    }
    {
        Pool p;
        p.sea.level = 40.0f;
        const PropHandle h = p.put(block("lead", Vec3(0.2f), PhysMat::Stone), Vec3(0, 38.0f, 0));
        p.t.run(5.0f);
        const float m = p.t.props.mass(h);
        const float lo = std::sqrt(2.0f * (m - kRho * 0.008f) * kG / (kRho * 1.3f * 0.04f * 1.3f)), hi = std::sqrt(2.0f * (m - kRho * 0.008f) * kG / (kRho * 0.8f * 0.04f));
        within("a 20 cm block of stone goes down at, m/s (drag coefficient 0.8 to 1.3)", -p.t.body(h).v.y, lo, hi);
        check(length(p.t.body(h).w) < 3.0f, "... tumbling at no more than, rad/s", length(p.t.body(h).w));
    }
    {
        // A football let go of a metre down.
        Pool p;
        const PropHandle h = p.put(ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(0, 1.9f, 0));
        float fast = 0.0f, top = 0.0f;
        for (int i = 0; i < 480; ++i) { p.t.pw.stepOnce(); fast = std::max(fast, p.t.body(h).v.y); top = std::max(top, p.t.body(h).x.y); }
        const float vt = std::sqrt(2.0f * (0.00557f * kRho - 0.43f) * kG / (kRho * 0.5f * 0.038f));
        within("a football let go 1 m down comes up at, m/s (drag coefficient 0.5)", fast, vt * 0.85f, vt * 1.1f);
        within("... and jumps out of the water by, m", top - 0.11f - p.sea.level, 0.0, 0.35);
    }
}

static void moving() {
    std::printf("water that moves\n");
    {
        Pool p;
        p.sea.flow = Vec3(1.0f, 0, 0);
        const PropHandle h = p.put(crate(), Vec3(0, 2.7f, 0));
        p.t.run(10.0f);
        within("in a current of 1 m/s a crate goes, m/s", p.t.body(h).v.x, 0.95, 1.01);
        check(p.t.body(h).awake, "... and does not fall asleep on it", 1);
    }
    {
        // 20 m swell, 0.5 m either way: period 3.6 s.
        Pool p;
        p.sea.amp = 0.5f;
        p.sea.k = 2.0f * PI / 20.0f;
        const PropHandle h = p.put(block("box", Vec3(0.8f, 0.3f, 0.8f), PhysMat::Plank), Vec3(0, 2.85f, 0));
        p.t.run(8.0f);
        float worst = 0.0f, lean = 0.0f, far = 0.0f;
        const float rest = 0.15f - 0.3f * p.t.props.mass(h) / (0.192f * kRho);
        const float x0 = p.t.body(h).x.x;
        for (int i = 0; i < 240 * 12; ++i) {
            p.t.pw.stepOnce();
            WaterAt w;
            Sea::at(&p.sea, p.t.body(h).x.x, p.t.body(h).x.z, p.t.pw.timeNow(), w);
            worst = std::max(worst, std::fabs(p.t.body(h).x.y - w.height - rest));
            lean = std::max(lean, tiltOf(p.t.body(h).q, Vec3(0, 1, 0)));
            far = std::max(far, std::fabs(p.t.body(h).x.x - x0));
        }
        check(worst < 0.06f, "over a swell of 0.5 m it rides the surface within, m", worst);
        within("... leaning with it, degrees at most (the slope is 8.9)", lean, 5, 20);
        check(far < 6.0f, "... round and round, drifting off by, m in 12 s", far);
        check(p.t.body(h).awake, "... awake", 1);
    }
    {
        Pool p;
        std::vector<PropHandle> all;
        for (int i = 0; i < 9; ++i) all.push_back(p.put(i % 3 ? crate() : i % 2 ? drum() : board(), Vec3((float)(i % 3) * 2.5f, 2.9f, (float)(i / 3) * 2.5f)));
        float t = 0.0f;
        bool up = true;
        while (up && t < 40.0f) { p.t.run(0.5f); t += 0.5f; up = false; for (PropHandle h : all) up = up || p.t.body(h).awake; }
        check(t < 25.0f, "nine things on still water all sleep after, s", t);
        const Vec3 y = p.t.body(all[1]).x;
        p.sea.level += 0.3f;
        p.t.run(6.0f);
        within("... the water rises 0.3 m and they with it, m", p.t.body(all[1]).x.y - y.y, 0.28, 0.32);
    }
    {
        // Off a quay into the water; what stays on the quay stays dry.
        Pool p;
        p.sea.shore = true;
        p.sea.level = 0.6f;
        const PropHandle h = p.put(crate(), Vec3(-0.6f, 0, 0)), w = p.put(crate(), Vec3(0.8f, 0, 0));
        p.t.run(8.0f);
        check(p.water.under(h) == 0.0f && !p.t.body(h).awake, "a crate on the shore: under water by", p.water.under(h));
        check(p.water.under(w) > 0.3f, "... and one beside it in the water", p.water.under(w));
    }
}

static void splashes() {
    std::printf("going in\n");
    Pool p;
    p.sea.level = 5.0f;
    const PropHandle h = p.put(block("box", Vec3(0.5f), PhysMat::Plank, 40.0f), Vec3(0, 7.0f, 0));
    float fast = 0.0f;
    int   n = 0;
    float e = 0.0f, v = 0.0f, deep = 0.0f;
    for (int i = 0; i < 240 * 6; ++i) {
        p.t.pw.stepOnce();
        fast = std::max(fast, -p.t.body(h).v.y);
        deep = std::max(deep, p.deep(h) + 0.25f);
        for (const WaterHit& w : p.water.hits()) { ++n; if (w.energy > e) { e = w.energy; v = w.speed; } }
        p.water.clearHits();
    }
    within("40 kg box dropped 2 m into water: meets it at, m/s (sqrt(2 g h))", v, 6.0, 6.4);
    within("... gives the splash, J of its 785", e, 200, 700);
    check(n >= 1 && n <= 3, "... in so many splashes", n);
    // With nothing but the water's weight against it, it would go 1.27 m.
    within("... goes in, m", deep, 0.35, 1.27);
}

static void onARaft() {
    std::printf("a person on a raft\n");
    Pool p;
    const PropHandle h = p.put(block("raft", Vec3(2.4f, 0.3f, 2.4f), PhysMat::Plank), Vec3(0, 2.8f, 0));
    p.settle(h, 30.0f);
    const float y0 = p.t.body(h).x.y;
    Pusher man;
    man.init(p.t.props, Vec3(0.2f, y0 + 0.16f, 0));
    p.t.run(10.0f);
    within("75 kg get on: it goes down by, mm (75 / rho A)", (y0 - p.t.body(h).x.y) * 1000.0f, 75.0f / (kRho * 5.76f) * 900.0f, 75.0f / (kRho * 5.76f) * 1150.0f);
    check(man.standingOn() == h, "... and it carries them", 1);
    man.want = Vec3(1.0f, 0, 0);
    p.t.run(0.7f);
    man.want = Vec3();
    p.t.run(6.0f);
    const float lean = tiltOf(p.t.body(h).q, Vec3(0, 1, 0));
    within("... walked 0.7 m to the side, it leans, degrees", lean, 0.3, 6);
    check(man.standingOn() == h, "... and they still stand", man.feet().y);
    man.shutdown();
}

static void rates() {
    std::printf("30, 60, 144 fps and a kilometre out\n");
    float y[4], x[4];
    for (int k = 0; k < 4; ++k) {
        const float fps[4] = { 30, 60, 144, 60 };
        Pool p;
        p.sea.amp = 0.3f;
        p.sea.k = 2.0f * PI / 12.0f;
        // A whole number of waves out.
        const Vec3 o = k == 3 ? Vec3(1008.0f, 0, -1000) : Vec3();
        const PropHandle h = p.put(crate(), o + Vec3(0, 2.7f, 0));
        for (int i = 0; i < (int)(8.0f * fps[k]); ++i) p.t.pw.step(1.0f / fps[k]);
        while (p.t.pw.timeNow() < 8.0 - 1e-4) p.t.pw.stepOnce();
        y[k] = p.t.body(h).x.y;
        x[k] = p.t.body(h).x.x - o.x;
    }
    const float dy = std::max({ std::fabs(y[0] - y[1]), std::fabs(y[2] - y[1]) }), dx = std::max({ std::fabs(x[0] - x[1]), std::fabs(x[2] - x[1]) });
    check(dy < 0.001f && dx < 0.001f, "8 s of swell: a crate's place at 30, 60 and 144 fps differs by, m", std::max(dx, dy));
    check(std::fabs(y[3] - y[1]) < 0.02f && std::fabs(x[3] - x[1]) < 0.05f, "... and 1.4 km out by, m", std::max(std::fabs(y[3] - y[1]), std::fabs(x[3] - x[1])));
}

static void cost() {
    std::printf("what it costs\n");
    Pool p;
    p.sea.amp = 0.2f;
    p.sea.k = 0.4f;
    std::vector<PropHandle> all;
    for (int i = 0; i < 150; ++i)
        all.push_back(p.put(i % 3 == 0 ? crate() : i % 3 == 1 ? drum() : board(), Vec3((float)(i % 15) * 2.5f, 3.0f, (float)(i / 15) * 2.5f)));
    p.t.run(4.0f);
    auto lap = [&](int steps) {
        const auto a = std::chrono::steady_clock::now();
        for (int i = 0; i < steps; ++i) p.water.beforeStep(1.0f / 240.0f);
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / steps;
    };
    double best = 1e9;
    for (int k = 0; k < 20; ++k) { best = std::min(best, lap(8)); for (PropHandle h : all) p.t.body(h).force = p.t.body(h).torque = Vec3(); p.t.run(0.05f); }
    check(best * 4.0 < 0.35, "150 things on a swell, the water's part, ms per frame at 60", best * 4.0);
    double whole = 1e9;
    for (int k = 0; k < 10; ++k) {
        const auto a = std::chrono::steady_clock::now();
        p.t.run(1.0f / 60.0f * 4.0f);
        whole = std::min(whole, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 4.0);
    }
    std::printf("        with the solver, one thread: %.3f ms per frame\n", whole);
    g_news = 0;
    g_count = true;
    p.t.run(0.5f);
    g_count = false;
    check(g_news == 0, "... allocations in 120 steps", (double)g_news);

    Pool q;
    for (int i = 0; i < 512; ++i) q.put(i % 2 ? crate() : board(), Vec3((float)(i % 32) * 2.6f, 2.72f, (float)(i / 32) * 2.6f));
    q.t.run(25.0f);
    int up = 0;
    for (int i = 0; i < 512; ++i) up += q.t.body(q.t.props.at(i)).awake;
    check(up == 0, "512 on still water, still awake after 25 s", up);
    double ms = 1e9;
    for (int k = 0; k < 5; ++k) {
        const auto a = std::chrono::steady_clock::now();
        for (int i = 0; i < 240; ++i) q.water.beforeStep(1.0f / 240.0f);
        ms = std::min(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 60.0);
    }
    check(ms < 0.02, "... and asleep the water costs, ms per frame", ms);
    const auto a = std::chrono::steady_clock::now();
    q.t.run(1.0f);
    std::printf("        with the world's own pass over sleepers: %.3f ms per frame\n",
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 60.0);
}

int main() {
    sleepers();
    drafts();
    whichWayUp();
    bobbing();
    sinking();
    moving();
    splashes();
    onARaft();
    rates();
    cost();
    return finish();
}
