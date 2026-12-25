// noise.h - hash, gradient noise, fractal sums and cells. Header only on purpose:
// paints call these per texel, millions of times, and they must inline.
#pragma once
#include "base.h"

inline uint32_t hsh(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
inline float hf(int x, int y, int z) { return (float)(hsh(x, y, z) & 0xffffff) / (float)0xffffff; }
// Gradient noise, about -1..1, zero at every lattice point.
inline float noise(const Vec3& p) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    float u = fx*fx*fx*(fx*(fx*6-15)+10), v = fy*fy*fy*(fy*(fy*6-15)+10), w = fz*fz*fz*(fz*(fz*6-15)+10);
    auto g = [&](int i, int j, int k) {
        uint32_t h = hsh(x+i, y+j, z+k) & 15;
        float dx = fx - i, dy = fy - j, dz = fz - k;
        float a = h < 8 ? dx : dy, b = h < 4 ? dy : ((h == 12 || h == 14) ? dx : dz);
        return ((h & 1) ? -a : a) + ((h & 2) ? -b : b);
    };
    float x00 = lerpf(g(0,0,0), g(1,0,0), u), x10 = lerpf(g(0,1,0), g(1,1,0), u);
    float x01 = lerpf(g(0,0,1), g(1,0,1), u), x11 = lerpf(g(0,1,1), g(1,1,1), u);
    return lerpf(lerpf(x00, x10, v), lerpf(x01, x11, v), w);
}
inline float fbm(Vec3 p, int o) { float s = 0, a = 0.5f; for (int i = 0; i < o; ++i) { s += a * noise(p); p = p * 2.03f + Vec3(17.1f, 3.7f, 9.2f); a *= 0.5f; } return s; }
// Distance to the second nearest cell point minus the nearest: 0 on a cell border.
inline float worley(const Vec3& p) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float d1 = 9, d2 = 9;
    for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, c = z+k;
        Vec3 q(a + hf(a,b,c), b + hf(a+57,b,c), c + hf(a,b+91,c));
        float d = length(q - p); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
    }
    return d2 - d1;
}

// ---------------------------------------------------------------- tiling ---
// The same noise, periodic: the lattice wraps every `per` cells on x and y, so
// a texture sampled over one period tiles with no seam. Used for maps that are
// laid on as tiles (roads, walls, ground), never for a unique unwrap.
inline int wrapi(int a, int n) { if ((unsigned)a < (unsigned)n) return a; a %= n; return a < 0 ? a + n : a; }   // nearly always inside already: skip the division
inline float noiseTile(const Vec3& p, int per) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    float u = fx*fx*fx*(fx*(fx*6-15)+10), v = fy*fy*fy*(fy*(fy*6-15)+10), w = fz*fz*fz*(fz*(fz*6-15)+10);
    auto g = [&](int i, int j, int k) {
        uint32_t h = hsh(wrapi(x+i,per), wrapi(y+j,per), z+k) & 15;
        float dx = fx - i, dy = fy - j, dz = fz - k;
        float a = h < 8 ? dx : dy, b = h < 4 ? dy : ((h == 12 || h == 14) ? dx : dz);
        return ((h & 1) ? -a : a) + ((h & 2) ? -b : b);
    };
    float x00 = lerpf(g(0,0,0), g(1,0,0), u), x10 = lerpf(g(0,1,0), g(1,1,0), u);
    float x01 = lerpf(g(0,0,1), g(1,0,1), u), x11 = lerpf(g(0,1,1), g(1,1,1), u);
    return lerpf(lerpf(x00, x10, v), lerpf(x01, x11, v), w);
}
// Octaves double the frequency, so they double the period too and stay seamless.
// (u,v) in 0..1 over one tile; `cells` lattice cells per tile at the first octave.
inline float fbmTile(float u, float v, int cells, int o, float z = 0) {
    float s = 0, a = 0.5f; int per = cells;
    for (int i = 0; i < o; ++i) { s += a * noiseTile(Vec3(u*per, v*per, z + 7.3f*i), per); per *= 2; a *= 0.5f; }
    return s;
}
inline float worleyTile(float u, float v, int cells, float z = 0) {
    float px = u*cells, py = v*cells; int x = (int)std::floor(px), y = (int)std::floor(py), zc = (int)std::floor(z);
    float d1 = 9, d2 = 9;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, wa = wrapi(a,cells), wb = wrapi(b,cells);
        float qx = a + hf(wa,wb,zc), qy = b + hf(wa+57,wb,zc);
        float d = std::sqrt(sq(qx-px) + sq(qy-py)); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
    }
    return d2 - d1;
}

