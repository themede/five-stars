// The holidays on streets, posts, doors and roofs: everything that is made of light, fir
// and ribbon and hangs. The square with the great tree is in NySeasonsSquare.cpp, the
// shop windows in NySeasonsWindows.cpp.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {

// ---- over the street -----------------------------------------------------------------
// The wire is fixed in the walls of two houses; what hangs from it is as heavy as it looks.
void anchor(Kit& k, const Vec3& p, float side) {
    k.box(k[S::Ironwork], p.x + side * .03f, p.y, p.z, .03f, .10f, .10f, kIron, nystreet::Whole);
    k.pipe(k[S::Brushed], p, p - Vec3(side * .16f, 0, 0), .022f, kSteel, 5);
}
void icicleRow(Kit& k, const std::vector<Vec3>& line, float every, int colour) {
    // Short strings of unequal length under the long one, as sold by the metre.
    const float all = length(line.back() - line.front());
    const int n = std::max(2, (int)(all / (k.rough ? every * 1.8f : every)));
    for (int i = 0; i < n; ++i) {
        const float t = ((float)i + .5f) / (float)n, s = t * (float)(line.size() - 1);
        const size_t a = std::min((size_t)s, line.size() - 2);
        const Vec3 p = lerp(line[a], line[a + 1], s - (float)a);
        static const int long_[5] = { 3, 1, 4, 2, 1 };
        for (int j = 0; j < long_[i % 5]; ++j) bulb(k, p - Vec3(0, .14f + .19f * (float)j, 0), .026f, colour ? kCool : kWarm);
        k.pipe(k[S::Metal], p, p - Vec3(0, .14f + .19f * (float)(long_[i % 5] - 1), 0), .004f, kDark, 3);
    }
}
void lightString(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x, sag = p.size.y;
    const std::vector<Vec3> top = hanging(Vec3(-h, .55f, 0), Vec3(h, .55f, 0), sag * .35f, 10), low = hanging(Vec3(-h, 0, 0), Vec3(h, 0, 0), sag, 14);
    anchor(k, top.front(), -1); anchor(k, top.back(), 1);
    wire(k, top, .011f, kDark); wire(k, low, .009f, kDark);
    const int look = (int)(p.seed % 4u), colour = look == 1 ? 1 : look == 3 ? 2 : 0;
    if (look < 2) { icicleRow(k, low, .50f, colour); bulbs(k, low, .40f, .034f, colour); }
    else if (look == 2) {
        // Three swags between the carrying wire and the low one, a star where they meet.
        for (int i = 0; i < 4; ++i) {
            const float a = -h + 2 * h * (float)i / 4.0f, b = a + .5f * h;
            const auto y = [&](float x) { return -sag * (1.0f - sq(x / h)); };
            const std::vector<Vec3> s = hanging(Vec3(a, y(a) + .35f, 0), Vec3(b, y(b) + .35f, 0), .9f, 8);
            wire(k, s, .008f, kDark); bulbs(k, s, .24f, .036f, 0);
            if (i) star(k, k.glow(), Vec3(a, y(a) + .12f, 0), .34f, .42f, 5, .05f, kGoldLight);
        }
    } else { bulbs(k, low, .34f, .052f, 2, .07f); bulbs(k, top, .60f, .036f, 0); }
    for (int i = 1; i < 8; ++i) {                              // the ties between the two wires
        const float x = -h + 2 * h * (float)i / 8.0f, q = 1.0f - sq(x / h);
        k.pipe(k[S::Metal], Vec3(x, .55f - .35f * sag * q, 0), Vec3(x, -sag * q, 0), .005f, kDark, 3);
    }
    (void)rng;
}
void figureOfLight(Kit& k, int which, float r) {
    // Tube on a flat iron frame, the same from both sides.
    const float t = .022f;
    auto ring = [&](float q, float y, int n, const Vec3& c) {
        std::vector<Vec3> l;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n;
            l.push_back(Vec3(q * std::sin(a), y + q * std::cos(a), 0));
        }
        neon(k, l, t, c, true);
    };
    switch (which % 6) {
    case 0:                                                    // a snowflake
        for (int i = 0; i < 6; ++i) {
            const float a = PI * (float)i / 3.0f; const Vec3 d(std::sin(a), std::cos(a), 0), s(std::cos(a), -std::sin(a), 0);
            neon(k, { d * (.10f * r), d * r }, t, kCool);
            for (float q : { .45f, .72f })
                for (float e : { -1.0f, 1.0f }) neon(k, { d * (q * r), d * ((q + .20f) * r) + s * (e * .20f * r) }, t * .8f, kCool);
        }
        ring(.12f * r, 0, 6, kCool);
        break;
    case 1: {                                                  // a star with rays
        std::vector<Vec3> l;
        for (int i = 0; i < 10; ++i) {
            const float a = PI * (float)i / 5.0f, q = i & 1 ? .42f * r : r;
            l.push_back(Vec3(q * std::sin(a), q * std::cos(a), 0));
        }
        neon(k, l, t * 1.2f, kGoldLight, true);
        for (int i = 0; i < 5; ++i) {
            const float a = TWO_PI * (float)i / 5.0f;
            neon(k, { Vec3(0, 0, 0), Vec3(.8f * r * std::sin(a), .8f * r * std::cos(a), 0) }, t * .7f, kWarm);
        }
        break;
    }
    case 2:                                                    // two bells and a bow
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 c(e * .42f * r, -.10f * r, 0);
            neon(k,
                 { c + Vec3(-.36f * r, -.44f * r, 0), c + Vec3(-.24f * r, -.10f * r, 0), c + Vec3(-.17f * r, .30f * r, 0), c + Vec3(0, .46f * r, 0),
                   c + Vec3(.17f * r, .30f * r, 0), c + Vec3(.24f * r, -.10f * r, 0), c + Vec3(.36f * r, -.44f * r, 0) },
                 t, kGoldLight, true);
            bulb(k, c - Vec3(0, .54f * r, 0), .10f * r, kRedLight);
            neon(k, { Vec3(0, .42f * r, 0), Vec3(e * .40f * r, .72f * r, 0), Vec3(e * .46f * r, .42f * r, 0) }, t, kRedLight, true);
        }
        break;
    case 3:                                                    // a fir with a star on it
        for (int i = 0; i < 3; ++i) {
            const float y = .62f * r - .50f * r * (float)i, w = (.34f + .20f * (float)i) * r;
            neon(k, { Vec3(0, y + .10f * r, 0), Vec3(-w, y - .50f * r, 0), Vec3(w, y - .50f * r, 0) }, t, kGreenLight, true);
        }
        star(k, k.glow(), Vec3(0, .88f * r, 0), .20f * r, .42f, 5, .03f, kGoldLight);
        neon(k, { Vec3(-.10f * r, -.92f * r, 0), Vec3(-.10f * r, -1.12f * r, 0), Vec3(.10f * r, -1.12f * r, 0), Vec3(.10f * r, -.92f * r, 0) }, t,
             kGoldLight);
        break;
    case 4:                                                    // a candle in a wreath
        ring(.92f * r, 0, 18, kGreenLight); ring(.76f * r, 0, 16, kGreenLight);
        neon(k, { Vec3(-.13f * r, -.55f * r, 0), Vec3(-.13f * r, .10f * r, 0), Vec3(.13f * r, .10f * r, 0), Vec3(.13f * r, -.55f * r, 0) }, t,
             kRedLight, true);
        neon(k, { Vec3(0, .14f * r, 0), Vec3(-.12f * r, .32f * r, 0), Vec3(0, .60f * r, 0), Vec3(.12f * r, .32f * r, 0) }, t, kGoldLight, true);
        break;
    default:                                                   // a sledge bell of rings
        ring(r, 0, 20, kWarm); ring(.66f * r, 0, 14, kRedLight); ring(.32f * r, 0, 10, kWarm);
        for (int i = 0; i < 8; ++i) {
            const float a = PI * (float)i / 4.0f;
            bulb(k, Vec3(.83f * r * std::sin(a), .83f * r * std::cos(a), 0), .05f, kGoldLight);
        }
        break;
    }
}
void lightMotif(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x, sag = p.size.y;
    const std::vector<Vec3> top = hanging(Vec3(-h, .5f, 0), Vec3(h, .5f, 0), sag, 12);
    anchor(k, top.front(), -1); anchor(k, top.back(), 1);
    wire(k, top, .012f, kDark);
    // Fir rope out of both walls, thinning to the middle, where the figure hangs.
    const float r = clampf(h * .16f, .85f, 1.25f), y = .5f - sag;
    for (float e : { -1.0f, 1.0f }) {
        std::vector<Vec3> g;
        for (int i = 0; i <= 7; ++i) {
            const float x = lerpf(h, r + .25f, (float)i / 7.0f);
            g.push_back(Vec3(e * x, .5f - sag * (1.0f - sq(x / h)) - .06f - .22f * std::fabs(std::sin(PI * (float)i / 3.5f)), 0));
        }
        garland(k, g, .10f, rng, 0, .3f);
        bow(k, Vec3(e * (r + .30f), y + .02f, 0), .34f, kRibbon);
    }
    Kit c = k.in(0, y - r * .15f, 0);
    k.pipe(k[S::Metal], Vec3(-.5f * r, y, 0), Vec3(-.4f * r, y + .3f, 0), .007f, kDark, 3);
    k.pipe(k[S::Metal], Vec3(.5f * r, y, 0), Vec3(.4f * r, y + .3f, 0), .007f, kDark, 3);
    figureOfLight(c, (int)(p.seed % 6u), r);
}

