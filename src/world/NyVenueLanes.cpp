// NyVenueLanes.cpp - Tenpin Alley: six lanes that never rest. The ball rolls, the pins fly,
// the bar sweeps, the rack comes down; behind the wall stands the machinery that does it.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 4.7f, kFoulV = 18.0f, kPinV = 34.6f, kMaskV = 34.0f, kEndV = 36.9f, kDeck = kFoot + .06f;
const Vec3 kMaple(.62f, .43f, .22f), kPlum(.24f, .07f, .20f), kAqua(.10f, .42f, .44f), kTang(.72f, .27f, .05f), kCreamy(.68f, .61f, .46f);
float pairU(int pair) { return 1.7f + 3.6f * (float)pair; }
float laneU(int lane) { return pairU(lane / 2) + (lane & 1 ? 2.875f : .725f); }
void pinSpot(int i, float& u, float& v) {                          // the ten, head pin first
    int row = 0, k = i;
    while (k > row) { k -= row + 1; ++row; }
    u = .305f * ((float)k - .5f * (float)row);
    v = .264f * (float)row;
}
void pin(NyPart& q, const Vec3& o, int sides) {
    lathe(q.of(K::Plaster), o,
          { { .026f, 0 }, { .060f, .115f }, { .046f, .20f }, { .023f, .255f }, { .032f, .335f }, { .016f, .378f }, { 0, .381f } },
          Vec3(.74f, .72f, .66f), sides);
    for (float y : { .238f, .268f }) lathe(q.of(K::Moulded), o, { { .031f, y }, { .031f, y + .013f } }, kRed, sides);
}
void ballRack(VenueHouse& w, const Face& f, float half, uint32_t seed) {
    static const Vec3 shine[7] = { { .05f, .05f, .06f }, { .50f, .06f, .05f }, { .06f, .14f, .46f }, { .10f, .36f, .20f },
                                   { .44f, .12f, .40f }, { .66f, .36f, .04f }, { .10f, .40f, .46f } };
    NyPart& q = w.thing(f);
    Dice g(seed);
    for (float x : { -half, half }) crate(q.of(K::Wood), f, x - .03f, x + .03f, 0, .98f, 0, .42f, kPlum * 1.4f, kNoFoot);
    for (int k = 0; k < 2; ++k) {
        const float y = .30f + .42f * (float)k;
        for (float d : { .12f, .32f }) rod(q.of(K::Chrome), f.at(-half, y, d), f.at(half, y, d), .014f, .014f, kChrome, 6);
        for (float x = -half + .16f; x < half - .1f; x += .235f) if (g.chance(.86f)) {
            const Vec3 c = f.at(x, y + .118f, .22f);
            ball(q.of(K::Metal), c, Vec3(.108f, .108f, .108f), shine[g.n(7)], 6, 10);
            for (int h = 0; h < 3; ++h)
                ball(q.of(K::Plaster), c + normalize(kUp + f.n * (.5f + .18f * (float)(h / 2)) + f.r * (.16f * (float)(h % 2))) * .104f,
                     Vec3(.011f, .011f, .011f), kBlack, 2, 5);
        }
    }
    solidOn(w.s, f, -half, half, 0, .95f, 0, .42f);
}
void pinball(VenueHouse& w, const Face& f, const char* name, const Vec3& col, const Vec3& light) {
    NyPart& q = w.thing(f);
    Mesh &c = q.of(K::Plaster), &m = q.of(K::Metal);
    for (float x : { -.27f, .27f }) for (float d : { .1f, 1.2f }) rod(m, f.at(x, 0, d), f.at(x, .78f, d), .02f, .025f, kChrome, 6);
    const Vec3 a0 = f.at(-.31f, .92f, 1.3f), a1 = f.at(.31f, .92f, 1.3f), b0 = f.at(-.31f, 1.08f, .08f), b1 = f.at(.31f, 1.08f, .08f);
    crate(q.of(K::Wood), f, -.32f, .32f, .74f, .92f, .06f, 1.32f, col, 0);
    facing(q.glow, kUp, a0, a1, b1, b0, light * .55f);
    for (float x : { -.311f, .281f }) block(m, f.at(x + .015f, 1.01f, .69f), f.r * .015f, normalize(b0 - a0) * .64f, kUp * .05f, kChrome);
    for (int i = 0; i < 9; ++i) {
        const Vec3 o = lerp(a0, b0, .25f + .07f * (float)i) + f.r * (.12f + .14f * (float)(i * 2 % 3));
        rod(q.glow, o, o + kUp * .035f, .035f, .03f, i % 3 == 0 ? kNeonRed : i % 3 == 1 ? kNeonGold : kNeonCyan, 8);
    }
    crate(q.of(K::Wood), f, -.34f, .34f, .92f, 1.72f, 0, .16f, col, 0);
    panel(q.glow, f, -.30f, .30f, 1.12f, 1.66f, .165f, light * .8f);
    written(c, f, 0, 1.34f, .13f, .54f, name, .172f, kBlack);
    for (int i = 0; i < 3; ++i) panel(q.of(K::Moulded), f, -.22f + .16f * (float)i, -.10f + .16f * (float)i, 1.18f, 1.27f, .172f, kBlack * 1.5f);
    solidOn(w.s, f, -.33f, .33f, 0, 1.1f, 0, 1.32f);
    w.person(f, 0, 1.75f, Act::Work, "shaking a pinball table", true);
}
void jukebox(VenueHouse& w, const Face& f) {
    NyPart& q = w.thing(f);
    crate(q.of(K::Varnished), f, -.42f, .42f, 0, 1.0f, 0, .58f, kWalnut * 1.8f, kNoFoot);
    for (int i = 0; i < 10; ++i) {                                 // the arch of coloured tubes
        const float a = PI * (float)i / 10.0f, b = PI * (float)(i + 1) / 10.0f;
        const Vec3 p = f.at(.36f * std::cos(a), 1.0f + .42f * std::sin(a), .56f), r = f.at(.36f * std::cos(b), 1.0f + .42f * std::sin(b), .56f);
        rod(q.glow, p, r, .05f, .05f, i & 1 ? kNeonGold : kNeonPink, 7);
        tri(q.of(K::Varnished), f.n, f.at(0, 1.0f, .5f), p, r, kWalnut * 2.2f);
        facing(q.of(K::Varnished), p - f.at(0, 1, .56f), p - f.n * .56f, r - f.n * .56f, r, p, kWalnut * 1.6f);
    }
    for (float x : { -.36f, .36f }) rod(q.glow, f.at(x, .10f, .56f), f.at(x, 1.0f, .56f), .05f, .05f, kNeonCyan, 7);
    for (int i = 0; i < 7; ++i) bar(q.of(K::Chrome), f, -.26f + .08f * (float)i, -.22f + .08f * (float)i, .12f, .66f, .58f, .60f, kChrome, 0);
    panel(q.glow, f, -.28f, .28f, .74f, .94f, .585f, kWarm * .7f);
    rod(q.of(K::Moulded), f.at(0, 1.05f, .5f), f.at(0, 1.07f, .5f), .22f, .22f, kBlack, 14);
    solidOn(w.s, f, -.42f, .42f, 0, 1.45f, 0, .62f);
    look(w, f, 0, 1.0f, "The jukebox plays nothing newer than you");
    w.person(f, .2f, 1.05f, Act::Look, "choosing a record", true);
}
void lanesAndDeck(VenueHouse& w, int hall) {
    // The approach is one step of a finger's height; the gutters are what is left between.
    Mesh& wood = w.h.shell(7, 24).of(K::Wood);
    const Plan& p = w.s.plan;
    w.s.box(wood, 1.7f, 12.5f, kFoot, kDeck, 14.4f, kFoulV, kMaple);
    w.s.solid(1.7f, 12.5f, kFoot, kDeck, 14.4f, kFoulV, Surface::Wood);
    for (int i = 0; i < 27; ++i)
        flat(w.h, wood, 1.7f + .4f * (float)i, 1.7f + .4f * (float)i + .012f, 14.42f, kFoulV - .02f, kDeck + .004f, true, kMaple * .7f);
    Mesh &dark = w.h.form(7, 26).of(K::Metal), &ink = w.h.form(7, 20).of(K::Plaster);
    for (int l = 0; l < 6; ++l) {
        const float u = laneU(l);
        for (int k = 0; k < 6; ++k)
            flat(w.h, wood, u - .525f + .175f * (float)k, u - .525f + .175f * (float)(k + 1), kFoulV, kPinV + 1.3f, kDeck, true,
                 kMaple * (k & 1 ? 1.12f : 1.0f));
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 a = w.h.at(u + .525f * s, kDeck, kFoulV), b = w.h.at(u + .525f * s, kDeck, kPinV + 1.3f);
            facing(wood, p.r * s, a - kUp * .06f, b - kUp * .06f, b, a, kMaple * .7f);
            flat(w.h, dark, s < 0 ? u - .725f : u + .53f, s < 0 ? u - .53f : u + .725f, kFoulV, kPinV + 1.3f, kFoot + .012f, true, kSteelDark * 1.2f);
        }
        for (int k = 0; k < 7; ++k) {                              // seven arrows and two rows of dots
            const float x = u + .15f * (float)(k - 3), v = kFoulV + 4.4f - .28f * std::fabs((float)(k - 3));
            tri(ink, kUp, w.h.at(x - .03f, kDeck + .004f, v - .13f), w.h.at(x + .03f, kDeck + .004f, v - .13f), w.h.at(x, kDeck + .004f, v + .06f),
                kPlum);
            flat(w.h, ink, x - .012f, x + .012f, kFoulV + 2.0f, kFoulV + 2.025f, kDeck + .004f, true, kPlum);
            flat(w.h, ink, x - .012f, x + .012f, kFoulV - .5f, kFoulV - .475f, kDeck + .008f, true, kPlum);
        }
        flat(w.h, ink, u - .525f, u + .525f, kFoulV - .03f, kFoulV + .03f, kDeck + .010f, true, kBlack);
        w.s.solid(u - .525f, u + .525f, kFoot, kDeck, kFoulV, kMaskV, Surface::Wood);
        // The pin deck: white and bright, black sides, a curtain at the back.
        NyPart& q = w.h.form(u, 35);
        panel(q.of(K::Moulded), w.stand(u, kFoot, kEndV - .35f, kToFront), -.725f, .725f, 0, 1.0f, 0, kBlack * 1.6f);
        const Face d = w.stand(u, kFoot, kMaskV + .1f, kToFront);
        for (float s : { -1.0f, 1.0f }) crate(q.of(K::SignBoard), d, s * .725f - .03f, s * .725f + .03f, 0, .98f, -2.3f, 0, kWhitewash, kNoFoot);
        bar(q.glow, d, -.68f, .68f, .90f, .96f, -.20f, -.16f, kCool, 0);
        w.person(u, kDeck, 15.5f + .7f * (float)(l % 3), kToBack, l % 2 ? Act::Look : Act::Work, l % 2 ? "watching his ball" : "about to bowl");
    }
    w.s.solid(1.65f, 12.6f, kFoot, kHigh, kMaskV, kEndV, Surface::Wood);
    for (int i = 0; i < 3; ++i) { const float u = pairU(i) + 1.8f; w.h.lamp(w.h.at(u, .95f + kFoot, kMaskV - .4f), 45, 6, kCool); }

    // The wall over the pins: a night sky with a ball for a moon.
    const Face m = w.stand(7.1f, kFoot, kMaskV, kToFront);
    NyPart& q = w.h.form(7.1f, 34);
    bar(q.of(K::Plaster), m, -5.45f, 5.5f, .98f, kHigh - kFoot, 0, .05f, kPlum, 0);
    bar(q.of(K::Chrome), m, -5.45f, 5.5f, .98f, 1.06f, .05f, .09f, kChrome, 0);
    Dice g(5);
    for (int i = 0; i < 40; ++i) {
        const float x = g.in(-5.2f, 5.2f), y = g.in(1.4f, 4.2f), r = g.in(.02f, .06f);
        for (int k = 0; k < 2; ++k)
            facing(q.glow, m.n, m.at(x - (k ? .2f : 1) * r, y, .06f + .003f * (float)k), m.at(x, y - (k ? 1 : .2f) * r, .06f + .003f * (float)k),
                   m.at(x + (k ? .2f : 1) * r, y, .06f + .003f * (float)k), m.at(x, y + (k ? 1 : .2f) * r, .06f + .003f * (float)k), kNeonGold * .8f);
    }
    for (int i = 0; i < 18; ++i) {                                 // a skyline cut out of the dark
        const float x = -5.4f + .6f * (float)i, h = g.in(.5f, 1.7f);
        panel(q.of(K::Plaster), m, x, x + .56f, 1.06f, 1.06f + h, .068f, kAqua * g.in(.35f, .7f));
        for (int k = 0; k < (int)(h * 3); ++k)
            if (g.chance(.6f))
                panel(q.glow, m, x + .1f + .2f * (float)(k % 2), x + .2f + .2f * (float)(k % 2), 1.2f + .28f * (float)k, 1.32f + .28f * (float)k,
                      .072f, kWarm * .6f);
    }
    rod(q.glow, m.at(-2.9f, 3.2f, .05f), m.at(-2.9f, 3.2f, .10f), .72f, .72f, kTang * 1.2f, 22);
    for (int i = 0; i < 3; ++i)
        rod(q.of(K::Plaster), m.at(-2.75f + .22f * (float)(i % 2), 3.4f + .2f * (float)(i / 2), .10f),
            m.at(-2.75f + .22f * (float)(i % 2), 3.4f + .2f * (float)(i / 2), .106f), .075f, .075f, kBlack, 10);
    neon(q, m, 1.5f, 2.9f, .66f, "TENPIN ALLEY", .10f, kNeonPink);
    (void)hall;
}
// Two lanes share a seat, a table to keep the score on, and the machine the balls come back by.
void pairOfLanes(VenueHouse& w, int k) {
    const float c = pairU(k) + 1.8f;
    ballRack(w, w.stand(c, kFoot, 12.4f, kToFront), 1.2f, 800u + (uint32_t)k);
    const Face s = w.stand(c, kFoot, 12.45f, kToBack);
    bankette(w, s, -1.25f, 1.25f, k == 1 ? kTang : kAqua, 1.0f);
    for (float x : { -.8f, .1f, .8f }) w.person(s, x, .32f, Act::Sit, "waiting his turn");
    if (k == 1) sit(w, s, .45f, .72f, "Watch the pins fly");
    {   // the return: a hood the balls come out of, a ring they stop in
        const Face f = w.stand(c, kDeck, 15.1f, kToFront);
        NyPart& q = w.thing(f);
        lathe(q.of(K::Metal), f.at(0, 0, 0),
              { { .34f, 0 }, { .26f, .40f }, { .34f, .62f }, { .36f, .70f }, { .30f, .70f }, { .26f, .62f }, { 0, .60f } }, kCreamy, 16);
        crate(q.of(K::Metal), f, -.18f, .18f, 0, .69f, -1.3f, -.30f, kPlum * 1.6f, kNoFoot);
        for (int i = 0; i < 3; ++i) {
            const float a = 2.1f * (float)i + .4f * (float)k;
            ball(q.of(K::Metal), f.at(.18f * std::sin(a), .73f, .18f * std::cos(a)), Vec3(.108f, .108f, .108f),
                 i == 0   ? kRed
                 : i == 1 ? kNavy * 3
                          : kBlack * 2,
                 6, 10);
        }
        solidOn(w.s, f, -.36f, .36f, 0, .8f, -1.3f, .36f, Surface::Metal);
    }
    {   // the desk with the paper on it, a lamp over it
        const Face f = w.stand(c, kFoot, 13.95f, kToFront);
        NyPart& q = w.thing(f);
        rod(q.of(K::Chrome), f.at(0, 0, 0), f.at(0, .74f, 0), .04f, .04f, kChrome, 8);
        crate(q.of(K::Wood), f, -.5f, .5f, .74f, .78f, -.2f, .2f, kCreamy, 0);
        for (float x : { -.24f, .24f }) {
            panel(q.of(K::Paper), { f.at(x, 0, 0), f.r, f.n, 0 }, -.18f, .18f, 0, 0, 0, kPaper);
            facing(q.of(K::Plaster), kUp, f.at(x - .18f, .785f, -.14f), f.at(x + .18f, .785f, -.14f), f.at(x + .18f, .785f, .12f),
                   f.at(x - .18f, .785f, .12f), kPaper);
            for (int i = 0; i < 4; ++i)
                facing(q.of(K::Plaster), kUp, f.at(x - .16f, .789f, -.12f + .06f * (float)i), f.at(x + .16f, .789f, -.12f + .06f * (float)i),
                       f.at(x + .16f, .789f, -.112f + .06f * (float)i), f.at(x - .16f, .789f, -.112f + .06f * (float)i), kNavy);
        }
        glassAt(q.of(K::Metal), f.at(.42f, .78f, .05f), .13f, Vec3(.5f, .28f, .05f));
        solidOn(w.s, f, -.5f, .5f, 0, .78f, -.2f, .2f, Surface::Wood);
    }
    {   // the boards overhead: names and frames in light
        const Face f = w.stand(c, 0, 17.4f, kToFront);
        NyPart& q = w.h.form(c, 17.4f);
        for (float e : { -.92f, .92f }) {
            crate(q.of(K::Enamel), f, e - .82f, e + .82f, 3.0f, 3.72f, -.12f, 0, kBlack * 2, 0);
            panel(q.glow, f, e - .77f, e + .77f, 3.05f, 3.67f, .006f, Vec3(.04f, .09f, .16f));
            rod(q.of(K::Chrome), f.at(e, 3.72f, -.06f), f.at(e, kHigh, -.06f), .02f, .02f, kChrome, 6);
            for (int r = 0; r < 3; ++r) {
                static const char* const who[6] = { "MAX", "RUTH", "SAL", "DOT", "IRV", "BEA" };
                print(q.glow, f, e - .73f, 3.49f - .19f * (float)r, .11f, who[(r + 2 * k + (e > 0 ? 3 : 0)) % 6], .012f, kNeonGold);
                for (int i = 0; i < 9; ++i)
                    if ((i * 7 + r * 3 + k) % 5)
                        print(q.glow, f, e - .28f + .115f * (float)i, 3.50f - .19f * (float)r, .075f, std::to_string((i * 5 + r * 2 + k * 3) % 9 + 1),
                              .012f, i < 4 + r ? kNeonCyan : kNeonPink);
            }
        }
        print(q.of(K::Plaster), f, -.05f, 3.8f, .2f, std::to_string(k + 1), .0f, kCreamy);
    }
}
void machines(VenueHouse& w, int pit) {
    for (int l = 0; l < 6; ++l) {                                  // one pinsetter for each lane: a frame, a wheel, a belt
        const Face f = w.stand(laneU(l), kFoot, 37.95f, kToBack);
        NyPart& q = w.thing(f);
        Mesh& m = q.of(K::Metal);
        crate(m, f, -.56f, .56f, .25f, 1.05f, -.56f, .13f, kAqua * .8f, 0);
        for (float x : { -.6f, .56f }) crate(m, f, x, x + .04f, 0, 1.9f, -.6f, .15f, kSteelDark * 1.5f, kNoFoot);
        crate(m, f, -.6f, .6f, 1.80f, 1.9f, -.6f, .15f, kSteelDark * 1.5f, 0);
        rod(q.of(K::Moulded), f.at(-.38f, .62f, .13f), f.at(-.38f, .62f, .19f), .16f, .16f, kRed, 12);
        beam(q.of(K::Moulded), f.at(-.38f, .78f, .21f), f.at(.1f, 1.5f, .21f), .02f, kRubber);
        gauge(q, f, .32f, .78f, .20f, .09f);
        print(q.of(K::Plaster), f, -.08f, .35f, .2f, std::to_string(l + 1), .155f, kCreamy);
        solidOn(w.s, f, -.62f, .62f, 0, 1.9f, -.6f, .2f, Surface::Metal);
    }
    const Face b = w.wallOf(pit, 2);
    buffet(w, shifted(b, w.x(pit, 2, 10.6f), .55f), -1.6f, 1.6f, .9f, .5f, K::Wood, kOak, kSteelDark, 4);
    NyPart& q = w.h.things.at(b.at(w.x(pit, 2, 10.6f), 0, 0));
    for (int i = 0; i < 9; ++i) pin(q, b.at(w.x(pit, 2, 9.4f) - .27f * (float)i, .9f, .25f), 7);
    for (int i = 0; i < 8; ++i) {
        const float x = w.x(pit, 2, 9.4f) - .3f * (float)i;
        beam(q.of(K::Metal), b.at(x, 1.5f, .04f), b.at(x + .02f, 1.8f + .04f * (float)(i % 3), .04f), .018f, i & 1 ? kSteel : kRed);
    }
    parcels(w, b, w.x(pit, 2, 5.4f), w.x(pit, 2, 2.4f), .5f, 1.6f, 9);
    w.person(w.stand(8.2f, kFoot, 38.75f, kToFront), 0, 0, Act::Work, "coaxing number four");
    serve(w, shifted(b, w.x(pit, 2, 8.2f), .1f), 0, .6f, NyUse::Work, kFinds, "Find the pin that rolled away");
    for (float u : { 3.0f, 7.0f, 11.0f }) tubes(w, u, 3.0f, 38.8f, 1.4f, true, 80);
}
}

