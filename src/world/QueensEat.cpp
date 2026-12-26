// QueensEat.cpp - three narrow houses to walk into: a bakery that never closes, a laundry
// that everybody waits in, and a room full of sacks that smells through the wall.
#include "QueensEatKit.h"

namespace pm { namespace queenspart {
namespace eat { namespace {
const Vec3 kCrust[5] = { { .52f, .30f, .10f }, { .44f, .22f, .07f }, { .60f, .40f, .16f }, { .30f, .15f, .06f }, { .64f, .48f, .24f } };

// ---------------------------------------------------------------- bread ---
enum class Loaf { Round, Long, Flat, Bun, Tin, Count };
void loaf(Pen& p, Loaf k, float x, float y, float z, const Vec3& c) {
    switch (k) {
    case Loaf::Round: dome(p, p.of(S::Plaster), x, y + .05f, z, .15f, .085f, .14f, c, 4, 4); break;
    case Loaf::Long:  p.pipe(p.of(S::Plaster), Vec3(x, y + .05f, z - .28f), Vec3(x, y + .05f, z + .28f), .05f, .045f, c, 6); break;
    case Loaf::Flat:  p.turnedOn(S::Plaster, x, y, z, { { .17f, 0 }, { .16f, .03f }, { .07f, .02f }, { 0, .035f } }, c, 9); break;
    case Loaf::Bun:   for (float e : { -.08f, .08f }) dome(p, p.of(S::Plaster), x + e, y + .035f, z, .07f, .055f, .07f, c, 3, 3); break;
    default:          p.slab(S::Plaster, x - .10f, x + .10f, y, y + .13f, z - .16f, z + .16f, c, Standing); break;
    }
}
// Shelves of it, tilted to the buyer; a card on every one.
void breadWall(Pen p, Dice& g, float len, int rows, float y0, float deep) {
    const float h = .5f * len;
    p.slab(S::Softwood, -h, h, 0, y0 + .52f * (float)rows, 0, .05f, ink::pine * .8f, nyshop::Front | nyshop::Left | nyshop::Right | nyshop::Top);
    for (float x : { -h, h - .05f }) p.slab(S::Wood, x, x + .05f, 0, y0 + .52f * (float)rows, 0, deep, ink::oak, Standing);
    for (int r = 0; r < rows; ++r) {
        const float y = y0 + .50f * (float)r;
        const Loaf k = (Loaf)((r * 2 + g.n(5)) % 5);
        const Vec3 c = g.of(kCrust);
        p.slab(S::Softwood, -h + .05f, h - .05f, y - .04f, y, .05f, deep, ink::pine, OnWall | nyshop::Under);
        const float step = k == Loaf::Long ? .15f : k == Loaf::Tin ? .26f : .36f;
        for (float x = -h + .24f; x < h - .16f; x += step) loaf(p, k, x, y, .5f * deep + .02f, c * g.in(.85f, 1.12f));
        for (float x = -h + .5f; x < h - .3f; x += 1.1f) { p.face(p.of(S::Plaster), x - .14f, x + .14f, y - .10f, y + .01f, deep + .012f,
            ink::cream); line(p, p.of(S::Moulded), g.chance(.5f) ? "2.50" : "RYE 4", x, y - .045f, deep + .018f, .06f, .24f, ink::black); }
    }
    p.solid(-h, h, 0, y0 + .5f * (float)rows, 0, deep, Surface::Wood);
}
void rackOnWheels(Pen p, Dice& g) {
    for (float x : { -.33f, .30f }) for (float z : { -.27f, .24f }) p.slab(S::Brushed, x, x + .03f, .06f, 1.75f, z, z + .03f, ink::steel, Standing);
    for (int r = 0; r < 7; ++r) { const float y = .22f + .22f * (float)r; p.slab(S::Brushed, -.32f, .32f, y, y + .02f, -.26f, .26f, ink::steel * .8f,
        Whole); if (g.chance(.8f)) for (int i = 0; i < 3; ++i) loaf(p, r & 1 ? Loaf::Bun : Loaf::Round, -.20f + .20f * (float)i, y + .02f, .12f,
        g.of(kCrust)); }
    p.solid(-.33f, .33f, 0, 1.75f, -.27f, .27f, Surface::Metal);
}
void oven(Pen p) {                                     // three decks, one of them open on the fire
    p.slab(S::QuiltSteel, -1.2f, 1.2f, 0, 2.05f, 0, 1.35f, ink::steel, Standing);
    p.slab(S::Brushed, -.25f, .25f, 2.05f, 2.85f, .3f, .8f, ink::steel * .8f, Standing);
    for (int i = 0; i < 3; ++i) {
        const float y = .52f + .48f * (float)i;
        if (i == 1) { p.face(p.glow(), -.95f, .95f, y, y + .28f, 1.356f, Vec3(1.0f, .34f, .07f)); p.sheet(p.of(S::Metal), kUp, Vec3(-.95f, y, 1.36f),
            Vec3(.95f, y, 1.36f), Vec3(.95f, y - .02f, 1.68f), Vec3(-.95f, y - .02f, 1.68f), ink::iron, true); for (int k = 0; k < 4;
            ++k) dome(p, p.of(S::Plaster), -.66f + .44f * (float)k, y + .10f, 1.37f, .15f, .09f, .10f, kCrust[k]); }
        else { p.slab(S::Ironwork, -.95f, .95f, y, y + .28f, 1.35f, 1.38f, ink::iron * 1.4f, Whole); p.slab(S::Ironwork, -.5f, .5f, y + .20f, y + .23f,
            1.40f, 1.44f, ink::chrome, Whole); p.face(p.glow(), -.8f, -.55f, y + .06f, y + .16f, 1.386f, Vec3(1.0f, .40f, .10f)); }
        p.disc(p.of(S::Enamel), Vec3(1.08f, y + .14f, 1.356f), Vec3(0, 0, 1), .06f, ink::white, 9);
    }
    p.solid(-1.2f, 1.2f, 0, 2.05f, 0, 1.35f, Surface::Metal);
}
void workTable(Pen p, float len, float deep, const Vec3& top) {
    p.slab(S::Wood, -.5f * len, .5f * len, .84f, .90f, -.5f * deep, .5f * deep, top, Whole);
    for (float x : { -.5f * len + .08f, .5f * len - .08f }) for (float z : { -.5f * deep + .08f, .5f * deep - .08f }) p.slab(S::Metal, x - .03f,
        x + .03f, 0, .84f, z - .03f, z + .03f, ink::steel, Standing);
    p.slab(S::Brushed, -.5f * len + .05f, .5f * len - .05f, .25f, .28f, -.5f * deep + .05f, .5f * deep - .05f, ink::steel * .8f, Whole);
    p.solid(-.5f * len, .5f * len, 0, .90f, -.5f * deep, .5f * deep, Surface::Wood);
}
void sackUp(Pen& p, float x, float y, float z, float r, float h, const Vec3& cloth_) {
    p.turnedOn(S::Plaster, x, y, z, { { .82f * r, 0 }, { r, .25f * h }, { .95f * r, .7f * h }, { .45f * r, .92f * h }, { .5f * r, h },
        { 0, .95f * h } }, cloth_, 8);
}
// Rolled down at the top and heaped: `what` in colour, a scoop, a card on a stick.
void sackOpen(Pen& p, float x, float z, float r, const Vec3& what, const char* t, Dice& g) {
    const Vec3 jute(.46f, .36f, .22f);
    p.turnedOn(S::Plaster, x, 0, z, { { .85f * r, 0 }, { r, .16f }, { 1.02f * r, .50f }, { 1.10f * r, .56f }, { 1.02f * r, .62f },
        { .90f * r, .58f } }, jute * g.in(.85f, 1.1f), 10);
    p.turnedOn(S::Plaster, x, .57f, z, { { .92f * r, 0 }, { .5f * r, .12f }, { 0, .17f } }, what, 9);
    p.pipe(S::Bronze, Vec3(x + .2f * r, .74f, z), Vec3(x + .65f * r, .86f, z + .1f), .012f, ink::brass, 4);
    p.pipe(S::Softwood, Vec3(x - .3f * r, .60f, z - .3f * r), Vec3(x - .3f * r, .98f, z - .3f * r), .006f, ink::pine, 3);
    p.face(p.of(S::Moulded), x - .3f * r - .13f, x - .3f * r + .13f, .88f, 1.02f, z - .3f * r + .01f, ink::cream);
    p.face(p.of(S::Moulded), x - .3f * r - .13f, x - .3f * r + .13f, .88f, 1.02f, z - .3f * r - .01f, ink::cream, -1.0f);
    line(p, p.of(S::Moulded), t, x - .3f * r, .95f, z - .3f * r + .016f, .07f, .23f, ink::black);
}
} // namespace

void bakery(NyDetail& out) {
    const Plan plan = planOf(queens::Site::Bakery);
    Works w(out, plan, 9101);
    const float W = plan.w;
    Trade t{ "PANADERIA LA ESTRELLA", "BREAD AT FIVE - CAKES TO ORDER - ROTI - RYE", "Bakery", "Bakehouse", S::Brick, Vec3(.50f, .30f, .20f), 10.4f,
        10.4f, 3.7f, 2.6f,
             civ::finish(Vec3(.68f, .58f, .42f), 1.2f, Vec3(.44f, .16f, .10f), civ::Ground::Checks, Vec3(.60f, .52f, .40f), Vec3(.36f, .16f, .10f)),
             civ::finish(Vec3(.68f, .67f, .62f), 1.6f, Vec3(.62f, .63f, .60f), civ::Ground::Plain, Vec3(.40f, .37f, .33f), Vec3()),
             Vec3(.30f, .15f, .07f), Vec3(.46f, .09f, .06f), ink::cream, .62f, 1.35f, false };
    t.back.dress.dadoSkin = S::Stone;
    raise(w, t);
    Dice g(91011);
    g.grain = 1.6f;
    { Pen p = street(w, .5f * W); awning(p, -.5f * W + .5f, .5f * W - .5f, 2.93f, 1.25f, .34f, Vec3(.56f, .08f, .05f), ink::cream, 11); }
    { Pen p = street(w, 1.1f, -.02f); p.f.o.y = 4.6f; blade(p, p, 0, 0, 2.6f, .56f, "PAN", Vec3(.56f, .08f, .05f), Vec3(1.0f, .70f, .20f), 1); }
    // In the window: what was baked last, and a cake nobody ordered.
    { Pen p = in(w, 7.0f, .85f, nya::kToFront); p.slab(S::Wood, -2.9f, 2.9f, 0, .60f, -.42f, .42f, ink::oak, Standing);
        p.solid(-2.9f, 2.9f, 0, .60f, -.42f, .42f, Surface::Wood);
      for (int i = 0; i < 13; ++i) loaf(p, (Loaf)(i % 5), -2.6f + .43f * (float)i, .60f, .14f * (float)(i % 2 ? 1 : -1), kCrust[(i * 3) % 5]);
      p.turnedOn(S::Plaster, 2.35f, .60f, 0, { { .30f, 0 }, { .30f, .16f }, { .21f, .16f }, { .21f, .30f }, { .12f, .30f }, { .12f, .43f },
          { 0, .43f } }, ink::pink, 12); for (int i = 0; i < 9; ++i) p.ball(S::Plaster, 2.35f + .25f * std::sin(.7f * (float)i), .78f,
          .25f * std::cos(.7f * (float)i), .03f, .03f, .03f, kLoud[0], 2, 5); }
    // The counter across the room, glass before the pastry; bread to the ceiling behind.
    { Pen p = in(w, 6.6f, 8.0f, nya::kToFront);
      nyshop::counter(p, g, 6.6f, .70f, 1.05f, nyshop::Counter::Glass, ink::oak, ink::cream);
      nyshop::till(p, 2.5f, 1.05f, .36f, ink::black * 1.6f);
      for (int i = 0; i < 4; ++i) nyshop::bunch(p, g, -2.9f, 1.07f, .35f, .5f, ink::yellow);
      p.slab(S::Varnished, -1.6f, -.4f, 1.05f, 1.09f, .15f, .55f, ink::walnut, Whole); for (int i = 0; i < 4; ++i) loaf(p, Loaf::Bun,
          -1.45f + .30f * (float)i, 1.09f, .35f, kCrust[2]);
      spot(p, out, NyUse::Shop, .8f, 1.35f, 0, -1, "Panaderia La Estrella", (int)ShopKind::Bakery); }
    breadWall(in(w, 6.7f, 10.38f, nya::kToFront), g, 6.4f, 4, .95f, .44f);
    breadWall(in(w, W - .33f, 4.6f, nya::kToLeft), g, 4.6f, 4, .55f, .46f);
    // Trays and tongs: one helps oneself.
    { Pen p = in(w, 5.9f, 4.4f, nya::kToFront); workTable(p, 3.0f, 1.1f, ink::pine); for (int i = 0; i < 6; ++i) for (int k = 0; k < 2;
        ++k) { const float x = -1.25f + .5f * (float)i, z = -.27f + .54f * (float)k; p.slab(S::Metal, x - .21f, x + .21f, .90f, .92f, z - .22f,
        z + .22f, ink::steel, OnWall); for (int j = 0; j < 4; ++j) p.ball(S::Plaster, x - .1f + .2f * (float)(j % 2), .955f,
        z - .1f + .2f * (float)(j / 2), .085f, .05f, .08f, kCrust[(i + k * 2) % 5] * g.in(.9f, 1.15f), 3, 6); }
      p.slab(S::Bronze, -.02f, .02f, .92f, 1.5f, -.02f, .02f, ink::brass, Whole); p.slab(S::Wood, -.55f, .55f, 1.5f, 1.72f, -.02f, .02f,
          ink::black * 1.5f, Whole); for (int s : { 0, 2 }) { Pen q = p.in(0, 0, 0, s); line(q, q.of(S::Moulded), "ALL 1.75", 0, 1.61f, .026f, .13f,
          1.0f, ink::cream); } }
    // Two small tables by the wall, coffee.
    for (int i = 0; i < 2; ++i) { const float v = 4.0f + 2.4f * (float)i; Pen p = in(w, .95f, v, nya::kToRight);
        nyshop::table(p, .34f, .34f, .74f, ink::cream, true); nyshop::cup(p, .1f, .74f, .05f, ink::white); loaf(p, Loaf::Bun, -.1f, .74f, -.05f,
        kCrust[0]);
        for (float s : { -1.0f, 1.0f }) nyshop::chair(p.turned(s * .72f, 0, 0, -s * HALF_PI), ink::walnut, true);
        spot(p, out, NyUse::Seat, .72f, 0, -1, 0, "A table in the bakery"); }
    for (int i = 0; i < 3; ++i) nyshop::poster(in(w, .33f, 3.2f + 2.4f * (float)i, nya::kToRight), g, 0, 1.95f, .62f, .85f, ink::walnut);
    for (float u : { 3.0f, 5.5f, 8.0f }) dropIn(w, u, 3.7f, 7.6f, 1.0f, Vec3(.44f, .09f, .06f), ink::warm, 0, u == 5.5f ? 170.0f : 0);
    for (float u : { 3.6f, 7.6f }) dropIn(w, u, 3.7f, 3.4f, .9f, Vec3(.44f, .09f, .06f), ink::warm, 0, 150);
    // Behind: fire, flour, and tomorrow.
    oven(in(w, 3.4f, 18.66f, nya::kToFront)); oven(in(w, 6.4f, 18.66f, nya::kToFront));
    { Pen p = in(w, 5.8f, 14.2f, nya::kToFront); workTable(p, 3.8f, 1.2f, ink::pine * 1.05f); p.floor(S::Plaster, -1.2f, 1.0f, -.4f, .42f, .906f,
        ink::white); for (int i = 0; i < 9; ++i) p.ball(S::Moulded, -1.6f + .40f * (float)i, .96f, i & 1 ? .2f : -.2f, .13f, .07f, .12f,
        ink::cream * 1.05f, 3, 7); p.pipe(S::SignBoard, Vec3(1.1f, .94f, .1f), Vec3(1.65f, .94f, .3f), .035f, ink::oak, 7); }
    for (int i = 0; i < 3; ++i) rackOnWheels(in(w, W - .85f, 12.4f + 1.1f * (float)i, nya::kToLeft), g);
    { Pen p = in(w, 1.2f, 13.6f, nya::kToRight); p.turnedOn(S::Metal, 0, .35f, .1f, { { .22f, 0 }, { .40f, .3f }, { .42f, .5f }, { .38f, .5f },
        { .34f, .3f }, { 0, .2f } }, ink::chrome, 12); p.slab(S::Metal, -.25f, .25f, 0, .35f, -.45f, .35f, ink::white, Standing);
        p.slab(S::Enamel, -.2f, .2f, .35f, 1.5f, -.52f, -.30f, ink::white, Standing); p.slab(S::Enamel, -.2f, .2f, 1.2f, 1.55f, -.35f, .35f,
        ink::white, Whole); p.solid(-.42f, .42f, 0, 1.5f, -.52f, .5f, Surface::Metal); }
    { Pen p = in(w, 1.0f, 16.6f, nya::kToRight); for (int i = 0; i < 8; ++i) sackUp(p, -.9f + .60f * (float)(i % 4), .56f * (float)(i / 4),
        .1f - .15f * (float)(i / 4), .27f, .60f, ink::cream * g.in(.8f, 1.0f)); p.solid(-1.2f, 1.2f, 0, 1.1f, -.3f, .4f, Surface::Dirt); }
    tubeIn(w, 4.0f, 3.0f, 14.6f, 1.6f, true, 130); tubeIn(w, 7.6f, 3.0f, 14.6f, 1.6f, true, 130);
}

void laundry(NyDetail& out) {
    const Plan plan = planOf(queens::Site::Laundry);
    Works w(out, plan, 9202);
    const float W = plan.w;
    Trade t{ "SUDS LANE LAUNDROMAT", "OPEN 24 HOURS - WASH AND FOLD - LAVANDERIA", "Laundromat", "Back of the laundry", S::Brick,
        Vec3(.46f, .44f, .40f), 10.4f, 14.6f, 3.5f, 5.5f,
             civ::finish(Vec3(.55f, .64f, .62f), 1.1f, Vec3(.10f, .34f, .40f), civ::Ground::Checks, Vec3(.62f, .63f, .60f), Vec3(.16f, .38f, .42f)),
             civ::finish(Vec3(.52f, .52f, .48f), 0, Vec3(.20f, .19f, .18f), civ::Ground::Plain, Vec3(.34f, .34f, .33f), Vec3()),
             ink::steel, Vec3(.05f, .16f, .34f), ink::white, .75f, 9.4f, true };
    raise(w, t);
    Dice g(92022);
    g.grain = 1.6f;
    { Pen p = street(w, W - 1.1f, -.02f); p.f.o.y = 4.6f; blade(p, p, 0, 0, 3.4f, .56f, "WASH", Vec3(.05f, .16f, .34f), kNeon[1], 1); }
    { Pen p = street(w, 2.6f, .20f); neon(p, "24 HOURS", 0, 2.45f, .02f, .26f, 2.6f, kNeon[0]); }
    // Down the left: machines with a window in their bellies, one of them shaking.
    auto washer = [&](Pen p, int i, bool big) {
        const float h = big ? .42f : .335f, top = big ? 1.28f : 1.02f, r = big ? .27f : .20f, y = big ? .62f : .50f;
        p.slab(S::Metal, -h, h, .06f, top, .02f, .80f, i % 5 == 3 ? ink::steel : ink::white, Standing);
        p.slab(S::Enamel, -h + .02f, h - .02f, top - .20f, top - .03f, .80f, .815f, ink::black * 1.6f, OnWall);
        p.pipe(p.of(S::Chrome), Vec3(0, y, .80f), Vec3(0, y, .84f), r + .05f, r + .04f, ink::chrome, 14);
        p.disc(p.of(S::Metal), Vec3(0, y, .842f), Vec3(0, 0, 1), r, ink::pane * 1.4f, 14);
        if (i % 3) { p.disc(p.of(S::Moulded), Vec3(.02f, y - .06f, .846f), Vec3(0, 0, 1), .72f * r, g.of(kLoud), 9);
            p.disc(p.of(S::Moulded), Vec3(-.05f, y - .09f, .850f), Vec3(0, 0, 1), .40f * r, g.of(kLoud), 7); }
        for (int k = 0; k < 3; ++k) p.disc(p.of(S::Brushed), Vec3(-h + .10f + .09f * (float)k, top - .115f, .819f), Vec3(0, 0, 1), .028f, ink::steel,
            7);
        p.face(p.glow(), h - .20f, h - .07f, top - .15f, top - .08f, .819f, i % 3 ? kNeon[0] : kNeon[2]);
        const char num[3] = { (char)('0' + (i + 1) / 10), (char)('0' + (i + 1) % 10), 0 };
        line(p, p.of(S::Moulded), num, 0, top + .08f, .30f, .11f, .3f, ink::red);
    };
    for (int i = 0; i < 12; ++i) washer(in(w, .33f, 2.6f + .70f * (float)i, nya::kToRight), i, false);
    for (int i = 0; i < 3; ++i) washer(in(w, .33f, 11.3f + .88f * (float)i, nya::kToRight), 12 + i, true);
    w.s.solid(.33f, 1.15f, 0, 1.03f, 2.25f, 13.5f, Surface::Metal);
    { Pen p = in(w, .33f, 6.8f, nya::kToRight); p.slab(S::SignBoard, -4.2f, 4.2f, 1.55f, 1.60f, 0, .28f, ink::white, Whole);
        nyshop::goods(p, g, Stock::Bottles, -4.1f, 4.1f, 1.60f, .24f, .2f, .28f); line(p, p.of(S::Plaster), "DO NOT DYE - NO TENIR - NOT EVEN ONCE",
        0, 2.35f, .012f, .22f, 7.6f, ink::red); }
    // Down the right: dryers two high, all glass.
    for (int i = 0; i < 11; ++i) {
        Pen p = in(w, W - .33f, 2.7f + .84f * (float)i, nya::kToLeft);
        p.slab(S::Enamel, -.41f, .41f, .05f, 2.10f, .02f, .86f, ink::white, Standing);
        for (int k = 0; k < 2; ++k) { const float y = .60f + 1.0f * (float)k; p.pipe(p.of(S::Metal), Vec3(0, y, .86f), Vec3(0, y, .90f), .34f, .33f,
            ink::chrome, 16); p.disc(p.of(S::Chrome), Vec3(0, y, .904f), Vec3(0, 0, 1), .29f, ink::pane * 1.3f, 16); if ((i + k) % 3) for (int j = 0;
            j < 3; ++j) p.disc(p.of(S::Plaster), Vec3(-.12f + .12f * (float)j, y - .13f + .03f * (float)(j & 1), .908f + .003f * (float)j),
            Vec3(0, 0, 1), .10f, g.of(kLoud), 7);
            p.face(p.glow(), .27f, .37f, y + .36f, y + .41f, .866f, (i + k) % 3 ? kNeon[4] : kNeon[2]); }
    }
    w.s.solid(W - 1.2f, W - .33f, 0, 2.1f, 2.28f, 11.52f, Surface::Metal);
    // Folding in the middle, baskets on wheels, hangers over them.
    for (float v : { 5.0f, 9.0f }) {
        Pen p = in(w, 5.4f, v, nya::kToRight);
        workTable(p, 2.6f, 1.05f, Vec3(.60f, .64f, .62f));
        for (int i = 0; i < 6; ++i) { const float x = -1.05f + .42f * (float)i; for (int k = 0; k < 1 + (i * 3) % 4; ++k) p.slab(S::Plaster,
            x - .16f, x + .16f, .90f + .06f * (float)k, .955f + .06f * (float)k, -.38f, -.02f, g.of(kLoud), Standing); }
        p.slab(S::Moulded, -.3f, .3f, .90f, .915f, .10f, .45f, ink::cream, Standing);
        spot(p, out, NyUse::Look, 0, .95f, 0, -1, "Somebody has folded a stranger's shirts, and very well.");
    }
    for (int i = 0; i < 3; ++i) {
        const float u = i == 1 ? 2.9f : 7.6f, v = 4.0f + 3.6f * (float)i;
        Pen p = in(w, u, v, nya::kToRight);
        for (float x : { -.38f, .38f }) for (float z : { -.24f, .24f }) { p.pipe(S::Metal, Vec3(x, .06f, z), Vec3(x, x > 0 ? 1.75f : .85f, z), .012f,
            ink::chrome, 4); p.ball(S::Moulded, x, .05f, z, .045f, .05f, .03f, ink::black, 2, 5); }
        p.pipe(S::Chrome, Vec3(.38f, 1.75f, -.24f), Vec3(.38f, 1.75f, .24f), .012f, ink::chrome, 4);
        for (int k = 0; k < 4; ++k) { Pen q = p.in(0, 0, 0, k); const float hx = k & 1 ? .24f : .38f, z = k & 1 ? .38f : .24f; for (int j = 0; j < 4;
            ++j) q.face(q.of(S::Chrome), -hx, hx, .42f + .13f * (float)j, .435f + .13f * (float)j, z, ink::chrome);
            q.sheet(q.of(S::Plaster), Vec3(0, .1f, 1), Vec3(-hx, .40f, z - .02f), Vec3(hx, .40f, z - .02f), Vec3(hx, .80f, z - .01f),
            Vec3(-hx, .80f, z - .01f), Vec3(.40f, .50f, .56f), true); }
        for (int k = 0; k < 4; ++k) p.ball(S::Plaster, -.2f + .13f * (float)k, .74f + .05f * (float)(k & 1), .06f * (float)(k - 1), .17f, .12f, .14f,
            g.of(kLoud), 3, 6);
    }
    // Seats along the window, a television nobody chose, machines that eat coins.
    { Pen p = in(w, 2.4f, .72f, nya::kToBack); for (int i = 0; i < 4; ++i) { const float x = -1.2f + .56f * (float)i;
        p.turnedOn(S::Moulded, x, .40f, 0, { { .20f, 0 }, { .24f, .05f }, { .22f, .06f }, { 0, .03f } }, i & 1 ? kLoud[6] : kLoud[5], 9);
        p.sheet(p.of(S::Plaster), Vec3(0, .1f, 1), Vec3(x - .22f, .45f, -.20f), Vec3(x + .22f, .45f, -.20f), Vec3(x + .20f, .84f, -.28f),
        Vec3(x - .20f, .84f, -.28f), i & 1 ? kLoud[6] : kLoud[5], true); } p.slab(S::Brushed, -1.45f, .70f, .34f, .39f, -.04f, .04f, ink::steel,
        Whole); for (float x : { -1.2f, .45f }) p.slab(S::Brushed, x - .03f, x + .03f, 0, .34f, -.03f, .03f, ink::steel, Standing);
        p.solid(-1.45f, .70f, 0, .45f, -.25f, .18f, Surface::Metal); for (int i = 0; i < 4; i += 3) spot(p, out, NyUse::Seat,
        -1.2f + .56f * (float)i, .22f, 0, 1, "A plastic chair; twenty three minutes left"); }
    { Pen p = in(w, 8.4f, .60f, nya::kToBack); const Vec3 col[2] = { ink::red, ink::blue * 1.5f }; for (int i = 0; i < 2;
        ++i) { const float x = -.55f + 1.0f * (float)i; p.slab(S::Metal, x - .42f, x + .42f, 0, 1.75f, -.22f, .38f, col[i], Standing);
        p.face(p.glow(), x - .34f, x + .34f, 1.32f, 1.68f, .386f, ink::cool * .7f); line(p, p.of(S::Plaster), i ? "SOAP" : "CHANGE", x, 1.50f, .392f,
        .15f, .6f, col[i]); for (int k = 0; k < 6; ++k) p.slab(S::Plaster, x - .28f + .21f * (float)(k % 3), x - .13f + .21f * (float)(k % 3),
        .72f + .27f * (float)(k / 3), .92f + .27f * (float)(k / 3), .38f, .40f, i ? g.of(kLoud) : ink::steel, OnWall);
        p.slab(S::Enamel, x - .15f, x + .15f, .35f, .48f, .38f, .395f, ink::black, OnWall); } p.solid(-.97f, .87f, 0, 1.75f, -.22f, .38f,
        Surface::Metal); }
    nyshop::screen(in(w, 5.6f, 14.58f, nya::kToFront), g, 0, 2.45f, .12f, 1.0f, .62f, ink::black);
    { Pen p = in(w, 5.4f, 12.9f, nya::kToFront); nyshop::counter(p, g, 3.4f, .60f, 1.0f, nyshop::Counter::Panel, Vec3(.10f, .34f, .40f), ink::white);
        nyshop::till(p, -1.2f, 1.0f, .3f, ink::cream); for (int i = 0; i < 4; ++i) p.ball(S::Moulded, -.35f + .42f * (float)i, 1.17f, .28f, .19f,
        .17f, .18f, i & 1 ? ink::white : Vec3(.30f, .46f, .60f), 4, 7); spot(p, out, NyUse::Shop, 0, 1.3f, 0, -1, "Suds Lane Laundromat",
        (int)ShopKind::Laundry); }
    { Pen p = in(w, 4.0f, 14.58f, nya::kToFront); p.slab(S::Wood, -.7f, .7f, 1.1f, 2.0f, .0f, .03f, ink::card, OnWall); for (int i = 0; i < 9;
        ++i) { const float x = g.in(-.6f, .45f), y = g.in(1.15f, 1.75f); p.face(p.of(S::Plaster), x, x + .16f, y, y + .20f, .034f + .002f * (float)i,
        i & 1 ? ink::cream : g.of(kLoud)); } }
    for (float v : { 3.2f, 6.4f, 9.6f, 12.4f }) tubeIn(w, 5.4f, 3.5f, v, 2.4f, true, 150);
    // Behind: a boiler, pipes, sheets on a line, the lost socks.
    { Pen p = in(w, 2.2f, 18.0f, nya::kToFront); p.turnedOn(S::Metal, 0, .12f, 0, { { .55f, 0 }, { .58f, .1f }, { .58f, 1.9f }, { .30f, 2.1f },
        { 0, 2.12f } }, Vec3(.40f, .16f, .10f), 14); for (float x : { -.3f, .3f }) p.pipe(S::Metal, Vec3(x, 1.9f, 0), Vec3(x, 2.84f, 0), .06f,
        ink::brass, 6); p.face(p.glow(), -.18f, .18f, .35f, .55f, .60f, Vec3(1.0f, .36f, .08f)); p.solid(-.58f, .58f, 0, 2.1f, -.58f, .58f,
        Surface::Metal); }
    nyshop::shelves(in(w, 6.5f, 18.66f, nya::kToFront), g, 4.6f, { 2.1f, .5f, 4, ink::steel, S::Brushed, .15f, false, false }, Stock::Folded,
        Stock::Crates);
    tubeIn(w, 5.4f, 3.0f, 16.8f, 1.6f, true, 120);
}

void spices(NyDetail& out) {
    const Plan plan = planOf(queens::Site::Spices);
    Works w(out, plan, 9303);
    const float W = plan.w;
    Trade t{ "MINAR SPICE MERCHANTS", "SINCE THE BOAT - RICE - TEA - DATES - PICKLES", "Spice merchants", "Spice store", S::Brick,
        Vec3(.40f, .20f, .13f), 13.4f, 12.6f, 3.8f, 6.0f,
             civ::finish(Vec3(.62f, .42f, .18f), .9f, Vec3(.06f, .24f, .20f), civ::Ground::Boards, Vec3(.30f, .18f, .09f), Vec3(.22f, .125f, .06f)),
             civ::finish(Vec3(.50f, .44f, .34f), 0, Vec3(.20f, .19f, .18f), civ::Ground::Boards, Vec3(.28f, .20f, .12f), Vec3(.22f, .15f, .09f)),
             Vec3(.05f, .20f, .17f), Vec3(.05f, .20f, .17f), Vec3(.66f, .47f, .14f), .60f, 1.5f, false };
    raise(w, t);
    Dice g(93033);
    g.grain = 1.5f;
    { Pen p = street(w, .5f * W); awning(p, -5.3f, -.95f, 2.93f, 1.2f, .32f, Vec3(.06f, .28f, .22f), Vec3(.70f, .50f, .14f), 7);
        awning(p, .95f, 5.3f, 2.93f, 1.2f, .32f, Vec3(.06f, .28f, .22f), Vec3(.70f, .50f, .14f), 7);
        hoop(p, -.95f, .95f, 2.94f, .74f, Vec3(.50f, .08f, .05f), "SPICES", ink::cream); }
    { Pen p = street(w, 1.0f, -.02f); p.f.o.y = 4.6f; blade(p, p, 0, 0, 4.2f, .60f, "SPICES", Vec3(.50f, .08f, .05f), Vec3(.70f, .52f, .16f), 0); }
    static const Vec3 dust[12] = { { .66f, .28f, .03f }, { .70f, .52f, .05f }, { .46f, .06f, .03f }, { .28f, .32f, .08f }, { .34f, .18f, .08f },
        { .62f, .56f, .40f }, { .20f, .10f, .05f }, { .58f, .12f, .08f }, { .50f, .40f, .16f }, { .14f, .20f, .08f }, { .68f, .60f, .30f },
        { .40f, .10f, .20f } };
    static const char* const name[12] = { "MASALA", "HALDI", "CHILI", "ZAATAR", "CUMIN", "SESAME", "CLOVE", "PAPRIKA", "FENUGREEK", "BAY", "GINGER", "SUMAC" };
    // Sacks in two blocks with a way between, tallest colour to the door.
    for (int side = 0; side < 2; ++side) {
        Pen p = in(w, side ? 7.75f : 4.25f, 5.0f, nya::kToFront);
        for (int r = 0; r < 5; ++r) for (int i = 0; i < 2; ++i) { const int k = (side * 5 + r * 2 + i) % 12; sackOpen(p, -.36f + .72f * (float)i,
            1.8f - .82f * (float)r, .33f, dust[k], name[k], g); }
        p.solid(-.72f, .72f, 0, .62f, -1.85f, 2.15f, Surface::Dirt);
    }
    // In the windows: cones of colour, and brass.
    for (int side = 0; side < 2; ++side) {
        Pen p = in(w, side ? 9.1f : 2.9f, .78f, nya::kToFront);
        p.slab(S::Varnished, -2.1f, 2.1f, 0, .58f, -.36f, .36f, ink::walnut, Standing); p.solid(-2.1f, 2.1f, 0, .58f, -.36f, .36f, Surface::Wood);
        for (int i = 0; i < 6; ++i) { const float x = -1.75f + .70f * (float)i; p.turnedOn(S::Metal, x, .58f, .05f, { { .16f, 0 }, { .27f, .07f },
            { .25f, .07f } }, ink::brass, 11); p.turnedOn(S::Plaster, x, .64f, .05f, { { .24f, 0 }, { 0, .40f } }, dust[(i * 5 + side * 3) % 12],
            12); }
    }
    // The wall of drawers: a hundred and something, each with a knob and a guess.
    { Pen p = in(w, .33f, 6.2f, nya::kToRight); const float h = 4.4f;
      p.slab(S::Varnished, -h, h, 0, 2.55f, 0, .40f, ink::walnut, Standing);
      for (int r = 0; r < 7; ++r) for (int i = 0; i < 20; ++i) { const float x = -h + .22f + .44f * (float)i, y = .22f + .29f * (float)r;
          p.face(p.of(S::Wood), x - .20f, x + .20f, y - .125f, y + .125f, .412f, ink::oak * (.8f + .1f * (float)((i * 5 + r * 3) % 5)));
          p.face(p.of(S::Bronze), x - .025f, x + .025f, y - .05f, y - .01f, .425f, ink::brass); if ((i + r) % 2) p.face(p.of(S::Plaster), x - .09f,
          x + .09f, y + .02f, y + .08f, .418f, ink::cream); }
      nyshop::goods(p, g, Stock::Jars, -h + .1f, h - .1f, 2.55f, .34f, .3f, .42f);
      p.solid(-h, h, 0, 2.55f, 0, .42f, Surface::Wood); }
    // The other wall: tins, tea, rice by the sack.
    nyshop::shelves(in(w, W - .33f, 4.6f, nya::kToLeft), g, 5.4f, { 2.6f, .42f, 6, ink::oak, S::Wood, .5f, true, false }, Stock::Jars, Stock::Cans);
    { Pen p = in(w, W - .75f, 8.9f, nya::kToLeft); for (int i = 0; i < 9; ++i) p.slab(S::Plaster, -.95f + .66f * (float)(i % 3),
        -.35f + .66f * (float)(i % 3), .20f * (float)(i / 3), .19f + .20f * (float)(i / 3), -.38f, .38f, i % 2 ? Vec3(.62f, .58f, .46f) : Vec3(.46f,
        .14f, .10f), Standing); p.solid(-.97f, .97f, 0, .6f, -.40f, .40f, Surface::Dirt); line(p, p.of(S::Plaster), "BASMATI", 0, .50f, .388f, .13f,
        1.2f, ink::cream); }
    // The counter, and two pans of brass that have weighed everything here.
    { Pen p = in(w, 6.2f, 10.6f, nya::kToFront);
      nyshop::counter(p, g, 5.6f, .68f, 1.02f, nyshop::Counter::Boards, ink::walnut, ink::oak);
      nyshop::till(p, -2.2f, 1.02f, .34f, ink::brass);
      p.turnedOn(S::Metal, .3f, 1.02f, .34f, { { .17f, 0 }, { .15f, .03f }, { .025f, .06f }, { .02f, .60f }, { .04f, .64f }, { 0, .70f } },
          ink::brass, 10);
      p.pipe(S::Bronze, Vec3(-.12f, 1.60f, .34f), Vec3(.72f, 1.66f, .34f), .014f, ink::brass, 5);
      for (float s : { -1.0f, 1.0f }) { const float x = .3f + .42f * s, y = 1.63f + .03f * s; for (float e : { -.11f, .11f }) p.pipe(S::Metal,
          Vec3(x, y, .34f), Vec3(x + e, y - .38f, .34f), .004f, ink::brass, 3); p.turnedOn(S::Bronze, x, y - .42f, .34f,
          { { .07f, 0 }, { .14f, .05f }, { .13f, .05f }, { 0, .02f } }, ink::brass, 10); if (s < 0) p.turnedOn(S::Plaster, x, y - .39f, .34f,
          { { .10f, 0 }, { 0, .09f } }, dust[1], 8); }
      for (int i = 0; i < 5; ++i) p.turnedOn(S::Plaster, 1.25f + .30f * (float)i, 1.02f, .34f, { { .10f, 0 }, { .11f, .22f }, { .08f, .25f },
          { .08f, .30f }, { 0, .31f } }, dust[(i * 4 + 2) % 12], 8);
      spot(p, out, NyUse::Shop, -.6f, 1.35f, 0, -1, "Minar Spice Merchants", (int)ShopKind::Deli); }
    nyshop::shelves(in(w, 7.0f, 12.58f, nya::kToFront), g, 7.2f, { 2.9f, .36f, 6, ink::walnut, S::Varnished, .4f, true, false }, Stock::Jars, Stock::Jars);
    // Under the ceiling: lamps of coloured glass, chilies, garlic, baskets.
    static const Vec3 glass[5] = { { 1.0f, .22f, .08f }, { .20f, .50f, 1.0f }, { 1.0f, .62f, .12f }, { .20f, .85f, .45f }, { .85f, .25f, .75f } };
    for (int i = 0; i < 9; ++i) { const float u = 2.6f + 3.4f * (float)(i % 3), v = 2.6f + 2.9f * (float)(i / 3);
        Pen p = in(w, u, v, nya::kToFront, 0); const float y = 3.05f - .25f * (float)((i * 2) % 3); p.pipe(S::Metal, Vec3(0, y, 0), Vec3(0, 3.8f, 0),
        .008f, ink::brass, 3);
        nymesh::lathe(p.glow(), p.f.at(0, y - .44f, 0), { { .05f, 0 }, { .18f, .12f }, { .19f, .26f }, { .09f, .40f } }, glass[i % 5], 9);
        p.turnedOn(S::Bronze, 0, y - .06f, 0, { { .10f, 0 }, { .06f, .06f }, { 0, .08f } }, ink::brass, 8); if (i % 2 == 0) lampIn(w, u, y - .7f, v,
            lerp(ink::warm, glass[i % 5], .25f), 110, 8); }
    for (int i = 0; i < 12; ++i) { Pen p = in(w, 1.6f + .8f * (float)i, 9.4f, nya::kToFront, 0);
        const Vec3 c = i % 3 == 1 ? ink::cream : i % 3 ? Vec3(.20f, .28f, .08f) : Vec3(.56f, .05f, .03f);
        p.pipe(S::Wood, Vec3(0, 2.7f, 0), Vec3(0, 3.8f, 0), .005f, ink::pine, 3); for (int k = 0; k < 6; ++k) p.pipe(p.of(S::Plaster),
        Vec3(0, 2.75f - .06f * (float)k, 0), Vec3(.11f * std::sin(2.4f * (float)k), 2.60f - .07f * (float)k, .11f * std::cos(2.4f * (float)k)),
        .026f, .008f, c, 4); }
    { Pen p = in(w, 6.0f, 5.2f, nya::kToFront); p.floor(S::Plaster, -.62f, .62f, -2.6f, 3.4f, .012f, Vec3(.40f, .06f, .05f));
        p.floor(S::Plaster, -.50f, .50f, -2.45f, 3.25f, .018f, Vec3(.08f, .12f, .26f)); for (int i = 0; i < 8; ++i) p.floor(S::Plaster, -.22f, .22f,
        -2.2f + .70f * (float)i, -1.85f + .70f * (float)i, .024f, Vec3(.60f, .42f, .14f)); }
    // Behind: crates to the ceiling, and a low table where the prices are made.
    for (int i = 0; i < 7; ++i) { Pen p = in(w, 3.2f + 1.12f * (float)i, 17.9f, nya::kToFront); const int n = 2 + (i * 3) % 3; for (int k = 0; k < n;
        ++k) { p.slab(S::Softwood, -.46f, .46f, .56f * (float)k, .54f + .56f * (float)k, -.38f, .38f, ink::pine * (k & 1 ? .75f : .6f), Whole);
        line(p, p.of(S::Moulded), k & 1 ? "TEA" : "DATES", 0, .28f + .56f * (float)k, .388f, .16f, .7f, ink::black); }
        p.solid(-.46f, .46f, 0, .56f * (float)n, -.38f, .38f, Surface::Wood); }
    { Pen p = in(w, 8.2f, 15.0f, nya::kToFront); p.floor(S::Plaster, -1.5f, 1.5f, -1.0f, 1.0f, .012f, Vec3(.42f, .07f, .05f));
        p.floor(S::Plaster, -1.3f, 1.3f, -.8f, .8f, .018f, Vec3(.10f, .16f, .20f)); p.turnedOn(S::Metal, 0, 0, 0, { { .30f, 0 }, { .28f, .38f },
        { .55f, .40f }, { .57f, .44f }, { .53f, .42f }, { 0, .42f } }, ink::brass, 14); for (int i = 0; i < 4; ++i) p.turnedOn(S::Plaster,
        .26f * std::sin(1.6f * (float)i), .42f, .26f * std::cos(1.6f * (float)i), { { .03f, 0 }, { .04f, .09f }, { 0, .07f } }, kLoud[(i * 3) % 7],
        6);
      for (float s : { -1.0f, 1.0f }) p.slab(S::Moulded, s * 1.0f - .28f, s * 1.0f + .28f, .018f, .20f, -.30f, .30f, s > 0 ? kLoud[0] : kLoud[5],
          Standing); p.solid(-.5f, .5f, 0, .44f, -.5f, .5f, Surface::Metal); spot(p, out, NyUse::Seat, 1.0f, 0, -1, 0,
          "A cushion in the spice store; tea is coming"); }
    lampIn(w, 6.0f, 2.6f, 15.4f, ink::warm, 150, 10); dropIn(w, 6.0f, 3.0f, 15.4f, .4f, ink::brass, ink::warm, 0, 0);
}
} // namespace eat

void eating(const Here& h, NyDetail& out) {
    (void)h;
    const size_t from = out.parts.size();
    eat::diner(out);
    eat::bakery(out);
    eat::laundry(out);
    eat::spices(out);
    eat::dumplings(out);
    shopkit::tame(out, from);
}
} } // namespace pm::queenspart
