// What the grown materials are built from: noise with its own period along each
// axis, cells with a true distance to their border in metres, and a surface
// drawn finer than the map and filtered down.
#pragma once
#include "common.h"

namespace materials {
namespace grown {

inline Vec3 mix(const Vec3& a, const Vec3& b, float t) { return a + (b - a)*t; }
inline float rnd(int a, int b, int seed) { return hf(a, b, seed); }
inline float rndIn(int a, int b, int seed, float lo, float hi) { return lo + (hi - lo)*hf(a, b, seed); }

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

// Voronoi cells, nx by ny to a tile of L metres, with the distance to the
// nearest border measured in metres whatever the stretch of the cells: a crack
// then has the width it is given, lying or standing.
struct Cell {
    int i = 0, j = 0;               // the cell, wrapped: seed its own numbers with these
    float edge = 0;                 // metres to the nearest border
    float side = 0;                 // that border: 1 upright, 0 lying
    int pair = 0;                   // a number shared by both sides of the border
    float dx = 0, dy = 0;           // metres from the cell's own point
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
    c.dx = (x - cx)*wx; c.dy = (y - cy)*wy; c.edge = 1e9f;
    for (int b = cb-2; b <= cb+2; ++b) for (int a = ca-2; a <= ca+2; ++a) {
        if (a == ca && b == cb) continue;
        float qx, qy; point(a, b, qx, qy);
        const float ex = qx - cx, ey = qy - cy, len = std::sqrt(ex*ex + ey*ey);
        const float s = ((cx + qx)*.5f - x)*ex/len + ((cy + qy)*.5f - y)*ey/len;
        const float grad = std::sqrt(sq(ex/len/wx) + sq(ey/len/wy));
        const float d = s/grad;
        if (d < c.edge) {
            c.edge = d; c.side = std::fabs(ex/len/wx)/grad;
            const int A = wrapi(a, nx), B = wrapi(b, ny);
            c.pair = (int)((hsh(c.i, c.j, 7) + hsh(A, B, 7)) & 0xffffff);
        }
    }
    return c;
}

// Drawn `k` times finer than the map, then filtered: thin things (a hair, a
// thread, a leaf's edge) keep their smooth outline. `draw` fills a swatch that
// is already begun; `radius` is how far occlusion looks.
template<class DrawFn>
TileRecipe drawn(Tile spec, int k, float radius, DrawFn draw) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        const float L = spec.metres;
        const int fine = std::min(size*k, 4096);
        Swatch big;
        big.begin(L, L, L/fine);
        draw(big, L, seed);
        big.finish(radius);
        if (fine == size) return big;
        Swatch s;
        s.begin(L, L, L/size);
        const float texel = L/size;
        s.field([&](float x, float y, Pixel& p) {
            p = big.at(x, y, texel);
            p.r = widen(p.r, p.var, .5f);
        });
        s.finish(radius);
        // The cavities the fine drawing had are part of the picture too.
        return s;
    }};
}

} // namespace grown
} // namespace materials
