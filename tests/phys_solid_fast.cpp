// =============================================================================
//  phys_solid_fast.cpp - small things going fast.
//
//    * a 3 cm chunk (a cube, a ball, a pin, a splinter, two cubes in one body)
//      at 40, 100 and 300 m/s, spinning, from any distance and up to 65 degrees
//      off square: it does not come out on the other side of a 5 cm wall, a
//      wall of triangles, the ground, or a 2 cm board that is a body itself;
//    * nor do two chunks shot at each other miss;
//    * one that flies past an edge a few millimetres off is not touched;
//    * no hit makes energy;
//    * a free spin keeps its energy and its momentum;
//    * the same a kilometre from the origin;
//    * what sixty of them cost.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_fast.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_fast.exe
// =============================================================================
#include <chrono>
#include <cstdlib>
#include "phys_solid_kit.h"

using namespace pm;
using namespace solidkit;

static int g_show = 0;

enum { CCube, CBall, CPin, CSplinter, CPair, CKinds };
static const char* chunkName(int k) {
    static const char* n[] = { "cube", "ball", "pin", "splinter", "pair" };
    return n[k];
}
static RigidBody chunk(int kind, Rng& r) {
    RigidBody b;
    if (kind <= CPin) {
        b.shape = kind == CCube ? RigidShapeKind::Box : (kind == CBall ? RigidShapeKind::Sphere : RigidShapeKind::Capsule);
        b.half = kind == CCube ? Vec3(0.015f) : Vec3(0, 0.02f, 0);
        b.radius = kind == CBall ? 0.015f : 0.006f;
        rigidSetMass(b, 0.05f);
    } else {
        PropPiece p;
        PropShape s;
        p.material = PhysMat::Brick;
        p.mass = 0.05f;
        if (kind == CSplinter) {
            s.kind = PropShapeKind::Hull;
            for (int i = 0; i < 7; ++i) s.points.push_back(r.in(1.0f) * Vec3(0.02f, 0.008f, 0.012f));
            p.shapes.push_back(s);
        } else {
            s.half = Vec3(0.008f);
            s.c = Vec3(-0.01f, 0, 0);
            p.shapes.push_back(s);
            s.c = Vec3(0.01f, 0.004f, 0);
            p.shapes.push_back(s);
        }
        makeBody(p, Vec3(), Quat::identity(), b);
    }
    b.friction = 0.6f;
    b.restitution = 0.3f;
    return b;
}

// Walls stand across z at 0, their near face at z = -0.025, 3 x 3 m.
enum { WBox, WTurned, WMesh, WBoard, WGround, WKinds };
static const char* wallName(int k) {
    static const char* n[] = { "a 5 cm wall", "a 5 cm wall set askew", "a wall of triangles", "a 2 cm board, a body", "the ground" };
    return n[k];
}
static RigidBody board(const Vec3& at) {
    RigidBody b;
    b.shape = RigidShapeKind::Box;
    b.half = Vec3(1.5f, 1.5f, 0.01f);
    b.friction = 0.5f;
    b.restitution = 0.2f;
    rigidSetMass(b, 30.0f);
    b.x = at;
    return b;
}
static void build(int kind, StaticWorld& w, const Vec3& o) {
    if (kind != WGround) w.setNoGround();
    if (kind == WBox) w.addBox(o, Vec3(1.5f, 1.5f, 0.025f));
    if (kind == WTurned) w.addOBox(o, Vec3(1.5f, 1.5f, 0.025f), Quat::rotY(0.3f));
    if (kind == WMesh) {
        auto at = [&](int i, int j) { return o + Vec3(0.3f * (float)i, 0.3f * (float)j, -0.025f); };
        for (int i = -5; i < 5; ++i)
            for (int j = -5; j < 5; ++j) {
                w.addTri(at(i, j), at(i, j + 1), at(i + 1, j + 1));
                w.addTri(at(i, j), at(i + 1, j + 1), at(i + 1, j));
            }
    }
    if (kind == WGround) w.setGround(o.y);
    w.build();
}

