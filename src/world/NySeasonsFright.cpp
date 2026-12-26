// The last week of October: faces on the steps, webs on the railings, a spider that has
// taken a whole house. Everything is what a family would really tie, prop or inflate.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
const Vec3 kBone(.66f, .62f, .52f), kWeb(.62f, .63f, .62f), kPurple(.20f, .06f, .28f), kSlime(.20f, .85f, .15f), kRag(.05f, .045f, .055f);

// The stoop is CityRender's: treads at .76 .57 .38 .19, half width 1.15; the middle is left free to walk.
void stoopPumpkins(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float y[4] = { .76f, .57f, .38f, .19f }, z[4] = { .62f, 1.15f, 1.51f, 1.87f };
    for (int i = 0; i < 4; ++i)
        for (float e : { -1.0f, 1.0f }) {
            if (rnd(rng) < .22f) continue;
            const float r = i ? pick(rng, .115f, .155f) : pick(rng, .15f, .20f);
            pumpkin(k, Vec3(e * (.95f - r), y[i], z[i]), r, rnd(rng) < .65f ? 1 + dice(rng, 5) : 0, rng, e * -.25f);
        }
    for (float e : { -1.0f, 1.0f }) {
        const float r = pick(rng, .20f, .27f);
        pumpkin(k, Vec3(e * 1.42f, 0, 1.75f), r, 1 + dice(rng, 5), rng, e * -.2f);
    }
    k.lamp(0, 1.0f, 1.6f, Vec3(1, .45f, .12f), 1.5f, 5.5f); (void)p;
}
void pumpkinPile(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // For sale by weight: a slope of crates, sizes together, a scale and a chalked price.
    const float h = p.size.x;
    for (int row = 0; row < 3; ++row) {
        const float y = .16f + .24f * (float)row, z = .42f - .40f * (float)row;
        k.box(k[S::Wood], 0, .5f * y, z, h, .5f * y, .20f, kWood * (1.0f - .1f * (float)row));
        const float r = .105f + .035f * (float)row;
        for (float x = -h + r + .02f; x < h - r; x += 2 * r + .02f)
            pumpkin(k, Vec3(x, y, z + pick(rng, -.03f, .03f)), r * pick(rng, .88f, 1.03f), 0, rng, rnd(rng) * 6);
    }
    for (int i = 0; i < 3; ++i)
        pumpkin(k, Vec3(-h + .3f + (2 * h - .6f) * .5f * (float)i + pick(rng, -.1f, .1f), 0, .92f), pick(rng, .22f, .31f), i == 1 ? 1 : 0, rng);
    k.pipe(k[S::Wood], Vec3(h - .15f, .6f, -.4f), Vec3(h - .15f, 1.72f, -.4f), .02f, kWood, 4);
    k.box(k[S::Wood], h - .55f, 1.52f, -.38f, .52f, .22f, .015f, kDark, nystreet::Whole);
    words(k, k[S::Plaster], "PUMPKINS", Vec3(h - .55f, 1.61f, -.362f), .14f, Vec3(.76f, .30f, .04f), .95f);
    words(k, k[S::Moulded], p.seed & 1 ? "5 EACH  3 FOR 12" : "BY THE POUND", Vec3(h - .55f, 1.41f, -.362f), .09f, kWhite, .95f);
    k.solid(0, .33f, .05f, h, .33f, .58f, Surface::Wood);
}
void webOf(Kit& k, const Vec3& c, float r, int rays, uint32_t& rng, float from = 0, float to = TWO_PI) {
    // Rays, and a thread that sags between them, in the plane z = 0.
    SimpleMeshData& m = k[S::Plaster];
    std::vector<Vec3> tip;
    std::vector<float> len;
    for (int i = 0; i <= rays; ++i) {
        const float a = from + (to - from) * (float)i / (float)rays;
        len.push_back(r * pick(rng, .8f, 1.1f));
        tip.push_back(Vec3(std::sin(a), std::cos(a), 0));
    }
    if (to - from > 6.2f) { tip.back() = tip.front(); len.back() = len.front(); }
    for (int i = 0; i <= rays; ++i) k.pipe(m, c, c + tip[(size_t)i] * len[(size_t)i], .006f, kWeb, 3);
    for (int g = 1; g <= 5; ++g)
        for (int i = 0; i < rays; ++i) {
            const float q = .19f * (float)g;
            const Vec3 a = c + tip[(size_t)i] * (len[(size_t)i] * q), b = c + tip[(size_t)i + 1] * (len[(size_t)i + 1] * q),
                       d = lerp(mid(a, b), c, .10f);
            k.pipe(m, a, d, .004f, kWeb, 3);
            k.pipe(m, d, b, .004f, kWeb, 3);
        }
}
void spider(Kit& k, const Vec3& c, float s, const Vec3& body, bool eyes) {
    // Seen from above, spread on the plane z = 0, head up; its legs are two joints each.
    SimpleMeshData& m = k[S::Plaster];
    k.ball(m, c.x, c.y - .20f * s, c.z + .15f * s, .19f * s, .25f * s, .16f * s, body, 6, 9);
    k.ball(m, c.x, c.y + .10f * s, c.z + .11f * s, .12f * s, .12f * s, .10f * s, body * 1.25f, 5, 8);
    for (float e : { -1.0f, 1.0f })
        for (int i = 0; i < 4; ++i) {
            const float a = .55f + .62f * (float)i;
            const Vec3 d(e * std::sin(a), std::cos(a), 0), r = c + Vec3(e * .08f * s, .06f * s - .04f * s * (float)i, .10f * s),
                                                           n = r + d * (.38f * s) + Vec3(0, .06f * s, .28f * s),
                                                           f = r + d * (.80f * s) - Vec3(0, 0, .10f * s) + Vec3(0, (i < 2 ? .10f : -.12f) * s, 0);
            k.pipe(m, r, n, .026f * s, body, 5);
            k.pipe(m, n, f, .018f * s, body, 5);
        }
    if (eyes) for (float e : { -.05f, .05f }) bulb(k, c + Vec3(e * s, .17f * s, .19f * s), .025f * s, kRedLight);
    for (int i = 0; i < 3; ++i)
        k.tri(m, Vec3(0, 0, 1), c + Vec3(-.06f * s, (-.10f - .11f * (float)i) * s, .312f * s),
              c + Vec3(.06f * s, (-.10f - .11f * (float)i) * s, .312f * s), c + Vec3(0, (-.18f - .11f * (float)i) * s, .318f * s), kPurple * 2.0f);
}
void web(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Between two walls of a doorway or over a railing; size.x its radius. Purple lamps in it.
    webOf(k, Vec3(0, 0, .04f), p.size.x, 11, rng); spider(k, Vec3(p.size.x * .25f, -p.size.x * .2f, .05f), p.size.x * .38f, kRag, true);
    for (int i = 0; i < 9; ++i) {
        const float a = .7f * (float)i;
        bulb(k, Vec3(p.size.x * .72f * std::sin(a), p.size.x * .72f * std::cos(a), .06f), .018f, i & 1 ? Vec3(.6f, .10f, 1.0f) : kGoldLight);
    }
}
void wallSpider(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On the front of a whole house, three floors wide in its legs, and its web below the cornice.
    const float s = p.size.x;
    webOf(k, Vec3(-s * .1f, s * .15f, .05f), s * .85f, 13, rng);
    spider(k, Vec3(0, 0, .06f), s * .95f, kRag, true);
    k.lamp(0, -s * .2f, 1.2f, Vec3(.55f, .15f, 1.0f), 2.6f, 9);
}
void skeleton(Kit& k, const Vec3& foot, float h, int pose) {
    Kit q = k.in(foot.x, foot.y, foot.z); SimpleMeshData& m = q[S::Plaster]; const float t = .012f * h; const Vec3 b = kBone;
    const Vec3 hip(0, pose == 1 ? .30f * h : .52f * h, pose == 1 ? -.05f * h : 0), neck = hip + Vec3(0, .30f * h, pose == 1 ? -.04f * h : 0);
    q.pipe(m, hip, neck, t, b, 5); q.ball(m, hip.x, hip.y, hip.z, .085f * h, .035f * h, .05f * h, b, 4, 8);
    for (int i = 0; i < 6; ++i) {
        const float y = hip.y + (.10f + .032f * (float)i) * h, w = (.070f + .010f * (float)std::min(i, 3)) * h;
        std::vector<Vec3> l;
        for (int j = 0; j <= 6; ++j) {
            const float a = PI * (.08f + .84f * (float)j / 6.0f) - HALF_PI;
            l.push_back(Vec3(w * std::sin(a), y - .010f * h * std::cos(a), neck.z + .055f * h * std::cos(a)));
        }
        for (size_t j = 0; j + 1 < l.size(); ++j) q.pipe(m, l[j], l[j + 1], t * .55f, b, 4);
    }
    const Vec3 sk = neck + Vec3(0, .10f * h, .01f * h);
    q.ball(m, sk.x, sk.y, sk.z, .058f * h, .066f * h, .066f * h, b * 1.08f, 6, 9);
    q.box(m, sk.x, sk.y - .058f * h, sk.z + .030f * h, .036f * h, .018f * h, .028f * h, b, nystreet::Whole);
    for (float e : { -.022f, .022f }) q.ball(m, sk.x + e * h, sk.y + .004f * h, sk.z + .058f * h, .014f * h, .015f * h, .010f * h, kDark, 4, 6);
    for (int i = -2; i <= 2; ++i)
        q.box(m, sk.x + .012f * h * (float)i, sk.y - .044f * h, sk.z + .059f * h, .003f * h, .008f * h, .002f * h, kDark, nystreet::Front);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 sh = neck + Vec3(e * .095f * h, -.02f * h, 0);
        q.pipe(m, neck, sh, t * .8f, b, 4);
        const Vec3 el =
                       pose == 2 && e > 0 ? sh + Vec3(.09f * h, .12f * h, .04f * h) : sh + Vec3(e * .05f * h, -.16f * h, pose == 1 ? .06f * h : .01f),
                   ha = pose == 2 && e > 0 ? el + Vec3(.03f * h, .16f * h, .02f * h)
                                           : el + Vec3(e * .01f * h, -.14f * h, pose == 1 ? .10f * h : .05f * h);
        q.pipe(m, sh, el, t * .8f, b, 5);
        q.pipe(m, el, ha, t * .65f, b, 5);
        for (int f = -1; f <= 1; ++f)
            q.pipe(m, ha, ha + normalizeSafe(ha - el, Vec3(0, -1, 0)) * (.045f * h) + Vec3(.014f * h * (float)f, 0, 0), t * .35f, b, 3);
        const Vec3 j = hip + Vec3(e * .055f * h, -.01f * h, 0),
                   kn = pose == 1 ? j + Vec3(e * .03f * h, .05f * h, .23f * h) : j + Vec3(e * .01f * h, -.25f * h, .02f * h),
                   an = pose == 1 ? Vec3(kn.x, .02f * h, kn.z + .03f * h) : Vec3(kn.x, .02f * h, 0);
        q.pipe(m, j, kn, t, b, 5);
        q.ball(m, kn.x, kn.y, kn.z, t * 1.5f, t * 1.5f, t * 1.5f, b, 3, 6);
        q.pipe(m, kn, an, t * .85f, b, 5);
        q.box(m, an.x, .012f * h, an.z + .035f * h, .016f * h, .010f * h, .045f * h, b, nystreet::Whole);
    }
}
void bones(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // One who waits on a chair with a paper, one who waves from a lamp post, one with a dog.
    switch (p.seed % 3u) {
    case 0:
        k.box(k[S::Wood], 0, .43f, -.10f, .24f, .02f, .23f, kWood, nystreet::Whole);
        for (float e : { -.21f, .21f }) {
            k.box(k[S::Wood], e, .21f, .10f, .02f, .21f, .02f, kWood);
            k.box(k[S::Wood], e, .50f, -.30f, .02f, .50f, .02f, kWood);
        }
        k.box(k[S::Wood], 0, .85f, -.30f, .20f, .12f, .012f, kWood, nystreet::Whole);
        skeleton(k, Vec3(0, 0, -.06f), 1.62f, 1);
        k.sheet(k[S::Plaster], Vec3(0, .5f, 1), Vec3(-.26f, .98f, .24f), Vec3(.26f, .98f, .24f), Vec3(.26f, .68f, .36f), Vec3(-.26f, .68f, .36f),
                kWhite, true);
        k.lathe(k[S::Plaster], 0, 1.215f, -.14f, { { .20f, 0 }, { .19f, .02f }, { .11f, .03f }, { .10f, .12f }, { 0, .13f } }, Vec3(.35f, .26f, .16f),
                10);
        break;
    case 1:
        skeleton(k, Vec3(0, .02f, 0), 1.70f, 2);
        k.pipe(k[S::Ironwork], Vec3(0, 0, -.12f), Vec3(0, 1.3f, -.06f), .012f, kIron, 4);
        k.lathe(k[S::Moulded], 0, 1.60f, .01f, { { .17f, 0 }, { .10f, .02f }, { .105f, .20f }, { 0, .205f } }, kDark, 11);
        break;
    default: {
        skeleton(k, Vec3(-.25f, .02f, 0), 1.66f, 0);
        Kit d = k.in(.42f, 0, .12f, .5f);
        SimpleMeshData& m = d[S::Plaster];
        for (float e : { -.07f, .07f })
            for (float z : { -.20f, .20f }) d.pipe(m, Vec3(e, 0, z), Vec3(e * .6f, .32f, z), .011f, kBone, 4);
        d.pipe(m, Vec3(0, .33f, -.24f), Vec3(0, .35f, .25f), .013f, kBone, 5);
        for (int i = 0; i < 5; ++i) d.hoop(m, Vec3(0, .28f, .02f + .045f * (float)i), Vec3(0, 0, 1), .055f, .066f, kBone, 9);
        d.pipe(m, Vec3(0, .35f, .25f), Vec3(0, .47f, .36f), .013f, kBone, 4);
        d.ball(m, 0, .50f, .40f, .045f, .045f, .075f, kBone, 4, 7);
        d.pipe(m, Vec3(0, .34f, -.24f), Vec3(0, .46f, -.38f), .009f, kBone, 4);
        std::vector<Vec3> l = hanging(Vec3(-.05f, .72f, .1f), Vec3(.50f, .42f, .40f), .10f, 5);
        wire(k, l, .006f, kRibbon);
        break;
    }
    }
    k.solid(0, .5f, 0, .25f, .5f, .22f, Surface::Wood); (void)rng;
}
void ghost(Kit& k, const Vec3& top, float r, float drop, uint32_t& rng) {
    // A sheet over a ball, hung by its crown: it widens and frays.
    SimpleMeshData& m = k[S::Plaster];
    const int n = 10;
    Vec3 ring[4][10];
    const float w[4] = { .50f, .82f, .98f, 1.35f }, y[4] = { -.12f, -.42f, -1.1f, -drop / r };
    const Vec3 sway(pick(rng, -.14f, .14f), 0, pick(rng, -.14f, .14f));
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n, f = j > 1 ? 1.0f + .20f * (i & 1 ? 1.0f : -1.0f) : 1.0f;
            ring[j][i] = top + circle(a, r * w[j] * f) + Vec3(0, r * y[j] - (j == 3 ? pick(rng, 0, .35f * r) : 0.0f), 0) + sway * (float)j * .5f;
        }
    for (int i = 0; i < n; ++i) {
        const int e = (i + 1) % n;
        const Vec3 o = circle(TWO_PI * ((float)i + .5f) / (float)n, 1);
        k.tri(m, o + Vec3(0, 2, 0), top, ring[0][i], ring[0][e], kWhite * 1.1f);
        for (int j = 0; j < 3; ++j)
            k.sheet(m, o, ring[j][i], ring[j][e], ring[j + 1][e], ring[j + 1][i], kWhite * (1.08f - .10f * (float)(i & 1)), j == 2);
    }
    for (float e : { -1.0f, 1.0f })
        k.ball(m, top.x + e * r * .30f + sway.x * .4f, top.y - r * .52f, top.z + r * .80f + sway.z * .4f, r * .13f, r * .19f, r * .07f, kDark, 4, 6);
    k.ball(m, top.x + sway.x * .5f, top.y - r * .92f, top.z + r * .92f + sway.z * .5f, r * .14f, r * .20f, r * .06f, kDark, 4, 6);
}
void treeGhosts(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Three or four of them in one street tree, under its crown, over people's heads.
    const int n = 3 + (int)(p.seed & 1);
    for (int i = 0; i < n; ++i) {
        const Vec3 q = circle(2.2f * (float)i + .4f, p.size.x * pick(rng, .45f, .8f));
        const float y = p.size.y * .58f + .25f * (float)(i % 2);
        Kit g = k.in(q.x, y, q.z, 2.2f * (float)i + .4f);
        ghost(g, Vec3(0, 0, 0), pick(rng, .15f, .21f), pick(rng, .62f, .85f), rng);
        k.pipe(k[S::Enamel], Vec3(q.x, y, q.z), Vec3(q.x * .9f, y + .7f, q.z * .9f), .004f, kWhite, 3);
    }
}
void wallBats(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Cut out of card, a swarm going up from the door to the roof: size.x wide, size.y high.
    SimpleMeshData& m = k[S::Plaster];
    const int n = 16;
    for (int i = 0; i < n; ++i) {
        const float t = (float)i / (float)n;
        const Vec3 c(p.size.x * (std::sin(2.6f * t + .3f) * (.3f + .7f * t) + pick(rng, -.18f, .18f)), p.size.y * t, .07f);
        const float s = pick(rng, .16f, .30f), a = pick(rng, -.6f, .6f);
        auto at = [&](float x, float y, float z) {
            return c + Vec3(s * (x * std::cos(a) - y * std::sin(a)), s * (x * std::sin(a) + y * std::cos(a)), z);
        };
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 r = at(0, .16f, 0), w = at(e * .55f, .36f, .09f), tip = at(e * 1.15f, .05f, .16f), b = at(e * .72f, -.08f, .09f),
                       g = at(e * .38f, -.02f, .05f), d = at(0, -.30f, 0);
            k.tri(m, Vec3(0, 0, 1), r, w, g, kRag);
            k.tri(m, Vec3(0, 0, 1), w, tip, b, kRag * 1.5f);
            k.tri(m, Vec3(0, 0, 1), w, b, g, kRag * 1.2f);
            k.tri(m, Vec3(0, 0, 1), r, g, d, kRag);
            k.tri(m, Vec3(0, 0, 1), at(e * .02f, .15f, 0), at(e * .14f, .15f, 0), at(e * .11f, .32f, .01f), kRag);
        }
    }
}
void yardStones(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Foam gravestones with invented dead, a hand out of the ground, a green lamp.
    static const char* const who[8] = { "LATE AGAIN", "OTTO MISSED IT", "NO PARKING",   "ASK MARGE",
                                        "I TOLD YOU", "THE LANDLORD",   "BACK AT NINE", "GRAN'S STEW" };
    const float h = p.size.x;
    const int n = std::max(2, (int)(h * 2 / .75f));
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i < n; ++i) {
        Kit q = k.in(-h + 2 * h * ((float)i + .5f) / (float)n, 0, pick(rng, -.12f, .10f), pick(rng, -.2f, .2f));
        const Vec3 c = Vec3(.34f, .35f, .34f) * pick(rng, .8f, 1.15f);
        const float w = pick(rng, .20f, .27f), y = pick(rng, .42f, .62f);
        q.box(q[S::Stone], 0, .5f * y, 0, w, .5f * y, .05f, c, nystreet::Whole);
        for (int j = 0; j < 6; ++j) {
            const float a0 = -HALF_PI + PI * (float)j / 6.0f, a1 = -HALF_PI + PI * (float)(j + 1) / 6.0f;
            const Vec3 A(w * std::sin(a0), y + w * .7f * std::cos(a0), 0), B(w * std::sin(a1), y + w * .7f * std::cos(a1), 0), z(0, 0, .05f);
            q.tri(q[S::Stone], Vec3(0, 0, 1), Vec3(0, y, .05f), A + z, B + z, c);
            q.tri(q[S::Stone], Vec3(0, 0, -1), Vec3(0, y, -.05f), A - z, B - z, c);
            q.sheet(q[S::Stone], mid(A, B) - Vec3(0, y - .1f, 0), A - z, A + z, B + z, B - z, c);
        }
        words(q, m, "R I P", Vec3(0, y + .02f, .056f), .09f, c * .35f, w * 1.6f);
        words(q, m, who[(p.seed + (uint32_t)i * 3u) % 8u], Vec3(0, y * .62f, .056f), .075f, c * .35f, w * 1.75f);
    }
    for (int q = 0; q < 2; ++q) {
        const Vec3 a(pick(rng, -h * .8f, h * .8f), 0, .30f);
        k.pipe(m, a, a + Vec3(.03f, .22f, 0), .032f, Vec3(.30f, .38f, .22f), 6);
        for (int f = 0; f < 4; ++f)
            k.pipe(m, a + Vec3(.0f + .02f * (float)f, .21f, 0), a + Vec3(-.05f + .05f * (float)f, .31f, .04f), .010f, Vec3(.30f, .38f, .22f), 4);
    }
    bulb(k, Vec3(0, .06f, .35f), .05f, kSlime); k.lamp(0, .35f, .45f, Vec3(.25f, 1, .25f), 1.2f, 4);
}
void strawMan(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    SimpleMeshData& m = k[S::Plaster];
    const float y = p.size.y;
    k.pipe(k[S::Wood], Vec3(0, 0, -.05f), Vec3(0, y, -.05f), .025f, kWood, 5);
    k.pipe(k[S::Wood], Vec3(-.72f, y * .78f, -.05f), Vec3(.72f, y * .78f, -.05f), .02f, kWood, 5);
    const Vec3 shirt = kSix[p.seed % 6u];
    k.lathe(m, 0, y * .48f, 0, { { .17f, 0 }, { .20f, .12f }, { .21f, y * .26f }, { .10f, y * .33f } }, shirt, 9);
    for (int i = 0; i < 4; ++i) k.lathe(m, 0, y * (.51f + .065f * (float)i), 0, { { .208f, 0 }, { .208f, .03f } }, shirt * .5f, 9);
    for (float e : { -1.0f, 1.0f }) {
        k.pipe(m, Vec3(e * .15f, y * .78f, 0), Vec3(e * .60f, y * .76f, .02f), .065f, shirt, 7);
        k.pipe(m, Vec3(e * .09f, y * .49f, 0), Vec3(e * .13f, y * .14f, .02f), .080f, Vec3(.07f, .11f, .22f), 7);
        for (int i = 0; i < 9; ++i) {
            k.pipe(m, Vec3(e * .60f, y * .76f, .02f),
                   Vec3(e * .74f + pick(rng, -.03f, .03f), y * .76f + pick(rng, -.12f, .06f), pick(rng, -.05f, .1f)), .005f, kStraw, 3);
            k.pipe(m, Vec3(e * .13f, y * .15f, .02f), Vec3(e * .13f + pick(rng, -.09f, .09f), y * .05f, pick(rng, -.05f, .1f)), .005f, kStraw, 3);
        }
    }
    if (p.seed & 1) pumpkin(k, Vec3(0, y * .86f, 0), .16f, 1 + (int)(p.seed >> 2) % 5, rng);
    else {
        k.ball(m, 0, y * .93f, 0, .135f, .16f, .135f, Vec3(.55f, .42f, .24f), 6, 9);
        for (float e : { -.05f, .05f }) k.ball(m, e, y * .94f + .02f, .125f, .02f, .02f, .012f, kDark, 3, 6);
        k.box(m, 0, y * .90f, .128f, .05f, .006f, .004f, kDark, nystreet::Front);
    }
    k.lathe(m, 0, y * .93f + .12f, 0, { { .27f, 0 }, { .26f, .015f }, { .13f, .03f }, { .09f, .20f }, { 0, .21f } }, Vec3(.40f, .27f, .10f), 11);
    k.ball(m, .52f, y * .82f, 0, .05f, .045f, .08f, kRag, 4, 7);
    k.ball(m, .52f, y * .82f + .05f, .07f, .03f, .03f, .035f, kRag, 4, 6);
    k.pipe(m, Vec3(.52f, y * .82f + .045f, .10f), Vec3(.52f, y * .82f + .04f, .14f), .007f, kGold, 4);
    k.solid(0, .5f * y, 0, .12f, .5f * y, .12f, Surface::Wood);
}
void cauldron(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A pot on three legs, two witches made of cloaks and brooms, sweets for whoever dares.
    SimpleMeshData& m = k[S::Plaster];
    k.lathe(k[S::Metal], 0, .14f, 0, { { .16f, 0 }, { .33f, .13f }, { .36f, .30f }, { .28f, .46f }, { .32f, .50f }, { .26f, .50f }, { 0, .42f } },
            Vec3(.035f, .035f, .04f), 13);
    for (int i = 0; i < 3; ++i) {
        const Vec3 q = circle(2.09f * (float)i, .22f);
        k.pipe(k[S::Metal], q + Vec3(0, .2f, 0), q * 1.3f, .025f, kDark, 5);
    }
    k.disc(k.glow(), Vec3(0, .595f, 0), Vec3(0, 1, 0), .27f, kSlime, 13);
    for (int i = 0; i < 9; ++i) {
        const Vec3 q = circle(2.4f * (float)i, .23f * rnd(rng));
        const float r = pick(rng, .025f, .055f);
        k.ball(k.glow(), q.x, .60f, q.z, r, r, r, kSlime * .9f, 3, 6);
    }
    for (int i = 0; i < 7; ++i) {
        const Vec3 q = circle(.9f * (float)i, .15f);
        k.tri(k.glow(), q + Vec3(0, .3f, 0), q + Vec3(-.04f, .02f, 0), q + Vec3(.04f, .02f, 0), q * .7f + Vec3(0, .15f, 0), kFlame);
    }
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 f(e * .78f, 0, -.12f);
        const Vec3 c = e > 0 ? kPurple : Vec3(.03f, .035f, .03f);
        k.lathe(m, f.x, 0, f.z, { { .34f, 0 }, { .24f, .6f }, { .17f, 1.10f }, { .20f, 1.22f }, { .07f, 1.34f } }, c, 10);
        k.ball(m, f.x - e * .02f, 1.45f, f.z + .02f, .10f, .125f, .105f, Vec3(.22f, .42f, .14f), 6, 8);
        k.lathe(m, f.x, 1.53f, f.z, { { .25f, 0 }, { .24f, .012f }, { .11f, .025f }, { .05f, .24f }, { 0, .40f } }, c * .8f, 11);
        k.pipe(m, Vec3(f.x - e * .03f, 1.44f, f.z + .11f), Vec3(f.x - e * .05f, 1.40f, f.z + .22f), .018f, Vec3(.22f, .42f, .14f), 5);
        for (float q : { -.035f, .035f }) bulb(k, Vec3(f.x - e * .02f + q, 1.48f, f.z + .115f), .012f, kGoldLight);
        k.pipe(m, Vec3(f.x - e * .13f, 1.12f, f.z + .04f), Vec3(e * .18f, .92f, .02f), .045f, c, 6);
        k.pipe(k[S::Wood], Vec3(e * .16f, 1.05f, .02f), Vec3(-e * .06f, .50f, .02f), .013f, kWood, 4);
        k.pipe(k[S::Wood], Vec3(f.x + e * .26f, 0, f.z + .1f), Vec3(f.x + e * .20f, 1.55f, f.z), .014f, kWood, 5);
        k.lathe(m, f.x + e * .26f, .02f, f.z + .1f, { { .10f, 0 }, { .06f, .28f }, { .02f, .36f } }, kStraw, 8);
    }
    k.lathe(m, .28f, 0, .55f, { { .12f, 0 }, { .16f, .14f }, { 0, .11f } }, kPumpkin, 10);
    for (int i = 0; i < 12; ++i)
        k.box(m, .28f + pick(rng, -.10f, .10f), .15f + .02f * rnd(rng), .55f + pick(rng, -.10f, .10f), .022f, .012f, .014f, kSix[dice(rng, 6)],
              nystreet::Whole);
    k.lamp(0, .95f, .2f, Vec3(.30f, 1, .20f), 1.8f, 6);
    k.solid(0, .35f, 0, .35f, .35f, .35f);
    for (float e : { -.78f, .78f }) k.solid(e, .8f, -.12f, .25f, .8f, .25f, Surface::Wood);
    (void)p;
}

