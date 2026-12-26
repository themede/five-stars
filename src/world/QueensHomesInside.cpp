// QueensHomesInside.cpp - number 7 Orchard Road with its door open: a porch, a hall
// with the stairs in it, the front room kept under plastic, the kitchen everybody
// lives in, two bedrooms and a bath over them, and a cellar nobody may see.
#include "NyCivicThings.h"
#include "QueensHomesKit.h"

namespace pm {
namespace nyciv {
namespace {
using namespace nymesh;
constexpr float kDown = .36f, kUpper = 3.24f;             // the two floors
const Vec3 kGoldCloth(.50f, .36f, .11f), kAvocado(.28f, .34f, .12f), kRoseWall(.60f, .44f, .42f), kFormica(.62f, .56f, .40f),
    kMaple(.42f, .25f, .12f);

void wallCupboard(Works& w, const Face& f, float x0, float x1, float y0, float y1, float deep, const Vec3& col, int doors) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, .2f));
    Mesh &m = q.of(K::Wood), &c = q.of(K::Metal);
    bar(m, f, x0, x1, y0, y1, 0, deep, col);
    for (int i = 0; i < doors; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)doors) + .02f, b = lerpf(x0, x1, (float)(i + 1) / (float)doors) - .02f;
        bar(m, f, a, b, y0 + .02f, y1 - .02f, deep, deep + .018f, col * 1.12f);
        ball(c, f.at(i & 1 ? a + .05f : b - .05f, .5f * (y0 + y1), deep + .03f), Vec3(.014f, .014f, .014f), kBrass, 3, 5);
    }
}
void drawers(Works& w, const Face& f, float x0, float x1, float high, float deep, int rows, const Vec3& col) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, .2f));
    Mesh &m = q.of(K::Wood), &c = q.of(K::Metal);
    bar(m, f, x0, x1, .06f, high, 0, deep, col);
    bar(m, f, x0 - .03f, x1 + .03f, high, high + .03f, 0, deep + .03f, col * 1.2f);
    for (int i = 0; i < rows; ++i) {
        const float a = lerpf(.08f, high, (float)i / (float)rows) + .015f, b = lerpf(.08f, high, (float)(i + 1) / (float)rows) - .015f;
        bar(m, f, x0 + .03f, x1 - .03f, a, b, deep, deep + .015f, col * 1.1f);
        for (float s : { .25f, .75f }) bar(c, f, lerpf(x0, x1, s) - .05f, lerpf(x0, x1, s) + .05f, .5f * (a + b) - .008f, .5f * (a + b) + .008f,
            deep + .015f, deep + .03f, kBrass);
    }
    solidOn(w.s, f, x0, x1, 0, high, 0, deep, Surface::Wood);
}
// The sofa nobody has ever touched: brocade, and over it clear plastic that shows as
// folds, seams and a shine along every edge.
void underPlastic(Works& w, const Face& f, float wide) {
    sofa(w, f, wide, kGoldCloth);
    Mesh& c = w.thing(f).of(K::Metal);
    const float a = .5f * wide;
    const Vec3 shine(.62f, .60f, .52f);
    for (float x = -a + .30f; x < a - .2f; x += .29f) {
        block(c, f.at(x, .463f, .08f), f.r * .012f, kUp * .004f, f.n * .28f, shine);
        block(c, f.at(x + .13f, .70f, -.205f), f.r * .010f, kUp * .15f - f.n * .03f, f.n * .004f, shine);
    }
    for (float e : { -1.0f, 1.0f }) { bar(c, f, std::min(e * a, e * (a - .17f)), std::max(e * a, e * (a - .17f)), .602f, .612f, -.40f, .40f, shine); }
    bar(c, f, -a + .18f, a - .18f, .30f, .315f, .42f, .428f, shine);
}
Face raised(Face f) { f.o.y += .02f; return f; }                          // on the cushion, not in it
void hangCoat(Works& w, const Face& f, float x) {
    NyPart& q = w.h.things.at(f.at(x, 0, .1f));
    bar(q.of(K::Softwood), f, x - .45f, x + .45f, 1.62f, 1.72f, 0, .03f, kMaple);
    const Vec3 col[3] = { kNavy * 1.6f, Vec3(.34f, .24f, .13f), kRed * .7f };
    for (int i = 0; i < 3; ++i) {
        const float c = x - .30f + .30f * (float)i;
        rod(q.of(K::Bronze), f.at(c, 1.66f, .03f), f.at(c, 1.70f, .11f), .010f, .012f, kBrass, 5);
        block(q.of(K::Plaster), f.at(c, 1.18f, .09f), f.r * .12f, kUp * .46f, f.n * .05f, col[i]);
        ball(q.of(K::Plaster), f.at(c, 1.62f, .09f), Vec3(.11f, .07f, .06f), col[i] * 1.1f, 3, 6);
    }
}
void outsideDoor(Works& w, int space, int wall, float a, float b) {      // standing open on its hinge, a storm door against the wall
    const Face f = w.wallOf(space, wall);
    const float x = std::max(w.x(space, wall, a), w.x(space, wall, b)) - .04f;
    NyPart& q = w.h.things.at(f.at(x, 0, .5f));
    crate(q.of(K::Wood), f, x - .045f, x, .01f, 2.18f, .03f, 1.06f, Vec3(.30f, .05f, .04f), 0);
    ball(q.of(K::Bronze), f.at(x - .07f, 1.0f, .98f), Vec3(.03f, .03f, .03f), kBrass, 4, 7);
}

