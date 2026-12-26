// NyShopsWares.cpp - hardware, the pawnbroker, the pharmacy, electronics and army
// surplus.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {
namespace {

void pay(Shop& s, float z0, float len, float off, Counter k, const Vec3& col, const Vec3& top, float tillAt = 0.0f) {
    counter(s.wall(1, z0, z0 + len, off), s.g, len, .60f, 1.02f, k, col, top);
    till(s.wall(1, z0, z0 + len, off), tillAt, 1.02f, .28f, ink::black * 2);
    s.counterAt(s.a * (s.half - off - .60f - .55f), z0 + .5f * len, s.a, 0);
}

// Things on hooks: a tool about `size` long hung by its head at (x, y).
void tool(Pen& p, Dice& g, float x, float y, float z, float size) {
    const Vec3 grip = g.chance(.5f) ? ink::red : g.chance(.5f) ? ink::yellow : ink::oak;
    switch (g.n(5)) {
    case 0:                                                    // hammer
        p.slab(S::Wood, x - .014f, x + .014f, y - size, y, z, z + .024f, ink::oak, OnWall);
        p.slab(S::Brushed, x - .07f, x + .06f, y - .02f, y + .03f, z, z + .035f, ink::steel, OnWall);
        break;
    case 1:                                                    // saw
        p.sheet(p.of(S::Chrome), Vec3(0, 0, 1), Vec3(x - .05f, y - .10f, z + .01f), Vec3(x + .05f, y - .10f, z + .01f), Vec3(x + .02f, y - size * 1.2f, z + .01f), Vec3(x - .05f, y - size * 1.2f, z + .01f), ink::chrome);
        p.slab(S::Varnished, x - .055f, x + .055f, y - .12f, y + .02f, z, z + .025f, ink::walnut * 1.3f, OnWall);
        break;
    case 2:                                                    // wrench
        p.slab(S::Chrome, x - .015f, x + .015f, y - size * .85f, y - .03f, z, z + .014f, ink::chrome, OnWall);
        for (float k : { -1.0f, 1.0f }) { p.slab(S::Chrome, x + k * .026f - .012f, x + k * .026f + .012f, y - .05f, y + .03f, z, z + .016f, ink::chrome, OnWall); p.disc(p.of(S::Chrome), Vec3(x, y - size * .85f, z + .015f), Vec3(0, 0, 1), .028f, ink::chrome, 8); }
        break;
    case 3:                                                    // screwdriver
        p.pipe(p.of(S::Plaster), Vec3(x, y - .11f, z + .02f), Vec3(x, y, z + .02f), .018f, .016f, grip, 6);
        p.pipe(S::Chrome, Vec3(x, y - size * .75f, z + .02f), Vec3(x, y - .11f, z + .02f), .006f, ink::chrome, 4);
        break;
    default:                                                   // pliers
        for (float k : { -1.0f, 1.0f }) p.pipe(p.of(S::Plaster), Vec3(x + k * .035f, y - size * .7f, z + .015f), Vec3(x, y - .06f, z + .015f), .012f, .010f, grip, 5);
        p.slab(S::Brushed, x - .02f, x + .02f, y - .07f, y + .02f, z, z + .025f, ink::steel, OnWall);
        break;
    }
}
void television(Pen& p, Dice& g, float x, float y, float z, float w) {
    // The deep kind: a wooden or black box round a bulging screen, knobs at the side.
    const float h = .74f * w;
    const Vec3 body = g.chance(.45f) ? ink::walnut * 1.3f : ink::black * 2;
    p.slab(S::Wood, x - .5f * w, x + .5f * w, y, y + h, z - .40f, z, body, Shelved);
    screen(p, g, x + .08f * w, y + .02f, z + .012f, .80f * w, h - .04f, body * .8f);
    for (int i = 0; i < 2; ++i) p.pipe(p.of(S::Chrome), Vec3(x - .41f * w, y + h * (.72f - .24f * (float)i), z), Vec3(x - .41f * w, y + h * (.72f - .24f * (float)i), z + .03f), .05f * w, .045f * w, ink::chrome, 8);
}
}

