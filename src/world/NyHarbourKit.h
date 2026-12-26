// =============================================================================
//  NyHarbourKit.h - what the waterfront and the park both build with.
//
//  Turned copies of a mesh, lettering, railings, stairs, lamp posts. Internal to
//  NyHarbour*.cpp and NyPark*.cpp; inline, so that either links without the other.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include "NyDetail.h"
#include "NyShapes.h"

namespace pm {
namespace nykit {
using namespace nymesh;

inline float rnd(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(s >> 8) * (1.0f / 16777216.0f);
}
inline float pick(uint32_t& s, float a, float b) { return a + (b - a) * rnd(s); }
inline int   dice(uint32_t& s, int n) { return std::min((int)(rnd(s) * (float)n), n - 1); }

const Vec3 kUp(0, 1, 0);
inline Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }

// Yaw first, then the nose up by `pitch` and the right side down by `roll`.
inline Mat4 pose(const Vec3& p, float yaw, float pitch = 0.0f, float roll = 0.0f, float scale = 1.0f) {
    const Vec3 f0 = heading(yaw), r0 = cross(kUp, f0);
    const Vec3 f = f0 * std::cos(pitch) + kUp * std::sin(pitch), u0 = cross(f, r0);
    const Vec3 r = r0 * std::cos(roll) - u0 * std::sin(roll), u = cross(f, r);
    Mat4 m;
    const Vec3 row[4] = { r * scale, u * scale, f * scale, p };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i].x; m.m[i][1] = row[i].y; m.m[i][2] = row[i].z; }
    return m;
}
inline Vec3 turn(const Mat4& a, const Vec3& v) {
    return Vec3(v.x * a.m[0][0] + v.y * a.m[1][0] + v.z * a.m[2][0], v.x * a.m[0][1] + v.y * a.m[1][1] + v.z * a.m[2][1],
                v.x * a.m[0][2] + v.y * a.m[1][2] + v.z * a.m[2][2]);
}
inline void append(SimpleMeshData& to, const SimpleMeshData& from, const Mat4& at) {
    const uint32_t base = (uint32_t)to.verts.size();
    for (SimpleVertex v : from.verts) {
        v.pos = transformPoint(at, v.pos);
        v.nrm = normalizeSafe(turn(at, v.nrm), kUp);
        const Vec3 t = normalizeSafe(turn(at, Vec3(v.tan[0], v.tan[1], v.tan[2])), Vec3(1, 0, 0));
        v.tan[0] = (int8_t)std::lround(t.x * 127); v.tan[1] = (int8_t)std::lround(t.y * 127); v.tan[2] = (int8_t)std::lround(t.z * 127);
        to.verts.push_back(v);
    }
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
inline void append(NyPart& to, const NyPart& from, const Mat4& at) {
    for (int s = 0; s < (int)NySkin::Count; ++s) append(to.skin[s], from.skin[s], at);
    append(to.glow, from.glow, at);
}

// Letters as strokes on a grid 4 wide and 6 high: digit pairs are x and y, '/' lifts the pen.
inline const char* strokes(char c) {
    static const char* const az[26] = {
        "0004264440/0242", "00063645443303/3342413000", "4536160501103041", "00062644422000", "40000646/0333", "000646/0333",
        "45361605011030414323", "0006/4046/0343", "2026", "4641301001", "0006/0246/1340", "060040", "0006234640", "00064046",
        "100105163645413010", "00063645443303", "100105163645413010/2240", "00063645443303/2340", "453616050413334241301001",
        "0646/2620", "060110304146", "062046", "0610243046", "0046/0640", "062346/2320", "06460040" };
    static const char* const num[10] = {
        "100105163645413010", "152620", "05163645440040", "05163645443323/334241301001", "30360242", "460603334241301001",
        "4536160501103041423303", "064610", "13040516364544331302011030414233", "0110304145361605041343" };
    if (c >= 'A' && c <= 'Z') return az[c - 'A'];
    if (c >= '0' && c <= '9') return num[c - '0'];
    return c == '-' ? "1333" : c == '.' ? "2021" : "";
}
inline float textWidth(const char* s, float high) { return (float)std::strlen(s) * high * 0.95f - high * 0.28f; }
// A line of capitals centred on `at` (its foot), read from the side `out` points to.
// `deep` 0 paints it on the board; more makes each stroke a bar standing off it.
inline void text(SimpleMeshData& m, const Vec3& at, const Vec3& out, float high, const char* s, const Vec3& col, float deep = 0.0f) {
    const Vec3 r = cross(kUp, -out);
    const float u = high / 6.0f, w = high * 0.075f;
    float x = -0.5f * textWidth(s, high);
    for (; *s; ++s, x += high * 0.95f) {
        const char* p = strokes(*s);
        for (; p[0] && p[1]; p += 2) {
            if (p[0] == '/') { --p; continue; }
            if (!p[2] || p[2] == '/') continue;
            const Vec3 a = at + r * (x + u * (float)(p[0] - '0')) + kUp * (u * (float)(p[1] - '0'));
            const Vec3 b = at + r * (x + u * (float)(p[2] - '0')) + kUp * (u * (float)(p[3] - '0'));
            const Vec3 along = normalizeSafe(b - a, kUp), side = cross(out, along) * w, half = (b - a) * 0.5f + along * w;
            const Vec3 c = (a + b) * 0.5f;
            if (deep > 0.0f) block(m, c, half, side, out * deep, col);
            else facing(m, out, c - half - side, c + half - side, c + half + side, c - half + side, col);
        }
    }
}

// Posts and `rails` bars between two points, level or on a slope.
inline void railing(SimpleMeshData& m, const Vec3& a, const Vec3& b, float high, float every, const Vec3& col, int rails = 3, float half = 0.022f) {
    const int n = std::max(1, (int)std::lround(length(b - a) / every));
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        beam(m, p, p + kUp * high, half * 1.3f, col);
    }
    for (int k = 1; k <= rails; ++k) {
        const Vec3 y = kUp * (high * (float)k / (float)rails);
        beam(m, a + y, b + y, k == rails ? half * 1.6f : half, col);
    }
}
// ... with something to lean on. Runs along x or z.
inline void rail(NyDetail& d, SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& col, float every = 1.8f, int rails = 4) {
    railing(m, a, b, 1.08f, every, col, rails);
    d.solid((a + b) * 0.5f + kUp * 0.54f, Vec3(0.5f * std::fabs(b.x - a.x) + 0.07f, 0.54f, 0.5f * std::fabs(b.z - a.z) + 0.07f), Surface::Metal);
}

