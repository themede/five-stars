// NyTradeThings.cpp - see NyTradeThings.h.
#include "NyTradeThings.h"
#include "NyScenesThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
using nyscene::cloth;
using nyscene::stripes;
using nyscene::wheel;
using nyscene::words;
namespace {
const Vec3 kGreen(.035f, .15f, .085f), kGold(.66f, .46f, .07f), kCream(.62f, .55f, .40f), kWhite(.68f, .67f, .63f), kBlack(.04f, .04f, .045f), kSteel(.40f, .42f, .44f),
           kIron(.09f, .095f, .10f), kWood(.42f, .28f, .15f), kPine(.55f, .40f, .22f), kRed(.52f, .06f, .045f), kBlue(.06f, .19f, .42f), kLeaf(.07f, .22f, .06f), kBrass(.54f, .38f, .12f), kChalk(.60f, .60f, .56f);
const Vec3 kCover[8] = { { .62f, .10f, .08f }, { .10f, .26f, .50f }, { .66f, .52f, .10f }, { .60f, .58f, .54f }, { .12f, .36f, .22f }, { .56f, .26f, .40f }, { .20f, .18f, .22f }, { .66f, .34f, .08f } };

NyPart& slot(std::vector<NyModel>& all, TradeThing t, float range) { NyPart& p = all[(size_t)t].part; p.range = range; return p; }
SimpleMeshData& paint(NyPart& p) { return p.of(NySkin::Plaster); }
SimpleMeshData& metal(NyPart& p) { return p.of(NySkin::Metal); }

// ---- the news stand ------------------------------------------------------------------
constexpr float kKx = 1.30f, kKz = .65f, kKtop = 2.45f, kKcounter = .95f;
void kiosk(NyPart& p) {
    SimpleMeshData& s = metal(p);
    SimpleMeshData& m = paint(p);
    box(s, Vec3(0, .05f, 0), Vec3(kKx, .05f, kKz), kIron);                                         // the floor
    box(s, Vec3(0, .5f * kKtop, -kKz + .03f), Vec3(kKx, .5f * kKtop, .03f), kGreen);               // the back
    for (float x : { -1.0f, 1.0f }) {
        box(s, Vec3(x * (kKx - .03f), .5f * kKtop, 0), Vec3(.03f, .5f * kKtop, kKz), kGreen);
        // Ribs, so that a side wall is not a sheet of paint.
        for (int i = 0; i < 4; ++i) box(s, Vec3(x * (kKx + .008f), .5f * kKtop, -.48f + .32f * (float)i), Vec3(.008f, .5f * kKtop - .06f, .02f), kGreen * 1.35f);
        box(s, Vec3(x * (kKx - .05f), 1.55f, kKz - .05f), Vec3(.05f, .62f, .05f), kGreen * 1.2f);  // posts of the opening
    }
    box(s, Vec3(0, .50f, kKz - .03f), Vec3(kKx, .43f, .03f), kGreen);
    for (int i = 0; i < 5; ++i) box(s, Vec3(-1.02f + .51f * (float)i, .50f, kKz + .006f), Vec3(.20f, .33f, .006f), kGreen * 1.3f);
    box(p.of(NySkin::Wood), Vec3(0, kKcounter, kKz + .06f), Vec3(kKx, .025f, .20f), kWood);        // the counter, over the pavement
    // The roof stands out over whoever is reading, with a curved lip.
    box(s, Vec3(0, kKtop + .03f, .12f), Vec3(kKx + .12f, .03f, kKz + .26f), kIron);
    box(s, Vec3(0, kKtop - .16f, kKz + .03f), Vec3(kKx, .16f, .03f), kGreen);
    words(m, Vec3(0, kKtop - .25f, kKz + .065f), .19f, "NEWS", kGold, .9f);
    words(m, Vec3(-.88f, kKtop - .22f, kKz + .065f), .11f, "PAPERS", kCream, .6f);
    words(m, Vec3(.88f, kKtop - .22f, kKz + .065f), .11f, "SWEETS", kCream, .6f);
    for (int i = 0; i < 9; ++i) rod(s, Vec3(-1.2f + .3f * (float)i, kKtop + .06f, kKz + .34f), Vec3(-1.2f + .3f * (float)i, kKtop + .15f, kKz + .30f), .012f, .004f, kGold, 5);
    // Inside: shelves up the back, a stool, a tin.
    for (int i = 0; i < 3; ++i) box(p.of(NySkin::Softwood), Vec3(0, 1.15f + .36f * (float)i, -kKz + .17f), Vec3(kKx - .08f, .012f, .11f), kPine);
    lathe(p.of(NySkin::Wood), Vec3(.75f, .10f, -.12f), { { .15f, 0 }, { .03f, .05f }, { .03f, .48f }, { .16f, .50f }, { .16f, .54f }, { 0, .545f } }, kWood, 9);
    box(p.glow, Vec3(0, kKtop - .015f, .05f), Vec3(.55f, .012f, .035f), Vec3(1.0f, .88f, .66f));
}
void papers(NyPart& p) {
    SimpleMeshData& m = paint(p);
    uint32_t r = 31;
    // Folded piles along the counter, each held down by something.
    for (int i = 0; i < 6; ++i) {
        const float x = -1.05f + .40f * (float)i, h = pick(r, .05f, .17f);
        box(m, Vec3(x, kKcounter + .025f + .5f * h, kKz + .06f), Vec3(.165f, .5f * h, .125f), kWhite * pick(r, .86f, 1.0f));
        const float y = kKcounter + .027f + h;
        box(m, Vec3(x, y, kKz - .01f), Vec3(.14f, .002f, .020f), kBlack);                          // the name
        box(m, Vec3(x - .07f, y, kKz + .09f), Vec3(.055f, .002f, .055f), kBlack * 3.5f);           // a photograph
        for (int k = 0; k < 4; ++k) box(m, Vec3(x + .06f, y, kKz + .05f + .027f * (float)k), Vec3(.06f, .002f, .006f), kBlack * 5.0f);
        if (i % 2) box(metal(p), Vec3(x, y + .022f, kKz + .12f), Vec3(.03f, .02f, .02f), kIron);
    }
    // Magazines hang from wires under the roof and stand up the back.
    for (int i = 0; i < 9; ++i) {
        const Vec3 c(-1.16f + .29f * (float)i, 1.93f, kKz + .012f);
        if (i == 4) continue;                                                                       // where he looks out
        const Vec3 col = kCover[dice(r, 8)];
        cloth(m, c + Vec3(-.105f, -.14f, 0), c + Vec3(.105f, -.14f, 0), c + Vec3(.105f, .14f, 0), c + Vec3(-.105f, .14f, 0), col);
        box(m, c + Vec3(0, .10f, .004f), Vec3(.09f, .022f, .002f), kWhite);
        box(m, c + Vec3(0, -.03f, .004f), Vec3(.055f, .06f, .002f), kCover[dice(r, 8)] * .7f);
    }
    for (int row = 0; row < 3; ++row) {
        float x = -1.18f;
        while (x < 1.12f) {
            const float w = pick(r, .055f, .11f), h = pick(r, .10f, .14f);
            const bool box_ = row == 0 || r % 3u == 0;
            box(m, Vec3(x + w, 1.165f + .36f * (float)row + (box_ ? h * .5f : h), -kKz + .17f), Vec3(w * .9f, box_ ? h * .5f : h, box_ ? .07f : .012f), kCover[dice(r, 8)] * pick(r, .7f, 1.1f));
            x += 2 * w + .015f;
        }
    }
    for (int i = 0; i < 4; ++i) lathe(m, Vec3(.82f + .11f * (float)i, kKcounter + .025f, kKz - .07f), { { .04f, 0 }, { .045f, .12f }, { .03f, .135f }, { 0, .15f } }, kCover[(i * 3 + 2) % 8], 8);
}
void shutter(NyPart& p) {
    SimpleMeshData& s = metal(p);
    const float y0 = kKcounter + .03f, y1 = kKtop - .32f;
    const int n = 13;
    for (int i = 0; i < n; ++i) {
        const float a = y0 + (y1 - y0) * (float)i / n, b = y0 + (y1 - y0) * (float)(i + 1) / n, z = kKz - .01f;
        facing(s, Vec3(0, .5f, 1), Vec3(-kKx + .1f, a, z), Vec3(kKx - .1f, a, z), Vec3(kKx - .1f, .5f * (a + b), z + .022f), Vec3(-kKx + .1f, .5f * (a + b), z + .022f), kSteel * .62f);
        facing(s, Vec3(0, -.5f, 1), Vec3(-kKx + .1f, .5f * (a + b), z + .022f), Vec3(kKx - .1f, .5f * (a + b), z + .022f), Vec3(kKx - .1f, b, z), Vec3(-kKx + .1f, b, z), kSteel * .8f);
    }
    // Somebody has written on it, as somebody always has.
    words(paint(p), Vec3(-.35f, 1.36f, kKz + .026f), .30f, "ZOLO", Vec3(.42f, .08f, .30f), 1.3f);
    box(s, Vec3(.0f, y0 + .03f, kKz + .035f), Vec3(.035f, .03f, .012f), kBrass);
}
void rack(NyPart& p) {
    SimpleMeshData& s = metal(p);
    SimpleMeshData& m = paint(p);
    uint32_t r = 77;
    lathe(s, Vec3(), { { .24f, 0 }, { .24f, .03f }, { .03f, .05f }, { .025f, 1.62f }, { 0, 1.64f } }, kIron, 10);
    for (int side = 0; side < 4; ++side) for (int k = 0; k < 4; ++k) {
        const float a = HALF_PI * (float)side + .3f;
        const Vec3 f = heading(a), q = cross(kUp, f), c = f * .19f + Vec3(0, .42f + .32f * (float)k, 0);
        block(m, c, q * .10f, Vec3(0, .13f, 0) - f * .03f, f * .006f, kCover[dice(r, 8)]);
        block(m, c + f * .008f + Vec3(0, .08f, 0) - f * .018f, q * .085f, Vec3(0, .02f, 0), f * .003f, kWhite);
        beam(s, c - Vec3(0, .10f, 0) + f * .035f - q * .11f, c - Vec3(0, .10f, 0) + f * .035f + q * .11f, .005f, kSteel);
    }
}
void newsLamp(NyPart& p) {
    box(metal(p), Vec3(0, kKtop + .28f, kKz + .10f), Vec3(.62f, .17f, .07f), kIron);
    box(p.glow, Vec3(0, kKtop + .28f, kKz + .172f), Vec3(.585f, .14f, .004f), Vec3(.92f, .80f, .52f));
    words(paint(p), Vec3(0, kKtop + .19f, kKz + .180f), .20f, "NEWS", kRed, .95f);
}
void heater(NyPart& p) {
    box(metal(p), Vec3(-.95f, .28f, -.30f), Vec3(.16f, .18f, .09f), kIron);
    for (int i = 0; i < 4; ++i) box(p.glow, Vec3(-.95f, .16f + .075f * (float)i, -.205f), Vec3(.13f, .010f, .006f), Vec3(1.0f, .32f, .08f));
}
void slips(NyPart& p) {
    SimpleMeshData& m = paint(p);
    box(m, Vec3(1.02f, kKcounter + .20f, kKz - .20f), Vec3(.15f, .175f, .13f), Vec3(.60f, .30f, .05f));
    box(p.glow, Vec3(1.02f, kKcounter + .27f, kKz - .066f), Vec3(.10f, .055f, .004f), Vec3(.35f, .95f, .50f));
    box(m, Vec3(1.02f, kKcounter + .10f, kKz - .055f), Vec3(.05f, .035f, .015f), kWhite);
    words(m, Vec3(1.02f, kKcounter + .335f, kKz - .064f), .035f, "LUCKY 5", kWhite, .26f);
}

// ---- the cab firm --------------------------------------------------------------------
const Vec3 kYellow(.68f, .44f, .02f);
void hut(NyPart& p) {
    SimpleMeshData& m = paint(p);
    SimpleMeshData& s = metal(p);
    SimpleMeshData& w = p.of(NySkin::Wood);
    const float X = .95f, Z = .80f, H = 2.35f;
    box(m, Vec3(0, .5f * H, -Z + .03f), Vec3(X, .5f * H, .03f), kYellow * .9f);
    for (float x : { -1.0f, 1.0f }) box(m, Vec3(x * (X - .03f), .5f * H, 0), Vec3(.03f, .5f * H, Z), kYellow * .9f);
    // The front: a door on the left, a sliding window with a ledge on the right.
    box(m, Vec3(.32f, .50f, Z - .03f), Vec3(X - .32f, .50f, .03f), kYellow * .9f);
    box(m, Vec3(0, H - .19f, Z - .03f), Vec3(X, .19f, .03f), kYellow * .9f);
    box(m, Vec3(-.28f, 1.5f, Z - .03f), Vec3(.05f, .5f, .03f), kBlack);
    box(m, Vec3(X - .05f, 1.5f, Z - .03f), Vec3(.05f, .5f, .03f), kBlack);
    box(w, Vec3(-.62f, 1.0f, Z - .05f), Vec3(.29f, .98f, .02f), Vec3(.10f, .10f, .11f));
    box(s, Vec3(-.40f, 1.0f, Z - .02f), Vec3(.015f, .05f, .02f), kBrass);
    box(w, Vec3(.33f, 1.01f, Z + .07f), Vec3(.60f, .018f, .13f), kWood);
    box(s, Vec3(0, H + .03f, .06f), Vec3(X + .10f, .035f, Z + .16f), kIron);
    // Checks under the roof and at the height of a wheel, as on the cabs.
    for (int i = 0; i < 16; ++i) for (int k = 0; k < 2; ++k)
        if ((i + k) % 2) box(m, Vec3(-X + .06f + .119f * (float)i, H - .30f + .06f * (float)k, Z + .003f), Vec3(.059f, .03f, .003f), kBlack);
    for (float x : { -1.0f, 1.0f }) for (int i = 0; i < 13; ++i) for (int k = 0; k < 2; ++k)
        if ((i + k) % 2) box(m, Vec3(x * (X + .003f), .70f + .06f * (float)k, -Z + .06f + .123f * (float)i), Vec3(.003f, .03f, .061f), kBlack);
    // On the roof: CABS, and an aerial.
    for (float x : { -.6f, .6f }) rod(s, Vec3(x, H + .06f, .55f), Vec3(x, H + .30f, .55f), .018f, .018f, kIron, 6);
    box(m, Vec3(0, H + .42f, .55f), Vec3(.78f, .20f, .05f), kBlack);
    words(m, Vec3(0, H + .30f, .606f), .25f, "CABS", kYellow, 1.2f);
    rod(s, Vec3(.80f, H + .06f, -.6f), Vec3(.80f, H + 1.9f, -.6f), .012f, .004f, kSteel, 5);
    // Inside: the map with its pins, the telephone, a chair.
    box(m, Vec3(.1f, 1.62f, -Z + .068f), Vec3(.62f, .36f, .006f), Vec3(.50f, .54f, .46f));
    uint32_t r = 9;
    for (int i = 0; i < 6; ++i) box(m, Vec3(.1f, 1.33f + .115f * (float)i, -Z + .077f), Vec3(.60f, .005f, .002f), kWhite);
    for (int i = 0; i < 9; ++i) box(m, Vec3(-.42f + .13f * (float)i, 1.62f, -Z + .077f), Vec3(.005f, .34f, .002f), kWhite);
    for (int i = 0; i < 12; ++i) ball(m, Vec3(pick(r, -.45f, .65f), pick(r, 1.34f, 1.90f), -Z + .09f), Vec3(.014f, .014f, .014f), i % 3 ? kRed : kBlue, 3, 5);
    box(w, Vec3(.35f, .92f, .45f), Vec3(.55f, .015f, .20f), kPine);
    box(m, Vec3(.62f, .97f, .50f), Vec3(.09f, .035f, .08f), kBlack); rod(m, Vec3(.53f, 1.03f, .50f), Vec3(.71f, 1.03f, .50f), .018f, .018f, kBlack, 6);
}
void hutLit(NyPart& p) {
    facing(p.glow, Vec3(0, 0, 1), Vec3(-.22f, 1.03f, .745f), Vec3(.85f, 1.03f, .745f), Vec3(.85f, 1.95f, .745f), Vec3(-.22f, 1.95f, .745f), Vec3(.50f, .38f, .19f));
    for (float y : { 2.24f, 2.96f }) box(p.glow, Vec3(0, y, .61f), Vec3(.74f, .008f, .006f), Vec3(1.0f, .78f, .22f));
}
void cabCard(NyPart& p) {
    SimpleMeshData& m = paint(p);
    box(m, Vec3(0, 1.62f, .02f), Vec3(.42f, .50f, .02f), kBlack);
    words(m, Vec3(0, 1.96f, .042f), .09f, "FARES", kYellow, .7f);
    static const char* const l[] = { "SHORT HOP  6.40", "ACROSS TOWN 13.50", "THE BRIDGE 24.50", "AIRFIELD 37.00" };
    for (int i = 0; i < 4; ++i) words(m, Vec3(0, 1.80f - .13f * (float)i, .042f), .055f, l[i], kChalk, .76f);
    words(m, Vec3(0, 1.20f, .042f), .045f, "NO CREDIT. NO GOATS.", kCream, .7f);
}

// ---- boards, doors -------------------------------------------------------------------
void board(NyPart& p, const char* a, const char* b, const char* c, const Vec3& back, const Vec3& ink) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = paint(p);
    for (float x : { -.38f, .38f }) { beam(w, Vec3(x, 0, 0), Vec3(x, 1.45f, 0), .022f, kPine); beam(w, Vec3(x, .02f, -.36f), Vec3(x, .85f, 0), .018f, kPine); }
    box(m, Vec3(0, 1.10f, .03f), Vec3(.47f, .34f, .014f), back);
    words(m, Vec3(0, 1.22f, .046f), .125f, a, ink, .86f);
    words(m, Vec3(0, 1.03f, .046f), .125f, b, ink, .86f);
    words(m, Vec3(0, .84f, .046f), .060f, c, ink * .8f, .86f);
}
void bells(NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& s = metal(p);
    SimpleMeshData& m = paint(p);
    const Vec3 door(.10f, .19f, .16f), stone(.46f, .43f, .38f);
    for (float x : { -.63f, .63f }) box(m, Vec3(x, 1.25f, .06f), Vec3(.09f, 1.25f, .06f), stone);
    box(m, Vec3(0, 2.60f, .08f), Vec3(.78f, .10f, .08f), stone);
    box(w, Vec3(0, 1.02f, .035f), Vec3(.54f, 1.02f, .025f), door);
    for (float x : { -.25f, .25f }) for (float y : { .42f, 1.02f }) { box(w, Vec3(x, y, .064f), Vec3(.18f, .24f, .006f), door * 1.5f); box(w, Vec3(x, y, .071f), Vec3(.13f, .19f, .004f), door * .8f); }
    box(w, Vec3(0, 1.62f, .064f), Vec3(.40f, .26f, .006f), door * 1.5f);
    facing(p.glass, Vec3(0, 0, 1), Vec3(-.34f, 1.42f, .073f), Vec3(.34f, 1.42f, .073f), Vec3(.34f, 1.82f, .073f), Vec3(-.34f, 1.82f, .073f), Vec3(.10f, .12f, .13f));
    facing(p.glass, Vec3(0, 0, 1), Vec3(-.54f, 2.10f, .05f), Vec3(.54f, 2.10f, .05f), Vec3(.54f, 2.48f, .05f), Vec3(-.54f, 2.48f, .05f), Vec3(.10f, .12f, .13f));
    box(w, Vec3(0, 2.07f, .05f), Vec3(.54f, .03f, .04f), door);
    ball(s, Vec3(.42f, 1.02f, .10f), Vec3(.03f, .03f, .03f), kBrass, 5, 8);
    box(s, Vec3(0, .90f, .075f), Vec3(.12f, .028f, .008f), kBrass);                                // letters
    // Beside it, five bells, five names.
    box(s, Vec3(.82f, 1.40f, .012f), Vec3(.085f, .20f, .012f), kBrass);
    for (int i = 0; i < 5; ++i) { ball(m, Vec3(.87f, 1.26f + .07f * (float)i, .026f), Vec3(.012f, .012f, .008f), kWhite, 3, 6); box(m, Vec3(.80f, 1.26f + .07f * (float)i, .026f), Vec3(.040f, .014f, .002f), i == 2 ? kCream * .5f : kWhite); }
    box(m, Vec3(0, .05f, .22f), Vec3(.72f, .05f, .22f), stone * .9f);                              // one step
}
void rooms(NyPart& p) {
    SimpleMeshData& m = paint(p);
    box(m, Vec3(0, 2.29f, .062f), Vec3(.40f, .11f, .006f), kWhite);
    words(m, Vec3(0, 2.225f, .070f), .12f, "ROOMS", kRed, .7f);
}
void chalk(NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = paint(p);
    for (float z : { -1.0f, 1.0f }) {
        block(w, Vec3(0, .46f, z * .13f), Vec3(.31f, 0, 0), Vec3(0, .46f, -z * .12f), Vec3(0, .004f, .015f), kWood);
        block(m, Vec3(0, .50f, z * .137f), Vec3(.265f, 0, 0), Vec3(0, .37f, -z * .0965f), Vec3(0, .003f, .012f), kBlack);
    }
    static const char* const t[] = { "TODAY", "SAME AS", "YESTERDAY", "BUT HOT" };
    for (int i = 0; i < 4; ++i) {
        // Written along the slope: a thin plate turned with the board.
        const float y = .76f - .165f * (float)i, z = .285f - .262f * y;
        words(m, Vec3(0, y - .04f, z + .012f), i ? .075f : .10f, t[i], i ? kChalk : kGold, .48f);
    }
}
// ---- on the counter, beside the cart -------------------------------------------------
void urn(NyPart& p) {
    SimpleMeshData& s = metal(p);
    lathe(s, Vec3(), { { .13f, 0 }, { .13f, .03f }, { .12f, .05f }, { .125f, .40f }, { .10f, .46f }, { .03f, .49f }, { .02f, .52f }, { .03f, .54f }, { 0, .56f } }, Vec3(.60f, .56f, .48f), 14);
    rod(s, Vec3(0, .10f, .12f), Vec3(0, .10f, .19f), .012f, .012f, kBrass, 6); beam(s, Vec3(0, .10f, .18f), Vec3(0, .05f, .185f), .008f, kBrass); beam(s, Vec3(-.03f, .13f, .17f), Vec3(.03f, .13f, .17f), .006f, kBrass);
    for (int i = 0; i < 3; ++i) lathe(paint(p), Vec3(.20f + .09f * (float)(i % 2), 0, -.05f + .09f * (float)i), { { .028f, 0 }, { .037f, .16f }, { .040f, .17f }, { 0, .171f } }, kWhite, 8);
}
void griddle(NyPart& p) {
    box(metal(p), Vec3(0, .06f, 0), Vec3(.30f, .06f, .22f), kSteel);
    box(metal(p), Vec3(0, .123f, 0), Vec3(.28f, .004f, .20f), kBlack);
    for (int i = 0; i < 3; ++i) {
        const Vec3 c(-.17f + .17f * (float)i, .131f, .03f * (float)(i % 2 ? 1 : -1));
        lathe(paint(p), c, { { .062f, 0 }, { .055f, .006f }, { 0, .007f } }, kWhite, 10);
        ball(paint(p), c + Vec3(.01f, .010f, 0), Vec3(.02f, .010f, .02f), Vec3(.70f, .42f, .03f), 3, 7);
    }
    box(p.glow, Vec3(0, .03f, .222f), Vec3(.24f, .008f, .003f), Vec3(.20f, .42f, 1.0f));
}
void rice(NyPart& p) {
    lathe(metal(p), Vec3(), { { .20f, 0 }, { .21f, .02f }, { .21f, .16f }, { .19f, .17f }, { .18f, .12f }, { 0, .115f } }, kSteel, 14);
    lathe(paint(p), Vec3(0, .115f, 0), { { .175f, 0 }, { .12f, .035f }, { 0, .05f } }, Vec3(.66f, .54f, .22f), 12);
    box(p.glow, Vec3(0, .012f, 0), Vec3(.17f, .006f, .17f), Vec3(.20f, .42f, 1.0f));
}
void drumRoast(NyPart& p) {
    SimpleMeshData& s = metal(p);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3; rod(s, Vec3(.24f * std::sin(a), 0, .24f * std::cos(a)), Vec3(.17f * std::sin(a), .42f, .17f * std::cos(a)), .012f, .012f, kIron, 5); }
    lathe(s, Vec3(0, .40f, 0), { { .15f, 0 }, { .24f, .04f }, { .24f, .42f }, { .25f, .43f }, { .25f, .45f }, { 0, .451f } }, kIron, 14);
    for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9; const Vec3 f = heading(a); block(p.glow, f * .241f + Vec3(0, .52f, 0), cross(kUp, f) * .016f, kUp * .016f, f * .004f, Vec3(1.0f, .34f, .06f)); }
    uint32_t r = 3;
    for (int i = 0; i < 30; ++i) { const float a = pick(r, 0, TWO_PI), q = .20f * std::sqrt(rnd(r)); ball(paint(p), Vec3(q * std::sin(a), .865f, q * std::cos(a)), Vec3(.021f, .016f, .019f), Vec3(.22f, .09f, .035f) * pick(r, .8f, 1.3f), 3, 6); }
    for (int i = 0; i < 4; ++i) lathe(paint(p), Vec3(.13f - .03f * (float)i, .87f, -.14f), { { .004f, 0 }, { .035f, .13f }, { 0, .131f } }, kPine, 7);
}
void iceChest(NyPart& p) {
    SimpleMeshData& m = paint(p);
    box(m, Vec3(0, .30f, 0), Vec3(.38f, .26f, .25f), kRed); box(m, Vec3(0, .59f, 0), Vec3(.40f, .035f, .27f), kWhite);
    words(m, Vec3(0, .28f, .254f), .14f, "ICE COLD", kWhite, .66f);
    for (float x : { -.30f, .30f }) for (float z : { -.18f, .18f }) wheel(m, Vec3(x, .05f, z), .05f, .03f, kBlack, kSteel, 2);
    beam(metal(p), Vec3(-.41f, .45f, -.1f), Vec3(-.41f, .45f, .1f), .012f, kSteel);
}
void canopy(NyPart& p) {
    SimpleMeshData& s = metal(p);
    for (float x : { -1.28f, 1.28f }) for (float z : { -.50f, 1.15f }) rod(s, Vec3(x, 0, z), Vec3(x, z < 0 ? 2.55f : 2.25f, z), .018f, .018f, kSteel, 6);
    stripes(paint(p), -1.34f, 1.34f, -.55f, 2.58f, 1.25f, 2.26f, 10, kRed, kWhite, .16f);
}
void lampString(NyPart& p) {
    const Vec3 col[3] = { { 1.0f, .72f, .34f }, { 1.0f, .86f, .60f }, { 1.0f, .50f, .24f } };
    Vec3 was(-1.3f, 2.42f, .62f);
    for (int i = 1; i <= 18; ++i) {
        const float u = (float)i / 18, v = std::fmod(u * 3.0f, 1.0f);
        const Vec3 now(-1.3f + 2.6f * u, 2.42f - .5f * v * (1 - v), .62f);
        beam(paint(p), was, now, .005f, kBlack);
        ball(p.glow, now - Vec3(0, .035f, 0), Vec3(.020f, .027f, .020f), col[i % 3], 4, 6);
        was = now;
    }
}
void neon(NyPart& p) {
    box(paint(p), Vec3(0, 1.75f, .015f), Vec3(.40f, .16f, .006f), kBlack);
    words(p.glow, Vec3(0, 1.655f, .030f), .19f, "OPEN", Vec3(1.0f, .16f, .10f), .70f);
    for (float y : { 1.615f, 1.885f }) box(p.glow, Vec3(0, y, .030f), Vec3(.37f, .007f, .005f), Vec3(.16f, .50f, 1.0f));
}
void crateOf(NyPart& p, const Vec3& c, float hx, float hy, float hz) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    for (float z : { -1.0f, 1.0f }) for (int i = 0; i < 2; ++i) box(w, c + Vec3(0, hy * (-.55f + 1.1f * (float)i), z * hz), Vec3(hx, hy * .36f, .008f), kPine);
    for (float x : { -1.0f, 1.0f }) for (int i = 0; i < 2; ++i) box(w, c + Vec3(x * hx, hy * (-.55f + 1.1f * (float)i), 0), Vec3(.008f, hy * .36f, hz), kPine * .9f);
    box(w, c - Vec3(0, hy * .9f, 0), Vec3(hx, .008f, hz), kPine * .7f);
}
void fruit(NyPart& p) {
    SimpleMeshData& m = paint(p);
    uint32_t r = 21;
    const Vec3 col[8] = { { .62f, .28f, .03f }, { .55f, .06f, .04f }, { .66f, .54f, .06f }, { .22f, .38f, .06f }, { .30f, .08f, .20f }, { .60f, .10f, .05f }, { .16f, .30f, .08f }, { .66f, .36f, .10f } };
    for (int row = 0; row < 2; ++row) for (int i = 0; i < 4; ++i) {
        const Vec3 c(-.75f + .50f * (float)i, row ? .82f : .50f, row ? .26f : .62f);
        crateOf(p, c, .23f, .075f, .17f);
        for (int k = 0; k < 24; ++k) ball(m, c + Vec3(-.17f + .07f * (float)(k % 6), .06f + .012f * rnd(r), -.12f + .08f * (float)(k / 6)), Vec3(.037f, .035f, .037f), col[row * 4 + i] * pick(r, .85f, 1.12f), 3, 6);
        box(m, c + Vec3(0, .16f, .17f), Vec3(.055f, .04f, .003f), kWhite);
    }
    for (float x : { -.9f, 0.0f, .9f }) { beam(p.of(NySkin::Wood), Vec3(x, 0, .72f), Vec3(x, .42f, .72f), .02f, kWood); beam(p.of(NySkin::Wood), Vec3(x, 0, .12f), Vec3(x, .74f, .12f), .02f, kWood); }
    box(p.of(NySkin::Wood), Vec3(0, .41f, .62f), Vec3(1.0f, .012f, .19f), kWood); box(p.of(NySkin::Wood), Vec3(0, .73f, .26f), Vec3(1.0f, .012f, .19f), kWood);
}
void buckets(NyPart& p) {
    SimpleMeshData& m = paint(p);
    uint32_t r = 57;
    const Vec3 bloom[5] = { { .62f, .07f, .10f }, { .68f, .52f, .08f }, { .66f, .64f, .60f }, { .60f, .28f, .42f }, { .36f, .16f, .46f } };
    for (int i = 0; i < 5; ++i) {
        const Vec3 c(-.80f + .40f * (float)i, 0, .24f + .10f * (float)(i % 2));
        lathe(metal(p), c, { { .10f, 0 }, { .14f, .30f }, { .147f, .31f }, { .12f, .28f }, { 0, .27f } }, kSteel, 10);
        for (int k = 0; k < 12; ++k) {
            const float a = pick(r, 0, TWO_PI), q = pick(r, .02f, .17f);
            const Vec3 t = c + Vec3(q * std::sin(a), pick(r, .46f, .64f), q * std::cos(a));
            beam(m, c + Vec3(0, .27f, 0), t, .005f, kLeaf * 1.5f); ball(m, t, Vec3(.042f, .034f, .042f), bloom[i] * pick(r, .8f, 1.15f), 3, 6);
        }
    }
}
// ---- what the van brought ------------------------------------------------------------
void crates(NyPart& p) {
    uint32_t r = 5;
    const Vec3 at[4] = { { 0, .14f, 0 }, { .03f, .42f, .01f }, { .56f, .14f, .04f }, { -.02f, .70f, -.01f } };
    for (int i = 0; i < 4; ++i) {
        crateOf(p, at[i], .25f, .135f, .18f);
        for (int k = 0; k < 8; ++k) box(paint(p), at[i] + Vec3(-.18f + .12f * (float)(k % 4), .05f, k / 4 ? .08f : -.08f), Vec3(.05f, .06f, .06f), kCover[dice(r, 8)] * .8f);
    }
}
void sacks(NyPart& p) {
    const Vec3 at[4] = { { 0, .10f, 0 }, { .02f, .29f, .02f }, { .60f, .10f, .03f }, { -.01f, .47f, -.02f } };
    for (int i = 0; i < 4; ++i) { ball(paint(p), at[i], Vec3(.30f, .11f, .19f), Vec3(.50f, .42f, .29f) * (1.0f - .06f * (float)i), 6, 12); words(paint(p), at[i] + Vec3(0, -.025f, .192f), .05f, i % 2 ? "FLOUR" : "COFFEE", Vec3(.24f, .08f, .05f), .3f); }
}
void kegs(NyPart& p) {
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(i < 3 ? -.46f + .46f * (float)i : -.23f, i < 3 ? 0.0f : .60f, i == 1 ? .06f : 0.0f);
        lathe(metal(p), c, { { .17f, 0 }, { .19f, .03f }, { .19f, .10f }, { .21f, .13f }, { .215f, .30f }, { .21f, .47f }, { .19f, .50f }, { .19f, .57f }, { .17f, .60f }, { .05f, .57f }, { 0, .575f } }, kSteel * 1.1f, 14);
    }
}
void tyres(NyPart& p) {
    for (int k = 0; k < 2; ++k) for (int i = 0; i < (k ? 2 : 4); ++i) {
        const Vec3 c(-.35f + .72f * (float)k, .20f * (float)i, .02f * (float)(i % 2));
        lathe(paint(p), c, { { .20f, .02f }, { .29f, 0 }, { .33f, .05f }, { .33f, .15f }, { .29f, .195f }, { .20f, .18f }, { .19f, .10f }, { .20f, .02f } }, kBlack * 1.3f, 16);
    }
}
void truck(NyPart& p) {
    SimpleMeshData& s = metal(p);
    for (float x : { -.17f, .17f }) { rod(s, Vec3(x, .12f, 0), Vec3(x, 1.25f, -.16f), .014f, .014f, kRed, 6); wheel(paint(p), Vec3(x * 1.35f, .12f, 0), .12f, .05f, kBlack, kSteel, 3); }
    for (int i = 0; i < 4; ++i) beam(s, Vec3(-.17f, .25f + .30f * (float)i, -.018f - .042f * (float)i), Vec3(.17f, .25f + .30f * (float)i, -.018f - .042f * (float)i), .010f, kRed);
    box(s, Vec3(0, .03f, .14f), Vec3(.20f, .006f, .14f), kSteel);
}
void tape(NyPart& p) {
    SimpleMeshData& m = paint(p);
    const Vec3 y(.70f, .52f, .03f);
    for (float k : { -1.0f, 1.0f }) block(m, Vec3(0, 1.15f, .10f + .004f * k), Vec3(.62f, .75f * k, 0), Vec3(-.03f * k, .025f, 0), Vec3(0, 0, .002f), y);
    box(m, Vec3(0, 1.45f, .108f), Vec3(.16f, .21f, .003f), kWhite);
    words(m, Vec3(0, 1.55f, .113f), .055f, "CLOSED", kRed, .28f); words(m, Vec3(0, 1.44f, .113f), .032f, "BY ORDER OF", kBlack, .28f); words(m, Vec3(0, 1.38f, .113f), .032f, "THE CITY", kBlack, .28f);
}
void tin(NyPart& p) {
    box(metal(p), Vec3(0, .06f, 0), Vec3(.14f, .06f, .10f), kGreen * 1.4f); box(metal(p), Vec3(0, .125f, 0), Vec3(.143f, .008f, .103f), kGreen * 1.8f); beam(metal(p), Vec3(-.05f, .145f, 0), Vec3(.05f, .145f, 0), .006f, kSteel);
}
void rope(NyPart& p) {
    for (float x : { -.8f, .8f }) lathe(metal(p), Vec3(x, 0, 0), { { .15f, 0 }, { .15f, .02f }, { .03f, .05f }, { .022f, .90f }, { .04f, .92f }, { .04f, .97f }, { 0, .99f } }, kBrass, 10);
    Vec3 was(-.8f, .90f, 0);
    for (int i = 1; i <= 8; ++i) { const float u = (float)i / 8; const Vec3 now(-.8f + 1.6f * u, .90f - .9f * u * (1 - u), 0); rod(paint(p), was, now, .016f, .016f, kRed, 5); was = now; }
}
}

