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
