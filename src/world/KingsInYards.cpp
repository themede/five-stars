// KingsInYards.cpp - the block of joined yards, the half that looks south.
//
// Fourteen gardens between the backs of Fern Street and Elder Street, with a gate in
// every fence: they were cut one night in a blackout to pass a doctor through, and
// nobody has nailed one shut since. One gets in by the horse walk from Fern Street, by
// the burnt lots from Elder Street, down the lane behind the shops, or through any of
// the houses. u runs east from the backs of the parkway, v north from Fern Street.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
// The horse walk: cobbles between two houses, ivy, a trough, the ring they were tied to.
void horseWalk(House& w) {
    const float u0 = 74.62f;
    w.ground(K::Pavement, 74.50f, 81.04f, .15f, 21.0f, Vec3(.27f, .26f, .25f), .030f);
    NyPart& q = w.h.form(77.7f, 8);
    for (int r = 0; r < 44; ++r)
        for (int i = 0; i < 13; ++i) {    // setts, laid in a bond
            if ((i * 7 + r * 3) % 11 == 0) continue;
            const float u = u0 + .02f + .480f * ((float)i + (r & 1 ? .45f : 0.0f)), v = .40f + .465f * (float)r;
            flat(w.h, q.of(K::Stone), u, u + .43f, v, v + .41f, .036f + .003f * (float)((i + r) % 3), true,
                Vec3(.32f, .31f, .30f) * w.g.in(.78f, 1.12f));
        }
    // An arch of iron with the name, a gate folded back.
    const Face f = w.s.plan.wall(0, 74.46f, 81.08f, .45f, 1);
    for (float x : { .22f, 6.40f }) {
        w.s.box(w.h.form(77, 0).of(K::Brick), 74.46f + x - .20f, 74.46f + x + .20f, 0, 2.7f, .28f, .68f, kBrickDark);
        w.s.box(w.h.form(77, 0).of(K::Stone), 74.46f + x - .21f, 74.46f + x + .24f, 2.7f, 2.82f, .24f, .72f, kLimeDark);
        w.s.solid(74.46f + x - .20f, 74.46f + x + .20f, 0, 2.7f, .28f, .68f);
    }
    Mesh& m = w.h.form(77, 0).of(K::Metal);
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 12; ++i) {
            const float a = PI * (float)i / 12.0f, b = PI * (float)(i + 1) / 12.0f, r = 2.95f + .42f * (float)k;
            beam(m, f.at(3.31f - r * std::cos(a), 2.75f + (.95f + .42f * (float)k) * std::sin(a), 0),
                f.at(3.31f - r * std::cos(b), 2.75f + (.95f + .42f * (float)k) * std::sin(b), 0), .022f, kIron);
        }
    named(m, f, 3.31f, 3.74f, .30f, 3.0f, "HORSE WALK", .02f, kGold * 1.2f);
    w.moves(Mv::Lantern, { f.at(3.31f, 3.68f, 0), f.r, f.n, 0 }, .35f, .15f, 0);
    w.s.out.lamps.push_back({ f.at(3.31f, 2.75f, .1f), kWarm, 60, 9, 0, 0 });
    for (int s = 0; s < 2; ++s) {    // the gate, both leaves back against the walls
        const Face l = facingTo(w.h.at(s ? 80.72f : 74.84f, 0, 2.1f), w.s.plan.r * (s ? -1.0f : 1.0f));
        for (float y : { .12f, 1.9f }) crate(m, l, -1.35f, 1.35f, y, y + .05f, 0, .04f, kIron, 0);
        for (int i = 0; i < 16; ++i)
            crate(m, l, -1.33f + .175f * (float)i, -1.30f + .175f * (float)i, .10f, 2.05f + .25f * std::sin(PI * (float)i / 15.0f), .008f, .034f,
                kIron, kNoFoot);
    }
    const Face L = facingTo(w.h.at(74.46f, 0, 10), w.s.plan.r), R = facingTo(w.h.at(81.08f, 0, 10), w.s.plan.r * -1.0f);
    vines(w, shifted(L, 0, .02f), -4.5f, 5.5f, 0, 7.0f, kHedge, Vec3(), 300);
    vines(w, shifted(R, 0, .02f), -5.0f, 1.0f, 0, 5.0f, kHedge * .85f, Vec3(), 170);
    NyPart& t = w.thing(R);    // the trough, still filled for the pigeons
    crate(t.of(K::Stone), R, 2.0f, 4.0f, 0, .62f, .05f, .70f, kLimeDark, kNoTop | kNoFoot);
    for (float d : { .05f, .59f }) crate(t.of(K::Stone), R, 1.98f, 4.02f, .52f, .64f, d - .01f, d + .12f, kLime, 0);
    facing(t.of(K::Plaster), kUp, R.at(2.0f, .54f, .16f), R.at(4.0f, .54f, .16f), R.at(4.0f, .54f, .59f), R.at(2.0f, .54f, .59f),
        Vec3(.08f, .17f, .18f));
    solidOn(w.s, R, 2.0f, 4.0f, 0, .62f, .05f, .70f, Surface::Stone);
    w.moves(Mv::Drip, shifted(R, 3.0f, .36f, 1.05f), .50f);
    rod(t.of(K::Ironwork), R.at(3.0f, 1.10f, 0), R.at(3.0f, 1.10f, .36f), .022f, .022f, kIron, 6);
    rod(t.of(K::Ironwork), R.at(3.0f, 1.10f, .36f), R.at(3.0f, 1.03f, .38f), .022f, .022f, kIron, 6);
    look(w, R, 3.0f, 1.25f, "HORSES FIRST, it says");
    for (float x : { -2.2f, .2f, 2.6f }) {
        rod(t.of(K::Ironwork), L.at(x, 1.5f, 0), L.at(x, 1.5f, .06f), .03f, .03f, kIron, 7);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
            beam(w.thing(L).of(K::Metal), L.at(x + .10f * std::sin(a), 1.39f + .10f * std::cos(a), .07f),
                L.at(x + .10f * std::sin(b), 1.39f + .10f * std::cos(b), .07f), .009f, kIron);
        }
    }
    crate(w.thing(L).of(K::Stone), L, 4.1f, 4.9f, 0, .20f, .05f, .75f, kLime);
    crate(w.thing(L).of(K::Stone), L, 4.4f, 4.9f, .20f, .42f, .05f, .75f, kLime, kNoFoot);
    solidOn(w.s, L, 4.1f, 4.9f, 0, .20f, .05f, .75f, Surface::Stone);
    solidOn(w.s, L, 4.4f, 4.9f, .20f, .42f, .05f, .75f, Surface::Stone);
    w.person(w.free(78.6f, 5.4f, kToFront), 0, 0, Act::Stand, "leans on the gate and knows everyone", true);
}

// 1: hens, three hives, a row of corn against the parkway's noise.
void hens(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0 + .05f, y.u1, y.v0, y.v1, kLeaf * .9f);
    steppingStones(w, 3.6f, y.v0 + .8f, 3.9f, y.v1 - .8f);
    const Face c = w.free(1.9f, 22.4f, kToRight);
    shed(w, c, 2.2f, 1.6f, Vec3(.48f, .12f, .07f), kSteel * .5f);
    // The run: posts and netting low enough to lean on.
    fence(w, 2.05f, 24.2f, 2.05f, 30.4f, 1.15f, Fence::Link, kOldWood, 2.4f, 3.7f);
    fence(w, .3f, 24.1f, 1.95f, 24.1f, 1.15f, Fence::Link, kOldWood);
    fence(w, .3f, 30.5f, 1.95f, 30.5f, 1.15f, Fence::Link, kOldWood);
    w.ground(K::Plaster, .3f, 2.0f, 24.2f, 30.4f, Vec3(.34f, .27f, .17f), .032f);
    w.moves(Mv::Hen, w.free(1.15f, 27.2f, kToRight, .035f), .7f, 7, 2.6f);
    w.moves(Mv::Hen, w.free(5.6f, 24.5f, kToRight, .025f), 1.3f, 3, 1.8f);
    NyPart& q = w.h.thing(1.1f, 26);
    lathe(q.of(K::Brushed), w.h.at(1.0f, .03f, 25.2f), { { .20f, 0 }, { .21f, .05f }, { .10f, .06f }, { .10f, .30f }, { 0, .38f } }, kSteel, 11);
    crate(q.of(K::Softwood), w.free(.75f, 29.0f, kToRight), -.6f, .6f, .10f, .22f, -.12f, .12f, kPine * .8f, 0);
    for (int i = 0; i < 3; ++i) {    // hives, each its own colour so that the bees know it
        const Face h = w.free(1.1f, 34.2f + 1.7f * (float)i, kToRight);
        static const Vec3 paint[3] = { { .62f, .60f, .54f }, { .56f, .48f, .16f }, { .28f, .44f, .54f } };
        NyPart& b = w.thing(h);
        for (float x : { -.22f, .22f }) crate(b.of(K::Planks), h, x - .03f, x + .03f, 0, .28f, -.20f, .20f, kOldWood);
        for (int k = 0; k < 3 + i % 2; ++k)
            crate(b.of(K::Wood), h, -.29f, .29f, .28f + .22f * (float)k, .49f + .22f * (float)k, -.25f, .25f, paint[i] * (k & 1 ? .92f : 1.0f), 0);
        const float top = .28f + .22f * (float)(3 + i % 2);
        crate(b.of(K::Brushed), h, -.32f, .32f, top, top + .07f, -.28f, .28f, kSteel * .8f, 0);
        crate(b.of(K::Planks), h, -.20f, .20f, .30f, .325f, .25f, .33f, kOldWood, 0);
        for (int k = 0; k < 9; ++k)
            ball(b.of(K::Moulded), h.at(w.g.in(-.4f, .4f), w.g.in(.3f, 1.3f), w.g.in(.3f, .9f)), Vec3(.012f, .010f, .014f), k % 3 ? kMustard : kBlack,
                2, 4);
        solidOn(w.s, h, -.29f, .29f, 0, top, -.25f, .25f, Surface::Wood);
    }
    look(w, w.free(1.1f, 35.9f, kToRight), 0, 1.6f, "Three hives. Walk slowly");
    w.person(w.free(3.0f, 37.4f, kToLeft), 0, 0, Act::Work, "smokes the hive, veil on", true);
    bedOf(w, .4f, 7.5f, 40.6f, 43.2f, 0, Crop::Corn);
    bedOf(w, 5.6f, 7.5f, 27.5f, 33.5f, .28f, Crop::Pumpkins);
    bedOf(w, 5.6f, 7.5f, 34.6f, 39.2f, .28f, Crop::Herbs);
    w.person(w.free(5.6f, 20.6f, kToLeft), 0, 0, Act::Work, "calls the hens by name", true);
    gardenChair(w, w.free(6.6f, 18.8f, kToLeft), kMint);
    sit(w, w.free(6.6f, 18.8f, kToLeft), 0, 0, "A chair among hens");
    serve(w, w.free(1.9f, 22.4f, kToRight), .6f, .7f, NyUse::Work, kFinds, "Find the hen that went over");
}

