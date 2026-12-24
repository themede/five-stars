// What the grown materials are built from: noise with its own period along each
// axis, cells with a true distance to their border in metres, and a surface
// drawn finer than the map and filtered down.
#pragma once
#include "common.h"
#include "../../core/texops.h"
#include "../../core/param.h"
#include "ground_tools.h"

namespace materials {
namespace grown {

inline Vec3 mix(const Vec3& a, const Vec3& b, float t) { return a + (b - a)*t; }
inline float rnd(int a, int b, int seed) { return hf(a, b, seed); }
inline float rndIn(int a, int b, int seed, float lo, float hi) { return lo + (hi - lo)*hf(a, b, seed); }

// A knob of one material, `forge textures oak --set oak.tones=2`. The name of the
// material is part of the key, or a run over many would share one value. Ask at
// the top of a builder, never inside a paint: that runs on every thread at once.
inline float knob(const Tile& of, const char* key, float usual, float lo, float hi, const char* label) {
    return param((std::string(of.name) + "." + key).c_str(), usual, lo, hi, label);
}

// The i-th of a series of places over a tile (0..1), each far from the ones
// before it: things laid in this order leave neither bald patches nor heaps,
// which is what the eye finds again in the next repeat.
inline float spreadU(int i, int seed) { return fr(hf(1, 7, seed) + i*.7548777f + .035f*hf(i, 5, seed)); }
inline float spreadV(int i, int seed) { return fr(hf(2, 7, seed) + i*.5698403f + .035f*hf(i, 6, seed)); }

// Gradient noise in the plane, about -1..1. The lattice wraps every px by py
// cells; 0 leaves an axis open, for a coordinate that never meets the seam.
// Grain, fibre and hair need a period of their own along each axis, which
// noiseTile (one period for both) cannot give without stretching its cells.
inline float gn(float x, float y, int px, int py, int seed) {
    static const float gx[16] = { 1,.924f,.707f,.383f,0,-.383f,-.707f,-.924f,-1,-.924f,-.707f,-.383f,0,.383f,.707f,.924f };
    static const float gy[16] = { 0,.383f,.707f,.924f,1,.924f,.707f,.383f,0,-.383f,-.707f,-.924f,-1,-.924f,-.707f,-.383f };
    const int X = (int)std::floor(x), Y = (int)std::floor(y);
    const float fx = x - X, fy = y - Y;
    const int x0 = px ? wrapi(X, px) : X, x1 = px ? wrapi(X + 1, px) : X + 1;
    const int y0 = py ? wrapi(Y, py) : Y, y1 = py ? wrapi(Y + 1, py) : Y + 1;
    auto g = [&](int i, int j, float dx, float dy) { uint32_t h = hsh(i, j, seed) & 15; return gx[h]*dx + gy[h]*dy; };
    const float u = fx*fx*fx*(fx*(fx*6-15)+10), v = fy*fy*fy*(fy*(fy*6-15)+10);
    return 1.5f*lerpf(lerpf(g(x0,y0,fx,fy), g(x1,y0,fx-1,fy), u), lerpf(g(x0,y1,fx,fy-1), g(x1,y1,fx-1,fy-1), u), v);
}
// Octaves of it, still about -1..1.
inline float fb(float x, float y, int px, int py, int octaves, int seed) {
    float s = 0, a = 1, total = 0;
    for (int i = 0; i < octaves; ++i) {
        s += a*gn(x, y, px, py, seed + 131*i);
        total += a; a *= .5f; x *= 2; y *= 2; px *= 2; py *= 2;
    }
    return s/total*1.35f;
}
// The same over one tile, (u,v) in 0..1.
inline float fbUV(float u, float v, int cx, int cy, int octaves, int seed) { return fb(u*cx, v*cy, cx, cy, octaves, seed); }

// Voronoi cells, nx by ny to a tile of L metres, with the distance to every
// border measured in metres whatever the stretch of the cells: a crack then has
// the width it is given, lying or standing. Borders differ in width and depth,
// so build a height from all of them and keep the lowest; taking only the
// nearest one leaves a step where two borders meet.
struct Border {
    float d = 0;                    // metres
    float side = 0;                 // 1 upright, 0 lying
    int pair = 0;                   // the same number seen from both cells
};
struct Cell {
    int i = 0, j = 0;               // the cell, wrapped: seed its own numbers with these
    float dx = 0, dy = 0;           // metres from the cell's own point
    float edge = 1e9f;              // metres to the nearest border
    Border at[24]; int n = 0;
};
inline Cell cellAt(float u, float v, int nx, int ny, float L, float jitter, int seed) {
    const float x = u*nx, y = v*ny, wx = L/nx, wy = L/ny;
    const int X = (int)std::floor(x), Y = (int)std::floor(y);
    auto point = [&](int a, int b, float& qx, float& qy) {
        const int A = wrapi(a, nx), B = wrapi(b, ny);
        qx = a + .5f + jitter*(hf(A, B, seed) - .5f);
        qy = b + .5f + jitter*(hf(A, B, seed + 57) - .5f);
    };
    float best = 1e9f, cx = 0, cy = 0; int ca = 0, cb = 0;
    for (int b = Y-1; b <= Y+1; ++b) for (int a = X-1; a <= X+1; ++a) {
        float qx, qy; point(a, b, qx, qy);
        const float d = sq(qx - x) + sq(qy - y);
        if (d < best) { best = d; cx = qx; cy = qy; ca = a; cb = b; }
    }
    Cell c;
    c.i = wrapi(ca, nx); c.j = wrapi(cb, ny);
    c.dx = (x - cx)*wx; c.dy = (y - cy)*wy;
    const uint32_t own = hsh(c.i, c.j, 7);
    for (int b = cb-2; b <= cb+2; ++b) for (int a = ca-2; a <= ca+2; ++a) {
        if (a == ca && b == cb) continue;
        float qx, qy; point(a, b, qx, qy);
        const float ex = qx - cx, ey = qy - cy, len = std::sqrt(ex*ex + ey*ey);
        const float s = ((cx + qx)*.5f - x)*ex/len + ((cy + qy)*.5f - y)*ey/len;
        const float gradX = ex/len/wx, gradY = ey/len/wy, grad = std::sqrt(gradX*gradX + gradY*gradY);
        Border& e = c.at[c.n++];
        e.d = s/grad; e.side = std::fabs(gradX)/grad;
        e.pair = (int)((own + hsh(wrapi(a, nx), wrapi(b, ny), 7)) & 0xffffff);
        c.edge = std::min(c.edge, e.d);
    }
    return c;
}
// The lower of two, with the crease between them rounded over `k`.
inline float softMin(float a, float b, float k) {
    const float h = std::max(k - std::fabs(a - b), 0.f)/k;
    return std::min(a, b) - h*h*k*.25f;
}

// Thin things lying ON a finished surface: a stray hair, a loose thread. Every
// texel under the line is touched once, with how far across the line it is
// (-1..1) and how far along (metres), and changes what is already there.
// Swatch::tube cannot do this: it has a height of its own, so over a hollow it
// stands in the air like a wire.
struct Tracer {
    std::vector<int> stamp; std::vector<float> across, along; std::vector<int> touched; int turn = 0;
    template<class Fn>
    void line(Swatch& sw, const std::vector<Vec3>& pts, float rad, Fn paint) {
        Swatch::Level& l = sw.lv[0];
        if (stamp.size() != l.h.size()) { stamp.assign(l.h.size(), 0); across.resize(l.h.size()); along.resize(l.h.size()); turn = 0; }
        ++turn; touched.clear();
        const float t = sw.texel(), reach = std::max(rad, t*.75f);
        float s = 0;
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            const float ax = pts[i].x, ay = pts[i].y, dx = pts[i+1].x - ax, dy = pts[i+1].y - ay;
            const float l2 = std::max(dx*dx + dy*dy, 1e-16f), len = std::sqrt(l2);
            const int x0 = (int)std::floor((std::min(ax, ax+dx) - reach)/t), x1 = (int)std::ceil((std::max(ax, ax+dx) + reach)/t);
            const int y0 = (int)std::floor((std::min(ay, ay+dy) - reach)/t), y1 = (int)std::ceil((std::max(ay, ay+dy) + reach)/t);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
                const float px = (x + .5f)*t - ax, py = (y + .5f)*t - ay;
                const float k = clampf((px*dx + py*dy)/l2, 0, 1), ex = px - dx*k, ey = py - dy*k;
                const float d = std::sqrt(ex*ex + ey*ey);
                if (d >= reach) continue;
                const float a = (dx*ey - dy*ex < 0 ? -d : d)/reach;
                const int o = sw.idx(x, y);
                if (stamp[o] == turn && std::fabs(across[o]) <= std::fabs(a)) continue;
                if (stamp[o] != turn) touched.push_back(o);
                stamp[o] = turn; across[o] = a; along[o] = s + len*k;
            }
            s += len;
        }
        for (int o : touched) {
            Pixel q; q.c = l.c[o]; q.h = l.h[o]; q.r = l.r[o]; q.k = l.k[o];
            paint(along[o], across[o], q);
            l.c[o] = q.c; l.h[o] = q.h; l.r[o] = q.r; l.k[o] = q.k;
        }
    }
};

