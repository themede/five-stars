// texops.cpp - see texops.h.
#include "texops.h"

namespace tex {
using forge::parallelFor;

// ---------------------------------------------------------------- maps ---
Swatch canvas(float metres, int size, Vec3 c, float rough) {
    Swatch s; s.begin(metres, metres, metres/(size - .5f), c, 0, rough);        // -.5: begin rounds up, and a hair over `size` would double it
    return s;
}
static Map channel(const Swatch& s, const std::vector<float>& v) { Map m; m.n = s.Nx; m.L = s.Lx; m.v = v; return m; }
Map height(const Swatch& s) { return channel(s, s.lv[0].h); }
Map mask(const Swatch& s) { return channel(s, s.lv[0].k); }
Map tone(const Swatch& s) {
    Map m(s.Nx, s.Lx); const std::vector<Vec3>& c = s.lv[0].c;
    each(m, [&](float, float, int i, float& x) { x = .2126f*c[i].x + .7152f*c[i].y + .0722f*c[i].z; }); return m;
}
void setHeight(Swatch& s, const Map& h) { s.lv[0].h = h.v; }

float mean(const Map& m) {
    std::vector<double> row((size_t)m.n, 0);
    parallelFor(m.n, [&](int y) { double a = 0; for (int x = 0; x < m.n; ++x) a += m.v[(size_t)y*m.n + x]; row[(size_t)y] = a; });
    double a = 0; for (double r : row) a += r; return (float)(a/((double)m.n*m.n));
}
float quantile(const Map& m, float q) {
    const auto r = std::minmax_element(m.v.begin(), m.v.end()); const float lo = *r.first, hi = *r.second; if (!(hi > lo)) return lo;
    const int B = 8192; std::vector<int> c((size_t)B, 0); const float k = (B - 1)/(hi - lo);
    for (float x : m.v) ++c[(size_t)((x - lo)*k)];
    const double want = (double)saturate(q)*m.v.size(); double have = 0;
    for (int b = 0; b < B; ++b) { have += c[(size_t)b]; if (have >= want) return lo + (b + .5f)/k; }
    return hi;
}
Map norm(const Map& m, float cut) {
    const float a = quantile(m, cut), b = quantile(m, 1 - cut), k = b > a ? 1/(b - a) : 0; Map o = m;
    each(o, [&](float, float, int, float& x) { x = saturate((x - a)*k); }); return o;
}

// ------------------------------------------------------------- filters ---
// A gaussian as three running means. The mean's width is not a whole number of
// texels: the two outermost texels count for a share `a`, chosen so that the
// variance is exactly the one asked for, down to radii below a texel.
struct Box { int r; float a; };
static Box boxFor(float var) {
    Box b; b.r = (int)std::floor((std::sqrt(1 + 12*var) - 1)*.5f); const float w = 2.f*b.r + 1, s = b.r*(b.r + 1.f)*w/3;
    b.a = saturate((w*var - s)/(2*(sq(b.r + 1.f) - var))); return b;
}
Map blur(const Map& m, float radius) {
    const int n = m.n, N = n - 1; const float sig = std::min(radius, m.L)/m.texel(); if (!(sig > .02f)) return m;
    const Box b = boxFor(sig*sig/3); const int r = b.r; const double inv = 1.0/(2.0*r + 1 + 2.0*b.a); Map o(n, m.L);
    parallelFor(n, [&](int y) { std::vector<float> A(m.v.begin() + (size_t)y*n, m.v.begin() + (size_t)(y + 1)*n), B((size_t)n);
        for (int pass = 0; pass < 3; ++pass) { double s = 0; for (int k = -r; k <= r; ++k) s += A[(size_t)(k & N)];
            for (int x = 0; x < n; ++x) { const float out = A[(size_t)((x - r - 1) & N)], in = A[(size_t)((x + r + 1) & N)];
                B[(size_t)x] = (float)((s + b.a*((double)out + in))*inv); s += in - A[(size_t)((x - r) & N)]; }
            A.swap(B); }
        std::copy(A.begin(), A.end(), o.v.begin() + (size_t)y*n); });
    const int W = std::min(64, n);
    parallelFor(n/W, [&](int c) { const int x0 = c*W; std::vector<float> A((size_t)n*W), B((size_t)n*W); std::vector<double> s((size_t)W);
        for (int y = 0; y < n; ++y) std::copy(&o.v[(size_t)y*n + x0], &o.v[(size_t)y*n + x0] + W, &A[(size_t)y*W]);
        for (int pass = 0; pass < 3; ++pass) { std::fill(s.begin(), s.end(), 0.0);
            for (int k = -r; k <= r; ++k) { const float* p = &A[(size_t)(k & N)*W]; for (int x = 0; x < W; ++x) s[(size_t)x] += p[x]; }
            for (int y = 0; y < n; ++y) { const float *out = &A[(size_t)((y - r - 1) & N)*W], *in = &A[(size_t)((y + r + 1) & N)*W], *last = &A[(size_t)((y - r) & N)*W]; float* to = &B[(size_t)y*W];
                for (int x = 0; x < W; ++x) { to[x] = (float)((s[(size_t)x] + b.a*((double)out[x] + in[x]))*inv); s[(size_t)x] += (double)in[x] - last[x]; } }
            A.swap(B); }
        for (int y = 0; y < n; ++y) std::copy(&A[(size_t)y*W], &A[(size_t)y*W] + W, &o.v[(size_t)y*n + x0]); });
    return o;
}

// Halving steps: the mean of two copies a quarter length either side, then an
// eighth and so on, is the mean of evenly spaced samples along the whole length.
Map blurAlong(const Map& m, float angle, float length) {
    Map a = m, b(m.n, m.L); float d = std::min(length, m.L)*.25f/m.texel(); const float cx = std::cos(angle), cy = std::sin(angle);
    for (; d > .2f; d *= .5f) { const float ox = d*cx, oy = d*cy;
        parallelFor(m.n, [&](int y) { for (int x = 0; x < m.n; ++x) b.v[(size_t)y*m.n + x] = .5f*(a.texelAt(x - ox, y - oy) + a.texelAt(x + ox, y + oy)); });
        std::swap(a.v, b.v); }
    return a;
}

// Catmull-Rom weights: bilinear would soften the picture on every warp.
static void crw(float t, float w[4]) { const float t2 = t*t, t3 = t2*t; w[0] = .5f*(-t3 + 2*t2 - t); w[1] = .5f*(3*t3 - 5*t2 + 2); w[2] = .5f*(-3*t3 + 4*t2 + t); w[3] = .5f*(t3 - t2); }
template<class T> static T cubic(const std::vector<T>& v, int n, float fx, float fy, T zero) {
    const float bx = std::floor(fx), by = std::floor(fy); const int x = (int)bx, y = (int)by, N = n - 1; float a[4], b[4]; crw(fx - bx, a); crw(fy - by, b); T s = zero;
    for (int j = 0; j < 4; ++j) { const T* p = &v[(size_t)((y + j - 1) & N)*n]; s = s + (p[(x-1) & N]*a[0] + p[x & N]*a[1] + p[(x+1) & N]*a[2] + p[(x+2) & N]*a[3])*b[j]; }
    return s;
}
Map warp(const Map& m, const Map& dx, const Map& dy, float metres) {
    Map o(m.n, m.L); const float k = metres/m.texel();
    parallelFor(m.n, [&](int y) { for (int x = 0; x < m.n; ++x) { const size_t i = (size_t)y*m.n + x; o.v[i] = cubic(m.v, m.n, x + k*dx.v[i], y + k*dy.v[i], 0.f); } });
    return o;
}
void warp(Swatch& s, const Map& dx, const Map& dy, float metres) {
    const Swatch::Level A = s.lv[0]; Swatch::Level& B = s.lv[0]; const int n = s.Nx; const float k = metres/s.texel();
    parallelFor(n, [&](int y) { for (int x = 0; x < n; ++x) { const size_t i = (size_t)y*n + x; const float fx = x + k*dx.v[i], fy = y + k*dy.v[i];
        B.c[i] = cubic(A.c, n, fx, fy, Vec3(0,0,0)); B.h[i] = cubic(A.h, n, fx, fy, 0.f); B.r[i] = saturate(cubic(A.r, n, fx, fy, 0.f));
        B.k[i] = cubic(A.k, n, fx, fy, 0.f); B.m[i] = saturate(cubic(A.m, n, fx, fy, 0.f)); } });
}

Map slopeBlur(const Map& m, const Map& by, float metres, Slide keep, int steps) {
    const int n = m.n; Map gx(n, m.L), gy(n, m.L); std::vector<double> row((size_t)n, 0);
    parallelFor(n, [&](int y) { double s = 0; for (int x = 0; x < n; ++x) { const size_t i = (size_t)y*n + x;
        const float a = by.px(x-1,y) - by.px(x+1,y), b = by.px(x,y-1) - by.px(x,y+1); gx.v[i] = a; gy.v[i] = b; s += (double)a*a + (double)b*b; } row[(size_t)y] = s; });
    double s = 0; for (double r : row) s += r; const float rms = (float)std::sqrt(s/((double)n*n)); if (!(rms > 0)) return m;
    const float step = metres/m.texel()/steps, k = step/rms, lim = 2*step; Map o(n, m.L);
    parallelFor(n, [&](int y) { for (int x = 0; x < n; ++x) { float fx = (float)x, fy = (float)y, v = m.v[(size_t)y*n + x], sum = v;
        for (int q = 0; q < steps; ++q) { const size_t g = m.idx((int)std::floor(fx + .5f), (int)std::floor(fy + .5f)); float ax = gx.v[g]*k, ay = gy.v[g]*k; const float l = std::sqrt(ax*ax + ay*ay);
            if (l > lim) { ax *= lim/l; ay *= lim/l; } fx += ax; fy += ay; const float t = m.texelAt(fx, fy);
            sum += t; v = keep == Low ? std::min(v, t) : std::max(v, t); }
        o.v[(size_t)y*n + x] = keep == Average ? sum/(steps + 1) : v; } });
    return o;
}

// --------------------------------------------------- reading the shape ---
Curve curvature(const Map& h, float radius) {
    // against a wide and a narrow neighbourhood, so that a broad band has a bright core
    const Map a = blur(h, radius), b = blur(h, radius*.35f); const int n = h.n; Curve c; c.edge = Map(n, h.L); c.cavity = Map(n, h.L);
    std::vector<double> row((size_t)n, 0);
    parallelFor(n, [&](int y) { double s = 0; for (int x = 0; x < n; ++x) { const size_t i = (size_t)y*n + x; const float d = h.v[i] - .5f*(a.v[i] + b.v[i]); c.edge.v[i] = d; s += (double)d*d; } row[(size_t)y] = s; });
    double s = 0; for (double r : row) s += r;
    const float k = 1/std::max(2.5f*(float)std::sqrt(s/((double)n*n)), 2e-3f*radius);       // the floor keeps a flat with a little grain flat
    parallelFor(n, [&](int y) { for (int x = 0; x < n; ++x) { const size_t i = (size_t)y*n + x; const float d = c.edge.v[i]*k; c.edge.v[i] = saturate(d); c.cavity.v[i] = saturate(-d); } });
    return c;
}

Map occlusion(const Map& h, float radius) {
    // The horizon in 16 directions. A step far away stands for a wide patch of
    // the surface, so it reads the height blurred to that width: single high
    // texels then leave no rings and spokes. What a step sees fades out towards
    // the end of the reach.
    const int D = 16, S = 7, n = h.n;
    const float t = h.texel(), R = std::max(1.3f*radius, 1.5f*t);
    struct Ring { Map m; int f; float k, ox[D], oy[D]; };       // f: how many times coarser than h, a power of two
    std::vector<Ring> ring;
    for (int s = 0; s < S; ++s) {
        const float far = R*std::pow((s + .8f)/S, 1.7f);
        if (far < .8f*t && s + 1 < S) continue;
        Ring g;
        const float r = std::max(far, t), sig = .28f*r/t;
        g.f = 1;
        while (g.f*2 <= sig*1.4f && n/(g.f*2) >= 32) g.f *= 2;
        g.k = 1.25f*(1 - sq(std::min(1.f, r/R))*.85f)/r;        // 1.25: as dark on average as the plain search in Swatch::finish
        const Map soft = sig > .35f ? blur(h, sig*t) : h;
        g.m = Map(n/g.f, h.L);
        if (g.f == 1) g.m.v = soft.v;
        else each(g.m, [&](float, float, int i, float& v) {
            const int x = i % g.m.n*g.f + g.f/2, y = i/g.m.n*g.f + g.f/2;
            v = .25f*(soft.px(x, y) + soft.px(x - 1, y) + soft.px(x, y - 1) + soft.px(x - 1, y - 1));
        });
        for (int d = 0; d < D; ++d) { const float a = 2*kPi*(d + .5f*(s & 1))/D; g.ox[d] = std::cos(a)*r/t; g.oy[d] = std::sin(a)*r/t; }
        ring.push_back(std::move(g));
    }
    Map o(n, h.L);
    parallelFor(n, [&](int y) {
        // A row at a time: the weights between the texels of a ring come round
        // again every f texels, so they are worked out once.
        std::vector<float> best((size_t)n*D, 0.f), line((size_t)n + 2), part((size_t)n);
        std::vector<int> cell((size_t)n);
        const float* own = &h.v[(size_t)y*n];
        for (const Ring& g : ring) {
            const int c = g.m.n, f = g.f;
            const float inv = 1.f/f;
            for (int d = 0; d < D; ++d) {
                const float fy = (y + .5f + g.oy[d])*inv - .5f, x0 = (.5f + g.ox[d])*inv - .5f;
                const int Y = (int)std::floor(fy), X = (int)std::floor(x0);
                const float *a = &g.m.v[(size_t)(Y & (c-1))*c], *b = &g.m.v[(size_t)((Y+1) & (c-1))*c], wy = fy - Y, k = g.k;
                for (int i = 0; i < c + 2; ++i) { const int j = (X + i) & (c-1); line[i] = a[j] + (b[j] - a[j])*wy; }
                float* top = &best[(size_t)d*n];
                const float* l = line.data();
                if (f == 1) {
                    const float wx = x0 - X;
                    for (int x = 0; x < n; ++x) { const float s = (l[x] + (l[x+1] - l[x])*wx - own[x])*k; top[x] = s > top[x] ? s : top[x]; }
                    continue;
                }
                for (int i = 0; i < f; ++i) { const float p = x0 - X + i*inv; cell[i] = p >= 1; part[i] = p - cell[i]; }
                for (int q = 0; q < c; ++q) for (int i = 0; i < f; ++i) {
                    const float *e = l + q + cell[i], s = (e[0] + (e[1] - e[0])*part[i] - own[q*f + i])*k;
                    float& w = top[q*f + i];
                    w = s > w ? s : w;
                }
            }
        }
        float* out = &o.v[(size_t)y*n];
        std::vector<float> occ((size_t)n, 0.f);
        for (int d = 0; d < D; ++d) { const float* b = &best[(size_t)d*n]; for (int x = 0; x < n; ++x) occ[x] += b[x]/std::sqrt(1 + b[x]*b[x]); }
        for (int x = 0; x < n; ++x) out[x] = 1 - occ[x]/D;
    });
    return o;
}

Map drips(const Map& h, const Map& source, const Drip& d) {
    const int n = h.n, N = n - 1; const float t = h.texel(); const Map s = blur(h, std::max(.0015f, .7f*t)); Map o(n, h.L);
    std::vector<float> keep((size_t)n), now((size_t)n, 0), next((size_t)n, 0);
    const int fine = std::max(4, std::min(n/3, (int)(h.L/.012f))), wide = std::max(3, (int)(h.L/.09f));
    for (int x = 0; x < n; ++x) { const float u = (x + .5f)/n;        // every streak has its own reach, so the lower ends are ragged
        const float own = .3f + 1.4f*saturate(.5f + .9f*noise2(u, .5f, fine, 1, d.seed + 71) + .7f*noise2(u, .5f, wide, 1, d.seed + 72)); keep[(size_t)x] = std::exp(-t/std::max(t, d.length*own)); }
    const int cu = std::max(3, (int)(h.L/.06f)), cv = std::max(2, (int)(h.L/.25f));
    // which share of the water leaves its column to the left and to the right: down the relief, and both ways where the wall ahead steps out
    std::vector<float> left((size_t)n*n), right((size_t)n*n); const int ahead = d.up ? 1 : -1;
    parallelFor(n, [&](int y) { for (int x = 0; x < n; ++x) { const size_t i = (size_t)y*n + x; const float a = clampf(d.aside*(s.px(x-1,y) - s.px(x+1,y))/(2*t) + 2*d.wander*noise2((x + .5f)/n, (y + .5f)/n, cu, cv, d.seed + 73), -1, 1);
        const float k = std::min(1.f, std::max(std::fabs(a), 2*d.aside*(s.px(x,y + ahead) - s.px(x,y))/t)); left[i] = .5f*(k - a); right[i] = .5f*(k + a); } });
    const int rounds = 1 + clampf(std::ceil(4*d.length/h.L), 1, 8);    // round and round until the wrap has settled
    for (int q = 0; q < rounds*n; ++q) { const int y = d.up ? q % n : N - q % n; const float *l = &left[(size_t)y*n], *r = &right[(size_t)y*n], *src = &source.v[(size_t)y*n];
        std::fill(next.begin(), next.end(), 0.f);
        for (int x = 0; x < n; ++x) { const float a = now[(size_t)x]*keep[(size_t)x] + src[x]*t; if (a <= 0) continue;
            next[(size_t)x] += a*(1 - l[x] - r[x]); next[(size_t)((x - 1) & N)] += a*l[x]; next[(size_t)((x + 1) & N)] += a*r[x]; }
        now.swap(next); if (q >= (rounds - 1)*n) std::copy(now.begin(), now.end(), o.v.begin() + (size_t)y*n); }
    std::vector<float> wet; for (size_t i = 0; i < o.v.size(); i += 7) if (o.v[i] > 1e-7f) wet.push_back(o.v[i]); if (wet.empty()) return o;
    const size_t at = (size_t)(.90*(wet.size() - 1)); std::nth_element(wet.begin(), wet.begin() + at, wet.end()); const float k = 1/std::max(wet[at], 1e-9f);
    each(o, [&](float, float, int, float& x) { const float a = x*k; x = 1.25f*a/(1 + a); if (x > 1) x = 1; }); return o;      // a wall soaks up only so much: where streams meet it does not turn black
}

// ------------------------------------------------------------- scatter ---
std::vector<Spot> spots(float L, float spacing, int seed, float keep, const Map* where) {
    // Cells that hold one place at most. In every round each free cell offers a
    // random one; it stays if it is far enough from all that already stay and
    // has the best number among this round's offers nearby. No order, so it
    // runs on every thread and always comes out the same.
    const int g = std::max(1, (int)std::ceil(L/(spacing*.70710678f))); const float c = L/g, r2 = spacing*spacing; const size_t T = (size_t)g*g;
    struct Cand { float x = 0, y = 0; uint32_t rank = 0; char state = 0; }; std::vector<Cand> a(T);       // state: 0 free, 1 offered, 2 stays
    auto rows = [&](const std::function<void(int)>& f) { if (g >= 96) parallelFor(g, f); else for (int y = 0; y < g; ++y) f(y); };
    auto clash = [&](int x, int y, char state, bool rank) { const Cand& me = a[(size_t)y*g + x];
        for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) { if (!i && !j) continue; const int X = wrapi(x + i, g), Y = wrapi(y + j, g); const Cand& o = a[(size_t)Y*g + X];
            if (&o == &me || o.state != state || (rank && (o.rank < me.rank || (o.rank == me.rank && &o < &me)))) continue;
            float dx = std::fabs(o.x - me.x), dy = std::fabs(o.y - me.y); dx = std::min(dx, L - dx); dy = std::min(dy, L - dy); if (dx*dx + dy*dy < r2) return true; }
        return false; };
    std::vector<char> next(T);
    for (int round = 0; round < 14; ++round) {
        rows([&](int y) { for (int x = 0; x < g; ++x) { Cand& o = a[(size_t)y*g + x]; if (o.state == 2) continue;
            o.x = (x + hf(x, y, seed*61 + round*3))*c; o.y = (y + hf(x, y, seed*61 + round*3 + 1))*c; o.rank = hsh(x, y, seed*61 + round*3 + 2); o.state = 0; } });
        rows([&](int y) { for (int x = 0; x < g; ++x) { const size_t i = (size_t)y*g + x; next[i] = a[i].state == 2 ? 2 : clash(x, y, 2, false) ? 0 : 1; } });
        for (size_t i = 0; i < T; ++i) a[i].state = next[i];
        rows([&](int y) { for (int x = 0; x < g; ++x) { const size_t i = (size_t)y*g + x; next[i] = a[i].state == 1 ? (clash(x, y, 1, true) ? 0 : 2) : a[i].state; } });
        for (size_t i = 0; i < T; ++i) a[i].state = next[i];
    }
    std::vector<Spot> o; for (int y = 0; y < g; ++y) for (int x = 0; x < g; ++x) { const Cand& q = a[(size_t)y*g + x]; if (q.state != 2) continue;
        Spot s; s.u = q.x/L; s.v = q.y/L; s.r = spacing*.5f; s.id = (int)(hsh(x, y, seed*61 + 57) & 0x7fffffff); s.turn = 2*kPi*s.rnd(-1);
        if (s.rnd(-2) < keep*(where ? where->at(s.u, s.v) : 1.f)) o.push_back(s); }
    return o;
}