// 2: behind the synagogue: a booth roofed with branches, a long table, fig and pomegranate.
void court(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf * .85f);
    for (int i = 0; i < 9; ++i)
        for (int k = 0; k < 6; ++k)
            flat(w.h, w.h.form(19, 21).of(K::Stone), 12.4f + 1.52f * (float)i, 13.9f + 1.52f * (float)i, 17.1f + 1.52f * (float)k,
                18.6f + 1.52f * (float)k, .030f + .002f * (float)((i + k) % 3), true, kLime * w.g.in(.72f, .92f));
    const float u0 = 14.2f, u1 = 23.6f, v0 = 28.4f, v1 = 33.0f;    // the booth
    Mesh& o = w.h.form(19, 31).of(K::Wood);
    w.ground(K::Softwood, u0 - .2f, u1 + .2f, v0 - .2f, v1 + .2f, kPine * .7f, .045f);
    for (int i = 0; i < 5; ++i)
        for (float v : { v0, v1 }) {
            const float u = lerpf(u0, u1, .25f * (float)i);
            beam(o, w.h.at(u, 0, v), w.h.at(u, 2.45f, v), .055f, kPine);
            w.s.solid(u - .06f, u + .06f, 0, 2.45f, v - .06f, v + .06f, Surface::Wood);
        }
    for (float v : { v0, v1 }) beam(o, w.h.at(u0 - .2f, 2.48f, v), w.h.at(u1 + .2f, 2.48f, v), .05f, kPine * .9f);
    for (int i = 0; i < 22; ++i) {
        const float u = lerpf(u0 - .1f, u1 + .1f, ((float)i + .5f) / 22.0f);
        beam(o, w.h.at(u, 2.55f, v0 - .35f), w.h.at(u + w.g.in(-.1f, .1f), 2.55f, v1 + .35f), .018f, kMustard * .7f);
        for (int k = 0; k < 9; ++k)
            leafAt(w.h.thing(u, 31).of(K::Grass), w.h.at(u + w.g.in(-.15f, .15f), 2.60f + .02f * (float)k, lerpf(v0, v1, w.g.f())),
                normalize(Vec3(w.g.in(-.6f, .6f), 1, w.g.in(-.6f, .6f))), w.g.in(.16f, .30f), w.g.in(0, 6), kHedge * w.g.in(.7f, 1.1f));
    }
    for (int i = 0; i < 18; ++i) {    // fruit and paper hung from the branches
        const Vec3 p = w.h.at(lerpf(u0 + .4f, u1 - .4f, ((float)i + .5f) / 18.0f), 2.22f - .06f * (float)(i % 3), lerpf(v0 + .5f, v1 - .5f, w.g.f()));
        NyPart& q = w.h.things.at(p);
        rod(q.of(K::Paper), p, p + kUp * .32f, .003f, .003f, kPaper, 3);
        static const Vec3 c[4] = { { .60f, .06f, .05f }, { .70f, .34f, .04f }, { .52f, .56f, .10f }, { .32f, .06f, .20f } };
        if (i % 3 == 2)
            for (int k = 0; k < 3; ++k) lathe(q.of(K::Plaster), p - kUp * (.06f * (float)k), { { .05f, 0 }, { .05f, .035f } }, c[(i + k) % 4], 7);
        else ball(q.of(K::Plaster), p - kUp * .05f, Vec3(.055f, .055f, .055f), c[i % 4], 4, 7);
    }
    const Face T = w.free(18.9f, 30.7f, kToFront, .045f);
    squareTable(w, T, 7.4f, .95f, kPine, 12);
    facing(w.thing(T).of(K::Plaster), kUp, T.at(-3.6f, .7545f, -.18f), T.at(3.6f, .7545f, -.18f), T.at(3.6f, .7545f, .18f), T.at(-3.6f, .7545f, .18f),
        kSkyBlue * 1.3f);
    for (int i = 0; i < 7; ++i)
        for (float z : { -1.0f, 1.0f }) {
            const Face a = facingTo(T.at(-3.0f + 1.0f * (float)i, 0, z * .82f), T.n * -z);
            chair(w.thing(a), a, Seat::Slat, kPine);
            static const char* const who[5] = { "argues a point three rabbis argued", "passes the honey", "holds a baby who holds a spoon",
                "sings the next verse", "wants the recipe" };
            if ((i * 2 + (z > 0)) % 3 != 1) w.person(a, 0, 0, Act::Sit, who[(i * 3 + (z > 0)) % 5], true);
            else if (i == 2) sit(w, a, 0, 0, "Under the branches, among guests");
        }
    for (float u : { 16.6f, 21.2f }) {
        const Vec3 p = w.h.at(u, 2.2f, 30.7f);
        w.moves(Mv::Lantern, { p + kUp * .3f, w.s.plan.r, w.s.plan.in, 0 }, .3f, .13f, u);
        w.s.out.lamps.push_back({ p - kUp * .25f, kWarm, 44, 7, 76, 30 });
    }
    tree(w, 10.4f, 24.0f, 4.6f, 1.9f);
    tree(w, 28.2f, 25.4f, 5.4f, 2.2f);
    tree(w, 27.0f, 39.0f, 6.4f, 2.6f);
    tree(w, 11.6f, 40.0f, 5.0f, 2.1f);
    for (float u : { 10.4f, 28.2f })
        lathe(w.h.form(u, 25).of(K::Stone), w.h.at(u, .02f, u < 20 ? 24.0f : 25.4f),
            { { .85f, 0 }, { .85f, .30f }, { .70f, .30f }, { .68f, .22f }, { 0, .24f } }, kLimeDark, 14);
    bench(w, w.free(27.2f, 28.6f, kToLeft), -1.0f, 1.0f, kOldWood * 1.4f, true);
    sit(w, w.free(27.2f, 28.6f, kToLeft), .4f, .22f, "A bench under the fig");
    bench(w, w.free(10.9f, 30.4f, kToRight), -1.0f, 1.0f, kOldWood * 1.4f, true);
    w.person(w.free(10.9f, 30.4f, kToRight), 0, .22f, Act::Sit, "reads with one finger on the line", true);
    // Boys are not supposed to play ball here.
    line(w, 15.2f, 36.6f, 24.6f, 36.6f, .06f, kFoam, .036f);
    line(w, 15.2f, 43.2f, 24.6f, 43.2f, .06f, kFoam, .036f);
    w.moves(Mv::Ball, w.free(19.9f, 39.9f, kToRight, .13f), 2.8f, .11f, .6f);
    w.person(w.free(16.6f, 39.9f, kToRight), 0, 0, Act::Dance, "kicks, and looks up at the windows", true);
    w.person(w.free(23.2f, 39.9f, kToLeft), 0, 0, Act::Dance, "is goalkeeper because of the coat", true);
    for (int i = 0; i < 5; ++i)
        bedOf(w, 25.0f + 1.15f * (float)i, 25.95f + 1.15f * (float)i, 41.6f, 44.2f, .22f, i % 2 ? Crop::Herbs : Crop::Flowers, kLimeDark);
}

