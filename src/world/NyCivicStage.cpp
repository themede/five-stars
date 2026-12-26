// NyCivicStage.cpp - a theatre from its canopy to its fly loft, and a cellar under a
// house of brick where they play till four.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
const Vec3 kPlush(.38f, .035f, .045f), kGilt(.60f, .42f, .16f), kIvory(.68f, .60f, .46f);

// A box at the side of the stage: a bowed front in gilt, a curtain drawn up behind.
void loge(Works& w, const Face& f, float cx, float y, float half) {
    NyPart& q = w.h.form(inPlan(w.s.plan, f.at(cx, 0, 0)).x, inPlan(w.s.plan, f.at(cx, 0, 0)).z);
    Mesh &st = q.of(K::Plaster), &m = q.of(K::Metal);
    const int seg = 10;
    std::vector<Vec3> rim;
    auto at = [&](int i, float e, float yy) {
        const float t = PI * (float)i / (float)seg;
        return f.at(cx - (half + e) * std::cos(t), yy, (.75f + e) * std::sin(t) + .05f);
    };
    const float prof[6][2] = { { -.35f, -.42f }, { -.05f, -.12f }, { .02f, .0f }, { -.04f, .08f }, { -.02f, .62f }, { .05f, .74f } };
    const size_t from = st.verts.size();
    for (int i = 0; i < seg; ++i)
        for (int k = 0; k < 5; ++k) {
            const Vec3 a = at(i, prof[k][0], y + prof[k][1]), b = at(i + 1, prof[k][0], y + prof[k][1]),
                       c = at(i + 1, prof[k + 1][0], y + prof[k + 1][1]), d = at(i, prof[k + 1][0], y + prof[k + 1][1]);
            facing(st, (a + b) * .5f - f.at(cx, y + .2f, 0), a, b, c, d, k == 2 || k == 4 ? kGilt : kIvory);
        }
    smooth(st, from, .75f);
    for (int i = 0; i < seg; ++i) {
        const Vec3 a = at(i, .05f, y + .74f), b = at(i + 1, .05f, y + .74f), c = f.at(cx, y + .74f, 0);
        tri(st, kUp, a, b, c + (a - c) * .86f, kPlush);
        tri(st, kUp, b, c + (b - c) * .86f, c + (a - c) * .86f, kPlush);
    }
    for (int i = 1; i < seg; i += 2) ball(m, at(i, .0f, y + .36f), Vec3(.07f, .10f, .07f), kGilt * 1.2f, 4, 7);
    panel(st, f, cx - half + .1f, cx + half - .1f, y + .55f, y + 2.7f, .035f, Vec3(.05f, .012f, .012f));
    curtain(st, f, cx - half, cx - half + .55f, y + .6f, y + 2.7f, .15f, .06f, .22f, kPlush);
    curtain(st, f, cx + half - .55f, cx + half, y + .6f, y + 2.7f, .15f, .06f, .22f, kPlush);
    swag(st, f, cx - half - .05f, cx + half + .05f, y + 2.85f, .5f, 2, .16f, kPlush * 1.15f, kGilt);
    archRing(st, f, { cx, half + .05f, y + .6f, y + 2.75f, .7f }, .22f, .04f, .16f, kGilt);
    ball(q.glow, f.at(cx, y + 2.2f, .3f), Vec3(.10f, .13f, .10f), kWarm * .8f, 5, 8);
}
// A painted flat in a wooden frame: a house front of the kind that is outside the door.
void flatHouse(Works& w, const Face& f, float x0, float x1, float high, const Vec3& wall, int floors, uint32_t seed) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &p = q.of(K::Plaster), &o = q.of(K::Wood);
    nyshop::Dice g(seed);
    crate(p, f, x0, x1, 0, high, -.05f, 0, wall);
    const int n = std::max(1, (int)((x1 - x0) / 1.05f));
    for (int k = 0; k < floors; ++k)
        for (int i = 0; i < n; ++i) {
            const float c = x0 + (x1 - x0) * ((float)i + .5f) / (float)n, y = .55f + (high - .9f) * (float)k / (float)floors,
                        t = .62f * (high - .9f) / (float)floors;
            panel(p, f, c - .34f, c + .34f, y - .06f, y + t + .10f, .006f, wall * 1.6f);
            const bool on = g.chance(.45f);
            panel(on ? q.glow : p, f, c - .26f, c + .26f, y, y + t, .012f, on ? Vec3(.95f, .66f, .28f) : Vec3(.05f, .07f, .10f));
            panel(p, f, c - .26f, c + .26f, y + .48f * t, y + .52f * t, .018f, wall * 1.6f);
            panel(p, f, c - .015f, c + .015f, y, y + t, .022f, wall * 1.6f);
        }
    bar(p, f, x0 - .1f, x1 + .1f, high - .28f, high, 0, .10f, wall * 1.9f, 0);
    const Face b = turnedBack(f);
    for (float x : { -x1 + .05f, -.5f * (x0 + x1), -x0 - .05f }) bar(o, b, x - .035f, x + .035f, 0, high, .05f, .09f, kOak * 1.5f);
    for (float y : { .1f, .5f * high, high - .1f }) bar(o, b, -x1, -x0, y - .035f, y + .035f, .09f, .12f, kOak * 1.5f);
    beam(o, b.at(-.5f * (x0 + x1), .62f * high, .1f), b.at(-.5f * (x0 + x1), .03f, .95f), .03f, kOak * 1.5f);
    solidOn(w.s, f, x0, x1, 0, high, -.12f, 0);
}
// A place to be made up at: a table, a mirror, bulbs round it.
void vanity(Works& w, const Face& f, float x, uint32_t seed) {
    NyPart& q = w.h.things.at(f.at(x, 0, .4f));
    Mesh &o = q.of(K::Wood), &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(o, f, x - .62f, x + .62f, .70f, .75f, .02f, .55f, kIvory, 0);
    for (float e : { -.55f, .55f }) crate(o, f, x + e - .05f, x + e + .05f, 0, .70f, .06f, .5f, kIvory * .8f);
    crate(o, f, x - .56f, x + .56f, .92f, 1.92f, 0, .05f, kIvory * .9f, 0);
    panel(m, f, x - .43f, x + .43f, 1.04f, 1.80f, .056f, Vec3(.32f, .37f, .40f));
    for (int i = 0; i < 5; ++i)
        for (float e : { -.495f, .495f }) ball(q.glow, f.at(x + e, 1.02f + .20f * (float)i, .07f), Vec3(.036f, .036f, .036f), kWarm, 4, 7);
    for (int i = 0; i < 4; ++i) ball(q.glow, f.at(x - .33f + .22f * (float)i, 1.86f, .07f), Vec3(.036f, .036f, .036f), kWarm, 4, 7);
    nyshop::Dice g(seed);
    for (int i = 0; i < 6; ++i) {
        const float a = x - .5f + .2f * (float)i, d = g.in(.15f, .42f), t = g.in(.04f, .13f);
        lathe(p, f.at(a, .75f, d), { { .03f, 0 }, { .032f, t }, { .012f, t + .02f }, { 0, t + .02f } },
                i % 3 == 0   ? kRed
                : i % 3 == 1 ? kPaper
                             : Vec3(.62f, .40f, .30f),
                7);
    }
    solidOn(w.s, f, x - .62f, x + .62f, 0, .75f, 0, .55f);
    const Face c = turnedBack(shifted(f, x, .95f));
    chair(w.thing(c), c, Seat::Slat, kIvory);
}
}