std::vector<Spot> pack(float L, int count, float rmin, float rmax, float skew, int seed, float gap) {
    std::vector<float> r((size_t)count); for (int i = 0; i < count; ++i) r[(size_t)i] = lerpf(rmin, rmax, std::pow(hf(i, 1, seed), skew));
    std::sort(r.begin(), r.end(), std::greater<float>());
    struct Grid { int n; float cell, top; std::vector<std::vector<int>> of; }; std::vector<Grid> grids; std::vector<Spot> o; o.reserve(r.size());   // one grid per halving of the size
    for (int i = 0; i < count; ++i) { const float R = r[(size_t)i];
        if (grids.empty() || R < grids.back().top*.5f) { Grid g; g.top = R; g.n = std::max(1, std::min(1024, (int)(L/(2*R)))); g.cell = L/g.n; g.of.resize((size_t)g.n*g.n); grids.push_back(std::move(g)); }
        for (int t = 0; t < 12; ++t) { const float x = hf(i, 2 + 2*t, seed)*L, y = hf(i, 3 + 2*t, seed)*L; bool room = true;
            for (const Grid& g : grids) { const float D = (R + g.top)*gap; const int x0 = (int)std::floor((x - D)/g.cell), x1 = std::min((int)std::floor((x + D)/g.cell), x0 + g.n - 1), y0 = (int)std::floor((y - D)/g.cell), y1 = std::min((int)std::floor((y + D)/g.cell), y0 + g.n - 1);
                for (int b = y0; room && b <= y1; ++b) for (int a = x0; room && a <= x1; ++a) for (int j : g.of[(size_t)wrapi(b, g.n)*g.n + wrapi(a, g.n)]) {
                    float dx = std::fabs(o[(size_t)j].u*L - x), dy = std::fabs(o[(size_t)j].v*L - y); dx = std::min(dx, L - dx); dy = std::min(dy, L - dy);
                    if (dx*dx + dy*dy < sq((R + o[(size_t)j].r)*gap)) { room = false; break; } }
                if (!room) break; }
            if (!room) continue;
            Grid& g = grids.back(); const int a = std::min(g.n - 1, (int)(x/g.cell)), b = std::min(g.n - 1, (int)(y/g.cell)); g.of[(size_t)b*g.n + a].push_back((int)o.size());
            Spot s; s.u = x/L; s.v = y/L; s.r = R; s.id = (int)(hsh(i, 99, seed) & 0x7fffffff); s.turn = 2*kPi*s.rnd(-1); o.push_back(s); break; } }
    return o;
}

