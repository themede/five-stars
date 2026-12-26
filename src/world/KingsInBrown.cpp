// KingsInBrown.cpp - three of the brownstones, open from the stoop to the back door.
//
// All are one house built three times, as they were: a stoop up to the parlour floor, two
// parlours in a row, a stair down in the back one, and below a kitchen toward the street
// and a workroom that gives on the yard. Who lives there makes the difference: Mrs
// Quist and her piano pupils, a boarding house with one rule for each boarder, and a
// woman who mends violins.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kGreenIron(.06f, .17f, .10f);
const float kUpper = 2.62f, kWallV = 4.7f, kFrontV = 5.0f, kMidV = 10.6f, kBackV = 16.7f;

struct Brown {
    int volume, kitchen, work, front, back;
    float hole0, hole1;    // the stair well, along u
    float door;    // the middle of the front door
};
struct Coat {
    Vec3 stone, trim, wood;
    Finish kitchen, work, front, back;
    const char *kitchenName, *workName, *frontName, *backName;
};

// `right`: the door and the stair at the right hand side of who comes in.
Brown brownstone(House& w, const Coat& c, bool right, const char* number) {
    const float W = w.s.plan.w, u0 = .28f, u1 = W - .28f;
    Brown b;
    b.volume = w.volume({ 0, W, 0, 12.15f, kWallV, 17.0f }, K::Stone, c.stone, .5f);
    w.base(b.volume, K::Stone, c.stone * .8f, 2.45f);
    b.kitchen = w.space({ u0, u1, kFoot, 2.38f, kFrontV, kMidV - .15f }, c.kitchen, c.kitchenName, .16f, .7f);
    b.work = w.space({ u0, u1, kFoot, 2.38f, kMidV + .15f, kBackV }, c.work, c.workName, .18f, .7f);
    b.front = w.space({ u0, u1, kUpper, 5.80f, kFrontV, kMidV - .15f }, c.front, c.frontName, .2f, .75f);
    b.back = w.space({ u0, u1, kUpper, 5.80f, kMidV + .15f, kBackV }, c.back, c.backName, .2f, .75f);
    b.hole0 = right ? u1 - 1.12f : u0;
    b.hole1 = right ? u1 : u0 + 1.12f;
    const float z0 = 11.55f, z1 = 15.05f;
    const Box3 hole{ b.hole0, b.hole1, 2.38f, kUpper, z0, z1 };
    w.at(b.back).holes.push_back(hole);
    w.at(b.work).above.push_back(hole);
    w.carve(hole);
    b.door = right ? W - 1.35f : 1.35f;
    w.door(b.front, 0, b.door - .60f, b.door + .60f, 2.45f, c.wood, .12f);
    const float m = .5f * W + (right ? -.55f : .55f);
    w.door(b.front, 2, m - 1.25f, m + 1.25f, 2.6f, c.wood, .14f);    // the sliding doors, slid
    w.door(b.kitchen, 2, m - .60f, m + .60f, 2.1f, c.wood, .09f);
    w.door(b.work, 2, m - .60f, m + .60f, 2.1f, c.wood, .09f);    // out to the yard
    const float a = right ? .75f : 2.9f, e = right ? W - 2.9f : W - .75f;
    w.glass(b.front, 0, a, e, kUpper + .55f, kUpper + 2.65f, 3, 2, c.wood);
    w.glass(b.back, 2, right ? .7f : W - 2.6f, right ? 2.6f : W - .7f, kUpper + .7f, kUpper + 2.5f, 2, 2, c.wood);
    w.glass(b.kitchen, 0, a, e, 1.0f, 2.1f, 3, 1, c.wood);
    upstairs(w, b.volume, 6.05f, 3.02f, 2, 3, 1.0f, Head::Brow, c.stone * 1.12f, c.wood);
    for (int k = 0; k < 2; ++k) w.windows(b.volume, 2, .5f, W - .5f, 3, .9f, 6.85f + 2.9f * (float)k, 8.55f + 2.9f * (float)k, 1, 2, c.wood, c.stone);
    w.raise();
    // The stair down, its rail round the well.
    flight(w.h, w.h.form(b.hole0, 13).of(K::Wood), w.free(.5f * (b.hole0 + b.hole1), z1, kToFront, kFoot), b.hole1 - b.hole0 - .02f, kUpper - kFoot,
        14, (z1 - z0) / 14.0f, 0, c.wood * 1.3f, c.wood * .8f);
    const float side = right ? b.hole0 - .05f : b.hole1 + .05f;
    railing(w.h, w.h.at(side, kUpper, z0 + .05f), w.h.at(side, kUpper, z1 + .06f), 1.0f, Rail::Iron);
    railing(w.h, w.h.at(b.hole0 + .03f, kUpper, z1 + .06f), w.h.at(b.hole1 - .03f, kUpper, z1 + .06f), 1.0f, Rail::Iron);
    // Outside: the stoop, a hood on brackets over the door, the leaves of it folded back, a number.
    const Face f = w.outer(b.volume, 0);
    stoop(w, f, b.door, 1.75f, kUpper, c.stone * 1.05f);
    NyPart& q = w.h.shells.at(f.at(b.door, 0, 0));
    for (float s : { -1.0f, 1.0f }) {
        crate(q.of(K::Stone), f, b.door + s * .80f - .12f, b.door + s * .80f + .12f, kUpper, 5.15f, .0f, .16f, c.stone * 1.1f);
        crate(q.of(K::Stone), f, b.door + s * .80f - .10f, b.door + s * .80f + .10f, 4.85f, 5.30f, .16f, .48f, c.stone * 1.15f, 0);
        crate(q.of(K::Wood), f, b.door + s * .625f - .02f, b.door + s * .625f + .02f, kUpper + .02f, kUpper + 2.40f, -.27f, -.03f, c.wood * 1.4f, 0);
    }
    crate(q.of(K::Stone), f, b.door - 1.05f, b.door + 1.05f, 5.30f, 5.46f, 0, .62f, c.stone * 1.2f, 0);
    written(q.of(K::Plaster), f, b.door, 5.12f, .15f, .5f, number, .012f, kGold * 1.3f);
    bulkhead(w, f, b.door + (right ? -1.15f : 1.15f), 4.7f, 34);
    bulkhead(w, w.outer(b.volume, 2), w.on(b.volume, 2, m + .95f), 2.35f, 34);
    // The front garden: iron along the pavement, a bed, a bay in a tub, the bins under the stoop.
    const float g0 = right ? .12f : b.door + 1.0f, g1 = right ? b.door - 1.0f : W - .12f;
    fence(w, g0, .10f, g1, .10f, 1.05f, Fence::Iron, kIron, right ? g1 - g0 - 1.25f : .1f, right ? g1 - g0 - .1f : 1.25f);
    bedOf(w, right ? .35f : W - 2.55f, right ? 2.55f : W - .35f, 1.0f, 2.3f, .18f, Crop::Flowers, c.stone * .8f);
    shrub(w, right ? .7f : W - .7f, 3.7f, .42f, 1.2f, kHedge);
    dustbins(w, w.free(right ? 2.7f : W - 2.7f, 4.35f, kToFront), 2);
    w.s.out.labels.push_back({ c.frontName, w.s.plan.at(.5f * W, 0, 9), 2 });
    return b;
}
void violin(NyPart& q, const Face& f, float x, float y, float d, const Vec3& wood, bool strings) {
    // Hung by its scroll: two bouts, a waist, the neck, a bridge.
    Mesh& m = q.of(K::Wood);
    auto oval = [&](float cy, float rx, float ry) {
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14.0f, b = TWO_PI * (float)(i + 1) / 14.0f;
            const Vec3 o = f.at(x, y + cy, d + .045f), p = f.at(x + rx * std::cos(a), y + cy + ry * std::sin(a), d + .034f),
                       e = f.at(x + rx * std::cos(b), y + cy + ry * std::sin(b), d + .034f);
            tri(m, f.n, o, p, e, wood);
            facing(m, p + e - o * 2.0f, p, e, e - f.n * .034f, p - f.n * .034f, wood * .6f);
        }
    };
    oval(.085f, .105f, .095f);
    oval(.255f, .085f, .080f);
    crate(m, f, x - .062f, x + .062f, y + .10f, y + .26f, d, d + .040f, wood * .95f, 0);
    crate(m, f, x - .013f, x + .013f, y + .28f, y + .56f, d + .030f, d + .050f, kBlack * 1.3f, 0);
    ball(m, f.at(x, y + .58f, d + .035f), Vec3(.02f, .025f, .025f), wood * .8f, 3, 6);
    if (!strings) return;
    crate(m, f, x - .025f, x + .025f, y + .155f, y + .162f, d + .045f, d + .070f, kPine, 0);
    for (int i = 0; i < 4; ++i)
        beam(q.of(K::Metal), f.at(x - .012f + .008f * (float)i, y + .03f, d + .052f), f.at(x - .009f + .006f * (float)i, y + .54f, d + .056f), .0012f,
            kChrome);
}
void bedroomFire(House& w, int space, int wall, float c, const Vec3& stone, bool fire, uint32_t seed) {
    const Face f = w.wallAt(space, wall, c);
    mantel(w, f, 0, stone, fire);
    mirrorOn(w, f, -.62f, .62f, 1.22f, 2.25f, kGold);
    NyPart& q = w.thing(f);
    Dice g(seed);
    nyshop::clock(w.pen(shifted(f, 0, .17f)), 0, 1.23f, 0, .11f);
    crate(q.of(K::Varnished), f, -.15f, .15f, 1.09f, 1.38f, .06f, .165f, kWalnut * 1.5f, 0);
    for (float s : { -1.0f, 1.0f }) {
        lathe(q.of(K::Bronze), f.at(s * .68f, 1.09f, .15f), { { .05f, 0 }, { .015f, .02f }, { .02f, .16f }, { .03f, .18f }, { 0, .18f } }, kBrass, 8);
        rod(q.of(K::Paper), f.at(s * .68f, 1.27f, .15f), f.at(s * .68f, 1.27f + g.in(.08f, .20f), .15f), .012f, .011f, kPaper, 6);
        lathe(q.of(K::Stone), f.at(s * .40f, 1.09f, .16f), { { .03f, 0 }, { .06f, .06f }, { .03f, .14f }, { .04f, .17f }, { 0, .14f } },
            s > 0 ? Vec3(.08f, .20f, .44f) : Vec3(.50f, .20f, .12f), 9);
    }
}
void dressForm(House& w, const Face& f, const Vec3& cloth) {
    NyPart& q = w.thing(f);
    lathe(q.of(K::Plaster), f.at(0, .82f, 0),
        { { .13f, 0 }, { .17f, .06f }, { .12f, .22f }, { .16f, .42f }, { .15f, .54f }, { .06f, .62f }, { .05f, .68f }, { 0, .69f } }, cloth, 13);
    lathe(q.of(K::Plaster), f.at(0, .22f, 0), { { .36f, 0 }, { .30f, .16f }, { .15f, .62f } }, cloth * .8f, 15);
    rod(q.of(K::Wood), f.at(0, .05f, 0), f.at(0, .85f, 0), .018f, .018f, kOak, 6);
    for (int i = 0; i < 3; ++i) {
        const float a = 2.1f * (float)i;
        beam(q.of(K::Wood), f.at(0, .12f, 0), f.o + Vec3(.24f * std::sin(a), .02f, .24f * std::cos(a)), .014f, kOak);
    }
    solidOn(w.s, f, -.2f, .2f, 0, 1.5f, -.2f, .2f, Surface::Dirt);
}
void dresser(House& w, const Face& f, float x0, float x1, const Vec3& wood, const Vec3& china) {
    // Cupboards, and plates on edge above them.
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    crate(q.of(K::Wood), f, x0, x1, 0, .88f, 0, .46f, wood, kNoFoot);
    crate(q.of(K::Wood), f, x0 - .03f, x1 + .03f, .88f, .92f, 0, .50f, wood * 1.2f, 0);
    crate(q.of(K::Wood), f, x0, x1, .92f, 1.95f, 0, .035f, wood * .8f, 0);
    const int n = std::max(2, (int)((x1 - x0) / .5f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)n) + .03f, b = lerpf(x0, x1, (float)(i + 1) / (float)n) - .03f;
        crate(q.of(K::Wood), f, a, b, .08f, .62f, .46f, .475f, wood * 1.25f, 0);
        crate(q.of(K::Wood), f, a, b, .66f, .84f, .46f, .475f, wood * 1.25f, 0);
        ball(q.of(K::Bronze), f.at(.5f * (a + b), .75f, .49f), Vec3(.015f, .015f, .015f), kBrass, 3, 6);
    }
    for (int r = 0; r < 3; ++r) {
        const float y = 1.10f + .32f * (float)r;
        crate(q.of(K::Wood), f, x0, x1, y - .02f, y, .02f, .20f, wood * 1.1f, 0);
        for (float x = x0 + .14f; x < x1 - .1f; x += .25f) {
            const Vec3 c = f.at(x, y + .115f, .075f), a = normalize(f.n + kUp * .25f);
            rod(q.of(K::Stone), c, c + a * .012f, .11f, .09f, china, 13);
            rod(q.of(K::Stone), c + a * .012f, c + a * .014f, .055f, .05f, r % 2 ? kNavy * 3.0f : kRed * .8f, 11);
        }
    }
    solidOn(w.s, f, x0, x1, 0, 1.95f, 0, .48f);
}
Coat coatOf(const Vec3& stone, const Vec3& wood, const Vec3& frontWall, const Vec3& backWall, const Vec3& kitchenWall, const Vec3& workWall) {
    Coat c;
    c.stone = stone;
    c.trim = stone * 1.2f;
    c.wood = wood;
    c.front = finish(frontWall, .95f, wood * 1.2f, Ground::Boards, kOak * 1.3f, kOak);
    c.back = finish(backWall, .95f, wood * 1.2f, Ground::Boards, kOak * 1.3f, kOak);
    c.kitchen = finish(kitchenWall, 1.1f, kCream, Ground::Checks, kTileWhite * .85f, Vec3(.40f, .13f, .08f));
    c.kitchen.grain = .32f;
    c.work = finish(workWall, 0, wood, Ground::Boards, kOldWood * 1.4f, kOldWood);
    for (Finish* f : { &c.kitchen, &c.work }) {
        f->dress.crown = .1f;
        f->dress.crownOut = .08f;
    }
    return c;
}
}