void theatre(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 211);
    const float W = plan.w, R = W - .4f, C = 13.6f;
    const int house = w.volume({ 0, W, 0, 14.6f, .9f, 45.6f }, K::Stone, kLime * .95f, 1.2f),
              tower = w.volume({ 0, W, 0, 19.6f, 45.6f, 56.5f }, K::Brick, kBrickDark, .8f);
    (void)tower;
    w.base(house, K::Stone, kBlack * 2.6f, 5.6f);
    Finish gala = finish(kPlush * .9f, 1.2f, kIvory, Ground::Checks, kMarble, Vec3(.20f, .05f, .05f));
    gala.dress.trim = kGilt;
    gala.dress.crown = .5f;
    gala.grain = .8f;
    gala.dress.dadoSkin = K::Stone;
    gala.ceiling = kIvory;
    Finish hall = gala;
    hall.ground = Ground::Figured;
    hall.fa = kPlush * .55f;
    hall.dress.wall = kIvory * .85f;
    hall.dress.dadoCol = kPlush;
    hall.dress.dadoSkin = K::Plaster;
    hall.dress.crown = .8f;
    hall.dress.crownOut = .6f;
    Finish back = finish(kInstitute * .8f, 1.2f, kSlate * 1.8f, Ground::Plain, kConcrete * .7f, Vec3());
    back.dress.dadoSkin = K::Plaster;
    back.dress.crown = 0;
    Finish dress_ = finish(Vec3(.60f, .42f, .40f), 0, kIvory, Ground::Boards, kOak * 1.2f, kOak);
    Finish loft = finish(kBrickDark * .8f, 0, kBlack, Ground::Boards, Vec3(.10f, .07f, .05f), Vec3(.07f, .05f, .04f));
    loft.dress.skin = K::Brick;
    loft.dress.crown = 0;
    loft.ceiling = kBlack * 2;
    const int foyer = w.space({ .4f, R, kFoot, 5.2f, 1.3f, 11.0f }, gala, "Theatre foyer", .32f, .45f);
    const int bar_ = w.space({ 10.2f, R, kFoot, 9.4f, 11.4f, 28.9f }, gala, "Grand stair", .3f, .45f);
    const int pass = w.space({ .4f, 2.5f, kFoot, 3.5f, 11.4f, 45.2f }, back, "Stage door passage", .16f, .65f);
    const int one = w.space({ 2.85f, 9.8f, kFoot, 3.1f, 11.4f, 17.9f }, dress_, "Dressing room one", .22f, .8f);
    const int two = w.space({ 2.85f, 9.8f, kFoot, 3.1f, 18.25f, 25.6f }, dress_, "Wardrobe", .2f, .85f);
    const int stalls = w.space({ 2.85f, R, kFoot, 11.6f, 29.25f, 45.2f }, hall, "Auditorium", .22f, .8f);
    const int stage = w.space({ .4f, R, 1.1f, 18.7f, 45.95f, 56.1f }, loft, "Stage", .14f, .7f);
    w.carve({ 3.1f, 9.5f, 0, 2.7f, 26.2f, 28.8f }); // a store nobody opens: it stands round something older than the house
    for (float u : { 5.2f, 11.4f, 17.6f }) w.door(foyer, 0, u, u + 2.2f, 2.8f, kGilt, .14f);
    w.door(foyer, 2, 13.6f, 21.6f, 3.9f, kGilt, .22f);
    w.leafed(foyer, 2, .8f, 2.0f, kSlate * 1.6f);
    w.door(pass, 1, 13.2f, 14.3f, 2.2f, kOak, .08f);
    w.door(pass, 1, 20.4f, 21.5f, 2.2f, kOak, .08f);
    for (float u : { 10.6f, 15.2f }) {
        w.door(bar_, 2, u, u + 1.4f, 2.5f, kGilt, .12f);
        w.hatch(bar_, 2, u, u + 1.4f, 4.4f, 6.8f, kGilt, .12f);
    }
    w.door(stage, 0, C - 7.0f, C + 7.0f, 7.4f, kGilt, .55f);
    w.door(stage, 0, .7f, 2.1f, 2.1f, kSlate, .08f);
    for (int i = 0; i < 5; ++i) {
        const float c = 3.0f + 4.69f * (float)i;
        w.window(house, 0, c - .95f, c + .95f, 6.6f, 10.4f, 3, 5, kBronze, kLime);
    }
    w.raise();

    // ---- the front: marble to the canopy, pilasters over it, the name in lights
    const Face f = w.outer(house, 0);
    Mesh &st = w.s.fine.at(f.at(6, 0, 0)).of(K::Stone), &s2 = w.s.fine.at(f.at(18, 0, 0)).of(K::Stone);
    course(w, f, 0, W, 5.6f, .4f, .3f, kLime);
    course(w, f, 0, W, 11.4f, .35f, .3f, kLime);
    course(w, f, 0, W, 13.8f, .7f, .7f, kLime * 1.05f);
    for (int i = 0; i < 6; ++i) {
        const float x = .65f + 4.69f * (float)i;
        pilasterOn(w, f, x, .38f, 6.1f, 11.4f, .24f, kLime * 1.05f);
    }
    for (int i = 0; i < 5; ++i) {
        const float c = 3.0f + 4.69f * (float)i;
        archRing(i < 3 ? st : s2, f, { c, .95f, 10.4f, 10.64f, .55f }, .16f, .02f, .14f, kLime * 1.08f);
    }
    named(st, f, .5f * W, 12.1f, .95f, W - 5, "THE MERIDIAN THEATRE", .02f, kBronze);
    dentils(st, f, .2f, W - .2f, 13.55f, .22f, .22f, .22f, 0, .26f, kLime);
    { // the canopy, its soffit full of bulbs, titles on three sides
        const float x0 = 4.2f, x1 = 20.6f, y0 = 3.55f, y1 = 4.75f, out_ = 2.55f;
        NyPart& q = w.s.fine.at(f.at(12, 0, 1));
        Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
        bar(m, f, x0, x1, y0, y1, 0, out_, kBlack * 1.6f, 0);
        solidOn(w.s, f, x0, x1, y0, y1, 0, out_, Surface::Metal);
        const Face fr = shifted(f, 0, out_);
        panel(q.glow, fr, x0 + .25f, x1 - .25f, y0 + .2f, y1 - .2f, .02f, Vec3(.85f, .80f, .68f));
        written(p, fr, .5f * (x0 + x1), y0 + .68f, .27f, 14, "TONIGHT AT EIGHT", .03f, kBlack * 2);
        written(p, fr, .5f * (x0 + x1), y0 + .28f, .27f, 14, "A LANTERN ON THE STAIR", .03f, kRed);
        const Face l{ f.at(x0, 0, 0), f.n, -f.r, out_ }, r{ f.at(x1, 0, out_), -f.n, f.r, out_ };
        for (const Face& e : { l, r }) {
            panel(q.glow, e, .3f, out_ - .2f, y0 + .2f, y1 - .2f, .02f, Vec3(.85f, .80f, .68f));
            written(p, e, .5f * out_, y0 + .48f, .24f, 1.9f, "MERIDIAN", .03f, kBlack * 2);
        }
        for (int i = 0; i < 14; ++i)
            for (int k = 0; k < 3; ++k)
                ball(q.glow, f.at(x0 + .8f + 1.14f * (float)i, y0 - .03f, .5f + .8f * (float)k), Vec3(.07f, .05f, .07f), kWarm, 3, 6);
        for (int i = 0; i <= 40; ++i)
            for (float y : { y0 + .09f, y1 - .09f })
                ball(q.glow, fr.at(lerpf(x0 + .1f, x1 - .1f, (float)i / 40.0f), y, .02f), Vec3(.04f, .04f, .04f), i & 1 ? kWarm : kWarm * .6f, 2, 5);
        for (float x : { x0 + 2.5f, .5f * (x0 + x1), x1 - 2.5f }) w.s.lamp(f.at(x, y0 - .5f, 1.4f), 130, 11);
        for (float x : { x0 + .8f, x1 - .8f }) beam(m, f.at(x, y1, out_ - .4f), f.at(x, 7.4f, 0), .035f, kBronze);
        for (float x : { 3.0f, 9.6f, 15.8f, 22.0f }) {
            crate(q.of(K::Wood), f, x - .62f, x + .62f, .95f, 2.75f, 0, .08f, kGilt * .7f, 0);
            panel(q.glow, f, x - .53f, x + .53f, 1.04f, 2.66f, .09f, Vec3(.20f, .06f, .10f));
            ball(q.glow, f.at(x + .16f, 2.2f, .10f), Vec3(.20f, .20f, .012f), Vec3(.95f, .72f, .30f), 5, 12);
            for (int k = 0; k < 5; ++k)
                panel(q.glow, f, x - .5f + .2f * (float)k, x - .34f + .2f * (float)k, 1.32f, 1.5f + .13f * (float)((k * 3) % 5), .10f,
                        Vec3(.02f, .02f, .05f));
            written(q.glow, f, x, 1.12f, .13f, .95f, "LANTERN", .10f, Vec3(.9f, .8f, .6f));
        }
    }

    // ---- the foyer
    NyPart& fc = w.h.form(12, 6);
    coffers(w.h, fc, { 1.2f, R - .8f, 0, 0, 2.0f, 10.3f }, 5.18f, 7, 3, .2f, .22f, kIvory, kPlush * .7f, true);
    for (float u : { 6.3f, 12.4f, 18.6f }) pendant(w.h, w.h.at(u, 4.9f, 6.2f), 1.5f, .55f, Light::Tiers, 150);
    for (float u : { 4.2f, 9.4f, 15.6f, 21.2f }) {
        Mesh& m = w.h.form(u, 8).of(K::Stone);
        column(m, w.h.at(u, kFoot, 9.2f), 4.9f, .24f, Capital::Leaves, Vec3(.40f, .16f, .13f), 12);
        w.s.solid(u - .2f, u + .2f, kFoot, 5.2f, 9.0f, 9.4f);
    }
    {
        const Face b = w.stand(2.2f, kFoot, 5.6f, kToRight);
        buffet(w, b, -1.6f, 1.6f, 1.08f, .6f, K::Varnished, kWalnut * 1.4f, kGilt, 3);
        NyPart& q = w.thing(b);
        for (float x : { -1.55f, 0.0f, 1.55f }) crate(q.of(K::GoldLeaf), b, x - .03f, x + .03f, 1.08f, 2.3f, -.32f, -.26f, kGilt);
        crate(q.of(K::GoldLeaf), b, -1.6f, 1.6f, 2.3f, 2.55f, -.4f, -.18f, kGilt, 0);
        written(q.of(K::Plaster), b, 0, 2.36f, .13f, 2.6f, "TICKETS", -.176f, kPlush);
        till(q, turnedBack(b), .6f, 1.08f, .35f);
        solidOn(w.s, b, -1.6f, 1.6f, 1.08f, 2.5f, -.33f, -.25f);
        serve(w, b, 0, .8f, NyUse::Work, kGuide, "Show a party of visitors round");
    }
    ropeLine(w, { w.h.at(4.4f, kFoot, 3.8f), w.h.at(4.4f, kFoot, 5.4f), w.h.at(4.4f, kFoot, 7.0f) }, kPlush * 1.3f);
    {
        const Face b = w.wallOf(foyer, 1);
        painting(w.h, b, w.x(foyer, 1, 4.0f), 1.7f, 1.5f, 1.9f, Picture::Portrait, kGilt);
        painting(w.h, b, w.x(foyer, 1, 8.2f), 1.7f, 1.5f, 1.9f, Picture::Portrait, kGilt);
        sofa(w, shifted(b, w.x(foyer, 1, 6.1f), .6f), 1.9f, kPlush);
        sit(w, shifted(b, w.x(foyer, 1, 6.1f), .6f), 0, .66f, "Sofa in the foyer");
    }
    {
        const Face b = w.wallOf(foyer, 2);
        for (float u : { 7.0f, 23.0f }) palm(w.h, u, kFoot, 10.3f, 2.2f, kGilt);
        painting(w.h, b, w.x(foyer, 2, 11.6f), 1.5f, 1.7f, 2.0f, Picture::Harbour, kGilt);
        signOver(w, b, w.x(foyer, 2, 1.4f), 2.5f, .15f, "ARTISTES ONLY", kSlate, kGilt);
    }

    // ---- the grand stair, a bar beside it, the way to the circle on top
    const float su = 21.2f, sw = 3.0f;
    {
        NyPart& q = w.h.form(su, 22);
        Mesh& m = q.of(K::Stone);
        flight(w.h, m, w.stand(su, kFoot, 18.7f, kToBack), sw, 4.25f, 25, .30f, 0, kMarble, kMarble * .8f);
        for (int i = 0; i < 25; ++i) {
            const float y = kFoot + .17f * (float)(i + 1), v = 18.7f + .30f * (float)i;
            flat(w.h, q.of(K::Plaster), su - .85f, su + .85f, v, v + .30f, y + .012f, true, kPlush);
            facing(q.of(K::Plaster), -plan.in, w.h.at(su - .85f, y - .17f, v - .012f), w.h.at(su + .85f, y - .17f, v - .012f),
                    w.h.at(su + .85f, y + .012f, v - .012f), w.h.at(su - .85f, y + .012f, v - .012f), kPlush * .85f);
        }
        w.s.solid(10.2f, R, 4.08f, 4.4f, 26.2f, 28.9f);
        flat(w.h, q.of(K::Plaster), 10.2f, R, 26.2f, 28.9f, 4.4f, true, kPlush * .55f);
        flat(w.h, q.of(K::Plaster), 10.2f, R, 26.2f, 28.9f, 4.08f, false, kIvory);
        const Face e = w.stand(su, 0, 26.2f, kToFront);
        Mesh& p = q.of(K::Plaster);
        bar(p, e, inPlan(plan, e.at(0, 0, 0)).x * 0 - (R - su), su - 10.2f, 4.0f, 4.41f, 0, .10f, kGilt, 0);
        for (float x : { su - .5f * sw, su + .5f * sw })
            railing(w.h, w.h.at(x, kFoot + .17f, 18.8f), w.h.at(x, 4.4f, 26.2f), 1.0f, nya::Rail::Marble);
        railing(w.h, w.h.at(10.25f, 4.4f, 26.28f), w.h.at(su - .5f * sw, 4.4f, 26.28f), 1.0f, nya::Rail::Marble);
        railing(w.h, w.h.at(su + .5f * sw, 4.4f, 26.28f), w.h.at(R - .05f, 4.4f, 26.28f), 1.0f, nya::Rail::Marble);
    }
    pendant(w.h, w.h.at(16.6f, 9.3f, 18.6f), 3.6f, 1.05f, Light::Tiers, 260);
    for (float u : { 12.5f, 18.0f }) globe(w, u, 4.08f, 27.5f, .16f, 70, .45f);
    globe(w, 14.0f, 9.4f, 27.4f, .2f, 90, 1.5f);
    for (float v : { 13.2f, 17.5f, 21.8f }) sconce(w.h, w.wallOf(bar_, 3), w.x(bar_, 3, v), 3.6f, .55f, Light::Lantern);
    {
        const Face b = shifted(w.wallOf(bar_, 3), w.x(bar_, 3, 18.0f), 1.6f);
        buffet(w, b, -3.4f, 3.4f, 1.10f, .55f, K::Wood, kWalnut * 1.3f, kBlack, 5);
        NyPart& q = w.thing(b);
        rod(q.of(K::GoldLeaf), b.at(-3.4f, .18f, .18f), b.at(3.4f, .18f, .18f), .025f, .025f, kGilt, 7);
        stock(w.h, shifted(w.wallOf(bar_, 3), w.x(bar_, 3, 18.0f), .035f), -2.6f, 2.6f, .95f, 3, .42f, .3f, Goods::Bottles, kWalnut * 1.4f);
        for (int i = 0; i < 5; ++i) {
            const Face c = shifted(b, -2.4f + 1.2f * (float)i, .55f);
            chair(q, turnedBack(c), Seat::Stool, kPlush);
        }
        serve(w, b, 1.8f, .85f, NyUse::Shop, 5, "Interval bar");
        for (int i = 0; i < 8; ++i)
            lathe(q.of(K::Metal), b.at(-1.0f + .16f * (float)i, 1.10f, -.28f - .08f * (float)(i & 1)),
                    { { .035f, 0 }, { .005f, .012f }, { .005f, .09f }, { .035f, .11f }, { .03f, .20f } }, Vec3(.44f, .48f, .50f), 8);
    }
    for (float v : { 14.2f, 17.4f }) {
        const Face t = w.stand(16.4f, kFoot, v, kToFront);
        roundTable(w.thing(t), t.o, .42f, kMarble, false);
        w.s.solid(16.15f, 16.65f, kFoot, .85f, v - .25f, v + .25f);
    }

    // ---- the house: stalls, a circle on its own floor, boxes, a dome of light
    NyPart& hq = w.h.form(C, 38);
    Mesh& hp = hq.of(K::Plaster);
    const float tier[4][3] = { { 29.25f, 31.2f, 4.4f }, { 31.2f, 32.15f, 4.2f }, { 32.15f, 33.1f, 4.0f }, { 33.1f, 34.05f, 3.8f } };
    for (int i = 0; i < 4; ++i) {
        w.s.solid(2.85f, R, 3.45f, tier[i][2], tier[i][0], tier[i][1]);
        flat(w.h, hp, 2.85f, R, tier[i][0], tier[i][1], tier[i][2], true, kPlush * .55f);
        if (i)
            facing(hp, plan.in, w.h.at(2.85f, tier[i][2], tier[i][0]), w.h.at(R, tier[i][2], tier[i][0]), w.h.at(R, tier[i][2] + .2f, tier[i][0]),
                    w.h.at(2.85f, tier[i][2] + .2f, tier[i][0]), kPlush * .5f);
    }
    flat(w.h, hp, 2.85f, R, 29.25f, 34.2f, 3.45f, false, kIvory);
    {
        const Face e = w.stand(C, 0, 34.05f, kToBack);
        const float a = -(R - C), b = C - 2.85f;
        crate(hp, e, a, b, 3.40f, 4.62f, 0, .16f, kIvory, 0);
        moulding(hp, shifted(e, 0, .16f), a, b, 3.40f, cornice(.3f, .14f), kGilt);
        bar(hp, e, a, b, 4.62f, 4.70f, -.04f, .26f, kPlush, 0);
        for (int i = 0; i < 9; ++i) {
            const float x = a + (b - a) * ((float)i + .5f) / 9.0f;
            swag(hp, e, x - .8f, x + .8f, 4.45f, .28f, 1, .19f, kGilt, kGilt * .8f);
            ball(hq.of(K::GoldLeaf), e.at(x - 1.18f, 4.15f, .2f), Vec3(.10f, .15f, .06f), kGilt * 1.2f, 5, 8);
        }
        solidOn(w.s, e, a, b, 3.45f, 4.72f, 0, .22f, Surface::Wood);
        for (float x : { -8.0f, -3.0f, 3.0f, 8.0f }) ball(hq.glow, e.at(x, 3.38f, -1.8f), Vec3(.16f, .06f, .16f), kWarm * .8f, 4, 10);
    }
    for (int i = 0; i < 3; ++i) {
        const float v = tier[i + 1][0] + .36f, y = tier[i + 1][2];
        for (auto& b : { std::pair<float, float>{ 3.1f, 10.4f }, { 12.2f, 15.0f }, { 16.8f, 24.1f } }) {
            const Face r = w.stand(b.first, y, v, kToBack);
            tipSeats(w, r, -(b.second - b.first), 0, kPlush, kWalnut, (i + (int)b.first) % 3 == 0);
        }
    }
    for (int i = 0; i < 12; ++i) {
        const float v = 31.0f + .97f * (float)i;
        for (auto& b : { std::pair<float, float>{ 3.7f, 10.4f }, { 12.2f, 15.0f }, { 16.8f, 23.5f } }) {
            const Face r = w.stand(b.first, kFoot, v, kToBack);
            tipSeats(w, r, -(b.second - b.first), 0, kPlush, kWalnut, (i * 5 + (int)b.first) % 4 != 0);
            if (i == 7 && b.first > 12 && b.first < 13) sit(w, r, -1.4f, .33f, "A seat in the stalls");
        }
    }
    sit(w, w.stand(13.6f, tier[3][2], tier[3][0] + .36f, kToBack), 0, .31f, "Front of the circle");
    for (int side : { 1, 3 })
        for (int k = 0; k < 2; ++k)
            for (float v : { 38.2f, 42.4f }) loge(w, w.wallOf(stalls, side), w.x(stalls, side, v), 3.4f + 3.1f * (float)k - kFoot, 1.35f);
    { // the dome: rings going up, light behind each
        const Vec3 o = w.h.at(C, 11.6f, 38.6f);
        const float ring[4][2] = { { 5.0f, -.02f }, { 4.2f, -.28f }, { 3.0f, -.52f }, { 1.4f, -.72f } };
        for (int i = 0; i < 4; ++i)
            lathe(hp, o, { { ring[i][0] - .55f, ring[i][1] }, { ring[i][0], ring[i][1] - .02f }, { ring[i][0] + .04f, ring[i][1] + .10f } },
                    i & 1 ? kGilt : kIvory, 28);
        for (int i = 0; i < 28; ++i) {
            const float a = TWO_PI * (float)i / 28.0f;
            ball(hq.glow, o + Vec3(4.75f * std::sin(a), -.10f, 4.75f * std::cos(a)), Vec3(.09f, .07f, .09f), kWarm, 3, 7);
        }
        pendant(w.h, o - kUp * .70f, 1.5f, 1.35f, Light::Tiers, 330);
        w.h.glowLamp(o - kUp * 3.4f, 120, 16);
    }
    { // round the stage: gilt, a crest, a pelmet; footlights along the edge
        const Face p = w.wallOf(stalls, 2);
        const float cx = w.x(stalls, 2, C);
        Mesh& q = w.h.form(C, 44).of(K::Plaster);
        named(q, p, cx - 3.3f, 9.98f, .5f, 4, "ALL THE", .03f, kGilt);
        named(q, p, cx + 3.3f, 9.98f, .5f, 4, "WORLD", .03f, kGilt);
        archRing(q, p, { cx, 1.4f, 8.5f, 8.7f, 1.0f }, .3f, .06f, .3f, kGilt);
        ball(q, p.at(cx, 9.0f, .12f), Vec3(.55f, .5f, .12f), kIvory, 6, 12);
        const Face s = w.stand(C, 0, 46.08f, kToFront);
        swag(q, s, -6.95f, 6.95f, 8.5f, 1.15f, 7, 0, kPlush * 1.1f, kGilt);
        for (int i = 0; i < 18; ++i) {
            const float u = C - 6.4f + .753f * (float)i;
            NyPart& g = w.h.thing(u, 45.5f);
            lathe(g.of(K::Bronze), w.h.at(u, 1.1f, 45.45f), { { .09f, 0 }, { .10f, .09f }, { .05f, .11f } }, kBrass, 8);
            ball(g.glow, w.h.at(u, 1.2f, 45.52f), Vec3(.05f, .04f, .05f), kWarm, 3, 6);
        }
        // Steps up from the stalls for whoever is called out of the audience.
        for (int i = 0; i < 5; ++i) {
            const float y = kFoot + .19f * (float)(i + 1), v = 43.7f + .30f * (float)i;
            w.s.solid(7.0f, 8.6f, kFoot, y, v, v + .30f + (i == 4 ? .0f : 0));
            w.s.box(w.h.form(8, 44).of(K::Varnished), 7.0f, 8.6f, kFoot, y, v, 45.2f - .002f * (float)i, kWalnut * 1.5f);
        }
    }
    for (int i = 0; i < 5; ++i) {
        const float y = kFoot + .19f * (float)(i + 1), v = 43.7f + .30f * (float)i;
        w.s.solid(.4f, 2.5f, kFoot, y, v, 45.2f);
        w.s.box(w.h.form(1, 44).of(K::Pavement), .41f, 2.49f, kFoot, y, v, 45.19f - .004f * (float)i, kConcrete * .9f);
    }

    // ---- the stage: a street at night, and all that hangs over it
    {
        const float y = 1.1f;
        const Face b = w.stand(C, y, 55.6f, kToFront);
        NyPart& q = w.h.form(C, 54);
        Mesh& p = q.of(K::Plaster);
        const Vec3 sky[6] = { { .16f, .10f, .14f }, { .13f, .08f, .17f }, { .09f, .07f, .19f }, { .06f, .06f, .18f }, { .04f, .05f, .15f },
            { .025f, .035f, .11f } };
        for (int i = 0; i < 6; ++i) panel(p, b, -8.6f, 8.6f, 1.25f * (float)i, 1.25f * (float)(i + 1), 0, sky[i]);
        ball(q.glow, b.at(3.6f, 5.6f, .05f), Vec3(.75f, .75f, .02f), Vec3(.90f, .84f, .62f), 8, 20);
        nyshop::Dice g(77);
        for (int i = 0; i < 46; ++i) {
            const float x = g.in(-8.4f, 8.4f), h = g.in(4.2f, 7.4f);
            panel(q.glow, b, x - .02f, x + .02f, h - .02f, h + .02f, .02f, Vec3(.8f, .8f, .7f) * g.in(.4f, 1.0f));
        }
        float x = -8.6f;
        int k = 0;
        while (x < 8.4f) {
            const float wd = std::min(g.in(.7f, 1.6f), 8.6f - x), h = g.in(1.6f, 4.6f), d = .03f + .012f * (float)(k++ % 3);
            panel(p, b, x, x + wd, 0, h, d, Vec3(.035f, .035f, .07f) * g.in(.8f, 1.5f));
            for (int c = 0; c < (int)(wd / .24f); ++c)
                for (int r = 0; r < (int)(h / .34f) - 1; ++r)
                    if (g.chance(.35f))
                        panel(q.glow, b, x + .08f + .24f * (float)c, x + .19f + .24f * (float)c, .25f + .34f * (float)r, .43f + .34f * (float)r,
                                d + .006f, Vec3(.85f, .58f, .22f) * g.in(.4f, 1.0f));
            x += wd;
        }
        flatHouse(w, w.stand(C - 5.2f, y, 53.2f, kToFront), -2.3f, 2.3f, 5.6f, Vec3(.20f, .075f, .055f), 3, 5);
        flatHouse(w, w.stand(C + 5.4f, y, 53.6f, kToFront), -2.2f, 2.2f, 5.0f, Vec3(.10f, .12f, .15f), 3, 9);
        for (int i = 0; i < 3; ++i)
            for (float e : { -1.0f, 1.0f }) {
                const float v = 47.9f + 1.9f * (float)i;
                Mesh& c = w.h.form(C + e * 8, v).of(K::Plaster);
                curtain(c, w.stand(C + e * (8.2f - .25f * (float)i), y, v, kToFront), -1.05f, 1.05f, .03f, 7.6f, 0, .07f, .3f,
                        Vec3(.022f, .022f, .026f), true);
            }
        { // a stoop that is there, a door that is not, and the lantern of the title
            const Face s = w.stand(C - 5.2f, y, 53.15f, kToFront);
            Mesh& o = w.thing(s).of(K::Wood);
            for (int i = 0; i < 4; ++i) {
                crate(o, s, -.8f, .8f, 0, .19f * (float)(i + 1), 0, 1.24f - .31f * (float)i, Vec3(.30f, .27f, .23f), i ? 0u : (unsigned)kNoFoot);
                solidOn(w.s, s, -.8f, .8f, 0, .19f * (float)(i + 1), 0, 1.24f - .31f * (float)i);
            }
            crate(w.thing(s).of(K::Plaster), s, -.5f, .5f, .76f, 2.7f, .02f, .06f, Vec3(.06f, .16f, .14f), 0);
            const Vec3 l = w.h.at(C + 2.6f, y, 50.8f);
            NyPart& t = w.h.things.at(l);
            lathe(t.of(K::Ironwork), l, { { .22f, 0 }, { .16f, .2f }, { .06f, .4f }, { .045f, 2.9f }, { .09f, 3.0f } }, kIron, 9);
            lathe(t.glow, l, { { .10f, 3.0f }, { .17f, 3.35f }, { .15f, 3.42f } }, kWarm, 6);
            lathe(t.of(K::Ironwork), l, { { .19f, 3.42f }, { .05f, 3.6f }, { 0, 3.68f } }, kIron, 6);
            w.h.lamp(l + kUp * 2.75f + plan.in * -.4f, 60, 9);
            w.s.solid(C + 2.45f, C + 2.75f, y, y + 3.6f, 50.65f, 50.95f, Surface::Metal);
            bench(w, w.stand(C + .4f, y, 51.8f, kToFront), -1.0f, 1.0f, kSage * .8f, true);
        }
        for (int i = 0; i < 9; ++i) { // battens: some bare, some with lamps, some with cloths flown out of sight
            const float v = 47.0f + 1.0f * (float)i, h = i % 3 == 1 ? 8.9f : 11.6f + .9f * (float)(i % 4);
            Mesh& m = w.h.form(C, v).of(K::Metal);
            rod(m, w.h.at(C - 8.6f, h, v), w.h.at(C + 8.6f, h, v), .03f, .03f, kSteel * .6f, 6);
            for (float u : { -8.0f, -2.7f, 2.7f, 8.0f }) beam(m, w.h.at(C + u, h, v), w.h.at(C + u, 18.6f, v), .008f, kPaper * .6f);
            if (i % 3 == 1) {
                for (int n = 0; n < 6; ++n)
                    spotlight(w, w.h.at(C - 6.5f + 2.6f * (float)n, h - .28f, v),
                            w.h.at(C - 3.5f + 1.4f * (float)n, 1.1f, v + (i < 4 ? 2.6f : -1.5f)),
                            n % 3 == 0   ? Vec3(1, .62f, .30f)
                            : n % 3 == 1 ? Vec3(.45f, .60f, 1)
                                         : kWarm,
                            1.15f);
                w.h.lamp(w.h.at(C + (i == 4 ? -4.0f : 4.0f), 6.6f, v), 170, 14, i == 4 ? Vec3(.55f, .68f, 1) : kWarm);
            } else if (i % 3 == 2) {
                const Face c = w.stand(C, 0, v + .05f, kToFront);
                Mesh& p2 = w.h.form(C, v).of(K::Plaster);
                curtain(p2, c, -8.2f, 8.2f, h - (i == 2 ? 2.6f : 1.9f), h - .03f, 0, .03f, 1.4f,
                        i == 2 ? Vec3(.10f, .26f, .16f) : Vec3(.40f, .28f, .12f), true);
            }
        }
        { // the pin rail with its ropes, the fly gallery, the prompter's corner, the ghost light
            const Face r = w.wallOf(stage, 3);
            Mesh &o = w.h.form(1, 51).of(K::Wood), &p2 = w.h.form(1, 51).of(K::Plaster);
            const float x0 = w.x(stage, 3, 48.2f), x1 = w.x(stage, 3, 55.4f);
            for (float yy : { .95f, 1.25f }) crate(o, r, x0, x1, yy, yy + .1f, .3f, .42f, kOak * 1.2f, 0);
            for (int i = 0; i < 22; ++i) {
                const float a = x0 + .2f + .31f * (float)i;
                rod(o, r.at(a, .82f, .36f), r.at(a, 1.5f, .36f), .014f, .018f, kOak * 1.8f, 5);
                beam(p2, r.at(a, 1.3f, .37f), r.at(a, 16.8f, .16f), .009f, kLinen * .7f);
                if (i % 3 == 0) blob(p2, r.at(a, .72f, .45f), r.r * .07f, kUp * .22f, r.n * .06f, kLinen * .7f, 4, 7);
            }
            solidOn(w.s, r, x0, x1, 0, 1.4f, 0, .45f);
            crate(o, r, x0, x1, 6.2f, 6.3f, 0, 1.5f, kOak, 0);
            for (int i = 0; i <= 6; ++i)
                beam(w.h.form(1, 51).of(K::Metal), r.at(lerpf(x0, x1, (float)i / 6.0f), 6.3f, 1.45f),
                        r.at(lerpf(x0, x1, (float)i / 6.0f), 7.3f, 1.45f), .02f, kIron);
            beam(w.h.form(1, 51).of(K::Ironwork), r.at(x0, 7.3f, 1.45f), r.at(x1, 7.3f, 1.45f), .025f, kIron);
            const Face d = w.stand(22.6f, y, 47.2f, kToLeft);
            desk(w, d, 1.2f, Desk::Clerk, true);
            monitorOn(w, shifted(d, 0, -.6f, .76f), .4f, .25f, .45f, .1f, 1);
            look(w, d, 0, .75f, "The prompter's desk");
            const Vec3 l = w.h.at(C - 1.6f, y, 47.6f);
            lathe(w.h.things.at(l).of(K::Ironwork), l, { { .18f, 0 }, { .16f, .03f }, { .015f, .05f }, { .015f, 1.5f } }, kIron, 9);
            ball(w.h.things.at(l).glow, l + kUp * 1.57f, Vec3(.055f, .07f, .055f), kWarm, 5, 8);
        }
        look(w, w.stand(C, y, 49.6f, kToBack), 0, .5f, "The house, from the stage");
    }

    // ---- behind
    for (int i = 0; i < 3; ++i) vanity(w, w.wallOf(one, 2), w.x(one, 2, 4.4f + 1.9f * (float)i), 60u + (uint32_t)i);
    sit(w, turnedBack(shifted(w.wallOf(one, 2), w.x(one, 2, 6.3f), .95f)), 0, 0, "The star's own mirror");
    sofa(w, shifted(w.wallOf(one, 1), w.x(one, 1, 13.4f), .55f), 1.8f, kGilt * .7f);
    rail(w, w.stand(6.2f, kFoot, 12.1f, kToBack), -1.4f, 1.4f, 9, 31);
    rug(w, 4.2f, 8.0f, 13.3f, 16.0f, kFoot, kPlush * .6f, kGilt * .6f);
    globe(w, 6.3f, 3.1f, 14.4f, .18f, 95, .45f);
    for (int i = 0; i < 3; ++i) rail(w, w.stand(5.0f + 1.7f * (float)i, kFoot, 22.4f, kToRight), -2.1f, 2.1f, 15, 41u + (uint32_t)i);
    stock(w.h, shifted(w.wallOf(two, 2), 0, .035f), 1.0f, 6.6f, .0f, 4, .55f, .4f, Goods::Hats, kOak);
    globe(w, 4.1f, 3.1f, 21.4f, .18f, 90, .45f);
    globe(w, 8.0f, 3.1f, 24.4f, .18f, 0, .45f);
    {
        const Face b = w.stand(8.9f, kFoot, 19.4f, kToLeft);
        nyshop::Dice g(12);
        for (int i = 0; i < 2; ++i)
            nyshop::mannequin(w.pen(shifted(b, .75f * (float)i)), g, 0, 0, 0, i ? Vec3(.10f, .22f, .30f) : kPlush, kBlack * 2, true);
    }
    for (float v : { 14.0f, 22.0f, 30.0f, 38.0f, 43.0f }) downlight(w, 1.45f, 3.5f, v, 45);
    extinguisher(w, w.wallOf(pass, 3), w.x(pass, 3, 27));
    signOver(w, w.wallOf(pass, 1), w.x(pass, 1, 41.4f), 2.4f, .17f, "QUIET PLEASE", kSlate, kRed * 1.6f, true);
    w.label("Meridian Theatre", .5f * W, 14);
}

