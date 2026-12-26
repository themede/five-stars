// KingsInYardsNorth.cpp - the joined yards, the half that backs on Elder Street, and
// the backs of the houses all round.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
// 1: a bed sheet between two poles, a projector on a pile of books, every chair of the house.
void cinema(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0 + .05f, y.u1, y.v0, y.v1, kLeaf * .82f);
    const Face S = w.free(7.6f, 71.0f, kToFront);
    NyPart& q = w.h.form(7.6f, 71);
    for (float s : { -1.0f, 1.0f }) {
        rod(q.of(K::Planks), S.at(3.3f * s, 0, 0), S.at(3.3f * s, 4.7f, 0), .06f, .045f, kOldWood, 7);
        beam(q.of(K::Paper), S.at(3.3f * s, 4.6f, 0), S.at(4.8f * s, .05f, .8f), .009f, kPaper);
        w.s.solid(7.6f + 3.3f * s - .07f, 7.6f + 3.3f * s + .07f, 0, 4.6f, 70.93f, 71.07f, Surface::Wood);
    }
    for (float z : { 1.0f, -1.0f })
        facing(q.of(K::Plaster), S.n * z, S.at(-3.15f, 1.0f, .01f * z), S.at(3.15f, 1.0f, .01f * z), S.at(3.15f, 4.5f, .01f * z),
            S.at(-3.15f, 4.5f, .01f * z), kFoam);
    // What is on tonight: a ship, a moon, two people at a rail. Light, so that it reads at dusk.
    auto lit = [&](float x0, float x1, float y0, float y1, float d, const Vec3& c) { panel(q.glow, S, x0, x1, y0, y1, d, c); };
    lit(-2.9f, 2.9f, 1.2f, 4.3f, .016f, Vec3(.20f, .24f, .30f));
    lit(-2.9f, 2.9f, 1.2f, 2.1f, .020f, Vec3(.08f, .11f, .15f));
    for (int i = 0; i < 9; ++i)
        lit(.9f + .12f * std::sin(2.1f * (float)i) - .22f + .02f * (float)i, .9f + .12f * std::sin(2.1f * (float)i) + .22f - .02f * (float)i,
            1.30f + .085f * (float)i, 1.33f + .085f * (float)i, .024f, Vec3(.60f, .60f, .54f));
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
        tri(q.glow, S.n, S.at(.9f, 3.4f, .024f), S.at(.9f + .42f * std::cos(a), 3.4f + .42f * std::sin(a), .024f),
            S.at(.9f + .42f * std::cos(b), 3.4f + .42f * std::sin(b), .024f), Vec3(.78f, .78f, .70f));
    }
    for (float y2 : { 1.62f, 1.95f }) lit(-2.9f, 2.9f, y2, y2 + .05f, .028f, Vec3(.62f, .62f, .60f));
    for (int i = 0; i < 12; ++i) lit(-2.8f + .5f * (float)i, -2.76f + .5f * (float)i, 1.2f, 1.62f, .028f, Vec3(.62f, .62f, .60f));
    for (float x : { -1.25f, -.62f }) {
        lit(x - .24f, x + .24f, 1.72f, 2.55f, .032f, x < -1 ? Vec3(.03f, .03f, .04f) : Vec3(.66f, .64f, .60f));
        lit(x - .10f, x + .10f, 2.58f, 2.86f, .032f, Vec3(.44f, .40f, .36f));
    }
    lit(-1.47f, -1.03f, 2.82f, 2.88f, .036f, Vec3(.03f, .03f, .04f));
    lit(-1.37f, -1.13f, 2.88f, 3.02f, .036f, Vec3(.03f, .03f, .04f));
    w.s.out.lamps.push_back({ S.at(0, 2.6f, 1.6f), Vec3(.62f, .70f, .90f), 70, 12, 80, 40 });
    look(w, S, -.4f, 4.2f, "The end was cut by the last landlord");
    // Rows: loungers in front, then kitchen chairs, then the wall for late comers.
    static const Vec3 cloth[4] = { { .52f, .10f, .08f }, { .08f, .28f, .46f }, { .54f, .40f, .08f }, { .12f, .32f, .18f } };
    for (int i = 0; i < 4; ++i) {
        const Face f = w.free(4.4f + 2.1f * (float)i, 64.8f, kToBack);
        lounger(w, f, cloth[i]);
        if (i != 1) w.person(f, 0, 0, Act::Sit, i ? "says who did it" : "has a blanket and half of yours", true);
        else sit(w, f, 0, 0, "Front row, on the grass");
    }
    for (int r = 0; r < 2; ++r)
        for (int i = 0; i < 7; ++i) {
            const Face f = w.free(3.9f + 1.12f * (float)i + .3f * (float)r, 62.3f - 1.5f * (float)r, kToBack);
            chair(w.thing(f), f, (i + r) % 3 ? Seat::Slat : Seat::Shell, cloth[(i * 3 + r) % 4] * ((i + r) % 3 ? 1.6f : 1.0f));
            static const char* const who[5] = { "has seen it eleven times", "cries before the sad part", "eats loudly", "came for the cartoon",
                "holds a hand in the dark" };
            if ((i + 2 * r) % 3) w.person(f, 0, 0, Act::Sit, who[(i + r * 2) % 5], true);
        }
    const Face P = w.free(7.6f, 57.6f, kToBack);    // the projector
    squareTable(w, P, 1.1f, .7f, kOldWood * 1.4f, 0);
    NyPart& p = w.thing(P);
    static const Vec3 spine[4] = { { .40f, .08f, .06f }, { .08f, .18f, .34f }, { .20f, .30f, .12f }, { .50f, .38f, .12f } };
    for (int i = 0; i < 4; ++i)
        crate(p.of(K::Plaster), P, -.22f + .015f * (float)i, .20f - .01f * (float)i, .755f + .045f * (float)i, .797f + .045f * (float)i, -.16f, .16f,
            spine[i], 0);
    crate(p.of(K::Brushed), P, -.14f, .10f, .938f, 1.20f, -.18f, .16f, kSteel * .8f, 0);
    rod(p.of(K::Enamel), P.at(0, 1.08f, .16f), P.at(0, 1.09f, .30f), .045f, .055f, kBlack * 1.5f, 10);
    rod(p.glow, P.at(0, 1.09f, .30f), P.at(0, 1.09f, .305f), .045f, .045f, Vec3(.9f, .92f, 1.0f), 10);
    w.moves(Mv::Record, { P.at(-.02f, 1.36f, -.22f), P.r, P.n, 0 }, .14f, 0);
    rod(p.of(K::Brushed), P.at(-.035f, 1.36f, .06f), P.at(-.005f, 1.36f, .06f), .13f, .13f, kSteel, 14);
    w.person(P, .1f, -.8f, Act::Work, "threads the second reel in the dark", true);
    popcorn(w, w.free(12.4f, 57.4f, kToFront));
    w.person(w.free(12.4f, 58.3f, kToFront), 0, 0, Act::Work, "salts, shakes, gives short weight", true);
    serve(w, w.free(12.4f, 57.4f, kToFront), 0, .95f, NyUse::Shop, 0, "Popcorn, in yesterday's paper");
    tree(w, 1.9f, 55.6f, 6.8f, 2.7f);
    tree(w, 13.6f, 68.4f, 5.6f, 2.3f);
    stringLights(w, { 1.9f, 3.2f, 55.6f }, { 15.1f, 3.2f, 57.0f }, .5f, 16);
    bedOf(w, .35f, 1.35f, 58.0f, 70.4f, 0, Crop::Sunflowers);
    bedOf(w, 3.2f, 11.0f, 46.0f, 46.9f, .2f, Crop::Flowers);
    steppingStones(w, 3.9f, 47.4f, 3.9f, 55.6f);
    steppingStones(w, 4.6f, 53.9f, 14.6f, 53.9f);
    picnic(w, 9.4f, 50.6f, kToFront, kPine);
    sit(w, w.free(9.4f, 50.6f, kToFront), .4f, -.68f, "The picnic table by the box office");
}

