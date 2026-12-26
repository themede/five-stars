// NyVenueGrocer.cpp - Kettle's Market: a supermarket of the fifties, green enamel outside,
// strip light inside; fruit by the door, five tills whose belts run, a cold store behind.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHall = 5.4f, kBackV = 29.0f, kTillV = 4.5f;                    // the ceiling, the end of the shop, the near end of the tills
const float kTillU[5] = { 8.6f, 11.1f, 13.6f, 16.1f, 18.6f }, kAisle[4] = { 8.4f, 11.9f, 15.4f, 18.9f };
const Vec3 kEnamel(.10f, .38f, .28f), kButter(.68f, .58f, .32f), kSpit(2.1f, 1.05f, 21.6f);       // where the chickens turn

// Fruit on a stepped bench, each crate under its price.
void greens(VenueHouse& w, const Face& f, float len, int rows, uint32_t seed) {
    Pen p = w.pen(f);
    Dice g(seed);
    static const Vec3 fruit[9] = { { .60f, .06f, .04f }, { .72f, .34f, .03f }, { .28f, .46f, .08f }, { .70f, .58f, .08f }, { .32f, .08f, .22f },
                                   { .16f, .34f, .08f }, { .66f, .48f, .20f }, { .52f, .22f, .06f }, { .58f, .62f, .30f } };
    const float h = .5f * len;
    for (int r = 0; r < rows; ++r) {
        const float y = .55f + .20f * (float)(rows - 1 - r), z = .28f + .50f * (float)r;
        p.slab(K::Wood, -h, h, 0, y, z - .25f, z + .25f, kEnamel * .7f, 1 | 2 | 16);
        for (int i = 0; i < (int)(len / .72f); ++i) {
            const float x = -h + .36f + .72f * (float)i;
            shop::crate(p, g, x, y, z, .33f, .23f, .16f, fruit[(i * 2 + r * 3 + (int)(seed % 5)) % 9]);
            if ((i + r) % 2 == 0) priceCard(p.of(K::Paper), { p.f.at(x, y + .20f, z - .16f), p.f.x, p.f.z, 0 }, 0, 0, 0, .17f, kPaper);
        }
    }
    p.solid(-h, h, 0, .72f + .2f * (float)(rows - 1), 0, .53f + .5f * (float)(rows - 1));
}
void checkout(VenueHouse& w, float u, int n) {
    // A lane runs along v: the customer on the left of it (seen from the shop), the cashier on the right.
    const Face f = w.stand(u, kFoot, kTillV + 1.4f, kToLeft);                 // its front is the customer's side, x runs to the street
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    crate(m, f, -1.4f, 1.4f, .10f, .86f, -.62f, 0, kEnamel, kNoFoot);
    crate(m, f, -1.42f, 1.42f, .86f, .92f, -.64f, .02f, kChrome, 0);
    facing(c, kUp, f.at(-1.36f, .925f, -.56f), f.at(.34f, .925f, -.56f), f.at(.34f, .925f, -.06f), f.at(-1.36f, .925f, -.06f), kRubber * 1.4f);
    for (int i = 0; i < 3; ++i) bar(m, f, -1.38f, 1.38f, .22f + .18f * (float)i, .25f + .18f * (float)i, 0, .02f, kChrome, 0);
    crate(m, f, .55f, 1.0f, .92f, 1.22f, -.60f, -.30f, kButter, 0);                                        // the till
    panel(q.glow, turnedBack(shifted(f, .775f, -.61f)), -.16f, .16f, 1.24f, 1.36f, 0, kNeonGreen * .5f);
    crate(m, f, .59f, .96f, 1.22f, 1.40f, -.60f, -.54f, kBlack * 2, 0);
    solidOn(w.s, f, -1.42f, 1.42f, 0, .92f, -.64f, .02f, Surface::Metal);
    rod(m, f.at(1.2f, .92f, -.5f), f.at(1.2f, 2.75f, -.5f), .022f, .022f, kChrome, 7);    // the number on its pole, lit when the lane is open
    const Vec3 lit = n == 3 ? Vec3(.12f, .13f, .13f) : kWarm * .8f;
    crate(m, f, 1.0f, 1.4f, 2.6f, 3.0f, -.6f, -.4f, kBlack * 2, 0);
    for (float e : { 1.0f, -1.0f }) {
        const Face s = e > 0 ? shifted(f, 1.2f, -.4f) : turnedBack(shifted(f, 1.2f, -.6f));
        panel(n == 3 ? c : q.glow, s, -.17f, .17f, 2.63f, 2.97f, .008f, lit);
        print(c, s, 0, 2.70f, .2f, std::to_string(n + 1), .014f, kBlack);
    }
    for (int i = 0; i < 6; ++i)
        crate(c, f, 1.08f + .02f * (float)(i & 1), 1.3f, .925f + .012f * (float)i, .935f + .012f * (float)i, -.4f, -.08f,
              kCard * 1.2f);    // paper bags
    for (int i = 0; i < 8; ++i)
        bar(c, f, -.95f + .11f * (float)i, -.86f + .11f * (float)i, .50f, .74f, .021f, .07f, i % 3 == 0 ? kRed : i % 3 == 1 ? kButter : kNavy * 2, 0);
    if (n == 3) return;
    w.person(turnedBack(shifted(f, .5f, -1.02f)), 0, 0, Act::Work, "at the till", true);
    w.person(f, .55f, .55f, Act::Stand, "paying", true);
    w.person({ f.o, f.n * -1.0f, f.r, 0 }, -.55f, -1.0f, Act::Stand, "waiting at the till");
}
// A pyramid of tins; the top one has been taken.
void pyramid(VenueHouse& w, float u, float v, int base, const Vec3& tin, const Vec3& band) {
    const Face f = w.stand(u, kFoot, v, kToFront);
    NyPart& q = w.thing(f);
    const float r = .055f, h = .13f;
    for (int k = 0; k < base - 1; ++k) {
        const int n = base - k;
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
            if (i && j && i < n - 1 && j < n - 1) continue;                                                 // nobody sees the inner ones
            const Vec3 o = f.at(((float)i - .5f * (float)(n - 1)) * 2.1f * r, .12f + h * (float)k, ((float)j - .5f * (float)(n - 1)) * 2.1f * r);
            lathe(q.of(K::Plaster), o, { { r, 0 }, { r, h } }, (i + j + k) & 1 ? tin : band, 6);
            facing(q.of(K::Metal), kUp, o + Vec3(-.7f * r, h, -.7f * r), o + Vec3(.7f * r, h, -.7f * r), o + Vec3(.7f * r, h, .7f * r),
                   o + Vec3(-.7f * r, h, .7f * r), kChrome);
        }
    }
    const float half = 1.08f * r * (float)base;
    crate(q.of(K::Wood), f, -half, half, 0, .12f, -half, half, kEnamel, kNoFoot);
    solidOn(w.s, f, -half, half, 0, .12f + .07f * (float)base, -half, half, Surface::ThinMetal);
}
void cart(VenueHouse& w, const Face& f, int nested) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    for (int k = 0; k < nested; ++k) {
        const Face c = shifted(f, 0, -.24f * (float)k);
        for (float x : { -.26f, .26f }) {
            beam(m, c.at(x, .12f, .40f), c.at(x, .12f, -.40f), .014f, kChrome);
            beam(m, c.at(x, .12f, -.36f), c.at(x, 1.0f, -.46f), .014f, kChrome);
            for (float d : { -.36f, .36f }) ball(q.of(K::Moulded), c.at(x, .06f, d), Vec3(.03f, .06f, .06f), kRubber, 3, 6);
            for (int i = 0; i < 5; ++i)
                beam(m, c.at(x, .50f + .10f * (float)i, -.42f), c.at(.86f * x, .52f + .085f * (float)i, .42f), .006f, kChrome);
        }
        for (int i = 0; i < 5; ++i) beam(m, c.at(-.22f + .11f * (float)i, .50f, -.40f), c.at(-.19f + .095f * (float)i, .52f, .42f), .006f, kChrome);
        for (int i = 0; i < 5; ++i) beam(m, c.at(-.22f, .52f + .085f * (float)i, .42f), c.at(.22f, .52f + .085f * (float)i, .42f), .006f, kChrome);
        rod(q.of(K::Moulded), c.at(-.27f, 1.0f, -.46f), c.at(.27f, 1.0f, -.46f), .018f, .018f, kRed, 6);
    }
    solidOn(w.s, f, -.28f, .28f, 0, 1.0f, -.46f - .24f * (float)(nested - 1), .44f, Surface::ThinMetal);
}
// The butcher and the fish: one run of glass with ice in it, a tiled wall, things on hooks.
void freshRun(VenueHouse& w, int hall) {
    const float y = kFoot, v = 26.6f;
    const Face f = w.stand(11.6f, y, v, kToFront);
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster), &g = q.of(K::Metal);
    crate(q.of(K::Stone), f, -7.2f, 7.2f, 0, .72f, -.9f, 0, kTileWhite, kNoFoot);
    for (int i = 0; i < 24; ++i) bar(c, f, -7.2f + .6f * (float)i, -6.9f + .6f * (float)i, .30f, .60f, 0, .012f, i & 1 ? kEnamel : kRed, 0);
    facing(c, kUp + f.n * .25f, f.at(-7.15f, .92f, -.85f), f.at(7.15f, .92f, -.85f), f.at(7.15f, .74f, -.05f), f.at(-7.15f, .74f, -.05f),
           Vec3(.60f, .68f, .70f));    // ice
    crate(m, f, -7.2f, 7.2f, 1.22f, 1.26f, -.9f, -.35f, kChrome, 0);
    for (int i = 0; i <= 8; ++i) crate(m, f, -7.2f + 1.78f * (float)i, -7.16f + 1.78f * (float)i, .72f, 1.22f, -.05f, -.01f, kChrome, 0);
    for (int i = 0; i < 8; ++i)
        for (int k = 0; k < 2; ++k)
            beam(g, f.at(-6.4f + 1.78f * (float)i + .3f * (float)k, .76f, -.02f), f.at(-6.2f + 1.78f * (float)i + .3f * (float)k, 1.2f, -.30f), .004f,
                 kCool * .6f);
    solidOn(w.s, f, -7.2f, 7.2f, 0, 1.26f, -.9f, 0, Surface::Stone);
    Dice d(77);
    auto ice = [&](float z) { return .92f + (z + .85f) * -.225f; };
    for (int i = 0; i < 26; ++i) {                                 // left the fish, right the meat
        const float x = -6.9f + .54f * (float)i, z = i & 1 ? -.62f : -.30f;
        if (i < 12) {
            const Vec3 skin = i % 3 == 0 ? Vec3(.58f, .28f, .20f) : Vec3(.40f, .45f, .48f);
            const Vec3 o = f.at(x, ice(z) + .04f, z);
            blob(c, o, f.r * .20f, kUp * .045f, f.n * .07f, skin, 4, 7);
            for (float e : { 1.0f, -1.0f }) tri(c, kUp * e, o + f.r * .17f, o + f.r * .30f + f.n * .07f, o + f.r * .30f - f.n * .07f, skin * .8f);
            ball(c, o - f.r * .15f + kUp * .02f + f.n * .04f, Vec3(.012f, .012f, .012f), kBlack, 2, 4);
        } else if (i % 3 == 0)
            for (int k = 0; k < 5; ++k)
                rod(c, f.at(x - .16f, ice(z) + .03f, z - .1f + .05f * (float)k), f.at(x + .16f, ice(z) + .03f, z - .1f + .05f * (float)k), .022f,
                    .022f, Vec3(.50f, .20f, .14f), 6);
        else {
            crate(c, f, x - .20f, x + .20f, ice(z) - .02f, ice(z) + .02f, z - .12f, z + .12f, kTileWhite * .9f, 0);
            for (int k = 0; k < 3; ++k)
                blob(c, f.at(x - .11f + .11f * (float)k, ice(z) + .04f, z), f.r * .07f + kUp * .02f, kUp * .02f, f.n * .10f,
                     Vec3(.50f, .08f, .07f) * d.in(.8f, 1.2f), 3, 6);
        }
        if (i % 3 == 1) priceCard(c, { f.at(x + .27f, ice(z) + .05f, z + .08f), f.r, f.n, 0 }, 0, 0, 0, .13f, kPaper);
    }
    const Face b = w.wallOf(hall, 2);
    const float x0 = w.x(hall, 2, 18.8f), x1 = w.x(hall, 2, 4.4f);
    bar(w.of3(b.at(.5f * (x0 + x1), 0, 0), K::Stone), b, std::min(x0, x1), std::max(x0, x1), .3f, 2.5f, .03f, .05f, kTileWhite, 0);
    Mesh& t = w.of3(b.at(.5f * (x0 + x1), 0, 0), K::Plaster);
    for (int i = 0; i < 48; ++i)
        if (i % 2) bar(t, b, std::min(x0, x1) + .3f * (float)i, std::min(x0, x1) + .3f * (float)(i + 1), 2.2f, 2.5f, .05f, .062f, kEnamel, 0);
    rod(w.of3(b.at(w.x(hall, 2, 15), 0, 0), K::Metal), b.at(w.x(hall, 2, 18.2f), 2.1f, .3f), b.at(w.x(hall, 2, 11.4f), 2.1f, .3f), .02f, .02f,
        kChrome, 7);
    for (int i = 0; i < 9; ++i) {                                  // hams and strings of sausage
        const Vec3 o = b.at(w.x(hall, 2, 17.8f - .75f * (float)i), 2.08f, .3f);
        rod(w.of3(o, K::Chrome), o, o - kUp * .08f, .006f, .006f, kChrome, 5);
        if (i % 3 < 2) blob(t, o - kUp * .34f, b.r * .11f, kUp * .27f, b.n * .10f, i & 1 ? Vec3(.46f, .16f, .09f) : Vec3(.40f, .11f, .07f), 6, 8);
        else
            for (int k = 0; k < 6; ++k)
                blob(t, o - kUp * (.12f + .12f * (float)k) + b.r * (.03f * (float)(k & 1 ? 1 : -1)), b.r * .028f, kUp * .065f, b.n * .028f,
                     Vec3(.52f, .22f, .14f), 4, 6);
    }
    buffet(w, shifted(b, w.x(hall, 2, 7.8f), .62f), -3.0f, 3.0f, .9f, .55f, K::Metal, kSteel, kChrome, 6);
    basin(w, b, w.x(hall, 2, 12.6f), false);
    signOver(w, b, w.x(hall, 2, 15.2f), 2.9f, .42f, "BUTCHER", kRed, kPaper, true);
    signOver(w, b, w.x(hall, 2, 8.0f), 2.9f, .42f, "FRESH FISH", kNavy * 2, kPaper, true);
    for (float x : { -4.6f, 3.0f }) {
        serve(w, f, x, .75f, NyUse::Shop, (int)ShopKind::Deli, x < 0 ? "The butcher at Kettle's" : "Fish at Kettle's");
    }
    for (float x : { -5.6f, -2.0f, 2.2f, 5.8f }) w.person(f, x, -1.35f, Act::Work, x < 0 ? "cutting meat" : "wrapping fish");
    for (int i = 0; i < 5; ++i) w.person(f, -6.2f + 2.9f * (float)i, .7f + .3f * (float)(i % 2), Act::Stand, "next at the counter", true);
}
void bakery(VenueHouse& w, int hall) {
    const Face l = w.wallOf(hall, 3);
    const float a = w.x(hall, 3, 14.4f), b = w.x(hall, 3, 22.8f), x0 = std::min(a, b), x1 = std::max(a, b);
    NyPart& q = w.h.things.at(l.at(.5f * (x0 + x1), 0, 0));
    buffet(w, shifted(l, 0, 2.4f), x0 + .9f, x1, 1.0f, .62f, K::Wood, kButter, kMarble, 8);
    signOver(w, l, .5f * (x0 + x1), 3.1f, .42f, "BAKERY", kOak, kPaper, true);
    Pen p = w.pen(shifted(l, .5f * (x0 + x1)));
    Dice g(31);
    shop::ShelfLook k;
    k.high = 2.1f; k.rows = 4; k.col = kOak * 1.2f; k.skin = K::Wood; k.deep = .42f;
    shop::shelves(p.in(1.0f, 0, 0), g, 4.6f, k, shop::Stock::Bread, shop::Stock::Bread);
    for (int i = 0; i < 9; ++i) {                                  // loaves in baskets on the counter, behind a sneeze glass
        const Vec3 o = l.at(x0 + 1.3f + .8f * (float)i, 1.0f, 2.1f);
        lathe(q.of(K::Wood), o, { { .20f, 0 }, { .28f, .14f }, { .25f, .14f }, { 0, .06f } }, kOak * 1.3f, 9);
        for (int j = 0; j < 4; ++j)
            blob(q.of(K::Plaster), o + Vec3(.09f * (float)(j % 2 * 2 - 1), .13f + .04f * (float)(j / 2), .07f * (float)(j / 2 * 2 - 1)), l.r * .11f,
                 kUp * .05f, l.n * .06f, Vec3(.55f, .32f, .11f) * g.in(.8f, 1.2f), 4, 7);
    }
    // The spit: an iron box with a fire behind the birds. The birds turn (moves).
    const Vec3 s = w.h.at(kSpit.x, kFoot, kSpit.z);
    const Face o = { s, l.r, l.n, 0 };
    crate(q.of(K::Brushed), o, -.62f, .62f, 0, .72f, -.42f, .32f, kSteel, kNoFoot);
    crate(q.of(K::Brushed), o, -.62f, .62f, 1.62f, 1.84f, -.42f, .32f, kSteel, 0);
    for (float x : { -.62f, .56f }) crate(q.of(K::Brushed), o, x, x + .06f, .72f, 1.62f, -.42f, .32f, kSteel, 0);
    panel(q.glow, o, -.56f, .56f, .72f, 1.62f, -.38f, Vec3(.95f, .34f, .07f) * .8f);
    solidOn(w.s, o, -.62f, .62f, 0, 1.84f, -.42f, .32f, Surface::Metal);
    w.h.lamp(o.at(0, 1.5f, 1.0f), 40, 5, Vec3(1.0f, .5f, .2f));
    serve(w, shifted(l, 0, 2.4f), x0 + 3.0f, .75f, NyUse::Shop, (int)ShopKind::Bakery, "The bakery at Kettle's");
    w.person(shifted(l, 0, 2.4f), x0 + 3.2f, -1.1f, Act::Work, "slicing a loaf");
    w.person(shifted(l, 0, 2.4f), x0 + 6.0f, .8f, Act::Look, "smelling the bread", true);
}
}

