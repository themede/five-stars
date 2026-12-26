// NyVenueBrewery.cpp - Half Moon Ferry: a small brewery in Kings. Copper in front where the
// drinkers can see it, steel tanks behind, and a bottling line that rattles past the store.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kTap = 5.2f, kHigh = 7.6f, kTapB = 12.6f, kBrewA = 13.0f, kBrewB = 27.0f, kPackA = 27.4f;
const Vec3 kCopper(.56f, .26f, .11f), kInox(.50f, .53f, .56f), kHop(.20f, .34f, .12f), kAmber(.60f, .32f, .06f), kInk(.05f, .09f, .15f),
    kFoamCol(.72f, .69f, .60f);
struct Kettle { float u, v, r, high; };
const Kettle kMash{ 6.0f, 18.4f, 1.55f, 2.0f }, kBoil{ 11.2f, 18.4f, 1.45f, 2.3f };
const float kDeck_ = 1.55f;
// The bottling line: straight along u, past a filling wheel, to a table where they gather.
const float kLineV = 31.2f, kLineU0 = 5.0f, kLineU1 = 16.4f, kLineY = kFoot + .95f;
const Vec3 kWheel(9.0f, kLineY, 30.35f);

void copper(VenueHouse& w, const Kettle& k, bool open) {           // onion top, swan neck, rivets, a door one looks in by
    const Vec3 o = w.h.at(k.u, kFoot, k.v);
    NyPart& q = w.h.form(k.u, k.v);
    Mesh& m = q.of(K::Metal);
    const float r = k.r, h = k.high;
    lathe(q.of(K::Brick), o, { { r + .16f, 0 }, { r + .16f, .62f }, { r + .04f, .62f } }, kBrick, 24);
    const size_t from = m.verts.size();
    lathe(m, o, { { r, .62f }, { r + .02f, h * .7f }, { r, h } }, kCopper, 26);
    if (open)
        lathe(m, o, { { r, h }, { r + .06f, h + .04f }, { r + .06f, h + .10f }, { r - .06f, h + .10f }, { r - .06f, h - .25f } }, kCopper * 1.25f,
              26);
    else {
        lathe(m, o, { { r, h }, { r * .93f, h + .32f }, { r * .72f, h + .66f }, { r * .40f, h + .95f }, { .26f, h + 1.25f }, { .20f, h + 1.7f } },
              kCopper * 1.1f, 26);
        const Vec3 a = o + kUp * (h + 1.65f), b = w.h.at(k.u, kHigh + .02f, k.v);
        rod(m, a, b, .20f, .20f, kCopper, 12);
        for (float y : { h + 1.7f, h + 2.6f }) rod(m, o + kUp * y, o + kUp * (y + .06f), .24f, .24f, kBrass, 12);
    }
    smooth(m, from, .6f);
    for (int i = 0; i < 26; ++i) {
        const float a = TWO_PI * (float)i / 26;
        for (float y : { .75f, h * .72f })
            ball(m, o + Vec3((r + .02f) * std::cos(a), y, (r + .02f) * std::sin(a)), Vec3(.022f, .022f, .022f), kBrass, 2, 5);
    }
    solidOn(w.s, w.stand(k.u, kFoot, k.v, kToFront), -r * .8f, r * .8f, 0, h + (open ? .1f : 1.0f), -r * .8f, r * .8f, Surface::Metal);
    solidOn(w.s, w.stand(k.u, kFoot, k.v, kToFront), -r, r, 0, h, -r * .45f, r * .45f, Surface::Metal);
    solidOn(w.s, w.stand(k.u, kFoot, k.v, kToFront), -r * .45f, r * .45f, 0, h, -r, r, Surface::Metal);
}
void fermenter(VenueHouse& w, float u, float v, float r, float high, int no) {
    const Vec3 o = w.h.at(u, kFoot, v);
    NyPart& q = w.h.form(u, v);
    Mesh& m = q.of(K::Metal);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i + .785f;
        const Vec3 d(std::cos(a) * r * .82f, 0, std::sin(a) * r * .82f);
        rod(m, o + d, o + d + kUp * 1.3f, .045f, .045f, kInox * .8f, 7);
    }
    const size_t from = m.verts.size();
    lathe(m, o,
          { { .07f, .42f },
            { .16f, .55f },
            { r, 1.35f },
            { r, high - .3f },
            { r * .8f, high - .08f },
            { .22f, high },
            { .20f, high + .12f },
            { 0, high + .13f } },
          kInox, 22);
    smooth(m, from, .55f);
    for (float y : { 1.5f, .5f * (high + 1.2f), high - .4f }) rod(m, o + kUp * y, o + kUp * (y + .045f), r + .012f, r + .012f, kInox * 1.15f, 22);
    const Face f{ o + (w.s.plan.r * (u > 12 ? -1.0f : 1.0f)) * r, w.s.plan.in * (u > 12 ? -1.0f : 1.0f) * -1.0f, w.s.plan.r * (u > 12 ? -1.0f : 1.0f),
                  0 };
    rod(m, f.at(0, 1.75f, -.03f), f.at(0, 1.75f, .05f), .21f, .19f, kInox * 1.2f, 16);
    beam(m, f.at(-.16f, 1.75f, .07f), f.at(.16f, 1.75f, .07f), .018f, kChrome);
    gauge(q, f, 0, 2.35f, .02f, .10f);
    char t[4]; std::snprintf(t, sizeof t, "%d", no);
    written(q.of(K::Plaster), f, 0, 2.75f, .34f, .5f, t, .03f, kInk);
    rod(m, o + kUp * .42f, o + kUp * .2f, .05f, .05f, kChrome, 8);
    w.s.solid(u - r * .75f, u + r * .75f, kFoot, kFoot + high, v - r * .75f, v + r * .75f, Surface::Metal);
    w.s.solid(u - r, u + r, kFoot + 1.1f, kFoot + high - .3f, v - r * .4f, v + r * .4f, Surface::Metal);
}
void sacks(VenueHouse& w, float u, float v, float turn, int wide, int rows, const char* mark, uint32_t seed) {
    const Face f = w.stand(u, kFoot, v, turn);
    NyPart& q = w.thing(f);
    Dice g(seed);
    crate(q.of(K::Wood), f, -.42f * (float)wide, .42f * (float)wide, 0, .13f, -.55f, .55f, kOak, kNoFoot);
    for (int k = 0; k < rows; ++k) for (int i = 0; i < wide; ++i) {
        const Vec3 c = f.at(-.42f * (float)(wide - 1) + .84f * (float)i + g.in(-.04f, .04f), .24f + .20f * (float)k, g.in(-.05f, .05f));
        blob(q.of(K::Plaster), c, f.r * .42f, kUp * .125f, f.n * .56f, kCard * g.in(1.1f, 1.5f), 5, 12);
        if (k == rows - 1) written(q.of(K::Plaster), { c, f.r, normalize(f.n + kUp * .3f), 0 }, 0, -.04f, .09f, .5f, mark, .56f, kInk);
    }
    solidOn(w.s, f, -.42f * (float)wide, .42f * (float)wide, 0, .13f + .2f * (float)rows, -.55f, .55f, Surface::Default);
}
void kegs(VenueHouse& w, float u, float v, int nu, int nv, int high) {
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) for (int y = 0; y < high - ((i + k) % 3 == 2); ++y) {
        const Vec3 o = w.h.at(u + .46f * (float)i, kFoot + .56f * (float)y, v + .46f * (float)k);
        lathe(w.of3(o, K::Metal), o,
              { { .17f, 0 },
                { .19f, .04f },
                { .205f, .13f },
                { .195f, .27f },
                { .205f, .41f },
                { .19f, .50f },
                { .17f, .545f },
                { .15f, .545f },
                { .15f, .49f },
                { 0, .49f } },
              kInox * ((i + y) & 1 ? .9f : 1.05f), 13);
    }
    w.s.solid(u - .2f, u + .46f * (float)(nu - 1) + .2f, kFoot, kFoot + .56f * (float)high, v - .2f, v + .46f * (float)(nv - 1) + .2f,
              Surface::Metal);
}
void taproom(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    const Face c = shifted(b, w.x(room, 2, 17.8f), 1.75f);         // the bar, its taps in a copper pipe under a board of names
    BarLook k;
    k.body = kInk * 2; k.top = kOak * 1.4f; k.seat = kCopper * .8f; k.stools = 9; k.taps = 0; k.back = false;
    barCounter(w, c, -4.6f, 4.6f, k, "pouring it slowly, as it should be");
    NyPart& q = w.thing(c);
    beam(q.of(K::Metal), c.at(-2.4f, 1.62f, -.30f), c.at(2.4f, 1.62f, -.30f), .055f, kCopper * 1.2f);
    for (float x : { -2.3f, 0.0f, 2.3f }) rod(q.of(K::Metal), c.at(x, 1.08f, -.30f), c.at(x, 1.62f, -.30f), .04f, .04f, kCopper, 9);
    for (int i = 0; i < 11; ++i) {
        const float x = -2.1f + .42f * (float)i;
        beam(q.of(K::Bronze), c.at(x, 1.60f, -.25f), c.at(x, 1.50f, -.17f), .013f, kBrass);
        rod(q.of(K::Wood), c.at(x, 1.68f, -.30f), c.at(x, 1.92f, -.27f), .018f, .030f, i % 3 == 0 ? kRed : i % 3 == 1 ? kHop * 1.6f : kAmber, 8);
    }
    for (int i = 0; i < 14; ++i)
        glassAt(q.of(K::Metal), c.at(-4.3f + .17f * (float)(i % 7) + (i > 6 ? 7.4f : 0.0f), 1.08f, i & 1 ? -.30f : -.12f), .17f,
                i % 3 ? kAmber : kFoamCol * .4f);
    for (float x : { -3.0f, .8f, 3.6f })
        for (int i = 0; i < 4; ++i)
            glassAt(q.of(K::Metal), c.at(x + .11f * (float)i, 1.08f, .18f), .15f,
                    i == 0   ? Vec3(.66f, .50f, .14f)
                    : i == 1 ? kAmber
                    : i == 2 ? Vec3(.30f, .10f, .03f)
                             : Vec3(.07f, .035f, .02f));    // four small ones on a board: pale to black
    serve(w, c, 0, .95f, NyUse::Shop, (int)ShopKind::Bar, "Half Moon Ferry Brewery");
    {   // what there is today, in chalk
        const Face m = shifted(b, w.x(room, 2, 17.8f), .02f);
        bar(w.thing(m).of(K::Wood), m, -4.4f, 4.4f, 2.3f, 4.5f, 0, .05f, kOak, 0);
        panel(w.thing(m).of(K::Plaster), m, -4.3f, 4.3f, 2.4f, 4.4f, .055f, kInk * .9f);
        static const char* const beer[8] = { "FERRYMAN PALE", "LOW TIDE WHEAT", "RUST RED", "NIGHT CROSSING",
                                             "BARGE BITTER",  "FOGHORN STOUT",  "PIER RYE", "HARBOR SOUR" };
        for (int i = 0; i < 8; ++i) {
            const float x = i < 4 ? -4.05f : .35f, y = 3.92f - .43f * (float)(i % 4);
            print(w.thing(m).of(K::Plaster), m, x, y, .25f, beer[i], .062f, i % 3 == 1 ? kAmber * 1.3f : kPaper);
            char p[4]; std::snprintf(p, sizeof p, "%d", 6 + i % 3);
            print(w.thing(m).of(K::Plaster), m, x + 3.5f, y, .25f, p, .062f, kAmber * 1.4f);
        }
    }
    for (int i = 0; i < 4; ++i) {                                  // long tables end to end, for people who came alone
        const Face t = w.stand(5.0f + 4.0f * (float)i, kFoot, 5.0f, kToRight);
        TableLook look_;
        look_.hx = 1.5f;
        look_.hz = .42f;
        look_.perSide = 3;
        look_.top = kOak * 1.5f;
        look_.seat = Seat::Stool;
        look_.chair = kInk * 3;
        look_.laid = false;
        look_.who = i == 0   ? "arguing about hops"
                    : i == 1 ? "on the third of four small ones"
                    : i == 2 ? "at somebody's leaving do"
                             : "playing dominoes";
        dinnerTable(w, t, look_);
        for (int g = 0; g < 7; ++g)
            glassAt(w.thing(t).of(K::Metal), t.at(-1.2f + .4f * (float)g, .75f, g & 1 ? .22f : -.2f), .16f,
                    g % 3 == 0 ? Vec3(.10f, .05f, .02f) : kAmber);
        plateAt(w.thing(t).of(K::Plaster), t.at(.1f, .75f, 0), .15f, kOak * 1.8f);
    }
    for (int i = 0; i < 2; ++i) {      // barrels to stand at by the window
        const Vec3 o = w.h.at(2.2f + 19.0f * (float)i, kFoot, 2.7f);
        barrel(w.h.things.at(o), o, .36f, 1.02f, kOak * 1.3f, kIron);
        w.s.solid(1.9f + 19.0f * (float)i, 2.5f + 19.0f * (float)i, kFoot, kFoot + 1.02f, 2.4f, 3.0f);
        for (int g = 0; g < 3; ++g)
            glassAt(w.of3(o, K::Metal), o + kUp * 1.02f + Vec3(.17f * std::cos(2.1f * (float)g), 0, .17f * std::sin(2.1f * (float)g)), .16f, kAmber);
        w.person(2.2f + 19.0f * (float)i + (i ? -.85f : .85f), kFoot, 2.7f, i ? kToRight : kToLeft, Act::Stand, "explaining yeast to a friend");
        w.person(2.2f + 19.0f * (float)i, kFoot, 3.6f, kToFront, Act::Look, "watching the street through a glass");
    }
    named(w.h.form(2, 7).of(K::Plaster), l, w.x(room, 3, 6.6f), 3.1f, .8f, 9.6f, "DRINK LOCAL", .03f, kInk * 3);
    for (int i = 0; i < 3; ++i)
        painting(w.h, r, w.x(room, 1, 3.0f + 3.2f * (float)i), 1.7f, 1.7f, 1.2f, i == 1 ? Picture::Chart : Picture::Harbour, kOak);

    for (int i = 0; i < 6; ++i) {
        const float u = 3.4f + 3.5f * (float)i;
        {
            const float v = 5.0f;
            const Vec3 p = w.h.at(u, 2.9f, v);
            lathe(w.of3(p, K::Metal), p, { { .36f, 0 }, { .34f, .03f }, { .12f, .22f }, { .05f, .34f } }, kCopper, 14);
            ball(w.h.things.at(p).glow, p + kUp * .02f, Vec3(.08f, .07f, .08f), kWarm, 4, 8);
            beam(w.of3(p, K::Metal), p + kUp * .34f, w.h.at(u, kTap, v), .010f, kBlack);
            if (i % 2 == 0) w.h.lamp(p - kUp * .25f, 90, 9);
        }
    }
    for (float u : { 14.6f, 18.0f, 21.0f }) w.h.lamp(w.h.at(u, 3.6f, 9.0f), 70, 8);
    for (int i = 0; i < 6; ++i) beamAlong(w, 1.0f + 4.4f * (float)i, .8f, 1.0f + 4.4f * (float)i, kTapB, kTap, .24f, .36f, K::Wood, kOak * .8f);
    // The window onto the coppers has its own rail to lean on.
    crate(w.thing(shifted(b, w.x(room, 2, 6.6f))).of(K::Wood), shifted(b, w.x(room, 2, 6.6f)), -4.0f, 4.0f, 1.02f, 1.07f, .02f, .34f, kOak * 1.5f, 0);
    for (float x : { -2.8f, -1.2f, 1.6f })
        w.person(shifted(b, w.x(room, 2, 6.6f)), x, .75f, Act::Look, x < -2 ? "watching the paddle go round" : "smelling the malt", true);
    look(w, shifted(b, w.x(room, 2, 6.6f)), .3f, .75f, "Four hours in the copper, three weeks in the dark");
}
void brewhouse(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1);
    copper(w, kMash, true);
    copper(w, kBoil, false);
    // A platform of grating to look into the mash, with steps from the left.
    const Face p = w.stand(kMash.u, kFoot, kMash.v + 2.5f, kToFront);
    crate(w.thing(p).of(K::Metal), p, -1.8f, 1.8f, kDeck_ - .06f, kDeck_, -.75f, .75f, kSteelDark * 1.5f, 0);
    for (float x : { -1.7f, 1.7f })
        for (float d : { -.68f, .68f })
            crate(w.thing(p).of(K::Metal), p, x - .04f, x + .04f, 0, kDeck_ - .06f, d - .04f, d + .04f, kSteelDark, kNoFoot);
    solidOn(w.s, p, -1.8f, 1.8f, kDeck_ - .06f, kDeck_, -.75f, .75f, Surface::Metal);
    solidOn(w.s, p, -1.8f, 1.8f, 0, kDeck_ - .3f, -.70f, .70f, Surface::Metal);
    railing(w.h, p.at(-1.75f, kDeck_, -.72f), p.at(1.75f, kDeck_, -.72f), 1.0f, nya::Rail::Cable);
    railing(w.h, p.at(1.75f, kDeck_, -.72f), p.at(1.75f, kDeck_, .72f), 1.0f, nya::Rail::Cable);
    steps(w, w.stand(kMash.u - 1.8f - 2.52f, kFoot, kMash.v + 2.5f, kToRight), 1.3f, kDeck_, .28f, kSteelDark * 1.6f, kSteelDark, 3,
          nya::Rail::Cable);
    w.person(shifted(p, 0, 0, kDeck_), .3f, .2f, Act::Work, "stirring with a paddle taller than himself");
    look(w, shifted(p, 0, 0, kDeck_), -.8f, .1f, "Porridge for giants");
    {   // the brewer's desk between the coppers: valves, dials, a hydrometer, a book
        const Face d = w.stand(8.6f, kFoot, 15.2f, kToFront);
        NyPart& q = w.thing(d);
        crate(q.of(K::Metal), d, -1.1f, 1.1f, 0, 1.0f, -.25f, .15f, kInk * 3, kNoFoot);
        crate(q.of(K::Metal), d, -1.1f, 1.1f, 1.0f, 1.85f, -.25f, -.12f, kInk * 3.4f, 0);
        for (int i = 0; i < 6; ++i) gauge(q, d, -.85f + .34f * (float)i, 1.52f, -.115f, i % 2 ? .10f : .13f);
        for (int i = 0; i < 5; ++i) {
            const Vec3 c = d.at(-.8f + .4f * (float)i, 1.0f, .02f);
            rod(q.of(K::Bronze), c, c + kUp * .10f, .02f, .02f, kBrass, 6);
            for (int k = 0; k < 10; ++k) {
                const float a = TWO_PI * (float)k / 10, e = a + TWO_PI / 10;
                beam(q.of(K::Metal), c + kUp * .11f + d.r * (.10f * std::cos(a)) + d.n * (.10f * std::sin(a)),
                     c + kUp * .11f + d.r * (.10f * std::cos(e)) + d.n * (.10f * std::sin(e)), .012f, i % 2 ? kRed : kHop * 1.7f);
            }
        }
        solidOn(w.s, d, -1.1f, 1.1f, 0, 1.85f, -.25f, .15f, Surface::Metal);
        w.person(d, -.3f, .75f, Act::Work, "writing the temperature in the book", true);
        serve(w, d, .6f, .75f, NyUse::Work, kFinds, "Find where the cold tap leaks");
    }
    for (int i = 0; i < 3; ++i) fermenter(w, 22.1f, 15.2f + 2.75f * (float)i, 1.05f, 5.2f, i + 1);
    for (int i = 0; i < 3; ++i) fermenter(w, 17.9f, 15.2f + 2.75f * (float)i, 1.05f, 5.2f, i + 4);
    fermenter(w, 1.85f, 15.4f, 1.0f, 4.4f, 7);
    w.person(19.9f, kFoot, 17.6f, kToRight, Act::Work, "drawing a sample from number two");
    w.person(20.0f, kFoot, 21.2f, kToFront, Act::Work, "hosing the floor");
    sacks(w, 14.4f, 25.4f, kToFront, 3, 6, "PALE MALT", 3);
    sacks(w, 11.4f, 25.6f, kToFront, 2, 4, "RYE", 4);
    sacks(w, 1.6f, 25.2f, kToRight, 2, 5, "OATS", 5);
    w.person(12.9f, kFoot, 24.3f, kToBack, Act::Work, "carrying malt on one shoulder");
    // Pipes: from the mash to the copper, from there across the ceiling to the tanks.
    pipeRun(w, { w.h.at(7.4f, kFoot + .9f, 18.4f), w.h.at(9.8f, kFoot + .9f, 18.4f) }, .06f, kCopper);
    pipeRun(w,
            { w.h.at(12.5f, kFoot + 1.5f, 18.4f), w.h.at(14.6f, kFoot + 1.5f, 18.4f), w.h.at(14.6f, 6.4f, 18.4f), w.h.at(20.0f, 6.4f, 18.4f),
              w.h.at(20.0f, 6.4f, 15.0f) },
            .06f, kInox * 1.1f);
    for (int i = 0; i < 3; ++i)
        for (float u : { 18.0f, 22.0f })
            pipeRun(w,
                    { w.h.at(20.0f, 6.4f, 15.2f + 2.6f * (float)i), w.h.at(u, 6.4f, 15.2f + 2.75f * (float)i),
                      w.h.at(u, 5.4f, 15.2f + 2.75f * (float)i) },
                    .035f, kInox);
    w.s.solid(14.52f, 14.68f, kFoot, 6.4f, 18.3f, 18.5f, Surface::Metal);
    for (float v : { 15.0f, 19.4f, 23.8f }) {
        joist(w, .4f, v, 23.6f, v, kHigh, .7f, kInk * 3);
        for (float u : { 3.2f, 8.6f, 14.4f, 20.0f }) dish(w, u, kHigh, v + 1.6f, 85, kCopper * .8f, 1.8f);
    }
    named(w.h.form(2, 20).of(K::Plaster), l, w.x(room, 3, 20.4f), 5.0f, .9f, 10.0f, "HALF MOON FERRY", .03f, kPaper);
    for (int i = 0; i < 4; ++i) bill(w, r, w.x(room, 1, 24.0f + .8f * (float)i), 2.1f, .6f, .85f, 1050u + (uint32_t)i);
}
void packing(VenueHouse& w, int room, int cold) {
    const Face b = w.wallOf(room, 2);
    {   // the belt: a frame, rails, a motor; the bottles and the wheel are in moves
        const Face f = w.stand(.5f * (kLineU0 + kLineU1), kFoot, kLineV, kToFront);
        const float h = .5f * (kLineU1 - kLineU0);
        Mesh& m = w.h.form(12, kLineV).of(K::Metal);
        crate(m, f, -h, h, .82f, .95f, -.14f, .14f, kInox, 0);
        for (float d : { -.15f, .15f }) crate(m, f, -h, h, 1.02f, 1.05f, d - .008f, d + .008f, kChrome, 0);
        for (int i = 0; i < 8; ++i) {
            const float x = -h + .3f + (2 * h - .6f) * (float)i / 7;
            crate(m, f, x - .03f, x + .03f, 0, .82f, -.12f, .12f, kInox * .8f, kNoFoot);
        }
        solidOn(w.s, f, -h, h, 0, 1.05f, -.18f, .18f, Surface::Metal);
        const Vec3 o = w.h.at(kWheel.x, kFoot, kWheel.z);          // the filler: a foot, a hood on a post, a glass round it
        lathe(m, o, { { .75f, 0 }, { .75f, .80f }, { .70f, .86f }, { 0, .86f } }, kInox * .9f, 22);
        rod(m, o + kUp * .86f, o + kUp * 2.3f, .12f, .12f, kChrome, 12);
        lathe(m, o, { { .62f, 1.95f }, { .66f, 2.0f }, { .66f, 2.35f }, { .30f, 2.55f }, { 0, 2.58f } }, kInox * 1.05f, 22);
        w.s.solid(kWheel.x - .6f, kWheel.x + .6f, kFoot, kFoot + 2.4f, kWheel.z - .6f, kWheel.z + .6f, Surface::Metal);
        const Face c = w.stand(13.4f, kFoot, 30.72f, kToBack);     // the capper, beating time; the labels on their reel
        crate(m, c, -.35f, .35f, 0, 1.05f, -.55f, .25f, kInk * 3, kNoFoot);
        for (float x : { -.25f, .25f }) crate(m, c, x - .04f, x + .04f, 1.05f, 2.1f, -.1f, 0, kInk * 3, kNoFoot);
        crate(m, c, -.32f, .32f, 2.1f, 2.4f, -.3f, .62f, kRed, 0);
        solidOn(w.s, c, -.35f, .35f, 0, 2.4f, -.55f, .28f, Surface::Metal);
        lathe(m, w.h.at(15.2f, kFoot, 30.5f), { { .3f, 0 }, { .3f, 1.0f }, { .08f, 1.02f }, { .06f, 1.5f }, { 0, 1.5f } }, kInk * 3, 14);
        w.s.solid(14.92f, 15.48f, kFoot, kFoot + 1.5f, 30.22f, 30.78f, Surface::Metal);
        crate(m, f, h, h + 1.3f, .80f, .94f, -.75f, .75f, kInox, 0);          // where they gather
        for (float x : { h + .1f, h + 1.2f })
            for (float d : { -.65f, .65f }) crate(m, f, x - .03f, x + .03f, 0, .8f, d - .03f, d + .03f, kInox * .8f, kNoFoot);
        solidOn(w.s, f, h, h + 1.3f, 0, 1.0f, -.75f, .75f, Surface::Metal);
        for (int i = 0; i < 30; ++i) {
            const Vec3 p = f.at(h + .15f + .2f * (float)(i % 6), .94f, -.6f + .22f * (float)(i / 6) + .05f * (float)(i % 2));
            bottleAt(w.of3(p, K::Metal), p, .25f, Vec3(.20f, .09f, .03f));
        }
        const Face g = turnedBack(f);
        w.person(g, -h - .6f, 1.2f, Act::Work, "packing twelve to a case", true);
        w.person(g, h - .4f, 1.0f, Act::Work, "feeding in empties", true);
        w.person(g, 0, 1.0f, Act::Look, "looking for a crooked label", true);
        serve(w, g, -2.4f, .85f, NyUse::Work, kParcels, "Two cases for a wedding");
    }
    kegs(w, 2.2f, 38.0f, 7, 3, 2);
    kegs(w, 1.0f, 28.4f, 3, 5, 3);
    for (int i = 0; i < 4; ++i)
        crates(w, w.stand(8.2f + 1.7f * (float)i, kFoot, 38.6f, kToFront), 0, 0, 3, 3 + i % 2, kOak * 1.2f, 60u + (uint32_t)i);
    for (int i = 0; i < 2; ++i) crates(w, w.stand(5.0f + 1.7f * (float)i, kFoot, 34.4f, kToFront), 0, 0, 2, 2 + i, kOak * 1.2f, 66u + (uint32_t)i);
    w.person(8.2f, kFoot, 35.6f, kToBack, Act::Work, "rolling a barrel by its rim");
    for (float v : { 29.2f, 33.4f, 37.4f }) for (float u : { 3.0f, 9.0f, 14.6f }) tubes(w, u, 4.6f, v, 2.4f, true, 80);
    named(w.h.form(8, 39).of(K::Plaster), b, w.x(room, 2, 8.4f), 3.1f, .6f, 11.0f, "SOBER HANDS ONLY", .03f, kInk * 3);
    {   // the cold room: oak on its side in two storeys, a tasting table with one candle
        const Face r = w.wallOf(cold, 1);
        for (int y = 0; y < 2; ++y) for (int i = 0; i < 5; ++i) {
            const Vec3 c = w.h.at(22.5f, kFoot + .52f + .78f * (float)y, 29.4f + (y ? .45f : 0.0f) + .92f * (float)i), a = w.s.plan.r * .55f;
            if (y && i == 4) continue;
            Mesh& m = w.of3(c, K::Wood);
            const float q[5] = { -1, -.5f, 0, .5f, 1 }, s[5] = { .34f, .41f, .44f, .41f, .34f };
            for (int k = 0; k < 4; ++k) rod(m, c + a * q[k], c + a * q[k + 1], s[k], s[k + 1], kOak * (1.1f + .1f * (float)(i % 3)), 14);
            for (float h : { -.72f, -.3f, .3f, .72f })
                rod(w.of3(c, K::Metal), c + a * (h - .04f), c + a * (h + .04f), .415f + .02f * (h * h < .2f ? 1.0f : -1.2f),
                    .415f + .02f * (h * h < .2f ? 1.0f : -1.2f), kIron * 1.4f, 14);
        }
        solidOn(w.s, r, w.x(cold, 1, 34.0f), w.x(cold, 1, 28.9f), 0, 1.8f, .4f, 1.7f);
        const Vec3 t = w.h.at(20.2f, kFoot, 36.4f);
        barrel(w.h.things.at(t), t, .38f, .95f, kOak * 1.2f, kIron);
        w.s.solid(19.9f, 20.5f, kFoot, kFoot + .95f, 36.1f, 36.7f);
        rod(w.of3(t, K::Plaster), t + kUp * .95f, t + kUp * 1.08f, .02f, .02f, kPaper, 7);
        ball(w.h.things.at(t).glow, t + kUp * 1.11f, Vec3(.010f, .022f, .010f), kNeonGold, 3, 6);
        for (int i = 0; i < 3; ++i)
            glassAt(w.of3(t, K::Metal), t + kUp * .95f + Vec3(.22f * std::cos(2.1f * (float)i), 0, .22f * std::sin(2.1f * (float)i)), .13f,
                    Vec3(.12f, .05f, .02f));
        w.person(19.4f, kFoot, 36.4f, kToRight, Act::Stand, "holding it to the candle");
        w.person(20.2f, kFoot, 35.6f, kToBack, Act::Look, "waiting to be told what to think");
        globe(w, 20.4f, 3.6f, 31.0f, .13f, 45, .3f);
        globe(w, 21.4f, 3.6f, 37.6f, .13f, 45, .3f);
    }
}
}

