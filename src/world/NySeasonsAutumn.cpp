// Autumn: what comes off the trees and what is done about it, and the week of the turkey.
// The turning of the crowns themselves is a tint for the vegetation (seasonCrown).
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
Vec3 leafPaint(uint32_t& rng) { return kLeafy[dice(rng, 6)] * pick(rng, .75f, 1.25f); }
// A leaf that lies: bent along its rib, so that light catches one half.
void leaf(Kit& k, const Vec3& c, float s, float spin, const Vec3& tilt, const Vec3& col) {
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 u(std::sin(spin) * s, tilt.x * s, std::cos(spin) * s), v(u.z * .58f, s * .22f + tilt.z * s, -u.x * .58f);
    k.tri(m, Vec3(0, 1, 0), c - u, c + u, c + v, col); k.tri(m, Vec3(0, 1, 0), c - u, c + u, c + Vec3(-v.x, s * .22f, -v.z), col * .82f);
}
void leafDrift(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Along a kerb or a wall: a low bank underneath, whole leaves on top. x along it, size.z deep.
    const float h = p.size.x, z = p.size.z, y = p.size.y; SimpleMeshData& m = k[S::Plaster];
    lie(k, m, { -h * .94f, h * .94f, .02f, z * .8f, -.02f, y, .3f, .30f, .8f, 3, Vec3(.32f, .17f, .05f), 1 }, rng);
    const int n = (int)(h * 2 * (26.0f + 60.0f * z));
    for (int i = 0; i < n; ++i) {
        const float q = rnd(rng) * rnd(rng), zz = q * z * 1.7f, on = zz < z * .8f ? y * .8f * std::sin(PI * saturate(zz / (z * .8f))) : 0.0f;
        leaf(k, Vec3(pick(rng, -h, h), .047f + on + .02f * rnd(rng), zz), pick(rng, .045f, .085f), rnd(rng) * 6.28f,
             Vec3(pick(rng, -.3f, .3f), 0, pick(rng, -.2f, .2f)), leafPaint(rng));
    }
}
void leafCarpet(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // What a street tree has dropped so far: thick round the stem and thinner outward, all of one
    // tree's colours, trodden to a paste where people walk.
    const float r = p.size.x;
    const int n = (int)(r * r * (k.rough ? 12 : 44));
    const float big = k.rough ? 1.7f : 1.0f;
    SimpleMeshData& m = k[S::Plaster];
    const Vec3 own = kLeafy[p.seed % 6u];
    for (int i = 0; i < n; ++i) {
        const Vec3 q = circle(rnd(rng) * TWO_PI, r * std::pow(rnd(rng), .72f));
        const Vec3 col = rnd(rng) < .7f ? own * pick(rng, .7f, 1.3f) : leafPaint(rng);
        const float s = pick(rng, .055f, .10f) * big, a = rnd(rng) * TWO_PI, y = .016f + .02f * rnd(rng);
        const Vec3 u(std::sin(a) * s, 0, std::cos(a) * s), v(u.z * .6f, s * .18f, -u.x * .6f), c = q + Vec3(0, y, 0);
        k.tri(m, Vec3(0, 1, 0), c - u, c + u, c + v, col); k.tri(m, Vec3(0, 1, 0), c - u, c + u, c + Vec3(-v.x, v.y, -v.z), col * .82f);
    }
}
void leafHeap(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Raked, and about to be jumped into: a rake stands in it.
    const float r = p.size.x, y = p.size.y; heap(k, k[S::Plaster], Vec3(0, -.02f, 0), r, r * .85f, y, Vec3(.36f, .18f, .05f), rng, 11, 4, .25f);
    for (int i = 0; i < (int)(r * 190); ++i) {
        const Vec3 q = circle(rnd(rng) * 6.28f, r * 1.25f * std::sqrt(rnd(rng)));
        const float d = std::sqrt(sq(q.x / r) + sq(q.z / (r * .85f))), on = d < 1 ? y * std::cos(HALF_PI * d) : 0;
        leaf(k, Vec3(q.x, .05f + on, q.z), pick(rng, .05f, .10f), rnd(rng) * 6.28f, Vec3(pick(rng, -.5f, .5f), 0, pick(rng, -.4f, .4f)),
             leafPaint(rng));
    }
    if (p.seed & 1) {
        const Vec3 a(r * .3f, y * .55f, r * .2f), b = a + Vec3(.35f, 1.15f, .12f);
        k.pipe(k[S::Wood], a, b, .013f, kWood, 5);
        for (int i = -4; i <= 4; ++i)
            k.pipe(k[S::Metal], a, a + Vec3(.045f * (float)i, -.32f, .10f + .02f * (float)(i & 1)), .005f, Vec3(.12f, .30f, .12f), 3);
    }
}
void leafSacks(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Paper sacks by the kerb, folded over or still open.
    SimpleMeshData& m = k[S::Plaster]; const int n = std::max(2, (int)(p.size.x * 2 / .46f));
    for (int i = 0; i < n; ++i) {
        Kit q = k.in(-p.size.x + .23f + .46f * (float)i, 0, pick(rng, -.08f, .08f), pick(rng, -.35f, .35f));
        const float y = pick(rng, .36f, .44f);
        const bool open = dice(rng, 3) == 0;
        const Vec3 c = kCard * pick(rng, .9f, 1.2f);
        q.box(m, 0, y, 0, .19f, y, .14f, c);
        q.box(m, 0, y * 1.1f, .142f, .10f, .07f, .002f, Vec3(.08f, .24f, .10f), nystreet::Front);
        q.pipe(m, Vec3(-.05f, y * 1.1f - .04f, .146f), Vec3(.05f, y * 1.1f + .05f, .146f), .006f, kWhite, 3);
        if (open)
            for (int j = 0; j < 16; ++j)
                leaf(q, Vec3(pick(rng, -.17f, .17f), 2 * y + .03f * rnd(rng) + .02f, pick(rng, -.12f, .12f)), .075f, rnd(rng) * 6,
                     Vec3(pick(rng, -.6f, .6f), 0, .3f), leafPaint(rng));
        else {
            q.box(m, 0, 2 * y + .035f, 0, .185f, .035f, .035f, c * .85f, nystreet::Whole);
            q.pipe(m, Vec3(-.15f, 2 * y + .02f, .037f), Vec3(.15f, 2 * y + .02f, .037f), .006f, kWhite, 3);
        }
    }
    k.solid(0, .38f, 0, p.size.x, .38f, .17f, Surface::Wood);
}
void crownLeaves(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // For a tree that stands in its last week: a few dozen leaves on bare boughs, and some
    // on their way down.
    tufts(k, k[S::Plaster], p.size.y, p.size.x * .95f, 26, 4, .12f, kLeafy, 6, rng, .25f);
    for (int i = 0; i < 10; ++i)
        fleck(k, k[S::Plaster], Vec3(pick(rng, -1, 1) * p.size.x, pick(rng, .1f, .45f) * p.size.y, pick(rng, -1, 1) * p.size.x),
              Vec3(pick(rng, -1, 1), .7f, pick(rng, -1, 1)), .07f, rnd(rng) * 3, leafPaint(rng), true);
}
void hayBale(Kit& k, float x, float y, float z, float yaw, uint32_t& rng) {
    Kit q = k.in(x, y, z, yaw);
    SimpleMeshData& m = q[S::Plaster];
    q.box(m, 0, .20f, 0, .45f, .20f, .22f, kStraw);
    for (float e : { -.18f, .18f }) { q.box(m, e, .20f, 0, .010f, .204f, .224f, Vec3(.30f, .18f, .06f)); }
    for (int i = 0; i < 26; ++i) {
        const Vec3 a(pick(rng, -.45f, .45f), pick(rng, .05f, .40f), dice(rng, 2) ? .22f : -.22f);
        q.pipe(m, a, a + Vec3(pick(rng, -.09f, .09f), pick(rng, -.05f, .06f), a.z > 0 ? .05f : -.05f), .004f, kStraw * pick(rng, .8f, 1.35f), 3);
    }
}
void hayBales(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Sold with everything on them: two below, one above, squashes and a sheaf.
    hayBale(k, -.48f, 0, 0, .05f, rng); hayBale(k, .48f, 0, .03f, -.06f, rng); hayBale(k, 0, .40f, -.04f, .1f, rng);
    pumpkin(k, Vec3(-.72f, .40f, 0), .17f, 0, rng);
    pumpkin(k, Vec3(.68f, .40f, .02f), .21f, 0, rng);
    pumpkin(k, Vec3(.05f, .80f, -.02f), .19f, 0, rng);
    pumpkin(k, Vec3(-.95f, 0, .38f), .23f, 0, rng);
    pumpkin(k, Vec3(.2f, 0, .42f), .14f, 0, rng);
    pumpkin(k, Vec3(.92f, 0, .40f), .16f, 0, rng);
    for (int i = 0; i < 5; ++i) {
        static const Vec3 g[4] = { { .20f, .30f, .08f }, { .70f, .56f, .18f }, { .62f, .60f, .50f }, { .50f, .20f, .05f } };
        const float x = -.55f + .28f * (float)i;
        k.lathe(k[S::Plaster], x, 0, .50f + .05f * (float)(i & 1), { { .03f, 0 }, { .075f, .05f }, { .050f, .12f }, { .030f, .20f }, { 0, .22f } },
                g[i % 4], 8);
    } // gourds
    k.solid(0, .3f, 0, .93f, .3f, .24f, Surface::Wood); (void)p;
}
void cornSheaf(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Stalks tied to a post or a pillar, taller than whoever tied them.
    SimpleMeshData& m = k[S::Plaster];
    const float y = p.size.y;
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16.0f, t = pick(rng, .85f, 1.08f);
        const Vec3 f = circle(a, .27f), w = circle(a, .12f) + Vec3(0, y * .55f, 0), e = circle(a, pick(rng, .20f, .36f)) + Vec3(0, y * t, 0);
        const Vec3 c = kStraw * pick(rng, .6f, 1.1f);
        k.pipe(m, f, w, .014f, c, 4);
        k.pipe(m, w, e, .011f, c, 4);
        for (int j = 0; j < 3; ++j) {
            const Vec3 r = j ? lerp(w, e, .3f * (float)j) : lerp(f, w, .6f), d = circle(a + pick(rng, -1, 1), 1), s(d.z * .024f, 0, -d.x * .024f),
                       b = r + d * .20f + Vec3(0, .10f, 0), g = r + d * .36f - Vec3(0, .10f, 0);
            k.sheet(m, Vec3(0, 1, 0), r - s, r + s, b + s, b - s, c * 1.15f, true);
            k.tri(m, Vec3(0, 1, 0), b - s, b + s, g, c);
            k.tri(m, Vec3(0, -1, 0), b - s, b + s, g, c * .75f);
        }
        if (i % 4 == 0)
            k.lathe(m, w.x * 1.35f, w.y + .16f, w.z * 1.35f, { { .015f, 0 }, { .028f, .05f }, { .022f, .15f }, { 0, .19f } },
                    i % 8 ? Vec3(.70f, .48f, .08f) : Vec3(.30f, .05f, .05f), 6);
    }
    k.lathe(m, 0, y * .52f, 0, { { .14f, 0 }, { .15f, .05f }, { .14f, .10f } }, Vec3(.50f, .20f, .04f), 10);
    bow(k, Vec3(0, y * .55f, .16f), .24f, Vec3(.52f, .20f, .04f));
}
void leafWreath(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On a door in the two months before the fir one: leaves, corn cobs, a small squash.
    const float r = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i < 14; ++i)
        k.pipe(m, Vec3(r * std::sin(.449f * (float)i), r * std::cos(.449f * (float)i), .05f),
               Vec3(r * std::sin(.449f * (float)(i + 1)), r * std::cos(.449f * (float)(i + 1)), .05f), r * .15f, Vec3(.22f, .13f, .06f), 5);
    for (int i = 0; i < 58; ++i) {
        const float a = rnd(rng) * 6.28f, q = r * pick(rng, .78f, 1.24f);
        fleck(k, m, Vec3(q * std::sin(a), q * std::cos(a), pick(rng, .07f, .13f)), Vec3(std::sin(a) * .5f, std::cos(a) * .5f, 1),
              r * pick(rng, .16f, .26f), rnd(rng) * 3, leafPaint(rng));
    }
    for (int i = 0; i < 3; ++i) {
        const float a = 2.6f + .5f * (float)i;
        k.lathe(m, r * std::sin(a), r * std::cos(a) - .05f, .14f, { { r * .06f, 0 }, { r * .12f, r * .15f }, { 0, r * .55f } },
                i == 1 ? Vec3(.34f, .06f, .05f) : Vec3(.72f, .50f, .09f), 6);
    }
}
// ---- the week of the turkey ----------------------------------------------------------------
void turkey(Kit& k, const Vec3& foot, float s, uint32_t& rng) {
    Kit q = k.in(foot.x, foot.y, foot.z); SimpleMeshData& m = q[S::Plaster]; const Vec3 b(.22f, .11f, .05f);
    for (int ring = 0; ring < 2; ++ring)
        for (int i = 0; i < 11; ++i) {
            const float a = -1.45f + 2.9f * (float)i / 10.0f, r = s * (ring ? .40f : .56f), w = s * (ring ? .055f : .075f);
            const Vec3 d(std::sin(a), std::cos(a), 0), e(d.y, -d.x, 0), c(0, .34f * s, -.10f * s + .03f * s * (float)ring);
            const Vec3 col = (i + ring) % 3 == 0 ? Vec3(.55f, .16f, .04f) : (i + ring) % 3 == 1 ? Vec3(.62f, .42f, .10f) : b * 1.3f;
            q.sheet(m, Vec3(0, 0, 1), c, c + d * (r * .7f) - e * w, c + d * r, c + d * (r * .7f) + e * w, col, true);
            q.sheet(m, Vec3(0, 0, 1), c + d * (r * .86f) + Vec3(0, 0, .003f), c + d * (r * .93f) - e * w * .5f + Vec3(0, 0, .003f),
                    c + d * r + Vec3(0, 0, .003f), c + d * (r * .93f) + e * w * .5f + Vec3(0, 0, .003f), kCream);
        }
    q.ball(m, 0, .32f * s, 0, .20f * s, .19f * s, .24f * s, b, 6, 9);
    q.pipe(m, Vec3(0, .40f * s, .17f * s), Vec3(0, .60f * s, .25f * s), .045f * s, Vec3(.42f, .10f, .08f), 6);
    q.ball(m, 0, .63f * s, .27f * s, .062f * s, .062f * s, .068f * s, Vec3(.48f, .12f, .10f), 5, 7);
    q.pipe(m, Vec3(0, .62f * s, .32f * s), Vec3(0, .60f * s, .40f * s), .018f * s, Vec3(.70f, .46f, .08f), 5);
    q.pipe(m, Vec3(0, .60f * s, .34f * s), Vec3(.01f, .51f * s, .33f * s), .015f * s, kRibbon, 4);
    for (float e : { -.035f, .035f }) q.ball(m, e * s, .65f * s, .325f * s, .010f * s, .010f * s, .008f * s, kDark, 3, 5);
    for (float e : { -.08f, .08f }) {
        q.pipe(m, Vec3(e * s, .16f * s, 0), Vec3(e * s, .01f, .03f * s), .012f * s, Vec3(.55f, .30f, .08f), 4);
        for (float t : { -.05f, 0.0f, .05f })
            q.pipe(m, Vec3(e * s, .01f, .03f * s), Vec3((e + t) * s, .008f, .11f * s), .008f * s, Vec3(.55f, .30f, .08f), 3);
    }
    (void)rng;
}
void harvestBoard(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Before a butcher or a market: a turkey as tall as a child, a board that takes orders.
    k.box(k[S::Wood], -.35f, .09f, 0, .55f, .09f, .36f, kWood);
    k.flat(k[S::Plaster], -.88f, -.34f, .18f, .34f, .185f, kStraw);
    turkey(k, Vec3(-.35f, .19f, -.02f), 1.15f, rng);
    Kit q = k.in(.72f, 0, .05f, -.2f);
    q.box(q[S::Wood], 0, .62f, .02f, .36f, .50f, .015f, kDark, nystreet::Whole);
    for (float e : { -.33f, .33f }) {
        q.box(q[S::Wood], e, .62f, .02f, .025f, .56f, .02f, kWood, nystreet::Whole);
        q.pipe(q[S::Wood], Vec3(e, 1.1f, 0), Vec3(e, 0, -.40f), .016f, kWood, 4);
    }
    static const char* const says[3] = { "ORDER YOUR BIRD", "PIES FROM NOON", "OPEN TO NINE" };
    words(q, q[S::Plaster], says[p.seed % 3u], Vec3(0, .98f, .038f), .10f, kWhite, .60f);
    words(q, q[S::Plaster], "FRESH 3 A POUND", Vec3(0, .78f, .038f), .08f, kGold, .58f);
    words(q, q[S::Plaster], "SQUASH  ROOTS", Vec3(0, .62f, .038f), .08f, kWhite, .54f);
    words(q, q[S::Plaster], "CLOSED THURSDAY", Vec3(0, .44f, .038f), .07f, kGold, .58f);
    pumpkin(k, Vec3(.25f, 0, .34f), .15f, 0, rng);
    pumpkin(k, Vec3(-.98f, 0, .30f), .19f, 0, rng);
    k.solid(-.35f, .5f, 0, .55f, .5f, .36f, Surface::Wood);
}
void pieTable(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The parish gives dinner on the pavement: pans under steam, a stack of plates, pies.
    const float h = p.size.x; const Vec3 c(.50f, .22f, .05f); SimpleMeshData &m = k[S::Plaster], &t = k[S::Metal]; table(k, 0, 0, h, .38f, .76f, &c);
    for (int i = 0; i < 3; ++i) {
        const float x = -h + .38f + .62f * (float)i;
        k.box(t, x, .83f, 0, .26f, .06f, .18f, kSilver);
        static const Vec3 in[3] = { { .60f, .46f, .24f }, { .18f, .30f, .06f }, { .56f, .24f, .05f } };
        heap(k, m, Vec3(x, .87f, 0), .22f, .15f, .05f, in[i], rng, 8, 2);
        k.pipe(t, Vec3(x + .1f, .90f, .05f), Vec3(x + .24f, 1.05f, .22f), .008f, kSteel, 4);
    }
    for (float x = -h + 2.1f; x < h - .1f; x += .30f) {
        k.lathe(m, x, .765f, pick(rng, -.18f, .18f), { { .10f, 0 }, { .13f, .035f }, { .11f, .045f }, { 0, .048f } }, Vec3(.52f, .30f, .10f), 11);
        k.disc(m, Vec3(x, .815f, 0), Vec3(0, 1, 0), .085f, dice(rng, 2) ? Vec3(.48f, .18f, .03f) : Vec3(.34f, .04f, .05f), 9);
    }
    for (float e : { -h, h }) k.pipe(t, Vec3(e, 0, -.36f), Vec3(e, 2.35f, -.36f), .018f, kIron, 5);
    cloth(k, m, Vec3(-h, 2.32f, -.36f), Vec3(h, 2.32f, -.36f), Vec3(h, 1.82f, -.36f), Vec3(-h, 1.82f, -.36f), kCream, 6, .015f);
    words(k, m, p.seed & 1 ? "DINNER FOR ANYONE" : "COME AND EAT", Vec3(0, 2.07f, -.33f), .24f, Vec3(.46f, .12f, .03f), 2 * h - .3f);
    k.solid(0, .38f, 0, h, .38f, .38f, Surface::Wood);
    for (int i = 0; i < 3; ++i) k.box(m, -h - .30f, .16f + .32f * (float)i, 0, .20f, .15f, .26f, kCard * (1.0f - .08f * (float)i), nystreet::Whole);
}

