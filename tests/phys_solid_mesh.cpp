// =============================================================================
//  phys_solid_mesh.cpp - a floor of triangles is a floor.
//
//  The seams between the triangles of a mesh are not edges, and nothing may
//  trip on them:
//
//    * every inner side of a grid is known for a seam, also across the cells
//      of the static world and when its two halves are built in two goes; the
//      nosing of a stair is not;
//    * a box, a ball, a capsule, a drum and a table shot along a floor of 768
//      triangles stop where they stop on a floor that is one box, and do not
//      hop on the way; the same a kilometre from the origin;
//    * a box standing on triangulated stairs against the riser stays there;
//    * over a bumpy mesh nothing gains energy, and a ball ends where it does
//      on the same bumps given as a height function.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_mesh.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_mesh.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "phys_solid_kit.h"

using namespace pm;
using namespace solidkit;

// A quad a b c d (counter-clockwise seen from its front) as two triangles.
static void quad(StaticWorld& w, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, bool other) {
    if (other) { w.addTri(a, b, c); w.addTri(a, c, d); }
    else       { w.addTri(b, c, d); w.addTri(b, d, a); }
}

using Height = float (*)(float x, float z);
static float flat(float, float) { return 0.0f; }
static float bumps(float x, float z) {
    return 0.06f * std::sin(1.7f * x) * std::cos(1.3f * z) + 0.03f * std::sin(3.1f * x + 0.7f) + 0.03f * x;
}
// A grid of nx by nz squares of size s from (x0, z0), its diagonals this way and that.
static void grid(StaticWorld& w, Height h, float x0, float z0, int nx, int nz, float s, const Vec3& at) {
    auto p = [&](int i, int j) {
        const float x = x0 + s * (float)i, z = z0 + s * (float)j;
        return at + Vec3(x, h(x, z), z);
    };
    for (int i = 0; i < nx; ++i)
        for (int j = 0; j < nz; ++j)
            quad(w, p(i, j), p(i, j + 1), p(i + 1, j + 1), p(i + 1, j), ((i * 7 + j * 3) % 5) < 2);
}

static int seams(const StaticWorld& w) {
    int n = 0;
    for (int i = 0; i < w.count(); ++i)
        if (w.shape(i).kind == StaticKind::Tri)
            for (int k = 1; k <= 3; ++k) n += w.shape(i).flags >> k & 1;
    return n;
}

static void testSeams() {
    std::printf("[which sides are seams]\n");
    const int nx = 24, nz = 16, all = 6 * nx * nz - 2 * (nx + nz);
    StaticWorld w;
    grid(w, flat, 0, 0, nx, nz, 0.5f, Vec3());
    w.build();
    check(seams(w) == all, "of a flat grid, seams found less the inner sides", seams(w) - all);
    StaticWorld u;
    grid(u, bumps, 58, 60, nx, nz, 0.5f, Vec3());
    u.build();
    check(seams(u) == all && u.cellCount() > 3, "of a bumpy one lying over four cells", seams(u) - all);
    StaticWorld v;
    grid(v, flat, 52, 0, nx / 2, nz, 0.5f, Vec3());
    v.build();
    grid(v, flat, 58, 0, nx / 2, nz, 0.5f, Vec3());
    v.build();
    check(seams(v) == all, "built in two goes", seams(v) - all);
    // Stairs: tread, riser, tread: the inside corners are seams, the nosings not.
    StaticWorld s;
    for (int i = 0; i < 5; ++i) {
        const float x = 0.3f * (float)i, y = -0.18f * (float)i;
        quad(s, Vec3(x, y, 0), Vec3(x, y, 1), Vec3(x + 0.3f, y, 1), Vec3(x + 0.3f, y, 0), true);
        const float d = y - 0.18f;
        quad(s, Vec3(x + 0.3f, y, 0), Vec3(x + 0.3f, y, 1), Vec3(x + 0.3f, d, 1), Vec3(x + 0.3f, d, 0), true);
    }
    s.build();
    // five treads and five risers: 10 diagonals, 4 inside corners
    check(seams(s) == 2 * (10 + 4), "of five stairs: diagonals and inside corners only, less that", seams(s) - 28);
}