void brewery(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Brewery, out, plan, 721, 26, 44);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 8.8f, .4f, D }, K::Brick, kBrick * 1.05f, .9f);
    w.base(house, K::Stone, kInk * 2.4f, 1.0f);
    Finish pub = finish(kPaper * .95f, 1.2f, kInk * 2.6f, Ground::Boards, kOak * 1.2f, kOak);
    pub.dress.crown = .08f; pub.grain = .2f; pub.ceiling = kPaper * .9f;
    Finish works = finish(kBrick, 1.9f, kTileWhite * .95f, Ground::Tiles, kBrickDark * 1.4f, kBrickDark * 1.2f);
    works.dress.skin = K::Brick; works.dress.dadoSkin = K::Plaster; works.dress.crown = 0; works.grain = .42f; works.ceiling = kInk * 2;
    Finish pack = finish(kWhitewash, 0, kSlate, Ground::Plain, kConcrete, kConcrete);
    pack.dress.crown = 0;
    Finish cellar = finish(kBrickDark, 0, kSlate, Ground::Plain, kConcrete * .6f, kConcrete * .6f);
    cellar.dress.skin = K::Brick; cellar.dress.crown = 0; cellar.ceiling = kBrickDark * .8f;
    const int tap = w.space({ .4f, R, kFoot, kTap, .8f, kTapB }, pub, "Half Moon Ferry taproom", .24f, .6f);
    const int brew = w.space({ .4f, R, kFoot, kHigh, kBrewA, kBrewB }, works, "Half Moon Ferry brewhouse", .22f, .35f);
    const int bott = w.space({ .4f, 17.9f, kFoot, 4.6f, kPackA, D - .4f }, pack, "Half Moon Ferry bottling", .24f, .4f);
    const int cold = w.space({ 18.3f, R, kFoot, 3.6f, kPackA, D - .4f }, cellar, "Half Moon Ferry barrels", .10f, .75f);
    w.entrance(house, tap, 0, 10.9f, 13.1f, 2.6f, kInk * 3);
    for (float u : { 1.2f, 5.9f, 14.0f, 18.7f }) w.glass(tap, 0, u, u + 4.1f, .95f, 4.3f, 4, 3, kInk * 3);
    w.glass(tap, 2, 2.4f, 10.8f, 1.25f, 4.4f, 5, 2, kInk * 3);
    w.door(tap, 2, 11.4f, 12.7f, 2.3f, kInk * 3);
    w.door(brew, 2, 7.6f, 10.0f, 2.8f, kSteelDark);
    w.door(brew, 2, 19.4f, 20.6f, 2.2f, kOak);
    w.windows(house, 0, .8f, W - .8f, 6, 2.2f, 5.9f, 7.8f, 4, 2, kInk * 3, kLimeDark);
    w.raise();

    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(12, 0, 0));
    course(w, o, 0, W, 5.3f, .3f, .2f, kLimeDark);
    course(w, o, 0, W, 8.2f, .55f, .45f, kLimeDark);
    named(s.of(K::Metal), o, 12.0f, 4.52f, .56f, 19.0f, "HALF MOON FERRY BREWERY", .20f, kCopper * 1.4f);
    for (float x : { .5f, 5.6f, 10.5f, 13.5f, 18.4f, 23.5f }) pilasterOn(w, o, x, .24f, .1f, 8.2f, .16f, kBrick * .85f);
    {   // a half moon in copper over the door, a glass under it
        const Vec3 c = o.at(12, 7.3f, .35f);
        for (int i = 0; i < 12; ++i) {
            const float a = HALF_PI + PI * (float)i / 12, b = HALF_PI + PI * (float)(i + 1) / 12;
            auto in = [&](float t) { return c + o.r * (.85f * std::cos(t)) + kUp * (.85f * std::sin(t)); };
            auto cut = [&](float t) { return c + o.r * (.42f * std::cos(t) + .02f) + kUp * (.83f * std::sin(t)); };
            if (length(in(a)-cut(a)) < .02f || length(in(b)-cut(b)) < .02f) {
                const bool first = length(in(a)-cut(a)) < .02f;
                tri(s.of(K::Metal), o.n, in(a), in(b), first ? cut(b) : cut(a), kCopper * 1.5f);
                continue;
            }
            facing(s.of(K::Metal), o.n, in(a), in(b), cut(b), cut(a), kCopper * 1.5f);
        }
        for (float x : { -.5f, .1f }) beam(s.of(K::Ironwork), c + o.r * x, c + o.r * x - o.n * .34f, .02f, kIron);
    }
    lathe(s.of(K::Metal), o.at(1.6f, 0, .8f), { { .34f, 0 }, { .40f, .1f }, { .44f, .5f }, { .40f, .92f }, { .34f, 1.02f }, { 0, 1.0f } },
          kOak * 1.3f, 14);
    solidOn(w.s, o, 1.25f, 1.95f, 0, 1.02f, .45f, 1.15f);
    w.s.lamp(o.at(12, 3.6f, 1.0f), 90, 10);
    w.person(o, 2.6f, 1.0f, Act::Stand, "with a glass he should not have outside", true);
    w.person(o, 15.0f, 1.2f, Act::Look, "reading what is on today", true);

    taproom(w, tap);
    brewhouse(w, brew);
    packing(w, bott, cold);
    w.label("Half Moon Ferry Brewery", 12, 18);
}

