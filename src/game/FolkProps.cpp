#include "FolkProps.h"
#include <cmath>

namespace pm {
using namespace nymesh;
namespace {

const Vec3 kBlack(.035f, .035f, .04f), kWhite(.66f, .65f, .62f), kSteel(.46f, .47f, .49f), kBrass(.58f, .40f, .10f), kInk(.09f, .09f, .10f),
           kPaper(.60f, .58f, .52f), kPine(.48f, .34f, .18f), kLeather(.16f, .085f, .045f);

SimpleMeshData& soft(NyPart& p) { return p.of(NySkin::Plaster); }
SimpleMeshData& metal(NyPart& p) { return p.of(NySkin::Metal); }
SimpleMeshData& wood(NyPart& p) { return p.of(NySkin::Wood); }

// Held in one hand: the origin is in the fist, y along the thumb, z out of the palm.
void phone(NyPart& p) {
    box(soft(p), Vec3(), Vec3(.036f, .074f, .0042f), kBlack);
    box(p.glow, Vec3(0, .002f, .0046f), Vec3(.032f, .066f, .0006f), Vec3(.34f, .42f, .52f));
}
void cup(NyPart& p) {
    lathe(soft(p), Vec3(), { { .029f, -.055f }, { .036f, .045f }, { .039f, .046f }, { .038f, .056f }, { .033f, .062f }, { 0, .062f } }, kWhite, 12);
    lathe(soft(p), Vec3(), { { .0345f, -.025f }, { .0375f, .020f } }, Vec3(.34f, .20f, .10f), 12);       // the sleeve
}
void mug(NyPart& p) {
    lathe(soft(p), Vec3(), { { .036f, -.050f }, { .040f, -.045f }, { .040f, .045f }, { .036f, .047f }, { .035f, .030f }, { 0, .030f } }, Vec3(.58f, .56f, .50f), 12);
    for (int i = 0; i < 4; ++i) {
        const float a = PI * (float)i / 4, b = PI * (float)(i + 1) / 4;
        beam(soft(p), Vec3(0, .028f * std::cos(a), -.040f - .026f * std::sin(a)), Vec3(0, .028f * std::cos(b), -.040f - .026f * std::sin(b)), .005f, Vec3(.58f, .56f, .50f));
    }
}
void glass(NyPart& p) {
    lathe(soft(p), Vec3(), { { .028f, -.060f }, { .034f, .045f } }, Vec3(.50f, .26f, .05f), 12);
    lathe(soft(p), Vec3(), { { .034f, .045f }, { .035f, .062f }, { 0, .064f } }, Vec3(.68f, .66f, .58f), 12);
}
void fork(NyPart& p) {
    SimpleMeshData& m = metal(p);
    box(m, Vec3(0, .035f, 0), Vec3(.0045f, .065f, .0016f), kSteel);
    box(m, Vec3(0, .108f, 0), Vec3(.011f, .009f, .0016f), kSteel);
    for (int i = -1; i <= 1; ++i) box(m, Vec3(.0085f * (float)i, .126f, 0), Vec3(.0018f, .011f, .0014f), kSteel);
}
void scissors(NyPart& p) {
    for (float s : { -1.0f, 1.0f }) {
        block(metal(p), Vec3(.006f * s, .085f, 0), Vec3(.004f, -.0006f * s, 0), Vec3(.010f * s, .050f, 0), Vec3(0, 0, .0012f), kSteel);
        lathe(soft(p), Vec3(.014f * s, .0f, 0), { { .012f, -.004f }, { .012f, .004f } }, kBlack, 8);
    }
}
void umbrella(NyPart& p) {
    rod(metal(p), Vec3(0, -.06f, 0), Vec3(0, .84f, 0), .006f, .005f, kSteel, 6);
    rod(soft(p), Vec3(0, -.09f, 0), Vec3(0, .02f, 0), .014f, .012f, kLeather, 8);
    const Vec3 cloth(.045f, .05f, .065f);
    const int n = 8;
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < 3; ++k) {
            auto at = [&](int j, int r) { const float a = TWO_PI * (float)j / n, t = (float)r / 3; return Vec3(.54f * t * std::sin(a), .83f - .20f * t * t, .54f * t * std::cos(a)); };
            const Vec3 a = at(i, k), b = at(i + 1, k), c = at(i + 1, k + 1), d = at(i, k + 1), o = Vec3(0, 1, 0) + (c + d) * .8f;
            for (float s : { 1.0f, -1.0f }) {
                const Vec3 lift(0, s > 0 ? 0.0f : -.003f, 0), col = cloth * (s > 0 ? 1.0f : .7f);
                if (k) facing(soft(p), o * s, a + lift, b + lift, c + lift, d + lift, col);
                else   tri(soft(p), o * s, a + lift, c + lift, d + lift, col);
            }
        }
    for (int i = 0; i < n; ++i) { const float a = TWO_PI * (float)i / n; beam(metal(p), Vec3(0, .55f, 0), Vec3(.27f * std::sin(a), .765f, .27f * std::cos(a)), .0018f, kSteel); }
}

// Hanging from the hand by the handles: the origin is where the fingers are.
void bag(NyPart& p) {
    const Vec3 kraft(.46f, .32f, .18f), mark(.10f, .22f, .16f);
    box(soft(p), Vec3(0, -.275f, 0), Vec3(.150f, .155f, .055f), kraft);
    box(soft(p), Vec3(0, -.265f, 0), Vec3(.070f, .045f, .0565f), mark);
    for (float z : { -.045f, .045f }) {
        beam(soft(p), Vec3(-.055f, -.12f, z), Vec3(-.030f, .002f, z * .2f), .003f, kPaper);
        beam(soft(p), Vec3(.055f, -.12f, z), Vec3(.030f, .002f, z * .2f), .003f, kPaper);
        beam(soft(p), Vec3(-.030f, .002f, z * .2f), Vec3(.030f, .002f, z * .2f), .004f, kPaper);
    }
}
void case_(NyPart& p) {
    box(soft(p), Vec3(0, -.200f, 0), Vec3(.205f, .150f, .040f), kLeather);
    box(soft(p), Vec3(0, -.105f, 0), Vec3(.207f, .006f, .042f), kLeather * .6f);
    for (float x : { -.11f, .11f }) box(metal(p), Vec3(x, -.110f, .043f), Vec3(.014f, .012f, .003f), kBrass);
    for (float x : { -.055f, .055f }) box(soft(p), Vec3(x, -.025f, 0), Vec3(.006f, .026f, .008f), kLeather * .7f);
    box(soft(p), Vec3(0, .002f, 0), Vec3(.061f, .008f, .010f), kLeather * .7f);
}

// Held open before the face, y up the page. Whoever reads is on the side of -z.
void paper(NyPart& p) {
    SimpleMeshData& m = soft(p);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 a(0, -.20f, .030f), b(s * .285f, -.20f, -.004f), up(0, .40f, 0);
        for (float side : { 1.0f, -1.0f }) {
            const Vec3 o(-s * .12f * side, 0, side), lift = o * .0008f;
            facing(m, o, a + lift, b + lift, b + up + lift, a + up + lift, kPaper);
            // Four columns of grey and a headline or a picture.
            const Vec3 d = b - a, ink = o * .0020f;
            auto patch = [&](float u0, float u1, float v0, float v1, const Vec3& c) {
                facing(m, o, a + d * u0 + up * v0 + ink, a + d * u1 + up * v0 + ink, a + d * u1 + up * v1 + ink, a + d * u0 + up * v1 + ink, c);
            };
            for (int c = 0; c < 4; ++c) {
                const float u = .06f + .235f * (float)c;
                const bool pic = (c == 1 || c == 2) && side > 0;
                patch(u, u + .19f, .05f, pic ? .45f : .80f, kPaper * .62f);
                if (pic && c == 1) patch(u, u + .425f, .50f, .80f, kInk * 2.2f);
            }
            patch(.06f, .95f, .86f, .94f, side > 0 ? kInk : kPaper * .5f);
        }
    }
}
void book(NyPart& p) {
    SimpleMeshData& m = soft(p);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 o(-s * .25f, 0, -1.0f), n = normalize(o), x = normalize(Vec3(s, 0, -s * s * .25f)), c = x * .062f;
        block(m, c - n * .006f, x * .060f, Vec3(0, .090f, 0), n * .006f, kPaper);
        block(m, c + n * -.0145f, x * .064f, Vec3(0, .094f, 0), n * .0020f, Vec3(.28f, .05f, .05f));
        for (int i = 0; i < 9; ++i) block(m, c + n * .0006f + Vec3(0, .070f - .0165f * (float)i, 0), x * (i == 8 ? .030f : .046f), Vec3(0, .0035f, 0), n * .0004f, kPaper * .55f);
    }
}
// Lying open on a table, the origin on the wood.
void bookFlat(NyPart& p) {
    SimpleMeshData& m = soft(p);
    box(m, Vec3(0, .004f, 0), Vec3(.215f, .004f, .150f), Vec3(.07f, .14f, .20f));
    for (float s : { -1.0f, 1.0f }) {
        block(m, Vec3(s * .103f, .020f, 0), Vec3(s * .100f, -.004f, 0), Vec3(.0004f, .010f, 0), Vec3(0, 0, .142f), kPaper);
        for (int i = 0; i < 13; ++i) block(m, Vec3(s * .103f, .0308f, .115f - .019f * (float)i), Vec3(s * (i == 12 ? .045f : .080f), -.0032f, 0), Vec3(0, .0004f, 0), Vec3(0, 0, .0040f), kPaper * .5f);
    }
}
void plate(NyPart& p) {
    lathe(soft(p), Vec3(), { { .070f, .001f }, { .120f, .016f }, { .124f, .019f }, { .080f, .008f }, { 0, .008f } }, kWhite, 18);
    ball(soft(p), Vec3(-.030f, .016f, .018f), Vec3(.040f, .018f, .034f), Vec3(.34f, .17f, .07f), 4, 8);
    ball(soft(p), Vec3(.040f, .014f, .030f), Vec3(.026f, .014f, .030f), Vec3(.12f, .26f, .07f), 4, 7);
    ball(soft(p), Vec3(.012f, .014f, -.040f), Vec3(.042f, .014f, .024f), Vec3(.60f, .48f, .24f), 4, 8);
}

