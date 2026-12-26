// KingsInOut.cpp - what stands in the open: fences, beds, washing, garden chairs, the
// iron stairs on the backs of the tenements and what people keep on roofs.
#include "KingsInKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace kingsin {
namespace {
// A run along the ground as a Face: x from its start, d to the side.
Face run(House& w, float u0, float v0, float u1, float v1) {
    const Vec3 a = w.h.at(u0, 0, v0), b = w.h.at(u1, 0, v1), r = normalize(b - a);
    return { a, r, cross(kUp, r), length(b - a) };
}
}
void leafAt(Mesh& m, const Vec3& c, const Vec3& n, float r, float turn, const Vec3& col) {
    const Vec3 a = normalizeSafe(cross(n, std::fabs(n.y) > .8f ? Vec3(1, 0, 0) : kUp), Vec3(1, 0, 0)), b = cross(n, a);
    const Vec3 p = a * std::cos(turn) + b * std::sin(turn), q = b * std::cos(turn) - a * std::sin(turn);
    facing(m, n, c - p * r, c - q * (.6f * r), c + p * r, c + q * (.6f * r), col);
}

void fence(House& w, float u0, float v0, float u1, float v1, float high, Fence kind, const Vec3& col, float g0, float g1) {
    const Face f = run(w, u0, v0, u1, v1);
    const bool gate = g1 > g0 + .1f;
    const float ends[2][2] = { { 0, gate ? g0 : f.len }, { gate ? g1 : f.len, f.len } };
    for (auto& e : ends) {
        const float l = e[1] - e[0];
        if (l < .08f) continue;
        const int bays = std::max(1, (int)std::lround(l / 2.3f));
        for (int b = 0; b < bays; ++b) {
            const float x0 = e[0] + l * (float)b / (float)bays, x1 = e[0] + l * (float)(b + 1) / (float)bays;
            NyPart& q = w.h.forms.at(f.at(.5f * (x0 + x1), 0, 0));
            Mesh &o = q.of(K::Wood), &m = q.of(K::Metal);
            if (kind == Fence::Boards || kind == Fence::Pickets) {
                const bool gap = kind == Fence::Pickets;
                const int n = std::max(1, (int)std::lround((x1 - x0) / (gap ? .17f : .15f)));
                for (int i = 0; i < n; ++i) {
                    const float a = lerpf(x0, x1, (float)i / (float)n) + (gap ? .035f : .004f),
                                c = lerpf(x0, x1, (float)(i + 1) / (float)n) - (gap ? .035f : .004f);
                    const float t = high - (gap ? .0f : .05f * w.g.f()), d = .016f + .006f * (float)(i % 3);
                    const Vec3 k = col * w.g.in(.80f, 1.12f);
                    panel(o, f, a, c, .03f, t, d, k);
                    panel(o, { f.o, -f.r, -f.n, 0 }, -c, -a, .03f, t, d - .02f, k * .92f);
                    facing(o, kUp, f.at(a, t, d - .02f), f.at(c, t, d - .02f), f.at(c, t, d), f.at(a, t, d), k * 1.1f);
                    if (gap)
                        for (float s : { 1.0f, -1.0f })
                            tri(o, f.n * s, f.at(a, t, d - .01f), f.at(c, t, d - .01f), f.at(.5f * (a + c), t + .08f, d - .01f), k);
                }
                for (float y : { .32f, high - .30f }) crate(o, f, x0, x1, y, y + .08f, -.055f, -.012f, col * .75f, 0);
                crate(o, f, x0 - .045f, x0 + .045f, 0, high + .04f, -.10f, -.056f, col * .7f);
            } else if (kind == Fence::Link) {
                rod(m, f.at(x0, 0, 0), f.at(x0, high + .06f, 0), .028f, .028f, col, 6);
                rod(m, f.at(x0, high, 0), f.at(x1, high, 0), .018f, .018f, col, 5);
                const float l2 = x1 - x0;
                const int n = std::max(2, (int)std::lround((l2 + high) / .30f));
                for (int i = 1; i < n; ++i)
                    for (float s : { 1.0f, -1.0f }) {    // wires both ways, cut to the bay
                        const float c = (l2 + high) * (float)i / (float)n;    // where the wire meets the ground line
                        float a0 = c, h0 = .06f, a1 = c - high, h1 = high;
                        if (a0 > l2) {
                            h0 += a0 - l2;
                            a0 = l2;
                        }
                        if (a1 < 0) {
                            h1 += a1;
                            a1 = 0;
                        }
                        if (h1 - h0 < .05f) continue;
                        if (s < 0) {
                            a0 = l2 - a0;
                            a1 = l2 - a1;
                        }
                        const Vec3 p = f.at(x0 + a0, h0, 0), r = f.at(x0 + a1, h1, 0), t = kUp * .006f;
                        for (float z : { 1.0f, -1.0f })
                            facing(m, f.n * z, p - t + f.n * (.003f * z), r - t + f.n * (.003f * z), r + t + f.n * (.003f * z),
                                p + t + f.n * (.003f * z), col * .8f);
                    }
            } else if (kind == Fence::Iron) {
                for (float y : { .14f, high - .12f }) crate(m, f, x0, x1, y, y + .035f, -.012f, .012f, col, 0);
                const int n = std::max(1, (int)std::lround((x1 - x0) / .14f));
                for (int i = 0; i < n; ++i) {
                    const float a = lerpf(x0, x1, ((float)i + .5f) / (float)n);
                    for (float z : { 1.0f, -1.0f })
                        facing(m, f.n * z, f.at(a - .009f, .04f, .008f * z), f.at(a + .009f, .04f, .008f * z), f.at(a + .009f, high, .008f * z),
                            f.at(a - .009f, high, .008f * z), col);
                    ball(m, f.at(a, high + .03f, 0), Vec3(.02f, .05f, .02f), col * 1.3f, 2, 4);
                }
                rod(m, f.at(x0, 0, 0), f.at(x0, high + .10f, 0), .035f, .030f, col, 6);
                ball(m, f.at(x0, high + .14f, 0), Vec3(.05f, .05f, .05f), col * 1.2f, 4, 6);
            } else if (kind == Fence::Brick) {
                crate(q.of(K::Brick), f, x0, x1, 0, high, -.11f, .11f, col, kNoFoot | (b ? kNoLeft : 0) | (b + 1 < bays ? kNoRight : 0));
                crate(q.of(K::Stone), f, x0 - (b ? 0 : .03f), x1 + (b + 1 < bays ? 0 : .03f), high, high + .07f, -.15f, .15f, kLimeDark, 0);
            } else {
                Mesh& g = q.of(K::Grass);
                crate(g, f, x0, x1, 0, .93f * high, -.26f, .26f, kHedge * .8f, kNoFoot);
                for (int i = 0; i < 5; ++i)
                    ball(g, f.at(lerpf(x0, x1, ((float)i + .5f) / 5.0f), .80f * high, 0), Vec3(.36f, .24f * high, .33f), kHedge * w.g.in(.85f, 1.15f),
                        4, 7);
            }
        }
        const float t = kind == Fence::Hedge ? .26f : kind == Fence::Brick ? .11f : .045f;
        solidOn(w.s, f, e[0], e[1], 0, high, -t, t,
            kind == Fence::Brick                              ? Surface::Stone
            : kind == Fence::Hedge                            ? Surface::Foliage
            : kind == Fence::Boards || kind == Fence::Pickets ? Surface::Wood
                                                              : Surface::ThinMetal);
        // The last post.
        NyPart& q = w.h.forms.at(f.at(e[1], 0, 0));
        if (kind == Fence::Link || kind == Fence::Iron) rod(q.of(K::Metal), f.at(e[1], 0, 0), f.at(e[1], high + .06f, 0), .03f, .03f, col, 6);
        else if (kind == Fence::Boards || kind == Fence::Pickets)
            crate(q.of(K::Wood), f, e[1] - .045f, e[1] + .045f, 0, high + .04f, -.10f, -.056f, col * .7f);
    }
    if (!gate) return;
    // The gate stands open, square to the run, on the side the boards look to.
    const float wide = g1 - g0 - .04f, gh = std::min(high, 1.9f);
    const Face l = facingTo(f.at(g0 + .03f, 0, .05f), f.r);
    const float s = dot(l.r, f.n);
    NyPart& q = w.h.forms.at(l.o);
    auto X = [&](float a, float b) { return s > 0 ? std::pair<float, float>(a, b) : std::pair<float, float>(-b, -a); };
    if (kind == Fence::Link || kind == Fence::Iron) {
        Mesh& m = q.of(K::Metal);
        for (float y : { .10f, gh - .05f }) {
            const auto x = X(0, wide);
            crate(m, l, x.first, x.second, y, y + .035f, 0, .024f, col, 0);
        }
        const int n = std::max(3, (int)(wide / (kind == Fence::Iron ? .13f : .2f)));
        for (int i = 0; i <= n; ++i) {
            const float a = wide * (float)i / (float)n;
            const auto x = X(a - .010f, a + .010f);
            crate(m, l, x.first, x.second, .10f, gh, .004f, .020f, col, kNoTop | kNoFoot);
        }
    } else {
        Mesh& o = q.of(K::Wood);
        const int n = std::max(3, (int)(wide / .15f));
        for (int i = 0; i < n; ++i) {
            const auto x = X(wide * (float)i / (float)n + .005f, wide * (float)(i + 1) / (float)n - .005f);
            crate(o, l, x.first, x.second, .07f, gh - .04f, .0f, .02f,
                (kind == Fence::Brick || kind == Fence::Hedge ? kTeal * 2.0f : col) * w.g.in(.85f, 1.1f), 0);
        }
        for (float y : { .3f, gh - .35f }) {
            const auto x = X(0, wide);
            crate(o, l, x.first, x.second, y, y + .08f, .021f, .045f, col * .7f, 0);
        }
        const auto x = X(wide - .10f, wide - .06f);
        crate(q.of(K::Ironwork), l, x.first, x.second, 1.0f, 1.14f, .021f, .05f, kIron, 0);
    }
}