// ================================= hardware ==================================
void hardware(Shop& s) {
    Dice& g = s.g;
    const Vec3 wood = ink::oak;
    // The counter, long and scarred, and behind it a hundred little drawers.
    const float c0 = s.z0 + 1.2f, len = 3.0f;
    pay(s, c0, len, 1.05f, Counter::Boards, wood, ink::pine, -s.a * .9f);
    Pen c = s.wall(1, c0, c0 + len, 1.05f);
    // The key machine, blanks on a board beside it, a jar of nails and a scale.
    c.slab(S::Enamel, .20f, .60f, 1.02f, 1.24f, .12f, .42f, ink::red, Standing);
    c.disc(c.of(S::Chrome), Vec3(.32f, 1.30f, .43f), Vec3(0, 0, 1), .09f, ink::chrome, 12);
    c.slab(S::Brushed, .26f, .56f, 1.24f, 1.28f, .20f, .42f, ink::steel, Standing);
    c.turnedOn(S::Enamel, -.25f, 1.02f, .30f, { { .10f, 0 }, { .06f, .04f }, { .06f, .16f }, { .17f, .20f }, { .16f, .20f }, { 0, .18f } }, ink::green * 1.5f, 10);
    Pen b = s.wall(1, c0, c0 + len, .03f);
    b.slab(S::Wood, -.5f * len, .5f * len, 0, 2.05f, 0, .34f, wood * .8f, Standing);
    b.solid(-.5f * len, .5f * len, 0, 2.05f, 0, .34f);
    const int nx = (int)(len / .27f), ny = 9;
    for (int i = 0; i < nx; ++i)
        for (int k = 0; k < ny; ++k) {
            const float x = len * (((float)i + .5f) / (float)nx - .5f), y = .12f + .21f * (float)k;
            b.slab(S::Wood, x - .122f, x + .122f, y, y + .188f, .34f, .355f, wood * g.in(.85f, 1.35f), Front | Top);
            b.slab(S::Bronze, x - .02f, x + .02f, y + .07f, y + .10f, .355f, .375f, ink::brass, Front | Top);
        }
    b.slab(S::SignBoard, -.5f * len, .5f * len, 2.25f, 3.05f, 0, .02f, ink::cream, OnWall);
    for (int i = 0; i < 26; ++i) for (int k = 0; k < 2; ++k) {     // keys
        const float x = len * (((float)i + .5f) / 26.0f - .5f) * .95f, y = 2.90f - .24f * (float)k;
        b.disc(b.of(S::Chrome), Vec3(x, y, .03f), Vec3(0, 0, 1), .025f, (i * 7 + k) % 3 ? ink::brass : ink::chrome, 6);
        b.face(b.of(S::Chrome), x - .007f, x + .007f, y - .09f, y - .02f, .03f, (i * 7 + k) % 3 ? ink::brass : ink::chrome);
    }
    // A pegboard of tools down the rest of that wall, spades and brooms at its foot.
    const float t0 = c0 + len + .7f, t1 = s.z1 - .3f, tl = t1 - t0;
    if (tl > 1.0f) {
        Pen t = s.wall(1, t0, t1, .03f);
        t.slab(S::Softwood, -.5f * tl, .5f * tl, .95f, 2.65f, 0, .02f, ink::pine * .9f, OnWall);
        for (float x = -.5f * tl + .15f; x < .5f * tl - .08f; x += .30f) for (int r = 0; r < 3; ++r) tool(t, g, x, 2.52f - .52f * (float)r, .025f, .32f);
        for (float x = -.5f * tl + .2f; x < .5f * tl - .15f; x += .34f) {
            const int k = g.n(3);
            t.pipe(S::Wood, Vec3(x, .28f, .34f), Vec3(x, 1.35f, .08f), .016f, wood * 1.2f, 5);
            if (k == 0) t.sheet(t.of(S::Brushed), Vec3(0, .2f, 1), Vec3(x - .10f, .08f, .40f), Vec3(x + .10f, .08f, .40f), Vec3(x + .11f, .34f, .33f), Vec3(x - .11f, .34f, .33f), ink::steel, true);
            else if (k == 1) t.slab(S::Moulded, x - .13f, x + .13f, .04f, .28f, .30f, .38f, ink::yellow * .8f, Standing);
            else for (int q = 0; q < 6; ++q) t.pipe(S::Enamel, Vec3(x + .03f * ((float)q - 2.5f), .05f, .42f), Vec3(x, .30f, .34f), .005f, ink::green * 2, 3);
        }
        t.solid(-.5f * tl, .5f * tl, 0, .95f, 0, .40f);
    }
    // Paint on the other wall under a fan of colour cards; bins and packets between.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .3f, split = lerpf(w0, w1, .52f);
    ShelfLook sh;
    sh.high = 2.3f; sh.deep = .42f; sh.rows = 5; sh.header = true; sh.col = ink::steel;
    shelves(s.wall(-1, w0, split, .03f), g, split - w0, sh, Stock::Paint, Stock::Paint);
    shelves(s.wall(-1, split + .06f, w1, .03f), g, w1 - split - .06f, sh, Stock::Crates, Stock::Packs);
    Pen k = s.wall(-1, w0, split, .03f);
    for (int i = 0; i < 24; ++i) { const float h = (float)i / 24.0f * TWO_PI; k.slab(S::Plaster, (split - w0) * ((float)i / 24.0f - .5f) + .02f, (split - w0) * ((float)(i + 1) / 24.0f - .5f) - .01f, 2.40f, 2.80f, 0, .03f, Vec3(.36f + .32f * std::cos(h), .34f + .30f * std::cos(h - 2.1f), .34f + .32f * std::cos(h + 2.1f)), OnWall); }
    sh.high = 1.6f; sh.rows = 4; sh.header = false;
    s.rows(1.65f, .45f, .84f, s.z0 + 2.8f, s.z1 - 1.7f, [&](Pen p, float l) {
        island(p, g, l, sh, Stock::Crates, Stock::Packs);
        for (float x = -.5f * l + .3f; x < .5f * l - .2f; x += .55f) bucket(p, x, 1.6f, 0, .15f, .26f, g.chance(.5f) ? ink::steel : ink::orange);
    });
    // Rope, hose and chain on drums across the back; ladders leaning in the corner.
    Pen r = s.back(s.backLo() + .1f, s.backHi() - .1f, .02f);
    const float rl = s.backHi() - s.backLo() - .2f;
    const Vec3 reel[] = { ink::pine, ink::green * 1.6f, ink::steel, ink::orange, ink::blue, ink::cream };
    const int drums = std::max(2, (int)((rl - .9f) / .5f));
    for (int i = 0; i < drums; ++i) for (int q = 0; q < 2; ++q) {
        const float x = s.a * (.5f * rl - .30f - .5f * (float)i), y = .55f + .62f * (float)q;
        r.pipe(r.of(S::Plaster), Vec3(x - .16f, y, .32f), Vec3(x + .16f, y, .32f), .18f, .18f, reel[(i + 2 * q) % 6], 10);
        for (float e : { -.17f, .17f }) for (float f : { -1.0f, 1.0f }) r.disc(r.of(S::Wood), Vec3(x + e + f * .008f, y, .32f), Vec3(f, 0, 0), .26f, wood * 1.2f, 12);
    }
    const float rm = s.a * (.5f * rl - .30f - .25f * (float)(drums - 1));
    r.solid(rm - .25f * (float)drums, rm + .25f * (float)drums, 0, 1.45f, 0, .60f);
    const float lx = -s.a * (.5f * rl - .30f);
    for (float x : { -.2f, .2f }) r.pipe(S::Brushed, Vec3(lx + x, 0, .55f), Vec3(lx + x, 2.7f, .06f), .022f, ink::steel, 5);
    for (int i = 1; i < 9; ++i) { const float t = (float)i / 9.0f; r.pipe(S::Brushed, Vec3(lx - .2f, 2.7f * t, .55f - .49f * t), Vec3(lx + .2f, 2.7f * t, .55f - .49f * t), .014f, ink::steel, 4); }
}

