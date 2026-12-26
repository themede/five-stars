// What a hand holds in every season. See NySeasonsThings.h for the frames.
#include "NySeasonsThings.h"
#include "NySeasonsLeaves.h"
#include "NySeasonsKit.h"
#include <cmath>
#include <functional>

namespace pm {

NySeasonsThings::NySeasonsThings() {
    models.resize((size_t)kSeasonThings);
    nyseason::buildHeld(models);
    nyseason::buildWorn(models);
    nyseason::buildPlaced(models);
}
void NySeasonsThings::clear() {
    for (NyModel& m : models) m.at.clear();
}

namespace nyseason {
namespace {
using T = SeasonThing;

// A stick through the fist, from y0 to y1.
void shaft(Kit& k, float y0, float y1, float r = .014f, const Vec3& col = kWood) { k.pipe(k[S::Wood], Vec3(0, y0, 0), Vec3(0, y1, 0), r, col, 6); }

void tools(const std::function<Kit(SeasonThing, float)>& on) {
    {   // The top hand is at the origin, the blade 1.15 below it and turned to the front.
        Kit k = on(T::SnowShovel, 70);
        shaft(k, -1.05f, .06f, .016f);
        k.pipe(k[S::Moulded], Vec3(-.07f, .06f, 0), Vec3(.07f, .06f, 0), .016f, kDark, 6);
        const Vec3 c(.08f, .20f, .42f);
        for (int i = 0; i < 4; ++i) {
            const float a = -.26f + .13f * (float)i, b = a + .13f, bow = .045f;
            auto z = [&](float x) { return bow * (1.0f - sq(x / .26f)) * -1.0f; };
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(a, -1.02f, z(a)), Vec3(b, -1.02f, z(b)), Vec3(b, -1.40f, z(b) + .10f),
                    Vec3(a, -1.40f, z(a) + .10f), c, true);
        }
        k.box(k[S::Brushed], 0, -1.405f, .10f, .26f, .010f, .008f, kSteel, nystreet::Whole);
    }
    {
        Kit k = on(T::Rake, 60);
        shaft(k, -1.35f, .10f, .013f);
        for (int i = 0; i < 11; ++i) {
            const float a = -.5f + .1f * (float)i;
            const Vec3  e(.52f * std::sin(a * 1.1f), -1.68f, .06f + .02f * std::cos(a * 3));
            k.pipe(k[S::Metal], Vec3(.02f * (float)(i - 5) * .2f, -1.34f, 0), e, .005f, Vec3(.50f, .30f, .06f), 3);
            k.pipe(k[S::Metal], e, e + Vec3(0, -.02f, .06f), .005f, Vec3(.50f, .30f, .06f), 3);
        }
        k.box(k[S::Brushed], 0, -1.50f, .025f, .13f, .008f, .006f, kSteel, nystreet::Whole);
    }
    {
        Kit k = on(T::Broom, 60);
        shaft(k, -1.05f, .12f, .013f);
        k.box(k[S::Wood], 0, -1.08f, 0, .20f, .03f, .035f, kWood * .7f, nystreet::Whole);
        for (int i = 0; i < 9; ++i)
            k.box(k[S::Plaster], -.18f + .045f * (float)i, -1.17f, 0, .019f, .07f, .03f, kStraw * (.8f + .03f * (float)(i % 5)), nystreet::Whole);
    }
    {
        Kit k = on(T::CarBrush, 40);
        shaft(k, -.05f, .55f, .012f, kRibbon);
        k.box(k[S::Moulded], 0, .62f, .02f, .03f, .11f, .025f, kDark, nystreet::Whole);
        k.box(k[S::Plaster], 0, .62f, .06f, .022f, .10f, .03f, kBlueLight * .3f, nystreet::Whole);
    }
    {
        Kit k = on(T::IceScraper, 30);
        shaft(k, -.05f, .16f, .012f, kGold);
        k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(-.03f, .16f, 0), Vec3(.03f, .16f, 0), Vec3(.055f, .24f, .02f), Vec3(-.055f, .24f, .02f), kIceBlue,
                true);
    }
    {   // Held by its top handle, the rose ahead.
        Kit k = on(T::WaterCan, 45);
        const Vec3 c(.10f, .32f, .22f);
        k.lathe(k[S::Metal], 0, -.33f, .02f, { { 0, 0 }, { .11f, 0 }, { .11f, .22f }, { .08f, .25f } }, c, 12);
        k.pipe(k[S::Metal], Vec3(0, -.27f, .12f), Vec3(0, -.05f, .38f), .016f, c, 6);
        k.disc(k[S::Metal], Vec3(0, -.04f, .39f), Vec3(0, .35f, 1), .045f, c * 1.3f, 10);
        for (int i = 0; i < 6; ++i) {
            const float a = PI * (float)i / 6.0f, b = PI * (float)(i + 1) / 6.0f;
            k.pipe(k[S::Metal], Vec3(0, -.09f + .09f * std::sin(a), .10f * std::cos(a)), Vec3(0, -.09f + .09f * std::sin(b), .10f * std::cos(b)),
                   .010f, c, 5);
        }
    }
    {
        Kit k = on(T::PaintBrush, 30);
        shaft(k, -.06f, .10f, .011f);
        k.box(k[S::Brushed], 0, .115f, 0, .03f, .02f, .008f, kSteel, nystreet::Whole);
        k.box(k[S::Plaster], 0, .165f, 0, .028f, .035f, .007f, kTeam[1], nystreet::Whole);
    }
    {
        Kit k = on(T::Ladle, 30);
        shaft(k, -.30f, .08f, .007f, kSteel);
        k.lathe(k[S::Metal], 0, -.36f, .02f, { { 0, 0 }, { .04f, .02f }, { .05f, .055f } }, kSilver, 9);
    }
    {
        Kit k = on(T::Tongs, 30);
        for (float e : { -1.0f, 1.0f }) k.pipe(k[S::Metal], Vec3(0, .05f, 0), Vec3(e * .03f, -.30f, .02f), .006f, kSilver, 4);
    }
}

void winter(const std::function<Kit(SeasonThing, float)>& on) {
    {   // Open towards the singer: the pages lean back from the hands.
        Kit k = on(T::Songbook, 40);
        for (float e : { -1.0f, 1.0f }) {
            k.sheet(k[S::Plaster], Vec3(0, .8f, -.6f), Vec3(0, -.06f, -.05f), Vec3(e * .15f, -.045f, -.05f), Vec3(e * .15f, .12f, .10f),
                    Vec3(0, .10f, .10f), kWhite, false);
            k.sheet(k[S::Plaster], Vec3(0, -.8f, .6f), Vec3(0, -.066f, -.045f), Vec3(e * .16f, -.05f, -.045f), Vec3(e * .16f, .125f, .105f),
                    Vec3(0, .10f, .11f), Vec3(.34f, .04f, .05f), false);
            for (int i = 0; i < 5; ++i) {
                const float v = (float)i / 5.0f + .1f;
                k.box(k[S::Moulded], e * .075f, lerpf(-.05f, .11f, v) + .003f, lerpf(-.05f, .10f, v) - .003f, .052f, .002f, .002f, kDark,
                      nystreet::Whole);
            }
        }
    }
    {
        Kit k = on(T::Bell, 40);
        shaft(k, -.03f, .07f, .012f);
        k.lathe(k[S::GoldLeaf], 0, -.14f, 0, { { .065f, 0 }, { .052f, .03f }, { .035f, .08f }, { .012f, .11f } }, kGold, 12);
        k.ball(k[S::Metal], 0, -.14f, 0, .012f, .018f, .012f, kDark, 3, 6);
    }
    uint32_t rng = 77;
    {   // On the shoulder, its butt ahead: the stem runs along z, the origin is where the hand is.
        Kit k = on(T::FirCarried, 90);
        k.pipe(k[S::Wood], Vec3(0, 0, .55f), Vec3(0, 0, -1.4f), .035f, kBark, 6);
        for (int t = 0; t < 6; ++t) {
            const float z = .30f - .30f * (float)t, r = .40f - .055f * (float)t;
            for (int i = 0; i < 9; ++i) {
                const float a = TWO_PI * ((float)i + .5f * (float)(t & 1)) / 9.0f, b = a + .42f;
                const Vec3 p(r * std::cos(a), r * std::sin(a) * .8f, z - .02f), q(r * std::cos(b), r * std::sin(b) * .8f, z - .02f),
                    tip(0, 0, z - .46f);
                k.tri(k[S::Plaster], p + q, p, q, tip, lerp(kFir, kFirTip, rnd(rng)));
                k.tri(k[S::Plaster], Vec3(0, 0, 1), p, q, Vec3(0, 0, z + .10f), kFir * .6f);
            }
        }
    }
    {
        Kit k = on(T::FirNetted, 90);
        k.pipe(k[S::Wood], Vec3(0, 0, .75f), Vec3(0, 0, .5f), .035f, kBark, 6);
        const float r[7] = { .06f, .16f, .17f, .15f, .12f, .08f, .01f };
        for (int j = 0; j < 6; ++j) for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8, b = TWO_PI * (float)(i + 1) / 8, z0 = .55f - .34f * (float)j, z1 = z0 - .34f;
            auto at = [&](float q, float rr, float z) { return Vec3(rr * std::cos(q), rr * std::sin(q), z); };
            k.sheet(k[S::Plaster], Vec3(std::cos(a + .39f), std::sin(a + .39f), .1f), at(a, r[j], z0), at(b, r[j], z0), at(b, r[j + 1], z1),
                    at(a, r[j + 1], z1), lerp(kFir, kFirTip, rnd(rng) * .7f));
            if (i & 1) k.pipe(k[S::Moulded], at(a, r[j] + .006f, z0), at(b, r[j + 1] + .006f, z1), .004f, kWhite, 3);
        }
    }
    {   // Over the shoulder: three loops of wire with bulbs, burning.
        Kit k = on(T::LightCoil, 60);
        for (int l = 0; l < 3; ++l) {
            std::vector<Vec3> ring;
            for (int i = 0; i <= 14; ++i) {
                const float a = TWO_PI * (float)i / 14.0f;
                ring.push_back(Vec3(.025f * (float)l - .02f, -.20f - .22f * std::cos(a), (.17f + .02f * (float)l) * std::sin(a)));
            }
            wire(k, ring, .006f, kDark);
            bulbs(k, ring, .16f, .018f, 2, .012f);
        }
    }
    {
        Kit k = on(T::Mug, 30);
        k.lathe(k[S::Plaster], 0, -.05f, .045f, { { 0, 0 }, { .036f, 0 }, { .038f, .10f }, { .032f, .10f }, { 0, .085f } }, kRibbon, 9);
        k.disc(k[S::Plaster], Vec3(0, .04f, .045f), Vec3(0, 1, 0), .032f, Vec3(.20f, .10f, .05f), 8);
    }
    {
        Kit k = on(T::Candle, 60);
        k.lathe(k[S::Plaster], 0, -.06f, 0, { { .013f, 0 }, { .012f, .17f }, { 0, .175f } }, kCream * 1.2f, 7);
        k.lathe(k[S::Moulded], 0, .00f, 0, { { .013f, 0 }, { .052f, .045f } }, kWhite, 9);
        k.ball(k.glow(), 0, .145f, 0, .011f, .026f, .011f, kFlame, 4, 6);
    }
    {
        Kit k = on(T::GiftBag, 45);
        k.box(k[S::Plaster], 0, -.42f, 0, .15f, .17f, .07f, kRibbon, nystreet::Whole);
        k.box(k[S::Plaster], 0, -.42f, .071f, .03f, .17f, .003f, kGold, nystreet::Front);
        for (float z : { -.05f, .05f })
            for (float e : { -1.0f, 1.0f }) k.pipe(k[S::Plaster], Vec3(e * .08f, -.25f, z), Vec3(0, 0, 0), .004f, kGold, 3);
        k.box(k[S::Plaster], .05f, -.22f, 0, .05f, .05f, .05f, kIceBlue, nystreet::Whole);
    }
    {
        Kit k = on(T::Parcel, 45);
        giftBox(k, Vec3(0, -.10f, .16f), .20f, .12f, .15f, Vec3(.08f, .26f, .14f), kRibbon);
        giftBox(k, Vec3(.02f, .15f, .16f), .14f, .08f, .11f, kGold, kWhite, .2f);
    }
    {   // Stretched from the hand (origin) one metre along z, to be scaled.
        Kit k = on(T::SledRope, 45);
        k.pipe(k[S::Plaster], Vec3(), Vec3(0, 0, 1), .007f, kCream, 4);
    }
}