// ---- on lamp posts ---------------------------------------------------------------------
void postGarland(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float lamp = p.size.y, r = .20f;
    std::vector<Vec3> l;
    const int turns = lamp > 5.5f ? 5 : 3, n = turns * 6;
    for (int i = 0; i <= n; ++i) {
        const Vec3 q = circle(TWO_PI * (float)i / 6.0f, r - .04f * (float)i / (float)n);
        l.push_back(Vec3(q.x, .75f + (lamp - 1.6f) * (float)i / (float)n, q.z));
    }
    garland(k, l, .085f, rng, (int)(p.seed % 3u) == 2 ? 2 : 0, .35f);
    bow(k, Vec3(0, lamp - .72f, .12f), .52f, p.seed & 8 ? kGold : kRibbon);
}
void postFigure(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float lamp = p.size.y, y = lamp > 5.5f ? 4.95f : 3.35f, r = lamp > 5.5f ? .62f : .42f;
    // A bracket with a stay, and the figure flat along it, so that it is met face on by
    // whoever walks or drives down the street.
    k.pipe(k[S::Ironwork], Vec3(.05f, y + r + .10f, 0), Vec3(.24f + 2 * r, y + r + .10f, 0), .02f, kIron, 5);
    k.pipe(k[S::Ironwork], Vec3(.05f, y + r + .42f, 0), Vec3(.20f + 1.4f * r, y + r + .10f, 0), .010f, kIron, 4);
    k.box(k[S::Ironwork], 0, y + r + .10f, 0, .085f, .05f, .085f, kIron, nystreet::Whole);
    Kit c = k.in(.20f + r, y, 0);
    figureOfLight(c, (int)((p.seed >> 3) % 6u), r);
    for (float e : { -.6f, .6f })
        k.pipe(k[S::Ironwork], Vec3(.20f + r + e * r, y + r * .72f, 0), Vec3(.20f + r + e * r, y + r + .10f, 0), .006f, kIron, 3);
    std::vector<Vec3> l;
    for (int i = 0; i <= 6; ++i) {
        const Vec3 q = circle(TWO_PI * (float)i / 5.0f, .15f);
        l.push_back(Vec3(q.x, y - r + .9f * r * (float)i / 6.0f, q.z));
    }
    garland(k, l, .07f, rng, 0, .2f);
}

