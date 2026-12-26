// Summer in a harbour town: what people carry out of their flats when it is too hot in
// them. Water in the gutter, parasols, pools on roofs, tables down the pavement; and the
// two weeks that have colours of their own: six for a march, three for Founding Day.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
const Vec3 kWaterBlue(.10f, .34f, .44f), kCanvas(.66f, .60f, .48f);

void hoopOf(Kit& k, SimpleMeshData& m, const Vec3& c, float r, float thick, const Vec3& a, const Vec3& b,
            int sides = 12) { // a rubber ring lying flat
    for (int i = 0; i < sides; ++i) {
        const float a0 = TWO_PI * (float)i / (float)sides, a1 = TWO_PI * (float)(i + 1) / (float)sides;
        k.pipe(m, c + circle(a0, r), c + circle(a1, r), thick, i % 4 < 2 ? a : b, 6);
    }
}
void canopy(Kit& k, float x, float z, float r, float y, float rise, const Vec3& a, const Vec3& b, int sides = 8) {
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i < sides; ++i) {
        const Vec3 p = circle(TWO_PI * ((float)i - .5f) / (float)sides, r) + Vec3(x, y, z),
                   q = circle(TWO_PI * ((float)i + .5f) / (float)sides, r) + Vec3(x, y, z), t(x, y + rise, z), o = mid(p, q) - Vec3(x, y - r, z);
        const Vec3 c = i & 1 ? b : a;
        k.tri(m, o, p, q, t, c);
        k.tri(m, -o, p, q, t, c * .55f);
        k.sheet(m, mid(p, q) - Vec3(x, y, z), p, q, q - Vec3(0, .16f, 0), p - Vec3(0, .16f, 0), c * .92f, true);
    }
}

