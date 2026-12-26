// NyShopsGoods.cpp - what lies on the shelves, and the shelves.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {
namespace {

// Loud printed colours: what makes a shelf of packets a shelf of packets.
const Vec3 kPrint[] = { { .62f, .06f, .04f }, { .74f, .50f, .05f }, { .05f, .16f, .46f }, { .06f, .34f, .13f }, { .74f, .72f, .66f }, { .70f, .24f, .04f },
                        { .30f, .08f, .30f }, { .16f, .44f, .56f }, { .70f, .30f, .36f }, { .10f, .10f, .12f }, { .52f, .60f, .12f }, { .36f, .20f, .10f } };
const Vec3 kSpine[] = { { .26f, .05f, .04f }, { .05f, .10f, .20f }, { .06f, .16f, .09f }, { .50f, .42f, .27f }, { .10f, .09f, .09f }, { .40f, .24f, .08f },
                        { .62f, .56f, .44f }, { .30f, .10f, .16f }, { .16f, .26f, .30f }, { .55f, .16f, .06f } };
const Vec3 kGlass[] = { { .05f, .16f, .06f }, { .20f, .09f, .02f }, { .40f, .46f, .46f }, { .30f, .03f, .03f }, { .46f, .30f, .06f }, { .06f, .14f, .30f } };
const Vec3 kLeather[] = { { .05f, .04f, .035f }, { .24f, .11f, .05f }, { .40f, .24f, .12f }, { .62f, .60f, .56f }, { .38f, .05f, .04f }, { .08f, .14f, .30f } };
const Vec3 kCloth[] = { { .10f, .14f, .26f }, { .46f, .44f, .40f }, { .34f, .08f, .07f }, { .13f, .22f, .15f }, { .56f, .40f, .16f }, { .07f, .07f, .08f }, { .30f, .36f, .44f }, { .62f, .58f, .50f } };

// A bottle: a body, sloping shoulders and a neck, three sides of each - there are
// hundreds of them and nobody walks round behind.
void bottle(Pen& p, float x, float y, float z, float r, float h, const Vec3& col, const Vec3& label) {
    SimpleMeshData& m = p.of(S::Metal);
    p.slab(m, x - r, x + r, y, y + .60f * h, z - r, z + r, col, Front | Left | Right);
    p.sheet(m, Vec3(0, .6f, 1), Vec3(x - r, y + .60f * h, z + r), Vec3(x + r, y + .60f * h, z + r), Vec3(x + .36f * r, y + .78f * h, z + .3f * r), Vec3(x - .36f * r, y + .78f * h, z + .3f * r), col * 1.25f);
    p.face(m, x - .36f * r, x + .36f * r, y + .78f * h, y + h, z + .3f * r, col);
    p.face(p.of(S::Plaster), x - .8f * r, x + .8f * r, y + .16f * h, y + .44f * h, z + r + .003f, label);
}
// The half of a standing cylinder that faces the shopper, and a lid.
void half(Pen& p, SimpleMeshData& m, float x, float y, float z, float r, float h, const Vec3& col, const Vec3& lid) {
    static const float c[4][2] = { { -1.0f, 0.0f }, { -.5f, .87f }, { .5f, .87f }, { 1.0f, 0.0f } };
    for (int i = 0; i < 3; ++i)
        p.sheet(m, Vec3(c[i][0] + c[i + 1][0], 0, c[i][1] + c[i + 1][1]), Vec3(x + r * c[i][0], y, z + r * c[i][1]), Vec3(x + r * c[i + 1][0], y, z + r * c[i + 1][1]),
                Vec3(x + r * c[i + 1][0], y + h, z + r * c[i + 1][1]), Vec3(x + r * c[i][0], y + h, z + r * c[i][1]), i == 1 ? col : col * .85f);
    p.sheet(p.of(S::Metal), Vec3(0, 1, 0), Vec3(x - r, y + h, z), Vec3(x - .5f * r, y + h, z + .87f * r), Vec3(x + .5f * r, y + h, z + .87f * r), Vec3(x + r, y + h, z), lid);
}
void can(Pen& p, float x, float y, float z, float r, float h, const Vec3& col) { half(p, p.of(S::Brushed), x, y, z, r, h, col, ink::steel); }
}

