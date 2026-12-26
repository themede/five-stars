// NyCivicScreen.cpp - a picture house, and the studio that is putting it out of business.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
const Vec3 kTeal(.05f, .24f, .25f), kCoral(.62f, .24f, .16f), kSand(.64f, .54f, .38f);

// A fin of plaster on a wall with light lying behind it.
void lightFin(Works& w, const Face& f, float x, float y0, float y1, const Vec3& col, const Vec3& light) {
    NyPart& q = w.h.forms.at(f.at(x, 0, 0));
    bar(q.of(K::Plaster), f, x - .32f, x + .32f, y0, y1, .16f, .24f, col, 0);
    facing(q.of(K::Plaster), -f.n, f.at(x - .32f, y0, .16f), f.at(x + .32f, y0, .16f), f.at(x + .32f, y1, .16f), f.at(x - .32f, y1, .16f), col);
    for (float e : { -1.0f, 1.0f }) panel(q.glow, f, e < 0 ? x - .42f : x + .30f, e < 0 ? x - .30f : x + .42f, y0 + .1f, y1 - .1f, .03f, light);
}
void projector(Works& w, const Face& f) { // its beam goes along d
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    const Vec3 grey(.16f, .20f, .19f);
    lathe(m, f.o, { { .30f, 0 }, { .28f, .06f }, { .10f, .12f }, { .09f, .82f } }, grey, 10);
    crate(m, f, -.17f, .17f, .82f, 1.42f, -.42f, .30f, grey * 1.3f, 0);
    crate(m, f, -.26f, .26f, .84f, 1.40f, -1.08f, -.44f, grey * .9f, 0);
    rod(m, f.at(0, 1.40f, -.78f), f.at(0, 2.6f, -.78f), .09f, .09f, kSteel, 9);
    for (float d : { -.06f, .0f }) {
        const float y = d < -.01f ? .60f : 1.80f, e = d < -.01f ? -.34f : .02f;
        rod(m, f.at(-.07f, y, e), f.at(.07f, y, e), .34f, .34f, kSlate, 18);
        for (float x : { -.075f, .075f })
            for (int k = 0; k < 3; ++k) {
                const float a = TWO_PI * (float)k / 3.0f;
                const Vec3 c = f.at(x * 1.02f, y + .19f * std::cos(a), e + .19f * std::sin(a));
                rod(m, c, c + f.r * (x > 0 ? .006f : -.006f), .08f, .08f, kBlack, 8);
            }
    }
    rod(m, f.at(0, 1.18f, .30f), f.at(0, 1.18f, .56f), .055f, .065f, kBrass, 10);
    ball(q.glow, f.at(0, 1.18f, .565f), Vec3(.045f, .045f, .012f), kDay, 4, 8);
    solidOn(w.s, f, -.27f, .27f, 0, 1.5f, -1.08f, .4f, Surface::Metal);
}
void studioCamera(Works& w, const Face& f, bool live) { // looks along d
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    const Vec3 grey(.30f, .32f, .33f);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3.0f;
        const Vec3 d = f.r * std::sin(a) - f.n * std::cos(a);
        beam(m, f.at(0, .20f, 0), f.o + d * .52f + kUp * .10f, .035f, kSlate);
        ball(m, f.o + d * .52f + kUp * .07f, Vec3(.07f, .07f, .07f), kBlack, 4, 8);
    }
    lathe(m, f.o, { { .14f, .14f }, { .13f, .75f }, { .09f, .76f }, { .08f, 1.25f }, { .15f, 1.28f }, { .15f, 1.34f }, { 0, 1.34f } }, grey, 11);
    crate(m, f, -.18f, .18f, 1.36f, 1.76f, -.42f, .36f, grey * 1.3f, 0);
    crate(m, f, -.14f, .14f, 1.76f, 1.94f, -.46f, -.10f, kSlate, 0);
    rod(m, f.at(0, 1.56f, .36f), f.at(0, 1.56f, .74f), .10f, .12f, kBlack, 12);
    rod(m, f.at(0, 1.56f, .74f), f.at(0, 1.56f, .75f), .10f, .10f, Vec3(.08f, .10f, .20f), 12);
    crate(m, f, -.21f, .21f, 1.70f, 1.73f, .70f, .95f, kBlack, 0);
    for (float e : { -1.0f, 1.0f }) beam(m, f.at(.14f * e, 1.42f, -.40f), f.at(.24f * e, 1.22f, -.92f), .016f, kBlack);
    monitorOn(w, turnedBack(shifted(f, 0, -.46f)), 0, 1.77f, .24f, .06f, 3);
    if (live) crate(q.glow, f, -.06f, .06f, 1.945f, 2.0f, -.2f, -.1f, Vec3(1, .06f, .03f), 0);
    solidOn(w.s, f, -.3f, .3f, 0, 1.8f, -.42f, .5f, Surface::Metal);
}
}