static void testThrough(const Vec3& o, const char* where) {
    std::printf("[a 3 cm chunk against thin things, %s]\n", where);
    for (int wall = 0; wall < WKinds; ++wall) {
        int through = 0, shots = 0, missed = 0;
        double gain = 0.0, worstIn = 0.0;
        for (int kind = 0; kind < CKinds; ++kind)
            for (float speed : { 40.0f, 100.0f, 300.0f }) {
                Rng r(100u + (uint32_t)kind);
                StaticWorld w;
                build(wall, w, o);
                for (int k = 0; k < 60; ++k) {
                    World pw(w);
                    pw.gravity = Vec3();
                    RigidSet& rs = pw.rigids();
                    const int slab = wall == WBoard ? rs.addBody(board(o)) : -1;
                    // Aimed at a point of the wall, from up to a step's travel nearer or farther.
                    Vec3 aim = o + Vec3(r.range(-0.8f, 0.8f), r.range(-0.8f, 0.8f), 0), in(0, 0, 1);
                    if (wall == WGround) { aim = o + Vec3(r.range(-1, 1), 0, r.range(-1, 1)); in = Vec3(0, -1, 0); }
                    if (wall == WTurned) { in = rotate(Quat::rotY(0.3f), in); aim = o + rotate(Quat::rotY(0.3f), aim - o); }
                    Vec3 dir = r.in(1.0f);
                    dir = normalize(in + (dir - in * dot(dir, in)) * r.range(0.0f, 2.0f / std::max(0.2f, length(dir))) * 0.6f);
                    if (dot(dir, in) < 0.42f) dir = in;
                    RigidBody b = chunk(kind, r);
                    b.x = aim - dir * (0.3f + r.next() * speed / 240.0f);
                    b.q = r.turn();
                    b.v = dir * speed;
                    b.w = r.in(60.0f);
                    const int i = rs.addBody(b);
                    const double e0 = energy(rs.body(i), Vec3());
                    bool hit = false;
                    float deepest = 0.0f;
                    for (int s = 0; s < 240 / 6; ++s) {
                        pw.stepOnce();
                        const RigidBody& c = rs.body(i);
                        hit |= c.hitPeak > 0.0f;
                        // how far its centre is past the near face
                        const Vec3 rel = c.x - (slab >= 0 ? rs.body(slab).x : o);
                        const float past = slab >= 0 ? dot(rel, rotate(rs.body(slab).q, Vec3(0, 0, 1))) + 0.01f : dot(rel, in) + (wall == WGround ? 0.0f : 0.025f);
                        const bool beside = slab < 0 && (std::fabs(dot(rel, wall == WTurned ? rotate(Quat::rotY(0.3f), Vec3(1, 0, 0)) : Vec3(1, 0, 0))) > 1.5f || (wall != WGround && std::fabs(rel.y) > 1.5f));
                        const Vec3 on = slab >= 0 ? rotate(conjugate(rs.body(slab).q), rel) : Vec3();
                        if (!beside && std::fabs(on.x) < 1.5f && std::fabs(on.y) < 1.5f) deepest = std::max(deepest, past);
                    }
                    ++shots;
                    double e1 = energy(rs.body(i), Vec3());
                    if (slab >= 0) e1 += energy(rs.body(slab), Vec3());
                    gain = std::max(gain, e1 / e0 - 1.0);
                    if (deepest > 0.006f && through++ < g_show)
                        std::printf("        through: %s at %.0f m/s, shot %d, centre %.1f mm past the face, square by %.2f\n", chunkName(kind), speed, k, deepest * 1000, dot(dir, in));
                    if (!hit && missed++ < g_show) std::printf("        no hit: %s at %.0f m/s, shot %d\n", chunkName(kind), speed, k);
                    worstIn = std::max(worstIn, (double)deepest);
                }
            }
        char what[96];
        std::snprintf(what, sizeof what, "%s: got through, of %d", wallName(wall), shots);
        check(through == 0, what, through);
        check(missed == 0, "   hit nothing", missed);
        std::printf("        (the deepest any centre got past the face: %.1f mm)\n", worstIn * 1000);
        check(gain < 0.01, "   energy made by the hit, share of what it had", gain);
    }
}

