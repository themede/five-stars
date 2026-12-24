// =============================================================================
//  phys_solid_query.cpp - lines, sweeps and volumes (Query.h).
//
//    * a line against every kind of shape, against the same line walked along
//      a hair at a time by the distance to the shape;
//    * a street with 500 bodies in it: lines, balls, capsules and boxes swept,
//      volumes, against asking every single thing in turn;
//    * a swept shape stops touching, not inside, and could not have gone on;
//    * layers, a body and a group left out, a start inside;
//    * no crack between the triangles of a mesh, a kilometre out;
//    * the ground as a height field;
//    * no memory, several threads at once, and what it costs.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_query.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp src\phys\Query.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_query.exe
// =============================================================================
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <new>
#include <thread>
#include "phys_solid_kit.h"
#include "../src/phys/Query.h"

static std::atomic<long> g_news{ 0 };
void* operator new(size_t n) {
    ++g_news;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

using namespace pm;
using namespace solidkit;

// ------------------------------------------------------- one line, one shape --
static void testLine() {
    std::printf("[a line against each shape, 20000 each]\n");
    Rng r(3);
    static const char* names[] = { "ball", "capsule", "box", "hull", "triangle", "thick triangle" };
    std::vector<Hull> hulls(12);
    for (Hull& h : hulls) {
        std::vector<Vec3> p;
        for (int i = 0; i < 14; ++i) p.push_back(r.in(1.0f) * Vec3(0.5f, 0.3f, 0.4f));
        buildHull(p.data(), (int)p.size(), h);
    }
    for (int kind = 0; kind < 6; ++kind) {
        int wrong = 0, hits = 0, crooked = 0;
        double worst = 0.0;
        for (int k = 0; k < 20000; ++k) {
            ConvexShape s;
            const Vec3 at = r.in(0.5f);
            if (kind < 2) {
                const Vec3 a = kind ? r.in(0.4f) : Vec3();
                s = PhysQuery::capsule(at - a, at + a, r.range(0.02f, 0.3f));
            } else if (kind == 2) {
                s = PhysQuery::box(Vec3(r.range(0.02f, 0.5f), r.range(0.02f, 0.5f), r.range(0.02f, 0.5f)), r.turn());
                s.box.c = at;
            } else if (kind == 3) {
                s.kind = ConvexShape::Hull;
                s.hull = hullPose(hulls[(size_t)(k % 12)], at, r.turn());
            } else {
                s.kind = ConvexShape::Tri;
                for (Vec3& v : s.t) v = at + r.in(0.5f);
                s.r = kind == 5 ? 0.02f : 0.0f;
            }
            const Vec3 from = r.in(1.0f) * 2.0f, way = (at + r.in(0.6f) - from) * r.range(0.5f, 3.0f);
            float t = -1.0f;
            Vec3 n;
            bool in = false;
            const bool hit = castRay(s, from, way, t, n, in);
            // Walked: never farther than the distance there is.
            ConvexShape p = PhysQuery::ball(0.0f);
            Vec3 pa, pb, dn;
            const float len = length(way);
            double go = 0.0;
            bool met = false;
            const Vec3 nT = kind == 4 ? normalizeSafe(cross(s.t[1] - s.t[0], s.t[2] - s.t[0]), Vec3(0, 1, 0)) : Vec3();
            for (int i = 0; i < 4000 && go <= len; ++i) {
                p.a0 = p.a1 = from + way * (float)(go / len);
                const float d = distanceBetween(p, s, pa, pb, dn);
                if (d < 2.0e-5f) { met = true; break; }
                go += d;
            }
            if (kind == 4 && dot(nT, way) >= 0.0f) met = false;         // from behind
            hits += hit;
            if (hit != met) {
                // Within a hair of missing either way is no mistake.
                const float hair = kind == 5 ? 3.0e-4f : 1.0e-4f;
                float t2;
                Vec3 n2;
                bool in2;
                bool edge = false;
                for (int j = 0; j < 6 && !edge; ++j) {
                    const Vec3 off = r.in(1.0f) * hair;
                    edge = castRay(s, from + off, way, t2, n2, in2) != hit;
                }
                wrong += !edge;
            } else if (hit) {
                // On the skin, no sooner than it can be there, going in.
                p.a0 = p.a1 = from + way * t;
                // (a thick one is stopped at a tenth of a millimetre short of
                // its skin, which along a line that grazes it is more)
                worst = std::max(worst, std::max((double)distanceBetween(p, s, pa, pb, dn), kind == 5 ? 0.0 : go - t * len));
                if (in) continue;
                crooked += dot(n, way) > 0.0f;
                p.a0 = p.a1 = from + way * t + n * 0.001f;
                const float d = distanceBetween(p, s, pa, pb, dn);
                crooked += std::fabs(d - 0.001f) > (kind == 5 ? 1.5e-4f : 5.0e-5f);     // a rounded rim is found to a tenth of a millimetre
            }
        }
        char what[96];
        std::snprintf(what, sizeof what, "%s (hit by %d): told otherwise", names[kind], hits);
        check(wrong == 0 && hits > 400, what, wrong);
        check(worst < (kind == 5 ? 1.2e-4 : 3.0e-5), "   place off, m", worst);
        check(crooked == 0, "   normals that do not lead straight out", crooked);
    }
}

// ----------------------------------------------------------------- a street --
struct Street {
    StaticWorld w;
    World pw;
    PhysQuery q;
    Vec3 o;
    static float hills(void*, float x, float z) { return 20.0f + 0.3f * std::sin(x * 0.2f) * std::cos(z * 0.17f); }
    Street(const Vec3& at, int bodies, uint32_t seed) : pw(w), o(at) {
        Rng r(seed);
        if (at.y == 0.0f) w.setGround(0.0f);
        else w.setGroundFn(hills, nullptr);
        for (int i = 0; i < 400; ++i) {
            const Vec3 c = o + Vec3(r.range(-90, 90), r.range(0, 12), r.range(-90, 90));
            const Vec3 h(r.range(0.1f, 3), r.range(0.1f, 4), r.range(0.1f, 3));
            const uint8_t m = (uint8_t)(1 + i % 5);
            if (i % 4 == 0) w.addBox(c, h, m);
            else if (i % 4 == 1) w.addOBox(c, h, r.turn(), m);
            else if (i % 4 == 2) w.addCapsule(c, c + Vec3(0, 5, 0), 0.1f, m);
            else for (int k = 0; k < 6; ++k) { const Vec3 a = c + r.in(2.0f); w.addTri(a, a + r.in(2.0f), a + r.in(2.0f), 0.0f, m); }
        }
        w.build();
        for (int i = 0; i < bodies; ++i) {
            RigidBody b = thing(i % kKinds, Vec3());
            b.x = o + Vec3(r.range(-60, 60), r.range(0, 8), r.range(-60, 60));
            b.q = r.turn();
            b.layer = 1u << (i % 3);
            pw.rigids().addBody(b);
        }
        q.refresh(w, pw.rigids());
    }
};

// Everything there is, one after another.
static bool slow(const Street& s, const ConvexShape* shape, const Vec3& from, const Vec3& way, const QueryFilter& f, QueryHit& best) {
    best = QueryHit();
    best.t = 2.0f;
    auto one = [&](const ConvexShape& B, QueryHit& h) {
        if (!shape) return castRay(B, Vec3(), way, h.t, h.normal, h.inside);
        return sweep(*shape, B, way, h.t, h.normal, h.point);
    };
    ConvexShape B;
    for (int i = 0; i < s.w.count(); ++i) {
        s.w.shapeAt(i, from, B);
        QueryHit h;
        if (one(B, h) && h.t < best.t) { best = h; best.shape = i; }
    }
    const RigidSet& rs = const_cast<Street&>(s).pw.rigids();
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (!(b.layer & f.layers)) continue;
        for (int k = 0; k < rigidShapeCount(b); ++k) {
            rigidShapeAt(b, k, from, B);
            QueryHit h;
            if (one(B, h) && h.t < best.t) { best = h; best.body = i; best.shape = -2; }
        }
    }
    return best.t <= 1.0f;
}

