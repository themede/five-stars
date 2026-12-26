// QueensRepairShops.cpp - the two workshops of the repair quarter one can walk into: a
// garage with lifts and a pit to stand in under a car, and a paint and body shop.
//
// Both stand back a forecourt's depth from the pavement; their floors are the ground.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart { namespace works {
namespace {
const Coat kBlockIn{ K::Plaster, Vec3(.52f, .52f, .47f) };
const float kFront = -kForecourt, kBack = -22.5f, kHalf = 11.0f, kHigh = 6.0f;

// Four walls, a flat roof on steel, a floor of old concrete.
void shed(Hand& h, const std::vector<Way>& front, const std::vector<Way>& back, const Coat& out, const Vec3& dado) {
    Pen &p = h.bulk, &t = h.trim;
    wallAt(p, -kHalf, kHalf, 0, kHigh, kFront - .3f, kFront, front, out, kBlockIn);
    wallAt(p, -kHalf, kHalf, 0, kHigh, kBack, kBack + .3f, back, kBlockIn, out);
    for (float s : { -1.0f, 1.0f }) {
        flank(p, s, s * kHalf, -kFront, -kBack, 0, kHigh, .3f, {}, out, kBlockIn, Surface::Stone, true, fT);
        Pen q = beside(t, -s, s * (kHalf - .3f));
        q.face(q.of(K::Plaster), s > 0 ? kBack + .3f : -kFront + .3f, s > 0 ? kFront - .3f : -kBack - .3f, 0, 1.35f, .012f, dado);
    }
    p.slab(K::Metal, -kHalf + .1f, kHalf - .1f, kHigh - .55f, kHigh - .3f, kBack + .1f, kFront - .1f, kPitch * 2, fT | fU);
    h.solid(-kHalf, kHalf, kHigh - .55f, kHigh - .3f, kBack, kFront, Surface::Metal);
    p.floor(K::Pavement, -kHalf + .3f, kHalf - .3f, kBack + .3f, kFront, .035f, Vec3(.33f, .325f, .31f));
    for (float z = kBack + 3; z < kFront - 1; z += 3.6f) {
        t.slab(K::Metal, -kHalf + .3f, kHalf - .3f, kHigh - .92f, kHigh - .58f, z - .06f, z + .06f, Vec3(.30f, .16f, .10f), fF | fB | fU);
        for (int i = 0; i < 10; ++i) for (float s : { -1.0f, 1.0f }) { const float x = -9.9f + 2.2f * (float)i;
            t.pipe(K::Metal, Vec3(x, kHigh - .92f, z), Vec3(x + s * 1.1f, kHigh - .58f, z), .02f, Vec3(.30f, .16f, .10f), 3); }
    }
    Dice g(seedAt(h.f.o.x, h.f.o.z, 9));
    // oil
    for (int i = 0; i < 16; ++i) puddle(h.bits, g.in(-9.5f, 9.5f), g.in(kBack + 1, kFront - 1), g.in(.15f, .7f), (uint32_t)(i * 77 + 5),
        .04f + .0006f * (float)i);
}
void bench(Hand h, Dice& g, float len, const Vec3& top) {
    // Vices, tins, a drill on its pillar, drawers below; a board of tools drawn round behind.
    Pen& p = h.bits; const float w = .5f * len;
    p.slab(K::Wood, -w, w, .84f, .92f, .02f, .75f, top, fAll);
    for (int i = 0; i <= (int)(len / 1.4f); ++i) p.slab(K::Metal, -w + 1.4f * (float)i, -w + 1.4f * (float)i + .07f, 0, .84f, .06f, .70f,
        ink::iron);
    for (int i = 0; i < (int)(len / 1.4f); i += 2) for (int k = 0; k < 4; ++k) {
        p.slab(K::Metal, -w + 1.4f * (float)i + .09f, -w + 1.4f * (float)i + 1.35f, .10f + .18f * (float)k, .26f + .18f * (float)k, .1f, .70f,
            ink::red * .8f, fF | fT);
        p.slab(K::Metal, -w + 1.4f * (float)i + .5f, -w + 1.4f * (float)i + .95f, .19f + .18f * (float)k, .21f + .18f * (float)k, .70f, .73f,
            ink::chrome, fAll & ~fB); }
    h.solid(-w, w, 0, .92f, .02f, .75f, Surface::Wood);
    p.face(p.of(K::Softwood), -w, w, 1.15f, 2.35f, .02f, ink::pine * .8f);
    for (float x = -w + .14f; x < w - .12f; x += .17f) {
        const float y = 1.9f + g.in(-.05f, .25f), l = g.in(.16f, .42f);
        const int k = g.n(4);
        h.bits.slab(K::Metal, x - .014f, x + .014f, y - l, y, .03f, .045f, k == 1 ? ink::red : k == 2 ? ink::yellow : ink::chrome, fAll & ~fB);
        if (k == 0) { h.bits.disc(h.bits.of(K::Chrome), Vec3(x, y, .05f), Vec3(0, 0, 1), .045f, ink::chrome, 6);
            h.bits.disc(h.bits.of(K::Chrome), Vec3(x, y - l, .05f), Vec3(0, 0, 1), .038f, ink::chrome, 6); }
        if (k == 3) h.bits.slab(K::Ironwork, x - .07f, x + .07f, y - .05f, y, .03f, .07f, ink::iron, fAll & ~fB);
    }
    p.slab(K::Metal, .3f * w - .1f, .3f * w + .1f, .92f, 1.12f, .45f, .85f, ink::blue, fAll);
    p.slab(K::Brushed, .3f * w - .13f, .3f * w + .13f, 1.05f, 1.14f, .85f, .92f, ink::steel, fAll);
    p.pipe(K::Brushed, Vec3(-.6f * w, .92f, .3f), Vec3(-.6f * w, 1.75f, .3f), .035f, ink::steel, 6);
    p.slab(K::Enamel, -.6f * w - .09f, -.6f * w + .09f, 1.55f, 1.85f, .25f, .62f, ink::green, fAll);
    p.pipe(K::Chrome, Vec3(-.6f * w, 1.55f, .55f), Vec3(-.6f * w, 1.3f, .55f), .015f, ink::chrome, 4);
    for (int i = 0; i < 6; ++i) nyshop::bucket(h.bits, g.in(-w + .2f, w - .2f), .92f, g.in(.15f, .4f), .05f, .13f, i % 3 ? ink::steel : ink::red);
}
void chest(Hand h, const Vec3& col) {
    Pen& p = h.bits;
    p.slab(K::Metal, -.42f, .42f, .12f, 1.15f, -.25f, .25f, col, fAll); h.solid(-.42f, .42f, 0, 1.15f, -.25f, .25f, Surface::Metal);
    for (int i = 0; i < 6; ++i) { p.slab(K::Metal, -.40f, .40f, .16f + .16f * (float)i, .30f + .16f * (float)i, .25f, .265f, col * 1.15f, fF | fT);
        p.slab(K::Chrome, -.3f, .3f, .26f + .16f * (float)i, .275f + .16f * (float)i, .265f, .285f, ink::chrome, fAll & ~fB); }
    for (float x : { -.34f, .34f }) for (float z : { -.18f, .18f }) p.pipe(K::Plaster, Vec3(x - .02f, .06f, z), Vec3(x + .02f, .06f, z), .06f,
        ink::black, 6);
}
void engine(Pen p) {
    p.slab(K::Metal, -.28f, .28f, 0, .42f, -.34f, .34f, Vec3(.24f, .22f, .20f), fAll);
    p.slab(K::Enamel, -.2f, .2f, .42f, .56f, -.32f, .32f, ink::red * .7f, fAll);
    p.pipe(K::Ironwork, Vec3(0, .2f, .34f), Vec3(0, .2f, .42f), .16f, ink::iron, 9);
    p.disc(p.of(K::Brushed), Vec3(0, .2f, .42f), Vec3(0, 0, 1), .16f, ink::steel, 9);
    for (int i = 0; i < 4; ++i) {
        p.pipe(K::Metal, Vec3(.26f, .33f, -.24f + .16f * (float)i), Vec3(.40f, .22f, -.24f + .16f * (float)i), .03f, kRust, 4);
        p.pipe(K::Enamel, Vec3(-.05f, .56f, -.24f + .16f * (float)i), Vec3(-.05f, .62f, -.24f + .16f * (float)i), .02f, ink::black, 4); }
    p.ball(K::Ironwork, 0, .05f, -.05f, .2f, .16f, .3f, ink::iron, 4, 7);
}
void liftPosts(Hand h) {
    for (float s : { -1.0f, 1.0f }) {
        h.kit.slab(K::Metal, s * 1.65f - .15f, s * 1.65f + .15f, .035f, 3.6f, -.2f, .2f, ink::blue * 1.2f);
        h.kit.slab(K::Metal, s * 1.65f - .3f, s * 1.65f + .3f, .035f, .07f, -.45f, .45f, ink::blue, fStand);
        h.solid(s * 1.65f - .15f, s * 1.65f + .15f, 0, 3.6f, -.2f, .2f, Surface::Metal);
    }
    h.kit.slab(K::Metal, -1.5f, 1.5f, 3.42f, 3.6f, -.12f, .12f, ink::blue * 1.2f, fAll);
    h.kit.slab(K::Enamel, 1.8f, 2.02f, 1.2f, 1.6f, -.12f, .12f, ink::yellow, fAll);
    for (float s : { -1.0f, 1.0f }) h.kit.floor(K::Plaster, s * 2.15f - .05f, s * 2.15f + .05f, -2.9f, 2.9f, .041f, ink::yellow * .8f);
}
void calendar(Pen p, float x, float y, float z) {
    // a red car by the sea
    p.face(p.of(K::Plaster), x - .2f, x + .2f, y, y + .34f, z, Vec3(.08f, .30f, .42f));
    p.face(p.of(K::Moulded), x - .13f, x + .16f, y + .06f, y + .16f, z + .004f, ink::red);
    p.disc(p.of(K::Moulded), Vec3(x - .1f, y + .26f, z + .004f), Vec3(0, 0, 1), .035f, ink::yellow, 8);
    p.face(p.of(K::Moulded), x - .2f, x + .2f, y - .28f, y, z, ink::white);
    for (int i = 0; i < 31; ++i) p.face(p.of(K::Plaster), x + .16f - .052f * (float)(i % 7) - .018f, x + .16f - .052f * (float)(i % 7) + .018f,
        y - .08f - .042f * (float)(i / 7) - .012f, y - .08f - .042f * (float)(i / 7) + .012f, z + .004f,
        i % 7 == 6 ? ink::red : i < 25 ? ink::iron : ink::stone);
}
// A corner walled off with glass above a counter's height.
void office(Hand h, float wide, float deep, const Vec3& frame, float side) {
    // Its back and one side are the building's; the frame is at the middle of its back.
    const Coat c{ K::Moulded, frame }, in{ K::Moulded, ink::cream * .85f };
    const float w = .5f * wide;
    const Way door{ side > 0 ? -w + .25f : w - 1.35f, side > 0 ? -w + 1.35f : w - .25f, .03f, 2.25f }, pane{
        side > 0 ? -w + 1.6f : -w + .3f, side > 0 ? w - .3f : w - 1.6f, 1.05f, 2.25f };
    wallAt(h.kit, -w, w, 0, 2.7f, deep - .12f, deep, side > 0 ? std::vector<Way>{ door, pane } : std::vector<Way>{ pane, door }, c, in,
        Surface::Wood);
    flank(h.kit, side, side * w, -deep + .12f, 0, 0, 2.7f, .12f, { { -deep + .9f, -.8f, 1.05f, 2.25f } }, c, in, Surface::Wood);
    h.kit.slab(K::Plaster, -w, w, 2.7f, 2.8f, 0, deep, frame * .8f, fAll); h.solid(-w, w, 2.62f, 2.84f, 0, deep, Surface::Wood);
    h.kit.floor(K::Plaster, -w, w, 0, deep - .1f, .045f, Vec3(.24f, .28f, .26f));
    // A desk with its papers, a chair, a kettle, a strip light.
    h.kit.slab(K::Wood, -.8f, .8f, .70f, .75f, .95f, 1.65f, ink::oak, fAll);
    for (float x : { -.75f, .35f }) h.kit.slab(K::Brushed, x, x + .4f, .04f, .70f, 1.0f, 1.6f, ink::steel * .7f);
    h.solid(-.8f, .8f, 0, .75f, .95f, 1.65f, Surface::Wood);
    Dice g(77);
    for (int i = 0; i < 9; ++i) { const float x = g.in(-.65f, .6f), z = g.in(1.05f, 1.45f);
        h.bits.slab(K::Moulded, x, x + .15f, .75f, .76f + .004f * (float)i, z, z + .19f, i % 4 == 0 ? ink::yellow : ink::white); }
    h.bits.slab(K::Plaster, .42f, .72f, .76f, 1.05f, 1.1f, 1.3f, ink::iron, fAll);
    h.bits.face(h.bits.glow(), .45f, .69f, .80f, 1.02f, 1.095f, Vec3(.10f, .34f, .16f), -1);
    nyshop::chair(h.kit.in(0, .04f, .55f), ink::walnut, false); h.seat(0, 0, .6f, 0, 1, "Sit at the desk");
    calendar(h.bits, -.55f, 1.65f, .02f); nyshop::clock(h.bits, .55f, 2.1f, .02f, .16f);
    for (int i = 0; i < 6; ++i) h.bits.face(h.bits.of(K::Plaster), .15f + .16f * (float)(i % 3), .28f + .16f * (float)(i % 3),
        1.45f + .22f * (float)(i / 3), 1.63f + .22f * (float)(i / 3), .02f, i & 1 ? ink::white : Vec3(.62f, .56f, .3f));
    hangingTube(h, 0, 2.68f, .5f * deep, 1.2f, true, 45);
}
}

