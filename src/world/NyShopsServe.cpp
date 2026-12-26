// NyShopsServe.cpp - where something is done to one, or by one: the bar, the
// barber, the laundromat, the boxing gym and the betting shop.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {

// ================================== the bar ==================================
void bar(Shop& s) {
    Dice& g = s.g;
    const Vec3 wood = s.nth % 2 ? ink::walnut : Vec3(.26f, .10f, .05f), leather = s.look.board * .8f + Vec3(.05f, .02f, .015f);
    const float c0 = s.z0 + 1.7f, c1 = s.z1 - 1.7f, len = c1 - c0, off = 1.40f;
    Pen c = s.wall(1, c0, c1, off);
    counter(c, g, len, .62f, 1.10f, Counter::Panel, wood, wood * 1.4f);
    c.pipe(S::Bronze, Vec3(-.5f * len, 1.06f, .70f), Vec3(.5f * len, 1.06f, .70f), .028f, ink::brass, 6);
    c.pipe(S::Bronze, Vec3(-.5f * len, .20f, .80f), Vec3(.5f * len, .20f, .80f), .028f, ink::brass, 6);
    // The return of the bar at the street end, and the taps in the middle.
    for (int i = 0; i < 4; ++i) {
        const float x = -.24f + .16f * (float)i;
        c.pipe(S::Bronze, Vec3(x, 1.38f, .16f), Vec3(x, 1.38f, .26f), .015f, ink::brass, 5);
        c.pipe(c.of(S::Moulded), Vec3(x, 1.40f, .18f), Vec3(x, 1.62f, .16f), .018f, .028f, i == 0 ? ink::red : i == 1 ? ink::green : i == 2 ? ink::cream : ink::blue, 6);
    }
    c.pipe(S::Bronze, Vec3(-.34f, 1.38f, .18f), Vec3(.34f, 1.38f, .18f), .035f, ink::brass, 7);
    for (float x : { -.26f, .26f }) c.pipe(S::Bronze, Vec3(x, 1.10f, .18f), Vec3(x, 1.38f, .18f), .030f, ink::brass, 7);
    const int n = std::max(3, (int)(len / .78f));
    for (int i = 0; i < n; ++i) {
        const float x = len * (((float)i + .5f) / (float)n - .5f);
        if (std::fabs(x + s.a * .30f * len) < .5f) continue;
        stool(c, x, 1.02f, .80f, leather);
        if (g.chance(.55f)) {                                 // a glass, half drunk
            c.pipe(c.of(S::Metal), Vec3(x + .12f, 1.10f, .46f), Vec3(x + .12f, 1.10f + .10f, .46f), .030f, .036f, Vec3(.52f, .30f, .05f), 7);
            c.pipe(c.of(S::Moulded), Vec3(x + .12f, 1.20f, .46f), Vec3(x + .12f, 1.225f, .46f), .036f, .036f, ink::cream, 7);
            c.disc(c.of(S::Moulded), Vec3(x + .12f, 1.225f, .46f), Vec3(0, 1, 0), .036f, ink::cream, 7);
        }
        if (i % 2) c.solid(x - .15f, x + .15f, 0, .80f, .88f, 1.16f, Surface::ThinMetal);
        else c.seat(x, 1.38f, 0, -1, "Bar stool");
    }
    s.counterAt(s.a * (s.half - off - .62f - .5f), .5f * (c0 + c1) - .30f * len, s.a, 0);

    // The back bar: a carved front of mirrors with bottles standing before them.
    Pen b = s.wall(1, c0, c1, .03f);
    counter(b, g, len, .48f, .95f, Counter::Panel, wood, wood * 1.3f);
    const int bays = std::max(2, (int)(len / 1.6f));
    for (int i = 0; i <= bays; ++i) {
        const float x = len * ((float)i / (float)bays - .5f), t = i == 0 || i == bays ? .10f : .07f;
        b.slab(S::Wood, clampf(x - t, -.5f * len, .5f * len), clampf(x + t, -.5f * len, .5f * len), .95f, 2.55f, 0, .20f, wood, Standing);
        b.turnedOn(S::Wood, clampf(x, -.5f * len + .1f, .5f * len - .1f), 2.55f, .10f, { { .10f, 0 }, { .06f, .04f }, { .09f, .12f }, { 0, .20f } }, wood * 1.3f, 8);
    }
    b.slab(S::Wood, -.5f * len - .06f, .5f * len + .06f, 2.45f, 2.60f, 0, .28f, wood * 1.2f, Whole);
    for (int i = 0; i < bays; ++i) {
        const float x0 = len * ((float)i / (float)bays - .5f) + .08f, x1 = len * ((float)(i + 1) / (float)bays - .5f) - .08f;
        b.face(b.of(S::Metal), x0, x1, 1.0f, 2.42f, .035f, ink::mirror * .75f);
        for (int r = 0; r < 3; ++r) {
            const float y = .95f + .46f * (float)r, z = .40f - .12f * (float)r;
            if (r) b.slab(S::Wood, x0, x1, y - .025f, y, .04f, z + .02f, wood * 1.2f, Front | Top);
            goods(b, g, Stock::Bottles, x0 + .02f, x1 - .02f, y, z, .2f, .36f);
        }
        b.slab(b.glow(), x0, x1, 2.40f, 2.42f, .05f, .08f, s.look.light, Whole);
    }
    till(b, s.a * -.30f * len, .95f, .24f, ink::brass);
    // Neon over it.
    const Vec3 hue = s.nth % 2 ? ink::neonBlue : ink::neonRed;
    b.text(b.of(S::Plaster), s.nth % 2 ? "COLD BEER" : "COCKTAILS", 0, 2.92f, .05f, .26f, hue * .5f + Vec3(.1f, .1f, .1f), { .10f });
    b.text(b.glow(), s.nth % 2 ? "COLD BEER" : "COCKTAILS", 0, 2.92f, .06f, .26f, hue, { .07f });

    // Booths of dark wood along the other wall, a dartboard, a television.
    const float b0 = s.z0 + 1.6f, b1 = s.z1 - 1.5f;
    const int booths = std::max(1, (int)((b1 - b0) / 2.0f) - 1);
    for (int i = 0; i < booths; ++i) {
        const float z = b0 + .9f + 1.95f * (float)i;
        Pen w = s.wall(-1, z - .85f, z + .85f, .03f);
        for (float k : { -1.0f, 1.0f }) {
            const float x0 = k > 0 ? .40f : -.86f, x1 = x0 + .46f, p0 = k > 0 ? .80f : -.86f;
            w.slab(S::Plaster, x0, x1, .36f, .47f, .02f, 1.10f, leather, Standing);
            w.slab(S::Wood, x0, x1, 0, .36f, .02f, 1.06f, wood * .7f, Standing);
            w.slab(S::Wood, p0, p0 + .06f, .47f, 1.45f, 0, 1.12f, wood, Standing);
            w.solid(x0, x1, 0, .47f, 0, 1.1f);
            w.solid(p0, p0 + .06f, .47f, 1.45f, 0, 1.12f);
        }
        table(w.in(0, 0, .56f), .30f, .46f, .76f, wood * 1.3f, false);
        poster(w, g, 0, 1.85f, .8f, .55f, ink::brass);
        if (i % 2 == 0) s.pen().seat(-s.a * (s.half - 1.6f), z, s.a, 0, "Booth");
        pendant(w, 0, s.ceil, .56f, 1.35f, ink::green, ink::warm, 0);
    }
    const float d0 = b0 + 1.95f * (float)booths;
    if (b1 - d0 > 1.0f) {
        Pen w = s.wall(-1, d0, b1, .03f);
        w.slab(S::SignBoard, -.45f, .45f, 1.25f, 2.20f, 0, .04f, ink::black, OnWall);
        for (int k = 0; k < 4; ++k) w.disc(w.of(S::Moulded), Vec3(0, 1.73f, .045f + .004f * (float)k), Vec3(0, 0, 1), .30f - .085f * (float)k, k == 3 ? ink::red : k % 2 ? ink::green : ink::cream, 16);
        for (int k = 0; k < 10; ++k) { const float a = TWO_PI * (float)k / 10.0f; w.pipe(S::Chrome, Vec3(.03f * std::cos(a), 1.73f + .03f * std::sin(a), .062f), Vec3(.29f * std::cos(a), 1.73f + .29f * std::sin(a), .062f), .003f, ink::chrome, 3); }
        for (float k : { -.06f, .10f }) w.pipe(S::Moulded, Vec3(k, 1.70f + k, .06f), Vec3(k + .02f, 1.72f + k, .20f), .008f, ink::red, 4);
    }
    const float lo = s.a > 0 ? s.backLo() : s.backHi() - 1.7f, mid = lo + .85f;
    Pen e = s.back(mid - .8f, mid + .8f, .02f);
    screen(e, g, 0, 2.05f, .30f, 1.15f, .68f, ink::black);
    // Pool, if there is the floor for it: 2.5 by 1.4 m and a cue's length round it.
    if (s.half > 5.2f) {
        Pen t = s.pen().in(-s.a * .15f * s.half, 0, lerpf(s.z0, s.z1, .55f), 0);
        t.slab(S::Wood, -.70f, .70f, .62f, .86f, -1.25f, 1.25f, wood, Whole);
        t.floor(S::Plaster, -.58f, .58f, -1.13f, 1.13f, .868f, ink::green * 1.2f);
        for (float x : { -.60f, .60f }) for (float z : { -1.12f, 0.0f, 1.12f }) t.disc(t.of(S::Moulded), Vec3(x * .97f, .872f, z), Vec3(0, 1, 0), .055f, ink::black, 9);
        for (float x : { -.5f, .5f }) for (float z : { -1.0f, 1.0f }) t.pipe(t.of(S::Wood), Vec3(x, 0, z), Vec3(x, .62f, z), .06f, .10f, wood, 8);
        static const Vec3 balls[] = { ink::yellow, ink::blue, ink::red, ink::violet, ink::orange, ink::green, ink::wine, ink::black };
        for (int i = 0; i < 8; ++i) t.ball(S::Plaster, g.in(-.45f, .45f), .897f, g.in(-1.0f, 1.0f), .029f, .029f, .029f, balls[i], 4, 7);
        t.pipe(S::Softwood, Vec3(-.4f, .90f, -.7f), Vec3(.5f, .95f, .6f), .011f, ink::pine, 5);
        t.solid(-.70f, .70f, 0, .88f, -1.25f, 1.25f);
        for (float z : { -.6f, .6f }) pendant(t, 0, s.ceil, z, 1.35f, ink::green, ink::warm, 0);
    } else
        for (int i = 0; i < 2; ++i) {                          // barrels to stand at
            const float z = lerpf(s.z0 + 2.6f, s.z1 - 2.2f, i ? .85f : .2f);
            if (s.half < 4.4f) break;
            Pen t = s.pen().in(-s.a * .10f * s.half, 0, z);
            t.turnedOn(S::Wood, 0, 0, 0, { { .24f, 0 }, { .31f, .45f }, { .24f, .95f }, { .34f, .96f }, { .34f, 1.0f }, { 0, 1.0f } }, wood * 1.3f, 12);
            for (float y : { .15f, .72f }) t.turnedOn(S::Ironwork, 0, y, 0, { { .285f, 0 }, { .29f, .05f } }, ink::iron, 12);
            t.solid(-.27f, .27f, 0, 1.0f, -.27f, .27f);
        }
}

