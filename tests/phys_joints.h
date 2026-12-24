// =============================================================================
//  phys_joints.h - what the two joint tests share (header only).
// =============================================================================
#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
#include "../src/phys/World.h"
#include "../src/phys/Constraint.h"
#include "../src/phys/Rope.h"

namespace pm {

inline int g_fail = 0;
inline void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-66s %.6g\n", what, got);
}
inline void near_(double got, double want, double tol, const char* what) {   // tol: a share of `want`
    const bool ok = std::fabs(got - want) <= tol * std::fabs(want);
    std::printf("  %s  %-66s %.6g (%.6g, %+.2f%%)\n", ok ? "ok  " : "FAIL", what, got, want, 100.0 * (got / want - 1.0));
    if (!ok) ++g_fail;
}

inline RigidBody boxBody(const Vec3& at, const Vec3& half, float mass, float mu = 0.6f) {
    RigidBody b;
    b.shape = RigidShapeKind::Box;
    b.half = half;
    b.x = at;
    b.friction = mu;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return b;
}
inline RigidBody ballBody(const Vec3& at, float radius, float mass, float mu = 0.6f) {
    RigidBody b;
    b.shape = RigidShapeKind::Sphere;
    b.radius = radius;
    b.x = at;
    b.friction = mu;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return b;
}

// A world of its own, on the calling thread.
struct Lab {
    StaticWorld world;
    PhysWorld pw;
    RigidSet& rs;
    float dt;
    explicit Lab(bool ground, const std::vector<StaticShape>& boxes = {}, int workers = 0) : rs(pw.rigids()), dt(0) {
        if (ground) world.setGround(0.0f); else world.setNoGround();
        for (const StaticShape& s : boxes) world.addBox(s.c, s.h);
        world.build();
        pw.init(&world, workers);
        dt = pw.stepDt;
    }
    ~Lab() { pw.shutdown(); }
    void awake() { rs.sleepTime = 1.0e9f; }
    template <class F> void run(float seconds, F each) {
        const int n = (int)std::lround(seconds / dt);
        for (int i = 0; i < n; ++i) { pw.stepOnce(); each((float)(i + 1) * dt); }
    }
    void run(float seconds) { run(seconds, [](float) {}); }
    double energy() const {
        double e = 0.0;
        for (int i = 0; i < rs.bodyCount(); ++i) {
            const RigidBody& b = rs.body(i);
            if (!b.alive || b.invMass <= 0.0f) continue;
            const Vec3 l = rotate(conjugate(b.q), b.w);
            e += 0.5 * dot(b.v, b.v) / b.invMass + 9.81 * b.x.y / b.invMass;
            e += 0.5 * (l.x * l.x / b.invI.x + l.y * l.y / b.invI.y + l.z * l.z / b.invI.z);
        }
        return e;
    }
};

inline StaticShape slab(const Vec3& c, const Vec3& h) {
    StaticShape s;
    s.c = c;
    s.h = h;
    return s;
}

// The period of something swinging: the time between upward crossings of
// `mid`, by straight lines between samples.
struct Period {
    float mid, last = 0.0f, firstT = -1.0f, lastT = -1.0f;
    int n = 0;
    bool any = false;
    explicit Period(float m) : mid(m) {}
    void add(float t, float dt, float v) {
        v -= mid;
        if (any && last < 0.0f && v >= 0.0f) {
            lastT = t - dt * v / (v - last);
            if (firstT < 0.0f) firstT = lastT; else ++n;
        }
        last = v;
        any = true;
    }
    float period() const { return n > 0 ? (lastT - firstT) / (float)n : 0.0f; }
};

} // namespace pm