// 2: the boarding house: seven lines of washing, a horseshoe pit, a stove-pipe smoker.
void drying(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf * .88f);
    for (float v : { 59.6f, 68.4f })
        for (float u : { 16.6f, 19.0f, 21.4f }) washPole(w, u, v, 2.5f);
    for (int i = 0; i < 3; ++i) {
        const float u = 16.6f + 2.4f * (float)i;
        for (float s : { -.38f, .38f }) washing(w, { u + s, 2.40f, 59.6f }, { u + s, 2.40f, 68.4f }, 7);
    }
    for (int i = 0; i < 2; ++i)
        w.moves(Mv::Cloth, { w.h.at(17.8f + 2.4f * (float)i, 2.42f, 59.8f), w.s.plan.in, w.s.plan.r, 8.4f }, .12f, 5, 3.0f + (float)i);
    w.person(w.free(19.6f, 66.0f, kToLeft), 0, 0, Act::Work, "pegs shirts by the tail", true);
    lathe(w.h.thing(20.3f, 65).of(K::Softwood), w.h.at(20.2f, .02f, 65.3f), { { .22f, 0 }, { .30f, .28f }, { .28f, .28f }, { 0, .18f } }, kPine, 11);
    for (float v : { 47.2f, 56.2f }) {    // the pit: two pegs, sand, shoes that nearly rang
        for (const Box3& k : { Box3{ 16.5f, 18.5f, 0, .14f, v - 1.0f, v - .9f }, Box3{ 16.5f, 18.5f, 0, .14f, v + .9f, v + 1.0f },
                 Box3{ 16.5f, 16.6f, 0, .14f, v - .9f, v + .9f }, Box3{ 18.4f, 18.5f, 0, .14f, v - .9f, v + .9f } })
            w.s.box(w.h.form(17.5f, v).of(K::Planks), k.u0, k.u1, k.y0, k.y1, k.v0, k.v1, kOldWood);
        w.ground(K::Plaster, 16.6f, 18.4f, v - .9f, v + .9f, Vec3(.56f, .46f, .30f), .045f);
        rod(w.h.thing(17.5f, v).of(K::Ironwork), w.h.at(17.5f, 0, v), w.h.at(17.5f, .36f, v), .016f, .016f, kIron, 6);
        for (int i = 0; i < 4; ++i) {
            const Vec3 c = w.h.at(17.5f + .5f * std::sin(2.4f * (float)i + v), .058f, v + .5f * std::cos(2.4f * (float)i));
            for (int k = 0; k < 7; ++k) {
                const float a = 1.1f * (float)i + 4.6f * (float)k / 7.0f, b = 1.1f * (float)i + 4.6f * (float)(k + 1) / 7.0f;
                beam(w.h.things.at(c).of(K::Metal), c + Vec3(std::sin(a), 0, std::cos(a)) * .085f, c + Vec3(std::sin(b), 0, std::cos(b)) * .085f,
                    .011f, i % 2 ? kSteel : kRust);
            }
        }
    }
    w.person(w.free(17.5f, 48.8f, kToBack), 0, 0, Act::Dance, "throws, eyes shut, on principle", true);
    w.person(w.free(19.2f, 55.4f, kToFront), 0, 0, Act::Look, "keeps the score wrong in good faith", true);
    look(w, w.free(17.5f, 48.6f, kToFront), 0, 0, "Two ringers since the spring");
    const Face G = w.free(21.7f, 57.6f, kToLeft);    // the smoker
    rod(w.thing(G).of(K::Enamel), G.at(-.75f, .85f, 0), G.at(.45f, .85f, 0), .30f, .30f, kBlack * 1.8f, 13);
    rod(w.thing(G).of(K::Enamel), G.at(.60f, .50f, 0), G.at(.60f, 1.95f, 0), .07f, .07f, kBlack * 1.8f, 8);
    crate(w.thing(G).of(K::Enamel), G, .42f, .80f, .38f, .80f, -.20f, .20f, kBlack * 1.9f, 0);
    for (float x : { -.6f, .3f })
        for (float d : { -.2f, .2f }) beam(w.thing(G).of(K::Enamel), G.at(x, 0, d * 1.3f), G.at(x, .62f, d), .022f, kBlack * 1.8f);
    solidOn(w.s, G, -.75f, .80f, 0, 1.15f, -.30f, .30f, Surface::Metal);
    w.moves(Mv::Steam, shifted(G, .60f, 0, 2.0f), .12f, 2.2f, .4f);
    for (int i = 0; i < 2; ++i) {
        const Face c = w.free(16.2f + .2f * (float)i, 70.6f + 1.2f * (float)i, kToRight);
        gardenChair(w, c, i ? kSkyBlue : kPine);
        if (i) w.person(c, 0, 0, Act::Sit, "is retired from everything", true);
        else sit(w, c, 0, 0, "A chair out of the wind, among sheets");
    }
}