// ============================ Mrs Quist's parlour ============================
void parlourHouse(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Parlour);
    const float W = plan.w;
    Coat c = coatOf(Vec3(.25f, .15f, .105f), kWalnut * 1.7f, Vec3(.20f, .30f, .24f), Vec3(.40f, .16f, .13f), kCream, kPlaster);
    c.kitchenName = "Mrs Quist's kitchen";
    c.workName = "The sewing room";
    c.frontName = "Mrs Quist's parlour";
    c.backName = "The music parlour";
    const Brown b = brownstone(w, c, true, "61");
    const float U = kUpper;
    // ---- the front parlour: nobody sits here but on Sundays, and today is Sunday
    rug(w, 1.1f, 4.9f, 6.2f, 9.6f, U, Vec3(.34f, .055f, .05f), kGold * .6f);
    bedroomFire(w, b.front, 3, 7.7f, kMarble, true, 5);
    sofa(w, w.free(3.1f, 9.35f, kToFront, U), 1.9f, Vec3(.10f, .22f, .16f));
    sit(w, w.free(2.8f, 9.25f, kToFront, U), 0, 0, "The good sofa");
    w.person(w.free(3.6f, 9.25f, kToFront, U), 0, 0, Act::Sit, "has come about the lessons", true);
    for (int i = 0; i < 2; ++i) {
        const Face a = w.free(1.9f + 2.5f * (float)i, 6.75f, kToBack, U);
        chair(w.thing(a), a, Seat::Club, Vec3(.38f, .10f, .09f));
        if (i == 0) w.person(a, 0, 0, Act::Sit, "pours, and does not ask how many", true);
    }
    tableFor(w, 3.1f, U, 7.75f, .42f, kWalnut * 1.6f, 0, 0, Seat::Slat, kWalnut);
    NyPart& tq = w.h.things.at(w.h.at(3.1f, U, 7.75f));
    {
        const Vec3 t = w.h.at(3.1f, U + .765f, 7.75f);
        lathe(tq.of(K::Stone), t, { { .05f, 0 }, { .085f, .05f }, { .06f, .11f }, { .02f, .13f }, { 0, .15f } }, kTileWhite, 11);
        for (int i = 0; i < 4; ++i) {
            const float a = 1.6f * (float)i + .5f;
            lathe(tq.of(K::Stone), t + Vec3(.23f * std::sin(a), 0, .23f * std::cos(a)),
                { { .06f, 0 }, { .07f, .008f }, { .03f, .012f }, { .04f, .05f }, { 0, .035f } }, kTileWhite, 9);
        }
    }
    painting(w.h, w.wallAt(b.front, 1, 8.6f), 0, 1.25f, 1.7f, 1.2f, Picture::Harbour, kGold);
    pictures(w, w.wallAt(b.front, 1, 6.6f), -.75f, .75f, 1.65f, 5, 51);
    nyshop::plant(w.pen(w.free(.75f, 5.6f, kToRight, U)), w.g, 0, .72f, 0, .75f, kBrass);
    lathe(w.h.thing(.75f, 5.6f).of(K::Wood), w.h.at(.75f, U, 5.6f), { { .20f, 0 }, { .05f, .04f }, { .04f, .66f }, { .20f, .70f }, { 0, .72f } },
        c.wood * 1.2f, 11);
    for (float x : { .72f, W - 2.85f })
        curtain(w.h.thing(x, 5.1f).of(K::Velvet), w.wallAt(b.front, 0, x), -.28f, .28f, .15f, 2.85f, .12f, .05f, .14f, Vec3(.34f, .06f, .06f));
    pendant(w.h, w.h.at(3.1f, 5.80f, 7.8f), .85f, .42f, Light::Tiers, 78);
    lampOn(w, w.free(5.0f, 9.9f, kToFront, U), 26, Vec3(.62f, .46f, .22f));
    w.person(w.free(3.0f, 6.0f, kToFront, U), 0, 0, Act::Look, "watches the street through lace", true);
    // ---- the back parlour: the piano, a metronome, a pupil, a cat that has heard it before
    const Face P = w.wallAt(b.back, 3, 13.4f);
    piano(w, turnedBack(shifted(P, 0, .72f)), false);
    {
        const Face m = shifted(P, .45f, .36f, 1.32f);
        NyPart& q = w.thing(m);
        facing(q.of(K::Varnished), m.n, m.at(-.07f, 0, .06f), m.at(.07f, 0, .06f), m.at(.03f, .24f, .03f), m.at(-.03f, .24f, .03f), kWalnut * 2);
        w.moves(Mv::Metronome, shifted(m, 0, .072f, .03f), .20f, 1.6f);
    }
    w.person(P, 0, 1.22f, Act::Sit, "plays the hard bar again");
    chair(w.thing(P), w.free(1.55f, 14.4f, kToFront, U), Seat::Slat, kWalnut * 1.8f);
    w.person(w.free(2.1f, 12.2f, kToBack, U), 0, 0, Act::Stand, "counts aloud, one hand in the air", true);
    look(w, P, 1.2f, 1.1f, "Middle C sticks in wet weather");
    books(w.h, w.wallAt(b.back, 0, 1.0f), -.55f, .55f, .1f, 6, .36f, .045f, kWalnut * 1.4f);
    solidOn(w.s, w.wallAt(b.back, 0, 1.0f), -.6f, .6f, 0, 2.3f, 0, .32f);
    dresser(w, w.wallAt(b.back, 2, 4.5f), -.9f, .9f, kWalnut * 1.8f, kTileWhite);
    sofa(w, w.free(3.7f, 11.3f, kToBack, U), 1.4f, Vec3(.36f, .22f, .08f));
    w.person(w.free(3.4f, 11.4f, kToBack, U), 0, 0, Act::Sit, "waits a turn and hopes for rain", true);
    for (int i = 0; i < 5; ++i)
        crate(w.h.thing(1.4f, 13).of(K::Plaster), shifted(P, -.45f + .2f * (float)i, .40f, 1.325f), -.09f, .09f, 0, .006f + .004f * (float)i, -.12f,
            .12f, i % 2 ? kPaper : kPaper * .85f, 0);
    {
        const Vec3 k = w.h.at(3.0f, U, 15.6f);
        NyPart& q = w.h.things.at(k);
        blob(q.of(K::Plaster), k + kUp * .10f, plan.r * .20f, kUp * .10f, plan.in * .13f, kSlate * 1.2f, 5, 9);
        ball(q.of(K::Plaster), k + kUp * .15f + plan.r * .20f, Vec3(.075f, .07f, .075f), kSlate * 1.3f, 5, 8);
        for (float s : { -1.0f, 1.0f })
            tri(q.of(K::Plaster), plan.r, k + kUp * .205f + plan.r * .21f + plan.in * (.06f * s),
                k + kUp * .205f + plan.r * .21f + plan.in * (.02f * s), k + kUp * .26f + plan.r * .21f + plan.in * (.045f * s), kSlate * 1.3f);
    }
    rug(w, 1.6f, 4.3f, 14.6f, 16.3f, U, Vec3(.10f, .14f, .26f), kCream * .6f);
    pendant(w.h, w.h.at(3.2f, 5.80f, 13.8f), .8f, .26f, Light::Lantern, 66);
    painting(w.h, w.wallAt(b.back, 3, 15.6f), 0, 1.3f, .8f, 1.0f, Picture::Portrait, kGold);
    // ---- below: the kitchen everybody really lives in
    kitchenRange(w, w.wallAt(b.kitchen, 3, 7.0f), 0, kCream);
    hoodOver(w, w.wallAt(b.kitchen, 3, 7.0f), -.07f, .83f, 2.38f);
    panRack(w, w.wallAt(b.kitchen, 3, 8.7f), -.8f, .8f);
    sinkUnit(w, w.wallAt(b.kitchen, 0, 2.6f), -.9f, .9f, kCream);
    dresser(w, w.wallAt(b.kitchen, 1, 9.0f), -.9f, .9f, kPine, kTileWhite);
    fridge(w, w.wallAt(b.kitchen, 1, 6.3f), 0, kCream);
    squareTable(w, w.free(3.2f, 8.0f, kToFront, kFoot), 1.6f, .85f, kPine, 4);
    for (int i = 0; i < 4; ++i) {
        const Face a = w.free(2.75f + .9f * (float)(i % 2), i < 2 ? 7.3f : 8.7f, i < 2 ? kToBack : kToFront, kFoot);
        chair(w.thing(a), a, Seat::Slat, kMint);
        if (i == 1) sit(w, a, 0, 0, "The kitchen table at 61");
        if (i == 2) w.person(a, 0, 0, Act::Sit, "shells peas into a colander", true);
    }
    w.person(w.wallAt(b.kitchen, 3, 7.0f), .38f, 1.1f, Act::Work, "stirs, tastes, adds a clove");
    dish(w, 3.2f, 2.38f, 8.0f, 46, kMint, .30f);
    clockOn(w, w.wallOf(b.kitchen, 2), w.x(b.kitchen, 2, 5.2f), 1.8f, .16f);
    // ---- the sewing room, and the way out to the yard
    const Face S = w.wallAt(b.work, 3, 13.6f);
    squareTable(w, shifted(S, 0, .48f), 1.9f, .75f, kPine, 0);
    NyPart& sq = w.thing(S);
    {
        const Face m = shifted(S, .35f, .48f, .75f);
        crate(sq.of(K::Enamel), m, .08f, .17f, 0, .26f, -.05f, .05f, kBlack * 1.4f, 0);
        crate(sq.of(K::Enamel), m, -.18f, .17f, .20f, .28f, -.04f, .04f, kBlack * 1.4f, 0);
        crate(sq.of(K::Enamel), m, -.18f, -.11f, .08f, .26f, -.035f, .035f, kBlack * 1.4f, 0);
        rod(sq.of(K::Chrome), m.at(.175f, .20f, 0), m.at(.205f, .20f, 0), .07f, .07f, kChrome, 12);
        block(sq.of(K::Plaster), m.at(-.35f, .015f, 0), m.r * .42f, kUp * .012f, m.n * .22f, Vec3(.54f, .22f, .30f));
    }
    chair(sq, facingTo(S.at(.2f, 0, 1.15f), S.n * -1.0f), Seat::Slat, kPine);
    w.person(facingTo(S.at(.2f, 0, 1.15f), S.n * -1.0f), 0, 0, Act::Sit, "runs a seam without looking down", true);
    dressForm(w, w.free(1.2f, 15.7f, kToFront, kFoot), Vec3(.60f, .30f, .36f));
    dressForm(w, w.free(1.1f, 11.6f, kToRight, kFoot), Vec3(.12f, .18f, .40f));
    look(w, w.free(1.2f, 15.7f, kToRight, kFoot), 0, .85f, "A dress for the opening of something");
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 9; ++i) {
            static const Vec3 thread[6] = { { .58f, .08f, .06f }, { .08f, .24f, .54f }, { .62f, .48f, .10f }, { .10f, .36f, .18f },
                { .66f, .62f, .54f }, { .36f, .12f, .38f } };
            rod(sq.of(K::Plaster), S.at(-.8f + .19f * (float)i, 1.35f + .22f * (float)r, .05f),
                S.at(-.8f + .19f * (float)i, 1.45f + .22f * (float)r, .05f), .035f, .035f, thread[(i + r * 2) % 6], 7);
            if (i == 0) crate(sq.of(K::Softwood), S, -.95f, .95f, 1.325f + .22f * (float)r, 1.345f + .22f * (float)r, 0, .10f, kPine, 0);
        }
    rail(w, w.wallAt(b.work, 0, 1.3f), -.75f, .75f, 8, 52);
    dish(w, 2.4f, 2.38f, 13.6f, 40, kRust * 1.6f, .28f);
}