// 3: a band that has the yard on condition it stops at ten.
void band(House& w, const Yard& y) {
    w.ground(K::Pavement, y.u0, y.u1, y.v0, y.v1, Vec3(.34f, .31f, .28f), .034f);
    const float u0 = 32.4f, u1 = 40.6f, v1 = 44.4f, v0 = 39.4f;    // a lean-to open to the south, boards for a floor
    w.s.box(w.h.form(36, 42).of(K::Planks), u0, u1, 0, .18f, v0, v1, kOldWood * 1.2f);
    w.s.solid(u0, u1, 0, .18f, v0, v1, Surface::Wood);
    const Face B = facingTo(w.h.at(.5f * (u0 + u1), .18f, v1 - .05f), w.s.plan.in * -1.0f);
    for (int i = 0; i < 34; ++i)
        crate(w.h.form(36, 44).of(K::Wood), B, -4.08f + .24f * (float)i, -3.85f + .24f * (float)i, 0, 2.45f, -.05f, 0,
            (i * 5 % 7 == 0      ? kTeal * 2.4f
                : i * 3 % 5 == 0 ? kRust * 1.4f
                                 : kPine * .75f) *
                w.g.in(.8f, 1.1f),
            kNoFoot);
    solidOn(w.s, B, -4.1f, 4.1f, 0, 2.45f, -.05f, .02f);
    for (float u : { u0 + .1f, u1 - .1f }) {
        beam(w.h.form(u, 40).of(K::Planks), w.h.at(u, .18f, v0 + .15f), w.h.at(u, 2.95f, v0 + .15f), .06f, kOldWood);
        w.s.solid(u - .07f, u + .07f, .18f, 2.9f, v0 + .08f, v0 + .22f, Surface::Wood);
    }
    for (float z : { 1.0f, -1.0f })
        facing(w.h.form(36, 42).of(K::Metal), normalize(Vec3(0, 1, 0) - w.s.plan.in * .1f) * z, w.h.at(u0 - .25f, 3.05f + .015f * z, v0 - .4f),
            w.h.at(u1 + .25f, 3.05f + .015f * z, v0 - .4f), w.h.at(u1 + .25f, 2.60f + .015f * z, v1 + .05f),
            w.h.at(u0 - .25f, 2.60f + .015f * z, v1 + .05f), z > 0 ? kRust * 1.5f : kOldWood);
    drums(w, w.free(37.0f, 43.0f, kToFront, .18f), Vec3(.46f, .08f, .06f));
    w.person(w.free(37.0f, 43.95f, kToFront, .18f), 0, 0, Act::Dance, "drums on the edge of ten o'clock", true);
    for (int i = 0; i < 3; ++i) {    // amplifiers, their cloth torn, a lamp on each
        const Face a = w.free(33.3f + (i == 2 ? 6.3f : 1.05f * (float)i), 43.7f, kToFront, .18f);
        crate(w.thing(a).of(K::SignBoard), a, -.42f, .42f, 0, .95f + .25f * (float)(i == 0), -.45f, 0, kBlack * 1.8f, 0);
        panel(w.thing(a).of(K::Plaster), a, -.36f, .36f, .08f, .68f + .25f * (float)(i == 0), .006f, i == 1 ? kMustard * .7f : kSlate * 1.6f);
        for (int k = 0; k < 6; ++k)
            lathe(w.thing(a).of(K::Metal), a.at(-.28f + .11f * (float)k, .80f + .25f * (float)(i == 0), 0),
                { { .022f, 0 }, { .02f, .03f }, { 0, .03f } }, kCream, 6);
        ball(w.thing(a).glow, a.at(.34f, .82f + .25f * (float)(i == 0), .012f), Vec3(.014f, .014f, .01f), Vec3(1, .1f, .05f), 3, 5);
        solidOn(w.s, a, -.42f, .42f, 0, .95f + .25f * (float)(i == 0), -.45f, 0);
        beam(w.thing(a).of(K::Moulded), a.at(0, .02f, .05f), a.at(w.g.in(-.5f, .9f), .02f, 1.9f), .008f, kBlack);
    }
    microphone(w, w.free(36.2f, 40.3f, kToFront, .18f), 1.5f);
    w.person(w.free(36.2f, 40.7f, kToFront, .18f), 0, 0, Act::Dance, "sings with the eyes shut", true);
    w.person(w.free(34.4f, 41.4f, kToFront, .18f), 0, 0, Act::Dance, "plays a guitar with four strings left", true);
    w.person(w.free(39.4f, 41.2f, kToFront, .18f), 0, 0, Act::Dance, "walks the bass along the edge", true);
    nyshop::guitar(w.pen(w.free(35.4f, 44.18f, kToFront, .18f)), 0, 1.4f, 0, Vec3(.08f, .30f, .46f));
    nyshop::guitar(w.pen(w.free(39.8f, 44.18f, kToFront, .18f)), 0, 1.4f, 0, Vec3(.58f, .36f, .10f));
    stringLights(w, { 32.4f, 3.0f, 39.2f }, { 45.4f, 3.4f, 30.0f }, .7f, 18);
    stringLights(w, { 40.6f, 3.0f, 39.2f }, { 31.6f, 3.4f, 28.5f }, .7f, 18, Vec3(1.0f, .5f, .35f));
    w.s.out.lamps.push_back({ w.h.at(36.5f, 2.6f, 40.8f), Vec3(1, .70f, .42f), 85, 11, 76, 30 });
    // Whoever listens: a sofa that was carried out and never carried back, crates, a tyre.
    sofa(w, w.free(37.0f, 32.6f, kToBack), 2.1f, Vec3(.40f, .16f, .10f));
    sit(w, w.free(36.6f, 32.7f, kToBack), 0, 0, "The sofa that lives outdoors");
    w.person(w.free(37.5f, 32.7f, kToBack), 0, 0, Act::Sit, "is with the drummer", true);
    for (int i = 0; i < 6; ++i) {
        const Face c = w.free(33.4f + 1.35f * (float)(i % 3) + (i > 2 ? 5.5f : 0), 34.6f + .4f * (float)(i % 2), kToBack);
        crates(w, shifted(c, 0, .25f), 1, i % 2 ? kPine : kRust, 400u + (uint32_t)i);
        if (i % 2 == 0) w.person(c, 0, 0, Act::Sit, i ? "claps on one and three" : "claps on two and four", true);
    }
    for (int i = 0; i < 5; ++i)
        w.person(w.free(34.0f + 1.7f * (float)i, 36.8f + .5f * (float)(i % 2), kToBack), 0, 0, Act::Dance,
            i % 2 ? "dances like nobody is at the window" : "has learnt this one", true);
    lathe(w.h.thing(43.4f, 28).of(K::Metal), w.h.at(43.4f, 0, 28.0f),
        { { .29f, 0 }, { .30f, .02f }, { .30f, .30f }, { .31f, .32f }, { .30f, .34f }, { .30f, .62f }, { .31f, .64f }, { .30f, .86f }, { .27f, .86f },
            { 0, .50f } },
        kRust * 1.2f, 13);
    w.s.solid(43.1f, 43.7f, 0, .86f, 27.7f, 28.3f, Surface::Metal);
    for (int i = 0; i < 7; ++i)
        ball(w.h.thing(43.4f, 28).glow, w.h.at(43.4f + w.g.in(-.16f, .16f), .84f + .08f * (float)(i % 3), 28.0f + w.g.in(-.16f, .16f)),
            Vec3(.05f, .12f, .05f), Vec3(1.0f, .40f + .05f * (float)(i % 3), .06f), 3, 5);
    w.s.out.lamps.push_back({ w.h.at(43.4f, 1.4f, 28.0f), Vec3(1.0f, .46f, .16f), 50, 8, 0, 0 });
    w.moves(Mv::Steam, w.free(43.4f, 28.0f, kToFront, 1.0f), .2f, 1.4f, .3f);
    w.person(w.free(42.2f, 28.4f, kToRight), 0, 0, Act::Stand, "warms both hands at the drum", true);
    shed(w, w.free(43.9f, 20.6f, kToLeft), 2.6f, 2.0f, kSage * 1.1f, kSlate);
    for (int i = 0; i < 9; ++i) bill(w, facingTo(w.h.at(31.27f, 0, 36.0f - .95f * (float)i), w.s.plan.r), 0, .8f, .7f, 1.0f, 500u + (uint32_t)i);
    bikeAt(w, w.free(34.0f, 18.2f, kToBack), kRed);
    bikeAt(w, w.free(36.2f, 18.3f, kToBack), kSkyBlue);
    look(w, w.free(36.4f, 39.4f, kToFront), 0, 1.3f, "The Fence Posts, rehearsing");
}