// ---- on doors and walls ----------------------------------------------------------------
void wreathOf(Kit& k, float r, uint32_t& rng, int lit, const Vec3& ribbon) {
    std::vector<Vec3> l;
    for (int i = 0; i <= 12; ++i) { const float a = TWO_PI * (float)i / 12.0f; l.push_back(Vec3(r * std::sin(a), r * std::cos(a), .07f + r * .10f)); }
    garland(k, l, r * .30f, rng, lit, 1.4f);
    Kit b = k.in(0, -r * .82f, .10f + r * .30f);
    bow(b, Vec3(0, 0, 0), r * .85f, ribbon);
    if (r > .4f) for (int i = 0; i < 5; ++i) {                  // cones and gilt balls between the twigs
        const float a = 1.0f + 1.05f * (float)i;
        const Vec3 c(r * std::sin(a), r * std::cos(a), .10f + r * .42f);
        k.ball(k[S::GoldLeaf], c.x, c.y, c.z, r * .09f, r * .09f, r * .09f, i & 1 ? kGold : kSilver, 4, 7);
    }
}
void doorWreath(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    static const Vec3 r[4] = { kRibbon, kGold, { .45f, .46f, .50f }, { .10f, .16f, .30f } };
    wreathOf(k, p.size.x, rng, p.seed & 4 ? 0 : -1, r[(p.seed >> 5) % 4u]);
}
void wallWreath(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    wreathOf(k, p.size.x, rng, 0, kRibbon);
    // The iron it hangs from, and the lamp over it that a hotel would pay for.
    k.box(k[S::Ironwork], 0, p.size.x * 1.42f, .05f, .05f, .05f, .05f, kIron, nystreet::Whole);
    k.pipe(k[S::Ironwork], Vec3(0, p.size.x * 1.42f, .06f), Vec3(0, p.size.x * 1.05f, .10f), .014f, kIron, 4);
}
void shopSwag(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x;
    const int n = std::max(1, (int)std::lround(h * 2.0f / 1.5f));
    for (int i = 0; i < n; ++i) {
        const float a = -h + 2 * h * (float)i / (float)n, b = a + 2 * h / (float)n;
        garland(k, hanging(Vec3(a, 0, .10f), Vec3(b, 0, .10f), .24f, 6), .085f, rng, (int)(p.seed % 3u), .6f);
    }
    for (int i = 0; i <= n; ++i) {
        const float x = -h + 2 * h * (float)i / (float)n;
        bow(k, Vec3(x, .02f, .17f), .26f, p.seed & 16 ? kGold : kRibbon);
    }
}
void paneBulbs(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x, y = p.size.y;
    const std::vector<Vec3> l = { { -h, 0, .03f }, { -h, y, .03f }, { h, y, .03f }, { h, 0, .03f } };
    wire(k, l, .006f, kDark);
    bulbs(k, l, .21f, .026f, (int)(p.seed % 3u), .0f);
    if (p.seed & 32) {                                         // cut-paper flakes stuck to the glass
        for (int i = 0; i < (int)(h * 3.0f); ++i) {
            const Vec3 c(pick(rng, -h * .9f, h * .9f), pick(rng, y * .35f, y * .92f), .012f);
            const float r = pick(rng, .07f, .15f);
            star(k, k[S::Moulded], c, r, .28f, 6, .004f, kWhite, rnd(rng));
        }
    }
}
void windowCandles(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Either an arch of seven electric candles or one in each lower corner; now and then a
    // string round the whole frame. All stand on the sill, outside the glass by a finger.
    const float h = p.size.x, y = p.size.y;
    const int look = (int)(p.seed % 5u);
    if (look <= 1) {
        for (int i = 0; i < 7; ++i) {
            const float x = -.30f + .10f * (float)i, up = .10f + .17f * (1.0f - sq(x / .34f));
            k.pipe(k[S::Moulded], Vec3(x, 0, .10f), Vec3(x, up, .10f), .011f, kWhite, 5);
            bulb(k, Vec3(x, up + .025f, .10f), .020f, kWarm);
        }
        k.box(k[S::Wood], 0, .02f, .10f, .34f, .02f, .03f, kRibbon * .9f, nystreet::Whole);
    } else if (look == 2) {
        for (float e : { -1.0f, 1.0f }) {
            k.pipe(k[S::Moulded], Vec3(e * h * .7f, 0, .10f), Vec3(e * h * .7f, .22f, .10f), .013f, kWhite, 5);
            bulb(k, Vec3(e * h * .7f, .25f, .10f), .026f, kWarm);
        }
    } else {
        const std::vector<Vec3> l = { { -h, 0, .06f }, { -h, y, .06f }, { h, y, .06f }, { h, 0, .06f }, { -h, 0, .06f } };
        wire(k, l, .005f, kDark);
        bulbs(k, l, .17f, .021f, look == 3 ? 2 : 1, 0);
    }
    if (look == 0) { Kit w = k.in(0, y * .62f, .02f); wreathOf(w, .17f, rng, -1, kRibbon); }
}
// On a stoop: two potted firs on the lowest step's sides, rope of fir up both handrails.
// The rails are those CityRender draws: x +-1.01, down from 1.53 at z .89 to .60 at 2.35.
void stoopFirs(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    for (float e : { -1.0f, 1.0f }) {
        garland(k,
                { { e * 1.01f, 1.60f, .10f },
                  { e * 1.01f, 1.55f, .50f },
                  { e * 1.01f, 1.58f, .88f },
                  { e * 1.01f, 1.12f, 1.42f },
                  { e * 1.01f, .84f, 1.98f } },
                .07f, rng, (int)(p.seed % 3u), .5f);
        bow(k, Vec3(e * 1.01f, 1.50f, .98f), .24f, kRibbon);
        Kit q = k.in(e * 1.48f, 0, 1.62f);
        q.lathe(q[S::Plaster], 0, 0, 0, { { .15f, 0 }, { .21f, .30f }, { .19f, .30f }, { 0, .28f } },
                e > 0 ? Vec3(.30f, .13f, .08f) : Vec3(.28f, .12f, .08f), 10);
        Fir f;
        f.high = pick(rng, 1.15f, 1.40f);
        f.wide = .34f;
        f.tiers = 5;
        f.sides = 7;
        f.lights = 26;
        f.colour = (int)((p.seed >> 4) % 3u);
        f.stem = .10f;
        fir(q, Vec3(0, .27f, 0), f, rng);
    }
}

