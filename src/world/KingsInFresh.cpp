// KingsInFresh.cpp - Breakwater Fish, all ice and gutters and shouting, and the
// Dogwood Pharmacy, mahogany and marble, with a soda fountain that never closed.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kIce(.72f, .78f, .80f), kSilver(.44f, .50f, .54f), kZincWall(.42f, .45f, .47f);

// A fish lying on its side: a body, a tail, fins, an eye. `way` is where the head points.
void fish(Mesh& m, const Vec3& c, const Vec3& way, const Vec3& up, float len, const Vec3& back, const Vec3& belly) {
    const Vec3 s = normalize(cross(up, way));
    static const float prof[7][2] = { { -.50f, .05f }, { -.36f, .06f }, { -.12f, .15f }, { .12f, .17f }, { .32f, .13f }, { .44f, .07f },
        { .50f, .01f } };
    for (int i = 0; i < 6; ++i)
        for (int k = 0; k < 4; ++k) {
            auto at = [&](int a, int b) {
                const float g = PI * (float)b / 4.0f, r = prof[a][1] * len;
                return c + way * (prof[a][0] * len) + s * (r * std::cos(g)) + up * (.42f * r * std::sin(g));
            };
            const Vec3 p = at(i, k), q = at(i + 1, k), t = at(i + 1, k + 1), u = at(i, k + 1);
            facing(m, up * .4f + (p + u - at(i, 2) * 2.0f) * (1.0f / len), p, q, t, u, k < 2 ? back : belly);
        }
    const Vec3 t = c - way * (.48f * len) + up * (.02f * len);
    tri(m, up, t, t - way * (.17f * len) + s * (.14f * len), t - way * (.09f * len), back * .9f);
    tri(m, up, t, t - way * (.17f * len) - s * (.14f * len), t - way * (.09f * len), back * .9f);
    tri(m, up, c + s * (.15f * len) + up * (.02f * len), c + s * (.25f * len) - way * (.10f * len) + up * (.01f * len),
        c + s * (.14f * len) - way * (.16f * len) + up * (.02f * len), back * .8f);
    ball(m, c + way * (.37f * len) + up * (.055f * len) + s * (.03f * len), Vec3(.018f * len, .012f * len, .018f * len), kBlack, 2, 5);
}
void lobster(Mesh& m, const Vec3& c, const Vec3& way, const Vec3& col) {
    const Vec3 s = normalize(cross(kUp, way));
    for (int i = 0; i < 5; ++i)
        block(m, c - way * (.035f * (float)i) + kUp * .022f, s * (.032f - .003f * (float)i), kUp * .018f, way * .015f, col * (i & 1 ? .85f : 1.0f));
    block(m, c + way * .055f + kUp * .025f, s * .034f, kUp * .024f, way * .045f, col);
    for (float e : { -1.0f, 1.0f }) {
        beam(m, c + way * .08f + s * (.03f * e) + kUp * .02f, c + way * .14f + s * (.075f * e) + kUp * .02f, .008f, col);
        block(m, c + way * .185f + s * (.075f * e) + kUp * .022f, s * .022f, kUp * .012f, way * .045f, col * 1.1f);
        beam(m, c + way * .10f + s * (.012f * e) + kUp * .04f, c + way * .22f + s * (.14f * e) + kUp * .09f, .0025f, col);
        for (int i = 0; i < 3; ++i)
            beam(m, c + way * (.05f - .03f * (float)i) + s * (.03f * e) + kUp * .02f,
                c + way * (.05f - .04f * (float)i) + s * (.085f * e) + kUp * .004f, .004f, col * .8f);
    }
}
// A slab of ice leaning toward the customer, with a gutter, and a row of something every so far.
void iceSlab(House& w, const Face& f, float x0, float x1, int kind0) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(q.of(K::Stone), f, x0, x1, 0, .62f, -1.15f, 0, kTileWhite * .92f, kNoTop | kNoFoot);
    crate(m, f, x0, x1, .62f, .70f, -.02f, .05f, kChrome, 0);
    const Vec3 a0 = f.at(x0, .66f, 0), b0 = f.at(x1, .66f, 0), a1 = f.at(x0, 1.02f, -1.12f), b1 = f.at(x1, 1.02f, -1.12f),
               up = normalize(cross(b0 - a0, a1 - a0)) * (cross(b0 - a0, a1 - a0).y > 0 ? 1.0f : -1.0f), in = normalize(a1 - a0);
    facing(p, up, a0, b0, b1, a1, kIce);
    for (float x : { x0, x1 }) tri(p, f.r * (x == x0 ? -1.0f : 1.0f), f.at(x, .62f, 0), f.at(x, .62f, -1.12f), f.at(x, 1.02f, -1.12f), kIce * .9f);
    crate(m, f, x0, x1, .62f, 1.06f, -1.17f, -1.12f, kChrome * .9f, 0);
    for (int i = 0; i < (int)((x1 - x0) * 26); ++i) {
        const float s = w.g.f(), t = w.g.f();
        const Vec3 c = lerp(a0, b0, s) + in * (1.15f * t) + up * .004f;
        block(p, c, normalize(f.r + f.n * w.g.in(-1, 1)) * .022f, up * .012f, in * .018f, kIce * w.g.in(.85f, 1.12f));
    }
    static const Vec3 back[6] = { { .16f, .24f, .30f }, { .50f, .16f, .10f }, { .30f, .33f, .30f }, { .10f, .16f, .20f }, { .46f, .36f, .20f },
        { .54f, .30f, .24f } };
    const int n = std::max(1, (int)((x1 - x0) / .62f));
    for (int i = 0; i < n; ++i) {
        const float s = ((float)i + .5f) / (float)n, step = (x1 - x0) / (float)n;
        const int k = (i + kind0) % 7;
        const Vec3 base = lerp(a0, b0, s) + up * .012f;
        if (k == 3)
            for (int j = 0; j < 4; ++j)
                lobster(p, base + in * (.18f + .26f * (float)j) + f.r * (.08f * (j & 1 ? 1.0f : -1.0f)), normalize(f.n + f.r * w.g.in(-.4f, .4f)),
                    j == 2 ? Vec3(.52f, .10f, .05f) : Vec3(.12f, .10f, .13f));
        else if (k == 5)
            for (int j = 0; j < 34; ++j)
                ball(p, base + in * w.g.in(.08f, 1.0f) + f.r * w.g.in(-.42f * step, .42f * step), Vec3(.032f, .018f, .026f),
                    j % 3 ? Vec3(.30f, .29f, .27f) * w.g.in(.7f, 1.2f) : Vec3(.09f, .08f, .12f), 3, 6);    // clams and mussels
        else if (k == 6)
            for (int j = 0; j < 9; ++j)
                block(p, base + in * (.14f + .32f * (float)(j / 3)) + f.r * (step * .28f * (float)(j % 3 - 1)) + up * .02f, f.r * .055f, up * .02f,
                    in * .12f, j / 3 == 1 ? kTileWhite * .95f : Vec3(.70f, .30f, .18f));    // sides, skinned
        else
            for (int j = 0; j < 4 + k % 3; ++j) {
                const float t = ((float)j + .7f) / (float)(5 + k % 3);
                fish(p, base + in * (1.12f * t), normalize(f.r + f.n * w.g.in(-.12f, .12f)), up, step * w.g.in(.72f, .84f),
                    back[k % 6] * w.g.in(.9f, 1.1f), kSilver * w.g.in(.95f, 1.15f));
            }
        const Vec3 card = base + up * .10f + in * .02f;    // a card on a spike
        rod(m, card - up * .10f, card, .003f, .003f, kSteel, 3);
        facing(p, f.n + kUp * .4f, card - f.r * .07f, card + f.r * .07f, card + f.r * .07f + kUp * .10f, card - f.r * .07f + kUp * .10f, kPaper);
        static const char* const price[7] = { "BASS 90", "SNAPPER", "PORGY 45", "LOBSTER", "SOLE", "CLAMS", "FILLETS" };
        written(p, { card + kUp * .035f, f.r, normalize(f.n), 0 }, 0, 0, .032f, .12f, price[k], .006f, kNavy);
    }
    solidOn(w.s, f, x0, x1, 0, .95f, -1.17f, .02f, Surface::Stone);
}
void apothecary(House& w, const Face& f, float x0, float x1, int tier) {
    // Drawers below with white knobs, jars with gilt labels above, a cornice.
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &o = q.of(K::Wood), &p = q.of(K::Plaster), &m = q.of(K::Metal);
    const Vec3 wood = kWalnut * 1.9f;
    crate(o, f, x0, x1, 0, 1.0f, .0f, .40f, wood, kNoFoot);
    crate(o, f, x0 - .03f, x1 + .03f, 1.0f, 1.04f, .0f, .44f, wood * 1.2f, 0);
    const int n = std::max(2, (int)((x1 - x0) / .30f));
    for (int r = 0; r < 5; ++r)
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(x0 + .03f, x1 - .03f, (float)i / (float)n) + .01f,
                        b = lerpf(x0 + .03f, x1 - .03f, (float)(i + 1) / (float)n) - .01f, y = .09f + .18f * (float)r;
            crate(o, f, a, b, y, y + .16f, .40f, .414f, wood * (1.15f + .10f * (float)((i + r) % 2)), 0);
            ball(q.of(K::Stone), f.at(.5f * (a + b), y + .065f, .43f), Vec3(.016f, .016f, .016f), kTileWhite, 3, 6);
            crate(p, f, .5f * (a + b) - .06f, .5f * (a + b) + .06f, y + .10f, y + .135f, .414f, .419f, kPaper, 0);
        }
    const int bays = std::max(1, (int)std::lround((x1 - x0) / 1.3f));
    for (int i = 0; i <= bays; ++i) {
        const float x = lerpf(x0, x1, (float)i / (float)bays);
        crate(o, f, x - .04f, x + .04f, 1.04f, 2.55f, .0f, .28f, wood * 1.1f, 0);
    }
    for (int r = 0; r < tier; ++r) {
        const float y = 1.18f + .44f * (float)r;
        crate(o, f, x0, x1, y - .025f, y, .0f, .25f, wood * .9f, 0);
        for (float x = x0 + .13f; x < x1 - .1f; x += .155f) {
            const int k = (int)(x * 13.0f + 90.0f + (float)r * 5.0f);
            static const Vec3 glass[5] = { { .60f, .60f, .57f }, { .26f, .13f, .05f }, { .05f, .14f, .34f }, { .06f, .20f, .13f },
                { .62f, .62f, .60f } };
            const float hh = .24f + .03f * (float)(k % 3);
            lathe(k % 5 == 0 || k % 5 == 4 ? q.of(K::Stone) : m, f.at(x, y, .14f),
                { { .050f, 0 }, { .056f, .03f }, { .056f, hh - .07f }, { .034f, hh - .04f }, { .045f, hh - .03f }, { .02f, hh }, { .03f, hh + .03f },
                    { 0, hh + .04f } },
                glass[k % 5], 9);
            panel(p, f, x - .034f, x + .034f, y + .07f, y + .15f, .199f, kGold * 1.2f);
            panel(p, f, x - .028f, x + .028f, y + .078f, y + .142f, .203f, kPaper);
        }
    }
    crate(o, f, x0 - .06f, x1 + .06f, 2.55f, 2.68f, .0f, .36f, wood * 1.25f, 0);
    solidOn(w.s, f, x0, x1, 0, 2.6f, 0, .42f);
}
}