static void addTo(Blocks& B, int id, float x0, float y0, float x1, float y1) {                       // a box in texels, any place, into the blocks it touches
    const int a0 = (int)std::floor(x0/B.side), a1 = std::min((int)std::floor(x1/B.side), a0 + B.across - 1), b0 = (int)std::floor(y0/B.side), b1 = std::min((int)std::floor(y1/B.side), b0 + B.across - 1);
    for (int b = b0; b <= b1; ++b) for (int a = a0; a <= a1; ++a) B.of[(size_t)wrapi(b, B.across)*B.across + wrapi(a, B.across)].push_back(id);
}
static Blocks emptyBlocks(int n) { Blocks B; B.side = std::min(64, n); B.across = n/B.side; B.of.resize((size_t)B.across*B.across); return B; }
Blocks blocksOf(int n, const std::vector<Spot>& at, float L, float reach) {
    Blocks B = emptyBlocks(n); for (size_t k = 0; k < at.size(); ++k) { const float cx = at[k].u*n, cy = at[k].v*n, r = at[k].r*reach*n/L + 1; addTo(B, (int)k, cx - r, cy - r, cx + r, cy + r); }
    return B;
}

// --------------------------------------------------- lines that grow ---
Map draw(int n, float L, const std::vector<Stroke>& s) {
    struct Seg { float ax, ay, dx, dy, wa, wb; }; std::vector<Seg> g; Blocks B = emptyBlocks(n); const float k = n/L;
    for (const Stroke& q : s) for (size_t i = 0; i + 1 < q.p.size(); ++i) { const Vec3 a = q.p[i], b = q.p[i+1];
        Seg e{ a.x*k, a.y*k, (b.x - a.x)*k, (b.y - a.y)*k, a.z*k*.5f, b.z*k*.5f }; e.ax -= std::floor(e.ax/n)*n; e.ay -= std::floor(e.ay/n)*n;
        const float r = std::max(.75f, std::max(e.wa, e.wb)) + 1; addTo(B, (int)g.size(), std::min(e.ax, e.ax + e.dx) - r, std::min(e.ay, e.ay + e.dy) - r, std::max(e.ax, e.ax + e.dx) + r, std::max(e.ay, e.ay + e.dy) + r); g.push_back(e); }
    Map o(n, L);
    parallelFor((int)B.of.size(), [&](int b) { const int bx = (b % B.across)*B.side, by = (b/B.across)*B.side;
        for (int id : B.of[(size_t)b]) { const Seg& e = g[(size_t)id]; const float r = std::max(.75f, std::max(e.wa, e.wb)), l2 = e.dx*e.dx + e.dy*e.dy;
            for (int oy = -1; oy <= 1; ++oy) for (int ox = -1; ox <= 1; ++ox) { const float ax = e.ax + ox*n - .5f, ay = e.ay + oy*n - .5f;
                const int x0 = std::max(bx, (int)std::ceil(std::min(ax, ax + e.dx) - r)), x1 = std::min(bx + B.side - 1, (int)std::floor(std::max(ax, ax + e.dx) + r));
                const int y0 = std::max(by, (int)std::ceil(std::min(ay, ay + e.dy) - r)), y1 = std::min(by + B.side - 1, (int)std::floor(std::max(ay, ay + e.dy) + r));
                for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) { const float qx = x - ax, qy = y - ay, t = l2 > 0 ? saturate((qx*e.dx + qy*e.dy)/l2) : 0;
                    const float w = lerpf(e.wa, e.wb, t); if (w <= 0) continue; const float ww = std::max(w, .75f), d = std::sqrt(sq(qx - e.dx*t) + sq(qy - e.dy*t)); if (d >= ww) continue;
                    float& v = o.v[(size_t)y*n + x]; v = std::max(v, (1 - d/ww)*std::min(1.f, w/.75f)); } } } });
    return o;
}

