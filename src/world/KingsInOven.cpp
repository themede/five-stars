// KingsInOven.cpp - two shops that are up before the milk: Kettle & Ring, where bagels
// are boiled in the window, and Salvo's, one coal oven and a room of checked cloths.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kCrust(.46f, .26f, .10f), kDough(.68f, .60f, .46f), kSauce(.50f, .07f, .03f), kCheese(.70f, .56f, .28f), kFlour(.72f, .70f, .65f);

void ringOf(Mesh& m, const Vec3& c, const Vec3& n, float r, float t, const Vec3& col, int seg = 9) {
    // A bagel: a fat ring, square enough to be cheap and round enough to want.
    const Vec3 a = normalizeSafe(cross(n, std::fabs(n.y) > .9f ? Vec3(1, 0, 0) : kUp), Vec3(1, 0, 0)), b = cross(n, a);
    const size_t from = m.verts.size();
    static const float prof[5][2] = { { 1.0f, 0 }, { .5f, .87f }, { -.5f, .87f }, { -1.0f, 0 }, { 0, -.8f } };
    for (int i = 0; i < seg; ++i)
        for (int k = 0; k < 5; ++k) {
            auto at = [&](int ii, int kk) {
                const float g = TWO_PI * (float)(ii % seg) / (float)seg;
                const Vec3 d = a * std::cos(g) + b * std::sin(g);
                return c + d * (r + t * prof[kk % 5][0]) + n * (t * prof[kk % 5][1]);
            };
            const Vec3 p = at(i, k), q = at(i + 1, k), s = at(i + 1, k + 1), u = at(i, k + 1), mid = (p + q + s + u) * .25f;
            const float g = TWO_PI * ((float)i + .5f) / (float)seg;
            facing(m, mid - (c + (a * std::cos(g) + b * std::sin(g)) * r), p, q, s, u, k == 4 ? col * .8f : col);
        }
    smooth(m, from, .3f);
}
void basketOf(House& w, const Face& f, float x, float y, float d, const Vec3& crust, const char* what, int seed) {
    // A wire basket on the slope with a dozen in it, and its card.
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (float s : { -1.0f, 1.0f }) {
        crate(m, f, x - .20f, x + .20f, y, y + .15f, d + s * .16f - .006f, d + s * .16f + .006f, kSteel * .8f, 0);
        crate(m, f, x + s * .20f - .006f, x + s * .20f + .006f, y, y + .15f, d - .16f, d + .16f, kSteel * .8f, 0);
    }
    Dice g((uint32_t)seed * 17u + 3u);
    for (int i = 0; i < 8; ++i)
        ringOf(p, f.at(x - .12f + .08f * (float)(i % 4), y + .06f + .055f * (float)(i / 4), d + (i % 2 ? .06f : -.06f)),
            normalize(kUp + f.n * g.in(-.5f, .9f) + f.r * g.in(-.6f, .6f)), .045f, .024f, crust * g.in(.85f, 1.12f), 7);
    crate(p, f, x - .13f, x + .13f, y + .02f, y + .10f, d + .167f, d + .171f, kPaper, 0);
    written(p, f, x, y + .035f, .045f, .22f, what, .1745f + d, kSlate);
}
void deckOven(House& w, const Face& f, float a, int decks, const Vec3& enamel) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -a, a, .12f, 2.05f, .02f, 1.05f, enamel * .85f, 0);
    for (int k = 0; k < decks; ++k) {
        const float y = .50f + 1.45f * (float)k / (float)decks, h = 1.35f / (float)decks;
        crate(m, f, -a + .06f, a - .22f, y, y + h - .08f, 1.05f, 1.09f, enamel, 0);
        rod(m, f.at(-a + .16f, y + h - .16f, 1.13f), f.at(a - .32f, y + h - .16f, 1.13f), .014f, .014f, kChrome, 6);
        panel(q.glow, f, -a + .14f, a - .30f, y + .05f, y + h - .22f, 1.094f, Vec3(.9f, .36f, .10f) * .55f);
        for (int i = 0; i < 2; ++i)
            lathe(m, f.at(a - .11f, y + .10f + .18f * (float)i, 1.05f), { { 0, 0 }, { .03f, .0f }, { .03f, .03f }, { 0, .035f } }, kRed, 7);
    }
    rod(m, f.at(0, 2.05f, .45f), f.at(0, 3.3f, .45f), .12f, .12f, kSteel * .7f, 10);
    solidOn(w.s, f, -a, a, 0, 2.05f, 0, 1.08f, Surface::Metal);
}
void rackOfTrays(House& w, const Face& f, bool full) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    for (float x : { -.30f, .30f })
        for (float d : { -.28f, .28f }) {
            rod(m, f.at(x, .08f, d), f.at(x, 1.78f, d), .012f, .012f, kSteel, 5);
            ball(m, f.at(x, .045f, d), Vec3(.04f, .045f, .03f), kBlack, 3, 6);
        }
    for (int k = 0; k < 8; ++k) {
        const float y = .18f + .20f * (float)k;
        crate(m, f, -.29f, .29f, y, y + .02f, -.27f, .27f, kSteel * (k & 1 ? .9f : .75f), 0);
        if (!full || k % 3 == 2) continue;
        for (int i = 0; i < 6; ++i)
            ringOf(q.of(K::Plaster), f.at(-.18f + .18f * (float)(i % 3), y + .045f, -.11f + .22f * (float)(i / 3)), kUp, .05f, .025f,
                k & 1 ? kDough : kCrust, 6);
    }
    solidOn(w.s, f, -.32f, .32f, 0, 1.78f, -.30f, .30f, Surface::ThinMetal);
}
void mixer(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.28f, .28f, 0, .14f, -.35f, .40f, kSteel * .7f);
    crate(m, f, -.16f, .16f, .14f, 1.20f, -.33f, -.05f, kSteel * .8f, 0);
    crate(m, f, -.20f, .20f, 1.05f, 1.42f, -.36f, .38f, kSteel * .9f, 0);
    lathe(m, f.at(0, .36f, .18f), { { .10f, 0 }, { .25f, .10f }, { .29f, .42f }, { .30f, .44f }, { .27f, .43f }, { .22f, .10f }, { 0, .06f } },
        kChrome, 14);
    ball(q.of(K::Plaster), f.at(0, .62f, .18f), Vec3(.24f, .12f, .24f), kDough, 5, 10);
    rod(m, f.at(0, 1.05f, .18f), f.at(.05f, .64f, .18f), .03f, .02f, kChrome, 7);
    ball(m, f.at(.215f, 1.24f, .1f), Vec3(.03f, .04f, .04f), kRed, 4, 7);
    solidOn(w.s, f, -.30f, .30f, 0, 1.42f, -.36f, .47f, Surface::Metal);
}
void flourSacks(House& w, const Face& f, int n) {
    for (int i = 0; i < n; ++i) {
        const int row = i / 3, k = i % 3;
        const Vec3 c = f.at(-.55f + .55f * (float)k + (row & 1 ? .08f : 0), .14f + .24f * (float)row, .30f);
        const size_t from = w.thing(f).of(K::Plaster).verts.size();
        blob(w.thing(f).of(K::Plaster), c, f.r * .27f, kUp * .13f, f.n * .24f, kFlour * w.g.in(.82f, 1.0f), 5, 9);
        smooth(w.thing(f).of(K::Plaster), from, .1f);
        if (k == 1)
            crate(w.thing(f).of(K::Plaster), f, -.55f + .55f * (float)k - .09f, -.55f + .55f * (float)k + .09f, .10f + .24f * (float)row,
                .18f + .24f * (float)row, .52f, .545f, kNavy * 2.5f, 0);
    }
    solidOn(w.s, f, -.82f, .82f, 0, .13f + .24f * (float)((n + 2) / 3), .04f, .56f, Surface::Dirt);
}
void pie(NyPart& q, const Vec3& c, float r, int gone, uint32_t seed) {
    // Eight slices less those gone; sauce shows at the rim, leaves and discs on top.
    Dice g(seed * 7u + 1u);
    for (int i = gone; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f + .015f, b = TWO_PI * (float)(i + 1) / 8.0f - .015f;
        for (int k = 0; k < 2; ++k) {
            const float p = lerpf(a, b, .5f * (float)k), e = lerpf(a, b, .5f * (float)(k + 1));
            const Vec3 u(std::sin(p), 0, std::cos(p)), v(std::sin(e), 0, std::cos(e));
            tri(q.of(K::Plaster), kUp, c + kUp * .012f, c + u * (.84f * r) + kUp * .012f, c + v * (.84f * r) + kUp * .012f,
                kCheese * g.in(.9f, 1.08f));
            facing(q.of(K::Plaster), kUp, c + u * (.80f * r) + kUp * .010f, c + v * (.80f * r) + kUp * .010f, c + v * (.88f * r) + kUp * .015f,
                c + u * (.88f * r) + kUp * .015f, kSauce);
            facing(q.of(K::Plaster), kUp + (u + v) * .2f, c + u * (.88f * r) + kUp * .016f, c + v * (.88f * r) + kUp * .016f, c + v * r + kUp * .024f,
                c + u * r + kUp * .024f, kCrust * 1.2f);
            facing(q.of(K::Plaster), u + v, c + u * r, c + v * r, c + v * r + kUp * .024f, c + u * r + kUp * .024f, kCrust);
        }
        const float mid = .5f * (a + b), at = r * g.in(.35f, .65f);
        lathe(q.of(K::Plaster), c + Vec3(std::sin(mid) * at, .013f, std::cos(mid) * at), { { .024f, 0 }, { .022f, .005f }, { 0, .005f } },
            i % 3 ? kSauce * 1.2f : Vec3(.06f, .20f, .05f), 7);
    }
}
}

