// =============================================================================
//  gen.cpp - paints the ground of the city: nine tileable PBR sets.
//
//  Every set is a little heightfield built out of things - blades, leaves,
//  stones, setts - stamped into a periodic image in metres, not a noise texture
//  with a colour ramp. The height is the truth: the normal map and the occlusion
//  are derived from it, and the terrain shader blends neighbouring layers by it.
//
//  Work is done at twice the output size and averaged down, colours in linear.
//  Colours below are sRGB 0..1, lengths are metres.
//
//      gen <out dir> [set name ...]      writes <out>/<set>/<set>_*.png (raw, see
//                                        pack.js) and <out>/_sheet/<set>.bmp
// =============================================================================
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include <direct.h>
#include "../../src/core/Math.h"

using namespace pm;

namespace {

constexpr float kPi = 3.14159265f;
constexpr int   kOut = 1024;
constexpr int   kS = 2048;            // working size

int NT = (int)std::max(1u, std::thread::hardware_concurrency());
template <class F> void par(int n, F f) {
    std::atomic<int> k(0);
    std::vector<std::thread> t;
    for (int i = 0; i < NT; ++i)
        t.emplace_back([&] { for (;;) { const int j = k++; if (j >= n) break; f(j); } });
    for (auto& x : t) x.join();
}

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float sst(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float fr(float x) { return x - std::floor(x); }
inline Vec3  mulv(const Vec3& a, const Vec3& b) { return Vec3(a.x * b.x, a.y * b.y, a.z * b.z); }

// ------------------------------------------------------------------ random ---
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed * 2654435761u + 0x9E3779B9u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * 2685821657u; }
    float f() { return (float)(next() >> 8) / 16777216.0f; }
    float r(float a, float b) { return a + (b - a) * f(); }
    float g() { return (f() + f() + f() + f() - 2.0f) * 0.9f; }      // about unit spread
};

inline uint32_t hsh(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u;
    return h ^ (h >> 13);
}
inline float hf(int x, int y, int z) { return (float)(hsh(x, y, z) & 0xffffff) / (float)0xffffff; }
inline int wrapi(int a, int n) { a %= n; return a < 0 ? a + n : a; }

// Perlin noise on a lattice that repeats every `per` cells.
inline float pnoise(float x, float y, int perX, int perY, int seed) {
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    const float fx = x - xi, fy = y - yi;
    const float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    auto g = [&](int i, int j) {
        const float a = hf(wrapi(xi + i, perX), wrapi(yi + j, perY), seed) * 2 * kPi;
        return std::cos(a) * (fx - i) + std::sin(a) * (fy - j);
    };
    return lerp(lerp(g(0, 0), g(1, 0), u), lerp(g(0, 1), g(1, 1), u), v) * 1.4f;
}
// u, v in 0..1 across the tile; `f` whole cells per tile.
inline float fbm(float u, float v, int f, int oct, int seed, float gain = 0.5f) {
    float s = 0, a = 1, n = 0;
    for (int i = 0; i < oct; ++i) {
        s += a * pnoise(u * f, v * f, f, f, seed + i * 17);
        n += a; a *= gain; f *= 2;
    }
    return s / n;
}
// f1, f2 and the id of the nearest cell.
inline void worley(float u, float v, int f, int seed, float& f1, float& f2, int& id) {
    const float x = u * f, y = v * f;
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    f1 = f2 = 9; id = 0;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        const int a = wrapi(xi + i, f), b = wrapi(yi + j, f);
        const float dx = xi + i + hf(a, b, seed) - x, dy = yi + j + hf(a, b, seed + 7) - y;
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d < f1) { f2 = f1; f1 = d; id = (int)(hsh(a, b, seed + 13) & 0x7fffffff); }
        else if (d < f2) f2 = d;
    }
}

// ------------------------------------------------------------------- image ---
struct Tex {
    std::string name;
    float Tx = 1, Ty = 1;                 // metres per tile
    std::vector<float> h, r, ao;          // metres, 0..1, 0..1
    std::vector<Vec3>  c;                 // sRGB
    Tex(const char* n, float tx, float ty) : name(n), Tx(tx), Ty(ty) {
        const size_t t = (size_t)kS * kS;
        h.assign(t, 0); r.assign(t, 0.9f); ao.assign(t, 1); c.assign(t, Vec3(.5f, .5f, .5f));
    }
    // Every texel: f(u, v, x metres, y metres, index).
    template <class F> void fill(F f) {
        par(kS, [&](int y) {
            for (int x = 0; x < kS; ++x) {
                const float u = (x + .5f) / kS, v = (y + .5f) / kS;
                f(u, v, u * Tx, v * Ty, (size_t)y * kS + x);
            }
        });
    }
    // The texels within `rx`,`ry` metres of a point, wrapped: f(dx, dy, index).
    template <class F> void around(float cx, float cy, float rad, F f) {
        const float kx = kS / Tx, ky = kS / Ty;
        const int x0 = (int)std::floor((cx - rad) * kx), x1 = (int)std::ceil((cx + rad) * kx);
        const int y0 = (int)std::floor((cy - rad) * ky), y1 = (int)std::ceil((cy + rad) * ky);
        for (int y = y0; y <= y1; ++y) {
            const int yy = wrapi(y, kS);
            for (int x = x0; x <= x1; ++x) {
                const int xx = wrapi(x, kS);
                f((x + .5f) / kx - cx, (y + .5f) / ky - cy, (size_t)yy * kS + xx);
            }
        }
    }
};

// ------------------------------------------------------------------ stamps ---
// A crushed stone: the upper hull of a handful of random planes, so it has
// faces and ridges rather than being a lump. Returns height above its base, or
// a negative number outside.
struct Stone {
    int   n = 0;
    float px[12], py[12], pz[12], pd[12];
    float size = 0.01f;
    Stone(Rng& g, float s, float tall, int sides, float round) {
        size = s;
        const float a0 = g.r(0, 2 * kPi);
        for (int i = 0; i < sides && n < 9; ++i) {                 // flanks
            const float a = a0 + 2 * kPi * (i + g.r(-.32f, .32f)) / sides;
            const float el = g.r(.15f, .75f);                      // how far it leans in
            px[n] = std::cos(a) * std::cos(el); py[n] = std::sin(a) * std::cos(el); pz[n] = std::sin(el);
            pd[n] = s * g.r(.72f, 1.f); ++n;
        }
        for (int i = 0; i < 3 && n < 12; ++i) {                    // top facets
            const float a = g.r(0, 2 * kPi), el = g.r(1.05f, 1.5f);
            px[n] = std::cos(a) * std::cos(el); py[n] = std::sin(a) * std::cos(el); pz[n] = std::sin(el);
            pd[n] = s * tall * g.r(.8f, 1.1f); ++n;
        }
        rnd = round;
    }
    float rnd = 0;
    float at(float x, float y) const {
        // plane: px x + py y + pz z = pd  ->  z = (pd - px x - py y) / pz
        float z = 1e9f;
        const float k = rnd * size;
        for (int i = 0; i < n; ++i) {
            const float zi = (pd[i] - px[i] * x - py[i] * y) / pz[i];
            if (k > 0) { const float q = saturate(.5f + .5f * (zi - z) / k); z = z > 1e8f ? zi : lerp(zi, z, q) - k * q * (1 - q); }
            else z = std::min(z, zi);
        }
        return z;
    }
};