void line(House& w, float u0, float v0, float u1, float v1, float wide, const Vec3& col, float y) {
    const Face f = run(w, u0, v0, u1, v1);
    const float h = .5f * wide;
    facing(w.h.forms.at(f.at(.5f * f.len, 0, 0)).of(K::Plaster), kUp, f.at(0, y, -h), f.at(f.len, y, -h), f.at(f.len, y, h), f.at(0, y, h), col);
}
void courtLines(House& w, float u0, float u1, float v0, float v1, const Vec3& col, bool half) {
    // The ring hangs over v0. A key, its circle and the long arc.
    const float c = .5f * (u0 + u1), t = .06f, key = std::min(2.4f, .30f * (u1 - u0));
    line(w, u0, v0, u0, v1, t, col);
    line(w, u1, v0, u1, v1, t, col);
    line(w, u0, v0, u1, v0, t, col, .037f);
    line(w, u0, v1, u1, v1, t, col, .037f);
    auto end = [&](float v, float s) {
        const float len = std::min(5.6f, .6f * (v1 - v0));
        for (float e : { -1.0f, 1.0f }) line(w, c + e * key, v, c + e * key, v + s * len, t, col, .036f);
        line(w, c - key, v + s * len, c + key, v + s * len, t, col, .039f);
        auto arc = [&](float r, float at, float from, float to, int n) {
            for (int i = 0; i < n; ++i) {
                const float a = lerpf(from, to, (float)i / (float)n), b = lerpf(from, to, (float)(i + 1) / (float)n);
                const float ua = c + r * std::cos(a), ub = c + r * std::cos(b);
                if (std::min(ua, ub) < u0 || std::max(ua, ub) > u1) continue;
                line(w, ua, v + s * (at + r * std::sin(a)), ub, v + s * (at + r * std::sin(b)), t, col, .040f);
            }
        };
        arc(1.8f * key / 2.4f, len, 0, PI, 12);
        arc(6.3f, 1.2f, .0f, PI, 24);
    };
    end(v0, 1);
    if (!half) end(v1, -1);
}

void shrub(House& w, float u, float v, float r, float high, const Vec3& col, bool solid) {
    Mesh& g = w.h.thing(u, v).of(K::Grass);
    const size_t from = g.verts.size();
    const int n = high > 1.2f * r ? 3 : 2;
    for (int i = 0; i < n; ++i) {
        const float a = 2.4f * (float)i + u, k = i ? .72f : 1.0f;
        blob(g, w.h.at(u + (i ? .45f * r * std::sin(a) : 0), high * (.45f + .12f * (float)i), v + (i ? .45f * r * std::cos(a) : 0)),
            Vec3(r * k, 0, .1f * r), Vec3(0, .55f * high * k, 0), Vec3(-.1f * r, 0, r * k), col * w.g.in(.85f, 1.12f), 5, 8);
    }
    smooth(g, from, 0.0f);
    if (solid) w.s.solid(u - .6f * r, u + .6f * r, 0, .85f * high, v - .6f * r, v + .6f * r, Surface::Foliage);
}
void vines(House& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& leaf, const Vec3& bloom, int n) {
    // Thick at the foot, thinning upward.
    NyPart& q = w.small.at(f.at(.5f * (x0 + x1), 0, 0));
    for (int i = 0; i < n; ++i) {
        const float t = w.g.f() * w.g.f(), x = w.g.in(x0, x1), y = lerpf(y0, y1, t), r = w.g.in(.06f, .13f);
        const Vec3 c = f.at(x, y, .03f + .002f * (float)(i % 28)), nn = normalize(f.n + f.r * w.g.in(-.5f, .5f) + kUp * w.g.in(-.1f, .6f));
        leafAt(q.of(K::Grass), c, nn, r, w.g.in(0, TWO_PI), leaf * w.g.in(.7f, 1.2f));
        if (bloom.x + bloom.y + bloom.z > .05f && i % 5 == 0)
            ball(q.of(K::Plaster), c + f.n * .05f, Vec3(.035f, .035f, .035f), bloom * w.g.in(.85f, 1.1f), 3, 5);
    }
}
void tree(House& w, float u, float v, float high, float radius) {
    w.s.out.trees.push_back({ w.h.at(u, 0, v), high, radius, (int)(w.g.f() * 1000.0f) });
    w.s.solid(u - .14f, u + .14f, 0, 2.4f, v - .14f, v + .14f, Surface::Wood);
}