void feasts(const std::function<Kit(SeasonThing, float)>& on) {
    uint32_t rng = 91;
    {
        Kit k = on(T::Sparkler, 80);
        shaft(k, -.05f, .22f, .003f, kSteel);
        for (int i = 0; i < 26; ++i) {
            const float a = pick(rng, 0, TWO_PI), b = pick(rng, -1.2f, 1.4f), l = pick(rng, .05f, .17f);
            const Vec3 d(std::cos(a) * std::cos(b), std::sin(b), std::sin(a) * std::cos(b)),
                s = normalizeSafe(cross(d, Vec3(.3f, .9f, .2f)), Vec3(1, 0, 0)) * .0035f, c(0, .25f, 0);
            k.tri(k.glow(), cross(d, s), c + d * .02f - s, c + d * .02f + s, c + d * l, kGoldLight * 1.3f);
            k.tri(k.glow(), cross(s, d), c + d * .02f - s, c + d * .02f + s, c + d * l, kGoldLight * 1.3f);
        }
        bulb(k, Vec3(0, .25f, 0), .018f, Vec3(1, .95f, .8f));
        Kit c = on(T::SparklerCold, 25);
        shaft(c, -.05f, .30f, .004f, kDark);
    }
    {   // At the lips by its thin end: z is where it points.
        Kit k = on(T::Horn, 40);
        for (int i = 0; i < 4; ++i) {
            const float z0 = .02f + .08f * (float)i, z1 = z0 + .08f, r0 = .008f + .007f * (float)i, r1 = r0 + .007f;
            for (int j = 0; j < 8; ++j) {
                const float a = TWO_PI * (float)j / 8, b = TWO_PI * (float)(j + 1) / 8;
                k.sheet(k[S::Plaster], Vec3(std::cos(a + .4f), std::sin(a + .4f), 0), Vec3(r0 * std::cos(a), r0 * std::sin(a), z0),
                        Vec3(r0 * std::cos(b), r0 * std::sin(b), z0), Vec3(r1 * std::cos(b), r1 * std::sin(b), z1),
                        Vec3(r1 * std::cos(a), r1 * std::sin(a), z1), i & 1 ? kGold : kSix[4], true);
            }
        }
    }
    auto balloon = [&](Kit& k, const Vec3& c, const Vec3& col) {
        k.ball(k[S::Metal], c.x, c.y, c.z, .15f, .18f, .15f, col, 6, 10);
        k.lathe(k[S::Metal], c.x, c.y - .21f, c.z, { { .02f, 0 }, { .008f, .035f } }, col, 6);
        k.pipe(k[S::Moulded], Vec3(), c - Vec3(0, .2f, 0), .002f, kWhite, 3);
    };
    { Kit k = on(T::Balloon, 80); balloon(k, Vec3(.06f, 1.25f, -.08f), kSix[0] * 1.2f); }
    {
        Kit k = on(T::BalloonBunch, 110);
        for (int i = 0; i < 11; ++i)
            balloon(k, Vec3(pick(rng, -.36f, .36f), 1.25f + .10f * (float)i, pick(rng, -.36f, .36f)), i % 6 < 6 ? kSix[i % 6] * 1.25f : kWhite);
    }
    {   // On a short stick held out ahead.
        Kit k = on(T::HandLantern, 90);
        k.pipe(k[S::Wood], Vec3(0, -.05f, -.10f), Vec3(0, .12f, .55f), .009f, kWood, 5);
        lantern(k, Vec3(0, .10f, .54f), .11f, .20f, kLantern, Vec3(1, .30f, .10f));
    }
    {
        Kit k = on(T::RedEnvelope, 25);
        k.box(k[S::Plaster], 0, .06f, .01f, .045f, .08f, .003f, kLantern, nystreet::Whole);
        k.disc(k[S::GoldLeaf], Vec3(0, .06f, .0145f), Vec3(0, 0, 1), .018f, kGold, 8);
    }
    {
        Kit k = on(T::PaperFan, 40);
        for (int i = 0; i < 9; ++i) {
            const float a = -1.15f + .255f * (float)i, b = a + .255f, z = i & 1 ? .012f : -.012f;
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(.08f * std::sin(a), .08f * std::cos(a), -z), Vec3(.08f * std::sin(b), .08f * std::cos(b), z),
                    Vec3(.27f * std::sin(b), .27f * std::cos(b), z), Vec3(.27f * std::sin(a), .27f * std::cos(a), -z), i % 3 ? kLantern : kGold,
                    true);
            k.pipe(k[S::Wood], Vec3(), Vec3(.1f * std::sin(a), .1f * std::cos(a), -z), .003f, kDark, 3);
        }
    }
    {   // Both fists on it; the dragon is .95 above the upper one.
        Kit k = on(T::DragonPole, 90);
        shaft(k, -.55f, .98f, .016f, kLantern);
        for (float y : { -.40f, .20f, .60f }) k.pipe(k[S::GoldLeaf], Vec3(0, y, 0), Vec3(0, y + .03f, 0), .019f, kGold, 6);
    }
    {
        Kit k = on(T::Pearl, 110);
        shaft(k, -.55f, 1.10f, .014f, kLantern);
        k.ball(k.glow(), 0, 1.30f, 0, .20f, .20f, .20f, Vec3(1, .62f, .20f), 7, 12);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8;
            const Vec3  d(std::sin(a), std::cos(a), 0), s(std::cos(a), -std::sin(a), 0), c(0, 1.30f, 0);
            for (float e : { -1.0f, 1.0f })
                k.tri(k[S::Plaster], Vec3(0, 0, e), c + d * .19f - s * .07f, c + d * .19f + s * .07f, c + d * .36f + s * .05f,
                      i & 1 ? kLantern : kGold);
        }
    }
    {
        Kit k = on(T::Cymbal, 45);
        k.disc(k[S::GoldLeaf], Vec3(0, 0, .02f), Vec3(0, 0, 1), .15f, kGold, 14);
        k.disc(k[S::GoldLeaf], Vec3(0, 0, .01f), Vec3(0, 0, -1), .15f, kGold * .8f, 14);
        k.ball(k[S::GoldLeaf], 0, 0, .025f, .045f, .045f, .025f, kGold, 3, 8);
        k.box(k[S::Plaster], 0, -.03f, -.02f, .015f, .05f, .008f, kLantern, nystreet::Whole);
    }
}

