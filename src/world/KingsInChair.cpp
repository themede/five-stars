// KingsInChair.cpp - two rooms where one sits still for a stranger with something sharp:
// Enzo's, three chairs and a card game, and the Iron Swallow, where it does not wash off.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kSwallow(.055f, .07f, .10f);

// The big chair: iron foot, a pump, a footrest with the maker's plate, a headrest. Looks along +d.
void barberChair(House& w, const Face& f, const Vec3& leather, float lean) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    lathe(m, f.o, { { .33f, 0 }, { .34f, .04f }, { .16f, .09f }, { .10f, .14f }, { .09f, .40f }, { .20f, .44f }, { 0, .44f } }, kTileWhite, 16);
    lathe(m, f.at(0, .44f, 0), { { .27f, 0 }, { .27f, .03f }, { 0, .03f } }, kChrome, 14);
    crate(c, f, -.25f, .25f, .47f, .59f, -.22f, .27f, leather, 0);
    const Vec3 up = normalize(kUp - f.n * lean), out = normalize(f.n + kUp * lean), b = f.at(0, .60f, -.22f);
    block(c, b + up * .30f, f.r * .24f, up * .30f, out * .05f, leather * 1.1f);
    for (int i = 0; i < 4; ++i) block(c, b + up * (.12f + .13f * (float)i) + out * .054f, f.r * .22f, up * .006f, out * .004f, leather * .6f);
    block(c, b + up * .72f, f.r * .11f, up * .07f, out * .04f, leather);
    rod(m, b + up * .58f, b + up * .68f, .015f, .015f, kChrome, 6);
    for (float s : { -1.0f, 1.0f }) {
        crate(m, f, s * .30f - .035f, s * .30f + .035f, .72f, .76f, -.22f, .22f, kTileWhite, 0);
        crate(c, f, s * .30f - .032f, s * .30f + .032f, .76f, .785f, -.19f, .19f, leather, 0);
        beam(m, f.at(s * .29f, .47f, .16f), f.at(s * .30f, .73f, .16f), .018f, kChrome);
        beam(m, f.at(s * .16f, .46f, .24f), f.at(s * .16f, .16f, .52f), .014f, kChrome);
    }
    block(m, f.at(0, .15f, .56f), f.r * .19f, kUp * .012f + f.n * .02f, normalize(f.n - kUp * .3f) * .13f, kSteel);
    rod(m, f.at(.10f, .40f, -.10f), f.at(.42f, .30f, -.20f), .014f, .012f, kChrome, 6);
    ball(m, f.at(.43f, .30f, -.20f), Vec3(.03f, .03f, .03f), kBlack, 4, 7);
    solidOn(w.s, f, -.33f, .33f, 0, .60f, -.27f, .30f, Surface::Metal);
}
// Bottles of a colour nobody drinks, combs standing in blue water, brushes, a tin of powder.
void tonics(NyPart& q, const Face& f, float x0, float x1, float y, float d, Dice& g) {
    static const Vec3 water[6] = { { .05f, .36f, .20f }, { .50f, .06f, .04f }, { .62f, .44f, .08f }, { .08f, .22f, .52f }, { .64f, .62f, .56f },
        { .34f, .10f, .30f } };
    int i = 0;
    for (float x = x0; x < x1; x += g.in(.09f, .14f), ++i) {
        const float r = g.in(.024f, .034f), h = g.in(.13f, .20f);
        const Vec3 c = f.at(x, y, d + g.in(-.02f, .02f));
        if (i % 7 == 5) {    // the jar of combs
            lathe(q.of(K::Metal), c, { { .042f, 0 }, { .045f, .17f }, { .038f, .17f }, { 0, .12f } }, Vec3(.10f, .34f, .62f), 9);
            for (int k = 0; k < 3; ++k)
                block(q.of(K::Plaster), c + f.r * (.016f * (float)(k - 1)) + kUp * .17f, f.r * .004f, kUp * .07f + f.r * (.01f * (float)(k - 1)),
                    f.n * .014f, k == 1 ? kPaper : kBlack * 1.5f);
        } else if (i % 7 == 3) {    // a mug, its brush across it
            lathe(q.of(K::Stone), c, { { .034f, 0 }, { .040f, .07f }, { .034f, .07f }, { 0, .05f } }, kTileWhite, 9);
            rod(q.of(K::Varnished), c + kUp * .085f - f.r * .05f, c + kUp * .085f + f.r * .02f, .008f, .010f, kWalnut, 6);
            rod(q.of(K::Paper), c + kUp * .085f + f.r * .02f, c + kUp * .085f + f.r * .065f, .011f, .017f, kPaper, 7);
        } else {
            lathe(q.of(K::Metal), c,
                { { r, 0 }, { r, .68f * h }, { .35f * r, .80f * h }, { .35f * r, .95f * h }, { .5f * r, .96f * h }, { .4f * r, h }, { 0, h } },
                water[(i * 5 + 60 + (int)(x * 9)) % 6], 8);
            panel(q.of(K::Paper), { c + f.n * (r + .003f), f.r, f.n, 0 }, -.6f * r, .6f * r, .18f * h, .50f * h, 0, kPaper);
        }
    }
}
// Sheets of small drawings one picks from: anchors, swallows, hearts, daggers, a ship, a rose.
void flash(House& w, const Face& f, float cx, float y0, float wide, float high, int kind) {
    NyPart& q = w.thing(f);
    Mesh& p = q.of(K::Plaster);
    crate(q.of(K::SignBoard), f, cx - .5f * wide - .02f, cx + .5f * wide + .02f, y0 - .02f, y0 + high + .02f, .004f, .020f, kBlack * 1.6f, 0);
    panel(p, f, cx - .5f * wide, cx + .5f * wide, y0, y0 + high, .025f, kPaper * (kind % 2 ? 1.0f : .92f));
    static const Vec3 inks[4] = { { .05f, .06f, .09f }, { .52f, .05f, .04f }, { .05f, .26f, .18f }, { .66f, .42f, .06f } };
    const int nx = 2, ny = 3;
    for (int k = 0; k < nx * ny; ++k) {
        const float s = std::min(wide / (float)nx, high / (float)ny) * .36f;
        const Vec3 c = f.at(
                       cx + ((float)(k % nx) + .5f - .5f * (float)nx) * wide / (float)nx, y0 + ((float)(k / nx) + .5f) * high / (float)ny, .030f),
                   X = f.r * s, Y = kUp * s;
        const Vec3 &a = inks[0], &b = inks[1 + (k + kind) % 3];
        const Vec3 u = f.n * .005f;
        auto quad = [&](float ax, float ay, float bx, float by, float cx_, float cy, float dx, float dy, const Vec3& col, float up) {
            facing(
                p, f.n, c + X * ax + Y * ay + u * up, c + X * bx + Y * by + u * up, c + X * cx_ + Y * cy + u * up, c + X * dx + Y * dy + u * up, col);
        };
        auto tr = [&](float ax, float ay, float bx, float by, float cx_, float cy, const Vec3& col, float up) {
            tri(p, f.n, c + X * ax + Y * ay + u * up, c + X * bx + Y * by + u * up, c + X * cx_ + Y * cy + u * up, col);
        };
        switch ((k * 5 + kind * 3) % 7) {
        case 0:    // an anchor
            quad(-.07f, -.8f, .07f, -.8f, .07f, .7f, -.07f, .7f, a, 0);
            quad(-.4f, .35f, .4f, .35f, .4f, .48f, -.4f, .48f, a, 1);
            tr(-.8f, -.25f, -.3f, -.75f, 0, -.9f, a, 1);
            tr(.8f, -.25f, .3f, -.75f, 0, -.9f, a, 1);
            tr(-.15f, .7f, .15f, .7f, 0, 1.0f, b, 1);
            break;
        case 1:    // a swallow
            tr(-1, .55f, -.15f, .15f, .1f, -.15f, a, 0);
            tr(1, .7f, .2f, .2f, .05f, -.1f, a, 1);
            tr(-.12f, .2f, .22f, .05f, .55f, .28f, b, 2);
            tr(0, .05f, -.7f, -.95f, .02f, -.3f, a, 2);
            tr(.08f, .0f, -.2f, -1.0f, .2f, -.3f, a, 3);
            break;
        case 2:    // a heart with a ribbon over it
            tr(-.75f, .25f, .75f, .25f, 0, -.9f, b, 0);
            tr(-.75f, .25f, 0, .25f, -.4f, .72f, b, 0);
            tr(0, .25f, .75f, .25f, .4f, .72f, b, 0);
            quad(-.95f, -.22f, .95f, .02f, .95f, .24f, -.95f, 0, kPaper * 1.05f, 1);
            quad(-.7f, -.1f, .7f, .08f, .7f, .12f, -.7f, -.06f, a, 2);
            break;
        case 3:    // a dagger
            tr(-.13f, .3f, .13f, .3f, 0, -1.0f, Vec3(.34f, .37f, .40f), 0);
            quad(-.45f, .3f, .45f, .3f, .45f, .42f, -.45f, .42f, b, 1);
            quad(-.09f, .42f, .09f, .42f, .09f, .85f, -.09f, .85f, a, 1);
            break;
        case 4:    // a ship under sail
            quad(-.75f, -.45f, .75f, -.45f, .55f, -.8f, -.5f, -.8f, a, 0);
            for (int i = -1; i <= 1; ++i)
                tr(.45f * (float)i - .05f, -.4f, .45f * (float)i + .38f, -.4f, .45f * (float)i - .05f, .55f + .3f * (float)(i == 0), i ? b : a, 1);
            break;
        case 5:    // a rose
            for (int i = 0; i < 6; ++i) {
                const float t = TWO_PI * (float)i / 6.0f;
                tr(0, .2f, .62f * std::cos(t), .2f + .62f * std::sin(t), .62f * std::cos(t + .95f), .2f + .62f * std::sin(t + .95f),
                    i % 2 ? b : b * .7f, 0);
            }
            quad(-.05f, -.95f, .05f, -.95f, .05f, -.4f, -.05f, -.4f, inks[2], 1);
            tr(.05f, -.7f, .5f, -.45f, .15f, -.4f, inks[2], 1);
            break;
        default:    // a star of eight points
            for (int i = 0; i < 8; ++i) {
                const float t = TWO_PI * (float)i / 8.0f, r = i % 2 ? .55f : .95f;
                tr(0, 0, .22f * std::cos(t - .39f), .22f * std::sin(t - .39f), r * std::cos(t), r * std::sin(t), a, 0);
                tr(0, 0, r * std::cos(t), r * std::sin(t), .22f * std::cos(t + .39f), .22f * std::sin(t + .39f), b, 0);
            }
            break;
        }
    }
}
}

