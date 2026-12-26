// KingsInBar.cpp - the Gannet, on the corner of Larkin Avenue and Fern Street: a long
// dark room under pressed tin, and beside it a garden with lights strung over it that
// has been the reason to come here since before anyone can say.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kGreenPaint(.035f, .105f, .08f), kWine(.24f, .04f, .045f);

void jukebox(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &o = q.of(K::Wood);
    crate(o, f, -.42f, .42f, 0, .98f, .02f, .56f, kWalnut * 1.6f);
    for (int i = 0; i < 8; ++i) {    // the rounded crown, a lit tube along its edge
        const float a = PI * (float)i / 8.0f, b = PI * (float)(i + 1) / 8.0f;
        const Vec3 p = f.r * (-.42f * std::cos(a)) + kUp * (.98f + .42f * std::sin(a)),
                   e = f.r * (-.42f * std::cos(b)) + kUp * (.98f + .42f * std::sin(b)), n = p + e - kUp * 1.96f;
        facing(o, n, f.o + p + f.n * .02f, f.o + e + f.n * .02f, f.o + e + f.n * .56f, f.o + p + f.n * .56f, kWalnut * 1.6f);
        tri(m, f.n, f.at(0, .98f, .562f), f.o + p * .97f + kUp * .02f + f.n * .562f, f.o + e * .97f + kUp * .02f + f.n * .562f,
            Vec3(.30f, .07f, .05f));
        beam(q.glow, f.o + p * .93f + kUp * .06f + f.n * .58f, f.o + e * .93f + kUp * .06f + f.n * .58f, .020f,
            i % 3 == 0   ? Vec3(1, .35f, .06f)
            : i % 3 == 1 ? Vec3(1, .75f, .12f)
                         : Vec3(.30f, .85f, .35f));
    }
    for (float s : { -1.0f, 1.0f }) crate(q.glow, f, s * .36f - .03f, s * .36f + .03f, .12f, .96f, .56f, .585f, Vec3(1, .42f, .08f), 0);
    for (int i = 0; i < 7; ++i) crate(m, f, -.26f, .26f, .16f + .07f * (float)i, .19f + .07f * (float)i, .56f, .58f, kChrome, 0);
    crate(q.glow, f, -.27f, .27f, .72f, .92f, .56f, .572f, kWarm * .8f, 0);
    for (int i = 0; i < 10; ++i)
        crate(q.of(K::Plaster), f, -.25f + .10f * (float)(i % 5), -.16f + .10f * (float)(i % 5), .74f + .09f * (float)(i / 5),
            .80f + .09f * (float)(i / 5), .572f, .577f, i % 3 ? kPaper : kRed, 0);
    solidOn(w.s, f, -.42f, .42f, 0, 1.38f, 0, .56f);
}
void dartboard(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh& p = q.of(K::Plaster);
    upright(w, f, -.55f, .55f, 1.05f, 2.35f, kSlate * .7f, K::Wood);
    auto ring = [&](float r0, float r1, const Vec3& a, const Vec3& b, float d) {
        for (int i = 0; i < 20; ++i) {
            const float t0 = TWO_PI * ((float)i - .5f) / 20.0f, t1 = TWO_PI * ((float)i + .5f) / 20.0f;
            const Vec3 c = f.at(0, 1.73f, d), u = f.r * std::sin(t0) + kUp * std::cos(t0), v = f.r * std::sin(t1) + kUp * std::cos(t1);
            facing(p, f.n, c + u * r0, c + v * r0, c + v * r1, c + u * r1, i & 1 ? a : b);
        }
    };
    ring(.02f, .17f, kBlack, kPaper, .06f);
    ring(.17f, .185f, kRed, kBottle * 2.0f, .06f);
    ring(.185f, .225f, kBlack, kPaper, .06f);
    ring(.225f, .24f, kRed, kBottle * 2.0f, .06f);
    ring(.24f, .29f, kBlack, kBlack, .06f);
    ball(p, f.at(0, 1.73f, .06f), Vec3(.022f, .022f, .012f), kRed, 3, 8);
    for (int i = 0; i < 3; ++i) {
        const Vec3 a = f.at(-.05f + .07f * (float)i, 1.80f - .05f * (float)i, .06f);
        rod(q.of(K::Bronze), a, a + f.n * .10f - kUp * .01f, .003f, .006f, kBrass, 5);
        ball(p, a + f.n * .13f - kUp * .013f, Vec3(.02f, .02f, .02f), i ? kRed : kSkyBlue, 2, 4);
    }
    for (int i = 0; i < 5; ++i)
        crate(p, f, .34f + .03f * (float)(i % 5), .35f + .03f * (float)(i % 5), 1.3f, 1.42f + .04f * (float)(i % 3), .036f, .038f, kPaper, 0);
}
void poolTable(House& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh &o = q.of(K::Wood), &p = q.of(K::Plaster);
    const float a = 1.10f, b = .62f;    // a bar box: seven feet by three and a half
    crate(o, f, -a - .08f, a + .08f, .58f, .82f, -b - .08f, b + .08f, kWalnut * 1.5f, 0);
    facing(p, kUp, f.at(-a + .05f, .826f, -b + .05f), f.at(a - .05f, .826f, -b + .05f), f.at(a - .05f, .826f, b - .05f),
        f.at(-a + .05f, .826f, b - .05f), Vec3(.05f, .24f, .14f));
    for (float s : { -1.0f, 1.0f }) {
        crate(p, f, -a, a, .82f, .86f, s * b - .05f, s * b + .05f, Vec3(.04f, .19f, .11f), 0);
        crate(p, f, s * a - .05f, s * a + .05f, .82f, .858f, -b + .05f, b - .05f, Vec3(.04f, .19f, .11f), 0);
        crate(o, f, -a - .10f, a + .10f, .80f, .865f, s * (b + .10f) - .05f, s * (b + .10f) + .05f, kWalnut * 1.8f, 0);
        crate(o, f, s * (a + .10f) - .05f, s * (a + .10f) + .05f, .80f, .863f, -b - .05f, b + .05f, kWalnut * 1.8f, 0);
        for (float x : { -a + .12f, a - .12f })
            lathe(o, f.at(x, 0, s * (b - .10f)), { { .10f, 0 }, { .06f, .06f }, { .10f, .35f }, { .11f, .58f } }, kWalnut * 1.3f, 9);
        for (float x : { -a + .02f, 0.0f, a - .02f })
            lathe(q.of(K::Enamel), f.at(x, .862f, s * (b - .01f)), { { 0, .004f }, { .058f, .004f }, { .070f, .008f } }, kBlack, 9);
    }
    static const Vec3 ball_[8] = { { .74f, .72f, .66f }, { .74f, .52f, .05f }, { .05f, .10f, .40f }, { .60f, .06f, .04f }, { .22f, .06f, .26f },
        { .70f, .25f, .04f }, { .04f, .26f, .11f }, { .03f, .03f, .03f } };
    Dice d(411);
    for (int i = 0; i < 9; ++i) ball(p, f.at(d.in(-.85f, .85f), .855f, d.in(-.42f, .42f)), Vec3(.028f, .028f, .028f), ball_[i % 8], 4, 7);
    rod(o, f.at(-.62f, .90f, .20f), f.at(.72f, .875f, -.02f), .013f, .006f, kPine, 6);
    solidOn(w.s, f, -a - .12f, a + .12f, 0, .86f, -b - .12f, b + .12f);
    // The lamp over it: a long green shade on two chains.
    const float y = 2.02f, top = 3.30f;
    for (float x : { -.6f, .6f }) rod(q.of(K::Bronze), f.at(x, y + .14f, 0), f.at(x, top, 0), .006f, .006f, kBrass, 4);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 n = normalize(kUp * .22f + f.n * (.13f * s));
        facing(q.of(K::Metal), n, f.at(-.8f, y, s * .22f), f.at(.8f, y, s * .22f), f.at(.74f, y + .14f, s * .06f), f.at(-.74f, y + .14f, s * .06f),
            kBottle * 1.6f);
        facing(q.of(K::Metal), -n, f.at(-.8f, y - .004f, s * .22f), f.at(.8f, y - .004f, s * .22f), f.at(.74f, y + .13f, s * .06f),
            f.at(-.74f, y + .13f, s * .06f), kCream);
    }
    crate(q.of(K::Metal), f, -.74f, .74f, y + .13f, y + .15f, -.06f, .06f, kBottle * 1.6f, 0);
    for (float x : { -.45f, 0.0f, .45f }) ball(q.glow, f.at(x, y + .05f, 0), Vec3(.045f, .045f, .045f), kWarm, 4, 7);
    w.h.lamp(f.at(0, y - .10f, 0), 60, 6);
}
}