void summer(const std::function<Kit(SeasonThing, float)>& on) {
    {
        Kit k = on(T::IceCream, 35);
        k.lathe(k[S::Plaster], 0, -.05f, 0, { { .004f, 0 }, { .034f, .12f } }, Vec3(.56f, .36f, .14f), 9);
        k.ball(k[S::Plaster], 0, .10f, 0, .040f, .036f, .040f, kPink, 4, 8);
        k.ball(k[S::Plaster], .008f, .15f, .005f, .034f, .032f, .034f, kCream * 1.2f, 4, 8);
    }
    {   // In the air, on its own: 1.1 wide, a tail of bows. The string is a SledRope.
        Kit k = on(T::Kite, 220);
        const Vec3 up(0, .62f, 0), dn(0, -.85f, 0), l(-.55f, .10f, .08f), r(.55f, .10f, .08f), c(0, .10f, 0);
        const Vec3 pt[4] = { up, r, dn, l };
        for (int i = 0; i < 4; ++i)
            for (float e : { -1.0f, 1.0f }) k.tri(k[S::Plaster], Vec3(0, 0, e), c, pt[i], pt[(i + 1) % 4], kSix[(i * 2) % 6] * 1.3f);
        k.pipe(k[S::Wood], up, dn, .008f, kWood, 3);
        k.pipe(k[S::Wood], l, r, .008f, kWood, 3);
        for (int i = 0; i < 7; ++i) {
            const Vec3 a = dn + Vec3(.12f * std::sin((float)i * .9f), -.22f * (float)i, .1f * (float)i),
                       b = dn + Vec3(.12f * std::sin((float)i * .9f + .9f), -.22f * (float)(i + 1), .1f * (float)(i + 1));
            k.pipe(k[S::Moulded], a, b, .005f, kWhite, 3);
            for (float e : { -1.0f, 1.0f })
                for (float s : { -1.0f, 1.0f })
                    k.tri(k[S::Plaster], Vec3(0, 0, s), b, b + Vec3(e * .10f, .04f, 0), b + Vec3(e * .10f, -.04f, 0), kSix[i % 6] * 1.3f);
        }
    }
    {
        Kit k = on(T::KiteReel, 25);
        k.pipe(k[S::Wood], Vec3(-.09f, 0, .03f), Vec3(.09f, 0, .03f), .012f, kWood, 6);
        k.pipe(k[S::Moulded], Vec3(-.04f, 0, .03f), Vec3(.04f, 0, .03f), .03f, kWhite, 8);
    }
    {
        Kit k = on(T::WaterGun, 35);
        const Vec3 a(.10f, .52f, .20f), b(.75f, .32f, .05f);
        k.box(k[S::Plaster], 0, .06f, .08f, .022f, .032f, .15f, a, nystreet::Whole);
        k.box(k[S::Plaster], 0, -.01f, .0f, .018f, .055f, .022f, b, nystreet::Whole);
        k.ball(k[S::Plaster], 0, .14f, .02f, .045f, .055f, .075f, b, 4, 8);
        k.pipe(k[S::Plaster], Vec3(0, .07f, .23f), Vec3(0, .07f, .29f), .012f, b, 6);
    }
    auto flag = [&](Kit& k, const Vec3* cols, int n, bool lies) {
        shaft(k, -.06f, lies ? .75f : .42f, .006f);
        const float w = lies ? .75f : .32f, h = lies ? .50f : .20f, top = lies ? .74f : .41f;
        for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) {
                const float y0 = top - h * (float)i / (float)n, y1 = top - h * (float)(i + 1) / (float)n, x0 = w * (float)j / 4,
                            x1 = w * (float)(j + 1) / 4;
                auto z = [&](float x) { return .05f * std::sin(9.0f * x) * x / w; };
                k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(x0, y0, z(x0)), Vec3(x1, y0, z(x1)), Vec3(x1, y1, z(x1)), Vec3(x0, y1, z(x0)), cols[i],
                        true);
        }
    };
    { Kit k = on(T::SmallFlag, 55); flag(k, kThree, 3, false); }
    { Kit k = on(T::ColourFlag, 90); flag(k, kSix, 6, true); }
    {
        Kit k = on(T::Lemonade, 28);
        k.lathe(k[S::Moulded], 0, -.05f, .04f, { { 0, 0 }, { .028f, 0 }, { .036f, .11f } }, kWhite, 8);
        k.disc(k[S::Plaster], Vec3(0, .045f, .04f), Vec3(0, 1, 0), .033f, Vec3(.80f, .66f, .12f), 8);
        k.pipe(k[S::Plaster], Vec3(0, .0f, .04f), Vec3(.02f, .13f, .05f), .003f, kRibbon, 3);
    }
    {
        Kit      k = on(T::Bouquet, 45);
        uint32_t rng = 12;
        k.lathe(k[S::Plaster], 0, -.10f, 0, { { .015f, 0 }, { .05f, .16f }, { .09f, .24f } }, kCream, 9);
        for (int i = 0; i < 11; ++i) {
            const Vec3 q(pick(rng, -.075f, .075f), .17f + pick(rng, 0, .07f), pick(rng, -.075f, .075f));
            k.ball(k[S::Plaster], q.x, q.y, q.z, .022f, .030f, .022f, kSix[(i * 5) % 3] * 1.25f, 3, 6);
            fleck(k, k[S::Plaster], q + Vec3(.02f, -.03f, 0), Vec3(.6f, .8f, .1f), .05f, (float)i, kLeafy[3] * Vec3(.4f, 1.0f, .8f), true);
        }
    }
    {
        Kit k = on(T::Corn, 28);
        shaft(k, -.05f, .02f, .005f);
        k.ball(k[S::Plaster], 0, .10f, 0, .025f, .09f, .025f, Vec3(.72f, .50f, .10f), 6, 8);
    }
}

