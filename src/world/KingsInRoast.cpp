// KingsInRoast.cpp - two rooms for people with time: Greencoat, where the coffee is
// roasted in front of whoever drinks it, and Side Two, ten thousand records and a stage
// in the back the size of a carpet.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kBean(.16f, .075f, .035f), kJute(.44f, .33f, .19f), kCopperBright(.50f, .24f, .10f);

void beanSacks(House& w, const Face& f, int wide, int deep, int high) {
    // On a pallet, crosswise by turns, a stencil on those that look out.
    NyPart& q = w.thing(f);
    Mesh& p = q.of(K::Burlap);
    const float a = .42f * (float)wide, d = .62f * (float)deep;
    for (int i = 0; i < 5; ++i)
        crate(q.of(K::Softwood), f, -a, a, .10f, .13f, -d + d * .2f * (float)i + .02f, -d + d * .2f * (float)(i + 1) - .02f, kPine * .8f, 0);
    for (float x : { -a + .05f, 0.0f, a - .05f }) crate(q.of(K::Softwood), f, x - .05f, x + .05f, 0, .10f, -d, 0, kPine * .6f);
    for (int k = 0; k < high; ++k)
        for (int i = 0; i < wide; ++i)
            for (int j = 0; j < deep; ++j) {
                if (k == high - 1 && (i * 3 + j * 5) % 4 == 1) continue;
                const Vec3 c = f.at(-a + .42f + .84f * (float)i, .24f + .22f * (float)k, -.31f - .62f * (float)j);
                const size_t from = p.verts.size();
                blob(p, c, f.r * .43f + f.n * w.g.in(-.03f, .03f), kUp * .135f, f.n * .32f, kJute * w.g.in(.85f, 1.12f), 5, 9);
                smooth(p, from, .1f);
                for (float s : { -1.0f, 1.0f })
                    if (j == 0) ball(p, c + f.r * (.41f * s) + f.n * .2f, Vec3(.05f, .04f, .05f), kJute * .8f, 3, 5);
            }
    solidOn(w.s, f, -a, a, 0, .13f + .22f * (float)high, -d, 0, Surface::Dirt);
}
void roasterMachine(House& w, const Face& f) {
    // A drum lying in a cast body, a hopper over it, a sight glass, the round tray where
    // the beans cool under turning arms; ducts to a cyclone and the roof.
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    const Vec3 green(.06f, .20f, .15f);
    for (float x : { -.45f, .45f })
        for (float d : { -.95f, -.15f }) crate(m, f, x - .06f, x + .06f, 0, .75f, d - .06f, d + .06f, kBlack * 1.5f);
    rod(m, f.at(0, 1.30f, -1.15f), f.at(0, 1.30f, .0f), .58f, .58f, green, 22);
    for (float d : { -1.10f, -.55f, -.04f }) rod(m, f.at(0, 1.30f, d - .03f), f.at(0, 1.30f, d + .03f), .605f, .605f, kBrass, 22);
    rod(m, f.at(0, 1.30f, 0), f.at(0, 1.30f, .05f), .50f, .48f, green * 1.4f, 22);
    rod(m, f.at(-.15f, 1.42f, .05f), f.at(-.15f, 1.42f, .075f), .11f, .11f, kBrass, 14);
    rod(q.glow, f.at(-.15f, 1.42f, .075f), f.at(-.15f, 1.42f, .080f), .085f, .085f, Vec3(.9f, .42f, .10f), 14);
    rod(m, f.at(.22f, 1.40f, .05f), f.at(.22f, 1.40f, .20f), .035f, .035f, kSteel, 8);
    rod(m, f.at(.22f, 1.40f, .20f), f.at(.36f, 1.40f, .30f), .022f, .022f, kWalnut, 7);
    crate(m, f, -.18f, .18f, .82f, 1.04f, .05f, .32f, kBrass * .9f, 0);
    lathe(m, f.at(0, 1.86f, -.62f), { { .12f, 0 }, { .14f, .12f }, { .44f, .52f }, { .46f, .60f }, { .42f, .60f }, { .12f, .16f }, { 0, .15f } },
        kCopperBright, 16);
    lathe(q.of(K::Plaster), f.at(0, 2.32f, -.62f), { { .37f, 0 }, { 0, .06f } }, Vec3(.28f, .32f, .18f), 12);
    const Vec3 tray = f.at(0, .62f, .98f);    // the cooling tray
    lathe(m, tray, { { .30f, -.32f }, { .72f, -.02f }, { .74f, .22f }, { .71f, .22f }, { .70f, .06f }, { 0, .06f } }, kCopperBright * .9f, 24);
    lathe(m, tray - kUp * .62f, { { .26f, 0 }, { .20f, .05f }, { .16f, .32f } }, kBlack * 1.5f, 10);
    lathe(q.of(K::Plaster), tray, { { .70f, .10f }, { 0, .115f } }, kBean, 24);
    for (int i = 0; i < 40; ++i) {
        const float a = 2.4f * (float)i, r = .105f * std::sqrt((float)i);
        ball(q.of(K::Plaster), tray + Vec3(std::sin(a) * r, .115f, std::cos(a) * r), Vec3(.022f, .012f, .016f), kBean * (i % 3 ? 1.25f : .8f), 2, 5);
    }
    w.moves(Mv::Roaster, { tray + kUp * .125f, f.r, f.n, 0 }, .66f);
    // The flue: up, over to a cyclone, and out through the ceiling.
    rod(m, f.at(0, 1.75f, -1.02f), f.at(0, 2.75f, -1.02f), .11f, .11f, kSteel, 10);
    rod(m, f.at(0, 2.75f, -1.02f), f.at(-.95f, 2.75f, -1.02f), .11f, .11f, kSteel, 10);
    lathe(m, f.at(-1.15f, 1.35f, -1.02f), { { .05f, 0 }, { .08f, .25f }, { .28f, .95f }, { .28f, 1.55f }, { .14f, 1.68f }, { .12f, 1.95f } },
        kSteel * .9f, 14);
    lathe(m, f.at(-1.15f, 0, -1.02f), { { .20f, 0 }, { .22f, .55f }, { 0, .55f } }, kSteel * .6f, 12);
    for (float s : { -.2f, .2f }) rod(m, f.at(-1.15f + s, .0f, -1.02f), f.at(-1.15f + s, 2.0f, -1.02f), .016f, .016f, kIron, 5);
    solidOn(w.s, f, -.60f, .60f, 0, 1.9f, -1.17f, .07f, Surface::Metal);
    solidOn(w.s, f, -.62f, .62f, 0, .84f, .36f, 1.60f, Surface::Metal);
    solidOn(w.s, f, -1.40f, -.90f, 0, 2.4f, -1.28f, -.78f, Surface::Metal);
}
void espresso(House& w, const Face& f, float x, float y) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, x - .45f, x + .45f, y + .06f, y + .16f, -.50f, -.04f, kChrome, 0);
    crate(m, f, x - .45f, x + .45f, y + .16f, y + .52f, -.50f, -.30f, kTeal * 2.4f, 0);
    crate(m, f, x - .47f, x + .47f, y + .44f, y + .56f, -.52f, -.06f, kChrome, 0);
    for (float e : { -.4f, .4f })
        for (float d : { -.46f, -.08f }) rod(m, f.at(x + e, y, d), f.at(x + e, y + .06f, d), .02f, .02f, kBlack, 6);
    for (float e : { -.22f, .22f }) {    // two groups, cups under them
        rod(m, f.at(x + e, y + .30f, -.20f), f.at(x + e, y + .44f, -.20f), .045f, .045f, kChrome, 9);
        rod(m, f.at(x + e, y + .30f, -.20f), f.at(x + e, y + .27f, -.02f), .016f, .014f, kWalnut, 6);
        lathe(q.of(K::Stone), f.at(x + e, y + .165f, -.20f), { { .025f, 0 }, { .036f, .05f }, { .030f, .05f }, { 0, .01f } }, kTileWhite, 8);
    }
    for (int i = 0; i < 12; ++i)
        lathe(q.of(K::Stone), f.at(x - .37f + .15f * (float)(i % 6), y + .565f, -.40f + .13f * (float)(i / 6)),
            { { .034f, .0f }, { .042f, .055f }, { .036f, .055f }, { 0, .01f } }, i % 4 == 1 ? kTeal * 2.4f : kTileWhite, 7);
    for (float e : { -.50f, .50f }) rod(m, f.at(x + e * .86f, y + .42f, -.14f), f.at(x + e * .92f, y + .22f, -.10f), .008f, .008f, kChrome, 5);
}
void grinder(House& w, const Face& f, float x, float y) {
    NyPart& q = w.thing(f);
    crate(q.of(K::Enamel), f, x - .09f, x + .09f, y, y + .34f, -.42f, -.20f, kBlack * 1.6f, 0);
    lathe(q.of(K::Metal), f.at(x, y + .34f, -.31f), { { .05f, 0 }, { .10f, .12f }, { .11f, .26f }, { 0, .27f } }, Vec3(.30f, .22f, .16f), 10);
    rod(q.of(K::Chrome), f.at(x, y + .20f, -.20f), f.at(x, y + .15f, -.10f), .022f, .016f, kChrome, 6);
}

