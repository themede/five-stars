// NyShopsFittings.cpp - counters, chairs, lamps and the other things a shop is
// furnished with whatever it sells.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {

void till(Pen p, float x, float y, float z, const Vec3& col) {
    p.slab(S::Metal, x - .20f, x + .20f, y, y + .11f, z - .20f, z + .20f, col, Standing);
    // The keys look at the keeper, the little window at the customer.
    p.sheet(p.of(S::Metal), Vec3(0, .8f, -.6f), Vec3(x - .18f, y + .12f, z - .18f), Vec3(x + .18f, y + .12f, z - .18f), Vec3(x + .18f, y + .26f, z + .06f), Vec3(x - .18f, y + .26f, z + .06f), col * 1.3f + Vec3(.03f, .03f, .03f));
    p.slab(S::Metal, x - .18f, x + .18f, y + .11f, y + .26f, z + .06f, z + .10f, col, Standing);
    p.slab(S::Metal, x - .10f, x + .10f, y + .26f, y + .38f, z + .05f, z + .10f, col * .6f, Standing);
    p.face(p.glow(), x - .08f, x + .08f, y + .29f, y + .35f, z + .103f, Vec3(.10f, .55f, .25f));
}

void counter(Pen p, Dice& g, float len, float deep, float high, Counter k, const Vec3& col, const Vec3& top) {
    const float h = .5f * len;
    const NySkin skin = k == Counter::Steel ? S::Metal : k == Counter::Tiles ? S::Stone : S::Wood;
    const float over = .04f;
    p.slab(k == Counter::Steel ? S::Metal : k == Counter::Tiles ? S::Stone : S::Wood, -h - over, h + over, high - .05f, high, -over, deep + over, top, Whole);
    if (k == Counter::Glass) {
        // A case: a low base, three glass shelves of things, thin brass corners.
        p.slab(S::Wood, -h, h, 0, .28f, 0, deep, col, Standing);
        p.face(p.of(S::Wood), -h, h, .28f, high - .05f, .03f, col * .7f);
        for (float y : { .55f, .80f }) if (y < high - .15f) p.slab(S::Metal, -h, h, y - .008f, y, .03f, deep - .06f, Vec3(.30f, .38f, .38f), Front | Top);
        for (float x = -h; x <= h + .01f; x += len / std::max(1.0f, std::round(len / 1.1f))) {
            const float at = clampf(x, -h + .012f, h - .012f);
            p.slab(S::Bronze, at - .012f, at + .012f, .28f, high - .05f, deep - .024f, deep, ink::brass, Standing);
        }
        p.floor(S::Plaster, -h, h, .03f, deep - .01f, .285f, Vec3(.20f, .03f, .05f));
    } else {
        p.slab(skin, -h, h, .10f, high - .05f, 0, deep, col, Standing);
        p.slab(skin, -h + .02f, h - .02f, 0, .10f, .02f, deep - .05f, col * .4f, Standing);
        if (k == Counter::Panel) {
            const int n = std::max(1, (int)(len / .8f));
            for (int i = 0; i < n; ++i) {
                const float x0 = -h + len * ((float)i + .12f) / (float)n, x1 = -h + len * ((float)i + .88f) / (float)n;
                p.slab(skin, x0, x1, .22f, high - .18f, deep, deep + .018f, col * 1.25f, Front | Left | Right | Top);
            }
        } else if (k == Counter::Tiles) {
            const int n = std::max(2, (int)(len / .30f));
            for (int i = 0; i < n; ++i)
                for (int r = 0; r < 2; ++r)
                    if ((i + r) % 2) p.face(p.of(skin), -h + len * (float)i / (float)n, -h + len * (float)(i + 1) / (float)n, high * (.40f + .22f * (float)r), high * (.62f + .22f * (float)r), deep + .008f, top * .9f);
        } else if (k == Counter::Boards) {
            const int n = std::max(2, (int)(len / .16f));
            for (int i = 0; i < n; ++i) p.face(p.of(skin), -h + len * (float)i / (float)n + .006f, -h + len * (float)(i + 1) / (float)n - .006f, .12f, high - .06f, deep + .008f, col * g.in(.75f, 1.35f));
        } else {
            for (int i = 1; i < 4; ++i) p.slab(skin, -h, h, high * .22f * (float)i, high * .22f * (float)i + .02f, deep, deep + .012f, col * 1.25f, Front | Top | Under);
        }
    }
    p.solid(-h, h, 0, high, 0, deep, k == Counter::Steel ? Surface::ThinMetal : Surface::Wood);
}