void cellar(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 251);
    const float W = plan.w, y = -4.2f;
    const int house = w.volume({ 0, W, 0, 8.8f, .9f, 24.0f }, K::Brick, kBrickDark, .9f);
    w.volume({ -7.2f, 14.8f, -4.8f, 0, .95f, 24.0f }, K::Brick, kBrickDark, 0, false);
    Finish top = finish(Vec3(.12f, .10f, .16f), 1.1f, kWalnut, Ground::Checks, Vec3(.05f, .05f, .06f), Vec3(.42f, .40f, .36f));
    top.grain = .4f;
    top.ceiling = Vec3(.10f, .08f, .12f);
    Finish vault = finish(kBrick * .75f, 0, kWalnut, Ground::Boards, Vec3(.13f, .08f, .05f), Vec3(.09f, .055f, .035f));
    vault.dress.skin = K::Brick;
    vault.dress.crown = 0;
    vault.ceiling = Vec3(.06f, .055f, .07f);
    const int entry = w.space({ .4f, 4.5f, kFoot, 3.3f, 1.3f, 8.6f }, top, "Jazz cellar door", .16f, .7f);
    const int shaft = w.space({ 4.85f, W - .4f, y, 3.3f, 1.3f, 12.0f }, vault, "Cellar stair", .12f, .7f);
    const int club = w.space({ -6.6f, 14.2f, y, -.9f, 12.35f, 23.6f }, vault, "Jazz cellar", .1f, .8f);
    const int bar_ = w.space({ 7.6f, 14.2f, y, -.9f, 3.6f, 12.35f }, vault, "Cellar bar", .1f, .8f);
    const int green = w.space({ -6.6f, 4.4f, y, -1.3f, 6.2f, 12.0f }, top, "Band room", .14f, .85f);
    w.door(entry, 0, 1.2f, 2.7f, 2.5f, kWalnut, .12f);
    w.door(entry, 1, 1.7f, 3.0f, 2.3f, kWalnut, .10f);
    w.door(shaft, 2, 5.2f, 6.8f, 2.3f, kWalnut, .12f);
    w.door(bar_, 2, 7.6f, 14.2f, 3.3f, kWalnut, 0);
    w.leafed(green, 2, -3.6f, -2.5f, kWalnut * 1.4f);
    w.windows(house, 0, .4f, W - .4f, 3, 1.15f, 4.9f, 7.0f, 2, 3, kIron, kLimeDark);
    w.window(house, 0, 5.0f, 6.9f, 1.0f, 2.6f, 2, 1, kIron, kLimeDark);
    w.raise();
    cutGround(w.s, 4.85f, W - .4f, 3.3f, 12.0f);
    vaultGround(w.s, -7.2f, 14.8f, .95f, 24.0f);

    const Face f = w.outer(house, 0);
    course(w, f, 0, W, 3.9f, .3f, .25f, kLimeDark);
    course(w, f, 0, W, 8.3f, .5f, .5f, kLimeDark);
    {
        NyPart& q = w.s.fine.at(f.at(3, 0, 0));
        Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster); // an awning over the door, a trumpet in neon tube
        bar(p, f, .9f, 3.0f, 2.95f, 3.05f, 0, 2.0f, kNavy * 1.6f, 0);
        bar(p, f, .9f, 3.0f, 2.70f, 2.95f, 1.98f, 2.0f, kNavy * 1.6f, 0);
        for (float x : { 1.0f, 2.9f }) rod(m, f.at(x, 0, 1.9f), f.at(x, 2.95f, 1.9f), .025f, .025f, kBrass, 7);
        written(p, f, 1.95f, 2.76f, .13f, 1.9f, "THE LOW NOTE", 2.004f, kGold);
        for (float x : { 1.0f, 2.9f }) w.s.out.solid(f.at(x, 1.45f, 1.9f), Vec3(.05f, 1.45f, .05f), Surface::Metal);
        crate(m, f, 6.3f, 6.5f, 4.3f, 8.0f, .02f, 1.0f, kBlack * 1.5f, 0);
        const Face s{ f.at(6.3f, 0, 0), f.n, -f.r, 1 }, t{ f.at(6.5f, 0, 1.0f), -f.n, f.r, 1 };
        for (const Face& e : { s, t }) {
            const char* n = "JAZZ";
            for (int i = 0; i < 4; ++i)
                written(q.glow, e, .5f, 7.15f - .78f * (float)i, .55f, .6f, std::string(1, n[i]), .02f,
                        i & 1 ? Vec3(.95f, .30f, .20f) : Vec3(.30f, .75f, .95f));
        }
        w.s.lamp(f.at(2, 2.4f, 1.0f), 60, 8);
        w.h.lamp(f.at(6.4f, 5.4f, 1.6f), 60, 9, Vec3(1.0f, .55f, .45f));
    }

    {
        const Face d = w.stand(2.4f, kFoot, 6.0f, kToFront);
        buffet(w, d, -1.95f, .6f, 1.05f, .6f, K::Wood, kWalnut * 1.3f, kBlack, 3);
        till(w.thing(d), turnedBack(d), .8f, 1.05f, .3f);
        serve(w, d, -.4f, .8f, NyUse::Work, kPhoto, "Pictures of the night for the papers");
        rail(w, w.stand(2.45f, kFoot, 8.0f, kToFront), -1.7f, 1.7f, 12, 8);
        for (int i = 0; i < 4; ++i) bill(w, w.wallOf(entry, 3), w.x(entry, 3, 2.3f + 1.0f * (float)i), 1.4f, .7f, 1.0f, (uint32_t)(i * 7 + 3));
        globe(w, 2.4f, 3.3f, 3.6f, .15f, 70, .5f);
    }
    { // down: twenty-five steps between brick
        NyPart& q = w.h.form(6, 6);
        const float um = .5f * (4.85f + W - .4f), wd = W - .4f - 4.85f;
        w.s.solid(4.85f, W - .4f, -.6f, kFoot, 1.3f, 3.3f);
        flat(w.h, q.of(K::Varnished), 4.85f, W - .4f, 1.3f, 3.3f, kFoot, true, kWalnut * 1.6f);
        flight(w.h, q.of(K::Varnished), w.stand(um, y, 3.3f + 25 * .27f, kToFront), wd, 4.35f, 25, .27f, 0, kWalnut * 1.6f, kWalnut);
        Mesh& m = w.h.form(6, 8).of(K::Metal);
        for (float u : { 4.92f, W - .47f }) { rod(m, w.h.at(u, y + 1.0f, 10.0f), w.h.at(u, kFoot + .95f, 3.4f), .022f, .022f, kBrass, 7); }
        for (int i = 0; i < 3; ++i)
            bill(w, w.stand(4.87f, y + 4.5f - 1.35f * (float)i, 5.0f + 2.1f * (float)i, kToRight), 0, 0, .8f, 1.1f, (uint32_t)(i * 5 + 40));
        globe(w, um, 3.3f, 4.2f, .14f, 60, .9f);
        globe(w, um, 3.3f, 9.0f, .14f, 70, 3.4f);
    }

    // ---- the cellar: the band on the left, tables, brick arches along the back
    const Vec3 lac(.05f, .035f, .03f);
    w.s.solid(-6.6f, -2.4f, y, y + .18f, 14.4f, 22.2f);
    w.s.solid(-6.6f, -2.75f, y + .18f, y + .36f, 14.7f, 21.9f);
    {
        NyPart& q = w.h.form(-4, 18);
        Mesh& o = q.of(K::Wood);
        w.s.box(o, -6.58f, -2.4f, y, y + .18f, 14.4f, 22.2f, kWalnut);
        w.s.box(o, -6.57f, -2.75f, y + .18f, y + .36f, 14.7f, 21.9f, Vec3(.20f, .12f, .07f));
        const float b = y + .36f;
        curtain(q.of(K::Velvet), w.wallOf(club, 3), w.x(club, 3, 14.6f), w.x(club, 3, 22.0f), .36f, 3.1f, .16f, .06f, .3f, Vec3(.20f, .02f, .06f));
        piano(w, w.stand(-4.9f, b, 21.1f, kToFront), true);
        drums(w, w.stand(-5.4f, b, 17.6f, kToRight), Vec3(.40f, .05f, .04f));
        doubleBass(w, w.stand(-5.6f, b, 15.6f, kToRight));
        saxophone(w, w.stand(-3.6f, b, 16.2f, kToRight));
        microphone(w, w.stand(-3.1f, b, 18.3f, kToRight), 1.5f);
        {
            const Face c = w.stand(-3.7f, b, 15.2f, kToRight);
            chair(w.thing(c), c, Seat::Slat, lac);
        }
        signOver(w, shifted(w.wallOf(club, 3), 0, .32f), w.x(club, 3, 18.0f), 2.45f, .34f, "THE LOW NOTE", kBlack, Vec3(.95f, .32f, .55f), true);
        look(w, w.stand(-2.4f, y, 18.3f, kToRight), 0, .75f, "The band on the stand");
    }
    for (int i = 0; i < 8; ++i) {
        static const float at[8][2] = { { .2f, 14.6f }, { .4f, 17.6f }, { .2f, 20.8f }, { 3.4f, 16.0f }, { 3.5f, 19.4f }, { 3.3f, 22.2f },
            { 6.8f, 17.8f }, { 6.9f, 21.2f } };
        const Face t = w.stand(at[i][0], y, at[i][1], i & 1 ? kToFront : kToLeft);
        cloche(w, t, .42f, i % 3 ? Vec3(.34f, .03f, .04f) : kLinen * .8f, i % 3 ? 3 : 4, lac, true);
    }
    sit(w, w.stand(1.15f, y, 17.6f, kToLeft), 0, 0, "A table by the stand");
    {
        const Face b = w.wallOf(club, 2);
        Mesh& m = w.h.form(4, 23).of(K::Brick);
        for (int i = 0; i < 6; ++i) {
            const float c = w.x(club, 2, -4.9f + 3.45f * (float)i);
            archRing(m, b, { c, 1.25f, 0, 1.9f, .9f }, .28f, .01f, .14f, kBrick * 1.05f, 12);
            for (float e : { -1.39f, 1.39f }) bar(m, b, c + e - .14f, c + e + .14f, 0, 1.9f, 0, .14f, kBrick * 1.05f);
            if (i % 2)
                bill(w, b, c, .75f, .9f, 1.3f, (uint32_t)(i * 11));
            else
                painting(w.h, b, c, 1.0f, 1.3f, .95f, i ? Picture::Discs : Picture::Bars, kBrass);
        }
    }
    for (int i = 0; i < 2; ++i) {
        cloche(w, w.stand(11.4f, y, 17.0f + 4.0f * (float)i, kToLeft), .42f, i ? kLinen * .8f : Vec3(.34f, .03f, .04f), 4, lac, true);
        bill(w, w.wallOf(club, 1), w.x(club, 1, 15.6f + 4.6f * (float)i), 1.0f, 1.2f, 1.6f, 90u + (uint32_t)i);
    }
    for (float u : { 5.3f, 10.9f })
        for (float v : { 14.6f }) {
            Mesh& m = w.h.form(u, v).of(K::Metal);
            column(m, w.h.at(u, y, v), 3.3f, .13f, Capital::Plain, kIron * 2, 12);
            w.s.solid(u - .14f, u + .14f, y, -.9f, v - .14f, v + .14f, Surface::Metal);
        }
    for (int i = 0; i < 6; ++i) {
        const float v = 13.3f + 1.95f * (float)i;
        w.s.box(w.h.form(4, v).of(K::Varnished), -6.59f, 14.19f, -1.14f, -.905f, v - .11f, v + .11f, kWalnut * .8f);
    }
    for (int i = 0; i < 4; ++i) {
        const float v = 15.3f + 1.95f * (float)(i % 3);
        spotlight(w, w.h.at(-.3f - .5f * (float)i, -1.42f, v), w.h.at(-4.6f, y + 1.2f, 15.6f + 1.7f * (float)i),
                i & 1 ? Vec3(.5f, .4f, 1) : Vec3(1, .55f, .25f));
    }
    w.h.lamp(w.h.at(-2.9f, -1.7f, 18.3f), 120, 11, Vec3(1.0f, .58f, .38f));
    w.h.lamp(w.h.at(-4.2f, -1.7f, 20.2f), 60, 9, Vec3(.55f, .5f, 1));
    for (auto& p : { Vec3(1.6f, 0, 19.0f), Vec3(5.2f, 0, 20.6f), Vec3(5.4f, 0, 16.6f), Vec3(10.6f, 0, 18.8f) })
        dish(w, p.x, -.9f, p.z, 45, kRed * .5f, .95f);

    // ---- the bar
    {
        const Face b = shifted(w.wallOf(bar_, 1), w.x(bar_, 1, 7.8f), 1.75f);
        buffet(w, b, -3.6f, 3.6f, 1.1f, .6f, K::Wood, kWalnut * 1.4f, kBlack, 6);
        NyPart& q = w.thing(b);
        rod(q.of(K::Bronze), b.at(-3.6f, .2f, .2f), b.at(3.6f, .2f, .2f), .025f, .025f, kBrass, 7);
        for (int i = 0; i < 6; ++i) chair(q, turnedBack(shifted(b, -3.0f + 1.2f * (float)i, .55f)), Seat::Stool, kLeather);
        const Face s = shifted(w.wallOf(bar_, 1), 0, .03f);
        stock(w.h, s, w.x(bar_, 1, 11.2f), w.x(bar_, 1, 4.4f), .95f, 3, .45f, .32f, Goods::Bottles, kWalnut * 1.3f);
        buffet(w, shifted(w.wallOf(bar_, 1), w.x(bar_, 1, 7.8f), .5f), -3.4f, 3.4f, .9f, .46f, K::Wood, kWalnut, kBlack, 5);
        panel(w.thing(s).glow, s, w.x(bar_, 1, 11.2f), w.x(bar_, 1, 4.4f), 2.34f, 2.38f, .10f, Vec3(.95f, .45f, .20f));
        for (int i = 0; i < 9; ++i)
            lathe(q.of(K::Metal), b.at(-2.0f + .15f * (float)i, 1.1f, -.3f - .07f * (float)(i & 1)),
                    { { .03f, 0 }, { .034f, .09f }, { .03f, .09f }, { .02f, .02f } }, Vec3(.44f, .46f, .46f), 8);
        serve(w, b, .4f, .95f, NyUse::Shop, 5, "The bar at the Low Note");
        sit(w, shifted(b, -1.8f, .55f), 0, .0f, "A stool at the bar");
        w.s.out.places.back().yaw = std::atan2(-b.n.x, -b.n.z);
        for (float v : { 5.0f, 7.8f, 10.6f }) dish(w, 12.2f, -.9f, v, 50, kBottle, .9f);
        for (int i = 0; i < 2; ++i) {
            const Face c = w.wallOf(bar_, 3);
            const float x = w.x(bar_, 3, 5.6f + 3.4f * (float)i);
            bill(w, c, x, .85f, 1.0f, 1.4f, (uint32_t)(70 + i));
            cloche(w, shifted(c, x, .95f), .36f, kBlack * 2, 2, lac, true);
        }
    }

    {
        vanity(w, w.wallOf(green, 3), w.x(green, 3, 8.0f), 5);
        vanity(w, w.wallOf(green, 3), w.x(green, 3, 9.9f), 6);
        sofa(w, shifted(w.wallOf(green, 0), w.x(green, 0, 1.4f), .55f), 2.2f, kBottle * 1.2f);
        sit(w, shifted(w.wallOf(green, 0), w.x(green, 0, 1.4f), .55f), 0, .66f, "The band's sofa");
        piano(w, w.stand(3.55f, y, 9.6f, kToLeft), false);
        rug(w, -3.8f, 1.6f, 7.6f, 10.8f, y, Vec3(.26f, .05f, .05f), kNavy * 1.6f);
        {
            const Face c = w.stand(-1.2f, y, 9.4f, kToFront);
            roundTable(w.thing(c), c.o, .4f, kWalnut, false);
            w.s.solid(-1.4f, -1.0f, y, y + .74f, 9.2f, 9.6f);
        }
        board(w, w.wallOf(green, 2), w.x(green, 2, 1.4f), 1.1f, 1.6f, 1.0f, false);
        globe(w, -3.6f, -1.3f, 9.0f, .15f, 60, .35f);
        globe(w, 1.6f, -1.3f, 9.0f, .15f, 60, .35f);
    }
    w.label("The Low Note", .5f * W, 6);
}

}} // namespace pm::nyciv
