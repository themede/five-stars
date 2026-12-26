// NyVenueGym.cpp - Cornerman: a boxing gym in what was a coal store. One ring, bags on
// chains that somebody has always just left, a round clock that rules the whole room.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHall = 7.2f, kHallV0 = 5.4f, kHallV1 = 25.4f, kRingU = 7.6f, kRingV = 13.2f, kRing = 3.05f, kDeckY = .90f;
const Vec3 kCanvas(.50f, .53f, .56f), kOxblood(.34f, .045f, .04f), kMustard(.62f, .42f, .07f), kNavyBlue(.05f, .10f, .28f);
struct Bag { float u, v, r, len; int col; float beat; };
const Bag kBags[7] = { { 1.75f, 7.6f, .19f, 1.15f, 0, 2.1f }, { 1.75f, 9.9f, .19f, 1.35f, 1, 2.9f },  { 1.75f, 12.2f, .24f, 1.0f, 0, 3.7f },
                       { 1.75f, 14.5f, .17f, 1.6f, 2, 1.7f }, { 1.75f, 16.8f, .19f, 1.15f, 1, 2.4f }, { 1.75f, 19.1f, .19f, 1.35f, 0, 3.1f },
                       { 12.0f, 21.6f, .30f, .9f, 2, 4.3f } };
const float kBeamY = 4.3f;
const float kSpeedU[2] = { 10.3f, 12.0f };

