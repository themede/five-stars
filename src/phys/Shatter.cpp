// =============================================================================
//  Shatter.cpp - the shapes things break into.
//
//  Panes and boards are cut in the plane and given their thickness back;
//  chunks are cut in space. Neighbours always share the very same corners, so
//  nothing is lost between them.
// =============================================================================
#include "Shatter.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

struct Rnd {
    uint32_t s;
    explicit Rnd(uint32_t seed) : s(seed * 2654435761u ^ 0x9E3779B9u) { if (!s) s = 1; next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float u() { return (float)(next() >> 8) / 16777216.0f; }
    float pm1() { return 2.0f * u() - 1.0f; }
    float in(float a, float b) { return a + (b - a) * u(); }
};

struct P2 { float x, y; };
using Loop = std::vector<P2>;

float loopArea(const Loop& p) {
    double a = 0.0;
    for (size_t i = 0; i < p.size(); ++i) {
        const P2& q = p[(i + 1) % p.size()];
        a += (double)p[i].x * q.y - (double)q.x * p[i].y;
    }
    return (float)(0.5 * a);
}

// Keeps the side where a x + b y <= c.
void clip(Loop& p, float a, float b, float c) {
    Loop o;
    for (size_t i = 0; i < p.size(); ++i) {
        const P2 &u = p[i], &v = p[(i + 1) % p.size()];
        const float du = a * u.x + b * u.y - c, dv = a * v.x + b * v.y - c;
        if (du <= 0.0f) o.push_back(u);
        if ((du < 0.0f && dv > 0.0f) || (du > 0.0f && dv < 0.0f)) {
            const float t = du / (du - dv);
            o.push_back({ u.x + (v.x - u.x) * t, u.y + (v.y - u.y) * t });
        }
    }
    p.swap(o);
}
void clipRect(Loop& p, float hx, float hy) {
    clip(p, 1, 0, hx); clip(p, -1, 0, hx); clip(p, 0, 1, hy); clip(p, 0, -1, hy);
}

// The box's own axes put in order: 0 the longest, 2 the thinnest; right handed.
struct Frame {
    Vec3 ax[3];
    float h[3];
    Vec3 to(float x, float y, float z) const { return ax[0] * x + ax[1] * y + ax[2] * z; }
};
Frame frameOf(const Vec3& half) {
    const Vec3 e[3] = { Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1) };
    const float h[3] = { half.x, half.y, half.z };
    int k[3] = { 0, 1, 2 };
    std::stable_sort(k, k + 3, [&](int a, int b) { return h[a] > h[b]; });
    Frame f;
    for (int i = 0; i < 3; ++i) { f.ax[i] = e[k[i]]; f.h[i] = h[k[i]]; }
    if (dot(cross(f.ax[0], f.ax[1]), f.ax[2]) < 0.0f) f.ax[1] = -f.ax[1];
    return f;
}

// A flat outline (wound counter clockwise seen from +axis 2) through the whole
// thickness.
void plate(const Frame& f, Loop p, std::vector<Shard>& out, bool small) {
    // corners that fell on each other
    Loop q;
    for (size_t i = 0; i < p.size(); ++i) {
        const P2& a = p[i];
        const P2& b = q.empty() ? p.back() : q.back();
        if (sq(a.x - b.x) + sq(a.y - b.y) > 1.0e-10f) q.push_back(a);
    }
    if (q.size() < 3) return;
    float area = loopArea(q);
    if (area < 0.0f) { std::reverse(q.begin(), q.end()); area = -area; }
    if (area < 1.0e-8f) return;
    Shard s;
    const int n = (int)q.size();
    for (const P2& a : q) s.corners.push_back(f.to(a.x, a.y, f.h[2]));
    for (const P2& a : q) s.corners.push_back(f.to(a.x, a.y, -f.h[2]));
    s.outline.assign(s.corners.begin(), s.corners.begin() + n);
    std::vector<int> front, back;
    for (int i = 0; i < n; ++i) { front.push_back(i); back.push_back(2 * n - 1 - i); }
    s.faces.push_back(front);
    s.faces.push_back(back);
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        s.faces.push_back({ i, i + n, j + n, j });
    }
    s.area = area;
    s.volume = area * 2.0f * f.h[2];
    s.tiny = small;
    out.push_back(std::move(s));
}