void bedOf(House& w, float u0, float u1, float v0, float v1, float high, Crop crop, const Vec3& timber) {
    NyPart& q = w.h.thing(.5f * (u0 + u1), .5f * (v0 + v1));
    NyPart& leaves = w.small.at(w.h.at(.5f * (u0 + u1), 0, .5f * (v0 + v1)));
    Mesh &g = leaves.of(K::Grass), &p = leaves.of(K::Plaster), &o = q.of(K::Wood);
    const float y = high > 0 ? high - .05f : .045f, t = .05f;
    if (high > 0) {
        w.s.box(o, u0, u1, 0, high, v0, v0 + t, timber);
        w.s.box(o, u0, u1, 0, high, v1 - t, v1, timber);
        w.s.box(o, u0, u0 + t, 0, high, v0 + t, v1 - t, timber * .9f);
        w.s.box(o, u1 - t, u1, 0, high, v0 + t, v1 - t, timber * .9f);
        if (high >= .25f) w.s.solid(u0, u1, 0, high, v0, v1, Surface::Dirt);
    }
    flat(w.h, q.of(K::Soil), u0 + (high > 0 ? t : 0), u1 - (high > 0 ? t : 0), v0 + (high > 0 ? t : 0), v1 - (high > 0 ? t : 0), y, true, kSoil);
    const bool alongU = u1 - u0 > v1 - v0;
    const float len = alongU ? u1 - u0 : v1 - v0, across = alongU ? v1 - v0 : u1 - u0;
    auto at = [&](float a, float b, float up) { return alongU ? w.h.at(u0 + a, y + up, v0 + b) : w.h.at(u0 + b, y + up, v0 + a); };
    struct How {
        float row, step;
    };
    static const How how[] = { { .55f, .50f }, { .48f, .46f }, { .45f, .32f }, { .60f, .55f }, { .30f, .26f }, { 1.0f, .95f }, { .26f, .22f },
        { .55f, .45f }, { .30f, .30f }, { .24f, .20f } };
    const How k = how[(int)crop];
    const int rows = std::max(1, (int)((across - .12f) / k.row)), n = std::max(1, (int)((len - .16f) / k.step));
    static const Vec3 petal[6] = { { .70f, .12f, .10f }, { .74f, .52f, .06f }, { .66f, .62f, .60f }, { .40f, .12f, .46f }, { .70f, .30f, .40f },
        { .16f, .22f, .58f } };
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < n; ++i) {
            const float a = .08f + (len - .16f) * ((float)i + .5f) / (float)n + w.g.in(-.03f, .03f),
                        b = .06f + (across - .12f) * ((float)r + .5f) / (float)rows + w.g.in(-.02f, .02f), s = w.g.in(.8f, 1.15f);
            const Vec3 c = at(a, b, 0), green = kLeaf * w.g.in(.75f, 1.1f);
            switch (crop) {
            case Crop::Tomatoes:
                beam(o, c, c + kUp * (1.15f * s), .010f, kPine);
                for (int j = 0; j < 7; ++j) {
                    const float t2 = 2.4f * (float)j, h = .16f + .14f * (float)j;
                    leafAt(
                        g, c + Vec3(std::sin(t2) * .13f, h, std::cos(t2) * .13f), normalize(Vec3(std::sin(t2), .9f, std::cos(t2))), .15f, t2, green);
                }
                for (int j = 0; j < 4; ++j) {
                    const float t2 = 2.4f * (float)j + 1;
                    ball(p, c + Vec3(std::sin(t2) * .12f, .28f + .18f * (float)j, std::cos(t2) * .12f), Vec3(.04f, .036f, .04f),
                        (i + j) % 4 ? Vec3(.62f, .06f, .03f) : Vec3(.40f, .44f, .08f), 3, 6);
                }
                break;
            case Crop::Cabbage:
            case Crop::Lettuce: {
                const float z = (crop == Crop::Cabbage ? .16f : .10f) * s;
                ball(g, c + kUp * (.7f * z), Vec3(.62f * z, .6f * z, .62f * z), green * 1.10f, 3, 6);
                for (int j = 0; j < 5; ++j) {
                    const float t2 = TWO_PI * (float)j / 5.0f + (float)i;
                    leafAt(g, c + Vec3(std::sin(t2), 0, std::cos(t2)) * (.75f * z) + kUp * (.6f * z),
                        normalize(Vec3(-std::sin(t2) * .6f, 1, -std::cos(t2) * .6f)), .7f * z, t2,
                        crop == Crop::Lettuce && r % 2 ? Vec3(.70f, .50f, .40f) : green);
                }
                break;
            }
            case Crop::Corn: {
                rod(g, c, c + kUp * (1.9f * s), .018f, .010f, green, 4);
                for (int j = 0; j < 5; ++j) {
                    const float t2 = PI * (float)(j & 1) + .5f * (float)i, h = .4f + .3f * (float)j;
                    const Vec3 d(std::sin(t2), 0, std::cos(t2)), e = cross(kUp, d) * .035f;
                    for (float z : { 1.0f, -1.0f })
                        facing(g, kUp * z, c + kUp * h - e, c + kUp * h + e, c + kUp * (h + .12f) + d * .42f + e * .4f,
                            c + kUp * (h + .12f) + d * .42f - e * .4f, green);
                }
                ball(p, c + kUp * (1.95f * s), Vec3(.03f, .12f, .03f), kMustard, 3, 5);
                break;
            }
            case Crop::Beans:    // three poles tied at the top, leaves up them
                for (int j = 0; j < 3; ++j) {
                    const float t2 = TWO_PI * (float)j / 3.0f;
                    beam(o, c + Vec3(std::sin(t2), 0, std::cos(t2)) * .2f, c + kUp * 1.8f - Vec3(std::sin(t2), 0, std::cos(t2)) * .03f, .010f, kPine);
                }
                for (int j = 0; j < 12; ++j) {
                    const float t2 = 2.4f * (float)j, h = .12f + .13f * (float)j, rr = .2f * (1 - h / 1.9f);
                    leafAt(g, c + Vec3(std::sin(t2) * rr, h, std::cos(t2) * rr), normalize(Vec3(std::sin(t2), .4f, std::cos(t2))), .09f, t2, green);
                }
                break;
            case Crop::Pumpkins:
                ball(p, c + kUp * (.13f * s), Vec3(.19f, .14f, .19f) * s, Vec3(.68f, .26f, .04f) * w.g.in(.85f, 1.1f), 5, 9);
                rod(g, c + kUp * (.25f * s), c + kUp * (.34f * s) + Vec3(.03f, 0, 0), .018f, .012f, green * .7f, 5);
                for (int j = 0; j < 6; ++j) {
                    const float t2 = 1.05f * (float)j + (float)i;
                    leafAt(g, c + Vec3(std::sin(t2) * .34f, .10f + .03f * (float)(j % 3), std::cos(t2) * .34f),
                        normalize(Vec3(.2f * std::sin(t2), 1, .2f)), .17f, t2, green);
                }
                break;
            case Crop::Flowers: {
                const Vec3 bloom = petal[(r * 2 + i / 4) % 6] * w.g.in(.9f, 1.1f);
                const float h = w.g.in(.16f, .34f);
                leafAt(g, c + kUp * (.4f * h), normalize(Vec3(.3f, 1, .2f)), .11f, (float)i, green);
                leafAt(g, c + kUp * (.55f * h), normalize(Vec3(-.3f, 1, -.2f)), .09f, (float)i + 1.5f, green);
                ball(p, c + kUp * h, Vec3(.055f, .035f, .055f), bloom, 3, 5);
                break;
            }
            case Crop::Sunflowers: {
                const float h = 1.7f * s;
                rod(g, c, c + kUp * h, .016f, .012f, green, 4);
                for (int j = 0; j < 4; ++j)
                    leafAt(g, c + kUp * (.35f + .33f * (float)j) + (alongU ? w.s.plan.r : w.s.plan.in) * (j & 1 ? .12f : -.12f),
                        normalize(Vec3(.2f, 1, .3f)), .16f, (float)j, green);
                const Vec3 nn = normalize(Vec3(-.5f, .35f, -.42f)), o2 = c + kUp * h + nn * .03f, a2 = normalize(cross(nn, kUp)), b2 = cross(nn, a2);
                for (int j = 0; j < 10; ++j) {
                    const float t0 = TWO_PI * (float)j / 10.0f, t1 = t0 + .5f;
                    for (float z : { 1.0f, -1.0f })
                        tri(p, nn * z, o2, o2 + (a2 * std::cos(t0) + b2 * std::sin(t0)) * .16f, o2 + (a2 * std::cos(t1) + b2 * std::sin(t1)) * .16f,
                            Vec3(.78f, .50f, .04f));
                }
                ball(p, o2, Vec3(.065f, .065f, .065f), Vec3(.14f, .08f, .04f), 4, 7);
                break;
            }
            case Crop::Herbs:
                for (int j = 0; j < 4; ++j)
                    leafAt(g, c + Vec3(w.g.in(-.06f, .06f), .06f + .05f * (float)j, w.g.in(-.06f, .06f)),
                        normalize(Vec3(w.g.in(-.6f, .6f), 1, w.g.in(-.6f, .6f))), .07f, (float)j, green * (r % 2 ? 1.12f : .85f));
                break;
            case Crop::Carrots:
                for (int j = 0; j < 3; ++j) {
                    const Vec3 d(w.g.in(-.08f, .08f), .2f, w.g.in(-.08f, .08f));
                    beam(g, c, c + d * s, .005f, green);
                    leafAt(g, c + d * s, normalize(d + kUp * .2f), .05f, (float)j, green);
                }
                break;
            }
        }
}