void coolers(Pen p, Dice& g, float len, const Vec3& frame) {
    // Glass doors, each a lit cupboard of bottles.
    const int n = std::max(1, (int)std::lround(len / .78f));
    const float h = .5f * len, w = len / (float)n, high = 2.10f, deep = .62f;
    p.face(p.of(S::Metal), -h, h, .18f, high, .10f, Vec3(.58f, .62f, .64f));
    p.slab(S::Metal, -h, h, high, high + .22f, 0, deep, frame, Standing | Under);
    p.slab(S::Metal, -h, h, 0, .18f, 0, deep, frame * .5f, Front | Left | Right | Top);
    p.slab(S::Metal, -h, -h + .03f, .18f, high, 0, deep, frame, Left | Right | Front);
    p.slab(S::Metal, h - .03f, h, .18f, high, 0, deep, frame, Left | Right | Front);
    p.text(p.of(S::Plaster), g.chance(.5f) ? "COLD DRINKS" : "ICE COLD", 0, high + .11f, deep + .006f, .11f, ink::white, { .2f });
    for (int i = 0; i < n; ++i) {
        const float x0 = -h + w * (float)i, x1 = x0 + w;
        for (float s : { x0 + .02f, x1 - .02f }) p.slab(S::Metal, s - .02f, s + .02f, .18f, high, deep - .04f, deep, frame * .8f, Front | Left | Right);
        p.slab(S::Metal, x0 + .02f, x1 - .02f, .18f, .24f, deep - .04f, deep, frame * .8f, Front | Top);
        p.pipe(S::Chrome, Vec3(x1 - .07f, .95f, deep + .03f), Vec3(x1 - .07f, 1.35f, deep + .03f), .012f, ink::chrome, 4);
        p.slab(p.glow(), x0 + .05f, x0 + .07f, .3f, high - .05f, deep - .08f, deep - .06f, ink::cool, Back | Left | Right);
        for (int r = 0; r < 4; ++r) {
            const float y = .26f + .455f * (float)r;
            p.slab(S::Chrome, x0 + .04f, x1 - .04f, y - .012f, y, .10f, deep - .10f, ink::chrome, Front | Top);
            goods(p, g, r == 0 ? Stock::Packs : r % 2 ? Stock::Bottles : Stock::Cans, x0 + .06f, x1 - .04f, y, deep - .11f, .34f, .36f);
        }
    }
    p.solid(-h, h, 0, high + .2f, 0, deep, Surface::Glass);
}

