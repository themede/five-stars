// The models of IncidentsThings.h. Small ones are a few boxes, because a wallet is seen
// for a moment; what one stands beside for a minute (a cart, a cradle, a booth) has its
// jars, its ropes and its curtain.
#include "IncidentsThings.h"
#include "../world/NyHarbourKit.h"
#include "../world/NyStreetKit.h"
#include <cmath>

namespace pm {
using namespace nymesh;
using nykit::rnd;
using nykit::pick;
using nykit::text;
namespace {
namespace ink = nystreet::ink;
const Vec3 kLeather(.24f, .11f, .055f), kPaper(.68f, .66f, .58f), kBrass(.55f, .40f, .13f), kCanvas(.46f, .41f, .30f), kSkin(.50f, .33f, .24f);

SimpleMeshData& pl(NyPart& p) { return p.of(NySkin::Plaster); }
SimpleMeshData& wd(NyPart& p) { return p.of(NySkin::Wood); }
SimpleMeshData& mt(NyPart& p) { return p.of(NySkin::Metal); }

// A thin sheet with two faces, for whatever is paper or cloth.
void sheet(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, d - a), Vec3(0, 1, 0));
    facing(m, n, a, b, c, d, col);
    facing(m, -n, a, b, c, d, col * .85f);
}
// A bent bar through some points: handles, hoops, tubes.
void bar(SimpleMeshData& m, const std::vector<Vec3>& p, float r, const Vec3& col, int sides = 5) { for (size_t i = 1; i < p.size(); ++i) rod(m, p[i - 1], p[i], r, r, col, sides); }
std::vector<Vec3> arc(const Vec3& c, const Vec3& x, const Vec3& y, float from, float to, int n) {
    std::vector<Vec3> p;
    for (int i = 0; i <= n; ++i) { const float a = lerpf(from, to, (float)i / (float)n); p.push_back(c + x * std::cos(a) + y * std::sin(a)); }
    return p;
}
// A wheel standing in the yz plane, with spokes when it is a light one.
void wheel(NyPart& p, const Vec3& c, float r, float thick, const Vec3& rim, int spokes) {
    rod(mt(p), c - Vec3(thick, 0, 0), c + Vec3(thick, 0, 0), r * .16f, r * .16f, ink::steel, 8);
    bar(pl(p), arc(c, Vec3(0, 0, r), Vec3(0, r, 0), 0, TWO_PI, 14), thick, ink::black, 5);
    for (int i = 0; i < spokes; ++i) { const float a = PI * (float)i / (float)spokes; const Vec3 d(0, r * std::sin(a), r * std::cos(a)); beam(mt(p), c - d, c + d, .006f, rim); }
}
void legs(SimpleMeshData& m, float hx, float hz, float high, float half, const Vec3& col) {
    for (float x : { -hx, hx }) for (float z : { -hz, hz }) beam(m, Vec3(x, 0, z), Vec3(x, high, z), half, col);
}