// ---- in the street ------------------------------------------------------------------------
void hydrantOpen(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The cap is off and a sprinkler plate on: the fan of water that a hot street stands in.
    // Water is glass-bright sheets and drops; the spray's life is in NySeasonsLife's puffs.
    SimpleMeshData &w = k[S::Metal], &m = k[S::Plaster]; const Vec3 wet(.52f, .64f, .70f);
    k.lathe(w, 0, .52f, .19f, { { .085f, 0 }, { .085f, .09f }, { 0, .09f } }, kSteel, 9);
    const int n = 13;
    for (int i = 0; i < n; ++i) {
        const float a = -.95f + 1.9f * (float)i / (float)(n - 1), v = pick(rng, 3.6f, 4.4f), up = pick(rng, 2.5f, 3.2f);
        Vec3 was(0, .58f, .24f);
        const Vec3 side = Vec3(std::cos(a), 0, -std::sin(a));
        for (int j = 1; j <= 7; ++j) {
            const float t = .115f * (float)j;
            const Vec3 c = Vec3(std::sin(a) * v * t, .58f + up * t - 4.9f * t * t, .24f + std::cos(a) * v * t);
            if (c.y < .04f) break;
            const float r = .012f + .015f * (float)j;
            k.sheet(w, Vec3(0, .5f, 1), was - side * (r - .015f), was + side * (r - .015f), c + side * r, c - side * r, wet, true);
            was = c;
            if (j > 2)
                for (int q = 0; q < 3; ++q)
                    k.ball(w, c.x + pick(rng, -.15f, .15f), c.y + pick(rng, -.12f, .12f), c.z + pick(rng, -.15f, .15f), .014f, .018f, .014f,
                           wet * 1.1f, 2, 4);
        }
    }
    const float x = p.size.x;                                        // the lake it makes, down the gutter
    k.sheet(w, Vec3(0, 1, 0), Vec3(-x, .047f, .55f), Vec3(x * .9f, .047f, .50f), Vec3(x * .7f, .047f, 3.3f), Vec3(-x * .8f, .047f, 3.5f),
            Vec3(.10f, .13f, .15f));
    k.sheet(w, Vec3(0, 1, 0), Vec3(x * .8f, .048f, .55f), Vec3(x * 2.2f, .048f, .55f), Vec3(x * 2.0f, .048f, .95f), Vec3(x * .8f, .048f, 1.6f),
            Vec3(.10f, .13f, .15f));
    k.lathe(w, .55f, 0, -.25f, { { .13f, 0 }, { .16f, .24f }, { .15f, .24f }, { 0, .20f } }, kSix[p.seed % 6u], 9);
    hoopOf(k, m, Vec3(-1.4f, .06f, 1.9f), .26f, .065f, kWhite, kRibbon);
    k.ball(m, 1.2f, .13f, 2.3f, .13f, .13f, .13f, kSix[(p.seed >> 3) % 6u], 5, 8);
}
void cafeParasol(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    static const Vec3 a[5] = { { .60f, .10f, .07f }, { .06f, .24f, .16f }, { .07f, .20f, .42f }, { .72f, .46f, .06f }, { .64f, .60f, .50f } };
    const Vec3 c = a[p.seed % 5u];
    SimpleMeshData& t = k[S::Metal];
    k.lathe(k[S::Stone], 0, 0, 0, { { .26f, 0 }, { .24f, .08f }, { .05f, .10f } }, Vec3(.40f, .39f, .37f), 10);
    k.pipe(t, Vec3(0, .08f, 0), Vec3(0, 2.62f, 0), .022f, kWhite, 6);
    canopy(k, 0, 0, 1.22f, 2.16f, .46f, c, (p.seed & 8) ? kCanvas : c * 1.15f);
    k.disc(t, Vec3(0, .74f, 0), Vec3(0, 1, 0), .36f, kSilver, 14); k.disc(t, Vec3(0, .72f, 0), Vec3(0, -1, 0), .36f, kDark, 14);
    for (float e : { -1.0f, 1.0f }) {                                 // two folding chairs, pushed back
        Kit q = k.in(e * .72f, 0, pick(rng, -.14f, .14f), -e * HALF_PI + pick(rng, -.3f, .3f));
        for (float x : { -.19f, .19f }) {
            q.pipe(t, Vec3(x, 0, .18f), Vec3(x, .86f, -.22f), .011f, kDark, 4);
            q.pipe(t, Vec3(x, 0, -.20f), Vec3(x, .46f, .17f), .011f, kDark, 4);
        }
        for (int i = 0; i < 4; ++i) q.box(q[S::Wood], 0, .455f, -.13f + .095f * (float)i, .20f, .009f, .038f, c * .9f, nystreet::Whole);
        for (int i = 0; i < 2; ++i)
            q.box(q[S::Wood], 0, .70f + .11f * (float)i, -.155f - .045f * (float)i, .20f, .04f, .008f, c * .9f, nystreet::Whole);
    }
    for (int i = 0; i < 2; ++i) {
        const float x = i ? .16f : -.15f;
        k.lathe(t, x, .745f, .05f - .1f * (float)i, { { .028f, 0 }, { .036f, .13f }, { .034f, .13f }, { 0, .10f } },
                i ? Vec3(.62f, .40f, .06f) : Vec3(.58f, .16f, .14f), 8);
        k.pipe(k[S::Moulded], Vec3(x, .80f, .05f - .1f * (float)i), Vec3(x + .03f, .95f, .06f - .1f * (float)i), .004f, kWhite, 3);
    }
    k.solid(0, .4f, 0, .34f, .4f, .34f);
}
void iceVan(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Parked at the kerb with its hatch to the pavement. Nose along +x, hatch at +z. The bell
    // on its roof plays nothing by a name anybody owns.
    SimpleMeshData &m = k[S::Plaster], &t = k[S::Metal];
    const Vec3 body(.72f, .68f, .58f), band = p.seed & 1 ? Vec3(.70f, .32f, .40f) : Vec3(.22f, .48f, .52f);
    const float w = .98f;
    k.box(m, -.45f, 1.55f, 0, 2.05f, 1.0f, w, body);
    k.box(m, -.45f, .62f, 0, 2.05f, .16f, w + .012f, band);
    k.box(m, -.45f, 2.50f, 0, 2.09f, .06f, w + .03f, band, nystreet::Whole);
    // The nose: bonnet, screen, lamps.
    k.sheet(m, Vec3(1, .3f, 0), Vec3(2.42f, .45f, -w * .94f), Vec3(2.42f, .45f, w * .94f), Vec3(2.32f, 1.22f, w * .92f),
            Vec3(2.32f, 1.22f, -w * .92f), body);
    k.sheet(m, Vec3(.4f, 1, 0), Vec3(2.32f, 1.22f, -w * .92f), Vec3(2.32f, 1.22f, w * .92f), Vec3(1.98f, 1.34f, w * .94f),
            Vec3(1.98f, 1.34f, -w * .94f), body * 1.05f);
    k.sheet(t, Vec3(1, .3f, 0), Vec3(1.98f, 1.34f, -w * .92f), Vec3(1.98f, 1.34f, w * .92f), Vec3(1.62f, 2.32f, w * .88f),
            Vec3(1.62f, 2.32f, -w * .88f), Vec3(.04f, .06f, .075f));
    for (float e : { -1.0f, 1.0f }) {
        k.sheet(m, Vec3(0, 0, e), Vec3(1.60f, .45f, e * w), Vec3(2.42f, .45f, e * w * .94f), Vec3(2.32f, 1.22f, e * w * .92f),
                Vec3(1.60f, 1.34f, e * w), body);
        k.tri(m, Vec3(0, 0, e), Vec3(1.60f, 1.30f, e * w), Vec3(1.98f, 1.34f, e * w * .94f), Vec3(1.60f, 2.4f, e * w * .92f), body);
        k.disc(k.glow(), Vec3(2.41f, .78f, e * .70f), Vec3(1, 0, 0), .11f, kWarm, 9);
        k.hoop(t, Vec3(2.415f, .78f, e * .70f), Vec3(1, 0, 0), .11f, .14f, kSilver, 10);
        for (float x : { -1.55f, 1.45f }) {
            k.disc(m, Vec3(x, .34f, e * (w + .015f)), Vec3(0, 0, e), .34f, kDark, 12);
            k.disc(t, Vec3(x, .34f, e * (w + .022f)), Vec3(0, 0, e), .19f, kSilver, 10);
        }
    }
    k.box(t, 2.44f, .42f, 0, .05f, .07f, w * .96f, kSilver, nystreet::Whole);
    // The hatch, with a flap up over it and everything one can have painted beside it.
    k.box(m, -.55f, 1.75f, w + .005f, 1.05f, .45f, .006f, Vec3(.05f, .045f, .04f), nystreet::Front);
    k.box(t, -.55f, 1.28f, w + .13f, 1.12f, .02f, .15f, kSilver, nystreet::Whole);
    for (int i = 0; i < 8; ++i) {
        const float a = -1.67f + .28f * (float)i;
        k.sheet(m, Vec3(0, 1, .5f), Vec3(a, 2.24f, w + .02f), Vec3(a + .28f, 2.24f, w + .02f), Vec3(a + .28f, 2.02f, w + .85f),
                Vec3(a, 2.02f, w + .85f), i & 1 ? kWhite : band, true);
    }
    for (int i = 0; i < 6; ++i) {
        const float x = 1.02f, y = 1.95f - .20f * (float)(i / 2), z = w + .012f, q = x + .24f * (float)(i % 2) - .30f;
        const Vec3 c = kSix[i] * 1.2f;
        k.tri(m, Vec3(0, 0, 1), Vec3(q - .045f, y, z), Vec3(q + .045f, y, z), Vec3(q, y - .11f, z), Vec3(.50f, .32f, .13f));
        k.disc(m, Vec3(q, y + .025f, z + .001f), Vec3(0, 0, 1), .05f, c, 9);
    }
    words(k, m, "HARBOUR ICES", Vec3(-.55f, 1.03f, w + .014f), .19f, band * .8f, 2.4f);
    words(k, m, "HARBOUR ICES", Vec3(-.45f, 1.55f, -w - .014f), .30f, band * .8f, 3.4f, true);
    k.ball(k.glow(), -.8f, 2.03f, w - .1f, .05f, .05f, .03f, kWarm, 3, 6);
    // On the roof a cone taller than a child.
    k.lathe(m, .9f, 2.55f, 0, { { .04f, 0 }, { .26f, .62f }, { .28f, .62f }, { .28f, .68f } }, Vec3(.52f, .33f, .13f), 11);
    k.ball(m, .9f, 3.34f, 0, .27f, .24f, .27f, Vec3(.74f, .48f, .54f), 6, 11);
    k.lathe(m, .9f, 3.50f, 0, { { .20f, 0 }, { .14f, .10f }, { 0, .24f } }, kWhite, 9);
    k.ball(m, .9f, 3.76f, 0, .06f, .06f, .06f, kRibbon, 4, 7);
    k.solid(0, 1.2f, 0, 2.45f, 1.2f, w); k.lamp(-.5f, 1.95f, w + .8f, Vec3(1, .85f, .65f), 1.8f, 6); (void)rng;
}
void lemonTable(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const Vec3 c(.74f, .60f, .12f); table(k, 0, 0, .60f, .33f, .62f, &c); SimpleMeshData& m = k[S::Plaster];
    k.lathe(k[S::Metal], -.28f, .63f, 0, { { .09f, 0 }, { .11f, .24f }, { .10f, .25f } }, Vec3(.55f, .60f, .56f), 10);
    k.lathe(m, -.28f, .632f, 0, { { .095f, 0 }, { .105f, .17f }, { 0, .17f } }, Vec3(.74f, .66f, .20f), 10);
    for (int i = 0; i < 5; ++i)
        k.lathe(m, .02f + .10f * (float)i, .626f, .14f - .22f * (float)(i & 1), { { .026f, 0 }, { .034f, .09f }, { .032f, .09f }, { 0, .06f } },
                i & 1 ? kRibbon : kWhite, 7);
    for (int i = 0; i < 7; ++i)
        k.ball(m, .36f + .06f * (float)(i % 3), .66f + .04f * (float)(i / 5), -.06f + .07f * (float)((i / 3) % 2), .034f, .030f, .030f,
               Vec3(.76f, .60f, .06f), 3, 6);
    k.box(m, 0, .36f, .355f, .46f, .16f, .008f, kWhite, nystreet::Whole);
    static const char* const says[3] = { "LEMONADE 1", "ICE COLD", "SAVING FOR A DOG" };
    words(k, m, says[p.seed % 3u], Vec3(0, .40f, .365f), .10f, Vec3(.10f, .24f, .52f), .82f);
    words(k, m, p.seed & 4 ? "PAY WHAT YOU LIKE" : "ALL REAL LEMONS", Vec3(0, .27f, .365f), .05f, kRibbon, .80f);
    canopy(k, .1f, -.30f, .85f, 1.75f, .34f, c, kWhite); k.pipe(k[S::Enamel], Vec3(.1f, 0, -.42f), Vec3(.1f, 2.1f, -.30f), .017f, kWhite, 5);
    for (float e : { -.35f, .40f }) { k.lathe(m, e, 0, -.62f, { { .15f, 0 }, { .12f, .36f }, { 0, .36f } }, kSix[(p.seed + (e > 0)) % 6u], 9); }
    k.solid(0, .32f, 0, .6f, .32f, .34f, Surface::Wood);
    (void)rng;
}
void paddlePool(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float r = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 a = kSix[p.seed % 6u] * 1.3f;
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 16; ++i)
            k.pipe(m, circle(TWO_PI * (float)i / 16.0f, r) + Vec3(0, .07f + .11f * (float)j, 0),
                   circle(TWO_PI * (float)(i + 1) / 16.0f, r) + Vec3(0, .07f + .11f * (float)j, 0), .062f, j == 1 ? kWhite : a, 6);
    k.disc(k[S::Metal], Vec3(0, .24f, 0), Vec3(0, 1, 0), r, kWaterBlue * 1.3f, 16);
    hoopOf(k, m, Vec3(r * .25f, .27f, -r * .2f), .17f, .045f, kWhite, a);
    k.ball(m, -r * .4f, .29f, r * .2f, .055f, .05f, .075f, Vec3(.76f, .58f, .06f), 4, 7);
    k.ball(m, -r * .4f, .355f, r * .2f + .05f, .034f, .034f, .034f, Vec3(.76f, .58f, .06f), 4, 6);
    std::vector<Vec3> hose = {
        { r + .05f, .30f, 0 }, { r + .25f, .05f, .1f }, { r + .55f, .02f, -.15f }, { r + .75f, .02f, -.5f }, { r + .6f, .02f, -.9f }
    };
    for (size_t i = 0; i + 1 < hose.size(); ++i) k.pipe(m, hose[i], hose[i + 1], .013f, Vec3(.05f, .30f, .12f), 4);
    k.box(m, -r - .32f, .012f, .1f, .26f, .010f, .45f, kSix[(p.seed >> 3) % 6u], nystreet::Whole);
    k.solid(0, .17f, 0, r, .17f, r, Surface::Wood);
    (void)rng;
}
void deckChair(Kit& k, const Vec3& a, const Vec3& b) {
    for (float e : { -.29f, .29f }) {
        k.pipe(k[S::Wood], Vec3(e, 0, .52f), Vec3(e, .92f, -.42f), .017f, kWood, 4);
        k.pipe(k[S::Wood], Vec3(e, 0, -.40f), Vec3(e, .40f, .42f), .017f, kWood, 4);
    }
    k.pipe(k[S::Wood], Vec3(-.29f, .92f, -.42f), Vec3(.29f, .92f, -.42f), .017f, kWood, 4); Vec3 was(0, .90f, -.41f);
    for (int i = 1; i <= 5; ++i) {
        const float t = (float)i / 5.0f;
        const Vec3 c(0, lerpf(.90f, .39f, t) - .24f * std::sin(PI * t), lerpf(-.41f, .42f, t));
        for (int s = 0; s < 4; ++s) {
            const float x0 = -.26f + .13f * (float)s;
            k.sheet(k[S::Plaster], Vec3(0, 1, .4f), Vec3(x0, was.y, was.z), Vec3(x0 + .13f, was.y, was.z), Vec3(x0 + .13f, c.y, c.z),
                    Vec3(x0, c.y, c.z), s & 1 ? a : b, true);
        }
        was = c;
    }
}
void deckChairs(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const int n = std::max(1, (int)(p.size.x * 2 / .95f));
    for (int i = 0; i < n; ++i) {
        Kit q = k.in(-p.size.x + .48f + .95f * (float)i, 0, pick(rng, -.08f, .08f), pick(rng, -.25f, .25f));
        deckChair(q, kSix[(p.seed + (uint32_t)i) % 6u], kWhite);
    }
    k.box(k[S::Plaster], p.size.x + .05f, .17f, .1f, .22f, .16f, .16f, Vec3(.08f, .25f, .46f), nystreet::Whole);
    k.box(k[S::Moulded], p.size.x + .05f, .35f, .1f, .23f, .025f, .17f, kWhite, nystreet::Whole); // the cool box
}