static ConvexShape probe(Rng& r, int k) {
    if (k % 3 == 0) return PhysQuery::ball(r.range(0.05f, 0.5f));
    if (k % 3 == 1) { const Vec3 a(0, r.range(0.2f, 0.7f), 0); return PhysQuery::capsule(-a, a, r.range(0.1f, 0.3f)); }
    return PhysQuery::box(Vec3(r.range(0.05f, 0.5f), r.range(0.05f, 0.9f), r.range(0.05f, 0.5f)), r.turn());
}

static void testStreet(const Vec3& o) {
    std::printf("[a street with 500 bodies, %.0f m out: against asking everything]\n", length(o));
    Street s(o, 500, 9);
    Rng r(17);
    QueryFilter f;
    f.ground = false;
    f.layers = 3;
    int wrong = 0, hits = 0, bodies = 0;
    double off = 0.0;
    for (int k = 0; k < 6000; ++k) {
        const Vec3 from = o + Vec3(r.range(-80, 80), r.range(0, 10), r.range(-80, 80));
        const Vec3 to = k % 2 ? o + Vec3(r.range(-80, 80), r.range(0, 10), r.range(-80, 80)) : from + r.in(1.0f) * 200.0f;
        QueryHit a, b;
        const bool x = s.q.ray(from, to, f, a), y = slow(s, nullptr, from, to - from, f, b);
        hits += y;
        if (x != y) { ++wrong; continue; }
        if (!x) continue;
        bodies += a.body >= 0;
        off = std::max(off, (double)std::fabs(a.t - b.t) * length(to - from));
        wrong += length(from + (to - from) * a.t - a.point) > 0.001f;
        SurfaceHit g;
        if (a.body < 0 && s.w.raycast(from, to, g) && (g.shape == a.shape) && length(g.point - a.point) > 1.0e-3f) ++wrong;
    }
    std::printf("        6000 lines, %d hit something, %d of them a body\n", hits, bodies);
    check(wrong == 0, "lines told otherwise", wrong);
    check(off < 1.0e-4, "   place off, m", off);
    wrong = hits = 0;
    int stuck = 0, early = 0;
    off = 0.0;
    for (int k = 0; k < 3000; ++k) {
        const ConvexShape p = probe(r, k);
        const Vec3 from = o + Vec3(r.range(-60, 60), r.range(1, 8), r.range(-60, 60)), way = r.in(1.0f) * 12.0f;
        QueryHit a, b;
        const bool x = s.q.sweep(p, from, way, f, a), y = slow(s, &p, from, way, f, b);
        hits += y;
        if (x != y) { ++wrong; continue; }
        if (!x || (a.t == 0.0f && b.t == 0.0f)) continue;
        // (a shape met along itself may be told a tenth of a millimetre sooner or later)
        off = std::max(off, (double)std::fabs(a.t - b.t) * length(way) * std::max(0.05f, std::fabs(dot(a.normal, normalize(way)))));
        // There it is clear of everything, and two millimetres in it is not.
        QueryHit any[8];
        QueryFilter g = f;
        const Vec3 in = -a.normal * 0.002f;
        const int n = s.q.overlap(p, from + way * a.t - in, g, any, 8);
        for (int i = 0; i < n; ++i) if (any[i].depth > 0.001f && any[i].body == a.body && any[i].shape == a.shape) {
                ++stuck;
                std::printf("        %d: kind %d, body %d (%d) shape %d by %.4f, t %.4f inside %d, n %.2f %.2f %.2f, then %.2f %.2f %.2f\n", k, k % 3, a.body, a.body % kKinds, a.shape, any[i].depth, a.t, (int)a.inside, a.normal.x, a.normal.y, a.normal.z, any[i].normal.x, any[i].normal.y, any[i].normal.z);
            }
        early += s.q.overlap(p, from + way * a.t + in, g, any, 8) == 0;
    }
    std::printf("        3000 shapes swept, %d met something\n", hits);
    check(wrong == 0, "sweeps told otherwise", wrong);
    check(off < 5.0e-4, "   place off, m", off);
    check(stuck == 0, "   stopped inside what it met", stuck);
    check(early == 0, "   stopped with room to go on", early);
    // Volumes.
    wrong = 0;
    int found = 0;
    for (int k = 0; k < 1500; ++k) {
        ConvexShape p = probe(r, k);
        if (k % 5 == 0) p = PhysQuery::ball(r.range(2.0f, 8.0f));
        const Vec3 at = o + Vec3(r.range(-60, 60), r.range(0, 8), r.range(-60, 60));
        std::vector<QueryHit> h(600);
        const int n = s.q.overlap(p, at, f, h.data(), 600);
        found += n;
        std::vector<char> in((size_t)s.w.count() + 500, 0);
        for (int i = 0; i < n; ++i) {
            char& c = in[(size_t)(h[(size_t)i].body >= 0 ? s.w.count() + h[(size_t)i].body : h[(size_t)i].shape)];
            wrong += c++ != 0;                                          // told twice
        }
        ConvexShape B;
        Vec3 pa, pb, nn;
        auto judge = [&](int id, float d) {
            const bool bad = in[(size_t)id] ? d > 1.0e-4f : d <= 0.0f;
            wrong += bad;
            if (bad) std::printf("        %d: kind %d r %.3f, thing %d of %d (%d), told %d, apart %.6f\n", k, p.kind, p.r, id, s.w.count(), id < s.w.count() ? (int)s.w.shape(id).kind : 9, (int)in[(size_t)id], d);
        };
        for (int i = 0; i < s.w.count(); ++i) { s.w.shapeAt(i, at, B); judge(i, distanceBetween(p, B, pa, pb, nn)); }
        for (int i = 0; i < 500; ++i) {
            const RigidBody& b = s.pw.rigids().body(i);
            float d = 1e30f;
            for (int j = 0; j < rigidShapeCount(b); ++j) { rigidShapeAt(b, j, at, B); d = std::min(d, distanceBetween(p, B, pa, pb, nn)); }
            if (b.layer & f.layers) judge(s.w.count() + i, d);
            else wrong += in[(size_t)(s.w.count() + i)];
        }
    }
    std::printf("        1500 volumes, %d things in them\n", found);
    check(wrong == 0, "things in a volume told otherwise", wrong);
}