// Tools stand on their working end: the origin is at the bristles, y goes up the handle.
void broom(NyPart& p) {
    rod(wood(p), Vec3(0, .15f, 0), Vec3(0, 1.48f, 0), .013f, .012f, kPine, 7);
    rod(soft(p), Vec3(0, .13f, 0), Vec3(0, .22f, 0), .040f, .016f, Vec3(.40f, .08f, .05f), 8);
    for (int i = 0; i < 7; ++i) {
        const float x = -.105f + .035f * (float)i;
        block(soft(p), Vec3(x, .085f, 0), Vec3(.019f, 0, 0), Vec3(-x * .22f, .085f, 0), Vec3(0, 0, .024f - .006f * std::fabs(x) / .1f), Vec3(.52f, .40f, .16f) * (i & 1 ? 1.0f : .85f));
    }
}
void spatula(NyPart& p) {
    block(metal(p), Vec3(0, .040f, .004f), Vec3(.036f, 0, 0), Vec3(0, .040f, .004f), Vec3(0, .0001f, -.0015f), kSteel);
    rod(metal(p), Vec3(0, .080f, .008f), Vec3(0, .180f, 0), .004f, .005f, kSteel, 6);
    rod(soft(p), Vec3(0, .180f, 0), Vec3(0, .320f, 0), .010f, .011f, kBlack, 7);
}
void pan(NyPart& p) {
    lathe(metal(p), Vec3(), { { .105f, 0 }, { .132f, .042f }, { .128f, .042f }, { .103f, .006f }, { 0, .006f } }, Vec3(.075f, .075f, .08f), 18);
    rod(soft(p), Vec3(0, .035f, -.128f), Vec3(0, .052f, -.380f), .010f, .013f, kBlack, 7);
    ball(soft(p), Vec3(.03f, .012f, .02f), Vec3(.052f, .010f, .046f), Vec3(.66f, .64f, .56f), 4, 9);        // two eggs
    ball(soft(p), Vec3(-.04f, .012f, -.03f), Vec3(.046f, .010f, .050f), Vec3(.66f, .64f, .56f), 4, 9);
    for (const Vec3& e : { Vec3(.032f, .021f, .022f), Vec3(-.040f, .021f, -.028f) }) ball(soft(p), e, Vec3(.017f, .008f, .017f), Vec3(.66f, .36f, .04f), 3, 7);
}
void tray(NyPart& p) {
    lathe(metal(p), Vec3(), { { .165f, 0 }, { .190f, .014f }, { .186f, .014f }, { .163f, .004f }, { 0, .004f } }, kSteel, 20);
    for (const Vec3& g : { Vec3(-.06f, .054f, .04f), Vec3(.07f, .054f, .02f), Vec3(.0f, .054f, -.08f) }) {
        lathe(soft(p), g, { { .026f, -.050f }, { .032f, .040f } }, Vec3(.50f, .28f, .06f), 9);
        lathe(soft(p), g, { { .032f, .040f }, { .033f, .055f }, { 0, .056f } }, Vec3(.66f, .64f, .56f), 9);
    }
}
void cloth(NyPart& p) {
    block(soft(p), Vec3(0, .006f, 0), Vec3(.095f, 0, .010f), Vec3(0, .006f, 0), Vec3(-.008f, 0, .070f), Vec3(.56f, .54f, .48f));
    block(soft(p), Vec3(.030f, .016f, .012f), Vec3(.050f, .004f, 0), Vec3(0, .006f, 0), Vec3(0, .003f, .045f), Vec3(.60f, .58f, .52f));
}
void carton(NyPart& p) {
    box(soft(p), Vec3(), Vec3(.080f, .105f, .040f), Vec3(.52f, .36f, .08f));
    box(soft(p), Vec3(0, .035f, 0), Vec3(.0808f, .030f, .0408f), Vec3(.46f, .06f, .05f));
    box(soft(p), Vec3(0, -.045f, 0), Vec3(.055f, .035f, .0408f), kWhite);
}
void camera(NyPart& p) {
    box(soft(p), Vec3(), Vec3(.072f, .040f, .017f), kBlack);
    box(metal(p), Vec3(0, .044f, 0), Vec3(.070f, .005f, .016f), kSteel);
    rod(soft(p), Vec3(0, 0, .016f), Vec3(0, 0, .056f), .030f, .027f, kBlack * 1.4f, 12);
    rod(metal(p), Vec3(0, 0, .050f), Vec3(0, 0, .0568f), .021f, .020f, Vec3(.10f, .14f, .22f), 12);
    box(soft(p), Vec3(0, .058f, -.002f), Vec3(.018f, .011f, .014f), kBlack);
}