// ================================ the pawnbroker =============================
void pawn(Shop& s) {
    Dice& g = s.g;
    // He sits behind glass and bars; everything one might want is behind him.
    const float c0 = s.z0 + 1.4f, c1 = std::min(c0 + 5.2f, s.z1 - .5f), len = c1 - c0, off = 1.45f, deep = .60f;
    Pen c = s.wall(1, c0, c1, off);
    counter(c, g, len, deep, 1.05f, Counter::Glass, ink::walnut, ink::walnut * 1.3f);
    // Trays in the case: rings on velvet, watches, coins.
    for (float x = -.5f * len + .22f; x < .5f * len - .1f; x += .40f) {
        for (int r = 0; r < 3; ++r) {
            const float y = r == 0 ? .285f : r == 1 ? .55f : .80f, z0 = .08f, z1 = r == 0 ? .54f : .46f;
            const Vec3 felt = g.chance(.5f) ? Vec3(.20f, .02f, .05f) : Vec3(.03f, .05f, .18f);
            c.slab(S::Plaster, x - .17f, x + .17f, y, y + .03f, z0, z1, felt, Front | Top | Left | Right);
            const bool watches = g.chance(.35f);
            for (int i = 0; i < (watches ? 3 : 8); ++i) {
                const float u = watches ? x - .11f + .11f * (float)i : x - .13f + .087f * (float)(i % 4), v = watches ? .5f * (z0 + z1) : lerpf(z0, z1, i < 4 ? .33f : .72f);
                if (watches) { c.floor(S::Plaster, u - .015f, u + .015f, v - .10f, v + .10f, y + .036f, ink::walnut); c.disc(c.of(S::Bronze), Vec3(u, y + .042f, v), Vec3(0, 1, 0), .028f, ink::brass * 1.3f, 8); }
                else c.turnedOn(S::Chrome, u, y + .03f, v, { { .016f, 0 }, { .020f, .010f }, { .008f, .024f }, { 0, .026f } }, i % 3 ? ink::brass * 1.4f : ink::chrome, 6);
            }
        }
    }
    c.slab(S::Varnished, -.5f * len, .5f * len, 2.05f, 2.25f, .06f, .16f, ink::walnut, Whole);
    const float hatch = -s.a * .24f * len;                      // the one gap in the bars
    for (float x = -.5f * len; x <= .5f * len + .01f; x += .125f) {
        if (std::fabs(x - hatch) < .26f) continue;
        c.pipe(S::Bronze, Vec3(x, 1.05f, .11f), Vec3(x, 2.05f, .11f), .009f, ink::brass, 4);
    }
    for (float x : { hatch - .28f, hatch + .28f }) c.slab(S::Varnished, x - .03f, x + .03f, 1.05f, 2.05f, .06f, .16f, ink::walnut, Standing);
    c.slab(S::Varnished, hatch - .28f, hatch + .28f, 1.52f, 1.58f, .06f, .16f, ink::walnut, Whole);
    c.text(c.of(S::Plaster), "LOANS", hatch, 2.15f, .166f, .13f, ink::yellow, { .2f });
    c.solid(-.5f * len, .5f * len, 1.05f, 2.25f, .07f, .15f, Surface::Metal);
    till(c, hatch + s.a * .8f, 1.05f, -.26f, ink::brass);
    s.counterAt(s.a * (s.half - off - deep - .55f), .5f * (c0 + c1) - .24f * len, s.a, 0);

    // On the wall behind: guitars in a row, horns, clocks that disagree.
    Pen b = s.wall(1, c0, c1, .03f);
    static const Vec3 paint[] = { { .56f, .24f, .05f }, { .40f, .04f, .03f }, { .05f, .05f, .055f }, { .60f, .46f, .24f }, { .08f, .22f, .34f }, { .66f, .62f, .52f } };
    const int n = (int)(len / .48f);
    for (int i = 0; i < n; ++i) guitar(b, len * (((float)i + .5f) / (float)n - .5f), 3.0f, .02f, g.of(paint));
    ShelfLook sh;
    sh.high = 1.75f; sh.deep = .36f; sh.rows = 4; sh.skin = S::Wood; sh.col = ink::oak;
    shelves(b, g, len, sh, Stock::Gadgets, Stock::Gadgets);
    for (int i = 0; i < 4; ++i) {                              // trumpets lying on top
        const float x = len * (.22f * (float)i - .33f);
        b.pipe(b.of(S::Bronze), Vec3(x - .22f, 1.83f, .22f), Vec3(x + .10f, 1.83f, .22f), .012f, .014f, ink::brass * 1.4f, 6);
        b.pipe(b.of(S::Bronze), Vec3(x + .10f, 1.83f, .22f), Vec3(x + .24f, 1.83f, .22f), .014f, .065f, ink::brass * 1.4f, 9);
        for (int k = 0; k < 3; ++k) b.pipe(S::Chrome, Vec3(x - .06f + .045f * (float)k, 1.78f, .22f), Vec3(x - .06f + .045f * (float)k, 1.90f, .22f), .011f, ink::chrome, 5);
    }
    // The other wall: shelves of sets and cameras, a leather jacket or two, clocks.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .4f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    sh.high = 1.25f; sh.rows = 2; sh.deep = .52f;
    shelves(w, g, wl, sh, Stock::Crates, Stock::Gadgets);
    for (float x = -.5f * wl + .35f; x < .5f * wl - .3f; x += .68f) television(w, g, x, 1.25f, .48f, g.in(.44f, .60f));
    for (int i = 0; i < (int)(wl / .62f); ++i) {
        const float x = -.5f * wl + .35f + .62f * (float)i;
        if (i % 3 == 0) shirt(w, x, 2.92f, .12f, .42f, .72f, g.chance(.6f) ? Vec3(.10f, .05f, .03f) : ink::black * 1.6f, true);
        else if (i % 3 == 1) clock(w, x, 2.45f, 0, g.in(.13f, .19f));
        else { w.slab(S::Wood, x - .16f, x + .16f, 2.15f, 2.75f, 0, .12f, ink::walnut * 1.4f, OnWall); w.disc(w.of(S::Plaster), Vec3(x, 2.56f, .124f), Vec3(0, 0, 1), .10f, ink::cream, 11); w.disc(w.of(S::Bronze), Vec3(x, 2.27f, .124f), Vec3(0, 0, 1), .05f, ink::brass, 9); }
    }
    // Down the middle: a drum kit, a bicycle, a glass case.
    s.rows(off + .75f, .62f, 1.0f, s.z0 + 2.8f, s.z1 - 1.7f, [&](Pen p, float l) {
        Pen q = p.in(-.5f * l + .8f, 0, 0);
        bicycle(q, s.look.dado * 1.2f + Vec3(.05f, .02f, .02f));
        q.solid(-.8f, .8f, 0, .9f, -.12f, .12f, Surface::ThinMetal);
        if (l > 3.6f) {
            Pen d = p.in(.5f * l - .75f, 0, 0);
            const Vec3 shell_ = ink::red;
            d.pipe(d.of(S::Metal), Vec3(0, .30f, -.20f), Vec3(0, .30f, .20f), .29f, .29f, shell_, 14);
            for (float k : { -1.0f, 1.0f }) d.disc(d.of(S::Moulded), Vec3(0, .30f, .20f * k), Vec3(0, 0, k), .28f, ink::cream, 14);
            for (float x : { -.18f, .18f }) d.turnedOn(S::Metal, x, .64f, 0, { { .15f, 0 }, { .15f, .20f }, { 0, .20f } }, shell_, 12);
            d.turnedOn(S::Chrome, -.48f, .55f, -.05f, { { .18f, 0 }, { .18f, .14f }, { 0, .14f } }, ink::chrome, 12);
            for (float x : { -.55f, .50f }) { d.pipe(S::Chrome, Vec3(x, 0, .22f), Vec3(x, 1.12f, .22f), .012f, ink::chrome, 5); d.turnedOn(S::Chrome, x, 1.10f, .22f, { { .21f, 0 }, { .04f, .025f }, { 0, .05f } }, ink::brass * 1.4f, 14); d.disc(d.of(S::Chrome), Vec3(x, 1.10f, .22f), Vec3(0, -1, 0), .21f, ink::brass, 14); }
            d.solid(-.6f, .6f, 0, .85f, -.35f, .35f);
        }
    });
    Pen f = s.back(s.backLo() + .05f, s.backHi() - .05f, .02f);
    f.slab(S::SignBoard, -.75f, .75f, 1.5f, 2.3f, 0, .03f, ink::black, OnWall);
    f.text(f.of(S::Plaster), "NO REFUNDS", 0, 2.05f, .036f, .18f, ink::white, { .2f });
    f.text(f.of(S::Plaster), "NO SAD STORIES", 0, 1.74f, .036f, .13f, ink::yellow, { .2f });
    f.slab(S::Enamel, -.45f, .45f, 0, 1.15f, 0, .60f, ink::green * 1.2f, Standing);         // the safe
    f.disc(f.of(S::Chrome), Vec3(.0f, .65f, .606f), Vec3(0, 0, 1), .09f, ink::chrome, 12);
    for (int i = 0; i < 3; ++i) { const float a = 2.09f * (float)i; f.pipe(S::Chrome, Vec3(-.22f, .65f, .64f), Vec3(-.22f + .10f * std::cos(a), .65f + .10f * std::sin(a), .64f), .011f, ink::chrome, 5); }
    f.solid(-.45f, .45f, 0, 1.15f, 0, .60f, Surface::Metal);
}

