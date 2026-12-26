// The square in December: the great tree and what is lit on it, the ice below it with its
// boards and its hut, the wooden stalls, the fir seller's lot, the singers' steps, and the
// two lamps of other holidays that stand beside the tree.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {

// ---- the great tree --------------------------------------------------------------------
// It is brought in whole, held by four stays, and hung by people on a scaffold: that is
// why the lights run in rings a man's reach apart and not in a spiral. size.y: its height.
constexpr float kSkirt = .30f;                                  // its widest, a share of its height
float treeWide(float high, float v) { return high * kSkirt * (1.0f - std::pow(v, 1.15f)) + .10f; }

void greatTree(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.y;
    SimpleMeshData &m = k[S::Plaster], &w = k[S::Wood];
    const float foot = 1.5f;
    k.pipe(w, Vec3(0, .1f, 0), Vec3(0, foot + 1.2f, 0), .30f, kBark, 9);
    // Boughs in whorls: each is a drooping leaf-shaped plate with a ragged edge and a paler tip.
    const int tiers = std::max(12, (int)(h * 1.15f));
    for (int t = 0; t < tiers; ++t) {
        const float v = (float)t / (float)tiers, y = foot + (h - foot) * v, r = treeWide(h - foot, v);
        const int n = std::max(6, (int)(15.0f * std::sqrt(r / treeWide(h - foot, 0))) + 4);
        const float turn = pick(rng, 0, 1), rise = (h - foot) / (float)tiers;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * ((float)i + turn + pick(rng, -.2f, .2f)) / (float)n, len = r * pick(rng, .84f, 1.08f),
                        half = PI * r / (float)n * 1.35f + .05f;
            const Vec3 d(std::sin(a), 0, std::cos(a)), s(std::cos(a), 0, -std::sin(a));
            const Vec3 root(0, y + rise * 1.7f, 0), mid_ = d * (len * .58f) + s * 0.0f + Vec3(0, y + rise * .55f, 0),
                                                    tip = d * len + Vec3(0, y - rise * pick(rng, .1f, .5f), 0);
            const Vec3 g = lerp(kFir, kFirTip, rnd(rng) * .8f), out = d + Vec3(0, .9f, 0);
            const Vec3 l = mid_ - s * half - Vec3(0, rise * .45f, 0), q = mid_ + s * half - Vec3(0, rise * .45f, 0);
            k.tri(m, out, root + s * .05f, mid_, l, g * .80f); k.tri(m, out, root - s * .05f, q, mid_, g * .80f);
            k.tri(m, out - s, l, mid_, tip, g * 1.12f); k.tri(m, out + s, mid_, q, tip, g * 1.25f);
            k.tri(m, Vec3(0, -1, 0), l, q, tip, g * .38f);
            // Two side sprays, so that the edge is not a row of triangles.
            for (float e : { -1.0f, 1.0f }) {
                const Vec3 b = mid_ + s * (e * half * .6f), c = b + d * (len * .26f) + s * (e * half * .55f) - Vec3(0, rise * .5f, 0);
                k.tri(m, out, b, c, mid_ + d * (len * .18f), g * 1.35f);
            }
        }
        k.disc(m, Vec3(0, y + rise * .30f, 0), Vec3(0, -1, 0), r * .62f, kFir * .28f, 9);
    }
    // Balls the size of a head.
    const int balls = (int)(h * 7.0f);
    for (int i = 0; i < balls; ++i) {
        const float v = 1.0f - std::sqrt(1.0f - ((float)i + .5f) / (float)balls), a = 2.39996f * (float)i, r = treeWide(h - foot, v) * .99f;
        static const Vec3 paint[4] = { kRibbon, kGold, kSilver, { .06f, .14f, .38f } };
        const float s = pick(rng, .13f, .23f);
        k.ball(k[S::Metal], r * std::sin(a), foot + (h - foot) * v * .985f - s * .5f, r * std::cos(a), s, s, s, paint[(i * 7) % 4], 5, 8);
    }
    // The stand: a square planter of timber, a low fence, parcels round it, four stays.
    k.box(w, 0, .45f, 0, 1.35f, .45f, 1.35f, kWood * .8f);
    k.flat(m, -1.3f, -1.3f, 1.3f, 1.3f, .905f, kSnow * .9f);
    for (float e : { -1.0f, 1.0f }) {
        garland(k, { { -1.38f, .86f, e * 1.42f }, { 1.38f, .86f, e * 1.42f } }, .10f, rng, 0, .8f);
        garland(k, { { e * 1.42f, .86f, -1.38f }, { e * 1.42f, .86f, 1.38f } }, .10f, rng, 0, .8f);
    }
    const float f = treeWide(h - foot, 0) * .80f;
    for (int i = 0; i < 4; ++i) {
        const Vec3 d = circle(PI * (.25f + .5f * (float)i), 1);
        k.pipe(k[S::Brushed], d * f + Vec3(0, .05f, 0), Vec3(0, foot + (h - foot) * .42f, 0), .012f, kSteel, 4);
        k.box(k[S::Stone], d.x * f, .15f, d.z * f, .22f, .15f, .22f, Vec3(.40f, .39f, .37f));
        k.solid(d.x * f, .15f, d.z * f, .22f, .15f, .22f, Surface::Stone);
    }
    for (int i = 0; i < 14; ++i) {
        const float a = TWO_PI * (float)i / 14.0f + pick(rng, -.1f, .1f); const Vec3 c = circle(a, pick(rng, 1.95f, 2.5f));
        giftBox(k, c, pick(rng, .16f, .36f), pick(rng, .12f, .34f), pick(rng, .16f, .34f), kSix[dice(rng, 6)] * pick(rng, .8f, 1.2f),
                i & 1 ? kGold : kWhite, a);
    }
    k.solid(0, .45f, 0, 1.45f, .45f, 1.45f, Surface::Wood);
    k.solid(0, foot + .6f, 0, .3f, 1.0f, .3f, Surface::Wood);
}
void greatLights(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.y, foot = 1.5f, body = h - foot;
    // Rings, each hanging in shallow swags from bough to bough.
    const int rings = std::max(10, (int)(h * .95f));
    for (int r = 0; r < rings; ++r) {
        const float v = ((float)r + .35f) / (float)rings * .97f, w = treeWide(body, v) * 1.03f;
        const int n = std::max(5, (int)(TWO_PI * w / .36f));
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * ((float)i + .37f * (float)(r % 3)) / (float)n;
            bulb(k, Vec3(w * std::sin(a), foot + body * v + .10f - .16f * std::fabs(std::sin(3.5f * a)), w * std::cos(a)), .055f,
                 (r + i) % 9 == 0 ? partyBulb(i) : (i % 4 == 1 ? kGoldLight : kWarm));
        }
    }
    // The star on it has a body, so it is a star from every side.
    const Vec3 c(0, h + .70f, 0);
    for (int i = 0; i < 10; ++i) {
        const float a = TWO_PI * (float)i / 10.0f; Kit q = k.in(0, 0, 0, .628f * (float)(i & 1));
        const Vec3 d(std::sin(a), std::cos(a), 0), s(std::cos(a), -std::sin(a), 0);
        for (float e : { -1.0f, 1.0f }) {
            q.tri(q.glow(), Vec3(0, 0, e), c + s * .17f, c + d * .98f, c + Vec3(0, 0, e * .20f), kGoldLight * 1.1f);
            q.tri(q.glow(), Vec3(0, 0, e), c - s * .17f, c + d * .98f, c + Vec3(0, 0, e * .20f), kWarm);
        }
    }
    k.pipe(k[S::GoldLeaf], Vec3(0, h - .3f, 0), c, .05f, kGold, 6);
    const float f = treeWide(body, 0) + 1.0f;
    for (int i = 0; i < 4; ++i) { const Vec3 d = circle(PI * .5f * (float)i, f); k.lamp(d.x, 3.2f, d.z, Vec3(1, .74f, .40f), 5.5f, 17); }
    k.lamp(0, h * .75f, treeWide(body, .7f) + 1.0f, Vec3(1, .78f, .45f), 5, 22);
    (void)rng;
}

