// Spring: trees that are all flower for a fortnight, bulbs in the pits round them, boxes on
// the sills, windows thrown up and washing hung across the yards, petals on the pavement,
// and the people who sweep all of it: their carts, hoses and signs.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
const Vec3 kGreenLeaf(.09f, .27f, .05f), kPaleLeaf(.20f, .38f, .08f), kEarth(.085f, .055f, .035f);

// ---- trees and beds --------------------------------------------------------------------
void crownBlossom(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Laid over the crown of the tree that is there: size.x its radius, size.y its height.
    static const Vec3 kinds[3][3] = { { kPink, { .80f, .52f, .60f }, { .66f, .34f, .44f } },
                                      { kPaleBloom, { .80f, .74f, .72f }, { .72f, .58f, .62f } },
                                      { { .56f, .30f, .52f }, { .66f, .42f, .60f }, { .46f, .22f, .44f } } };
    const uint32_t w = p.seed % 7u, kind = w < 4 ? 0u : w < 6 ? 1u : 2u;
    tufts(k, k[S::Plaster], p.size.y, p.size.x * 1.06f, 50, 4, .20f, kinds[kind], 3, rng, .88f);
}
void tulip(Kit& k, float x, float y, float z, float high, const Vec3& c, uint32_t& rng) {
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 a(x, y, z), b(x + pick(rng, -.03f, .03f), y + high, z + pick(rng, -.03f, .03f));
    k.pipe(m, a, b, .005f, kGreenLeaf, 3);
    // The cup: three petals out, three in, drawn as one six-sided bell.
    const float r = pick(rng, .021f, .028f); k.lathe(m, b.x, b.y, b.z, { { r * .5f, 0 }, { r, r * 1.1f }, { r * .72f, r * 2.5f } }, c, 4);
    const float t = pick(rng, 0, 6.28f);
    for (int i = 0; i < 1; ++i) {
        const Vec3 d = circle(t + 2.6f * (float)i, 1), s = circle(t + 2.6f * (float)i + HALF_PI, .016f);
        k.tri(m, d + Vec3(0, .4f, 0), a - s, a + s, a + d * .075f + Vec3(0, high * .72f, 0), kGreenLeaf * 1.15f);
        k.tri(m, -d, a - s, a + s, a + d * .075f + Vec3(0, high * .72f, 0), kGreenLeaf * .8f);
    }
}
const Vec3* tulipPaint(uint32_t seed) {
    static const Vec3 c[4][2] = { { { .62f, .05f, .04f }, { .74f, .50f, .05f } },
                                  { { .70f, .28f, .42f }, { .74f, .72f, .66f } },
                                  { { .28f, .05f, .26f }, { .66f, .40f, .58f } },
                                  { { .74f, .30f, .04f }, { .72f, .56f, .08f } } };
    return c[seed % 4u];
}
void bed(Kit& k, float hx, float hz, float y, int n, const Vec3* paint, uint32_t& rng) {
    // Rows with a hand's breadth between them, none quite straight.
    const float step = std::sqrt(4.0f * hx * hz / (float)n); int i = 0;
    for (float z = -hz + step * .5f; z < hz; z += step)
        for (float x = -hx + step * .5f; x < hx; x += step, ++i)
            tulip(k, x + pick(rng, -.03f, .03f), y, z + pick(rng, -.03f, .03f), pick(rng, .22f, .34f), paint[(i / 3) & 1] * pick(rng, .85f, 1.1f),
                  rng);
}
void pitTulips(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The square of earth round a street tree, a low iron hoop round it, the trunk left free.
    const float h = p.size.x; SimpleMeshData& m = k[S::Plaster];
    k.flat(m, -h, -h, h, h, .050f, kEarth);
    const Vec3* c = tulipPaint(p.seed); const float q = .5f * (h - .22f), o = .22f + q;
    for (float e : { -1.0f, 1.0f }) {
        Kit a = k.in(e * o, 0, 0);
        bed(a, q, h - .06f, .05f, 11, c, rng);
        Kit b = k.in(0, 0, e * o);
        bed(b, .20f, q, .05f, 4, c, rng);
    }
    for (int s = 0; s < 4; ++s) {
        Kit b = k.in(0, 0, 0, HALF_PI * (float)s);
        for (int i = 0; i < 3; ++i) {
            const float a = -h + 2 * h * (float)i / 3.0f, e = a + 2 * h / 3.0f;
            b.pipe(b[S::Ironwork], Vec3(a + .03f, .04f, h), Vec3(a + .07f, .25f, h), .008f, kIron, 3);
            b.pipe(b[S::Ironwork], Vec3(a + .07f, .25f, h), Vec3(e - .07f, .25f, h), .008f, kIron, 3);
            b.pipe(b[S::Ironwork], Vec3(e - .07f, .25f, h), Vec3(e - .03f, .04f, h), .008f, kIron, 3);
        }
    }
    if ((p.seed >> 4) % 3u == 0) {
        k.pipe(k[S::Wood], Vec3(h * .6f, .04f, h * .75f), Vec3(h * .6f, .36f, h * .75f), .010f, kWood, 4);
        k.box(m, h * .6f, .40f, h * .75f, .15f, .075f, .008f, kWhite, nystreet::Whole);
        words(k, m, (p.seed >> 6) & 1 ? "KERB YOUR DOG" : "PLEASE WATER ME", Vec3(h * .6f, .40f, h * .75f + .0095f), .040f, kFir, .26f);
    }
}
void tulipTub(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Half a barrel, or a long concrete trough: by a door, along a plaza.
    SimpleMeshData& m = k[S::Plaster]; const Vec3* c = tulipPaint(p.seed);
    if (p.seed & 8) {
        const float h = .72f;
        for (float z : { -.26f, .26f }) k.box(k[S::Stone], 0, .24f, z, h, .24f, .035f, Vec3(.46f, .45f, .42f), nystreet::Whole);
        for (float x : { -h, h }) k.box(k[S::Stone], x, .24f, 0, .035f, .24f, .295f, Vec3(.46f, .45f, .42f), nystreet::Whole);
        k.flat(m, -h, -.26f, h, .26f, .42f, kEarth);
        bed(k, h - .08f, .20f, .42f, 34, c, rng);
        k.solid(0, .24f, 0, h + .03f, .24f, .30f, Surface::Stone);
    } else {
        k.lathe(k[S::Wood], 0, 0, 0, { { .29f, 0 }, { .36f, .22f }, { .34f, .44f }, { .30f, .44f } }, kWood, 13);
        for (float y : { .08f, .34f }) k.lathe(k[S::Ironwork], 0, y, 0, { { .335f + .04f * y, 0 }, { .345f + .04f * y, .035f } }, kIron, 13);
        k.disc(m, Vec3(0, .40f, 0), Vec3(0, 1, 0), .31f, kEarth, 13);
        for (int i = 0; i < 22; ++i) {
            const Vec3 q = circle(2.39996f * (float)i, .27f * std::sqrt(((float)i + .5f) / 22.0f));
            tulip(k, q.x, .40f, q.z, pick(rng, .24f, .36f), c[i & 1] * pick(rng, .85f, 1.1f), rng);
        }
        k.solid(0, .22f, 0, .33f, .22f, .33f, Surface::Wood);
    }
}
void rowDaffodils(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Loose clumps in the grass of a park, x along the path. Six pointed petals and a cup.
    SimpleMeshData& m = k[S::Plaster]; const float h = p.size.x, z = p.size.z;
    const int clumps = std::max(3, (int)(h * z * 3.2f));
    for (int c = 0; c < clumps; ++c) {
        const Vec3 at(pick(rng, -h, h), .02f, pick(rng, -z, z)); const int n = 4 + dice(rng, 4);
        for (int i = 0; i < n; ++i) {
            const Vec3 a = at + Vec3(pick(rng, -.14f, .14f), 0, pick(rng, -.14f, .14f)),
                       b = a + Vec3(pick(rng, -.04f, .04f), pick(rng, .20f, .33f), pick(rng, -.04f, .04f));
            k.pipe(m, a, b, .005f, kGreenLeaf, 3); const float t = pick(rng, -.7f, .7f) + (p.seed & 1 ? 0.0f : 3.1f); Kit q = k.in(b.x, b.y, b.z, t);
            star(q, m, Vec3(0, 0, 0), .040f, .45f, 6, .004f, Vec3(.78f, .60f, .06f));
            q.lathe(m, 0, -.004f, .012f, { { .010f, 0 }, { .014f, .012f } }, Vec3(.76f, .34f, .02f), 5);
        }
        for (int i = 0; i < 4; ++i) {
            const Vec3 d = circle(rnd(rng) * 6.28f, 1), s(d.z * .012f, 0, -d.x * .012f), b = at + d * pick(rng, .02f, .12f);
            k.tri(m, d, b - s, b + s, b + d * .06f + Vec3(0, pick(rng, .16f, .26f), 0), kGreenLeaf);
            k.tri(m, -d, b - s, b + s, b + d * .06f + Vec3(0, .2f, 0), kGreenLeaf * .8f);
        }
    }
}
void petals(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Under a tree in flower: thick at the kerb, where the wind leaves them. Sinks by degrees.
    SimpleMeshData& m = k[S::Plaster]; const float r = p.size.x; const int n = (int)(r * r * 46);
    for (int i = 0; i < n; ++i) {
        const float a = rnd(rng) * 6.28f, d = r * std::pow(rnd(rng), .7f); const Vec3 q = circle(a, d);
        fleck(k, m, Vec3(q.x, .046f + .012f * rnd(rng), q.z * .8f), Vec3(pick(rng, -.25f, .25f), 1, pick(rng, -.25f, .25f)), pick(rng, .022f, .042f),
              rnd(rng) * 3, (p.seed % 7u < 4 ? kPink : kPaleBloom) * pick(rng, .85f, 1.1f));
    }
    // And a drift of them in the gutter.
    if (p.size.y > 0) lie(k, m, { -r * .8f, r * .8f, p.size.y - .14f, p.size.y + .10f, .035f, .035f, .5f, .22f, .8f, 3, kPink * .95f, 1 }, rng);
}

