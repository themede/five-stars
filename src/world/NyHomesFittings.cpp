// What is fixed in a home: kitchens, baths, heating, stairs, doors.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace { using K = NySkin; const Vec3 kEnamel(.70f, .70f, .67f); }

void radiator(Pen p, float w) {
    const int n = std::max(3, (int)(w / .075f)); const Vec3 col(.56f, .55f, .50f);
    for (int i = 0; i < n; ++i) { const float x = -.5f * w + w * ((float)i + .5f) / (float)n; p.slab(K::Metal, x - .027f, x + .027f, .08f, .68f, .05f, .19f, col * (i % 2 ? .92f : 1.0f), Whole); p.pipe(p.of(K::Metal), Vec3(x, .68f, .12f), Vec3(x, .71f, .12f), .05f, .025f, col, 6); }
    for (float x : { -.5f * w + .05f, .5f * w - .05f }) p.slab(K::Metal, x - .02f, x + .02f, 0, .08f, .07f, .17f, col * .8f);
    bar(p, Vec3(.5f * w, .16f, .12f), Vec3(.5f * w + .09f, .16f, .12f), .015f, ink::steel); bar(p, Vec3(.5f * w + .09f, .0f, .12f), Vec3(.5f * w + .09f, .20f, .12f), .015f, ink::steel); p.ball(K::Metal, .5f * w + .09f, .225f, .12f, .028f, .02f, .028f, ink::red * .7f, 3, 7);
    p.solid(-.5f * w, .5f * w, 0, .70f, 0, .20f, Surface::Metal);
}

