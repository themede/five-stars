// Tools of the ground materials: a surface is built by laying things on it one
// by one (stones, crumbs, blades, leaves), the way it comes about outside.
// Everything is in metres, everything wraps, the same seed gives the same tile.
#pragma once
#include "common.h"

namespace materials { namespace under {

struct Rng {
    uint32_t s;
    Rng(int seed, int stream) : s(hsh(seed, stream, 7919) | 1u) {}
    float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.f; }
    float in(float a, float b) { return a + (b - a)*(*this)(); }
    bool chance(float p) { return (*this)() < p; }
};

struct Texel { Vec3& c; float& h; float& r; float& k; };

inline float wrapm(float x, float L) { x = std::fmod(x, L); return x < 0 ? x + L : x; }

// Gradient noise on a flat lattice, about -1..1, with its own period per axis:
// brushed and rolled surfaces need long cells one way and short ones the other.
inline float noise2(float x, float y, int px, int py, int seed) {
    int i = (int)std::floor(x), j = (int)std::floor(y);
    float fx = x - i, fy = y - j, u = fx*fx*fx*(fx*(fx*6-15)+10), v = fy*fy*fy*(fy*(fy*6-15)+10);
    auto g = [&](int a, int b) {
        uint32_t h = hsh(wrapi(i + a, px), wrapi(j + b, py), seed);
        float gx = (float)(h & 1023)/511.5f - 1, gy = (float)((h >> 10) & 1023)/511.5f - 1;
        return gx*(fx - a) + gy*(fy - b);
    };
    return 1.5f*lerpf(lerpf(g(0,0), g(1,0), u), lerpf(g(0,1), g(1,1), u), v);
}
// The nearest of scattered points: its number (0..1, one per cell) and how far
// the border with the next cell is, in cells.
inline float cell2(float x, float y, int px, int py, int seed, float& border) {
    int i = (int)std::floor(x), j = (int)std::floor(y);
    float d1 = 9, d2 = 9, id = 0;
    for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) {
        uint32_t h = hsh(wrapi(i + a, px), wrapi(j + b, py), seed);
        float dx = i + a + (h & 1023)/1023.f - x, dy = j + b + ((h >> 10) & 1023)/1023.f - y, d = dx*dx + dy*dy;
        if (d < d1) { d2 = d1; d1 = d; id = (float)(h >> 20)/4095.f; } else if (d < d2) d2 = d;
    }
    border = std::sqrt(d2) - std::sqrt(d1);
    return id;
}

// Draws `items` in their order. An item has x, y (its middle) and reach (half
// the side of the square it may touch). The tile is cut into bands of rows, so
// threads never share a texel and the order inside a texel is kept.
template<class Item, class Fn>
void lay(Swatch& sw, const std::vector<Item>& items, Fn draw) {
    Swatch::Level& L = sw.lv[0];
    const int N = sw.Nx, M = sw.Ny, bands = std::max(1, std::min(64, M/16)), H = M/bands;
    const float t = sw.texel();
    std::vector<std::vector<uint32_t>> bin((size_t)bands);
    for (size_t i = 0; i < items.size(); ++i) {
        int a = (int)std::floor((items[i].y - items[i].reach)/t), b = (int)std::floor((items[i].y + items[i].reach)/t);
        int ba = (int)std::floor((float)a/H), bb = std::min((int)std::floor((float)b/H), ba + bands - 1);
        for (int k = ba; k <= bb; ++k) bin[(size_t)wrapi(k, bands)].push_back((uint32_t)i);
    }
    forge::parallelFor(bands, [&](int k) {
        for (uint32_t i : bin[(size_t)k]) {
            const Item& it = items[i];
            int x0 = (int)std::floor((it.x - it.reach)/t), x1 = (int)std::floor((it.x + it.reach)/t);
            int y0 = (int)std::floor((it.y - it.reach)/t), y1 = (int)std::floor((it.y + it.reach)/t);
            for (int y = y0; y <= y1; ++y) {
                int Y = wrapi(y, M);
                if (Y/H != k) continue;
                for (int x = x0; x <= x1; ++x) {
                    size_t o = (size_t)Y*N + wrapi(x, N);
                    Texel q{ L.c[o], L.h[o], L.r[o], L.k[o] };
                    draw(it, (x + .5f)*t - it.x, (y + .5f)*t - it.y, q);
                }
            }
        }
    });
}

