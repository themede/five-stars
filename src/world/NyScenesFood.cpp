// Carts and what is eaten from them: sausages, rice and lamb, coffee, chestnuts, ices, fruit, soup.
#include "NyScenesThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyscene {
namespace {

// Two wheels, a steel box with lids, bottles in a row, pictures and a parasol.
void hotDogCart(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    SimpleMeshData& s = p.of(NySkin::Metal);
    box(p.of(NySkin::QuiltSteel), Vec3(0, .66f, 0), Vec3(.92f, .30f, .38f), kSteel * 1.1f);
    box(s, Vec3(0, .975f, 0), Vec3(.97f, .018f, .43f), kSteel * 1.35f);
    for (float z : { -.40f, .40f }) wheel(m, Vec3(-.42f, .27f, z), .27f, .06f, kBlack, kWhite, 5);
    for (float x : { .55f, .85f }) rod(s, Vec3(x, 0, .25f), Vec3(x, .4f, .25f), .02f, .02f, kDull, 6);
    // Its long sides: a red band, HOT DOGS on it, and four pictures of what one gets.
    for (float z : { -1.0f, 1.0f }) {
        facing(m, Vec3(0, 0, z), Vec3(-.90f, .42f, z * .384f), Vec3(.90f, .42f, z * .384f), Vec3(.90f, .90f, z * .384f), Vec3(-.90f, .90f, z * .384f), kRed);
        words(m, Vec3(0, .68f, z * .388f), .15f, "HOT DOGS", kGold, 1.6f, Vec3(0, 0, z));
        for (int i = 0; i < 4; ++i) {
            const Vec3 c(-.60f + .40f * (float)i, .545f, z * .387f);
            box(m, c, Vec3(.13f, .075f, .003f), kWhite);
            box(m, c + Vec3(0, 0, z * .004f), Vec3(.09f, .035f, .003f), i % 2 ? kOrange : kCard);
            box(m, c + Vec3(0, .008f, z * .007f), Vec3(.10f, .012f, .003f), kRed * .8f);
        }
    }
    // Wells with their lids, one open on sausages in rows.
    for (int i = 0; i < 2; ++i) box(s, Vec3(-.62f + .46f * (float)i, 1.02f, -.04f), Vec3(.21f, .03f, .24f), kSteel * 1.5f);
    box(m, Vec3(.28f, .996f, -.04f), Vec3(.21f, .004f, .24f), kDark);
    for (int i = 0; i < 6; ++i) rod(m, Vec3(.12f + .064f * (float)i, 1.012f, -.24f), Vec3(.12f + .064f * (float)i, 1.012f, .16f), .02f, .02f, Vec3(.38f, .12f, .06f), 5);
    block(s, Vec3(.28f, 1.17f, -.29f), Vec3(.21f, 0, 0), Vec3(0, .20f, -.05f), Vec3(0, .004f, .012f), kSteel * 1.5f);
    const Vec3 sauce[5] = { { .55f, .05f, .03f }, { .70f, .50f, .04f }, { .55f, .05f, .03f }, { .10f, .26f, .06f }, { .60f, .56f, .45f } };
    for (int i = 0; i < 5; ++i) lathe(m, Vec3(.58f + .075f * (float)i, .993f, .22f), { { .028f, 0 }, { .030f, .13f }, { .010f, .16f }, { .006f, .21f }, { 0, .211f } }, sauce[i], 7);
    for (int i = 0; i < 6; ++i) lathe(m, Vec3(-.80f + .085f * (float)i, .993f, .31f), { { .031f, 0 }, { .031f, .105f }, { 0, .106f } }, i % 3 == 0 ? kRed : i % 3 == 1 ? kBlue : kOrange, 8);
    box(m, Vec3(.72f, 1.06f, -.10f), Vec3(.12f, .07f, .12f), kCream);                    // rolls in their bag
    parasol(p, Vec3(-.05f, .99f, -.31f), 2.18f, 1.12f, kRed, kGold);
}

// A box on wheels with a hatch along the front: counter, griddle or urns, a board, a lamp for the night.
void kitchen(NyPart& p, float half, const Vec3& body, const Vec3& band, const char* name, const char* line, bool grill) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    SimpleMeshData& s = p.of(NySkin::Metal);
    const float zb = -.60f, zf = .55f, top = 2.45f;
    box(s, Vec3(0, .235f, 0), Vec3(half, .015f, .58f), kDull);                           // the floor one stands on
    box(s, Vec3(0, .66f, zf), Vec3(half, .44f, .03f), body);
    box(s, Vec3(0, 1.36f, zb), Vec3(half, 1.10f, .03f), body);
    for (float x : { -1.0f, 1.0f }) {
        box(s, Vec3(x * half, .68f, -.02f), Vec3(.03f, .46f, .60f), body);
        box(s, Vec3(x * half, 1.68f, -.30f), Vec3(.03f, .54f, .32f), body);
        beam(s, Vec3(x * half, 1.1f, zf), Vec3(x * half, 2.2f, zf), .03f, kSteel);
    }
    box(s, Vec3(0, top - .04f, -.02f), Vec3(half + .06f, .05f, .64f), body * .9f);
    box(s, Vec3(0, 1.125f, zf + .09f), Vec3(half, .018f, .17f), kSteel * 1.4f);          // the counter
    box(m, Vec3(0, .80f, zf + .034f), Vec3(half * .97f, .24f, .006f), band);
    words(m, Vec3(0, .82f, zf + .044f), .20f, name, kWhite, half * 1.7f);
    words(m, Vec3(0, .64f, zf + .044f), .09f, line, kGold, half * 1.7f);
    box(m, Vec3(0, 2.30f, zf + .04f), Vec3(half, .13f, .02f), band);
    words(m, Vec3(0, 2.22f, zf + .064f), .16f, name, kWhite, half * 1.7f);
    stripes(m, -half, half, zf + .06f, 2.18f, zf + .75f, 1.98f, 8, band, kWhite, .10f);
    for (float x : { -.62f, .62f }) for (float z : { -.45f, .45f }) wheel(m, Vec3(x * half, .17f, z), .17f, .09f, kBlack, kSteel, 3);
    for (int i = 0; i < 3; ++i) box(p.glow, Vec3(half * (-.6f + .6f * (float)i), top - .12f, .18f), Vec3(.20f, .015f, .03f), Vec3(1.0f, .86f, .62f));
    if (grill) {
        box(s, Vec3(-half * .35f, 1.02f, .15f), Vec3(half * .5f, .02f, .22f), kDark * .5f);
        uint32_t rng = 5;
        for (int i = 0; i < 26; ++i) ball(m, Vec3(-half * .35f + pick(rng, -.55f, .55f), 1.05f, .15f + pick(rng, -.16f, .16f)), Vec3(.03f, .014f, .025f), Vec3(.42f, .22f, .08f) * pick(rng, .7f, 1.2f), 3, 5);
        for (int i = 0; i < 3; ++i) box(m, Vec3(half * (.30f + .2f * (float)i), 1.04f, .15f), Vec3(.09f, .03f, .16f), i == 0 ? Vec3(.66f, .48f, .10f) : i == 1 ? Vec3(.16f, .34f, .08f) : Vec3(.55f, .10f, .06f));
        for (int i = 0; i < 4; ++i) lathe(m, Vec3(half * (.45f + .13f * (float)i), 1.143f, zf + .16f), { { .027f, 0 }, { .028f, .13f }, { .009f, .16f }, { .005f, .20f }, { 0, .201f } }, i % 2 ? kWhite : kRed, 7);
    } else {
        for (float x : { -.45f, -.05f }) { lathe(s, Vec3(x, 1.0f, .05f), { { .15f, 0 }, { .15f, .42f }, { .10f, .47f }, { .03f, .50f }, { 0, .501f } }, kSteel * 1.5f, 12); box(m, Vec3(x, 1.09f, .22f), Vec3(.015f, .02f, .03f), kBlack); }
        for (int i = 0; i < 5; ++i) lathe(m, Vec3(.30f + .10f * (float)i, 1.143f, zf + .10f), { { .035f, 0 }, { .04f, .24f }, { 0, .241f } }, kWhite, 8);          // towers of cups
        for (int i = 0; i < 9; ++i) ball(m, Vec3(-.78f + .11f * (float)(i % 5), 1.165f + .045f * (float)(i / 5), zf + .06f + .10f * (float)(i % 2)), Vec3(.052f, .024f, .045f), Vec3(.46f, .26f, .10f) * (1.0f + .1f * std::sin((float)i)), 4, 7);
    }
    // What it costs, on the wall behind the cook.
    box(m, Vec3(half * .72f, 1.90f, zb + .05f), Vec3(half * .24f, .22f, .012f), kBlack);
    for (int i = 0; i < 4; ++i) box(m, Vec3(half * .72f, 2.03f - .085f * (float)i, zb + .064f), Vec3(half * (.20f - .02f * (float)(i % 3)), .012f, .002f), i ? kWhite : kGold);
}

