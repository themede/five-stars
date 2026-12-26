// sign_lights.cpp - the lamps made of what glows (src/world/SignLights.h).
// Shows: a sign sends as much light as its glass is large and bright, the way it
// faces; a sign with two faces lights both sides; a street lamp's own bulb is not
// counted twice; nothing pops as the eye walks past more signs than there is room for.
//   cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE tests\sign_lights.cpp src\world\SignLights.cpp /Fobuild\tobj\ /Fe:build\sign_lights.exe
#include "../src/render/MeshBuilder.h"
#include "../src/world/SignLights.h"
#include <chrono>
#include <cmath>
#include <cstdio>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got = 1.0) {
    std::printf("  %s  %-70s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
// A sheet in the wall's plane: `n` its front, half sizes along u and up.
static void sheet(SimpleMeshData& m, const Vec3& c, const Vec3& n, float hx, float hy, const Vec3& col) {
    const Vec3 u = std::fabs(n.y) > 0.5f ? Vec3(1, 0, 0) : cross(Vec3(0, 1, 0), n), v = cross(n, u);
    const uint32_t b = (uint32_t)m.verts.size();
    for (int i = 0; i < 4; ++i) {
        SimpleVertex q;
        q.pos = c + u * (i == 0 || i == 3 ? -hx : hx) + v * (i < 2 ? -hy : hy); q.nrm = n; q.col = col;
        m.verts.push_back(q);
    }
    for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(b + i);
}
static float total(const SignLights& s) { float t = 0; for (const SignLight& l : s.all()) t += l.light.x; return t; }

int main() {
    std::printf("[what a sign sends]\n");
    {
        SimpleMeshData m;
        sheet(m, Vec3(1.5f, 3.5f, 0), Vec3(0, 0, 1), 1.0f, 0.4f, Vec3(1, 0.2f, 0.1f));
        SignLights s; s.gather(m, {}); s.finish();
        check(s.size() == 1, "a board of two metres is one lamp", (double)s.size());
        const SignLight l = s.all().front();
        check(std::fabs(l.light.x - 1.6f) < 1e-3f && std::fabs(l.light.y - 0.32f) < 1e-3f, "its light is its area in its colour", l.light.x);
        check(l.out.z > 0.99f && length(l.pos - Vec3(1.5f, 3.5f, 0)) < 0.35f, "from its middle, the way it faces", l.pos.x);
        check(l.radius > 0.5f && l.radius < 0.9f, "about as wide as it is", l.radius);
    }
    {
        SimpleMeshData m;
        for (int i = 0; i < 20; ++i) sheet(m, Vec3(1.0f + 2.0f * (float)i, 3.5f, 0), Vec3(0, 0, 1), 1.0f, 0.4f, Vec3(1, 1, 1));
        SignLights s; s.gather(m, {}); s.finish();
        check(s.size() >= 10 && s.size() <= 21, "forty metres of it are lamps in a row", (double)s.size());
        check(std::fabs(total(s) - 32.0f) < 0.05f, "and none of the light is lost between them", total(s));
    }
    {
        SimpleMeshData m;
        sheet(m, Vec3(1.5f, 4.5f, 1.55f), Vec3(1, 0, 0), 0.5f, 1.2f, Vec3(1, 1, 1));
        sheet(m, Vec3(1.4f, 4.5f, 1.55f), Vec3(-1, 0, 0), 0.5f, 1.2f, Vec3(1, 1, 1));
        SignLights s; s.gather(m, {}); s.finish();
        float left = 0, right = 0;
        for (const SignLight& l : s.all()) (l.out.x > 0 ? right : left) += l.light.x;
        check(std::fabs(left - 2.4f) < 1e-3f && std::fabs(right - 2.4f) < 1e-3f, "a blade over the pavement lights both ways", left);
    }
    {
        SimpleMeshData m;
        for (const Vec3& n : { Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1), Vec3(0, -1, 0) })
            sheet(m, Vec3(10, 6, 10) + n * 0.15f, n, 0.15f, 0.15f, Vec3(1, 0.9f, 0.7f));
        SignLights lamp, sign;
        lamp.gather(m, { Vec3(10, 6, 10) }); sign.gather(m, {});
        check(lamp.size() == 0 && sign.size() > 0, "the bulb of a lamp that burns already is not a second lamp", (double)lamp.size());
    }
    {
        SimpleMeshData m;
        sheet(m, Vec3(0.5f, 1.4f, 0), Vec3(0, 0, 1), 0.04f, 0.04f, Vec3(1, 1, 1));
        SignLights s; s.gather(m, {}); s.finish();
        check(s.size() == 0, "a button is no lamp", (double)s.size());
        SimpleMeshData g;
        const auto data = [](int room) { return Vec3(1.6f, 2.0f, (float)room + 1.0f) * (1.0f / 16.0f); };
        sheet(g, Vec3(1.5f, 1.5f, 0), Vec3(0, 0, 1), 0.8f, 1.0f, data(3));
        sheet(g, Vec3(7.5f, 1.5f, 0), Vec3(0, 0, 1), 0.8f, 1.0f, data(1));
        sheet(g, Vec3(1.5f, 31.5f, 0), Vec3(0, 0, 1), 0.8f, 1.0f, data(3));
        SignLights w; w.gatherWindows(g); w.finish();
        check(w.size() >= 1 && std::fabs(total(w) - 3.2f) < 1e-3f, "of the windows only a shop's at the pavement throws light", total(w));
    }

    std::printf("[which of them, from here]\n");
    SimpleMeshData m;
    uint32_t seed = 7;
    const auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 90; ++i)
            sheet(m, Vec3(side ? 12.0f : -12.0f, 3.4f + 3.0f * rnd(), 7.0f * (float)i), Vec3(side ? -1.0f : 1.0f, 0, 0),
                  0.5f + rnd(), 0.2f + 0.3f * rnd(), Vec3(0.2f + rnd(), rnd(), rnd()));
    SignLights s; s.gather(m, {}); s.finish();
    std::vector<SignLightPick> now, was;
    double worst = 0; size_t most = 0, least = 999; bool strongest = true;
    const auto began = std::chrono::steady_clock::now();
    int calls = 0;
    const auto arrives = [](const std::vector<SignLightPick>& of, const Vec3& at) {
        double e = 0;
        for (const SignLightPick& k : of) {
            const Vec3 to = k.lamp.pos - at; const float d2 = lengthSq(to), r = SignLights::reach(k.lamp);
            const float t = saturate(d2 / (r * r)), window = saturate(1.0f - t * t);
            e += SignLights::strength(k.lamp) * k.share * window * window / (d2 + k.lamp.radius * k.lamp.radius);
        }
        return e; };
    for (float z = 40; z < 560; z += 0.05f, ++calls) {
        const Vec3 eye(-9, 1.7f, z);
        s.pick(eye, Vec3(0, 0, 1), 16, true, now);
        most = std::max(most, now.size()); least = std::min(least, now.size());
        for (size_t i = 1; i < now.size(); ++i) strongest = strongest && now[i].share <= now[i - 1].share + 1e-4f;
        // What reaches a fixed place six metres ahead may not jump between two steps of five centimetres.
        if (!was.empty()) { const Vec3 at(-9, 1.7f, z + 6); const double a = arrives(was, at), b = arrives(now, at);
            worst = std::max(worst, std::fabs(a - b) / std::max(a, 0.5)); }
        was = now;
    }
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - began).count() / calls;
    check(most <= 16 && least >= 8, "never more than there is room for, never a dark street", (double)least);
    check(strongest, "the strongest come first");
    check(worst < 0.05, "walking past them nothing pops: largest change in five centimetres", worst);
    check(us < 200, "microseconds to choose", us);
    std::vector<SignLightPick> behind;
    s.pick(Vec3(0, 1.7f, 700), Vec3(0, 0, 1), 16, true, behind);
    check(behind.empty(), "and what is far behind the eye is left out", (double)behind.size());

    std::printf(g_failed ? "\n%d FAILED\n" : "\nall passed\n", g_failed);
    return g_failed != 0;
}
