// KingsInPool.cpp - Grove Street baths in July: a bathhouse one goes through (tickets,
// two changing rooms, a cold shower nobody escapes), and behind it an open pool raised on
// its deck, a paddling pool under an iron mushroom, a snack window, a stand of steps.
//
// Nothing is dug: the deck is 1.0 over the ground, and the pool stands inside it. The
// water is at .82, its floor at .03, so a body wades where a swimmer lies.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kAqua(.16f, .50f, .56f), kAquaLight(.34f, .64f, .66f), kDeckTile(.62f, .56f, .44f);
void swimmer(House& w, float u, float v, float y, float turn, const Vec3& cap, const Vec3& skin, int stroke) {
    // Head, shoulders and what shows of the arms; the rest is under.
    const Face f = w.free(u, v, turn, y);
    Mesh& m = w.small.at(f.o).of(K::Plaster);
    ball(m, f.at(0, .10f, .28f), Vec3(.10f, .11f, .10f), skin, 5, 9);
    ball(m, f.at(0, .15f, .26f), Vec3(.105f, .085f, .105f), cap, 4, 9);
    blob(m, f.at(0, -.01f, .02f), f.r * .20f, kUp * .07f, f.n * .20f, skin, 4, 9);
    if (stroke == 0) {
        beam(m, f.at(.18f, .03f, .05f), f.at(.30f, .30f, .22f), .035f, skin);
        beam(m, f.at(.30f, .30f, .22f), f.at(.24f, .06f, .52f), .03f, skin);
    }
    if (stroke == 1)
        for (float s : { -1.0f, 1.0f }) beam(m, f.at(.17f * s, .02f, .05f), f.at(.46f * s, .01f, .20f), .035f, skin);
    if (stroke == 2) {
        for (float s : { -.09f, .09f }) { beam(m, f.at(s, .01f, -.55f), f.at(s, .06f, -.95f), .04f, skin); }
    }
    for (int i = 0; i < 28; ++i) {
        const int ring = i / 14;
        if (i * 5 % 14 > 9) continue;
        const float a = TWO_PI * (float)i / 14.0f, b = a + TWO_PI / 14.0f, r0 = .38f + .26f * (float)ring, r1 = r0 + .035f - .012f * (float)ring;
        auto at = [&](float t, float z) { return f.at(z * std::cos(t), .006f, 1.2f * z * std::sin(t)); };
        facing(m, kUp, at(a, r0), at(a, r1), at(b, r1), at(b, r0), kAquaLight * 1.25f);
    }
}
void guardChair(House& w, const Face& f) {    // a high white seat with a ring and an umbrella
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Wood);
    for (float x : { -.38f, .38f })
        for (float d : { -.45f, .45f }) beam(m, f.at(x * 1.25f, 0, d * 1.2f), f.at(x, 1.75f, d * .8f), .035f, kFoam);
    for (int i = 0; i < 5; ++i)
        beam(m, f.at(-.46f + .015f * (float)i, .30f + .3f * (float)i, .53f - .035f * (float)i),
            f.at(.46f - .015f * (float)i, .30f + .3f * (float)i, .53f - .035f * (float)i), .022f, kFoam);
    crate(m, f, -.42f, .42f, 1.72f, 1.78f, -.38f, .40f, kFoam, 0);
    crate(m, f, -.42f, .42f, 1.78f, 2.50f, -.40f, -.35f, kRed, 0);
    for (float x : { -.42f, .38f }) crate(m, f, x, x + .04f, 2.02f, 2.06f, -.36f, .36f, kFoam, 0);
    rod(q.of(K::Brushed), f.at(.40f, 1.78f, -.42f), f.at(.40f, 3.55f, -.42f), .02f, .02f, kSteel, 6);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
        for (float s : { 1.0f, -1.0f })
            tri(q.of(K::Plaster), kUp * s, f.at(.1f, 3.62f + .01f * s, -.1f),
                f.at(.1f + 1.0f * std::cos(a), 3.25f + .01f * s, -.1f + 1.0f * std::sin(a)),
                f.at(.1f + 1.0f * std::cos(b), 3.25f + .01f * s, -.1f + 1.0f * std::sin(b)), i & 1 ? kRed : kFoam);
    }
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f, b = TWO_PI * (float)(i + 1) / 12.0f;
        beam(q.of(K::Plaster), f.at(.30f * std::cos(a), 1.05f + .30f * std::sin(a), .56f), f.at(.30f * std::cos(b), 1.05f + .30f * std::sin(b), .56f),
            .05f, (i / 3) & 1 ? kRed : kFoam);
    }
    solidOn(w.s, f, -.48f, .48f, 0, 1.75f, -.5f, .52f, Surface::Wood);
}
void towelOn(House& w, const Face& f, const Vec3& a, const Vec3& b) {
    Mesh& m = w.small.at(f.o).of(K::Plaster);
    for (int i = 0; i < 6; ++i)
        facing(m, kUp, f.at(-.38f, .012f, -.85f + .28f * (float)i), f.at(.38f, .012f, -.85f + .28f * (float)i),
            f.at(.38f, .012f, -.57f + .28f * (float)i), f.at(-.38f, .012f, -.57f + .28f * (float)i), i & 1 ? a : b);
}
void changing(House& w, int room, float u0, float u1, float v1, const Vec3& col, uint32_t seed) {
    const float c = .5f * (u0 + u1);
    lockers(w, w.wallAt(room, 0, c), -.36f * std::floor((u1 - u0 - 1.2f) / .72f), 2 * (int)std::floor((u1 - u0 - 1.2f) / .72f), col, 1.9f);
    for (int i = 0; i < 2; ++i) {
        const float u = lerpf(u0, u1, .33f + .34f * (float)i);
        const Face b = w.free(u, .5f * v1 + 1.0f, kToRight, kFoot);
        bench(w, b, -1.6f, 1.6f, kPine, false);
        NyPart& p = w.thing(b);
        Dice g(seed + (uint32_t)i);
        for (int k = 0; k < 4; ++k) {
            const float x = -1.3f + .75f * (float)k;
            crate(p.of(K::Plaster), b, x - .16f, x + .16f, .47f, .52f + .05f * g.f(), .06f, .32f, g.of(kCloths), 0);
            if (k & 1)
                for (float s : { -.06f, .06f })
                    blob(p.of(K::Plaster), b.at(x + s, .035f, .5f), b.r * .04f, kUp * .03f, b.n * .11f, g.of(kCloths), 4, 6);
        }
    }
}
}

