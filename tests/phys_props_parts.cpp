// =============================================================================
//  phys_props_parts.cpp - things of several pieces, and of odd shapes: where
//  they balance, what fits under them, what they do in the hands, underfoot,
//  in the water and next to a charge.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_parts.cpp
//       src\phys\PhysEvents.cpp src\phys\Buoyancy.cpp src\phys\Blast.cpp src\phys\Hold.cpp src\phys\Pusher.cpp
//       src\phys\Prop.cpp src\phys\PhysMaterial.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_parts.exe
// =============================================================================
#include "phys_props_kit.h"
#include "../src/phys/Blast.h"
#include "../src/phys/Hold.h"
#include "../src/phys/PhysEvents.h"
#include "../src/phys/Pusher.h"
#include <algorithm>
#include <chrono>
using namespace props;

static PropDef hullOf(const char* name, const std::vector<Vec3>& pts, PhysMat m) {
    PropDef d = block(name, Vec3(1.0f), m);
    PropShape& s = d.pieces[0].shapes[0];
    s.kind = PropShapeKind::Hull;
    s.c = Vec3();
    s.points = pts;
    return d;
}

static std::vector<Vec3> corners(const Vec3& lo, const Vec3& hi) {
    std::vector<Vec3> p;
    for (int i = 0; i < 8; ++i) p.push_back(Vec3(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z));
    return p;
}

static void balance() {
    std::printf("where it balances\n");
    // By hand: 0.0384 m^3 of top at 0.73, four legs of 0.002556 at 0.355.
    const float by = (0.0384f * 0.73f + 4.0f * 0.002556f * 0.355f) / (0.0384f + 4.0f * 0.002556f);
    {
        Town t;
        const PropHandle h = t.props.spawn(table(), Vec3());
        within("a table: its centre of mass at, m", t.body(h).x.y, by - 0.001f, by + 0.001f);
        t.run(3.0f);
        check(!t.body(h).awake && std::fabs(t.props.pos(h).y) < 0.003f, "... stands on its legs, asleep, its feet off the floor by, m", t.props.pos(h).y);
    }
    // It goes over once its centre is past the outside of its legs.
    const float tip = std::atan2(0.38f, by) * 180.0f / PI;
    for (float off : { -5.0f, 5.0f }) {
        Town t;
        const float a = (tip + off) * PI / 180.0f;
        const Vec3 edge(0, 0, 0.38f);
        const Quat q = Quat::axisAngle(Vec3(1, 0, 0), a);
        const PropHandle h = t.props.spawn(table(), Vec3());
        t.props.place(h, edge - rotate(q, edge) + Vec3(0, 0.001f, 0), q);
        t.run(4.0f);
        const float up = rotate(t.props.rot(h), Vec3(0, 1, 0)).y;
        char s[90];
        std::snprintf(s, sizeof(s), "tilted %.0f degrees (it tips at %.0f) it ends %s, cosine", tip + off, tip, off < 0 ? "on its legs" : "over");
        check(off < 0 ? up > 0.999f : up < 0.2f, s, up);
    }
    {
        // Thrown spinning: one point of it flies as a stone would.
        Town t;
        t.props.airDensity = 0.0f;
        const PropHandle h = t.props.spawn(hammer(), Vec3(0, 20.0f, 0));
        const PropMass& m = t.props.massOf(t.props.type(h));
        t.body(h).v = Vec3(4, 3, 0);
        t.body(h).w = Vec3(0, 0, 12.0f);
        const Vec3 x0 = t.body(h).x;
        const float dt = 1.0f / 240.0f;
        float off = 0.0f, handle = 0.0f;
        for (int i = 1; i <= 240; ++i) {
            t.pw.stepOnce();
            const float s = (float)i * dt;
            const Vec3 stone = x0 + Vec3(4, 3, 0) * s + t.pw.gravity * (0.5f * s * s);
            off = std::max(off, length(t.props.pos(h) + rotate(t.props.rot(h), m.com) - stone));
            handle = std::max(handle, length(t.props.pos(h) + rotate(t.props.rot(h), Vec3(0.45f, 0.03f, 0)) - stone));
        }
        within("a sledge hammer balances from the end of its handle at, m", m.com.x, 0.80, 0.90);
        check(off < 0.02f, "... and thrown spins about that: off a stone's path by, m", off);
        within("... the middle of the handle goes round it at, m", handle, m.com.x - 0.47f, m.com.x - 0.43f);
    }
}