// A flight of `n` steps from `foot` (middle of its lower edge) up `rise` metres along `dir`,
// which is an axis. Every step is a box down to `base`, so there is nothing to fall through.
inline void stairs(NyDetail& d, SimpleMeshData& m, const Vec3& foot, const Vec3& dir, float wide, float rise, float run, int n,
                   const Vec3& col, float base, Surface s = Surface::Stone) {
    const float going = run / (float)n;
    for (int i = 0; i < n; ++i) {
        const float top = foot.y + rise * (float)(i + 1) / (float)n;
        const float from = going * (float)i;
        const Vec3 c = foot + dir * (0.5f * (from + run));
        const Vec3 h(std::fabs(dir.x) * 0.5f * (run - from) + std::fabs(dir.z) * 0.5f * wide, 0.5f * (top - base),
                     std::fabs(dir.z) * 0.5f * (run - from) + std::fabs(dir.x) * 0.5f * wide);
        d.solid(Vec3(c.x, 0.5f * (top + base), c.z), h, s);
        // Drawn: the tread's own strip and its riser.
        const Vec3 t = foot + dir * (from + 0.5f * going), side = cross(kUp, dir) * (0.5f * wide);
        const float low = foot.y + rise * (float)i / (float)n;
        const Vec3 a = t - dir * (0.5f * going), b = t + dir * (0.5f * going);
        auto y = [](Vec3 p, float h_) { p.y = h_; return p; };
        facing(m, kUp, y(a - side, top), y(a + side, top), y(b + side, top), y(b - side, top), col);
        facing(m, -dir, y(a - side, low), y(a + side, low), y(a + side, top), y(a - side, top), col * 0.86f);
        for (float k : { -1.0f, 1.0f })
            facing(m, side * k, y(a + side * k, base), y(b + side * k, base), y(b + side * k, top), y(a + side * k, top), col * 0.92f);
    }
}

// A lamp on a post: cast iron, fluted foot, a glass lantern with a cap. Lit after dark.
inline void lampPost(NyDetail& d, NyPart& p, const Vec3& at, float high, const Vec3& iron, const Vec3& light = Vec3(1.0f, .77f, .47f), float power = 170.0f) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    lathe(m, at, { { .17f, 0 }, { .17f, .12f }, { .11f, .22f }, { .12f, .55f }, { .06f, .72f }, { .045f, high - .55f }, { .10f, high - .46f }, { .10f, high - .40f } }, iron, 8);
    lathe(p.glow, at, { { .09f, high - .40f }, { .15f, high - .06f } }, light * 0.8f, 6);
    lathe(m, at, { { .20f, high - .06f }, { .17f, high }, { .05f, high + .14f }, { .02f, high + .26f }, { 0, high + .28f } }, iron, 6);
    d.solid(at + kUp * (0.5f * high), Vec3(.09f, 0.5f * high, .09f), Surface::Metal);
    d.lamps.push_back({ at + kUp * (high - 0.25f), light, power, 15, 66, 22 });
}

