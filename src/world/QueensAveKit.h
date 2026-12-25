// =============================================================================
//  QueensAveKit.h - what the shops of the third borough hang out, stack up and sell.
//
//  For QueensAve*, QueensMarket* and QueensEat* only. Everything is drawn with the
//  Pen of NyShopsKit.h: x along the front (to the left of who looks at it), y up,
//  z out toward him. A sign, a lantern, a tray of fish is written here once.
// =============================================================================
#pragma once
#include "NyHallsAKit.h"
#include "NyShopsKit.h"
#include "QueensKit.h"

namespace pm { namespace queenspart { namespace shopkit {
using nyshop::Pen; using nyshop::Dice; using nyshop::Stock; using nyshop::Type; using nyshop::textWidth;
using nyshop::Standing; using nyshop::OnWall; using nyshop::Whole;
using Sheets = nya::Patches;                          // a part stays where it is while others are begun
namespace ink = nyshop::ink;
using S = NySkin;

// The paint of a street where nobody asked the neighbour: strong, and none of it matching.
const Vec3 kLoud[12] = { { .60f, .05f, .04f }, { .74f, .46f, .04f }, { .04f, .22f, .12f }, { .05f, .12f, .42f }, { .44f, .05f, .24f },
    { .04f, .32f, .36f },
                         { .70f, .22f, .03f }, { .20f, .07f, .30f }, { .70f, .66f, .56f }, { .07f, .07f, .08f }, { .30f, .42f, .06f },
                             { .66f, .26f, .34f } };
const Vec3 kFruit[8] = { { .70f, .28f, .03f }, { .55f, .05f, .04f }, { .72f, .56f, .06f }, { .25f, .42f, .06f }, { .62f, .12f, .16f },
    { .16f, .30f, .06f }, { .40f, .10f, .28f }, { .56f, .40f, .20f } };
const Vec3 kNeon[5] = { ink::neonRed, ink::neonBlue, ink::neonGreen, ink::neonPink, { 1.0f, .62f, .10f } };
const Vec3 kLampRed(1.0f, .16f, .06f), kGoldPaint(.60f, .42f, .10f);

inline Pen penOn(NyPart& p, NyDetail& d, const Side& s) { return Pen(p, d, { s.at, s.right, s.out }); }
inline Pen penAt(NyPart& p, NyDetail& d, const Vec3& at, const Vec3& look) { return Pen(p, d, nyshop::Frame::facing(at, look)); }
inline float ink3(const Vec3& c) { return c.x + c.y + c.z; }
inline Vec3 inkOn(const Vec3& board) { return ink3(board) > .95f ? ink::black * 1.5f : ink::white; }

// Goods are drawn each a little brighter or darker than the next; none may come out brighter than chalk.
inline void tame(NyDetail& d, size_t from) {
    for (size_t i = from; i < d.parts.size(); ++i) for (SimpleMeshData& m : d.parts[i].skin) for (SimpleVertex& v : m.verts) {
        const float top = std::max({ v.col.x, v.col.y, v.col.z }); if (top > .82f) v.col = v.col * (.82f / top); }
}

// ----------------------------------------------------------------- lettering ---
// How high letters may be to keep within `most` metres.
inline float fitted(const char* t, float high, float most, const Type& k = { .18f }) { return std::min(high, high * most / std::max(.01f,
    textWidth(t, high, k))); }
inline void line(Pen& p, SimpleMeshData& m, const char* t, float x, float y, float z, float high, float most, const Vec3& col,
    const Type& k = { .18f }) {
    p.text(m, t, x, y, z, fitted(t, high, most, k), col, k);
}
// One letter under another.
inline void column(Pen& p, SimpleMeshData& m, const char* t, float x, float top, float z, float high, float step, const Vec3& col) {
    for (; *t; ++t, top -= step) {
        const char one[2] = { *t, 0 };
        if (*t != ' ') p.text(m, one, x, top - .5f * step, z, high, col, { .19f });
    }
}
// Tubes bent into letters: dark by day behind, burning in front.
inline void neon(Pen& p, const char* t, float x, float y, float z, float high, float most, const Vec3& light) {
    const float k = fitted(t, high, most, { .10f });
    p.text(p.of(S::Metal), t, x + .014f, y - .014f, z, k, light * .22f + Vec3(.03f, .03f, .03f), { .15f });
    p.text(p.glow(), t, x, y, z + .022f, k, light, { .10f });
}
// A board square to the wall with its name running down it, from y0 to y1; read from both ways along the street.
inline void blade(Pen& far_, Pen& mid, float x, float y0, float y1, float wide, const char* t, const Vec3& board, const Vec3& letters, int look) {
    const float in = .16f, c = in + .5f * wide, high = y1 - y0;
    far_.slab(S::Metal, x - .07f, x + .07f, y0, y1, in, in + wide, board, Whole);
    for (float y : { y0 + .25f, y1 - .25f }) mid.pipe(S::Metal, Vec3(x, y, 0), Vec3(x, y, in), .022f, ink::iron, 4);
    const float n = (float)std::strlen(t), step = (high - .24f) / n, k = std::min(step * .80f, wide * 1.05f);
    for (int s = -1; s <= 1; s += 2) {
        Pen q = mid.in(x + .07f * (float)s, 0, c, s > 0 ? 1 : 3);
        column(q, look == 1 ? q.glow() : q.of(S::Plaster), t, 0, y1 - .12f, .012f, k, step, letters);
        if (look == 2) for (float e : { -.5f * wide + .05f, .5f * wide - .05f }) q.slab(q.glow(), e - .014f, e + .014f, y0 + .06f, y1 - .06f, .004f,
            .022f, letters, OnWall);
        else for (float e : { y0 + .035f, y1 - .065f }) q.face(q.of(S::Plaster), -.5f * wide + .03f, .5f * wide - .03f, e, e + .03f, .008f,
            letters * .8f);
    }
}

// --------------------------------------------------------------------- cloth ---
// From the wall at y out to `out`, `drop` lower; a lip in front. Stripes of two colours, or one.
inline void awning(Pen& p, float x0, float x1, float y, float out, float drop, const Vec3& a, const Vec3& b, int stripes, float z = .02f) {
    SimpleMeshData& m = p.of(S::Plaster);
    const int n = std::max(1, stripes);
    for (int i = 0; i < n; ++i) {
        const float p0 = lerpf(x0, x1, (float)i / (float)n), p1 = lerpf(x0, x1, (float)(i + 1) / (float)n);
        const Vec3 c = i & 1 ? b : a;
        p.sheet(m, Vec3(0, out, drop), Vec3(p0, y, z), Vec3(p1, y, z), Vec3(p1, y - drop, z + out), Vec3(p0, y - drop, z + out), c, true);
        p.face(m, p0, p1, y - drop - .22f, y - drop, z + out, c * .92f);
        p.face(m, p0, p1, y - drop - .22f, y - drop, z + out - .012f, c * .5f, -1.0f);
    }
    for (float x : { x0, x1 }) p.pipe(S::Metal, Vec3(x, y - drop - .02f, z), Vec3(x, y - drop - .02f, z + out), .014f, ink::steel, 4);
}
// ... the round kind, like half a barrel; its ends are closed, its name goes on the front.
inline void hoop(Pen& p, float x0, float x1, float y, float r, const Vec3& col, const char* t, const Vec3& letters) {
    SimpleMeshData& m = p.of(S::Plaster);
    const int n = 5;
    for (int i = 0; i < n; ++i) {
        const float a = HALF_PI * (float)i / (float)n, b = HALF_PI * (float)(i + 1) / (float)n;
        const Vec3 u(0, y + r * (std::cos(a) - 1) * .9f, .02f + r * std::sin(a)), v(0, y + r * (std::cos(b) - 1) * .9f, .02f + r * std::sin(b));
        p.sheet(m, u + v - Vec3(0, 2 * (y - .9f * r), .04f), Vec3(x0, u.y, u.z), Vec3(x1, u.y, u.z), Vec3(x1, v.y, v.z), Vec3(x0, v.y, v.z),
            col * (1.0f - .05f * (float)i), i > 2);
        for (float x : { x0, x1 }) nymesh::tri(m, p.f.dir(x == x0 ? -1.0f : 1.0f, 0, 0), p.f.at(x, y - .9f * r, .02f), p.f.at(x, u.y, u.z),
            p.f.at(x, v.y, v.z), col * .8f);
    }
    p.face(m, x0, x1, y - .9f * r - .24f, y - .9f * r, .02f + r, col);
    p.face(m, x0, x1, y - .9f * r - .24f, y - .9f * r, .005f + r, col * .5f, -1.0f);
    line(p, m, t, .5f * (x0 + x1), y - .9f * r - .12f, .032f + r, .18f, .88f * (x1 - x0), letters);
}
inline void parasol(Pen& p, float x, float z, float r, float high, const Vec3& a, const Vec3& b) {
    p.pipe(S::Metal, Vec3(x, 0, z), Vec3(x, high + .1f, z), .022f, ink::steel, 5);
    p.turnedOn(S::Stone, x, 0, z, { { .24f, 0 }, { .22f, .07f }, { 0, .08f } }, Vec3(.3f, .3f, .29f), 8);
    const Vec3 top = p.f.at(x, high, z);
    for (int i = 0; i < 8; ++i) {
        const float t0 = TWO_PI * (float)i / 8.0f, t1 = TWO_PI * (float)(i + 1) / 8.0f;
        const Vec3 u = p.f.at(x + r * std::sin(t0), high - .30f * r, z + r * std::cos(t0)), v = p.f.at(x + r * std::sin(t1), high - .30f * r,
            z + r * std::cos(t1)), n = (u + v) * .5f - top + kUp * (1.4f * r);
        nymesh::tri(p.of(S::Plaster), n, top, u, v, i & 1 ? b : a);
        nymesh::tri(p.of(S::Plaster), -n, top, u, v, (i & 1 ? b : a) * .55f);
        const Vec3 o = p.f.dir(std::sin(.5f * (t0 + t1)), 0, std::cos(.5f * (t0 + t1)));
        facing(p.of(S::Plaster), o, u, v, v - kUp * .13f, u - kUp * .13f, (i & 1 ? b : a) * .92f);
    }
}

// -------------------------------------------------------------------- lights ---
// Paper on a frame, hung with its top at y; r its half width.
inline void lantern(Pen& p, float x, float y, float z, float r, const Vec3& light, bool tassel = true) {
    nymesh::lathe(p.glow(), p.f.at(x, y - 1.75f * r, z), { { .42f * r, 0 }, { r, .45f * r }, { r, 1.1f * r }, { .42f * r, 1.55f * r } }, light, 7);
    p.slab(S::Plaster, x - .36f * r, x + .36f * r, y - .20f * r, y, z - .36f * r, z + .36f * r, kGoldPaint, Whole);
    p.slab(S::Plaster, x - .36f * r, x + .36f * r, y - 1.92f * r, y - 1.75f * r, z - .36f * r, z + .36f * r, kGoldPaint, Whole);
    if (tassel) p.sheet(p.of(S::Plaster), Vec3(0, 0, 1), Vec3(x - .10f * r, y - 1.92f * r, z), Vec3(x + .10f * r, y - 1.92f * r, z),
        Vec3(x + .16f * r, y - 2.9f * r, z), Vec3(x - .16f * r, y - 2.9f * r, z), kLoud[0], true);
}
inline Vec3 sagging(const Vec3& a, const Vec3& b, float sag, float t) { return lerp(a, b, t) - kUp * (4.0f * sag * t * (1 - t)); }
inline void cable(SimpleMeshData& m, const Vec3& a, const Vec3& b, float sag, int n, const Vec3& col, float r = .008f) {
    for (int i = 0; i < n; ++i) {
        const Vec3 u = sagging(a, b, sag, (float)i / (float)n), v = sagging(a, b, sag, (float)(i + 1) / (float)n);
        const Vec3 s = normalizeSafe(cross(kUp, v - u), Vec3(1, 0, 0)) * r;
        for (const Vec3& o : { kUp - s * (.4f / r), -kUp }) facing(m, o, u - s, v - s, v + s, u + s, col);      // from above and from below, no more
    }
}
// Bulbs on a wire between two points of the world; `each`: a bulb, or a lantern when r is over a hand.
inline void bulbs(NyPart& p, NyDetail& d, const Vec3& a, const Vec3& b, float sag, int n, float r, const Vec3* light, int colours) {
    cable(p.of(S::Metal), a, b, sag, std::max(4, n / 2), ink::black);
    Pen q = penAt(p, d, Vec3(), normalizeSafe(cross(kUp, b - a), Vec3(0, 0, 1)));
    for (int i = 0; i < n; ++i) {
        const Vec3 c = sagging(a, b, sag, ((float)i + .5f) / (float)n);
        if (r > .10f) { Pen k = q; k.f.o = c; lantern(k, 0, 0, 0, r, light[i % colours], false); }
        else nymesh::ball(p.glow, c - kUp * r, Vec3(r, r * 1.3f, r), light[i % colours], 2, 4);
    }
}

// --------------------------------------------------------------------- wares ---
// The half of a turned thing that looks out of the window: nobody sees the rest.
inline void front(Pen& p, SimpleMeshData& m, float x, float y, float z, const std::vector<nymesh::Ring>& r, const Vec3& col, int n = 4) {
    for (int i = 0; i < n; ++i) {
        const float a = PI * ((float)i / (float)n - .5f), b = PI * ((float)(i + 1) / (float)n - .5f), c = .5f * (a + b);
        const Vec3 u(std::sin(a), 0, std::cos(a)), v(std::sin(b), 0, std::cos(b)), o(x, y, z);
        for (size_t k = 0; k + 1 < r.size(); ++k) {
            const Vec3 out(std::sin(c) * (r[k + 1].y - r[k].y), r[k].r - r[k + 1].r, std::cos(c) * (r[k + 1].y - r[k].y)), h0(0, r[k].y, 0),
                h1(0, r[k + 1].y, 0);
            const Vec3 q0 = o + u * r[k].r + h0, q1 = o + v * r[k].r + h0, q2 = o + v * r[k + 1].r + h1, q3 = o + u * r[k + 1].r + h1;
            if (r[k + 1].r < 1e-4f) nymesh::tri(m, p.f.dir(out.x, out.y, out.z), p.at(q0), p.at(q1), p.at(q2), col);
            else if (r[k].r < 1e-4f) nymesh::tri(m, p.f.dir(out.x, out.y, out.z), p.at(q0), p.at(q2), p.at(q3), col);
            else p.sheet(m, out, q0, q1, q2, q3, col);
        }
    }
}
inline void dome(Pen& p, SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int rings = 3, int n = 3) {
    auto at = [&](int i, int k) { const float a = PI * (float)i / (float)rings, b = PI * ((float)k / (float)n - .5f);
        return Vec3(std::sin(a) * std::sin(b) * hx, -std::cos(a) * hy, std::sin(a) * std::cos(b) * hz); };
    const Vec3 o(x, y, z);
    for (int i = 0; i < rings; ++i) for (int k = 0; k < n; ++k) {
        const Vec3 a = at(i, k), b = at(i, k + 1), c = at(i + 1, k + 1), d = at(i + 1, k), s = a + b + c + d, out(s.x / (hx * hx), s.y / (hy * hy),
            s.z / (hz * hz) + .01f);
        if (i == 0) nymesh::tri(m, p.f.dir(out.x, out.y, out.z), p.at(o + a), p.at(o + c), p.at(o + d), col);
        else if (i == rings - 1) nymesh::tri(m, p.f.dir(out.x, out.y, out.z), p.at(o + a), p.at(o + b), p.at(o + c), col);
        else p.sheet(m, out, o + a, o + b, o + c, o + d, col);
    }
}
// A tray tilted to the buyer, heaped: x its middle, hx half its width.
inline void heap(Pen& p, Dice& g, float x, float y, float z, float hx, float hz, const Vec3& col, float tilt = .10f) {
    p.slab(S::Wood, x - hx, x + hx, y, y + .06f, z - hz, z + hz, ink::pine * .8f, OnWall);
    p.sheet(p.of(S::Plaster), Vec3(0, 1, .4f), Vec3(x - hx + .02f, y + .10f + tilt, z - hz + .01f), Vec3(x + hx - .02f, y + .10f + tilt,
        z - hz + .01f), Vec3(x + hx - .02f, y + .05f, z + hz - .01f), Vec3(x - hx + .02f, y + .05f, z + hz - .01f), col * .55f);
    const int n = std::max(3, (int)(hx / .078f));
    for (int k = 0; k < 2; ++k) for (int i = 0; i < n - k; ++i) {
        const float t = .28f + .42f * (float)k;
        front(p, p.of(S::Plaster), x - hx + 2 * hx * ((float)i + .5f + .5f * (float)k) / (float)n, y + .05f + tilt * (1 - t) + .02f,
            z + hz * (1 - 2 * t), { { .064f, 0 }, { .056f, .055f }, { 0, .095f } }, col * g.in(.78f, 1.18f), 3);
    }
}
inline void fish(Pen& p, float x, float y, float z, float len, const Vec3& col) {
    p.ball(S::Metal, x, y + .035f, z, .5f * len, .035f, .15f * len, col, 3, 6);
    nymesh::tri(p.of(S::Metal), kUp, p.f.at(x + .44f * len, y + .04f, z), p.f.at(x + .66f * len, y + .04f, z - .13f * len), p.f.at(x + .66f * len,
        y + .04f, z + .13f * len), col * .8f);
}
// A tall pot on a ring of fire; what rises from it is marketRide's.
inline void pot(Pen& p, float x, float y, float z, float r, float h, const Vec3& col, bool half = false) {
    if (half) return front(p, p.of(S::Metal), x, y, z, { { r, 0 }, { r, h }, { 1.06f * r, h + .01f }, { .92f * r, h + .02f },
        { .92f * r, h - .05f } }, col);
    p.turnedOn(S::Metal, x, y, z, { { .85f * r, 0 }, { .85f * r, .05f }, { r, .06f }, { r, h }, { 1.06f * r, h + .01f }, { .94f * r, h + .02f },
        { .92f * r, h - .05f }, { 0, h - .05f } }, col, 9);
    for (float s : { -1.0f, 1.0f }) p.slab(S::Metal, x + s * 1.16f * r - .16f * r, x + s * 1.16f * r + .16f * r, y + .72f * h, y + .80f * h,
        z - .25f * r, z + .25f * r, ink::black, Whole);
}
// Bamboo steamers, n high.
inline void steamers(Pen& p, float x, float y, float z, float r, int n, bool half = false) {
    if (half) { for (int i = 0; i < n; ++i) front(p, p.of(S::Wood), x, y + .13f * (float)i, z, { { r, 0 }, { r, .10f }, { .90f * r, .13f } },
        ink::pine * (i & 1 ? 1.05f : .85f)); return front(p, p.of(S::Wood), x, y + .13f * (float)n, z, { { r, 0 }, { 0, .09f } }, ink::oak); }
    for (int i = 0; i < n; ++i) p.turnedOn(S::Wood, x, y + .13f * (float)i, z, { { r, 0 }, { r, .10f }, { .93f * r, .125f }, { 0, .13f } },
        ink::pine * (i & 1 ? 1.05f : .85f), 10);
    p.turnedOn(S::Wood, x, y + .13f * (float)n, z, { { r, 0 }, { .5f * r, .07f }, { .10f * r, .09f }, { .10f * r, .13f }, { 0, .13f } }, ink::oak,
        10);
}
inline void bowl(Pen& p, float x, float y, float z, const Vec3& col, const Vec3& food) {
    p.turnedOn(S::Plaster, x, y, z, { { .05f, 0 }, { .10f, .075f } }, col, 7);
    p.turnedOn(S::Plaster, x, y + .06f, z, { { .092f, 0 }, { 0, .02f } }, food, 6);
}
// Skewers in a row on a tray, or over coals; along x.
inline void skewers(Pen& p, Dice& g, float x0, float x1, float y, float z, const Vec3& meat) {
    for (float x = x0 + .04f; x < x1; x += .11f) {
        p.floor(S::Wood, x - .005f, x + .005f, z - .16f, z + .20f, y + .012f, ink::pine);
        const Vec3 c = meat * g.in(.75f, 1.2f);
        for (int k = 0; k < 3; ++k) p.slab(S::Plaster, x - .022f, x + .022f, y - .004f, y + .034f, z - .14f + .09f * (float)k,
            z - .07f + .09f * (float)k, k == 1 ? lerp(c, kFruit[3], .35f) : c, nyshop::Front | nyshop::Top);
    }
}
// Lacquered birds on a rail.
inline void ducks(Pen& p, float x0, float x1, float y, float z, int n) {
    p.pipe(S::Metal, Vec3(x0, y, z), Vec3(x1, y, z), .012f, ink::chrome, 4);
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
        const Vec3 c = Vec3(.44f, .13f, .035f) * (.85f + .1f * (float)(i % 4));
        front(p, p.of(S::Plaster), x, y - .20f, z, { { .032f, 0 }, { .012f, .20f } }, c, 3);
        dome(p, p.of(S::Plaster), x, y - .36f, z, .085f, .17f, .075f, c, 4, 3);
    }
}
// A seated cat with one paw in the air, `h` high. It is lucky for somebody.
inline void luckyCat(Pen& p, float x, float y, float z, float h, const Vec3& col, bool arm = true) {
    p.ball(S::Plaster, x, y + .32f * h, z, .30f * h, .33f * h, .26f * h, col, 5, 9);
    p.ball(S::Plaster, x, y + .74f * h, z + .02f * h, .25f * h, .21f * h, .21f * h, col, 5, 9);
    for (float s : { -1.0f, 1.0f }) {
        nymesh::tri(p.of(S::Plaster), p.f.z, p.f.at(x + s * .06f * h, y + .90f * h, z + .06f * h), p.f.at(x + s * .23f * h, y + .84f * h,
            z + .06f * h), p.f.at(x + s * .19f * h, y + 1.06f * h, z + .04f * h), kLoud[0]);
        p.face(p.of(S::Plaster), x + s * .10f * h - .03f * h, x + s * .10f * h + .03f * h, y + .77f * h, y + .79f * h, z + .235f * h, ink::black);
        p.ball(S::Plaster, x + s * .15f * h, y + .07f * h, z + .20f * h, .09f * h, .07f * h, .11f * h, col, 3, 6);
    }
    if (arm) p.pipe(p.of(S::Plaster), Vec3(x + .27f * h, y + .42f * h, z + .10f * h), Vec3(x + .34f * h, y + .88f * h, z + .14f * h), .075f * h,
        .085f * h, col, 7);
    if (arm) p.ball(S::Plaster, x + .345f * h, y + .92f * h, z + .15f * h, .095f * h, .09f * h, .085f * h, col, 4, 7);
    p.turnedOn(S::Plaster, x, y + .52f * h, z + .01f * h, { { .23f * h, 0 }, { .25f * h, .03f * h }, { .22f * h, .06f * h } }, kLoud[0], 9);
    p.ball(S::Metal, x, y + .50f * h, z + .25f * h, .05f * h, .05f * h, .04f * h, kGoldPaint, 3, 6);
    p.slab(S::Metal, x - .09f * h, x + .09f * h, y + .16f * h, y + .40f * h, z + .24f * h, z + .29f * h, kGoldPaint, Standing);
}
// A plastic stool, a hand's height lower than one would like.
inline void lowStool(Pen& p, float x, float z, const Vec3& col, float y = 0) {
    p.turnedOn(S::Plaster, x, y, z, { { .17f, 0 }, { .14f, .45f }, { 0, .46f } }, col, 6);
}
inline void bin(Pen& p, float x, float z, const Vec3& col) {
    p.turnedOn(S::Metal, x, 0, z, { { .24f, 0 }, { .29f, .82f }, { .31f, .83f }, { .31f, .88f }, { .20f, .88f }, { .18f, .74f }, { 0, .74f } }, col,
        9);
    p.solid(x - .27f, x + .27f, 0, .88f, z - .27f, z + .27f, Surface::Metal);
}
// Cooking gas, or drinking water.
inline void bottleOfGas(Pen& p, float x, float z, const Vec3& col) {
    p.turnedOn(S::Metal, x, 0, z, { { .15f, 0 }, { .16f, .04f }, { .16f, .44f }, { .08f, .54f }, { .05f, .54f }, { .05f, .62f }, { 0, .62f } }, col,
        8);
}
// Small, with a box on the back: every dinner within a mile comes on one of these. Its nose at +x.
inline void scooter(Pen p, const Vec3& paint, const Vec3& box, const char* t) {
    for (float x : { -.58f, .60f }) {
        p.pipe(p.of(S::Plaster), Vec3(x, .23f, -.05f), Vec3(x, .23f, .05f), .23f, .23f, ink::black, 10);
        for (float s : { -1.0f, 1.0f }) { p.disc(p.of(S::Plaster), Vec3(x, .23f, .05f * s), Vec3(0, 0, s), .23f, ink::black, 10);
            p.disc(p.of(S::Metal), Vec3(x, .23f, .054f * s), Vec3(0, 0, s), .12f, ink::steel, 8); }
    }
    SimpleMeshData& m = p.of(S::Plaster);
    p.slab(m, -.18f, .36f, .24f, .33f, -.15f, .15f, ink::black * 1.6f, Whole);
    p.slab(m, -.74f, -.14f, .33f, .64f, -.14f, .14f, paint, Whole);
    p.slab(m, -.72f, -.08f, .64f, .74f, -.13f, .13f, ink::black, Whole);
    p.sheet(m, Vec3(1, .3f, 0), Vec3(.50f, .30f, -.19f), Vec3(.50f, .30f, .19f), Vec3(.36f, .90f, .16f), Vec3(.36f, .90f, -.16f), paint, true);
    p.pipe(S::Metal, Vec3(.58f, .28f, 0), Vec3(.34f, 1.02f, 0), .028f, ink::steel, 5);
    p.pipe(S::Metal, Vec3(.33f, 1.02f, -.33f), Vec3(.33f, 1.02f, .33f), .016f, ink::black, 4);
    p.slab(p.glow(), .43f, .46f, .82f, .92f, -.06f, .06f, ink::cool * .8f, Whole);
    for (float s : { -.30f, .30f }) p.pipe(S::Metal, Vec3(.34f, 1.02f, s), Vec3(.30f, 1.22f, s * 1.1f), .008f, ink::black, 3);
    p.slab(m, -.92f, -.42f, .76f, 1.20f, -.24f, .24f, box, Whole);
    for (int s : { 0, 2 }) { Pen q = p.in(-.67f, .98f, 0, s); line(q, q.of(S::Plaster), t, 0, 0, .246f, .12f, .42f, inkOn(box)); }
    p.solid(-.90f, .76f, 0, 1.05f, -.20f, .20f, Surface::Metal);
}
// Where the player sits or is served, at a height of its own.
inline void spot(Pen& p, NyDetail& d, NyUse use, float x, float z, float faceX, float faceZ, const char* name, int id = 0, float radius = 1.2f) {
    const Vec3 n = p.f.dir(faceX, 0, faceZ);
    place(d, use, p.f.at(x, 0, z), name, std::atan2(n.x, n.z), id, radius);
}
// A round table and the stools about it; the stools give way, the table does not.
inline void stoolTable(Pen p, Dice& g, float r, const Vec3& top, const Vec3& seat, int stools, bool laid) {
    nyshop::table(p, r, r, .72f, top, true);
    const float a0 = g.in(0, 1);
    for (int i = 0; i < stools; ++i) { const float a = a0 + TWO_PI * (float)i / (float)stools; lowStool(p, (r + .30f) * std::sin(a),
        (r + .30f) * std::cos(a), seat); }
    if (laid) for (int i = 0; i < 3; ++i) { const float a = a0 + 2.1f * (float)i; bowl(p, .55f * r * std::sin(a), .72f, .55f * r * std::cos(a),
        i & 1 ? ink::white : kLoud[g.n(6)], kFruit[g.n(8)]); }
}
} } } // namespace pm::queenspart::shopkit