void glove(Mesh& m, const Vec3& wrist, const Vec3& to, const Vec3& side, float s, const Vec3& col) {
    const Vec3 d = normalize(to), up = cross(d, side);
    rod(m, wrist, wrist + d * (.09f * s), .042f * s, .05f * s, kPaper, 8);
    blob(m, wrist + d * (.17f * s), side * (.068f * s), up * (.062f * s), d * (.10f * s), col, 5, 9);
    blob(m, wrist + d * (.13f * s) + side * (.062f * s), side * (.030f * s), up * (.030f * s), d * (.055f * s), col * 1.15f, 4, 6);
}
void ring(VenueHouse& w) {
    const Face f = w.stand(kRingU, kFoot, kRingV, kToFront);
    NyPart& q = w.h.form(kRingU, kRingV);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    const float h = kRing;
    crate(c, f, -h, h, kDeckY - .09f, kDeckY, -h, h, kCanvas, 0);
    crate(c, f, -h + .03f, h - .03f, 0, kDeckY - .09f, -h + .03f, h - .03f, kOxblood, kNoTop | kNoFoot);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i;
        const Face s{ f.at(0, 0, 0), f.r * std::cos(a) + f.n * std::sin(a), f.n * std::cos(a) - f.r * std::sin(a), 0 };
        written(c, s, 0, .28f, .34f, 4.6f, i & 1 ? "PROTECT YOURSELF" : "CORNERMAN GYM", h - .02f, kPaper);
        const Vec3 p = s.at(h - .25f, 0, h - .25f);
        rod(m, p, p + kUp * 2.32f, .05f, .05f, kSteelDark, 10);
        ball(m, p + kUp * 2.34f, Vec3(.07f, .05f, .07f), kBrass, 4, 9);
        const Vec3 pad = i == 0   ? kRed
                         : i == 2 ? kNavyBlue * 2
                                  : kPaper,
                   in = normalize(f.at(0, 0, 0) - p);    // red corner, blue corner, two that belong to nobody
        block(c, p + in * .13f + kUp * 1.62f, cross(kUp, in) * .11f, kUp * .58f, in * .06f, pad);
        const float rail = h - .36f;
        for (int r = 0; r < 4; ++r) {
            const float y = kDeckY + .32f + .32f * (float)r;
            const bool way = i == 0;                               // the ropes are held open where the steps come up
            if (!way)
                rod(c, s.at(-rail, y, h - .30f), s.at(rail, y, h - .30f), .019f, .019f,
                    r == 0   ? kRed
                    : r == 1 ? kPaper
                    : r == 2 ? kPaper
                             : kNavyBlue * 2,
                    7);
            else
                for (float e : { -1.0f, 1.0f })
                    rod(c, s.at(e * rail, y, h - .30f), s.at(e * .75f, y + (r > 1 ? .10f : -.09f), h - .30f), .019f, .019f,
                        r == 0   ? kRed
                        : r == 3 ? kNavyBlue * 2
                                 : kPaper,
                        7);
        }
        for (float x : { -1.5f, 1.5f }) crate(c, s, x - .02f, x + .02f, kDeckY + .30f, kDeckY + 1.30f, h - .315f, h - .285f, kPaper * .9f, 0);
        if (i == 0)
            for (float e : { -1.0f, 1.0f })
                solidOn(w.s, s, e < 0 ? -h : .75f, e < 0 ? -.75f : h, kDeckY, kDeckY + 1.3f, h - .34f, h - .26f, Surface::Default);
        else solidOn(w.s, s, -h, h, kDeckY, kDeckY + 1.3f, h - .34f, h - .26f, Surface::Default);
    }
    solidOn(w.s, f, -h, h, 0, kDeckY, -h, h, Surface::Wood);
    // Up from the front: five steps of planks. f looks to the front, the ring is behind it.
    steps(w, w.stand(kRingU, kFoot, kRingV - h - 1.40f, kToBack), 1.2f, kDeckY, .28f, kOak * 1.5f, kOak, 0);
    for (int i = 0; i < 2; ++i) {                                  // a stool, a bucket and a bottle in the corners in use
        const Vec3 p = f.at(i ? -h + .75f : h - .75f, kDeckY, i ? -h + .75f : h - .75f);
        chair(w.h.things.at(p), { p, f.r, f.n, 0 }, Seat::Stool, i ? kNavyBlue * 2 : kRed);
        const Vec3 b = p + f.r * (i ? .40f : -.40f);
        lathe(w.of3(b, K::Chrome), b, { { .10f, 0 }, { .13f, .24f }, { .12f, .24f }, { .10f, .05f }, { 0, .05f } }, kChrome, 12);
        bottleAt(w.of3(b, K::Metal), b + f.r * (i ? .2f : -.2f), .24f, Vec3(.40f, .52f, .60f));
    }
    const Face up = shifted(f, 0, 0, kDeckY);
    w.person(up, -.45f, .25f, Act::Work, "sparring, the taller of the two", true);
    w.person(up, .35f, -.65f, Act::Work, "sparring with his guard down");
    w.person(up, 1.55f, -1.45f, Act::Look, "refereeing from the neutral corner");
    look(w, w.stand(kRingU, kFoot + kDeckY, kRingV, kToBack), 1.0f, .9f, "Shadow-box under the lamps");
    for (int i = 0; i < 4; ++i) {                                  // the light over a ring: a square of deep shades
        const float u = kRingU + (i & 1 ? 1.2f : -1.2f), v = kRingV + (i & 2 ? 1.2f : -1.2f);
        const Vec3 p = w.h.at(u, 4.7f, v);
        lathe(m, p, { { .42f, 0 }, { .40f, .02f }, { .16f, .30f }, { .10f, .42f } }, kSteelDark * .8f, 14);
        rod(q.glow, p + kUp * .035f, p + kUp * .045f, .35f, .35f, kDay, 14);
        beam(m, p + kUp * .42f, w.h.at(u, kHall, v), .012f, kIron);
        w.h.lamp(p - kUp * .3f, 85, 9, kDay);
    }
}
void hall(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2), f0 = w.wallOf(room, 0);
    // The beam the bags hang from, carried on brackets; the bags themselves move.
    beamAlong(w, 1.75f, 6.2f, 1.75f, 20.4f, kBeamY + .22f, .16f, .22f, K::Metal, kOxblood * 1.4f);
    for (float v : { 6.4f, 11.0f, 15.6f, 20.2f }) {
        beamAlong(w, .4f, v, 1.75f, v, kBeamY + .20f, .10f, .16f, K::Metal, kOxblood * 1.4f);
        beam(w.of3(w.h.at(1, 0, v), K::Metal), w.h.at(.42f, kBeamY - .9f, v), w.h.at(1.6f, kBeamY + .05f, v), .035f, kOxblood * 1.4f);
    }
    for (const Bag& g : kBags) {
        w.s.solid(g.u - g.r, g.u + g.r, kFoot + .55f, kFoot + .75f + g.len, g.v - g.r, g.v + g.r, Surface::Default);
        if (g.u < 5)
            w.person(g.u + .85f, kFoot, g.v, kToLeft, Act::Work,
                     g.v < 9    ? "working the heavy bag"
                     : g.v < 13 ? "hooks to the body"
                                : "counting his jabs aloud");
    }
    beamAlong(w, 11.0f, 21.6f, 13.4f, 21.6f, kBeamY + .22f, .12f, .20f, K::Metal, kOxblood * 1.4f);
    // Mirrors for whoever fights himself, a barre of tape on the floor before them.
    for (int i = 0; i < 4; ++i)
        mirrorOn(w, r, w.x(room, 1, 12.0f + 1.9f * (float)i) - .9f, w.x(room, 1, 12.0f + 1.9f * (float)i) + .9f, .35f, 2.5f, kSteelDark);
    for (int i = 0; i < 3; ++i)
        w.person(r, w.x(room, 1, 12.4f + 2.4f * (float)i), 1.3f, Act::Dance, i == 1 ? "slipping punches nobody throws" : "shadow-boxing", true);
    look(w, r, w.x(room, 1, 13.6f), 1.2f, "He never blinks first");
    {   // speed balls under their round boards
        for (float u : kSpeedU) {
            const Vec3 c = w.h.at(u, 2.35f, kHallV0 + .62f);
            NyPart& q = w.h.things.at(c);
            rod(q.of(K::Wood), c, c + kUp * .05f, .34f, .34f, kOak * 1.7f, 20);
            for (float e : { -.22f, .22f }) {
                beam(q.of(K::Metal), c + w.s.plan.r * e + kUp * .02f, w.h.at(u + e, 2.35f, kHallV0 + .02f), .022f, kSteelDark);
                beam(q.of(K::Metal), c + w.s.plan.r * e + kUp * .06f, w.h.at(u + e, 2.95f, kHallV0 + .02f), .018f, kSteelDark);
            }
            w.person(u, kFoot, kHallV0 + 1.15f, kToFront, Act::Work, "on the speed ball");
        }
    }
    {   // iron: a rack of dumb-bells, a bench, discs on pegs, medicine balls
        const Face d = shifted(b, w.x(room, 2, 6.2f), .1f);
        NyPart& q = w.thing(d);
        for (int k = 0; k < 2; ++k) {
            crate(q.of(K::Metal), d, -1.7f, 1.7f, .35f + .45f * (float)k, .40f + .45f * (float)k, .05f + .1f * (1 - (float)k),
                  .50f + .1f * (1 - (float)k), kSteelDark, 0);
            for (int i = 0; i < 8; ++i) {
                const float s = .045f + .0055f * (float)(k ? 7 - i : 8);
                const Vec3 c = d.at(-1.5f + .43f * (float)i, .40f + .45f * (float)k + s, .28f + .1f * (1 - (float)k));
                rod(q.of(K::Chrome), c - d.n * .12f, c + d.n * .12f, .014f, .014f, kChrome, 6);
                for (float e : { -1.0f, 1.0f }) rod(q.of(K::Ironwork), c + d.n * (.06f * e), c + d.n * (.14f * e), s, s, kIron * 1.3f, 8);
            }
        }
        for (float x : { -1.6f, 1.6f }) crate(q.of(K::Metal), d, x - .03f, x + .03f, 0, .85f, 0, .55f, kSteelDark, kNoFoot);
        solidOn(w.s, d, -1.7f, 1.7f, 0, 1.0f, 0, .62f, Surface::Metal);
        w.person(d, .6f, 1.1f, Act::Work, "curling and looking at his arm", true);
        const Face p = w.stand(4.0f, kFoot, 22.2f, kToLeft);       // the bench press, loaded
        NyPart& z = w.thing(p);
        crate(z.of(K::Hide), p, -.16f, .16f, .38f, .46f, -.75f, .75f, kOxblood, 0);
        for (float e : { -.6f, .6f }) crate(z.of(K::Metal), p, -.14f, .14f, 0, .38f, e - .03f, e + .03f, kSteelDark, kNoFoot);
        for (float x : { -.55f, .55f }) crate(z.of(K::Metal), p, x - .03f, x + .03f, 0, 1.12f, -.72f, -.66f, kSteelDark, kNoFoot);
        rod(z.of(K::Chrome), p.at(-1.05f, 1.15f, -.64f), p.at(1.05f, 1.15f, -.64f), .014f, .014f, kChrome, 7);
        for (float x : { -.86f, .80f, -.94f, .88f })
            rod(z.of(K::Metal), p.at(x, 1.15f, -.64f), p.at(x + .06f, 1.15f, -.64f), std::fabs(x) > .87f ? .16f : .22f,
                std::fabs(x) > .87f ? .16f : .22f, kIron * 1.4f, 16);
        solidOn(w.s, p, -.9f, .9f, 0, 1.3f, -.75f, .75f, Surface::Metal);
        for (int i = 0; i < 5; ++i)
            ball(w.of3(b.at(w.x(room, 2, 3.6f), 0, 0), K::Plaster), b.at(w.x(room, 2, 3.6f) + .38f * (float)i, .17f, .28f), Vec3(.17f, .17f, .17f),
                 i & 1 ? kLeather * 2 : kOak * 1.4f, 7, 11);
    }
    {   // the long bench of the waiting and the finished; gloves on nails above it
        const Face s = shifted(r, w.x(room, 1, 8.4f), .05f);
        bench(w, s, -1.7f, 1.7f, kOak * 1.3f, false);
        for (float x : { -1.2f, -.3f, 1.1f })
            w.person(s, x, .22f, Act::Sit, x < -1 ? "wrapping his hands" : x < 0 ? "with ice on one eye" : "waiting for the ring");
        for (int i = 0; i < 9; ++i) {
            const float x = -1.6f + .4f * (float)i;
            rod(w.thing(s).of(K::Ironwork), s.at(x, 1.92f, -.02f), s.at(x, 1.94f, .07f), .008f, .008f, kIron, 5);
            for (float e : { -1.0f, 1.0f })
                glove(w.thing(s).of(K::Plaster), s.at(x + .06f * e, 1.86f - .05f * (e + 1), .05f + .02f * (e + 1)), Vec3(.12f * e, -1, .06f), s.r * e,
                      .95f,
                      i % 3 == 0   ? kRed
                      : i % 3 == 1 ? kMustard
                                   : kNavyBlue * 1.6f);
        }
    }
    for (int i = 0; i < 3; ++i) bill(w, f0, w.x(room, 0, 1.4f + 1.35f * (float)i), 1.5f, .9f, 1.4f, 950u + (uint32_t)i);
    for (int i = 0; i < 6; ++i) bill(w, l, w.x(room, 3, 7.0f + 2.5f * (float)i), 1.7f, .8f, 1.2f, 960u + (uint32_t)i);
    named(w.h.form(2, 14).of(K::Hide), l, w.x(room, 3, 13.4f), 4.9f, .8f, 14.0f, "HANDS UP CHIN DOWN BREATHE", .02f, kOxblood * 1.6f);
    named(w.h.form(7, 24).of(K::Paper), b, w.x(room, 2, 7.0f), 4.4f, .6f, 9.0f, "NOBODY OWES YOU A ROUND", .02f, kPaper);
    for (float v : { 7.0f, 12.2f, 17.4f, 22.6f }) joist(w, .4f, v, 13.4f, v, kHall, .8f, kOxblood * 1.3f);
    for (float v : { 8.2f, 18.8f, 23.4f }) dish(w, 2.8f, kHall, v, 95, kSteelDark, 2.0f);
    for (float v : { 19.0f, 23.4f }) dish(w, 10.6f, kHall, v, 95, kSteelDark, 2.0f);
    pipeRun(w, { w.h.at(13.2f, 6.2f, 5.6f), w.h.at(13.2f, 6.2f, 25.2f) }, .09f, kOxblood * 1.2f);
    w.person(9.4f, kFoot, 8.8f, kToBack, Act::Look, "the trainer, shouting at the ring");
    w.person(5.4f, kFoot, 8.6f, kToBack, Act::Look, "timing the round");
    w.person(4.6f, kFoot, 19.4f, kToFront, Act::Dance, "skipping rope");
    w.person(7.0f, kFoot, 19.6f, kToFront, Act::Dance, "skipping rope");
    w.person(3.95f, kFoot, 13.2f, kToRight, Act::Look, "leaning on the apron");
    extinguisher(w, f0, w.x(room, 0, 9.0f));
}
void lobby(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    const Face d = w.stand(10.6f, kFoot, 2.9f, kToLeft);
    desk(w, d, 1.6f, Desk::Steel, false);
    deskChair(w, shifted(d, 0, -1.2f), kLeather);
    w.person(shifted(d, 0, -1.2f), 0, 0, Act::Sit, "counting subscriptions");
    serve(w, d, 0, .7f, NyUse::Shop, (int)ShopKind::Gym, "Cornerman Gym");
    w.person(d, -.6f, .8f, Act::Stand, "asking what a month costs", true);
    cabinets(w, shifted(r, 0, .05f), w.x(room, 1, 4.6f), 2, kSage);
    {   // the glass case: cups, belts, a pair of old brown gloves
        const Face c = shifted(b, w.x(room, 2, 3.4f), .05f);
        NyPart& q = w.thing(c);
        crate(q.of(K::Varnished), c, -1.5f, 1.5f, 0, .55f, 0, .5f, kWalnut * 1.7f, kNoFoot);
        crate(q.of(K::Varnished), c, -1.5f, 1.5f, 2.15f, 2.3f, 0, .5f, kWalnut * 1.7f, 0);
        for (float x : { -1.47f, -.02f, 1.43f }) crate(q.of(K::Varnished), c, x, x + .04f, .55f, 2.15f, .44f, .5f, kWalnut * 1.7f, 0);
        panel(q.of(K::Plaster), c, -1.48f, 1.48f, .55f, 2.15f, .02f, kNavyBlue * .8f);
        for (int k = 0; k < 2; ++k) {
            if (k) crate(q.of(K::Varnished), c, -1.46f, 1.46f, 1.32f, 1.35f, .03f, .43f, kWalnut * 2, 0);
            for (int i = 0; i < 7; ++i) {
                const float s = .7f + .12f * (float)((i * 3 + k) % 4);
                const Vec3 o = c.at(-1.25f + .41f * (float)i, k ? 1.35f : .55f, .24f);
                if (i == 3) {
                    for (float e : { -1.0f, 1.0f })
                        glove(q.of(K::Hide), o + c.r * (.09f * e) + kUp * .02f, kUp + c.r * (.1f * e), c.r * e, 1.1f, kLeather * 2.2f);
                    continue;
                }
                lathe(q.of(K::Metal), o,
                      { { .07f * s, 0 },
                        { .06f * s, .05f * s },
                        { .02f * s, .08f * s },
                        { .02f * s, .16f * s },
                        { .09f * s, .24f * s },
                        { .11f * s, .42f * s },
                        { .10f * s, .42f * s },
                        { .07f * s, .26f * s } },
                      i & 1 ? kChrome : kBrass * 1.3f, 12);
                for (float e : { -1.0f, 1.0f }) {
                    beam(q.of(K::Bronze), o + c.r * (.10f * s * e) + kUp * (.38f * s), o + c.r * (.16f * s * e) + kUp * (.33f * s), .008f, kBrass);
                    beam(q.of(K::Bronze), o + c.r * (.16f * s * e) + kUp * (.33f * s), o + c.r * (.085f * s * e) + kUp * (.25f * s), .008f, kBrass);
                }
            }
        }
        solidOn(w.s, c, -1.5f, 1.5f, 0, 2.3f, 0, .5f, Surface::Glass);
        look(w, c, .3f, 1.05f, "The belt of 1951, and the tooth that went with it");
        w.h.lamp(c.at(0, 2.5f, .9f), 40, 5);
    }
    for (int i = 0; i < 7; ++i) painting(w.h, l, w.x(room, 3, 1.4f + .55f * (float)i), i & 1 ? 1.3f : 1.75f, .42f, .52f, Picture::Portrait, kBlack);
    bankette(w, shifted(l, w.x(room, 3, 3.0f), .05f), -1.3f, 1.3f, kOxblood, .95f);
    w.person(shifted(l, w.x(room, 3, 3.0f), .05f), .6f, .3f, Act::Sit, "a mother with a sports bag");
    for (float u : { 3.6f, 10.0f }) globe(w, u, 4.3f, 3.0f, .16f, 85, .6f);
    clockOn(w, b, w.x(room, 2, 6.7f), 3.2f, .24f);
}
void lockersAndBath(VenueHouse& w, int room, int bath) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1);
    lockers(w, shifted(l, 0, .05f), w.x(room, 3, 27.4f), 11, kNavyBlue * 1.8f);
    lockers(w, shifted(r, 0, .05f), w.x(room, 1, 28.2f), 5, kNavyBlue * 1.8f);
    const Face m = w.stand(4.0f, kFoot, 29.6f, kToRight);
    bench(w, m, -1.6f, 1.6f, kOak * 1.3f, false);
    sit(w, m, .4f, .75f, "Lace up");
    w.person(m, -.8f, .22f, Act::Sit, "staring at the floor after a loss");
    w.person(shifted(l, w.x(room, 3, 30.4f), 1.05f), 0, 0, Act::Stand, "looking for his other shoe", true);
    const Face t = w.stand(6.6f, kFoot, 32.0f, kToFront);          // the rubbing table
    crate(w.thing(t).of(K::Hide), t, -1.0f, 1.0f, .68f, .80f, -.36f, .36f, kOxblood * 1.3f, 0);
    for (float x : { -.85f, .85f })
        for (float d : { -.28f, .28f }) crate(w.thing(t).of(K::Wood), t, x - .04f, x + .04f, 0, .68f, d - .04f, d + .04f, kOak, kNoFoot);
    crate(w.thing(t).of(K::Paper), t, -.95f, -.5f, .80f, .86f, -.25f, .25f, kPaper, 0);
    solidOn(w.s, t, -1.0f, 1.0f, 0, .82f, -.36f, .36f, Surface::Default);
    w.person(t, .3f, .7f, Act::Work, "laying out liniment", true);
    for (float v : { 28.0f, 31.6f }) tubes(w, 4.2f, 3.4f, v, 1.6f, true, 80);
    const Face a = w.wallOf(bath, 1), c = w.wallOf(bath, 2), e = w.wallOf(bath, 0);
    for (int i = 0; i < 4; ++i) shower(w, shifted(a, 0, .03f), w.x(bath, 1, 28.6f + 1.25f * (float)i));
    for (int i = 0; i < 3; ++i) basin(w, shifted(c, 0, .07f), w.x(bath, 2, 9.4f + .9f * (float)i), true);
    stall(w, shifted(e, 0, .03f), w.x(bath, 0, 13.2f), 2, 1.0f, kSage);
    w.person(shifted(c, w.x(bath, 2, 10.3f), .85f), 0, 0, Act::Look, "counting his teeth in the mirror", true);
    globe(w, 10.2f, 3.4f, 29.0f, .13f, 60, .35f);
    globe(w, 10.2f, 3.4f, 32.2f, .13f, 60, .35f);
}
}

