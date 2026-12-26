// NyShopsBack.cpp - the two ends of a shop: what it puts in its window, and what is
// behind the door marked STAFF.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {

// ================================ the window =================================
void window(Shop& s, Pen p, float len, float deep) {
    Dice& g = s.g;
    const float h = .5f * len;
    SimpleMeshData& paper = p.of(S::Plaster);
    const Vec3 a = s.look.dado, b = s.look.board;
    // Every so often along the window, call make(x).
    auto along = [&](float step, auto&& make) {
        const int n = std::max(1, (int)(len / step));
        for (int i = 0; i < n; ++i) make(len * (((float)i + .5f) / (float)n - .5f), i);
    };
    auto riser = [&](float x, float w, float y, float z, float d, const Vec3& c) { p.slab(S::Wood, x - .5f * w, x + .5f * w, 0, y, z - .5f * d, z + .5f * d, c, Standing); };
    switch (s.kind) {
    case ShopKind::Deli:
        // Pyramids of tins, posters for soda, a neon sandwich.
        along(.62f, [&](float x, int i) {
            const Vec3 c = i % 2 ? ink::red : ink::green * 2.0f;
            for (int r = 0; r < 4; ++r) for (int k = 0; k < 4 - r; ++k) {
                const float u = x + .11f * ((float)k - .5f * (float)(3 - r)), y = .15f * (float)r;
                p.pipe(p.of(S::Metal), Vec3(u, y, .42f), Vec3(u, y + .145f, .42f), .052f, .052f, c, 7);
                p.face(paper, u - .035f, u + .035f, y + .04f, y + .10f, .474f, ink::cream);
            }
        });
        if (len > 1.6f) { const float x = -h + .55f; p.slab(paper, x - .36f, x + .36f, 1.05f, 1.55f, .66f, .67f, ink::yellow, Whole); p.text(paper, "BEER", x, 1.38f, .674f, .17f, ink::red, { .2f }); p.text(paper, "6 FOR $8", x, 1.16f, .674f, .11f, ink::black, { .2f }); }
        break;
    case ShopKind::Diner:
        along(1.5f, [&](float x, int i) {
            plant(p, g, x - .3f, 0, .35f, .42f, a);
            if (i % 2 == 0) for (int k = 0; k < 3; ++k) {       // pies on stands
                p.turnedOn(S::Chrome, x + .25f, .02f + .20f * (float)k, .35f, { { .10f, 0 }, { .02f, .02f }, { .02f, .10f }, { .19f - .035f * (float)k, .11f }, { 0, .115f } }, ink::chrome, 11);
                p.turnedOn(S::Plaster, x + .25f, .135f + .20f * (float)k, .35f, { { .13f - .03f * (float)k, 0 }, { .16f - .035f * (float)k, .035f }, { 0, .06f } }, k == 1 ? Vec3(.44f, .06f, .05f) : Vec3(.60f, .38f, .13f), 10);
            }
        });
        break;
    case ShopKind::Pizza:
        // The one who throws dough works in the window: a marble slab, flour, dough, a stack of tins.
        p.slab(S::Stone, -h + .1f, h - .1f, 0, .05f, .08f, deep - .08f, ink::white, Standing);
        along(.55f, [&](float x, int i) {
            if (i % 3 == 0) p.turnedOn(S::Moulded, x, .05f, .36f, { { .22f, 0 }, { .23f, .015f }, { 0, .02f } }, ink::cream * 1.1f, 14);
            else if (i % 3 == 1) for (int k = 0; k < 4; ++k) p.ball(S::Moulded, x - .10f + .14f * (float)(k % 2), .10f, .28f + .15f * (float)(k / 2), .06f, .05f, .06f, ink::cream, 4, 8);
            else { p.pipe(p.of(S::Enamel), Vec3(x, .05f, .36f), Vec3(x, .42f, .36f), .085f, .085f, ink::red, 11); p.face(paper, x - .06f, x + .06f, .14f, .34f, .448f, ink::cream); p.disc(paper, Vec3(x, .24f, .452f), Vec3(0, 0, 1), .045f, ink::red, 9); }
        });
        break;
    case ShopKind::Coffee:
        // A bar to sit at, looking out.
        p.slab(S::Softwood, -h, h, .48f, .53f, .10f, .55f, s.nth % 2 ? ink::oak : ink::pine, Whole);
        along(.62f, [&](float x, int i) {
            if (i % 2) cup(p, x, .53f, .35f, a * 1.2f); else plant(p, g, x, .53f, .3f, .26f, ink::white);
            p.slab(S::Enamel, x - .015f, x + .015f, 0, .48f, .28f, .32f, ink::black, Left | Right | Front | Back);
        });
        break;
    case ShopKind::Bakery:
        for (int r = 0; r < 2; ++r) {
            riser(0, len - .1f, .24f - .20f * (float)r, .18f + .32f * (float)r, .30f, ink::white);
            along(.42f, [&](float x, int i) {
                const float y = .24f - .20f * (float)r, z = .18f + .32f * (float)r;
                if ((i + r) % 3 == 0) { p.turnedOn(S::Metal, x, y, z, { { .08f, 0 }, { .02f, .02f }, { .02f, .12f }, { .16f, .13f }, { 0, .135f } }, ink::chrome, 10); p.turnedOn(S::Plaster, x, y + .135f, z, { { .12f, 0 }, { .12f, .09f }, { 0, .095f } }, i % 2 ? ink::pink : ink::white, 12); p.ball(S::Plaster, x, y + .245f, z, .022f, .022f, .022f, ink::red, 3, 6); }
                else if ((i + r) % 3 == 1) goods(p, g, Stock::Bread, x - .19f, x + .19f, y, z + .13f, .26f, .2f);
                else for (int k = 0; k < 5; ++k) p.turnedOn(S::Plaster, x - .12f + .12f * (float)(k % 3), y, z - .06f + .12f * (float)(k / 3), { { .035f, 0 }, { .05f, .05f }, { .03f, .08f }, { 0, .09f } }, k % 2 ? ink::pink : Vec3(.24f, .11f, .05f), 7);
            });
        }
        break;
    case ShopKind::Bar:
        along(.9f, [&](float x, int i) {
            if (i % 2) p.turnedOn(S::Wood, x, 0, .35f, { { .15f, 0 }, { .20f, .22f }, { .15f, .46f }, { 0, .46f } }, ink::oak, 11);
            else goods(p, g, Stock::Bottles, x - .3f, x + .3f, 0, .40f, .2f, .34f);
        });
        // A neon glass over the painted half.
        for (float k : { -1.0f, 1.0f }) p.pipe(p.glow(), Vec3(k * .10f, .92f, .62f), Vec3(k * .15f, 1.32f, .62f), .012f, .012f, ink::neonRed, 5);
        p.pipe(p.glow(), Vec3(-.10f, .92f, .62f), Vec3(.10f, .92f, .62f), .012f, .012f, ink::neonRed, 5);
        p.pipe(p.glow(), Vec3(-.14f, 1.24f, .62f), Vec3(.14f, 1.24f, .62f), .012f, .012f, ink::warm, 5);
        break;
    case ShopKind::Barber:
        along(.8f, [&](float x, int i) {
            if (i % 2 == 0) {                                  // the striped glass column
                for (int k = 0; k < 10; ++k) p.pipe(paper, Vec3(x, .12f + .07f * (float)k, .35f), Vec3(x, .19f + .07f * (float)k, .35f), .075f, .075f, k % 3 == 0 ? ink::red : k % 3 == 1 ? ink::white : ink::blue, 10);
                for (float y : { 0.0f, .82f }) p.turnedOn(S::Chrome, x, y, .35f, { { .10f, 0 }, { .10f, .10f }, { .04f, .14f }, { 0, .15f } }, ink::chrome, 11);
            } else { goods(p, g, Stock::Bottles, x - .25f, x + .25f, 0, .40f, .2f, .26f); plant(p, g, x, 0, .22f, .6f, ink::white); }
        });
        break;
    case ShopKind::Laundry:
        along(1.3f, [&](float x, int i) { if (i % 2) plant(p, g, x, 0, .3f, .8f, a); else for (int k = 0; k < 6; ++k) p.slab(paper, x - .16f, x + .16f, .24f * (float)(k / 2), .24f * (float)(k / 2) + .22f, .20f + .02f * (float)k, .42f, k % 2 ? ink::orange : ink::sky, Standing); });
        break;
    case ShopKind::Gym:
        along(.8f, [&](float x, int i) {                       // cups won, belts, a pair of old gloves
            if (i % 3 == 2) { for (float k : { -.09f, .09f }) p.ball(S::Plaster, x + k, .13f, .40f, .08f, .12f, .09f, Vec3(.30f, .10f, .04f), 5, 8); return; }
            const float t = g.in(.75f, 1.2f);
            p.slab(S::SignBoard, x - .09f, x + .09f, 0, .08f, .32f, .50f, ink::black, Standing);
            p.turnedOn(S::Bronze, x, .08f, .41f, { { .05f * t, 0 }, { .015f, .05f * t }, { .015f, .12f * t }, { .10f * t, .22f * t }, { .11f * t, .38f * t }, { .10f * t, .38f * t }, { 0, .24f * t } }, ink::brass * 1.4f, 10);
            for (float k : { -1.0f, 1.0f }) p.pipe(S::Bronze, Vec3(x + k * .10f * t, .42f * t, .41f), Vec3(x + k * .16f * t, .30f * t, .41f), .010f, ink::brass * 1.4f, 4);
        });
        break;
    case ShopKind::Betting:
        along(2.7f, [&](float x, int) { p.slab(paper, x - .62f, x + .62f, 1.02f, 1.68f, .30f, .32f, b, Whole); p.text(paper, "TODAY 1:05", x, 1.51f, .326f, .15f, ink::white, { .2f }); p.text(paper, "9 RACES", x, 1.22f, .326f, .20f, ink::yellow, { .2f }); });
        break;
    case ShopKind::Books:
        riser(0, len - .1f, .22f, .20f, .34f, ink::walnut);
        along(.36f, [&](float x, int i) {
            for (int r = 0; r < 2; ++r) {
                const float y = r ? 0 : .22f, z = r ? .52f : .28f, w = g.in(.08f, .10f), t = g.in(.24f, .30f);
                if (r && i % 4 == 0) { float yy = 0; for (int k = 0; k < 5; ++k) { const float e = g.in(.025f, .05f); p.slab(paper, x - .11f, x + .11f, yy, yy + e, z - .08f, z + .07f, Vec3(g.in(.05f, .5f), g.in(.05f, .3f), g.in(.04f, .3f)), Standing); yy += e; } continue; }
                // Stood up to be looked at, leaning on a wire.
                const Vec3 c(g.in(.05f, .62f), g.in(.05f, .45f), g.in(.04f, .45f));
                p.sheet(paper, Vec3(0, .2f, 1), Vec3(x - w, y, z), Vec3(x + w, y, z), Vec3(x + w, y + t, z - .06f), Vec3(x - w, y + t, z - .06f), c, true);
                p.sheet(paper, Vec3(0, .2f, 1), Vec3(x - .7f * w, y + .62f * t, z - .031f), Vec3(x + .7f * w, y + .62f * t, z - .031f), Vec3(x + .7f * w, y + .84f * t, z - .044f), Vec3(x - .7f * w, y + .84f * t, z - .044f), ink::paper);
            }
        });
        break;
    case ShopKind::Records:
        along(.46f, [&](float x, int i) {
            const Vec3 c(g.in(.08f, .66f), g.in(.06f, .45f), g.in(.06f, .5f));
            for (int r = 0; r < 3; ++r) {
                const float y = .06f + .46f * (float)r, z = .45f;
                if ((i + r) % 3 == 1) { p.disc(paper, Vec3(x, y + .19f, z), Vec3(0, 0, 1), .185f, ink::black, 18); p.disc(paper, Vec3(x, y + .19f, z + .004f), Vec3(0, 0, 1), .065f, a * 1.3f + Vec3(.05f, .05f, .05f), 12); p.pipe(p.of(S::Metal), Vec3(x, y + .37f, z), Vec3(x, 2.0f, z), .003f, .003f, ink::steel, 3); }
                else { p.slab(paper, x - .17f, x + .17f, y + .02f, y + .36f, z, z + .012f, r % 2 ? c : lerp(c, ink::cream, .5f), Whole); p.disc(paper, Vec3(x, y + .21f, z + .016f), Vec3(0, 0, 1), .10f, r % 2 ? ink::cream : c, 10); }
            }
        });
        break;
    case ShopKind::Clothes: {
        static const Vec3 hues[] = { { .60f, .08f, .10f }, { .08f, .09f, .13f }, { .62f, .55f, .42f }, { .12f, .30f, .36f }, { .70f, .48f, .12f }, { .24f, .13f, .07f } };
        p.face(paper, -h, h, 0, 1.0f, .03f, s.look.wall * .9f);
        along(.95f, [&](float x, int i) { mannequin(p, g, x, 0, .36f, g.of(hues), g.of(hues), (i + s.nth) % 2 == 0); });
        break; }
    case ShopKind::Shoes:
        for (int r = 0; r < 3; ++r) {
            const float y = .42f - .19f * (float)r, z = .16f + .21f * (float)r;
            riser(0, len - .06f, y, z, .21f, r % 2 ? ink::white : a);
            along(.27f, [&](float x, int i) { shoe(p, x, y + .002f, z, .27f, i % 4 == 0 ? ink::red : i % 4 == 1 ? ink::black * 2 : i % 4 == 2 ? Vec3(.42f, .24f, .11f) : ink::cream, (i + r) % 4 == 0); });
        }
        break;
    case ShopKind::Flowers: {
        static const Vec3 blooms[] = { { .72f, .05f, .07f }, { .78f, .34f, .44f }, { .80f, .60f, .08f }, { .78f, .76f, .70f }, { .42f, .16f, .52f } };
        along(.48f, [&](float x, int i) { if (i % 3 == 2) plant(p, g, x, 0, .34f, .85f, ink::white); else { p.turnedOn(S::Enamel, x, 0, .34f, { { .06f, 0 }, { .09f, .14f }, { .05f, .28f }, { .07f, .33f } }, i % 2 ? ink::sky : ink::white, 9); bunch(p, g, x, .24f, .34f, .50f, g.of(blooms)); } });
        break; }
    case ShopKind::Hardware:
        along(1.25f, [&](float x, int i) {
            if (i % 2 == 0) for (int r = 0; r < 3; ++r) for (int k = 0; k < 3 - r; ++k) { const float u = x + .19f * ((float)k - .5f * (float)(2 - r)), y = .19f * (float)r; p.pipe(p.of(S::Metal), Vec3(u, y, .38f), Vec3(u, y + .18f, .38f), .088f, .088f, ink::steel, 9); p.face(paper, u - .06f, u + .06f, y + .04f, y + .14f, .468f, r == 0 ? (k == 0 ? ink::red : k == 1 ? ink::yellow : ink::blue * 1.5f) : r == 1 ? ink::green * 2 : ink::orange); }
            else { p.slab(S::Metal, x - .28f, x + .28f, .0f, .26f, .20f, .52f, ink::red, Standing); p.pipe(S::Metal, Vec3(x - .16f, .34f, .36f), Vec3(x + .16f, .34f, .36f), .014f, ink::chrome, 5); for (float k : { -.16f, .16f }) p.pipe(S::Metal, Vec3(x + k, .26f, .36f), Vec3(x + k, .34f, .36f), .010f, ink::chrome, 4); }
        });
        break;
    case ShopKind::Pawn:
        // Behind a folding grille: guitars, watches on cushions, silver.
        along(.62f, [&](float x, int i) {
            if (i % 2 == 0) guitar(p, x, 1.18f, .22f, i % 4 ? Vec3(.40f, .04f, .03f) : Vec3(.58f, .26f, .06f));
            else { p.slab(paper, x - .20f, x + .20f, 0, .12f, .25f, .60f, Vec3(.18f, .02f, .05f), Standing); for (int k = 0; k < 8; ++k) p.turnedOn(S::Chrome, x - .13f + .087f * (float)(k % 4), .12f, .35f + .14f * (float)(k / 4), { { .022f, 0 }, { .026f, .014f }, { 0, .034f } }, k % 3 ? ink::brass * 1.4f : ink::chrome, 7); p.turnedOn(S::Chrome, x, .12f, .30f, { { .04f, 0 }, { .015f, .05f }, { .015f, .20f }, { .05f, .26f }, { 0, .24f } }, ink::chrome, 8); }
        });
        for (float x = -h; x < h - .05f; x += .20f) for (float k : { 0.0f, 1.0f }) { const float x1 = std::min(x + .20f, h); p.pipe(S::Ironwork, Vec3(k > 0 ? x1 : x, 0, .665f), Vec3(k > 0 ? x : x1, .70f, .665f), .006f, ink::iron * 2, 3); p.pipe(S::Ironwork, Vec3(k > 0 ? x : x1, .70f, .665f), Vec3(k > 0 ? x1 : x, 1.40f, .665f), .006f, ink::iron * 2, 3); }
        break;
    case ShopKind::Pharmacy:
        along(.8f, [&](float x, int i) {
            if (i % 2) { goods(p, g, Stock::Pills, x - .32f, x + .32f, 0, .45f, .2f, .3f); return; }
            // The coloured globes that say chemist from across the avenue.
            p.turnedOn(S::Bronze, x, 0, .36f, { { .09f, 0 }, { .03f, .04f }, { .03f, .10f }, { .07f, .13f } }, ink::brass, 10);
            nymesh::ball(p.of(S::Metal), p.at(Vec3(x, .30f, .36f)), Vec3(.17f, .19f, .17f), i % 4 ? Vec3(.05f, .42f, .16f) : Vec3(.60f, .06f, .05f), 7, 12);
            p.turnedOn(S::Bronze, x, .48f, .36f, { { .03f, 0 }, { .03f, .08f }, { .06f, .10f }, { 0, .20f } }, ink::brass, 9);
        });
        break;
    case ShopKind::Electronics:
        for (int r = 0; r < 2; ++r) along(.78f, [&](float x, int) {
            const float w = g.in(.56f, .70f), y = .60f * (float)r;
            p.slab(S::Enamel, x - .5f * w, x + .5f * w, y, y + .54f, .10f, .52f, r ? ink::black * 2 : ink::walnut * 1.3f, Standing);
            screen(p, g, x, y + .02f, .53f, w * .92f, .50f, ink::black * 1.5f);
        });
        break;
    case ShopKind::Surplus:
        along(1.1f, [&](float x, int i) {
            const Vec3 olive(.12f, .14f, .055f);
            if (i % 2 == 0) { mannequin(p, g, x, 0, .34f, olive * 1.3f, olive * .8f + Vec3(.03f, .02f, 0), false); p.turnedOn(S::Metal, x, 1.70f, .34f, { { .15f, 0 }, { .13f, .07f }, { .07f, .13f }, { 0, .15f } }, olive * 1.2f, 11); return; }
            for (int k = 0; k < 3; ++k) p.slab(S::Metal, x - .30f + .06f * (float)k, x + .26f - .04f * (float)k, .20f * (float)k, .20f * (float)k + .19f, .20f, .52f, olive * (1.0f + .2f * (float)k), Standing);
            shoe(p, x - .1f, .60f, .36f, .30f, ink::black * 1.6f, true); shoe(p, x + .06f, .60f, .36f, .30f, ink::black * 1.6f, true);
        });
        break;
    default: break;
    }
}

