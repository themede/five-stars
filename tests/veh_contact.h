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

// A node's place in the car, as its cabin floor stands (carFrame): x to the
// right, y above the road it was standing on, z from its centre of mass.
struct InCar {
    std::vector<Vec3> rest;
    void factory(const CarHybrid& h) {
        const Quat qi = conjugate(h.car.rotation());
        rest.resize((size_t)h.body.nodeCount());
        for (int i = 0; i < h.body.nodeCount(); ++i) rest[(size_t)i] = rotate(qi, h.body.pos(i) - h.car.position()) + Vec3(0.0f, h.car.spec.cgHeight, 0.0f);
    }
    void now(const CarHybrid& h, std::vector<Vec3>& out) const {
        Quat q = h.car.rotation();
        carSpaceNodes(h.body, h.lat.cabin, rest, out, &q);
    }
};

// The outline of the skin as one looks at it along an axis, at one height: how
// far in each place across it has been pushed. How a crash investigator
// measures a crushed car, with a rod at bumper or sill height.
struct Outline {
    static constexpr int N = 121;
    float span = 1.2f;                 // across, either side of the middle, m
    float in[N];                       // m in from where it was; < 0: nothing there now
    float at(int i) const { return -span + 2.0f * span * (float)i / (float)(N - 1); }
};

// axis 0: seen from +x (`sign` 1) or -x; axis 2: from the front or from behind.
inline void silhouette(const SoftBody& b, const std::vector<Vec3>& x, int axis, float sign, float y, float mid, float span, float* out) {
    auto in = [&](const Vec3& p) { return axis == 0 ? p.x : p.z; };
    auto across = [&](const Vec3& p) { return axis == 0 ? p.z : p.x; };
    for (int i = 0; i < Outline::N; ++i) {
        const float u = mid - span + 2.0f * span * (float)i / (float)(Outline::N - 1);
        float best = -1.0e9f;
        for (const SoftTri& t : b.tris) {
            if (t.bits & TriGone) continue;
            const Vec3 &p = x[t.a], &q = x[t.b], &r = x[t.c];
            const float x0 = across(p), x1 = across(q), x2 = across(r), y0 = p.y, y1 = q.y, y2 = r.y;
            const float den = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
            if (std::fabs(den) < 1.0e-7f) continue;
            const float s = ((u - x0) * (y2 - y0) - (x2 - x0) * (y - y0)) / den;
            const float v = ((x1 - x0) * (y - y0) - (u - x0) * (y1 - y0)) / den;
            if (s < -1.0e-4f || v < -1.0e-4f || s + v > 1.0002f) continue;
            best = std::max(best, sign * (in(p) + (in(q) - in(p)) * s + (in(r) - in(p)) * v));
        }
        out[i] = best;
    }
}
inline Outline crush(const SoftBody& b, const std::vector<Vec3>& rest, const std::vector<Vec3>& now, int axis, float sign,
                     float y, float mid, float span) {
    Outline o;
    o.span = span;
    float was[Outline::N], is[Outline::N];
    silhouette(b, rest, axis, sign, y, mid, span, was);
    silhouette(b, now, axis, sign, y, mid, span, is);
    for (int i = 0; i < Outline::N; ++i) o.in[i] = was[i] < -1.0e8f || is[i] < -1.0e8f ? -1.0f : was[i] - is[i];
    return o;
}
// The deepest place, and how wide the dent is where it is half as deep.
inline float deepest(const Outline& o, float* where = nullptr) {
    float d = 0.0f;
    for (int i = 0; i < Outline::N; ++i) if (o.in[i] > d) { d = o.in[i]; if (where) *where = o.at(i); }
    return d;
}
inline float halfWidth(const Outline& o) {
    int top = 0;
    for (int i = 0; i < Outline::N; ++i) if (o.in[i] > o.in[top]) top = i;
    int a = top, b = top;
    while (a > 0 && o.in[a - 1] > 0.5f * o.in[top]) --a;
    while (b < Outline::N - 1 && o.in[b + 1] > 0.5f * o.in[top]) ++b;
    return o.at(b) - o.at(a);
}

} // namespace pm
