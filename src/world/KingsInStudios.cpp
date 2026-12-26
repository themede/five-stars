// KingsInStudios.cpp - the Haberman warehouse on Ropewalk Avenue. It held buttons until
// nobody wanted buttons; now each bay is let to somebody who makes a mess: a potter, a
// printer, a welder, a maker of puppets, and upstairs a painter, a photographer, a
// weaver, dancers. The roof is a farm (KingsInFarm.cpp), reached by the iron stairs.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kClay(.44f, .22f, .13f), kGlaze[5] = { { .10f, .28f, .34f }, { .60f, .58f, .50f }, { .34f, .12f, .06f }, { .14f, .30f, .20f },
    { .56f, .40f, .14f } };

void pot(Mesh& m, const Vec3& o, float s, int kind, const Vec3& col) {
    switch (kind % 5) {
    case 0:
        lathe(m, o,
            { { .30f * s, 0 }, { .52f * s, .35f * s }, { .42f * s, .80f * s }, { .20f * s, 1.0f * s }, { .28f * s, 1.12f * s },
                { .22f * s, 1.12f * s }, { 0, .9f * s } },
            col, 8);
        break;
    case 1: lathe(m, o, { { .22f * s, 0 }, { .60f * s, .36f * s }, { .62f * s, .42f * s }, { .54f * s, .38f * s }, { 0, .08f * s } }, col, 8); break;
    case 2:
        lathe(m, o, { { .34f * s, 0 }, { .36f * s, .60f * s }, { .31f * s, .60f * s }, { 0, .06f * s } }, col, 8);
        beam(m, o + Vec3(.35f * s, .46f * s, 0), o + Vec3(.52f * s, .34f * s, 0), .035f * s, col);
        break;
    case 3:
        lathe(m, o,
            { { .26f * s, 0 }, { .20f * s, .2f * s }, { .46f * s, .7f * s }, { .16f * s, 1.05f * s }, { .15f * s, 1.45f * s }, { .20f * s, 1.5f * s },
                { 0, 1.4f * s } },
            col, 8);
        break;
    default:
        lathe(m, o,
            { { .40f * s, 0 }, { .55f * s, .25f * s }, { .30f * s, .55f * s }, { .08f * s, .60f * s }, { .10f * s, .70f * s }, { 0, .74f * s } }, col,
            8);
        break;
    }
}
void potteryShelf(House& w, const Face& f, float x0, float x1, bool glazed, uint32_t seed) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Dice g(seed);
    for (float x : { x0, .5f * (x0 + x1), x1 })
        for (float d : { .03f, .43f }) beam(q.of(K::Softwood), f.at(x, 0, d), f.at(x, 2.25f, d), .025f, kPine);
    for (int r = 0; r < 5; ++r) {
        const float y = .32f + .46f * (float)r;
        crate(q.of(K::Softwood), f, x0 - .04f, x1 + .04f, y - .03f, y, 0, .47f, kPine * 1.1f, 0);
        for (float x = x0 + .16f; x < x1 - .1f; x += .27f)
            if (g.chance(.86f))
                pot(q.of(K::Stone), f.at(x, y, .22f + g.in(-.05f, .05f)), g.in(.17f, .25f), g.n(5), glazed ? g.of(kGlaze) : kClay * g.in(.9f, 1.5f));
    }
    solidOn(w.s, f, x0, x1, 0, 2.25f, 0, .47f);
}
void puppet(NyPart& q, const Vec3& top, float s, const Vec3& coat, int kind) {    // hanging by its strings, limbs where they fell
    Mesh& m = q.of(K::Plaster);
    const Vec3 r(1, 0, 0), n(0, 0, 1);
    const Vec3 o = top - kUp * (.95f * s);
    beam(q.of(K::Softwood), top - r * (.16f * s), top + r * (.16f * s), .012f, kPine);
    beam(q.of(K::Softwood), top - n * (.12f * s), top + n * (.12f * s), .012f, kPine);
    ball(m, o + kUp * (.30f * s), Vec3(.09f, .11f, .09f) * s, kLinen, 5, 7);
    ball(m, o + kUp * (.29f * s) + n * (.09f * s), Vec3(.022f, .022f, .04f) * s, kRed, 4, 6);
    for (float e : { -1.0f, 1.0f }) ball(m, o + kUp * (.33f * s) + r * (.035f * s * e) + n * (.08f * s), Vec3(.014f, .018f, .012f) * s, kBlack, 3, 6);
    if (kind == 0) lathe(m, o + kUp * (.38f * s), { { .12f * s, 0 }, { .05f * s, .12f * s }, { 0, .22f * s } }, coat, 8);
    else if (kind == 1) lathe(q.of(K::GoldLeaf), o + kUp * (.38f * s), { { .08f * s, 0 }, { .09f * s, .07f * s }, { .06f * s, .02f * s } }, kGold, 9);
    else
        for (float e : { -1.0f, 1.0f }) {
            lathe(m, o + kUp * (.38f * s) + r * (.05f * s * e), { { .025f * s, 0 }, { .035f * s, .1f * s }, { 0, .2f * s } }, kFoam, 6);
        }
    lathe(m, o - kUp * (.12f * s), { { .14f * s, 0 }, { .09f * s, .16f * s }, { .10f * s, .28f * s }, { .04f * s, .32f * s } }, coat, 9);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 a = o + kUp * (.14f * s) + r * (.10f * s * e), b = a + r * (.12f * s * e) - kUp * (.10f * s),
                   c = b + kUp * (.02f * s) + n * (.12f * s);
        beam(m, a, b, .025f * s, coat);
        beam(m, b, c, .02f * s, coat);
        ball(m, c, Vec3(.03f, .03f, .03f) * s, kLinen, 4, 6);
        beam(q.of(K::Plaster), c, top + r * (.15f * s * e), .002f, kFoam);
        const Vec3 k = o - kUp * (.12f * s) + r * (.05f * s * e);
        beam(m, k, k - kUp * (.18f * s) + n * (.04f * s), .025f * s, kNavy * 2.0f);
        beam(m, k - kUp * (.18f * s) + n * (.04f * s), k - kUp * (.36f * s), .022f * s, kNavy * 2.0f);
        crate(m, facingTo(k - kUp * (.40f * s), n), -.03f * s, .03f * s, 0, .04f * s, -.03f * s, .10f * s, kBlack * 1.5f, 0);
    }
    beam(q.of(K::Plaster), o + kUp * (.41f * s), top, .002f, kFoam);
}
void loom(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Wood);
    const Vec3 wood = kOak * 1.5f;
    for (float x : { -.95f, .95f }) {
        crate(m, f, x - .05f, x + .05f, 0, 1.15f, -.75f, -.65f, wood, kNoFoot);
        crate(m, f, x - .05f, x + .05f, 0, 1.75f, -.05f, .05f, wood, kNoFoot);
        crate(m, f, x - .05f, x + .05f, 0, .95f, .65f, .75f, wood, kNoFoot);
        crate(m, f, x - .04f, x + .04f, .35f, .45f, -.65f, .65f, wood, 0);
    }
    for (const auto& b : { std::pair<float, float>{ 1.05f, -.70f }, { 1.70f, 0.0f }, { .85f, .70f } })
        rod(m, f.at(-.95f, b.first, b.second), f.at(.95f, b.first, b.second), .05f, .05f, wood * 1.1f, 8);
    for (int i = 0; i < 44; ++i) {
        const float x = -.80f + 1.6f * (float)i / 43.0f;
        const Vec3 c = kCloths[(i / 7) % 6] * 1.2f;
        beam(q.of(K::Plaster), f.at(x, 1.09f, -.68f), f.at(x, .98f, .10f), .004f, c);
    }
    for (int i = 0; i < 9; ++i)
        facing(q.of(K::Plaster), kUp, f.at(-.82f, .975f - .0093f * (float)i, .12f + .06f * (float)i),
            f.at(.82f, .975f - .0093f * (float)i, .12f + .06f * (float)i), f.at(.82f, .966f - .0093f * (float)i, .175f + .06f * (float)i),
            f.at(-.82f, .966f - .0093f * (float)i, .175f + .06f * (float)i), kCloths[(i * 5) % 6]);
    crate(m, f, -.86f, .86f, .90f, 1.22f, .08f, .11f, wood * .8f, 0);
    for (int i = 0; i < 4; ++i) crate(m, f, -.4f + .22f * (float)i, -.25f + .22f * (float)i, .06f, .10f, .25f, .95f, wood * .9f, 0);
    solidOn(w.s, f, -1.0f, 1.0f, 0, 1.7f, -.76f, .76f);
}
}