const Vec3 kSleeve[14] = { { .55f, .08f, .05f }, { .05f, .12f, .34f }, { .66f, .44f, .06f }, { .62f, .60f, .54f }, { .05f, .05f, .055f },
    { .08f, .28f, .18f }, { .50f, .20f, .32f }, { .22f, .36f, .46f }, { .42f, .16f, .05f }, { .30f, .10f, .34f }, { .70f, .30f, .08f },
    { .36f, .34f, .30f }, { .12f, .40f, .42f }, { .60f, .50f, .36f } };
// One of a dozen covers, drawn flat: a colour, a second shape on it, a line of type.
void sleeve(NyPart& q, const Face& f, float cx, float y, float size, float d, int kind) {
    Mesh& p = q.of(K::Plaster);
    const float a = .5f * size, c = y + a;
    const Vec3 base = kSleeve[kind % 14], ink = kSleeve[(kind * 5 + 3) % 14];
    crate(p, f, cx - a, cx + a, y, y + size, d - .004f, d, base, 0);
    switch ((kind / 3) % 6) {
    case 0:
        for (int i = 0; i < 10; ++i) {
            const float g = TWO_PI * (float)i / 10.0f, h = g + TWO_PI / 10.0f;
            tri(p, f.n, f.at(cx, c, d + .005f), f.at(cx + .62f * a * std::cos(g), c + .62f * a * std::sin(g), d + .005f),
                f.at(cx + .62f * a * std::cos(h), c + .62f * a * std::sin(h), d + .005f), ink);
        }
        break;
    case 1:
        for (int i = 0; i < 4; ++i)
            panel(p, f, cx - .85f * a + .44f * a * (float)i, cx - .60f * a + .44f * a * (float)i, y + .2f * a,
                c + a * (.1f + .2f * (float)((i * kind) % 4)), d + .005f, ink);
        break;
    case 2:
        tri(p, f.n, f.at(cx - .8f * a, y + .3f * a, d + .005f), f.at(cx + .8f * a, y + .3f * a, d + .005f), f.at(cx, c + .75f * a, d + .005f), ink);
        break;
    case 3:
        panel(p, f, cx - .3f * a, cx + .3f * a, y + .25f * a, c + .15f * a, d + .005f, ink);
        for (int i = 0; i < 8; ++i) {
            const float g = TWO_PI * (float)i / 8.0f, h = g + TWO_PI / 8.0f;
            tri(p, f.n, f.at(cx, c + .40f * a, d + .010f), f.at(cx + .22f * a * std::cos(g), c + .40f * a + .26f * a * std::sin(g), d + .010f),
                f.at(cx + .22f * a * std::cos(h), c + .40f * a + .26f * a * std::sin(h), d + .010f), ink * .6f + Vec3(.1f, .07f, .05f));
        }
        break;
    case 4: panel(p, f, cx - a, cx, y, y + size, d + .005f, ink); break;
    default:
        for (int i = 0; i < 5; ++i)
            panel(p, f, cx - .8f * a, cx + .8f * a - .1f * a * (float)((i * 3) % 5), y + .3f * a + .26f * a * (float)i,
                y + .42f * a + .26f * a * (float)i, d + .005f, ink);
        break;
    }
    panel(p, f, cx - .85f * a, cx + (.1f + .1f * (float)(kind % 6)) * a, y + size - .16f * a, y + size - .07f * a, d + .015f,
        base.x + base.y + base.z > .8f ? kBlack : kPaper);
}
void recordBin(House& w, const Face& f, float x0, float x1, const char* label_, int seed) {
    // A sloping trough of sleeves, thumbed through from the front, more in the crates below.
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &o = q.of(K::Wood), &p = q.of(K::Plaster);
    crate(o, f, x0, x1, .62f, .66f, -.60f, -.02f, kPine * .8f, 0);
    crate(o, f, x0, x1, .62f, .88f, -.02f, 0, kPine, 0);
    for (float x : { x0 + .02f, x1 - .02f }) {
        crate(o, f, x - .02f, x + .02f, .62f, .92f, -.60f, -.02f, kPine * .9f, 0);
        crate(o, f, x - .02f, x + .02f, 0, .62f, -.56f, -.04f, kPine * .7f);
    }
    const int n = std::max(1, (int)((x1 - x0 - .06f) / .34f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0 + .04f, x1 - .04f, ((float)i + .5f) / (float)n);
        for (int k = 0; k < 9; ++k) {    // leaning back one on the other; the front one is seen whole
            const float d = -.10f - .052f * (float)k, h = .32f + w.g.in(-.01f, .02f);
            const Vec3 up = normalize(kUp - f.n * .22f), c = f.at(a, .66f, d), n2 = normalize(f.n + kUp * .22f);
            const Vec3 col = kSleeve[(seed * 7 + i * 5 + k * 3) % 14] * w.g.in(.85f, 1.1f);
            facing(p, n2, c - f.r * .155f, c + f.r * .155f, c + f.r * .155f + up * h, c - f.r * .155f + up * h, col);
            facing(p, -n2, c - f.r * .155f - n2 * .004f, c + f.r * .155f - n2 * .004f, c + f.r * .155f + up * h - n2 * .004f,
                c - f.r * .155f + up * h - n2 * .004f, col * .7f);
            if (k % 4 == 3) {
                const Vec3 t = c + up * (h + .005f);
                facing(p, n2, t - f.r * .05f, t + f.r * .05f, t + f.r * .05f + up * .05f, t - f.r * .05f + up * .05f, kPaper);
            }
        }
        for (int k = 0; k < 7; ++k)
            crate(p, f, a - .15f, a + .15f, .06f, .36f, -.50f + .065f * (float)k, -.46f + .065f * (float)k,
                kSleeve[(seed + i * 3 + k * 5) % 14] * .8f, 0);
    }
    crate(o, f, x0 + .05f, x1 - .05f, .70f, .82f, .0f, .008f, kBlack * 1.5f, 0);
    written(p, f, .5f * (x0 + x1), .725f, .07f, x1 - x0 - .2f, label_, .012f, kMustard * 1.3f);
    solidOn(w.s, f, x0, x1, 0, .92f, -.60f, 0);
}
void turntable(House& w, const Face& f, float x, float y, float d, bool playing) {
    NyPart& q = w.thing(f);
    crate(q.of(K::Varnished), f, x - .23f, x + .23f, y, y + .09f, d - .18f, d + .18f, kWalnut * 1.6f, 0);
    const Vec3 c = f.at(x - .04f, y + .092f, d);
    lathe(q.of(K::Brushed), c, { { .155f, 0 }, { .155f, .012f }, { 0, .014f } }, kSteel, 18);
    if (playing) w.moves(Mv::Record, { c + kUp * .018f, f.r, f.n, 0 }, .15f, w.g.f() * 14);
    else lathe(q.of(K::Moulded), c + kUp * .015f, { { .15f, 0 }, { .15f, .004f }, { 0, .005f } }, kBlack, 18);
    rod(q.of(K::Chrome), f.at(x + .17f, y + .09f, d - .12f), f.at(x + .17f, y + .15f, d - .12f), .018f, .018f, kChrome, 7);
    beam(q.of(K::Chrome), f.at(x + .17f, y + .145f, d - .12f), f.at(x + .07f, y + .125f, d + .07f), .005f, kChrome);
}
void speakerBox(House& w, const Face& f, float y, float a, float high) {
    NyPart& q = w.thing(f);
    crate(q.of(K::Varnished), f, -a, a, y, y + high, -.30f, 0, kWalnut * 1.4f, 0);
    panel(q.of(K::Moulded), f, -a + .02f, a - .02f, y + .02f, y + high - .02f, .005f, kBlack * 1.3f);
    for (float t : { .32f, .76f }) {
        const float r = (t < .5f ? .72f : .34f) * a;
        rod(q.of(K::Plaster), f.at(0, y + t * high, .005f), f.at(0, y + t * high, .016f), r, r * .92f, kSlate, 14);
        rod(q.of(K::Brushed), f.at(0, y + t * high, .016f), f.at(0, y + t * high, .026f), .3f * r, .2f * r, kSteel, 9);
    }
}
}