// ============================== Kettle & Ring ===============================
void bagels(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Bagels);
    const float W = plan.w;
    const int v = w.volume({ 0, W, 0, 6.9f, .10f, 18.9f }, K::Brick, kBrickBuff * .9f, .7f);
    Finish shop = finish(kCream, 1.15f, kTileWhite, Ground::Checks, kTileWhite * .9f, kSlate * 1.2f);
    shop.dress.dadoSkin = K::Stone;
    shop.grain = .33f;
    Finish bake = finish(kTileWhite * .95f, 1.8f, kTileWhite, Ground::Tiles, kRust * .85f, Vec3());
    bake.dress.dadoSkin = K::Stone;
    bake.grain = .3f;
    const float u0 = .28f, u1 = W - .28f;
    const int front = w.space({ u0, u1, kFoot, 3.5f, .42f, 8.4f }, shop, "Kettle & Ring Bagels", .24f, .5f);
    const int bakery = w.space({ u0, u1, kFoot, 3.5f, 8.7f, 18.5f }, bake, "The bagel bakery", .2f, .6f);
    w.door(front, 2, 1.0f, 2.3f, 2.25f, kChrome, .06f);
    w.hatch(front, 2, 3.3f, 7.2f, 1.25f, 2.35f, kChrome, .06f);    // one watches them being boiled
    w.door(bakery, 2, 1.0f, 2.2f, 2.2f, kSlate, .08f);
    Front t{ "KETTLE AND RING BAGELS", kNavy * 3.0f, kNavy * 1.6f, kMustard * 1.4f, 1.0f, 2.3f };
    t.awning = 2;
    t.clothA = kNavy * 3.0f;
    t.clothB = kPaper;
    t.pane = "HAND ROLLED - KETTLE BOILED";
    shopFront(w, v, front, t);
    upstairs(w, v, 3.9f, 3.0f, 1, 3, 1.15f, Head::Brow, kLime, kWhitewash);
    w.raise();
    // A bagel a yard across, over the door: nobody has ever asked for the address.
    const Face f = w.outer(v, 0);
    for (float d : { .05f, .75f })
        rod(w.h.form(W - 1.2f, 0).of(K::Ironwork), f.at(W - 1.2f, 4.95f, 0), f.at(W - 1.2f, 4.62f, d + .1f), .015f, .015f, kIron, 5);
    ringOf(w.h.form(W - 1.2f, 0).of(K::Plaster), f.at(W - 1.2f, 4.12f, .82f), f.r, .33f, .17f, kCrust * 1.15f, 18);
    for (int i = 0; i < 30; ++i) {
        const float a = 2.4f * (float)i, s = i & 1 ? 1.0f : -1.0f;
        ball(w.h.form(W - 1.2f, 0).of(K::Plaster), f.at(W - 1.2f + s * .160f, 4.12f + .33f * std::sin(a), .82f + .33f * std::cos(a)),
            Vec3(.012f, .022f, .012f), kFlour, 2, 4);
    }

    // ---- the shop: baskets behind glass on the right, a slicer, a line of five always
    const Face C = w.free(u1 - 1.85f, 4.3f, kToLeft, kFoot);
    counterTop(w, C, -3.1f, 3.1f, 1.0f, .62f, K::Stone, kTileWhite, kBlack * 1.6f);
    static const char* const kinds[7] = { "PLAIN", "POPPY", "SESAME", "SALT", "ONION", "PUMPER", "EVERY" };
    static const Vec3 top[7] = { { .52f, .31f, .13f }, { .26f, .17f, .10f }, { .60f, .44f, .22f }, { .62f, .50f, .34f }, { .42f, .20f, .07f },
        { .14f, .075f, .04f }, { .36f, .24f, .13f } };
    const Face B = w.wallAt(front, 1, 4.3f);
    NyPart& bq = w.thing(B);
    for (int k = 0; k < 2; ++k) {
        crate(bq.of(K::Softwood), B, -3.0f, 1.6f, .95f + .55f * (float)k, .98f + .55f * (float)k, .02f, .46f, kPine, 0);
        for (int i = 0; i < 9; ++i)
            basketOf(w, B, -2.72f + .50f * (float)i, .98f + .55f * (float)k, .24f, top[(i + 3 * k) % 7], kinds[(i + 3 * k) % 7], i + 9 * k);
    }
    crate(bq.of(K::Softwood), B, -3.0f, 1.6f, 0, .95f, .02f, .42f, kPine * .8f, kNoFoot);
    solidOn(w.s, B, -3.0f, 1.6f, 0, .98f, 0, .46f);
    fridge(w, B, 2.3f, kChrome);
    menu(w, B, -.7f, 2.18f, 3.4f, .92f, "SCHMEAR & FISH", kSlate, kPaper);
    showcase(w, w.free(u1 - 1.85f, 7.72f, kToLeft, kFoot), -.30f, .30f, 1.25f, .6f, kTileWhite, Stock::Folded);
    NyPart& cq = w.thing(C);
    for (int i = 0; i < 5; ++i) {    // tubs of cream cheese in ice, a slab of smoked fish on a board
        lathe(cq.of(K::Metal), C.at(-2.7f + .34f * (float)i, 1.0f, -.33f),
            { { .13f, 0 }, { .14f, .10f }, { .12f, .10f }, { .11f, .07f }, { 0, .075f } }, kChrome, 10);
        ball(cq.of(K::Plaster), C.at(-2.7f + .34f * (float)i, 1.075f, -.33f), Vec3(.105f, .04f, .105f),
            i == 1   ? Vec3(.62f, .40f, .34f)
            : i == 3 ? Vec3(.50f, .58f, .38f)
                     : kFoam,
            4, 8);
    }
    crate(cq.of(K::Softwood), C, -.75f, -.05f, 1.0f, 1.025f, -.46f, -.18f, kPine * 1.1f, 0);
    for (int i = 0; i < 7; ++i)
        block(cq.of(K::Plaster), C.at(-.66f + .085f * (float)i, 1.040f + .003f * (float)i, -.32f), C.r * .055f + kUp * .012f, kUp * .004f, C.n * .10f,
            Vec3(.68f, .27f, .14f) * (i & 1 ? 1.0f : .88f));
    for (int i = 0; i < 6; ++i)
        lathe(cq.of(K::Plaster), C.at(1.0f + .11f * (float)(i % 3), 1.0f + .12f * (float)(i / 3), -.16f),
            { { .035f, 0 }, { .045f, .115f }, { .036f, .115f }, { 0, .01f } }, kNavy * 3.0f, 8);
    serve(w, C, 1.6f, .85f, NyUse::Shop, 4, "Kettle & Ring Bagels");
    w.person(C, .6f, -1.0f, Act::Work, "slices a dozen without looking", true);
    w.person(C, -1.9f, -1.0f, Act::Work, "weighs out the lox", true);
    for (int i = 0; i < 3; ++i)
        w.person(w.free(3.2f - .15f * (float)(i % 2), 5.7f - 1.0f * (float)i, kToBack, kFoot), 0, 0, Act::Stand,
            i == 0   ? "is next, and has not decided"
            : i == 1 ? "stands in line with a paper"
                     : "stands in line half asleep",
            true);
    // The other wall: a ledge with stools, photographs of the first shop, the numbers.
    const Face L = w.wallAt(front, 3, 5.4f);
    crate(w.thing(L).of(K::Softwood), L, -2.3f, 2.3f, .98f, 1.03f, .0f, .36f, kPine * .9f, 0);
    solidOn(w.s, L, -2.3f, 2.3f, .9f, 1.03f, .0f, .36f);
    stoolRow(w, L, -2.2f, 2.2f, 5, .58f, kNavy * 2.5f);
    sit(w, turnedBack(shifted(L, -.88f, .58f)), 0, 0, "Eat it while it is warm");
    w.person(L, .88f, .62f, Act::Sit, "has cream cheese on a tie");
    pictures(w, L, -2.2f, 2.2f, 1.72f, 9, 4);
    signOver(w, L, 0, 2.35f, .17f, "NO, WE DO NOT TOAST", kPaper, kRed);
    NyPart& lq = w.thing(L);
    for (int i = 0; i < 3; ++i) {
        lathe(lq.of(K::Plaster), L.at(-1.7f + 1.5f * (float)i, 1.031f, .18f), { { .05f, 0 }, { .10f, .012f }, { 0, .010f } }, kTileWhite, 9);
        if (i != 1) ringOf(lq.of(K::Plaster), L.at(-1.7f + 1.5f * (float)i, 1.065f, .18f), kUp, .045f, .024f, kCrust, 8);
    }
    clockOn(w, w.wallOf(front, 2), w.x(front, 2, 5.2f), 2.85f, .24f);
    extinguisher(w, w.wallOf(front, 2), w.x(front, 2, .62f));
    for (float d : { 2.2f, 4.6f, 7.0f }) {
        dish(w, 3.0f, 3.5f, d, 46, kNavy * 3.0f, .8f);
        dish(w, 5.7f, 3.5f, d, 0, kNavy * 3.0f, .8f);
    }
    // ---- the bakery: the kettle, the boards, the ovens; warm as August
    const Face K1 = w.free(4.6f, 9.95f, kToFront, kFoot);
    NyPart& kq = w.thing(K1);
    lathe(kq.of(K::Metal), K1.o,
        { { .52f, 0 }, { .55f, .1f }, { .55f, .84f }, { .60f, .88f }, { .55f, .92f }, { .50f, .90f }, { .48f, .76f }, { 0, .76f } }, kSteel, 18);
    lathe(kq.of(K::Plaster), K1.o, { { .485f, .80f }, { 0, .805f } }, Vec3(.44f, .47f, .46f), 16);
    for (int i = 0; i < 11; ++i) {
        const float a = 2.4f * (float)i, r = .12f * std::sqrt((float)i);
        ringOf(kq.of(K::Plaster), K1.o + kUp * .81f + Vec3(std::sin(a) * r, 0, std::cos(a) * r), kUp, .05f, .026f, kDough, 7);
    }
    solidOn(w.s, K1, -.55f, .55f, 0, .92f, -.55f, .55f, Surface::Metal);
    rod(kq.of(K::Softwood), K1.at(.45f, .85f, .1f), K1.at(1.0f, 1.45f, -.2f), .014f, .014f, kPine, 6);
    w.moves(Mv::Steam, shifted(K1, 0, 0, .95f), .5f, 1.5f);
    w.person(K1, 0, -1.05f, Act::Work, "turns them in the kettle with a stick", true);
    const Face T = w.free(6.0f, 12.6f, kToFront, kFoot);    // the bench where they are rolled
    squareTable(w, T, 2.3f, 1.0f, kPine * 1.2f, 0);
    NyPart& tq = w.thing(T);
    facing(
        tq.of(K::Plaster), kUp, T.at(-1.0f, .754f, -.42f), T.at(.9f, .754f, -.42f), T.at(.9f, .754f, .40f), T.at(-1.0f, .754f, .40f), kFlour * .95f);
    for (int i = 0; i < 12; ++i)
        ringOf(tq.of(K::Plaster), T.at(-.85f + .17f * (float)(i % 6), .79f, -.25f + .2f * (float)(i / 6)), kUp, .05f, .026f,
            kDough * w.g.in(.95f, 1.05f), 7);
    for (int i = 0; i < 4; ++i)
        rod(tq.of(K::Plaster), T.at(.30f + .13f * (float)i, .78f, -.30f), T.at(.30f + .13f * (float)i, .78f, .02f), .024f, .022f, kDough, 7);
    ball(tq.of(K::Plaster), T.at(.45f, .84f, .26f), Vec3(.24f, .10f, .15f), kDough, 5, 10);
    w.person(T, -.4f, .85f, Act::Work, "rolls, joins, drops, rolls");
    w.person(T, .5f, -.85f, Act::Work, "cuts dough by eye", true);
    deckOven(w, w.wallAt(bakery, 1, 15.8f), 1.15f, 3, kChrome * .9f);
    deckOven(w, w.wallAt(bakery, 1, 13.2f), .0f + .95f, 3, kChrome * .9f);
    w.person(w.wallAt(bakery, 1, 15.8f), 0, 1.75f, Act::Work, "pulls a board from the oven");
    mixer(w, shifted(w.wallAt(bakery, 3, 10.2f), 0, .40f));
    flourSacks(w, w.wallAt(bakery, 3, 12.6f), 12);
    flourSacks(w, w.wallAt(bakery, 3, 14.5f), 8);
    rackOfTrays(w, w.free(2.9f, 16.0f, kToFront, kFoot), true);
    rackOfTrays(w, w.free(3.9f, 16.0f, kToFront, kFoot), true);
    rackOfTrays(w, w.free(6.6f, 17.9f, kToFront, kFoot), false);
    sinkUnit(w, w.wallAt(bakery, 2, 4.4f), -1.0f, 1.0f, kSteel);
    look(w, w.wallAt(bakery, 1, 15.8f), .2f, 1.7f, "The ovens: lit in 1919, never cold since");
    for (float d : { 10.6f, 13.4f, 16.4f }) tubes(w, 3.9f, 3.5f, d, 1.4f, true, 60);
    bulkhead(w, w.outer(v, 2), w.on(v, 2, 1.6f), 2.75f, 40);
    dustbins(w, w.free(4.6f, 19.05f, kToBack), 2);
    w.label("Kettle & Ring Bagels", 4, 4);
}