static void under() {
    std::printf("what fits under a table\n");
    Town t;
    const PropHandle a = t.props.spawn(table(), Vec3());
    const PropHandle c = t.props.spawn(crate("box", 0.5f), Vec3());
    t.run(2.0f);
    check(t.props.pos(a).y < 0.003f && length(t.props.pos(c)) < 0.003f && !t.body(a).awake && !t.body(c).awake,
          "a crate stands under it, and neither moves, m", length(t.props.pos(c)) + length(t.props.pos(a)));
    t.props.remove(c);
    const PropHandle b = t.props.spawn(ball("ball", 0.11f, PhysMat::Rubber, 0.45f), Vec3(0, 0, -2.0f));
    t.body(b).v = Vec3(0, 0, 3.0f);
    t.body(b).w = Vec3(3.0f / 0.11f, 0, 0);
    t.run(1.5f);
    check(t.props.pos(b).z > 1.0f && length(t.props.pos(a)) < 0.003f, "a ball rolls through between its legs, to z, m", t.props.pos(b).z);
    PhysRayHit h;
    check(!physRay(t.pw, Vec3(0, 0.4f, -2), Vec3(0, 0.4f, 0.9f), h), "a look between the legs meets nothing", h.t);
    const bool leg = physRay(t.pw, Vec3(0.55f, 0.4f, -2), Vec3(0.55f, 0.4f, 2), h);
    check(leg && h.body == t.props.body(a) && std::fabs(h.point.z + 0.38f) < 1e-3f, "... one along a side stops at the leg, z", h.point.z);
    const bool top = physRay(t.pw, Vec3(0, 2, 0), Vec3(0, 0, 0), h);
    check(top && std::fabs(h.point.y - 0.75f) < 3e-3f, "... and from above at the top, m", h.point.y);
}

static void people() {
    std::printf("people and tables\n");
    {
        Town t;
        t.props.spawn(table(), Vec3());
        Pusher man;
        man.init(t.props, Vec3(0, 0.76f, 0));
        t.run(1.0f);
        within("stands on it, feet at, m", man.feet(1.0f).y, 0.745, 0.752);
        man.shutdown();
    }
    // Into the edge of the top, not into the empty box under it. Pushed there,
    // 0.73 m up, it goes over its far legs if the floor holds them by more than
    // 0.38 / 0.73 = 0.52 of its weight, and slides if by less.
    for (PhysMat floor : { PhysMat::Plank, PhysMat::Concrete }) {
        Town t(floor);
        const float mu = physFriction(PhysMat::Plank, floor);
        const PropHandle a = t.props.spawn(table(), Vec3(0, 0, 2.0f));
        t.run(0.5f);
        Pusher man;
        man.init(t.props, Vec3(0, 0, 0.8f));
        man.want = Vec3(0, 0, 0.6f);        // a push, not a blow
        float in = 1.0f, up = 1.0f;
        for (int i = 0; i < 960; ++i) {
            t.pw.stepOnce();
            up = std::min(up, rotate(t.props.rot(a), Vec3(0, 1, 0)).y);
            if (up > 0.99f) in = std::min(in, transformPoint(t.props.matrix(a), Vec3(0, 0.73f, -0.4f)).z - man.feet(1.0f).z - man.spec.radius);
        }
        char w[100];
        std::snprintf(w, sizeof(w), "walks into its edge, floor holds by %.2f: gets into it by, m", mu);
        check(in > -0.02f, w, -in);
        check(mu < 0.52f ? up > 0.99f && t.props.pos(a).z > 2.2f : up < 0.5f, mu < 0.52f ? "... it slides along upright, m" : "... it goes over, cosine", mu < 0.52f ? t.props.pos(a).z - 2.0f : up);
        man.shutdown();
    }
    {
        Town t;
        const PropHandle a = t.props.spawn(table(), Vec3(0, 0, 1.0f));
        const PropHandle s = t.props.spawn(hammer(), Vec3(5.0f, 0, 1.0f));
        t.run(0.5f);
        Hold hands;
        hands.init(t.props);
        const Vec3 eye(0, 1.65f, 0);
        const float g = 9.81f;
        for (int k = 0; k < 2; ++k) {
            const PropHandle h = k ? s : a;
            const Vec3 e = eye + Vec3(k ? 5.0f : 0.0f, 0, 0);
            hands.aim(e, normalize(t.body(h).x - e), 1.0f / 60.0f);
            const bool got = hands.grab(h, t.body(h).x);
            for (int i = 0; i < 180; ++i) { hands.aim(e, normalize(Vec3(0, -0.2f, 1)), 1.0f / 60.0f); t.pw.step(1.0f / 60.0f); }
            const float near = transformPoint(t.props.matrix(h), k ? Vec3(0, 0.03f, 0) : Vec3(0, 0.73f, -0.4f)).z - e.z;
            char w[90];
            std::snprintf(w, sizeof(w), "%s in the hands (%.0f kg): hangs still, m/s", k ? "a hammer" : "a table", t.props.mass(h));
            check(got && hands.state() == HoldState::Carry && length(t.body(h).v) < 0.01f && length(t.body(h).w) < 0.02f, w, length(t.body(h).v));
            within("... its near end off their eyes by, m", near, 0.25, 0.35);
            within("... its weight on their soles, N", -hands.reaction().y, 0.97f * t.props.mass(h) * g, 1.03f * t.props.mass(h) * g);
            hands.drop();
        }
        hands.shutdown();
    }
}