// ---- carried -------------------------------------------------------------------------------------
void handBag(NyPart& p) {
    block(pl(p), Vec3(0, 0, 0), Vec3(.055f, 0, 0), Vec3(0, .11f, 0), Vec3(0, 0, .16f), Vec3(.42f, .06f, .07f));
    block(pl(p), Vec3(.004f, .055f, 0), Vec3(.058f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, .163f), Vec3(.34f, .045f, .055f));
    box(mt(p), Vec3(.066f, .02f, 0), Vec3(.006f, .012f, .02f), kBrass);
    for (float x : { -.03f, .03f }) bar(pl(p), arc(Vec3(x, .10f, 0), Vec3(0, 0, .10f), Vec3(0, .15f, 0), 0, PI, 8), .008f, Vec3(.30f, .04f, .05f));
}
void guitarCase(NyPart& p) {
    // Upright along y, the neck up. Two bouts and a waist.
    std::vector<Vec3> o;
    auto lobe = [&](float y, float r, float h) { for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12; o.push_back(Vec3(r * std::cos(a), y + h * std::sin(a), 0)); } };
    lobe(-.32f, .22f, .22f); lobe(-.02f, .165f, .17f);
    for (int k = 0; k < 2; ++k) for (int i = 0; i < 12; ++i) {
        const Vec3 c(0, k ? -.02f : -.32f, 0), a = o[(size_t)(k * 12 + i)], b = o[(size_t)(k * 12 + (i + 1) % 12)], z(0, 0, .065f);
        facing(pl(p), (a + b) * .5f - c, a - z, b - z, b + z, a + z, kLeather * .6f);
        for (float s : { -1.0f, 1.0f }) tri(pl(p), Vec3(0, 0, s), c + z * (s * (1.0f + .02f * (float)k)), a + z * s, b + z * s, kLeather);
    }
    block(pl(p), Vec3(0, .38f, 0), Vec3(.06f, 0, 0), Vec3(0, .27f, 0), Vec3(0, 0, .045f), kLeather);
    bar(pl(p), arc(Vec3(.24f, -.18f, 0), Vec3(.03f, 0, 0), Vec3(0, .08f, 0), -HALF_PI, HALF_PI, 5), .011f, ink::black);
    for (float y : { -.42f, -.1f, .25f }) box(mt(p), Vec3(y > 0 ? .065f : .2f, y, 0), Vec3(.012f, .02f, .03f), kBrass);
}
void wallet(NyPart& p) {
    box(pl(p), Vec3(0, .012f, 0), Vec3(.055f, .012f, .045f), kLeather);
    block(pl(p), Vec3(0, .035f, -.03f), Vec3(.054f, 0, 0), Vec3(0, .025f, -.016f), Vec3(0, .003f, .005f), kLeather * 1.2f);
    sheet(pl(p), Vec3(-.05f, .026f, .05f), Vec3(.045f, .026f, .055f), Vec3(.045f, .03f, -.01f), Vec3(-.05f, .03f, -.01f), Vec3(.24f, .36f, .22f));
}
void paperBag(NyPart& p) {
    block(pl(p), Vec3(0, 0, 0), Vec3(.13f, 0, 0), Vec3(0, .17f, 0), Vec3(0, 0, .08f), ink::card);
    rod(pl(p), Vec3(-.05f, .1f, 0), Vec3(-.09f, .36f, .02f), .032f, .024f, Vec3(.50f, .30f, .12f), 7);          // a loaf
    ball(pl(p), Vec3(.05f, .19f, .01f), Vec3(.04f, .04f, .04f), Vec3(.52f, .08f, .05f), 4, 7);
    ball(pl(p), Vec3(.0f, .185f, -.03f), Vec3(.04f, .04f, .04f), Vec3(.28f, .42f, .08f), 4, 7);
}
void parcel(NyPart& p) {
    block(pl(p), Vec3(), Vec3(.19f, 0, 0), Vec3(0, .12f, 0), Vec3(0, 0, .14f), ink::card);
    block(pl(p), Vec3(), Vec3(.192f, 0, 0), Vec3(0, .122f, 0), Vec3(0, 0, .012f), Vec3(.60f, .50f, .30f));
    block(pl(p), Vec3(), Vec3(.012f, 0, 0), Vec3(0, .122f, 0), Vec3(0, 0, .142f), Vec3(.60f, .50f, .30f));
    facing(pl(p), Vec3(0, 1, 0), Vec3(.04f, .126f, .03f), Vec3(.15f, .126f, .03f), Vec3(.15f, .126f, .11f), Vec3(.04f, .126f, .11f), kPaper);
}
void teddy(NyPart& p) {
    const Vec3 fur(.40f, .24f, .11f), pale(.55f, .40f, .24f);
    ball(pl(p), Vec3(0, 0, 0), Vec3(.07f, .085f, .06f), fur, 5, 8);
    ball(pl(p), Vec3(0, .125f, 0), Vec3(.062f, .058f, .056f), fur, 5, 8);
    ball(pl(p), Vec3(0, .112f, .05f), Vec3(.026f, .02f, .02f), pale, 4, 6);
    for (float s : { -1.0f, 1.0f }) {
        ball(pl(p), Vec3(s * .05f, .175f, 0), Vec3(.022f, .022f, .012f), fur, 4, 6);
        rod(pl(p), Vec3(s * .06f, .05f, .01f), Vec3(s * .12f, -.01f, .04f), .024f, .02f, fur, 6);
        rod(pl(p), Vec3(s * .035f, -.06f, .01f), Vec3(s * .055f, -.10f, .09f), .028f, .026f, fur, 6);
        ball(pl(p), Vec3(s * .022f, .135f, .052f), Vec3(.006f, .006f, .005f), ink::black, 3, 5);
    }
    for (float s : { -1.0f, 1.0f }) tri(pl(p), Vec3(0, 0, 1), Vec3(0, .065f, .064f), Vec3(s * .04f, .085f, .066f), Vec3(s * .04f, .045f, .066f), ink::red);
}
void paperSheet(NyPart& p) {
    // Curled a little, so that it catches the light however it lies.
    for (int i = 0; i < 4; ++i) {
        const float z0 = -.145f + .0725f * (float)i, z1 = z0 + .0725f;
        auto y = [](float z) { return .012f + .9f * z * z; };
        sheet(pl(p), Vec3(-.105f, y(z0), z0), Vec3(.105f, y(z0), z0), Vec3(.105f, y(z1), z1), Vec3(-.105f, y(z1), z1), kPaper);
        for (int k = 0; k < 2; ++k) { const float z = lerpf(z0, z1, .3f + .45f * (float)k); facing(pl(p), Vec3(0, 1, 0), Vec3(-.08f, y(z) + .004f, z - .006f), Vec3(.075f, y(z) + .004f, z - .006f), Vec3(.075f, y(z) + .004f, z + .006f), Vec3(-.08f, y(z) + .004f, z + .006f), Vec3(.16f, .16f, .20f)); }
    }
}
void keyRing(NyPart& p) {
    bar(mt(p), arc(Vec3(0, .012f, 0), Vec3(.02f, 0, 0), Vec3(0, 0, .02f), 0, TWO_PI, 8), .003f, ink::zinc);
    for (int i = 0; i < 3; ++i) { const float a = -.5f + .5f * (float)i; const Vec3 d(std::sin(a), 0, std::cos(a)); rod(mt(p), d * .02f + Vec3(0, .01f, 0), d * .075f + Vec3(0, .008f, 0), .006f, .004f, i == 1 ? kBrass : ink::zinc, 4); }
    ball(pl(p), Vec3(0, .014f, -.04f), Vec3(.018f, .012f, .018f), ink::red, 4, 7);
}
void ringBox(NyPart& p) {
    box(pl(p), Vec3(0, .018f, 0), Vec3(.028f, .018f, .028f), Vec3(.08f, .10f, .30f));
    block(pl(p), Vec3(0, .052f, -.032f), Vec3(.028f, 0, 0), Vec3(0, .026f, -.008f), Vec3(0, .004f, .010f), Vec3(.08f, .10f, .30f));
    bar(mt(p), arc(Vec3(0, .04f, .002f), Vec3(.011f, 0, 0), Vec3(0, .011f, 0), 0, TWO_PI, 8), .0025f, kBrass);
    ball(p.glow, Vec3(0, .054f, .002f), Vec3(.005f, .005f, .005f), Vec3(.75f, .85f, 1.0f), 3, 5);
}
void soupPot(NyPart& p) {
    lathe(mt(p), Vec3(0, -.10f, 0), { { .12f, 0 }, { .135f, .02f }, { .135f, .18f } }, ink::zinc, 14);
    lathe(mt(p), Vec3(0, -.10f, 0), { { .142f, .18f }, { .13f, .20f }, { .05f, .225f }, { .02f, .225f }, { .025f, .25f }, { 0, .26f } }, ink::zinc * .8f, 14);
    for (float s : { -1.0f, 1.0f }) bar(mt(p), arc(Vec3(s * .135f, .04f, 0), Vec3(s * .045f, 0, 0), Vec3(0, 0, .05f), -HALF_PI, HALF_PI, 5), .009f, ink::black);
    sheet(pl(p), Vec3(-.10f, .015f, .137f), Vec3(.10f, .015f, .137f), Vec3(.12f, -.13f, .14f), Vec3(-.11f, -.12f, .14f), Vec3(.60f, .14f, .12f));      // the cloth it is held with
}
void cakeBox(NyPart& p) {
    block(pl(p), Vec3(0, -.02f, 0), Vec3(.18f, 0, 0), Vec3(0, .015f, 0), Vec3(0, 0, .18f), kPaper);
    lathe(pl(p), Vec3(0, -.005f, 0), { { .15f, 0 }, { .15f, .09f }, { .11f, .092f }, { .11f, .16f }, { 0, .162f } }, Vec3(.66f, .46f, .48f), 18);
    for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12; ball(pl(p), Vec3(.13f * std::cos(a), .092f, .13f * std::sin(a)), Vec3(.017f, .015f, .017f), kPaper, 3, 6); }
    for (int i = 0; i < 7; ++i) {
        const float a = TWO_PI * (float)i / 7;
        const Vec3 c(.075f * std::cos(a), .155f, .075f * std::sin(a));
        rod(pl(p), c, c + Vec3(0, .06f, 0), .005f, .005f, i % 2 ? ink::sky : ink::yellow, 5);
        ball(p.glow, c + Vec3(0, .072f, 0), Vec3(.006f, .012f, .006f), Vec3(1.0f, .7f, .25f), 3, 5);
    }
}
void sprayCan(NyPart& p) {
    lathe(mt(p), Vec3(0, -.09f, 0), { { .032f, 0 }, { .032f, .15f }, { .02f, .165f }, { .014f, .165f }, { .014f, .185f }, { 0, .187f } }, Vec3(.55f, .10f, .38f), 10);
}
void bouquet(NyPart& p) {
    lathe(pl(p), Vec3(0, -.16f, 0), { { .018f, 0 }, { .10f, .24f } }, kPaper, 9);
    uint32_t s = 5;
    for (int i = 0; i < 15; ++i) {
        const float a = 2.4f * (float)i, r = .026f * std::sqrt((float)i);
        const Vec3 c(r * std::cos(a), .13f - .5f * r + pick(s, -.015f, .015f), r * std::sin(a));
        ball(pl(p), c, Vec3(.026f, .022f, .026f), i % 3 ? Vec3(.58f, .07f, .10f) : Vec3(.66f, .60f, .50f), 4, 6);
        if (i % 3 == 0) sheet(pl(p), c + Vec3(0, -.03f, 0), c + Vec3(.03f, -.02f, .02f), c * 1.5f + Vec3(0, -.02f, 0), c * 1.3f + Vec3(0, -.05f, 0), ink::leaf);
    }
}
void suitcase(NyPart& p) {
    block(pl(p), Vec3(), Vec3(.09f, 0, 0), Vec3(0, .21f, 0), Vec3(0, 0, .30f), Vec3(.30f, .17f, .08f));
    for (float z : { -.18f, .18f }) block(pl(p), Vec3(0, 0, z), Vec3(.093f, 0, 0), Vec3(0, .213f, 0), Vec3(0, 0, .02f), kLeather * .7f);
    bar(pl(p), arc(Vec3(0, .21f, 0), Vec3(0, 0, .08f), Vec3(0, .05f, 0), 0, PI, 6), .012f, kLeather * .6f);
    for (float y : { -.21f, .21f }) for (float z : { -.30f, .30f }) ball(mt(p), Vec3(0, y * .97f, z * .98f), Vec3(.092f, .022f, .022f), kBrass, 3, 6);
    facing(pl(p), Vec3(1, 0, 0), Vec3(.093f, -.12f, -.10f), Vec3(.093f, -.10f, .02f), Vec3(.093f, .02f, 0), Vec3(.093f, 0, -.12f), ink::sky);       // a sticker of some hotel
}
void blanket(NyPart& p) {
    for (int i = 0; i < 4; ++i) block(pl(p), Vec3(.004f * (float)(i % 2), -.05f + .034f * (float)i, 0), Vec3(.20f, 0, 0), Vec3(0, .016f, 0), Vec3(0, 0, .15f), i % 2 ? Vec3(.46f, .12f, .10f) : Vec3(.12f, .16f, .30f));
}
void puppet(NyPart& p) {
    // A crocodile for the hand, in a red waistcoat: origin in the fist.
    const Vec3 green(.12f, .36f, .10f);
    lathe(pl(p), Vec3(0, -.06f, 0), { { .055f, 0 }, { .05f, .14f }, { .03f, .20f } }, ink::red, 9);
    block(pl(p), Vec3(0, .20f, .10f), Vec3(.04f, 0, 0), Vec3(0, .018f, .01f), Vec3(0, .03f, .13f), green);
    block(pl(p), Vec3(0, .145f, .09f), Vec3(.038f, 0, 0), Vec3(0, .014f, .004f), Vec3(0, -.03f, .11f), green * .9f);
    for (float s : { -1.0f, 1.0f }) {
        ball(pl(p), Vec3(s * .022f, .232f, .02f), Vec3(.016f, .018f, .016f), ink::white, 4, 6);
        ball(pl(p), Vec3(s * .024f, .236f, .034f), Vec3(.006f, .008f, .005f), ink::black, 3, 5);
        rod(pl(p), Vec3(s * .05f, .05f, 0), Vec3(s * .12f, .08f, .05f), .018f, .014f, green, 6);
        for (int i = 0; i < 4; ++i) tri(pl(p), Vec3(s, 0, 0), Vec3(s * .038f, .188f + .006f * (float)i, .06f + .04f * (float)i), Vec3(s * .038f, .19f + .006f * (float)i, .09f + .04f * (float)i), Vec3(s * .038f, .165f, .075f + .04f * (float)i), ink::white);
    }
}

