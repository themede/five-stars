// Tools and the marks of work: the drill and what it broke, a cradle on its cables, buckets,
// posters, a shutter, rubbish in bags, a door that stands open.
#include "NyScenesThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyscene {
namespace {
// A sheet of 0.6 by 0.9 with a picture made of a few flat shapes.
void poster(NyPart& p, const Vec3& ground, const Vec3& ink, int look, const char* a, const char* b) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(m, Vec3(0, 0, .004f), Vec3(.30f, .45f, .003f), kWhite);
    box(m, Vec3(0, 0, .008f), Vec3(.28f, .43f, .002f), ground);
    auto disc = [&](float x, float y, float r, const Vec3& c, float z) { const int n = 14; for (int i = 0; i < n; ++i) { const float u = TWO_PI * (float)i / n, v = TWO_PI * (float)(i + 1) / n; tri(m, Vec3(0, 0, 1), Vec3(x, y, z), Vec3(x + r * std::cos(u), y + r * std::sin(u), z), Vec3(x + r * std::cos(v), y + r * std::sin(v), z), c); } };
    if (look == 0) { disc(0, .08f, .17f, ink, .012f); disc(.06f, .11f, .14f, ground, .014f); for (int i = 0; i < 5; ++i) disc(-.20f + .1f * (float)i, .33f - .03f * (float)(i % 2), .012f, ink, .012f); }
    else if (look == 1) { for (int i = 0; i < 5; ++i) box(m, Vec3(-.18f + .09f * (float)i, -.02f + .03f * (float)(i % 3), .012f), Vec3(.03f, .12f + .03f * (float)(i % 3), .002f), i % 2 ? ink : kWhite); }
    else { disc(0, .06f, .10f, ink, .012f); for (int i = 0; i < 12; ++i) { const float u = TWO_PI * (float)i / 12; tri(m, Vec3(0, 0, 1), Vec3(.12f * std::cos(u - .1f), .06f + .12f * std::sin(u - .1f), .012f), Vec3(.24f * std::cos(u), .06f + .24f * std::sin(u), .012f), Vec3(.12f * std::cos(u + .1f), .06f + .12f * std::sin(u + .1f), .012f), kGold); } }
    words(m, Vec3(0, -.28f, .012f), .10f, a, ink, .50f);
    words(m, Vec3(0, -.39f, .012f), .06f, b, kWhite, .50f);
}
void bag(SimpleMeshData& m, const Vec3& c, float r, float lean, const Vec3& col) {
    lathe(m, c, { { r * .75f, 0 }, { r, r * .5f }, { r * .92f, r * 1.1f }, { r * .45f, r * 1.75f }, { r * .10f, r * 2.0f }, { r * .22f, r * 2.3f }, { 0, r * 2.2f } }, col, 9);
    for (int i = 0; i < 3; ++i) { const float a = 2.1f * (float)i + lean; ball(m, c + Vec3(r * .75f * std::sin(a), r * (.5f + .3f * (float)i), r * .75f * std::cos(a)), Vec3(r * .38f, r * .30f, r * .38f), col * 1.4f, 4, 6); }
}
}