// Places that keep clear of each other: big ones first, small ones into the
// gaps. `r` must be sorted from big to small; a place that finds no room is
// left out. `gap` 1 lets circles touch, below 1 lets them overlap.
struct Place { float x, y, r; int id; };
inline std::vector<Place> pack(float L, const std::vector<float>& r, float gap, int tries, Rng& rng) {
    struct Grid { int n; float cell, rmax; std::vector<std::vector<uint32_t>> at; };
    std::vector<Grid> grids;
    std::vector<Place> out;
    out.reserve(r.size());
    for (size_t i = 0; i < r.size(); ++i) {
        if (grids.empty() || r[i] < grids.back().rmax*.5f) {
            Grid g; g.rmax = r[i]; g.n = std::max(1, std::min(1024, (int)(L/(2*r[i])))); g.cell = L/g.n;
            g.at.resize((size_t)g.n*g.n);
            grids.push_back(std::move(g));
        }
        for (int t = 0; t < tries; ++t) {
            float x = rng()*L, y = rng()*L;
            bool free = true;
            for (const Grid& g : grids) {
                float R = (r[i] + g.rmax)*gap;
                int x0 = (int)std::floor((x - R)/g.cell), x1 = std::min((int)std::floor((x + R)/g.cell), x0 + g.n - 1);
                int y0 = (int)std::floor((y - R)/g.cell), y1 = std::min((int)std::floor((y + R)/g.cell), y0 + g.n - 1);
                for (int b = y0; free && b <= y1; ++b) for (int a = x0; free && a <= x1; ++a)
                    for (uint32_t j : g.at[(size_t)wrapi(b, g.n)*g.n + wrapi(a, g.n)]) {
                        float dx = std::fabs(out[j].x - x), dy = std::fabs(out[j].y - y);
                        dx = std::min(dx, L - dx); dy = std::min(dy, L - dy);
                        if (dx*dx + dy*dy < sq((r[i] + out[j].r)*gap)) { free = false; break; }
                    }
                if (!free) break;
            }
            if (!free) continue;
            Grid& g = grids.back();
            int a = std::min(g.n - 1, (int)(x/g.cell)), b = std::min(g.n - 1, (int)(y/g.cell));
            g.at[(size_t)b*g.n + a].push_back((uint32_t)out.size());
            out.push_back({ x, y, r[i], (int)i });
            break;
        }
    }
    return out;
}
// About `n` places, as far from each other as chance allows: no bunches, no bald spots.
inline std::vector<Place> spaced(float L, int n, Rng& rng) { return pack(L, std::vector<float>((size_t)n, .345f*L/std::sqrt((float)std::max(n, 1))), 1.f, 60, rng); }
// `n` radii from big to small; `skew` above 1 makes small ones more common.
inline std::vector<float> sizes(int n, float rmin, float rmax, float skew, Rng& rng) {
    std::vector<float> r((size_t)n);
    for (float& v : r) v = lerpf(rmin, rmax, std::pow(rng(), skew));
    std::sort(r.begin(), r.end(), std::greater<float>());
    return r;
}

// A crushed stone seen from above: flat facets meeting at edges. Height is the
// lowest of its planes, so every facet gets its own true normal.
struct Rock {
    float x, y, reach; int id;
    float R, H;                                  // radius, height of the crown
    int n; float nx[7], ny[7], d[7], s[7];       // side planes: direction, distance, steepness
    float tx, ty;                                // tilt of the crown
    // Height above the stone's foot; below zero is outside.
    float at(float dx, float dy) const {
        float h = H + tx*dx + ty*dy;
        for (int i = 0; i < n; ++i) h = std::min(h, (d[i] - dx*nx[i] - dy*ny[i])*s[i]);
        return h;
    }
};
// `steep` slope of the sides, `tilt` slope of the crown, `flat` height over radius.
inline Rock rock(const Place& p, float flat, float steep, float tilt, Rng& rng) {
    Rock k; k.x = p.x; k.y = p.y; k.R = p.r; k.id = p.id; k.reach = p.r*1.25f; k.H = p.r*flat;
    k.n = 5 + (int)(rng()*2.99f);
    float turn = rng()*2*kPi, asp = rng.in(.68f, 1.f), ax = std::cos(turn*1.7f), ay = std::sin(turn*1.7f);
    for (int i = 0; i < k.n; ++i) {
        float a = turn + 2*kPi*(i + rng.in(-.30f, .30f))/k.n;
        k.nx[i] = std::cos(a); k.ny[i] = std::sin(a);
        float along = std::fabs(k.nx[i]*ax + k.ny[i]*ay);
        k.d[i] = p.r*lerpf(asp, 1.f, along)*rng.in(.78f, 1.f);
        k.s[i] = steep*rng.in(.6f, 1.5f);
    }
    float a = rng()*2*kPi, m = tilt*rng();
    k.tx = m*std::cos(a); k.ty = m*std::sin(a);
    return k;
}

