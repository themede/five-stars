// Tables and storage.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;

// A top with a lip under it, on turned or square legs.
void plainTable(Pen& p, float w, float d, float h, const Vec3& top, const Vec3& leg, bool turned) {
    const float x = .5f * w, z = .5f * d;
    p.slab(K::Wood, -x, x, h - .035f, h, -z, z, top, Whole);
    p.slab(K::Wood, -x + .05f, x - .05f, h - .12f, h - .035f, -z + .05f, z - .05f, leg, Left | Right | Front | Back);
    for (float s : { -1.0f, 1.0f }) for (float t : { -1.0f, 1.0f }) {
        const float lx = s * (x - .08f), lz = t * (z - .08f);
        if (turned) p.turnedOn(K::Wood, lx, 0, lz, { { .020f, 0 }, { .032f, .06f }, { .022f, .12f }, { .036f, .38f }, { .024f, .5f }, { .036f, h - .12f } }, leg, 6);
        else p.slab(K::Wood, lx - .028f, lx + .028f, 0, h - .10f, lz - .028f, lz + .028f, leg);
    }
}
void knob(Pen& p, float x, float y, float z, const Vec3& col) { p.ball(K::Metal, x, y, z, .016f, .016f, .014f, col, 3, 5); }
// A drawer front standing proud of its carcass, with one knob or two.
void drawer(Pen& p, float x0, float x1, float y0, float y1, float z, const Vec3& col, const Vec3& metal, int knobs) {
    p.slab(K::Wood, x0 + .008f, x1 - .008f, y0 + .008f, y1 - .008f, z - .01f, z + .014f, col, Left | Right | Top | Under | Front);
    for (int i = 0; i < knobs; ++i) knob(p, knobs == 1 ? .5f * (x0 + x1) : lerpf(x0, x1, i ? .78f : .22f), .5f * (y0 + y1), z + .024f, metal);
}
// Sides, back, top and bottom of a case open to the front.
void carcass(Pen& p, float w, float h, float d, float foot, float t, const Vec3& col, const Vec3& inner, K skin = K::Wood) {
    const float x = .5f * w;
    p.slab(skin, -x, -x + t, 0, h, 0, d, col, Left | Right | Front | Top | Back);
    p.slab(skin, x - t, x, 0, h, 0, d, col, Left | Right | Front | Top | Back);
    p.slab(skin, -x, x, h - t, h, 0, d + .012f, col * 1.05f, Whole);
    p.slab(skin, -x + t, x - t, foot - t, foot, .01f, d, col, Top | Front | Under);
    p.face(p.of(skin), -x + t, x - t, foot, h - t, .015f, inner);
    p.slab(skin, -x + t, x - t, 0, foot - t, .02f, d - .03f, col * .7f, Front);
}
const Vec3 kGreenCloth(.04f, .20f, .10f);
}

void rowOfBooks(Pen& p, Dice& g, float x0, float x1, float y, float z0, float deep, float high) {
    static const Vec3 kSpines[9] = { { .33f, .05f, .04f }, { .05f, .10f, .22f }, { .08f, .18f, .09f }, { .52f, .42f, .24f }, { .12f, .07f, .05f },
                                     { .60f, .56f, .48f }, { .42f, .22f, .06f }, { .20f, .07f, .18f }, { .07f, .20f, .22f } };
    float x = x0;
    while (x < x1 - .03f) {
        const float w = std::min(g.in(.035f, .085f), x1 - x), h = high * g.in(.72f, .97f), d = deep * g.in(.72f, .95f);
        const Vec3 col = g.of(kSpines) * g.in(.8f, 1.15f);
        if (g.chance(.07f) && x + .22f < x1) {                      // a few lying down
            for (int i = 0; i < 3; ++i) p.slab(K::Plaster, x + .01f, x + .20f, y + .035f * (float)i, y + .033f + .035f * (float)i, z0, z0 + d * .9f, g.of(kSpines), Front | Top | Right | Left);
            x += .23f;
            continue;
        }
        p.slab(K::Plaster, x + .002f, x + w - .002f, y, y + h, z0, z0 + d, col, Front | Top | Right | Left);
        if (w > .055f) p.face(p.of(K::Plaster), x + .008f, x + w - .008f, y + h * .70f, y + h * .82f, z0 + d + .002f, ink::brass);
        x += w;
        if (g.chance(.06f)) x += .07f;
    }
}

