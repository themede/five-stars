// Two new years. The first lasts one night: a ball on a mast, pens for the crowd, a stall
// of paper hats. The second two weeks, in the old streets of the east side: lanterns over
// the road, knots of red cord, orange trees at the doors, red paper in the gutter.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace nyseason {
namespace {
const Vec3 kRedPaper(.56f, .03f, .025f), kGoldPaper(.72f, .48f, .08f), kLanternLight(1.0f, .20f, .07f), kAmber(1.0f, .50f, .12f);

// ---- lanterns ---------------------------------------------------------------------------
void lanternString(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Across a street: round red ones, a long gold one in the middle, small ones between.
    const float h = p.size.x;
    const std::vector<Vec3> l = hanging(Vec3(-h, 0, 0), Vec3(h, 0, 0), p.size.y, 16);
    wire(k, l, .009f, kDark);
    const int n = std::max(5, (int)(h * 2 / 1.55f)) | 1;
    for (int i = 0; i < n; ++i) {
        const float x = -h + 2 * h * ((float)i + .5f) / (float)n, y = -p.size.y * (1.0f - sq(x / h));
        const bool middle = i == n / 2;
        const float r = middle ? .34f : (i & 1) ? .21f : .29f, high = middle ? .95f : r * 1.65f;
        k.pipe(k[S::Metal], Vec3(x, y, 0), Vec3(x, y - .10f, 0), .006f, kDark, 3);
        lantern(k, Vec3(x, y - .10f, 0), r, high, middle ? kGoldPaper : kRedPaper, middle ? kAmber : kLanternLight);
    }
    if (p.seed & 1) {                                           // a second line of bulbs over it
        const std::vector<Vec3> u = hanging(Vec3(-h, .35f, 0), Vec3(h, .35f, 0), p.size.y * .6f, 12);
        wire(k, u, .006f, kDark);
        bulbs(k, u, .40f, .03f, 0);
    }
    (void)rng;
}
void lanternPair(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Either side of a door or a shop, on brackets, with a strip of paper down the wall by each.
    const float h = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    for (float e : { -1.0f, 1.0f }) {
        k.pipe(k[S::GoldLeaf], Vec3(e * h, .12f, 0), Vec3(e * h, .12f, .42f), .013f, kGold, 5);
        k.pipe(k[S::GoldLeaf], Vec3(e * h, -.10f, 0), Vec3(e * h, .11f, .30f), .009f, kGold, 4);
        lantern(k, Vec3(e * h, .08f, .40f), .19f, .36f, kRedPaper, kLanternLight);
        const float x = e * (h - .02f);
        k.box(m, x, -.95f, .025f, .13f, .62f, .006f, kRedPaper, nystreet::Whole);
        for (float yy : { -.33f, -1.57f }) k.box(m, x, yy, .028f, .15f, .018f, .010f, kGold, nystreet::Whole);
        for (int i = 0; i < 4; ++i) {
            // Brushed figures: strokes on a gold square, wishing nothing in any language.
            const float y = -.50f - .30f * (float)i;
            k.box(m, x, y, .034f, .085f, .085f, .001f, kGoldPaper, nystreet::Front);
            for (int s = 0; s < 4; ++s) {
                const bool across = (s + i) & 1;
                const float a = pick(rng, -.045f, .045f), b = pick(rng, .030f, .065f);
                k.box(m, x + (across ? 0 : a), y + (across ? a : 0), .036f, across ? b : .007f, across ? .007f : b, .0008f, kDark, nystreet::Front);
            }
        }
    }
}
void knotBanner(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Red cord plaited into a diamond as tall as a floor, with a tassel: flat on a wall.
    const float s = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    for (int i = -3; i <= 3; ++i) {
        const float d = .25f * (float)i * s, r = s * (1.0f - .5f * std::fabs((float)i) / 3.0f);
        k.pipe(m, Vec3(d * .7f - r * .5f, d * .7f + r * .5f, .08f), Vec3(d * .7f + r * .5f, d * .7f - r * .5f, .08f), .035f * s + .008f, kRedPaper,
               3);
        k.pipe(m, Vec3(d * .7f - r * .5f, -d * .7f - r * .5f, .10f), Vec3(d * .7f + r * .5f, -d * .7f + r * .5f, .10f), .035f * s + .008f,
               kRedPaper * 1.15f, 3);
    }
    for (int i = 0; i < 4; ++i) {                               // loops at the corners
        const float a = HALF_PI * (float)i;
        const Vec3 c(std::sin(a) * s * .80f, std::cos(a) * s * .80f, .09f);
        std::vector<Vec3> l;
        for (int j = 0; j < 6; ++j) {
            const float b = TWO_PI * (float)j / 6.0f;
            l.push_back(c + Vec3(.17f * s * std::sin(b), .17f * s * std::cos(b), 0));
        }
        for (size_t j = 0; j < l.size(); ++j) k.pipe(m, l[j], l[(j + 1) % l.size()], .030f * s + .006f, kRedPaper, 3);
    }
    k.disc(k[S::GoldLeaf], Vec3(0, 0, .15f), Vec3(0, 0, 1), .16f * s, kGold, 12);
    k.ball(k[S::GoldLeaf], 0, -1.08f * s, .09f, .09f * s, .08f * s, .08f * s, kGold, 4, 8);
    for (int i = 0; i < 9; ++i)
        k.pipe(m, Vec3(.012f * s * (float)(i - 4), -1.14f * s, .09f), Vec3(.034f * s * (float)(i - 4), -1.95f * s + .02f * s * (float)(i & 1), .09f),
               .014f * s + .003f, kRedPaper * (i & 1 ? 1.1f : .85f), 4);
    (void)rng;
}
void orangeTubs(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Two small orange trees in glazed pots, red envelopes tied in the leaves.
    const float h = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    static const Vec3 leafs[3] = { { .05f, .20f, .05f }, { .08f, .27f, .06f }, { .04f, .16f, .05f } };
    for (float e : { -1.0f, 1.0f }) {
        Kit q = k.in(e * h, 0, .32f);
        q.lathe(m, 0, 0, 0, { { .15f, 0 }, { .23f, .14f }, { .22f, .32f }, { .25f, .36f }, { 0, .33f } }, Vec3(.05f, .16f, .34f), 12);
        q.pipe(q[S::Wood], Vec3(0, .3f, 0), Vec3(0, .75f, 0), .025f, kBark, 5);
        for (int i = 0; i < 70; ++i) {
            const float v = 1.0f - 2.0f * ((float)i + .5f) / 70.0f, w = std::sqrt(1.0f - v * v), a = 2.39996f * (float)i;
            const Vec3 d(w * std::sin(a), v, w * std::cos(a));
            fleck(q, m, Vec3(0, .98f, 0) + Vec3(d.x * .29f, d.y * .33f, d.z * .29f), d + Vec3(0, .4f, 0), .070f, rnd(rng) * 3, leafs[i % 3], true);
        }
        for (int i = 0; i < 15; ++i) {
            const float v = 1.0f - 2.0f * ((float)i + .5f) / 15.0f, w = std::sqrt(1.0f - v * v), a = 2.39996f * (float)i + .8f;
            q.ball(m, .31f * w * std::sin(a), .98f + .34f * v, .31f * w * std::cos(a), .042f, .040f, .042f, Vec3(.76f, .30f, .02f), 4, 7);
            if (i % 3 == 0)
                q.box(m, .33f * w * std::sin(a + .5f), .90f + .34f * v, .33f * w * std::cos(a + .5f), .024f, .045f, .004f, kRedPaper,
                      nystreet::Whole);
        }
        q.solid(0, .3f, 0, .24f, .3f, .24f, Surface::Stone);
    }
}
void paperDrift(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // What is left of a string of crackers: torn red paper, thickest where it hung.
    const float r = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i < (int)(r * r * 60); ++i) {
        const Vec3 q = circle(rnd(rng) * 6.28f, r * rnd(rng));
        fleck(k, m, Vec3(q.x, .047f + .012f * rnd(rng), q.z * .7f), Vec3(pick(rng, -.5f, .5f), 1, pick(rng, -.5f, .5f)), pick(rng, .016f, .036f),
              rnd(rng) * 3, i % 7 == 0 ? kGoldPaper : kRedPaper * pick(rng, .7f, 1.25f));
    }
}
void sweetStall(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Under a red roof: steamers, sugared fruit on sticks, masks of a lion, envelopes.
    SimpleMeshData& m = k[S::Plaster];
    const float h = 1.15f;
    const Vec3 cloth_ = kRedPaper;
    table(k, 0, 0, h, .42f, .84f, &cloth_);
    for (float e : { -h, h }) for (float z : { -.42f, .42f }) k.pipe(k[S::Wood], Vec3(e, 0, z), Vec3(e, 2.25f, z), .022f, kWood, 4);
    for (int i = 0; i < 8; ++i) {
        const float x0 = -h - .15f + (2 * h + .3f) * (float)i / 8.0f, x1 = x0 + (2 * h + .3f) / 8.0f;
        const Vec3 c = i & 1 ? kGoldPaper : kRedPaper;
        for (float e : { -1.0f, 1.0f })
            k.sheet(m, Vec3(0, 1, e), Vec3(x0, 2.20f, e * .72f), Vec3(x1, 2.20f, e * .72f), Vec3(x1, 2.58f, 0), Vec3(x0, 2.58f, 0), c, true);
        k.tri(m, Vec3(0, 0, 1), Vec3(x0, 2.20f, .722f), Vec3(x1, 2.20f, .722f), Vec3(.5f * (x0 + x1), 2.02f, .722f), c);
    }
    for (int s = 0; s < 2; ++s) for (int i = 0; i < 3 - s; ++i) {      // bamboo steamers
        const float x = -.85f + .36f * (float)s, y = .85f + .11f * (float)i;
        k.lathe(k[S::Wood], x, y, -.05f, { { .16f, 0 }, { .16f, .095f }, { .145f, .10f }, { 0, .085f } }, Vec3(.60f, .44f, .22f), 12);
        if (i == 2 - s)
            for (int j = 0; j < 5; ++j) {
                const Vec3 q = circle(TWO_PI * (float)j / 5.0f, .085f);
                k.ball(m, x + q.x, y + .115f, -.05f + q.z, .045f, .040f, .045f, kWhite * 1.1f, 4, 7);
            }
    }
    k.lathe(m, .02f, .85f, 0, { { .13f, 0 }, { .10f, .22f }, { 0, .22f } }, kStraw, 9);
    for (int i = 0; i < 9; ++i) {                               // fruit on sticks, stuck in straw
        const Vec3 a = Vec3(.02f, 1.02f, 0) + circle(.7f * (float)i, .06f),
                   d = normalizeSafe(circle(.7f * (float)i, .5f) + Vec3(0, 1, 0), Vec3(0, 1, 0));
        k.pipe(k[S::Wood], a, a + d * .36f, .004f, kWood, 3);
        for (int j = 0; j < 4; ++j) {
            const Vec3 q = a + d * (.17f + .055f * (float)j);
            k.ball(m, q.x, q.y, q.z, .027f, .027f, .027f, Vec3(.60f, .05f, .04f), 4, 6);
        }
    }
    for (int i = 0; i < 3; ++i) {                               // lion masks on a rail
        const float x = -.72f + .72f * (float)i, y = 1.78f;
        const Vec3 c = kSix[(p.seed + (uint32_t)i * 2u) % 6u];
        k.ball(m, x, y, .30f, .13f, .13f, .08f, c, 5, 9);
        for (float e : { -.05f, .05f }) {
            k.ball(m, x + e, y + .035f, .375f, .030f, .030f, .012f, kWhite, 4, 6);
            k.ball(m, x + e, y + .035f, .387f, .012f, .012f, .006f, kDark, 3, 5);
        }
        k.box(m, x, y - .065f, .365f, .075f, .022f, .015f, kDark, nystreet::Front);
        k.box(m, x, y - .055f, .372f, .065f, .008f, .010f, kWhite, nystreet::Front);
        for (int j = 0; j < 9; ++j) {
            const float a = -1.6f + .4f * (float)j;
            k.tri(m, Vec3(0, 0, 1), Vec3(x + .12f * std::sin(a - .15f), y + .12f * std::cos(a - .15f), .32f),
                  Vec3(x + .12f * std::sin(a + .15f), y + .12f * std::cos(a + .15f), .32f),
                  Vec3(x + .19f * std::sin(a), y + .19f * std::cos(a), .30f), kWhite);
        }
    }
    for (int i = 0; i < 10; ++i)
        k.box(m, .42f + .07f * (float)i, .855f, .18f - .30f * (float)(i & 1), .030f, .004f, .05f, i % 3 ? kRedPaper * 1.2f : kGoldPaper,
              nystreet::Whole);
    lantern(k, Vec3(-h, 2.14f, .60f), .13f, .24f, kRedPaper, kLanternLight);
    lantern(k, Vec3(h, 2.14f, .60f), .13f, .24f, kRedPaper, kLanternLight);
    k.lamp(0, 2.0f, .7f, Vec3(1, .45f, .20f), 2.0f, 7);
    k.solid(0, .42f, 0, h, .42f, .42f, Surface::Wood);
    (void)rng;
}
void drumStand(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The great drum the dragon turns to, on a wheeled frame, with sticks across it.
    k.lathe(k[S::Wood], 0, .62f, 0, { { .40f, 0 }, { .48f, .22f }, { .48f, .38f }, { .40f, .60f } }, kRedPaper, 16);
    k.disc(k[S::Plaster], Vec3(0, 1.225f, 0), Vec3(0, 1, 0), .40f, kCream * 1.1f, 16);
    for (float y : { .66f, 1.16f })
        for (int i = 0; i < 16; ++i) {
            const Vec3 q = circle(TWO_PI * (float)i / 16.0f, .415f + (y < 1 ? .02f : 0.0f));
            k.ball(k[S::GoldLeaf], q.x, y, q.z, .015f, .015f, .015f, kGold, 3, 5);
        }
    for (int i = 0; i < 4; ++i) {
        const Vec3 d = circle(HALF_PI * ((float)i + .5f), .52f);
        k.pipe(k[S::Wood], d + Vec3(0, .06f, 0), d * .9f + Vec3(0, .95f, 0), .03f, kWood, 5);
        k.disc(k[S::Metal], d + Vec3(0, .06f, 0), d, .06f, kDark, 8);
    }
    k.pipe(k[S::Wood], Vec3(-.25f, 1.25f, -.1f), Vec3(.22f, 1.25f, .14f), .013f, kWood, 5);
    k.pipe(k[S::Wood], Vec3(-.18f, 1.25f, .18f), Vec3(.28f, 1.27f, -.06f), .013f, kWood, 5);
    k.disc(k[S::GoldLeaf], Vec3(.95f, .72f, 0), Vec3(0, 1, .2f), .20f, kGold, 14);           // cymbals on a box
    k.box(k[S::Wood], .95f, .34f, 0, .24f, .34f, .20f, kRedPaper * .8f);
    k.solid(0, .62f, 0, .5f, .62f, .5f, Surface::Wood);
    k.solid(.95f, .34f, 0, .24f, .34f, .2f, Surface::Wood);
    (void)p; (void)rng;
}