void kitchen(Pen p, Pen t, float len, const Vec3& doors, const Vec3& top, float sink, float stove, int above, bool fridge) {
    const float from = fridge ? .70f : 0.0f, y = .90f;
    if (fridge) {
        pad(p, .02f, .66f, .04f, 1.52f, .03f, .62f, .06f, kEnamel, K::Enamel); p.slab(K::Enamel, .03f, .65f, .10f, 1.40f, .62f, .655f, kEnamel * 1.03f, Whole); p.slab(K::Enamel, .08f, .60f, 0, .05f, .08f, .58f, ink::black);
        p.slab(K::Chrome, .57f, .595f, .78f, 1.02f, .655f, .69f, ink::chrome, Whole); p.slab(K::Chrome, .09f, .30f, 1.27f, 1.31f, .655f, .662f, ink::chrome, Whole);
        for (int i = 0; i < 4; ++i) t.slab(K::Paper, .12f + .09f * (float)i, .19f + .09f * (float)i, .98f + .05f * (float)(i % 2), 1.08f + .06f * (float)(i % 3), .6555f, .6575f, i % 2 ? ink::paper : ink::sky, Front);
        p.solid(0, .68f, 0, 1.52f, 0, .67f, Surface::Metal);
    }
    // Carcass and top, with a gap for the stove.
    auto run = [&](float a, float b) {
        if (b - a < .10f) return;
        p.slab(K::SignBoard, a, b, .10f, y - .035f, .0f, .56f, doors, Left | Right | Front); p.slab(K::SignBoard, a + .01f, b - .01f, 0, .10f, .05f, .50f, ink::black, Front);
        const int n = std::max(1, (int)std::lround((b - a) / .48f));
        for (int i = 0; i < n; ++i) { const float x0 = lerpf(a, b, (float)i / (float)n) + .012f, x1 = lerpf(a, b, (float)(i + 1) / (float)n) - .012f; p.slab(K::Wood, x0, x1, .13f, .66f, .56f, .578f, doors * 1.08f, Whole); p.slab(K::Wood, x0, x1, .69f, .85f, .56f, .578f, doors * 1.08f, Whole); t.slab(K::Metal, .5f * (x0 + x1) - .05f, .5f * (x0 + x1) + .05f, .765f, .778f, .578f, .598f, ink::chrome, Whole); t.ball(K::Metal, x1 - .05f, .60f, .59f, .014f, .014f, .012f, ink::chrome, 3, 6); }
    };
    run(from, stove - .31f); run(stove + .31f, len);
    // The top is laid round the basin, so that the basin is a hole.
    const bool wet = sink > 0; const float s0 = sink - .23f, s1 = sink + .23f;
    auto board = [&](float a, float b) { if (b - a > .01f) p.slab(K::Stone, a, b, y - .035f, y, 0, .60f, top, Whole); };
    auto boards = [&](float a, float b) { if (b - a < .02f) return; if (!wet || s1 < a || s0 > b) { board(a, b); return; } board(a, s0); board(s1, b); p.slab(K::Stone, s0, s1, y - .035f, y, 0, .10f, top, Whole); p.slab(K::Stone, s0, s1, y - .035f, y, .50f, .60f, top, Whole); };
    boards(from, stove - .31f); boards(stove + .31f, len);
    if (wet) {
        p.floor(K::Brushed, s0, s1, .10f, .50f, y - .19f, ink::steel); p.face(p.of(K::Brushed), s0, s1, y - .19f, y, .10f, ink::steel * .9f); p.face(p.of(K::Brushed), s0, s1, y - .19f, y, .50f, ink::steel * .9f, -1);
        p.sheet(p.of(K::Brushed), Vec3(1, 0, 0), Vec3(s0, y - .19f, .10f), Vec3(s0, y - .19f, .50f), Vec3(s0, y, .50f), Vec3(s0, y, .10f), ink::steel * .85f); p.sheet(p.of(K::Brushed), Vec3(-1, 0, 0), Vec3(s1, y - .19f, .10f), Vec3(s1, y - .19f, .50f), Vec3(s1, y, .50f), Vec3(s1, y, .10f), ink::steel * .85f);
        bar(t, Vec3(sink, y, .05f), Vec3(sink, y + .24f, .05f), .013f, ink::chrome, K::Chrome, 7); bar(t, Vec3(sink, y + .24f, .05f), Vec3(sink, y + .24f, .24f), .011f, ink::chrome, K::Chrome, 7); bar(t, Vec3(sink, y + .24f, .24f), Vec3(sink, y + .19f, .24f), .011f, ink::chrome, K::Chrome, 7);
        for (float x : { -.09f, .09f }) t.turnedOn(K::Chrome, sink + x, y, .05f, { { .012f, 0 }, { .012f, .04f }, { .026f, .045f }, { .026f, .06f }, { 0, .06f } }, ink::chrome, 7);
    }
    // The stove: four rings, an oven door, a row of taps.
    p.slab(K::Metal, stove - .30f, stove + .30f, .03f, y, .0f, .58f, kEnamel, Whole); p.slab(K::Metal, stove - .26f, stove + .26f, .15f, .64f, .58f, .60f, ink::black * 2.0f, Whole); p.face(t.glow(), stove - .16f, stove + .16f, .30f, .50f, .6015f, Vec3(.10f, .045f, .015f)); p.slab(K::Metal, stove - .23f, stove + .23f, .60f, .615f, .60f, .64f, ink::chrome, Whole);
    p.slab(K::Metal, stove - .30f, stove + .30f, y, y + .20f, 0, .035f, kEnamel, Whole);
    for (int i = 0; i < 4; ++i) { const float x = stove + (i % 2 ? .14f : -.14f), z = i / 2 ? .42f : .18f; t.turnedOn(K::Metal, x, y, z, { { .095f, 0 }, { .095f, .012f }, { .075f, .012f } }, ink::black, 12); t.turnedOn(K::Metal, x, y, z, { { .035f, 0 }, { .035f, .014f }, { 0, .016f } }, ink::iron, 9); t.pipe(t.of(K::Plaster), Vec3(stove - .21f + .14f * (float)i, .765f, .58f), Vec3(stove - .21f + .14f * (float)i, .765f, .61f), .024f, .020f, ink::black, 8); }
    { const float x = stove + .14f, z = .18f; t.turnedOn(K::Enamel, x, y + .014f, z, { { .085f, 0 }, { .10f, .04f }, { .085f, .11f }, { .03f, .135f }, { .012f, .15f }, { .02f, .165f }, { 0, .17f } }, ink::red * .8f, 12); t.pipe(t.of(K::Enamel), Vec3(x - .08f, y + .07f, z), Vec3(x - .15f, y + .13f, z), .018f, .010f, ink::red * .8f, 6); for (int i = 0; i < 6; ++i) { const float a = PI * (float)i / 6.0f, b = PI * (float)(i + 1) / 6.0f; bar(t, Vec3(x + .075f * std::cos(a), y + .12f + .085f * std::sin(a), z), Vec3(x + .075f * std::cos(b), y + .12f + .085f * std::sin(b), z), .006f, ink::black, K::Enamel, 4); } }
    // Tiles behind, cupboards or a shelf above.
    const int n = (int)((len - from) / .15f);
    for (int j = 0; j < (above == 2 ? 1 : 3); ++j) for (int i = 0; i < n; ++i) { const float x0 = from + (len - from) * (float)i / (float)n, x1 = from + (len - from) * (float)(i + 1) / (float)n, y0 = y + .005f + .15f * (float)j; t.face(t.of(K::Stone), x0 + .003f, x1 - .003f, y0, y0 + .144f, .006f, j == 2 && i % 2 ? top : kEnamel * (1 - .04f * (float)((i * 7 + j) % 3))); }
    if (above == 1) {
        for (int k = 0; k < 2; ++k) { const float a = k ? stove + .32f : from, b = k ? len : stove - .32f; if (b - a < .30f) continue; p.slab(K::Wood, a, b, 1.52f, 2.12f, 0, .32f, doors, Whole); const int m = std::max(1, (int)std::lround((b - a) / .45f)); for (int i = 0; i < m; ++i) { const float x0 = lerpf(a, b, (float)i / (float)m) + .010f, x1 = lerpf(a, b, (float)(i + 1) / (float)m) - .010f; p.slab(K::Wood, x0, x1, 1.535f, 2.105f, .32f, .337f, doors * 1.08f, Whole); t.ball(K::Metal, x1 - .04f, 1.60f, .348f, .013f, .013f, .012f, ink::chrome, 3, 6); } }
        p.slab(K::Metal, stove - .30f, stove + .30f, 1.60f, 1.72f, 0, .42f, kEnamel * .9f, Whole); p.slab(K::Metal, stove - .10f, stove + .10f, 1.72f, 2.12f, 0, .20f, kEnamel * .9f);
    } else if (above == 0) {
        const float a = from + .05f, b = len - .05f; p.slab(K::Wood, a, b, 1.55f, 1.58f, 0, .24f, doors, Whole); for (float x : { a + .15f, b - .15f }) bar(p, Vec3(x, 1.55f, .20f), Vec3(x, 1.38f, .005f), .010f, ink::iron);
        Dice g(0x7E4u); for (float x = a + .10f; x < b - .08f; x += .135f) { const int kind = g.n(3); if (kind == 0) cup(t, x, 1.58f, .12f, g.chance(.5f) ? kEnamel : ink::sky); else if (kind == 1) t.turnedOn(K::Plaster, x, 1.58f, .12f, { { .045f, 0 }, { .048f, .13f }, { .040f, .15f }, { .046f, .155f }, { .046f, .175f }, { 0, .18f } }, g.chance(.5f) ? Vec3(.46f, .30f, .12f) : Vec3(.60f, .55f, .42f), 9); else for (int k = 0; k < 4; ++k) t.turnedOn(K::Plaster, x, 1.58f + .014f * (float)k, .12f, { { .035f, 0 }, { .058f, .018f }, { .054f, .018f } }, kEnamel, 10); }
    }
    p.solid(from, len, 0, y, 0, .60f); if (above == 1) p.solid(from, len, 1.52f, 2.12f, 0, .34f);
}

