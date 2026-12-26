// NyPlayThings.cpp - what the player holds, steers or plays with, each in its own space.
#include "NyHarbourBoats.h"
#include "NyPlay.h"

namespace pm {
namespace nyplay {
using namespace nykit;
namespace {
const Vec3 kChrome(.58f, .60f, .62f), kBlack(.03f, .03f, .033f), kSeat(.60f, .56f, .46f), kNavy(.05f, .11f, .26f), kWood(.42f, .28f, .15f);
}

NyPart motorBoat() {
    NyPart p;
    nyharbour::Hull h{ 6.2f, 2.2f, .42f, 1.12f, .84f, .74f };
    h.fullBow = 2.0f; h.fullStern = 7; h.transom = .86f; h.rake = 0; h.bulwark = .42f;
    h.side = Vec3(.66f, .66f, .63f); h.below = kNavy; h.deck = Vec3(.50f, .48f, .42f);
    nyharbour::hull(p, h, 12);
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& s = p.of(NySkin::Plaster);
    // A stripe and a rubbing strake along the side, a bow rail.
    for (float k : { -1.0f, 1.0f })
        for (int i = 0; i < 12; ++i) {
            const float a = -.98f + 1.78f * (float)i / 12, b = -.98f + 1.78f * (float)(i + 1) / 12;
            auto on = [&](float t, float y, float off) { return Vec3(k * (h.halfAt(t) + off), h.sheerAt(t) - y, t * 3.1f + h.rake * std::pow(std::max(t, 0.0f), 4.0f)); };
            beam(m, on(a, .03f, .015f), on(b, .03f, .015f), .030f, kBlack * 1.6f);
            if (a > .25f) {
                beam(m, on(a, -.30f, -.10f), on(b, -.30f, -.10f), .014f, kChrome);
                if (i % 2) beam(m, on(a, 0, -.08f), on(a, -.30f, -.10f), .012f, kChrome);
            }
        }
    block(p.of(NySkin::Metal), Vec3(0, .54f, 3.10f), Vec3(.085f, 0, 0), Vec3(0, .60f, .05f), Vec3(0, 0, .06f), h.side * .9f);    // the stem
    // The console with its wheel, gauges and a raked screen; a bench behind it, a locker before.
    const Vec3 c(0, .42f, -.15f);
    box(s, c + Vec3(0, .32f, .10f), Vec3(.40f, .32f, .24f), h.side);
    block(s, c + Vec3(0, .70f, .02f), Vec3(.40f, 0, 0), Vec3(0, .02f, .02f), Vec3(0, .05f, -.17f), kNavy);
    for (float x : { -.24f, 0.0f, .24f }) lathe(m, c + Vec3(x, .73f, .05f), { { .055f, 0 }, { .05f, .02f }, { 0, .02f } }, kBlack, 10);
    facing(m, Vec3(0, .4f, 1), c + Vec3(-.42f, .64f, .34f), c + Vec3(.42f, .64f, .34f), c + Vec3(.36f, 1.12f, .14f), c + Vec3(-.36f, 1.12f, .14f), Vec3(.06f, .09f, .11f));
    facing(m, Vec3(0, -.4f, -1), c + Vec3(-.42f, .64f, .33f), c + Vec3(.42f, .64f, .33f), c + Vec3(.36f, 1.12f, .13f), c + Vec3(-.36f, 1.12f, .13f), Vec3(.06f, .09f, .11f));
    beam(m, c + Vec3(-.38f, 1.13f, .135f), c + Vec3(.38f, 1.13f, .135f), .014f, kChrome);
    for (int i = 0; i < 12; ++i) {
        auto rim = [&](int k) { const float a = TWO_PI * (float)k / 12; return c + Vec3(.17f * std::sin(a), .62f + .15f * std::cos(a), -.24f + .06f * std::cos(a)); };
        beam(m, rim(i), rim(i + 1), .012f, kBlack);
        if (i % 4 == 0) beam(m, rim(i), c + Vec3(0, .60f, -.20f), .008f, kChrome);
    }
    box(s, c + Vec3(0, .22f, -.95f), Vec3(.46f, .22f, .20f), h.side);
    block(s, c + Vec3(0, .47f, -.95f), Vec3(.46f, 0, 0), kUp * .04f, Vec3(0, 0, .21f), kSeat);
    block(s, c + Vec3(0, .72f, -1.17f), Vec3(.46f, 0, 0), Vec3(0, .16f, -.03f), Vec3(0, 0, .03f), kSeat);
    block(s, c + Vec3(0, .18f, 1.35f), Vec3(.44f, 0, 0), kUp * .17f, Vec3(0, 0, .38f), kSeat);
    box(s, Vec3(0, .55f, -2.72f), Vec3(.80f, .14f, .20f), h.side);                       // the engine well
    block(m, Vec3(0, .62f, -3.13f), Vec3(.17f, 0, 0), kUp * .20f, Vec3(0, 0, .05f), kBlack * 2);
    for (float k : { -1.0f, 1.0f }) {
        box(m, Vec3(k * .92f, .80f, -2.2f), Vec3(.03f, .02f, .10f), kChrome);            // cleats
        ball(p.glow, Vec3(k * (h.halfAt(.80f) - .10f), h.sheerAt(.80f) + .30f, 2.48f + h.rake * .41f), Vec3(.035f, .035f, .05f), k < 0 ? Vec3(.75f, .06f, .04f) : Vec3(.05f, .6f, .16f), 4, 6);
    }
    rod(m, Vec3(.55f, .74f, -2.85f), Vec3(.55f, 1.75f, -2.85f), .013f, .011f, kChrome, 6);
    ball(p.glow, Vec3(.55f, 1.78f, -2.85f), Vec3(.04f, .04f, .04f), Vec3(.8f, .78f, .7f), 4, 6);
    return p;
}
NyPart outboard() {
    NyPart p;                                                                          // turns about the bracket's pin, at the origin
    SimpleMeshData& m = p.of(NySkin::Metal);
    ball(m, Vec3(0, .42f, -.20f), Vec3(.17f, .22f, .27f), kBlack * 1.6f, 7, 10);
    block(m, Vec3(0, .40f, -.20f), Vec3(.172f, 0, 0), kUp * .018f, Vec3(0, 0, .20f), Vec3(.50f, .08f, .05f));
    rod(m, Vec3(0, .28f, -.20f), Vec3(0, -.72f, -.24f), .085f, .055f, kBlack * 2, 8);
    block(m, Vec3(0, -.60f, -.32f), Vec3(.14f, 0, 0), kUp * .012f, Vec3(0, 0, .17f), kBlack * 2);
    rod(m, Vec3(0, -.76f, -.08f), Vec3(0, -.76f, -.42f), .045f, .06f, kBlack * 2, 8);
    block(m, Vec3(0, -.92f, -.22f), Vec3(.012f, 0, 0), kUp * .12f, Vec3(0, -.03f, .07f), kBlack * 2);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3;
        const Vec3 o(std::sin(a), std::cos(a), 0), t = cross(o, Vec3(0, 0, 1));
        block(m, Vec3(0, -.76f, -.45f) + o * .10f, o * .09f, t * .05f + Vec3(0, 0, .03f), cross(o, normalize(t * .05f + Vec3(0, 0, .03f))) * .006f, kChrome);
    }
    beam(m, Vec3(0, .30f, .02f), Vec3(0, .02f, .02f), .05f, kBlack * 2);
    return p;
}
NyPart oar() {
    NyPart p;                                                                          // +x from the rowlock
    SimpleMeshData& w = p.of(NySkin::Wood);
    rod(w, Vec3(-.44f, .10f, 0), Vec3(1.25f, -.30f, 0), .022f, .020f, kWood * 1.5f, 7);
    rod(w, Vec3(-.62f, .143f, 0), Vec3(-.44f, .10f, 0), .017f, .017f, kWood, 6);
    block(w, Vec3(1.49f, -.357f, 0), Vec3(.26f, -.0612f, 0), Vec3(.0153f, .065f, 0), Vec3(0, 0, .010f), kWood * 1.5f);
    block(w, Vec3(1.68f, -.402f, 0), Vec3(.05f, -.0118f, 0), Vec3(.0155f, .066f, 0), Vec3(0, 0, .011f), Vec3(.52f, .10f, .07f));
    rod(p.of(NySkin::Chrome), Vec3(-.03f, .008f, 0), Vec3(.03f, -.007f, 0), .030f, .030f, kChrome * .7f, 8);
    return p;
}

NyPart basketball() {
    NyPart p;
    const Vec3 hide(.56f, .22f, .06f);
    ball(p.of(NySkin::Plaster), Vec3(), Vec3(.12f, .12f, .12f), hide, 10, 16);
    // Eight panels: two circles through the poles, one round the middle, two bowed seams.
    SimpleMeshData& m = p.of(NySkin::Metal);
    const int n = 20;
    for (int k = 0; k < 5; ++k)
        for (int i = 0; i < n; ++i) {
            auto at = [&](int j) {
                const float a = TWO_PI * (float)j / n, c = std::cos(a), s = std::sin(a);
                Vec3 v = k == 0 ? Vec3(c, s, 0) : k == 1 ? Vec3(0, s, c) : k == 2 ? Vec3(c, 0, s) : normalize(Vec3((k == 3 ? 1.0f : -1.0f) * (.62f - .18f * c * c), .85f * s, .85f * c));
                return v * .1205f;
            };
            beam(m, at(i), at(i + 1), .0022f, kBlack);
        }
    return p;
}
NyPart handball() {
    NyPart p;
    ball(p.of(NySkin::Plaster), Vec3(), Vec3(.026f, .026f, .026f), Vec3(.10f, .22f, .52f), 6, 10);
    return p;
}
NyPart hoopNet() {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 cord(.66f, .66f, .62f);
    static const float r[5] = { .232f, .196f, .166f, .148f, .150f }, y[5] = { 0, -.11f, -.22f, -.33f, -.43f };
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 12; ++i) {
            auto at = [&](int row, float k) { const float a = TWO_PI * (k + .5f * (float)(row & 1)) / 12; return Vec3(r[row] * std::sin(a), y[row], r[row] * std::cos(a)); };
            for (float side : { 0.0f, (j & 1) ? 1.0f : -1.0f }) beam(m, at(j, (float)i), at(j + 1, (float)i + side), .0035f, cord);
        }
    return p;
}