// ================================= the pharmacy ==============================
void pharmacy(Shop& s) {
    Dice& g = s.g;
    ShelfLook sh;
    sh.high = 2.0f; sh.deep = .36f; sh.rows = 6; sh.header = true; sh.col = ink::white;
    // The dispensary: a raised counter across the back with the pharmacist's shelves behind.
    const float lo = s.backLo(), hi = s.backHi(), w = hi - lo;
    Pen b = s.back(lo + .02f, hi - .02f, .02f);
    sh.high = 2.25f;
    shelves(b, g, w - .04f, sh, Stock::Bottles, Stock::Pills);
    b.slab(S::Plaster, -.5f * w + .02f, .5f * w - .02f, 2.55f, 3.05f, 0, .08f, s.look.dado, OnWall);
    b.text(b.of(S::Plaster), "PRESCRIPTIONS", 0, 2.80f, .086f, std::min(.28f, .85f * w / textWidth("PRESCRIPTIONS", 1.0f)), ink::white, { .17f });
    Pen c = s.back(lo + .02f, hi - .02f, 1.50f);
    counter(c, g, w - .04f, .60f, 1.12f, Counter::Panel, ink::white, s.look.dado);
    till(c, .22f * w, 1.12f, .28f, ink::black * 2);
    c.slab(S::Brushed, -.05f * w - .5f, -.05f * w - .1f, 1.12f, 1.17f, .15f, .45f, ink::steel, Standing);
    for (int i = 0; i < 5; ++i) c.pipe(c.of(S::Plaster), Vec3(-.30f * w + .09f * (float)i, 1.12f, .35f), Vec3(-.30f * w + .09f * (float)i, 1.22f, .35f), .028f, .028f, ink::orange, 7);
    s.counterAt(.5f * (lo + hi), s.z1 - 2.12f - .55f, 0, 1);
    // A lit cross on the wall over it, soap and tonics down the sides.
    for (int i = 0; i < 2; ++i) b.slab(b.glow(), -.44f * w - (i ? .05f : .16f), -.44f * w + (i ? .05f : .16f), 2.80f - (i ? .16f : .05f), 2.80f + (i ? .16f : .05f), .085f, .10f + .004f * (float)i, ink::neonGreen, OnWall);
    const float a0 = s.z0 + 1.3f, a1 = s.z1 - 2.9f, b0 = s.z0 + 1.6f, b1 = s.z1 - .4f;
    sh.high = 2.1f; sh.deep = .40f;
    // A front desk for cosmetics where the counter's wall begins.
    counter(s.wall(1, a0, a0 + 2.2f, .95f), g, 2.2f, .50f, 1.0f, Counter::Glass, ink::white, ink::white);
    Pen k = s.wall(1, a0, a0 + 2.2f, .95f);
    for (float x = -1.0f; x < 1.0f; x += .12f) for (float y : { .285f, .55f, .80f }) if (g.chance(.8f)) k.pipe(k.of(S::Plaster), Vec3(x, y, .28f), Vec3(x, y + g.in(.07f, .14f), .28f), .028f, .022f, g.chance(.5f) ? ink::pink : g.chance(.5f) ? ink::wine : ink::brass, 6);
    k.turnedOn(S::Chrome, .55f, 1.0f, .25f, { { .08f, 0 }, { .015f, .02f }, { .015f, .12f } }, ink::chrome, 8);
    k.disc(k.of(S::Metal), Vec3(.55f, 1.26f, .26f), Vec3(0, 0, 1), .14f, ink::mirror, 14);
    shelves(s.wall(1, a0, a0 + 2.2f, .03f), g, 2.2f, sh, Stock::Packs, Stock::Pills);
    if (a1 - a0 - 3.1f > .8f) shelves(s.wall(1, a0 + 3.1f, a1, .03f), g, a1 - a0 - 3.1f, sh, Stock::Packs, Stock::Pills);
    shelves(s.wall(-1, b0, b1, .03f), g, b1 - b0, sh, Stock::Packs, Stock::Pills);
    static const char* const head[] = { "PAIN", "COLD & FLU", "SKIN", "TEETH", "HAIR", "BABY", "FEET", "EYES" };
    Pen h = s.wall(-1, b0, b1, .03f);
    const int n = std::max(1, (int)((b1 - b0) / 1.8f));
    for (int i = 0; i < n; ++i) h.text(h.of(S::Plaster), head[(i + s.nth) % 8], (b1 - b0) * (((float)i + .5f) / (float)n - .5f), 1.965f, .286f, .13f, ink::white, { .18f });
    sh.high = 1.5f; sh.rows = 4; sh.header = false; sh.deep = .34f;
    s.rows(.45f, .45f, .68f, s.z0 + 2.9f, s.z1 - 3.7f, [&](Pen p, float len) { if (std::fabs(dot(p.f.o - s.f.o, s.f.x) - s.a * (s.half - 1.0f)) > .9f) island(p, g, len, sh, Stock::Pills, Stock::Packs); });
    // Two chairs for whoever waits for a bottle to be filled.
    for (int i = 0; i < 2; ++i) chair(s.pen().in(-s.a * (s.half - .85f), 0, s.z1 - 3.4f - .62f * (float)i, s.a > 0 ? 1 : 3), s.look.dado, false);
}