// ============================ The boarding house =============================
void boardingHouse(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Boarding);
    const float W = plan.w, U = kUpper;
    Coat c = coatOf(Vec3(.30f, .19f, .13f), Vec3(.10f, .17f, .13f), Vec3(.52f, .42f, .22f), Vec3(.30f, .36f, .40f), Vec3(.56f, .52f, .36f), kPlaster);
    c.kitchenName = "The boarders' kitchen";
    c.workName = "The laundry";
    c.frontName = "Halloran's boarding house";
    c.backName = "The boarders' sitting room";
    const Brown b = brownstone(w, c, false, "47");
    // ---- the dining room: one long table, ten chairs, nobody early and nobody late
    const Face T = w.free(3.75f, 7.9f, kToRight, U);
    squareTable(w, T, 3.6f, .95f, kWalnut * 1.8f, 8);
    int k = 0;
    for (int i = 0; i < 4; ++i)
        for (float z : { -1.0f, 1.0f }) {
            const Face a = facingTo(T.at(-1.3f + .87f * (float)i, 0, z * .80f), T.n * -z);
            chair(w.thing(T), a, i == 1 && z > 0 ? Seat::Shell : Seat::Slat, kWalnut * 2);
            static const char* const who[8] = { "passes the potatoes the long way", "tells the sea story", "has heard the sea story",
                "counts the chops", "reads under the table", "is in love with the second floor", nullptr, "eats with the hat on" };
            if (who[k]) w.person(a, 0, 0, Act::Sit, who[k], true);
            else sit(w, a, 0, 0, "Your place at Halloran's");
            ++k;
        }
    NyPart& tq = w.thing(T);
    lathe(tq.of(K::Stone), T.at(-.45f, .755f, 0), { { .09f, 0 }, { .17f, .07f }, { .15f, .07f }, { 0, .04f } }, kTileWhite, 13);
    for (int i = 0; i < 7; ++i)
        ball(tq.of(K::Plaster), T.at(-.45f + .07f * std::sin(2.4f * (float)i), .83f + .02f * (float)(i % 2), .07f * std::cos(2.4f * (float)i)),
            Vec3(.04f, .03f, .035f), Vec3(.52f, .40f, .22f), 3, 6);
    lathe(tq.of(K::Brushed), T.at(.40f, .755f, .05f), { { .07f, 0 }, { .09f, .10f }, { .06f, .20f }, { .07f, .24f }, { 0, .20f } }, kSteel, 11);
    dresser(w, w.wallAt(b.front, 1, 8.0f), -1.1f, 1.1f, kWalnut * 1.6f, kSkyBlue * 1.4f);
    // The keys of eleven rooms, a slate of what is owed, a rule for every boarder there has been.
    const Face K0 = w.wallAt(b.front, 3, 6.5f);
    NyPart& kq = w.thing(K0);
    crate(kq.of(K::Varnished), K0, -.55f, .55f, 1.25f, 1.95f, .004f, .03f, kWalnut * 1.8f, 0);
    for (int i = 0; i < 11; ++i) {
        const float x = -.42f + .168f * (float)(i % 6), y = i < 6 ? 1.72f : 1.42f;
        rod(kq.of(K::Bronze), K0.at(x, y + .06f, .03f), K0.at(x, y + .06f, .06f), .005f, .005f, kBrass, 4);
        if (i % 4 == 2) continue;
        rod(kq.of(K::Bronze), K0.at(x, y + .035f, .045f), K0.at(x, y + .035f, .052f), .022f, .022f, kBrass, 8);
        beam(kq.of(K::Bronze), K0.at(x, y + .02f, .048f), K0.at(x, y - .06f, .048f), .005f, kBrass);
    }
    look(w, K0, 0, .9f, "Three keys missing, three rooms paid");
    const Face R = w.wallAt(b.front, 3, 8.7f);
    static const char* const rules[7] = { "NO HERRING AFTER TEN", "NO TROMBONE", "BOOTS OFF", "NO SECOND TROMBONE", "THE CAT IS PAID UP",
        "WIPE THE BATH", "BE KIND" };
    crate(w.thing(R).of(K::Varnished), R, -.78f, .78f, 1.12f, 2.42f, .004f, .03f, kWalnut, 0);
    for (int i = 0; i < 7; ++i) {
        crate(w.thing(R).of(K::Plaster), R, -.70f, .70f, 2.24f - .175f * (float)i, 2.38f - .175f * (float)i, .03f, .038f,
            kPaper * (i % 2 ? 1.0f : .9f), 0);
        written(w.thing(R).of(K::Moulded), R, 0, 2.275f - .175f * (float)i, .07f, 1.3f, rules[i], .044f, i == 6 ? kRed : kNavy);
    }
    look(w, R, 0, .95f, "The rules of the house, all earned");
    pendant(w.h, w.h.at(3.75f, 5.80f, 7.9f), .9f, .40f, Light::Lantern, 82);
    for (float x : { 3.05f, W - .85f })
        curtain(w.h.thing(x, 5.1f).of(K::Velvet), w.wallAt(b.front, 0, x), -.24f, .24f, .25f, 2.80f, .12f, .05f, .14f, Vec3(.44f, .36f, .14f));
    hangCoats(w, w.wallAt(b.front, 2, .95f), -.55f, .55f, 4);
    // ---- the sitting room: a wireless, cards, a chair with an owner
    sofa(w, w.free(5.6f, 14.0f, kToLeft, U), 2.0f, Vec3(.30f, .20f, .10f));
    w.person(w.free(5.5f, 13.6f, kToLeft, U), 0, 0, Act::Sit, "knits something with too many arms", true);
    bedroomFire(w, b.back, 2, 2.9f, Vec3(.34f, .30f, .26f), true, 9);
    const Face A = w.free(3.9f, 15.4f, kToLeft, U);
    chair(w.thing(A), A, Seat::Club, Vec3(.16f, .20f, .28f));
    w.person(A, 0, 0, Act::Sit, "owns this chair by custom", true);
    tableFor(w, 3.6f, U, 12.0f, .45f, kOak * 1.6f, 2, .5f * PI, Seat::Slat, kOak * 1.5f);
    for (int i = 0; i < 24; ++i) {
        const Vec3 p = w.h.at(3.6f + .052f * (float)(i % 6) - .13f, U + .764f, 12.0f + .06f * (float)(i / 6) - .09f);
        facing(w.h.things.at(p).of(K::Plaster), kUp, p, p + plan.r * .040f, p + plan.r * .040f + plan.in * .052f, p + plan.in * .052f,
            i % 5 == 0 ? kRed * .9f : kPaper);
    }
    const Face N = w.wallAt(b.back, 1, 11.6f);
    crate(w.thing(N).of(K::Varnished), N, -.40f, .40f, 0, 1.05f, .02f, .42f, kWalnut * 1.9f, kNoFoot);
    panel(w.thing(N).of(K::Plaster), N, -.30f, .30f, .50f, .95f, .424f, Vec3(.40f, .30f, .16f));
    for (int i = 0; i < 5; ++i)
        crate(w.thing(N).of(K::Varnished), N, -.26f + .115f * (float)i, -.225f + .115f * (float)i, .52f, .93f, .426f, .440f, kWalnut * 1.4f, 0);
    panel(w.thing(N).glow, N, -.16f, .16f, .37f, .44f, .426f, Vec3(.8f, .55f, .2f));
    solidOn(w.s, N, -.40f, .40f, 0, 1.05f, 0, .42f);
    look(w, N, 0, .95f, "The wireless: a serial, part ninety");
    pictures(w, w.wallAt(b.back, 1, 15.0f), -1.1f, 1.1f, 1.75f, 6, 57);
    rug(w, 3.2f, 5.2f, 13.0f, 15.0f, U, Vec3(.20f, .10f, .22f), kMustard);
    pendant(w.h, w.h.at(3.9f, 5.80f, 13.6f), .8f, .24f, Light::Globe, 60);
    lampOn(w, w.free(6.3f, 16.2f, kToFront, U), 24, Vec3(.56f, .30f, .20f));
    // ---- the kitchen: porridge for ten
    for (int i = 0; i < 2; ++i) kitchenRange(w, w.wallAt(b.kitchen, 1, 6.6f + .95f * (float)i), 0, i ? kWhitewash : kMint);
    hoodOver(w, w.wallAt(b.kitchen, 1, 6.7f), -.95f, .95f, 2.38f);
    w.person(w.wallAt(b.kitchen, 1, 6.7f), 0, 1.1f, Act::Work, "makes ten eggs ten ways");
    sinkUnit(w, w.wallAt(b.kitchen, 0, 4.6f), -1.1f, 1.1f, kMint);
    squareTable(w, w.free(3.2f, 7.9f, kToRight, kFoot), 2.0f, .85f, kPine, 0);
    NyPart& eq = w.h.thing(3.2f, 7.9f);
    for (int i = 0; i < 10; ++i) {
        const Vec3 p = w.h.at(2.95f + .5f * (float)(i % 2), kFoot + .755f, 7.1f + .36f * (float)(i / 2));
        crate(eq.of(K::Brushed), { p, plan.r, plan.in * -1.0f, 0 }, -.10f, .10f, 0, .11f, -.07f, .07f, kSteel, 0);
        rod(eq.of(K::Moulded), p + kUp * .115f - plan.r * .06f, p + kUp * .115f + plan.r * .06f, .028f, .024f, i % 3 ? kRed * .8f : kMustard, 7);
    }
    look(w, w.free(3.2f, 7.9f, kToLeft, kFoot), .2f, .75f, "Ten lunch boxes, one apple each");
    shelving(w, w.wallAt(b.kitchen, 3, 7.3f), -1.4f, 1.4f, 2.0f, .32f, 5, Stock::Jars, Stock::Cans, kMint * .65f);
    fridge(w, w.wallAt(b.kitchen, 3, 9.6f), 0, kWhitewash);
    dish(w, 3.4f, 2.38f, 7.9f, 50, kSage * .8f, .28f);
    // ---- the laundry: two coppers, a mangle, sheets on a line indoors for wet days
    for (int i = 0; i < 2; ++i) {
        const Face a = w.free(6.2f, 11.6f + 1.15f * (float)i, kToLeft, kFoot);
        lathe(w.thing(a).of(K::Metal), a.o,
            { { .36f, 0 }, { .38f, .10f }, { .38f, .80f }, { .42f, .84f }, { .36f, .84f }, { .34f, .70f }, { 0, .70f } },
            i ? kSteel : Vec3(.44f, .20f, .09f), 15);
        lathe(w.thing(a).of(K::Plaster), a.at(0, .72f, 0), { { .34f, 0 }, { 0, .03f } }, kFoam, 13);
        solidOn(w.s, a, -.38f, .38f, 0, .84f, -.38f, .38f, Surface::Metal);
    }
    w.moves(Mv::Steam, w.free(6.2f, 11.6f, kToLeft, 1.05f), .3f, .9f);
    const Face M = w.free(6.1f, 14.2f, kToLeft, kFoot);    // the mangle
    for (float x : { -.38f, .38f }) crate(w.thing(M).of(K::Metal), M, x - .035f, x + .035f, 0, 1.18f, -.20f, .20f, kGreenIron, kNoFoot);
    for (float y : { .86f, 1.02f }) rod(w.thing(M).of(K::Softwood), M.at(-.35f, y, 0), M.at(.35f, y, 0), .078f, .078f, kPine, 11);
    rod(w.thing(M).of(K::Metal), M.at(.41f, 1.02f, 0), M.at(.45f, 1.02f, 0), .22f, .22f, kGreenIron, 14);
    solidOn(w.s, M, -.42f, .46f, 0, 1.18f, -.22f, .22f, Surface::Metal);
    w.person(M, 0, .95f, Act::Work, "feeds a sheet to the mangle");
    washing(w, { 2.2f, 2.20f, 11.4f }, { 5.3f, 2.20f, 11.4f }, 4);
    shelving(w, w.wallAt(b.work, 0, 5.5f), -.8f, .8f, 1.9f, .36f, 4, Stock::Folded, Stock::Folded, kPine);
    for (int i = 0; i < 3; ++i)
        lathe(w.h.thing(2.2f, 16.2f).of(K::Wood), w.h.at(2.0f + .55f * (float)i, kFoot, 16.3f),
            { { .18f, 0 }, { .24f, .30f }, { .22f, .30f }, { 0, .20f } }, i % 2 ? kPine : kPaper * .8f, 11);
    dish(w, 3.8f, 2.38f, 13.8f, 42, kSage * .8f, .28f);
}