// Half an oil drum over coals, a pan of nuts on it, paper cones in a rack.
void chestnutCart(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(m, Vec3(0, .48f, 0), Vec3(.58f, .22f, .33f), kGreen);
    words(m, Vec3(0, .46f, .335f), .11f, "CHESTNUTS", kGold, 1.05f);
    words(m, Vec3(0, .46f, -.335f), .11f, "CHESTNUTS", kGold, 1.05f, Vec3(0, 0, -1));
    for (float z : { -.36f, .36f }) wheel(m, Vec3(-.25f, .26f, z), .26f, .04f, kDark, kRed, 4);
    beam(m, Vec3(.5f, 0, 0), Vec3(.5f, .3f, 0), .025f, kDark);
    lathe(m, Vec3(-.15f, .70f, 0), { { .27f, 0 }, { .29f, .20f }, { .31f, .21f }, { .30f, .24f }, { .26f, .22f } }, kBlack * 1.5f, 14);
    lathe(p.glow, Vec3(-.15f, .74f, 0), { { .292f, 0 }, { .292f, .03f } }, Vec3(1.0f, .32f, .06f), 14);
    lathe(m, Vec3(-.15f, .915f, 0), { { .27f, 0 }, { 0, .001f } }, kBlack, 14);
    uint32_t rng = 9;
    for (int i = 0; i < 40; ++i) { const float a = pick(rng, 0, TWO_PI), r = .24f * std::sqrt(rnd(rng)); ball(m, Vec3(-.15f + r * std::sin(a), .935f, r * std::cos(a)), Vec3(.026f, .02f, .024f), Vec3(.26f, .11f, .05f) * pick(rng, .7f, 1.3f), 3, 5); }
    for (int i = 0; i < 6; ++i) lathe(m, Vec3(.27f + .10f * (float)(i % 3), .70f, -.10f + .16f * (float)(i / 3)), { { .012f, 0 }, { .045f, .16f }, { .03f, .15f } }, kCream, 8);
    rod(m, Vec3(.52f, .70f, -.28f), Vec3(.52f, 1.62f, -.28f), .016f, .016f, kDark, 6);
    box(m, Vec3(.30f, 1.52f, -.28f), Vec3(.24f, .10f, .008f), kBlack);
    words(m, Vec3(.30f, 1.47f, -.270f), .10f, "HOT", kGold);
    ball(p.glow, Vec3(.52f, 1.68f, -.28f), Vec3(.05f, .07f, .05f), Vec3(1.0f, .75f, .40f), 5, 8);
}

