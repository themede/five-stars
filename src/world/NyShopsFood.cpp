// NyShopsFood.cpp - where one eats: the deli, the diner, the slice counter, the
// coffee bar and the bakery.
//
// All rooms are laid out the same way round: u, across the room, is + on the
// counter's side; z runs from the window to the back.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {
namespace {

// What lies in a chilled case, by the tray.
void trays(Pen p, Dice& g, float len, float y, float z0, float z1, const Vec3* hues, int n) {
    const int k = std::max(1, (int)(len / .36f));
    for (int i = 0; i < k; ++i) {
        const float x0 = -.5f * len + len * (float)i / (float)k + .015f, x1 = x0 + len / (float)k - .03f;
        const Vec3 c = hues[g.n(n)] * g.in(.85f, 1.15f);
        p.slab(S::Chrome, x0, x1, y, y + .03f, z0, z1, ink::chrome, Front | Top | Left | Right);
        if (g.chance(.5f)) p.ball(S::Plaster, .5f * (x0 + x1), y + .06f, .5f * (z0 + z1), .42f * (x1 - x0), .07f, .40f * (z1 - z0), c, 5, 8);
        else for (int j = 0; j < 3; ++j) p.slab(S::Plaster, x0 + .02f, x1 - .02f, y + .03f, y + .06f + .02f * (float)j, lerpf(z0, z1, .06f + .3f * (float)j), lerpf(z0, z1, .33f + .3f * (float)j), c * (1.0f + .1f * (float)j), Front | Top | Left | Right);
        p.slab(S::Moulded, x0 + .10f, x0 + .19f, y + .03f, y + .11f, z1 - .015f, z1 - .008f, ink::white, Front | Back);
    }
}
// Behind glass with a lit lid, a sloping front, high enough to lean on.
void chilled(Pen p, Dice& g, float len, const Vec3& body, const Vec3* hues, int n) {
    const float h = .5f * len, deep = .85f, high = 1.24f;
    p.slab(S::Metal, -h, h, .08f, .50f, 0, deep, body, Standing);
    p.slab(S::Enamel, -h, h, 0, .08f, .05f, deep - .06f, ink::black, Standing);
    p.slab(S::Chrome, -h, h, high - .06f, high, 0, deep - .25f, ink::chrome, Whole);
    p.slab(p.glow(), -h + .04f, h - .04f, high - .085f, high - .062f, deep - .32f, deep - .28f, ink::cool, Whole);
    for (float x : { -h, h - .025f }) p.slab(S::Chrome, x, x + .025f, .50f, high - .06f, 0, deep - .25f, ink::chrome * .8f, Standing);
    // The slope of the glass is told by its two edges.
    for (float x : { -h + .012f, 0.0f, h - .012f }) p.pipe(S::Chrome, Vec3(x, .50f, deep - .01f), Vec3(x, high - .03f, deep - .25f), .010f, ink::chrome, 4);
    p.floor(S::Enamel, -h, h, .02f, deep - .02f, .505f, ink::white);
    trays(p, g, len - .06f, .51f, .10f, deep - .12f, hues, n);
    p.slab(S::Metal, -h, h, .86f, .872f, .05f, .48f, Vec3(.34f, .42f, .42f), Front | Top);
    trays(p, g, len - .06f, .872f, .08f, .44f, hues, n);
    p.solid(-h, h, 0, high, 0, deep, Surface::Glass);
}
void espresso(Pen p, float x, float y, float z, const Vec3& col) {
    // The machine's back is what the customer sees; the taps look at the barista.
    p.slab(S::Metal, x - .42f, x + .42f, y + .06f, y + .46f, z - .22f, z + .22f, col, Whole);
    p.slab(S::Chrome, x - .44f, x + .44f, y + .46f, y + .49f, z - .24f, z + .24f, ink::chrome, Whole);
    p.slab(S::Chrome, x - .30f, x + .30f, y + .16f, y + .34f, z + .22f, z + .232f, ink::chrome, OnWall);
    for (float k : { -.36f, .36f }) p.pipe(S::Ironwork, Vec3(x + k, y, z), Vec3(x + k, y + .06f, z), .03f, ink::iron, 6);
    for (float k : { -.2f, .2f }) { p.pipe(S::Metal, Vec3(x + k, y + .24f, z - .22f), Vec3(x + k, y + .24f, z - .40f), .022f, ink::black, 5); p.pipe(S::Metal, Vec3(x + k, y + .24f, z - .26f), Vec3(x + k, y + .16f, z - .26f), .035f, ink::chrome, 6); }
    for (int i = 0; i < 6; ++i) cup(p, x - .34f + .135f * (float)i, y + .49f, z + .08f, ink::white);
}
void urn(Pen p, float x, float y, float z) {
    p.turnedOn(S::Chrome, x, y, z, { { .13f, 0 }, { .13f, .05f }, { .11f, .07f }, { .12f, .50f }, { .06f, .58f }, { .02f, .60f }, { .02f, .64f }, { 0, .65f } }, ink::chrome, 9);
    p.pipe(S::Enamel, Vec3(x, y + .12f, z + .11f), Vec3(x, y + .12f, z + .18f), .015f, ink::black, 4);
}
void boards(Pen p, Dice& g, float len, float y, const char* const* titles, int n, const Vec3& board, const Vec3& chalk) {
    const int k = std::max(1, std::min(n, (int)(len / 1.25f)));
    for (int i = 0; i < k; ++i) menuBoard(p, g, len * (((float)i + .5f) / (float)k - .5f), y, len / (float)k - .16f, .72f, titles[i], board, chalk);
}
}