// 3: the children's: swings, a slide, sand, a house in a tree with a rule on its door.
void playground(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf * .95f);
    const float a0 = 24.0f, a1 = 28.8f, sv = 62.0f;    // the swings
    Mesh& m = w.h.form(26.4f, sv).of(K::Metal);
    for (float u : { a0, a1 })
        for (float s : { -1.0f, 1.0f }) {
            beam(m, w.h.at(u, 0, sv + 1.15f * s), w.h.at(u, 2.7f, sv), .035f, kRed * .9f);
            w.s.solid(u - .06f, u + .06f, 0, 1.2f, sv + 1.0f * s - .2f, sv + 1.0f * s + .2f, Surface::Metal);
        }
    beam(m, w.h.at(a0, 2.7f, sv), w.h.at(a1, 2.7f, sv), .045f, kRed * .9f);
    w.ground(K::Plaster, a0 + .3f, a1 - .3f, sv - 1.7f, sv + 1.7f, Vec3(.34f, .26f, .17f), .032f);
    for (int i = 0; i < 3; ++i)
        w.moves(Mv::Swing, w.free(a0 + 1.0f + 1.4f * (float)i, sv, kToFront, 2.66f), 2.15f, i == 1 ? .10f : .62f, 1.3f * (float)i);
    w.person(w.free(a0 + 1.0f, sv + 1.9f, kToFront), 0, 0, Act::Stand, "pushes, is told higher", true);
    const Face L = w.free(33.6f, 58.6f, kToLeft);    // the slide
    NyPart& q = w.thing(L);
    for (float x : { -.28f, .28f }) {
        beam(q.of(K::Metal), L.at(x, 0, -.75f), L.at(x, 2.1f, -.12f), .024f, kSkyBlue * 1.2f);
        for (float z : { 1.0f, -1.0f })
            facing(q.of(K::Metal), L.r * z, L.at(x + .004f * z, 1.9f, 0), L.at(x + .004f * z, 2.1f, 0), L.at(x + .004f * z, .52f, 2.9f),
                L.at(x + .004f * z, .32f, 2.9f), kRed);
    }
    for (int i = 0; i < 8; ++i)
        beam(q.of(K::Metal), L.at(-.28f, .22f + .24f * (float)i, -.69f + .072f * (float)i),
            L.at(.28f, .22f + .24f * (float)i, -.69f + .072f * (float)i), .014f, kSteel);
    for (float z : { 1.0f, -1.0f }) {
        const Vec3 n = normalize(kUp + L.n * .55f) * z;
        facing(q.of(K::Metal), n, L.at(-.27f, 1.92f + .008f * z, 0), L.at(.27f, 1.92f + .008f * z, 0), L.at(.27f, .34f + .008f * z, 2.9f),
            L.at(-.27f, .34f + .008f * z, 2.9f), kChrome);
    }
    for (float x : { -.24f, .24f }) beam(q.of(K::Metal), L.at(x, 0, 2.5f), L.at(x, .5f, 2.5f), .022f, kSkyBlue * 1.2f);
    solidOn(w.s, L, -.30f, .30f, 0, 1.9f, -.75f, .4f, Surface::Metal);
    solidOn(w.s, L, -.30f, .30f, 0, 1.1f, .4f, 1.7f, Surface::Metal);
    solidOn(w.s, L, -.30f, .30f, 0, .55f, 1.7f, 2.9f, Surface::Metal);
    // The sandpit, with a castle, a moat, and a spade nobody admits to.
    for (const Box3& k : { Box3{ 24.0f, 27.6f, 0, .24f, 53.6f, 53.8f }, Box3{ 24.0f, 27.6f, 0, .24f, 56.8f, 57.0f },
             Box3{ 24.0f, 24.2f, 0, .24f, 53.8f, 56.8f }, Box3{ 27.4f, 27.6f, 0, .24f, 53.8f, 56.8f } })
        w.s.box(w.h.form(26, 55).of(K::Wood), k.u0, k.u1, k.y0, k.y1, k.v0, k.v1, kSkyBlue * .8f);
    w.ground(K::Plaster, 24.2f, 27.4f, 53.8f, 56.8f, Vec3(.62f, .50f, .32f), .13f);
    NyPart& s = w.h.thing(25.8f, 55.3f);
    for (int i = 0; i < 4; ++i) {
        const Vec3 c = w.h.at(25.8f + (i & 1 ? .32f : -.32f), .13f, 55.4f + (i & 2 ? .32f : -.32f));
        lathe(s.of(K::Plaster), c, { { .13f, 0 }, { .10f, .24f }, { .12f, .26f }, { .12f, .30f }, { 0, .30f } }, Vec3(.56f, .44f, .27f), 9);
    }
    crate(s.of(K::Plaster), w.free(25.8f, 55.4f, kToFront, .13f), -.30f, .30f, 0, .16f, -.30f, .30f, Vec3(.58f, .46f, .28f));
    lathe(s.of(K::Plaster), w.h.at(25.8f, .29f, 55.4f), { { .15f, 0 }, { .12f, .22f }, { .14f, .24f }, { 0, .38f } }, Vec3(.58f, .46f, .28f), 9);
    beam(s.of(K::Softwood), w.h.at(25.8f, .6f, 55.4f), w.h.at(25.8f, .86f, 55.4f), .005f, kPine);
    tri(s.of(K::Moulded), w.s.plan.in * -1.0f, w.h.at(25.8f, .84f, 55.4f), w.h.at(25.8f, .72f, 55.4f), w.h.at(25.98f, .78f, 55.4f), kRed);
    tri(s.of(K::Moulded), w.s.plan.in, w.h.at(25.8f, .84f, 55.402f), w.h.at(25.8f, .72f, 55.402f), w.h.at(25.98f, .78f, 55.402f), kRed);
    for (int i = 0; i < 2; ++i)
        lathe(s.of(K::Plaster), w.h.at(24.7f + 2.1f * (float)i, .13f, 54.3f), { { .08f, 0 }, { .12f, .20f }, { .10f, .20f }, { 0, .06f } },
            i ? kRed : kMustard, 9);
    look(w, w.free(25.8f, 53.2f, kToBack), 0, -.35f, "A castle: guards wanted until supper");
    // The tree house: a trunk through the floor, a ramp of boards with cleats, a rope.
    const float hu = 31.6f, hv = 68.2f, hy = 1.92f;
    tree(w, hu, hv, 8.4f, 3.2f);
    Mesh& o = w.h.form(hu, hv).of(K::Wood);
    for (const Box3& k :
        { Box3{ hu - 1.8f, hu + 1.8f, hy - .14f, hy, hv - 1.7f, hv - .22f }, Box3{ hu - 1.8f, hu + 1.8f, hy - .14f, hy, hv + .22f, hv + 1.7f },
            Box3{ hu - 1.8f, hu - .22f, hy - .14f, hy, hv - .22f, hv + .22f }, Box3{ hu + .22f, hu + 1.8f, hy - .14f, hy, hv - .22f, hv + .22f } }) {
        w.s.box(o, k.u0, k.u1, k.y0, k.y1, k.v0, k.v1, kPine * .8f);
        w.s.solid(k.u0, k.u1, k.y0, k.y1, k.v0, k.v1, Surface::Wood);
    }
    for (float u : { hu - 1.65f, hu + 1.65f })
        for (float v : { hv - 1.55f, hv + 1.55f }) {
            beam(o, w.h.at(u, 0, v), w.h.at(u, hy - .14f, v), .06f, kOldWood);
            w.s.solid(u - .07f, u + .07f, 0, hy - .14f, v - .07f, v + .07f, Surface::Wood);
        }
    for (int i = 0; i < 13; ++i) {
        const float a = (float)i / 12.0f;
        beam(o, w.h.at(lerpf(hu - 1.75f, hu + 1.75f, a), hy, hv + 1.65f),
            w.h.at(lerpf(hu - 1.75f, hu + 1.75f, a), hy + 1.0f + .12f * (float)(i * 5 % 3), hv + 1.65f), .055f, kOldWood * w.g.in(.9f, 1.5f));
        if (i > 4)
            beam(o, w.h.at(hu + 1.75f, hy, lerpf(hv - 1.6f, hv + 1.5f, a)),
                w.h.at(hu + 1.75f, hy + 1.0f + .1f * (float)(i % 3), lerpf(hv - 1.6f, hv + 1.5f, a)), .055f, kOldWood * w.g.in(.9f, 1.5f));
        beam(o, w.h.at(hu - 1.75f, hy, lerpf(hv - 1.6f, hv + 1.5f, a)),
            w.h.at(hu - 1.75f, hy + 1.0f + .1f * (float)(i % 3), lerpf(hv - 1.6f, hv + 1.5f, a)), .055f, kOldWood * w.g.in(.9f, 1.5f));
    }
    w.s.solid(hu - 1.8f, hu + 1.8f, hy, hy + 1.0f, hv + 1.60f, hv + 1.72f, Surface::Wood);
    w.s.solid(hu - 1.81f, hu - 1.70f, hy, hy + 1.0f, hv - 1.65f, hv + 1.6f, Surface::Wood);
    w.s.solid(hu + 1.70f, hu + 1.81f, hy, hy + 1.0f, hv - .45f, hv + 1.6f, Surface::Wood);
    flight(w.h, w.h.form(hu, 64).of(K::Softwood), w.free(hu + .8f, 62.9f, kToBack), 1.05f, hy, 12, .30f, 0, kPine * .9f, kPine * .7f);
    const Face R = w.free(hu + .3f, hv - 1.72f, kToFront);
    crate(w.thing(R).of(K::Wood), R, -2.0f, -.45f, hy - .56f, hy - .18f, -.02f, .01f, kFoam, 0);
    written(w.thing(R).of(K::Moulded), R, -1.22f, hy - .32f, .10f, 1.4f, "NO GROWN UPS", .014f, kRed);
    written(w.thing(R).of(K::Moulded), R, -1.22f, hy - .48f, .08f, 1.4f, "THIS MEENS YOU", .014f, kNavy);
    look(w, w.free(hu + .75f, hv - 1.0f, kToBack, hy), 0, 0, "From here one sees all the yards");
    w.person(w.free(hu - 1.1f, hv + .6f, kToRight, hy), 0, 0, Act::Sit, "is on watch", true);
    for (int i = 0; i < 2; ++i) crates(w, w.free(hu - 1.2f + 2.3f * (float)i, hv + 1.25f, kToFront, hy), 1, kPine, 700u + (uint32_t)i);
    // Hopscotch on the flags, a tricycle left where it was needed least.
    w.ground(K::Pavement, 29.8f, 31.5f, 45.4f, 52.6f, Vec3(.36f, .35f, .33f), .026f);
    for (int i = 0; i < 8; ++i) {
        const float v = 45.8f + .76f * (float)i;
        const bool two = i % 3 == 2;
        const float a = two ? 29.95f : 30.3f, b = two ? 31.35f : 31.0f;
        for (const std::pair<float, float>& e : { std::make_pair(v, v), std::make_pair(v + .76f, v + .76f) })
            if (e.first > v || i == 0) line(w, 29.95f, e.first, 31.35f, e.second, .045f, kFoam, .040f);
        for (float u : { a, b }) line(w, u, v, u, v + .76f, .045f, kFoam, .036f);
        if (two) line(w, 30.65f, v, 30.65f, v + .76f, .045f, kFoam, .036f);
    }
    w.person(w.free(30.65f, 47.9f, kToBack), 0, 0, Act::Dance, "hops to seven, disputes a line", true);
    w.person(w.free(28.9f, 47.0f, kToRight), 0, 0, Act::Look, "is next, has been next for an hour", true);
    bench(w, w.free(34.9f, 50.6f, kToLeft), -1.0f, 1.0f, kSkyBlue, true);
    w.person(w.free(34.9f, 50.6f, kToLeft), -.4f, .22f, Act::Sit, "watches four, counts to three", true);
    sit(w, w.free(34.9f, 50.6f, kToLeft), .5f, .22f, "The bench for whoever is minding them");
    for (int i = 0; i < 3; ++i) tyre(w, 24.1f + .9f * (float)i, .10f, 47.2f + .3f * (float)(i % 2), .36f);
}