void stool(Pen p, float x, float z, float high, const Vec3& seat) {
    p.turnedOn(S::Chrome, x, 0, z, { { .20f, 0 }, { .19f, .025f }, { .03f, .05f }, { .03f, high - .08f }, { .17f, high - .06f }, { .18f, high - .05f } }, ink::chrome, 10);
    p.turnedOn(S::Plaster, x, high - .05f, z, { { .18f, 0 }, { .19f, .025f }, { .16f, .055f }, { 0, .06f } }, seat, 10);
    p.turnedOn(S::Chrome, x, .26f, z, { { .14f, 0 }, { .15f, .012f }, { .14f, .024f } }, ink::chrome, 8);
}
void chair(Pen p, const Vec3& col, bool round) {
    const float s = .20f, y = .45f;
    for (float a : { -1.0f, 1.0f }) {
        p.pipe(S::Wood, Vec3(a * s, 0, s), Vec3(a * s * .92f, y - .03f, s * .92f), .016f, col * .8f, 4);
        p.pipe(S::Wood, Vec3(a * s, 0, -s * 1.1f), Vec3(a * s * .92f, y - .03f, -s * .92f), .016f, col * .8f, 4);
        if (!round) p.pipe(S::Wood, Vec3(a * s * .92f, y, -s * .92f), Vec3(a * s * .92f, .90f, -s * 1.2f), .015f, col, 4);
    }
    if (round) {
        // Bent wood: a hoop for a back.
        p.turnedOn(S::Wood, 0, y - .03f, 0, { { .19f, 0 }, { .21f, .02f }, { .19f, .035f }, { 0, .035f } }, col, 10);
        Vec3 last(-s, y, -s * .9f);
        for (int i = 1; i <= 7; ++i) {
            const float t = PI * (float)i / 7.0f;
            const Vec3 q(-s * std::cos(t), y + .44f * std::pow(std::max(0.0f, std::sin(t)), .6f), -s * (.9f + .25f * std::sin(t)));
            p.pipe(S::Wood, last, q, .014f, col, 4);
            last = q;
        }
    } else {
        p.slab(S::Wood, -s, s, y - .03f, y, -s, s, col, Whole);
        for (float h : { .66f, .82f }) p.slab(S::Wood, -s * .9f, s * .9f, h, h + .08f, -s * 1.22f, -s * 1.12f, col, Whole);
    }
}
void table(Pen p, float hx, float hz, float high, const Vec3& top, bool round) {
    if (round) {
        p.turnedOn(S::Ironwork, 0, 0, 0, { { .24f, 0 }, { .22f, .025f }, { .035f, .06f }, { .035f, high - .04f } }, ink::iron, 9);
        p.turnedOn(S::Wood, 0, high - .035f, 0, { { 0, 0 }, { hx, 0 }, { hx, .035f }, { 0, .035f } }, top, 14);
    } else {
        p.slab(S::Wood, -hx, hx, high - .04f, high, -hz, hz, top, Whole);
        for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) p.slab(S::Wood, a * (hx - .06f) - .025f, a * (hx - .06f) + .025f, 0, high - .04f, b * (hz - .06f) - .025f, b * (hz - .06f) + .025f, top * .7f, Left | Right | Front | Back);
    }
    p.solid(-hx * .85f, hx * .85f, 0, high, -hz * .85f, hz * .85f);
}

void booth(Pen p, Dice& g, float len, const Vec3& seat, const Vec3& top) {
    // Across the wall: bench, table, bench, 1.15 m deep; the ones who sit look along x.
    const float h = .5f * len, deep = 1.15f;
    for (float s : { -1.0f, 1.0f }) {
        const float in = s * (h - .52f), out = s * h;
        const float x0 = std::min(in, out), x1 = std::max(in, out);
        p.slab(S::Plaster, x0, x1, .30f, .46f, 0, deep, seat, Standing | Under);
        p.slab(S::Ironwork, x0 + .04f, x1 - .04f, 0, .30f, .02f, deep - .05f, ink::iron, Left | Right | Front);
        const float b0 = s > 0 ? h - .12f : -h, b1 = b0 + .12f;
        p.slab(S::Plaster, b0, b1, .46f, 1.12f, 0, deep, seat * .85f, Standing);
        // Quilted: a pale piping every hand's breadth.
        for (int i = 1; i < 5; ++i) p.slab(S::Plaster, s > 0 ? b0 - .012f : b1, s > 0 ? b0 : b1 + .012f, .48f, 1.10f, deep * .2f * (float)i - .008f, deep * .2f * (float)i + .008f, seat * 1.5f, Left | Right | Top);
        p.slab(S::Chrome, b0, b1, 1.12f, 1.15f, 0, deep + .01f, ink::chrome, Standing);
        p.solid(x0, x1, 0, .46f, 0, deep);
        p.solid(b0, b1, .46f, 1.15f, 0, deep);
    }
    p.slab(S::Plaster, -.36f, .36f, .72f, .755f, .02f, deep - .05f, top, Whole);
    p.slab(S::Chrome, -.365f, .365f, .725f, .75f, deep - .05f, deep - .035f, ink::chrome, Whole);
    p.pipe(S::Chrome, Vec3(0, 0, .6f), Vec3(0, .72f, .6f), .04f, ink::chrome, 7);
    p.solid(-.34f, .34f, .30f, .75f, .02f, deep - .06f);
    // What always stands at the wall end.
    p.pipe(S::Moulded, Vec3(-.10f, .755f, .14f), Vec3(-.10f, .91f, .14f), .032f, ink::red, 6);
    p.pipe(S::Moulded, Vec3(.0f, .755f, .12f), Vec3(.0f, .89f, .12f), .032f, ink::yellow, 6);
    p.slab(S::Chrome, .08f, .20f, .755f, .87f, .07f, .19f, ink::chrome, Standing);
    if (g.chance(.6f)) for (float x : { -.18f, .20f }) {
        p.turnedOn(S::Moulded, x, .757f, .62f, { { .07f, 0 }, { .125f, .015f }, { .06f, .008f }, { 0, .008f } }, ink::white, 9);
        p.ball(S::Plaster, x, .785f, .62f, .06f, .035f, .055f, g.chance(.5f) ? Vec3(.46f, .26f, .10f) : Vec3(.62f, .40f, .10f), 4, 6);
    }
    cup(p, .24f, .755f, .40f, ink::white);
    menuBoard(p, g, 0, 1.75f, .7f, .5f, "SPECIALS", ink::white, ink::black);
}