// ------------------------------------------------------------------ washing ---
void washPole(House& w, float u, float v, float high) {
    Mesh& m = w.h.form(u, v).of(K::Wood);
    const Vec3 o = w.h.at(u, 0, v);
    rod(m, o, o + kUp * high, .055f, .045f, kOldWood, 7);
    beam(m, o + kUp * (high - .12f) - w.s.plan.r * .45f, o + kUp * (high - .12f) + w.s.plan.r * .45f, .03f, kOldWood * .9f);
    w.s.solid(u - .06f, u + .06f, 0, high, v - .06f, v + .06f, Surface::Wood);
}
void washing(House& w, const Vec3& pa, const Vec3& pb, int n) {
    const Vec3 a = w.h.at(pa.x, pa.y, pa.z), b = w.h.at(pb.x, pb.y, pb.z), mid = (a + b) * .5f;
    const float len = length(b - a), sag = .035f * len;
    Mesh& m = w.h.forms.at(mid).of(K::Plaster);
    auto at = [&](float t) { return lerp(a, b, t) - kUp * (4 * sag * t * (1 - t)); };
    for (int i = 0; i < 6; ++i) beam(m, at((float)i / 6.0f), at((float)(i + 1) / 6.0f), .007f, kPaper);
    // The clothes themselves are KingsInMove's: they swing.
    if (n) w.moves(Mv::Cloth, { a, normalize(b - a), normalize(cross(kUp, b - a)), len }, sag, (float)n, w.g.f() * 100.0f);
}
void stringLights(House& w, const Vec3& pa, const Vec3& pb, float sag, int n, const Vec3& light) {
    const Vec3 a = w.h.at(pa.x, pa.y, pa.z), b = w.h.at(pb.x, pb.y, pb.z);
    NyPart& q = w.h.forms.at((a + b) * .5f);
    auto at = [&](float t) { return lerp(a, b, t) - kUp * (4 * sag * t * (1 - t)); };
    const int k = std::max(4, n / 2);
    for (int i = 0; i < k; ++i) beam(q.of(K::Enamel), at((float)i / (float)k), at((float)(i + 1) / (float)k), .006f, kBlack);
    for (int i = 0; i < n; ++i) {
        const Vec3 c = at(((float)i + .5f) / (float)n);
        rod(q.of(K::Enamel), c - kUp * .07f, c, .014f, .014f, kBlack, 4);
        ball(q.glow, c - kUp * .11f, Vec3(.034f, .046f, .034f), light * .9f, 3, 5);
    }
    w.s.out.lamps.push_back({ at(.5f) - kUp * .3f, light, 40, 8, 76, 30 });
}
void bulkhead(House& w, const Face& f, float x, float y, float power, const Vec3& light) {
    NyPart& q = w.h.forms.at(f.at(x, 0, 0));
    lathe(q.of(K::Metal), f.at(x, y + .04f, .10f), { { .16f, 0 }, { .04f, .09f }, { 0, .10f } }, kSage * .5f, 9);
    rod(q.of(K::Ironwork), f.at(x, y + .09f, 0), f.at(x, y + .09f, .10f), .015f, .015f, kIron, 5);
    ball(q.glow, f.at(x, y, .10f), Vec3(.05f, .06f, .05f), light * .9f, 4, 7);
    w.s.out.lamps.push_back({ f.at(x, y - .16f, .22f), light, power, clampf(6.0f + .06f * power, 6.0f, 14.0f), 72, 30 });
}