// ================================= the deli ==================================
void deli(Shop& s) {
    Dice& g = s.g;
    const Vec3 meats[] = { { .55f, .20f, .17f }, { .62f, .33f, .28f }, { .66f, .52f, .24f }, { .70f, .64f, .46f }, { .40f, .12f, .08f }, { .30f, .36f, .12f } };
    const float c0 = s.z0 + 1.2f, c1 = std::min(s.z1 - 1.2f, c0 + 6.0f), off = 1.30f;
    // The till nearest the door, under the lottery tickets; then the meat.
    const float t1 = c0 + 1.7f;
    counter(s.wall(1, c0, t1, off), g, t1 - c0, .60f, 1.0f, Counter::Panel, s.look.dado * .8f, ink::stone);
    Pen t = s.wall(1, c0, t1, off);
    till(t, .25f * s.a, 1.0f, .28f, ink::black * 2.0f);
    for (int i = 0; i < 3; ++i) crate(t, g, -.55f * s.a + .02f * (float)i, 1.0f + .10f * (float)i, .42f - .14f * (float)i, .24f, .08f, .09f, i % 2 ? ink::yellow : ink::orange);
    chilled(s.wall(1, t1 + .05f, c1, off - .15f), g, c1 - t1 - .05f, s.look.dado, meats, 6);
    Pen top = s.wall(1, t1 + .05f, c1, off - .15f);
    // A slicer, a stack of rolls and the cat who owns the place.
    const float sx = .30f * (c1 - t1);
    top.slab(S::Chrome, sx - .22f, sx + .22f, 1.24f, 1.32f, .08f, .42f, ink::chrome, Standing);
    top.disc(top.of(S::Brushed), Vec3(sx, 1.48f, .26f), Vec3(0, .3f, 1), .16f, ink::steel, 14);
    top.disc(top.of(S::Brushed), Vec3(sx, 1.48f, .255f), Vec3(0, -.3f, -1), .16f, ink::steel * .7f, 14);
    goods(top, g, Stock::Bread, -.42f * (c1 - t1), -.05f * (c1 - t1), 1.24f, .50f, .34f, .2f);
    const Vec3 fur = g.chance(.5f) ? Vec3(.46f, .25f, .10f) : Vec3(.10f, .10f, .105f);
    const float cx = .12f * (c1 - t1);
    top.ball(S::Plaster, cx, 1.33f, .30f, .20f, .10f, .11f, fur, 5, 8);
    top.ball(S::Plaster, cx + .20f, 1.41f, .32f, .075f, .07f, .07f, fur, 5, 7);
    for (float k : { -.04f, .04f }) nymesh::tri(top.of(S::Plaster), top.f.dir(0, 0, 1), top.at(Vec3(cx + .20f + k - .025f, 1.46f, .33f)), top.at(Vec3(cx + .20f + k + .025f, 1.46f, .33f)), top.at(Vec3(cx + .20f + k, 1.52f, .33f)), fur * 1.2f);
    // Behind him: coffee, cigarettes, what it all costs.
    ShelfLook sh;
    sh.high = 1.95f; sh.deep = .32f; sh.rows = 5; sh.col = ink::white * .9f;
    const float k0 = c0 + .1f, mid = lerpf(c0, c1, .55f);
    shelves(s.wall(1, k0, mid, .03f), g, mid - k0, sh, Stock::Jars, Stock::Pills);
    counter(s.wall(1, mid + .1f, c1, .03f), g, c1 - mid - .1f, .50f, .92f, Counter::Steel, ink::steel, ink::chrome);
    Pen b = s.wall(1, mid + .1f, c1, .03f);
    urn(b, -.32f, .92f, .24f); urn(b, 0, .92f, .24f);
    for (int i = 0; i < 4; ++i) cup(b, .30f + .10f * (float)i, .92f, .30f, i % 2 ? ink::blue : ink::white);
    static const char* const titles[] = { "HEROS", "BREAKFAST", "HOT COFFEE", "SALADS" };
    boards(s.wall(1, c0, c1, .03f), g, c1 - c0, 2.55f, titles, 4, s.look.dado * .5f, ink::white);
    s.counterAt(s.a * (s.half - off - .60f - .55f), c0 + .85f, s.a, 0);

    // The other wall: chips by the door, cold drinks at the back.
    const float b0 = s.z0 + 1.5f, b1 = s.z1 - .3f, split = lerpf(b0, b1, g.in(.38f, .55f));
    sh.high = 2.05f; sh.deep = .42f; sh.header = true; sh.col = ink::white;
    shelves(s.wall(-1, b0, split, .03f), g, split - b0, sh, Stock::Cans, Stock::Packs);
    coolers(s.wall(-1, split + .1f, b1, .03f), g, b1 - split - .1f, s.nth % 2 ? ink::blue : ink::iron);
    ShelfLook isle;
    isle.high = 1.45f; isle.deep = .42f; isle.rows = 3;
    s.rows(off + .75f, .68f, .84f, s.z0 + 2.9f, s.z1 - 1.7f, [&](Pen p, float len) {
        island(p, g, len, isle, Stock::Packs, Stock::Cans);
        for (float e : { -1.0f, 1.0f }) goods(p, g, Stock::Packs, e > 0 ? .1f : -.5f * len, e > 0 ? .5f * len : -.1f, 1.45f, .18f, .3f, .24f);
    });
    // Rolls on the partition, beside the way out to the stock room.
    const float lo = s.a > 0 ? std::max(s.backLo(), s.half - off - 1.0f) : -s.half + .1f, hi = s.a > 0 ? s.half - .1f : std::min(s.backHi(), -s.half + off + 1.0f);
    sh.high = 1.8f; sh.header = false; sh.skin = S::Softwood; sh.col = ink::pine; sh.rows = 4;
    shelves(s.back(lo, hi), g, hi - lo, sh, Stock::Crates, Stock::Bread);
    clock(s.back(lo, hi), 0, 2.35f, 0, .19f);

    // Out in front, inside the lot: fruit on steps under the window.
    const Vec3 fruit[] = { { .70f, .28f, .03f }, { .55f, .05f, .04f }, { .72f, .56f, .06f }, { .25f, .42f, .06f }, { .62f, .12f, .16f }, { .16f, .26f, .05f } };
    for (int side = 0; side < 2; ++side) {
        const float x0 = side ? s.door + .95f : -.5f * s.W + .12f, x1 = side ? .5f * s.W - .12f : s.door - .95f;
        if (x1 - x0 < 1.3f) continue;
        Pen f = s.pen().in(.5f * (x0 + x1), 0, s.zf - .02f, 2);
        const float h = .5f * (x1 - x0);
        f.slab(S::Wood, -h, h, .0f, .34f, 0, .72f, s.look.dado * .6f, Standing);
        for (int r = 0; r < 2; ++r)
            for (float x = -h + .27f; x < h - .2f; x += .54f) crate(f, g, x, .34f + .16f * (float)r, .54f - .34f * (float)r, .25f, .16f, .15f, g.of(fruit));
        f.solid(-h, h, 0, .60f, 0, .72f);
        for (float x = -h + .5f; x < h; x += 1.2f) { f.pipe(S::Wood, Vec3(x, .5f, .36f), Vec3(x, .95f, .36f), .01f, ink::pine, 4); f.slab(S::Plaster, x - .13f, x + .13f, .82f, 1.0f, .355f, .365f, ink::white, Whole); f.text(f.of(S::Plaster), g.chance(.5f) ? "3/$1" : "$2", x, .91f, .37f, .10f, ink::red, { .2f }); }
    }
}

