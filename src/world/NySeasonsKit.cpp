// The stuffs decorations are made of. See NySeasonsKit.h.
#include "NySeasonsKit.h"
#include "NyShapes.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
using nymesh::facing;
using nymesh::tri;

Vec3 partyBulb(int i) {
    static const Vec3 c[5] = { kRedLight, kGoldLight, kGreenLight, kBlueLight, Vec3(1.0f, .12f, .55f) };
    return c[((i % 5) + 5) % 5];
}
static Vec3 lightOf(int colour, int i) { return colour == 2 ? partyBulb(i) : colour == 1 ? kCool : kWarm; }

void bulb(Kit& k, const Vec3& c, float r, const Vec3& light) {
    SimpleMeshData& m = k.glow();
    const Vec3 o = k.at(c), up(0, r * 1.25f, 0);
    Vec3 e[3];
    for (int i = 0; i < 3; ++i) e[i] = circle(TWO_PI * (float)i / 3.0f, r);
    if (k.rough || r < .045f) {                                 // seen from below, mostly: a cup with a lid
        for (int i = 0; i < 3; ++i) { const Vec3 &a = e[i], &b = e[(i + 1) % 3]; tri(m, a + b - up, o + a, o + b, o - up, light); }
        tri(m, up, o + e[0], o + e[1], o + e[2], light);
        return;
    }
    for (int i = 0; i < 3; ++i) {
        const Vec3 &a = e[i], &b = e[(i + 1) % 3];
        tri(m, a + b + up, o + a, o + b, o + up, light);
        tri(m, a + b - up, o + a, o + b, o - up, light * .85f);
    }
}

std::vector<Vec3> hanging(const Vec3& a, const Vec3& b, float sag, int n) {
    std::vector<Vec3> p;
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n;
        p.push_back(lerp(a, b, t) - Vec3(0, sag * 4.0f * t * (1.0f - t), 0));
    }
    return p;
}
void wire(Kit& k, const std::vector<Vec3>& line, float r, const Vec3& col, int sides) {
    if (k.rough) {
        for (size_t i = 0; i + 1 < line.size(); i += 3) k.pipe(k[S::Metal], line[i], line[std::min(i + 3, line.size() - 1)], r * 1.4f, col, 3);
        return;
    }
    for (size_t i = 0; i + 1 < line.size(); ++i) k.pipe(k[S::Metal], line[i], line[i + 1], r, col, sides);
}
// Calls f(point, number) every `every` metres of a line, half a step in from its ends.
template <class F> static void along(const std::vector<Vec3>& line, float every, F&& f) {
    float all = 0;
    for (size_t i = 0; i + 1 < line.size(); ++i) all += length(line[i + 1] - line[i]);
    const int n = std::max(1, (int)std::lround(all / every));
    const float step = all / (float)n;
    float next = .5f * step, been = 0;
    int c = 0;
    for (size_t i = 0; i + 1 < line.size() && c < n; ++i) {
        const float l = length(line[i + 1] - line[i]);
        while (c < n && next <= been + l + 1e-4f) { f(lerp(line[i], line[i + 1], l > 0 ? (next - been) / l : 0.0f), c++); next += step; }
        been += l;
    }
}
void bulbs(Kit& k, const std::vector<Vec3>& line, float every, float r, int colour, float below) {
    // Far off every second lamp does, if it is as bright as two.
    along(line, k.rough ? every * 2.2f : every,
          [&](const Vec3& p, int i) { bulb(k, p - Vec3(0, below, 0), k.rough ? r * 1.45f : r, lightOf(colour, i)); });
}

void garland(Kit& k, const std::vector<Vec3>& line, float r, uint32_t& rng, int lit, float berries) {
    // The body is a rough tube; what makes it fir are the twigs that stick out of it.
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 dark = kFir * .8f;
    for (size_t i = 0; i + 1 < line.size(); ++i) k.pipe(m, line[i], line[i + 1], r * .62f, dark, 5);
    if (!k.rough) along(line, r * .85f, [&](const Vec3& p, int i) {
        Vec3 dir(1, 0, 0);
        for (size_t q = 0; q + 1 < line.size(); ++q)
            if (dot(p - line[q], line[q + 1] - line[q]) >= 0) dir = normalizeSafe(line[q + 1] - line[q], dir);
        const Vec3 u = normalizeSafe(cross(std::fabs(dir.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), dir), Vec3(0, 0, 1)), v = cross(dir, u);
        const float a = 2.4f * (float)i + pick(rng, -.4f, .4f);
        for (int t = 0; t < 2; ++t) {
            const float b = a + 3.0f * (float)t;
            const Vec3 out = u * std::cos(b) + v * std::sin(b), side = cross(dir, out) * (r * .34f);
            const Vec3 root = p + out * (r * .35f), tip = p + out * (r * pick(rng, 1.1f, 1.55f)) + dir * (r * pick(rng, .3f, .9f));
            k.tri(m, cross(tip - root, side), root - side, root + side, tip, lerp(kFir, kFirTip, rnd(rng)));
            k.tri(m, cross(side, tip - root), root - side, root + side, tip, kFir);
        }
        if (rnd(rng) < berries * .25f) {
            const Vec3 out = u * std::cos(a + 1.5f) + v * std::sin(a + 1.5f);
            const Vec3 c = p + out * (r * .95f);
            k.ball(m, c.x, c.y, c.z, r * .22f, r * .22f, r * .22f, kRibbon, 3, 5);
        }
        if (lit >= 0 && i % 3 == 1) {
            const Vec3 out = u * std::cos(a - 1.4f) + v * std::sin(a - 1.4f);
            bulb(k, p + out * (r * 1.15f), std::max(.018f, r * .15f), lightOf(lit, i / 3));
        }
    });
}

