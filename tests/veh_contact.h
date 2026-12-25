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
#include <set>
#include <vector>
#include "phys_car.h"
#include "../src/phys/CarParts.h"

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

// A body's own parts through each other: places where an edge of one group has
// gone through a triangle of another, one of the two a panel, that it was not
// built through. `was`: those it was built through, filled when `learn`.
inline Pierced piercedSelf(const SoftBody& b, std::set<uint32_t>& was, bool learn) {
    Pierced r;
    for (size_t ti = 0; ti < b.tris.size(); ++ti) {
        const SoftTri& t = b.tris[ti];
        if (t.bits & TriGone) continue;
        const Vec3 v[3] = { b.x[t.a], b.x[t.b], b.x[t.c] };
        const Vec3 n = cross(v[1] - v[0], v[2] - v[0]);
        const float nl = length(n);
        if (nl < 1.0e-8f) continue;
        for (size_t ei = 0; ei < b.edges.size(); ++ei) {
            const SoftEdge& e = b.edges[ei];
            const int g = b.ngroup[e.a];
            if (g == t.group || !(b.panels[(size_t)g] || b.panels[(size_t)t.group]) || b.gone(e.a) || b.gone(e.b)) continue;
            if (e.a == t.a || e.a == t.b || e.a == t.c || e.b == t.a || e.b == t.b || e.b == t.c) continue;
            const Vec3 p = b.x[e.a], q = b.x[e.b];
            const float hp = dot(p - v[0], n) / nl, hq = dot(q - v[0], n) / nl;
            if (hp * hq >= 0.0f) continue;
            const Vec3 x = lerp(p, q, hp / (hp - hq));
            float in = std::min(std::fabs(hp), std::fabs(hq));
            for (int k = 0; k < 3; ++k) {
                const Vec3 s = v[(k + 1) % 3] - v[k];
                in = std::min(in, dot(x - v[k], cross(n, s)) / (nl * std::max(length(s), 1.0e-6f)));
            }
            if (in <= 0.0f) continue;
            const uint32_t key = ((uint32_t)ti << 16) | (uint32_t)ei;
            if (learn) was.insert(key);
            else if (!was.count(key)) { ++r.count; if (in > r.deepest) { r.deepest = in; r.at = x + b.origin; } }
        }
    }
    return r;
}

// A car already moving, its gear in neutral. yaw 0 faces +z; kmh along the way
// it faces.
inline std::unique_ptr<CarHybrid> rolling(PhysWorld& pw, CarKind kind, const Vec3& at, float yaw, float kmh) {
    auto h = std::make_unique<CarHybrid>();
    h->init(kind, pw);
    h->place(at, yaw);
    h->car.setBodyState(h->car.position(), h->car.rotation(), h->car.forward() * (kmh / 3.6f), Vec3());
    return h;
}

// From its place, how far its metal reaches: lo.z behind, hi.z ahead.
inline void reach(const char* name, Vec3& lo, Vec3& hi) {
    StaticWorld w;
    w.setGround(0.0f);
    w.build();
    PhysWorld pw;
    pw.init(&w, 0);
    CarHybrid h;
    h.init(vehicleDef(name), pw);
    h.place(Vec3(), 0.0f);
    lo = Vec3(1.0e9f); hi = Vec3(-1.0e9f);
    for (int i = 0; i < h.body.nodeCount(); ++i) { lo = minV(lo, h.body.pos(i)); hi = maxV(hi, h.body.pos(i)); }
    h.shutdown();
    pw.shutdown();
}

inline std::unique_ptr<CarHybrid> rolling(PhysWorld& pw, const VehicleDef& def, const Vec3& at, float yaw, float kmh) {
    auto h = std::make_unique<CarHybrid>();
    h->init(def, pw);
    h->place(at, yaw);
    h->car.setBodyState(h->car.position(), h->car.rotation(), h->car.forward() * (kmh / 3.6f), Vec3());
    return h;
}

