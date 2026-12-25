// util.h - noise, images, mips, block compression and file output for the
// tree generator. Everything here is offline: the game only reads the results.
#pragma once
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#include <atomic>
#include <thread>
#include <chrono>
#include "../../src/core/Math.h"
using namespace pm;

static const float kPi = 3.14159265f;
inline float sst(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float fr(float x) { return x - std::floor(x); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline Vec3 mixv(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
inline float sqr(float x) { return x * x; }
inline double nowSec() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

static const int kThreads = std::max(1u, std::thread::hardware_concurrency());
template <class F> void par(int n, F f) {
    std::atomic<int> k(0);
    std::vector<std::thread> t;
    for (int i = 0; i < kThreads; ++i) t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } });
    for (auto& x : t) x.join();
}

// ------------------------------------------------------------------ random --
inline uint32_t hash3(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
inline float hashf(int x, int y, int z) { return (float)(hash3(x, y, z) & 0xffffff) / (float)0xffffff; }
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed * 2654435761u + 12345u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (float)(next() >> 8) / 16777216.0f; }
    float r(float a, float b) { return a + (b - a) * f(); }
    float g() { return (f() + f() + f() - 1.5f) / 1.5f; }        // soft -1..1
    Vec3 dir() { float z = r(-1, 1), a = r(0, 2 * kPi), q = std::sqrt(std::max(0.f, 1 - z * z)); return Vec3(q * std::cos(a), z, q * std::sin(a)); }
};

// ------------------------------------------------------------------- noise --
inline float quint(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
inline float noise3(const Vec3& p) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float fx = p.x - x, fy = p.y - y, fz = p.z - z, u = quint(fx), v = quint(fy), w = quint(fz);
    auto g = [&](int i, int j, int k) {
        uint32_t h = hash3(x + i, y + j, z + k) & 15;
        float dx = fx - i, dy = fy - j, dz = fz - k;
        float a = h < 8 ? dx : dy, b = h < 4 ? dy : ((h == 12 || h == 14) ? dx : dz);
        return ((h & 1) ? -a : a) + ((h & 2) ? -b : b);
    };
    return lerpf(lerpf(lerpf(g(0,0,0), g(1,0,0), u), lerpf(g(0,1,0), g(1,1,0), u), v),
                 lerpf(lerpf(g(0,0,1), g(1,0,1), u), lerpf(g(0,1,1), g(1,1,1), u), v), w);
}
inline float fbm3(Vec3 p, int o) { float s = 0, a = .5f; for (int i = 0; i < o; ++i) { s += a * noise3(p); p = p * 2.03f + Vec3(17.1f, 3.7f, 9.2f); a *= .5f; } return s; }
inline int wrapi(int a, int n) { int r = a % n; return r < 0 ? r + n : r; }
// Periodic 2D gradient noise: x in [0,px), y in [0,py) lattice cells, tiles.
inline float pn(float x, float y, int px, int py, int seed) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy, u = quint(fx), v = quint(fy);
    auto g = [&](int i, int j) {
        float a = 2 * kPi * hashf(wrapi(ix + i, px), wrapi(iy + j, py), seed);
        return std::cos(a) * (fx - i) + std::sin(a) * (fy - j);
    };
    return 1.41f * lerpf(lerpf(g(0,0), g(1,0), u), lerpf(g(0,1), g(1,1), u), v);
}
inline float pf(float x, float y, int px, int py, int seed, int oct) {
    float s = 0, a = .5f;
    for (int i = 0; i < oct; ++i) { s += a * pn(x, y, px, py, seed + i * 31); x *= 2; y *= 2; px *= 2; py *= 2; a *= .5f; }
    return s;
}
struct Cell { float f1, f2; int id; float cx, cy; };
inline Cell pw(float x, float y, int px, int py, int seed, float jitter = .9f) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y); Cell c; c.f1 = c.f2 = 9; c.id = 0; c.cx = c.cy = 0;
    for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) {
        int a = wrapi(ix + i, px), b = wrapi(iy + j, py);
        float qx = ix + i + .5f + jitter * (hashf(a, b, seed) - .5f), qy = iy + j + .5f + jitter * (hashf(a, b, seed + 7) - .5f);
        float d = std::sqrt(sqr(qx - x) + sqr(qy - y));
        if (d < c.f1) { c.f2 = c.f1; c.f1 = d; c.id = (int)(hash3(a, b, seed + 13) & 0x7fffffff); c.cx = qx; c.cy = qy; } else if (d < c.f2) c.f2 = d;
    }
    return c;
}
inline float idf(int id, int k) { return hashf(id, k, 77); }

