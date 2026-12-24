// =============================================================================
//  phys_rigid.cpp - do rigid bodies and joints keep their promises?
//
//  Stage F2 of docs/physics/PLAN.md. Each check prints the number it judged:
//
//    * ten boxes stacked on each other stand for 30 s - stacking is what an
//      iterative solver is worst at, and a pile of debris is a stack;
//    * a hinge does not go past its limit by more than a degree, swung into
//      it by gravity and kicked into the other one;
//    * a cone joint holds its swing and twist the same way, and an oval limit
//      (an ankle, a wrist) whirled round its rim never gives energy back;
//    * a box stays on a slope its friction can hold and slides down one it
//      cannot, at the acceleration the slope and the friction give;
//    * a ball bounces back to the height its restitution says;
//    * a human of sixteen parts, dropped, lies down, stays in one piece and
//      falls asleep - and lying there without being allowed to sleep, it does
//      not jitter; shoved down five steps ten times, it tumbles without
//      gaining energy, in one piece, and comes to rest every time;
//    * and what it costs: ten people lying awake, and ten towers of ten
//      boxes, each under 3 ms of one core per 60 Hz frame.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_rigid.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_rigid.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/phys/World.h"
#include "phys_human.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-60s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-60s %.6g\n", what, got);
}

static RigidBody makeBox(const Vec3& at, const Vec3& half, float mass, float mu = 0.6f) {
    RigidBody b;
    b.shape = RigidShapeKind::Box;
    b.half = half;
    b.x = at;
    b.friction = mu;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return b;
}

// Angle of the child's frame in the parent's, split into swing and twist,
// degrees. The same decomposition the solver limits.
static void jointAngles(const RigidSet& rs, const Joint& j, float& swingDeg, float& twistDeg) {
    const RigidBody& a = rs.body(j.a);
    const Quat Qa = a.q * j.fa;
    const Quat Qb = j.b >= 0 ? rs.body(j.b).q * j.fb : j.fb;
    Quat r = conjugate(Qb) * Qa;
    if (r.w < 0.0f) { r.x = -r.x; r.y = -r.y; r.z = -r.z; r.w = -r.w; }
    Quat tw(r.x, 0.0f, 0.0f, r.w);
    const float l = std::sqrt(tw.x * tw.x + tw.w * tw.w);
    tw = l > 1.0e-9f ? Quat(tw.x / l, 0, 0, tw.w / l) : Quat::identity();
    const Quat sw = r * conjugate(tw);
    twistDeg = 2.0f * std::atan2(tw.x, tw.w) * RAD2DEG;
    const float s = std::sqrt(sw.x * sw.x + sw.y * sw.y + sw.z * sw.z);
    swingDeg = 2.0f * std::atan2(s, std::fabs(sw.w)) * RAD2DEG;
}

static float jointGap(const RigidSet& rs, const Joint& j) {
    const RigidBody& a = rs.body(j.a);
    const Vec3 pa = a.x + rotate(a.q, j.pa);
    const Vec3 pb = j.b >= 0 ? rs.body(j.b).x + rotate(rs.body(j.b).q, j.pb) : j.pb;
    return length(pa - pb);
}