// ---- in the street ---------------------------------------------------------------------------------
void hotDogCart(NyPart& p) {
    block(mt(p), Vec3(0, .66f, 0), Vec3(.80f, 0, 0), Vec3(0, .30f, 0), Vec3(0, 0, .36f), ink::zinc);
    block(mt(p), Vec3(0, .975f, 0), Vec3(.86f, 0, 0), Vec3(0, .015f, 0), Vec3(0, 0, .42f), ink::steel);
    for (float x : { -.45f, .0f, .45f }) block(mt(p), Vec3(x, 1.0f, -.05f), Vec3(.19f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .22f), ink::zinc * 1.2f);
    for (int i = 0; i < 8; ++i) rod(pl(p), Vec3(-.58f + .035f * (float)i, 1.03f, -.2f), Vec3(-.58f + .035f * (float)i, 1.03f, .06f), .014f, .014f, Vec3(.50f, .16f, .08f), 5);
    for (int i = 0; i < 2; ++i) lathe(pl(p), Vec3(.66f + .10f * (float)i, .99f, .22f), { { .034f, 0 }, { .034f, .13f }, { .008f, .19f } }, i ? ink::red : ink::yellow, 8);
    for (float z : { -.40f, .40f }) wheel(p, Vec3(.36f, .30f, z * 0.0f) + Vec3(0, 0, z), .30f, .02f, ink::zinc, 5);
    beam(mt(p), Vec3(-.62f, 0, .3f), Vec3(-.62f, .4f, .3f), .02f, ink::steel); beam(mt(p), Vec3(-.62f, 0, -.3f), Vec3(-.62f, .4f, -.3f), .02f, ink::steel);
    bar(mt(p), { Vec3(-.80f, .86f, -.3f), Vec3(-1.05f, .95f, -.3f), Vec3(-1.05f, .95f, .3f), Vec3(-.80f, .86f, .3f) }, .016f, ink::steel);
    rod(mt(p), Vec3(.1f, .98f, -.34f), Vec3(.1f, 2.15f, -.34f), .018f, .018f, ink::zinc, 6);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8, b = TWO_PI * (float)(i + 1) / 8;
        const Vec3 c(.1f, 2.38f, -.34f), u = c + Vec3(1.05f * std::cos(a), -.34f, 1.05f * std::sin(a)), v = c + Vec3(1.05f * std::cos(b), -.34f, 1.05f * std::sin(b)), col = i % 2 ? ink::yellow : ink::blue * 1.4f;
        tri(pl(p), Vec3(0, 1, 0) + (u + v - c * 2.0f) * .3f, c, u, v, col);
        tri(pl(p), Vec3(0, -1, 0), c, u, v, col * .7f);
        sheet(pl(p), u, v, v - Vec3(0, .12f, 0), u - Vec3(0, .12f, 0), col);
    }
    for (float s : { -1.0f, 1.0f }) { facing(pl(p), Vec3(0, 0, s), Vec3(-.6f, .50f, s * .366f), Vec3(.6f, .50f, s * .366f), Vec3(.6f, .84f, s * .366f), Vec3(-.6f, .84f, s * .366f), ink::yellow); text(pl(p), Vec3(0, .58f, s * .371f), Vec3(0, 0, s), .17f, "HOT DOGS", ink::red); }
}
void cafeTable(NyPart& p) {
    rod(mt(p), Vec3(0, .02f, 0), Vec3(0, .72f, 0), .03f, .03f, ink::iron, 8);
    lathe(mt(p), Vec3(), { { .24f, 0 }, { .22f, .02f }, { .04f, .05f } }, ink::iron, 12);
    lathe(pl(p), Vec3(0, .72f, 0), { { .36f, 0 }, { .36f, .025f }, { 0, .026f } }, ink::cream, 18);
    lathe(pl(p), Vec3(-.10f, .748f, .06f), { { .09f, 0 }, { .13f, .015f }, { .09f, .010f }, { 0, .010f } }, ink::white, 14);
    block(pl(p), Vec3(-.10f, .785f, .06f), Vec3(.07f, 0, .02f), Vec3(0, .025f, 0), Vec3(-.01f, 0, .04f), Vec3(.50f, .32f, .13f));
    lathe(pl(p), Vec3(.16f, .748f, -.08f), { { .028f, 0 }, { .036f, .11f } }, Vec3(.40f, .52f, .56f), 10);
    lathe(pl(p), Vec3(.06f, .748f, -.20f), { { .02f, 0 }, { .02f, .10f }, { .006f, .14f } }, ink::red, 8);
}
void crate(NyPart& p, const Vec3& c, float yaw, float tip, const Vec3& load, uint32_t& s) {
    const Mat4 at = nykit::pose(c, yaw, tip);
    auto P = [&](float x, float y, float z) { return transformPoint(at, Vec3(x, y, z)); };
    auto D = [&](float x, float y, float z) { return P(x, y, z) - P(0, 0, 0); };
    for (int k = 0; k < 3; ++k) for (float q : { -1.0f, 1.0f }) {
        const float y = .045f + .09f * (float)k;
        block(wd(p), P(0, y, q * .19f), D(.29f, 0, 0), D(0, .034f, 0), D(0, 0, .008f), ink::ply);
        block(wd(p), P(q * .285f, y, 0), D(.008f, 0, 0), D(0, .034f, 0), D(0, 0, .19f), ink::ply * .9f);
    }
    block(wd(p), P(0, .012f, 0), D(.28f, 0, 0), D(0, .01f, 0), D(0, 0, .18f), ink::wood);
    for (int i = 0; i < 12; ++i) ball(pl(p), P(-.21f + .14f * (float)(i % 4) + pick(s, -.01f, .01f), .24f, -.12f + .12f * (float)(i / 4)), Vec3(.062f, .058f, .062f), load * pick(s, .85f, 1.15f), 4, 6);
}
void crateStack(NyPart& p) {
    uint32_t s = 17;
    const Vec3 c[4] = { { .55f, .10f, .05f }, { .62f, .34f, .04f }, { .30f, .44f, .08f }, { .60f, .50f, .10f } };
    crate(p, Vec3(-.31f, 0, 0), .03f, 0, c[0], s); crate(p, Vec3(.31f, 0, 0), -.04f, 0, c[1], s);
    crate(p, Vec3(-.30f, .29f, .01f), -.05f, 0, c[2], s); crate(p, Vec3(.32f, .29f, 0), .02f, 0, c[3], s);
}
void cratesDown(NyPart& p) {
    uint32_t s = 29;
    crate(p, Vec3(-.35f, 0, 0), .4f, 0, Vec3(.55f, .10f, .05f), s);
    crate(p, Vec3(.45f, .20f, .1f), -.7f, 1.45f, Vec3(.62f, .34f, .04f), s);
    for (int i = 0; i < 22; ++i) { const float a = pick(s, 0, TWO_PI), r = pick(s, .4f, 1.15f); ball(pl(p), Vec3(r * std::cos(a), .058f, r * std::sin(a)), Vec3(.062f, .058f, .062f), i % 3 ? Vec3(.62f, .34f, .04f) : Vec3(.55f, .10f, .05f), 4, 6); }
}
void bicycle(NyPart& p) {
    const Vec3 paint(.10f, .30f, .34f);
    wheel(p, Vec3(0, .34f, .52f), .33f, .014f, ink::zinc, 8);
    wheel(p, Vec3(0, .34f, -.52f), .33f, .014f, ink::zinc, 8);
    const Vec3 hub(0, .34f, -.52f), crank(0, .29f, -.06f), seat(0, .82f, -.22f), head(0, .80f, .36f), fork(0, .34f, .52f);
    bar(pl(p), { hub, crank, head, seat + Vec3(0, -.06f, .02f), crank }, .017f, paint, 6);
    bar(pl(p), { hub, seat + Vec3(0, -.06f, .02f) }, .010f, paint);
    bar(pl(p), { head + Vec3(0, .08f, -.03f), head, fork }, .015f, paint);
    bar(mt(p), { head + Vec3(-.24f, .10f, -.10f), head + Vec3(-.20f, .13f, .02f), head + Vec3(.20f, .13f, .02f), head + Vec3(.24f, .10f, -.10f) }, .011f, ink::zinc);
    block(pl(p), seat + Vec3(0, .02f, 0), Vec3(.06f, 0, 0), Vec3(0, .022f, 0), Vec3(0, 0, .13f), ink::black);
    rod(mt(p), seat, seat + Vec3(0, -.10f, .03f), .013f, .013f, ink::zinc, 6);
    for (float s : { -1.0f, 1.0f }) { beam(mt(p), crank + Vec3(s * .05f, 0, 0), crank + Vec3(s * .07f, s * .15f, .06f), .008f, ink::zinc); box(pl(p), crank + Vec3(s * .11f, s * .155f, .06f), Vec3(.045f, .01f, .03f), ink::black); }
    block(mt(p), Vec3(0, .72f, -.55f), Vec3(.16f, 0, 0), Vec3(0, .008f, 0), Vec3(0, 0, .18f), ink::steel);       // the rack, and the box on it
    block(pl(p), Vec3(0, .89f, -.56f), Vec3(.19f, 0, 0), Vec3(0, .16f, 0), Vec3(0, 0, .19f), ink::orange);
}
void binAt(NyPart& p, const Vec3& col) {
    for (int i = 0; i < 14; ++i) { const float a = TWO_PI * (float)i / 14; beam(mt(p), Vec3(.25f * std::cos(a), .03f, .25f * std::sin(a)), Vec3(.30f * std::cos(a), .86f, .30f * std::sin(a)), .012f, col); }
    for (float y : { .06f, .45f, .86f }) bar(mt(p), arc(Vec3(0, y, 0), Vec3(.25f + .055f * y, 0, 0), Vec3(0, 0, .25f + .055f * y), 0, TWO_PI, 14), .013f, col);
    lathe(pl(p), Vec3(0, .05f, 0), { { .22f, 0 }, { .255f, .62f } }, ink::black * 1.6f, 12);
}
void binDoused(NyPart& p) {
    binAt(p, ink::black);
    uint32_t s = 3;
    for (int i = 0; i < 16; ++i) { const float a = pick(s, 0, TWO_PI), r = i < 9 ? pick(s, 0, .2f) : pick(s, .4f, .8f); ball(pl(p), Vec3(r * std::cos(a), i < 9 ? .70f : .02f, r * std::sin(a)), Vec3(.07f, .03f, .06f), i % 4 ? ink::black : Vec3(.45f, .46f, .46f), 3, 6); }
}
void grate(NyPart& p) {
    for (int i = 0; i < 13; ++i) box(mt(p), Vec3(-.42f + .07f * (float)i, .012f, 0), Vec3(.010f, .012f, .30f), ink::steel);
    for (float z : { -.30f, 0.0f, .30f }) box(mt(p), Vec3(0, .011f, z), Vec3(.45f, .011f, .02f), ink::steel * .8f);
    facing(pl(p), Vec3(0, 1, 0), Vec3(-.45f, .008f, -.31f), Vec3(.45f, .008f, -.31f), Vec3(.45f, .008f, .31f), Vec3(-.45f, .008f, .31f), ink::black * .5f);
}
void cardBox(NyPart& p) {
    block(pl(p), Vec3(0, .38f, 0), Vec3(.36f, 0, 0), Vec3(0, .38f, 0), Vec3(0, 0, .25f), ink::card);
    block(pl(p), Vec3(0, .772f, 0), Vec3(.42f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .30f), Vec3(.05f, .22f, .10f));
    for (int i = 0; i < 3; ++i) {
        // Bent along the middle, the way they have to be to be picked up by an edge.
        const float x = -.22f + .22f * (float)i;
        sheet(pl(p), Vec3(x - .045f, .787f, -.07f), Vec3(x, .806f, -.07f), Vec3(x, .806f, .07f), Vec3(x - .045f, .787f, .07f), Vec3(.40f, .05f, .06f));
        sheet(pl(p), Vec3(x, .806f, -.07f), Vec3(x + .045f, .787f, -.07f), Vec3(x + .045f, .787f, .07f), Vec3(x, .806f, .07f), Vec3(.40f, .05f, .06f));
    }
}
void collectTable(NyPart& p) {
    legs(mt(p), .55f, .25f, .74f, .014f, ink::steel);
    block(pl(p), Vec3(0, .755f, 0), Vec3(.62f, 0, 0), Vec3(0, .014f, 0), Vec3(0, 0, .32f), ink::white);
    sheet(pl(p), Vec3(-.62f, .76f, .325f), Vec3(.62f, .76f, .325f), Vec3(.62f, .20f, .33f), Vec3(-.62f, .20f, .33f), ink::blue * 1.3f);
    text(pl(p), Vec3(0, .55f, .342f), Vec3(0, 0, 1), .12f, "WARM HEARTS", ink::white);
    text(pl(p), Vec3(0, .33f, .342f), Vec3(0, 0, 1), .09f, "GIVE TODAY", ink::yellow);
    lathe(mt(p), Vec3(-.3f, .77f, .05f), { { .09f, 0 }, { .09f, .22f }, { .02f, .225f }, { 0, .225f } }, ink::red, 12);
    for (int i = 0; i < 4; ++i) block(pl(p), Vec3(.25f, .775f + .006f * (float)i, .02f * (float)(i % 2)), Vec3(.10f, 0, .01f), Vec3(0, .003f, 0), Vec3(-.01f, 0, .14f), i % 2 ? kPaper : ink::sky);
}
void chessTable(NyPart& p) {
    legs(wd(p), .32f, .32f, .70f, .022f, ink::wood);
    block(wd(p), Vec3(0, .715f, 0), Vec3(.40f, 0, 0), Vec3(0, .018f, 0), Vec3(0, 0, .40f), ink::wood);
    for (int x = 0; x < 8; ++x) for (int z = 0; z < 8; ++z) { const float a = -.24f + .06f * (float)x, b = -.24f + .06f * (float)z; facing(pl(p), Vec3(0, 1, 0), Vec3(a, .7345f, b), Vec3(a + .06f, .7345f, b), Vec3(a + .06f, .7345f, b + .06f), Vec3(a, .7345f, b + .06f), (x + z) % 2 ? ink::cream : Vec3(.12f, .20f, .12f)); }
    // A middle game: some have been taken already.
    static const char* const board[8] = { "r..qk..r", "ppp..ppp", "..n.b...", "...p....", "..PP..b.", "..N..N..", "PP..BPPP", "R..QK..R" };
    for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
        const char c = board[z][x];
        if (c == '.') continue;
        const bool pale = c >= 'a';
        const char k = pale ? (char)(c - 32) : c;
        const float h = k == 'P' ? .045f : k == 'K' ? .085f : k == 'Q' ? .078f : .060f;
        lathe(pl(p), Vec3(-.21f + .06f * (float)x, .735f, -.21f + .06f * (float)z), { { .019f, 0 }, { .017f, .008f }, { .008f, h * .55f }, { .013f, h * .78f }, { .009f, h }, { 0, h } }, pale ? ink::cream : Vec3(.10f, .06f, .04f), 6);
    }
    block(wd(p), Vec3(.33f, .765f, 0), Vec3(.03f, 0, 0), Vec3(0, .035f, 0), Vec3(0, 0, .08f), ink::wood * .7f);
    for (float z : { -.04f, .04f }) for (float s : { -1.0f, 1.0f }) rod(pl(p), Vec3(.33f, .765f, z), Vec3(.33f + s * .033f, .765f, z), .028f, .028f, ink::white, 10);
}
void watchCase(NyPart& p) {
    legs(mt(p), .30f, .18f, .82f, .010f, ink::steel);
    block(pl(p), Vec3(0, .86f, 0), Vec3(.36f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, .24f), ink::black);
    block(pl(p), Vec3(0, 1.10f, -.27f), Vec3(.36f, 0, 0), Vec3(0, .22f, -.06f), Vec3(0, .012f, .04f), ink::black);
    for (int i = 0; i < 12; ++i) {
        const Vec3 c = i < 6 ? Vec3(-.29f + .115f * (float)i, .906f, .08f) : Vec3(-.29f + .115f * (float)(i - 6), .906f, -.10f);
        block(pl(p), c, Vec3(.012f, 0, 0), Vec3(0, .003f, 0), Vec3(0, 0, .07f), i % 2 ? kLeather : kBrass);
        rod(mt(p), c, c + Vec3(0, .012f, 0), .024f, .022f, i % 3 ? kBrass : ink::zinc, 10);
        rod(pl(p), c + Vec3(0, .012f, 0), c + Vec3(0, .0135f, 0), .017f, .017f, ink::white, 8);
    }
}
void coinHat(NyPart& p) {
    lathe(pl(p), Vec3(), { { .11f, 0 }, { .10f, .10f }, { .17f, .115f }, { .172f, .12f }, { .095f, .105f }, { .09f, .02f }, { 0, .02f } }, Vec3(.10f, .09f, .08f), 14);
    uint32_t s = 9;
    for (int i = 0; i < 14; ++i) { const float a = pick(s, 0, TWO_PI), r = pick(s, 0, .07f); const Vec3 c(r * std::cos(a), .026f + .003f * (float)(i % 4), r * std::sin(a)); rod(mt(p), c, c + Vec3(0, .003f, 0), .012f, .012f, i % 3 ? ink::zinc : kBrass, 7); }
    sheet(pl(p), Vec3(-.05f, .04f, -.02f), Vec3(.04f, .045f, -.04f), Vec3(.05f, .05f, .01f), Vec3(-.04f, .045f, .03f), Vec3(.24f, .36f, .22f));
}
void stool(NyPart& p) {
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3; rod(wd(p), Vec3(.17f * std::cos(a), 0, .17f * std::sin(a)), Vec3(.09f * std::cos(a), .44f, .09f * std::sin(a)), .016f, .018f, ink::wood, 6); }
    rod(wd(p), Vec3(0, .435f, 0), Vec3(0, .46f, 0), .16f, .165f, ink::wood, 14);
}
void bench(NyPart& p) {
    for (float x : { -.75f, .75f }) { beam(mt(p), Vec3(x, 0, .2f), Vec3(x, .43f, .2f), .02f, ink::iron); beam(mt(p), Vec3(x, 0, -.2f), Vec3(x, .85f, -.28f), .02f, ink::iron); beam(mt(p), Vec3(x, .42f, .22f), Vec3(x, .42f, -.24f), .02f, ink::iron); }
    for (int i = 0; i < 4; ++i) block(wd(p), Vec3(0, .445f, .19f - .12f * (float)i), Vec3(.85f, 0, 0), Vec3(0, .014f, 0), Vec3(0, 0, .048f), ink::green * 1.6f);
    for (int i = 0; i < 3; ++i) block(wd(p), Vec3(0, .58f + .12f * (float)i, -.23f - .014f * (float)i), Vec3(.85f, 0, 0), Vec3(0, .045f, -.005f), Vec3(0, .001f, .012f), ink::green * 1.6f);
}
void ladder(NyPart& p) {
    // A pair of steps, climbed from +z; its head is where a cat could just be reached.
    for (float x : { -.24f, .24f }) { beam(wd(p), Vec3(x * 1.15f, 0, .62f), Vec3(x * .8f, 2.6f, 0), .022f, ink::ply); beam(wd(p), Vec3(x * 1.15f, 0, -.62f), Vec3(x * .8f, 2.6f, -.02f), .018f, ink::ply * .85f); }
    for (int i = 1; i < 9; ++i) { const float k = (float)i / 9; block(wd(p), Vec3(0, 2.6f * k, .62f * (1 - k)), Vec3(.27f * (1.0f - .3f * k), 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .045f), ink::ply); }
    block(wd(p), Vec3(0, 2.61f, 0), Vec3(.22f, 0, 0), Vec3(0, .014f, 0), Vec3(0, 0, .09f), ink::ply);
    for (float x : { -.24f, .24f }) beam(mt(p), Vec3(x, 1.0f, .38f), Vec3(x, 1.0f, -.38f), .006f, ink::steel);
}
void carOf(NyPart& p, nystreet::Car c, const Vec3& paint) {
    NyDetail none;
    nystreet::Kit k(p, none, nystreet::Frame());
    nystreet::car(k, c, paint);
}
void sportCar(NyPart& p) {
    carOf(p, nystreet::Car::Saloon, Vec3(.60f, .30f, .02f));
    const nystreet::CarSize s = nystreet::carSize(nystreet::Car::Saloon);
    // Two stripes, a wing and four pipes: he has spent it all where it shows.
    for (float x : { -.45f, .45f }) rod(mt(p), Vec3(x, .28f, -.5f * s.len + .1f), Vec3(x, .28f, -.5f * s.len - .10f), .045f, .045f, ink::zinc, 8);
    for (float x : { -.55f, .55f }) beam(mt(p), Vec3(x, .85f, -.5f * s.len + .18f), Vec3(x, 1.20f, -.5f * s.len + .08f), .02f, ink::black);
    block(pl(p), Vec3(0, 1.22f, -.5f * s.len + .10f), Vec3(.78f, 0, 0), Vec3(0, .014f, .003f), Vec3(0, -.02f, .14f), ink::black);
}