// ------------------------------------------------------------------ glass --
void paneShatter(const Frame& f, const ShatterBlow& b, Shattered& out) {
    Rnd r(b.seed);
    const float W = f.h[0], H = f.h[1];
    const float cx = clampf(dot(b.at, f.ax[0]), -W + 0.01f, W - 0.01f), cy = clampf(dot(b.at, f.ax[1]), -H + 0.01f, H - 0.01f);
    // More energy, more spokes: a stone leaves five, a fist or a chair twenty.
    const float per = b.energy / std::max(8.0f * 4.0f * (W + H) * f.h[2], 1.0e-3f);
    int rays = 2 * (int)clampf(2.0f + 0.75f * std::log2(1.0f + 0.25f * per), 3.0f, 8.0f);
    const float far = 5.0f * std::sqrt(W * W + H * H);
    // Rings two and a half times apart, the first a hand's breadth or less.
    float ring[8];
    int rings = 0;
    for (float q = std::min(0.055f, 0.25f * std::min(W, H)); rings < 6 && q < std::sqrt(sq(W + std::fabs(cx)) + sq(H + std::fabs(cy))); q *= 2.4f) ring[rings++] = q;
    while (rays > 6 && rays / 2 + rays * rings * 7 / 10 > b.most * 5 / 4) rays -= 2;
    ring[rings++] = far;
    std::vector<P2> v((size_t)(rays * rings));
    const float step = TWO_PI / (float)rays, a0 = r.in(0.0f, step);
    std::vector<float> ang((size_t)rays);
    for (int j = 0; j < rays; ++j) ang[(size_t)j] = a0 + step * ((float)j + 0.28f * r.pm1());
    for (int i = 0; i < rings; ++i)
        for (int j = 0; j < rays; ++j) {
            const bool last = i == rings - 1;
            const float a = ang[(size_t)j] + step * (last ? 0.10f : 0.16f) * r.pm1(), q = ring[i] * (last ? 1.0f : 1.0f + 0.22f * r.pm1());
            v[(size_t)(i * rays + j)] = { cx + q * std::cos(a), cy + q * std::sin(a) };
        }
    auto at = [&](int i, int j) { return v[(size_t)(i * rays + (j % rays))]; };
    std::vector<Loop> cells;
    // The middle: only every other spoke gets there.
    for (int j = 0; j < rays; j += 2) cells.push_back({ { cx, cy }, at(0, j), at(0, j + 1), at(0, j + 2) });
    // A ring crack stops at a spoke as often as not, and the two either side of
    // the gap are one long piece.
    for (int j = 0; j < rays; ++j)
        for (int i = 0; i + 1 < rings;) {
            int e = i + 2 < rings && r.u() < 0.4f ? i + 2 : i + 1;
            if ((int)cells.size() + rays - j >= b.most) e = rings - 1;      // no more to spend: one long one
            Loop c;
            for (int k = i; k <= e; ++k) c.push_back(at(k, j));
            for (int k = e; k >= i; --k) c.push_back(at(k, j + 1));
            cells.push_back(c);
            i = e;
        }
    float edges = 0.0f;
    for (Loop& c : cells) {
        if (loopArea(c) < 0.0f) std::reverse(c.begin(), c.end());
        clipRect(c, W, H);
        for (size_t i = 0; i < c.size(); ++i) {
            const P2 &p = c[i], &q = c[(i + 1) % c.size()];
            const bool rim = (std::fabs(p.x - q.x) < 1e-6f && std::fabs(std::fabs(p.x) - W) < 1e-6f) || (std::fabs(p.y - q.y) < 1e-6f && std::fabs(std::fabs(p.y) - H) < 1e-6f);
            if (rim) continue;
            edges += 0.5f * std::sqrt(sq(p.x - q.x) + sq(p.y - q.y));
            // every crack belongs to two cells: drawn from the one that has it this way round
            if (b.laminated && (p.x < q.x || (p.x == q.x && p.y < q.y))) { out.web.push_back(f.to(p.x, p.y, f.h[2])); out.web.push_back(f.to(q.x, q.y, f.h[2])); }
        }
    }
    out.newSurface = edges * 2.0f * f.h[2];
    if (b.laminated) return;
    for (const Loop& c : cells) plate(f, c, out.shards, std::fabs(loopArea(c)) < 0.004f);
}