std::vector<Stroke> growCracks(float L, const Crack& c, int seed) {
    const float step = std::max(L/900, .001f); const int G = std::max(1, (int)std::ceil(L/step));
    std::vector<int> owner((size_t)G*G, -1); auto cellOf = [&](float x, float y) { return (size_t)wrapi((int)std::floor(y/L*G), G)*G + wrapi((int)std::floor(x/L*G), G); };
    struct Job { float x, y, dir, len, w; int parent, depth; }; std::vector<Job> jobs; std::vector<Stroke> out;
    for (int i = 0; i < c.count; ++i) { const float q = hf(i, 5, seed); jobs.push_back({ hf(i, 1, seed)*L, hf(i, 2, seed)*L, c.angle + c.spread*(2*hf(i, 3, seed) - 1), c.length*(i ? .3f + .7f*q*q : 1.f), c.width*(i ? .5f + .5f*hf(i, 6, seed) : 1.f), -1, 0 }); }
    auto wobble1 = [&](float s, float wave, int k) { return noise(Vec3(s/wave, k*17.31f + .5f, seed*.713f + .37f)); };
    for (size_t j = 0; j < jobs.size(); ++j) { const Job J = jobs[j]; const int me = (int)j; std::vector<Vec3> half[2];
        for (int e = 0; e < (J.depth ? 1 : 2); ++e) {                       // a main crack opens in the middle and runs out both ways, a branch only away from its parent
            const float len = J.depth ? J.len : J.len*.5f; float x = J.x, y = J.y, s = 0; const int steps = std::max(3, (int)(len/step)); const float dir0 = J.dir + e*kPi; const int k = me*2 + e;
            half[e].push_back(Vec3(x, y, J.w)); size_t was = cellOf(x, y);
            for (int i = 1; i <= steps; ++i) { s += step; const float t = (float)i/steps;
                float a = dir0 + c.wander*(1.6f*wobble1(s, c.length*.35f, k) + 1.5f*wobble1(s, c.length*.07f, k + 5000) + 1.1f*wobble1(s, step*3, k + 9000));
                if (c.weak) { float best = -1e9f, at = a;                       // look a little way ahead in several directions, prefer the weak ones
                    for (int q = -8; q <= 8; ++q) { const float o = q*.22f; float got = 0; for (int f = 1; f <= 5; ++f) got = got + c.weak->at((x + std::cos(a + o)*step*f*1.6f)/L, (y + std::sin(a + o)*step*f*1.6f)/L)*.2f;
                        const float score = c.pull*got - .22f*o*o; if (score > best) { best = score; at = a + o; } }
                    a = at; }
                x += std::cos(a)*step; y += std::sin(a)*step;
                const float w = J.w*std::pow(1 - t, .65f)*(1 + .7f*wobble1(s, c.length*.03f, k + 13000));
                half[e].push_back(Vec3(x, y, std::max(0.f, w)));
                const size_t cell = cellOf(x, y); const int o = owner[cell]; if (cell != was) { if (o >= 0 && o != me && !(o == J.parent && i < 8)) break; owner[cell] = me; was = cell; }
                if (J.depth < 2 && hf(i, k, seed + 11) < c.fork*step/(J.depth ? 1.6f*len : 2*len) && t < .8f)
                    jobs.push_back({ x, y, a + (hf(i, k, seed + 12) < .5f ? -1.f : 1.f)*(.45f + .7f*hf(i, k, seed + 13)), len*(1 - t)*(.35f + .6f*hf(i, k, seed + 14)), w*.7f, me, J.depth + 1 }); } }
        Stroke q; for (size_t i = half[1].size(); i-- > 1;) q.p.push_back(half[1][i]); q.p.insert(q.p.end(), half[0].begin(), half[0].end()); out.push_back(std::move(q)); }
    return out;
}
Map cracks(int n, float L, const Crack& c, int seed) {
    const Map d = draw(n, L, growCracks(L, c, seed)); const int f = std::max(4, std::min(n/4, (int)(L/(c.width*2.5f))));     // fray the edges
    const Map a = make(n, L, [&](float u, float v) { return fbm2(u, v, f, f, 2, seed + 41); }), b = make(n, L, [&](float u, float v) { return fbm2(u, v, f, f, 2, seed + 42); });
    return warp(d, a, b, c.width*1.1f);
}
Map scratches(int n, float L, const Scratch& c, int seed) {
    std::vector<Stroke> s; const int P = 10;
    for (int i = 0; i < c.count; ++i) { float x = hf(i, 1, seed)*L, y = hf(i, 2, seed)*L, a = c.angle + c.spread*(2*hf(i, 3, seed) - 1); const float q = hf(i, 4, seed), len = c.length*(.2f + .8f*q*q), w = c.width*(.4f + .6f*hf(i, 5, seed)), turn = c.bend*(2*hf(i, 6, seed) - 1)*2/P;
        Stroke k; for (int p = 0; p <= P; ++p) { const float t = (float)p/P; k.p.push_back(Vec3(x, y, w*std::sqrt(std::max(0.f, 4*t*(1 - t))))); x += std::cos(a)*len/P; y += std::sin(a)*len/P; a += turn; } s.push_back(std::move(k)); }
    Map o = draw(n, L, s); each(o, [](float, float, int, float& x) { x = saturate(x); }); return o;
}

