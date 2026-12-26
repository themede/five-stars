// NyCivicWatch.cpp - the two houses that never shut: a precinct and an engine company.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
// A wall of bars with a gate standing open from g0 to g1.
void bars(Works& w, const Face& f, float x0, float x1, float high, float g0, float g1) {
    const Vec3 col(.24f, .27f, .27f);
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Metal);
    for (float x = x0 + .06f; x < x1; x += .125f)
        if (x < g0 || x > g1) rod(m, f.at(x, 0, 0), f.at(x, high, 0), .013f, .013f, col, 5);
    for (float y : { .06f, 1.05f, 2.14f })
        for (int k = 0; k < 2; ++k) {
            const float a = k ? g1 : x0, b = k ? x1 : g0;
            if (b - a > .05f) crate(m, f, a, b, y, y + .05f, -.022f, .022f, col, 0);
        }
    crate(m, f, x0, x1, high - .06f, high, -.03f, .03f, col, 0);
    for (float x : { g0, g1 }) crate(m, f, x - .03f, x + .03f, 0, high, -.03f, .03f, col);
    const float r = g1 - g0; // the gate, turned out against the bars
    for (float x = g1 + .05f; x < g1 + r; x += .125f) rod(m, f.at(x, .06f, .09f), f.at(x, 2.1f, .09f), .012f, .012f, col, 5);
    for (float y : { .06f, 1.0f, 2.06f }) crate(m, f, g1, g1 + r, y, y + .05f, .07f, .11f, col, 0);
    crate(m, f, g1 + r - .22f, g1 + r - .04f, .95f, 1.18f, .06f, .13f, col * .7f, 0);
    if (g0 > x0 + .1f) solidOn(w.s, f, x0, g0, 0, high, -.04f, .04f, Surface::Metal);
    solidOn(w.s, f, g1, x1, 0, high, -.04f, .04f, Surface::Metal);
}
// Turnout coats, helmets over them, boots under: a peg to a man.
void turnout(Works& w, const Face& f, float x0, int men) {
    for (int i = 0; i < men; ++i) {
        const float x = x0 + .62f * (float)i;
        NyPart& q = w.h.things.at(f.at(x, 0, 0));
        Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
        crate(q.of(K::Wood), f, x - .29f, x + .29f, 1.86f, 1.90f, 0, .34f, kOak, 0);
        const size_t from = c.verts.size();
        const Vec3 cloth(.055f, .05f, .045f), stripe(.62f, .55f, .10f);
        blob(c, f.at(x, 1.28f, .15f), f.r * .24f, kUp * .46f, f.n * .11f, cloth, 7, 10);
        for (float e : { -.24f, .24f })
            blob(c, f.at(x + e, 1.20f, .14f), f.r * .075f + kUp * .02f, kUp * .36f - f.r * (.12f * e), f.n * .075f, cloth, 5, 7);
        smooth(c, from, .2f);
        for (float y : { 1.02f, 1.38f }) bar(c, f, x - .20f, x + .20f, y, y + .045f, .20f, .265f, stripe, 0);
        // The helmet: a long brim behind, a crest, a shield with the number.
        const Vec3 o = f.at(x, 1.905f, .17f), red = i == 0 ? kWhitewash : i % 4 == 3 ? kRed : kBlack;
        lathe(m, o, { { .15f, .0f }, { .16f, .02f }, { .125f, .035f }, { .115f, .10f }, { .06f, .155f }, { 0, .165f } }, red, 10);
        block(m, o + kUp * .13f, f.r * .008f, kUp * .045f, f.n * .11f, kBrass);
        block(m, o + f.n * .12f + kUp * .075f, f.r * .045f, kUp * .06f, f.n * .008f, kGold);
        for (float e : { -.10f, .10f }) {
            lathe(c, f.at(x + e, 0, .14f), { { .062f, 0 }, { .058f, .32f }, { .065f, .40f }, { .05f, .40f }, { 0, .34f } }, kRubber * 1.5f, 8);
            blob(c, f.at(x + e, .055f, .22f), f.r * .055f, kUp * .055f, f.n * .11f, kRubber * 1.5f, 4, 8);
            bar(c, f, x + e - .05f, x + e + .05f, .30f, .33f, .19f, .206f, stripe, 0);
        }
    }
    solidOn(w.s, f, x0 - .3f, x0 + .62f * (float)(men - 1) + .3f, 0, 2.1f, 0, .30f);
}
void hoseRack(Works& w, const Face& f, float x, float y, float r) {
    Mesh& m = w.h.things.at(f.at(x, 0, 0)).of(K::Plaster);
    for (int k = 0; k < 4; ++k) {
        const float a0 = r - .055f * (float)k;
        Vec3 last = f.at(x + a0, y, .10f);
        for (int i = 1; i <= 14; ++i) {
            const float a = TWO_PI * (float)i / 14.0f;
            const Vec3 e = f.at(x + a0 * std::cos(a), y + a0 * std::sin(a), .10f);
            beam(m, last, e, .023f, kLinen * (k & 1 ? .8f : .95f));
            last = e;
        }
    }
    rod(w.h.things.at(f.at(x, 0, 0)).of(K::Enamel), f.at(x, y, 0), f.at(x, y, .2f), .05f, .05f, kRed, 8);
}
}

