// What people sell, shine, read, preach from and queue behind.
#include "NyScenesThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyscene {
namespace {
const Vec3 kBloom[6] = { { .62f, .07f, .10f }, { .68f, .52f, .08f }, { .66f, .64f, .60f }, { .60f, .28f, .42f }, { .36f, .16f, .46f }, { .68f, .30f, .06f } };

void legs(SimpleMeshData& m, float x, float z, float y, const Vec3& col, float half = .016f) {
    for (float a : { -x, x }) { beam(m, Vec3(a, 0, -z), Vec3(a, y, z), half, col); beam(m, Vec3(a, 0, z), Vec3(a, y, -z), half, col); }
}

// A fir: a stem and three skirts of needles, each a cone with a ragged hem.
void fir(SimpleMeshData& m, const Vec3& foot, const Vec3& axis, float high, float wide, uint32_t seed) {
    const Vec3 u = normalize(axis), r = normalizeSafe(cross(u, Vec3(0, 0, 1)), Vec3(1, 0, 0)), f = cross(r, u);
    rod(m, foot, foot + u * (high * .3f), .035f, .03f, kDark, 6);
    for (int k = 0; k < 4; ++k) {
        const float y0 = high * (.14f + .20f * (float)k), y1 = y0 + high * .34f, w = wide * (1.0f - .22f * (float)k);
        const int n = 9;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / n + (float)k, b = TWO_PI * (float)(i + 1) / n + (float)k, c = (a + b) * .5f, drop = pick(seed, .02f, .10f) * high * .5f;
            const Vec3 p = foot + u * y0 + (r * std::sin(a) + f * std::cos(a)) * (w * .82f), q = foot + u * y0 + (r * std::sin(b) + f * std::cos(b)) * (w * .82f), t = foot + u * (y0 - drop) + (r * std::sin(c) + f * std::cos(c)) * w, top = foot + u * std::min(y1, high);
            const Vec3 out = r * std::sin(c) + f * std::cos(c) + u * .4f, col = kLeaf * pick(seed, .7f, 1.25f);
            tri(m, out, p, t, top, col); tri(m, out, t, q, top, col * .9f);
            tri(m, u * -1.0f, p, q, t, col * .5f);
        }
    }
}

// A person's name for what they sell is on the cloth; the wares are in rows.
void bookTable(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 41;
    for (float x : { .10f, 1.22f }) legs(m, x, .28f, .73f, kDull);
    for (float x : { -.66f, .66f }) box(m, Vec3(x, .745f, 0), Vec3(.65f, .015f, .38f), kWood);
    cloth(m, Vec3(-1.31f, .765f, .385f), Vec3(1.31f, .765f, .385f), Vec3(1.31f, .45f, .40f), Vec3(-1.31f, .45f, .40f), kBlue * .7f);
    words(m, Vec3(0, .55f, .402f), .13f, "BOOKS - 2 DOLLARS - 3 FOR 5", kCream, 2.3f);
    float x = -1.24f;
    while (x < 1.2f) {                                                        // spines up, two rows
        const float w = pick(rng, .018f, .042f), h = pick(rng, .085f, .125f);
        for (float z : { -.20f, .02f }) box(m, Vec3(x + w * .5f, .762f + h, z), Vec3(w * .48f, h, .085f), kBloom[dice(rng, 6)] * pick(rng, .4f, 1.0f));
        x += w + .002f;
    }
    for (int i = 0; i < 9; ++i) block(m, Vec3(-1.15f + .285f * (float)i, .772f + .01f * (float)(i % 3), .25f), Vec3(.075f, 0, .01f), Vec3(0, .012f, 0), Vec3(-.013f, 0, .10f), kBloom[(i * 5) % 6] * .8f);
}

void flowerStand(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 19;
    for (int row = 0; row < 2; ++row) for (int i = 0; i < 5; ++i) {
        const Vec3 c(-.88f + .44f * (float)i, row ? .32f : 0.0f, row ? -.22f : .20f);
        if (row) box(m, Vec3(c.x, .16f, c.z), Vec3(.21f, .16f, .17f), kWood * .8f);
        lathe(m, c, { { .10f, 0 }, { .14f, .30f }, { .145f, .31f }, { .12f, .28f }, { 0, .27f } }, i % 2 ? kGreen : kDull, 9);
        const Vec3 col = kBloom[(i * 2 + row * 3) % 6];
        for (int k = 0; k < 11; ++k) {
            const float a = pick(rng, 0, TWO_PI), r = pick(rng, .02f, .17f), h = pick(rng, .46f, .62f);
            const Vec3 t = c + Vec3(r * std::sin(a), h, r * std::cos(a));
            beam(m, c + Vec3(0, .27f, 0), t, .006f, kLeaf * 1.6f);
            ball(m, t, Vec3(.045f, .035f, .045f), col * pick(rng, .8f, 1.15f), 3, 6);
        }
    }
    box(m, Vec3(0, 1.05f, -.40f), Vec3(.34f, .12f, .01f), kBlack); rod(m, Vec3(0, 0, -.41f), Vec3(0, .95f, -.41f), .014f, .014f, kDull, 5);
    words(m, Vec3(0, 1.00f, -.388f), .11f, "ROSES 10", kWhite, .62f);
}