// ---- the ice ---------------------------------------------------------------------------
// size.x and size.z: half the ice. Its corners are cut, the boards stand round it with a
// gap at -x for people to come in by; NySeasonsLife walks skaters inside kRinkEdge of it.
void rink(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float hx = p.size.x, hz = p.size.z, cut = std::min(3.0f, .38f * std::min(hx, hz));
    std::vector<Vec3> rim;
    for (int q = 0; q < 4; ++q) {
        const float sx = q == 0 || q == 3 ? 1.0f : -1.0f, sz = q < 2 ? 1.0f : -1.0f; const Vec3 c(sx * (hx - cut), 0, sz * (hz - cut));
        for (int i = 0; i <= 4; ++i) {
            const float a = HALF_PI * ((float)q + (float)i / 4.0f);
            rim.push_back(c + Vec3(cut * std::cos(a), 0, cut * std::sin(a)));
        }
    }
    const size_t n = rim.size();
    const float y = .07f;
    SimpleMeshData& ice = k[S::Metal];
    // The sheet, in strips as the machine leaves them, a shade apart.
    const int strips = std::max(6, (int)(hz * 2.0f / 1.6f));
    auto wide = [&](float z) {
        const float o = std::fabs(z) - (hz - cut);
        return o <= 0 ? hx : hx - cut + std::sqrt(std::max(0.0f, cut * cut - o * o));
    };
    for (int i = 0; i < strips; ++i) {
        const float z0 = -hz + 2 * hz * (float)i / (float)strips, z1 = -hz + 2 * hz * (float)(i + 1) / (float)strips, a = wide(z0) - .02f,
                    b = wide(z1) - .02f;
        k.sheet(ice, Vec3(0, 1, 0), Vec3(-a, y, z0), Vec3(a, y, z0), Vec3(b, y, z1), Vec3(-b, y, z1), Vec3(.62f, .71f, .78f) * (i & 1 ? 1.0f : .95f));
    }
    for (int i = 0; i < 90; ++i) {                              // what blades have written on it
        const float a = pick(rng, 0, 6.28f), r = pick(rng, .35f, .92f), len = pick(rng, .08f, .22f); Vec3 was;
        for (int j = 0; j <= 4; ++j) {
            const float b = a + len * (float)j, q = r + .03f * std::sin(5.0f * b + (float)i);
            const Vec3 c(hx * .93f * q * std::sin(b), y + .004f, hz * .93f * q * std::cos(b));
            if (j) {
                const Vec3 s = normalizeSafe(cross(Vec3(0, 1, 0), c - was), Vec3(1, 0, 0)) * .010f;
                k.sheet(k[S::Plaster], Vec3(0, 1, 0), was - s, was + s, c + s, c - s, kSnow * .92f);
            }
            was = c;
        }
    }
    // Boards: white with a blue foot, a rail, lamps on every other post and fir rope between.
    for (size_t i = 0; i < n; ++i) {
        const Vec3 a = rim[i], b = rim[(i + 1) % n]; const float len = length(b - a);
        const int parts = std::max(1, (int)std::lround(len / 1.6f));
        for (int j = 0; j < parts; ++j) {
            const Vec3 s = lerp(a, b, (float)j / (float)parts), e = lerp(a, b, (float)(j + 1) / (float)parts), c = mid(s, e);
            if (c.x < -hx + .1f && std::fabs(c.z) < 1.1f) continue;                 // the way in
            const Vec3 out = normalizeSafe(Vec3(c.x / hx, 0, c.z / hz), Vec3(1, 0, 0)) * .05f, up(0, .92f, 0);
            for (float f : { -1.0f, 1.0f }) {
                k.sheet(k[S::Plaster], out * f, s + out * f + Vec3(0, .16f, 0), e + out * f + Vec3(0, .16f, 0), e + out * f + up, s + out * f + up,
                        kWhite);
                k.sheet(k[S::Plaster], out * f, s + out * f, e + out * f, e + out * f + Vec3(0, .16f, 0), s + out * f + Vec3(0, .16f, 0),
                        Vec3(.05f, .16f, .34f));
            }
            k.pipe(k[S::Wood], s + up + Vec3(0, .03f, 0), e + up + Vec3(0, .03f, 0), .06f, kWood, 6);
            k.pipe(k[S::Brushed], s, s + Vec3(0, 1.0f, 0), .045f, kSteel, 6);
            k.solid(c.x, .5f, c.z, std::max(.08f, .5f * std::fabs(e.x - s.x)), .5f, std::max(.08f, .5f * std::fabs(e.z - s.z)), Surface::Wood);
            if (((int)i + j) % 2 == 0) garland(k, hanging(s + up + out * 1.6f, e + up + out * 1.6f, .20f, 5), .06f, rng, 0, .5f);
        }
    }
    // Masts at the corners and strings of lamps between them, over the ice.
    const Vec3 mast[4] = { { hx + .7f, 0, hz + .7f }, { -hx - .7f, 0, hz + .7f }, { -hx - .7f, 0, -hz - .7f }, { hx + .7f, 0, -hz - .7f } };
    const float top = 5.6f;
    for (int i = 0; i < 4; ++i) {
        k.pipe(k[S::Ironwork], mast[i], mast[i] + Vec3(0, top, 0), .06f, kIron, 8);
        k.box(k[S::Stone], mast[i].x, .18f, mast[i].z, .28f, .18f, .28f, Vec3(.4f, .39f, .37f));
        k.solid(mast[i].x, .6f, mast[i].z, .15f, .6f, .15f);
        k.ball(k.glow(), mast[i].x, top + .16f, mast[i].z, .15f, .15f, .15f, kWarm, 5, 8);
        k.lamp(mast[i].x * .8f, top - .4f, mast[i].z * .8f, Vec3(1, .82f, .58f), 4, 15);
        const Vec3 a = mast[i] + Vec3(0, top, 0), b = mast[(i + 1) % 4] + Vec3(0, top, 0);
        const std::vector<Vec3> l = hanging(a, b, 1.0f, 12); wire(k, l, .008f, kDark); bulbs(k, l, .42f, .05f, 0);
        if (i < 2) {
            const std::vector<Vec3> d = hanging(a, mast[i + 2] + Vec3(0, top, 0), 1.3f, 14);
            wire(k, d, .008f, kDark);
            bulbs(k, d, .55f, .05f, i ? 2 : 0);
        }
    }
}
void skateHut(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // 4.4 by 2.4, its hatch towards the ice. Skates by the pair on pegs, a bench to change on.
    SimpleMeshData& w = k[S::Wood];
    const Vec3 log(.34f, .20f, .10f);
    for (int i = 0; i < 9; ++i) {
        const float y = .14f + .27f * (float)i; const Vec3 c = log * (i & 1 ? 1.0f : .88f);
        k.box(w, 0, y, -1.1f, 2.2f, .13f, .08f, c); for (float e : { -2.12f, 2.12f }) k.box(w, e, y, 0, .08f, .13f, 1.1f, c);
        if (i < 3 || i > 7) k.box(w, 0, y, 1.1f, 2.2f, .13f, .08f, c);
        else
            for (float e : { -1.95f, 1.95f }) k.box(w, e, y, 1.1f, .25f, .13f, .08f, c);
    }
    k.box(w, 0, .98f, 1.22f, 1.75f, .03f, .24f, kWood, nystreet::Whole);
    for (float e : { -1.0f, 1.0f }) {
        k.sheet(k[S::Stone], Vec3(0, 1, e), Vec3(-2.5f, 2.40f, e * 1.75f), Vec3(2.5f, 2.40f, e * 1.75f), Vec3(2.5f, 3.35f, 0), Vec3(-2.5f, 3.35f, 0),
                Vec3(.35f, .36f, .38f), true);
        lie(k, k[S::Plaster],
            { -2.5f, 2.5f, e > 0 ? .9f : -1.8f, e > 0 ? 1.8f : -.9f, e > 0 ? 2.42f : 2.42f, .30f, e > 0 ? .05f : .95f, .5f, .3f, 3, kSnow, 0 }, rng);
        k.tri(w, Vec3(e, 0, 0), Vec3(e * 2.2f, 2.45f, 1.15f), Vec3(e * 2.2f, 2.45f, -1.15f), Vec3(e * 2.2f, 3.3f, 0), log);
    }
    k.box(k[S::Plaster], 0, 2.02f, -1.0f, 2.0f, .4f, .01f, Vec3(.62f, .45f, .26f), nystreet::Front);
    for (int r = 0; r < 2; ++r) for (int i = 0; i < 9; ++i) for (float e : { -.05f, .05f }) {                  // boots with blades
        const float x = -1.6f + .4f * (float)i + e, y = 1.32f + .52f * (float)r; const Vec3 c = r ? kWhite : kDark;
        k.box(k[S::Plaster], x, y + .09f, -.93f, .035f, .09f, .045f, c, nystreet::Whole);
        k.box(k[S::Plaster], x, y + .02f, -.88f, .035f, .035f, .10f, c, nystreet::Whole);
        k.box(k[S::Metal], x, y - .035f, -.88f, .004f, .018f, .12f, kSilver, nystreet::Whole);
    }
    k.box(k[S::Plaster], 0, 2.68f, 1.80f, 1.25f, .24f, .04f, Vec3(.05f, .14f, .30f), nystreet::Whole);
    words(k, k.glow(), "SKATES", Vec3(0, 2.68f, 1.846f), .28f, kWarm, 2.2f);
    garland(k, hanging(Vec3(-2.4f, 2.42f, 1.80f), Vec3(2.4f, 2.42f, 1.80f), .18f, 9), .08f, rng, 2, .5f);
    k.box(k[S::Moulded], 1.45f, 1.45f, 1.02f, .30f, .36f, .012f, kDark, nystreet::Whole);
    words(k, k[S::Moulded], "PAIR 6", Vec3(1.45f, 1.58f, 1.036f), .09f, kWhite, .5f);
    words(k, k[S::Moulded], "COCOA 3", Vec3(1.45f, 1.36f, 1.036f), .09f, kWhite, .5f);
    k.ball(k.glow(), 0, 2.05f, .4f, .10f, .10f, .10f, kWarm, 4, 7); k.lamp(0, 2.1f, 1.7f, Vec3(1, .75f, .45f), 2.6f, 9);
    k.box(w, -1.2f, .43f, 2.3f, .95f, .03f, .18f, kWood, nystreet::Whole);
    for (float e : { -1.95f, -.45f }) k.box(w, e, .20f, 2.3f, .05f, .20f, .15f, kWood * .7f);
    k.solid(0, 1.25f, 0, 2.2f, 1.25f, 1.18f, Surface::Wood); k.solid(-1.2f, .23f, 2.3f, .95f, .23f, .18f, Surface::Wood);
    (void)p;
}

