// NyCivicHotel.cpp - a hotel eleven paces wide and seven floors high, with a ballroom
// on the ground behind it that nobody would look for.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
const Vec3 kGreen(.06f, .17f, .13f), kChampagne(.62f, .54f, .38f), kRose(.44f, .13f, .14f);

// A room to sleep in: b is its box, the bed's head on wall 1.
void guestRoom(Works& w, int room, float bedV, const Vec3& cloth, uint32_t seed) {
    const Box3 b = w.at(room).b;
    const Face h = w.wallOf(room, 1);
    const float x = w.x(room, 1, bedV);
    bed(w, shifted(h, x), Bed::Hotel, cloth);
    for (float e : { -1.25f, 1.25f }) { // night tables, a lamp on each
        const Face n = shifted(h, x + e);
        NyPart& q = w.thing(n);
        crate(q.of(K::Varnished), n, -.24f, .24f, 0, .55f, .02f, .44f, kWalnut * 1.4f);
        bar(q.of(K::Bronze), n, -.05f, .05f, .38f, .40f, .44f, .46f, kBrass, 0);
        solidOn(w.s, n, -.24f, .24f, 0, .55f, 0, .44f);
        lathe(q.of(K::Plaster), n.at(0, .55f, .22f), { { .07f, 0 }, { .09f, .10f }, { .03f, .22f }, { .02f, .30f } }, cloth * 1.4f, 9);
        lathe(q.glow, n.at(0, .55f, .22f), { { .16f, .28f }, { .10f, .50f } }, Vec3(.95f, .74f, .46f), 12);
    }
    painting(w.h, h, x, 1.42f, 1.3f, .72f, seed & 1 ? Picture::Harbour : Picture::Discs, kBrass);
    rug(w, b.u0 + 1.3f, b.u1 - .8f, bedV - 1.5f, bedV + 1.5f, b.y0, cloth * .7f, kChampagne * .7f);
    globe(w, .5f * (b.u0 + b.u1) - .5f, b.y1, bedV, .17f, 95, .4f);
}
void bathroom(Works& w, int room) {
    const Box3 b = w.at(room).b;
    bathtub(w, w.wallOf(room, 1), w.x(room, 1, b.v1 - .1f), w.x(room, 1, b.v1 - 1.8f));
    shower(w, w.wallOf(room, 1), w.x(room, 1, b.v1 - .35f));
    basin(w, w.wallOf(room, 3), w.x(room, 3, b.v1 - .7f), true);
    toilet(w, w.wallOf(room, 3), w.x(room, 3, b.v1 - 1.6f));
    downlight(w, .5f * (b.u0 + b.u1), b.y1, .5f * (b.v0 + b.v1), 60, kDay);
}
}

