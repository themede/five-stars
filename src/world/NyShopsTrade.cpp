// NyShopsTrade.cpp - books, records, clothes, shoes and flowers.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {
namespace {

// A desk to pay at, off the counter's wall by `off`.
void desk(Shop& s, float z0, float len, float off, Counter k, const Vec3& col, const Vec3& top, const Vec3& tillCol) {
    counter(s.wall(1, z0, z0 + len, off), s.g, len, .60f, 1.02f, k, col, top);
    till(s.wall(1, z0, z0 + len, off), 0, 1.02f, .28f, tillCol);
    s.counterAt(s.a * (s.half - off - .60f - .55f), z0 + .5f * len, s.a, 0);
}
// Clothes on a rail between two feet: `len` along x.
void rail(Pen p, Dice& g, float len, float high, const Vec3* hues, int n, bool coats, bool wall) {
    const float h = .5f * len;
    p.pipe(S::Chrome, Vec3(-h, high, 0), Vec3(h, high, 0), .016f, ink::chrome, 6);
    if (!wall) for (float x : { -h, h }) {
        p.pipe(S::Chrome, Vec3(x, .05f, 0), Vec3(x, high, 0), .016f, ink::chrome, 6);
        p.pipe(S::Chrome, Vec3(x, .05f, -.24f), Vec3(x, .05f, .24f), .016f, ink::chrome, 5);
    }
    // Shoulder to shoulder, seen edge on; the end ones turn to face one.
    float x = -h + .06f;
    Vec3 c = hues[0];
    int run = 0;
    while (x < h - .04f) {
        if (run-- <= 0) { run = 2 + g.n(5); c = hues[g.n(n)] * g.in(.8f, 1.2f); }
        const float drop = coats ? g.in(.95f, 1.1f) : g.in(.66f, .78f), t = coats ? .055f : .036f, w = .23f;
        const float y = high - .09f;
        const Vec3 col = c * g.in(.85f, 1.1f);
        SimpleMeshData& m = p.of(S::Plaster);
        p.sheet(m, Vec3(0, 0, 1), Vec3(x - .4f * t, y - .05f, w), Vec3(x + .4f * t, y - .05f, w), Vec3(x + .5f * t, y - drop, w * .95f), Vec3(x - .5f * t, y - drop, w * .95f), col);
        p.sheet(m, Vec3(0, 0, -1), Vec3(x - .4f * t, y - .05f, -w), Vec3(x + .4f * t, y - .05f, -w), Vec3(x + .5f * t, y - drop, -w * .95f), Vec3(x - .5f * t, y - drop, -w * .95f), col);
        for (float k : { -1.0f, 1.0f }) p.sheet(m, Vec3(0, 1, k * .3f), Vec3(x - .4f * t, y, 0), Vec3(x + .4f * t, y, 0), Vec3(x + .4f * t, y - .05f, k * w), Vec3(x - .4f * t, y - .05f, k * w), col * 1.1f);
        for (float k : { -1.0f, 1.0f }) p.sheet(m, Vec3(k, 0, 0), Vec3(x + k * .45f * t, y, 0), Vec3(x + k * .45f * t, y - .05f, w), Vec3(x + k * .5f * t, y - drop, w * .95f), Vec3(x + k * .5f * t, y - drop, -w * .95f), col * .9f);
        x += t + g.in(.004f, .02f);
    }
}
// A record's sleeve: a ground, a shape, a line of type.
void sleeve(Pen p, Dice& g, float x, float y, float z, float size) {
    static const Vec3 hues[] = { { .62f, .10f, .05f }, { .05f, .10f, .22f }, { .72f, .52f, .10f }, { .66f, .62f, .54f }, { .06f, .06f, .07f }, { .12f, .34f, .36f }, { .52f, .20f, .36f } };
    const float a = .5f * size;
    const Vec3 back = g.of(hues), mark = g.of(hues) * 1.1f + Vec3(.03f, .03f, .03f);
    p.slab(S::Plaster, x - a, x + a, y - a, y + a, z, z + .01f, back, OnWall);
    if (g.chance(.5f)) p.disc(p.of(S::Plaster), Vec3(x, y + .1f * a, z + .014f), Vec3(0, 0, 1), .55f * a, mark, 11);
    else for (int i = 0; i < 3; ++i) p.face(p.of(S::Plaster), x - .8f * a + .55f * a * (float)i, x - .45f * a + .55f * a * (float)i, y - .5f * a, y + a * g.in(.1f, .8f), z + .014f, mark);
    p.face(p.of(S::Paper), x - .8f * a, x + .3f * a, y - .85f * a, y - .70f * a, z + .014f, ink::paper);
}
}