// 4: the violin mender's: a pond, a red maple, billets of wood drying for the year after next.
void pond(House& w, const Yard& y) {
    w.ground(K::Grass, y.u0, y.u1, y.v0, y.v1, kLeaf * .8f);
    const Vec3 c = w.h.at(49.4f, 0, 31.4f);
    Mesh& p = w.h.form(49.4f, 31.4f).of(K::Plaster);
    auto shore = [&](float a, float k) {
        return c + w.s.plan.r * ((2.15f + .35f * std::sin(2 * a + .6f)) * k * std::cos(a)) +
               w.s.plan.in * ((3.5f + .45f * std::sin(3 * a)) * k * std::sin(a));
    };
    for (int i = 0; i < 28; ++i) {
        const float a = TWO_PI * (float)i / 28.0f, b = TWO_PI * (float)(i + 1) / 28.0f;
        tri(p, kUp, c + kUp * .045f, shore(a, 1) + kUp * .045f, shore(b, 1) + kUp * .045f, Vec3(.045f, .13f, .13f));
        const Vec3 s = shore(a, 1.04f);
        blob(w.h.form(49.4f, 31.4f).of(K::Stone), s + kUp * .06f, w.s.plan.r * w.g.in(.17f, .30f), kUp * w.g.in(.10f, .20f),
            w.s.plan.in * w.g.in(.17f, .30f), kLimeDark * w.g.in(.6f, 1.05f), 4, 7);
    }
    w.s.solid(47.9f, 50.9f, 0, .40f, 29.0f, 33.8f, Surface::Dirt);
    w.moves(Mv::Fish, { c + kUp * .055f, w.s.plan.r, w.s.plan.in, 0 }, 1.4f, 7, 2.4f);
    for (int i = 0; i < 11; ++i) {
        const float a = 2.4f * (float)i, k = .30f + .055f * (float)i;
        const Vec3 q = shore(a, k) + kUp * .062f;
        leafAt(w.h.things.at(q).of(K::Grass), q, kUp, .17f + .03f * (float)(i % 3), a, kLeaf * .8f);
        if (i % 4 == 1)
            for (int j = 0; j < 7; ++j) {
                const float t = TWO_PI * (float)j / 7.0f;
                leafAt(w.h.things.at(q).of(K::Plaster), q + Vec3(std::sin(t) * .05f, .05f, std::cos(t) * .05f),
                    normalize(Vec3(std::sin(t), 1.0f, std::cos(t))), .07f, t, Vec3(.74f, .48f, .56f));
            }
    }
    look(w, w.free(49.4f, 28.4f, kToBack), 0, -.35f, "Seven koi named for composers");
    steppingStones(w, 48.8f, 17.8f, 47.2f, 27.6f);
    steppingStones(w, 46.75f, 28.4f, 46.75f, 43.6f);
    tree(w, 50.9f, 26.2f, 4.2f, 1.9f);
    // A lantern of stone, moss on it.
    {
        const Vec3 o = w.h.at(51.9f, 0, 35.6f);
        lathe(w.h.things.at(o).of(K::Stone), o,
            { { .24f, 0 }, { .20f, .10f }, { .09f, .16f }, { .08f, .62f }, { .22f, .70f }, { .22f, .76f }, { .12f, .78f }, { .12f, 1.02f },
                { .36f, 1.06f }, { .10f, 1.24f }, { .05f, 1.34f }, { 0, 1.38f } },
            kConcrete, 6);
        ball(w.h.things.at(o).glow, o + kUp * .90f, Vec3(.125f, .06f, .125f), kWarm * .8f, 3, 6);
        w.s.solid(51.7f, 52.1f, 0, 1.3f, 35.4f, 35.8f, Surface::Stone);
        w.s.out.lamps.push_back({ o + Vec3(0, 1.6f, 0), kWarm, 22, 5, 76, 30 });
    }
    // The wood: split wedges stacked crosswise under a little roof, a date chalked on every stack.
    for (int s = 0; s < 3; ++s) {
        const Face f = w.free(52.35f, 38.2f + 1.9f * (float)s, kToLeft);
        NyPart& q = w.thing(f);
        for (int r = 0; r < 8; ++r)
            for (int i = 0; i < 4; ++i) {
                if (r & 1)
                    crate(q.of(K::Wood), f, -.78f, .78f, .10f + .15f * (float)r, .22f + .15f * (float)r, -.30f + .21f * (float)i,
                        -.16f + .21f * (float)i, Vec3(.56f, .42f, .25f) * w.g.in(.75f, 1.1f), 0);
                else
                    crate(q.of(K::Wood), f, -.76f + .42f * (float)i, -.54f + .42f * (float)i, .10f + .15f * (float)r, .22f + .15f * (float)r, -.32f,
                        .50f, Vec3(.56f, .42f, .25f) * w.g.in(.75f, 1.1f), 0);
            }
        facing(q.of(K::Metal), normalize(kUp + f.n * .15f), f.at(-.92f, 1.40f, .62f), f.at(.92f, 1.40f, .62f), f.at(.92f, 1.56f, -.36f),
            f.at(-.92f, 1.56f, -.36f), kRust * 1.3f);
        facing(q.of(K::Metal), normalize(-kUp - f.n * .15f), f.at(-.92f, 1.385f, .62f), f.at(.92f, 1.385f, .62f), f.at(.92f, 1.545f, -.36f),
            f.at(-.92f, 1.545f, -.36f), kOldWood);
        static const char* const year[3] = { "1951", "1958", "1964" };
        crate(q.of(K::Plaster), f, -.18f, .18f, .82f, 1.00f, .505f, .515f, kSlate, 0);
        written(q.of(K::Paper), f, 0, .86f, .10f, .3f, year[s], .521f, kPaper);
        solidOn(w.s, f, -.80f, .80f, 0, 1.40f, -.32f, .52f);
    }
    look(w, w.free(52.35f, 40.1f, kToLeft), 0, 1.3f, "Maple. Not to be touched until 1986");
    bench(w, w.free(51.9f, 31.2f, kToLeft), -.8f, .8f, kOldWood * 1.3f, true);
    w.person(w.free(51.9f, 31.2f, kToLeft), 0, .22f, Act::Sit, "listens to one string in the head", true);
    for (int i = 0; i < 7; ++i) shrub(w, 46.45f + .1f * (float)(i % 2), 18.6f + 1.25f * (float)i, .34f, .8f, kHedge * (i % 2 ? .9f : 1.1f));
}