// A normal map holds slopes, not cliffs: at true height the rim of a leaf or a
// plank turns into a white line and a black one. What stands out keeps its
// shape and what lies at its foot is filled up to a bank of `slope`.
inline void gentle(Swatch& sw, float slope) {
    std::vector<float> h = sw.lv[0].h;
    const int n = sw.Nx, N = sw.Ny, block = 64;
    const float dx = slope*sw.Lx/n, dy = slope*sw.Ly/N;
    forge::parallelFor(N, [&](int y) {
        float* r = &h[(size_t)y*n];
        for (int i = 1; i < 2*n; ++i) r[i % n] = std::max(r[i % n], r[(i - 1) % n] - dx);
        for (int i = 2*n - 2; i >= 0; --i) r[i % n] = std::max(r[i % n], r[(i + 1) % n] - dx);
    });
    forge::parallelFor((n + block - 1)/block, [&](int b) {
        const int x0 = b*block, x1 = std::min(n, x0 + block);
        auto pull = [&](int to, int from) {
            float* a = &h[(size_t)(to % N)*n]; const float* q = &h[(size_t)(from % N)*n];
            for (int x = x0; x < x1; ++x) a[x] = std::max(a[x], q[x] - dy);
        };
        for (int i = 1; i < 2*N; ++i) pull(i, i - 1);
        for (int i = 2*N - 2; i >= 0; --i) pull(i, i + 1);
    });
    // The bank carries every notch of the rim down as a streak: smooth it.
    tex::Map bank(n, sw.Lx); bank.v.swap(h); bank = tex::blur(bank, 1.6f*sw.Lx/n);
    std::vector<float>& top = sw.lv[0].h;
    forge::parallelFor(N, [&](int y) { for (size_t i = (size_t)y*n, e = i + n; i < e; ++i) top[i] = std::max(top[i], bank.v[i]); });
}
// finish() for a surface with cliffs: shade by the true depth, slopes by gentle().
inline void settle(Swatch& sw, float radius, float slope) {
    if (slope <= 0) { sw.finish(radius); return; }
    std::vector<float> shade = tex::occlusion(tex::height(sw), radius).v;
    gentle(sw, slope);
    sw.finish(0);                   // 0: the baker keeps the shade it is given
    sw.lv[0].ao.swap(shade);
}

