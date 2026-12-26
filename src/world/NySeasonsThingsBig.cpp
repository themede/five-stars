// What stands on the ground or flies: the sledge, the machine that smooths the ice, the
// ladder of whoever hangs the lights, the paper dragon and the ball of the last night.
#include "NySeasonsThings.h"
#include "NySeasonsLeaves.h"
#include "NySeasonsPlan.h"
#include <cmath>
#include <functional>

namespace pm {
namespace nyseason {
namespace {
using T = SeasonThing;

void placed(const std::function<Kit(SeasonThing, float)>& on) {
    uint32_t rng = 19;
    {   // Long enough for a grown-up with his knees up: the seat is .24 high.
        Kit k = on(T::SeatedSled, 70);
        for (int i = 0; i < 5; ++i)
            k.box(k[S::Wood], -.20f + .10f * (float)i, .235f, 0, .043f, .012f, .50f, kWood * (1.0f + .05f * (float)(i & 1)), nystreet::Whole);
        for (float e : { -1.0f, 1.0f }) {
            k.box(k[S::Metal], e * .20f, .012f, -.05f, .014f, .012f, .52f, kRibbon, nystreet::Whole);
            k.pipe(k[S::Metal], Vec3(e * .20f, .012f, .46f), Vec3(e * .20f, .12f, .60f), .014f, kRibbon, 5);
            k.pipe(k[S::Metal], Vec3(e * .20f, .12f, .60f), Vec3(e * .20f, .24f, .52f), .014f, kRibbon, 5);
            for (float z : { -.36f, .0f, .34f }) k.box(k[S::Wood], e * .20f, .12f, z, .014f, .11f, .025f, kWood * .8f, nystreet::Whole);
        }
        k.pipe(k[S::Wood], Vec3(-.26f, .25f, .52f), Vec3(.26f, .25f, .52f), .015f, kWood, 6);
    }
    {   // The fir that was carried home, dressed, in its pot.
        Kit k = on(T::HomeFir, 90);
        k.lathe(k[S::Plaster], 0, 0, 0, { { .17f, 0 }, { .21f, .26f }, { .18f, .25f }, { 0, .22f } }, kRibbon, 12);
        Fir f; f.high = 1.95f; f.wide = .55f; f.tiers = 7; f.sides = 9; f.lights = 46; f.colour = 2; f.balls = .6f; f.stem = .30f;
        fir(k, Vec3(0, .16f, 0), f, rng);
        star(k, k.glow(), Vec3(0, 2.18f, 0), .11f, .45f, 5, .02f, kGoldLight);
    }
    {   // What a child who cannot skate yet leans on.
        Kit        k = on(T::SkateSeal, 55);
        const Vec3 c(.12f, .22f, .34f);
        k.ball(k[S::Plaster], 0, .24f, 0, .17f, .20f, .30f, c, 6, 10);
        k.ball(k[S::Plaster], 0, .46f, .24f, .12f, .12f, .12f, c * 1.1f, 6, 10);
        k.ball(k[S::Moulded], 0, .42f, .34f, .06f, .045f, .05f, kWhite, 4, 8);
        k.ball(k[S::Moulded], 0, .45f, .39f, .018f, .014f, .012f, kDark, 3, 6);
        for (float e : { -1.0f, 1.0f }) {
            k.ball(k[S::Moulded], e * .05f, .51f, .34f, .014f, .018f, .012f, kDark, 3, 6);
            k.box(k[S::Moulded], e * .14f, .02f, 0, .02f, .02f, .32f, kDark, nystreet::Whole);
            k.pipe(k[S::Brushed], Vec3(e * .15f, .30f, -.16f), Vec3(e * .17f, .72f, -.24f), .013f, kSteel, 6);
        }
        k.pipe(k[S::Metal], Vec3(-.18f, .72f, -.24f), Vec3(.18f, .72f, -.24f), .017f, kDark, 6);
    }
    {   // It goes round between two sessions, its driver .95 up at the back.
        Kit        k = on(T::IceMachine, 140);
        const Vec3 c(.10f, .24f, .46f);
        k.box(k[S::Plaster], 0, .78f, .25f, .80f, .42f, 1.05f, c, nystreet::Whole);
        k.box(k[S::Moulded], 0, 1.42f, .55f, .80f, .24f, .75f, kWhite, nystreet::Whole);
        k.box(k[S::Plaster], 0, .45f, -1.15f, .95f, .22f, .30f, kIron, nystreet::Whole);
        k.box(k[S::Brushed], 0, .10f, -1.30f, 1.0f, .05f, .16f, kSteel, nystreet::Whole);
        k.box(k[S::Moulded], 0, .92f, -.62f, .28f, .05f, .24f, kDark, nystreet::Whole);
        k.box(k[S::Moulded], 0, 1.16f, -.86f, .28f, .20f, .04f, kDark, nystreet::Whole);
        k.pipe(k[S::Metal], Vec3(0, 1.10f, -.75f), Vec3(0, 1.32f, -.32f), .025f, kDark, 6);
        k.hoop(k[S::Moulded], Vec3(0, 1.34f, -.30f), Vec3(0, .5f, -.85f), .15f, .19f, kDark, 14);
        for (float e : { -1.0f, 1.0f }) for (float z : { -.65f, .95f }) {
            const Vec3 w(e * .74f, .38f, z);
            k.pipe(k[S::Moulded], w - Vec3(.10f, 0, 0), w + Vec3(.10f, 0, 0), .38f, kDark, 14);
            k.disc(k[S::Moulded], w + Vec3(e * .101f, 0, 0), Vec3(e, 0, 0), .38f, kDark, 14);
            k.disc(k[S::Metal], w + Vec3(e * .105f, 0, 0), Vec3(e, 0, 0), .20f, kSilver, 10);
        }
        for (float e : { -.55f, .55f }) k.ball(k.glow(), e, .95f, 1.31f, .09f, .07f, .03f, kCool, 4, 8);
        for (float e : { -1.0f, 1.0f }) {
            Kit s = k.in(e * .815f, 0, 0, e * HALF_PI);
            words(s, s[S::Plaster], "SMOOTH", Vec3(0, 1.42f, 0), .24f, c, 1.2f);
        }
        bulb(k, Vec3(0, 1.72f, -.10f), .07f, kGoldLight);
    }
    {   // Two legs apart along x, its foot at the origin; steps on the +x side, a man on the fourth at 1.05.
        Kit k = on(T::Ladder, 90);
        for (float z : { -.22f, .22f }) {
            k.pipe(k[S::Wood], Vec3(.62f, 0, z * 1.25f), Vec3(.04f, 2.25f, z * .8f), .022f, kGold * .9f, 5);
            k.pipe(k[S::Wood], Vec3(-.62f, 0, z * 1.25f), Vec3(-.04f, 2.25f, z * .8f), .018f, kGold * .8f, 5);
        }
        for (int i = 1; i < 8; ++i) {
            const float v = (float)i / 8.0f;
            k.box(k[S::Wood], lerpf(.62f, .04f, v), 2.25f * v, 0, .045f, .012f, .22f * lerpf(1.25f, .8f, v), kGold, nystreet::Whole);
        }
        k.box(k[S::Wood], 0, 2.26f, 0, .11f, .015f, .20f, kGold, nystreet::Whole);
        k.pipe(k[S::Brushed], Vec3(.32f, 1.15f, .24f), Vec3(-.32f, 1.15f, .24f), .006f, kSteel, 3);
    }
    {
        Kit k = on(T::SaltCart, 60);
        k.lathe(k[S::Plaster], 0, .34f, 0, { { .08f, 0 }, { .27f, .32f }, { .28f, .36f } }, Vec3(.66f, .30f, .04f), 12);
        heap(k, k[S::Plaster], Vec3(0, .66f, 0), .25f, .25f, .10f, kIceBlue, rng, 9, 2);
        for (float e : { -1.0f, 1.0f }) {
            k.pipe(k[S::Moulded], Vec3(e * .24f, .15f, 0), Vec3(e * .30f, .15f, 0), .15f, kDark, 12);
            k.disc(k[S::Plaster], Vec3(e * .301f, .15f, 0), Vec3(e, 0, 0), .15f, kIron, 12);
            k.pipe(k[S::Brushed], Vec3(e * .20f, .20f, .05f), Vec3(e * .19f, .98f, -.55f), .014f, kSteel, 6);
        }
        k.pipe(k[S::Metal], Vec3(-.22f, .98f, -.55f), Vec3(.22f, .98f, -.55f), .017f, kDark, 6);
    }
    {   // Pushed out on fine evenings; the keys are at z = -.35, .74 up, whoever plays sits behind.
        Kit        k = on(T::StreetPiano, 90);
        const Vec3 c(.30f, .10f, .07f);
        k.box(k[S::Wood], 0, .62f, .10f, .74f, .60f, .22f, c, nystreet::Whole);
        k.box(k[S::Wood], 0, .68f, -.28f, .74f, .05f, .17f, c * 1.1f, nystreet::Whole);
        k.box(k[S::Moulded], 0, .738f, -.33f, .66f, .010f, .085f, kWhite, nystreet::Whole);
        for (int i = 0; i < 25; ++i)
            if (i % 7 != 2 && i % 7 != 6) k.box(k[S::Moulded], -.63f + .0525f * (float)i, .752f, -.30f, .012f, .009f, .055f, kDark, nystreet::Whole);
        for (float e : { -.68f, .68f }) k.box(k[S::Wood], e, .32f, -.36f, .04f, .32f, .04f, c, nystreet::Whole);
        k.box(k[S::Plaster], 0, 1.08f, -.135f, .30f, .13f, .004f, kCream, nystreet::Whole);
        for (int i = 0; i < 9; ++i) {
            Kit s = k.in(-.6f + .15f * (float)i, 0, 0);
            star(s, s[S::Plaster], Vec3(0, .40f + .1f * (float)(i % 3), .325f), .06f, .5f, 5, .003f, kSix[i % 6] * 1.3f);
        }
        k.box(k[S::Wood], 0, .43f, -.95f, .40f, .035f, .17f, kDark, nystreet::Whole);
        for (float e : { -.34f, .34f }) for (float z : { -1.07f, -.83f }) k.box(k[S::Wood], e, .20f, z, .022f, .20f, .022f, kDark, nystreet::Whole);
    }
    {   // The great tree's switch: a box on a post with a lever as long as an arm, down is off.
        Kit k = on(T::SwitchBox, 70);
        k.box(k[S::Wood], 0, .55f, 0, .10f, .55f, .10f, kRibbon, nystreet::Whole);
        k.box(k[S::Plaster], 0, 1.18f, 0, .24f, .16f, .14f, kGold, nystreet::Whole);
        words(k, k[S::Plaster], "LIGHTS", Vec3(0, 1.26f, .145f), .07f, kRibbon, .4f);
        k.pipe(k[S::Brushed], Vec3(.25f, 1.18f, 0), Vec3(.27f, 1.18f, 0), .05f, kSteel, 8);
        k.pipe(k[S::Brushed], Vec3(.28f, 1.18f, 0), Vec3(.28f, 1.45f, .16f), .014f, kSteel, 6);
        k.ball(k[S::Plaster], .28f, 1.47f, .17f, .035f, .035f, .035f, kRibbon, 4, 8);
        bow(k, Vec3(0, 1.36f, .10f), .16f, kRibbon);
    }
    {   // Lights as they come out of the box every year.
        Kit k = on(T::StringTangle, 45);
        k.box(k[S::Paper], .42f, .14f, 0, .20f, .14f, .16f, kCard);
        std::vector<Vec3> l;
        for (int i = 0; i < 40; ++i) l.push_back(Vec3(pick(rng, -.28f, .26f), .02f + pick(rng, 0, .11f), pick(rng, -.24f, .24f)));
        wire(k, l, .005f, kFir);
        bulbs(k, l, .34f, .014f, 2, .005f);
    }
    {
        Kit k = on(T::BeachBall, 80);
        for (int i = 0; i < 6; ++i) for (int r = 0; r < 5; ++r) {
                const float a = TWO_PI * (float)i / 6, b = TWO_PI * (float)(i + 1) / 6, m = (a + b) * .5f, u = PI * (float)r / 5,
                            v = PI * (float)(r + 1) / 5;
                auto at = [](float q, float w) { return Vec3(std::sin(w) * std::cos(q), std::cos(w), std::sin(w) * std::sin(q)) * .22f; };
                k.sheet(k[S::Moulded], at(m, (u + v) * .5f), at(a, u), at(m, u), at(m, v), at(a, v), i & 1 ? kWhite : kSix[i] * 1.3f);
                k.sheet(k[S::Moulded], at(m, (u + v) * .5f), at(m, u), at(b, u), at(b, v), at(m, v), i & 1 ? kWhite : kSix[i] * 1.3f);
        }
    }
    {
        Kit k = on(T::CandyBowl, 40);
        k.lathe(k[S::Plaster], 0, 0, 0, { { .07f, 0 }, { .15f, .08f }, { .16f, .10f }, { .14f, .09f }, { 0, .06f } }, kPumpkin, 12);
        for (int i = 0; i < 16; ++i)
            k.box(k[S::Plaster], pick(rng, -.10f, .10f), .095f + pick(rng, 0, .03f), pick(rng, -.10f, .10f), .022f, .012f, .014f, kSix[i % 6] * 1.3f,
                  nystreet::Whole);
    }
    {   // Somebody paints the blossom; the canvas faces -z, where the painter stands.
        Kit k = on(T::Easel, 60);
        for (float e : { -1.0f, 1.0f }) k.pipe(k[S::Wood], Vec3(e * .32f, 0, -.05f), Vec3(e * .04f, 1.65f, .08f), .014f, kWood, 5);
        k.pipe(k[S::Wood], Vec3(0, 0, .55f), Vec3(0, 1.6f, .09f), .014f, kWood, 5);
        k.box(k[S::Wood], 0, .82f, .0f, .34f, .018f, .035f, kWood, nystreet::Whole);
        k.box(k[S::Moulded], 0, 1.12f, .03f, .32f, .27f, .010f, kWhite, nystreet::Whole);
        k.box(k[S::Plaster], 0, 1.22f, .0185f, .30f, .14f, .001f, kIceBlue, nystreet::Back);
        k.box(k[S::Plaster], 0, .98f, .0185f, .30f, .10f, .001f, Vec3(.30f, .40f, .16f), nystreet::Back);
        k.box(k[S::Plaster], .06f, 1.05f, .0175f, .010f, .10f, .001f, kBark, nystreet::Back);
        for (int i = 0; i < 24; ++i)
            k.box(k[S::Plaster], .06f + pick(rng, -.14f, .14f), 1.20f + pick(rng, -.08f, .08f), .0165f, .016f, .013f, .001f,
                  kPink * pick(rng, .9f, 1.2f), nystreet::Back);
    }
}

// ---- the dragon: seven ribs 1.35 apart, each carries the cloth back to the next -------------------
void dragon(const std::function<Kit(SeasonThing, float)>& on) {
    const Vec3 scale[3] = { Vec3(.10f, .38f, .16f), Vec3(.14f, .48f, .20f), Vec3(.68f, .46f, .08f) };
    {   // The origin is on the pole's end; it looks along +z.
        Kit k = on(T::DragonHead, 180);
        auto& m = k[S::Plaster];
        k.ball(m, 0, .16f, .05f, .34f, .30f, .42f, scale[1], 7, 12);
        // The muzzle, open: two jaws, teeth, a tongue, nostrils like bowls.
        k.box(m, 0, .14f, .58f, .22f, .08f, .26f, scale[1] * 1.1f, nystreet::Whole);
        k.box(m, 0, -.16f, .50f, .19f, .045f, .26f, scale[0], nystreet::Whole);
        k.box(m, 0, .055f, .58f, .20f, .012f, .24f, kLantern, nystreet::Whole);
        k.sheet(m, Vec3(0, 1, 0), Vec3(-.07f, -.10f, .35f), Vec3(.07f, -.10f, .35f), Vec3(.05f, -.06f, .92f), Vec3(-.05f, -.06f, .92f), kLantern,
                true);
        for (int i = 0; i < 6; ++i) for (float e : { -1.0f, 1.0f }) {
            const float z = .42f + .075f * (float)i;
            k.tri(m, Vec3(e, 0, 0), Vec3(e * .20f, .05f, z), Vec3(e * .20f, .05f, z + .06f), Vec3(e * .20f, -.03f, z + .03f), kWhite);
            k.tri(m, Vec3(e, 0, 0), Vec3(e * .18f, -.12f, z - .05f), Vec3(e * .18f, -.12f, z + .01f), Vec3(e * .18f, -.05f, z - .02f), kWhite);
        }
        for (float e : { -1.0f, 1.0f }) {
            k.ball(m, e * .11f, .25f, .78f, .075f, .065f, .065f, scale[2], 4, 8);
            k.ball(m, e * .21f, .38f, .28f, .115f, .115f, .085f, kWhite, 6, 10);
            k.ball(k.glow(), e * .23f, .38f, .345f, .055f, .060f, .030f, kGoldLight, 4, 8);
            k.ball(m, e * .24f, .38f, .372f, .026f, .032f, .012f, kDark * .4f, 3, 7);
            // Horns, brows, whiskers a metre long.
            k.pipe(m, Vec3(e * .14f, .42f, -.05f), Vec3(e * .26f, .70f, -.26f), .035f, scale[2], 7);
            k.pipe(m, Vec3(e * .26f, .70f, -.26f), Vec3(e * .24f, .92f, -.52f), .020f, scale[2], 6);
            for (int i = 0; i < 4; ++i)
                k.tri(m, Vec3(e * .3f, 1, .2f), Vec3(e * (.12f + .05f * (float)i), .46f, .24f), Vec3(e * (.18f + .05f * (float)i), .44f, .24f),
                      Vec3(e * (.18f + .07f * (float)i), .60f, .12f), kWhite);
            Vec3 was(e * .20f, .16f, .80f);
            for (int i = 1; i <= 5; ++i) {
                const Vec3 p(e * (.20f + .11f * (float)i), .16f + .10f * std::sin(1.3f * (float)i), .80f - .13f * (float)i);
                k.pipe(m, was, p, .010f, kLantern, 4);
                was = p;
            }
        }
        // The mane: flames of cloth all round the back of the head, a beard below.
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16, b = a + .33f;
            const Vec3 p(.33f * std::sin(a), .16f + .30f * std::cos(a), -.12f), q(.33f * std::sin(b), .16f + .30f * std::cos(b), -.12f),
                t = (p + q) * .5f + Vec3(.26f * std::sin(a + .16f), .24f * std::cos(a + .16f), -.38f);
            for (float s : { -1.0f, 1.0f }) k.tri(m, Vec3(std::sin(a), std::cos(a), .3f) * s, p, q, t, i & 1 ? kLantern : scale[2]);
        }
        for (int i = 0; i < 5; ++i)
            for (float s : { -1.0f, 1.0f })
                k.tri(m, Vec3(0, 0, s), Vec3(-.12f + .05f * (float)i, -.19f, .66f), Vec3(-.07f + .05f * (float)i, -.19f, .66f),
                      Vec3(-.10f + .05f * (float)i, -.48f, .58f), kWhite);
        k.ball(k.glow(), 0, .60f, .12f, .05f, .06f, .05f, kRedLight, 4, 8);
    }
    {   // A hoop on its pole and the cloth of one bay behind it, z from 0 to -1; to be stretched along z.
        Kit k = on(T::DragonRib, 170);
        auto& m = k[S::Plaster];
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 10; ++j) {
            const float z0 = -(float)i / 3.0f, z1 = -(float)(i + 1) / 3.0f, a = -2.0f + .4f * (float)j, b = a + .4f;
            auto at = [&](float q, float z) {
                const float r = .30f - .025f * std::sin(-z * PI);
                return Vec3(r * std::sin(q), .06f + r * std::cos(q), z);
            };
            const bool  belly = j == 0 || j == 9;
            k.sheet(m, Vec3(std::sin(a + .2f), std::cos(a + .2f), 0), at(a, z0), at(b, z0), at(b, z1), at(a, z1),
                    belly ? kLantern : scale[(i + j) % 5 == 0 ? 2 : (i + j) & 1], true);
        }
        for (int i = 0; i < 4; ++i)
            for (float s : { -1.0f, 1.0f })
                k.tri(m, Vec3(s, 0, 0), Vec3(0, .35f, -.25f * (float)i), Vec3(0, .35f, -.25f * (float)i - .22f),
                      Vec3(0, .53f, -.25f * (float)i - .20f), i & 1 ? kLantern : scale[2]);
        for (int i = 0; i < 12; ++i) {
            const float a = -2.0f + .36f * (float)i;
            for (float s : { -1.0f, 1.0f })
                k.tri(m, Vec3(0, 0, s), Vec3(.31f * std::sin(a), .06f + .31f * std::cos(a), -.01f),
                      Vec3(.31f * std::sin(a + .3f), .06f + .31f * std::cos(a + .3f), -.01f),
                      Vec3(.41f * std::sin(a + .15f), .06f + .41f * std::cos(a + .15f), -.03f), kWhite);
        }
        bulb(k, Vec3(0, .02f, -.5f), .05f, kGoldLight);
    }
    {
        Kit k = on(T::DragonTail, 160);
        auto& m = k[S::Plaster];
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 8; ++j) {
                const float z0 = -.30f * (float)i, z1 = z0 - .30f, r0 = .28f - .06f * (float)i, r1 = r0 - .06f, a = TWO_PI * (float)j / 8,
                            b = a + TWO_PI / 8;
                auto at = [&](float q, float r, float z) { return Vec3(r * std::sin(q), .06f - z * .12f + r * std::cos(q), z); };
                k.sheet(m, Vec3(std::sin(a + .4f), std::cos(a + .4f), 0), at(a, r0, z0), at(b, r0, z0), at(b, r1, z1), at(a, r1, z1),
                        scale[(i + j) & 1], false);
        }
        for (int i = 0; i < 7; ++i) {
            const float a = -1.2f + .4f * (float)i;
            const Vec3  c(0, .20f, -1.18f), t = c + Vec3(.55f * std::sin(a) * .6f, .55f * std::cos(a), -.30f);
            for (float s : { -1.0f, 1.0f }) k.tri(m, Vec3(0, 0, s), c + Vec3(-.05f, 0, 0), c + Vec3(.05f, 0, 0), t, i & 1 ? kLantern : scale[2]);
        }
    }
}