// Grass blade / twig / root: a bent ribbon with a height along it.
struct Ribbon { float x[14], y[14], z[14], w[14]; int n = 0; };
template <class F> void ribbon(Tex& t, const Ribbon& b, F f) {
    for (int i = 0; i + 1 < b.n; ++i) {
        const float ax = b.x[i], ay = b.y[i], bx = b.x[i + 1], by = b.y[i + 1];
        const float ex = bx - ax, ey = by - ay, L2 = ex * ex + ey * ey, L = std::sqrt(std::max(L2, 1e-12f));
        const float wm = std::max(b.w[i], b.w[i + 1]);
        t.around((ax + bx) * .5f, (ay + by) * .5f, L * .5f + wm, [&](float dx, float dy, size_t o) {
            const float qx = (ax + bx) * .5f + dx - ax, qy = (ay + by) * .5f + dy - ay;
            const float s = saturate((qx * ex + qy * ey) / std::max(L2, 1e-12f));
            const float nx = qx - ex * s, ny = qy - ey * s;
            const float d = std::sqrt(nx * nx + ny * ny), w = lerp(b.w[i], b.w[i + 1], s);
            if (d > w) return;
            const float side = (ex * qy - ey * qx) < 0 ? -d : d;
            f(o, (i + s) / (b.n - 1), side / std::max(w, 1e-6f), lerp(b.z[i], b.z[i + 1], s), w);
        });
    }
}

// Four leaves out of the trees of the square. Local frame: x along the midrib
// 0..1, y across. Returns the signed margin (positive inside, in units of length)
// and vein darkness.
float leafMargin(int kind, float x, float y, float ph) {
    switch (kind) {
    case 0: {   // elm / beech: ovate, finely toothed
        if (x < 0 || x > 1) return -1;
        float w = .30f * std::pow(std::sin(kPi * std::pow(x, .82f)), .85f);
        w *= 1 - .07f * fr(x * 13 + ph);
        return w - std::fabs(y + .02f * std::sin(x * 4 + ph));
    }
    case 1: {   // pin oak: deep lobes
        if (x < 0 || x > 1) return -1;
        const float env = .40f * std::pow(std::sin(kPi * std::pow(x, .9f)), .6f);
        const float lobes = std::pow(std::fabs(std::sin(x * kPi * 3.5f + .35f)), .55f);
        return std::max(.022f, env * lerp(.18f, 1.f, lobes)) - std::fabs(y);
    }
    case 2: {   // ginkgo fan, notched
        const float dx = x + .02f, r = std::sqrt(dx * dx + y * y), a = std::atan2(y, dx);
        const float rim = .86f - .05f * std::cos(a * 9 + ph) - .22f * std::exp(-sq(a / .10f));
        const float fan = .95f - std::fabs(a);
        if (x < .02f) return .012f - std::fabs(y);
        return std::min(rim - r, fan * r);
    }
    default: {  // plane / maple: five points
        const float dx = x - .32f, r = std::sqrt(dx * dx + y * y), a = std::fabs(std::atan2(y, dx));
        float rim = 0;
        const float la[4] = { 0.f, .95f, 1.85f, 2.5f }, lr[4] = { .68f, .58f, .40f, .20f };
        for (int i = 0; i < 4; ++i) rim = std::max(rim, lr[i] * std::exp(-sq((a - la[i]) / .30f)));
        rim = std::max(rim, .22f) - .022f * std::cos(a * 26 + ph);
        if (x < 0) return x < -.35f ? -1.f : .012f - std::fabs(y);      // stalk
        return rim - r;
    }
    }
}
float leafVeins(int kind, float x, float y) {
    float v = std::exp(-sq(y / .012f));
    if (kind == 2) { const float a = std::atan2(y, x + .02f); return .5f * std::pow(std::fabs(std::cos(a * 46)), 6.f); }
    if (kind == 3) {
        const float dx = x - .05f, a = std::atan2(y, dx), r = std::sqrt(dx * dx + y * y);
        for (float k : { .55f, -.55f, 1.05f, -1.05f }) v = std::max(v, std::exp(-sq((a - k) * r / .010f)) * (dx > 0 ? 1.f : 0.f));
        return v;
    }
    const float s = fr(x * 7 - std::fabs(y) * 5.5f);
    return std::max(v, .65f * std::exp(-sq((s - .5f) / .07f)));
}

struct LeafStyle { Vec3 a, b; float rough; };
void stampLeaf(Tex& t, Rng& g, float cx, float cy, float len, float z0, const Vec3& col, const Vec3& spot, float rough, int kind) {
    const float th = g.r(0, 2 * kPi), ca = std::cos(th), sa = std::sin(th), ph = g.r(0, 6.28f);
    const float curlA = g.r(-.10f, .16f), curlB = g.r(-.22f, .32f), tiltX = g.r(-.10f, .10f), tiltY = g.r(-.10f, .10f);
    const float wav = g.r(.0f, .020f), ws = g.r(6, 13), spotAmt = g.f() < .4f ? g.r(.3f, .9f) : .1f;
    const int seed = (int)(g.next() & 0xffff);
    const float ox = -.45f;
    t.around(cx, cy, len * .95f, [&](float dx, float dy, size_t o) {
        const float lx = (dx * ca + dy * sa) / len - ox, ly = (-dx * sa + dy * ca) / len;
        const float m = leafMargin(kind, lx, ly, ph);
        if (m <= 0) return;
        const float px = lx - .45f;
        float z = z0 + len * (curlA * px * px * 2 + curlB * ly * ly * 1.6f + tiltX * px + tiltY * ly + wav * std::sin(lx * ws + ly * 9 + ph));
        const float vein = leafVeins(kind, lx, ly);
        z -= len * .006f * vein;
        z -= len * .012f * std::exp(-m / .012f);                // rim rolls under
        if (z < t.h[o]) return;
        // A leaf lying on another shades it at the edge.
        Vec3 k = lerp(col, col * .62f, vein * .75f);
        const float n = pnoise(dx * 260 + seed, dy * 260, 1 << 20, 1 << 20, seed);
        const float n2 = pnoise(dx * 55 + seed, dy * 55, 1 << 20, 1 << 20, seed + 3);
        k = k * (1 + .10f * n + .12f * n2);
        k = lerp(k, spot, saturate(spotAmt * sst(.15f, .55f, n2)));
        k = lerp(k, spot * .8f, .55f * std::exp(-m / .03f) * spotAmt);
        t.h[o] = z; t.c[o] = k; t.r[o] = rough + .05f * n; t.ao[o] = 1;
    });
}