// ---------------------------------------------------------------------------
static void testTower() {
    std::printf("[a tower of ten boxes, 30 s]\n");
    StaticWorld world;
    world.setGround(0.0f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    rs.sleepTime = 1.0e9f;                     // stand, do not sleep: this is about the solver
    const float s = 0.2f;                      // half size
    for (int i = 0; i < 10; ++i)
        rs.addBody(makeBox(Vec3(0.0f, s + 2.0f * s * (float)i, 0.0f), Vec3(s), 20.0f));
    float worstTilt = 0.0f;
    for (int i = 0; i < 240 * 30; ++i) {
        pw.stepOnce();
        for (int k = 0; k < 10; ++k) {
            const Vec3 up = rotate(rs.body(k).q, Vec3(0, 1, 0));
            worstTilt = std::max(worstTilt, std::acos(clampf(up.y, -1.0f, 1.0f)) * RAD2DEG);
        }
    }
    const RigidBody& top = rs.body(9);
    const float drift = std::sqrt(top.x.x * top.x.x + top.x.z * top.x.z);
    const float sink = (s + 2.0f * s * 9.0f) - top.x.y;
    check(drift < 0.01f, "top box sideways drift, m", drift);
    check(std::fabs(sink) < 0.01f, "top box sank (+) or rose (-), m", sink);
    check(worstTilt < 1.0f, "worst tilt of any box, degrees", worstTilt);
    float fastest = 0.0f;
    for (int k = 0; k < 10; ++k) fastest = std::max(fastest, length(rs.body(k).v));
    check(fastest < 0.001f, "at 30 s nothing moves, fastest m/s", fastest);
    pw.shutdown();
}

static void testHinge() {
    std::printf("[a hinge swung into its limits]\n");
    StaticWorld world;
    world.setNoGround();
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    // A plank along Z, hinged to the world at its back end about X.
    const int p = rs.addBody(makeBox(Vec3(0, 1, 0.5f), Vec3(0.05f, 0.05f, 0.5f), 10.0f));
    Joint j;
    j.a = p; j.b = -1;
    j.kind = JointKind::Hinge;
    j.pa = Vec3(0, 0, -0.5f);
    j.pb = Vec3(0, 1, 0);
    j.twistMin = -30.0f * DEG2RAD;
    j.twistMax = 45.0f * DEG2RAD;
    const int ji = rs.addJoint(j);
    float worstOver = 0.0f, worstSwing = 0.0f, worstGap = 0.0f;
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < 240 * 6; ++i) {
        if (i == 240 * 3) {   // kick it up hard, into the other limit
            RigidBody& b = rs.body(p);
            rs.wakeGroup(b.group);   // it has gone to sleep resting on its limit
            b.w = Vec3(-9.0f, 0, 0);
            b.v = cross(b.w, b.x - Vec3(0, 1, 0));
        }
        pw.stepOnce();
        float sw, tw;
        jointAngles(rs, rs.joint(ji), sw, tw);
        lo = std::min(lo, tw); hi = std::max(hi, tw);
        worstOver = std::max(worstOver, std::max(tw - 45.0f, -30.0f - tw));
        worstSwing = std::max(worstSwing, sw);
        worstGap = std::max(worstGap, jointGap(rs, rs.joint(ji)));
    }
    std::printf("        swung between %.2f and %.2f degrees\n", lo, hi);
    check(hi > 44.0f && lo < -29.0f, "reached both limits", hi - lo);
    check(worstOver < 1.0f, "worst overshoot past a limit, degrees", worstOver);
    check(worstSwing < 1.0f, "worst wobble off the hinge axis, degrees", worstSwing);
    check(worstGap < 0.002f, "worst gap at the pin, m", worstGap);
    pw.shutdown();
}

static void testCone() {
    std::printf("[a cone joint spun against its limits]\n");
    StaticWorld world;
    world.setNoGround();
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    // A capsule hanging down from a ball joint; frame X along the capsule.
    RigidBody c;
    c.shape = RigidShapeKind::Capsule;
    c.radius = 0.05f;
    c.half = Vec3(0, 0.25f, 0);
    c.x = Vec3(0, 1.7f, 0);
    rigidSetMass(c, 4.0f);
    const int ci = rs.addBody(c);
    Joint j;
    j.a = ci; j.b = -1;
    j.kind = JointKind::Cone;
    j.pa = Vec3(0, 0.3f, 0);
    j.pb = Vec3(0, 2.0f, 0);
    const Quat F = quatFromBasis(Vec3(0, -1, 0), Vec3(1, 0, 0), Vec3(0, 0, -1));   // X down
    j.fa = conjugate(rs.body(ci).q) * F;
    j.fb = F;
    j.swingY = 30.0f * DEG2RAD;
    j.swingZ = 30.0f * DEG2RAD;
    j.twistMin = -20.0f * DEG2RAD;
    j.twistMax = 20.0f * DEG2RAD;
    const int ji = rs.addJoint(j);
    RigidBody& b = rs.body(ci);
    b.w = Vec3(6.0f, 9.0f, 4.0f);        // swing and twist at once
    b.v = cross(b.w, b.x - Vec3(0, 2.0f, 0));
    float worstSwing = 0.0f, worstTwist = 0.0f, worstGap = 0.0f;
    for (int i = 0; i < 240 * 4; ++i) {
        pw.stepOnce();
        float sw, tw;
        jointAngles(rs, rs.joint(ji), sw, tw);
        worstSwing = std::max(worstSwing, sw);
        worstTwist = std::max(worstTwist, std::fabs(tw));
        worstGap = std::max(worstGap, jointGap(rs, rs.joint(ji)));
    }
    check(worstSwing < 31.0f, "worst swing (limit 30), degrees", worstSwing);
    check(worstTwist < 21.0f, "worst twist (limit 20), degrees", worstTwist);
    check(worstGap < 0.002f, "worst gap at the ball, m", worstGap);
    pw.shutdown();
}