// -------------------------------------------------------------- layers ---
Map fill(Map& h, const Map& level, float soft) {
    Map o(h.n, h.L); const float s = std::max(soft, 1e-6f);
    each(h, [&](float, float, int i, float& x) { const float d = (level.v[i] - x)/s; o.v[i] = sst(-.5f, 1, d);
        x = d <= -1 ? x : d >= 1 ? level.v[i] : x + s*.25f*sq(d + 1); });             // a parabola joins the shape and the level without a crease
    return o;
}
Map fill(Map& h, float level, float soft) { return fill(h, Map(h.n, h.L, level), soft); }

void over(Swatch& base, const Swatch& top, const Map& where, float soft) {
    // the lift that moves the top layer from wholly under to wholly over the base, whatever their heights are
    const Swatch::Level& T = top.lv[0]; Swatch::Level& B = base.lv[0]; Map d(base.Nx, base.Lx); each(d, [&](float, float, int i, float& x) { x = T.h[i] - B.h[i]; });
    const float lo = quantile(d, .001f), hi = quantile(d, .999f), s = std::max(soft, 1e-6f);
    each(base, [&](float, float, int i, Swatch::Px& p) { const float w = saturate(where.v[i]); if (w <= 0) return;
        const float lift = w < .5f ? lerpf(-hi - s, 0, w*2) : lerpf(0, -lo + s, w*2 - 1), a = w >= 1 ? 1 : sst(-s, s, d.v[i] + lift); if (a <= 0) return;
        p.c = lerp(p.c, T.c[i], a); p.h = lerpf(p.h, T.h[i], a); p.r = lerpf(p.r, T.r[i], a); p.k = lerpf(p.k, T.k[i], a); p.m = lerpf(p.m, T.m[i], a); });
}