Vec3 tradeSolid(TradeThing t) {
    switch (t) {
    case TradeThing::NewsKiosk: return Vec3(kKx, 1.25f, kKz + .12f);
    case TradeThing::CabHut: return Vec3(.95f, 1.2f, .84f);
    case TradeThing::MagazineRack: return Vec3(.20f, .8f, .20f);
    case TradeThing::LetBoard: case TradeThing::SaleBoard: return Vec3(.47f, .7f, .12f);
    case TradeThing::ChalkMenu: return Vec3(.30f, .45f, .22f);
    case TradeThing::ChestnutDrum: return Vec3(.24f, .43f, .24f);
    case TradeThing::IceChest: return Vec3(.40f, .31f, .27f);
    case TradeThing::FruitCrates: return Vec3(1.0f, .45f, .40f);
    case TradeThing::FlowerBuckets: return Vec3(.95f, .30f, .25f);
    case TradeThing::CrateStack: case TradeThing::SackStack: case TradeThing::KegStack: case TradeThing::TyreStack: return Vec3(.60f, .40f, .24f);
    default: return Vec3();
    }
}

NyTradeThings::NyTradeThings() {
    models.resize((size_t)kTradeThings);
    using T = TradeThing;
    std::vector<NyModel>& a = models;
    kiosk(slot(a, T::NewsKiosk, 170)); shutter(slot(a, T::KioskShutter, 110)); papers(slot(a, T::KioskPapers, 60)); rack(slot(a, T::MagazineRack, 60));
    newsLamp(slot(a, T::NewsLamp, 150)); heater(slot(a, T::Heater, 30)); slips(slot(a, T::SlipMachine, 40));
    hut(slot(a, T::CabHut, 170)); hutLit(slot(a, T::CabHutLit, 150)); cabCard(slot(a, T::CabCard, 50));
    board(slot(a, T::LetBoard, 80), "A PITCH", "TO LET", "ASK HERE. SMALL SUMS WELCOME.", kWhite, kBlue); board(slot(a, T::SaleBoard, 80), "FOR", "SALE", "WITH EVERYTHING IN IT", Vec3(.60f, .46f, .10f), kBlack);
    bells(slot(a, T::BellPanel, 120)); rooms(slot(a, T::DoorCard, 60)); chalk(slot(a, T::ChalkMenu, 60));
    urn(slot(a, T::CoffeeUrn, 45)); griddle(slot(a, T::Griddle, 40)); rice(slot(a, T::RiceBurner, 40)); drumRoast(slot(a, T::ChestnutDrum, 70)); iceChest(slot(a, T::IceChest, 70));
    canopy(slot(a, T::CartCanopy, 130)); lampString(slot(a, T::LampString, 110)); neon(slot(a, T::OpenNeon, 110)); fruit(slot(a, T::FruitCrates, 80)); buckets(slot(a, T::FlowerBuckets, 80));
    crates(slot(a, T::CrateStack, 70)); sacks(slot(a, T::SackStack, 70)); kegs(slot(a, T::KegStack, 70)); tyres(slot(a, T::TyreStack, 70)); truck(slot(a, T::HandTruck, 60));
    tape(slot(a, T::TapeCross, 80)); tin(slot(a, T::CashTin, 30)); rope(slot(a, T::RopeQueue, 70));
}

} // namespace pm