void grocer(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Grocer, out, plan, 611, 20, 44);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 6.6f, .4f, D }, K::Brick, kBrickBuff, .7f);
    w.base(house, K::Metal, kEnamel, 1.0f);
    Finish hall = finish(Vec3(.62f, .64f, .56f), 1.0f, kEnamel, Ground::Checks, Vec3(.60f, .60f, .55f), Vec3(.50f, .53f, .47f));
    hall.dress.dadoSkin = K::Metal; hall.grain = .9f; hall.dress.crown = .2f;
    const Finish stores = finish(kConcrete * 1.2f, 0, kSlate, Ground::Plain, kConcrete, kConcrete),
                 cold = finish(Vec3(.56f, .64f, .68f), 1.4f, kSteel, Ground::Tiles, kSteel * .8f, kSteel * .7f);
    const int shopFloor = w.space({ .4f, R, kFoot, kHall, .8f, kBackV }, hall, "Kettle's Market", .33f, .45f);
    const int back = w.space({ .4f, 14.0f, kFoot, 4.4f, kBackV + .35f, D - .4f }, stores, "Kettle's store room", .18f, .5f);
    const int chill = w.space({ 14.4f, R, kFoot, 3.3f, kBackV + .35f, D - .4f }, cold, "Kettle's cold store", .22f, .6f);
    const float in = 6.0f, away = 21.6f;
    for (float u : { in, away }) w.door(shopFloor, 0, u - 1.2f, u + 1.2f, 2.7f, kChrome);
    w.door(shopFloor, 2, 1.4f, 2.8f, 2.4f, kSteel);
    w.door(shopFloor, 2, 21.0f, 22.4f, 2.3f, kSteel);
    w.door(back, 1, 34.0f, 35.4f, 2.3f, kSteel);
    w.glass(shopFloor, 0, 8.0f, 13.4f, .75f, 3.9f, 4, 1, kChrome);
    w.glass(shopFloor, 0, 14.2f, 19.6f, .75f, 3.9f, 4, 1, kChrome);
    w.glass(shopFloor, 0, 1.2f, 4.0f, .75f, 3.9f, 2, 1, kChrome);
    w.windows(house, 2, 3, 22, 4, 1.6f, 2.7f, 3.9f, 3, 2);
    w.raise();

    // ---- the front: enamel, a rounded marquee, a pylon with the name on end
    const Face o = w.outer(house, 0);
    Mesh &em = w.s.fine.at(o.at(8, 0, 0)).of(K::Metal);
    for (int i = 0; i < 4; ++i) bar(em, o, 0, W, 4.32f + .12f * (float)i, 4.38f + .12f * (float)i, 0, .10f, kChrome, 0);
    bar(em, o, 0, W, 4.85f, 6.5f, 0, .14f, kEnamel, 0);
    for (float u : { in, away }) { canopy(w.s, o, u - 1.7f, u + 1.7f, 3.1f, 1.7f, kChrome * .8f); }
    neon(w.s.fine.at(o.at(11, 0, 0)), o, 12.0f, 5.05f, 1.05f, "KETTLE MARKET", .24f, kNeonRed, .13f);
    neonBox(w.s.fine.at(o.at(11, 0, 0)), o, .4f, W - .4f, 4.93f, 6.42f, .17f, kNeonGreen * .8f);
    blade(w, o, W - 1.1f, 4.0f, 10.4f, 1.6f, "FOOD", kEnamel * .7f, kNeonGold);
    for (int i = 0; i < 5; ++i) {                                  // prices painted on the glass
        const float u = 9.3f + 2.35f * (float)i + (i > 1 ? .9f : 0);
        static const char* const offer[5] = { "PLUMS 9", "MILK 12", "HAM 45", "TEA 30", "EGGS 25" };
        written(w.s.fine.at(o.at(u, 0, 0)).of(K::Paper), o, u, 2.6f + .4f * (float)(i % 2), .34f, 1.8f, offer[i], -.10f, i % 2 ? kPaper : kButter);
    }
    {
        for (float u : { 2.6f, 10.6f, 16.9f }) greens(w, shifted(o, u, .02f, -.02f), u < 5 ? 2.4f : 4.4f, 2, 90u + (uint32_t)u);
        w.person(o, 10.6f, 1.6f, Act::Look, "squeezing the plums outside", true);
        w.person(o, 17.6f, 1.6f, Act::Look, "choosing apples", true);
        w.person(o, 14.0f, 1.0f, Act::Stand, "waiting for his wife");
    }

    // ---- steel over the shop, light in rows
    for (int i = 0; i < 6; ++i) joist(w, .4f, 4.0f + 4.4f * (float)i, R, 4.0f + 4.4f * (float)i, kHall, .55f, kTileWhite * .9f);
    for (float u : { 5.0f, 12.8f, 20.6f }) duct(w, w.h.at(u, 5.0f, 2.0f), w.h.at(u, 5.0f, 26.0f), .19f, kSteel);
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 5; ++k) tubes(w, 3.0f + 4.9f * (float)i, 4.62f, 3.4f + 5.4f * (float)k, 2.4f, false, (i + k) % 2 == 0 ? 130.0f : 0.0f);
    for (float u : { 6.6f, 20.8f }) for (float v : { 8.6f, 17.4f, 24.6f }) post(w, u, kFoot, kHall, v, .10f, Post::Steel, kEnamel * 1.2f);

    // ---- fruit by the way in
    greens(w, shifted(w.wallOf(shopFloor, 3), w.x(shopFloor, 3, 8.4f)), 9.8f, 3, 3);
    greens(w, w.stand(4.6f, kFoot, 6.2f, kToFront), 2.8f, 2, 4);
    greens(w, w.stand(4.6f, kFoot, 6.2f, kToBack), 2.8f, 2, 9);
    greens(w, w.stand(4.6f, kFoot, 10.6f, kToFront), 2.8f, 2, 12);
    greens(w, w.stand(4.6f, kFoot, 10.6f, kToBack), 2.8f, 2, 15);
    {
        const Vec3 c = w.h.at(4.6f, kHall, 8.4f);                 // a scale on its chain; its pan swings a little (moves)
        rod(w.of3(c, K::Chrome), c, c - kUp * 2.9f, .008f, .008f, kChrome, 4);
        for (float e : { 1.0f, -1.0f }) {
            const Face s = w.stand(4.6f, 0, 8.4f + .08f * e, e < 0 ? kToFront : kToBack);
            rod(w.of3(c, K::Metal), s.at(0, 2.35f, -.07f), s.at(0, 2.35f, 0), .19f, .19f, kEnamel, 14);
            rod(w.of3(c, K::Paper), s.at(0, 2.35f, 0), s.at(0, 2.35f, .008f), .165f, .165f, kPaper, 14);
            beam(w.of3(c, K::Moulded), s.at(0, 2.35f, .014f), s.at(.07f, 2.46f, .014f), .008f, kRed);
        }
        serve(w, w.stand(4.6f, kFoot, 5.1f, kToFront), .6f, .55f, NyUse::Shop, (int)ShopKind::Deli, "Fruit and greens");
        w.person(w.stand(4.6f, kFoot, 8.4f, kToFront), -.7f, 0, Act::Work, "weighing beans");
        w.person(w.stand(2.9f, kFoot, 6.8f, kToRight), 0, 0, Act::Look, "choosing a melon", true);
        w.person(w.stand(2.9f, kFoot, 10.2f, kToRight), 0, 0, Act::Look, "choosing lettuces", true);
    }

    // ---- the tills, carts by the door
    for (int i = 0; i < 5; ++i) checkout(w, kTillU[i], i);
    for (int k = 0; k < 2; ++k) cart(w, w.stand(23.6f, kFoot, 2.6f + 3.4f * (float)k, kToBack), 5 + k);
    cart(w, w.stand(13.7f, kFoot, 12.0f, kToFront), 1);
    cart(w, w.stand(20.0f, kFoot, 24.6f, kToRight), 1);
    serve(w, w.stand(kTillU[0], kFoot, kTillV + 1.4f, kToLeft), 0, .6f, NyUse::Shop, (int)ShopKind::Deli, "Kettle's Market");
    {   // the horse one rides for a dime: its stand; the horse itself rocks (moves)
        const Face f = w.stand(2.6f, kFoot, 1.9f, kToRight);
        NyPart& q = w.thing(f);
        crate(q.of(K::Enamel), f, -.34f, .34f, 0, .26f, -.62f, .62f, kRed, kNoFoot);
        rod(q.of(K::Chrome), f.at(0, .26f, 0), f.at(0, .62f, 0), .06f, .05f, kChrome, 9);
        solidOn(w.s, f, -.36f, .36f, 0, 1.0f, -.64f, .64f, Surface::ThinMetal);
        w.person(f, .85f, -.3f, Act::Look, "feeding dimes to the horse", true);
    }

    // ---- the aisles, a sign over each
    static const char* const name[4] = { "1 TEA COFFEE SUGAR", "2 TINS AND SOUP", "3 SOAP AND PAPER", "4 BISCUITS SWEETS" };
    static const shop::Stock kinds[4][2] = { { shop::Stock::Packs, shop::Stock::Jars },
                                             { shop::Stock::Cans, shop::Stock::Cans },
                                             { shop::Stock::Bottles, shop::Stock::Cans },
                                             { shop::Stock::Packs, shop::Stock::Bread } };
    shop::ShelfLook k;
    k.high = 1.75f; k.rows = 4; k.col = kTileWhite; k.deep = .42f;
    for (int i = 0; i < 4; ++i) for (int part = 0; part < 2; ++part) {
        Dice g(500u + (uint32_t)(i * 2 + part));
        g.grain = 1.35f;
        shop::island(w.pen(w.stand(kAisle[i], kFoot, 13.0f + 6.7f * (float)part, kToRight)), g, 6.3f, k, kinds[i][part], kinds[i][1 - part]);
    }
    for (int i = 0; i < 4; ++i) {
        const Face f = w.stand(kAisle[i] + 1.75f, 0, 9.6f, kToFront);
        NyPart& q = w.h.form(kAisle[i] + 1.75f, 9.6f);
        crate(q.of(K::Metal), f, -1.1f, 1.1f, 3.1f, 3.62f, -.04f, .04f, kEnamel, 0);
        for (float x : { -.9f, .9f }) beam(q.of(K::Chrome), f.at(x, 3.62f, 0), f.at(x, kHall - .6f, 0), .008f, kChrome);
        written(q.of(K::Paper), f, 0, 3.27f, .18f, 2.0f, name[i], .046f, kPaper);
        written(q.of(K::Paper), turnedBack(f), 0, 3.27f, .18f, 2.0f, name[i], .046f, kPaper);
        w.person(w.stand(kAisle[i] + 1.7f, kFoot, 12.2f + 2.3f * (float)i, i & 1 ? kToLeft : kToRight), 0, 0, Act::Look, "reading a label");
        pyramid(w, kAisle[i], 23.9f, 7, i & 1 ? kRed : kNavy * 2.5f, i & 1 ? kPaper : kButter);
    }
    pyramid(w, 12.35f, 8.9f, 8, kButter, kRed);
    w.person(w.stand(kAisle[1] - 1.7f, kFoot, 18.0f, kToRight), 0, 0, Act::Work, "filling a shelf");

    // ---- cold: doors down the right, chests in the middle of the last aisle
    {
        const Face r = w.wallOf(shopFloor, 1);
        Dice g(66);
        shop::coolers(w.pen(shifted(r, w.x(shopFloor, 1, 12.6f), .05f)), g, 7.0f, Vec3(.19f, .21f, .23f));
        shop::coolers(w.pen(shifted(r, w.x(shopFloor, 1, 21.2f), .05f)), g, 7.0f, Vec3(.19f, .21f, .23f));
        for (float v : { 12.6f, 21.2f })
            for (float e : { -3.51f, 3.51f })
                crate(w.of3(r.at(w.x(shopFloor, 1, v), 0, 0), K::Metal), shifted(r, w.x(shopFloor, 1, v) + e, .05f), -.015f, .015f, 0, 2.33f, 0, .63f,
                      kEnamel, kNoFoot);
        signOver(w, r, w.x(shopFloor, 1, 16.9f), 3.0f, .42f, "MILK AND CREAM", kNavy * 2, kPaper, true);
        for (int i = 0; i < 3; ++i) {
            const Face f = w.stand(22.3f, kFoot, 11.4f + 4.0f * (float)i, kToRight);
            NyPart& q = w.thing(f);
            for (float d : { -.45f, .40f }) crate(q.of(K::Metal), f, -1.5f, 1.5f, 0, .84f, d, d + .05f, kTileWhite, kNoFoot);
            for (float x : { -1.5f, 1.45f }) crate(q.of(K::Metal), f, x, x + .05f, 0, .84f, -.40f, .40f, kTileWhite, kNoFoot);
            bar(q.glow, f, -1.45f, 1.45f, .70f, .72f, .455f, .465f, kNeonBlue * .7f, 0);
            facing(q.of(K::Plaster), kUp, f.at(-1.45f, .52f, -.4f), f.at(1.45f, .52f, -.4f), f.at(1.45f, .52f, .4f), f.at(-1.45f, .52f, .4f),
                   Vec3(.55f, .62f, .66f));
            for (int j = 0; j < 10; ++j) {
                const float x = -1.22f + .27f * (float)j, z = j & 1 ? .18f : -.18f;
                crate(q.of(K::Plaster), f, x - .11f, x + .11f, .52f, .60f + .05f * (float)(j % 3), z - .15f, z + .15f,
                      j % 4 == 0   ? kNavy * 3
                      : j % 4 == 1 ? kEnamel * 1.2f
                      : j % 4 == 2 ? kRed
                                   : kPaper);
            }
            solidOn(w.s, f, -1.5f, 1.5f, 0, .84f, -.45f, .45f, Surface::Metal);
        }
        w.person(w.stand(23.9f, kFoot, 14.0f, kToRight), 0, 0, Act::Look, "letting the cold out", true);
        w.person(w.stand(21.0f, kFoot, 19.4f, kToRight), 0, -.05f, Act::Look, "looking for peas");
    }
    freshRun(w, shopFloor);
    bakery(w, shopFloor);
    {   // the manager's notice board and the lost-and-found by the way out
        const Face r = w.wallOf(shopFloor, 1);
        board(w, r, w.x(shopFloor, 1, 5.4f), 1.2f, 1.8f, 1.1f, false);
        for (int i = 0; i < 3; ++i) bill(w, r, w.x(shopFloor, 1, 6.9f + .8f * (float)i), 1.2f, .6f, .9f, 200u + (uint32_t)i);
        extinguisher(w, r, w.x(shopFloor, 1, 4.0f));
        clockOn(w, w.wallOf(shopFloor, 0), w.x(shopFloor, 0, 13.8f), 4.55f, .32f);
    }

    // ---- behind: cartons to the ceiling, a bench, the back of the cold store
    {
        const Face b = w.wallOf(back, 2), l = w.wallOf(back, 3), r = w.wallOf(chill, 1), c = w.wallOf(chill, 2);
        parcels(w, b, w.x(back, 2, .9f), w.x(back, 2, 7.0f), 1.4f, 2.8f, 21);
        parcels(w, b, w.x(back, 2, 8.2f), w.x(back, 2, 13.2f), 1.1f, 2.0f, 22);
        crates(w, l, w.x(back, 3, 34.6f), .5f, 4, 5, kOak * 1.2f, 23);
        trolley(w, w.stand(8.4f, kFoot, 32.2f, kToRight), kSteel, 2);
        desk(w, w.stand(11.8f, kFoot, 31.4f, kToFront), 1.3f, Desk::Steel, false);
        deskChair(w, w.stand(11.8f, kFoot, 32.7f, kToFront), kLeather);
        w.person(w.stand(11.8f, kFoot, 32.7f, kToFront), 0, 0, Act::Sit, "counting the takings");
        serve(w, w.stand(11.8f, kFoot, 31.4f, kToFront), 0, .55f, NyUse::Work, kParcels, "Deliveries for Kettle's");
        for (float u : { 4.0f, 10.6f }) tubes(w, u, 4.4f, 33.0f, 2.2f, true, 110);
        w.person(w.stand(6.4f, kFoot, 34.6f, kToBack), 0, 0, Act::Work, "opening cartons");
        for (int i = 0; i < 6; ++i) {                              // sides of beef on a rail
            const Vec3 h = w.h.at(16.0f + 1.0f * (float)i, 2.85f, 35.6f);
            if (i == 0) rod(w.of3(h, K::Chrome), h - plan.r * .6f, h + plan.r * 5.6f, .03f, .03f, kChrome, 7);
            rod(w.of3(h, K::Chrome), h, h - kUp * .16f, .01f, .01f, kChrome, 5);
            blob(w.of3(h, K::Plaster), h - kUp * .72f, plan.r * .22f, kUp * .56f, plan.in * .15f, Vec3(.48f, .13f, .10f), 6, 8);
            for (int k2 = 0; k2 < 4; ++k2)
                bar(w.of3(h, K::Plaster), w.stand(16.0f + 1.0f * (float)i, 0, 35.6f, kToFront), -.13f, .13f, 1.85f + .13f * (float)k2,
                    1.89f + .13f * (float)k2, .10f, .16f, Vec3(.66f, .58f, .50f), 0);
        }
        w.s.solid(15.7f, 21.3f, kFoot + .8f, kFoot + 2.6f, 35.4f, 35.8f, Surface::Default);
        stock(w.h, r, w.x(chill, 1, 30.0f), w.x(chill, 1, 36.6f), .3f, 4, .5f, .45f, Goods::Boxes, kSteel);
        solidOn(w.s, r, w.x(chill, 1, 30.0f), w.x(chill, 1, 36.6f), 0, 2.4f, 0, .46f, Surface::Metal);
        crates(w, c, w.x(chill, 2, 24.0f), .5f, 2, 4, kSteel, 25);
        for (int i = 0; i < 3; ++i) {                              // churns, tubs of butter, eggs in trays
            for (int k2 = 0; k2 < 2; ++k2) {
                const Vec3 o2 = w.h.at(15.0f + .5f * (float)i, kFoot, 30.4f + .5f * (float)k2);
                lathe(w.of3(o2, K::Chrome), o2, { { .19f, 0 }, { .19f, .52f }, { .10f, .66f }, { .13f, .74f }, { 0, .76f } }, kChrome, 10);
            }
            crates(w, w.stand(18.8f, kFoot, 32.4f, i & 1 ? kToFront : kToBack), -1.6f + 1.1f * (float)i, 0, 2, 3 + i, i & 1 ? kPaper : kOak * 1.4f,
                   60u + (uint32_t)i);
        }
        w.s.solid(14.8f, 16.2f, kFoot, kFoot + .8f, 30.2f, 31.1f, Surface::Metal);
        tubes(w, 18.0f, 3.3f, 33.0f, 2.2f, true, 100);
        tubes(w, 22.6f, 3.3f, 33.0f, 1.6f, false, 0);
        w.person(w.stand(18.6f, kFoot, 34.4f, kToBack), 0, 0, Act::Work, "shouldering a side of beef");
    }
    w.label("Kettle's Market", .5f * W, 14);
}

