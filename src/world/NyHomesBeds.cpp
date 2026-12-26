// Beds and seats.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {

void pad(Pen& p, float x0, float x1, float y0, float y1, float z0, float z1, float r, const Vec3& col, NySkin s) {
    r = std::min({ r, .45f * (x1 - x0), .45f * (z1 - z0), .9f * (y1 - y0) });
    p.slab(s, x0, x1, y0, y1 - r, z0, z1, col, Left | Right | Front | Back);
    const Vec3 a[4] = { { x0, y1 - r, z0 }, { x1, y1 - r, z0 }, { x1, y1 - r, z1 }, { x0, y1 - r, z1 } };
    const Vec3 b[4] = { { x0 + r, y1, z0 + r }, { x1 - r, y1, z0 + r }, { x1 - r, y1, z1 - r }, { x0 + r, y1, z1 - r } };
    const Vec3 n[4] = { { 0, 1, -1 }, { 1, 1, 0 }, { 0, 1, 1 }, { -1, 1, 0 } };
    for (int i = 0; i < 4; ++i) p.sheet(p.of(s), n[i], a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i], col * 1.04f);
    p.sheet(p.of(s), Vec3(0, 1, 0), b[0], b[1], b[2], b[3], col * 1.08f);
}
void padUp(Pen& p, float x0, float x1, float y0, float y1, float z0, float z1, float r, const Vec3& col, NySkin s) {
    r = std::min({ r, .45f * (x1 - x0), .45f * (y1 - y0), .9f * (z1 - z0) });
    p.slab(s, x0, x1, y0, y1, z0, z1 - r, col, Left | Right | Top | Back);
    const Vec3 a[4] = { { x0, y0, z1 - r }, { x1, y0, z1 - r }, { x1, y1, z1 - r }, { x0, y1, z1 - r } };
    const Vec3 b[4] = { { x0 + r, y0 + r, z1 }, { x1 - r, y0 + r, z1 }, { x1 - r, y1 - r, z1 }, { x0 + r, y1 - r, z1 } };
    const Vec3 n[4] = { { 0, -1, 1 }, { 1, 0, 1 }, { 0, 1, 1 }, { -1, 0, 1 } };
    for (int i = 0; i < 4; ++i) p.sheet(p.of(s), n[i], a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i], col * 1.03f);
    p.sheet(p.of(s), Vec3(0, 0, 1), b[0], b[1], b[2], b[3], col);
}
void legs(Pen& p, float x0, float x1, float z0, float z1, float high, float r, const Vec3& col, NySkin s, int sides) {
    for (float x : { x0, x1 }) for (float z : { z0, z1 }) p.pipe(p.of(s), Vec3(x, 0, z), Vec3(x, high, z), .65f * r, r, col, sides);
}
void bar(Pen& p, const Vec3& a, const Vec3& b, float r, const Vec3& col, NySkin s, int sides) { p.pipe(p.of(s), a, b, r, r, col, sides); }
void hoop(Pen p, float x, float y, float z, float r, float thick, const Vec3& col, NySkin s, int parts, float from, float to) {
    for (int i = 0; i < parts; ++i) {
        const float a = lerpf(from, to, (float)i / (float)parts), b = lerpf(from, to, (float)(i + 1) / (float)parts);
        bar(p, Vec3(x + r * std::cos(a), y + r * std::sin(a), z), Vec3(x + r * std::cos(b), y + r * std::sin(b), z), thick, col, s, 4);
    }
}

namespace {
const Vec3 kSheet(.66f, .64f, .58f), kTicking(.56f, .53f, .46f);

// Mattress, sheet turned down, blanket, pillows: from the head (z0) to the foot.
void bedding(Pen& p, float w, float z0, float z1, float y, float thick, const Coat& c, int pillows) {
    const float h = .5f * w, top = y + thick, fold = z0 + .62f;
    pad(p, -h, h, y, top, z0, z1, .05f, kTicking);
    // The blanket hangs over three sides, a little rumpled at the foot.
    pad(p, -h - .025f, h + .025f, y + .03f, top + .035f, fold, z1 + .02f, .05f, c.a);
    p.slab(NySkin::Linen, -h - .028f, h + .028f, top - .03f, top + .048f, fold - .02f, fold + .22f, kSheet, Standing);
    for (int k = 0; k < 3; ++k) p.slab(NySkin::Plaster, -h - .030f, h + .030f, y + .02f, top + .040f, z1 - .52f + .13f * (float)k, z1 - .46f + .13f * (float)k, c.b, Top | Left | Right);
    const float each = w / (float)pillows;
    for (int i = 0; i < pillows; ++i) {
        const float x = -h + each * ((float)i + .5f);
        Pen q = p.turned(x, top + .005f, z0 + .30f, .05f * (float)(i * 2 - 1));
        pad(q, -.44f * each, .44f * each, 0, .15f, -.20f, .20f, .07f, kSheet * 1.05f);
    }
}
}