void cinema(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 307);
    const float W = plan.w, C = .5f * W;
    const int house = w.volume({ 0, W, 0, 10.4f, .9f, 43.2f }, K::Stone, kSand, .9f);
    w.base(house, K::Stone, kTeal * .8f, 1.0f);
    Finish deco = finish(kSand * .95f, 1.0f, kTeal, Ground::Tiles, Vec3(.36f, .10f, .08f), Vec3());
    deco.dress.dadoSkin = K::Stone;
    deco.dress.crown = .35f;
    deco.dress.trim = kGold;
    deco.grain = .9f;
    Finish dark = finish(Vec3(.16f, .05f, .07f), 1.3f, Vec3(.05f, .03f, .035f), Ground::Carpet, Vec3(.14f, .03f, .05f), Vec3());
    dark.dress.dadoSkin = K::Plaster;
    dark.dress.crown = .4f;
    dark.dress.trim = Vec3(.36f, .22f, .09f);
    dark.ceiling = Vec3(.10f, .05f, .08f);
    Finish box_ = finish(kInstitute * .7f, 1.1f, kSlate * 1.5f, Ground::Boards, kOak, kOak * .8f);
    box_.dress.crown = 0;
    box_.dress.dadoSkin = K::Plaster;
    Finish wet = finish(kTileWhite, 1.6f, kTeal * 1.6f, Ground::Checks, kTileWhite, kTeal);
    wet.dress.dadoSkin = K::Stone;
    wet.grain = .3f;
    const int lobby = w.space({ .4f, W - .4f, kFoot, 4.8f, 1.3f, 9.0f }, deco, "Cinema lobby", .3f, .45f);
    const int lockA = w.space({ 5.0f, 7.0f, kFoot, 2.8f, 9.4f, 12.2f }, dark, "Curtained way left", .08f, .8f),
              lockB = w.space({ 20.8f, 22.8f, kFoot, 2.8f, 9.4f, 12.2f }, dark, "Curtained way right", .08f, .8f);
    const int hall = w.space({ 4.2f, 23.6f, kFoot, 9.4f, 12.6f, 42.6f }, dark, "Picture house", .08f, .85f);
    const int well = w.space({ .4f, 3.2f, kFoot, 8.4f, 9.4f, 15.8f }, box_, "Projectionist's stair", .16f, .6f);
    const int landing = w.space({ 3.55f, 8.6f, 5.1f, 7.7f, 9.4f, 11.4f }, box_, "Film store", .16f, .7f);
    const int booth = w.space({ 8.95f, 18.8f, 5.1f, 8.4f, 7.4f, 12.2f }, box_, "Projection room", .15f, .75f);
    const int wash = w.space({ 24.0f, W - .4f, kFoot, 3.2f, 9.4f, 17.4f }, wet, "Cinema washroom", .24f, .55f);
    w.door(lobby, 0, 8.6f, 10.9f, 2.7f, kBrass, .12f);
    w.door(lobby, 0, 12.1f, 14.4f, 2.7f, kBrass, .12f);
    for (int k : { lockA, lockB }) {
        const float u = k == lockA ? 5.3f : 21.1f;
        w.door(k, 0, u, u + 1.4f, 2.4f, kGold * .8f, .12f);
        w.door(k, 2, u, u + 1.4f, 2.4f, kGold * .5f, .10f);
    }
    w.leafed(lobby, 2, .7f, 1.75f, kTeal * 1.3f);
    w.door(lobby, 2, 25.2f, 26.4f, 2.2f, kTeal, .10f);
    w.door(landing, 3, 9.6f, 10.65f, 2.1f, kOak, .07f);
    w.door(landing, 1, 9.7f, 10.9f, 2.1f, kOak, .07f);
    for (float u : { 10.9f, 13.5f, 16.1f }) w.hatch(booth, 2, u, u + .8f, 5.95f, 6.55f, kSlate, .05f);
    w.raise();

    // ---- the front: a sweep of canopy, a fin as high as the law allows, bands of light
    const Face f = w.outer(house, 0);
    {
        NyPart& q = w.s.fine.at(f.at(12, 0, 1));
        Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster), &st = q.of(K::Stone);
        for (int i = 0; i < 3; ++i) bar(st, f, 0, W, 5.4f + .32f * (float)i, 5.56f + .32f * (float)i, 0, .10f, kTeal * 1.4f, 0);
        for (int i = 0; i < 9; ++i) {
            const float x = 2.6f + 2.83f * (float)i;
            if (std::fabs(x - 11.5f) < 2.2f) continue;
            bar(st, f, x - .55f, x + .55f, 6.5f, 10.0f, 0, .14f, kSand * 1.12f, 0);
            panel(q.glow, f, x - .06f, x + .06f, 6.7f, 9.8f, .15f, kCoral * 1.3f);
        }
        const float x0 = 6.2f, x1 = 16.8f, y0 = 3.35f, y1 = 4.65f;
        std::vector<Vec3> rim;
        const int seg = 12;
        for (int i = 0; i <= seg; ++i) {
            const float t = PI * (float)i / (float)seg;
            rim.push_back(f.at(.5f * (x0 + x1) - .5f * (x1 - x0) * std::cos(t), 0, .9f + 1.7f * std::sin(t)));
        }
        rim.push_back(f.at(x1, 0, 0));
        rim.push_back(f.at(x0, 0, 0));
        for (int i = 0; i < (int)rim.size() - 1; ++i) {
            const Vec3 a = rim[(size_t)i], b = rim[(size_t)i + 1], mid = f.at(.5f * (x0 + x1), 0, .4f);
            auto up = [&](const Vec3& v, float y) { return v + kUp * y; };
            if (i <= seg) {
                facing(m, (a + b) * .5f - mid, up(a, y0), up(b, y0), up(b, y1), up(a, y1), kBlack * 1.8f);
                const Vec3 o = normalizeSafe(cross(b - a, kUp), f.n) * (dot(cross(b - a, kUp), (a + b) * .5f - mid) > 0 ? .02f : -.02f);
                if (i < seg)
                    facing(q.glow, o, up(a, y0 + .22f) + o, up(b, y0 + .22f) + o, up(b, y1 - .22f) + o, up(a, y1 - .22f) + o, Vec3(.88f, .84f, .74f));
            }
            tri(p, -kUp, up(mid, y0), up(a, y0), up(b, y0), kSand);
            tri(m, kUp, up(mid, y1), up(a, y1), up(b, y1), kBlack * 1.8f);
        }
        const Face face = shifted(f, 0, 2.62f);
        written(m, face, .5f * (x0 + x1), y0 + .66f, .30f, 2.6f, "NOW", .02f, kBlack);
        written(p, face, .5f * (x0 + x1), y0 + .30f, .26f, 2.9f, "BLUE CIRCLES", .02f, kRed);
        for (int i = 0; i < 9; ++i)
            for (int k = 0; k < 3; ++k)
                ball(q.glow, f.at(x0 + 1.0f + 1.07f * (float)i, y0 - .03f, .45f + .62f * (float)k), Vec3(.08f, .05f, .08f), kWarm, 3, 6);
        solidOn(w.s, f, x0, x1, y0, y1, 0, 1.7f, Surface::Metal);
        w.s.lamp(f.at(9.0f, 2.85f, 1.2f), 150, 12);
        w.s.lamp(f.at(14.0f, 2.85f, 1.2f), 150, 12);
        // The fin, its letters one under the other on both sides.
        const float xf = 11.5f;
        crate(m, f, xf - .22f, xf + .22f, 4.65f, 13.4f, .0f, 1.5f, kTeal * .9f, 0);
        crate(m, f, xf - .30f, xf + .30f, 13.4f, 13.7f, -.0f, 1.7f, kCoral, 0);
        const Face l{ f.at(xf - .22f, 0, 0), f.n, -f.r, 1.5f }, r{ f.at(xf + .22f, 0, 1.5f), -f.n, f.r, 1.5f };
        const char* n = "ORBIT";
        for (const Face& e : { l, r }) {
            for (int i = 0; i < 5; ++i)
                written(q.glow, e, .75f, 11.85f - 1.45f * (float)i, 1.0f, 1.1f, std::string(1, n[i]), .02f,
                        i & 1 ? Vec3(.98f, .74f, .30f) : Vec3(.98f, .42f, .24f));
            for (float x : { .12f, 1.38f }) panel(q.glow, e, x - .03f, x + .03f, 4.9f, 13.2f, .015f, Vec3(.35f, .90f, .90f));
        }
        w.h.lamp(f.at(xf, 7.4f, 2.6f), 90, 12, Vec3(1.0f, .58f, .40f));
        for (float x : { 3.0f, 5.2f, 18.6f, 21.4f, 24.2f }) {
            crate(q.of(K::Bronze), f, x - .6f, x + .6f, 1.15f, 2.95f, 0, .08f, kBrass, 0);
            bill(w, shifted(f, 0, .085f), x, 1.25f, 1.02f, 1.6f, (uint32_t)(x * 10));
        }
    }

    // ---- the lobby: a kiosk for tickets, corn in a glass box, bills of what is coming
    for (float v : { 3.6f, 6.8f })
        for (float u : { 4.6f, 11.4f, 18.2f, 24.4f }) {
            NyPart& q = w.h.thing(u, v);
            lathe(q.of(K::Plaster), w.h.at(u, 4.8f, v), { { 0, -.30f }, { .55f, -.28f }, { .60f, -.20f }, { .60f, -.14f } }, kSand, 18);
            lathe(q.glow, w.h.at(u, 4.8f, v), { { .60f, -.14f }, { .72f, -.04f } }, kWarm, 18);
            if ((v > 5) == (u < 12)) w.h.lamp(w.h.at(u, 4.15f, v), 130, 12);
        }
    {
        const Face d = w.stand(13.9f, kFoot, 6.4f, kToFront);
        NyPart& q = w.thing(d);
        buffet(w, shifted(d, 0, .6f), -1.2f, 1.2f, 1.08f, 1.5f, K::Wood, kTeal * 1.3f, kBrass, 3);
        for (float x : { -1.12f, 1.12f })
            for (float e : { -.82f, .52f }) crate(q.of(K::Bronze), d, x - .04f, x + .04f, 1.08f, 2.4f, e - .04f, e + .04f, kBrass);
        crate(q.of(K::Metal), d, -1.3f, 1.3f, 2.4f, 2.72f, -1.0f, .7f, kTeal * 1.3f, 0);
        written(q.glow, d, 0, 2.47f, .18f, 2.2f, "TICKETS", .71f, kWarm);
        solidOn(w.s, d, -1.2f, 1.2f, 1.08f, 2.7f, -.9f, .6f, Surface::Glass);
        till(q, turnedBack(d), .4f, 1.08f, -.2f);
        papers(q.of(K::Plaster), d, .35f, 1.08f, .2f, 3, 3);
        serve(w, shifted(d, 0, .6f), 0, .8f, NyUse::Look, 0, "One for the next showing");
    }
    {
        const Face b = shifted(w.wallOf(lobby, 1), w.x(lobby, 1, 5.2f), 1.5f);
        buffet(w, b, -2.5f, 2.5f, 1.05f, .62f, K::Wood, kCoral * .8f, kSand, 5);
        NyPart& q = w.thing(b);
        Mesh& m = q.of(K::Metal);
        {
            const float x = -1.6f;
            crate(m, b, x - .45f, x + .45f, 1.05f, 1.15f, -.55f, -.05f, kRed, 0);
            crate(m, b, x - .47f, x + .47f, 1.95f, 2.15f, -.57f, -.03f, kRed, 0);
            for (float e : { -.43f, .43f })
                for (float g : { -.53f, -.07f }) beam(m, b.at(x + e, 1.15f, g), b.at(x + e, 1.95f, g), .02f, kBrass);
            Mesh& p = q.of(K::Plaster);
            nyshop::Dice g(4);
            for (int i = 0; i < 70; ++i)
                ball(p, b.at(x + g.in(-.38f, .38f), 1.17f + g.in(0, .28f), g.in(-.48f, -.11f)), Vec3(.035f, .03f, .035f),
                        Vec3(.72f, .64f, .40f) * g.in(.85f, 1.1f), 2, 5);
            lathe(m, b.at(x, 1.62f, -.3f), { { .14f, 0 }, { .16f, .16f }, { .17f, .16f }, { .02f, .2f } }, kSteel, 10);
            written(q.glow, b, x, 1.98f, .13f, .8f, "HOT CORN", -.025f, kWarm);
        }
        for (int i = 0; i < 3; ++i)
            lathe(m, b.at(.2f + .5f * (float)i, 1.05f, -.3f), { { .13f, 0 }, { .13f, .5f }, { .05f, .55f }, { 0, .55f } }, i == 1 ? kGold : kChrome,
                    11);
        for (int i = 0; i < 8; ++i)
            lathe(q.of(K::Plaster), b.at(1.7f + .12f * (float)(i % 4), 1.05f, -.2f - .16f * (float)(i / 4)),
                    { { .035f, 0 }, { .05f, .13f }, { .045f, .13f }, { 0, .1f } }, i & 1 ? kRed : kPaper, 8);
        stock(w.h, shifted(w.wallOf(lobby, 1), 0, .035f), w.x(lobby, 1, 7.6f), w.x(lobby, 1, 2.8f), 1.05f, 3, .42f, .3f, Goods::Sweets, kTeal);
        serve(w, b, 1.0f, .8f, NyUse::Shop, 0, "Sweets and hot corn");
    }
    ropeLine(w, { w.h.at(10.6f, kFoot, 4.6f), w.h.at(10.6f, kFoot, 6.0f), w.h.at(10.6f, kFoot, 7.4f) }, kCoral);
    {
        const Face b = w.wallOf(lobby, 3);
        for (int i = 0; i < 3; ++i) bill(w, b, w.x(lobby, 3, 2.8f + 2.3f * (float)i), 1.35f, 1.3f, 2.0f, 20u + (uint32_t)i);
        sofa(w, w.stand(3.6f, kFoot, 5.4f, kToRight), 2.4f, kTeal * 1.3f);
        sit(w, w.stand(3.6f, kFoot, 5.4f, kToRight), 0, .66f, "Waiting for the second showing");
    }
    {
        const Face b = w.wallOf(lobby, 2);
        for (float u : { 6.0f, 21.8f }) signOver(w, b, w.x(lobby, 2, u), 2.85f, .2f, "SCREEN", kBlack, kCoral * 1.5f, true);
        named(w.h.form(C, 9).of(K::Bronze), b, w.x(lobby, 2, 13.9f), 3.3f, .62f, 7, "ORBIT", .03f, kBrass);
        painting(w.h, b, w.x(lobby, 2, 13.9f), 1.3f, 5.0f, 1.5f, Picture::Discs, kBrass);
        for (float u : { 10.2f, 17.7f }) bill(w, b, w.x(lobby, 2, u), 1.3f, 1.1f, 1.6f, (uint32_t)u);
        clockOn(w, b, w.x(lobby, 2, 24.1f), 3.5f, .36f);
    }

    for (int k : { lockA, lockB }) {
        const Box3 b = w.at(k).b;
        downlight(w, .5f * (b.u0 + b.u1), b.y1, 10.8f, 22, kCoral * 1.4f);
        Mesh& c = w.h.thing(b.u0 + 1, 11).of(K::Plaster);
        for (float u : { b.u0 + .06f, b.u1 - .42f })
            curtain(c, w.stand(u + .18f, kFoot, 11.95f, kToFront), -.18f, .18f, .03f, 2.5f, 0, .05f, .18f, Vec3(.34f, .03f, .05f), true);
    }

    // ---- the house: five hundred seats before one sheet
    for (int i = 0; i < 20; ++i) {
        const Face r = w.stand(7.2f, kFoot, 15.6f + 1.0f * (float)i, kToBack);
        tipSeats(w, r, -13.4f, 0, Vec3(.34f, .04f, .06f), kBlack * 2, i % 5 != 2);
        if (i == 12) sit(w, r, -6.7f, .33f, "A seat in the dark");
    }
    for (int side : { 1, 3 }) {
        const Face b = w.wallOf(hall, side);
        for (int i = 0; i < 7; ++i)
            lightFin(w, b, w.x(hall, side, 16.2f + 3.6f * (float)i), 1.6f, 8.2f, Vec3(.30f, .13f, .12f),
                    i % 2 ? Vec3(.60f, .24f, .10f) : Vec3(.10f, .32f, .40f));
        for (int i = 0; i < 9; ++i) {
            NyPart& q = w.h.things.at(b.at(w.x(hall, side, 15.0f + 3.0f * (float)i), 0, 0));
            bar(q.glow, b, w.x(hall, side, 15.0f + 3.0f * (float)i) - .10f, w.x(hall, side, 15.0f + 3.0f * (float)i) + .10f, .30f, .36f, .03f, .05f,
                    Vec3(.60f, .42f, .20f), 0);
        }
    }
    for (int i = 0; i < 4; ++i) {
        NyPart& q = w.h.form(C, 16 + 7 * (float)i);
        lathe(q.of(K::Plaster), w.h.at(C, 9.4f, 17.0f + 6.6f * (float)i), { { 0, -.34f }, { 1.9f, -.30f }, { 2.0f, -.18f } }, Vec3(.30f, .13f, .12f),
                24);
        lathe(q.glow, w.h.at(C, 9.4f, 17.0f + 6.6f * (float)i), { { 2.0f, -.17f }, { 2.25f, -.03f } }, Vec3(.55f, .24f, .12f), 24);
        w.h.lamp(w.h.at(C, 8.4f, 17.0f + 6.6f * (float)i), i < 2 ? 40.0f : 26.0f, 14, Vec3(1.0f, .55f, .35f));
    }
    {
        const Sheet& s = kScreen;
        const Face b = w.stand(.5f * (s.u0 + s.u1), 0, s.v, kToFront);
        NyPart& q = w.h.form(C, 41);
        Mesh &p = q.of(K::Plaster), &o = q.of(K::Wood);
        const float a = .5f * (s.u1 - s.u0);
        w.s.box(o, 4.8f, 23.0f, kFoot, .95f, 39.9f, 42.6f, Vec3(.10f, .05f, .04f));
        w.s.solid(4.8f, 23.0f, kFoot, .95f, 39.9f, 42.6f);
        panel(p, b, -a, a, s.y0, s.y1, -.03f, kLinen * .5f);
        for (float e : { -1.0f, 1.0f }) {
            bar(p, b, e < 0 ? -a - .3f : a, e < 0 ? -a : a + .3f, s.y0 - .25f, s.y1 + .25f, -.1f, .05f, kBlack, 0);
            curtain(p, b, e < 0 ? -a - 2.0f : a + .15f, e < 0 ? -a - .15f : a + 2.0f, .97f, 9.0f, .35f, .11f, .42f, Vec3(.36f, .03f, .06f));
        }
        bar(p, b, -a, a, s.y1, s.y1 + .25f, -.1f, .05f, kBlack, 0);
        bar(p, b, -a, a, s.y0 - .25f, s.y0, -.1f, .05f, kBlack, 0);
        swag(p, b, -a - 2.0f, a + 2.0f, 9.38f, .7f, 9, .5f, Vec3(.40f, .04f, .07f), kGold);
        for (int i = 0; i < 16; ++i)
            panel(q.glow, w.stand(4.8f, 0, 39.9f, kToFront), -1.1f * (float)i - 1.5f, -1.1f * (float)i - .8f, .80f, .86f, .012f,
                    Vec3(.50f, .20f, .10f));
        w.h.lamp(w.h.at(C, 4.6f, 38.2f), 70, 15, Vec3(.70f, .80f, 1.0f));
        look(w, w.stand(C, kFoot, 39.9f, kToFront), 0, 1.2f, "Under the screen");
    }

    // ---- above: reels in tins, three machines, a slit to see by
    w.dogleg(w.at(well).b, kFoot, 5.1f, kOak * 1.2f, kSlate * 1.6f, nya::Rail::Iron);
    globe(w, 1.8f, 8.4f, 11.2f, .15f, 70, 1.1f);
    downlight(w, 1.2f, 2.6f + 5.78f, 14.8f, 40);
    {
        const Face b = w.wallOf(landing, 0);
        stock(w.h, shifted(b, 0, .035f), .6f, 4.4f, 0, 4, .5f, .42f, Goods::Tins, kSlate * 2);
        globe(w, 6.0f, 7.7f, 10.6f, .13f, 55, .35f);
    }
    for (float u : { 11.6f, 14.2f, 16.8f }) projector(w, w.stand(u, 5.1f, 11.2f, kToBack));
    {
        const Face b = w.wallOf(booth, 0);
        buffet(w, shifted(b, w.x(booth, 0, 14.4f), .68f), -2.2f, 2.2f, .9f, .62f, K::Wood, kOak, kSlate, 4);
        NyPart& q = w.h.things.at(b.at(w.x(booth, 0, 14.4f), 0, .4f));
        Mesh& m = q.of(K::Metal);
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = b.at(w.x(booth, 0, 14.4f) - 1.2f + 1.1f * (float)i, .93f, .36f);
            rod(m, c, c + kUp * .03f, .30f, .30f, kSlate, 16);
            rod(m, c + kUp * .03f, c + kUp * .032f, .24f, .24f, Vec3(.10f, .05f, .04f), 16);
        }
        board(w, b, w.x(booth, 0, 11.0f), 1.2f, 1.2f, .9f, false);
        clockOn(w, b, w.x(booth, 0, 17.4f), 2.2f, .25f);
        {
            const Face c = w.stand(10.0f, 5.1f, 9.6f, kToBack);
            chair(w.thing(c), c, Seat::Club, kLeather);
            sit(w, c, 0, 0, "The projectionist's chair");
        }
        look(w, turnedBack(shifted(w.wallOf(booth, 2), w.x(booth, 2, 13.0f), 1.5f)), 0, 0, "The machines at work");
        globe(w, 11.6f, 8.4f, 9.4f, .15f, 45, .4f);
        globe(w, 16.6f, 8.4f, 9.4f, .15f, 45, .4f);
    }
    stall(w, w.wallOf(wash, 1), w.x(wash, 1, 17.2f), 4, 1.1f, kTeal * 1.4f);
    for (int i = 0; i < 4; ++i) basin(w, w.wallOf(wash, 3), w.x(wash, 3, 12.0f + 1.0f * (float)i), true);
    tubes(w, 25.4f, 3.2f, 11.4f, 1.3f, false, 85);
    tubes(w, 25.0f, 3.2f, 15.4f, 1.3f, false, 85);
    w.label("Orbit Cinema", C, 14);
}