Swatch finer(float metres, int size, int k, float reach, const std::function<void(Swatch&)>& draw) {
    int f = 1; while (f < k && size*f*2 <= 4096) f *= 2;
    Swatch s = canvas(metres, size*f); draw(s); if (f == 1) { s.finish(reach); return s; }
    Swatch o = canvas(metres, size); const Swatch::Level& A = s.lv[0]; const float inv = 1.f/(f*f), t = s.texel(); const int n = s.Nx;
    each(o, [&](float, float, int i, Swatch::Px& p) { const int x0 = (i % size)*f, y0 = (i/size)*f; Vec3 c(0,0,0); float h = 0, r = 0, m = 0, q = 0, sx = 0, sy = 0, ss = 0;
        for (int y = y0; y < y0 + f; ++y) for (int x = x0; x < x0 + f; ++x) { const size_t j = (size_t)y*n + x; c = c + A.c[j]*inv; h += A.h[j]*inv; r += A.r[j]*inv; m += A.m[j]*inv; q += A.k[j]*inv;
            const float gx = clampf((A.h[(size_t)y*n + ((x+1) & (n-1))] - A.h[(size_t)y*n + ((x-1) & (n-1))])/(2*t), -1, 1), gy = clampf((A.h[(size_t)((y+1) & (n-1))*n + x] - A.h[(size_t)((y-1) & (n-1))*n + x])/(2*t), -1, 1); sx += gx*inv; sy += gy*inv; ss += (gx*gx + gy*gy)*inv; }
        p.c = c; p.h = h; p.k = q; p.m = m; p.r = widen(r, std::max(0.f, ss - sx*sx - sy*sy)); });       // the slopes the texel lost
    o.finish(reach); return o;
}