void bow(Kit& k, const Vec3& c, float s, const Vec3& col) {
    SimpleMeshData& m = k[S::Plaster];
    for (float e : { -1.0f, 1.0f }) {
        // A loop is a flattened tube: front, bulging edge and the dark inside of it.
        const Vec3 in = c + Vec3(e * .10f * s, 0, .05f * s), a = c + Vec3(e * .62f * s, .34f * s, .10f * s),
                   b = c + Vec3(e * .58f * s, -.16f * s, .10f * s);
        const Vec3 af = a + Vec3(-e * .06f * s, -.02f * s, .16f * s), bf = b + Vec3(-e * .06f * s, .02f * s, .16f * s);
        k.sheet(m, Vec3(0, 0, 1), in + Vec3(0, .07f * s, .06f * s), af, bf, in + Vec3(0, -.07f * s, .06f * s), col, true);
        k.sheet(m, Vec3(e, 0, 0), a, af, bf, b, col * .72f, true);
        k.sheet(m, Vec3(0, 0, -1), in + Vec3(0, .07f * s, 0), a, b, in + Vec3(0, -.07f * s, 0), col * .55f, true);
        const Vec3 t0 = c + Vec3(e * .03f * s, -.05f * s, .05f * s), t1 = c + Vec3(e * .34f * s, -.92f * s, .03f * s);
        const Vec3 w(.10f * s, .03f * s, 0);
        k.sheet(m, Vec3(0, 0, 1), t0 - w, t0 + w, t1 + w * 1.4f, t1 - w * 1.4f, col * (e > 0 ? .92f : .80f), true);
    }
    k.box(m, c.x, c.y, c.z + .09f * s, .11f * s, .10f * s, .08f * s, col * 1.08f, nystreet::Whole);
}

void neon(Kit& k, const std::vector<Vec3>& line, float r, const Vec3& light, bool closed) {
    const size_t n = line.size();
    for (size_t i = 0; i + (closed ? 0 : 1) < n; ++i) k.pipe(k.glow(), line[i], line[(i + 1) % n], r, light, 4);
}

void star(Kit& k, SimpleMeshData& m, const Vec3& c, float r, float inner, int points, float thick, const Vec3& col, float turn) {
    auto rim = [&](int i) {
        const float a = turn + PI * (float)i / (float)points, q = i & 1 ? r * inner : r;
        return c + Vec3(q * std::sin(a), q * std::cos(a), 0);
    };
    // Raised in the middle on both sides, so each ray has a lit and a shaded half.
    for (int i = 0; i < 2 * points; ++i)
        for (float e : { 1.0f, -1.0f }) k.tri(m, Vec3(0, 0, e), rim(i), rim(i + 1), c + Vec3(0, 0, e * thick), col * (i & 1 ? 1.0f : .80f));
}