// ---- the last night of the year ------------------------------------------------------------
void ballMast(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On the roof of the house at the head of the square. The ball itself moves, and is a
    // mover (NySeasonsThings.h); here are the mast it slides on, its cage and the sign.
    const float h = p.size.y;
    SimpleMeshData& t = k[S::Metal];
    for (int i = 0; i < 3; ++i) {
        const Vec3 a = circle(2.0944f * (float)i, .55f), b = circle(2.0944f * (float)i, .16f) + Vec3(0, h, 0);
        k.pipe(t, a, b, .05f, kSteel, 5);
    }
    for (int j = 0; j < (int)(h / 1.2f); ++j) {
        const float t0 = 1.2f * (float)j / h, t1 = 1.2f * (float)(j + 1) / h;
        for (int i = 0; i < 3; ++i) {
            const Vec3 a = circle(2.0944f * (float)i, lerpf(.55f, .16f, t0)) + Vec3(0, 1.2f * (float)j, 0),
                       b = circle(2.0944f * (float)(i + 1), lerpf(.55f, .16f, t1)) + Vec3(0, 1.2f * (float)(j + 1), 0);
            k.pipe(t, a, b, .022f, kSteel, 4);
        }
    }
    for (int i = 0; i < 3; ++i) {
        const Vec3 a = circle(2.0944f * (float)i + 1.05f, 2.6f);
        k.pipe(t, a, Vec3(0, h * .7f, 0), .012f, kSteel, 3);
        k.box(k[S::Stone], a.x, .12f, a.z, .2f, .12f, .2f, Vec3(.4f, .39f, .37f));
    }
    bulb(k, Vec3(0, h + .15f, 0), .10f, kRedLight);
    // Rows of lamps up the mast, so that it is seen when the ball is down.
    for (int j = 2; j < (int)(h * 2); ++j) {
        const float y = .5f * (float)j, r = lerpf(.58f, .18f, y / h);
        for (int i = 0; i < 3; ++i) {
            const Vec3 q = circle(2.0944f * (float)i, r);
            bulb(k, Vec3(q.x, y, q.z), .045f, j & 1 ? kCool : kGoldLight);
        }
    }
    (void)rng;
}
void yearFigures(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Four figures as tall as a man, made of lamps: the year that begins, counted from the
    // town's own founding, so that no calendar outside it is meant. size.x half their width.
    char s[8];
    std::snprintf(s, sizeof s, "%d", 301 + seasonYear(buildDay()) + (seasonYearDay(buildDay()) > 180 ? 1 : 0));
    const float high = p.size.y;
    k.box(k[S::Ironwork], 0, high * .5f + .25f, -.06f, p.size.x, high * .5f + .22f, .05f, kIron, nystreet::Whole);
    words(k, k.glow(), s, Vec3(0, high * .5f + .25f, .01f), high, kGoldLight, p.size.x * 1.85f, false, .13f);
    const int n = (int)(p.size.x * 2 / .28f);
    for (int i = 0; i <= n; ++i)
        for (float y : { .05f, high + .45f }) bulb(k, Vec3(-p.size.x + 2 * p.size.x * (float)i / (float)n, y, .02f), .045f, i & 1 ? kWarm : kCool);
    for (float e : { -.7f, .7f }) k.pipe(k[S::Ironwork], Vec3(e * p.size.x, 0, -.8f), Vec3(e * p.size.x, high, -.1f), .03f, kIron, 4);
    k.lamp(0, high * .5f, 1.5f, Vec3(1, .72f, .35f), 4, 14);
    (void)rng;
}
void nightPens(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Steel barriers in a row along x, the kind that hook into one another.
    const float h = p.size.x;
    SimpleMeshData& t = k[S::Metal];
    const int n = std::max(1, (int)std::lround(h * 2 / 2.3f));
    const float w = 2 * h / (float)n;
    for (int i = 0; i < n; ++i) {
        const float x = -h + w * ((float)i + .5f), a = .5f * w - .05f;
        for (float y : { .18f, 1.05f }) k.pipe(t, Vec3(x - a, y, 0), Vec3(x + a, y, 0), .020f, kSteel, 5);
        for (float e : { -a, a }) {
            k.pipe(t, Vec3(x + e, .02f, 0), Vec3(x + e, 1.05f, 0), .020f, kSteel, 5);
            k.box(t, x + e * .8f, .02f, 0, .03f, .015f, .30f, kSteel, nystreet::Whole);
        }
        for (int j = 1; j < 12; ++j)
            k.pipe(t, Vec3(x - a + 2 * a * (float)j / 12.0f, .18f, 0), Vec3(x - a + 2 * a * (float)j / 12.0f, 1.05f, 0), .008f, kSteel, 3);
        k.solid(x, .53f, 0, a, .53f, .06f);
        if (i % 2 == 0) {
            k.box(k[S::Plaster], x, .70f, .028f, .42f, .16f, .004f, kThree[2], nystreet::Front | nystreet::Back);
            words(k, k[S::Moulded], "KEEP THIS WAY CLEAR", Vec3(x, .70f, .033f), .06f, kWhite, .78f);
        }
    }
    (void)rng;
}
void partyStall(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A barrow of paper hats, horns, spectacles in the shape of stars, and light sticks.
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 c(.10f, .05f, .22f);
    table(k, 0, 0, .95f, .38f, .85f, &c);
    for (int i = 0; i < 14; ++i) {
        const float x = -.84f + .13f * (float)i;
        k.lathe(m, x, .857f, .20f - .16f * (float)(i % 2), { { .055f, 0 }, { 0, .20f } }, kSix[i % 6] * 1.2f, 8);
        k.ball(m, x, 1.06f, .20f - .16f * (float)(i % 2), .018f, .018f, .018f, kGoldPaper, 3, 5);
    }
    for (int i = 0; i < 9; ++i) k.lathe(m, -.7f + .17f * (float)i, .862f, -.22f, { { .012f, 0 }, { .030f, .22f } }, i & 1 ? kSilver : kGoldPaper, 6);
    for (float e : { -.9f, .9f }) k.pipe(k[S::Ironwork], Vec3(e, 0, -.36f), Vec3(e, 2.15f, -.36f), .018f, kIron, 5);
    k.pipe(k[S::Ironwork], Vec3(-.9f, 2.13f, -.36f), Vec3(.9f, 2.13f, -.36f), .014f, kIron, 5);
    for (int i = 0; i < 8; ++i) {
        const float x = -.78f + .22f * (float)i;
        star(k, k.glow(), Vec3(x, 1.90f, -.33f), .085f, .45f, 5, .012f, partyBulb(i));
        k.pipe(k[S::Metal], Vec3(x, 1.98f, -.33f), Vec3(x, 2.13f, -.36f), .003f, kDark, 3);
    }
    for (int i = 0; i < 6; ++i)
        k.pipe(k.glow(), Vec3(-.6f + .24f * (float)i, 1.30f, -.34f), Vec3(-.55f + .24f * (float)i, 1.62f, -.34f), .011f, partyBulb(i + 2), 5);
    k.box(m, 0, .46f, .445f, .66f, .11f, .006f, kGoldPaper, nystreet::Front);
    words(k, m, "HATS AND HORNS", Vec3(0, .46f, .4535f), .12f, c, 1.1f);
    k.solid(0, .43f, 0, .95f, .43f, .38f, Surface::Wood);
    k.lamp(0, 1.8f, .3f, Vec3(1, .6f, .8f), 1.2f, 5);
    (void)p; (void)rng;
}

