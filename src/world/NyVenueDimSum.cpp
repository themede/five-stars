// NyVenueDimSum.cpp - Golden Carp: round tables with a turning middle under two dragons, a wall
// of tanks by the door, baskets on wheels, and a kitchen one can see the fire of.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 5.6f, kBackV = 21.0f;
const Vec3 kLacRed(.50f, .05f, .035f), kJade(.10f, .34f, .24f), kLeafGold(.66f, .46f, .14f), kBamboo(.62f, .44f, .22f);
struct RoundAt { float x, y; };
const RoundAt kRound[8] = { { 4.0f, 11.2f },  { 8.65f, 9.0f },  { 13.3f, 11.2f }, { 4.0f, 15.0f },
                            { 8.65f, 13.0f }, { 13.3f, 15.0f }, { 13.3f, 7.3f },  { 8.65f, 17.0f } };
const Tank kTanks[3] = { { -1.55f, 1.55f, .75f, 1.55f, .62f }, { -1.55f, 1.55f, 1.78f, 2.50f, .55f }, { 1.75f, 3.55f, .75f, 2.50f, .62f } };
const float kTankV = 4.6f;
const Vec3 kCat(5.35f, 1.23f, 3.05f);                              // the cat that waves, on the desk (u, height over the floor, v)
const float kWokU[5] = { 2.0f, 3.5f, 5.0f, 6.5f, 8.0f };