static void heard() {
    std::printf("which end of it is heard\n");
    for (int k = 0; k < 2; ++k) {
        Town t;
        PhysEvents ev;
        ev.init(t.props);
        const PropHandle h = t.props.spawn(hammer(), Vec3());
        // Straight down on its head, or on the end of the handle.
        t.props.place(h, Vec3(0, k ? 0.5f : 1.6f, 0), Quat::axisAngle(Vec3(0, 0, 1), k ? 0.5f * PI : -0.5f * PI));
        while (ev.events().empty() && t.pw.timeNow() < 2.0) t.pw.stepOnce();
        const bool any = !ev.events().empty();
        check(any && ev.events()[0].mat == (k ? PhysMat::Wood : PhysMat::Steel), k ? "dropped on its handle: wood" : "dropped on its head: steel", any ? (double)ev.events()[0].mat : -1.0);
        ev.shutdown();
    }
}

static bool lake(void*, float, float, double, WaterAt& w) { w.height = 3.0f; return true; }

static void wet() {
    std::printf("odd shapes in the water\n");
    // The same box twice, as a box and as eight corners.
    float y[2];
    for (int k = 0; k < 2; ++k) {
        Town t;
        Buoyancy water;
        water.init(t.props, &lake, nullptr);
        const PropHandle h = t.props.spawn(k ? hullOf("hull", corners(Vec3(-0.5f, 0, -0.4f), Vec3(0.5f, 0.2f, 0.4f)), PhysMat::Plank) : block("box", Vec3(1.0f, 0.2f, 0.8f), PhysMat::Plank), Vec3(0, 2.95f, 0));
        t.run(12.0f);
        y[k] = t.props.pos(h).y;
        water.shutdown();
    }
    const float sinks = 0.2f * physMaterial(PhysMat::Plank).density / 1000.0f;
    within("a box of corners sinks in by, m", 3.0f - y[1], sinks * 0.95f, sinks * 1.02f);
    check(std::fabs(y[0] - y[1]) < 0.002f, "... as deep as a plain box, m between them", std::fabs(y[0] - y[1]));
    // A log of sixteen sides: Archimedes does not ask about the shape.
    Town t;
    Buoyancy water;
    water.init(t.props, &lake, nullptr);
    std::vector<Vec3> log;
    for (int i = 0; i < 32; ++i) {
        const float a = 2.0f * PI * (float)(i / 2) / 16.0f;
        log.push_back(Vec3(i & 1 ? 1.0f : -1.0f, 0.2f + 0.2f * std::cos(a), 0.2f * std::sin(a)));
    }
    const PropHandle h = t.props.spawn(hullOf("log", log, PhysMat::Wood), Vec3(0, 2.8f, 0));
    t.run(15.0f);
    const float rho = physMaterial(PhysMat::Wood).density / 1000.0f;
    within("a sixteen-sided log: under water, of it (its density over water's)", water.under(h), rho * 0.97f, rho * 1.03f);
    check(std::fabs(rotate(t.props.rot(h), Vec3(1, 0, 0)).y) < 0.02f, "... and lies level", rotate(t.props.rot(h), Vec3(1, 0, 0)).y);
    water.shutdown();
}