void pendant(Pen p, float x, float y, float z, float drop, const Vec3& shade, const Vec3& light, int look) {
    const float b = y - drop;
    p.pipe(S::Enamel, Vec3(x, b, z), Vec3(x, y, z), .008f, ink::black, 3);
    if (look == 0) {                                          // an enamel dish
        p.turnedOn(S::Metal, x, b - .16f, z, { { .20f, 0 }, { .16f, .08f }, { .05f, .16f }, { 0, .18f } }, shade, 10);
        p.disc(p.of(S::Metal), Vec3(x, b - .155f, z), Vec3(0, -1, 0), .19f, shade * .6f, 10);
        nymesh::lathe(p.glow(), p.at(Vec3(x, b - .19f, z)), { { 0, 0 }, { .07f, .03f }, { .07f, .05f } }, light, 8);
    } else if (look == 1) {                                   // a glass globe
        nymesh::ball(p.glow(), p.at(Vec3(x, b - .12f, z)), Vec3(.13f, .13f, .13f), light, 5, 9);
        p.turnedOn(S::Metal, x, b - .02f, z, { { .07f, 0 }, { .04f, .05f }, { 0, .06f } }, shade, 7);
    } else {                                                  // a bare bulb in a cage of its own light
        p.turnedOn(S::Bronze, x, b - .05f, z, { { .025f, 0 }, { .025f, .07f }, { 0, .08f } }, ink::brass, 6);
        nymesh::ball(p.glow(), p.at(Vec3(x, b - .10f, z)), Vec3(.045f, .06f, .045f), light, 4, 7);
    }
}
void tube(Pen p, float x0, float x1, float z0, float z1, float y, const Vec3& light) {
    p.slab(S::Enamel, x0, x1, y - .07f, y - .01f, z0, z1, ink::white, OnWall | Back);
    p.floor(S::Enamel, x0, x1, z0, z1, y - .07f, ink::white * .6f, true);
    const bool longX = x1 - x0 > z1 - z0;
    for (float s : { .3f, .7f }) {
        if (longX) { const float z = lerpf(z0, z1, s); p.slab(p.glow(), x0 + .05f, x1 - .05f, y - .11f, y - .072f, z - .02f, z + .02f, light, Whole); }
        else       { const float x = lerpf(x0, x1, s); p.slab(p.glow(), x - .02f, x + .02f, y - .11f, y - .072f, z0 + .05f, z1 - .05f, light, Whole); }
    }
}