// ================================= Greencoat =================================
void roaster(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Coffee);
    const float W = plan.w;
    const int v = w.volume({ 0, W, 0, 9.8f, .10f, 18.9f }, K::Brick, kBrickDark * 1.1f, .9f);
    Finish raw = finish(kBrick * .95f, 0, kOak, Ground::Plain, Vec3(.34f, .32f, .29f), Vec3());
    raw.dress.skin = K::Brick;
    raw.dress.crown = 0;
    raw.ceiling = Vec3(.16f, .14f, .12f);
    Finish lab = finish(kWhitewash, 1.2f, kTeal * 2.4f, Ground::Boards, kPine * .9f, kPine * .7f);
    const float u0 = .28f, u1 = W - .28f;
    const int hall = w.space({ u0, u1, kFoot, 3.65f, .42f, 14.2f }, raw, "Greencoat Roasters", .24f, .4f);
    const int cup = w.space({ u0, u1, kFoot, 3.2f, 14.5f, 18.5f }, lab, "The cupping room", .24f, .6f);
    w.door(hall, 2, 1.2f, 2.5f, 2.25f, kTeal * 1.6f, .08f);
    w.glass(hall, 2, 3.4f, 7.6f, 1.05f, 2.5f, 5, 2, kIron * 1.4f);
    w.door(cup, 2, 8.6f, 9.8f, 2.2f, kTeal * 1.6f, .08f);
    Front t{ "GREENCOAT ROASTERS", kTeal * 1.5f, kTeal, kCopperBright * 1.5f, W - 3.3f, W - 1.9f };
    t.head = 2.75f;
    t.sill = .45f;
    t.cols = 5;
    t.pane = "ROASTED HERE TODAY";
    shopFront(w, v, hall, t);
    upstairs(w, v, 4.0f, 2.9f, 2, 4, 1.25f, Head::Flat, kLimeDark, kIron * 2);
    w.raise();
    blade(w, w.outer(v, 0), 1.1f, 4.05f, .95f, .55f, "COFFEE", kTeal, kCopperBright * 1.6f);

    // ---- the machine stands in the window; the sacks beside it
    roasterMachine(w, w.free(2.35f, 3.05f, kToRight, kFoot));
    look(w, w.free(4.35f, 3.05f, kToLeft, kFoot), 0, 0, "Fifteen kilos a turn, twelve minutes");
    out.places.back().yaw += PI;
    w.person(w.free(3.15f, 1.75f, kToBack, kFoot), 0, 0, Act::Work, "listens for the first crack", true);
    beanSacks(w, shifted(w.wallAt(hall, 3, 6.8f), 0, .68f), 2, 1, 5);
    // ---- the bar along the right: steel top, two groups, cakes under a dome
    const Face C = w.free(u1 - 1.75f, 7.0f, kToLeft, kFoot);
    counterTop(w, C, -2.9f, 2.9f, 1.05f, .65f, K::Softwood, kPine, kSteel * .9f);
    espresso(w, C, -1.6f, 1.05f);
    grinder(w, C, -.85f, 1.05f);
    grinder(w, C, -.58f, 1.05f);
    NyPart& cq = w.thing(C);
    for (int k = 0; k < 2; ++k) {    // cake stands
        const float x = .15f + .52f * (float)k;
        lathe(cq.of(K::Metal), C.at(x, 1.05f, -.32f), { { .08f, 0 }, { .02f, .03f }, { .02f, .10f }, { .19f, .13f }, { .19f, .14f }, { 0, .14f } },
            kSteel, 12);
        if (k) lathe(cq.of(K::Plaster), C.at(x, 1.19f, -.32f), { { .15f, 0 }, { .15f, .09f }, { 0, .10f } }, Vec3(.20f, .09f, .04f), 12);
        else
            for (int i = 0; i < 6; ++i)
                ball(cq.of(K::Plaster), C.at(x + .10f * std::sin(1.05f * (float)i), 1.215f, -.32f + .10f * std::cos(1.05f * (float)i)),
                    Vec3(.045f, .035f, .045f), Vec3(.46f, .27f, .11f) * w.g.in(.85f, 1.15f), 3, 6);
    }
    serve(w, C, 1.4f, .85f, NyUse::Shop, 3, "Greencoat Roasters");
    w.person(C, -1.5f, -1.0f, Act::Work, "steams milk with eyes shut", true);
    w.person(C, 1.5f, -1.0f, Act::Work, "writes the wrong name on a cup", true);
    w.person(C, .3f, .95f, Act::Stand, "asks what is good today");
    const Face B = w.wallAt(hall, 1, 7.0f);
    for (int k = 0; k < 3; ++k) {    // bins of beans with little brass doors, then cups, then bags
        NyPart& q = w.thing(B);
        crate(q.of(K::Softwood), B, -2.8f, 2.8f, 1.15f + .52f * (float)k, 1.19f + .52f * (float)k, .02f, .34f, kPine, 0);
        for (int i = 0; i < 9; ++i) {
            const float x = -2.5f + .625f * (float)i, y = 1.19f + .52f * (float)k;
            if (k == 0) {
                lathe(q.of(K::Metal), B.at(x, y, .18f), { { .13f, 0 }, { .14f, .05f }, { .14f, .32f }, { .08f, .38f }, { 0, .39f } },
                    Vec3(.30f, .24f, .18f), 11);
                lathe(q.of(K::Plaster), B.at(x, y + .03f, .18f), { { .142f, 0 }, { .142f, .06f * (float)(1 + (i * 3) % 4) } }, kBean, 11);
                crate(q.of(K::Paper), B, x - .07f, x + .07f, y + .27f, y + .33f, .322f, .326f, kPaper, 0);
            } else
                for (int j = 0; j < 3; ++j) {
                    const float z = x - .17f + .17f * (float)j;
                    crate(q.of(K::Plaster), B, z - .065f, z + .065f, y, y + .27f, .10f, .22f, k == 1 ? Vec3(.10f, .26f, .18f) : kJute * .9f, 0);
                    crate(q.of(K::Paper), B, z - .045f, z + .045f, y + .08f, y + .17f, .22f, .224f, kPaper, 0);
                }
        }
    }
    shelving(w, B, -2.8f, 2.8f, .92f, .42f, 2, Stock::Jars, Stock::Jars, kPine * .8f);
    menu(w, w.wallAt(hall, 1, 11.9f), 0, 1.35f, 2.2f, 1.25f, "TODAY", kSlate, kPaper);
    w.person(w.wallAt(hall, 1, 11.9f), 0, 1.7f, Act::Look, "reads the board aloud to a phone");
    // ---- the long table, made of a door from the docks, and the window bench
    const Face T = w.free(4.9f, 9.6f, kToRight, kFoot);
    squareTable(w, T, 4.0f, .95f, kOldWood * 1.5f, 0);
    NyPart& tq = w.thing(T);
    for (int i = 0; i < 7; ++i) {
        const float x = -1.7f + .57f * (float)i, d = i % 2 ? .22f : -.24f;
        lathe(tq.of(K::Stone), T.at(x, .752f, d),
            { { .06f, 0 }, { .085f, .012f }, { .035f, .012f }, { .045f, .075f }, { .038f, .072f }, { 0, .02f } }, i % 3 ? kTileWhite : kTeal * 2.4f,
            9);
        if (i % 3 == 1) {
            crate(tq.of(K::Brushed), T, x + .14f, x + .46f, .755f, .770f, d - .11f, d + .11f, kSteel, 0);
            const Face s = facingTo(T.at(x + .30f, .77f, d + (d > 0 ? -.11f : .11f)), T.n * (d > 0 ? 1.0f : -1.0f));
            block(tq.of(K::Brushed), s.at(0, .10f, -.02f), s.r * .16f, kUp * .10f - s.n * .02f, s.n * .005f, kSteel);
            panel(tq.glow, { s.at(0, 0, -.004f), s.r, normalize(s.n + kUp * .2f), 0 }, -.145f, .145f, .015f, .185f, 0, Vec3(.30f, .36f, .44f));
        }
    }
    for (int i = 0; i < 4; ++i)
        for (float z : { -1.0f, 1.0f }) {
            const Face c = facingTo(T.at(-1.5f + 1.0f * (float)i, 0, z * .78f), T.n * -z);
            chair(tq, c, Seat::Stool, i % 2 ? kTeal * 2.0f : kWalnut);
            if ((i + (z > 0)) % 2) w.person(c, 0, 0, Act::Sit, i < 2 ? "has been on the same page for an hour" : "is writing a film", true);
        }
    sit(w, facingTo(T.at(.5f, 0, .78f), T.n * -1.0f), 0, 0, "The long table at Greencoat");
    for (int i = 0; i < 2; ++i) {
        const Face s = w.wallAt(hall, 3, 9.2f + 2.6f * (float)i);
        sofa(w, shifted(s, 0, .46f), 1.7f, i ? kMustard * .8f : Vec3(.12f, .20f, .22f));
    }
    sit(w, shifted(w.wallAt(hall, 3, 9.2f), .3f, .62f), 0, 0, "A sofa that has seen things");
    w.person(shifted(w.wallAt(hall, 3, 11.8f), -.3f, .52f), 0, 0, Act::Sit, "sleeps under a newspaper", true);
    painting(w.h, w.wallAt(hall, 3, 9.2f), 0, 1.35f, 1.3f, .95f, Picture::Strokes, kPine);
    painting(w.h, w.wallAt(hall, 3, 11.8f), 0, 1.35f, 1.0f, 1.2f, Picture::Discs, kPine);
    plantIn(w, w.free(.75f, 13.6f, kToRight, kFoot), 1.2f, kTeal * 2.0f);
    plantIn(w, w.free(W - .8f, 13.6f, kToLeft, kFoot), 1.0f, kRust * 1.5f);
    // Beams, a duct, bulbs on long flexes.
    for (int i = 0; i < 6; ++i)
        w.s.box(
            w.h.form(5, 1.6f + 2.3f * (float)i).of(K::Planks), u0, u1, 3.40f, 3.648f, 1.45f + 2.3f * (float)i, 1.65f + 2.3f * (float)i, kOldWood * .7f);
    rod(w.h.form(3.4f, 9).of(K::Brushed), w.h.at(3.35f, 3.12f, 4.4f), w.h.at(3.35f, 3.12f, 13.8f), .17f, .17f, kSteel, 14);
    for (float d : { 6.0f, 8.6f, 11.2f }) globe(w, 4.9f, 3.4f, d, .085f, 42, 1.15f);
    for (float d : { 5.0f, 7.6f }) globe(w, W - 2.6f, 3.4f, d, .085f, 34, 1.0f);
    globe(w, 2.6f, 3.4f, 1.6f, .085f, 38, .7f);
    // ---- the cupping room: a round table, twelve bowls, everybody slurping
    const Vec3 rt = w.h.at(4.2f, kFoot, 16.5f);
    NyPart& rq = w.h.things.at(rt);
    lathe(rq.of(K::Softwood), rt, { { .34f, 0 }, { .10f, .06f }, { .09f, .82f }, { .72f, .88f }, { .74f, .93f }, { 0, .93f } }, kPine, 20);
    w.s.solid(3.6f, 4.8f, kFoot, kFoot + .93f, 15.9f, 17.1f, Surface::Wood);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f;
        lathe(rq.of(K::Stone), rt + Vec3(std::sin(a) * .56f, .93f, std::cos(a) * .56f),
            { { .03f, 0 }, { .055f, .05f }, { .046f, .046f }, { 0, .04f } }, i % 2 ? kTileWhite : kBean * 1.4f, 8);
    }
    for (int i = 0; i < 3; ++i) {
        const float a = 2.1f * (float)i + .4f;
        w.person(facingTo(rt + Vec3(std::sin(a) * 1.15f, 0, std::cos(a) * 1.15f), Vec3(-std::sin(a), 0, -std::cos(a))), 0, 0,
            i ? Act::Stand : Act::Work,
            i == 0   ? "slurps, frowns, writes"
            : i == 1 ? "tastes blueberries, or says so"
                     : "nods as if in church",
            true);
    }
    look(w, facingTo(rt, w.s.plan.in), .1f, 1.35f, "Twelve bowls, one of them wonderful");
    shelving(w, w.wallAt(cup, 1, 16.5f), -1.7f, 1.7f, 2.2f, .36f, 5, Stock::Jars, Stock::Packs, kPine);
    sinkUnit(w, w.wallAt(cup, 2, 6.6f), -1.2f, 1.2f, kTeal * 2.4f);
    painting(w.h, w.wallAt(cup, 3, 16.4f), 0, 1.0f, 2.2f, 1.4f, Picture::Hills, kPine);
    beanSacks(w, shifted(w.wallAt(cup, 2, 2.4f), 0, .68f), 2, 1, 2);
    globe(w, 4.2f, 3.2f, 16.5f, .20f, 80, .75f);
    globe(w, 8.4f, 3.2f, 16.5f, .12f, 45, .5f);
    bulkhead(w, w.outer(v, 2), w.on(v, 2, 9.2f), 2.75f, 40);
    w.label("Greencoat Roasters", 5, 5);
}