// Sunglasses in ranks on a leaning board, a mirror on top.
void glassesRack(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 up = normalize(Vec3(0, 1, -.22f)), f = normalize(Vec3(0, .22f, 1)), c(0, .95f, .06f);
    block(m, c, Vec3(.68f, 0, 0), up * .58f, f * .015f, kWhite * .9f);
    for (float x : { -.6f, .6f }) { beam(m, Vec3(x, 0, .22f), c + Vec3(x, 0, 0) + up * .5f, .018f, kDull); beam(m, Vec3(x, 0, -.35f), c + Vec3(x, 0, 0) + up * .5f, .018f, kDull); }
    for (int r = 0; r < 6; ++r) for (int i = 0; i < 6; ++i) {
        const Vec3 q = c + up * (-.48f + .185f * (float)r) + f * .03f + Vec3(-.55f + .22f * (float)i, 0, 0), col = (r + i) % 3 ? kBlack : kBloom[(r * 2 + i) % 6] * .8f;
        for (float s : { -.042f, .042f }) block(m, q + Vec3(s, 0, 0), Vec3(.033f, 0, 0), up * .024f, f * .004f, kBlack);
        beam(m, q - Vec3(.082f, 0, 0) + up * .022f, q + Vec3(.082f, 0, 0) + up * .022f, .005f, col);
    }
    block(m, c + up * .72f, Vec3(.15f, 0, 0), up * .11f, f * .012f, kGold); block(m, c + up * .72f + f * .013f, Vec3(.13f, 0, 0), up * .09f, f * .002f, Vec3(.45f, .52f, .58f));
}

void scarfRail(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (float x : { -.85f, .85f }) { beam(m, Vec3(x, 0, -.28f), Vec3(x, 1.55f, 0), .016f, kDull); beam(m, Vec3(x, 0, .28f), Vec3(x, 1.55f, 0), .016f, kDull); }
    beam(m, Vec3(-.9f, 1.55f, 0), Vec3(.9f, 1.55f, 0), .018f, kSteel);
    for (int i = 0; i < 9; ++i) {
        const float x = -.76f + .19f * (float)i, l = .60f + .16f * (float)((i * 7) % 4);
        for (float s : { -1.0f, 1.0f }) {
            cloth(m, Vec3(x - .07f, 1.575f, s * .02f), Vec3(x + .07f, 1.575f, s * .02f), Vec3(x + .08f, 1.575f - l, s * .06f), Vec3(x - .07f, 1.575f - l, s * .06f), kBloom[(i * 5) % 6]);
            cloth(m, Vec3(x - .072f, 1.575f - l * .75f, s * .056f), Vec3(x + .078f, 1.575f - l * .75f, s * .056f), Vec3(x + .08f, 1.575f - l * .85f, s * .061f), Vec3(x - .072f, 1.575f - l * .85f, s * .061f), kWhite);
        }
    }
    for (int i = 0; i < 6; ++i) lathe(m, Vec3(-.7f + .28f * (float)i, 1.57f, 0), { { .085f, 0 }, { .10f, .05f }, { .075f, .14f }, { .02f, .17f }, { .03f, .20f }, { 0, .21f } }, kBloom[(i * 2 + 1) % 6] * .8f, 9);      // woollen caps
}
}