void tub(Pen p, float len, bool curtain, const Vec3& cloth) {
    const float x = .5f * len, w = .72f;
    for (float a : { -x + .16f, x - .16f }) for (float z : { .14f, w - .10f }) p.turnedOn(K::Bronze, a, 0, z, { { .045f, 0 }, { .02f, .05f }, { .045f, .13f } }, ink::brass, 6);
    // Walls out and in, a rolled rim, water in it.
    const Vec3 o[4] = { { -x + .07f, .11f, .08f }, { x - .07f, .11f, .08f }, { x - .07f, .11f, w - .05f }, { -x + .07f, .11f, w - .05f } }, u[4] = { { -x, .56f, .02f }, { x, .56f, .02f }, { x, .56f, w }, { -x, .56f, w } }, in[4] = { { -x + .06f, .56f, .08f }, { x - .06f, .56f, .08f }, { x - .06f, .56f, w - .06f }, { -x + .06f, .56f, w - .06f } };
    const Vec3 n[4] = { { 0, 0, -1 }, { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 } };
    for (int i = 0; i < 4; ++i) { const int j = (i + 1) % 4; p.sheet(p.of(K::Metal), n[i], o[i], o[j], u[j], u[i], kEnamel); p.sheet(p.of(K::Metal), Vec3(0, 1, 0), u[i], u[j], in[j], in[i], kEnamel * 1.08f); p.sheet(p.of(K::Metal), -n[i], in[i], in[j], in[j] - Vec3(0, .3f, 0), in[i] - Vec3(0, .3f, 0), kEnamel * .92f); }
    p.floor(K::Metal, -x + .06f, x - .06f, .08f, w - .06f, .27f, Vec3(.20f, .33f, .35f)); p.sheet(p.of(K::Metal), Vec3(0, -1, 0), o[0], o[1], o[2], o[3], kEnamel * .5f);
    for (float a : { -.06f, .06f }) { bar(p, Vec3(-x + .10f, .58f, .36f + a), Vec3(-x + .10f, .70f, .36f + a), .012f, ink::brass, K::Bronze, 6); p.ball(K::Bronze, -x + .10f, .71f, .36f + a, .024f, .014f, .024f, ink::white, 3, 7); } bar(p, Vec3(-x + .10f, .66f, .30f), Vec3(-x + .10f, .66f, .42f), .013f, ink::brass, K::Bronze, 6); bar(p, Vec3(-x + .10f, .66f, .36f), Vec3(-x + .22f, .62f, .36f), .013f, ink::brass, K::Bronze, 6);
    if (curtain) {
        bar(p, Vec3(-x, 2.0f, w - .02f), Vec3(x, 2.0f, w - .02f), .010f, ink::chrome); bar(p, Vec3(-x, 2.0f, .0f), Vec3(-x, 2.0f, w - .02f), .010f, ink::chrome); bar(p, Vec3(x, 2.0f, .0f), Vec3(x, 2.0f, w - .02f), .010f, ink::chrome);
        for (int i = 0; i < 7; ++i) { const float a = x - .075f * (float)i, d = i % 2 ? .03f : 0; p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(a, .25f, w + d), Vec3(a - .075f, .25f, w + .03f - d), Vec3(a - .075f, 1.98f, w - .02f), Vec3(a, 1.98f, w - .02f), cloth * (i % 2 ? .8f : 1.0f), true); }
        bar(p, Vec3(-x + .10f, .70f, .06f), Vec3(-x + .10f, 1.98f, .06f), .010f, ink::brass); bar(p, Vec3(-x + .10f, 1.98f, .06f), Vec3(-x + .25f, 2.02f, .25f), .010f, ink::brass); p.pipe(p.of(K::Bronze), Vec3(-x + .25f, 2.02f, .25f), Vec3(-x + .27f, 1.96f, .27f), .015f, .065f, ink::brass, 9);
    }
    p.solid(-x, x, 0, .58f, 0, w, Surface::Metal);
}
void basin(Pen p, Pen t) {
    p.turnedOn(K::Stone, 0, 0, .20f, { { .10f, 0 }, { .065f, .10f }, { .06f, .62f }, { .10f, .72f } }, kEnamel, 10); p.slab(K::Stone, -.26f, .26f, .72f, .84f, 0, .42f, kEnamel, Left | Right | Front | Under | Back);
    for (int i = 0; i < 4; ++i) { const Vec3 a[4] = { { -.26f, .84f, 0 }, { .26f, .84f, 0 }, { .26f, .84f, .42f }, { -.26f, .84f, .42f } }, b[4] = { { -.19f, .84f, .10f }, { .19f, .84f, .10f }, { .19f, .84f, .37f }, { -.19f, .84f, .37f } }, c[4] = { { -.12f, .75f, .15f }, { .12f, .75f, .15f }, { .12f, .75f, .32f }, { -.12f, .75f, .32f } }; const int j = (i + 1) % 4; p.sheet(p.of(K::Stone), Vec3(0, 1, 0), a[i], a[j], b[j], b[i], kEnamel * 1.05f); p.sheet(p.of(K::Stone), Vec3(0, 1, 0), b[i], b[j], c[j], c[i], kEnamel * .92f); if (!i) p.sheet(p.of(K::Stone), Vec3(0, 1, 0), c[0], c[1], c[2], c[3], kEnamel * .85f); }
    for (float x : { -.10f, .10f }) { bar(t, Vec3(x, .84f, .05f), Vec3(x, .90f, .05f), .010f, ink::chrome); bar(t, Vec3(x, .895f, .05f), Vec3(x, .885f, .12f), .008f, ink::chrome); t.ball(K::Chrome, x, .915f, .05f, .02f, .012f, .02f, ink::chrome, 3, 6); }
    p.slab(K::Wood, -.26f, .26f, 1.28f, 1.88f, 0, .10f, ink::white, Left | Right | Top | Under | Front); p.face(p.of(K::Metal), -.235f, .235f, 1.305f, 1.855f, .102f, ink::mirror); p.slab(K::Metal, -.27f, .27f, 1.12f, 1.13f, .0f, .11f, ink::mirror * .8f, Whole);
    cup(t, -.15f, 1.13f, .05f, ink::sky); bar(t, Vec3(-.15f, 1.14f, .05f), Vec3(-.12f, 1.30f, .055f), .004f, ink::red); t.pipe(t.of(K::Moulded), Vec3(.12f, 1.13f, .05f), Vec3(.12f, 1.21f, .05f), .022f, .018f, ink::green, 7);
    p.slab(p.glow(), -.16f, .16f, 1.93f, 1.97f, .02f, .06f, Vec3(1, .88f, .68f), Whole);
    p.solid(-.26f, .26f, 0, .84f, 0, .42f, Surface::Stone);
}
void toilet(Pen p) {
    p.turnedOn(K::Stone, 0, 0, .42f, { { .13f, 0 }, { .10f, .10f }, { .12f, .22f }, { .195f, .37f }, { .20f, .40f }, { .15f, .40f }, { .10f, .28f }, { 0, .25f } }, kEnamel, 14); p.turnedOn(K::Wood, 0, .402f, .42f, { { .205f, 0 }, { .205f, .022f }, { .14f, .022f }, { .14f, 0 } }, ink::oak, 14);
    p.slab(K::Stone, -.21f, .21f, 1.55f, 1.90f, .01f, .20f, kEnamel, Whole); p.pipe(p.of(K::Metal), Vec3(0, .35f, .10f), Vec3(0, 1.55f, .10f), .022f, .022f, ink::brass, 7); p.slab(K::Stone, -.08f, .08f, .20f, .38f, .02f, .30f, kEnamel, Whole); bar(p, Vec3(.23f, 1.05f, .12f), Vec3(.23f, 1.80f, .12f), .003f, ink::brass, K::Metal, 3); p.ball(K::Wood, .23f, 1.02f, .12f, .014f, .035f, .014f, ink::oak, 4, 6);
    p.slab(K::Wood, -.18f, .18f, .43f, .80f, .19f, .215f, ink::oak, Whole);
    p.solid(-.20f, .20f, 0, .42f, .0f, .63f, Surface::Stone);
}
void shower(Pen p, float w, float d, const Vec3& tile) {
    p.slab(K::Stone, 0, w, 0, .12f, 0, d, kEnamel, Whole); p.floor(K::Stone, .06f, w - .06f, .06f, d - .06f, .122f, kEnamel * .8f); p.disc(p.of(K::Metal), Vec3(.5f * w, .124f, .5f * d), Vec3(0, 1, 0), .04f, ink::steel, 9);
    for (int j = 0; j < 9; ++j) for (int i = 0; i < 6; ++i) { p.face(p.of(K::Stone), w * (float)i / 6.0f + .003f, w * (float)(i + 1) / 6.0f - .003f, .13f + .22f * (float)j, .344f + .22f * (float)j, .008f, tile * ((i + j) % 3 ? 1.0f : .85f)); }
    bar(p, Vec3(.5f * w, 1.0f, .03f), Vec3(.5f * w, 2.05f, .03f), .011f, ink::chrome); bar(p, Vec3(.5f * w, 2.05f, .03f), Vec3(.5f * w, 2.08f, .25f), .011f, ink::chrome); p.pipe(p.of(K::Chrome), Vec3(.5f * w, 2.08f, .25f), Vec3(.5f * w, 2.03f, .27f), .02f, .085f, ink::chrome, 10); for (float x : { -.08f, .08f }) p.pipe(p.of(K::Chrome), Vec3(.5f * w + x, 1.05f, .02f), Vec3(.5f * w + x, 1.05f, .06f), .028f, .022f, ink::chrome, 8);
    bar(p, Vec3(0, 2.02f, d), Vec3(w, 2.02f, d), .010f, ink::chrome); for (int i = 0; i < 4; ++i) { const float a = w - .07f * (float)i; p.sheet(p.of(K::Moulded), Vec3(0, 0, 1), Vec3(a, .16f, d + (i % 2 ? .03f : 0)), Vec3(a - .07f, .16f, d + (i % 2 ? 0 : .03f)), Vec3(a - .07f, 2.0f, d), Vec3(a, 2.0f, d), ink::white * (i % 2 ? .8f : 1.0f), true); }
    p.solid(0, w, 0, .12f, 0, d, Surface::Stone);
}
void closet(Pen p, Pen t, float w, const Vec3& wood, bool built) {
    const float x = .5f * w, d = .54f, h = built ? 2.30f : 2.0f;
    p.slab(K::Wood, -x, x, .07f, h, 0, d, wood, Whole); p.slab(K::Wood, -x + .02f, x - .02f, 0, .07f, .03f, d - .03f, wood * .5f, Left | Right | Front);
    // One leaf ajar over a dark inside with coats in it: this is where one dresses.
    p.slab(K::Wood, -x + .03f, -.01f, .11f, h - .06f, d, d + .022f, wood * 1.1f, Whole); for (float y : { .18f, 1.08f }) p.slab(K::Wood, -x + .10f, -.08f, y, y + (y < 1 ? .80f : h - 1.32f), d + .022f, d + .030f, wood * .9f, Whole);
    p.face(p.of(K::Wood), .01f, x - .03f, .11f, h - .06f, d + .002f, wood * .18f); static const Vec3 kCoat[4] = { { .22f, .06f, .05f }, { .07f, .10f, .18f }, { .34f, .28f, .18f }, { .06f, .06f, .06f } };
    bar(t, Vec3(.01f, h - .28f, d + .012f), Vec3(x - .03f, h - .28f, d + .012f), .009f, ink::brass); const float each = (x - .06f) / 4; for (int i = 0; i < 4; ++i) { const float a = .025f + each * (float)i; t.sheet(t.of(K::Plaster), Vec3(-.3f, 0, 1), Vec3(a, .62f + .1f * (float)(i % 3), d + .010f), Vec3(a + each * .9f, .62f + .1f * (float)(i % 3), d + .024f), Vec3(a + each * .8f, h - .33f, d + .024f), Vec3(a + .01f, h - .33f, d + .010f), kCoat[i]); }
    { const Vec3 q0(x - .03f, .11f, d), q1(x - .02f, .11f, d + .40f); Pen l = p.in(x - .05f, 0, d, 0); l.slab(K::Wood, 0, .022f, .11f, h - .06f, 0, .40f, wood * 1.1f, Whole); (void)q0; (void)q1; l.face(l.of(K::Metal), 0, 0, 0, 0, 0, wood); l.sheet(l.of(K::Metal), Vec3(-1, 0, 0), Vec3(-.002f, .45f, .05f), Vec3(-.002f, .45f, .35f), Vec3(-.002f, h - .20f, .35f), Vec3(-.002f, h - .20f, .05f), ink::mirror); }
    if (!built) p.slab(K::Wood, -x - .03f, x + .03f, h, h + .05f, 0, d + .04f, wood * 1.15f, Whole); else p.slab(K::Wood, -x, x, h, h + .30f, 0, d, wood, Whole);
    p.ball(K::Bronze, -.05f, 1.02f, d + .035f, .017f, .017f, .014f, ink::brass, 3, 6); p.solid(-x, x, 0, h, 0, d + .03f);
}
void telephone(Pen p, Pen t) {
    p.slab(K::Varnished, -.27f, .27f, .98f, 1.01f, 0, .24f, ink::walnut, Whole); for (float x : { -.22f, .20f }) p.slab(K::Varnished, x, x + .02f, .84f, .98f, 0, .18f, ink::walnut, Whole);
    pad(t, .02f, .22f, 1.01f, 1.10f, .04f, .22f, .035f, ink::black); { Pen d = t; d.pipe(d.of(K::Metal), Vec3(.12f, 1.075f, .16f), Vec3(.12f, 1.095f, .185f), .055f, .050f, ink::chrome, 14); for (int i = 0; i < 10; ++i) { const float a = .55f * (float)i; d.ball(K::Plaster, .12f + .037f * std::sin(a), 1.092f + .024f * std::cos(a), .184f - .022f * std::cos(a), .007f, .006f, .007f, ink::white, 2, 5); } }
    t.pipe(t.of(K::Moulded), Vec3(.0f, 1.125f, .10f), Vec3(.24f, 1.125f, .10f), .015f, .015f, ink::black, 7); for (float x : { .005f, .235f }) t.ball(K::Moulded, x, 1.112f, .10f, .028f, .022f, .030f, ink::black, 4, 7);
    t.slab(K::Wood, -.26f, .24f, 1.24f, 1.60f, 0, .015f, Vec3(.42f, .29f, .17f), Whole);   // cork, and what is owing
    static const Vec3 kNote[5] = { { .72f, .70f, .62f }, { .70f, .34f, .30f }, { .68f, .60f, .30f }, { .72f, .70f, .62f }, { .40f, .54f, .62f } };
    for (int i = 0; i < 5; ++i) { const float x = -.24f + .092f * (float)i, y = 1.30f + .05f * (float)(i % 3), z = .0165f + .0012f * (float)(i % 2); t.face(t.of(K::Plaster), x, x + .085f, y, y + .13f, z, kNote[i]); for (int k = 0; k < 4; ++k) t.face(t.of(K::Plaster), x + .010f, x + .070f - .012f * (float)(k % 2), y + .022f + .020f * (float)k, y + .026f + .020f * (float)k, z + .0006f, ink::black * 2.0f); t.ball(K::Metal, x + .042f, y + .12f, z + .004f, .005f, .005f, .005f, ink::red, 2, 5); }
    t.slab(K::Moulded, -.23f, -.05f, 1.01f, 1.045f, .05f, .20f, ink::yellow * .8f, Whole); p.solid(-.27f, .27f, .82f, 1.02f, 0, .24f);
}
void looseBrick(Pen p, bool brick) {
    if (brick) { for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) { const float x = -.33f + .22f * (float)i + (j % 2 ? .11f : 0), y = .42f + .075f * (float)j; if (i == 1 && j == 1) { Pen q = p.turned(x + .10f, y, .02f, .30f); q.slab(K::Brick, -.10f, .10f, 0, .066f, -.02f, .035f, Vec3(.44f, .17f, .11f), Whole); p.face(p.of(K::Brick), x, x + .21f, y, y + .068f, .004f, ink::black); } else p.slab(K::Brick, x, x + .212f, y, y + .068f, 0, .010f + .003f * (float)((i + j) % 2), Vec3(.36f, .15f, .10f) * (1 + .08f * (float)(i - j)), Whole); } }
    else { p.slab(K::Metal, -.16f, .16f, .38f, .62f, 0, .012f, ink::iron * 2.0f, Whole); for (int i = 0; i < 6; ++i) p.slab(K::Metal, -.13f, .13f, .405f + .034f * (float)i, .421f + .034f * (float)i, .012f, .018f, ink::black, Whole); p.ball(K::Metal, .135f, .60f, .014f, .008f, .008f, .005f, ink::chrome, 2, 5); }
}
void ledge(Pen p, float w, float d, const Vec3& col) { p.slab(K::Wood, -.5f * w, .5f * w, -.028f, -.002f, 0, d, col, Whole); for (float x : { -.32f * w, .32f * w }) { bar(p, Vec3(x, -.03f, d * .8f), Vec3(x, -.18f, .006f), .009f, ink::iron); bar(p, Vec3(x, -.03f, .008f), Vec3(x, -.20f, .008f), .009f, ink::iron); } }

