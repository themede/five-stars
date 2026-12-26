// What the wall materials are built with. A material here is made in the order
// the real one is: first the SHAPE (units, joints, chips, dents), then the
// DRESS (paint and wear), which is told how the shape looks around
// each texel: is it an edge that gets rubbed, a recess the light does not reach.
// No dirt: a tile is the clean material. What rain, feet and time leave on it is
// laid over it in the game (src/world/NyGrime.h), where the place asks for it.
//
// Conventions: (u,v) is 0..1 over the tile and +v is UP on the wall, so water
// runs towards smaller v. Heights and distances are metres. Colours are sRGB.
// Pixel::m is metalness.
#pragma once
#include "common.h"

namespace materials {
namespace kit {

inline constexpr float kShade = .15f;           // how much darker the bottom of a joint is

// ------------------------------------------------------------- noise ---
// Gradient noise on a lattice of cu by cv cells per tile. Unlike fbmTile with
// a scaled coordinate, a stretched pattern does not repeat inside the tile.
inline float grad2(int x, int y, int z, float dx, float dy) {
    static const float g[16][2] = {
        {1.f,0.f},{.924f,.383f},{.707f,.707f},{.383f,.924f},{0.f,1.f},{-.383f,.924f},{-.707f,.707f},{-.924f,.383f},
        {-1.f,0.f},{-.924f,-.383f},{-.707f,-.707f},{-.383f,-.924f},{0.f,-1.f},{.383f,-.924f},{.707f,-.707f},{.924f,-.383f} };
    const float* k = g[hsh(x, y, z) & 15];
    return k[0]*dx + k[1]*dy;
}
inline float noise2(float u, float v, int cu, int cv, int z) {
    const float px = u*cu, py = v*cv, fx0 = std::floor(px), fy0 = std::floor(py);
    const int x = wrapi((int)fx0, cu), y = wrapi((int)fy0, cv);
    const int x1 = x+1 == cu ? 0 : x+1, y1 = y+1 == cv ? 0 : y+1;
    const float fx = px-fx0, fy = py-fy0;
    const float a = fx*fx*fx*(fx*(fx*6-15)+10), b = fy*fy*fy*(fy*(fy*6-15)+10);
    return 1.45f*lerpf(lerpf(grad2(x,y ,z,fx,fy  ), grad2(x1,y ,z,fx-1,fy  ), a),
                       lerpf(grad2(x,y1,z,fx,fy-1), grad2(x1,y1,z,fx-1,fy-1), a), b);
}
// About -1..1, most of it inside -.5...5.
inline float fbm2(float u, float v, int cu, int cv, int octaves, int z) {
    float s = 0, a = .55f;
    for (int i = 0; i < octaves; ++i) { s += a*noise2(u, v, cu<<i, cv<<i, z + 31*i); a *= .5f; }
    return s;
}
// 1 on the zero lines of the noise: creases, veins, the paths of cracks.
inline float ridge2(float u, float v, int cu, int cv, int octaves, int z) {
    return 1 - std::min(1.f, 4*std::fabs(fbm2(u, v, cu, cv, octaves, z)));
}

// ------------------------------------------------------------- cells ---
struct Cell { float d1 = 9, d2 = 9, dx = 0, dy = 0; int id = 0; };     // distances in cells
inline Cell cells(float u, float v, int cu, int cv, int z, float jitter = 1) {
    const float px = u*cu, py = v*cv; const int x = (int)std::floor(px), y = (int)std::floor(py);
    Cell c;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        const int wa = wrapi(x+i, cu), wb = wrapi(y+j, cv); const uint32_t q = hsh(wa, wb, z);
        const float dx = x+i + .5f + jitter*((q & 0xfff)/4095.f - .5f) - px;
        const float dy = y+j + .5f + jitter*(((q >> 12) & 0xfff)/4095.f - .5f) - py;
        const float d = dx*dx + dy*dy;
        if (d < c.d1) { c.d2 = c.d1; c.d1 = d; c.dx = dx; c.dy = dy; c.id = (int)(q >> 3 & 0xfffffff); }
        else if (d < c.d2) c.d2 = d;
    }
    c.d1 = std::sqrt(c.d1); c.d2 = std::sqrt(c.d2);
    return c;
}
inline float rnd(int id, int k) { return hf(id, k, 9173); }
// Separate round marks: pits, spatter, blisters. 1 in the middle of a mark, 0
// at its rim and between marks. `share` of the cells hold one, sizes differ.
inline float spots(float u, float v, int cu, int cv, int z, float share, float least = .12f, float most = .45f) {
    const Cell c = cells(u, v, cu, cv, z, .8f);
    if (rnd(c.id,1) > share) return 0;
    const float q = rnd(c.id,2), r = lerpf(least, most, q*q);
    return saturate(1 - c.d1/r);
}

// ------------------------------------------------------------- planes ---
struct Plane {
    int n = 0; std::vector<float> v;
    explicit Plane(int size = 0) : n(size), v((size_t)size*size, 0.f) {}
    float& at(int x, int y) { return v[(size_t)y*n + x]; }
    float at(int x, int y) const { return v[(size_t)y*n + x]; }
    // Bilinear at (u,v), wrapped.
    float sample(float u, float w) const {
        const float px = u*n - .5f, py = w*n - .5f, fx0 = std::floor(px), fy0 = std::floor(py);
        const int x = wrapi((int)fx0, n), y = wrapi((int)fy0, n), x1 = x+1 == n ? 0 : x+1, y1 = y+1 == n ? 0 : y+1;
        const float fx = px-fx0, fy = py-fy0;
        return lerpf(lerpf(at(x,y), at(x1,y), fx), lerpf(at(x,y1), at(x1,y1), fx), fy);
    }
};
// Two passes of a running mean, close enough to a gaussian. Wraps.
inline Plane blurred(const Plane& src, int radius) {
    const int n = src.n, w = 2*radius + 1; Plane a = src, b(n);
    if (radius < 1) return a;
    for (int pass = 0; pass < 2; ++pass) {
        forge::parallelFor(n, [&](int y) {
            double s = 0; for (int k = -radius; k <= radius; ++k) s += a.at(wrapi(k,n), y);
            for (int x = 0; x < n; ++x) { b.at(x,y) = (float)(s/w); s += a.at(wrapi(x+radius+1,n), y) - a.at(wrapi(x-radius,n), y); }
        });
        forge::parallelFor((n + 63)/64, [&](int block) {
            const int x0 = block*64, x1 = std::min(n, x0 + 64); double s[64] = {};
            for (int k = -radius; k <= radius; ++k) { const int y = wrapi(k,n); for (int x = x0; x < x1; ++x) s[x-x0] += b.at(x,y); }
            for (int y = 0; y < n; ++y) {
                const int in = wrapi(y+radius+1,n), out = wrapi(y-radius,n);
                for (int x = x0; x < x1; ++x) { a.at(x,y) = (float)(s[x-x0]/w); s[x-x0] += b.at(x,in) - b.at(x,out); }
            }
        });
    }
    return a;
}
// Water carrying what it picked up in `source` down the wall. Every column
// has its own reach, so the lower end is ragged. `reach` is in texels.
inline Plane rundown(const Plane& source, float reach, int seed) {
    const int n = source.n; Plane out(n);
    forge::parallelFor((n + 63)/64, [&](int block) {
        for (int x = block*64; x < std::min(n, block*64 + 64); ++x) {
            const float u = (x + .5f)/n;
            const float own = .35f + 1.3f*saturate(.5f + noise2(u, .5f, std::max(4,n/10), 1, seed) + .6f*noise2(u, .5f, std::max(4,n/40), 1, seed+1));
            const float keep = std::exp(-1.f/std::max(1.f, reach*own));
            float s = 0;
            for (int k = 2*n-1; k >= 0; --k) {         // twice round, so the wrap is settled
                const int y = k % n; s = std::max(s*keep, source.at(x,y)); if (k < n) out.at(x,y) = s;
            }
        }
    });
    return out;
}
// A wandering line (crack, scratch) drawn as a distance field: `best` keeps
// width minus distance, in metres, so > 0 is inside the line.
inline void stroke(Plane& best, float metres, float x, float y, float angle, float length, float width, float wander, int seed, int depth = 1, float branch = .012f) {
    const int n = best.n; const float tx = metres/n, step = std::max(2*tx, .003f); const int count = (int)(length/step);
    float turn = 0;
    for (int i = 0; i < count; ++i) {
        turn = .82f*turn + wander*(hf(i, seed, 71) - .5f); const float a = angle + turn + .55f*wander*std::sin(i*.13f + seed);
        const float nx = x + std::cos(a)*step, ny = y + std::sin(a)*step, t = (float)i/count;
        const float w = width*(.35f + .65f*(1-t))*(.7f + .6f*hf(i/4, seed, 73)), pad = w + 6*tx;
        const int x0 = (int)std::floor((std::min(x,nx)-pad)/tx), x1 = (int)std::ceil((std::max(x,nx)+pad)/tx);
        const int y0 = (int)std::floor((std::min(y,ny)-pad)/tx), y1 = (int)std::ceil((std::max(y,ny)+pad)/tx);
        for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
            const float qx = (px+.5f)*tx - x, qy = (py+.5f)*tx - y, ex = nx-x, ey = ny-y;
            const float k = saturate((qx*ex + qy*ey)/std::max(1e-12f, ex*ex + ey*ey)), d = std::sqrt(sq(qx-ex*k) + sq(qy-ey*k));
            float& b = best.at(wrapi(px,n), wrapi(py,n)); b = std::max(b, w - d);
        }
        if (depth > 0 && hf(i, seed, 79) < branch)
            stroke(best, metres, nx, ny, a + (hf(i,seed,83) < .5f ? -1.f : 1.f)*(.5f + .7f*hf(i,seed,89)), length*(.15f + .3f*hf(i,seed,97)), w*.7f, wander, seed*31 + i, depth-1, branch);
        x = nx; y = ny;
    }
}