// Kinetic energy of one body, J.
static double kineticEnergy(const RigidBody& c) {
    const Vec3 wl = rotate(conjugate(c.q), c.w);
    return 0.5 / c.invMass * dot(c.v, c.v) +
           0.5 * (wl.x * wl.x / c.invI.x + wl.y * wl.y / c.invI.y + wl.z * wl.z / c.invI.z);
}

// A foot on an ankle with an oval swing limit (45 x 20 degrees), pinned to
// the world, no gravity, whirled round the rim. The limits only ever take
// energy out. (Pushed back along the radius instead of the rim's normal, it
// went to 5-20 times the energy it started with; a round cone never shows it.)
static void whirlOval(float limY, float limZ, const Vec3& w0, double& gain, float& twist) {
    StaticWorld world;
    world.setNoGround();
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    pw.gravity = Vec3();
    RigidSet& rs = pw.rigids();
    rs.sleepTime = 1.0e9f;
    const int fi = rs.addBody(makeBox(Vec3(0, 1.0f, 0.10f), Vec3(0.05f, 0.035f, 0.12f), 1.09f));
    Joint j;
    j.a = fi; j.b = -1;
    j.kind = JointKind::Universal;
    j.pa = Vec3(0, 0.05f, -0.10f);
    j.pb = Vec3(0, 1.05f, 0);
    const Quat F = quatFromBasis(Vec3(0, -1, 0), Vec3(0, 0, 1), Vec3(-1, 0, 0));   // X down the shin, Y forward
    j.fa = conjugate(rs.body(fi).q) * F;
    j.fb = F;
    j.swingY = limY * DEG2RAD;
    j.swingZ = limZ * DEG2RAD;
    const int ji = rs.addJoint(j);
    RigidBody& b = rs.body(fi);
    b.w = w0;
    b.v = cross(b.w, b.x - Vec3(0, 1.05f, 0));
    const double e0 = kineticEnergy(b);
    double emax = e0;
    twist = 0.0f;
    for (int i = 0; i < 240 * 3; ++i) {
        pw.stepOnce();
        emax = std::max(emax, kineticEnergy(rs.body(fi)));
        float sw, tw;
        jointAngles(rs, rs.joint(ji), sw, tw);
        twist = std::max(twist, std::fabs(tw));
    }
    gain = emax / e0;
    pw.shutdown();
}

static void testOval() {
    std::printf("[a foot whirled round an oval ankle limit, no gravity]\n");
    double g1, g2, g3;
    float t1, t2, t3;
    whirlOval(45.0f, 20.0f, Vec3(3, 40, 25), g1, t1);
    whirlOval(45.0f, 20.0f, Vec3(10, -30, 30), g2, t2);
    whirlOval(70.0f, 25.0f, Vec3(0, 50, 10), g3, t3);
    check(g1 <= 1.001, "45 x 20, highest energy / start", g1);
    check(g2 <= 1.001, "45 x 20 the other way, highest energy / start", g2);
    check(g3 <= 1.001, "70 x 25 (a wrist), highest energy / start", g3);
    const float t = std::max(t1, std::max(t2, t3));
    check(t < 1.0f, "locked twist, worst degrees", t);
}