// ---- wooden stalls ---------------------------------------------------------------------
void goods(Kit& k, int what, uint32_t& rng) {
    SimpleMeshData& m = k[S::Plaster];
    const float y = .97f;
    auto each = [&](float every, float z, auto&& f) { for (float x = -1.02f; x < 1.05f; x += every) f(x, z); };
    switch (what) {
    case 0:
        for (float z : { .55f, .75f })
            each(.15f, z, [&](float x, float zz) {
                k.ball(k[S::Metal], x, y + .055f, zz, .055f, .055f, .055f, kSix[dice(rng, 6)], 5, 8);
            }); // glass balls, and stars above
        for (int i = 0; i < 9; ++i)
            star(k, k.glow(), Vec3(-1.0f + .25f * (float)i, 1.95f - .10f * (float)(i % 3), .55f), .09f, .4f, 5, .015f,
                 i & 1 ? kGoldLight : kRedLight);
        break;
    case 1:
        each(.21f, .60f, [&](float x, float z) {
            const Vec3 c = kSix[dice(rng, 6)];
            for (int j = 0; j < 4; ++j) k.box(m, x, y + .02f + .035f * (float)j, z, .085f, .016f, .11f, j & 1 ? c : c * 1.5f, nystreet::Whole);
        }); // knitted things
        each(.24f, .62f, [&](float x, float z) {
            const Vec3 c = kSix[dice(rng, 6)];
            k.sheet(m, Vec3(0, 0, 1), Vec3(x - .07f, 2.0f, z), Vec3(x + .07f, 2.0f, z), Vec3(x + .06f, 1.42f, z), Vec3(x - .06f, 1.42f, z), c, true);
            for (int s = 0; s < 3; ++s) k.box(m, x, 1.50f + .07f * (float)s, z, .068f, .014f, .005f, kWhite, nystreet::Whole);
        });
        break;
    case 2:
        each(.16f, .70f, [&](float x, float z) {
            k.lathe(m, x, y, z, { { .040f, 0 }, { .052f, .10f }, { .044f, .10f }, { 0, .09f } }, dice(rng, 2) ? kRibbon : kWhite, 9);
        }); // a punch pot and mugs
        for (float x : { -.55f, .45f }) {
            k.lathe(k[S::Metal], x, y, .42f, { { .16f, 0 }, { .20f, .10f }, { .20f, .30f }, { .22f, .32f }, { .05f, .36f }, { 0, .36f } },
                    Vec3(.45f, .22f, .10f), 14);
        }
        break;
    case 3:
        each(.105f, .68f, [&](float x, float z) {
            const float hh = pick(rng, .10f, .26f);
            k.lathe(m, x, y, z, { { .035f, 0 }, { .035f, hh }, { 0, hh } }, kSix[dice(rng, 6)], 8);
            bulb(k, Vec3(x, y + hh + .025f, z), .014f, kFlame);
        });
        break; // candles
    case 4:
        each(.30f, .62f, [&](float x, float z) {
            k.box(k[S::Wood], x, y + .05f, z, .13f, .05f, .16f, kWood, nystreet::Sides);
            for (int j = 0; j < 9; ++j)
                k.ball(m, x + pick(rng, -.10f, .10f), y + .10f, z + pick(rng, -.12f, .12f), .035f, .03f, .035f,
                       dice(rng, 2) ? Vec3(.30f, .14f, .05f) : Vec3(.52f, .34f, .13f), 3, 6);
        }); // nuts and gingerbread
        each(.27f, .58f, [&](float x, float z) {
            star(k, m, Vec3(x, 1.80f, z), .105f, .75f, 6, .012f, Vec3(.40f, .18f, .06f));
            k.ball(m, x, 1.80f, z + .012f, .030f, .030f, .008f, kWhite, 3, 6);
        });
        break;
    case 5:
        each(.26f, .62f, [&](float x, float z) {
            Doll d;
            d.high = .24f;
            d.coat = kSix[dice(rng, 6)];
            d.hat = kSix[dice(rng, 6)];
            d.skirt = dice(rng, 2) ? .2f : 0.0f;
            doll(k, Vec3(x, y, z), d);
        });
        each(.34f, .50f, [&](float x, float z) {
            Beast b;
            b.high = .17f;
            b.coat = kWood * 1.2f;
            b.antlers = dice(rng, 2) == 0;
            beast(k, Vec3(x, 1.68f, z), b, HALF_PI);
        });
        k.box(k[S::Wood], 0, 1.665f, .50f, 1.1f, .012f, .08f, kWood, nystreet::Whole);
        break;
    case 6:
        for (int i = 0; i < 5; ++i) {
            std::vector<Vec3> l;
            for (int j = 0; j <= 9; ++j) {
                const float a = TWO_PI * (float)j / 9.0f;
                l.push_back(Vec3(-.88f + .44f * (float)i + .15f * std::sin(a), 1.72f + .15f * std::cos(a), .55f));
            }
            garland(k, l, .05f, rng, -1, 2);
            bow(k, Vec3(-.88f + .44f * (float)i, 1.58f, .60f), .14f, kRibbon);
        }
        each(.22f, .66f, [&](float x, float z) {
            Fir f;
            f.high = .30f;
            f.wide = .09f;
            f.tiers = 4;
            f.sides = 6;
            fir(k, Vec3(x, y, z), f, rng);
        });
        break; // wreaths and small firs
    default:
        each(.20f, .68f, [&](float x, float z) { lantern(k, Vec3(x, y + .22f, z), .065f, .19f, kGold, kFlame, false); });
        each(.28f, .55f, [&](float x, float z) {
            k.pipe(k[S::Metal], Vec3(x, 2.1f, z), Vec3(x, 1.95f, z), .003f, kDark, 3);
            lantern(k, Vec3(x, 1.95f, z), .10f, .26f, kSix[dice(rng, 6)], kWarm, false);
        });
        break;
    }
}
void marketHut(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    static const char* const signs[8] = { "GLASS", "WOOL", "PUNCH", "CANDLES", "GINGERBREAD", "TOYS", "WREATHS", "LANTERNS" };
    const int what = (int)(p.seed % 8u);
    SimpleMeshData& w = k[S::Wood];
    static const Vec3 stain[3] = { { .38f, .22f, .11f }, { .30f, .18f, .10f }, { .46f, .30f, .17f } };
    const Vec3 c = stain[(p.seed >> 3) % 3u];
    for (int i = 0; i < 11; ++i) k.box(w, -1.15f + .23f * (float)i, 1.1f, -.95f, .112f, 1.1f, .03f, c * pick(rng, .85f, 1.1f));
    for (float e : { -1.22f, 1.22f })
        for (int i = 0; i < 8; ++i) k.box(w, e, 1.1f, -.84f + .23f * (float)i, .03f, i < 6 ? 1.1f : .47f, .112f, c * pick(rng, .85f, 1.1f));
    for (int i = 0; i < 11; ++i) k.box(w, -1.15f + .23f * (float)i, .46f, .92f, .112f, .46f, .025f, c * pick(rng, .85f, 1.1f));
    k.box(w, 0, .945f, .70f, 1.26f, .025f, .34f, kWood, nystreet::Whole);
    for (float e : { -1.2f, 1.2f }) k.box(w, e, 1.55f, .92f, .045f, .65f, .045f, c * .8f);
    // A steep little roof with snow or stripes on it, and the board over the hatch.
    const Vec3 a = kSix[(p.seed >> 5) % 6u];
    for (float e : { -1.0f, 1.0f })
        for (int i = 0; i < 8; ++i) {
            const float x0 = -1.45f + .3625f * (float)i, x1 = x0 + .3625f;
            k.sheet(k[S::Plaster], Vec3(0, 1, e), Vec3(x0, 2.16f, e * 1.25f), Vec3(x1, 2.16f, e * 1.25f), Vec3(x1, 2.86f, 0), Vec3(x0, 2.86f, 0),
                    i & 1 ? kWhite : a, true);
        }
    for (float e : { -1.0f, 1.0f })
        k.tri(w, Vec3(e, 0, 0), Vec3(e * 1.24f, 2.2f, 1.0f), Vec3(e * 1.24f, 2.2f, -1.0f), Vec3(e * 1.24f, 2.82f, 0), c * .8f);
    k.box(w, 0, 2.30f, 1.22f, .95f, .15f, .03f, kDark, nystreet::Whole); words(k, k.glow(), signs[what], Vec3(0, 2.30f, 1.254f), .17f, kWarm, 1.7f);
    garland(k, hanging(Vec3(-1.42f, 2.12f, 1.24f), Vec3(1.42f, 2.12f, 1.24f), .15f, 7), .06f, rng, (int)(p.seed % 3u), .6f);
    goods(k, what, rng);
    k.ball(k.glow(), 0, 2.10f, .1f, .07f, .07f, .07f, kWarm, 4, 7); k.lamp(0, 1.95f, 1.1f, Vec3(1, .70f, .38f), 2.0f, 7);
    k.solid(0, 1.1f, 0, 1.25f, 1.1f, 1.0f, Surface::Wood);
}