// Two wheels before, one behind, a cold box with cones painted on it.
void iceTrike(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 mint(.36f, .58f, .50f), pink(.66f, .36f, .40f);
    box(m, Vec3(-.35f, .72f, 0), Vec3(.52f, .30f, .34f), kWhite);
    box(m, Vec3(-.35f, 1.03f, 0), Vec3(.55f, .02f, .37f), mint);
    for (int i = 0; i < 3; ++i) lathe(m, Vec3(-.70f + .34f * (float)i, 1.05f, 0), { { .11f, 0 }, { .11f, .04f }, { .03f, .05f }, { .02f, .09f }, { 0, .091f } }, kSteel * 1.4f, 10);
    for (float z : { -1.0f, 1.0f }) {
        box(m, Vec3(-.35f, .53f, z * .342f), Vec3(.50f, .07f, .004f), pink);
        words(m, Vec3(-.35f, .72f, z * .345f), .16f, "ICES", pink, 1.0f, Vec3(0, 0, z));
        for (float x : { -.78f, .08f }) { tri(m, Vec3(0, 0, z), Vec3(x - .05f, .82f, z * .346f), Vec3(x + .05f, .82f, z * .346f), Vec3(x, .66f, z * .346f), kCard); lathe(m, Vec3(x, .855f, z * .335f), { { 0, -.045f }, { .05f, -.02f }, { .045f, .02f }, { 0, .05f } }, x < -.3f ? pink : Vec3(.40f, .22f, .10f), 8); }
        wheel(m, Vec3(-.35f, .30f, z * .42f), .30f, .04f, kBlack, kSteel * 1.3f, 5);
    }
    wheel(m, Vec3(.78f, .30f, 0), .30f, .04f, kBlack, kSteel * 1.3f, 5);
    beam(m, Vec3(.12f, .55f, 0), Vec3(.78f, .30f, 0), .02f, pink); beam(m, Vec3(.50f, .42f, 0), Vec3(.56f, .92f, 0), .018f, pink);
    block(m, Vec3(.57f, .95f, 0), Vec3(.13f, 0, 0), Vec3(0, .03f, 0), Vec3(0, 0, .09f), kBlack);
    lathe(p.of(NySkin::GoldLeaf), Vec3(.12f, 1.05f, .22f), { { .05f, 0 }, { .045f, .04f }, { .012f, .07f }, { 0, .071f } }, kGold, 10);      // the bell
    parasol(p, Vec3(-.35f, 1.05f, -.20f), 2.12f, 1.0f, pink, kWhite);
}