void paneDice(const Frame& f, const ShatterBlow& b, Shattered& out) {
    // Clumps on a crooked grid, their edges stepped by the crumbs they are made
    // of. The crumbs themselves are thousands: they are drawn, not simulated.
    Rnd r(b.seed);
    out.crumb = clampf(3.0f * 2.0f * f.h[2], 0.008f, 0.02f);
    const float W = f.h[0], H = f.h[1], size = std::max(0.13f, std::sqrt(4.0f * W * H / (float)std::max(b.most, 1)));
    const int nx = std::max(1, (int)std::floor(2.0f * W / size)), ny = std::max(1, (int)std::floor(2.0f * H / size));
    const float dx = 2.0f * W / (float)nx, dy = 2.0f * H / (float)ny;
    std::vector<P2> v((size_t)((nx + 1) * (ny + 1)));
    for (int j = 0; j <= ny; ++j)
        for (int i = 0; i <= nx; ++i)
            v[(size_t)(j * (nx + 1) + i)] = { -W + dx * ((float)i + (i > 0 && i < nx ? 0.3f * r.pm1() : 0.0f)), -H + dy * ((float)j + (j > 0 && j < ny ? 0.3f * r.pm1() : 0.0f)) };
    // Each edge once, from its lower end: both its clumps read the same steps.
    auto edge = [&](int i0, int j0, int i1, int j1) {
        const P2 a = v[(size_t)(j0 * (nx + 1) + i0)], c = v[(size_t)(j1 * (nx + 1) + i1)];
        const bool rim = (j0 == j1 && (j0 == 0 || j0 == ny)) || (i0 == i1 && (i0 == 0 || i0 == nx));
        Loop l;
        l.push_back(a);
        const float len = std::sqrt(sq(c.x - a.x) + sq(c.y - a.y));
        const int k = rim ? 1 : clampf(len / 0.025f, 2.0f, 8.0f) > 0.0f ? (int)clampf(len / 0.025f, 2.0f, 8.0f) : 2;
        Rnd e(b.seed * 31u + (uint32_t)(j0 * 4096 + i0) * 2u + (i0 == i1 ? 1u : 0u));
        for (int s = 1; s < k; ++s) {
            const float t = (float)s / (float)k, o = 0.009f * e.pm1();
            l.push_back({ a.x + (c.x - a.x) * t - (c.y - a.y) / len * o, a.y + (c.y - a.y) * t + (c.x - a.x) / len * o });
        }
        out.newSurface += rim ? 0.0f : len * 2.0f * f.h[2];
        return l;
    };
    std::vector<Loop> hz((size_t)(nx * (ny + 1))), vt((size_t)((nx + 1) * ny));
    for (int j = 0; j <= ny; ++j) for (int i = 0; i < nx; ++i) hz[(size_t)(j * nx + i)] = edge(i, j, i + 1, j);
    for (int j = 0; j < ny; ++j) for (int i = 0; i <= nx; ++i) vt[(size_t)(j * (nx + 1) + i)] = edge(i, j, i, j + 1);
    // The real surface is that of all the crumbs.
    out.newSurface += 4.0f * W * H / out.crumb * 2.0f * 2.0f * f.h[2];
    for (int j = 0; j < ny; ++j)
        for (int i = 0; i < nx; ++i) {
            Loop c;
            const Loop &lo = hz[(size_t)(j * nx + i)], &hi = hz[(size_t)((j + 1) * nx + i)];
            const Loop &le = vt[(size_t)(j * (nx + 1) + i)], &ri = vt[(size_t)(j * (nx + 1) + i + 1)];
            c.insert(c.end(), lo.begin(), lo.end());
            c.insert(c.end(), ri.begin(), ri.end());
            c.push_back(v[(size_t)((j + 1) * (nx + 1) + i + 1)]);
            c.insert(c.end(), hi.rbegin(), hi.rend() - 1);
            c.push_back(v[(size_t)((j + 1) * (nx + 1) + i)]);
            c.insert(c.end(), le.rbegin(), le.rend() - 1);
            plate(f, c, out.shards, true);
        }
}