void buildTrade(std::vector<NyModel>& all) {
    { SimpleMeshData& m = slot(all, SceneThing::ShineStand, 70).of(NySkin::Plaster);
      box(m, Vec3(0, .15f, .12f), Vec3(.44f, .15f, .52f), kDark); box(m, Vec3(0, .43f, -.12f), Vec3(.44f, .13f, .30f), kDark * 1.4f);
      box(m, Vec3(0, .96f, -.16f), Vec3(.30f, .06f, .26f), kRed); box(m, Vec3(0, 1.35f, -.44f), Vec3(.30f, .34f, .035f), kRed);
      for (float x : { -.33f, .33f }) { beam(m, Vec3(x, .56f, .08f), Vec3(x, 1.24f, .08f), .025f, kGold); beam(m, Vec3(x, .56f, -.42f), Vec3(x, 1.7f, -.44f), .025f, kGold); beam(m, Vec3(x, 1.24f, -.42f), Vec3(x, 1.24f, .12f), .032f, kDark * 1.6f); }
      for (float x : { -.13f, .13f }) { beam(m, Vec3(x, .30f, .47f), Vec3(x, .56f, .47f), .018f, kGold); block(m, Vec3(x, .58f, .49f), Vec3(.042f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .13f), kGold); }
      for (int i = 0; i < 5; ++i) lathe(m, Vec3(.26f + .10f * (float)(i % 2), .30f, .22f + .07f * (float)i), { { .035f, 0 }, { .035f, .025f }, { 0, .026f } }, i % 2 ? kDark : kRed, 8);
      box(m, Vec3(0, 1.80f, -.44f), Vec3(.36f, .10f, .012f), kBlack); words(m, Vec3(0, 1.75f, -.425f), .11f, "SHINE 8", kGold, .66f); }
    { SimpleMeshData& m = slot(all, SceneThing::NewsStack, 60).of(NySkin::Plaster);
      box(m, Vec3(0, .17f, 0), Vec3(.42f, .17f, .26f), kBlue);
      for (int i = 0; i < 3; ++i) { const float x = -.27f + .27f * (float)i, h = .07f + .05f * (float)((i * 2) % 3); box(m, Vec3(x, .34f + h, 0), Vec3(.12f, h, .17f), kWhite * .9f); box(m, Vec3(x, .342f + 2 * h, -.05f), Vec3(.10f, .002f, .05f), kBlack * 2.0f); box(m, Vec3(x, .342f + 2 * h, .08f), Vec3(.10f, .002f, .012f), i == 1 ? kRed : kBlack); }
      box(m, Vec3(0, .20f, .264f), Vec3(.38f, .13f, .004f), kWhite); words(m, Vec3(0, .22f, .270f), .10f, "EVENING BELL", kBlack, .7f); words(m, Vec3(0, .10f, .270f), .07f, "MAYOR SAYS NO", kRed, .7f); }
    bookTable(slot(all, SceneThing::BookTable, 75));
    flowerStand(slot(all, SceneThing::FlowerStand, 75));
    glassesRack(slot(all, SceneThing::GlassesRack, 65));
    scarfRail(slot(all, SceneThing::ScarfRail, 75));
    { SimpleMeshData& m = slot(all, SceneThing::UmbrellaBin, 60).of(NySkin::Plaster);
      lathe(m, Vec3(), { { .17f, 0 }, { .21f, .52f }, { .215f, .53f }, { .18f, .50f }, { 0, .48f } }, kDull, 12);
      for (int i = 0; i < 11; ++i) { const float a = 2.4f * (float)i, r = .05f + .012f * (float)i; const Vec3 b(r * std::sin(a), .30f, r * std::cos(a)), t = b * 1.7f + Vec3(0, .62f, 0); rod(m, b, t, .032f, .022f, kBloom[i % 6] * .7f, 6); rod(m, t, t + Vec3(0, .10f, 0), .011f, .014f, kDark, 5); }
      box(m, Vec3(0, .30f, .205f), Vec3(.13f, .09f, .004f), kWhite); words(m, Vec3(0, .27f, .212f), .08f, "5 EACH", kRed, .24f); }
    { NyPart& p = slot(all, SceneThing::Telescope, 60);
      SimpleMeshData& m = p.of(NySkin::Plaster);
      const Vec3 pin(0, 1.18f, 0), d = normalize(Vec3(0, .80f, .75f));
      for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3 + .5f; rod(m, Vec3(.46f * std::sin(a), 0, .46f * std::cos(a)), pin, .02f, .028f, kWood, 6); }
      rod(m, pin - d * .55f, pin + d * .75f, .075f, .075f, kWhite, 14); rod(m, pin + d * .75f, pin + d * .88f, .09f, .09f, kBlack, 14);
      rod(m, pin - d * .55f, pin - d * .66f, .03f, .03f, kBlack, 8); beam(m, pin - d * .62f, pin - d * .62f + Vec3(0, .09f, -.05f), .016f, kBlack);
      rod(m, pin + Vec3(.10f, .05f, 0) - d * .35f, pin + Vec3(.10f, .05f, 0) - d * .05f, .015f, .02f, kBlack, 6); }
    { NyPart& p = slot(all, SceneThing::MoonBoard, 50);
      SimpleMeshData& m = p.of(NySkin::Plaster);
      block(m, Vec3(0, .45f, .02f), Vec3(.30f, 0, 0), Vec3(0, .44f, -.10f), Vec3(0, .003f, .012f), kBlack);
      ball(p.glow, Vec3(0, .66f, -.01f), Vec3(.11f, .11f, .015f), Vec3(.95f, .90f, .66f), 6, 12);
      words(m, Vec3(0, .37f, .058f), .10f, "SEE THE", kWhite, .5f); words(m, Vec3(0, .24f, .087f), .10f, "MOON", kGold, .5f); words(m, Vec3(0, .11f, .117f), .09f, "1 DOLLAR", kWhite, .5f); }
    { NyPart& p = slot(all, SceneThing::TreeRow, 90);
      SimpleMeshData& m = p.of(NySkin::Plaster);
      for (float x : { -1.8f, 0.0f, 1.8f }) { beam(m, Vec3(x, 0, .06f), Vec3(x, 1.5f, .06f), .03f, kWood); beam(m, Vec3(x, 0, .55f), Vec3(x, 1.3f, .08f), .022f, kWood); }
      beam(m, Vec3(-1.85f, 1.45f, .06f), Vec3(1.85f, 1.45f, .06f), .03f, kWood);
      for (int i = 0; i < 6; ++i) fir(m, Vec3(-1.5f + .6f * (float)i, 0, .62f + .1f * (float)(i % 2)), Vec3(.02f * (float)(i % 3 - 1), 1, -.24f), 1.75f + .16f * (float)((i * 5) % 4), .38f, 7u + (uint32_t)i);
      for (int i = 0; i < 15; ++i) { const float x = -1.8f + .257f * (float)i; ball(p.glow, Vec3(x, 2.02f - .10f * std::fabs(std::sin(x * 1.745f)), .10f), Vec3(.022f, .030f, .022f), i % 3 == 0 ? Vec3(1, .3f, .15f) : i % 3 == 1 ? Vec3(1, .8f, .35f) : Vec3(.35f, 1, .45f), 3, 6); }
      for (float x : { -1.8f, 1.8f }) beam(m, Vec3(x, 1.5f, .08f), Vec3(x, 2.05f, .10f), .015f, kWood);
      box(m, Vec3(1.35f, .30f, .92f), Vec3(.28f, .18f, .01f), kWhite); words(m, Vec3(1.35f, .25f, .934f), .12f, "FIRS 45", kGreen, .5f); beam(m, Vec3(1.35f, 0, .90f), Vec3(1.35f, .3f, .905f), .012f, kWood); }
    { SimpleMeshData& m = slot(all, SceneThing::NetTree, 70).of(NySkin::Plaster);
      rod(m, Vec3(0, 0, -1.05f), Vec3(0, 0, -.8f), .035f, .035f, kDark, 6);
      for (int i = 0; i < 6; ++i) { const float z = -.85f + .32f * (float)i, r = .19f - .024f * (float)i; rod(m, Vec3(0, 0, z), Vec3(0, 0, z + .36f), r, std::max(r - .05f, .02f), kLeaf * (i % 2 ? 1.2f : .85f), 9); }
      for (int i = 0; i < 8; ++i) { const float z = -.78f + .2f * (float)i, r = .20f - .019f * (float)i, a = 1.1f * (float)i; beam(m, Vec3(r * std::sin(a), r * std::cos(a), z), Vec3(r * std::sin(a + 1.6f), r * std::cos(a + 1.6f), z + .10f), .005f, kWhite); } }
    { NyPart& p = slot(all, SceneThing::PalmTable, 60);
      SimpleMeshData& m = p.of(NySkin::Plaster);
      const int n = 12;
      for (int i = 0; i < n; ++i) { const float a = TWO_PI * (float)i / n, b = TWO_PI * (float)(i + 1) / n, r0 = i % 2 ? .42f : .37f, r1 = i % 2 ? .37f : .42f; const Vec3 u(std::sin(a), 0, std::cos(a)), v(std::sin(b), 0, std::cos(b)); facing(m, u + v, u * .36f + Vec3(0, .72f, 0), v * .36f + Vec3(0, .72f, 0), v * r1 + Vec3(0, .08f, 0), u * r0 + Vec3(0, .08f, 0), i % 2 ? Vec3(.24f, .07f, .26f) : Vec3(.30f, .09f, .32f)); }
      lathe(m, Vec3(0, .715f, 0), { { .362f, 0 }, { 0, .006f } }, Vec3(.32f, .10f, .34f), 12);
      rod(m, Vec3(.20f, .72f, -.12f), Vec3(.20f, .82f, -.12f), .02f, .018f, kCream, 7); ball(p.glow, Vec3(.20f, .845f, -.12f), Vec3(.012f, .025f, .012f), Vec3(1.0f, .62f, .20f), 4, 6);
      for (int i = 0; i < 5; ++i) block(m, Vec3(-.16f + .065f * (float)i, .727f, -.02f + .02f * (float)(i % 2)), Vec3(.026f, 0, .004f), Vec3(0, .003f, 0), Vec3(-.005f, 0, .042f), i == 2 ? kGold : kCream); }
    { SimpleMeshData& m = slot(all, SceneThing::FoldChair, 60).of(NySkin::Plaster);
      block(m, Vec3(0, .45f, 0), Vec3(.21f, 0, 0), Vec3(0, .014f, 0), Vec3(0, 0, .20f), kBlue); block(m, Vec3(0, .74f, -.235f), Vec3(.20f, 0, 0), Vec3(0, .10f, -.02f), Vec3(0, .002f, .010f), kBlue);
      for (float x : { -.21f, .21f }) { beam(m, Vec3(x, 0, .22f), Vec3(x, .84f, -.26f), .012f, kSteel); beam(m, Vec3(x, 0, -.22f), Vec3(x, .45f, .16f), .012f, kSteel); } }
    { SimpleMeshData& m = slot(all, SceneThing::Stool, 50).of(NySkin::Plaster); lathe(m, Vec3(0, .43f, 0), { { .16f, 0 }, { .17f, .02f }, { .16f, .035f }, { 0, .036f } }, kWood, 12); for (int i = 0; i < 4; ++i) { const float a = HALF_PI * (float)i + .78f; rod(m, Vec3(.19f * std::sin(a), 0, .19f * std::cos(a)), Vec3(.12f * std::sin(a), .43f, .12f * std::cos(a)), .015f, .015f, kDark * 1.6f, 5); } }
    { SimpleMeshData& m = slot(all, SceneThing::Crate, 60).of(NySkin::Plaster); const Vec3 c(.10f, .20f, .46f); for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) { block(m, Vec3(s * .165f, .06f + .11f * (float)i, 0), Vec3(.008f, 0, 0), Vec3(0, .038f, 0), Vec3(0, 0, .165f), c); block(m, Vec3(0, .06f + .11f * (float)i, s * .165f), Vec3(.165f, 0, 0), Vec3(0, .038f, 0), Vec3(0, 0, .008f), c); } box(m, Vec3(0, .33f, 0), Vec3(.17f, .008f, .17f), c * .85f); }
    { SimpleMeshData& m = slot(all, SceneThing::Bouquet, 45).of(NySkin::Plaster);
      lathe(m, Vec3(), { { .018f, -.16f }, { .025f, 0 }, { .10f, .20f }, { .09f, .20f } }, kWhite, 9); uint32_t r = 8;
      for (int i = 0; i < 14; ++i) { const float a = pick(r, 0, TWO_PI), d = .085f * std::sqrt(rnd(r)); ball(m, Vec3(d * std::sin(a), .21f + pick(r, 0, .05f), d * std::cos(a)), Vec3(.030f, .026f, .030f), kBloom[i % 3 ? 0 : 3] * pick(r, .8f, 1.2f), 3, 6); } }
    { SimpleMeshData& m = slot(all, SceneThing::FoldedPaper, 35).of(NySkin::Plaster); block(m, Vec3(0, .08f, .010f), Vec3(.095f, 0, 0), Vec3(0, .15f, 0), Vec3(0, 0, .009f), kWhite); box(m, Vec3(0, .16f, .021f), Vec3(.08f, .025f, .001f), kBlack); box(m, Vec3(-.03f, .07f, .021f), Vec3(.05f, .05f, .001f), kDull * 2.0f); }
    { SimpleMeshData& m = slot(all, SceneThing::Glasses, 15).of(NySkin::Plaster); for (float s : { -.032f, .032f }) box(m, Vec3(s, 0, 0), Vec3(.026f, .018f, .003f), kBlack); box(m, Vec3(0, .014f, 0), Vec3(.064f, .004f, .004f), kRed); for (float s : { -.062f, .062f }) box(m, Vec3(s, .010f, -.055f), Vec3(.003f, .004f, .055f), kRed); }
    { SimpleMeshData& m = slot(all, SceneThing::Easel, 60).of(NySkin::Plaster);
      for (float x : { -.32f, .32f }) beam(m, Vec3(x, 0, .22f), Vec3(x * .3f, 1.75f, -.08f), .015f, kWood); beam(m, Vec3(0, 0, -.42f), Vec3(0, 1.6f, -.06f), .015f, kWood);
      block(m, Vec3(0, 1.20f, .045f), Vec3(.29f, 0, 0), Vec3(0, .37f, -.064f), Vec3(0, .002f, .010f), kCard); beam(m, Vec3(-.31f, .82f, .115f), Vec3(.31f, .82f, .115f), .02f, kWood); }
    { SimpleMeshData& m = slot(all, SceneThing::EaselFace, 25).of(NySkin::Plaster);       // a face in charcoal, drawn on a unit square
      auto stroke = [&](float x0, float y0, float x1, float y1, float w) { beam(m, Vec3(x0, y0, .002f), Vec3(x1, y1, .002f), w, kBlack * 1.5f); };
      for (int i = 0; i < 14; ++i) { const float a = TWO_PI * (float)i / 14, b = TWO_PI * (float)(i + 1) / 14; stroke(.13f * std::sin(a), .02f + .175f * std::cos(a), .13f * std::sin(b), .02f + .175f * std::cos(b), .0035f); }
      for (float s : { -1.0f, 1.0f }) { stroke(s * .035f, .05f, s * .085f, .055f, .004f); stroke(s * .03f, .085f, s * .09f, .095f, .003f); stroke(s * .05f, -.15f, s * .17f, -.24f, .004f); }
      stroke(.0f, .05f, .012f, -.02f, .003f); stroke(-.04f, -.075f, .04f, -.07f, .004f); for (int i = 0; i < 9; ++i) stroke(-.12f + .03f * (float)i, .15f, -.15f + .035f * (float)i, .215f, .005f); }
    { SimpleMeshData& m = slot(all, SceneThing::Clipboard, 30).of(NySkin::Plaster); block(m, Vec3(0, .05f, .012f), Vec3(.11f, 0, 0), Vec3(0, .15f, 0), Vec3(0, 0, .004f), kWood); box(m, Vec3(0, .045f, .019f), Vec3(.098f, .135f, .002f), kWhite); box(m, Vec3(0, .185f, .022f), Vec3(.04f, .015f, .006f), kSteel); for (int i = 0; i < 6; ++i) box(m, Vec3(-.01f, .13f - .035f * (float)i, .022f), Vec3(.075f, .002f, .001f), kBlue); }
    { SimpleMeshData& m = slot(all, SceneThing::PetitionStand, 55).of(NySkin::Plaster); box(m, Vec3(0, .73f, 0), Vec3(.45f, .014f, .28f), kGreen); legs(m, .38f, .22f, .72f, kDull);
      cloth(m, Vec3(-.45f, .745f, .285f), Vec3(.45f, .745f, .285f), Vec3(.45f, .30f, .30f), Vec3(-.45f, .30f, .30f), kGreen); words(m, Vec3(0, .55f, .302f), .10f, "KEEP OUR", kWhite, .8f); words(m, Vec3(0, .39f, .302f), .10f, "LIBRARY OPEN", kGold, .8f);
      for (int i = 0; i < 3; ++i) box(m, Vec3(-.28f + .27f * (float)i, .75f + .012f * (float)i, .02f), Vec3(.10f, .012f + .012f * (float)i, .14f), kWhite); for (int i = 0; i < 4; ++i) rod(m, Vec3(.34f, .75f, -.12f + .03f * (float)i), Vec3(.36f, .755f, .02f + .03f * (float)i), .005f, .005f, i % 2 ? kBlue : kRed, 4); }
    { SimpleMeshData& m = slot(all, SceneThing::PreachBox, 60).of(NySkin::Plaster); for (int i = 0; i < 3; ++i) for (float s : { -1.0f, 1.0f }) { box(m, Vec3(0, .05f + .105f * (float)i, s * .20f), Vec3(.27f, .044f, .010f), kWood * (i % 2 ? .9f : 1.05f)); box(m, Vec3(s * .26f, .05f + .105f * (float)i, 0), Vec3(.010f, .044f, .20f), kWood); } box(m, Vec3(0, .325f, 0), Vec3(.28f, .013f, .215f), kWood); words(m, Vec3(0, .125f, .212f), .07f, "ORANGES", kRed, .48f); }
    { SimpleMeshData& m = slot(all, SceneThing::PreachSign, 75).of(NySkin::Plaster); beam(m, Vec3(0, 0, 0), Vec3(0, 1.9f, 0), .018f, kWood); beam(m, Vec3(-.25f, .02f, 0), Vec3(.25f, .02f, 0), .025f, kDark); beam(m, Vec3(0, .02f, -.25f), Vec3(0, .02f, .25f), .025f, kDark); box(m, Vec3(0, 1.55f, .022f), Vec3(.42f, .33f, .008f), kWhite);
      words(m, Vec3(0, 1.70f, .032f), .11f, "THE HOUR", kRed, .76f); words(m, Vec3(0, 1.52f, .032f), .11f, "IS LATE", kBlack, .76f); words(m, Vec3(0, 1.34f, .032f), .09f, "BE KIND", kBlue, .76f); }
    { NyPart& p = slot(all, SceneThing::Kettle, 60);
      SimpleMeshData& m = p.of(NySkin::Plaster); for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3; rod(m, Vec3(.40f * std::sin(a), 0, .40f * std::cos(a)), Vec3(.02f * std::sin(a), 1.60f, .02f * std::cos(a)), .015f, .012f, kRed, 6); }
      rod(m, Vec3(0, 1.60f, 0), Vec3(0, 1.05f, 0), .005f, .005f, kDull, 4); lathe(m, Vec3(0, .72f, 0), { { .09f, 0 }, { .17f, .07f }, { .18f, .20f }, { .15f, .27f }, { .165f, .29f }, { .10f, .31f }, { 0, .33f } }, kRed, 14);
      box(m, Vec3(0, 1.72f, 0), Vec3(.26f, .13f, .008f), kWhite); words(m, Vec3(0, 1.74f, .010f), .075f, "FOR A WARM", kRed, .48f); words(m, Vec3(0, 1.63f, .010f), .075f, "WINTER", kRed, .48f); }
    { SimpleMeshData& m = slot(all, SceneThing::HandBell, 30).of(NySkin::Plaster); rod(m, Vec3(0, -.05f, 0), Vec3(0, .06f, 0), .014f, .012f, kDark, 6); lathe(m, Vec3(0, -.14f, 0), { { .055f, 0 }, { .045f, .03f }, { .030f, .07f }, { .012f, .09f }, { 0, .09f } }, kGold, 10); }
    { SimpleMeshData& m = slot(all, SceneThing::SongBook, 30).of(NySkin::Plaster); for (float s : { -1.0f, 1.0f }) { block(m, Vec3(s * .07f, .05f, .03f), Vec3(.07f, 0, s * .015f), Vec3(0, .10f, 0), Vec3(s * -.0008f, 0, .004f), kRed); block(m, Vec3(s * .066f, .05f, .036f), Vec3(.062f, 0, s * .013f), Vec3(0, .092f, 0), Vec3(s * -.0008f, 0, .004f), kWhite); } }
    { SimpleMeshData& m = slot(all, SceneThing::Suitcase, 60).of(NySkin::Plaster); box(m, Vec3(0, .36f, 0), Vec3(.21f, .30f, .12f), Vec3(.10f, .20f, .26f)); for (float x : { -.12f, -.04f, .04f, .12f }) box(m, Vec3(x, .36f, .122f), Vec3(.010f, .28f, .004f), Vec3(.07f, .14f, .19f)); for (float x : { -.09f, .09f }) beam(m, Vec3(x, .66f, -.09f), Vec3(x, 1.0f, -.09f), .008f, kSteel); beam(m, Vec3(-.10f, 1.0f, -.09f), Vec3(.10f, 1.0f, -.09f), .013f, kBlack); for (float x : { -.16f, .16f }) wheel(m, Vec3(x, .035f, -.08f), .035f, .025f, kBlack, kDull, 1); box(m, Vec3(.05f, .55f, .125f), Vec3(.04f, .025f, .003f), kGold); }
    { SimpleMeshData& m = slot(all, SceneThing::LuggageCart, 70).of(NySkin::Plaster); box(m, Vec3(0, .20f, 0), Vec3(.52f, .025f, .30f), kRed); for (float x : { -.42f, .42f }) for (float z : { -.22f, .22f }) wheel(m, Vec3(x, .09f, z), .09f, .035f, kBlack, kGold, 3);
      for (float z : { -.28f, .28f }) { for (float x : { -.50f, .50f }) beam(m, Vec3(x, .22f, z), Vec3(x, 1.45f, z), .015f, kGold); for (int i = 0; i < 6; ++i) { const float a = PI * (float)i / 6, b = PI * (float)(i + 1) / 6; beam(m, Vec3(-.5f * std::cos(a), 1.45f + .30f * std::sin(a), z), Vec3(-.5f * std::cos(b), 1.45f + .30f * std::sin(b), z), .015f, kGold); } } beam(m, Vec3(0, 1.75f, -.28f), Vec3(0, 1.75f, .28f), .015f, kGold);
      box(m, Vec3(-.20f, .40f, 0), Vec3(.24f, .17f, .20f), kDark); box(m, Vec3(.26f, .36f, .02f), Vec3(.17f, .13f, .18f), kBlue); box(m, Vec3(-.10f, .68f, .02f), Vec3(.28f, .10f, .17f), Vec3(.34f, .16f, .10f)); lathe(m, Vec3(.28f, .49f, 0), { { .15f, 0 }, { .15f, .17f }, { 0, .18f } }, kCream, 12); }
    { SimpleMeshData& m = slot(all, SceneThing::RopePost, 60).of(NySkin::Plaster); lathe(m, Vec3(), { { .15f, 0 }, { .14f, .03f }, { .03f, .05f }, { .022f, .08f }, { .022f, .90f }, { .04f, .92f }, { .045f, .97f }, { .02f, 1.0f }, { 0, 1.0f } }, kGold, 10); }
    { SimpleMeshData& m = slot(all, SceneThing::VelvetRope, 60).of(NySkin::Plaster); for (int i = 0; i < 8; ++i) { const float a = (float)i / 8, b = (float)(i + 1) / 8; auto y = [](float t) { return -.18f * 4 * t * (1 - t); }; rod(m, Vec3(0, y(a), a), Vec3(0, y(b), b), .022f, .022f, Vec3(.42f, .02f, .05f), 6); } }
    { NyPart& p = slot(all, SceneThing::ClubSign, 110); SimpleMeshData& m = p.of(NySkin::Plaster); box(m, Vec3(0, 0, .05f), Vec3(1.1f, .32f, .05f), kBlack);
      nykit::text(p.glow, Vec3(0, -.11f, .108f), Vec3(0, 0, 1), .235f, "BLUE HOUR", Vec3(.25f, .55f, 1.0f)); for (float s : { -1.0f, 1.0f }) box(p.glow, Vec3(0, s * .27f, .108f), Vec3(1.02f, .012f, .006f), Vec3(1.0f, .22f, .55f)); }
    { SimpleMeshData& m = slot(all, SceneThing::TownMap, 40).of(NySkin::Plaster); for (int i = 0; i < 4; ++i) { const float x0 = -.30f + .15f * (float)i, z0 = i % 2 ? .02f : 0.0f, z1 = i % 2 ? 0.0f : .02f; cloth(m, Vec3(x0, -.20f, z0), Vec3(x0 + .15f, -.20f, z1), Vec3(x0 + .15f, .20f, z1), Vec3(x0, .20f, z0), i == 3 ? Vec3(.32f, .48f, .56f) : kCream); }
      for (int i = 0; i < 5; ++i) box(m, Vec3(-.08f, -.16f + .08f * (float)i, -.004f), Vec3(.20f, .003f, .001f), kOrange); box(m, Vec3(-.10f, .03f, -.005f), Vec3(.05f, .06f, .001f), kGreen * 2.0f); }
    { SimpleMeshData& m = slot(all, SceneThing::CoinHat, 40).of(NySkin::Plaster); lathe(m, Vec3(), { { .17f, .115f }, { .165f, .125f }, { .10f, .12f }, { .10f, .125f }, { .09f, .02f }, { 0, .02f } }, kDull, 12); lathe(m, Vec3(), { { .07f, 0 }, { .10f, .03f }, { .105f, .12f } }, kDull * .8f, 12); uint32_t r = 4; for (int i = 0; i < 9; ++i) lathe(m, Vec3(pick(r, -.05f, .05f), .021f + .003f * (float)i, pick(r, -.05f, .05f)), { { .012f, 0 }, { .012f, .002f }, { 0, .0021f } }, i % 3 ? kGold : kSteel * 1.5f, 7); block(m, Vec3(.02f, .055f, .01f), Vec3(.04f, .01f, 0), Vec3(-.0003f, .0012f, 0), Vec3(0, 0, .018f), kGreen * 1.6f); }
    { NyPart& p = slot(all, SceneThing::Radio, 45); SimpleMeshData& m = p.of(NySkin::Plaster); box(m, Vec3(0, .13f, 0), Vec3(.20f, .11f, .06f), kRed); for (float x : { -.12f, .12f }) lathe(m, Vec3(x, .12f, .058f), { { .055f, 0 }, { .05f, .004f }, { 0, .004f } }, kBlack, 10); box(p.glow, Vec3(0, .20f, .062f), Vec3(.09f, .012f, .002f), Vec3(1.0f, .7f, .3f)); beam(m, Vec3(.15f, .24f, -.03f), Vec3(.32f, .52f, -.05f), .003f, kSteel); }
}
} // namespace nyscene
} // namespace pm