// ---- on trees --------------------------------------------------------------------------
void trunkLights(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Wound tight up the trunk and out along the first boughs. size.y: how high the tree is.
    const float top = p.size.y * .46f, colour = (float)(p.seed % 2u);
    std::vector<Vec3> l;
    const int n = k.rough ? 24 : 54;
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n;
        const Vec3 q = circle(TWO_PI * (float)i / 6.0f, lerpf(.17f, .11f, t));
        l.push_back(Vec3(q.x, .25f + (top - .25f) * t, q.z));
    }
    for (size_t i = 0; i < l.size(); ++i) bulb(k, l[i], .020f, colour > 0 ? kCool : kWarm);
    for (int b = 0; b < 6; ++b) {
        const float a = TWO_PI * (float)b / 6.0f + pick(rng, -.3f, .3f), len = p.size.x * pick(rng, .55f, .85f);
        for (int i = 1; i <= 7; ++i) {
            const float t = (float)i / 7.0f;
            const Vec3 q = circle(a + .12f * std::sin(5.0f * t), len * t);
            bulb(k, Vec3(q.x, top + (p.size.y * .80f - top) * t * (1.25f - .25f * t), q.z), .020f, colour > 0 ? kCool : kWarm);
        }
    }
}
void crownLights(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A net of lamps over a small tree, for the trees of the great avenues.
    const float r = p.size.x, h = p.size.y;
    const int n = k.rough ? 44 : 84;
    for (int i = 0; i < n; ++i) {
        const float v = 1.0f - 2.0f * ((float)i + .5f) / (float)n, w = std::sqrt(1.0f - v * v), a = 2.39996f * (float)i;
        bulb(k, Vec3(r * w * std::sin(a), h * (.70f + .24f * v), r * w * std::cos(a)) * pick(rng, .94f, 1.0f), .028f, (p.seed & 1) ? kCool : kWarm);
    }
    for (int i = 0; i < 4; ++i) {                                // balls of light on cords
        const float a = 1.57f * (float)i + .5f; const Vec3 c = circle(a, r * .7f) + Vec3(0, h * (.42f + .03f * (float)i), 0);
        k.pipe(k[S::Metal], c + Vec3(0, .15f, 0), c + Vec3(0, .7f, 0), .005f, kDark, 3);
        k.ball(k.glow(), c.x, c.y, c.z, .13f, .13f, .13f, partyBulb(i), 4, 7);
    }
}