// ================================= the bookshop ==============================
void books(Shop& s) {
    Dice& g = s.g;
    const Vec3 wood = s.nth % 2 ? ink::walnut * 1.3f : ink::oak;
    ShelfLook sh;
    sh.skin = S::Wood; sh.col = wood; sh.high = 2.55f; sh.deep = .30f; sh.rows = 6; sh.foot = .14f; sh.header = true;
    // The desk by the door, buried; shelves to the ceiling on both walls.
    const float d0 = s.z0 + 1.2f, dl = 1.7f;
    desk(s, d0, dl, .95f, Counter::Panel, wood, wood * 1.3f, ink::brass);
    Pen d = s.wall(1, d0, d0 + dl, .95f);
    for (int i = 0; i < 3; ++i) { float y = 1.02f; for (int k = 0; k < 3 + g.n(5); ++k) { const float t = g.in(.03f, .055f), x = -.62f + .24f * (float)i + (i ? .55f : 0.0f), q = g.in(-.02f, .02f); d.slab(S::Plaster, x - .09f + q, x + .09f + q, y, y + t, .14f, .40f, Vec3(g.in(.05f, .5f), g.in(.05f, .25f), g.in(.03f, .25f)), Standing); y += t; } }
    const float a0 = d0 + dl + .9f, a1 = s.z1 - .3f, b0 = s.z0 + 1.6f;
    shelves(s.wall(1, a0, a1, .03f), g, a1 - a0, sh, Stock::Books, Stock::Books);
    shelves(s.wall(1, d0, d0 + dl, .03f), g, dl, sh, Stock::Folded, Stock::Books);
    shelves(s.wall(-1, b0, a1, .03f), g, a1 - b0, sh, Stock::Books, Stock::Books);
    // What each case is about, on a card at the top.
    static const char* const about[] = { "CRIME", "CITY", "POETRY", "HISTORY", "COOKERY", "TRAVEL", "PLAYS", "SCIENCE" };
    for (float side : { 1.0f, -1.0f }) {
        const float z = side > 0 ? a0 : b0;
        Pen w = s.wall(side, z, a1, .03f);
        const int n = std::max(1, (int)((a1 - z) / 1.7f));
        for (int i = 0; i < n; ++i) w.text(w.of(S::Plaster), about[(i + (side > 0 ? 0 : 4) + s.nth) % 8], (a1 - z) * (((float)i + .5f) / (float)n - .5f), 2.41f, .215f, .12f, ink::cream, { .17f });
    }
    // The ladder on its rail.
    const float lz = lerpf(a0, a1, .35f);
    Pen l = s.wall(1, lz - .3f, lz + .3f, .03f);
    for (float x : { -.22f, .22f }) l.pipe(S::Wood, Vec3(x, 0, .78f), Vec3(x, 2.5f, .32f), .022f, wood * 1.5f, 5);
    for (int i = 1; i < 8; ++i) { const float t = (float)i / 8.0f; l.pipe(S::Wood, Vec3(-.22f, 2.5f * t, .78f - .46f * t), Vec3(.22f, 2.5f * t, .78f - .46f * t), .016f, wood * 1.5f, 4); }
    // Tables of new books near the door, low cases further in.
    sh.high = 1.35f; sh.rows = 3; sh.header = false; sh.deep = .28f;
    const float mid = lerpf(s.z0 + 2.7f, s.z1, .42f);
    s.rows(1.75f, .45f, 1.1f, s.z0 + 2.7f, mid, [&](Pen p, float len) {
        table(p, .5f * len, .52f, .74f, wood * 1.2f, false);
        for (float x = -.5f * len + .22f; x < .5f * len - .1f; x += .30f)
            for (float z : { -.30f, .02f, .33f }) {
                const int n = 1 + g.n(6);
                const Vec3 c(g.in(.05f, .62f), g.in(.05f, .5f), g.in(.04f, .5f));
                p.slab(S::Plaster, x - .075f, x + .075f, .74f, .74f + .032f * (float)n, z - .11f, z + .11f, c, Standing);
                p.floor(S::Paper, x - .05f, x + .05f, z - .07f, z - .03f, .745f + .032f * (float)n, ink::paper);
            }
        p.slab(S::Moulded, -.16f, .16f, .95f, 1.16f, -.01f, .01f, ink::cream, Whole);
    });
    s.rows(.45f, .45f, .56f, mid + 1.3f, s.z1 - 1.8f, [&](Pen p, float len) { island(p, g, len, sh, Stock::Books, Stock::Books); });
    // An armchair, a lamp and a cat's worth of rug at the end.
    Pen c = s.pen().in(.5f * (s.backLo() + s.backHi()), 0, s.z1 - .62f, 2);
    const Vec3 cloth = s.look.dado * 1.3f + Vec3(.04f, .02f, .02f);
    c.slab(S::Plaster, -.42f, .42f, .10f, .42f, -.38f, .40f, cloth, Whole);
    c.slab(S::Plaster, -.42f, .42f, .42f, 1.02f, -.40f, -.20f, cloth, Whole);
    for (float k : { -1.0f, 1.0f }) c.slab(S::Plaster, k * .40f - .08f, k * .40f + .08f, .10f, .62f, -.34f, .40f, cloth * .85f, Whole);
    c.solid(-.48f, .48f, 0, .60f, -.40f, .40f);
    c.pipe(S::Bronze, Vec3(.68f, .03f, -.1f), Vec3(.68f, 1.5f, -.1f), .014f, ink::brass, 5);
    c.turnedOn(S::Moulded, .68f, 1.42f, -.1f, { { .20f, 0 }, { .12f, .24f } }, ink::cream, 10);
    c.seat(0, .75f, 0, 1, "Armchair");
}