// ---------------------------------------------------------------- furniture ---
void picnic(House& w, float u, float v, float turn, const Vec3& wood) {
    const Face f = w.free(u, v, turn);
    Mesh& m = w.thing(f).of(K::Wood);
    for (int i = 0; i < 5; ++i)
        crate(m, f, -.95f, .95f, .72f, .755f, -.375f + .15f * (float)i, -.235f + .15f * (float)i, wood * w.g.in(.88f, 1.1f), 0);
    for (float s : { -1.0f, 1.0f }) {
        for (int i = 0; i < 2; ++i)
            crate(m, f, -.95f, .95f, .42f, .455f, s * .68f - .14f + .145f * (float)i, s * .68f - .005f + .145f * (float)i, wood * w.g.in(.88f, 1.1f),
                0);
        beam(m, f.at(s * .70f, 0, -.72f), f.at(s * .70f, .72f, -.18f), .035f, wood * .75f);
        beam(m, f.at(s * .70f, 0, .72f), f.at(s * .70f, .72f, .18f), .035f, wood * .75f);
        beam(m, f.at(s * .70f, .40f, -.78f), f.at(s * .70f, .40f, .78f), .03f, wood * .75f);
    }
    solidOn(w.s, f, -.95f, .95f, 0, .75f, -.78f, .78f);
}
void gardenChair(House& w, const Face& f, const Vec3& col) {
    // Slats, a leaning back, broad arms: the kind one does not get out of again.
    Mesh& m = w.thing(f).of(K::Wood);
    for (int i = 0; i < 4; ++i)
        block(m, f.at(0, .36f - .035f * (float)i, .22f - .13f * (float)i), f.r * .27f, kUp * .010f + f.n * .003f, f.n * .058f - kUp * .015f,
            col * (.95f + .05f * (float)(i & 1)));
    for (int i = 0; i < 5; ++i)
        block(m, f.at(-.216f + .108f * (float)i, .60f, -.36f), f.r * .048f, kUp * (.38f - .02f * (float)std::abs(i - 2)) - f.n * .13f,
            f.n * .010f + kUp * .003f, col * (.92f + .05f * (float)(i & 1)));
    for (float s : { -1.0f, 1.0f }) {
        crate(m, f, s * .345f - .065f, s * .345f + .065f, .54f, .565f, -.36f, .34f, col, 0);
        beam(m, f.at(s * .31f, 0, .27f), f.at(s * .31f, .54f, .27f), .03f, col * .9f);
        beam(m, f.at(s * .29f, .05f, -.50f), f.at(s * .29f, .34f, .26f), .03f, col * .85f);
    }
    solidOn(w.s, f, -.34f, .34f, 0, .40f, -.40f, .22f);
}
void lounger(House& w, const Face& f, const Vec3& cloth_) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    for (float s : { -.30f, .30f }) {
        rod(m, f.at(s, .32f, -.62f), f.at(s, .32f, .92f), .014f, .014f, kSteel, 5);
        rod(m, f.at(s, .32f, -.30f), f.at(s, .78f, -.80f), .014f, .014f, kSteel, 5);
        for (float d : { -.55f, .80f }) rod(m, f.at(s, 0, d), f.at(s, .32f, d), .012f, .012f, kSteel, 5);
    }
    const int n = 9;
    for (int i = 0; i < n; ++i)
        block(c, f.at(0, .335f, lerpf(-.28f, .88f, ((float)i + .5f) / (float)n)), f.r * .29f, kUp * .006f, f.n * .060f, i & 1 ? kPaper : cloth_);
    for (int i = 0; i < 5; ++i) {
        const float t = ((float)i + .5f) / 5.0f;
        block(c, f.at(0, .345f + .44f * t, -.31f - .48f * t), f.r * .29f, (f.n * .68f + kUp * .73f) * .006f, (kUp * .68f - f.n * .73f) * .060f,
            i & 1 ? kPaper : cloth_);
    }
    solidOn(w.s, f, -.30f, .30f, 0, .34f, -.62f, .90f);
}
void parasol(House& w, float u, float y, float v, float r, const Vec3& a, const Vec3& b) {
    const Vec3 o = w.h.at(u, y, v);
    NyPart& q = w.h.things.at(o);
    rod(q.of(K::Softwood), o, o + kUp * 2.45f, .022f, .022f, kPine, 6);
    lathe(q.of(K::BoardConcrete), o, { { .24f, 0 }, { .24f, .07f }, { .05f, .10f } }, kConcrete, 10);
    for (int i = 0; i < 8; ++i) {
        auto rim = [&](int k, float t, float h) {
            const float g2 = TWO_PI * (float)k / 8.0f;
            return o + Vec3(std::sin(g2) * t, h, std::cos(g2) * t);
        };
        const Vec3 p = rim(i, r, 2.12f), e = rim(i + 1, r, 2.12f), top = o + kUp * 2.50f, c = i & 1 ? b : a, out = (p + e) * .5f - o;
        tri(q.of(K::Plaster), normalize(Vec3(out.x * .25f, 1, out.z * .25f)), top, p, e, c);
        tri(q.of(K::Plaster), -kUp, top - kUp * .01f, p - kUp * .01f, e - kUp * .01f, c * .6f);
        const Vec3 lip = kUp * .16f, n = normalize(Vec3(out.x, 0, out.z));
        facing(q.of(K::Plaster), n, p - lip, e - lip, e, p, c * .92f);
        facing(q.of(K::Plaster), -n, p - lip - n * .006f, e - lip - n * .006f, e - n * .006f, p - n * .006f, c * .55f);
        beam(q.of(K::Softwood), o + kUp * 2.42f, p - kUp * .03f, .008f, kPine);
    }
}
void grill(House& w, const Face& f, bool lit) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    lathe(m, f.o + kUp * .62f, { { .04f, 0 }, { .20f, .06f }, { .28f, .18f }, { .29f, .24f }, { .27f, .24f }, { .20f, .10f }, { 0, .06f } },
        kRed * .8f, 14);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3.0f + .4f;
        const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a);
        rod(m, f.o + d * .34f, f.o + d * .16f + kUp * .68f, .012f, .012f, kSteel, 5);
    }
    for (int i = -4; i <= 4; ++i) {
        const float x = .055f * (float)i, l = std::sqrt(std::max(0.0f, .26f * .26f - x * x));
        beam(m, f.at(x, .855f, -l), f.at(x, .855f, l), .004f, kSteel);
    }
    for (int i = 0; i < 5; ++i) {
        const float a = 2.4f * (float)i;
        ball(q.of(K::Plaster), f.at(.13f * std::sin(a), .885f, .13f * std::cos(a)), Vec3(.055f, .018f, .045f), Vec3(.17f, .07f, .035f), 3, 6);
    }
    if (lit) {
        for (int i = 0; i < 7; ++i) {
            const float a = 2.4f * (float)i, r = .025f * (float)i;
            ball(q.glow, f.at(r * std::sin(a), .78f, r * std::cos(a)), Vec3(.045f, .03f, .045f), Vec3(.9f, .25f, .05f), 2, 5);
        }
        w.moves(Mv::Steam, shifted(f, 0, 0, .92f), .22f, .9f);
    }
    crate(q.of(K::Softwood), f, .32f, .62f, .74f, .765f, -.20f, .20f, kPine, 0);
    solidOn(w.s, f, -.27f, .60f, 0, .86f, -.25f, .25f, Surface::Metal);
}
void shed(House& w, const Face& f, float wide, float deep, const Vec3& wall_, const Vec3& roof_) {
    NyPart& q = w.h.forms.at(f.at(0, 0, -.5f * deep));
    Mesh &o = q.of(K::Wood), &m = q.of(K::Metal);
    const float a = .5f * wide, y = 1.95f, top = 2.55f;
    // Boards round it, one by one in tint.
    const Face side[4] = { f, { f.at(0, 0, -deep), -f.r, -f.n, 0 }, { f.at(a, 0, -.5f * deep), -f.n, f.r, 0 },
        { f.at(-a, 0, -.5f * deep), f.n, -f.r, 0 } };
    for (int i = 0; i < 4; ++i) {
        const float h = i < 2 ? a : .5f * deep;
        const int n = std::max(4, (int)std::lround(2 * h / .16f));
        for (int k = 0; k < n; ++k)
            panel(o, side[i], lerpf(-h, h, (float)k / (float)n), lerpf(-h, h, (float)(k + 1) / (float)n), 0, y, 0, wall_ * w.g.in(.85f, 1.1f));
        if (i < 2) tri(o, side[i].n, side[i].at(-h, y, 0), side[i].at(h, y, 0), side[i].at(0, top, 0), wall_ * .95f);
    }
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 n = normalize(f.r * (s * (top - y)) + kUp * a);
        facing(m, n, f.at(0, top + .04f, .14f), f.at(s * (a + .14f), y - .05f, .14f), f.at(s * (a + .14f), y - .05f, -deep - .14f),
            f.at(0, top + .04f, -deep - .14f), roof_);
        facing(m, -n, f.at(0, top + .02f, .14f), f.at(s * (a + .14f), y - .07f, .14f), f.at(s * (a + .14f), y - .07f, -deep - .14f),
            f.at(0, top + .02f, -deep - .14f), roof_ * .6f);
    }
    crate(o, f, -.42f, .42f, .04f, 1.82f, .005f, .035f, wall_ * 1.35f, 0);
    beam(o, f.at(-.38f, .20f, .045f), f.at(.38f, 1.66f, .045f), .03f, wall_ * .8f);
    for (float h : { .22f, 1.62f }) crate(o, f, -.40f, .40f, h - .05f, h + .05f, .036f, .055f, wall_ * .8f, 0);
    crate(m, f, .30f, .37f, .92f, 1.04f, .036f, .07f, kIron, 0);
    crate(m, side[2], -.28f, .28f, 1.05f, 1.55f, .004f, .02f, kGlassTint * 2.0f, 0);
    crate(o, side[2], -.33f, .33f, 1.0f, 1.05f, .004f, .05f, kWhitewash, 0);
    crate(o, side[2], -.015f, .015f, 1.05f, 1.55f, .021f, .03f, kWhitewash, 0);
    solidOn(w.s, f, -a, a, 0, y + .3f, -deep, 0);
}
void compost(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < 5; ++i) {
            crate(q.of(K::Wood), f, -.55f, .55f, .02f + .17f * (float)i, .14f + .17f * (float)i, s * .5f - .012f, s * .5f + .012f,
                kOldWood * w.g.in(.85f, 1.15f), 0);
            crate(q.of(K::Wood), f, s * .55f - .012f, s * .55f + .012f, .10f + .17f * (float)i, .19f + .17f * (float)i, -.5f, .5f,
                kOldWood * w.g.in(.85f, 1.15f), 0);
        }
    ball(q.of(K::Soil), f.at(0, .42f, 0), Vec3(.50f, .34f, .45f), kSoil * 1.4f, 5, 10);
    for (int i = 0; i < 16; ++i) {
        const float a = 2.4f * (float)i, r = .09f * std::sqrt((float)i);
        leafAt(q.of(i % 3 ? K::Grass : K::Plaster), f.at(r * std::sin(a), .78f - .5f * r * r, r * std::cos(a)),
            normalize(Vec3(std::sin(a) * .4f, 1, std::cos(a) * .4f)), .06f, a,
            i % 3   ? kLeaf * .9f
            : i % 2 ? kMustard
                    : kRust * 1.6f);
    }
    rod(q.of(K::Softwood), f.at(.2f, .6f, .1f), f.at(.42f, 1.5f, .3f), .016f, .016f, kPine, 6);
    solidOn(w.s, f, -.56f, .56f, 0, .85f, -.51f, .51f);
}
void barrow(House& w, const Face& f, const Vec3& col) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    const Vec3 a[4] = { f.at(-.28f, .52f, -.40f), f.at(.28f, .52f, -.40f), f.at(.30f, .56f, .42f), f.at(-.30f, .56f, .42f) },
               b[4] = { f.at(-.18f, .24f, -.18f), f.at(.18f, .24f, -.18f), f.at(.16f, .26f, .20f), f.at(-.16f, .26f, .20f) };
    for (int i = 0; i < 4; ++i) {
        const int k = (i + 1) % 4;
        const Vec3 n = (a[i] + a[k]) * .5f - f.at(0, .8f, 0);
        facing(m, n, b[i], b[k], a[k], a[i], col);
        facing(m, -n, b[i], b[k], a[k], a[i], col * .6f);
    }
    ball(q.of(K::Soil), f.at(0, .44f, 0), Vec3(.24f, .14f, .32f), kSoil * 1.2f, 4, 8);
    for (float s : { -.20f, .20f }) {
        rod(q.of(K::Softwood), f.at(.5f * s, .20f, .60f), f.at(1.3f * s, .58f, -.98f), .018f, .018f, kPine, 6);
        rod(m, f.at(s, .34f, -.28f), f.at(s, 0, -.34f), .012f, .012f, kIron, 5);
    }
    const Vec3 c = f.at(0, .17f, .60f);
    rod(q.of(K::Moulded), c - f.r * .04f, c + f.r * .04f, .17f, .17f, kRubber, 12);
    solidOn(w.s, f, -.28f, .28f, 0, .56f, -.45f, .70f, Surface::ThinMetal);
}
void tools(House& w, const Face& f, float x0, int n) {
    NyPart& q = w.h.things.at(f.at(x0, 0, 0));
    for (int i = 0; i < n; ++i) {
        const float x = x0 + .20f * (float)i, l = 1.35f + .1f * (float)(i % 3);
        const Vec3 a = f.at(x, .02f, .22f), b = f.at(x + .03f, l, .03f), d = normalize(b - a);
        rod(q.of(K::Softwood), a + d * .25f, b, .014f, .014f, kPine * w.g.in(.8f, 1.1f), 5);
        const Vec3 n2 = normalize(f.n + kUp * .15f);
        if (i % 3 == 0) block(q.of(K::Brushed), a + d * .14f, f.r * .10f, d * .15f, n2 * .008f, kSteel * .7f);
        else if (i % 3 == 1) {
            beam(q.of(K::Metal), a + d * .24f - f.r * .18f, a + d * .24f + f.r * .18f, .010f, kRust);
            for (int k = -3; k <= 3; ++k)
                beam(q.of(K::Metal), a + d * .24f + f.r * (.055f * (float)k), a + d * .15f + f.r * (.055f * (float)k) + n2 * .03f, .005f, kRust);
        } else
            for (int k = -1; k <= 1; ++k) {
                beam(q.of(K::Brushed), a + d * .27f + f.r * (.06f * (float)k), a + f.r * (.06f * (float)k), .008f, kSteel * .7f);
                if (!k) beam(q.of(K::Brushed), a + d * .27f - f.r * .07f, a + d * .27f + f.r * .07f, .009f, kSteel * .7f);
            }
    }
}
void steppingStones(House& w, float u0, float v0, float u1, float v1) {
    const float len = std::sqrt((u1 - u0) * (u1 - u0) + (v1 - v0) * (v1 - v0));
    const int n = std::max(2, (int)(len / .62f));
    for (int i = 0; i < n; ++i) {
        const float t = ((float)i + .5f) / (float)n, k = i & 1 ? .07f : -.07f;
        const Vec3 c = w.h.at(lerpf(u0, u1, t) + k * (v1 - v0) / len, 0, lerpf(v0, v1, t) - k * (u1 - u0) / len);
        lathe(w.h.thing(u0, v0).of(K::Granite), c, { { w.g.in(.22f, .28f), .0f }, { .24f, .055f }, { 0, .06f } }, kGranite * w.g.in(1.0f, 1.4f), 7);
    }
}
void dustbins(House& w, const Face& f, int n) {
    for (int i = 0; i < n; ++i) {
        const Vec3 c = f.at(.62f * ((float)i - .5f * (float)(n - 1)), 0, .30f);
        Mesh& m = w.thing(f).of(K::Metal);
        lathe(m, c, { { .22f, 0 }, { .26f, .60f }, { .28f, .61f }, { .28f, .64f }, { .12f, .72f }, { 0, .73f } },
            (i % 3 == 1 ? kSage : kSteel * .75f) * w.g.in(.8f, 1.05f), 12);
        for (float y : { .2f, .4f })
            lathe(m, c + kUp * y, { { .245f + .02f * y, 0 }, { .255f + .02f * y, .02f }, { .245f + .02f * y, .04f } }, kSteel * .6f, 12);
        rod(m, c + kUp * .73f - f.r * .05f, c + kUp * .73f + f.r * .05f, .012f, .012f, kSteel, 5);
    }
    solidOn(w.s, f, -.31f * (float)n, .31f * (float)n, 0, .68f, .05f, .56f, Surface::ThinMetal);
}
void hoopPost(House& w, const Face& f, bool post) {
    NyPart& q = w.h.forms.at(f.o);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const float b = post ? 1.05f : .35f;
    if (post) {
        rod(m, f.o, f.at(0, 3.0f, 0), .06f, .055f, kSteel * .8f, 8);
        for (float y : { 2.7f, 3.0f }) rod(m, f.at(0, y, 0), f.at(0, 3.45f, b), .03f, .03f, kSteel * .8f, 6);
        solidOn(w.s, f, -.07f, .07f, 0, 3.0f, -.07f, .07f, Surface::Metal);
    } else
        for (float x : { -.4f, .4f }) rod(m, f.at(x, 3.4f, 0), f.at(x, 3.4f, b), .025f, .025f, kIron, 5);
    crate(p, f, -.75f, .75f, 2.92f, 3.92f, b, b + .035f, kWhitewash, 0);
    for (float x : { -.29f, .26f }) bar(p, f, x, x + .03f, 3.08f, 3.50f, b + .035f, b + .040f, kRed, 0);
    for (float y : { 3.08f, 3.47f }) bar(p, f, -.26f, .26f, y, y + .03f, b + .035f, b + .040f, kRed, 0);
    const Vec3 c = f.at(0, 3.05f, b + .36f);
    for (int i = 0; i < 12; ++i) {
        const float a0 = TWO_PI * (float)i / 12.0f, a1 = TWO_PI * (float)(i + 1) / 12.0f, a2 = a0 + 1.0f;
        const Vec3 r0 = f.r * std::sin(a0) + f.n * std::cos(a0), r1 = f.r * std::sin(a1) + f.n * std::cos(a1),
                   r2 = f.r * std::sin(a2) + f.n * std::cos(a2);
        beam(m, c + r0 * .225f, c + r1 * .225f, .010f, Vec3(.60f, .18f, .03f));
        beam(p, c + r0 * .225f, c + r2 * .12f - kUp * .40f, .004f, kPaper);
    }
    beam(m, f.at(0, 3.05f, b + .03f), f.at(0, 3.05f, b + .14f), .03f, kRed);
}
void doorOn(House& w, const Face& f, float x, float y, const Vec3& leaf) {
    NyPart& q = w.h.forms.at(f.at(x, 0, 0));
    Mesh& m = q.of(K::Wood);
    crate(m, f, x - .50f, x + .50f, y, y + 2.12f, .0f, .05f, leaf * .7f, kNoFoot);
    bar(m, f, x - .42f, x + .42f, y + .02f, y + 2.04f, .05f, .065f, leaf, kNoFoot);
    for (int i = 0; i < 2; ++i) bar(m, f, x - .31f, x + .31f, y + .18f + .95f * (float)i, y + .98f + .95f * (float)i, .065f, .08f, leaf * 1.2f, 0);
    ball(q.of(K::Bronze), f.at(x + .35f, y + 1.02f, .10f), Vec3(.03f, .03f, .03f), kBrass, 4, 6);
}
void bikeAt(House& w, const Face& f, const Vec3& paint) { nyshop::bicycle(w.pen(f), paint); }