// ---- on walls ----------------------------------------------------------------------------
void flowerBox(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On brackets under a window: size.x half its length. What grows in it is the house's own taste.
    const float h = p.size.x; SimpleMeshData& m = k[S::Plaster]; const uint32_t look = p.seed;
    static const Vec3 box[4] = { { .10f, .20f, .10f }, { .38f, .16f, .09f }, { .06f, .07f, .08f }, { .55f, .54f, .50f } };
    k.box(k[S::Wood], 0, -.10f, .17f, h, .095f, .10f, box[look % 4u], nystreet::Whole);
    for (float e : { -.7f, .7f }) k.pipe(k[S::Ironwork], Vec3(e * h, -.20f, .24f), Vec3(e * h, -.38f, .01f), .012f, kIron, 4);
    const int n = std::max(5, (int)(h * 2 / .10f));
    static const Vec3 bloom[5] = { { .66f, .05f, .05f }, { .74f, .40f, .52f }, { .72f, .70f, .66f }, { .40f, .12f, .46f }, { .74f, .50f, .05f } };
    const Vec3 a = bloom[(look >> 2) % 5u], b = bloom[(look >> 5) % 5u];
    for (int i = 0; i < n; ++i) {
        const float x = -h * .92f + 1.84f * h * (float)i / (float)(n - 1);
        for (int j = 0; j < 3; ++j)
            fleck(k, m, Vec3(x + pick(rng, -.05f, .05f), pick(rng, .0f, .13f), pick(rng, .09f, .27f)), Vec3(pick(rng, -.6f, .6f), .8f, .7f),
                  pick(rng, .045f, .075f), rnd(rng) * 3, lerp(kGreenLeaf, kPaleLeaf, rnd(rng)), true);
        for (int j = 0; j < 2; ++j) {
            const Vec3 c(x + pick(rng, -.04f, .04f), pick(rng, .10f, .20f), pick(rng, .14f, .27f));
            fleck(k, m, c, Vec3(pick(rng, -.3f, .3f), .6f, 1), .036f, rnd(rng) * 3, i & 1 ? a : b, true);
            fleck(k, m, c + Vec3(0, 0, .004f), Vec3(0, .6f, 1), .034f, 1.57f + rnd(rng), (i & 1 ? a : b) * 1.12f);
        }
        if (look & 256)
            for (int j = 0; j < 3; ++j)
                fleck(k, m, Vec3(x + pick(rng, -.03f, .03f), -.06f - .11f * (float)j, .285f), Vec3(0, .2f, 1), .040f, 1.4f + rnd(rng) * .4f,
                      lerp(kGreenLeaf, a, j == 1 ? .6f : 0.0f), true); // hanging over the front
    }
}
void openWindow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The lower sash is up: a dark opening, the sash in front of the upper pane, a curtain
    // that the draught has taken outside, and what somebody has put on the sill to air.
    const float h = p.size.x, y = p.size.y; SimpleMeshData& m = k[S::Plaster]; const float gap = y * pick(rng, .30f, .46f);
    k.box(m, 0, .5f * gap, .012f, h, .5f * gap, .004f, Vec3(.018f, .017f, .016f), nystreet::Front);
    if (rnd(rng) < .5f) k.box(k.glow(), pick(rng, -h * .5f, h * .5f), gap * .72f, .018f, .045f, .045f, .001f, kWarm, nystreet::Front);
    for (float e : { -1.0f, 1.0f }) k.box(m, e * (h - .02f), gap + .5f * (y * .5f), .045f, .022f, y * .25f, .014f, kWhite, nystreet::Whole);
    for (float yy : { gap, gap + y * .5f }) k.box(m, 0, yy, .045f, h, .024f, .016f, kWhite, nystreet::Whole);
    const Vec3 c = (p.seed & 1) ? Vec3(.66f, .64f, .58f) : kSix[(p.seed >> 3) % 6u] * 1.15f; const float side = (p.seed & 2) ? 1.0f : -1.0f;
    const int n = 5; Vec3 was[5];
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n, out = .06f + .34f * std::sin(t * 1.9f), yy = gap - t * (gap + .16f) + .10f * t * t;
        Vec3 now[5];
        for (int j = 0; j < 5; ++j) {
            const float u = (float)j / 4.0f;
            now[j] = Vec3(side * (h * .92f - u * h * .85f), yy + .02f * (float)(j & 1), out * (.55f + .45f * u) + .035f * (float)(j & 1));
        }
        if (i)
            for (int j = 0; j < 4; ++j) k.sheet(m, Vec3(0, .1f, 1), was[j], now[j], now[j + 1], was[j + 1], c * (j & 1 ? 1.0f : .86f), true);
        for (int j = 0; j < 5; ++j) was[j] = now[j];
    }
    switch ((p.seed >> 6) % 5u) {
    case 0:
        k.box(m, -side * h * .35f, .05f, .16f, h * .45f, .05f, .10f, Vec3(.62f, .60f, .55f), nystreet::Whole);
        k.box(m, -side * h * .35f, -.07f, .245f, h * .42f, .08f, .012f, Vec3(.40f, .46f, .56f), nystreet::Whole);
        break; // a pillow
    case 1:
        k.lathe(m, -side * h * .4f, 0, .14f, { { .055f, 0 }, { .075f, .11f }, { 0, .10f } }, Vec3(.40f, .17f, .10f), 8);
        for (int i = 0; i < 9; ++i)
            fleck(k, m, Vec3(-side * h * .4f + pick(rng, -.08f, .08f), .13f + .14f * rnd(rng), .14f + pick(rng, -.06f, .08f)),
                  Vec3(pick(rng, -1, 1), .7f, .6f), .05f, rnd(rng) * 3, kPaleLeaf, true);
        break;
    case 2:
        k.box(k[S::Metal], -side * h * .4f, .07f, .13f, .13f, .07f, .05f, Vec3(.50f, .10f, .06f), nystreet::Whole);
        k.disc(k[S::Metal], Vec3(-side * h * .4f + .06f, .07f, .182f), Vec3(0, 0, 1), .045f, kDark, 9);
        k.pipe(k[S::Brushed], Vec3(-side * h * .4f - .10f, .14f, .13f), Vec3(-side * h * .4f - .20f, .40f, .16f), .004f, kSteel, 3);
        break; // a radio
    case 3:
        k.ball(m, -side * h * .4f, .085f, .13f, .075f, .085f, .10f, Vec3(.42f, .24f, .10f), 5, 8);
        k.ball(m, -side * h * .4f, .19f, .19f, .052f, .050f, .050f, Vec3(.45f, .26f, .11f), 4, 7);
        for (float e : { -.03f, .03f }) k.lathe(m, -side * h * .4f + e, .225f, .185f, { { .016f, 0 }, { 0, .032f } }, Vec3(.42f, .24f, .10f), 4);
        k.pipe(m, Vec3(-side * h * .4f, .02f, .10f), Vec3(-side * h * .4f + .06f, -.15f, .20f), .013f, Vec3(.42f, .24f, .10f), 5);
        break; // a cat
    default: break;
    }
}
void washLine(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Between two rear walls, on pulleys: size.x half the span.
    const float h = p.size.x; SimpleMeshData& m = k[S::Plaster];
    const std::vector<Vec3> l = hanging(Vec3(-h, 0, 0), Vec3(h, 0, 0), .28f, 10), u = hanging(Vec3(-h, .14f, 0), Vec3(h, .14f, 0), .16f, 8);
    wire(k, l, .006f, kWhite * .7f);
    wire(k, u, .005f, kWhite * .7f);
    for (float e : { -h, h }) k.disc(k[S::Brushed], Vec3(e, .07f, .01f), Vec3(0, 0, 1), .08f, kSteel, 9);
    float x = -h + .7f;
    while (x < h - .9f) {
        const float y = -.28f * (1.0f - sq(x / h)) * 1.0f;
        const Vec3 c = rnd(rng) < .4f ? kWhite : kSix[dice(rng, 6)] * pick(rng, .7f, 1.4f);
        const float sway = pick(rng, -.09f, .14f);
        switch (dice(rng, 5)) {
        case 0: {
            const float w = pick(rng, .7f, 1.0f);
            cloth(k, m, Vec3(x, y, 0), Vec3(x + 2 * w, y, 0), Vec3(x + 2 * w, y - 1.25f, sway), Vec3(x, y - 1.2f, sway), rnd(rng) < .6f ? kWhite : c,
                  6, .025f);
            x += 2 * w + .12f;
            break;
        }
        case 1: {
            cloth(k, m, Vec3(x + .12f, y, 0), Vec3(x + .50f, y, 0), Vec3(x + .52f, y - .62f, sway), Vec3(x + .10f, y - .62f, sway), c, 3, .015f);
            for (float e : { 0.0f, 1.0f }) {
                const Vec3 s(x + .12f + .38f * e, y - .02f, 0);
                k.sheet(m, Vec3(0, 0, 1), s, s + Vec3((e * 2 - 1) * .17f, -.26f, sway * .4f), s + Vec3((e * 2 - 1) * .09f, -.32f, sway * .4f),
                        s - Vec3(0, .15f, 0), c * .92f, true);
            }
            x += .82f;
            break;
        } // a shirt
        case 2: {
            cloth(k, m, Vec3(x, y, 0), Vec3(x + .36f, y, 0), Vec3(x + .36f, y - .30f, sway * .3f), Vec3(x, y - .30f, sway * .3f),
                  Vec3(.07f, .11f, .22f), 2, .012f);
            for (float e : { 0.0f, .20f })
                cloth(k, m, Vec3(x + e, y - .28f, sway * .3f), Vec3(x + e + .16f, y - .28f, sway * .3f), Vec3(x + e + .14f, y - .98f, sway),
                      Vec3(x + e + .01f, y - .98f, sway), Vec3(.07f, .11f, .22f), 1, .012f);
            x += .50f;
            break;
        } // jeans
        case 3:
            for (int i = 0; i < 4; ++i) {
                k.sheet(m, Vec3(0, 0, 1), Vec3(x, y, 0), Vec3(x + .09f, y, 0), Vec3(x + .10f, y - .30f, sway * .3f),
                        Vec3(x + .02f, y - .30f, sway * .3f), i < 2 ? c : kWhite, true);
                x += .14f;
            }
            x += .06f;
            break; // socks
        default:
            cloth(k, m, Vec3(x, y, 0), Vec3(x + .55f, y, 0), Vec3(x + .55f, y - .85f, sway), Vec3(x, y - .85f, sway), c, 4, .015f);
            x += .66f;
            break; // a towel
        }
    }
}
void nestBox(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On a trunk at two and a half metres, facing z. A school has painted it.
    const Vec3 c = kSix[p.seed % 6u] * 1.2f; Kit q = k.in(0, 2.45f, .13f);
    q.box(q[S::Wood], 0, .13f, .09f, .09f, .13f, .085f, c);
    for (float e : { -1.0f, 1.0f })
        q.sheet(q[S::Wood], Vec3(e, 1, 0), Vec3(e * .125f, .235f, -.01f), Vec3(e * .125f, .235f, .22f), Vec3(0, .35f, .22f), Vec3(0, .35f, -.01f),
                c * .5f, true);
    q.tri(q[S::Wood], Vec3(0, 0, 1), Vec3(-.09f, .26f, .175f), Vec3(.09f, .26f, .175f), Vec3(0, .345f, .175f), c);
    q.disc(q[S::Moulded], Vec3(0, .16f, .178f), Vec3(0, 0, 1), .028f, kDark, 9);
    q.pipe(q[S::Wood], Vec3(0, .10f, .17f), Vec3(0, .10f, .24f), .007f, kWood, 4);
    star(q, q[S::Moulded], Vec3(.05f, .06f, .178f), .025f, .4f, 5, .002f, kWhite, rnd(rng));
}