NyPart chessPiece(int kind, bool white) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 c = white ? Vec3(.66f, .60f, .46f) : Vec3(.07f, .045f, .035f);
    const int n = 12;
    const std::vector<Ring> foot = { { .034f, 0 }, { .034f, .008f }, { .026f, .014f } };
    auto turned = [&](std::vector<Ring> up) { std::vector<Ring> all = foot; all.insert(all.end(), up.begin(), up.end()); lathe(m, Vec3(), all, c, n); };
    switch (kind) {
    case 1:                                                                            // pawn
        turned({ { .013f, .030f }, { .011f, .050f }, { .020f, .056f }, { .010f, .060f } });
        ball(m, Vec3(0, .070f, 0), Vec3(.016f, .016f, .016f), c, 6, 10);
        break;
    case 2: {                                                                          // knight: a horse's head cut from the board, seen from the side
        turned({ { .020f, .026f }, { .021f, .034f }, { 0, .034f } });
        // Up the mane and down the face, a pair at each height: behind, before, half as thick as it is there.
        static const float cut[8][4] = { { .032f, -.017f, .018f, .013f }, { .048f, -.021f, .010f, .011f }, { .062f, -.021f, .012f, .0105f }, { .072f, -.018f, .028f, .010f },
                                         { .082f, -.014f, .033f, .009f }, { .091f, -.010f, .020f, .008f }, { .099f, -.007f, .009f, .006f }, { .108f, -.004f, .000f, .002f } };
        for (int i = 0; i < 7; ++i) {
            const float *a = cut[i], *b = cut[i + 1];
            auto on = [&](const float* q, int side, float s) { return Vec3(s * q[3], q[0], q[1 + side]); };
            for (float s : { -1.0f, 1.0f }) facing(m, Vec3(s, 0, 0), on(a, 0, s), on(a, 1, s), on(b, 1, s), on(b, 0, s), c);
            facing(m, Vec3(0, 0, -1), on(a, 0, -1), on(a, 0, 1), on(b, 0, 1), on(b, 0, -1), c * .85f);
            facing(m, Vec3(0, b[2] > a[2] ? -.7f : .7f, 1), on(a, 1, -1), on(a, 1, 1), on(b, 1, 1), on(b, 1, -1), c);
        }
        facing(m, kUp, Vec3(-.002f, .108f, -.004f), Vec3(.002f, .108f, -.004f), Vec3(.002f, .108f, 0), Vec3(-.002f, .108f, 0), c);
        break;
    }
    case 3:                                                                            // bishop, its mitre cut
        turned({ { .013f, .034f }, { .011f, .064f }, { .020f, .070f }, { .012f, .075f }, { .018f, .086f }, { .014f, .100f }, { .004f, .110f } });
        ball(m, Vec3(0, .114f, 0), Vec3(.006f, .006f, .006f), c, 4, 7);
        block(m, Vec3(.012f, .096f, 0), Vec3(.007f, .007f, 0), Vec3(-.001f, .001f, 0), Vec3(0, 0, .013f), c * .35f + Vec3(.02f, .02f, .02f));
        break;
    case 4:                                                                            // rook and its battlements
        turned({ { .019f, .024f }, { .017f, .062f }, { .024f, .068f }, { .024f, .074f }, { 0, .074f } });
        for (int i = 0; i < 6; ++i) { const Vec3 o = heading(TWO_PI * (float)i / 6); block(m, o * .019f + kUp * .080f, cross(kUp, o) * .006f, kUp * .007f, o * .005f, c); }
        break;
    case 5:                                                                            // queen
        turned({ { .016f, .034f }, { .012f, .082f }, { .022f, .089f }, { .013f, .094f }, { .023f, .118f }, { .015f, .118f }, { 0, .112f } });
        for (int i = 0; i < 8; ++i) ball(m, heading(TWO_PI * (float)i / 8) * .020f + kUp * .120f, Vec3(.004f, .005f, .004f), c, 3, 5);
        ball(m, Vec3(0, .121f, 0), Vec3(.007f, .008f, .007f), c, 4, 7);
        break;
    case 6:                                                                            // king
        turned({ { .017f, .034f }, { .013f, .088f }, { .023f, .095f }, { .014f, .100f }, { .022f, .124f }, { .010f, .131f }, { 0, .132f } });
        box(m, Vec3(0, .145f, 0), Vec3(.003f, .014f, .003f), c);
        box(m, Vec3(0, .147f, 0), Vec3(.009f, .003f, .0029f), c);
        break;
    default:                                                                           // draughts: a man, or two for a king
        for (int k = 0; k < (kind == 8 ? 2 : 1); ++k)
            lathe(m, kUp * (.014f * (float)k), { { .036f, 0 }, { .038f, .003f }, { .038f, .010f }, { .035f, .013f }, { .026f, .013f }, { .024f, .010f }, { 0, .010f } }, white ? c : Vec3(.30f, .05f, .035f), 16);
    }
    return p;
}