// surface() with settle(), and with tones wider than `calm` metres taken out:
// they are what is left of a wall from across the street.
template<class PaintFn>
TileRecipe grew(Tile spec, float radius, float slope, float calm, PaintFn paint) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        const float L = spec.metres;
        Swatch s;
        s.begin(L, L, L/size);
        s.field([&](float x, float y, Pixel& p) { paint(x/L, y/L, seed, p); });
        if (calm > 0) under::even(s, calm, .8f, 0);
        tex::calm(s);
        settle(s, radius, slope);
        return s;
    }};
}

// Drawn `k` times finer than the map, then filtered: thin things (a hair, a
// thread, a leaf's edge) keep their smooth outline. `draw` fills a swatch that
// is already begun; `radius` is how far occlusion looks.
template<class DrawFn>
TileRecipe drawn(Tile spec, int k, float radius, DrawFn draw, float slope = 0) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        const float L = spec.metres;
        const int fine = std::min(size*k, 4096);
        Swatch big;
        big.begin(L, L, L/fine);
        draw(big, L, seed);
        if (slope > 0) tex::calm(big);                  // no leaf or flake that the eye finds again in every tile
        settle(big, radius, slope);
        if (fine == size) return big;
        Swatch s;
        s.begin(L, L, L/size);
        const float texel = L/size;
        s.field([&](float x, float y, Pixel& p) {
            p = big.at(x, y, texel);
            p.r = widen(p.r, p.var, .5f);
        });
        s.finish(slope > 0 ? 0 : radius);
        if (slope > 0) forge::parallelFor(size, [&](int y) {              // the shade of the fine drawing, averaged
            const int q = fine/size;
            for (int x = 0; x < size; ++x) {
                float sum = 0;
                for (int j = 0; j < q; ++j) for (int i = 0; i < q; ++i) sum += big.lv[0].ao[(size_t)(y*q + j)*fine + x*q + i];
                s.lv[0].ao[(size_t)y*size + x] = sum/(q*q);
            }
        });
        return s;
    }};
}

} // namespace grown
} // namespace materials