void shoe(Pen p, float x, float y, float z, float len, const Vec3& col, bool boot) {
    // Toe at +z. A sole, a low front and a high back.
    SimpleMeshData& m = p.of(S::Plaster);
    const float w = .19f * len, h = boot ? .62f * len : .30f * len;
    p.slab(m, x - w, x + w, y, y + .07f * len, z - .5f * len, z + .5f * len, boot ? ink::black : Vec3(.60f, .58f, .54f), Standing);
    p.slab(m, x - .9f * w, x + .9f * w, y + .07f * len, y + h, z - .48f * len, z + .02f * len, col, Standing);
    const float a = y + .07f * len, b = y + .26f * len, k = z + .02f * len, t = z + .48f * len;
    p.sheet(m, Vec3(0, 1, .4f), Vec3(x - .9f * w, b, k), Vec3(x + .9f * w, b, k), Vec3(x + .7f * w, a, t), Vec3(x - .7f * w, a, t), col * .92f);
    for (float s : { -1.0f, 1.0f }) nymesh::tri(m, p.f.dir(s, 0, 0), p.at(Vec3(x + s * .9f * w, a, k)), p.at(Vec3(x + s * .7f * w, a, t)), p.at(Vec3(x + s * .9f * w, b, k)), col);
}

void goods(Pen& p, Dice& g, Stock k, float x0, float x1, float y, float z, float deep, float high) {
    SimpleMeshData& paper = p.of(S::Plaster);
    const float end = x1 - .02f;
    float x = x0 + .02f;
    int run = 0;                                             // so many of the same side by side
    Vec3 col = g.of(kPrint), band = g.of(kPrint);
    float w = .1f, h = .1f;
    auto next = [&](int least, int most, float w0, float w1, float h0, float h1) {
        if (run-- > 0) return;
        run = least + g.n(most - least + 1) - 1;
        w0 *= .7f + .3f * g.grain; w1 *= .7f + .3f * g.grain;
        col = g.of(kPrint) * g.in(.85f, 1.1f); band = g.of(kPrint);
        w = g.in(w0, w1); h = std::min(high * .94f, g.in(h0, h1));
    };
    switch (k) {
    case Stock::Cans:
        while (x < end - .11f) {
            next(3, 7, .12f, .155f, .12f, .15f);
            const bool two = 2.0f * h < high * .95f && g.chance(.7f);
            can(p, x + .5f * w, y, z - .5f * w, .47f * w, two ? 2.0f * h : h, col);
            p.face(paper, x + .18f * w, x + .82f * w, y + .3f * h, y + .75f * h, z - .08f * w + .004f, band);
            if (two) p.face(paper, x + .18f * w, x + .82f * w, y + 1.3f * h, y + 1.75f * h, z - .08f * w + .004f, band);
            x += w;
        }
        break;
    case Stock::Packs:
        while (x < end - .10f) {
            // A facing of the same packet is one block with its label run across it.
            w = std::min(end - x, g.in(.16f, .52f) * g.grain); h = high * g.in(.55f, .92f);
            col = g.of(kPrint) * g.in(.8f, 1.1f); band = g.of(kPrint);
            p.slab(paper, x, x + w - .012f, y, y + h, z - deep, z, col, Shelved);
            p.face(paper, x + .02f, x + w - .03f, y + .50f * h, y + .80f * h, z + .003f, band);
            if (w > .28f) p.face(paper, x + .5f * w - .012f, x + .5f * w - .004f, y, y + h, z + .005f, col * .35f);
            x += w;
        }
        break;
    case Stock::Bottles:
        while (x < end - .09f) {
            if (run-- <= 0) { run = 2 + g.n(5); col = g.of(kGlass); band = g.of(kPrint); w = g.in(.09f, .12f); h = high * g.in(.72f, .94f); }
            bottle(p, x + .5f * w, y, z - .55f * w, .45f * w, h, col, band);
            x += w * (1.04f + .5f * (g.grain - 1.0f));
        }
        break;
    case Stock::Jars:
        while (x < end - .13f) {
            next(1, 3, .15f, .20f, .16f, .24f);
            const Vec3 fill = lerp(col, Vec3(.40f, .24f, .10f), .4f);
            half(p, paper, x + .5f * w, y, z - .5f * w, .44f * w, h, fill, ink::brass);
            p.slab(S::Bronze, x + .14f * w, x + .86f * w, y + h, y + h + .025f, z - .86f * w, z - .10f * w, ink::brass, Front | Top);
            x += w * 1.05f;
        }
        break;
    case Stock::Books: {
        float lean = 0;
        while (x < end - .05f) {
            // Now and then a set in one binding, which is one block with lines down it.
            const bool set = g.chance(.5f * g.grain) && end - x > .5f;
            w = set ? g.in(.20f, .42f) : g.in(.050f, .098f); h = high * g.in(.66f, .93f);
            const float d = z - g.in(.0f, .04f);
            col = g.of(kSpine) * g.in(.8f, 1.5f);
            if (g.chance(.05f)) { x += .07f; lean = .05f; continue; }
            p.sheet(paper, Vec3(0, 0, 1), Vec3(x, y, d), Vec3(x + w - .004f, y, d), Vec3(x + w - .004f - lean, y + h, d), Vec3(x - lean, y + h, d), col);
            if (p.at(Vec3(x, y + h, d)).y < 1.7f) p.sheet(paper, Vec3(0, 1, 0), Vec3(x - lean, y + h, d), Vec3(x + w - .004f - lean, y + h, d), Vec3(x + w - .004f - lean, y + h, d - .15f), Vec3(x - lean, y + h, d - .15f), ink::paper);
            if (set) {
                p.face(paper, x + .004f, x + w - .008f, y + .70f * h, y + .80f * h, d + .003f, ink::brass);
                for (float u = x + .05f; u < x + w - .03f; u += .07f) p.face(paper, u, u + .006f, y, y + h, d + .005f, col * .3f);
            } else if (w > .055f) p.face(paper, x + .006f - lean * .8f, x + w - .010f - lean * .8f, y + .68f * h, y + .80f * h, d + .003f, ink::paper * .9f);
            if (lean > 0) p.sheet(paper, Vec3(-1, 0, 0), Vec3(x, y, d), Vec3(x, y, d - .15f), Vec3(x - lean, y + h, d - .15f), Vec3(x - lean, y + h, d), col * .8f);
            lean = 0;
            x += w;
        }
        // Nothing behind the gaps but the back of the shelf: one dark strip closes the row.
        p.face(paper, x0, x1, y, y + .6f * high, z - .15f, ink::black);
        break; }
    case Stock::Shoes:
        while (x < end - .24f) {
            col = g.of(kLeather) * g.in(.9f, 1.2f);
            const bool boot = high > .30f && g.chance(.25f);
            shoe(p, x + .07f, y, z - .16f, .29f, col, boot);
            shoe(p, x + .20f, y, z - .16f, .29f, col, boot);
            x += .33f + .08f * (g.grain - 1.0f);
        }
        break;
    case Stock::Paint:
        while (x < end - .17f) {
            next(2, 5, .16f, .18f, .17f, .19f);
            const int tiers = std::max(1, std::min(3, (int)(high / (h + .01f))));
            for (int i = 0; i < tiers; ++i) {
                const float b = y + (float)i * (h + .008f);
                p.face(paper, x + .14f * w, x + .86f * w, b + .2f * h, b + .8f * h, z - .08f * w + .004f, col);
            }
            const float all = (float)tiers * (h + .008f);
            half(p, p.of(S::Brushed), x + .5f * w, y, z - .5f * w, .47f * w, all, ink::steel, col * .8f);
            x += w * 1.05f;
        }
        break;
    case Stock::Bread:
        while (x < end - .16f) {
            const Vec3 crust(g.in(.42f, .56f), g.in(.22f, .30f), g.in(.07f, .12f));
            const bool longOne = deep > .30f && g.chance(.4f);
            w = longOne ? .10f : g.in(.15f, .24f);
            p.ball(S::Plaster, x + .5f * w, y + .06f, z - .5f * deep, .47f * w, longOne ? .045f : .075f, longOne ? .46f * deep : g.in(.10f, .14f), crust, 3, 6);
            x += w * 1.02f;
        }
        break;
    case Stock::Folded:
        while (x < end - .30f) {
            w = g.in(.30f, .36f); h = 0;
            const Vec3 pile = g.of(kCloth);
            const int n = 2 + g.n(3);
            for (int i = 0; i < n && h + .062f < high; ++i, h += .062f)
                p.slab(paper, x + .01f, x + w - .02f, y + h, y + h + .053f, z - deep + .04f, z - g.in(.0f, .02f), pile * (g.chance(.5f) ? 1.0f : g.in(.6f, 1.5f)), Shelved);
            x += w;
        }
        break;
    case Stock::Gadgets:
        while (x < end - .16f) {
            w = std::min(end - x, g.in(.18f, .40f)); h = high * g.in(.40f, .85f);
            const Vec3 body = g.chance(.5f) ? ink::black * 1.6f : g.chance(.5f) ? ink::steel : ink::cream * .7f;
            p.slab(S::Metal, x, x + w - .03f, y, y + h, z - .7f * deep, z, body, Shelved);
            p.disc(p.of(S::Metal), Vec3(x + .28f * w, y + .45f * h, z + .003f), Vec3(0, 0, 1), std::min(.30f * h, .20f * w), body * .45f + Vec3(.02f, .02f, .02f), 7);
            p.face(paper, x + .55f * w, x + w - .05f, y + .55f * h, y + .85f * h, z + .003f, g.chance(.4f) ? Vec3(.20f, .46f, .30f) : ink::paper * .8f);
            for (int i = 0; i < 2; ++i) p.face(p.of(S::Chrome), x + (.56f + .16f * (float)i) * w, x + (.66f + .16f * (float)i) * w, y + .20f * h, y + .34f * h, z + .004f, ink::chrome);
            x += w;
        }
        break;
    case Stock::Plants:
        while (x < end - .20f) { plant(p, g, x + .13f, y, z - .5f * deep, g.in(.6f, 1.0f) * high, lerp(Vec3(.42f, .17f, .09f), ink::cream, g.f() * .7f)); x += g.in(.26f, .34f); }
        break;
    case Stock::Pills:
        while (x < end - .07f) {
            // Small boxes, several of one sort side by side: a block, a stripe, the joints.
            w = std::min(end - x, g.in(.14f, .40f) * g.grain); h = std::min(high * .94f, g.in(.12f, .24f));
            col = g.of(kPrint) * g.in(.85f, 1.1f); band = g.of(kPrint);
            p.slab(paper, x, x + w - .010f, y, y + h, z - .14f, z, lerp(col, ink::white, .55f), Front | Top);
            p.face(paper, x + .004f, x + w - .014f, y + .55f * h, y + .82f * h, z + .003f, band);
            for (float u = x + .10f; u < x + w - .05f; u += .10f * g.grain) p.face(paper, u, u + .006f, y, y + h, z + .005f, col * .3f);
            x += w;
        }
        break;
    case Stock::Crates:
        while (x < end - .3f) {
            w = std::min(end - x, g.in(.34f, .58f)); h = high * g.in(.55f, .95f);
            const Vec3 c = g.chance(.6f) ? ink::card * g.in(.8f, 1.15f) : Vec3(.12f, .15f, .08f);
            p.slab(paper, x, x + w - .03f, y, y + h, z - deep, z - g.in(0, .05f), c, Shelved);
            p.face(paper, x + .42f * w, x + .52f * w, y, y + h, z + .003f, c * 1.35f);
            x += w;
        }
        break;
    case Stock::Hats:
        while (x < end - .26f) {
            col = g.of(kCloth);
            p.turnedOn(S::Plaster, x + .14f, y, z - .5f * deep, { { .14f, 0 }, { .085f, .02f }, { .075f, .11f }, { 0, .12f } }, col, 7);
            x += .30f;
        }
        break;
    }
}