// ---- on roofs --------------------------------------------------------------------------------
void roofPool(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A round metal-walled pool that no landlord has been told about, with a ladder, a deck
    // of pallets and a string of lamps. size.x its radius.
    const float r = p.size.x; SimpleMeshData &m = k[S::Plaster], &t = k[S::Metal]; const int n = 18;
    for (int i = 0; i < n; ++i) {
        const Vec3 a = circle(TWO_PI * (float)i / (float)n, r), b = circle(TWO_PI * (float)(i + 1) / (float)n, r), u(0, 1.05f, 0);
        k.sheet(m, a + b, a, b, b + u, a + u, i & 1 ? Vec3(.40f, .52f, .58f) : Vec3(.62f, .66f, .66f));
        k.sheet(m, -(a + b), a + Vec3(0, .8f, 0), b + Vec3(0, .8f, 0), b + u, a + u, Vec3(.20f, .46f, .56f));
        k.pipe(t, a + u, b + u, .035f, kWhite, 5);
        k.pipe(t, a, a + u, .025f, kWhite, 4);
    }
    k.disc(t, Vec3(0, .90f, 0), Vec3(0, 1, 0), r, kWaterBlue * 1.4f, n);
    hoopOf(k, m, Vec3(r * .3f, .93f, r * .25f), .34f, .09f, Vec3(.74f, .40f, .46f), kWhite);
    hoopOf(k, m, Vec3(-r * .45f, .93f, -r * .2f), .30f, .08f, Vec3(.70f, .54f, .10f), kWhite);
    for (float x : { -.24f, .24f }) {
        k.pipe(t, Vec3(x, 0, r + .55f), Vec3(x, 1.75f, r + .04f), .02f, kSilver, 5);
        k.pipe(t, Vec3(x, 1.75f, r + .04f), Vec3(x, .8f, r - .14f), .02f, kSilver, 5);
    }
    for (int i = 1; i < 5; ++i) k.box(t, 0, .26f * (float)i, r + .55f - .076f * (float)i * 2.0f, .24f, .012f, .05f, kSilver, nystreet::Whole);
    for (int i = 0; i < 2; ++i) {
        const Vec3 a = circle(2.4f + 1.5f * (float)i, r + .35f);
        Kit q = k.in(a.x, 0, a.z, 2.4f + 1.5f * (float)i);
        q.pipe(t, Vec3(0, 0, 0), Vec3(0, 2.6f, 0), .022f, kIron, 5);
    }
    const Vec3 a = circle(2.4f, r + .35f) + Vec3(0, 2.6f, 0), b = circle(3.9f, r + .35f) + Vec3(0, 2.6f, 0);
    const std::vector<Vec3> l = hanging(a, b, .35f, 8);
    wire(k, l, .006f, kDark);
    bulbs(k, l, .3f, .035f, 2);
    k.solid(0, .52f, 0, r * .92f, .52f, r * .92f); (void)rng;
}
void roofLounge(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Two loungers, a towel, a carpet of false grass, palms in tubs that have come by van.
    SimpleMeshData& m = k[S::Plaster]; k.box(m, 0, .012f, 0, 1.75f, .012f, 1.2f, Vec3(.10f, .30f, .08f), nystreet::Whole);
    for (float e : { -.72f, .72f }) {
        Kit q = k.in(e, .02f, .05f, pick(rng, -.1f, .1f));
        const Vec3 c = kSix[dice(rng, 6)];
        for (float x : { -.30f, .30f }) {
            q.box(q[S::Wood], x, .28f, .2f, .025f, .025f, .75f, kWood, nystreet::Whole);
            for (float z : { -.45f, .88f }) q.box(q[S::Wood], x, .13f, z, .025f, .13f, .025f, kWood);
        }
        q.sheet(m, Vec3(0, 1, 0), Vec3(-.28f, .36f, -.42f), Vec3(.28f, .36f, -.42f), Vec3(.28f, .36f, .92f), Vec3(-.28f, .36f, .92f), c, true);
        q.sheet(m, Vec3(0, 1, 1), Vec3(-.28f, .36f, -.42f), Vec3(.28f, .36f, -.42f), Vec3(.28f, .82f, -.88f), Vec3(-.28f, .82f, -.88f), c, true);
        q.box(m, 0, .82f, -.84f, .22f, .06f, .07f, kWhite, nystreet::Whole);
        q.box(m, 0, .372f, .45f, .285f, .008f, .28f, kWhite, nystreet::Whole);
    }
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 t(e * 1.55f, 0, -.95f);
        k.lathe(m, t.x, 0, t.z, { { .19f, 0 }, { .24f, .36f }, { 0, .33f } }, Vec3(.38f, .16f, .09f), 9);
        k.pipe(k[S::Wood], t + Vec3(0, .3f, 0), t + Vec3(.06f, 1.65f, 0), .045f, Vec3(.26f, .18f, .11f), 6);
        for (int i = 0; i < 9; ++i) {
            const Vec3 d = circle(TWO_PI * (float)i / 9.0f + rnd(rng) * .3f, 1), s(d.z * .11f, 0, -d.x * .11f), a = t + Vec3(.06f, 1.65f, 0),
                       b = a + d * .45f + Vec3(0, .22f, 0), c = a + d * .95f - Vec3(0, .14f, 0);
            k.sheet(m, Vec3(0, 1, 0), a, b - s, b + s, a, kFirTip * 1.2f, true);
            k.tri(m, Vec3(0, 1, 0), b - s, b + s, c, kFirTip * 1.4f);
            k.tri(m, Vec3(0, -1, 0), b - s, b + s, c, kFirTip * .7f);
        }
    }
    canopy(k, 0, -.3f, 1.15f, 2.05f, .42f, kSix[p.seed % 6u], kWhite);
    k.pipe(k[S::Enamel], Vec3(0, 0, -.3f), Vec3(0, 2.4f, -.3f), .022f, kWhite, 6);
    k.solid(0, .2f, .2f, 1.05f, .2f, .8f, Surface::Wood);
}
void grill(Kit& k, uint32_t& rng) {
    // Half an oil drum on legs, burning; what lies on it is counted by those who wait.
    SimpleMeshData& t = k[S::Metal]; const float r = .27f, h = .46f; const int n = 7;
    for (int i = 0; i < n; ++i) {
        const float a = PI * (float)i / (float)n, b = PI * (float)(i + 1) / (float)n;
        const Vec3 p(0, .86f - r * std::sin(a), r * std::cos(a)), q(0, .86f - r * std::sin(b), r * std::cos(b)), x(h, 0, 0);
        k.sheet(t, mid(p, q) - Vec3(0, .86f, 0), p - x, p + x, q + x, q - x, Vec3(.07f, .065f, .06f), true);
        for (float e : { -1.0f, 1.0f }) k.tri(t, Vec3(e, 0, 0), Vec3(e * h, .86f, 0), p + x * e, q + x * e, Vec3(.06f, .055f, .05f));
    }
    for (float e : { -.36f, .36f }) for (float z : { -.2f, .2f }) k.pipe(t, Vec3(e, 0, z * 1.4f), Vec3(e, .68f, z), .016f, kIron, 4);
    k.sheet(k.glow(), Vec3(0, 1, 0), Vec3(-h + .02f, .79f, -r + .04f), Vec3(h - .02f, .79f, -r + .04f), Vec3(h - .02f, .79f, r - .04f),
            Vec3(-h + .02f, .79f, r - .04f), kRedLight * .8f);
    for (int i = 0; i < 15; ++i)
        k.pipe(t, Vec3(-h + .03f + .061f * (float)i, .865f, -r), Vec3(-h + .03f + .061f * (float)i, .865f, r), .005f, kSteel, 3);
    for (int i = 0; i < 6; ++i) {
        const float x = -.35f + .14f * (float)i;
        if (i & 1) k.pipe(k[S::Plaster], Vec3(x, .885f, -.14f), Vec3(x + .02f, .885f, .06f), .017f, Vec3(.36f, .11f, .05f), 6);
        else k.lathe(k[S::Plaster], x, .872f, pick(rng, -.08f, .10f), { { .052f, 0 }, { .055f, .018f }, { 0, .024f } }, Vec3(.17f, .085f, .045f), 9);
    }
}
void roofGrill(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    Kit g = k.in(-.6f, 0, 0);
    grill(g, rng);
    const Vec3 c = kSix[p.seed % 6u];
    table(k, .95f, -.1f, .55f, .34f, .74f, &c);
    for (int i = 0; i < 6; ++i)
        k.lathe(k[S::Metal], .60f + .13f * (float)i, .745f, pick(rng, -.25f, .1f),
                { { .027f, 0 }, { .027f, .15f }, { .010f, .19f }, { .010f, .23f } }, i & 1 ? Vec3(.05f, .16f, .07f) : Vec3(.22f, .10f, .03f), 7);
    k.lathe(k[S::Moulded], 1.25f, .745f, .08f, { { .08f, 0 }, { .13f, .07f }, { 0, .05f } }, kWhite, 10);
    for (float e : { -1.7f, 1.8f }) k.pipe(k[S::Ironwork], Vec3(e, 0, -.6f), Vec3(e, 2.5f, -.6f), .020f, kIron, 5);
    const std::vector<Vec3> l = hanging(Vec3(-1.7f, 2.45f, -.6f), Vec3(1.8f, 2.45f, -.6f), .3f, 9);
    wire(k, l, .006f, kDark);
    bulbs(k, l, .30f, .036f, 0);
    Kit q = k.in(.5f, 0, .95f, PI);
    deckChair(q, kWhite, c);
    Kit s = k.in(1.4f, 0, 1.0f, PI + .3f);
    deckChair(s, c, kWhite);
    k.solid(-.6f, .43f, 0, .48f, .43f, .3f);
    k.solid(.95f, .37f, -.1f, .55f, .37f, .34f, Surface::Wood);
    k.lamp(0, 2.1f, 0, Vec3(1, .74f, .42f), 1.8f, 7);
}
void windowFan(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A box fan, or a cooling box that drips, held in the open sash by a plank.
    const float h = std::min(p.size.x * .8f, .30f); SimpleMeshData &m = k[S::Plaster], &t = k[S::Metal];
    if (p.seed & 1) {
        k.box(m, 0, .19f, .19f, h, .19f, .19f, Vec3(.56f, .54f, .48f), nystreet::Whole);
        for (int i = 0; i < 7; ++i) k.box(m, 0, .07f + .042f * (float)i, .383f, h * .86f, .010f, .004f, kDark, nystreet::Front);
        for (float e : { -h * .7f, h * .7f }) k.pipe(t, Vec3(e, -.02f, .34f), Vec3(e, -.28f, .02f), .011f, kIron, 4);
        k.pipe(t, Vec3(h * .5f, 0, .3f), Vec3(h * .5f, -.05f, .3f), .004f, kSilver, 3);
    } else {
        k.box(m, 0, .25f, .07f, .25f, .25f, .06f, Vec3(.60f, .62f, .60f));
        k.disc(m, Vec3(0, .25f, .132f), Vec3(0, 0, 1), .20f, kDark, 14);
        for (int i = 0; i < 5; ++i) {
            const float a = TWO_PI * (float)i / 5.0f + rnd(rng) * .2f;
            k.tri(m, Vec3(0, 0, 1), Vec3(0, .25f, .136f), Vec3(.18f * std::sin(a), .25f + .18f * std::cos(a), .136f),
                  Vec3(.17f * std::sin(a + .7f), .25f + .17f * std::cos(a + .7f), .136f), Vec3(.25f, .38f, .46f));
        }
        for (float r : { .08f, .14f, .20f }) k.hoop(t, Vec3(0, .25f, .142f), Vec3(0, 0, 1), r - .004f, r, kWhite, 12);
    }
}