// ---- firs for sale -----------------------------------------------------------------------
// Along a pavement: size.x half its length. Trees lean in a rail at the back, tied ones lie
// ready, there is a tube to net them with, a board with prices and a chair for the night.
void firLot(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x;
    SimpleMeshData& w = k[S::Wood];
    for (float z : { -.52f, .30f }) k.box(w, 0, 1.05f, z, h - .1f, .035f, .025f, kWood, nystreet::Whole);
    for (float x = -h + .1f; x < h; x += 1.6f) for (float z : { -.52f, .30f }) k.box(w, x, .54f, z, .035f, .54f, .035f, kWood * .8f);
    for (float x = -h + .5f; x < h - 1.9f; x += pick(rng, .62f, .85f)) {
        const bool tied = rnd(rng) < .28f; Fir f; f.high = pick(rng, 1.5f, 2.7f); f.green = kFir * pick(rng, .9f, 1.35f); f.stem = .10f;
        f.wide = tied ? .15f : f.high * .21f; f.tiers = tied ? 7 : 6; f.sides = tied ? 6 : 8;
        fir(k, Vec3(x, 0, -.12f + pick(rng, -.06f, .06f)), f, rng);
        if (tied)
            for (float y = .5f; y < f.high - .3f; y += .35f)
                k.lathe(k[S::Moulded], x, y, -.12f, { { .15f - .04f * y, 0 }, { .15f - .04f * y, .015f } }, kWhite, 8);
    }
    // The netting tube, a cut stump, the board.
    const float x = h - 1.15f;
    k.lathe(k[S::Metal], x, .42f, .05f, { { .34f, 0 }, { .25f, .30f }, { .24f, .72f } }, Vec3(.60f, .10f, .05f), 14);
    for (int i = 0; i < 3; ++i) {
        const Vec3 q = circle(2.09f * (float)i, .30f);
        k.pipe(k[S::Ironwork], Vec3(x + q.x, 0, .05f + q.z), Vec3(x + q.x * .9f, .48f, .05f + q.z * .9f), .018f, kIron, 4);
    }
    k.lathe(w, x + .62f, 0, .12f, { { .17f, 0 }, { .16f, .36f }, { 0, .36f } }, kBark, 9);
    k.disc(w, Vec3(x + .62f, .365f, .12f), Vec3(0, 1, 0), .15f, Vec3(.55f, .40f, .24f), 9);
    k.box(w, x + .1f, 1.62f, -.50f, .72f, .40f, .025f, Vec3(.04f, .13f, .07f), nystreet::Whole);
    for (float e : { -.6f, .8f }) k.box(w, x + e, .61f, -.50f, .03f, .61f, .02f, kWood * .8f);
    words(k, k[S::Moulded], "FRESH FIRS", Vec3(x + .1f, 1.85f, -.470f), .15f, kWhite, 1.25f);
    words(k, k[S::Plaster], "SMALL 25  TALL 60", Vec3(x + .1f, 1.62f, -.470f), .10f, kGold, 1.25f);
    words(k, k[S::Moulded], "NETTED FREE", Vec3(x + .1f, 1.42f, -.470f), .09f, kWhite, 1.2f);
    // Party lamps on two poles, wreaths on the rail, a few twigs trodden on the ground.
    for (float e : { -h + .05f, h - .05f }) k.pipe(k[S::Ironwork], Vec3(e, 0, .36f), Vec3(e, 2.75f, .36f), .025f, kIron, 6);
    const std::vector<Vec3> l = hanging(Vec3(-h + .05f, 2.72f, .36f), Vec3(h - .05f, 2.72f, .36f), .32f, 12);
    wire(k, l, .007f, kDark);
    bulbs(k, l, .32f, .042f, 2);
    for (float q = -h + 1.0f; q < h - 2.2f; q += 1.6f) {
        std::vector<Vec3> r;
        for (int j = 0; j <= 10; ++j) {
            const float a = TWO_PI * (float)j / 10.0f;
            r.push_back(Vec3(q + .19f * std::sin(a), .80f + .19f * std::cos(a), .38f));
        }
        garland(k, r, .06f, rng, -1, 1.5f);
        bow(k, Vec3(q, .62f, .43f), .17f, kRibbon);
    }
    for (int i = 0; i < (int)(h * 14); ++i)
        fleck(k, k[S::Plaster], Vec3(pick(rng, -h, h), .05f, pick(rng, -.5f, .85f)), Vec3(pick(rng, -.2f, .2f), 1, 0), pick(rng, .02f, .06f),
              rnd(rng) * 3, lerp(kFir, kFirTip, rnd(rng)));
    k.lamp(0, 2.4f, .7f, Vec3(1, .75f, .45f), 2.4f, 9);
    k.solid(0, .6f, -.11f, h, .6f, .45f, Surface::Wood);
}