const Maker table_[] = {
    { SeasonItem::LeafCarpet, "carpet of leaves", SeasonLayer::Fallen, false, true, PM_ROOM(-s.x, s.x, 0, .08f, -s.x, s.x), leafCarpet },
    { SeasonItem::LeafDrift, "drift of leaves", SeasonLayer::Fallen, false, true, PM_ROOM(-s.x, s.x, 0, s.y + .1f, 0, s.z * 1.7f), leafDrift },
    { SeasonItem::LeafHeap, "heap of leaves", SeasonLayer::Fallen, false, false,
      PM_ROOM(-s.x * 1.25f, s.x * 1.25f, 0, s.y + 1.2f, -s.x * 1.25f, s.x * 1.25f), leafHeap },
    { SeasonItem::LeafSacks, "sacks of leaves", SeasonLayer::Small, true, false, PM_ROOM(-s.x, s.x, 0, .98f, -.25f, .25f), leafSacks },
    { SeasonItem::CrownLeaves, "last leaves", SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, s.y * .1f, s.y, -s.x, s.x), crownLeaves },
    { SeasonItem::HayBales, "bales of straw", SeasonLayer::Small, true, false, PM_ROOM(-1.2f, 1.12f, 0, 1.25f, -.32f, .65f), hayBales },
    { SeasonItem::CornSheaf, "sheaf of corn", SeasonLayer::Small, true, false, PM_ROOM(-.42f, .42f, 0, s.y * 1.1f, -.42f, .42f), cornSheaf },
    { SeasonItem::LeafWreath, "wreath of leaves", SeasonLayer::Small, false, false,
      PM_ROOM(-s.x * 1.4f, s.x * 1.4f, -s.x * 1.4f, s.x * 1.4f, 0, .22f), leafWreath },
    { SeasonItem::HarvestBoard, "turkey board", SeasonLayer::Small, true, false, PM_ROOM(-1.2f, 1.15f, 0, 1.3f, -.45f, .5f), harvestBoard },
    { SeasonItem::PieTable, "dinner table", SeasonLayer::Small, true, false, PM_ROOM(-s.x - .55f, s.x + .05f, 0, 2.4f, -1.05f, .42f), pieTable },
};
} // namespace
Makers autumnMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