// ------------------------------------------------------------- erosion ---
// Drops of water, one after another. A drop rolls downhill with a little
// momentum, takes material while it is fast and carries less than it could, and
// drops it where the ground flattens. Both go through a round brush a few texels
// wide, so a drop leaves a groove and not a row of pits. Worked out on a grid no
// finer than `scale` and no larger than 512; the detail below that is kept and
// put back on top.
Worn erode(const Map& h, const Weather& e, int seed) {
    int g = h.n;
    while (g > 512 || (g > 64 && h.L/(g/2) <= e.scale)) g /= 2;
    const int f = h.n/g, N = g - 1;
    const float t = h.L/g;
    Map a(g, h.L);
    if (f == 1) a = h;
    else { const Map s = blur(h, .45f*t); each(a, [&](float u, float v, int, float& x) { x = s.at(u, v); }); }
    const Map was = a;
    const size_t T = (size_t)g*g;
    Map silt(g, h.L), path(g, h.L);
    each(a, [&](float, float, int, float& x) { x /= t; });        // in texels: the same numbers then work at any size
    auto at = [&](int x, int y) { return (size_t)(y & N)*g + (x & N); };

    struct Dab { int x, y; float w; };
    std::vector<Dab> brush;
    float whole = 0;
    for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x) {
        const float w = std::max(0.f, 3 - std::sqrt((float)(x*x + y*y)));
        if (w > 0) { brush.push_back({ x, y, w }); whole += w; }
    }
    for (Dab& b : brush) b.w /= whole;
    auto put = [&](float px, float py, float amount) {            // > 0 lays down, < 0 takes away
        const int x = (int)std::lround(px), y = (int)std::lround(py);
        for (const Dab& b : brush) { const size_t i = at(x + b.x, y + b.y); a.v[i] += amount*b.w; silt.v[i] = std::max(0.f, silt.v[i] + amount*b.w); }
    };
    const int drops = (int)(.5f*T*saturate(e.wash));
    for (int q = 0; q < drops; ++q) {
        float x = hf(q, 1, seed + 71)*g, y = hf(q, 2, seed + 72)*g, dx = 0, dy = 0, speed = 1, water = 1, load = 0;
        for (int step = 0; step < 48; ++step) {
            const int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
            const float fx = x - x0, fy = y - y0;
            const size_t i00 = at(x0, y0), i10 = at(x0+1, y0), i01 = at(x0, y0+1), i11 = at(x0+1, y0+1);
            const float a00 = a.v[i00], a10 = a.v[i10], a01 = a.v[i01], a11 = a.v[i11];
            const float gx = lerpf(a10 - a00, a11 - a01, fy), gy = lerpf(a01 - a00, a11 - a10, fx);
            dx = dx*.1f - gx*.9f; dy = dy*.1f - gy*.9f;
            const float len = std::sqrt(dx*dx + dy*dy);
            if (len < 1e-5f) break;
            dx /= len; dy /= len;
            const float nx = x + dx, ny = y + dy;
            const int x1 = (int)std::floor(nx), y1 = (int)std::floor(ny);
            const float now = lerpf(lerpf(a00, a10, fx), lerpf(a01, a11, fx), fy);
            const float next = lerpf(lerpf(a.v[at(x1, y1)], a.v[at(x1+1, y1)], nx - x1), lerpf(a.v[at(x1, y1+1)], a.v[at(x1+1, y1+1)], nx - x1), ny - y1);
            const float fallen = now - next, can = std::max(fallen, .01f)*speed*water*3;
            path.v[i00] += water;
            if (fallen < 0) { const float d = std::min(load, -fallen); put(x, y, d); load -= d; }         // a pit: fill it
            else if (load > can) { const float d = (load - can)*.3f; put(x, y, d); load -= d; }
            else { const float d = std::min((can - load)*.3f, fallen); put(x, y, -d); load += d; }
            speed = std::sqrt(std::max(0.f, speed*speed*.9f + fallen*3)); water *= .97f;
            x = nx; y = ny;
        }
        put(x, y, load);
    }
    // what is steeper than the angle of rest slides down
    static const int ox[8] = { 1,-1,0,0,1,1,-1,-1 }, oy[8] = { 0,0,1,-1,1,-1,1,-1 };
    static const float far8[8] = { 1,1,1,1,1.4142f,1.4142f,1.4142f,1.4142f };
    Map b = a;
    for (int q = 0, n = (int)(60*saturate(e.crumble)); q < n; ++q) {
        auto slides = [&](int x, int y, int k) { const float d = a.v[at(x, y)] - a.v[at(x + ox[k], y + oy[k])] - e.rest*far8[k]; return d > 0 ? d*.09f : 0.f; };
        parallelFor(g, [&](int y) { for (int x = 0; x < g; ++x) {
            const size_t i = at(x, y);
            float d = 0;
            for (int k = 0; k < 8; ++k) d += slides(x + ox[k], y + oy[k], k ^ (k < 4 ? 1 : 3)) - slides(x, y, k);
            b.v[i] = a.v[i] + d;
            silt.v[i] = std::max(0.f, silt.v[i] + d);
        } });
        a.v.swap(b.v);
    }
    each(a, [&](float, float, int i, float& x) { x = x*t - was.v[i]; });                    // the change alone, added to the full detail
    silt = blur(silt, 1.2f*t); path = blur(path, .8f*t);
    Worn o;
    o.h = h; o.silt = Map(h.n, h.L); o.path = Map(h.n, h.L);
    const float ks = 1/std::max(quantile(silt, .97f), .02f), kp = 1/std::max(quantile(path, .99f), 1e-6f);
    each(o.h, [&](float u, float v, int i, float& x) {
        x += a.at(u, v);
        o.silt.v[i] = saturate(silt.at(u, v)*ks);
        o.path.v[i] = saturate(path.at(u, v)*kp);
    });
    return o;
}

Map bank(const Map& h, float slope) {
    if (slope <= 0) return h;
    Map o = h;
    const int n = h.n, block = 64;
    const float drop = slope*h.L/n;
    // twice round the tile each way, so the wrap is settled as well
    parallelFor(n, [&](int y) {
        float* r = &o.v[(size_t)y*n];
        for (int i = 1; i < 2*n; ++i) r[i % n] = std::max(r[i % n], r[(i - 1) % n] - drop);
        for (int i = 2*n - 2; i >= 0; --i) r[i % n] = std::max(r[i % n], r[(i + 1) % n] - drop);
    });
    parallelFor((n + block - 1)/block, [&](int b) {
        const int x0 = b*block, x1 = std::min(n, x0 + block);
        auto pull = [&](int to, int from) {
            float* a = &o.v[(size_t)(to % n)*n];
            const float* q = &o.v[(size_t)(from % n)*n];
            for (int x = x0; x < x1; ++x) a[x] = std::max(a[x], q[x] - drop);
        };
        for (int i = 1; i < 2*n; ++i) pull(i, i - 1);
        for (int i = 2*n - 2; i >= 0; --i) pull(i, i + 1);
    });
    // the bank would carry every notch of the rim down as a streak
    o = blur(o, 1.6f*h.L/n);
    each(o, [&](float, float, int i, float& x) { x = std::max(x, h.v[i]); });
    return o;
}
void settle(Swatch& s, float reach, float slope) {
    if (slope <= 0) { s.finish(reach); return; }
    Map shade = occlusion(height(s), reach);
    setHeight(s, bank(height(s), slope));
    s.finish(0);                                    // 0: the bake keeps the shade it is given
    s.lv[0].ao.swap(shade.v);
}