void fir(Kit& k, const Vec3& foot, const Fir& f, uint32_t& rng) {
    SimpleMeshData &m = k[S::Plaster], &w = k[S::Wood];
    const float trunk = f.high * f.stem * .55f;
    k.pipe(w, foot, foot + Vec3(0, f.high * .8f, 0), f.high * .018f + .012f, kBark, 6);
    const float body = f.high - trunk;
    const float phase = pick(rng, 0, 6.28f);
    for (int t = 0; t < f.tiers; ++t) {
        const float a = (float)t / (float)f.tiers, b = (float)(t + 1) / (float)f.tiers;
        // A tier starts under the one above it and droops outwards.
        const float r = f.wide * (1.0f - .90f * a), y0 = trunk + body * a, y1 = trunk + body * std::min(1.0f, b + .55f / (float)f.tiers),
                    r1 = f.wide * (1.0f - .95f * b) * .30f;
        for (int i = 0; i < f.sides; ++i) {
            auto at = [&](float q, float rr, float y) {
                const Vec3 p = circle(phase + .5f * (float)t + TWO_PI * q / (float)f.sides, rr);
                return foot + Vec3(p.x, y, p.z);
            };
            const float reach = r * pick(rng, .86f, 1.10f), drop = body / (float)f.tiers * pick(rng, .10f, .32f);
            const Vec3 in0 = at((float)i, r1, y1), in1 = at((float)i + 1, r1, y1), e0 = at((float)i + .06f, r * .74f, y0 + drop * .9f),
                       e1 = at((float)i + .94f, r * .74f, y0 + drop * .9f), tip = at((float)i + .5f, reach, y0 - drop * .4f);
            const Vec3 out = at((float)i + .5f, 1.0f, 0) - foot + Vec3(0, .8f, 0);
            const Vec3 g = lerp(f.green, f.green * 1.9f, rnd(rng) * .6f);
            const Vec3 top = f.snow > 0 && rnd(rng) < f.snow ? kSnow * .95f : g;
            k.sheet(m, out, e0, e1, in1, in0, lerp(g, top, .85f));
            k.tri(m, out, e0, tip, e1, f.snow > 0 && rnd(rng) < f.snow * .8f ? kSnow : g * 1.35f);
            k.tri(m, Vec3(0, -1, 0), e0, tip, e1, g * .45f);
        }
        k.disc(m, foot + Vec3(0, y0 + body / (float)f.tiers * .12f, 0), Vec3(0, -1, 0), r * .74f, f.green * .35f, 8);
    }
    // Lights and balls sit where the boughs end, on a spiral.
    auto onIt = [&](float v, float a, float out) {
        const Vec3 p = circle(a, f.wide * (1.0f - .92f * v) * out);
        return foot + Vec3(p.x, trunk + body * v * .97f + body * .02f, p.z);
    };
    for (int i = 0; i < f.lights; ++i) {
        const float v = 1.0f - std::sqrt(1.0f - ((float)i + .5f) / (float)f.lights);
        bulb(k, onIt(v, 2.39996f * (float)i, 1.0f), clampf(f.high * .008f, .016f, .055f), lightOf(f.colour, i));
    }
    const int hung = (int)(f.balls * 26.0f);
    for (int i = 0; i < hung; ++i) {
        const float v = 1.0f - std::sqrt(1.0f - ((float)i + .3f) / (float)hung), s = clampf(f.high * .016f, .022f, .13f);
        const Vec3 c = onIt(v, 1.1f + 2.39996f * (float)i, 1.02f);
        static const Vec3 paint[5] = { kRibbon, kGold, kSilver, { .05f, .16f, .40f }, kRibbon };
        k.ball(k[S::Metal], c.x, c.y - s, c.z, s, s, s, paint[i % 5], 4, 7);
    }
}

void lie(Kit& k, SimpleMeshData& m, const Lie& l, uint32_t& rng) {
    const int n = std::max(1, (int)std::ceil((l.x1 - l.x0) / (k.rough ? l.step * 2.2f : l.step))), a = k.rough ? 2 : std::max(2, l.across);
    std::vector<Vec3> was((size_t)a + 1), now((size_t)a + 1);
    for (int i = 0; i <= n; ++i) {
        const float x = lerpf(l.x0, l.x1, (float)i / (float)n);
        // The ends run out in a slope, unless told to be cut.
        const float end = l.ends > 0 ? std::min(1.0f, std::min((float)i, (float)(n - i)) * .5f + .12f) : 1.0f,
                    bump = end * (1.0f + l.rough * (rnd(rng) - .5f) * 2.0f);
        for (int j = 0; j <= a; ++j) {
            const float t = (float)j / (float)a;
            const float rise = t < l.peak ? t / std::max(l.peak, .01f) : (1.0f - t) / std::max(1.0f - l.peak, .01f);
            const float h = l.high * bump * std::sin(HALF_PI * saturate(rise)) * (1.0f + (j && j < a ? l.rough * .5f * (rnd(rng) - .5f) : 0.0f));
            const float edge = j == 0 || j == a ? l.rough * .12f * (l.z1 - l.z0) * (rnd(rng) - .5f) : 0.0f;
            // A peak at the very side is a cut face: it stands straight up from the foot.
            const bool cut = (j == 0 && l.peak < .02f) || (j == a && l.peak > .98f);
            now[(size_t)j] = Vec3(x, l.y + (cut ? l.high * bump : h), lerpf(l.z0, l.z1, t) + (cut ? 0.0f : edge));
        }
        if (i)
            for (int j = 0; j < a; ++j)
                k.sheet(m, Vec3(0, 1, 0), was[(size_t)j], now[(size_t)j], now[(size_t)j + 1], was[(size_t)j + 1], l.col * pick(rng, .94f, 1.03f));
        if (i && l.peak < .02f)
            k.sheet(m, Vec3(0, 0, -1), Vec3(was[0].x, l.y, was[0].z), Vec3(now[0].x, l.y, now[0].z), now[0], was[0], l.col * .90f);
        if (i && l.peak > .98f)
            k.sheet(m, Vec3(0, 0, 1), Vec3(was[(size_t)a].x, l.y, was[(size_t)a].z), Vec3(now[(size_t)a].x, l.y, now[(size_t)a].z), now[(size_t)a],
                    was[(size_t)a], l.col * .90f);
        was = now;
    }
}