// ================================== Side Two =================================
void records(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Records);
    const float W = plan.w;
    const int v = w.volume({ 0, W, 0, 6.9f, .10f, 18.9f }, K::Brick, Vec3(.30f, .30f, .31f), .7f);
    Finish shop = finish(Vec3(.10f, .10f, .115f), 0, kOak, Ground::Boards, kOldWood * .9f, kOldWood * .7f);
    shop.ceiling = Vec3(.07f, .07f, .08f);
    shop.dress.crown = 0;
    Finish den = finish(Vec3(.25f, .035f, .045f), 0, kOak, Ground::Carpet, Vec3(.13f, .05f, .06f), Vec3());
    den.ceiling = Vec3(.05f, .05f, .055f);
    den.dress.crown = 0;
    const float u0 = .28f, u1 = W - .28f;
    const int hall = w.space({ u0, u1, kFoot, 3.5f, .42f, 11.4f }, shop, "Side Two Records", .16f, .6f);
    const int gig = w.space({ u0, u1, kFoot, 3.5f, 11.7f, 18.5f }, den, "The back room at Side Two", .08f, .8f);
    w.door(hall, 2, 1.3f, 2.8f, 2.3f, kBlack * 1.5f, .10f);
    w.door(gig, 2, 8.0f, 9.1f, 2.2f, kBlack * 1.5f, .08f);
    Front t{ "SIDE TWO", kBlack * 1.7f, kBlack, Vec3(1.0f, .30f, .55f), 1.2f, 2.5f };
    t.lit = true;
    t.pane = "BUY - SELL - ARGUE";
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.9f, 3.0f, 1, 3, 1.5f, Head::Flat, Vec3(.42f, .42f, .42f), kBlack * 2);
    w.raise();
    // The sign is a record a man could sleep on, half of it out over the pavement.
    const Face f = w.outer(v, 0);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c = f.at(W - 1.3f + s * .03f, 4.65f, .95f);
        Mesh& m = w.h.form(W - 1.3f, 0).of(K::Plaster);
        const Vec3 a = f.n, b = kUp, n = f.r * s;
        auto ring = [&](float r0, float r1, const Vec3& col, float out_) {
            for (int i = 0; i < 24; ++i) {
                const float g = TWO_PI * (float)i / 24.0f, h = TWO_PI * (float)(i + 1) / 24.0f;
                const Vec3 p = a * std::cos(g) + b * std::sin(g), q = a * std::cos(h) + b * std::sin(h), o = c + n * out_;
                if (r0 > 0) facing(m, n, o + p * r0, o + q * r0, o + q * r1, o + p * r1, col);
                else tri(m, n, o, o + p * r1, o + q * r1, col);
            }
        };
        ring(.28f, .80f, kBlack * 1.2f, 0);
        for (float r : { .38f, .48f, .58f, .68f }) ring(r, r + .012f, kSlate * 1.8f, .005f);
        ring(.04f, .28f, Vec3(.62f, .14f, .30f), .002f);
        ring(0, .04f, kPaper, .004f);
    }
    beam(w.h.form(W - 1.3f, 0).of(K::Ironwork), f.at(W - 1.3f, 5.50f, 0), f.at(W - 1.3f, 5.50f, 1.0f), .022f, kIron);

    // ---- the bins: two double rows down the room, more along the left wall
    static const char* const kinds[12] = { "SOUL", "JAZZ A-L", "JAZZ M-Z", "DUB", "SALSA", "PUNK", "FUNK", "GOSPEL", "BLUES", "FILM", "ODD ONES",
        "DOLLAR" };
    int n = 0;
    for (float u : { 2.95f, 5.15f })
        for (int k = 0; k < 2; ++k) {
            const float z = 3.1f + 3.3f * (float)k + (u > 5 ? .5f : 0.0f);
            recordBin(w, w.free(u + .60f, z + 1.2f, kToRight, kFoot), -1.2f, 1.2f, kinds[n % 12], n);
            ++n;
            recordBin(w, w.free(u - .60f, z + 1.2f, kToLeft, kFoot), -1.2f, 1.2f, kinds[n % 12], n);
            ++n;
        }
    const Face L = w.wallAt(hall, 3, 6.6f);
    for (int i = 0; i < 3; ++i) recordBin(w, shifted(L, -2.9f + 2.1f * (float)i, .60f), -1.0f, 1.0f, kinds[(8 + i) % 12], 20 + i);
    for (int r = 0; r < 4; ++r)
        for (int i = 0; i < 19; ++i)
            sleeve(
                w.h.things.at(L.at(-3.9f + .37f * (float)i, 0, 0)), L, -3.9f + .37f * (float)i, 1.42f + .46f * (float)r, .31f, .035f, r * 19 + i * 3);
    for (int r = 0; r < 4; ++r)
        crate(w.thing(L).of(K::Softwood), L, -4.1f, 2.95f, 1.395f + .46f * (float)r, 1.417f + .46f * (float)r, .004f, .06f, kPine * .7f, 0);
    look(w, L, .3f, 1.05f + .35f, "The wall: not for sale, do not ask");
    w.person(L, -2.2f, 1.0f, Act::Look, "flips, flips, stops");
    w.person(w.free(4.05f, 4.6f, kToLeft, kFoot), 0, 0, Act::Look, "has two arms full already", true);
    w.person(w.free(4.05f, 7.9f, kToRight, kFoot), 0, .1f, Act::Look, "checks a groove against the light", true);
    // ---- the counter, high so that he may look down on your choice
    const Face C = w.free(u1 - 1.75f, 8.3f, kToLeft, kFoot);
    counterTop(w, C, -1.6f, 1.6f, 1.15f, .55f, K::Wood, kBlack * 2, kOldWood);
    NyPart& cq = w.thing(C);
    turntable(w, C, -1.15f, 1.15f, -.28f, true);
    turntable(w, C, -.50f, 1.15f, -.28f, false);
    crate(cq.of(K::Enamel), C, -.88f + .0f, -.77f, 1.15f, 1.24f, -.42f, -.14f, kBlack * 1.6f, 0);
    for (int i = 0; i < 14; ++i)
        panel(cq.of(K::Plaster), C, -1.55f + .22f * (float)i, -1.37f + .22f * (float)i, .30f + .22f * (float)(i % 3), .46f + .22f * (float)(i % 3),
            .036f, kSleeve[(i * 5) % 14]);
    serve(w, C, .7f, .85f, NyUse::Shop, 11, "Side Two Records");
    w.person(C, -.6f, -.8f, Act::Work, "will play you the better version", true);
    const Face B = w.wallAt(hall, 1, 8.3f);
    shelving(w, B, -1.68f, 1.68f, 2.35f, .34f, 6, Stock::Books, Stock::Books, kOldWood);
    speakerBox(w, shifted(w.wallAt(hall, 1, 6.0f), 0, .31f), 2.2f, .22f, .72f);
    speakerBox(w, shifted(w.wallAt(hall, 1, 10.7f), 0, .31f), 2.2f, .22f, .72f);
    out.lamps.push_back({ C.at(0, 2.9f, .2f), Vec3(1.0f, .62f, .36f), 46, 7, 76, 30 });
    // ---- two booths to listen in, padded, with a window each
    for (int i = 0; i < 2; ++i) {
        const Face b = w.wallAt(hall, 1, 1.75f + 1.5f * (float)i);
        NyPart& q = w.thing(b);
        for (float x : { -.72f, .72f }) {
            crate(q.of(K::Varnished), b, x - .03f, x + .03f, 0, 2.2f, 0, 1.15f, kWalnut * 1.4f);
            solidOn(w.s, b, x - .04f, x + .04f, 0, 2.2f, 0, 1.15f);
        }
        crate(q.of(K::Varnished), b, -.75f, .75f, 2.2f, 2.26f, 0, 1.18f, kWalnut * 1.4f, 0);
        for (int k = 0; k < 24; ++k)
            block(q.of(K::Plaster), b.at(-.575f + .23f * (float)(k % 6), .75f + .36f * (float)(k / 6), .035f), b.r * .108f, kUp * .172f, b.n * .03f,
                Vec3(.30f, .05f, .07f) * (k % 2 ? 1.0f : .85f));
        crate(q.of(K::Softwood), b, -.68f, .68f, .92f, .96f, .07f, .42f, kPine, 0);
        solidOn(w.s, b, -.68f, .68f, .84f, .96f, 0, .42f);
        turntable(w, b, 0, .96f, .23f, i == 0);
        const Face c = facingTo(b.at(0, 0, .86f), b.n * -1.0f);
        chair(q, c, Seat::Stool, Vec3(.30f, .05f, .07f));
        for (int k = 0; k < 7; ++k) {
            const float a0 = PI * (float)k / 7.0f, a1 = PI * (float)(k + 1) / 7.0f;
            beam(q.of(K::Metal), b.at(.42f + .09f * std::cos(a0), 1.30f + .12f * std::sin(a0), .11f),
                b.at(.42f + .09f * std::cos(a1), 1.30f + .12f * std::sin(a1), .11f), .010f, kBlack * 1.5f);
        }
        for (float e : { -.09f, .09f }) ball(q.of(K::Moulded), b.at(.42f + e, 1.27f, .11f), Vec3(.028f, .045f, .045f), kBlack * 1.5f, 3, 6);
        ball(q.glow, b.at(0, 2.13f, .55f), Vec3(.05f, .035f, .05f), kWarm, 3, 7);
        w.h.lamp(b.at(0, 2.0f, .55f), 14, 3.5f);
        if (i == 0) sit(w, c, 0, 0, "Listening booth, two songs only");
        else w.person(c, 0, .05f, Act::Sit, "has forgotten there are other people", true);
    }
    for (int i = 0; i < 9; ++i) {    // singles strung across under the ceiling
        const Vec3 c = w.h.at(1.3f + .85f * (float)i, 3.05f - .10f * std::sin(.4f * (float)i), 1.5f + .55f * (float)(i % 3));
        rod(w.h.things.at(c).of(K::Moulded), c - w.s.plan.in * .003f, c + w.s.plan.in * .003f, .13f, .13f, i % 3 ? kBlack : kSleeve[i], 14);
        rod(w.h.things.at(c).of(K::Plaster), c - w.s.plan.in * .006f, c + w.s.plan.in * .006f, .05f, .05f, kSleeve[(i * 3 + 2) % 14], 9);
        rod(w.h.things.at(c).of(K::Paper), c + kUp * .13f, Vec3(c.x, 3.5f, c.z), .003f, .003f, kPaper, 3);
    }
    neon(w, w.wallAt(hall, 2, 6.0f), 0, 2.5f, .30f, "TURN IT OVER", .02f, Vec3(.25f, .55f, 1.0f));
    for (int i = 0; i < 6; ++i) bill(w, w.wallAt(hall, 2, 3.5f + 1.05f * (float)i), 0, 1.05f + .1f * (float)(i % 2), .75f, 1.1f, 80u + (uint32_t)i);
    for (float d : { 2.4f, 5.6f, 9.0f }) {
        dish(w, 2.6f, 3.5f, d, 40, kBlack * 2, .7f);
        dish(w, 5.25f, 3.5f, d + .6f, 34, kBlack * 2, .7f);
    }
    // ---- the back room: a platform, three amplifiers and forty people who will say they were there
    w.s.box(w.h.form(5, 17).of(K::Planks), u0, 7.2f, kFoot, kFoot + .19f, 15.7f, 18.5f, kOldWood);
    w.s.solid(u0, 7.2f, kFoot - .02f, kFoot + .19f, 15.7f, 18.5f, Surface::Wood);
    const float up = kFoot + .19f;
    rug(w, 2.0f, 5.4f, 16.2f, 18.0f, up, Vec3(.26f, .05f, .05f), kGold * .5f);
    drums(w, w.free(3.7f, 17.3f, kToFront, up), Vec3(.05f, .20f, .34f));
    microphone(w, w.free(3.7f, 16.1f, kToFront, up), 1.45f);
    microphone(w, w.free(5.7f, 16.2f, kToFront, up), 1.3f);
    speakerBox(w, w.free(1.0f, 17.9f, kToFront, up), 0, .34f, .95f);
    speakerBox(w, w.free(6.5f, 17.9f, kToFront, up), 0, .38f, 1.15f);
    nyshop::guitar(w.pen(w.free(1.75f, 18.42f, kToFront, up)), 0, 1.35f, 0, Vec3(.50f, .10f, .05f));
    nyshop::guitar(w.pen(w.free(5.7f, 18.42f, kToFront, up)), 0, 1.35f, 0, Vec3(.60f, .42f, .16f));
    w.person(w.free(3.7f, 16.35f, kToFront, up), 0, 0, Act::Dance, "sings to the back wall", true);
    w.person(w.free(5.7f, 16.5f, kToFront, up), 0, 0, Act::Dance, "plays bass without looking up", true);
    for (int i = 0; i < 9; ++i)
        w.person(w.free(1.4f + .85f * (float)(i % 5) + .3f * (float)(i / 5), 13.5f + 1.0f * (float)(i / 5), kToBack, kFoot), 0, 0,
            i % 3 == 1 ? Act::Stand : Act::Dance,
            i % 3 == 0   ? "dances with the whole coat on"
            : i % 3 == 1 ? "nods, arms folded"
                         : "knows every word",
            true);
    for (int i = 0; i < 7; ++i) {
        static const Vec3 gel[3] = { { 1.0f, .18f, .30f }, { .20f, .40f, 1.0f }, { 1.0f, .62f, .16f } };
        const Vec3 at = w.h.at(1.2f + .95f * (float)i, 3.30f, 15.2f), to = w.h.at(3.7f, 1.2f, 17.0f), d = normalize(to - at);
        NyPart& q = w.h.things.at(at);
        rod(q.of(K::Enamel), at - d * .10f, at + d * .12f, .055f, .085f, kBlack * 1.5f, 9);
        rod(q.glow, at + d * .121f, at + d * .124f, .07f, .07f, gel[i % 3], 9);
    }
    rod(w.h.thing(4, 15.2f).of(K::Brushed), w.h.at(.8f, 3.40f, 15.2f), w.h.at(7.3f, 3.40f, 15.2f), .02f, .02f, kSteel, 6);
    w.h.lamp(w.h.at(2.4f, 2.8f, 15.9f), 60, 7, Vec3(1.0f, .25f, .30f));
    w.h.lamp(w.h.at(5.2f, 2.8f, 15.9f), 50, 7, Vec3(.30f, .45f, 1.0f));
    look(w, w.free(3.7f, 15.6f, kToFront, kFoot), 0, .5f, "Tonight: Nora Quill and the Late Fees");
    for (int i = 0; i < 30; ++i)
        bill(w, w.wallAt(gig, i < 15 ? 3 : 1, 12.05f + .24f * (float)(i % 15)), 0, .5f + .62f * (float)((i * 2 + i / 15) % 4),
            .36f + .10f * (float)(i % 2), .56f, 120u + (uint32_t)i);
    stoolRow(w, w.wallAt(gig, 0, 6.3f), -1.8f, 1.8f, 4, .45f, kBlack * 2);
    bulkhead(w, w.outer(v, 2), w.on(v, 2, 8.55f), 2.75f, 40, Vec3(1, .3f, .3f));
    w.label("Side Two Records", 5, 5);
}
}}    // namespace pm::kingsin