// ================================ shelving ===================================
void shelves(Pen p, Dice& g, float len, const ShelfLook& l, Stock lower, Stock upper) {
    if (len < .5f) return;
    const float h = .5f * len, t = .025f;
    const float top = l.high - (l.header ? .28f : 0.0f), step = (top - l.foot) / (float)l.rows;
    if (l.backed) p.face(p.of(l.skin), -h, h, l.foot, l.high, .015f, l.col * .72f);
    const int bays = std::max(1, (int)std::lround(len / 1.2f));
    for (int i = 0; i <= bays; ++i) {
        const float x = clampf(-h + len * (float)i / (float)bays, -h + .015f, h - .015f);
        p.slab(l.skin, x - .015f, x + .015f, 0, top, 0, l.deep + .01f, l.col * .85f, i == 0 ? Left | Right | Front | Top : i == bays ? Left | Right | Front | Top : Left | Right | Front);
    }
    p.slab(l.skin, -h, h, 0, l.foot, 0, l.deep - .03f, l.col * .55f, Front);
    for (int r = 0; r <= l.rows; ++r) {
        const float y = l.foot + step * (float)r;
        const bool lid = r == l.rows;
        p.slab(l.skin, -h, h, y - t, y, 0, l.deep, l.col, lid ? Front | Under | Top : Front | Top);
        if (lid) break;
        for (int i = 0; i < bays; ++i) {
            const float x0 = -h + len * (float)i / (float)bays + .02f, x1 = -h + len * (float)(i + 1) / (float)bays - .02f;
            goods(p, g, 2 * r < l.rows ? lower : upper, x0, x1, y, l.deep - .03f, l.deep - .06f, step - t - .02f);
        }
        // Price tickets along the edge.
        if (l.skin == S::Metal) for (float x = -h + .2f; x < h - .1f; x += .42f) p.face(p.of(S::Plaster), x, x + .07f, y - t + .002f, y + .012f, l.deep + .004f, r % 2 ? ink::yellow : ink::white);
    }
    if (l.header) p.slab(l.skin, -h, h, top, l.high, 0, l.deep * .7f, l.col * .6f, OnWall);
    p.solid(-h, h, 0, l.high, 0, l.deep, l.skin == S::Metal ? Surface::ThinMetal : Surface::Wood);
}