void lanes(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Lanes, out, plan, 621, 26, 50);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 6.0f, .4f, D }, K::Brick, kBrick, .8f);
    w.base(house, K::Stone, kPlum * 1.2f, .8f);
    Finish foyer = finish(kAqua * 1.1f, 1.1f, kWalnut * 1.4f, Ground::Checks, Vec3(.62f, .58f, .48f), Vec3(.10f, .08f, .12f));
    foyer.grain = .5f; foyer.ceiling = kCreamy * .8f;
    Finish hall = finish(kPlum * 1.8f, 1.0f, kWalnut * 1.5f, Ground::Carpet, Vec3(.20f, .07f, .16f), kPlum);
    hall.ceiling = Vec3(.16f, .12f, .18f); hall.dress.crown = 0;
    const Finish back = finish(kConcrete, 0, kSlate, Ground::Plain, kConcrete * .8f, kConcrete * .8f);
    const int front = w.space({ .4f, R, kFoot, 4.0f, .8f, 7.6f }, foyer, "Tenpin Alley", .28f, .5f);
    const int main_ = w.space({ .4f, R, kFoot, kHigh, 7.95f, kEndV }, hall, "The lanes", .20f, .45f);
    const int pit = w.space({ .4f, R, kFoot, 3.0f, kEndV + .3f, D - .4f }, back, "Behind the pins", .18f, .35f);
    w.entrance(house, front, 0, 5.6f, 7.5f, 2.6f, kChrome);
    w.glass(front, 0, .9f, 5.0f, .8f, 3.5f, 3, 1, kChrome);
    w.glass(front, 0, 8.1f, 12.2f, .8f, 3.5f, 3, 1, kChrome);
    w.door(front, 2, 4.0f, 9.0f, 3.1f, kTang * .7f, .16f);
    w.leafed(main_, 2, .56f, 1.66f, kWalnut * 1.6f);
    w.raise();

    // ---- the front: a pin two storeys high with a ball about to take it
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(6, 0, 0));
    bar(s.of(K::Chrome), o, 0, W, 3.75f, 3.95f, 0, .5f, kChrome, 0);
    bar(s.of(K::Metal), o, 0, W, 3.95f, 5.6f, 0, .20f, kTang, 0);
    neon(s, o, 4.9f, 4.38f, .78f, "TENPIN ALLEY", .30f, kNeonGold, .13f);
    neonBox(s, o, .15f, 9.6f, 4.05f, 5.5f, .24f, kNeonPink);
    {
        const Vec3 c = o.at(11.3f, 3.95f, .62f);
        const float k = 10.0f;                                     // ten times a pin
        lathe(s.of(K::Plaster), c,
              { { .026f * k, 0 },
                { .060f * k, .115f * k },
                { .046f * k, .20f * k },
                { .023f * k, .255f * k },
                { .032f * k, .335f * k },
                { .016f * k, .378f * k },
                { 0, .381f * k } },
              Vec3(.72f, .70f, .64f), 18);
        for (float y : { 2.38f, 2.68f }) lathe(s.glow, c, { { .315f, y }, { .315f, y + .14f } }, kNeonRed, 18);
        beam(s.of(K::Ironwork), o.at(11.3f, 5.2f, 0), o.at(11.3f, 5.2f, .3f), .08f, kIron);
        ball(s.of(K::Enamel), o.at(10.25f, 4.6f, .75f), Vec3(.62f, .62f, .62f), kBlack * 2.5f, 10, 16);
        for (int i = 0; i < 3; ++i)
            rod(s.glow, o.at(8.6f - .1f * (float)i, 4.2f + .4f * (float)i, .7f), o.at(9.45f, 4.2f + .4f * (float)i, .7f), .03f, .03f, kNeonCyan, 6);
        for (int i = 0; i < 11; ++i) ball(s.glow, o.at(.6f + 1.19f * (float)i, 3.72f, .35f), Vec3(.05f, .05f, .05f), kWarm, 3, 6);
    }
    w.s.lamp(o.at(6.5f, 3.4f, 1.5f), 90, 10);
    w.person(o, 4.2f, 1.2f, Act::Stand, "waiting for the others");
    w.person(o, 9.4f, 1.3f, Act::Look, "watching through the glass", true);

    // ---- the foyer: shoes on the left, a bar on the right
    {
        const Face l = w.wallOf(front, 3), c = shifted(l, w.x(front, 3, 4.6f), 2.5f);
        buffet(w, c, -2.0f, 2.0f, 1.05f, .55f, K::Wood, kTang, kCreamy, 6);
        till(w.thing(c), turnedBack(c), 1.3f, 1.05f, .28f);
        Dice g(3);
        shop::ShelfLook k;
        k.high = 2.3f; k.rows = 7; k.col = kWalnut * 1.8f; k.skin = K::Varnished; k.deep = .32f;
        shop::shelves(w.pen(shifted(l, w.x(front, 3, 4.4f), .05f)), g, 5.0f, k, shop::Stock::Shoes, shop::Stock::Shoes);
        for (int i = 0; i < 4; ++i)
            for (float e : { -.06f, .06f })
                shop::shoe(w.pen(c).in(-1.2f + .6f * (float)i, 1.05f, -.28f), e, 0, 0, .27f, i & 1 ? kRed : kNavy * 2.5f, false);
        signOver(w, l, w.x(front, 3, 4.4f), 2.65f, .3f, "SHOES AND LANES", kPlum, kCreamy, true);
        serve(w, c, 0, .75f, NyUse::Shop, (int)ShopKind::Shoes, "Tenpin Alley: shoes and a lane");
        w.person(c, .4f, -.95f, Act::Work, "spraying shoes");
        w.person(c, -.9f, .7f, Act::Stand, "asking for size nine", true);
        const Face r = shifted(w.wallOf(front, 1), w.x(front, 1, 4.6f), 2.05f);
        BarLook b;
        b.body = kAqua * .8f; b.top = kCreamy; b.seat = kTang; b.stools = 5; b.taps = 3;
        barCounter(w, r, -2.1f, 2.1f, b, "pulling a beer");
        serve(w, r, .0f, .85f, NyUse::Shop, (int)ShopKind::Bar, "The Eleventh Frame");
        signOver(w, w.wallOf(front, 1), w.x(front, 1, 4.6f), 2.75f, .3f, "THE ELEVENTH FRAME", kPlum, kNeonGold, true);
        for (float u : { 3.0f, 6.5f, 10.4f })
            for (float v : { 2.6f, 5.8f }) pendant(w.h, w.h.at(u, 4.0f, v), .8f, .28f, nya::Light::Sputnik, u == 6.5f ? 70.0f : v < 3 ? 90.0f : 0.0f);
        extinguisher(w, w.wallOf(front, 2), w.x(front, 2, 2.6f));
        Mesh& t = w.h.things.at(w.h.at(7, 0, 7)).of(K::Metal);     // cups over the arch
        const Face bk = w.wallOf(front, 2);
        for (int i = 0; i < 7; ++i)
            lathe(t, bk.at(w.x(front, 2, 4.4f + .7f * (float)i), 3.28f, .16f),
                  { { .07f, 0 }, { .02f, .05f }, { .03f, .10f }, { .09f, .16f }, { .10f, .28f }, { .08f, .28f }, { 0, .18f } }, kGold, 9);
        bar(w.h.things.at(w.h.at(7, 0, 7)).of(K::Varnished), bk, w.x(front, 2, 9.1f), w.x(front, 2, 3.9f), 3.22f, 3.28f, .02f, .3f, kWalnut * 1.8f, 0);
    }
    // ---- the hall
    lanesAndDeck(w, main_);
    for (int k = 0; k < 3; ++k) pairOfLanes(w, k);
    {
        const Face l = w.wallOf(main_, 3), r = w.wallOf(main_, 1);
        static const char* const names[3] = { "COMET", "WILD RIVER", "BIG TOP" };
        for (int i = 0; i < 3; ++i)
            pinball(w, shifted(l, w.x(main_, 3, 8.7f + .95f * (float)i), .06f), names[i],
                    i == 0   ? kNavy * 2.5f
                    : i == 1 ? kTang
                             : kRed,
                    i == 0   ? kNeonBlue
                    : i == 1 ? kNeonGreen
                             : kNeonPink);
        jukebox(w, shifted(r, w.x(main_, 1, 8.8f), .06f));
        TableLook t;
        t.hx = .62f; t.hz = .36f; t.top = kCreamy; t.chair = kTang; t.seat = Seat::Shell; t.laid = true; t.who = "eating a hot dog between frames";
        dinnerTable(w, w.stand(10.3f, kFoot, 10.2f, kToFront), t);
        dinnerTable(w, w.stand(5.4f, kFoot, 10.2f, kToFront), t);
        for (int i = 0; i < 6; ++i) {                              // flags of the league along the walls
            const Face& f = i & 1 ? l : r;
            const float x = w.x(main_, i & 1 ? 3 : 1, 14.5f + 3.0f * (float)i);
            for (int q = 0; q < 4; ++q)
                tri(w.of3(f.at(x, 0, 0), K::Plaster), f.n, f.at(x - .8f + .4f * (float)q, 3.4f, .03f), f.at(x - .42f + .4f * (float)q, 3.4f, .03f),
                    f.at(x - .61f + .4f * (float)q, 2.7f, .03f), q & 1 ? kTang : kAqua * 1.2f);
            if (i < 4) {
                neon(w.h.things.at(f.at(x, 0, 0)), f, x + 1.9f, 2.6f, .34f, i & 1 ? "STRIKE" : "SPARE", .06f, i & 1 ? kNeonCyan : kNeonGold);
            }
        }
        for (int i = 0; i < 5; ++i) {                              // ribs of light across the ceiling, racing at the pins
            const float v = 19.0f + 3.2f * (float)i;
            const Face f = w.stand(7.1f, 0, v, kToFront);
            bar(w.h.form(7, v).of(K::Plaster), f, -5.6f, 5.6f, kHigh - .35f, kHigh, -.1f, .1f, kPlum * 1.8f, 0);
            for (float e : { -3.6f, 0.0f, 3.6f })
                panel(w.h.form(7, v).glow, f, e - 1.5f, e + 1.5f, kHigh - .28f, kHigh - .20f, .106f, i & 1 ? kNeonPink * .8f : kNeonBlue * .8f);
            w.h.lamp(w.h.at(i & 1 ? 4.0f : 10.0f, kHigh - .6f, v), 60, 10, i & 1 ? Vec3(1.0f, .55f, .8f) : Vec3(.6f, .75f, 1.0f));
        }
        for (float u : { 3.5f, 7.1f, 10.7f })
            for (float v : { 10.0f, 13.6f }) dish(w, u, kHigh, v, v > 12 || u == 7.1f ? 75.0f : 0.0f, kTang * .6f, 1.2f);
        speaker(w, shifted(r, w.x(main_, 1, 14.0f), .0f), 0, 3.0f, .5f, .8f, .4f, 2);
    }
    machines(w, pit);
    w.label("Tenpin Alley", .5f * W, 14);
}