static void testSlide(const Vec3& at) {
    std::printf("[shot along a floor of triangles at 4 m/s, %.0f m from the origin]\n", length(at));
    for (int kind = 0; kind < kKinds; ++kind) {
        Vec3 end[2];
        float hop[2] = { 0, 0 }, turn[2] = { 0, 0 };
        for (int mesh = 0; mesh < 2; ++mesh) {
            StaticWorld w;
            w.setNoGround();
            if (mesh) grid(w, flat, -2, -4, 24, 16, 0.5f, at);
            else w.addBox(at + Vec3(4, -0.5f, 0), Vec3(6, 0.5f, 4));
            w.build();
            World pw(w);
            RigidBody b = thing(kind, at + Vec3(0, restHeight(kind), 0.1f));
            b.v = Vec3(4, 0, 0.3f);
            if (kind == kBall || kind == kDrum) b.rolling = 0.03f;          // or they roll off the end
            const int i = pw.rigids().addBody(b);
            const float y0 = b.x.y;
            for (int k = 0; k < 240 * 5; ++k) {
                pw.stepOnce();
                hop[mesh] = std::max(hop[mesh], pw.rigids().body(i).x.y - y0);
            }
            end[mesh] = pw.rigids().body(i).x - at;
            turn[mesh] = length(rotVecOf(pw.rigids().body(i).q * conjugate(b.q)));
        }
        std::printf("        %-8s stops at %.3f %.3f on the box, %.3f %.3f on the mesh; rises %.2f and %.2f mm\n", kindName(kind),
                    end[0].x, end[0].z, end[1].x, end[1].z, hop[0] * 1000, hop[1] * 1000);
        const float off = std::sqrt(sq(end[0].x - end[1].x) + sq(end[0].z - end[1].z));
        check(off < 0.03f * end[0].x + 0.005f, "stops off the place it stops on one box, m", off);
        check(hop[1] < hop[0] + 0.001f, "highest hop, m", hop[1]);
    }
}

static void testStairs() {
    std::printf("[standing on stairs of triangles, against the riser]\n");
    StaticWorld w;
    w.setNoGround();
    for (int i = 0; i < 5; ++i) {
        const float x = 0.3f * (float)i, y = -0.18f * (float)i;
        quad(w, Vec3(x, y, -1), Vec3(x, y, 1), Vec3(x + 0.3f, y, 1), Vec3(x + 0.3f, y, -1), true);
        const float d = y - 0.18f;
        quad(w, Vec3(x + 0.3f, y, -1), Vec3(x + 0.3f, y, 1), Vec3(x + 0.3f, d, 1), Vec3(x + 0.3f, d, -1), true);
    }
    w.build();
    float worst = 0.0f;
    int awake = 0;
    World pw(w);
    std::vector<int> id;
    std::vector<Vec3> from;
    for (int i = 1; i < 5; ++i)
        for (int j = 0; j < 4; ++j) {
            RigidBody b = thing(j == 3 ? kDrum : kBox, Vec3());
            const float hx = 0.06f + 0.02f * (float)(j % 3);
            if (j < 3) { b.half = Vec3(hx, 0.05f + 0.05f * (float)j, 0.1f); rigidSetMass(b, 3.0f); }
            const float off = j < 3 ? hx : 0.1f, up = j < 3 ? b.half.y : restHeight(kDrum);
            b.x = Vec3(0.3f * (float)i + off, -0.18f * (float)i + up, -0.7f + 0.45f * (float)j);
            id.push_back(pw.rigids().addBody(b));
            from.push_back(b.x);
        }
    for (int k = 0; k < 240 * 4; ++k) pw.stepOnce();
    for (size_t i = 0; i < id.size(); ++i) {
        const RigidBody& b = pw.rigids().body(id[i]);
        worst = std::max(worst, length(b.x - from[i]));
        awake += b.awake;
    }
    check(worst < 0.001f, "farthest any of sixteen things moved in 4 s, m", worst);
    check(awake == 0, "of them still awake", awake);
}

static float bumpsFn(void*, float x, float z) { return bumps(x, z); }

static void testBumps() {
    std::printf("[over a bumpy mesh, uphill]\n");
    for (int kind = 0; kind < kKinds; ++kind) {
        Vec3 end[2];
        double gain = 0.0, e0 = 0.0;
        for (int mesh = 0; mesh < 2; ++mesh) {
            StaticWorld w;
            if (mesh) { w.setNoGround(); grid(w, bumps, -3, -4, 60, 32, 0.25f, Vec3()); }
            else w.setGroundFn(bumpsFn, nullptr);
            w.build();
            World pw(w);
            RigidBody b = thing(kind, Vec3(0, bumps(0, 0) + restHeight(kind) + 0.06f, 0));
            b.v = Vec3(3.5f, 0, 0.4f);
            b.restitution = 0.0f;
            if (kind == kBall || kind == kDrum) b.rolling = 0.02f;
            const int i = pw.rigids().addBody(b);
            const RigidBody& q = pw.rigids().body(i);
            double low = e0 = energy(q, pw.gravity);
            for (int k = 0; k < 240 * 4; ++k) {
                pw.stepOnce();
                const double e = energy(q, pw.gravity);
                if (mesh) gain = std::max(gain, e - low);
                low = std::min(low, e);
            }
            end[mesh] = q.x;
        }
        const double ke = 0.5 * 3.66 * 3.66 * thing(kind, Vec3()).mass();
        std::printf("        %-8s ends at %.2f %.2f on the height field, %.2f %.2f on the mesh\n", kindName(kind), end[0].x, end[0].z,
                    end[1].x, end[1].z);
        check(gain < 0.02 * ke, "most energy got back, share of what it set out with", gain / ke);
        if (kind == kBall) check(length(end[0] - end[1]) < 0.15f, "the ball off where it ends on the height field, m", length(end[0] - end[1]));
    }
}

int main() {
    testSeams();
    testSlide(Vec3());
    testSlide(Vec3(800, 0, 600));
    testStairs();
    testBumps();
    return finish();
}