// ---- where people work and play ------------------------------------------------------------------------
void brokenHydrant(NyPart& p) {
    lathe(mt(p), Vec3(), { { .19f, 0 }, { .19f, .05f }, { .12f, .07f }, { .12f, .52f }, { .15f, .54f }, { .15f, .58f }, { .10f, .62f }, { .04f, .66f }, { .04f, .72f }, { 0, .72f } }, ink::red * .9f, 12);
    for (const Vec3& d : { Vec3(1, 0, 0), Vec3(-1, 0, 0) }) { rod(mt(p), Vec3(0, .42f, 0), Vec3(0, .42f, 0) + d * .19f, .065f, .065f, ink::red * .9f, 9); rod(mt(p), Vec3(0, .42f, 0) + d * .19f, Vec3(0, .42f, 0) + d * .215f, .075f, .07f, kBrass, 9); }
    rod(mt(p), Vec3(0, .40f, 0), Vec3(0, .40f, .20f), .085f, .085f, ink::red * .9f, 10);
    lathe(mt(p), Vec3(.35f, 0, .5f), { { .08f, 0 }, { .085f, .05f }, { .02f, .07f }, { 0, .07f } }, kBrass, 9);           // the cap that flew off
}
void hydrantKey(NyPart& p) {
    rod(mt(p), Vec3(0, 0, 0), Vec3(0, .92f, 0), .016f, .016f, ink::steel, 7);
    rod(mt(p), Vec3(-.28f, .90f, 0), Vec3(.28f, .90f, 0), .015f, .015f, ink::steel, 7);
    lathe(mt(p), Vec3(), { { .04f, -.01f }, { .045f, .10f }, { .016f, .12f } }, ink::black, 8);
}
void scaffold(NyPart& p) {
    // Two bays of tube along a wall, two lifts high, with boards; netting on the ends. +z is the street.
    const Vec3 tube(.30f, .31f, .32f);
    for (float x : { -2.4f, 0.0f, 2.4f }) for (float z : { .15f, 1.25f }) { rod(mt(p), Vec3(x, 0, z), Vec3(x, 5.4f, z), .026f, .026f, tube, 6); box(wd(p), Vec3(x, .02f, z), Vec3(.11f, .02f, .11f), ink::ply); }
    for (float y : { 2.5f, 3.5f, 4.7f, 5.3f }) { for (float z : { .15f, 1.25f }) rod(mt(p), Vec3(-2.6f, y, z), Vec3(2.6f, y, z), .024f, .024f, tube, 6); for (float x : { -2.4f, 0.0f, 2.4f }) rod(mt(p), Vec3(x, y, 0), Vec3(x, y, 1.4f), .024f, .024f, tube, 6); }
    rod(mt(p), Vec3(-2.4f, .1f, 1.28f), Vec3(0, 2.5f, 1.28f), .022f, .022f, tube, 6); rod(mt(p), Vec3(0, 2.5f, 1.28f), Vec3(2.4f, .1f, 1.28f), .022f, .022f, tube, 6);
    for (float y : { 2.55f, 4.75f }) for (int i = 0; i < 4; ++i) {
        if (y < 3 && i == 3) continue;                                             // the one that came down
        block(wd(p), Vec3(.02f * (float)(i % 2), y, .30f + .26f * (float)i), Vec3(2.55f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .115f), ink::ply * (.85f + .06f * (float)i));
    }
    for (int i = 0; i < 12; ++i) for (int k = 0; k < 4; ++k) if ((i + k) % 2) facing(pl(p), Vec3(0, 0, 1), Vec3(-2.6f + .433f * (float)i, 3.5f + .45f * (float)k, 1.29f), Vec3(-2.6f + .433f * (float)(i + 1), 3.5f + .45f * (float)k, 1.29f), Vec3(-2.6f + .433f * (float)(i + 1), 3.95f + .45f * (float)k, 1.29f), Vec3(-2.6f + .433f * (float)i, 3.95f + .45f * (float)k, 1.29f), Vec3(.10f, .30f, .16f));
}
void plank(NyPart& p) { block(wd(p), Vec3(0, .03f, 0), Vec3(1.55f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .12f), ink::ply); for (float x : { -1.5f, 1.5f }) box(mt(p), Vec3(x, .031f, 0), Vec3(.03f, .028f, .123f), ink::steel); }
void cradle(NyPart& p) {
    // The floor at y = 0, two ropes going up from the ends.
    block(mt(p), Vec3(0, 0, 0), Vec3(1.5f, 0, 0), Vec3(0, .03f, 0), Vec3(0, 0, .32f), ink::steel);
    for (float y : { .45f, .95f }) for (float z : { -.31f, .31f }) beam(mt(p), Vec3(-1.5f, y, z), Vec3(1.5f, y, z), .018f, ink::orange);
    for (float x : { -1.5f, 0.0f, 1.5f }) for (float z : { -.31f, .31f }) beam(mt(p), Vec3(x, 0, z), Vec3(x, .97f, z), .018f, ink::orange);
    for (float x : { -1.5f, 1.5f }) { block(mt(p), Vec3(x, .5f, 0), Vec3(.07f, 0, 0), Vec3(0, .16f, 0), Vec3(0, 0, .14f), ink::black); rod(mt(p), Vec3(x, .6f, 0), Vec3(x, 26.0f, 0), .008f, .008f, ink::steel, 4); }
    lathe(pl(p), Vec3(-.9f, .03f, 0), { { .11f, 0 }, { .14f, .26f } }, ink::sky, 10);
    beam(wd(p), Vec3(.5f, .05f, .1f), Vec3(.9f, 1.15f, -.2f), .012f, ink::ply);
}
void winch(NyPart& p) {
    for (float x : { -.22f, .22f }) { beam(mt(p), Vec3(x, 0, -.25f), Vec3(x, .62f, 0), .022f, ink::orange); beam(mt(p), Vec3(x, 0, .25f), Vec3(x, .62f, 0), .022f, ink::orange); }
    rod(mt(p), Vec3(-.22f, .62f, 0), Vec3(.22f, .62f, 0), .10f, .10f, ink::steel, 12);
    for (int i = 0; i < 7; ++i) bar(pl(p), arc(Vec3(-.17f + .055f * (float)i, .62f, 0), Vec3(0, 0, .112f), Vec3(0, .112f, 0), 0, TWO_PI, 10), .012f, kCanvas);
    bar(mt(p), { Vec3(.22f, .62f, 0), Vec3(.32f, .62f, 0), Vec3(.32f, .90f, .06f), Vec3(.46f, .90f, .06f) }, .014f, ink::black);
}
void sofa(NyPart& p) {
    const Vec3 cloth(.34f, .12f, .10f);
    block(pl(p), Vec3(0, .28f, .04f), Vec3(.92f, 0, 0), Vec3(0, .12f, 0), Vec3(0, 0, .38f), cloth);
    block(pl(p), Vec3(0, .60f, -.33f), Vec3(.92f, 0, 0), Vec3(0, .30f, -.05f), Vec3(0, .015f, .10f), cloth * 1.1f);
    for (float s : { -1.0f, 1.0f }) {
        block(pl(p), Vec3(s * .92f, .42f, 0), Vec3(.10f, 0, 0), Vec3(0, .20f, 0), Vec3(0, 0, .40f), cloth * .9f);
        rod(pl(p), Vec3(s * .92f, .62f, -.40f), Vec3(s * .92f, .62f, .41f), .115f, .115f, cloth * 1.05f, 9);
        block(pl(p), Vec3(s * .42f, .45f, .05f), Vec3(.40f, 0, 0), Vec3(0, .065f, 0), Vec3(0, 0, .34f), cloth * 1.25f);
        for (float z : { -.3f, .34f }) rod(wd(p), Vec3(s * .85f, 0, z), Vec3(s * .85f, .17f, z), .025f, .035f, ink::wood * .6f, 6);
    }
}
void tripod(NyPart& p) {
    const Vec3 top(0, 1.32f, 0);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * ((float)i + .5f) / 3; rod(wd(p), Vec3(.42f * std::cos(a), 0, .42f * std::sin(a)), top, .014f, .018f, ink::wood, 6); }
    // A bellows camera and the black cloth behind it.
    block(wd(p), top + Vec3(0, .17f, -.06f), Vec3(.13f, 0, 0), Vec3(0, .13f, 0), Vec3(0, 0, .035f), ink::wood);
    for (int i = 0; i < 5; ++i) { const float k = 1.0f - .09f * (float)i; block(pl(p), top + Vec3(0, .17f, -.01f + .035f * (float)i), Vec3(.105f * k, 0, 0), Vec3(0, .105f * k, 0), Vec3(0, 0, .013f), i % 2 ? ink::black : ink::black * 2.2f); }
    block(wd(p), top + Vec3(0, .17f, .17f), Vec3(.075f, 0, 0), Vec3(0, .075f, 0), Vec3(0, 0, .012f), ink::wood);
    rod(mt(p), top + Vec3(0, .17f, .18f), top + Vec3(0, .17f, .25f), .04f, .045f, kBrass, 12);
    sheet(pl(p), top + Vec3(-.16f, .31f, -.08f), top + Vec3(.16f, .31f, -.08f), top + Vec3(.18f, .02f, -.42f), top + Vec3(-.18f, .02f, -.42f), ink::black * 1.5f);
    for (float s : { -1.0f, 1.0f }) sheet(pl(p), top + Vec3(s * .16f, .31f, -.08f), top + Vec3(s * .18f, .02f, -.42f), top + Vec3(s * .2f, -.16f, -.38f), top + Vec3(s * .17f, .0f, -.09f), ink::black * 1.5f);
}
void micStand(NyPart& p) {
    lathe(mt(p), Vec3(), { { .15f, 0 }, { .14f, .02f }, { .02f, .04f } }, ink::black, 12);
    rod(mt(p), Vec3(0, .03f, 0), Vec3(0, 1.42f, 0), .010f, .010f, ink::zinc, 6);
    rod(mt(p), Vec3(0, 1.42f, 0), Vec3(0, 1.50f, .08f), .018f, .026f, ink::black, 8);
    ball(mt(p), Vec3(0, 1.525f, .105f), Vec3(.036f, .036f, .036f), ink::steel, 5, 8);
    block(pl(p), Vec3(0, 1.40f, .03f), Vec3(.09f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, .008f), ink::red);
    text(pl(p), Vec3(0, 1.375f, .040f), Vec3(0, 0, 1), .05f, "WQNY", ink::white);
}
void plinth(NyPart& p) {
    block(wd(p), Vec3(0, .06f, 0), Vec3(.42f, 0, 0), Vec3(0, .06f, 0), Vec3(0, 0, .42f), Vec3(.50f, .50f, .47f));
    block(pl(p), Vec3(0, .28f, 0), Vec3(.34f, 0, 0), Vec3(0, .16f, 0), Vec3(0, 0, .34f), Vec3(.56f, .56f, .52f));
    block(pl(p), Vec3(0, .47f, 0), Vec3(.40f, 0, 0), Vec3(0, .03f, 0), Vec3(0, 0, .40f), Vec3(.60f, .60f, .56f));
    facing(mt(p), Vec3(0, 0, 1), Vec3(-.22f, .20f, .345f), Vec3(.22f, .20f, .345f), Vec3(.22f, .36f, .345f), Vec3(-.22f, .36f, .345f), kBrass);
    text(pl(p), Vec3(0, .25f, .351f), Vec3(0, 0, 1), .055f, "THE GENERAL", ink::black);
}
void musicStand(NyPart& p) {
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3; rod(mt(p), Vec3(.24f * std::cos(a), 0, .24f * std::sin(a)), Vec3(0, .22f, 0), .008f, .008f, ink::black, 5); }
    rod(mt(p), Vec3(0, .2f, 0), Vec3(0, 1.05f, 0), .010f, .010f, ink::black, 6);
    block(mt(p), Vec3(0, 1.16f, 0), Vec3(.25f, 0, 0), Vec3(0, .15f, .08f), Vec3(0, -.004f, .008f), ink::black);
    for (float s : { -1.0f, 1.0f }) sheet(pl(p), Vec3(s * .01f, 1.05f, -.075f), Vec3(s * .21f, 1.05f, -.075f), Vec3(s * .21f, 1.31f, .065f), Vec3(s * .01f, 1.31f, .065f), kPaper);
}
void puppetBooth(NyPart& p) {
    // Red and cream stripes, a window with a shelf, a small roof. The show looks to +z.
    for (int i = 0; i < 9; ++i) { const float a = -.55f + 1.1f * (float)i / 9, b = -.55f + 1.1f * (float)(i + 1) / 9; facing(pl(p), Vec3(0, 0, 1), Vec3(a, 0, .42f), Vec3(b, 0, .42f), Vec3(b, 1.25f, .42f), Vec3(a, 1.25f, .42f), i % 2 ? ink::cream : ink::red); }
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 6; ++i) { const float a = -.42f + .84f * (float)i / 6, b = a + .14f; facing(pl(p), Vec3(s, 0, 0), Vec3(s * .55f, 0, a), Vec3(s * .55f, 0, b), Vec3(s * .55f, 2.15f, b), Vec3(s * .55f, 2.15f, a), i % 2 ? ink::cream : ink::red); }
    block(wd(p), Vec3(0, 1.27f, .46f), Vec3(.60f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .12f), kBrass);
    facing(pl(p), Vec3(0, 0, 1), Vec3(-.55f, 1.25f, -.05f), Vec3(.55f, 1.25f, -.05f), Vec3(.55f, 2.0f, -.05f), Vec3(-.55f, 2.0f, -.05f), Vec3(.05f, .08f, .20f));
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) { const float x = s * (.54f - .055f * (float)i); block(pl(p), Vec3(x, 1.66f, .38f - .02f * (float)(i % 2)), Vec3(.028f, 0, 0), Vec3(0, .38f, 0), Vec3(0, 0, .015f), ink::red * .8f); }
    block(pl(p), Vec3(0, 2.13f, .43f), Vec3(.60f, 0, 0), Vec3(0, .11f, 0), Vec3(0, 0, .02f), ink::blue * 1.3f);
    text(pl(p), Vec3(0, 2.08f, .455f), Vec3(0, 0, 1), .10f, "CROC AND CO", ink::yellow);
    for (float s : { -1.0f, 1.0f }) facing(pl(p), Vec3(0, 1, s * .8f), Vec3(-.62f, 2.22f, s * .48f), Vec3(.62f, 2.22f, s * .48f), Vec3(.62f, 2.52f, 0), Vec3(-.62f, 2.52f, 0), ink::red);
    for (float s : { -1.0f, 1.0f }) tri(pl(p), Vec3(s, 0, 0), Vec3(s * .6f, 2.22f, -.46f), Vec3(s * .6f, 2.22f, .46f), Vec3(s * .6f, 2.50f, 0), ink::cream);
}
void radio(NyPart& p) {
    block(pl(p), Vec3(0, .14f, 0), Vec3(.26f, 0, 0), Vec3(0, .13f, 0), Vec3(0, 0, .07f), Vec3(.09f, .09f, .10f));
    for (float s : { -1.0f, 1.0f }) { rod(mt(p), Vec3(s * .15f, .12f, .07f), Vec3(s * .15f, .12f, .078f), .085f, .082f, ink::steel, 14); rod(pl(p), Vec3(s * .15f, .12f, .078f), Vec3(s * .15f, .12f, .081f), .035f, .03f, ink::black, 10); }
    box(p.glow, Vec3(0, .22f, .071f), Vec3(.07f, .015f, .003f), Vec3(.9f, .6f, .2f));
    bar(mt(p), { Vec3(-.2f, .27f, 0), Vec3(-.2f, .33f, 0), Vec3(.2f, .33f, 0), Vec3(.2f, .27f, 0) }, .010f, ink::zinc);
    rod(mt(p), Vec3(.22f, .27f, -.04f), Vec3(.34f, .60f, -.04f), .004f, .003f, ink::zinc, 4);
}
void kite(NyPart& p) {
    // Its cross at the origin, the nose up, seen from +z. The tail hangs in the plane.
    const Vec3 n(0, .55f, 0), s(0, -.75f, 0), l(-.45f, .12f, 0), r(.45f, .12f, 0), o(0, .12f, .05f);
    sheet(pl(p), n, l, o, o, ink::red); sheet(pl(p), n, r, o, o, ink::yellow); sheet(pl(p), s, l, o, o, ink::yellow); sheet(pl(p), s, r, o, o, ink::red);
    beam(wd(p), n, s, .006f, ink::ply); beam(wd(p), l, r, .006f, ink::ply);
    Vec3 a = s;
    for (int i = 0; i < 6; ++i) { const Vec3 b = a + Vec3(i % 2 ? -.10f : .10f, -.22f, .02f * (float)(i % 3)); rod(pl(p), a, b, .004f, .004f, ink::white, 4); for (float q : { -1.0f, 1.0f }) sheet(pl(p), b, b + Vec3(q * .09f, .05f, 0), b + Vec3(q * .10f, 0, .01f), b + Vec3(q * .09f, -.05f, 0), i % 2 ? ink::sky : ink::red); a = b; }
}
void extinguisher(NyPart& p) {
    lathe(mt(p), Vec3(0, -.25f, 0), { { .075f, 0 }, { .08f, .02f }, { .08f, .38f }, { .03f, .45f }, { .025f, .50f }, { 0, .50f } }, ink::red, 12);
    bar(pl(p), { Vec3(.02f, .24f, 0), Vec3(.10f, .22f, .02f), Vec3(.13f, .02f, .03f), Vec3(.12f, -.12f, .05f) }, .011f, ink::black);
    lathe(pl(p), Vec3(.12f, -.20f, .05f), { { .03f, 0 }, { .014f, .09f } }, ink::black, 8);
}
// A pigeon with a crown over the roofs of a town: outlined, coloured, finished.
void mural(NyPart& p, int done) {
    SimpleMeshData& m = pl(p);
    const float z = .02f;
    auto blot = [&](float x, float y, float rx, float ry, const Vec3& c, float lift) {
        for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16; tri(m, Vec3(0, 0, 1), Vec3(x, y, z + lift), Vec3(x + rx * std::cos(a), y + ry * std::sin(a), z + lift), Vec3(x + rx * std::cos(b), y + ry * std::sin(b), z + lift), c); }
    };
    auto stroke = [&](float x0, float y0, float x1, float y1, float w, const Vec3& c, float lift) {
        const Vec3 a(x0, y0, z + lift), b(x1, y1, z + lift), s = normalizeSafe(Vec3(y0 - y1, x1 - x0, 0), Vec3(0, 1, 0)) * w;
        facing(m, Vec3(0, 0, 1), a - s, b - s, b + s, a + s, c);
    };
    if (done >= 2) { for (int i = 0; i < 4; ++i) { const float y = .30f + .45f * (float)i; facing(m, Vec3(0, 0, 1), Vec3(-1.7f, y, z), Vec3(1.7f, y, z), Vec3(1.7f, y + .45f, z), Vec3(-1.7f, y + .45f, z), lerp(Vec3(.62f, .26f, .10f), Vec3(.16f, .10f, .36f), (float)i / 3)); } blot(1.0f, 1.45f, .30f, .30f, Vec3(.70f, .56f, .20f), .004f); }
    uint32_t s = 12;
    for (int i = 0; i < 9; ++i) {
        const float x = -1.7f + .378f * (float)i, h = pick(s, .55f, 1.0f);
        if (done >= 1) facing(m, Vec3(0, 0, 1), Vec3(x, .30f, z + .008f), Vec3(x + .35f, .30f, z + .008f), Vec3(x + .35f, h, z + .008f), Vec3(x, h, z + .008f), Vec3(.07f, .06f, .13f));
        else { stroke(x, .3f, x, h, .012f, ink::black, .008f); stroke(x, h, x + .35f, h, .012f, ink::black, .008f); stroke(x + .35f, h, x + .35f, .3f, .012f, ink::black, .008f); }
        if (done >= 2) for (int k = 0; k < 3; ++k) blot(x + .09f + .09f * (float)k, h - .13f, .022f, .03f, Vec3(.70f, .55f, .15f), .012f);
    }
    const Vec3 grey = done >= 1 ? Vec3(.34f, .37f, .46f) : Vec3(.55f, .53f, .50f), neck = done >= 2 ? Vec3(.12f, .42f, .32f) : grey * 1.1f;
    blot(-.25f, 1.25f, .56f, .36f, ink::black, .014f); blot(-.25f, 1.25f, .53f, .33f, grey, .018f);
    blot(.18f, 1.52f, .24f, .30f, ink::black, .020f); blot(.18f, 1.52f, .21f, .27f, neck, .023f);
    blot(.30f, 1.76f, .17f, .16f, ink::black, .026f); blot(.30f, 1.76f, .145f, .135f, grey, .029f);
    blot(.35f, 1.79f, .035f, .035f, done >= 1 ? ink::orange : ink::white, .034f);
    stroke(.45f, 1.76f, .60f, 1.71f, .025f, ink::black, .032f);
    stroke(-.70f, 1.15f, -1.10f, .98f, .09f, ink::black, .012f); stroke(-.25f, .95f, -.20f, .72f, .02f, ink::orange, .016f); stroke(-.05f, .95f, 0, .72f, .02f, ink::orange, .016f);
    if (done >= 1) { stroke(-.62f, 1.33f, .05f, 1.20f, .05f, Vec3(.14f, .15f, .22f), .024f); stroke(-.58f, 1.20f, .02f, 1.08f, .04f, Vec3(.14f, .15f, .22f), .024f); }
    if (done >= 2) { for (int i = 0; i < 3; ++i) { const float x = .19f + .10f * (float)i; tri(m, Vec3(0, 0, 1), Vec3(x - .06f, 1.90f, z + .036f), Vec3(x + .06f, 1.90f, z + .036f), Vec3(x, 2.07f, z + .036f), ink::yellow); } text(m, Vec3(-1.05f, 1.72f, z + .036f), Vec3(0, 0, 1), .24f, "COO", ink::white); }
}
void signYes(NyPart& p) {
    rod(wd(p), Vec3(0, -.85f, 0), Vec3(0, .1f, 0), .013f, .013f, ink::ply, 6);
    block(pl(p), Vec3(0, .32f, 0), Vec3(.52f, 0, 0), Vec3(0, .26f, 0), Vec3(0, 0, .012f), ink::white);
    for (float s : { -1.0f, 1.0f }) { text(pl(p), Vec3(0, .33f, s * .014f), Vec3(0, 0, s), .15f, "MARRY", ink::red); text(pl(p), Vec3(0, .12f, s * .014f), Vec3(0, 0, s), .15f, "ME", ink::red); }
}
} // namespace

