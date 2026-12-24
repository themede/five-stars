// =============================================================================
//  phys_solid_hull.cpp - are hulls and bodies of several pieces what they say?
//
//  The geometry and the mass of them, against formulas from a handbook:
//
//    * a box, a brick given with points inside it and on its faces, a
//      cylinder, a tetrahedron and a cone: faces, corners, volume, centre and
//      moments of inertia;
//    * two hundred random clouds: every point inside its hull, Euler's
//      formula, every edge between two faces, the same volume whichever way
//      the points are listed and however far from the origin they are;
//    * points with no volume are refused; a cloud of a thousand points comes
//      down to 32 corners and keeps most of its volume;
//    * a table, an L-shaped bracket and a hammer (a steel head on a wooden
//      handle) made with makeBody(): mass, centre and inertia by the parallel
//      axis theorem, the model axes where they were put;
//    * what a hull costs to build.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_hull.cpp
//       src\phys\Static.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\Hull.cpp
//       src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_hull.exe
// =============================================================================
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>
#include "../src/phys/Hull.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-66s %.6g\n", what, got);
}

struct Rng {
    uint32_t s = 0x1F123BB5u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s & 0xFFFFFF) / (float)0x1000000; }
    float range(float a, float b) { return a + (b - a) * next(); }
};

// Worst of: a point of the cloud outside, a face not flat, a face turned in.
static float worstOutside(const Hull& h, const std::vector<Vec3>& pts) {
    float w = -1e30f;
    for (const Vec3& p : pts)
        for (const Hull::Face& f : h.faces) w = std::max(w, dot(f.n, p - h.com) - f.d);
    return w;
}
static bool wellFormed(const Hull& h) {
    if ((int)h.verts.size() - (int)h.edges.size() + (int)h.faces.size() != 2) return false;
    size_t corners = 0;
    for (const Hull::Face& f : h.faces) {
        corners += f.count;
        const Vec3 &a = h.verts[h.loop[f.first]], &b = h.verts[h.loop[f.first + 1u]], &c = h.verts[h.loop[f.first + 2u]];
        if (dot(cross(b - a, c - a), f.n) <= 0.0f || f.d <= 0.0f) return false;
    }
    return corners == 2 * h.edges.size();
}
static float worstMoment(const float cov[6], float xx, float yy, float zz) {
    const float s = xx + yy + zz;
    return std::max(std::max(std::fabs(cov[0] - xx), std::max(std::fabs(cov[1] - yy), std::fabs(cov[2] - zz))),
                    std::max(std::fabs(cov[3]), std::max(std::fabs(cov[4]), std::fabs(cov[5])))) / s;
}