void hotel(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 401);
    const float W = plan.w, R = W - .4f, F = 12.4f;
    const int tower = w.volume({ 0, W, 0, 26.6f, .9f, 28.4f }, K::Brick, kBrickBuff * .95f, 1.0f),
              rear = w.volume({ -9, 21, 0, 8.4f, 28.4f, 52.0f }, K::Brick, kBrickDark, .8f);
    (void)rear;
    w.base(tower, K::Stone, kGreen * 1.1f, 4.9f);
    Finish lob = finish(kChampagne * 1.05f, 1.3f, kGreen, Ground::Checks, Vec3(.60f, .56f, .47f), kGreen);
    lob.dress.dadoSkin = K::Stone;
    lob.dress.trim = kGold;
    lob.dress.crown = .4f;
    lob.grain = .7f;
    Finish hall = finish(kRose * 1.2f, 1.0f, kWalnut * 1.3f, Ground::Figured, kGreen, Vec3());
    hall.dress.trim = kChampagne;
    Finish room = finish(Vec3(.52f, .50f, .40f), .0f, kWalnut, Ground::Boards, kOak * 1.3f, kOak * 1.05f);
    Finish wet = finish(kTileWhite, 1.4f, kGreen * 1.6f, Ground::Checks, kTileWhite, kBlack * 2);
    wet.dress.dadoSkin = K::Stone;
    wet.grain = .3f;
    Finish ball_ = finish(kCream, 1.1f, kChampagne, Ground::Tiles, Vec3(.40f, .24f, .11f), Vec3());
    ball_.dress.trim = kGold;
    ball_.dress.crown = .6f;
    ball_.dress.crownOut = .45f;
    ball_.grain = .9f;
    const int lobby = w.space({ 2.9f, R, kFoot, 4.7f, 1.3f, 16.5f }, lob, "Hotel lobby", .28f, .55f);
    const int pass = w.space({ 3.4f, 8.8f, kFoot, 3.8f, 16.9f, 28.0f }, hall, "Hotel passage", .2f, .7f);
    const int dance = w.space({ -8.6f, 20.6f, kFoot, 7.6f, 28.8f, 51.6f }, ball_, "Ballroom", .28f, .5f);
    const int corr = w.space({ 2.9f, 4.7f, F, F + 2.7f, 6.0f, 27.9f }, hall, "Fourth floor", .18f, .8f);
    const int one = w.space({ 5.05f, R, F, F + 2.8f, 1.3f, 8.8f }, room, "Room 401", .2f, .85f),
              bathA = w.space({ 5.05f, 8.2f, F, F + 2.5f, 9.15f, 12.3f }, wet, "Bathroom of 401", .24f, .7f);
    const int two = w.space({ 5.05f, R, F, F + 2.8f, 19.0f, 27.9f }, room, "Room 407", .2f, .85f),
              bathB = w.space({ 5.05f, 8.2f, F, F + 2.5f, 15.4f, 18.65f }, wet, "Bathroom of 407", .24f, .7f);
    w.door(lobby, 0, 7.5f, 9.5f, 2.8f, kBrass, .14f);
    w.door(lobby, 0, kRevolving.x - 1.0f, kRevolving.x + 1.0f, 2.6f, kBrass, .10f);
    w.door(lobby, 2, 5.0f, 7.2f, 2.9f, kGold, .16f);
    w.door(pass, 2, 4.8f, 7.4f, 3.1f, kGold, .18f);
    w.leafed(one, 3, 6.5f, 7.5f, kWalnut * 1.6f);
    w.leafed(two, 3, 20.0f, 21.0f, kWalnut * 1.6f, true);
    w.door(one, 2, 5.4f, 6.4f, 2.1f, kWhitewash, .08f);
    w.door(two, 0, 5.4f, 6.4f, 2.1f, kWhitewash, .08f);
    const Box3 a = w.liftBank(lobby, 3, 7.0f, 2.1f, 2, 0, LiftArt::Bronze), b = w.liftBank(corr, 3, 2.3f, 2.1f, 2, 0, LiftArt::Bronze);
    w.window(tower, 0, 10.0f, 11.6f, 1.2f, 3.6f, 2, 3, kBrass, kLime);
    w.window(tower, 0, 1.0f, 2.6f, 1.2f, 3.6f, 2, 3, kBrass, kLime);
    for (int i = 0; i < 6; ++i) {
        const float y = 5.3f + 3.55f * (float)i;
        w.windows(tower, 0, .5f, W - .5f, 4, 1.35f, y + .75f, y + 2.45f, 2, 2, kWhitewash, kLime);
        if (y > 9) w.windows(tower, 2, .5f, W - .5f, 4, 1.25f, y + .75f, y + 2.35f, 2, 2, kWhitewash, kLimeDark);
    }
    w.raise();

    // ---- the front
    const Face f = w.outer(tower, 0);
    {
        NyPart& q = w.s.fine.at(f.at(6, 0, 0));
        Mesh &st = q.of(K::Stone), &m = q.of(K::Metal);
        course(w, f, 0, W, 4.9f, .4f, .35f, kLime);
        course(w, f, 0, W, 11.9f, .24f, .2f, kLime);
        course(w, f, 0, W, 22.6f, .24f, .2f, kLime);
        course(w, f, 0, W, 25.7f, .8f, .8f, kLime);
        dentils(st, f, .1f, W - .1f, 25.4f, .24f, .24f, .24f, 0, .3f, kLime);
        quoins(w, f, 0, 5.4f, 25.2f, .8f, kLime, false);
        quoins(w, f, W, 5.4f, 25.2f, .8f, kLime, true);
        // A canopy to the kerb's side of the walk, on two brass posts; a carpet under it.
        bar(q.of(K::Moulded), f, 7.0f, 10.0f, 3.10f, 3.26f, 0, 2.6f, kGreen * 1.3f, 0);
        bar(q.of(K::Moulded), f, 7.0f, 10.0f, 2.80f, 3.10f, 2.57f, 2.6f, kGreen * 1.3f, 0);
        written(q.of(K::Plaster), f, 8.5f, 2.87f, .17f, 2.7f, "HOTEL GRAYLING", 2.605f, kGold);
        for (float x : { 7.1f, 9.9f }) {
            rod(m, f.at(x, 0, 2.5f), f.at(x, 3.1f, 2.5f), .03f, .03f, kBrass, 8);
            w.s.out.solid(f.at(x, 1.5f, 2.5f), Vec3(.05f, 1.5f, .05f), Surface::Metal);
        }
        flat(w.h, q.of(K::Plaster), 7.5f, 9.5f, -1.6f, .88f, .015f, true, kRose);
        w.s.lamp(f.at(8.5f, 2.6f, 1.2f), 120, 11);
        w.s.lamp(f.at(4.7f, 3.4f, 1.3f), 60, 9);
        named(q.glow, f, 4.0f, 4.18f, .42f, 5.4f, "GRAYLING", .05f, Vec3(.98f, .80f, .42f));
        // The sign down the corner of the house.
        crate(m, f, W - .75f, W - .5f, 9.4f, 21.6f, .02f, 1.35f, kBlack * 1.6f, 0);
        const Face l{ f.at(W - .75f, 0, 0), f.n, -f.r, 1.35f }, r{ f.at(W - .5f, 0, 1.35f), -f.n, f.r, 1.35f };
        const char* n = "HOTEL";
        for (const Face& e : { l, r })
            for (int i = 0; i < 5; ++i)
                written(q.glow, e, .67f, 19.6f - 2.35f * (float)i, 1.55f, 1.1f, std::string(1, n[i]), .02f, Vec3(1.0f, .22f, .12f));
        w.h.lamp(f.at(W - .6f, 15, 2.2f), 80, 14, Vec3(1.0f, .5f, .4f));
        // Iron stairs down the back, where the fire marshal asked for them.
        const Face k = w.outer(tower, 2);
        NyPart& t = w.s.fine.at(k.at(6, 0, 1));
        Mesh& i_ = t.of(K::Metal);
        for (int i = 0; i < 4; ++i) {
            const float y = 12.4f + 3.55f * (float)i;
            crate(i_, k, 7.0f, 11.4f, y - .06f, y, 0, 1.1f, kIron, 0);
            for (int j = 0; j <= 11; ++j) beam(i_, k.at(7.0f + .4f * (float)j, y, 1.08f), k.at(7.0f + .4f * (float)j, y + 1, 1.08f), .010f, kIron);
            beam(i_, k.at(7.0f, y + 1, 1.08f), k.at(11.4f, y + 1, 1.08f), .02f, kIron);
            if (i) {
                beam(i_, k.at(7.6f, y - 3.55f, .4f), k.at(10.6f, y, .4f), .03f, kIron);
                beam(i_, k.at(7.6f, y - 3.55f, .85f), k.at(10.6f, y, .85f), .03f, kIron);
                for (int s = 1; s < 14; ++s) {
                    const Vec3 c = k.at(7.6f + 3.0f * (float)s / 14.0f, y - 3.55f + 3.55f * (float)s / 14.0f, .62f);
                    block(i_, c, k.r * .10f, kUp * .012f, k.n * .22f, kIron);
                }
            }
        }
    }
    roofPlant(w.s, 1.5f, W - 1.5f, 8, 26, 26.6f, 2, true);
    for (float t : { -1.05f, 1.05f })
        for (int k = 0; k < 7; ++k) { // the drum of the revolving door: two shells of glass, a lid
            const float a0 = HALF_PI * (t < 0 ? -1.0f : 1.0f) - .62f + .177f * (float)k, a1 = a0 + .177f;
            auto at = [&](float a, float y) { return w.h.at(kRevolving.x + 1.05f * std::sin(a), y, kRevolving.z + 1.05f * std::cos(a)); };
            NyPart& q = w.h.thing(kRevolving.x, 1.5f);
            const Vec3 o = at(.5f * (a0 + a1), 0) - w.h.at(kRevolving.x, 0, kRevolving.z);
            for (float e : { 1.0f, -1.0f }) {
                facing(q.of(K::Metal), o * e, at(a0, kFoot) + o * (.01f * e), at(a1, kFoot) + o * (.01f * e), at(a1, kFoot + .3f) + o * (.01f * e),
                        at(a0, kFoot + .3f) + o * (.01f * e), kBrass);
                facing(q.of(K::Metal), o * e, at(a0, 2.3f) + o * (.01f * e), at(a1, 2.3f) + o * (.01f * e), at(a1, 2.6f) + o * (.01f * e),
                        at(a0, 2.6f) + o * (.01f * e), kBrass);
            }
            if (k == 0 || k == 6) beam(q.of(K::Bronze), at(k ? a1 : a0, kFoot), at(k ? a1 : a0, 2.6f), .03f, kBrass);
        }
    lathe(w.h.thing(kRevolving.x, 1.5f).of(K::Metal), w.h.at(kRevolving.x, 2.6f, kRevolving.z),
            { { 0, -.01f }, { 1.08f, -.01f }, { 1.08f, .12f }, { 0, .14f } }, kBrass * .8f, 20);
    w.s.solid(kRevolving.x - .98f, kRevolving.x + .98f, 0, 2.7f, .25f, 2.05f, Surface::Glass);

    // ---- the lobby: keys, sofas, a clock for every place one might rather be
    {
        const Face d = w.stand(10.2f, kFoot, 9.6f, kToLeft);
        buffet(w, d, -2.5f, 2.5f, 1.12f, .6f, K::Marble, kGreen * 1.2f, kMarble, 4);
        NyPart& q = w.thing(d);
        lathe(q.of(K::Bronze), d.at(.9f, 1.12f, -.2f), { { .07f, 0 }, { .06f, .03f }, { .02f, .055f }, { 0, .07f } }, kBrass * 1.2f, 10);
        crate(q.of(K::Hide), d, -.5f, .1f, 1.12f, 1.16f, -.45f, -.1f, kLeather, 0);
        crate(q.of(K::Paper), d, -.47f, .07f, 1.16f, 1.17f, -.42f, -.13f, kPaper, 0);
        deskLamp(q, d.at(-1.6f, 1.12f, -.25f), d.r, kGreen * 2);
        serve(w, d, .3f, .85f, NyUse::Work, kGuide, "Guests who want to see the town");
        const Face b1 = w.wallOf(lobby, 1);
        const float x = w.x(lobby, 1, 9.6f);
        NyPart& k = w.h.things.at(b1.at(x, 0, 0));
        bar(k.of(K::Varnished), b1, x - 1.9f, x + 1.9f, 1.05f, 2.45f, 0, .05f, kWalnut * 1.2f, 0);
        for (int i = 0; i <= 12; ++i)
            bar(k.of(K::Varnished), b1, x - 1.86f + .31f * (float)i - .012f, x - 1.86f + .31f * (float)i + .012f, 1.08f, 2.42f, .05f, .24f, kWalnut * 1.7f,
                    0);
        for (int i = 0; i <= 5; ++i)
            bar(k.of(K::Wood), b1, x - 1.86f, x + 1.86f, 1.08f + .265f * (float)i - .010f, 1.08f + .265f * (float)i + .010f, .05f, .235f,
                    kWalnut * 1.7f, kNoEnds);
        nyshop::Dice g(4);
        for (int i = 0; i < 12; ++i)
            for (int j = 0; j < 5; ++j) {
                const float cx = x - 1.705f + .31f * (float)i, y = 1.09f + .265f * (float)j;
                if (g.chance(.6f)) {
                    rod(k.of(K::Bronze), b1.at(cx, y + .20f, .06f), b1.at(cx, y + .20f, .13f), .008f, .008f, kBrass, 5);
                    bar(k.of(K::Bronze), b1, cx - .022f, cx + .022f, y + .08f, y + .20f, .10f, .115f, kBrass * 1.2f, 0);
                }
                if (g.chance(.3f)) bar(k.of(K::Paper), b1, cx - .10f, cx + .06f, y + .005f, y + .10f, .07f, .20f, kPaper, 0);
            }
        for (int i = 0; i < 4; ++i) {
            const float cx = x - 1.5f + 1.0f * (float)i;
            clockOn(w, b1, cx, 3.25f, .24f);
            static const char* const town[4] = { "HERE", "LONDON", "CAIRO", "TOKYO" };
            signOver(w, b1, cx, 2.66f, .11f, town[i], kGreen, kGold);
        }
    }
    {
        sofa(w, w.stand(7.4f, kFoot, 4.6f, kToBack), 2.1f, kRose * 1.2f);
        sit(w, w.stand(7.4f, kFoot, 4.6f, kToBack), 0, .66f, "Sofa of the Grayling");
        {
            const Face c = w.stand(5.2f, kFoot, 6.6f, kToRight);
            chair(w.thing(c), c, Seat::Club, kGreen * 1.8f);
        }
        {
            const Face c = w.stand(7.4f, kFoot, 6.5f, kToFront);
            roundTable(w.thing(c), c.o, .42f, kMarble, false);
            w.s.solid(7.2f, 7.6f, kFoot, .85f, 6.3f, 6.7f);
            lathe(w.thing(c).of(K::Bronze), c.at(0, .75f, 0), { { .08f, 0 }, { .11f, .14f }, { .05f, .24f }, { .08f, .30f } }, kBrass, 10);
            for (int i = 0; i < 9; ++i) {
                const float g = TWO_PI * (float)i / 9.0f;
                blob(w.thing(c).of(K::Plaster), c.at(.13f * std::sin(g) * (i % 3 ? 1.0f : .4f), 1.14f + .05f * (float)(i % 3), .13f * std::cos(g)),
                        Vec3(.055f, 0, 0), kUp * .05f, Vec3(0, 0, .055f), i & 1 ? kRose * 1.4f : kLinen, 4, 7);
            }
        }
        rug(w, 4.8f, 9.6f, 3.6f, 7.8f, kFoot, kRose * .7f, kGold * .6f);
        palm(w.h, 11.1f, kFoot, 2.0f, 2.2f, kBrass);
        palm(w.h, 11.1f, kFoot, 15.8f, 2.2f, kBrass);
        // Somebody's luggage, on the brass cart it is always on.
        const Face c = w.stand(4.0f, kFoot, 14.6f, kToRight);
        NyPart& q = w.thing(c);
        Mesh& m = q.of(K::Metal);
        crate(m, c, -.6f, .6f, .16f, .20f, -.32f, .32f, kGreen * 1.4f, 0);
        for (float x : { -.55f, .55f }) {
            for (float d : { -.28f, .28f }) {
                rod(m, c.at(x, .2f, d), c.at(x, 1.5f, d), .018f, .018f, kBrass * 1.2f, 7);
                ball(m, c.at(x, .08f, d), Vec3(.05f, .08f, .08f), kBlack, 4, 7);
            }
        }
        for (float d : { -.28f, .28f })
            for (int i = 0; i < 8; ++i) {
                const float g0 = PI * (float)i / 8.0f, g1 = PI * (float)(i + 1) / 8.0f;
                rod(m, c.at(-.55f * std::cos(g0), 1.5f + .4f * std::sin(g0), d), c.at(-.55f * std::cos(g1), 1.5f + .4f * std::sin(g1), d), .018f,
                        .018f, kBrass * 1.2f, 6);
            }
        crate(q.of(K::Hide), c, -.5f, .3f, .2f, .48f, -.25f, .22f, kLeather * 1.5f, 0);
        crate(q.of(K::Moulded), c, -.4f, .35f, .48f, .72f, -.22f, .2f, kGreen * 1.6f, 0);
        crate(q.of(K::Plaster), c, -.1f, .28f, .72f, .98f, -.15f, .15f, kOak, 0);
        solidOn(w.s, c, -.6f, .6f, 0, 1.0f, -.32f, .32f, Surface::Metal);
    }
    for (float v : { 4.8f, 9.8f, 14.2f }) pendant(w.h, w.h.at(7.3f, 4.7f, v), 1.1f, .42f, Light::Tiers, 130);
    painting(w.h, w.wallOf(lobby, 3), w.x(lobby, 3, 4.6f), 1.6f, 1.6f, 1.2f, Picture::Harbour, kGold);
    signOver(w, w.wallOf(lobby, 2), w.x(lobby, 2, 6.1f), 3.3f, .2f, "BALLROOM", kGreen, kGold);
    w.h.lift(.5f * (a.u0 + a.u1), a.y0, .5f * (a.v0 + a.v1), kToRight, 3.8f, F, .5f * (b.v0 + b.v1), "Lift to the fourth floor");
    w.h.lift(.5f * (b.u0 + b.u1), b.y0, .5f * (b.v0 + b.v1), kToRight, 3.8f, kFoot, .5f * (a.v0 + a.v1), "Lift to the lobby");
    for (const Box3& c : { a, b }) w.h.lamp(w.h.at(.5f * (c.u0 + c.u1), c.y0 + 2.1f, .5f * (c.v0 + c.v1)), 40, 7);

    // ---- the passage, its telephones and its cloakroom
    for (int i = 0; i < 3; ++i) {
        const Face p = shifted(w.wallOf(pass, 3), w.x(pass, 3, 18.4f + 1.2f * (float)i));
        NyPart& q = w.h.things.at(p.at(0, 0, .4f));
        Mesh& o = q.of(K::Wood);
        for (float x : { -.52f, .52f }) crate(o, p, x - .03f, x + .03f, 0, 2.25f, .02f, .85f, kWalnut * 1.5f);
        crate(o, p, -.55f, .55f, 2.25f, 2.45f, .02f, .9f, kWalnut * 1.5f, 0);
        written(q.glow, p, 0, 2.29f, .11f, .9f, "PHONE", .905f, kWarm);
        crate(q.of(K::Enamel), p, -.16f, .16f, 1.15f, 1.65f, .02f, .16f, kBlack * 1.4f, 0);
        rod(q.of(K::Chrome), p.at(0, 1.38f, .16f), p.at(0, 1.38f, .17f), .09f, .09f, kChrome, 12);
        rod(q.of(K::Moulded), p.at(-.22f, 1.22f, .13f), p.at(-.22f, 1.58f, .13f), .025f, .025f, kBlack, 6);
        crate(o, p, -.45f, .45f, .88f, .92f, .02f, .35f, kWalnut * 1.8f, 0);
        solidOn(w.s, p, -.55f, .55f, 0, 2.4f, 0, .35f);
    }
    {
        const Face d = shifted(w.wallOf(pass, 1), w.x(pass, 1, 24.0f), 1.7f);
        buffet(w, d, -1.5f, 1.5f, 1.05f, .5f, K::Varnished, kWalnut * 1.3f, kMarble, 3);
        rail(w, shifted(w.wallOf(pass, 1), w.x(pass, 1, 24.0f), .45f), -1.4f, 1.4f, 13, 3);
        look(w, d, 0, .75f, "Coats, two hundred of them");
        painting(w.h, w.wallOf(pass, 1), w.x(pass, 1, 19.4f), 1.4f, 1.6f, 1.1f, Picture::Harbour, kGold);
    }
    for (float v : { 19.0f, 23.4f, 27.0f }) globe(w, 6.1f, 3.8f, v, .18f, 80, .6f);
    rug(w, 4.9f, 7.0f, 17.4f, 27.6f, kFoot, kRose * .7f, kGold * .6f);

    // ---- the ballroom
    {
        const float C = 6.0f;
        NyPart& q = w.h.form(C, 40);
        Mesh& o = q.of(K::Wood);
        const int n = 14, m_ = 11;
        for (int i = 0; i < n; ++i)
            for (int k = 0; k < m_; ++k) {
                const float u0 = -1.0f + 1.0f * (float)i, v0 = 34.6f + 1.0f * (float)k;
                for (int s = 0; s < 4; ++s) {
                    const bool lay = (i + k) & 1;
                    const float t = .25f * (float)s;
                    if (lay)
                        flat(w.h, o, u0, u0 + 1, v0 + t, v0 + t + .25f, kFoot + .012f, true, kOak * (1.2f + .12f * (float)((s + i) % 3)));
                    else
                        flat(w.h, o, u0 + t, u0 + t + .25f, v0, v0 + 1, kFoot + .012f, true, kOak * (1.05f + .12f * (float)((s + k) % 3)));
                }
            }
        for (float u : { -5.2f, .3f, 11.7f, 17.2f })
            for (float v : { 32.6f, 47.6f }) {
                column(w.h.form(u, v).of(K::Stone), w.h.at(u, kFoot, v), 7.4f, .33f, Capital::Leaves, kCream * 1.05f, 14);
                w.s.solid(u - .28f, u + .28f, kFoot, 7.6f, v - .28f, v + .28f);
            }
        coffers(w.h, w.h.form(C, 41), { -7.8f, 19.8f, 0, 0, 29.6f, 50.8f }, 7.58f, 7, 5, .32f, .34f, kCream * 1.05f, kChampagne * .55f, true);
        for (float u : { -1.5f, 6.0f, 13.5f })
            for (float v : { 37.0f, 43.4f }) pendant(w.h, w.h.at(u, 7.3f, v), 2.2f, .85f, Light::Tiers, 170);
        for (int side : { 1, 3 })
            for (int i = 0; i < 4; ++i) {
                const Face b1 = w.wallOf(dance, side);
                const float x = w.x(dance, side, 32.0f + 5.4f * (float)i);
                NyPart& g = w.h.things.at(b1.at(x, 0, 0));
                archSheet(g.of(K::Metal), b1, { x, 1.05f, 1.3f, 3.6f, 1.05f }, .03f, Vec3(.30f, .33f, .34f));
                archRing(g.of(K::Plaster), b1, { x, 1.05f, 1.3f, 3.6f, 1.05f }, .16f, .01f, .10f, kGold);
                archBars(g.of(K::GoldLeaf), b1, { x, 1.05f, 1.3f, 3.6f, 1.05f }, 3, .8f, .02f, .035f, .06f, kGold);
                sconce(w.h, b1, x + 2.7f, 2.9f, .55f, Light::Lantern);
            }
        for (int i = 0; i < 7; ++i) {
            static const float at[7][2] = { { -6.4f, 35.4f }, { -6.4f, 39.6f }, { -6.4f, 43.8f }, { 18.2f, 35.4f }, { 18.2f, 39.6f },
                { 18.2f, 43.8f }, { 14.6f, 31.2f } };
            cloche(w, w.stand(at[i][0], kFoot, at[i][1], kToFront), .85f, kLinen, 6, kGold, false);
        }
        sit(w, w.stand(18.2f, kFoot, 40.75f, kToFront), 0, .0f, "A table by the dance floor");
        w.s.solid(1.4f, 10.6f, kFoot, kFoot + .19f, 47.6f, 51.6f);
        w.s.solid(1.7f, 10.3f, kFoot + .19f, kFoot + .38f, 47.9f, 51.6f);
        w.s.box(w.h.form(C, 49).of(K::Varnished), 1.4f, 10.6f, kFoot, kFoot + .19f, 47.6f, 51.59f, kWalnut * 1.4f);
        w.s.box(w.h.form(C, 49).of(K::Varnished), 1.7f, 10.3f, kFoot + .19f, kFoot + .38f, 47.9f, 51.58f, kWalnut * 1.8f);
        const float y = kFoot + .38f;
        const Face bk = w.wallOf(dance, 2);
        curtain(w.h.form(C, 50).of(K::Velvet), bk, w.x(dance, 2, 1.8f), w.x(dance, 2, 10.2f), .40f, 5.6f, .16f, .07f, .36f, kRose);
        swag(w.h.form(C, 50).of(K::Velvet), bk, w.x(dance, 2, 1.6f), w.x(dance, 2, 10.4f), 5.9f, .7f, 5, .26f, kRose * 1.2f, kGold);
        for (int i = 0; i < 6; ++i) {
            const Face s = w.stand(3.0f + 1.45f * (float)(i % 5) + (i == 5 ? 1.6f : 0), y, i == 5 ? 50.5f : 48.7f, kToFront);
            if (i == 5) {
                drums(w, s, kLinen * .8f);
                break;
            }
            NyPart& p = w.thing(s);
            crate(p.of(K::Moulded), s, -.38f, .38f, 0, .92f, .0f, .06f, kGreen * 1.4f, 0);
            crate(p.of(K::Plaster), s, -.42f, .42f, .92f, .97f, -.18f, .08f, kGold, 0);
            written(p.of(K::Plaster), s, 0, .42f, .26f, .5f, "HG", .065f, kGold);
            chair(p, w.stand(3.0f + 1.45f * (float)i, y, 49.5f, kToFront), Seat::Slat, kGold);
            solidOn(w.s, s, -.4f, .4f, 0, .95f, -.1f, .08f);
        }
        piano(w, w.stand(13.6f, kFoot, 49.6f, kToLeft), true);
        microphone(w, w.stand(6.0f, y, 48.2f, kToFront), 1.5f);
        look(w, w.stand(6.0f, kFoot, 47.6f, kToFront), 0, 1.0f, "The band is on its break");
        signOver(w, w.wallOf(dance, 0), w.x(dance, 0, 6.1f), 3.6f, .22f, "WAY OUT", kGreen, kGold);
    }

    // ---- upstairs: a corridor of shut doors and two that are not
    for (float v : { 8.0f, 14.0f, 20.0f, 26.0f }) globe(w, 3.8f, F + 2.7f, v, .13f, 45, .22f);
    rug(w, 3.15f, 4.45f, 6.4f, 27.5f, F, kRose * .8f, kGold * .6f);
    {
        const Face r = w.wallOf(corr, 1), l = w.wallOf(corr, 3);
        struct D {
            int side;
            float v;
            const char* n;
        };
        for (const D& d : { D{ 1, 10.4f, "402" }, D{ 1, 13.6f, "404" }, D{ 1, 17.0f, "406" }, D{ 3, 14.8f, "403" }, D{ 3, 18.4f, "405" },
                     D{ 3, 22.4f, "408" }, D{ 3, 25.8f, "409" } }) {
            const Face& e = d.side == 1 ? r : l;
            const float x = w.x(corr, d.side, d.v);
            NyPart& q = w.h.things.at(e.at(x, 0, 0));
            casing(q.of(K::Varnished), e, { x - .5f, x + .5f, 0, 2.15f }, .10f, .06f, kWalnut * 1.4f);
            bar(q.of(K::Varnished), e, x - .5f, x + .5f, 0, 2.15f, 0, .04f, kWalnut * 1.8f, 0);
            for (int i = 0; i < 2; ++i)
                bar(q.of(K::Varnished), e, x - .36f, x + .36f, .2f + .95f * (float)i, .95f + 1.0f * (float)i, .04f, .055f, kWalnut * 2.2f, 0);
            ball(q.of(K::Bronze), e.at(x + .4f, 1.02f, .09f), Vec3(.035f, .035f, .035f), kBrass, 4, 7);
            written(q.of(K::GoldLeaf), e, x, 1.62f + .28f, .09f, .3f, d.n, .06f, kGold);
        }
        for (auto& d : { std::pair<float, const char*>{ 8.0f, "401" }, { 21.5f, "407" } })
            signOver(w, r, w.x(corr, 1, d.first), 1.6f, .10f, d.second, kGreen, kGold);
    }
    guestRoom(w, one, 3.9f, kGreen * 1.7f, 1);
    guestRoom(w, two, 24.6f, kRose * 1.2f, 2);
    for (int k : { one, two }) {
        const bool o = k == one;
        const Face e = w.wallOf(k, 3);
        const float x = w.x(k, 3, o ? 3.4f : 24.6f), v = o ? 3.4f : 24.6f;
        // Across from the bed: a long low chest, a screen over it, a desk by the window.
        NyPart& q = w.h.things.at(e.at(x, 0, .3f));
        crate(q.of(K::Varnished), e, x - .9f, x + .9f, .08f, .74f, .02f, .5f, kWalnut * 1.4f);
        for (int i = 0; i < 6; ++i) {
            const float a0 = x - .86f + .58f * (float)(i % 3), y = .13f + .30f * (float)(i / 3);
            bar(q.of(K::Varnished), e, a0, a0 + .55f, y, y + .27f, .5f, .515f, kWalnut * 1.8f, 0);
            bar(q.of(K::Bronze), e, a0 + .2f, a0 + .35f, y + .13f, y + .145f, .515f, .54f, kBrass, 0);
        }
        solidOn(w.s, e, x - .9f, x + .9f, 0, .74f, 0, .5f);
        monitorOn(w, e, x, .95f, 1.05f, .08f, o ? 3 : 5);
        const Face g = w.wallOf(k, o ? 0 : 2);
        Mesh& c = w.h.thing(8.4f, o ? 1.6f : 27.4f).of(K::Plaster);
        for (int i = 0; i < 2; ++i) {
            const float cx = w.x(k, o ? 0 : 2, o ? (i ? 10.24f : 7.46f) : (i ? 10.24f : 7.46f));
            for (float s : { -1.0f, 1.0f })
                curtain(c, g, cx + s * .95f - .22f, cx + s * .95f + .22f, .10f, 2.62f, .10f, .04f, .2f, o ? kGreen * 1.8f : kRose * 1.3f);
            rod(w.h.thing(8.4f, o ? 1.6f : 27.4f).of(K::Bronze), g.at(cx - 1.25f, 2.66f, .10f), g.at(cx + 1.25f, 2.66f, .10f), .02f, .02f, kBrass, 6);
        }
        const Face s = w.stand(9.2f, F, o ? 7.7f : 20.2f, o ? kToFront : kToBack);
        if (o) {
            desk(w, w.stand(9.4f, F, 7.6f, kToFront), 1.3f, Desk::Clerk, false);
            chair(w.thing(s), w.stand(9.4f, F, 7.0f, kToBack), Seat::Slat, kWalnut * 1.6f);
        } else {
            sofa(w, w.stand(10.0f, F, 19.6f, kToBack), 1.8f, kGreen * 1.8f);
            sit(w, w.stand(10.0f, F, 19.6f, kToBack), 0, .66f, "Sofa in room 407");
        }
        sit(w, w.stand(9.2f, F, v, kToLeft), 0, 0, o ? "The edge of a hotel bed" : "The other hotel bed");
        w.s.out.places.back().pos = w.h.at(8.9f, F, v + (o ? 2.2f : -1.4f));
    }
    look(w, turnedBack(w.stand(10.0f, F, 1.95f, kToFront)), 0, 0, "The street from the fourth floor");
    bathroom(w, bathA);
    bathroom(w, bathB);
    w.label("Hotel Grayling", .5f * W, 8);
}

}} // namespace pm::nyciv