// ---- in front gardens and on roofs -----------------------------------------------------
void yardFigure(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    switch (p.seed % 5u) {
    case 0: {                                                   // two deer of wire and light, one grazing
        Beast b; b.high = 1.15f; b.lit = true; b.neck = 1.0f; beast(k, Vec3(-.38f, 0, .02f), b, .5f);
        b.high = .95f; b.neck = -.35f; beast(k, Vec3(.48f, 0, -.05f), b, -.7f);
        break;
    }
    case 1: {                                                   // a snowman blown up with air, lit from inside
        const float w[3] = { .44f, .33f, .24f }, y[3] = { .40f, .98f, 1.44f };
        for (int i = 0; i < 3; ++i)
            k.ball(i == 1 ? k[S::Moulded] : k.glow(), 0, y[i], 0, w[i], w[i] * .95f, w[i], i == 1 ? kWhite * 1.1f : Vec3(.62f, .66f, .72f), 8, 12);
        k.lathe(k[S::Moulded], 0, 1.62f, 0, { { .30f, 0 }, { .30f, .03f }, { .19f, .035f }, { .20f, .30f }, { 0, .31f } }, kDark, 12);
        k.lathe(k[S::Plaster], 0, 1.655f, 0, { { .197f, 0 }, { .203f, .07f } }, kRibbon, 12);
        k.lathe(k[S::Plaster], 0, 1.18f, 0, { { .24f, 0 }, { .27f, .05f }, { .24f, .11f } }, kRibbon, 10);
        k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(.05f, 1.20f, .28f), Vec3(.20f, 1.20f, .26f), Vec3(.24f, .78f, .33f), Vec3(.10f, .78f, .35f),
                kRibbon * .9f, true);
        k.pipe(k[S::Plaster], Vec3(0, 1.45f, .22f), Vec3(0, 1.43f, .46f), .035f, Vec3(.75f, .25f, .03f), 5);
        for (float e : { -.09f, .09f }) k.ball(k[S::Moulded], e, 1.52f, .215f, .028f, .028f, .02f, kDark, 3, 5);
        for (int i = 0; i < 3; ++i) k.ball(k[S::Moulded], 0, .84f + .13f * (float)i, .325f, .03f, .03f, .02f, kDark, 3, 5);
        break;
    }
    case 2: {                                                   // three sticks of sugar and a sledge of parcels
        for (int i = 0; i < 3; ++i) {
            const float x = -.72f + .30f * (float)i;
            std::vector<Vec3> l = { { x, 0, .1f }, { x, .74f, .1f }, { x + .05f, .88f, .1f }, { x + .15f, .92f, .1f }, { x + .22f, .82f, .1f } };
            for (size_t j = 0; j + 1 < l.size(); ++j)
                for (int s = 0; s < 4; ++s)
                    k.pipe(s & 1 ? k[S::Plaster] : k.glow(), lerp(l[j], l[j + 1], .25f * (float)s), lerp(l[j], l[j + 1], .25f * (float)(s + 1)),
                           .035f, s & 1 ? kWhite : kRedLight, 6);
        }
        Kit q = k.in(.52f, 0, 0, .3f);
        for (float e : { -.20f, .20f }) q.pipe(q[S::Brushed], Vec3(e, .06f, -.5f), Vec3(e, .06f, .5f), .018f, kSteel, 5);
        for (float e : { -.20f, .20f }) q.pipe(q[S::Brushed], Vec3(e, .06f, .5f), Vec3(e, .34f, .62f), .018f, kSteel, 5);
        q.box(q[S::Wood], 0, .20f, 0, .25f, .02f, .48f, kRibbon, nystreet::Whole);
        giftBox(q, Vec3(-.04f, .22f, -.24f), .17f, .13f, .17f, Vec3(.05f, .20f, .30f), kGold, .2f);
        giftBox(q, Vec3(.04f, .22f, .18f), .16f, .18f, .13f, kRibbon, kWhite, -.1f);
        giftBox(q, Vec3(-.02f, .48f, -.22f), .11f, .08f, .11f, kWhite, kFirTip, .5f);
        break;
    }
    case 3: {                                                   // a post box for letters to the north
        k.pipe(k[S::SignBoard], Vec3(-.35f, 0, 0), Vec3(-.35f, .95f, 0), .05f, kWhite, 4);
        k.box(k[S::Metal], -.35f, 1.08f, .06f, .16f, .15f, .26f, kRibbon, nystreet::Whole);
        words(k, k[S::Moulded], "NORTH", Vec3(-.35f, 1.10f, .327f), .06f, kWhite, .28f);
        Kit q = k.in(.38f, 0, -.02f);
        Fir f; f.high = 1.7f; f.wide = .52f; f.tiers = 6; f.sides = 8; f.lights = 60; f.colour = 2; f.balls = .8f; f.stem = .12f;
        fir(q, Vec3(0, 0, 0), f, rng);
        break;
    }
    default:                                                    // hoops of light along the path
        for (int i = 0; i < 4; ++i) {
            const float x = -.75f + .5f * (float)i; std::vector<Vec3> l;
            for (int j = 0; j <= 8; ++j) {
                const float a = PI * (float)j / 8.0f;
                l.push_back(Vec3(x + .21f * std::cos(a), .02f + .42f * std::sin(a), .1f));
            }
            wire(k, l, .008f, kDark); bulbs(k, l, .10f, .022f, i & 1 ? 0 : 2, 0);
        }
        break;
    }
}
void roofSleigh(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On the flat roof of a house, seen against the sky from across the street: x runs
    // along the front, size.x half its length. A sledge and four that pull it.
    const float h = p.size.x;
    Kit q = k.in(-h + .95f, .30f, 0, HALF_PI);
    for (float e : { -.42f, .42f }) {
        neon(q, { { e, .05f, -.95f }, { e, .05f, .75f }, { e, .30f, 1.05f }, { e, .62f, .95f } }, .022f, kGoldLight);
        q.pipe(q[S::Ironwork], Vec3(e, -.30f, -.6f), Vec3(e, .05f, -.6f), .02f, kIron, 4);
        q.pipe(q[S::Ironwork], Vec3(e, -.30f, .5f), Vec3(e, .05f, .5f), .02f, kIron, 4);
    }
    q.sheet(q[S::Plaster], Vec3(0, -1, 0), Vec3(-.42f, .22f, -.8f), Vec3(.42f, .22f, -.8f), Vec3(.42f, .22f, .75f), Vec3(-.42f, .22f, .75f), kRibbon,
            true);
    for (float e : { -.43f, .43f }) {
        const Vec3 s[5] = { { e, .22f, -.85f }, { e, 1.05f, -.95f }, { e, .62f, -.25f }, { e, .72f, .78f }, { e, .22f, .80f } };
        q.tri(q[S::Plaster], Vec3(e, 0, 0), s[0], s[1], s[2], kRibbon);
        q.tri(q[S::Plaster], Vec3(e, 0, 0), s[0], s[2], s[4], kRibbon);
        q.tri(q[S::Plaster], Vec3(e, 0, 0), s[2], s[3], s[4], kRibbon);
        q.tri(q[S::Plaster], Vec3(-e, 0, 0), s[0], s[1], s[2], kRibbon * .6f);
        q.tri(q[S::Plaster], Vec3(-e, 0, 0), s[0], s[2], s[4], kRibbon * .6f);
        q.tri(q[S::Plaster], Vec3(-e, 0, 0), s[2], s[3], s[4], kRibbon * .6f);
        neon(q, { s[1], s[2], s[3] }, .016f, kWarm);
    }
    heap(q, q[S::Plaster], Vec3(0, .25f, -.45f), .40f, .42f, .95f, Vec3(.16f, .22f, .10f), rng, 9, 4, .2f);              // the sack
    for (int i = 0; i < 4; ++i)
        giftBox(q, Vec3(pick(rng, -.2f, .2f), .95f + .05f * (float)i, pick(rng, -.7f, -.25f)), .10f, .09f, .10f, kSix[i], kGold, rnd(rng) * 3);
    Doll d; d.high = 1.25f; d.coat = kRibbon; d.hat = kRibbon; d.arm[1] = 2.2f; doll(q, Vec3(0, .25f, .25f), d);
    const int pairs = std::max(1, std::min(4, (int)((2 * h - 2.6f) / 1.45f)));
    Vec3 last(-h + 1.95f, .95f, 0);
    for (int i = 0; i < pairs; ++i) {
        const float x = -h + 2.75f + 1.45f * (float)i;
        Beast b; b.high = 1.15f; b.lit = true; beast(k, Vec3(x, .30f + .08f * (float)(i % 2), 0), b, HALF_PI);
        if (i == pairs - 1) bulb(k, Vec3(x + .74f, .30f + 1.10f + .08f * (float)(i % 2), 0), .06f, kRedLight);
        neon(k, { last, Vec3(x, 1.05f, 0) }, .008f, kWarm); last = Vec3(x, 1.05f, 0);
        for (float z : { -.24f, .24f }) k.pipe(k[S::Ironwork], Vec3(x + z, 0, 0), Vec3(x + z, .32f, 0), .018f, kIron, 4);
    }
    k.lamp(0, 1.4f, .8f, Vec3(1, .75f, .45f), 1.2f, 9);
}