void drawBed(Pen p, int n, const Coat& c) {
    using K = NySkin;
    Dice g(0xBED0u + (uint32_t)n);
    switch (n) {
    case 0:                                                        // on the boards
        bedding(p, .98f, .02f, 1.96f, .02f, .20f, c, 1);
        p.solid(-.5f, .5f, 0, .26f, 0, 2.0f);
        break;
    case 1: {                                                      // a cot: canvas slung between two bars, crossed legs
        const float w = .41f, y = .40f;
        for (float s : { -w, w }) bar(p, Vec3(s, y, .03f), Vec3(s, y, 1.97f), .022f, c.a);
        for (float z : { .25f, 1.0f, 1.75f }) for (float s : { -1.0f, 1.0f }) bar(p, Vec3(s * w, y, z), Vec3(-s * .32f, .01f, z + .03f * s), .014f, c.a * .9f);
        p.slab(K::Plaster, -w, w, y - .02f, y + .01f, .05f, 1.95f, Vec3(.30f, .30f, .20f), Whole);
        pad(p, -.36f, .36f, y + .01f, y + .09f, .62f, 1.90f, .03f, c.b * .8f);
        for (int i = 0; i < 2; ++i) p.slab(K::Plaster, -.365f, .365f, y + .02f, y + .095f, 1.45f + .16f * (float)i, 1.53f + .16f * (float)i, c.a * .7f, Top | Left | Right);
        pad(p, -.27f, .27f, y + .01f, y + .13f, .10f, .46f, .05f, kSheet);
        p.solid(-.44f, .44f, 0, .50f, .02f, 1.98f);
        break;
    }
    case 2: {                                                      // iron, with knobs
        const float w = .72f;
        for (int e = 0; e < 2; ++e) {
            const float z = e ? 2.07f : .05f, hi = e ? .82f : 1.12f;
            for (float s : { -w, w }) { bar(p, Vec3(s, 0, z), Vec3(s, hi, z), .022f, ink::iron, K::Metal, 6); p.ball(K::Metal, s, hi + .045f, z, .042f, .05f, .042f, ink::brass, 4, 7); }
            bar(p, Vec3(-w, hi - .06f, z), Vec3(w, hi - .06f, z), .017f, ink::iron);
            bar(p, Vec3(-w, .40f, z), Vec3(w, .40f, z), .014f, ink::iron);
            for (int i = 1; i < 8; ++i) { const float x = -w + 2 * w * (float)i / 8.0f, up = hi - .06f - (i % 2 ? 0 : .10f); bar(p, Vec3(x, .40f, z), Vec3(x, up, z), .009f, ink::iron, K::Ironwork, 4); }
            hoop(p, 0, hi - .06f, z, .17f, .010f, ink::iron, K::Ironwork, 7, 0, PI);
        }
        for (float s : { -w, w }) p.slab(K::Ironwork, s - .012f, s + .012f, .30f, .36f, .05f, 2.07f, ink::iron, Whole);
        bedding(p, 1.38f, .09f, 2.03f, .34f, .22f, c, 2);
        p.solid(-.74f, .74f, 0, .60f, .02f, 2.10f);
        break;
    }
    case 3:                                                        // platform
        p.slab(K::Varnished, -.84f, .84f, .10f, .28f, .06f, 2.13f, ink::walnut, Whole);
        p.slab(K::SignBoard, -.70f, .70f, 0, .10f, .25f, 1.95f, ink::black, Left | Right | Front);
        p.slab(K::Varnished, -.85f, .85f, .10f, .84f, 0, .055f, ink::walnut * 1.15f, Whole);
        for (int i = 0; i < 2; ++i) padUp(p, i ? .03f : -.80f, i ? .80f : -.03f, .46f, .80f, .055f, .13f, .04f, c.b);
        bedding(p, 1.52f, .14f, 2.05f, .28f, .20f, c, 2);
        p.solid(-.85f, .85f, 0, .52f, 0, 2.14f);
        break;
    case 4: {                                                      // sleigh: both ends roll outwards
        for (int e = 0; e < 2; ++e) {
            const float hi = e ? .72f : 1.02f, z = e ? 1.98f : .17f, out = e ? .13f : -.13f;
            for (int i = 0; i < 5; ++i) {
                const float t0 = (float)i / 5.0f, t1 = (float)(i + 1) / 5.0f;
                const float z0 = z + out * t0 * t0, z1 = z + out * t1 * t1, y0 = .12f + (hi - .12f) * t0, y1 = .12f + (hi - .12f) * t1;
                p.sheet(p.of(K::Wood), Vec3(0, .1f, 1), Vec3(-.83f, y0, z0 + .025f), Vec3(.83f, y0, z0 + .025f), Vec3(.83f, y1, z1 + .025f), Vec3(-.83f, y1, z1 + .025f), c.a * (1 + .06f * (float)(i % 2)));
                p.sheet(p.of(K::Wood), Vec3(0, .1f, -1), Vec3(-.83f, y0, z0 - .025f), Vec3(.83f, y0, z0 - .025f), Vec3(.83f, y1, z1 - .025f), Vec3(-.83f, y1, z1 - .025f), c.a);
                for (float s : { -.83f, .83f }) p.sheet(p.of(K::Wood), Vec3(s, 0, 0), Vec3(s, y0, z0 - .025f), Vec3(s, y0, z0 + .025f), Vec3(s, y1, z1 + .025f), Vec3(s, y1, z1 - .025f), c.b);
            }
            p.pipe(p.of(K::Wood), Vec3(-.845f, hi + .015f, z + out * .84f), Vec3(.845f, hi + .015f, z + out * .84f), .045f, .045f, c.b, 8);
            for (float s : { -1.0f, 1.0f }) p.disc(p.of(K::Wood), Vec3(s * .846f, hi + .015f, z + out * .84f), Vec3(s, 0, 0), .045f, c.b, 8);
        }
        for (float s : { -.82f, .78f }) p.slab(K::Wood, s, s + .04f, .16f, .38f, .17f, 1.98f, c.a, Whole);
        for (float x : { -.76f, .76f }) for (float z : { .20f, 1.95f }) p.slab(K::Wood, x - .04f, x + .04f, 0, .14f, z - .04f, z + .04f, c.b);
        bedding(p, 1.50f, .24f, 1.92f, .30f, .24f, { Vec3(.36f, .30f, .22f), Vec3(.60f, .55f, .44f) }, 2);
        p.solid(-.85f, .85f, 0, .60f, 0, 2.14f);
        break;
    }
    case 5: {                                                      // four posts and a tester
        const float w = .80f, hi = 2.0f;
        for (float x : { -w, w }) for (float z : { .05f, 2.07f }) {
            p.turnedOn(K::Varnished, x, 0, z, { { .045f, 0 }, { .045f, .45f }, { .028f, .55f }, { .040f, .85f }, { .024f, 1.1f }, { .032f, 1.7f }, { .022f, hi } }, ink::walnut, 6);
            for (int k = 0; k < 3; ++k) {                          // a curtain gathered at the post
                const float s = x > 0 ? -1.0f : 1.0f, a = x + s * (.045f + .075f * (float)k), b = a + s * .075f, d = z < 1 ? .04f : -.04f;
                p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(a, .50f, z + (k % 2 ? d : 0)), Vec3(b, .50f, z + (k % 2 ? 0 : d)), Vec3(b, hi - .04f, z + (k % 2 ? 0 : d)), Vec3(a, hi - .04f, z + (k % 2 ? d : 0)), c.a * (k % 2 ? .82f : 1.0f), true);
            }
        }
        for (float z : { .05f, 2.07f }) p.slab(K::Varnished, -w - .04f, w + .04f, hi, hi + .06f, z - .04f, z + .04f, ink::walnut, Whole);
        for (float x : { -w, w }) p.slab(K::Varnished, x - .04f, x + .04f, hi, hi + .06f, .09f, 2.03f, ink::walnut, Whole);
        p.sheet(p.of(K::Plaster), Vec3(0, -1, 0), Vec3(-w, hi + .01f, .07f), Vec3(w, hi + .01f, .07f), Vec3(w, hi + .01f, 2.05f), Vec3(-w, hi + .01f, 2.05f), c.b, true);
        for (int i = 0; i < 10; ++i) {                             // the valance, in scallops
            const float a = -w + 2 * w * (float)i / 10.0f, b = a + 2 * w / 10.0f;
            p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(a, hi - .14f, 2.112f), Vec3(b, hi - .14f, 2.112f), Vec3(b, hi + .05f, 2.112f), Vec3(a, hi + .05f, 2.112f), i % 2 ? c.a : c.a * .8f, true);
        }
        p.slab(K::Varnished, -w, w, .50f, 1.30f, .03f, .07f, ink::walnut * 1.2f, Whole);
        for (float x : { -w, w }) p.slab(K::Varnished, x - .02f, x + .02f, .28f, .42f, .08f, 2.04f, ink::walnut, Whole);
        bedding(p, 1.50f, .09f, 2.02f, .36f, .26f, c, 2);
        p.solid(-.84f, .84f, 0, .66f, .01f, 2.11f);
        break;
    }
    case 6: {                                                      // two beds, one over the other
        const float w = .48f;
        for (float x : { -w, w }) for (float z : { .05f, 2.01f }) p.slab(K::Wood, x - .035f, x + .035f, 0, 1.73f, z - .035f, z + .035f, c.a);
        for (float y : { .30f, 1.22f }) {
            for (float x : { -w, w }) p.slab(K::Wood, x - .018f, x + .018f, y, y + .14f, .08f, 1.98f, c.a, Whole);
            for (float z : { .05f, 2.01f }) { p.slab(K::Wood, -w, w, y, y + .14f, z - .018f, z + .018f, c.a, Whole); p.slab(K::Wood, -w, w, y + .30f, y + .38f, z - .015f, z + .015f, c.a, Whole); }
            p.sheet(p.of(K::Softwood), Vec3(0, -1, 0), Vec3(-w, y, .08f), Vec3(w, y, .08f), Vec3(w, y, 1.98f), Vec3(-w, y, 1.98f), ink::pine * .7f);
            bedding(p, .88f, .09f, 1.94f, y + .08f, .14f, { y < 1 ? c.b : c.b * .7f, c.a * .8f }, 1);
        }
        p.slab(K::Wood, -w + .02f, w - .02f, 1.60f, 1.66f, 2.0f, 2.03f, c.a, Whole);
        for (int i = 0; i < 4; ++i) bar(p, Vec3(.14f, .28f + .28f * (float)i, 2.035f), Vec3(.44f, .28f + .28f * (float)i, 2.035f), .015f, c.a, K::Wood);
        p.solid(-.51f, .51f, 0, 1.72f, .02f, 2.04f);
        break;
    }
    default: {                                                     // a buttoned headboard
        padUp(p, -.86f, .86f, .10f, 1.33f, .0f, .14f, .05f, c.a);
        for (int j = 0; j < 4; ++j) for (int i = 0; i < 7 - j % 2; ++i) p.ball(K::Metal, -.69f + .23f * (float)i + (j % 2 ? .115f : 0), .72f + .16f * (float)j, .142f, .018f, .018f, .012f, c.b, 3, 5);
        for (int j = 0; j < 3; ++j) for (int i = 0; i < 6; ++i) for (int k = 0; k < 2; ++k) {     // the folds between the buttons
            const float x0 = -.69f + .23f * (float)i + (j % 2 ? .115f : 0), y0 = .72f + .16f * (float)j, x1 = x0 + (k ? .115f : -.115f);
            if (x1 < -.72f || x1 > .72f || x0 > .70f) continue;
            bar(p, Vec3(x0, y0, .139f), Vec3(x1, y0 + .16f, .139f), .005f, c.a * .6f, K::Plaster, 3);
        }
        p.slab(K::Plaster, -.80f, .80f, .10f, .34f, .14f, 2.12f, c.a * .9f, Whole);
        legs(p, -.74f, .74f, .22f, 2.04f, .10f, .03f, c.b, K::Metal);
        bedding(p, 1.54f, .15f, 2.08f, .32f, .26f, { kSheet * .95f, c.a }, 2);
        for (float x : { -.32f, .32f }) { Pen q = p.turned(x, .60f, .66f, x); pad(q, -.17f, .17f, 0, .14f, -.11f, .11f, .05f, c.b); }
        p.solid(-.86f, .86f, 0, .62f, 0, 2.14f);
    } }
}