void stampTwig(Tex& t, Rng& g, float cx, float cy, float len, float z0, const Vec3& col) {
    Ribbon b; float a = g.r(0, 2 * kPi), x = cx, y = cy; const float w = len * g.r(.010f, .017f);
    b.n = 10;
    for (int i = 0; i < b.n; ++i) {
        b.x[i] = x; b.y[i] = y; b.z[i] = z0 + len * .02f * std::sin(i * .7f); b.w[i] = w * lerp(1.f, .45f, i / 9.f);
        a += g.r(-.22f, .22f); x += std::cos(a) * len / 9; y += std::sin(a) * len / 9;
    }
    const int seed = (int)(g.next() & 0xffff);
    ribbon(t, b, [&](size_t o, float s, float q, float z, float ww) {
        const float zz = z + ww * std::sqrt(std::max(0.f, 1 - q * q)) * 1.3f;
        if (zz < t.h[o]) return;
        const float n = pnoise(s * 60 + seed, q * 2, 1 << 20, 1 << 20, seed);
        t.h[o] = zz; t.c[o] = col * (1 + .25f * n - .25f * std::fabs(q)); t.r[o] = .86f; t.ao[o] = 1;
    });
}

void stampStone(Tex& t, Rng& g, float cx, float cy, float s, float z0, float tall, const Vec3& col, float rough, float round, float sink) {
    Stone st(g, s, tall, 6 + (int)(g.f() * 3), round);
    const int seed = (int)(g.next() & 0xffff);
    const float spk = g.f();
    t.around(cx, cy, s * 1.5f, [&](float dx, float dy, size_t o) {
        const float z = st.at(dx, dy) - s * sink;
        if (z <= 0) return;
        const float zz = z0 + z;
        if (zz < t.h[o]) return;
        const float n = pnoise(dx * 900 + seed, dy * 900, 1 << 20, 1 << 20, seed);
        const float n2 = pnoise(dx * 190 + seed, dy * 190, 1 << 20, 1 << 20, seed + 5);
        Vec3 k = col * (1 + .13f * n * spk + .14f * n2);
        t.h[o] = zz + s * .012f * n; t.c[o] = k; t.r[o] = rough + .05f * n2; t.ao[o] = 1;
    });
}

// ------------------------------------------------------------- the surfaces --
void paintSoilBase(Tex& t, int seed, const Vec3& dark, const Vec3& light) {
    t.fill([&](float u, float v, float, float, size_t o) {
        const float a = fbm(u, v, 5, 5, seed), b = fbm(u, v, 40, 4, seed + 50), c = fbm(u, v, 190, 2, seed + 90);
        t.h[o] = .006f * a + .0035f * b + .0012f * c;
        Vec3 k = lerp(dark, light, saturate(.5f + .55f * a + .55f * b));
        t.c[o] = k * (1 + .22f * c + .14f * b); t.r[o] = .93f;
    });
}

Tex makeSoil() {
    Tex t("soil", 1.2f, 1.2f);
    paintSoilBase(t, 11, Vec3(.165f, .120f, .085f), Vec3(.300f, .225f, .160f));
    Rng g(101);
    for (int i = 0; i < 26000; ++i) {                              // crumbs, small to large
        const float q = g.f(), s = lerp(.0009f, .0085f, q * q * q * q), cx = g.r(0, t.Tx), cy = g.r(0, t.Ty);
        const size_t o = (size_t)wrapi((int)(cy / t.Ty * kS), kS) * kS + wrapi((int)(cx / t.Tx * kS), kS);
        const float w = g.r(.75f, 1.35f);
        const Vec3 col = lerp(Vec3(.200f, .146f, .104f), Vec3(.315f, .240f, .176f), g.f()) * w;
        const float z0 = t.h[o], e = g.r(.55f, 1.f), th = g.r(0, 3.14f), ca = std::cos(th), sa = std::sin(th);
        const int seed = (int)(g.next() & 0xffff);
        t.around(cx, cy, s * 1.35f, [&](float dx, float dy, size_t p) {
            float x = dx * ca + dy * sa, y = (-dx * sa + dy * ca) / e;
            const float n = pnoise(dx * 1.2f / s + seed, dy * 1.2f / s, 1 << 20, 1 << 20, seed);
            const float q2 = (x * x + y * y) / (s * s) + .5f * n;
            if (q2 >= 1) return;
            const float z = z0 + s * .75f * std::sqrt(1 - std::max(q2, 0.f)) - s * .18f;
            if (z < t.h[p]) return;
            t.h[p] = z; t.c[p] = col * (1 + .25f * n + .18f * (1 - std::max(q2, 0.f)));
            t.r[p] = .94f;
        });
    }
    for (int i = 0; i < 120; ++i) stampStone(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.003f, .009f), g.r(-.002f, .002f), .6f, Vec3(.40f, .37f, .33f) * g.r(.7f, 1.15f), .84f, .25f, .3f);
    for (int i = 0; i < 110; ++i) {                                // hair roots and straw
        Ribbon b; float a = g.r(0, 6.28f), x = g.r(0, t.Tx), y = g.r(0, t.Ty); const float len = g.r(.015f, .07f), w = g.r(.0004f, .0009f), z = g.r(.002f, .006f);
        b.n = 8; for (int k = 0; k < 8; ++k) { b.x[k] = x; b.y[k] = y; b.z[k] = z; b.w[k] = w; a += g.r(-.4f, .4f); x += std::cos(a) * len / 7; y += std::sin(a) * len / 7; }
        const Vec3 col = lerp(Vec3(.42f, .33f, .22f), Vec3(.58f, .50f, .36f), g.f());
        ribbon(t, b, [&](size_t o, float, float q, float zz, float ww) { const float z2 = zz + ww * std::sqrt(std::max(0.f, 1 - q * q)); if (z2 > t.h[o]) { t.h[o] = z2; t.c[o] = col * (1 - .3f * std::fabs(q)); t.r[o] = .85f; } });
    }
    return t;
}