// A shopping trolley, two coolers, a cloth; a parasol tied to it.
void tamaleCart(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (float x : { -.42f, .42f }) for (float z : { -.24f, .24f }) { wheel(m, Vec3(x, .07f, z), .07f, .03f, kBlack, kDull, 2); beam(m, Vec3(x, .1f, z), Vec3(x, .75f, z), .012f, kSteel); }
    for (float y : { .32f, .52f, .75f }) for (float z : { -.24f, .24f }) beam(m, Vec3(-.42f, y, z), Vec3(.42f, y, z), .010f, kSteel);
    box(m, Vec3(-.20f, .60f, 0), Vec3(.19f, .26f, .21f), kRed); box(m, Vec3(-.20f, .88f, 0), Vec3(.20f, .025f, .22f), kWhite);
    box(m, Vec3(.22f, .55f, 0), Vec3(.17f, .21f, .20f), kBlue); box(m, Vec3(.22f, .78f, 0), Vec3(.18f, .025f, .21f), kWhite);
    cloth(m, Vec3(-.02f, .905f, .23f), Vec3(-.38f, .905f, .23f), Vec3(-.38f, .62f, .245f), Vec3(-.02f, .62f, .245f), kGold);
    lathe(m, Vec3(.22f, .805f, 0), { { .12f, 0 }, { .13f, .16f }, { .135f, .17f }, { .02f, .20f }, { 0, .22f } }, kSteel * 1.3f, 12);
    box(m, Vec3(.0f, .30f, .255f), Vec3(.34f, .10f, .006f), kCard);
    words(m, Vec3(0, .26f, .263f), .10f, "TAMALES", kBlack, .62f);
    parasol(p, Vec3(.40f, .3f, -.24f), 2.12f, 1.05f, kBlue, kGold);
}

