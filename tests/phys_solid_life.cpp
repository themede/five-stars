// =============================================================================
//  phys_solid_life.cpp - what happens to bodies between the steps: made,
//  broken, taken away, carried, left lying.
//
//    * chips and splinters come to rest on a face, not on an edge, on asphalt
//      and on grass;
//    * a light piece put in the slot of the crate a car has just hit leaves
//      with the car, not a hundred times faster;
//    * a fence of a hundred pickets lies flat, dropped or thrown at 20 m/s,
//      and four pallets of twenty boards stand;
//    * a kinematic wall wakes and pushes what sleeps in its way, moves by its
//      speed when alone, and what lies on a standing one sleeps;
//    * what slept on a thing taken away falls;
//    * a load on a sleeper is not saved up;
//    * kinematic set after the mass is still kinematic.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_life.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_life.exe
// =============================================================================
#include "phys_solid_kit.h"
#include "../src/phys/PhysMaterial.h"

using namespace pm;
using namespace solidkit;

static void run(World& w, float s) { for (int k = 0; k < (int)(s * 240.0f + 0.5f); ++k) w.stepOnce(); }

static RigidBody chip(const Vec3& h, PhysMat m, bool hull) {
    PropPiece p;
    p.material = m;
    PropShape s;
    s.half = h;
    if (hull) {
        s.kind = PropShapeKind::Hull;
        for (int c = 0; c < 8; ++c) s.points.push_back(Vec3((c & 1) ? h.x : -h.x, (c & 2) ? h.y : -h.y, (c & 4) ? h.z : -h.z));
    }
    p.shapes.push_back(s);
    RigidBody b;
    makeBody(p, Vec3(), Quat::identity(), b);
    return b;
}
static RigidBody block(const Vec3& h, float mass, const Vec3& at) {
    RigidBody b;
    b.half = h;
    rigidSetMass(b, mass);
    b.x = at;
    b.friction = 0.5f;
    b.restitution = 0.0f;
    return b;
}

static void testChips() {
    std::printf("[chips on the ground]\n");
    struct { const char* name; Vec3 h; PhysMat m; } kinds[] = {
        { "brick bits 15 mm", Vec3(0.0075f), PhysMat::Brick }, { "wood splinters 60 x 6 x 6 mm", Vec3(0.03f, 0.003f, 0.003f), PhysMat::Wood },
        { "glass chips 30 x 20 x 4 mm", Vec3(0.015f, 0.002f, 0.01f), PhysMat::Glass } };
    for (const auto& kind : kinds)
        for (int grass = 0; grass < 2; ++grass) {
            StaticWorld w;
            w.setGround(0);
            w.setGroundMaterial((uint8_t)(grass ? PhysMat::Grass : PhysMat::Asphalt));
            w.build();
            World pw(w);
            Rng r(9);
            for (int i = 0; i < 100; ++i) {
                RigidBody b = chip(kind.h, kind.m, i % 2 != 0);
                b.q = r.turn();
                b.x = Vec3(0.5f * (float)(i % 10), 0.3f, 0.5f * (float)(i / 10));
                pw.rigids().addBody(b);
            }
            run(pw, 6.0f);
            int edge = 0;
            for (int i = 0; i < 100; ++i) {
                const Vec3 u = rotate(conjugate(pw.rigids().body(i).modelRot()), Vec3(0, 1, 0));
                edge += std::max(std::fabs(u.x), std::max(std::fabs(u.y), std::fabs(u.z))) < std::cos(5.0f * PI / 180.0f);
            }
            char what[96];
            std::snprintf(what, sizeof what, "%s on %s: left on an edge, of 100", kind.name, grass ? "grass" : "asphalt");
            check(edge <= 1, what, edge);
        }
}