static void slope(float deg, float& slid, float& speed, float& v0) {
    StaticWorld world;
    world.setNoGround();
    const Quat q = Quat::rotZ(deg * DEG2RAD);
    world.addOBox(Vec3(0, 0, 0), Vec3(4.0f, 0.2f, 1.0f), q);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    rs.sleepTime = 1.0e9f;
    const Vec3 n = rotate(q, Vec3(0, 1, 0));
    const Vec3 down = rotate(q, Vec3(-1, 0, 0));   // down the slope
    RigidBody b = makeBox(n * (0.2f + 0.15f), Vec3(0.15f), 5.0f, 0.6f);
    b.q = q;
    const int bi = rs.addBody(b);
    for (int i = 0; i < 24; ++i) pw.stepOnce();   // settle onto it
    const Vec3 start = rs.body(bi).x;
    v0 = dot(rs.body(bi).v, down);                 // on 35 degrees it is already going
    for (int i = 0; i < 240; ++i) pw.stepOnce();  // one second
    slid = dot(rs.body(bi).x - start, down);
    speed = dot(rs.body(bi).v, down);
    pw.shutdown();
}

static void testFriction() {
    std::printf("[friction 0.6 on a slope]\n");
    float slid, speed, v0;
    slope(20.0f, slid, speed, v0);
    check(std::fabs(slid) < 0.005f, "20 degrees (tan 0.36): stays, m slid in 1 s", slid);
    slope(35.0f, slid, speed, v0);
    // a = g (sin 35 - 0.6 cos 35) = 0.805 m/s^2. It is already sliding at v0
    // when the second starts (the settling tenth of a second is on the slope
    // too): v0 + a/2 metres and v0 + a m/s after it, within 5%.
    const float a = 9.81f * (std::sin(35.0f * DEG2RAD) - 0.6f * std::cos(35.0f * DEG2RAD));
    std::printf("        speed when the second starts %.3f m/s\n", v0);
    check(std::fabs(slid - (v0 + 0.5f * a)) < 0.05f * 0.5f * a, "35 degrees (tan 0.70): slides, m in 1 s (v0 + 0.40)", slid);
    check(std::fabs(speed - (v0 + a)) < 0.05f * a, "and gathers speed, m/s after 1 s (v0 + 0.805)", speed);
}