static void testFilters() {
    std::printf("[what is left out]\n");
    StaticWorld w;
    w.setGround(0.0f);
    w.addBox(Vec3(0, 1, 10), Vec3(5, 1, 0.1f), (uint8_t)PhysMat::Brick, 77);
    w.build();
    World pw(w);
    RigidSet& rs = pw.rigids();
    int id[4];
    for (int i = 0; i < 4; ++i) {
        RigidBody b = thing(i == 2 ? kStool : kBox, Vec3(0, 1, 2.0f + 2.0f * (float)i));
        if (i == 2) b.placeModel(Vec3(0, 0.57f, 6.0f), Quat::identity());
        b.layer = i == 0 ? 4u : 1u;
        b.material = i == 1 ? (uint8_t)PhysMat::Steel : (uint8_t)0;
        b.group = -1;
        id[i] = rs.addBody(b);
    }
    PhysQuery q;
    q.refresh(w, rs);
    QueryFilter f;
    QueryHit h, all[8];
    const Vec3 a(0, 1, 0), b(0, 1, 20);
    bool ok;                                        // (asked first, then told)
    ok = q.ray(a, b, f, h) && h.body == id[0] && std::fabs(h.point.z - 1.85f) < 1e-4f && std::fabs(h.normal.z + 1.0f) < 1e-5f;
    check(ok, "the first in the row, at", h.point.z);
    f.layers = 1;
    ok = q.ray(a, b, f, h) && h.body == id[1] && h.material == (uint8_t)PhysMat::Steel;
    check(ok, "without its layer the second, of steel", h.body);
    f.ignoreBody = id[1];
    ok = q.ray(a, b, f, h) && h.body == id[2];
    check(ok, "... and without that the stool", h.body);
    f.ignoreBody = -1;
    f.ignoreGroup = rs.body(id[1]).group;
    ok = q.ray(a, b, f, h) && h.body == id[2];
    check(ok, "a group left out as well", h.body);
    f.bodies = false;
    ok = q.ray(a, b, f, h) && h.body == -1 && w.shape(h.shape).user == 77 && h.material == (uint8_t)PhysMat::Brick;
    check(ok, "no bodies: the wall, of brick", h.shape);
    f.statics = false;
    ok = !q.ray(a, b, f, h);
    check(ok, "no wall either: nothing", 0);
    ok = q.ray(Vec3(0, 1, 0), Vec3(0, -1, 0), f, h) && h.shape == -1 && std::fabs(h.point.y) < 1e-5f;
    check(ok, "down: the ground", h.shape);
    f = QueryFilter();
    const int n = q.rayAll(a, b, f, all, 8);
    bool order = n == 5;
    for (int i = 1; i < n; ++i) order &= all[i].t >= all[i - 1].t;
    check(order && all[4].body == -1, "all of them on the way, in order", n);
    ok = q.rayAll(a, b, f, all, 2) == 2 && all[0].body == id[0] && all[1].body == id[1];
    check(ok, "the nearest two", 2);
    ok = q.ray(Vec3(0, 1, 4), b, f, h) && h.body == id[1] && h.inside && h.t == 0.0f;
    check(ok, "from inside the second: that, at once", h.body);
    // A person's capsule walks along the floor it stands on up to the wall.
    f.bodies = false;
    const ConvexShape man = PhysQuery::capsule(Vec3(0, -0.6f, 0), Vec3(0, 0.6f, 0), 0.3f);
    ok = q.sweep(man, Vec3(0, 0.9f, 0), Vec3(0, 0, 20), f, h) && h.shape >= 0 && std::fabs(h.t * 20.0f - 9.6f) < 2e-4f;
    check(ok, "a standing capsule slides on the floor to the wall, m", h.t * 20.0f);
    ok = q.sweep(man, Vec3(0, 3.0f, 0), Vec3(0, -5, 0), f, h) && h.shape == -1 && std::fabs(h.t * 5.0f - 2.1f) < 2e-4f;
    check(ok, "falls to the floor, m", h.t * 5.0f);
    ok = q.sweep(man, Vec3(0, 0.7f, 0), Vec3(0, 0, 1), f, h) && h.inside;
    check(ok, "one in the floor is told so", h.t);
}