void lanesMoves(VenueMoves& m) {
    int one, rack, ball_, bar_;
    { NyPart q; pin(q, Vec3(), 8); one = m.add(std::move(q), 34); }
    { NyPart q; for (int i = 0; i < 10; ++i) { float u, v; pinSpot(i, u, v); pin(q, Vec3(u, 0, v), 7); } rack = m.add(std::move(q), 34); }
    {
        NyPart q;                                                  // half red, half cream, so that one sees it roll
        ball(q.of(K::Enamel), Vec3(), Vec3(.108f, .108f, .108f), kRed * 1.1f, 7, 12);
        lathe(q.of(K::Metal), Vec3(), { { .1085f, -.022f }, { .1105f, 0 }, { .1085f, .022f } }, kCreamy, 14);
        ball_ = m.add(std::move(q), 40);
    }
    {
        NyPart q;
        const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 };
        crate(q.of(K::Brushed), f, -.68f, .68f, 0, .17f, -.03f, .03f, kSteel, 0);
        for (int i = 0; i < 6; ++i)
            facing(q.of(K::Plaster), f.n, f.at(-.62f + .22f * (float)i, .02f, .034f), f.at(-.52f + .22f * (float)i, .02f, .034f),
                   f.at(-.46f + .22f * (float)i, .15f, .034f), f.at(-.56f + .22f * (float)i, .15f, .034f), kTang);
        for (float x : { -.64f, .64f }) beam(q.of(K::Metal), f.at(x, .17f, 0), f.at(x, .8f, 0), .02f, kSteelDark * 2);
        bar_ = m.add(std::move(q), 34);
    }
    m.each([=, &m](VenueNow& n) {
        for (int l = 0; l < 6; ++l) {
            const float period = 12.5f + .9f * (float)l, all = n.t / period + .37f * (float)l, p = frac(all) * period, c = laneU(l);
            const uint32_t frame = (uint32_t)(l * 977) + (uint32_t)all;
            const float hook = .24f * (spread(frame) - .5f), roll = 2.5f;
            if (p < roll + .35f) {                                 // out from the foul line, curling in at the end
                const float s = p / roll, v = kFoulV + .3f + (kPinV - kFoulV - .4f) * s;
                n.spun(ball_, c + hook * 1.6f * std::sin(PI * std::min(1.0f, s)) + .1f * hook, kDeck + .108f, v, 0, (v - kFoulV) / .108f);
            } else if (p > 8.6f) {                                 // and home again, up out of the hood
                const float s = ease((p - 8.6f) / 1.0f), r = pairU(l / 2) + 1.8f;
                if (p < 11.0f) n.spun(ball_, r, kDeck + .80f - .12f * std::fabs(std::sin(4 * s)) * (1 - s), 16.2f - 1.0f * s, 0, -9 * s, .3f);
            }
            const bool far_ = n.eye.z < 2;
            const float hit = p - roll;
            if (hit < 0 || p > 7.6f) n.at(rack, c, kDeck, kPinV);
            else if (p > 6.0f) n.at(rack, c, kDeck + 1.3f * (1 - ease((p - 6.0f) / 1.5f)), kPinV);
            else if (!far_) for (int i = 0; i < 10; ++i) {
                float u, v;
                pinSpot(i, u, v);
                const float luck = spread(frame * 31 + (uint32_t)i), late = .05f + .055f * v / .264f, t = clampf(hit - late, 0.0f, 1.1f);
                const float push = p > 4.4f ? ease((p - 4.4f) / .9f) * 1.35f : 0;
                if (push > .2f && v + push > 1.5f) continue;
                if (luck > .86f) { if (kPinV + v > kPinV - .3f + push) n.at(one, c + u, kDeck, kPinV + v); continue; }
                const float dir = 1.3f * (luck - .43f) + 1.6f * u, go = (.25f + .5f * spread(frame * 17 + (uint32_t)i)) * ease(t / 1.1f);
                const float up = std::max(0.0f, 1.1f * t - 4.0f * t * t) * luck, tilt = HALF_PI * ease(t / .38f);
                const float x = clampf(c + u + go * std::sin(dir), c - .60f, c + .60f);
                n.spun(one, x, kDeck + .055f * ease(t / .38f) + up, kPinV + v + go * .8f + push, 0, tilt, dir + 3 * t * (luck - .4f));
            }
            const float down = p < 3.7f ? 0 : p < 4.1f ? ease((p - 3.7f) / .4f) : p < 7.7f ? 1 : 1 - ease((p - 7.7f) / .5f);
            const float back = p < 4.4f || p > 6.0f ? 0 : p < 5.3f ? ease((p - 4.4f) / .9f) : 1 - ease((p - 5.3f) / .7f);
            if (down > 0) n.at(bar_, c, kDeck + .02f + .85f * (1 - down), kPinV - .35f + 1.35f * back);
        }
        if (n.eye.z < 20) for (float v : { 3.6f, 6.0f }) fanAt(m, n, 6.5f, 4.0f, v, 1.8f);
    });
}

} } // namespace pm::nyven