void heap(Kit& k, SimpleMeshData& m, const Vec3& c, float rx, float rz, float high, const Vec3& col, uint32_t& rng, int sides, int rings,
          float rough) {
    const size_t first = m.verts.size();
    std::vector<Vec3> was((size_t)sides), now((size_t)sides);
    for (int r = 0; r <= rings; ++r) {
        const float t = (float)r / (float)rings, y = high * std::sin(HALF_PI * t), w = std::cos(HALF_PI * t * .97f);
        for (int i = 0; i < sides; ++i) {
            const Vec3 q = circle(TWO_PI * (float)i / (float)sides, 1.0f);
            const float j = 1.0f + rough * (rnd(rng) - .5f) * (r < rings ? 1.6f : 0.0f);
            now[(size_t)i] = c + Vec3(q.x * rx * w * j, r ? y * (1.0f + rough * .5f * (rnd(rng) - .5f)) : 0.0f, q.z * rz * w * j);
        }
        if (r) for (int i = 0; i < sides; ++i) {
            const int e = (i + 1) % sides;
            const Vec3 out = (was[(size_t)i] + was[(size_t)e]) * .5f - c + Vec3(0, high * (.35f + t), 0);
            k.sheet(m, out, was[(size_t)i], was[(size_t)e], now[(size_t)e], now[(size_t)i], col * pick(rng, .88f, 1.06f));
        }
        was = now;
    }
    for (int i = 1; i + 1 < sides; ++i) k.tri(m, Vec3(0, 1, 0), was[0], was[(size_t)i], was[(size_t)i + 1], col);
    nymesh::soften(m, first, 75.0f);
}