void grocerMoves(VenueMoves& m) {
    const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1), 0 };
    int goods[4], bird, leaf, horse, pan, cold;
    for (int i = 0; i < 4; ++i) {
        NyPart q;
        Mesh& c = q.of(K::Plaster);
        if (i == 0) { crate(c, f, -.09f, .09f, 0, .22f, -.06f, .06f, kRed); panel(c, f, -.06f, .06f, .08f, .16f, .064f, kPaper); }
        else if (i == 1) lathe(q.of(K::Metal), Vec3(), { { .045f, 0 }, { .045f, .18f }, { .02f, .24f }, { .02f, .27f }, { 0, .27f } }, kTileWhite, 8);
        else if (i == 2)
            for (int k = 0; k < 3; ++k)
                lathe(c, Vec3(-.09f + .09f * (float)k, 0, k == 1 ? .06f : -.03f), { { .042f, 0 }, { .042f, .11f }, { 0, .11f } },
                      k & 1 ? kButter : kEnamel, 7);
        else blob(c, Vec3(0, .06f, 0), Vec3(.17f, 0, 0), Vec3(0, .07f, 0), Vec3(0, 0, .08f), Vec3(.55f, .32f, .11f), 5, 8);
        goods[i] = m.add(std::move(q), 14);
    }
    {
        NyPart q;                                                  // three birds on one spit along x
        rod(q.of(K::Chrome), Vec3(-.56f, 0, 0), Vec3(.56f, 0, 0), .01f, .01f, kChrome, 5);
        for (int i = 0; i < 3; ++i) {
            const Vec3 o(-.35f + .35f * (float)i, 0, 0), skin(.52f, .24f, .06f);
            blob(q.of(K::Plaster), o, Vec3(.13f, 0, 0), Vec3(0, .09f, 0), Vec3(0, 0, .10f), skin, 6, 8);
            for (float e : { -1.0f, 1.0f }) {
                rod(q.of(K::Plaster), o + Vec3(.08f, .04f, .06f * e), o + Vec3(.16f, .08f, .05f * e), .035f, .02f, skin * .9f, 6);
                ball(q.of(K::Plaster), o + Vec3(-.03f, .03f, .10f * e), Vec3(.06f, .03f, .025f), skin * 1.15f, 3, 6);
            }
        }
        bird = m.add(std::move(q), 20);
    }
    {
        NyPart q;                                                  // one leaf of the doors that open by themselves
        Mesh& s = q.of(K::Metal);
        for (float x : { -.59f, .53f }) crate(s, f, x, x + .06f, .02f, 2.62f, -.025f, .025f, kChrome, 0);
        for (float y : { .02f, 1.0f, 2.56f }) crate(s, f, -.53f, .53f, y, y + .06f, -.025f, .025f, kChrome, kNoEnds);
        for (int i = 0; i < 2; ++i)
            beam(q.of(K::Metal), Vec3(-.3f + .2f * (float)i, 1.2f, 0), Vec3(.1f + .2f * (float)i, 2.3f, 0), .006f, kCool * .7f);
        leaf = m.add(std::move(q), 40);
    }
    {
        NyPart q;                                                  // the horse, nose at +z
        Mesh& c = q.of(K::Plaster);
        const Vec3 hide(.62f, .60f, .55f);
        blob(c, Vec3(0, .30f, 0), Vec3(.17f, 0, 0), Vec3(0, .19f, 0), Vec3(0, 0, .42f), hide, 6, 9);
        rod(c, Vec3(0, .38f, .28f), Vec3(0, .78f, .50f), .13f, .08f, hide, 8);
        blob(c, Vec3(0, .80f, .60f), Vec3(.075f, 0, 0), Vec3(0, .08f, -.02f), Vec3(0, -.05f, .17f), hide, 5, 7);
        for (int i = 0; i < 5; ++i) ball(c, Vec3(0, .92f - .11f * (float)i, .46f - .055f * (float)i), Vec3(.03f, .07f, .06f), kRed, 3, 6);
        for (float x : { -.12f, .12f })
            for (float z : { -.30f, .30f }) rod(c, Vec3(x, .22f, z), Vec3(x, -.05f, z + (z > 0 ? .24f : -.24f)), .06f, .035f, hide, 6);
        crate(q.of(K::SignBoard), f, -.16f, .16f, .47f, .53f, -.2f, .12f, kRed, 0);
        rod(c, Vec3(0, .36f, -.40f), Vec3(0, .10f, -.60f), .05f, .02f, kRed, 6);
        rod(q.of(K::Chrome), Vec3(-.2f, .72f, .36f), Vec3(.2f, .72f, .36f), .014f, .014f, kChrome, 6);
        horse = m.add(std::move(q), 24);
    }
    {
        NyPart q;                                                  // the pan of the scale under its chains
        for (int i = 0; i < 3; ++i)
            beam(q.of(K::Chrome), Vec3(0, 0, 0), Vec3(.2f * std::sin(2.09f * (float)i), -.42f, .2f * std::cos(2.09f * (float)i)), .004f, kChrome);
        lathe(q.of(K::Chrome), Vec3(0, -.48f, 0), { { 0, 0 }, { .14f, .01f }, { .22f, .06f } }, kChrome, 12);
        lathe(q.of(K::Chrome), Vec3(0, -.48f, 0), { { .22f, .06f }, { .14f, .015f }, { 0, .005f } }, kChrome * .8f, 12);
        for (int i = 0; i < 6; ++i)
            ball(q.of(K::Moulded), Vec3(.08f * std::sin((float)i), -.42f, .08f * std::cos((float)i)), Vec3(.045f, .045f, .045f), kRed * 1.2f, 3, 6);
        pan = m.add(std::move(q), 16);
    }
    {
        NyPart q;                                                  // blades of the cooler in the cold store, in the plane of x and y
        for (int i = 0; i < 3; ++i) {
            const float a = 2.0944f * (float)i;
            const Vec3 d(std::cos(a), std::sin(a), 0), s(-d.y, d.x, 0);
            block(q.of(K::Metal), d * .17f, d * .13f, normalize(s + Vec3(0, 0, .5f)) * .07f, normalize(Vec3(0, 0, 1) - s * .5f) * .006f,
                  kSteelDark * 2);
        }
        cold = m.add(std::move(q), 14);
    }
    m.each([=](VenueNow& n) {
        for (float u : { 6.0f, 21.6f }) {
            // They open for whoever comes: here for the eye, and now and then for somebody else.
            const float d = std::sqrt((n.eye.x - u) * (n.eye.x - u) + (n.eye.z - .6f) * (n.eye.z - .6f)),
                        other = span(std::sin(.41f * n.t + u), .55f, .8f);
            const float open = ease(std::max(span(d, 4.2f, 2.4f), other));
            for (float e : { -1.0f, 1.0f }) n.at(leaf, u + e * (.60f + 1.08f * open), kFoot, .70f);
        }
        for (int i = 0; i < 5; ++i) {
            if (i == 3) continue;
            for (int k = 0; k < 3; ++k) {                          // a purchase goes down the belt, stops while the last is rung up
                const float s = .11f * n.t + .37f * (float)i + .333f * (float)k, p = frac(s), run = whole(p * 3) / 3 + ease(frac(p * 3) * 1.6f) / 3;
                n.at(goods[(k + i + (int)std::fmod(whole(s), 4.0f)) % 4], kTillU[i] + .30f, kFoot + .93f, kTillV + 2.68f - 1.55f * run,
                     .8f * (float)(k + i));
            }
        }
        for (int i = 0; i < 2; ++i) n.spun(bird, kSpit.x - .04f, kSpit.y + .10f + .36f * (float)i, kSpit.z, 0, .9f * n.t + 2.1f * (float)i, HALF_PI);
        n.spun(horse, 2.6f, kFoot + .52f, 1.9f, 0, .16f * std::sin(3.2f * n.t), HALF_PI);
        n.spun(pan, 4.6f, 2.25f, 8.4f, 2, .05f * std::sin(1.7f * n.t));
        if (n.eye.z > 26) for (float u : { 17.4f, 18.4f }) n.spun(cold, u, 2.75f, 37.2f, 2, 9 * n.t + u);
    });
}

} } // namespace pm::nyven