// ================================== Salvo's ==================================
void pizzeria(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Pizza);
    const float W = plan.w;
    const int v = w.volume({ 0, W, 0, 9.8f, .10f, 18.9f }, K::Brick, kBrick, .9f);
    Finish room = finish(Vec3(.56f, .42f, .25f), 1.1f, Vec3(.26f, .06f, .035f), Ground::Checks, kTileWhite * .8f, Vec3(.34f, .05f, .035f));
    room.grain = .42f;
    room.ceiling = Vec3(.52f, .46f, .36f);
    Finish cellar_ = finish(kTileWhite * .9f, 1.5f, kTileWhite, Ground::Tiles, kSlate * 1.8f, Vec3());
    cellar_.dress.dadoSkin = K::Stone;
    const float u0 = .28f, u1 = W - .28f;
    const int hall = w.space({ u0, u1, kFoot, 3.5f, .42f, 13.6f }, room, "Salvo's Coal Oven", .2f, .5f);
    const int back = w.space({ u0, u1, kFoot, 3.1f, 13.9f, 18.5f }, cellar_, "Salvo's prep room", .2f, .7f);
    w.leafed(hall, 2, 1.1f, 2.3f, Vec3(.26f, .06f, .035f));
    w.door(back, 2, 7.4f, 8.6f, 2.2f, kSlate, .08f);
    Front t{ "SALVO COAL OVEN PIZZA", Vec3(.30f, .05f, .035f), kWhitewash * .95f, Vec3(.38f, .05f, .03f), 4.35f, 5.65f };
    t.awning = 2;
    t.clothA = Vec3(.06f, .22f, .10f);
    t.clothB = kPaper;
    t.pane = "WHOLE PIES ONLY";
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.9f, 2.95f, 2, 4, 1.0f, Head::Brow, kLimeDark, kWhitewash);
    w.raise();
    neon(w, facingTo(w.h.at(2.0f, 0, .60f), plan.in * -1.0f), 0, 2.0f, .22f, "PIZZA", 0, Vec3(1, .14f, .06f));
    neon(w, facingTo(w.h.at(7.9f, 0, .60f), plan.in * -1.0f), 0, 2.0f, .16f, "OPEN LATE", 0, Vec3(.2f, 1.0f, .35f));

    // ---- the oven at the back on the right: white tile, a black iron mouth, the coal
    const Face O = w.wallAt(hall, 2, 7.6f);
    NyPart& oq = w.thing(O);
    Mesh& tile_ = oq.of(K::Stone);
    const Arch mouth{ 0, .48f, .98f, 1.22f, .22f };
    crate(tile_, O, -2.0f, 2.0f, 0, .98f, 0, 1.75f, kTileWhite, kNoFoot);
    const Face OF = shifted(O, 0, 1.75f);
    archWall(tile_, OF, -2.0f, 2.0f, 2.55f, mouth, 0, .9f, kTileWhite * .98f, 14);
    crate(tile_, O, -2.0f, 2.0f, 2.55f, 2.62f, 0, 1.78f, kTileWhite * .8f, 0);
    for (float s : { -1.0f, 1.0f }) {
        const Face e = facingTo(O.at(s * 2.0f, 0, .875f), O.r * s);
        panel(tile_, e, -.875f, .875f, .98f, 2.55f, 0, kTileWhite * .94f);
    }
    archRing(oq.of(K::Enamel), OF, mouth, .10f, 0, .05f, kBlack * 1.4f, 14);
    crate(oq.of(K::Enamel), OF, -.60f, .60f, .90f, .98f, 0, .28f, kBlack * 1.4f, 0);
    panel(oq.of(K::Brick), OF, -.48f, .48f, .98f, 1.44f, -.9f, kBrickDark * .5f);
    facing(
        oq.of(K::Brick), kUp, OF.at(-.48f, .985f, -.9f), OF.at(.48f, .985f, -.9f), OF.at(.48f, .985f, 0), OF.at(-.48f, .985f, 0), kBrickDark * .8f);
    for (int i = 0; i < 14; ++i) {
        const float a = 2.4f * (float)i;
        ball(i % 3 ? oq.glow : oq.of(K::Stone),
            OF.at(
                -.26f + .055f * std::sin(a) * std::sqrt((float)i), 1.03f + .012f * (float)(i % 4), -.62f + .05f * std::cos(a) * std::sqrt((float)i)),
            Vec3(.05f, .04f, .05f), i % 3 ? Vec3(1.0f, .30f, .05f) : kSlate * .5f, 3, 5);
    }
    pie(oq, OF.at(.16f, .99f, -.45f), .22f, 0, 5);
    w.h.lamp(OF.at(0, 1.15f, .45f), 42, 5.5f, Vec3(1.0f, .46f, .16f));
    written(oq.of(K::Metal), OF, 0, 2.05f, .24f, 3.0f, "SALVO 1924", .010f, Vec3(.38f, .05f, .03f));
    for (float y : { 1.72f, 2.42f }) panel(tile_, OF, -1.98f, 1.98f, y, y + .06f, .006f, Vec3(.06f, .24f, .11f));
    solidOn(w.s, O, -2.0f, 2.0f, 0, 2.62f, 0, 1.75f, Surface::Stone);
    for (int i = 0; i < 2; ++i) {    // peels against the tile
        const Vec3 a = OF.at(1.15f + .28f * (float)i, .02f, .25f), b = OF.at(1.15f + .28f * (float)i, 2.15f, .04f), d = normalize(b - a);
        rod(oq.of(K::Softwood), a, b - d * .45f, .015f, .015f, kPine, 6);
        block(oq.of(K::Softwood), b - d * .22f, OF.r * .17f, d * .23f, normalize(cross(OF.r, d)) * .008f, kPine * 1.1f);
    }
    // ---- the marble in front of it
    const Face M = w.free(6.6f, 9.7f, kToFront, kFoot);
    buffet(w, M, -1.6f, 1.6f, .94f, .75f, K::Marble, kTileWhite * .95f, kMarble, 4);
    NyPart& mq = w.thing(M);
    pie(mq, M.at(-1.0f, .945f, -.36f), .23f, 0, 1);
    lathe(mq.of(K::Plaster), M.at(-.35f, .942f, -.36f), { { .21f, 0 }, { .21f, .012f }, { 0, .014f } }, kDough, 14);
    for (int i = 0; i < 6; ++i)
        ball(mq.of(K::Plaster), M.at(.25f + .17f * (float)(i % 3), .985f, -.52f + .20f * (float)(i / 3)), Vec3(.075f, .045f, .075f),
            kDough * w.g.in(.95f, 1.06f), 4, 8);
    for (int i = 0; i < 3; ++i) {
        lathe(mq.of(K::Brushed), M.at(1.0f + .20f * (float)i, .94f, -.22f), { { .07f, 0 }, { .085f, .10f }, { .07f, .10f }, { 0, .07f } }, kSteel, 9);
        ball(mq.of(K::Plaster), M.at(1.0f + .20f * (float)i, 1.015f, -.22f), Vec3(.065f, .025f, .065f),
            i == 0   ? kSauce
            : i == 1 ? kFoam
                     : Vec3(.06f, .24f, .05f),
            3, 7);
    }
    w.person(M, -.4f, -1.15f, Act::Work, "throws the dough and catches it", true);
    w.person(M, 1.0f, -1.25f, Act::Work, "watches the oven the way others watch the sea", true);
    look(w, M, -.9f, .8f, "The marble: every pie since 1924");
    // ---- the till by the door, with boxes to the ceiling
    const Face T = w.free(8.1f, 1.95f, kToLeft, kFoot);
    counterTop(w, T, -.85f, .85f, 1.0f, .5f, K::Varnished, Vec3(.26f, .06f, .035f), kWalnut);
    serve(w, T, -.2f, .85f, NyUse::Shop, 2, "Salvo's Coal Oven");
    w.person(T, 0, -.75f, Act::Work, "answers two telephones", true);
    NyPart& xq = w.thing(w.wallAt(hall, 1, 3.6f));
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 22; ++i) {
            const Face f = w.wallAt(hall, 1, 3.4f + .48f * (float)k);
            const float j = w.g.in(-.012f, .012f);
            crate(xq.of(K::Plaster), f, -.22f + j, .22f + j, .02f + .052f * (float)i, .068f + .052f * (float)i, .03f, .47f,
                i % 2 ? kPaper : kPaper * .85f, 0);
        }
    solidOn(w.s, w.wallAt(hall, 1, 3.64f), -.48f, .48f, 0, 1.16f, .02f, .48f);
    // ---- tables: checked cloths, straw bottles with candles, a pie on every other one
    struct Sat {
        float u, v, turn;
        int gone;
    };
    static const Sat at[] = { { 1.35f, 2.4f, kToFront, 3 }, { 1.35f, 4.7f, kToFront, 0 }, { 1.35f, 7.0f, kToFront, 6 }, { 1.35f, 9.3f, kToFront, 0 },
        { 3.55f, 5.8f, kToRight, 1 }, { 3.55f, 8.6f, kToRight, 0 }, { 6.0f, 4.6f, kToRight, 5 }, { 8.2f, 6.2f, kToRight, 2 },
        { 6.0f, 7.4f, kToRight, 0 } };
    int n = 0;
    for (const Sat& s : at) {
        const Face f = w.free(s.u, s.v, s.turn, kFoot);
        squareTable(w, f, .95f, .85f, kPine * .6f, 0);
        NyPart& q = w.thing(f);
        for (int i = 0; i < 8; ++i)
            for (int k = 0; k < 8; ++k) {    // the cloth, and its hem on the two long sides
                const float x = -.52f + .13f * (float)i, d = -.48f + .12f * (float)k;
                facing(q.of(K::Plaster), kUp, f.at(x, .757f, d), f.at(x + .13f, .757f, d), f.at(x + .13f, .757f, d + .12f), f.at(x, .757f, d + .12f),
                    (i + k) & 1 ? kPaper : Vec3(.50f, .05f, .035f));
            }
        for (float z : { -1.0f, 1.0f })
            for (int i = 0; i < 8; ++i) {
                const float x = -.52f + .13f * (float)i;
                facing(q.of(K::Plaster), f.n * z, f.at(x, .56f, .485f * z), f.at(x + .13f, .56f, .485f * z), f.at(x + .13f, .757f, .48f * z),
                    f.at(x, .757f, .48f * z), i & 1 ? kPaper * .9f : Vec3(.45f, .045f, .03f));
            }
        lathe(q.of(K::Metal), f.at(.36f, .758f, -.30f), { { .05f, 0 }, { .065f, .06f }, { .05f, .13f }, { .016f, .17f }, { .015f, .24f } },
            n % 2 ? kMustard * .8f : Vec3(.05f, .12f, .05f), 9);
        rod(q.of(K::Paper), f.at(.36f, .99f, -.30f), f.at(.36f, 1.07f, -.30f), .011f, .010f, kPaper, 6);
        ball(q.glow, f.at(.36f, 1.095f, -.30f), Vec3(.008f, .018f, .008f), Vec3(1, .62f, .22f), 3, 5);
        if (n % 2 == 0 || s.gone) {
            lathe(q.of(K::Metal), f.at(-.08f, .757f, 0),
                { { .09f, 0 }, { .02f, .02f }, { .02f, .11f }, { .24f, .12f }, { .24f, .128f }, { 0, .128f } }, kSteel, 14);
            pie(q, f.at(-.08f, .886f, 0), .22f, s.gone, 10u + (uint32_t)n);
        }
        for (float z : { -1.0f, 1.0f }) {
            const Face c = facingTo(f.at(0, 0, z * .72f), f.n * -z);
            chair(q, c, Seat::Slat, kWalnut * 1.5f);
            if (n < 3 || n == 6 || n == 7) w.person(c, 0, 0, Act::Sit, z > 0 ? "folds a slice down the middle" : "burns the roof of the mouth", true);
        }
        ++n;
    }
    sit(w, facingTo(w.h.at(3.55f, kFoot, 8.6f) - w.s.plan.r * .72f, w.s.plan.r), 0, 0, "A table at Salvo's");
    w.person(w.free(4.8f, 6.6f, kToLeft, kFoot), 0, 0, Act::Work, "carries a pie over everybody's heads", true);
    // ---- the walls: everyone who ever ate here, a map of a bay, a shelf of tins
    const Face L = w.wallAt(hall, 3, 6.5f);
    pictures(w, L, -5.5f, -1.4f, 1.85f, 11, 21);
    pictures(w, L, 1.4f, 5.5f, 1.85f, 11, 22);
    painting(w.h, L, 0, 1.42f, 1.9f, 1.15f, Picture::Harbour, kGold);
    pictures(w, w.wallAt(hall, 1, 6.9f), -1.9f, 1.9f, 1.95f, 9, 23);
    menu(w, w.wallAt(hall, 1, 1.75f), 0, 1.55f, 1.7f, 1.2f, "PIES", kSlate, kPaper);
    const Face S = w.wallAt(hall, 2, 3.6f);
    crate(w.thing(S).of(K::Varnished), S, -1.0f, 1.0f, 2.5f, 2.54f, 0, .28f, kWalnut, 0);
    nyshop::Pen sp = w.pen(S);
    nyshop::goods(sp, w.g, Stock::Cans, -.98f, .98f, 2.54f, .26f, .22f, .34f);
    hangCoats(w, S, -.8f, .8f, 5);
    for (float d : { 2.4f, 5.8f, 9.2f })
        for (float u : { 1.35f, 6.0f }) {
            lathe(w.h.things.at(w.h.at(u, 3, d)).of(K::Plaster), w.h.at(u, 2.42f, d), { { .24f, 0 }, { .14f, .14f }, { .05f, .20f } },
                u < 2 ? Vec3(.40f, .05f, .03f) : Vec3(.06f, .24f, .11f), 14);
            globe(w, u, 3.5f, d, .07f, 38, 1.05f);
        }
    ceilingFan(w, 3.7f, 3.5f, 4.0f, .65f);
    ceilingFan(w, 3.7f, 3.5f, 9.6f, .65f);
    // ---- the prep room: tomatoes, cheeses hung from a pole, a table for the family
    shelving(w, w.wallAt(back, 1, 16.2f), -1.9f, 1.9f, 2.1f, .40f, 5, Stock::Cans, Stock::Jars, kSteel, K::Brushed);
    sinkUnit(w, w.wallAt(back, 3, 16.9f), -1.1f, 1.1f, kSteel);
    fridge(w, w.wallAt(back, 2, 2.2f), 0, kChrome);
    squareTable(w, w.free(4.7f, 16.4f, kToFront, kFoot), 1.9f, .9f, kPine, 6);
    for (float x : { 3.7f, 5.7f }) chair(w.h.thing(x, 16.4f), w.free(x, 16.4f, x < 5 ? kToRight : kToLeft, kFoot), Seat::Slat, kOak);
    w.person(w.free(5.72f, 16.4f, kToLeft, kFoot), 0, 0, Act::Sit, "does the accounts in pencil", true);
    w.person(w.wallAt(back, 3, 16.9f), 0, .9f, Act::Work, "crushes tomatoes by hand");
    rod(w.h.thing(4, 14.6f).of(K::Softwood), w.h.at(2.6f, 2.62f, 14.5f), w.h.at(7.6f, 2.62f, 14.5f), .02f, .02f, kPine, 6);
    for (int i = 0; i < 11; ++i) {
        const float u = 2.9f + .44f * (float)i, l = .10f + .06f * (float)(i % 3);
        rod(w.h.thing(u, 14.5f).of(K::Paper), w.h.at(u, 2.62f - l, 14.5f), w.h.at(u, 2.62f, 14.5f), .004f, .004f, kPaper, 3);
        if (i % 3 == 2)
            rod(w.h.thing(u, 14.5f).of(K::Plaster), w.h.at(u, 2.62f - l - .42f, 14.5f), w.h.at(u, 2.62f - l, 14.5f), .035f, .03f,
                Vec3(.34f, .07f, .05f), 8);
        else ball(w.h.thing(u, 14.5f).of(K::Plaster), w.h.at(u, 2.62f - l - .14f, 14.5f), Vec3(.085f, .13f, .085f), kCheese * 1.1f, 5, 8);
    }
    // Dough proving in its boxes, flour, the second mixer, basil in tins and a crate table of tomatoes.
    for (int s = 0; s < 3; ++s) {
        const Face f = shifted(w.wallAt(back, 2, 4.0f + .72f * (float)s), 0, .36f);
        NyPart& q = w.thing(f);
        const int high = 6 - s;
        for (int k = 0; k < high; ++k) {
            const float y = .10f + .135f * (float)k;
            crate(q.of(K::Paper), f, -.32f, .32f, y, y + .125f, -.26f, .26f, (k + s) % 3 ? kPaper * .85f : kMustard * .8f, 0);
            if (k + 1 < high) continue;
            for (int i = 0; i < 6; ++i)
                ball(q.of(K::Plaster), f.at(-.20f + .20f * (float)(i % 3), y + .115f, -.12f + .24f * (float)(i / 3)), Vec3(.082f, .045f, .082f),
                    kDough * w.g.in(.95f, 1.06f), 4, 8);
        }
        for (float x : { -.25f, .25f }) ball(q.of(K::Enamel), f.at(x, .05f, .18f), Vec3(.03f, .05f, .05f), kBlack, 3, 6);
        solidOn(w.s, f, -.32f, .32f, 0, .10f + .135f * (float)high, -.26f, .26f, Surface::Wood);
    }
    flourSacks(w, w.wallAt(back, 3, 14.9f), 8);
    const Face B = w.free(2.75f, 16.5f, kToFront, kFoot);
    for (int k = 0; k < 6; ++k) {    // plum tomatoes, straight off the lorry
        const Face c = shifted(B, -.34f + .68f * (float)(k % 2), 0, .30f * (float)(k / 2));
        NyPart& q = w.thing(c);
        crate(q.of(K::Softwood), c, -.32f, .32f, .01f, .28f, -.24f, .24f, kPine * w.g.in(.8f, 1.1f), 0);
        panel(q.of(K::Moulded), c, -.20f, .20f, .08f, .21f, .245f, k % 2 ? kRed * .9f : Vec3(.07f, .23f, .13f));
        if (k < 4) continue;
        for (int i = 0; i < 20; ++i)
            ball(q.of(K::Plaster),
                c.at(-.25f + .125f * (float)(i % 5) + w.g.in(-.015f, .015f), .27f + w.g.in(0, .02f), -.17f + .115f * (float)(i / 5)),
                Vec3(.055f, .042f, .046f), i % 7 == 3 ? Vec3(.52f, .22f, .04f) : kSauce, 4, 6);
    }
    solidOn(w.s, B, -.66f, .66f, 0, .90f, -.24f, .24f);
    look(w, B, 0, .75f, "Plum tomatoes, still warm from the lorry");
    tubes(w, 4.8f, 3.1f, 16.8f, 1.4f, true, 70);
    // Out at the back: the coal, in a bin, under a lamp.
    bulkhead(w, w.outer(v, 2), w.on(v, 2, 8.0f), 2.75f, 40);
    w.label("Salvo's Coal Oven", 5, 5);
}
}}    // namespace pm::kingsin