// ------------------------------------------------------------------ images --
struct Img {
    int w = 0, h = 0, ch = 0; std::vector<float> d;
    Img() {}
    Img(int W, int H, int C, float v = 0) : w(W), h(H), ch(C), d((size_t)W * H * C, v) {}
    float* px(int x, int y) { return &d[((size_t)y * w + x) * ch]; }
    const float* px(int x, int y) const { return &d[((size_t)y * w + x) * ch]; }
};
inline float toLin(float s) { return s <= .04045f ? s / 12.92f : std::pow((s + .055f) / 1.055f, 2.4f); }
inline float toSrgb(float l) { l = saturate(l); return l <= .0031308f ? l * 12.92f : 1.055f * std::pow(l, 1 / 2.4f) - .055f; }
inline uint8_t u8(float v) { return (uint8_t)clampf(v * 255 + .5f, 0, 255); }

// 2x box. Straight average of every channel.
inline Img half(const Img& a) {
    Img o(std::max(1, a.w / 2), std::max(1, a.h / 2), a.ch);
    for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) for (int c = 0; c < a.ch; ++c) {
        int x0 = std::min(a.w - 1, x * 2), x1 = std::min(a.w - 1, x * 2 + 1), y0 = std::min(a.h - 1, y * 2), y1 = std::min(a.h - 1, y * 2 + 1);
        o.px(x, y)[c] = .25f * (a.px(x0, y0)[c] + a.px(x1, y0)[c] + a.px(x0, y1)[c] + a.px(x1, y1)[c]);
    }
    return o;
}
// 2x box with the colour weighted by channel 3 (coverage).
inline Img halfAlpha(const Img& a) {
    Img o(std::max(1, a.w / 2), std::max(1, a.h / 2), a.ch);
    for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) {
        int xs[2] = { std::min(a.w - 1, x * 2), std::min(a.w - 1, x * 2 + 1) }, ys[2] = { std::min(a.h - 1, y * 2), std::min(a.h - 1, y * 2 + 1) };
        float w = 0, al = 0, c[8] = {}, u[8] = {};
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) { const float* p = a.px(xs[i], ys[j]); w += p[3]; al += p[3]; for (int k = 0; k < a.ch; ++k) { c[k] += p[k] * p[3]; u[k] += p[k]; } }
        float* q = o.px(x, y);
        for (int k = 0; k < a.ch; ++k) q[k] = w > 1e-4f ? c[k] / w : u[k] * .25f;
        q[3] = al * .25f;
    }
    return o;
}
inline float coverage(const Img& a, float scale) { size_t n = 0, T = (size_t)a.w * a.h; for (size_t i = 0; i < T; ++i) if (a.d[i * a.ch + 3] * scale > .5f) ++n; return (float)n / T; }

// Fill the colour of uncovered texels from their neighbours, so neither the
// mips nor the block compressor ever mix in the background.
inline void dilate(Img& a) {
    std::vector<Img> pyr; pyr.push_back(a);
    for (size_t i = 0; i < a.d.size(); i += a.ch) pyr[0].d[i + 3] = a.d[i + 3] > .02f ? 1.f : 0.f;
    while (pyr.back().w > 1 || pyr.back().h > 1) {
        Img h = halfAlpha(pyr.back()); for (size_t i = 0; i < h.d.size(); i += h.ch) h.d[i + 3] = h.d[i + 3] > 0 ? 1.f : 0.f; pyr.push_back(h);
    }
    for (int l = (int)pyr.size() - 2; l >= 0; --l) {
        Img& f = pyr[l]; const Img& c = pyr[l + 1];
        for (int y = 0; y < f.h; ++y) for (int x = 0; x < f.w; ++x) { float* p = f.px(x, y); if (p[3] > 0) continue; const float* q = c.px(std::min(c.w - 1, x / 2), std::min(c.h - 1, y / 2)); for (int k = 0; k < f.ch; ++k) if (k != 3) p[k] = q[k]; p[3] = 1; }
    }
    for (size_t i = 0; i < a.d.size(); i += a.ch) for (int k = 0; k < a.ch; ++k) if (k != 3) a.d[i + k] = pyr[0].d[i + k];
}

