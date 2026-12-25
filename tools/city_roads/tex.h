// tex.h - a painted texture set: height first, everything else follows from it.
// Colours are sRGB 0..1, heights are metres, all noise is periodic on the tile.
#pragma once
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <atomic>
#include <thread>
#include <functional>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "../../src/core/Math.h"
using namespace pm;

static const float kPiT = 3.14159265f;
static int THREADS = (int)std::max(1u, std::thread::hardware_concurrency());
template <class F> inline void parFor(int n, F f) {
    std::atomic<int> k(0); std::vector<std::thread> t;
    for (int i = 0; i < THREADS; ++i) t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } });
    for (auto& x : t) x.join();
}
inline float smooth(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float frac1(float x) { return x - std::floor(x); }

// ------------------------------------------------------------------ noise ---
inline uint32_t hash3(int x, int y, int s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
inline float h01(int x, int y, int s) { return (float)(hash3(x, y, s) & 0xffffff) / (float)0xffffff; }
inline int wrapi(int a, int n) { a %= n; return a < 0 ? a + n : a; }
// gradient noise on an integer lattice with periods px, py. about -0.7..0.7
inline float pn(float x, float y, int px, int py, int seed) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y); float fx = x - xi, fy = y - yi;
    float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    auto g = [&](int i, int j) {
        float a = h01(wrapi(xi + i, px), wrapi(yi + j, py), seed) * 6.2831853f;
        return std::cos(a) * (fx - i) + std::sin(a) * (fy - j);
    };
    return lerpf(lerpf(g(0, 0), g(1, 0), u), lerpf(g(0, 1), g(1, 1), u), v);
}
// x,y in 0..1 of the tile; f = cells across the tile
inline float pfbm(float x, float y, int f, int oct, int seed, float gain = 0.5f) {
    float s = 0, a = 1, n = 0; for (int i = 0; i < oct; ++i) { s += a * pn(x * f, y * f, f, f, seed + i * 31); n += a; a *= gain; f *= 2; }
    return s / n * 1.4f;
}
inline float pfbm2(float x, float y, int fx, int fy, int oct, int seed, float gain = 0.5f) {
    float s = 0, a = 1, n = 0; for (int i = 0; i < oct; ++i) { s += a * pn(x * fx, y * fy, fx, fy, seed + i * 31); n += a; a *= gain; fx *= 2; fy *= 2; }
    return s / n * 1.4f;
}
struct Wor { float f1, f2; int id; };
inline Wor pworley(float x, float y, int f, int seed, float jit = 1.f) {
    x *= f; y *= f; int xi = (int)std::floor(x), yi = (int)std::floor(y); Wor r{ 9, 9, 0 };
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int cx = wrapi(xi + i, f), cy = wrapi(yi + j, f);
        float px = xi + i + .5f + (h01(cx, cy, seed) - .5f) * jit, py = yi + j + .5f + (h01(cx, cy, seed + 7) - .5f) * jit;
        float d = std::sqrt((px - x) * (px - x) + (py - y) * (py - y));
        if (d < r.f1) { r.f2 = r.f1; r.f1 = d; r.id = cy * f + cx; } else if (d < r.f2) r.f2 = d;
    }
    return r;
}
// distance to the border between the two nearest cells, in cell units
inline float pworleyEdge(float x, float y, int f, int seed, int* id = nullptr, float jit = 1.f) {
    x *= f; y *= f; int xi = (int)std::floor(x), yi = (int)std::floor(y); float best = 9, bx = 0, by = 0; int bi = 0, bj = 0;
    auto pt = [&](int i, int j, float& px, float& py) {
        int cx = wrapi(xi + i, f), cy = wrapi(yi + j, f);
        px = xi + i + .5f + (h01(cx, cy, seed) - .5f) * jit - x; py = yi + j + .5f + (h01(cx, cy, seed + 7) - .5f) * jit - y;
    };
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { float px, py; pt(i, j, px, py); float d = px * px + py * py; if (d < best) { best = d; bx = px; by = py; bi = i; bj = j; } }
    if (id) *id = wrapi(yi + bj, f) * f + wrapi(xi + bi, f);
    float e = 9;
    for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) {
        float px, py; pt(bi + i, bj + j, px, py); float dx = px - bx, dy = py - by, l = std::sqrt(dx * dx + dy * dy); if (l < 1e-4f) continue;
        e = std::min(e, (.5f * (px + bx)) * dx / l + (.5f * (py + by)) * dy / l);
    }
    return e;
}