// ---------------------------------------------------- shape, then dress ---
struct Body { float h = 0; int id = 0; float m[5] = {}; };     // m[3] is the source of what runs down
struct Near {
    float edge = 0;     // metres above the close neighbourhood: + an arris, - a groove
    float relief = 0;   // the same over a wide neighbourhood
    float run = 0;      // what the water brought from above, 0..1
};
struct Finish {
    float ao = .02f;                    // reach of the occlusion, metres
    float fine = .003f, wide = .02f;    // the two neighbourhoods of Near
    float reach = 0;                    // how far drips run, metres; 0 means none
    Vec3 mean = Vec3(0,0,0);            // the tile's mean colour, sRGB; zero leaves it as painted
    float even = 0;                     // 0..1: how much of the brightness wider than `patch` is taken out,
    float patch = .24f;                 //   since a light or a dark area is what gives the repeat away
};
// M is made once per bake from (Tile, size, seed) and has
//   void shape(float u, float v, Body&) const;
//   void dress(float u, float v, const Body&, const Near&, Pixel&) const;
template<class M> TileRecipe built(Tile spec, Finish f) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        const float L = spec.metres, tx = L/size;
        const M mat(spec, size, seed);
        std::vector<Body> body((size_t)size*size);
        Plane height(size), drips(f.reach > 0 ? size : 0);
        forge::parallelFor(size, [&](int y) { for (int x = 0; x < size; ++x) {
            Body& b = body[(size_t)y*size + x]; mat.shape((x+.5f)/size, (y+.5f)/size, b);
            height.at(x,y) = b.h; if (f.reach > 0) drips.at(x,y) = b.m[3];
        } });
        const Plane fine = blurred(height, std::max(1, (int)std::lround(.6f*f.fine/tx)));
        const Plane wide = blurred(height, std::max(1, (int)std::lround(.6f*f.wide/tx)));
        if (f.reach > 0) drips = rundown(drips, f.reach/tx, seed + 501);
        Swatch s; s.begin(L, L, tx); Swatch::Level& out = s.lv[0];
        std::vector<Vec3> rows((size_t)size, Vec3(0,0,0));
        forge::parallelFor(size, [&](int y) { for (int x = 0; x < size; ++x) {
            const size_t o = (size_t)y*size + x; const Body& b = body[o]; Near around;
            around.edge = b.h - fine.at(x,y); around.relief = b.h - wide.at(x,y); if (f.reach > 0) around.run = drips.at(x,y);
            Pixel p; p.h = b.h; mat.dress((x+.5f)/size, (y+.5f)/size, b, around, p);
            out.c[o] = p.c; out.h[o] = p.h; out.r[o] = clampf(p.r, .02f, 1.f); out.k[o] = 0; out.m[o] = saturate(p.m);
            rows[(size_t)y] = rows[(size_t)y] + Vec3(saturate(p.c.x), saturate(p.c.y), saturate(p.c.z));
        } });
        if (f.even > 0) {
            Plane tone(size); forge::parallelFor(size, [&](int y) { for (int x = 0; x < size; ++x) { const Vec3& c = out.c[(size_t)y*size + x]; tone.at(x,y) = .3f*c.x + .6f*c.y + .1f*c.z; } });
            const Plane area = blurred(tone, std::max(1, (int)std::lround(f.patch/tx)));
            double sum = 0; for (float q : area.v) sum += q; const float whole = (float)(sum/area.v.size());
            std::fill(rows.begin(), rows.end(), Vec3(0,0,0));
            forge::parallelFor(size, [&](int y) { for (int x = 0; x < size; ++x) { Vec3& c = out.c[(size_t)y*size + x]; c = c*lerpf(1.f, whole/std::max(area.at(x,y),.02f), f.even);
                rows[(size_t)y] = rows[(size_t)y] + Vec3(saturate(c.x), saturate(c.y), saturate(c.z)); } });
        }
        if (f.mean.x > 0) {
            Vec3 m(0,0,0); for (const Vec3& r : rows) m = m + r*(1.f/((float)size*size));
            const Vec3 gain(f.mean.x/std::max(m.x,.01f), f.mean.y/std::max(m.y,.01f), f.mean.z/std::max(m.z,.01f));
            forge::parallelFor(size, [&](int y) { for (int x = 0; x < size; ++x) { Vec3& c = out.c[(size_t)y*size + x]; c = mulv(c, gain); } });
        }
        s.finish(f.ao);
        return s;
    }, spec.deep};
}