void autumn(const std::function<Kit(SeasonThing, float)>& on) {
    uint32_t rng = 33;
    {
        Kit k = on(T::PumpkinPail, 40);
        pumpkin(k, Vec3(0, -.33f, 0), .115f, 2, rng);
        for (int i = 0; i < 6; ++i) {
            const float a = PI * (float)i / 6, b = PI * (float)(i + 1) / 6;
            k.pipe(k[S::Plaster], Vec3(.10f * std::cos(a), -.18f + .18f * std::sin(a), 0), Vec3(.10f * std::cos(b), -.18f + .18f * std::sin(b), 0),
                   .005f, kDark, 4);
        }
        for (int i = 0; i < 5; ++i)
            k.box(k[S::Plaster], pick(rng, -.05f, .05f), -.14f, pick(rng, -.05f, .05f), .018f, .010f, .012f, kSix[i % 6], nystreet::Whole);
    }
    { Kit k = on(T::PumpkinHeld, 45); pumpkin(k, Vec3(0, -.12f, .17f), .17f, 0, rng); }
    {   // An armful about to be thrown.
        Kit k = on(T::LeafArmful, 35);
        k.ball(k[S::Plaster], 0, 0, .20f, .17f, .10f, .13f, kLeafy[1] * .5f, 6, 10);
        for (int i = 0; i < 64; ++i) {
            const Vec3 d = normalizeSafe(Vec3(pick(rng, -1, 1), pick(rng, -.7f, 1), pick(rng, -1, 1)), Vec3(0, 1, 0));
            const float far_ = pick(rng, .95f, 1.35f);
            cutLeaf(k, Vec3(d.x * .18f, d.y * .11f, .20f + d.z * .14f) * 1.0f + d * (.05f * (far_ - 1.0f)), d + Vec3(pick(rng, -.7f, .7f), pick(rng, -.4f, .7f), pick(rng, -.7f, .7f)), .066f * pick(rng, .75f, 1.2f), kLeafy[i % 6] * pick(rng, .7f, 1.1f), rng);
        }
    }
    {
        Kit k = on(T::PlateFull, 30);
        k.lathe(k[S::Moulded], 0, 0, .11f, { { .07f, 0 }, { .125f, .016f }, { .11f, .018f }, { 0, .010f } }, kWhite, 12);
        k.ball(k[S::Plaster], .03f, .022f, .13f, .05f, .022f, .035f, Vec3(.42f, .20f, .07f), 3, 7);
        k.ball(k[S::Plaster], -.05f, .020f, .12f, .035f, .022f, .035f, kCream * 1.2f, 3, 7);
        k.ball(k[S::Plaster], .0f, .020f, .06f, .035f, .015f, .025f, Vec3(.18f, .32f, .07f), 3, 6);
        k.ball(k[S::Plaster], -.01f, .018f, .16f, .025f, .012f, .02f, kRibbon, 3, 6);
    }
    {
        Kit k = on(T::RoastTray, 60);
        k.box(k[S::Metal], 0, 0, .24f, .30f, .012f, .20f, kSilver, nystreet::Whole);
        const Vec3 roast(.44f, .19f, .055f);
        k.ball(k[S::Plaster], 0, .12f, .24f, .15f, .11f, .17f, roast, 6, 10);
        for (float e : { -1.0f, 1.0f }) {
            k.ball(k[S::Plaster], e * .13f, .08f, .16f, .05f, .05f, .10f, roast * .9f, 4, 7);
            k.pipe(k[S::Plaster], Vec3(e * .12f, .09f, .10f), Vec3(e * .09f, .13f, .0f), .016f, roast * 1.2f, 6);
            k.ball(k[S::Moulded], e * .09f, .135f, -.01f, .022f, .022f, .022f, kWhite, 3, 6);
        }
        for (int i = 0; i < 9; ++i) {
            const float a = TWO_PI * (float)i / 9;
            k.ball(k[S::Plaster], .23f * std::cos(a), .03f, .24f + .16f * std::sin(a), .032f, .026f, .032f, i & 1 ? Vec3(.18f, .32f, .07f) : kPumpkin,
                   3, 6);
        }
    }
    {
        Kit k = on(T::Leaflet, 25);
        k.box(k[S::Moulded], 0, .07f, .01f, .052f, .075f, .004f, kWhite, nystreet::Whole);
        k.box(k[S::Plaster], 0, .11f, .0145f, .044f, .022f, .001f, kSix[4], nystreet::Front);
        for (int i = 0; i < 3; ++i) k.box(k[S::Moulded], 0, .068f - .018f * (float)i, .0145f, .040f, .003f, .001f, kDark, nystreet::Front);
    }
    for (int w = 0; w < 2; ++w) {       // for a candidate: the words are the first year's, the colours every year's
        Kit                    k = on(w ? T::PlacardTwo : T::PlacardOne, 80);
        const SeasonCandidate& c = seasonCandidate(0, w);
        shaft(k, -.25f, 1.05f, .014f);
        k.box(k[S::Plaster], 0, 1.12f, 0, .36f, .25f, .012f, c.a, nystreet::Whole);
        for (bool back : { false, true }) {
            words(k, k[S::Moulded], w ? "FAIR DAYS" : "CITY FIRST", Vec3(0, 1.20f, back ? -.014f : .014f), .11f, kWhite, .62f, back);
            words(k, k[S::Plaster], "VOTE", Vec3(0, 1.00f, back ? -.014f : .014f), .15f, c.b * 1.2f, .6f, back);
        }
    }
    {
        Kit k = on(T::Megaphone, 45);
        for (int i = 0; i < 3; ++i) {
            const float z0 = .02f + .10f * (float)i, z1 = z0 + .10f, r0 = .022f + .010f * (float)(i * i),
                        r1 = .022f + .010f * (float)((i + 1) * (i + 1));
            for (int j = 0; j < 10; ++j) {
                const float a = TWO_PI * (float)j / 10, b = TWO_PI * (float)(j + 1) / 10;
                k.sheet(k[S::Plaster], Vec3(std::cos(a + .3f), std::sin(a + .3f), 0), Vec3(r0 * std::cos(a), r0 * std::sin(a), z0),
                        Vec3(r0 * std::cos(b), r0 * std::sin(b), z0), Vec3(r1 * std::cos(b), r1 * std::sin(b), z1),
                        Vec3(r1 * std::cos(a), r1 * std::sin(a), z1), i == 2 ? kRibbon : kWhite, true);
            }
        }
        k.box(k[S::Moulded], 0, -.06f, .08f, .012f, .05f, .018f, kDark, nystreet::Whole);
    }
    {   // A hand of foam with its finger up, as large as its owner's head.
        Kit k = on(T::FoamHand, 90);
        k.box(k[S::Plaster], 0, .16f, 0, .15f, .15f, .035f, kTeam[1], nystreet::Whole);
        k.box(k[S::Plaster], -.05f, .50f, 0, .050f, .20f, .034f, kTeam[1], nystreet::Whole);
        k.ball(k[S::Plaster], -.05f, .70f, 0, .050f, .050f, .034f, kTeam[1], 4, 8);
        k.box(k[S::Plaster], .18f, .16f, 0, .045f, .06f, .034f, kTeam[1] * .92f, nystreet::Whole);
        for (int i = 0; i < 3; ++i) k.box(k[S::Plaster], .02f + .045f * (float)i, .30f, .0f, .020f, .045f, .040f, kTeam[1] * .9f, nystreet::Whole);
        for (bool back : { false, true }) words(k, k[S::Plaster], "ONE", Vec3(0, .15f, back ? -.037f : .037f), .11f, kTeam[0], .25f, back);
    }
    {   // Stretched between two hands along x, 1.1 long.
        Kit k = on(T::ScarfHeld, 60);
        for (int i = 0; i < 11; ++i) {
            const float x0 = -.55f + .1f * (float)i, x1 = x0 + .1f;
            auto        y = [](float x) { return -.10f * (1 - sq(x / .55f)); };
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(x0, y(x0) - .16f, 0), Vec3(x1, y(x1) - .16f, 0), Vec3(x1, y(x1), 0), Vec3(x0, y(x0), 0),
                    kTeam[i & 1], true);
        }
    }
    {
        Kit k = on(T::Cup, 28);
        k.lathe(k[S::Moulded], 0, -.05f, .042f, { { 0, 0 }, { .028f, 0 }, { .038f, .11f }, { .040f, .11f }, { .036f, .12f }, { 0, .122f } }, kWhite,
                9);
        k.lathe(k[S::Plaster], 0, -.02f, .042f, { { .0325f, 0 }, { .0365f, .05f } }, Vec3(.32f, .16f, .07f), 9);
    }
}
}

void buildHeld(std::vector<NyModel>& all) {
    static NyDetail none;
    const std::function<Kit(SeasonThing, float)> on = [&](SeasonThing t, float range) {
        NyPart& p = all[(size_t)t].part;
        p.range = range;
        return Kit(p, none, Frame::turned(Vec3(), 0), false);
    };
    tools(on);
    winter(on);
    feasts(on);
    summer(on);
    autumn(on);
}

} // namespace nyseason
} // namespace pm