void rooms(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 4177, 34.0f, 48.0f);
    const Vec3 boards(.60f, .56f, .40f), white(.70f, .69f, .65f);
    const int house = w.volume({ .75f, 11.0f, 0, 6.0f, 5.2f, 16.2f }, K::Wood, boards, 0, false);
    w.base(house, K::Brick, kBrick, .36f);
    Finish hallway = finish(kCream * .95f, .95f, kMaple * .9f, Ground::Checks, Vec3(.56f, .53f, .46f), Vec3(.20f, .07f, .05f));
    hallway.grain = .30f;
    Finish parlour = finish(Vec3(.50f, .52f, .40f), 0, kMaple, Ground::Carpet, Vec3(.26f, .29f, .15f), Vec3());
    Finish kitchen = finish(Vec3(.62f, .56f, .36f), 1.1f, kFormica * 1.1f, Ground::Checks, Vec3(.58f, .55f, .47f), Vec3(.42f, .30f, .15f));
    kitchen.grain = .32f;
    Finish front = finish(kRoseWall, 0, kMaple, Ground::Boards, kMaple * 1.1f, kMaple * .85f);
    Finish back = finish(Vec3(.30f, .42f, .54f), 0, kMaple, Ground::Boards, kMaple * 1.1f, kMaple * .85f);
    Finish wash = finish(kTileWhite * .95f, 1.35f, Vec3(.66f, .40f, .44f), Ground::Checks, kTileWhite, Vec3(.60f, .34f, .38f));
    wash.grain = .15f; wash.dress.dadoSkin = K::Stone;
    const Box3 well{ 2.25f, 3.35f, 2.9f, 3.3f, 7.3f, 11.46f };
    const int hall = w.space({ .95f, 3.35f, kDown, 2.96f, 5.4f, 13.0f }, hallway, "Hall, 7 Orchard Road", .24f, .6f);
    const int living = w.space({ 3.55f, 10.8f, kDown, 2.96f, 5.4f, 10.6f }, parlour, "Front room", .26f, .65f);
    const int kitch = w.space({ 3.55f, 10.8f, kDown, 2.96f, 10.8f, 16.0f }, kitchen, "Kitchen", .28f, .6f);
    const int landing = w.space({ .95f, 3.35f, kUpper, 5.72f, 5.4f, 13.0f }, hallway, "Landing", .22f, .65f);
    const int bedA = w.space({ 3.55f, 10.8f, kUpper, 5.72f, 5.4f, 10.4f }, front, "Front bedroom", .26f, .7f);
    const int bedB = w.space({ 3.55f, 10.8f, kUpper, 5.72f, 10.6f, 16.0f }, back, "Back bedroom", .26f, .7f);
    const int bath = w.space({ .95f, 3.35f, kUpper, 5.72f, 13.2f, 16.0f }, wash, "Bathroom", .24f, .7f);
    w.at(landing).f.ground = Ground::Boards; w.at(landing).f.fa = kMaple * 1.1f; w.at(landing).f.fb = kMaple * .9f; w.at(landing).f.grain = .18f;
    w.carve(well);
    w.at(hall).above.push_back(well);
    w.at(landing).holes.push_back(well);
    const Vec3 wood = kMaple * 1.15f;
    w.door(hall, 0, 1.05f, 2.15f, 2.25f, white, .12f);
    w.door(hall, 1, 5.75f, 6.95f, 2.2f, wood);
    w.leafed(kitch, 3, 11.75f, 12.85f, wood, true);
    w.door(living, 2, 8.7f, 10.1f, 2.25f, wood);
    w.door(kitch, 2, 6.45f, 7.60f, 2.25f, white);
    w.leafed(bedA, 3, 5.70f, 6.80f, wood);
    w.leafed(bedB, 3, 11.75f, 12.85f, wood, true);
    w.door(landing, 2, 1.05f, 2.15f, 2.2f, wood);
    const Vec3 frame = white;
    w.window(house, 0, 4.2f, 5.4f, .98f, 2.55f, 2, 2, frame, white);
    w.window(house, 0, 7.1f, 9.9f, .98f, 2.55f, 4, 2, frame, white);
    w.windows(house, 0, 3.9f, 10.4f, 3, 1.15f, 3.95f, 5.35f, 2, 2, frame, white);
    w.window(house, 0, 1.45f, 2.55f, 3.95f, 5.35f, 2, 2, frame, white);
    w.window(house, 1, 7.2f, 8.5f, 1.0f, 2.5f, 2, 2, frame, white);
    w.window(house, 1, 13.7f, 14.9f, 1.4f, 2.5f, 2, 2, frame, white);
    w.window(house, 1, 7.4f, 8.6f, 3.95f, 5.35f, 2, 2, frame, white);
    w.window(house, 1, 12.6f, 13.8f, 3.95f, 5.35f, 2, 2, frame, white);
    w.window(house, 2, 8.6f, 10.1f, 1.45f, 2.5f, 3, 2, frame, white);
    w.windows(house, 2, 4.2f, 10.4f, 2, 1.2f, 3.95f, 5.35f, 2, 2, frame, white);
    w.window(house, 3, 14.2f, 15.0f, 4.70f, 5.42f, 1, 2, frame, white);
    w.raise();
    outsideDoor(w, hall, 0, 1.05f, 2.15f);

    // ---- the stairs: sixteen steps along the wall, a runner up the middle ----
    const float going = 4.16f / 16;
    {
        NyPart& q = w.h.form(2.8f, 9.4f);
        flight(w.h, q.of(K::Softwood), w.stand(2.80f, kDown, 7.3f, kToBack), 1.10f, kUpper - kDown, 16, going, 0, kMaple, kLinen * .9f);
        Mesh& c = q.of(K::Plaster);
        for (int i = 0; i < 16; ++i) { const float y = kDown + .18f * (float)(i + 1), v = 7.3f + going * (float)i;
            flat(w.h, c, 2.50f, 3.10f, v + .01f, v + going - .01f, y + .012f, true, Vec3(.30f, .06f, .06f)); }
        railing(w.h, w.h.at(2.27f, kDown + .18f, 7.36f), w.h.at(2.27f, kUpper, 11.40f), .9f, Rail::Iron, false);
        railing(w.h, w.h.at(2.22f, kUpper, 7.28f), w.h.at(2.22f, kUpper, 11.40f), .95f, Rail::Iron);
        railing(w.h, w.h.at(2.22f, kUpper, 7.24f), w.h.at(3.33f, kUpper, 7.24f), .95f, Rail::Iron);
        // The edge of the floor all round the hole.
        Mesh& m = q.of(K::Plaster);
        const Plan& p = w.s.plan;
        auto lip = [&](const Vec3& o, float u0, float v0, float u1, float v1) { facing(m, o, p.at(u0, 2.96f, v0), p.at(u1, 2.96f, v1),
            p.at(u1, kUpper, v1), p.at(u0, kUpper, v0), kWhitewash); };
        lip(p.in, 2.25f, 7.3f, 3.35f, 7.3f); lip(-p.in, 2.25f, 11.46f, 3.35f, 11.46f); lip(p.r, 2.25f, 7.3f, 2.25f, 11.46f);
        lip(-p.r, 3.35f, 7.3f, 3.35f, 11.46f);
    }
    // ---- hall ----
    {
        const Face left = w.wallOf(hall, 3), end = w.wallOf(hall, 2);
        const float x = w.x(hall, 2, 1.62f);
        NyPart& q = w.h.things.at(end.at(x, 0, .1f));                     // the cellar door, painted shut, a bolt on the hall side
        bar(q.of(K::Wood), end, x - .50f, x + .50f, .0f, 2.10f, 0, .035f, wood);
        bar(q.of(K::Wood), end, x - .42f, x + .42f, .02f, 2.02f, .035f, .06f, white * .9f);
        for (float y : { .55f, 1.5f }) bar(q.of(K::Wood), end, x - .30f, x + .30f, y - .32f, y + .32f, .06f, .07f, white);
        bar(q.of(K::Ironwork), end, x + .10f, x + .46f, 1.32f, 1.37f, .06f, .10f, kIron);
        look(w, end, x, .75f, "The cellar door: bolted, and painted over");
        for (int i = 0; i < 6; ++i) painting(w.h, left, w.x(hall, 3, 7.6f + .62f * (float)i), 1.25f + .16f * (float)(i % 2), .34f, .42f,
            i % 2 ? Picture::Portrait : Picture::Fields, i % 3 ? kBrass * .8f : kWalnut);
        look(w, left, w.x(hall, 3, 9.2f), .70f, "Six weddings, one of them in uniform");
        hangCoat(w, left, w.x(hall, 3, 12.3f));
        globe(w, 1.6f, 2.96f, 8.0f, .14f, 70, .35f);
    }
    // ---- the front room ----
    {
        const Face right = w.wallOf(living, 1), rear = w.wallOf(living, 2), side = w.wallOf(living, 3), street = w.wallOf(living, 0);
        Face s = shifted(rear, w.x(living, 2, 6.3f), .52f);
        underPlastic(w, s, 2.25f);
        for (float e : { -.6f, .1f, .7f }) sit(w, raised(s), e, .10f, "Sit on the sofa. It squeaks");
        painting(w.h, rear, w.x(living, 2, 6.3f), 1.35f, 1.5f, .85f, Picture::Harbour, kGold);
        Face a = w.stand(4.6f, kDown, 7.6f, kToRight);
        underPlastic(w, a, .95f);
        sit(w, raised(a), 0, .10f, "Sit in the armchair");
        rug(w, 4.4f, 8.2f, 6.8f, 9.3f, kDown, Vec3(.34f, .07f, .06f), kGoldCloth * .8f);
        Face t = w.stand(6.3f, kDown, 8.35f, kToFront);                    // a low table with a glass top, a dish of almonds, a doily
        NyPart& q = w.thing(t);
        crate(q.of(K::Softwood), t, -.55f, .55f, .36f, .40f, -.28f, .28f, kMaple, 0);
        for (float x : { -.5f, .5f }) for (float d : { -.23f, .23f }) beam(q.of(K::Softwood), t.at(x, 0, d), t.at(x, .36f, d), .022f, kMaple);
        lathe(q.of(K::Linen), t.at(0, .402f, 0), { { .20f, 0 }, { 0, .003f } }, kLinen, 12);
        lathe(q.of(K::Metal), t.at(0, .406f, 0), { { .06f, 0 }, { .13f, .05f }, { 0, .04f } }, Vec3(.52f, .30f, .12f), 10);
        // The television in its cabinet, a clock and a madonna on it, facing the sofa.
        Face v = shifted(street, w.x(living, 0, 6.25f), .02f);
        NyPart& tv = w.h.things.at(v.at(0, 0, .3f));
        crate(tv.of(K::Softwood), v, -.62f, .62f, .12f, .92f, .02f, .50f, kMaple, 0);
        for (float x : { -.55f, .55f }) beam(tv.of(K::Softwood), v.at(x, 0, .42f), v.at(x, .12f, .42f), .025f, kMaple);
        panel(tv.glow, v, -.50f, .16f, .28f, .82f, .505f, Vec3(.20f, .30f, .42f));
        for (int i = 0; i < 4; ++i) panel(tv.glow, v, -.46f + .14f * (float)i, -.36f + .14f * (float)i, .34f, .48f + .08f * (float)((i * 3) % 4),
            .512f, Vec3(.46f, .34f, .24f));
        for (float y : { .68f, .50f }) rod(tv.of(K::Bronze), v.at(.38f, y, .50f), v.at(.38f, y, .53f), .05f, .045f, kBrass, 8);
        for (float e : { -1.0f, 1.0f }) rod(tv.of(K::Chrome), v.at(.02f, .92f, .25f), v.at(.02f + e * .32f, 1.5f, .22f), .006f, .004f, kChrome, 4);
        lathe(tv.of(K::Plaster), v.at(-.42f, .92f, .25f), { { .06f, 0 }, { .05f, .12f }, { .055f, .18f }, { .02f, .25f }, { 0, .27f } },
            Vec3(.24f, .36f, .58f), 7);
        solidOn(w.s, v, -.62f, .62f, 0, .92f, .02f, .50f);
        look(w, v, 0, 1.0f, "The television: a quiz, in black and white");
        // China in a glazed cabinet, a lamp with fringe, curtains to the floor.
        const float cx = w.x(living, 1, 9.75f);
        NyPart& c = w.h.things.at(right.at(cx, 0, .2f));
        bar(c.of(K::Softwood), right, cx - .5f, cx + .5f, .0f, .85f, 0, .38f, kMaple);
        bar(c.of(K::Softwood), right, cx - .48f, cx + .48f, .85f, 2.05f, 0, .05f, kMaple * .7f);
        for (float x : { -.48f, .45f }) bar(c.of(K::Softwood), right, cx + x, cx + x + .03f, .85f, 2.05f, .05f, .30f, kMaple);
        for (int i = 0; i < 4; ++i) {
            const float y = .87f + .38f * (float)i;
            bar(c.of(K::Softwood), right, cx - .48f, cx + .48f, y - .02f, y, .05f, .30f, kMaple, 0);
            if (i < 3) for (int j = 0; j < 4; ++j) { const float x = cx - .34f + .23f * (float)j;
                if (i % 2) rod(c.of(K::Linen), right.at(x, y + .12f, .09f), right.at(x, y + .12f, .105f), .10f, .10f, j & 1 ? kLinen : Vec3(.30f,
                .42f, .60f), 10); else lathe(c.of(K::Plaster), right.at(x, y, .18f), { { .03f, 0 }, { .06f, .06f }, { .055f, .07f },
                { .02f, .02f } }, kLinen, 8); }
        }
        solidOn(w.s, right, cx - .5f, cx + .5f, 0, 2.05f, 0, .38f);
        look(w, right, cx, 1.0f, "The good china. It has come out twice");
        const Vec3 lampAt = w.h.at(3.95f, kDown, 9.9f);
        NyPart& l = w.h.things.at(lampAt);
        lathe(l.of(K::Bronze), lampAt, { { .16f, 0 }, { .15f, .03f }, { .02f, .06f }, { .02f, 1.35f } }, kBrass, 8);
        lathe(l.glow, lampAt, { { .28f, 1.30f }, { .16f, 1.62f } }, Vec3(.80f, .56f, .30f), 12);
        w.h.lamp(lampAt + kUp * 1.75f, 75, 9);
        (void)side;
        for (float g : { 4.8f, 8.5f }) { const float hw = g < 5 ? .78f : 1.62f, x = w.x(living, 0, g);
            Mesh& m = w.h.things.at(street.at(x, 0, .1f)).of(K::Velvet); for (float e : { -1.0f, 1.0f }) curtain(m, street, x + e * hw - .20f,
            x + e * hw + .20f, .06f, 2.32f, .10f, .04f, .9f, kGoldCloth * 1.1f, true); }
        globe(w, 7.3f, 2.96f, 7.9f, .17f, 95, .35f);
    }
    // ---- the kitchen ----
    {
        const Face right = w.wallOf(kitch, 1), yard = w.wallOf(kitch, 2), inner_ = w.wallOf(kitch, 0);
        const float a = w.x(kitch, 2, 7.95f), b = w.x(kitch, 2, 10.75f), x0 = std::min(a, b), x1 = std::max(a, b);
        NyPart& q = w.h.things.at(yard.at(.5f * (x0 + x1), 0, .3f));
        Mesh &wd = q.of(K::Wood), &mt = q.of(K::Metal), &pl = q.of(K::Plaster);
        bar(wd, yard, x0, x1, .08f, .86f, 0, .56f, kAvocado * 1.2f);       // sink under the window
        bar(pl, yard, x0 - .01f, x1 + .01f, .86f, .90f, 0, .60f, kFormica);
        for (int i = 0; i < 5; ++i) { const float p0 = lerpf(x0, x1, (float)i / 5) + .02f, p1 = lerpf(x0, x1, (float)(i + 1) / 5) - .02f;
            bar(wd, yard, p0, p1, .12f, .82f, .56f, .575f, kAvocado * 1.4f); bar(mt, yard, p0 + .06f, p0 + .16f, .74f, .755f, .575f, .59f, kChrome); }
        const float sx = .5f * (x0 + x1);
        bar(pl, yard, sx - .38f, sx + .38f, .90f, .925f, .08f, .52f, kTileWhite);
        panel(mt, { yard.at(0, .927f, 0), yard.r, kUp, 0 }, sx - .32f, sx + .32f, 0, .001f, 0, kSteel);
        rod(mt, yard.at(sx, .92f, .10f), yard.at(sx, 1.16f, .10f), .014f, .014f, kChrome, 6);
        rod(mt, yard.at(sx, 1.16f, .10f), yard.at(sx, 1.12f, .30f), .012f, .012f, kChrome, 6);
        for (int i = 0; i < 4; ++i) lathe(pl, yard.at(x0 + .16f + .15f * (float)i, .90f, .16f), { { .055f, 0 }, { .055f, .22f - .03f * (float)i },
            { .02f, .24f - .03f * (float)i }, { 0, .27f - .03f * (float)i } }, i & 1 ? kRed : kFormica * 1.1f, 8);
        solidOn(w.s, yard, x0, x1, 0, .90f, 0, .58f);
        // Stove and refrigerator along the drive's wall, cupboards over them.
        const float st = w.x(kitch, 1, 12.75f), fr = w.x(kitch, 1, 11.55f);
        NyPart& s = w.h.things.at(right.at(st, 0, .3f));
        bar(s.of(K::Plaster), right, st - .38f, st + .38f, .06f, .90f, 0, .62f, kTileWhite);
        bar(s.of(K::Plaster), right, st - .38f, st + .38f, .90f, 1.12f, 0, .07f, kTileWhite);
        bar(s.of(K::Enamel), right, st - .28f, st + .28f, .30f, .66f, .62f, .64f, kBlack);
        bar(s.of(K::Chrome), right, st - .30f, st + .30f, .72f, .745f, .64f, .67f, kChrome);
        for (float x : { -.18f, .18f }) for (float d : { .20f, .46f }) rod(s.of(K::Metal), right.at(st + x, .90f, d), right.at(st + x, .912f, d),
            .095f, .09f, kBlack, 9);
        for (int i = 0; i < 4; ++i) rod(s.of(K::Metal), right.at(st - .27f + .18f * (float)i, .82f, .62f), right.at(st - .27f + .18f * (float)i,
            .82f, .65f), .025f, .022f, kBlack, 7);
        // sauce, since the morning
        lathe(s.of(K::Enamel), right.at(st - .18f, .912f, .46f), { { .13f, 0 }, { .14f, .17f }, { .015f, .20f }, { .025f, .23f }, { 0, .24f } }, kRed,
            10);
        solidOn(w.s, right, st - .38f, st + .38f, 0, .90f, 0, .62f, Surface::Metal);
        look(w, right, st, 1.15f, "Sunday sauce. It went on at seven");
        NyPart& f = w.h.things.at(right.at(fr, 0, .3f));
        const size_t from = f.of(K::Plaster).verts.size();
        crate(f.of(K::Plaster), right, fr - .38f, fr + .38f, .06f, 1.62f, .02f, .66f, kAvocado * 1.6f, 0);
        smooth(f.of(K::Plaster), from, .9f);
        bar(f.of(K::Chrome), right, fr - .32f, fr - .29f, .60f, 1.10f, .66f, .71f, kChrome); bar(f.of(K::Chrome), right, fr - .37f, fr + .37f, 1.17f,
            1.185f, .66f, .664f, kBlack);
        for (int i = 0; i < 6; ++i) bar(f.of(K::Plaster), right, fr - .16f + .13f * (float)(i % 3), fr - .06f + .13f * (float)(i % 3),
            .82f + .42f * (float)(i / 3), .94f + .42f * (float)(i / 3), .66f, .666f, i & 1 ? kPaper : Vec3(.60f, .44f, .16f));
        solidOn(w.s, right, fr - .38f, fr + .38f, 0, 1.62f, 0, .66f, Surface::Metal);
        wallCupboard(w, right, st - .40f, st + .40f, 1.62f, 2.32f, .32f, kAvocado * 1.3f, 2);
        // The table where everything happens.
        const Vec3 foot = w.h.at(5.9f, kDown, 13.6f);
        NyPart& t = w.h.things.at(foot);
        lathe(t.of(K::Chrome), foot, { { .32f, 0 }, { .30f, .03f }, { .05f, .07f }, { .05f, .70f } }, kChrome, 10);
        lathe(t.of(K::Plaster), foot, { { .72f, .70f }, { .74f, .72f }, { .74f, .745f }, { 0, .75f } }, kFormica, 18);
        lathe(t.of(K::Plaster), foot + kUp * .752f, { { .10f, 0 }, { .19f, .08f }, { 0, .06f } }, Vec3(.30f, .42f, .56f), 10);
        for (int i = 0; i < 5; ++i) ball(t.of(K::Plaster), foot + Vec3(std::sin(1.26f * (float)i), 0,
            std::cos(1.26f * (float)i)) * .09f + kUp * .85f, Vec3(.05f, .05f, .05f), i % 2 ? Vec3(.66f, .34f, .05f) : Vec3(.50f, .07f, .04f), 3, 6);
        w.s.solid(5.35f, 6.45f, 0, 1.10f, 13.05f, 14.15f, Surface::Wood);
        for (int i = 0; i < 4; ++i) {
            const float g = HALF_PI * (float)i + .3f;
            const Face c = w.stand(5.9f + 1.02f * std::sin(g), kDown, 13.6f - 1.02f * std::cos(g), g + PI);
            chair(w.thing(c), c, Seat::Slat, Vec3(.46f, .08f, .06f));
            if (i % 2 == 0) sit(w, c, 0, 0, "Sit down and eat something");
        }
        const float ph = w.x(kitch, 0, 7.6f);                             // the telephone, its cord as long as the room
        NyPart& p = w.h.things.at(inner_.at(ph, 0, .1f));
        bar(p.of(K::Plaster), inner_, ph - .10f, ph + .10f, 1.30f, 1.60f, 0, .09f, kFormica);
        bar(p.of(K::Plaster), inner_, ph - .035f, ph + .035f, 1.32f, 1.58f, .10f, .15f, kFormica * 1.1f);
        Vec3 last = inner_.at(ph, 1.32f, .11f);
        for (int i = 1; i < 12; ++i) { const float t2 = (float)i / 11; const Vec3 n = inner_.at(ph + .9f * t2 + (i & 1 ? .02f : -.02f),
            1.32f - 3.6f * t2 * (1 - t2) * .9f, .06f); beam(p.of(K::Plaster), last, n, .006f, kFormica); last = n; }
        painting(w.h, inner_, w.x(kitch, 0, 5.2f), 1.45f, .55f, .55f, Picture::Chart, kWalnut);
        look(w, inner_, w.x(kitch, 0, 5.2f), .8f, "A calendar, every Sunday ringed");
        dish(w, 5.9f, 2.96f, 13.6f, 100, Vec3(.46f, .20f, .04f), .75f);
        tubes(w, 9.0f, 2.96f, 13.4f, 1.2f, true, 60);
    }
    // ---- upstairs ----
    {
        const Face east = w.wallOf(bedA, 1), rear = w.wallOf(bedA, 2), street = w.wallOf(bedA, 0);
        const Face b = shifted(rear, w.x(bedA, 2, 7.2f));
        bed(w, b, Bed::Hotel, Vec3(.56f, .30f, .32f));
        for (float e : { -1.25f, 1.25f }) { drawers(w, b, e - .24f, e + .24f, .55f, .38f, 2, kMaple); NyPart& q = w.h.things.at(b.at(e, 0, .2f));
            lathe(q.of(K::Linen), b.at(e, .58f, .2f), { { .07f, 0 }, { .05f, .05f }, { .08f, .16f }, { .02f, .24f } }, kLinen, 8);
            lathe(q.glow, b.at(e, .58f, .2f), { { .15f, .22f }, { .09f, .40f } }, Vec3(.80f, .56f, .34f), 9); }
        NyPart& q = w.h.things.at(rear.at(w.x(bedA, 2, 7.2f), 0, .1f));    // a cross over the bed, and palm from last Easter behind it
        const float cx = w.x(bedA, 2, 7.2f);
        bar(q.of(K::Varnished), rear, cx - .02f, cx + .02f, 1.45f, 1.85f, 0, .03f, kWalnut); bar(q.of(K::Varnished), rear, cx - .12f, cx + .12f, 1.68f, 1.72f,
            0, .028f, kWalnut);
        drawers(w, east, w.x(bedA, 1, 9.9f), w.x(bedA, 1, 9.0f), .95f, .45f, 4, kMaple);
        const float dv = .5f * (w.x(bedA, 1, 9.9f) + w.x(bedA, 1, 9.0f));
        bar(q.of(K::Wood), east, dv - .32f, dv + .32f, 1.05f, 1.85f, 0, .03f, kMaple); panel(q.of(K::Metal), east, dv - .28f, dv + .28f, 1.09f,
            1.81f, .034f, Vec3(.40f, .46f, .50f));
        look(w, east, dv, 1.0f, "The mirror. You look tired");
        rug(w, 5.4f, 9.0f, 6.4f, 8.3f, kUpper, Vec3(.48f, .30f, .32f), kLinen * .8f);
        for (float g : { 4.98f, 7.15f, 9.32f }) { const float x = w.x(bedA, 0, g); Mesh& m = w.h.things.at(street.at(x, 0, .1f)).of(K::Plaster);
            for (float e : { -.72f, .72f }) curtain(m, street, x + e - .16f, x + e + .16f, .55f, 2.28f, .09f, .035f, .9f, Vec3(.66f, .56f, .54f),
            true); }
        globe(w, 7.2f, 5.72f, 7.6f, .15f, 80, .3f);
    }
    {
        const Face yard = w.wallOf(bedB, 2), east = w.wallOf(bedB, 1), inner_ = w.wallOf(bedB, 0);
        for (float g : { 8.7f, 10.2f }) { const Face b = shifted(inner_, w.x(bedB, 0, g));
            bed(w, b, Bed::Bunk, g < 9 ? Vec3(.10f, .20f, .44f) : Vec3(.44f, .10f, .08f)); }
        const float d0 = w.x(bedB, 2, 8.4f), d1 = w.x(bedB, 2, 6.6f), a = std::min(d0, d1), c = std::max(d0, d1);
        NyPart& q = w.h.things.at(yard.at(.5f * (a + c), 0, .3f));         // a desk between the windows: homework, a model aeroplane
        crate(q.of(K::Softwood), yard, a, c, .70f, .74f, .02f, .55f, kMaple, 0);
        for (float x : { a + .04f, c - .04f }) crate(q.of(K::Softwood), yard, x - .03f, x + .03f, 0, .70f, .04f, .52f, kMaple);
        papers(q.of(K::Plaster), yard, .5f * (a + c) - .3f, .74f, .30f, 4, 77);
        const Vec3 pl = yard.at(c - .4f, 1.0f, .3f);
        rod(q.of(K::Chrome), yard.at(c - .4f, .74f, .3f), pl, .008f, .008f, kChrome, 4);
        beam(q.of(K::Plaster), pl - yard.r * .22f, pl + yard.r * .20f, .025f, kSteel); block(q.of(K::Plaster), pl + yard.r * .05f, yard.r * .05f,
            kUp * .006f, yard.n * .26f, kSteel); block(q.of(K::Moulded), pl - yard.r * .20f, yard.r * .025f, kUp * .006f, yard.n * .09f, kRed);
        solidOn(w.s, yard, a, c, 0, .74f, .02f, .55f);
        const Face ch = shifted(turnedBack(yard), -.5f * (a + c), -.95f);
        chair(w.thing(ch), ch, Seat::Slat, kMaple);
        look(w, yard, .5f * (a + c) + .6f, 1.1f, "Homework: long division and an aeroplane");
        drawers(w, east, w.x(bedB, 1, 15.6f), w.x(bedB, 1, 14.6f), .85f, .42f, 3, kMaple * 1.2f);
        for (int i = 0; i < 4; ++i) bill(w, east, w.x(bedB, 1, 11.3f) + (i % 2 ? .28f : -.28f), 1.15f + .55f * (float)(i / 2), .42f, .5f,
            31u + (uint32_t)i);
        rug(w, 5.0f, 7.6f, 12.2f, 14.2f, kUpper, Vec3(.14f, .24f, .40f), Vec3(.50f, .44f, .30f));
        globe(w, 7.0f, 5.72f, 13.2f, .15f, 80, .3f);
    }
    {
        const Face left = w.wallOf(bath, 3), end = w.wallOf(bath, 2), right = w.wallOf(bath, 1);
        const float a = w.x(bath, 2, 1.0f), b = w.x(bath, 2, 3.3f);
        bathtub(w, end, std::min(a, b), std::max(a, b));
        Mesh& m = w.h.things.at(end.at(.5f * (a + b), 0, .8f)).of(K::Plaster);
        curtain(m, end, std::min(a, b) + .05f, std::min(a, b) + .85f, .25f, 1.95f, .80f, .05f, .7f, Vec3(.62f, .40f, .46f), true);
        rod(w.h.things.at(end.at(.5f * (a + b), 0, .8f)).of(K::Metal), end.at(std::min(a, b), 1.97f, .80f), end.at(std::max(a, b), 1.97f, .80f),
            .014f, .014f, kChrome, 6);
        toilet(w, right, w.x(bath, 1, 14.55f));
        basin(w, right, w.x(bath, 1, 13.62f), true);
        look(w, right, w.x(bath, 1, 13.62f), .95f, "Aspirin, a razor, somebody's teeth");
        (void)left;
        globe(w, 2.0f, 5.72f, 14.4f, .13f, 60, .16f);
        globe(w, 1.6f, 5.72f, 9.0f, .13f, 60, .3f);
    }
}
} // namespace
} // namespace nyciv