// ------------------------------------------------------------------- set ----
struct TexSet {
    int w = 0, h = 0; float mx = 1, my = 1;        // metres covered
    bool wrap = true;
    std::vector<Vec3> c; std::vector<float> r, m, ao, z;
    void init(int W, int H, float MX, float MY, bool wr) {
        w = W; h = H; mx = MX; my = MY; wrap = wr; size_t n = (size_t)W * H;
        c.assign(n, Vec3(.5f, .5f, .5f)); r.assign(n, .8f); m.assign(n, 0.f); ao.assign(n, 1.f); z.assign(n, 0.f);
    }
    size_t at(int x, int y) const { return (size_t)y * w + x; }
};
// paint callback: u,v in 0..1 (v down the image), x,y in metres
struct Px { Vec3 c = Vec3(.5f, .5f, .5f); float r = .8f, m = 0, z = 0, ao = 1; };
template <class F> inline void paintSet(TexSet& t, F f) {
    parFor(t.h, [&](int y) { for (int x = 0; x < t.w; ++x) { float u = (x + .5f) / t.w, v = (y + .5f) / t.h; Px p; f(u, v, p);
        size_t o = t.at(x, y); t.c[o] = p.c; t.r[o] = p.r; t.m[o] = p.m; t.z[o] = p.z; t.ao[o] = p.ao; } });
}
inline TexSet halve(const TexSet& s) {
    TexSet t; t.init(s.w / 2, s.h / 2, s.mx, s.my, s.wrap);
    parFor(t.h, [&](int y) { for (int x = 0; x < t.w; ++x) {
        Vec3 c(0, 0, 0); float r = 0, m = 0, ao = 0, z = 0;
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) { size_t o = s.at(x * 2 + i, y * 2 + j);
            Vec3 k = s.c[o]; c = c + Vec3(k.x * k.x, k.y * k.y, k.z * k.z); r += s.r[o]; m += s.m[o]; ao += s.ao[o]; z += s.z[o]; }
        size_t o = t.at(x, y); t.c[o] = Vec3(std::sqrt(c.x * .25f), std::sqrt(c.y * .25f), std::sqrt(c.z * .25f));
        t.r[o] = r * .25f; t.m[o] = m * .25f; t.ao[o] = ao * .25f; t.z[o] = z * .25f; } });
    return t;
}
inline std::vector<float> boxBlur(const std::vector<float>& a, int w, int h, int rad, bool wrap) {
    std::vector<float> b(a.size()), c(a.size()); float k = 1.f / (2 * rad + 1);
    auto ix = [&](int i, int n) { return wrap ? wrapi(i, n) : std::max(0, std::min(n - 1, i)); };
    parFor(h, [&](int y) { const float* s = &a[(size_t)y * w]; float* d = &b[(size_t)y * w]; float sum = 0; for (int i = -rad; i <= rad; ++i) sum += s[ix(i, w)];
        for (int x = 0; x < w; ++x) { d[x] = sum * k; sum += s[ix(x + rad + 1, w)] - s[ix(x - rad, w)]; } });
    parFor(w, [&](int x) { float sum = 0; for (int i = -rad; i <= rad; ++i) sum += b[(size_t)ix(i, h) * w + x];
        for (int y = 0; y < h; ++y) { c[(size_t)y * w + x] = sum * k; sum += b[(size_t)ix(y + rad + 1, h) * w + x] - b[(size_t)ix(y - rad, h) * w + x]; } });
    return c;
}
// occlusion straight from the height: how far a point sits under its surroundings
inline void heightAO(TexSet& t, float strength) {
    float texel = t.mx / t.w; int rads[4] = { 2, 5, 12, 28 }; float wt[4] = { .30f, .30f, .24f, .16f };
    std::vector<float> occ(t.z.size(), 0.f);
    for (int k = 0; k < 4; ++k) { std::vector<float> b = boxBlur(boxBlur(t.z, t.w, t.h, rads[k], t.wrap), t.w, t.h, rads[k], t.wrap);
        parFor(t.h, [&](int y) { for (int x = 0; x < t.w; ++x) { size_t o = t.at(x, y); float s = (b[o] - t.z[o]) / (rads[k] * texel); occ[o] += wt[k] * saturate(s * 1.6f); } }); }
    for (size_t o = 0; o < occ.size(); ++o) t.ao[o] *= 1.f - saturate(occ[o] * strength);
}