static void testBounce() {
    std::printf("[a ball with restitution 0.5 dropped from 1 m]\n");
    StaticWorld world;
    world.setGround(0.0f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    RigidBody b;
    b.shape = RigidShapeKind::Sphere;
    b.radius = 0.1f;
    b.x = Vec3(0, 1.1f, 0);
    b.restitution = 0.5f;
    rigidSetMass(b, 1.0f);
    const int bi = rs.addBody(b);
    float peak = 0.0f;
    bool landed = false;
    for (int i = 0; i < 240 * 2; ++i) {
        pw.stepOnce();
        const RigidBody& r = rs.body(bi);
        if (!landed && r.x.y < 0.1001f + 0.01f && r.v.y >= 0.0f) landed = true;
        if (landed) peak = std::max(peak, r.x.y - 0.1f);
    }
    check(std::fabs(peak - 0.25f) < 0.05f, "bounce height, m (e^2 x 1 m = 0.25)", peak);
    pw.shutdown();
}

static void dropHuman(bool allowSleep, float& sleptAt, float& jitter, float& worstGap, float& lowest,
                      float& worstOver) {
    StaticWorld world;
    world.setGround(0.0f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    if (!allowSleep) rs.sleepTime = 1.0e9f;
    // Face down, a little rolled and pitched, pelvis about a metre up.
    const Quat turn = Quat::rotX(0.5f * PI + 0.25f) * Quat::rotZ(0.3f);
    const Human h = buildHuman(rs, turn, Vec3(0, 1.0f, -0.9f));
    sleptAt = -1.0f;
    jitter = 0.0f;
    worstGap = 0.0f;
    lowest = 1e9f;
    worstOver = 0.0f;
    const int steps = 240 * 8;
    for (int i = 0; i < steps; ++i) {
        pw.stepOnce();
        bool asleep = true;
        for (int k = 0; k < 16; ++k) {
            const RigidBody& b = rs.body(h.body[k]);
            asleep &= !b.awake;
            if (i >= steps - 240) {
                // fastest point of the body: centre speed plus spin times reach
                const float reach = length(b.half) + b.radius;
                jitter = std::max(jitter, length(b.v) + length(b.w) * reach);
            }
            lowest = std::min(lowest, b.x.y - (b.shape == RigidShapeKind::Box ? 0.0f : b.radius));
        }
        if (asleep && sleptAt < 0.0f) sleptAt = (float)(i + 1) / 240.0f;
        if (i > 240) {
            for (int ji : h.joints) {
                const Joint& j = rs.joint(ji);
                worstGap = std::max(worstGap, jointGap(rs, j));
                float sw, tw;
                jointAngles(rs, j, sw, tw);
                if (j.kind == JointKind::Hinge) {
                    worstOver = std::max(worstOver, std::max(tw - j.twistMax * RAD2DEG, j.twistMin * RAD2DEG - tw));
                    worstOver = std::max(worstOver, sw);
                }
            }
        }
    }
    // Boxes: lowest corner.
    for (int k = 0; k < 16; ++k) {
        const RigidBody& b = rs.body(h.body[k]);
        if (b.shape != RigidShapeKind::Box) continue;
        for (int c = 0; c < 8; ++c) {
            const Vec3 p = b.toWorld(Vec3((c & 1) ? b.half.x : -b.half.x, (c & 2) ? b.half.y : -b.half.y,
                                          (c & 4) ? b.half.z : -b.half.z));
            lowest = std::min(lowest, p.y);
        }
    }
    pw.shutdown();
}

static void testHuman() {
    std::printf("[a human of sixteen parts dropped from a metre]\n");
    float slept, jitter, gap, lowest, over;
    dropHuman(true, slept, jitter, gap, lowest, over);
    check(slept > 0.0f && slept < 6.0f, "falls asleep, seconds after the drop", slept);
    check(gap < 0.005f, "joints stay together, worst gap m", gap);
    check(over < 2.0f, "knees and elbows stay in their limits, worst degrees over", over);
    check(lowest > -0.01f, "nothing under the ground, lowest m", lowest);
    dropHuman(false, slept, jitter, gap, lowest, over);
    check(jitter < 0.001f, "not allowed to sleep: fastest point over the 8th second, m/s", jitter);
}

// A human standing at the top of five 18 cm steps, shoved at the shoulders:
// it pitches over and tumbles down head first, every part hitting edges.
// Its energy (motion plus height) never climbs above what it started with,
// it stays in one piece, and it comes to rest. Ten shoves, not one: every fall
// is its own, and a single one passes or fails by luck. The joints are as
// tough as living ones, half a N m per rad/s: with none at all a foot left
// hanging over an edge swings for ever, with nothing touching it, and rightly
// so - of forty such falls twenty-four never slept.
struct Fall {
    double start = 0.0, end = 0.0, emax = 0.0, rise = 0.0;
    float gap = 0.0f, restGap = 0.0f, out = 0.0f, sleptAt = -1.0f;
};

static Fall fallDownStairs(float shove) {
    Fall r;
    StaticWorld world;
    world.setGround(0.0f);
    for (int i = 0; i < 5; ++i) {
        const float hgt = 0.18f * (float)(5 - i);
        world.addBox(Vec3(1.2f + 0.3f * (float)i, hgt * 0.5f, 0), Vec3(0.15f, hgt * 0.5f, 1.0f));
    }
    world.addBox(Vec3(0.3f, 0.45f, 0), Vec3(0.75f, 0.45f, 1.0f));   // the landing
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    const Human h = buildHuman(rs, Quat::rotY(0.5f * PI), Vec3(0.75f, 0.92f, 0));
    for (int k = 0; k < 16; ++k) {
        RigidBody& b = rs.body(h.body[k]);
        b.v = Vec3(shove, 0.0f, 0.0f) * clampf((b.x.y - 0.9f) / 1.7f, 0.0f, 1.0f);   // shoulders first
    }
    for (int ji : h.joints) {
        Joint& j = rs.joint(ji);
        j.motor = true;
        j.motorCompliance = 1.0e6f;             // pulls nowhere
        j.motorDamping = 0.5f;
    }
    auto energy = [&]() {
        double e = 0.0;
        for (int k = 0; k < 16; ++k) {
            const RigidBody& b = rs.body(h.body[k]);
            e += kineticEnergy(b) + 9.81 / b.invMass * b.x.y;
        }
        return e;
    };
    r.start = r.emax = energy();
    double eprev = r.start;
    for (int i = 0; i < 240 * 12 && r.sleptAt < 0.0f; ++i) {
        pw.stepOnce();
        const double e = energy();
        r.emax = std::max(r.emax, e);
        r.rise = std::max(r.rise, e - eprev);
        eprev = e;
        if (!rs.groupAwake(rs.body(h.body[0]).group)) r.sleptAt = (float)(i + 1) / 240.0f;
        for (int ji : h.joints) r.gap = std::max(r.gap, jointGap(rs, rs.joint(ji)));
    }
    for (int ji : h.joints) r.restGap = std::max(r.restGap, jointGap(rs, rs.joint(ji)));
    r.out = rs.body(h.body[0]).x.x;
    r.end = energy();
    pw.shutdown();
    return r;
}

static void testStairs() {
    std::printf("[a human shoved down five steps, ten times]\n");
    double top = 0.0, rise = 0.0;
    float gap = 0.0f, restGap = 0.0f, nearest = 1.0e9f;
    std::vector<float> slept;
    int never = 0;
    for (int k = 0; k < 10; ++k) {
        const Fall r = fallDownStairs(1.6f + 0.08f * (float)k);
        std::printf("        shoved at %.2f m/s: %.0f J at the top, %.0f J at rest %.2f m out after %.2f s, worst joint %.1f mm\n",
                    1.6 + 0.08 * k, r.start, r.end, r.out, r.sleptAt, r.gap * 1000.0f);
        top = std::max(top, r.emax / r.start);
        rise = std::max(rise, r.rise / r.start);
        gap = std::max(gap, r.gap);
        restGap = std::max(restGap, r.restGap);
        nearest = std::min(nearest, r.out);
        slept.push_back(r.sleptAt);
        never += r.sleptAt < 0.0f;
    }
    check(top <= 1.0001, "highest energy / at the top", top);
    check(rise < 0.02, "biggest rise in one step (soft push-out), share of the start", rise);
    // An arm caught between the chest and a step edge stretches its elbow
    // for a few steps: 4-8 mm in most of a dozen shoves, up to 15 mm in
    // some, with any number of passes or sub steps tried.
    check(gap < 0.02f, "joints stay together while tumbling, worst gap m", gap);
    check(restGap < 0.002f, "and at rest, worst gap m", restGap);
    check(nearest > 1.0f, "off the landing, shortest fall, pelvis x at rest m", nearest);
    std::sort(slept.begin(), slept.end());
    check(never == 0, "falls that never slept in 12 s", never);
    check(slept[5] < 6.0f, "comes to rest and sleeps, s, half of them by", slept[5]);
    check(slept.back() < 8.0f, "... and the last by", slept.back());
}

// ms per 60 Hz frame (4 outer steps) on one core, nothing allowed to sleep.
static double costOf(bool people) {
    StaticWorld world;
    world.setGround(0.0f);
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    RigidSet& rs = pw.rigids();
    rs.sleepTime = 1.0e9f;
    for (int k = 0; k < 10; ++k) {
        if (people) {
            buildHuman(rs, Quat::rotX(0.5f * PI + 0.25f) * Quat::rotZ(0.3f * (float)k), Vec3(3.0f * (float)k, 1.0f, 0));
        } else {
            for (int i = 0; i < 10; ++i)
                rs.addBody(makeBox(Vec3(3.0f * (float)k, 0.2f + 0.4f * (float)i, 0), Vec3(0.2f), 20.0f));
        }
    }
    for (int i = 0; i < 240 * 3; ++i) pw.stepOnce();   // settle first
    double best = 1.0e9;
    for (int rep = 0; rep < 3; ++rep) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 240; ++i) pw.stepOnce();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms / 60.0 < best) best = ms / 60.0;
    }
    pw.shutdown();
    return best;
}

static void testCost() {
    std::printf("[cost]\n");
    const double people = costOf(true);
    check(people < 3.0, "10 people awake (160 parts), ms per 60 Hz frame, one core", people);
    const double towers = costOf(false);
    check(towers < 3.0, "10 towers of 10 boxes awake, ms per 60 Hz frame, one core", towers);
}

int main() {
    testTower();
    testHinge();
    testCone();
    testOval();
    testFriction();
    testBounce();
    testHuman();
    testStairs();
    testCost();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