void boxing(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Boxing, out, plan, 681, 24, 42);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 8.4f, .4f, D }, K::Brick, kBrickDark * 1.2f, .9f);
    w.base(house, K::BoardConcrete, kConcrete * .8f, .7f);
    Finish raw = finish(kBrick * .9f, 0, kOak, Ground::Boards, kOak * 1.35f, kOak * 1.1f);
    raw.dress.skin = K::Brick; raw.dress.crown = 0; raw.ceiling = kWalnut * 1.6f; raw.grain = .16f;
    Finish front = finish(kMustard * .8f, 1.2f, kOxblood, Ground::Checks, kPaper * .9f, kOxblood);
    front.dress.crown = .1f;
    Finish wet = finish(kTileWhite, 1.6f, kNavyBlue * 2, Ground::Tiles, kTileWhite * .8f, kTileWhite * .72f);
    wet.dress.dadoSkin = K::Plaster; wet.dress.crown = .08f; wet.grain = .3f;
    Finish change = finish(kInstitute, 1.3f, kSage, Ground::Tiles, kConcrete * 1.1f, kConcrete);
    change.dress.crown = .08f;
    const int lob = w.space({ .4f, R, kFoot, 4.3f, .8f, 5.0f }, front, "Cornerman Gym", .2f, .5f);
    const int big = w.space({ .4f, R, kFoot, kHall, kHallV0, kHallV1 }, raw, "Cornerman, the ring", .24f, .45f);
    const int chg = w.space({ .4f, 8.0f, kFoot, 3.4f, 25.8f, D - .4f }, change, "Cornerman lockers", .16f, .5f);
    const int bath = w.space({ 8.4f, R, kFoot, 3.4f, 25.8f, D - .4f }, wet, "Cornerman showers", .18f, .2f);
    w.entrance(house, lob, 0, 6.0f, 7.8f, 2.4f, kOxblood);
    w.glass(lob, 0, 1.0f, 5.2f, .9f, 3.4f, 5, 3, kSteelDark);
    w.glass(lob, 0, 8.6f, 12.8f, .9f, 3.4f, 5, 3, kSteelDark);
    w.door(lob, 2, 5.9f, 7.6f, 2.5f, kOxblood);
    w.door(big, 2, 1.0f, 2.3f, 2.3f, kOak);
    w.door(chg, 1, 28.4f, 29.6f, 2.2f, kSage);
    w.windows(house, 0, 1.0f, W - 1.0f, 5, 1.7f, 5.2f, 7.4f, 4, 3, kSteelDark, kLimeDark);
    w.raise();

    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(6, 0, 0));
    course(w, o, 0, W, 4.35f, .35f, .22f, kLimeDark);
    named(s.of(K::Paper), o, .5f * W, 3.72f, .46f, 11.0f, "CORNERMAN BOXING GYM", .03f, kPaper);
    course(w, o, 0, W, 7.9f, .5f, .4f, kLimeDark);
    blade(w, o, W - .9f, 4.9f, 7.9f, 1.2f, "BOX", kOxblood, kPaper);
    for (float e : { -1.0f, 1.0f })
        glove(s.of(K::Moulded), o.at(3.2f + .32f * e, 7.1f, .75f), kUp * -1.0f + o.r * (.2f * e), o.r * e, 3.2f, kRed);    // a pair the size of a man
    for (float e : { -1.0f, 1.0f }) beam(s.of(K::Ironwork), o.at(3.2f + .3f * e, 7.05f, .75f), o.at(3.2f, 7.8f, .06f), .018f, kIron);
    w.s.lamp(o.at(6.9f, 2.9f, .8f), 65, 7);
    for (int i = 0; i < 3; ++i) bill(w, o, 5.55f, 1.0f + .62f * (float)i, .42f, .56f, 970u + (uint32_t)i);
    w.person(o, 3.0f, 1.0f, Act::Look, "watching through the steam on the glass", true);
    w.person(o, 9.6f, 1.2f, Act::Stand, "cooling off with a towel round his neck");

    lobby(w, lob);
    hall(w, big);
    ring(w);
    lockersAndBath(w, chg, bath);
    w.label("Cornerman Boxing Gym", .5f * W, 16);
}

