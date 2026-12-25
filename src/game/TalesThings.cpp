// TalesThings.cpp - thirty-odd small things, each made of a few boxes and turned rods.
// They are seen from standing height at two to twenty metres: a shape and a colour tell
// what it is, and nothing here is smaller than a finger.
#include "TalesThings.h"

namespace pm {
using namespace nymesh;

namespace {
const Vec3 kPage(.58f, .57f, .51f), kInk(.10f, .10f, .11f), kBrass(.50f, .36f, .10f), kIron(.13f, .13f, .14f), kSteel(.34f, .35f, .37f), kOak(.33f, .21f, .11f), kPine(.46f, .34f, .20f), kRed(.44f, .06f, .05f),
           kGreen(.09f, .24f, .08f), kClay(.42f, .18f, .09f), kCard(.42f, .31f, .19f), kSoil(.07f, .05f, .035f);

SimpleMeshData& matt(NyPart& p) { return p.of(NySkin::Plaster); }
SimpleMeshData& iron(NyPart& p) { return p.of(NySkin::Metal); }
SimpleMeshData& wood(NyPart& p) { return p.of(NySkin::Wood); }
void lines(SimpleMeshData& m, const Vec3& at, float halfWide, float step, int n) {      // writing, on something lying flat
    for (int i = 0; i < n; ++i) box(m, at + Vec3(-.12f * halfWide * (float)(i % 3), 0, step * (float)i), Vec3(halfWide * (1.0f - .12f * (float)(i % 3)), .001f, .004f), kInk * 2.0f);
}

void horn(NyPart& p) {                                 // stood on its bell, as they are never supposed to be
    SimpleMeshData& m = iron(p);
    lathe(m, Vec3(), { { .062f, .0f }, { .048f, .02f }, { .026f, .06f }, { .014f, .13f }, { .011f, .22f }, { .011f, .40f } }, kBrass, 14);
    rod(m, Vec3(0, .40f, 0), Vec3(0, .43f, .05f), .011f, .011f, kBrass);
    rod(m, Vec3(0, .43f, .05f), Vec3(0, .40f, .10f), .011f, .011f, kBrass);
    rod(m, Vec3(0, .40f, .10f), Vec3(0, .16f, .10f), .010f, .010f, kBrass);
    rod(m, Vec3(0, .16f, .10f), Vec3(0, .13f, .05f), .010f, .010f, kBrass);
    for (int i = 0; i < 3; ++i) rod(m, Vec3(0, .22f + .045f * (float)i, .005f), Vec3(0, .22f + .045f * (float)i, .115f), .014f, .014f, kBrass * 1.2f);
    rod(m, Vec3(0, .43f, .03f), Vec3(0, .50f, .03f), .006f, .012f, kSteel);
}
void caseShut(NyPart& p) {
    SimpleMeshData& m = matt(p);
    const Vec3 black(.045f, .042f, .040f);
    box(m, Vec3(0, .10f, 0), Vec3(.26f, .10f, .12f), black);
    box(m, Vec3(0, .12f, 0), Vec3(.263f, .006f, .123f), kIron * 2.0f);
    for (float x : { -.16f, .16f }) box(iron(p), Vec3(x, .115f, .124f), Vec3(.018f, .022f, .005f), kBrass);
    for (float x : { -.05f, .05f }) rod(iron(p), Vec3(x, .10f, .12f), Vec3(x, .10f, .155f), .006f, .006f, kBrass);
    rod(m, Vec3(-.05f, .10f, .155f), Vec3(.05f, .10f, .155f), .010f, .010f, black * 2.0f);
    box(m, Vec3(.10f, .202f, .02f), Vec3(.050f, .001f, .030f), kRed);         // a sticker of a hotel
}
void sheet(NyPart& p) {
    SimpleMeshData& m = matt(p);
    for (int s = -1; s <= 1; s += 2) {
        block(m, Vec3(.108f * (float)s, .012f, 0), Vec3(.105f, .006f * (float)-s, 0), Vec3(0, .003f, 0), Vec3(0, 0, .15f), kPage);
        for (int i = 0; i < 5; ++i) for (int l = 0; l < 4; ++l) box(m, Vec3(.108f * (float)s, .018f, -.115f + .055f * (float)i + .008f * (float)l), Vec3(.088f, .001f, .0012f), kInk * 2.0f);
        for (int i = 0; i < 12; ++i) box(m, Vec3((.030f + .014f * (float)i) * (float)s, .020f, -.108f + .055f * (float)(i * 7 % 5) + .008f * (float)(i % 3)), Vec3(.005f, .001f, .005f), kInk);
    }
}
void letter(NyPart& p) {
    SimpleMeshData& m = matt(p);
    block(m, Vec3(0, .012f, 0), Vec3(.115f, .003f, 0), Vec3(0, .004f, 0), Vec3(0, 0, .080f), kPage * 1.1f);
    lines(m, Vec3(.01f, .018f, .005f), .055f, .018f, 3);
    box(m, Vec3(.085f, .019f, -.050f), Vec3(.016f, .001f, .018f), Vec3(.10f, .20f, .38f));
}
void parcel(NyPart& p) {
    SimpleMeshData& m = matt(p);
    box(m, Vec3(0, .11f, 0), Vec3(.19f, .11f, .14f), kCard);
    box(m, Vec3(0, .11f, 0), Vec3(.008f, .113f, .143f), kPage);
    box(m, Vec3(0, .11f, 0), Vec3(.193f, .113f, .008f), kPage);
    for (float x : { -.03f, .03f }) ball(m, Vec3(x, .232f, 0), Vec3(.030f, .012f, .014f), kPage, 5, 8);
}
void bundle(NyPart& p) {                               // papers in fifties, tied
    SimpleMeshData& m = matt(p);
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(.02f * (float)(i % 2), .055f + .108f * (float)i, .012f * (float)(i % 3));
        box(m, c, Vec3(.19f, .052f, .14f), kPage * (i % 2 ? 1.0f : .92f));
        box(m, c + Vec3(0, .053f, -.09f), Vec3(.15f, .0015f, .020f), kInk);
        box(m, c, Vec3(.006f, .054f, .142f), kOak);
        box(m, c, Vec3(.192f, .054f, .006f), kOak);
    }
}
void crate(NyPart& p) {
    SimpleMeshData& m = wood(p);
    box(m, Vec3(0, .02f, 0), Vec3(.30f, .02f, .21f), kPine * .7f);
    for (int i = 0; i < 3; ++i) {
        const float y = .07f + .105f * (float)i;
        for (float z : { -.20f, .20f }) box(m, Vec3(0, y, z), Vec3(.30f, .040f, .010f), kPine);
        for (float x : { -.29f, .29f }) box(m, Vec3(x, y, 0), Vec3(.010f, .040f, .20f), kPine * .9f);
    }
    for (float x : { -.27f, .27f }) for (float z : { -.18f, .18f }) box(m, Vec3(x, .17f, z), Vec3(.018f, .16f, .018f), kPine * .8f);
    for (int i = 0; i < 8; ++i) box(matt(p), Vec3(-.21f + .06f * (float)i, .20f, .02f * (float)(i % 2)), Vec3(.024f, .05f, .15f), i % 3 ? kCard : kIron * 2.0f);
}
void tin(NyPart& p) {
    SimpleMeshData& m = iron(p);
    const Vec3 blue(.11f, .18f, .26f);
    box(m, Vec3(0, .055f, 0), Vec3(.13f, .055f, .09f), blue);
    box(m, Vec3(0, .098f, 0), Vec3(.134f, .010f, .094f), blue * .7f);
    box(m, Vec3(0, .085f, .095f), Vec3(.014f, .018f, .004f), kSteel);
    beam(m, Vec3(-.05f, .115f, 0), Vec3(-.04f, .145f, 0), .005f, kSteel);
    beam(m, Vec3(.05f, .115f, 0), Vec3(.04f, .145f, 0), .005f, kSteel);
    beam(m, Vec3(-.042f, .145f, 0), Vec3(.042f, .145f, 0), .006f, kSteel);
}
void lamp(NyPart& p) {
    SimpleMeshData& m = iron(p);
    drum(m, Vec3(0, .03f, 0), .085f, .03f, .02f, kRed, 14);
    drum(p.glow, Vec3(0, .15f, 0), .050f, .075f, 0, Vec3(1.0f, .72f, .34f), 12);
    drum(m, Vec3(0, .245f, 0), .062f, .018f, .035f, kRed, 14);
    for (int i = 0; i < 4; ++i) { const float a = TWO_PI * (float)i / 4.0f; rod(m, Vec3(.062f * std::sin(a), .07f, .062f * std::cos(a)), Vec3(.062f * std::sin(a), .235f, .062f * std::cos(a)), .004f, .004f, kIron, 5); }
    for (int i = 0; i < 6; ++i) {
        const float a = PI * (float)i / 6.0f, b = PI * (float)(i + 1) / 6.0f;
        rod(m, Vec3(.075f * std::cos(a), .25f + .10f * std::sin(a), 0), Vec3(.075f * std::cos(b), .25f + .10f * std::sin(b), 0), .004f, .004f, kSteel, 5);
    }
}
void tile(NyPart& p) {                                 // three of them against the wall, one with a letter
    SimpleMeshData& m = matt(p);
    const Vec3 cream(.55f, .51f, .40f), green(.05f, .22f, .16f);
    for (int i = 0; i < 3; ++i) {
        const float x = -.19f + .19f * (float)i;
        block(m, Vec3(x, .088f, .02f), Vec3(.085f, 0, 0), Vec3(0, .084f, -.020f), Vec3(0, .002f, .008f), cream);
        block(m, Vec3(x, .088f, .029f), Vec3(.070f, 0, 0), Vec3(0, .070f, -.0167f), Vec3(0, .0002f, .001f), i == 1 ? green : cream * .9f);
    }
    for (float x : { -.028f, .028f }) beam(m, Vec3(x, .050f, .045f), Vec3(x, .126f, .026f), .007f, cream);
    beam(m, Vec3(-.028f, .088f, .036f), Vec3(.028f, .088f, .036f), .007f, cream);
}
void pot(NyPart& p) {
    SimpleMeshData& m = iron(p);
    lathe(m, Vec3(), { { .15f, .0f }, { .19f, .02f }, { .20f, .26f }, { .21f, .27f } }, kSteel, 20);
    drum(m, Vec3(0, .285f, 0), .205f, .010f, .03f, kSteel * .8f, 20);
    ball(m, Vec3(0, .335f, 0), Vec3(.022f, .018f, .022f), kIron);
    for (float s : { -1.0f, 1.0f }) {
        rod(m, Vec3(.19f * s, .20f, -.05f), Vec3(.25f * s, .20f, -.05f), .008f, .008f, kIron);
        rod(m, Vec3(.19f * s, .20f, .05f), Vec3(.25f * s, .20f, .05f), .008f, .008f, kIron);
        rod(m, Vec3(.25f * s, .20f, -.055f), Vec3(.25f * s, .20f, .055f), .010f, .010f, kIron);
    }
    box(matt(p), Vec3(0, .15f, .205f), Vec3(.09f, .11f, .006f), Vec3(.50f, .48f, .44f));        // the towel
    box(matt(p), Vec3(0, .08f, .212f), Vec3(.09f, .012f, .002f), kRed);
}
void basket(NyPart& p) {
    SimpleMeshData& m = wood(p);
    lathe(m, Vec3(), { { .13f, .0f }, { .17f, .06f }, { .20f, .16f }, { .21f, .17f } }, kPine, 14);
    for (float y : { .05f, .11f }) rod(m, Vec3(0, y, 0), Vec3(0, y + .012f, 0), .180f + .2f * (y - .05f), .182f + .2f * (y - .05f), kPine * .7f, 14);
    for (int i = 0; i < 8; ++i) {
        const float a = PI * (float)i / 8.0f, b = PI * (float)(i + 1) / 8.0f;
        rod(m, Vec3(.20f * std::cos(a), .17f + .19f * std::sin(a), 0), Vec3(.20f * std::cos(b), .17f + .19f * std::sin(b), 0), .010f, .010f, kPine * .8f, 6);
    }
    const Vec3 fruit[] = { kRed, Vec3(.48f, .24f, .03f), kGreen * 1.6f };
    for (int i = 0; i < 7; ++i) ball(matt(p), Vec3(.11f * std::sin((float)i * .9f), .175f, .11f * std::cos((float)i * .9f)) * (i == 6 ? 0.0f : 1.0f) + Vec3(0, i == 6 ? .20f : 0.0f, 0), Vec3(.045f, .042f, .045f), fruit[i % 3], 6, 9);
}
void sack(NyPart& p) {
    SimpleMeshData& m = matt(p);
    lathe(m, Vec3(), { { .15f, .0f }, { .20f, .07f }, { .19f, .24f }, { .13f, .38f }, { .055f, .43f }, { .09f, .50f }, { .06f, .51f } }, kCard, 12);
    rod(m, Vec3(0, .425f, 0), Vec3(0, .445f, 0), .062f, .062f, kPage, 10);
    box(m, Vec3(0, .18f, .19f), Vec3(.07f, .05f, .008f), kInk * 2.0f);
}
void seeds(NyPart& p) {                                // packets, standing in a tray
    box(wood(p), Vec3(0, .03f, 0), Vec3(.18f, .03f, .10f), kPine * .8f);
    const Vec3 c[] = { kRed, Vec3(.52f, .36f, .05f), kGreen * 1.8f, Vec3(.30f, .10f, .30f), Vec3(.48f, .24f, .03f) };
    for (int i = 0; i < 5; ++i) {
        const Vec3 at(-.13f + .065f * (float)i, .105f, .02f * (float)(i % 2));
        block(matt(p), at, Vec3(.028f, 0, 0), Vec3(0, .050f, -.012f), Vec3(0, .001f, .004f), kPage);
        ball(matt(p), at + Vec3(0, .005f, .008f), Vec3(.018f, .022f, .004f), c[i], 5, 8);
    }
}
void hive(NyPart& p) {
    SimpleMeshData& m = wood(p);
    const Vec3 white(.56f, .56f, .52f);
    for (float x : { -.19f, .19f }) for (float z : { -.15f, .15f }) box(m, Vec3(x, .10f, z), Vec3(.025f, .10f, .025f), kPine * .7f);
    for (int i = 0; i < 3; ++i) box(m, Vec3(0, .29f + .19f * (float)i, 0), Vec3(.235f, .092f, .19f), i == 1 ? Vec3(.50f, .38f, .10f) : white);
    box(m, Vec3(0, .79f, 0), Vec3(.26f, .025f, .215f), kSteel);
    box(m, Vec3(0, .215f, .195f), Vec3(.12f, .010f, .006f), kInk);
    box(m, Vec3(0, .195f, .24f), Vec3(.15f, .008f, .05f), kPine);
    for (int i = 0; i < 9; ++i) ball(matt(p), Vec3(.21f * std::sin((float)i * 2.4f), .28f + .06f * (float)i, .24f + .05f * std::cos((float)i * 1.7f)), Vec3(.008f, .007f, .010f), Vec3(.36f, .22f, .03f), 4, 6);
}
void jar(NyPart& p) {
    SimpleMeshData& m = matt(p);
    lathe(m, Vec3(), { { .060f, .0f }, { .068f, .015f }, { .068f, .13f }, { .050f, .155f }, { .050f, .165f } }, Vec3(.40f, .10f, .04f), 14);
    drum(iron(p), Vec3(0, .176f, 0), .055f, .012f, 0, kBrass, 14);
    box(m, Vec3(0, .075f, .067f), Vec3(.036f, .026f, .004f), kPage);
    lines(m, Vec3(0, .10f, 0), .001f, .001f, 1);
}
void pizza(NyPart& p) {                                // six boxes, the top one ajar
    SimpleMeshData& m = matt(p);
    for (int i = 0; i < 5; ++i) box(m, Vec3(.006f * (float)(i % 3), .022f + .044f * (float)i, .005f * (float)(i % 2)), Vec3(.20f, .020f, .20f), kPage * (i % 2 ? .95f : 1.05f));
    box(m, Vec3(0, .236f, 0), Vec3(.20f, .012f, .20f), kPage);
    drum(m, Vec3(0, .252f, 0), .175f, .005f, 0, Vec3(.50f, .30f, .11f), 20);
    drum(m, Vec3(0, .256f, 0), .155f, .005f, 0, Vec3(.52f, .16f, .05f), 20);
    for (int i = 0; i < 7; ++i) drum(m, Vec3(.095f * std::sin((float)i * .9f), .261f, .095f * std::cos((float)i * .9f)), .022f, .003f, 0, i % 2 ? Vec3(.36f, .05f, .04f) : Vec3(.60f, .56f, .46f), 8);
    block(m, Vec3(0, .40f, -.255f), Vec3(.20f, 0, 0), Vec3(0, .18f, -.055f), Vec3(0, .002f, .006f), kPage);
}
void carton(NyPart& p) {
    SimpleMeshData& m = matt(p);
    box(m, Vec3(0, .15f, 0), Vec3(.21f, .15f, .16f), kCard);
    box(m, Vec3(0, .302f, 0), Vec3(.035f, .002f, .16f), kPine * 1.2f);
    for (float x : { -1.0f, 1.0f }) block(m, Vec3(.28f * x, .29f, 0), Vec3(.075f, -.030f * x, 0), Vec3(0, .003f, 0), Vec3(0, 0, .155f), kCard * .9f);
    box(m, Vec3(-.09f, .16f, .162f), Vec3(.055f, .040f, .002f), kPage);
}
void bicycle(NyPart& p) {
    SimpleMeshData& m = iron(p);
    const Vec3 paint(.40f, .09f, .05f);
    auto wheel = [&](float z) {
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
            rod(m, Vec3(0, .34f + .32f * std::cos(a), z + .32f * std::sin(a)), Vec3(0, .34f + .32f * std::cos(b), z + .32f * std::sin(b)), .016f, .016f, kIron * .6f, 5);
            if (i % 2 == 0) rod(m, Vec3(0, .34f, z), Vec3(0, .34f + .31f * std::cos(a), z + .31f * std::sin(a)), .002f, .002f, kSteel, 3);
        }
    };
    wheel(-.52f); wheel(.52f);
    const Vec3 crank(0, .30f, -.06f), seat(0, .84f, -.22f), head(0, .82f, .34f), rear(0, .34f, -.52f), front(0, .34f, .52f);
    rod(m, crank, seat, .015f, .015f, paint); rod(m, seat - Vec3(0, .08f, -.02f), head, .015f, .015f, paint); rod(m, crank, head - Vec3(0, .10f, -.03f), .017f, .017f, paint);
    rod(m, crank, rear, .011f, .011f, paint); rod(m, seat - Vec3(0, .10f, -.02f), rear, .010f, .010f, paint); rod(m, head + Vec3(0, .10f, -.03f), front, .013f, .013f, paint);
    rod(m, Vec3(-.24f, .95f, .27f), Vec3(.24f, .95f, .27f), .012f, .012f, kSteel);
    rod(m, Vec3(-.035f, .30f, -.06f), Vec3(.035f, .30f, -.06f), .085f, .085f, kSteel, 12);
    ball(matt(p), Vec3(0, .88f, -.24f), Vec3(.065f, .030f, .12f), kInk, 5, 9);
    box(matt(p), Vec3(0, .80f, .60f), Vec3(.15f, .11f, .11f), kPine);
    rod(m, Vec3(0, .30f, -.05f), Vec3(-.22f, .01f, -.10f), .008f, .008f, kSteel);
}
void bell(NyPart& p) {
    SimpleMeshData& m = iron(p);
    for (float x : { -.26f, .26f }) { box(wood(p), Vec3(x, .30f, 0), Vec3(.03f, .30f, .04f), kOak); box(wood(p), Vec3(x, .03f, 0), Vec3(.04f, .03f, .17f), kOak * .8f); }
    box(wood(p), Vec3(0, .61f, 0), Vec3(.30f, .03f, .045f), kOak);
    lathe(m, Vec3(0, .20f, 0), { { .175f, .0f }, { .165f, .02f }, { .120f, .10f }, { .098f, .22f }, { .085f, .28f }, { .030f, .32f }, { .025f, .37f } }, kBrass, 18);
    rod(m, Vec3(0, .33f, 0), Vec3(0, .17f, 0), .007f, .007f, kIron);
    ball(m, Vec3(0, .16f, 0), Vec3(.026f, .030f, .026f), kIron);
    rod(matt(p), Vec3(0, .14f, 0), Vec3(.02f, .02f, .02f), .008f, .012f, kPage);
}
void hat(NyPart& p) {
    SimpleMeshData& m = matt(p);
    const Vec3 felt(.10f, .085f, .07f);
    lathe(m, Vec3(), { { .165f, .012f }, { .170f, .020f }, { .105f, .018f }, { .098f, .075f }, { .085f, .125f }, { .030f, .118f } }, felt, 18);
    rod(m, Vec3(0, .022f, 0), Vec3(0, .050f, 0), .109f, .106f, kRed * .6f, 18);
}
void dress(NyPart& p) {                                // on a dressmaker's stand
    SimpleMeshData& m = matt(p);
    const Vec3 silk(.30f, .05f, .12f);
    drum(wood(p), Vec3(0, .02f, 0), .17f, .02f, .02f, kOak, 12);
    rod(wood(p), Vec3(0, .03f, 0), Vec3(0, .60f, 0), .016f, .016f, kOak);
    lathe(m, Vec3(), { { .30f, .28f }, { .26f, .50f }, { .20f, .78f }, { .125f, 1.00f }, { .135f, 1.12f }, { .165f, 1.24f }, { .150f, 1.36f }, { .055f, 1.43f }, { .040f, 1.48f } }, silk, 16);
    rod(m, Vec3(0, .985f, 0), Vec3(0, 1.02f, 0), .131f, .131f, kBrass, 16);
    ball(wood(p), Vec3(0, 1.50f, 0), Vec3(.030f, .035f, .030f), kOak);
    for (float x : { -.155f, .155f }) ball(m, Vec3(x, 1.35f, 0), Vec3(.055f, .060f, .060f), silk * 1.2f, 6, 9);
}
void notebook(NyPart& p) {
    SimpleMeshData& m = matt(p);
    box(m, Vec3(0, .012f, 0), Vec3(.085f, .012f, .120f), Vec3(.055f, .12f, .10f));
    box(m, Vec3(.004f, .013f, 0), Vec3(.084f, .009f, .117f), kPage);
    box(m, Vec3(.05f, .012f, 0), Vec3(.004f, .0135f, .121f), kRed);
    box(m, Vec3(-.01f, .025f, -.05f), Vec3(.045f, .001f, .025f), kPage);
    rod(m, Vec3(.11f, .008f, -.07f), Vec3(.12f, .008f, .08f), .005f, .005f, Vec3(.50f, .34f, .05f), 6);
}
void key(NyPart& p) {                                  // on a hook board, or nobody would ever see it
    box(wood(p), Vec3(0, .09f, -.012f), Vec3(.10f, .09f, .012f), kOak);
    rod(iron(p), Vec3(0, .145f, 0), Vec3(0, .145f, .025f), .004f, .004f, kIron, 5);
    for (int i = 0; i < 10; ++i) {
        const float a = TWO_PI * (float)i / 10.0f, b = TWO_PI * (float)(i + 1) / 10.0f;
        rod(iron(p), Vec3(.020f * std::sin(a), .125f + .020f * std::cos(a), .014f), Vec3(.020f * std::sin(b), .125f + .020f * std::cos(b), .014f), .004f, .004f, kBrass, 5);
    }
    rod(iron(p), Vec3(0, .105f, .014f), Vec3(0, .035f, .014f), .005f, .005f, kBrass, 6);
    for (float y : { .040f, .055f }) box(iron(p), Vec3(.012f, y, .014f), Vec3(.010f, .005f, .003f), kBrass);
}
void radio(NyPart& p) {
    box(wood(p), Vec3(0, .11f, 0), Vec3(.18f, .11f, .08f), kOak);
    for (int i = 0; i < 6; ++i) box(matt(p), Vec3(-.06f, .055f + .022f * (float)i, .081f), Vec3(.085f, .006f, .003f), kPage * .8f);
    box(p.glow, Vec3(.105f, .150f, .081f), Vec3(.045f, .018f, .003f), Vec3(1.0f, .62f, .24f));
    for (float x : { .080f, .130f }) rod(iron(p), Vec3(x, .070f, .08f), Vec3(x, .070f, .100f), .017f, .015f, kBrass, 12);
    rod(iron(p), Vec3(.15f, .22f, -.05f), Vec3(.28f, .52f, -.07f), .003f, .002f, kSteel, 5);
}
void plaque(NyPart& p) {                               // at the height of the eyes, on a post of its own
    rod(iron(p), Vec3(0, 0, 0), Vec3(0, 1.10f, 0), .022f, .022f, kIron);
    drum(iron(p), Vec3(0, .015f, 0), .12f, .015f, .01f, kIron, 12);
    block(iron(p), Vec3(0, 1.20f, .02f), Vec3(.24f, 0, 0), Vec3(0, .15f, -.05f), Vec3(0, .004f, .012f), kBrass);
    for (int i = 0; i < 4; ++i) block(matt(p), Vec3(0, 1.285f - .056f * (float)i, .008f + .0187f * (float)i), Vec3(i == 0 ? .16f : .19f - .02f * (float)(i % 2), 0, 0), Vec3(0, i == 0 ? .013f : .006f, i == 0 ? -.0043f : -.002f), Vec3(0, 0, .003f), kInk);
}
void poster(NyPart& p) {                               // on an easel
    for (float x : { -.26f, .26f }) rod(wood(p), Vec3(x, 0, .10f), Vec3(x * .5f, 1.55f, -.06f), .014f, .014f, kOak);
    rod(wood(p), Vec3(0, 0, -.42f), Vec3(0, 1.45f, -.06f), .013f, .013f, kOak);
    const Vec3 up(0, .42f, -.043f);
    block(matt(p), Vec3(0, .98f, .045f), Vec3(.29f, 0, 0), up, Vec3(0, .001f, .006f), kPage * 1.05f);
    block(matt(p), Vec3(0, 1.26f, .026f), Vec3(.24f, 0, 0), up * .10f, Vec3(0, 0, .002f), kRed);
    block(matt(p), Vec3(0, 1.00f, .053f), Vec3(.20f, 0, 0), up * .40f, Vec3(0, 0, .002f), Vec3(.08f, .16f, .28f));
    ball(matt(p), Vec3(0, 1.02f, .058f), Vec3(.085f, .085f, .010f), Vec3(.56f, .42f, .12f), 7, 14);
    for (int i = 0; i < 3; ++i) block(matt(p), Vec3(0, .75f - .045f * (float)i, .078f + .0046f * (float)i), Vec3(.18f - .03f * (float)i, 0, 0), up * .022f, Vec3(0, 0, .002f), kInk);
}
void board(NyPart& p) {                                // chess, on a small table, in the middle of a game
    box(wood(p), Vec3(0, .70f, 0), Vec3(.33f, .020f, .33f), kOak);
    for (float x : { -.28f, .28f }) for (float z : { -.28f, .28f }) box(wood(p), Vec3(x, .34f, z), Vec3(.022f, .34f, .022f), kOak * .8f);
    const Vec3 lightSq(.52f, .45f, .32f), darkSq(.15f, .08f, .045f);
    for (int r = 0; r < 8; ++r) for (int c = 0; c < 8; ++c) box(matt(p), Vec3(-.21f + .06f * (float)c, .723f, -.21f + .06f * (float)r), Vec3(.030f, .003f, .030f), (r + c) % 2 ? darkSq : lightSq);
    const int men[][3] = { { 0, 0, 2 }, { 4, 0, 3 }, { 7, 0, 2 }, { 1, 1, 1 }, { 2, 1, 1 }, { 5, 2, 1 }, { 3, 3, 1 }, { 6, 1, 1 }, { 2, 2, 2 }, { 4, 4, -1 }, { 3, 5, -2 }, { 0, 6, -1 }, { 1, 6, -1 }, { 5, 6, -1 }, { 6, 6, -1 }, { 6, 7, -3 }, { 5, 7, -2 } };
    for (const auto& m : men) {
        const float h = .030f + .014f * (float)std::abs(m[2]);
        lathe(matt(p), Vec3(-.21f + .06f * (float)m[0], .726f, -.21f + .06f * (float)m[1]), { { .017f, .0f }, { .010f, .012f }, { .007f, h * .75f }, { .012f, h * .85f }, { .004f, h + .012f } }, m[2] > 0 ? lightSq * 1.15f : darkSq * .6f, 7);
    }
}
void planter(NyPart& p) {
    SimpleMeshData& m = wood(p);
    box(m, Vec3(0, .20f, 0), Vec3(.50f, .20f, .22f), kPine * .8f);
    for (float y : { .13f, .27f }) box(m, Vec3(0, y, 0), Vec3(.502f, .004f, .222f), kOak * .5f);
    box(matt(p), Vec3(0, .395f, 0), Vec3(.47f, .012f, .19f), kSoil);
    for (int i = 0; i < 9; ++i) {
        const Vec3 at(-.40f + .10f * (float)i, .40f, .07f * (float)(i % 3 - 1));
        const float h = .16f + .05f * (float)(i * 5 % 4);
        rod(matt(p), at, at + Vec3(.01f, h, 0), .006f, .004f, kGreen, 5);
        for (int l = 0; l < 3; ++l) ball(matt(p), at + Vec3(.040f * std::sin(2.1f * (float)(l + i)), h * (.45f + .25f * (float)l), .040f * std::cos(2.1f * (float)(l + i))), Vec3(.045f, .016f, .036f), kGreen * (1.0f + .25f * (float)l), 5, 8);
        if (i % 2) ball(matt(p), at + Vec3(.03f, h * .6f, .05f), Vec3(.026f, .026f, .026f), kRed, 6, 8);
    }
}
void table(NyPart& p) {                                // laid, for more than were asked
    box(wood(p), Vec3(0, .73f, 0), Vec3(.85f, .020f, .40f), kOak);
    box(matt(p), Vec3(0, .753f, 0), Vec3(.86f, .004f, .30f), kPage);
    for (float x : { -.75f, .75f }) for (float z : { -.32f, .32f }) box(wood(p), Vec3(x, .355f, z), Vec3(.028f, .355f, .028f), kOak * .8f);
    for (int i = 0; i < 6; ++i) {
        const Vec3 at(-.55f + .55f * (float)(i % 3), .762f, i < 3 ? -.20f : .20f);
        drum(matt(p), at, .10f, .005f, 0, Vec3(.60f, .60f, .57f), 14);
        rod(p.of(NySkin::Metal), at + Vec3(.14f, 0, -.06f), at + Vec3(.14f, .006f, .06f), .005f, .005f, kSteel, 4);
        lathe(matt(p), at + Vec3(-.14f, -.005f, 0), { { .022f, .0f }, { .030f, .085f }, { .026f, .087f } }, Vec3(.30f, .40f, .42f), 8);
    }
    lathe(matt(p), Vec3(.27f, .757f, 0), { { .035f, .0f }, { .037f, .13f }, { .013f, .19f }, { .013f, .24f } }, Vec3(.05f, .12f, .05f), 10);
    ball(matt(p), Vec3(-.27f, .80f, 0), Vec3(.14f, .045f, .055f), Vec3(.42f, .25f, .10f), 6, 10);
}
void stand(NyPart& p) {                                // one selling counter with a striped cloth over it
    box(wood(p), Vec3(0, .48f, 0), Vec3(.70f, .48f, .32f), kPine * .75f);
    box(wood(p), Vec3(0, .975f, .03f), Vec3(.76f, .018f, .38f), kOak);
    for (float x : { -.70f, .70f }) for (float z : { -.30f, .30f }) rod(wood(p), Vec3(x, .95f, z), Vec3(x, z > 0 ? 2.02f : 2.26f, z), .016f, .016f, kOak);
    for (int i = 0; i < 8; ++i) block(matt(p), Vec3(-.70f + .20f * (float)i, 2.12f, .04f), Vec3(.10f, 0, 0), Vec3(0, .006f, .002f), Vec3(0, -.155f, .44f), i % 2 ? kPage : kRed);
    box(matt(p), Vec3(0, .62f, .323f), Vec3(.42f, .13f, .004f), kPage);
    for (int i = 0; i < 2; ++i) box(matt(p), Vec3(0, .67f - .09f * (float)i, .328f), Vec3(.32f - .08f * (float)i, .018f, .003f), kInk);
}
void chairs(NyPart& p) {                               // two, turned a little to each other
    SimpleMeshData& m = wood(p);
    for (float s : { -1.0f, 1.0f }) {
        const Quat q = Quat::rotY(-.45f * s);
        const Vec3 at(.42f * s, 0, 0), x = rotate(q, Vec3(1, 0, 0)), z = rotate(q, Vec3(0, 0, 1));
        block(m, at + Vec3(0, .45f, 0), x * .20f, Vec3(0, .016f, 0), z * .20f, kOak);
        for (float a : { -.17f, .17f }) for (float b : { -.17f, .17f }) rod(m, at + x * a + z * b, at + x * a + z * b + Vec3(0, b < 0 ? .92f : .44f, 0), .015f, .015f, kOak * .85f, 6);
        for (float y : { .62f, .74f, .87f }) block(m, at + z * -.17f + Vec3(0, y, 0), x * .18f, Vec3(0, .028f, 0), z * .010f, kOak);
    }
}
void flowers(NyPart& p) {
    lathe(iron(p), Vec3(), { { .07f, .0f }, { .10f, .20f }, { .11f, .22f } }, kSteel, 12);
    const Vec3 c[] = { Vec3(.56f, .10f, .16f), Vec3(.58f, .44f, .06f), Vec3(.58f, .56f, .52f), Vec3(.34f, .14f, .42f) };
    for (int i = 0; i < 11; ++i) {
        const float a = 2.4f * (float)i, r = .035f + .012f * (float)(i % 5);
        const Vec3 top(r * 2.0f * std::sin(a), .38f + .030f * (float)(i * 3 % 5), r * 2.0f * std::cos(a));
        rod(matt(p), Vec3(r * .6f * std::sin(a), .17f, r * .6f * std::cos(a)), top, .004f, .004f, kGreen, 4);
        ball(matt(p), top, Vec3(.034f, .026f, .034f), c[i % 4], 5, 8);
        ball(matt(p), top + Vec3(0, .020f, 0), Vec3(.012f, .010f, .012f), Vec3(.45f, .30f, .04f), 4, 6);
    }
}
// Over somebody with a tale to tell: a folded page, lit, so that it is neither the
// story's clock nor the shop's sign.
void marker(NyPart& p) {
    const Vec3 warm(1.0f, .80f, .46f);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 at(.075f * s, .16f, 0), x(.070f, 0, .022f * s);
        block(iron(p), at, x, Vec3(0, .10f, 0), Vec3(-.002f * s, 0, .006f), Vec3(.05f, .055f, .075f));
        for (float y : { .055f, .265f }) beam(p.glow, at + Vec3(0, y - .16f, 0) - x, at + Vec3(0, y - .16f, 0) + x, .007f, warm);
        beam(p.glow, at + x * s - Vec3(0, .105f, 0), at + x * s + Vec3(0, .105f, 0), .007f, warm);
        for (int i = 0; i < 3; ++i) beam(p.glow, at - x * .65f + Vec3(0, .045f - .045f * (float)i, 0), at + x * (i == 2 ? .1f : .65f) + Vec3(0, .045f - .045f * (float)i, 0), .0085f, warm);
    }
    beam(p.glow, Vec3(0, .055f, 0), Vec3(0, .265f, 0), .007f, warm);
}
}

void taleModel(TaleThing t, NyPart& out) {
    static void (*const make[kTaleThings])(NyPart&) = { nullptr, caseShut, horn, sheet, letter, parcel, bundle, crate, tin, lamp, tile, pot, basket, sack, seeds, hive, jar, pizza, carton, bicycle, bell, hat, dress,
                                                       notebook, key, radio, plaque, poster, board, planter, table, stand, chairs, flowers, marker };
    const int i = (int)t;
    if (i > 0 && i < kTaleThings) make[i](out);
    out.range = t == TaleThing::Marker ? 160.0f : t >= TaleThing::Plaque || t == TaleThing::Bicycle || t == TaleThing::Hive ? 120.0f : 70.0f;
}

} // namespace pm