void drawTable(Pen p, int n, const Coat& c) {
    Dice g(0x7AB1Eu + (uint32_t)n);
    switch (n) {
    case 0:                                                        // a low one, a magazine and a cup on it
        plainTable(p, 1.10f, .58f, .40f, c.a, c.b, false);
        p.slab(K::Wood, -.46f, .46f, .13f, .15f, -.21f, .21f, c.b, Whole);
        for (int i = 0; i < 3; ++i) { Pen q = p.turned(-.26f, .402f + .010f * (float)i, .02f, .1f + .16f * (float)i); q.slab(K::Plaster, -.10f, .10f, 0, .009f, -.14f, .14f, i == 2 ? ink::paper : ink::red * (.5f + .3f * (float)i), Standing); }
        p.solid(-.55f, .55f, 0, .40f, -.29f, .29f);
        break;
    case 1:                                                        // a sheet of glass on two trestles of bar
        p.slab(K::Metal, -.57f, .57f, .395f, .412f, -.32f, .32f, Vec3(.20f, .27f, .28f), Whole);
        for (float s : { -.44f, .44f }) {
            bar(p, Vec3(s, .39f, -.24f), Vec3(s, .012f, .24f), .014f, c.a); bar(p, Vec3(s, .39f, .24f), Vec3(s, .012f, -.24f), .014f, c.a);
            for (float z : { -.24f, .24f }) bar(p, Vec3(s, .012f, z), Vec3(0, .20f, 0), .010f, c.b);
        }
        p.ball(K::Metal, .24f, .46f, .05f, .09f, .05f, .09f, c.a, 4, 9);
        p.solid(-.57f, .57f, 0, .41f, -.32f, .32f);
        break;
    case 2: {                                                      // a ship's trunk
        const float w = .47f, d = .27f;
        p.slab(K::Plaster, -w, w, .02f, .47f, -d, d, c.a, Whole);
        for (float x : { -w, -.16f, .12f, w - .04f }) p.slab(K::Wood, x, x + .04f, .015f, .485f, -d - .006f, d + .006f, ink::oak * .9f, Whole);
        p.slab(K::Bronze, -w - .004f, w + .004f, .33f, .345f, -d - .004f, d + .004f, ink::brass * .7f, Left | Right | Front | Back);
        for (float x : { -w, w }) for (float z : { -d, d }) for (float y : { .04f, .45f }) p.ball(K::Bronze, x, y, z, .025f, .025f, .02f, ink::brass, 3, 5);
        p.slab(K::Bronze, -.05f, .05f, .29f, .40f, d, d + .016f, ink::brass, Whole);
        static const Vec3 kLabel[4] = { { .62f, .55f, .36f }, { .50f, .10f, .06f }, { .10f, .22f, .40f }, { .60f, .58f, .50f } };
        for (int i = 0; i < 4; ++i) { Pen q = p.turned(-.34f + .20f * (float)i, .15f + .05f * (float)(i % 2), d, 0); q.face(q.of(K::Plaster), -.055f, .055f, -.04f, .04f, .004f, kLabel[i]); }
        p.solid(-w, w, 0, .48f, -d, d);
        break;
    }
    case 3: {                                                      // one leaf up, one down
        plainTable(p, .56f, .72f, .75f, c.a, c.b, true);
        p.slab(K::Wood, .28f, .52f, .717f, .75f, -.36f, .36f, c.a * 1.04f, Whole);
        p.slab(K::Wood, -.305f, -.285f, .44f, .745f, -.36f, .36f, c.a * .95f, Whole);
        bar(p, Vec3(.24f, .52f, 0), Vec3(.48f, .715f, 0), .014f, c.b, K::Wood);
        cup(p, .10f, .75f, .12f, ink::white);
        p.solid(-.30f, .52f, 0, .75f, -.36f, .36f);
        break;
    }
    case 4: {                                                      // enamel
        p.slab(K::Metal, -.54f, .54f, .735f, .765f, -.35f, .35f, ink::white, Whole);
        for (float z : { -.353f, .353f }) p.slab(K::Metal, -.545f, .545f, .742f, .758f, std::min(z, z * 1.01f), std::max(z, z * 1.01f), c.b, Whole);
        for (float x : { -.544f, .54f }) p.slab(K::Metal, x, x + .004f, .742f, .758f, -.35f, .35f, c.b, Whole);
        p.slab(K::Wood, -.48f, .48f, .62f, .735f, -.29f, .29f, c.a, Left | Right | Front | Back);
        drawer(p, -.18f, .18f, .635f, .725f, .29f, c.a, c.b, 1);
        for (float x : { -.45f, .45f }) for (float z : { -.27f, .27f }) p.pipe(p.of(K::Wood), Vec3(x * 1.05f, 0, z * 1.05f), Vec3(x, .63f, z), .017f, .030f, c.a, 6);
        cup(p, -.28f, .765f, .10f, c.b);
        p.slab(K::Plaster, .12f, .30f, .766f, .775f, -.13f, .13f, ink::paper, Standing);
        p.solid(-.54f, .54f, 0, .76f, -.35f, .35f);
        break;
    }
    case 5:                                                        // round, on one foot
        p.turnedOn(K::Wood, 0, 0, 0, { { .05f, .10f }, { .085f, .16f }, { .045f, .24f }, { .075f, .46f }, { .05f, .66f }, { .11f, .71f } }, c.b, 9);
        for (int i = 0; i < 4; ++i) { const float a = HALF_PI * ((float)i + .5f); bar(p, Vec3(.03f * std::sin(a), .17f, .03f * std::cos(a)), Vec3(.27f * std::sin(a), .025f, .27f * std::cos(a)), .025f, c.b, K::Wood); }
        p.turnedOn(K::Wood, 0, .705f, 0, { { .36f, 0 }, { .395f, .012f }, { .395f, .035f }, { .385f, .043f }, { 0, .043f } }, c.a, 22);
        p.turnedOn(K::Plaster, .02f, .75f, -.02f, { { .05f, 0 }, { .065f, .05f }, { .05f, .10f }, { .028f, .14f }, { .036f, .16f } }, ink::blue, 9);
        p.solid(-.34f, .34f, 0, .75f, -.34f, .34f);
        break;
    case 6:                                                        // two horses and a door
        for (float s : { -.46f, .46f }) {
            for (float z : { -1.0f, 1.0f }) for (float t : { -.05f, .05f }) bar(p, Vec3(s + t * 1.6f, .006f, z * .32f), Vec3(s + t * .4f, .70f, z * .06f), .018f, c.b, K::Wood, 4);
            p.slab(K::Wood, s - .035f, s + .035f, .66f, .715f, -.34f, .34f, c.b, Whole);
            bar(p, Vec3(s, .28f, -.24f), Vec3(s, .28f, .24f), .013f, c.b, K::Wood, 4);
        }
        p.slab(K::Wood, -.65f, .65f, .715f, .75f, -.39f, .39f, c.a, Whole);
        for (int i = 0; i < 3; ++i) p.slab(K::Wood, -.65f, .65f, .7505f, .752f, -.21f + .20f * (float)i, -.205f + .20f * (float)i, c.b * .7f, Top);
        rowOfBooks(p, g, -.60f, -.30f, .752f, -.34f, .17f, .22f);
        p.solid(-.65f, .65f, 0, .75f, -.39f, .39f);
        break;
    case 7:                                                        // the long one, laid for two
        plainTable(p, 1.72f, .95f, .76f, c.a, c.b, true);
        p.slab(K::Plaster, -.78f, .78f, .761f, .765f, -.12f, .12f, Vec3(.50f, .44f, .32f), Standing);
        for (float s : { -1.0f, 1.0f }) {
            p.turnedOn(K::Plaster, .40f * s, .761f, .28f * s, { { .07f, 0 }, { .125f, .014f }, { .118f, .017f }, { .07f, .006f }, { 0, .006f } }, ink::white, 12);
            p.pipe(p.of(K::Bronze), Vec3(.18f * s, .765f, 0), Vec3(.18f * s, .85f, 0), .028f, .010f, ink::brass, 6);
            p.pipe(p.of(K::Plaster), Vec3(.18f * s, .85f, 0), Vec3(.18f * s, 1.02f, 0), .010f, .010f, ink::white, 5);
        }
        p.solid(-.86f, .86f, 0, .76f, -.47f, .47f);
        break;
    case 8: {                                                      // green cloth, a hand left lying
        plainTable(p, .80f, .80f, .72f, c.a, c.b, false);
        p.face(p.of(K::Plaster), 0, 0, 0, 0, 0, c.a);
        p.floor(K::Plaster, -.35f, .35f, -.35f, .35f, .7215f, kGreenCloth);
        for (int i = 0; i < 9; ++i) { Pen q = p.turned(-.16f + .08f * (float)(i % 4) + .03f * (float)(i / 4), .7225f + .0006f * (float)i, -.18f + .16f * (float)(i / 4), .25f * (float)(i % 3)); q.slab(K::Plaster, -.03f, .03f, 0, .0015f, -.045f, .045f, i % 3 ? ink::white : ink::red * .7f, Top); }
        for (int i = 0; i < 4; ++i) p.turnedOn(K::Plaster, .22f, .7215f + .008f * (float)i, .20f, { { .022f, 0 }, { .022f, .0075f }, { 0, .0075f } }, i % 2 ? ink::white : ink::red, 8);
        p.solid(-.40f, .40f, 0, .72f, -.40f, .40f);
        break;
    }
    default: {                                                     // a sewing machine on its iron stand; its back at z = 0
        for (float s : { -.36f, .36f }) {
            bar(p, Vec3(s, .02f, .05f), Vec3(s, .70f, .23f), .013f, ink::iron); bar(p, Vec3(s, .02f, .41f), Vec3(s, .70f, .23f), .013f, ink::iron);
            Pen q = p.in(s, 0, .23f, 1);
            hoop(q, 0, .36f, 0, .09f, .009f, ink::iron, K::Ironwork, 8);
        }
        p.slab(K::Ironwork, -.22f, .22f, .09f, .11f, .10f, .36f, ink::iron, Whole);
        { Pen q = p.in(.30f, 0, .23f, 1); hoop(q, 0, .30f, 0, .15f, .010f, ink::iron, K::Ironwork, 10); for (int i = 0; i < 3; ++i) { const float a = PI * (float)i / 3.0f; bar(q, Vec3(.15f * std::cos(a), .30f + .15f * std::sin(a), 0), Vec3(-.15f * std::cos(a), .30f - .15f * std::sin(a), 0), .006f, ink::iron, K::Ironwork, 3); } }
        p.slab(K::Wood, -.47f, .47f, .71f, .745f, 0, .46f, c.a, Whole);
        p.slab(K::Wood, -.46f, -.24f, .60f, .71f, .06f, .42f, c.b, Whole); p.slab(K::Wood, .24f, .46f, .60f, .71f, .06f, .42f, c.b, Whole);
        p.slab(K::Metal, -.20f, .22f, .745f, .775f, .16f, .30f, ink::black, Whole);
        p.slab(K::Metal, .12f, .20f, .775f, .97f, .18f, .28f, ink::black, Whole);
        p.slab(K::Metal, -.20f, .14f, .90f, .98f, .19f, .27f, ink::black, Whole);
        p.slab(K::Metal, -.20f, -.13f, .80f, .92f, .20f, .26f, ink::black, Whole);
        bar(p, Vec3(-.165f, .775f, .23f), Vec3(-.165f, .81f, .23f), .005f, ink::chrome);
        p.face(p.of(K::Plaster), -.10f, .10f, .925f, .955f, .272f, ink::brass);
        { Pen q = p.in(.215f, 0, .23f, 1); hoop(q, 0, .90f, 0, .06f, .012f, ink::chrome, K::Metal, 9); }
        p.turnedOn(K::Plaster, .02f, .98f, .23f, { { .018f, 0 }, { .014f, .012f }, { .014f, .035f }, { 0, .036f } }, ink::red, 7);
        p.solid(-.47f, .47f, 0, .76f, .0f, .46f);
    } }
}