void fireplace(Pen p, Pen t, float w, const Vec3& stone, bool lit) {
    const float x = .5f * w, o = x - .30f, d = .40f;
    for (float s : { -x, o }) p.slab(K::Stone, s, s + .30f, 0, 1.10f, 0, d, stone, Whole);
    p.slab(K::Stone, -o, o, .78f, 1.10f, 0, d, stone, Whole); p.slab(K::Stone, -x - .06f, x + .06f, 1.10f, 1.15f, 0, d + .06f, stone * 1.08f, Whole); p.slab(K::Stone, -x - .10f, x + .10f, 1.15f, 1.18f, 0, d + .10f, stone * 1.1f, Whole);
    for (float s : { -x + .05f, o + .05f }) p.slab(K::Stone, s, s + .20f, .16f, .98f, d, d + .018f, stone * .9f, Whole);
    for (int i = 0; i < 9; ++i) p.ball(K::Stone, -o + .08f + (2 * o - .16f) * (float)i / 8.0f, .94f + .03f * std::sin(PI * (float)i / 8.0f), d, .045f, .04f, .02f, stone * 1.05f, 4, 7);
    p.face(p.of(K::Brick), -o, o, 0, .78f, .06f, Vec3(.07f, .045f, .035f)); for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::Brick), Vec3(-s, 0, 0), Vec3(s * o, 0, .06f), Vec3(s * o, 0, d), Vec3(s * o, .78f, d), Vec3(s * o, .78f, .06f), Vec3(.09f, .055f, .04f)); p.slab(K::Stone, -x - .10f, x + .10f, 0, .03f, d, d + .32f, ink::slate, Whole); p.floor(K::Stone, -o, o, .06f, d, .012f, ink::black);
    for (int i = 0; i < 4; ++i) { const float z = .15f + .055f * (float)(i % 3), y = .13f + (i == 3 ? .09f : 0); t.pipe(t.of(K::Wood), Vec3(-.21f, y, z), Vec3(.21f, y + .02f, z + .02f), .040f, .036f, Vec3(.11f, .07f, .045f), 7); }
    for (int i = 0; i < 6; ++i) bar(t, Vec3(-.25f + .10f * (float)i, .10f, .10f), Vec3(-.25f + .10f * (float)i, .10f, .32f), .008f, ink::iron); for (float s : { -.27f, .27f }) bar(t, Vec3(s, 0, .33f), Vec3(s, .30f, .33f), .011f, ink::iron);
    if (lit) { for (int i = 0; i < 9; ++i) { const float a = -.19f + .047f * (float)i, h = .14f + .13f * std::fabs(std::sin(2.3f * (float)i)), z = .17f + .03f * (float)(i % 3); t.sheet(t.glow(), Vec3(0, 0, 1), Vec3(a - .03f, .17f, z), Vec3(a + .03f, .17f, z), Vec3(a + .008f, .17f + h, z), Vec3(a - .004f, .17f + h, z), i % 2 ? Vec3(1, .42f, .08f) : Vec3(1, .66f, .20f)); } t.lamp(0, .45f, .75f, Vec3(1.0f, .48f, .18f), 45, 6); }
    p.solid(-x - .06f, x + .06f, 0, 1.18f, 0, d + .06f, Surface::Stone);
}
void stove(Pen p, float ceiling) {
    for (float x : { -.17f, .17f }) for (float z : { .22f, .52f }) bar(p, Vec3(x * 1.1f, 0, z), Vec3(x, .16f, z), .020f, ink::black);
    p.slab(K::Enamel, -.22f, .22f, .15f, .68f, .16f, .58f, ink::iron, Whole); p.slab(K::Enamel, -.25f, .25f, .68f, .71f, .13f, .61f, ink::black, Whole); p.slab(K::Enamel, -.15f, .15f, .24f, .52f, .58f, .60f, ink::black, Whole); for (int i = 0; i < 4; ++i) p.slab(p.glow(), -.10f, .10f, .28f + .05f * (float)i, .30f + .05f * (float)i, .60f, .604f, Vec3(1, .36f, .07f), Front); p.ball(K::Enamel, .13f, .40f, .615f, .014f, .014f, .014f, ink::brass, 3, 6);
    p.pipe(p.of(K::Metal), Vec3(0, .71f, .28f), Vec3(0, ceiling, .28f), .06f, .06f, ink::black, 9); for (float y : { 1.2f, 1.9f }) p.pipe(p.of(K::Metal), Vec3(0, y, .28f), Vec3(0, y + .03f, .28f), .068f, .068f, ink::iron, 9); p.slab(K::Stone, -.38f, .38f, 0, .02f, .02f, .80f, ink::slate, Whole);
    p.lamp(0, .55f, .95f, Vec3(1.0f, .48f, .18f), 30, 4.5f); p.solid(-.25f, .25f, 0, .72f, .10f, .62f, Surface::Metal);
}
void ceilingFan(Pen p, float y) {
    bar(p, Vec3(0, y - .28f, 0), Vec3(0, y, 0), .016f, ink::brass); p.turnedOn(K::Bronze, 0, y - .40f, 0, { { .05f, 0 }, { .10f, .03f }, { .10f, .10f }, { .04f, .13f } }, ink::brass, 12);
    for (int i = 0; i < 4; ++i) { Pen q = p.turned(0, y - .33f, 0, HALF_PI * (float)i + .35f); q.sheet(q.of(K::Varnished), Vec3(0, 1, 0), Vec3(-.055f, .012f, .14f), Vec3(.055f, -.012f, .14f), Vec3(.070f, -.015f, .66f), Vec3(-.070f, .015f, .66f), ink::walnut, true); }
}