// ------------------------------------------------------------------- wood --
void boardSnap(const Frame& f, const ShatterBlow& b, Shattered& out, float ragged) {
    Rnd r(b.seed);
    const float L = f.h[0], W = f.h[1], T = 2.0f * f.h[2];
    // How far the tear runs along the grain: a few thicknesses.
    const float tear = std::min(ragged * clampf(T, 0.012f, 0.05f), 0.35f * L);
    const float x = clampf(dot(b.at, f.ax[0]), -L + 1.2f * tear + 0.01f, L - 1.2f * tear - 0.01f);
    const int m = (int)clampf(2.0f * W / 0.022f, 2.0f, 7.0f);
    std::vector<float> y((size_t)m + 1), p((size_t)m + 1), q;
    for (int j = 0; j <= m; ++j) {
        y[(size_t)j] = -W + 2.0f * W * ((float)j + (j > 0 && j < m ? 0.25f * r.pm1() : 0.0f)) / (float)m;
        p[(size_t)j] = x + tear * (j & 1 ? 0.5f : -0.5f) * r.in(0.25f, 1.0f);
    }
    q = p;
    // Slivers: a strip that tore at both its ends. More of them the harder it
    // went, none from a stub too thick to splinter.
    const float sect = 4.0f * W * f.h[2], need = std::max(physMaterial(PhysMat::Plank).breakEnergy * sect, 1.0f);
    int slivers = T > 0.06f ? 0 : (int)clampf(b.energy / (3.0f * need), 0.0f, 3.0f);
    slivers = std::min(slivers, b.most - 2);
    for (int j = 1; j < m && slivers > 0; j += 2) {
        if (r.u() < 0.35f) continue;
        const float l = std::min(tear * r.in(2.0f, 3.5f), 0.45f * L);
        p[(size_t)j] = std::max(p[(size_t)j] - 0.5f * l, -L + 0.01f);
        q[(size_t)j] = std::min(q[(size_t)j] + 0.5f * l, L - 0.01f);
        plate(f, { { p[(size_t)j - 1], y[(size_t)j - 1] }, { q[(size_t)j], y[(size_t)j] }, { p[(size_t)j + 1], y[(size_t)j + 1] }, { p[(size_t)j], y[(size_t)j] } },
              out.shards, true);
        out.newSurface += 2.0f * l * T;
        --slivers;
    }
    // Hard enough and an end splits down the grain as well.
    auto part = [&](const std::vector<float>& e, float end, bool split) {
        const int cut = split && m >= 3 ? 1 + (int)(r.u() * (float)(m - 1) * 0.999f) : m;
        for (int a = 0; a < m; a = a == 0 ? cut : m) {
            const int z = a == 0 ? cut : m;
            Loop l;
            l.push_back({ end, y[(size_t)a] });
            for (int j = a; j <= z; ++j) l.push_back({ e[(size_t)j], y[(size_t)j] });
            l.push_back({ end, y[(size_t)z] });
            plate(f, l, out.shards, false);
            if (cut == m) break;
        }
        if (cut < m) out.newSurface += std::fabs(end - x) * T;
    };
    const float rich = b.energy / need;
    part(p, -L, rich > 6.0f && W > 0.03f && r.u() < 0.5f && (int)out.shards.size() + 3 <= b.most);
    part(q, L, rich > 6.0f && W > 0.03f && r.u() < 0.5f && (int)out.shards.size() + 2 <= b.most);
    out.newSurface += sect * 1.5f;
}

// ---------------------------------------------------------- brick, concrete --
// A convex solid as its faces, each a loop of points wound outwards.
struct Solid { std::vector<std::vector<Vec3>> f; };