void pumpkin(Kit& k, const Vec3& c, float r, int face, uint32_t& rng, float turn) {
    SimpleMeshData& m = k[S::Plaster];
    Kit q = k.in(c.x, c.y, c.z, turn);
    const float high = r * pick(rng, .74f, .98f);
    const Vec3 skin = kPumpkin * pick(rng, .82f, 1.15f);
    // Fat ribs with a narrow crease between them, drawn in round the stalk and underneath. The
    // points are shared, so thirty-six sides weigh what fourteen flat ones did.
    const int ribs = r > .16f ? 9 : 8, each = k.rough ? 2 : r > .16f ? 4 : 3, sides = ribs * each, rings = k.rough ? 5 : r > .16f ? 9 : 7;
    auto at = [&](float a, float t) {                          // round, and from the ground to the stalk
        const float w = std::fabs(std::cos(.5f * (float)ribs * a)), e = PI * t, fold = 1.0f - .15f * sq(1.0f - w), in = clampf((t - .74f) / .26f, 0, 1);
        const float body = r * std::sin(e) * fold;
        return Vec3(body * std::sin(a), high - high * std::cos(e) - high * .34f * in * in * (1.6f - .6f * w), body * std::cos(a));
    };
    const uint32_t from = (uint32_t)m.verts.size(), row = (uint32_t)sides + 1;
    for (int j = 0; j <= rings; ++j)
        for (int i = 0; i <= sides; ++i) {
            const float t = clampf((float)j / (float)rings, .012f, .988f), a = TWO_PI * (float)i / (float)sides, d = .35f * TWO_PI / (float)sides;
            const Vec3 p = at(a, t), u = at(a + d, t) - at(a - d, t), v = at(a, std::min(.995f, t + .02f)) - at(a, std::max(.005f, t - .02f));
            const float w = std::fabs(std::cos(.5f * (float)ribs * a));
            SimpleVertex s;
            s.pos = q.at(p);
            const Vec3 n = normalizeSafe(cross(v, u), Vec3(0, 1, 0)), tan = normalizeSafe(u, Vec3(1, 0, 0));
            s.nrm = normalizeSafe(q.f.dir(-n.x, -n.y, -n.z), Vec3(0, 1, 0));
            const Vec3 along = q.f.dir(tan.x, tan.y, tan.z);
            s.tan[0] = (int8_t)std::lround(along.x * 127); s.tan[1] = (int8_t)std::lround(along.y * 127); s.tan[2] = (int8_t)std::lround(along.z * 127); s.tan[3] = 127;
            s.uv[0] = a * r; s.uv[1] = 2.4f * high * t;
            // Deep in the creases, green yet round the stalk, and dark where it stood on the earth.
            s.col = skin * ((.72f + .28f * w) * (t < .12f ? .75f : 1.0f));
            if (t > .93f) s.col = lerp(s.col, kStem, .45f);
            m.verts.push_back(s);
        }
    for (int j = 0; j < rings; ++j)
        for (int i = 0; i < sides; ++i) {
            const uint32_t p = from + (uint32_t)j * row + (uint32_t)i, s = p + 1, d = s + row, e = p + row;
            m.idx.insert(m.idx.end(), { p, s, d, p, d, e });
        }
    {
        // The stalk: wide where it holds on, ribbed, bent the way the vine went.
        const float top = 1.62f * high;
        const Vec3 s0 = q.at(Vec3(0, top, 0)), s1 = q.at(Vec3(.03f * r, top + .16f * r, .02f * r)), s2 = q.at(Vec3(.17f * r, top + .46f * r, .09f * r));
        nymesh::rod(m, s0, s1, .20f * r, .105f * r, kStem, 7);
        nymesh::rod(m, s1, s2, .105f * r, .12f * r, kStem * 1.15f, 7);
    }
    if (!face) return;
    // The face is cut out of the front: the light inside is seen through it.
    SimpleMeshData& g = q.glow();
    auto on = [&](float x, float y) {                         // on the skin, a hair in front of it
        const float w = std::sqrt(std::max(.05f, 1.0f - sq((y - high) / high))), d = std::sqrt(std::max(.02f, w * w - sq(x / r)));
        return Vec3(x, y, r * d * 1.015f + .004f);
    };
    auto cut = [&](float x0, float y0, float x1, float y1, float x2, float y2) {
        q.tri(g, Vec3(0, 0, 1), on(x0 * r, high + y0 * r), on(x1 * r, high + y1 * r), on(x2 * r, high + y2 * r), kFlame);
    };
    const float brow = face == 2 ? .20f : face == 3 ? -.10f : .08f;
    for (float e : { -1.0f, 1.0f }) {
        cut(e * .16f, .12f, e * .46f, .12f, e * (.30f + (face == 2 ? .12f : 0.0f)), .34f + brow);
        if (face == 4) cut(e * .16f, .12f, e * .46f, .12f, e * .30f, -.06f);
    }
    if (face != 3) cut(-.07f, -.06f, .07f, -.06f, 0, .06f);
    const int teeth = face == 1 ? 4 : face == 5 ? 7 : 5;
    const float wide = face == 3 ? .22f : .50f, grin = face == 2 ? -.12f : .14f;
    for (int i = 0; i < teeth; ++i) {
        const float a = -wide + 2 * wide * (float)i / (float)teeth, b = -wide + 2 * wide * (float)(i + 1) / (float)teeth, h = .5f * (a + b);
        auto lift = [&](float x) { return -.30f + grin * sq(x / wide); };
        if (i & 1) cut(a, lift(a), b, lift(b), h, lift(h) - .16f);
        else { cut(a, lift(a), b, lift(b), h, lift(h) + .11f); cut(a, lift(a), b, lift(b), h, lift(h) - .11f); }
    }
}

void fleck(Kit& k, SimpleMeshData& m, const Vec3& c, const Vec3& n0, float s, float spin, const Vec3& col, bool both) {
    const Vec3 n = normalizeSafe(n0, Vec3(0, 1, 0)),
               u0 = normalizeSafe(cross(std::fabs(n.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), n), Vec3(1, 0, 0)), v0 = cross(n, u0);
    const Vec3 u = u0 * std::cos(spin) + v0 * std::sin(spin), v = cross(n, u);
    k.sheet(m, n, c - u * s, c - v * (s * .62f), c + u * s, c + v * (s * .62f), col, both);
}

void tufts(Kit& k, SimpleMeshData& m, float high, float r, int clusters, int each, float s, const Vec3* cols, int ncol, uint32_t& rng, float inner) {
    // The crown of a street tree starts at two fifths of its height and is egg shaped.
    const Vec3 c(0, high * .72f, 0);
    const float ry = high * .27f;
    if (k.rough) { clusters = clusters * 2 / 5; s *= 1.5f; }
    for (int i = 0; i < clusters; ++i) {
        const float v = 1.0f - 2.0f * ((float)i + .5f) / (float)clusters, w = std::sqrt(1.0f - v * v), a = 2.39996f * (float)i + pick(rng, -.3f, .3f),
                    d = pick(rng, inner, 1.02f);
        const Vec3 dir(w * std::sin(a), v, w * std::cos(a)), p = c + Vec3(dir.x * r * d, dir.y * ry * d, dir.z * r * d);
        const Vec3 col = cols[dice(rng, ncol)];
        for (int e = 0; e < each; ++e) {
            const Vec3 off(pick(rng, -1, 1), pick(rng, -.7f, .7f), pick(rng, -1, 1));
            fleck(k, m, p + off * (s * 1.9f), dir + off * .8f + Vec3(0, .3f, 0), s * pick(rng, .75f, 1.25f), pick(rng, 0, 3),
                  col * pick(rng, .82f, 1.12f), true);
        }
    }
}