// ================================ the back room ==============================
void buildBackRoom(Shop& s) {
    Dice& g = s.g;
    Pen p = s.pen();
    const float za = s.z1 + .15f, zb = s.z2, h = s.half, deep = zb - za, mid = .5f * (za + zb);
    p.lamp(0, s.ceil - .3f, mid, ink::warm, 70.0f, 11.0f);
    pendant(p, 0, s.ceil, mid, .6f, ink::green, ink::warm, 0);
    // Steel racks across the rear wall, stacks of cartons down the counter's side.
    ShelfLook rack;
    rack.high = 2.3f; rack.deep = .50f; rack.rows = 4; rack.backed = false; rack.col = ink::steel * .8f; rack.foot = .1f;
    const bool cooks = s.kind == ShopKind::Diner || s.kind == ShopKind::Pizza || s.kind == ShopKind::Bakery || s.kind == ShopKind::Coffee || s.kind == ShopKind::Deli || s.kind == ShopKind::Bar;
    const bool wet = s.kind == ShopKind::Laundry || s.kind == ShopKind::Flowers || s.kind == ShopKind::Barber || s.kind == ShopKind::Gym;
    const float u = s.a;
    Pen rear = p.in(u * .35f * h, 0, zb, 2);
    const float rl = 1.1f * h;
    if (cooks) {
        // A range under a hood, a steel table, pans on hooks.
        const float rw = std::min(1.8f, .5f * rl);
        rear.slab(S::Brushed, -rw * .5f, rw * .5f, 0, .92f, 0, .78f, ink::steel, Standing);
        rear.face(rear.of(S::QuiltSteel), -rw * .55f, rw * .55f, .93f, 1.87f, .012f, ink::steel);              // the wall behind the fire
        for (int i = 0; i < 4; ++i) { const float x = rw * (.125f + .25f * (float)i - .5f); rear.turnedOn(S::Enamel, x, .92f, .40f, { { .13f, 0 }, { .13f, .03f }, { .05f, .03f }, { 0, .01f } }, ink::black, 10); rear.disc(rear.of(S::Enamel), Vec3(x, .80f, .79f), Vec3(0, 0, 1), .035f, ink::black, 8); }
        rear.turnedOn(S::Chrome, -rw * .375f, .95f, .40f, { { .15f, 0 }, { .15f, .26f }, { .14f, .26f }, { .13f, .20f }, { 0, .20f } }, ink::chrome, 12);
        rear.slab(S::Ironwork, -rw * .42f, rw * .42f, .25f, .65f, .78f, .80f, ink::iron, OnWall);
        rear.sheet(rear.of(S::Brushed), Vec3(0, .5f, 1), Vec3(-rw * .55f, 2.0f, .90f), Vec3(rw * .55f, 2.0f, .90f), Vec3(rw * .3f, 2.7f, .35f), Vec3(-rw * .3f, 2.7f, .35f), ink::steel);
        rear.slab(S::Brushed, -rw * .55f, rw * .55f, 1.88f, 2.0f, 0, .90f, ink::steel, Whole);
        rear.solid(-rw * .5f, rw * .5f, 0, .92f, 0, .78f, Surface::Metal);
        for (int i = 0; i < 6; ++i) { const float x = rw * .62f + .14f * (float)i, r = .06f + .012f * (float)(i % 4); if (x > .5f * rl) break; rear.pipe(S::Ironwork, Vec3(x, 1.9f, .04f), Vec3(x, 1.62f, .04f), .008f, ink::iron, 3); rear.disc(rear.of(S::Ironwork), Vec3(x, 1.62f - r, .05f), Vec3(0, 0, 1), r, ink::iron * 2, 10); }
    } else shelves(rear, g, rl, rack, Stock::Crates, s.kind == ShopKind::Books ? Stock::Books : s.kind == ShopKind::Shoes ? Stock::Shoes : wet ? Stock::Bottles : Stock::Crates);
    Pen side = p.in(u * h, 0, mid, u > 0 ? 3 : 1);
    if (wet) {                                                  // a boiler, a sink, a mop
        side.pipe(side.of(S::Enamel), Vec3(-.6f, .15f, .42f), Vec3(-.6f, 1.75f, .42f), .30f, .30f, ink::white, 14);
        side.turnedOn(S::Enamel, -.6f, 1.75f, .42f, { { .30f, 0 }, { .20f, .10f }, { 0, .13f } }, ink::white, 14);
        for (float x : { -.72f, -.48f }) side.pipe(S::Bronze, Vec3(x, 1.8f, .42f), Vec3(x, s.ceil, .42f), .022f, ink::brass, 6);
        side.solid(-.9f, -.3f, 0, 1.8f, .1f, .72f, Surface::Metal);
    } else {
        for (int i = 0; i < 5; ++i) carton(side, g, -.62f + .55f * (float)(i % 3), .44f * (float)(i / 3), .30f, .25f, .21f, .22f);
        side.solid(-.9f, .75f, 0, .8f, .05f, .55f, Surface::Default);
    }
    // A long stock room has a run of racks down the sink's side and pallets in the middle.
    if (deep > 5.0f) {
        const float r0 = mid + .9f, r1 = zb - 1.2f;
        rack.deep = .45f;
        if (r1 - r0 > .8f) shelves(p.in(-u * h, 0, .5f * (r0 + r1), u > 0 ? 1 : 3), g, r1 - r0, rack, Stock::Crates, cooks ? Stock::Cans : Stock::Crates);
        const int stacks = std::min(2, (int)((deep - 3.4f) / 1.9f));
        for (int i = 0; i < stacks; ++i) {
            Pen q = p.in(u * .10f * h, 0, za + 2.4f + 1.9f * (float)i);
            q.slab(S::Softwood, -.60f, .60f, 0, .14f, -.50f, .50f, ink::pine * .7f, Standing);
            const int high = 1 + g.n(3);
            for (int k = 0; k < 4 * high; ++k) if (k < 4 * (high - 1) || g.chance(.7f)) carton(q, g, k % 2 ? .29f : -.29f, .14f + .40f * (float)(k / 4), k % 4 < 2 ? -.25f : .25f, .27f, .195f, .23f);
            q.solid(-.60f, .60f, 0, .14f + .40f * (float)high, -.50f, .50f, Surface::Default);
        }
    }
    // A desk with the books, a calendar and a chair, against the partition on the counter's side.
    Pen d = p.in(u * (h - 1.1f), 0, za, 0);
    if (deep > 2.8f) {
        d.slab(S::Wood, -.65f, .65f, .72f, .76f, .02f, .62f, ink::oak, Whole);
        for (float x : { -.45f, .45f }) d.slab(S::Wood, x - .18f, x + .18f, 0, .72f, .05f, .58f, ink::oak * .8f, Standing);
        d.solid(-.65f, .65f, 0, .76f, .02f, .62f);
        for (int i = 0; i < 4; ++i) d.slab(S::Moulded, -.5f + .02f * (float)i, -.2f + .02f * (float)i, .76f + .012f * (float)i, .772f + .012f * (float)i, .15f, .40f, i % 2 ? ink::white : ink::cream, Standing);
        d.pipe(S::Bronze, Vec3(.35f, .76f, .2f), Vec3(.35f, 1.12f, .15f), .012f, ink::brass, 4);
        d.pipe(d.of(S::Enamel), Vec3(.35f, 1.12f, .15f), Vec3(.28f, 1.06f, .32f), .03f, .08f, ink::green * 1.4f, 8);
        chair(d.in(0, 0, .95f, 2), ink::walnut, false);
        d.slab(S::Plaster, -.16f, .16f, 1.45f, 1.85f, 0, .012f, ink::white, OnWall);
        for (int i = 0; i < 28; ++i) d.face(d.of(S::Moulded), -.13f + .038f * (float)(i % 7), -.105f + .038f * (float)(i % 7), 1.50f + .04f * (float)(i / 7), 1.525f + .04f * (float)(i / 7), .016f, i % 7 == 0 ? ink::red : ink::steel);
    }
    // The sink, on the way in, and a barred door to the yard that stays shut.
    Pen w = p.in(-u * h, 0, mid + .3f, u > 0 ? 1 : 3);
    w.slab(S::Enamel, -.40f, .40f, .62f, .88f, .02f, .52f, ink::white, Left | Right | Front | Under);
    w.floor(S::Enamel, -.36f, .36f, .06f, .48f, .74f, ink::white * .85f);
    for (float x : { -.38f, .36f }) w.slab(S::Enamel, x, x + .03f, .74f, .885f, .02f, .52f, ink::white, Whole);
    w.pipe(S::Chrome, Vec3(0, 1.10f, .02f), Vec3(0, 1.06f, .24f), .016f, ink::chrome, 6);
    w.pipe(S::Brushed, Vec3(0, 0, .25f), Vec3(0, .62f, .25f), .03f, ink::steel, 6);
    w.solid(-.40f, .40f, 0, .88f, 0, .52f, Surface::Metal);
    w.slab(S::Metal, -.28f, .28f, 1.35f, 1.85f, 0, .02f, ink::mirror, OnWall);
    Pen y = p.in(-u * (h - .75f), 0, zb, 2);
    y.slab(S::Ironwork, -.50f, .50f, 0, 2.15f, 0, .06f, ink::iron * 1.8f, Standing);
    y.slab(S::Enamel, -.44f, .44f, .04f, 2.08f, .06f, .075f, ink::red * .6f, OnWall);
    for (float yy : { .7f, 1.45f }) y.slab(S::Brushed, -.52f, .52f, yy, yy + .06f, .075f, .11f, ink::steel, Whole);
}

} // namespace nyshop
} // namespace pm
