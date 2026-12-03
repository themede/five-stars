// =============================================================================
//  phys_citydrop.h - the district as static shapes, and a thousand bodies
//  dropped over it. Shared by phys_city (the numbers) and phys_view's "city"
//  scene (the picture), so both look at the very same fall.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include "../src/phys/World.h"
#include "../src/world/City.h"

namespace citydrop {

using namespace pm;

struct Rng {
    uint32_t s = 0x2545F491u;
    float next() {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float)(s & 0xFFFFFF) / (float)0x1000000;
    }
    float range(float a, float b) { return a + (b - a) * next(); }
};

// Where the heap goes: the plaza, clear of blocks.
inline Vec3 heapCentre() { return Vec3(0.0f, 0.0f, -70.0f); }

// The district's blocks as static shapes, turned ones as turned boxes; lo/hi
// get the district's bounds.
inline void loadCity(const City& city, StaticWorld& world, Vec3& lo, Vec3& hi) {
    lo = Vec3(1e30f);
    hi = Vec3(-1e30f);
    world.setGround(0.0f);
    for (const CityBox& b : city.boxes()) {
        if (std::fabs(b.yaw) > 1.0e-4f) world.addOBox(b.center, b.half, Quat::rotY(b.yaw));
        else world.addBox(b.center, b.half);
        lo = minV(lo, b.center - b.half);
        hi = maxV(hi, b.center + b.half);
    }
}

// A thousand boxes, balls and capsules: eight hundred anywhere over the
// district 3 to 30 m up, two hundred in a column over the plaza. None starts
// inside a block. The world must be built.
inline void dropThousand(const StaticWorld& world, const Vec3& lo, const Vec3& hi, RigidSet& rs, Rng& rng) {
    std::vector<int> cand;
    const Vec3 heap = heapCentre();
    for (int i = 0; i < 1000; ++i) {
        RigidBody b;
        const float kind = rng.next();
        if (kind < 0.6f) {
            b.shape = RigidShapeKind::Box;
            b.half = Vec3(rng.range(0.1f, 0.5f), rng.range(0.1f, 0.4f), rng.range(0.1f, 0.5f));
        } else if (kind < 0.85f) {
            b.shape = RigidShapeKind::Sphere;
            b.radius = rng.range(0.1f, 0.3f);
        } else {
            b.shape = RigidShapeKind::Capsule;
            b.half = Vec3(0, rng.range(0.1f, 0.4f), 0);
            b.radius = rng.range(0.05f, 0.15f);
        }
        b.q = normalize(Quat(rng.range(-1, 1), rng.range(-1, 1), rng.range(-1, 1), rng.range(-1, 1)));
        b.friction = 0.6f;
        b.restitution = rng.range(0.0f, 0.3f);
        for (int tries = 0; tries < 50; ++tries) {
            if (i < 800) b.x = Vec3(rng.range(lo.x, hi.x), rng.range(3.0f, 30.0f), rng.range(lo.z, hi.z));
            else b.x = heap + Vec3(rng.range(-3.0f, 3.0f), 1.0f + 0.15f * (float)(i - 800), rng.range(-3.0f, 3.0f));
            const float r = length(b.half) + b.radius;
            cand.clear();
            world.query(b.x - Vec3(r), b.x + Vec3(r), cand);
            if (cand.empty()) break;
        }
        rigidSetMass(b, 4.0f + 40.0f * rng.next());
        rs.addBody(b);
    }
}

// The lowest point of a body: a box's lowest corner, a capsule's lower cap.
inline float lowestPoint(const RigidBody& b) {
    if (b.shape == RigidShapeKind::Sphere) return b.x.y - b.radius;
    const Vec3 ax = rotate(b.q, Vec3(1, 0, 0)), ay = rotate(b.q, Vec3(0, 1, 0)), az = rotate(b.q, Vec3(0, 0, 1));
    if (b.shape == RigidShapeKind::Capsule) return b.x.y - std::fabs(ay.y) * b.half.y - b.radius;
    return b.x.y - std::fabs(ax.y) * b.half.x - std::fabs(ay.y) * b.half.y - std::fabs(az.y) * b.half.z;
}

// Signed distance from p to a static box or turned box.
inline float sdStatic(const StaticShape& s, const Vec3& p) {
    const Quat q = s.kind == StaticKind::OBox ? s.q : Quat::identity();
    const Vec3 l = rotate(conjugate(q), p - s.c);
    const Vec3 d(std::fabs(l.x) - s.h.x, std::fabs(l.y) - s.h.y, std::fabs(l.z) - s.h.z);
    const Vec3 o(std::fmax(d.x, 0.0f), std::fmax(d.y, 0.0f), std::fmax(d.z, 0.0f));
    return length(o) + std::fmin(std::fmax(d.x, std::fmax(d.y, d.z)), 0.0f);
}

}  // namespace citydrop