static void testCracks() {
    std::printf("[a mesh has no cracks, 1.4 km out]\n");
    StaticWorld w;
    w.setNoGround();
    const Vec3 o(1000, 20, 1000);
    Rng r(2);
    std::vector<Vec3> v(41 * 41);
    for (int i = 0; i <= 40; ++i)
        for (int j = 0; j <= 40; ++j) v[(size_t)(i * 41 + j)] = o + Vec3((float)i * 0.37f + r.range(-0.1f, 0.1f), r.range(-0.06f, 0.06f), (float)j * 0.41f + r.range(-0.1f, 0.1f));
    for (int i = 0; i < 40; ++i)
        for (int j = 0; j < 40; ++j) {
            const Vec3 &a = v[(size_t)(i * 41 + j)], &b = v[(size_t)(i * 41 + j + 1)], &c = v[(size_t)((i + 1) * 41 + j + 1)], &d = v[(size_t)((i + 1) * 41 + j)];
            w.addTri(a, b, c);
            w.addTri(a, c, d);
        }
    w.build();
    int through = 0, back = 0;
    SurfaceHit h;
    for (int k = 0; k < 200000; ++k) {
        // At a corner, at a point of an edge, anywhere.
        const int i = 1 + (int)(r.next() * 38.0f), j = 1 + (int)(r.next() * 38.0f);
        const Vec3 &a = v[(size_t)(i * 41 + j)], &c = v[(size_t)((i + 1) * 41 + j + 1)];
        const Vec3 aim = k % 3 == 0 ? a : (k % 3 == 1 ? lerp(a, c, r.next()) : lerp(a, c, r.next()) + Vec3(r.range(-0.1f, 0.1f), 0, 0));
        const Vec3 from = aim + Vec3(r.range(-2, 2), r.range(3, 30), r.range(-2, 2));
        through += !w.raycast(from, from + (aim - from) * 1.5f, h);
        back += w.raycast(from + (aim - from) * 1.5f, from, h);
    }
    check(through == 0, "lines through it, of 200000 aimed at corners and edges", through);
    check(back == 0, "stopped by its back", back);
}