void flight(Pen p, float w, int steps, float rise, float tread, const Vec3& wood, const Vec3& riser, bool under) {
    const float x = .5f * w;
    for (int i = 0; i < steps; ++i) {
        const float y = rise * (float)(i + 1), z = tread * (float)i, low = under ? 0.0f : std::max(0.0f, y - rise - .16f);
        p.slab(K::Wood, -x, x, y - .035f, y, z - .025f, z + tread, wood, Whole); p.slab(K::Wood, -x, x, y - rise, y - .035f, z, z + .02f, riser, Back);
        for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::Wood), Vec3(s, 0, 0), Vec3(s * x, low, z), Vec3(s * x, low, z + tread), Vec3(s * x, y - .035f, z + tread), Vec3(s * x, y - .035f, z), riser * .9f);
        if (!under) p.sheet(p.of(K::Wood), Vec3(0, -1, 0), Vec3(-x, low, z), Vec3(x, low, z), Vec3(x, low, z + tread), Vec3(-x, low, z + tread), riser * .6f);
        p.solid(-x, x, low, y, z - .005f, z + tread + .005f);
    }
}
void railing(Pen p, float x0, float x1, float high, const Vec3& col, NySkin s, bool solid, float every) {
    const int n = std::max(1, (int)std::lround((x1 - x0) / every)); const float r = s == K::Metal ? .008f : .016f;
    for (int i = 0; i <= n; ++i) { const float x = lerpf(x0, x1, (float)i / (float)n); const bool post = i % 9 == 0 || i == n; const float q = post ? 2.2f * r : r; p.slab(s, x - q, x + q, 0, high, -q, q, col, Left | Right | Front | Back); }
    p.slab(s, x0, x1, high, high + .045f, -.030f, .030f, col * 1.1f, Whole); p.slab(s, x0, x1, .09f, .12f, -.015f, .015f, col, Whole);
    if (solid) p.solid(x0, x1, 0, high + .045f, -.04f, .04f, s == K::Metal ? Surface::Metal : Surface::Wood);
}
void letterBoxes(Pen p, int n) { for (int i = 0; i < n; ++i) { const float x = -.13f * (float)n * .5f + .13f * (float)i; p.slab(K::Metal, x, x + .12f, 1.10f, 1.46f, 0, .06f, ink::brass, Whole); p.slab(K::Metal, x + .015f, x + .105f, 1.39f, 1.405f, .06f, .064f, ink::black, Front); p.face(p.of(K::Plaster), x + .03f, x + .09f, 1.30f, 1.33f, .0615f, ink::paper); } }
void doormat(Pen p, const Vec3& col) { p.slab(K::Plaster, -.38f, .38f, 0, .015f, -.24f, .24f, col, Standing); for (int i = 0; i < 6; ++i) p.floor(K::Plaster, -.33f, .33f, -.19f + .07f * (float)i, -.17f + .07f * (float)i, .0165f, col * .55f); }