void cloth(Kit& k, SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, int folds, float deep,
           const Vec3* second) {
    const Vec3 n = normalizeSafe(cross(b - a, d - a), Vec3(0, 0, 1));
    for (int i = 0; i < folds; ++i) {
        const float s = (float)i / (float)folds, e = (float)(i + 1) / (float)folds;
        const Vec3 w0 = n * (deep * ((i & 1) ? 1.0f : -1.0f)), w1 = w0 * -1.0f;
        const Vec3 tone = (second && (i & 1) ? *second : col) * ((i & 1) ? 1.0f : .90f);
        k.sheet(m, n, lerp(a, b, s) + w0, lerp(a, b, e) + w1, lerp(d, c, e) + w1, lerp(d, c, s) + w0, tone, true);
    }
}

void flags(Kit& k, const std::vector<Vec3>& line, float s, float drop, const Vec3* cols, int ncol, bool square, float gap) {
    if (k.rough) { s *= 1.7f; drop *= 1.25f; }
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 dir = normalizeSafe(line.back() - line.front(), Vec3(1, 0, 0)) * (.5f * s), out = cross(dir, Vec3(0, 1, 0));
    along(line, s * (1.0f + gap), [&](const Vec3& p, int i) {
        const Vec3 tip = p - Vec3(0, drop, 0) + normalizeSafe(out, Vec3(0, 0, 1)) * (drop * .22f * std::sin(1.7f * (float)i));
        const Vec3& col = cols[i % ncol];
        if (square) k.sheet(m, out, p - dir, p + dir, tip + dir, tip - dir, col, true);
        else { k.tri(m, out, p - dir, p + dir, tip, col); k.tri(m, -out, p - dir, p + dir, tip, col * .85f); }
    });
}

void fan(Kit& k, const Vec3& c, float r, const Vec3* cols, int ncol, int pleats) {
    SimpleMeshData& m = k[S::Plaster];
    for (int g = 0; g < ncol; ++g) {
        const float r0 = r * (1.0f - (float)g / (float)ncol), r1 = r * (1.0f - (float)(g + 1) / (float)ncol);
        for (int i = 0; i < 2 * pleats; ++i) {
            auto at = [&](int j, float q) {
                const float a = -HALF_PI + PI * (float)j / (float)(2 * pleats);
                return c + Vec3(q * std::sin(a), -q * std::cos(a), (j & 1 ? .055f : .015f) * (q > 0 ? 1.0f : 0.0f));
            };
            const Vec3 col = cols[g] * (i & 1 ? 1.0f : .82f);
            if (r1 < .01f) k.tri(m, Vec3(0, 0, 1), at(i, r0), at(i + 1, r0), at(i, 0), col);
            else k.sheet(m, Vec3(0, 0, 1), at(i, r0), at(i + 1, r0), at(i + 1, r1), at(i, r1), col);
        }
    }
    k.box(m, c.x, c.y + .02f, c.z + .03f, r, .03f, .03f, cols[ncol - 1], nystreet::Whole);
}

void lantern(Kit& k, const Vec3& c, float r, float high, const Vec3& col, const Vec3& light, bool tassel) {
    SimpleMeshData& m = k[S::Plaster];
    const int sides = k.rough ? 5 : r > .30f ? 10 : 7, rings = k.rough ? 2 : 4;
    auto at = [&](int i, int j, float grow) {
        const float t = (float)j / (float)rings, w = .42f + .58f * std::sin(PI * t);
        const Vec3 p = circle(TWO_PI * (float)i / (float)sides, r * w * grow);
        return c + Vec3(p.x, -high * t, p.z);
    };
    // Paper by turns dull and lit, as the ribs shade it.
    for (int i = 0; i < sides; ++i)
        for (int j = 0; j < rings; ++j) {
            const Vec3 a = at(i, j, 1), b = at(i + 1, j, 1), d = at(i + 1, j + 1, 1), e = at(i, j + 1, 1),
                       out = a + b + d + e - (c - Vec3(0, .5f * high, 0)) * 4.0f;
            k.sheet((i + j) & 1 ? m : k.glow(), out, a, b, d, e, (i + j) & 1 ? col : light);
        }
    if (!k.rough)
        for (float y : { 0.0f, -high })
            k.lathe(k[S::GoldLeaf], c.x, c.y + y - .02f * high, c.z, { { r * .44f, 0 }, { r * .46f, high * .06f }, { 0, high * .07f } }, kGold, 6);
    if (tassel && !k.rough) {
        k.pipe(m, c - Vec3(0, high, 0), c - Vec3(0, high * 1.16f, 0), .012f, kGold, 3);
        k.lathe(m, c.x, c.y - high * 1.55f, c.z, { { r * .16f, 0 }, { r * .12f, high * .30f }, { r * .05f, high * .40f } }, col, 4);
    }
}