// Tiers of boxes under a striped cloth, prices on sticks, a scale.
void fruitStand(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    SimpleMeshData& w = p.of(NySkin::Wood);
    const Vec3 fruit[8] = { { .55f, .07f, .04f }, { .66f, .30f, .03f }, { .28f, .44f, .07f }, { .64f, .54f, .08f }, { .20f, .06f, .18f }, { .60f, .16f, .09f }, { .38f, .22f, .09f }, { .14f, .34f, .08f } };
    uint32_t rng = 71;
    const Vec3 up = normalize(Vec3(0, 1, .42f)), f = normalize(Vec3(0, -.42f, 1));
    for (int tier = 0; tier < 3; ++tier) for (int i = 0; i < 7; ++i) {
        const Vec3 c(-1.62f + .54f * (float)i, .52f + .24f * (float)(2 - tier), .20f + .30f * (float)tier);
        block(w, c, Vec3(.255f, 0, 0), up * .06f, f * .155f, kWood * (i % 2 ? 1.0f : .85f));
        const int kind = (tier * 3 + i * 5) % 8;
        const float r = kind == 7 ? .085f : kind == 4 ? .030f : .045f;
        const int nx = std::max(2, (int)(.46f / (2.0f * r))), nz = std::max(1, (int)(.27f / (2.0f * r)));
        for (int a = 0; a < nx; ++a) for (int b = 0; b < nz; ++b)
            ball(m, c + up * (.06f + r * .7f) + Vec3((-.5f * (float)(nx - 1) + (float)a) * 2.0f * r + pick(rng, -.006f, .006f), 0, 0) + f * ((-.5f * (float)(nz - 1) + (float)b) * 2.0f * r), Vec3(r, r * .95f, r), fruit[kind] * pick(rng, .82f, 1.18f), 3, 6);
        if ((i + tier) % 2 == 0) { const Vec3 q = c + up * .16f - f * .10f; box(m, q + Vec3(0, .06f, 0), Vec3(.075f, .05f, .004f), kWhite); words(m, q + Vec3(0, .03f, .006f), .055f, tier == 1 ? "99" : i % 3 ? "2.50" : "1.75", kRed, .13f); }
    }
    box(w, Vec3(0, .26f, .38f), Vec3(1.86f, .26f, .30f), kDark);
    for (float x : { -1.86f, 1.86f }) { beam(m, Vec3(x, 0, .98f), Vec3(x, 2.15f, .98f), .02f, kDull); beam(m, Vec3(x, 0, .04f), Vec3(x, 2.55f, .04f), .02f, kDull); }
    stripes(m, -1.95f, 1.95f, .02f, 2.55f, 1.18f, 2.14f, 13, kGreen, kWhite);
    rod(m, Vec3(1.45f, 2.3f, .75f), Vec3(1.45f, 1.55f, .75f), .006f, .006f, kDull, 4);                       // the scale hangs
    lathe(m, Vec3(1.45f, 1.36f, .75f), { { .02f, 0 }, { .15f, .05f }, { .16f, .07f } }, kSteel * 1.4f, 12); lathe(m, Vec3(1.45f, 1.55f, .75f), { { .07f, 0 }, { .07f, .03f }, { 0, .031f } }, kWhite, 10);
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) rod(m, Vec3(-1.4f + .5f * (float)i + .05f * (float)k, 2.18f, .55f), Vec3(-1.42f + .5f * (float)i + .07f * (float)k, 1.98f, .57f), .022f, .012f, Vec3(.62f, .50f, .08f), 5);
    for (int i = -1; i <= 1; ++i) ball(p.glow, Vec3(1.2f * (float)i, 2.13f, .70f), Vec3(.05f, .07f, .05f), Vec3(1.0f, .82f, .52f), 4, 7);
}