// ================================ the record shop ============================
void records(Shop& s) {
    Dice& g = s.g;
    const Vec3 wood = s.nth % 2 ? ink::pine : ink::walnut * 1.2f;
    // Bins of sleeves one flips through, leaning back, at the height of a hand.
    auto bins = [&](Pen p, float len, float deep) {
        const int n = std::max(1, (int)(len / .36f));
        const float w = len / (float)n;
        p.slab(S::Wood, -.5f * len, .5f * len, .34f, .84f, 0, deep, wood, Standing | Under);
        for (float x : { -.5f * len + .05f, .5f * len - .05f }) p.slab(S::Wood, x - .04f, x + .04f, 0, .34f, .05f, deep - .05f, wood * .6f, Standing);
        p.floor(S::Plaster, -.5f * len + .02f, .5f * len - .02f, .02f, deep - .02f, .845f, ink::black);
        for (int i = 0; i < n; ++i) {
            const float x = -.5f * len + w * ((float)i + .5f), h = .15f;
            for (int k = 0; k < 5; ++k) {
                const float z = deep * (.16f + .17f * (float)k), lean = .05f;
                const Vec3 c(g.in(.05f, .65f), g.in(.05f, .5f), g.in(.04f, .5f));
                p.sheet(p.of(S::Plaster), Vec3(0, .3f, 1), Vec3(x - h, .84f, z), Vec3(x + h, .84f, z), Vec3(x + h, 1.05f, z - lean), Vec3(x - h, 1.05f, z - lean), c);
                if (k == 4) p.sheet(p.of(S::Plaster), Vec3(0, .3f, 1), Vec3(x - .5f * h, .92f, z - .013f), Vec3(x + .5f * h, .92f, z - .013f), Vec3(x + .5f * h, 1.0f, z - .032f), Vec3(x - .5f * h, 1.0f, z - .032f), c * .4f + Vec3(.25f, .2f, .15f));
                if (k == 0) p.sheet(p.of(S::Plaster), Vec3(0, -.3f, -1), Vec3(x - h, .84f, z - .01f), Vec3(x + h, .84f, z - .01f), Vec3(x + h, 1.05f, z - lean - .01f), Vec3(x - h, 1.05f, z - lean - .01f), c * .7f);
            }
            p.slab(S::Moulded, x - .12f, x + .12f, 1.05f, 1.12f, .02f, .03f, ink::white, Front | Back | Top);
            p.slab(S::Wood, x + .5f * w - .008f, x + .5f * w + .008f, .84f, .96f, .02f, deep, wood * 1.2f, Standing);
        }
        p.solid(-.5f * len, .5f * len, 0, .95f, 0, deep);
    };
    const float d0 = s.z0 + 1.2f, dl = 2.0f;
    desk(s, d0, dl, 1.0f, Counter::Boards, wood, ink::black * 1.5f, ink::black * 2);
    Pen d = s.wall(1, d0, d0 + dl, 1.0f);
    // Two turntables, one of them playing.
    for (float x : { -.62f, .62f }) {
        d.slab(S::Brushed, x - .22f, x + .22f, 1.02f, 1.12f, .12f, .48f, ink::steel, Standing);
        d.disc(d.of(S::Moulded), Vec3(x - .03f, 1.13f, .30f), Vec3(0, 1, 0), .155f, ink::black, 14);
        d.disc(d.of(S::Plaster), Vec3(x - .03f, 1.135f, .30f), Vec3(0, 1, 0), .05f, s.look.dado * 1.4f, 9);
        d.pipe(S::Chrome, Vec3(x + .17f, 1.15f, .17f), Vec3(x + .07f, 1.145f, .36f), .006f, ink::chrome, 4);
    }
    Pen k = s.wall(1, d0, d0 + dl, .03f);
    k.slab(S::Wood, -.95f, .95f, 0, .80f, 0, .38f, wood * .8f, Standing);
    for (float x : { -.6f, .6f }) {                             // speakers as tall as a child
        k.slab(S::SignBoard, x - .24f, x + .24f, .80f, 1.70f, .02f, .36f, ink::black * 1.6f, Standing);
        for (int i = 0; i < 3; ++i) k.disc(k.of(S::Plaster), Vec3(x, 1.02f + .27f * (float)i, .364f), Vec3(0, 0, 1), i == 0 ? .17f : i == 1 ? .10f : .05f, i ? ink::steel : ink::slate, 14);
    }
    k.solid(-.95f, .95f, 0, 1.7f, 0, .38f);
    k.text(k.of(S::Plaster), "LOUD IS FINE", 0, 2.45f, .03f, .24f, s.look.letters, { .18f, .15f });
    // Sleeves on the wall in a grid, bins under them, islands of bins down the middle.
    for (float side : { 1.0f, -1.0f }) {
        const float a = side > 0 ? d0 + dl + .9f : s.z0 + 1.6f, b = s.z1 - .4f, len = b - a;
        Pen w = s.wall(side, a, b, .03f);
        bins(w, len, .62f);
        const int n = (int)(len / .46f), rows = 3;
        for (int i = 0; i < n; ++i) for (int r = 0; r < rows; ++r) if (!g.chance(.08f)) sleeve(w, g, .46f * ((float)i - .5f * (float)(n - 1)), 1.55f + .42f * (float)r, .0f + .02f, .33f);
        for (int r = 0; r < rows; ++r) w.slab(S::Wood, -.5f * len, .5f * len, 1.35f + .42f * (float)r, 1.375f + .42f * (float)r, 0, .06f, wood, Front | Top | Under);
    }
    s.rows(1.65f, .66f, 1.24f, s.z0 + 2.8f, s.z1 - 1.8f, [&](Pen p, float len) { bins(p, len, .62f); bins(p.in(0, 0, 0, 2), len, .62f); });
    // Two places to listen with headphones, and a big paper disc over the way out.
    Pen b = s.back(s.backLo(), s.backHi(), .02f);
    b.disc(b.of(S::Moulded), Vec3(0, 2.1f, .03f), Vec3(0, 0, 1), .75f, ink::black, 22);
    for (int i = 0; i < 4; ++i) b.disc(b.of(S::Moulded), Vec3(0, 2.1f, .036f + .004f * (float)i), Vec3(0, 0, 1), .66f - .1f * (float)i, i % 2 ? ink::black : Vec3(.07f, .07f, .075f), 22);
    b.disc(b.of(S::Plaster), Vec3(0, 2.1f, .054f), Vec3(0, 0, 1), .26f, s.look.dado * 1.2f, 16);
    for (float x : { -.9f, .9f }) {
        b.slab(S::Wood, x - .3f, x + .3f, 1.0f, 1.05f, 0, .35f, wood, Whole);
        b.pipe(S::Chrome, Vec3(x, 1.35f, .02f), Vec3(x, 1.35f, .12f), .012f, ink::chrome, 4);
        for (float q : { -.08f, .08f }) b.ball(S::Moulded, x + q, 1.22f, .10f, .03f, .05f, .05f, ink::black * 1.6f, 4, 6);
        b.pipe(S::Moulded, Vec3(x - .08f, 1.25f, .10f), Vec3(x, 1.36f, .10f), .010f, ink::black * 1.6f, 4); b.pipe(S::Moulded, Vec3(x, 1.36f, .10f), Vec3(x + .08f, 1.25f, .10f), .010f, ink::black * 1.6f, 4);
        stool(b, x, .62f, .70f, s.look.dado);
    }
    b.seat(-.9f, 1.05f, 0, -1, "Listening post");
}