void words(Kit& k, SimpleMeshData& m, const char* s, const Vec3& c, float high, const Vec3& col, float wide, bool back, float weight) {
    const Vec3 right(back ? 1.0f : -1.0f, 0, 0), up(0, 1, 0);
    const float w = k.text(m, s, c, right, up, high, col, weight, true);
    const float h = w > wide ? high * wide / w : high;
    k.text(m, s, c, right, up, h, col, weight);
}

void table(Kit& k, float x, float z, float hx, float hz, float y, const Vec3* col) {
    k.box(k[S::Wood], x, y - .02f, z, hx, .02f, hz, kWood, nystreet::Whole);
    if (col) {
        k.flat(k[S::Plaster], x - hx - .02f, z - hz - .02f, x + hx + .02f, z + hz + .02f, y + .006f, *col);
        const float d = y - .10f;
        const Vec3 e[4] = { { x - hx - .02f, y + .004f, z - hz - .02f },
                            { x + hx + .02f, y + .004f, z - hz - .02f },
                            { x + hx + .02f, y + .004f, z + hz + .02f },
                            { x - hx - .02f, y + .004f, z + hz + .02f } };
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = e[i], b = e[(i + 1) % 4];
            cloth(k, k[S::Plaster], a, b, b - Vec3(0, d, 0), a - Vec3(0, d, 0), *col * .92f, std::max(2, (int)(length(b - a) / .22f)), .012f);
        }
        return;
    }
    for (float e : { -1.0f, 1.0f }) for (float f : { -1.0f, 1.0f })
            k.pipe(k[S::Metal], Vec3(x + e * (hx - .06f), 0, z + f * (hz - .05f)), Vec3(x + e * (hx - .16f), y - .03f, z + f * (hz - .05f)), .014f,
                   kSteel, 4);
}

void doll(Kit& k, const Vec3& foot, const Doll& d, float yaw) {
    Kit q = k.in(foot.x, foot.y, foot.z, yaw);
    SimpleMeshData& m = q[S::Plaster];
    const float h = d.high, w = h * .115f;
    if (d.skirt > 0) q.lathe(m, 0, .04f * h, 0, { { d.skirt * h, 0 }, { w * .9f, .46f * h } }, d.coat, 9);
    else for (float e : { -1.0f, 1.0f }) {
        q.pipe(m, Vec3(e * w * .55f, .03f * h, 0), Vec3(e * w * .5f, .50f * h, 0), w * .46f, d.legs, 5);
        q.box(m, e * w * .55f, .025f * h, w * .35f, w * .46f, .025f * h, w * .85f, kDark, nystreet::Whole);
    }
    q.lathe(m, 0, .46f * h, 0, { { w * 1.05f, 0 }, { w * 1.0f, .16f * h }, { w * 1.15f, .30f * h }, { w * .45f, .35f * h } }, d.coat, 8);
    q.ball(m, 0, .885f * h, 0, w * .72f, w * .80f, w * .72f, d.skin, 5, 8);
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.0f : -1.0f, a = d.arm[i];             // 0 hanging .. 3.1 straight up
        const Vec3 s(e * w * 1.15f, .775f * h, 0), hand = s + Vec3(e * std::sin(a) * .30f * h, -std::cos(a) * .30f * h, .05f * h);
        q.pipe(m, s, hand, w * .36f, d.coat * .92f, 5);
        q.ball(m, hand.x, hand.y, hand.z, w * .34f, w * .34f, w * .34f, d.skin, 3, 5);
    }
    if (d.hatKind == 1) {
        q.lathe(m, 0, .93f * h, 0, { { w * .80f, 0 }, { w * .74f, .03f * h }, { w * .15f, .14f * h }, { 0, .15f * h } }, d.hat, 8);
        q.ball(m, 0, 1.09f * h, 0, w * .24f, w * .24f, w * .24f, kWhite, 3, 5);
    } else if (d.hatKind == 2)
        q.lathe(m, 0, .945f * h, 0, { { w * 1.35f, 0 }, { w * 1.35f, .012f * h }, { w * .74f, .014f * h }, { w * .78f, .15f * h }, { 0, .152f * h } },
                d.hat, 10); // tall, with a brim
    else if (d.hatKind == 3)
        q.lathe(m, 0, .95f * h, 0, { { w * 1.7f, 0 }, { w * .75f, .02f * h }, { w * .08f, .26f * h }, { 0, .27f * h } }, d.hat, 10); // a witch's
}