static void testHills() {
    std::printf("[the ground as a height field]\n");
    Street s(Vec3(800, 20, 600), 0, 4);
    Rng r(6);
    QueryFilter f;
    f.statics = f.bodies = false;
    int wrong = 0, hits = 0;
    double off = 0.0;
    for (int k = 0; k < 4000; ++k) {
        const Vec3 from = s.o + Vec3(r.range(-60, 60), r.range(0.4f, 6), r.range(-60, 60));
        const Vec3 way = Vec3(r.range(-60, 60), r.range(-8, 1), r.range(-60, 60));
        QueryHit h;
        const bool x = s.q.ray(from, from + way, f, h);
        double at = -1.0;
        const int steps = (int)(length(way) / 0.01f);
        for (int i = 0; i <= steps; ++i) {
            const Vec3 p = from + way * ((float)i / (float)steps);
            if (p.y < s.hills(nullptr, p.x, p.z)) { at = (double)i / steps; break; }
        }
        hits += x;
        // (a crest it only brushes may be missed)
        if (x != (at >= 0.0)) { wrong += at >= 0.0 || h.t <= 1.0f; continue; }
        if (x) off = std::max(off, std::fabs(h.t - at) * length(way) - 0.011);
    }
    std::printf("        4000 lines, %d hit\n", hits);
    check(wrong <= 4, "told otherwise, of 4000", wrong);
    check(off < 0.05, "place off, m", off);
    int in = 0, high = 0;
    for (int k = 0; k < 2000; ++k) {
        const ConvexShape p = probe(r, k);
        const Vec3 from = s.o + Vec3(r.range(-60, 60), 4, r.range(-60, 60));
        QueryHit h, any[2];
        if (!s.q.sweep(p, from, Vec3(r.range(-3, 3), -8, r.range(-3, 3)), f, h)) { ++wrong; continue; }
        const Vec3 at = h.point + h.normal * 0.002f;
        in += at.y < s.hills(nullptr, at.x, at.z);
        high += h.point.y > s.hills(nullptr, h.point.x, h.point.z) + 0.01f;
        (void)any;
    }
    check(in + high == 0, "shapes dropped on it that stopped in it or above it", in + high);
}