void studios(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Studios, 19.0f, 42.0f);
    const float W = plan.w, g = 4.5f, one = 4.9f, top = 9.6f, L = 3.6f, ceil_ = 9.15f;
    const Vec3 brick(.33f, .15f, .10f), iron = kIron * 1.5f;
    const int v = w.volume({ L, W - .3f, 0, top, .3f, 26.7f }, K::Brick, brick, 0);
    w.base(v, K::Granite, kGranite * 1.2f, 1.0f);
    Finish raw = finish(kBrick * .95f, 0, kOak, Ground::Boards, kOldWood * 1.9f, kOldWood * 1.6f);
    raw.dress.skin = K::Brick;
    raw.dress.crown = 0;
    raw.dress.skirt = .08f;
    Finish white = finish(kFoam, 0, kOak, Ground::Boards, kPine * .8f, kPine * .7f);
    white.dress.crown = 0;
    white.dress.skirt = .08f;
    Finish slab = raw;
    slab.ground = Ground::Plain;
    slab.fa = kConcrete;
    slab.fb = kConcrete;
    const float p0 = 17.6f, p1 = 21.4f, a0 = L + .3f, a1 = p0 - .3f, b0 = p1 + .3f, b1 = W - .6f, z0 = .65f, z1 = 26.35f, m0 = 13.0f, m1 = 13.3f;
    const int pass = w.space({ p0, p1, kFoot, g, z0, z1 }, slab, "The Haberman studios", .2f, .4f);
    const int clay = w.space({ a0, a1, kFoot, g, z0, m0 }, slab, "The pottery", .22f, .5f),
              weld = w.space({ a0, a1, kFoot, g, m1, z1 }, slab, "The welder's bay", .18f, .35f);
    const int press = w.space({ b0, b1, kFoot, g, z0, m0 }, raw, "Left Hand Press", .2f, .55f),
              doll = w.space({ b0, b1, kFoot, g, m1, z1 }, raw, "The puppet workshop", .2f, .6f);
    const int land = w.space({ p0, p1, one, ceil_, z0, z1 }, raw, "The upper corridor", .2f, .45f);
    const int oil = w.space({ a0, a1, one, ceil_, z0, m0 }, white, "The painter's loft", .26f, .55f),
              dance = w.space({ a0, a1, one, ceil_, m1, z1 }, white, "The dance floor", .24f, .4f);
    const int photo = w.space({ b0, b1, one, ceil_, z0, m0 }, white, "Portraits by Vera", .18f, .6f),
              yarn = w.space({ b0, b1, one, ceil_, m1, z1 }, raw, "The weaving room", .22f, .8f);
    const Box3 well{ p0 + .15f, p1 - 1.05f, g, one, 19.4f, z1 - .05f };
    w.at(pass).above.push_back(well);
    w.at(land).holes.push_back(well);
    w.carve(well);
    const Vec3 door_ = kRed * .8f;
    w.door(pass, 0, 18.2f, 20.8f, 3.2f, kGranite, .2f);
    w.door(pass, 3, 5.4f, 7.2f, 2.6f, door_);
    w.door(pass, 3, 15.4f, 17.2f, 2.6f, door_);
    w.door(pass, 1, 5.4f, 7.2f, 2.6f, door_);
    w.door(pass, 1, 15.4f, 17.2f, 2.6f, door_);
    w.door(weld, 3, 20.4f, 23.4f, 3.2f, iron, .14f);
    w.door(land, 3, 5.4f, 6.8f, 2.4f, door_);
    w.door(land, 3, 15.4f, 16.8f, 2.4f, door_);
    w.door(land, 1, 5.4f, 6.8f, 2.4f, door_);
    w.door(land, 1, 15.4f, 16.8f, 2.4f, door_);
    w.door(dance, 3, 23.6f, 24.8f, 2.3f, iron);
    for (int s = 0; s < 2; ++s)
        for (int i = 0; i < 3; ++i) {
            const float u = (s ? b0 : a0) + 1.0f + 4.3f * (float)i;
            w.glass(s ? press : clay, 0, u, u + 3.1f, 1.1f, 4.0f, 6, 5, iron);
            w.glass(s ? photo : oil, 0, u, u + 3.1f, one + .9f, ceil_ - .4f, 6, 5, iron);
        }
    for (int i = 0; i < 2; ++i) {
        w.glass(oil, 3, 2.0f + 5.4f * (float)i, 5.4f + 5.4f * (float)i, one + .9f, ceil_ - .4f, 6, 5, iron);
        w.glass(dance, 3, 14.4f + 4.4f * (float)i, 17.8f + 4.4f * (float)i, one + .9f, ceil_ - .4f, 6, 5, iron);
    }
    w.raise();
    // What holds it up: cast columns with flared heads, timber as thick as a body, and the pipes nobody has traced.
    {
        static const float at_[7][4] = { { 8.0f, 13.2f, 6.9f, 0 }, { 7.0f, 13.2f, 18.0f, 0 }, { 23.9f, 30.9f, 6.9f, 0 }, { 23.9f, 28.8f, 19.8f, 0 },
            { 7.0f, 14.2f, 7.6f, 1 }, { 25.0f, 31.6f, 9.6f, 1 }, { 25.0f, 31.6f, 23.6f, 1 } };
        for (const auto& c : at_)
            for (int i = 0; i < 2; ++i) {
                const float y = c[3] > 0 ? one : kFoot, h = c[3] > 0 ? ceil_ - one : g - kFoot;
                const Vec3 o = w.h.at(c[i], y, c[2]);
                lathe(w.h.forms.at(o).of(K::Metal), o,
                    { { .22f, 0 }, { .22f, .10f }, { .12f, .22f }, { .105f, h - .75f }, { .16f, h - .62f }, { .30f, h - .32f }, { 0, h - .32f } },
                    iron, 10);
                w.s.solid(c[i] - .12f, c[i] + .12f, y, y + h - .3f, c[2] - .12f, c[2] + .12f, Surface::Metal);
            }
        for (int k = 0; k < 2; ++k)
            for (int s = 0; s < 2; ++s) {
                const float y = k ? ceil_ : g, u0 = s ? b0 : a0, u1 = s ? b1 : a1;
                for (float z : { 2.7f, 6.9f, 11.1f, 15.4f, 19.8f, 24.2f })
                    if (k || s || z < 23)
                        w.s.box(w.h.form(.5f * (u0 + u1), z).of(K::Wood), u0 + .005f, u1 - .005f, y - .30f, y - .002f, z - .13f, z + .13f,
                            kOldWood * 1.5f);
                if (!k)
                    for (float d : { 0.0f, .16f })
                        rod(w.h.form(.5f * (u0 + u1), 1).of(K::Metal), w.h.at(u0, y - .42f - d, 1.0f + d), w.h.at(u1, y - .42f - d, 1.0f + d), .045f,
                            .045f, d > 0 ? kRed * .7f : kSteel * .7f, 6);
            }
    }
    // ---- the street: loading doors, a ghost of the button sign over the brick, a crane beam
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(.5f * f.len, 0, 0));
    auto X = [&](float u) { return w.on(v, 0, u); };
    for (int i = 0; i < 8; ++i) pilasterOn(w, f, .4f + (f.len - .8f) * (float)i / 7.0f, .32f, 1.0f, 9.1f, .16f, brick * 1.15f);
    course(w, f, 0, f.len, 4.52f, .24f, .10f, kGranite * 1.3f);
    {
        Mesh& m = q.of(K::Plaster);
        panel(m, f, X(5.2f) < X(15.8f) ? X(5.2f) : X(15.8f), X(5.2f) < X(15.8f) ? X(15.8f) : X(5.2f), 4.82f, 5.55f, .20f, kNavy * 2.4f);
        written(m, f, X(10.5f), 4.98f, .42f, 10.0f, "HABERMAN  BUTTONS AND SNAPS", .21f, kCream * .9f);
        named(q.of(K::GoldLeaf), f, X(19.5f), 3.62f, .34f, 3.6f, "STUDIOS", .04f, kGold * 1.4f);
        lantern(w.s, f, X(17.8f), 2.7f, .5f, kIron);
        lantern(w.s, f, X(21.2f), 2.7f, .5f, kIron);
    }
    beam(q.of(K::Metal), f.at(X(19.5f), 9.2f, -.2f), f.at(X(19.5f), 9.2f, 1.5f), .09f, iron);
    beam(q.of(K::Brushed), f.at(X(19.5f), 9.1f, 1.35f), f.at(X(19.5f), 7.7f, 1.35f), .012f, kSteel);
    lathe(q.of(K::Enamel), f.at(X(19.5f), 7.45f, 1.35f), { { .02f, 0 }, { .10f, .08f }, { .10f, .22f }, { .02f, .28f } }, kRed, 8);
    blade(w, f, X(22.3f), 3.0f, 1.0f, .6f, "FARM UP", kLeaf * .55f, kFoam);
    // ---- the passage: post, bicycles, a wall anybody may draw on, the open iron stair
    w.dogleg({ well.u0, well.u1, 0, 0, well.v0, well.v1 }, kFoot, one, kSteel * .6f, iron, Rail::Iron);
    for (float u : { well.u0 + .03f, well.u1 + .05f }) railing(w.h, w.h.at(u, one, well.v0 + 1.35f), w.h.at(u, one, z1 - .04f), 1.0f, Rail::Iron);
    railing(w.h, w.h.at(.5f * (well.u0 + well.u1), one, z1 - .3f), w.h.at(well.u1, one, z1 - .3f), 1.0f, Rail::Iron, false);
    {
        const Face k = w.wallAt(pass, 3, 11.4f);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 24; ++i)
            crate(p.of(K::Metal), k, -1.5f + .38f * (float)(i % 8), -1.14f + .38f * (float)(i % 8), .9f + .34f * (float)(i / 8),
                1.22f + .34f * (float)(i / 8), 0, .16f, i % 5 ? kSteel * .8f : kRed * .8f, 0);
        for (int i = 0; i < 24; i += 5)
            crate(p.of(K::Plaster), k, -1.42f + .38f * (float)(i % 8), -1.24f + .38f * (float)(i % 8), 1.04f + .34f * (float)(i / 8),
                1.10f + .34f * (float)(i / 8), .15f, .24f, kPaper, 0);
        look(w, k, 0, .9f, "Post for people who moved out in March");
    }
    for (int i = 0; i < 3; ++i) bikeAt(w, w.free(21.0f, 8.8f + 1.9f * (float)i, kToLeft, kFoot), kCloths[i]);
    {
        const Face k = w.wallAt(pass, 1, 11.2f);
        NyPart& p = w.h.forms.at(k.o);
        for (int i = 0; i < 14; ++i) {
            const float x = -3.0f + .45f * (float)i, y = 2.4f + .5f * std::sin(1.9f * (float)i);
            blob(p.of(K::Plaster), k.at(x, y, .012f), k.r * (.18f + .1f * w.g.f()), kUp * (.14f + .12f * w.g.f()), k.n * .010f, kCloths[i % 6] * 1.3f,
                4, 10);
            if (i) beam(p.of(K::Moulded), k.at(x - .45f, 2.4f + .5f * std::sin(1.9f * (float)(i - 1)), .03f), k.at(x, y, .03f), .02f, kBlack);
        }
    }
    for (float z : { 3.4f, 11.0f, 17.6f }) dish(w, 19.5f, g, z, 74, kRed * .7f, .8f);
    w.person(w.free(20.2f, 3.2f, kToFront, kFoot), 0, 0, Act::Stand, "waits for a delivery of eyes", true);
    // ---- pottery: three wheels, a wedging table, shelves raw and glazed, the kiln that ticks
    for (int i = 0; i < 3; ++i) {
        const Face k = w.free(6.6f + 3.3f * (float)i, 4.4f, kToBack, kFoot);
        NyPart& p = w.thing(k);
        crate(p.of(K::Softwood), k, -.38f, .38f, .10f, .62f, -.32f, .34f, kPine * .9f, 0);
        crate(p.of(K::Softwood), k, -.42f, .42f, .62f, .74f, -.36f, .38f, kPine, kNoTop);
        rod(p.of(K::Brushed), k.at(0, .66f, 0), k.at(0, .72f, 0), .19f, .19f, kSteel, 14);
        w.moves(Mv::Record, shifted(k, 0, 0, .725f), .17f, (float)i);
        pot(p.of(K::Stone), k.at(0, .73f, 0), .24f, i, kClay * 1.4f);
        solidOn(w.s, k, -.4f, .4f, 0, .74f, -.34f, .36f);
        const Face s = w.free(6.6f + 3.3f * (float)i, 3.65f, kToBack, kFoot);
        chair(w.thing(s), s, Seat::Stool, kOak);
        static const char* const t[3] = { "opens the clay with two thumbs", "loses the wall, says nothing, starts again", nullptr };
        if (t[i]) w.person(s, 0, 0, Act::Sit, t[i], true);
        else sit(w, s, 0, 0, "A free wheel and a lump of clay");
    }
    potteryShelf(w, w.wallAt(clay, 2, 7.6f), -2.8f, 2.8f, false, 11);
    potteryShelf(w, w.wallAt(clay, 3, 6.4f), -.9f, .9f, true, 23);
    {
        const Face k = w.free(9.6f, 8.2f, kToFront, kFoot);
        squareTable(w, k, 3.4f, 1.2f, kPine, 0);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 6; ++i)
            blob(p.of(K::Stone), k.at(-1.3f + .5f * (float)i, .82f, .1f * (float)(i % 3 - 1)), k.r * .15f, kUp * .10f, k.n * .13f,
                kClay * (1.1f + .1f * (float)(i % 3)), 5, 8);
        w.person(k, .4f, -.95f, Act::Work, "wedges it as if it owed money", true);
    }
    {
        const Vec3 o = w.h.at(15.6f, kFoot, 11.2f);
        NyPart& p = w.h.forms.at(o);
        w.s.box(p.of(K::Brick), 14.4f, 16.8f, kFoot, 2.0f, 10.0f, 12.4f, kBrickBuff);
        w.s.solid(14.4f, 16.8f, kFoot, 2.4f, 10.0f, 12.4f, Surface::Stone);
        const Face k = w.free(15.6f, 10.0f, kToFront, kFoot);
        archWall(p.of(K::Brick), k, -1.2f, 1.2f, 2.0f, Arch{ 0, .5f, .3f, 1.0f, .4f }, .02f, .3f, kBrickBuff * .9f, 10);
        archSheet(p.glow, k, Arch{ 0, .48f, .32f, 1.0f, .38f }, .008f, Vec3(.60f, .16f, .03f), 10);
        rod(p.of(K::Metal), o + kUp * 1.8f, w.h.at(15.6f, g, 11.2f), .22f, .2f, iron, 10);
        w.s.out.lamps.push_back({ k.at(0, 1.0f, .6f), Vec3(1.0f, .42f, .14f), 36, 6, 0, 0 });
        look(w, k, 0, 1.0f, "The kiln: do not open, do not ask");
    }
    sinkUnit(w, w.wallAt(clay, 1, 2.8f), -.7f, .7f, kSteel);
    dish(w, 8.0f, g, 4.4f, 90, iron, .7f);
    dish(w, 13.4f, g, 7.2f, 80, iron, .7f);
    {
        const Face k = w.wallAt(clay, 2, 12.2f);
        sack(w, k, -.4f, .4f, .3f, kLinen, "CLAY");
        sack(w, k, .4f, .4f, .3f, kLinen, "CLAY");
    }
    // ---- the welder: a horse of scrap taller than its maker, bottles of gas, a rack of old iron
    {
        const Vec3 o = w.h.at(9.6f, kFoot, 20.2f);
        NyPart& p = w.h.forms.at(o);
        Mesh& m = p.of(K::Metal);
        const Vec3 r = plan.r, n = plan.in;
        const Vec3 rust = kRust * 1.7f;
        for (int i = 0; i < 9; ++i) {
            const float t = (float)i / 8.0f;
            for (int k = 0; k < 7; ++k) {
                const float a = PI * (-.1f + 1.2f * (float)k / 6.0f), b = PI * (-.1f + 1.2f * (float)(k + 1) / 6.0f),
                            e = .42f + .06f * std::sin(5 * t);
                beam(m, o + r * (-.95f + 1.9f * t) + kUp * (1.62f + e * std::sin(a)) + n * (e * .8f * std::cos(a)),
                    o + r * (-.95f + 1.9f * t) + kUp * (1.62f + e * std::sin(b)) + n * (e * .8f * std::cos(b)), .022f, i & 1 ? rust : kSteel * .7f);
            }
            if (i)
                for (float s : { -.3f, 0.0f, .3f })
                    beam(m, o + r * (-.95f + 1.9f * (t - .125f)) + kUp * (2.02f - std::fabs(s) * .5f) + n * s,
                        o + r * (-.95f + 1.9f * t) + kUp * (2.02f - std::fabs(s) * .5f) + n * s, .03f, rust * 1.1f);
        }
        for (float s : { -1.0f, 1.0f })
            for (float e : { -.8f, .8f }) {
                const Vec3 a = o + r * e + n * (.26f * s) + kUp * 1.5f, b = a - kUp * .7f + r * (e > 0 && s > 0 ? .45f : .08f),
                           c = e > 0 && s > 0 ? b - kUp * .55f - r * .25f : a - kUp * 1.48f;
                rod(m, a, b, .09f, .06f, rust, 7);
                rod(m, b, c, .055f, .045f, kSteel * .7f, 7);
                ball(m, b, Vec3(.08f, .08f, .08f), kSteel, 5, 8);
                lathe(m, c - kUp * .02f, { { .11f, 0 }, { .07f, .10f }, { 0, .11f } }, kIron * 1.6f, 8);
            }
        for (int i = 0; i < 6; ++i) {
            const float t = (float)i / 5.0f;
            const Vec3 c = o + r * (.95f + .55f * t) + kUp * (1.95f + .85f * t);
            lathe(m, c, { { .26f - .10f * t, 0 }, { .24f - .10f * t, .13f } }, i & 1 ? rust : kSteel * .8f, 9);
            for (int k = 0; k < 3; ++k)
                beam(m, c - r * (.16f - .05f * t) + kUp * .1f, c - r * (.45f - .05f * t) + kUp * (.12f + .12f * (float)k), .012f, kCopper);
        }
        block(m, o + r * 1.86f + kUp * 2.78f, r * .36f - kUp * .14f, kUp * .13f + r * .05f, n * .13f, kSteel * .8f);
        for (float s : { -1.0f, 1.0f }) {
            tri(m, n * s, o + r * 1.55f + kUp * 2.9f + n * (.09f * s), o + r * 1.66f + kUp * 2.95f + n * (.09f * s),
                o + r * 1.58f + kUp * 3.18f + n * (.09f * s), rust);
            ball(p.glow, o + r * 1.78f + kUp * 2.86f + n * (.135f * s), Vec3(.035f, .035f, .02f), kWarm, 4, 7);
        }
        for (int i = 0; i < 7; ++i)
            beam(m, o - r * .98f + kUp * 1.9f + n * (.03f * (float)(i - 3)),
                o - r * (1.5f + .04f * (float)(i % 3)) + kUp * (.9f + .05f * (float)(i * 3 % 5)) + n * (.06f * (float)(i - 3)), .010f, kCopper);
        w.s.solid(8.5f, 10.8f, kFoot, 2.2f, 19.7f, 20.7f, Surface::Metal);
        look(w, w.free(9.6f, 19.4f, kToFront, kFoot), 0, .7f, "The horse: two boilers and a pram");
        const Face k = w.free(11.9f, 20.9f, kToRight, kFoot);
        w.person(k, 0, 0, Act::Work, "puts the mask down, sparks", true);
        w.moves(Mv::Sparks, w.free(11.2f, 20.9f, kToFront, 1.5f), 1.3f);
    }
    {
        const Face k = w.wallAt(weld, 2, 9.0f);
        NyPart& p = w.thing(k);
        for (int r = 0; r < 4; ++r)
            for (float x : { -2.4f, 0.0f, 2.4f }) {
                beam(p.of(K::Metal), k.at(x, 0, .05f), k.at(x, 2.3f, .05f), .03f, iron);
                beam(p.of(K::Metal), k.at(x, .45f + .5f * (float)r, .05f), k.at(x, .5f + .5f * (float)r, .5f), .025f, iron);
            }
        for (int i = 0; i < 26; ++i)
            rod(p.of(K::Metal), k.at(-2.6f + w.g.in(-.3f, .5f), .52f + .5f * (float)(i % 4), .11f + .055f * (float)(i % 7)),
                k.at(2.2f + w.g.in(-.6f, .7f), .52f + .5f * (float)(i % 4), .11f + .055f * (float)(i % 7)), .022f, .022f,
                i % 3 ? kRust * 1.6f : kSteel * .7f, 5);
        solidOn(w.s, k, -2.6f, 2.6f, 0, 2.3f, 0, .55f);
        const Face b = w.free(14.9f, 18.6f, kToLeft, kFoot);
        squareTable(w, b, 2.4f, 1.0f, kSteel * .5f, 0);
        NyPart& t = w.thing(b);
        crate(t.of(K::Metal), b, .6f, .85f, .755f, .95f, .1f, .4f, kSkyBlue * .8f, 0);
        crate(t.of(K::Metal), b, .55f, .9f, .85f, .95f, .4f, .46f, kSkyBlue * .7f, 0);
        for (int i = 0; i < 5; ++i)
            beam(t.of(K::Brushed), b.at(-1.0f + .25f * (float)i, .77f, -.3f), b.at(-.9f + .25f * (float)i, .77f, .3f), .014f, kSteel);
        for (int i = 0; i < 2; ++i) {
            const Vec3 o = w.h.at(16.6f, kFoot, 24.6f + .55f * (float)i);
            lathe(w.h.things.at(o).of(K::Metal), o, { { .15f, 0 }, { .15f, 1.25f }, { .06f, 1.42f }, { .05f, 1.55f }, { 0, 1.55f } },
                i ? kRed : kBottle * 2.0f, 10);
            w.s.solid(16.4f, 16.8f, kFoot, 1.6f, 24.4f + .55f * (float)i, 24.8f + .55f * (float)i, Surface::Metal);
        }
        w.person(b, 0, 1.0f, Act::Look, "draws the next horse on the bench");
    }
    dish(w, 9.6f, g, 17.0f, 84, iron, .6f);
    dish(w, 13.8f, g, 23.0f, 60, iron, .6f);
    extinguisher(w, w.wallAt(weld, 0, 12.6f), 0);
    lockers(w, w.wallAt(weld, 0, 8.4f), -1.4f, 6, kSteel * .7f, 1.9f);
    // ---- the press: an iron hand press, a wall of type, bills drying on lines
    {
        const Face k = w.free(26.0f, 5.4f, kToFront, kFoot);
        NyPart& p = w.thing(k);
        Mesh& m = p.of(K::Metal);
        for (float x : { -.55f, .55f }) crate(m, k, x - .08f, x + .08f, 0, 1.75f, -.12f, .12f, iron, kNoFoot);
        crate(m, k, -.63f, .63f, 1.75f, 1.98f, -.14f, .14f, iron * 1.3f, 0);
        lathe(m, k.at(0, 1.98f, 0), { { .10f, 0 }, { .16f, .10f }, { .05f, .2f }, { 0, .28f } }, kGold, 9);
        rod(m, k.at(0, 1.2f, 0), k.at(0, 1.75f, 0), .06f, .06f, kChrome, 8);
        crate(m, k, -.42f, .42f, 1.08f, 1.2f, -.35f, .35f, iron * 1.4f, 0);
        crate(m, k, -.44f, .44f, .82f, .90f, -.9f, .9f, kSteel, 0);
        for (float x : { -.4f, .34f }) crate(m, k, x, x + .06f, .72f, .82f, -.95f, .95f, iron, 0);
        for (float d : { -.85f, .85f }) crate(m, k, -.36f, .36f, 0, .72f, d - .05f, d + .05f, iron, kNoFoot);
        beam(m, k.at(0, 1.35f, 0), k.at(-.95f, 1.42f, .28f), .025f, kChrome);
        crate(p.of(K::Paper), k, -.30f, .30f, .90f, .912f, .42f, .86f, kPaper, 0);
        solidOn(w.s, k, -.64f, .64f, 0, 1.98f, -.95f, .95f, Surface::Metal);
        w.person(k, -1.15f, .35f, Act::Work, "leans on the bar with a whole person");
        serve(w, k, 0, 1.4f, NyUse::Work, kParcels, "Paste up twenty bills round Kings");
    }
    {
        const Face k = w.wallAt(press, 1, 6.0f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Wood), k, -3.0f, 3.0f, 0, 1.1f, 0, .62f, kOak * 1.2f, kNoFoot);
        for (int i = 0; i < 6; ++i)
            for (int r = 0; r < 9; ++r) {
                crate(p.of(K::Wood), k, -2.96f + 1.0f * (float)i, -2.04f + 1.0f * (float)i, .07f + .112f * (float)r, .165f + .112f * (float)r, .62f,
                    .635f, kOak * 1.6f, 0);
                crate(p.of(K::Metal), k, -2.56f + 1.0f * (float)i, -2.44f + 1.0f * (float)i, .10f + .112f * (float)r, .13f + .112f * (float)r, .635f,
                    .65f, kBrass, 0);
            }
        for (int i = 0; i < 2; ++i)
            block(p.of(K::Wood), k.at(-1.5f + 3.0f * (float)i, 1.32f, .32f), k.r * 1.4f, normalize(kUp + k.n * .6f) * .02f,
                normalize(k.n - kUp * .6f) * .34f, kOak * 1.4f);
        solidOn(w.s, k, -3.0f, 3.0f, 0, 1.3f, 0, .65f);
        w.person(k, -1.4f, 1.1f, Act::Work, "sets a line backwards without a mirror");
        const std::string abc = "ABCDEFGHJKLM";
        for (int i = 0; i < 12; ++i) {
            crate(p.of(K::Softwood), k, -2.9f + .49f * (float)i, -2.5f + .49f * (float)i, 2.0f, 2.5f, 0, .06f, kPine * (i & 1 ? .9f : 1.1f), 0);
            written(p.of(K::Wood), k, -2.7f + .49f * (float)i, 2.08f, .34f, .36f, abc.substr((size_t)i, 1), .065f, kOxblood);
        }
    }
    for (int l = 0; l < 2; ++l) {
        const float z = 8.6f + 2.0f * (float)l;
        beam(w.h.thing(28, z).of(K::Linen), w.h.at(b0 + .02f, 3.3f, z), w.h.at(b1 - .02f, 3.3f, z), .006f, kLinen);
        static const char* const word[5] = { "MOTH", "DANCE", "RENT", "EEL", "SOUP" };
        for (int i = 0; i < 8; ++i) {
            const Face k = w.free(22.8f + 1.55f * (float)i, z, kToFront, 0);
            NyPart& p = w.thing(k);
            const Vec3 c = kCloths[(i + l * 2) % 6];
            for (float s : { 1.0f, -1.0f })
                facing(p.of(K::Plaster), k.n * s, k.at(-.32f, 2.35f, .003f * s), k.at(.32f, 2.35f, .003f * s), k.at(.32f, 3.29f, .003f * s),
                    k.at(-.32f, 3.29f, .003f * s), kPaper);
            written(p.of(K::Plaster), k, 0, 2.95f, .20f, .56f, word[(i * 2 + l) % 5], .008f, c);
            for (int j = 0; j < 3; ++j)
                panel(p.of(K::Plaster), k, -.24f, .24f - .08f * (float)j, 2.50f + .12f * (float)j, 2.55f + .12f * (float)j, .008f, c * .7f);
        }
    }
    counterTop(w, shifted(w.wallAt(press, 3, 10.6f), 0, .72f), -1.6f, 1.6f, .92f, .66f, K::Wood, kOak, kOak * 1.4f);
    parcels(w, w.wallAt(press, 2, 33.0f), -1.4f, 1.4f, .7f, 1.3f, 55);
    w.person(w.free(30.4f, 11.6f, kToFront, kFoot), 0, 0, Act::Look, "hunts the one with the mistake in it", true);
    dish(w, 26.0f, g, 5.4f, 92, iron, .5f);
    dish(w, 32.0f, g, 5.8f, 84, iron, .5f);
    // ---- puppets: forty of them watching, a small stage, a bench of heads
    for (int i = 0; i < 21; ++i) {
        const Vec3 o = w.h.at(b0 + .9f + 1.85f * (float)(i % 7), 3.75f, 24.0f + .75f * (float)(i / 7));
        puppet(w.h.things.at(o), o, 1.15f + .25f * w.g.f(), kCloths[(i * 5) % 6], i % 3);
    }
    for (int r = 0; r < 3; ++r)
        beam(w.h.form(28, 24).of(K::Wood), w.h.at(b0 + .02f, 3.79f, 24.0f + .75f * (float)r), w.h.at(b1 - .02f, 3.79f, 24.0f + .75f * (float)r), .03f,
            kOldWood * 1.6f);
    {
        const Face k = w.free(32.9f, 19.4f, kToLeft, kFoot);
        NyPart& p = w.thing(k);
        Mesh& m = p.of(K::Wood);
        crate(m, k, -1.5f, 1.5f, 0, 1.0f, -1.1f, 0, kRed * .8f, kNoFoot);
        for (float x : { -1.5f, 1.35f }) crate(m, k, x, x + .15f, 1.0f, 2.5f, -1.1f, .0f, kRed, 0);
        crate(m, k, -1.62f, 1.62f, 2.5f, 2.95f, -1.15f, .06f, kRed * 1.1f, 0);
        written(p.of(K::GoldLeaf), k, 0, 2.62f, .22f, 2.8f, "THE SMALL OPERA", .066f, kGold * 1.4f);
        panel(p.of(K::Plaster), k, -1.35f, 1.35f, 1.0f, 2.5f, -1.0f, kSkyBlue);
        for (float s : { -1.0f, 1.0f })
            curtain(p.of(K::Velvet), k, s < 0 ? -1.35f : .75f, s < 0 ? -.75f : 1.35f, 1.0f, 2.5f, -.12f, .04f, .16f, kOxblood * 1.4f);
        puppet(p, k.at(-.35f, 2.36f, -.5f), .95f, kYellow, 1);
        puppet(p, k.at(.35f, 2.36f, -.5f), .95f, kNavy * 2.0f, 2);
        solidOn(w.s, k, -1.5f, 1.5f, 0, 2.9f, -1.1f, .02f);
        for (int i = 0; i < 6; ++i) {
            const Face s = turnedBack(shifted(k, -.9f + .9f * (float)(i % 3), 1.6f + .8f * (float)(i / 3)));
            chair(w.thing(s), s, Seat::Stool, kCloths[i]);
            if (i % 3 != 1) w.person(s, 0, 0, Act::Sit, i & 1 ? "believes every word" : "saw the hand, does not care", true);
            else if (i == 1) sit(w, s, 0, 0, "Front row at the small opera");
        }
    }
    {
        const Face k = w.wallAt(doll, 0, 26.0f);
        counterTop(w, shifted(k, 0, .72f), -3.2f, 3.2f, .92f, .70f, K::Softwood, kOak, kPine);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 9; ++i) {
            const Vec3 o = k.at(-2.8f + .62f * (float)i, .94f, .30f);
            rod(p.of(K::Wood), o, o + kUp * .16f, .02f, .02f, kOak, 5);
            ball(p.of(K::Linen), o + kUp * .27f, Vec3(.10f, .125f, .10f), i % 3 ? kLinen : kPine, 7, 10);
            blob(p.of(K::Plaster), o + kUp * .26f + k.n * .11f, k.r * .02f, kUp * .025f, k.n * (.03f + .015f * (float)(i % 4)),
                i & 1 ? kRed : kLinen * .9f, 4, 6);
            if (i % 3)
                for (float s : { -.035f, .035f })
                    ball(p.of(K::Moulded), o + kUp * .30f + k.n * .09f + k.r * s, Vec3(.014f, .02f, .015f), kBlack, 3, 6);
        }
        shelving(w, shifted(k, 0, 0, 1.0f), -3.2f, 3.2f, 1.6f, .25f, 3, Stock::Paint, Stock::Jars, kPine);
        w.person(k, .5f, 1.12f, Act::Work, "paints an eyebrow, holding a breath");
        w.person(k, -1.9f, 1.12f, Act::Work, "carves a chin out of lime wood");
    }
    dish(w, 26.0f, g, 17.4f, 88, iron, .5f);
    dish(w, 31.0f, g, 21.4f, 76, iron, .5f);

    // ======== upstairs ========
    for (float z : { 4.0f, 11.0f, 17.0f }) globe(w, 19.5f, ceil_, z, .2f, 66, .9f);
    pictures(w, w.wallAt(land, 1, 11.0f), -3.4f, 3.4f, 1.5f, 11, 977);
    {
        const Face k = w.wallAt(land, 0, 19.5f);
        sofa(w, k, 1.9f, kMustard * .8f);
        w.person(k, .4f, .42f, Act::Sit, "is between commissions", true);
    }
    // The painter: four big canvases and the one that will not come right, a floor of drips.
    for (int i = 0; i < 4; ++i) {
        const Face k = i < 2 ? w.wallAt(oil, 1, 3.0f + 7.4f * (float)i) : w.wallAt(oil, 2, 6.2f + 5.2f * (float)(i - 2));
        painting(w.h, k, 0, .55f, i < 2 ? 2.8f : 3.6f, 2.5f,
            i == 0   ? Picture::Strokes
            : i == 1 ? Picture::Discs
            : i == 2 ? Picture::Bars
                     : Picture::Strokes,
            kPine);
        if (i != 1)
            look(w, k, .8f, 1.4f,
                i == 0   ? "RIVER, SULKING. Oil on sailcloth"
                : i == 2 ? "TUESDAY 4. Not for sale, for sale"
                         : "MY LANDLORD AS WEATHER");
    }
    {
        const Face k = w.free(9.4f, 6.0f, kToFront, one);
        NyPart& p = w.thing(k);
        for (float s : { -.8f, .8f }) beam(p.of(K::Softwood), k.at(s, 0, .15f), k.at(s * .5f, 2.5f, -.1f), .03f, kPine);
        beam(p.of(K::Softwood), k.at(0, 0, -.9f), k.at(0, 2.4f, -.12f), .03f, kPine);
        crate(p.of(K::Softwood), k, -1.0f, 1.0f, .55f, .60f, .02f, .2f, kPine, 0);
        crate(p.of(K::Plaster), k, -.95f, .95f, .60f, 2.0f, .06f, .10f, kFoam, 0);
        for (int i = 0; i < 26; ++i) {
            const float x = w.g.in(-.8f, .7f), y = w.g.in(.7f, 1.8f);
            beam(p.of(K::Plaster), k.at(x, y, .112f + .0012f * (float)i),
                k.at(x + w.g.in(-.22f, .22f), y + w.g.in(-.15f, .15f), .112f + .0012f * (float)i), w.g.in(.012f, .035f), kCloths[i % 6] * 1.3f);
        }
        solidOn(w.s, k, -.9f, .9f, 0, 2.2f, -.5f, .2f);
        w.person(k, .2f, 1.0f, Act::Work, "hates it, adds blue");
        const Face t = w.free(12.4f, 5.4f, kToLeft, one);
        squareTable(w, t, 1.6f, .8f, kPine, 0);
        for (int i = 0; i < 16; ++i) {
            const Vec3 o = t.at(-.65f + .18f * (float)(i % 8), .755f, -.22f + .32f * (float)(i / 8));
            if (i % 3) {
                rod(w.thing(t).of(K::Metal), o + kUp * .02f, o + kUp * .02f + t.n * .13f, .02f, .008f, kCloths[i % 6] * 1.2f, 6);
            } else {
                lathe(w.thing(t).of(K::Brushed), o, { { .045f, 0 }, { .045f, .12f }, { 0, .11f } }, kSteel, 8);
                for (int b = 0; b < 4; ++b)
                    beam(w.thing(t).of(K::Wood), o + kUp * .05f,
                        o + kUp * .28f + Vec3(.04f * std::cos(1.6f * (float)b), 0, .04f * std::sin(1.6f * (float)b)), .006f, kPine);
            }
        }
    }
    for (int i = 0; i < 60; ++i) {
        const Vec3 o = w.h.at(9.4f + 2.4f * (w.g.f() + w.g.f() - 1), one + .006f + .0004f * (float)i, 5.2f + 2.4f * (w.g.f() + w.g.f() - 1));
        const float r = w.g.in(.02f, .10f);
        Mesh& m = w.small.at(o).of(K::Plaster);
        for (int k = 0; k < 7; ++k) {
            const float a = TWO_PI * (float)k / 7.0f, b = TWO_PI * (float)(k + 1) / 7.0f;
            tri(m, kUp, o, o + Vec3(r * std::cos(a), 0, r * std::sin(a)), o + Vec3(r * std::cos(b), 0, r * std::sin(b)), kCloths[i % 6] * 1.2f);
        }
    }
    {
        const Face k = w.free(15.0f, 8.6f, kToLeft, one);
        sofa(w, k, 2.0f, kOxblood);
        w.person(k, -.3f, .42f, Act::Sit, "has posed since ten, may a person scratch", true);
    }
    dish(w, 8.6f, ceil_, 4.0f, 110, iron, .7f);
    dish(w, 13.6f, ceil_, 9.0f, 80, iron, .7f);
    // Dancers: a rail, a wall of mirror, a pianist who has seen it all.
    {
        const Face k = w.wallAt(dance, 2, 10.6f);
        mirrorOn(w, k, -5.6f, 5.6f, .25f, 2.7f, kPine);
        for (float y : { .85f, 1.12f }) beam(w.thing(k).of(K::Wood), k.at(-5.8f, y, .26f), k.at(5.8f, y, .26f), .026f, kOak * 1.6f);
        for (int i = 0; i < 5; ++i)
            beam(w.thing(k).of(K::Metal), k.at(-5.4f + 2.7f * (float)i, 1.12f, .26f), k.at(-5.4f + 2.7f * (float)i, .95f, .0f), .018f, iron);
        piano(w, turnedBack(shifted(w.wallAt(dance, 1, 19.6f), 0, .72f)), false);
        w.person(w.wallAt(dance, 1, 19.6f), 0, 1.22f, Act::Sit, "plays the same eight bars for a wage");
        static const char* const t[7] = { "holds the leg there, shaking", "counts, silently, wrong", "falls, makes it part of it",
            "jumps, and is late coming down", "watches the mirror, not the teacher", "is a tree, unwillingly", "marks it with the hands" };
        for (int i = 0; i < 7; ++i)
            w.person(w.free(6.0f + 1.9f * (float)(i % 4) + .9f * (float)(i / 4), 18.6f + 2.6f * (float)(i / 4), kToBack, one), 0, 0, Act::Dance, t[i],
                true);
        w.person(w.free(10.4f, 24.6f, kToFront, one), 0, 0, Act::Stand, "claps the time with a stick", true);
        sit(
            w,
            [&] {
                const Face b = w.wallAt(dance, 0, 7.4f);
                bench(w, b, -1.4f, 1.4f, kPine, false);
                return b;
            }(),
            .4f, .24f, "Watch the class");
        globe(w, 8.0f, ceil_, 19.6f, .22f, 86, .6f);
        globe(w, 13.4f, ceil_, 19.6f, .22f, 86, .6f);
    }
    // The photographer: a roll of paper sky, lamps on legs, a stuffed lion.
    {
        const Face k = w.wallAt(photo, 1, 6.2f);
        NyPart& p = w.h.forms.at(k.o);
        Vec3 a = k.at(0, 3.6f, .22f);
        for (int i = 1; i <= 10; ++i) {
            const float t = (float)i / 10.0f;
            const Vec3 b = t < .7f ? k.at(0, lerpf(3.6f, .55f, t / .7f), .22f)
                                   : k.at(0, .55f * (1 - std::sin((t - .7f) / .3f * .5f * PI)) + .012f,
                                         .22f + 2.4f * (1 - std::cos((t - .7f) / .3f * .5f * PI)));
            const Vec3 c = cross(b - a, k.r), n = normalize(c) * (dot(c, k.n + kUp) > 0 ? 1.0f : -1.0f);
            facing(p.of(K::Plaster), n, a - k.r * 1.6f, a + k.r * 1.6f, b + k.r * 1.6f, b - k.r * 1.6f, kSkyBlue * 1.2f);
            a = b;
        }
        rod(p.of(K::Wood), k.at(-1.8f, 3.62f, .2f), k.at(1.8f, 3.62f, .2f), .07f, .07f, kLinen, 9);
        const Face pose = shifted(k, 0, 1.9f);
        chair(w.thing(pose), pose, Seat::Stool, kRed);
        w.person(pose, 0, 0, Act::Sit, "sits as if to be painted on a coin", true);
        for (float x : { -1.7f, 1.7f }) {
            const Face l = shifted(k, x, 3.2f);
            NyPart& t = w.thing(l);
            for (int i = 0; i < 3; ++i) {
                const float r = 2.1f * (float)i;
                beam(t.of(K::Metal), l.at(0, .9f, 0), l.o + Vec3(.4f * std::cos(r), 0, .4f * std::sin(r)), .012f, iron);
            }
            beam(t.of(K::Metal), l.at(0, .9f, 0), l.at(0, 2.1f, 0), .015f, iron);
            const Vec3 to = normalize(k.at(0, 1.2f, 1.9f) - l.at(0, 2.1f, 0));
            rod(t.of(K::Brushed), l.at(0, 2.1f, 0), l.at(0, 2.1f, 0) + to * .28f, .09f, .24f, kSteel, 10);
            rod(t.glow, l.at(0, 2.1f, 0) + to * .285f, l.at(0, 2.1f, 0) + to * .29f, .20f, .20f, kDay, 10);
            solidOn(w.s, l, -.12f, .12f, 0, 2.2f, -.12f, .12f, Surface::Metal);
        }
        w.s.out.lamps.push_back({ k.at(0, 2.2f, 3.0f), kDay, 120, 9, 0, 0 });
        const Face c = shifted(k, 0, 4.6f);
        NyPart& t = w.thing(c);
        for (int i = 0; i < 3; ++i) {
            const float r = 2.1f * (float)i + .5f;
            beam(t.of(K::Wood), c.at(0, 1.2f, 0), c.o + Vec3(.45f * std::cos(r), 0, .45f * std::sin(r)), .02f, kOak * 1.4f);
        }
        const Face kb = turnedBack(c);
        crate(t.of(K::Wood), kb, -.17f, .17f, 1.2f, 1.56f, -.14f, .08f, kOak * 1.5f, 0);
        for (int i = 0; i < 4; ++i)
            crate(t.of(K::Plaster), kb, -.14f + .008f * (float)i, .14f - .008f * (float)i, 1.24f, 1.52f, .08f + .05f * (float)i,
                .12f + .05f * (float)i, i & 1 ? kBlack : kBlack * 1.6f, 0);
        rod(t.of(K::Bronze), kb.at(0, 1.38f, .28f), kb.at(0, 1.38f, .36f), .055f, .06f, kBrass, 10);
        solidOn(w.s, c, -.25f, .25f, 0, 1.6f, -.3f, .25f);
        w.person(c, 0, .65f, Act::Work, "says think of someone you owe");
        serve(w, c, 1.1f, .4f, NyUse::Work, kPhoto, "Sit for a portrait");
        const Face z = w.free(24.0f, 11.2f, kToFront, one);
        NyPart& q2 = w.thing(z);
        Mesh& m = q2.of(K::Plaster);
        const Vec3 fur = kMustard * .9f;
        blob(m, z.at(0, .72f, -.25f), z.r * .26f, kUp * .28f, z.n * .62f, fur, 7, 11);
        ball(m, z.at(0, 1.08f, .38f), Vec3(.34f, .36f, .30f), kOak * 1.3f, 7, 12);
        ball(m, z.at(0, 1.06f, .58f), Vec3(.19f, .21f, .17f), fur * 1.1f, 6, 10);
        blob(m, z.at(0, .98f, .74f), z.r * .09f, kUp * .07f, z.n * .08f, kLinen, 4, 8);
        ball(m, z.at(0, 1.03f, .81f), Vec3(.03f, .025f, .02f), kBlack, 3, 6);
        for (float s : { -1.0f, 1.0f }) {
            ball(m, z.at(.075f * s, 1.12f, .735f), Vec3(.022f, .026f, .016f), kBlack, 3, 6);
            for (float d : { -.65f, .15f }) rod(m, z.at(.15f * s, .6f, d), z.at(.16f * s, 0, d), .075f, .07f, fur, 7);
        }
        solidOn(w.s, z, -.35f, .35f, 0, 1.4f, -.9f, .85f);
        look(w, z, 0, 1.5f, "The lion. Moths have the back half");
    }
    pictures(w, w.wallAt(photo, 2, 30.6f), -4.0f, 4.0f, 1.3f, 14, 981);
    pictures(w, w.wallAt(photo, 2, 30.6f), -4.0f, 4.0f, 1.95f, 12, 983);
    rail(w, w.wallAt(photo, 3, 10.4f), -1.5f, 1.5f, 12, 61);
    globe(w, 25.0f, ceil_, 5.0f, .2f, 50, .8f);
    {
        const Face k = w.wallAt(photo, 3, 2.8f);
        mirrorOn(w, k, -.6f, .6f, .9f, 2.1f, kGold);
        w.person(k, 0, .8f, Act::Look, "practises looking natural");
    }
    // The weaver: two looms, a wall of wool sorted by a rainbow with opinions.
    loom(w, w.free(25.6f, 20.0f, kToRight, one));
    loom(w, w.free(30.8f, 20.0f, kToRight, one));
    for (int i = 0; i < 2; ++i) {
        const Face k = w.free(27.0f + 5.2f * (float)i, 20.0f, kToLeft, one);
        bench(w, turnedBack(shifted(k, 0, 0)), -.6f, .6f, kPine, false);
        w.person(shifted(k, 0, -.24f), 0, 0, Act::Sit, i ? "beats the weft, twice, always twice" : "throws the shuttle without looking", true);
    }
    {
        const Face k = w.wallAt(yarn, 1, 19.8f);
        NyPart& p = w.thing(k);
        const float c0 = -4.6f;
        for (int i = 0; i < 16; ++i)
            for (int r = 0; r < 5; ++r) {
                const float x = c0 + .58f * (float)i, y = .25f + .5f * (float)r;
                crate(p.of(K::Softwood), k, x, x + .03f, y, y + .5f, 0, .38f, kPine, 0);
                if (!i) crate(p.of(K::Softwood), k, c0, c0 + 9.3f, y - .015f, y + .015f, .002f, .385f, kPine * 1.1f, 0);
                const float h = (float)i / 16.0f * TWO_PI;
                const Vec3 col = Vec3(.32f + .28f * std::cos(h), .28f + .22f * std::cos(h - 2.1f), .28f + .26f * std::cos(h + 2.1f)) *
                                 (.65f + .13f * (float)r);
                for (int j = 0; j < 2; ++j)
                    rod(p.of(K::Plaster), k.at(x + .18f + .24f * (float)j, y + .16f, .04f),
                        k.at(x + .18f + .24f * (float)j, y + .16f, .40f + .03f * (float)((i + j + r) % 3)), .12f, .12f, col * (j ? 1.0f : 1.15f), 7);
            }
        crate(p.of(K::Softwood), k, c0, c0 + 9.3f, 2.75f, 2.79f, .0f, .39f, kPine, 0);
        solidOn(w.s, k, c0, c0 + 9.3f, 0, 2.8f, 0, .4f);
        w.person(k, 1.0f, .95f, Act::Look, "decides between two reds for an hour");
        look(w, k, -2.0f, .95f, "Four hundred colours, one of them right");
    }
    for (int i = 0; i < 3; ++i) {
        const Face k = w.wallAt(yarn, 2, 24.0f + 4.2f * (float)i);
        NyPart& p = w.h.forms.at(k.o);
        beam(p.of(K::Wood), k.at(-1.4f, 3.4f, .05f), k.at(1.4f, 3.4f, .05f), .03f, kOak);
        for (int a = 0; a < 9; ++a)
            for (int b = 0; b < 10; ++b) {
                const int d = std::abs(a - 4) + std::abs(b % 6 - 3) + i;
                panel(p.of(K::Plaster), k, -1.3f + .29f * (float)a, -1.01f + .29f * (float)a, .7f + .27f * (float)b, .97f + .27f * (float)b, .03f,
                    kCloths[(d + i) % 6] * (.8f + .1f * (float)(d % 3)));
            }
    }
    dish(w, 25.6f, ceil_, 20.0f, 88, kOxblood, .8f);
    dish(w, 31.0f, ceil_, 20.0f, 80, kOxblood, .8f);

    // ---- the things that come to live in a studio and are never carried out again
    auto stack = [&](const Face& k, float x, int n, float wide, float deep, const Vec3& a, const Vec3& b) {
        for (int i = 0; i < n; ++i)
            crate(w.thing(k).of(K::Plaster), k, x - .5f * wide + .01f * (float)(i * 3 % 4), x + .5f * wide - .01f * (float)(i % 3),
                .12f + .09f * (float)i, .205f + .09f * (float)i, .06f + .01f * (float)(i % 2), deep, i & 1 ? a : b, 0);
        crate(w.thing(k).of(K::Planks), k, x - .55f * wide, x + .55f * wide, 0, .115f, .02f, deep + .05f, kOldWood * 1.6f, 0);
        solidOn(w.s, k, x - .55f * wide, x + .55f * wide, 0, .12f + .09f * (float)n, .02f, deep + .05f);
    };
    auto rug = [&](float u, float z, float y, float x, float d, const Vec3& a, const Vec3& b) {
        Mesh& m = w.h.form(u, z).of(K::Plaster);
        for (int i = 0; i < 3; ++i)
            w.s.box(m, u - x + .28f * (float)i, u + x - .28f * (float)i, y + .003f * (float)i, y + .010f + .005f * (float)i, z - d + .28f * (float)i,
                z + d - .28f * (float)i, i & 1 ? b : a);
    };
    {
        squareTable(w, w.free(5.6f, 8.6f, kToRight, kFoot), 2.4f, 1.0f, kOldWood * 1.7f, 0);
        for (int i = 0; i < 12; ++i)
            pot(w.h.thing(5.6f, 8.6f).of(K::Stone), w.h.at(5.35f + .5f * (float)(i % 2), kFoot + .755f, 7.6f + .38f * (float)(i / 2)), .26f, i * 3,
                kGlaze[i % 5]);
        w.person(w.free(6.6f, 9.2f, kToLeft, kFoot), 0, 0, Act::Look, "turns each one so the bad side is hidden");
        for (int i = 0; i < 6; ++i) {
            const Vec3 o = w.h.at(11.6f + .42f * (float)(i % 3), kFoot, 11.8f + .42f * (float)(i / 3));
            lathe(w.h.things.at(o).of(K::Plaster), o, { { .15f, 0 }, { .18f, .34f }, { .16f, .34f }, { 0, .28f } },
                i & 1 ? kFoam : kGlaze[i % 5] * 1.3f, 9);
        }
        w.s.solid(11.4f, 12.7f, kFoot, .52f, 11.6f, 12.45f, Surface::Wood);
        rug(8.0f, 2.0f, kFoot, 1.6f, .8f, kClay * 1.6f, kLinen);
    }
    {
        squareTable(w, w.free(6.0f, 24.6f, kToFront, kFoot), 2.6f, 1.1f, kSteel * .5f, 0);
        stack(w.wallAt(weld, 0, 5.4f), 0, 9, 1.1f, .8f, kRust * 1.5f, kSteel * .7f);
        const Face k = w.free(6.2f, 16.0f, kToBack, kFoot);
        NyPart& p = w.thing(k);
        Mesh& m = p.of(K::Metal);
        for (int i = 0; i < 5; ++i) {
            const float a = TWO_PI * (float)i / 5.0f;
            const Vec3 o = k.at(.7f * std::cos(a), 1.1f + .1f * (float)i, .7f * std::sin(a));
            beam(m, k.at(0, 0, 0), o, .03f, kRust * 1.5f);
            lathe(m, o, { { .02f, 0 }, { .20f, .12f }, { .26f, .30f }, { .23f, .30f }, { 0, .06f } }, i & 1 ? kCopper : kSteel * .8f, 8);
        }
        lathe(m, k.o, { { .5f, 0 }, { .5f, .05f }, { .08f, .12f } }, kIron * 1.6f, 11);
        solidOn(w.s, k, -.6f, .6f, 0, 1.7f, -.6f, .6f, Surface::Metal);
        look(w, k, 0, 1.0f, "FLOWERS FOR A SHIPYARD. Mind the petals");
        shelving(w, w.wallAt(weld, 1, 21.6f), -2.0f, 2.0f, 2.2f, .5f, 4, Stock::Gadgets, Stock::Crates, kSteel * .5f, K::Brushed);
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = w.h.at(13.2f + .7f * (float)(i % 2), kFoot, 14.4f + .7f * (float)(i / 2));
            lathe(w.h.things.at(o).of(K::Metal), o, { { .28f, 0 }, { .28f, .86f }, { 0, .86f } }, i & 1 ? kSkyBlue * .7f : kRust * 1.6f, 12);
        }
        w.s.solid(12.9f, 14.2f, kFoot, 1.0f, 14.1f, 15.4f, Surface::Metal);
    }
    {
        stack(w.wallAt(press, 0, 24.0f), 0, 8, 1.2f, .8f, kPaper, kFoam);
        stack(w.wallAt(press, 2, 24.6f), 0, 10, 1.2f, .8f, kPaper, kYellow * .8f);
        stack(w.wallAt(press, 2, 26.4f), 0, 6, 1.2f, .8f, kPaper, kSkyBlue);
        squareTable(w, w.free(30.4f, 7.0f, kToRight, kFoot), 2.6f, 1.2f, kOak * 1.4f, 0);
        const Face t = w.free(30.4f, 7.0f, kToRight, kFoot);
        for (int i = 0; i < 8; ++i)
            crate(w.thing(t).of(K::Plaster), t, -1.2f + .31f * (float)i, -.94f + .31f * (float)i, .758f, .77f + .02f * (float)(i % 4), -.35f,
                .05f + .05f * (float)(i % 3), kCloths[i % 6] * 1.3f, 0);
        w.person(t, .2f, -1.0f, Act::Work, "folds four hundred of the same thing", true);
        const Face b = w.free(23.6f, 3.0f, kToBack, kFoot);
        NyPart& p = w.thing(b);
        crate(p.of(K::Ironwork), b, -.6f, .6f, .7f, .82f, -.45f, .45f, kIron * 2.0f, 0);
        for (float x : { -.52f, .52f }) {
            crate(p.of(K::Ironwork), b, x - .06f, x + .06f, 0, 1.4f, -.40f, -.28f, kIron * 1.6f, kNoFoot);
            crate(p.of(K::Ironwork), b, x - .06f, x + .06f, 0, .7f, .30f, .42f, kIron * 1.6f, kNoFoot);
        }
        crate(p.of(K::Brushed), b, -.6f, .6f, 1.05f, 1.3f, -.38f, -.30f, kSteel, 0);
        beam(p.of(K::Enamel), b.at(.6f, 1.2f, -.34f), b.at(1.0f, 1.65f, -.1f), .025f, kRed);
        solidOn(w.s, b, -.62f, .62f, 0, 1.4f, -.46f, .46f, Surface::Metal);
        look(w, b, 0, .9f, "The guillotine has had two fingertips");
    }
    {
        stack(w.wallAt(doll, 3, 24.2f), 0, 5, 1.4f, .7f, kOxblood, kNavy * 2.0f);
        rail(w, w.wallAt(doll, 1, 24.4f), -1.5f, 1.5f, 14, 67);
        squareTable(w, w.free(24.8f, 19.4f, kToRight, kFoot), 2.4f, 1.1f, kPine * .9f, 0);
        {
            const Face t = w.free(24.8f, 19.4f, kToRight, kFoot);
            NyPart& p = w.thing(t);
            for (int i = 0; i < 9; ++i) {
                const float x = -1.0f + .25f * (float)i;
                if (i % 3 == 0) {
                    rod(p.of(K::Plaster), t.at(x, .82f, -.2f), t.at(x + .16f, .82f, -.1f), .06f, .06f, kCloths[i % 6], 8);
                } else
                    crate(p.of(K::Plaster), t, x, x + .2f, .757f, .764f + .008f * (float)i, -.3f + .05f * (float)i, .1f + .04f * (float)i,
                        kCloths[(i * 2) % 6], 0);
            }
            w.person(t, 0, -1.0f, Act::Work, "sews trousers for a leg of eleven centimetres", true);
        }
        rug(31.0f, 19.4f, kFoot, 1.4f, 1.7f, kOxblood, kMustard);
        for (int i = 0; i < 3; ++i)
            crates(w, w.free(22.6f, 14.6f + .8f * (float)i, kToRight, kFoot), 1 + (i + 1) % 3, kPine * .8f, 73u + (uint32_t)i);
    }
    {
        for (int i = 0; i < 7; ++i) {
            const Face k = w.wallAt(oil, 0, 9.0f);
            const float d = .06f + .075f * (float)i;
            NyPart& p = w.thing(k);
            block(p.of(K::Wood), k.at(-.1f + .03f * (float)(i % 3), .82f, d + .10f), k.r * (.75f + .05f * (float)(i % 3)),
                normalize(kUp - k.n * .12f) * .80f, k.n * .02f, i & 1 ? kLinen : kPine * 1.1f);
        }
        solidOn(w.s, w.wallAt(oil, 0, 9.0f), -1.0f, .9f, 0, 1.6f, 0, .75f);
        stack(w.wallAt(oil, 2, 14.8f), 0, 4, 1.2f, .8f, kLinen, kOldWood * 1.8f);
        shelving(w, w.wallAt(oil, 1, 7.6f), -1.1f, 1.1f, 2.0f, .35f, 5, Stock::Paint, Stock::Jars, kPine);
        rug(14.2f, 8.6f, one, 1.5f, 1.3f, kNavy * 2.0f, kMustard);
        plantIn(w, w.free(5.0f, 11.8f, kToRight, one), 1.7f, kFoam);
        const Face k = w.free(8.9f, 11.6f, kToFront, one);
        squareTable(w, k, 1.8f, .8f, kOak, 0);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 6; ++i)
            lathe(p.of(K::Stone), k.at(-.6f + .2f * (float)i, .755f, .1f * (float)(i % 3 - 1)),
                { { .035f, 0 }, { .04f, .16f }, { .014f, .22f }, { .014f, .29f }, { 0, .29f } }, i & 1 ? kBottle * 1.6f : kLeather * 2.0f, 7);
    }
    {
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = w.h.at(5.0f + .55f * (float)i, one, 14.0f);
            blob(w.h.things.at(o).of(K::Plaster), o + kUp * .16f, plan.r * .24f, kUp * .16f, plan.in * .17f, kCloths[i], 5, 8);
        }
        for (int i = 0; i < 5; ++i)
            rod(w.h.thing(14.8f, 25).of(K::Plaster), w.h.at(12.6f + .17f * (float)i, one + .09f, 24.8f),
                w.h.at(12.6f + .17f * (float)i, one + .09f, 26.2f), .085f, .085f, kCloths[(i + 1) % 6], 9);
        w.s.solid(12.5f, 13.4f, one, one + .3f, 24.8f, 26.2f, Surface::Wood);
        hangCoats(w, w.wallAt(dance, 0, 11.6f), -1.6f, 1.6f, 9);
        for (int i = 0; i < 3; ++i) bill(w, shifted(w.wallAt(dance, 1, 23.6f), -1.0f + 1.6f * (float)i, 0), 0, 1.2f, 1.0f, 1.5f, 1051u + (uint32_t)i);
        radiator(w, w.wallAt(dance, 0, 14.6f), -.7f, .7f);
    }
    {
        for (int i = 0; i < 6; ++i) {
            const Vec3 a = w.h.at(35.0f - .2f * (float)i, one, 1.0f);
            rod(w.h.things.at(a).of(K::Plaster), a + kUp * .02f, a + kUp * 3.0f + plan.in * -.02f, .085f, .085f, kCloths[i], 9);
        }
        w.s.solid(33.8f, 35.2f, one, one + 3.0f, .85f, 1.15f, Surface::Wood);
        const Face k = w.free(30.0f, 11.6f, kToFront, one);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 2; ++i)
            lathe(p.of(K::Plaster), k.at(-1.4f + 1.0f * (float)i, 0, 0),
                { { .28f, 0 }, { .28f, .1f }, { .19f, .16f }, { .16f, 1.2f + .5f * (float)i }, { .26f, 1.3f + .5f * (float)i },
                    { .26f, 1.4f + .5f * (float)i }, { 0, 1.4f + .5f * (float)i } },
                kFoam, 13);
        for (int i = 0; i < 10; ++i) {
            const float a = 1.2f + 3.9f * (float)i / 10.0f, b = 1.2f + 3.9f * (float)(i + 1) / 10.0f;
            auto at = [&](float t, bool in) {
                return k.at(1.1f + (in ? .55f : .85f) * std::cos(t) + (in ? .22f : 0), 1.0f + (in ? .72f : .85f) * std::sin(t), .05f);
            };
            for (float s : { 1.0f, -1.0f })
                facing(p.of(K::Plaster), k.n * s, at(a, false) - k.n * (.05f - .03f * s), at(b, false) - k.n * (.05f - .03f * s),
                    at(b, true) - k.n * (.05f - .03f * s), at(a, true) - k.n * (.05f - .03f * s), kYellow * 1.1f);
        }
        solidOn(w.s, k, -1.7f, 1.7f, 0, 1.8f, -.3f, .3f);
        look(w, k, .9f, .9f, "A moon, two columns, a lion: everything");
        sofa(w, w.free(22.9f, 4.0f, kToRight, one), 1.8f, kNavy * 2.0f);
        squareTable(w, w.free(26.6f, 8.8f, kToRight, one), 1.8f, .9f, kFoam, 0);
        rug(24.4f, 4.0f, one, 1.2f, 1.6f, kSage, kFoam);
    }
    {
        for (int i = 0; i < 3; ++i) {
            const Vec3 o = w.h.at(23.0f + 1.15f * (float)i, one, 25.4f);
            lathe(w.h.things.at(o).of(K::Metal), o, { { .42f, 0 }, { .46f, .75f }, { .42f, .75f }, { .40f, .66f } }, kCopper * .7f, 14);
            lathe(w.h.things.at(o).of(K::Plaster), o, { { .40f, .66f }, { 0, .665f } }, kCloths[i] * 1.2f, 14);
            w.moves(Mv::Steam, w.free(23.0f + 1.15f * (float)i, 25.4f, kToFront, one + .7f), .22f, 1.0f, .3f * (float)i);
        }
        w.s.solid(22.5f, 25.8f, one, one + .78f, 24.95f, 25.85f, Surface::Metal);
        w.person(w.free(24.2f, 24.4f, kToBack, one), 0, 0, Act::Work, "stirs indigo, has blue arms for life", true);
        for (int i = 0; i < 7; ++i) {
            const Vec3 o = w.h.at(27.6f + .62f * (float)(i % 4), one, 15.0f + .62f * (float)(i / 4));
            lathe(w.h.things.at(o).of(K::Softwood), o, { { .20f, 0 }, { .27f, .26f }, { .25f, .26f }, { 0, .20f } }, kPine * .9f, 10);
            for (int b = 0; b < 3; ++b)
                ball(w.h.things.at(o).of(K::Plaster), o + kUp * .28f + Vec3(.1f * std::cos(2.1f * (float)b), 0, .1f * std::sin(2.1f * (float)b)),
                    Vec3(.09f, .08f, .09f), kCloths[(i + b) % 6] * 1.2f, 4, 7);
        }
        w.s.solid(27.3f, 29.9f, one, one + .4f, 14.7f, 15.95f, Surface::Wood);
        rug(28.2f, 22.6f, one, 2.4f, 1.0f, kOxblood, kNavy * 2.0f);
        hangCoats(w, w.wallAt(yarn, 0, 32.6f), -1.0f, 1.0f, 5);
    }
    // ---- the side yard: the iron stairs up to the roof, bins of offcuts, a cat's dish
    fence(w, .25f, .5f, L, .5f, 2.4f, Fence::Iron, kIron, .9f, 2.6f);
    w.ground(K::Pavement, .2f, L, .3f, 26.7f, kPave * .9f, .034f);
    fence(w, .15f, .6f, .15f, 26.7f, 2.6f, Fence::Boards, kOldWood * 1.2f);
    fence(w, .2f, 26.75f, L, 26.75f, 2.6f, Fence::Boards, kOldWood);
    const Face S = w.outer(v, 3);
    fireStairs(w, S, w.on(v, 3, 8.6f), w.on(v, 3, 15.4f), { one, top }, kRed * .5f);
    dustbins(w, w.free(1.0f, 24.8f, kToRight), 2);
    bulkhead(w, S, w.on(v, 3, 19.4f), 2.9f, 44);
    bulkhead(w, S, w.on(v, 3, 5.0f), 2.9f, 44);
    for (int i = 0; i < 3; ++i) crates(w, w.free(.75f, 17.4f + .8f * (float)i, kToRight), 1 + i, kPine, 7u + (uint32_t)i);
    w.person(w.free(2.0f, 21.8f, kToFront, .034f), 0, 0, Act::Stand, "smokes next to the sign about smoking", true);
    w.label("The Haberman studios", 19.5f, 12);
    nya::Plan raised = plan;
    raised.o.y += top;
    rooftopFarm(raised, out);
}
}}    // namespace pm::kingsin