// =================================== Enzo's ===================================
void barber(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Barber);
    const float W = plan.w, u0 = .28f, u1 = W - .28f;
    const int v = w.volume({ 0, W, 0, 9.8f, .10f, 18.9f }, K::Brick, kBrickBuff, .9f);
    Finish shop = finish(kMint * 1.1f, 1.3f, kTileWhite, Ground::Checks, kTileWhite * .92f, kBlack * 2.2f);
    shop.dress.dadoSkin = K::Stone;
    shop.grain = .30f;
    shop.ceiling = kCream;
    Finish den = finish(Vec3(.42f, .30f, .19f), 1.0f, kWalnut * 1.6f, Ground::Boards, kOldWood, kOldWood * .8f);
    const int hall = w.space({ u0, u1, kFoot, 3.4f, .42f, 11.6f }, shop, "Enzo's Barber Shop", .24f, .5f);
    const int back = w.space({ u0, u1, kFoot, 2.9f, 11.9f, 18.5f }, den, "Enzo's card room", .14f, .7f);
    w.leafed(hall, 2, 4.9f, 6.05f, kWalnut * 1.6f, true);
    w.door(back, 2, 4.9f, 6.1f, 2.15f, kWalnut * 1.6f, .08f);
    Front t{ "ENZO BARBER", kMint * .55f, kCream, kRed, 4.6f, 5.8f };
    t.pane = "CUTS  SHAVES  OPINIONS";
    t.cols = 2;
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.85f, 2.95f, 2, 3, 1.0f, Head::Arch, kLime, kMint * .5f);
    w.raise();
    const Face f = w.outer(v, 0);    // the pole turns as long as the shop is open
    NyPart& pole = w.h.form(.4f, 0);
    for (float y : { 1.32f, 2.24f })
        lathe(pole.of(K::Chrome), f.at(.42f, y, .19f), { { .11f, 0 }, { .12f, .03f }, { .12f, .07f }, { .06f, .13f }, { 0, .14f } }, kChrome, 12);
    crate(pole.of(K::Chrome), f, .36f, .48f, 1.62f, 1.92f, .01f, .10f, kChrome * .8f, 0);
    w.moves(Mv::Pole, { f.at(.42f, 1.45f, .19f), f.r, f.n, 0 }, .085f, .80f);
    neon(w, facingTo(w.h.at(2.2f, 0, .60f), plan.in * -1.0f), 0, 2.15f, .17f, "WALK IN", 0, Vec3(.25f, .6f, 1.0f));

    // ---- three chairs before the long mirror, on the right
    const Face M = w.wallAt(hall, 1, 5.4f);
    NyPart& mq = w.thing(M);
    crate(mq.of(K::Marble), M, -3.4f, 3.4f, .82f, .88f, 0, .42f, kMarble, 0);
    crate(mq.of(K::Varnished), M, -3.4f, 3.4f, .08f, .82f, .02f, .36f, kWalnut * 1.7f, 0);
    solidOn(w.s, M, -3.4f, 3.4f, 0, .88f, 0, .42f);
    for (int i = 0; i < 12; ++i) {
        const float x = -3.12f + .567f * (float)i;
        crate(mq.of(K::Varnished), M, x - .24f, x + .24f, .16f, .74f, .36f, .375f, kWalnut * 2.1f, 0);
        ball(mq.of(K::Bronze), M.at(x + .17f, .48f, .39f), Vec3(.018f, .018f, .018f), kBrass, 3, 6);
    }
    static const char* const who[3] = { "is being shaved, and cannot answer", "wants it like last time", "asks for a little off the ears" };
    static const char* const cuts[3] = { "strops the razor on the beat", "holds a mirror to the back of a head", "tells the one about the bishop" };
    for (int i = 0; i < 3; ++i) {
        const float x = -2.2f + 2.2f * (float)i;
        mirrorOn(w, M, x - .80f, x + .80f, 1.14f, 2.30f, kWalnut * 1.7f);
        tonics(mq, M, x - .85f, x - .30f, .88f, .13f, w.g);
        tonics(mq, M, x + .42f, x + .92f, .88f, .13f, w.g);
        lathe(mq.of(K::Stone), M.at(x, .885f, .20f), { { .16f, 0 }, { .19f, .06f }, { .17f, .06f }, { .10f, .012f }, { 0, .008f } }, kTileWhite, 14);
        rod(mq.of(K::Chrome), M.at(x, .88f, .05f), M.at(x, 1.06f, .05f), .013f, .013f, kChrome, 7);
        rod(mq.of(K::Chrome), M.at(x, 1.06f, .05f), M.at(x, 1.03f, .18f), .012f, .010f, kChrome, 7);
        const Face c = w.free(u1 - 1.60f, 5.4f - x, kToRight, kFoot);
        barberChair(w, c, i == 1 ? Vec3(.10f, .18f, .13f) : kRed * .7f, i == 0 ? .55f : .16f);
        if (i == 2) sit(w, c, 0, 0, "The third chair: sit still");
        else w.person(c, 0, 0, Act::Sit, who[i], true);
        w.person(w.free(u1 - 2.35f, 5.4f - x + .25f, kToRight, kFoot), 0, 0, Act::Work, cuts[i], true);
        block(mq.of(K::Plaster), M.at(x - .55f, .60f, .385f), M.r * .035f, kUp * .22f, M.n * .006f, Vec3(.14f, .07f, .035f));    // the strop
        for (int k = 0; k < 9; ++k) {
            const float a = 2.4f * (float)k, r = .10f * std::sqrt((float)k);
            const Vec3 h = c.at(r * std::sin(a), .006f, -.42f + .5f * r * std::cos(a));
            rod(w.thing(c).of(K::Plaster), h, h + Vec3(.05f * std::sin(5 * a), .002f, .05f * std::cos(5 * a)), .006f, .003f,
                i == 1 ? Vec3(.10f, .06f, .03f) : kSlate, 4);
        }
    }
    serve(w, M, -1.1f, 1.0f, NyUse::Shop, 6, "Enzo's Barber Shop");
    // ---- where one waits: the bench, old magazines, a hat stand, the picture of a cyclist
    const Face L = w.wallAt(hall, 3, 5.6f);
    for (int i = 0; i < 6; ++i) {
        const Face c = shifted(L, -2.0f + .72f * (float)i, .36f);
        chair(w.thing(L), c, Seat::Slat, kWalnut * 1.8f);
        if (i == 1 || i == 4) w.person(c, 0, 0, Act::Sit, i == 1 ? "reads a magazine from another year" : "does not need a haircut at all", true);
    }
    sit(w, shifted(L, .16f, .36f), 0, 0, "Next but one at Enzo's");
    pictures(w, L, -3.3f, -.9f, 1.95f, 6, 31);
    painting(w.h, L, .2f, 1.62f, .9f, .75f, Picture::Portrait, kGold);
    pictures(w, L, 1.1f, 3.2f, 1.95f, 5, 32);
    shelving(w, w.wallAt(hall, 3, 9.6f), -.75f, .75f, 1.9f, .26f, 5, Stock::Jars, Stock::Bottles, kWalnut * 1.6f);
    menu(w, w.wallAt(hall, 3, 10.95f), 0, 1.25f, .8f, 1.1f, "PRICES", kCream, kRed);
    radiator(w, w.wallAt(hall, 3, 1.6f), -.5f, .5f);
    clockOn(w, w.wallOf(hall, 2), w.x(hall, 2, 2.6f), 2.6f, .22f);
    hangCoats(w, w.wallAt(hall, 2, 2.2f), -1.2f, 1.2f, 7);
    squareTable(w, w.free(1.0f, 10.4f, kToRight, kFoot), .8f, .5f, kWalnut, 0);
    for (int i = 0; i < 9; ++i)
        crate(w.h.thing(1.0f, 10.4f).of(K::Plaster),
            w.free(1.0f + .06f * std::sin(3.0f * (float)i), 10.4f + .2f * (float)(i % 3 - 1), kToRight, kFoot), -.10f, .10f,
            .752f + .010f * (float)(i / 3), .761f + .010f * (float)(i / 3), -.13f, .13f,
            i % 3 == 0   ? kRed
            : i % 3 == 1 ? kTeal * 2.0f
                         : kPaper,
            0);
    for (float d : { 2.6f, 5.4f, 8.2f }) globe(w, 4.4f, 3.4f, d, .16f, 52, .55f);
    ceilingFan(w, 2.4f, 3.4f, 6.6f, .62f);
    // ---- the card room: smoke, a lamp low over green cloth, a radio that knows only horses
    const Vec3 c0 = w.h.at(3.0f, kFoot, 14.9f);
    NyPart& q = w.h.things.at(c0);
    lathe(q.of(K::Wood), c0, { { .30f, 0 }, { .10f, .05f }, { .09f, .66f }, { .66f, .71f }, { .68f, .75f }, { .64f, .76f }, { 0, .76f } },
        kWalnut * 1.5f, 18);
    lathe(q.of(K::Plaster), c0 + kUp * .763f, { { .60f, 0 }, { 0, .002f } }, Vec3(.04f, .20f, .10f), 18);
    w.s.solid(2.5f, 3.5f, kFoot, kFoot + .76f, 14.4f, 15.4f, Surface::Wood);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5.0f + .3f;
        const Vec3 d(std::sin(a), 0, std::cos(a)), s(d.z, 0, -d.x);
        const Face c = facingTo(c0 + d * 1.0f, d * -1.0f);
        chair(q, c, Seat::Slat, kWalnut * 1.8f);
        if (i == 3) sit(w, c, 0, 0, "They will deal you in");
        else
            w.person(c, 0, 0, Act::Sit,
                i == 0   ? "holds two pairs and a straight face"
                : i == 1 ? "has folded, and is sulking"
                : i == 2 ? "deals from the top, mostly"
                         : "counts the pot again",
                true);
        for (int k = 0; k < 5; ++k) {
            const Vec3 at = c0 + d * (.40f + .004f * (float)k) + s * (.045f * (float)(k - 2)) + kUp * (.768f + .0045f * (float)k);
            facing(q.of(K::Plaster), kUp, at - s * .03f - d * .045f, at + s * .03f - d * .045f, at + s * .03f + d * .045f, at - s * .03f + d * .045f,
                i == 1 ? kRed * .8f : kPaper);
        }
        for (int k = 0; k < 2 + i; ++k)
            lathe(q.of(K::Plaster), c0 + d * .28f - s * .16f + kUp * (.768f + .008f * (float)k), { { .02f, 0 }, { .02f, .007f }, { 0, .007f } },
                k % 2 ? kRed : kNavy * 3.0f, 8);
    }
    dish(w, 3.0f, 2.9f, 14.9f, 60, Vec3(.05f, .22f, .11f), 1.05f);
    shelving(w, w.wallAt(back, 1, 16.0f), -1.4f, 1.4f, 1.9f, .32f, 4, Stock::Bottles, Stock::Packs, kWalnut * 1.4f);
    fridge(w, w.wallAt(back, 2, 1.2f), 0, kMint * 1.2f);
    sinkUnit(w, w.wallAt(back, 2, 3.0f), -.7f, .7f, kCream);
    pictures(w, w.wallAt(back, 3, 14.4f), -1.8f, 1.8f, 1.6f, 9, 33);
    sofa(w, shifted(w.wallAt(back, 3, 13.0f), 0, .46f), 1.6f, Vec3(.24f, .14f, .07f));
    crate(w.h.thing(6.3f, 13.0f).of(K::Varnished), w.wallAt(back, 1, 13.4f), -.28f, .28f, 1.05f, 1.32f, .02f, .24f, kWalnut * 2,
        0);    // the radio, on a bracket
    for (int i = 0; i < 6; ++i)
        crate(w.h.thing(6.3f, 13.0f).of(K::Plaster), w.wallAt(back, 1, 13.4f), -.24f + .055f * (float)i, -.205f + .055f * (float)i, 1.10f, 1.27f,
            .24f, .246f, kCream * .7f, 0);
    lathe(w.h.thing(6.3f, 13.0f).of(K::Bronze), w.wallAt(back, 1, 13.4f).at(.17f, 1.13f, .24f), { { .035f, 0 }, { .03f, .05f }, { 0, .05f } }, kBrass,
        9);
    look(w, w.wallAt(back, 1, 13.4f), 0, .85f, "The radio: only horses");
    bulkhead(w, w.outer(v, 2), w.on(v, 2, 5.5f), 2.75f, 40);
    w.label("Enzo's Barber Shop", 3.5f, 4);
}

