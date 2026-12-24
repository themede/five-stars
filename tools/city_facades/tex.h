// tex.h - periodic noise, height field baking and PNG output for the facade sets.
//
// Everything is authored on a tile: every noise here wraps, so a set repeats
// without a seam. Heights are METRES, colours are LINEAR, and a set carries one
// extra channel the engine's stock loader ignores: the colour map's alpha says
// how much of the building's own paint goes on that texel (0 = raw mortar, bare
// wood, rust; 0.3..1 = somewhere between the building's two tones).
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include "../../src/core/Math.h"
using namespace pm;

static int NT = (int)std::max(1u, std::thread::hardware_concurrency());
template <class F> void par(int n, F f) {
    std::atomic<int> k(0);
    std::vector<std::thread> t;
    for (int i = 0; i < NT; ++i)
        t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } });
    for (auto& x : t) x.join();
}

inline float fr(float x) { return x - std::floor(x); }
inline float sst(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline int   wrap(int a, int n) { a %= n; return a < 0 ? a + n : a; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float gauss(float x, float s) { return std::exp(-x * x / (s * s)); }

// ------------------------------------------------------------------ hashes ---
inline uint32_t hsh(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
inline float hf(int x, int y, int z) { return (float)(hsh(x, y, z) & 0xffffff) / (float)0xffffff; }
inline float hs(int x, int y, int z) { return hf(x, y, z) * 2 - 1; }

// ------------------------------------------------------------------- noise ---
// Gradient noise with a period of px x py lattice cells. x, y are in cells.
inline float pnoise(float x, float y, int px, int py, int seed) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    auto g = [&](int i, int j) {
        uint32_t h = hsh(wrap(ix + i, px), wrap(iy + j, py), seed);
        float a = (float)(h & 1023) * (6.2831853f / 1024.0f);
        return std::cos(a) * (fx - i) + std::sin(a) * (fy - j);
    };
    return 1.45f * lerpf(lerpf(g(0, 0), g(1, 0), u), lerpf(g(0, 1), g(1, 1), u), v);
}
// u, v in tile units 0..1; fx, fy cells per tile.
inline float pn(float u, float v, int fx, int fy, int seed) { return pnoise(u * fx, v * fy, fx, fy, seed); }
inline float pfbm(float u, float v, int fx, int fy, int oct, int seed, float gain = 0.5f) {
    float s = 0, a = 0.5f, n = 0;
    for (int i = 0; i < oct; ++i) { s += a * pn(u, v, fx, fy, seed + i * 17); n += a; a *= gain; fx *= 2; fy *= 2; }
    return s / n;
}
inline float pf(float u, float v, int f, int oct, int seed) { return pfbm(u, v, f, f, oct, seed); }
inline float ridge(float u, float v, int fx, int fy, int oct, int seed) {
    float s = 0, a = 0.5f, n = 0;
    for (int i = 0; i < oct; ++i) { s += a * (1 - std::fabs(pn(u, v, fx, fy, seed + i * 31))); n += a; a *= .5f; fx *= 2; fy *= 2; }
    return s / n;
}
struct Cell { float d1, d2, rnd, rnd2; int id; };
inline Cell worley(float u, float v, int fx, int fy, int seed, float jit = 1.0f) {
    float x = u * fx, y = v * fy; int ix = (int)std::floor(x), iy = (int)std::floor(y);
    Cell c; c.d1 = c.d2 = 9; c.rnd = c.rnd2 = 0; c.id = 0;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = wrap(ix + i, fx), b = wrap(iy + j, fy);
        float qx = ix + i + .5f + jit * (hf(a, b, seed) - .5f), qy = iy + j + .5f + jit * (hf(a, b, seed + 1) - .5f);
        float d = std::sqrt(sq(qx - x) + sq(qy - y));
        if (d < c.d1) { c.d2 = c.d1; c.d1 = d; c.rnd = hf(a, b, seed + 2); c.rnd2 = hf(a, b, seed + 3); c.id = a * 4096 + b; }
        else if (d < c.d2) c.d2 = d;
    }
    return c;
}

// --------------------------------------------------------------------- set ---
struct T { Vec3 c = Vec3(.35f, .35f, .35f); float h = 0, r = .85f, m = 0, a = 1, ao = 1; };
constexpr float kNeutral = 0.35f;      // linear; the shader divides a tintable texel by it

struct Set {
    std::string name; int N = 0; float metres = 1;
    std::vector<float> h, ao, cav;     // cav: signed, + on ridges
    std::vector<T> t;
    Set(const char* nm, int n, float m) : name(nm), N(n), metres(m), h((size_t)n * n), t((size_t)n * n) {}
    float H(int x, int y) const { return h[(size_t)wrap(y, N) * N + wrap(x, N)]; }

    void heights(const std::function<float(float, float)>& f) {
        par(N, [&](int y) { for (int x = 0; x < N; ++x) h[(size_t)y * N + x] = f((x + .5f) / N, (y + .5f) / N); });
    }
    // A separable wrapped blur, radius in texels.
    std::vector<float> blurred(float rad) const {
        int R = std::max(1, (int)(rad * 2.2f)); std::vector<float> k(2 * R + 1); float s = 0;
        for (int i = -R; i <= R; ++i) s += k[i + R] = gauss((float)i, rad);
        for (float& q : k) q /= s;
        std::vector<float> a(h.size()), b(h.size());
        par(N, [&](int y) { for (int x = 0; x < N; ++x) { float q = 0; for (int i = -R; i <= R; ++i) q += k[i + R] * h[(size_t)y * N + wrap(x + i, N)]; a[(size_t)y * N + x] = q; } });
        par(N, [&](int y) { for (int x = 0; x < N; ++x) { float q = 0; for (int i = -R; i <= R; ++i) q += k[i + R] * a[(size_t)wrap(y + i, N) * N + x]; b[(size_t)y * N + x] = q; } });
        return b;
    }
    // Horizon occlusion off the height field plus a signed cavity.
    void relief(float aoReach, float cavReach, float cavScale) {
        float px = metres / N;
        ao.assign(h.size(), 1); int steps = 6;
        par(N, [&](int y) {
            for (int x = 0; x < N; ++x) {
                float c = H(x, y), s = 0;
                for (int d = 0; d < 10; ++d) {
                    float an = 6.2831853f * (d + .5f * hf(x & 7, y & 7, 3)) / 10, dx = std::cos(an), dy = std::sin(an), mx = 0;
                    for (int k = 1; k <= steps; ++k) {
                        float r = aoReach * sq((float)k / steps) + px;
                        float q = H(x + (int)std::lround(dx * r / px), y + (int)std::lround(dy * r / px));
                        mx = std::max(mx, (q - c) / r);
                    }
                    s += 1 - mx / std::sqrt(1 + mx * mx);
                }
                ao[(size_t)y * N + x] = s / 10;
            }
        });
        std::vector<float> b = blurred(std::max(1.0f, cavReach / px));
        cav.resize(h.size());
        for (size_t i = 0; i < h.size(); ++i) cav[i] = clampf((h[i] - b[i]) / cavScale, -1, 1);
    }
    void paint(const std::function<void(float u, float v, float ao, float cav, T&)>& f) {
        par(N, [&](int y) {
            for (int x = 0; x < N; ++x) {
                size_t i = (size_t)y * N + x; T q; q.h = h[i]; q.ao = ao.empty() ? 1 : ao[i];
                f((x + .5f) / N, (y + .5f) / N, q.ao, cav.empty() ? 0 : cav[i], q); t[i] = q;
            }
        });
    }
    void write(const std::string& root, float normalGain = 1.0f) const;
};

// --------------------------------------------------------------------- png ---
inline void pngOut(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    static uint32_t crcT[256]; static bool init = false;
    if (!init) { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; crcT[n] = c; } init = true; }
    FILE* f = fopen(path.c_str(), "wb"); if (!f) { printf("cannot write %s\n", path.c_str()); return; }
    auto be = [](uint32_t v, uint8_t* b) { b[0] = (uint8_t)(v >> 24); b[1] = (uint8_t)(v >> 16); b[2] = (uint8_t)(v >> 8); b[3] = (uint8_t)v; };
    auto chunk = [&](const char* tg, const std::vector<uint8_t>& d) {
        uint8_t b[4]; be((uint32_t)d.size(), b); fwrite(b, 1, 4, f); fwrite(tg, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f);
        uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = crcT[(c ^ (uint8_t)tg[i]) & 255] ^ (c >> 8); for (uint8_t x : d) c = crcT[(c ^ x) & 255] ^ (c >> 8);
        be(c ^ 0xffffffffu, b); fwrite(b, 1, 4, f);
    };
    const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<uint8_t> hd(13); be(w, &hd[0]); be(h, &hd[4]); hd[8] = 8; hd[9] = ch == 4 ? 6 : ch == 3 ? 2 : 0; chunk("IHDR", hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h * ((size_t)w * ch + 1));
    for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin() + (size_t)y * w * ch, px.begin() + (size_t)(y + 1) * w * ch); }
    std::vector<uint8_t> z; z.reserve(raw.size() + raw.size() / 60000 * 5 + 64); z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) {
        size_t n = std::min<size_t>(65535, raw.size() - o); z.push_back(o + n >= raw.size()); z.push_back(n & 255); z.push_back((uint8_t)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
        z.insert(z.end(), raw.begin() + o, raw.begin() + o + n); for (size_t i = 0; i < n; ++i) { a = (a + raw[o + i]) % 65521; b2 = (b2 + a) % 65521; } o += n;
    }
    z.resize(z.size() + 4); be((b2 << 16) | a, &z[z.size() - 4]); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
inline float toSrgb(float l) { l = saturate(l); return l <= 0.0031308f ? l * 12.92f : 1.055f * std::pow(l, 1 / 2.4f) - 0.055f; }
inline float toLin(float s) { return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f); }
// Colours are easier to pick in sRGB; everything computes in linear.
inline Vec3 srgb(float r, float g, float b) { return Vec3(toLin(r), toLin(g), toLin(b)); }
inline uint8_t u8(float v) { return (uint8_t)clampf(v * 255 + .5f, 0, 255); }