// 4: Mrs Quist's roses. An arch, a sundial, tea.
void roses(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf);
    for (int i = 0; i < 16; ++i)
        flat(w.h, w.h.form(40.1f, 60).of(K::Stone), 39.62f, 40.62f, 47.4f + 1.55f * (float)i, 48.82f + 1.55f * (float)i,
            .030f + .002f * (float)(i % 3), true, kLime * w.g.in(.7f, .95f));
    static const Vec3 rose[4] = { { .62f, .04f, .08f }, { .76f, .44f, .50f }, { .78f, .66f, .34f }, { .78f, .76f, .72f } };
    for (int s = 0; s < 2; ++s)
        for (int i = 0; i < 8; ++i) {
            const float u = s ? 42.3f : 38.1f, v = 49.6f + 2.85f * (float)i;
            if (i == 2 && s) continue;
            NyPart& q = w.small.at(w.h.at(u, 0, v));
            if (i == 0) w.ground(K::Soil, u - .65f, u + .65f, 48.8f, 71.0f, kSoil, .035f);
            const Vec3 c = w.h.at(u, .02f, v);
            for (int k = 0; k < 6; ++k) {
                const float a = 1.05f * (float)k + (float)i;
                const Vec3 tip = c + Vec3(.42f * std::sin(a), .55f + .12f * (float)(k % 3), .42f * std::cos(a));
                beam(q.of(K::Wood), c, tip, .009f, kLeaf * .4f);
                for (int j = 0; j < 4; ++j)
                    leafAt(q.of(K::Grass), lerp(c, tip, .4f + .17f * (float)j) + Vec3(.05f * std::cos(a + (float)j), 0, .05f),
                        normalize(Vec3(std::sin(a), 1.2f, std::cos(a))), .10f, a + (float)j, kLeaf * w.g.in(.55f, .8f));
                ball(q.of(K::Plaster), tip, Vec3(.075f, .065f, .075f), rose[(i + s) % 4] * w.g.in(.88f, 1.08f), 4, 7);
                ball(q.of(K::Plaster), tip + kUp * .035f, Vec3(.04f, .045f, .04f), rose[(i + s) % 4] * .75f, 3, 6);
            }
        }
    for (float v : { 47.0f, 60.4f }) {    // two arches the climbers have closed over
        Mesh& m = w.h.form(40.1f, v).of(K::Metal);
        for (float d : { -.25f, .25f }) {
            for (float s : { -1.0f, 1.0f }) beam(m, w.h.at(40.1f + .95f * s, 0, v + d), w.h.at(40.1f + .95f * s, 1.6f, v + d), .016f, kFoam);
            for (int i = 0; i < 10; ++i) {
                const float a = PI * (float)i / 10.0f, b = PI * (float)(i + 1) / 10.0f;
                beam(m, w.h.at(40.1f + .95f * std::cos(a), 1.6f + .85f * std::sin(a), v + d),
                    w.h.at(40.1f + .95f * std::cos(b), 1.6f + .85f * std::sin(b), v + d), .016f, kFoam);
            }
        }
        for (int i = 0; i < 110; ++i) {
            const float t = w.g.f() * 3.2f + .15f * w.g.f();
            const float s = i & 1 ? 1.0f : -1.0f;
            const Vec3 c = t < 1.6f ? w.h.at(40.1f + .97f * s, t, v + w.g.in(-.3f, .3f))
                                    : w.h.at(40.1f + .97f * s * std::cos((t - 1.6f) * .98f), 1.6f + .88f * std::sin((t - 1.6f) * .98f),
                                          v + w.g.in(-.3f, .3f));
            const Vec3 n = normalize(c - w.h.at(40.1f, 1.2f, v));
            leafAt(w.small.at(c).of(K::Grass), c, n, w.g.in(.07f, .12f), w.g.in(0, 6), kLeaf * w.g.in(.5f, .85f));
            leafAt(w.small.at(c).of(K::Grass), c - n * .02f, n * -1.0f, .10f, w.g.in(0, 6), kLeaf * w.g.in(.4f, .7f));
            if (i % 4 == 0) ball(w.h.things.at(c).of(K::Plaster), c + n * .05f, Vec3(.05f, .05f, .05f), v < 50 ? rose[0] : rose[1], 3, 6);
        }
        for (float s : { -1.0f, 1.0f }) w.s.solid(40.1f + .95f * s - .06f, 40.1f + .95f * s + .06f, 0, 1.8f, v - .27f, v + .27f, Surface::Metal);
    }
    const Vec3 d = w.h.at(42.3f, 0, 55.3f);    // the sundial, an hour slow in summer
    lathe(w.h.things.at(d).of(K::Stone), d,
        { { .28f, 0 }, { .26f, .08f }, { .12f, .14f }, { .10f, .82f }, { .24f, .90f }, { .24f, .97f }, { 0, .97f } }, kLime * .9f, 10);
    lathe(w.h.things.at(d).of(K::Bronze), d + kUp * .97f, { { .20f, 0 }, { .20f, .012f }, { 0, .012f } }, kBrass * .8f, 14);
    tri(w.h.things.at(d).of(K::Metal), w.s.plan.r, d + kUp * .98f - w.s.plan.in * .12f, d + kUp * .98f + w.s.plan.in * .12f,
        d + kUp * 1.13f + w.s.plan.in * .12f, kBrass);
    tri(w.h.things.at(d).of(K::Metal), w.s.plan.r * -1.0f, d + kUp * .98f - w.s.plan.in * .12f - w.s.plan.r * .004f,
        d + kUp * .98f + w.s.plan.in * .12f - w.s.plan.r * .004f, d + kUp * 1.13f + w.s.plan.in * .12f - w.s.plan.r * .004f, kBrass);
    w.s.solid(42.1f, 42.5f, 0, 1.0f, 55.1f, 55.5f, Surface::Stone);
    look(w, facingTo(d, w.s.plan.r * -1.0f), 0, 1.2f, "I COUNT ONLY SUNNY HOURS");
    w.person(w.free(39.2f, 57.4f, kToLeft), 0, 0, Act::Work, "dead-heads the reds and talks to them", true);
    bench(w, w.free(37.0f, 64.0f, kToRight), -.6f, .6f, kFoam, true);
}