const Maker table_[] = {
    { SeasonItem::LanternString, "string of lanterns", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y - 1.75f, .4f, -.36f, .36f),
      lanternString },
    { SeasonItem::LanternPair, "pair of lanterns", SeasonLayer::Small, false, false, PM_ROOM(-s.x - .22f, s.x + .22f, -1.65f, .2f, 0, .62f),
      lanternPair },
    { SeasonItem::KnotBanner, "red knot", SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, -s.x * 2.0f, s.x, 0, .2f), knotBanner },
    { SeasonItem::OrangeTubs, "orange trees", SeasonLayer::Small, true, false, PM_ROOM(-s.x - .36f, s.x + .36f, 0, 1.4f, 0, .68f), orangeTubs },
    { SeasonItem::PaperDrift, "red paper", SeasonLayer::Fallen, false, true, PM_ROOM(-s.x, s.x, 0, .08f, -s.x, s.x), paperDrift },
    { SeasonItem::SweetStall, "new year stall", SeasonLayer::Stand, true, false, PM_ROOM(-1.32f, 1.32f, 0, 2.6f, -1.1f, .75f), sweetStall },
    { SeasonItem::DrumStand, "great drum", SeasonLayer::Small, true, false, PM_ROOM(-.6f, 1.25f, 0, 1.3f, -1.1f, .6f), drumStand },
    { SeasonItem::BallMast, "mast of the ball", SeasonLayer::Tall, true, false, PM_ROOM(-2.8f, 2.8f, 0, s.y + .4f, -2.8f, 2.8f), ballMast },
    { SeasonItem::YearFigures, "figures of the year", SeasonLayer::Tall, true, false, PM_ROOM(-s.x, s.x, 0, s.y + .5f, -.85f, .1f), yearFigures },
    { SeasonItem::NightPens, "barriers", SeasonLayer::Small, true, true, PM_ROOM(-s.x, s.x, 0, 1.1f, -.32f, .32f), nightPens },
    { SeasonItem::PartyStall, "hats and horns", SeasonLayer::Small, true, false, PM_ROOM(-1.0f, 1.0f, 0, 2.2f, -1.1f, .42f), partyStall },
};
} // namespace
Makers feastMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