Tex makeDirt() {                                                   // trodden flat, dusty
    Tex t("dirt", 1.6f, 1.6f);
    t.fill([&](float u, float v, float, float, size_t o) {
        const float a = fbm(u, v, 4, 5, 21), b = fbm(u, v, 26, 4, 61), c = fbm(u, v, 230, 2, 71);
        float f1, f2; int id; const float wu = u + .020f * fbm(u, v, 22, 4, 5), wv = v + .020f * fbm(u, v, 22, 4, 6);
        worley(wu, wv, 17, 31, f1, f2, id);
        const float mask = sst(.14f, .50f, fbm(u, v, 5, 3, 88));
        const float crack = (1 - sst(.012f, .05f, f2 - f1)) * mask;
        t.h[o] = .0046f * a + .0030f * b + .00075f * c + .0012f * fbm(u, v, 90, 2, 64) - .0022f * crack;
        Vec3 k = lerp(Vec3(.385f, .310f, .230f), Vec3(.545f, .460f, .360f), saturate(.5f + .7f * a + .35f * b));
        k = k * (1 + .13f * c); k = lerp(k, Vec3(.185f, .145f, .105f), crack * .50f);
        t.c[o] = k; t.r[o] = .92f + .04f * b;
    });
    Rng g(201);
    for (int i = 0; i < 9000; ++i) {                               // grit pressed into it
        const float q = g.f(), s = lerp(.0007f, .0042f, q * q * q), w = g.r(.8f, 1.25f);
        const Vec3 col = lerp(Vec3(.40f, .34f, .27f), Vec3(.60f, .55f, .47f), g.f()) * w;
        const float cx = g.r(0, t.Tx), cy = g.r(0, t.Ty);
        const size_t o = (size_t)wrapi((int)(cy / t.Ty * kS), kS) * kS + wrapi((int)(cx / t.Tx * kS), kS);
        stampStone(t, g, cx, cy, s, t.h[o] - s * .1f, .45f, col, .90f, .30f, .12f);
    }
    for (int i = 0; i < 210; ++i) {
        const float s = g.r(.005f, .013f), cx = g.r(0, t.Tx), cy = g.r(0, t.Ty);
        const size_t o = (size_t)wrapi((int)(cy / t.Ty * kS), kS) * kS + wrapi((int)(cx / t.Tx * kS), kS);
        stampStone(t, g, cx, cy, s, t.h[o], .42f, lerp(Vec3(.40f, .37f, .33f), Vec3(.60f, .55f, .48f), g.f()), .82f, .30f, .26f);
    }
    for (int i = 0; i < 70; ++i) {                                 // dead straw trodden in
        Ribbon b; float a = g.r(0, 6.28f), x = g.r(0, t.Tx), y = g.r(0, t.Ty); const float len = g.r(.015f, .05f), w = g.r(.0006f, .0012f);
        b.n = 5; for (int k = 0; k < 5; ++k) { b.x[k] = x; b.y[k] = y; b.z[k] = .004f; b.w[k] = w; a += g.r(-.2f, .2f); x += std::cos(a) * len / 4; y += std::sin(a) * len / 4; }
        const Vec3 col = lerp(Vec3(.50f, .42f, .28f), Vec3(.68f, .60f, .42f), g.f());
        ribbon(t, b, [&](size_t o, float, float q, float, float ww) { const float z2 = t.h[o] + ww * .6f; t.h[o] = std::max(t.h[o], z2); t.c[o] = lerp(t.c[o], col * (1 - .3f * std::fabs(q)), .85f); });
    }
    return t;
}

Tex makeGravel() {
    Tex t("gravel", 1.0f, 1.0f);
    paintSoilBase(t, 33, Vec3(.270f, .235f, .195f), Vec3(.420f, .375f, .315f));
    for (float& h : t.h) h -= .008f;
    Rng g(301);
    const Vec3 pal[6] = { Vec3(.520f, .505f, .480f), Vec3(.610f, .575f, .520f), Vec3(.430f, .425f, .425f),
                          Vec3(.560f, .495f, .420f), Vec3(.690f, .665f, .620f), Vec3(.345f, .335f, .330f) };
    auto layer = [&](int n, float s0, float s1, float z) {
        for (int i = 0; i < n; ++i) {
            const float s = lerp(s0, s1, g.f() * g.f());
            stampStone(t, g, g.r(0, t.Tx), g.r(0, t.Ty), s, z + g.r(-.002f, .002f), g.r(.55f, .95f),
                       pal[(int)(g.f() * 5.99f)] * g.r(.82f, 1.15f), .82f, .10f, g.r(.15f, .35f));
        }
    };
    layer(9000, .0018f, .0045f, -.0050f);
    layer(4200, .0045f, .0085f, -.0040f);
    layer(1900, .0075f, .0130f, -.0015f);
    layer(700, .0100f, .0165f, .0015f);
    layer(5200, .0012f, .0030f, .0000f);
    return t;
}

Tex makeLitter() {
    Tex t("litter", 1.4f, 1.4f);
    paintSoilBase(t, 44, Vec3(.145f, .108f, .078f), Vec3(.250f, .188f, .135f));
    Rng g(401);
    // Broken old leaf first: small dark flakes that fill the gaps.
    for (int i = 0; i < 2400; ++i) {
        const float w = g.r(.55f, 1.0f);
        stampLeaf(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.012f, .030f), g.r(.000f, .004f),
                  lerp(Vec3(.22f, .155f, .10f), Vec3(.36f, .25f, .16f), g.f()) * w, Vec3(.16f, .11f, .08f), .84f, 0);
    }
    struct P { Vec3 a, b; } pal[5] = {
        { Vec3(.400f, .278f, .175f), Vec3(.225f, .150f, .098f) }, { Vec3(.465f, .345f, .220f), Vec3(.265f, .180f, .115f) },
        { Vec3(.335f, .228f, .150f), Vec3(.185f, .128f, .090f) }, { Vec3(.520f, .410f, .235f), Vec3(.310f, .215f, .120f) },
        { Vec3(.430f, .365f, .290f), Vec3(.270f, .212f, .160f) } };
    for (int i = 0; i < 1250; ++i) {
        const P& p = pal[(int)(std::pow(g.f(), 1.35f) * 4.99f)];
        const int kind = g.f() < .40f ? 0 : g.f() < .5f ? 1 : g.f() < .45f ? 3 : 2;
        const float lift = (i / 1250.f) * .016f;
        stampLeaf(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.040f, .092f), .002f + lift + g.r(0, .004f),
                  p.a * g.r(.72f, 1.12f), p.b, .72f + g.r(0, .12f), kind);
    }
    for (int i = 0; i < 46; ++i) stampTwig(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.05f, .17f), g.r(.010f, .020f), lerp(Vec3(.27f, .20f, .14f), Vec3(.42f, .35f, .27f), g.f()));
    for (int i = 0; i < 160; ++i) stampStone(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.003f, .006f), .014f, .8f, Vec3(.33f, .23f, .14f) * g.r(.7f, 1.2f), .7f, .4f, .1f);
    return t;
}