// ================================ Iron Swallow ===============================
void tattooist(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Tattoo);
    const float W = plan.w, u0 = .28f, u1 = W - .28f;
    const int v = w.volume({ 0, W, 0, 6.9f, .10f, 18.9f }, K::Brick, kBrickDark, .7f);
    Finish shop = finish(Vec3(.06f, .11f, .13f), 1.05f, Vec3(.34f, .05f, .04f), Ground::Checks, Vec3(.36f, .06f, .045f), kBlack * 1.8f);
    shop.grain = .40f;
    shop.ceiling = Vec3(.44f, .40f, .32f);
    Finish clean = finish(kTileWhite * .96f, 1.7f, kTileWhite, Ground::Checks, kTileWhite * .88f, kTeal * 2.2f);
    clean.dress.dadoSkin = K::Stone;
    clean.grain = .30f;
    const int hall = w.space({ u0, u1, kFoot, 3.4f, .42f, 7.2f }, shop, "Iron Swallow Tattoo", .2f, .5f);
    const int work = w.space({ u0, u1, kFoot, 3.1f, 7.5f, 18.5f }, clean, "The needles at Iron Swallow", .26f, .55f);
    w.door(hall, 2, 1.2f, 2.5f, 2.3f, Vec3(.34f, .05f, .04f), .10f);
    Front t{ "IRON SWALLOW TATTOO", Vec3(.05f, .06f, .075f), Vec3(.34f, .05f, .04f), kCream, 1.0f, 2.2f };
    t.pane = "NO NAMES OF LOVERS";
    t.cols = 2;
    shopFront(w, v, hall, t);
    upstairs(w, v, 3.9f, 3.0f, 1, 3, .95f, Head::Brow, kLimeDark, kBlack * 2.5f);
    w.raise();
    // Over the pavement a swallow cut from boiler plate, its wings wide as a man's arms.
    const Face f = w.outer(v, 0);
    NyPart& bq = w.h.form(W - 1.2f, 0);
    const float bx = W - 1.25f;
    beam(bq.of(K::Ironwork), f.at(bx, 5.05f, 0), f.at(bx, 5.05f, 1.35f), .022f, kIron);
    for (float d : { .45f, 1.1f }) beam(bq.of(K::Ironwork), f.at(bx, 5.05f, d), f.at(bx, 4.78f, d), .010f, kIron);
    static const float wing[][6] = { { .75f, 4.45f, .05f, 4.95f, .60f, 4.62f }, { .75f, 4.45f, 1.50f, 4.90f, .92f, 4.60f },
        { .55f, 4.65f, .98f, 4.66f, .72f, 4.20f }, { .92f, 4.72f, 1.22f, 4.60f, .85f, 4.52f }, { .72f, 4.35f, .30f, 3.85f, .62f, 4.32f },
        { .74f, 4.35f, .62f, 3.80f, .80f, 4.40f } };
    int k = 0;
    for (const auto& a : wing) {
        for (float s : { -1.0f, 1.0f }) {
            const float x = bx + s * (.012f + .005f * (float)k);
            tri(bq.of(K::Metal), f.r * s, f.at(x, a[1], a[0]), f.at(x, a[3], a[2]), f.at(x, a[5], a[4]),
                k == 2 ? Vec3(.42f, .07f, .05f) : kSwallow * (1.2f + .15f * (float)k));
        }
        ++k;
    }

    // ---- the front: walls papered with flash, a sofa, a counter with rings
    const Face L = w.wallAt(hall, 3, 3.8f), R = w.wallAt(hall, 1, 3.8f);
    for (int i = 0; i < 12; ++i) flash(w, L, -2.55f + .92f * (float)(i % 6), 1.18f + 1.0f * (float)(i / 6), .74f, .90f, i);
    for (int i = 0; i < 6; ++i) flash(w, R, -2.55f + .92f * (float)i, 2.18f, .74f, .90f, 12 + i);
    look(w, L, -.3f, .95f, "Flash: pick one, live with it");
    w.person(L, -1.3f, .95f, Act::Look, "has been choosing since Tuesday");
    sofa(w, shifted(L, 1.6f, .50f), 1.9f, Vec3(.20f, .04f, .04f));
    w.person(shifted(L, 1.2f, .58f), 0, 0, Act::Sit, "has brought a friend for courage", true);
    const Face C = w.free(u1 - 1.45f, 4.0f, kToLeft, kFoot);
    showcase(w, C, -1.35f, 1.35f, 1.05f, .5f, Vec3(.34f, .05f, .04f), Stock::Gadgets);
    till(w.thing(C), turnedBack(shifted(C, .9f, -.25f)), 0, 1.05f, 0);
    w.person(C, -.2f, -.85f, Act::Work, "asks twice whether you are sure", true);
    shelving(w, R, -1.3f, 1.3f, 1.05f, .30f, 2, Stock::Books, Stock::Books, kBlack * 2);
    globe(w, 2.4f, 3.4f, 2.4f, .14f, 45, .6f);
    globe(w, 2.4f, 3.4f, 5.4f, .14f, 45, .6f);
    out.lamps.push_back({ C.at(0, 2.7f, .1f), Vec3(1.0f, .70f, .42f), 40, 6, 76, 30 });
    neon(w, w.wallAt(hall, 2, 4.5f), 0, 2.45f, .24f, "IT HURTS", .02f, Vec3(1.0f, .16f, .20f));
    // ---- the work: two couches behind half walls, trays, lamps on arms, a wall of ink
    for (int i = 0; i < 2; ++i) {
        const float z = 9.6f + 4.2f * (float)i;
        const Face c = w.free(4.35f, z, kToRight, kFoot);    // a couch that tips, its head to the wall
        NyPart& q = w.thing(c);
        lathe(q.of(K::Brushed), c.o, { { .34f, 0 }, { .34f, .05f }, { .09f, .09f }, { .09f, .50f }, { 0, .50f } }, kSteel, 14);
        crate(q.of(K::Moulded), c, -.30f, .30f, .50f, .62f, -.95f, .25f, kBlack * 1.7f, 0);
        block(q.of(K::Plaster), c.at(0, .76f, .56f), c.r * .30f, normalize(kUp - c.n * .45f) * .055f, normalize(c.n + kUp * .45f) * .36f,
            kBlack * 1.9f);
        crate(q.of(K::Paper), c, -.27f, .27f, .622f, .628f, -.93f, .20f, kPaper, 0);    // paper drawn over it
        solidOn(w.s, c, -.32f, .32f, 0, .66f, -.97f, .85f, Surface::Wood);
        const Face s = w.free(4.1f, z - .85f, kToBack, kFoot);
        chair(q, s, Seat::Stool, kRed);
        w.person(s, 0, 0, Act::Sit, i ? "draws a rose on a sailor" : "wipes, leans in, buzzes", true);
        w.person(c, 0, -.25f, Act::Sit, i ? "looks at the ceiling very hard" : "says it does not hurt", true);
        // The trolley: caps of ink, two machines, a roll of paper.
        const Face y = w.free(2.75f, z - .55f, kToFront, kFoot);
        crate(q.of(K::Brushed), y, -.32f, .32f, .74f, .77f, -.22f, .22f, kSteel, 0);
        crate(q.of(K::Brushed), y, -.32f, .32f, .30f, .33f, -.22f, .22f, kSteel, 0);
        for (float x : { -.29f, .29f })
            for (float d : { -.19f, .19f }) rod(q.of(K::Chrome), y.at(x, .03f, d), y.at(x, .95f, d), .012f, .012f, kChrome, 6);
        solidOn(w.s, y, -.32f, .32f, 0, .78f, -.22f, .22f, Surface::ThinMetal);
        static const Vec3 ink_[6] = { { .03f, .03f, .035f }, { .55f, .05f, .04f }, { .05f, .30f, .16f }, { .06f, .16f, .48f }, { .72f, .50f, .06f },
            { .40f, .12f, .36f } };
        for (int j = 0; j < 8; ++j)
            lathe(
                q.of(K::Plaster), y.at(-.25f + .07f * (float)j, .77f, .10f), { { .014f, 0 }, { .018f, .022f }, { 0, .018f } }, ink_[(j + i) % 6], 6);
        for (int j = 0; j < 2; ++j) {
            const Vec3 a = y.at(-.12f + .20f * (float)j, .80f, -.08f);
            crate(q.of(K::Brushed), { a, y.r, y.n, 0 }, -.03f, .03f, -.02f, .04f, -.04f, .04f, j ? kBrass : kSteel, 0);
            rod(q.of(K::Chrome), a + y.n * .04f, a + y.n * .13f, .010f, .004f, kChrome, 6);
        }
        rod(q.of(K::Paper), y.at(.20f, .77f, -.10f), y.at(.20f, .97f, -.10f), .055f, .055f, kPaper, 10);
        // The lamp on its jointed arm.
        const Vec3 a = c.at(-.75f, .05f, .55f), b = a + kUp * 1.55f, d = c.at(-.30f, 1.95f, .25f), e = c.at(-.02f, 1.55f, -.05f);
        lathe(q.of(K::Enamel), a - kUp * .05f, { { .19f, 0 }, { .19f, .03f }, { .03f, .05f }, { 0, .05f } }, kBlack * 1.6f, 11);
        beam(q.of(K::Enamel), a, b, .012f, kBlack * 1.6f);
        beam(q.of(K::Enamel), b, d, .010f, kBlack * 1.6f);
        beam(q.of(K::Enamel), d, e, .010f, kBlack * 1.6f);
        lathe(q.of(K::Enamel), e - kUp * .10f, { { .12f, 0 }, { .05f, .10f }, { 0, .12f } }, kRed, 11);
        ball(q.glow, e - kUp * .08f, Vec3(.045f, .04f, .045f), kDay, 3, 7);
        w.h.lamp(e - kUp * .22f, 26, 4.0f, kDay);
        if (i == 0) {    // the half wall between them
            w.s.box(w.h.form(4.5f, 11.7f).of(K::Wood), 2.9f, u1, kFoot, kFoot + 1.35f, 11.60f, 11.72f, Vec3(.34f, .05f, .04f));
            w.s.solid(2.9f, u1, kFoot, kFoot + 1.35f, 11.58f, 11.74f, Surface::Wood);
            for (int j = 0; j < 5; ++j)
                nyshop::plant(
                    w.pen(w.free(3.3f + .75f * (float)j, 11.66f, kToFront, kFoot)), w.g, 0, 1.35f, 0, .28f, j % 2 ? kTeal * 2 : kRust * 1.6f);
        }
        painting(w.h, w.wallAt(work, 1, z), 0, 1.75f, .95f, .75f, i ? Picture::Strokes : Picture::Portrait, kBlack * 2);
    }
    const Face I = w.wallAt(work, 3, 12.6f);
    for (int r = 0; r < 4; ++r) {    // every colour there is, in squeeze bottles
        crate(w.thing(I).of(K::Softwood), I, -2.0f, 2.0f, 1.10f + .30f * (float)r, 1.12f + .30f * (float)r, .004f, .12f, kPine, 0);
        for (int i = 0; i < 30; ++i) {
            const float h = (float)i / 30.0f;
            const Vec3 hue(
                .36f + .30f * std::cos(TWO_PI * h), .30f + .26f * std::cos(TWO_PI * (h - .33f)), .30f + .26f * std::cos(TWO_PI * (h - .66f)));
            lathe(w.h.things.at(I.at(-1.9f + .13f * (float)i, 0, 0)).of(K::Plaster), I.at(-1.9f + .131f * (float)i, 1.12f + .30f * (float)r, .062f),
                { { .030f, 0 }, { .031f, .12f }, { .010f, .16f }, { .006f, .20f }, { 0, .20f } }, hue * (.35f + .22f * (float)r), 7);
        }
    }
    look(w, I, .2f, .9f, "A hundred and twenty bottles of ink");
    basin(w, w.wallAt(work, 3, 9.0f), 0, true);
    sinkUnit(w, w.wallAt(work, 3, 16.4f), -1.2f, 1.2f, kTileWhite);
    desk(w, w.free(5.2f, 17.0f, kToFront, kFoot), 1.5f, Desk::Clerk, false);
    papers(w.h.thing(5.2f, 17.0f).of(K::Plaster), w.free(5.2f, 17.0f, kToFront, kFoot), -.2f, .76f, -.35f, 6, 91);
    w.person(w.free(5.2f, 18.1f, kToFront, kFoot), 0, 0, Act::Work, "traces a dragon for tomorrow", true);
    board(w, w.wallAt(work, 2, 3.4f), 0, 1.82f, 1.8f, 1.0f, false);
    // Drawings to choose from down the free wall, the steriliser, a plan chest of stencils, a settee for friends.
    for (int i = 0; i < 5; ++i) flash(w, w.wallAt(work, 3, 11.9f), -.95f + .92f * (float)i - .9f, 2.28f, .74f, .66f, 21 + i);
    const Face Z = w.wallAt(work, 1, 11.0f);
    NyPart& zq = w.thing(Z);
    crate(zq.of(K::Metal), Z, -.42f, .42f, 0, .86f, .01f, .50f, kTileWhite * .9f, kNoFoot);
    crate(zq.of(K::Brushed), Z, -.36f, .30f, .86f, 1.30f, .04f, .46f, kSteel, 0);
    rod(zq.of(K::Chrome), Z.at(-.06f, 1.08f, .46f), Z.at(-.06f, 1.08f, .49f), .17f, .16f, kChrome, 16);
    for (int i = 0; i < 4; ++i)
        beam(zq.of(K::Metal), Z.at(-.06f, 1.08f, .51f),
            Z.at(-.06f + .12f * std::cos(1.57f * (float)i), 1.08f + .12f * std::sin(1.57f * (float)i), .51f), .008f, kBlack * 2);
    crate(zq.glow, Z, .20f, .24f, 1.20f, 1.23f, .461f, .466f, Vec3(1, .25f, .08f), 0);
    solidOn(w.s, Z, -.42f, .42f, 0, 1.30f, 0, .52f, Surface::Metal);
    const Face S2 = w.free(1.5f, 17.9f, kToFront, kFoot);
    NyPart& sq = w.thing(S2);
    for (int i = 0; i < 6; ++i) {
        crate(sq.of(K::Wood), S2, -.58f, .58f, .06f + .13f * (float)i, .18f + .13f * (float)i, -.36f, .36f, kOak * 1.4f, 0);
        for (float x : { -.3f, .3f })
            crate(sq.of(K::Bronze), S2, x - .06f, x + .06f, .11f + .13f * (float)i, .13f + .13f * (float)i, .36f, .38f, kBrass, 0);
    }
    papers(sq.of(K::Plaster), S2, -.1f, .845f, 0, 7, 97);
    solidOn(w.s, S2, -.58f, .58f, 0, .84f, -.36f, .38f);
    look(w, S2, 0, .85f, "Forty years of hearts, filed by name");
    for (float d : { 9.4f, 13.6f, 17.0f }) tubes(w, 3.2f, 3.1f, d, 1.4f, true, 56);
    w.label("Iron Swallow Tattoo", 3.4f, 4);
}
}}    // namespace pm::kingsin