// 5: Saturday: a grill, a pool that is nearly big enough, one table for four houses.
void party(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf * .9f);
    w.ground(K::Pavement, 44.4f, 57.8f, 66.6f, 72.9f, kBrick * 1.2f, .026f);
    grill(w, w.free(47.0f, 68.4f, kToFront), true);
    w.moves(Mv::Steam, w.free(47.0f, 68.4f, kToFront, 1.1f), .22f, 1.6f, .2f);
    w.person(w.free(47.0f, 69.4f, kToFront), 0, 0, Act::Work, "turns everything once more than it needs", true);
    w.person(w.free(48.3f, 69.0f, kToLeft), 0, 0, Act::Look, "gives advice about the fire", true);
    squareTable(w, w.free(44.9f, 69.4f, kToRight), 1.4f, .6f, kPine, 0);
    {
        const Face t = w.free(44.9f, 69.4f, kToRight, .755f);
        NyPart& q = w.thing(t);
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = t.at(-.45f + .45f * (float)i, 0, 0);
            lathe(q.of(K::Stone), c, { { .10f, 0 }, { .19f, .05f }, { .17f, .05f }, { 0, .02f } }, i == 1 ? kSkyBlue * 1.4f : kTileWhite, 11);
            for (int k = 0; k < 8; ++k)
                ball(q.of(K::Plaster), c + Vec3(.08f * std::sin(2.4f * (float)k), .06f, .08f * std::cos(2.4f * (float)k)), Vec3(.045f, .025f, .04f),
                    i == 0   ? Vec3(.40f, .12f, .08f)
                    : i == 1 ? Vec3(.66f, .50f, .24f)
                             : kLeaf * .9f,
                    3, 6);
        }
    }
    for (int i = 0; i < 2; ++i) picnic(w, 52.4f, 68.2f + 2.6f * (float)i, kToFront, i ? kPine : kRed * .9f);
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k < 4; ++k) {
            static const char* const who[4] = { "has mustard on the good shirt", "arm-wrestles a brother in law", "wants to hear it from her",
                "is thinking about seconds" };
            const Face a = w.free(51.8f + 1.0f * (float)(k & 1), 68.2f + 2.6f * (float)i + (k & 2 ? .68f : -.68f), k & 2 ? kToFront : kToBack);
            if ((i + k) % 4) w.person(a, 0, 0, Act::Sit, who[(i * 2 + k) % 4], true);
            else if (!i) sit(w, a, 0, 0, "A place at the party, no questions");
        }
    parasol(w, 52.4f, 0, 69.5f, 1.7f, kRed, kFoam);
    const Vec3 c = w.h.at(48.6f, 0, 56.6f);    // the pool
    lathe(w.h.form(48.6f, 56.6f).of(K::Metal), c,
        { { 2.20f, 0 }, { 2.20f, .82f }, { 2.28f, .84f }, { 2.28f, .90f }, { 2.10f, .90f }, { 2.10f, .20f } }, kSkyBlue * 1.2f, 22);
    w.moves(Mv::Water, { c + kUp * .76f, w.s.plan.r, w.s.plan.in, 0 }, 2.09f, 2.09f, .02f);
    for (int k = 0; k < 6; ++k) {
        const float a = PI * ((float)k + .5f) / 6.0f, u = 2.2f * std::cos(a), v = 2.2f * std::sin(a), half = .34f;
        w.s.solid(48.6f - std::fabs(u), 48.6f + std::fabs(u), 0, .9f, 56.6f + v - half, 56.6f + v + half, Surface::Water);
        if (k == 2) break;
    }
    w.s.solid(46.45f, 50.75f, 0, .9f, 55.4f, 57.8f, Surface::Metal);
    w.s.solid(47.3f, 49.9f, 0, .9f, 54.5f, 55.4f, Surface::Metal);
    lathe(w.h.thing(48.6f, 56.6f).of(K::Plaster), c + kUp * .74f + w.s.plan.r * .7f,
        { { .30f, .06f }, { .38f, 0 }, { .48f, .06f }, { .38f, .14f }, { .30f, .06f } }, kMustard, 15);
    ball(w.h.thing(48.6f, 56.6f).of(K::Moulded), c + kUp * .88f - w.s.plan.r * .8f + w.s.plan.in * .5f, Vec3(.16f, .16f, .16f), kRed, 7, 11);
    for (int i = 0; i < 2; ++i)
        w.person(w.free(47.8f + 1.5f * (float)i, 53.6f, kToBack), 0, 0, Act::Look,
            i ? "holds the watch for the longest breath" : "drips and shivers, will not come out", true);
    lounger(w, w.free(53.4f, 55.6f, kToLeft), kMint * .7f);
    lounger(w, w.free(53.4f, 57.4f, kToLeft), kMustard);
    w.person(w.free(53.4f, 57.4f, kToLeft), 0, 0, Act::Sit, "sunbathes at the level of the splashes", true);
    sit(w, w.free(53.4f, 55.6f, kToLeft), 0, 0, "A lounger in the splash zone");
    const Face B = w.free(56.6f, 63.6f, kToLeft);    // records out of a kitchen window
    squareTable(w, B, 1.3f, .55f, kOldWood * 1.5f, 0);
    crate(w.thing(B).of(K::Varnished), B, -.45f, .05f, .755f, .93f, -.20f, .20f, kWalnut * 2.0f, 0);
    w.moves(Mv::Record, shifted(B, -.24f, 0, .945f), .15f, .5f);
    crate(w.thing(B).of(K::Varnished), B, .16f, .54f, .755f, 1.20f, -.16f, .16f, kWalnut * 1.8f, 0);
    panel(w.thing(B).of(K::Plaster), B, .20f, .50f, .80f, 1.16f, .165f, kOldWood * .8f);
    for (int i = 0; i < 5; ++i)
        w.person(w.free(50.2f + 1.25f * (float)i, 61.6f + 1.2f * (float)(i % 2), i % 2 ? kToRight : kToLeft), 0, 0, Act::Dance,
            i % 3 ? "dances with whoever is nearest" : "dances with a paper plate", true);
    stringLights(w, { 44.2f, 3.2f, 60.0f }, { 58.0f, 3.4f, 64.0f }, .6f, 20, Vec3(1.0f, .72f, .40f));
    stringLights(w, { 44.2f, 3.2f, 66.0f }, { 58.0f, 3.4f, 59.0f }, .6f, 20, Vec3(.6f, .8f, 1.0f));
    w.s.out.lamps.push_back({ w.h.at(51.0f, 3.0f, 62.4f), kWarm, 80, 12, 76, 30 });
    tree(w, 56.4f, 48.8f, 6.0f, 2.5f);
    bedOf(w, 44.6f, 45.6f, 46.4f, 50.0f, .25f, Crop::Herbs, kRust * 1.4f);
    for (int i = 0; i < 6; ++i) shrub(w, 46.6f + 1.4f * (float)i, 46.0f, .42f, .9f, kHedge * (i % 2 ? 1.0f : .85f));
}

// 6: the commons. The gardens of two houses that burnt; now they belong to whoever sweeps.
void commons(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf * .85f);
    const float cu = 65.0f, cv = 60.4f;
    const Vec3 c = w.h.at(cu, 0, cv);
    for (int r = 0; r < 4; ++r) {
        const int n = 10 + 7 * r;
        const float a0 = 1.55f + .75f * (float)r;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * ((float)i + .04f) / (float)n, b = TWO_PI * ((float)i + .94f) / (float)n;
            auto at = [&](float t, float k) { return c + (w.s.plan.r * std::cos(t) + w.s.plan.in * std::sin(t)) * k + kUp * .034f; };
            facing(w.h.form(cu, cv).of(K::Brick), kUp, at(a, a0), at(b, a0), at(b, a0 + .70f), at(a, a0 + .70f),
                (r + i) % 3 ? kBrick * w.g.in(.9f, 1.2f) : kBrickBuff);
        }
    }
    tree(w, cu, cv, 11.0f, 5.0f);
    for (int i = 0; i < 8; ++i) {    // the bench round the trunk
        const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
        auto at = [&](float t, float k, float h) { return c + (w.s.plan.r * std::cos(t) + w.s.plan.in * std::sin(t)) * k + kUp * h; };
        Mesh& m = w.h.thing(cu, cv).of(K::Wood);
        for (int k = 0; k < 3; ++k) {
            facing(m, kUp, at(a, .58f + .19f * (float)k, .45f), at(b, .58f + .19f * (float)k, .45f), at(b, .74f + .19f * (float)k, .45f),
                at(a, .74f + .19f * (float)k, .45f), kPine * (k & 1 ? .85f : 1.0f));
            facing(m, kUp * -1.0f, at(a, .58f + .19f * (float)k, .42f), at(b, .58f + .19f * (float)k, .42f), at(b, .74f + .19f * (float)k, .42f),
                at(a, .74f + .19f * (float)k, .42f), kPine * .5f);
        }
        facing(m, at(.5f * (a + b), 1, 0) - c, at(a, 1.12f, .45f), at(b, 1.12f, .45f), at(b, 1.12f, .38f), at(a, 1.12f, .38f), kPine * .8f);
        beam(m, at(a, 1.0f, 0), at(a, 1.0f, .42f), .04f, kOldWood);
    }
    w.s.solid(cu - .85f, cu + .85f, 0, .45f, cv - .85f, cv + .85f, Surface::Wood);
    w.person(w.free(cu, cv - .85f, kToFront), 0, 0, Act::Sit, "feeds one sparrow, resents the others", true);
    w.person(w.free(cu + .85f, cv, kToRight), 0, 0, Act::Sit, "waits for somebody at the wrong tree", true);
    sit(w, w.free(cu - .85f, cv, kToLeft), 0, 0, "The bench round the plane tree");
    // A box of books, a board of notices, a table for chess with one queen a thimble.
    const Face L = w.free(59.0f, 52.4f, kToRight);
    beam(w.thing(L).of(K::Planks), L.at(0, 0, 0), L.at(0, .95f, 0), .06f, kOldWood);
    for (float x : { -.36f, .34f }) crate(w.thing(L).of(K::SignBoard), L, x, x + .025f, .95f, 1.60f, -.16f, .16f, kRed * .9f, 0);
    for (float y2 : { .95f, 1.27f, 1.60f }) crate(w.thing(L).of(K::SignBoard), L, -.335f, .34f, y2 - .025f, y2, -.16f, .16f, kRed * .8f, 0);
    crate(w.thing(L).of(K::SignBoard), L, -.335f, .34f, .95f, 1.575f, -.16f, -.14f, kRed * .7f, 0);
    for (int r = 0; r < 2; ++r)
        for (int i = 0; i < 11; ++i)
            if ((i * 3 + r) % 8 != 5)
                crate(w.thing(L).of(K::Plaster), L, -.32f + .058f * (float)i, -.268f + .058f * (float)i, .95f + .32f * (float)r,
                    1.14f + .32f * (float)r + .012f * (float)(i % 4), -.12f, .09f,
                    (i + r) % 4 == 0   ? kRed * .7f
                    : (i + r) % 4 == 1 ? kNavy * 2
                    : (i + r) % 4 == 2 ? kMustard
                                       : kBottle * 1.4f,
                    0);
    for (float s : { -1.0f, 1.0f })
        facing(w.thing(L).of(K::Metal), normalize(kUp + L.r * (s * .6f)), L.at(0, 1.86f, -.24f), L.at(0, 1.86f, .24f), L.at(.46f * s, 1.58f, .24f),
            L.at(.46f * s, 1.58f, -.24f), kSteel * .7f);
    solidOn(w.s, L, -.36f, .36f, 0, 1.7f, -.16f, .16f, Surface::Wood);
    look(w, L, 0, .8f, "TAKE ONE, LEAVE TWO");
    const Face N = w.free(59.3f, 56.6f, kToRight);
    for (float x : { -.95f, .95f }) beam(w.thing(N).of(K::Planks), N.at(x, 0, -.03f), N.at(x, 2.0f, -.03f), .045f, kOldWood);
    crate(w.thing(N).of(K::Planks), N, -.9f, .9f, .85f, 1.95f, -.03f, 0, kOldWood * 1.4f, 0);
    solidOn(w.s, N, -1.0f, 1.0f, 0, 2.0f, -.08f, .03f, Surface::Wood);
    papers(w.thing(N).of(K::Plaster), N, 0, .95f, .95f, 5, 803);
    {
        const Face t = w.free(69.6f, 55.6f, kToFront);
        tableFor(w, 69.6f, 0, 55.6f, .42f, kLime, 0, 0, Seat::Slat, kPine);
        for (int i = 0; i < 64; ++i) {
            const float a = -.24f + .06f * (float)(i % 8), b = -.24f + .06f * (float)(i / 8);
            if ((i + i / 8) & 1)
                facing(w.thing(t).of(K::Plaster), kUp, t.at(a, .768f, b), t.at(a + .06f, .768f, b), t.at(a + .06f, .768f, b + .06f),
                    t.at(a, .768f, b + .06f), kSlate);
            if (i < 14 || i > 51)
                if (i % 5 != 3)
                    lathe(w.thing(t).of(K::Plaster), t.at(a + .03f, .769f, b + .03f),
                        { { .018f, 0 }, { .008f, .02f }, { .013f, .045f + .004f * (float)(i % 3) }, { 0, .055f } }, i < 20 ? kBlack * 2 : kCream, 6);
        }
        for (float s : { -1.0f, 1.0f }) {
            const Face a = facingTo(t.at(0, 0, s * .82f), t.n * -s);
            chair(w.thing(a), a, Seat::Stool, kLeather);
            w.person(a, 0, 0, Act::Sit, s > 0 ? "has been about to move since noon" : "hums, which is allowed", true);
        }
    }
    w.person(w.free(68.2f, 54.8f, kToRight), 0, 0, Act::Look, "sees mate in three and says nothing", true);
    for (int i = 0; i < 4; ++i)
        bedOf(w, 59.0f + 3.2f * (float)i, 61.3f + 3.2f * (float)i, 46.1f, 47.6f, .25f, i % 2 ? Crop::Sunflowers : Crop::Flowers, kSkyBlue * .7f);
    for (int i = 0; i < 6; ++i) {
        const float a = 3.45f + .52f * (float)i;
        const Face f = facingTo(
            c + (w.s.plan.r * std::cos(a) + w.s.plan.in * std::sin(a)) * -5.6f, normalize(w.s.plan.r * std::cos(a) + w.s.plan.in * std::sin(a)));
        if (i == 2 || i == 3) continue;
        gardenChair(w, f, i % 2 ? kRed : kSkyBlue);
        if (i % 2) w.person(f, 0, 0, Act::Sit, "came for a minute in the spring", true);
        else sit(w, f, 0, 0, "A painted chair in the commons");
    }
    lampPost(w, w.free(60.2f, 67.8f, kToRight));
    lampPost(w, w.free(70.6f, 50.4f, kToLeft));
    w.label("Elder Street commons", cu, cv);
}