// ================================== clothes ==================================
void clothes(Shop& s) {
    Dice& g = s.g;
    static const Vec3 plain[] = { { .08f, .09f, .12f }, { .46f, .43f, .38f }, { .20f, .20f, .21f }, { .62f, .60f, .55f }, { .28f, .15f, .08f }, { .12f, .19f, .13f } };
    static const Vec3 loud[] = { { .62f, .10f, .12f }, { .70f, .48f, .10f }, { .12f, .36f, .42f }, { .66f, .30f, .36f }, { .16f, .16f, .40f }, { .66f, .64f, .58f }, { .06f, .06f, .07f } };
    const bool bright = s.nth % 2 == 1;
    const Vec3* hues = bright ? loud : plain;
    const int nh = bright ? 7 : 6;
    const Vec3 wood = s.look.frame.x > .3f ? ink::pine : ink::walnut;
    // Pay at the back, where one has walked past everything.
    const float d1 = s.z1 - .5f, d0 = d1 - 2.2f;
    desk(s, d0, 2.2f, .95f, Counter::Panel, wood * 1.2f, ink::white, ink::black * 2);
    Pen d = s.wall(1, d0, d1, .95f);
    d.slab(S::Plaster, -.95f, -.55f, 1.02f, 1.34f, .18f, .36f, s.look.board * .8f + Vec3(.05f, .05f, .05f), Standing);
    d.pipe(S::Moulded, Vec3(-.85f, 1.34f, .27f), Vec3(-.75f, 1.45f, .27f), .006f, ink::white, 4); d.pipe(S::Moulded, Vec3(-.65f, 1.34f, .27f), Vec3(-.75f, 1.45f, .27f), .006f, ink::white, 4);
    ShelfLook sh;
    sh.skin = S::Wood; sh.col = wood * 1.3f; sh.high = 2.0f; sh.deep = .40f; sh.rows = 5;
    shelves(s.wall(1, d0, d1, .03f), g, 2.2f, sh, Stock::Folded, Stock::Hats);
    // The walls: rails in two heights, between them piles on shelves.
    for (float side : { 1.0f, -1.0f }) {
        const float a = s.z0 + (side > 0 ? 1.2f : 1.6f), b = side > 0 ? d0 - 1.0f : s.z1 - .4f;
        const int n = std::max(1, (int)((b - a) / 2.3f));
        for (int i = 0; i < n; ++i) {
            const float z0 = lerpf(a, b, (float)i / (float)n) + .05f, z1 = lerpf(a, b, (float)(i + 1) / (float)n) - .05f, len = z1 - z0;
            Pen w = s.wall(side, z0, z1, .03f);
            if (i % 3 == 1) {
                shelves(w, g, len, sh, Stock::Folded, Stock::Folded);
                continue;
            }
            for (float x : { -.5f * len + .03f, .5f * len - .03f }) w.slab(S::Wood, x - .03f, x + .03f, 0, 2.25f, 0, .50f, wood * 1.2f, Standing);
            w.slab(S::Wood, -.5f * len, .5f * len, 2.25f, 2.30f, 0, .52f, wood * 1.2f, Whole);
            const bool coats = (i + (side > 0)) % 2 == 0;
            if (coats) rail(w.in(0, 0, .27f), g, len - .1f, 1.80f, hues, nh, true, true);
            else { rail(w.in(0, 0, .27f), g, len - .1f, 2.02f, hues, nh, false, true); rail(w.in(0, 0, .27f), g, len - .1f, 1.02f, hues, nh, false, true); }
            goods(w, g, Stock::Hats, -.45f * len, .45f * len, 2.30f, .42f, .3f, .2f);
            w.solid(-.5f * len, .5f * len, 0, 2.3f, 0, .52f);
        }
    }
    // Rails on feet and tables of folded things down the middle.
    int k = 0;
    s.rows(.60f, .60f, .95f, s.z0 + 2.7f, s.z1 - 3.4f, [&](Pen p, float len) {
        const int n = std::max(1, (int)(len / 1.9f));
        for (int i = 0; i < n; ++i, ++k) {
            Pen q = p.in(len * (((float)i + .5f) / (float)n - .5f), 0, 0);
            const float l = len / (float)n - .35f;
            if (k % 2) { rail(q, g, l, 1.35f, hues, nh, false, false); q.solid(-.5f * l, .5f * l, .3f, 1.4f, -.24f, .24f, Surface::Default); }
            else {
                table(q, .5f * l, .45f, .78f, wood * 1.4f, false);
                goods(q, g, Stock::Folded, -.5f * l, .5f * l, .78f, .42f, .38f, .3f);
                Pen r = q.in(0, 0, 0, 2);
                goods(r, g, Stock::Folded, -.5f * l, .5f * l, .78f, .42f, .38f, .3f);
            }
        }
    });
    // A mirror and two curtained cabins on the partition; dummies by the way in.
    const float lo = s.backLo(), hi = s.backHi(), side = -s.a;   // local x that points at the counter's wall
    Pen b = s.back(lo, hi, .02f);
    const float w = hi - lo;
    const int cabins = w > 5.0f ? 2 : 1;
    for (int i = 0; i < cabins; ++i) {
        const float x = -side * (.5f * w - .55f - 1.05f * (float)i);
        for (float e : { -.5f, .5f }) b.slab(S::Wood, x + e - .025f, x + e + .025f, 0, 2.3f, 0, .95f, wood * 1.3f, Standing);
        b.pipe(S::Bronze, Vec3(x - .5f, 2.2f, .93f), Vec3(x + .5f, 2.2f, .93f), .014f, ink::brass, 5);
        for (int q = 0; q < 7; ++q) {                           // a curtain, half drawn
            const float u = x - .47f + .085f * (float)q, z = .93f + (q % 2 ? .03f : -.03f), z2 = .93f + (q % 2 ? -.03f : .03f);
            b.sheet(b.of(S::Plaster), Vec3(0, 0, 1), Vec3(u, .15f, z), Vec3(u + .085f, .15f, z2), Vec3(u + .085f, 2.18f, z2), Vec3(u, 2.18f, z), s.look.dado * 1.2f + Vec3(.05f, .02f, .02f), true);
        }
        b.solid(x - .52f, x + .52f, 0, 2.3f, 0, .95f);
    }
    if (w - 1.05f * (float)cabins > 1.8f) {
        const float x = -side * (.5f * w - .55f - 1.05f * (float)cabins - .1f);
        b.slab(S::Wood, x - .40f, x + .40f, .20f, 2.15f, 0, .04f, ink::brass, OnWall);
        b.face(b.of(S::Metal), x - .36f, x + .36f, .24f, 2.11f, .045f, ink::mirror);
    }
    Pen p = s.pen();
    const float mx = s.door + s.a * 1.75f;
    if (std::fabs(mx) < s.half - 1.0f) {
        p.slab(S::SignBoard, mx - .45f, mx + .45f, .0f, .16f, s.z0 + 1.35f, s.z0 + 2.05f, ink::white, Standing);
        mannequin(p.in(mx - .02f, .16f, s.z0 + 1.7f, 2), g, 0, 0, 0, hues[g.n(nh)], hues[g.n(nh)], g.chance(.5f));
        p.solid(mx - .3f, mx + .3f, 0, 1.9f, s.z0 + 1.45f, s.z0 + 1.95f, Surface::Default);
    }
}