// ------------------------------------------------------------------- png ----
static uint32_t gCrc[256];
inline void pngWrite(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    static bool init = false; if (!init) { init = true; for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; gCrc[n] = c; } }
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) { printf("cannot write %s\n", path.c_str()); return; }
    auto be = [](uint32_t v, uint8_t* b) { b[0] = (uint8_t)(v >> 24); b[1] = (uint8_t)(v >> 16); b[2] = (uint8_t)(v >> 8); b[3] = (uint8_t)v; };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { uint8_t b[4]; be((uint32_t)d.size(), b); fwrite(b, 1, 4, f); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f);
        uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = gCrc[(c ^ (uint8_t)t[i]) & 255] ^ (c >> 8); for (uint8_t v : d) c = gCrc[(c ^ v) & 255] ^ (c >> 8); be(c ^ 0xffffffffu, b); fwrite(b, 1, 4, f); };
    const uint8_t sig[8] = { 137,80,78,71,13,10,26,10 }; fwrite(sig, 1, 8, f); std::vector<uint8_t> hd(13); be(w, &hd[0]); be(h, &hd[4]); hd[8] = 8; hd[9] = ch == 3 ? 2 : 0; chunk("IHDR", hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h * (w * ch + 1)); for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin() + (size_t)y * w * ch, px.begin() + (size_t)(y + 1) * w * ch); }
    std::vector<uint8_t> z; z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) { size_t n = std::min<size_t>(65535, raw.size() - o); z.push_back(o + n >= raw.size()); z.push_back(n & 255); z.push_back((uint8_t)(n >> 8)); z.push_back(~n & 255); z.push_back((uint8_t)(~n >> 8));
        z.insert(z.end(), raw.begin() + o, raw.begin() + o + n); for (size_t i = o; i < o + n; ++i) { a += raw[i]; if (a >= 65521) a -= 65521; b2 += a; if (b2 >= 65521) b2 -= 65521; } o += n; }
    z.resize(z.size() + 4); be((b2 << 16) | a, &z[z.size() - 4]); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