// ================================= the barber ================================
void barber(Shop& s) {
    Dice& g = s.g;
    const Vec3 hide = s.look.dado, wood = s.nth % 2 ? ink::white : ink::walnut;
    // A chair to each mirror along the counter's wall.
    const float c0 = s.z0 + 2.3f, c1 = s.z1 - .4f;
    const int n = std::max(2, std::min(5, (int)((c1 - c0) / 1.75f)));
    const float each = (c1 - c0) / (float)n;
    for (int i = 0; i < n; ++i) {
        Pen w = s.wall(1, c0 + each * (float)i, c0 + each * (float)(i + 1), .03f);
        const float h = .5f * each - .06f;
        w.slab(S::SignBoard, -h, h, .82f, .88f, 0, .40f, ink::white, Whole);
        w.slab(S::Wood, -h, h, .30f, .82f, 0, .36f, wood, Whole);
        for (float x : { -.5f * h, .5f * h }) w.pipe(S::Bronze, Vec3(x - .08f, .62f, .38f), Vec3(x + .08f, .62f, .38f), .010f, ink::brass, 4);
        w.slab(S::Wood, -h, h, 1.02f, 2.22f, 0, .05f, wood * 1.2f, OnWall);
        w.face(w.of(S::Metal), -h + .06f, h - .06f, 1.08f, 2.16f, .058f, ink::mirror);
        for (float x : { -h + .03f, h - .03f }) for (float y : { 1.25f, 1.62f, 2.0f }) nymesh::ball(w.glow(), w.at(Vec3(x, y, .08f)), Vec3(.035f, .035f, .035f), ink::warm, 4, 7);
        // Tonics, brushes, a jar of blue water with combs in it.
        goods(w, g, Stock::Bottles, -h + .05f, -.15f, .88f, .28f, .2f, .26f);
        w.pipe(w.of(S::Metal), Vec3(.10f, .88f, .20f), Vec3(.10f, 1.08f, .20f), .045f, .045f, ink::sky, 8);
        for (int k = 0; k < 3; ++k) w.slab(S::Moulded, .08f + .02f * (float)k, .09f + .02f * (float)k, 1.0f, 1.17f, .18f, .21f, ink::black, Whole);
        for (int k = 0; k < 4; ++k) w.slab(S::Moulded, .30f, .52f, .88f + .035f * (float)k, .91f + .035f * (float)k, .08f, .30f, ink::white, Standing);
        w.solid(-h, h, 0, .88f, 0, .40f);
        // The chair: a drum, a seat, padded arms, a head rest, a step for the feet. It looks at the room.
        Pen c = w.in(0, 0, 1.30f);
        c.turnedOn(S::Chrome, 0, 0, 0, { { .30f, 0 }, { .30f, .03f }, { .09f, .08f }, { .08f, .38f }, { .20f, .42f } }, ink::chrome, 14);
        c.slab(S::Plaster, -.27f, .27f, .42f, .56f, -.26f, .28f, hide, Whole);
        c.sheet(c.of(S::Plaster), Vec3(0, .2f, 1), Vec3(-.25f, .56f, -.22f), Vec3(.25f, .56f, -.22f), Vec3(.23f, 1.10f, -.40f), Vec3(-.23f, 1.10f, -.40f), hide);
        c.sheet(c.of(S::Plaster), Vec3(0, -.2f, -1), Vec3(-.25f, .50f, -.30f), Vec3(.25f, .50f, -.30f), Vec3(.23f, 1.10f, -.48f), Vec3(-.23f, 1.10f, -.48f), hide * .8f);
        for (float k : { -1.0f, 1.0f }) {
            c.sheet(c.of(S::Chrome), Vec3(k, 0, 0), Vec3(k * .25f, .50f, -.30f), Vec3(k * .25f, .56f, -.22f), Vec3(k * .23f, 1.10f, -.40f), Vec3(k * .23f, 1.10f, -.48f), ink::chrome);
            c.slab(S::Plaster, k * .31f - .045f, k * .31f + .045f, .74f, .80f, -.22f, .24f, hide, Whole);
            c.pipe(S::Chrome, Vec3(k * .31f, .50f, .10f), Vec3(k * .31f, .74f, .10f), .018f, ink::chrome, 5);
        }
        c.sheet(c.of(S::Plaster), Vec3(0, 1, 0), Vec3(-.23f, 1.10f, -.40f), Vec3(.23f, 1.10f, -.40f), Vec3(.23f, 1.10f, -.48f), Vec3(-.23f, 1.10f, -.48f), hide);
        c.slab(S::Plaster, -.13f, .13f, 1.15f, 1.32f, -.50f, -.41f, hide, Whole);
        c.slab(S::Chrome, -.18f, .18f, .16f, .20f, .42f, .66f, ink::chrome, Whole);
        c.pipe(S::Chrome, Vec3(0, .42f, .26f), Vec3(0, .18f, .50f), .025f, ink::chrome, 5);
        c.solid(-.30f, .30f, 0, 1.0f, -.42f, .30f, Surface::Metal);
        if (i % 2 == 0) c.seat(0, .75f, 0, 1, "Barber's chair");
    }
    // The desk by the door, with the till and the price list.
    const float t0 = s.z0 + 1.05f, t1 = t0 + 1.0f;
    counter(s.wall(1, t0, t1, .75f), g, t1 - t0, .50f, 1.02f, Counter::Panel, wood, ink::white);
    till(s.wall(1, t0, t1, .75f), 0, 1.02f, .24f, ink::brass);
    menuBoard(s.wall(1, t0 - .1f, t1 + .1f, .03f), g, 0, 1.95f, 1.0f, .95f, "PRICES", ink::black * 1.3f, ink::white);
    s.counterAt(s.a * (s.half - .75f - .50f - .50f), .5f * (t0 + t1), s.a, 0);
    // Those who wait: chairs along the other wall, magazines, photographs of haircuts.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - 1.6f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    const int m = std::max(2, (int)(wl / .68f));
    for (int i = 0; i < m; ++i) {
        const float x = wl * (((float)i + .5f) / (float)m - .5f);
        if (i % 4 == 2) {
            table(w.in(x, 0, .32f), .28f, .26f, .45f, wood, false);
            for (int k = 0; k < 3; ++k) w.slab(S::Moulded, x - .20f + .05f * (float)k, x + .05f + .05f * (float)k, .452f + .008f * (float)k, .460f + .008f * (float)k, .14f + .05f * (float)k, .46f, k % 2 ? ink::red : ink::sky, Standing);
        } else {
            chair(w.in(x, 0, .32f), hide * .8f + Vec3(.02f, .02f, .02f), false);
            if (i % 4 == 0) w.seat(x, .85f, 0, 1, "Waiting chair");
        }
        if (i % 2 == 0) {                                     // heads, each with its hair
            const Vec3 skin = lerp(Vec3(.55f, .36f, .25f), Vec3(.14f, .07f, .04f), g.f());
            w.slab(S::SignBoard, x - .24f, x + .24f, 1.45f, 2.05f, 0, .02f, ink::black, OnWall);
            w.face(w.of(S::Plaster), x - .21f, x + .21f, 1.48f, 2.02f, .024f, s.look.wall * .8f);
            w.disc(w.of(S::Plaster), Vec3(x, 1.74f, .028f), Vec3(0, 0, 1), .115f, skin, 12);
            w.face(w.of(S::Plaster), x - .16f, x + .16f, 1.48f, 1.60f, .028f, hide);
            w.face(w.of(S::Plaster), x - .045f, x + .045f, 1.58f, 1.68f, .030f, skin * .85f);
            const Vec3 hair = g.chance(.5f) ? ink::black : Vec3(.22f, .11f, .04f);
            w.face(w.of(S::Plaster), x - .12f, x + .12f, 1.79f, 1.79f + g.in(.06f, .16f), .032f, hair);
            for (float k : { -1.0f, 1.0f }) w.face(w.of(S::Plaster), std::min(x + k * .12f, x + k * .09f), std::max(x + k * .12f, x + k * .09f), 1.79f - g.in(.02f, .13f), 1.82f, .032f, hair);
        }
    }
    w.solid(-.5f * wl, .5f * wl, 0, .47f, .10f, .54f);
    // A pole turning inside too, and a coat stand.
    Pen p = s.pen();
    const float px = s.a > 0 ? s.backLo() + .1f : s.backHi() - .1f, pz = s.z1 - .30f;
    p.pipe(S::Wood, Vec3(px, 0, pz), Vec3(px, 1.8f, pz), .025f, wood * .8f + Vec3(.03f, .03f, .03f), 6);
    for (int i = 0; i < 4; ++i) { const float a = HALF_PI * (float)i + .4f; p.pipe(S::Wood, Vec3(px, 1.62f, pz), Vec3(px + .20f * std::cos(a), 1.78f, pz + .20f * std::sin(a)), .014f, wood, 4); p.pipe(S::Wood, Vec3(px, .18f, pz), Vec3(px + .24f * std::cos(a), .02f, pz + .24f * std::sin(a)), .016f, wood, 4); }
    shirt(p.turned(px, 0, pz - .12f, .5f), 0, 1.66f, 0, .40f, .85f, ink::slate, true);
    fan(p, 0, s.ceil, lerpf(s.z0, s.z1, .5f), .62f);
}

