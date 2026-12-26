// Music, curios, and what was won.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;

// The outline of a fiddle's body, half of it, bottom to top: t 0..1 gives the half width.
float waist(float t) {
    const float low = std::sin(PI * clampf(t / .62f, 0, 1)), top = std::sin(PI * clampf((t - .40f) / .60f, 0, 1));
    return std::max(std::pow(std::max(low, 0.0f), .62f), .76f * std::pow(std::max(top, 0.0f), .62f));
}
// Standing in the x-y plane: front at +z.
void fiddle(Pen& p, float y0, float high, float wide, float z0, float z1, const Vec3& col, const Vec3& side) {
    const int n = 14;
    for (int i = 0; i < n; ++i) {
        const float a = (float)i / (float)n, b = (float)(i + 1) / (float)n, wa = i ? wide * waist(a) : 0, wb = i == n - 1 ? 0 : wide * waist(b), ya = y0 + high * a, yb = y0 + high * b;
        p.sheet(p.of(K::Wood), Vec3(0, 0, 1), Vec3(-wa, ya, z1), Vec3(wa, ya, z1), Vec3(wb, yb, z1), Vec3(-wb, yb, z1), col);
        p.sheet(p.of(K::Wood), Vec3(0, 0, -1), Vec3(-wa, ya, z0), Vec3(wa, ya, z0), Vec3(wb, yb, z0), Vec3(-wb, yb, z0), side);
        for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::Wood), Vec3(s * high / (float)n, wa - wb, 0), Vec3(s * wa, ya, z0), Vec3(s * wa, ya, z1), Vec3(s * wb, yb, z1), Vec3(s * wb, yb, z0), side);
    }
}
void plinth(Pen& p, float x, float z, float hx, float hz, float h, const char* line) {
    p.slab(K::Varnished, x - hx, x + hx, 0, h, z - hz, z + hz, ink::walnut, Whole);
    p.slab(K::Bronze, x - hx * .8f, x + hx * .8f, h * .22f, h * .80f, z + hz, z + hz + .003f, ink::brass, Whole);
    if (line) p.text(p.of(K::Plaster), line, x, h * .51f, z + hz + .0042f, h * .34f, ink::black, { .16f });
}
void drum(Pen& p, float x, float y, float z, float r, float h, const Vec3& col) {
    p.turnedOn(K::Plaster, x, y, z, { { r, 0 }, { r, h } }, col, 16);
    p.disc(p.of(K::Moulded), Vec3(x, y + h + .001f, z), Vec3(0, 1, 0), r * .96f, ink::white, 16);
    for (float t : { 0.0f, h - .015f }) p.turnedOn(K::Chrome, x, y + t, z, { { r + .006f, 0 }, { r + .006f, .017f }, { r * .96f, .017f } }, ink::chrome, 16);
}
}