// Writes <dir>/<name>_Color.png and the rest. `zmin..zmax` is mapped to 0..255 in
// the displacement map; normals come from the real heights.
inline void writeSet(const std::string& root, const std::string& name, const TexSet& t, float zmin, float zmax, float nrmScale = 1.f) {
    std::string dir = root + "\\" + name; CreateDirectoryA(root.c_str(), nullptr); CreateDirectoryA(dir.c_str(), nullptr);
    size_t n = t.c.size(); std::vector<uint8_t> c(n * 3), nm(n * 3), r(n), m(n), o(n), d(n);
    auto u8 = [](float v) { return (uint8_t)clampf(v * 255 + .5f, 0, 255); };
    float tx = t.mx / t.w, ty = t.my / t.h; bool anyMetal = false;
    for (int y = 0; y < t.h; ++y) for (int x = 0; x < t.w; ++x) {
        size_t k = t.at(x, y); auto ix = [&](int i, int nn) { return t.wrap ? wrapi(i, nn) : std::max(0, std::min(nn - 1, i)); };
        float l = t.z[t.at(ix(x - 1, t.w), y)], rr = t.z[t.at(ix(x + 1, t.w), y)], up = t.z[t.at(x, ix(y - 1, t.h))], dn = t.z[t.at(x, ix(y + 1, t.h))];
        float gx = (rr - l) / (2 * tx) * nrmScale, gy = (dn - up) / (2 * ty) * nrmScale; gx = clampf(gx, -2.2f, 2.2f); gy = clampf(gy, -2.2f, 2.2f);
        float il = 1 / std::sqrt(1 + gx * gx + gy * gy); float nx = -gx * il, ny = -gy * il;
        nm[k * 3] = u8(nx * .5f + .5f); nm[k * 3 + 1] = u8(ny * .5f + .5f); nm[k * 3 + 2] = u8(il * .5f + .5f);
        c[k * 3] = u8(clampf(t.c[k].x, .01f, .97f)); c[k * 3 + 1] = u8(clampf(t.c[k].y, .01f, .97f)); c[k * 3 + 2] = u8(clampf(t.c[k].z, .01f, .97f));
        r[k] = u8(clampf(t.r[k], .05f, 1)); m[k] = u8(saturate(t.m[k])); if (m[k]) anyMetal = true; o[k] = u8(saturate(t.ao[k])); d[k] = u8(saturate((t.z[k] - zmin) / (zmax - zmin)));
    }
    std::string p = dir + "\\" + name; (void)anyMetal;
    pngWrite(p + "_Color.png", t.w, t.h, 3, c); pngWrite(p + "_NormalDX.png", t.w, t.h, 3, nm); pngWrite(p + "_Roughness.png", t.w, t.h, 1, r);
    pngWrite(p + "_Metallic.png", t.w, t.h, 1, m); pngWrite(p + "_AmbientOcclusion.png", t.w, t.h, 1, o); pngWrite(p + "_Displacement.png", t.w, t.h, 1, d);
    double s = 0, zr[2] = { 1e9, -1e9 }; for (size_t k = 0; k < n; ++k) { s += std::pow(t.c[k].y, 2.2); zr[0] = std::min(zr[0], (double)t.z[k]); zr[1] = std::max(zr[1], (double)t.z[k]); }
    printf("%-16s %dx%d  mean linear %.3f  height %.2f..%.2f mm\n", name.c_str(), t.w, t.h, s / n, zr[0] * 1000, zr[1] * 1000); fflush(stdout);
}