// Short mown lawn seen from above: leaning blades over thatch and soil. What
// reads between and behind the real blades, and what the lawn IS past forty
// metres. Its colour is carried as a ratio to the tile mean in the shader.
Tex makeTurf() {
    Tex t("turf", 1.3f, 1.3f);
    paintSoilBase(t, 55, Vec3(.120f, .105f, .060f), Vec3(.215f, .185f, .110f));
    Rng g(501);
    auto blade = [&](float cx, float cy, float a, float len, float w, float z0, float z1, Vec3 base, Vec3 tip, float rough) {
        Ribbon b; b.n = 7; float x = cx, y = cy; const float turn = g.r(-.16f, .16f);
        for (int k = 0; k < 7; ++k) {
            const float s = k / 6.f;
            b.x[k] = x; b.y[k] = y; b.z[k] = lerp(z0, z1, std::sin(s * 1.9f) / std::sin(1.57f) * (s < .83f ? 1 : 1));
            b.w[k] = w * (s < .55f ? lerp(.75f, 1.f, s / .55f) : lerp(1.f, .30f, (s - .55f) / .45f));
            a += turn; x += std::cos(a) * len / 6; y += std::sin(a) * len / 6;
        }
        ribbon(t, b, [&](size_t o, float s, float q, float z, float ww) {
            const float zz = z + ww * (.55f * std::fabs(q));       // V-folded along the midrib
            if (zz < t.h[o]) return;
            t.h[o] = zz;
            Vec3 c = lerp(base, tip, sst(.0f, .8f, s));
            c = c * (1 - .16f * std::exp(-sq(q / .18f)) + .05f * std::cos(q * 16));
            t.c[o] = c; t.r[o] = rough;
        });
    };
    // thatch: last year's blades, pale, underneath everything
    for (int i = 0; i < 5200; ++i) {
        const Vec3 c = lerp(Vec3(.36f, .30f, .17f), Vec3(.55f, .48f, .30f), g.f()) * g.r(.6f, 1.f);
        blade(g.r(0, t.Tx), g.r(0, t.Ty), g.r(0, 6.28f), g.r(.02f, .055f), g.r(.0009f, .0018f), g.r(-.002f, .004f), g.r(.001f, .007f), c * .8f, c, .85f);
    }
    const int N = 30000;
    for (int i = 0; i < N; ++i) {
        const float cx = g.r(0, t.Tx), cy = g.r(0, t.Ty), u = cx / t.Tx, v = cy / t.Ty;
        const float lie = fbm(u, v, 5, 2, 515) * 5.0f;             // tufts lean together
        const float dens = fbm(u, v, 9, 3, 525);
        if (g.f() < sst(.05f, -.55f, dens) * .75f) continue;
        const float lift = (float)i / N;
        const float hue = fbm(u, v, 7, 3, 535) + .55f * g.g();
        Vec3 tip = lerp(Vec3(.300f, .420f, .130f), Vec3(.465f, .540f, .215f), saturate(.5f + .5f * hue));
        if (g.f() < .045f) tip = lerp(Vec3(.60f, .55f, .30f), Vec3(.50f, .44f, .24f), g.f());
        const Vec3 base = mulv(tip, Vec3(.58f, .58f, .52f));
        const float z = lerp(.004f, .026f, lift) * g.r(.75f, 1.2f);
        blade(cx, cy, lie + g.g() * 1.1f, g.r(.020f, .048f), g.r(.0012f, .0022f), z * .35f, z, base, tip * g.r(.84f, 1.12f), .62f);
    }
    for (int i = 0; i < 26; ++i) {                                 // a few clover leaves
        const float cx = g.r(0, t.Tx), cy = g.r(0, t.Ty);
        for (int k = 0; k < 5; ++k) {
            const float x = cx + g.g() * .018f, y = cy + g.g() * .018f, s = g.r(.0045f, .0075f), a0 = g.r(0, 6.28f), z = g.r(.018f, .028f);
            for (int j = 0; j < 3; ++j) {
                const float a = a0 + j * 2.094f, lx = x + std::cos(a) * s * .95f, ly = y + std::sin(a) * s * .95f, ca = std::cos(a), sa = std::sin(a);
                t.around(lx, ly, s * 1.2f, [&](float dx, float dy, size_t o) {
                    const float px = (dx * ca + dy * sa) / s, py = (-dx * sa + dy * ca) / s;
                    const float rr = px * px * 1.05f + py * py * 1.25f + .25f * std::exp(-sq(py / .2f)) * (px > 0 ? px : 0);
                    if (rr > 1) return; const float zz = z + s * .18f * std::fabs(py);
                    if (zz < t.h[o]) return; t.h[o] = zz;
                    const float chev = std::exp(-sq((px + .25f - std::fabs(py) * .35f) / .16f));
                    t.c[o] = lerp(Vec3(.270f, .385f, .120f), Vec3(.43f, .51f, .26f), chev * .55f) * (1 - .15f * std::exp(-sq(py / .08f))); t.r[o] = .6f;
                });
            }
        }
    }
    return t;
}

// Hexagonal asphalt blocks, eight inches across, the paving of New York parks.
// The lattice is exactly periodic over 8 x 10 blocks; the shader tints each block
// from its own cell number, so what repeats is the wear and not the colour.
Tex makeHex() {
    const float W = .200f, side = W / std::sqrt(3.f), row = side * 1.5f;
    Tex t("hexpaver", W * 8, row * 10);
    struct Cell { float tx, ty, dz, tone, warm, wear; };
    std::vector<Cell> cells(80);
    Rng g(601);
    for (Cell& c : cells) { c.tx = g.r(-.012f, .012f); c.ty = g.r(-.012f, .012f); c.dz = g.r(-.0016f, .0016f); c.tone = g.r(.90f, 1.10f); c.warm = g.r(-1, 1); c.wear = g.f(); }
    t.fill([&](float u, float v, float x, float y, size_t o) {
        // nearest hex centre
        float best = 9, bx = 0, by = 0; int bi = 0, bj = 0;
        const int j0 = (int)std::floor(y / row);
        for (int j = j0 - 1; j <= j0 + 2; ++j) {
            const float off = (j & 1) ? W * .5f : 0.f;
            const int i0 = (int)std::floor((x - off) / W);
            for (int i = i0; i <= i0 + 1; ++i) {
                const float cx = off + i * W, cy = j * row, d = sq(x - cx) + sq(y - cy);
                if (d < best) { best = d; bx = x - cx; by = y - cy; bi = i; bj = j; }
            }
        }
        const Cell& c = cells[(size_t)(wrapi(bj, 10) * 8 + wrapi(bi, 8))];
        // distance to the hex edge (pointy top)
        const float ax = std::fabs(bx), ay = std::fabs(by);
        float e = std::min(W * .5f - ax, W * .5f - (ax * .5f + ay * .8660254f));
        const float n0 = fbm(u, v, 24, 4, 611), n1 = fbm(u, v, 90, 3, 621), n2 = fbm(u, v, 420, 2, 631);
        const float chip = sst(.10f, .45f, fbm(u, v, 46, 3, 641)) * (.5f + c.wear);
        e -= .0016f + .0010f * n0 + .0055f * chip * sst(.016f, .0f, e);
        const float joint = sst(.0006f, -.0006f, e);
        const float bevel = saturate(e / .0065f);
        float h = c.dz + bx * c.tx + by * c.ty + .0011f * n0 + .00055f * n1;
        h -= .0042f * sq(1 - bevel);
        // aggregate: three sizes of stone in a dark binder, proud where it is worn
        float f1, f2; int id; worley(u, v, 190, 651, f1, f2, id);
        const float stoneA = sst(.40f, .26f, f1) * ((id & 255) < 150 ? 1.f : 0.f);
        float g1, g2; int id2; worley(u, v, 420, 661, g1, g2, id2);
        const float stoneB = sst(.42f, .26f, g1) * ((id2 & 255) < 110 ? 1.f : 0.f);
        Vec3 k = Vec3(.365f, .360f, .355f);
        k = lerp(k, Vec3(.48f, .465f, .440f) * (.78f + .5f * ((id >> 8) & 255) / 255.f), stoneA * .55f);
        k = lerp(k, Vec3(.56f, .55f, .53f) * (.65f + .6f * ((id2 >> 8) & 255) / 255.f), stoneB * .50f);
        k = mulv(k, Vec3(1 + .030f * c.warm, 1, 1 - .035f * c.warm)) * c.tone;
        k = k * (1 + .16f * n0 + .10f * n1 + .10f * n2);
        h += .00042f * stoneA + .00026f * stoneB + .00022f * n2;
        float pit = sst(.30f, .52f, fbm(u, v, 130, 2, 671)); h -= .0010f * pit; k = k * (1 - .35f * pit);
        k = lerp(k, k * 1.22f, .5f * sst(.25f, .9f, bevel) * sst(.0f, .3f, n0) * c.wear);     // feet polish the crowns
        k = k * (1 - .30f * sst(.35f, .0f, bevel));
        float r = .78f - .08f * stoneA + .05f * n1;
        // sand, soot and a little moss in the joints
        if (joint > 0) {
            const float moss = sst(.06f, .34f, fbm(u, v, 12, 3, 681));
            Vec3 jc = lerp(Vec3(.255f, .225f, .185f), Vec3(.165f, .205f, .085f), moss * .85f) * (1 + .4f * n2 + .25f * n1);
            k = lerp(k, jc, joint); h = lerp(h, -.0046f + .0022f * moss + .0009f * n2, joint); r = lerp(r, .95f, joint);
        }
        const float dust = sst(.10f, .5f, fbm(u, v, 6, 4, 691)); k = lerp(k, Vec3(.46f, .42f, .36f), dust * .16f);
        t.h[o] = h; t.c[o] = k; t.r[o] = r;
    });
    for (int i = 0; i < 420; ++i) stampStone(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.0008f, .0022f), -.0012f, .5f, Vec3(.50f, .46f, .40f) * g.r(.7f, 1.2f), .9f, .2f, .0f);
    return t;
}