void drawMusic(Pen p, int n, const Coat& c) {
    switch (n) {
    case 0:                                                        // a case with its lid up; the record is the mover's
        pad(p, -.21f, .21f, 0, .125f, .035f, .335f, .012f, c.a);
        for (float x : { -.212f, .204f }) for (float z : { .035f, .317f }) p.slab(K::Bronze, x, x + .008f, 0, .03f, z, z + .02f, ink::brass, Whole);
        p.slab(K::SignBoard, -.195f, .195f, .125f, .129f, .05f, .32f, ink::black, Standing);
        p.turnedOn(K::Ironwork, -.045f, .129f, .185f, { { .125f, 0 }, { .125f, .010f }, { 0, .010f } }, ink::iron, 20);
        p.turnedOn(K::Chrome, .155f, .129f, .09f, { { .022f, 0 }, { .018f, .03f }, { 0, .03f } }, ink::chrome, 9);
        bar(p, Vec3(.155f, .157f, .09f), Vec3(.125f, .157f, .23f), .004f, ink::chrome); bar(p, Vec3(.125f, .157f, .23f), Vec3(.045f, .152f, .25f), .004f, ink::chrome); p.slab(K::Metal, .028f, .050f, .143f, .155f, .243f, .259f, ink::black, Whole);
        for (int i = 0; i < 2; ++i) p.turnedOn(K::Bronze, .175f, .129f, .20f + .05f * (float)i, { { .013f, 0 }, { .012f, .014f }, { 0, .014f } }, ink::brass, 9);
        p.slab(K::Plaster, -.21f, .21f, .127f, .395f, 0, .032f, c.a, Whole); p.slab(K::Plaster, -.195f, .195f, .14f, .38f, .032f, .035f, c.b, Standing);
        for (int i = 0; i < 6; ++i) for (int k = 0; k < 14; ++k) if ((i + k) % 2) p.face(p.of(K::Moulded), -.175f + .025f * (float)k, -.160f + .025f * (float)k, .20f + .025f * (float)i, .215f + .025f * (float)i, .0355f, ink::cream);
        break;
    case 1: {                                                      // a horn
        p.slab(K::Varnished, -.16f, .16f, .01f, .15f, .02f, .32f, ink::walnut, Whole); p.slab(K::Varnished, -.175f, .175f, 0, .02f, .005f, .335f, ink::oak, Whole); p.slab(K::Varnished, -.17f, .17f, .15f, .165f, .01f, .33f, ink::oak, Whole);
        p.turnedOn(K::Ironwork, 0, .165f, .19f, { { .125f, 0 }, { .125f, .012f }, { 0, .012f } }, ink::iron, 18);
        bar(p, Vec3(.17f, .08f, .20f), Vec3(.20f, .08f, .20f), .006f, ink::steel); bar(p, Vec3(.20f, .08f, .20f), Vec3(.20f, .04f, .20f), .006f, ink::steel); p.ball(K::Varnished, .205f, .036f, .20f, .011f, .014f, .011f, ink::walnut, 4, 6);
        const Vec3 dir = normalize(Vec3(-.25f, .60f, .75f)), o(.02f, .28f, .06f), x = normalize(cross(Vec3(0, 1, 0), dir)), y = cross(dir, x);
        static const float r[5] = { .014f, .028f, .052f, .092f, .152f }, l[5] = { 0, .06f, .11f, .15f, .175f };
        for (int j = 0; j < 4; ++j) for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12.0f, b = a + TWO_PI / 12.0f; auto at = [&](float t, int k) { return o + dir * l[k] + (x * std::cos(t) + y * std::sin(t)) * r[k]; };
            const Vec3 m = x * std::cos(.5f * (a + b)) + y * std::sin(.5f * (a + b));
            p.sheet(p.of(K::Metal), m, at(a, j), at(b, j), at(b, j + 1), at(a, j + 1), i % 2 ? c.a : c.a * .8f); p.sheet(p.of(K::Metal), -m, at(a, j) + dir * .001f, at(b, j) + dir * .001f, at(b, j + 1) + dir * .001f, at(a, j + 1) + dir * .001f, i % 2 ? c.b : c.b * .8f);
        }
        bar(p, Vec3(.09f, .165f, .04f), Vec3(.09f, .27f, .04f), .010f, ink::brass); bar(p, Vec3(.09f, .27f, .04f), o, .011f, ink::brass); bar(p, Vec3(.09f, .25f, .05f), Vec3(.05f, .20f, .16f), .007f, ink::brass); p.ball(K::Bronze, .05f, .195f, .165f, .016f, .018f, .016f, ink::brass, 4, 7);
        break;
    }
    case 2: {                                                      // an upright, its lid open and a sheet on the stand
        p.slab(K::Wood, -.74f, .74f, .06f, 1.20f, 0, .30f, c.a, Whole); p.slab(K::Wood, -.745f, .745f, 1.20f, 1.235f, 0, .33f, c.a * 1.1f, Whole);
        for (float x : { -.74f, .69f }) { p.slab(K::Wood, x, x + .05f, 0, .74f, .30f, .60f, c.a, Whole); p.slab(K::Wood, x - .002f, x + .052f, 0, .06f, 0, .61f, c.b, Whole); }
        p.slab(K::Wood, -.69f, .69f, .56f, .68f, .30f, .60f, c.a, Whole);
        p.slab(K::Moulded, -.67f, .67f, .68f, .705f, .42f, .585f, ink::white, Whole);
        for (int i = 0; i < 52; ++i) {
            const float x = -.67f + 1.34f * (float)i / 52.0f;
            if (i) p.face(p.of(K::Moulded), x - .0007f, x + .0007f, .681f, .704f, .5855f, ink::black);
            const int k = i % 7; if (k == 1 || k == 2 || k == 4 || k == 5 || k == 6) p.slab(K::Moulded, x - .007f, x + .007f, .705f, .722f, .42f, .525f, ink::black, Top | Front | Left | Right);
        }
        p.sheet(p.of(K::Wood), Vec3(0, .2f, 1), Vec3(-.68f, .72f, .36f), Vec3(.68f, .72f, .36f), Vec3(.68f, .90f, .305f), Vec3(-.68f, .90f, .305f), c.b);
        p.slab(K::Wood, -.30f, .30f, .89f, .905f, .30f, .36f, c.a, Whole);
        for (int i = 0; i < 2; ++i) { const float a = i ? .005f : -.225f; p.face(p.of(K::Paper), a, a + .22f, .906f, 1.18f, .312f, ink::paper); for (int k = 0; k < 6; ++k) for (int l = 0; l < 3; ++l) p.face(p.of(K::Paper), a + .02f, a + .20f, .935f + .038f * (float)k + .006f * (float)l, .9365f + .038f * (float)k + .006f * (float)l, .313f, ink::black * 2.0f); }
        for (float x : { -.55f, .55f }) { p.pipe(p.of(K::Bronze), Vec3(x, .98f, .30f), Vec3(x, .98f, .37f), .008f, .006f, ink::brass, 5); p.turnedOn(K::Bronze, x, .97f, .37f, { { .008f, 0 }, { .022f, .02f } }, ink::brass, 8); p.pipe(p.of(K::Plaster), Vec3(x, .985f, .37f), Vec3(x, 1.09f, .37f), .010f, .010f, ink::white, 6); }
        for (float x : { -.09f, 0.0f, .09f }) p.slab(K::Bronze, x - .02f, x + .02f, .05f, .065f, .30f, .40f, ink::brass, Whole);
        p.solid(-.74f, .74f, 0, 1.22f, 0, .32f); p.solid(-.74f, .74f, 0, .71f, .3f, .61f);
        break;
    }
    case 3:                                                        // leaning in its stand
        bar(p, Vec3(0, .02f, -.17f), Vec3(0, .62f, -.10f), .010f, ink::iron); for (float s : { -.17f, .17f }) { bar(p, Vec3(0, .20f, -.15f), Vec3(s, .015f, .13f), .010f, ink::iron); bar(p, Vec3(s * .6f, .155f, -.02f), Vec3(s * .6f, .155f, .11f), .009f, ink::iron); } bar(p, Vec3(-.10f, .155f, -.02f), Vec3(.10f, .155f, -.02f), .009f, ink::iron);
        fiddle(p, .165f, .47f, .185f, -.015f, .075f, lerp(c.a, ink::pine, .45f), c.b);
        p.disc(p.of(K::Plaster), Vec3(0, .44f, .0762f), Vec3(0, 0, 1), .046f, ink::black, 14); p.slab(K::Wood, -.07f, .07f, .265f, .285f, .075f, .084f, ink::black, Whole);
        p.slab(K::SignBoard, -.024f, .024f, .62f, .97f, .035f, .080f, c.b, Whole); p.slab(K::SignBoard, -.022f, .022f, .475f, .97f, .080f, .086f, ink::black, Whole);
        for (int i = 0; i < 9; ++i) p.face(p.of(K::Chrome), -.022f, .022f, .955f - .048f * (float)i, .957f - .048f * (float)i, .0868f, ink::chrome);
        p.slab(K::Wood, -.034f, .034f, .97f, 1.11f, .025f, .055f, c.b, Whole); for (int i = 0; i < 6; ++i) { const float s = i % 2 ? 1.0f : -1.0f; p.ball(K::Metal, s * .044f, .995f + .038f * (float)(i / 2), .04f, .011f, .008f, .006f, ink::chrome, 3, 5); }
        for (int i = 0; i < 6; ++i) bar(p, Vec3(-.016f + .0064f * (float)i, .275f, .088f), Vec3(-.016f + .0064f * (float)i, .985f, .088f), .0008f, ink::chrome, K::Chrome, 3);
        p.solid(-.15f, .15f, 0, 1.0f, -.12f, .1f);
        break;
    case 4:                                                        // the bass
        bar(p, Vec3(0, 0, .02f), Vec3(0, .12f, .02f), .008f, ink::steel);
        fiddle(p, .11f, 1.00f, .30f, -.09f, .09f, c.a, c.b);
        for (float s : { -1.0f, 1.0f }) { for (int i = 0; i < 4; ++i) { const float a = -1.2f + .6f * (float)i; bar(p, Vec3(s * (.13f + .018f * std::sin(a * 1.4f)), .50f + .045f * a, .0905f), Vec3(s * (.13f + .018f * std::sin((a + .6f) * 1.4f)), .50f + .045f * (a + .6f), .0905f), .005f, ink::black, K::Moulded, 3); } }
        p.slab(K::Wood, -.055f, .055f, .47f, .56f, .09f, .15f, ink::pine, Whole); p.slab(K::Wood, -.035f, .035f, .16f, .40f, .10f, .12f, ink::black, Whole);
        p.slab(K::SignBoard, -.022f, .022f, 1.08f, 1.68f, .04f, .08f, c.b, Whole); p.sheet(p.of(K::SignBoard), Vec3(0, 0, 1), Vec3(-.034f, .72f, .145f), Vec3(.034f, .72f, .145f), Vec3(.022f, 1.68f, .086f), Vec3(-.022f, 1.68f, .086f), ink::black);
        for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::SignBoard), Vec3(s, 0, 0), Vec3(s * .034f, .72f, .145f), Vec3(s * .022f, 1.68f, .086f), Vec3(s * .022f, 1.68f, .075f), Vec3(s * .034f, .72f, .125f), ink::black);
        p.slab(K::Wood, -.026f, .026f, 1.68f, 1.80f, .02f, .07f, c.b, Whole); { Pen q = p.in(0, 0, .035f, 1); hoop(q, 0, 1.825f, 0, .028f, .018f, c.b, K::Wood, 8); }
        for (int i = 0; i < 4; ++i) { const float s = i % 2 ? 1.0f : -1.0f; bar(p, Vec3(0, 1.71f + .02f * (float)i, .045f), Vec3(s * .075f, 1.71f + .02f * (float)i, .045f), .006f, ink::brass); p.ball(K::Chrome, s * .080f, 1.71f + .02f * (float)i, .045f, .008f, .015f, .012f, ink::brass, 3, 5); bar(p, Vec3(-.020f + .0133f * (float)i, .56f, .153f), Vec3(-.015f + .010f * (float)i, 1.69f, .090f), .0016f, ink::chrome, K::Chrome, 3); bar(p, Vec3(-.020f + .0133f * (float)i, .56f, .153f), Vec3(-.015f + .010f * (float)i, .38f, .122f), .0016f, ink::chrome, K::Chrome, 3); }
        p.solid(-.26f, .26f, 0, 1.1f, -.1f, .12f); p.solid(-.06f, .06f, 1.1f, 1.85f, -.02f, .1f);
        break;
    case 5: {                                                      // drums, heads up, bass drum lying forward
        const float r = .26f;
        for (int i = 0; i < 18; ++i) { const float a = TWO_PI * (float)i / 18.0f, b = a + TWO_PI / 18.0f; auto at = [&](float t, float q, float z) { return Vec3(.0f + q * std::cos(t), .27f + q * std::sin(t), z); }; const Vec3 m(std::cos(a), std::sin(a), 0); p.sheet(p.of(K::Plaster), m, at(a, r, .0f), at(b, r, .0f), at(b, r, .34f), at(a, r, .34f), c.a); for (float z : { .0f, .32f }) p.sheet(p.of(K::Metal), m, at(a, r + .007f, z), at(b, r + .007f, z), at(b, r + .007f, z + .025f), at(a, r + .007f, z + .025f), c.b); }
        p.disc(p.of(K::Moulded), Vec3(0, .27f, .341f), Vec3(0, 0, 1), r * .98f, ink::white, 18); p.disc(p.of(K::Moulded), Vec3(0, .27f, .001f), Vec3(0, 0, -1), r * .98f, ink::cream, 18);
        p.text(p.of(K::Plaster), "NINE LIVES", 0, .28f, .3425f, .058f, c.a.x > .6f ? ink::black : c.a, { .19f });
        drum(p, -.13f, .58f, .13f, .13f, .17f, c.a); drum(p, .15f, .58f, .13f, .14f, .18f, c.a); for (float x : { -.13f, .15f }) bar(p, Vec3(x * .4f, .50f, .13f), Vec3(x, .60f, .13f), .010f, ink::chrome);
        drum(p, .43f, .18f, -.13f, .18f, .36f, c.a); for (int i = 0; i < 3; ++i) { const float a = 2.1f * (float)i; bar(p, Vec3(.43f + .185f * std::cos(a), 0, -.13f + .185f * std::sin(a)), Vec3(.43f + .185f * std::cos(a), .42f, -.13f + .185f * std::sin(a)), .007f, ink::chrome); }
        drum(p, -.40f, .50f, -.15f, .17f, .13f, ink::steel); for (int i = 0; i < 3; ++i) { const float a = 2.1f * (float)i + .5f; bar(p, Vec3(-.40f, .22f, -.15f), Vec3(-.40f + .16f * std::cos(a), .01f, -.15f + .16f * std::sin(a)), .007f, ink::chrome); bar(p, Vec3(-.40f, .32f, -.15f), Vec3(-.40f + .15f * std::cos(a), .50f, -.15f + .15f * std::sin(a)), .006f, ink::chrome); } bar(p, Vec3(-.40f, .20f, -.15f), Vec3(-.40f, .34f, -.15f), .009f, ink::chrome);
        for (float s : { -1.0f, 1.0f }) { const float x = s * .44f, y = s > 0 ? 1.20f : 1.02f, z = .22f; p.pipe(p.of(K::Chrome), Vec3(x, .20f, z), Vec3(x, y + .03f, z), .009f, .006f, ink::chrome, 5); for (int i = 0; i < 3; ++i) { const float a = 2.1f * (float)i + .3f; bar(p, Vec3(x, .22f, z), Vec3(x + .14f * std::cos(a), .01f, z + .14f * std::sin(a)), .006f, ink::chrome); } p.turnedOn(K::Chrome, x, y - .015f, z, { { .185f, 0 }, { .06f, .018f }, { .035f, .032f }, { 0, .034f } }, ink::brass * 1.2f, 18); p.disc(p.of(K::Chrome), Vec3(x, y - .016f, z), Vec3(0, -1, 0), .185f, ink::brass * .8f, 18); }
        p.turnedOn(K::Moulded, 0, .44f, -.26f, { { .14f, 0 }, { .145f, .05f }, { 0, .06f } }, ink::black, 14); bar(p, Vec3(0, .06f, -.26f), Vec3(0, .45f, -.26f), .014f, ink::chrome); for (int i = 0; i < 3; ++i) { const float a = 2.1f * (float)i + 1.0f; bar(p, Vec3(0, .16f, -.26f), Vec3(.13f * std::cos(a), .01f, -.26f + .13f * std::sin(a)), .008f, ink::chrome); }
        p.solid(-.62f, .62f, 0, .72f, -.36f, .36f);
        break;
    }
    case 6:                                                        // valves
        pad(p, -.22f, .22f, .01f, .335f, .02f, .20f, .04f, c.a, K::Wood); p.slab(K::Wood, -.225f, .225f, 0, .02f, .01f, .215f, c.b, Whole);
        p.face(p.of(K::Plaster), -.19f, .06f, .06f, .28f, .2015f, Vec3(.40f, .31f, .17f)); for (int i = 0; i < 9; ++i) p.slab(K::Wood, -.19f + .030f * (float)i, -.182f + .030f * (float)i, .06f, .28f, .2015f, .207f, c.b, Front | Left | Right);
        p.face(p.glow(), .085f, .195f, .19f, .275f, .2015f, Vec3(.95f, .62f, .24f)); for (int i = 0; i < 7; ++i) p.face(p.of(K::Moulded), .092f + .015f * (float)i, .094f + .015f * (float)i, .205f, i % 2 ? .235f : .255f, .2025f, ink::black); p.slab(K::Moulded, .148f, .151f, .195f, .27f, .2025f, .2045f, ink::red, Front);
        for (float x : { .11f, .17f }) { p.pipe(p.of(K::Metal), Vec3(x, .11f, .20f), Vec3(x, .11f, .225f), .021f, .018f, ink::cream, 10); p.face(p.of(K::Plaster), x - .002f, x + .002f, .113f, .127f, .2256f, ink::black); }
        break;
    default: {                                                     // a saxophone, on its hook
        const Vec3 gold(.62f, .43f, .13f);
        p.slab(K::Varnished, -.04f, .04f, .60f, .74f, 0, .015f, ink::walnut, Whole); bar(p, Vec3(0, .64f, .01f), Vec3(0, .64f, .07f), .006f, ink::brass);
        static const float t[11][3] = { { -.12f, .76f, .008f }, { -.055f, .755f, .012f }, { -.030f, .70f, .014f }, { -.020f, .55f, .018f }, { -.012f, .38f, .023f }, { -.004f, .22f, .029f }, { .020f, .10f, .035f }, { .075f, .065f, .038f }, { .115f, .13f, .042f }, { .118f, .25f, .050f }, { .115f, .34f, .056f } };
        for (int i = 0; i < 10; ++i) p.pipe(p.of(K::Metal), Vec3(t[i][0], t[i][1], .06f), Vec3(t[i + 1][0], t[i + 1][1], .06f), t[i][2], t[i + 1][2], gold, 9);
        p.pipe(p.of(K::Metal), Vec3(.115f, .34f, .06f), Vec3(.110f, .39f, .06f), .054f, .059f, gold * 1.1f, 10); p.disc(p.of(K::Metal), Vec3(.110f, .3905f, .06f), Vec3(-.1f, 1, 0), .050f, gold * .3f, 10);
        bar(p, Vec3(-.12f, .76f, .06f), Vec3(-.160f, .74f, .06f), .010f, ink::black, K::Moulded, 6);
        for (int i = 0; i < 9; ++i) { const float y = .24f + .050f * (float)i, r = .016f - .0008f * (float)i; p.pipe(p.of(K::Enamel), Vec3(-.004f - .0035f * (float)i, y, .078f), Vec3(-.004f - .0035f * (float)i, y, .092f), r, r, i % 2 ? gold * 1.2f : ink::white, 8); }
        bar(p, Vec3(.030f, .16f, .085f), Vec3(-.005f, .62f, .075f), .003f, gold);
    } }
}