void drawStorage(Pen p, int n, const Coat& c) {
    Dice g(0x570Bu + (uint32_t)n * 31u);
    switch (n) {
    case 0: {
        carcass(p, 1.0f, 2.05f, .32f, .10f, .028f, c.a, c.b);
        const float y[7] = { .10f, .45f, .78f, 1.08f, 1.38f, 1.70f, 2.02f };
        for (int i = 0; i < 6; ++i) {
            if (i) p.slab(K::Wood, -.472f, .472f, y[i] - .022f, y[i], .015f, .31f, c.a, Top | Front | Under);
            const float end = i == 2 ? .10f : i == 4 ? .28f : .468f;
            rowOfBooks(p, g, i == 3 ? -.20f : -.468f, end, y[i], .03f, .24f, y[i + 1] - y[i] - .03f);
        }
        p.turnedOn(K::Plaster, .32f, y[2], .16f, { { .04f, 0 }, { .075f, .07f }, { .04f, .16f }, { .05f, .20f } }, ink::blue, 9);
        p.slab(K::Plaster, .32f, .44f, y[4], y[4] + .17f, .16f, .18f, ink::brass, Whole); p.face(p.of(K::Plaster), .335f, .425f, y[4] + .015f, y[4] + .155f, .182f, ink::paper);
        p.ball(K::Plaster, -.34f, y[3] + .10f, .17f, .06f, .10f, .06f, ink::white, 5, 8);
        p.solid(-.5f, .5f, 0, 2.05f, 0, .32f);
        break;
    }
    case 1:
        carcass(p, 1.30f, .84f, .32f, .10f, .028f, c.a, c.b);
        p.slab(K::Wood, -.014f, .014f, .10f, .81f, .015f, .31f, c.a, Left | Right | Front);
        p.slab(K::Wood, -.622f, .622f, .45f, .472f, .015f, .30f, c.a, Top | Front | Under);
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) rowOfBooks(p, g, i ? .02f : -.618f, (i ? .618f : -.02f) - (i == j ? .16f : 0), j ? .472f : .10f, .03f, .24f, .31f);
        p.turnedOn(K::Plaster, .40f, .84f, .16f, { { .055f, 0 }, { .09f, .02f }, { .095f, .035f }, { .08f, .030f }, { 0, .022f } }, ink::mint, 11);
        p.solid(-.65f, .65f, 0, .86f, 0, .32f);
        break;
    case 2:
        carcass(p, .95f, 1.0f, .44f, .12f, .025f, c.a, c.b);
        for (int i = 0; i < 4; ++i) { const float y = .13f + .21f * (float)i; if (i < 3) drawer(p, -.45f, .45f, y, y + .205f, .42f, i == 2 ? c.a * 1.1f : c.a, ink::brass, 2); else { drawer(p, -.45f, -.005f, y, y + .205f, .42f, c.a, ink::brass, 1); drawer(p, .005f, .45f, y, y + .205f, .42f, c.a, ink::brass, 1); } }
        p.solid(-.475f, .475f, 0, 1.0f, 0, .46f);
        break;
    case 3: {                                                      // a dresser: cupboards below, plates on edge above
        carcass(p, 1.25f, .88f, .43f, .10f, .025f, c.a, c.a * .5f);
        for (int i = 0; i < 2; ++i) {
            const float a = i ? .01f : -.60f;
            p.slab(K::Wood, a, a + .59f, .12f, .64f, .41f, .435f, c.a, Whole);
            for (float x : { a + .06f, a + .50f }) p.slab(K::Wood, x, x + .03f, .18f, .58f, .435f, .441f, c.a * .8f, Whole);
            knob(p, i ? .06f : -.06f, .40f, .445f, c.b);
            drawer(p, a, a + .59f, .66f, .84f, .42f, c.a, c.b, 2);
        }
        p.slab(K::Wood, -.60f, .60f, .88f, 1.93f, 0, .02f, c.a * .8f, Whole);
        for (float x : { -.60f, .575f }) p.slab(K::Wood, x, x + .025f, .88f, 1.93f, .02f, .22f, c.a, Whole);
        p.slab(K::Wood, -.62f, .62f, 1.90f, 1.95f, 0, .25f, c.a, Whole);
        for (int j = 0; j < 2; ++j) {
            const float y = 1.22f + .34f * (float)j;
            p.slab(K::Wood, -.575f, .575f, y - .02f, y, .02f, .20f, c.a, Top | Front | Under);
            for (int i = 0; i < 4; ++i) { const Vec3 at(-.42f + .28f * (float)i, y + .13f, .07f); p.disc(p.of(K::Plaster), at, Vec3(0, .15f, 1), .125f, ink::white, 14); p.disc(p.of(K::Plaster), at + Vec3(0, .001f, .006f), Vec3(0, .15f, 1), .085f, j ? Vec3(.16f, .28f, .50f) : c.b, 12); p.disc(p.of(K::Plaster), at + Vec3(0, .002f, .010f), Vec3(0, .15f, 1), .07f, ink::white, 12); }
            for (int i = 0; i < 5; ++i) cup(p, -.48f + .24f * (float)i, y - .115f, .15f, i % 2 ? c.b : ink::white);
        }
        p.solid(-.62f, .62f, 0, .90f, 0, .45f); p.solid(-.6f, .6f, .9f, 1.93f, 0, .22f);
        break;
    }
    case 4:
        for (int i = 0; i < 3; ++i) {
            const float a = -.47f + .314f * (float)i;
            p.slab(K::Metal, a, a + .31f, .05f, 1.83f, 0, .43f, c.a * (1 - .06f * (float)i), Whole);
            p.slab(K::Metal, a + .012f, a + .298f, .08f, 1.80f, .43f, .442f, c.a * 1.12f, Whole);
            for (int k = 0; k < 4; ++k) for (float y : { 1.56f, .24f }) p.slab(K::Metal, a + .07f, a + .24f, y + .035f * (float)k, y + .012f + .035f * (float)k, .442f, .446f, c.b * .6f, Whole);
            p.slab(K::Metal, a + .24f, a + .262f, .95f, 1.10f, .442f, .458f, c.b, Whole);
            p.face(p.of(K::Plaster), a + .10f, a + .21f, 1.38f, 1.44f, .4445f, ink::paper);
        }
        p.text(p.of(K::Plaster), "MOLL", -.471f + .155f, 1.41f, .4465f, .035f, ink::red, { .2f });
        p.slab(K::Metal, -.47f, .47f, 0, .05f, .03f, .40f, c.b, Left | Right | Front | Back);
        p.solid(-.47f, .47f, 0, 1.84f, 0, .45f);
        break;
    case 5:
        p.slab(K::Metal, -.23f, .23f, .03f, 1.31f, 0, .56f, c.a * .85f, Whole);
        p.slab(K::Metal, -.22f, .22f, 0, .03f, .02f, .54f, ink::black, Left | Right | Front | Back);
        for (int i = 0; i < 4; ++i) {
            const float y = .06f + .31f * (float)i, z = i == 2 ? .585f : .56f;
            p.slab(K::Metal, -.215f, .215f, y, y + .295f, .54f, z + .012f, c.a * 1.08f, Whole);
            p.slab(K::Metal, -.06f, .06f, y + .19f, y + .215f, z + .012f, z + .028f, c.b, Whole);
            p.slab(K::Plaster, -.055f, .055f, y + .235f, y + .275f, z + .012f, z + .015f, ink::paper, Whole);
        }
        p.solid(-.23f, .23f, 0, 1.31f, 0, .60f);
        break;
    case 6: {                                                      // a roll-top, open: pigeonholes, a lamp of light on the blotter
        for (float s : { -1.0f, 1.0f }) {
            const float a = s > 0 ? .27f : -.64f;
            p.slab(K::Wood, a, a + .37f, .06f, .72f, .02f, .60f, c.a, Whole);
            for (int i = 0; i < 4; ++i) drawer(p, a + .01f, a + .36f, .09f + .155f * (float)i, .235f + .155f * (float)i, .60f, c.a * 1.1f, ink::brass, 1);
            for (int k = 0; k < 5; ++k) {                          // the curved cheek
                const float t0 = (float)k / 5.0f, t1 = (float)(k + 1) / 5.0f, z0 = .52f - .34f * t0 * t0, z1 = .52f - .34f * t1 * t1, x = s * .625f;
                p.sheet(p.of(K::Wood), Vec3(s, 0, 0), Vec3(x + s * .02f, .76f + .38f * t0, 0), Vec3(x + s * .02f, .76f + .38f * t0, z0), Vec3(x + s * .02f, .76f + .38f * t1, z1), Vec3(x + s * .02f, .76f + .38f * t1, 0), c.a);
                p.sheet(p.of(K::Wood), Vec3(-s, 0, 0), Vec3(x - s * .02f, .76f + .38f * t0, 0), Vec3(x - s * .02f, .76f + .38f * t0, z0), Vec3(x - s * .02f, .76f + .38f * t1, z1), Vec3(x - s * .02f, .76f + .38f * t1, 0), c.b);
                p.sheet(p.of(K::Wood), Vec3(0, .5f, 1), Vec3(x - .02f, .76f + .38f * t0, z0), Vec3(x + .02f, .76f + .38f * t0, z0), Vec3(x + .02f, .76f + .38f * t1, z1), Vec3(x - .02f, .76f + .38f * t1, z1), c.a * 1.15f);
            }
        }
        p.slab(K::Wood, -.65f, .65f, .72f, .76f, 0, .62f, c.a * 1.08f, Whole);
        p.slab(K::Wood, -.645f, .645f, 1.13f, 1.15f, 0, .20f, c.a, Whole);
        p.face(p.of(K::Wood), -.605f, .605f, .76f, 1.13f, .02f, c.b);
        for (int i = 0; i <= 8; ++i) p.slab(K::Wood, -.605f + .150f * (float)i, -.595f + .150f * (float)i, .86f, 1.10f, .02f, .17f, c.a, Left | Right | Front);
        for (int j = 0; j < 3; ++j) p.slab(K::Wood, -.605f, .605f, .86f + .12f * (float)j, .868f + .12f * (float)j, .02f, .175f, c.a, Top | Front | Under);
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 2; ++j) if (g.chance(.6f)) p.slab(K::Plaster, -.58f + .15f * (float)i, -.58f + .15f * (float)i + g.in(.03f, .10f), .87f + .12f * (float)j, .87f + .12f * (float)j + g.in(.05f, .10f), .04f, .16f, g.chance(.3f) ? ink::card : ink::paper, Front | Right | Left | Top);
        p.floor(K::Plaster, -.25f, .25f, .26f, .56f, .7615f, Vec3(.05f, .14f, .09f));
        { Pen q = p.turned(.02f, .763f, .42f, .2f); q.floor(K::Plaster, -.10f, .10f, -.13f, .13f, 0, ink::paper); }
        for (int i = 0; i < 6; ++i) bar(p, Vec3(-.60f, 1.150f - .004f * (float)i, .035f + .028f * (float)i), Vec3(.60f, 1.150f - .004f * (float)i, .035f + .028f * (float)i), .013f, c.a * (i % 2 ? .9f : 1.1f), K::Wood, 4);
        p.solid(-.65f, .65f, 0, .76f, 0, .62f); p.solid(-.65f, .65f, .76f, 1.14f, 0, .22f);
        break;
    }
    case 7:                                                        // long and low
        p.slab(K::Wood, -.80f, .80f, .20f, .78f, 0, .43f, c.a, Whole);
        for (float x : { -.70f, .70f }) for (float z : { .07f, .36f }) p.pipe(p.of(K::Wood), Vec3(x * 1.05f, 0, z), Vec3(x, .20f, z), .012f, .022f, c.b, 6);
        for (int i = 0; i < 3; ++i) {
            const float a = -.77f + .515f * (float)i;
            p.slab(K::Wood, a, a + .51f, .23f, .75f, .43f, i == 1 ? .448f : .438f, i == 1 ? c.b * 1.3f : c.a * 1.12f, Whole);
            if (i != 1) p.turnedOn(K::Metal, 0, 0, 0, {}, c.a); else for (int k = 0; k < 9; ++k) p.slab(K::Wood, a + .03f + .052f * (float)k, a + .055f + .052f * (float)k, .25f, .73f, .448f, .4495f, c.a, Front | Left | Right);
            p.disc(p.of(K::Bronze), Vec3(a + (i == 2 ? .06f : .45f), .50f, i == 1 ? .4500f : .4395f), Vec3(0, 0, 1), .025f, ink::brass, 9);
        }
        p.turnedOn(K::Plaster, .55f, .78f, .22f, { { .055f, 0 }, { .085f, .10f }, { .05f, .20f }, { .025f, .0f + .22f } }, ink::orange, 10);
        p.slab(K::Plaster, -.60f, -.36f, .78f, .80f, .12f, .32f, ink::black, Whole); p.slab(K::Plaster, -.58f, -.38f, .80f, .82f, .13f, .31f, ink::paper, Whole);
        p.solid(-.80f, .80f, 0, .79f, 0, .45f);
        break;
    case 8: {                                                      // doors open, bottles against a mirror
        p.slab(K::Wood, -.36f, .36f, .10f, .55f, 0, .38f, c.a, Whole);
        legs(p, -.32f, .32f, .05f, .33f, .10f, .025f, c.b);
        for (int i = 0; i < 2; ++i) drawer(p, -.35f, .35f, .12f + .21f * (float)i, .32f + .21f * (float)i, .38f, c.a * 1.1f, ink::brass, 2);
        for (float x : { -.36f, .34f }) p.slab(K::Wood, x, x + .02f, .55f, 1.27f, 0, .30f, c.a, Whole);
        p.slab(K::Wood, -.36f, .36f, 1.25f, 1.28f, 0, .32f, c.a, Whole);
        p.face(p.of(K::Metal), -.34f, .34f, .55f, 1.25f, .02f, ink::mirror);
        p.face(p.glow(), -.33f, .33f, 1.215f, 1.245f, .03f, ink::warm);
        p.slab(K::Metal, -.34f, .34f, .90f, .91f, .02f, .20f, ink::mirror * .8f, Whole);
        for (float s : { -1.0f, 1.0f }) { p.slab(K::Wood, s * .38f - .012f, s * .38f + .012f, .56f, 1.26f, .16f, .41f, c.a * 1.1f, Whole); for (int i = 0; i < 2; ++i) p.pipe(p.of(K::Metal), Vec3(s * .355f, .70f + .28f * (float)i, .33f), Vec3(s * .355f, .80f + .28f * (float)i, .33f), .020f, .024f, ink::mirror, 6); }
        static const Vec3 kGlass[5] = { { .30f, .12f, .02f }, { .05f, .16f, .07f }, { .46f, .30f, .06f }, { .40f, .46f, .46f }, { .22f, .03f, .04f } };
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 6; ++i) { const float h = g.in(.17f, .24f), r = g.in(.026f, .036f); p.turnedOn(K::Metal, -.27f + .108f * (float)i, j ? .91f : .55f, .12f, { { r, 0 }, { r, h * .62f }, { r * .35f, h * .78f }, { r * .35f, h }, { 0, h } }, g.of(kGlass), 7); }
        p.solid(-.40f, .40f, 0, 1.28f, 0, .40f);
        break;
    }
    case 9:                                                        // a coat stand; round its middle in a corner
        p.turnedOn(K::Wood, 0, 0, 0, { { .03f, .10f }, { .045f, .18f }, { .022f, .30f }, { .020f, 1.55f }, { .035f, 1.62f }, { .018f, 1.70f }, { .03f, 1.75f }, { 0, 1.79f } }, c.a, 7);
        for (int i = 0; i < 4; ++i) {
            const float a = HALF_PI * ((float)i + .5f), s = std::sin(a), q = std::cos(a);
            bar(p, Vec3(.02f * s, .20f, .02f * q), Vec3(.26f * s, .02f, .26f * q), .018f, c.b, K::Wood);
            bar(p, Vec3(.02f * s, 1.58f, .02f * q), Vec3(.20f * s, 1.66f, .20f * q), .011f, c.a, K::Wood); bar(p, Vec3(.20f * s, 1.66f, .20f * q), Vec3(.23f * s, 1.73f, .23f * q), .010f, c.a, K::Wood);
        }
        p.turnedOn(K::Plaster, .15f, 1.66f, .15f, { { .13f, 0 }, { .125f, .01f }, { .075f, .015f }, { .065f, .10f }, { 0, .11f } }, Vec3(.14f, .12f, .10f), 10);
        p.sheet(p.of(K::Plaster), Vec3(-1, 0, 1), Vec3(-.25f, .75f, .06f), Vec3(-.04f, .70f, .25f), Vec3(-.08f, 1.58f, .17f), Vec3(-.17f, 1.58f, .08f), Vec3(.17f, .14f, .09f), true);
        p.solid(-.12f, .12f, 0, 1.75f, -.12f, .12f);
        break;
    default:                                                       // crates, records in the lower ones
        for (int i = 0; i < 6; ++i) {
            const float x = -.34f + .34f * (float)(i % 3), y = .34f * (float)(i / 3) + (i / 3 ? .34f : 0), q = y;
            if (i / 3 && i % 3 == 1) continue;
            const Vec3 col = i % 2 ? c.a : c.b;
            for (float s : { -.165f, .150f }) p.slab(K::Plaster, x + s, x + s + .015f, q, q + .33f, 0, .33f, col, Whole);
            for (float s : { 0.0f, .315f }) p.slab(K::Plaster, x - .15f, x + .15f, q + s, q + s + .015f, 0, .33f, col, Whole);
            p.face(p.of(K::Plaster), x - .15f, x + .15f, q + .015f, q + .315f, .012f, col * .5f);
            rowOfBooks(p, g, x - .145f, x + .145f, q + .016f, .02f, .29f, .30f);
        }
        for (int i = 0; i < 3; ++i) {                              // the middle row is one long shelf of them
            const float x = -.34f + .34f * (float)i;
            p.slab(K::Plaster, x - .165f, x + .165f, .34f, .355f, 0, .33f, c.a, Whole); p.slab(K::Plaster, x - .165f, x + .165f, .655f, .67f, 0, .33f, c.a, Whole);
            for (float s : { -.165f, .150f }) p.slab(K::Plaster, x + s, x + s + .015f, .355f, .655f, 0, .33f, c.a, Left | Right | Front);
            rowOfBooks(p, g, x - .145f, x + .145f, .356f, .02f, .29f, .29f);
        }
        p.solid(-.505f, .505f, 0, 1.0f, 0, .34f);
    }
}

} // namespace nyhome
} // namespace pm