// ================================ the diner ==================================
void diner(Shop& s) {
    Dice& g = s.g;
    const Vec3 seat = s.look.dado, top = g.chance(.5f) ? ink::cream : ink::mint * 1.1f;
    // A long counter with stools, the kitchen's hatch behind it.
    const float c0 = s.z0 + 1.6f, c1 = s.z1 - 1.5f, off = 1.55f, len = c1 - c0;
    Pen c = s.wall(1, c0, c1, off);
    counter(c, g, len, .62f, 1.02f, Counter::Steel, s.look.dado, ink::cream);
    c.slab(S::Chrome, -.5f * len - .05f, .5f * len + .05f, .965f, 1.0f, .655f, .67f, ink::chrome, Whole);
    c.pipe(S::Chrome, Vec3(-.5f * len, .20f, .80f), Vec3(.5f * len, .20f, .80f), .025f, ink::chrome, 6);
    const int n = (int)(len / .72f);
    for (int i = 0; i < n; ++i) {
        const float x = len * (((float)i + .5f) / (float)n - .5f);
        if (std::fabs(x + s.a * .36f * len) < .55f) continue;           // the till is here, and a gap to pay in
        stool(c, x, .98f, .76f, seat);
        if (g.chance(.5f)) cup(c, x + .1f, 1.02f, .45f, ink::white);
        if (g.chance(.35f)) c.turnedOn(S::Moulded, x - .08f, 1.022f, .40f, { { .07f, 0 }, { .125f, .015f }, { .06f, .008f }, { 0, .008f } }, ink::white, 9);
        if (i % 2 == 0) { c.pipe(S::Plaster, Vec3(x + .3f, 1.02f, .30f), Vec3(x + .3f, 1.17f, .30f), .03f, ink::red, 6); c.slab(S::Metal, x + .36f, x + .46f, 1.02f, 1.13f, .24f, .34f, ink::chrome, Standing); }
        if (i % 4 == 3) c.seat(x, 1.35f, 0, -1, "Counter stool");
    }
    // The stools stand too close to walk between: one low rail of solid either side of the till.
    const float gap0 = -s.a * .36f * len - .60f, gap1 = gap0 + 1.20f;
    if (gap0 > -.5f * len + .4f) c.solid(-.5f * len + .2f, gap0, 0, .78f, .84f, 1.12f, Surface::ThinMetal);
    if (gap1 < .5f * len - .4f) c.solid(gap1, .5f * len - .2f, 0, .78f, .84f, 1.12f, Surface::ThinMetal);
    const float tx = -s.a * .36f * len;
    till(c, tx, 1.02f, .30f, ink::wine);
    // The turning case of pies.
    const float px = tx + s.a * .55f;
    for (int i = 0; i < 4; ++i) {
        c.turnedOn(S::Chrome, px, 1.04f + .17f * (float)i, .30f, { { 0, 0 }, { .19f, 0 }, { .19f, .012f }, { 0, .012f } }, ink::chrome, 12);
        if (i < 3) c.turnedOn(S::Plaster, px, 1.055f + .17f * (float)i, .30f, { { .12f, 0 }, { .15f, .05f }, { .13f, .06f }, { 0, .075f } }, i == 1 ? Vec3(.44f, .06f, .05f) : Vec3(.58f, .36f, .12f), 11);
    }
    c.pipe(S::Chrome, Vec3(px, 1.02f, .30f), Vec3(px, 1.62f, .30f), .012f, ink::chrome, 5);
    s.counterAt(s.a * (s.half - off - .62f - .5f), .5f * (c0 + c1) - .36f * len, s.a, 0);

    // The back bar: steel, coffee, the hatch with orders on a wheel, the menu.
    counter(s.wall(1, c0, c1, .03f), g, len, .55f, .92f, Counter::Steel, ink::steel, ink::chrome);
    Pen b = s.wall(1, c0, c1, .03f);
    b.face(b.of(S::Chrome), -.5f * len, .5f * len, .92f, 1.35f, .02f, ink::chrome * .8f);
    b.slab(S::Chrome, -1.1f, 1.1f, 1.35f, 1.40f, 0, .30f, ink::chrome, Whole);
    b.face(b.of(S::Metal), -1.0f, 1.0f, 1.40f, 1.98f, .02f, Vec3(.20f, .13f, .07f));
    b.slab(S::Chrome, -1.1f, 1.1f, 1.98f, 2.06f, 0, .10f, ink::chrome, Whole);
    for (int i = 0; i < 5; ++i) b.face(b.of(S::Moulded), -.8f + .36f * (float)i, -.66f + .36f * (float)i, 1.76f, 1.97f, .11f, ink::white);
    for (int i = 0; i < 3; ++i) urn(b, -.40f * len + .32f * (float)i, .92f, .26f);
    espresso(b, .36f * len, .92f, .28f, ink::chrome);
    for (int i = 0; i < 6; ++i) for (int k = 0; k < 4; ++k) b.turnedOn(S::Moulded, .12f * len + .20f * (float)(i % 3), .92f + .02f * (float)(k + 4 * (i / 3)), .26f, { { .05f, 0 }, { .10f, .018f } }, ink::white, 8);
    static const char* const titles[] = { "EGGS", "BURGERS", "SANDWICHES", "SOUPS", "PIES", "DRINKS" };
    boards(b, g, len, 2.62f, titles, 6, ink::black, ink::cream);
    b.slab(b.glow(), -.5f * len, .5f * len, 2.18f, 2.21f, .05f, .08f, s.nth % 2 ? ink::neonBlue : ink::neonPink, Whole);

    // Booths down the other wall, a second row of them where the house is wide.
    const float b0 = s.z0 + 1.6f, b1 = s.z1 - 1.55f, each = 1.72f;
    const int booths = std::max(1, (int)((b1 - b0) / each));
    for (int i = 0; i < booths; ++i) {
        const float z = b0 + each * ((float)i + .5f) + ((b1 - b0) - each * (float)booths) * .5f;
        Pen w = s.wall(-1, z - .8f, z + .8f, .03f);
        booth(w, g, 1.62f, seat, top);
        if (i % 2 == 0) s.pen().seat(-s.a * (s.half - 1.55f), z, s.a, 0, "Booth");
    }
    s.rows(off + 1.6f, 1.2f, 1.15f, s.z0 + 3.2f, s.z1 - 2.0f, [&](Pen p, float l) {
        const int k = std::max(1, (int)(l / 2.5f));
        for (int i = 0; i < k; ++i) {
            const float x = l * (((float)i + .5f) / (float)k - .5f);
            table(p.in(x, 0, 0), .55f, .40f, .75f, top, false);
            for (int q : { 0, 2 }) chair(p.in(x, 0, q ? .66f : -.66f, q), seat, false);
        }
    });
    // A jukebox by the way to the rest rooms.
    const float jx = s.a > 0 ? s.backLo() + .55f : s.backHi() - .55f;
    Pen j = s.back(jx - .4f, jx + .4f, .02f);
    j.slab(S::Wood, -.38f, .38f, 0, .95f, 0, .50f, ink::wine, Standing);
    j.pipe(j.of(S::Wood), Vec3(0, .95f, 0), Vec3(0, .95f, .50f), .38f, .38f, ink::wine, 16);
    j.disc(j.of(S::Bronze), Vec3(0, .95f, .505f), Vec3(0, 0, 1), .33f, ink::brass, 16);
    j.disc(j.glow(), Vec3(0, .95f, .515f), Vec3(0, 0, 1), .27f, ink::warm, 16);
    for (float x : { -.32f, .27f }) j.slab(j.glow(), x, x + .05f, .10f, .90f, .50f, .52f, ink::neonPink, OnWall);
    j.slab(S::Chrome, -.22f, .22f, .15f, .60f, .50f, .51f, ink::chrome, OnWall);
    j.solid(-.38f, .38f, 0, 1.3f, 0, .5f);
}

