// NyVenuePress.cpp - The Kings Courier: where a morning paper is made. Three printing
// units as high as a house, a band of paper running through them all, papers coming out
// on a chain over everybody's head; lorries' doors at the back, the newsroom in front.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHall = 10.4f, kNewsB = 11.0f, kHallA = 11.4f, kHallB = 35.4f, kDespA = 35.8f;
const Vec3 kPressG(.10f, .20f, .18f), kPressD(.06f, .11f, .10f), kInkK(.03f, .03f, .034f), kNewsp(.60f, .58f, .50f), kSignalY(.66f, .47f, .05f),
    kHaze(.34f, .37f, .38f), kInoxP(.50f, .53f, .56f);
// The press stands along u at v = kPressV; its units, and the folder at the right end.
const float kPressV = 18.0f, kUnitU[3] = { 7.0f, 13.0f, 19.0f }, kFoldU = 25.6f, kUnitHalf = 1.35f, kWebHalf = .80f;
struct Drum { float du, y, r; float way; };                       // in a unit: the web climbs between them
const Drum kDrums[6] = { { -.52f, 1.15f, .42f, 1 }, { .40f, 1.15f, .42f, -1 },  { -.52f, 2.35f, .42f, 1 },
                         { .40f, 2.35f, .42f, -1 }, { -.98f, 1.80f, .24f, -1 }, { .86f, 1.80f, .24f, 1 } };
// The way the paper goes, seen from the side (u, y).
std::vector<std::pair<float, float>> webWay() {
    std::vector<std::pair<float, float>> w{ { 3.4f, .95f }, { 4.6f, .55f } };
    for (float u : kUnitU) {
        w.push_back({ u - .06f, .55f });
        w.push_back({ u - .06f, 3.75f });
        if (u < 18) {
            w.push_back({ u + 2.7f, 3.75f });
            w.push_back({ u + 2.7f, .55f });
        }
    }
    w.push_back({ kFoldU - .5f, 4.75f }); w.push_back({ kFoldU + .02f, 4.45f }); w.push_back({ kFoldU + .02f, 2.4f });
    return w;
}
// The chain that carries the papers away: up from the folder, along the back, down to the tables.
const Vec3 kChain[7] = { { 26.2f, 1.5f, 19.8f }, { 26.2f, 4.6f, 21.4f }, { 26.2f, 4.9f, 27.6f }, { 24.4f, 4.9f, 30.2f },
                         { 12.4f, 4.9f, 30.2f }, { 10.4f, 4.4f, 30.2f }, { 8.6f, 1.45f, 30.2f } };
float chainLen() { float l = 0; for (int i = 0; i + 1 < 7; ++i) l += length(kChain[i + 1] - kChain[i]); return l; }
Vec3 chainAt(float d, Vec3& dir) {
    for (int i = 0; i + 1 < 7; ++i) {
        const Vec3 e = kChain[i + 1] - kChain[i];
        const float l = length(e);
        if (d <= l || i == 5) {
            dir = e * (1 / l);
            return kChain[i] + dir * std::min(d, l);
        }
        d -= l;
    }
    return kChain[6];
}