// A path that wanders: cracks, twigs, roots. Points are `step` apart.
struct Path { std::vector<Vec3> p; };            // z carries the width share, 0..1
inline Path wander(float x, float y, float dir, float length, float step, float bend, float pull, Rng& rng) {
    Path w; float a = dir, turn = 0; int n = std::max(2, (int)(length/step));
    for (int i = 0; i <= n; ++i) {
        w.p.push_back(Vec3(x, y, (float)i/n));
        turn = turn*.6f + rng.in(-bend, bend);
        a += turn + (dir - a)*pull;
        x += std::cos(a)*step; y += std::sin(a)*step;
    }
    return w;
}
// A crack: short straight breaks to and fro about a slowly drifting course.
inline Path split(float x, float y, float dir, float length, float step, Rng& rng) {
    Path w; float drift = 0; int n = std::max(3, (int)(length/step));
    for (int i = 0; i <= n; ++i) {
        w.p.push_back(Vec3(x, y, (float)i/n));
        drift = drift*.93f + rng.in(-.14f, .14f);
        float a = dir + drift + rng.in(-.75f, .75f), l = step*rng.in(.5f, 1.5f);
        x += std::cos(a)*l; y += std::sin(a)*l;
    }
    return w;
}
struct Bit { float x, y, reach; float ax, ay, bx, by, wa, wb, za, zb, sa, sb; int id; };   // a piece of a line
inline void bits(std::vector<Bit>& out, const Path& w, int id, const std::function<float(float)>& width, const std::function<float(float)>& height) {
    float s = 0;
    for (size_t i = 0; i + 1 < w.p.size(); ++i) {
        Vec3 a = w.p[i], b = w.p[i+1];
        float l = std::hypot(b.x - a.x, b.y - a.y), wa = width(a.z), wb = width(b.z);
        Bit k; k.x = (a.x + b.x)*.5f; k.y = (a.y + b.y)*.5f; k.reach = l*.5f + std::max(wa, wb);
        k.ax = a.x - k.x; k.ay = a.y - k.y; k.bx = b.x - k.x; k.by = b.y - k.y;
        k.wa = wa; k.wb = wb; k.za = height(a.z); k.zb = height(b.z); k.sa = s; k.sb = s + l; k.id = id;
        out.push_back(k); s += l;
    }
}
// Where (dx,dy) lies on the piece: along 0..1, across -1..1 of its half width.
inline bool onBit(const Bit& k, float dx, float dy, float& t, float& across, float& w) {
    float vx = k.bx - k.ax, vy = k.by - k.ay, l2 = vx*vx + vy*vy + 1e-12f;
    t = clampf(((dx - k.ax)*vx + (dy - k.ay)*vy)/l2, 0, 1);
    float ex = dx - k.ax - vx*t, ey = dy - k.ay - vy*t;
    w = lerpf(k.wa, k.wb, t);
    float d = std::sqrt(ex*ex + ey*ey);
    if (d >= w) return false;
    across = (vx*ey - vy*ex < 0 ? -d : d)/w;
    return true;
}