static void testSlot() {
    std::printf("[a crate a car hits, a light piece in its place]\n");
    for (float mass : { 0.05f, 1.0f, 20.0f }) {
        StaticWorld w;
        w.setGround(0);
        w.build();
        World pw(w);
        RigidSet& rs = pw.rigids();
        const int car = rs.addBody(block(Vec3(0.9f, 0.5f, 0.8f), 2000.0f, Vec3(-2, 0.6f, 0)));
        const int crate = rs.addBody(block(Vec3(0.3f), 200.0f, Vec3(0, 0.3f, 0)));
        rs.body(car).v = Vec3(20, 0, 0);
        for (int s = 0; s < 240 && rs.body(crate).hitPeak < 1000.0f; ++s) pw.stepOnce();
        RigidBody b = rs.body(crate);
        const float before = length(rs.body(car).v);
        rs.removeBody(crate);
        rigidSetMass(b, mass);
        const int i = rs.addBody(b);
        float most = 0.0f;
        for (int s = 0; s < 60; ++s) { pw.stepOnce(); most = std::max(most, length(rs.body(i).v)); }
        // Nothing bounces here: no faster than the car itself, and a little for rounding the corner of it.
        char what[96];
        std::snprintf(what, sizeof what, "%.2f kg: fastest, m/s (the car %.1f)", mass, before);
        check(most < 1.2f * before && i == crate, what, most);
    }
}

static void lowHigh(const RigidBody& b, float& lo, float& hi) {
    lo = 1e9f; hi = -1e9f;
    for (int k = 0; k < rigidShapeCount(b); ++k) {
        ConvexShape s;
        Vec3 l, h;
        rigidShapeAt(b, k, Vec3(), s);
        s.bounds(l, h);
        lo = std::min(lo, l.y);
        hi = std::max(hi, h.y);
    }
}

static void testFence() {
    std::printf("[many pieces]\n");
    for (float v : { 0.0f, 20.0f }) {
        StaticWorld w;
        w.setNoGround();
        w.addBox(Vec3(0, -0.25f, 0), Vec3(20, 0.25f, 20));
        w.build();
        World pw(w);
        PropPiece p;
        p.material = PhysMat::Wood;
        for (int i = 0; i < 100; ++i) {
            PropShape s;
            s.c = Vec3(0.12f * ((float)i - 49.5f), 0, 0);
            s.half = Vec3(0.05f, 0.01f, 0.6f);
            p.shapes.push_back(s);
        }
        RigidBody b;
        makeBody(p, Vec3(0, 0.5f, 0), Quat::identity(), b);
        b.v = Vec3(0, -v, 0);
        const int i = pw.rigids().addBody(b);
        float deep = 0.0f, lo, hi;
        for (int s = 0; s < 240 * 6; ++s) { pw.stepOnce(); lowHigh(pw.rigids().body(i), lo, hi); deep = std::max(deep, -lo); }
        lowHigh(pw.rigids().body(i), lo, hi);
        check(deep < 0.005f, v > 0 ? "100 pickets thrown flat at 20 m/s: deepest, m" : "100 pickets dropped: deepest, m", deep);
        check(hi < 0.022f && !pw.rigids().body(i).awake, "   flat and asleep: highest corner, m (0.020)", hi);
    }
    StaticWorld w;
    w.setGround(0);
    w.build();
    World pw(w);
    PropPiece p;
    p.material = PhysMat::Wood;
    for (int i = 0; i < 20; ++i) {
        PropShape s;
        s.c = Vec3(0.06f * ((float)i - 9.5f), 0.03f, 0);
        s.half = Vec3(0.025f, 0.01f, 0.5f);
        p.shapes.push_back(s);
    }
    for (int i = -1; i <= 1; ++i) {
        PropShape s;
        s.c = Vec3(0, -0.01f, 0.4f * (float)i);
        s.half = Vec3(0.6f, 0.03f, 0.05f);
        p.shapes.push_back(s);
    }
    for (int k = 0; k < 4; ++k) {
        RigidBody b;
        makeBody(p, Vec3(0, 0.041f + 0.081f * (float)k, 0), Quat::identity(), b);
        pw.rigids().addBody(b);
    }
    run(pw, 6.0f);
    float lo, hi, tilt = 0.0f;
    int awake = 0;
    for (int k = 0; k < 4; ++k) {
        const RigidBody& b = pw.rigids().body(k);
        tilt = std::max(tilt, std::acos(std::min(1.0f, rotate(b.modelRot(), Vec3(0, 1, 0)).y)) * 180.0f / PI);
        awake += b.awake;
    }
    lowHigh(pw.rigids().body(3), lo, hi);
    check(std::fabs(hi - 0.32f) < 0.005f, "four pallets: top of the last, m (0.320)", hi);
    check(tilt < 0.2f && awake == 0, "   worst tilt, deg, all asleep", tilt);
}