void swimmingPool(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Pool, 42.0f, 60.0f);
    const float W = plan.w, D = 66.5f, c = .5f * W, deck = 1.0f, level = .82f;
    const Vec3 tile(.60f, .58f, .50f), stone = kLime * 1.05f, blue = kSkyBlue;
    const int v = w.volume({ .6f, W - .6f, 0, 6.4f, .8f, 11.6f }, K::Brick, Vec3(.54f, .40f, .24f), .8f);
    w.base(v, K::Stone, stone * .85f, .8f);
    auto tiled = [&](const Vec3& dado) {
        Finish t = finish(kFoam, 1.9f, dado, Ground::Tiles, tile, tile * .9f);
        t.grain = .3f;
        t.dress.dadoSkin = K::Stone;
        t.dress.crown = .06f;
        t.dress.crownOut = .04f;
        return t;
    };
    const Finish wet = tiled(blue * 1.25f), pink = tiled(Vec3(.60f, .30f, .28f));
    const float h = 4.4f, m0 = 18.6f, m1 = W - 18.6f;
    const int hall = w.space({ m0, m1, kFoot, h, 1.15f, 7.4f }, wet, "Grove Street baths", .24f, .35f);
    const int men = w.space({ 1.0f, m0 - .3f, kFoot, h, 1.15f, 7.4f }, wet, "Changing: gentlemen", .2f, .4f);
    const int women = w.space({ m1 + .3f, W - 1.0f, kFoot, h, 1.15f, 7.4f }, pink, "Changing: ladies", .2f, .4f);
    const int rain = w.space({ 9.0f, W - 9.0f, kFoot, h, 7.7f, 11.25f }, wet, "The cold showers", .22f, .25f);
    const int pump = w.space(
        { 1.0f, 8.7f, kFoot, h, 7.7f, 11.25f }, finish(kBrickBuff, 0, kOak, Ground::Plain, kConcrete, kConcrete), "The pump room", .16f, .3f);
    const int snack = w.space({ W - 8.7f, W - 1.0f, kFoot, h, 7.7f, 11.25f }, wet, "The fried dough window", .22f, .5f);
    w.door(hall, 0, c - 1.5f, c + 1.5f, 3.0f, stone, .2f);
    w.door(hall, 3, 4.6f, 5.9f, 2.3f, blue);
    w.door(hall, 1, 4.6f, 5.9f, 2.3f, blue);
    w.door(men, 2, 13.0f, 14.6f, 2.4f, blue);
    w.door(women, 2, W - 14.6f, W - 13.0f, 2.4f, blue);
    w.door(rain, 2, c - 2.0f, c + 2.0f, 2.8f, blue);
    w.door(men, 2, 4.2f, 5.4f, 2.2f, kSteel);
    w.door(women, 2, W - 5.4f, W - 4.2f, 2.2f, blue);
    w.hatch(snack, 2, W - 7.8f, W - 2.2f, 1.75f, 3.3f, kRed, .1f);
    for (int i = 0; i < 4; ++i) {
        w.glass(men, 0, 2.2f + 4.0f * (float)i, 4.8f + 4.0f * (float)i, 2.45f, 3.9f, 5, 2, blue);
        w.glass(women, 0, W - 4.8f - 4.0f * (float)i, W - 2.2f - 4.0f * (float)i, 2.45f, 3.9f, 5, 2, blue);
    }
    w.raise();
    // ---- the front: brick piers, a big round window full of waves, fishes in tile
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(.5f * f.len, 0, 0));
    const float fc = .5f * f.len;
    course(w, f, 0, f.len, 5.75f, .36f, .24f, stone);
    for (int i = 0; i < 10; ++i)
        if (i != 4 && i != 5) pilasterOn(w, f, .6f + (f.len - 1.2f) * (float)i / 9.0f, .34f, .8f, 5.75f, .14f, stone);
    for (float s : { -1.0f, 1.0f }) {
        pilasterOn(w, f, fc + 2.35f * s, .5f, 0, 6.4f, .34f, stone);
        lathe(q.of(K::Stone), f.at(fc + 2.35f * s, 6.4f, .0f),
            { { .5f, 0 }, { .5f, .16f }, { .22f, .26f }, { .42f, .56f }, { .42f, .78f }, { .16f, 1.0f }, { 0, 1.05f } }, stone, 12);
    }
    crate(q.of(K::Stone), f, fc - 3.1f, fc + 3.1f, 3.35f, 4.6f, .345f, .52f, stone, 0);
    named(q.of(K::Metal), f, fc, 3.72f, .52f, 5.8f, "GROVE STREET BATHS", .53f, blue * .8f);
    awning(w, f, fc - 1.8f, fc + 1.8f, 3.34f, 1.2f, blue, kFoam, 9);
    for (int i = 0; i < 8; ++i) {
        const float x = 3.05f + (f.len - 6.1f) * (float)i / 7.0f;
        if (std::abs(x - fc) < 4) continue;
        for (int k = 0; k < 3; ++k) {
            const float y = 4.72f + .28f * (float)k;
            for (int j = 0; j < 10; ++j)
                beam(q.of(K::Plaster), f.at(x - 1.6f + .32f * (float)j, y + (j & 1 ? .10f : 0), .02f),
                    f.at(x - 1.28f + .32f * (float)j, y + (j & 1 ? 0 : .10f), .02f), .03f, k & 1 ? kAqua : blue);
        }
    }
    // ---- the hall: a ticket desk with a wire of keys, the rules, a clock that rules
    {
        const Face k = w.free(c, 5.4f, kToFront, kFoot);
        buffet(w, k, -2.6f, 2.6f, 1.08f, .6f, K::Marble, blue, kMarble, 6);
        w.person(k, -.8f, -1.0f, Act::Work, "a dime, a towel, a key on a string", true);
        w.person(k, .9f, -1.0f, Act::Sit, "blows a whistle at the word splash", true);
        serve(w, k, -.8f, .55f, NyUse::Work, kFinds, "Hunt for a lost locker key");
        NyPart& p = w.thing(k);
        for (int i = 0; i < 6; ++i)
            crate(p.of(K::Plaster), k, .2f + .36f * (float)(i % 3), .5f + .36f * (float)(i % 3), 1.09f + .09f * (float)(i / 3),
                1.175f + .09f * (float)(i / 3), -.45f, -.12f, i & 1 ? kFoam : kSkyBlue, 0);
    }
    {
        const Face k = w.wallAt(hall, 2, c);
        NyPart& p = w.thing(k);
        crate(p.of(K::Softwood), k, -2.4f, 2.4f, 1.3f, 2.9f, 0, .05f, kPine, 0);
        for (int r = 0; r < 5; ++r)
            for (int i = 0; i < 16; ++i) {
                const float x = -2.2f + .29f * (float)i, y = 2.72f - .30f * (float)r;
                ball(p.of(K::Bronze), k.at(x, y, .06f), Vec3(.012f, .012f, .015f), kBrass, 3, 5);
                if ((i * 7 + r * 3) % 5) {
                    crate(p.of(K::Plaster), k, x - .03f, x + .03f, y - .11f, y - .03f, .055f, .065f, kCloths[(i + r) % 6], 0);
                    beam(p.of(K::Brushed), k.at(x, y - .11f, .06f), k.at(x, y - .18f, .06f), .008f, kSteel);
                }
            }
        clockOn(w, k, 0, 3.55f, .34f);
    }
    for (float s : { -1.0f, 1.0f }) {
        const Face k = w.wallAt(hall, s < 0 ? 3 : 1, 2.8f);
        menu(w, k, 0, 2.05f, 1.6f, 1.5f, s < 0 ? "NO RUNNING" : "NO DIVING", blue * .7f, kFoam);
        bench(w, k, -.9f, .9f, kPine, false);
        if (s < 0) w.person(k, .3f, .24f, Act::Sit, "waits with a rubber ring already on", true);
    }
    for (float u : { m0 + 2.4f, m1 - 2.4f }) globe(w, u, h, 3.4f, .22f, 84, .5f);
    radiator(w, w.wallAt(hall, 0, m0 + 1.8f), -.6f, .6f);
    changing(w, men, 1.0f, m0 - .3f, 7.4f, kSkyBlue, 5);
    changing(w, women, m1 + .3f, W - 1.0f, 7.4f, Vec3(.60f, .30f, .28f), 9);
    for (int i = 0; i < 3; ++i) {
        tubes(w, 3.6f + 5.6f * (float)i, h, 4.6f, 1.6f, false, i == 1 ? 90.0f : 0.0f);
        tubes(w, W - 3.6f - 5.6f * (float)i, h, 4.6f, 1.6f, false, i == 1 ? 90.0f : 0.0f);
    }
    for (int s = 0; s < 2; ++s) {
        const int rm = s ? women : men;
        const float u = s ? W - 9.4f : 9.4f;
        const Face k = w.wallAt(rm, 2, u);
        for (int i = 0; i < 3; ++i) basin(w, k, -.9f + .9f * (float)i, false);
        mirrorOn(w, k, -1.3f, 1.3f, 1.15f, 2.05f, kSteel);
        w.person(k, 0, .8f, Act::Look, s ? "tucks hair under a cap with flowers on" : "tries a muscle, then the other one");
        const Face t = w.wallAt(rm, s ? 1 : 3, 3.6f);
        bench(w, t, -1.2f, 1.2f, kPine, false);
        w.person(t, 0, .24f, Act::Sit, s ? "wrings out a braid" : "has lost one sock already", true);
    }
    {
        const Face k = w.wallAt(rain, 0, c);
        for (int i = 0; i < 6; ++i) {
            const float x = -3.6f + 1.44f * (float)i;
            NyPart& p = w.thing(k);
            rod(p.of(K::Chrome), k.at(x, 1.1f, .06f), k.at(x, 2.55f, .06f), .016f, .016f, kChrome, 6);
            beam(p.of(K::Chrome), k.at(x, 2.55f, .06f), k.at(x, 2.6f, .42f), .015f, kChrome);
            lathe(p.of(K::Chrome), k.at(x, 2.50f, .42f), { { .10f, 0 }, { .10f, .02f }, { .03f, .08f }, { 0, .09f } }, kChrome, 10);
            w.moves(Mv::Drip, shifted(k, x, .42f, 2.48f), 2.3f);
            if (i == 1 || i == 4) w.person(k, x, .62f, Act::Dance, i == 1 ? "in and out, does not count" : "sings, for the echo");
        }
        for (float u : { 12.0f, c, W - 12.0f }) globe(w, u, h, 9.6f, .2f, 64, .4f);
    }
    // Pumps for whoever wanders in; dough for whoever smells it.
    {
        for (int i = 0; i < 2; ++i) {
            const Vec3 o = w.h.at(2.4f + 1.9f * (float)i, kFoot, 9.0f);
            NyPart& p = w.h.forms.at(o);
            lathe(p.of(K::Metal), o,
                { { .55f, 0 }, { .55f, .1f }, { .62f, .3f }, { .62f, 1.9f }, { .45f, 2.2f }, { .10f, 2.3f }, { .10f, 2.9f }, { 0, 2.9f } },
                i ? kBottle * 2.0f : kSkyBlue, 14);
            w.s.solid(1.8f + 1.9f * (float)i, 3.0f + 1.9f * (float)i, kFoot, 2.4f, 8.4f, 9.6f, Surface::Metal);
            rod(p.of(K::Brushed), o + kUp * .5f + plan.in * .6f, o + kUp * .5f + plan.in * 2.2f, .09f, .09f, kSteel, 8);
            nyshop::clock(w.pen(facingTo(o + kUp * 1.45f - plan.in * .63f, plan.in * -1.0f)), 0, 0, 0, .13f);
        }
        const Vec3 o = w.h.at(7.4f, kFoot, 9.8f);
        NyPart& p = w.h.things.at(o);
        lathe(p.of(K::Enamel), o + kUp * .4f, { { .28f, 0 }, { .32f, .12f }, { .28f, .3f }, { 0, .34f } }, kRed, 12);
        crate(p.of(K::Ironwork), w.free(7.4f, 9.8f, kToFront, kFoot), -.4f, .4f, 0, .4f, -.4f, .4f, kIron, kNoFoot);
        w.s.solid(7.0f, 7.8f, kFoot, .9f, 9.4f, 10.2f, Surface::Metal);
        w.moves(Mv::Wheel, w.free(7.4f, 9.32f, kToFront, .72f), .22f, 7.0f);
        w.person(w.free(6.0f, 9.0f, kToRight, kFoot), 0, 0, Act::Work, "listens to it with a screwdriver", true);
        look(w, w.free(5.35f, 8.4f, kToRight, kFoot), .0f, 0, "The pumps: built for a warship");
        bulkhead(w, w.wallAt(pump, 3, 9.6f), 0, 2.8f, 50);
    }
    // The kitchen's floor is the deck's height at the window, so nobody has to stoop.
    {
        const Face k = w.wallAt(snack, 2, W - 5.0f);
        w.s.box(w.h.form(W - 5, 10).of(K::Softwood), W - 8.68f, W - 1.02f, kFoot, .60f, 10.0f, 11.24f, kPine * .8f);
        w.s.solid(W - 8.7f, W - 1.0f, kFoot, .60f, 10.0f, 11.25f, Surface::Wood);
        for (int i = 0; i < 2; ++i) {
            const float y = .30f + .15f * (float)i, z = 9.4f + .3f * (float)i;
            w.s.box(w.h.form(W - 5, 9.8f).of(K::Softwood), W - 8.68f, W - 1.02f, kFoot, y, z, 9.995f, kPine * (.6f + .1f * (float)i));
            w.s.solid(W - 8.7f, W - 1.0f, kFoot, y, z, 10.0f, Surface::Wood);
        }
        w.person(shifted(k, 0, 0, .45f), -.9f, .75f, Act::Work, "shakes sugar on with both hands");
        kitchenRange(w, shifted(w.wallAt(snack, 0, W - 2.4f), 0, .02f), 0, kFoam);
        hoodOver(w, w.wallAt(snack, 0, W - 2.4f), -.07f, .83f, h - kFoot);
        fridge(w, w.wallAt(snack, 0, W - 7.4f), 0, kFoam);
        globe(w, W - 4.4f, h, 9.4f, .18f, 56, .4f);
        const Face o = shifted(w.outer(v, 2), w.on(v, 2, W - 5.0f));
        neon(w, o, 0, 3.85f, .42f, "FRIED DOUGH", .06f, Vec3(1.0f, .45f, .20f));
        serve(w, shifted(o, 0, 0, deck), .8f, .85f, NyUse::Shop, 3, "Fried dough, sugar to the elbows");
        crate(w.thing(o).of(K::SignBoard), o, -2.9f, 2.9f, 1.84f, 1.90f, 0, .36f, kRed, 0);
    }

    // ======== the deck: slabs of tile round two basins ========
    const float d0 = 14.2f, P0 = 7.6f, P1 = 41.2f, Q0 = 20.0f, Q1 = 38.0f, k0 = 15.6f, k1 = 24.8f, z0 = 45.6f, z1 = 54.8f, e0 = .9f, e1 = W - .9f,
                end = D - .5f;
    auto slab = [&](float u0, float u1, float v0, float v1) {
        Mesh& m = w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Stone);
        flat(w.h, m, u0, u1, v0, v1, deck, true, kDeckTile);
        w.s.solid(u0, u1, 0, deck, v0, v1, Surface::Stone);
    };
    // Laid in bays, so that each patch reaches no farther than it is seen; grout lines over it.
    slab(e0, 25.0f, d0, Q0);
    slab(25.0f, e1, d0, Q0);
    slab(e0, P0, Q0, Q1);
    slab(P1, e1, Q0, Q1);
    slab(e0, 25.0f, Q1, z0);
    slab(25.0f, e1, Q1, z0);
    slab(e0, k0, z0, z1);
    slab(k1, e1, z0, z1);
    slab(e0, 25.0f, z1, end);
    slab(25.0f, e1, z1, end);
    // The terrace before the snack window is at the height of the deck.
    slab(W - 9.0f, e1, 11.65f, d0);
    facing(w.h.form(W - 9, 13).of(K::Stone), plan.r * -1.0f, w.h.at(W - 9.0f, 0, 11.65f), w.h.at(W - 9.0f, 0, d0), w.h.at(W - 9.0f, deck, d0),
        w.h.at(W - 9.0f, deck, 11.65f), kSkyBlue * .9f);
    railing(w.h, w.h.at(W - 8.95f, deck, 11.7f), w.h.at(W - 8.95f, deck, d0), 1.0f, Rail::Iron);
    for (int i = 0; i < 21; ++i) {
        const float u = e0 + (e1 - e0) * (float)(i + 1) / 22.0f;
        for (const auto& s : { std::pair<float, float>{ d0, Q0 }, { Q1, z0 }, { z1, end } })
            flat(w.h, w.h.form(u, s.first).of(K::Stone), u - .03f, u + .03f, s.first + .02f, s.second - .02f, deck + .006f, true, kDeckTile * .72f);
    }
    for (const auto& s : { std::pair<float, float>{ d0, Q0 }, { Q1, z0 }, { z1, end } })
        for (float z = s.first + 1.9f; z < s.second - .5f; z += 2.2f)
            flat(w.h, w.h.form(c, z).of(K::Stone), e0, e1, z - .03f, z + .03f, deck + .011f, true, kDeckTile * .72f);
    {
        const Vec3 side = kSkyBlue * .9f;
        for (int i = 0; i < 4; ++i) {
            const float u0 = i == 1 ? e1 : e0, z = i == 2 ? end : d0;
            if (i == 0 || i == 2)
                facing(w.h.form(c, z).of(K::Stone), plan.in * (i ? 1.0f : -1.0f), w.h.at(e0, 0, z), w.h.at(e1, 0, z), w.h.at(e1, deck, z),
                    w.h.at(e0, deck, z), side);
            else
                facing(w.h.form(u0, c).of(K::Stone), plan.r * (i == 1 ? 1.0f : -1.0f), w.h.at(u0, 0, d0), w.h.at(u0, 0, end), w.h.at(u0, deck, end),
                    w.h.at(u0, deck, d0), side);
        }
    }
    w.ground(K::Pavement, .5f, W - .5f, 11.6f, d0, kPave * 1.25f, .030f);
    for (int s = 0; s < 3; ++s) {
        const float u = s == 0 ? c : s == 1 ? 6.0f : W - 10.7f, wide = s ? 1.1f : 2.6f;
        for (int i = 0; i < 5; ++i) {
            const float y = .167f * (float)(i + 1), z = d0 - 1.6f + .32f * (float)i;
            w.s.box(w.h.form(u, z).of(K::Stone), u - wide, u + wide, y - .167f, y, z, d0 - .005f, i & 1 ? tile : tile * 1.1f);
            w.s.solid(u - wide, u + wide, 0, y, z, d0, Surface::Stone);
        }
        for (float e : { -1.0f, 1.0f })
            railing(w.h, w.h.at(u + e * (wide - .06f), .167f, d0 - 1.5f), w.h.at(u + e * (wide - .06f), deck, d0 + .1f), .9f, Rail::Iron, false);
    }
    for (float s : { -1.0f, 1.0f }) {
        const float a = s < 0 ? 7.2f : c + 2.7f, b = s < 0 ? c - 2.7f : W - 11.9f;
        railing(w.h, w.h.at(a, deck, d0 + .08f), w.h.at(b, deck, d0 + .08f), 1.0f, Rail::Iron);
    }
    // The basins: a floor, walls of small tile, lanes drawn on the bottom and floated on top.
    auto basinAt = [&](float u0, float u1, float v0, float v1, float top, bool lanes) {
        Mesh& m = w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Stone);
        const Vec3 A[4] = { w.h.at(u0, 0, v0), w.h.at(u1, 0, v0), w.h.at(u1, 0, v1), w.h.at(u0, 0, v1) };
        const Vec3 in_[4] = { plan.in, plan.r * -1.0f, plan.in * -1.0f, plan.r };
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = A[i], b = A[(i + 1) % 4];
            facing(m, in_[i], a + kUp * top, b + kUp * top, b + kUp * (deck - .10f), a + kUp * (deck - .10f), kAqua);
            facing(m, in_[i], a + kUp * (deck - .10f), b + kUp * (deck - .10f), b + kUp * deck, a + kUp * deck, kFoam);
            facing(m, kUp, a + kUp * (deck + .012f), b + kUp * (deck + .012f), b - in_[i] * .35f + kUp * (deck + .012f),
                a - in_[i] * .35f + kUp * (deck + .012f), kFoam);
        }
        w.moves(Mv::Water, { w.h.at(.5f * (u0 + u1), top + .02f, .5f * (v0 + v1)), plan.r, plan.in, 0 }, .5f * (u1 - u0) - .02f,
            .5f * (v1 - v0) - .02f, lanes ? .035f : .018f);
        const int nu = lanes ? 12 : 4, nv = lanes ? 6 : 4;    // seen from afar, and under the moving sheet: water in patches of light
        for (int i = 0; i < nu; ++i)
            for (int j = 0; j < nv; ++j)
                flat(w.h, m, lerpf(u0, u1, (float)i / (float)nu), lerpf(u0, u1, (float)(i + 1) / (float)nu), lerpf(v0, v1, (float)j / (float)nv),
                    lerpf(v0, v1, (float)(j + 1) / (float)nv), top - .06f, true,
                    lerp(kAqua, kAquaLight, .5f + .5f * std::sin(2.1f * (float)i + 1.7f * (float)j)));
    };
    basinAt(P0, P1, Q0, Q1, level, true);
    basinAt(k0, k1, z0, z1, .80f, false);
    w.ground(K::Stone, P0, P1, Q0, Q1, kAquaLight, .04f);
    w.s.solid(P0, P1, 0, .10f, Q0, Q1, Surface::Stone);
    w.s.solid(k0, k1, 0, .62f, z0, z1, Surface::Stone);
    for (int i = 0; i < 4; ++i) {
        const float z = Q0 + .34f * (float)i, y = .82f - .18f * (float)i;
        w.s.box(w.h.form(c, z).of(K::Stone), c - 6, c + 6, .10f, y, z, z + .34f, kFoam * (1.0f - .08f * (float)i));
        w.s.solid(c - 6, c + 6, .10f, y, z, z + .34f, Surface::Stone);
        w.s.box(w.h.form(c, Q1).of(K::Stone), P1 - .34f * (float)(i + 1), P1 - .34f * (float)i, .10f, y, Q1 - 3.0f, Q1 - .3f,
            kFoam * (1.0f - .08f * (float)i));
        w.s.solid(P1 - .34f * (float)(i + 1), P1 - .34f * (float)i, .10f, y, Q1 - 3.0f, Q1 - .3f, Surface::Stone);
    }
    for (int l = 0; l < 3; ++l) {
        const float z = 24.8f + 3.2f * (float)l;
        for (int i = 0; i < 84; ++i) {
            const float u = P0 + .4f * (float)i + .2f;
            rod(w.h.thing(u, z).of(K::Plaster), w.h.at(u - .15f, level + .06f, z), w.h.at(u + .15f, level + .06f, z), .055f, .055f,
                (i / 5) & 1 ? kFoam
                : l == 1    ? kYellow
                            : kRed,
                6);
        }
    }
    for (int i = 0; i < 4; ++i)
        for (float s : { -1.0f, 1.0f }) {
            const float u = s < 0 ? P0 - .42f : P1 + .42f, z = 23.2f + 3.2f * (float)i;
            const Face k = w.free(u, z, s < 0 ? kToRight : kToLeft, deck);
            NyPart& p = w.thing(k);
            crate(p.of(K::Stone), k, -.32f, .32f, .013f, .46f, -.36f, .30f, kFoam, kNoFoot);
            block(p.of(K::Wood), k.at(0, .50f, -.02f), k.r * .32f, kUp * .03f, k.n * .36f - kUp * .04f, blue);
            solidOn(w.s, k, -.32f, .32f, 0, .5f, -.36f, .32f, Surface::Stone);
            char t[2] = { (char)('1' + i), 0 };
            written(p.of(K::Plaster), turnedBack(shifted(k, 0, -.36f)), 0, .14f, .22f, .3f, t, .008f, blue * .6f);
        }
    // In the water and round it.
    {
        static const Vec3 skin[4] = { { .46f, .29f, .20f }, { .22f, .13f, .085f }, { .34f, .21f, .13f }, { .54f, .37f, .28f } };
        for (int i = 0; i < 15; ++i) {
            const int lane = i % 4;
            const float u = 10.6f + 2.05f * (float)i + 1.1f * w.g.f(),
                        z = i < 8 ? 23.2f + 3.2f * (float)lane + w.g.in(-.7f, .7f) : 35.2f + 2.0f * w.g.f();
            swimmer(w, u, z, level + .03f, i & 1 ? kToRight : i % 3 ? kToLeft : kToBack, kCloths[i % 6], skin[(i * 3) % 4], i % 4);
        }
        static const char* const g[6] = { "stands to the ribs, saying it is lovely", "teaches a small one to float",
            "holds a breath, counts on fingers", "splashes, denies it", "practises the turn, misses the wall", "wrinkled since noon, not leaving" };
        for (int i = 0; i < 6; ++i)
            w.person(w.free(13.0f + 4.4f * (float)i, i & 1 ? 35.8f : 22.6f, i & 1 ? kToFront : kToBack, .10f), 0, 0, i % 3 ? Act::Dance : Act::Stand,
                g[i], true);
    }
    guardChair(w, w.free(4.0f, 29.0f, kToRight, deck));
    guardChair(w, w.free(c, 41.0f, kToFront, deck));
    w.person(w.free(4.0f, 31.0f, kToRight, deck), 0, 0, Act::Stand, "zinc on the nose, whistle in the teeth", true);
    w.person(w.free(c + 1.4f, 41.0f, kToFront, deck), 0, 0, Act::Look, "has not blinked since the bell", true);
    {
        const Face b = w.free(P1 + 1.6f, Q0 + 1.0f, kToLeft, deck);
        NyPart& p = w.thing(b);
        for (float x : { -.28f, .28f }) {
            rod(p.of(K::Chrome), b.at(x, .0f, -.9f), b.at(x, 1.1f, -.9f), .03f, .03f, kChrome, 7);
            rod(p.of(K::Chrome), b.at(x, 1.1f, -.9f), b.at(x, 1.1f, .4f), .025f, .025f, kChrome, 7);
            rod(p.of(K::Chrome), b.at(x, 0, .3f), b.at(x, 1.1f, .4f), .03f, .03f, kChrome, 7);
        }
        crate(p.of(K::Softwood), b, -.24f, .24f, .62f, .68f, -1.0f, 2.6f, kPine * 1.2f, 0);
        crate(p.of(K::Brushed), b, -.3f, .3f, .013f, .62f, -.1f, .15f, kSteel, kNoFoot);
        solidOn(w.s, b, -.3f, .3f, 0, 1.1f, -1.0f, .4f, Surface::Metal);
        look(w, b, .9f, -.4f, "NO DIVING, says the diving board");
    }
    // The small pool: an iron mushroom that rains, a frog that spits, armbands.
    {
        const Vec3 o = w.h.at(.5f * (k0 + k1), .62f, .5f * (z0 + z1));
        NyPart& p = w.h.forms.at(o);
        lathe(p.of(K::Metal), o,
            { { .16f, 0 }, { .12f, .3f }, { .10f, 2.1f }, { 1.35f, 2.0f }, { 1.5f, 2.12f }, { 1.2f, 2.5f }, { .5f, 2.78f }, { 0, 2.82f } }, kRed, 18);
        for (int i = 0; i < 9; ++i) {
            const float a = 2.4f * (float)i, r = .3f + .095f * (float)i;
            blob(p.of(K::Plaster), o + Vec3(r * std::cos(a), 2.75f - .19f * r * r, r * std::sin(a)), Vec3(.15f, 0, 0), kUp * .05f, Vec3(0, 0, .15f),
                kFoam, 4, 9);
        }
        w.s.solid(.5f * (k0 + k1) - .16f, .5f * (k0 + k1) + .16f, .62f, 3.0f, .5f * (z0 + z1) - .16f, .5f * (z0 + z1) + .16f, Surface::Metal);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8.0f;
            w.moves(Mv::Drip, facingTo(o + Vec3(1.42f * std::cos(a), 2.08f, 1.42f * std::sin(a)), Vec3(std::cos(a), 0, std::sin(a))), 1.85f);
        }
        static const char* const g[4] = { "sits in it up to the neck", "fills a bucket, empties a bucket", "will not come under the mushroom",
            "stands under the mushroom, screaming" };
        for (int i = 0; i < 4; ++i)
            w.person(w.free(17.4f + 1.9f * (float)i, i & 1 ? 47.4f : 53.0f, i & 1 ? kToBack : kToFront, .62f), 0, 0, i & 1 ? Act::Dance : Act::Stand,
                g[i], true);
    }
    {
        const float y = deck - .19f;
        w.s.box(w.h.form(k0 + 1, z0).of(K::Stone), k0 + .02f, k0 + 2.4f, .62f, y, z0 + .02f, z0 + .35f, kFoam);
        w.s.solid(k0, k0 + 2.4f, .62f, y, z0, z0 + .35f, Surface::Stone);
    }
    // Towels, loungers, parasols; a stand of steps; the wall at the end painted by a sign writer.
    for (int i = 0; i < 5; ++i) {
        const float u = 3.4f + 2.5f * (float)i, z = 60.0f + .5f * (float)(i % 2);
        lounger(w, w.free(u, z, kToFront, deck), kCloths[i % 6]);
        if (i != 2)
            w.person(w.free(u, z, kToFront, deck), 0, 1.35f, Act::Stand,
                i & 1 ? "shakes a towel over everyone" : "asks whose turn it is for the ices", true);
    }
    parasol(w, 4.7f, deck, 61.8f, 1.35f, kRed, kFoam);
    parasol(w, 9.8f, deck, 61.8f, 1.35f, kSkyBlue, kFoam);
    parasol(w, 44.6f, deck, 41.8f, 1.35f, kYellow, kFoam);
    for (int i = 0; i < 9; ++i) {
        const float u = 28.4f + 2.1f * (float)(i % 5) + .5f * (float)(i / 5), z = 47.6f + 3.2f * (float)(i / 5);
        towelOn(w, w.free(u, z, i % 3 ? kToFront : kToRight, deck), kCloths[i % 6], kFoam);
        if (i % 3 == 0)
            w.person(w.free(u, z, kToFront, deck + .012f), 0, 0, Act::Sit, i ? "peels, proudly" : "reads the same page since eleven", true);
    }
    for (int i = 0; i < 5; ++i) {
        const float z = 57.4f + 1.35f * (float)i, y = deck + .19f * (float)(i + 1);
        w.s.box(w.h.form(33, z).of(K::Stone), 26.6f, 47.6f, y - .19f, y, z, end - .3f, i & 1 ? tile : tile * 1.12f);
        w.s.solid(26.6f, 47.6f, deck, y, z, end - .3f, Surface::Stone);
        for (int k = 0; k < 7; ++k)
            if ((k * 3 + i * 4) % 5 < 2 && i) {
                static const char* const g[5] = { "eats a peach over the edge", "minds eleven towels", "knows who came with whom",
                    "is burning and will not hear of it", "shouts chin up at a grandchild" };
                w.person(w.free(28.0f + 2.9f * (float)k + .3f * (float)i, z + .75f, kToFront, y), 0, 0, Act::Sit, g[(k + i) % 5], true);
            }
    }
    sit(w, w.free(36.0f, 60.9f, kToFront, deck + .57f), 0, 0, "The third step: sun until five");
    {
        const Face k = w.free(c, end - .04f, kToFront, 0);
        NyPart& p = w.h.forms.at(k.o);
        crate(p.of(K::Brick), k, -c + .7f, c - .7f, 0, 4.4f, -.26f, 0, kBrickBuff, kNoFoot);
        w.s.solid(.7f, W - .7f, 0, 4.4f, end - .04f, end + .24f, Surface::Stone);
        Mesh& m = p.of(K::Plaster);
        panel(m, k, -22.8f, 22.8f, 2.35f, 4.2f, .006f, kSkyBlue);
        for (int i = 0; i < 38; ++i) {
            const float x = -22.8f + 1.2f * (float)i;
            const Arch a{ x + .6f, .58f, 2.36f, 2.38f, .30f };
            archSheet(m, k, a, .012f, i & 1 ? kAqua : kAquaLight, 8);
        }
        for (int i = 0; i < 6; ++i) {
            const float x = -19.5f + 7.6f * (float)i, y = 3.2f;
            const float s = i & 1 ? -1.0f : 1.0f;
            const Vec3 col = kCloths[(i * 2) % 6];
            auto fish = [&](float a, float b) { return k.at(x + s * a, y + b, .018f); };
            facing(m, k.n, fish(-.9f, 0), fish(-.2f, -.42f), fish(1.0f, 0), fish(-.2f, .42f), col);
            tri(m, k.n, fish(-.86f, 0), fish(-1.45f, .40f), fish(-1.45f, -.40f), col * 1.2f);
            ball(m, k.at(x + s * .55f, y + .10f, .02f), Vec3(.06f, .06f, .015f), kFoam, 4, 8);
        }
    }
    fence(w, .45f, 11.8f, .45f, end, 3.0f, Fence::Boards, kSkyBlue * .8f);
    fence(w, W - .45f, 11.8f, W - .45f, end, 3.0f, Fence::Boards, kSkyBlue * .8f);
    for (int i = 0; i < 4; ++i) {
        const Face k = w.free(i & 1 ? W - 1.6f : 1.6f, i < 2 ? 18.6f : 44.0f, kToFront, deck);
        NyPart& p = w.thing(k);
        rod(p.of(K::Brushed), k.o, k.at(0, 6.4f, 0), .07f, .05f, kSteel, 8);
        for (float s : { -.3f, .3f }) { ball(p.glow, k.at(s, 6.4f, 0), Vec3(.17f, .17f, .17f), kDay, 6, 10); }
        beam(p.of(K::Brushed), k.at(-.3f, 6.2f, 0), k.at(.3f, 6.2f, 0), .025f, kSteel);
        solidOn(w.s, k, -.08f, .08f, 0, 3, -.08f, .08f, Surface::Metal);
        w.s.out.lamps.push_back({ k.at(0, 5.9f, 0), kDay, 230, 22, 78, 40 });
    }
    stringLights(w, { 1.6f, 6.0f, 18.6f }, { W - 1.6f, 6.0f, 18.6f }, 1.1f, 34);
    w.label("Grove Street baths", c, 9);
}
}}    // namespace pm::kingsin
