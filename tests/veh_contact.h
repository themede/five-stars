// =============================================================================
//  veh_contact.h - cars set up to hit each other, posts and crates, and what is
//  measured on them. Shared by veh_contact (the checks) and phys_view's contact
//  scenes, so the pictures are of the crashes the numbers are from.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "phys_car.h"

namespace pm {

// Where the skins of two bodies run through each other: an edge of one through
// a triangle of the other. How deep is how far the shorter way back is: along
// the edge to its nearer end, or across the triangle to its nearest side.
struct Pierced { int count = 0; float deepest = 0.0f; Vec3 at; };

inline void pierceOne(const SoftBody& E, const SoftBody& T, bool self, Pierced& out) {
    const Vec3 o = E.origin - T.origin;
    for (const SoftTri& t : T.tris) {
        if (t.bits & TriGone) continue;
        const Vec3 a = T.x[t.a], b = T.x[t.b], c = T.x[t.c];
        const Vec3 n = cross(b - a, c - a);
        const float nl = length(n);
        if (nl < 1.0e-8f) continue;
        for (const SoftEdge& e : E.edges) {
            if (self && (e.a == t.a || e.a == t.b || e.a == t.c || e.b == t.a || e.b == t.b || e.b == t.c)) continue;
            const Vec3 p = E.x[e.a] + o, q = E.x[e.b] + o;
            const float hp = dot(p - a, n) / nl, hq = dot(q - a, n) / nl;
            if (hp * hq >= 0.0f) continue;
            const Vec3 x = lerp(p, q, hp / (hp - hq));
            const Vec3 v[3] = { a, b, c };
            float in = 1.0e9f;
            for (int k = 0; k < 3; ++k) {
                const Vec3 s = v[(k + 1) % 3] - v[k];
                in = std::min(in, dot(x - v[k], cross(n, s)) / (nl * std::max(length(s), 1.0e-6f)));
            }
            if (in <= 0.0f) continue;
            const float deep = std::min(in, std::min(length(x - p), length(x - q)));
            ++out.count;
            if (deep > out.deepest) { out.deepest = deep; out.at = x + T.origin; }
        }
    }
}
inline Pierced pierced(const SoftBody& a, const SoftBody& b) {
    Pierced r;
    pierceOne(a, b, false, r);
    pierceOne(b, a, false, r);
    return r;
}

// Two or more cars on a flat road, each a hybrid, sent off at a speed with
// their gears in neutral. Whatever stands about is added to `world` before go().
struct Pileup {
    StaticWorld world;
    PhysWorld   pw;
    std::vector<std::unique_ptr<CarHybrid>> cars;
    float t = 0.0f;

    Pileup() { world.setGround(0.0f); }
    ~Pileup() { cars.clear(); pw.shutdown(); }
    void go(int workers = 0) { world.build(); pw.init(&world, workers); }
    // yaw 0 faces +z; kmh along the way it faces.
    CarHybrid& add(CarKind kind, const Vec3& at, float yaw, float kmh) {
        cars.push_back(std::make_unique<CarHybrid>());
        CarHybrid& h = *cars.back();
        h.init(kind, pw);
        h.place(at, yaw);
        const Vec3 f = h.car.forward();
        h.car.setBodyState(h.car.position(), h.car.rotation(), f * (kmh / 3.6f), Vec3());
        return h;
    }
    void step() { pw.stepOnce(); t += pw.stepDt; }
};

// A node's place in the car, as its cabin floor stands (carFrame).
struct InCar {
    std::vector<Vec3> rest;
    void factory(const CarHybrid& h) {
        const Quat qi = conjugate(h.car.rotation());
        rest.resize((size_t)h.body.nodeCount());
        for (int i = 0; i < h.body.nodeCount(); ++i) rest[(size_t)i] = rotate(qi, h.body.pos(i) - h.car.position());
    }
    void now(const CarHybrid& h, std::vector<Vec3>& out) const {
        Quat q = h.car.rotation();
        carSpaceNodes(h.body, h.lat.cabin, rest, out, &q);
    }
};

} // namespace pm