// A slatted park bench, the sitter looking along `yaw`.
inline void bench(NyDetail& d, NyPart& p, const Vec3& at, float yaw, const Vec3& wood, const Vec3& iron) {
    const Vec3 f = heading(yaw), r = cross(kUp, f);
    SimpleMeshData& w = p.of(NySkin::Wood);
    for (int i = 0; i < 4; ++i) block(w, at + f * (-.17f + .125f * (float)i) + kUp * .44f, r * .92f, kUp * .02f, f * .048f, wood);
    for (int i = 0; i < 3; ++i) block(w, at - f * (.27f + .035f * (float)i) + kUp * (.56f + .13f * (float)i), r * .92f, kUp * .048f, f * .018f, wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (float s : { -.80f, .80f }) {
        const Vec3 o = at + r * s;
        beam(m, o + f * .20f, o + f * .20f + kUp * .42f, .025f, iron);
        beam(m, o - f * .22f, o - f * .36f + kUp * .90f, .025f, iron);
        beam(m, o - f * .24f + kUp * .42f, o + f * .25f + kUp * .42f, .022f, iron);
        beam(m, o - f * .28f + kUp * .64f, o + f * .22f + kUp * .64f, .025f, iron);
        beam(m, o + f * .20f + kUp * .42f, o + f * .20f + kUp * .64f, .02f, iron);
    }
    d.solid(at + kUp * .42f, Vec3(std::fabs(r.x) * .92f + std::fabs(f.x) * .33f, .42f, std::fabs(r.z) * .92f + std::fabs(f.z) * .33f), Surface::Wood);
}

// A sheet of wall with holes in it: `holes` are x0,x1,y0,y1 along `r`, left to right and apart.
// Both sides and the reveals, `thick` through; solids for the whole pieces.
struct Hole { float x0, x1, y0, y1; };
inline void wall(NyDetail& d, SimpleMeshData& m, const Vec3& at, const Vec3& r, float len, float high, float thick,
                 const std::vector<Hole>& holes, const Vec3& col, Surface s) {
    const Vec3 n = cross(r, kUp) * (0.5f * thick);
    auto piece = [&](float x0, float x1, float y0, float y1) {
        if (x1 - x0 < 0.01f || y1 - y0 < 0.01f) return;
        const Vec3 c = at + r * (0.5f * (x0 + x1)) + kUp * (0.5f * (y0 + y1));
        block(m, c, r * (0.5f * (x1 - x0)), kUp * (0.5f * (y1 - y0)), n, col);
        if (y1 - y0 > 0.3f)
            d.solid(c, Vec3(std::fabs(r.x) * 0.5f * (x1 - x0) + std::fabs(n.x), 0.5f * (y1 - y0), std::fabs(r.z) * 0.5f * (x1 - x0) + std::fabs(n.z)), s);
    };
    float x = 0;
    for (const Hole& h : holes) {
        piece(x, h.x0, 0, high);
        piece(h.x0, h.x1, 0, h.y0);
        piece(h.x0, h.x1, h.y1, high);
        x = h.x1;
    }
    piece(x, len, 0, high);
}

// A lump of bedrock: broken faces, a flattish top. `half.y` is its height over `c`.
inline void crag(SimpleMeshData& m, const Vec3& c, const Vec3& half, uint32_t seed, const Vec3& col, int sides = 11) {
    nymesh::rock(m, c, half, seed, col, std::max(10, sides + 2));
}
// Scrap as it fell: a lump of many small faces. Loose stuff that runs is nymesh::heap.
inline void mound(SimpleMeshData& m, const Vec3& c, const Vec3& half, uint32_t seed, const Vec3& col, int sides = 11) {
    static const float share[6] = { 1.04f, .97f, .86f, .66f, .36f, 0 }, rise[6] = { -.06f, .34f, .66f, .90f, 1.0f, 1.0f };
    const size_t first = m.verts.size();
    std::vector<Vec3> v;
    for (int j = 0; j < 6; ++j)
        for (int i = 0; i < sides; ++i) {
            const float a = TWO_PI * ((float)i + (j < 5 ? pick(seed, -.28f, .28f) : 0.0f)) / (float)sides, r = share[j] * pick(seed, .84f, 1.10f);
            v.push_back(c + Vec3(std::sin(a) * r * half.x, half.y * rise[j] * (j ? pick(seed, .90f, 1.06f) : 1.0f), std::cos(a) * r * half.z));
        }
    // The top is one point: every corner of the last ring is the same place.
    for (int i = 1; i < sides; ++i) v[(size_t)(5 * sides + i)] = v[(size_t)(5 * sides)];
    for (int j = 0; j < 5; ++j)
        for (int i = 0; i < sides; ++i) {
            const int k = (i + 1) % sides;
            const Vec3 &p = v[(size_t)(j * sides + i)], &q = v[(size_t)(j * sides + k)], &r = v[(size_t)((j + 1) * sides + k)], &s = v[(size_t)((j + 1) * sides + i)];
            Vec3 out = (p + q + r + s) * .25f - c;
            out.y = half.y * (float)j * .6f;
            const Vec3 t = col * pick(seed, .82f, 1.12f);
            tri(m, out, p, q, r, t);
            if (j < 4) tri(m, out, p, r, s, t * .96f);
        }
    nymesh::soften(m, first, 48.0f);
}
} // namespace nykit
} // namespace pm
