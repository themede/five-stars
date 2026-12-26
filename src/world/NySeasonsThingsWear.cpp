// Hats, masks, sheets and wings: what turns a passer-by into a skeleton, a carol singer or
// a supporter. Made round the reference body in the frame of one bone, so that a piece
// needs no more than its bone's place and turn. The head: 0.10 wide each way and 0.12 deep
// at the brow, the brow 0.11 over the joint, the crown at 0.21.
#include "NySeasonsThings.h"
#include "NySeasonsKit.h"
#include <cmath>
#include <functional>

namespace pm {
namespace nyseason {
namespace {
using T = SeasonThing;
using nymesh::Ring;

// An oval lathe: `wide` and `deep` scale the rings. Seen from outside, and from inside when open.
void shell(Kit& k, SimpleMeshData& m, const Vec3& c, const std::vector<Ring>& r, float deep, const Vec3& col, int n = 14, bool inside = true,
           float from = 0, float to = 1) {
    for (size_t i = 0; i + 1 < r.size(); ++i) for (int j = 0; j < n; ++j) {
        const float a = TWO_PI * lerpf(from, to, (float)j / (float)n), b = TWO_PI * lerpf(from, to, (float)(j + 1) / (float)n);
        auto        at = [&](float q, const Ring& g) { return c + Vec3(g.r * std::sin(q), g.y, g.r * deep * std::cos(q)); };
        const Vec3 out(std::sin((a + b) * .5f), std::fabs(r[i].r - r[i + 1].r) > 2.0f * std::fabs(r[i].y - r[i + 1].y) ? 3.0f : .15f,
                       std::cos((a + b) * .5f));
        k.sheet(m, out, at(a, r[i]), at(b, r[i]), at(b, r[i + 1]), at(a, r[i + 1]), col, inside);
    }
}

void hats(const std::function<Kit(SeasonThing, float)>& on) {
    {
        Kit k = on(T::RedCap, 60);
        shell(k, k[S::Moulded], Vec3(0, .10f, -.01f), { { .112f, 0 }, { .116f, .045f } }, 1.18f, kWhite, 14);
        shell(k, k[S::Plaster], Vec3(0, .10f, -.01f), { { .106f, .04f }, { .094f, .10f }, { .055f, .16f } }, 1.15f, kRibbon, 12, false);
        k.pipe(k[S::Plaster], Vec3(0, .25f, -.01f), Vec3(.10f, .20f, -.10f), .045f, kRibbon * .9f, 7);
        k.ball(k[S::Moulded], .125f, .175f, -.125f, .036f, .036f, .036f, kWhite, 4, 7);
    }
    {
        Kit k = on(T::BobbleHat, 55);
        shell(k, k[S::Plaster], Vec3(0, .085f, -.012f), { { .110f, 0 }, { .112f, .05f } }, 1.17f, kTeam[1], 14);
        shell(k, k[S::Plaster], Vec3(0, .085f, -.012f), { { .110f, .05f }, { .104f, .09f }, { .078f, .135f }, { .0f, .16f } }, 1.17f, kTeam[0] * 1.6f,
              14, false);
        k.ball(k[S::Moulded], 0, .265f, -.012f, .035f, .033f, .035f, kWhite, 4, 7);
    }
    {
        Kit k = on(T::Earmuffs, 45);
        for (float e : { -1.0f, 1.0f }) k.ball(k[S::Plaster], e * .108f, .055f, -.005f, .026f, .045f, .042f, kPink, 4, 8);
        for (int i = 0; i < 8; ++i) {
            const float a = PI * (float)i / 8, b = PI * (float)(i + 1) / 8;
            k.pipe(k[S::Metal], Vec3(.112f * std::cos(a), .075f + .145f * std::sin(a), -.005f),
                   Vec3(.112f * std::cos(b), .075f + .145f * std::sin(b), -.005f), .008f, kDark, 5);
        }
    }
    {
        Kit k = on(T::Antlers, 55);
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 a(e * .05f, .20f, -.01f), b(e * .11f, .32f, -.02f), c(e * .10f, .43f, .0f);
            k.pipe(k[S::Plaster], a, b, .014f, kWood, 6);
            k.pipe(k[S::Plaster], b, c, .011f, kWood, 6);
            k.pipe(k[S::Plaster], b, b + Vec3(e * .09f, .05f, .01f), .010f, kWood, 5);
            k.pipe(k[S::Plaster], c - Vec3(0, .03f, 0), c + Vec3(e * .07f, .04f, 0), .009f, kWood, 5);
            k.ball(k[S::Plaster], e * .085f, .205f, .0f, .022f, .030f, .012f, kWood * 1.2f, 3, 6);
        }
        k.ball(k[S::Plaster], 0, .035f, .135f, .018f, .018f, .018f, kRibbon, 4, 7);
    }
    {
        Kit k = on(T::PartyHat, 55);
        for (int i = 0; i < 6; ++i)
            shell(k, k[S::Plaster], Vec3(0, .185f, 0), { { .075f, 0 }, { .0f, .22f } }, 1, i & 1 ? kSix[2] * 1.2f : kSix[4] * 1.8f, 3, true,
                  (float)i / 6, (float)(i + 1) / 6);
        k.ball(k[S::Plaster], 0, .41f, 0, .025f, .025f, .025f, kGold, 3, 7);
    }
    {
        Kit k = on(T::StarGlasses, 30);
        for (float e : { -.036f, .036f }) star(k, k.glow(), Vec3(e, .083f, .134f), .040f, .5f, 5, .004f, kGoldLight);
        for (float e : { -1.0f, 1.0f }) k.pipe(k[S::Plaster], Vec3(e * .072f, .085f, .128f), Vec3(e * .102f, .080f, .0f), .003f, kGold, 3);
    }
    {
        Kit k = on(T::StrawHat, 60);
        shell(k, k[S::Wicker], Vec3(0, .125f, -.01f), { { .215f, 0 }, { .105f, .012f } }, 1.06f, kStraw * 1.15f, 16);
        shell(k, k[S::Wicker], Vec3(0, .125f, -.01f), { { .105f, .01f }, { .100f, .085f }, { .07f, .11f }, { 0, .115f } }, 1.15f, kStraw * 1.25f, 14,
              false);
        shell(k, k[S::Plaster], Vec3(0, .137f, -.01f), { { .108f, 0 }, { .107f, .03f } }, 1.15f, kThree[2], 14, false);
    }
    {
        Kit k = on(T::WitchHat, 80);
        const Vec3 c(.035f, .025f, .05f);
        shell(k, k[S::Plaster], Vec3(0, .125f, -.01f), { { .235f, 0 }, { .105f, .012f } }, 1.02f, c, 14);
        shell(k, k[S::Plaster], Vec3(0, .132f, -.01f), { { .108f, 0 }, { .078f, .12f }, { .045f, .23f } }, 1.12f, c * 1.3f, 12, false);
        k.pipe(k[S::Plaster], Vec3(0, .35f, -.01f), Vec3(.05f, .43f, -.07f), .034f, c * 1.2f, 7);
        k.pipe(k[S::Plaster], Vec3(.05f, .42f, -.07f), Vec3(.12f, .45f, -.13f), .015f, c, 5);
        shell(k, k[S::Plaster], Vec3(0, .140f, -.01f), { { .110f, 0 }, { .103f, .035f } }, 1.13f, kPumpkin, 12, false);
        k.box(k[S::GoldLeaf], 0, .157f, .118f, .026f, .022f, .004f, kGold, nystreet::Whole);
    }
    {
        Kit      k = on(T::PumpkinHead, 90);
        uint32_t rng = 5;
        pumpkin(k, Vec3(0, -.09f, .01f), .225f, 3, rng);
    }
    {
        Kit k = on(T::CatEars, 45);
        for (float e : { -1.0f, 1.0f }) {
            k.tri(k[S::Moulded], Vec3(0, 0, 1), Vec3(e * .035f, .195f, .01f), Vec3(e * .10f, .170f, .0f), Vec3(e * .085f, .275f, -.005f), kDark);
            k.tri(k[S::Moulded], Vec3(0, 0, -1), Vec3(e * .035f, .195f, .01f), Vec3(e * .10f, .170f, .0f), Vec3(e * .085f, .275f, -.005f), kDark);
            k.tri(k[S::Plaster], Vec3(0, 0, 1), Vec3(e * .050f, .200f, .013f), Vec3(e * .090f, .185f, .004f), Vec3(e * .082f, .250f, -.001f), kPink);
            for (int i = 0; i < 3; ++i)
                k.pipe(k[S::Moulded], Vec3(e * .025f, .025f, .128f), Vec3(e * .12f, .035f - .018f * (float)i, .115f), .0015f, kWhite, 3);
        }
        k.ball(k[S::Moulded], 0, .038f, .138f, .010f, .008f, .008f, kDark, 3, 6);
    }
    {   // A mask over the face only: bone, two holes, a row of teeth.
        Kit k = on(T::SkullFace, 60);
        shell(k, k[S::Plaster], Vec3(0, -.045f, 0), { { .062f, 0 }, { .080f, .06f }, { .104f, .11f }, { .105f, .17f }, { .080f, .22f } }, 1.26f,
              kWhite * 1.1f, 8, true, -.22f, .22f);
        for (float e : { -.036f, .036f }) k.ball(k[S::Moulded], e, .080f, .122f, .022f, .024f, .010f, kDark * .4f, 3, 7);
        k.tri(k[S::Moulded], Vec3(0, 0, 1), Vec3(-.010f, .035f, .136f), Vec3(.010f, .035f, .136f), Vec3(0, .056f, .136f), kDark * .4f);
        for (int i = 0; i < 6; ++i)
            k.box(k[S::Moulded], -.030f + .012f * (float)i, -.005f, .108f, .0014f, .016f, .006f, kDark * .4f, nystreet::Whole);
    }
    {
        Kit k = on(T::PirateHat, 60);
        shell(k, k[S::Moulded], Vec3(0, .115f, -.01f), { { .107f, 0 }, { .100f, .08f }, { .05f, .115f }, { 0, .12f } }, 1.15f, kDark, 12, false);
        for (int i = 0; i < 8; ++i) {     // the brim turned up in front
            const float a = -1.4f + .35f * (float)i, b = a + .35f;
            auto        top = [](float q) { return .13f + .14f * std::cos(q * .9f); };
            k.sheet(k[S::Plaster], Vec3(std::sin(a), 0, std::cos(a)), Vec3(.115f * std::sin(a), .115f, .135f * std::cos(a)),
                    Vec3(.115f * std::sin(b), .115f, .135f * std::cos(b)), Vec3(.17f * std::sin(b), .115f + top(b), .15f * std::cos(b)),
                    Vec3(.17f * std::sin(a), .115f + top(a), .15f * std::cos(a)), kDark * 1.4f, true);
        }
        k.ball(k[S::Moulded], 0, .235f, .152f, .026f, .024f, .008f, kWhite, 4, 8);
        for (float e : { -1.0f, 1.0f }) k.pipe(k[S::Moulded], Vec3(e * .04f, .175f, .148f), Vec3(-e * .04f, .215f, .152f), .006f, kWhite, 4);
        k.box(k[S::Moulded], .036f, .085f, .128f, .022f, .018f, .004f, kDark, nystreet::Whole);
    }
    auto crown = [&](Kit& k, const Vec3& c, SimpleMeshData& m) {
        shell(k, m, Vec3(0, .125f, -.005f), { { .104f, 0 }, { .108f, .055f } }, 1.15f, c, 16);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8, w = .30f;
            auto        at = [&](float q, float y, float r) { return Vec3(r * std::sin(q), y, r * 1.15f * std::cos(q) - .005f); };
            for (float e : { 1.0f, -1.0f })
                k.tri(m, Vec3(std::sin(a), 0, std::cos(a)) * e, at(a - w, .18f, .108f), at(a + w, .18f, .108f), at(a, .245f, .114f), c);
            k.ball(k[S::Plaster], at(a, .152f, .108f).x, .152f, at(a, .152f, .108f).z, .010f, .010f, .010f, kSix[i % 6] * 1.3f, 3, 6);
        }
    };
    { Kit k = on(T::Crown, 60); crown(k, kGold, k[S::GoldLeaf]); }
    { Kit k = on(T::PaperCrown, 50); crown(k, kRibbon, k[S::Plaster]); }
    {
        Kit k = on(T::SpaceHelmet, 70);
        shell(k, k[S::Plaster], Vec3(0, -.10f, 0), { { .13f, 0 }, { .165f, .05f }, { .175f, .15f }, { .155f, .26f }, { .10f, .33f }, { 0, .35f } },
              1.0f, kWhite, 12, true, .16f, .84f);
        shell(k, k[S::Metal], Vec3(0, -.05f, 0), { { .158f, 0 }, { .170f, .09f }, { .150f, .20f } }, 1.0f, Vec3(.55f, .38f, .10f), 7, false, -.17f,
              .17f);
        shell(k, k[S::Moulded], Vec3(0, .15f, 0), { { .156f, 0 }, { .10f, .08f }, { 0, .10f } }, 1.0f, kWhite, 6, false, -.17f, .17f);
        shell(k, k[S::Brushed], Vec3(0, -.13f, 0), { { .15f, 0 }, { .15f, .045f } }, 1.0f, kSteel, 14);
        k.pipe(k[S::Moulded], Vec3(.12f, .20f, -.05f), Vec3(.15f, .33f, -.07f), .006f, kDark, 4);
        bulb(k, Vec3(.15f, .34f, -.07f), .014f, kRedLight);
    }
    {
        Kit        k = on(T::SharkHood, 70);
        const Vec3 c(.22f, .30f, .36f);
        shell(k, k[S::Plaster], Vec3(0, -.04f, 0), { { .125f, 0 }, { .135f, .10f }, { .125f, .19f }, { .07f, .26f }, { 0, .275f } }, 1.15f, c, 10,
              true, .17f, .83f);
        shell(k, k[S::Plaster], Vec3(0, .15f, .03f), { { .128f, 0 }, { .10f, .07f }, { 0, .10f } }, 1.35f, c * 1.1f, 8, true, -.25f, .25f);
        for (int i = -4; i <= 4; ++i) {
            const float a = .2f * (float)i;
            k.tri(k[S::Plaster], Vec3(std::sin(a), 0, std::cos(a)), Vec3(.126f * std::sin(a - .09f), .15f, .172f * std::cos(a - .09f) + .03f),
                  Vec3(.126f * std::sin(a + .09f), .15f, .172f * std::cos(a + .09f) + .03f),
                  Vec3(.126f * std::sin(a), .115f, .170f * std::cos(a) + .03f), kWhite);
        }
        for (float e : { -1.0f, 1.0f }) {
            k.tri(k[S::Plaster], Vec3(e, 0, 0), Vec3(e * .008f, .22f, .05f), Vec3(e * .008f, .22f, -.12f), Vec3(e * .002f, .39f, -.10f), c * .9f);
            k.ball(k[S::Moulded], e * .098f, .20f, .10f, .014f, .016f, .014f, kDark * .4f, 3, 6);
        }
    }
    {
        Kit        k = on(T::FoxFace, 60);
        const Vec3 c(.56f, .20f, .04f);
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 nose(0, .035f, .190f), brow(0, .135f, .128f), cheek(e * .100f, .065f, .075f), jaw(0, -.02f, .115f),
                top(e * .085f, .160f, .070f);
            k.tri(k[S::Plaster], Vec3(e * .5f, .6f, 1), nose, brow, top, c);
            k.tri(k[S::Plaster], Vec3(e, .1f, .8f), nose, top, cheek, c * 1.1f);
            k.tri(k[S::Moulded], Vec3(e, -.6f, .6f), nose, cheek, jaw, kWhite);
            k.tri(k[S::Plaster], Vec3(0, 0, 1), top, Vec3(e * .035f, .175f, .08f), Vec3(e * .078f, .275f, .055f), c * .9f);
            k.tri(k[S::Moulded], Vec3(0, 0, -1), top, Vec3(e * .035f, .175f, .08f), Vec3(e * .078f, .275f, .055f), kDark);
            k.ball(k[S::Moulded], e * .043f, .095f, .137f, .012f, .008f, .008f, kDark * .4f, 3, 6);
        }
        k.ball(k[S::Moulded], 0, .037f, .190f, .013f, .010f, .012f, kDark * .4f, 3, 6);
    }
    {
        Kit k = on(T::TeamCap, 50);
        shell(k, k[S::Plaster], Vec3(0, .108f, -.012f), { { .107f, 0 }, { .104f, .05f }, { .078f, .095f }, { 0, .115f } }, 1.17f, kTeam[0] * 1.5f, 14,
              false);
        for (int i = 0; i < 6; ++i) {
            const float a = -.75f + .25f * (float)i, b = a + .25f;
            k.sheet(k[S::Plaster], Vec3(0, 1, .2f), Vec3(.105f * std::sin(a), .113f, .112f * std::cos(a)),
                    Vec3(.105f * std::sin(b), .113f, .112f * std::cos(b)), Vec3(.110f * std::sin(b), .098f, .205f * std::cos(b)),
                    Vec3(.110f * std::sin(a), .098f, .205f * std::cos(a)), kTeam[1], true);
        }
        k.lathe(k[S::Plaster], 0, .145f, .108f, { { .016f, 0 }, { .022f, .016f }, { .014f, .036f } }, kTeam[1], 8);
    }
    {   // For the week of the turkey: brown felt with a fan of paper feathers at the back.
        Kit k = on(T::TurkeyHat, 60);
        shell(k, k[S::Plaster], Vec3(0, .105f, -.01f), { { .110f, 0 }, { .106f, .06f }, { .07f, .105f }, { 0, .12f } }, 1.16f, Vec3(.26f, .13f, .05f),
              12, false);
        for (int i = 0; i < 9; ++i) {
            const float a = -1.3f + .325f * (float)i, w = .055f;
            const Vec3  d(std::sin(a), std::cos(a), 0), s(std::cos(a), -std::sin(a), 0), c(0, .16f, -.12f);
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), c - s * .015f, c + s * .015f, c + d * .26f + s * w, c + d * .26f - s * w, kLeafy[i % 4], true);
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), c + d * .26f - s * w, c + d * .26f + s * w, c + d * .32f + s * w * .4f, c + d * .32f - s * w * .4f,
                    kLeafy[(i + 2) % 4], true);
        }
        k.pipe(k[S::Plaster], Vec3(0, .17f, .11f), Vec3(0, .235f, .15f), .022f, Vec3(.30f, .16f, .06f), 7);
        k.ball(k[S::Plaster], 0, .25f, .155f, .026f, .026f, .026f, Vec3(.30f, .16f, .06f), 4, 7);
        k.tri(k[S::Plaster], Vec3(0, 1, 0), Vec3(-.01f, .25f, .175f), Vec3(.01f, .25f, .175f), Vec3(0, .242f, .215f), kGold);
        k.ball(k[S::Plaster], 0, .225f, .180f, .007f, .020f, .007f, kRibbon, 3, 6);
    }
    {   // Two people dance under it. The first wears the head: great eyes, a jaw, tufts of wool.
        Kit      k = on(T::LionHead, 120);
        uint32_t rng = 41;
        shell(k, k[S::Plaster], Vec3(0, -.02f, .06f), { { .34f, 0 }, { .37f, .12f }, { .33f, .28f }, { .20f, .40f }, { 0, .44f } }, 1.05f,
              kLantern * 1.1f, 14);
        k.box(k[S::Plaster], 0, -.12f, .30f, .24f, .035f, .16f, kLantern, nystreet::Whole);
        for (int i = 0; i < 26; ++i) {
            const float a = TWO_PI * (float)i / 26;
            k.ball(k[S::Plaster], .36f * std::sin(a), .0f + pick(rng, -.02f, .03f), .06f + .38f * std::cos(a), .05f, .05f, .05f,
                   i & 1 ? kWhite : kGold, 3, 6);
        }
        for (float e : { -1.0f, 1.0f }) {
            k.ball(k[S::Moulded], e * .15f, .22f, .37f, .085f, .085f, .06f, kWhite, 5, 10);
            k.ball(k[S::Moulded], e * .15f, .22f, .425f, .040f, .045f, .02f, kDark * .4f, 4, 8);
            k.sheet(k[S::Plaster], Vec3(e, .3f, 0), Vec3(e * .30f, .27f, .0f), Vec3(e * .32f, .20f, .12f), Vec3(e * .50f, .24f, .06f),
                    Vec3(e * .46f, .33f, -.02f), kGold, true);
        }
        k.ball(k[S::Plaster], 0, .10f, .46f, .08f, .05f, .05f, kGold, 4, 8);
        k.lathe(k[S::GoldLeaf], 0, .40f, .08f, { { .05f, 0 }, { .03f, .10f }, { .055f, .12f }, { 0, .17f } }, kGold, 8);
        for (int i = 0; i < 9; ++i) k.box(k[S::Moulded], -.20f + .05f * (float)i, -.07f, .445f, .018f, .020f, .008f, kWhite, nystreet::Whole);
    }
}