// A tube bent through points, thin at one end.
void tube(SimpleMeshData& m, const std::vector<Vec3>& at, float r0, float r1, const Vec3& col, int sides) {
    const float n = (float)(at.size() - 1);
    for (size_t i = 0; i + 1 < at.size(); ++i) rod(m, at[i], at[i + 1], lerpf(r0, r1, (float)i / n), lerpf(r0, r1, (float)(i + 1) / n), col, sides);
}
// The long tube along y, the bell in front of it; the mouthpiece at (0, .30, -.115).
void sax(NyPart& p) {
    SimpleMeshData& m = metal(p);
    tube(m, { Vec3(0, .300f, -.085f), Vec3(0, .305f, -.050f), Vec3(0, .290f, -.015f), Vec3(0, .255f, 0) }, .008f, .013f, kBrass, 8);
    rod(soft(p), Vec3(0, .300f, -.118f), Vec3(0, .300f, -.075f), .006f, .011f, kBlack, 8);
    rod(m, Vec3(0, .255f, 0), Vec3(0, -.270f, 0), .014f, .029f, kBrass, 10);
    tube(m, { Vec3(0, -.270f, 0), Vec3(0, -.325f, .022f), Vec3(0, -.345f, .062f), Vec3(0, -.325f, .102f), Vec3(0, -.270f, .122f) }, .029f, .038f, kBrass, 10);
    rod(m, Vec3(0, -.270f, .122f), Vec3(0, -.090f, .140f), .038f, .052f, kBrass, 12);
    rod(m, Vec3(0, -.090f, .140f), Vec3(0, -.035f, .160f), .052f, .084f, kBrass, 14);
    rod(m, Vec3(0, -.0345f, .1602f), Vec3(0, -.0335f, .1606f), .074f, .060f, kBrass * .25f, 14);        // down the bell
    for (int i = 0; i < 9; ++i) { const float y = .20f - .050f * (float)i; rod(m, Vec3(.012f, y, .010f), Vec3(.020f, y, .034f), .011f, .011f, kBrass * 1.25f, 7); }
    beam(m, Vec3(.026f, .18f, .008f), Vec3(.034f, -.24f, .010f), .0025f, kSteel);
}
// Tail at the origin, the neck along z, the strings up.
void violin(NyPart& p) {
    SimpleMeshData& w = wood(p);
    const Vec3 red(.40f, .16f, .05f), top(.50f, .24f, .08f);
    // The outline, half of it: lower bout, waist, upper bout.
    static const float kOut[][2] = { { .00f, .028f }, { .02f, .082f }, { .07f, .103f }, { .13f, .084f }, { .175f, .057f }, { .22f, .056f }, { .27f, .080f }, { .32f, .078f }, { .352f, .030f } };
    const int n = (int)(sizeof(kOut) / sizeof(kOut[0]));
    for (int i = 0; i + 1 < n; ++i) {
        const float z0 = kOut[i][0], z1 = kOut[i + 1][0], x0 = kOut[i][1], x1 = kOut[i + 1][1];
        facing(w, Vec3(0, 1, 0), Vec3(-x0, .018f, z0), Vec3(x0, .018f, z0), Vec3(x1, .018f, z1), Vec3(-x1, .018f, z1), top);
        facing(w, Vec3(0, -1, 0), Vec3(-x0, -.018f, z0), Vec3(x0, -.018f, z0), Vec3(x1, -.018f, z1), Vec3(-x1, -.018f, z1), red);
        for (float s : { -1.0f, 1.0f }) facing(w, Vec3(s * (z1 - z0), 0, -(x1 - x0)), Vec3(s * x0, -.018f, z0), Vec3(s * x1, -.018f, z1), Vec3(s * x1, .018f, z1), Vec3(s * x0, .018f, z0), red);
    }
    facing(w, Vec3(0, 0, -1), Vec3(-.028f, -.018f, 0), Vec3(.028f, -.018f, 0), Vec3(.028f, .018f, 0), Vec3(-.028f, .018f, 0), red);
    block(w, Vec3(0, .010f, .435f), Vec3(.012f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .088f), red);
    block(soft(p), Vec3(0, .034f, .385f), Vec3(.013f, 0, 0), Vec3(0, .004f, .001f), Vec3(0, -.004f, .138f), kBlack);
    block(w, Vec3(0, .032f, .190f), Vec3(.021f, 0, 0), Vec3(0, .015f, 0), Vec3(0, 0, .002f), kPine);
    block(soft(p), Vec3(0, .030f, .070f), Vec3(.014f, 0, 0), Vec3(0, .004f, 0), Vec3(0, .008f, .055f), kBlack);
    ball(soft(p), Vec3(-.050f, .034f, .030f), Vec3(.034f, .012f, .028f), kBlack, 4, 8);                      // for the chin
    rod(w, Vec3(-.014f, .008f, .562f), Vec3(.014f, .008f, .562f), .017f, .017f, red, 9);
    block(w, Vec3(0, .008f, .538f), Vec3(.010f, 0, 0), Vec3(0, .010f, 0), Vec3(0, 0, .022f), red);
    for (int i = 0; i < 4; ++i) {
        beam(metal(p), Vec3(-.009f + .006f * (float)i, .048f, .190f), Vec3(-.006f + .004f * (float)i, .034f, .520f), .0007f, kSteel);
        const float s = i & 1 ? 1.0f : -1.0f;
        rod(soft(p), Vec3(s * .008f, .010f, .528f + .008f * (float)(i / 2)), Vec3(s * .034f, .012f, .530f + .008f * (float)(i / 2)), .003f, .005f, kBlack, 5);
    }
}
// The frog at the origin, the tip far down -z, the hair on the strings' side.
void bow(NyPart& p) {
    rod(wood(p), Vec3(0, .020f, .035f), Vec3(0, .010f, -.330f), .0050f, .0040f, Vec3(.26f, .10f, .04f), 6);
    rod(wood(p), Vec3(0, .010f, -.330f), Vec3(0, .020f, -.690f), .0040f, .0035f, Vec3(.26f, .10f, .04f), 6);
    box(soft(p), Vec3(0, .008f, -.008f), Vec3(.006f, .010f, .020f), kBlack);
    box(soft(p), Vec3(0, .008f, -.690f), Vec3(.004f, .012f, .006f), kWhite);
    box(soft(p), Vec3(0, -.002f, -.350f), Vec3(.005f, .0008f, .335f), kWhite);
}
// On the pavement: two buckets upside down, one the right way up for coins, and the
// crate the drummer sits on. The origin is between the drums.
void buckets(NyPart& p) {
    SimpleMeshData& m = soft(p);
    const Vec3 tone[2] = { kWhite, Vec3(.60f, .30f, .04f) };
    for (int i = 0; i < 2; ++i) {
        const Vec3 c(i ? .165f : -.165f, 0, .02f);
        lathe(m, c, { { .152f, 0 }, { .155f, .012f }, { .148f, .030f }, { .130f, .378f }, { .126f, .385f }, { 0, .385f } }, tone[i], 18);
        for (float y : { .06f, .09f }) lathe(m, c, { { .150f, y }, { .150f, y + .010f } }, tone[i] * .8f, 18);
    }
    lathe(m, Vec3(-.02f, 0, .62f), { { .100f, 0 }, { .118f, .230f }, { .122f, .235f }, { .114f, .235f }, { .098f, .020f }, { 0, .020f } }, Vec3(.10f, .24f, .42f), 16);
    for (int i = 0; i < 7; ++i) drum(metal(p), Vec3(-.02f + .055f * std::sin(2.4f * (float)i), .024f, .62f + .055f * std::cos(2.4f * (float)i)), .013f, .002f, 0, kSteel, 8);
    block(m, Vec3(.01f, .030f, .64f), Vec3(.030f, .006f, .012f), Vec3(0, .001f, 0), Vec3(-.012f, 0, .060f), Vec3(.30f, .40f, .26f));
    const Vec3 blue(.07f, .15f, .30f);
    for (int s = 0; s < 4; ++s) for (float y : { .06f, .19f, .33f }) {
        const Vec3 n = s < 2 ? Vec3(s ? 1.0f : -1.0f, 0, 0) : Vec3(0, 0, s == 2 ? 1.0f : -1.0f), u = cross(Vec3(0, 1, 0), n);
        block(m, Vec3(0, y, -.64f) + n * .165f, u * .18f, Vec3(0, .045f, 0), n * .012f, blue);
    }
    for (float x : { -.165f, .165f }) for (float z : { -.165f, .165f }) box(m, Vec3(x, .187f, -.64f + z), Vec3(.014f, .187f, .014f), blue * .8f);
    box(m, Vec3(0, .366f, -.64f), Vec3(.175f, .008f, .175f), blue * 1.2f);
}
void stick(NyPart& p) {
    rod(wood(p), Vec3(0, -.055f, 0), Vec3(0, .250f, 0), .0075f, .0072f, kPine, 7);
    rod(wood(p), Vec3(0, .250f, 0), Vec3(0, .322f, 0), .0072f, .0035f, kPine, 7);
    ball(wood(p), Vec3(0, .326f, 0), Vec3(.0055f, .0075f, .0055f), kPine, 4, 6);
}
// The middle of the body at the origin, strings to +z, the neck out along -x.
void guitar(NyPart& p) {
    SimpleMeshData& w = wood(p);
    const Vec3 side(.24f, .11f, .05f), top(.56f, .36f, .15f);
    static const float kOut[][2] = { { .235f, .05f }, { .215f, .130f }, { .150f, .180f }, { .070f, .178f }, { .000f, .135f }, { -.060f, .118f }, { -.130f, .135f }, { -.190f, .128f }, { -.232f, .070f } };
    const int n = (int)(sizeof(kOut) / sizeof(kOut[0]));
    const float D = .045f;
    for (int i = 0; i + 1 < n; ++i) {
        const float x0 = kOut[i][0], x1 = kOut[i + 1][0], y0 = kOut[i][1], y1 = kOut[i + 1][1];
        for (float z : { -1.0f, 1.0f }) facing(w, Vec3(0, 0, z), Vec3(x0, -y0, z * D), Vec3(x0, y0, z * D), Vec3(x1, y1, z * D), Vec3(x1, -y1, z * D), z > 0 ? top : side);
        for (float s : { -1.0f, 1.0f }) facing(w, Vec3(y1 - y0, s * (x0 - x1), 0), Vec3(x0, s * y0, -D), Vec3(x1, s * y1, -D), Vec3(x1, s * y1, D), Vec3(x0, s * y0, D), side);
    }
    for (float e : { 0.0f, 1.0f }) { const float x = e > 0 ? kOut[n - 1][0] : kOut[0][0], y = e > 0 ? kOut[n - 1][1] : kOut[0][1]; facing(w, Vec3(e > 0 ? -1.0f : 1.0f, 0, 0), Vec3(x, -y, -D), Vec3(x, y, -D), Vec3(x, y, D), Vec3(x, -y, D), side); }
    rod(soft(p), Vec3(-.055f, 0, D), Vec3(-.055f, 0, D + .0015f), .048f, .048f, kBlack, 16);
    block(soft(p), Vec3(.110f, 0, D + .006f), Vec3(.010f, 0, 0), Vec3(0, .070f, 0), Vec3(0, 0, .006f), kBlack);
    block(w, Vec3(-.400f, 0, .034f), Vec3(.175f, 0, 0), Vec3(0, .024f, 0), Vec3(0, 0, .010f), side);
    block(soft(p), Vec3(-.345f, 0, .0480f), Vec3(.230f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .0035f), kBlack);
    for (int i = 0; i < 8; ++i) box(metal(p), Vec3(-.160f - .052f * (float)i, 0, .0522f), Vec3(.0012f, .025f, .0010f), kSteel);
    block(w, Vec3(-.640f, 0, .026f), Vec3(.070f, 0, .010f), Vec3(0, .034f, 0), Vec3(.001f, 0, -.008f), side);
    for (int i = 0; i < 6; ++i) {
        const float y = -.020f + .008f * (float)i;
        beam(metal(p), Vec3(.110f, y * 1.3f, D + .014f), Vec3(-.585f, y, .054f), .0008f, kSteel);
        rod(metal(p), Vec3(-.605f - .035f * (float)(i % 3), i < 3 ? -.034f : .034f, .024f), Vec3(-.605f - .035f * (float)(i % 3), i < 3 ? -.056f : .056f, .024f), .004f, .007f, kSteel, 6);
    }
}
void ball_(NyPart& p) {
    const Vec3 orange(.52f, .20f, .05f);
    ball(soft(p), Vec3(), Vec3(.12f, .12f, .12f), orange, 9, 14);
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 16; ++i) {
            auto at = [&](int j) { const float a = TWO_PI * (float)j / 16; return k ? Vec3(.1195f * std::sin(a), .1195f * std::cos(a), 0) : Vec3(.1195f * std::sin(a), 0, .1195f * std::cos(a)); };
            beam(soft(p), at(i), at(i + 1), .0022f, kBlack);
        }
}

} // namespace

FolkProps::FolkProps() {
    static void (*const kMake[kFolkProps])(NyPart&) = {
        phone, paper, book, bookFlat, cup, mug, glass, fork, plate, bag, case_, broom, tray, cloth, pan, spatula, scissors, carton,
        sax, violin, bow, buckets, stick, guitar, ball_, umbrella, camera };
    models.resize((size_t)kFolkProps);
    for (int i = 0; i < kFolkProps; ++i) {
        kMake[i](models[(size_t)i].part);
        models[(size_t)i].part.range = 60.0f;
    }
    models[(size_t)FolkProp::Phone].part.lit = true;        // a screen burns by day too
}

} // namespace pm