// ---- cleaning ----------------------------------------------------------------------------
void cleaningCart(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The two-bin barrow of a street sweeper, the brooms, three cones and a wet pavement.
    SimpleMeshData &m = k[S::Plaster], &t = k[S::Metal]; const Vec3 coat = p.seed & 1 ? Vec3(.05f, .24f, .15f) : Vec3(.60f, .30f, .03f);
    for (float e : { -.31f, .31f }) {
        k.lathe(m, e, .16f, 0, { { .22f, 0 }, { .27f, .72f }, { .285f, .72f }, { .285f, .76f }, { .24f, .76f } },
                e < 0 ? coat : Vec3(.20f, .21f, .22f), 12);
        k.disc(m, Vec3(e, .87f, 0), Vec3(0, 1, 0), .245f, kDark, 12);
    }
    k.box(t, 0, .13f, 0, .64f, .02f, .24f, kSteel, nystreet::Whole);
    for (float e : { -.34f, .34f })
        for (float z : { -.27f, .27f }) k.disc(m, Vec3(e, .12f, z), Vec3(0, 0, z), .12f, kDark, 10);
    k.pipe(t, Vec3(.66f, .15f, -.2f), Vec3(.80f, 1.0f, -.2f), .016f, kSteel, 5);
    k.pipe(t, Vec3(.66f, .15f, .2f), Vec3(.80f, 1.0f, .2f), .016f, kSteel, 5);
    k.pipe(t, Vec3(.80f, 1.0f, -.22f), Vec3(.80f, 1.0f, .22f), .018f, kDark, 5);
    k.pipe(k[S::Wood], Vec3(-.35f, .5f, .08f), Vec3(-.62f, 1.75f, .16f), .014f, kWood, 5);
    k.box(m, -.64f, 1.84f, .165f, .20f, .10f, .035f, kStraw, nystreet::Whole);
    k.pipe(k[S::Wood], Vec3(-.2f, .5f, -.1f), Vec3(-.30f, 1.62f, -.18f), .013f, kWood, 5);
    k.box(t, -.31f, 1.74f, -.19f, .13f, .14f, .012f, kSteel, nystreet::Whole);
    for (int i = 0; i < 3; ++i) {
        const float x = -1.35f + .42f * (float)i + (i == 2 ? 2.2f : 0.0f), z = .25f * (float)(i - 1);
        k.box(m, x, .015f, z, .16f, .015f, .16f, kDark, nystreet::Whole);
        k.lathe(m, x, .03f, z, { { .115f, 0 }, { .078f, .21f } }, Vec3(.74f, .20f, .02f), 9);
        k.lathe(m, x, .24f, z, { { .078f, 0 }, { .055f, .13f } }, kWhite, 9);
        k.lathe(m, x, .37f, z, { { .055f, 0 }, { .025f, .18f }, { 0, .18f } }, Vec3(.74f, .20f, .02f), 9);
    }
    k.sheet(k[S::Metal], Vec3(0, 1, 0), Vec3(-1.5f, .046f, -.45f), Vec3(1.2f, .046f, -.5f), Vec3(1.35f, .046f, .42f), Vec3(-1.35f, .046f, .5f),
            Vec3(.09f, .095f, .10f));
    k.solid(0, .45f, 0, .62f, .45f, .28f); (void)rng;
}