// 7: the pigeon man on the left, the woman who welds on the right; they have an understanding.
void welder(House& w, const Yard& y) {
    w.ground(K::Pavement, y.u0, y.u1, y.v0, y.v1, Vec3(.35f, .33f, .30f), .030f);
    const Face L = w.free(76.2f, 70.6f, kToFront);
    pigeonLoft(w, L, 4.4f);
    w.moves(Mv::Flock, w.free(78.0f, 62.0f, kToFront, 17.0f), 14.0f, 16, .22f);
    w.person(L, .8f, 1.6f, Act::Work, "scrapes a perch and names each bird");
    look(w, L, -.6f, 1.6f, "Racers. The grey one flew from Maine");
    for (int i = 0; i < 9; ++i) {
        const Vec3 p = w.h.at(74.4f + .46f * (float)i, .02f, 67.6f + .5f * std::sin(2.6f * (float)i));
        Mesh& m = w.h.things.at(p).of(K::Plaster);
        const Vec3 col = i % 3 ? Vec3(.32f, .34f, .38f) : kWhitewash;
        ball(m, p + kUp * .09f, Vec3(.07f, .065f, .10f), col, 4, 7);
        ball(m, p + kUp * .18f + Vec3(.05f * std::sin((float)i), 0, .05f * std::cos((float)i)), Vec3(.034f, .036f, .034f), col * .75f, 3, 6);
        for (float s : { -.02f, .02f }) beam(m, p + Vec3(s, 0, 0), p + Vec3(s, .04f, 0), .004f, kRed);
    }
    gardenChair(w, w.free(73.4f, 66.4f, kToRight), kOldWood * 1.6f);
    sit(w, w.free(73.4f, 66.4f, kToRight), 0, 0, "The chair for watching them come home");
    // Iron animals made of whatever fell off lorries. Each has a base with its name.
    auto plinth = [&](float u, float v, float turn, const char* t) {
        const Face f = w.free(u, v, turn);
        crate(w.thing(f).of(K::BoardConcrete), f, -.62f, .62f, 0, .34f, -.62f, .62f, kConcrete, kNoFoot);
        written(w.thing(f).of(K::Moulded), f, 0, .12f, .11f, 1.1f, t, .628f, kBlack);
        solidOn(w.s, f, -.62f, .62f, 0, 1.7f, -.62f, .62f, Surface::Metal);
        return shifted(f, 0, 0, .34f);
    };
    {
        const Face f = plinth(75.4f, 58.6f, kToFront, "HERON");
        Mesh& m = w.thing(f).of(K::Metal);
        for (float x : { -.10f, .10f }) {
            beam(m, f.at(x, 0, 0), f.at(x, .55f, -.10f), .014f, kSteel);
            beam(m, f.at(x, .55f, -.10f), f.at(x * .6f, 1.05f, .02f), .014f, kSteel);
        }
        blob(m, f.at(0, 1.22f, -.06f), f.r * .14f, normalize(kUp + f.n * .3f) * .17f, f.n * .40f, kRust * 1.4f, 5, 8);
        Vec3 p = f.at(0, 1.30f, .26f);
        for (int i = 0; i < 8; ++i) {
            const Vec3 q = f.at(0, 1.30f + .085f * (float)(i + 1), .26f + .13f * std::sin(.75f * (float)(i + 1)));
            rod(m, p, q, .035f, .03f, i % 2 ? kSteel : kSteel * .7f, 7);
            p = q;
        }
        beam(m, p, p + f.n * .36f - kUp * .06f, .012f, kMustard);
        for (int i = 0; i < 7; ++i)
            beam(m, f.at(-.12f + .04f * (float)i, 1.20f, -.30f), f.at(-.16f + .053f * (float)i, 1.02f, -.72f), .012f, kSteel * .8f);
    }
    {
        const Face f = plinth(79.4f, 60.6f, kToFront, "GOAT");
        Mesh& m = w.thing(f).of(K::Metal);
        rod(m, f.at(-.38f, .78f, 0), f.at(.34f, .82f, 0), .22f, .20f, kRust * 1.3f, 11);
        for (float x : { -.32f, .28f })
            for (float d : { -.13f, .13f }) beam(m, f.at(x, 0, d), f.at(x, .66f, d), .024f, kSteel);
        rod(m, f.at(.34f, .92f, 0), f.at(.52f, 1.18f, 0), .10f, .07f, kRust * 1.5f, 8);
        blob(m, f.at(.62f, 1.20f, 0), f.r * .17f, kUp * .09f, f.n * .08f, kSteel * .8f, 5, 8);
        for (float d : { -.05f, .05f })
            for (int i = 0; i < 5; ++i) {
                const float a = .35f * (float)i, b = .35f * (float)(i + 1);
                beam(m, f.at(.56f - .20f * std::sin(a), 1.28f + .16f * (1 - std::cos(a)) + .10f * std::sin(a), d * (1 + .4f * (float)i)),
                    f.at(.56f - .20f * std::sin(b), 1.28f + .16f * (1 - std::cos(b)) + .10f * std::sin(b), d * (1.4f + .4f * (float)i)), .018f,
                    kSteel);
            }
        for (int i = 0; i < 5; ++i) beam(m, f.at(.68f, 1.12f, -.03f + .015f * (float)i), f.at(.66f, .96f, -.03f + .015f * (float)i), .005f, kSteel);
    }
    {
        const Face f = plinth(83.6f, 57.8f, kToFront, "MOTHER");
        Mesh& m = w.thing(f).of(K::Metal);
        lathe(m, f.o, { { .34f, 0 }, { .26f, .50f }, { .13f, .82f }, { .20f, 1.05f }, { .18f, 1.18f }, { .05f, 1.26f }, { .05f, 1.34f } },
            kRust * 1.2f, 9);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12.0f;
            beam(m, f.at(.05f * std::cos(a), 1.48f, .05f * std::sin(a)), f.at(.30f * std::cos(a), 1.48f + .16f * std::sin(a * 3), .30f * std::sin(a)),
                .010f, kBrass);
        }
        ball(m, f.at(0, 1.46f, 0), Vec3(.11f, .14f, .11f), kSteel, 7, 11);
        for (float s : { -1.0f, 1.0f }) {
            beam(m, f.at(.18f * s, 1.12f, 0), f.at(.30f * s, .84f, .14f), .026f, kSteel);
            beam(m, f.at(.30f * s, .84f, .14f), f.at(.05f * s, .82f, .34f), .024f, kSteel);
        }
        blob(m, f.at(0, .92f, .32f), f.r * .20f, kUp * .09f, f.n * .11f, kBrass * .9f, 5, 9);
    }
    look(w, w.free(83.6f, 57.2f, kToFront), 0, 1.3f, "MOTHER. Bedsprings, a boiler, brass");
    const Face B = w.free(88.4f, 62.8f, kToLeft);    // the bench, bottles of gas, a mask, a shower of sparks
    squareTable(w, B, 2.2f, .9f, kSteel * .7f, 0);
    w.person(B, 0, .95f, Act::Work, "welds a wing on, mask down");
    w.moves(Mv::Steam, shifted(B, 0, .2f, .9f), .08f, .8f, .7f);
    for (int i = 0; i < 14; ++i) {
        const float a = 2.4f * (float)i;
        beam(w.thing(B).glow, B.at(.2f, .78f, .1f),
            B.at(.2f + .30f * std::sin(a), .78f + .24f * std::fabs(std::cos(a * 1.7f)), .1f + .30f * std::cos(a)), .003f, Vec3(1.0f, .8f, .45f));
    }
    w.s.out.lamps.push_back({ B.at(.2f, 1.1f, .3f), Vec3(.70f, .82f, 1.0f), 60, 8, 0, 0 });
    for (int i = 0; i < 2; ++i) {
        const Vec3 o = w.h.at(89.9f, 0, 60.6f + .36f * (float)i);
        lathe(w.h.things.at(o).of(K::Metal), o, { { .13f, 0 }, { .13f, 1.15f }, { .05f, 1.30f }, { .05f, 1.42f }, { 0, 1.42f } },
            i ? kRed : kBottle * 1.8f, 11);
    }
    w.s.solid(89.7f, 90.1f, 0, 1.4f, 60.4f, 61.2f, Surface::Metal);
    NyPart& q = w.h.thing(88.4f, 68.4f);    // the heap everything comes from
    for (int i = 0; i < 46; ++i) {
        const float r = 1.5f * std::sqrt(w.g.f()), a = w.g.in(0, TWO_PI);
        const Vec3 p = w.h.at(88.4f + r * std::cos(a), .1f + (1.5f - r) * .7f * w.g.f(), 68.6f + 1.1f * r * std::sin(a));
        const Vec3 d = normalize(Vec3(w.g.in(-1, 1), w.g.in(-.2f, .5f), w.g.in(-1, 1)));
        const Vec3 col = i % 5 == 0 ? kSkyBlue * .8f : i % 3 ? kRust * w.g.in(.9f, 1.6f) : kSteel * .8f;
        if (i % 4 == 0) rod(q.of(K::Metal), p, p + d * .09f, .20f, .20f, col, 12);
        else if (i % 4 == 1)
            block(q.of(K::Metal), p, d * .32f, normalize(cross(d, Vec3(.3f, 1, .1f))) * .16f,
                normalize(cross(d, cross(d, Vec3(.3f, 1, .1f)))) * .012f, col);
        else beam(q.of(K::Metal), p - d * .5f, p + d * .5f, i % 4 == 2 ? .025f : .04f, col);
    }
    w.s.solid(86.9f, 89.9f, 0, 1.0f, 67.0f, 70.2f, Surface::Metal);
    serve(w, w.free(87.4f, 66.6f, kToFront), 0, 0, NyUse::Work, kFinds, "Bring the welder something rusty");
    const Face C = w.free(77.6f, 51.2f, kToRight);    // an old van, no wheels, geraniums where the engine was
    crate(w.thing(C).of(K::Metal), C, -.95f, .95f, .30f, 2.15f, -2.3f, 1.2f, kTeal * 2.4f, 0);
    crate(w.thing(C).of(K::Metal), C, -.90f, .90f, .30f, 1.12f, 1.2f, 2.15f, kTeal * 2.4f, kNoTop);
    w.s.solid(75.3f, 79.75f, 0, 1.12f, 50.25f, 52.15f, Surface::Metal);
    w.s.solid(75.3f, 78.8f, 1.12f, 2.15f, 50.25f, 52.15f, Surface::Metal);
    panel(w.thing(C).of(K::Metal), C, -.78f, .78f, 1.25f, 1.95f, 1.206f, kSlate * 1.3f);
    for (float x : { -.7f, .7f }) rod(w.thing(C).of(K::Metal), C.at(x, .72f, 2.15f), C.at(x, .72f, 2.19f), .11f, .11f, kPaper, 11);
    for (float x : { -.95f, .90f }) crate(w.thing(C).of(K::Metal), C, x, x + .05f, .30f, 1.14f, 1.21f, 2.14f, kTeal * 2.2f, 0);
    facing(w.thing(C).of(K::Soil), kUp, C.at(-.90f, 1.0f, 1.2f), C.at(.90f, 1.0f, 1.2f), C.at(.90f, 1.0f, 2.13f), C.at(-.90f, 1.0f, 2.13f), kSoil);
    for (int i = 0; i < 26; ++i) {
        const Vec3 p = C.at(w.g.in(-.8f, .8f), 1.0f, w.g.in(1.3f, 2.05f));
        leafAt(w.thing(C).of(K::Grass), p + kUp * .12f, normalize(Vec3(w.g.in(-.4f, .4f), 1, w.g.in(-.4f, .4f))), .11f, (float)i,
            kLeaf * w.g.in(.7f, 1.0f));
        ball(w.thing(C).of(K::Moulded), p + kUp * w.g.in(.16f, .30f), Vec3(.05f, .04f, .05f), i % 3 ? kRed : Vec3(.72f, .34f, .44f), 3, 5);
    }
    for (float d : { -1.7f, .5f, 1.7f })
        for (float x : { -.7f, .5f }) crate(w.thing(C).of(K::Brick), C, x, x + .22f, 0, .295f, d - .2f, d + .2f, kConcrete, kNoFoot);
    for (int s = 0; s < 2; ++s) {
        const Face side = facingTo(w.h.at(76.9f, 0, s ? 52.15f : 50.25f), w.s.plan.in * (s ? 1.0f : -1.0f));
        written(w.thing(side).of(K::Plaster), side, 0, 1.45f, .26f, 2.6f, "ICES", .008f, kCream);
    }
    look(w, w.free(79.75f, 51.2f, kToRight), 0, .5f, "It sold ices once. Now geraniums");
    cat(w, w.h.at(77.0f, 2.16f, 51.0f), kRust * 1.8f);
}
}
const Yard kNorth[7] = { { 0, 15.2f, 45.0f, 72.95f, cinema }, { 15.2f, 22.6f, 45.0f, 72.95f, drying }, { 22.6f, 36.3f, 45.0f, 72.95f, playground },
    { 36.3f, 44.0f, 45.0f, 72.95f, roses }, { 44.0f, 58.2f, 45.0f, 72.95f, party }, { 58.2f, 72.0f, 45.0f, 72.95f, commons },
    { 72.0f, 91.6f, 45.0f, 72.95f, welder } };