// Keeps the side where dot(n, x) <= d.
void clip(Solid& s, const Vec3& n, float d) {
    float far = -1e30f;
    for (const std::vector<Vec3>& l : s.f) for (const Vec3& u : l) far = std::max(far, dot(n, u) - d);
    if (far < 0.0f) return;                             // most of the planes never reach it
    std::vector<Vec3> cap;
    Solid o;
    o.f.reserve(s.f.size() + 1);
    for (const std::vector<Vec3>& l : s.f) {
        std::vector<Vec3> k;
        k.reserve(l.size() + 1);
        for (size_t i = 0; i < l.size(); ++i) {
            const Vec3 &u = l[i], &v = l[(i + 1) % l.size()];
            const float du = dot(n, u) - d, dv = dot(n, v) - d;
            if (du <= 0.0f) k.push_back(u);
            if (du == 0.0f) cap.push_back(u);
            if ((du < 0.0f && dv > 0.0f) || (du > 0.0f && dv < 0.0f)) {
                // The same edge comes round twice, once each way: cut it from
                // the same end both times, so that the corners agree.
                const Vec3 c = du < 0.0f ? u + (v - u) * (du / (du - dv)) : v + (u - v) * (dv / (dv - du));
                k.push_back(c);
                cap.push_back(c);
            }
        }
        if (k.size() >= 3) o.f.push_back(std::move(k));
    }
    if (cap.size() >= 3) {
        Vec3 c;
        for (const Vec3& p : cap) c += p;
        c *= 1.0f / (float)cap.size();
        const Vec3 u = normalizeSafe(projectOnPlane(std::fabs(n.x) < 0.8f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), n), Vec3(0, 0, 1)), v = cross(n, u);
        std::vector<std::pair<float, Vec3>> round;
        round.reserve(cap.size());
        for (const Vec3& p : cap) round.push_back({ std::atan2(dot(p - c, v), dot(p - c, u)), p });
        std::sort(round.begin(), round.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<Vec3> k;
        k.reserve(cap.size());
        for (const auto& p : round) if (k.empty() || lengthSq(p.second - k.back()) > 1.0e-12f) k.push_back(p.second);
        while (k.size() > 1 && lengthSq(k.front() - k.back()) <= 1.0e-12f) k.pop_back();
        if (k.size() >= 3) o.f.push_back(std::move(k));
    }
    s = std::move(o);
}

void blockCrumble(const Vec3& half, PhysMat mat, const ShatterBlow& b, Shattered& out) {
    Rnd r(b.seed);
    const float sizes[3] = { half.x, half.y, half.z };
    const float least = *std::min_element(sizes, sizes + 3), most = *std::max_element(sizes, sizes + 3);
    // As many chunks as the energy pays for, and none smaller than a fist, 7 cm.
    const float section = 8.0f * half.x * half.y * half.z / (2.0f * most);
    const float pays = b.energy / std::max(physMaterial(mat).breakEnergy * section, 0.05f);
    const float room = 8.0f * half.x * half.y * half.z / 3.0e-4f;
    const int n = (int)clampf(2.0f + std::sqrt(pays) * 0.25f, 2.0f, std::max(2.0f, std::min((float)std::min(b.most, 14), room)));
    const Vec3 hit = maxV(minV(b.at, half * 0.95f), half * -0.95f);
    std::vector<Vec3> seed;
    for (int i = 0; i < n; ++i) {
        Vec3 best;
        float far = -1.0f;
        // The best of a few throws, so that no two seeds are neighbours...
        for (int k = 0; k < 8; ++k) {
            Vec3 p(half.x * r.pm1(), half.y * r.pm1(), half.z * r.pm1());
            // ...and half of them drawn towards the blow.
            if (i & 1) p = lerp(hit, p, 0.25f + 0.6f * r.u());
            float d = 1e9f;
            for (const Vec3& q : seed) d = std::min(d, length(p - q));
            if (d > far) { far = d; best = p; }
        }
        seed.push_back(best);
    }
    for (int i = 0; i < n; ++i) {
        Solid s;
        for (int a = 0; a < 3; ++a)
            for (float g : { -1.0f, 1.0f }) {
                const Vec3 e[3] = { Vec3(half.x, 0, 0), Vec3(0, half.y, 0), Vec3(0, 0, half.z) };
                const Vec3 c = e[a] * g, u = e[(a + 1) % 3], v = e[(a + 2) % 3] * g;
                s.f.push_back({ c - u - v, c + u - v, c + u + v, c - u + v });
            }
        for (int j = 0; j < n && !s.f.empty(); ++j) {
            if (j == i) continue;
            const Vec3 d = seed[(size_t)j] - seed[(size_t)i];
            const Vec3 m = normalizeSafe(d, Vec3(0, 1, 0));
            clip(s, m, dot(m, (seed[(size_t)i] + seed[(size_t)j]) * 0.5f));
        }
        if (s.f.size() < 4) continue;
        Shard k;
        for (const std::vector<Vec3>& l : s.f) {
            std::vector<int> face;
            for (const Vec3& p : l) {
                int at = -1;
                for (size_t c = 0; c < k.corners.size() && at < 0; ++c) if (lengthSq(k.corners[c] - p) < 1.0e-12f) at = (int)c;
                if (at < 0) { at = (int)k.corners.size(); k.corners.push_back(p); }
                if (face.empty() || (face.back() != at && face.front() != at)) face.push_back(at);
            }
            if (face.size() >= 3) k.faces.push_back(face);
        }
        k.volume = shardMass(k, 1.0f).mass;
        if (k.volume < 1.0e-9f) continue;
        k.tiny = k.volume < 4.0e-4f;
        out.shards.push_back(std::move(k));
    }
    out.newSurface = section * std::sqrt((float)n) * 1.5f * (least > 0.0f ? 1.0f : 0.0f);
}

} // namespace