void studio(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 353);
    const float W = plan.w, C = .5f * W;
    const int house = w.volume({ 0, W, 0, 11.2f, .9f, 37.0f }, K::Brick, kBrickBuff, .9f);
    w.base(house, K::Stone, kBlack * 2.2f, .6f);
    Finish smart = finish(kWhitewash, 0, kWalnut, Ground::Tiles, Vec3(.34f, .34f, .36f), Vec3());
    smart.dress.crown = 0;
    smart.grain = .8f;
    Finish pink = finish(Vec3(.62f, .46f, .42f), 0, kWalnut, Ground::Checks, kLinen, kSlate * 2);
    pink.grain = .4f;
    Finish desk_ = finish(kSlate * 1.6f, 1.0f, kWalnut, Ground::Carpet, kSlate, Vec3());
    desk_.dress.crown = 0;
    desk_.ceiling = kSlate * 1.4f;
    Finish black = finish(Vec3(.05f, .055f, .065f), 0, kBlack, Ground::Plain, Vec3(.17f, .18f, .20f), Vec3());
    black.dress.crown = 0;
    black.ceiling = kBlack * 1.4f;
    const int lobby = w.space({ .4f, 10.0f, kFoot, 4.4f, 1.3f, 10.0f }, smart, "Television reception", .33f, .5f);
    const int paint = w.space({ 10.4f, 16.6f, kFoot, 3.2f, 1.3f, 10.0f }, pink, "Make-up room", .28f, .7f);
    const int control = w.space({ 17.0f, W - .4f, kFoot, 3.4f, 1.3f, 10.0f }, desk_, "Control room", .12f, .8f);
    const int floor_ = w.space({ .4f, W - .4f, kFoot, 9.4f, 10.4f, 36.5f }, black, "Television studio", .14f, .8f);
    w.door(lobby, 0, 4.0f, 6.4f, 2.9f, kSteel, .10f);
    w.door(lobby, 2, 7.6f, 9.2f, 2.5f, kSteel, .10f);
    w.leafed(lobby, 1, 6.4f, 7.6f, kWalnut * 1.4f);
    w.door(paint, 2, 13.0f, 14.4f, 2.3f, kSteel, .08f);
    w.door(control, 2, 17.2f, 18.4f, 2.3f, kSteel, .08f);
    w.hatch(control, 2, 19.4f, 26.4f, 1.25f, 2.65f, kSlate, .08f);
    w.windows(house, 0, 1.0f, 3.6f, 1, 2.2f, .7f, 3.6f, 1, 1, kSteel, kLimeDark);
    w.windows(house, 0, 6.8f, 9.6f, 1, 2.2f, .7f, 3.6f, 1, 1, kSteel, kLimeDark);
    w.windows(house, 0, .6f, W - .6f, 9, 2.4f, 5.6f, 7.2f, 3, 1, kSteel, kLimeDark);
    w.windows(house, 0, .6f, W - .6f, 9, 2.4f, 8.4f, 10.0f, 3, 1, kSteel, kLimeDark);
    w.raise();

    const Face f = w.outer(house, 0);
    {
        NyPart& q = w.s.fine.at(f.at(8, 0, 0));
        Mesh &m = q.of(K::Metal), &st = q.of(K::Stone);
        for (float y : { 5.0f, 7.75f, 10.6f }) bar(st, f, 0, W, y, y + .32f, 0, .12f, kLimeDark, 0);
        bar(st, f, 3.7f, 6.7f, 3.2f, 3.5f, 0, 1.9f, kLimeDark * 1.1f, 0);
        for (int i = 0; i < 3; ++i) ball(q.glow, f.at(4.3f + .9f * (float)i, 3.19f, 1.0f), Vec3(.16f, .05f, .16f), kWarm, 3, 9);
        w.s.lamp(f.at(5.2f, 2.8f, 1.1f), 110, 11);
        bar(m, f, 11.0f, 26.6f, 3.6f, 4.75f, 0, .14f, kBlack * 1.6f, 0);
        named(q.glow, f, 18.8f, 3.86f, .62f, 14.4f, "CHANNEL SEVENTEEN", .15f, Vec3(.35f, .78f, 1.0f));
        w.h.lamp(f.at(18.8f, 3.3f, 1.6f), 70, 11, Vec3(.6f, .8f, 1));
        for (int i = 0; i < 4; ++i) {
            const float x = 11.9f + 3.9f * (float)i;
            crate(m, f, x - 1.0f, x + 1.0f, 1.0f, 2.35f, 0, .10f, kSteel * .6f, 0);
            monitorOn(w, shifted(f, 0, .10f), x, 1.08f, 1.86f, .07f, i == 1 ? 3 : i == 2 ? 5 : i == 0 ? 4 : 3);
        }
        // A mast on the roof, dishes about its foot.
        const Vec3 o = w.h.at(21.0f, 11.2f, 24.0f);
        NyPart& t = w.s.body;
        for (int k = 0; k < 9; ++k) {
            const float a = 1.2f * (1.0f - .1f * (float)k), b = 1.2f * (1.0f - .1f * (float)(k + 1)), y = 1.7f * (float)k;
            for (int i = 0; i < 3; ++i) {
                const float g = TWO_PI * (float)i / 3.0f, h = TWO_PI * (float)(i + 1) / 3.0f;
                const Vec3 p(std::sin(g), 0, std::cos(g)), r(std::sin(h), 0, std::cos(h));
                beam(t.of(K::Enamel), o + p * a + kUp * y, o + p * b + kUp * (y + 1.7f), .06f, k & 1 ? kWhitewash : kRed);
                beam(t.of(K::Enamel), o + p * a + kUp * y, o + r * b + kUp * (y + 1.7f), .03f, k & 1 ? kWhitewash : kRed);
            }
        }
        ball(t.glow, o + kUp * 15.6f, Vec3(.16f, .2f, .16f), Vec3(1, .08f, .04f), 5, 8);
        for (int i = 0; i < 2; ++i) {
            const Vec3 d = w.h.at(8.0f + 6.0f * (float)i, 12.7f, 20.0f + 3.0f * (float)i),
                       n = normalize(kUp * .8f - plan.in * .5f + plan.r * (i ? .4f : -.3f)), x = normalize(cross(kUp, n)), y = cross(n, x);
            rod(t.of(K::Brushed), d - kUp * 1.5f, d, .10f, .10f, kSteel, 7);
            for (int k = 0; k < 14; ++k) {
                const float g = TWO_PI * (float)k / 14.0f, h = TWO_PI * (float)(k + 1) / 14.0f;
                auto at = [&](float a, float r) { return d + (x * std::cos(a) + y * std::sin(a)) * r + n * (.28f * r * r); };
                facing(t.of(K::Enamel), n, at(g, .2f), at(h, .2f), at(h, 1.5f), at(g, 1.5f), kWhitewash);
                facing(t.of(K::Brushed), -n, at(g, .2f) - n * .02f, at(h, .2f) - n * .02f, at(h, 1.5f) - n * .02f, at(g, 1.5f) - n * .02f, kSteel);
            }
            beam(t.of(K::Metal), d, d + n * 1.0f, .03f, kSlate);
        }
    }

    // ---- reception
    {
        const Face d = w.stand(3.4f, kFoot, 6.8f, kToFront);
        buffet(w, d, -1.8f, 1.8f, 1.1f, .7f, K::Wood, kWalnut * 1.4f, kWhitewash, 4);
        monitorOn(w, turnedBack(shifted(d, 0, -.35f, 1.1f)), .5f, .08f, .46f, 0, 0);
        const Face b = w.wallOf(lobby, 2);
        named(w.h.form(3, 9).of(K::Metal), b, w.x(lobby, 2, 3.6f), 2.35f, .8f, 2.0f, "17", .03f, Vec3(.20f, .50f, .80f));
        signOver(w, b, w.x(lobby, 2, 3.6f), 1.85f, .16f, "THE EYE OF THE CITY", kSlate, kPaper);
        serve(w, d, .6f, .85f, NyUse::Work, kPhoto, "Pictures for the evening news");
        const Face s = w.wallOf(lobby, 3);
        for (int i = 0; i < 3; ++i) monitorOn(w, s, w.x(lobby, 3, 2.6f + 1.6f * (float)i), 1.6f, 1.3f, .08f, i + 3);
        sofa(w, w.stand(1.1f, kFoot, 4.2f, kToRight), 2.6f, Vec3(.60f, .22f, .06f));
        sit(w, w.stand(1.1f, kFoot, 4.2f, kToRight), 0, .66f, "Waiting to be on television");
        palm(w.h, 9.4f, kFoot, 1.9f, 1.8f, kWhitewash);
        for (int i = 0; i < 3; ++i)
            painting(w.h, w.wallOf(lobby, 1), w.x(lobby, 1, 2.6f + 1.4f * (float)i), 1.5f, 1.05f, 1.3f, Picture::Portrait, kBlack);
        signOver(w, b, w.x(lobby, 2, 8.4f), 2.85f, .2f, "ON AIR", kBlack, Vec3(1, .12f, .06f), true);
        for (float v : { 3.0f, 5.5f, 8.2f })
            for (float u : { 2.8f, 7.2f }) downlight(w, u, 4.4f, v, u < 5 && v > 3.5f && v < 6 ? 0.0f : (u > 5) == (v > 5) ? 80.0f : 0.0f);
    }
    // ---- make-up
    {
        const Face b = w.wallOf(paint, 1);
        for (int i = 0; i < 4; ++i) {
            const float x = w.x(paint, 1, 2.6f + 1.9f * (float)i);
            NyPart& q = w.h.things.at(b.at(x, 0, .3f));
            crate(q.of(K::SignBoard), b, x - .9f, x + .9f, .80f, .84f, .02f, .5f, kWhitewash, 0);
            crate(q.of(K::SignBoard), b, x - .62f, x + .62f, 1.05f, 2.05f, 0, .05f, kWhitewash, 0);
            panel(q.of(K::Metal), b, x - .48f, x + .48f, 1.17f, 1.93f, .056f, Vec3(.32f, .37f, .40f));
            for (int k = 0; k < 5; ++k)
                for (float e : { -.55f, .55f }) ball(q.glow, b.at(x + e, 1.16f + .19f * (float)k, .07f), Vec3(.034f, .034f, .034f), kDay, 4, 7);
            for (int k = 0; k < 7; ++k)
                lathe(q.of(K::Plaster), b.at(x - .55f + .18f * (float)k, .84f, .2f + .1f * (float)(k & 1)),
                        { { .03f, 0 }, { .03f, .05f + .02f * (float)(k % 3) }, { 0, .09f + .02f * (float)(k % 3) } },
                        k % 3 ? Vec3(.62f, .40f, .32f) : kRed, 7);
            const Face c = turnedBack(shifted(b, x, 1.15f));
            chair(q, c, Seat::Stool, kLeather);
            crate(q.of(K::Hide), c, -.2f, .2f, .74f, 1.15f, -.24f, -.18f, kLeather, 0);
            if (i == 1) sit(w, c, 0, 0, "Powder before the lights");
        }
        solidOn(w.s, b, w.x(paint, 1, 9.2f), w.x(paint, 1, 1.7f), 0, .84f, 0, .5f);
        rail(w, w.stand(11.6f, kFoot, 8.4f, kToRight), -1.2f, 1.2f, 9, 71);
        stock(w.h, shifted(w.wallOf(paint, 3), 0, .035f), w.x(paint, 3, 1.6f), w.x(paint, 3, 5.4f), .6f, 3, .5f, .36f, Goods::Hats, kWhitewash);
        tubes(w, 13.0f, 3.2f, 3.6f, 1.4f, false, 90);
        tubes(w, 13.0f, 3.2f, 7.8f, 1.4f, false, 90);
    }
    // ---- control: two banks of screens under the glass, the desk before them
    {
        const Face b = w.wallOf(control, 2);
        const float x = w.x(control, 2, 22.9f);
        for (int i = 0; i < 6; ++i) monitorOn(w, b, x - 2.9f + 1.16f * (float)i, 2.62f, .78f, .3f, i % 6);
        const Face k = w.stand(22.9f, kFoot, 8.5f, kToFront);
        NyPart& q = w.thing(k);
        Mesh& m = q.of(K::Metal);
        crate(m, k, -3.6f, 3.6f, 0, .74f, -.70f, -.10f, kSlate * 1.4f);
        block(m, k.at(0, .80f, -.33f), k.r * 3.6f, kUp * .02f + k.n * .003f, k.n * .42f - kUp * .06f, kSlate);
        solidOn(w.s, k, -3.6f, 3.6f, 0, .86f, -.72f, .08f, Surface::Metal);
        const Vec3 up = normalize(kUp * .99f + k.n * .14f), dn = normalize(k.n * .42f - kUp * .06f);
        nyshop::Dice g(9);
        for (int i = 0; i < 44; ++i)
            for (int r = 0; r < 5; ++r) {
                const Vec3 c = k.at(-3.45f + .16f * (float)i, .823f, -.33f) + dn * (-.32f + .14f * (float)r) + up * .008f;
                if (r == 4)
                    block(m, c, k.r * .012f, up * .012f, dn * .05f, kBlack * 1.4f);
                else if (g.chance(.75f))
                    block(g.chance(.4f) ? q.glow : m, c, k.r * .045f, up * .008f, dn * .04f,
                            g.chance(.3f)   ? Vec3(.9f, .12f, .05f)
                            : g.chance(.5f) ? Vec3(.15f, .8f, .3f)
                                            : Vec3(.8f, .7f, .3f));
            }
        for (int i = 0; i < 4; ++i) {
            const Face c = w.stand(20.2f + 1.8f * (float)i, kFoot, 7.5f, kToBack);
            deskChair(w, c, kSlate * 1.6f);
            microphone(w, shifted(k, 2.7f - 1.8f * (float)i, -.55f, .8f), .28f);
        }
        sit(w, w.stand(22.0f, kFoot, 7.5f, kToBack), 0, 0, "The director's chair");
        look(w, turnedBack(w.stand(24.7f, kFoot, 7.5f, kToBack)), 0, 0, "Six pictures, one goes out");
        const Face s = w.wallOf(control, 1);
        Mesh& r = w.h.things.at(s.at(4, 0, .3f)).of(K::Metal);
        NyPart& rq = w.h.things.at(s.at(4, 0, .3f));
        for (int i = 0; i < 5; ++i) {
            const float a = w.x(control, 1, 6.2f) + .82f * (float)i;
            crate(r, s, a, a + .78f, 0, 2.2f, .02f, .62f, kSlate * 1.3f);
            for (int j = 0; j < 7; ++j) {
                bar(r, s, a + .04f, a + .74f, .12f + .29f * (float)j, .37f + .29f * (float)j, .62f, .635f, kSteel * .6f, 0);
                if (j == 5) {
                    for (float e : { .22f, .56f }) {
                        rod(r, s.at(a + e, 1.70f, .635f), s.at(a + e, 1.70f, .66f), .11f, .11f, kBlack, 12);
                        rod(r, s.at(a + e, 1.70f, .66f), s.at(a + e, 1.70f, .665f), .04f, .04f, kChrome, 8);
                    }
                } else
                    for (int n = 0; n < 6; ++n)
                        panel(rq.glow, s, a + .1f + .10f * (float)n, a + .13f + .10f * (float)n, .22f + .29f * (float)j, .25f + .29f * (float)j, .64f,
                                (n + j + i) % 3 ? Vec3(.1f, .7f, .2f) : Vec3(.9f, .3f, .05f));
            }
        }
        solidOn(w.s, s, w.x(control, 1, 6.2f), w.x(control, 1, 2.1f), 0, 2.2f, 0, .62f, Surface::Metal);
        downlight(w, 20, 3.4f, 5.2f, 30);
        downlight(w, 24.4f, 3.4f, 5.2f, 30);
    }

    // ---- the floor
    { // the sofa set: a skyline that is a photograph, a desk, two chairs, a plant that is real
        w.s.solid(1.4f, 12.4f, kFoot, kFoot + .18f, 28.6f, 36.4f);
        NyPart& q = w.h.form(7, 32);
        Mesh &p = q.of(K::Plaster), &o = q.of(K::Wood);
        w.s.box(o, 1.4f, 12.4f, kFoot, kFoot + .18f, 28.6f, 36.4f, kWalnut * 1.5f);
        const float y = kFoot + .18f;
        const Face b = w.stand(6.9f, y, 35.9f, kToFront);
        crate(p, b, -5.2f, 5.2f, 0, 4.2f, -.1f, 0, Vec3(.10f, .15f, .30f));
        solidOn(w.s, b, -5.2f, 5.2f, 0, 4.2f, -.1f, .0f);
        panel(q.glow, b, -3.4f, 3.4f, .9f, 3.5f, .02f, Vec3(.07f, .10f, .26f));
        nyshop::Dice g(23);
        float x = -3.4f;
        int k = 0;
        while (x < 3.3f) {
            const float wd = std::min(g.in(.3f, .75f), 3.4f - x), h = g.in(.6f, 2.1f), d = .03f + .010f * (float)(k++ % 3);
            panel(p, b, x, x + wd, .9f, .9f + h, d, Vec3(.02f, .025f, .05f));
            for (int c = 0; c < (int)(wd / .12f); ++c)
                for (int r = 0; r < (int)(h / .17f); ++r)
                    if (g.chance(.4f))
                        panel(q.glow, b, x + .03f + .12f * (float)c, x + .085f + .12f * (float)c, .95f + .17f * (float)r, 1.04f + .17f * (float)r,
                                d + .005f, Vec3(.95f, .72f, .32f) * g.in(.5f, 1));
            x += wd;
        }
        for (float e : { -3.5f, 0.0f, 3.5f }) bar(p, b, e - .09f, e + .09f, .8f, 3.6f, 0, .12f, kWhitewash, 0);
        for (float yy : { .8f, 3.5f }) bar(p, b, -3.6f, 3.6f, yy, yy + .12f, 0, .14f, kWhitewash, 0);
        for (float e : { -1.0f, 1.0f })
            curtain(p, b, e < 0 ? -5.1f : 3.7f, e < 0 ? -3.7f : 5.1f, .02f, 4.1f, .14f, .08f, .3f, Vec3(.46f, .16f, .05f));
        desk(w, w.stand(9.4f, y, 31.8f, kToFront), 1.9f, Desk::Boss, false);
        deskChair(w, w.stand(9.4f, y, 33.3f, kToFront), kLeather);
        microphone(w, w.stand(8.9f, y + .76f, 32.1f, kToFront), .22f);
        sofa(w, w.stand(4.7f, y, 32.4f, kToFront + .25f), 2.4f, kCoral);
        {
            const Face c = w.stand(7.1f, y, 32.2f, kToFront);
            chair(w.thing(c), c, Seat::Club, kCoral);
        }
        sit(w, w.stand(7.1f, y, 32.2f, kToFront), 0, .0f, "The guest's chair");
        palm(w.h, 2.3f, y, 34.4f, 1.9f, kWhitewash);
        {
            const Face c = w.stand(5.6f, y, 30.9f, kToFront);
            roundTable(w.thing(c), c.o, .38f, kWalnut, false);
        }
        rug(w, 2.6f, 8.0f, 29.6f, 33.6f, y, Vec3(.10f, .15f, .30f), kPaper * .8f);
        look(w, w.stand(6.9f, kFoot, 28.6f, kToFront), 0, .6f, "The sofa everybody has sat on");
        named(w.h.form(7, 32).of(K::GoldLeaf), b, 0, 3.72f, .30f, 5, "LATE WITH LARRY", .03f, kGold);
    }
    { // the news: a curved desk, a wall of screens
        const Face b = w.stand(20.6f, kFoot, 35.6f, kToFront);
        NyPart& q = w.h.form(20, 34);
        Mesh& p = q.of(K::Plaster);
        crate(p, b, -5.4f, 5.4f, 0, 4.0f, -.1f, 0, Vec3(.06f, .12f, .26f));
        solidOn(w.s, b, -5.4f, 5.4f, 0, 4.0f, -.1f, 0);
        for (int i = 0; i < 3; ++i) monitorOn(w, b, -3.3f + 3.3f * (float)i, 1.5f, 2.3f, .1f, i == 1 ? 4 : i == 0 ? 1 : 5);
        for (int i = 0; i < 9; ++i) panel(q.glow, b, -5.3f + 1.32f * (float)i, -5.24f + 1.32f * (float)i, .2f, 3.12f, .012f, Vec3(.20f, .50f, .95f));
        named(q.glow, b, 0, 3.28f, .46f, 8, "THE EVENING SEVENTEEN", .03f, Vec3(.85f, .9f, 1));
        for (int i = 0; i < 7; ++i) {
            const float a = -.75f + .25f * (float)i, c = -.75f + .25f * (float)(i + 1);
            if (i == 6) break;
            const Vec3 o = w.h.at(20.6f, kFoot, 35.0f);
            auto at = [&](float t, float r, float y) { return o + plan.r * (r * std::sin(t)) - plan.in * (r * std::cos(t)) + kUp * y; };
            facing(q.of(K::Wood), at(.5f * (a + c), 1, 0) - at(.5f * (a + c), 0, 0), at(a, 3.0f, .02f), at(c, 3.0f, .02f), at(c, 3.2f, .80f),
                    at(a, 3.2f, .80f), Vec3(.10f, .20f, .42f));
            facing(q.of(K::SignBoard), kUp, at(a, 2.4f, .84f), at(c, 2.4f, .84f), at(c, 3.25f, .84f), at(a, 3.25f, .84f), kWhitewash);
            facing(q.of(K::Wood), at(.5f * (a + c), 1, 0) - at(.5f * (a + c), 0, 0), at(a, 3.25f, .78f), at(c, 3.25f, .78f), at(c, 3.25f, .84f),
                    at(a, 3.25f, .84f), kWhitewash);
            facing(q.of(K::Wood), at(.5f * (a + c), 0, 0) - at(.5f * (a + c), 1, 0), at(a, 2.45f, .02f), at(c, 2.45f, .02f), at(c, 2.45f, .84f),
                    at(a, 2.45f, .84f), Vec3(.05f, .10f, .20f));
        }
        w.s.solid(18.5f, 22.7f, kFoot, 1.0f, 31.8f, 32.55f);
        for (float u : { 19.8f, 21.4f }) {
            deskChair(w, w.stand(u, kFoot, 33.5f, kToFront), kNavy * 2);
            const Face k = w.stand(u, kFoot + .84f, 32.3f, kToBack);
            papers(w.thing(k).of(K::Plaster), k, 0, .0f, 0, 3, (uint32_t)(u * 10));
            microphone(w, shifted(k, .3f), .2f);
        }
        sit(w, w.stand(19.8f, kFoot, 33.5f, kToFront), 0, 0, "The newsreader's chair");
    }
    { // Aunt somebody's kitchen, three walls of it
        const Face b = w.stand(26.6f, kFoot, 20.4f, kToLeft);
        NyPart& q = w.h.form(26, 20);
        Mesh& p = q.of(K::Plaster);
        crate(p, b, -3.2f, 3.2f, 0, 3.0f, -.1f, 0, Vec3(.62f, .55f, .30f));
        solidOn(w.s, b, -3.2f, 3.2f, 0, 3.0f, -.1f, 0);
        buffet(w, shifted(b, 0, .64f), -3.0f, 3.0f, .92f, .62f, K::Wood, kMint * 1.2f, kOak * 1.6f, 6);
        panel(q.glow, b, -.8f, .8f, 1.3f, 2.4f, .02f, Vec3(.45f, .65f, .80f));
        panel(p, b, -.8f, .8f, 1.3f, 1.62f, .03f, Vec3(.20f, .38f, .12f));
        for (float x : { -.85f, 0.0f, .85f }) bar(p, b, x - .04f, x + .04f, 1.25f, 2.45f, 0, .08f, kWhitewash, 0);
        for (float yy : { 1.22f, 2.40f }) bar(p, b, -.9f, .9f, yy, yy + .08f, 0, .10f, kWhitewash, 0);
        stock(w.h, shifted(b, 0, .02f), 1.2f, 3.0f, 1.45f, 2, .42f, .26f, Goods::Tins, kOak * 1.4f);
        stock(w.h, shifted(b, 0, .02f), -3.0f, -1.2f, 1.45f, 2, .42f, .26f, Goods::Tins, kOak * 1.4f);
        buffet(w, w.stand(24.0f, kFoot, 20.4f, kToLeft), -1.2f, 1.2f, .92f, .8f, K::Wood, kMint * 1.2f, kOak * 1.6f, 3);
        NyPart& t = w.h.thing(24.4f, 20.4f);
        for (int i = 0; i < 4; ++i)
            lathe(t.of(K::Plaster), w.h.at(24.4f, kFoot + .92f, 19.6f + .5f * (float)i), { { .06f, 0 }, { .15f, .09f }, { .14f, .09f }, { 0, .03f } },
                    i & 1 ? kRed : kPaper, 11);
        look(w, w.stand(24.0f, kFoot, 20.4f, kToLeft), 0, .7f, "A cake that has been there since Tuesday");
    }
    for (int i = 0; i < 4; ++i) { // the audience, on steps, backs to the reception
        const float v0 = 11.2f + 1.0f * (float)i, top = kFoot + .19f * (float)(4 - i);
        if (top > kFoot + .01f) {
            w.s.solid(1.0f, 7.0f, kFoot, top, v0, v0 + 1.0f);
            w.s.box(w.h.form(4, 13).of(K::Wood), 1.0f, 7.0f, kFoot, top, v0, v0 + 1.0f, kSlate * 1.6f);
            const Face r = w.stand(1.4f, top, v0 + .42f, kToBack);
            tipSeats(w, r, -4.4f, 0, Vec3(.10f, .20f, .42f), kSlate, i & 1);
            if (i == 3) sit(w, r, -2.2f, .33f, "Front row of the audience");
        }
    }
    {
        const Face s = w.stand(8.4f, kFoot, 14.0f, kToLeft);
        NyPart& q = w.thing(s);
        crate(q.of(K::Enamel), s, -.5f, .5f, 2.2f, 2.6f, -.06f, .06f, kBlack, 0);
        for (float x : { -.45f, .45f }) rod(q.of(K::Brushed), s.at(x, 0, 0), s.at(x, 2.2f, 0), .02f, .02f, kSteel, 6);
        written(q.glow, s, 0, 2.28f, .18f, .85f, "APPLAUSE", .065f, Vec3(1, .75f, .25f));
    }
    studioCamera(w, w.stand(5.2f, kFoot, 24.6f, kToBack), false);
    studioCamera(w, w.stand(10.2f, kFoot, 25.2f, kToBack - .25f), true);
    studioCamera(w, w.stand(20.6f, kFoot, 27.0f, kToBack), true);
    studioCamera(w, w.stand(19.6f, kFoot, 20.4f, kToRight), false);
    { // a boom, its microphone just out of the picture
        const Vec3 o = w.h.at(13.8f, kFoot, 28.0f);
        Mesh& m = w.h.things.at(o).of(K::Metal);
        for (int i = 0; i < 3; ++i) {
            const float a = TWO_PI * (float)i / 3.0f;
            beam(m, o + kUp * .5f, o + Vec3(std::sin(a), 0, std::cos(a)) * .7f + kUp * .06f, .03f, kSlate);
        }
        rod(m, o + kUp * .4f, o + kUp * 2.3f, .04f, .03f, kSteel, 7);
        const Vec3 e = w.h.at(8.4f, 3.1f, 31.2f);
        rod(m, o + kUp * 2.3f - (e - o - kUp * 2.3f) * .22f, e, .03f, .018f, kSteel, 7);
        blob(m, e - kUp * .1f, plan.r * .05f, kUp * .05f, plan.in * .16f, kSlate * 1.4f, 4, 8);
        w.s.solid(13.6f, 14.0f, kFoot, 2.2f, 27.8f, 28.2f, Surface::Metal);
    }
    for (float v : { 13.4f, 18.0f, 22.6f, 27.2f, 31.8f }) {
        Mesh& m = w.h.form(C, v).of(K::Metal);
        rod(m, w.h.at(.6f, 7.9f, v), w.h.at(W - .6f, 7.9f, v), .035f, .035f, kSteel * .7f, 6);
        for (float u : { 5.0f, 13.8f, 22.6f }) beam(m, w.h.at(u, 7.9f, v), w.h.at(u, 9.4f, v), .015f, kSteel * .7f);
    }
    for (float u : { 5.0f, 13.8f, 22.6f })
        rod(w.h.form(u, 22).of(K::Brushed), w.h.at(u, 7.98f, 13.0f), w.h.at(u, 7.98f, 32.2f), .03f, .03f, kSteel * .7f, 6);
    {
        static const float aim[14][4] = { { 3.0f, 27.2f, 4.6f, 32 }, { 5.6f, 27.2f, 5.6f, 32 }, { 8.2f, 27.2f, 7.2f, 32 }, { 11.0f, 27.2f, 9.4f, 33 },
            { 7.0f, 22.6f, 7, 30 }, { 10.4f, 22.6f, 9, 31 }, { 17.4f, 27.2f, 19.8f, 33 }, { 20.6f, 27.2f, 20.6f, 33 }, { 23.8f, 27.2f, 21.4f, 33 },
            { 19.0f, 22.6f, 25, 20.4f }, { 20.4f, 18.0f, 25, 20.4f }, { 21.6f, 22.6f, 25.4f, 21 }, { 3.6f, 18.0f, 4, 13 }, { 6.4f, 18.0f, 5, 13 } };
        for (auto& a : aim)
            spotlight(w, w.h.at(a[0], 7.62f, a[1]), w.h.at(a[2], 1.2f, a[3]), a[0] > 16 && a[0] < 24 && a[1] > 27 ? kDay : kWarm, 1.4f);
    }
    for (auto& p : { Vec3(7.0f, 5.6f, 29.8f), Vec3(20.6f, 5.6f, 30.4f), Vec3(23.0f, 5.6f, 20.4f) })
        w.h.lamp(w.h.at(p.x, p.y, p.z), 230, 13, p.x < 10 ? kWarm : kDay);
    w.h.lamp(w.h.at(8.0f, 6.4f, 17.0f), 90, 15);
    w.h.lamp(w.h.at(15.0f, 6.4f, 22.6f), 80, 15, kCool);
    for (int i = 0; i < 6; ++i) {
        Mesh& m = w.h.form(12, 22).of(K::Plaster);
        Vec3 a = w.h.at(12.6f + .5f * (float)i, kFoot + .015f, 11.0f);
        for (int k = 1; k <= 7; ++k) {
            const Vec3 b = w.h.at(12.6f + .5f * (float)i + 1.1f * std::sin(.9f * (float)k + (float)i) - .15f * (float)(k * (5 - i)),
                    kFoot + .015f + .001f * (float)i, 11.0f + 2.1f * (float)k);
            beam(m, a, b, .014f, kBlack);
            a = b;
        }
    }
    // The cloth round the walls, and flats of last season leaning on it.
    for (int side : { 1, 3 }) {
        const Face b = w.wallOf(floor_, side);
        const float a = w.x(floor_, side, side == 1 ? 25.4f : 17.2f), c = w.x(floor_, side, 36.2f);
        Mesh& m = w.h.form(side == 1 ? 26.0f : 1.6f, 27).of(K::Plaster);
        curtain(m, b, std::min(a, c), std::max(a, c), .06f, 6.6f, .14f, .07f, .7f, Vec3(.09f, .13f, .20f));
        rod(w.h.form(side == 1 ? 26.0f : 1.6f, 27).of(K::Brushed), b.at(a, 6.66f, .14f), b.at(c, 6.66f, .14f), .03f, .03f, kSteel * .7f, 6);
    }
    {
        const Face b = w.wallOf(floor_, 1);
        static const Vec3 old[4] = { { .50f, .16f, .10f }, { .12f, .30f, .26f }, { .55f, .45f, .20f }, { .30f, .32f, .36f } };
        for (int i = 0; i < 4; ++i) {
            const float x = w.x(floor_, 1, 14.4f) - .35f * (float)i;
            Mesh& m = w.h.form(26, 14).of(K::Plaster);
            block(m, b.at(x, 1.42f, .52f - .09f * (float)i), b.r * 1.1f, kUp * 1.40f - b.n * .30f, normalize(b.n * 1.40f + kUp * .30f) * .02f,
                    old[i]);
        }
        solidOn(w.s, b, w.x(floor_, 1, 14.4f) - 2.2f, w.x(floor_, 1, 14.4f) + 1.15f, 0, 2.6f, 0, .85f);
    }
    signOver(w, w.wallOf(floor_, 0), w.x(floor_, 0, 8.4f), 2.9f, .24f, "ON AIR", kBlack, Vec3(1, .12f, .06f), true);
    w.label("Channel Seventeen", C, 14);
}

}} // namespace pm::nyciv