void handFood(std::vector<NyModel>& all) {
    // A roll with a line of mustard, lying across the fist.
    { SimpleMeshData& m = slot(all, SceneThing::HotDog, 30).of(NySkin::Plaster);
      for (float x : { -.018f, .018f }) rod(m, Vec3(x, -.07f, 0), Vec3(x, .075f, 0), .021f, .021f, Vec3(.55f, .36f, .15f), 6);
      rod(m, Vec3(0, -.085f, .018f), Vec3(0, .092f, .018f), .015f, .015f, Vec3(.42f, .11f, .05f), 6);
      for (int i = 0; i < 6; ++i) beam(m, Vec3(i % 2 ? .006f : -.006f, -.07f + .025f * (float)i, .033f), Vec3(i % 2 ? -.006f : .006f, -.045f + .025f * (float)i, .033f), .0035f, kGold);
      box(m, Vec3(0, -.04f, -.012f), Vec3(.045f, .045f, .004f), kWhite); }
    { SimpleMeshData& m = slot(all, SceneThing::FoamBox, 30).of(NySkin::Plaster);        // lies on the palm: z is up out of it
      block(m, Vec3(0, .02f, .025f), Vec3(.09f, 0, 0), Vec3(0, .09f, 0), Vec3(0, 0, .02f), kWhite);
      block(m, Vec3(0, .125f, .085f), Vec3(.09f, 0, 0), Vec3(0, .012f, .055f), Vec3(0, .004f, -.001f), kWhite);
      uint32_t r = 3; for (int i = 0; i < 16; ++i) ball(m, Vec3(pick(r, -.065f, .065f), pick(r, -.045f, .085f), .05f), Vec3(.018f, .016f, .010f), i % 3 ? Vec3(.62f, .48f, .14f) : i % 2 ? Vec3(.40f, .20f, .08f) : Vec3(.14f, .32f, .08f), 3, 5); }
    { SimpleMeshData& m = slot(all, SceneThing::PaperCone, 30).of(NySkin::Plaster);
      lathe(m, Vec3(), { { .008f, -.08f }, { .045f, .06f }, { .04f, .055f } }, kCream, 8);
      for (int i = 0; i < 5; ++i) ball(m, Vec3(.02f * std::sin(1.26f * (float)i), .065f, .02f * std::cos(1.26f * (float)i)), Vec3(.015f, .013f, .015f), Vec3(.28f, .12f, .05f), 3, 5); }
    { SimpleMeshData& m = slot(all, SceneThing::IceCone, 30).of(NySkin::Plaster);
      lathe(m, Vec3(), { { .005f, -.06f }, { .030f, .055f }, { .026f, .06f } }, kCard * 1.2f, 8);
      ball(m, Vec3(0, .085f, 0), Vec3(.036f, .036f, .036f), Vec3(.68f, .40f, .44f), 5, 8); ball(m, Vec3(0, .135f, 0), Vec3(.028f, .028f, .028f), kWhite, 5, 8); }
    { SimpleMeshData& m = slot(all, SceneThing::Bread, 40).of(NySkin::Plaster);            // a loaf in its paper
      rod(m, Vec3(0, -.20f, 0), Vec3(0, .30f, 0), .035f, .03f, Vec3(.50f, .28f, .11f), 7); box(m, Vec3(0, -.06f, 0), Vec3(.042f, .12f, .042f), kWhite); }
    { SimpleMeshData& m = slot(all, SceneThing::Bowl, 30).of(NySkin::Plaster);
      lathe(m, Vec3(0, -.02f, .02f), { { .035f, 0 }, { .07f, .055f }, { .064f, .055f }, { .06f, .042f }, { 0, .042f } }, kWhite, 12); lathe(m, Vec3(0, -.02f, .02f), { { .061f, .044f }, { 0, .046f } }, Vec3(.50f, .24f, .07f), 12); }
    { SimpleMeshData& m = slot(all, SceneThing::Ladle, 30).of(NySkin::Metal);
      rod(m, Vec3(0, .10f, 0), Vec3(0, -.24f, 0), .006f, .006f, kSteel * 1.4f, 5); lathe(m, Vec3(0, -.28f, 0), { { .01f, -.02f }, { .045f, .01f }, { .05f, .04f } }, kSteel * 1.4f, 10); }
}
}