void steamer(Mesh& m, const Vec3& o, float r, int high) {          // baskets on top of each other, a lid, or dumplings in the open one
    for (int i = 0; i < high; ++i)
        lathe(m, o + kUp * (.075f * (float)i), { { r, 0 }, { r, .066f }, { .92f * r, .066f }, { .92f * r, .04f }, { 0, .04f } },
              kBamboo * (i & 1 ? .9f : 1.05f), 12);
    const Vec3 top = o + kUp * (.075f * (float)(high - 1) + .04f);
    if (high % 2)
        lathe(m, top + kUp * .026f, { { r, 0 }, { .7f * r, .03f }, { .1f * r, .045f }, { .1f * r, .06f }, { 0, .06f } }, kBamboo * 1.1f, 12);
    else
        for (int i = 0; i < 4; ++i) {
            const float a = 1.57f * (float)i + .4f;
            lathe(m, top + Vec3(.5f * r * std::sin(a), 0, .5f * r * std::cos(a)),
                  { { .3f * r, 0 }, { .32f * r, .02f }, { .06f * r, .05f }, { 0, .06f } }, Vec3(.70f, .66f, .56f), 6);
        }
}
void roundOfEight(VenueHouse& w, int i) {
    const Face f = w.stand(kRound[i].x, kFoot, kRound[i].y, kToFront);
    NyPart& q = w.thing(f);
    Mesh &c = q.of(K::Plaster), &m = q.of(K::Metal);
    lathe(q.of(K::Wood), f.o, { { .34f, 0 }, { .10f, .12f }, { .10f, .70f } }, kLacRed * .7f, 10);
    lathe(c, f.o, { { .93f, .34f }, { .92f, .74f }, { .90f, .755f }, { 0, .755f } }, i % 3 ? kLinen : kLacRed * 1.2f, 20);
    solidOn(w.s, f, -.74f, .74f, 0, .75f, -.74f, .74f);
    lathe(m, f.at(0, .755f, 0), { { .07f, 0 }, { .07f, .025f } }, kBrass, 9);
    for (int k = 0; k < 8; ++k) {
        const float a = TWO_PI * ((float)k + .5f) / 8.0f;
        const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a);
        const Face s{ f.o + d * 1.22f, cross(d * -1.0f, kUp), d * -1.0f, 0 };
        if (i == 6 && k == 2) { sit(w, s, 0, 0, "A stool at the round table"); }
        lathe(q.of(K::Wood), s.o, { { .13f, 0 }, { .19f, .20f }, { .14f, .43f }, { .18f, .45f }, { 0, .455f } }, kLacRed * .9f, 9);
        w.person(s, 0, 0, Act::Sit, k % 3 == 0 ? "reaching for the last dumpling" : k % 3 == 1 ? "pouring tea for the others" : "eating");
        plateAt(c, f.o + d * .72f + kUp * .757f, .085f, k & 1 ? Vec3(.62f, .52f, .36f) : Vec3(.44f, .22f, .08f));
        lathe(c, f.o + d * .60f + cross(kUp, d) * .15f + kUp * .757f, { { .02f, 0 }, { .035f, .045f }, { .028f, .045f }, { 0, .02f } }, kTileWhite,
              7);
        beam(q.of(K::Wood), f.o + d * .80f + cross(kUp, d) * .11f + kUp * .765f, f.o + d * .60f + cross(kUp, d) * .11f + kUp * .765f, .004f, kLacRed);
    }
}
void cartOfBaskets(VenueHouse& w, const Face& f, uint32_t seed) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    for (float x : { -.28f, .28f })
        for (float d : { -.45f, .45f }) {
            rod(m, f.at(x, .08f, d), f.at(x, .95f, d), .014f, .014f, kChrome, 6);
            ball(q.of(K::Moulded), f.at(x, .05f, d), Vec3(.03f, .05f, .05f), kRubber, 3, 6);
        }
    for (float y : { .32f, .86f }) crate(m, f, -.32f, .32f, y, y + .03f, -.5f, .5f, kSteel, 0);
    rod(m, f.at(-.28f, .98f, -.55f), f.at(.28f, .98f, -.55f), .016f, .016f, kChrome, 6);
    Dice g(seed);
    for (int i = 0; i < 6; ++i) steamer(q.of(K::Wood), f.at(i & 1 ? .15f : -.15f, .89f, -.33f + .32f * (float)(i / 2)), .135f, 1 + g.n(4));
    for (int i = 0; i < 4; ++i) steamer(q.of(K::Wood), f.at(i & 1 ? .15f : -.15f, .35f, -.25f + .4f * (float)(i / 2)), .135f, 2 + g.n(3));
    panel(q.of(K::Plaster), f, -.30f, .30f, .50f, .80f, .505f, kLacRed);
    solidOn(w.s, f, -.33f, .33f, 0, 1.0f, -.55f, .52f, Surface::ThinMetal);
    w.person(f, 0, -.95f, Act::Work, "calling out what is in the baskets");
}
// A dragon along a wall: a rope of scales that rises and falls, claws, whiskers, a pearl before it.
void dragon(VenueHouse& w, const Face& f, float cx, float y, float dir) {
    NyPart& q = w.h.form(8.6f, 20.5f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    auto at = [&](float t) { return f.at(cx + dir * (3.1f - 5.6f * t), y + .42f * std::sin(9.5f * t) * (1 - .3f * t), .16f); };
    const int n = 44;
    for (int i = 0; i < n; ++i) {
        const float t = (float)i / (float)n;
        const Vec3 c = at(t), d = normalize(at(t + .01f) - c), up = normalize(cross(f.n, d)) * (dir > 0 ? 1.0f : -1.0f);
        const float r = .20f * (1 - .75f * t) + .02f;
        blob(m, c, d * (.11f), up * r, f.n * (.6f * r), i & 1 ? kLeafGold : kLeafGold * .8f, 4, 7);
        tri(p, f.n, c + up * r - d * .07f + f.n * .03f, c + up * r + d * .07f + f.n * .03f, c + up * (r + .13f) + d * .06f + f.n * .03f,
            kLacRed * 1.2f);
        if (i == 9 || i == 14 || i == 25 || i == 30)
            for (int k = -1; k <= 1; ++k) beam(m, c - up * r, c - up * (r + .26f) + d * (.10f * (float)k - .08f), .022f, kLeafGold * 1.1f);
    }
    const Vec3 h = at(0) - f.r * (dir * -.18f);
    blob(m, h, f.r * .30f, kUp * .19f, f.n * .16f, kLeafGold * 1.1f, 6, 9);
    blob(m, h + f.r * (dir * .28f) - kUp * .05f, f.r * .20f, kUp * .10f, f.n * .12f, kLeafGold, 5, 8);
    blob(p, h + f.r * (dir * .24f) - kUp * .16f, f.r * .17f, kUp * .04f, f.n * .09f, kLacRed * 1.3f, 4, 7);
    ball(q.glow, h + f.r * (dir * .08f) + kUp * .10f + f.n * .14f, Vec3(.045f, .045f, .03f), kNeonGold, 4, 7);
    for (int i = 0; i < 3; ++i)
        beam(m, h - f.r * (dir * .05f) + kUp * .15f, h - f.r * (dir * (.25f + .12f * (float)i)) + kUp * (.42f - .10f * (float)i), .025f,
             kLeafGold * 1.2f);
    for (float s : { .5f, 1.0f })
        for (int i = 0; i < 5; ++i) {
            auto wh = [&](float t) { return h + f.r * (dir * (.42f + .5f * t)) + kUp * (s * .35f * std::sin(3 * t) - .05f) + f.n * .08f; };
            beam(p, wh((float)i / 5), wh((float)(i + 1) / 5), .010f, kLacRed * 1.3f);
        }
}
void lantern(VenueHouse& w, float u, float v, float drop, float r, float power) {
    const Vec3 c = w.h.at(u, kHigh - drop, v);
    NyPart& q = w.h.things.at(c);
    rod(q.of(K::Bronze), c + kUp * (.9f * r), Vec3(c.x, kHigh, c.z), .008f, .008f, kBrass, 5);
    lathe(q.glow, c, { { .35f * r, -.72f * r }, { .85f * r, -.45f * r }, { r, 0 }, { .85f * r, .45f * r }, { .35f * r, .72f * r } },
          Vec3(.95f, .20f, .10f) * .8f, 12);
    for (float e : { -.80f, .72f })
        lathe(q.of(K::Metal), c + kUp * (e * r), { { .36f * r, 0 }, { .38f * r, .10f * r }, { 0, .10f * r } }, kLeafGold, 10);
    for (int i = 0; i < 5; ++i)
        beam(q.of(K::Plaster), c - kUp * (.8f * r) + Vec3(.05f * r * (float)(i - 2), 0, 0),
             c - kUp * (1.5f * r) + Vec3(.09f * r * (float)(i - 2), 0, 0), .008f, kLeafGold);
    if (power > 0) w.h.lamp(c - kUp * (1.7f * r), power, 11, Vec3(1.0f, .62f, .42f));
}
void kitchen(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), l = w.wallOf(room, 3), r = w.wallOf(room, 1);
    const float mid = w.x(room, 2, 5.0f);
    NyPart& q = w.h.things.at(b.at(mid, 0, 0));
    Mesh& m = q.of(K::Metal);
    crate(m, b, mid - 4.1f, mid + 4.1f, 0, .78f, 0, .95f, kSteel, kNoFoot);
    bar(m, b, mid - 4.1f, mid + 4.1f, .78f, 1.75f, .03f, .06f, kSteel * 1.1f, 0);
    solidOn(w.s, b, mid - 4.1f, mid + 4.1f, 0, .95f, 0, .95f, Surface::Metal);
    for (int i = 0; i < 5; ++i) {                                  // the woks: a ring of iron, a black bowl, something in it
        const Vec3 c = b.at(w.x(room, 2, kWokU[i]), .78f, .50f);
        lathe(m, c, { { .30f, 0 }, { .27f, .10f }, { .25f, .10f } }, kSteelDark, 14);
        lathe(m, c + kUp * .10f, { { .06f, .0f }, { .26f, .08f }, { .37f, .20f }, { .35f, .20f }, { .22f, .10f }, { 0, .05f } }, kBlack * 2, 16);
        rod(q.of(K::Wood), c + kUp * .28f + b.n * .35f, c + kUp * .34f + b.n * .62f, .018f, .02f, kOak, 6);
        Dice g((uint32_t)i + 4);
        for (int k = 0; k < 9; ++k)
            ball(q.of(K::Plaster), c + Vec3(g.in(-.17f, .17f), .20f, g.in(-.17f, .17f)), Vec3(.035f, .02f, .03f),
                 k % 3 == 0   ? kLeafCol * .8f
                 : k % 3 == 1 ? Vec3(.55f, .20f, .08f)
                              : Vec3(.68f, .52f, .22f),
                 3, 5);
        w.person(b, w.x(room, 2, kWokU[i]), 1.4f, Act::Work, i & 1 ? "tossing noodles in the fire" : "frying in a cloud of steam", true);
        rod(m, b.at(w.x(room, 2, kWokU[i]), 1.35f, .06f), b.at(w.x(room, 2, kWokU[i]), 1.40f, .42f), .016f, .012f, kChrome, 6);
    }
    crate(m, b, mid - 4.2f, mid + 4.2f, 2.35f, 2.75f, 0, 1.15f, kSteel, 0);                                   // the hood, its pipe
    duct(w, b.at(mid - 3.9f, 3.15f, .55f), b.at(mid + 3.9f, 3.15f, .55f), .22f, kSteel);
    // The steam cabinets on the left; the board and its cleavers down the middle.
    for (int k = 0; k < 2; ++k) {
        const float x = w.x(room, 3, 23.2f + 1.5f * (float)k);
        crate(w.of3(l.at(x, 0, 0), K::Brushed), l, x - .55f, x + .55f, 0, .80f, .05f, .85f, kSteel, kNoFoot);
        for (int i = 0; i < 4; ++i)
            steamer(w.of3(l.at(x, 0, 0), K::Wood), l.at(x + (i & 1 ? .27f : -.27f), .80f, i & 2 ? .62f : .26f), .24f, 6 + (i * 2 + k) % 4);
        solidOn(w.s, l, x - .55f, x + .55f, 0, 1.5f, .05f, .85f, Surface::Metal);
    }
    const Face t = w.stand(6.0f, kFoot, 24.4f, kToFront);
    NyPart& a = w.thing(t);
    crate(a.of(K::Brushed), t, -2.0f, 2.0f, .84f, .88f, -.45f, .45f, kSteel, 0);
    for (float x : { -1.9f, 1.9f }) for (float d : { -.38f, .38f }) beam(a.of(K::Brushed), t.at(x, 0, d), t.at(x, .84f, d), .025f, kSteel);
    crate(a.of(K::Brushed), t, -1.9f, 1.9f, .25f, .28f, -.40f, .40f, kSteel, 0);
    solidOn(w.s, t, -2.0f, 2.0f, 0, .88f, -.45f, .45f, Surface::Metal);
    for (float x : { -1.4f, .2f }) {
        rod(a.of(K::Wood), t.at(x, .88f, 0), t.at(x, .98f, 0), .26f, .26f, kOak * 1.2f, 14);
        block(a.of(K::Chrome), t.at(x + .08f, 1.05f, .02f), t.r * .13f, kUp * .055f, t.n * .004f, kChrome);
        rod(a.of(K::Varnished), t.at(x + .21f, 1.08f, .02f), t.at(x + .34f, 1.10f, .02f), .014f, .014f, kWalnut, 6);
    }
    for (int i = 0; i < 14; ++i)
        lathe(a.of(K::Plaster), t.at(.8f + .16f * (float)(i % 7), .88f, i < 7 ? -.15f : .12f),
              { { .05f, 0 }, { .055f, .02f }, { .01f, .05f }, { 0, .055f } }, Vec3(.70f, .66f, .56f), 6);
    for (int i = 0; i < 4; ++i)
        lathe(a.of(K::Chrome), t.at(-1.5f + 1.0f * (float)i, .28f, 0), { { .16f, 0 }, { .26f, .16f }, { .24f, .16f }, { 0, .04f } }, kChrome, 12);
    w.person(t, -1.2f, .85f, Act::Work, "chopping without looking", true);
    w.person(t, 1.1f, .85f, Act::Work, "folding dumplings, forty to the minute", true);
    w.person(t, .2f, -.85f, Act::Work, "rolling out dough");
    for (int i = 0; i < 3; ++i) sack(w, r, w.x(room, 1, 27.2f - .6f * (float)i), .4f, .26f, kPaper * .9f, "RICE");
    basin(w, r, w.x(room, 1, 24.4f), false);
    serve(w, shifted(r, w.x(room, 1, 24.9f)), 0, .75f, NyUse::Work, kParcels, "Take the noodles while they are hot");
    for (float u : { 3.0f, 8.0f }) tubes(w, u, 3.8f, 24.4f, 1.6f, true, 110);
}
}