void cat(House& w, const Vec3& at, const Vec3& col, bool along) {
    // Loaf-shaped, asleep.
    NyPart& q = w.h.things.at(at);
    const Vec3 r = along ? w.s.plan.in : w.s.plan.r, n = along ? w.s.plan.r : w.s.plan.in;
    blob(q.of(K::Plaster), at + kUp * .10f, r * .20f, kUp * .10f, n * .13f, col, 5, 9);
    ball(q.of(K::Plaster), at + kUp * .15f + r * .20f, Vec3(.075f, .07f, .075f), col * 1.08f, 5, 8);
    for (float s : { -1.0f, 1.0f })
        for (float z : { 1.0f, -1.0f })
            tri(q.of(K::Plaster), r * z, at + kUp * .20f + r * (.21f + .002f * z) + n * (.065f * s),
                at + kUp * .20f + r * (.21f + .002f * z) + n * (.02f * s), at + kUp * .265f + r * (.21f + .002f * z) + n * (.047f * s), col);
    for (int i = 0; i < 5; ++i) {
        const float a = .5f * (float)i, b = .5f * (float)(i + 1);
        rod(q.of(K::Plaster), at + kUp * .03f - r * (.20f * std::cos(a)) - n * (.17f * std::sin(a)),
            at + kUp * .03f - r * (.20f * std::cos(b)) - n * (.17f * std::sin(b)), .024f, .022f, col * .9f, 5);
    }
}
void lampPost(House& w, const Face& f) {
    Mesh& m = w.thing(f).of(K::Metal);
    lathe(m, f.o, { { .13f, 0 }, { .12f, .22f }, { .055f, .34f }, { .04f, 2.7f }, { .08f, 2.74f }, { 0, 2.80f } }, kIron, 9);
    ball(w.thing(f).glow, f.at(0, 2.95f, 0), Vec3(.15f, .17f, .15f), kWarm, 6, 10);
    lathe(m, f.at(0, 3.08f, 0), { { .17f, 0 }, { .10f, .08f }, { 0, .12f } }, kIron, 9);
    w.s.out.lamps.push_back({ f.at(0, 3.25f, .25f), kWarm, 70, 11, 0, 0 });
    solidOn(w.s, f, -.10f, .10f, 0, 3.0f, -.10f, .10f, Surface::Metal);
}
void popcorn(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    crate(q.of(K::SignBoard), f, -.55f, .55f, .28f, .95f, -.30f, .30f, kRed, 0);
    for (float x : { -.34f, .34f }) {
        const Vec3 c = f.at(x, .28f, .34f);
        rod(q.of(K::Wood), c, c + f.n * .04f, .28f, .28f, kMustard, 14);
        rod(q.of(K::Moulded), c + f.n * .04f, c + f.n * .045f, .20f, .20f, kRed * .8f, 14);
    }
    for (float x : { -.50f, .46f })
        for (float d : { -.28f, .24f }) crate(q.of(K::Bronze), f, x, x + .04f, .95f, 1.75f, d, d + .04f, kBrass, 0);
    crate(q.of(K::SignBoard), f, -.60f, .60f, 1.75f, 1.95f, -.35f, .35f, kRed, 0);
    written(q.of(K::Plaster), f, 0, 1.79f, .13f, 1.0f, "POPCORN", .356f, kCream);
    for (int i = 0; i < 60; ++i)
        ball(q.of(K::Plaster), f.at(w.g.in(-.42f, .42f), .97f + .16f * w.g.f(), w.g.in(-.20f, .20f)), Vec3(.035f, .03f, .035f),
            kCream * w.g.in(.9f, 1.1f), 3, 5);
    lathe(q.of(K::Brushed), f.at(0, 1.35f, 0), { { .10f, 0 }, { .15f, .04f }, { .15f, .16f }, { 0, .20f } }, kSteel, 10);
    ball(q.glow, f.at(.28f, 1.68f, 0), Vec3(.05f, .06f, .05f), kWarm, 4, 7);
    w.s.out.lamps.push_back({ f.at(0, 1.8f, .6f), kWarm, 26, 6, 0, 0 });
    solidOn(w.s, f, -.55f, .55f, 0, 1.95f, -.32f, .38f, Surface::Wood);
}