// ---- Founding Day ------------------------------------------------------------------------------
void buntingAcross(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x;
    const std::vector<Vec3> l = hanging(Vec3(-h, 0, 0), Vec3(h, 0, 0), p.size.y, 14);
    wire(k, l, .007f, kWhite * .7f);
    flags(k, l, .34f, .44f, kThree, 3, false, .12f);
    const std::vector<Vec3> u = hanging(Vec3(-h, .45f, .5f), Vec3(h, .45f, .5f), p.size.y * .7f, 12);
    wire(k, u, .007f, kWhite * .7f);
    flags(k, u, .30f, .36f, kThree, 3, (p.seed & 1) != 0, .30f);
    (void)rng;
}
void windowFanCloth(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    fan(k, Vec3(0, -.03f, .10f), p.size.x, kThree, 3, 8);
    star(k, k[S::Moulded], Vec3(0, -.12f, .185f), p.size.x * .13f, .4f, 5, .01f, kWhite);
    (void)rng;
}
void townFlag(Kit& k, float w, float h, float phase) {
    // Three stripes and a harbour lamp in a disc: nobody's flag but this city's.
    SimpleMeshData& m = k[S::Plaster]; const int n = 6; auto z = [&](float t) { return .07f * w * std::sin(4.5f * t + phase) * t; };
    for (int s = 0; s < 3; ++s)
        for (int i = 0; i < n; ++i) {
            const float a = (float)i / (float)n, b = (float)(i + 1) / (float)n, y0 = -h * (float)s / 3.0f, y1 = -h * (float)(s + 1) / 3.0f;
            k.sheet(m, Vec3(0, 0, 1), Vec3(a * w, y0 - .06f * h * a, z(a)), Vec3(b * w, y0 - .06f * h * b, z(b)),
                    Vec3(b * w, y1 - .06f * h * b, z(b)), Vec3(a * w, y1 - .06f * h * a, z(a)),
                    kThree[s == 0   ? 2
                           : s == 1 ? 1
                                    : 0],
                    true);
        }
    for (float e : { -1.0f, 1.0f }) {
        k.disc(m, Vec3(.42f * w, -.525f * h, z(.42f) + e * .006f), Vec3(0, 0, e), .15f * h, kGold, 10);
        k.disc(m, Vec3(.42f * w, -.525f * h, z(.42f) + e * .008f), Vec3(0, 0, e), .08f * h, kThree[2], 6);
    }
}
void stoopFlags(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Swags on both railings, two small flags in brackets by the door, a pot of paper windmills.
    for (float e : { -1.0f, 1.0f }) {
        Kit q = k.in(e * 1.05f, 1.45f, .50f, e * HALF_PI);
        fan(q, Vec3(0, 0, .02f), .42f, kThree, 3, 6);
        Kit r = k.in(e * 1.05f, 1.02f, 1.45f, e * HALF_PI);
        fan(r, Vec3(0, 0, .02f), .36f, kThree, 3, 6);
        k.pipe(k[S::Wood], Vec3(e * 1.02f, 2.15f, .14f), Vec3(e * 1.22f, 2.75f, .72f), .012f, kWood, 4);
        Kit f = k.in(e * 1.22f, 2.72f, .70f, e > 0 ? -.5f : -2.6f);
        townFlag(f, .62f, .40f, rnd(rng) * 6);
    }
    k.lathe(k[S::Plaster], 1.45f, 0, 1.75f, { { .13f, 0 }, { .17f, .24f }, { 0, .22f } }, Vec3(.38f, .16f, .09f), 9);
    for (int i = 0; i < 5; ++i) {
        const Vec3 b(1.45f + pick(rng, -.18f, .18f), pick(rng, .55f, .78f), 1.75f + pick(rng, -.12f, .16f));
        k.pipe(k[S::Wood], Vec3(1.45f, .2f, 1.75f), b, .005f, kWood, 3);
        for (int q = 0; q < 4; ++q) {
            const float a = HALF_PI * (float)q + .3f * (float)i;
            const Vec3 u(std::sin(a), std::cos(a), 0), v(std::cos(a), -std::sin(a), 0);
            k.tri(k[S::Plaster], Vec3(0, 0, 1), b + Vec3(0, 0, .01f), b + u * .11f, b + (u + v) * .075f + Vec3(0, 0, .03f), kThree[(q + i) % 3]);
            k.tri(k[S::Plaster], Vec3(0, 0, -1), b + Vec3(0, 0, .01f), b + u * .11f, b + (u + v) * .075f + Vec3(0, 0, .03f),
                  kThree[(q + i) % 3] * .8f);
        }
    }
    (void)p;
}
void postFlags(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float y = p.size.y > 5.5f ? 4.6f : 3.35f, s = p.size.y > 5.5f ? 1.0f : .72f;
    k.box(k[S::Ironwork], 0, y, 0, .09f, .06f, .09f, kIron, nystreet::Whole);
    for (float e : { -.32f, .32f }) {
        const Vec3 a(0, y, 0), b(.42f * s + .1f, y + .92f * s, e);
        k.pipe(k[S::Wood], a, b, .015f, kWood, 5);
        k.ball(k[S::GoldLeaf], b.x, b.y + .03f, b.z, .03f, .03f, .03f, kGold, 3, 6);
        Kit q = k.in(b.x - .05f, b.y - .05f, b.z, e > 0 ? -.35f : .35f);
        townFlag(q, 1.05f * s, .66f * s, rnd(rng) * 6);
    }
    fan(k, Vec3(0, y - .35f, .10f), .38f * s, kThree, 3, 6);
}
void longTable(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Down the pavement, a table made of everybody's tables: size.x half its length.
    const float h = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    const int parts = std::max(1, (int)std::lround(2 * h / 1.8f));
    const float one = 2 * h / (float)parts;
    for (int i = 0; i < parts; ++i) {
        const float x = -h + one * ((float)i + .5f);
        const Vec3 c = kThree[i % 3];
        table(k, x, 0, one * .5f - .02f, .40f, .74f, &c);
        for (int j = 0; j < 6; ++j) {
            const float px = x - one * .36f + one * .36f * (float)(j % 3), pz = j < 3 ? -.25f : .25f;
            k.lathe(m, px, .75f, pz, { { .09f, 0 }, { .115f, .012f }, { .10f, .012f }, { 0, .008f } }, kWhite, 10);
            if (dice(rng, 3))
                k.lathe(m, px, .757f, pz, { { .055f, 0 }, { .04f, .03f }, { 0, .035f } },
                        dice(rng, 2) ? Vec3(.40f, .16f, .05f) : Vec3(.18f, .32f, .07f), 7);
            k.lathe(m, px + .15f, .75f, pz * .7f, { { .026f, 0 }, { .034f, .095f }, { .032f, .095f }, { 0, .07f } }, kThree[j % 3 == 1 ? 1 : 0], 7);
        }
        switch (dice(rng, 4)) {
        case 0:
            k.lathe(m, x, .75f, 0, { { .10f, 0 }, { .16f, .09f }, { 0, .07f } }, kWhite, 11);
            for (int j = 0; j < 7; ++j)
                k.ball(m, x + pick(rng, -.08f, .08f), .83f + .02f * (float)(j & 1), pick(rng, -.08f, .08f), .035f, .03f, .035f,
                       Vec3(.60f, .08f, .05f), 3, 6);
            break;
        case 1: {
            k.box(m, x, .775f, 0, .19f, .022f, .13f, Vec3(.60f, .57f, .50f), nystreet::Whole);
            for (int q = 0; q < 5; ++q)
                k.box(m, x - .15f + .075f * (float)q, .80f, 0, .018f, .003f, .13f, q & 1 ? kThree[0] : kThree[2], nystreet::Top);
            break;
        } // the cake
        case 2:
            for (int q = 0; q < 5; ++q) {
                const float a = 2.39996f * (float)q;
                k.tri(m, Vec3(0, .2f, 1), Vec3(x - .16f + .08f * (float)q, .752f, .02f), Vec3(x - .06f + .08f * (float)q, .752f, -.02f),
                      Vec3(x - .11f + .08f * (float)q, .90f, .02f * std::sin(a)), Vec3(.60f, .09f, .08f));
                k.tri(m, Vec3(0, .2f, -1), Vec3(x - .16f + .08f * (float)q, .752f, .02f), Vec3(x - .06f + .08f * (float)q, .752f, -.02f),
                      Vec3(x - .11f + .08f * (float)q, .90f, .02f * std::sin(a)), Vec3(.60f, .09f, .08f));
            }
            break; // melon
        default: k.lathe(k[S::Metal], x, .75f, 0, { { .08f, 0 }, { .10f, .22f }, { .09f, .23f }, { 0, .21f } }, Vec3(.60f, .46f, .16f), 10); break;
        }
        for (float z : { -.68f, .68f })
            for (float e : { -.27f, .27f }) {
                const float cx = x + e * one * .9f, dir = z > 0 ? 1.0f : -1.0f;
                k.box(m, cx, .45f, z, .19f, .012f, .18f, Vec3(.60f, .58f, .52f), nystreet::Whole);
                k.box(m, cx, .72f, z + dir * .19f, .19f, .11f, .010f, Vec3(.60f, .58f, .52f), nystreet::Whole);
                for (float q : { -.17f, .17f }) {
                    k.pipe(k[S::Brushed], Vec3(cx + q, 0, z - dir * .17f), Vec3(cx + q, .84f, z + dir * .20f), .010f, kSteel, 4);
                    k.pipe(k[S::Brushed], Vec3(cx + q, 0, z + dir * .22f), Vec3(cx + q, .44f, z - dir * .15f), .010f, kSteel, 4);
                }
            }
    }
    for (float e : { -1.0f, 1.0f }) {
        k.lathe(m, e * (h - .2f), .75f, 0, { { .05f, 0 }, { .04f, .16f }, { 0, .16f } }, kWhite, 8);
        for (int i = 0; i < 6; ++i) {
            const Vec3 a(e * (h - .2f), .9f, 0), b = a + circle(1.047f * (float)i, .10f) + Vec3(0, .24f, 0);
            k.pipe(k[S::Wood], a, b, .003f, kWood, 3);
            fleck(k, m, b, Vec3(0, .3f, 1), .05f, 0, kThree[i % 3], true);
        }
    }
    k.solid(0, .37f, 0, h, .37f, .40f, Surface::Wood);
}
void grillDrum(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    grill(k, rng);
    table(k, .95f, 0, .36f, .28f, .74f, nullptr);
    for (int i = 0; i < 5; ++i)
        k.lathe(k[S::Plaster], .72f + .11f * (float)i, .745f, pick(rng, -.15f, .15f), { { .022f, 0 }, { .024f, .10f }, { .008f, .15f } }, kSix[i], 6);
    k.solid(0, .43f, 0, .48f, .43f, .3f);
    (void)p;
}