void garage(Hand h) {
    const Coat out{ K::Brick, Vec3(.40f, .20f, .15f) };
    shed(h, { { -9.6f, -5.4f, .02f, 4.1f }, { -3.9f, .3f, .02f, 4.1f }, { 2.0f, 3.2f, .02f, 2.4f }, { 5.2f, 9.4f, .02f, 4.1f } }, { { 5.4f, 6.8f,
                .02f, 2.4f } }, out, Vec3(.10f, .22f, .30f));
    Pen &t = h.trim, &k = h.kit;
    for (float x : { -7.5f, -1.8f, 7.3f }) roller(t, x - 2.05f, x + 2.05f, 3.35f, 4.1f, kFront, ink::steel);
    board(t, "DUARTE BROS GARAGE", 0, 5.15f, kFront, 15.0f, 1.35f, Vec3(.06f, .15f, .32f), ink::yellow,
        "LIFTS - PIT - TOWING - ALL MAKES - SINCE 1974");
    t.slab(K::Brick, -kHalf, kHalf, kHigh, kHigh + .7f, kFront - .3f, kFront, out.col);
    t.slab(K::BoardConcrete, -kHalf - .05f, kHalf + .05f, kHigh + .7f, kHigh + .82f, kFront - .36f, kFront + .06f, kConcrete, fAll);
    for (float x : { -4.65f, 1.15f, 4.4f }) letters(t, x > 2 ? "OFFICE" : x > 0 ? "BRAKES" : "OIL", x, 2.75f, kFront + .015f, .34f, 1.3f,
        ink::cream);
    h.room(-kHalf + .3f, kHalf - .3f, 0, kHigh - .55f, kBack + .3f, kFront - .3f, "Duarte Bros Garage", .30f, .45f);
    // First bay: a taxi up on the lift, somebody's trolley of tools below. The second bay's
    // lift goes up and down: its posts are here, the rest is in QueensRepairRides.
    Hand a = h.in(-7.5f, 0, -13.0f), b = h.in(-1.8f, 0, -13.0f);
    liftPosts(a); liftPosts(b);
    parked(a, 0, 0, PI, nystreet::Car::Taxi, ink::yellow, 1.72f, false); a.solid(-.95f, .95f, 2.0f, 3.2f, -2.4f, 2.4f, Surface::ThinMetal);
    for (float s : { -1.0f, 1.0f }) for (float z : { -1.1f, 1.1f }) {
        a.kit.pipe(K::Metal, Vec3(s * 1.55f, 1.85f, 0), Vec3(s * .6f, 1.85f, z), .055f, ink::blue, 5);
        a.kit.slab(K::Metal, s * 1.65f - .2f, s * 1.65f + .2f, 1.7f, 2.05f, -.24f, .24f, ink::blue, fAll); }
    // the oil drain
    a.kit.turnedOn(K::Metal, .4f, .035f, .6f, { { .22f, 0 }, { .04f, .06f }, { .035f, 1.25f }, { .28f, 1.45f }, { .26f, 1.45f }, { 0, 1.35f } },
        ink::red, 9);
    a.solid(.2f, .6f, 0, 1.4f, .4f, .8f, Surface::Metal);
    // Third bay: two ramps a car drives up on, high enough to stand between them under it.
    Hand r = h.in(7.3f, 0, -12.6f);
    for (float s : { -1.0f, 1.0f }) {
        r.kit.slab(K::Pavement, s * .82f - .27f, s * .82f + .27f, .035f, 1.2f, -3.0f, 2.6f, kConcrete);
        r.solid(s * .82f - .27f, s * .82f + .27f, 0, 1.2f, -3.0f, 2.6f);
        r.kit.sheet(r.kit.of(K::Pavement), Vec3(0, 1, .4f), Vec3(s * .82f - .27f, 1.2f, 2.6f), Vec3(s * .82f + .27f, 1.2f, 2.6f),
            Vec3(s * .82f + .27f, .036f, 5.4f), Vec3(s * .82f - .27f, .036f, 5.4f), kConcrete);
        for (float e : { -.27f, .27f }) {
            nymesh::tri(r.kit.of(K::Pavement), r.f.x * e, r.at(s * .82f + e, .035f, 2.6f), r.at(s * .82f + e, .035f, 5.4f),
                r.at(s * .82f + e, 1.2f, 2.6f), kConcrete * .8f);
            r.kit.slab(K::Moulded, s * .82f + e * .9f - .025f, s * .82f + e * .9f + .025f, 1.2f, 1.205f, -3.0f, 2.6f, ink::yellow, fT); }
        for (int i = 0; i < 3; ++i) r.solid(s * .82f - .27f, s * .82f + .27f, 0, .95f - .32f * (float)i, 2.6f, 3.3f + .85f * (float)i);
        r.kit.slab(r.kit.glow(), s * .53f - .012f, s * .53f + .012f, .5f, .58f, -2.0f, 1.6f, kCool * .8f, fAll);
    }
    parked(r, 0, -.2f, PI, nystreet::Car::Van, Vec3(.60f, .60f, .59f), 1.2f, false); r.solid(-1, 1, 1.98f, 3.2f, -2.9f, 2.5f, Surface::ThinMetal);
    r.look(0, 0, 3.9f, "The pit. Mind your head and count your spanners");
    // The hoist with an engine on its hook, by the back.
    Hand e = h.in(-4.7f, 0, -19.0f, 1);
    for (float s : { -.45f, .45f }) e.kit.slab(K::Metal, s - .05f, s + .05f, .08f, .18f, -.8f, 1.1f, ink::orange, fAll);
    e.kit.slab(K::Metal, -.5f, .5f, .08f, .18f, -.9f, -.75f, ink::orange, fAll);
    e.kit.pipe(K::Metal, Vec3(0, .15f, -.8f), Vec3(0, 1.7f, -.7f), .07f, ink::orange, 6);
    e.kit.pipe(K::Metal, Vec3(0, 1.65f, -.75f), Vec3(0, 2.15f, .7f), .06f, ink::orange, 6);
    e.kit.pipe(K::Chrome, Vec3(0, .9f, -.72f), Vec3(0, 1.85f, -.1f), .04f, ink::chrome, 6);
    e.kit.pipe(K::Ironwork, Vec3(0, 2.13f, .65f), Vec3(0, 1.45f, .65f), .012f, ink::iron, 3); engine(e.kit.in(0, .85f, .65f));
    e.solid(-.5f, .5f, 0, 2.0f, -.9f, 1.1f, Surface::Metal);
    e.look(1.4f, 0, .6f, "Two hundred kilos of someone's holiday money");
    Dice g(412);
    bench(h.in(-6.6f, 0, kBack + .3f), g, 6.6f, kPlank * .7f); bench(h.in(.6f, 0, kBack + .3f), g, 4.2f, kPlank * .7f);
    chest(h.in(-4.55f, 0, -9.8f, 1), ink::red); chest(h.in(1.4f, 0, -15.0f, 3), ink::blue); chest(h.in(-10.2f, 0, -9.0f, 1), ink::red);
    office(h.in(8.9f, 0, kBack + .3f), 3.6f, 3.2f, Vec3(.38f, .46f, .42f), -1);
    // Parts over a counter; the tow truck's jobs are given out here too.
    nyshop::shelves(h.kit.in(3.3f, 0, kBack + .3f), g, 1.0f, { 2.2f, .4f, 5, ink::steel, K::Brushed, .1f, true, false }, nyshop::Stock::Cans,
        nyshop::Stock::Packs);
    for (int i = 0; i < 4; ++i) { barrelDrum(k, -10.2f, .035f, -11.2f - .68f * (float)i, i == 2 ? ink::red : ink::blue);
        tyreStack(k, 10.2f, -7.3f - .74f * (float)i, 4 + i % 3); }
    h.solid(-10.5f, -9.9f, 0, .9f, -13.6f, -10.9f, Surface::Metal); h.solid(9.85f, 10.55f, 0, 1.3f, -9.9f, -6.95f, Surface::Metal);
    k.pipe(K::Enamel, Vec3(-10.35f, .55f, -16.4f), Vec3(-10.35f, .55f, -14.9f), .3f, ink::red, 10);
    k.disc(k.of(K::Enamel), Vec3(-10.35f, .55f, -14.9f), Vec3(0, 0, 1), .3f, ink::red, 10);
    k.slab(K::Ironwork, -10.5f, -10.1f, .85f, 1.15f, -16.0f, -15.4f, ink::iron, fAll);
    h.solid(-10.65f, -10.05f, 0, 1.15f, -16.4f, -14.9f, Surface::Metal);
    for (float z : { -8.0f, -16.5f }) for (float x : { -7.5f, -1.8f, 7.3f }) hangingTube(h, x, kHigh - .95f, z, 2.4f, false,
        z > -10 && x > -3 && x < 0 ? 0.0f : 105.0f);
    // On the walls: tyres, belts, number plates, a dart board, licences.
    { Pen q = beside(h.bits, 1, -kHalf + .3f); tyreWall(q, 6.0f, 9.4f, 2.3f, 2, .02f, .31f);
        for (int i = 0; i < 9; ++i) q.disc(q.of(K::Plaster), Vec3(17.2f + .28f * (float)i, 2.2f + .12f * (float)(i % 3), .03f), Vec3(0, 0, 1),
            .22f, i & 1 ? ink::black : ink::black * 2, 10); }
    { Pen q = beside(h.bits, -1, kHalf - .3f);
        for (int i = 0; i < 14; ++i) { const float x = -17.6f + .42f * (float)(i % 7), y = 2.3f + .24f * (float)(i / 7);
            q.face(q.of(K::Enamel), x - .17f, x + .17f, y - .085f, y + .085f, .02f, i % 3 == 0 ? ink::orange : i % 3 == 1 ? ink::white : Vec3(.08f,
                .2f, .42f)); q.face(q.of(K::Moulded), x - .12f, x + .12f, y - .04f, y + .03f, .025f, i % 3 == 2 ? ink::yellow : ink::black);
        } nyshop::clock(q, -10.5f, 3.4f, .02f, .32f); }
    place(h.s.out, NyUse::Work, h.at(2.6f, 0, -6.6f), "Duarte Bros: drive the tow truck", h.yaw(0, -1), (int)JobKind::Tow);
    k.slab(K::Wood, 1.7f, 3.9f, .04f, 1.0f, -8.9f, -8.3f, Vec3(.10f, .22f, .30f));
    k.slab(K::Wood, 1.65f, 3.95f, 1.0f, 1.05f, -8.95f, -8.2f, ink::steel, fAll); h.solid(1.65f, 3.95f, 0, 1.05f, -8.95f, -8.2f, Surface::Wood);
    nyshop::till(k, 3.2f, 1.05f, -8.6f, ink::iron); letters(k, "PARTS & KEYS", 2.8f, .58f, -8.29f, .2f, 1.8f, ink::cream);
    place(h.s.out, NyUse::Shop, h.at(3.45f, 0, -7.4f), "Duarte Bros parts counter", h.yaw(0, -1), (int)ShopKind::Hardware);
    // The forecourt: one waiting, one that will not start, tyres, a sandwich board.
    parked(h, -7.6f, -1.9f, HALF_PI, nystreet::Car::Saloon, Vec3(.23f, .03f, .025f));
    parked(h, 7.4f, -1.9f, -HALF_PI, nystreet::Car::Pickup, Vec3(.10f, .16f, .12f));
    tyreStack(k, 4.35f, -3.9f, 6); h.solid(4.0f, 4.7f, 0, 1.25f, -4.25f, -3.55f); Pen s = k.in(1.1f, 0, -1.3f);
    for (float q : { 1.0f, -1.0f }) s.sheet(s.of(K::Wood), Vec3(0, .2f, q), Vec3(-.35f, 0, q * .3f), Vec3(.35f, 0, q * .3f), Vec3(.3f, 1.1f, 0),
        Vec3(-.3f, 1.1f, 0), ink::yellow, true);
    h.look(1.1f, 0, .3f, "Oil change 29. Honest opinion free");
    h.street(0, 4.4f, kFront + 1.0f, kWarm, 170, 14);
}