// ---- singers, lamps of other holidays, parcels ---------------------------------------------
void singersSteps(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x;
    for (int i = 0; i < 3; ++i) {
        const float z = -.30f - .55f * (float)i, y = .14f + .14f * (float)i;
        k.box(k[S::Wood], 0, y, z, h, y, .275f, Vec3(.42f, .07f, .06f) * (1.0f - .1f * (float)i));
        k.solid(0, y, z, h, y, .275f, Surface::Wood);
        garland(k, hanging(Vec3(-h, 2 * y - .06f, z + .30f), Vec3(h, 2 * y - .06f, z + .30f), .10f, 8), .045f, rng, 0, .6f);
    }
    for (float e : { -1.0f, 1.0f }) {
        k.pipe(k[S::Ironwork], Vec3(e * (h + .18f), 0, -.3f), Vec3(e * (h + .18f), 2.15f, -.3f), .025f, kIron, 6);
        lantern(k, Vec3(e * (h + .18f), 2.45f, -.3f), .13f, .30f, kGold, kFlame, false);
        k.lamp(e * (h + .1f), 2.3f, .2f, Vec3(1, .70f, .36f), 1.6f, 7);
    }
    k.box(k[S::Wood], h + .75f, .62f, .1f, .28f, .40f, .02f, kDark, nystreet::Whole);
    k.pipe(k[S::Wood], Vec3(h + .75f, 0, .02f), Vec3(h + .75f, .3f, .08f), .03f, kWood, 4);
    words(k, k[S::Moulded], "CAROLS", Vec3(h + .75f, .78f, .124f), .10f, kWhite, .5f);
    words(k, k[S::Plaster], "AT SIX", Vec3(h + .75f, .60f, .124f), .09f, kGold, .5f);
}
// Eight evenings from the 344th day of the year; a lamp more each evening, from the right.
void menorah(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.y, y0 = .5f;
    k.box(k[S::Stone], 0, .25f, 0, .75f, .25f, .45f, Vec3(.46f, .44f, .40f)); k.solid(0, .25f, 0, .75f, .25f, .45f, Surface::Stone);
    k.box(k[S::Metal], 0, y0 + .5f * h, 0, .06f, .5f * h, .05f, kSilver, nystreet::Whole);
    const int lit = seasonYearDay(buildDay()) - 343;
    for (int i = 0; i < 9; ++i) {
        const float x = .26f * (float)(i - 4) * h / 2.6f, top = y0 + h + (i == 4 ? .26f : 0.0f), r = std::fabs(x);
        if (i != 4) {                                           // each arm a quarter circle, then straight up
            std::vector<Vec3> l;
            for (int j = 0; j <= 7; ++j) {
                const float a = HALF_PI * (float)j / 7.0f;
                l.push_back(Vec3((x < 0 ? -1.0f : 1.0f) * r * std::sin(a), y0 + h - .15f - r * std::cos(a), 0));
            }
            l.push_back(Vec3(x, top, 0)); for (size_t j = 0; j + 1 < l.size(); ++j) k.pipe(k[S::Metal], l[j], l[j + 1], .042f, kSilver, 6);
        } else k.box(k[S::Metal], 0, top - .13f, 0, .045f, .14f, .045f, kSilver, nystreet::Whole);
        k.lathe(k[S::GoldLeaf], x, top, 0, { { .05f, 0 }, { .085f, .06f }, { .075f, .07f }, { 0, .065f } }, kGold, 9);
        k.pipe(k[S::Moulded], Vec3(x, top + .06f, 0), Vec3(x, top + .24f, 0), .034f, kWhite, 7);
        const int night = i < 4 ? i + 1 : i;                    // 1..8 from one end
        const bool on = lit >= 1 && (lit > 8 ? false : i == 4 || night <= lit);
        if (on) { k.lathe(k.glow(), x, top + .24f, 0, { { .02f, 0 }, { .042f, .05f }, { .025f, .12f }, { 0, .18f } }, kFlame, 7); }
    }
    if (lit >= 1 && lit <= 8) k.lamp(0, y0 + h + .5f, .5f, Vec3(1, .68f, .32f), 2.4f, 9);
    (void)rng;
}
// Seven candles, one a day from the 359th: the black one first, then red and green by turns.
void kinara(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const int y = seasonYearDay(buildDay()), lit = y >= 359 ? y - 358 : y == 0 ? 7 : 0;
    static const int order[7] = { 6, 4, 2, 1, 3, 5, 7 };         // when each is lit, left to right
    const float h = p.size.y;
    for (float e : { -.62f, .62f }) {
        k.pipe(k[S::Wood], Vec3(e, 0, -.2f), Vec3(e, .82f, .1f), .035f, kWood, 5);
        k.pipe(k[S::Wood], Vec3(e, 0, .2f), Vec3(e, .82f, -.1f), .035f, kWood, 5);
    }
    k.box(k[S::Wood], 0, .84f, 0, .95f, .03f, .30f, kWood, nystreet::Whole); k.solid(0, .43f, 0, .95f, .43f, .3f, Surface::Wood);
    static const Vec3 kente[4] = { { .60f, .42f, .06f }, { .05f, .26f, .10f }, { .50f, .05f, .04f }, { .03f, .03f, .03f } };
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 2; ++j)
            k.box(k[S::Plaster], -.90f + .12f * (float)i, .872f - .17f * (float)j, j ? .304f : .10f, .06f, j ? .17f : .003f, j ? .004f : .20f,
                  kente[(i + j) % 4], nystreet::Top | nystreet::Front);
    for (int i = 0; i < 7; ++i) {
        const float x = .21f * (float)(i - 3), step = .06f * (3.0f - std::fabs((float)(i - 3)));
        k.box(k[S::Wood], x, .875f + .07f + .5f * step, 0, .105f, .07f + .5f * step, .10f, kWood * .55f);
        const Vec3 c = i == 3 ? kDark : i < 3 ? Vec3(.52f, .04f, .03f) : Vec3(.04f, .28f, .09f); const float y0 = 1.015f + step;
        k.pipe(k[S::Plaster], Vec3(x, y0, 0), Vec3(x, y0 + h * .28f, 0), .032f, c, 8);
        k.disc(k[S::Plaster], Vec3(x, y0 + h * .28f, 0), Vec3(0, 1, 0), .032f, c * 1.2f, 8);
        if (order[i] <= lit)
            k.lathe(k.glow(), x, y0 + h * .28f + .01f, 0, { { .010f, 0 }, { .026f, .035f }, { .015f, .08f }, { 0, .12f } }, kFlame, 7);
    }
    heap(k, k[S::Plaster], Vec3(-.70f, .87f, .16f), .13f, .10f, .10f, Vec3(.60f, .36f, .06f), rng, 7, 2);
    for (int i = 0; i < 4; ++i)
        k.pipe(k[S::Plaster], Vec3(.60f + .07f * (float)i, .90f, .10f), Vec3(.64f + .07f * (float)i, .91f, .26f), .024f, kStraw, 6);
    if (lit) k.lamp(0, 1.7f, .4f, Vec3(1, .66f, .30f), 1.6f, 7);
}
void giftHeap(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Parcels a child can hide behind, stacked three high, with a lamp in the largest.
    const float s = p.size.x;
    const Vec3 a[6] = { { -.55f, 0, -.35f },     { .55f, 0, -.40f },    { -.05f, 0, .50f },
                        { -.10f, 1.02f, -.30f }, { .60f, .92f, -.38f }, { .10f, 1.80f, -.30f } };
    const Vec3 z[6] = { { .50f, .50f, .45f }, { .45f, .45f, .42f }, { .42f, .30f, .34f },
                        { .42f, .38f, .38f }, { .26f, .22f, .26f }, { .24f, .20f, .24f } };
    for (int i = 0; i < 6; ++i) {
        giftBox(k, a[i] * s, z[i].x * s, z[i].y * s, z[i].z * s,
                i % 3 == 0   ? kRibbon
                : i % 3 == 1 ? Vec3(.04f, .20f, .12f)
                             : kWhite,
                i % 3 == 0 ? kWhite : kGold, pick(rng, -.15f, .15f));
        for (float e : { -1.0f, 1.0f }) for (float f : { -1.0f, 1.0f }) bulb(k, (a[i] + Vec3(e * z[i].x, 2 * z[i].y, f * z[i].z)) * s, .03f, kWarm);
    }
    k.solid(0, .5f * s, -.37f * s, 1.02f * s, .5f * s, .46f * s, Surface::Wood);
    k.solid(-.05f * s, .3f * s, .5f * s, .42f * s, .3f * s, .34f * s, Surface::Wood);
}