void buildFood(std::vector<NyModel>& all) {
    hotDogCart(slot(all, SceneThing::HotDogCart, 95));
    kitchen(slot(all, SceneThing::HalalCart, 95), 1.35f, kSteel * 1.2f, Vec3(.42f, .10f, .05f), "RICE AND LAMB", "HALAL - SIX DOLLARS - WHITE SAUCE", true);
    kitchen(slot(all, SceneThing::CoffeeCart, 95), 1.15f, kSteel * 1.4f, Vec3(.05f, .16f, .24f), "COFFEE", "ROLLS - DOUGHNUTS - TEA", false);
    chestnutCart(slot(all, SceneThing::ChestnutCart, 80));
    iceTrike(slot(all, SceneThing::IceTrike, 85));
    tamaleCart(slot(all, SceneThing::TamaleCart, 80));
    fruitStand(slot(all, SceneThing::FruitStand, 90));
    handFood(all);
    { NyPart& p = slot(all, SceneThing::SoupTable, 60);
      SimpleMeshData& m = p.of(NySkin::Plaster);
      box(m, Vec3(0, .745f, 0), Vec3(.92f, .015f, .36f), kWhite);
      for (float x : { -.80f, .80f }) for (float z : { -.28f, .28f }) beam(m, Vec3(x, 0, z), Vec3(x, .73f, z), .016f, kDull);
      cloth(m, Vec3(-.92f, .75f, .365f), Vec3(.92f, .75f, .365f), Vec3(.92f, .22f, .40f), Vec3(-.92f, .22f, .40f), kBlue);
      words(m, Vec3(0, .46f, .400f), .15f, "HOT SOUP - FREE", kWhite, 1.6f);
      for (float x : { -.45f, .05f }) lathe(p.of(NySkin::Brushed), Vec3(x, .76f, -.04f), { { .17f, 0 }, { .18f, .30f }, { .185f, .31f }, { .16f, .31f }, { .16f, .27f }, { 0, .27f } }, kSteel * 1.4f, 14);
      for (int i = 0; i < 4; ++i) lathe(m, Vec3(.42f + .13f * (float)(i % 2), .76f, -.12f + .20f * (float)(i / 2)), { { .035f, 0 }, { .06f, .05f }, { .063f, .14f }, { .055f, .14f } }, kWhite, 9);
      for (int i = 0; i < 7; ++i) ball(m, Vec3(.74f + .07f * (float)(i % 3 - 1), .79f + .05f * (float)(i / 3), .10f - .1f * (float)(i % 2)), Vec3(.045f, .032f, .04f), Vec3(.50f, .30f, .12f), 4, 6);
      ball(p.glow, Vec3(-.80f, 1.02f, -.2f), Vec3(.05f, .08f, .05f), Vec3(1.0f, .80f, .48f), 5, 8); rod(m, Vec3(-.80f, .76f, -.2f), Vec3(-.80f, .95f, -.2f), .03f, .02f, kBlack, 6); }
    { SimpleMeshData& m = slot(all, SceneThing::BreadRack, 60).of(NySkin::Plaster);
      for (float x : { -.30f, .30f }) for (float z : { -.24f, .24f }) { beam(m, Vec3(x, .10f, z), Vec3(x, 1.62f, z), .012f, kSteel); wheel(m, Vec3(x, .05f, z), .05f, .02f, kBlack, kDull, 1); }
      for (int t = 0; t < 5; ++t) {
          const float y = .30f + .28f * (float)t;
          box(m, Vec3(0, y, 0), Vec3(.29f, .012f, .23f), kWood);
          for (int i = 0; i < 6; ++i) { if (t % 2) rod(m, Vec3(-.24f + .095f * (float)i, y + .045f, -.21f), Vec3(-.24f + .095f * (float)i, y + .045f, .21f), .034f, .03f, Vec3(.52f, .30f, .11f), 6); else ball(m, Vec3(-.20f + .20f * (float)(i % 3), y + .06f, i < 3 ? -.10f : .11f), Vec3(.085f, .055f, .08f), Vec3(.46f, .25f, .09f), 4, 8); }
      } }
}

} // namespace nyscene
} // namespace pm