// ------------------------------------------------------ flat and tiling ---
// For new materials. Two dimensions instead of three (about three times faster
// than noiseTile), directions spread evenly round the circle, and its own number
// of cells along each axis: grain, fibre and brush marks are long one way and
// short the other, without repeating inside the tile.
namespace tex {
// x, y in lattice cells; wraps every px by py cells, 0 leaves that axis open.
inline float noiseXY(float x, float y, int px, int py, int seed) {
    static const float gx[16] = { 1,.9239f,.7071f,.3827f,0,-.3827f,-.7071f,-.9239f,-1,-.9239f,-.7071f,-.3827f,0,.3827f,.7071f,.9239f };
    static const float gy[16] = { 0,.3827f,.7071f,.9239f,1,.9239f,.7071f,.3827f,0,-.3827f,-.7071f,-.9239f,-1,-.9239f,-.7071f,-.3827f };
    const float bx = std::floor(x), by = std::floor(y), fx = x - bx, fy = y - by; const int X = (int)bx, Y = (int)by;
    const int x0 = px ? wrapi(X, px) : X, x1 = px ? wrapi(X + 1, px) : X + 1, y0 = py ? wrapi(Y, py) : Y, y1 = py ? wrapi(Y + 1, py) : Y + 1;
    auto g = [&](int i, int j, float dx, float dy) { const uint32_t h = hsh(i, j, seed) & 15; return gx[h]*dx + gy[h]*dy; };
    const float a = fx*fx*fx*(fx*(fx*6-15)+10), b = fy*fy*fy*(fy*(fy*6-15)+10);
    return 1.45f*lerpf(lerpf(g(x0,y0,fx,fy), g(x1,y0,fx-1,fy), a), lerpf(g(x0,y1,fx,fy-1), g(x1,y1,fx-1,fy-1), a), b);
}
// One octave over a tile, (u,v) in 0..1, cu by cv cells. About -1..1.
inline float noise2(float u, float v, int cu, int cv, int seed) { return noiseXY(u*cu, v*cv, cu, cv, seed); }
// Octaves of it. As strong as fbmTile with the same number of octaves, so one
// can be put in the place of the other: fbmTile(u,v,6,4,seed) -> tex::fbm2(u,v,6,6,4,seed).
inline float fbm2(float u, float v, int cu, int cv, int octaves, int seed) {
    float s = 0, a = .43f; for (int i = 0; i < octaves; ++i) { s += a*noiseXY(u*cu, v*cv, cu, cv, seed + 131*i); cu *= 2; cv *= 2; a *= .5f; }
    return s;
}
// 1 on the zero lines of the noise, falling to 0: creases, veins, wrinkles.
inline float ridge2(float u, float v, int cu, int cv, int octaves, int seed) { return 1 - std::min(1.f, 4*std::fabs(fbm2(u, v, cu, cv, octaves, seed))); }

// Cells (mud plates, scales, cobbles, bark), nx by ny to a tile of L metres.
// `edge` is the true distance in METRES to the nearest border however the cells
// are stretched, so a joint has the width it is given all along:
//   tex::Cell c = tex::cells(u, v, 12, 30, 1.2f, .8f, seed);
//   float joint = sst(.004f, .002f, c.edge);   tone = .9f + .2f*c.rnd(1);
// `jitter` 0 is a plain grid, 1 fully random.
struct Cell {
    int i = 0, j = 0;               // which cell, wrapped
    float edge = 0;                 // metres to the nearest border
    float side = 0;                 // that border: 1 runs along v, 0 along u
    int pair = 0;                   // a number both sides of that border share
    float dx = 0, dy = 0;           // metres from the cell's own point
    float rnd(int k) const { return hf(i + 3571*k, j, 9173); }        // the cell's own random numbers, 0..1
};
inline Cell cells(float u, float v, int nx, int ny, float L, float jitter, int seed) {
    const float x = u*nx, y = v*ny, wx = L/nx, wy = L/ny; const int X = (int)std::floor(x), Y = (int)std::floor(y);
    float qx[7][7], qy[7][7];       // the points of the 7 x 7 cells around, each made once
    for (int b = 0; b < 7; ++b) for (int a = 0; a < 7; ++a) { const uint32_t h = hsh(wrapi(X + a - 3, nx), wrapi(Y + b - 3, ny), seed);
        qx[b][a] = X + a - 3 + .5f + jitter*((h & 0xffff)/65535.f - .5f); qy[b][a] = Y + b - 3 + .5f + jitter*((h >> 16)/65535.f - .5f); }
    float best = 1e9f; int ca = 3, cb = 3;
    for (int b = 2; b <= 4; ++b) for (int a = 2; a <= 4; ++a) { const float d = sq(qx[b][a] - x) + sq(qy[b][a] - y); if (d < best) { best = d; ca = a; cb = b; } }
    Cell c; c.i = wrapi(X + ca - 3, nx); c.j = wrapi(Y + cb - 3, ny); c.edge = 1e9f;
    const float cx = qx[cb][ca], cy = qy[cb][ca]; c.dx = (x - cx)*wx; c.dy = (y - cy)*wy;
    for (int b = cb - 2; b <= cb + 2; ++b) for (int a = ca - 2; a <= ca + 2; ++a) { if (a == ca && b == cb) continue;
        // the border is halfway between the points on the lattice; its distance is measured in metres
        const float px = qx[b][a], py = qy[b][a], ex = px - cx, ey = py - cy, slope = std::sqrt(sq(ex/wx) + sq(ey/wy));
        const float d = (((cx + px)*.5f - x)*ex + ((cy + py)*.5f - y)*ey)/slope;
        if (d < c.edge) { c.edge = d; c.side = std::fabs(ex/wx)/slope; c.pair = (int)((hsh(c.i, c.j, 7) + hsh(wrapi(X + a - 3, nx), wrapi(Y + b - 3, ny), 7)) & 0xffffff); } }
    return c;
}
// Separate round marks (pits, spatter, blisters): 1 in the middle of a mark, 0
// at its rim and between. `share` of the cells hold one, radius `small`..`large` cells.
inline float marks(float u, float v, int cu, int cv, int seed, float share, float small_ = .12f, float large = .45f) {
    const float x = u*cu, y = v*cv; const int X = (int)std::floor(x), Y = (int)std::floor(y); float s = 0;
    for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) { const int A = wrapi(X + a, cu), B = wrapi(Y + b, cv); if (hf(A, B, seed) > share) continue;
        const uint32_t h = hsh(A, B, seed + 57); const float q = hf(A, B, seed + 91), r = lerpf(small_, large, q*q);
        const float dx = X + a + .5f + .8f*((h & 0xffff)/65535.f - .5f) - x, dy = Y + b + .5f + .8f*((h >> 16)/65535.f - .5f) - y;
        s = std::max(s, 1 - std::sqrt(dx*dx + dy*dy)/r); }
    return s;
}
} // namespace tex
