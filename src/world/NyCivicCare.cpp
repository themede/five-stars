// NyCivicCare.cpp - a hospital: the ambulance comes in off the avenue on one side, the
// worried come in by the other, and the quiet rooms lie at the back.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
const Vec3 kCalm(.30f, .46f, .44f), kCloth(.38f, .52f, .54f), kSand(.60f, .53f, .42f);

// A curtain round a bed, hung from a rail: three sides of a box, drawn back by `open`.
void bedCurtain(Works& w, const Face& f, float half, float deep, float open, const Vec3& col) {
    NyPart& q = w.h.things.at(f.at(0, 0, 1));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const float y = 2.28f;
    for (float e : { -half, half }) {
        beam(m, f.at(e, y, .05f), f.at(e, y, deep), .014f, kChrome);
        beam(m, f.at(e, y, deep), f.at(e, y + .9f, deep), .010f, kChrome);
    }
    beam(m, f.at(-half, y, deep), f.at(half, y, deep), .014f, kChrome);
    const Face side{ f.at(-half, 0, 0), f.n, -f.r, deep }, end = shifted(f, 0, deep);
    curtain(p, side, .06f, .06f + (deep - .1f) * (1 - open), .32f, y, 0, .035f, .16f, col, true);
    if (open < .8f) curtain(p, end, -half + .03f, -half + .06f + 2 * half * (.55f - .5f * open), .32f, y, 0, .035f, .16f, col, true);
}
// What is over the head of every bed: a rail with sockets, a call button, a light.
void bedHead(Works& w, const Face& f, float x) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    Mesh& m = q.of(K::Metal);
    bar(m, f, x - .75f, x + .75f, 1.32f, 1.50f, .03f, .09f, kWhitewash, 0);
    for (int i = 0; i < 6; ++i) {
        const float a = x - .62f + .24f * (float)i;
        if (i < 2)
            rod(m, f.at(a, 1.41f, .09f), f.at(a, 1.41f, .13f), .03f, .03f, i ? kMint : kRed, 9);
        else
            bar(m, f, a - .04f, a + .04f, 1.37f, 1.45f, .09f, .10f, kSteel, 0);
    }
    bar(q.of(K::Plaster), f, x - .45f, x + .45f, 1.86f, 1.96f, .0f, .13f, kWhitewash, 0);
    bar(q.glow, f, x - .42f, x + .42f, 1.965f, 1.985f, .02f, .11f, kWarm, 0);
}
void plateGlow(Works& w, const Face& f, float x, float y, int bone) { // a photograph of somebody's inside on a lit glass
    NyPart& q = w.h.things.at(f.at(x, y, 0));
    bar(q.of(K::Brushed), f, x - .27f, x + .27f, y, y + .66f, 0, .07f, kSteel, 0);
    panel(q.glow, f, x - .24f, x + .24f, y + .03f, y + .63f, .076f, Vec3(.06f, .10f, .15f));
    const Vec3 c(.62f, .72f, .80f);
    auto s = [&](float a, float b, float a1, float b1, float t) { beam(q.glow, f.at(x + a, y + b, .084f), f.at(x + a1, y + b1, .084f), t, c); };
    if (bone == 0) {
        s(0, .08f, 0, .58f, .012f);
        for (int i = 0; i < 6; ++i)
            for (float e : { -1.0f, 1.0f }) {
                const float h = .18f + .06f * (float)i, r = .17f - .012f * (float)i;
                s(.01f * e, h + .04f, r * e, h + .02f, .006f);
                s(r * e, h + .02f, .8f * r * e, h - .04f, .006f);
            }
    } else if (bone == 1) {
        s(-.02f, .05f, -.02f, .22f, .016f);
        s(.03f, .05f, .03f, .22f, .013f);
        for (int i = 0; i < 5; ++i) {
            const float a = -.5f + .25f * (float)i;
            Vec3 p(.09f * std::sin(a), .26f + .03f * std::cos(a), 0);
            for (int k = 0; k < 4; ++k) {
                const float l = k ? .055f - .007f * (float)k : .10f;
                const Vec3 n = p + Vec3(std::sin(a) * l, std::cos(a) * l, 0);
                s(p.x, p.y, n.x, n.y, .008f);
                p = n + Vec3(std::sin(a), std::cos(a), 0) * .008f;
            }
        }
    } else {
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
            s(.15f * std::sin(a), .37f + .19f * std::cos(a), .15f * std::sin(b), .37f + .19f * std::cos(b), .010f);
        }
        for (float e : { -.06f, .06f })
            for (int i = 0; i < 8; ++i) {
                const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
                s(e + .035f * std::sin(a), .35f + .03f * std::cos(a), e + .035f * std::sin(b), .35f + .03f * std::cos(b), .006f);
            }
        s(-.05f, .22f, .05f, .22f, .008f);
    }
}
// A pointed window of coloured glass with the evening behind it.
void stained(Works& w, const Face& f, float cx, float y, float half, float high, uint32_t seed) {
    NyPart& q = w.h.form(18, 40);
    Mesh& st = q.of(K::Stone);
    const float spring = y + high - 1.25f * half;
    nyshop::Dice g(seed);
    auto edge = [&](float yy) {
        if (yy <= spring) return half;
        const float t = clampf((yy - spring) / (1.25f * half), 0.0f, 1.0f);
        return half * (1 - t * t);
    };
    static const Vec3 pane[6] = { { .08f, .16f, .62f }, { .66f, .10f, .08f }, { .78f, .56f, .12f }, { .10f, .44f, .26f }, { .40f, .14f, .50f },
        { .52f, .68f, .78f } };
    const int rows = 13, cols = 6;
    for (int i = 0; i < rows; ++i) {
        const float a = y + high * (float)i / (float)rows, b = y + high * (float)(i + 1) / (float)rows - .025f, ea = edge(a), eb = edge(b);
        for (int k = 0; k < cols; ++k) {
            const float s = -1 + 2.0f * (float)k / (float)cols, t = -1 + 2.0f * (float)(k + 1) / (float)cols;
            if (std::min(ea, eb) < .10f) continue;
            const float r = std::hypot((s + t) * .5f * half, .5f * (a + b) - (y + .62f * high));
            const int hue = r < .42f * half                         ? 2
                            : r < .85f * half                       ? 1
                            : (i + k * (seed & 1 ? 1 : 2)) % 3 == 0 ? 0
                            : g.chance(.3f)                         ? 4
                            : g.chance(.4f)                         ? 5
                                                                    : 0;
            facing(q.glow, f.n, f.at(cx + s * ea + .012f, a, .02f), f.at(cx + t * ea - .012f, a, .02f), f.at(cx + t * eb - .012f, b, .02f),
                    f.at(cx + s * eb + .012f, b, .02f), pane[hue] * g.in(.65f, 1.0f));
        }
        for (float e : { -1.0f, 1.0f })
            beam(st, f.at(cx + e * (ea + .07f), a - .01f, .05f), f.at(cx + e * (eb + .07f), b + .035f, .05f), .075f, kLime);
    }
    panel(st, f, cx - half, cx + half, y, spring, .008f, kBlack);
    bar(st, f, cx - half - .2f, cx + half + .2f, y - .16f, y - .02f, 0, .22f, kLime, 0);
}
}