void cloaks(const std::function<Kit(SeasonThing, float)>& on) {
    // The chest's joint is 1.28 over the ground, the shoulders .20 to each side of it.
    {   // A bedsheet from the crown (.50 up) to the shins, with two holes in it.
        Kit k = on(T::GhostSheet, 90);
        std::vector<Ring> r = { { .44f, -.98f }, { .37f, -.60f }, { .31f, -.25f }, { .275f, .06f }, { .19f, .17f },
                                { .150f, .28f }, { .145f, .38f }, { .10f, .47f },  { 0, .50f } };
        for (size_t i = 0; i + 1 < r.size(); ++i) for (int j = 0; j < 18; ++j) {
            const float a = TWO_PI * (float)j / 18, b = TWO_PI * (float)(j + 1) / 18;
            auto at = [&](float q, int side, const Ring& g) {
                const float w = g.r * (g.y < .1f && (side & 1) ? .90f : 1.0f);
                return Vec3(w * std::sin(q), g.y, w * .88f * std::cos(q));
            };
            k.sheet(k[S::Plaster], Vec3(std::sin(a + .17f), i > 6 ? 2.0f : .1f, std::cos(a + .17f)), at(a, j, r[i]), at(b, j + 1, r[i]),
                    at(b, j + 1, r[i + 1]), at(a, j, r[i + 1]), kWhite * ((j & 1) ? 1.0f : .93f), true);
        }
        for (float e : { -.045f, .045f }) k.ball(k[S::Moulded], e, .345f, .124f, .022f, .030f, .012f, kDark * .4f, 4, 8);
        k.ball(k[S::Moulded], 0, .265f, .128f, .020f, .012f, .010f, kDark * .4f, 3, 8);
    }
    auto cape = [&](Kit& k, const Vec3* cols, int n, float low, float flare) {
        for (int j = 0; j < 8; ++j) for (int i = 0; i < n; ++i) {
            const float u0 = -1 + .25f * (float)j, u1 = u0 + .25f, v0 = (float)i / (float)n, v1 = (float)(i + 1) / (float)n;
            auto at = [&](float u, float v) {
                return Vec3(u * lerpf(.17f, .30f + .12f * flare, v), lerpf(.17f, low, v),
                            -.13f - .10f * v * flare - .025f * std::cos(u * 9.4f) * v + .05f * u * u);
            };
            k.sheet(k[S::Plaster], Vec3(0, .1f, -1), at(u0, v0), at(u1, v0), at(u1, v1), at(u0, v1), cols[i], true);
        }
        for (float e : { -1.0f, 1.0f }) k.pipe(k[S::Plaster], Vec3(e * .15f, .17f, -.09f), Vec3(0, .10f, .125f), .010f, cols[0], 4);
    };
    {
        Kit k = on(T::Cape, 70);
        const Vec3 c[3] = { Vec3(.05f, .02f, .06f), Vec3(.05f, .02f, .06f), Vec3(.30f, .02f, .03f) };
        cape(k, c, 3, -.92f, 1);
    }
    { Kit k = on(T::ColourCape, 80); cape(k, kSix, 6, -.70f, .6f); }
    {   // Painted on black: ribs, a spine, a breast bone. Before and behind.
        Kit k = on(T::Bones, 50);
        for (float z : { .150f, -.150f }) {
            for (int i = 0; i < 5; ++i)
                for (float e : { -1.0f, 1.0f })
                    k.pipe(k[S::Plaster], Vec3(e * .02f, .05f - .065f * (float)i, z),
                           Vec3(e * (.145f - .012f * (float)i), .07f - .065f * (float)i, z * .80f), .011f, kWhite, 4);
            k.pipe(k[S::Moulded], Vec3(0, .12f, z), Vec3(0, -.36f, z * .95f), .013f, kWhite, 5);
        }
    }
    {
        Kit k = on(T::Wings, 60);
        for (float e : { -1.0f, 1.0f }) for (int w = 0; w < 2; ++w) {
            const Vec3 root(e * .02f, w ? -.08f : .04f, -.15f), col = w ? kPink : kIceBlue;
            Vec3       was = root + Vec3(e * .05f, w ? -.02f : .06f, 0);
            for (int i = 1; i <= 6; ++i) {
                const float a = (w ? 2.75f : 1.15f) - .28f * (float)(i - 3) * (w ? -1.0f : 1.0f),
                            r = (w ? .30f : .44f) * (.75f + .25f * std::sin((float)i));
                const Vec3  p = root + Vec3(e * std::sin(a) * r, std::cos(a) * r, -.06f);
                for (float s : { -1.0f, 1.0f }) k.tri(k[S::Plaster], Vec3(0, 0, s), root, was, p, col * (i & 1 ? 1.1f : .95f));
                was = p;
            }
        }
    }
    {
        Kit k = on(T::RobotBox, 60);
        k.box(k[S::Metal], 0, -.14f, 0, .235f, .27f, .185f, kSilver, nystreet::Whole);
        k.box(k[S::Moulded], 0, -.06f, .187f, .15f, .10f, .003f, kDark, nystreet::Front);
        for (int i = 0; i < 6; ++i)
            bulb(k, Vec3(-.10f + .08f * (float)(i % 3), -.03f - .07f * (float)(i / 3), .195f), .016f, i & 1 ? kRedLight : kGreenLight);
        for (float e : { -1.0f, 1.0f }) k.lathe(k[S::Metal], e * .11f, -.30f, .19f, { { .035f, 0 }, { .035f, .01f }, { 0, .012f } }, kDark, 8);
    }
    {
        Kit k = on(T::ScarfWorn, 55);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12;
            k.pipe(k[S::Plaster], Vec3(.095f * std::sin(a), .175f, .09f * std::cos(a) + .01f),
                   Vec3(.095f * std::sin(b), .175f, .09f * std::cos(b) + .01f), .036f, kTeam[i & 1], 6);
        }
        for (int i = 0; i < 6; ++i) k.box(k[S::Plaster], .06f, .10f - .07f * (float)i, .150f, .045f, .035f, .010f, kTeam[i & 1], nystreet::Whole);
    }
    {
        Kit k = on(T::SwimRing, 60);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12;
            k.pipe(k[S::Plaster], Vec3(.27f * std::sin(a), -.36f, .24f * std::cos(a)), Vec3(.27f * std::sin(b), -.36f, .24f * std::cos(b)), .085f,
                   i & 1 ? kWhite : kRibbon, 7);
        }
    }
    {
        Kit k = on(T::Apron, 50);
        for (int i = 0; i < 4; ++i) {
            const float x0 = -.16f + .08f * (float)i, x1 = x0 + .08f;
            auto        z = [](float x) { return .172f - 1.6f * x * x; };
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(x0, -.72f, z(x0) + .03f), Vec3(x1, -.72f, z(x1) + .03f), Vec3(x1 * .75f, .02f, z(x1)),
                    Vec3(x0 * .75f, .02f, z(x0)), i & 1 ? kWhite : Vec3(.42f, .08f, .06f), true);
        }
        k.pipe(k[S::Moulded], Vec3(-.12f, .02f, .15f), Vec3(-.09f, .16f, .05f), .006f, kWhite, 3);
        k.pipe(k[S::Moulded], Vec3(.12f, .02f, .15f), Vec3(.09f, .16f, .05f), .006f, kWhite, 3);
    }
    {
        Kit k = on(T::VoteSash, 60);
        for (float z : { .160f, -.160f })
            k.sheet(k[S::Plaster], Vec3(0, 0, z), Vec3(-.17f, .10f, z * .75f), Vec3(-.09f, .15f, z * .75f), Vec3(.17f, -.28f, z),
                    Vec3(.10f, -.34f, z), z > 0 ? kSix[4] * 1.4f : kSix[0], true);
    }
    {   // The lion's back, from the head's wearer to the one who is its hind legs: 1.5 long.
        Kit k = on(T::LionCloth, 110);
        for (int i = 0; i < 6; ++i) for (int j = 0; j < 8; ++j) {
            const float z0 = .20f - .28f * (float)i, z1 = z0 - .28f, a = -1.35f + .3375f * (float)j, b = a + .3375f;
            auto at = [&](float q, float z) { return Vec3(.40f * std::sin(q), .20f + .26f * std::cos(q) - (std::fabs(q) > 1.2f ? .16f : 0.0f), z); };
            k.sheet(k[S::Plaster], Vec3(std::sin(a), std::cos(a), 0), at(a, z0), at(b, z0), at(b, z1), at(a, z1), (i + j) % 3 ? kLantern : kGold,
                    true);
        }
    }
    {   // Under the sole: the foot's joint is .09 over it.
        Kit k = on(T::Skate, 35);
        k.box(k[S::Metal], 0, -.128f, .055f, .004f, .020f, .150f, kSilver, nystreet::Whole);
        for (float z : { -.04f, .12f }) k.box(k[S::Brushed], 0, -.100f, z, .012f, .014f, .022f, kSteel, nystreet::Whole);
        k.box(k[S::Moulded], 0, -.020f, -.005f, .050f, .085f, .055f, kWhite, nystreet::Whole);
        k.box(k[S::Moulded], 0, -.055f, .095f, .046f, .036f, .070f, kWhite, nystreet::Whole);
        for (int i = 0; i < 4; ++i)
            k.box(k[S::Plaster], 0, .035f - .022f * (float)i, .052f + .010f * (float)i, .030f, .003f, .003f, kRibbon, nystreet::Whole);
    }
}
}

void buildWorn(std::vector<NyModel>& all) {
    static NyDetail none;
    const std::function<Kit(SeasonThing, float)> on = [&](SeasonThing t, float range) {
        NyPart& p = all[(size_t)t].part;
        p.range = range;
        return Kit(p, none, Frame::turned(Vec3(), 0), false);
    };
    hats(on);
    cloaks(on);
}

} // namespace nyseason
} // namespace pm