// ============================== The violin mender ============================
void musicHouse(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Music);
    const float U = kUpper;
    Coat c = coatOf(Vec3(.21f, .125f, .09f), Vec3(.28f, .12f, .05f), Vec3(.56f, .47f, .32f), Vec3(.13f, .20f, .28f), kCream, Vec3(.54f, .49f, .38f));
    c.kitchenName = "The varnish kitchen";
    c.workName = "The violin workshop";
    c.frontName = "I. Varga, violins";
    c.backName = "The trying room";
    const Brown b = brownstone(w, c, true, "118");
    static const Vec3 varnish[6] = { { .46f, .18f, .045f }, { .54f, .28f, .08f }, { .36f, .11f, .03f }, { .62f, .38f, .14f }, { .40f, .16f, .06f },
        { .50f, .22f, .05f } };
    // ---- the front room: they hang in the light and are not to be touched, so everybody whispers
    const Face L = w.wallAt(b.front, 3, 7.9f);
    for (int r = 0; r < 2; ++r) {
        crate(w.thing(L).of(K::Varnished), L, -2.2f, 2.2f, 1.98f + .78f * (float)r - .14f, 2.02f + .78f * (float)r - .14f, .0f, .07f, kWalnut * 1.6f, 0);
        for (int i = 0; i < 10; ++i)
            violin(w.h.things.at(L.at(-2.0f + .44f * (float)i, 0, 0)), L, -2.0f + .44f * (float)i, 1.24f + .78f * (float)r, .03f,
                varnish[(i * 5 + r) % 6] * w.g.in(.85f, 1.15f), (i + r) % 3 != 2);
    }
    look(w, L, .4f, 1.0f, "Twenty violins, and you may hold one");
    w.person(L, -1.0f, 1.0f, Act::Look, "has saved four years for the third");
    doubleBass(w, w.free(5.4f, 9.4f, kToLeft, U));
    const Face D = w.free(4.2f, 7.6f, kToFront, U);
    desk(w, D, 1.5f, Desk::Boss, false);
    serve(w, D, 0, .85f, NyUse::Shop, 11, "I. Varga, violins");
    w.person(D, 0, -1.3f, Act::Work, "holds a scroll up to one eye", true);
    rug(w, 1.6f, 5.0f, 5.7f, 8.9f, U, Vec3(.30f, .09f, .05f), kNavy * 2);
    painting(w.h, w.wallAt(b.front, 1, 8.9f), 0, 1.3f, 1.1f, 1.3f, Picture::Portrait, kGold);
    pictures(w, w.wallAt(b.front, 1, 7.0f), -.7f, .7f, 1.65f, 5, 66);
    pendant(w.h, w.h.at(3.0f, 5.80f, 7.6f), .8f, .34f, Light::Rings, 74);
    // ---- the back: a small carpet, two stands, chairs along the wall for whoever judges
    rug(w, 1.0f, 4.2f, 12.6f, 15.2f, U, Vec3(.36f, .07f, .06f), kGold * .7f);
    for (int i = 0; i < 2; ++i) {
        const Vec3 p = w.h.at(2.0f + 1.4f * (float)i, U, 13.6f);
        NyPart& q = w.h.things.at(p);
        rod(q.of(K::Enamel), p, p + kUp * 1.05f, .011f, .009f, kBlack * 1.6f, 6);
        for (int k = 0; k < 3; ++k) {
            const float a = 2.1f * (float)k;
            beam(q.of(K::Enamel), p + kUp * .16f, p + Vec3(.24f * std::sin(a), .015f, .24f * std::cos(a)), .008f, kBlack * 1.6f);
        }
        const Vec3 n = normalize(plan.in + kUp * .45f), u = normalize(cross(plan.r, n)) * (cross(plan.r, n).y > 0 ? 1.0f : -1.0f),
                   o = p + kUp * 1.18f;
        for (float s : { -1.0f, 1.0f }) {
            block(q.of(K::Enamel), o + plan.r * (.115f * s), plan.r * .112f, u * .15f, n * .004f, kBlack * 1.6f);
            facing(q.of(K::Plaster), n, o + plan.r * (.115f * s - .10f) - u * .13f + n * .008f,
                o + plan.r * (.115f * s + .10f) - u * .13f + n * .008f, o + plan.r * (.115f * s + .10f) + u * .13f + n * .008f,
                o + plan.r * (.115f * s - .10f) + u * .13f + n * .008f, kPaper);
            for (int l = 0; l < 6; ++l)
                facing(q.of(K::Plaster), n, o + plan.r * (.115f * s - .085f) + u * (.10f - .040f * (float)l) + n * .012f,
                    o + plan.r * (.115f * s + .085f) + u * (.10f - .040f * (float)l) + n * .012f,
                    o + plan.r * (.115f * s + .085f) + u * (.112f - .040f * (float)l) + n * .012f,
                    o + plan.r * (.115f * s - .085f) + u * (.112f - .040f * (float)l) + n * .012f, kSlate);
        }
        w.person(
            w.free(2.0f + 1.4f * (float)i, 14.3f, kToFront, U), 0, 0, Act::Work, i ? "answers the first violin" : "tries the slow part, twice", true);
    }
    piano(w, turnedBack(shifted(w.wallAt(b.back, 0, 1.45f), 0, .72f)), false);
    for (int i = 0; i < 5; ++i) {
        const Face a = shifted(w.wallAt(b.back, 3, 12.4f + .72f * (float)i), 0, .34f);
        if (i == 0) continue;
        chair(w.thing(a), a, Seat::Shell, Vec3(.34f, .07f, .06f));
        if (i == 2) w.person(a, 0, 0, Act::Sit, "listens with both hands on a cane", true);
        if (i == 3) sit(w, a, 0, 0, "A chair in the trying room");
    }
    {
        const Face m = shifted(w.wallAt(b.back, 0, 2.1f), 0, .30f, 1.32f);
        facing(w.thing(m).of(K::Varnished), m.n, m.at(-.07f, 0, .06f), m.at(.07f, 0, .06f), m.at(.03f, .24f, .03f), m.at(-.03f, .24f, .03f), kWalnut * 2);
        w.moves(Mv::Metronome, shifted(m, 0, .072f, .03f), .20f, 1.1f);
    }
    pictures(w, w.wallAt(b.back, 3, 14.0f), -1.8f, 1.8f, 1.8f, 9, 67);
    pendant(w.h, w.h.at(2.7f, 5.80f, 13.8f), .8f, .26f, Light::Globe, 64);
    // ---- below, at the back: the bench under the window, bodies without necks, clamps, shavings
    const Face B = w.wallAt(b.work, 3, 13.8f);
    squareTable(w, shifted(B, 0, .46f), 3.4f, .80f, kPine * 1.1f, 0);
    NyPart& q = w.thing(B);
    for (int i = 0; i < 4; ++i) {
        const Face lie{ B.at(-1.3f + .72f * (float)i, .775f, .22f), B.r, kUp, 0 };
        const Face flatOn{ lie.o, B.r, kUp, 0 };
        Mesh& m = q.of(K::Wood);
        for (int s = 0; s < 2; ++s)
            lathe(m, flatOn.o + B.n * (.10f + .17f * (float)s), { { s ? .085f : .105f, 0 }, { s ? .09f : .11f, .04f }, { 0, .055f } },
                varnish[(i * 2) % 6] * (i == 2 ? 1.7f : 1.1f), 13);
        if (i == 1)
            for (int k = 0; k < 5; ++k) {
                const float a = 1.25f * (float)k;
                const Vec3 p = lie.o + B.n * .18f + (B.r * std::cos(a) + B.n * std::sin(a)) * .13f;
                rod(q.of(K::Brushed), p - kUp * .01f, p + kUp * .12f, .010f, .010f, kSteel, 5);
                beam(q.of(K::Softwood), p + kUp * .10f, p + kUp * .10f - (B.r * std::cos(a) + B.n * std::sin(a)) * .07f, .012f, kPine);
            }
    }
    for (int i = 0; i < 26; ++i) {
        const Vec3 p = B.at(w.g.in(-1.7f, 1.7f), .008f, w.g.in(.9f, 1.8f));
        block(q.of(K::Plaster), p, normalize(B.r + B.n * w.g.in(-2, 2)) * .035f, kUp * .004f, B.n * .008f, kPine * w.g.in(1.1f, 1.4f));
    }
    crate(q.of(K::Varnished), B, -1.7f, 1.7f, 1.20f, 1.24f, .0f, .05f, kWalnut * 1.6f, 0);
    for (int i = 0; i < 16; ++i) {
        const float x = -1.6f + .213f * (float)i, l = .10f + .02f * (float)((i * 3) % 5);
        rod(q.of(K::Brushed), B.at(x, 1.20f - l, .035f), B.at(x, 1.22f, .035f), .004f, .006f, kSteel, 5);
        rod(q.of(K::SignBoard), B.at(x, 1.22f, .035f), B.at(x, 1.34f, .035f), .013f, .011f, i % 3 ? kOak * 1.6f : kRed, 6);
    }
    deskLamp(q, B.at(1.45f, .755f, .30f), B.r * -1.0f, kBottle * 1.6f);
    chair(q, facingTo(B.at(.1f, 0, 1.15f), B.n * -1.0f), Seat::Stool, kLeather);
    w.person(facingTo(B.at(.1f, 0, 1.15f), B.n * -1.0f), 0, 0, Act::Sit, "taps a plate and listens to it", true);
    serve(w, B, -1.0f, 1.2f, NyUse::Work, kFinds, "Find maple as old as the bridge");
    for (int i = 0; i < 9; ++i) {
        const Vec3 p = w.h.at(1.0f + .38f * (float)i, 2.30f, 16.3f);
        beam(w.h.things.at(p).of(K::Brushed), p, p - kUp * .15f, .003f, kSteel);
        violin(w.h.things.at(p), w.free(1.0f + .38f * (float)i, 16.3f, kToFront), 0, 1.55f, 0, varnish[i % 6] * (i % 4 == 1 ? 1.7f : 1.0f), false);
    }
    shelving(w, w.wallAt(b.work, 0, 1.3f), -.85f, .85f, 1.9f, .34f, 5, Stock::Crates, Stock::Jars, kOldWood * 1.5f);
    dish(w, 2.4f, 2.38f, 13.6f, 42, kBottle, .28f);
    // ---- and toward the street the kitchen, given up to varnish: pots, resin, brushes, a cot
    kitchenRange(w, w.wallAt(b.kitchen, 3, 6.9f), 0, kBlack * 2);
    hoodOver(w, w.wallAt(b.kitchen, 3, 6.9f), -.07f, .83f, 2.38f);
    w.moves(Mv::Steam, shifted(w.wallAt(b.kitchen, 3, 6.9f), .38f, .35f, 1.05f), .12f, .6f);
    shelving(w, w.wallAt(b.kitchen, 3, 9.0f), -1.0f, 1.0f, 2.0f, .30f, 5, Stock::Jars, Stock::Bottles, kPine);
    look(w, w.wallAt(b.kitchen, 3, 9.0f), 0, .9f, "Varnish: the recipe is in Hungarian");
    sinkUnit(w, w.wallAt(b.kitchen, 0, 2.4f), -.9f, .9f, kPine);
    squareTable(w, w.free(3.1f, 8.1f, kToFront, kFoot), 1.3f, .80f, kPine, 2);
    for (float z : { 7.4f, 8.8f }) {
        const Face a = w.free(3.1f, z, z < 8 ? kToBack : kToFront, kFoot);
        chair(w.thing(a), a, Seat::Slat, kPine);
        if (z < 8) w.person(a, 0, 0, Act::Sit, "eats soup beside a pot of resin", true);
    }
    bed(w, w.wallAt(b.kitchen, 1, 9.2f), Bed::Cot, Vec3(.30f, .10f, .08f));
    dish(w, 3.1f, 2.38f, 8.1f, 44, kRust * 1.6f, .28f);
}
}}    // namespace pm::kingsin