// ----------------------------------------------------- less repetition ---
std::vector<float> deal(int n, const std::function<int(float u, float v)>& whose, int seed) {
    // How much of every piece lies in each square of an 8 by 8 grid, and of the
    // same grid moved by half a square. A piece touches few squares: a short list.
    const int fine = 256, cells = 8, span = fine/cells, C = cells*cells*2;
    struct Part { int cell; float area; };
    std::vector<std::vector<Part>> parts(n);
    auto add = [&](int piece, int cell) {
        for (Part& p : parts[piece]) if (p.cell == cell) { p.area += 1; return; }
        parts[piece].push_back({ cell, 1 });
    };
    for (int y = 0; y < fine; ++y) for (int x = 0; x < fine; ++x) {
        const int own = whose((x + .5f)/fine, (y + .5f)/fine);
        if (own < 0 || own >= n) continue;
        add(own, y/span*cells + x/span);
        add(own, C/2 + ((y + span/2) % fine)/span*cells + ((x + span/2) % fine)/span);
    }
    std::vector<float> tone(n);
    uint32_t draw = 0;
    auto rng = [&](int k) { const uint32_t i = draw++; return std::min(k - 1, (int)(hf((int)(i & 0xffff), (int)(i >> 16), seed + 811)*k)); };
    for (int i = 0; i < n; ++i) tone[i] = (i + .5f)/n*2 - 1;
    for (int i = n - 1; i > 0; --i) std::swap(tone[i], tone[rng(i + 1)]);
    std::vector<float> sum(C, 0.f), change(C, 0.f);
    for (int i = 0; i < n; ++i) for (const Part& p : parts[i]) sum[p.cell] += p.area*tone[i];
    // swap two pieces whenever that brings the squares closer to the middle tone
    for (int pass = 0; pass < 40*n; ++pass) {
        const int a = rng(n), b = rng(n);
        const float d = tone[b] - tone[a];
        for (const Part& p : parts[a]) change[p.cell] += p.area*d;
        for (const Part& p : parts[b]) change[p.cell] -= p.area*d;
        float gain = 0;
        for (int side : { a, b }) for (const Part& p : parts[side]) {
            const float m = change[p.cell];
            gain += m*(2*sum[p.cell] + m);
            sum[p.cell] += m; change[p.cell] = 0;
        }
        if (gain < 0) { std::swap(tone[a], tone[b]); continue; }
        for (const Part& p : parts[a]) sum[p.cell] -= p.area*d;
        for (const Part& p : parts[b]) sum[p.cell] += p.area*d;
    }
    return tone;
}
void calm(Swatch& s, float keep) {
    // On a copy 128 texels wide, in hundredths of sRGB: for every patch of 1/21 of
    // the tile, the patch elsewhere that is most like it and how unlike that one is.
    // Elsewhere is a sixth of the tile away, or a large stain is its own double.
    const int size = s.Nx, n = std::min(size, 128), f = size/n, B = 6, step = 2, side = n/step, m = n - 1, away = std::max(B, n/6);
    std::vector<Vec3>& c = s.lv[0].c;
    std::vector<Vec3> p((size_t)n*n);
    parallelFor(n, [&](int y) { for (int x = 0; x < n; ++x) {
        Vec3 a(0,0,0);
        for (int j = 0; j < f; ++j) for (int i = 0; i < f; ++i) a = a + c[(size_t)(y*f + j)*size + x*f + i];
        p[(size_t)y*n + x] = a*(100.f/(f*f));
    } });
    const std::vector<Vec3> was = p;
    std::vector<float> odd((size_t)side*side);
    std::vector<int> twin((size_t)side*side);
    float window[B*B];
    for (int j = 0; j < B; ++j) for (int k = 0; k < B; ++k) window[j*B + k] = (B/2.f - std::fabs(j - (B-1)/2.f))*(B/2.f - std::fabs(k - (B-1)/2.f));
    float usual = 0;
    const float go = 1 - std::cbrt(saturate(keep));                 // three times this leaves `keep`
    for (int pass = 0; pass < 3; ++pass) {
        parallelFor(side*side, [&](int i) {
            const int px = i % side*step, py = i/side*step;
            float best = 1e9f; int from = 0;
            for (int ty = 0; ty < n; ++ty) for (int tx = 0; tx < n; ++tx) {
                if (std::min(tx, n - tx) < away && std::min(ty, n - ty) < away) continue;
                float e = 0;
                for (int j = 0; j < B && e < best; ++j) {
                    const Vec3 *A = &p[(size_t)((py + j) & m)*n], *T = &p[(size_t)((py + ty + j) & m)*n];
                    for (int k = 0; k < B; ++k) { const Vec3 d = A[(px + k) & m] - T[(px + tx + k) & m]; e += dot(d, d); }
                }
                if (e < best) { best = e; from = ty*n + tx; }
            }
            odd[i] = std::sqrt(best/(B*B)); twin[i] = from;
        });
        if (pass == 0) { std::vector<float> o = odd; std::nth_element(o.begin(), o.begin() + o.size()/2, o.end()); usual = o[o.size()/2]; }
        // what is odder than the tile usually is goes part of the way to its twin
        std::vector<Vec3> move((size_t)n*n, Vec3(0,0,0));
        std::vector<float> sum((size_t)n*n, 0.f);
        for (int i = 0; i < side*side; ++i) {
            const float over = (odd[i] - usual)/(usual + 1), k = over > .25f ? go*(1 - .25f/over) : 0;
            const int px = i % side*step, py = i/side*step, tx = twin[i] % n, ty = twin[i]/n;
            for (int j = 0; j < B; ++j) for (int q = 0; q < B; ++q) {
                const size_t a = (size_t)((py + j) & m)*n + ((px + q) & m), t = (size_t)((py + ty + j) & m)*n + ((px + tx + q) & m);
                move[a] = move[a] + (p[t] - p[a])*(k*window[j*B + q]); sum[a] += window[j*B + q];
            }
        }
        for (size_t i = 0; i < p.size(); ++i) p[i] = p[i] + move[i]*(1/sum[i]);
    }
    Map d[3] = { Map(n, s.Lx), Map(n, s.Lx), Map(n, s.Lx) };
    for (size_t i = 0; i < p.size(); ++i) { const Vec3 q = (p[i] - was[i])*.01f; d[0].v[i] = q.x; d[1].v[i] = q.y; d[2].v[i] = q.z; }
    parallelFor(size, [&](int y) { for (int x = 0; x < size; ++x) {
        const float u = (x + .5f)/size, v = (y + .5f)/size;
        Vec3& o = c[(size_t)y*size + x];
        o = Vec3(saturate(o.x + d[0].at(u, v)), saturate(o.y + d[1].at(u, v)), saturate(o.z + d[2].at(u, v)));
    } });
}
Map even(const Map& m, float radius, float keep) {
    const Map b = blur(m, .3f*radius); const float a = mean(m); Map o = m; each(o, [&](float, float, int i, float& x) { x -= (1 - keep)*(b.v[i] - a); }); return o;
}
void evenTone(Swatch& s, float radius, float keep) {
    std::vector<Vec3>& c = s.lv[0].c;
    for (int k = 0; k < 3; ++k) { auto ch = [k](Vec3& v) -> float& { return k == 0 ? v.x : k == 1 ? v.y : v.z; };
        Map m(s.Nx, s.Lx); each(m, [&](float, float, int i, float& x) { x = ch(c[i]); }); const float was = mean(m); const Map b = blur(m, .3f*radius);
        each(m, [&](float, float, int i, float& x) { x *= lerpf(was/std::max(b.v[i], .02f), 1.f, keep); });
        const float fix = was/std::max(mean(m), 1e-4f); each(m, [&](float, float, int i, float& x) { ch(c[i]) = x*fix; }); }
}
Vec3 meanColour(const Swatch& s) {
    const std::vector<Vec3>& c = s.lv[0].c; double a[3] = {}; for (const Vec3& v : c) { a[0] += saturate(v.x); a[1] += saturate(v.y); a[2] += saturate(v.z); }
    const double k = 1.0/c.size(); return Vec3((float)(a[0]*k), (float)(a[1]*k), (float)(a[2]*k));
}
void setMean(Swatch& s, Vec3 want) {
    for (int pass = 0; pass < 2; ++pass) { const Vec3 m = meanColour(s), k(want.x/std::max(m.x, .01f), want.y/std::max(m.y, .01f), want.z/std::max(m.z, .01f));     // twice: what clips at white takes a little away
        each(s, [&](float, float, int, Swatch::Px& p) { p.c = mulv(p.c, k); }); }
}
} // namespace tex