// =================================== shoes ===================================
void shoes(Shop& s) {
    Dice& g = s.g;
    const Vec3 wood = s.nth % 2 ? ink::pine : ink::walnut * 1.2f, hide = s.look.dado;
    // Single shoes on lit steps along both walls, their boxes underneath.
    for (float side : { 1.0f, -1.0f }) {
        const float a = s.z0 + (side > 0 ? 3.9f : 1.6f), b = s.z1 - .4f, len = b - a;
        if (len < 1.0f) continue;
        Pen w = s.wall(side, a, b, .03f);
        goods(w, g, Stock::Crates, -.5f * len, .5f * len, .10f, .40f, .36f, .28f);
        goods(w, g, Stock::Crates, -.5f * len, .5f * len, .42f, .40f, .36f, .28f);
        w.slab(S::Wood, -.5f * len, .5f * len, .72f, .76f, 0, .46f, wood, Whole);
        w.slab(S::Wood, -.5f * len, .5f * len, 0, .10f, 0, .42f, wood * .6f, Standing);
        for (int r = 0; r < 4; ++r) {
            const float y = .76f + .38f * (float)r, z = .42f - .04f * (float)r;
            if (r) w.slab(S::SignBoard, -.5f * len, .5f * len, y - .03f, y, 0, z, r % 2 ? ink::white : wood * 1.2f, Front | Top | Under);
            if (r) w.slab(w.glow(), -.5f * len + .05f, .5f * len - .05f, y - .045f, y - .032f, z - .08f, z - .06f, s.look.light, Whole);
            goods(w, g, Stock::Shoes, -.5f * len, .5f * len, y, z - .02f, .3f, .34f);
        }
        w.solid(-.5f * len, .5f * len, 0, 2.2f, 0, .46f);
        w.slab(S::Wood, -.5f * len, .5f * len, 2.25f, 2.62f, 0, .05f, hide, OnWall);
        w.text(w.of(S::Plaster), side > 0 ? "LADIES - CHILDREN" : "MENS - WORK - SPORT", 0, 2.44f, .056f, .20f, ink::white, { .18f });
    }
    // The desk, and behind it a wall of boxes to the ceiling.
    const float d0 = s.z0 + 1.2f, dl = 1.8f;
    desk(s, d0, dl, 1.0f, Counter::Panel, hide * .8f, ink::white, ink::black * 2);
    Pen d = s.wall(1, d0, d0 + dl, 1.0f);
    for (int i = 0; i < 3; ++i) d.pipe(d.of(S::Enamel), Vec3(-.65f + .11f * (float)i, 1.02f, .30f), Vec3(-.65f + .11f * (float)i, 1.07f, .30f), .045f, .045f, i == 0 ? ink::black * 2 : i == 1 ? ink::walnut : ink::wine, 9);
    ShelfLook sh;
    sh.high = 2.6f; sh.deep = .38f; sh.rows = 8; sh.col = ink::white;
    shelves(s.wall(1, d0, d0 + dl, .03f), g, dl, sh, Stock::Crates, Stock::Crates);
    // Benches to try them on, back to back, a foot stool and a slanted mirror at each.
    s.rows(.55f, .55f, 1.0f, s.z0 + 2.8f, s.z1 - 1.9f, [&](Pen p, float len) {
        const int n = std::max(1, (int)(len / 2.3f));
        for (int i = 0; i < n; ++i) {
            Pen q = p.in(len * (((float)i + .5f) / (float)n - .5f), 0, 0);
            const float h = .5f * len / (float)n - .35f;
            q.slab(S::Plaster, -h, h, .30f, .45f, -.42f, .42f, hide, Whole);
            q.slab(S::Plaster, -h, h, .45f, .80f, -.06f, .06f, hide * .85f, Standing);
            q.slab(S::SignBoard, -h + .05f, h - .05f, 0, .30f, -.32f, .32f, ink::black * 1.6f, Standing);
            q.solid(-h, h, 0, .45f, -.42f, .42f);
            for (float k : { -1.0f, 1.0f }) shoe(q.in(0, 0, 0, k > 0 ? 0 : 2), -.3f * h, .035f, .62f, .29f, g.chance(.5f) ? ink::walnut : ink::black * 2, false);
            q.sheet(q.of(S::Metal), Vec3(0, .4f, 1), Vec3(h * .5f - .2f, .04f, .55f), Vec3(h * .5f + .2f, .04f, .55f), Vec3(h * .5f + .2f, .42f, .47f), Vec3(h * .5f - .2f, .42f, .47f), ink::mirror);
            q.seat(-.1f * h, .72f, 0, 1, "Fitting bench");
        }
    });
    // A cobbler's corner at the back: a last, a finishing wheel, heels on nails.
    Pen b = s.back(s.backLo() + .1f, s.backHi() - .1f, .02f);
    const float bl = s.backHi() - s.backLo() - .2f;
    b.slab(S::Wood, -.5f * bl, .5f * bl, .82f, .88f, 0, .55f, wood, Whole);
    b.slab(S::Wood, -.5f * bl, .5f * bl, 0, .82f, 0, .50f, wood * .7f, Standing);
    b.solid(-.5f * bl, .5f * bl, 0, .88f, 0, .55f);
    b.slab(S::Enamel, -.55f, .55f, .88f, 1.30f, .08f, .42f, ink::green * 1.4f, Standing);
    for (float x : { -.36f, -.12f, .12f, .36f }) { b.pipe(b.of(S::Metal), Vec3(x - .04f, 1.10f, .46f), Vec3(x + .04f, 1.10f, .46f), .13f, .13f, x < 0 ? ink::brass : ink::black * 2, 12); for (float k : { -1.0f, 1.0f }) b.disc(b.of(S::Metal), Vec3(x + k * .04f, 1.10f, .46f), Vec3(k, 0, 0), .13f, ink::steel, 12); }
    b.pipe(S::Chrome, Vec3(-.5f, 1.10f, .46f), Vec3(.5f, 1.10f, .46f), .02f, ink::chrome, 6);
    goods(b, g, Stock::Shoes, -.5f * bl + .05f, -.65f, .88f, .46f, .3f, .34f);
    b.slab(S::Softwood, -.5f * bl + .1f, .5f * bl - .1f, 1.6f, 2.2f, 0, .03f, ink::pine * .8f, OnWall);
    for (int i = 0; i < 24; ++i) b.slab(S::Plaster, bl * ((float)(i % 12) / 12.0f - .42f) - .04f, bl * ((float)(i % 12) / 12.0f - .42f) + .04f, i / 12 ? 1.92f : 1.68f, i / 12 ? 2.08f : 1.84f, .03f, .05f, i % 3 ? ink::black * 2 : ink::walnut, OnWall);
}