// Deals out a random number 0..1 to every piece so that no neighbourhood of
// about `wave` metres ends up with more high ones than another. Chance alone
// makes groups of light stones, and a group is what the eye finds again in the
// next repeat. All values stay in use: only who gets which one changes.
struct Seat { float x, y, area; };
inline std::vector<float> deal(const std::vector<Seat>& at, float L, float wave, Rng& rng) {
    const int n = (int)at.size(); std::vector<float> t((size_t)n), avg((size_t)n);
    for (float& v : t) v = rng();
    const float s2 = 2*sq(wave*.35f);
    std::vector<int> order((size_t)n);
    for (int pass = 0; pass < 6; ++pass) {
        forge::parallelFor(n, [&](int i) {
            float sum = 0, w = 0;
            for (int j = 0; j < n; ++j) {
                float dx = std::fabs(at[(size_t)i].x - at[(size_t)j].x), dy = std::fabs(at[(size_t)i].y - at[(size_t)j].y);
                dx = std::min(dx, L - dx); dy = std::min(dy, L - dy);
                float d2 = dx*dx + dy*dy; if (d2 > s2*4.5f) continue;
                float g = std::exp(-d2/s2)*at[(size_t)j].area; sum += g*t[(size_t)j]; w += g;
            }
            avg[(size_t)i] = sum/w;
        });
        for (int i = 0; i < n; ++i) { t[(size_t)i] -= .9f*(avg[(size_t)i] - .5f); order[(size_t)i] = i; }
        std::sort(order.begin(), order.end(), [&](int a, int b) { return t[(size_t)a] < t[(size_t)b] || (t[(size_t)a] == t[(size_t)b] && a < b); });
        for (int i = 0; i < n; ++i) t[(size_t)order[(size_t)i]] = (i + .5f)/n;
    }
    return t;
}

// Flat round blots with a wavering edge: chewing gum trodden in, spills.
struct Blot { float x, y, reach; float r, wob[3], ph[3]; Vec3 c; float a; int id; };
inline Blot blot(float x, float y, float r, float wobble, Rng& rng) {
    Blot b; b.x = x; b.y = y; b.r = r; b.reach = r*(1.25f + wobble); b.a = 1; b.id = 0;
    for (int i = 0; i < 3; ++i) { b.wob[i] = wobble*rng.in(.2f, 1.f)/(i + 1.5f); b.ph[i] = rng()*2*kPi; }
    return b;
}
// Distance to the rim over the radius: 1 in the middle, 0 on the rim.
inline float inBlot(const Blot& b, float dx, float dy) {
    float a = std::atan2(dy, dx), r = b.r*(1 + b.wob[0]*std::sin(2*a + b.ph[0]) + b.wob[1]*std::sin(3*a + b.ph[1]) + b.wob[2]*std::sin(5*a + b.ph[2]));
    return 1 - std::sqrt(dx*dx + dy*dy)/r;
}
inline void gum(Swatch& sw, int seed, float perMetre2) {
    Rng rng(seed, 61);
    std::vector<Blot> all;
    std::vector<float> r = sizes((int)(perMetre2*sw.Lx*sw.Ly), .0065f, .0185f, 1.3f, rng);
    // Kept apart from each other: a bunch of spots would be found again in the next repeat.
    const std::vector<Place> at = spaced(sw.Lx, (int)r.size(), rng);
    std::vector<Seat> seats; for (const Place& p : at) seats.push_back({ p.x, p.y, 1.f });
    const std::vector<float> pick = deal(seats, sw.Lx, 2.2f/std::sqrt(perMetre2), rng);
    for (const Place& p : at) {
        Blot b = blot(p.x, p.y, r[(size_t)(pick[(size_t)(&p - at.data())]*(r.size() - 1))], .30f, rng);
        b.c = rng.chance(.86f) ? Vec3(.255f, .25f, .245f)*rng.in(.85f, 1.35f) : Vec3(.60f, .575f, .56f);
        b.a = rng.in(.42f, .68f); b.id = p.id; all.push_back(b);
    }
    const int mott = (int)(sw.Lx/.007f);
    lay(sw, all, [&](const Blot& b, float dx, float dy, Texel& q) {
        float in = inBlot(b, dx, dy);
        if (in <= 0) return;
        float n = noise2((b.x + dx)/sw.Lx*mott, (b.y + dy)/sw.Ly*mott, mott, mott, seed + 5), m = sst(0.f, .22f, in);
        q.c = lerp(q.c, b.c*(1 + .10f*n), m*b.a); q.r = lerpf(q.r, .62f, m*b.a);
        q.h = lerpf(q.h, q.h*.35f + .0007f, m);              // it fills the pores and lies a little proud
    });
}