static void testCostAndMemory() {
    std::printf("[memory, threads, cost]\n");
    Street s(Vec3(), 500, 9);
    // What one frame of a fight might ask.
    struct Work { std::vector<Vec3> a, b; std::vector<ConvexShape> p; std::vector<QueryHit> out; } wk;
    Rng r(5);
    for (int i = 0; i < 400; ++i) {
        wk.a.push_back(Vec3(r.range(-50, 50), r.range(0.5f, 3), r.range(-50, 50)));
        wk.b.push_back(r.in(1.0f) * (i < 300 ? Vec3(100, 4, 100) : Vec3(3, 1, 3)));
        wk.p.push_back(probe(r, i));
    }
    wk.out.resize(400);
    std::vector<QueryHit> first(400);
    QueryFilter f;
    auto rays = [&](std::vector<QueryHit>& out) { for (int i = 0; i < 300; ++i) { out[(size_t)i] = QueryHit(); s.q.ray(wk.a[(size_t)i], wk.a[(size_t)i] + wk.b[(size_t)i], f, out[(size_t)i]); } };
    auto sweeps = [&](std::vector<QueryHit>& out) { for (int i = 300; i < 400; ++i) { out[(size_t)i] = QueryHit(); s.q.sweep(wk.p[(size_t)i], wk.a[(size_t)i], wk.b[(size_t)i], f, out[(size_t)i]); } };
    QueryHit many[256];
    auto volumes = [&]() { int n = 0; const ConvexShape big = PhysQuery::ball(6.0f); for (int i = 0; i < 10; ++i) n += s.q.overlap(big, wk.a[(size_t)i], f, many, 256); return n; };
    rays(first);
    sweeps(first);
    const long before = g_news;
    s.q.refresh(s.w, s.pw.rigids());
    rays(wk.out);
    sweeps(wk.out);
    volumes();
    check(g_news == before, "allocations by a refresh and 410 questions", (double)(g_news - before));
    std::vector<std::vector<QueryHit>> each(4, std::vector<QueryHit>(400));
    std::vector<std::thread> t;
    for (int k = 0; k < 4; ++k) t.emplace_back([&, k] { for (int rep = 0; rep < 20; ++rep) { rays(each[(size_t)k]); sweeps(each[(size_t)k]); } });
    for (std::thread& x : t) x.join();
    int differ = 0;
    for (const auto& e : each)
        for (size_t i = 0; i < 400; ++i) differ += e[i].t != first[i].t || e[i].body != first[i].body || e[i].shape != first[i].shape;
    check(differ == 0, "answers to four threads that differ", differ);
    double best[4] = { 1e9, 1e9, 1e9, 1e9 };
    int in = 0;
    for (int rep = 0; rep < 40; ++rep) {
        auto time = [&](int k, auto fn) {
            const auto t0 = std::chrono::steady_clock::now();
            fn();
            best[k] = std::min(best[k], std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
        };
        time(0, [&] { s.q.refresh(s.w, s.pw.rigids()); });
        time(1, [&] { rays(wk.out); });
        time(2, [&] { sweeps(wk.out); });
        time(3, [&] { in = volumes(); });
    }
    std::printf("        refresh of 500 bodies %.3f ms, 300 lines of 80 m %.3f ms, 100 sweeps of 2 m %.3f ms, 10 volumes of 6 m (%d things) %.3f ms\n", best[0], best[1], best[2], in, best[3]);
    // Hundreds a frame must not be felt: a thirtieth of a 60 Hz frame for all of it.
    check(best[0] + best[1] + best[2] + best[3] < 0.55, "all of it, ms", best[0] + best[1] + best[2] + best[3]);
}

int main(int argc, char** argv) {
    const int only = argc > 1 ? std::atoi(argv[1]) : 0;
    if (!only || only == 1) testLine();
    if (!only || only == 2) testStreet(Vec3());
    if (!only || only == 3) testStreet(Vec3(800, 20, 600));
    if (!only || only == 4) testFilters();
    if (!only || only == 5) testCracks();
    if (!only || only == 6) testHills();
    if (!only || only == 7) testCostAndMemory();
    return finish();
}