// 5: vegetables. Eight beds, a glasshouse, and a scarecrow dressed better than its maker.
void kitchenGarden(House& w, const Yard& y) {
    w.ground(K::Plaster, y.u0, y.u1, y.v0, y.v1, Vec3(.36f, .29f, .19f), .030f);
    static const Crop crop[8] = { Crop::Tomatoes, Crop::Cabbage, Crop::Beans, Crop::Lettuce, Crop::Carrots, Crop::Tomatoes, Crop::Pumpkins,
        Crop::Flowers };
    for (int i = 0; i < 8; ++i) {
        const float u = 54.0f + 5.9f * (float)(i % 2), v = 27.4f + 4.3f * (float)(i / 2);
        bedOf(w, u, u + 4.4f, v, v + 2.9f, .30f, crop[i], kOldWood * 1.2f);
        static const char* const what[8] = { "TOMATOES", "CABBAGE", "BEANS", "LETTUCE", "CARROTS", "TOMATOES", "PUMPKINS", "FOR HER" };
        NyPart& q = w.h.thing(u + .3f, v);
        beam(q.of(K::Softwood), w.h.at(u + .4f, .2f, v - .05f), w.h.at(u + .4f, .72f, v - .05f), .012f, kPine);
        const Face c = w.free(u + .4f, v - .065f, kToFront);
        crate(q.of(K::Paper), c, -.24f, .24f, .60f, .74f, 0, .012f, kPaper, 0);
        written(q.of(K::Plaster), c, 0, .635f, .065f, .42f, what[i], .017f, kBottle * 1.5f);
    }
    // The glasshouse: white bars, seedlings on two shelves. One can stand in it.
    const float u0 = 61.0f, u1 = 65.2f, v0 = 19.0f, v1 = 24.4f;
    Mesh& m = w.h.form(63, 22).of(K::Metal);
    const Vec3 white = kFoam * .95f;
    for (int i = 0; i <= 6; ++i) {
        const float v = lerpf(v0, v1, (float)i / 6.0f);
        for (float s : { -1.0f, 1.0f }) {
            const float u = s < 0 ? u0 : u1;
            beam(m, w.h.at(u, .5f, v), w.h.at(u, 1.95f, v), .020f, white);
            beam(m, w.h.at(u, 1.95f, v), w.h.at(.5f * (u0 + u1), 3.0f, v), .020f, white);
        }
    }
    for (float y2 : { 1.25f, 1.95f })
        for (float u : { u0, u1 }) beam(m, w.h.at(u, y2, v0), w.h.at(u, y2, v1), .018f, white);
    for (float s : { .5f })
        for (float e : { -1.0f, 1.0f })
            beam(m, w.h.at(.5f * (u0 + u1) + e * s * 2.1f, 2.475f, v0), w.h.at(.5f * (u0 + u1) + e * s * 2.1f, 2.475f, v1), .015f, white);
    beam(m, w.h.at(.5f * (u0 + u1), 3.0f, v0), w.h.at(.5f * (u0 + u1), 3.0f, v1), .03f, white);
    for (float v : { v0, v1 })
        for (int i = 1; i < 6; ++i) {
            const float u = lerpf(u0, u1, (float)i / 6.0f), top = 1.95f + 1.05f * (1 - std::fabs((float)i / 3.0f - 1));
            if (v == v1 || i < 2 || i > 4) beam(m, w.h.at(u, v == v1 ? .5f : .5f, v), w.h.at(u, top, v), .016f, white);
        }
    Mesh& b = w.h.form(63, 22).of(K::Brick);
    for (const Box3& k : { Box3{ u0 - .1f, u0 + .1f, 0, .5f, v0, v1 }, Box3{ u1 - .1f, u1 + .1f, 0, .5f, v0, v1 },
             Box3{ u0 + .1f, u1 - .1f, 0, .5f, v1 - .2f, v1 } }) {
        w.s.box(b, k.u0, k.u1, k.y0, k.y1, k.v0, k.v1, kBrick);
        w.s.solid(k.u0, k.u1, 0, 2.0f, k.v0, k.v1, Surface::Glass);
    }
    for (float s : { -1.0f, 1.0f })
        w.s.solid(s < 0 ? u0 + .1f : u1 - 1.4f, s < 0 ? u0 + 1.4f : u1 - .1f, 0, 2.0f, v0 - .03f, v0 + .03f, Surface::Glass);
    for (float u : { u0 + .45f, u1 - .45f }) {
        for (float y2 : { .72f, 1.18f }) w.s.box(w.h.thing(u, 21.8f).of(K::Softwood), u - .28f, u + .28f, y2, y2 + .03f, v0 + .3f, v1 - .3f, kPine * .9f);
        w.s.solid(u - .30f, u + .30f, 0, 1.2f, v0 + .3f, v1 - .3f, Surface::Wood);
        for (int i = 0; i < 16; ++i)
            for (int k = 0; k < 2; ++k) {
                const Vec3 o = w.h.at(u - .12f + .24f * (float)(i % 2), k ? 1.21f : .75f, v0 + .55f + .29f * (float)i);
                NyPart& q = w.small.at(o);
                lathe(q.of(K::Plaster), o, { { .05f, 0 }, { .07f, .11f }, { .06f, .11f }, { 0, .09f } }, kRust * 1.7f, 7);
                for (int j = 0; j < 3; ++j)
                    leafAt(q.of(K::Grass), o + Vec3(.03f * std::sin(2.1f * (float)j), .17f + .05f * (float)j, .03f * std::cos(2.1f * (float)j)),
                        normalize(Vec3(std::sin(2.1f * (float)j), 1, std::cos(2.1f * (float)j))), .07f, (float)j, kLeaf * w.g.in(.8f, 1.15f));
            }
    }
    look(w, w.free(63.1f, 21.6f, kToRight), 0, 0, "Sixty-four seedlings, all promised");
    w.person(w.free(63.1f, 23.2f, kToLeft), 0, 0, Act::Work, "turns each pot a quarter to the light", true);
    {
        const Vec3 o = w.h.at(59.15f, 0, 34.0f), r = w.s.plan.r;
        NyPart& q = w.h.things.at(o);    // the scarecrow
        beam(q.of(K::Softwood), o, o + kUp * 1.75f, .03f, kPine);
        beam(q.of(K::Softwood), o + kUp * 1.38f - r * .75f, o + kUp * 1.38f + r * .75f, .025f, kPine);
        lathe(q.of(K::Moulded), o + kUp * .72f, { { .30f, 0 }, { .24f, .30f }, { .22f, .62f }, { .08f, .74f }, { 0, .75f } }, kNavy * 2.2f, 10);
        for (float s : { -1.0f, 1.0f }) {
            rod(q.of(K::Moulded), o + kUp * 1.38f + r * (.18f * s), o + kUp * 1.36f + r * (.66f * s), .085f, .10f, kNavy * 2.2f, 8);
            for (int i = 0; i < 6; ++i)
                beam(q.of(K::Plaster), o + kUp * 1.36f + r * (.66f * s),
                    o + kUp * (1.28f + .04f * (float)i) + r * (.86f * s) + w.s.plan.in * (.03f * (float)(i % 3 - 1)), .007f, kMustard);
        }
        ball(q.of(K::Paper), o + kUp * 1.66f, Vec3(.15f, .17f, .15f), kPaper * .8f, 6, 10);
        lathe(q.of(K::Moulded), o + kUp * 1.76f, { { .27f, 0 }, { .27f, .02f }, { .15f, .03f }, { .14f, .16f }, { 0, .17f } }, kBlack * 1.8f, 13);
        block(q.of(K::Moulded), o + kUp * 1.40f - w.s.plan.in * .20f, r * .07f, kUp * .035f, w.s.plan.in * .02f, kRed);
        w.s.solid(59.0f, 59.3f, 0, 1.8f, 33.85f, 34.15f, Surface::Wood);
    }
    look(w, w.free(59.15f, 34.0f, kToFront), 0, .9f, "Its suit was at three weddings");
    compost(w, w.free(54.1f, 20.0f, kToRight));
    compost(w, w.free(54.1f, 21.7f, kToRight));
    barrow(w, w.free(57.6f, 24.2f, .3f), kBottle * 1.6f);
    tools(w, facingTo(w.h.at(56.0f, 0, 17.05f), w.s.plan.in), -.4f, 6);
    lathe(w.h.thing(57.0f, 18.6f).of(K::Wood), w.h.at(58.4f, 0, 18.2f),
        { { .32f, 0 }, { .36f, .45f }, { .32f, .90f }, { .29f, .90f }, { .30f, .70f }, { 0, .70f } }, kOldWood * 1.3f, 13);
    w.s.solid(58.1f, 58.7f, 0, .9f, 17.9f, 18.5f, Surface::Wood);
    w.moves(Mv::Sprinkler, w.free(59.15f, 29.0f, kToFront, .35f), 2.6f);
    w.person(w.free(58.95f, 40.9f, kToLeft), 0, 0, Act::Work, "talks the beans up their poles", true);
    w.person(w.free(56.5f, 26.4f, kToBack), 0, 0, Act::Work, "pinches out tomatoes", true);
    serve(w, w.free(56.2f, 25.6f, kToFront), 0, .5f, NyUse::Work, kParcels, "Take the beans to the church");
}

