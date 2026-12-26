// NyVenueRoof.cpp - The High Tank: a bar on a roof, reached by a lift from a narrow lobby.
// A room of dark wood with one glass side, then the open air: lamps on wires, a fire,
// planks, plants in barrels, and the water tank it is named for on its iron legs above.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float F = 24.0f, kFrontV = .4f, kPent = 14.4f, kInnerV = 14.8f, kInnerB = 21.3f, kTop = F + 3.35f;
const Vec3 kSmoke(.10f, .11f, .12f), kPlank(.36f, .24f, .14f), kPlum(.24f, .07f, .16f), kSlateGreen(.10f, .17f, .15f), kCopper(.50f, .24f, .11f);
const Vec3 kFire(5.4f, F + .52f, 5.2f), kTank(7.2f, F + 7.2f, 18.6f);
struct Wire { float v; float sag; };
const Wire kWires[5] = { { 1.9f, .35f }, { 4.4f, .45f }, { 6.9f, .40f }, { 9.4f, .45f }, { 11.9f, .35f } };
const float kPoleY = F + 3.7f;

void lobby(VenueHouse& w, int room, const Box3& car) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    const Face d = w.stand(7.4f, kFoot, 3.4f, kToLeft);
    buffet(w, d, -1.0f, 1.0f, 1.12f, .55f, K::Wood, kWalnut * 1.3f, kBlack, 3);
    w.person(d, 0, -1.0f, Act::Work, "running a pencil down the list");
    w.person(d, .3f, .8f, Act::Stand, "sure that his name is on it", true);
    look(w, d, -.4f, .8f, "The list. You are not on it. Go up anyway");
    ropeLine(w, { w.h.at(5.6f, kFoot, 1.7f), w.h.at(5.6f, kFoot, 5.8f) }, kRed);
    for (int i = 0; i < 3; ++i)
        w.person(4.9f, kFoot, 2.0f + 1.0f * (float)i, kToBack, Act::Stand, i ? "queueing for the lift" : "fixing her lipstick in the dark");
    bankette(w, shifted(l, w.x(room, 3, 4.0f), .05f), -1.5f, 1.5f, kPlum, 1.2f);
    w.person(shifted(l, w.x(room, 3, 4.0f), .05f), .7f, .3f, Act::Sit, "waiting for somebody who is late");
    painting(w.h, l, w.x(room, 3, 4.0f), 1.7f, 2.6f, 1.2f, Picture::Harbour, kBrass);
    for (float v : { 2.6f, 6.8f }) globe(w, 5.2f, 4.1f, v, .2f, 70, .8f);
    for (float v : { 6.4f, 7.4f }) sconce(w.h, r, w.x(room, 1, v), 1.9f, .28f, Light::Globe);
    shrub(w, w.h.at(9.4f, kFoot, 1.5f), 1.7f, .28f, kBlack * 2, kLeafCol);
    shrub(w, w.h.at(9.4f, kFoot, 8.2f), 1.5f, .26f, kBlack * 2, kLeafCol);
    signOver(w, b, w.x(room, 2, 7.6f), 3.1f, .22f, "ROOF 24", kSmoke, kNeonGold, true);
    w.h.lamp(w.h.at(.5f * (car.u0 + car.u1), car.y0 + 2.1f, .5f * (car.v0 + car.v1)), 40, 6);
}
void lounge(VenueHouse& w, int room, const Box3& car) {
    const Face l = w.wallOf(room, 3), b = w.wallOf(room, 2);
    const Face c = w.stand(3.6f, F, kInnerV + 3.2f, kToRight);     // the bar stands off the left wall, its bottles on it
    BarLook k;
    k.body = kWalnut * 1.4f; k.top = kCopper; k.seat = kPlum * 1.6f; k.stools = 6; k.taps = 2; k.shelves = .8f;
    barCounter(w, c, -2.5f, 2.5f, k, "shaking something with an egg in it");
    serve(w, c, 1.9f, .95f, NyUse::Shop, (int)ShopKind::Bar, "The High Tank");
    for (int i = 0; i < 2; ++i) {
        const Face s = w.stand(8.6f, F, kInnerV + 1.2f + 2.0f * (float)i, kToLeft);
        chair(w.thing(s), s, Seat::Club, i & 1 ? kPlum * 1.5f : kLeather * 1.4f);
        solidOn(w.s, s, -.36f, .36f, 0, .42f, -.38f, .28f, Surface::Default);
        const Vec3 t = s.at(0, 0, .85f);
        roundTable(w.thing(s), t, .28f, kBlack * 2, false);
        glassAt(w.of3(t, K::Metal), t + kUp * .75f + s.r * .08f, .14f, i & 1 ? kCopper : Vec3(.40f, .06f, .08f));
        w.person(s, 0, .06f, Act::Sit, i == 0 ? "telling the story of his boat" : i == 1 ? "having heard it" : "watching the ice melt");
    }
    piano(w, w.stand(9.55f, F, kInnerB - 1.2f, kToLeft), false);
    (void)l;
    signOver(w, b, w.x(room, 2, 7.35f), 2.85f, .16f, "DOWN", kSmoke, kNeonGold, true);
    for (float u : { 5.2f, 8.4f }) for (float v : { kInnerV + 1.5f, kInnerV + 4.6f }) pendant(w.h, w.h.at(u, kTop, v), .75f, .22f, Light::Globe, 55);
    for (float v : { -1.6f, 0.0f, 1.6f }) {
        const Vec3 p = c.at(v, 2.1f, -.25f);
        lathe(w.of3(p, K::Metal), p, { { .16f, 0 }, { .13f, .05f }, { .04f, .20f } }, kCopper, 12);
        beam(w.of3(p, K::Enamel), p + kUp * .2f, p + kUp * 1.25f, .007f, kBlack);
        ball(w.h.things.at(p).glow, p + kUp * .01f, Vec3(.05f, .05f, .05f), kWarm, 4, 7);
    }
    w.h.lamp(w.h.at(.5f * (car.u0 + car.u1), car.y0 + 2.1f, .5f * (car.v0 + car.v1)), 40, 6);
}
void planter(VenueHouse& w, float u, float v, float half, bool alongU, uint32_t seed) {
    const Face f = w.stand(u, F, v, alongU ? kToFront : kToRight);
    NyPart& q = w.thing(f);
    for (int i = 0; i < 3; ++i)
        crate(q.of(K::Planks), f, -half, half, .04f + .17f * (float)i, .19f + .17f * (float)i, -.22f, .22f, kPlank * (1 - .08f * (float)(i % 2)), 0);
    Dice g(seed);
    Mesh& m = q.of(K::Grass);
    for (float x = -half + .12f; x < half - .08f; x += .16f) {     // lavender and grasses, higher where nobody trims them
        const float h = g.in(.35f, .8f);
        for (int k = 0; k < 4; ++k) {
            const Vec3 o = f.at(x + g.in(-.05f, .05f), .53f, g.in(-.14f, .14f)),
                       t = o + f.r * g.in(-.16f, .16f) + f.n * g.in(-.14f, .14f) + kUp * (h * g.in(.7f, 1.0f));
            const Vec3 s = (k & 1 ? f.r : f.n) * .018f, n = k & 1 ? f.n : f.r;
            for (float e : { 1.0f, -1.0f }) tri(m, n * e, o - s, o + s, t, kLeafCol * g.in(.55f, 1.0f));
            if (k == 0 && g.chance(.6f)) ball(q.of(K::Plaster), t, Vec3(.022f, .05f, .022f), Vec3(.42f, .30f, .62f), 3, 5);
        }
    }
    solidOn(w.s, f, -half, half, 0, .53f, -.22f, .22f);
}
void terrace(VenueHouse& w) {
    const float W = w.s.plan.w;
    // Boards over the roofing, laid along the front; round it a wall and glass on the wall.
    Mesh& d = w.h.form(5, 7).of(K::Wood);
    for (int i = 0; i < 28; ++i) {
        const float v = .95f + .47f * (float)i;
        facing(d, kUp, w.h.at(.45f, F + .02f, v), w.h.at(W - .45f, F + .02f, v), w.h.at(W - .45f, F + .02f, v + .45f),
               w.h.at(.45f, F + .02f, v + .45f), kPlank * (1 - .1f * (float)(i * 5 % 3)));
    }
    flat(w.h, w.h.form(5, 7).of(K::Plaster), 0, W, kFrontV, kPent, F, true, kSmoke);
    const Vec3 cap = kLime * .9f;
    const Box3 walls_[3] = { { 0, W, F, F + .62f, kFrontV, .85f }, { 0, .4f, F, F + .62f, .85f, kPent }, { W - .4f, W, F, F + .62f, .85f, kPent } };
    for (int i = 0; i < 3; ++i) {
        const Box3& b = walls_[i];
        w.s.box(w.s.of(K::Brick), b.u0, b.u1, b.y0, b.y1, b.v0, b.v1, kBrickDark, &cap);
        w.s.solid(b.u0, b.u1, b.y0, F + 1.35f, b.v0, b.v1, Surface::Glass);
        const Face f = i == 0 ? w.stand(.5f * W, F, .62f, kToFront) : w.stand(i == 1 ? .2f : W - .2f, F, 7.6f, i == 1 ? kToRight : kToLeft);
        const float h = i == 0 ? .5f * W - .15f : 6.6f;
        for (float x = -h; x <= h + .01f; x += h / 4)
            crate(w.of3(f.at(x, 0, 0), K::Metal), f, x - .02f, x + .02f, .62f, 1.35f, -.02f, .02f, kSmoke * 2, kNoFoot);
        crate(w.of3(f.o, K::Metal), f, -h, h, 1.32f, 1.36f, -.03f, .03f, kSmoke * 2, 0);
    }
    for (const Wire& k : kWires)
        for (float u : { .55f, W - .55f }) {
            const Vec3 o = w.h.at(u, F, k.v);
            rod(w.of3(o, K::Metal), o, w.h.at(u, kPoleY + .1f, k.v), .035f, .028f, kSmoke * 1.6f, 8);
            w.s.solid(u - .04f, u + .04f, F, kPoleY, k.v - .04f, k.v + .04f, Surface::Metal);
        }
    for (float v : { 3.2f, 8.2f, 12.6f }) for (float u : { 3.0f, 7.6f }) w.h.lamp(w.h.at(u, F + 3.0f, v), 42, 7.5f);
    {   // the fire: a ring of iron, logs that are not wood, benches round it
        const Vec3 o = w.h.at(kFire.x, F, kFire.z);
        NyPart& q = w.h.things.at(o);
        lathe(q.of(K::Metal), o, { { .42f, 0 }, { .62f, .42f }, { .66f, .46f }, { .58f, .46f }, { .54f, .38f }, { 0, .36f } }, kSmoke * 1.4f, 18);
        for (int i = 0; i < 4; ++i) {
            const float a = .8f * (float)i;
            rod(q.of(K::Wood), o + Vec3(.38f * std::cos(a), .42f + .04f * (float)i, .38f * std::sin(a)),
                o - Vec3(.38f * std::cos(a), -.42f - .04f * (float)i, .38f * std::sin(a)), .05f, .045f, kWalnut, 7);
        }
        w.s.solid(kFire.x - .55f, kFire.x + .55f, F, F + .46f, kFire.z - .55f, kFire.z + .55f, Surface::Metal);
        w.h.lamp(o + kUp * 1.1f, 70, 7, Vec3(1.0f, .5f, .2f));
        const float turn[3] = { kToBack, kToLeft, kToRight };
        for (int i = 0; i < 3; ++i) {
            const Vec3 at(kFire.x + (i == 0 ? 0 : i == 1 ? 1.9f : -1.9f), 0, kFire.z + (i == 0 ? -1.9f : 0));
            const Face f = w.stand(at.x, F, at.z, turn[i]);
            sofa(w, f, 1.5f, i == 0 ? kPlum * 1.4f : kSlateGreen * 1.6f);
            for (float e : { -.36f, .36f }) w.person(f, e, .1f, Act::Sit, e < 0 ? "with his feet to the fire" : "sharing a blanket");
        }
        look(w, w.stand(kFire.x, F, kFire.z, kToBack), 0, 1.25f, "Warm your hands over the avenue");
    }
    {   // high tables along the glass, stools, the whole of downtown before them
        for (int i = 0; i < 2; ++i) {
            const Face f = w.stand(2.8f + 5.0f * (float)i, F, 1.35f, kToBack);
            crate(w.thing(f).of(K::Planks), f, -1.1f, 1.1f, 1.02f, 1.08f, -.28f, .14f, kPlank * .8f, 0);
            for (float x : { -1.0f, 1.0f }) crate(w.thing(f).of(K::Metal), f, x - .03f, x + .03f, 0, 1.02f, -.1f, -.04f, kSmoke, kNoFoot);
            solidOn(w.s, f, -1.1f, 1.1f, 0, 1.08f, -.28f, .14f);
            for (float x : { -.6f, .6f }) {
                stoolAt(w, f, x, .55f, kPlum * 1.5f);
                w.person(f, x, .95f, Act::Look, x < 0 ? "counting lit windows" : "pointing out where he used to live", true);
                glassAt(w.thing(f).of(K::Metal), f.at(x * .7f, 1.08f, -.05f), .15f, x < 0 ? kCopper : Vec3(.45f, .50f, .2f));
            }
        }
        const Face t = w.stand(9.5f, F, 2.6f, kToFront);           // a telescope on a post, a coin a look
        Mesh& m = w.thing(t).of(K::Metal);
        rod(m, t.at(0, 0, 0), t.at(0, 1.2f, 0), .06f, .04f, kSlateGreen * 1.6f, 10);
        rod(m, t.at(0, 1.30f, -.24f), t.at(0, 1.38f, .34f), .06f, .085f, kBrass, 11);
        solidOn(w.s, t, -.1f, .1f, 0, 1.4f, -.2f, .3f, Surface::Metal);
        look(w, t, 0, -.65f, "The river, the bridges, somebody's kitchen");
    }
    {   // the summer bar: a counter under a tin roof on the right
        const Face f = w.stand(8.6f, F, 10.2f, kToLeft);
        buffet(w, f, -1.9f, 1.9f, 1.08f, .55f, K::Planks, kPlank, kCopper, 6);
        w.person(f, .2f, -.95f, Act::Work, "crushing ice with a mallet");
        serve(w, f, -.9f, .75f, NyUse::Shop, (int)ShopKind::Bar, "The High Tank, outside");
        for (float x : { -1.95f, 1.95f })
            for (float z : { -1.25f, .25f }) rod(w.thing(f).of(K::Metal), f.at(x, 0, z), f.at(x, 2.6f, z), .03f, .03f, kSmoke * 1.6f, 7);
        for (int i = 0; i < 9; ++i) {
            const float x = -2.15f + .48f * (float)i;
            block(w.thing(f).of(K::Metal), f.at(x + .24f, 2.72f - (i & 1 ? .03f : 0.0f), -.5f), f.r * .24f, kUp * .012f + f.n * .001f, f.n * 1.05f,
                  kSteel * (i & 1 ? .8f : 1.0f));
        }
        neon(w.thing(f), f, 0, 2.28f, .22f, "COLD", .27f, kNeonCyan);
        bulbs(w.thing(f).glow, f.at(-2.1f, 2.62f, .56f), f.at(2.1f, 2.62f, .56f), 12, .035f, kNeonGold);
        for (int i = 0; i < 8; ++i)
            bottleAt(w.thing(f).of(K::Metal), f.at(.5f + .13f * (float)i, 1.08f, -.35f), .28f,
                     i % 3 == 0   ? Vec3(.08f, .26f, .12f)
                     : i % 3 == 1 ? kCopper
                                  : Vec3(.50f, .52f, .50f));
        for (float x : { -1.4f, .6f, 1.4f }) {
            stoolAt(w, f, x, .5f, kSlateGreen * 2);
            w.person(f, x, .95f, Act::Stand, x < 0 ? "trying to be noticed" : "shouting over the music", true);
        }
    }
    for (int i = 0; i < 2; ++i) {
        TableLook t;
        t.hx = .45f;
        t.hz = .35f;
        t.perSide = 1;
        t.top = kPlank;
        t.chair = kSlateGreen * 1.8f;
        t.laid = true;
        t.who = i ? "eating olives with great care" : "on a first evening out";
        dinnerTable(w, w.stand(2.3f, F, 8.6f + 2.7f * (float)i, kToFront), t);
    }
    planter(w, 3.4f, 13.7f, 1.7f, true, 5);
    planter(w, 9.55f, 6.6f, 1.2f, false, 6);
    planter(w, .95f, 6.6f, 1.0f, false, 7);
    for (float v : { 3.2f, 12.6f }) shrub(w, w.h.at(1.05f, F, v), 2.0f, .3f, kPlank, kLeafCol);
    speaker(w, w.stand(9.7f, F, 13.6f, kToLeft), 0, .9f, .4f, .8f, .3f, 2);
    for (int i = 0; i < 4; ++i)
        w.person(5.2f + .8f * (float)(i % 2), F, 11.2f + .9f * (float)(i / 2), i & 1 ? kToLeft : kToRight, Act::Dance,
                 "dancing because nobody can see from the street");
}
void tankAbove(VenueHouse& w) {
    NyPart& q = w.s.fine.at(w.h.at(kTank.x, 0, kTank.z));
    Mesh &m = q.of(K::Metal), &t = q.of(K::Wood);
    const float y0 = F + 4.1f, y1 = kTank.y, r = 1.9f;
    const Vec3 o = w.h.at(kTank.x, y1, kTank.z);
    Vec3 foot[4], head[4];
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i + .785f;
        const Vec3 d(std::cos(a), 0, std::sin(a));
        foot[i] = w.h.at(kTank.x, y0, kTank.z) + d * 1.9f;
        head[i] = o + d * 1.5f;
        beam(m, foot[i], head[i], .08f, kIron * 1.4f);
    }
    for (int i = 0; i < 4; ++i) {
        const int k = (i + 1) & 3;
        beam(m, foot[i], head[k], .025f, kIron * 1.4f);
        beam(m, foot[k], head[i], .025f, kIron * 1.4f);
        beam(m, head[i], head[k], .07f, kIron * 1.4f);
    }
    rod(t, o, o + kUp * .12f, r + .12f, r + .12f, kWalnut * 1.6f, 22);
    for (int i = 0; i < 30; ++i) {                                 // staves, no two of one colour
        const float a = TWO_PI * (float)i / 30, b = TWO_PI * (float)(i + 1) / 30;
        const Vec3 d(std::cos(a), 0, std::sin(a)), e(std::cos(b), 0, std::sin(b));
        facing(t, d + e, o + d * r + kUp * .12f, o + e * r + kUp * .12f, o + e * (r * .95f) + kUp * 3.3f, o + d * (r * .95f) + kUp * 3.3f,
               kPlank * (.75f + .09f * (float)(i * 7 % 5)));
        for (int h = 0; h < 6; ++h) {
            const float y = .35f + .52f * (float)h, s = r * (1 - .05f * y / 3.3f) + .015f;
            facing(m, d + e, o + d * s + kUp * y, o + e * s + kUp * y, o + e * s + kUp * (y + .05f), o + d * s + kUp * (y + .05f), kIron);
        }
        tri(q.of(K::Metal), d + e + kUp * 2.2f, o + d * (r + .15f) + kUp * 3.28f, o + e * (r + .15f) + kUp * 3.28f, o + kUp * 4.5f,
            kSteelDark * (i & 1 ? 1.3f : 1.1f));
    }
    ball(m, o + kUp * 4.5f, Vec3(.09f, .12f, .09f), kBrass, 4, 7);
    const Face f = w.stand(kTank.x, y1, kTank.z, kToFront);
    neon(q, f, 0, 1.35f, .62f, "HIGH TANK", r + .12f, kNeonRed, .13f);
    for (float x : { -1.7f, 1.7f }) beam(m, f.at(x, 1.7f, .4f), f.at(x, 1.7f, r + .1f), .025f, kIron);
    beam(m, f.at(-2.1f, 1.68f, r + .08f), f.at(2.1f, 1.68f, r + .08f), .02f, kIron);
    rod(m, o - kUp * .1f, w.h.at(kTank.x, y0 - .1f, kTank.z), .09f, .09f, kIron, 9);
}
}