void poster(Pen p, Dice& g, float x, float y, float w, float h, const Vec3& frame) {
    // A picture of nothing in particular: a ground, a sun or a skyline, a line of type.
    SimpleMeshData& m = p.of(S::Plaster);
    static const Vec3 grounds[] = { { .62f, .52f, .34f }, { .10f, .16f, .26f }, { .58f, .20f, .08f }, { .22f, .36f, .34f }, { .66f, .62f, .54f }, { .14f, .10f, .12f }, { .56f, .40f, .10f } };
    const Vec3 back = g.of(grounds), ink_ = back.x + back.y + back.z > .9f ? ink::black * 2.0f : ink::cream;
    p.slab(S::Wood, x - .5f * w, x + .5f * w, y - .5f * h, y + .5f * h, .0f, .022f, frame, OnWall);
    const float a = .5f * w - .03f, b = .5f * h - .03f;
    p.face(m, x - a, x + a, y - b, y + b, .026f, back);
    const Vec3 hue = g.of(grounds) * 1.1f + Vec3(.05f, .02f, .01f);
    switch (g.n(4)) {
    case 0: p.disc(m, Vec3(x + g.in(-.3f, .3f) * a, y + .2f * b, .030f), Vec3(0, 0, 1), .42f * std::min(a, b), hue, 12); break;
    case 1: for (int i = 0; i < 7; ++i) { const float u = x - a + 2 * a * (float)i / 7.0f; p.face(m, u + .004f, u + 2 * a / 7.0f - .004f, y - .55f * b, y - .55f * b + b * g.in(.4f, 1.2f), .030f, hue); } break;
    case 2: for (int i = 0; i < 4; ++i) p.sheet(m, Vec3(0, 0, 1), Vec3(x - a, y - .5f * b + .35f * b * (float)i, .030f), Vec3(x + a, y - .1f * b + .35f * b * (float)i, .030f), Vec3(x + a, y + .05f * b + .35f * b * (float)i, .030f), Vec3(x - a, y - .35f * b + .35f * b * (float)i, .030f), hue * (.6f + .2f * (float)i)); break;
    default: p.face(m, x - .22f * a, x + .22f * a, y - .5f * b, y + .3f * b, .030f, hue); p.disc(m, Vec3(x, y + .5f * b, .030f), Vec3(0, 0, 1), .22f * a, hue, 10); break;
    }
    p.face(m, x - .7f * a, x + .7f * a, y - .82f * b, y - .68f * b, .030f, ink_);
}
void menuBoard(Pen p, Dice& g, float x, float y, float w, float h, const char* title, const Vec3& board, const Vec3& chalk) {
    SimpleMeshData& m = p.of(S::Plaster);
    p.slab(S::Varnished, x - .5f * w - .03f, x + .5f * w + .03f, y - .5f * h - .03f, y + .5f * h + .03f, .01f, .04f, ink::walnut, OnWall);
    p.face(m, x - .5f * w, x + .5f * w, y - .5f * h, y + .5f * h, .043f, board);
    const float high = std::min(.16f * h, .9f * w / textWidth(title, 1.0f, { .2f }));
    p.text(m, title, x, y + .5f * h - .9f * high, .047f, high, chalk, { .2f });
    // Lines of writing too small to read, a price at the end of each.
    const int cols = w > 1.4f ? 2 : 1, rows = std::max(2, (int)((h - 2.0f * high) / .085f));
    for (int c = 0; c < cols; ++c)
        for (int r = 0; r < rows; ++r) {
            const float cw = w / (float)cols, left = x + .5f * w - cw * (float)c - .05f, yy = y + .5f * h - 2.0f * high - (h - 2.2f * high) * ((float)r + .5f) / (float)rows;
            const float len = cw * g.in(.35f, .62f);
            p.face(m, left - len, left, yy - .012f, yy + .012f, .047f, chalk * .85f);
            p.face(m, left - cw + .10f, left - cw + .10f + .09f * cw, yy - .012f, yy + .012f, .047f, chalk);
        }
}

