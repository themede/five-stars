// KingsInTrade.cpp - Tully's, where there is one of everything and only Tully knows
// where, and Harrow & Son, where other people's things wait behind a grille.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kGreenPaint(.05f, .16f, .09f), kZinc(.36f, .38f, .39f),
    kEnamel[6] = { { .52f, .06f, .04f }, { .05f, .16f, .40f }, { .06f, .26f, .13f }, { .66f, .44f, .06f }, { .60f, .58f, .52f },
        { .30f, .30f, .32f } };

// The wall of drawers, each with a sample of what is in it wired to the front.
void nailDrawers(House& w, const Face& f, float x0, float x1, float y0, int rows) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    const int n = (int)((x1 - x0) / .23f);
    const float s = (x1 - x0) / (float)n;
    crate(q.of(K::Planks), f, x0, x1, y0, y0 + .19f * (float)rows + .02f, .0f, .30f, kOldWood, 0);
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < n; ++i) {
            const float x = x0 + s * ((float)i + .5f), y = y0 + .105f + .19f * (float)r;
            const bool open = (i * 7 + r * 11) % 29 == 3;
            crate(q.of(K::Wood), f, x - .5f * s + .008f, x + .5f * s - .008f, y - .085f, y + .085f, .30f, open ? .42f : .312f,
                kPine * (.62f + .10f * (float)((i * 3 + r) % 4)), 0);
            const float d = open ? .42f : .312f;
            lathe(q.of(K::Bronze), f.at(x, y - .055f, d), { { .016f, 0 }, { .018f, .02f }, { 0, .022f } }, kBrass, 5);
            crate(q.of(K::Paper), f, x - .055f, x + .055f, y + .035f, y + .068f, d, d + .004f, kPaper, 0);
            switch ((i + r * 5) % 4) {
            case 0: rod(q.of(K::Metal), f.at(x - .04f, y, d + .006f), f.at(x + .04f, y, d + .006f), .005f, .003f, kZinc, 4); break;
            case 1: rod(q.of(K::Metal), f.at(x, y, d), f.at(x, y, d + .012f), .018f, .018f, kZinc, 6); break;
            case 2: crate(q.of(K::Metal), f, x - .03f, x + .03f, y - .012f, y + .016f, d, d + .008f, kBrass, 0); break;
            default:
                rod(q.of(K::Ironwork), f.at(x - .02f, y - .01f, d + .008f), f.at(x + .03f, y + .015f, d + .008f), .008f, .008f, kIron * 2, 5);
                break;
            }
        }
    solidOn(w.s, f, x0, x1, 0, y0 + .19f * (float)rows, 0, .32f);
}
// Tools on a painted board, each over its own outline.
void toolWall(House& w, const Face& f, float x0, float x1, float y0, float y1) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &m = q.of(K::Metal), &o = q.of(K::Wood);
    upright(w, f, x0, x1, y0, y1, kMustard * .9f, K::Wood);
    const int nx = (int)((x1 - x0) / .34f), ny = (int)((y1 - y0) / .48f);
    for (int k = 0; k < nx * ny; ++k) {
        const float x = lerpf(x0, x1, ((float)(k % nx) + .5f) / (float)nx), y = lerpf(y0, y1, ((float)(k / nx) + .5f) / (float)ny), d = .055f;
        const Vec3 grip = kEnamel[(k * 5 + k / nx) % 6];
        switch ((k * 3 + k / nx * 2) % 8) {
        case 0:
            rod(o, f.at(x, y - .19f, d), f.at(x, y + .12f, d), .014f, .012f, kPine, 6);
            crate(m, f, x - .07f, x + .05f, y + .12f, y + .16f, d - .018f, d + .018f, kSteel * .8f, 0);
            break;    // hammer
        case 1:
            facing(
                m, f.n, f.at(x - .05f, y + .10f, d), f.at(x + .07f, y + .10f, d), f.at(x + .035f, y - .20f, d), f.at(x - .01f, y - .20f, d), kSteel);
            crate(o, f, x - .07f, x + .08f, y + .10f, y + .20f, d - .015f, d + .015f, kOak * 1.6f, 0);
            break;    // saw
        case 2:
            rod(m, f.at(x, y - .15f, d), f.at(x, y + .10f, d), .012f, .012f, kSteel, 6);
            lathe(m, f.at(x, y + .10f, d - .012f), { { .035f, 0 }, { .035f, .024f }, { 0, .024f } }, kSteel, 6);
            break;    // spanner
        case 3:
            rod(o, f.at(x, y + .04f, d), f.at(x, y + .15f, d), .018f, .016f, grip, 7);
            rod(m, f.at(x, y - .15f, d), f.at(x, y + .04f, d), .006f, .006f, kChrome, 5);
            break;    // screwdriver
        case 4:
            for (float s : { -1.0f, 1.0f }) {
                beam(m, f.at(x + s * .012f, y + .12f, d), f.at(x - s * .008f, y + .02f, d + s * .003f), .009f, kSteel);
                beam(m, f.at(x - s * .008f, y + .02f, d + s * .003f), f.at(x + s * .045f, y - .16f, d), .010f, grip);
            }
            break;    // pliers
        case 5:
            crate(o, f, x - .025f, x + .025f, y - .17f, y + .17f, d - .012f, d + .012f, grip, 0);
            for (float s : { -.08f, .08f })
                crate(m, f, x - .012f, x + .012f, y + s - .02f, y + s + .02f, d + .012f, d + .015f, Vec3(.44f, .62f, .16f), 0);
            break;    // level
        case 6:
            crate(m, f, x - .02f, x + .02f, y - .16f, y + .16f, d - .008f, d, kSteel, 0);
            crate(m, f, x - .02f, x + .14f, y - .16f, y - .12f, d - .008f, d, kSteel, 0);
            break;    // square
        default:
            rod(m, f.at(x - .10f, y, d), f.at(x + .10f, y, d), .012f, .012f, kSteel, 6);
            rod(o, f.at(x - .10f, y, d), f.at(x - .10f, y + .10f, d), .016f, .014f, grip, 6);
            rod(o, f.at(x + .10f, y, d), f.at(x + .10f, y + .10f, d), .016f, .014f, grip, 6);
            break;    // drawknife
        }
        rod(m, f.at(x, y + .19f, .035f), f.at(x, y + .19f, .07f), .004f, .004f, kIron, 4);
    }
}
void ropeReels(House& w, const Face& f, float x0, float x1, float y, int n) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    rod(q.of(K::Ironwork), f.at(x0, y, .30f), f.at(x1, y, .30f), .016f, .016f, kIron, 6);
    for (float x : { x0, x1 }) beam(q.of(K::Ironwork), f.at(x, y, 0), f.at(x, y, .32f), .018f, kIron);
    static const Vec3 cord[5] = { { .50f, .40f, .24f }, { .62f, .60f, .54f }, { .08f, .22f, .46f }, { .60f, .30f, .04f }, { .30f, .32f, .33f } };
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, ((float)i + .08f) / (float)n), b = lerpf(x0, x1, ((float)i + .92f) / (float)n),
                    r = .15f + .03f * (float)(i % 3);
        for (float x : { a, b }) rod(q.of(K::Softwood), f.at(x - .008f, y, .30f), f.at(x + .008f, y, .30f), .23f, .23f, kPine * .9f, 14);
        rod(q.of(K::Plaster), f.at(a + .01f, y, .30f), f.at(b - .01f, y, .30f), r, r, cord[i % 5], 12);
        rod(q.of(K::Plaster), f.at(.5f * (a + b), y, .30f + r), f.at(.5f * (a + b) + .02f, y - .55f - .12f * (float)(i % 3), .30f + r), .009f, .009f,
            cord[i % 5], 5);
    }
}
void ladderOn(NyPart& q, const Vec3& a, const Vec3& b, const Vec3& side, int rungs, const Vec3& col) {
    for (float s : { -.20f, .20f }) beam(q.of(K::Wood), a + side * s, b + side * s, .022f, col);
    for (int i = 0; i < rungs; ++i) {
        const Vec3 c = a + (b - a) * (((float)i + .5f) / (float)rungs);
        rod(q.of(K::Wood), c - side * .20f, c + side * .20f, .013f, .013f, col * .9f, 5);
    }
}
// ---- things in pawn
void trumpet(NyPart& q, const Face& f, float x, float y, float d) {
    Mesh& m = q.of(K::Metal);
    rod(m, f.at(x - .22f, y, d), f.at(x + .10f, y, d), .010f, .012f, kBrass, 6);
    rod(m, f.at(x + .10f, y, d), f.at(x + .24f, y, d), .012f, .060f, kBrass * 1.1f, 11);
    rod(m, f.at(x - .12f, y - .07f, d), f.at(x + .08f, y - .07f, d), .010f, .010f, kBrass, 6);
    for (int i = 0; i < 3; ++i)
        rod(m, f.at(x - .06f + .04f * (float)i, y - .09f, d), f.at(x - .06f + .04f * (float)i, y + .05f, d), .012f, .012f, kGold, 6);
}
void accordion(NyPart& q, const Face& f, float x, float y, float d) {
    for (float s : { -1.0f, 1.0f })
        crate(q.of(K::Wood), f, x + s * .16f - .05f, x + s * .16f + .05f, y, y + .36f, d - .09f, d + .09f,
            s > 0 ? Vec3(.46f, .05f, .05f) : Vec3(.40f, .045f, .045f), 0);
    for (int i = 0; i < 6; ++i)
        crate(q.of(K::Plaster), f, x - .108f + .036f * (float)i, x - .080f + .036f * (float)i, y + .02f, y + .34f, d - .075f - .01f * (float)(i % 2),
            d + .075f + .01f * (float)(i % 2), i % 2 ? kBlack * 1.6f : kCream * .8f, 0);
    for (int i = 0; i < 9; ++i)
        crate(q.of(K::Paper), f, x + .15f, x + .19f, y + .03f + .033f * (float)i, y + .058f + .033f * (float)i, d + .09f, d + .10f, kPaper, 0);
}
void sewing(NyPart& q, const Face& f, float x, float y, float d) {
    Mesh& m = q.of(K::Metal);
    crate(q.of(K::Varnished), f, x - .22f, x + .22f, y, y + .05f, d - .10f, d + .10f, kWalnut * 1.8f, 0);
    crate(m, f, x + .10f, x + .18f, y + .05f, y + .27f, d - .045f, d + .045f, kBlack * 1.3f, 0);
    crate(m, f, x - .17f, x + .18f, y + .22f, y + .29f, d - .035f, d + .035f, kBlack * 1.3f, 0);
    crate(m, f, x - .18f, x - .12f, y + .10f, y + .28f, d - .03f, d + .03f, kBlack * 1.3f, 0);
    rod(m, f.at(x - .15f, y + .05f, d), f.at(x - .15f, y + .10f, d), .005f, .005f, kChrome, 4);
    rod(m, f.at(x + .19f, y + .22f, d), f.at(x + .22f, y + .22f, d), .07f, .07f, kSteel, 12);
    panel(m, f, x - .08f, x + .06f, y + .245f, y + .265f, d + .039f, kGold);
}
void clockTall(House& w, const Face& f, const Vec3& wood) {
    NyPart& q = w.thing(f);
    crate(q.of(K::Wood), f, -.24f, .24f, 0, .50f, .01f, .32f, wood, 0);
    crate(q.of(K::Wood), f, -.19f, .19f, .50f, 1.45f, .03f, .28f, wood * 1.15f, 0);
    crate(q.of(K::Wood), f, -.25f, .25f, 1.45f, 1.98f, .01f, .33f, wood, 0);
    for (float s : { -1.0f, 1.0f })
        block(q.of(K::Wood), f.at(s * .113f, 2.03f, .17f), f.r * .13f + kUp * (.05f * -s), kUp * .02f, f.n * (s > 0 ? .16f : .152f), wood * 1.2f);
    dial(q.of(K::Bronze), q.glow, f.at(0, 1.71f, .335f), f.r, f.n, .19f, kBrass);
    panel(q.of(K::Moulded), f, -.13f, .13f, .58f, 1.36f, .283f, kBlack);
    w.moves(Mv::Pendulum, shifted(f, 0, .295f, 1.30f), .52f, 2.0f, w.g.f());
    solidOn(w.s, f, -.25f, .25f, 0, 2.05f, 0, .33f);
}
}