BreakStyle shatterStyle(const Vec3& half, PhysMat mat) {
    const Frame f = frameOf(half);
    const BreakStyle s = physMaterial(mat).style;
    if (s == BreakStyle::Shatter && f.h[2] > 0.25f * f.h[1]) return BreakStyle::Crumble;
    return s;
}

void shatterBox(const Vec3& half, PhysMat mat, const ShatterBlow& blow, Shattered& out) {
    out = Shattered();
    const Frame f = frameOf(half);
    switch (shatterStyle(half, mat)) {
    case BreakStyle::Shatter:  paneShatter(f, blow, out); break;
    case BreakStyle::Dice:     paneDice(f, blow, out); break;
    case BreakStyle::Splinter: boardSnap(f, blow, out, mat == PhysMat::Chipboard ? 0.8f : 3.0f); break;
    case BreakStyle::Crumble:  blockCrumble(half, mat, blow, out); break;
    default: break;                                 // it tears or bends: whole
    }
}

// ---------------------------------------------------------------- drawing --
// Ears cut off one at a time; loops here have a dozen corners.
static void ears(const Shard& s, const std::vector<int>& loop, const Vec3& n, std::vector<Vec3>& pos, std::vector<Vec3>& nrm) {
    std::vector<int> l = loop;
    auto P = [&](int i) { return s.corners[(size_t)i]; };
    auto put = [&](int a, int b, int c) { pos.push_back(P(a)); pos.push_back(P(b)); pos.push_back(P(c)); nrm.push_back(n); };
    while (l.size() > 3) {
        const size_t k = l.size();
        size_t cut = k;
        float best = -1.0f;
        for (size_t i = 0; i < k; ++i) {
            const Vec3 a = P(l[(i + k - 1) % k]), b = P(l[i]), c = P(l[(i + 1) % k]);
            const float ar = dot(cross(b - a, c - b), n);
            if (ar <= 0.0f) continue;
            bool clear = true;
            for (size_t j = 0; j < k && clear; ++j) {
                if (j == i || j == (i + 1) % k || j == (i + k - 1) % k) continue;
                const Vec3 p = P(l[j]);
                clear = !(dot(cross(b - a, p - a), n) > 0.0f && dot(cross(c - b, p - b), n) > 0.0f && dot(cross(a - c, p - c), n) > 0.0f);
            }
            // The fattest ear first keeps the needles away.
            const float q = ar / std::max(lengthSq(b - a) + lengthSq(c - b) + lengthSq(a - c), 1.0e-12f);
            if (clear && q > best) { best = q; cut = i; }
        }
        if (cut == k) {                              // nothing but a line left
            l.erase(l.begin());
            continue;
        }
        put(l[(cut + k - 1) % k], l[cut], l[(cut + 1) % k]);
        l.erase(l.begin() + (long long)cut);
    }
    put(l[0], l[1], l[2]);
}