void island(Pen p, Dice& g, float len, const ShelfLook& l, Stock a, Stock b) {
    // Two units back to back; the second brings the first one's back with it.
    shelves(p, g, len, l, a, a);
    shelves(p.in(0, 0, 0, 2), g, len, l, b, b);
}

// ========================== things out of the ground =========================
void plant(Pen p, Dice& g, float x, float y, float z, float size, const Vec3& pot) {
    const float r = .20f * size, h = .32f * size;
    p.turnedOn(S::Plaster, x, y, z, { { .7f * r, 0 }, { r, h }, { 0, .9f * h } }, pot, 7);
    const int leaves = 7;
    const Vec3 green = lerp(ink::leaf, Vec3(.20f, .36f, .10f), g.f());
    for (int i = 0; i < leaves; ++i) {
        const float a = TWO_PI * ((float)i + g.f() * .6f) / (float)leaves, out = g.in(.24f, .42f) * size, up = g.in(.35f, .68f) * size;
        const Vec3 d(std::sin(a), 0, std::cos(a)), s(d.z, 0, -d.x), root(x, y + .9f * h, z);
        const Vec3 mid = root + d * (.55f * out) + Vec3(0, .8f * up, 0), tip = root + d * out + Vec3(0, up * g.in(.6f, 1.0f), 0);
        const float w = .07f * size;
        p.sheet(p.of(S::Plaster), Vec3(-d.x, .8f, -d.z), root - s * (.3f * w), root + s * (.3f * w), mid + s * w, mid - s * w, green * g.in(.7f, 1.2f), true);
        p.sheet(p.of(S::Plaster), Vec3(0, 1, 0), mid - s * w, mid + s * w, tip + s * (.1f * w), tip - s * (.1f * w), green * g.in(.9f, 1.3f), true);
    }
}
void bunch(Pen p, Dice& g, float x, float y, float z, float size, const Vec3& bloom) {
    // A dome of blooms over a sleeve of leaves: heads turned outward all over a dark cushion.
    const float r = .24f * size, top = y + .98f * size;
    p.turnedOn(S::Plaster, x, y + .20f * size, z, { { .06f * size, 0 }, { 1.05f * r, .52f * size } }, ink::leaf * g.in(.8f, 1.3f), 6);
    p.turnedOn(S::Plaster, x, y + .70f * size, z, { { .95f * r, 0 }, { .75f * r, .16f * size }, { 0, .24f * size } }, lerp(ink::leaf, bloom, .35f) * .7f, 6);
    for (int i = 0; i < 8; ++i) {
        const float a = 2.4f * (float)i, t = std::sqrt(((float)i + .3f) / 8.0f), out = r * 1.02f * t;
        const Vec3 up(std::cos(a) * t, 1.05f - .55f * t, std::sin(a) * t);
        p.disc(p.of(S::Plaster), Vec3(x + out * std::cos(a), top - .26f * size * t * t + .02f * g.f(), z + out * std::sin(a)), up, g.in(.070f, .092f) * size, bloom * g.in(.75f, 1.15f), 4);
    }
}
void bucket(Pen p, float x, float y, float z, float r, float h, const Vec3& col) {
    p.turnedOn(S::Metal, x, y, z, { { .74f * r, 0 }, { r, h }, { 0, .9f * h } }, col, 7);
}
void crate(Pen p, Dice& g, float x, float y, float z, float hx, float hz, float h, const Vec3& fruit) {
    SimpleMeshData& w = p.of(S::Wood);
    p.slab(w, x - hx, x + hx, y, y + h, z - hz, z + hz, ink::pine * g.in(.75f, 1.05f), Left | Right | Front | Back);
    p.floor(S::Plaster, x - hx + .01f, x + hx - .01f, z - hz + .01f, z + hz - .01f, y + .82f * h, fruit * .45f);
    const float r = std::min(.062f, .3f * hx);
    const int nx = std::max(2, (int)(2 * hx / (2.7f * r))), nz = std::max(2, (int)(2 * hz / (2.7f * r)));
    for (int i = 0; i < nx; ++i)
        for (int k = 0; k < nz; ++k)
            p.turnedOn(S::Plaster, x - hx + 2 * hx * ((float)i + .5f) / (float)nx, y + .80f * h + g.in(0, .02f), z - hz + 2 * hz * ((float)k + .5f) / (float)nz,
                       { { r, .3f * r }, { 0, 1.5f * r } }, fruit * g.in(.75f, 1.2f), 5);
}
void carton(Pen p, Dice& g, float x, float y, float z, float hx, float hy, float hz) {
    const Vec3 c = ink::card * g.in(.75f, 1.15f);
    SimpleMeshData& m = p.of(S::Plaster);
    p.slab(m, x - hx, x + hx, y, y + 2 * hy, z - hz, z + hz, c, Standing);
    p.face(m, x - .05f, x + .05f, y + 1.1f * hy, y + 2 * hy, z + hz + .003f, c * 1.4f);
    p.floor(S::Plaster, x - .05f, x + .05f, z - hz, z + hz, y + 2 * hy + .003f, c * 1.4f);
    if (g.chance(.5f)) p.face(m, x - .7f * hx, x - .2f * hx, y + .3f * hy, y + .7f * hy, z + hz + .003f, ink::black);
}

} // namespace nyshop
} // namespace pm