void roofBar(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::RoofBar, out, plan, 711, 28, 48);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, F, .4f, D }, K::Brick, kBrickDark * 1.1f, 0, false);
    w.volume({ 0, W, F, F + 4.1f, kPent, D }, K::Metal, kSmoke * 1.3f, .35f);
    w.base(house, K::Stone, kSmoke * 1.4f, 4.3f);
    Finish dark = finish(kSlateGreen, 1.3f, kWalnut * 1.2f, Ground::Checks, kBlack * 2.4f, kPaper * .6f);
    dark.dress.crown = .14f; dark.ceiling = kSmoke * 1.2f;
    Finish wood = finish(kPlum * .9f, 1.2f, kWalnut * 1.4f, Ground::Boards, kPlank * .8f, kPlank * .68f);
    wood.dress.crown = .1f; wood.ceiling = kSmoke * 1.4f; wood.grain = .16f;
    Finish wash = finish(kSlateGreen * 1.5f, 1.3f, kBlack * 2, Ground::Tiles, kPaper * .6f, kPaper * .5f);
    wash.dress.dadoSkin = K::Plaster; wash.dress.crown = .05f; wash.grain = .3f;
    const int lob = w.space({ .4f, R, kFoot, 4.1f, .8f, 9.4f }, dark, "The High Tank, street door", .16f, .7f);
    const int bar_ = w.space({ .4f, R, F, kTop, kInnerV, kInnerB }, wood, "The High Tank", .16f, .7f);
    w.entrance(house, lob, 0, 4.2f, 6.0f, 2.5f, kBrass);
    w.door(bar_, 0, 4.2f, 6.2f, 2.5f, kSmoke * 2);
    w.glass(bar_, 0, .8f, 3.9f, F + .35f, F + 3.0f, 2, 1, kSmoke * 2);
    w.glass(bar_, 0, 6.6f, 9.7f, F + .35f, F + 3.0f, 2, 1, kSmoke * 2);
    const Box3 a = w.liftBank(lob, 2, 2.0f, 2.1f, 2, 0, LiftArt::Fan), b = w.liftBank(bar_, 2, 6.2f, 2.1f, 1, 0, LiftArt::Fan);
    for (int k = 0; k < 6; ++k)
        w.windows(house, 0, .5f, W - .5f, 4, 1.5f, 5.4f + 3.05f * (float)k, 7.5f + 3.05f * (float)k, 2, 2, kSmoke * 1.5f, kLimeDark);
    w.raise();

    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(5, 0, 0));
    course(w, o, 0, W, 4.3f, .35f, .3f, kSmoke * 1.5f);
    course(w, o, 0, W, F - .75f, .7f, .55f, kLimeDark);
    dentils(s.of(K::Stone), o, .1f, W - .1f, F - .95f, .18f, .18f, .16f, 0, .28f, kLimeDark);
    for (float x : { .3f, 3.7f, 6.5f, W - .3f }) pilasterOn(w, o, x, .16f, .1f, 4.3f, .12f, kSmoke * 1.8f);
    neon(s, o, 5.1f, 3.35f, .42f, "THE HIGH TANK", .16f, kNeonGold);
    awning(w, o, 4.0f, 6.2f, 3.25f, 1.5f, .45f, kPlum * 1.4f, kBlack * 2, 5);
    blade(w, o, W - .7f, 5.4f, 11.8f, 1.35f, "ROOFTOP BAR", kSmoke, kNeonGold);
    w.s.lamp(o.at(5.1f, 2.7f, 1.0f), 60, 7);
    w.person(o, 3.6f, .7f, Act::Stand, "minding the door in a long coat");
    for (int i = 0; i < 4; ++i) w.person(o, 2.7f - .75f * (float)i, .9f, Act::Stand, "waiting to be let in", i == 1);

    lobby(w, lob, a);
    lounge(w, bar_, b);
    terrace(w);
    tankAbove(w);
    w.h.lift(.5f * (a.u0 + a.u1), a.y0, .5f * (a.v0 + a.v1), kToFront, .5f * (b.u0 + b.u1), F, kInnerB - 1.2f, "Lift to the roof");
    w.h.lift(.5f * (b.u0 + b.u1), b.y0, .5f * (b.v0 + b.v1), kToFront, .5f * (a.u0 + a.u1), kFoot, 8.2f, "Lift to the street");
    w.label("The High Tank", .5f * W, 14);
}