// ---- the week of colours ---------------------------------------------------------------------------
void colourAcross(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Six ribbons side by side over the street, each a hand lower than the last.
    const float h = p.size.x; SimpleMeshData& m = k[S::Plaster]; const int n = k.rough ? 8 : 16;
    for (int c = 0; c < 6; ++c) {
        const std::vector<Vec3> l = hanging(Vec3(-h, .06f - .02f * (float)c, -.75f + .30f * (float)c),
                                            Vec3(h, .06f - .02f * (float)c, -.75f + .30f * (float)c), p.size.y * (.8f + .05f * (float)c), n);
        wire(k, l, .006f, kDark);
        for (int i = 0; i < n; ++i) {
            const float w = .14f;
            const Vec3 a = l[(size_t)i], b = l[(size_t)i + 1], u(0, -.28f - .05f * std::sin(2.1f * (float)i + (float)c), 0),
                       v(0, -.28f - .05f * std::sin(2.1f * (float)(i + 1) + (float)c), 0), s(0, 0, w * std::sin(1.3f * (float)i)),
                       t(0, 0, w * std::sin(1.3f * (float)(i + 1)));
            k.sheet(m, Vec3(0, .2f, 1), a, b, b + v + t, a + u + s, kSix[c] * 1.15f, true);
        }
    }
    (void)rng;
}
void colourPost(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A long flag of six bands on the lamp post's bracket, and ribbon wound up the post.
    const bool tall = p.size.y > 5.5f;
    const float y = tall ? 5.35f : 3.75f, w = tall ? .72f : .50f, drop = tall ? 1.9f : 1.15f;
    SimpleMeshData& m = k[S::Plaster];
    for (float yy : { y, y - drop }) k.pipe(k[S::Ironwork], Vec3(.05f, yy, 0), Vec3(.16f + w, yy, 0), .014f, kIron, 4);
    for (int c = 0; c < 6; ++c) {
        const float a = y - drop * (float)c / 6.0f, b = y - drop * (float)(c + 1) / 6.0f;
        for (int i = 0; i < 3; ++i) {
            const float x0 = .12f + w * (float)i / 3.0f, x1 = .12f + w * (float)(i + 1) / 3.0f;
            auto z = [&](float x) { return .045f * std::sin(7.0f * x + (float)(p.seed % 7u)); };
            k.sheet(m, Vec3(0, 0, 1), Vec3(x0, a, z(x0)), Vec3(x1, a, z(x1)), Vec3(x1, b, z(x1)), Vec3(x0, b, z(x0)), kSix[c] * 1.15f, true);
        }
    }
    for (int i = 0; i < 18; ++i) {
        const float t0 = (float)i / 18.0f, t1 = (float)(i + 1) / 18.0f, r = .15f;
        const Vec3 a = circle(TWO_PI * t0 * 3, r) + Vec3(0, .7f + (y - drop - .9f) * t0, 0),
                   b = circle(TWO_PI * t1 * 3, r) + Vec3(0, .7f + (y - drop - .9f) * t1, 0);
        k.sheet(m, a + b - Vec3(0, a.y + b.y, 0), a, b, b + Vec3(0, .13f, 0), a + Vec3(0, .13f, 0), kSix[i % 6] * 1.15f, true);
    }
    (void)rng;
}
void colourSwag(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Over a shop: six arcs of cloth, one inside the other, as wide as the front.
    const float h = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    const int n = std::max(1, (int)std::lround(h * 2 / 2.2f));
    const float w = 2 * h / (float)n;
    for (int s = 0; s < n; ++s)
        for (int c = 0; c < 6; ++c)
            for (int i = 0; i < 8; ++i) {
                const float x0 = -h + w * ((float)s + (float)i / 8.0f), a = (float)i / 8.0f, b = (float)(i + 1) / 8.0f;
                auto y = [&](float t, int q) { return -(.10f + .075f * (float)q) * 4.0f * t * (1 - t) - .012f * (float)q; };
                k.sheet(m, Vec3(0, 0, 1), Vec3(x0, y(a, c), .06f + .010f * (float)c), Vec3(x0 + w / 8.0f, y(b, c), .06f + .010f * (float)c),
                        Vec3(x0 + w / 8.0f, y(b, c + 1), .07f + .010f * (float)c), Vec3(x0, y(a, c + 1), .07f + .010f * (float)c), kSix[c] * 1.15f);
            }
    for (int s = 0; s <= n; ++s)
        for (int c = 0; c < 5; ++c) {
            const float a = 1.2566f * (float)c;
            k.ball(m, -h + w * (float)s + .10f * std::sin(a), .02f + .10f * std::cos(a), .15f, .095f, .11f, .095f, kSix[(c + s) % 6] * 1.2f, 4, 7);
        }
    (void)rng;
}
void colourSheet(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Six bands out of an upper window, shut into the sash by the top edge; the wind has one corner.
    const float h = p.size.x, y = p.size.y, lift = pick(rng, .02f, .09f); SimpleMeshData& m = k[S::Plaster]; const int n = k.rough ? 2 : 5;
    auto at = [&](float u, float v) { return Vec3(-h + 2 * h * u, -y * v, .06f + v * (.03f * std::sin(5 * u + 3 * v) + lift * u * u)); };
    for (int c = 0; c < 6; ++c)
        for (int i = 0; i < n; ++i) {
            const float a = (float)i / (float)n, b = (float)(i + 1) / (float)n, v0 = (float)c / 6.0f, v1 = (float)(c + 1) / 6.0f;
            k.sheet(m, Vec3(0, 0, 1), at(a, v1), at(b, v1), at(b, v0), at(a, v0), kSix[c]);
        }
}
void balloonArch(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Over a doorway or at the head of the march: size.x half its width, size.y its height.
    const float h = p.size.x, y = p.size.y;
    const int n = std::max(24, (int)((h + y) * 9));
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i <= n; ++i) {
        const float a = PI * (float)i / (float)n;
        const Vec3 c(-h * std::cos(a), .16f + (y - .35f) * std::pow(std::sin(a), .62f), 0);
        for (int j = 0; j < 2; ++j) {
            const float b = 2.1f * (float)i + PI * (float)j, r = pick(rng, .13f, .19f);
            k.ball(m, c.x + .13f * std::cos(b) * std::sin(a), c.y + .10f * std::cos(b), c.z + .16f * std::sin(b), r, r * 1.15f, r,
                   kSix[std::min(5, i * 6 / (n + 1))] * pick(rng, 1.0f, 1.3f), 4, 7);
        }
    }
    for (float e : { -1.0f, 1.0f }) {
        k.box(k[S::Stone], e * h, .08f, 0, .24f, .08f, .24f, Vec3(.4f, .39f, .37f));
        k.solid(e * h, .5f, 0, .2f, .5f, .2f, Surface::Stone);
    }
}