void hospital(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 509);
    const float W = plan.w, R = W - .4f;
    const int front = w.volume({ 0, W, 0, 18.4f, .9f, 23.55f }, K::Stone, kWhitewash * .92f, 1.0f),
              rear = w.volume({ 0, W, 0, 7.6f, 23.55f, 47.5f }, K::Brick, kBrickBuff, .9f);
    w.base(front, K::Stone, kCalm * .9f, .9f);
    w.base(rear, K::Stone, kCalm * .9f, .6f);
    Finish pub = finish(kWhitewash, 1.2f, kCalm, Ground::Tiles, Vec3(.46f, .52f, .50f), Vec3());
    pub.dress.dadoSkin = K::Stone;
    pub.dress.crown = 0;
    pub.grain = .8f;
    Finish ward_ = finish(kCream * .98f, 1.1f, kSage * 1.7f, Ground::Checks, Vec3(.60f, .62f, .58f), Vec3(.42f, .52f, .50f));
    ward_.dress.crown = 0;
    ward_.grain = .6f;
    ward_.dress.dadoSkin = K::Plaster;
    Finish clean = finish(kTileWhite, 2.2f, kMint * 1.1f, Ground::Plain, Vec3(.36f, .48f, .45f), Vec3());
    clean.dress.skin = K::Stone;
    clean.dress.dadoSkin = K::Stone;
    clean.dress.crown = 0;
    clean.ceiling = kWhitewash;
    Finish dock = finish(kTileWhite * .9f, 1.2f, kCalm * .8f, Ground::Plain, kConcrete * .85f, Vec3());
    dock.dress.crown = 0;
    dock.dress.dadoSkin = K::Stone;
    Finish pray = finish(Vec3(.46f, .44f, .42f), 1.0f, kWalnut * 1.4f, Ground::Tiles, Vec3(.34f, .28f, .24f), Vec3());
    pray.dress.skin = K::Stone;
    pray.dress.crown = .3f;
    pray.grain = .7f;
    pray.ceiling = Vec3(.12f, .16f, .30f);
    const int lobby = w.space({ .4f, 14.1f, kFoot, 4.2f, 1.3f, 11.0f }, pub, "Hospital reception", .33f, .55f),
              bay = w.space({ 14.5f, R, .04f, 4.4f, 1.3f, 11.0f }, dock, "Ambulance bay", .24f, .4f);
    const int ray = w.space({ .4f, 7.6f, kFoot, 3.4f, 11.4f, 23.2f }, clean, "X-ray room", .16f, .75f),
              er = w.space({ 8.0f, R, kFoot, 3.5f, 11.4f, 23.2f }, ward_, "Emergency room", .33f, .55f);
    const int corr = w.space({ 11.5f, 14.3f, kFoot, 3.3f, 23.9f, 47.0f }, pub, "Hospital corridor", .3f, .5f);
    const int wardA = w.space({ .4f, 11.1f, kFoot, 3.9f, 23.9f, 36.0f }, ward_, "Ward A", .33f, .65f),
              wardB = w.space({ 14.7f, R, kFoot, 3.9f, 23.9f, 36.0f }, ward_, "Children's ward", .33f, .65f);
    const int theatre_ = w.space({ 14.7f, R, kFoot, 4.0f, 36.4f, 47.0f }, clean, "Operating theatre", .28f, .6f),
              chapel = w.space({ .4f, 11.1f, kFoot, 6.4f, 36.4f, 47.0f }, pray, "Hospital chapel", .14f, .8f);
    w.door(lobby, 0, 5.4f, 8.2f, 2.8f, kSteel, .12f);
    w.door(bay, 0, 18.0f, 23.4f, 4.0f, kRed, .16f);
    w.door(lobby, 2, 10.0f, 12.4f, 2.6f, kSteel, .10f);
    w.door(bay, 2, 23.8f, 26.2f, 2.6f, kRed, .12f);
    w.leafed(er, 3, 13.0f, 14.3f, kCalm * 1.5f, true);
    w.door(corr, 0, 11.8f, 14.0f, 2.6f, kSteel, .10f);
    w.door(corr, 3, 28.6f, 30.4f, 2.4f, kSteel, .09f);
    w.door(corr, 1, 28.6f, 30.4f, 2.4f, kSteel, .09f);
    w.door(corr, 1, 40.0f, 41.8f, 2.4f, kRed, .10f);
    w.door(corr, 3, 41.0f, 42.6f, 2.5f, kWalnut * 1.4f, .14f);
    w.windows(front, 0, .8f, 5.0f, 2, 1.5f, 1.2f, 3.3f, 2, 2, kSteel, kLime);
    w.windows(front, 0, 8.6f, 13.8f, 2, 1.5f, 1.2f, 3.3f, 2, 2, kSteel, kLime);
    for (int i = 0; i < 3; ++i) {
        const float y = 6.4f + 3.8f * (float)i;
        w.windows(front, 0, 1.0f, W - 1.0f, 9, 1.7f, y, y + 1.9f, 2, 2, kSteel, kLime);
        w.windows(front, 1, 1.4f, 23.0f, 7, 1.6f, y, y + 1.9f, 2, 2, kSteel, kLime);
        w.windows(front, 3, 1.4f, 23.0f, 7, 1.6f, y, y + 1.9f, 2, 2, kSteel, kLime);
    }
    w.windows(rear, 3, 24.4f, 35.6f, 3, 1.7f, 1.35f, 3.3f, 2, 2, kSteel, kLime);
    w.windows(rear, 1, 24.4f, 35.6f, 3, 1.7f, 1.35f, 3.3f, 2, 2, kSteel, kLime);
    w.raise();

    const Face f = w.outer(front, 0);
    {
        NyPart& q = w.s.fine.at(f.at(9, 0, 0));
        Mesh &m = q.of(K::Metal), &st = q.of(K::Stone);
        for (float y : { 5.7f, 9.5f, 13.3f }) bar(st, f, 0, W, y, y + .22f, 0, .12f, kLime, 0);
        course(w, f, 0, W, 17.3f, .7f, .6f, kLime);
        bar(m, f, 4.4f, 9.2f, 3.35f, 3.65f, 0, 2.2f, kCalm * 1.2f, 0);
        for (float x : { 4.7f, 8.9f }) {
            rod(m, f.at(x, 0, 2.05f), f.at(x, 3.35f, 2.05f), .06f, .06f, kSteel, 9);
            w.s.out.solid(f.at(x, 1.6f, 2.05f), Vec3(.07f, 1.6f, .07f), Surface::Metal);
        }
        bar(m, f, 17.2f, 24.2f, 4.45f, 5.35f, 0, .22f, kRed, 0);
        named(q.glow, f, 20.7f, 4.62f, .5f, 6.4f, "EMERGENCY", .23f, kDay);
        named(q.of(K::Metal), f, 6.8f, 4.3f, .62f, 11.8f, "HARBOR HILL HOSPITAL", .06f, kCalm * .7f);
        crate(m, f, 14.05f, 14.35f, 5.95f, 9.0f, .02f, 1.5f, kWhitewash, 0);
        const Face l{ f.at(14.05f, 0, 0), f.n, -f.r, 1.5f }, r{ f.at(14.35f, 0, 1.5f), -f.n, f.r, 1.5f };
        for (const Face& e : { l, r }) {
            panel(q.glow, e, .58f, .92f, 6.5f, 8.5f, .012f, Vec3(.95f, .10f, .08f));
            panel(q.glow, e, .08f, .58f, 7.33f, 7.67f, .012f, Vec3(.95f, .10f, .08f));
            panel(q.glow, e, .92f, 1.42f, 7.33f, 7.67f, .012f, Vec3(.95f, .10f, .08f));
        }
        w.s.lamp(f.at(6.8f, 2.9f, 1.2f), 120, 12);
        for (float x : { 5.8f, 7.8f }) ball(q.glow, f.at(x, 3.34f, 1.2f), Vec3(.16f, .05f, .16f), kDay, 3, 9);
        w.h.lamp(f.at(20.7f, 3.9f, 1.6f), 90, 12, Vec3(1.0f, .5f, .45f));
        roofPlant(w.s, 3, W - 3, 4, 21, 18.4f, 3, false);
        for (float x : { 17.6f, 23.9f }) {
            rod(m, f.at(x, 0, .5f), f.at(x, 1.0f, .5f), .09f, .09f, kGold, 9);
            w.s.out.solid(f.at(x, .5f, .5f), Vec3(.09f, .5f, .09f), Surface::Metal);
        }
    }

    // ---- reception: chairs in rows, a desk, a fish tank nobody has cleaned
    {
        const Face d = w.stand(9.9f, kFoot, 6.4f, kToLeft);
        buffet(w, d, -2.4f, 2.4f, 1.1f, .7f, K::SignBoard, kCalm * 1.3f, kWhitewash, 5);
        for (float x : { -1.2f, 1.1f }) {
            monitorOn(w, turnedBack(shifted(d, x, -.3f, 1.1f)), 0, .06f, .44f, 0, 0);
            deskChair(w, shifted(d, x, -1.4f), kCalm);
        }
        papers(w.thing(d).of(K::Plaster), d, -.2f, 1.1f, -.25f, 4, 6);
        serve(w, d, 0, .8f, NyUse::Work, kParcels, "Blood and parcels for the other side of town");
        signOver(w, w.wallOf(lobby, 1), w.x(lobby, 1, 6.4f), 2.6f, .24f, "RECEPTION", kCalm, kPaper);
        const Face b = w.wallOf(lobby, 1);
        stock(w.h, shifted(b, 0, .035f), w.x(lobby, 1, 8.8f), w.x(lobby, 1, 4.0f), 1.3f, 3, .34f, .3f, Goods::Papers, kWhitewash);
        for (int r = 0; r < 3; ++r) {
            const Face c = w.stand(3.4f, kFoot, 5.0f + 1.6f * (float)r, kToFront);
            NyPart& q = w.thing(c);
            for (int i = 0; i < 5; ++i) {
                const float x = -1.3f + .65f * (float)i;
                blob(q.of(K::Plaster), c.at(x, .43f, 0), c.r * .27f, kUp * .035f, c.n * .24f, i % 4 == r ? Vec3(.70f, .32f, .10f) : kCalm * 1.4f, 4,
                        10);
                block(q.of(K::Plaster), c.at(x, .70f, -.25f), c.r * .25f, kUp * .20f - c.n * .05f, c.n * .018f,
                        i % 4 == r ? Vec3(.70f, .32f, .10f) : kCalm * 1.4f);
            }
            crate(q.of(K::Brushed), c, -1.55f, 1.55f, .33f, .38f, -.04f, .04f, kSteel, 0);
            for (float x : { -1.3f, 1.3f }) crate(q.of(K::Brushed), c, x - .03f, x + .03f, 0, .34f, -.2f, .2f, kSteel, kNoFoot);
            solidOn(w.s, c, -1.6f, 1.6f, 0, .46f, -.24f, .2f);
            if (!r) sit(w, c, .65f, .55f, "Waiting to be called");
        }
        const Face t = shifted(w.wallOf(lobby, 3), w.x(lobby, 3, 3.0f));
        NyPart& q = w.thing(t);
        crate(q.of(K::Varnished), t, -.8f, .8f, 0, .80f, .02f, .5f, kWalnut * 1.5f);
        crate(q.glow, t, -.76f, .76f, .82f, 1.36f, .05f, .46f, Vec3(.05f, .28f, .36f), 0);
        crate(q.of(K::Enamel), t, -.8f, .8f, 1.38f, 1.44f, .02f, .5f, kBlack, 0);
        nyshop::Dice g(8);
        for (int i = 0; i < 9; ++i)
            blob(q.of(K::Plaster), t.at(g.in(-.65f, .65f), g.in(.95f, 1.28f), .468f), t.r * .045f, kUp * .022f, t.n * .008f,
                    i & 1 ? Vec3(.80f, .36f, .06f) : Vec3(.75f, .70f, .20f), 4, 7);
        solidOn(w.s, t, -.8f, .8f, 0, 1.44f, 0, .5f, Surface::Glass);
        look(w, t, 0, 1.0f, "Four goldfish and a castle");
        clockOn(w, w.wallOf(lobby, 2), w.x(lobby, 2, 8.4f), 3.0f, .26f);
        board(w, w.wallOf(lobby, 2), w.x(lobby, 2, 3.6f), 1.2f, 2.6f, 1.2f, false);
        palm(w.h, 1.2f, kFoot, 10.2f, 1.8f, kWhitewash);
        palm(w.h, 13.4f, kFoot, 2.0f, 1.8f, kWhitewash);
        signOver(w, w.wallOf(lobby, 2), w.x(lobby, 2, 11.2f), 2.95f, .20f, "EMERGENCY  WARDS  CHAPEL", kCalm, kPaper);
        wheelchair(w, w.stand(12.8f, kFoot, 9.8f, kToLeft));
        for (float v : { 3.6f, 7.8f })
            for (float u : { 3.4f, 7.6f, 11.6f }) tubes(w, u, 4.2f, v, 1.4f, true, (u < 7) == (v < 5) ? 100.0f : 0.0f);
    }
    // ---- the bay
    {
        vehicle(w, w.stand(20.6f, .04f, 2.3f, kToFront), Wheels::Ambulance);
        const Face b = w.wallOf(bay, 1);
        cabinets(w, b, w.x(bay, 1, 9.4f), 3, kWhitewash * .8f);
        trolley(w, w.stand(25.2f, .04f, 4.8f, kToFront), kCloth, 1);
        signOver(w, w.wallOf(bay, 2), w.x(bay, 2, 25.0f), 2.95f, .24f, "EMERGENCY", kRed, kPaper, true);
        extinguisher(w, w.wallOf(bay, 2), w.x(bay, 2, 22.6f));
        const Face l = w.wallOf(bay, 3);
        for (int i = 0; i < 6; ++i) {
            NyPart& q = w.h.things.at(l.at(2.0f + .5f * (float)i, 0, 0));
            rod(q.of(K::Metal), l.at(2.0f + .5f * (float)i, .06f, .16f), l.at(2.0f + .5f * (float)i, 1.35f, .16f), .11f, .11f,
                    i & 1 ? kMint * 1.2f : kSteel, 11);
            lathe(q.of(K::Bronze), l.at(2.0f + .5f * (float)i, 1.35f, .16f), { { .11f, 0 }, { .04f, .09f }, { .035f, .16f }, { 0, .17f } }, kBrass, 9);
        }
        bar(w.h.things.at(l.at(3.2f, 0, 0)).of(K::Brushed), l, 1.7f, 4.8f, .95f, 1.0f, .27f, .29f, kSteel, 0);
        solidOn(w.s, l, 1.8f, 4.7f, 0, 1.5f, 0, .29f, Surface::Metal);
        look(w, w.stand(20.6f, .04f, 8.4f, kToBack), 0, .6f, "An ambulance, still warm");
        for (float v : { 4.0f, 8.6f })
            for (float u : { 17.4f, 24.0f }) tubes(w, u, 4.4f, v, 1.4f, true, (u < 20) == (v < 6) ? 110.0f : 0.0f);
    }
    // ---- emergency: bays along two walls, the nurses in the middle
    {
        const Face b = w.wallOf(er, 1);
        for (int i = 0; i < 4; ++i) {
            const float x = w.x(er, 1, 13.0f + 2.85f * (float)i);
            const Face c = shifted(b, x);
            bed(w, c, Bed::Ward, kCloth);
            bedHead(w, b, x);
            bedCurtain(w, c, 1.25f, 2.6f, i == 1 ? .25f : .75f, kCloth * 1.2f);
            if (i % 2 == 0)
                vitals(w, b, x - .85f, .6f);
            else
                drip(w, b, x - .85f, .7f);
        }
        look(w, shifted(b, w.x(er, 1, 18.7f)), 0, 2.6f, "Bay three, much better now");
        const Face k = w.wallOf(er, 2);
        for (int i = 0; i < 2; ++i) {
            const float x = w.x(er, 2, 16.6f + 3.0f * (float)i);
            const Face c = shifted(k, x);
            bed(w, c, Bed::Ward, kMint * 1.2f);
            bedHead(w, k, x);
            bedCurtain(w, c, 1.25f, 2.6f, .6f, kCloth * 1.2f);
            vitals(w, k, x + .85f, .6f);
        }
        const Face d = w.stand(16.6f, kFoot, 15.2f, kToFront);
        buffet(w, d, -2.2f, 2.2f, 1.1f, .6f, K::SignBoard, kCalm * 1.3f, kWhitewash, 5);
        buffet(w, turnedBack(shifted(d, 0, -2.6f)), -2.2f, 2.2f, 1.1f, .6f, K::SignBoard, kCalm * 1.3f, kWhitewash, 5);
        for (float x : { -1.2f, .9f }) {
            monitorOn(w, turnedBack(shifted(d, x, -.25f, 1.1f)), 0, .06f, .44f, 0, x > 0 ? 2 : 0);
            deskChair(w, shifted(d, x, -1.3f), kCalm);
        }
        papers(w.thing(d).of(K::Plaster), d, -.2f, 1.1f, -.2f, 4, 31);
        serve(w, d, 0, .75f, NyUse::Look, 0, "The nurse on nights");
        trolley(w, w.stand(12.0f, kFoot, 20.8f, kToRight), kCloth, 2);
        wheelchair(w, w.stand(9.0f, kFoot, 20.6f, kToRight));
        basin(w, w.wallOf(er, 3), w.x(er, 3, 18.0f), true);
        stock(w.h, shifted(w.wallOf(er, 3), 0, .035f), w.x(er, 3, 21.9f), w.x(er, 3, 19.0f) + .1f, 1.2f, 3, .36f, .3f, Goods::Bottles, kWhitewash);
        clockOn(w, w.wallOf(er, 0), w.x(er, 0, 18.4f), 2.75f, .24f);
        signOver(w, w.wallOf(er, 2), w.x(er, 2, 12.9f), 2.9f, .2f, "WARDS", kCalm, kPaper);
        board(w, w.wallOf(er, 0), w.x(er, 0, 15.6f), 1.2f, 2.0f, 1.1f, false);
        for (float v : { 14.0f, 17.6f, 21.0f })
            for (float u : { 11.6f, 17.2f, 23.0f })
                tubes(w, u, 3.5f, v, 1.5f, true, u < 20 && v < 15 ? 80.0f : (u > 20 && v > 15 && v < 20) || (u < 12 && v > 20) ? 90.0f : 0.0f);
    }
    // ---- the X-ray room: a table under a head on a rail, plates on the glass
    {
        const Face t = w.stand(3.6f, kFoot, 16.0f, kToFront);
        NyPart& q = w.thing(t);
        Mesh& m = q.of(K::Metal);
        crate(m, t, -.35f, .35f, 0, .72f, -.5f, .5f, kSteel * .8f);
        crate(m, t, -1.1f, 1.1f, .72f, .84f, -.36f, .36f, kWhitewash, 0);
        crate(q.of(K::Plaster), t, -1.05f, 1.05f, .84f, .89f, -.32f, .32f, kSlate, 0);
        solidOn(w.s, t, -1.1f, 1.1f, 0, .89f, -.36f, .36f);
        beam(m, w.h.at(1.2f, 3.2f, 16.7f), w.h.at(6.6f, 3.2f, 16.7f), .05f, kSteel);
        for (float u : { 1.4f, 6.4f }) beam(m, w.h.at(u, 3.2f, 16.7f), w.h.at(u, 3.4f, 16.7f), .03f, kSteel);
        crate(m, t, -.22f, .22f, 3.0f - kFoot, 3.24f - kFoot, -.86f, -.55f, kSlate * 1.4f, 0);
        rod(m, t.at(0, 1.86f, -.70f), t.at(0, 2.86f, -.70f), .05f, .07f, kChrome, 9);
        crate(m, t, -.16f, .16f, 1.72f, 1.92f, -.80f, .12f, kWhitewash, 0);
        lathe(m, t.at(0, 1.50f, 0), { { .17f, 0 }, { .13f, .12f }, { .15f, .22f } }, kCalm * 1.4f, 12);
        const Face b = w.wallOf(ray, 3);
        for (int i = 0; i < 4; ++i) plateGlow(w, b, w.x(ray, 3, 13.6f + .75f * (float)i), 1.4f, i % 3);
        look(w, b, w.x(ray, 3, 14.7f), .8f, "Whose ribs these are, nobody wrote down");
        w.h.lamp(b.at(w.x(ray, 3, 14.7f), 1.7f, .9f), 22, 5, kCool);
        // The screen the operator stands behind, with a lead glass in it.
        const Face s = w.stand(3.4f, kFoot, 19.8f, kToFront);
        NyPart& p = w.thing(s);
        crate(p.of(K::Plaster), s, -2.8f, 1.0f, 0, 1.15f, -.06f, .06f, kCalm * 1.2f);
        crate(p.of(K::Plaster), s, -2.8f, 1.0f, 1.95f, 2.2f, -.06f, .06f, kCalm * 1.2f, 0);
        for (float x : { -2.75f, -.9f, .95f }) crate(p.of(K::Brushed), s, x - .05f, x + .05f, 1.15f, 1.95f, -.05f, .05f, kSteel, 0);
        solidOn(w.s, s, -2.8f, 1.0f, 0, 2.2f, -.06f, .06f);
        const Face c = w.stand(2.6f, kFoot, 20.6f, kToBack);
        crate(p.of(K::Brushed), c, -.9f, .9f, 0, .95f, -.02f, .4f, kSteel);
        solidOn(w.s, c, -.9f, .9f, 0, .95f, -.02f, .4f, Surface::Metal);
        nyshop::Dice g(3);
        for (int i = 0; i < 12; ++i)
            rod(i % 4 ? p.of(K::Metal) : p.glow, c.at(-.75f + .25f * (float)(i % 6), .95f, .1f + .16f * (float)(i / 6)),
                    c.at(-.75f + .25f * (float)(i % 6), .975f, .1f + .16f * (float)(i / 6)), .035f, .035f, i % 4 ? kBlack : Vec3(.9f, .3f, .05f), 9);
        cabinets(w, w.wallOf(ray, 2), w.x(ray, 2, 6.4f), 4, kSteel * .8f);
        const Face r = w.wallOf(ray, 0);
        rail(w, shifted(r, w.x(ray, 0, 4.0f), .5f), -.8f, .8f, 5, 12);
        for (float v : { 13.4f, 21.4f }) tubes(w, 4.0f, 3.4f, v, 1.4f, true, 90);
    }

    // ---- the corridor
    for (float v : { 26.0f, 31.6f, 37.4f, 43.4f })
        tubes(w, 12.9f, 3.3f, v, 1.4f, false, v < 27 || (v > 37 && v < 38) ? 100.0f : v > 43 ? 80.0f : 0.0f);
    {
        const Face l = w.wallOf(corr, 3), r = w.wallOf(corr, 1);
        for (int side : { 1, 3 }) {
            const Face& b = side == 1 ? r : l;
            struct Run {
                float a, b;
            };
            for (const Run& s : { Run{ 24.2f, 28.3f }, Run{ 30.7f, 39.6f }, Run{ side == 1 ? 42.2f : 43.0f, 46.8f } }) {
                const float a = w.x(corr, side, s.a), c = w.x(corr, side, s.b), e = side == 3 && s.a > 30 && s.a < 31 ? w.x(corr, 3, 40.6f) : c;
                bar(w.h.things.at(b.at(a, 0, 0)).of(K::Wood), b, std::min(a, e), std::max(a, e), .86f, .96f, .05f, .11f, kOak * 1.3f, 0);
            }
        }
        signOver(w, l, w.x(corr, 3, 27.4f), 1.75f, .13f, "WARD A", kCalm, kPaper);
        signOver(w, r, w.x(corr, 1, 27.2f), 1.75f, .13f, "CHILDREN", Vec3(.62f, .34f, .08f), kPaper);
        signOver(w, r, w.x(corr, 1, 40.9f), 2.75f, .18f, "THEATRE - QUIET", kRed, kPaper, true);
        signOver(w, l, w.x(corr, 3, 39.4f), 1.75f, .13f, "CHAPEL", kWalnut, kGold);
        trolley(w, w.stand(11.95f, kFoot, 33.4f, kToRight), kCloth, 0);
        wheelchair(w, w.stand(13.7f, kFoot, 36.4f, kToLeft));
        bench(w, r, w.x(corr, 1, 46.0f), w.x(corr, 1, 43.6f), kOak, true);
        sit(w, r, w.x(corr, 1, 44.8f), .75f, "Bench outside the theatre");
        painting(w.h, w.wallOf(corr, 2), w.x(corr, 2, 12.9f), 1.3f, 1.4f, 1.0f, Picture::Harbour, kOak);
        extinguisher(w, l, w.x(corr, 3, 36.6f));
    }

    // ---- two wards
    for (int k = 0; k < 2; ++k) {
        const int room = k ? wardB : wardA;
        const Box3 b = w.at(room).b;
        for (int side : { 0, 2 })
            for (int i = 0; i < 3; ++i) {
                const float u = k ? 17.3f + 3.3f * (float)i + 1.6f : 2.2f + 3.1f * (float)i;
                const Face g = w.wallOf(room, side), c = shifted(g, w.x(room, side, u));
                static const Vec3 kid[3] = { { .66f, .26f, .10f }, { .14f, .34f, .60f }, { .60f, .50f, .12f } };
                bed(w, c, k ? Bed::Cot : Bed::Ward, k ? kid[(i + side) % 3] : (i + side) & 1 ? kCloth : kMint * 1.2f);
                bedHead(w, g, w.x(room, side, u));
                if (!k) {
                    bedCurtain(w, c, 1.2f, 2.5f, i == 2 ? .3f : .8f, kCloth * 1.2f);
                    if ((i + side) % 2) drip(w, g, w.x(room, side, u) + .8f, .6f);
                }
                NyPart& q = w.thing(c);
                crate(q.of(K::Wood), c, .62f, 1.02f, 0, .70f, .04f, .44f, kOak * 1.4f);
                solidOn(w.s, c, .62f, 1.02f, 0, .70f, 0, .44f);
                lathe(q.of(K::Plaster), c.at(.82f, .70f, .22f), { { .05f, 0 }, { .06f, .12f }, { .04f, .16f }, { .05f, .2f } }, kMint * 1.4f, 9);
                for (int n = 0; n < 5; ++n)
                    ball(q.of(K::Plaster),
                            c.at(.82f + .05f * std::sin((float)n * 1.3f), .96f + .02f * (float)(n % 3), .22f + .05f * std::cos((float)n * 1.3f)),
                            Vec3(.035f, .035f, .035f), n & 1 ? kid[(i + n) % 3] : kLinen, 3, 6);
            }
        for (float v : { 27.0f, 33.0f })
            for (int i = 0; i < 2; ++i)
                tubes(w, b.u0 + (b.u1 - b.u0) * (.27f + .46f * (float)i), 3.9f, v, 1.5f, true, (v < 30) == (i == 0) ? 105.0f : 0.0f);
    }
    {
        const Face c = w.stand(6.4f, kFoot, 30.0f, kToRight);
        desk(w, c, 1.5f, Desk::Clerk, true);
        look(w, w.stand(5.3f, kFoot, 26.6f, kToBack), 0, .4f, "Get-well cards, eleven of them");
        // The other side: a rug with a road on it, blocks, a mural that a nurse painted.
        rug(w, 18.6f, 23.8f, 28.4f, 31.4f, kFoot, Vec3(.14f, .34f, .20f), Vec3(.62f, .50f, .16f));
        NyPart& q = w.h.thing(21, 30);
        nyshop::Dice g(6);
        static const Vec3 ink[4] = { { .66f, .10f, .08f }, { .10f, .30f, .62f }, { .72f, .54f, .08f }, { .10f, .42f, .20f } };
        for (int i = 0; i < 9; ++i) {
            const Face t = w.stand(20.0f + .32f * (float)(i % 4), kFoot + .012f + (i > 6 ? .18f : 0.0f), 29.5f + .3f * (float)(i % 3), g.in(0, 1));
            crate(q.of(K::Wood), t, -.09f, .09f, 0, .18f, -.09f, .09f, ink[i % 4], 0);
        }
        {
            const Vec3 o = w.h.at(22.6f, kFoot + .012f, 30.2f);
            Mesh& p = q.of(K::Plaster);
            const Vec3 fur(.42f, .26f, .12f);
            ball(p, o + kUp * .24f, Vec3(.20f, .24f, .18f), fur, 6, 10);
            ball(p, o + kUp * .56f, Vec3(.15f, .15f, .14f), fur, 6, 10);
            for (float e : { -1.0f, 1.0f }) {
                ball(p, o + plan.r * (.12f * e) + kUp * .68f, Vec3(.05f, .05f, .03f), fur * .8f, 4, 7);
                ball(p, o + plan.r * (.17f * e) + kUp * .30f - plan.in * .08f, Vec3(.06f, .12f, .06f), fur, 4, 7);
                ball(p, o + plan.r * (.12f * e) + kUp * .07f - plan.in * .18f, Vec3(.07f, .07f, .13f), fur, 4, 7);
                ball(p, o + plan.r * (.05f * e) + kUp * .60f - plan.in * .135f, Vec3(.014f, .016f, .012f), kBlack, 3, 5);
            }
            ball(p, o + kUp * .53f - plan.in * .13f, Vec3(.055f, .045f, .05f), fur * 1.7f, 4, 7);
        }
        const Face m = w.wallOf(wardB, 1);
        Mesh& p = w.h.things.at(m.at(w.x(wardB, 1, 28.1f), 2, 0)).of(K::Plaster);
        const float x = w.x(wardB, 1, 28.13f);
        for (int i = 0; i < 6; ++i) {
            const float r0 = .80f - .08f * (float)i, r1 = r0 - .08f;
            static const Vec3 bow[6] = { { .66f, .10f, .08f }, { .76f, .38f, .06f }, { .76f, .66f, .12f }, { .12f, .46f, .20f }, { .10f, .30f, .66f },
                { .36f, .14f, .52f } };
            for (int s = 0; s < 14; ++s) {
                const float a = PI * (float)s / 14.0f, c1 = PI * (float)(s + 1) / 14.0f;
                facing(p, m.n, m.at(x + r0 * std::cos(a), 2.2f + r0 * std::sin(a), .012f),
                        m.at(x + r0 * std::cos(c1), 2.2f + r0 * std::sin(c1), .012f), m.at(x + r1 * std::cos(c1), 2.2f + r1 * std::sin(c1), .012f),
                        m.at(x + r1 * std::cos(a), 2.2f + r1 * std::sin(a), .012f), bow[i]);
            }
        }
        look(w, w.stand(21.2f, kFoot, 28.2f, kToFront), 0, .2f, "A bear with a bandage");
    }

    // ---- the theatre: everybody has gone to wash
    {
        const Face t = w.stand(20.8f, kFoot, 41.6f, kToFront);
        operatingTable(w, t);
        theatreLamp(w, w.h.at(20.8f, 4.0f, 41.6f), 1.75f);
        vitals(w, w.stand(19.0f, kFoot, 43.0f, kToRight), 0, 0);
        drip(w, w.stand(22.6f, kFoot, 42.6f, kToLeft), 0, 0);
        trolley(w, w.stand(22.8f, kFoot, 40.2f, kToLeft), kMint, 2);
        trolley(w, w.stand(18.6f, kFoot, 39.6f, kToRight), kMint, 2);
        // The machine that breathes for you.
        const Face a = w.stand(20.6f, kFoot, 44.6f, kToFront);
        NyPart& q = w.thing(a);
        Mesh& m = q.of(K::Metal);
        crate(m, a, -.4f, .4f, .12f, 1.0f, -.3f, .3f, kCalm * 1.4f, 0);
        crate(m, a, -.4f, .4f, 1.0f, 1.55f, -.3f, .05f, kWhitewash, 0);
        for (float x : { -.33f, .33f })
            for (float d : { -.24f, .24f }) ball(m, a.at(x, .06f, d), Vec3(.05f, .06f, .05f), kBlack, 4, 7);
        for (int i = 0; i < 3; ++i) {
            rod(m, a.at(-.25f + .25f * (float)i, 1.36f, .05f), a.at(-.25f + .25f * (float)i, 1.36f, .07f), .08f, .08f, kPaper, 12);
            beam(m, a.at(-.25f + .25f * (float)i, 1.36f, .078f), a.at(-.21f + .25f * (float)i, 1.41f, .078f), .006f, kRed);
        }
        lathe(q.of(K::Plaster), a.at(.18f, 1.0f, .16f),
                { { .09f, 0 }, { .10f, .04f }, { .08f, .07f }, { .10f, .11f }, { .08f, .14f }, { .10f, .18f }, { .06f, .22f } }, kBlack * 1.6f, 11);
        solidOn(w.s, a, -.4f, .4f, 0, 1.55f, -.3f, .3f, Surface::Metal);
        const Face b = w.wallOf(theatre_, 2);
        for (int i = 0; i < 3; ++i) {
            NyPart& s = w.h.things.at(b.at(3.0f + 1.2f * (float)i, 0, 0));
            const float x = 3.0f + 1.2f * (float)i;
            crate(s.of(K::Brushed), b, x - .55f, x + .55f, .72f, 1.0f, .02f, .55f, kSteel, 0);
            panel(s.of(K::Metal), { b.at(x, 1.004f, .28f), b.r, b.n, 0 }, -.45f, .45f, -.18f, .18f, 0, kSlate);
            rod(s.of(K::Chrome), b.at(x, 1.42f, .03f), b.at(x, 1.34f, .32f), .016f, .016f, kChrome, 6);
        }
        solidOn(w.s, b, 2.4f, 6.0f, 0, 1.0f, 0, .55f, Surface::Metal);
        plateGlow(w, w.wallOf(theatre_, 1), w.x(theatre_, 1, 41.0f), 1.4f, 0);
        plateGlow(w, w.wallOf(theatre_, 1), w.x(theatre_, 1, 41.75f), 1.4f, 2);
        cabinets(w, w.wallOf(theatre_, 1), w.x(theatre_, 1, 45.6f), 3, kWhitewash * .85f);
        clockOn(w, w.wallOf(theatre_, 0), w.x(theatre_, 0, 20.8f), 3.0f, .3f);
        stock(w.h, shifted(w.wallOf(theatre_, 0), 0, .035f), w.x(theatre_, 0, 26.6f), w.x(theatre_, 0, 23.8f), .9f, 4, .38f, .3f, Goods::Bottles,
                kWhitewash);
        look(w, t, 0, 1.4f, "The table, scrubbed for the morning");
        for (float u : { 17.2f, 24.6f })
            for (float v : { 39.0f, 44.2f }) tubes(w, u, 4.0f, v, 1.5f, false, (u < 20) == (v < 42) ? 80.0f : 0.0f);
    }
    // ---- the chapel
    {
        const float C = 5.75f;
        const Face b = w.wallOf(chapel, 2);
        stained(w, b, w.x(chapel, 2, C), 1.7f, .95f, 3.9f, 5);
        for (float e : { -2.9f, 2.9f }) stained(w, b, w.x(chapel, 2, C + e), 1.9f, .6f, 2.9f, e < 0 ? 8u : 11u);
        for (float u : { 2.85f, C, 8.65f })
            w.h.lamp(w.h.at(u, 3.2f, 45.6f), u == C ? 46.0f : 26.0f, 8, u == C ? Vec3(.9f, .6f, .45f) : Vec3(.55f, .6f, 1.0f));
        w.s.solid(2.0f, 9.5f, kFoot, kFoot + .18f, 44.4f, 47.0f);
        w.s.box(w.h.form(C, 45).of(K::Stone), 2.0f, 9.5f, kFoot, kFoot + .18f, 44.4f, 46.99f, kSand);
        const Face a = w.stand(C, kFoot + .18f, 45.7f, kToFront);
        NyPart& q = w.thing(a);
        crate(q.of(K::Stone), a, -1.1f, 1.1f, .92f, 1.02f, -.42f, .42f, kLime, 0);
        crate(q.of(K::Stone), a, -.85f, .85f, 0, .92f, -.3f, .3f, kLime);
        block(q.of(K::Linen), a.at(0, 1.03f, 0), a.r * .5f, kUp * .008f, a.n * .425f, kLinen);
        solidOn(w.s, a, -1.1f, 1.1f, 0, 1.02f, -.42f, .42f);
        for (int i = 0; i < 6; ++i) {
            const float x = i < 3 ? -.95f + .15f * (float)i : .65f + .15f * (float)(i - 3), h = .16f + .05f * (float)((i * 2) % 3);
            rod(q.of(K::Paper), a.at(x, 1.02f, -.1f), a.at(x, 1.02f + h, -.1f), .026f, .026f, kPaper, 7);
            ball(q.glow, a.at(x, 1.06f + h, -.1f), Vec3(.012f, .03f, .012f), kWarm, 4, 6);
        }
        w.h.lamp(a.at(0, 1.7f, .7f), 26, 6);
        for (int i = 0; i < 4; ++i)
            for (int s = 0; s < 2; ++s) pewRow(w, w.stand(s ? 8.5f : 3.0f, kFoot, 38.6f + 1.3f * (float)i, kToBack), -1.7f, 1.7f, kWalnut * 1.7f);
        sit(w, w.stand(3.0f, kFoot, 41.2f, kToBack), 0, .75f, "A pew in the chapel");
        Mesh& o = w.h.form(C, 41).of(K::Wood);
        for (float v : { 37.4f, 39.8f, 42.2f, 44.6f }) {
            for (float e : { -1.0f, 1.0f }) {
                beam(o, w.h.at(C + 5.2f * e, 3.6f, v), w.h.at(C + 3.6f * e, 5.6f, v), .08f, kWalnut * 1.5f);
                beam(o, w.h.at(C + 5.25f * e, 3.6f, v), w.h.at(C + 5.25f * e, 6.3f, v), .07f, kWalnut * 1.5f);
            }
            beam(o, w.h.at(.45f, 6.28f, v), w.h.at(11.05f, 6.28f, v), .09f, kWalnut * 1.5f);
        }
        for (float v : { 38.6f, 41.0f, 43.4f }) pendant(w.h, w.h.at(C, 6.4f, v), 2.3f, .24f, Light::Lantern, v > 40 && v < 42 ? 0.0f : 50.0f);
        const Face l = w.wallOf(chapel, 0);
        NyPart& c = w.h.things.at(l.at(w.x(chapel, 0, 8.6f), 0, .3f));
        const float x = w.x(chapel, 0, 8.6f);
        for (int r = 0; r < 3; ++r) {
            crate(c.of(K::Metal), l, x - .7f, x + .7f, .70f + .13f * (float)r, .72f + .13f * (float)r, .42f - .14f * (float)r, .56f - .14f * (float)r,
                    kIron, 0);
            for (int i = 0; i < 9; ++i) {
                rod(c.of(K::Plaster), l.at(x - .6f + .15f * (float)i, .72f + .13f * (float)r, .49f - .14f * (float)r),
                        l.at(x - .6f + .15f * (float)i, .78f + .13f * (float)r, .49f - .14f * (float)r), .024f, .024f, kRed, 7);
                if ((i * 5 + r) % 3)
                    ball(c.glow, l.at(x - .6f + .15f * (float)i, .805f + .13f * (float)r, .49f - .14f * (float)r), Vec3(.010f, .022f, .010f), kWarm,
                            3, 5);
            }
        }
        for (float e : { -.6f, .6f }) crate(c.of(K::Ironwork), l, x + e - .02f, x + e + .02f, 0, .70f, .12f, .54f, kIron, kNoFoot);
        solidOn(w.s, l, x - .7f, x + .7f, 0, 1.0f, 0, .56f, Surface::Metal);
        look(w, l, x, 1.0f, "Candles, one for each");
        w.h.lamp(l.at(x, 1.4f, .7f), 16, 5);
    }
    w.label("Harbor Hill Hospital", .5f * W, 12);
}

}} // namespace pm::nyciv