// ================================= the slice =================================
void pizza(Shop& s) {
    Dice& g = s.g;
    const float c0 = s.z0 + 1.15f, c1 = s.z1 - 1.0f, len = c1 - c0, off = 1.75f;
    Pen c = s.wall(1, c0, c1, off);
    counter(c, g, len, .70f, 1.02f, Counter::Tiles, s.look.dado, ink::white);
    // Pies under a glass hood, a slice gone from each.
    const int pies = std::max(2, (int)(len / 1.0f) - 1);
    for (int i = 0; i < pies; ++i) {
        const float x = s.a * (len * (.5f - ((float)i + .55f) / (float)(pies + 1)));
        const float r = .23f;
        c.turnedOn(S::Brushed, x, 1.03f, .38f, { { 0, 0 }, { .26f, 0 }, { .26f, .015f }, { 0, .015f } }, ink::steel, 14);
        const int gone = g.n(8), kind = g.n(3);
        for (int k = 0; k < 8; ++k) {
            if (k == gone || (k == (gone + 1) % 8 && kind == 1)) continue;
            const float a = TWO_PI * (float)k / 8.0f + .03f, b = TWO_PI * (float)(k + 1) / 8.0f - .03f;
            const Vec3 m(x, 1.062f, .38f), p(x + r * std::cos(a), 1.062f, .38f + r * std::sin(a)), q(x + r * std::cos(b), 1.062f, .38f + r * std::sin(b));
            nymesh::tri(c.of(S::Plaster), Vec3(0, 1, 0), c.at(m), c.at(p), c.at(q), kind == 2 ? Vec3(.66f, .60f, .42f) : Vec3(.68f, .34f, .08f));
            c.pipe(S::Plaster, p, q, .018f, Vec3(.52f, .28f, .09f), 4);
            if (kind == 1) c.disc(c.of(S::Moulded), (m + p + q) * (1.0f / 3.0f) + Vec3(0, .006f, 0), Vec3(0, 1, 0), .035f, ink::red, 7);
        }
    }
    for (float x : { -.5f * len + .02f, .5f * len - .02f, 0.0f }) c.pipe(S::Chrome, Vec3(x, 1.02f, .66f), Vec3(x, 1.36f, .66f), .010f, ink::chrome, 4);
    c.slab(S::Metal, -.5f * len, .5f * len, 1.355f, 1.37f, .30f, .68f, Vec3(.40f, .46f, .46f), Whole);
    c.slab(c.glow(), -.45f * len, .45f * len, 1.33f, 1.35f, .32f, .35f, ink::warm, Whole);
    const float tx = -s.a * (.5f * len - .35f);
    till(c, tx, 1.02f, .30f, ink::red);
    s.counterAt(s.a * (s.half - off - .70f - .55f), c0 + .6f, s.a, 0);

    // The ovens: two decks of steel with their doors, a peel leaning by them.
    Pen b = s.wall(1, c0 + .3f, c1, .03f);
    const float ow = std::min(1.9f, .5f * len);
    for (int i = 0; i < 2; ++i) {
        const float y = .35f + .68f * (float)i;
        b.slab(S::QuiltSteel, -ow * .5f, ow * .5f, y, y + .66f, 0, .85f, ink::steel, Whole);
        b.slab(S::Ironwork, -ow * .42f, ow * .42f, y + .16f, y + .42f, .85f, .875f, ink::iron, OnWall);
        b.pipe(S::Chrome, Vec3(-ow * .38f, y + .46f, .91f), Vec3(ow * .38f, y + .46f, .91f), .016f, ink::chrome, 5);
        b.face(b.glow(), -ow * .36f, ow * .36f, y + .20f, y + .27f, .879f, Vec3(1.0f, .38f, .08f));
        for (int k = 0; k < 3; ++k) b.disc(b.of(S::Enamel), Vec3(ow * (.30f - .09f * (float)k), y + .56f, .855f), Vec3(0, 0, 1), .028f, ink::black, 7);
    }
    for (float x : { -.45f, .45f }) b.slab(S::Ironwork, ow * x - .04f, ow * x + .04f, 0, .35f, .1f, .75f, ink::iron, Standing);
    b.slab(S::Brushed, -.25f, .25f, 1.71f, s.ceil, .15f, .6f, ink::steel * .8f, Standing);
    b.solid(-ow * .5f, ow * .5f, 0, 1.7f, 0, .87f, Surface::Metal);
    const float px = -s.a * (.5f * ow + .30f);
    b.pipe(S::Softwood, Vec3(px, .05f, .5f), Vec3(px, 1.55f, .06f), .016f, ink::pine, 5);
    b.slab(S::Softwood, px - .17f, px + .17f, 1.5f, 1.9f, .03f, .05f, ink::pine, Whole);
    // Dough and boxes at the far end.
    for (int i = 0; i < 9; ++i) b.slab(S::Moulded, -s.a * .42f * len - .23f, -s.a * .42f * len + .23f, .9f + .045f * (float)i, .94f + .045f * (float)i, .06f, .52f, (i % 3 ? ink::white : ink::cream), Standing);
    b.slab(S::QuiltSteel, -s.a * .42f * len - .3f, -s.a * .42f * len + .3f, 0, .9f, .02f, .58f, ink::steel, Standing);
    static const char* const titles[] = { "SLICES", "WHOLE PIES", "HEROS", "SODA" };
    boards(s.wall(1, c0, c1, .03f), g, len, 2.62f, titles, 4, s.look.dado * .55f, ink::white);

    // To eat at: a shelf along the wall with stools, small tables if there is room.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .4f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    w.slab(S::SignBoard, -.5f * wl, .5f * wl, 1.02f, 1.06f, 0, .36f, ink::cream, Whole);
    for (float x = -.5f * wl + .3f; x < .5f * wl; x += 1.4f) w.slab(S::Ironwork, x - .02f, x + .02f, .72f, 1.02f, 0, .28f, ink::iron, Whole);
    w.solid(-.5f * wl, .5f * wl, .95f, 1.06f, 0, .36f);
    int k = 0;
    for (float x = -.5f * wl + .5f; x < .5f * wl - .3f; x += .80f, ++k) {
        stool(w, x, .56f, .74f, s.look.dado);
        w.turnedOn(S::Metal, x + .32f, 1.06f, .10f, { { .03f, 0 }, { .035f, .07f }, { .02f, .10f }, { 0, .11f } }, k % 2 ? ink::red : ink::chrome, 6);
        if (k % 3 == 0) w.seat(x, .95f, 0, -1, "Stool");
    }
    for (int i = 0; i < 3; ++i) poster(w, g, wl * (.33f * (float)i - .33f), 1.95f, g.in(.55f, .8f), g.in(.6f, .85f), i % 2 ? ink::brass : ink::black);
    s.rows(off + .75f, 1.0f, .8f, s.z0 + 2.6f, s.z1 - 1.8f, [&](Pen p, float l) {
        const int m = std::max(1, (int)(l / 1.7f));
        for (int i = 0; i < m; ++i) {
            const float x = l * (((float)i + .5f) / (float)m - .5f);
            table(p.in(x, 0, 0), .36f, .36f, .75f, ink::red, true);
            for (int q = 0; q < 2; ++q) chair(p.in(x + (q ? .58f : -.58f), 0, 0, q ? 3 : 1), ink::iron * 2.0f, false);
        }
    });
    // The soda case, at the back.
    const float lo = std::max(s.backLo(), s.a > 0 ? s.half - 1.7f : -s.half), hi = std::min(s.backHi(), s.a > 0 ? s.half : -s.half + 1.7f);
    if (hi - lo > .8f) coolers(s.back(lo + .02f, hi - .02f), g, hi - lo - .04f, ink::red);
}