void cup(Pen p, float x, float y, float z, const Vec3& col) {
    p.turnedOn(S::Plaster, x, y, z, { { .028f, 0 }, { .042f, .085f }, { .036f, .085f }, { .033f, .07f }, { 0, .07f } }, col, 7);
}
void screen(Pen p, Dice& g, float x, float y, float z, float w, float h, const Vec3& body) {
    p.slab(S::Metal, x - .5f * w, x + .5f * w, y, y + h, z - .06f, z, body, Whole);
    const float a = .5f * w - .025f, y0 = y + .035f, y1 = y + h - .025f;
    // A dark pane that glows after dark: sky, field and a figure on it.
    p.face(p.of(S::Metal), x - a, x + a, y0, y1, z + .004f, ink::pane);
    static const Vec3 sky[] = { { .16f, .34f, .62f }, { .55f, .24f, .10f }, { .10f, .12f, .26f }, { .40f, .46f, .50f } };
    static const Vec3 field[] = { { .10f, .36f, .10f }, { .42f, .28f, .12f }, { .20f, .22f, .26f }, { .52f, .08f, .06f } };
    const float mid = lerpf(y0, y1, g.in(.35f, .6f));
    p.face(p.glow(), x - .96f * a, x + .96f * a, mid, y1 - .01f, z + .008f, g.of(sky));
    p.face(p.glow(), x - .96f * a, x + .96f * a, y0 + .01f, mid, z + .008f, g.of(field));
    const float u = x + a * g.in(-.5f, .5f);
    p.face(p.glow(), u - .07f * w, u + .07f * w, y0 + .1f * h, mid + .15f * h, z + .012f, ink::white * g.in(.5f, 1.1f));
}
void clock(Pen p, float x, float y, float z, float r) {
    SimpleMeshData& m = p.of(S::Plaster);
    p.disc(p.of(S::Ironwork), Vec3(x, y, z + .012f), Vec3(0, 0, 1), r, ink::iron, 16);
    p.disc(m, Vec3(x, y, z + .018f), Vec3(0, 0, 1), .9f * r, ink::white, 16);
    for (int i = 0; i < 12; ++i) {
        const float t = TWO_PI * (float)i / 12.0f, s = std::sin(t), c = std::cos(t);
        p.sheet(m, Vec3(0, 0, 1), Vec3(x + .70f * r * s - .02f * r * c, y + .70f * r * c + .02f * r * s, z + .022f), Vec3(x + .70f * r * s + .02f * r * c, y + .70f * r * c - .02f * r * s, z + .022f),
                Vec3(x + .84f * r * s + .02f * r * c, y + .84f * r * c - .02f * r * s, z + .022f), Vec3(x + .84f * r * s - .02f * r * c, y + .84f * r * c + .02f * r * s, z + .022f), ink::black);
    }
    p.sheet(m, Vec3(0, 0, 1), Vec3(x - .02f * r, y - .1f * r, z + .024f), Vec3(x + .02f * r, y - .1f * r, z + .024f), Vec3(x + .02f * r, y + .7f * r, z + .024f), Vec3(x - .02f * r, y + .7f * r, z + .024f), ink::black);
    p.sheet(m, Vec3(0, 0, 1), Vec3(x, y - .03f * r, z + .026f), Vec3(x, y + .03f * r, z + .026f), Vec3(x - .5f * r, y + .22f * r, z + .026f), Vec3(x - .5f * r, y + .17f * r, z + .026f), ink::black);
}
void fan(Pen p, float x, float y, float z, float r) {
    p.pipe(S::Bronze, Vec3(x, y - .30f, z), Vec3(x, y, z), .015f, ink::brass, 5);
    p.turnedOn(S::Bronze, x, y - .42f, z, { { 0, 0 }, { .09f, .03f }, { .10f, .10f }, { .04f, .14f }, { 0, .14f } }, ink::brass, 9);
    for (int i = 0; i < 4; ++i) {
        const float t = HALF_PI * (float)i + .35f, c = std::cos(t), s = std::sin(t);
        const Vec3 d(c, 0, s), e(-s * .07f, 0, c * .07f), o(x, y - .36f, z);
        p.sheet(p.of(S::Varnished), Vec3(0, 1, 0), o + d * .10f - e, o + d * .10f + e + Vec3(0, .02f, 0), o + d * r + e * 1.2f + Vec3(0, .02f, 0), o + d * r - e * 1.2f, ink::walnut, true);
    }
}