void beast(Kit& k, const Vec3& foot, const Beast& b, float yaw) {
    Kit q = k.in(foot.x, foot.y, foot.z, yaw);
    const float h = b.high;
    auto limb = [&](const Vec3& a, const Vec3& c, float r) {
        if (!b.lit) { q.pipe(q[S::Plaster], a * h, c * h, r * h, b.coat, 6); return; }
        // Made of light: three wires a limb, and small lamps on them.
        const Vec3 d = normalizeSafe(c - a, Vec3(0, 1, 0)),
                   u = normalizeSafe(cross(std::fabs(d.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), d), Vec3(1, 0, 0)), v = cross(d, u);
        for (int i = 0; i < 3; ++i) {
            const float t = TWO_PI * (float)i / 3.0f;
            const Vec3 o = (u * std::cos(t) + v * std::sin(t)) * r;
            neon(q, { (a + o) * h, (c + o) * h }, .009f, kWarm);
        }
    };
    for (float e : { -1.0f, 1.0f }) {
        limb(Vec3(e * .10f, 0, .26f), Vec3(e * .08f, .52f, .24f), .032f);
        limb(Vec3(e * .10f, 0, -.26f), Vec3(e * .09f, .52f, -.25f), .036f);
    }
    limb(Vec3(0, .60f, -.34f), Vec3(0, .62f, .32f), .135f);
    limb(Vec3(0, .66f, .28f), Vec3(0, .66f + .32f * b.neck, .40f), .062f);
    limb(Vec3(0, .64f + .34f * b.neck, .34f), Vec3(0, .60f + .32f * b.neck, .60f), .055f);
    if (!b.lit) {
        q.disc(q[S::Plaster], Vec3(0, .60f, -.34f) * h, Vec3(0, 0, -1), .135f * h, b.coat * .85f, 6);
        q.disc(q[S::Plaster], Vec3(0, .62f, .32f) * h, Vec3(0, 0, 1), .135f * h, b.coat * .92f, 6);
        q.disc(q[S::Moulded], Vec3(0, .60f + .32f * b.neck, .60f) * h, Vec3(0, 0, 1), .055f * h, kDark, 6);
        q.pipe(q[S::Moulded], Vec3(0, .64f, -.35f) * h, Vec3(0, .56f, -.42f) * h, .025f * h, kWhite, 4);
    }
    const float y = .70f + .34f * b.neck;
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 r(e * .04f, y, .37f);
        if (!b.antlers) { q.pipe(q[S::Plaster], r * h, (r + Vec3(e * .03f, .09f, 0)) * h, .02f * h, b.coat, 4); continue; }
        const Vec3 m1(e * .17f, y + .17f, .33f), t1(e * .20f, y + .36f, .38f), t2(e * .30f, y + .24f, .36f), t3(e * .12f, y + .22f, .44f);
        for (const auto& s : { std::pair<Vec3, Vec3>(r, m1), { m1, t1 }, { m1, t2 }, { lerp(r, m1, .6f), t3 } }) {
            if (b.lit) neon(q, { s.first * h, s.second * h }, .008f, kWarm);
            else q.pipe(q[S::Plaster], s.first * h, s.second * h, .013f * h, kCream, 4);
        }
    }
}

void giftBox(Kit& k, const Vec3& foot, float hx, float hy, float hz, const Vec3& paper, const Vec3& ribbon, float yaw) {
    Kit q = k.in(foot.x, foot.y, foot.z, yaw);
    SimpleMeshData& m = q[S::Plaster];
    q.box(m, 0, hy, 0, hx, hy, hz, paper);
    const float e = .006f, w = .14f * std::min(hx, hz) + .01f;
    q.box(m, 0, hy + e * .5f, 0, w, hy + e * .5f, hz + e, ribbon);
    q.box(m, 0, hy + e, 0, hx + e, hy + e, w, ribbon * .94f);
    Kit up = q.in(0, 2 * hy + .02f, 0);
    for (float s : { -1.0f, 1.0f })
        up.sheet(m, Vec3(0, 1, .2f), Vec3(0, 0, -w), Vec3(s * hx * .55f, hy * .35f, -w * .8f), Vec3(s * hx * .55f, hy * .35f, w * .8f), Vec3(0, 0, w),
                 ribbon * 1.05f, true);
}

} // namespace nyseason
} // namespace pm
