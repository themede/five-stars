// NyShoreFood.cpp - Kaspar Franks, a palace for a sausage; The Half Shell, clams with the
// boardwalk at the door; and the arcade next to them, forty machines and a prize desk.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
void frank(Hand& h, float x, float y, float z, float k, const Vec3& bun) {    // lying along x, k metres to half its length
    h.orb(S::Plaster, x, y, z, k, .20f * k, .30f * k, bun, 7, 18);
    h.orb(S::Plaster, x, y + .16f * k, z, 1.10f * k, .15f * k, .15f * k, hue::rust * 1.5f, 7, 18);
    for (int i = 0; i < 12; ++i) {
        const float a = -1 + .1667f * (float)i, b = a + .1667f;
        h.bar(S::Plaster, Vec3(x + a * k, y + .31f * k, z + .07f * k * (i & 1 ? 1.0f : -1.0f)),
            Vec3(x + b * k, y + .31f * k, z + .07f * k * (i & 1 ? -1.0f : 1.0f)), .025f * k, hue::yellow);
    }
}
}
void palace(Sheets& s) {
    const Plot& p = kPalace;
    const float w = .5f * (p.x1 - p.x0), d = p.z1 - p.z0;
    Hand h(s, s.wide, Frame(Vec3(.5f * (p.x0 + p.x1), 0, p.z1), 0)), q(s, s.fine, h.f);
    Shell b;
    b.half = w;
    b.deep = d;
    b.high = 5.0f;
    b.skin = S::Plaster;
    b.out = hue::white;
    b.in = hue::cream;
    b.floor = hue::tile;
    b.ambient = .7f;
    b.muffle = .2f;
    b.name = "Kaspar Franks";
    // Open to both streets: long hatches to Surf Row to order at, doors in the ends, windows to the midway.
    b.front = { { 1.2f, 4.0f, 0, 2.9f }, { 6.0f, 16.0f, 1.08f, 3.0f }, { 20.0f, 30.0f, 1.08f, 3.0f }, { 32.0f, 34.8f, 0, 2.9f } };
    b.back = { { 2.0f, 11.0f, 1.0f, 3.0f }, { 16.0f, 20.0f, 0, 2.9f }, { 25.0f, 34.0f, 1.0f, 3.0f } };
    shell(h, b);
    for (int side = 0; side < 2; ++side) {
        Hand g = side ? h.in(0, 0, -d, PI) : h;
        g.box(S::Metal, 0, 3.75f, .12f, w, .55f, .08f, hue::green);
        g.box(S::Metal, 0, 4.42f, .16f, w + .1f, .06f, .14f, hue::yellow);
        g.box(S::Metal, 0, 3.12f, .16f, w + .1f, .06f, .14f, hue::yellow);
        g.neon("KASPAR FRANKS", 0, 3.35f, .22f, .8f, bulbOf(1));
        g.neon("SINCE THE TIDE CAME IN", 11.6f, 3.6f, .22f, .30f, bulbOf(0));
        g.neon("SALT AIR INCLUDED", -11.6f, 3.6f, .22f, .30f, bulbOf(0));
        g.string(Vec3(-w, 4.55f, .3f), Vec3(w, 4.55f, .3f), .36f, 0);
        g.string(Vec3(w, 3.0f, .3f), Vec3(-w, 3.0f, .3f), .36f, 1);
        g.awning(-w, w, 3.05f, 2.55f, .3f, 1.5f, hue::green, hue::yellow);
        for (float x : { -12.0f, -4.0f, 4.0f, 12.0f }) g.lamp(x, 2.9f, .9f, hue::warm, 260, 10);
        for (float x = -w + .3f; x < w; x += .6f)
            g.box(S::Stone, x, .5f, .03f, .28f, .48f, .02f, ((int)((x + w) / .6f)) & 1 ? hue::green : hue::tile);
    }
    for (float x : { -9.0f, 9.0f }) {    // on the roof: a frank seven metres long, on a plate of bulbs, seen from the train
        h.box(S::Ironwork, x, 5.9f, -8, .15f, .9f, .15f, hue::iron);
        frank(h, x, 7.4f, -8, 3.6f, hue::plank * 1.7f);
        for (int i = 0; i < 26; ++i) {
            const float a = TWO_PI * (float)i / 26;
            h.bulb(x + 4.5f * std::cos(a), 7.6f + 1.9f * std::sin(a), -7.0f, i, i & 1 ? 0 : 1);
        }
        for (int i = 0; i < 13; ++i) {
            const float a = TWO_PI * (float)i / 13, c = TWO_PI * (float)(i + 1) / 13;
            h.bar(S::Metal, Vec3(x + 4.5f * std::cos(a), 7.6f + 1.9f * std::sin(a), -7.1f),
                Vec3(x + 4.5f * std::cos(c), 7.6f + 1.9f * std::sin(c), -7.1f), .05f, hue::iron);
        }
        h.bar(S::Ironwork, Vec3(x - 4.4f, 7.6f, -7.1f), Vec3(x, 5.1f, -7.1f), .05f, hue::iron);
        h.bar(S::Ironwork, Vec3(x + 4.4f, 7.6f, -7.1f), Vec3(x, 5.1f, -7.1f), .05f, hue::iron);
    }
    h.board("EAT ONE STANDING UP", 0, 5.75f, .1f, 5.0f, .5f, hue::red, bulbOf(4), 0);
    // Within: the island where it all happens, griddles, taps, a wall of tiles, tables on one leg.
    for (float x : { -7.0f, 7.0f }) {
        q.counter(x, -2.0f, 5.4f, .4f, hue::green, hue::steel);
        q.wall(S::Brushed, x, .46f, -6.2f, 5.0f, .46f, .45f, hue::steel, Surface::Metal);
        q.box(S::Ironwork, x, .95f, -6.2f, 3.0f, .03f, .42f, hue::iron);
        for (int i = 0; i < 36; ++i)
            q.orb(S::Plaster, x - 2.7f + .155f * (float)i, 1.0f, -6.35f + .3f * (float)(i % 2), .022f, .022f, .11f,
                hue::rust * (1.3f + .1f * (float)(i % 3)), 4, 6);
        q.box(S::Brushed, x, 2.75f, -6.3f, 3.4f, .35f, .6f, hue::steel);
        q.box(S::Brushed, x, 3.8f, -6.4f, .4f, .75f, .35f, hue::steel);
        for (int i = 0; i < 5; ++i) {
            const float X = x + 3.5f + .28f * (float)i;
            q.turned(S::Metal, X, .92f, -6.2f, { { .09f, 0 }, { .10f, .4f }, { 0, .42f } }, paintOf(i), 8);
        }
        for (int i = 0; i < 3; ++i) {
            const float X = x - 3.4f + 3.4f * (float)i;
            q.box(S::SignBoard, X, 3.75f, -2.0f, 1.5f, .45f, .03f, hue::red * .8f);
            static const char* const menu[3] = { "FRANK 4", "KRINKLES 3", "ROOT FIZZ 2" };
            q.words(menu[i], X, 3.66f, -1.96f, .22f, hue::cream);
            for (float e : { -1.0f, 1.0f }) q.bar(S::Ironwork, Vec3(X + e, 4.2f, -2.0f), Vec3(X + e, 4.55f, -2.0f), .01f, hue::iron);
        }
        for (float X : { x - 3.0f, x + 3.0f }) q.lamp(X, 4.2f, -4.0f, hue::warm, 190, 9, true);
        q.place(NyUse::Shop, x, 0, -1.0f, 1.8f, PI, "Kaspar Franks", 1);
        for (float e : { -5.6f, 5.6f }) q.wall(S::Brushed, x + e, .5f, -4.2f, .06f, .5f, 1.7f, hue::steel, Surface::Metal);
    }
    for (int i = 0; i < 9; ++i) {
        const float x = -14.0f + 3.5f * (float)i;
        q.turned(S::Metal, x, 0, -11.0f,
            { { .30f, 0 }, { .30f, .03f }, { .05f, .07f }, { .05f, 1.03f }, { .42f, 1.05f }, { .43f, 1.09f }, { 0, 1.09f } },
            i & 1 ? hue::red : hue::yellow, 12);
        q.solid(x, .55f, -11.0f, .3f, .55f, .3f, Surface::Metal);
        q.turned(
            S::Moulded, x + .1f, 1.09f, -11.1f, { { .03f, 0 }, { .035f, .12f }, { .01f, .17f }, { 0, .18f } }, i % 3 ? hue::red : hue::yellow, 7);
    }
    q.counter(-9.0f, -14.4f, 6.0f, .25f, hue::yellow, hue::steel);
    q.counter(9.0f, -14.4f, 6.0f, .25f, hue::yellow, hue::steel);
    for (float x : { -15.6f, 15.6f }) {
        q.turned(S::Metal, x, 0, -9.0f, { { .45f, 0 }, { .45f, 1.0f }, { .3f, 1.1f }, { 0, 1.1f } }, hue::green, 10);
        q.solid(x, .55f, -9.0f, .38f, .55f, .38f, Surface::Metal);
    }
    // The wall of the yearly contest: who ate how many, in which year.
    Hand c = q.in(0, 0, -d + .27f);
    c.box(S::Wood, 13.0f, 3.62f, 0, 4.2f, .5f, .03f, hue::navy);
    c.words("THE JULY RECORD - 61 - MRS O. PLUNKETT", 13.0f, 3.52f, .04f, .17f, hue::yellow);
    for (int i = 0; i < 5; ++i) {
        const float x = -13.5f + 6.4f * (float)i;
        Hand t(s, s.fine, h.f.to(x, 0, -d - 1.9f));
        if (std::fabs(x) > 3) t.table(0, 0, hue::steel, i & 1, i & 1 ? hue::green : hue::red);
    }
}