// =============================== the laundromat ==============================
void laundry(Shop& s) {
    Dice& g = s.g;
    const Vec3 body = s.nth % 2 ? ink::white : Vec3(.60f, .62f, .56f), trim = s.look.dado;
    auto washers = [&](Pen p, float len, bool dryer) {
        const float w = dryer ? .78f : .70f, deep = dryer ? .80f : .72f, high = dryer ? 1.95f : 1.05f;
        const int n = std::max(1, (int)(len / w));
        for (int i = 0; i < n; ++i) {
            const float x = w * ((float)i - .5f * (float)(n - 1));
            p.slab(S::Metal, x - .5f * w + .012f, x + .5f * w - .012f, .06f, high, 0, deep, body * g.in(.93f, 1.05f), Standing);
            for (int k = 0; k < (dryer ? 2 : 1); ++k) {
                const float y = dryer ? .50f + .92f * (float)k : .50f, r = dryer ? .27f : .21f;
                p.pipe(p.of(S::Chrome), Vec3(x, y, deep), Vec3(x, y, deep + .045f), r, r * .94f, ink::chrome, 14);
                p.disc(p.of(S::Metal), Vec3(x, y, deep + .02f), Vec3(0, 0, 1), r * .92f, ink::pane * .6f, 14);
                // Washing, caught going round.
                if (g.chance(.6f)) { const Vec3 c = g.chance(.5f) ? ink::white : g.chance(.5f) ? ink::red : ink::sky; for (int q = 0; q < 3; ++q) p.disc(p.of(S::Moulded), Vec3(x + g.in(-.3f, .3f) * r, y - g.in(.1f, .45f) * r, deep + .024f + .004f * (float)q), Vec3(0, 0, 1), g.in(.25f, .42f) * r, c * (1.0f - .15f * (float)q), 7); }
                p.slab(S::Chrome, x + r * .92f, x + r * 1.12f, y - .05f, y + .05f, deep, deep + .06f, ink::chrome, OnWall);
            }
            const float y = dryer ? .94f : .84f;
            p.face(p.of(S::Plaster), x - .5f * w + .04f, x + .5f * w - .04f, y, y + (dryer ? .08f : .15f), deep + .006f, trim);
            for (int k = 0; k < 2; ++k) p.disc(p.of(S::Enamel), Vec3(x - .22f + .12f * (float)k, y + (dryer ? .04f : .075f), deep + .012f), Vec3(0, 0, 1), .025f, ink::white, 8);
            p.slab(S::Brushed, x + .12f, x + .24f, y + .01f, y + (dryer ? .07f : .13f), deep, deep + .03f, ink::steel, OnWall);
        }
        p.slab(S::Enamel, -.5f * w * (float)n, .5f * w * (float)n, 0, .06f, .04f, deep - .05f, ink::black, Standing);
        p.solid(-.5f * w * (float)n, .5f * w * (float)n, 0, high, 0, deep, Surface::ThinMetal);
        return w * (float)n;
    };
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .4f;
    // Dryers all down one wall, washers down the other and back to back in the middle.
    const float desk = 1.9f;
    washers(s.wall(1, s.z0 + 1.2f + desk + .3f, w1, .03f), w1 - s.z0 - 1.5f - desk, true);
    washers(s.wall(-1, w0, s.z1 - 1.2f, .03f), s.z1 - 1.2f - w0, false);
    Pen shelf = s.wall(-1, w0, s.z1 - 1.2f, .03f);
    goods(shelf, g, Stock::Packs, -.45f * (w1 - w0), -.15f * (w1 - w0), 1.05f, .40f, .22f, .30f);
    for (int i = 0; i < 3; ++i) poster(shelf, g, (w1 - w0) * (.28f * (float)i - .28f), 1.95f, .85f, .5f, trim);
    s.rows(.95f, .85f, 1.0f, s.z0 + 3.0f, s.z1 - 2.0f, [&](Pen p, float len) {
        if (s.half < 5.0f || g.chance(.25f)) {
            // A table to fold on, with somebody's piles, and baskets on wheels.
            table(p, .5f * len, .45f, .86f, ink::white, false);
            goods(p, g, Stock::Folded, -.48f * len, .10f * len, .86f, .30f, .40f, .35f);
            p.slab(S::Metal, .20f * len, .20f * len + .6f, .86f, 1.12f, -.22f, .22f, ink::sky, Left | Right | Front | Back);
            p.ball(S::Moulded, .20f * len + .3f, 1.10f, 0, .27f, .12f, .19f, ink::white, 5, 8);
        } else {
            washers(p.in(0, 0, .02f), len, false);
            washers(p.in(0, 0, -.02f, 2), len, false);
            p.slab(S::Metal, -.5f * len + .1f, .5f * len - .1f, 1.05f, 1.45f, -.12f, .12f, trim, Standing);
        }
    });
    // The attendant's hatch, by the door: bags in blue paper on the shelves behind.
    const float d0 = s.z0 + 1.2f, d1 = d0 + desk;
    counter(s.wall(1, d0, d1, .95f), g, desk, .55f, 1.0f, Counter::Panel, trim, ink::white);
    till(s.wall(1, d0, d1, .95f), .4f, 1.0f, .26f, ink::steel);
    Pen scale = s.wall(1, d0, d1, .95f);
    scale.slab(S::Brushed, -.65f, -.25f, 1.0f, 1.06f, .10f, .45f, ink::steel, Standing);
    scale.ball(S::Moulded, -.45f, 1.24f, .28f, .22f, .19f, .17f, ink::blue * 1.4f, 5, 8);
    ShelfLook sh;
    sh.high = 2.2f; sh.deep = .36f; sh.rows = 4; sh.col = ink::white;
    shelves(s.wall(1, d0, d1, .03f), g, desk, sh, Stock::Crates, Stock::Folded);
    s.counterAt(s.a * (s.half - .95f - .55f - .55f), .5f * (d0 + d1), s.a, 0);
    // Chairs bolted to a rail, facing the street, and a change machine on the partition.
    const float lo = s.backLo() + .1f, hi = s.backHi() - .1f;
    Pen b = s.back(lo, hi, .02f);
    const float bl = hi - lo;
    const int n = std::max(2, (int)((bl - 2.0f) / .56f));
    const float side = s.a;                                    // along the partition, +x is to the left of who looks in
    for (int i = 0; i < n; ++i) {
        const float x = side * (.5f * bl - .5f - .56f * (float)i);
        Pen q = b.in(x, 0, .30f);
        q.slab(S::Plaster, -.23f, .23f, .42f, .46f, -.20f, .22f, trim, Whole);
        q.sheet(q.of(S::Plaster), Vec3(0, .1f, 1), Vec3(-.22f, .46f, -.18f), Vec3(.22f, .46f, -.18f), Vec3(.22f, .86f, -.25f), Vec3(-.22f, .86f, -.25f), trim, true);
        q.pipe(S::Ironwork, Vec3(0, .42f, 0), Vec3(0, 0, 0), .025f, ink::iron, 5);
        if (i % 2 == 0) b.seat(x, .85f, 0, 1, "Plastic chair");
    }
    const float x0 = side * (.5f * bl - .5f - .56f * (float)(n - 1)) , xa = std::min(x0, side * (.5f * bl - .5f)) - .24f, xb = std::max(x0, side * (.5f * bl - .5f)) + .24f;
    b.solid(xa, xb, 0, .46f, .10f, .52f);
    const float mx = side * (-.5f * bl + 1.40f);
    b.slab(S::Enamel, mx - .35f, mx + .35f, .55f, 1.75f, 0, .35f, ink::red, Whole);
    b.text(b.of(S::Plaster), "CHANGE", mx, 1.60f, .356f, .11f, ink::white, { .2f });
    b.slab(S::Chrome, mx - .20f, mx + .20f, .70f, .82f, .35f, .42f, ink::chrome, OnWall);
    b.face(b.of(S::Enamel), mx - .10f, mx + .10f, 1.20f, 1.24f, .356f, ink::black);
    clock(b, 0, 2.55f, 0, .24f);
}