static void testSolids() {
    std::printf("[solids from a handbook]\n");
    Hull h;
    std::vector<Vec3> p;
    const Vec3 half(0.12f, 0.0325f, 0.06f), at(3.0f, 1.0f, -2.0f);           // a brick
    for (int k = 0; k < 8; ++k)
        p.push_back(at + Vec3((k & 1) ? half.x : -half.x, (k & 2) ? half.y : -half.y, (k & 4) ? half.z : -half.z));
    bool ok = buildHull(p.data(), 8, h);
    check(ok && h.faces.size() == 6 && h.edges.size() == 12 && h.verts.size() == 8 && wellFormed(h), "a brick has 6 faces, 12 edges, 8 corners: faces", (double)h.faces.size());
    check(std::fabs(h.volume / (8 * half.x * half.y * half.z) - 1.0f) < 1e-4f, "its volume / by hand", h.volume / (8 * half.x * half.y * half.z));
    check(length(h.com - at) < 1e-6f, "its centre off the middle, m", length(h.com - at));
    check(worstMoment(h.cov, half.x * half.x / 3, half.y * half.y / 3, half.z * half.z / 3) < 1e-4f, "its second moments, worst share off",
          worstMoment(h.cov, half.x * half.x / 3, half.y * half.y / 3, half.z * half.z / 3));
    check(std::fabs(h.thin - half.y) < 1e-6f, "half its smallest width, m", h.thin);
    // points inside, on the faces and on the edges change nothing
    Rng r;
    for (int k = 0; k < 200; ++k) {
        Vec3 q(r.range(-1, 1), r.range(-1, 1), r.range(-1, 1));
        if (k % 4 == 1) q.y = 1.0f;
        if (k % 4 == 2) { q.x = -1.0f; q.z = 1.0f; }
        p.push_back(at + q * half);
    }
    ok = buildHull(p.data(), (int)p.size(), h);
    check(ok && h.faces.size() == 6 && h.verts.size() == 8 && wellFormed(h), "with 200 points in it and on its faces: corners", (double)h.verts.size());

    p.clear();                                                               // a cylinder of 16 sides
    const float R = 0.3f, H = 0.45f;
    for (int k = 0; k < 16; ++k)
        for (int e = -1; e <= 1; e += 2)
            p.push_back(Vec3(R * std::cos(TWO_PI * k / 16.0f), H * e, R * std::sin(TWO_PI * k / 16.0f)));
    ok = buildHull(p.data(), (int)p.size(), h);
    const float area = 8.0f * R * R * std::sin(TWO_PI / 16.0f);
    check(ok && h.faces.size() == 18 && h.verts.size() == 32 && wellFormed(h), "a 16-sided drum: faces", (double)h.faces.size());
    check(std::fabs(h.volume / (area * 2 * H) - 1.0f) < 1e-4f, "its volume / by hand", h.volume / (area * 2 * H));
    // regular n-gon of circumradius R: second moment about a diameter / area = R^2 (2 + cos(2 pi / n)) / 12
    const float xx = R * R * (2.0f + std::cos(TWO_PI / 16.0f)) / 12.0f;
    check(worstMoment(h.cov, xx, H * H / 3, xx) < 1e-4f, "its second moments, worst share off", worstMoment(h.cov, xx, H * H / 3, xx));

    const Vec3 tet[4] = { Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1) };
    ok = buildHull(tet, 4, h);
    check(ok && h.faces.size() == 4 && wellFormed(h) && std::fabs(h.volume - 1.0f / 6.0f) < 1e-6f, "a tetrahedron, volume 1/6", h.volume);
    check(length(h.com - Vec3(0.25f)) < 1e-6f, "its centre off (1/4, 1/4, 1/4), m", length(h.com - Vec3(0.25f)));

    const Vec3 flat[5] = { Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(1, 0, 1), Vec3(0, 0, 1), Vec3(0.4f, 1e-6f, 0.6f) };
    int refused = 0;
    refused += !buildHull(flat, 5, h);
    refused += !buildHull(flat, 3, h);
    refused += !makeHull({});
    check(refused == 3, "no volume, three points and none at all are refused", refused);
    const Vec3 pane[8] = { Vec3(0, 0, 0), Vec3(1.2f, 0, 0), Vec3(1.2f, 0, 0.8f), Vec3(0, 0, 0.8f),
                           Vec3(0, 0.004f, 0), Vec3(1.2f, 0.004f, 0), Vec3(1.2f, 0.004f, 0.8f), Vec3(0, 0.004f, 0.8f) };
    ok = buildHull(pane, 8, h);
    check(ok && h.faces.size() == 6 && std::fabs(h.thin - 0.002f) < 1e-6f, "a 4 mm pane is a solid all the same: half thickness, m", h.thin);
}

static void testClouds() {
    std::printf("[two hundred random clouds]\n");
    Rng r;
    int built = 0, whole = 0;
    float outside = -1e30f, volOff = 0.0f, farOff = 0.0f;
    for (int c = 0; c < 200; ++c) {
        const int n = 5 + (int)(r.next() * 26.0f);
        const Vec3 half(r.range(0.01f, 0.5f), r.range(0.01f, 0.5f), r.range(0.01f, 0.5f));
        const bool grid = c % 3 == 0;                    // corners on a grid: coplanar, collinear, repeated
        std::vector<Vec3> p;
        for (int k = 0; k < n; ++k) {
            Vec3 q(r.range(-1, 1), r.range(-1, 1), r.range(-1, 1));
            if (grid) q = Vec3(std::floor(q.x * 2.0f) * 0.5f, std::floor(q.y * 2.0f) * 0.5f, std::floor(q.z * 2.0f) * 0.5f);
            p.push_back(q * half);
        }
        Hull h;
        if (!buildHull(p.data(), n, h)) { std::printf("        cloud %d not built\n", c); continue; }
        ++built;
        whole += wellFormed(h);
        if (!wellFormed(h)) std::printf("        cloud %d: V %d E %d F %d\n", c, (int)h.verts.size(), (int)h.edges.size(), (int)h.faces.size());
        const float size = length(h.hi - h.lo);
        outside = std::max(outside, worstOutside(h, p) / size);
        std::vector<Vec3> back(p.rbegin(), p.rend()), away;
        for (const Vec3& q : p) away.push_back(q + Vec3(1000.0f, 20.0f, -1000.0f));
        Hull h2, h3;
        if (buildHull(back.data(), n, h2)) volOff = std::max(volOff, std::fabs(h2.volume / h.volume - 1.0f));
        else volOff = 1.0f;
        if (buildHull(away.data(), n, h3)) farOff = std::max(farOff, std::fabs(h3.volume - h.volume) / (size * size * size));
        else farOff = 1.0f;
    }
    check(built == 200, "built", built);
    check(whole == 200, "closed: V - E + F = 2, every edge between two faces", whole);
    check(outside < 2.0e-4f, "farthest any point is outside its hull, share of its size", outside);
    check(volOff < 1.0e-3f, "listed backwards: worst change of volume", volOff);
    check(farOff < 1.0e-3f, "a kilometre and a half out: worst change of volume / size cubed", farOff);

    std::vector<Vec3> p;
    for (int k = 0; k < 1000; ++k) p.push_back(normalize(Vec3(r.range(-1, 1), r.range(-1, 1), r.range(-1, 1))) * 0.2f);
    Hull h;
    const bool ok = buildHull(p.data(), 1000, h);
    const float ball = 4.0f / 3.0f * PI * 0.2f * 0.2f * 0.2f;
    check(ok && h.verts.size() == 32 && wellFormed(h), "a thousand points on a ball come down to corners", (double)h.verts.size());
    check(h.volume / ball > 0.75f && h.volume < ball, "which hold of the ball's volume", h.volume / ball);
}