static void testEachOther() {
    std::printf("[two chunks shot at each other]\n");
    StaticWorld w;
    w.setNoGround();
    w.build();
    int missed = 0, n = 0;
    double gain = 0.0, drift = 0.0;
    Rng r(8);
    for (int ka = 0; ka < CKinds; ++ka)
        for (int kb = ka; kb < CKinds; ++kb)
            for (int k = 0; k < 40; ++k) {
                World pw(w);
                pw.gravity = Vec3();
                RigidSet& rs = pw.rigids();
                RigidBody a = chunk(ka, r), b = chunk(kb, r);
                a.q = r.turn(); b.q = r.turn();
                a.w = r.in(40.0f); b.w = r.in(40.0f);
                const float va = r.range(20, 120), vb = r.range(20, 120);
                a.v = Vec3(0, 0, va); b.v = Vec3(0, 0, -vb);
                const float t = 0.02f + r.next() / 240.0f;          // when they meet
                a.x = Vec3(0, 0, -va * t); b.x = Vec3(0, 0, vb * t);
                const int i = rs.addBody(a), j = rs.addBody(b);
                const double e0 = energy(a, Vec3()) + energy(b, Vec3());
                const Vec3 p0 = a.v * a.mass() + b.v * b.mass();
                for (int s = 0; s < 14; ++s) pw.stepOnce();
                const RigidBody &c = rs.body(i), &d = rs.body(j);
                ++n;
                if (c.v.z > va - 1.0f && missed++ < g_show) std::printf("        missed: %s and %s, shot %d\n", chunkName(ka), chunkName(kb), k);
                gain = std::max(gain, (energy(c, Vec3()) + energy(d, Vec3())) / e0 - 1.0);
                drift = std::max(drift, (double)length(c.v * c.mass() + d.v * d.mass() - p0) / (double)(length(a.v) * a.mass()));
            }
    char what[96];
    std::snprintf(what, sizeof what, "flew through each other, of %d", n);
    check(missed == 0, what, missed);
    check(gain < 0.01, "energy made by the hit, share", gain);
    check(drift < 1e-4, "momentum lost or made, share", drift);
}

// Past the edge of a wall, 4 to 12 mm clear of it all the way.
static void testPast(const Vec3& o, const char* where) {
    std::printf("[flying past an edge, %s]\n", where);
    for (int wall : { WBox, WMesh, WBoard }) {
        Rng r(21);
        int touched = 0, n = 0;
        float worst = 0.0f;
        for (int kind = 0; kind < CKinds; ++kind)
            for (float speed : { 10.0f, 40.0f, 100.0f, 300.0f })
                for (int k = 0; k < 40; ++k) {
                    StaticWorld w;
                    build(wall, w, o);
                    World pw(w);
                    pw.gravity = Vec3();
                    if (wall == WBoard) pw.rigids().addBody(board(o));
                    RigidBody b = chunk(kind, r);
                    const float clear = rigidReach(b) + r.range(0.004f, 0.012f);
                    b.x = o + Vec3(1.5f + clear, r.range(-1, 1), -0.3f - r.next() * speed / 240.0f);
                    b.q = r.turn();
                    b.v = Vec3(0, 0, speed);
                    b.w = r.in(20.0f);
                    const Vec3 v0 = b.v;
                    const int i = pw.rigids().addBody(b);
                    const int steps = (int)(240.0f * 0.9f / speed) + 3;
                    for (int s = 0; s < steps; ++s) pw.stepOnce();
                    const float dv = length(pw.rigids().body(i).v - v0);
                    ++n;
                    worst = std::max(worst, dv / speed);
                    if (dv > 0.001f * speed && touched++ < g_show) std::printf("        touched: %s at %.0f m/s, shot %d, turned by %.3f of its speed\n", chunkName(kind), speed, k, dv / speed);
                }
        char what[96];
        std::snprintf(what, sizeof what, "%s: touched by an edge they miss, of %d", wallName(wall), n);
        check(touched == 0, what, touched);
        if (touched) std::printf("        (turned by up to %.3f of their speed)\n", worst);
    }
}