// ============================== Breakwater Fish ==============================
void fishmonger(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Fish);
    const float W = plan.w, u0 = .28f, u1 = W - .28f;
    const int v = w.volume({ 0, W, 0, 6.9f, .10f, 18.9f }, K::Brick, kWhitewash, .7f);
    Finish shop = finish(kTileWhite, 1.9f, kTileWhite * 1.02f, Ground::Checks, Vec3(.34f, .40f, .42f), Vec3(.28f, .34f, .37f));
    shop.dress.dadoSkin = K::Stone;
    shop.dress.skin = K::Stone;
    shop.grain = .24f;
    Finish cold = finish(kZincWall, 0, kOak, Ground::Plain, Vec3(.30f, .33f, .34f), Vec3());
    cold.dress.skin = K::Metal;
    cold.dress.crown = 0;
    cold.dress.skirt = .1f;
    cold.ceiling = kZincWall;
    const int hall = w.space({ u0, u1, kFoot, 3.5f, .42f, 12.4f }, shop, "Breakwater Fish", .28f, .35f);
    const int smoke = w.space({ u0, u1, kFoot, 3.0f, 12.7f, 18.5f }, cold, "The cold room at Breakwater Fish", .16f, .6f);
    w.door(hall, 2, 1.0f, 2.3f, 2.2f, kChrome * .9f, .12f);
    Front t{ "BREAKWATER FISH", kNavy * 2.6f, kNavy * 2.0f, kFoam, W - 2.9f, W - 1.4f };
    t.awning = 2;
    t.clothA = kNavy * 3.2f;
    t.clothB = kPaper;
    t.pane = "IT SWAM THIS MORNING";
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.95f, 2.95f, 1, 3, 1.2f, Head::Flat, kLime, kNavy * 2.0f);
    w.raise();
    // A fish as long as a rowing boat hangs over the pavement, and turns a little pale each year.
    const Face F = w.outer(v, 0);
    NyPart& big = w.h.form(1.6f, 0);
    for (float d : { .5f, 1.1f }) beam(big.of(K::Ironwork), F.at(1.5f, 5.35f, d), F.at(1.5f, 4.75f, d), .012f, kIron);
    beam(big.of(K::Ironwork), F.at(1.5f, 5.35f, 0), F.at(1.5f, 5.35f, 1.4f), .025f, kIron);
    for (float s : { -1.0f, 1.0f })
        fish(big.of(K::Metal), F.at(1.5f + .01f * s, 4.55f, .92f), F.n, F.r * s, 1.7f, Vec3(.20f, .34f, .42f), kSilver * 1.2f);

    const Face S = w.free(u1 - 2.55f, 5.4f, kToLeft, kFoot);    // the long slab, right
    iceSlab(w, S, -2.7f, 3.1f, 0);
    const Face S2 = w.free(2.4f, 10.0f, kToRight, kFoot);    // and a short one, left
    iceSlab(w, S2, -1.6f, 1.6f, 4);
    serve(w, S, .6f, .75f, NyUse::Shop, 0, "Breakwater Fish");
    w.person(S, .8f, -1.55f, Act::Work, "shouts the price of bass", true);
    w.person(S, -1.4f, -1.55f, Act::Work, "wraps in yesterday's news", true);
    w.person(S, 2.4f, .8f, Act::Look, "looks a snapper in the eye");
    w.person(S2, .5f, .8f, Act::Stand, "buys mussels, asks how");
    // Behind: a marble bench with a board, knives on a bar, scales from a hook, paper on a roll.
    const Face B = w.wallAt(hall, 1, 5.4f);
    NyPart& q = w.thing(B);
    crate(q.of(K::Marble), B, -2.9f, 2.6f, .82f, .90f, .02f, .56f, kMarble, 0);
    for (float x : { -2.8f, -1.0f, .8f, 2.5f }) crate(q.of(K::Metal), B, x - .03f, x + .03f, 0, .82f, .06f, .50f, kZincWall, kNoFoot);
    solidOn(w.s, B, -2.9f, 2.6f, 0, .90f, 0, .56f, Surface::Stone);
    crate(q.of(K::Softwood), B, -1.9f, -1.0f, .90f, .95f, .08f, .50f, kPine, 0);
    fish(q.of(K::Plaster), B.at(-1.45f, .955f, .28f), B.r, kUp, .62f, Vec3(.18f, .26f, .30f), kSilver);
    crate(q.of(K::Enamel), B, -.6f, .9f, 1.62f, 1.67f, .004f, .02f, kBlack * 1.6f, 0);
    for (int i = 0; i < 8; ++i) {
        const float x = -.50f + .185f * (float)i, l = .16f + .035f * (float)((i * 3) % 5);
        facing(q.of(K::Metal), B.n, B.at(x - .018f, 1.655f, .026f), B.at(x + .022f, 1.655f, .026f), B.at(x + .012f, 1.655f - l, .026f),
            B.at(x - .018f, 1.655f - .8f * l, .026f), kChrome);
        crate(q.of(K::Wood), B, x - .014f, x + .014f, 1.655f, 1.77f, .020f, .036f, i % 2 ? kWalnut : kBlack * 1.5f, 0);
    }
    rod(q.of(K::Paper), B.at(1.5f, 1.12f, .24f), B.at(2.1f, 1.12f, .24f), .12f, .12f, kPaper, 13);
    crate(q.of(K::Ironwork), B, 1.42f, 2.18f, .90f, .96f, .10f, .40f, kIron * 2, 0);
    nyshop::clock(w.pen(shifted(w.free(u1 - 2.9f, 6.4f, kToLeft, kFoot), 0, 0, 2.0f)), 0, 0, 0, .20f);    // the hanging scale, a dial and a pan
    {
        const Vec3 c = w.h.at(u1 - 2.9f, kFoot + 2.0f, 6.4f);
        NyPart& s = w.h.things.at(c);
        rod(s.of(K::Chrome), c + kUp * .2f, Vec3(c.x, 3.5f, c.z), .010f, .010f, kChrome, 5);
        for (int i = 0; i < 3; ++i) {
            const float a = 2.1f * (float)i;
            beam(s.of(K::Chrome), c - kUp * .20f, c - kUp * .55f + Vec3(.17f * std::sin(a), 0, .17f * std::cos(a)), .004f, kChrome);
        }
        lathe(s.of(K::Chrome), c - kUp * .60f, { { .08f, 0 }, { .19f, .05f }, { .18f, .055f }, { 0, .012f } }, kChrome, 13);
    }
    // The tank: lobsters who have not been told.
    const Face T = w.wallAt(hall, 3, 3.0f);
    NyPart& tq = w.thing(T);
    crate(tq.of(K::Stone), T, -1.5f, 1.5f, 0, .62f, .02f, .78f, kNavy * 2.2f, kNoFoot);
    panel(tq.of(K::Plaster), T, -1.45f, 1.45f, .62f, 1.30f, .04f, Vec3(.05f, .20f, .22f));
    facing(tq.of(K::Plaster), kUp, T.at(-1.45f, .64f, .04f), T.at(1.45f, .64f, .04f), T.at(1.45f, .64f, .74f), T.at(-1.45f, .64f, .74f),
        Vec3(.26f, .24f, .18f));
    for (float x : { -1.47f, 1.47f })
        for (float d : { .04f, .75f }) crate(tq.of(K::Chrome), T, x - .025f, x + .025f, .62f, 1.34f, d - .025f, d + .025f, kChrome, 0);
    for (float d : { .04f, .75f }) crate(tq.of(K::Chrome), T, -1.47f, 1.47f, 1.30f, 1.35f, d - .025f, d + .025f, kChrome, 0);
    for (int i = 0; i < 9; ++i)
        lobster(tq.of(K::Plaster), T.at(-1.2f + .29f * (float)i, .645f, .22f + .17f * (float)(i % 3)),
            normalize(T.n * w.g.in(-1, 1) + T.r * w.g.in(-1, 1)), Vec3(.10f, .12f, .15f));
    for (int i = 0; i < 12; ++i)
        ball(tq.of(K::Plaster), T.at(-1.3f + .23f * (float)i, .655f, .12f + .5f * w.g.f()), Vec3(.05f, .03f, .04f),
            Vec3(.22f, .21f, .18f) * w.g.in(.7f, 1.2f), 3, 6);
    w.moves(Mv::Fish, { T.at(0, 1.0f, .40f), T.r, T.n, 0 }, 2.5f, 5, .3f);
    solidOn(w.s, T, -1.5f, 1.5f, 0, 1.35f, 0, .78f, Surface::Glass);
    w.h.lamp(T.at(0, 1.55f, .5f), 24, 4, Vec3(.4f, .85f, .9f));
    look(w, T, 0, 1.35f, "The tank: nine lobsters, no names");
    // A net on the wall with floats, buckets, crates with ice, a hose, a gutter in the floor.
    const Face N = w.wallAt(hall, 3, 6.2f);
    for (int i = 0; i < 9; ++i)
        for (float s : { -1.0f, 1.0f }) {
            const float x = -1.2f + .30f * (float)i;
            beam(w.thing(N).of(K::Plaster), N.at(clampf(x - .35f * s, -1.3f, 1.3f), 2.05f, .02f + .004f * (s + 1)),
                N.at(clampf(x + .35f * s, -1.3f, 1.3f), 3.10f - .12f * std::sin(1.2f * x + 1.6f), .02f + .004f * (s + 1)), .005f,
                Vec3(.36f, .30f, .20f));
        }
    for (int i = 0; i < 7; ++i)
        ball(w.thing(N).of(K::Plaster), N.at(-1.2f + .4f * (float)i, 3.10f - .10f * (float)(i % 2), .07f), Vec3(.065f, .065f, .065f),
            i % 2 ? kRed : kMustard * 1.2f, 4, 8);
    menu(w, w.wallAt(hall, 2, 4.6f), 0, 1.30f, 2.3f, 1.5f, "LANDED TODAY", kSlate, kPaper);
    for (int i = 0; i < 5; ++i) crates(w, shifted(N, -1.1f + .55f * (float)i, .30f), 1 + i % 3, i % 2 ? kPine : kSkyBlue * .8f, 300u + (uint32_t)i);
    for (int i = 0; i < 3; ++i)
        nyshop::bucket(w.pen(w.free(3.9f + .4f * (float)i, 11.8f, kToFront, kFoot)), 0, 0, 0, .15f, .28f, i % 2 ? kZincWall : kSkyBlue);
    w.s.box(w.h.form(4.2f, 6).of(K::Ironwork), 4.05f, 4.27f, kFoot + .001f, kFoot + .012f, 1.2f, 12.0f, kIron * 1.8f);
    for (float d : { 2.6f, 6.0f, 9.6f }) {
        tubes(w, 6.6f, 3.5f, d, 1.4f, false, 58);
        tubes(w, 2.8f, 3.5f, d, 1.2f, false, 34);
    }
    // ---- the cold room: sides hung to smoke, boxes, somebody mending a net
    for (int r = 0; r < 3; ++r) {
        const float z = 14.0f + 1.0f * (float)r;
        rod(w.h.thing(6.4f, z).of(K::Ironwork), w.h.at(4.6f, 2.55f, z), w.h.at(u1, 2.55f, z), .018f, .018f, kIron * 1.5f, 6);
        for (int i = 0; i < 12; ++i) {
            const Vec3 c = w.h.at(4.8f + .31f * (float)i, 2.12f, z);
            NyPart& hq = w.h.things.at(c);
            beam(hq.of(K::Brushed), c + kUp * .30f, c + kUp * .43f, .004f, kSteel);
            fish(hq.of(K::Plaster), c, kUp * -1.0f, plan.in * ((i + r) % 2 ? 1.0f : -1.0f), .56f, Vec3(.46f, .24f, .06f) * w.g.in(.8f, 1.1f),
                Vec3(.56f, .36f, .10f));
        }
    }
    look(w, w.free(5.8f, 14.0f, kToFront, kFoot), 0, .6f, "Smoked over apple wood since Tuesday");
    parcels(w, w.wallAt(smoke, 2, 6.6f), -1.9f, 1.8f, .7f, 1.3f, 61);
    for (int i = 0; i < 4; ++i)
        crates(w, w.free(.75f, 14.2f + .62f * (float)i, kToRight, kFoot), 2 + i % 3, i % 2 ? kSkyBlue * .8f : kPine, 320u + (uint32_t)i);
    chair(w.h.thing(2.8f, 17.4f), w.free(2.8f, 17.4f, kToFront, kFoot), Seat::Slat, kPine);
    w.person(w.free(2.8f, 17.4f, kToFront, kFoot), 0, 0, Act::Sit, "mends a net out of habit", true);
    for (int i = 0; i < 16; ++i)
        beam(w.h.thing(2.8f, 17).of(K::Plaster), w.h.at(2.1f + .10f * (float)i, kFoot + .02f, 16.2f),
            w.h.at(3.7f - .10f * (float)i, kFoot + .03f + .4f * (float)(i % 4 == 0), 17.0f), .006f, Vec3(.30f, .26f, .18f));
    // The smoke box: brick, two iron doors, a glow at its foot. Lobster pots, floats, oilskins, a gutting bench.
    const Face O = w.wallAt(smoke, 1, 17.4f);
    NyPart& oq = w.thing(O);
    crate(w.h.form(7.8f, 17.4f).of(K::Brick), O, -.95f, .95f, 0, 2.25f, .01f, .80f, kBrick * .8f, kNoFoot);
    for (float s : { -1.0f, 1.0f }) {
        crate(oq.of(K::Ironwork), O, s * .44f - .38f, s * .44f + .38f, .62f, 2.05f, .80f, .84f, kIron * 1.6f, 0);
        crate(oq.of(K::Chrome), O, s * .12f - .03f, s * .12f + .03f, 1.15f, 1.42f, .84f, .88f, kChrome, 0);
        crate(oq.of(K::Ironwork), O, s * .44f - .30f, s * .44f + .30f, .16f, .46f, .80f, .825f, kIron * 1.2f, 0);
        for (int i = 0; i < 5; ++i)
            crate(oq.glow, O, s * .44f - .24f, s * .44f + .24f, .21f + .045f * (float)i, .222f + .045f * (float)i, .826f, .830f, Vec3(1, .34f, .07f),
                0);
    }
    written(oq.of(K::Paper), O, 0, 2.10f, .09f, 1.2f, "APPLE WOOD ONLY", .803f, kPaper);
    solidOn(w.s, O, -.95f, .95f, 0, 2.25f, 0, .84f, Surface::Concrete);
    w.moves(Mv::Steam, shifted(O, .3f, .9f, 2.0f), .3f, .5f, 0);
    const Face P = w.wallAt(smoke, 3, 17.4f);
    for (int k = 0; k < 5; ++k) {
        const Face c = shifted(P, (k < 3 ? -.72f + .72f * (float)k : -.36f + .72f * (float)(k - 3)), .32f, k < 3 ? 0 : .42f);
        Mesh& m = w.thing(c).of(K::Wood);
        crate(m, c, -.32f, .32f, .01f, .04f, -.24f, .24f, kOldWood, 0);
        for (float x : { -.29f, 0.0f, .29f })
            for (int i = 0; i < 6; ++i) {    // half hoops
                const float a = PI * (float)i / 6.0f, b = PI * (float)(i + 1) / 6.0f;
                beam(m, c.at(x, .04f + .34f * std::sin(a), .23f * std::cos(a)), c.at(x, .04f + .34f * std::sin(b), .23f * std::cos(b)), .010f, kOak);
            }
        for (int i = 1; i < 9; ++i) {
            const float a = PI * (float)i / 9.0f;
            beam(m, c.at(-.31f, .04f + .35f * std::sin(a), .24f * std::cos(a)), c.at(.31f, .04f + .35f * std::sin(a), .24f * std::cos(a)), .009f,
                kOldWood * 1.2f);
        }
    }
    solidOn(w.s, P, -1.05f, 1.05f, 0, .80f, .06f, .58f);
    for (int i = 0; i < 9; ++i) {    // floats on a line
        const float x = -1.5f + .37f * (float)i;
        const Vec3 c = P.at(x, 1.85f - .10f * std::sin(PI * (float)i / 8.0f), .13f);
        lathe(w.thing(P).of(K::Plaster), c, { { 0, -.17f }, { .08f, -.10f }, { .08f, 0 }, { .08f, .08f }, { .02f, .14f }, { 0, .15f } },
            i % 3 == 0   ? kRed
            : i % 3 == 1 ? kPaper
                         : kYellow,
            9);
        beam(w.thing(P).of(K::Paper), c + kUp * .14f, P.at(x, 2.2f, .02f), .005f, kPaper);
    }
    const Face J = w.free(3.7f, 14.5f, kToFront, kFoot);
    buffet(w, J, -.75f, .75f, .90f, .70f, K::Brushed, kSteel * .8f, kSteel, 2);
    for (int i = 0; i < 5; ++i)
        fish(w.thing(J).of(K::Plaster), J.at(-.55f + .16f * (float)i, .945f, -.34f), normalize(J.n + J.r * .2f), J.r, .40f,
            Vec3(.16f, .22f, .28f) * w.g.in(.9f, 1.2f), Vec3(.60f, .60f, .58f));
    crate(w.thing(J).of(K::Chrome), J, .34f, .56f, .906f, .911f, -.50f, -.455f, kChrome, 0);
    crate(w.thing(J).of(K::Varnished), J, .21f, .34f, .905f, .925f, -.495f, -.46f, kWalnut, 0);
    w.person(J, .2f, -1.15f, Act::Work, "guts forty before breakfast", true);
    hangCoats(w, w.wallAt(smoke, 0, 6.6f), -1.0f, 1.0f, 5);
    dish(w, 2.8f, 3.0f, 16.6f, 44, kNavy * 2, .6f);
    dish(w, 6.0f, 3.0f, 16.5f, 34, kNavy * 2, .25f);
    serve(w, w.wallAt(smoke, 3, 13.3f), 0, .9f, NyUse::Work, kParcels, "Deliver the restaurant's order");
    w.label("Breakwater Fish", 4.4f, 5);
}