Vec3 incidentSolid(IncidentThing t) {
    switch (t) {
    case IncidentThing::HotDogCart:    return Vec3(.86f, .50f, .42f);
    case IncidentThing::CafeTable:     return Vec3(.34f, .37f, .34f);
    case IncidentThing::CrateStack:    return Vec3(.60f, .30f, .20f);
    case IncidentThing::Bin: case IncidentThing::BinDoused: return Vec3(.28f, .43f, .28f);
    case IncidentThing::CardBox:       return Vec3(.40f, .39f, .28f);
    case IncidentThing::CollectTable:  return Vec3(.60f, .39f, .30f);
    case IncidentThing::ChessTable:    return Vec3(.38f, .37f, .38f);
    case IncidentThing::WatchCase:     return Vec3(.34f, .45f, .22f);
    case IncidentThing::Bench:         return Vec3(.85f, .23f, .22f);
    case IncidentThing::Saloon: case IncidentThing::SaloonRed: case IncidentThing::Taxi: case IncidentThing::SportCar: return Vec3(.92f, .72f, 2.3f);
    case IncidentThing::BrokenHydrant: return Vec3(.16f, .36f, .16f);
    case IncidentThing::Sofa:          return Vec3(1.02f, .40f, .42f);
    case IncidentThing::Plinth:        return Vec3(.40f, .25f, .40f);
    case IncidentThing::PuppetBooth:   return Vec3(.58f, 1.1f, .44f);
    default: return Vec3();
    }
}