// ------------------------------------------------------------------- stairs ---
void stoop(House& w, const Face& f, float x, float wide, float high, const Vec3& stone) {
    const int n = (int)std::ceil(high / .19f);
    const float tread = .25f, land = 1.05f, reach = land + tread * (float)n, a = .5f * wide;
    Mesh& m = w.h.shells.at(f.at(x, 0, 0)).of(K::Stone);
    for (int i = 0; i < n; ++i) {    // block steps, each to the ground
        const float d0 = reach - tread * (float)i, t = high * (float)(i + 1) / (float)(n + 1);
        crate(m, f, x - a, x + a, 0, t, d0 - tread, d0, stone * (.94f + .06f * (float)(i & 1)), kNoFoot);
        bar(m, f, x - a - .03f, x + a + .03f, t - .035f, t - .001f, d0 - .03f, d0 + .025f, stone * 1.1f);
        solidOn(w.s, f, x - a, x + a, 0, t, d0 - tread, d0, Surface::Stone);
    }
    crate(m, f, x - a, x + a, 0, high, .0f, land, stone, kNoFoot);
    solidOn(w.s, f, x - a, x + a, 0, high, .0f, land, Surface::Stone);
    NyPart& q = w.h.forms.at(f.at(x, 0, .5f * reach));
    for (float s : { -1.0f, 1.0f }) {    // iron on both sides, a newel at the foot
        const Vec3 foot = f.at(x + s * (a - .06f), .19f, reach - .12f), head = f.at(x + s * (a - .06f), high, land),
                   wall_ = f.at(x + s * (a - .06f), high, .06f);
        for (const auto& e : { std::pair<Vec3, Vec3>(foot, head), std::pair<Vec3, Vec3>(head, wall_) }) {
            beam(q.of(K::Ironwork), e.first + kUp * .92f, e.second + kUp * .92f, .026f, kIron);
            beam(q.of(K::Ironwork), e.first + kUp * .12f, e.second + kUp * .12f, .016f, kIron);
            const int k = std::max(2, (int)(length(e.second - e.first) / .17f));
            for (int i = 0; i < k; ++i) {
                const Vec3 p = lerp(e.first, e.second, ((float)i + .5f) / (float)k);
                beam(q.of(K::Ironwork), p + kUp * .12f, p + kUp * .92f, .010f, kIron);
            }
        }
        lathe(q.of(K::Metal), f.at(x + s * (a - .06f), 0, reach - .06f),
            { { .09f, 0 }, { .09f, .2f }, { .05f, .28f }, { .045f, 1.05f }, { .09f, 1.12f }, { .09f, 1.18f }, { .05f, 1.22f }, { .07f, 1.32f },
                { 0, 1.40f } },
            kIron, 9);
        solidOn(w.s, f, x + s * a - (s > 0 ? .12f : 0), x + s * a + (s > 0 ? 0 : .12f), 0, high + .92f, 0, land, Surface::Metal);
        solidOn(w.s, f, x + s * a - (s > 0 ? .12f : 0), x + s * a + (s > 0 ? 0 : .12f), 0, .5f * high + .95f, land, reach, Surface::Metal);
    }
}
void fireStairs(House& w, const Face& f, float x0, float x1, const std::vector<float>& floors, const Vec3& iron) {
    const float lane = 1.02f, out = 2.02f, pad = 1.12f, s = x1 > x0 ? 1.0f : -1.0f;
    auto X = [&](float a, float b) { return std::pair<float, float>(std::min(a, b), std::max(a, b)); };
    auto grid = [&](float a, float b, float y, float d0, float d1) {    // a landing of flat bars one can see the ground through
        const auto x = X(a, b);
        NyPart& q = w.h.forms.at(f.at(.5f * (x.first + x.second), 0, 1));
        Mesh& m = q.of(K::Metal);
        for (float d : { d0, d1 - .05f }) crate(m, f, x.first, x.second, y - .12f, y, d, d + .05f, iron, 0);
        const int n = std::max(2, (int)((x.second - x.first) / .16f));
        for (int i = 0; i < n; ++i) {
            const float c = lerpf(x.first, x.second, ((float)i + .5f) / (float)n);
            crate(m, f, c - .042f, c + .042f, y - .03f, y - .001f, d0 + .05f, d1 - .05f, iron * (i & 1 ? 1.0f : 1.2f), kNoEnds);
        }
        solidOn(w.s, f, x.first, x.second, y - .12f, y, d0, d1, Surface::Metal);
    };
    float from = 0;
    for (size_t k = 0; k < floors.size(); ++k) {
        const float to = floors[k];
        const int n = (int)std::ceil((to - from) / .195f);
        const float tread = std::fabs(x1 - x0) / (float)n;
        Mesh& m = w.h.forms.at(f.at(.5f * (x0 + x1), 0, 1)).of(K::Metal);
        for (int i = 0; i < n; ++i) {
            const auto x = X(x0 + s * tread * (float)i, x0 + s * tread * (float)(i + 1));
            const float y = lerpf(from, to, (float)(i + 1) / (float)n);
            if (i + 1 < n) crate(m, f, x.first, x.second + .02f, y - .035f, y, lane + .06f, out, iron * 1.15f, 0);
            solidOn(w.s, f, x.first, x.second, std::max(0.0f, y - .22f), y, lane + .04f, out, Surface::Metal);
        }
        for (float d : { lane + .05f, out }) {
            const Vec3 a = f.at(x0, from + .02f, d), b = f.at(x1, to - .06f, d);
            for (float h : { 0.0f, .92f }) beam(m, a + kUp * h, b + kUp * h, h > 0 ? .022f : .04f, iron);
            for (int i = 0; i <= 4; ++i) beam(m, lerp(a, b, .25f * (float)i), lerp(a, b, .25f * (float)i) + kUp * .92f, .016f, iron);
        }
        // Something to hold on to, and to stop at, along the outer edge.
        for (int i = 0; i < 4; ++i) {
            const auto x = X(lerpf(x0, x1, .25f * (float)i), lerpf(x0, x1, .25f * (float)(i + 1)));
            const float y = lerpf(from, to, .25f * (float)i);
            solidOn(w.s, f, x.first, x.second, y + .2f, y + 1.15f + .25f * (to - from), out, out + .07f, Surface::Metal);
        }
        grid(x0 - s * pad, x1 + s * pad, to, .03f, lane);
        grid(x1, x1 + s * pad, to, lane, out);
        const bool more = k + 1 < floors.size();
        if (more) grid(x0 - s * pad, x0, to, lane, out);
        auto guard = [&](float a, float b, float d) { railing(w.h, f.at(a, to, d), f.at(b, to, d), 1.0f, Rail::Iron); };
        guard(x1, x1 + s * pad, out);
        railing(w.h, f.at(x1 + s * pad, to, .05f), f.at(x1 + s * pad, to, out), 1.0f, Rail::Iron);
        if (more) {
            guard(x0 - s * pad, x0, out);
            railing(w.h, f.at(x0 - s * pad, to, .05f), f.at(x0 - s * pad, to, out), 1.0f, Rail::Iron);
            guard(x0 + s * .05f, x1 - s * .05f, lane);
        } else {
            guard(x0 - s * pad, x1 - s * .05f, lane);
        }
        for (float x : { x0 - s * (pad - .1f), .5f * (x0 + x1), x1 + s * (pad - .1f) })
            beam(m, f.at(x, to - .12f, lane), f.at(x, to - .95f, .03f), .025f, iron);
        from = to;
    }
}