NyPart poolBall(int n) {
    NyPart p;
    static const Vec3 paint[9] = { Vec3(.72f, .70f, .64f), Vec3(.74f, .52f, .04f), Vec3(.04f, .10f, .42f), Vec3(.58f, .05f, .035f), Vec3(.18f, .06f, .30f),
                                   Vec3(.74f, .26f, .03f), Vec3(.03f, .26f, .10f), Vec3(.28f, .04f, .04f), Vec3(.025f, .025f, .028f) };
    const float r = .0286f;
    const bool stripe = n > 8;
    const Vec3 c = paint[n > 8 ? n - 8 : n];
    SimpleMeshData& m = p.of(NySkin::Plaster);
    ball(m, Vec3(), Vec3(r, r, r), stripe ? paint[0] : c, 8, 14);
    // A stripe is a band just proud of the ball; the number's disc looks up.
    if (stripe) lathe(m, Vec3(), { { r * .88f, -r * .52f }, { r * 1.005f, -r * .26f }, { r * 1.03f, 0 }, { r * 1.005f, r * .26f }, { r * .88f, r * .52f } }, c, 16);
    if (n > 0) {
        lathe(m, Vec3(0, r * .93f, 0), { { r * .42f, 0 }, { r * .40f, r * .085f }, { 0, r * .10f } }, paint[0], 10);
        const char label[3] = { n > 9 ? '1' : (char)('0' + n), n > 9 ? (char)('0' + n - 10) : 0, 0 };
        NyPart flat;
        text(flat.of(NySkin::Enamel), Vec3(0, -.0045f, 0), Vec3(0, 0, 1), .009f, label, kBlack);
        Mat4 lie;                                                                      // face up
        lie.m[1][1] = 0; lie.m[1][2] = 1; lie.m[2][2] = 0; lie.m[2][1] = 1; lie.m[0][0] = -1; lie.m[3][1] = r * 1.035f;
        append(p, flat, lie);
    }
    return p;
}
NyPart cue() {
    NyPart p;
    SimpleMeshData& w = p.of(NySkin::Wood);
    rod(p.of(NySkin::Plaster), Vec3(0, 0, 0), Vec3(0, 0, -.008f), .006f, .0065f, Vec3(.10f, .22f, .44f), 8);
    rod(p.of(NySkin::Plaster), Vec3(0, 0, -.008f), Vec3(0, 0, -.030f), .0065f, .0065f, Vec3(.68f, .66f, .58f), 8);
    rod(w, Vec3(0, 0, -.030f), Vec3(0, 0, -.76f), .0065f, .0105f, kWood * 1.6f, 8);
    rod(w, Vec3(0, 0, -.76f), Vec3(0, 0, -1.40f), .0105f, .0150f, Vec3(.16f, .06f, .03f), 8);
    rod(p.of(NySkin::Chrome), Vec3(0, 0, -.752f), Vec3(0, 0, -.770f), .0112f, .0112f, kChrome, 8);
    return p;
}
NyPart dart() {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    rod(m, Vec3(0, 0, 0), Vec3(0, 0, -.030f), .0006f, .0012f, kChrome, 5);
    rod(m, Vec3(0, 0, -.030f), Vec3(0, 0, -.080f), .0036f, .0032f, Vec3(.50f, .36f, .12f), 7);
    rod(m, Vec3(0, 0, -.080f), Vec3(0, 0, -.125f), .0016f, .0016f, kBlack * 2, 5);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i;
        const Vec3 o(std::sin(a), std::cos(a), 0);
        block(p.of(NySkin::Plaster), Vec3(0, 0, -.142f) + o * .009f, o * .008f, cross(o, Vec3(0, 0, 1)) * .0005f, Vec3(0, 0, .018f), Vec3(.56f, .07f, .05f));
    }
    return p;
}
NyPart rodPart() {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    rod(p.of(NySkin::Wood), Vec3(0, 0, -.28f), Vec3(0, 0, .16f), .014f, .012f, Vec3(.52f, .38f, .24f), 8);
    rod(m, Vec3(0, 0, .16f), Vec3(0, 0, 2.4f), .007f, .0022f, Vec3(.07f, .10f, .08f), 7);
    for (float z : { .60f, 1.05f, 1.45f, 1.80f, 2.12f, 2.38f })
        for (int i = 0; i < 6; ++i) {
            auto at = [&](int k) { const float a = TWO_PI * (float)k / 6, r = .016f - .004f * z; return Vec3(r * std::sin(a), -.018f + .003f * z + r * std::cos(a), z); };
            beam(m, at(i), at(i + 1), .0014f, kChrome);
        }
    rod(m, Vec3(-.030f, -.055f, .05f), Vec3(.030f, -.055f, .05f), .034f, .034f, kBlack * 2, 12);       // the reel, its foot, its handle
    beam(m, Vec3(0, -.030f, .05f), Vec3(0, 0, .05f), .006f, kChrome);
    beam(m, Vec3(.034f, -.055f, .05f), Vec3(.040f, -.055f, .11f), .004f, kChrome);
    rod(m, Vec3(.038f, -.055f, .11f), Vec3(.070f, -.055f, .11f), .007f, .008f, kBlack * 2, 7);
    return p;
}
NyPart fishFloat() {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    lathe(m, Vec3(), { { .004f, -.10f }, { .012f, -.05f }, { .030f, -.01f }, { .032f, .01f } }, Vec3(.68f, .68f, .64f), 10);
    lathe(m, Vec3(), { { .032f, .01f }, { .026f, .035f }, { .005f, .055f }, { .004f, .14f }, { 0, .14f } }, Vec3(.66f, .08f, .04f), 10);
    return p;
}
}
} // namespace pm
