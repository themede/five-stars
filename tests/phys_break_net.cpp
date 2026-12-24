// =============================================================================
//  phys_break_net.cpp - blocks on springs: does the load go where statics says.
//
//  Stage F10 of docs/physics/PLAN.md. A cantilever of blocks bends as the sum
//  of its joints does, a beam on two posts shares its load by the lever rule,
//  whatever holds a wall up carries the whole weight of it, and forty blocks
//  cost less than a millisecond.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_net.cpp
//       src\phys\BreakNet.cpp
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include "../src/phys/BreakNet.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static NetLink link(int a, int b, const Vec3& at, const Vec3* c, const Vec3& n, float k, float kr) {
    NetLink l;
    l.a = a; l.b = b; l.n = n;
    l.ra = at - c[a];
    l.rb = b < 0 ? Vec3() : at - c[b];
    l.kn = k; l.kt = 0.7f * k;
    l.kb = kr; l.kw = 0.5f * kr;
    return l;
}

int main() {
    BreakNet net;
    std::vector<double> x;

    std::printf("a beam sticking out of a wall, ten blocks of 10 cm, 100 N on the end\n");
    {
        const int n = 10;
        const float d = 0.1f, k = 1.0e7f, kr = 2.0e4f, F = 100.0f;
        Vec3 c[n];
        std::vector<NetLink> l;
        for (int i = 0; i < n; ++i) c[i] = Vec3(d * ((float)i + 0.5f), 0, 0);
        for (int i = 0; i < n; ++i) l.push_back(link(i, i - 1, Vec3(d * (float)i, 0, 0), c, Vec3(1, 0, 0), k, kr));
        net.build(n, l.data(), n);
        x.assign((size_t)n * 6, 0.0);
        x[(size_t)(n - 1) * 6 + 1] = -F;              // on the last block's middle
        net.solve(x);
        double want = 0.0, tip = 0.95;
        for (int i = 0; i < n; ++i) { const double arm = tip - 0.1 * i; want += F * arm * arm / kr + F / (0.7 * k); }
        const double got = -x[(size_t)(n - 1) * 6 + 1];
        check(std::fabs(got / want - 1.0) < 1.0e-4, "it dips as far as its joints add up to, of that", got / want);
        const NetForce f = net.force(l[0], x);
        check(std::fabs(f.bend / (F * 0.95f) - 1.0f) < 1.0e-3f, "and the wall holds force times length, N m", f.bend);
        check(std::fabs(f.shear / F - 1.0f) < 1.0e-3f && std::fabs(f.pull) < 0.05f, "and the force itself, N", f.shear);
        const Vec3 up = f.f;
        check(std::fabs(up.y - F) < 0.1f, "upwards", up.y);
    }

    std::printf("a plank on two posts, 300 N a quarter of the way along\n");
    {
        Vec3 c[1] = { Vec3(0, 0, 0) };
        NetLink l[2] = { link(0, -1, Vec3(-1, 0, 0), c, Vec3(0, 1, 0), 1.0e6f, 0.0f),
                         link(0, -1, Vec3(1, 0, 0), c, Vec3(0, 1, 0), 1.0e6f, 0.0f) };
        net.build(1, l, 2);
        x.assign(6, 0.0);
        x[1] = -300.0;
        x[5] = -300.0 * -0.5;                          // moment of a force down at x = -0.5
        net.solve(x);
        const NetForce a = net.force(l[0], x), b = net.force(l[1], x);
        check(std::fabs(a.pull + 225.0f) < 0.5f && std::fabs(b.pull + 75.0f) < 0.5f, "the near post has three quarters of it, N", -a.pull);
    }

    std::printf("a wall of bricks, 6 x 8, standing on its bottom row\n");
    {
        const int W = 6, H = 8, n = W * H;
        const float w = 0.26f, h = 0.075f, kg = 4.4f;
        Vec3 c[n];
        std::vector<NetLink> l;
        for (int j = 0; j < H; ++j)
            for (int i = 0; i < W; ++i) {
                const int b = j * W + i;
                c[b] = Vec3(w * ((float)i + (j & 1 ? 0.5f : 0.0f)), h * ((float)j + 0.5f), 0);
                if (j == 0) l.push_back(link(b, -1, c[b] - Vec3(0, 0.5f * h, 0), c, Vec3(0, 1, 0), 4.0e7f, 3.0e5f));
            }
        for (int a = 0; a < n; ++a)
            for (int b = 0; b < a; ++b) {
                const Vec3 d = c[a] - c[b];
                if (std::fabs(d.y) < 0.01f && std::fabs(std::fabs(d.x) - w) < 0.01f)
                    l.push_back(link(a, b, (c[a] + c[b]) * 0.5f, c, Vec3(d.x > 0 ? 1.0f : -1.0f, 0, 0), 1.0e7f, 3.0e4f));
                else if (std::fabs(d.y - h) < 0.01f && std::fabs(d.x) < w * 0.75f)
                    l.push_back(link(a, b, (c[a] + c[b]) * 0.5f, c, Vec3(0, 1, 0), 2.0e7f, 1.0e5f));
            }
        // The quickest of many: the machine has other things to do as well.
        double ms = 1.0e9;
        for (int round = 0; round < 200; ++round) {
            const auto t0 = std::chrono::steady_clock::now();
            net.build(n, l.data(), (int)l.size());
            x.assign((size_t)n * 6, 0.0);
            for (int i = 0; i < n; ++i) x[(size_t)i * 6 + 1] = -kg * 9.81;
            net.solve(x);
            ms = std::min(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
        }
        float held = 0.0f;
        for (const NetLink& k : l) if (k.b < 0) held += net.force(k, x).f.y;
        const float weight = kg * 9.81f * (float)n;
        check(std::fabs(held / weight - 1.0f) < 1.0e-4f, "the ground holds all of it, of its weight", held / weight);
        check(ms < 0.5, "setting up and solving 48 bricks, ms", ms);
    }

    std::printf("a dumbbell in the air: nothing holds it, and pulls at its ends stretch the bar\n");
    {
        Vec3 c[2] = { Vec3(-0.5f, 0, 0), Vec3(0.5f, 0, 0) };
        NetLink l = link(1, 0, Vec3(0, 0, 0), c, Vec3(1, 0, 0), 1.0e6f, 1.0e4f);
        net.build(2, &l, 1, 0);
        x.assign(12, 0.0);
        x[0] = -500.0; x[6] = 500.0;
        net.solve(x);
        check(std::fabs(net.force(l, x).pull - 500.0f) < 0.5f, "it carries what each end is pulled with, N", net.force(l, x).pull);
        // and one that has come apart does not divide by nothing
        net.build(2, &l, 0, 0);
        x.assign(12, 0.0);
        x[6] = 1.0;
        net.solve(x);
        check(std::isfinite(x[6]) && x[6] > 1.0, "with the bar cut the far end just goes, m for a newton", x[6]);
    }

    std::printf(g_fail ? "\n%d FAILED\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