const Maker table_[] = {
    { SeasonItem::GreatTree, "the great tree", SeasonLayer::Tall, true, false,
      PM_ROOM(-s.y * .32f, s.y * .32f, 0, s.y + 1.8f, -s.y * .32f, s.y * .32f), greatTree },
    { SeasonItem::GreatLights, "its lights", SeasonLayer::Tall, false, false,
      PM_ROOM(-s.y * .34f, s.y * .34f, 1.5f, s.y + 1.9f, -s.y * .34f, s.y * .34f), greatLights },
    { SeasonItem::Rink, "ice rink", SeasonLayer::Hung, true, false, PM_ROOM(-s.x - 1.0f, s.x + 1.0f, 0, 6.0f, -s.z - 1.0f, s.z + 1.0f), rink },
    { SeasonItem::SkateHut, "skate hire", SeasonLayer::Stand, true, false, PM_ROOM(-2.6f, 2.6f, 0, 3.7f, -1.9f, 2.6f), skateHut },
    { SeasonItem::MarketHut, "winter stall", SeasonLayer::Stand, true, false, PM_ROOM(-1.5f, 1.5f, 0, 2.95f, -1.3f, 1.35f), marketHut },
    { SeasonItem::FirLot, "firs for sale", SeasonLayer::Stand, true, false, PM_ROOM(-s.x, s.x, 0, 2.8f, -.75f, .85f), firLot },
    { SeasonItem::SingersSteps, "singers' steps", SeasonLayer::Small, true, false, PM_ROOM(-s.x - .4f, s.x + 1.1f, 0, 2.5f, -1.75f, .3f),
      singersSteps },
    { SeasonItem::Menorah, "menorah", SeasonLayer::Stand, true, false, PM_ROOM(-1.3f, 1.3f, 0, s.y + 1.5f, -.45f, .45f), menorah },
    { SeasonItem::Kinara, "kinara", SeasonLayer::Small, true, false, PM_ROOM(-1.0f, 1.0f, 0, 2.0f, -.32f, .32f), kinara },
    { SeasonItem::GiftHeap, "great parcels", SeasonLayer::Stand, true, false,
      PM_ROOM(-1.15f * s.x, 1.15f * s.x, 0, 2.7f * s.x, -.95f * s.x, .95f * s.x), giftHeap },
};
} // namespace
Makers squareMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