// Two or more cars on a flat road. Whatever stands about is added to `world`
// before go().
struct Pileup {
    StaticWorld world;
    PhysWorld   pw;
    std::vector<std::unique_ptr<CarHybrid>> cars;
    std::vector<std::unique_ptr<CarParts>> parts;   // of each: a door without them has no flange to stop it
    float t = 0.0f;

    Pileup() { world.setGround(0.0f); }
    ~Pileup() { cars.clear(); parts.clear(); pw.shutdown(); }
    void go(int workers = 0) { world.build(); pw.init(&world, workers); }
    CarHybrid& add(CarKind kind, const Vec3& at, float yaw, float kmh) { return fit(rolling(pw, kind, at, yaw, kmh)); }
    CarHybrid& add(const char* name, const Vec3& at, float yaw, float kmh) { return fit(rolling(pw, vehicleDef(name), at, yaw, kmh)); }
    CarHybrid& fit(std::unique_ptr<CarHybrid> car) {
        cars.push_back(std::move(car));
        parts.push_back(std::make_unique<CarParts>());
        cars.back()->addSystem(parts.back().get());
        return *cars.back();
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

// A line of places on the skin along one height, and how far each has gone in:
// what a crash investigator does with a tape along a crushed bumper. The places
// are followed, not looked for again: a crushed nose also sags.
struct Outline {
    static constexpr int N = 121;
    float at[N];                       // where across the car it is now
    float in[N];                       // m in from where it was; -1: no skin there
};

// axis 0: seen from the side `sign` x; axis 2: from the front (1) or behind (-1).
inline Outline crush(const SoftBody& b, const std::vector<Vec3>& rest, const std::vector<Vec3>& now, int axis, float sign,
                     float y, float from, float to) {
    auto in = [&](const Vec3& p) { return sign * (axis == 0 ? p.x : p.z); };
    auto across = [&](const Vec3& p) { return axis == 0 ? p.z : p.x; };
    Outline o;
    for (int i = 0; i < Outline::N; ++i) {
        const float u = lerpf(from, to, (float)i / (float)(Outline::N - 1));
        float best = -1.0e9f;
        o.at[i] = u;
        o.in[i] = -1.0f;
        for (const SoftTri& t : b.tris) {
            if (t.bits & TriGone) continue;
            const Vec3 &p = rest[t.a], &q = rest[t.b], &r = rest[t.c];
            const float x0 = across(p), x1 = across(q), x2 = across(r), y0 = p.y, y1 = q.y, y2 = r.y;
            const float den = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
            if (std::fabs(den) < 1.0e-7f) continue;
            const float s = ((u - x0) * (y2 - y0) - (x2 - x0) * (y - y0)) / den;
            const float v = ((x1 - x0) * (y - y0) - (u - x0) * (y1 - y0)) / den;
            if (s < -1.0e-4f || v < -1.0e-4f || s + v > 1.0002f) continue;
            const Vec3 was = p * (1.0f - s - v) + q * s + r * v;
            if (in(was) <= best) continue;
            const Vec3 is = now[t.a] * (1.0f - s - v) + now[t.b] * s + now[t.c] * v;
            best = in(was);
            o.at[i] = across(is);
            o.in[i] = in(was) - in(is);
        }
    }
    return o;
}
inline int deepest(const Outline& o) {
    int top = 0;
    for (int i = 0; i < Outline::N; ++i) if (o.in[i] > o.in[top]) top = i;
    return top;
}
// How wide the dent is where it is half as deep as in its deepest place.
// `floor`: how far the metal round it went in, which is not the dent's.
inline float dentWidth(const Outline& o, float floor = 0.0f) {
    const int top = deepest(o);
    const float half = floor + 0.5f * (o.in[top] - floor);
    int a = top, b = top;
    while (a > 0 && o.in[a - 1] > half) --a;
    while (b < Outline::N - 1 && o.in[b + 1] > half) ++b;
    return o.at[b] - o.at[a];
}

} // namespace pm