const Maker table_[] = {
    { SeasonItem::CrownBlossom, "blossom",          SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, s.y * .4f, s.y, -s.x, s.x), crownBlossom },
    { SeasonItem::PitTulips,    "tulips round a tree", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, 0, .5f, -s.x, s.x), pitTulips },
    { SeasonItem::TulipTub,     "tub of tulips",    SeasonLayer::Small, true,  false, PM_ROOM(-.76f, .76f, 0, .85f, -.36f, .36f), tulipTub },
    { SeasonItem::FlowerBox,    "flower box",       SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, -.4f, .3f, 0, .32f), flowerBox },
    { SeasonItem::OpenWindow,   "open window",      SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, -.2f, s.y, 0, .45f), openWindow },
    { SeasonItem::Petals,       "fallen petals",    SeasonLayer::Fallen, false, true, PM_ROOM(-s.x, s.x, 0, .08f, -s.x, s.x), petals },
    { SeasonItem::WashLine,     "washing",          SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, -1.6f, .2f, -.12f, .25f), washLine },
    { SeasonItem::CleaningCart, "sweeper's barrow", SeasonLayer::Small, true,  false, PM_ROOM(-1.6f, 1.75f, 0, 2.0f, -.5f, .52f), cleaningCart },
    { SeasonItem::NestBox,      "nesting box",      SeasonLayer::Small, false, false, PM_ROOM(-.13f, .13f, 2.4f, 2.85f, 0, .4f), nestBox },
    { SeasonItem::RowDaffodils, "daffodils",        SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, 0, .4f, -s.z, s.z), rowDaffodils },
};
} // namespace
Makers springMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