// 6: bocce, a pergola of grapes over a table for eighteen, and the end of the horse walk.
void bocce(House& w, const Yard& y) {
    w.ground(K::Pavement, y.u0, y.u1, 21.0f, y.v1, Vec3(.40f, .36f, .29f), .030f);
    w.ground(K::Grass, y.u0, 74.4f, y.v0, 21.0f, kLeaf * .85f, .030f);
    const float a0 = 76.8f, a1 = 80.4f, c0 = 23.4f, c1 = 43.6f;    // the alley of crushed shell, kerbed with ties
    w.ground(K::Plaster, a0, a1, c0, c1, Vec3(.56f, .48f, .36f), .035f);
    for (const Box3& k : { Box3{ a0 - .18f, a0, 0, .20f, c0 - .18f, c1 + .18f }, Box3{ a1, a1 + .18f, 0, .20f, c0 - .18f, c1 + .18f },
             Box3{ a0, a1, 0, .20f, c0 - .18f, c0 }, Box3{ a0, a1, 0, .20f, c1, c1 + .18f } })
        w.s.box(w.h.form(78.6f, 33).of(K::Planks), k.u0, k.u1, k.y0, k.y1, k.v0, k.v1, kOldWood);
    for (float v : { 27.0f, 40.0f }) line(w, a0 + .05f, v, a1 - .05f, v, .04f, kRed * .8f, .040f);
    static const Vec3 set[3] = { { .52f, .06f, .05f }, { .06f, .28f, .14f }, { .70f, .68f, .62f } };
    for (int i = 0; i < 9; ++i)
        ball(w.h.thing(78.6f, 39).of(K::Plaster),
            w.h.at(78.6f + .9f * std::sin(2.4f * (float)i), i ? .085f : .065f, 39.6f + 1.2f * std::cos(2.4f * (float)i)),
            i ? Vec3(.053f, .053f, .053f) : Vec3(.028f, .028f, .028f), i ? set[i % 2] : set[2], 6, 10);
    w.moves(Mv::Ball, w.free(78.3f, 33.0f, kToBack, .088f), 6.0f, .053f, 0);
    look(w, w.free(78.6f, 24.8f, kToBack), 0, 0, "Bocce. The loser washes up");
    w.person(w.free(78.0f, 24.6f, kToBack), 0, 0, Act::Dance, "bowls, and follows it with one hip", true);
    w.person(w.free(79.4f, 42.7f, kToFront), 0, 0, Act::Look, "measures with a bootlace", true);
    w.person(w.free(75.9f, 38.0f, kToRight), 0, 0, Act::Look, "disputes the bootlace", true);
    // The pergola: six posts, beams, wire, vines with fruit in them.
    const float p0 = 67.4f, p1 = 73.4f, q0 = 25.2f, q1 = 40.4f;
    for (int i = 0; i < 4; ++i)
        for (float u : { p0, p1 }) {
            const float v = lerpf(q0, q1, (float)i / 3.0f);
            w.s.box(w.h.form(u, v).of(K::Brick), u - .18f, u + .18f, 0, 2.5f, v - .18f, v + .18f, kBrickBuff);
            w.s.solid(u - .18f, u + .18f, 0, 2.5f, v - .18f, v + .18f);
        }
    for (float u : { p0, p1 }) beam(w.h.form(u, 33).of(K::Planks), w.h.at(u, 2.60f, q0 - .5f), w.h.at(u, 2.60f, q1 + .5f), .09f, kOldWood);
    for (int i = 0; i < 17; ++i) {
        const float v = lerpf(q0 - .3f, q1 + .3f, (float)i / 16.0f);
        beam(w.h.form(70, v).of(K::Planks), w.h.at(p0 - .5f, 2.76f, v), w.h.at(p1 + .5f, 2.76f, v), .045f, kOldWood * 1.2f);
        Mesh& g = w.h.thing(70, v).of(K::Grass);    // the roof is seen from every yard, so it stays in
        for (int k = 0; k < 17; ++k)
            leafAt(g, w.h.at(lerpf(p0 - .4f, p1 + .4f, w.g.f()), 2.80f + .09f * w.g.f(), v + w.g.in(-.5f, .5f)),
                normalize(Vec3(w.g.in(-.8f, .8f), 1, w.g.in(-.8f, .8f))), w.g.in(.13f, .22f), w.g.in(0, 6), kLeaf * w.g.in(.65f, 1.05f));
        for (int k = 0; k < 2; ++k) {
            const Vec3 c = w.h.at(lerpf(p0 + .4f, p1 - .4f, w.g.f()), 2.62f, v + .3f);
            Mesh& p = w.small.at(c).of(K::Plaster);
            for (int j = 0; j < 9; ++j)
                ball(p,
                    c + Vec3(.045f * std::sin(2.4f * (float)j) * (1 - .08f * (float)j), -.032f * (float)j,
                            .045f * std::cos(2.4f * (float)j) * (1 - .08f * (float)j)),
                    Vec3(.024f, .024f, .024f), (i + k) % 3 ? Vec3(.20f, .06f, .22f) : Vec3(.42f, .50f, .16f), 3, 5);
        }
    }
    const Face T = w.free(70.4f, 32.8f, kToRight);
    squareTable(w, T, 11.0f, .98f, kPine * .8f, 18);
    NyPart& tq = w.thing(T);
    for (int i = 0; i < 5; ++i) {
        const Vec3 c = T.at(-4.2f + 2.1f * (float)i, .752f, .02f);
        if (i % 2) {
            lathe(tq.of(K::Metal), c, { { .06f, 0 }, { .075f, .08f }, { .06f, .16f }, { .018f, .22f }, { .02f, .32f }, { 0, .32f } },
                Vec3(.05f, .13f, .06f), 10);
            lathe(tq.of(K::Plaster), c, { { .078f, 0 }, { .085f, .08f }, { .07f, .12f } }, kMustard * .8f, 10);
        } else {
            lathe(tq.of(K::Stone), c, { { .10f, 0 }, { .24f, .06f }, { .22f, .06f }, { 0, .02f } }, kTileWhite, 13);
            for (int j = 0; j < 9; ++j)
                ball(tq.of(K::Plaster), c + Vec3(.10f * std::sin(2.4f * (float)j), .075f, .10f * std::cos(2.4f * (float)j)), Vec3(.05f, .03f, .05f),
                    i == 2 ? Vec3(.56f, .10f, .05f) : Vec3(.60f, .46f, .22f), 3, 6);
        }
    }
    static const char* const at18[9] = { "opens the wine of the year of the flood", "has been told to eat", "says it was better last year",
        "says that every year", "cuts bread against the chest", nullptr, "falls asleep between courses", "keeps the score in olive stones",
        "wants to be excused" };
    for (int i = 0; i < 9; ++i)
        for (float z : { -1.0f, 1.0f }) {
            const Face a = facingTo(T.at(-4.8f + 1.2f * (float)i, 0, z * .84f), T.n * -z);
            chair(w.thing(a), a, i % 3 ? Seat::Slat : Seat::Shell, i % 3 == 1 ? kPine : i % 3 ? kSkyBlue * .8f : kMustard * .8f);
            const int k = (i * 2 + (z > 0)) % 9;
            if (z > 0 ? i % 2 == 0 : i % 2 == 1) {
                if (at18[k]) w.person(a, 0, 0, Act::Sit, at18[k], true);
                else sit(w, a, 0, 0, "Under the grapes: there is always room");
            }
        }
    for (float v : { 27.6f, 32.8f, 38.0f }) {
        w.moves(Mv::Lantern, w.free(70.4f, v, kToRight, 2.70f), .30f, .12f, v);
        w.s.out.lamps.push_back({ w.h.at(70.4f, 2.1f, v), kWarm, 46, 7, 76, 30 });
    }
    const Face O = w.free(67.6f, 42.9f, kToFront);    // the clay oven somebody's uncle built
    NyPart& oq = w.thing(O);
    crate(oq.of(K::Brick), O, -.9f, .9f, 0, .85f, -1.3f, 0, kBrick, kNoFoot);
    for (int i = 0; i < 10; ++i)
        for (int k = 0; k < 4; ++k) {
            auto at = [&](int a, int b) {
                const float t = PI * (float)a / 10.0f, r = .42f * PI * (float)b / 4.0f;
                return O.at(-.80f * std::cos(t) * std::cos(r * .0f + (float)b * .39f), .85f + .85f * std::sin(t),
                    -.65f - .60f * std::sin((float)b * .39f) + .55f);
            };
            const Vec3 mid = (at(i, k) + at(i + 1, k) + at(i + 1, k + 1) + at(i, k + 1)) * .25f;
            if (length(cross(at(i + 1, k) - at(i, k), at(i, k + 1) - at(i, k))) > 1e-5f)
                facing(oq.of(K::Plaster), mid - O.at(0, .85f, -.55f), at(i, k), at(i + 1, k), at(i + 1, k + 1), at(i, k + 1),
                    kRust * 2.0f + Vec3(.1f, .1f, .08f));
        }
    {
        const Arch mouth{ 0, .32f, 1.05f, 1.22f, .20f };
        archRing(oq.of(K::Brick), shifted(O, 0, -.06f), mouth, .13f, 0, .08f, kBrickDark, 10);
        for (int i = 0; i < 6; ++i)
            ball(oq.glow, O.at(-.18f + .07f * (float)i, .93f + .02f * (float)(i % 2), .012f), Vec3(.05f, .05f, .04f), Vec3(1.0f, .38f, .06f), 3, 5);
    }
    solidOn(w.s, O, -.9f, .9f, 0, 1.6f, -1.3f, 0, Surface::Stone);
    w.moves(Mv::Steam, shifted(O, 0, -.6f, 1.8f), .15f, 1.8f);
    w.person(O, .2f, .8f, Act::Work, "feeds the oven a chair leg");
    tree(w, 69.0f, 19.6f, 5.6f, 2.3f);
    bedOf(w, 66.4f, 68.0f, 18.0f, 20.4f, 0, Crop::Flowers);
    bench(w, w.free(75.6f, 29.8f, kToRight), -1.2f, 1.2f, kOldWood * 1.4f, true);
    w.person(w.free(75.6f, 29.8f, kToRight), .5f, .22f, Act::Sit, "was champion in another country", true);
    sit(w, w.free(75.6f, 29.8f, kToRight), -.5f, .22f, "The bench of former champions");
}