// ------------------------------------------------------------- masonry ---
// One value 0..1 per unit of a wall, spread so that no two alike sit side by
// side and every bake has exactly the same share of each: a plain random
// choice makes clumps, and clumps are what the eye finds in the repeat.
struct Scattered {
    std::vector<int> first;                 // index of each row's first unit
    std::vector<float> value;
    // `perRow[r]` units in row r; row r is shifted by half a unit when odd.
    Scattered() {}
    Scattered(const std::vector<int>& perRow, int seed) {
        for (int c : perRow) { first.push_back((int)value.size()); for (int i = 0; i < c; ++i) value.push_back(hf(i, (int)first.size(), seed)); }
        const int rows = (int)perRow.size(), T = (int)value.size();
        std::vector<float> px(T), py(T);
        for (int r = 0; r < rows; ++r) for (int i = 0; i < perRow[r]; ++i) { px[first[r]+i] = fr((i + .5f - .5f*(r&1))/perRow[r]); py[first[r]+i] = (r + .5f)/rows; }
        const float ru = 2.2f/std::max(1, perRow[0]), rv = 3.2f/rows;
        for (int pass = 0; pass < 5; ++pass) {
            std::vector<float> high(T);
            for (int a = 0; a < T; ++a) { float s = 0, w = 0;
                for (int b = 0; b < T; ++b) { if (a == b) continue;
                    float dx = std::fabs(px[a]-px[b]), dy = std::fabs(py[a]-py[b]); dx = std::min(dx,1-dx)/ru; dy = std::min(dy,1-dy)/rv;
                    const float d = dx*dx + dy*dy; if (d > 1) continue; const float k = (1-d)*(1-d); s += k*value[b]; w += k; }
                high[a] = value[a] - .85f*(w > 0 ? s/w : .5f); }
            std::vector<int> order(T); for (int i = 0; i < T; ++i) order[i] = i;
            std::sort(order.begin(), order.end(), [&](int a, int b) { return high[a] != high[b] ? high[a] < high[b] : a < b; });
            for (int i = 0; i < T; ++i) value[order[i]] = (i + .5f)/T;
        }
    }
    float operator()(int row, int col) const { return value[(size_t)first[row] + col]; }
};
// Walk a list of colours by t in 0..1.
template<int N> inline Vec3 ramp(const Vec3 (&stops)[N], float t) {
    const float x = saturate(t)*(N-1); const int i = std::min(N-2, (int)x); return lerp(stops[i], stops[i+1], x-i);
}
// Height of a rounded arris: 0 on the face, falling towards the rim. `d` is
// the distance in from the rim, `r` the radius.
inline float arris(float d, float r) { const float k = saturate((r-d)/r); return -r*(1 - std::sqrt(std::max(0.f, 1 - k*k))); }

} // namespace kit
} // namespace materials