void bundle(VenueHouse& w, const Vec3& foot, const Vec3& r, const Vec3& n, int thick) {     // fifty papers and a string
    const Face f{ foot, r, n, 0 };
    const float h = .055f * (float)thick;
    Mesh& m = w.of3(foot, K::Plaster);
    crate(m, f, -.21f, .21f, 0, h, -.16f, .16f, kNewsp, kNoFoot);
    panel(m, f, -.21f, .21f, .3f * h, .36f * h, .162f, kNewsp * .75f);
    facing(m, kUp, f.at(-.17f, h + .002f, .02f), f.at(.17f, h + .002f, .02f), f.at(.17f, h + .002f, .08f), f.at(-.17f, h + .002f, .08f), kInkK * 2);
    facing(m, kUp, f.at(-.17f, h + .002f, -.12f), f.at(.02f, h + .002f, -.12f), f.at(.02f, h + .002f, 0), f.at(-.17f, h + .002f, 0), kHaze * .8f);
    crate(m, f, -.012f, .012f, 0, h + .006f, -.165f, .165f, kPaper * 1.1f, kNoFoot);
}
void console(VenueHouse& w, const Face& f) {                       // a slope of lamps and levers, a red knob under a cap
    NyPart& q = w.thing(f);
    crate(q.of(K::Metal), f, -1.5f, 1.5f, 0, .82f, -.35f, .35f, kPressG * 1.4f, kNoFoot);
    const Vec3 n = normalize(kUp - f.n * .35f), up = normalize(f.n + kUp * .35f), o = f.at(0, .84f, -.36f);
    block(q.of(K::Metal), o + up * .36f, f.r * 1.5f, n * .02f, up * .36f, kHaze);
    Dice g(9);
    for (int i = 0; i < 24; ++i) {
        const Vec3 c = o + f.r * (-1.36f + .118f * (float)i) + n * .02f;
        rod(q.glow, c + up * .58f, c + up * .58f + n * .012f, .022f, .018f, g.chance(.7f) ? kNeonGreen * .8f : kNeonGold, 7);
        block(q.of(K::Moulded), c + up * g.in(.12f, .34f) + n * .02f, f.r * .022f, n * .018f, up * .03f, i % 6 == 0 ? kRed : kInkK * 2.5f);
    }
    rod(q.of(K::Moulded), o + f.r * 1.3f + up * .15f + n * .02f, o + f.r * 1.3f + up * .15f + n * .07f, .06f, .055f, kRed * 1.2f, 12);
    solidOn(w.s, f, -1.5f, 1.5f, 0, 1.05f, -.36f, .36f, Surface::Metal);
}
void unit(VenueHouse& w, float u, int no) {
    const Face f = w.stand(u, kFoot, kPressV, kToFront);          // f.n to the walkway in front, f.r along the web
    NyPart& q = w.h.form(u, kPressV);
    Mesh& m = q.of(K::Metal);
    for (float e : { -1.0f, 1.0f }) {                              // two cheeks of cast iron with the bearings showing
        const Face s = e > 0 ? shifted(f, 0, kWebHalf + .12f) : turnedBack(shifted(f, 0, -kWebHalf - .12f));
        crate(m, s, -kUnitHalf, kUnitHalf, 0, 3.3f, 0, .34f, kPressG, kNoFoot);
        crate(m, s, -kUnitHalf - .08f, kUnitHalf + .08f, 0, .35f, -.02f, .44f, kPressD, kNoFoot);
        crate(m, s, -.85f, .85f, 3.3f, 3.62f, 0, .30f, kPressG * 1.1f, 0);
        for (const Drum& d : kDrums) {
            const Vec3 c = s.at(d.du * e, d.y, .34f);
            rod(m, c, c + s.n * .07f, d.r * .62f, d.r * .55f, kPressD * 1.6f, 14);
            rod(m, c + s.n * .07f, c + s.n * .13f, d.r * .25f, d.r * .22f, kChrome, 9);
            for (int k = 0; k < 6; ++k) {
                const float a = 1.047f * (float)k;
                ball(m, c + s.n * .075f + (s.r * std::cos(a) + kUp * std::sin(a)) * (d.r * .43f), Vec3(.02f, .02f, .02f), kSteel, 2, 5);
            }
        }
        bar(m, s, -1.1f, 1.1f, 2.98f, 3.22f, .34f, .365f, kSignalY, 0);
        char t[8]; std::snprintf(t, sizeof t, "UNIT %d", no);
        written(q.of(K::Plaster), s, 0, 3.02f, .15f, 1.8f, t, .37f, kInkK);
        for (float x : { -1.2f, 1.2f }) crate(m, s, x - .05f, x + .05f, .35f, 3.3f, .34f, .40f, kPressG * 1.3f, 0);
        if (e > 0) {                                               // a desk of buttons, a wheel to set the ink by
            crate(m, s, .72f, 1.08f, .95f, 1.45f, .40f, .55f, kHaze, 0);
            for (int k = 0; k < 9; ++k)
                rod(q.glow, s.at(.79f + .11f * (float)(k % 3), 1.06f + .13f * (float)(k / 3), .55f),
                    s.at(.79f + .11f * (float)(k % 3), 1.06f + .13f * (float)(k / 3), .565f), .024f, .02f,
                    k == 0  ? kNeonRed
                    : k % 2 ? kNeonGreen * .8f
                            : kNeonGold,
                    7);
        }
        solidOn(w.s, s, -kUnitHalf - .05f, kUnitHalf + .05f, 0, 3.3f, -.05f, .44f, Surface::Metal);
    }
    solidOn(w.s, f, -kUnitHalf, kUnitHalf, 0, 3.3f, -kWebHalf - .1f, kWebHalf + .1f, Surface::Metal);
    for (float x : { -1.0f, .88f })
        for (float y : { .9f, 2.5f })
            block(m, f.at(x, y, 0), f.r * .15f, kUp * .11f, f.n * kWebHalf, kPressD * 1.4f);    // ink ducts, a dark shine in them
    for (float x : { -1.0f, .88f })
        for (float y : { 1.012f, 2.612f })
            facing(q.of(K::Plaster), kUp, f.at(x - .12f, y, -kWebHalf + .05f), f.at(x + .12f, y, -kWebHalf + .05f),
                   f.at(x + .12f, y, kWebHalf - .05f), f.at(x - .12f, y, kWebHalf - .05f), kInkK);
}
void press(VenueHouse& w) {
    int no = 1;
    for (float u : kUnitU) unit(w, u, no++);
    const Face f = w.stand(15.0f, kFoot, kPressV, kToFront);
    // The gallery along the back of the press, steps up to it at its left end, rails.
    const float y = 2.2f, d0 = -3.0f, d1 = -1.75f;
    crate(w.h.form(15, 20).of(K::Metal), f, -10.2f, 8.6f, y - .07f, y, d0, d1, kSteelDark * 1.7f, 0);
    solidOn(w.s, f, -10.2f, 8.6f, y - .07f, y, d0, d1, Surface::Metal);
    for (float x = -10.0f; x <= 8.6f; x += 3.1f)
        for (float d : { d0 + .08f, d1 - .08f })
            crate(w.h.form(15 + x, 20).of(K::Metal), f, x - .05f, x + .05f, 0, y - .07f, d - .05f, d + .05f, kSteelDark * 1.4f, kNoFoot);
    for (int i = 0; i < 4; ++i)
        railing(w.h, f.at(-10.2f + 4.7f * (float)i, y, d0 + .05f), f.at(-5.5f + 4.7f * (float)i, y, d0 + .05f), 1.05f, nya::Rail::Cable);
    railing(w.h, f.at(8.6f, y, d0 + .05f), f.at(8.6f, y, d1), 1.05f, nya::Rail::Cable);
    steps(w, w.stand(15 - 10.2f - .28f * 13, kFoot, kPressV + 2.37f, kToRight), 1.2f, y, .28f, kSteelDark * 1.7f, kSteelDark, 3, nya::Rail::Cable);
    look(w, shifted(f, 0, 0, y), -2.0f, d0 + .55f, "Sixty thousand an hour, and one spelling mistake in each");
    for (float x : { -5.0f, 4.6f })
        w.person(shifted(f, 0, 0, y), x, d0 + .6f, Act::Work, x < 0 ? "leaning in with a spanner" : "listening to the bearings");
    // Paper: the reel in its cradle at the left, more reels in a row behind it.
    const Vec3 c = w.h.at(3.4f, kFoot + .95f, kPressV);
    for (float e : { -1.0f, 1.0f }) {
        const Face s = w.stand(3.4f, kFoot, kPressV + e * (kWebHalf + .22f), kToFront);
        crate(w.h.things.at(c).of(K::Metal), s, -.40f, .40f, 0, .4f, -.1f, .1f, kPressD, kNoFoot);
        beam(w.h.things.at(c).of(K::Metal), s.at(-.3f, .4f, 0), s.at(0, .95f, 0), .05f, kPressG * 1.4f);
        beam(w.h.things.at(c).of(K::Metal), s.at(.3f, .4f, 0), s.at(0, .95f, 0), .05f, kPressG * 1.4f);
    }
    rod(w.h.things.at(c).of(K::Chrome), c - w.s.plan.in * 1.05f, c + w.s.plan.in * 1.05f, .05f, .05f, kChrome, 9);
    w.s.solid(2.7f, 4.1f, kFoot, kFoot + 1.6f, kPressV - 1.0f, kPressV + 1.0f, Surface::Default);
    for (int i = 0; i < 6; ++i) for (int k = 0; k < (i < 4 ? 2 : 1); ++k) {
        const Vec3 o = w.h.at(1.45f + (i < 4 ? 0.0f : 1.4f), kFoot + .62f + 1.22f * (float)k, 24.4f + 1.32f * (float)(i % 4)), x = w.s.plan.r * .62f;
        rod(w.of3(o, K::Plaster), o - x, o + x, .61f, .61f, kNewsp * (i & 1 ? .93f : 1.0f), 20);
        for (float e : { -1.01f, 1.01f }) { rod(w.of3(o, K::Paper), o + x * (e * .99f), o + x * e, .10f, .10f, kCard * .6f, 10); }
        rod(w.of3(o, K::Paper), o - x * .3f, o + x * .3f, .62f, .62f, kCard, 20);
    }
    w.s.solid(.8f, 2.1f, kFoot, kFoot + 2.4f, 23.8f, 28.95f, Surface::Default);
    w.s.solid(2.1f, 3.5f, kFoot, kFoot + 1.2f, 23.8f, 26.3f, Surface::Default);
    w.person(5.0f, kFoot, 15.6f, kToLeft, Act::Work, "splicing one reel to the next");
    w.person(3.6f, kFoot, 22.8f, kToBack, Act::Work, "tipping a ton of paper with one foot");
    {   // the folder: a funnel of steel, cylinders under it, the first copies lying in a fan
        const Face g = w.stand(kFoldU, kFoot, kPressV, kToFront);
        Mesh& m = w.h.form(kFoldU, kPressV).of(K::Metal);
        for (float e : { -1.0f, 1.0f }) {
            const Face s = e > 0 ? shifted(g, 0, .92f) : turnedBack(shifted(g, 0, -.92f));
            crate(m, s, -.95f, .95f, 0, 2.1f, 0, .3f, kPressG, kNoFoot);
            rod(m, s.at(0, 1.25f, .3f), s.at(0, 1.25f, .4f), .46f, .42f, kPressD * 1.6f, 18);
            crate(m, s, -.12f, .12f, 2.1f, 4.9f, 0, .14f, kPressG * 1.2f, 0);
        }
        const Vec3 tip = g.at(0, 2.35f, 0), a = g.at(.02f, 4.4f, kWebHalf), b = g.at(.02f, 4.4f, -kWebHalf);
        for (float s : { 1.0f, -1.0f }) tri(m, g.r * s, a + g.r * (.02f * s), b + g.r * (.02f * s), tip, kChrome);
        rod(m, g.at(.02f, 4.45f, -.95f), g.at(.02f, 4.45f, .95f), .06f, .06f, kChrome, 10);
        crate(m, g, -.3f, .3f, 1.1f, 1.5f, .92f + .3f, 1.75f, kPressD * 1.5f, 0);
        crate(m, g, -.55f, .55f, 1.0f, 1.08f, 1.75f, 2.6f, kInoxP, 0);
        for (float x : { -.45f, .45f })
            for (float d : { 1.85f, 2.5f }) crate(m, g, x - .03f, x + .03f, 0, 1.0f, d - .03f, d + .03f, kSteelDark, kNoFoot);
        for (int i = 0; i < 9; ++i)
            facing(w.h.things.at(g.o).of(K::Plaster), kUp + g.n * .1f, g.at(-.18f, 1.095f + .012f * (float)i, 1.80f + .07f * (float)i),
                   g.at(.18f, 1.095f + .012f * (float)i, 1.80f + .07f * (float)i), g.at(.18f, 1.085f + .012f * (float)i, 2.06f + .07f * (float)i),
                   g.at(-.18f, 1.085f + .012f * (float)i, 2.06f + .07f * (float)i), i & 1 ? kNewsp : kNewsp * .9f);
        solidOn(w.s, g, -.98f, .98f, 0, 2.2f, -1.3f, 1.3f, Surface::Metal);
        solidOn(w.s, g, -.55f, .55f, 0, 1.1f, 1.3f, 2.6f, Surface::Metal);
        w.person(g, -1.1f, 2.3f, Act::Look, "holding a wet page up to the light");
        w.person(g, .5f, 3.2f, Act::Work, "changing the time on the front page");
        serve(w, g, 0, 3.2f, NyUse::Look, 0, "Tomorrow, still warm");
    }
    {   // the conductor's desk in front of it all, behind yellow lines
        const Face d = w.stand(15.8f, kFoot, 14.3f, kToBack);
        console(w, d);
        w.person(d, -.7f, -.75f, Act::Work, "bringing her up to speed");
        w.person(d, .9f, -.8f, Act::Look, "watching the colour of a red hat");
        for (int i = 0; i < 26; ++i) {
            const float x = 4.4f + .84f * (float)i;
            facing(w.h.form(x, 16).of(K::Plaster), kUp, w.h.at(x, kFoot + .006f, 16.02f), w.h.at(x + .5f, kFoot + .006f, 16.02f),
                   w.h.at(x + .5f, kFoot + .006f, 16.12f), w.h.at(x, kFoot + .006f, 16.12f), kSignalY);
        }
        look(w, w.stand(12.6f, kFoot, 15.2f, kToBack), 0, 0, "Stand behind the line. It takes hats");
    }
}
void hall(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2), a = w.wallOf(room, 0);
    press(w);
    // Brackets that hold the chain up, and the tables it ends at, with three tying bundles.
    for (const Vec3& p :
         { Vec3(26.2f, 5.0f, 23.4f), Vec3(26.2f, 5.0f, 27.0f), Vec3(21.4f, 5.0f, 30.2f), Vec3(17.0f, 5.0f, 30.2f), Vec3(12.8f, 5.0f, 30.2f) }) {
        beam(w.of3(w.h.at(p.x, 0, p.z), K::Metal), w.h.at(p.x, p.y, p.z), w.h.at(p.x, kHall - .9f, p.z), .025f, kSteelDark * 1.6f);
    }
    for (int i = 0; i + 1 < 7; ++i)
        for (float e : { -.19f, .19f }) {
            const Vec3 d = normalize(kChain[i + 1] - kChain[i]), s = normalizeSafe(cross(kUp, d), Vec3(1, 0, 0));
            const Vec3 p = kChain[i] + s * e + kUp * .05f, q = kChain[i + 1] + s * e + kUp * .05f;
            beam(w.of3(w.h.at(.5f * (p.x + q.x), 0, .5f * (p.z + q.z)), K::Brushed), w.h.at(p.x, p.y, p.z), w.h.at(q.x, q.y, q.z), .018f, kSteel);
        }
    const Face t = w.stand(6.4f, kFoot, 30.2f, kToFront);
    crate(w.thing(t).of(K::Metal), t, -2.0f, 2.0f, .92f, 1.0f, -.6f, .6f, kInoxP, 0);
    for (float x : { -1.8f, 0.0f, 1.8f })
        for (float d : { -.5f, .5f }) crate(w.thing(t).of(K::Metal), t, x - .04f, x + .04f, 0, .92f, d - .04f, d + .04f, kSteelDark, kNoFoot);
    solidOn(w.s, t, -2.0f, 2.0f, 0, 1.0f, -.6f, .6f, Surface::Metal);
    for (int i = 0; i < 7; ++i) bundle(w, t.at(-1.7f + .52f * (float)i, 1.0f, i & 1 ? -.25f : .2f), t.r, t.n, 3 + i % 4);
    for (float x : { -1.4f, .2f, 1.5f })
        w.person(t, x, .95f, Act::Work,
                 x < -1  ? "tying bundles without looking"
                 : x < 1 ? "counting in fifties"
                         : "throwing them to the trolley",
                 true);
    for (int i = 0; i < 3; ++i) {
        const Face c = w.stand(12.6f + 3.4f * (float)i, kFoot, 33.4f, kToFront);
        Mesh& m = w.thing(c).of(K::Metal);
        crate(m, c, -.6f, .6f, .16f, .22f, -.9f, .9f, kSignalY, 0);
        for (float x : { -.5f, .5f })
            for (float d : { -.7f, .7f }) rod(m, c.at(x - .04f, .08f, d), c.at(x + .04f, .08f, d), .08f, .08f, kRubber, 9);
        for (float x : { -.55f, .55f }) beam(m, c.at(x, .2f, -.88f), c.at(x, 1.1f, -.98f), .02f, kSignalY);
        beam(m, c.at(-.55f, 1.1f, -.98f), c.at(.55f, 1.1f, -.98f), .02f, kSignalY);
        for (int k = 0; k < 8 - 2 * i; ++k)
            bundle(w, c.at(-.3f + .58f * (float)(k & 1), .22f + .30f * (float)(k / 4), -.45f + .75f * (float)(k / 2 % 2)), c.r, c.n, 5);
        solidOn(w.s, c, -.6f, .6f, 0, .8f, -.95f, .9f, Surface::Metal);
    }
    w.person(16.0f, kFoot, 32.1f, kToBack, Act::Work, "shoving a trolley with his hip");
    {   // plates on their pegs: every page of tomorrow backwards in aluminium
        for (int i = 0; i < 14; ++i) {
            const float x = w.x(room, 0, 26.6f) + .62f * (float)i;
            if (x > w.x(room, 0, 14.6f) - .5f && x < w.x(room, 0, 12.0f) + .5f) continue;
            crate(w.of3(a.at(x, 0, 0), K::Chrome), a, x - .26f, x + .26f, 1.1f, 1.9f, .05f, .065f, kChrome, 0);
            for (int k = 0; k < 6; ++k)
                panel(w.of3(a.at(x, 0, 0), K::Plaster), a, x - .22f, x + .02f + .04f * (float)((k * 3 + i) % 5), 1.18f + .1f * (float)k,
                      1.22f + .1f * (float)k, .069f, kHaze * .5f);
        }
        const Face k = shifted(r, w.x(room, 1, 15.0f), .05f);
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = k.at(-1.2f + .8f * (float)i, 0, .4f);
            lathe(w.of3(o, K::Metal), o,
                  { { .29f, 0 }, { .305f, .03f }, { .29f, .06f }, { .29f, .44f }, { .305f, .47f }, { .29f, .5f }, { .29f, .87f }, { 0, .86f } },
                  i == 0   ? kInkK * 3
                  : i == 1 ? Vec3(.05f, .25f, .45f)
                  : i == 2 ? Vec3(.5f, .06f, .25f)
                           : kSignalY,
                  15);
        }
        solidOn(w.s, k, -1.5f, 1.5f, 0, .88f, .1f, .7f, Surface::Metal);
        named(w.h.form(26, 15).of(K::Plaster), r, w.x(room, 1, 15.0f), 1.5f, .3f, 3.0f, "INK NOT COFFEE", .09f, kSignalY);
    }
    for (float v : { 13.2f, 18.6f, 24.0f, 29.4f, 34.4f }) joist(w, .4f, v, 27.6f, v, kHall, 1.1f, kHaze * 1.2f);
    for (float v : { 15.0f, 21.4f, 27.4f, 32.6f }) for (float u : { 5.0f, 14.0f, 23.0f }) dish(w, u, kHall, v, 130, kPressG * 1.3f, 2.4f);
    named(w.h.form(2, 20).of(K::Plaster), l, w.x(room, 3, 19.6f), 6.4f, 1.3f, 13.0f, "THE KINGS COURIER", .03f, kPressG * 1.8f);
    named(w.h.form(14, 34).of(K::Plaster), b, w.x(room, 2, 14.0f), 6.2f, 1.0f, 20.0f, "FIRST WITH THE NEWS SECOND WITH THE FACTS", .03f,
          kPressG * 1.8f);
    clockOn(w, a, w.x(room, 0, 13.3f), 4.6f, .5f);
    duct(w, w.h.at(1.6f, 8.6f, 12.4f), w.h.at(1.6f, 8.6f, 34.6f), .4f, kHaze);
    duct(w, w.h.at(22.6f, 7.6f, 12.4f), w.h.at(22.6f, 7.6f, 34.6f), .34f, kHaze);
}
void newsroom(VenueHouse& w, int room, int edit) {
    const Face l = w.wallOf(room, 3), b = w.wallOf(room, 2), a = w.wallOf(room, 0);
    static const char* const doing[12] = { "typing with two fingers, very fast",
                                           "on the telephone, writing it down wrong",
                                           "looking for a word that means corrupt",
                                           "asleep on a dictionary",
                                           "checking a comma with a friend",
                                           "drawing the mayor as a pigeon",
                                           "waiting for a source to ring",
                                           "cutting forty lines to twelve",
                                           "eating noodles over the racing page",
                                           "writing somebody's obituary early",
                                           "translating a rumour",
                                           "making up the horoscope" };
    for (int i = 0; i < 12; ++i) {
        const Face d = w.stand(2.7f + 2.7f * (float)(i % 4) + (i % 4 > 1 ? 1.5f : 0.0f), kFoot, 3.1f + 2.6f * (float)(i / 4), kToFront);
        desk(w, d, 1.5f, i % 3 ? Desk::Steel : Desk::Clerk, true);
        deskChair(w, shifted(d, 0, -1.15f), i & 1 ? kPressG * 2 : Vec3(.42f, .17f, .07f));
        w.person(shifted(d, 0, -1.15f), 0, 0, Act::Sit, doing[i]);
        if (i % 3 == 1) crate(w.thing(d).of(K::Wood), d, -.70f, -.44f, .785f, .84f, -.2f, .15f, kCard, 0);
    }
    for (int i = 0; i < 4; ++i) {
        const float u = 3.0f + 3.4f * (float)i;
        for (float v : { 3.2f, 7.8f }) tubes(w, u, 4.6f, v, 2.2f, true, v < 5 || i % 2 ? 80.0f : 0.0f);
    }
    cabinets(w, shifted(l, 0, .05f), w.x(room, 3, 6.8f), 7, kSage);
    {   // the wall of front pages, and the clocks of four cities that matter
        for (int i = 0; i < 6; ++i) {
            const float x = w.x(room, 2, 1.4f + 1.35f * (float)i);
            NyPart& q = w.h.things.at(b.at(x, 0, 0));
            crate(q.of(K::Varnished), b, x - .42f, x + .42f, 1.4f, 2.6f, .02f, .05f, kWalnut, 0);
            panel(q.of(K::Plaster), b, x - .38f, x + .38f, 1.44f, 2.56f, .055f, kNewsp * 1.1f);
            panel(q.of(K::Plaster), b, x - .34f, x + .34f, 2.38f, 2.50f, .059f, kInkK * 2);
            panel(q.of(K::Plaster), b, x - .34f, x + (i & 1 ? .05f : .34f), 1.86f, 2.30f, .059f, i % 3 ? kHaze * .8f : Vec3(.40f, .12f, .08f));
            for (int k = 0; k < 7; ++k)
                for (int c = 0; c < 3; ++c)
                    panel(q.of(K::Plaster), b, x - .34f + .24f * (float)c, x - .14f + .24f * (float)c - .03f * (float)((k + c + i) % 3),
                          1.48f + .05f * (float)k, 1.50f + .05f * (float)k, .059f, kHaze * .5f);
        }
        static const char* const town[4] = { "HERE", "LONDON", "LAGOS", "TOKYO" };
        for (int i = 0; i < 4; ++i) {
            const float x = w.x(room, 2, 2.0f + 1.8f * (float)i);
            clockOn(w, b, x, 3.55f, .25f);
            written(w.h.things.at(b.at(x, 0, 0)).of(K::Plaster), b, x, 3.05f, .13f, 1.2f, town[i], .03f, kPressG * 1.6f);
        }
        look(w, b, w.x(room, 2, 4.8f), .95f, "The day the bridge opened. The day it was opened again");
    }
    const Face d = w.stand(15.2f, kFoot, 8.7f, kToLeft);          // the night desk, everybody's paper on it
    buffet(w, d, -1.0f, 1.0f, 1.0f, .7f, K::Varnished, kWalnut * 1.6f, kPressG * 1.4f, 3);
    papers(w.thing(d).of(K::Plaster), d, -.2f, 1.0f, -.35f, 9, 1130);
    w.person(d, 0, -1.05f, Act::Work, "the night editor, saying no");
    w.person(d, -.5f, .8f, Act::Stand, "being told no", true);
    serve(w, d, .4f, .8f, NyUse::Work, kPhoto, "A picture for page one, before midnight");
    (void)a;
    {   // behind glass: the editor, a carpet, a bottle in a drawer
        const Face r = w.wallOf(edit, 1), e = w.wallOf(edit, 2);
        rug(w, 19.4f, 26.4f, 3.0f, 8.6f, kFoot, kPressG * 1.4f, kNewsp);
        const Face k = w.stand(24.0f, kFoot, 6.0f, kToLeft);
        desk(w, k, 2.2f, Desk::Boss, true);
        deskChair(w, shifted(k, 0, -1.3f), kLeather);
        w.person(shifted(k, 0, -1.3f), 0, 0, Act::Sit, "reading the rival paper with a red pencil");
        for (float x : { -.6f, .6f }) {
            const Face c = turnedBack(shifted(k, x, 1.15f));
            chair(w.thing(c), c, Seat::Club, kLeather * 1.4f);
            if (x < 0) w.person(c, 0, .05f, Act::Sit, "a lawyer, breathing out slowly");
        }
        nya::books(w.h, shifted(r, 0, .05f), w.x(edit, 1, 9.6f), w.x(edit, 1, 5.0f), 0, 6, .40f, .08f, kWalnut);
        solidOn(w.s, r, w.x(edit, 1, 9.6f), w.x(edit, 1, 5.0f), 0, 2.4f, 0, .42f);
        painting(w.h, e, w.x(edit, 2, 22.8f), 1.7f, 1.8f, 1.2f, Picture::Portrait, kBrass);
        pendant(w.h, w.h.at(22.8f, 4.6f, 5.8f), 1.0f, .5f, nya::Light::Rings, 130);
    }
}
void dispatch(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2);
    for (int i = 0; i < 2; ++i) {                                  // two vans backed up to the dock, their doors open
        const Vec3 o = w.h.at(5.6f + 7.4f * (float)i, kFoot, 39.0f);
        parkedCar(w, o, w.s.plan.in * -1.0f, 2, i ? kPressG * 2.2f : kSignalY, true);
        for (int k = 0; k < 6; ++k)
            bundle(w, w.h.at(3.6f + 7.4f * (float)i + .5f * (float)(k % 2), kFoot + .30f * (float)(k / 4), 37.0f + .5f * (float)(k / 2 % 2)),
                   w.s.plan.r, w.s.plan.in, 5);
        w.person(7.2f + 7.4f * (float)i, kFoot, 37.2f, kToLeft, Act::Work, i ? "loading for the ferry" : "loading for the bridges");
    }
    const Face d = w.stand(21.0f, kFoot, 39.4f, kToLeft);
    buffet(w, d, -1.6f, 1.6f, 1.0f, .7f, K::Wood, kCard, kHaze, 4);
    w.person(d, 0, -1.0f, Act::Work, "with a list of every kiosk in Kings");
    serve(w, d, .5f, .8f, NyUse::Work, kParcels, "Twenty bundles, before the city wakes");
    for (int i = 0; i < 12; ++i)
        bundle(w, w.h.at(24.2f + .55f * (float)(i % 4), kFoot + .30f * (float)(i / 8), 41.8f + .5f * (float)(i / 4 % 2)), w.s.plan.r, w.s.plan.in, 5);
    w.s.solid(23.9f, 26.1f, kFoot, kFoot + .6f, 41.5f, 42.6f, Surface::Default);
    board(w, b, w.x(room, 2, 20.4f), 1.3f, 2.4f, 1.3f, true);
    for (float u : { 5.0f, 13.0f, 21.0f }) dish(w, u, 4.4f, 39.6f, 100, kPressG * 1.3f, .7f);
    named(w.h.form(12, 43).of(K::Plaster), b, w.x(room, 2, 9.2f), 3.2f, .6f, 10.0f, "GONE BY FIVE", .03f, kPressG * 1.8f);
}
}