// The Half Shell stands on posts level with the boardwalk: a bar round a horseshoe, half
// its tables out over the sand's side behind glass.
void clamBar(Sheets& s) {
    const Plot& p = kClams;
    const float y = kWalkY, w = .5f * (p.x1 - p.x0), d = p.z1 - p.z0;
    Hand h(s, s.mid, Frame(Vec3(.5f * (p.x0 + p.x1), y, p.z0), PI)), q(s, s.fine, h.f);
    // Deck from the walk's edge back, and its skirt.
    h.wall(S::Planks, 0, -.5f * y, -.5f * d + 2.0f, w, .5f * y, .5f * d + 2.0f, hue::timber);
    h.floor(S::Planks, -w, -d, w, 4.0f, .012f, hue::plank * 1.1f);
    const float hi = 3.1f;
    for (int i = 0; i <= 6; ++i)
        for (float z : { -.2f, -d + .2f }) {
            const float x = lerpf(-w + .2f, w - .2f, (float)i / 6);
            h.box(S::SignBoard, x, .5f * hi, z, .10f, .5f * hi, .10f, hue::white);
            h.solid(x, .5f * hi, z, .1f, .5f * hi, .1f);
        }
    for (float e : { -1.0f, 1.0f }) {
        h.wall(S::Wood, e * (w - .1f), .45f, -.5f * d, .07f, .45f, .5f * d - .3f, hue::sky);
        for (int i = 1; i < 4; ++i) h.box(S::SignBoard, e * (w - .1f), .5f * hi, -d * (float)i / 4, .085f, .5f * hi, .085f, hue::white);
    }
    h.wall(S::Wood, 0, .5f * hi, -d + .1f, w - .3f, .5f * hi, .07f, hue::sky);
    for (int i = 0; i < 12; ++i)
        h.box(S::SignBoard, lerpf(-w + 1.4f, w - 1.4f, (float)i / 11), .5f * hi, -d + .18f, .5f, .5f * hi - .1f, .01f, i & 1 ? hue::white : hue::sky);
    h.hip(S::Metal, 0, hi, -.5f * d, w, .5f * d, 2.3f, .8f, hue::blue * 1.2f);
    h.ceiling(S::SignBoard, -w, -d, w, 0, hi - .02f, hue::white * .8f);
    // A scallop shell twice a man's height stands on the eaves.
    for (int side = 0; side < 2; ++side) {
        Hand g = h.in(0, hi + .6f, side ? -d - .1f : .55f, side ? PI : 0);
        for (int i = 0; i < 13; ++i) {
            const float a = -1.25f + .208f * (float)i;
            for (int k = 0; k < 5; ++k) {
                const float r0 = .55f + .5f * (float)k, r1 = r0 + .5f;
                g.bar(S::Plaster, Vec3(std::sin(a) * r0, std::cos(a) * r0, .25f + .037f * (float)(i & 1) - .03f * r0 * r0),
                    Vec3(std::sin(a) * r1, std::cos(a) * r1, .25f + .037f * (float)(i & 1) - .03f * r1 * r1), .13f + .05f * (float)k,
                    i & 1 ? hue::pink : hue::cream);
            }
            g.bulb(std::sin(a) * 3.3f, std::cos(a) * 3.3f, .2f, i, 4);
        }
        for (float x : { -.6f, .6f }) g.box(S::Plaster, x, .35f, .2f, .35f, .28f, .20f, hue::pink);
        g.board("THE HALF SHELL", 0, -.05f, .35f, 3.6f, .42f, hue::blue * .8f, bulbOf(4), 2);
    }
    // The bar: a horseshoe with ice on it, and what lies on the ice.
    q.counter(0, -5.0f, 6.0f, .35f, hue::blue, hue::tile);
    for (float e : { -1.0f, 1.0f }) {
        q.box(S::Wood, e * 5.7f, .5f, -8.2f, .35f, .5f, 2.8f, hue::blue);
        q.box(S::Wood, e * 5.7f, 1.03f, -8.2f, .43f, .035f, 2.85f, hue::tile);
        q.solid(e * 5.7f, .53f, -8.2f, .4f, .53f, 2.85f);
    }
    uint32_t rng = 0xC1A3u;
    q.box(S::Metal, 0, 1.09f, -5.0f, 3.6f, .03f, .28f, hue::white * 1.3f);
    for (int i = 0; i < 70; ++i) {
        const float x = pick(rng, -3.5f, 3.5f), z = pick(rng, -5.24f, -4.76f);
        if (i % 9 == 0) q.orb(S::Moulded, x, 1.15f, z, .04f, .035f, .05f, hue::yellow * 1.2f, 4, 6);
        else if (i % 13 == 0) {
            q.orb(S::Moulded, x, 1.16f, z, .06f, .04f, .11f, hue::red * 1.3f, 4, 7);
            for (float e : { -1.0f, 1.0f }) q.orb(S::Moulded, x + e * .07f, 1.15f, z + .13f, .035f, .025f, .06f, hue::red * 1.3f, 3, 6);
        } else {
            q.orb(S::Plaster, x, 1.13f, z, .05f, .018f, .04f, i & 1 ? hue::stone : hue::steel, 3, 7);
        }
    }
    for (int i = 0; i < 9; ++i) q.stool(-4.8f + 1.2f * (float)i, -4.1f, hue::red);
    q.wall(S::Wood, 0, .5f, -d + 1.0f, 4.6f, .5f, .4f, hue::sky);
    for (int i = 0; i < 4; ++i)
        q.turned(S::Metal, -3.0f + 2.0f * (float)i, 1.0f, -d + 1.0f, { { .34f, 0 }, { .36f, .5f }, { .30f, .52f }, { .05f, .6f }, { 0, .64f } },
            hue::steel, 14);
    q.box(S::Wood, 0, 2.35f, -5.0f, 4.0f, .30f, .04f, hue::navy);
    q.words("CLAMS - CHOWDER - CORN - NO CREDIT", 0, 2.28f, -4.95f, .19f, hue::cream);
    q.place(NyUse::Shop, 0, 0, -3.6f, 2.2f, PI, "The Half Shell", 1);
    for (float x : { -12.0f, -9.0f, 9.0f, 12.0f })
        for (float z : { -3.0f, -8.0f, -13.0f }) q.table(x, z, hue::white, false, z > -5 ? hue::red : hue::blue);
    for (float x : { -9.0f, 0.0f, 9.0f })
        for (float z : { -3.5f, -11.0f }) {
            q.bar(S::Ironwork, Vec3(x, hi, z), Vec3(x, 2.75f, z), .012f, hue::iron);
            q.globe(x, 2.6f, z, .15f, hue::warm, 130, 9, true);
        }
    for (float x : { -13.0f, 13.0f }) q.bin(x, 2.6f, hue::blue);
    NyRoom r;
    const Vec3 lo = h.f.p(-w, 0, -d), up = h.f.p(w, hi, 0);
    r.lo = minV(lo, up);
    r.hi = maxV(lo, up);
    r.ambient = .75f;
    r.muffle = .12f;
    strncpy_s(r.name, "The Half Shell", sizeof(r.name) - 1);
    s.out.rooms.push_back(r);
}
void kiosks(Sheets& s) {
    // On the boardwalk by the gate: two carts with wheels taller than the children, a paper stand, weighing machines.
    for (int k = 0; k < 4; ++k) {
        const float x = k < 2 ? 2930.0f + 32 * (float)k : k == 2 ? 2862.0f : 3080.0f;
        Hand q(s, s.fine, Frame(Vec3(x, kWalkY, -803.4f), PI));
        const Vec3 c = paintOf(k * 3 + 1);
        q.wall(S::Wood, 0, .75f, 0, 1.0f, .32f, .5f, c);
        q.box(S::Brushed, 0, 1.09f, 0, 1.05f, .025f, .55f, hue::steel);
        for (float e : { -1.0f, 1.0f }) {
            for (int i = 0; i < 14; ++i) {
                const float a = TWO_PI * (float)i / 14, b = TWO_PI * (float)(i + 1) / 14;
                q.bar(S::Metal, Vec3(.45f + .45f * std::sin(a), .47f + .45f * std::cos(a), e * .58f),
                    Vec3(.45f + .45f * std::sin(b), .47f + .45f * std::cos(b), e * .58f), .022f, hue::red);
                if (i % 2)
                    q.bar(
                        S::GoldLeaf, Vec3(.45f, .47f, e * .58f), Vec3(.45f + .45f * std::sin(a), .47f + .45f * std::cos(a), e * .58f), .010f, hue::gold);
            }
            q.bar(S::Wood, Vec3(-.8f, 0, e * .45f), Vec3(-.8f, .5f, e * .45f), .025f, c);
            q.bar(S::SignBoard, Vec3(-.9f, 1.1f, e * .48f), Vec3(-.9f, 2.2f, e * .48f), .02f, hue::white);
            q.bar(S::SignBoard, Vec3(.9f, 1.1f, e * .48f), Vec3(.9f, 2.2f, e * .48f), .02f, hue::white);
        }
        for (int i = 0; i < 5; ++i)
            q.cloth(S::Plaster, Vec3(-1.25f + .5f * (float)i, 2.2f, .75f), Vec3(-.75f + .5f * (float)i, 2.2f, .75f),
                Vec3(-.75f + .5f * (float)i, 2.5f, 0), Vec3(-1.25f + .5f * (float)i, 2.5f, 0), i & 1 ? hue::white : c),
                q.cloth(S::Plaster, Vec3(-1.25f + .5f * (float)i, 2.2f, -.75f), Vec3(-.75f + .5f * (float)i, 2.2f, -.75f),
                    Vec3(-.75f + .5f * (float)i, 2.5f, 0), Vec3(-1.25f + .5f * (float)i, 2.5f, 0), i & 1 ? hue::white : c);
        static const char* const sells[4] = { "ICES", "CORN", "PAPERS", "FUDGE" };
        q.words(sells[k], 0, .66f, .52f, .24f, hue::white);
        q.globe(0, 2.05f, 0, .09f, hue::warm, 90, 7);
        q.place(NyUse::Shop, 0, 0, 1.3f, 1.2f, PI, sells[k], k == 2 ? 10 : 0);
    }
    for (float x : { 2874.0f, 3012.0f }) {
        Hand q(s, s.fine, Frame(Vec3(x, kWalkY, -801.2f), PI));
        q.wall(S::Metal, 0, .15f, 0, .3f, .15f, .35f, hue::red, Surface::Metal);
        q.box(S::Metal, 0, 1.0f, -.2f, .16f, .7f, .10f, hue::red);
        q.pole(S::Metal, Vec3(0, 1.85f, -.24f), Vec3(0, 1.85f, -.08f), .28f, hue::cream, 16);
        q.bar(S::Metal, Vec3(0, 1.85f, -.07f), Vec3(.13f, 2.0f, -.07f), .012f, hue::red);
        q.place(NyUse::Look, 0, 0, .9f, .9f, PI, "Your weight and your fate, one coin");
    }
}