// 7: a yard for mending: motorcycles, a hoist, tyres, oil in the cracks.
void mending(House& w, const Yard& y) {
    w.ground(K::Pavement, y.u0, y.u1, y.v0, y.v1, Vec3(.29f, .28f, .27f), .030f);
    for (int i = 0; i < 9; ++i) {
        const float a = 2.4f * (float)i;
        lathe(w.h.form(86, 28).of(K::Plaster), w.h.at(86.0f + 3.4f * std::sin(a), .037f + .001f * (float)i, 29.0f + 6.0f * std::cos(a)),
            { { w.g.in(.25f, .7f), 0 }, { 0, .001f } }, Vec3(.055f, .05f, .05f), 11);
    }
    // A lean-to with a bench along the houses, tools over it.
    const Face B = facingTo(w.h.at(86.4f, 0, 17.06f), w.s.plan.in);
    squareTable(w, shifted(B, 0, .50f), 6.4f, .80f, kOldWood * 1.3f, 0);
    for (int i = 0; i < 15; ++i) {
        const float x = -2.9f + .41f * (float)i;
        NyPart& q = w.thing(B);
        rod(q.of(K::Metal), B.at(x, 1.45f, .05f), B.at(x, 1.75f, .05f), .016f, .010f, i % 3 ? kSteel : kRed, 5);
        lathe(q.of(K::Brushed), B.at(x, 1.75f, .05f), { { .035f, 0 }, { .035f, .03f }, { 0, .03f } }, kSteel, 6);
    }
    crate(w.thing(B).of(K::Planks), B, -3.1f, 3.1f, 1.40f, 1.86f, .004f, .025f, kOldWood, 0);
    for (int i = 0; i < 6; ++i) {
        const Vec3 c = B.at(-2.7f + 1.05f * (float)i, .752f, .45f);
        if (i % 2) lathe(w.thing(B).of(K::Enamel), c, { { .09f, 0 }, { .09f, .22f }, { .03f, .27f }, { 0, .27f } }, i % 4 == 1 ? kRed : kMustard, 9);
        else crate(w.thing(B).of(K::Enamel), { c, B.r, B.n, 0 }, -.17f, .17f, 0, .15f, -.10f, .10f, i ? kSkyBlue * .7f : kRed * .9f, 0);
    }
    for (float s : { -1.0f, 1.0f }) {
        beam(w.h.form(86, 19.5f).of(K::Planks), B.at(3.4f * s, 0, 2.4f), B.at(3.4f * s, 2.45f, 2.4f), .055f, kOldWood);
        w.s.solid(86.4f + 3.4f * s - .06f, 86.4f + 3.4f * s + .06f, 0, 2.4f, 19.40f, 19.52f, Surface::Wood);
    }
    for (float z : { 1.0f, -1.0f })
        facing(w.h.form(86, 19).of(K::Metal), normalize(kUp + B.n * .2f) * z, B.at(-3.7f, 2.50f + .012f * z, 2.7f),
            B.at(3.7f, 2.50f + .012f * z, 2.7f), B.at(3.7f, 3.0f + .012f * z, 0), B.at(-3.7f, 3.0f + .012f * z, 0),
            z > 0 ? kSteel * .6f : kOldWood * .8f);
    w.s.out.lamps.push_back({ w.h.at(86.4f, 2.2f, 18.6f), kDay, 55, 8, 74, 25 });
    ball(w.h.form(86, 19).glow, w.h.at(86.4f, 2.48f, 18.6f), Vec3(.06f, .07f, .06f), kDay, 4, 7);
    w.person(B, .8f, 1.3f, Act::Work, "files a part that is not made any more");
    static const Vec3 paint[4] = { { .50f, .05f, .04f }, { .05f, .10f, .22f }, { .06f, .06f, .065f }, { .60f, .42f, .10f } };
    for (int i = 0; i < 4; ++i) motorcycle(w, w.free(83.0f + 1.55f * (float)i, 23.6f + .5f * (float)(i % 2), kToBack + .15f), paint[i], i == 2);
    look(w, w.free(84.5f, 24.1f, kToBack), 0, 1.5f, "Four machines, enough parts for three");
    // One in pieces on a cloth, its frame hung from the hoist.
    const Vec3 c = w.h.at(86.6f, 0, 31.4f), r = w.s.plan.r, in = w.s.plan.in;
    for (int i = 0; i < 3; ++i) {
        const float a = 2.1f * (float)i;
        beam(w.h.form(86.6f, 31.4f).of(K::Metal), c + Vec3(std::sin(a), 0, std::cos(a)) * 1.55f, c + kUp * 3.2f, .04f, kMustard);
        const Vec3 p = c + Vec3(std::sin(a), 0, std::cos(a)) * 1.4f;
        const Vec3 q = p - w.s.plan.o;
        w.s.solid(dot(q, r) - .08f, dot(q, r) + .08f, 0, 1.6f, dot(q, in) - .08f, dot(q, in) + .08f, Surface::Metal);
    }
    for (int i = 0; i < 9; ++i)
        beam(w.h.form(86.6f, 31.4f).of(K::Metal), c + kUp * (3.15f - .13f * (float)i),
            c + kUp * (3.04f - .13f * (float)i) + r * (i & 1 ? .015f : -.015f), .010f, kSteel);
    crate(w.h.thing(86.6f, 31.4f).of(K::Brushed), w.free(86.6f, 31.4f, .4f), -.22f, .22f, 1.35f, 1.75f, -.17f, .17f, kSteel * .8f, 0);
    for (int i = 0; i < 6; ++i)
        rod(w.h.thing(86.6f, 31.4f).of(K::Brushed), c + kUp * (1.76f + .035f * (float)i), c + kUp * (1.775f + .035f * (float)i), .16f, .16f, kSteel,
            10);
    flat(w.h, w.h.thing(86.6f, 31.4f).of(K::Moulded), 84.9f, 88.3f, 30.5f, 32.5f, .050f, true, kNavy * 1.8f);
    for (int i = 0; i < 22; ++i) {
        const Vec3 p = w.h.at(85.1f + .15f * (float)i, .05f, 30.7f + .23f * (float)((i * 5) % 8));
        Mesh& m = w.h.things.at(p).of(K::Metal);
        if (i % 3) lathe(m, p, { { .04f, 0 }, { .04f, .05f }, { .02f, .05f }, { 0, .02f } }, i % 2 ? kSteel : kBrass * .8f, 7);
        else rod(m, p, p + r * .16f + kUp * .02f, .014f, .014f, kChrome, 5);
    }
    w.person(w.free(86.0f, 33.3f, kToFront), 0, 0, Act::Work, "has one bolt left over", true);
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < 2 + k % 3 + k / 2; ++i) tyre(w, 82.2f + .02f * (float)(i % 2), .11f + .20f * (float)i, 36.0f + .78f * (float)k, .33f);
    w.s.solid(81.85f, 82.55f, 0, .6f, 35.6f, 38.8f, Surface::Dirt);
    for (int i = 0; i < 5; ++i) {
        const Vec3 o = w.h.at(90.6f, 0, 35.4f + .68f * (float)i);
        lathe(w.h.things.at(o).of(K::Metal), o,
            { { .28f, 0 }, { .29f, .02f }, { .29f, .30f }, { .30f, .32f }, { .29f, .34f }, { .29f, .62f }, { .30f, .64f }, { .29f, .88f },
                { 0, .87f } },
            i % 3 == 0   ? kSkyBlue * .7f
            : i % 3 == 1 ? kRust * 1.3f
                         : kBottle * 1.5f,
            13);
    }
    w.s.solid(90.3f, 90.9f, 0, .88f, 35.1f, 38.4f, Surface::Metal);
    hoopPost(w, w.free(86.4f, 44.0f, kToFront), true);
    courtLines(w, 83.2f, 89.6f, 37.0f, 43.9f, kFoam * .9f, true);
    w.moves(Mv::Ball, w.free(86.4f, 41.2f, kToBack, .12f), 1.6f, .12f, 1.5f);
    w.person(w.free(86.4f, 39.4f, kToBack), 0, 0, Act::Dance, "shoots from where the oil stain is", true);
    w.person(w.free(88.4f, 40.6f, kToLeft), 0, 0, Act::Dance, "is open, has been open all day", true);
    serve(w, w.free(84.4f, 28.4f, kToBack), 0, 0, NyUse::Work, kParcels, "Ride a part across the bridge");
    dustbins(w, w.free(90.2f, 44.3f, kToFront), 2);
}
}

const Yard kSouth[7] = { { 0, 8.0f, 17.05f, 45.0f, hens }, { 8.0f, 31.2f, 17.05f, 45.0f, court }, { 31.2f, 45.9f, 17.05f, 45.0f, band },
    { 45.9f, 52.7f, 17.05f, 45.0f, pond }, { 52.7f, 66.0f, 17.05f, 45.0f, kitchenGarden }, { 66.0f, 81.2f, 17.05f, 45.0f, bocce },
    { 81.2f, 91.6f, 17.05f, 45.0f, mending } };