// Granite setts as an ATLAS of 8 x 8 stones, each 160 x 115 mm with half a joint
// around it. The shader lays them out - rings round the fountain, courses along a
// kerb - and draws a different stone each time, so nothing repeats.
Tex makeSett() {
    Tex t("sett", .160f * 8, .115f * 8);
    struct St { float k, warm, dz, tx, ty, r0[8], crown; Vec3 base; };
    std::vector<St> st(64);
    Rng g(701);
    const Vec3 pal[5] = { Vec3(.500f, .495f, .490f), Vec3(.560f, .540f, .510f), Vec3(.430f, .430f, .440f), Vec3(.550f, .505f, .475f), Vec3(.395f, .390f, .385f) };
    for (St& s : st) { s.k = g.r(.88f, 1.12f); s.dz = g.r(-.003f, .003f); s.tx = g.r(-.035f, .035f); s.ty = g.r(-.035f, .035f); s.crown = g.r(.6f, 1.4f); s.base = pal[(int)(g.f() * 4.99f)]; for (float& q : s.r0) q = g.r(.0f, 1.f); }
    t.fill([&](float u, float v, float x, float y, size_t o) {
        const int ci = std::min(7, (int)(u * 8)), cj = std::min(7, (int)(v * 8));
        const St& s = st[(size_t)(cj * 8 + ci)];
        const float lx = (u * 8 - ci - .5f) * .160f, ly = (v * 8 - cj - .5f) * .115f;
        const float n0 = fbm(u, v, 40, 3, 711), n1 = fbm(u, v, 120, 3, 721), n2 = fbm(u, v, 420, 2, 731);
        const float wob = .0028f * fbm(u, v, 34, 2, 741) ;
        const float hx = .0748f + .0018f * s.r0[0] + wob, hy = .0524f + .0016f * s.r0[1] + wob, rad = .009f + .010f * s.r0[2];
        const float qx = std::max(std::fabs(lx) - hx + rad, 0.f), qy = std::max(std::fabs(ly) - hy + rad, 0.f);
        float e = rad - std::sqrt(qx * qx + qy * qy);
        e = std::min(e, std::min(hx - std::fabs(lx), hy - std::fabs(ly)));
        const float chip = sst(.14f, .46f, fbm(u, v, 52, 3, 751)); e -= .006f * chip * sst(.02f, .0f, e);
        const float joint = sst(.0007f, -.0007f, e);
        const float b = saturate(e / .017f), dome = 1 - sq(1 - b);
        float h = s.dz + lx * s.tx + ly * s.ty + .0085f * s.crown * dome + .0016f * n0 + .00055f * n1 + .00012f * n2;
        float f1, f2; int id; worley(u, v, 300, 761, f1, f2, id);       // feldspar, quartz, mica
        const int kind = id & 255; Vec3 k = s.base * s.k;
        if (kind < 70) k = lerp(k, Vec3(.70f, .68f, .65f), .42f * sst(.5f, .3f, f1)); else if (kind < 105) k = lerp(k, Vec3(.20f, .20f, .21f), .62f * sst(.45f, .25f, f1)); else if (kind < 135) k = lerp(k, Vec3(.62f, .52f, .46f), .35f);
        k = k * (1 + .14f * n0 + .10f * n1 + .08f * n2);
        k = lerp(k, k * 1.14f, sst(.6f, 1.f, b) * sst(-.2f, .3f, n0) * .6f);                   // polished crown
        k = k * (1 - .42f * sst(.55f, .0f, b)); float r = lerp(.80f, .60f, sst(.55f, 1.f, b)) + .06f * n1;
        if (joint > 0) {
            const float moss = sst(.02f, .30f, fbm(u, v, 14, 3, 771));
            Vec3 jc = lerp(Vec3(.235f, .205f, .165f), Vec3(.170f, .215f, .085f), moss * .8f) * (1 + .4f * n2 + .3f * n1);
            k = lerp(k, jc, joint); h = lerp(h, -.0030f + .0030f * moss + .0012f * n1, joint); r = lerp(r, .95f, joint);
        }
        t.h[o] = h; t.c[o] = k; t.r[o] = r; (void)x; (void)y;
    });
    for (int i = 0; i < 260; ++i) stampStone(t, g, g.r(0, t.Tx), g.r(0, t.Ty), g.r(.0008f, .0024f), -.0012f, .5f, Vec3(.48f, .44f, .38f) * g.r(.7f, 1.2f), .9f, .2f, .0f);
    return t;
}

void shells(Tex& t, Rng& g, int n, float z) {
    for (int i = 0; i < n; ++i) {
        const float cx = g.r(0, t.Tx), cy = g.r(0, t.Ty), s = g.r(.0025f, .0085f), th = g.r(0, 6.28f), ca = std::cos(th), sa = std::sin(th), cut = g.r(-.3f, 1.2f);
        const Vec3 col = lerp(Vec3(.80f, .75f, .68f), Vec3(.66f, .52f, .45f), g.f());
        const size_t o0 = (size_t)wrapi((int)(cy / t.Ty * kS), kS) * kS + wrapi((int)(cx / t.Tx * kS), kS); const float z0 = t.h[o0] + z;
        t.around(cx, cy, s * 1.2f, [&](float dx, float dy, size_t o) {
            const float x = (dx * ca + dy * sa) / s, y = (-dx * sa + dy * ca) / s, r = std::sqrt(x * x + y * y);
            if (r > 1 || x > cut) return;
            const float a = std::atan2(y, x + 1.1f), zz = z0 + s * .34f * (1 - r * r) + s * .03f * std::cos(a * 26);
            if (zz < t.h[o]) return;
            t.h[o] = zz; t.c[o] = col * (.92f + .10f * std::cos(a * 26) + .06f * std::cos(r * 22)); t.r[o] = .5f;
        });
    }
}