// ================================= the coffee bar ============================
void coffee(Shop& s) {
    Dice& g = s.g;
    const Vec3 wood = s.nth % 2 ? ink::oak : ink::pine;
    const float c0 = s.z0 + 1.5f, c1 = c0 + std::min(4.6f, s.len() - 3.0f), len = c1 - c0, off = 1.35f;
    Pen c = s.wall(1, c0, c1, off);
    counter(c, g, len, .72f, 1.08f, Counter::Boards, wood, s.nth % 2 ? ink::white : ink::slate);
    espresso(c, s.a * -.05f * len, 1.08f, .34f, s.look.dado);
    till(c, -s.a * .38f * len, 1.08f, .30f, ink::black * 2);
    // Cakes under domes.
    for (int i = 0; i < 3; ++i) {
        const float x = s.a * (.20f + .11f * (float)i) * len;
        c.turnedOn(S::Chrome, x, 1.08f, .38f, { { .06f, 0 }, { .02f, .02f }, { .02f, .10f }, { .16f, .115f }, { .16f, .125f }, { 0, .125f } }, ink::chrome, 11);
        c.turnedOn(S::Plaster, x, 1.207f, .38f, { { .12f, 0 }, { .12f, .08f }, { 0, .085f } }, i == 0 ? Vec3(.16f, .08f, .04f) : i == 1 ? Vec3(.70f, .52f, .26f) : Vec3(.62f, .22f, .20f), 12);
        if (i == 1) for (int k = 0; k < 6; ++k) c.ball(S::Moulded, x + .085f * std::cos(1.05f * (float)k), 1.30f, .38f + .085f * std::sin(1.05f * (float)k), .02f, .02f, .02f, ink::red, 3, 5);
    }
    s.counterAt(s.a * (s.half - off - .72f - .55f), c0 + .45f, s.a, 0);
    // Behind: open shelves of cups and jars, the list in chalk.
    ShelfLook sh;
    sh.high = 1.9f; sh.deep = .34f; sh.rows = 4; sh.col = wood; sh.skin = S::Wood; sh.foot = .75f;
    shelves(s.wall(1, c0, c1, .03f), g, len, sh, Stock::Jars, Stock::Jars);
    Pen b = s.wall(1, c0, c1, .03f);
    for (int i = 0; i < (int)(len / .13f) - 1; ++i) cup(b, -.5f * len + .10f + .13f * (float)i, 1.90f, .20f, i % 5 ? ink::white : s.look.dado * 1.3f);
    menuBoard(b, g, 0, 2.62f, std::min(3.6f, len - .3f), .80f, "COFFEE", ink::black * 1.2f, ink::white);
    // Sacks and a roaster further back on the same side.
    const float r0 = c1 + .4f, r1 = s.z1 - .2f;
    if (r1 - r0 > 1.2f) {
        Pen r = s.wall(1, r0, r1, .03f);
        r.pipe(r.of(S::Ironwork), Vec3(-.35f, .95f, .30f), Vec3(-.35f, .95f, .85f), .30f, .30f, ink::iron, 14);
        r.disc(r.of(S::Bronze), Vec3(-.35f, .95f, .852f), Vec3(0, 0, 1), .30f, ink::brass, 14);
        r.disc(r.of(S::Enamel), Vec3(-.35f, .95f, .858f), Vec3(0, 0, 1), .13f, ink::black, 10);
        r.slab(S::Ironwork, -.62f, -.08f, 0, .68f, .25f, .85f, ink::iron, Standing);
        r.turnedOn(S::Bronze, -.35f, 1.22f, .5f, { { .06f, 0 }, { .06f, .10f }, { .20f, .32f }, { .20f, .34f } }, ink::brass, 10);
        r.pipe(S::Brushed, Vec3(-.35f, 1.2f, .32f), Vec3(-.35f, s.ceil, .15f), .06f, ink::steel, 7);
        for (int i = 0; i < 3; ++i) r.ball(S::Plaster, .32f + (i == 2 ? -.02f : .30f * (float)i), i == 2 ? .62f : .26f, .36f, .24f, .26f, .20f, Vec3(.46f, .36f, .22f) * g.in(.85f, 1.1f), 5, 8);
        r.solid(-.65f, .85f, 0, 1.25f, .05f, .86f);
    }
    // A bench the length of the other wall, small tables, a stool at the window.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - 1.5f, wl = w1 - w0;
    Pen w = s.wall(-1, w0, w1, .03f);
    w.slab(S::Wood, -.5f * wl, .5f * wl, .38f, .45f, 0, .50f, wood, Whole);
    w.slab(S::Wood, -.5f * wl, .5f * wl, 0, .38f, 0, .42f, wood * .6f, Standing);
    w.slab(S::Plaster, -.5f * wl, .5f * wl, .55f, .95f, .02f, .10f, s.look.dado, Whole);
    w.solid(-.5f * wl, .5f * wl, 0, .45f, 0, .50f);
    const int n = std::max(1, (int)(wl / 1.45f));
    for (int i = 0; i < n; ++i) {
        const float x = wl * (((float)i + .5f) / (float)n - .5f);
        table(w.in(x, 0, .86f), .30f, .30f, .74f, ink::white, true);
        chair(w.in(x + g.in(-.05f, .05f), 0, 1.42f, 2), ink::walnut, true);
        cup(w, x + .08f, .74f, .84f, ink::white);
        if (i % 2 == 0) w.seat(x + .62f, .95f, 0, 1, "Bench");
        if (i % 2) poster(w, g, x, 1.95f, .55f, .75f, ink::black); else plant(w, g, x, 1.62f, .16f, .45f, ink::white);
        if (i % 2 == 0) w.slab(S::Wood, x - .25f, x + .25f, 1.58f, 1.62f, 0, .30f, wood, Whole);
    }
    s.rows(off + .8f, 1.75f, .75f, s.z0 + 3.0f, s.z1 - 1.8f, [&](Pen p, float l) {
        const int m = std::max(1, (int)(l / 2.0f));
        for (int i = 0; i < m; ++i) {
            const float x = l * (((float)i + .5f) / (float)m - .5f);
            table(p.in(x, 0, 0), .34f, .34f, .74f, wood, true);
            for (int q = 0; q < 2; ++q) chair(p.in(x + (q ? .60f : -.60f), 0, 0, q ? 3 : 1), ink::walnut, true);
        }
    });
    plant(s.pen(), g, -s.a * (s.half - .35f), 0, s.z1 - 1.0f + .55f, 1.3f, ink::slate);
}