void tyre(House& w, float u, float y, float v, float r) {
    const Vec3 c = w.h.at(u, y - .10f, v);
    lathe(w.h.things.at(c).of(K::Plaster), c,
        { { .62f * r, .0f }, { .92f * r, .0f }, { r, .05f }, { r, .14f }, { .92f * r, .19f }, { .62f * r, .19f }, { .58f * r, .12f },
            { .58f * r, .02f } },
        kRubber * 1.6f, 13);
}
void motorcycle(House& w, const Face& f, const Vec3& paint, bool bare) {
    // Looks along +d; leans on its stand.
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const Vec3 up = normalize(kUp + f.r * .13f);
    auto at = [&](float d, float y, float x = 0) { return f.o + f.n * d + up * y + f.r * x; };
    for (float d : { -.72f, .72f }) {
        const Vec3 c = at(d, .33f);
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14.0f, b = TWO_PI * (float)(i + 1) / 14.0f;
            const Vec3 e0 = f.n * std::cos(a) + up * std::sin(a), e1 = f.n * std::cos(b) + up * std::sin(b), s = f.r * .055f;
            facing(p, e0 + e1, c + e0 * .33f - s, c + e1 * .33f - s, c + e1 * .33f + s, c + e0 * .33f + s, kRubber * 1.6f);
            for (float z : { -1.0f, 1.0f }) {
                facing(p, f.r * z, c + e0 * .24f + s * z, c + e1 * .24f + s * z, c + e1 * .33f + s * z, c + e0 * .33f + s * z, kRubber * 1.4f);
                if (i % 2) beam(m, c + f.r * (.03f * z), c + e0 * .25f, .004f, kChrome);
            }
        }
        rod(m, c - f.r * .07f, c + f.r * .07f, .05f, .05f, kChrome, 8);
    }
    for (float x : { -.08f, .08f }) {
        beam(m, at(.72f, .33f, x), at(.46f, .98f, x), .020f, kChrome);
        beam(m, at(-.72f, .33f, x), at(-.12f, .42f, x), .018f, kBlack * 1.6f);
    }
    beam(m, at(.42f, .86f), at(-.55f, .66f), .024f, kBlack * 1.6f);
    beam(m, at(.42f, .80f), at(.18f, .22f), .022f, kBlack * 1.6f);
    beam(m, at(.18f, .22f), at(-.20f, .24f), .022f, kBlack * 1.6f);
    block(m, at(-.02f, .36f), f.r * .13f, up * .13f, f.n * .20f, kSteel * .8f);
    for (int i = 0; i < 6; ++i) block(m, at(.04f, .50f + .035f * (float)i), f.r * .10f, up * .008f, f.n * .10f, kSteel);
    if (!bare) {
        const size_t from = m.verts.size();
        blob(m, at(.12f, .86f), f.r * .13f, up * .12f, f.n * .28f, paint, 6, 11);
        smooth(m, from, .2f);
        block(p, at(-.38f, .80f), f.r * .13f, up * .05f, f.n * .30f, kBlack * 1.4f);
        for (float d : { -.72f, .72f })
            for (int i = 0; i < 6; ++i) {
                const float a = .35f + PI * .75f * (float)i / 6.0f, b = .35f + PI * .75f * (float)(i + 1) / 6.0f;
                const Vec3 c = at(d, .33f), e0 = f.n * std::cos(a) + up * std::sin(a), e1 = f.n * std::cos(b) + up * std::sin(b);
                for (float z : { 1.0f, -1.0f })
                    facing(m, (e0 + e1) * z, c + e0 * (.38f + .004f * z) - f.r * .08f, c + e1 * (.38f + .004f * z) - f.r * .08f,
                        c + e1 * (.38f + .004f * z) + f.r * .08f, c + e0 * (.38f + .004f * z) + f.r * .08f, paint);
            }
    }
    beam(m, at(.44f, 1.02f, -.34f), at(.44f, 1.04f, .34f), .014f, kChrome);
    for (float x : { -.34f, .34f }) rod(p, at(.44f, 1.03f, x), at(.38f, 1.02f, x * 1.25f), .02f, .02f, kRubber * 1.6f, 6);
    rod(m, at(.52f, .92f), at(.64f, .91f), .09f, .085f, kChrome, 11);
    rod(q.glow, at(.64f, .91f), at(.645f, .91f), .07f, .07f, Vec3(.5f, .48f, .40f), 11);
    for (float x : { .15f, .19f }) rod(m, at(.05f, .30f, x), at(-.85f, .30f + (x - .15f), x), .032f, .042f, kChrome, 8);
    beam(m, at(-.10f, .24f, .10f), f.at(.30f, .01f, -.10f), .014f, kBlack);
    solidOn(w.s, f, -.28f, .30f, 0, .95f, -1.0f, 1.0f, Surface::Metal);
}

// ================================ all of them ================================
void yards(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Yards, 27.0f, 46.0f);
    horseWalk(w);
    for (const Yard& y : kSouth) y.make(w, y);
    for (const Yard& y : kNorth) y.make(w, y);
    // Fences: no two neighbours ever agreed on one. A gate in each.
    struct Run {
        float u0, v0, u1, v1, high;
        Fence kind;
        Vec3 col;
        float g0, g1;
    };
    static const Run runs[] = { { 8.0f, 17.15f, 8.0f, 44.85f, 1.75f, Fence::Boards, kPine * .8f, 20.2f, 21.5f },
        { 31.2f, 17.15f, 31.2f, 44.85f, 2.0f, Fence::Brick, kBrick, 13.6f, 14.9f },
        { 45.9f, 17.15f, 45.9f, 44.85f, 1.9f, Fence::Boards, kTeal * 1.8f, 7.6f, 8.9f },
        { 52.7f, 17.15f, 52.7f, 44.85f, 1.5f, Fence::Hedge, kHedge, 8.6f, 10.0f },
        { 66.0f, 17.15f, 66.0f, 44.85f, 1.3f, Fence::Link, kSteel * .8f, 6.6f, 7.9f },
        { 81.2f, 21.6f, 81.2f, 44.85f, 1.8f, Fence::Boards, kRust * 1.5f, .2f, 1.7f },
        { 91.6f, 17.15f, 91.6f, 44.85f, 2.0f, Fence::Link, kSteel * .8f, 9.6f, 11.6f },
        { 15.2f, 45.15f, 15.2f, 72.85f, 1.8f, Fence::Boards, kSage, 8.0f, 9.3f },
        { 22.6f, 45.15f, 22.6f, 72.85f, 1.2f, Fence::Pickets, kFoam, 5.4f, 6.7f },
        { 36.3f, 45.15f, 36.3f, 72.85f, 1.5f, Fence::Hedge, kHedge, 6.6f, 8.0f },
        { 44.0f, 45.15f, 44.0f, 72.85f, 1.35f, Fence::Iron, kIron, 5.6f, 6.9f },
        { 58.2f, 45.15f, 58.2f, 72.85f, 1.7f, Fence::Boards, kMustard * .9f, 7.0f, 8.3f },
        { 72.0f, 45.15f, 72.0f, 72.85f, 1.3f, Fence::Link, kOldWood, 8.6f, 10.0f },
        { 91.6f, 45.15f, 91.6f, 72.85f, 2.0f, Fence::Boards, kSlate * 2.2f, 8.4f, 10.2f },
        // the long one between the two rows of houses
        { .1f, 45.0f, 15.1f, 45.0f, 1.8f, Fence::Boards, kOldWood * 1.3f, 3.2f, 4.5f },
        { 15.3f, 45.0f, 31.1f, 45.0f, 2.0f, Fence::Brick, kBrickBuff, 1.6f, 2.9f },
        { 31.3f, 45.0f, 45.8f, 45.0f, 2.1f, Fence::Boards, kPine * .7f, 9.9f, 11.2f },
        { 46.3f, 45.0f, 52.3f, 45.0f, 1.6f, Fence::Hedge, kHedge * .9f, .0f, 1.3f },
        { 52.8f, 45.0f, 65.9f, 45.0f, 1.3f, Fence::Pickets, kMint * 1.1f, 5.7f, 7.0f },
        { 66.1f, 45.0f, 81.1f, 45.0f, 1.7f, Fence::Boards, kRust * 1.7f, 7.9f, 9.2f },
        { 81.3f, 45.0f, 91.5f, 45.0f, 2.2f, Fence::Link, kSteel * .7f, .2f, 1.5f } };
    for (const Run& r : runs) fence(w, r.u0, r.v0, r.u1, r.v1, r.high, r.kind, r.col, r.g0, r.g1);
    // The lane behind the shops: flags, bins by every back door, cats, a lamp at both ends.
    w.ground(K::Pavement, 91.75f, 94.95f, .2f, 72.9f, Vec3(.31f, .30f, .28f), .030f);
    const Face E = facingTo(w.h.at(95.0f, 0, 45), w.s.plan.r * -1.0f);
    for (float v : { 20.0f, 27.0f, 33.0f, 39.6f, 48.6f, 58.4f, 69.0f })
        dustbins(w, facingTo(w.h.at(94.5f, 0, v), w.s.plan.r * -1.0f), 2 + (int)v % 2);
    for (float v : { 24.0f, 46.6f, 60.6f })
        for (int i = 0; i < 3; ++i)
            crates(w, facingTo(w.h.at(94.55f, 0, v + .52f * (float)i), w.s.plan.r * -1.0f), 1 + (i + (int)v) % 3, i % 2 ? kPine : kSkyBlue * .7f,
                600u + (uint32_t)(v * 3) + (uint32_t)i);
    for (float v : { 23.0f, 43.0f, 66.0f }) bulkhead(w, E, dot(w.h.at(95.0f, 0, v) - E.o, E.r), 3.0f, 40);
    for (int i = 0; i < 4; ++i)
        washing(
            w, { 91.7f, 5.2f + .5f * (float)(i % 2), 26.0f + 11.0f * (float)i }, { 94.9f, 5.4f + .5f * (float)(i % 2), 26.0f + 11.0f * (float)i }, 3);
    w.person(w.free(94.0f, 53.6f, kToLeft), 0, 0, Act::Stand, "takes ten minutes, and has taken twenty", true);
    w.person(w.free(93.0f, 38.8f, kToRight), 0, 0, Act::Stand, "smokes flour out of the lungs", true);
    backs(w);
    w.label("The joined yards", 60, 45);
}
}}    // namespace pm::kingsin
