// relief_rain.cpp - rain on Kiln Hill: a film on the slope, a stream in the gutter, more at the foot.
//   tools/city/test.sh relief_rain src/world/StreetWater.cpp src/world/NyRelief.cpp
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../src/world/LandHeight.h"
#include "../src/world/NyRelief.h"
#include "../src/world/Roads.h"
#include "../src/world/StreetWater.h"
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-58s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// landHeight() of shaders/common.hlsli, word for word.
static float shaderEase(float t) {
    const float s = 0.18f, g = 1.0f / (1.0f - s);
    t = saturate(t);
    const float e = std::min(t, 1.0f - t);
    const float r = e < s ? 0.5f * g * e * e / s : g * (e - 0.5f * s);
    return t < 0.5f ? r : 1.0f - r;
}
static float shaderHeight(const float* land, float x, float z) {
    if (!(land[1] + land[4] > 0 && x > 212 && x < 618 && z > 320 && z < 880)) return 0.0f;
    static const float across[8] = { 11.0f, 8.5f, 11.0f, 8.5f, 8.5f, 11.0f, 8.5f, 20.0f };
    const float at = (z - 320.0f) / 80.0f;
    const int k = std::clamp((int)at, 0, 6);
    const float m = (at - (float)k) * 80.0f;
    const float v = shaderEase((m - across[k]) / (80.0f - across[k] - across[k + 1]));
    const float u = x < 430.0f ? shaderEase((x - 212.0f) / 206.0f) : shaderEase((618.0f - x) / 176.0f);
    return lerpf(land[k], land[k + 1], v) * u;
}

struct Depths { double road = 0, gutter = 0; };
static Depths depths(const StreetWater& w, float half, float z0, float z1) {
    Depths d; int n = 0;
    for (float z = z0; z < z1; z += 0.5f, ++n) {
        double r = 0; int k = 0;
        for (float x = -half + 1.3f; x < half - 1.3f; x += 0.5f, ++k) r += w.depthMM(430.0f + x, z);
        d.road += r / k;
        d.gutter += w.depthMM(430.0f + half - 0.25f, z);
    }
    d.road /= n; d.gutter /= n;
    return d;
}

int main() {
    RoadNet net;
    const int a = net.addNode(Vec3(430, 0, 200)), b = net.addNode(Vec3(430, 0, 1000));
    net.addLink(a, b, 2, 2);
    net.finish();
    const float half = net.link(0).halfWidth();

    // Before and after: the slope between 25th and 26th Street, and the foot of the hill.
    Depths flat[2], hill[2];
    const float from[2] = { 425.0f, 322.0f }, to[2] = { 455.0f, 332.0f };
    for (int on = 0; on < 2; ++on) {
        NyRelief::on(on == 1);
        for (int k = 0; k < 2; ++k) {
            StreetWater w; w.init(&net, nullptr);
            w.settle(34.0f);
            w.update(0.0f, Vec3(430, 0, 0.5f * (from[k] + to[k])), 34.0f, 15.0f, 3.0f);
            (on ? hill : flat)[k] = depths(w, half, from[k], to[k]);
        }
    }
    check(hill[0].road < 0.8 && hill[0].road < flat[0].road * 0.6, "nothing stands on the slope, mm", hill[0].road);
    check(hill[0].gutter > hill[0].road * 4.0 && hill[0].gutter > 1.0, "a stream runs in its gutter, mm", hill[0].gutter);
    check(hill[1].road > flat[1].road * 1.3, "the foot is fuller than before the hill, times", hill[1].road / std::max(flat[1].road, 1e-6));

    // Far from the hill nothing may change at all.
    double most = 0;
    std::vector<float> was;
    for (int on = 0; on < 2; ++on) {
        NyRelief::on(on == 1);
        StreetWater w; w.init(&net, nullptr);
        w.settle(34.0f);
        w.update(0.0f, Vec3(430, 0, 240), 34.0f, 15.0f, 3.0f);
        size_t i = 0;
        for (float z = 205; z < 280; z += 0.5f) for (float x = 400; x < 460; x += 0.5f, ++i) {
            if (!on) was.push_back(w.depthMM(x, z));
            else most = std::max(most, (double)std::fabs(w.depthMM(x, z) - was[i]));
        }
    }
    check(most == 0.0, "off the hill every puddle is as it was, mm", most);

    float land[8];
    for (int i = 0; i < 8; ++i) land[i] = Land::streetAt(430.0f, 320.0f + 80.0f * (float)i);
    double off = 0;
    for (float z = 300; z < 900; z += 1.7f) for (float x = 200; x < 630; x += 1.3f)
        off = std::max(off, (double)std::fabs(shaderHeight(land, x, z) - Land::streetAt(x, z)));
    check(off < 0.002, "the shader's hill is the game's, m", off);

    std::printf("\n%s\n", g_fail ? "FAILED" : "all good");
    return g_fail;
}