// ================================== Tully ====================================
void hardware(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Hardware);
    const float W = plan.w, u0 = .28f, u1 = W - .28f;
    const int v = w.volume({ 0, W, 0, 9.8f, .10f, 18.9f }, K::Brick, kBrick * .9f, .9f);
    Finish shop = finish(Vec3(.50f, .47f, .36f), 0, kOak, Ground::Boards, kOldWood * 1.3f, kOldWood);
    shop.dress.crown = .2f;
    shop.ceiling = Vec3(.46f, .43f, .35f);
    Finish yard = finish(kConcrete, 0, kOak, Ground::Plain, Vec3(.30f, .28f, .25f), Vec3());
    yard.dress.crown = 0;
    const int hall = w.space({ u0, u1, kFoot, 3.5f, .42f, 13.4f }, shop, "Tully Hardware", .2f, .6f);
    const int store = w.space({ u0, u1, kFoot, 3.4f, 13.7f, 18.5f }, yard, "Tully's timber and keys", .16f, .6f);
    w.door(hall, 2, 3.9f, 5.4f, 2.4f, kGreenPaint, .08f);
    Front t{ "TULLY HARDWARE", kGreenPaint, Vec3(.58f, .40f, .06f), kBlack, 3.95f, 5.35f };
    t.awning = 1;
    t.clothA = kGreenPaint * 1.5f;
    t.pane = "IF WE HAVE NOT GOT IT YOU DO NOT NEED IT";
    t.cols = 2;
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.95f, 2.9f, 2, 4, .95f, Head::Flat, kLime, kGreenPaint * 1.2f);
    w.raise();
    // Outside: brooms in a barrel, dustbins nobody has thrown anything in, a sledge.
    const Face S = w.outer(v, 0);
    for (int i = 0; i < 3; ++i)
        lathe(w.h.form(1.2f, 0).of(K::Metal), S.at(1.0f, .16f * (float)i, .45f),
            { { .20f, 0 }, { .25f, .52f }, { .26f, .54f }, { .23f, .54f }, { .20f, .30f }, { 0, .30f } }, kZinc * (1.0f + .06f * (float)i), 12);
    solidOn(w.s, S, .75f, 1.25f, 0, .88f, .2f, .7f, Surface::ThinMetal);
    barrel(w, shifted(S, W - 1.1f, .45f), .24f, .62f, kOldWood * 1.4f);
    for (int i = 0; i < 6; ++i) {
        const float a = 1.05f * (float)i;
        const Vec3 b = S.at(W - 1.1f + .08f * std::sin(a), .35f, .45f + .08f * std::cos(a)),
                   e = b + Vec3(.10f * std::sin(a), 1.10f, .10f * std::cos(a));
        rod(w.h.form(W - 1, 0).of(K::Wood), b, e, .012f, .012f, kEnamel[i], 5);
        block(w.h.form(W - 1, 0).of(K::Plaster), e + kUp * .08f, S.r * .13f, kUp * .09f, S.n * .025f, Vec3(.52f, .40f, .18f));
    }

    // ---- right: the counter, and the hundred and fifty drawers behind it
    const Face C = w.free(u1 - 1.75f, 5.4f, kToLeft, kFoot);
    counterTop(w, C, -2.7f, 2.7f, 1.02f, .62f, K::Planks, kOldWood * 1.4f, kOldWood * 1.1f);
    const Face B = w.wallAt(hall, 1, 5.4f);
    nailDrawers(w, B, -2.9f, 2.9f, .10f, 9);
    shelving(w, shifted(B, 0, 0, 1.86f), -2.9f, 2.9f, 1.05f, .28f, 2, Stock::Cans, Stock::Packs, kOldWood * 1.4f);
    out.solids.pop_back();    // nobody is up there
    ladderOn(w.thing(B), B.at(1.7f, 0, .95f), B.at(1.7f, 2.95f, .36f), B.r, 9, kPine);
    NyPart& cq = w.thing(C);
    lathe(cq.of(K::Metal), C.at(-1.9f, 1.02f, -.30f),
        { { .16f, 0 }, { .17f, .05f }, { .05f, .07f }, { .04f, .24f }, { .20f, .27f }, { .21f, .33f }, { .19f, .33f }, { 0, .28f } }, kZinc,
        13);    // the scale for nails
    ball(cq.of(K::Ironwork), C.at(-1.9f, 1.32f, -.30f), Vec3(.13f, .05f, .13f), kIron * 2, 4, 9);
    crate(cq.of(K::Metal), C, -1.1f, -.72f, 1.02f, 1.32f, -.46f, -.18f, kEnamel[0], 0);    // the key machine
    rod(cq.of(K::Brushed), C.at(-.72f, 1.18f, -.32f), C.at(-.60f, 1.18f, -.32f), .07f, .07f, kSteel, 12);
    for (int i = 0; i < 40; ++i) {
        const Vec3 k = C.at(-1.55f + .16f * (float)(i % 20) - .0f, .80f - .20f * (float)(i / 20), .045f);
        rod(cq.of(K::Brushed), k, k - kUp * .05f, .004f, .004f, i % 3 ? kBrass : kSteel, 4);
        rod(cq.of(K::Brushed), k + kUp * .012f - C.n * .002f, k + kUp * .012f + C.n * .003f, .014f, .014f, i % 3 ? kBrass : kSteel, 6);
    }
    serve(w, C, .6f, .85f, NyUse::Shop, 15, "Tully Hardware");
    w.person(C, .5f, -.95f, Act::Work, "finds the only one in the borough", true);
    w.person(C, -.8f, -.95f, Act::Work, "cuts a key and blows on it", true);
    w.person(C, 1.7f, .9f, Act::Stand, "describes a thing with both hands");
    // ---- left: tools over their outlines, paint, rope sold by the arm
    const Face L = w.wallAt(hall, 3, 6.9f);
    toolWall(w, L, -6.2f, -1.6f, .95f, 2.95f);
    crate(w.h.things.at(L.at(-3.9f, 0, 0)).of(K::Planks), L, -6.2f, -1.6f, 0, .80f, .02f, .55f, kOldWood * 1.2f, kNoFoot);
    solidOn(w.s, L, -6.2f, -1.6f, 0, .80f, 0, .55f);
    for (int i = 0; i < 12; ++i) {    // open bins: hinges, hooks, casters, doorknobs
        const float x = -6.0f + .375f * (float)i;
        NyPart& q = w.h.things.at(L.at(x, 0, 0));
        for (float s : { -.17f, .17f }) crate(q.of(K::Softwood), L, x + s - .008f, x + s + .008f, .80f, .92f, .10f, .53f, kPine, 0);
        crate(q.of(K::Softwood), L, x - .17f, x + .17f, .80f, .92f, .53f, .545f, kPine * .9f, 0);
        for (int k = 0; k < 7; ++k) {
            const Vec3 c = L.at(x + w.g.in(-.12f, .12f), .835f + .02f * (float)(k % 3), .17f + .05f * (float)k);
            if (i % 3 == 0) ball(q.of(K::Bronze), c, Vec3(.035f, .03f, .035f), i % 2 ? kBrass : kTileWhite, 3, 6);
            else if (i % 3 == 1)
                block(q.of(K::Metal), c, L.r * .05f + L.n * w.g.in(-.03f, .03f), kUp * .006f, L.n * .022f, i % 2 ? kZinc : kBrass * .8f);
            else rod(q.of(K::Enamel), c - L.r * .012f, c + L.r * .012f, .032f, .032f, kBlack * 1.8f, 8);
        }
    }
    look(w, L, -3.6f, 1.0f, "Tools, each on its own shadow");
    w.person(L, -5.2f, 1.0f, Act::Look, "weighs a hammer, puts it back");
    shelving(w, w.wallAt(hall, 3, 10.7f), -2.1f, 2.1f, 2.6f, .38f, 6, Stock::Paint, Stock::Paint, kOldWood * 1.4f);
    // One island of gadgets down the middle, buckets and lamps hung over it.
    gondola(w, 2.35f, 5.4f, kFoot, 11.0f, 1.6f, 4, Stock::Packs, Stock::Gadgets, kZinc);
    shelving(w, w.wallAt(hall, 1, 11.0f), -2.0f, 2.0f, 2.5f, .38f, 5, Stock::Crates, Stock::Cans, kZinc * .75f, K::ZincSheet);
    for (int i = 0; i < 22; ++i) {    // the ceiling is stock as well
        const float u = 1.0f + 1.0f * (float)(i % 6), z = 2.4f + 2.6f * (float)(i / 6) + .5f * (float)(i % 2);
        const Vec3 c = w.h.at(u, 3.5f, z);
        NyPart& q = w.h.things.at(c);
        rod(q.of(K::Ironwork), c - kUp * .30f, c, .004f, .004f, kIron, 3);
        switch (i % 5) {
        case 0: lathe(q.of(K::Metal), c - kUp * .58f, { { .12f, 0 }, { .16f, .26f }, { .14f, .26f }, { .11f, .03f }, { 0, .03f } }, kZinc, 10); break;
        case 1:
            lathe(q.of(K::Metal), c - kUp * .60f, { { .07f, 0 }, { .08f, .06f }, { .055f, .08f }, { .065f, .20f }, { .04f, .25f }, { 0, .30f } },
                kEnamel[i % 6], 9);
            break;
        case 2:
            for (float s : { -1.0f, 1.0f })
                block(q.of(K::Plaster), c - kUp * .52f + w.s.plan.r * (.012f * s), w.s.plan.r * .006f, kUp * .22f, w.s.plan.in * .16f,
                    s < 0 ? kZinc : kZinc * .85f);
            break;
        case 3:
            lathe(q.of(K::Enamel), c - kUp * .50f, { { .02f, 0 }, { .17f, .03f }, { .18f, .05f }, { .15f, .05f }, { 0, .04f } }, kBlack * 1.8f, 11);
            break;
        default:
            rod(q.of(K::Plaster), c - kUp * .44f - w.s.plan.in * .03f, c - kUp * .44f + w.s.plan.in * .03f, .16f, .16f, kEnamel[2] * 1.2f, 12);
            break;
        }
    }
    for (float d : { 3.2f, 6.6f, 10.6f }) { dish(w, 4.3f, 3.5f, d, 48, kGreenPaint, .55f); }
    // ---- the back: planks standing in bays, pipes, glass, a saw bench, rope
    const Face T = w.wallAt(store, 2, 2.6f);
    for (int b = 0; b < 4; ++b) {
        const float x0 = -1.9f + .95f * (float)b;
        crate(w.thing(T).of(K::Planks), T, x0 - .03f, x0 + .03f, 0, 2.4f, .02f, .62f, kOldWood, kNoFoot);
        for (int i = 0; i < 9 && b < 3; ++i) {
            const float x = x0 + .10f + .095f * (float)i, h = w.g.in(2.2f, 3.05f);
            if (b == 1) rod(w.thing(T).of(K::ZincSheet), T.at(x, .01f, .52f), T.at(x, h, .10f), .022f, .022f, i % 2 ? kZinc : Vec3(.44f, .20f, .09f), 7);
            else
                block(w.thing(T).of(K::Wood), T.at(x, .5f * h, .32f), T.r * .012f, normalize(kUp - T.n * .14f) * (.5f * h), T.n * .07f,
                    kPine * w.g.in(.8f, 1.15f));
        }
    }
    solidOn(w.s, T, -1.95f, 1.0f, 0, 2.4f, 0, .66f);
    ropeReels(w, w.wallAt(store, 3, 15.9f), -1.6f, 1.6f, 1.95f, 6);
    crate(w.h.thing(.8f, 15.9f).of(K::Softwood), w.wallAt(store, 3, 15.9f), -1.7f, 1.7f, .70f, .76f, .0f, .62f, kPine, 0);
    solidOn(w.s, w.wallAt(store, 3, 15.9f), -1.7f, 1.7f, .60f, .76f, 0, .62f);
    crate(w.h.thing(.8f, 15.9f).of(K::Metal), w.wallAt(store, 3, 15.0f), -.09f, .09f, .76f, .94f, .32f, .60f, kEnamel[1], 0);    // the vice
    const Face saw = w.free(5.0f, 15.7f, kToFront, kFoot);
    crate(w.thing(saw).of(K::ZincSheet), saw, -.70f, .70f, .80f, .84f, -.45f, .45f, kZinc, 0);
    crate(w.thing(saw).of(K::Metal), saw, -.40f, .40f, 0, .80f, -.32f, .32f, kGreenPaint * 1.4f, kNoFoot);
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < 16; ++i) {
            const float a = PI * (float)i / 16.0f, b = PI * (float)(i + 1) / 16.0f;
            tri(w.thing(saw).of(K::Metal), saw.r * s, saw.at(s * .002f, .842f, 0), saw.at(s * .002f, .842f + .15f * std::sin(a), .15f * std::cos(a)),
                saw.at(s * .002f, .842f + .15f * std::sin(b), .15f * std::cos(b)), kSteel);
        }
    solidOn(w.s, saw, -.70f, .70f, 0, .84f, -.45f, .45f, Surface::Metal);
    crate(w.thing(saw).of(K::Softwood), saw, .10f, .28f, .845f, .87f, -.9f, .7f, kPine * 1.1f, 0);
    w.person(saw, -.2f, .95f, Act::Work, "measures twice");
    serve(w, saw, .4f, .95f, NyUse::Work, kParcels, "Tully needs something carried");
    // Cement on a pallet, panes in an A-frame, the paint shaker with its spilt colours, shavings.
    const Face P = w.free(2.6f, 14.9f, kToFront, kFoot);
    NyPart& pq = w.thing(P);
    for (int i = 0; i < 5; ++i) crate(pq.of(K::Softwood), P, -.60f + .25f * (float)i, -.45f + .25f * (float)i, .09f, .12f, -.42f, .42f, kPine * .8f, 0);
    for (float d : { -.36f, 0.0f, .36f }) crate(pq.of(K::Softwood), P, -.60f, .55f, 0, .088f, d - .04f, d + .04f, kPine * .7f, kNoFoot);
    for (int k = 0; k < 7; ++k) {
        const float x = k % 2 ? -.31f : .27f, y = .20f + .15f * (float)(k / 2);
        const size_t from = pq.of(K::Plaster).verts.size();
        blob(pq.of(K::Plaster), P.at(x, y, 0), P.r * .29f, kUp * .085f, P.n * .40f, Vec3(.42f, .40f, .36f) * w.g.in(.85f, 1.05f), 5, 9);
        smooth(pq.of(K::Plaster), from, .1f);
    }
    solidOn(w.s, P, -.62f, .58f, 0, .74f, -.42f, .42f, Surface::Dirt);
    const Face A = w.free(7.0f, 15.0f, kToRight, kFoot);
    for (float s : { -1.0f, 1.0f }) {
        for (float x : { -.55f, .55f }) beam(w.thing(A).of(K::Planks), A.at(x, .02f, s * .34f), A.at(x, 1.35f, s * .04f), .03f, kOldWood);
        for (int i = 0; i < 3; ++i)
            block(w.thing(A).of(K::Metal), A.at(.10f * (float)(i - 1), .64f, s * (.275f + .03f * (float)i)), A.r * (.48f - .06f * (float)i),
                normalize(kUp - A.n * (s * .22f)) * (.52f - .05f * (float)i), A.n * .006f, Vec3(.30f, .42f, .40f) * (1.0f - .12f * (float)i));
    }
    solidOn(w.s, A, -.60f, .60f, 0, 1.36f, -.40f, .40f, Surface::ThinMetal);
    const Face X = shifted(w.wallAt(store, 2, 6.4f), 0, .32f);
    NyPart& xq = w.thing(X);
    crate(xq.of(K::Softwood), X, -.80f, .80f, .84f, .88f, -.30f, .30f, kPine * .8f, 0);
    for (float x : { -.72f, .72f }) crate(xq.of(K::Planks), X, x - .04f, x + .04f, 0, .84f, -.26f, .26f, kOldWood, kNoFoot);
    crate(xq.of(K::Enamel), X, .22f, .68f, .88f, 1.42f, -.22f, .18f, kRed * .8f, 0);
    crate(xq.of(K::Enamel), X, .29f, .61f, .96f, 1.30f, .18f, .19f, kBlack * 1.6f, 0);
    for (int i = 0; i < 9; ++i) {
        const Vec3 c = X.at(-.68f + .20f * (float)(i % 5), .88f + (i > 4 ? .165f : 0), -.10f + .02f * (float)(i % 3));
        lathe(xq.of(K::Brushed), c, { { .080f, 0 }, { .080f, .16f }, { .070f, .16f }, { 0, .15f } }, kSteel, 11);
        rod(xq.of(K::Plaster), c + kUp * .04f, c + kUp * .12f, .083f, .083f, kEnamel[i % 5], 11);
        ball(xq.of(K::Plaster), X.at(-.7f + .16f * (float)i, .885f, .22f), Vec3(.05f, .005f, .035f) * w.g.in(.6f, 1.2f), kEnamel[(i + 2) % 5], 3, 8);
    }
    solidOn(w.s, X, -.80f, .80f, 0, .88f, -.30f, .30f);
    look(w, X, .4f, .85f, "The paint shaker: any colour, loudly");
    for (int i = 0; i < 40; ++i) {
        const float a = 2.4f * (float)i, d = .16f * std::sqrt((float)i);
        const Vec3 c = saw.at(d * std::sin(a), .006f, d * std::cos(a));
        rod(w.small.at(c).of(K::Softwood), c, c + Vec3(.05f * std::sin(5 * a), .004f, .05f * std::cos(5 * a)), .009f, .004f, kPine * w.g.in(.9f, 1.2f),
            4);
    }
    toolWall(w, w.wallAt(store, 1, 16.0f), -1.7f, 1.7f, 1.0f, 2.45f);
    parcels(w, w.wallAt(store, 1, 16.4f), -1.2f, 1.2f, .5f, .8f, 41);
    tubes(w, 4.6f, 3.4f, 16.0f, 1.4f, true, 80);
    w.label("Tully Hardware", 4.6f, 5);
}