// ============================= Dogwood Pharmacy ==============================
void pharmacy(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Pharmacy);
    const float W = plan.w, u0 = .28f, u1 = W - .28f;
    const int v = w.volume({ 0, W, 0, 9.8f, .10f, 18.9f }, K::Brick, kBrickBuff * 1.05f, .9f);
    Finish shop = finish(kCream, 0, kOak, Ground::Checks, kTileWhite * .95f, kBottle * 1.6f);
    shop.grain = .30f;
    Finish lab = finish(kWhitewash, 1.4f, kMint, Ground::Tiles, kTileWhite * .8f, kTileWhite * .75f);
    lab.dress.dadoSkin = K::Stone;
    const int hall = w.space({ u0, u1, kFoot, 3.6f, .42f, 12.6f }, shop, "Dogwood Pharmacy", .24f, .5f);
    const int disp = w.space({ u0, u1, kFoot, 3.1f, 12.9f, 18.5f }, lab, "The dispensary", .24f, .6f);
    w.leafed(hall, 2, 5.6f, 6.8f, kWalnut * 1.9f, true);
    w.hatch(hall, 2, 1.6f, 3.6f, 1.25f, 2.2f, kWalnut * 1.9f, .10f);
    Front t{ "DOGWOOD PHARMACY", kBottle * 1.2f, kBottle, kGold * 1.4f, 3.3f, 4.6f };
    t.pane = "SODAS  PILLS  ADVICE";
    t.cols = 2;
    shopFront(w, v, hall, t);
    upstairs(w, v, 4.05f, 2.85f, 2, 3, 1.02f, Head::Brow, kLime, kBottle * 1.6f);
    w.raise();
    const Face F = w.outer(v, 0);    // a mortar, big as a bath, and its pestle
    NyPart& mq = w.h.form(1.0f, 0);
    beam(mq.of(K::Ironwork), F.at(1.0f, 4.0f, 0), F.at(1.0f, 4.0f, .95f), .03f, kIron);
    lathe(mq.of(K::Metal), F.at(1.0f, 4.03f, .75f),
        { { .16f, 0 }, { .10f, .07f }, { .12f, .12f }, { .25f, .30f }, { .29f, .52f }, { .32f, .54f }, { .27f, .54f }, { 0, .42f } }, kGold * 1.3f,
        16);
    rod(mq.of(K::GoldLeaf), F.at(1.05f, 4.40f, .75f), F.at(1.30f, 4.98f, .85f), .045f, .035f, kGold * 1.2f, 8);
    for (int i = 0; i < 3; ++i) {    // the show globes in the window, coloured water with a lamp behind
        const Vec3 c = w.h.at(.9f + .62f * (float)i, .73f, .74f);
        static const Vec3 water[3] = { { .70f, .06f, .04f }, { .05f, .48f, .16f }, { .06f, .20f, .72f } };
        lathe(w.h.things.at(c).of(K::Metal), c,
            { { .09f, 0 }, { .03f, .04f }, { .03f, .10f }, { .15f, .22f }, { .17f, .34f }, { .12f, .46f }, { .03f, .52f }, { .03f, .60f },
                { .06f, .66f }, { 0, .78f } },
            water[i], 13);
        ball(w.h.things.at(c).glow, c + kUp * .34f, Vec3(.172f, .10f, .172f), water[i] * .8f, 5, 11);
    }
    // ---- the fountain, left: marble, nickel taps, six stools
    const Face C = w.free(u0 + 1.95f, 5.0f, kToRight, kFoot);
    buffet(w, C, -2.6f, 2.6f, 1.02f, .55f, K::Marble, kMarble * .95f, kBottle * 2.0f, 6);
    stoolRow(w, C, -2.4f, 2.4f, 6, .52f, kRed);
    sit(w, turnedBack(shifted(C, -.40f, .52f)), 0, 0, "A stool at the soda fountain");
    w.person(C, .40f, .52f, Act::Sit, "has two straws and one friend");
    w.person(C, 1.2f, .52f, Act::Sit, "is the friend");
    w.person(C, -2.0f, .52f, Act::Sit, "takes a powder with a black coffee");
    w.person(C, .2f, -.98f, Act::Work, "pulls the tap and it sings", true);
    NyPart& cq = w.thing(C);
    for (int k = 0; k < 2; ++k) {    // the taps, swan necked, on a column with a lamp
        const float x = -1.0f + 1.9f * (float)k;
        lathe(cq.of(K::Metal), C.at(x, 1.02f, -.30f),
            { { .11f, 0 }, { .06f, .05f }, { .06f, .34f }, { .10f, .38f }, { .10f, .42f }, { .03f, .46f }, { 0, .47f } }, kChrome, 12);
        for (float s : { -1.0f, 1.0f }) {
            Vec3 p = C.at(x + s * .05f, 1.34f, -.30f);
            for (int i = 1; i <= 5; ++i) {
                const float a = PI * (float)i / 5.0f;
                const Vec3 n = C.at(x + s * (.05f + .08f * (1 - std::cos(a))), 1.34f + .08f * std::sin(a), -.30f);
                beam(cq.of(K::Chrome), p, n, .009f, kChrome);
                p = n;
            }
            ball(cq.of(K::Moulded), C.at(x + s * .05f, 1.45f, -.24f), Vec3(.018f, .03f, .018f), s > 0 ? kRed : kBlack, 3, 6);
        }
        ball(cq.glow, C.at(x, 1.56f, -.30f), Vec3(.09f, .09f, .09f), kWarm * .8f, 5, 9);
        w.h.lamp(C.at(x, 1.80f, -.30f), 18, 4);
    }
    for (int i = 0; i < 6; ++i) {
        static const Vec3 soda[4] = { { .30f, .10f, .05f }, { .70f, .34f, .38f }, { .62f, .54f, .40f }, { .20f, .42f, .16f } };
        const Vec3 c = C.at(-2.2f + .8f * (float)i, 1.02f, -.10f);
        lathe(cq.of(K::Metal), c, { { .035f, 0 }, { .012f, .02f }, { .015f, .05f }, { .042f, .19f }, { 0, .19f } }, soda[i % 4], 9);
        ball(cq.of(K::Plaster), c + kUp * .20f, Vec3(.040f, .03f, .040f), kFoam, 3, 7);
        rod(cq.of(K::Paper), c + kUp * .18f, c + kUp * .30f + C.r * .03f, .004f, .004f, i % 2 ? kRed : kPaper, 4);
        if (i % 2) ball(cq.of(K::Moulded), c + kUp * .235f, Vec3(.012f, .012f, .012f), kRed, 3, 6);
    }
    const Face B = w.wallAt(hall, 3, 5.0f);
    backBar(w, B, -2.5f, 2.5f, kWalnut * 1.9f);
    // ---- the other side: a wall of drawers and jars, a counter with scales
    const Face R = w.wallAt(hall, 1, 6.4f);
    apothecary(w, R, -4.6f, 3.6f, 3);
    const Face P = w.free(u1 - 1.60f, 8.2f, kToLeft, kFoot);
    showcase(w, P, -1.9f, 1.9f, 1.02f, .50f, kWalnut * 1.9f, Stock::Pills);
    serve(w, P, .3f, .8f, NyUse::Shop, 17, "Dogwood Pharmacy");
    w.person(P, 0, -.78f, Act::Work, "counts by fives and does not lose the thread", true);
    w.person(P, 1.4f, .85f, Act::Stand, "describes a cough by coughing");
    look(w, R, 2.4f, 1.05f, "Two hundred jars, Latin on all of them");
    // The weighing machine that also tells fortunes; a rack of cards; a telephone booth.
    const Face Z = w.wallAt(hall, 3, 9.0f);
    NyPart& zq = w.thing(Z);
    crate(zq.of(K::Enamel), Z, -.22f, .22f, 0, .14f, .05f, .70f, kRed, 0);
    crate(zq.of(K::Enamel), Z, -.13f, .13f, .14f, 1.30f, .06f, .24f, kRed, 0);
    rod(zq.of(K::Chrome), Z.at(0, 1.52f, .06f), Z.at(0, 1.52f, .22f), .24f, .24f, kChrome, 18);
    rod(zq.of(K::Paper), Z.at(0, 1.52f, .22f), Z.at(0, 1.52f, .226f), .20f, .20f, kPaper, 18);
    beam(zq.of(K::Enamel), Z.at(0, 1.52f, .232f), Z.at(.10f, 1.64f, .232f), .006f, kRed);
    solidOn(w.s, Z, -.22f, .22f, 0, 1.75f, .03f, .26f, Surface::Metal);
    look(w, Z, 0, .80f, "Your weight and your fortune");
    const Face T = w.wallAt(hall, 3, 10.6f);
    NyPart& tq = w.thing(T);
    for (float x : { -.50f, .50f }) {
        crate(tq.of(K::Varnished), T, x - .04f, x + .04f, 0, 2.2f, 0, .95f, kWalnut * 1.9f, kNoFoot);
        solidOn(w.s, T, x - .04f, x + .04f, 0, 2.2f, 0, .95f);
    }
    crate(tq.of(K::Varnished), T, -.54f, .54f, 2.2f, 2.42f, 0, .97f, kWalnut * 1.9f, 0);
    written(tq.of(K::Plaster), T, 0, 2.25f, .11f, .9f, "TELEPHONE", .976f, kGold * 1.4f);
    crate(tq.of(K::Enamel), T, -.16f, .16f, 1.10f, 1.62f, .02f, .16f, kBlack * 1.5f, 0);
    rod(tq.of(K::Chrome), T.at(.02f, 1.42f, .16f), T.at(.02f, 1.42f, .175f), .075f, .075f, kChrome, 12);
    beam(tq.of(K::Moulded), T.at(-.21f, 1.25f, .10f), T.at(-.21f, 1.50f, .10f), .022f, kBlack);
    ball(tq.glow, T.at(0, 2.16f, .45f), Vec3(.07f, .03f, .07f), kWarm, 3, 8);
    w.h.lamp(T.at(0, 2.04f, .45f), 12, 3);
    look(w, T, 0, .55f, "It still takes a nickel");
    gondola(w, 3.6f, 5.1f, kFoot, 11.3f, 1.45f, 3, Stock::Pills, Stock::Cans, kWalnut * 1.9f);
    for (float d : { 2.8f, 6.2f, 9.6f }) pendant(w.h, w.h.at(4.0f, 3.6f, d), .75f, .22f, Light::Globe, 56);
    ceilingFan(w, 4.0f, 3.6f, 4.5f, .65f);
    clockOn(w, w.wallOf(hall, 2), w.x(hall, 2, 4.6f), 2.75f, .24f);
    // ---- the dispensary: a bench of glass, a burner, pills in rows, the big book
    const Face D = w.wallAt(disp, 1, 15.6f);
    buffet(w, shifted(D, 0, .66f), -2.1f, 2.1f, .92f, .64f, K::Wood, kMint * 1.1f, kSlate, 5);
    NyPart& dq = w.thing(D);
    for (int i = 0; i < 10; ++i) {
        const Vec3 c = D.at(-1.9f + .41f * (float)i, .92f, .22f + .12f * (float)(i % 3));
        static const Vec3 liq[5] = { { .10f, .42f, .52f }, { .56f, .30f, .06f }, { .44f, .08f, .20f }, { .22f, .44f, .14f }, { .58f, .56f, .50f } };
        if (i % 3 == 0)
            lathe(dq.of(K::Metal), c, { { .07f, 0 }, { .075f, .02f }, { .02f, .14f }, { .02f, .20f }, { .028f, .21f }, { 0, .21f } }, liq[i % 5], 10);
        else if (i % 3 == 1) {
            lathe(dq.of(K::Stone), c, { { .04f, 0 }, { .06f, .06f }, { .05f, .06f }, { 0, .02f } }, kTileWhite, 9);
            rod(dq.of(K::Stone), c + kUp * .03f, c + kUp * .12f + D.r * .06f, .012f, .009f, kTileWhite, 6);
        } else {
            for (float x : { -.06f, 0.0f, .06f })
                rod(dq.of(K::Metal), c + D.r * x + kUp * .03f, c + D.r * x + kUp * .15f, .012f, .012f, liq[(i + 100 + (int)(x * 20)) % 5], 6);
            crate(dq.of(K::Softwood), { c, D.r, D.n, 0 }, -.09f, .09f, .09f, .105f, -.02f, .02f, kPine, 0);
        }
    }
    ball(dq.glow, D.at(-.05f, 1.10f, .30f), Vec3(.014f, .05f, .014f), Vec3(.25f, .5f, 1.0f), 4, 6);
    w.person(D, .4f, 1.25f, Act::Work, "rolls pills and hums");
    look(w, D, -1.2f, 1.25f, "Something blue is boiling");
    shelving(w, w.wallAt(disp, 2, 4.2f), -2.2f, 2.2f, 2.4f, .36f, 6, Stock::Bottles, Stock::Pills, kWhitewash * .45f);
    sinkUnit(w, w.wallAt(disp, 3, 16.6f), -1.0f, 1.0f, kMint);
    desk(w, w.free(2.6f, 14.9f, kToFront, kFoot), 1.3f, Desk::Clerk, false);
    tubes(w, 4.0f, 3.1f, 14.4f, 1.4f, true, 60);
    tubes(w, 4.0f, 3.1f, 17.0f, 1.4f, true, 60);
    w.label("Dogwood Pharmacy", 4, 5);
}
}}    // namespace pm::kingsin