inline void Set::write(const std::string& root, float normalGain) const {
    std::string dir = root + "\\" + name; CreateDirectoryA(root.c_str(), nullptr); CreateDirectoryA(dir.c_str(), nullptr);
    size_t C = (size_t)N * N; std::vector<uint8_t> c(C * 4), n(C * 3), r(C), m(C), o(C), d(C);
    float px = metres / N; float lo = 1e9f, hi = -1e9f;
    for (const T& q : t) { lo = std::min(lo, q.h); hi = std::max(hi, q.h); }
    float mean[3] = { 0, 0, 0 };
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
        size_t i = (size_t)y * N + x; const T& q = t[i];
        auto Q = [&](int X, int Y) { return t[(size_t)wrap(Y, N) * N + wrap(X, N)].h; };
        // Sobel: a plain difference of neighbours turns sand grain into noise.
        float gx = ((Q(x + 1, y - 1) + 2 * Q(x + 1, y) + Q(x + 1, y + 1)) - (Q(x - 1, y - 1) + 2 * Q(x - 1, y) + Q(x - 1, y + 1))) / (8 * px);
        float gy = ((Q(x - 1, y + 1) + 2 * Q(x, y + 1) + Q(x + 1, y + 1)) - (Q(x - 1, y - 1) + 2 * Q(x, y - 1) + Q(x + 1, y - 1))) / (8 * px);
        gx = clampf(gx * normalGain, -2.0f, 2.0f); gy = clampf(gy * normalGain, -2.0f, 2.0f);
        float il = 1 / std::sqrt(1 + gx * gx + gy * gy);
        // DX convention: nx = -dh/du, ny = -dh/dv, v running DOWN the image.
        n[i * 3] = u8(-gx * il * .5f + .5f); n[i * 3 + 1] = u8(-gy * il * .5f + .5f); n[i * 3 + 2] = u8(il * .5f + .5f);
        c[i * 4] = u8(toSrgb(q.c.x)); c[i * 4 + 1] = u8(toSrgb(q.c.y)); c[i * 4 + 2] = u8(toSrgb(q.c.z)); c[i * 4 + 3] = u8(q.a);
        r[i] = (uint8_t)(u8(clampf(q.r, .05f, 1)) & ~1); m[i] = u8(q.m); o[i] = (uint8_t)(u8(q.ao) & ~1); d[i] = u8((q.h - lo) / std::max(1e-6f, hi - lo));
        mean[0] += q.c.x; mean[1] += q.c.y; mean[2] += q.c.z;
    }
    std::string b = dir + "\\" + name;
    std::vector<std::function<void()>> jobs = {
        [&] { pngOut(b + "_Color.png", N, N, 4, c); }, [&] { pngOut(b + "_NormalDX.png", N, N, 3, n); },
        [&] { pngOut(b + "_Roughness.png", N, N, 1, r); }, [&] { pngOut(b + "_AmbientOcclusion.png", N, N, 1, o); },
        [&] { pngOut(b + "_Metallic.png", N, N, 1, m); }, [&] { pngOut(b + "_Displacement.png", N, N, 1, d); } };
    for (auto& j : jobs) j();
    printf("%-14s %d  %.2f m  relief %.1f mm  mean linear %.3f %.3f %.3f\n", name.c_str(), N, metres, (hi - lo) * 1000, mean[0] / C, mean[1] / C, mean[2] / C);
}