void breweryMoves(VenueMoves& m) {
    int paddle, bottle, full, wheel, cap, steam, reel, froth;
    {
        NyPart q;                                                  // rakes on a shaft, turning in the mash
        rod(q.of(K::Metal), Vec3(0, -.4f, 0), Vec3(0, 1.0f, 0), .06f, .06f, kInox, 10);
        for (int i = 0; i < 2; ++i) {
            const Vec3 d(i ? 0.0f : 1.0f, 0, i ? 1.0f : 0.0f);
            beam(q.of(K::Metal), d * -1.35f, d * 1.35f, .035f, kInox);
            for (int k = 0; k < 8; ++k) {
                const Vec3 p = d * (-1.25f + .357f * (float)k);
                beam(q.of(K::Metal), p, p - kUp * .35f, .018f, kInox * .85f);
            }
        }
        rod(q.of(K::Bronze), Vec3(0, .85f, 0), Vec3(0, 1.0f, 0), .22f, .22f, kBrass, 14);
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14;
            block(q.of(K::Metal), Vec3(.24f * std::cos(a), .925f, .24f * std::sin(a)), Vec3(std::cos(a), 0, std::sin(a)) * .035f, Vec3(0, .06f, 0),
                  Vec3(-std::sin(a), 0, std::cos(a)) * .022f, kBrass * .9f);
        }
        paddle = m.add(std::move(q), 34);
    }
    {
        NyPart q;                                                  // the mash itself: a slow skin with islands on it
        rod(q.of(K::Plaster), Vec3(0, -.02f, 0), Vec3(), 1.46f, 1.46f, Vec3(.46f, .32f, .15f), 24);
        Dice g(8);
        for (int i = 0; i < 22; ++i) {
            const float a = g.in(0, TWO_PI), r = g.in(.2f, 1.25f), s = g.in(.06f, .2f);
            blob(q.of(K::Plaster), Vec3(r * std::cos(a), .001f * (float)i, r * std::sin(a)), Vec3(std::cos(a) * s, 0, std::sin(a) * s), kUp * .012f,
                 Vec3(-std::sin(a), 0, std::cos(a)) * (s * 1.7f), i % 3 ? kFoamCol * .9f : Vec3(.36f, .22f, .09f), 2, 8);
        }
        froth = m.add(std::move(q), 30);
    }
    for (int k = 0; k < 2; ++k) {
        NyPart q;
        bottleAt(q.of(K::Metal), Vec3(), .25f, k ? Vec3(.20f, .09f, .03f) : Vec3(.30f, .20f, .10f));
        if (k) {
            lathe(q.of(K::Plaster), Vec3(0, .04f, 0), { { .0335f, 0 }, { .0335f, .08f } }, kPaper, 9);
            rod(q.of(K::Bronze), Vec3(0, .245f, 0), Vec3(0, .262f, 0), .016f, .016f, kBrass, 7);
        }
        (k ? full : bottle) = m.add(std::move(q), 22);
    }
    {
        NyPart q;                                                  // the wheel: twelve bottles under twelve spouts
        rod(q.of(K::Metal), Vec3(0, -.06f, 0), Vec3(0, 0, 0), .60f, .60f, kChrome, 24);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12;
            const Vec3 p(.50f * std::cos(a), 0, .50f * std::sin(a));
            bottleAt(q.of(K::Metal), p, .25f, Vec3(.26f, .14f, .06f));
            rod(q.of(K::Bronze), p + kUp * .27f, p + kUp * .62f, .012f, .022f, kBrass, 6);
        }
        rod(q.of(K::Metal), Vec3(0, .60f, 0), Vec3(0, .68f, 0), .56f, .56f, kInox, 24);
        wheel = m.add(std::move(q), 26);
    }
    {
        NyPart q;
        rod(q.of(K::Metal), Vec3(0, .08f, 0), Vec3(0, .75f, 0), .045f, .045f, kChrome, 9);
        rod(q.of(K::Bronze), Vec3(), Vec3(0, .08f, 0), .03f, .05f, kBrass, 9);
        cap = m.add(std::move(q), 22);
    }
    {
        NyPart q;
        for (int i = 0; i < 6; ++i) {
            const float a = 1.05f * (float)i;
            ball(q.of(K::Plaster), Vec3(.16f * std::cos(a), .05f * (float)(i % 3), .16f * std::sin(a)), Vec3(.17f, .13f, .17f),
                 Vec3(.62f, .61f, .58f), 4, 7);
        }
        steam = m.add(std::move(q), 26);
    }
    {
        NyPart q;
        rod(q.of(K::Plaster), Vec3(), Vec3(0, .10f, 0), .24f, .24f, kPaper, 18);
        for (int i = 0; i < 9; ++i) {
            const float a = TWO_PI * (float)i / 9;
            block(q.of(K::Plaster), Vec3(.242f * std::cos(a), .05f, .242f * std::sin(a)), Vec3(-std::sin(a), 0, std::cos(a)) * .045f, kUp * .036f,
                  Vec3(std::cos(a), 0, std::sin(a)) * .004f, i & 1 ? kAmber : kInk * 3);
        }
        reel = m.add(std::move(q), 20);
    }
    m.each([=, &m](VenueNow& n) {
        const float y = kFoot + kMash.high - .12f;
        n.at(paddle, kMash.u, y + .25f, kMash.v, .5f * n.t);
        n.at(froth, kMash.u, y, kMash.v, .22f * n.t);
        for (int i = 0; i < 5; ++i) {
            const float p = frac(n.t / 5 + .2f * (float)i);
            n.at(steam, kMash.u + .5f * std::sin(2.4f * (float)i) + .3f * p, y + .4f + 2.6f * p, kMash.v + .5f * std::cos(2.4f * (float)i),
                 (float)i + .4f * n.t, std::max(.02f, 1.7f * std::sin(PI * p) * (.4f + .6f * p)));
        }
        if (n.eye.z > 20) {
            const float gap = .28f, speed = .42f, run = speed * n.t;
            const int many = (int)((kLineU1 - kLineU0) / gap);
            for (int i = 0; i < many; ++i) {                        // empty as far as the wheel, full and labelled after
                const float u = kLineU0 + gap * ((float)i + frac(run / gap));
                if (std::fabs(u - kWheel.x) < .42f) continue;       // these are on the wheel
                n.at(u < kWheel.x ? bottle : full, u, kLineY, kLineV + .003f * std::sin(23 * n.t + 5 * (float)i));
            }
            n.at(wheel, kWheel.x, kWheel.y + .06f, kWheel.z, -run / .50f);
            const float beat = frac(run / gap);
            n.at(cap, 13.4f, kLineY + .30f + .16f * (1 - std::exp(-12 * beat)) * (beat < .9f ? 1.0f : (1 - beat) * 10), 31.2f);
            n.at(reel, 15.2f, kFoot + 1.12f, 30.5f, .9f * run);
        }
        for (float u : { 5.0f, 12.0f, 19.0f }) fanAt(m, n, u, kTap, 9.2f, 1.6f);
    });
}

} } // namespace pm::nyven