void shardTriangles(const Shard& s, std::vector<Vec3>& pos, std::vector<Vec3>& nrm) {
    for (const std::vector<int>& l : s.faces) {
        Vec3 n;
        for (size_t i = 1; i + 1 < l.size(); ++i)
            n += cross(s.corners[(size_t)l[i]] - s.corners[(size_t)l[0]], s.corners[(size_t)l[i + 1]] - s.corners[(size_t)l[0]]);
        n = normalizeSafe(n, Vec3(0, 1, 0));
        ears(s, l, n, pos, nrm);
    }
}

void shardCrumbs(const Shard& s, float grain, float apart, std::vector<Crumb>& out) {
    if (s.outline.size() < 3 || s.area <= 0.0f || grain <= 0.0f) return;
    const std::vector<Vec3>& l = s.outline;
    Vec3 n, c;
    for (size_t i = 1; i + 1 < l.size(); ++i) n += cross(l[i] - l[0], l[i + 1] - l[0]);
    n = normalizeSafe(n, Vec3(0, 0, 1));
    const Vec3 u = normalizeSafe(cross(std::fabs(n.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0), n), Vec3(1, 0, 0)), w = cross(n, u);
    const float thick = s.volume / s.area;
    P2 lo = { 1e9f, 1e9f }, hi = { -1e9f, -1e9f };
    Loop p;
    for (const Vec3& a : l) {
        p.push_back({ dot(a, u), dot(a, w) });
        lo = { std::min(lo.x, p.back().x), std::min(lo.y, p.back().y) };
        hi = { std::max(hi.x, p.back().x), std::max(hi.y, p.back().y) };
        c += a * (1.0f / (float)l.size());
    }
    const float face = dot(l[0], n) - 0.5f * thick;
    const P2 mid = { dot(c, u), dot(c, w) };
    // One grid for the whole pane, so that clumps still in the frame match.
    for (int j = (int)std::floor(lo.y / grain); (float)j * grain < hi.y; ++j)
        for (int i = (int)std::floor(lo.x / grain); (float)i * grain < hi.x; ++i) {
            Rnd r((uint32_t)(i + 4096) * 8192u + (uint32_t)(j + 4096));
            const P2 at = { ((float)i + 0.5f + 0.18f * r.pm1()) * grain, ((float)j + 0.5f + 0.18f * r.pm1()) * grain };
            bool in = false;
            for (size_t a = 0, b = p.size() - 1; a < p.size(); b = a++)
                if ((p[a].y > at.y) != (p[b].y > at.y) && at.x < (p[b].x - p[a].x) * (at.y - p[a].y) / (p[b].y - p[a].y) + p[a].x) in = !in;
            if (!in) continue;
            const float go = 1.0f + apart * r.in(0.1f, 0.9f), side = apart * 1.2f * grain;
            Crumb k;
            k.at = u * (mid.x + (at.x - mid.x) * go + side * r.pm1()) + w * (mid.y + (at.y - mid.y) * go + side * r.pm1()) + n * face;
            k.half = Vec3(grain * r.in(0.40f, 0.48f), grain * r.in(0.40f, 0.48f), 0.5f * thick);
            k.q = quatFromBasis(u, w, n) * Quat::rotZ(0.25f * r.pm1() + apart * PI * r.pm1());
            out.push_back(k);
        }
}

SolidMass shardMass(const Shard& s, float density) {
    std::vector<int> tri;                            // a fan is enough: what it covers twice it takes back once
    for (const std::vector<int>& l : s.faces)
        for (size_t i = 1; i + 1 < l.size(); ++i) { tri.push_back(l[0]); tri.push_back(l[i]); tri.push_back(l[i + 1]); }
    return solidMass(s.corners, tri, density);
}

} // namespace pm