void dimSum(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::DimSum, out, plan, 651, 26, 48);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 8.4f, .4f, D }, K::Brick, kBrickDark * 1.2f, .8f);
    w.base(house, K::Stone, kLacRed * .7f, .9f);
    Finish hall = finish(Vec3(.60f, .50f, .32f), 1.25f, kLacRed * .8f, Ground::Carpet, Vec3(.34f, .06f, .05f), Vec3(.28f, .05f, .045f));
    hall.ceiling = Vec3(.36f, .07f, .05f); hall.ground = Ground::Checks; hall.grain = 1.15f; hall.dress.trim = kLeafGold; hall.dress.crown = .3f;
    Finish jade = hall;
    jade.dress.wall = kJade * 1.4f; jade.fa = kJade * .8f; jade.dress.dadoCol = kWalnut * 1.3f;
    const Finish cook = finish(kTileWhite * .9f, 1.8f, kTileWhite, Ground::Tiles, Vec3(.40f, .20f, .13f), Vec3(.34f, .16f, .11f));
    const int main_ = w.space({ .4f, R, kFoot, kHigh, .8f, kBackV }, hall, "Golden Carp", .26f, .5f);
    const int cook_ = w.space({ .4f, 11.4f, kFoot, 3.8f, kBackV + .35f, D - .4f }, cook, "Golden Carp kitchen", .24f, .35f);
    const int priv = w.space({ 11.75f, R, kFoot, 3.7f, kBackV + .35f, D - .4f }, jade, "The Jade Room", .22f, .7f);
    w.entrance(house, main_, 0, 7.6f, 9.7f, 2.9f, kLacRed);
    w.glass(main_, 0, 1.0f, 6.6f, .9f, 3.3f, 4, 1, kLacRed);
    w.glass(main_, 0, 10.7f, 16.3f, .9f, 3.3f, 4, 1, kLacRed);
    w.hatch(cook_, 0, 3.4f, 7.6f, 1.15f, 2.45f, kLeafGold);
    w.door(cook_, 0, 9.3f, 10.7f, 2.3f, kSteel);
    w.door(priv, 0, 13.4f, 15.2f, 2.5f, kLeafGold);
    w.windows(house, 0, 1.0f, 16.3f, 6, 1.3f, 5.4f, 7.4f, 2, 3, kLacRed, kLimeDark);
    w.raise();

    // ---- the front: a roof of green tile over the door, columns, a carp in neon
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(8, 0, 0));
    for (float x : { .5f, 7.1f, 10.2f, W - .5f }) {
        rod(s.of(K::Wood), o.at(x, 0, .22f), o.at(x, 4.0f, .22f), .20f, .20f, kLacRed, 14);
        lathe(s.of(K::Metal), o.at(x, 3.3f, .22f), { { .21f, 0 }, { .23f, .08f }, { .21f, .16f } }, kLeafGold, 14);
        w.s.out.solid(o.at(x, 2.0f, .2f), Vec3(.2f, 2.0f, .2f), Surface::Wood);
    }
    for (int i = 0; i < 44; ++i) {                                 // round tiles down a roof that kicks up at its eaves
        const float x = -.1f + (W + .2f) * ((float)i + .5f) / 44.0f, lift = .5f * std::pow(std::fabs(2 * x / W - 1), 4.0f);
        const Vec3 a = o.at(x, 4.95f, .05f), b = o.at(x, 4.35f + .4f * lift, .95f), c = o.at(x, 4.20f + lift, 1.55f);
        rod(s.of(K::Stone), a, b, .10f, .10f, i & 1 ? kJade * 1.2f : kJade, 6);
        rod(s.of(K::Stone), b, c, .10f, .10f, i & 1 ? kJade * 1.2f : kJade, 6);
        ball(s.of(K::Metal), c, Vec3(.10f, .10f, .05f), kLeafGold, 3, 7);
    }
    bar(s.of(K::Wood), o, 0, W, 4.0f, 4.18f, 0, 1.35f, kLacRed, 0);
    bar(s.of(K::Stone), o, 0, W, 4.95f, 5.08f, 0, .22f, kJade * .8f, 0);
    named(s.glow, o, 8.65f, 3.36f, .52f, 5.0f, "GOLDEN CARP", .42f, kNeonGold);
    blade(w, o, 15.4f, 5.3f, 9.6f, 1.6f, "DIM SUM", kLacRed * .7f, kNeonGold);
    for (int k = 0; k < 2; ++k) {                                  // the carp above the roof, leaping
        const Vec3 c = o.at(7.6f, 6.9f, .35f);
        auto edge = [&](float t) {
            const float x = 2 * t - 1;
            return c + o.r * (1.5f * x) + kUp * ((k ? 1.0f : -1.0f) * .52f * std::sqrt(std::max(0.0f, 1 - x * x)) + .45f * (1 - x * x));
        };
        for (int i = 0; i < 14; ++i) rod(s.glow, edge((float)i / 14), edge((float)(i + 1) / 14), .035f, .035f, kNeonGold, 6);
        rod(s.glow, edge(0), c - o.r * 2.3f + kUp * (k ? .65f : -.55f), .035f, .035f, kNeonRed, 6);
        rod(s.glow, c - o.r * 2.3f + kUp * (k ? .65f : -.55f), c - o.r * 1.95f, .035f, .035f, kNeonRed, 6);
    }
    for (int i = 0; i < 9; ++i) {
        const Vec3 a = o.at(6.4f + .3f * (float)(i % 3) - .7f * (float)(i / 3 % 2) + .35f * (float)(i / 3), 6.95f + .32f * (float)(i / 3), .36f);
        rod(s.glow, a, a + o.r * .14f + kUp * .12f, .02f, .02f, kNeonRed, 5);
        rod(s.glow, a + o.r * .14f + kUp * .12f, a + o.r * .02f + kUp * .24f, .02f, .02f, kNeonRed, 5);
    }
    for (float x : { 2.6f, 4.9f, 12.4f, 14.7f }) {
        const Vec3 c = o.at(x, 3.62f, .85f);
        lathe(s.glow, c, { { .10f, -.20f }, { .25f, -.12f }, { .29f, 0 }, { .25f, .12f }, { .10f, .20f } }, Vec3(.85f, .16f, .08f), 11);
        rod(s.of(K::Bronze), c + kUp * .2f, c + kUp * .4f, .01f, .01f, kBrass, 5);
    }
    w.s.lamp(o.at(8.6f, 3.0f, 1.3f), 90, 9);
    for (int i = 0; i < 4; ++i)
        w.person(o, 5.3f - 1.0f * (float)i, 1.0f, Act::Look, i & 1 ? "reading the card in the window" : "looking the ducks over", true);
    w.person(o, 10.9f, 1.5f, Act::Stand, "holding number 58");
    {   // ducks, pork and squid in the window, lacquered and lit
        const Face f = w.stand(3.8f, kFoot, 1.35f, kToFront);
        NyPart& q = w.thing(f);
        rod(q.of(K::Chrome), f.at(-2.6f, 2.5f, 0), f.at(2.6f, 2.5f, 0), .018f, .018f, kChrome, 7);
        for (int i = 0; i < 11; ++i) {
            const Vec3 c = f.at(-2.4f + .48f * (float)i, 2.48f, 0);
            const Vec3 skin = i % 4 == 3 ? Vec3(.60f, .24f, .10f) : Vec3(.46f, .15f, .04f);
            rod(q.of(K::Chrome), c, c - kUp * .12f, .006f, .006f, kChrome, 5);
            if (i % 4 == 3) {
                for (int k = 0; k < 3; ++k)
                    blob(q.of(K::Plaster), c - kUp * .42f + f.r * (.06f * (float)(k - 1)), f.r * .035f, kUp * .30f, f.n * .04f,
                         skin * (k & 1 ? 1.2f : .9f), 4, 6);
                continue;
            }
            rod(q.of(K::Plaster), c - kUp * .10f, c - kUp * .30f, .025f, .04f, skin, 6);
            blob(q.of(K::Plaster), c - kUp * .52f, f.r * .11f, kUp * .22f, f.n * .10f, skin, 6, 8);
            for (float e : { -1.0f, 1.0f })
                rod(q.of(K::Plaster), c - kUp * .68f + f.r * (.05f * e), c - kUp * .86f + f.r * (.06f * e), .03f, .014f, skin * 1.1f, 5);
        }
        crate(q.of(K::Brushed), f, -2.7f, 2.7f, 0, .9f, -.35f, .3f, kSteel, kNoFoot);
        crate(q.of(K::Chrome), f, -2.6f, 2.6f, .9f, .96f, -.30f, .25f, kChrome * .8f, 0);
        solidOn(w.s, f, -2.7f, 2.7f, 0, 2.2f, -.35f, .3f, Surface::Metal);
        w.h.lamp(f.at(0, 2.9f, -.1f), 60, 5, Vec3(1.0f, .72f, .42f));
        w.person(f, .6f, -.75f, Act::Work, "taking down a duck");
    }

    // ---- the hall
    {
        const Face l = shifted(w.wallOf(main_, 3), w.x(main_, 3, kTankV), .05f);
        const Vec3 water[3] = { Vec3(.10f, .34f, .42f), Vec3(.10f, .28f, .46f), Vec3(.12f, .38f, .36f) };
        for (int i = 0; i < 3; ++i) aquarium(w, l, kTanks[i], 30u + (uint32_t)i, water[i], i != 1);
        w.h.lamp(l.at(0, 1.7f, 1.4f), 55, 6, Vec3(.55f, .85f, 1.0f));
        look(w, l, .2f, 1.25f, "Tonight's fish, all of them awake");
        w.person(l, -.9f, 1.3f, Act::Look, "choosing the big one", true);
        w.person(l, 1.6f, 1.2f, Act::Work, "a net in his hand", true);
    }
    {   // the desk by the door: a till, a cat that beckons, sweets
        const Face d = w.stand(6.0f, kFoot, 2.8f, kToRight);
        buffet(w, d, -.95f, .95f, 1.08f, .6f, K::SignBoard, kLacRed * .8f, kBlack * 1.6f, 3);
        NyPart& q = w.thing(d);
        till(q, turnedBack(d), .45f, 1.08f, .28f);
        const Vec3 c = w.h.at(kCat.x, kFoot + 1.08f, kCat.z);
        blob(q.of(K::Paper), c + kUp * .11f, plan.r * .085f, kUp * .12f, plan.in * .085f, kPaper, 6, 9);
        ball(q.of(K::Paper), c + kUp * .27f, Vec3(.085f, .075f, .08f), kPaper, 5, 9);
        for (float e : { -1.0f, 1.0f }) {
            tri(q.of(K::Plaster), plan.r, c + kUp * .31f + plan.in * (.03f * e), c + kUp * .31f + plan.in * (.08f * e),
                c + kUp * .39f + plan.in * (.065f * e), kLacRed);
            ball(q.of(K::Moulded), c + kUp * .28f + plan.r * .08f + plan.in * (.03f * e), Vec3(.012f, .014f, .010f), kBlack, 3, 5);
        }
        lathe(q.of(K::Metal), c + kUp * .20f, { { .075f, 0 }, { .075f, .02f } }, kLacRed, 10);
        rod(q.of(K::Metal), c + kUp * .12f + plan.r * .085f, c + kUp * .12f + plan.r * .10f, .045f, .045f, kLeafGold, 10);
        serve(w, d, -.1f, .75f, NyUse::Shop, (int)ShopKind::Diner, "Golden Carp");
        w.person(d, .2f, -1.0f, Act::Work, "calling the next number");
        for (int i = 0; i < 3; ++i) w.person(w.stand(12.0f + 1.1f * (float)i, kFoot, 1.6f, kToBack), 0, .0f, Act::Sit, "waiting for a table");
        bankette(w, w.stand(13.2f, kFoot, 1.25f, kToBack), -2.0f, 2.0f, kLacRed, .9f);
    }
    for (float u : { 6.2f, 11.1f }) for (float v : { 6.2f, 11.2f, 16.2f }) {                                    // red posts with gold clouds on them
        rod(w.h.form(u, v).of(K::Wood), w.h.at(u, kFoot, v), w.h.at(u, kHigh, v), .19f, .19f, kLacRed, 14);
        lathe(w.h.form(u, v).of(K::Granite), w.h.at(u, kFoot, v), { { .30f, 0 }, { .32f, .10f }, { .22f, .24f } }, kGranite * 1.6f, 14);
        for (int i = 0; i < 9; ++i) {
            const float a = 1.3f * (float)i;
            ball(w.h.form(u, v).of(K::Metal), w.h.at(u, kFoot + 1.5f + .30f * (float)i, v) + Vec3(.19f * std::cos(a), 0, .19f * std::sin(a)),
                 Vec3(.07f, .05f, .07f), kLeafGold, 3, 6);
        }
        w.s.solid(u - .19f, u + .19f, kFoot, kHigh, v - .19f, v + .19f, Surface::Wood);
    }
    for (int i = 0; i < 8; ++i) roundOfEight(w, i);
    cartOfBaskets(w, w.stand(6.3f, kFoot, 8.3f, kToBack), 5);
    cartOfBaskets(w, w.stand(11.1f, kFoot, 13.7f, kToFront), 6);
    cartOfBaskets(w, w.stand(6.3f, kFoot, 18.6f, kToRight), 7);
    coffers(w.h, w.h.form(8.6f, 11), { .4f, R, kHigh - .4f, kHigh, .8f, kBackV }, kHigh - .03f, 5, 6, .22f, .24f, kLacRed * .9f,
            Vec3(.50f, .36f, .12f), true);
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 4; ++k)
            lantern(w, 3.9f + 4.75f * (float)i, 4.4f + 4.4f * (float)k, 1.35f, i == 1 ? .42f : .32f, (i + k) % 2 == 0 ? 120.0f : 0.0f);
    {   // the back wall: two dragons, a pearl of fire between them, a stage one step up for weddings
        const Face b = w.wallOf(main_, 2);
        const float c = w.x(main_, 2, 8.65f);
        NyPart& q = w.h.form(8.6f, 20.5f);
        bar(q.of(K::Plaster), b, c - 7.6f, c + 7.6f, 2.75f, 4.9f, 0, .04f, kLacRed * 1.1f, 0);
        for (float y : { 2.72f, 4.90f }) bar(q.of(K::Metal), b, c - 7.7f, c + 7.7f, y, y + .07f, 0, .08f, kLeafGold, 0);
        dragon(w, b, c - 4.1f, 3.8f, 1);
        dragon(w, b, c + 4.1f, 3.8f, -1);
        ball(q.glow, b.at(c, 3.95f, .16f), Vec3(.26f, .26f, .12f), kNeonGold, 7, 12);
        for (int i = 0; i < 10; ++i) {
            const float a = TWO_PI * (float)i / 10;
            tri(q.of(K::Metal), b.n, b.at(c + .30f * std::cos(a - .2f), 3.95f + .30f * std::sin(a - .2f), .06f),
                b.at(c + .30f * std::cos(a + .2f), 3.95f + .30f * std::sin(a + .2f), .06f),
                b.at(c + .52f * std::cos(a + .15f), 3.95f + .52f * std::sin(a + .15f), .06f), kLeafGold * 1.1f);
        }
        w.h.lamp(b.at(c, 3.6f, 1.6f), 80, 9, Vec3(1.0f, .7f, .4f));
        const Face r = w.wallOf(main_, 1);
        for (int i = 0; i < 3; ++i)
            painting(w.h, r, w.x(main_, 1, 8.2f + 3.9f * (float)i), 1.7f, 1.9f, 1.2f, i & 1 ? Picture::Harbour : Picture::Strokes, kLeafGold);
        painting(w.h, w.wallOf(main_, 3), w.x(main_, 3, 13.1f), 1.7f, 2.4f, 1.3f, Picture::Harbour, kLeafGold);
        for (float v : { 9.6f, 17.4f }) shrub(w, w.h.at(1.0f, kFoot, v), 1.7f, .34f, kJade * 1.5f, kLeafCol);
        shrub(w, w.h.at(16.2f, kFoot, 4.4f), 1.7f, .34f, kJade * 1.5f, kLeafCol);
        TableLook t;
        t.hx = .55f; t.hz = .38f; t.top = kLacRed * .7f; t.chair = kWalnut * 1.4f; t.laid = true; t.who = "sharing a pot of tea";
        dinnerTable(w, w.stand(15.9f, kFoot, 18.9f, kToRight), t);
        dinnerTable(w, w.stand(2.0f, kFoot, 18.9f, kToRight), t);
        for (int i = 0; i < 3; ++i) {
            const Vec3 at = w.h.at(5.5f + 1.1f * (float)(i - 1), kFoot + 1.17f, 21.2f);
            steamer(w.of3(at, K::Wood), at, .2f, 3 + i);
        }
    }
    kitchen(w, cook_);
    {   // the room for eight who wish to be heard by nobody
        const Face c = w.stand(14.3f, kFoot, 25.2f, kToFront);
        cloche(w, c, .85f, kJade * 1.8f, 7, kWalnut * 1.4f, false);
        for (int k = 0; k < 5; ++k) {
            const float a = TWO_PI * (float)k / 7.0f;
            const Vec3 d = c.r * std::sin(a) + c.n * std::cos(a);
            w.person({ c.o + d * 1.24f, cross(d * -1.0f, kUp), d * -1.0f, 0 }, 0, 0, Act::Sit, k == 3 ? "saying nothing" : "talking low");
        }
        const Face b = w.wallOf(priv, 2);
        for (int i = 0; i < 4; ++i) {                              // a screen in four leaves
            const Face p{ b.at(w.x(priv, 2, 12.2f) + .95f * (float)i, 0, i & 1 ? .32f : .14f), normalize(b.r + b.n * (i & 1 ? -.2f : .2f)),
                          normalize(b.n - b.r * (i & 1 ? -.2f : .2f)), 0 };
            crate(w.of3(p.o, K::Varnished), p, 0, .9f, .1f, 2.1f, 0, .03f, kWalnut, 0);
            panel(w.of3(p.o, K::Plaster), p, .08f, .82f, .25f, 1.98f, .034f, kLeafGold * .9f);
            for (int k = 0; k < 4; ++k)
                blob(w.of3(p.o, K::Plaster), p.at(.2f + .15f * (float)k, .6f + .32f * (float)k, .036f), p.r * .16f, kUp * .06f, p.n * .004f,
                     k & 1 ? kJade * 1.4f : kLacRed, 3, 7);
        }
        solidOn(w.s, b, w.x(priv, 2, 12.2f), w.x(priv, 2, 12.2f) + 3.8f, 0, 2.1f, .02f, .4f);
        pendant(w.h, w.h.at(14.3f, 3.7f, 25.2f), .9f, .4f, nya::Light::Lantern, 110);
        look(w, shifted(b, w.x(priv, 2, 14.0f), .4f), 0, .8f, "A screen with somebody's ear behind it");
        painting(w.h, w.wallOf(priv, 1), w.x(priv, 1, 25.0f), 1.6f, 1.8f, 1.1f, Picture::Harbour, kLeafGold);
    }
    w.label("Golden Carp", .5f * W, 14);
}