IncidentsThings::IncidentsThings() {
    models.resize((size_t)kIncidentThings);
    typedef void (*Make)(NyPart&);
    const auto make = [&](IncidentThing t, float range, Make m) { NyPart& p = models[(size_t)t].part; p.range = range; m(p); };
    using T = IncidentThing;
    make(T::HandBag, 70, handBag); make(T::GuitarCase, 90, guitarCase); make(T::Wallet, 30, wallet); make(T::PaperBag, 60, paperBag); make(T::Parcel, 60, parcel); make(T::Teddy, 45, teddy);
    make(T::PaperSheet, 60, paperSheet); make(T::KeyRing, 25, keyRing); make(T::RingBox, 25, ringBox); make(T::SoupPot, 50, soupPot); make(T::CakeBox, 60, cakeBox); make(T::SprayCan, 30, sprayCan);
    make(T::Bouquet, 50, bouquet); make(T::Suitcase, 80, suitcase); make(T::Blanket, 50, blanket); make(T::Puppet, 45, puppet);
    make(T::HotDogCart, 150, hotDogCart); make(T::CafeTable, 80, cafeTable); make(T::CrateStack, 80, crateStack); make(T::CratesDown, 80, cratesDown); make(T::Bicycle, 100, bicycle);
    make(T::Bin, 90, [](NyPart& p) { binAt(p, ink::green * 1.3f); }); make(T::BinDoused, 90, binDoused); make(T::Grate, 50, grate); make(T::CardBox, 80, cardBox);
    make(T::CollectTable, 90, collectTable); make(T::ChessTable, 80, chessTable); make(T::WatchCase, 80, watchCase); make(T::CoinHat, 40, coinHat); make(T::Stool, 60, stool);
    make(T::Bench, 100, bench); make(T::Ladder, 110, ladder);
    make(T::Saloon, 200, [](NyPart& p) { carOf(p, nystreet::Car::Saloon, Vec3(.12f, .20f, .32f)); }); make(T::SaloonRed, 200, [](NyPart& p) { carOf(p, nystreet::Car::Estate, Vec3(.42f, .05f, .04f)); });
    make(T::Taxi, 200, [](NyPart& p) { carOf(p, nystreet::Car::Taxi, Vec3(.70f, .44f, .03f)); }); make(T::SportCar, 200, sportCar);
    make(T::BrokenHydrant, 80, brokenHydrant); make(T::HydrantKey, 50, hydrantKey); make(T::Scaffold, 180, scaffold); make(T::Plank, 80, plank); make(T::Cradle, 200, cradle); make(T::Winch, 80, winch);
    make(T::Sofa, 90, sofa); make(T::Tripod, 80, tripod); make(T::MicStand, 60, micStand); make(T::Plinth, 90, plinth); make(T::MusicStand, 60, musicStand); make(T::PuppetBooth, 120, puppetBooth);
    make(T::Radio, 60, radio); make(T::Kite, 130, kite); make(T::Extinguisher, 50, extinguisher);
    make(T::MuralA, 120, [](NyPart& p) { mural(p, 0); }); make(T::MuralB, 120, [](NyPart& p) { mural(p, 1); }); make(T::MuralC, 120, [](NyPart& p) { mural(p, 2); }); make(T::SignYes, 90, signYes);
}

} // namespace pm
