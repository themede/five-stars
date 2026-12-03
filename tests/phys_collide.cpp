// =============================================================================
//  phys_collide.cpp - does everything meet everything, and nothing get through?
//
//  Stage F3 of docs/physics/PLAN.md. Each check prints the number it judged:
//
//    * every body shape (box, sphere, capsule) comes to rest on every kind of
//      world shape (ground, box, turned box, two round rails, a floor of
//      one-sided triangles, a thick triangle) and on another body, at the
//      height the geometry says, and falls asleep;
//    * a box shoved into an 8 cm post stops at the post (tested by its
//      corners, a box face goes straight through a post);
//    * a capsule tipping over a box edge does not sink into the edge;
//    * at 100 km/h a lattice node, a small box, a ball, a capsule and a
//      spinning plank stop at a 10 cm wall, an 8 cm post and a one-sided
//      panel - and do not come out the other side.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_collide.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_collide.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <functional>
#include <vector>
#include "../src/phys/World.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-62s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-62s %.6g\n", what, got);
}

static RigidBody makeBody(RigidShapeKind k, const Vec3& at, const Quat& q, const Vec3& half, float radius,
                          float mass) {
    RigidBody b;
    b.shape = k;
    b.x = at;
    b.q = q;
    b.half = half;
    b.radius = radius;
    b.friction = 0.6f;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return b;
}

// ----------------------------------------------------- every pair at rest --
// The three body shapes. `lift` is how far the centre sits above the surface
// it rests on, by geometry.
struct BodyKind {
    const char* name;
    RigidShapeKind shape;
    Vec3 half;
    float radius;
    Quat q;
    float lift;         // on a flat floor
    float liftRails;    // across the two rails
};

static void testRest() {
    std::printf("[every body shape at rest on every world shape]\n");
    const float railLift = std::sqrt(0.45f * 0.45f - 0.30f * 0.30f);   // ball r 0.4 between rails r 0.05, 0.6 apart
    const BodyKind bodies[3] = {
        { "box",     RigidShapeKind::Box,     Vec3(0.3f, 0.2f, 0.45f), 0.0f, Quat::rotY(0.2f), 0.2f, 0.05f + 0.2f },
        { "ball",    RigidShapeKind::Sphere,  Vec3(),                  0.4f, Quat::identity(), 0.4f, railLift },
        { "capsule", RigidShapeKind::Capsule, Vec3(0, 0.4f, 0),        0.1f, Quat::rotX(0.5f * PI) * Quat::rotZ(0.03f),
          0.1f, 0.05f + 0.1f },
    };
    struct WorldKind {
        const char* name;
        std::function<void(StaticWorld&, RigidSet&)> build;
        float top;          // height of the surface
        bool rails;
    };
    const WorldKind worlds[] = {
        { "the ground", [](StaticWorld& w, RigidSet&) { w.setGround(0.0f); }, 0.0f, false },
        { "a box", [](StaticWorld& w, RigidSet&) {
              w.setNoGround(); w.addBox(Vec3(0, -0.25f, 0), Vec3(2.0f, 0.25f, 2.0f)); }, 0.0f, false },
        { "a turned box", [](StaticWorld& w, RigidSet&) {
              w.setNoGround(); w.addOBox(Vec3(0, -0.25f, 0), Vec3(2.0f, 0.25f, 2.0f), Quat::rotY(0.52f)); }, 0.0f, false },
        { "two rails (capsules)", [](StaticWorld& w, RigidSet&) {
              w.setNoGround();
              w.addCapsule(Vec3(-2, 0, -0.3f), Vec3(2, 0, -0.3f), 0.05f);
              w.addCapsule(Vec3(-2, 0, 0.3f), Vec3(2, 0, 0.3f), 0.05f); }, 0.0f, true },
        { "one-sided triangles", [](StaticWorld& w, RigidSet&) {
              w.setNoGround();
              w.addTri(Vec3(-2, 0, -2), Vec3(-2, 0, 2), Vec3(2, 0, 2));
              w.addTri(Vec3(-2, 0, -2), Vec3(2, 0, 2), Vec3(2, 0, -2)); }, 0.0f, false },
        { "thick triangles (2 cm)", [](StaticWorld& w, RigidSet&) {
              w.setNoGround();
              w.addTri(Vec3(-2, 0, -2), Vec3(-2, 0, 2), Vec3(2, 0, 2), 0.02f);
              w.addTri(Vec3(-2, 0, -2), Vec3(2, 0, 2), Vec3(2, 0, -2), 0.02f); }, 0.02f, false },
        { "a box body", [](StaticWorld& w, RigidSet& rs) {
              w.setGround(0.0f);
              rs.addBody(makeBody(RigidShapeKind::Box, Vec3(0, 0.5f, 0), Quat::identity(), Vec3(1.0f, 0.5f, 1.0f), 0, 200.0f)); },
          1.0f, false },
    };
    int slept = 0, cases = 0;
    float worst = 0.0f;
    for (const WorldKind& wk : worlds) {
        for (const BodyKind& bk : bodies) {
            StaticWorld world;
            PhysWorld pw;
            RigidSet& rs = pw.rigids();
            wk.build(world, rs);
            world.build();
            pw.init(&world, 0);
            const float expect = wk.top + (wk.rails ? bk.liftRails : bk.lift);
            const int bi = rs.addBody(makeBody(bk.shape, Vec3(0.02f, expect + 0.3f, 0.01f), bk.q, bk.half, bk.radius, 20.0f));
            float lowest = 1e9f;
            for (int i = 0; i < 240 * 4; ++i) {
                pw.stepOnce();
                if (i > 240) lowest = std::min(lowest, rs.body(bi).x.y);
            }
            const RigidBody& b = rs.body(bi);
            const float err = b.x.y - expect;
            char what[128];
            std::snprintf(what, sizeof(what), "%s on %s: rest height - expected %.3f, m", bk.name, wk.name, expect);
            check(std::fabs(err) < 0.01f && lowest > expect - 0.01f, what, err);
            worst = std::max(worst, std::fabs(err));
            ++cases;
            if (!b.awake) ++slept;
            else std::printf("        still awake: %s on %s, speed %.5f m/s\n", bk.name, wk.name, length(b.v));
            pw.shutdown();
        }
    }
    check(slept == cases, "of them asleep after 4 s", slept);
}