// ================================ garments ===================================
void shirt(Pen p, float x, float y, float z, float w, float h, const Vec3& col, bool coat) {
    // Hung by the shoulders at y: two sheets with a sleeve at each side.
    SimpleMeshData& m = p.of(S::Plaster);
    const float a = .5f * w, t = .035f;
    for (float s : { 1.0f, -1.0f }) {
        const float zz = z + s * t;
        p.sheet(m, Vec3(0, 0, s), Vec3(x - a, y - .06f, zz * .5f + z * .5f), Vec3(x - .12f, y, zz), Vec3(x + .12f, y, zz), Vec3(x + a, y - .06f, zz * .5f + z * .5f), col);
        p.sheet(m, Vec3(0, 0, s), Vec3(x - a, y - .06f, zz * .5f + z * .5f), Vec3(x + a, y - .06f, zz * .5f + z * .5f), Vec3(x + a * 1.02f, y - h, zz), Vec3(x - a * 1.02f, y - h, zz), col * (s > 0 ? 1.0f : .8f));
        for (float k : { -1.0f, 1.0f })
            p.sheet(m, Vec3(k * .2f, 0, s), Vec3(x + k * a, y - .06f, z), Vec3(x + k * (a + .13f), y - .62f, z), Vec3(x + k * (a + .02f), y - .64f, z + s * t), Vec3(x + k * a * .9f, y - .24f, z + s * t), col * .85f);
    }
    if (coat) {
        p.face(m, x - .012f, x + .012f, y - h + .01f, y - .02f, z + t + .004f, col * .4f);
        for (int i = 0; i < 3; ++i) p.face(m, x + .02f, x + .035f, y - .25f - .17f * (float)i, y - .235f - .17f * (float)i, z + t + .006f, ink::brass);
    }
    p.pipe(S::Chrome, Vec3(x, y, z), Vec3(x, y + .09f, z), .006f, ink::chrome, 3);
}
void mannequin(Pen p, Dice& g, float x, float y, float z, const Vec3& top, const Vec3& legs, bool dress) {
    const Vec3 skin = g.chance(.5f) ? ink::cream : Vec3(.12f, .11f, .11f);
    const float turn = g.in(-.5f, .5f);
    Pen q = p.turned(x, y, z, turn);
    q.turnedOn(S::Brushed, 0, 0, 0, { { .20f, 0 }, { .20f, .015f }, { 0, .02f } }, ink::steel, 10);
    if (dress) q.turnedOn(S::Plaster, 0, .42f, 0, { { .33f, 0 }, { .24f, .30f }, { .135f, .60f } }, legs, 10);
    for (float s : { -1.0f, 1.0f }) q.pipe(q.of(S::Plaster), Vec3(s * .10f, .06f, 0), Vec3(s * .09f, .95f, 0), dress ? .045f : .065f, .095f, dress ? skin : legs, 7);
    auto part = [&](float cy, float hx, float hy, float hz, const Vec3& c) {
        q.sheet(q.of(S::Plaster), Vec3(0, 0, 1), Vec3(-hx, cy - hy, hz), Vec3(hx, cy - hy, hz), Vec3(hx * 1.15f, cy + hy, hz), Vec3(-hx * 1.15f, cy + hy, hz), c);
        q.sheet(q.of(S::Plaster), Vec3(0, 0, -1), Vec3(-hx, cy - hy, -hz), Vec3(hx, cy - hy, -hz), Vec3(hx * 1.15f, cy + hy, -hz), Vec3(-hx * 1.15f, cy + hy, -hz), c);
        for (float s : { -1.0f, 1.0f }) q.sheet(q.of(S::Plaster), Vec3(s, 0, 0), Vec3(s * hx, cy - hy, -hz), Vec3(s * hx, cy - hy, hz), Vec3(s * hx * 1.15f, cy + hy, hz), Vec3(s * hx * 1.15f, cy + hy, -hz), c);
        q.sheet(q.of(S::Plaster), Vec3(0, 1, 0), Vec3(-hx * 1.15f, cy + hy, -hz), Vec3(hx * 1.15f, cy + hy, -hz), Vec3(hx * 1.15f, cy + hy, hz), Vec3(-hx * 1.15f, cy + hy, hz), c);
    };
    part(1.20f, .155f, .27f, .105f, top);
    q.pipe(q.of(S::Plaster), Vec3(0, 1.46f, 0), Vec3(0, 1.57f, 0), .05f, .045f, skin, 7);
    q.turnedOn(S::Plaster, 0, 1.55f, 0, { { .05f, 0 }, { .085f, .08f }, { .09f, .15f }, { .05f, .23f }, { 0, .245f } }, skin, 9);
    const bool hip = g.chance(.5f);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 shoulder(s * .20f, 1.42f, 0), elbow(s * .29f, 1.14f, hip ? -.06f : .02f), hand = hip && s > 0 ? Vec3(.17f, .98f, .08f) : Vec3(s * .27f, .90f, .10f);
        q.pipe(q.of(S::Plaster), shoulder, elbow, .055f, .045f, top * .92f, 6);
        q.pipe(q.of(S::Plaster), elbow, hand, .042f, .03f, top * .92f, 6);
        q.pipe(q.of(S::Plaster), hand, hand + Vec3(0, -.08f, .02f), .03f, .015f, skin, 5);
    }
}
void guitar(Pen p, float x, float y, float z, const Vec3& body) {
    // Hung by its head from a hook: head at y.
    p.disc(p.of(S::Wood), Vec3(x, y - .82f, z + .05f), Vec3(0, 0, 1), .19f, body, 12);
    p.disc(p.of(S::Wood), Vec3(x, y - .58f, z + .05f), Vec3(0, 0, 1), .14f, body, 12);
    p.pipe(p.of(S::Wood), Vec3(x, y - .82f, z), Vec3(x, y - .82f, z + .05f), .19f, .19f, body * .6f, 12);
    p.pipe(p.of(S::Wood), Vec3(x, y - .58f, z), Vec3(x, y - .58f, z + .05f), .14f, .14f, body * .6f, 12);
    p.disc(p.of(S::SignBoard), Vec3(x, y - .66f, z + .054f), Vec3(0, 0, 1), .045f, ink::black, 9);
    p.slab(S::Varnished, x - .025f, x + .025f, y - .70f, y - .08f, z + .055f, z + .075f, ink::walnut, OnWall);
    p.slab(S::Wood, x - .04f, x + .04f, y - .10f, y + .06f, z + .05f, z + .068f, body * .5f, OnWall);
    p.slab(S::Chrome, x - .05f, x + .05f, y - .90f, y - .885f, z + .055f, z + .07f, ink::chrome, OnWall);
}
void bicycle(Pen p, const Vec3& paint) {
    // Along x, 1.7 m: two wheels, the diamond, bars and a saddle.
    auto wheel = [&](float x) {
        Vec3 last(x + .33f, .34f, 0);
        for (int i = 1; i <= 14; ++i) {
            const float t = TWO_PI * (float)i / 14.0f;
            const Vec3 q(x + .33f * std::cos(t), .34f + .33f * std::sin(t), 0);
            p.pipe(S::Moulded, last, q, .016f, ink::black, 4);
            if (i % 2) p.pipe(S::Chrome, Vec3(x, .34f, 0), q, .003f, ink::chrome, 3);
            last = q;
        }
    };
    wheel(-.52f); wheel(.52f);
    const Vec3 crank(-.08f, .29f, 0), saddle(-.22f, .80f, 0), head(.34f, .84f, 0), rear(-.52f, .34f, 0), ahead(.52f, .34f, 0);
    for (const Vec3* q : { &saddle, &head, &rear }) p.pipe(S::Metal, crank, *q, .017f, paint, 5);
    p.pipe(S::Metal, saddle, head, .017f, paint, 5); p.pipe(S::Metal, saddle, rear, .012f, paint, 5);
    p.pipe(S::Chrome, head, ahead, .014f, paint, 5); p.pipe(S::Chrome, head, head + Vec3(-.03f, .12f, 0), .012f, ink::chrome, 5);
    p.pipe(S::Chrome, head + Vec3(-.03f, .12f, -.24f), head + Vec3(-.03f, .12f, .24f), .012f, ink::chrome, 5);
    p.ball(S::Moulded, -.24f, .86f, 0, .13f, .035f, .07f, ink::black, 4, 6);
    p.disc(p.of(S::Chrome), crank + Vec3(0, 0, .03f), Vec3(0, 0, 1), .09f, ink::chrome, 9);
}

} // namespace nyshop
} // namespace pm