// ================================= the florist ===============================
void flowers(Shop& s) {
    Dice& g = s.g;
    static const Vec3 blooms[] = { { .72f, .05f, .07f }, { .78f, .34f, .44f }, { .80f, .60f, .08f }, { .78f, .76f, .70f }, { .42f, .16f, .52f }, { .78f, .32f, .05f }, { .24f, .28f, .66f } };
    // Buckets on steps against a wall: `len` along x, three deep.
    auto steps = [&](Pen p, float len, int tiers) {
        for (int r = 0; r < tiers; ++r) {
            const float y = .22f * (float)(tiers - 1 - r), z0 = .40f * (float)r;
            if (y > 0) p.slab(S::Softwood, -.5f * len, .5f * len, 0, y, z0, z0 + .40f, ink::pine * .7f, Front | Left | Right | Top);
            const int n = std::max(1, (int)(len / (.34f + .09f * g.grain)));
            for (int i = 0; i < n; ++i) {
                const float x = len * (((float)i + .5f) / (float)n - .5f) + g.in(-.02f, .02f);
                const Vec3 c = g.of(blooms);
                bucket(p, x, y, z0 + .20f, .135f, .30f, i % 3 ? ink::steel : ink::iron * 2);
                bunch(p, g, x, y + .20f, z0 + .20f, g.in(.40f, .52f), c);
            }
        }
        p.solid(-.5f * len, .5f * len, 0, tiers > 1 ? .55f : .32f, 0, .40f * (float)tiers);
    };
    // The bench where bunches are tied: paper on a roll, ribbon, cuttings on the floor.
    const float d0 = s.z0 + 1.3f, dl = 2.4f;
    desk(s, d0, dl, 1.05f, Counter::Boards, ink::pine, ink::stone, ink::iron * 2);
    Pen d = s.wall(1, d0, d0 + dl, 1.05f);
    d.pipe(d.of(S::Plaster), Vec3(-1.05f, 1.14f, .16f), Vec3(-.45f, 1.14f, .16f), .06f, .06f, ink::card, 9);
    d.floor(S::Plaster, -1.0f, -.5f, .16f, .58f, 1.026f, ink::card * 1.1f);
    bunch(d.turned(-.75f, 1.05f, .38f, 1.2f), g, 0, 0, 0, .34f, blooms[g.n(7)]);
    for (int i = 0; i < 5; ++i) d.pipe(d.of(S::Plaster), Vec3(.55f + .10f * (float)i, 1.02f, .20f), Vec3(.55f + .10f * (float)i, 1.10f, .20f), .04f, .04f, blooms[i], 8);
    for (int i = 0; i < 16; ++i) { const float x = g.in(-1.1f, 1.1f), z = g.in(.75f, 1.5f); d.floor(S::Plaster, x, x + .09f, z, z + .02f, .045f, ink::leaf * g.in(.8f, 1.5f)); }
    // Behind it vases on glass shelves; past it a cold room with a glass front.
    ShelfLook sh;
    sh.skin = S::SignBoard; sh.col = ink::white; sh.high = 2.2f; sh.deep = .34f; sh.rows = 4; sh.foot = .3f;
    shelves(s.wall(1, d0, d0 + dl, .03f), g, dl, sh, Stock::Plants, Stock::Jars);
    const float f0 = d0 + dl + .8f, f1 = s.z1 - .3f, fl = f1 - f0;
    if (fl > 1.2f) {
        Pen f = s.wall(1, f0, f1, .03f);
        f.slab(S::Enamel, -.5f * fl, .5f * fl, 2.25f, 2.55f, 0, 1.05f, ink::white, Whole);
        f.text(f.of(S::Plaster), "ROSES", 0, 2.40f, 1.056f, .18f, ink::red, { .16f, .2f });
        for (float x = -.5f * fl; x < .5f * fl + .01f; x += fl / std::max(1.0f, std::round(fl / .9f))) f.slab(S::Enamel, clampf(x - .03f, -.5f * fl, .5f * fl - .06f), clampf(x + .03f, -.5f * fl + .06f, .5f * fl), 0, 2.25f, .99f, 1.05f, ink::white, Left | Right | Front | Back);
        steps(f, fl - .1f, 2);
        f.slab(f.glow(), -.45f * fl, .45f * fl, 2.21f, 2.24f, .80f, .86f, ink::cool, Whole);
        f.solid(-.5f * fl, .5f * fl, 0, 2.5f, 0, 1.05f, Surface::Glass);
    }
    // Everything else is green or in bloom.
    const float w0 = s.z0 + 1.6f, w1 = s.z1 - .4f;
    steps(s.wall(-1, w0, lerpf(w0, w1, .62f), .03f), .62f * (w1 - w0) - .05f, 3);
    Pen w = s.wall(-1, lerpf(w0, w1, .62f), w1, .03f);
    const float wl = .38f * (w1 - w0);
    for (int r = 0; r < 4; ++r) {
        const float y = .35f + .58f * (float)r;
        w.slab(S::Softwood, -.5f * wl, .5f * wl, y - .03f, y, 0, .40f, ink::pine, Whole);
        goods(w, g, Stock::Plants, -.5f * wl, .5f * wl, y, .38f, .36f, .52f);
    }
    for (float x : { -.5f * wl + .02f, .5f * wl - .02f }) w.slab(S::Softwood, x - .02f, x + .02f, 0, 2.1f, 0, .40f, ink::pine, Standing);
    w.solid(-.5f * wl, .5f * wl, 0, 2.1f, 0, .42f);
    s.rows(1.75f, 1.35f, .82f, s.z0 + 2.9f, s.z1 - 2.0f, [&](Pen p, float len) {
        table(p, .5f * len, .38f, .60f, ink::iron * 2, false);
        for (float x = -.5f * len + .22f; x < .5f * len - .1f; x += .36f + .12f * g.grain) {
            if (g.chance(.5f)) plant(p, g, x, .60f, g.in(-.1f, .1f), g.in(.45f, .75f), Vec3(.42f, .17f, .09f));
            else { p.turnedOn(S::Metal, x, .60f, 0, { { .05f, 0 }, { .07f, .10f }, { .04f, .20f }, { .055f, .24f } }, ink::mirror, 8); bunch(p, g, x, .78f, 0, .36f, g.of(blooms)); }
        }
    });
    // Baskets hung from the ceiling trail over one's head.
    Pen p = s.pen();
    for (int i = 0; i < 3; ++i) {
        const float x = -s.a * s.half * .35f, z = lerpf(s.z0 + 1.8f, s.z1 - 1.0f, (float)i / 2.0f);
        p.pipe(S::Ironwork, Vec3(x, 2.75f, z), Vec3(x, s.ceil, z), .008f, ink::iron, 3);
        plant(p, g, x, 2.52f, z, .85f, ink::card * .8f);
        for (int k = 0; k < 6; ++k) { const float a = 1.05f * (float)k; const Vec3 o(x + .20f * std::cos(a), 2.74f, z + .20f * std::sin(a)), t(-.03f * std::sin(a), 0, .03f * std::cos(a)); p.sheet(p.of(S::Plaster), Vec3(std::cos(a), 0, std::sin(a)), o - t, o + t, o + t + Vec3(.05f * std::cos(a), -.35f, .05f * std::sin(a)), o - t + Vec3(.05f * std::cos(a), -.35f, .05f * std::sin(a)), ink::leaf * 1.4f, true); }
    }
    // Out in front, on the lot's own strip: the first thing one sees.
    for (int side = 0; side < 2; ++side) {
        const float x0 = side ? s.door + .95f : -.5f * s.W + .14f, x1 = side ? .5f * s.W - .14f : s.door - .95f;
        if (x1 - x0 < .8f) continue;
        steps(s.pen().in(.5f * (x0 + x1), 0, s.zf - .04f, 2), x1 - x0, 2);
    }
}

} // namespace nyshop
} // namespace pm