// ================================ electronics ================================
void electronics(Shop& s) {
    Dice& g = s.g;
    // A wall of sets, all on the same channel or none.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .4f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    const int n = std::max(3, (int)(wl / .82f));
    for (int r = 0; r < 3; ++r) {
        const float y = .30f + .74f * (float)r;
        w.slab(S::Ironwork, -.5f * wl, .5f * wl, y - .04f, y, 0, .52f, ink::iron * 2, Whole);
        for (int i = 0; i < n; ++i) television(w, g, wl * (((float)i + .5f) / (float)n - .5f), y, .46f, g.in(.62f, .76f));
    }
    w.solid(-.5f * wl, .5f * wl, 0, 2.4f, 0, .54f);
    w.slab(S::Plaster, -.5f * wl, .5f * wl, 2.60f, 3.0f, 0, .06f, s.look.dado, OnWall);
    w.text(w.of(S::Plaster), s.nth % 2 ? "ALL SETS REDUCED" : "COLOR - COLOR - COLOR", 0, 2.80f, .066f, .24f, ink::white, { .2f });
    // The counter is glass: watches, cameras, calculators.
    const float c0 = s.z0 + 1.2f, len = std::min(4.4f, s.len() - 2.4f);
    pay(s, c0, len, 1.0f, Counter::Glass, ink::black * 2, ink::slate, s.a * .3f * len);
    Pen c = s.wall(1, c0, c0 + len, 1.0f);
    for (float x = -.5f * len + .16f; x < .5f * len - .1f; x += .24f)
        for (float y : { .285f, .55f, .80f }) {
            if (g.chance(.12f)) continue;
            if (g.chance(.45f)) {                              // a camera
                c.slab(S::Enamel, x - .07f, x + .07f, y, y + .085f, .26f, .32f, ink::black * 2, Standing);
                c.slab(S::Brushed, x - .03f, x + .03f, y + .085f, y + .11f, .27f, .31f, ink::steel, Standing);
                c.pipe(c.of(S::Enamel), Vec3(x, y + .042f, .32f), Vec3(x, y + .042f, .38f), .033f, .036f, ink::black * 2, 9);
                c.disc(c.of(S::Metal), Vec3(x, y + .042f, .381f), Vec3(0, 0, 1), .028f, ink::pane * 2, 9);
            } else {
                c.slab(S::Plaster, x - .045f, x + .045f, y, y + .015f, .22f, .36f, ink::steel, Standing);
                c.floor(S::Metal, x - .035f, x + .035f, .235f, .265f, y + .019f, Vec3(.22f, .30f, .18f));
                for (int k = 0; k < 6; ++k) c.floor(S::Plaster, x - .032f + .024f * (float)(k % 3), x - .016f + .024f * (float)(k % 3), .28f + .03f * (float)(k / 3), .30f + .03f * (float)(k / 3), y + .019f, k == 5 ? ink::red : ink::black * 2);
            }
        }
    // Behind it and down that wall: radios, amplifiers, speakers.
    ShelfLook sh;
    sh.high = 2.4f; sh.deep = .40f; sh.rows = 6; sh.col = ink::iron * 2.2f;
    shelves(s.wall(1, c0, c0 + len, .03f), g, len, sh, Stock::Gadgets, Stock::Gadgets);
    const float a0 = c0 + len + .8f, a1 = s.z1 - .3f, al = a1 - a0;
    if (al > .9f) {
        Pen p = s.wall(1, a0, a1, .03f);
        const int k = std::max(1, (int)(al / .62f));
        for (int i = 0; i < k; ++i) for (int r = 0; r < 2; ++r) {
            const float x = al * (((float)i + .5f) / (float)k - .5f), y = 1.12f * (float)r, hh = r ? .85f : 1.10f;
            p.slab(S::Wood, x - .25f, x + .25f, y, y + hh, 0, .40f, i % 2 ? ink::walnut * 1.3f : ink::black * 1.8f, Standing);
            for (int q = 0; q < 3; ++q) p.disc(p.of(S::Moulded), Vec3(x, y + hh * (.27f + .26f * (float)q), .405f), Vec3(0, 0, 1), q == 0 ? .18f : q == 1 ? .11f : .05f, q == 2 ? ink::steel : ink::black, 13);
            p.disc(p.of(S::Plaster), Vec3(x, y + hh * .27f, .410f), Vec3(0, 0, 1), .07f, ink::iron * 2, 10);
        }
        p.solid(-.5f * al, .5f * al, 0, 2.0f, 0, .40f);
    }
    // Stands down the middle: a boom box or two on each, price stars over them.
    s.rows(1.65f, .60f, .95f, s.z0 + 2.8f, s.z1 - 1.7f, [&](Pen p, float l) {
        p.slab(S::Metal, -.5f * l, .5f * l, 0, .82f, -.42f, .42f, s.look.wall * .5f, Standing);
        p.slab(S::Enamel, -.5f * l - .03f, .5f * l + .03f, .82f, .86f, -.45f, .45f, ink::white, Whole);
        p.solid(-.5f * l, .5f * l, 0, .86f, -.44f, .44f);
        for (float x = -.5f * l + .38f; x < .5f * l - .3f; x += .78f)
            for (int side = 0; side < 2; ++side) {
                Pen q = p.in(x, .86f, 0, side ? 2 : 0);
                const Vec3 body = g.chance(.5f) ? ink::steel : g.chance(.5f) ? ink::red : ink::black * 2;
                q.slab(S::Metal, -.32f, .32f, 0, .30f, .10f, .30f, body, Standing);
                for (float k : { -.21f, .21f }) { q.disc(q.of(S::Plaster), Vec3(k, .14f, .304f), Vec3(0, 0, 1), .095f, ink::black, 12); q.disc(q.of(S::Metal), Vec3(k, .14f, .309f), Vec3(0, 0, 1), .035f, ink::chrome, 8); }
                q.slab(S::Metal, -.09f, .09f, .05f, .15f, .30f, .312f, ink::black, OnWall); q.face(q.of(S::Plaster), -.09f, .09f, .20f, .25f, .304f, ink::cream);
                for (float k : { -.28f, .28f }) q.pipe(S::Chrome, Vec3(k, .30f, .2f), Vec3(k, .40f, .2f), .010f, ink::chrome, 4);
                q.pipe(S::Chrome, Vec3(-.28f, .40f, .2f), Vec3(.28f, .40f, .2f), .012f, ink::chrome, 5);
                if (side == 0 && g.chance(.6f)) { q.pipe(S::Metal, Vec3(.0f, 0, 0), Vec3(0, .62f, 0), .006f, ink::steel, 3); q.disc(q.of(S::Plaster), Vec3(0, .68f, .01f), Vec3(0, 0, 1), .13f, ink::yellow, 9); q.disc(q.of(S::Plaster), Vec3(0, .68f, -.01f), Vec3(0, 0, -1), .13f, ink::yellow, 9); q.text(q.of(S::Plaster), g.chance(.5f) ? "SALE" : "$79", 0, .68f, .016f, .08f, ink::red, { .22f }); }
            }
    });
    // The biggest set of all at the back, and a satellite dish nobody has bought.
    Pen b = s.back(s.backLo(), s.backHi(), .02f);
    b.slab(S::Varnished, -.95f, .95f, 0, .62f, .02f, .62f, ink::walnut * 1.2f, Standing);
    b.solid(-.95f, .95f, 0, .62f, 0, .62f);
    screen(b, g, 0, .70f, .46f, 1.75f, 1.05f, ink::black * 1.6f);
    if (s.backHi() - s.backLo() > 3.2f) { b.turnedOn(S::Enamel, 0, 2.35f, .35f, { { 0, 0 }, { .22f, .04f }, { .40f, .14f }, { .46f, .22f }, { .44f, .22f }, { .20f, .07f }, { 0, .03f } }, ink::white, 14); }
}