void pressHall(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::PressHall, out, plan, 761, 27, 46);
    const float W = plan.w, D = plan.deep, R = 27.6f;              // the hall takes 28 of the 36 metres; the rest is the yard's wall and stores
    const int house = w.volume({ 0, W, 0, 11.6f, .4f, D }, K::Brick, kBrickDark * 1.15f, .9f);
    w.base(house, K::Stone, kPressG * 1.4f, 1.2f);
    Finish news = finish(kInstitute * 1.05f, 1.1f, kPressG * 1.9f, Ground::Checks, kNewsp, kPressG * 2.2f);
    news.dress.dadoSkin = K::Plaster; news.dress.crown = .08f; news.grain = .6f;
    Finish iron = finish(kWhitewash * .95f, 2.4f, kPressG * 1.9f, Ground::Plain, kConcrete * .75f, kConcrete * .75f);
    iron.dress.skin = K::Brick; iron.dress.dadoSkin = K::Plaster; iron.dress.crown = 0; iron.dress.trim = kPressG; iron.ceiling = kPressD * 2;
    Finish yard = finish(kConcrete * 1.2f, 0, kSlate, Ground::Plain, kConcrete * .8f, kConcrete);
    yard.dress.crown = 0;
    const int desks = w.space({ .4f, 17.2f, kFoot, 4.6f, .8f, kNewsB }, news, "The Kings Courier newsroom", .26f, .55f);
    const int edit = w.space({ 17.6f, R, kFoot, 4.6f, .8f, kNewsB }, news, "The Kings Courier, the editor", .2f, .75f);
    const int press_ = w.space({ .4f, R, kFoot, kHall, kHallA, kHallB }, iron, "The Kings Courier presses", .22f, .1f);
    const int disp = w.space({ .4f, R, kFoot, 4.4f, kDespA, D - .4f }, yard, "The Kings Courier dispatch", .2f, .4f);
    w.entrance(house, desks, 0, 7.8f, 10.0f, 2.6f, kPressG * 1.8f);
    w.glass(desks, 0, 1.0f, 6.9f, .95f, 3.9f, 6, 3, kPressG * 1.8f);
    w.glass(desks, 0, 10.9f, 16.6f, .95f, 3.9f, 6, 3, kPressG * 1.8f);
    w.glass(edit, 0, 18.8f, 26.4f, .95f, 3.9f, 7, 3, kPressG * 1.8f);
    w.glass(desks, 1, 2.0f, 6.4f, 1.0f, 3.0f, 4, 1, kPressG * 1.8f);
    w.door(desks, 1, 9.2f, 10.4f, 2.2f, kPressG * 1.8f);
    w.door(desks, 2, 12.0f, 14.6f, 2.8f, kPressG * 1.8f);
    w.door(press_, 2, 9.6f, 13.2f, 3.4f, kSignalY, .14f);
    w.windows(house, 0, .8f, 27.4f, 7, 2.6f, 6.0f, 10.2f, 5, 5, kPressG * 1.4f, kLimeDark);
    w.raise();

    // ---- the front: the name in light, a news band, a globe that has seen better maps
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(14, 0, 0));
    course(w, o, 0, W, 4.9f, .35f, .3f, kLimeDark);
    course(w, o, 0, W, 10.7f, .6f, .5f, kLimeDark);
    crate(s.of(K::Metal), o, 1.0f, 27.0f, 5.28f, 5.88f, 0, .16f, kInkK * 2, 0);
    for (float x : { .35f, 7.35f, 10.45f, 17.4f, 27.6f, 31.6f, 35.65f }) pilasterOn(w, o, x, .30f, .1f, 10.7f, .18f, kBrickDark * .9f);
    named(s.of(K::Metal), o, 31.6f, 8.2f, .9f, 6.6f, "THE KINGS", .22f, kSignalY * 1.2f);
    named(s.of(K::Metal), o, 31.6f, 6.9f, .9f, 6.6f, "COURIER", .22f, kSignalY * 1.2f);
    for (int k = 0; k < 2; ++k) {
        const float x = 29.0f + 5.2f * (float)k;
        crate(s.of(K::Metal), o, x - 1.0f, x + 1.0f, .1f, 3.4f, 0, .06f, kPressG * 1.7f, kNoFoot);
        for (int i = 0; i < 8; ++i)
            bar(s.of(K::Metal), o, x - .94f, x + .94f, .2f + .4f * (float)i, .52f + .4f * (float)i, .06f, .09f, kPressG * 2.1f, 0);
    }
    {
        const Vec3 c = o.at(8.9f, 13.6f, -1.2f);
        rod(s.of(K::Ironwork), c - kUp * 1.9f, c - kUp * 1.0f, .12f, .10f, kIron, 9);
        ball(s.of(K::Metal), c, Vec3(1.1f, 1.1f, 1.1f), kPressG * 2, 10, 18);
        for (int k = 0; k < 3; ++k) {
            const float a = 1.047f * (float)k;
            for (int i = 0; i < 20; ++i) {
                auto at = [&](float t) { return c + (o.r * std::cos(a) + o.n * std::sin(a)) * (1.13f * std::cos(t)) + kUp * (1.13f * std::sin(t)); };
                rod(s.of(K::Metal), at(TWO_PI * (float)i / 20), at(TWO_PI * (float)(i + 1) / 20), .03f, .03f, kSignalY, 5);
            }
        }
        for (int i = 0; i < 24; ++i) {
            auto at = [&](float t) { return c + (o.r * std::cos(t) + o.n * std::sin(t)) * 1.16f; };
            rod(s.glow, at(TWO_PI * (float)i / 24), at(TWO_PI * (float)(i + 1) / 24), .045f, .045f, kNeonGold, 6);
        }
    }
    w.s.lamp(o.at(8.9f, 3.4f, 1.0f), 90, 10);
    w.person(o, 4.0f, 1.1f, Act::Look, "watching them write it", true);
    w.person(o, 11.6f, 1.2f, Act::Stand, "a boy with a bag, waiting for the first edition");

    newsroom(w, desks, edit);
    hall(w, press_);
    dispatch(w, disp);
    w.label("The Kings Courier", 14, 18);
}

