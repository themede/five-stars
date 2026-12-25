// =============================================================================
//  phys_solid_kit.h - what the phys_solid_* tests share: the check, one of each
//  kind of body, a world of one thread, energy, random turns.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include "../src/phys/Collide.h"
#include "../src/phys/Hull.h"
#include "../src/phys/World.h"

namespace solidkit {
using namespace pm;

inline int g_fail = 0;
inline void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-66s %.6g\n", what, got);
}
inline int finish() {
    if (g_fail) std::printf("\nFAILED (%d failures)\n", g_fail);
    else        std::printf("\nall good (0 failures)\n");
    return g_fail ? 1 : 0;
}

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 0x1F123BB5u) : s(seed) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s & 0xFFFFFF) / (float)0x1000000; }
    float range(float a, float b) { return a + (b - a) * next(); }
    Vec3 in(float r) { return Vec3(range(-r, r), range(-r, r), range(-r, r)); }
    Quat turn() {
        for (;;) {
            const Quat q(range(-1, 1), range(-1, 1), range(-1, 1), range(-1, 1));
            const float l = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
            if (l > 0.05f && l < 1.0f) return normalize(q);
        }
    }
};

struct World : PhysWorld {
    explicit World(StaticWorld& w, int workers = 0) { init(&w, workers); }
    ~World() { shutdown(); }
};

inline double energy(const RigidBody& b, const Vec3& g) {
    const Vec3 l = rotate(conjugate(b.q), b.w);
    const double m = b.mass();
    return 0.5 * m * dot(b.v, b.v) + 0.5 * (l.x * l.x / b.invI.x + l.y * l.y / b.invI.y + l.z * l.z / b.invI.z) - m * dot(g, b.x);
}

inline Vec3 rotVecOf(Quat q) {
    if (q.w < 0) { q.x = -q.x; q.y = -q.y; q.z = -q.z; q.w = -q.w; }
    const float s = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
    return s < 1e-9f ? Vec3() : Vec3(q.x, q.y, q.z) * (2.0f * std::atan2(s, q.w) / s);
}

// One of each: a 40 x 20 x 30 cm crate, a ball, a capsule lying, an eight-sided
// drum lying (a hull), a stool of a top and four legs (a compound), a wedge
// (a hull with a slope).
enum { kBox, kBall, kCapsule, kDrum, kStool, kWedge, kKinds };
inline const char* kindName(int k) {
    static const char* n[] = { "box", "ball", "capsule", "drum", "stool", "wedge" };
    return n[k];
}
// How high its centre is when it lies as thing() makes it.
inline float restHeight(int kind);

inline RigidBody thing(int kind, const Vec3& at) {
    RigidBody b;
    b.friction = 0.5f;
    b.restitution = 0.0f;
    if (kind <= kCapsule) {
        b.shape = kind == kBox ? RigidShapeKind::Box : (kind == kBall ? RigidShapeKind::Sphere : RigidShapeKind::Capsule);
        b.half = kind == kBox ? Vec3(0.2f, 0.1f, 0.15f) : Vec3(0, 0.25f, 0);
        b.radius = 0.1f;
        if (kind == kCapsule) b.q = Quat::rotX(0.5f * PI);
        rigidSetMass(b, 8.0f);
        b.x = at;
        return b;
    }
    PropPiece p;
    p.material = PhysMat::Wood;
    p.mass = 8.0f;
    if (kind == kDrum || kind == kWedge) {
        PropShape s;
        s.kind = PropShapeKind::Hull;
        if (kind == kDrum)
            for (int k = 0; k < 8; ++k)
                for (int e = -1; e <= 1; e += 2)
                    s.points.push_back(Vec3(0.1f * std::cos(TWO_PI * ((float)k + 0.5f) / 8.0f), 0.1f * std::sin(TWO_PI * ((float)k + 0.5f) / 8.0f), 0.2f * (float)e));
        else
            for (int e = -1; e <= 1; e += 2) {
                s.points.push_back(Vec3(-0.2f, 0, 0.12f * (float)e));
                s.points.push_back(Vec3(0.2f, 0, 0.12f * (float)e));
                s.points.push_back(Vec3(0.2f, 0.2f, 0.12f * (float)e));
            }
        p.shapes.push_back(s);
    } else {
        PropShape s;
        s.c = Vec3(0, 0.43f, 0); s.half = Vec3(0.18f, 0.02f, 0.18f);
        p.shapes.push_back(s);
        for (int k = 0; k < 4; ++k) {
            s.c = Vec3((k & 1) ? 0.15f : -0.15f, 0.205f, (k & 2) ? 0.15f : -0.15f);
            s.half = Vec3(0.02f, 0.205f, 0.02f);
            p.shapes.push_back(s);
        }
    }
    makeBody(p, Vec3(), Quat::identity(), b);
    b.material = 0;
    if (b.shapes) {
        // The bare numbers above, not the table's: what these tests are about is shapes.
        auto plain = std::make_shared<RigidShapes>(*b.shapes);
        for (RigidShape& s : plain->list) s.material = 0;
        b.shapes = plain;
    }
    b.friction = 0.5f;
    b.restitution = 0.0f;
    b.x = at;
    return b;
}

inline float restHeight(int kind) {
    const RigidBody b = thing(kind, Vec3());
    float low = 0.0f;
    for (int i = 0; i < rigidShapeCount(b); ++i) {
        ConvexShape s;
        Vec3 lo, hi;
        rigidShapeAt(b, i, Vec3(), s);
        s.bounds(lo, hi);
        low = std::min(low, lo.y);
    }
    return -low;
}

} // namespace solidkit