// =============================== army surplus ================================
void surplus(Shop& s) {
    Dice& g = s.g;
    const Vec3 olive(.105f, .125f, .05f), sand(.42f, .34f, .20f), steelBox(.09f, .11f, .06f);
    const Vec3 cloth[] = { olive, olive * 1.4f, sand, Vec3(.07f, .08f, .11f), Vec3(.20f, .19f, .13f) };
    // The counter stands on ammunition crates; rifles are for looking at, on the wall behind.
    const float c0 = s.z0 + 1.2f, len = 3.0f;
    pay(s, c0, len, 1.05f, Counter::Boards, olive * 1.4f, ink::walnut, s.a * 1.0f);
    Pen c = s.wall(1, c0, c0 + len, 1.05f);
    for (int i = 0; i < 4; ++i) {                              // steel cans with a handle
        const float x = -1.2f + .30f * (float)(i % 3), y = 1.02f + (i == 3 ? .19f : 0.0f);
        c.slab(S::Metal, x - .13f, x + .13f, y, y + .18f, .14f, .30f, steelBox * g.in(.9f, 1.4f), Standing);
        c.pipe(S::Ironwork, Vec3(x - .07f, y + .20f, .22f), Vec3(x + .07f, y + .20f, .22f), .008f, ink::iron, 4);
        c.face(c.of(S::Moulded), x - .08f, x + .06f, y + .08f, y + .11f, .304f, ink::yellow);
    }
    for (int i = 0; i < 6; ++i) c.pipe(c.of(S::Bronze), Vec3(-.15f + .035f * (float)i, 1.02f, .42f), Vec3(-.15f + .035f * (float)i, 1.09f, .42f), .010f, .007f, ink::brass * 1.4f, 6);
    Pen b = s.wall(1, c0, c0 + len, .03f);
    ShelfLook sh;
    sh.high = 1.4f; sh.deep = .40f; sh.rows = 3; sh.col = steelBox * 2; sh.foot = .08f;
    shelves(b, g, len, sh, Stock::Crates, Stock::Crates);
    b.slab(S::Varnished, -.5f * len, .5f * len, 1.55f, 2.95f, 0, .03f, ink::walnut, OnWall);
    for (int i = 0; i < 4; ++i) {                              // old service rifles, bolts out
        const float y = 1.74f + .32f * (float)i, k = i % 2 ? 1.0f : -1.0f;
        b.slab(S::Wood, -.62f * k - .20f, -.62f * k + .20f, y - .055f, y + .035f, .05f, .09f, ink::oak * 1.1f, Whole);
        b.slab(S::Wood, std::min(-.42f * k, .35f * k), std::max(-.42f * k, .35f * k), y - .01f, y + .035f, .05f, .09f, ink::oak * 1.1f, Whole);
        b.pipe(S::Ironwork, Vec3(-.42f * k, y + .045f, .07f), Vec3(.82f * k, y + .045f, .07f), .013f, ink::iron * 2, 6);
        for (float x : { -.5f, .4f }) b.pipe(S::Bronze, Vec3(x, y - .02f, .03f), Vec3(x, y - .02f, .12f), .010f, ink::brass, 4);
    }
    // Coats by the yard down one wall, boots under them.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .4f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    w.pipe(S::Ironwork, Vec3(-.5f * wl, 1.95f, .30f), Vec3(.5f * wl, 1.95f, .30f), .018f, ink::iron * 2, 6);
    for (float x = -.5f * wl + .12f; x < .5f * wl - .08f; x += .235f) {
        const Vec3 k = g.of(cloth) * g.in(.8f, 1.25f);
        const float drop = g.in(.85f, 1.12f);
        Pen q = w.in(x, 0, .30f, 1);                          // hangs edge on
        shirt(q, 0, 1.88f, 0, .40f, drop, k, true);
    }
    goods(w, g, Stock::Shoes, -.5f * wl, .5f * wl, .16f, .46f, .3f, .42f);
    w.slab(S::Softwood, -.5f * wl, .5f * wl, .10f, .16f, .06f, .50f, ink::pine * .7f, Whole);
    w.solid(-.5f * wl, .5f * wl, 0, 1.9f, 0, .54f);
    w.slab(S::Softwood, -.5f * wl, .5f * wl, 2.15f, 2.19f, 0, .42f, ink::pine * .7f, Whole);
    for (float x = -.5f * wl + .25f; x < .5f * wl - .2f; x += .42f) {   // packs and helmets over them
        if (g.chance(.45f)) { w.turnedOn(S::Metal, x, 2.19f, .22f, { { .17f, 0 }, { .15f, .08f }, { .09f, .15f }, { 0, .17f } }, olive * 1.3f, 11); continue; }
        w.slab(S::Plaster, x - .17f, x + .17f, 2.19f, 2.62f, .05f, .34f, g.of(cloth), Standing);
        w.slab(S::Plaster, x - .18f, x + .18f, 2.46f, 2.64f, .04f, .37f, g.of(cloth) * 1.2f, Standing);
        w.slab(S::Bronze, x - .02f, x + .02f, 2.38f, 2.50f, .37f, .38f, ink::brass, OnWall);
    }
    // Tables and crates down the middle, a net slung over them.
    s.rows(1.65f, .60f, 1.0f, s.z0 + 2.8f, s.z1 - 1.8f, [&](Pen p, float l) {
        const int n = std::max(1, (int)(l / 1.7f));
        for (int i = 0; i < n; ++i) {
            Pen q = p.in(l * (((float)i + .5f) / (float)n - .5f), 0, 0);
            const float h = .5f * l / (float)n - .12f;
            q.slab(S::Wood, -h, h, .04f, .62f, -.44f, .44f, olive * 1.5f, Whole);
            for (float x : { -h + .08f, h - .12f }) q.slab(S::Wood, x, x + .05f, .04f, .64f, -.46f, .46f, olive, Whole);
            q.text(q.of(S::Plaster), i % 2 ? "BLANKETS" : "LOT 47", 0, .36f, .446f, .11f, ink::yellow, { .14f });
            goods(q, g, i % 2 ? Stock::Folded : Stock::Hats, -h + .02f, h - .02f, .625f, .40f, .38f, .34f);
            Pen k = q.in(0, 0, 0, 2);
            k.text(k.of(S::Plaster), "FIELD GEAR", 0, .36f, .446f, .11f, ink::yellow, { .14f });
            goods(k, g, Stock::Folded, -h + .02f, h - .02f, .625f, .40f, .38f, .34f);
        }
        p.solid(-.5f * l, .5f * l, 0, .64f, -.46f, .46f);
        const int nx = std::max(4, (int)(l / .5f));
        auto sag = [&](float x, float z) { return s.ceil - .25f - .35f * (1.0f - sq(2 * x / l)) * (1.0f - .5f * sq(z / 1.1f)); };
        for (int i = 0; i <= nx; ++i) for (int k = 0; k < 4; ++k) {
            const float x = l * ((float)i / (float)nx - .5f), z = -1.1f + .55f * (float)k;
            p.pipe(S::Plaster, Vec3(x, sag(x, z), z), Vec3(x, sag(x, z + .55f), z + .55f), .008f, olive, 3);
            if (i < nx) { const float x2 = l * ((float)(i + 1) / (float)nx - .5f); p.pipe(S::Plaster, Vec3(x, sag(x, z), z), Vec3(x2, sag(x2, z), z), .008f, olive, 3); if (g.chance(.55f)) p.sheet(p.of(S::Plaster), Vec3(0, -1, 0), Vec3(x, sag(x, z) - .01f, z), Vec3(x2, sag(x2, z) - .01f, z), Vec3(x2, sag(x2, z + .4f) - .01f, z + .4f), Vec3(x, sag(x, z + .4f) - .01f, z + .4f), g.of(cloth) * 1.3f, true); }
        }
    });
    // Beyond the counter a wall of shelves; a dummy in full kit by the partition; a flag of no country.
    const float a0 = c0 + len + .8f, a1 = s.z1 - .3f;
    sh.high = 2.2f; sh.rows = 5;
    if (a1 - a0 > .8f) shelves(s.wall(1, a0, a1, .03f), g, a1 - a0, sh, Stock::Crates, Stock::Folded);
    Pen f = s.back(s.backLo(), s.backHi(), .02f);
    mannequin(f.in(0, 0, .45f), g, 0, 0, 0, olive * 1.3f, olive, false);
    f.turnedOn(S::Metal, 0, 1.70f, .45f, { { .15f, 0 }, { .13f, .08f }, { .08f, .14f }, { 0, .16f } }, olive * 1.2f, 11);
    f.solid(-.3f, .3f, 0, 1.85f, .20f, .70f, Surface::Default);
    f.face(f.of(S::Plaster), -1.1f, 1.1f, 2.05f, 3.0f, .02f, s.look.dado * 1.2f + Vec3(.04f, .04f, .02f));
    f.face(f.of(S::Moulded), -1.1f, 1.1f, 2.40f, 2.65f, .026f, ink::cream);
    f.disc(f.of(S::Moulded), Vec3(0, 2.525f, .032f), Vec3(0, 0, 1), .30f, ink::red, 16);
}

} // namespace nyshop
} // namespace pm