// ================================ the boxing gym =============================
void gym(Shop& s) {
    Dice& g = s.g;
    const float side = std::min(5.4f, 2.0f * s.half - 4.6f);
    Pen p = s.pen();
    // The ring, at the far end, a step and a half off the floor.
    const float cz = s.z1 - .5f * side - 1.1f, r = .5f * side, y = .62f;
    Pen q = p.in(0, 0, cz);
    q.slab(S::Plaster, -r, r, 0, y - .06f, -r, r, s.look.board, Left | Right | Front | Back);
    q.slab(S::Moulded, -r - .03f, r + .03f, y - .06f, y, -r - .03f, r + .03f, ink::cream, Whole);
    q.text(q.of(S::Plaster), "NO EXCUSES", 0, .30f, -r - .006f, .26f, s.look.letters, { .2f }, -1);
    q.solid(-r, r, 0, y, -r, r);
    const float e = r - .42f;
    const Vec3 corners[2] = { ink::red, ink::blue };
    for (float a : { -1.0f, 1.0f })
        for (float b : { -1.0f, 1.0f }) {
            const Vec3 c = a * b > 0 ? corners[a > 0 ? 0 : 1] : ink::white;
            q.pipe(S::Ironwork, Vec3(a * e, y, b * e), Vec3(a * e, y + 1.42f, b * e), .045f, ink::iron, 8);
            q.pipe(S::Plaster, Vec3(a * (e - .10f), y + .30f, b * (e - .10f)), Vec3(a * (e - .10f), y + 1.35f, b * (e - .10f)), .075f, c, 7);
            q.solid(a * e - .08f, a * e + .08f, y, y + 1.4f, b * e - .08f, b * e + .08f, Surface::Metal);
        }
    const Vec3 ropes[4] = { ink::red, ink::white, ink::blue, ink::white };
    for (int k = 0; k < 4; ++k) {
        const float h = y + .42f + .29f * (float)k;
        for (float a : { -1.0f, 1.0f }) {
            q.pipe(S::Plaster, Vec3(-e, h, a * e), Vec3(e, h, a * e), .020f, ropes[k], 5);
            q.pipe(S::Plaster, Vec3(a * e, h, -e), Vec3(a * e, h, e), .020f, ropes[k], 5);
        }
    }
    for (float a : { -1.0f, 1.0f }) q.solid(a * e - .03f, a * e + .03f, y + .4f, y + 1.35f, -e, e), q.solid(-e, e, y + .4f, y + 1.35f, a * e - .03f, a * e + .03f);
    for (int i = 0; i < 4; ++i) tube(q, (i % 2 ? .3f : -.7f) * r, (i % 2 ? .7f : -.3f) * r, (i / 2 ? .3f : -.7f) * r, (i / 2 ? .7f : -.3f) * r, s.ceil, s.look.light);
    // A stool and a bucket in the red corner.
    stool(q.in(0, y, 0), e - .45f, e - .45f, .5f, ink::red);

    // Heavy bags on chains in a row, the speed bag on its board.
    const float b0 = s.z0 + 2.2f, b1 = cz - r - 1.0f;
    const int n = std::max(2, (int)((b1 - b0) / 1.5f));
    for (int i = 0; i < n; ++i) {
        const float z = lerpf(b0, b1, ((float)i + .5f) / (float)n), x = -s.a * (s.half - 1.5f);
        const Vec3 hide = i % 3 == 0 ? ink::red : i % 3 == 1 ? ink::black * 1.7f : Vec3(.34f, .17f, .08f);
        p.slab(S::Ironwork, x - .06f, x + .06f, s.ceil - .12f, s.ceil, z - .25f, z + .25f, ink::iron, Whole);
        p.pipe(S::Chrome, Vec3(x, s.ceil - .1f, z), Vec3(x, 2.15f, z), .012f, ink::chrome, 4);
        for (int k = 0; k < 4; ++k) { const float a = HALF_PI * (float)k; p.pipe(S::Chrome, Vec3(x, 2.15f, z), Vec3(x + .16f * std::cos(a), 1.92f, z + .16f * std::sin(a)), .008f, ink::chrome, 3); }
        p.turnedOn(S::Plaster, x, .72f, z, { { 0, 0 }, { .15f, .02f }, { .18f, .08f }, { .18f, 1.14f }, { .16f, 1.2f }, { 0, 1.21f } }, hide, 12);
        for (float yy : { .95f, 1.55f }) p.turnedOn(S::Moulded, x, yy, z, { { .184f, 0 }, { .184f, .05f } }, ink::white * .8f, 12);
        p.solid(x - .16f, x + .16f, .72f, 1.93f, z - .16f, z + .16f, Surface::Flesh);
    }
    Pen w = s.wall(1, s.z0 + 3.2f, s.z0 + 4.4f, .03f);
    w.slab(S::Softwood, -.45f, .45f, 2.10f, 2.16f, 0, .90f, ink::pine, Whole);
    for (float k : { -.4f, .4f }) w.pipe(S::Ironwork, Vec3(k, 1.6f, 0), Vec3(k, 2.1f, .8f), .02f, ink::iron, 5);
    w.pipe(S::Chrome, Vec3(0, 2.1f, .5f), Vec3(0, 2.0f, .5f), .012f, ink::chrome, 4);
    w.turnedOn(S::Moulded, 0, 1.70f, .5f, { { 0, 0 }, { .11f, .08f }, { .12f, .16f }, { .03f, .30f }, { 0, .31f } }, ink::red, 10);

    // Weights: a rack of iron, a bench, a mirror behind them.
    const float m0 = s.z0 + 4.8f, m1 = std::min(m0 + 3.6f, s.z1 - 3.0f), ml = m1 - m0;
    Pen m = s.wall(1, m0, m1, .03f);
    m.face(m.of(S::Metal), -.5f * ml, .5f * ml, .35f, 2.2f, .035f, ink::mirror);
    for (int k = 0; k < 2; ++k) {
        m.slab(S::Ironwork, -.5f * ml, .5f * ml, .28f + .42f * (float)k, .33f + .42f * (float)k, .10f, .48f - .14f * (float)k, ink::iron * 2, Whole);
        for (float x = -.5f * ml + .25f; x < .5f * ml - .1f; x += .42f) {
            const float rr = .055f + .02f * (float)((int)((x + ml) * 7.0f) % 3);
            for (float z : { .14f, .36f }) { m.pipe(m.of(S::Enamel), Vec3(x, .33f + rr + .42f * (float)k, z), Vec3(x, .33f + rr + .42f * (float)k, z + .09f), rr, rr, ink::black * 1.5f, 6); m.disc(m.of(S::Enamel), Vec3(x, .33f + rr + .42f * (float)k, z + .09f), Vec3(0, 0, 1), rr, ink::iron * 2, 6); }
        }
    }
    m.solid(-.5f * ml, .5f * ml, 0, .85f, 0, .50f, Surface::Metal);
    m.slab(S::Moulded, -.55f, .55f, .40f, .48f, 1.05f, 1.35f, ink::red, Whole);
    for (float x : { -.45f, .45f }) m.slab(S::Ironwork, x - .03f, x + .03f, 0, .40f, 1.08f, 1.32f, ink::iron, Standing);
    m.pipe(S::Ironwork, Vec3(.45f, 0, 1.0f), Vec3(.45f, .95f, .95f), .025f, ink::iron * 2, 5); m.pipe(S::Ironwork, Vec3(.45f, 0, 1.4f), Vec3(.45f, .95f, 1.45f), .025f, ink::iron * 2, 5);
    m.pipe(S::Chrome, Vec3(.45f, .98f, .45f), Vec3(.45f, .98f, 1.95f), .014f, ink::chrome, 6);
    for (float z : { .55f, 1.78f }) { m.pipe(m.of(S::Enamel), Vec3(.45f, .98f, z), Vec3(.45f, .98f, z + .07f), .20f, .20f, ink::black * 1.5f, 14); for (float k : { -1.0f, 1.0f }) m.disc(m.of(S::Enamel), Vec3(.45f, .98f, k > 0 ? z + .07f : z), Vec3(0, 0, k), .20f, ink::iron * 1.6f, 14); }
    m.solid(-.55f, .55f, 0, .48f, 1.05f, 1.35f);
    // The desk by the door: towels, gloves on hooks, the fight posters.
    const float d0 = s.z0 + 1.15f, d1 = d0 + 1.8f;
    counter(s.wall(1, d0, d1, 1.0f), g, d1 - d0, .55f, 1.05f, Counter::Boards, ink::oak, ink::walnut);
    till(s.wall(1, d0, d1, 1.0f), .4f, 1.05f, .26f, ink::steel);
    Pen towels = s.wall(1, d0, d1, 1.0f);
    goods(towels, g, Stock::Folded, -.75f, -.05f, 1.05f, .42f, .34f, .3f);
    s.counterAt(s.a * (s.half - 1.0f - .55f - .55f), .5f * (d0 + d1), s.a, 0);
    Pen h = s.wall(1, d0, d1, .03f);
    h.slab(S::Softwood, -.85f, .85f, 1.70f, 1.78f, 0, .03f, ink::pine, OnWall);
    for (int i = 0; i < 5; ++i) {
        const float x = -.68f + .34f * (float)i;
        const Vec3 c = i % 2 ? ink::blue : ink::red;
        for (float k : { -.06f, .06f }) { h.ball(S::Moulded, x + k, 1.42f, .10f, .075f, .10f, .08f, c, 5, 7); h.turnedOn(S::Moulded, x + k, 1.50f, .10f, { { .055f, 0 }, { .06f, .13f } }, ink::cream, 7); }
    }
    Pen far_ = s.wall(-1, s.z0 + 1.6f, cz - r, .03f);
    for (int i = 0; i < 5; ++i) {
        const float x = (cz - r - s.z0 - 1.6f) * (.19f * (float)i - .38f);
        poster(far_, g, x, 1.95f, .70f, 1.0f, ink::black);
        far_.text(far_.of(S::Plaster), i % 2 ? "FIGHT NIGHT" : "TONIGHT", x, 2.34f, .036f, .085f, ink::red, { .2f });
    }
    // Lockers and a round clock at the back.
    Pen b = s.back(s.backLo() + .1f, s.backHi() - .1f, .02f);
    const float bl = s.backHi() - s.backLo() - .2f;
    const int lockers = std::min(8, (int)(bl / .42f));
    for (int i = 0; i < lockers; ++i) {
        const float x = .42f * ((float)i - .5f * (float)(lockers - 1));
        b.slab(S::Metal, x - .20f, x + .20f, 0, 1.9f, 0, .42f, s.look.dado * .5f + Vec3(.10f, .10f, .11f), Standing);
        for (int k = 0; k < 3; ++k) b.face(b.of(S::Enamel), x - .11f, x + .11f, 1.62f + .06f * (float)k, 1.645f + .06f * (float)k, .425f, ink::black);
        b.slab(S::Chrome, x + .11f, x + .14f, .95f, 1.10f, .42f, .44f, ink::chrome, OnWall);
    }
    b.solid(-.21f * (float)lockers, .21f * (float)lockers, 0, 1.9f, 0, .42f, Surface::ThinMetal);
    clock(b, 0, 2.6f, 0, .28f);
    // A bench to tie laces on, along the ring.
    Pen bench = s.wall(-1, cz - r, cz + r - .8f, .03f);
    const float hl = .5f * (2 * r - .8f);
    bench.slab(S::Wood, -hl, hl, .40f, .45f, .05f, .42f, ink::oak, Whole);
    for (float x : { -hl + .2f, hl - .2f }) bench.slab(S::Wood, x - .03f, x + .03f, 0, .40f, .08f, .40f, ink::iron, Standing);
    bench.solid(-hl, hl, 0, .45f, .05f, .42f);
    bench.seat(0, .75f, 0, 1, "Bench");
}