Tex makeSandDry() {
    Tex t("sand_dry", 1.8f, 1.8f);
    t.fill([&](float u, float v, float, float, size_t o) {
        const float a = fbm(u, v, 3, 4, 81), b = fbm(u, v, 14, 4, 82), g = fbm(u, v, 340, 2, 83), g2 = hf((int)(u * kS) / 2, (int)(v * kS) / 2, 84);
        const float warp = .045f * fbm(u, v, 3, 2, 85) + .006f * fbm(u, v, 12, 2, 86);
        const float p = fr((v + warp * 1.6f) * 21.f), rip = p < .66f ? sst(0, .66f, p) : sst(1, .66f, p);
        const float rm = sst(-.45f, .30f, fbm(u, v, 3, 2, 87));
        t.h[o] = .0075f * a + .0032f * b + .0046f * rip * rm + .00055f * g;
        Vec3 k = lerp(Vec3(.625f, .540f, .405f), Vec3(.755f, .675f, .535f), saturate(.5f + .45f * a + .25f * b + .20f * (rip - .5f) * rm));
        k = k * (1 + .09f * g + .11f * (g2 - .5f)); if (g2 > .985f) k = k * .55f; else if (g2 < .02f) k = k * 1.18f;
        t.c[o] = k; t.r[o] = .93f;
    });
    Rng g(801); shells(t, g, 60, .0002f);
    for (int i = 0; i < 90; ++i) { const float cx = g.r(0, t.Tx), cy = g.r(0, t.Ty); const size_t o = (size_t)wrapi((int)(cy / t.Ty * kS), kS) * kS + wrapi((int)(cx / t.Tx * kS), kS); stampStone(t, g, cx, cy, g.r(.0015f, .0060f), t.h[o], .5f, Vec3(.55f, .50f, .44f) * g.r(.6f, 1.2f), .8f, .3f, .2f); }
    return t;
}
Tex makeSandWet() {
    Tex t("sand_wet", 1.8f, 1.8f);
    t.fill([&](float u, float v, float, float, size_t o) {
        const float a = fbm(u, v, 3, 4, 91), b = fbm(u, v, 16, 3, 92), g = fbm(u, v, 340, 2, 93), g2 = hf((int)(u * kS) / 2, (int)(v * kS) / 2, 94);
        // backwash rills: fine branching lines that run down the beach
        const float w = fbm(u, v, 6, 3, 95); const float rl = std::fabs(fbm(u + .08f * w, v * .5f, 18, 3, 96)); const float rill = sst(.10f, .0f, rl) * sst(-.1f, .4f, fbm(u, v, 3, 2, 97));
        t.h[o] = .0040f * a + .0010f * b + .00030f * g - .0014f * rill;
        Vec3 k = lerp(Vec3(.430f, .360f, .265f), Vec3(.560f, .480f, .365f), saturate(.5f + .5f * a + .3f * b)); k = k * (1 + .06f * g + .08f * (g2 - .5f) - .10f * rill); if (g2 > .985f) k = k * .6f;
        t.c[o] = k; t.r[o] = .62f + .06f * b;
    });
    Rng g(901); shells(t, g, 110, .0002f);
    for (int i = 0; i < 260; ++i) { const float cx = g.r(0, t.Tx), cy = g.r(0, t.Ty); const size_t o = (size_t)wrapi((int)(cy / t.Ty * kS), kS) * kS + wrapi((int)(cx / t.Tx * kS), kS); stampStone(t, g, cx, cy, g.r(.0015f, .0085f), t.h[o], .5f, lerp(Vec3(.30f, .29f, .28f), Vec3(.58f, .52f, .45f), g.f()), .5f, .4f, .25f); }
    return t;
}

// ------------------------------------------------------------------ output ---
uint32_t crcT[256];
void crcInit() { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; crcT[n] = c; } }
void pngOut(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) { printf("cannot write %s\n", path.c_str()); return; }
    auto be = [](uint32_t v, uint8_t* b) { b[0] = (uint8_t)(v >> 24); b[1] = (uint8_t)(v >> 16); b[2] = (uint8_t)(v >> 8); b[3] = (uint8_t)v; };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) {
        uint8_t b[4]; be((uint32_t)d.size(), b); fwrite(b, 1, 4, f); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f);
        uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = crcT[(c ^ (uint8_t)t[i]) & 255] ^ (c >> 8); for (uint8_t q : d) c = crcT[(c ^ q) & 255] ^ (c >> 8);
        be(c ^ 0xffffffffu, b); fwrite(b, 1, 4, f); };
    const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<uint8_t> hd(13); be((uint32_t)w, &hd[0]); be((uint32_t)h, &hd[4]); hd[8] = 8; hd[9] = (uint8_t)(ch == 3 ? 2 : 0); chunk("IHDR", hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h * (w * ch + 1)); for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin() + (size_t)y * w * ch, px.begin() + (size_t)(y + 1) * w * ch); }
    std::vector<uint8_t> z; z.reserve(raw.size() + raw.size() / 60000 * 5 + 64); z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) { const size_t n = std::min<size_t>(65535, raw.size() - o); z.push_back(o + n >= raw.size()); z.push_back((uint8_t)(n & 255)); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)(~n & 255)); z.push_back((uint8_t)((~n >> 8) & 255)); z.insert(z.end(), raw.begin() + (ptrdiff_t)o, raw.begin() + (ptrdiff_t)(o + n)); for (size_t i = o; i < o + n; ++i) { a = (a + raw[i]) % 65521; b2 = (b2 + a) % 65521; } o += n; }
    z.resize(z.size() + 4); be((b2 << 16) | a, &z[z.size() - 4]); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
void bmpOut(const std::string& path, int w, int h, const std::vector<Vec3>& px) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) return; const int pad = (4 - (w * 3 & 3)) & 3; const uint32_t img = (uint32_t)((w * 3 + pad) * h); uint8_t hd[54] = {};
    hd[0] = 'B'; hd[1] = 'M'; auto p4 = [&](int o, uint32_t v) { memcpy(hd + o, &v, 4); }; p4(2, 54 + img); p4(10, 54); p4(14, 40); p4(18, (uint32_t)w); p4(22, (uint32_t)h); hd[26] = 1; hd[28] = 24; fwrite(hd, 1, 54, f);
    for (int y = h - 1; y >= 0; --y) { for (int x = 0; x < w; ++x) { const Vec3& c = px[(size_t)y * w + x]; uint8_t b[3] = { (uint8_t)clampf(c.z * 255 + .5f, 0, 255), (uint8_t)clampf(c.y * 255 + .5f, 0, 255), (uint8_t)clampf(c.x * 255 + .5f, 0, 255) }; fwrite(b, 1, 3, f); } for (int i = 0; i < pad; ++i) fputc(0, f); }
    fclose(f);
}
float toLin(float v) { return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); }
float toS(float v) { v = saturate(v); return v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f; }