// ------------------------------------------------------------ stroke font ---
// Capital letters as strokes on a 4 x 6 grid: cast lettering, not pixels.
struct Seg { float x0, y0, x1, y1; };
inline const std::vector<Seg>& glyphSegs(char ch) {
    static std::vector<Seg> F[128]; static bool init = false;
    if (!init) { init = true;
        auto set = [&](char c, std::initializer_list<Seg> s) { F[(int)c] = s; };
        set('A', {{0,0,2,6},{2,6,4,0},{.8f,2.2f,3.2f,2.2f}}); set('B', {{0,0,0,6},{0,6,2.6f,6},{2.6f,6,3.4f,5.2f},{3.4f,5.2f,3.4f,4},{3.4f,4,2.6f,3.2f},{2.6f,3.2f,0,3.2f},{2.6f,3.2f,3.9f,2.2f},{3.9f,2.2f,3.9f,1},{3.9f,1,2.8f,0},{2.8f,0,0,0}});
        set('C', {{4,4.8f,3,6},{3,6,1,6},{1,6,0,4.8f},{0,4.8f,0,1.2f},{0,1.2f,1,0},{1,0,3,0},{3,0,4,1.2f}}); set('D', {{0,0,0,6},{0,6,2.6f,6},{2.6f,6,4,4.6f},{4,4.6f,4,1.4f},{4,1.4f,2.6f,0},{2.6f,0,0,0}});
        set('E', {{4,6,0,6},{0,6,0,0},{0,0,4,0},{0,3.1f,3,3.1f}}); set('F', {{4,6,0,6},{0,6,0,0},{0,3.1f,3,3.1f}});
        set('G', {{4,4.8f,3,6},{3,6,1,6},{1,6,0,4.8f},{0,4.8f,0,1.2f},{0,1.2f,1,0},{1,0,3,0},{3,0,4,1.2f},{4,1.2f,4,2.8f},{4,2.8f,2.3f,2.8f}}); set('H', {{0,0,0,6},{4,0,4,6},{0,3,4,3}});
        set('I', {{2,0,2,6}}); set('K', {{0,0,0,6},{4,6,0,2.6f},{1.3f,3.7f,4,0}}); set('L', {{0,6,0,0},{0,0,4,0}}); set('M', {{0,0,0,6},{0,6,2,2.6f},{2,2.6f,4,6},{4,6,4,0}});
        set('N', {{0,0,0,6},{0,6,4,0},{4,0,4,6}}); set('O', {{1,6,3,6},{3,6,4,4.8f},{4,4.8f,4,1.2f},{4,1.2f,3,0},{3,0,1,0},{1,0,0,1.2f},{0,1.2f,0,4.8f},{0,4.8f,1,6}});
        set('P', {{0,0,0,6},{0,6,2.8f,6},{2.8f,6,4,5},{4,5,4,3.8f},{4,3.8f,2.8f,2.8f},{2.8f,2.8f,0,2.8f}}); set('R', {{0,0,0,6},{0,6,2.8f,6},{2.8f,6,4,5},{4,5,4,3.8f},{4,3.8f,2.8f,2.8f},{2.8f,2.8f,0,2.8f},{2,2.8f,4,0}});
        set('S', {{4,5,3,6},{3,6,1,6},{1,6,0,5},{0,5,0,4},{0,4,1,3.2f},{1,3.2f,3,2.8f},{3,2.8f,4,2},{4,2,4,1},{4,1,3,0},{3,0,1,0},{1,0,0,1}}); set('T', {{0,6,4,6},{2,6,2,0}});
        set('U', {{0,6,0,1.2f},{0,1.2f,1,0},{1,0,3,0},{3,0,4,1.2f},{4,1.2f,4,6}}); set('V', {{0,6,2,0},{2,0,4,6}}); set('W', {{0,6,1,0},{1,0,2,3.6f},{2,3.6f,3,0},{3,0,4,6}}); set('Y', {{0,6,2,3},{4,6,2,3},{2,3,2,0}});
        set('0', {{1,6,3,6},{3,6,4,4.8f},{4,4.8f,4,1.2f},{4,1.2f,3,0},{3,0,1,0},{1,0,0,1.2f},{0,1.2f,0,4.8f},{0,4.8f,1,6}}); set('1', {{1,4.8f,2,6},{2,6,2,0}}); set('4', {{3,0,3,6},{3,6,0,2},{0,2,4,2}}); set('7', {{0,6,4,6},{4,6,1.5f,0}});
        set('2', {{0,5,1,6},{1,6,3,6},{3,6,4,5},{4,5,4,3.8f},{4,3.8f,0,0},{0,0,4,0}}); set('9', {{4,3,4,5},{4,5,3,6},{3,6,1,6},{1,6,0,5},{0,5,0,3.8f},{0,3.8f,1,3},{1,3,4,3},{4,3,3.4f,0}}); set('6', {{4,6,1,4},{1,4,0,2},{0,2,0,1},{0,1,1,0},{1,0,3,0},{3,0,4,1},{4,1,4,2},{4,2,3,3},{3,3,.4f,3}});
        set('-', {{.8f,3,3.2f,3}}); set('.', {{1.9f,0,2.1f,0}});
    }
    return F[(int)ch & 127];
}
// Distance to a line of text in metres. Origin at the left baseline, y up.
inline float textDist(const char* s, float x, float y, float size) {
    float k = size / 6.f, best = 1e9f, adv = 5.6f * k;
    for (int i = 0; s[i]; ++i) {
        float lx = x - i * adv; if (lx < -size || lx > adv + size) continue;
        for (const Seg& g : glyphSegs(s[i])) {
            float ax = g.x0 * k, ay = g.y0 * k, bx = g.x1 * k - ax, by = g.y1 * k - ay, px = lx - ax, py = y - ay;
            float t = saturate((px * bx + py * by) / std::max(1e-9f, bx * bx + by * by)); float dx = px - bx * t, dy = py - by * t; best = std::min(best, dx * dx + dy * dy);
        }
    }
    return std::sqrt(best);
}
inline float textWidth(const char* s, float size) { return (float)strlen(s) * 5.6f * size / 6.f - 1.6f * size / 6.f; }
// Text bent round a circle of radius R, centred on angle a0 (0 = top), reading clockwise.
inline float textRing(const char* s, float x, float y, float R, float size, float a0) {
    float r = std::sqrt(x * x + y * y), a = std::atan2(x, y) - a0; while (a > kPiT) a -= 2 * kPiT; while (a < -kPiT) a += 2 * kPiT;
    return textDist(s, a * R + textWidth(s, size) * .5f, r - R, size);
}