// The backs of the houses round about: a door up two steps, a drainpipe, a hatch to the coal.
void backs(House& w) {
    struct Back {
        float u;
        bool south;
        float pipe;
        int kind;
    };
    static const Back all[] = { { 6.2f, true, 1.1f, 0 }, { 42.8f, true, 2.4f, 1 }, { 69.9f, true, 2.6f, 0 }, { 60.0f, true, -1.0f, 2 },
        { 4.6f, false, -3.2f, 1 }, { 12.4f, false, 2.2f, 0 }, { 26.2f, false, 2.6f, 2 }, { 34.6f, false, 1.2f, 0 }, { 50.2f, false, -5.6f, 1 },
        { 55.6f, false, 2.0f, 0 }, { 82.6f, false, 2.8f, 2 } };
    static const Vec3 leaf[4] = { { .10f, .20f, .13f }, { .36f, .10f, .07f }, { .12f, .20f, .32f }, { .40f, .32f, .14f } };
    int n = 0;
    for (const Back& b : all) {
        const Face f = facingTo(w.h.at(b.u, 0, b.south ? 17.0f : 73.0f), w.s.plan.in * (b.south ? 1.0f : -1.0f));
        NyPart& q = w.h.forms.at(f.o);
        crate(q.of(K::Stone), f, -.80f, .80f, 0, .19f, .0f, 1.15f, kLimeDark, kNoFoot);
        crate(q.of(K::Stone), f, -.72f, .72f, .19f, .38f, .0f, .78f, kLimeDark * 1.1f, kNoFoot);
        solidOn(w.s, f, -.80f, .80f, 0, .19f, 0, 1.15f, Surface::Stone);
        solidOn(w.s, f, -.72f, .72f, .19f, .38f, 0, .78f, Surface::Stone);
        doorOn(w, f, 0, .38f, leaf[n % 4]);
        bulkhead(w, f, .85f, 2.35f, 22);
        rod(q.of(K::Brushed), f.at(b.pipe, .15f, .08f), f.at(b.pipe, 10.4f, .08f), .045f, .045f, kSteel * .6f, 7);
        for (int i = 0; i < 4; ++i)
            crate(q.of(K::Brushed), f, b.pipe - .08f, b.pipe + .08f, 1.2f + 2.7f * (float)i, 1.26f + 2.7f * (float)i, .0f, .135f, kSteel * .5f, 0);
        if (b.kind == 1) {
            crate(q.of(K::Wood), f, -1.25f, 1.25f, 2.75f, 2.81f, 0, 1.0f, leaf[n % 4] * 1.2f, 0);
            for (float s : { -1.1f, 1.1f }) beam(q.of(K::Wood), f.at(s, 2.2f, .03f), f.at(s, 2.75f, .85f), .03f, leaf[n % 4]);
        }
        if (b.kind == 2) {
            plantIn(w, shifted(f, -1.15f, .4f), .5f, kRust * 1.6f);
            lathe(w.thing(f).of(K::Brushed), f.at(1.2f, 0, .4f), { { .17f, 0 }, { .20f, .32f }, { .18f, .32f }, { 0, .22f } }, kSteel, 11);
        }
        if (b.kind == 0)
            for (int i = 0; i < 9; ++i) {
                const float a = TWO_PI * (float)i / 9.0f, c = TWO_PI * (float)(i + 1) / 9.0f;
                for (int k = 0; k < 3; ++k)
                    beam(w.thing(f).of(K::Plaster),
                        f.at(1.45f + (.13f + .03f * (float)k) * std::cos(a), 1.05f + (.13f + .03f * (float)k) * std::sin(a),
                            .06f + .035f * (float)(k % 2)),
                        f.at(1.45f + (.13f + .03f * (float)k) * std::cos(c), 1.05f + (.13f + .03f * (float)k) * std::sin(c),
                            .06f + .035f * (float)(k % 2)),
                        .014f, kBottle * 2.0f);
            }
        ++n;
    }
}
}}    // namespace pm::kingsin