void write(Tex& t, const std::string& out) {
    const int N = kOut, K = kS / kOut; const size_t T = (size_t)N * N;
    std::vector<float> H(T), R(T), A(T, 1.f), NX(T), NY(T); std::vector<Vec3> C(T);
    const float ex = t.Tx / kS, ey = t.Ty / kS;
    float lo = 1e9f, hi = -1e9f; { std::vector<float> s; for (size_t i = 0; i < t.h.size(); i += 37) s.push_back(t.h[i]); std::sort(s.begin(), s.end()); lo = s[s.size() / 500]; hi = s[s.size() - 1 - s.size() / 500]; }
    par(N, [&](int y) { for (int x = 0; x < N; ++x) {
        float h = 0, r = 0, nx = 0, ny = 0; Vec3 c(0, 0, 0);
        for (int j = 0; j < K; ++j) for (int i = 0; i < K; ++i) {
            const int X = x * K + i, Y = y * K + j; const size_t o = (size_t)Y * kS + X;
            h += t.h[o]; r += t.r[o]; c = c + Vec3(toLin(saturate(t.c[o].x)), toLin(saturate(t.c[o].y)), toLin(saturate(t.c[o].z)));
            float gx = (t.h[(size_t)Y * kS + wrapi(X + 1, kS)] - t.h[(size_t)Y * kS + wrapi(X - 1, kS)]) / (2 * ex);
            float gy = (t.h[(size_t)wrapi(Y + 1, kS) * kS + X] - t.h[(size_t)wrapi(Y - 1, kS) * kS + X]) / (2 * ey);
            const float g = std::sqrt(gx * gx + gy * gy), m = 2.2f; if (g > m) { gx *= m / g; gy *= m / g; }
            const float il = 1 / std::sqrt(1 + gx * gx + gy * gy); nx += -gx * il; ny += -gy * il; }
        const float q = 1.f / (K * K); const size_t o = (size_t)y * N + x; H[o] = h * q; R[o] = r * q; C[o] = c * q; NX[o] = nx * q; NY[o] = ny * q; } });
    const float px = t.Tx / N, py = t.Ty / N;
    par(N, [&](int y) { for (int x = 0; x < N; ++x) {                   // horizon occlusion, 12 ways out to ~3 cm
        const float h0 = H[(size_t)y * N + x]; float acc = 0;
        for (int d = 0; d < 12; ++d) { const float a = 2 * kPi * (d + .5f * ((x ^ y) & 1)) / 12, ca = std::cos(a), sa = std::sin(a); float mx = 0;
            for (int s = 1; s <= 9; ++s) { const float rr = .0011f * s * (1 + s * .22f); const int X = wrapi((int)std::lround(x + ca * rr / px), N), Y = wrapi((int)std::lround(y + sa * rr / py), N); const float dh = H[(size_t)Y * N + X] - h0; if (dh > 0) mx = std::max(mx, dh / std::sqrt(dh * dh + rr * rr)); }
            acc += mx; }
        A[(size_t)y * N + x] = 1 - acc / 12; } });
    const std::string dir = out + "\\" + t.name; _mkdir(out.c_str()); _mkdir(dir.c_str());
    std::vector<uint8_t> c(T * 3), n(T * 3), r(T), a(T), h(T); auto u8 = [](float v) { return (uint8_t)clampf(v * 255 + .5f, 0, 255); };
    double mr = 0, mg = 0, mb = 0;
    for (size_t i = 0; i < T; ++i) {
        const float ao = saturate(lerp(1.f, A[i], 1.15f)); const Vec3 k = C[i] * lerp(1.f, ao, .28f); mr += k.x; mg += k.y; mb += k.z;
        c[i * 3] = u8(toS(k.x)); c[i * 3 + 1] = u8(toS(k.y)); c[i * 3 + 2] = u8(toS(k.z));
        n[i * 3] = u8(NX[i] * .5f + .5f); n[i * 3 + 1] = u8(NY[i] * .5f + .5f); n[i * 3 + 2] = u8(std::sqrt(saturate(1 - NX[i] * NX[i] - NY[i] * NY[i])) * .5f + .5f);
        r[i] = u8(clampf(R[i], .05f, 1.f)); a[i] = u8(ao); h[i] = u8((H[i] - lo) / std::max(1e-6f, hi - lo)); }
    const std::string p = dir + "\\" + t.name; pngOut(p + "_Color.png", N, N, 3, c); pngOut(p + "_NormalDX.png", N, N, 3, n); pngOut(p + "_Roughness.png", N, N, 1, r); pngOut(p + "_AmbientOcclusion.png", N, N, 1, a); pngOut(p + "_Height.png", N, N, 1, h);
    printf("%-10s tile %.4f x %.4f m  height %.4f .. %.4f (range %.4f)  mean linear %.4f %.4f %.4f\n", t.name.c_str(), t.Tx, t.Ty, lo, hi, hi - lo, mr / T, mg / T, mb / T); fflush(stdout);
    // a lit look at it, two tiles across, for the eye only
    { const std::string sd = out + "\\_sheet"; _mkdir(sd.c_str()); std::vector<Vec3> img(T); const Vec3 L = normalize(Vec3(-.55f, -.40f, .72f));
      for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { const size_t o = (size_t)wrapi(y + N / 3, N) * N + wrapi(x + N / 3, N); const float z = std::sqrt(saturate(1 - NX[o] * NX[o] - NY[o] * NY[o])); const float d = saturate(NX[o] * L.x + NY[o] * L.y + z * L.z); const Vec3 k = C[o] * ((d * 1.35f + .42f) * lerp(.35f, 1.f, A[o])); img[(size_t)y * N + x] = Vec3(toS(k.x), toS(k.y), toS(k.z)); }
      bmpOut(sd + "\\" + t.name + ".bmp", N, N, img); }
}

} // namespace

int main(int argc, char** argv) {
    crcInit();
    const std::string out = argc > 1 ? argv[1] : "ground_tex";
    struct { const char* n; Tex (*f)(); } all[] = { { "soil", makeSoil }, { "dirt", makeDirt }, { "gravel", makeGravel }, { "litter", makeLitter }, { "turf", makeTurf },
        { "hexpaver", makeHex }, { "sett", makeSett }, { "sand_dry", makeSandDry }, { "sand_wet", makeSandWet } };
    for (auto& a : all) {
        bool want = argc <= 2; for (int i = 2; i < argc; ++i) if (!strcmp(argv[i], a.n)) want = true;
        if (!want) continue; Tex t = a.f(); write(t, out);
    }
    return 0;
}