// --------------------------------------------------------------------- png --
// Stored deflate blocks; pack.js recompresses them afterwards.
inline void pngOut(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) { printf("cannot write %s\n", path.c_str()); return; }
    static uint32_t T[256]; static bool init = false; if (!init) { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; T[n] = c; } init = true; }
    auto be = [](uint32_t v, uint8_t* b) { b[0] = v >> 24; b[1] = v >> 16; b[2] = v >> 8; b[3] = v; };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { uint8_t b[4]; be((uint32_t)d.size(), b); fwrite(b, 1, 4, f); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f); uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = T[(c ^ (uint8_t)t[i]) & 255] ^ (c >> 8); for (uint8_t x : d) c = T[(c ^ x) & 255] ^ (c >> 8); be(c ^ 0xffffffffu, b); fwrite(b, 1, 4, f); };
    const uint8_t sig[8] = { 137,80,78,71,13,10,26,10 }; fwrite(sig, 1, 8, f);
    std::vector<uint8_t> hd(13); be(w, &hd[0]); be(h, &hd[4]); hd[8] = 8; hd[9] = ch == 4 ? 6 : ch == 3 ? 2 : 0; chunk("IHDR", hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h * (w * ch + 1)); for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin() + (size_t)y * w * ch, px.begin() + (size_t)(y + 1) * w * ch); }
    std::vector<uint8_t> z; z.reserve(raw.size() + raw.size() / 60000 * 5 + 64); z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) { size_t n = std::min<size_t>(65535, raw.size() - o); z.push_back(o + n >= raw.size()); z.push_back(n & 255); z.push_back((uint8_t)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + o, raw.begin() + o + n); for (size_t i = 0; i < n; ++i) { a = (a + raw[o + i]) % 65521; b2 = (b2 + a) % 65521; } o += n; }
    z.resize(z.size() + 4); be((b2 << 16) | a, &z[z.size() - 4]); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
// channels from..from+n of an image, already in file space (0..1)
inline void pngChannels(const std::string& path, const Img& a, int from, int n) {
    std::vector<uint8_t> p((size_t)a.w * a.h * n);
    for (size_t i = 0; i < (size_t)a.w * a.h; ++i) for (int c = 0; c < n; ++c) p[i * n + c] = u8(a.d[i * a.ch + from + c]);
    pngOut(path, a.w, a.h, n, p);
}