static void charges() {
    std::printf("odd shapes and a charge\n");
    float v[2];
    for (int k = 0; k < 2; ++k) {
        Town t;
        const PropHandle h = t.props.spawn(k ? hullOf("hull", corners(Vec3(-0.3f, 0, -0.3f), Vec3(0.3f, 0.6f, 0.3f)), PhysMat::Plank) : block("box", Vec3(0.6f), PhysMat::Plank), Vec3(2, 0, 0));
        blastProps(t.props, { Vec3(0, 0.3f, 0), 1.0f, 0.0f });
        v[k] = t.body(h).v.x;
    }
    within("a box of corners goes as fast as a plain one, times", v[1] / v[0], 0.95, 1.05);
    // Boards hide boards: from the side a crate without a shell is still not
    // blown at from inside as well.
    float w[2];
    for (int k = 0; k < 2; ++k) {
        Town t;
        PropDef d = crate(k ? "open" : "shut");
        if (k) d.shell.clear();
        const PropHandle h = t.props.spawn(d, Vec3(2, 0, 0));
        blastProps(t.props, { Vec3(0, 0.3f, 0), 1.0f, 0.0f });
        w[k] = t.body(h).v.x;
    }
    within("a crate as six boards against one as a box, times", w[1] / w[0], 0.9, 1.4);
}

static void neighbours() {
    // The things Break builds, as loose props: they have to come to rest
    // (a window on its edge falls over first).
    std::printf("every thing there is\n");
    for (const char* n : propNames()) {
        Town t;
        const PropDef d = propBuild(n);
        const PropHandle h = t.props.spawn(d, Vec3(0, 0.002f, 0));
        if (!t.props.alive(h)) { check(false, n, -1.0); continue; }
        t.run(4.0f);
        const Vec3 p = t.props.pos(h);
        const bool sane = std::isfinite(p.x) && p.y > -0.02f;
        char s[90];
        std::snprintf(s, sizeof(s), "%-14s %6.1f kg, %2d shapes, %s: moved by, m", n, t.props.mass(h), rigidShapeCount(t.body(h)), t.body(h).awake ? "awake" : "asleep");
        check(sane && !t.body(h).awake, s, length(p));
    }
}

// Told, not checked: 0.5 ms is what 150 things of one shape may cost, and
// five pieces to a thing take more than that. See props.md.
static void cost() {
    std::printf("cost\n");
    for (int workers : { 0, 3 }) {
        Town t(PhysMat::Concrete, workers);
        std::vector<PropHandle> all;
        for (int i = 0; i < 150; ++i)
            all.push_back(t.props.spawn(table(), Vec3((float)(i % 15) * 1.6f, 0.02f, (float)(i / 15) * 1.2f)));
        for (const PropHandle& h : all) t.body(h).v = Vec3(1.0f, 1.0f, 0);
        std::vector<double> ms;
        for (int f = 0; f < 90; ++f) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int s = 0; s < 4; ++s) t.pw.stepOnce();
            ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
            for (const PropHandle& h : all) if (t.body(h).awake) t.body(h).still = 0.0f;
        }
        std::sort(ms.begin(), ms.end());
        std::printf("        150 tables of five pieces kept awake, %d threads: %.2f ms per 60 Hz frame\n", workers + 1, ms[ms.size() / 2]);
    }
}

int main() {
    balance();
    under();
    people();
    heard();
    wet();
    charges();
    neighbours();
    cost();
    return finish();
}