void roofBarMoves(VenueMoves& m) {
    const float half = 4.7f;
    int wire[2], flame[3], bird, birdHead, lamp;
    for (int k = 0; k < 2; ++k) {                                  // a wire of lamps from post to post, hung from the axis it swings about
        NyPart q;
        auto at = [&](float t) { return Vec3(lerpf(-half, half, t), -4 * (k ? .45f : .35f) * t * (1 - t), 0); };
        const int n = 17;
        for (int i = 0; i < n; ++i) {
            const Vec3 p = at((float)i / (float)n), r = at((float)(i + 1) / (float)n);
            beam(q.of(K::Moulded), p, r, .008f, kBlack);
            if (i) {
                rod(q.of(K::Enamel), p - kUp * .07f, p, .018f, .018f, kBlack, 5);
                ball(q.glow, p - kUp * .12f, Vec3(.045f, .055f, .045f), i % 4 == 3 ? kNeonGold : kWarm, 4, 7);
            }
        }
        wire[k] = m.add(std::move(q), 75, true);
    }
    for (int k = 0; k < 3; ++k) {                                  // tongues of flame: three sets, stretched and shuffled
        NyPart q;
        Dice g(60u + (uint32_t)k);
        for (int i = 0; i < 9; ++i) {
            const float a = TWO_PI * (float)i / 9 + g.in(-.3f, .3f), r = g.in(.05f, .34f), h = g.in(.25f, .75f) * (1.2f - r), s = g.in(.05f, .09f);
            const Vec3 o(r * std::cos(a), 0, r * std::sin(a)), t = o * .5f + kUp * h, x(-std::sin(a) * s, 0, std::cos(a) * s),
                                                               z(std::cos(a) * s, 0, std::sin(a) * s);
            for (const Vec3& e : { x, z }) {
                const Vec3 n = cross(kUp, e);
                for (float d : { 1.0f, -1.0f })
                    facing(q.glow, n * d, o - e * .6f, o + e * .6f, o * .8f + e + kUp * (.4f * h), o * .8f - e + kUp * (.4f * h),
                           Vec3(1.0f, .72f, .22f));
                for (float d : { 1.0f, -1.0f })
                    tri(q.glow, n * d, o * .8f - e + kUp * (.4f * h), o * .8f + e + kUp * (.4f * h), t, Vec3(1.0f, .36f, .07f));
            }
        }
        flame[k] = m.add(std::move(q), 40, true);
    }
    {
        NyPart q;                                                  // a pigeon, which has the best table
        ball(q.of(K::Plaster), Vec3(0, .11f, 0), Vec3(.06f, .065f, .11f), Vec3(.26f, .28f, .32f), 6, 9);
        blob(q.of(K::Plaster), Vec3(0, .115f, -.13f), Vec3(.035f, 0, 0), Vec3(0, .012f, 0), Vec3(0, .02f, .07f), Vec3(.16f, .17f, .20f), 3, 7);
        for (float e : { -.025f, .025f }) beam(q.of(K::Plaster), Vec3(e, 0, 0), Vec3(e, .06f, 0), .005f, Vec3(.55f, .22f, .20f));
        bird = m.add(std::move(q), 22);
        NyPart h;
        ball(h.of(K::Plaster), Vec3(0, .0f, 0), Vec3(.03f, .032f, .036f), Vec3(.16f, .24f, .24f), 5, 8);
        rod(h.of(K::Plaster), Vec3(0, -.07f, -.02f), Vec3(0, -.01f, -.005f), .035f, .026f, Vec3(.14f, .28f, .22f), 7);
        rod(h.of(K::Paper), Vec3(0, -.003f, .03f), Vec3(0, -.010f, .055f), .008f, .002f, kPaper, 5);
        birdHead = m.add(std::move(h), 22);
    }
    { NyPart q; ball(q.glow, Vec3(), Vec3(.11f, .13f, .11f), kNeonRed, 5, 9); lamp = m.add(std::move(q), 78, true); }
    m.each([=, &m](VenueNow& n) {
        if (std::fmod(n.t, 2.4f) < 1.1f) n.at(lamp, kTank.x, kTank.y + 4.72f, kTank.z);           // for the aeroplanes
        if (n.eye.y > 12) {
            const float gust = .5f + .5f * std::sin(.23f * n.t);
            for (int i = 0; i < 5; ++i)
                n.spun(wire[kWires[i].sag > .4f], 5.25f, kPoleY, kWires[i].v, 0,
                       (.05f + .16f * gust) * std::sin(1.7f * n.t + 1.3f * (float)i) + .10f * gust);
            for (int k = 0; k < 3; ++k) {
                const float s = 1 + .25f * std::sin(7.3f * n.t + 2.1f * (float)k) + .12f * std::sin(17 * n.t + (float)k),
                            a = 2.1f * (float)k + .4f * std::sin(1.9f * n.t + (float)k);
                const float c = std::cos(a), d = std::sin(a);
                n.frame(flame[k], Vec3(c, 0, d), Vec3(.08f * std::sin(3 * n.t), s, .06f * std::cos(2.6f * n.t)), Vec3(-d, 0, c), kFire);
            }
            for (int i = 0; i < 4; ++i) {                          // on the wall in a row; they shuffle along, peck, look
                const float s = whole(n.t / 4 + .3f * (float)i), p = ease(frac(n.t / 4 + .3f * (float)i) * 5);
                const float a = lerpf(spread((uint32_t)s * 9 + (uint32_t)i), spread((uint32_t)s * 9 + 9 + (uint32_t)i), p),
                            u = 1.2f + 2.3f * (float)i + 1.2f * a, yaw = PI + 1.2f * (a - .5f);
                const float peck = std::fmod(n.t + 2 * (float)i, 7.0f) < 2 ? std::fabs(std::sin(6 * n.t)) : 0;
                n.at(bird, u, F + .66f, .62f, yaw);
                const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
                n.at(birdHead, u + .11f * f.x, F + .87f - .09f * peck, .62f + (.11f + .03f * peck) * f.z,
                     yaw + .7f * std::sin(whole(1.3f * n.t + (float)i) * 2.4f));
            }
            fanAt(m, n, 6.6f, kTop, kInnerV + 3.1f, 1.5f);
        }
    });
}

} } // namespace pm::nyven