void drawCurio(Pen p, int n, const Coat& c) {
    Dice g(0xC0D3u + (uint32_t)n * 13u);
    switch (n) {
    case 0: {                                                      // the tank stands open to the eye: edges, water line, bed, weeds
        const float w = .54f, y0 = .74f, y1 = 1.26f, d = .40f;
        p.slab(K::Wood, -w, w, .06f, .70f, .01f, d, c.a, Whole); p.slab(K::Wood, -w + .03f, w - .03f, 0, .06f, .03f, d - .03f, c.b, Left | Right | Front | Back); for (int i = 0; i < 2; ++i) { const float a = i ? .01f : -w + .02f; p.slab(K::Wood, a, a + w - .03f, .09f, .67f, d, d + .012f, c.a * 1.12f, Whole); p.ball(K::Bronze, i ? .05f : -.05f, .40f, d + .015f, .012f, .012f, .006f, ink::brass, 3, 6); }
        p.slab(K::Enamel, -w - .01f, w + .01f, .70f, y0, 0, d + .012f, ink::black, Whole); p.slab(K::Enamel, -w - .01f, w + .01f, y1, y1 + .055f, 0, d + .012f, ink::black, Whole);
        for (float x : { -w, w - .012f }) for (float z : { .005f, d - .007f }) p.slab(K::Enamel, x, x + .012f, y0, y1, z, z + .012f, ink::black, Whole);
        p.face(p.glow(), -w + .01f, w - .01f, y0, y1, .012f, Vec3(.05f, .22f, .30f)); p.face(p.glow(), -w + .06f, w - .06f, y1 - .06f, y1 - .01f, .016f, Vec3(.20f, .48f, .52f));
        p.floor(K::Plaster, -w + .01f, w - .01f, .015f, d - .01f, y0 + .02f, Vec3(.55f, .46f, .28f));
        for (int i = 0; i < 26; ++i) p.ball(K::Stone, g.in(-w + .05f, w - .05f), y0 + .022f, g.in(.05f, d - .05f), .014f, i % 3 ? .010f : .012f, .014f, i % 3 ? Vec3(.40f, .34f, .26f) : ink::white * .8f, 3, 5);
        p.ball(K::Stone, -.30f, y0 + .06f, .18f, .11f, .08f, .08f, Vec3(.24f, .24f, .25f), 4, 7); p.ball(K::Stone, -.20f, y0 + .04f, .24f, .06f, .05f, .05f, Vec3(.30f, .28f, .26f), 4, 6);
        for (float s : { -1.0f, 1.0f }) p.slab(K::Stone, .22f + s * .05f - .014f, .22f + s * .05f + .014f, y0 + .02f, y0 + .15f, .13f, .20f, ink::stone * .8f, Whole); p.slab(K::Stone, .145f, .295f, y0 + .15f, y0 + .18f, .12f, .21f, ink::stone, Whole);
        for (int i = 0; i < 11; ++i) { const float x = i < 6 ? g.in(.34f, .48f) : g.in(-.10f, .06f), z = g.in(.05f, .30f), h = g.in(.16f, .38f); for (int k = 0; k < 4; ++k) { const float a = (float)k / 4.0f, b = (float)(k + 1) / 4.0f; const Vec3 q0(x + .02f * std::sin(5 * a + (float)i), y0 + .02f + h * a, z), q1(x + .02f * std::sin(5 * b + (float)i), y0 + .02f + h * b, z), s(.011f * (1.1f - a), 0, .004f), s1(.011f * (1.1f - b), 0, .004f); p.sheet(p.of(K::Grass), Vec3(0, 0, 1), q0 - s, q0 + s, q1 + s1, q1 - s1, i % 2 ? Vec3(.10f, .34f, .10f) : Vec3(.30f, .16f, .10f), true); } }
        p.solid(-.55f, .55f, 0, 1.31f, 0, .42f);
        break;
    }
    case 1: {                                                      // a board with a landscape and an oval of track; the train is the mover's
        for (float s : { -.55f, .55f }) { for (float z : { -.30f, .30f }) p.slab(K::Wood, s - .025f, s + .025f, 0, .66f, z - .025f, z + .025f, ink::oak, Standing); p.slab(K::Wood, s - .015f, s + .015f, .15f, .20f, -.28f, .28f, ink::oak, Whole); }
        p.slab(K::Wood, -.65f, .65f, .66f, .72f, -.39f, .39f, c.a, Left | Right | Front | Back | Under);
        p.floor(K::Grass, -.65f, .65f, -.39f, .39f, .72f, Vec3(.42f, .52f, .24f));
        auto oval = [](float t, float r) { const float a = TWO_PI * t; const float q = std::cos(a), s = std::sin(a); return Vec3((.26f + r) * q + (q > 0 ? .24f : -.24f) * std::min(1.0f, 6 * std::fabs(q)), 0, (.26f + r) * s); };
        const int k = 40;
        for (int i = 0; i < k; ++i) {
            const float a = (float)i / (float)k, b = (float)(i + 1) / (float)k; const Vec3 u(0, .7215f, 0);
            p.sheet(p.of(K::Stone), Vec3(0, 1, 0), oval(a, -.028f) + u, oval(b, -.028f) + u, oval(b, .028f) + u, oval(a, .028f) + u, Vec3(.30f, .27f, .23f));
            for (float r : { -.012f, .012f }) bar(p, oval(a, r) + Vec3(0, .7265f, 0), oval(b, r) + Vec3(0, .7265f, 0), .0018f, ink::chrome, K::Chrome, 3);
            const Vec3 m0 = oval(a, -.020f), m1 = oval(a, .020f), d = normalizeSafe(cross(Vec3(0, 1, 0), m1 - m0), Vec3(1, 0, 0)) * .004f; p.sheet(p.of(K::Varnished), Vec3(0, 1, 0), m0 - d + Vec3(0, .7235f, 0), m1 - d + Vec3(0, .7235f, 0), m1 + d + Vec3(0, .7235f, 0), m0 + d + Vec3(0, .7235f, 0), ink::walnut);
        }
        // A hill with a tunnel over the long side at the back.
        for (int i = 0; i < 6; ++i) { const float a = PI * (float)i / 6.0f, b = PI * (float)(i + 1) / 6.0f; auto at = [](float t, float r, float x) { return Vec3(x, .72f + r * .9f * std::sin(t), -.26f + r * std::cos(t)); }; for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::Stone), Vec3(s, 0, 0), at(a, .052f, .05f + s * .20f), at(b, .052f, .05f + s * .20f), at(b, .085f, .05f + s * .20f), at(a, .085f, .05f + s * .20f), ink::stone); const Vec3 up(0, std::sin(.5f * (a + b)), std::cos(.5f * (a + b))); p.sheet(p.of(K::Grass), up, at(a, .085f, -.15f), at(b, .085f, -.15f), at(b, .115f, .05f), at(a, .115f, .05f), Vec3(.34f, .44f, .20f)); p.sheet(p.of(K::Grass), up, at(a, .115f, .05f), at(b, .115f, .05f), at(b, .085f, .25f), at(a, .085f, .25f), Vec3(.38f, .48f, .22f)); p.sheet(p.of(K::Stone), -up, at(a, .052f, -.15f), at(b, .052f, -.15f), at(b, .052f, .25f), at(a, .052f, .25f), ink::black * 2.0f); }
        static const Vec3 kHouse[4] = { { .50f, .16f, .10f }, { .60f, .52f, .34f }, { .30f, .36f, .42f }, { .55f, .55f, .50f } };
        for (int i = 0; i < 7; ++i) { const float x = -.33f + .11f * (float)i, z = i % 2 ? .06f : -.07f, h = .05f + .012f * (float)(i % 3); p.slab(K::Brick, x - .032f, x + .032f, .72f, .72f + h, z - .026f, z + .026f, kHouse[i % 4]); for (float s : { -1.0f, 1.0f }) { p.sheet(p.of(K::Stone), Vec3(0, 1, s), Vec3(x - .036f, .72f + h, z + s * .030f), Vec3(x + .036f, .72f + h, z + s * .030f), Vec3(x + .036f, .75f + h, z), Vec3(x - .036f, .75f + h, z), Vec3(.16f, .08f, .07f)); p.sheet(p.of(K::Brick), Vec3(s, 0, 0), Vec3(x + s * .032f, .72f + h, z - .026f), Vec3(x + s * .032f, .72f + h, z + .026f), Vec3(x + s * .032f, .748f + h, z), Vec3(x + s * .032f, .748f + h, z), kHouse[i % 4]); p.face(p.glow(), x + s * .015f - .006f, x + s * .015f + .006f, .735f, .752f, z + .0265f, ink::warm); } }
        p.slab(K::SignBoard, .10f, .32f, .72f, .735f, .305f, .37f, ink::stone, Standing); p.slab(K::SignBoard, .12f, .30f, .775f, .782f, .30f, .37f, ink::red * .8f, Whole); for (float x : { .13f, .285f }) bar(p, Vec3(x, .735f, .355f), Vec3(x, .776f, .355f), .0035f, ink::white, K::SignBoard, 4);
        for (int i = 0; i < 16; ++i) { const float a = 2.4f * (float)i; Vec3 q = i % 2 ? oval(.39f * (float)i, .075f) : oval(.39f * (float)i, -.09f); q.x = clampf(q.x, -.62f, .62f); q.z = clampf(q.z, -.36f, .36f); if (std::fabs(q.x - .05f) < .28f && q.z < -.10f) continue; p.pipe(p.of(K::Grass), Vec3(q.x, .725f, q.z), Vec3(q.x, .775f + .012f * std::sin(a), q.z), .018f, .001f, Vec3(.10f, .28f, .09f), 5); }
        p.solid(-.65f, .65f, 0, .80f, -.39f, .39f);
        break;
    }
    case 2:                                                        // long case; the face and pendulum move
        p.slab(K::Wood, -.22f, .22f, 0, .42f, .01f, .27f, c.a, Whole); p.slab(K::Wood, -.24f, .24f, 0, .08f, 0, .29f, c.b, Whole); p.slab(K::Wood, -.15f, .15f, .12f, .36f, .27f, .278f, c.a * 1.2f, Whole);
        for (float x : { -.16f, .13f }) p.slab(K::Wood, x, x + .03f, .42f, 1.42f, .02f, .23f, c.a, Whole); p.face(p.of(K::Wood), -.13f, .13f, .42f, 1.42f, .03f, c.b * .7f); p.slab(K::Wood, -.13f, .13f, .42f, .50f, .20f, .235f, c.a, Whole); p.slab(K::Wood, -.13f, .13f, 1.34f, 1.42f, .20f, .235f, c.a, Whole);
        for (float x : { -.07f, .07f }) { p.pipe(p.of(K::Bronze), Vec3(x, .90f, .07f), Vec3(x, 1.10f, .07f), .020f, .020f, ink::brass, 8); bar(p, Vec3(x, 1.10f, .07f), Vec3(x, 1.40f, .07f), .002f, ink::brass, K::Bronze, 3); }
        p.slab(K::Wood, -.21f, .21f, 1.42f, 1.84f, .01f, .255f, c.a, Whole); p.slab(K::Wood, -.24f, .24f, 1.40f, 1.44f, 0, .28f, c.b, Whole); p.slab(K::Wood, -.24f, .24f, 1.84f, 1.88f, 0, .29f, c.b, Whole);
        p.sheet(p.of(K::Wood), Vec3(0, 0, 1), Vec3(-.22f, 1.88f, .26f), Vec3(.22f, 1.88f, .26f), Vec3(.05f, 1.97f, .26f), Vec3(-.05f, 1.97f, .26f), c.a, true); p.ball(K::Bronze, 0, 1.97f, .255f, .022f, .026f, .022f, ink::brass, 4, 7);
        p.disc(p.of(K::Bronze), Vec3(0, 1.63f, .2565f), Vec3(0, 0, 1), .165f, ink::brass, 24); p.disc(p.of(K::Plaster), Vec3(0, 1.63f, .2580f), Vec3(0, 0, 1), .150f, ink::white, 24);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12.0f; const Vec3 d(std::sin(a), std::cos(a), 0), s(d.y, -d.x, 0), o(0, 1.63f, .2592f); p.sheet(p.of(K::Moulded), Vec3(0, 0, 1), o + d * .112f - s * .004f, o + d * .112f + s * .004f, o + d * .138f + s * .006f, o + d * .138f - s * .006f, ink::black); }
        p.solid(-.24f, .24f, 0, 1.97f, 0, .29f);
        break;
    case 3:                                                        // the earth
        p.turnedOn(K::Wood, 0, 0, .15f, { { .10f, 0 }, { .10f, .02f }, { .04f, .035f }, { .018f, .06f }, { .018f, .095f } }, c.a, 12);
        for (int i = 0; i < 12; ++i) { const float a = -1.2f + PI * (float)i / 12.0f, b = a + PI / 12.0f; bar(p, Vec3(.142f * std::cos(a), .25f + .142f * std::sin(a), .15f), Vec3(.142f * std::cos(b), .25f + .142f * std::sin(b), .15f), .006f, ink::brass, K::Bronze, 4); }
        p.ball(K::Plaster, 0, .25f, .15f, .13f, .13f, .13f, Vec3(.12f, .28f, .38f), 9, 16);
        for (int i = 0; i < 19; ++i) { const float a = 1.9f * (float)i + .7f * std::sin((float)i), v = .75f * std::sin(2.1f * (float)i), s = std::sqrt(1 - v * v); const Vec3 d(s * std::sin(a), v, s * std::cos(a)); const float r = g.in(.018f, .042f); p.disc(p.of(K::Plaster), Vec3(0, .25f, .15f) + d * (.1325f), d, r, i % 3 ? Vec3(.50f, .43f, .20f) : Vec3(.26f, .38f, .16f), 6); }
        p.ball(K::Bronze, .052f, .384f, .15f, .010f, .010f, .010f, ink::brass, 3, 6); p.ball(K::Bronze, 0, .405f, .15f, .001f, .001f, .001f, ink::brass, 2, 3);
        break;
    case 4: {                                                      // a brass tube on three legs
        for (int i = 0; i < 3; ++i) { const float a = 2.094f * (float)i + .5236f; bar(p, Vec3(.27f * std::sin(a), .01f, .27f * std::cos(a)), Vec3(.03f * std::sin(a), 1.12f, .03f * std::cos(a)), .015f, ink::walnut, K::Varnished, 6); bar(p, Vec3(0, .55f, 0), Vec3(.155f * std::sin(a), .55f, .155f * std::cos(a)), .006f, c.b); }
        p.turnedOn(K::Metal, 0, 1.10f, 0, { { .045f, 0 }, { .05f, .03f }, { .02f, .05f }, { .018f, .12f } }, c.b, 9);
        const Vec3 d = normalize(Vec3(0, .72f, 1)), o(0, 1.25f, 0); auto along = [&](float t) { return o + d * t; };
        p.pipe(p.of(K::Enamel), along(-.17f), along(.24f), .040f, .040f, c.a, 12); p.pipe(p.of(K::Enamel), along(.24f), along(.33f), .052f, .052f, c.a * 1.1f, 12); p.disc(p.of(K::Enamel), along(.331f), d, .044f, ink::pane, 12); p.pipe(p.of(K::Enamel), along(-.28f), along(-.17f), .026f, .026f, c.b, 10); p.pipe(p.of(K::Enamel), along(-.32f), along(-.28f), .032f, .032f, ink::black, 10);
        for (float t : { -.10f, .18f }) p.pipe(p.of(K::Enamel), along(t), along(t + .015f), .044f, .044f, c.b, 12); p.pipe(p.of(K::Enamel), along(-.16f) + Vec3(.05f, .03f, 0), along(.02f) + Vec3(.05f, .03f, 0), .012f, .015f, ink::black, 7);
        p.solid(-.17f, .17f, 0, 1.4f, -.17f, .17f);
        break;
    }
    case 5:                                                        // a typewriter
        pad(p, -.19f, .19f, 0, .07f, .02f, .33f, .02f, c.a, K::Metal); pad(p, -.175f, .175f, .06f, .165f, .03f, .20f, .03f, c.a, K::Metal);
        p.sheet(p.of(K::Enamel), Vec3(0, 1, .5f), Vec3(-.15f, .075f, .32f), Vec3(.15f, .075f, .32f), Vec3(.15f, .125f, .20f), Vec3(-.15f, .125f, .20f), ink::black);
        for (int j = 0; j < 4; ++j) for (int i = 0; i < 10; ++i) { const float x = -.130f + .0275f * (float)i + .006f * (float)j, z = .308f - .030f * (float)j, y = .087f + .0125f * (float)j; p.turnedOn(K::Enamel, x, y, z, { { .010f, 0 }, { .0105f, .006f }, { 0, .007f } }, ink::cream, 6); }
        p.slab(K::Enamel, -.075f, .075f, .068f, .080f, .322f, .3295f, ink::black, Whole);
        p.pipe(p.of(K::Plaster), Vec3(-.175f, .185f, .09f), Vec3(.175f, .185f, .09f), .022f, .022f, ink::black, 9); for (float s : { -1.0f, 1.0f }) p.pipe(p.of(K::Metal), Vec3(s * .175f, .185f, .09f), Vec3(s * .195f, .185f, .09f), .016f, .016f, ink::chrome, 9); bar(p, Vec3(-.175f, .20f, .10f), Vec3(-.190f, .225f, .15f), .004f, ink::chrome);
        p.sheet(p.of(K::Paper), Vec3(0, 0, 1), Vec3(-.10f, .19f, .068f), Vec3(.10f, .19f, .068f), Vec3(.10f, .238f, .045f), Vec3(-.10f, .238f, .045f), ink::paper, true); p.text(p.of(K::Paper), "OSPREY", 0, .148f, .2008f, .018f, ink::brass, { .15f });
        break;
    case 6:                                                        // a bottle on its side
        for (float x : { -.10f, .08f }) p.slab(K::Wood, x, x + .02f, 0, .055f, .03f, .13f, c.a, Whole); p.slab(K::Wood, -.13f, .13f, 0, .012f, .02f, .14f, c.b, Whole);
        for (int i = 0; i < 12; ++i) {                             // glass only behind and below, so that one sees in
            const float a = TWO_PI * (float)i / 12.0f, b = a + TWO_PI / 12.0f, m = .5f * (a + b); if (std::cos(m) > .35f || std::sin(m) > .75f) continue;
            const Vec3 o(0, .115f, .08f), u(0, std::sin(a), std::cos(a)), v(0, std::sin(b), std::cos(b)); p.sheet(p.of(K::Metal), Vec3(0, -std::sin(m), -std::cos(m)), o + u * .066f + Vec3(-.17f, 0, 0), o + v * .066f + Vec3(-.17f, 0, 0), o + v * .066f + Vec3(.10f, 0, 0), o + u * .066f + Vec3(.10f, 0, 0), Vec3(.22f, .34f, .32f), true); p.sheet(p.of(K::Metal), Vec3(1, 0, 0), o + u * .066f + Vec3(.10f, 0, 0), o + v * .066f + Vec3(.10f, 0, 0), o + v * .018f + Vec3(.15f, 0, 0), o + u * .018f + Vec3(.15f, 0, 0), Vec3(.24f, .36f, .33f), true);
        }
        p.pipe(p.of(K::Metal), Vec3(.15f, .115f, .08f), Vec3(.19f, .115f, .08f), .018f, .017f, Vec3(.22f, .34f, .32f), 9); p.pipe(p.of(K::Wood), Vec3(.188f, .115f, .08f), Vec3(.207f, .115f, .08f), .014f, .016f, ink::pine, 8); p.disc(p.of(K::Metal), Vec3(-.171f, .115f, .08f), Vec3(-1, 0, 0), .066f, Vec3(.22f, .34f, .32f), 12);
        p.floor(K::Plaster, -.165f, .098f, .025f, .135f, .082f, Vec3(.10f, .22f, .34f)); p.pipe(p.of(K::Wood), Vec3(-.10f, .092f, .08f), Vec3(.05f, .092f, .08f), .011f, .010f, ink::walnut, 6);
        for (int i = 0; i < 3; ++i) { const float x = -.075f + .048f * (float)i; bar(p, Vec3(x, .09f, .08f), Vec3(x, .165f, .08f), .0012f, ink::walnut, K::Wood, 3); for (int k = 0; k < 2; ++k) p.sheet(p.of(K::Plaster), Vec3(.3f, 0, 1), Vec3(x - .017f, .108f + .026f * (float)k, .082f), Vec3(x + .017f, .108f + .026f * (float)k, .082f), Vec3(x + .013f, .131f + .026f * (float)k, .085f), Vec3(x - .013f, .131f + .026f * (float)k, .085f), ink::white, true); }
        break;
    case 7: {                                                      // pinball, seen from its short side
        for (float x : { -.29f, .29f }) { p.pipe(p.of(K::Chrome), Vec3(x, 0, .60f), Vec3(x, .62f, .60f), .016f, .022f, ink::chrome, 7); p.pipe(p.of(K::Chrome), Vec3(x, 0, .06f), Vec3(x, .70f, .06f), .016f, .022f, ink::chrome, 7); }
        for (float s : { -1.0f, 1.0f }) { const float x = s * .325f; p.sheet(p.of(K::Wood), Vec3(s, 0, 0), Vec3(x, .60f, .02f), Vec3(x, .52f, .64f), Vec3(x, .86f, .64f), Vec3(x, 1.02f, .02f), c.a); p.sheet(p.of(K::Wood), Vec3(-s, 0, 0), Vec3(x - s * .02f, .60f, .02f), Vec3(x - s * .02f, .52f, .64f), Vec3(x - s * .02f, .86f, .64f), Vec3(x - s * .02f, 1.02f, .02f), c.a * .8f); p.sheet(p.of(K::Metal), Vec3(0, 1, .2f), Vec3(x - s * .02f, .861f, .64f), Vec3(x, .861f, .64f), Vec3(x, 1.021f, .02f), Vec3(x - s * .02f, 1.021f, .02f), ink::chrome); }
        p.slab(K::SignBoard, -.325f, .325f, .52f, .86f, .625f, .645f, c.a, Whole); p.sheet(p.of(K::SignBoard), Vec3(0, -1, 0), Vec3(-.32f, .60f, .02f), Vec3(.32f, .60f, .02f), Vec3(.32f, .52f, .64f), Vec3(-.32f, .52f, .64f), ink::black);
        auto field = [](float x, float t, float lift) { return Vec3(x, .965f - .16f * t + lift, .06f + .57f * t); };
        p.sheet(p.of(K::Plaster), Vec3(0, 1, .2f), field(-.305f, 0, 0), field(.305f, 0, 0), field(.305f, 1, 0), field(-.305f, 1, 0), Vec3(.06f, .10f, .24f));
        for (int i = 0; i < 3; ++i) { const Vec3 q = field(-.13f + .13f * (float)i, .30f - .10f * (float)(i % 2), .004f); p.turnedOn(K::Moulded, q.x, q.y, q.z, { { .035f, 0 }, { .030f, .03f }, { .042f, .035f }, { .042f, .043f }, { 0, .043f } }, ink::red, 10); p.disc(p.glow(), q + Vec3(0, .0445f, 0), Vec3(0, 1, 0), .028f, i % 2 ? ink::neonBlue : ink::warm, 9); }
        for (int i = 0; i < 11; ++i) { const Vec3 q = field(-.24f + .048f * (float)i, .52f + .08f * std::sin(1.9f * (float)i), .003f); p.disc(p.glow(), q, Vec3(0, 1, .25f), .011f, i % 3 ? ink::yellow : ink::neonPink, 7); }
        for (float s : { -1.0f, 1.0f }) { bar(p, field(s * .13f, .84f, .014f), field(s * .035f, .90f, .014f), .009f, ink::white, K::Plaster); bar(p, field(s * .25f, .66f, .014f), field(s * .14f, .82f, .014f), .006f, ink::red, K::Plaster); bar(p, Vec3(s * .325f, .80f, .56f), Vec3(s * .338f, .80f, .56f), .013f, ink::red, K::Plaster, 7); } bar(p, Vec3(.26f, .72f, .645f), Vec3(.26f, .72f, .66f), .015f, ink::chrome, K::Metal, 8);
        p.slab(K::Wood, -.325f, .325f, 1.02f, 1.70f, .02f, .16f, c.a, Whole); p.face(p.glow(), -.29f, .29f, 1.09f, 1.66f, .161f, Vec3(.10f, .06f, .26f)); p.disc(p.glow(), Vec3(.13f, 1.46f, .163f), Vec3(0, 0, 1), .10f, Vec3(.95f, .72f, .30f), 18); for (int i = 0; i < 6; ++i) { const float x = -.27f + .095f * (float)i, h = .08f + .05f * std::fabs(std::sin(2.3f * (float)i)); p.face(p.of(K::Plaster), x, x + .08f, 1.20f, 1.24f + h, .165f, ink::black); }
        p.text(p.glow(), "NIGHT FERRY", 0, 1.605f, .1665f, .055f, ink::neonPink, { .20f }); for (int i = 0; i < 4; ++i) { p.face(p.of(K::Plaster), -.21f + .11f * (float)i, -.12f + .11f * (float)i, 1.115f, 1.17f, .165f, ink::black); } p.text(p.glow(), "07 4120", -.01f, 1.142f, .1665f, .034f, ink::warm, { .16f });
        p.solid(-.325f, .325f, 0, .95f, .02f, .65f); p.solid(-.325f, .325f, .95f, 1.70f, 0, .17f);
        break;
    }
    default: {                                                     // a cat asleep
        pad(p, -.26f, .26f, 0, .11f, -.22f, .22f, .05f, c.a); for (float s : { -.255f, .255f }) p.slab(K::Plaster, s - .004f, s + .004f, .045f, .058f, -.21f, .21f, c.b, Whole);
        const Vec3 fur(.40f, .19f, .06f); p.ball(K::Plaster, .01f, .185f, -.02f, .165f, .085f, .12f, fur, 7, 12); p.ball(K::Plaster, .075f, .195f, -.03f, .09f, .092f, .105f, fur * .85f, 6, 9);
        p.ball(K::Plaster, -.125f, .185f, .075f, .062f, .054f, .058f, fur * 1.12f, 6, 9); for (float s : { -1.0f, 1.0f }) for (float o : { -1.0f, 1.0f }) nymesh::tri(p.of(K::Plaster), p.f.dir(0, 0, o), p.f.at(-.125f + s * .050f, .215f, .072f), p.f.at(-.125f + s * .012f, .230f, .072f), p.f.at(-.125f + s * .042f, .278f, .066f), fur * .8f);
        for (float s : { -1.0f, 1.0f }) bar(p, Vec3(-.125f + s * .034f, .190f, .130f), Vec3(-.125f + s * .012f, .186f, .134f), .0025f, ink::black, K::Moulded, 3); p.ball(K::Moulded, -.125f, .174f, .134f, .007f, .005f, .004f, ink::pink, 3, 5);
        for (int i = 0; i < 8; ++i) { const float a = 1.5f - .32f * (float)i, b = a - .32f; bar(p, Vec3(.155f * std::cos(a) + .01f, .135f, .125f * std::sin(a) + .055f), Vec3(.155f * std::cos(b) + .01f, .135f, .125f * std::sin(b) + .055f), .019f - .001f * (float)i, i % 2 ? fur * .7f : fur, K::Plaster, 6); }
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) { const float x = -.055f + .045f * (float)i, a = .5f + .5f * (float)k, b = a + .5f; auto at = [&](float t) { const float s = std::sqrt(std::max(0.0f, 1 - sq((x - .01f) / .165f))); return Vec3(x, .185f + .087f * s * std::sin(t), -.02f + .122f * s * std::cos(t)); }; bar(p, at(a), at(b), .005f, fur * .5f, K::Plaster, 3); }
    } }
}