namespace queenspart { namespace qhomes {
void openHouse(const Here&, Layers& L, Runs& runs, NyDetail& out) {
    const NyRect lot = queens::site(queens::Site::Home).at;
    House h{};
    h.kind = Home::Detached;
    h.at = { lot.x0 + .75f, lot.z0 + 5.2f, lot.x0 + 11.0f, lot.z0 + 16.2f };
    h.out = Vec3(0, 0, -1); h.high = 6.0f; h.front = 5.2f; h.drive = 3.0f;
    h.tint = Vec3(.60f, .56f, .40f);
    h.look = 1836;                                                       // a deck, a hedge, a car on the drive
    Plot p{ h, out, L, runs, Frame{} };
    const queenspart::Front q(h);
    p.f = Frame::facing(q.at, h.out);
    p.half = q.half; p.deep = q.deep; p.front = h.front;
    p.room = kZ[8] - lineZ(8) - lot.z0;                                  // the depth of the block
    p.room = .5f * p.room - 16.2f;
    p.next = -1; p.nth = 3; p.count = 9;
    p.rng = seedAt(q.at.x, q.at.z, 7);
    p.wall = S::Wood; p.real = true;
    CityFacade f{ Vec3(.5f * (h.at.x0 + h.at.x1), 3.0f, .5f * (h.at.z0 + h.at.z1)), Vec3(5.125f, 3.0f, 5.5f), h.out, 0, true,
        CityFacade::Brownstone };
    f.upper = true;
    for (int i = 0; i < 4; ++i) p.pane[i] = nyhouse::baysOf({ f.center - f.half, f.center + f.half, h.tint, S::Wood, f }, i);

    // The porch goes along two thirds of the front; one comes up to it on the left.
    Kit r = p.roof(), b = p.body(), k = p.fine();
    const Vec3 tiles = kShingle[1], trim = kWhite;
    const float door = p.half - .85f, a = -1.2f, c = p.half, D = 2.0f;
    roofOver(p, r, b, tiles, 4);
    porchFloor(p, b, a, c, D, door, kPlank);
    porchLid(r, a - .12f, c + .12f, D + .2f, tiles);
    for (float x : { a + .13f, door - .95f, c - .13f }) porchPost(b, x, D - .12f, kPorch, kEave - .2f, 0, trim);
    porchRail(p, b, k, a + .2f, door - 1.0f, D - .12f, trim);
    Kit on = k.in(0, kPorch, 0);
    gardenChair(on, .2f, .75f, .15f, kCloth[0] * 1.3f);
    lawnChair(on, 1.3f, .75f, -.15f, kCloth[1]);
    place(out, NyUse::Seat, p.f.at(.2f, kPorch, .80f), "Sit on the porch", PI);
    number(k, door - .95f, 2.15f, .05f, .16f, 105, 7, kIron);
    k.box(k.glow(), door + .72f, 2.05f, .08f, .06f, .10f, .06f, kWarm * .8f, kOnWall);
    out.lamps.push_back({ p.f.at(door, 2.45f, .9f), kWarm, 70, 8, 66, 30 });
    frontYard(p, door, D + .4f);
    driveway(p, false);
    backGarden(p);
    // The yard is the only one a visitor can walk about in: its fences and deck hold him.
    const float dx = -p.pane[1].x(p.pane[1].cols / 2), back = -p.deep;
    out.solid(p.f.at(dx, .17f, back - 1.65f), Vec3(2.0f, .17f, 1.65f), Surface::Wood);
    out.solid(p.f.at(-1.1f, 1.0f, back - p.room), Vec3(.5f * (lot.x1 - lot.x0), 1.0f, .07f), Surface::Wood);

    const size_t first = out.rooms.size();
    nya::Plan plan{ NyBlock(), nya::Plan::West };
    plan.o = Vec3(lot.x0, 0, lot.z0); plan.r = Vec3(1, 0, 0); plan.in = Vec3(0, 0, 1);
    plan.w = lot.x1 - lot.x0; plan.deep = lot.z1 - lot.z0;
    nyciv::rooms(plan, out);
    for (size_t i = first; i < out.rooms.size(); ++i) out.rooms[i].home = true;
}
}} // namespace queenspart::qhomes
} // namespace pm