// -------------------------------------------------------------------- roofs ---
void pigeonLoft(House& w, const Face& f, float wide) {
    // A hut on legs: boards at the back, a wire front, nest boxes seen through it, a
    // landing board, straw. Its birds are KingsInMove's.
    NyPart& q = w.h.forms.at(f.o);
    Mesh &o = q.of(K::Wood), &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const float a = .5f * wide, d = 1.5f, y0 = .45f, y1 = 2.05f;
    for (float x : { -a + .06f, a - .06f })
        for (float e : { -.06f, -d + .06f }) beam(o, f.at(x, 0, e), f.at(x, y1, e), .05f, kOldWood);
    crate(o, f, -a, a, y0 - .06f, y0, -d, 0, kOldWood, 0);
    const Face back{ f.at(0, 0, -d), f.r * -1.0f, f.n * -1.0f, 0 };
    for (int i = 0; i < 10; ++i) {
        const float b0 = lerpf(-a, a, .1f * (float)i), b1 = lerpf(-a, a, .1f * (float)(i + 1));
        panel(o, back, b0, b1, y0, y1, .005f, kTeal * w.g.in(1.8f, 2.4f));
        panel(o, f, b0, b1, y0, y1, -d + .02f, kWhitewash * w.g.in(.8f, .95f));
    }
    for (float s : { -1.0f, 1.0f }) {
        const Face e = facingTo(f.at(s * a, 0, -.5f * d), f.r * s);
        for (int i = 0; i < 6; ++i)
            crate(o, e, -.5f * d + .25f * (float)i, -.5f * d + .25f * (float)(i + 1), y0, y1, -.02f, 0, kTeal * w.g.in(1.8f, 2.4f), kNoFoot);
    }
    facing(m, normalize(kUp + f.n * .2f), f.at(-a - .15f, y1 + .06f, .30f), f.at(a + .15f, y1 + .06f, .30f), f.at(a + .15f, y1 + .36f, -d - .15f),
        f.at(-a - .15f, y1 + .36f, -d - .15f), kSteel * .55f);
    facing(m, normalize(-kUp - f.n * .2f), f.at(-a - .15f, y1 + .04f, .30f), f.at(a + .15f, y1 + .04f, .30f), f.at(a + .15f, y1 + .34f, -d - .15f),
        f.at(-a - .15f, y1 + .34f, -d - .15f), kSteel * .3f);
    const int n = (int)(wide / .42f);
    for (int k = 0; k < 3; ++k) {
        crate(o, f, -a + .03f, a - .03f, y0 + .08f + .5f * (float)k, y0 + .10f + .5f * (float)k, -d + .03f, -d + .45f, kPine, 0);
        for (int i = 0; i <= n; ++i) {
            const float x = lerpf(-a + .04f, a - .04f, (float)i / (float)n);
            crate(o, f, x - .01f, x + .01f, y0 + .10f + .5f * (float)k, y0 + .56f + .5f * (float)k, -d + .03f, -d + .43f, kPine * .9f, 0);
        }
        for (int i = 0; i < n; ++i) {
            const Vec3 c = f.at(lerpf(-a + .04f, a - .04f, ((float)i + .5f) / (float)n), y0 + .13f + .5f * (float)k, -d + .25f);
            ball(p, c, Vec3(.13f, .035f, .13f), kMustard * .9f, 3, 7);
            if ((i * 5 + k * 3) % 4 == 1) continue;    // out
            const Vec3 b = i * 7 % 3 ? Vec3(.32f, .34f, .38f) : (i + k) % 2 ? kWhitewash : Vec3(.30f, .17f, .10f);
            ball(p, c + kUp * .09f, Vec3(.075f, .07f, .11f), b, 4, 7);
            ball(p, c + kUp * .19f + f.n * .08f, Vec3(.034f, .036f, .036f), b * .8f, 3, 6);
            beam(p, c + kUp * .18f + f.n * .11f, c + kUp * .175f + f.n * .14f, .006f, kMustard);
        }
    }
    for (int i = 0; i <= (int)(wide / .11f); ++i) {
        const float x = lerpf(-a + .05f, a - .05f, (float)i / std::floor(wide / .11f));
        for (float z : { 1.0f, -1.0f })
            facing(m, f.n * z, f.at(x - .004f, y0, .003f * z), f.at(x + .004f, y0, .003f * z), f.at(x + .004f, y1, .003f * z),
                f.at(x - .004f, y1, .003f * z), kSteel);
    }
    for (float y : { y0 + .5f, y0 + 1.05f }) crate(o, f, -a + .006f, a - .006f, y, y + .05f, -.02f, .02f, kOldWood, 0);
    crate(o, f, -a, a, y0 - .02f, y0 + .02f, .02f, .34f, kPine, 0);
    solidOn(w.s, f, -a, a, 0, y1 + .2f, -d, 0);
}
void waterTank(House& w, float u, float y, float v, float r, float high) {
    const Vec3 o = w.h.at(u, y, v);
    NyPart& q = w.s.fine.at(o);
    Mesh &m = q.of(K::Metal), &t = q.of(K::Wood);
    const float leg = 2.5f;
    for (int i = 0; i < 4; ++i) {
        const Vec3 d(i & 1 ? .72f * r : -.72f * r, 0, i & 2 ? .72f * r : -.72f * r), e(i & 1 ? .72f * r : -.72f * r, 0, i & 2 ? -.72f * r : .72f * r);
        beam(m, o + d, o + d + kUp * leg, .08f, kIron * 1.6f);
        beam(m, o + d, o + e + kUp * (.9f * leg), .025f, kIron * 1.6f);
    }
    lathe(t, o + kUp * leg, { { .3f, 0 }, { r, .02f }, { .97f * r, high } }, kOldWood, 18);
    for (int i = 0; i < 6; ++i)
        lathe(m, o + kUp * (leg + high * (.08f + .16f * (float)i)), { { r + .015f, 0 }, { r + .015f, .04f } }, kIron * 1.5f, 18);
    lathe(m, o + kUp * (leg + high), { { r + .12f, 0 }, { .3f, .8f }, { 0, .95f } }, kSteel * .5f, 18);
    rod(m, o, o + kUp * leg, .09f, .09f, kSteel * .6f, 8);
    w.s.solid(u - .8f * r, u + .8f * r, y, y + leg + high, v - .8f * r, v + .8f * r, Surface::Wood);
}
}}    // namespace pm::kingsin