void bodyShop(Hand h) {
    const Coat out{ K::Plaster, Vec3(.50f, .12f, .10f) };
    shed(h, { { -9.4f, -5.2f, .02f, 4.1f }, { -2.7f, 1.5f, .02f, 4.1f }, { 6.2f, 7.5f, .02f, 2.4f } }, { { -8.6f, -7.2f, .02f, 2.4f } }, out,
        Vec3(.20f, .20f, .22f));
    Pen &t = h.trim, &k = h.kit;
    for (float x : { -7.3f, -.6f }) roller(t, x - 2.05f, x + 2.05f, 3.4f, 4.1f, kFront, ink::steel);
    t.face(t.of(K::Metal), 8.0f, 10.3f, .9f, 2.4f, kFront + .02f, kPane); t.face(t.of(K::Metal), 2.4f, 5.6f, .9f, 2.4f, kFront + .02f, kPane);
    // Flames along the front, painted by whoever paints them on bonnets inside.
    uint32_t seed = 8181;
    for (int c = 0; c < 3; ++c) for (int i = 0; i < 26; ++i) {
        const float x = -10.8f + .84f * (float)i, w = .55f - .13f * (float)c, y1 = .9f + (i % 2 ? .55f : .2f) + pick(seed, 0, .3f) - .22f *
            (float)c;
        if (x > -9.9f - w && x < 2.1f && !(x > -4.9f && x < -3.1f)) continue;
        if (x > 5.7f && x < 8) continue;
        nymesh::tri(t.of(K::Plaster), h.f.z, h.at(x - w, .05f, kFront + .025f + .006f * (float)c),
            h.at(x + w, .05f, kFront + .025f + .006f * (float)c), h.at(x + pick(seed, -.3f, .3f), std::min(y1, .88f),
            kFront + .025f + .006f * (float)c), c == 0 ? ink::red * 1.1f : c == 1 ? ink::orange : ink::yellow);
    }
    board(t, "MANCINI & LIM", 0, 5.2f, kFront, 13.5f, 1.3f, ink::black * 2, ink::orange, "PAINT - BODY - DENTS - AIRBRUSH - SMALL MIRACLES");
    t.slab(K::Plaster, -kHalf, kHalf, kHigh, kHigh + .6f, kFront - .3f, kFront, out.col * .8f);
    h.room(-kHalf + .3f, kHalf - .3f, 0, kHigh - .55f, kBack + .3f, kFront - .3f, "Mancini & Lim, paint and body", .28f, .45f);
    // The booth: white inside, lit like an operating theatre, filters in its back wall.
    Hand b = h.in(3.0f, 0, kBack + .5f);
    const Coat steel{ K::Metal, Vec3(.40f, .42f, .44f) }, white{ K::Plaster, ink::white };
    wallAt(k, -.6f, 6.6f, 0, 3.6f, kBack + 8.9f, kBack + 9.0f, { { .8f, 5.2f, .02f, 3.0f } }, steel, white, Surface::Metal);
    for (float s : { -1.0f, 1.0f }) flank(b.kit, s, s * 3.6f, -8.4f, 0, 0, 3.6f, .1f, { { -6.8f, -5.0f, 1.1f, 2.3f } }, steel, white,
        Surface::Metal);
    b.kit.slab(K::Metal, -3.6f, 3.6f, 3.6f, 3.7f, 0, 8.5f, steel.col, fAll); b.solid(-3.6f, 3.6f, 3.6f, 3.7f, 0, 8.5f, Surface::Metal);
    b.kit.floor(K::Plaster, -3.5f, 3.5f, .3f, 8.4f, .05f, Vec3(.46f, .46f, .45f));
    b.kit.floor(K::Plaster, -3.5f, 3.5f, .3f, 8.4f, 3.59f, ink::white, true);
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 3; ++j) b.kit.slab(K::Plaster, -3.3f + 1.12f * (float)i, -2.3f + 1.12f * (float)i,
        .3f + 1.0f * (float)j, 1.2f + 1.0f * (float)j, .02f, .08f, i + j & 1 ? Vec3(.52f, .54f, .46f) : Vec3(.60f, .48f, .40f), fAll & ~fB);
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 4; ++i) b.kit.slab(b.kit.glow(), s * 3.42f - .02f, s * 3.42f + .02f, .5f, 2.9f,
        .8f + 2.35f * (float)i, .92f + 2.35f * (float)i, kCool, fAll);
    b.lamp(0, 3.3f, 4.3f, kCool, 170, 11);
    parked(b, 0, 4.2f, 0, nystreet::Car::Saloon, Vec3(.08f, .36f, .40f), .05f); // half turquoise, its glass papered over
    for (float s : { -1.0f, 1.0f }) b.kit.sheet(b.kit.of(K::Plaster), Vec3(s, .6f, 0), Vec3(s * .87f, .97f, 5.0f), Vec3(s * .87f, .97f, 2.7f),
        Vec3(s * .68f, 1.48f, 3.2f), Vec3(s * .68f, 1.48f, 4.5f), ink::card);
    b.look(0, 0, 7.6f, "Two coats down, one to go. Do not breathe");
    k.pipe(K::Brushed, Vec3(.8f, 3.6f, kBack + 2), Vec3(.8f, kHigh + 1.6f, kBack + 2), .32f, ink::steel, 9);
    k.slab(K::Enamel, 1.0f, 5.0f, 3.0f, 3.12f, kBack + 9.0f, kBack + 9.3f, ink::yellow, fAll);
    letters(k, "SPRAY BOOTH - MASKS ON", 3.0f, 3.36f, kBack + 9.015f, .22f, 4.8f, ink::red);
    // On the floor: a wing off, primer on; a bonnet with an eagle nobody asked for; panels on their rack.
    parked(h, -7.3f, -12.2f, PI, nystreet::Car::Estate, Vec3(.38f, .38f, .37f));
    parked(h, -.7f, -9.6f, PI, nystreet::Car::Saloon, Vec3(.40f, .08f, .30f));
    Hand rack = h.in(-9.9f, 0, -18.0f, 1);
    for (int i = 0; i < 6; ++i) { const float x = -1.8f + .72f * (float)i;
        const Vec3 c = i % 3 == 0 ? ink::red : i % 3 == 1 ? Vec3(.44f, .44f, .43f) : ink::sky;
        rack.kit.sheet(rack.kit.of(K::Metal), Vec3(.35f, 0, 1), Vec3(x, 1.5f, .1f), Vec3(x + .55f, 1.5f, .35f), Vec3(x + .5f, 2.6f, .33f),
            Vec3(x + .05f, 2.7f, .12f), c, true);
        rack.kit.pipe(K::Ironwork, Vec3(x + .28f, 2.65f, .22f), Vec3(x + .28f, 3.0f, .22f), .01f, ink::iron, 3); }
    rack.kit.pipe(K::Ironwork, Vec3(-2.0f, 3.0f, .22f), Vec3(2.2f, 3.0f, .22f), .03f, ink::iron, 5);
    for (float x : { -2.0f, 2.2f }) rack.kit.pipe(K::Ironwork, Vec3(x, 0, .22f), Vec3(x, 3.0f, .22f), .03f, ink::iron, 5);
    for (int i = 0; i < 5; ++i) rack.kit.slab(K::Metal, -1.7f + .75f * (float)i, -1.62f + .75f * (float)i, .04f, .95f, .05f, .85f,
        i & 1 ? ink::blue : Vec3(.44f, .44f, .43f)); rack.solid(-2.0f, 2.2f, 0, 1.0f, 0, .85f, Surface::ThinMetal);
    Dice g(619);
    nyshop::shelves(h.bits.in(-3.8f, 0, kBack + .3f), g, 5.2f, { 2.3f, .42f, 5, ink::steel, K::Brushed, .1f, true, false }, nyshop::Stock::Paint,
        nyshop::Stock::Paint);
    k.slab(K::Planks, -4.6f, -2.2f, .84f, .90f, -18.9f, -18.1f, kPlank, fAll);
    for (float x : { -4.5f, -2.4f }) k.slab(K::Planks, x, x + .1f, .04f, .84f, -18.8f, -18.2f, kPlank * .7f);
    h.solid(-4.6f, -2.2f, 0, .9f, -18.9f, -18.1f, Surface::Wood);
    for (int i = 0; i < 9; ++i) h.bits.turnedOn(K::Metal, -4.4f + .25f * (float)i, .90f, -18.5f + .16f * (float)(i % 2), { { .085f, 0 }, { .085f,
                .17f }, { .07f, .16f }, { 0, .15f } }, i % 3 == 0 ? ink::steel : nystreet::ink::white * (.4f + .07f * (float)i), 8);
    // Every colour they ever mixed, in a fan on the wall; a mural.
    { Pen q = beside(h.bits, -1, kHalf - .3f);
      for (int i = 0; i < 12; ++i) for (int j = 0; j < 6; ++j) { const float a = TWO_PI * (float)i / 12.0f, v = .25f + .12f * (float)j;
          const Vec3 c(.08f + v * .5f * (1 + std::cos(a)), .08f + v * .5f * (1 + std::cos(a - 2.09f)), .08f + v * .5f * (1 + std::cos(a + 2.09f)));
          q.slab(K::Metal, -9.6f + .26f * (float)i, -9.38f + .26f * (float)i, 1.5f + .2f * (float)j, 1.67f + .2f * (float)j, 0, .03f, c * .8f,
              fAll & ~fB); }
      letters(q, "PICK ONE", -8.1f, 2.95f, .02f, .24f, 3, ink::orange); }
    { Pen q = beside(k, 1, -kHalf + .3f); q.face(q.of(K::Plaster), 6.0f, 11.6f, 1.5f, 4.4f, .02f, Vec3(.06f, .08f, .20f));
        q.disc(q.of(K::Moulded), Vec3(10.1f, 3.4f, .03f), Vec3(0, 0, 1), .65f, ink::cream, 16);
      for (int i = 0; i < 7; ++i) { const float x = 6.0f + .8f * (float)i;
          q.face(q.of(K::Plaster), x + .04f, x + .72f, 1.5f, 2.1f + .28f * (float)((i * 3) % 5), .028f + .001f * (float)i, Vec3(.12f, .10f, .26f));
      }
      q.sheet(q.of(K::Plaster), Vec3(0, 0, 1), Vec3(6.0f, 1.5f, .045f), Vec3(11.6f, 1.5f, .045f), Vec3(11.6f, 1.75f, .045f),
          Vec3(6.0f, 2.0f, .045f), ink::pink * .8f); }
    chest(h.in(1.9f, 0, -6.4f, 3), ink::black * 3);
    for (int i = 0; i < 3; ++i) barrelDrum(k, 10.1f, .035f, -6.0f - .7f * (float)i, i ? ink::steel : ink::red);
    h.solid(9.8f, 10.4f, 0, .9f, -7.7f, -5.7f, Surface::Metal);
    k.pipe(K::Metal, Vec3(8.6f, .6f, -21.6f), Vec3(10.3f, .6f, -21.6f), .32f, ink::blue, 10);
    for (float x : { 8.6f, 10.3f }) k.disc(k.of(K::Metal), Vec3(x, .6f, -21.6f), Vec3(x > 9 ? 1.0f : -1.0f, 0, 0), .32f, ink::blue, 10);
    k.slab(K::Ironwork, 9.0f, 9.7f, .92f, 1.3f, -21.8f, -21.4f, ink::iron, fAll); h.solid(8.6f, 10.3f, 0, 1.3f, -21.95f, -21.25f, Surface::Metal);
    k.slab(K::SignBoard, 5.6f, 8.4f, .04f, 1.0f, -9.4f, -8.8f, ink::black * 3);
    k.slab(K::Wood, 5.55f, 8.45f, 1.0f, 1.06f, -9.45f, -8.7f, ink::orange, fAll); h.solid(5.55f, 8.45f, 0, 1.06f, -9.45f, -8.7f, Surface::Wood);
    nyshop::till(k, 7.8f, 1.06f, -9.1f, ink::iron);
    place(h.s.out, NyUse::Shop, h.at(6.8f, 0, -7.9f), "Mancini & Lim, paint by the pint", h.yaw(0, -1), (int)ShopKind::Hardware);
    k.slab(K::Plaster, 8.5f, 10.4f, .3f, .45f, -10.8f, -10.2f, ink::wine, fAll);
    for (float x : { 8.6f, 10.2f }) k.slab(K::Ironwork, x, x + .08f, .04f, .3f, -10.7f, -10.3f, ink::iron);
    h.seat(9.4f, 0, -9.9f, 0, 1, "Wait for the estimate"); h.solid(8.5f, 10.4f, 0, .45f, -10.8f, -10.2f, Surface::Wood);
    for (float z : { -7.6f, -17.0f }) for (float x : { -7.4f, -1.6f }) hangingTube(h, x, kHigh - .95f, z, 2.4f, false, 105.0f);
    hangingTube(h, 7.4f, kHigh - .95f, -7.6f, 2.4f, false, 105.0f);
    wreck(h, 7.6f, 0, -2.0f, HALF_PI, .92f, Vec3(.40f, .30f, .10f), 5150); h.solid(5.3f, 9.9f, 0, 1.3f, -2.9f, -1.1f, Surface::ThinMetal);
    parked(h, -7.0f, -1.9f, HALF_PI, nystreet::Car::Saloon, Vec3(.70f, .30f, .04f));
    h.street(0, 4.4f, kFront + 1.0f, kWarm, 170, 14);
}
}}} // namespace pm::queenspart::works