void entryDoor(Pen p, Pen t, const Vec3& col, bool lift, const char* say) {
    const float w = lift ? .62f : .50f, h = 2.12f;
    for (float s : { -w - .11f, w }) p.slab(K::Wood, s, s + .11f, 0, h, 0, .05f, col * 1.2f, Whole); p.slab(K::Wood, -w - .13f, w + .13f, h, h + .13f, 0, .065f, col * 1.25f, Whole);
    if (lift) {
        for (int k = 0; k < 2; ++k) { const float a = k ? .005f : -w; p.slab(K::Brushed, a, a + w - .005f, .01f, h, 0, .025f, ink::steel * (k ? 1.0f : .95f), Whole); for (int i = 0; i < 4; ++i) p.slab(K::Brushed, a + .09f + .13f * (float)i, a + .10f + .13f * (float)i, .10f, h - .10f, .025f, .031f, ink::steel * .7f, Whole); }
        t.slab(K::Bronze, w + .20f, w + .30f, 1.02f, 1.22f, 0, .015f, ink::brass, Whole); t.disc(t.glow(), Vec3(w + .25f, 1.12f, .0165f), Vec3(0, 0, 1), .022f, ink::warm, 10);
    } else {
        p.slab(K::Wood, -w, w, .01f, h, 0, .025f, col, Whole); for (int j = 0; j < 3; ++j) for (int i = 0; i < 2; ++i) { const float a = i ? .05f : -w + .08f, y = j == 0 ? .16f : j == 1 ? .92f : 1.50f; p.slab(K::Wood, a, a + w - .13f, y, y + (j == 0 ? .62f : .44f), .025f, .034f, col * 1.15f, Whole); }
        t.ball(K::Bronze, w - .07f, 1.0f, .062f, .028f, .028f, .026f, ink::brass, 4, 8); for (float y : { 1.18f, 1.34f }) { t.slab(K::Bronze, w - .13f, w - .02f, y, y + .06f, .025f, .05f, ink::brass, Whole); } t.disc(t.of(K::Bronze), Vec3(0, 1.48f, .036f), Vec3(0, 0, 1), .014f, ink::brass, 8); bar(t, Vec3(w - .02f, 1.60f, .05f), Vec3(w - .28f, 1.56f, .036f), .005f, ink::brass);
    }
    if (say) t.text(t.of(K::Plaster), say, 0, h + .065f, .067f, .050f, ink::brass, { .17f });
}