// ================================= the bakery ================================
void bakery(Shop& s) {
    Dice& g = s.g;
    const Vec3 cakes[] = { { .70f, .56f, .34f }, { .20f, .09f, .04f }, { .72f, .40f, .42f }, { .56f, .28f, .08f }, { .74f, .70f, .62f }, { .50f, .08f, .07f } };
    const float c0 = s.z0 + 1.2f, c1 = s.z1 - 1.2f, len = c1 - c0, off = 1.35f;
    // Cases of cakes, the till between them.
    const float t0 = c0 + .45f * len, t1 = t0 + 1.1f;
    chilled(s.wall(1, c0, t0 - .03f, off - .1f), g, t0 - .03f - c0, s.look.dado, cakes, 6);
    counter(s.wall(1, t0, t1, off), g, t1 - t0, .70f, 1.0f, Counter::Tiles, s.look.dado, ink::white);
    till(s.wall(1, t0, t1, off), 0, 1.0f, .30f, ink::cream);
    if (c1 - t1 > .7f) chilled(s.wall(1, t1 + .03f, c1, off - .1f), g, c1 - t1 - .03f, s.look.dado, cakes, 6);
    s.counterAt(s.a * (s.half - off - .70f - .55f), .5f * (t0 + t1), s.a, 0);
    // A tiered cake stands on the first case.
    Pen top = s.wall(1, c0, t0, off - .1f);
    for (int i = 0; i < 3; ++i) {
        top.turnedOn(S::Moulded, 0, 1.24f + .12f * (float)i, .30f, { { .19f - .055f * (float)i, 0 }, { .19f - .055f * (float)i, .12f }, { 0, .121f } }, ink::white, 14);
        top.turnedOn(S::Plaster, 0, 1.24f + .12f * (float)i, .30f, { { .196f - .055f * (float)i, 0 }, { .20f - .055f * (float)i, .015f }, { .19f - .055f * (float)i, .03f } }, ink::pink, 14);
    }
    // Loaves on sloping racks behind, baskets of rolls under them.
    Pen b = s.wall(1, c0, c1, .03f);
    const int bays = std::max(2, (int)(len / 1.3f));
    b.slab(S::Wood, -.5f * len, .5f * len, .80f, .86f, 0, .46f, ink::oak, Whole);
    b.slab(S::Wood, -.5f * len, .5f * len, 0, .80f, 0, .42f, ink::oak * .8f, Standing);
    b.solid(-.5f * len, .5f * len, 0, 2.0f, 0, .44f);
    for (int i = 0; i <= bays; ++i) { const float x = clampf(-.5f * len + len * (float)i / (float)bays, -.5f * len + .02f, .5f * len - .02f); b.slab(S::Wood, x - .02f, x + .02f, .86f, 2.2f, 0, .34f, ink::oak, Standing); }
    for (int r = 0; r < 3; ++r) {
        const float y = .98f + .42f * (float)r;
        b.sheet(b.of(S::Softwood), Vec3(0, 1, .4f), Vec3(-.5f * len, y + .10f, .02f), Vec3(.5f * len, y + .10f, .02f), Vec3(.5f * len, y, .36f), Vec3(-.5f * len, y, .36f), ink::pine, true);
        b.slab(S::Wood, -.5f * len, .5f * len, y - .02f, y + .05f, .35f, .37f, ink::oak, Front | Top);
        for (int i = 0; i < bays; ++i) goods(b, g, Stock::Bread, -.5f * len + len * (float)i / (float)bays + .04f, -.5f * len + len * (float)(i + 1) / (float)bays - .04f, y + .05f, .33f, i % 2 ? .24f : .32f, .25f);
    }
    for (int i = 0; i < bays; ++i) {
        const float x = -.5f * len + len * ((float)i + .5f) / (float)bays;
        b.turnedOn(S::Wicker, x, .86f, .24f, { { .17f, 0 }, { .22f, .10f }, { .19f, .10f }, { .16f, .05f }, { 0, .05f } }, ink::pine * .8f, 10);
        for (int k = 0; k < 6; ++k) b.ball(S::Plaster, x + .10f * std::cos(1.05f * (float)k), .96f, .24f + .10f * std::sin(1.05f * (float)k), .06f, .045f, .055f, Vec3(.56f, .32f, .12f) * g.in(.8f, 1.2f), 3, 5);
    }
    menuBoard(b, g, 0, 2.72f, std::min(3.0f, .7f * len), .62f, "FRESH TODAY", s.look.dado * .5f, ink::white);
    // The other wall: a dresser of jars and boxes, two tables, wedding cakes in a tall case.
    ShelfLook sh;
    sh.skin = S::SignBoard; sh.col = ink::white; sh.high = 2.1f; sh.deep = .38f; sh.rows = 5;
    const float d0 = s.z0 + 1.6f, d1 = d0 + std::min(2.6f, .42f * s.len());
    shelves(s.wall(-1, d0, d1, .03f), g, d1 - d0, sh, Stock::Folded, Stock::Jars);
    const float w0 = d1 + .5f, w1 = s.z1 - 1.3f;
    Pen w = s.wall(-1, w0, w1, .03f);
    const int n = std::max(1, (int)((w1 - w0) / 1.8f));
    for (int i = 0; i < n; ++i) {
        const float x = (w1 - w0) * (((float)i + .5f) / (float)n - .5f);
        table(w.in(x, 0, .42f), .36f, .36f, .75f, ink::white, true);
        for (int q = 0; q < 2; ++q) chair(w.in(x + (q ? .62f : -.62f), 0, .42f, q ? 3 : 1), ink::white, true);
        w.turnedOn(S::Plaster, x, .751f, .42f, { { .06f, 0 }, { .10f, .012f }, { 0, .01f } }, s.look.dado, 9);
        w.ball(S::Plaster, x, .79f, .42f, .06f, .035f, .045f, Vec3(.50f, .28f, .10f), 4, 6);
        poster(w, g, x, 1.75f, .6f, .5f, ink::brass);
        if (i == 0) w.seat(x, 1.25f, 0, -1, "Cafe table");
    }
    s.rows(off + 1.0f, 1.0f, .9f, s.z0 + 3.0f, s.z1 - 2.6f, [&](Pen p, float l) {
        // A table of tins and boxes tied with string.
        table(p, .5f * l, .42f, .72f, ink::white, false);
        for (float x = -.5f * l + .3f; x < .5f * l - .2f; x += .46f) {
            const int k = 1 + g.n(3);
            for (int i = 0; i < k; ++i) { p.slab(S::Moulded, x - .17f, x + .17f, .72f + .12f * (float)i, .835f + .12f * (float)i, -.17f, .17f, i % 2 ? ink::white : s.look.dado * 1.1f, Standing); }
            p.slab(S::Moulded, x - .012f, x + .012f, .72f, .725f + .12f * (float)k, -.176f, .176f, ink::red, Standing);
        }
    });
}

} // namespace nyshop
} // namespace pm