void pressHallMoves(VenueMoves& m) {
    int big[2], small, web, mark, paper, reel, siren;
    for (int k = 0; k < 2; ++k) {
        NyPart q;                                                  // a cylinder across the press: axis z. One has the page on it
        for (int i = 0; i < 20; ++i) {
            const float a = TWO_PI * (float)i / 20, b = TWO_PI * (float)(i + 1) / 20;
            const Vec3 d(std::cos(a), std::sin(a), 0), e(std::cos(b), std::sin(b), 0), z(0, 0, kWebHalf);
            facing(q.of(K::Metal), d + e, d * .42f - z, e * .42f - z, e * .42f + z, d * .42f + z,
                   k ? (i % 10 == 0 ? kSteelDark : kHaze * 1.3f) : (i % 10 == 0 ? kInkK : kChrome));
            if (!k && i % 10 > 1)
                for (int c = 0; c < 5; ++c)
                    if ((i * 3 + c * 5) % 4) {
                        const float z0 = -.72f + .3f * (float)c;
                        facing(q.of(K::Plaster), d + e, d * .4225f + Vec3(0, 0, z0), e * .4225f + Vec3(0, 0, z0), e * .4225f + Vec3(0, 0, z0 + .24f),
                               d * .4225f + Vec3(0, 0, z0 + .24f), (i + c) % 5 ? kInkK * 2 : Vec3(.05f, .25f, .45f));
                    }
        }
        big[k] = m.add(std::move(q), 40);
    }
    {
        NyPart q;
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14, b = TWO_PI * (float)(i + 1) / 14;
            const Vec3 d(std::cos(a), std::sin(a), 0), e(std::cos(b), std::sin(b), 0), z(0, 0, kWebHalf);
            facing(q.of(K::Brushed), d + e, d * .24f - z, e * .24f - z, e * .24f + z, d * .24f + z, i % 7 == 0 ? kSteel : kInkK * 2);
        }
        small = m.add(std::move(q), 36);
    }
    const std::vector<std::pair<float, float>> way = webWay();
    {
        NyPart q;                                                  // the web: one band of paper, still to the eye; the marks printed on it run
        for (size_t i = 0; i + 1 < way.size(); ++i) {
            const Vec3 a(way[i].first, kFoot + way[i].second, 0), b(way[i + 1].first, kFoot + way[i + 1].second, 0), z(0, 0, kWebHalf - .04f),
                n = normalize(cross(b - a, z));
            for (float s : { 1.0f, -1.0f })
                facing(q.of(K::Plaster), n * s, a - z + n * (.003f * s), b - z + n * (.003f * s), b + z + n * (.003f * s), a + z + n * (.003f * s),
                       kNewsp * 1.12f);
            rod(q.of(K::Chrome), b - z * 1.08f - n * .05f, b + z * 1.08f - n * .05f, .045f, .045f, kChrome, 9);
        }
        web = m.add(std::move(q), 48);
    }
    {
        NyPart q;
        for (float s : { 1.0f, -1.0f })
            for (int c = 0; c < 4; ++c) {
                const float z = -.66f + .35f * (float)c;
                facing(q.of(K::Plaster), Vec3(0, s, 0), Vec3(-.20f, .006f * s, z), Vec3(.20f - .08f * (float)(c & 1), .006f * s, z),
                       Vec3(.20f - .08f * (float)(c & 1), .006f * s, z + .27f), Vec3(-.20f, .006f * s, z + .27f),
                       c == 1 ? Vec3(.38f, .12f, .10f) : kHaze * .75f);
            }
        mark = m.add(std::move(q), 34);
    }
    {
        NyPart q;                                                  // a folded paper in a clip, hanging: nose along +z
        for (float s : { 1.0f, -1.0f }) {
            facing(q.of(K::Plaster), Vec3(0, 0, s), Vec3(-.16f, -.42f, .012f * s), Vec3(.16f, -.42f, .012f * s), Vec3(.16f, 0, .004f * s),
                   Vec3(-.16f, 0, .004f * s), kNewsp * 1.1f);
            facing(q.of(K::Plaster), Vec3(0, 0, s), Vec3(-.14f, -.12f, .014f * s), Vec3(.14f, -.12f, .014f * s), Vec3(.14f, -.05f, .012f * s),
                   Vec3(-.14f, -.05f, .012f * s), kInkK * 2);
            facing(q.of(K::Plaster), Vec3(0, 0, s), Vec3(-.14f, -.36f, .018f * s), Vec3(.03f, -.36f, .018f * s), Vec3(.03f, -.16f, .015f * s),
                   Vec3(-.14f, -.16f, .015f * s), kHaze);
        }
        beam(q.of(K::Metal), Vec3(0, -.02f, 0), Vec3(0, .06f, 0), .018f, kSteelDark);
        paper = m.add(std::move(q), 42);
    }
    {
        NyPart q;
        const int n = 24;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
            const Vec3 d(std::cos(a), std::sin(a), 0), e(std::cos(b), std::sin(b), 0), z(0, 0, .76f);
            facing(q.of(K::Plaster), d + e, d - z, e - z, e + z, d + z, i % 6 ? kNewsp * 1.1f : kNewsp);
            for (float s : { -1.0f, 1.0f }) tri(q.of(K::Plaster), z * s, z * s, d + z * s, e + z * s, i % 6 ? kNewsp : kNewsp * .8f);
        }
        reel = m.add(std::move(q), 34);
    }
    {
        NyPart q;
        lathe(q.of(K::Metal), Vec3(), { { .10f, 0 }, { .10f, .04f } }, kSteelDark, 10);
        ball(q.glow, Vec3(0, .10f, 0), Vec3(.08f, .09f, .08f), kNeonGold, 5, 9);
        siren = m.add(std::move(q), 45, true);
    }
    std::vector<float> run{ 0 };
    for (size_t i = 0; i + 1 < way.size(); ++i)
        run.push_back(run.back() + std::hypot(way[i + 1].first - way[i].first, way[i + 1].second - way[i].second));
    const float whole_ = run.back(), chain = chainLen();
    m.each([=](VenueNow& n) {
        if (n.eye.z < 8 && n.eye.x > 17.6f) return;                 // the editor has no window on it
        // She runs, slows for a splice every two minutes, and runs again: the length of paper gone by.
        const float p = std::fmod(n.t, 120.0f), speed = 3.2f, slow = .55f;
        const float d = p < 95 ? speed * p : speed * 95 + (speed * slow) * (p - 95) , gone = whole(n.t / 120) * (speed * 95 + speed * slow * 25) + d;
        n.at(web, 0, 0, kPressV);
        for (float u : kUnitU)
            for (int i = 0; i < 6; ++i) {
                const Drum& k = kDrums[i];
                n.spun(i < 4 ? big[i & 1] : small, u + k.du, kFoot + k.y, kPressV, 2, -k.way * std::fmod(gone / k.r, TWO_PI));
            }
        const float left = 1 - .62f * frac(gone / 390);
        n.spun(reel, 3.4f, kFoot + .95f, kPressV, 2, -std::fmod(gone / (.62f * left), TWO_PI), 0, 1);
        const float gap = .95f;
        size_t part = 0;
        for (float at = std::fmod(gone, gap); at < whole_; at += gap) {        // what is printed goes along with the band, only after the first unit
            while (part + 2 < run.size() && run[part + 1] < at) ++part;
            if (at < run[3]) continue;
            const float t = (at - run[part]) / (run[part + 1] - run[part]), l = run[part + 1] - run[part];
            if ((at - run[part]) < .22f || (run[part + 1] - at) < .22f) continue;
            const Vec3 a(way[part].first, kFoot + way[part].second, 0), b(way[part + 1].first, kFoot + way[part + 1].second, 0),
                x = (b - a) * (1 / l), o = lerp(a, b, t);
            n.frame(mark, x, cross(Vec3(0, 0, 1), x), Vec3(0, 0, 1), Vec3(o.x, o.y, kPressV));
        }
        if (n.eye.z > 12) {
            const float step = .42f, go = gone * .30f;
            for (float at = std::fmod(go, step); at < chain; at += step) {
                Vec3 dir;
                const Vec3 o = chainAt(at, dir);
                n.at(paper, o.x, o.y, o.z, std::atan2(dir.x, dir.z) + .05f * std::sin(5 * at + 3 * n.t));
            }
        }
        if (p > 95 && frac(2 * n.t) < .5f) for (float u : kUnitU) n.at(siren, u, kFoot + 3.62f, kPressV - .95f);        // slowing: the lamps blink
    });
}

} } // namespace pm::nyven