// ------------------------------------------------------- block compression --
inline void bc4Block(const uint8_t v[16], uint8_t out[8]) {
    int lo = 255, hi = 0; for (int i = 0; i < 16; ++i) { lo = std::min<int>(lo, v[i]); hi = std::max<int>(hi, v[i]); }
    out[0] = (uint8_t)hi; out[1] = (uint8_t)lo; uint64_t bits = 0;
    if (hi > lo) for (int i = 0; i < 16; ++i) {
        int t = ((v[i] - lo) * 14 + (hi - lo)) / (2 * (hi - lo));      // 0..7, 7 = hi
        static const int map[8] = { 1, 7, 6, 5, 4, 3, 2, 0 }; bits |= (uint64_t)map[t] << (3 * i);
    }
    for (int i = 0; i < 6; ++i) out[2 + i] = (uint8_t)(bits >> (8 * i));
}
inline uint16_t to565(const float c[3]) { int r = (int)clampf(c[0] * 31 / 255 + .5f, 0, 31), g = (int)clampf(c[1] * 63 / 255 + .5f, 0, 63), b = (int)clampf(c[2] * 31 / 255 + .5f, 0, 31); return (uint16_t)((r << 11) | (g << 5) | b); }
inline void from565(uint16_t v, float c[3]) { int r = v >> 11, g = (v >> 5) & 63, b = v & 31; c[0] = (float)((r << 3) | (r >> 2)); c[1] = (float)((g << 2) | (g >> 4)); c[2] = (float)((b << 3) | (b >> 2)); }
// Principal axis fit, then one least-squares refinement of the end points.
inline void bc1Block(const uint8_t rgb[48], uint8_t out[8]) {
    float m[3] = {}, p[16][3]; for (int i = 0; i < 16; ++i) for (int c = 0; c < 3; ++c) { p[i][c] = rgb[i * 3 + c]; m[c] += p[i][c] / 16; }
    float cv[6] = {}; for (int i = 0; i < 16; ++i) { float r = p[i][0] - m[0], g = p[i][1] - m[1], b = p[i][2] - m[2]; cv[0] += r * r; cv[1] += r * g; cv[2] += r * b; cv[3] += g * g; cv[4] += g * b; cv[5] += b * b; }
    float ax[3] = { .577f, .577f, .577f }; for (int k = 0; k < 6; ++k) { float a = ax[0] * cv[0] + ax[1] * cv[1] + ax[2] * cv[2], b = ax[0] * cv[1] + ax[1] * cv[3] + ax[2] * cv[4], c = ax[0] * cv[2] + ax[1] * cv[4] + ax[2] * cv[5]; float l = std::sqrt(a * a + b * b + c * c); if (l < 1e-6f) break; ax[0] = a / l; ax[1] = b / l; ax[2] = c / l; }
    float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 16; ++i) { float d = (p[i][0] - m[0]) * ax[0] + (p[i][1] - m[1]) * ax[1] + (p[i][2] - m[2]) * ax[2]; lo = std::min(lo, d); hi = std::max(hi, d); }
    float e0[3], e1[3]; for (int c = 0; c < 3; ++c) { e0[c] = m[c] + ax[c] * hi; e1[c] = m[c] + ax[c] * lo; }
    uint16_t best0 = 0, best1 = 0; uint32_t bestBits = 0; float bestErr = 1e30f;
    for (int pass = 0; pass < 3; ++pass) {
        uint16_t c0 = to565(e0), c1 = to565(e1); if (c0 < c1) std::swap(c0, c1);
        float q[4][3]; from565(c0, q[0]); from565(c1, q[1]); for (int c = 0; c < 3; ++c) { q[2][c] = (2 * q[0][c] + q[1][c]) / 3; q[3][c] = (q[0][c] + 2 * q[1][c]) / 3; }
        uint32_t bits = 0; float err = 0, A = 0, B = 0, D = 0, X[3] = {}, Y[3] = {}; static const float w0[4] = { 1, 0, 2 / 3.f, 1 / 3.f };
        for (int i = 0; i < 16; ++i) { int bi = 0; float be = 1e30f; for (int k = 0; k < (c0 == c1 ? 1 : 4); ++k) { float d = sqr(p[i][0] - q[k][0]) * .3f + sqr(p[i][1] - q[k][1]) * .6f + sqr(p[i][2] - q[k][2]) * .1f; if (d < be) { be = d; bi = k; } } bits |= (uint32_t)bi << (2 * i); err += be; float a = w0[bi], b = 1 - a; A += a * a; B += a * b; D += b * b; for (int c = 0; c < 3; ++c) { X[c] += a * p[i][c]; Y[c] += b * p[i][c]; } }
        if (err < bestErr) { bestErr = err; best0 = c0; best1 = c1; bestBits = bits; }
        float det = A * D - B * B; if (std::fabs(det) < 1e-4f) break;
        for (int c = 0; c < 3; ++c) { e0[c] = clampf((X[c] * D - Y[c] * B) / det, 0, 255); e1[c] = clampf((Y[c] * A - X[c] * B) / det, 0, 255); }
    }
    if (best0 == best1) bestBits = 0;
    out[0] = best0 & 255; out[1] = best0 >> 8; out[2] = best1 & 255; out[3] = best1 >> 8; for (int i = 0; i < 4; ++i) out[4 + i] = (uint8_t)(bestBits >> (8 * i));
}
enum Fmt { BC1 = 0, BC3 = 1, BC5 = 2 };
inline std::vector<uint8_t> encode(const std::vector<uint8_t>& rgba, int w, int h, Fmt f) {
    int bw = std::max(1, (w + 3) / 4), bh = std::max(1, (h + 3) / 4), bs = f == BC1 ? 8 : 16; std::vector<uint8_t> o((size_t)bw * bh * bs);
    par(bh, [&](int by) { for (int bx = 0; bx < bw; ++bx) {
        uint8_t rgb[48], a[16], r[16], g[16];
        for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i) { const uint8_t* p = &rgba[((size_t)std::min(h - 1, by * 4 + j) * w + std::min(w - 1, bx * 4 + i)) * 4]; int k = j * 4 + i; rgb[k * 3] = p[0]; rgb[k * 3 + 1] = p[1]; rgb[k * 3 + 2] = p[2]; a[k] = p[3]; r[k] = p[0]; g[k] = p[1]; }
        uint8_t* d = &o[((size_t)by * bw + bx) * bs];
        if (f == BC5) { bc4Block(r, d); bc4Block(g, d + 8); } else if (f == BC3) { bc4Block(a, d); bc1Block(rgb, d + 8); } else bc1Block(rgb, d);
    } });
    return o;
}