// =============================== Harrow & Son ================================
void pawnbroker(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Pawn);
    const float W = plan.w, u0 = .28f, u1 = W - .28f;
    const int v = w.volume({ 0, W, 0, 9.8f, .10f, 18.9f }, K::Brick, kBrickDark, .9f);
    Finish shop = finish(Vec3(.20f, .10f, .055f), 1.2f, kWalnut * 1.3f, Ground::Boards, kOldWood * .9f, kOldWood * .7f);
    shop.ceiling = Vec3(.40f, .34f, .24f);
    Finish vault = finish(Vec3(.24f, .25f, .24f), 0, kOak, Ground::Plain, Vec3(.22f, .21f, .20f), Vec3());
    vault.dress.crown = 0;
    vault.ceiling = Vec3(.24f, .24f, .23f);
    const int hall = w.space({ u0, u1, kFoot, 3.5f, .42f, 11.0f }, shop, "Harrow & Son, Pawnbrokers", .15f, .7f);
    const int safe = w.space({ u0, u1, kFoot, 3.1f, 11.3f, 18.5f }, vault, "What was never fetched", .12f, .7f);
    w.door(hall, 2, 1.0f, 2.2f, 2.2f, kIron * 1.6f, .14f);
    Front t{ "HARROW PAWNBROKER", kWalnut * 1.2f, kBlack, kGold * 1.3f, 1.3f, 2.5f };
    t.pane = "LOANS ON ANYTHING BUT PROMISES";
    t.cols = 4;
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.95f, 2.9f, 2, 4, 1.0f, Head::Arch, kLimeDark, kWalnut * 1.4f);
    w.raise();
    const Face f = w.outer(v, 0);    // three balls
    NyPart& s3 = w.h.form(W - 1.0f, 0);
    beam(s3.of(K::Ironwork), f.at(W - 1.0f, 4.75f, 0), f.at(W - 1.0f, 4.75f, 1.15f), .025f, kIron);
    beam(s3.of(K::Ironwork), f.at(W - 1.0f, 5.20f, 0), f.at(W - 1.0f, 4.77f, .9f), .012f, kIron);
    for (int i = 0; i < 3; ++i) {
        const float d = .40f + .32f * (float)i, y = i == 1 ? 4.05f : 4.38f;
        rod(s3.of(K::Ironwork), f.at(W - 1.0f, y + .15f, d), f.at(W - 1.0f, 4.75f, d), .008f, .008f, kIron, 4);
        ball(s3.of(K::GoldLeaf), f.at(W - 1.0f, y, d), Vec3(.16f, .16f, .16f), kGold * 1.25f, 8, 14);
    }

    // ---- the grille: three windows, a counter worn hollow by elbows
    const Face G = w.free(7.0f, 7.0f, kToFront, kFoot);
    guichet(w, G, -2.9f, 2.9f, 3, kWalnut * 1.3f, kBrass, kWalnut, 2.35f);
    serve(w, G, 0, .85f, NyUse::Shop, 16, "Harrow & Son");
    w.person(G, 0, -1.25f, Act::Work, "looks at it through a glass and sighs", true);
    w.person(G, 2.0f, -1.25f, Act::Work, "writes a ticket in copperplate", true);
    w.person(G, -1.9f, .85f, Act::Stand, "has brought the violin again");
    w.person(G, 1.9f, 1.7f, Act::Stand, "came for the ring, with all of it");
    NyPart& gq = w.thing(G);
    lathe(gq.of(K::Bronze), G.at(-.75f, 1.08f, -.30f), { { .10f, 0 }, { .11f, .02f }, { .02f, .04f }, { .015f, .34f }, { 0, .35f } }, kBrass,
        9);    // scales for gold
    beam(gq.of(K::Bronze), G.at(-.95f, 1.40f, -.30f), G.at(-.55f, 1.44f, -.30f), .006f, kBrass);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c = G.at(-.75f + .20f * s, 1.42f + .02f * s, -.30f);
        for (int i = 0; i < 3; ++i) {
            const float a = 2.1f * (float)i;
            beam(gq.of(K::Bronze), c, c - kUp * .20f + Vec3(.055f * std::sin(a), 0, .055f * std::cos(a)), .0025f, kBrass);
        }
        lathe(gq.of(K::Bronze), c - kUp * .215f, { { .02f, 0 }, { .06f, .018f }, { 0, .008f } }, kBrass, 9);
    }
    // ---- cases down the right and in the window; watches, cameras, rings
    showcase(w, shifted(w.wallAt(hall, 1, 3.6f), 0, .56f), -2.2f, 1.8f, 1.05f, .55f, kWalnut * 1.3f, Stock::Gadgets);
    const Face R = w.wallAt(hall, 1, 3.6f);
    static const Vec3 body[5] = { { .50f, .22f, .06f }, { .10f, .06f, .04f }, { .44f, .05f, .04f }, { .58f, .42f, .16f }, { .05f, .10f, .24f } };
    for (int i = 0; i < 6; ++i) nyshop::guitar(w.pen(shifted(R, -2.0f + .72f * (float)i, .03f)), 0, 1.85f, .03f, body[i % 5]);
    look(w, R, .6f, 1.35f, "Six guitars, one song each");
    // ---- the left wall, floor to ceiling: what they bring
    const Face L = w.wallAt(hall, 3, 5.9f);
    for (int r = 0; r < 4; ++r) {
        crate(w.thing(L).of(K::Varnished), L, -4.6f, 4.0f, .62f + .56f * (float)r, .65f + .56f * (float)r, .0f, .44f, kWalnut * 1.3f, 0);
        for (int i = 0; i < 13; ++i) {
            const float x = -4.25f + .645f * (float)i, y = .65f + .56f * (float)r;
            NyPart& q = w.h.things.at(L.at(x, 0, 0));
            switch ((i * 5 + r * 3) % 9) {
            case 0: trumpet(q, L, x, y + .14f, .22f); break;
            case 1: accordion(q, L, x, y, .22f); break;
            case 2: sewing(q, L, x, y, .22f); break;
            case 3:
                crate(q.of(K::Varnished), L, x - .20f, x + .20f, y, y + .28f, .06f, .38f, kWalnut * 2, 0);
                panel(q.of(K::Plaster), L, x - .16f, x + .06f, y + .05f, y + .23f, .384f, kCream * .6f);
                for (int k = 0; k < 2; ++k)
                    lathe(q.of(K::Bronze), L.at(x + .13f, y + .08f + .09f * (float)k, .38f), { { .022f, 0 }, { .02f, .03f }, { 0, .03f } }, kBrass, 7);
                break;    // a wireless
            case 4:
                lathe(q.of(K::Metal), L.at(x, y, .22f),
                    { { .06f, 0 }, { .015f, .03f }, { .02f, .10f }, { .09f, .18f }, { .10f, .32f }, { .08f, .32f }, { 0, .20f } },
                    i % 2 ? kSteel : kGold, 11);
                for (float s : { -1.0f, 1.0f })
                    beam(q.of(K::Metal), L.at(x + s * .10f, y + .30f, .22f), L.at(x + s * .08f, y + .18f, .22f), .009f, i % 2 ? kSteel : kGold);
                break;    // a cup somebody won
            case 5:
                crate(q.of(K::Plaster), L, x - .24f, x + .24f, y, y + .30f, .10f, .34f, Vec3(.18f, .09f, .045f), 0);
                for (float s : { -.13f, .13f }) crate(q.of(K::Bronze), L, x + s - .02f, x + s + .02f, y + .16f, y + .20f, .34f, .35f, kBrass, 0);
                beam(q.of(K::Plaster), L.at(x - .06f, y + .32f, .22f), L.at(x + .06f, y + .32f, .22f), .012f, kWalnut);
                break;    // a suitcase
            case 6:
                for (int k = 0; k < 3; ++k)
                    rod(q.of(K::Metal), L.at(x - .12f + .12f * (float)k, y + .14f, .10f), L.at(x - .12f + .12f * (float)k, y + .14f, .30f), .045f,
                        .05f, kBlack * 1.6f, 9);
                crate(q.of(K::Enamel), L, x - .19f, x + .19f, y, y + .06f, .12f, .28f, kBlack * 2, 0);
                break;    // opera glasses, lenses
            case 7:
                nyshop::clock(w.pen(shifted(L, x, .24f, y)), 0, .16f, 0, .13f);
                crate(q.of(K::Wood), L, x - .17f, x + .17f, y, y + .33f, .10f, .235f, kOak * 1.3f, 0);
                break;
            default:
                crate(q.of(K::Metal), L, x - .20f, x + .20f, y, y + .10f, .06f, .36f, kSlate * 1.5f, 0);
                crate(q.of(K::Metal), L, x - .17f, x + .17f, y + .10f, y + .20f, .06f, .18f, kSlate * 1.5f, 0);
                for (int k = 0; k < 24; ++k)
                    lathe(q.of(K::Plaster), L.at(x - .14f + .04f * (float)(k % 8), y + .10f, .22f + .045f * (float)(k / 8)),
                        { { .013f, 0 }, { .012f, .012f }, { 0, .012f } }, kPaper, 5);
                break;    // a typewriter
            }
        }
    }
    for (float x : { -4.55f, -1.7f, 1.15f, 3.97f })
        crate(w.thing(L).of(K::Varnished), L, x - .025f, x + .025f, 0, 2.95f, .0f, .43f, kWalnut * 1.2f, kNoFoot);
    solidOn(w.s, L, -4.6f, 4.0f, 0, 2.95f, 0, .44f);
    for (int i = 0; i < 6; ++i)
        crates(w, shifted(L, -4.1f + 1.45f * (float)i, .03f), 1, kOldWood * (1.0f + .1f * (float)(i % 3)), 200u + (uint32_t)i);
    look(w, L, .2f, 1.05f, "Trumpets, trophies, a typewriter");
    w.person(L, 1.6f, 1.05f, Act::Look, "finds the clock from their own hall");
    clockTall(w, w.wallAt(hall, 2, 8.9f), kWalnut * 1.6f);
    clockTall(w, w.wallAt(hall, 2, 8.1f), kOak * 1.5f);
    clockTall(w, w.wallAt(hall, 2, 7.2f), kWalnut * 1.1f);
    painting(w.h, w.wallAt(hall, 2, 4.4f), 0, 1.45f, 1.6f, 1.1f, Picture::Portrait, kGold);
    for (float d : { 3.0f, 5.6f }) pendant(w.h, w.h.at(4.4f, 3.5f, d), .7f, .22f, Light::Lantern, 48);
    dish(w, 7.4f, 3.5f, 8.8f, 45, kBottle * 1.3f, .8f);
    dish(w, 2.4f, 3.5f, 9.4f, 34, kBottle * 1.3f, .8f);
    // ---- behind the iron door: racks of what nobody came back for, and the safe
    for (int k = 0; k < 2; ++k)
        gondola(w, 3.2f, 8.4f, kFoot, 13.6f + 2.6f * (float)k, 2.1f, 5, k ? Stock::Folded : Stock::Crates, k ? Stock::Hats : Stock::Gadgets, kZinc);
    const Face V = w.wallAt(safe, 1, 17.2f);
    crate(w.thing(V).of(K::Metal), V, -.60f, .60f, .06f, 1.85f, .02f, .80f, kGreenPaint * .7f, 0);
    crate(w.thing(V).of(K::Metal), V, -.52f, .52f, .16f, 1.75f, .80f, .84f, kGreenPaint * .9f, 0);
    rod(w.thing(V).of(K::Bronze), V.at(.12f, 1.05f, .84f), V.at(.12f, 1.05f, .90f), .07f, .06f, kBrass, 14);
    for (int i = 0; i < 4; ++i) {
        const float a = .5f * PI * (float)i + .4f;
        rod(w.thing(V).of(K::Metal), V.at(-.18f, 1.05f, .92f), V.at(-.18f + .15f * std::cos(a), 1.05f + .15f * std::sin(a), .92f), .012f, .014f,
            kChrome, 6);
    }
    written(w.thing(V).of(K::Plaster), V, 0, 1.52f, .10f, .8f, "HARROW 1888", .846f, kGold);
    solidOn(w.s, V, -.60f, .60f, 0, 1.85f, 0, .84f, Surface::Metal);
    look(w, V, 0, 1.55f, "The safe, and no, not for a look");
    rail(w, w.wallAt(safe, 3, 14.4f), -1.7f, 1.7f, 16, 77);
    for (int i = 0; i < 3; ++i) bikeAt(w, w.free(1.0f + .62f * (float)i, 17.3f, kToRight, kFoot), kEnamel[i * 2]);
    // Along the back: clocks that were set going out of pity, rolled carpets, portraits of strangers, a harp.
    const Face D = w.wallAt(safe, 2, 5.4f);
    for (int i = 0; i < 3; ++i) clockTall(w, shifted(D, -1.5f + .66f * (float)i), i == 1 ? kOak * 1.4f : kWalnut * (1.2f + .3f * (float)i));
    for (int i = 0; i < 5; ++i) {
        const Vec3 a = D.at(.55f + .21f * (float)i, .11f, .42f), b = D.at(.52f + .23f * (float)i, 2.0f + .12f * (float)(i % 3), .14f);
        static const Vec3 rug[5] = { { .36f, .07f, .05f }, { .08f, .12f, .24f }, { .40f, .26f, .10f }, { .10f, .22f, .16f }, { .30f, .10f, .14f } };
        rod(w.thing(D).of(K::Plaster), a, b, .095f, .095f, rug[i], 10);
        for (float e : { .25f, .75f }) rod(w.thing(D).of(K::Paper), lerp(a, b, e), lerp(a, b, e + .02f), .101f, .101f, kPaper * .8f, 10);
    }
    solidOn(w.s, D, .42f, 1.58f, 0, 2.1f, 0, .52f, Surface::Dirt);
    const Face N = w.wallAt(safe, 3, 15.1f);
    static const Picture who[3] = { Picture::Portrait, Picture::Harbour, Picture::Portrait };
    for (int i = 0; i < 3; ++i) painting(w.h, N, -1.6f + 1.45f * (float)i, 2.15f, 1.15f, .78f, who[i], i == 1 ? kWalnut * 2 : kGold);
    const Face H = w.free(7.6f, 14.42f, kToBack, kFoot);    // the harp
    NyPart& hq = w.thing(H);
    Vec3 neck[9];
    for (int i = 0; i < 9; ++i) {
        const float e = (float)i / 8.0f;
        neck[i] = H.at(-.36f + .72f * e, 1.62f - .22f * std::sin(PI * e) + .16f * (1 - e), 0);
        if (i) beam(hq.of(K::Wood), neck[i - 1], neck[i], .028f, kGold);
    }
    const Vec3 foot = H.at(-.22f, .12f, 0), knee = H.at(.10f, .14f, 0);
    beam(hq.of(K::Wood), foot, neck[0], .030f, kGold);
    beam(hq.of(K::Varnished), knee, neck[8], .060f, kWalnut * 2.2f);
    crate(hq.of(K::Wood), H, -.30f, .22f, 0, .14f, -.18f, .18f, kGold * .8f, kNoFoot);
    for (int i = 1; i < 24; ++i) {
        const float e = (float)i / 24.0f, k = 8 * e;
        const int j = (int)k;
        const Vec3 top = lerp(neck[j], neck[j + 1], k - (float)j);
        beam(hq.of(K::Enamel), top, lerp(knee, neck[8], e), .0022f, i % 7 == 0 ? kRed : kCream);
    }
    solidOn(w.s, H, -.40f, .42f, 0, 1.75f, -.18f, .18f);
    look(w, H, 0, .8f, "A harp. Somebody carried it here");
    w.person(w.free(5.6f, 14.9f, kToFront, kFoot), 0, 0, Act::Work, "dusts a stranger's christening cup", true);
    tubes(w, 2.0f, 3.1f, 13.6f, 1.2f, false, 44);
    tubes(w, 6.0f, 3.1f, 14.9f, 1.4f, true, 44);
    tubes(w, 6.0f, 3.1f, 17.5f, 1.4f, true, 40);
    w.label("Harrow & Son", 5, 5);
}
}}    // namespace pm::kingsin