static void testCarried() {
    std::printf("[kinematic]\n");
    for (int kind = 0; kind < kKinds; ++kind) {
        StaticWorld w;
        w.setGround(0);
        w.build();
        World pw(w);
        RigidSet& rs = pw.rigids();
        const int i = rs.addBody(thing(kind, Vec3(1.0f, restHeight(kind), 0)));
        run(pw, 3.0f);
        const bool slept = !rs.body(i).awake;
        RigidBody wall = block(Vec3(0.1f, 1.0f, 1.0f), 1.0f, Vec3(-0.5f, 1.01f, 0));
        wall.kinematic = true;                          // after the mass: the flag still holds
        const int k = rs.addBody(wall);
        for (int s = 0; s < 480; ++s) {
            rs.body(k).x = Vec3(-0.5f + 1.5f * (float)s / 240.0f, 1.01f, 0);
            rs.body(k).v = Vec3(1.5f, 0, 0);
            pw.stepOnce();
        }
        char what[96];
        std::snprintf(what, sizeof what, "a wall meets a sleeping %s: it is ahead by, m", kindName(kind));
        check(slept && rs.body(i).x.x - rs.body(k).x.x > 0.1f, what, rs.body(i).x.x - rs.body(k).x.x);
    }
    StaticWorld w;
    w.setNoGround();
    w.build();
    World pw(w);
    RigidSet& rs = pw.rigids();
    RigidBody slab = block(Vec3(1, 0.1f, 1), 5.0f, Vec3(0, 0, 0));
    slab.kinematic = true;
    const int k = rs.addBody(slab);
    const int i = rs.addBody(thing(kStool, Vec3(0, 0.1f + restHeight(kStool), 0)));
    run(pw, 5.0f);
    check(!rs.body(i).awake, "a stool on a slab that stands sleeps, awake", rs.body(i).awake);
    check(length(rs.body(k).x) == 0.0f, "   and the slab does not fall, m", length(rs.body(k).x));
    rs.body(k).v = Vec3(0, 1, 0);
    run(pw, 1.0f);
    check(std::fabs(rs.body(i).x.y - 1.1f - restHeight(kStool)) < 0.01f, "   and goes up with it, m from where it should be", rs.body(i).x.y - 1.1f - restHeight(kStool));
}

static void testLeft() {
    std::printf("[left lying]\n");
    for (int kind = 0; kind < 2; ++kind) {
        StaticWorld w;
        w.setGround(0);
        const int ledge = kind ? w.addBox(Vec3(0, 0.25f, 0), Vec3(0.5f, 0.25f, 0.5f)) : -1;
        w.build();
        World pw(w);
        RigidSet& rs = pw.rigids();
        const int under = kind ? -1 : rs.addBody(block(Vec3(0.5f, 0.25f, 0.5f), 50.0f, Vec3(0, 0.25f, 0)));
        const int i = rs.addBody(thing(kBox, Vec3(0, 0.6f, 0)));
        run(pw, 3.0f);
        const bool slept = !rs.body(i).awake;
        if (kind) { w.disable(ledge); rs.wakeIn(Vec3(-0.5f, 0, -0.5f), Vec3(0.5f)); } else rs.removeBody(under);
        run(pw, 2.0f);
        check(slept && std::fabs(rs.body(i).x.y - 0.1f) < 0.005f, kind ? "a ledge taken away and wakeIn(): height, m (0.1)" : "a crate taken away under a sleeper: height, m (0.1)", rs.body(i).x.y);
    }
    StaticWorld w;
    w.setGround(0);
    w.build();
    World pw(w);
    RigidSet& rs = pw.rigids();
    const int i = rs.addBody(thing(kBox, Vec3(0, 0.1f, 0)));
    run(pw, 3.0f);
    for (int s = 0; s < 2400; ++s) { rs.body(i).force += Vec3(1, 0, 0); pw.stepOnce(); }
    rs.wakeGroup(rs.body(i).group);
    pw.stepOnce();
    check(length(rs.body(i).v) < 0.01f, "ten seconds of 1 N on a sleeper, then woken: m/s", length(rs.body(i).v));
}

int main() {
    testChips();
    testSlot();
    testFence();
    testCarried();
    testLeft();
    return finish();
}