namespace {
// A sofa's body: seat cushions between two arms and a back, on feet.
struct Sofa { float w, deep, seat, back, arm, armHigh; int cushions; };
void sofa(Pen& p, const Sofa& s, const Vec3& col, const Vec3& feet, const Vec3& throwCol, bool leather) {
    const float h = .5f * s.w, in = h - s.arm;
    const NySkin k = NySkin::Plaster;
    p.slab(k, -h + .02f, h - .02f, .10f, s.seat - .13f, .05f, s.deep - .04f, col * .86f, Whole);
    legs(p, -h + .10f, h - .10f, .12f, s.deep - .10f, .11f, .028f, feet);
    padUp(p, -in, in, s.seat - .14f, s.back, 0, .20f, .06f, col * .94f);
    for (int i = 0; i < s.cushions; ++i) {
        const float a = -in + 2 * in * (float)i / (float)s.cushions + .006f, b = a + 2 * in / (float)s.cushions - .012f;
        pad(p, a, b, s.seat - .13f, s.seat + .02f, .20f, s.deep - .01f, .045f, col * 1.05f);
        if (!leather) { Pen q = p; q.f.o = p.f.at(0, 0, .20f); padUp(q, a + .01f, b - .01f, s.seat + .02f, s.back + .04f, 0, .13f, .05f, col * 1.10f); }
    }
    for (float x : { -h, in }) pad(p, x, x + s.arm, .10f, s.armHigh, 0, s.deep - .03f, .05f, col);
    if (throwCol.x > 0) { Pen q = p.turned(-in + .24f, s.seat + .03f, .42f, .35f); padUp(q, -.20f, .20f, 0, .38f, -.05f, .07f, .06f, throwCol); }
    p.solid(-h, h, 0, s.seat + .04f, .0f, s.deep);
    p.solid(-h, h, s.seat, s.back, 0, .24f);
}
void drawChairLegs(Pen& p, float w, float d0, float d1, float seat, float back, const Vec3& col) {
    for (float x : { -w, w }) {
        bar(p, Vec3(x * .96f, 0, d1), Vec3(x * .92f, seat, d1 - .02f), .017f, col, NySkin::Wood);
        bar(p, Vec3(x * .98f, 0, d0), Vec3(x * .92f, seat, d0 + .03f), .017f, col, NySkin::Wood);
        bar(p, Vec3(x * .92f, seat, d0 + .03f), Vec3(x * .90f, back, d0 - .01f), .016f, col, NySkin::Wood);
        bar(p, Vec3(x * .95f, seat * .45f, d0 + .01f), Vec3(x * .95f, seat * .45f, d1), .010f, col, NySkin::Wood, 4);
    }
}
}