void buildWorks(std::vector<NyModel>& all) {
    { SimpleMeshData& m = slot(all, SceneThing::BrokenSlab, 60).of(NySkin::Plaster);
      const Vec3 earth(.14f, .10f, .07f), slab(.40f, .39f, .37f);
      uint32_t r = 77;
      std::vector<Vec3> v;
      for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9; v.push_back(Vec3(1.0f * std::sin(a) * pick(r, .8f, 1.05f), 0, -.62f * std::cos(a) * pick(r, .8f, 1.05f))); }
      for (int i = 0; i < 9; ++i) tri(m, kUp, Vec3(0, .012f, 0), v[(size_t)i] + Vec3(0, .012f, 0), v[(size_t)((i + 1) % 9)] + Vec3(0, .012f, 0), earth);
      for (int i = 0; i < 24; ++i) { const float a = pick(r, 0, TWO_PI), d = std::sqrt(rnd(r)); const Vec3 c(.85f * d * std::sin(a), pick(r, .02f, .07f), .5f * d * std::cos(a)); const float s = pick(r, .04f, .15f), y = pick(r, 0, 3), t = pick(r, -.3f, .3f);
          const Vec3 x(std::cos(y), t, std::sin(y)), z(-std::sin(y), 0, std::cos(y)); const Vec3 xn = normalize(x); block(m, c, xn * s, cross(z, xn) * .03f, z * (s * .7f), slab * pick(r, .8f, 1.2f)); }
      ball(m, Vec3(.72f, .02f, -.30f), Vec3(.28f, .20f, .22f), earth * 1.3f, 4, 8); }
    { NyPart& p = slot(all, SceneThing::Compressor, 90); SimpleMeshData& m = p.of(NySkin::Plaster);
      box(m, Vec3(0, .72f, 0), Vec3(.72f, .34f, .42f), kGold); box(m, Vec3(0, 1.08f, 0), Vec3(.68f, .03f, .38f), kDull); box(m, Vec3(0, .35f, 0), Vec3(.76f, .04f, .36f), kBlack);
      for (float z : { -.45f, .45f }) wheel(m, Vec3(.12f, .25f, z), .25f, .12f, kBlack, kGold, 4); beam(m, Vec3(-.7f, .33f, 0), Vec3(-1.15f, .30f, 0), .03f, kDull); beam(m, Vec3(-1.05f, 0, 0), Vec3(-1.05f, .32f, 0), .025f, kDull);
      for (float z : { -1.0f, 1.0f }) { for (int i = 0; i < 6; ++i) box(m, Vec3(-.42f, .55f + .06f * (float)i, z * .423f), Vec3(.20f, .012f, .004f), kBlack); words(m, Vec3(.28f, .68f, z * .424f), .13f, "AIR 7", kBlack, .6f, Vec3(0, 0, z)); }
      rod(m, Vec3(.50f, 1.1f, .2f), Vec3(.50f, 1.32f, .2f), .025f, .025f, kDull, 6); ball(p.glow, Vec3(-.5f, 1.14f, 0), Vec3(.05f, .06f, .05f), Vec3(1.0f, .5f, .08f), 4, 7); }
    { SimpleMeshData& m = slot(all, SceneThing::Hammer, 45).of(NySkin::Plaster);
      beam(m, Vec3(-.27f, 0, 0), Vec3(.27f, 0, 0), .017f, kBlack); rod(m, Vec3(0, .04f, 0), Vec3(0, -.40f, 0), .055f, .065f, kGold, 8); rod(m, Vec3(0, -.40f, 0), Vec3(0, -.56f, 0), .045f, .035f, kDull, 8); rod(m, Vec3(0, -.56f, 0), Vec3(0, -1.0f, 0), .017f, .008f, kSteel, 6); }
    { SimpleMeshData& m = slot(all, SceneThing::Shovel, 45).of(NySkin::Plaster);            // y up the shaft, the blade below
      rod(m, Vec3(0, .55f, 0), Vec3(0, -.60f, 0), .016f, .016f, kWood, 6); beam(m, Vec3(-.06f, .56f, 0), Vec3(.06f, .56f, 0), .014f, kDark); block(m, Vec3(0, -.76f, .01f), Vec3(.12f, 0, 0), Vec3(0, .16f, 0), Vec3(0, 0, .006f), kDull * 1.4f); }
    { SimpleMeshData& m = slot(all, SceneThing::StopSign, 80).of(NySkin::Plaster);          // on a pole: the fist is 1.1 over the ground
      rod(m, Vec3(0, -1.08f, 0), Vec3(0, .62f, 0), .015f, .015f, kWhite, 6); const Vec3 c(0, .88f, 0); const int n = 8;
      for (float s : { -1.0f, 1.0f }) { for (int i = 0; i < n; ++i) { const float a = TWO_PI * ((float)i + .5f) / n, b = TWO_PI * ((float)i + 1.5f) / n; tri(m, Vec3(0, 0, s), c + Vec3(0, 0, s * .008f), c + Vec3(.27f * std::cos(a), .27f * std::sin(a), s * .008f), c + Vec3(.27f * std::cos(b), .27f * std::sin(b), s * .008f), s > 0 ? kRed : kOrange); } words(m, c + Vec3(0, -.06f, s * .012f), .13f, s > 0 ? "STOP" : "SLOW", s > 0 ? kWhite : kBlack, .44f, Vec3(0, 0, s)); } }
    { SimpleMeshData& m = slot(all, SceneThing::Cone, 70).of(NySkin::Plaster); box(m, Vec3(0, .02f, 0), Vec3(.17f, .02f, .17f), kBlack); lathe(m, Vec3(), { { .13f, .04f }, { .095f, .26f } }, kOrange, 9); lathe(m, Vec3(), { { .095f, .26f }, { .068f, .42f } }, kWhite, 9); lathe(m, Vec3(), { { .068f, .42f }, { .030f, .64f }, { 0, .641f } }, kOrange, 9); }
    { SimpleMeshData& m = slot(all, SceneThing::Rail, 80).of(NySkin::Plaster); for (float x : { -.55f, .55f }) { beam(m, Vec3(x, 0, -.25f), Vec3(x, .95f, 0), .018f, kDull); beam(m, Vec3(x, 0, .25f), Vec3(x, .95f, 0), .018f, kDull); } for (float y : { .45f, .88f }) { block(m, Vec3(0, y, 0), Vec3(.64f, 0, 0), Vec3(0, .075f, 0), Vec3(0, 0, .012f), kWhite); for (int i = 0; i < 4; ++i) for (float s : { -1.0f, 1.0f }) { const float x = -.58f + .32f * (float)i; facing(m, Vec3(0, 0, s), Vec3(x, y - .073f, s * .015f), Vec3(x + .13f, y - .073f, s * .015f), Vec3(x + .21f, y + .073f, s * .015f), Vec3(x + .08f, y + .073f, s * .015f), kOrange); } } }
    { SimpleMeshData& m = slot(all, SceneThing::ToolBag, 35).of(NySkin::Plaster); box(m, Vec3(0, .14f, 0), Vec3(.24f, .14f, .12f), kDark * 1.6f); beam(m, Vec3(-.18f, .28f, 0), Vec3(0, .42f, 0), .012f, kDark); beam(m, Vec3(.18f, .28f, 0), Vec3(0, .42f, 0), .012f, kDark); rod(m, Vec3(-.10f, .24f, .03f), Vec3(-.17f, .46f, .05f), .012f, .012f, kRed, 5); rod(m, Vec3(.06f, .24f, -.03f), Vec3(.12f, .42f, -.04f), .010f, .010f, kGold, 5); }
    { SimpleMeshData& m = slot(all, SceneThing::Cradle, 170).of(NySkin::Plaster);
      box(m, Vec3(0, .03f, 0), Vec3(1.5f, .03f, .36f), kSteel); facing(m, Vec3(0, -1, 0), Vec3(-1.5f, 0, -.36f), Vec3(1.5f, 0, -.36f), Vec3(1.5f, 0, .36f), Vec3(-1.5f, 0, .36f), kDull);
      for (float z : { -.36f, .36f }) { for (int i = 0; i < 5; ++i) beam(m, Vec3(-1.5f + .75f * (float)i, .06f, z), Vec3(-1.5f + .75f * (float)i, 1.05f, z), .016f, kGold); for (float y : { .55f, 1.05f }) beam(m, Vec3(-1.5f, y, z), Vec3(1.5f, y, z), .018f, kGold); beam(m, Vec3(-1.5f, .12f, z), Vec3(1.5f, .12f, z), .05f, kGold); }
      for (float x : { -1.5f, 1.5f }) { beam(m, Vec3(x, 1.05f, -.36f), Vec3(x, 1.05f, .36f), .018f, kGold); beam(m, Vec3(x, .06f, 0), Vec3(x, 1.75f, 0), .025f, kDull); box(m, Vec3(x, .75f, 0), Vec3(.10f, .15f, .12f), kRed); } words(m, Vec3(0, .72f, .382f), .20f, "CLEAR VIEW", kBlue, 2.4f); }
    { SimpleMeshData& m = slot(all, SceneThing::Cable, 170).of(NySkin::Plaster); rod(m, Vec3(), Vec3(0, 0, 1), .5f, .5f, kDull, 4); }
    { SimpleMeshData& m = slot(all, SceneThing::Bucket, 45).of(NySkin::Plaster); lathe(m, Vec3(), { { .11f, 0 }, { .145f, .26f }, { .15f, .27f }, { .13f, .25f }, { 0, .235f } }, kBlue, 11); for (int i = 0; i < 6; ++i) { const float a = PI * (float)i / 6, b = PI * (float)(i + 1) / 6; beam(m, Vec3(-.145f * std::cos(a), .26f + .13f * std::sin(a), 0), Vec3(-.145f * std::cos(b), .26f + .13f * std::sin(b), 0), .004f, kSteel); } for (int i = 0; i < 7; ++i) ball(m, Vec3(.07f * std::sin(.9f * (float)i), .245f, .07f * std::cos(.9f * (float)i)), Vec3(.035f, .02f, .035f), kWhite, 3, 6); }
    { SimpleMeshData& m = slot(all, SceneThing::Squeegee, 30).of(NySkin::Plaster); rod(m, Vec3(0, -.06f, 0), Vec3(0, .10f, 0), .013f, .013f, kGold, 6); block(m, Vec3(0, .13f, .01f), Vec3(.17f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .012f), kSteel); block(m, Vec3(0, .148f, .02f), Vec3(.175f, 0, 0), Vec3(0, .010f, 0), Vec3(0, 0, .003f), kBlack); }
    { SimpleMeshData& m = slot(all, SceneThing::PoleSqueegee, 45).of(NySkin::Plaster); rod(m, Vec3(0, -.75f, 0), Vec3(0, 1.35f, 0), .014f, .012f, kSteel, 6); block(m, Vec3(0, 1.36f, .01f), Vec3(.22f, 0, 0), Vec3(0, .014f, 0), Vec3(0, 0, .015f), kDull); block(m, Vec3(0, 1.385f, .02f), Vec3(.225f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .003f), kBlack); }
    { SimpleMeshData& m = slot(all, SceneThing::TicketPad, 25).of(NySkin::Plaster); block(m, Vec3(0, .02f, .012f), Vec3(.045f, 0, 0), Vec3(0, .085f, 0), Vec3(0, 0, .010f), kBlack); box(m, Vec3(0, .02f, .024f), Vec3(.040f, .078f, .002f), kOrange); }
    poster(slot(all, SceneThing::PosterA, 50), kBlue, kGold, 0, "NIGHT RIVER", "ALL SAINTS HALL - FRIDAY");
    poster(slot(all, SceneThing::PosterB, 50), kRed, kBlack, 1, "THE TALL BAND", "ONE WEEK ONLY");
    poster(slot(all, SceneThing::PosterC, 50), kGreen, kOrange, 2, "SUN CIRCUS", "HARBOR YARD TO THE 9TH");
    { SimpleMeshData& m = slot(all, SceneThing::PasteBrush, 35).of(NySkin::Plaster); rod(m, Vec3(0, -.55f, 0), Vec3(0, .45f, 0), .012f, .012f, kWood, 6); block(m, Vec3(0, .48f, 0), Vec3(.11f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .03f), kDark); block(m, Vec3(0, .53f, 0), Vec3(.105f, 0, 0), Vec3(0, .035f, 0), Vec3(0, 0, .024f), kCream); }
    { SimpleMeshData& m = slot(all, SceneThing::Ladder, 80).of(NySkin::Plaster); for (float x : { -1.0f, 1.0f }) { beam(m, Vec3(x * .30f, 0, .45f), Vec3(x * .20f, 2.2f, 0), .022f, kGold); beam(m, Vec3(x * .30f, 0, -.50f), Vec3(x * .20f, 2.2f, -.04f), .018f, kGold); } for (int i = 0; i < 7; ++i) { const float t = (float)(i + 1) / 7.7f; box(m, Vec3(0, 2.2f * t, .45f * (1 - t)), Vec3(.30f - .10f * t, .012f, .045f), kSteel); } box(m, Vec3(0, 2.21f, -.02f), Vec3(.24f, .02f, .10f), kRed); for (float x : { -.27f, .27f }) beam(m, Vec3(x, .8f, .29f), Vec3(x, .8f, -.32f), .006f, kDull); }
    { NyPart& p = slot(all, SceneThing::Bulb, 60); lathe(p.of(NySkin::Plaster), Vec3(0, .05f, 0), { { .02f, 0 }, { .022f, .04f }, { 0, .05f } }, kGold, 7); ball(p.glow, Vec3(), Vec3(.045f, .055f, .045f), Vec3(1.0f, .82f, .50f), 5, 8); }
    { SimpleMeshData& m = slot(all, SceneThing::ShutterBox, 80).of(NySkin::Plaster); block(m, Vec3(0, .14f, .11f), Vec3(1.28f, 0, 0), Vec3(0, .15f, 0), Vec3(0, 0, .11f), kDull * 1.4f); for (float x : { -1.24f, 1.24f }) block(m, Vec3(x, -1.18f, .05f), Vec3(.035f, 0, 0), Vec3(0, 1.18f, 0), Vec3(0, 0, .05f), kDull); }
    { SimpleMeshData& m = slot(all, SceneThing::Shutter, 80).of(NySkin::Plaster); for (int i = 0; i < 12; ++i) { const float y = -(float)i / 12, y1 = -(float)(i + 1) / 12, k = i % 2 ? .055f : .070f; facing(m, Vec3(0, .1f, 1), Vec3(-1.21f, y, k), Vec3(1.21f, y, k), Vec3(1.21f, y1, k), Vec3(-1.21f, y1, k), kSteel * (i % 2 ? .72f : 1.0f)); }
      for (int i = 0; i < 5; ++i) { const float x = -.75f + .36f * (float)i; facing(m, Vec3(0, 0, 1), Vec3(x, -.35f, .074f), Vec3(x + .22f, -.30f, .074f), Vec3(x + .26f, -.62f, .074f), Vec3(x + .05f, -.66f, .074f), i % 2 ? Vec3(.10f, .34f, .52f) : Vec3(.56f, .12f, .32f)); } }
    { SimpleMeshData& m = slot(all, SceneThing::ShutterPole, 35).of(NySkin::Plaster); rod(m, Vec3(0, -.75f, 0), Vec3(0, .95f, 0), .013f, .011f, kWood, 6); beam(m, Vec3(0, .95f, 0), Vec3(0, .98f, .06f), .008f, kSteel); }
    { SimpleMeshData& m = slot(all, SceneThing::TrashBag, 70).of(NySkin::BlackBag); bag(m, Vec3(), .27f, .4f, kBlack * 1.2f); }
    { SimpleMeshData& m = slot(all, SceneThing::TrashPile, 80).of(NySkin::BlackBag); bag(m, Vec3(-.42f, 0, .02f), .28f, .4f, kBlack * 1.2f); bag(m, Vec3(.10f, 0, -.08f), .30f, 1.7f, kBlack * 1.3f); bag(m, Vec3(.56f, 0, .10f), .26f, 2.6f, Vec3(.10f, .16f, .28f)); bag(m, Vec3(-.12f, .30f, .06f), .25f, 3.4f, kBlack * 1.1f); }
    { SimpleMeshData& m = slot(all, SceneThing::Hose, 45).of(NySkin::Plaster); rod(m, Vec3(), Vec3(0, 0, 1), .5f, .5f, kGreen, 6); }
    { SimpleMeshData& m = slot(all, SceneThing::Jet, 55).of(NySkin::Plaster); rod(m, Vec3(), Vec3(0, 0, 1), .25f, .9f, Vec3(.58f, .66f, .70f), 7); }
    { SimpleMeshData& m = slot(all, SceneThing::Fence, 70).of(NySkin::Plaster); for (float y : { .10f, .95f }) beam(m, Vec3(-1.1f, y, 0), Vec3(1.1f, y, 0), .018f, kGreen); for (int i = 0; i < 12; ++i) { const float x = -1.1f + .2f * (float)i; beam(m, Vec3(x, 0, 0), Vec3(x, 1.02f, 0), .011f, kGreen); lathe(m, Vec3(x, 1.02f, 0), { { .012f, 0 }, { .022f, .02f }, { 0, .09f } }, kGreen, 6); } }
    { SimpleMeshData& m = slot(all, SceneThing::WetPaint, 40).of(NySkin::Plaster); block(m, Vec3(0, .32f, 0), Vec3(.20f, 0, 0), Vec3(0, .30f, -.07f), Vec3(0, .002f, .008f), kGold); words(m, Vec3(0, .35f, .010f), .10f, "WET", kBlack, .34f); words(m, Vec3(0, .20f, .046f), .10f, "PAINT", kBlack, .34f); beam(m, Vec3(0, 0, -.28f), Vec3(0, .60f, -.07f), .012f, kWood); }
    { SimpleMeshData& m = slot(all, SceneThing::PaintPot, 35).of(NySkin::Plaster); lathe(m, Vec3(), { { .09f, 0 }, { .09f, .19f }, { .095f, .20f }, { .08f, .19f }, { 0, .17f } }, kSteel, 11); lathe(m, Vec3(), { { .082f, .18f }, { 0, .181f } }, kGreen, 11); box(m, Vec3(.05f, .10f, .078f), Vec3(.02f, .08f, .010f), kGreen); }
    { SimpleMeshData& m = slot(all, SceneThing::PaintBrush, 25).of(NySkin::Plaster); rod(m, Vec3(0, -.06f, 0), Vec3(0, .08f, 0), .011f, .014f, kWood, 6); block(m, Vec3(0, .10f, 0), Vec3(.030f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .010f), kSteel); block(m, Vec3(0, .145f, 0), Vec3(.028f, 0, 0), Vec3(0, .028f, 0), Vec3(0, 0, .008f), kGreen); }
    { SimpleMeshData& m = slot(all, SceneThing::DoorHole, 90).of(NySkin::Plaster); box(m, Vec3(0, 1.08f, .085f), Vec3(.56f, 1.08f, .004f), Vec3(.018f, .016f, .015f)); for (float x : { -.61f, .61f }) box(m, Vec3(x, 1.12f, .09f), Vec3(.05f, 1.12f, .035f), kDark); box(m, Vec3(0, 2.21f, .09f), Vec3(.66f, .05f, .035f), kDark); facing(m, kUp, Vec3(-.56f, .012f, .06f), Vec3(.56f, .012f, .06f), Vec3(.56f, .012f, .40f), Vec3(-.56f, .012f, .40f), kDark * 1.5f); }
    { SimpleMeshData& m = slot(all, SceneThing::DoorLeaf, 90).of(NySkin::Plaster); const Vec3 c(.05f, .13f, .11f); block(m, Vec3(.53f, 1.08f, 0), Vec3(.52f, 0, 0), Vec3(0, 1.06f, 0), Vec3(0, 0, .022f), c); for (float s : { -1.0f, 1.0f }) { for (float y : { .55f, 1.55f }) box(m, Vec3(.53f, y, s * .024f), Vec3(.36f, .34f, .004f), c * 1.5f); ball(m, Vec3(.96f, 1.02f, s * .055f), Vec3(.028f, .028f, .028f), kGold, 4, 7); } }
}
} // namespace nyscene
} // namespace pm