void precinct(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 101);
    const float A = 11.11f, B = 23.04f, C = .5f * (A + B);
    const int front = w.volume({ A, B, 0, 13.2f, .9f, 25.6f }, K::Brick, kBrickBuff, 1.1f),
              rear = w.volume({ 2, 44, 0, 5.6f, 25.6f, 41.6f }, K::Brick, kBrickDark, .7f);
    w.base(front, K::Stone, kLimeDark, 4.9f);
    Finish old = finish(kInstitute * 1.1f, 1.5f, kSage * 1.1f, Ground::Checks, Vec3(.50f, .48f, .42f), Vec3(.20f, .24f, .22f));
    old.dress.dadoSkin = K::Stone;
    old.dress.crown = .4f;
    old.grain = .45f;
    Finish squad_ = finish(kInstitute, 1.2f, kOak * 1.2f, Ground::Boards, kOak * .95f, kOak * .75f);
    Finish bare = finish(kInstitute * .9f, 1.3f, kSlate * 1.8f, Ground::Plain, kConcrete * .9f, Vec3());
    bare.dress.dadoSkin = K::Plaster;
    bare.dress.crown = 0;
    Finish cage = finish(kWhitewash * .8f, 1.1f, kSage, Ground::Plain, kConcrete * .7f, Vec3());
    cage.dress.dadoSkin = K::Plaster;
    cage.dress.skin = K::Brick;
    cage.dress.crown = 0;
    const int desk_ = w.space({ A + .4f, B - .4f, kFoot, 4.6f, 1.3f, 12.6f }, old, "Precinct front desk", .27f, .5f);
    const int squad = w.space({ A + .4f, B - .4f, kFoot, 4.0f, 13.0f, 25.2f }, squad_, "Squad room", .24f, .55f);
    const int corr = w.space({ A + .4f, B - .4f, kFoot, 3.1f, 26.0f, 28.4f }, bare, "Precinct corridor", .2f, .6f);
    const int inter = w.space({ A + .4f, 16.4f, kFoot, 2.9f, 28.8f, 34.0f }, bare, "Interview room", .13f, .85f);
    const int watch = w.space({ 16.8f, 19.8f, kFoot, 2.9f, 28.8f, 34.0f }, bare, "Behind the mirror", .09f, .85f);
    const int lock = w.space({ 20.2f, 23.65f, kFoot, 2.9f, 28.8f, 41.2f }, bare, "Precinct lockers", .2f, .65f);
    const int proof = w.space({ A + .4f, 19.8f, kFoot, 2.9f, 34.4f, 41.2f }, bare, "Evidence room", .15f, .75f);
    const int cells = w.space({ 2.4f, 11.1f, kFoot, 3.3f, 26.0f, 41.2f }, cage, "Cells", .16f, .6f);
    const int garage = w.space({ 24.05f, 43.6f, .04f, 4.8f, 26.0f, 41.2f }, cage, "Precinct garage", .2f, .5f);
    w.at(garage).f.dress.dado = 0;
    w.at(garage).f.fa = kConcrete * .75f;
    w.door(desk_, 0, C - 1.0f, C + 1.0f, 2.7f, kOak * .8f, .14f);
    w.leafed(desk_, 2, B - 2.2f, B - 1.0f, kOak);
    w.leafed(squad, 2, C - .6f, C + .6f, kOak);
    w.leafed(corr, 2, 14.2f, 15.3f, kSlate * 2.0f);
    w.door(corr, 2, 17.6f, 18.7f, 2.2f, kSlate * 2, .08f);
    w.door(corr, 2, 21.2f, 22.4f, 2.2f, kSlate * 2, .08f);
    w.door(corr, 3, 26.5f, 27.7f, 2.2f, kSteel * .6f, .10f);
    w.door(corr, 1, 26.6f, 27.9f, 2.3f, kSteel * .6f, .10f);
    w.door(lock, 3, 38.6f, 39.8f, 2.2f, kSlate * 2, .08f);
    w.hatch(inter, 1, 30.4f, 32.6f, 1.15f, 2.15f, kSlate, .07f);
    w.door(garage, 1, 30.2f, 36.4f, 3.7f, kSteel * .6f, .16f);
    for (float u : { A + 2.1f, B - 2.1f }) w.window(front, 0, u - 1.0f, u + 1.0f, 1.5f, 3.9f, 2, 4, kSage * .5f, kLime);
    w.windows(front, 0, A + .5f, B - .5f, 4, 1.35f, 6.0f, 8.2f, 2, 3, kSage * .5f, kLime);
    w.windows(front, 0, A + .5f, B - .5f, 4, 1.35f, 9.5f, 11.5f, 2, 3, kSage * .5f, kLime);
    w.windows(rear, 2, 26, 42, 5, 1.8f, 2.9f, 4.4f, 4, 2);
    w.raise();

    // ---- the front: two green lamps, a flag, the number over the door
    const Face f = w.outer(front, 0);
    const float cx = C - A, L = B - A;
    Mesh& st = w.s.fine.at(f.at(cx, 0, 0)).of(K::Stone);
    for (int i = 0; i < 8; ++i) bar(st, f, 0, L, .62f + .60f * (float)i - .02f, .62f + .60f * (float)i + .02f, 0, .02f, kLimeDark * .7f);
    course(w, f, 0, L, 4.9f, .34f, .30f, kLime);
    course(w, f, 0, L, 8.85f, .20f, .16f, kLime);
    course(w, f, 0, L, 12.4f, .55f, .6f, kLime);
    dentils(st, f, .1f, L - .1f, 12.2f, .18f, .18f, .18f, 0, .22f, kLime);
    quoins(w, f, 0, 5.3f, 12.1f, .7f, kLime, false);
    quoins(w, f, L, 5.3f, 12.1f, .7f, kLime, true);
    for (float e : { -1.0f, 1.0f }) { bar(st, f, cx + e * 1.32f - .2f, cx + e * 1.32f + .2f, .15f, 3.0f, 0, .28f, kLime); }
    course(w, f, cx - 1.7f, cx + 1.7f, 3.0f, .45f, .42f, kLime);
    bar(st, f, cx - 1.5f, cx + 1.5f, 3.75f, 4.6f, 0, .10f, kLime * 1.05f, 0);
    named(w.s.fine.at(f.at(cx, 0, 0)).of(K::Bronze), f, cx, 3.96f, .42f, 2.6f, "PRECINCT 47", .115f, kBronze);
    for (float e : { -1.0f, 1.0f }) { // green globes, as they have always been
        const Vec3 c = f.at(cx + e * 1.95f, 2.75f, .42f);
        NyPart& q = w.s.fine.at(c);
        Mesh& m = q.of(K::Metal);
        beam(m, f.at(cx + e * 1.95f, 2.35f, 0), c - kUp * .30f, .035f, kIron);
        lathe(m, c, { { .05f, -.34f }, { .14f, -.24f }, { .15f, -.20f } }, kIron, 9);
        lathe(m, c, { { .15f, .20f }, { .10f, .27f }, { .03f, .36f }, { 0, .38f } }, kIron, 9);
        ball(q.glow, c, Vec3(.19f, .21f, .19f), Vec3(.10f, .75f, .26f), 7, 12);
        w.s.lamp(c + f.n * .35f, 45, 8);
    }
    {
        const Vec3 a = f.at(cx, 5.6f, .05f), b = f.at(cx, 7.6f, 1.9f);
        NyPart& q = w.s.fine.at(a);
        rod(q.of(K::Bronze), a, b, .04f, .03f, kBrass, 7);
        for (int i = 0; i < 6; ++i) {
            const Vec3 p = lerp(a, b, .3f + .11f * (float)i), r = lerp(a, b, .41f + .11f * (float)i);
            for (float e : { -1.0f, 1.0f })
                facing(q.of(K::Moulded), f.r * e, p - kUp * 1.3f, r - kUp * 1.3f, r, p, i % 2 ? kNavy * 2.6f : kNavy * 3.2f);
        }
    }

    // ---- the front desk: high, railed, a sergeant's lamp at each end
    const Face d = w.stand(C - .6f, kFoot, 8.6f, kToFront);
    buffet(w, d, -4.0f, 4.0f, 1.28f, .85f, K::Varnished, kOak * 1.1f, kWalnut * 1.6f, 6);
    crate(w.thing(d).of(K::Wood), d, -4.0f, 4.0f, .0f, .16f, -2.0f, -.87f, kOak * .8f, 0);
    solidOn(w.s, d, -4.0f, 4.0f, 0, .16f, -2.0f, -.85f);
    for (float x : { -3.6f, 3.6f }) {
        NyPart& q = w.h.things.at(d.at(x, 0, 0));
        rod(q.of(K::Bronze), d.at(x, 1.28f, -.2f), d.at(x, 1.62f, -.2f), .025f, .025f, kBrass, 6);
        ball(q.glow, d.at(x, 1.75f, -.2f), Vec3(.14f, .14f, .14f), Vec3(.10f, .70f, .26f), 6, 10);
    }
    for (int i = 0; i <= 8; ++i)
        rod(w.thing(d).of(K::Bronze), d.at(-3.8f + .95f * (float)i, .22f, .35f), d.at(-3.8f + .95f * (float)i, .95f, .35f), .02f, .02f, kBrass, 6);
    rod(w.thing(d).of(K::Bronze), d.at(-3.9f, .95f, .35f), d.at(3.9f, .95f, .35f), .028f, .028f, kBrass, 7);
    papers(w.thing(d).of(K::Plaster), d, -1.2f, 1.29f, -.45f, 5, 3);
    crate(w.thing(d).of(K::Hide), d, -.3f, .5f, 1.28f, 1.34f, -.65f, -.12f, kLeather);
    crate(w.thing(d).of(K::Paper), d, -.27f, .47f, 1.34f, 1.35f, -.62f, -.15f, kPaper, 0);
    monitorOn(w, turnedBack(shifted(d, 0, -.35f, 1.28f)), -2.2f, .10f, .52f, 0, 0);
    signOver(w, w.wallOf(desk_, 2), w.x(desk_, 2, C - .8f), 2.9f, .26f, "ALL VISITORS STOP AT THE DESK", kOak * .6f, kGold);
    serve(w, d, 1.6f, .85f, NyUse::Work, kFinds, "Lost and found, a list of it");
    look(w, d, -1.6f, .85f, "The sergeant's desk");
    {
        const Face b = w.wallOf(desk_, 3);
        bench(w, b, w.x(desk_, 3, 2.6f), w.x(desk_, 3, 6.4f), kOak * 1.1f, true);
        sit(w, b, w.x(desk_, 3, 3.6f), .72f, "The bench by the desk");
        board(w, b, w.x(desk_, 3, 4.5f), 1.65f, 2.6f, 1.1f, false);
    }
    {
        const Face b = w.wallOf(desk_, 1);
        board(w, b, w.x(desk_, 1, 5.0f), 1.6f, 1.8f, 1.2f, false);
        signOver(w, b, w.x(desk_, 1, 5.0f), 3.0f, .16f, "WANTED", kSlate, kPaper);
        bench(w, b, w.x(desk_, 1, 3.6f), w.x(desk_, 1, 6.2f), kOak * 1.1f, true);
    }
    clockOn(w, w.wallOf(desk_, 2), w.x(desk_, 2, C - .8f), 3.75f, .34f);
    for (float u : { A + 3.2f, B - 3.2f })
        for (float v : { 4.2f, 9.8f }) globe(w, u, 4.6f, v, .22f, v > 5 && u > C ? 0.0f : 120.0f, 1.0f);

    // ---- the squad room: desks face to face, the board with its strings
    for (int i = 0; i < 6; ++i) {
        const float u = A + 3.4f + 4.9f * (float)(i % 2), v = 15.4f + 3.5f * (float)(i / 2);
        const Face k = w.stand(u + (i & 1 ? .06f : -.06f), kFoot, v, i & 1 ? kToLeft : kToRight);
        desk(w, k, 1.5f, Desk::Steel, i != 3);
        deskChair(w, w.stand(u + (i & 1 ? 1.45f : -1.45f), kFoot, v, i & 1 ? kToLeft : kToRight), i % 3 ? kLeather : kBottle * 1.2f);
        if (i % 3 != 2) {
            const Face c = shifted(turnedBack(k), .2f, -.55f);
            chair(w.thing(c), c, Seat::Slat, kOak);
        }
        if (i == 4) sit(w, shifted(turnedBack(k), .2f, -.55f), 0, 0, "Across from a detective");
    }
    {
        const Face b = w.wallOf(squad, 3);
        board(w, b, w.x(squad, 3, 20.6f), .95f, 3.8f, 1.7f, true);
        look(w, b, w.x(squad, 3, 20.6f), 1.3f, "The case on the wall");
        cabinets(w, b, w.x(squad, 3, 13.4f), 5, Vec3(.26f, .29f, .27f));
    }
    {
        const Face b = w.wallOf(squad, 1);
        cabinets(w, b, w.x(squad, 1, 24.6f), 6, Vec3(.26f, .29f, .27f));
        painting(w.h, b, w.x(squad, 1, 18.0f), 1.3f, 2.6f, 1.7f, Picture::Chart, kOak);
        extinguisher(w, b, w.x(squad, 1, 20.6f));
    }
    {
        const Face b = w.wallOf(squad, 2);
        buffet(w, shifted(b, w.x(squad, 2, A + 2.0f), .62f), -1.2f, 1.2f, .92f, .60f, K::Wood, kOak, kSlate, 3);
        const Face c = shifted(b, w.x(squad, 2, A + 2.0f), 0, .92f);
        NyPart& q = w.thing(c);
        crate(q.of(K::Enamel), c, -.95f, -.65f, 0, .36f, .12f, .40f, kBlack, 0);
        lathe(q.of(K::Metal), c.at(-.80f, .05f, .48f), { { .05f, 0 }, { .07f, .05f }, { .05f, .13f }, { 0, .13f } }, Vec3(.12f, .06f, .03f), 8);
        for (int i = 0; i < 5; ++i)
            lathe(q.of(K::Plaster), c.at(-.35f + .14f * (float)i, 0, .25f + .1f * (float)(i & 1)), { { .035f, 0 }, { .04f, .09f }, { 0, .085f } },
                    i & 1 ? kNavy * 3 : kPaper, 8);
        crate(q.of(K::Plaster), c, .55f, 1.0f, 0, .06f, .1f, .45f, Vec3(.62f, .40f, .44f), 0);
        for (int i = 0; i < 6; ++i)
            lathe(q.of(K::Plaster), c.at(.65f + .13f * (float)(i % 3), .06f, .19f + .16f * (float)(i / 3)),
                    { { .025f, 0 }, { .055f, .02f }, { .025f, .04f } }, Vec3(.46f, .25f, .09f), 8);
        clockOn(w, b, w.x(squad, 2, B - 2.4f), 3.0f, .30f);
    }
    for (float v : { 15.4f, 18.9f, 22.4f })
        for (float u : { A + 3.4f, B - 3.6f }) tubes(w, u, 4.0f, v, 1.5f, true, u < C ? 120.0f : 0.0f);
    for (float u : { A + 3.3f, B - 3.0f }) nyshop::fan(w.pen(w.stand(u, 4.0f, 20.6f, kToFront)), 0, 0, 0, .6f);

    // ---- behind: the corridor, the room with the mirror, lockers, evidence
    tubes(w, 14.2f, 3.1f, 27.2f, 1.2f, true, 70);
    tubes(w, 20.0f, 3.1f, 27.2f, 1.2f, true, 70);
    {
        const Face b = w.wallOf(corr, 0);
        bench(w, b, w.x(corr, 0, 13.4f), w.x(corr, 0, 11.7f), kOak, false);
        signOver(w, w.wallOf(corr, 3), w.x(corr, 3, 27.1f), 2.55f, .16f, "CELLS", kSlate, kPaper);
        signOver(w, w.wallOf(corr, 1), w.x(corr, 1, 27.2f), 2.65f, .16f, "GARAGE", kSlate, kPaper);
    }
    {
        const Face t = w.stand(13.9f, kFoot, 31.4f, kToRight);
        NyPart& q = w.thing(t);
        crate(q.of(K::Brushed), t, -.75f, .75f, .72f, .76f, -.42f, .42f, kSteel * .7f, 0);
        for (float x : { -.68f, .68f })
            for (float e : { -.36f, .36f }) beam(q.of(K::Metal), t.at(x, 0, e), t.at(x, .72f, e), .025f, kSlate);
        solidOn(w.s, t, -.75f, .75f, 0, .76f, -.42f, .42f, Surface::Metal);
        rod(q.of(K::Chrome), t.at(-.18f, .80f, 0), t.at(.18f, .80f, 0), .014f, .014f, kChrome, 6);
        crate(q.of(K::Moulded), t, .35f, .60f, .76f, .84f, -.1f, .1f, kBlack, 0);
        lathe(q.of(K::Paper), t.at(-.5f, .76f, .18f), { { .035f, 0 }, { .04f, .09f }, { 0, .085f } }, kPaper, 8);
        chair(q, w.stand(14.75f, kFoot, 31.4f, kToLeft), Seat::Slat, kSlate * 2);
        chair(q, w.stand(13.05f, kFoot, 31.0f, kToRight), Seat::Slat, kSlate * 2);
        chair(q, w.stand(13.05f, kFoot, 31.9f, kToRight), Seat::Slat, kSlate * 2);
        sit(w, w.stand(14.75f, kFoot, 31.4f, kToLeft), 0, 0, "The wrong side of the table");
        dish(w, 13.9f, 2.9f, 31.4f, 95, kSlate, .85f);
    }
    {
        const Face b = w.wallOf(watch, 3);
        const float x = w.x(watch, 3, 31.5f);
        panel(w.h.things.at(b.at(x, 0, 0)).glow, shifted(b, x, -.38f), -1.1f, 1.1f, 1.151f - kFoot, 2.149f - kFoot, 0, Vec3(.30f, .34f, .32f));
        look(w, b, x, .9f, "Through the mirror");
        const Face i = w.wallOf(inter, 1);
        panel(w.h.things.at(i.at(2, 0, 0)).of(K::Metal), i, w.x(inter, 1, 32.6f) + .01f, w.x(inter, 1, 30.4f) - .01f, 1.16f - kFoot, 2.14f - kFoot,
                -.02f, Vec3(.20f, .23f, .24f));
        crate(w.h.things.at(b.at(x, 0, 0)).of(K::Metal), b, x - .4f, x + .4f, .78f, .92f, .02f, .30f, kSlate, 0);
        monitorOn(w, w.wallOf(watch, 1), w.x(watch, 1, 31.4f), 1.4f, .7f, .08f, 1);
        downlight(w, 18.3f, 2.9f, 31.6f, 30);
        const Face c = w.stand(18.9f, kFoot, 33.0f, kToLeft);
        chair(w.thing(c), c, Seat::Stool, kLeather);
    }
    lockers(w, w.wallOf(lock, 1), w.x(lock, 1, 40.9f), 30, kSage * .9f);
    lockers(w, w.wallOf(lock, 3), w.x(lock, 3, 29.2f), 22, kSage * .9f);
    {
        const Face b = w.stand(21.95f, kFoot, 34.2f, kToRight);
        crate(w.thing(b).of(K::Wood), b, -2.0f, 2.0f, .40f, .45f, -.16f, .16f, kOak * 1.2f, 0);
        for (float x : { -1.8f, 0.0f, 1.8f }) crate(w.thing(b).of(K::Metal), b, x - .03f, x + .03f, 0, .40f, -.12f, .12f, kSlate);
        solidOn(w.s, b, -2.0f, 2.0f, 0, .45f, -.16f, .16f);
    }
    tubes(w, 21.9f, 2.9f, 31.5f, 1.2f, false, 80);
    tubes(w, 21.9f, 2.9f, 38.5f, 1.2f, false, 80);
    {
        stock(w.h, shifted(w.wallOf(proof, 3), 0, .035f), .4f, 6.3f, 0, 4, .6f, .45f, Goods::Boxes, kSlate * 2);
        stock(w.h, shifted(w.wallOf(proof, 2), 0, .035f), .7f, 7.4f, 0, 4, .6f, .45f, Goods::Boxes, kSlate * 2);
        const Face t = w.stand(16.2f, kFoot, 37.0f, kToFront);
        buffet(w, shifted(t, 0, .4f), -1.0f, 1.0f, .92f, .8f, K::Metal, kSage, kSlate, 2);
        NyPart& q = w.thing(t);
        for (int i = 0; i < 6; ++i) {
            const float x = -.75f + .3f * (float)i;
            crate(q.of(K::Paper), t, x - .1f, x + .1f, .92f, .935f, -.18f, .16f, kPaper, 0);
            if (i % 2)
                lathe(q.of(K::Metal), t.at(x, .935f, 0), { { .04f, 0 }, { .04f, .1f }, { .02f, .13f }, { 0, .14f } }, kBottle * 2, 7);
            else
                crate(q.of(K::Chrome), t, x - .06f, x + .06f, .935f, .96f, -.02f, .02f, kChrome, 0);
        }
        look(w, shifted(t, 0, .4f), 0, .7f, "Bagged, tagged and numbered");
    }
    tubes(w, 15.6f, 2.9f, 37.6f, 1.5f, true, 90);

    // ---- cells: three on the left, a warder's table opposite
    for (int i = 0; i < 3; ++i) {
        const float v0 = 30.0f + 3.75f * (float)i, v1 = std::min(v0 + 3.6f, 41.2f), uc = 5.9f;
        crate(w.h.things.at(w.h.at(4, 0, v0)).of(K::Brick), w.stand(4.15f, kFoot, v0 - .08f, kToFront), -1.75f, 1.75f, 0, 3.15f, -.08f, .07f,
                kWhitewash * .8f);
        w.s.solid(2.4f, uc, kFoot, 3.3f, v0 - .15f, v0);
        const Face g = w.stand(uc, kFoot, v0, kToRight);
        bars(w, g, .0f, v1 - v0 + (i < 2 ? .0f : 0), 3.1f, .9f, 1.75f);
        const Face b = w.stand(2.45f, kFoot, v0 + 2.55f, kToRight);
        bed(w, b, Bed::Cot, kSlate * 2.4f);
        if (i == 1) sit(w, w.stand(4.95f, kFoot, v0 + 1.55f, kToRight), 0, 0, "A night in the cells");
        toilet(w, w.wallOf(cells, 3), w.x(cells, 3, v0 + .75f));
        downlight(w, 4.1f, 3.3f, v0 + 1.8f, i == 1 ? 60.0f : 45.0f, kCool);
    }
    {
        const Face t = w.stand(9.9f, kFoot, 32.5f, kToLeft);
        desk(w, t, 1.4f, Desk::Steel, false);
        deskChair(w, w.stand(10.6f, kFoot, 34.2f, kToLeft), kLeather);
        look(w, w.stand(5.9f, kFoot, 35.6f, kToRight), 0, 1.2f, "Behind bars");
        const Face b = w.wallOf(cells, 1);
        board(w, b, w.x(cells, 1, 38.5f), 1.1f, 1.3f, 1.0f, false);
        Mesh& m = w.h.things.at(b.at(w.x(cells, 1, 35.6f), 0, 0)).of(K::Metal);
        for (int i = 0; i < 6; ++i) {
            const float x = w.x(cells, 1, 35.6f) + .1f * (float)i;
            rod(m, b.at(x, 1.7f, 0), b.at(x, 1.7f, .05f), .01f, .01f, kBrass, 5);
            beam(m, b.at(x, 1.68f, .04f), b.at(x, 1.50f, .04f), .008f, kChrome);
        }
    }
    tubes(w, 8.6f, 3.3f, 30.5f, 1.5f, false, 100);
    tubes(w, 8.6f, 3.3f, 37.0f, 1.5f, false, 100);

    // ---- the garage, two cars in, a place free
    vehicle(w, w.stand(26.4f + 14.9f, .04f, 28.1f, kToRight), Wheels::Patrol);
    vehicle(w, w.stand(41.3f, .04f, 39.0f, kToRight), Wheels::Patrol);
    {
        const Face b = w.wallOf(garage, 3);
        buffet(w, shifted(b, w.x(garage, 3, 33.6f), .75f), -2.2f, 2.2f, .9f, .7f, K::Wood, kOak * .8f, kSteel, 4);
        Mesh& m = w.h.things.at(b.at(w.x(garage, 3, 33.6f), 0, 0)).of(K::Metal);
        const float x = w.x(garage, 3, 33.6f);
        crate(w.h.things.at(b.at(x, 0, 0)).of(K::Wood), b, x - 2.1f, x + 2.1f, 1.2f, 2.3f, 0, .03f, kOak, 0);
        for (int i = 0; i < 13; ++i) {
            const float a = x - 1.9f + .31f * (float)i, l = .18f + .03f * (float)((i * 7) % 6);
            beam(m, b.at(a, 2.1f, .05f), b.at(a, 2.1f - l, .05f), .012f, i % 3 ? kChrome : kRed);
            crate(m, b, a - .035f, a + .035f, 2.08f, 2.16f, .035f, .07f, kSteel, 0);
        }
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = b.at(w.x(garage, 3, 37.8f) + .1f * (float)(i % 2), .13f + .22f * (float)i, .55f);
            rod(w.h.things.at(c).of(K::Moulded), c - kUp * .1f, c + kUp * .1f, .33f, .33f, kRubber, 14);
            rod(w.h.things.at(c).of(K::Brushed), c + kUp * .1f, c + kUp * .105f, .20f, .20f, kSteel, 12);
        }
        solidOn(w.s, b, w.x(garage, 3, 37.4f), w.x(garage, 3, 38.3f), 0, .8f, .2f, .9f, Surface::Default);
    }
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 2; ++k)
            flat(w.h, w.h.form(36, 33).of(K::Plaster), 35.6f, 41.6f, 26.3f + (k ? 11.0f : 0) + (i < 2 ? 0.0f : 3.6f),
                    26.42f + (k ? 11.0f : 0) + (i < 2 ? 0.0f : 3.6f), .055f, true, kPaper);
    for (float u : { 28.0f, 34.0f, 40.0f })
        for (float v : { 30.0f, 37.0f }) tubes(w, u, 4.8f, v, 1.6f, true, v < 32 ? 120.0f : 0.0f);
    extinguisher(w, w.wallOf(garage, 1), w.x(garage, 1, 37.6f));
    signOver(w, w.wallOf(garage, 0), w.x(garage, 0, 34), 3.6f, .3f, "BACK IN", kSlate, kPaper);
    const Face g = w.outer(rear, 1);
    signOver(w, g, w.on(rear, 1, 33.3f), 4.35f, .42f, "PATROL CARS ONLY", kNavy * 1.4f, kPaper);
    {
        nya::lantern(w.s, g, w.on(rear, 1, 29.4f), 3.0f, .5f, kIron);
    }
    w.label("47th Precinct", C, 8);
}