static void testSpin() {
    std::printf("[a free spin, four seconds]\n");
    StaticWorld w;
    w.setNoGround();
    w.build();
    double off = 0.0, turned = 0.0;
    for (int kind : { kBox, kCapsule, kDrum, kStool, kWedge })
        for (float spin : { 1.0f, 5.0f, 20.0f, 60.0f, 300.0f })
            for (int axis = 0; axis < 4; ++axis) {
                World pw(w);
                pw.gravity = Vec3();
                RigidBody b = thing(kind, Vec3());
                b.w = rotate(b.q, axis < 3 ? Vec3(axis == 0 ? 1.0f : 0.02f, axis == 1 ? 1.0f : 0.02f, axis == 2 ? 1.0f : 0.02f) : normalize(Vec3(1, 1, 1))) * spin;
                const int i = pw.rigids().addBody(b);
                auto momentum = [](const RigidBody& c) {
                    const Vec3 l = rotate(conjugate(c.q), c.w);
                    return rotate(c.q, Vec3(l.x / c.invI.x, l.y / c.invI.y, l.z / c.invI.z));
                };
                const double e0 = energy(b, Vec3());
                const Vec3 l0 = momentum(b);
                for (int s = 0; s < 240 * 4; ++s) pw.stepOnce();
                const RigidBody& c = pw.rigids().body(i);
                const double e = std::fabs(energy(c, Vec3()) / e0 - 1.0), l = length(momentum(c) - l0) / length(l0);
                if (g_show && (e > 0.01 || l > 0.03)) std::printf("        %s at %.0f rad/s, axis %d: energy off %.4f, momentum off %.4f\n", kindName(kind), spin, axis, e, l);
                off = std::max(off, e);
                turned = std::max(turned, l);
            }
    // (a wheel in air loses more than this to the air in four seconds)
    check(off < 0.03, "energy off, share", off);
    check(turned < 0.05, "angular momentum off, share", turned);
}

static void testCost() {
    std::printf("[cost, one core]\n");
    // A street: walls both sides, a floor of triangles, sixty chunks let loose.
    StaticWorld w;
    w.setNoGround();
    for (int i = -20; i < 20; ++i) {
        w.addBox(Vec3(-4, 1.5f, (float)i), Vec3(0.1f, 1.5f, 0.5f));
        w.addBox(Vec3(4, 1.5f, (float)i), Vec3(0.1f, 1.5f, 0.5f));
        for (int j = -4; j < 4; ++j) {
            const Vec3 a((float)j, 0, (float)i), b((float)j, 0, (float)i + 1), c((float)j + 1, 0, (float)i + 1), d((float)j + 1, 0, (float)i);
            w.addTri(a, b, c);
            w.addTri(a, c, d);
        }
    }
    w.build();
    double worst = 1e9, mean = 1e9;
    for (int rep = 0; rep < 6; ++rep) {
        World pw(w);
        Rng r(6);
        for (int i = 0; i < 60; ++i) {
            RigidBody b = chunk(i % CKinds, r);
            b.x = Vec3(r.range(-0.4f, 0.4f), 1.0f + r.range(-0.3f, 0.3f), r.range(-0.4f, 0.4f));
            b.v = normalize(r.in(1.0f)) * r.range(30.0f, 100.0f);
            b.w = r.in(40.0f);
            pw.rigids().addBody(b);
        }
        double top = 0.0, sum = 0.0;
        for (int f = 0; f < 30; ++f) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int s = 0; s < 4; ++s) pw.stepOnce();
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            top = std::max(top, ms);
            sum += ms / 30.0;
        }
        worst = std::min(worst, top);
        mean = std::min(mean, sum);
    }
    // The plan gives 150 moving things half a millisecond a frame. These take
    // more (docs/physics/solid.md says how much); what is checked here is only
    // that it does not grow, on a machine that is busy with other things.
    check(mean < 1.5, "sixty chunks at 30 to 100 m/s in a street, ms per 60 Hz frame", mean);
    std::printf("        (the dearest frame %.3f ms)\n", worst);
}

int main(int argc, char** argv) {
    const int only = argc > 1 ? std::atoi(argv[1]) : 0;
    g_show = argc > 1 ? 12 : 0;
    if (!only || only == 1) testThrough(Vec3(), "at the origin");
    if (!only || only == 2) testThrough(Vec3(800, 20, 600), "a kilometre out");
    if (!only || only == 3) testEachOther();
    if (!only || only == 4) testPast(Vec3(), "at the origin");
    if (!only || only == 5) testPast(Vec3(800, 20, 600), "a kilometre out");
    if (!only || only == 6) testSpin();
    if (!only || only == 7) testCost();
    return finish();
}