void drawSeat(Pen p, int n, const Coat& c) {
    using K = NySkin;
    switch (n) {
    case 0: sofa(p, { 1.55f, .84f, .44f, .76f, .15f, .60f, 2 }, c.a, ink::oak, c.b, false); break;
    case 1: sofa(p, { 2.20f, .92f, .43f, .74f, .16f, .58f, 3 }, c.a, ink::walnut, c.b, false); break;
    case 2: {                                                      // rolled arms as high as the back, buttons
        sofa(p, { 2.02f, .90f, .43f, .70f, .16f, .60f, 2 }, c.a, ink::black, Vec3(), true);
        for (float x : { -.99f, .99f }) { p.pipe(p.of(K::Plaster), Vec3(x, .67f, .01f), Vec3(x, .67f, .90f), .085f, .085f, c.a * 1.1f, 9); p.disc(p.of(K::Plaster), Vec3(x, .67f, .901f), Vec3(0, 0, 1), .085f, c.b, 9); }
        p.pipe(p.of(K::Plaster), Vec3(-.99f, .69f, .10f), Vec3(.99f, .69f, .10f), .085f, .085f, c.a * 1.1f, 9);
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 9 - j; ++i) p.ball(K::Metal, -.72f + .18f * (float)i + .09f * (float)j, .53f + .08f * (float)j, .203f, .013f, .013f, .010f, c.b, 3, 5);
        for (int i = 0; i < 15; ++i) for (float x : { -.99f, .99f }) p.ball(K::Bronze, x, .10f + .033f * (float)i, .876f, .009f, .009f, .006f, ink::brass, 2, 4);
        break;
    }
    case 3:                                                        // a daybed against the wall, bolsters
        p.slab(K::Wood, -1.02f, 1.02f, .20f, .30f, .02f, .88f, ink::oak, Whole);
        legs(p, -.94f, .94f, .10f, .80f, .20f, .026f, ink::oak);
        pad(p, -1.0f, 1.0f, .30f, .47f, .03f, .87f, .05f, c.a);
        for (float s : { -1.0f, 1.0f }) { p.pipe(p.of(K::Plaster), Vec3(s * .88f, .58f, .08f), Vec3(s * .88f, .58f, .82f), .11f, .11f, c.b, 9); p.disc(p.of(K::Plaster), Vec3(s * .88f, .58f, .821f), Vec3(0, 0, 1), .11f, c.b * .8f, 9); }
        for (int i = 0; i < 3; ++i) { Pen q = p.turned(-.48f + .48f * (float)i, .47f, .10f, .06f * (float)(i - 1)); padUp(q, -.22f, .22f, 0, .34f, 0, .14f, .06f, i == 1 ? c.b * 1.2f : c.a * 1.25f); }
        p.solid(-1.02f, 1.02f, 0, .5f, 0, .90f);
        break;
    case 4:                                                        // pallets
        for (int l = 0; l < 2; ++l) {
            const float y = .15f * (float)l;
            for (float z : { .06f, .44f, .82f }) p.slab(K::Softwood, -.94f, .94f, y, y + .10f, z - .045f, z + .045f, ink::pine * .75f, Left | Right | Front | Back);
            for (int i = 0; i < 9; ++i) p.slab(K::Softwood, -.94f + .211f * (float)i, -.76f + .211f * (float)i, y + .10f, y + .13f, .01f, .87f, ink::pine * (i % 3 ? .9f : 1.05f), Whole);
        }
        for (int i = 0; i < 2; ++i) { const float a = i ? .01f : -.92f; pad(p, a, a + .91f, .28f, .43f, .12f, .87f, .05f, c.a); Pen q = p; padUp(q, a, a + .91f, .43f, .72f, .0f, .16f, .06f, i ? c.a : c.b); }
        p.solid(-.95f, .95f, 0, .46f, 0, .88f);
        break;
    case 5: {                                                      // a chaise: one end high
        p.slab(K::Varnished, -.88f, .88f, .20f, .27f, .04f, .72f, ink::walnut, Whole);
        for (float x : { -.80f, .80f }) for (float z : { .10f, .66f }) p.turnedOn(K::Varnished, x, 0, z, { { .015f, 0 }, { .03f, .05f }, { .018f, .12f }, { .035f, .20f } }, ink::walnut, 6);
        pad(p, -.62f, .88f, .27f, .44f, .04f, .72f, .06f, c.a);
        for (int i = 0; i < 4; ++i) {                              // the head, rising in a curve
            const float x0 = -.60f - .06f * (float)i, x1 = x0 - .06f, y0 = .40f + .115f * (float)i * (1 + .03f * (float)i), y1 = .40f + .115f * (float)(i + 1) * (1 + .03f * (float)(i + 1));
            p.sheet(p.of(K::Plaster), Vec3(1, .5f, 0), Vec3(x0, y0, .04f), Vec3(x0, y0, .72f), Vec3(x1, y1, .72f), Vec3(x1, y1, .04f), c.a * (1.0f + .04f * (float)i), true);
            for (float z : { .04f, .72f }) p.sheet(p.of(K::Plaster), Vec3(0, 0, z > .3f ? 1.0f : -1.0f), Vec3(-.88f, y0, z), Vec3(x0, y0, z), Vec3(x1, y1, z), Vec3(-.88f, y1, z), c.a * .85f);
        }
        p.slab(K::Plaster, -.89f, -.87f, .27f, .87f, .04f, .72f, c.a * .8f, Whole);
        p.pipe(p.of(K::Plaster), Vec3(-.42f, .49f, .08f), Vec3(-.42f, .49f, .68f), .075f, .075f, c.b, 8);
        for (float z : { .08f, .68f }) p.disc(p.of(K::Plaster), Vec3(-.42f, .49f, z), Vec3(0, 0, z > .3f ? 1.0f : -1.0f), .075f, c.b * .8f, 8);
        p.solid(-.89f, .89f, 0, .46f, .03f, .73f);
        break;
    }
    case 6: {                                                      // wings; round its middle, as every chair from here on
        const float d = -.36f;
        p.slab(K::Plaster, -.33f, .33f, .14f, .32f, d + .06f, .34f, c.a * .85f, Whole);
        legs(p, -.28f, .28f, d + .12f, .30f, .15f, .024f, ink::walnut);
        pad(p, -.24f, .24f, .32f, .46f, d + .16f, .36f, .05f, c.a * 1.1f);
        Pen q = p; q.f.o = p.f.at(0, 0, d);
        padUp(q, -.30f, .30f, .30f, 1.10f, 0, .18f, .06f, c.a);
        for (float s : { -1.0f, 1.0f }) {
            pad(p, s > 0 ? .24f : -.36f, s > 0 ? .36f : -.24f, .30f, .62f, d + .10f, .33f, .05f, c.a);
            p.sheet(p.of(K::Plaster), Vec3(s, 0, 0), Vec3(s * .335f, .60f, d + .04f), Vec3(s * .345f, .60f, d + .40f), Vec3(s * .335f, .96f, d + .34f), Vec3(s * .315f, 1.08f, d + .04f), c.a * .95f);
            p.sheet(p.of(K::Plaster), Vec3(-s, 0, 0), Vec3(s * .285f, .60f, d + .04f), Vec3(s * .295f, .60f, d + .40f), Vec3(s * .295f, .96f, d + .34f), Vec3(s * .285f, 1.08f, d + .04f), c.a * 1.05f);
            p.sheet(p.of(K::Plaster), Vec3(0, .4f, 1), Vec3(s * .285f, .60f, d + .40f), Vec3(s * .345f, .60f, d + .40f), Vec3(s * .335f, .96f, d + .34f), Vec3(s * .295f, .96f, d + .34f), c.b);
        }
        for (int i = 0; i < 6; ++i) p.ball(K::Metal, (i % 3 - 1) * .15f, .74f + .17f * (float)(i / 3), d + .182f, .013f, .013f, .009f, c.b, 3, 5);
        p.solid(-.36f, .36f, 0, .62f, d, .36f);
        p.solid(-.34f, .34f, .5f, 1.08f, d, d + .2f);
        break;
    }
    case 7:                                                        // painted, three rails
        drawChairLegs(p, .20f, -.20f, .20f, .44f, .88f, c.a);
        p.slab(K::Wood, -.21f, .21f, .43f, .465f, -.20f, .23f, c.a, Whole);
        for (int i = 0; i < 3; ++i) p.slab(K::Wood, -.19f, .19f, .56f + .13f * (float)i, .61f + .13f * (float)i, -.215f, -.195f, i == 2 ? c.b : c.a, Whole);
        p.solid(-.21f, .21f, 0, .47f, -.21f, .23f);
        break;
    case 8:                                                        // steam-bent: hoops for a back
        for (int i = 0; i < 4; ++i) { const float a = HALF_PI * ((float)i + .5f); bar(p, Vec3(.19f * std::cos(a) * 1.05f, 0, .19f * std::sin(a) * 1.05f), Vec3(.16f * std::cos(a), .45f, .16f * std::sin(a)), .014f, c.a, K::Wood); }
        p.turnedOn(K::Wood, 0, .44f, 0, { { .18f, 0 }, { .205f, .01f }, { .205f, .03f }, { .17f, .035f }, { 0, .028f } }, c.a, 14);
        p.disc(p.of(K::Plaster), Vec3(0, .474f, 0), Vec3(0, 1, 0), .165f, Vec3(.52f, .40f, .20f), 12);
        for (float r : { .185f, .12f }) {
            for (float s : { -1.0f, 1.0f }) bar(p, Vec3(s * r, .46f, -.14f), Vec3(s * r, .905f - .185f - (.185f - r), -.21f), .012f, c.a, K::Wood);
            hoop(p, 0, .905f - .185f - (.185f - r), -.21f, r, .012f, c.a, K::Wood, 8, 0, PI);
        }
        p.solid(-.2f, .2f, 0, .48f, -.2f, .2f);
        break;
    case 9:                                                        // rockers
        for (float s : { -1.0f, 1.0f }) {
            for (int i = 0; i < 6; ++i) { const float a = -.375f + .125f * (float)i, b = a + .125f; bar(p, Vec3(s * .25f, .02f + .55f * a * a, a), Vec3(s * .25f, .02f + .55f * b * b, b), .017f, c.b, K::Wood); }
            bar(p, Vec3(s * .25f, .05f, .20f), Vec3(s * .25f, .64f, .20f), .018f, c.a, K::Wood); bar(p, Vec3(s * .25f, .05f, -.18f), Vec3(s * .23f, 1.05f, -.34f), .018f, c.a, K::Wood);
            p.slab(K::Wood, s * .26f - .03f, s * .26f + .03f, .63f, .66f, -.24f, .27f, c.a, Whole);
        }
        p.slab(K::Wood, -.25f, .25f, .40f, .43f, -.22f, .24f, c.a, Whole);
        pad(p, -.23f, .23f, .43f, .49f, -.20f, .22f, .03f, Vec3(.40f, .13f, .09f));
        p.slab(K::Wood, -.25f, .25f, .97f, 1.07f, -.36f, -.32f, c.a, Whole);
        for (int i = 0; i < 6; ++i) bar(p, Vec3(-.18f + .072f * (float)i, .43f, -.215f), Vec3(-.18f + .072f * (float)i, .98f, -.33f), .008f, c.a, K::Wood, 4);
        p.solid(-.28f, .28f, 0, .5f, -.25f, .27f);
        break;
    case 10: {                                                     // shells of bent ply on a star
        for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5.0f; bar(p, Vec3(0, .10f, 0), Vec3(.27f * std::sin(a), .02f, .27f * std::cos(a)), .016f, ink::black); }
        bar(p, Vec3(0, .08f, 0), Vec3(0, .32f, -.02f), .028f, ink::steel, K::Brushed, 7);
        const float ply = .025f;
        auto shell = [&](const Vec3& a, const Vec3& b, float w, float thick) {      // from its lower front edge to its upper back one
            const Vec3 d = normalize(b - a), out = Vec3(0, d.z, -d.y) * (d.y > .7f ? -1.0f : -1.0f);
            const Vec3 o = out.y < 0 && d.y < .7f ? -out : out;
            const Vec3 q[4] = { a - Vec3(w, 0, 0), a + Vec3(w, 0, 0), b + Vec3(w, 0, 0), b - Vec3(w, 0, 0) };
            p.sheet(p.of(K::Varnished), -o, q[0] - o * ply, q[1] - o * ply, q[2] - o * ply, q[3] - o * ply, ink::walnut * 1.5f);
            p.sheet(p.of(K::Plaster), o, q[0] + o * thick, q[1] + o * thick, q[2] + o * thick, q[3] + o * thick, c.a * 1.1f);
            for (float s : { -1.0f, 1.0f }) { const Vec3 m(s * w, 0, 0); p.sheet(p.of(K::Plaster), Vec3(s, 0, 0), a + m - o * ply, b + m - o * ply, b + m + o * thick, a + m + o * thick, c.b); }
            p.sheet(p.of(K::Plaster), -d, a - Vec3(w, 0, 0) - o * ply, a + Vec3(w, 0, 0) - o * ply, a + Vec3(w, 0, 0) + o * thick, a - Vec3(w, 0, 0) + o * thick, c.b);
            p.sheet(p.of(K::Plaster), d, b - Vec3(w, 0, 0) - o * ply, b + Vec3(w, 0, 0) - o * ply, b + Vec3(w, 0, 0) + o * thick, b - Vec3(w, 0, 0) + o * thick, c.b);
        };
        shell(Vec3(0, .37f, .36f), Vec3(0, .33f, -.14f), .29f, .08f);
        shell(Vec3(0, .40f, -.17f), Vec3(0, .63f, -.26f), .28f, .08f);
        shell(Vec3(0, .66f, -.27f), Vec3(0, .88f, -.34f), .27f, .07f);
        for (float s : { -.345f, .345f }) { bar(p, Vec3(s, .36f, -.02f), Vec3(s, .52f, -.06f), .013f, ink::black); pad(p, s - .03f, s + .03f, .52f, .56f, -.20f, .16f, .015f, c.a); }
        p.solid(-.35f, .35f, 0, .5f, -.34f, .36f);
        break;
    }
    case 11:                                                       // a bag
        p.turnedOn(K::Plaster, 0, 0, 0, { { .20f, 0 }, { .30f, .06f }, { .305f, .18f }, { .25f, .33f }, { .15f, .47f }, { .06f, .55f }, { .035f, .59f }, { 0, .59f } }, c.a, 12);
        for (int i = 0; i < 6; ++i) { const float a = TWO_PI * (float)i / 6.0f; bar(p, Vec3(.303f * std::sin(a), .12f, .303f * std::cos(a)), Vec3(.155f * std::sin(a), .47f, .155f * std::cos(a)), .006f, c.b, K::Plaster, 3); }
        p.solid(-.24f, .24f, 0, .40f, -.24f, .24f);
        break;
    case 12:
        for (int i = 0; i < 4; ++i) { const float a = HALF_PI * ((float)i + .5f); bar(p, Vec3(.185f * std::sin(a), 0, .185f * std::cos(a)), Vec3(.09f * std::sin(a), .70f, .09f * std::cos(a)), .012f, ink::chrome); }
        p.turnedOn(K::Chrome, 0, 0, 0, { { .150f, .26f }, { .160f, .27f }, { .150f, .28f } }, ink::chrome, 10);
        p.turnedOn(K::Plaster, 0, .69f, 0, { { .15f, 0 }, { .175f, .02f }, { .175f, .06f }, { .15f, .085f }, { 0, .085f } }, c.a, 12);
        p.solid(-.17f, .17f, 0, .77f, -.17f, .17f);
        break;
    default:                                                       // slats on crossed legs
        for (float s : { -1.0f, 1.0f }) {
            bar(p, Vec3(s * .22f, .013f, .25f), Vec3(s * .22f, .82f, -.25f), .013f, ink::iron); bar(p, Vec3(s * .20f, .013f, -.22f), Vec3(s * .20f, .45f, .20f), .013f, ink::iron);
        }
        for (int i = 0; i < 5; ++i) p.slab(K::Wood, -.23f, .23f, .44f, .46f, -.17f + .082f * (float)i, -.10f + .082f * (float)i, c.a, Whole);
        for (int i = 0; i < 3; ++i) { const float y = .56f + .09f * (float)i, z = .25f - .61f * y; p.slab(K::Wood, -.23f, .23f, y, y + .065f, z - .01f, z + .012f, c.a, Whole); }
        p.solid(-.23f, .23f, 0, .47f, -.2f, .24f);
    }
}

} // namespace nyhome
} // namespace pm