void dimSumMoves(VenueMoves& m) {
    int susan, paw, fire;
    {
        NyPart q;                                                  // the middle of the table, with all that stands on it
        Mesh &c = q.of(K::Plaster), &b = q.of(K::Wood);
        lathe(b, Vec3(), { { .50f, 0 }, { .50f, .025f }, { 0, .025f } }, kWalnut * 1.6f, 20);
        for (int i = 0; i < 4; ++i) {
            const float a = 1.57f * (float)i;
            steamer(b, Vec3(.34f * std::sin(a), .025f, .34f * std::cos(a)), .115f, 1 + (i * 3) % 4);
        }
        for (int i = 0; i < 4; ++i) {
            const float a = 1.57f * (float)i + .78f;
            plateAt(c, Vec3(.35f * std::sin(a), .025f, .35f * std::cos(a)), .10f, i & 1 ? kLeafCol * .7f : Vec3(.52f, .16f, .05f));
        }
        lathe(c, Vec3(0, .025f, 0), { { .06f, 0 }, { .10f, .07f }, { .06f, .13f }, { 0, .15f } }, kTileWhite, 10);
        rod(c, Vec3(.09f, .08f, 0), Vec3(.17f, .14f, 0), .02f, .012f, kTileWhite, 6);
        susan = m.add(std::move(q), 24);
    }
    {
        NyPart q;                                                  // an arm from the shoulder up, beckoning towards +x
        rod(q.of(K::Paper), Vec3(), Vec3(0, .15f, 0), .024f, .024f, kPaper, 7);
        ball(q.of(K::Paper), Vec3(.01f, .17f, 0), Vec3(.034f, .034f, .03f), kPaper, 4, 7);
        lathe(q.of(K::Metal), Vec3(0, .10f, 0), { { .027f, 0 }, { .027f, .015f } }, kLacRed, 8);
        paw = m.add(std::move(q), 10);
    }
    {
        NyPart q;                                                  // fire under a wok: a crown of tongues
        for (int i = 0; i < 9; ++i) {
            const float a = TWO_PI * (float)i / 9.0f, h = .10f + .07f * spread((uint32_t)i + 5);
            const Vec3 o(.24f * std::cos(a), 0, .24f * std::sin(a)), s(-.035f * std::sin(a), 0, .035f * std::cos(a)),
                t(.30f * std::cos(a), h, .30f * std::sin(a));
            for (float e : { 1.0f, -1.0f })
                tri(q.glow, Vec3(std::cos(a) * e, 0, std::sin(a) * e), o - s, o + s, t, i & 1 ? Vec3(1.0f, .55f, .10f) : Vec3(.35f, .55f, 1.0f));
        }
        fire = m.add(std::move(q), 22, true);
    }
    m.each([=, &m](VenueNow& n) {
        for (int i = 0; i < 8; ++i)
            n.at(susan, kRound[i].x, kFoot + .782f, kRound[i].y,
                 (i & 1 ? 1.0f : -1.0f) * (.35f * n.t + .8f * std::sin(.4f * n.t + (float)i)) + (float)i);
        n.spun(paw, kCat.x + .01f, kFoot + kCat.y, kCat.z - .085f, 2, -.35f - .45f * std::sin(3.6f * n.t));
        for (int i = 0; i < 3; ++i) swim(m, n, { .45f, kFoot, kTankV, kToRight, kTanks[i] }, i == 2 ? 5 : 7, i == 1 ? .16f : .26f, 70u + (uint32_t)i);
        if (n.eye.z > 14)
            for (int i = 0; i < 5; ++i) {
                const float s = .9f + .3f * std::sin(13 * n.t + 2.1f * (float)i),
                            jump = std::max(0.0f, std::sin(.9f * n.t + 1.7f * (float)i) - .8f) * 4;
                n.frame(fire, Vec3(1, 0, 0), Vec3(0, s + jump, 0), Vec3(0, 0, 1), Vec3(kWokU[i], kFoot + .80f, 28.1f));
            }
    });
}

} } // namespace pm::nyven