// ------------------------------------------------------- a box into a post --
static void testPost() {
    std::printf("[a box shoved into an 8 cm post at 5 m/s]\n");
    StaticWorld world;
    world.setGround(0.0f);
    world.addCapsule(Vec3(0, 0, 0), Vec3(0, 2.0f, 0), 0.04f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    const int bi = rs.addBody(makeBody(RigidShapeKind::Box, Vec3(-1.0f, 0.31f, 0), Quat::identity(), Vec3(0.3f), 0, 30.0f));
    rs.body(bi).v = Vec3(5.0f, 0, 0);
    float most = -1e9f;
    for (int i = 0; i < 240 * 2; ++i) {
        pw.stepOnce();
        most = std::max(most, rs.body(bi).x.x);
    }
    // face at x + 0.3 meets the post at -0.04
    check(most < -0.34f + 0.01f, "farthest the box centre got, m (the face meets the post at -0.34)", most);
    pw.shutdown();
}

// ---------------------------------------------- a capsule over a box edge --
static void testEdge() {
    std::printf("[a capsule tipping over a box edge]\n");
    StaticWorld world;
    world.setNoGround();
    world.addBox(Vec3(-1.0f, -0.5f, 0), Vec3(1.0f, 0.5f, 1.0f));   // top at 0, edge along z at x = 0
    world.addBox(Vec3(0, -3.0f, 0), Vec3(5.0f, 0.5f, 5.0f));       // something to land on
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    // A thigh-sized capsule lying along x, its middle a little past the edge:
    // three sample spheres would put the edge between two of them.
    const int bi = rs.addBody(makeBody(RigidShapeKind::Capsule, Vec3(0.065f, 0.2f, 0), Quat::rotZ(0.5f * PI),
                                       Vec3(0, 0.13f, 0), 0.075f, 10.0f));
    float worst = 0.0f;
    for (int i = 0; i < 240; ++i) {
        pw.stepOnce();
        const RigidBody& b = rs.body(bi);
        const Vec3 e = rotate(b.q, Vec3(0, b.half.y, 0));
        // distance from the axis to the edge line (x = 0, y = 0), minus the radius
        Vec3 ca, cb;
        float best = 1e9f;
        for (int k = 0; k <= 40; ++k) {
            const Vec3 p = lerp(b.x - e, b.x + e, (float)k / 40.0f);
            // the box is x <= 0, y <= 0: distance from p to it
            const float dx = std::max(p.x, 0.0f), dy = std::max(p.y, 0.0f);
            const float d = (p.x <= 0.0f && p.y <= 0.0f) ? -std::min(-p.x, -p.y) : std::sqrt(dx * dx + dy * dy);
            best = std::min(best, d - b.radius);
        }
        (void)ca; (void)cb;
        worst = std::min(worst, best);
    }
    check(worst > -0.005f, "deepest it went into the box, m", worst);
    pw.shutdown();
}

// --------------------------------------------------- 100 km/h at the walls --
// Three targets at x = 0: a 10 cm wall, an 8 cm post, a one-sided panel
// facing the shot. Five bullets: a lattice node, a 5 cm box, a 3 cm ball, a
// capsule, a spinning plank. Each starts 3 m out at 100 km/h. Judged every
// outer step by how deep the bullet's surface is inside the target (a soft
// contact gives a little under a hit like this: up to 2 cm is allowed); for the
// wall and the panel also by where it is a second later (a post is narrow
// enough to glance off and fly past, and that is not going through it).

// Signed distance from p to the box at c with half size h (axis aligned).
static float sdAabb(const Vec3& p, const Vec3& c, const Vec3& h) {
    const Vec3 d(std::fabs(p.x - c.x) - h.x, std::fabs(p.y - c.y) - h.y, std::fabs(p.z - c.z) - h.z);
    const Vec3 o(std::max(d.x, 0.0f), std::max(d.y, 0.0f), std::max(d.z, 0.0f));
    return length(o) + std::min(std::max(d.x, std::max(d.y, d.z)), 0.0f);
}

// Signed distance from p to a turned box (body pose).
static float sdBody(const Vec3& p, const RigidBody& b) {
    return sdAabb(rotate(conjugate(b.q), p - b.x), Vec3(), b.half);
}

// Sample points of a bullet with their radii.
static int bulletPoints(const RigidBody& b, Vec3* p, float* r) {
    if (b.shape == RigidShapeKind::Box) {
        for (int k = 0; k < 8; ++k) {
            p[k] = b.toWorld(Vec3((k & 1) ? b.half.x : -b.half.x, (k & 2) ? b.half.y : -b.half.y,
                                  (k & 4) ? b.half.z : -b.half.z));
            r[k] = 0.0f;
        }
        return 8;
    }
    const Vec3 e = rotate(b.q, Vec3(0, b.shape == RigidShapeKind::Capsule ? b.half.y : 0.0f, 0));
    for (int k = 0; k <= 8; ++k) { p[k] = lerp(b.x - e, b.x + e, (float)k / 8.0f); r[k] = b.radius; }
    return 9;
}

// How deep the bullet is inside the target, m (negative: apart).
static float depthIn(int target, const RigidBody& b) {
    Vec3 p[9];
    float r[9];
    const int n = bulletPoints(b, p, r);
    float worst = -1e9f;
    if (target == 1 && b.shape == RigidShapeKind::Box) {
        // the post's axis against the box, 1 cm apart along it
        for (int k = 0; k <= 200; ++k)
            worst = std::max(worst, 0.04f - sdBody(Vec3(0, (float)k * 0.01f, 0), b));
        return worst;
    }
    for (int k = 0; k < n; ++k) {
        float d = 0.0f;
        switch (target) {
        case 0: d = r[k] - sdAabb(p[k], Vec3(0, 1.0f, 0), Vec3(0.05f, 1.0f, 1.0f)); break;
        case 1: d = r[k] + 0.04f - std::sqrt(p[k].x * p[k].x + p[k].z * p[k].z); break;
        default:                       // past the panel plane, over the panel
            if (std::fabs(p[k].z) > 1.0f || p[k].y < 0.0f || p[k].y > 2.0f) continue;
            d = p[k].x + r[k];
            break;
        }
        worst = std::max(worst, d);
    }
    return worst;
}

static void shoot(int target, int bullet, float& deepest, float& endX) {
    StaticWorld world;
    world.setNoGround();
    switch (target) {
    case 0: world.addBox(Vec3(0, 1.0f, 0), Vec3(0.05f, 1.0f, 1.0f)); break;
    case 1: world.addCapsule(Vec3(0, 0, 0), Vec3(0, 2.0f, 0), 0.04f); break;
    default:
        world.addTri(Vec3(0, 0, -1), Vec3(0, 2, 1), Vec3(0, 2, -1));
        world.addTri(Vec3(0, 0, -1), Vec3(0, 0, 1), Vec3(0, 2, 1));
        break;
    }
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    pw.gravity = Vec3();
    const float v = 100.0f / 3.6f;
    const Vec3 start(-3.0f, 1.0f, 0.0f);
    SoftBody s;
    int bi = -1;
    RigidSet& rs = pw.rigids();
    if (bullet == 0) {
        s.clear();
        s.addNode(start, 5.0f, 0.03f, 0, NodeSurface);
        s.finalize();
        s.v[0] = Vec3(v, 0, 0);
        pw.add(&s);
    } else {
        RigidBody b;
        switch (bullet) {
        case 1: b = makeBody(RigidShapeKind::Box, start, Quat::rotY(0.3f), Vec3(0.025f), 0, 0.5f); break;
        case 2: b = makeBody(RigidShapeKind::Sphere, start, Quat::identity(), Vec3(), 0.03f, 0.3f); break;
        case 3: b = makeBody(RigidShapeKind::Capsule, start, Quat::rotZ(0.5f * PI), Vec3(0, 0.05f, 0), 0.02f, 0.3f); break;
        default:
            b = makeBody(RigidShapeKind::Box, start, Quat::identity(), Vec3(0.4f, 0.01f, 0.05f), 0, 2.0f);
            b.w = Vec3(0, 30.0f, 0);
            break;
        }
        b.v = Vec3(v, 0, 0);
        bi = rs.addBody(b);
    }
    deepest = -1e9f;
    for (int i = 0; i < 240; ++i) {
        pw.stepOnce();
        if (bullet == 0) {
            RigidBody probe;
            probe.shape = RigidShapeKind::Sphere;
            probe.x = s.x[0];
            probe.radius = 0.03f;
            deepest = std::max(deepest, depthIn(target, probe));
        } else {
            deepest = std::max(deepest, depthIn(target, rs.body(bi)));
        }
    }
    endX = bullet == 0 ? s.x[0].x : rs.body(bi).x.x;
    if (bullet == 0) pw.remove(&s);
    pw.shutdown();
}

static void testTunnel() {
    std::printf("[100 km/h at a 10 cm wall, an 8 cm post and a one-sided panel]\n");
    const char* targets[3] = { "10 cm wall", "8 cm post", "one-sided panel" };
    const char* bullets[5] = { "node r 3 cm", "5 cm box", "ball r 3 cm", "capsule r 2 cm", "spinning plank" };
    for (int t = 0; t < 3; ++t) {
        float worstDeep = -1e9f, worstEnd = -1e9f;
        int wb = 0, eb = 0;
        for (int b = 0; b < 5; ++b) {
            float deep, endX;
            shoot(t, b, deep, endX);
            if (deep > worstDeep) { worstDeep = deep; wb = b; }
            if (endX > worstEnd) { worstEnd = endX; eb = b; }
        }
        char what[128];
        std::snprintf(what, sizeof(what), "%s: deepest any bullet got in while hitting, m (%s)", targets[t], bullets[wb]);
        check(worstDeep < 0.02f, what, worstDeep);
        if (t != 1) {
            std::snprintf(what, sizeof(what), "%s: farthest centre after 1 s, m (%s)", targets[t], bullets[eb]);
            check(worstEnd < 0.0f, what, worstEnd);
        }
    }
}

int main() {
    testRest();
    testPost();
    testEdge();
    testTunnel();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