// ------------------------------------------------------------ .pmtx output --
// One file, several texture arrays: header, then slice after slice, each with
// its whole mip chain. The loader hands the blocks straight to the GPU.
struct TexOut { uint32_t dxgi, w, h, mips, slices; std::vector<uint8_t> data; };
enum { DX_BC1 = 71, DX_BC1_SRGB = 72, DX_BC3 = 77, DX_BC3_SRGB = 78, DX_BC5 = 83 };
static std::vector<TexOut> gTex;
inline void writeTex(const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) { printf("cannot write %s\n", path.c_str()); return; }
    uint32_t hd[4] = { 0x58544D50u /* PMTX */, 1u, (uint32_t)gTex.size(), 0 }; fwrite(hd, 4, 4, f);
    for (TexOut& t : gTex) { uint32_t q[8] = { t.dxgi, t.w, t.h, t.mips, t.slices, (uint32_t)t.data.size(), 0, 0 }; fwrite(q, 4, 8, f); }
    for (TexOut& t : gTex) fwrite(t.data.data(), 1, t.data.size(), f);
    size_t n = 0; for (TexOut& t : gTex) n += t.data.size(); fclose(f); printf("%s %.1f MB\n", path.c_str(), n / 1048576.0);
}
inline int mipCount(int w, int h) { int n = 1; while (w > 4 || h > 4) { w = std::max(1, w / 2); h = std::max(1, h / 2); ++n; } return n; }

// How an image of floats becomes blocks.
enum Kind { COLOUR, COLOUR_ALPHA, NORMAL2, DATA, DATA4 };
inline void addTex(const std::vector<Img>& slices, Kind k, const std::vector<Img>* alphaFrom = nullptr) {
    TexOut t; t.w = slices[0].w; t.h = slices[0].h; t.slices = (uint32_t)slices.size(); t.mips = mipCount(t.w, t.h);
    t.dxgi = k == COLOUR ? DX_BC1_SRGB : k == COLOUR_ALPHA ? DX_BC3_SRGB : k == NORMAL2 ? DX_BC5 : k == DATA ? DX_BC1 : DX_BC3;
    Fmt f = k == COLOUR || k == DATA ? BC1 : k == NORMAL2 ? BC5 : BC3; (void)alphaFrom;
    for (const Img& s0 : slices) {
        Img s = s0; float cov = k == COLOUR_ALPHA ? coverage(s, 1) : 0;
        if (k == COLOUR || k == COLOUR_ALPHA) for (size_t i = 0; i < s.d.size(); i += s.ch) for (int c = 0; c < 3; ++c) s.d[i + c] = toLin(s.d[i + c]);
        for (uint32_t m = 0; m < t.mips; ++m) {
            float sc = 1;
            if (k == COLOUR_ALPHA && m > 0 && cov > 0) { float lo = .25f, hi = 8; for (int i = 0; i < 18; ++i) { float md = std::sqrt(lo * hi); if (coverage(s, md) < cov) lo = md; else hi = md; } sc = std::sqrt(lo * hi); }
            std::vector<uint8_t> b((size_t)s.w * s.h * 4, 255);
            for (size_t i = 0; i < (size_t)s.w * s.h; ++i) {
                const float* p = &s.d[i * s.ch]; uint8_t* q = &b[i * 4];
                if (k == NORMAL2) { float x = p[0], y = p[1], z = p[2], l = std::sqrt(x * x + y * y + z * z); if (l < 1e-5f) { x = y = 0; l = 1; } q[0] = u8(x / l * .5f + .5f); q[1] = u8(y / l * .5f + .5f); }
                else if (k == COLOUR || k == COLOUR_ALPHA) { for (int c = 0; c < 3; ++c) q[c] = u8(toSrgb(p[c])); if (k == COLOUR_ALPHA) q[3] = u8(p[3] * sc); }
                else { for (int c = 0; c < std::min(s.ch, 4); ++c) q[c] = u8(p[c]); }
            }
            std::vector<uint8_t> e = encode(b, s.w, s.h, f); t.data.insert(t.data.end(), e.begin(), e.end());
            if (m + 1 < t.mips) s = k == COLOUR_ALPHA ? halfAlpha(s) : half(s);
        }
    }
    gTex.push_back(std::move(t));
}