void bar(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Bar);
    const float W = plan.w, G = 7.45f;    // the garden is the corner, u 0 to G
    const int house = w.volume({ G, W, 0, 9.8f, .12f, 18.9f }, K::Brick, kBrickDark, .8f);
    Finish dark = finish(kGreenPaint * 2.2f, 1.25f, kWalnut * 1.25f, Ground::Boards, kOldWood * .75f, kOldWood * .55f);
    dark.ceiling = Vec3(.26f, .20f, .13f);
    dark.dress.crown = .22f;
    Finish wash = finish(kTileWhite * .85f, 1.4f, kBottle * 2.0f, Ground::Checks, kTileWhite * .8f, kSlate);
    wash.dress.dadoSkin = K::Stone;
    wash.grain = .3f;
    Finish cook = finish(kTileWhite * .9f, 0, kSteel, Ground::Tiles, kRust * .9f, Vec3());
    cook.dress.skin = K::Stone;
    const float u0 = G + .30f, u1 = W - .30f, y1 = 3.45f;
    const int room = w.space({ u0, u1, kFoot, y1, .46f, 12.6f }, dark, "The Gannet", .16f, .6f);
    const int kitchen = w.space({ u0, 12.2f, kFoot, 2.9f, 13.0f, 18.5f }, cook, "Kitchen of the Gannet", .2f, .7f);
    const int loo = w.space({ 12.6f, u1, kFoot, 2.7f, 13.0f, 18.5f }, wash, "Washroom of the Gannet", .15f, .8f);
    w.leafed(kitchen, 0, 10.6f, 11.8f, kWalnut * 1.5f, true);
    w.leafed(loo, 0, 13.0f, 14.15f, kWalnut * 1.5f, true);
    w.door(room, 3, 9.0f, 10.4f, 2.3f, kGreenPaint * 1.4f, .12f);    // to the garden
    w.door(kitchen, 3, 16.4f, 17.6f, 2.2f, kGreenPaint * 1.4f, .09f);
    w.glass(room, 3, 2.2f, 4.4f, 1.15f, 2.5f, 3, 2, kGreenPaint * 1.5f);
    w.glass(room, 3, 5.6f, 7.8f, 1.15f, 2.5f, 3, 2, kGreenPaint * 1.5f);
    Front t{ "THE GANNET", kGreenPaint * 1.3f, kGreenPaint, kGold * 1.2f, W - 2.55f, W - 1.25f };
    t.sill = .95f;
    t.pane = "ALES - WHISKEY - SUPPER";
    shopFront(w, house, room, t);
    upstairs(w, house, 3.95f, 2.92f, 2, 4, 1.05f, Head::Arch, kLimeDark, kGreenPaint * 1.5f);
    w.windows(house, 3, 1.4f, 17.6f, 5, 1.0f, 4.8f, 6.4f, 1, 2, kGreenPaint * 1.5f, kLimeDark);
    w.windows(house, 3, 1.4f, 17.6f, 5, 1.0f, 7.7f, 9.2f, 1, 2, kGreenPaint * 1.5f, kLimeDark);
    w.raise();
    blade(w, w.outer(house, 0), 1.5f, 3.95f, 1.0f, .72f, "GANNET", kGreenPaint, kGold * 1.3f);
    neon(w, facingTo(w.h.at(8.8f, 0, .60f), plan.in * -1.0f), 0, 2.02f, .17f, "COLD BEER", 0, Vec3(1, .16f, .08f));

    // ---- the room: a bar down the right, booths and the garden windows on the left
    coffers(w.h, w.h.form(12, 6), { u0 + .3f, u1 - .3f, 0, 0, .8f, 12.3f }, y1 - .01f, 8, 11, .07f, .05f, dark.ceiling * 1.15f, dark.ceiling, true);
    const Face B = w.wallAt(room, 1, 6.6f);
    backBar(w, B, -3.4f, 3.4f, kWalnut * 1.3f);
    const Face C = w.free(u1 - 2.05f, 6.6f, kToLeft, kFoot);    // the front of the bar
    barFront(w, C, -3.7f, 3.7f, kWalnut * 1.7f, Vec3(.20f, .10f, .05f), 7, kWine);
    NyPart& cq = w.thing(C);
    for (int i = 0; i < 5; ++i) {    // beer pumps, mats, a bowl of nuts, glasses left standing
        const float x = -.55f + .26f * (float)i;
        lathe(cq.of(K::Bronze), C.at(x, 1.08f, -.42f), { { .035f, 0 }, { .03f, .16f }, { .02f, .18f } }, kBrass, 7);
        lathe(cq.of(K::SignBoard), C.at(x, 1.26f, -.42f), { { .012f, 0 }, { .026f, .12f }, { .022f, .20f }, { 0, .21f } }, i % 2 ? kRed : kNavy * 2.0f, 7);
    }
    for (int i = 0; i < 6; ++i) {
        const float x = -3.2f + 1.22f * (float)i;
        crate(cq.of(K::Paper), C, x - .05f, x + .05f, 1.08f, 1.086f, -.20f, -.10f, kPaper, 0);
        if (i % 2 == 0) {
            lathe(
                cq.of(K::Metal), C.at(x, 1.086f, -.15f), { { .028f, 0 }, { .040f, .15f }, { .034f, .145f }, { 0, .02f } }, Vec3(.44f, .24f, .05f), 8);
            lathe(cq.of(K::Plaster), C.at(x, 1.20f, -.15f), { { .037f, 0 }, { .040f, .035f }, { 0, .037f } }, kFoam, 8);
        }
    }
    serve(w, C, 1.4f, .95f, NyUse::Shop, 5, "The Gannet");
    sit(w, turnedBack(shifted(C, -2.64f, .55f)), 0, 0, "A stool at the Gannet");
    w.person(C, 0, -1.0f, Act::Work, "pulls a pint", true);
    w.person(C, -2.4f, -1.0f, Act::Work, "dries glasses", true);
    w.person(C, .53f, .62f, Act::Sit, "nurses a whiskey");
    w.person(C, 2.64f, .62f, Act::Sit, "tells it again from the start");
    for (int i = 0; i < 3; ++i) booth(w, w.wallAt(room, 3, 2.1f + 2.15f * (float)i), -.98f, .98f, kWine, kWalnut * 1.6f);
    sit(w, w.free(u0 + .60f, 1.55f, kToBack, kFoot), 0, 0, "The window booth");
    w.person(w.free(u0 + .60f, 3.72f, kToBack, kFoot), 0, 0, Act::Sit, "shares a plate of wings", true);
    w.person(w.free(u0 + .60f, 4.73f, kToFront, kFoot), 0, 0, Act::Sit, "counts on her fingers", true);
    poolTable(w, w.free(10.6f, 10.9f, kToFront, kFoot));
    w.person(w.free(8.95f, 10.5f, kToRight, kFoot), 0, 0, Act::Stand, "lines up the black", true);
    w.person(w.free(12.4f, 11.6f, kToLeft, kFoot), 0, 0, Act::Look, "waits for a turn at the table", true);
    look(w, w.free(10.6f, 10.9f, kToFront, kFoot), -1.5f, .95f, "Seven-foot pool table, a dollar a rack");
    const Face back_ = w.wallAt(room, 2, 15.95f);
    jukebox(w, back_);
    look(w, back_, 0, 1.15f, "The jukebox, all forty-fives");
    w.person(back_, .1f, 1.2f, Act::Dance, "chooses a song and stays to dance");
    dartboard(w, w.wallAt(room, 2, 9.0f));
    nyshop::screen(w.pen(w.wallAt(room, 1, 11.6f, 2.35f)), w.g, 0, 0, .06f, .95f, .56f, kBlack);
    for (int i = 0; i < 4; ++i) bill(w, w.wallAt(room, 3, 10.75f + .5f * (float)i), 0, 1.45f + .12f * (float)(i % 2), .40f, .55f, 40u + (uint32_t)i);
    // A row of framed regulars over the booths, ship lamps, a stuffed bird on a shelf.
    for (int i = 0; i < 3; ++i)
        painting(w.h,
            w.wallAt(room, 3,
                i == 0   ? 1.45f
                : i == 1 ? 4.98f
                         : 8.35f),
            0, 1.55f, .34f, .46f, i == 1 ? Picture::Harbour : Picture::Portrait, kGold * .6f);
    const Face shelf = w.wallAt(room, 2, 12.4f);
    crate(w.thing(shelf).of(K::Varnished), shelf, -.35f, .35f, 2.35f, 2.39f, .0f, .26f, kWalnut * 1.4f, 0);
    ball(w.thing(shelf).of(K::Plaster), shelf.at(0, 2.56f, .13f), Vec3(.17f, .10f, .08f), kFoam, 5, 9);
    ball(w.thing(shelf).of(K::Plaster), shelf.at(.17f, 2.70f, .13f), Vec3(.05f, .05f, .05f), kMustard * 1.1f, 4, 7);
    beam(w.thing(shelf).of(K::Plaster), shelf.at(.19f, 2.69f, .13f), shelf.at(.32f, 2.66f, .13f), .011f, kSteel);
    signOver(w, shelf, 0, 2.25f, .055f, "SULA, 1931", kWalnut, kGold);
    for (float v : { 2.0f, 5.0f, 8.0f }) {
        globe(w, u0 + 2.6f, y1, v, .13f, 34, .75f);
        globe(w, u1 - 2.3f, y1, v + .6f, .11f, v > 4 && v < 6 ? 40.0f : 0, .85f);
    }
    ceilingFan(w, 11.4f, y1, 6.4f, .72f);
    hangCoats(w, w.wallAt(room, 1, 2.0f), -.8f, .8f, 6);
    // ---- the kitchen, steel and a hatch's worth of heat
    kitchenRange(w, w.wallAt(kitchen, 2, 8.4f), 0, kSteel);
    kitchenRange(w, w.wallAt(kitchen, 2, 9.3f), 0, kSteel);
    sinkUnit(w, w.wallAt(kitchen, 1, 16.9f), -.8f, .8f, kSteel);
    fridge(w, w.wallAt(kitchen, 1, 14.3f), 0, kChrome);
    squareTable(w, w.free(9.5f, 15.4f, kToFront, kFoot), 1.7f, .75f, kSteel, 4);
    crates(w, shifted(w.wallAt(kitchen, 0, 8.3f), 0, .2f), 3, kPine, 7);
    hoodOver(w, w.wallAt(kitchen, 2, 9.2f), -.95f, .95f, 2.9f);
    panRack(w, w.wallAt(kitchen, 3, 14.6f), -.9f, .9f);
    shelving(w, w.wallAt(kitchen, 0, 9.4f), -.55f, .55f, 1.9f, .36f, 4, Stock::Cans, Stock::Jars, kSteel, K::Brushed);
    w.person(w.wallAt(kitchen, 2, 8.8f), 0, .95f, Act::Work, "turns the burgers");
    tubes(w, 9.6f, 2.9f, 15.0f, 1.3f, true, 60);
    // ---- the washroom, every inch of it written on
    basin(w, w.wallAt(loo, 1, 14.2f), 0, true);
    stall(w, w.wallOf(loo, 2), w.x(loo, 2, 12.8f), 2, 1.05f, kGreenPaint * 1.8f);
    Mesh& scrawl = w.thing(w.wallAt(loo, 3, 15.4f)).of(K::Plaster);
    static const char* const said[5] = { "CALL MONA", "GO HOME", "THE TIDE KNOWS", "ANDY OWES ME 5", "I WAS HERE TOO" };
    for (int i = 0; i < 5; ++i)
        print(scrawl, w.wallAt(loo, 3, 13.6f + .5f * (float)(i % 3)), .1f * (float)i, 1.55f + .17f * (float)i, .06f + .015f * (float)(i % 2), said[i],
            .008f, i % 2 ? kSlate : kRed);
    globe(w, 15.0f, 2.7f, 15.2f, .10f, 34, .25f);

    // ---- the garden: gravel, trestles under the lights, a counter in a shack
    w.ground(K::Gravel, .15f, G - .02f, .15f, 18.9f, Vec3(.36f, .31f, .24f));
    fence(w, .10f, .12f, G - .02f, .12f, 1.75f, Fence::Boards, kGreenPaint * 2.0f, 4.6f, 6.0f);
    fence(w, .10f, 18.9f, .10f, .12f, 1.95f, Fence::Boards, kGreenPaint * 2.0f);
    fence(w, G - .02f, 18.85f, .10f, 18.85f, 1.95f, Fence::Boards, kGreenPaint * 2.0f, .5f, 1.9f);
    for (int i = 0; i < 3; ++i) picnic(w, 2.15f, 3.3f + 3.1f * (float)i, kToFront, kPine * .9f);
    sit(w, w.free(2.15f, 2.62f, kToBack), 0, 0, "Under the lights at the Gannet");
    w.person(w.free(1.7f, 5.72f, kToBack), 0, 0, Act::Sit, "argues about baseball", true);
    w.person(w.free(2.5f, 7.08f, kToFront), 0, 0, Act::Sit, "has stopped listening", true);
    w.person(w.free(1.9f, 8.82f, kToBack), 0, 0, Act::Sit, "keeps a table for six", true);
    const Face S = w.free(1.7f, 15.7f, kToFront);    // the shack
    buffet(w, S, -1.35f, 1.35f, 1.05f, .5f, K::Softwood, kMustard * .8f, kPine, 4);
    NyPart& sq = w.thing(S);
    for (float x : { -1.4f, 1.4f })
        for (float d : { .05f, -1.8f }) beam(sq.of(K::Planks), S.at(x, 0, d), S.at(x, 2.5f, d), .05f, kOldWood);
    for (int i = 0; i < 12; ++i)
        for (float s : { 1.0f, -1.0f }) {
            const float a = -1.6f + 3.2f * (float)i / 12.0f, b = a + 3.2f / 12.0f;
            facing(sq.of(K::Metal), normalize(kUp + S.n * .15f) * s, S.at(a, 2.42f + .004f * s, .35f), S.at(b, 2.42f + .004f * s, .35f),
                S.at(b, 2.72f + .004f * s, -2.0f), S.at(a, 2.72f + .004f * s, -2.0f), kRust * (i & 1 ? 1.5f : 1.1f) * (s > 0 ? 1.0f : .6f));
        }
    nyshop::menuBoard(w.pen(shifted(S, -.5f, -1.78f)), w.g, 0, 1.75f, 1.3f, .8f, "GARDEN BAR", kSlate, kPaper);
    shelving(w, shifted(S, .85f, -1.9f), -.55f, .55f, 1.9f, .28f, 4, Stock::Bottles, Stock::Bottles, kOldWood);
    w.person(S, 0, -1.0f, Act::Work, "opens bottles in the garden shack", true);
    w.person(S, .4f, .75f, Act::Stand, "orders for the whole table");
    w.s.out.lamps.push_back({ S.at(0, 2.25f, -.6f), kWarm, 45, 7, 76, 30 });
    for (int i = 0; i < 4; ++i)
        stringLights(
            w, { .1f, 3.0f, 1.6f + 3.5f * (float)i }, { G + .0f, 3.7f, 3.3f + 3.5f * (float)i }, .35f, 11, i % 2 ? Vec3(1.0f, .62f, .30f) : kWarm);
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = w.h.at(.1f, 0, 1.6f + 3.5f * (float)i);
        beam(w.h.form(.1f, 1.6f + 3.5f * (float)i).of(K::Planks), p, p + kUp * 3.05f, .045f, kOldWood);
    }
    barrel(w, w.free(5.3f, 11.6f, kToFront), .30f, .92f, kOldWood * 1.2f);
    lathe(w.thing(w.free(5.3f, 11.6f, kToFront)).of(K::Softwood), w.h.at(5.3f, .92f, 11.6f), { { .46f, 0 }, { .46f, .04f }, { 0, .04f } }, kPine, 16);
    barrel(w, w.free(6.1f, 14.9f, kToFront), .30f, .92f, kOldWood * 1.2f);
    w.person(w.free(5.3f, 10.9f, kToBack), 0, 0, Act::Stand, "leans on a barrel", true);
    w.person(w.free(5.9f, 12.0f, kToLeft), 0, 0, Act::Stand, "laughs louder than the joke", true);
    // The wall of the house has been a picture since a painter could not pay: a gannet, diving.
    const Face M = w.outer(house, 3);
    const float mx = w.on(house, 3, 13.4f);
    Mesh& paint = w.h.form(G, 13).of(K::Plaster);
    for (int i = 0; i < 8; ++i)
        panel(paint, M, mx - 2.4f, mx + 2.4f, .5f + .40f * (float)i, .5f + .40f * (float)(i + 1), .012f,
            lerp(Vec3(.03f, .12f, .17f), Vec3(.34f, .48f, .52f), (float)i / 7.0f));
    auto shape = [&](std::initializer_list<std::pair<float, float>> p, const Vec3& c, float d) {
        const auto* q = p.begin();
        for (size_t i = 1; i + 1 < p.size(); ++i)
            tri(paint, M.n, M.at(mx + q[0].first, q[0].second, d), M.at(mx + q[i].first, q[i].second, d),
                M.at(mx + q[i + 1].first, q[i + 1].second, d), c);
    };
    shape({ { -.10f, 1.05f }, { .16f, 1.45f }, { .26f, 2.35f }, { .0f, 2.95f }, { -.22f, 2.30f }, { -.20f, 1.45f } }, kFoam, .020f);
    shape({ { .20f, 2.10f }, { 1.05f, 2.95f }, { 1.75f, 3.45f }, { .95f, 3.25f }, { .10f, 2.62f } }, kFoam, .018f);
    shape({ { -.16f, 2.10f }, { -.05f, 2.62f }, { -.75f, 3.30f }, { -1.50f, 3.50f }, { -.85f, 2.92f } }, kFoam * .92f, .014f);
    shape({ { 1.05f, 2.95f }, { 1.75f, 3.45f }, { .95f, 3.25f } }, kBlack, .024f);
    shape({ { -.75f, 3.30f }, { -1.50f, 3.50f }, { -.85f, 2.92f } }, kBlack, .024f);
    shape({ { -.10f, 1.05f }, { .16f, 1.45f }, { .02f, 1.62f }, { -.20f, 1.45f } }, kMustard * 1.2f, .024f);
    shape({ { -.04f, .72f }, { .06f, 1.22f }, { -.13f, 1.22f } }, kSteel, .026f);
    for (int i = 0; i < 9; ++i) {
        const float a = PI * (float)i / 8.0f, r = .65f + .12f * (float)(i % 2);
        shape({ { r * std::cos(a) - .05f, .55f + .35f * r * std::sin(a) }, { r * std::cos(a) + .05f, .55f + .35f * r * std::sin(a) },
                  { 1.35f * r * std::cos(a), .60f + .75f * r * std::sin(a) } },
            kFoam, .022f);
    }
    look(w, shifted(M, mx), 0, 2.0f, "The gannet, painted for a tab of 212 dollars");
    bulkhead(w, M, w.on(house, 3, 8.6f), 2.75f, 40);
    bulkhead(w, M, w.on(house, 3, 13.4f), 3.95f, 45);
    dustbins(w, w.free(5.2f, 18.65f, kToFront), 3);
    for (float v : { 2.0f, 6.6f }) {
        w.s.box(w.h.form(G, v).of(K::Planks), G - .55f, G - .06f, 0, .45f, v - .9f, v + .9f, kOldWood);
        w.s.solid(G - .55f, G - .06f, 0, .45f, v - .9f, v + .9f);
        for (int i = 0; i < 4; ++i) shrub(w, G - .30f, v - .66f + .44f * (float)i, .24f, 1.35f, i % 2 ? kHedge : kLeaf);
    }
    w.label("The Gannet", 12, 6);
}
}}    // namespace pm::kingsin