void streetDoor(Pen p, const Vec3& paint, const char* number, bool awning, const Vec3& awn) {
    const float w = .58f, h = 2.35f; const Vec3 stone = ink::stone;
    for (float s : { -w - .24f, w }) { p.slab(K::Stone, s, s + .24f, 0, h, 0, .13f, stone, Whole); p.slab(K::Stone, s - .02f, s + .26f, 0, .22f, .13f, .16f, stone * .85f, Whole); }
    p.slab(K::Stone, -w - .30f, w + .30f, h, h + .30f, 0, .17f, stone * 1.05f, Whole); p.slab(K::Stone, -w - .36f, w + .36f, h + .30f, h + .37f, 0, .24f, stone * 1.1f, Whole);
    p.slab(K::Wood, -w, w, .06f, h, 0, .045f, paint * 1.6f + Vec3(.02f, .02f, .02f), Front); p.slab(K::Stone, -w, w, 0, .06f, 0, .30f, stone * .8f, Whole);
    for (int i = 0; i < 2; ++i) { const float a = i ? .01f : -w + .01f, b = a + w - .02f; p.slab(K::Wood, a, b, .07f, 1.92f, .045f, .065f, paint * 2.2f + Vec3(.02f, .02f, .02f), Whole); p.face(p.glow(), a + .11f, b - .11f, 1.05f, 1.80f, .067f, Vec3(.40f, .27f, .13f)); for (int k = 1; k < 4; ++k) p.slab(K::Metal, a + .11f, b - .11f, 1.05f + .19f * (float)k, 1.063f + .19f * (float)k, .067f, .077f, ink::iron, Whole); p.slab(K::Wood, a + .11f, b - .11f, .22f, .90f, .065f, .075f, paint * 1.6f + Vec3(.02f, .02f, .02f), Whole); p.slab(K::Metal, i ? a + .03f : b - .05f, i ? a + .05f : b - .03f, .95f, 1.25f, .065f, .10f, ink::brass, Whole); }
    p.face(p.glow(), -w + .06f, w - .06f, 1.99f, 2.28f, .046f, Vec3(.52f, .36f, .18f)); p.text(p.of(K::Plaster), number, 0, 2.135f, .049f, .17f, ink::black, { .19f });
    p.slab(K::Enamel, w + .05f, w + .20f, 1.20f, 1.55f, .13f, .15f, ink::brass, Whole); for (int i = 0; i < 5; ++i) p.ball(K::Enamel, w + .17f, 1.24f + .066f * (float)i, .152f, .009f, .009f, .006f, ink::black, 3, 6);
    for (float s : { -1.0f, 1.0f }) { bar(p, Vec3(s * (w + .12f), 1.98f, .13f), Vec3(s * (w + .12f), 1.98f, .24f), .012f, ink::iron); p.turnedOn(K::Ironwork, s * (w + .12f), 2.10f, .24f, { { .07f, 0 }, { .02f, .05f }, { 0, .06f } }, ink::iron, 8); nymesh::ball(p.glow(), p.f.at(s * (w + .12f), 2.03f, .24f), Vec3(.055f, .075f, .055f), ink::warm, 5, 8); }
    if (awning) {
        const float x = w + .30f, out = 1.55f; p.sheet(p.of(K::Plaster), Vec3(0, 1, .4f), Vec3(-x, h + .62f, .02f), Vec3(x, h + .62f, .02f), Vec3(x, h + .22f, out), Vec3(-x, h + .22f, out), awn, true); p.slab(K::Plaster, -x, x, h + .02f, h + .22f, out - .01f, out + .01f, awn * .85f, Whole); p.text(p.of(K::Plaster), number, 0, h + .12f, out + .012f, .11f, ink::cream, { .16f });
        for (float s : { -x, x }) { bar(p, Vec3(s, h + .22f, out), Vec3(s, h + .22f, .05f), .012f, ink::brass); bar(p, Vec3(s, 0, out), Vec3(s, h + .22f, out), .018f, ink::brass, K::Bronze, 7); p.solid(s - .03f, s + .03f, 0, h, out - .03f, out + .03f, Surface::Metal); }
    }
    p.lamp(0, 2.62f, .60f, ink::warm, 60, 8); p.solid(-w - .24f, -w, 0, h, 0, .13f, Surface::Stone); p.solid(w, w + .24f, 0, h, 0, .13f, Surface::Stone);
}
void aerial(Pen p, float high) { bar(p, Vec3(0, 0, 0), Vec3(0, high, 0), .018f, ink::steel); bar(p, Vec3(-.55f, high - .12f, 0), Vec3(.55f, high - .12f, 0), .010f, ink::steel); for (int i = 0; i < 6; ++i) { const float x = -.5f + .2f * (float)i, l = .42f - .045f * (float)i; bar(p, Vec3(x, high - .12f, -l), Vec3(x, high - .12f, l), .007f, ink::steel, K::Brushed, 4); } }
void chimney(Pen p, float w, float d, float high, const Vec3& brick) { p.slab(K::Brick, -.5f * w, .5f * w, 0, high, -.5f * d, .5f * d, brick); p.slab(K::Stone, -.5f * w - .05f, .5f * w + .05f, high, high + .09f, -.5f * d - .05f, .5f * d + .05f, ink::stone * .8f, Whole); for (int i = 0; i < 2; ++i) p.turnedOn(K::Stone, (i ? .22f : -.22f) * w, high + .09f, 0, { { .11f, 0 }, { .09f, .34f }, { .115f, .36f }, { .115f, .41f }, { .07f, .41f }, { .06f, .10f } }, Vec3(.40f, .18f, .11f), 9); p.solid(-.5f * w, .5f * w, 0, high + .09f, -.5f * d, .5f * d, Surface::Stone); }

} // namespace nyhome
} // namespace pm