void drawTrophy(Pen p, int n, const Coat&) {
    const Vec3 gold(.64f, .45f, .13f), silver(.60f, .61f, .62f);
    Dice g(0x7207u + (uint32_t)n);
    switch (n) {
    case 0:                                                        // a cup with two ears, a ball in it
        plinth(p, 0, .10f, .085f, .085f, .08f, "RACK"); p.turnedOn(K::Metal, 0, .08f, .10f, { { .05f, 0 }, { .045f, .015f }, { .015f, .035f }, { .012f, .085f }, { .05f, .13f }, { .075f, .22f }, { .080f, .27f }, { .072f, .27f }, { .045f, .16f }, { 0, .15f } }, gold, 14);
        for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) { const float a = -1.3f + .52f * (float)i, b = a + .52f; bar(p, Vec3(s * (.07f + .040f * std::cos(a)), .275f + .055f * std::sin(a), .10f), Vec3(s * (.07f + .040f * std::cos(b)), .275f + .055f * std::sin(b), .10f), .006f, gold, K::Metal, 5); }
        p.ball(K::Plaster, 0, .365f, .10f, .050f, .050f, .050f, ink::black, 7, 11); p.disc(p.of(K::Plaster), Vec3(0, .368f, .1505f), Vec3(0, .1f, 1), .022f, ink::white, 10); p.text(p.of(K::Plaster), "8", 0, .369f, .1520f, .026f, ink::black, { .2f });
        break;
    case 1:                                                        // the king
        plinth(p, 0, .10f, .095f, .095f, .07f, "PARK OPEN"); p.turnedOn(K::Stone, 0, .07f, .10f, { { .075f, 0 }, { .078f, .025f }, { .055f, .04f }, { .058f, .055f }, { .034f, .085f }, { .026f, .18f }, { .036f, .205f }, { .054f, .215f }, { .030f, .225f }, { .030f, .235f }, { .050f, .305f }, { .044f, .318f }, { .015f, .332f }, { 0, .336f } }, ink::white, 16);
        p.slab(K::Stone, -.007f, .007f, .40f, .455f, .093f, .107f, ink::white, Whole); p.slab(K::Stone, -.022f, .022f, .425f, .438f, .093f, .107f, ink::white, Whole);
        break;
    case 2: {                                                      // a board with three darts and a card
        const Vec3 o(0, .30f, 0); for (int i = 0; i < 28; ++i) { const float a = TWO_PI * (float)i / 28.0f, b = a + TWO_PI / 28.0f; p.sheet(p.of(K::SignBoard), Vec3(std::cos(a), std::sin(a), 0), o + Vec3(.295f * std::cos(a), .295f * std::sin(a), 0), o + Vec3(.295f * std::cos(b), .295f * std::sin(b), 0), o + Vec3(.295f * std::cos(b), .295f * std::sin(b), .04f), o + Vec3(.295f * std::cos(a), .295f * std::sin(a), .04f), ink::black); }
        p.disc(p.of(K::Moulded), o + Vec3(0, 0, .040f), Vec3(0, 0, 1), .295f, ink::black, 28);
        for (int i = 0; i < 20; ++i) { const float a = TWO_PI * ((float)i - .5f) / 20.0f, b = a + TWO_PI / 20.0f; auto at = [&](float t, float r, float z) { return o + Vec3(r * std::sin(t), r * std::cos(t), z); }; p.sheet(p.of(K::Moulded), Vec3(0, 0, 1), at(a, .024f, .0412f), at(b, .024f, .0412f), at(b, .225f, .0412f), at(a, .225f, .0412f), i % 2 ? ink::cream : ink::black * 1.4f); for (float r : { .130f, .213f }) p.sheet(p.of(K::Moulded), Vec3(0, 0, 1), at(a, r, .0422f), at(b, r, .0422f), at(b, r + .013f, .0422f), at(a, r + .013f, .0422f), i % 2 ? ink::green * 1.6f : ink::red); }
        p.disc(p.of(K::Moulded), o + Vec3(0, 0, .0425f), Vec3(0, 0, 1), .024f, ink::green * 1.6f, 12); p.disc(p.of(K::Moulded), o + Vec3(0, 0, .0435f), Vec3(0, 0, 1), .010f, ink::red, 10);
        for (int i = 0; i < 3; ++i) { const Vec3 q = o + Vec3(-.012f + .016f * (float)i, .137f + .004f * (float)i, .042f); bar(p, q, q + Vec3(0, .004f, .030f), .003f, ink::brass); p.sheet(p.of(K::Moulded), Vec3(1, 0, 0), q + Vec3(0, -.010f, .030f), q + Vec3(0, .018f, .030f), q + Vec3(0, .018f, .056f), q + Vec3(0, -.010f, .056f), ink::red, true); }
        p.face(p.of(K::Paper), .06f, .20f, .03f, .11f, .0450f, ink::paper); p.text(p.of(K::Paper), "OUT!", .13f, .07f, .0462f, .035f, ink::blue, { .13f, .25f });
        break;
    }
    case 3: {                                                      // a ball, with names on it
        plinth(p, 0, .14f, .10f, .10f, .05f, "THE HOOP"); const Vec3 o(0, .18f, .14f); const float r = .125f; p.ball(K::Plaster, o.x, o.y, o.z, r, r, r, Vec3(.50f, .20f, .06f), 9, 16);
        for (int i = 0; i < 20; ++i) { const float a = TWO_PI * (float)i / 20.0f, b = a + TWO_PI / 20.0f, q = r + .0012f; bar(p, o + Vec3(q * std::cos(a), 0, q * std::sin(a)), o + Vec3(q * std::cos(b), 0, q * std::sin(b)), .0022f, ink::black, K::Moulded, 3); bar(p, o + Vec3(0, q * std::cos(a), q * std::sin(a)), o + Vec3(0, q * std::cos(b), q * std::sin(b)), .0022f, ink::black, K::Moulded, 3); }
        for (int j = 0; j < 3; ++j) { float x = -.055f + .015f * (float)j; for (int i = 0; i < 9; ++i) { const float x1 = x + .011f, y0 = .035f - .035f * (float)j + g.in(-.009f, .009f), y1 = .035f - .035f * (float)j + g.in(-.009f, .009f); auto at = [&](float u, float v) { return o + Vec3(u, v, std::sqrt(std::max(0.0f, sq(r + .002f) - u * u - v * v))); }; bar(p, at(x, y0), at(x1, y1), .0016f, ink::black, K::Moulded, 3); x = x1; } }
        break;
    }
    case 4: {                                                      // the fish on its board
        p.slab(K::Varnished, -.46f, .46f, .03f, .39f, 0, .025f, ink::walnut, Whole); p.slab(K::Varnished, -.475f, .475f, .06f, .36f, 0, .020f, ink::oak, Whole);
        static const float t[8][3] = { { -.40f, .012f, .01f }, { -.34f, .050f, .024f }, { -.22f, .088f, .040f }, { -.06f, .100f, .044f }, { .10f, .080f, .036f }, { .22f, .050f, .024f }, { .30f, .028f, .013f }, { .34f, .026f, .008f } };
        for (int j = 0; j < 7; ++j) for (int i = 0; i < 6; ++i) { const float a = -HALF_PI + PI * (float)i / 6.0f, b = a + PI / 6.0f; auto at = [&](int k, float s) { return Vec3(t[k][0], .21f + t[k][1] * std::sin(s), .030f + 2 * t[k][2] * std::cos(s)); }; p.sheet(p.of(K::Metal), Vec3(0, std::sin(.5f * (a + b)), std::cos(.5f * (a + b))), at(j, a), at(j + 1, a), at(j + 1, b), at(j, b), lerp(Vec3(.62f, .60f, .50f), Vec3(.16f, .22f, .13f), (float)i / 5.0f) * (j % 2 ? 1.0f : .9f)); }
        p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(.33f, .20f, .04f), Vec3(.445f, .10f, .045f), Vec3(.415f, .21f, .045f), Vec3(.33f, .22f, .04f), Vec3(.30f, .24f, .12f), true); p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(.33f, .20f, .04f), Vec3(.415f, .21f, .045f), Vec3(.445f, .335f, .045f), Vec3(.33f, .22f, .04f), Vec3(.30f, .24f, .12f), true);
        p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(-.14f, .30f, .04f), Vec3(.10f, .285f, .04f), Vec3(.06f, .345f, .035f), Vec3(-.10f, .368f, .035f), Vec3(.26f, .20f, .10f), true); p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(-.17f, .19f, .112f), Vec3(-.07f, .15f, .115f), Vec3(-.06f, .20f, .118f), Vec3(-.17f, .215f, .112f), Vec3(.34f, .27f, .13f), true);
        p.ball(K::Plaster, -.325f, .235f, .070f, .012f, .012f, .006f, ink::yellow, 4, 8); p.ball(K::Plaster, -.325f, .235f, .075f, .006f, .006f, .004f, ink::black, 3, 6); bar(p, Vec3(-.395f, .20f, .045f), Vec3(-.345f, .188f, .075f), .003f, ink::black, K::Plaster, 3); p.slab(K::Metal, -.10f, .10f, .042f, .075f, .025f, .029f, ink::brass, Whole);
        break;
    }
    case 5:                                                        // OFF DUTY
        plinth(p, 0, .10f, .24f, .09f, .045f, nullptr); pad(p, -.22f, .22f, .045f, .225f, .035f, .165f, .025f, ink::yellow * .9f); p.face(p.glow(), -.19f, .19f, .075f, .185f, .1665f, Vec3(.95f, .78f, .42f)); p.text(p.of(K::Plaster), "OFF DUTY", 0, .130f, .1680f, .058f, ink::black, { .20f });
        break;
    case 6:                                                        // a satchel on a nail
        bar(p, Vec3(0, .72f, 0), Vec3(0, .725f, .05f), .008f, ink::iron); for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(s * .215f, .34f, .045f), Vec3(s * .180f, .34f, .045f), Vec3(-s * .005f, .715f, .030f), Vec3(s * .020f, .730f, .030f), Vec3(.16f, .10f, .05f), true);
        padUp(p, -.24f, .24f, 0, .37f, 0, .11f, .035f, Vec3(.13f, .17f, .10f)); p.sheet(p.of(K::Plaster), Vec3(0, .1f, 1), Vec3(-.225f, .13f, .128f), Vec3(.225f, .13f, .128f), Vec3(.235f, .375f, .100f), Vec3(-.235f, .375f, .100f), Vec3(.17f, .22f, .13f)); p.text(p.of(K::Plaster), "PARCELS", 0, .235f, .1255f, .050f, ink::cream, { .19f }); for (float x : { -.13f, .13f }) { p.slab(K::Plaster, x - .014f, x + .014f, .06f, .20f, .112f, .134f, Vec3(.20f, .12f, .06f), Whole); p.slab(K::Bronze, x - .02f, x + .02f, .115f, .145f, .134f, .138f, ink::brass, Whole); }
        break;
    case 7: {                                                      // a wheel
        plinth(p, 0, .08f, .12f, .07f, .07f, "BRIDGE RUN"); p.turnedOn(K::Metal, 0, .07f, .08f, { { .04f, 0 }, { .012f, .02f }, { .010f, .05f } }, silver, 10); hoop(p, 0, .272f, .08f, .145f, .015f, silver, K::Metal, 20); hoop(p, 0, .272f, .08f, .118f, .005f, silver * .8f, K::Metal, 18);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12.0f; bar(p, Vec3(.02f * std::cos(a + .4f), .272f + .02f * std::sin(a + .4f), .08f), Vec3(.118f * std::cos(a), .272f + .118f * std::sin(a), .08f), .0028f, silver, K::Metal, 3); } p.pipe(p.of(K::Metal), Vec3(0, .272f, .055f), Vec3(0, .272f, .105f), .022f, .022f, gold, 10);
        break;
    }
    case 8: {                                                      // a glazed case with compartments
        frameOf(p, .98f, .62f, 0, .035f, .075f, { ink::walnut, ink::brass * .6f }); p.face(p.of(K::Plaster), -.455f, .455f, .035f, .585f, .012f, Vec3(.05f, .09f, .10f));
        for (int i = 1; i < 5; ++i) p.slab(K::Varnished, -.455f + .182f * (float)i - .004f, -.455f + .182f * (float)i + .004f, .035f, .585f, .012f, .055f, ink::walnut, Front | Left | Right); for (int j = 1; j < 3; ++j) p.slab(K::Varnished, -.455f, .455f, .035f + .183f * (float)j - .004f, .035f + .183f * (float)j + .004f, .012f, .055f, ink::walnut, Front | Top | Under);
        for (int i = 0; i < 15; ++i) {
            const float x = -.364f + .182f * (float)(i % 5), y = .127f + .183f * (float)(i / 5), z = .022f;
            switch (i % 6) {
            case 0: hoop(p, x, y + .02f, z, .024f, .006f, ink::brass, K::Metal, 9); p.slab(K::Metal, x - .005f, x + .005f, y - .055f, y - .004f, z - .004f, z + .004f, ink::brass, Whole); p.slab(K::Metal, x + .005f, x + .022f, y - .053f, y - .040f, z - .004f, z + .004f, ink::brass, Whole); break;   // a key
            case 1: p.pipe(p.of(K::Metal), Vec3(x, y, z - .006f), Vec3(x, y, z + .004f), .038f, .036f, silver, 14); p.disc(p.of(K::Plaster), Vec3(x, y, z + .0052f), Vec3(0, 0, 1), .031f, ink::white, 14); bar(p, Vec3(x, y, z + .007f), Vec3(x + .008f, y + .022f, z + .007f), .0018f, ink::black, K::Plaster, 3); bar(p, Vec3(x, y, z + .007f), Vec3(x + .014f, y - .006f, z + .007f), .0018f, ink::black, K::Plaster, 3); p.ball(K::Metal, x, y + .046f, z, .008f, .010f, .005f, silver, 3, 6); break;   // a watch
            case 2: for (int k = 0; k < 4; ++k) p.pipe(p.of(K::Metal), Vec3(x - .03f + .021f * (float)k, y - .02f + .03f * (float)(k % 2), z), Vec3(x - .03f + .021f * (float)k, y - .02f + .03f * (float)(k % 2), z + .005f), .017f, .016f, k % 2 ? gold : Vec3(.45f, .20f, .09f), 10); break;                  // coins
            case 3: p.slab(K::Plaster, x - .045f, x + .045f, y - .027f, y + .027f, z - .006f, z, ink::cream, Whole); p.text(p.of(K::Plaster), "PIER 9", x, y, z + .0012f, .018f, ink::red, { .17f }); break;                                                                    // a ticket
            case 4: p.ball(K::Metal, x, y, z, .030f, .030f, .012f, i > 7 ? Vec3(.30f, .10f, .34f) : Vec3(.08f, .34f, .30f), 3, 6); hoop(p, x, y, z, .034f, .004f, gold, K::Metal, 12); break;                                                                                       // a brooch
            default: p.slab(K::Metal, x - .050f, x + .050f, y - .012f, y + .012f, z - .006f, z + .004f, silver, Whole); for (int k = 0; k < 8; ++k) p.slab(K::Plaster, x - .044f + .011f * (float)k, x - .037f + .011f * (float)k, y - .005f, y + .005f, z + .004f, z + .0055f, ink::black, Front); break;   // a mouth organ
            }
        }
        break;
    }
    default: {                                                     // the front page
        const Coat f{ ink::walnut, ink::brass }; frameOf(p, .62f, .82f, 0, .040f, .035f, f); p.face(p.of(K::Paper), -.27f, .27f, .04f, .78f, .010f, ink::green * .7f); p.face(p.of(K::Paper), -.225f, .225f, .08f, .74f, .012f, ink::paper);
        p.text(p.of(K::Plaster), "THE HARBOUR POST", 0, .705f, .0132f, .034f, ink::black, { .19f }); p.face(p.of(K::Plaster), -.215f, .215f, .676f, .679f, .0132f, ink::black); p.text(p.of(K::Plaster), "CITY SLEEPS", 0, .640f, .0132f, .050f, ink::black, { .24f }); p.text(p.of(K::Plaster), "SOUNDLY AGAIN", 0, .578f, .0132f, .043f, ink::black, { .24f });
        p.face(p.of(K::Plaster), -.215f, .075f, .33f, .54f, .0132f, Vec3(.26f, .25f, .23f)); p.face(p.of(K::Plaster), -.215f, .075f, .33f, .385f, .0140f, Vec3(.12f, .12f, .11f)); for (int i = 0; i < 5; ++i) { const float x = -.18f + .055f * (float)i, h = .070f + .008f * (float)(i % 3); p.face(p.of(K::Plaster), x - .017f, x + .017f, .345f, .345f + h, .0150f, i == 4 ? Vec3(.10f, .10f, .10f) : Vec3(.42f, .40f, .36f)); p.disc(p.of(K::Plaster), Vec3(x, .36f + h, .0156f), Vec3(0, 0, 1), .014f, Vec3(.50f, .46f, .40f), 8); }
        for (int k = 0; k < 13; ++k) p.face(p.of(K::Plaster), .095f, g.in(.18f, .215f), .335f + .0165f * (float)k, .340f + .0165f * (float)k, .0132f, Vec3(.24f, .23f, .20f)); for (int q = 0; q < 3; ++q) for (int k = 0; k < 13; ++k) { const float x = -.215f + .148f * (float)q; p.face(p.of(K::Plaster), x, x + (k == 12 ? .06f : .134f), .095f + .017f * (float)k, .100f + .017f * (float)k, .0132f, Vec3(.24f, .23f, .20f)); }
    } }
}

} // namespace nyhome
} // namespace pm