// ---- the ball: 1.5 in radius, panes of a glass sphere with a lamp in every corner ------------------
void lastNight(const std::function<Kit(SeasonThing, float)>& on) {
    for (int w = 0; w < 2; ++w) {
        Kit         k = on(w ? T::BallCool : T::BallGold, 900);
        const float r = 1.5f;
        const int   rings = 9, n = 18;
        auto at = [&](int i, int j) {
            const float u = PI * (float)i / (float)rings, a = TWO_PI * ((float)j + .5f * (float)(i & 1)) / (float)n;
            return Vec3(std::sin(u) * std::sin(a), std::cos(u), std::sin(u) * std::cos(a)) * r;
        };
        static const Vec3 pane[2][4] = { { kGoldLight, kWarm, kRedLight, kCool }, { kCool, kBlueLight, kWarm, Vec3(.55f, .25f, 1.0f) } };
        for (int i = 0; i < rings; ++i) for (int j = 0; j < n; ++j) {
            const Vec3 a = at(i, j), b = at(i, j + 1), c = at(i + 1, j), d = at(i + 1, j + 1);
            const bool odd = (i & 1) != 0;
            const uint32_t h = (uint32_t)(i * 31 + j * 17 + w * 7);
            const Vec3 p = pane[w][mix(h, 3) & 3u] * (.30f + .55f * chance(h, 5)), q = pane[w][mix(h, 4) & 3u] * (.30f + .55f * chance(h, 6));
            if (odd) { k.tri(k.glow(), a + b + d, a, b, c, p); k.tri(k.glow(), b + c + d, b, d, c, q); }
            else { k.tri(k.glow(), a + b + d, a, b, d, p); k.tri(k.glow(), a + c + d, a, d, c, q); }
            if (i && ((i + j + w) & 1)) bulb(k, a * 1.02f, .045f, w ? kCool * 1.4f : kGoldLight * 1.4f);
        }
        for (int i = 0; i < 24; ++i) {
            const float a = TWO_PI * (float)i / 24, b = TWO_PI * (float)(i + 1) / 24;
            k.pipe(k[S::GoldLeaf], Vec3(std::sin(a), 0, std::cos(a)) * 1.53f, Vec3(std::sin(b), 0, std::cos(b)) * 1.53f, .03f, kGold, 4);
        }
    }
    {
        Kit k = on(T::BallLatch, 500);
        k.lathe(k[S::Brushed], 0, -.25f, 0, { { .42f, 0 }, { .46f, .12f }, { .30f, .50f } }, kSteel, 10);
        for (int i = 0; i < 3; ++i) {
            const Vec3 q = circle(2.0944f * (float)i, .44f);
            k.pipe(k[S::Brushed], q, q * .3f + Vec3(0, .9f, 0), .03f, kSteel, 5);
        }
    }
    uint32_t rng = 3;
    auto     handful = [&](SeasonThing t, float range, const Vec3* cols, int n, int count, float s, float spread) {
        Kit k = on(t, range);
        for (int i = 0; i < count; ++i)
            fleck(k, k[S::Plaster], Vec3(pick(rng, -spread, spread), pick(rng, -spread, spread), pick(rng, -spread, spread)),
                  Vec3(pick(rng, -1, 1), pick(rng, .1f, 1), pick(rng, -1, 1)), s * pick(rng, .7f, 1.3f), rnd(rng) * 6, cols[i % n], true);
    };
    const Vec3 white[1] = { kSnow }, red[2] = { kLantern * 1.3f, kGold }, pink[2] = { kPink, kPaleBloom };
    handful(T::Snowflake, 45, white, 1, 9, .020f, .5f);
    {
        // Leaves on their way down.
        Kit k = on(T::LeafFalling, 60);
        for (int i = 0; i < 7; ++i) {
            const Vec3 c(pick(rng, -.7f, .7f), pick(rng, -.7f, .7f), pick(rng, -.7f, .7f));
            cutLeaf(k, c, Vec3(pick(rng, -1, 1), pick(rng, .1f, 1), pick(rng, -1, 1)), .085f * pick(rng, .7f, 1.3f), kLeafy[i % 6], rng);
        }
    }
    handful(T::PetalFalling, 50, pink, 2, 12, .030f, .7f);
    handful(T::RedScrap, 50, red, 2, 14, .040f, .6f);
}
}

void buildPlaced(std::vector<NyModel>& all) {
    static NyDetail none;
    const std::function<Kit(SeasonThing, float)> on = [&](SeasonThing t, float range) {
        NyPart& p = all[(size_t)t].part;
        p.range = range;
        return Kit(p, none, Frame::turned(Vec3(), 0), false);
    };
    placed(on);
    dragon(on);
    lastNight(on);
}

} // namespace nyseason
} // namespace pm