void firehouse(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 131);
    const float W = plan.w, R = W - .4f;
    const int front = w.volume({ 0, W, 0, 10.4f, .9f, 29.0f }, K::Brick, kBrick, 1.1f);
    w.base(front, K::Brick, kRed * .8f, 4.7f);
    Finish bay_ = finish(kTileWhite * .95f, 1.4f, kRed * .8f, Ground::Plain, kConcrete * .85f, Vec3());
    bay_.dress.skin = K::Stone;
    bay_.dress.dadoSkin = K::Stone;
    bay_.ceiling = kWhitewash;
    Finish home = finish(kCream, 1.1f, kOak * 1.2f, Ground::Checks, Vec3(.52f, .50f, .44f), kRed * .7f);
    home.grain = .45f;
    Finish sleep = finish(kSage * 1.8f, 1.0f, kOak * 1.2f, Ground::Boards, kOak * 1.25f, kOak);
    Finish wet = finish(kTileWhite, 1.6f, kMint * 1.1f, Ground::Checks, kTileWhite, kSlate * 2.0f);
    wet.dress.dadoSkin = K::Stone;
    wet.grain = .3f;
    const Box3 hole{ 7.7f, 9.1f, 4.6f, 5.0f, 12.6f, 14.0f };
    const int bay = w.space({ .4f, R, .04f, 4.6f, 1.3f, 17.0f }, bay_, "Engine bay", .26f, .45f);
    const int kitchen = w.space({ .4f, 7.3f, kFoot, 3.6f, 17.4f, 28.6f }, home, "Fire house kitchen", .26f, .6f);
    const int well = w.space({ 7.7f, R, kFoot, 8.4f, 17.4f, 24.0f }, home, "Fire house stair", .22f, .55f);
    const int bunks = w.space({ .4f, R, 5.0f, 8.4f, 1.3f, 17.0f }, sleep, "Bunk room", .22f, .7f);
    const int wash = w.space({ .4f, 7.3f, 5.0f, 8.0f, 17.4f, 28.6f }, wet, "Fire house washroom", .26f, .55f);
    w.at(bay).above.push_back(hole);
    w.at(bunks).holes.push_back(hole);
    w.carve(hole);
    w.door(bay, 0, 1.1f, 5.5f, 4.0f, kRed, .18f);
    w.door(bay, 0, 8.0f, 9.2f, 2.4f, kRed, .12f);
    w.door(bay, 2, 3.4f, 4.8f, 2.4f, kOak, .10f);
    w.door(kitchen, 1, 17.6f, 18.65f, 2.2f, kOak, .09f);
    w.door(bunks, 2, 8.4f, 9.5f, 2.2f, kOak, .09f);
    w.leafed(bunks, 2, 3.0f, 4.1f, kOak * 1.2f);
    w.windows(front, 0, .5f, W - .5f, 4, 1.3f, 6.0f, 8.1f, 2, 3, kWhitewash, kLime);
    w.window(front, 0, 8.0f, 9.2f, 2.9f, 3.6f, 3, 1, kRed, kLime);
    w.windows(front, 2, 1.0f, 7.0f, 3, 1.3f, 1.4f, 3.0f, 2, 2, kWhitewash, kLime);
    w.windows(front, 2, 1.0f, 7.0f, 3, 1.1f, 6.4f, 7.6f, 2, 2, kWhitewash, kLime);
    w.raise();

    const Face f = w.outer(front, 0);
    Mesh& st = w.s.fine.at(f.at(5, 0, 0)).of(K::Stone);
    course(w, f, 0, W, 4.7f, .26f, .22f, kLime);
    bar(st, f, .8f, W - .8f, 5.05f, 5.62f, 0, .08f, kLime, 0);
    named(w.s.fine.at(f.at(5, 0, 0)).of(K::Enamel), f, .5f * W, 5.16f, .36f, W - 2.4f, "ENGINE COMPANY 41", .10f, kRed);
    course(w, f, 0, W, 8.9f, .22f, .20f, kLime);
    course(w, f, 0, W, 9.9f, .5f, .5f, kLime);
    dentils(st, f, .1f, W - .1f, 9.72f, .16f, .16f, .16f, 0, .2f, kLime);
    quoins(w, f, 0, 5.0f, 9.7f, .55f, kLime, false);
    quoins(w, f, W, 5.0f, 9.7f, .55f, kLime, true);
    for (float x : { .55f, 6.05f }) {
        bar(st, f, x - .28f, x + .28f, 0, 4.2f, 0, .14f, kLime);
        bar(st, f, x - .34f, x + .34f, 0, .7f, 0, .22f, kGranite);
    }
    bar(st, f, .27f, 6.33f, 4.2f, 4.5f, 0, .2f, kLime);
    nya::lantern(w.s, f, 6.75f, 2.9f, .6f, kRed * .6f);
    nya::lantern(w.s, f, 9.85f, 2.9f, .6f, kRed * .6f);
    { // the drum the door is rolled up on, and a bell that says when
        Mesh& m = w.h.form(3.3f, 2).of(K::Metal);
        rod(m, w.h.at(1.0f, 4.32f, 1.62f), w.h.at(5.6f, 4.32f, 1.62f), .25f, .25f, kRed * .9f, 14);
        for (float u : { 1.0f, 5.6f }) crate(m, w.stand(u, 0, 1.6f, kToFront), -.05f, .05f, .04f, 4.6f, -.10f, .10f, kSteel * .6f);
        NyPart& q = w.s.fine.at(f.at(7.2f, 0, 0));
        lathe(q.of(K::Bronze), f.at(7.15f, 3.55f, .22f), { { .16f, 0 }, { .14f, .05f }, { .09f, .15f }, { .04f, .20f }, { 0, .2f } }, kBrass * 1.3f,
                12);
        beam(q.of(K::Ironwork), f.at(7.15f, 3.78f, 0), f.at(7.15f, 3.78f, .26f), .025f, kIron);
    }
    // The hose tower stands over the back of the house.
    {
        const float y = 10.4f;
        w.s.box(w.s.of(K::Brick), .3f, 3.1f, y, y + 4.6f, 25.6f, 28.6f, kBrick, &kRoof);
        for (int i = 0; i < 4; ++i) {
            const Face t = plan.wall(i, .3f, 3.1f, 25.6f, 28.6f);
            for (int k = 0; k < 6; ++k)
                bar(w.s.of(K::Ironwork), t, .5f, t.len - .5f, y + 2.6f + .24f * (float)k, y + 2.74f + .24f * (float)k, 0, .05f, kIron);
            moulding(w.s.of(K::Stone), t, 0, t.len, y + 4.4f, cornice(.3f, .2f), kLime, 1, 1);
        }
    }

    // ---- the engine, the pole, the coats
    vehicle(w, w.stand(3.3f, .04f, 2.5f, kToFront), Wheels::Engine);
    look(w, w.stand(3.3f, .04f, 2.5f, kToFront), 0, .85f, "Engine 41");
    {
        const Vec3 a = w.h.at(8.4f, .04f, 13.3f);
        NyPart& q = w.h.things.at(a);
        rod(q.of(K::Bronze), a, a + kUp * 8.3f, .045f, .045f, kBrass * 1.25f, 10);
        lathe(q.of(K::Moulded), a, { { .62f, 0 }, { .60f, .10f }, { 0, .11f } }, kRubber * 2.2f, 16);
        lathe(q.of(K::Bronze), a + kUp * 4.96f, { { .10f, .0f }, { .05f, .05f } }, kBrass, 10);
        w.s.solid(8.33f, 8.47f, .04f, 8.3f, 13.23f, 13.37f, Surface::Metal);
        Mesh& m = w.h.form(8, 13).of(K::Wood);
        const Plan& p = plan;
        auto rim = [&](const Vec3& n, float u0, float v0, float u1, float v1) {
            facing(m, n, p.at(u0, 4.6f, v0), p.at(u1, 4.6f, v1), p.at(u1, 5.0f, v1), p.at(u0, 5.0f, v0), kOak);
        };
        rim(p.in, hole.u0, hole.v0, hole.u1, hole.v0);
        rim(-p.in, hole.u0, hole.v1, hole.u1, hole.v1);
        rim(p.r, hole.u0, hole.v0, hole.u0, hole.v1);
        rim(-p.r, hole.u1, hole.v0, hole.u1, hole.v1);
        const float y = 5.0f;
        railing(w.h, w.h.at(7.65f, y, 12.55f), w.h.at(9.15f, y, 12.55f), 1.0f, nya::Rail::Iron);
        railing(w.h, w.h.at(9.15f, y, 12.55f), w.h.at(9.15f, y, 14.05f), 1.0f, nya::Rail::Iron);
        railing(w.h, w.h.at(9.15f, y, 14.05f), w.h.at(7.65f, y, 14.05f), 1.0f, nya::Rail::Iron);
        w.h.lift(7.2f, y, 13.3f, kToRight, 7.2f, .04f, 14.2f, "Slide down the pole");
        w.h.lift(7.2f, .04f, 14.2f, kToRight, 7.2f, y, 13.3f, "Climb back up the pole");
    }
    turnout(w, w.wallOf(bay, 1), w.x(bay, 1, 11.6f), 9);
    signOver(w, w.wallOf(bay, 1), w.x(bay, 1, 9.2f), 2.6f, .18f, "FIRST IN LAST OUT", kSlate, kGold);
    for (float v : { 5.0f, 8.0f, 13.6f }) hoseRack(w, w.wallOf(bay, 3), w.x(bay, 3, v), 1.9f, .42f);
    {
        const Face b = w.wallOf(bay, 2);
        desk(w, w.stand(2.0f, .04f, 13.4f, kToFront), 1.4f, Desk::Clerk, false);
        deskChair(w, w.stand(2.0f, .04f, 14.8f, kToFront), kLeather);
        painting(w.h, b, w.x(bay, 2, 1.8f), 1.4f, 2.0f, 1.5f, Picture::Chart, kOak);
        serve(w, w.stand(2.0f, .04f, 13.4f, kToFront), 0, .7f, NyUse::Work, kGuide, "Walk the hydrants of the district");
        clockOn(w, b, w.x(bay, 2, 6.2f), 3.2f, .3f);
        Mesh& m = w.h.things.at(b.at(6.2f, 0, 0)).of(K::Metal);
        for (int i = 0; i < 3; ++i) {
            const float x = w.x(bay, 2, 5.6f + .5f * (float)i);
            lathe(m, b.at(x, 1.7f, .12f), { { .13f, 0 }, { .11f, .05f }, { .06f, .13f }, { 0, .16f } }, kBrass * 1.2f, 10);
        }
    }
    for (float v : { 4.0f, 9.0f, 14.6f }) {
        tubes(w, 6.9f, 4.6f, v, 1.6f, false, 140);
        tubes(w, 1.1f, 4.6f, v, 1.6f, false);
    }

    // ---- the kitchen: one long table, the stove, somebody's chilli
    {
        const Face t = w.stand(2.9f, kFoot, 22.2f, kToRight);
        NyPart& q = w.thing(t);
        crate(q.of(K::Wood), t, -2.3f, 2.3f, .71f, .76f, -.48f, .48f, kOak * 1.5f, 0);
        for (float x : { -2.0f, 2.0f }) crate(q.of(K::Wood), t, x - .06f, x + .06f, 0, .71f, -.36f, .36f, kOak);
        solidOn(w.s, t, -2.3f, 2.3f, 0, .76f, -.45f, .45f);
        for (int i = 0; i < 8; ++i) {
            const float x = -1.7f + 1.13f * (float)(i % 4), e = i < 4 ? -1.0f : 1.0f;
            const Face c{ t.at(x, 0, .74f * e), t.r * -e, t.n * -e, 0 };
            chair(q, c, Seat::Slat, i % 3 ? kOak * 1.2f : kRed);
            lathe(q.of(K::Plaster), t.at(x, .76f, .27f * e), { { .06f, 0 }, { .12f, .02f }, { .06f, .012f }, { 0, .01f } }, kTileWhite, 9);
            if (i == 1) sit(w, c, 0, 0, "A place at the long table");
        }
        lathe(q.of(K::Brushed), t.at(.1f, .76f, 0), { { .16f, 0 }, { .17f, .20f }, { .15f, .20f }, { .14f, .10f }, { 0, .10f } }, kSteel, 12);
        lathe(q.of(K::Moulded), t.at(-.8f, .76f, .05f), { { .04f, 0 }, { .045f, .13f }, { .015f, .19f }, { 0, .19f } }, kRed, 8);
        lathe(q.of(K::Plaster), t.at(.7f, .76f, -.04f), { { .10f, 0 }, { .15f, .07f }, { .13f, .07f }, { 0, .03f } }, kOak, 10);
    }
    {
        const Face b = w.wallOf(kitchen, 2);
        buffet(w, shifted(b, w.x(kitchen, 2, 3.6f), .65f), -3.0f, .2f, .92f, .63f, K::Wood, kSage * 1.1f, kOak * 1.6f, 5);
        const Face s = shifted(b, w.x(kitchen, 2, 4.5f));
        NyPart& q = w.thing(s);
        Mesh& m = q.of(K::Metal);
        crate(m, s, -.62f, .62f, 0, .92f, .02f, .72f, kSteel, kNoFoot);
        crate(m, s, -.62f, .62f, .92f, 1.25f, .02f, .10f, kSteel, 0);
        for (int i = 0; i < 2; ++i) bar(m, s, -.56f + .58f * (float)i, -.02f + .58f * (float)i, .14f, .62f, .72f, .74f, kSlate, 0);
        for (int i = 0; i < 5; ++i)
            rod(m, s.at(-.44f + .22f * (float)i, .78f, .72f), s.at(-.44f + .22f * (float)i, .78f, .76f), .03f, .03f, kBlack, 7);
        for (int i = 0; i < 6; ++i) {
            const Vec3 c = s.at(-.4f + .4f * (float)(i % 3), .925f, .24f + .28f * (float)(i / 3));
            rod(m, c, c + kUp * .02f, .13f, .13f, kBlack, 10);
        }
        lathe(m, s.at(-.4f, .945f, .5f), { { .15f, 0 }, { .16f, .22f }, { .165f, .22f }, { .02f, .26f }, { .02f, .29f }, { 0, .29f } }, kSteel * 1.2f,
                11);
        lathe(m, s.at(.4f, .945f, .24f), { { .10f, 0 }, { .13f, .06f }, { .12f, .06f }, { 0, .02f } }, kBlack, 10);
        crate(m, s, -.75f, .75f, 1.95f, 2.4f, .02f, .7f, kSteel * .9f, 0);
        crate(m, s, -.3f, .3f, 2.4f, 3.45f, .02f, .4f, kSteel * .9f, 0);
        solidOn(w.s, s, -.62f, .62f, 0, .92f, 0, .72f, Surface::Metal);
        const Face r = shifted(b, w.x(kitchen, 2, 6.3f));
        crate(w.thing(r).of(K::Enamel), r, -.45f, .45f, .06f, 1.85f, .02f, .72f, kWhitewash);
        for (float y : { .1f, 1.3f }) bar(w.thing(r).of(K::Enamel), r, -.43f, .43f, y, y < 1 ? 1.26f : 1.82f, .72f, .75f, kWhitewash * 1.05f, 0);
        crate(w.thing(r).of(K::Chrome), r, -.38f, -.35f, .8f, 1.7f, .75f, .80f, kChrome, 0);
        solidOn(w.s, r, -.45f, .45f, 0, 1.85f, 0, .75f, Surface::Metal);
    }
    {
        const Face b = w.wallOf(kitchen, 3);
        sofa(w, shifted(b, w.x(kitchen, 3, 18.6f), .5f), 1.9f, kLeather);
        monitorOn(w, w.wallOf(kitchen, 1), w.x(kitchen, 1, 21.2f), 1.5f, 1.0f, .08f, 3);
        painting(w.h, b, w.x(kitchen, 3, 23.6f), 1.4f, 1.3f, .9f, Picture::Portrait, kOak);
        board(w, b, w.x(kitchen, 3, 25.8f), 1.3f, 1.0f, .9f, false);
    }
    dish(w, 2.9f, 3.6f, 20.6f, 110, kRed * .8f, 1.2f);
    dish(w, 2.9f, 3.6f, 23.8f, 110, kRed * .8f, 1.2f);
    tubes(w, 3.6f, 3.6f, 27.4f, 1.5f, true, 70);

    // ---- upstairs
    w.dogleg(w.at(well).b, kFoot, 5.0f, kOak * 1.5f, kWhitewash, nya::Rail::Iron);
    globe(w, 9, 8.4f, 21.4f, .18f, 120, .9f);
    globe(w, 9, 2.2f + 2.6f, 17.9f, .01f, 0, .01f);
    for (int i = 0; i < 4; ++i) {
        bed(w, w.stand(.45f, 5.0f, 2.6f + 2.5f * (float)i, kToRight), Bed::Bunk, i & 1 ? kRed * .7f : kNavy * 2.6f);
        if (i < 3) bed(w, w.stand(R - .05f, 5.0f, 2.6f + 2.5f * (float)i, kToLeft), Bed::Bunk, i & 1 ? kNavy * 2.6f : kRed * .7f);
    }
    lockers(w, w.wallOf(bunks, 3), w.x(bunks, 3, 12.0f), 13, kRed * .7f);
    {
        const Face c = w.stand(5.3f, 5.0f, 9.6f, kToFront);
        chair(w.thing(c), c, Seat::Club, kLeather);
        sit(w, c, 0, 0, "A chair in the bunk room");
        rug(w, 3.8f, 6.8f, 6.5f, 11.0f, 5.0f, kRed * .5f, kNavy * 2);
    }
    signOver(w, w.wallOf(bunks, 2), w.x(bunks, 2, 6.2f), 2.5f, .18f, "POLE FIRST QUESTIONS LATER", kOak * .6f, kGold);
    for (float v : { 4.0f, 9.5f, 15.2f }) globe(w, 5.3f, 8.4f, v, .2f, 85, .6f);
    stall(w, w.wallOf(wash, 3), w.x(wash, 3, 18.4f), 4, 1.05f, kSage);
    for (int i = 0; i < 5; ++i) basin(w, w.wallOf(wash, 1), w.x(wash, 1, 19.6f + .9f * (float)i), true);
    for (int i = 0; i < 4; ++i) shower(w, w.wallOf(wash, 2), w.x(wash, 2, 1.3f + 1.4f * (float)i));
    bench(w, w.wallOf(wash, 1), w.x(wash, 1, 27.6f), w.x(wash, 1, 24.6f), kOak * 1.3f, false);
    tubes(w, 3.8f, 8.0f, 20.6f, 1.5f, true, 100);
    tubes(w, 3.8f, 8.0f, 26.0f, 1.5f, true, 100);
    w.label("Engine Company 41", .5f * W, 10);
}

}} // namespace pm::nyciv
