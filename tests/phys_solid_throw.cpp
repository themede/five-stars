// =============================================================================
//  phys_solid_throw.cpp - long things thrown and round things rolling: what
//  turns while it goes, and so does not meet the floor where its middle does.
//
//    * a 2 m plank, 25 mm thick, thrown at the ground, at a box and at a mesh
//      of triangles, as a box and as a hull: no end of it goes into the floor by
//      more than half its thickness, not for one step, and it does not lie there
//      sunk;
//    * a tennis-sized ball that rolls slows down as rolling friction says, at a
//      walk and at 25 m/s, at 30, 60 and 144 frames a second;
//    * the same a kilometre from the origin.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_throw.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_throw.exe
// =============================================================================
#include <cstdlib>
#include "phys_solid_kit.h"

using namespace pm;
using namespace solidkit;

enum { FGround, FBox, FMesh, FKinds };
static const char* floorName(int f) {
    static const char* n[] = { "the ground", "a box", "triangles" };
    return n[f];
}
static void buildFloor(int kind, StaticWorld& w, const Vec3& o) {
    if (kind == FGround) w.setGround(o.y); else w.setNoGround();
    if (kind == FBox) w.addBox(o + Vec3(0, -0.5f, 0), Vec3(40, 0.5f, 40));
    if (kind == FMesh) {
        const float g = 3.0f;
        for (int i = -6; i < 6; ++i)
            for (int j = -6; j < 6; ++j) {
                const Vec3 a = o + Vec3(g * (float)i, 0, g * (float)j);
                w.addTri(a, a + Vec3(0, 0, g), a + Vec3(g, 0, g));
                w.addTri(a, a + Vec3(g, 0, g), a + Vec3(g, 0, 0));
            }
    }
    w.build();
}

static RigidBody plank(bool hull) {
    const Vec3 h(1.0f, 0.0125f, 0.07f);
    RigidBody b;
    if (hull) {
        PropPiece p;
        PropShape s;
        s.kind = PropShapeKind::Hull;
        for (int c = 0; c < 8; ++c) s.points.push_back(Vec3((c & 1) ? h.x : -h.x, (c & 2) ? h.y : -h.y, (c & 4) ? h.z : -h.z));
        p.shapes.push_back(s);
        p.material = PhysMat::Wood;
        p.mass = 3.0f;
        makeBody(p, Vec3(), Quat::identity(), b);
        b.material = 0;
    } else {
        b.half = h;
        rigidSetMass(b, 3.0f);
    }
    b.friction = 0.5f;
    b.restitution = 0.2f;
    return b;
}

// By its corners, not by what the engine says of the contact.
static float sunk(const RigidBody& b, const Vec3& o) {
    float d = 0.0f;
    for (int c = 0; c < 8; ++c)
        d = std::max(d, o.y - (b.x + rotate(b.q, Vec3((c & 1) ? 1.0f : -1.0f, (c & 2) ? 0.0125f : -0.0125f, (c & 4) ? 0.07f : -0.07f))).y);
    return d;
}

static void testPlanks(const Vec3& o, const char* where, uint32_t seed) {
    std::printf("[a 2 m plank thrown, %s]\n", where);
    for (int floor = 0; floor < FKinds; ++floor)
        for (int hull = 0; hull < 2; ++hull) {
            Rng r(seed);
            float worst = 0.0f;
            int at = -1, stay = 0;
            const int shots = 200;
            for (int k = 0; k < shots; ++k) {
                StaticWorld w;
                buildFloor(floor, w, o);
                World pw(w);
                RigidBody b = plank(hull != 0);
                b.q = r.turn();
                b.x = o + Vec3(0, r.range(1.2f, 3.0f), 0);
                b.v = Vec3(r.range(-4, 4), r.range(-12, 2), r.range(-4, 4));
                b.w = r.in(k % 2 ? 12.0f : 3.0f);
                const int i = pw.rigids().addBody(b);
                float most = 0.0f;
                int run = 0, longest = 0;
                for (int s = 0; s < 240 * 3; ++s) {
                    pw.stepOnce();
                    const float d = sunk(pw.rigids().body(i), o);
                    most = std::max(most, d);
                    run = d > 0.005f ? run + 1 : 0;
                    longest = std::max(longest, run);
                }
                if (most > worst) { worst = most; at = k; }
                stay += longest > 24;
            }
            char what[96];
            std::snprintf(what, sizeof what, "a %s against %s: deepest corner, mm", hull ? "hull" : "box", floorName(floor));
            check(worst < 0.0125f, what, worst * 1000.0);
            if (worst >= 0.0125f) std::printf("        (throw %d)\n", at);
            check(stay == 0, "   5 mm in for a tenth of a second", stay);
        }
}

static void testRolling(const Vec3& o, const char* where) {
    std::printf("[a ball rolling, %s]\n", where);
    const float rad = 0.037f, f = 0.002f;
    // A solid ball: the pull at the floor turns it as well as slowing it.
    const double should = 9.81 * f / rad / 1.4;
    for (float v : { 1.5f, 3.0f, 6.0f, 12.0f, 25.0f })
        for (int fps : { 30, 60, 144 }) {
            StaticWorld w;
            w.setGround(o.y);
            w.build();
            World pw(w);
            pw.maxStepsPerFrame = 8;                // the six it comes with are 3/4 of real time at 30 fps
            RigidBody b;
            b.shape = RigidShapeKind::Sphere;
            b.radius = rad;
            b.rolling = f;
            rigidSetMass(b, 0.14f);
            b.x = o + Vec3(0, rad, 0);
            b.v = Vec3(v, 0, 0);
            b.w = Vec3(0, 0, -v / rad);
            const int i = pw.rigids().addBody(b);
            for (int s = 0; s < fps * 2; ++s) pw.step(1.0f / (float)fps);
            const RigidBody& e = pw.rigids().body(i);
            char what[96];
            std::snprintf(what, sizeof what, "%.1f m/s, %d fps: slows by, m/s2 (should by %.3f)", v, fps, should);
            const double got = (v - e.v.x) / 2.0;
            check(std::fabs(got - should) < 0.05 * should, what, got);
            if (std::fabs(e.x.y - o.y - rad) > 0.001f) check(false, "   off the ground, m", e.x.y - o.y - rad);
        }
}

int main(int argc, char** argv) {
    const int only = argc > 1 ? std::atoi(argv[1]) : 0;
    const uint32_t seed = argc > 2 ? (uint32_t)std::atoi(argv[2]) : 7u;
    const Vec3 far1(800, 20, 600);
    if (!only || only == 1) testPlanks(Vec3(), "at the origin", seed);
    if (!only || only == 2) testPlanks(far1, "a kilometre out", seed);
    if (!only || only == 3) testRolling(Vec3(), "at the origin");
    if (!only || only == 4) testRolling(far1, "a kilometre out");
    return finish();
}