const Maker table_[] = {
    { SeasonItem::StoopPumpkins, "pumpkins on steps", SeasonLayer::Small, false, false, PM_ROOM(-1.72f, 1.72f, 0, 1.2f, .1f, 2.1f), stoopPumpkins },
    { SeasonItem::PumpkinPile, "pumpkins for sale", SeasonLayer::Small, true, false, PM_ROOM(-s.x, s.x, 0, 1.8f, -.6f, 1.25f), pumpkinPile },
    { SeasonItem::Web, "web", SeasonLayer::Small, false, false, PM_ROOM(-s.x * 1.1f, s.x * 1.1f, -s.x * 1.1f, s.x * 1.1f, 0, .3f), web },
    { SeasonItem::WallSpider, "spider on a house", SeasonLayer::Hung, false, false, PM_ROOM(-s.x, s.x, -s.x * .8f, s.x * 1.15f, 0, 1.25f),
      wallSpider },
    { SeasonItem::Bones, "skeleton", SeasonLayer::Small, true, false, PM_ROOM(-.6f, .75f, 0, 1.95f, -.45f, .55f), bones },
    { SeasonItem::TreeGhosts, "ghosts in a tree", SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, s.y * .35f, s.y * .9f, -s.x, s.x),
      treeGhosts },
    { SeasonItem::WallBats, "bats on a wall", SeasonLayer::Stand, false, false, PM_ROOM(-s.x * 1.4f, s.x * 1.4f, -.3f, s.y + .3f, 0, .25f),
      wallBats },
    { SeasonItem::YardStones, "graves in a yard", SeasonLayer::Small, true, false, PM_ROOM(-s.x, s.x, 0, .95f, -.25f, .55f), yardStones },
    { SeasonItem::StrawMan, "scarecrow", SeasonLayer::Small, true, false, PM_ROOM(-.8f, .8f, 0, s.y * 1.25f, -.3f, .3f), strawMan },
    { SeasonItem::Cauldron, "witches' pot", SeasonLayer::Small, true, false, PM_ROOM(-1.2f, 1.2f, 0, 1.95f, -.5f, .75f), cauldron },
};
} // namespace
Makers frightMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