// Takes out what is larger than about `wave` metres: a cloud or a dip that size
// is what the eye finds again in the next repeat. The game lays its own large
// variation over the ground, so nothing is lost. Amounts 0..1.
inline void even(Swatch& sw, float wave, float colour, float height, float rough = 0) {
    Swatch::Level& L = sw.lv[0];
    const int N = sw.Nx, M = 128, S = N/std::min(M, N), G = N/S;
    struct V { float c[3], h, r; };
    std::vector<V> a((size_t)G*G), b(a.size());
    forge::parallelFor(G, [&](int y) { for (int x = 0; x < G; ++x) {
        V v{}; float w = 1.f/(S*S);
        for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) { size_t o = (size_t)(y*S + j)*N + x*S + i;
            v.c[0] += L.c[o].x*w; v.c[1] += L.c[o].y*w; v.c[2] += L.c[o].z*w; v.h += L.h[o]*w; v.r += L.r[o]*w; }
        a[(size_t)y*G + x] = v; } });
    const float sig = std::max(.5f, wave*.30f/sw.Lx*G); const int R = std::min(G/2 - 1, (int)std::ceil(sig*2.6f));
    std::vector<float> g((size_t)R + 1); float tot = 0;
    for (int i = 0; i <= R; ++i) { g[(size_t)i] = std::exp(-.5f*sq(i/sig)); tot += g[(size_t)i]*(i ? 2 : 1); }
    for (float& v : g) v /= tot;
    auto blur = [&](const std::vector<V>& from, std::vector<V>& to, bool across) {
        forge::parallelFor(G, [&](int y) { for (int x = 0; x < G; ++x) { V v{};
            for (int i = -R; i <= R; ++i) { const V& q = across ? from[(size_t)y*G + wrapi(x + i, G)] : from[(size_t)wrapi(y + i, G)*G + x]; float w = g[(size_t)std::abs(i)];
                for (int c = 0; c < 3; ++c) v.c[c] += q.c[c]*w; v.h += q.h*w; v.r += q.r*w; }
            to[(size_t)y*G + x] = v; } }); };
    blur(a, b, true); blur(b, a, false);
    V m{}; for (const V& v : a) { for (int c = 0; c < 3; ++c) m.c[c] += v.c[c]/a.size(); m.h += v.h/a.size(); m.r += v.r/a.size(); }
    forge::parallelFor(N, [&](int y) { for (int x = 0; x < N; ++x) {
        float u = (x + .5f)/S - .5f, v = (y + .5f)/S - .5f; int i = (int)std::floor(u), j = (int)std::floor(v); float fu = u - i, fv = v - j;
        const V& p = a[(size_t)wrapi(j, G)*G + wrapi(i, G)], &q = a[(size_t)wrapi(j, G)*G + wrapi(i+1, G)], &s = a[(size_t)wrapi(j+1, G)*G + wrapi(i, G)], &t = a[(size_t)wrapi(j+1, G)*G + wrapi(i+1, G)];
        auto mix = [&](float A, float B, float C, float D) { return lerpf(lerpf(A, B, fu), lerpf(C, D, fu), fv); };
        size_t o = (size_t)y*N + x; float f[3];
        for (int c = 0; c < 3; ++c) f[c] = lerpf(1.f, m.c[c]/std::max(mix(p.c[c], q.c[c], s.c[c], t.c[c]), .02f), colour);
        L.c[o] = Vec3(L.c[o].x*f[0], L.c[o].y*f[1], L.c[o].z*f[2]);
        L.h[o] -= height*(mix(p.h, q.h, s.h, t.h) - m.h);
        L.r[o] -= rough*(mix(p.r, q.r, s.r, t.r) - m.r); } });
}

// A tile built in several passes. `build` draws into a cleared swatch.
template<class BuildFn>
TileRecipe layered(Tile spec, float radius, BuildFn build) {
    return { spec.name, spec.metres, spec.size, [=](int size, int seed) {
        Swatch s;
        s.begin(spec.metres, spec.metres, spec.metres/size);
        build(s, seed);
        s.finish(radius);
        return s;
    } };
}

} } // namespace materials::under