void boxingMoves(VenueMoves& m) {
    static const Vec3 hide[3] = { kLeather * 2.2f, Vec3(.10f, .10f, .11f), Vec3(.46f, .05f, .04f) };
    std::vector<int> bags;
    for (const Bag& b : kBags) {                                   // hung from the origin by four chains and a swivel
        NyPart q;
        const float top = -(kBeamY - kFoot - .75f - b.len);
        beam(q.of(K::Brushed), Vec3(), Vec3(0, top + .32f, 0), .011f, kSteel);
        for (int i = 0; i < 4; ++i) {
            const float a = HALF_PI * (float)i;
            beam(q.of(K::Brushed), Vec3(0, top + .32f, 0), Vec3(b.r * .85f * std::cos(a), top, b.r * .85f * std::sin(a)), .007f, kSteel);
        }
        const float low = top - b.len;
        lathe(q.of(K::Plaster), Vec3(0, low, 0),
              { { 0, 0 }, { .85f * b.r, .03f }, { b.r, .10f }, { b.r * 1.03f, .4f * b.len }, { b.r, .74f * b.len } }, hide[b.col], 16);
        lathe(q.of(K::Paper), Vec3(0, low, 0), { { b.r, .74f * b.len }, { b.r, .82f * b.len } }, kPaper, 16);
        lathe(q.of(K::Plaster), Vec3(0, low, 0), { { b.r, .82f * b.len }, { b.r * .96f, b.len - .02f }, { 0, b.len } }, hide[b.col], 16);
        for (int i = 0; i < 3; ++i) {
            const float a = 2.1f * (float)i, y = low + (.35f + .1f * (float)i) * b.len;
            blob(q.of(K::Plaster), Vec3(b.r * std::cos(a), y, b.r * std::sin(a)), Vec3(-std::sin(a), 0, std::cos(a)) * .07f, kUp * .05f,
                 Vec3(std::cos(a), 0, std::sin(a)) * .012f, kPaper * .85f, 3, 8);
        }    // mended with tape
        bags.push_back(m.add(std::move(q), 34));
    }
    int small, rope, red, green, hand;
    {
        NyPart q;
        rod(q.of(K::Chrome), Vec3(0, -.06f, 0), Vec3(), .014f, .02f, kChrome, 7);
        lathe(q.of(K::Plaster), Vec3(0, -.42f, 0), { { 0, 0 }, { .075f, .02f }, { .115f, .10f }, { .10f, .20f }, { .04f, .32f }, { .015f, .37f } },
              kOxblood * 1.6f, 13);
        small = m.add(std::move(q), 22);
    }
    {
        NyPart q;                                                  // one turn of a rope, held at the hips: the loop hangs in the plane of x and -y
        Vec3 p(-.42f, 0, 0);
        for (int i = 1; i <= 14; ++i) {
            const float a = PI * (float)i / 14;
            const Vec3 n(-.42f * std::cos(a), -1.02f * std::pow(std::max(0.0f, std::sin(a)), .8f), 0);
            rod(q.of(K::Paper), p, n, .009f, .009f, kPaper, 5);
            p = n;
        }
        rope = m.add(std::move(q), 24);
    }
    for (int k = 0; k < 2; ++k) {
        NyPart q;
        rod(q.glow, Vec3(0, 0, -.03f), Vec3(0, 0, 0), .13f, .15f, k ? kNeonGreen : kNeonRed, 14);
        (k ? green : red) = m.add(std::move(q), 40, true);
    }
    {
        NyPart q;                                                  // the round clock: a white face, one long hand, three minutes to a turn
        rod(q.of(K::Enamel), Vec3(0, 0, -.02f), Vec3(0, 0, .04f), .50f, .50f, kBlack * 1.5f, 24);
        rod(q.of(K::Paper), Vec3(0, 0, -.026f), Vec3(0, 0, -.02f), .46f, .46f, kPaper, 24);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12;
            const Vec3 d(std::sin(a), std::cos(a), 0), t(d.y, -d.x, 0);
            block(q.of(K::Plaster), d * .40f + Vec3(0, 0, -.029f), t * (i % 4 == 0 ? .022f : .010f), d * .045f, Vec3(0, 0, .002f),
                  i % 4 == 0 ? kRed : kBlack);
        }
        const int face = m.add(std::move(q), 40);
        NyPart h;
        block(h.of(K::Moulded), Vec3(0, .15f, -.036f), Vec3(.014f, 0, 0), Vec3(0, .22f, 0), Vec3(0, 0, .002f), kRed);
        hand = m.add(std::move(h), 40);
        m.each([=](VenueNow& n) {
            const float at = std::fmod(n.t, 240.0f);               // three minutes of work, one of rest
            const bool work = at < 180;
            n.at(face, 7.0f, 5.75f, kHallV1 - .06f);
            n.spun(hand, 7.0f, 5.75f, kHallV1 - .06f, 2, -TWO_PI * (work ? at / 180 : (at - 180) / 60));
            n.at(work ? green : red, work ? 7.95f : 6.05f, 5.75f, kHallV1 - .03f);
            for (size_t i = 0; i < bags.size(); ++i) {             // hit, let swing, hit again as it comes back
                const Bag& b = kBags[i];
                const float s = n.t / b.beat + spread((uint32_t)i), p = frac(s),
                            much = (work ? 1.0f : .15f) * (.045f + .05f * spread((uint32_t)whole(s) * 7 + (uint32_t)i)) * (b.u < 5 ? 1.0f : .4f);
                n.spun(bags[i], b.u, kBeamY, b.v, 2, much * std::exp(-1.6f * p) * std::sin(4.4f * p * b.beat) * -1.0f,
                       .3f * std::sin(.5f * n.t + (float)i));
            }
            for (int i = 0; i < 2; ++i) {
                const bool on = frac(n.t / 11 + .4f * (float)i) < .8f;
                n.spun(small, kSpeedU[i], 2.35f, kHallV0 + .62f, 0, on ? 1.05f * std::sin(19.0f * n.t + (float)i) : .1f * std::sin(6 * n.t));
            }
            for (int i = 0; i < 2; ++i) n.spun(rope, i ? 7.0f : 4.6f, kFoot + 1.02f, i ? 19.6f : 19.4f, 0, (i ? 11.5f : 9.8f) * n.t);
        });
    }
    m.each([=, &m](VenueNow& n) { fanAt(m, n, 4.6f, 3.4f, 28.2f, 2.0f); });
}

} } // namespace pm::nyven