// ---- the arcade: a hall through from the park to Surf Row ------------------------------
void arcade(Sheets& s) {
    const Plot& p = kArcade;
    const float w = .5f * (p.x1 - p.x0), d = p.z1 - p.z0;
    Hand h(s, s.wide, Frame(Vec3(.5f * (p.x0 + p.x1), 0, p.z0), PI)), q(s, s.fine, h.f);
    Shell b;
    b.half = w;
    b.deep = d;
    b.high = 6.0f;
    b.thick = .3f;
    b.skin = S::Plaster;
    b.out = hue::plum * 1.6f;
    b.in = hue::navy * 1.4f;
    b.floor = hue::plum * .9f;
    b.ambient = .22f;
    b.muffle = .35f;
    b.name = "Pennyland";
    for (float x : { 9.0f, 34.0f, 59.0f }) {
        b.front.push_back({ x, x + 10.0f, 0, 3.6f });
        b.back.push_back({ x, x + 10.0f, 0, 3.6f });
    }
    shell(h, b);
    for (int side = 0; side < 2; ++side) {
        Hand g = side ? h.in(0, 0, -d, PI) : h;
        for (int i = 0; i < 26; ++i) {
            const float x = lerpf(-w, w, ((float)i + .5f) / 26), y = 6.5f + 1.7f * std::fabs(std::sin(((float)i + .5f) / 26 * PI * 3));
            g.box(S::Metal, x, .5f * (y + 4.3f), .1f, 1.45f, .5f * (y - 4.3f), .08f, paintOf(i));
            g.string(Vec3(x - 1.4f, y, .2f), Vec3(x + 1.4f, y, .2f), .55f, i % 6, i);
            g.string(Vec3(x - 1.45f, 4.4f, .22f), Vec3(x - 1.45f, y, .22f), .45f, 0, i);
        }
        g.board("PENNYLAND", 0, 6.0f, .28f, 6.5f, 1.0f, hue::black * 2, bulbOf(5), 0);
        for (float x : { -25.0f, 25.0f })
            g.board(x < 0 ? "60 MACHINES" : "PRIZES", x, 5.4f, .28f, 4.6f, .7f, hue::black * 2, bulbOf(x < 0 ? 2 : 3), 2);
        for (float x : { -25.0f, 0.0f, 25.0f }) {
            g.lamp(x, 4.2f, 2.0f, x == 0 ? hue::warm : hue::rose, 420, 15);
            for (float e : { -5.0f, 5.0f }) g.string(Vec3(x + e, .3f, .1f), Vec3(x + e, 3.6f, .1f), .33f, 4);
            g.string(Vec3(x - 5, 3.65f, .1f), Vec3(x + 5, 3.65f, .1f), .33f, 4);
        }
        for (float x : { -34.0f, -12.5f, 12.5f, 34.0f })
            for (int k = 0; k < 3; ++k) g.orb(S::Plaster, x, 1.0f + 1.05f * (float)k, .08f, .48f, .48f, .06f, paintOf(k * 2 + (int)x + 40), 6, 14);
    }
    // Columns with mirrors, and between them the machines in islands, backs together.
    for (float x : { -26.0f, -13.0f, 0.0f, 13.0f, 26.0f })
        for (float z : { -12.0f, -25.0f }) {
            q.wall(S::Plaster, x, 2.8f, z, .35f, 2.8f, .35f, hue::gold * .7f, Surface::Stone);
            for (int k = 0; k < 4; ++k) {
                Hand m = q.in(x, 0, z, HALF_PI * (float)k);
                block(m.glow(), m.f.p(0, 4.2f, .37f), m.f.r * .05f, kUp * 1.0f, m.f.f * .01f, bulbOf(k + (int)x + 30));
            }
        }
    uint32_t rng = 0xA6CADEu;
    Hand r(s, s.tiny, h.f);
    auto cabinet = [&](Hand m, int k) {    // looks at whoever plays it
        const Vec3 c = paintOf(k * 3 + dice(rng, 3)), scr = bulbOf(k + dice(rng, 6)) * .55f;
        switch (k % 5) {
        case 0:
        case 1:    // a box with a screen, sloped panel, two sticks and buttons
            m.box(S::Wood, 0, .45f, -.1f, .33f, .45f, .35f, c);
            m.box(S::Wood, 0, 1.35f, -.28f, .33f, .48f, .17f, c);
            for (float e : { -.35f, .35f }) m.box(S::Wood, e, .95f, -.08f, .02f, .95f, .38f, c * .6f);
            block(m.glow(), m.f.p(0, 1.32f, -.085f), m.f.r * .27f, m.f.d(0, .22f, -.05f), m.f.d(0, .003f, .012f), scr);
            for (int i = 0; i < 7; ++i)
                block(m.glow(),
                    m.f.p(-.2f + .067f * (float)((i * 3) % 7), 1.18f + .05f * (float)((i * 5) % 6), -.045f - .011f * (float)((i * 5) % 6)),
                    m.f.r * .022f, kUp * .018f, m.f.f * .004f, bulbOf(i + k));
            m.box(S::Metal, 0, .94f, .16f, .33f, .02f, .15f, hue::black * 2);
            for (float x : { -.18f, .10f }) {
                m.bar(S::Brushed, Vec3(x, .95f, .18f), Vec3(x, 1.04f, .18f), .008f, hue::steel);
                m.orb(S::Moulded, x, 1.06f, .18f, .022f, .022f, .022f, hue::red, 3, 6);
                m.orb(S::Moulded, x + .10f, .965f, .19f, .018f, .01f, .018f, hue::yellow, 3, 6);
            }
            block(m.glow(), m.f.p(0, 1.74f, -.08f), m.f.r * .30f, kUp * .08f, m.f.f * .02f, bulbOf(k + 1) * .8f);
            m.solid(0, .9f, -.12f, .36f, .9f, .36f);
            break;
        case 2:    // pinball: a tilted table and a backglass
            for (float e : { -.27f, .27f })
                for (float z : { -.65f, .55f }) m.bar(S::Brushed, Vec3(e, 0, z), Vec3(e, .75f, z), .02f, hue::steel);
            block(m.of(S::Wood), m.f.p(0, .84f, -.05f), m.f.r * .30f, m.f.d(0, .11f, -.01f), m.f.d(0, -.05f, .66f), c);
            block(m.glow(), m.f.p(0, .955f, -.06f), m.f.r * .26f, m.f.d(0, .003f, 0), m.f.d(0, -.05f, .60f), scr * .7f);
            for (int i = 0; i < 9; ++i)
                m.orb(S::Plaster, -.17f + .085f * (float)(i % 5), .985f + .008f * (float)(i / 3), -.45f + .19f * (float)(i % 4), .025f, .02f, .025f,
                    paintOf(i), 3, 7);
            m.box(S::Wood, 0, 1.45f, -.68f, .33f, .36f, .09f, c * .7f);
            block(m.glow(), m.f.p(0, 1.45f, -.585f), m.f.r * .28f, kUp * .30f, m.f.f * .008f, bulbOf(k + 2) * .6f);
            m.solid(0, .85f, -.1f, .3f, .85f, .68f);
            break;
        case 3:    // a claw over a heap of bears
            m.box(S::Metal, 0, .40f, 0, .45f, .40f, .45f, c);
            for (float e : { -.43f, .43f })
                for (float z : { -.43f, .43f }) m.bar(S::Brushed, Vec3(e, .8f, z), Vec3(e, 1.85f, z), .02f, hue::steel);
            m.box(S::Metal, 0, 1.95f, 0, .46f, .10f, .46f, c);
            for (int i = 0; i < 9; ++i)
                m.orb(S::Plaster, -.25f + .25f * (float)(i % 3), .92f + .03f * (float)(i % 2), -.25f + .25f * (float)(i / 3), .13f, .12f, .13f,
                    paintOf(i * 7 + k), 4, 7);
            m.bar(S::Brushed, Vec3(.1f, 1.85f, .05f), Vec3(.1f, 1.42f, .05f), .01f, hue::steel);
            for (int i = 0; i < 3; ++i) {
                const float a = 2.09f * (float)i;
                m.bar(S::Brushed, Vec3(.1f, 1.42f, .05f), Vec3(.1f + .09f * std::sin(a), 1.30f, .05f + .09f * std::cos(a)), .008f, hue::steel);
            }
            block(m.glow(), m.f.p(0, 1.95f, .465f), m.f.r * .38f, kUp * .07f, m.f.f * .006f, bulbOf(k));
            m.solid(0, 1.0f, 0, .45f, 1.0f, .45f);
            break;
        default:    // coin pusher: a round table of light
            m.turned(S::Metal, 0, 0, 0, { { .70f, 0 }, { .70f, .72f }, { .76f, .78f }, { .62f, .82f }, { 0, .82f } }, c, 12);
            m.turned(S::Metal, 0, 1.75f, 0, { { .55f, 0 }, { .72f, .12f }, { .70f, .3f }, { 0, .34f } }, c, 12);
            m.pole(S::GoldLeaf, Vec3(0, .8f, 0), Vec3(0, 1.75f, 0), .16f, hue::gold, 10);
            for (int i = 0; i < 40; ++i) {
                const float a = 2.4f * (float)i, r = .20f + .065f * std::sqrt((float)i);
                m.turned(S::GoldLeaf, r * std::sin(a), .825f, r * std::cos(a), { { .024f, 0 }, { .024f, .006f }, { 0, .006f } }, hue::gold * 1.1f, 6);
            }
            for (int i = 0; i < 10; ++i) {
                const float a = .628f * (float)i;
                block(m.glow(), m.f.p(.68f * std::sin(a), 1.92f, .68f * std::cos(a)), m.f.r * .05f, kUp * .05f, m.f.f * .05f, bulbOf(i));
            }
            m.solid(0, .9f, 0, .6f, .9f, .6f);
            break;
        }
    };
    for (int col = 0; col < 6; ++col)
        for (int row = 0; row < 3; ++row) {
            const float x = -32.0f + 12.8f * (float)col, z = -7.0f - 11.5f * (float)row;
            if (col == 5 && row == 2) continue;    // the desk is there
            for (int e = 0; e < 2; ++e)
                for (int i = 0; i < 4; ++i) {
                    const int k = (col * 2 + row + (i > 1 ? 1 : 0)) % 5;
                    if ((k == 4 || k == 3) && i & 1) continue;
                    cabinet(r.in(x - 1.35f + .9f * (float)i + (k >= 3 ? .45f : 0), 0,
                                z + (e ? -.55f : .55f) * (k == 2      ? 1.7f
                                                             : k == 4 ? 1.6f
                                                                      : 1.1f),
                                e ? PI : 0),
                        k);
                }
            q.lamp(x, 4.4f, z, bulbOf(col + row) * .6f + Vec3(.4f, .4f, .4f), 90, 9, true);
        }
    // Skee alleys along the west wall, a change booth in the middle, the desk with what the tickets buy.
    for (int i = 0; i < 8; ++i) {
        Hand m = q.in(w - .5f, 0, -13.0f - 1.15f * (float)i, -HALF_PI);
        m.box(S::SignBoard, 0, .30f, 1.6f, .45f, .30f, 1.6f, i & 1 ? hue::red : hue::blue);
        block(m.of(S::Planks), m.f.p(0, .72f, .15f), m.f.r * .44f, m.f.d(0, .05f, .02f), m.f.d(0, -.18f, .35f), hue::plank * 1.4f);
        m.box(S::Wood, 0, 1.0f, -.25f, .43f, 1.0f, .10f, hue::cream);
        for (int k = 0; k < 4; ++k)
            m.pole(S::Metal, Vec3(0, .95f + .22f * (float)k, -.14f), Vec3(0, .95f + .22f * (float)k, -.06f), .13f - .018f * (float)k,
                hue::black * 1.5f, 10);
        block(m.glow(), m.f.p(0, 1.88f, -.13f), m.f.r * .3f, kUp * .09f, m.f.f * .01f, bulbOf(i));
        m.solid(0, .9f, 1.0f, .5f, .9f, 1.6f);
    }
    q.wall(S::Wood, 0, .55f, -18.5f, 1.4f, .55f, 1.0f, hue::gold * .7f);
    for (float e : { -1.3f, 1.3f })
        for (float z : { -19.4f, -17.6f }) q.bar(S::GoldLeaf, Vec3(e, 1.1f, z), Vec3(e, 2.6f, z), .03f, hue::gold);
    q.hip(S::Metal, 0, 2.6f, -18.5f, 1.4f, 1.0f, .5f, .2f, hue::red);
    for (float z : { 1.0f, -1.0f }) {
        Hand m = q.in(0, 0, -18.5f + z * 1.02f, z > 0 ? 0 : PI);
        m.neon("CHANGE", 0, 2.2f, .02f, .32f, bulbOf(0));
    }
    q.solid(0, 1.8f, -18.5f, 1.3f, .7f, .9f);
    Hand k = q.in(-w + 2.6f, 0, -29.0f, HALF_PI);
    k.counter(0, 1.2f, 4.0f, .3f, hue::red, hue::pane * 4);
    k.box(S::Wood, 0, 1.7f, -1.9f, 4.2f, 1.7f, .10f, hue::plum);
    k.neon("PRIZES", 0, 3.6f, -1.75f, .55f, bulbOf(1));
    for (int row = 0; row < 3; ++row) {
        k.box(S::SignBoard, 0, .85f + .8f * (float)row, -1.6f, 4.0f, .025f, .22f, hue::white);
        for (int i = 0; i < 13; ++i) {
            const float x = -3.7f + .615f * (float)i, y = .88f + .8f * (float)row;
            const Vec3 c = paintOf(dice(rng, 10));
            switch (dice(rng, 4)) {
            case 0:
                k.orb(S::Plaster, x, y + .17f, -1.6f, .16f, .17f, .16f, c, 5, 8);
                k.orb(S::Plaster, x, y + .42f, -1.57f, .11f, .11f, .11f, c, 5, 8);
                break;
            case 1: k.box(S::Plaster, x, y + .18f, -1.6f, .20f, .18f, .11f, c); break;
            case 2: k.turned(S::Metal, x, y, -1.6f, { { .07f, 0 }, { .15f, .25f }, { .13f, .4f }, { 0, .41f } }, c, 9); break;
            default:
                k.box(S::Ironwork, x, y + .11f, -1.6f, .19f, .10f, .10f, hue::iron);
                k.pole(S::Brushed, Vec3(x - .08f, y + .11f, -1.5f), Vec3(x - .08f, y + .11f, -1.48f), .07f, hue::steel, 9);
                break;
            }
        }
    }
    k.lamp(0, 3.4f, .4f, hue::warm, 170, 8, true);
    k.place(NyUse::Look, 0, 0, 2.4f, 1.6f, PI, "4000 tickets: a radio. 40: a comb");
}
void foodMoves(Moves& m) {
    // Smoke off two griddles as seen from the street; the cone on Polar Pete's turns; a chef waves from the palace roof.
    NyPart chef;
    {
        SimpleMeshData& b = chef.of(S::Plaster);
        lathe(b, Vec3(), { { .55f, 0 }, { .75f, .9f }, { .62f, 1.7f }, { .2f, 1.95f }, { 0, 1.96f } }, hue::white, 14);
        ball(b, Vec3(0, 2.4f, 0), Vec3(.48f, .52f, .46f), hue::skin * 1.1f, 8, 12);
        lathe(b, Vec3(0, 2.75f, 0), { { .42f, 0 }, { .42f, .35f }, { .66f, .6f }, { .5f, .95f }, { 0, 1.0f } }, hue::white, 14);
        for (float x : { -.17f, .17f }) {
            ball(b, Vec3(x, 2.5f, .42f), Vec3(.06f, .09f, .05f), hue::black, 4, 7);
            ball(b, Vec3(x * 1.1f, 2.22f, .47f), Vec3(.20f, .07f, .06f), hue::timber, 4, 8);
        }
        ball(b, Vec3(0, 2.38f, .50f), Vec3(.09f, .09f, .09f), hue::skin * 1.2f, 4, 7);
        beam(b, Vec3(-.6f, 1.6f, 0), Vec3(-1.2f, 1.0f, .3f), .15f, hue::white);
        for (float y : { .7f, 1.0f, 1.3f }) ball(b, Vec3(0, y, .72f), Vec3(.05f, .05f, .03f), hue::red, 3, 6);
    }
    const int cook = m.add(std::move(chef), 260);
    NyPart arm;
    {
        SimpleMeshData& b = arm.of(S::Plaster);
        beam(b, Vec3(), Vec3(.75f, .55f, .1f), .15f, hue::white);
        ball(b, Vec3(.85f, .65f, .1f), Vec3(.17f, .17f, .15f), hue::skin * 1.1f, 5, 8);
        beam(b, Vec3(.85f, .65f, .1f), Vec3(1.15f, 1.75f, .1f), .035f, hue::steel);
        ball(b, Vec3(1.22f, 2.0f, .1f), Vec3(.42f, .11f, .11f), hue::rust * 1.5f, 5, 10);
    }
    const int wave = m.add(std::move(arm), 260);
    m.piece(kPalace.mid(), 300, [=](const Now& n) {
        for (int side = 0; side < 2; ++side) {
            const Vec3 at(kPalace.mid().x, 6.3f, side ? kPalace.z0 + 2.4f : kPalace.z1 - 2.6f);
            const float yaw = side ? PI : 0.0f;
            n.put(cook, turned(at, yaw + .15f * n.wave(5)));
            n.put(wave, rolled(at + Vec3(side ? -.55f : .55f, 1.6f, 0), yaw + .15f * n.wave(5), .35f * n.wave(1.8)));
        }
    });
}
}    // namespace nyshore
}    // namespace pm