// Inertia of a body about its centre along a model axis, kg m^2.
static float momentAlong(const RigidBody& b, const Vec3& modelAxis) {
    const Vec3 l = rotate(b.modelQ, modelAxis);
    return l.x * l.x / b.invI.x + l.y * l.y / b.invI.y + l.z * l.z / b.invI.z;
}

static void testBodies() {
    std::printf("[bodies of several pieces]\n");
    // An L bracket of two equal steel plates, by the parallel axis theorem.
    PropPiece l;
    l.material = PhysMat::Steel;
    PropShape s;
    s.kind = PropShapeKind::Box;
    s.half = Vec3(0.1f, 0.005f, 0.03f);
    s.c = Vec3(0.1f, 0.005f, 0.0f);
    l.shapes.push_back(s);
    s.half = Vec3(0.005f, 0.1f, 0.03f);
    s.c = Vec3(0.005f, 0.1f, 0.0f);              // they share the corner: the same either way up
    l.shapes.push_back(s);
    RigidBody b;
    const Vec3 pos(4.0f, 2.0f, -1.0f);
    const Quat rot = Quat::rotY(0.7f) * Quat::rotX(0.3f);
    bool ok = makeBody(l, pos, rot, b);
    const float m1 = 0.2f * 0.01f * 0.06f * physMaterial(PhysMat::Steel).density;
    check(ok && std::fabs(b.mass() / (2 * m1) - 1.0f) < 1e-4f, "an L bracket weighs what its steel does, kg", b.mass());
    const Vec3 com(0.0525f, 0.0525f, 0.0f);
    check(length(b.x - (pos + rotate(rot, com))) < 1e-5f, "its centre of mass off by hand, m", length(b.x - (pos + rotate(rot, com))));
    check(length(b.modelPos() - pos) < 1e-5f && std::fabs(std::fabs(dot(b.modelRot(), rot)) - 1.0f) < 1e-5f, "its model axes are where they were put, m off", length(b.modelPos() - pos));
    // about z: each plate m (a^2 + b^2) / 3 plus m d^2
    const Vec3 d1 = Vec3(0.1f, 0.005f, 0.0f) - com;
    const float Iz = 2.0f * (m1 * (0.1f * 0.1f + 0.005f * 0.005f) / 3.0f + m1 * dot(d1, d1));
    check(std::fabs(momentAlong(b, Vec3(0, 0, 1)) / Iz - 1.0f) < 1e-3f, "inertia about z / by hand", momentAlong(b, Vec3(0, 0, 1)) / Iz);
    // the principal axes in the plane of the L run along its diagonals
    const Vec3 px = rotate(conjugate(b.modelQ), Vec3(1, 0, 0));
    check(std::fabs(std::fabs(px.x) - std::fabs(px.y)) < 0.01f, "principal axes along its diagonals: |x| - |y| of one", std::fabs(px.x) - std::fabs(px.y));

    // A hammer: a 0.5 kg steel head on an ash handle.
    PropShape head, handle;
    head.half = Vec3(0.012f, 0.012f, 0.055f);
    head.c = Vec3(0, 0.30f, 0);
    handle.kind = PropShapeKind::Capsule;
    handle.half = Vec3(0, 0.135f, 0);
    handle.radius = 0.014f;
    handle.c = Vec3(0, 0.15f, 0);
    const ShapeIn in[2] = { { &head, PhysMat::Steel, 0.0f, 0 }, { &handle, PhysMat::Wood, 0.0f, 1 } };
    ok = makeBody(in, 2, Vec3(), Quat::identity(), b);
    const float mh = 0.024f * 0.024f * 0.11f * physMaterial(PhysMat::Steel).density;
    const float mw = (PI * 0.014f * 0.014f * 0.27f + 4.0f / 3.0f * PI * 0.014f * 0.014f * 0.014f) * physMaterial(PhysMat::Wood).density;
    check(ok && std::fabs(b.mass() / (mh + mw) - 1.0f) < 1e-3f, "a hammer's mass, kg", b.mass());
    check(std::fabs(b.x.y - (0.30f * mh + 0.15f * mw) / (mh + mw)) < 1e-4f, "balances near the head, m up the handle", b.x.y);
    check(b.material == (uint8_t)PhysMat::Steel && b.shapes->list[1].material == (uint8_t)PhysMat::Wood && b.shapes->list[1].piece == 1,
          "the body is steel by weight, the handle still wood", b.shapes->list[1].material);

    // One plain shape stays the plain body, turned and off centre or not.
    PropPiece one;
    one.material = PhysMat::Wood;
    one.mass = 12.0f;
    s = PropShape();
    s.half = Vec3(0.2f, 0.3f, 0.4f);
    s.c = Vec3(0.0f, 0.3f, 0.0f);
    s.q = Quat::rotY(0.4f);
    one.shapes.assign(1, s);
    ok = makeBody(one, pos, rot, b);
    check(ok && b.shape == RigidShapeKind::Box && !b.shapes && std::fabs(b.mass() - 12.0f) < 1e-4f, "one box is a plain box body, kg as told", b.mass());
    check(length(b.x - (pos + rotate(rot, s.c))) < 1e-5f && length(b.modelPos() - pos) < 1e-5f, "with its centre and model axes in place, m off", length(b.modelPos() - pos));
    // A box as a hull: the same body to the last thousandth.
    PropShape hs;
    hs.kind = PropShapeKind::Hull;
    for (int k = 0; k < 8; ++k) hs.points.push_back(Vec3((k & 1) ? 0.2f : -0.2f, (k & 2) ? 0.3f : -0.3f, (k & 4) ? 0.4f : -0.4f));
    PropPiece hp = one;
    hp.shapes.assign(1, hs);
    RigidBody hb;
    ok = makeBody(hp, pos, rot, hb);
    float worst = 0.0f;
    for (const Vec3& a : { Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1) }) {
        const float i0 = 12.0f / 3.0f * (dot(s.half, s.half) - sq(dot(a, s.half)));
        worst = std::max(worst, std::fabs(momentAlong(hb, a) / i0 - 1.0f));
    }
    check(ok && hb.shape == RigidShapeKind::Compound && worst < 1e-3f, "a box given as a hull: inertia off by a share of", worst);
    PropPiece none;
    check(!makeBody(none, pos, rot, b) && !b.alive, "a piece of nothing is no body", b.alive);
}

static void testCost() {
    std::printf("[what a hull costs to build]\n");
    Rng r;
    std::vector<std::vector<Vec3>> clouds;
    for (int c = 0; c < 100; ++c) {
        std::vector<Vec3> p;
        for (int k = 0; k < 14; ++k) p.push_back(Vec3(r.range(-0.1f, 0.1f), r.range(-0.1f, 0.1f), r.range(-0.1f, 0.1f)));
        clouds.push_back(p);
    }
    double best = 1e9;
    for (int rep = 0; rep < 5; ++rep) {
        const auto t0 = std::chrono::steady_clock::now();
        size_t sum = 0;
        for (const auto& p : clouds) { Hull h; buildHull(p.data(), (int)p.size(), h); sum += h.verts.size(); }
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 100.0 + (sum ? 0.0 : 1.0));
    }
    // A pane that goes to thirty shards in one blow may take a millisecond of the frame.
    check(best < 0.033, "a shard of 14 points, ms", best);
}

int main() {
    testSolids();
    testClouds();
    testBodies();
    testCost();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