// ================================ the betting shop ===========================
void betting(Shop& s) {
    Dice& g = s.g;
    // Two windows behind bars on the partition side of the counter's wall; screens over them.
    const float c0 = s.z0 + 1.6f, c1 = std::min(c0 + 4.8f, s.z1 - .6f), len = c1 - c0, off = 1.5f;
    Pen c = s.wall(1, c0, c1, off);
    counter(c, g, len, .50f, 1.08f, Counter::Panel, s.look.dado * .7f, ink::walnut);
    c.slab(S::Wood, -.5f * len, .5f * len, 2.10f, 2.55f, .10f, .22f, s.look.dado * .7f, Whole);
    c.text(c.of(S::Plaster), "PLACE BETS HERE", 0, 2.33f, .226f, .20f, ink::white, { .2f });
    const int tills = std::max(2, (int)(len / 1.5f));
    for (int i = 0; i <= tills; ++i) { const float x = clampf(len * ((float)i / (float)tills - .5f), -.5f * len + .03f, .5f * len - .03f); c.slab(S::Varnished, x - .03f, x + .03f, 1.08f, 2.10f, .12f, .20f, ink::walnut, Standing); }
    for (int i = 0; i < tills; ++i) {
        const float x0 = len * ((float)i / (float)tills - .5f), w = len / (float)tills;
        for (int k = 1; k < 9; ++k) c.pipe(S::Bronze, Vec3(x0 + w * (float)k / 9.0f, 1.32f, .16f), Vec3(x0 + w * (float)k / 9.0f, 2.10f, .16f), .007f, ink::brass, 4);
        c.slab(S::Bronze, x0 + .03f, x0 + w - .03f, 1.30f, 1.33f, .13f, .19f, ink::brass, Whole);
        c.slab(S::Plaster, x0 + .5f * w - .11f, x0 + .5f * w + .11f, 1.66f, 1.86f, .19f, .20f, ink::white, OnWall);
        const char no[2] = { (char)('1' + i), 0 };
        c.text(c.of(S::Plaster), no, x0 + .5f * w, 1.76f, .206f, .14f, ink::black, { .2f });
        till(c, x0 + .5f * w, 1.08f, -.22f, ink::black * 2);
    }
    c.solid(-.5f * len, .5f * len, 1.08f, 2.55f, .12f, .20f, Surface::Metal);
    s.counterAt(s.a * (s.half - off - .50f - .55f), .5f * (c0 + c1) - .22f * len, s.a, 0);
    // The board of runners behind them.
    menuBoard(s.wall(1, c0, c1, .03f), g, 0, 2.0f, len - .3f, 1.3f, "RACE 7", ink::black * 1.2f, ink::yellow);
    // Screens in two rows all along the other wall, a shelf to write slips on under them.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - 1.5f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    const int n = std::max(3, (int)(wl / 1.35f));
    for (int i = 0; i < n; ++i) {
        const float x = wl * (((float)i + .5f) / (float)n - .5f);
        screen(w, g, x, 2.30f, .20f, 1.2f, .72f, ink::black);
        if (i % 3 != 1) screen(w, g, x, 1.52f, .14f, 1.2f, .72f, ink::black);
        else menuBoard(w, g, x, 1.88f, 1.1f, .66f, "ODDS", ink::white, ink::black);
    }
    w.slab(S::Varnished, -.5f * wl, .5f * wl, 1.02f, 1.06f, 0, .40f, ink::walnut, Whole);
    w.slab(S::Wood, -.5f * wl, .5f * wl, .60f, 1.02f, 0, .06f, s.look.dado * .6f, Whole);
    w.solid(-.5f * wl, .5f * wl, .9f, 1.06f, 0, .40f);
    for (float x = -.5f * wl + .4f; x < .5f * wl; x += .75f) {
        w.slab(S::Moulded, x - .10f, x + .10f, 1.06f, 1.11f, .08f, .20f, ink::white, Standing);
        w.pipe(S::Moulded, Vec3(x + .15f, 1.065f, .12f), Vec3(x + .20f, 1.07f, .26f), .005f, ink::yellow, 4);
        if (g.chance(.4f)) stool(w, x, .75f, .74f, ink::black * 1.6f);
    }
    // Rows of seats that face the screens, and torn slips under them.
    s.rows(off + .9f, 1.35f, .9f, s.z0 + 3.0f, s.z1 - 1.8f, [&](Pen p, float l) {
        const int m = std::max(2, (int)(l / .62f));
        Pen q = p.in(0, 0, 0, s.a > 0 ? 2 : 0);
        for (int i = 0; i < m; ++i) {
            const float x = .62f * ((float)i - .5f * (float)(m - 1));
            q.slab(S::Plaster, x - .25f, x + .25f, .40f, .46f, -.22f, .22f, s.look.dado, Whole);
            q.sheet(q.of(S::Plaster), Vec3(0, .1f, 1), Vec3(x - .24f, .46f, -.18f), Vec3(x + .24f, .46f, -.18f), Vec3(x + .24f, .90f, -.27f), Vec3(x - .24f, .90f, -.27f), s.look.dado, true);
            q.pipe(S::Ironwork, Vec3(x, 0, 0), Vec3(x, .40f, 0), .025f, ink::iron, 5);
            if (i % 3 == 1) q.seat(x, .55f, 0, 1, "Row seat");
        }
        q.solid(-.31f * (float)m, .31f * (float)m, 0, .46f, -.24f, .22f);
        for (int i = 0; i < 22; ++i) {
            const float x = g.in(-.5f, .5f) * l, z = g.in(-1.1f, 1.1f), a = g.f() * PI, c_ = .05f * std::cos(a), s_ = .05f * std::sin(a);
            q.sheet(q.of(S::Moulded), Vec3(0, 1, 0), Vec3(x - c_ - s_ * .5f, .045f, z - s_ + c_ * .5f), Vec3(x + c_ - s_ * .5f, .045f, z + s_ + c_ * .5f), Vec3(x + c_ + s_ * .5f, .045f, z + s_ - c_ * .5f), Vec3(x - c_ + s_ * .5f, .045f, z - s_ - c_ * .5f), i % 3 ? ink::white : ink::pink);
        }
    });
    // Horses on the far wall, and a machine that sells coffee.
    const float lo = s.backLo(), hi = s.backHi();
    Pen b = s.back(lo, hi, .02f);
    const float mx = (s.a > 0 ? -.5f : .5f) * (hi - lo) + (s.a > 0 ? .5f : -.5f);
    b.slab(S::Enamel, mx - .42f, mx + .42f, 0, 1.9f, 0, .60f, ink::red, Standing);
    b.face(b.glow(), mx - .36f, mx + .12f, .75f, 1.75f, .606f, ink::warm * .8f);
    b.text(b.of(S::Plaster), "COFFEE", mx - .12f, 1.55f, .615f, .10f, ink::walnut, { .2f });
    b.slab(S::Brushed, mx + .18f, mx + .34f, .80f, 1.5f, .60f, .615f, ink::steel, OnWall);
    b.face(b.of(S::Enamel), mx - .25f, mx + .05f, .35f, .60f, .606f, ink::black);
    b.solid(mx - .42f, mx + .42f, 0, 1.9f, 0, .60f, Surface::ThinMetal);
    poster(b, g, mx + (s.a > 0 ? 1.5f : -1.5f), 1.9f, 1.3f, .9f, ink::brass);
}

} // namespace nyshop
} // namespace pm