const Maker table_[] = {
    { SeasonItem::HydrantOpen_, "open hydrant", SeasonLayer::Stand, false, true, PM_ROOM(-s.x * 1.2f, s.x * 2.2f, 0, 1.6f, -.45f, 3.6f),
      hydrantOpen },
    { SeasonItem::CafeParasol, "cafe table", SeasonLayer::Small, true, false, PM_ROOM(-1.25f, 1.25f, 0, 2.7f, -1.25f, 1.25f), cafeParasol },
    { SeasonItem::RoofPool, "pool on a roof", SeasonLayer::Stand, true, false, PM_ROOM(-s.x - .5f, s.x + .5f, 0, 2.7f, -s.x - .5f, s.x + .65f),
      roofPool },
    { SeasonItem::RoofLounge, "roof garden", SeasonLayer::Stand, true, false, PM_ROOM(-2.5f, 2.6f, 0, 2.55f, -1.95f, 1.3f), roofLounge },
    { SeasonItem::RoofGrill, "supper on a roof", SeasonLayer::Stand, true, false, PM_ROOM(-1.75f, 1.85f, 0, 2.6f, -.7f, 1.55f), roofGrill },
    { SeasonItem::IceVan, "ice cream van", SeasonLayer::Stand, true, true, PM_ROOM(-2.6f, 2.6f, 0, 3.85f, -1.0f, 1.9f), iceVan },
    { SeasonItem::LemonTable, "lemonade table", SeasonLayer::Small, true, false, PM_ROOM(-.85f, .95f, 0, 2.15f, -1.1f, .45f), lemonTable },
    { SeasonItem::PaddlePool, "paddling pool", SeasonLayer::Small, true, false, PM_ROOM(-s.x - .6f, s.x + .8f, 0, .5f, -s.x - .1f, s.x + .1f),
      paddlePool },
    { SeasonItem::WindowFan, "fan in a window", SeasonLayer::Small, false, false, PM_ROOM(-.32f, .32f, -.3f, .52f, 0, .4f), windowFan },
    { SeasonItem::DeckChairs, "deck chairs", SeasonLayer::Small, true, false, PM_ROOM(-s.x - .1f, s.x + .3f, 0, 1.0f, -.7f, .7f), deckChairs },
    { SeasonItem::BuntingAcross, "bunting", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y - .5f, .5f, -.2f, .7f), buntingAcross },
    { SeasonItem::WindowFanCloth, "fan of cloth", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, -s.x - .05f, .06f, 0, .2f), windowFanCloth },
    { SeasonItem::StoopFlags, "flags on a stoop", SeasonLayer::Small, false, false, PM_ROOM(-1.85f, 1.85f, 0, 2.9f, 0, 2.05f), stoopFlags },
    { SeasonItem::PostFlags, "flags on a post", SeasonLayer::Stand, false, false, PM_ROOM(-.4f, 1.6f, 2.55f, 5.7f, -.8f, .8f), postFlags },
    { SeasonItem::LongTable, "the long table", SeasonLayer::Stand, true, false, PM_ROOM(-s.x, s.x, 0, 1.25f, -.95f, .95f), longTable },
    { SeasonItem::GrillDrum, "drum grill", SeasonLayer::Small, true, false, PM_ROOM(-.55f, 1.35f, 0, 1.0f, -.35f, .35f), grillDrum },
    { SeasonItem::ColourAcross, "six ribbons", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y * 1.1f - .4f, .1f, -.95f, .95f),
      colourAcross },
    { SeasonItem::ColourSheet, "colours at a window", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, -s.y, .05f, 0, .2f), colourSheet },
    { SeasonItem::ColourPost, "colours on a post", SeasonLayer::Stand, false, false, PM_ROOM(-.17f, .9f, .68f, 5.4f, -.17f, .17f), colourPost },
    { SeasonItem::ColourSwag, "colours on a shop", SeasonLayer::Stand, false, false, PM_ROOM(-s.x - .2f, s.x + .2f, -.65f, .24f, 0, .27f),
      colourSwag },
    { SeasonItem::BalloonArch, "arch of balloons", SeasonLayer::Stand, false, false, PM_ROOM(-s.x - .35f, s.x + .35f, 0, s.y + .2f, -.4f, .4f),
      balloonArch },
};
} // namespace
Makers summerMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