const Maker table_[] = {
    { SeasonItem::LightString, "string of lights", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y - 1.0f, .7f, -.35f, .35f), lightString },
    { SeasonItem::LightMotif, "figure of light", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y - 1.1f, .7f, -.25f, .25f), lightMotif },
    { SeasonItem::PostGarland, "garland on a post", SeasonLayer::Small, false, false, PM_ROOM(-.35f, .35f, .7f, s.y - .3f, -.35f, .35f),
      postGarland },
    { SeasonItem::PostFigure, "figure on a post", SeasonLayer::Stand, false, true, PM_ROOM(0, 1.65f, 2.5f, 6.1f, -.2f, .2f), postFigure },
    { SeasonItem::DoorWreath, "wreath on a door", SeasonLayer::Small, false, false,
      PM_ROOM(-s.x * 1.4f, s.x * 1.4f, -s.x * 1.8f, s.x * 1.4f, 0, .28f), doorWreath },
    { SeasonItem::WallWreath, "great wreath", SeasonLayer::Stand, false, false, PM_ROOM(-s.x * 1.5f, s.x * 1.5f, -s.x * 1.9f, s.x * 1.5f, 0, .8f),
      wallWreath },
    { SeasonItem::ShopSwag, "garland on a shop", SeasonLayer::Stand, false, false, PM_ROOM(-s.x - .15f, s.x + .15f, -.55f, .22f, 0, .35f), shopSwag },
    { SeasonItem::PaneBulbs, "bulbs round a window", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, -.05f, s.y + .05f, 0, .08f), paneBulbs },
    { SeasonItem::WindowCandles, "candles on a sill", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, 0, s.y, 0, .2f), windowCandles },
    { SeasonItem::StoopFirs, "firs on a stoop", SeasonLayer::Small, true, false, PM_ROOM(-1.75f, 1.75f, 0, 1.9f, 0, 2.05f), stoopFirs },
    { SeasonItem::TrunkLights, "lights up a trunk", SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, .2f, s.y, -s.x, s.x), trunkLights },
    { SeasonItem::CrownLights, "lights in a crown", SeasonLayer::Stand, false, false, PM_ROOM(-s.x, s.x, s.y * .38f, s.y, -s.x, s.x), crownLights },
    { SeasonItem::YardFigure, "figure in a yard", SeasonLayer::Small, true, false, PM_ROOM(-1.0f, 1.0f, 0, 2.0f, -.6f, .65f), yardFigure },
    { SeasonItem::RoofSleigh, "sledge on a roof", SeasonLayer::Hung, false, false, PM_ROOM(-s.x, s.x, 0, 2.6f, -.6f, .6f), roofSleigh },
};
} // namespace
Makers winterMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
