// NyVenueWash.cpp - Bubble and Spin: a laundromat by the river that never shuts. Two walls
// of round windows with somebody's week turning in them, and behind, the pressing shop.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kEndV = 14.2f, kHigh = 3.75f;
const Vec3 kTurq(.10f, .42f, .42f), kCoral(.62f, .20f, .14f), kEnamelW(.66f, .67f, .66f), kButter(.68f, .58f, .28f);
const int kWashers = 11, kDryers = 7;
float washerV(int i) { return 2.6f + 1.0f * (float)i; }
float dryerV(int i) { return 3.4f + 1.12f * (float)i; }
bool turns(int i) { return i % 4 != 2; }                          // one in four stands open and empty

// The round window in the face of a machine: rim, dark behind, and a door ajar when empty.
void porthole(NyPart& q, const Face& f, float x, float y, float r, bool open) {
    for (int i = 0; i < 18; ++i) {
        const float a = TWO_PI * (float)i / 18, b = TWO_PI * (float)(i + 1) / 18;
        const Vec3 d = f.r * std::cos(a) + kUp * std::sin(a), e = f.r * std::cos(b) + kUp * std::sin(b), o = f.at(x, y, 0);
        facing(q.of(K::Metal), f.n + (d + e) * .3f, o + d * (r + .06f) + f.n * .004f, o + e * (r + .06f) + f.n * .004f,
               o + e * (r + .02f) + f.n * .05f, o + d * (r + .02f) + f.n * .05f, kChrome);
        facing(q.of(K::Metal), f.n - (d + e) * .3f, o + d * (r + .02f) + f.n * .05f, o + e * (r + .02f) + f.n * .05f, o + e * r + f.n * .012f,
               o + d * r + f.n * .012f, kChrome * .7f);
    }
    rod(q.of(K::Plaster), f.at(x, y, .002f), f.at(x, y, .010f), r + .02f, r + .02f, open ? kSteelDark : Vec3(.035f, .05f, .07f), 18);
    if (!open) return;
    const Face g{ f.at(x + r + .04f, y, .03f), normalize(f.r * .35f + f.n), normalize(f.n * .35f - f.r), 0 };       // swung out on its hinge
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16;
        rod(q.of(K::Metal), g.at(r + r * std::cos(a), r * std::sin(a), 0), g.at(r + r * std::cos(b), r * std::sin(b), 0), .025f, .025f, kChrome, 6);
    }
}
void washer(VenueHouse& w, const Face& f, int i) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.46f, .46f, .10f, 1.22f, 0, .80f, kEnamelW, kNoFoot);
    crate(m, f, -.44f, .44f, 0, .10f, .02f, .74f, kSteelDark, kNoFoot);
    crate(m, f, -.46f, .46f, 1.22f, 1.44f, 0, .62f, i & 1 ? kTurq : kCoral, 0);          // the slope with the slot in it
    const Face s = shifted(f, 0, .80f);
    porthole(q, s, 0, .64f, .235f, !turns(i));
    bar(q.of(K::Plaster), s, -.40f, .40f, 1.04f, 1.16f, 0, .006f, i & 1 ? kTurq * 1.3f : kCoral * 1.2f, 0);
    written(q.of(K::Plaster), s, -.06f, 1.065f, .07f, .56f, i & 1 ? "BUBBLE" : "SPIN", .009f, kPaper);
    const Face t = shifted(f, 0, .62f);
    for (int k = 0; k < 3; ++k) rod(m, t.at(-.32f + .12f * (float)k, 1.33f, 0), t.at(-.32f + .12f * (float)k, 1.33f, .02f), .03f, .03f, kChrome, 8);
    panel(q.glow, t, .08f, .22f, 1.29f, 1.37f, .004f, turns(i) ? kNeonGreen * .7f : kNeonRed * .5f);
    crate(m, t, .30f, .42f, 1.25f, 1.41f, 0, .05f, kChrome, 0);
    char no[4]; std::snprintf(no, sizeof no, "%d", i + 1);
    written(q.of(K::Plaster), s, .34f, .96f, .08f, .16f, no, .007f, kSlate);
    solidOn(w.s, f, -.46f, .46f, 0, 1.44f, 0, .80f, Surface::Metal);
}
void dryer(VenueHouse& w, const Face& f, int i) {                  // two drums one over the other
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.52f, .52f, 0, 2.10f, 0, .78f, kEnamelW * .95f, kNoFoot);
    const Face s = shifted(f, 0, .78f);
    for (int k = 0; k < 2; ++k) {
        porthole(q, s, 0, .56f + 1.0f * (float)k, .30f, false);
        bar(m, s, -.50f, .50f, .98f + 1.0f * (float)k - .02f, 1.04f + 1.0f * (float)k - .02f, 0, .012f, kTurq, 0);
        panel(q.glow, s, .30f, .44f, .90f + 1.0f * (float)k, .945f + 1.0f * (float)k, .004f, (i + k) % 3 ? kNeonGold * .7f : kNeonRed * .5f);
    }
    solidOn(w.s, f, -.52f, .52f, 0, 2.1f, 0, .78f, Surface::Metal);
}
void washing(Mesh& m, const Vec3& foot, float r, Dice& g) {        // a heap of it, soft
    static const Vec3 cloth[7] = { { .60f, .16f, .12f }, { .12f, .22f, .46f }, { .68f, .66f, .60f }, { .16f, .40f, .34f },
                                   { .62f, .46f, .14f }, { .40f, .20f, .38f }, { .10f, .10f, .13f } };
    for (int i = 0; i < 9; ++i) {
        const float a = g.in(0, TWO_PI), d = r * g.in(.0f, .62f);
        blob(m, foot + Vec3(d * std::cos(a), r * (.18f + .10f * (float)(i % 4)), d * std::sin(a)),
             Vec3(std::cos(a), .2f, std::sin(a)) * (r * g.in(.35f, .55f)), kUp * (r * g.in(.18f, .3f)),
             Vec3(-std::sin(a), 0, std::cos(a)) * (r * g.in(.3f, .5f)), cloth[g.n(7)], 4, 7);
    }
}
void basketCart(VenueHouse& w, float u, float v, bool full, uint32_t seed) {
    const Face f = w.stand(u, kFoot, v, kToFront);
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    for (float x : { -.30f, .30f })
        for (float d : { -.22f, .22f }) {
            beam(m, f.at(x, .10f, d), f.at(x * 1.1f, .80f, d * 1.1f), .010f, kChrome);
            ball(m, f.at(x, .05f, d), Vec3(.04f, .05f, .04f), kBlack, 4, 7);
        }
    for (int k = 0; k < 4; ++k) {
        const float y = .42f + .125f * (float)k, x = .32f, d = .24f;
        for (int s = 0; s < 4; ++s) {
            const Vec3 c[5] = { f.at(-x, y, -d), f.at(x, y, -d), f.at(x, y, d), f.at(-x, y, d), f.at(-x, y, -d) };
            beam(m, c[s], c[s + 1], .007f, kChrome);
        }
    }
    crate(q.of(K::Plaster), f, -.31f, .31f, .40f, .415f, -.23f, .23f, kTurq, 0);
    for (float x : { -.33f, .33f }) beam(m, f.at(x, .80f, 0), f.at(x, 1.75f, 0), .010f, kChrome);
    beam(m, f.at(-.33f, 1.75f, 0), f.at(.33f, 1.75f, 0), .012f, kChrome);
    if (full) { Dice g(seed); washing(q.of(K::Plaster), f.at(0, .40f, 0), .30f, g); }
    solidOn(w.s, f, -.33f, .33f, 0, .9f, -.24f, .24f, Surface::Metal);
}
void foldingTable(VenueHouse& w, float v, uint32_t seed) {
    const Face f = w.stand(4.35f, kFoot, v, kToRight);
    NyPart& q = w.thing(f);
    crate(q.of(K::Wood), f, -1.05f, 1.05f, .86f, .91f, -.40f, .40f, kButter, 0);
    for (float x : { -.95f, .95f }) crate(q.of(K::Metal), f, x - .03f, x + .03f, 0, .86f, -.32f, .32f, kChrome * .8f, kNoFoot);
    crate(q.of(K::Metal), f, -.92f, .92f, .30f, .33f, -.30f, .30f, kChrome * .8f, 0);
    solidOn(w.s, f, -1.05f, 1.05f, 0, .91f, -.40f, .40f);
    Dice g(seed);
    static const Vec3 cloth[5] = { { .60f, .16f, .12f }, { .12f, .22f, .46f }, { .68f, .66f, .60f }, { .16f, .40f, .34f }, { .62f, .46f, .14f } };
    for (int i = 0; i < 5; ++i) {
        const float x = -.85f + .36f * (float)i;
        const int n = 2 + g.n(6);
        for (int k = 0; k < n; ++k) {
            const float a = g.in(-.012f, .012f);
            crate(q.of(K::Plaster), f, x + a, x + .28f + a, .91f + .032f * (float)k, .938f + .032f * (float)k, -.30f + a, .02f + a, cloth[g.n(5)], 0);
        }
    }
    washing(q.of(K::Plaster), f.at(.72f, .90f, .16f), .22f, g);
    lathe(q.of(K::Plaster), f.at(-.6f, .33f, 0), { { .20f, 0 }, { .26f, .26f }, { .25f, .26f }, { .19f, .02f }, { 0, .02f } }, kCoral, 12);
}
}

void washHouse(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Laundromat, out, plan, 691, 22, 34);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 4.9f, .4f, D }, K::Plaster, kPaper * .95f, .7f);
    w.base(house, K::Stone, kTurq, .5f);
    Finish bright = finish(kPaper, 1.45f, kTurq, Ground::Checks, kPaper, kTurq * 1.15f);
    bright.dress.dadoSkin = K::Plaster; bright.dress.crown = .06f; bright.grain = .45f;
    Finish back = finish(kInstitute, 0, kSlate, Ground::Tiles, kConcrete, kConcrete * .9f);
    back.dress.crown = 0;
    const int main_ = w.space({ .4f, R, kFoot, kHigh, .8f, kEndV }, bright, "Bubble and Spin", .34f, .3f);
    const int press = w.space({ .4f, R, kFoot, kHigh, kEndV + .35f, D - .4f }, back, "Bubble and Spin, pressing", .22f, .45f);
    w.entrance(house, main_, 0, 3.6f, 5.2f, 2.4f, kChrome);
    w.glass(main_, 0, .7f, 3.3f, .55f, 3.15f, 2, 1, kChrome);
    w.glass(main_, 0, 5.5f, 8.0f, .55f, 3.15f, 2, 1, kChrome);
    w.door(main_, 2, 3.3f, 4.5f, 2.2f, kTurq);
    w.hatch(main_, 2, 5.2f, 7.4f, 1.12f, 2.3f, kTurq);
    w.door(press, 2, 1.0f, 2.2f, 2.2f, kSteelDark);
    w.raise();

    // ---- the front: glass, a lit band of name, and a drum on the roof that says it from afar
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(4, 0, 0));
    bar(s.of(K::Metal), o, .1f, W - .1f, 3.42f, 4.42f, 0, .28f, kTurq * .8f, 0);
    neon(s, o, .5f * W, 3.62f, .52f, "BUBBLE AND SPIN", .31f, kNeonCyan);
    neonBox(s, o, .3f, W - .3f, 3.50f, 4.34f, .30f, kNeonPink);
    neon(s, o, 2.0f, 2.3f, .155f, "OPEN ALL NIGHT", -.16f, kNeonGold);
    {
        const Vec3 c = o.at(.5f * W, 6.6f, -1.2f);                 // the drum, its porthole ring of bulbs
        rod(s.of(K::Metal), c - o.n * .5f, c + o.n * .5f, 1.15f, 1.15f, kEnamelW, 24);
        rod(s.of(K::Metal), c + o.n * .5f, c + o.n * .56f, .92f, .92f, kChrome, 24);
        rod(s.of(K::Plaster), c + o.n * .56f, c + o.n * .58f, .76f, .76f, kNavy * 1.6f, 24);
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16;
            ball(s.glow, c + o.n * .57f + (o.r * std::cos(a) + kUp * std::sin(a)) * .84f, Vec3(.05f, .05f, .05f), kNeonGold, 4, 7);
        }
        for (float e : { -.8f, .8f }) beam(s.of(K::Metal), c + o.r * e - kUp * .8f, o.at(.5f * W + e, 4.9f, -1.2f), .05f, kSteelDark);
    }
    w.s.lamp(o.at(4.4f, 3.0f, .9f), 80, 9);
    w.person(o, 6.8f, 1.1f, Act::Stand, "smoking, his laundry inside");
    w.person(o, 1.6f, 1.1f, Act::Look, "watching a red sock go round", true);

    // ---- the washers left, the dryers right, the tables between them
    const Face l = w.wallOf(main_, 3), r = w.wallOf(main_, 1), b = w.wallOf(main_, 2);
    for (int i = 0; i < kWashers; ++i) {
        const Face f = shifted(l, w.x(main_, 3, washerV(i)), .04f);
        washer(w, f, i);
        if (i % 3 == 0)
            w.person(f, .1f, 1.35f, turns(i) ? Act::Look : Act::Work, turns(i) ? "watching it go round" : "stuffing in a whole week", true);
    }
    bar(w.h.form(1, 7).of(K::Wood), l, w.x(main_, 3, 2.1f), w.x(main_, 3, 13.1f), 1.62f, 1.66f, 0, .30f, kButter,
        0);    // a shelf over them, and what is left on it
    Dice g(12);
    for (int i = 0; i < 16; ++i) {
        const Vec3 p = l.at(w.x(main_, 3, 2.4f + .66f * (float)i), 1.66f, .16f);
        if (i % 3 == 2)
            crate(w.of3(p, K::Plaster), shifted(l, w.x(main_, 3, 2.4f + .66f * (float)i)), -.10f, .10f, 1.66f, 1.94f, .08f, .20f,
                  i & 1 ? kCoral : kButter, 0);
        else bottleAt(w.of3(p, K::Metal), p, .27f, i % 3 ? kTurq * 1.4f : kPaper);
    }
    for (int i = 0; i < kDryers; ++i) dryer(w, shifted(r, w.x(main_, 1, dryerV(i)), .04f), i);
    w.person(shifted(r, w.x(main_, 1, dryerV(2)), 0), 0, 1.35f, Act::Work, "feeling whether it is dry", true);
    w.person(shifted(r, w.x(main_, 1, dryerV(5)), 0), .2f, 1.35f, Act::Look, "waiting for the last five minutes", true);
    serve(w, shifted(l, w.x(main_, 3, washerV(6))), 0, 1.3f, NyUse::Shop, (int)ShopKind::Laundry, "Bubble and Spin");
    named(w.h.form(7, 7).of(K::Plaster), r, w.x(main_, 1, 6.8f), 2.62f, .42f, 7.4f, "LAST WASH NEVER", .03f, kCoral);
    named(w.h.form(1, 7).of(K::Plaster), l, w.x(main_, 3, 7.6f), 2.62f, .42f, 9.0f, "MIND YOUR OWN SOCKS", .03f, kTurq);
    foldingTable(w, 6.0f, 3);
    foldingTable(w, 9.4f, 8);
    w.person(w.stand(4.35f, kFoot, 6.0f, kToRight), .2f, .75f, Act::Work, "folding a sheet alone", true);
    w.person(w.stand(4.35f, kFoot, 9.4f, kToLeft), -.3f, .75f, Act::Work, "pairing socks", true);
    basketCart(w, 3.0f, 3.6f, true, 5);
    basketCart(w, 5.6f, 11.2f, true, 6);
    basketCart(w, 4.3f, 11.6f, false, 7);
    {   // moulded seats at the window, one with a man in it who has read this magazine
        for (int k = 0; k < 2; ++k) {
            const Face f = w.stand(k ? 6.7f : 1.95f, kFoot, 1.35f, kToBack);
            for (int i = 0; i < 3; ++i) {
                const Face c = shifted(f, -.62f + .62f * (float)i);
                chair(w.thing(c), c, Seat::Shell, i & 1 ? kCoral : kTurq * 1.3f);
            }
            solidOn(w.s, f, -.9f, .9f, 0, .44f, -.25f, .22f, Surface::Default);
        }
        w.person(w.stand(6.7f, kFoot, 1.35f, kToBack), -.62f, 0, Act::Sit, "reading last spring's magazine");
        w.person(w.stand(1.95f, kFoot, 1.35f, kToBack), .62f, 0, Act::Sit, "asleep against the glass");
        sit(w, w.stand(1.95f, kFoot, 1.35f, kToBack), -.62f, .75f, "Wait for the spin");
    }
    {   // soap from a wall, change from another, a television nobody can turn down, a notice board
        const Face v = shifted(b, w.x(main_, 2, 1.6f), .05f);
        NyPart& q = w.thing(v);
        crate(q.of(K::Metal), v, -.55f, .55f, 0, 1.85f, 0, .45f, kCoral, kNoFoot);
        for (int i = 0; i < 12; ++i)
            crate(q.of(K::Plaster), v, -.44f + .30f * (float)(i % 3), -.22f + .30f * (float)(i % 3), .72f + .27f * (float)(i / 3),
                  .92f + .27f * (float)(i / 3), .45f, .47f,
                  i % 4 == 0   ? kButter
                  : i % 4 == 1 ? kPaper
                  : i % 4 == 2 ? kTurq * 1.4f
                               : kNavy * 3,
                  0);
        written(q.of(K::Plaster), v, 0, .46f, .14f, .9f, "SOAP", .455f, kPaper);
        solidOn(w.s, v, -.55f, .55f, 0, 1.85f, 0, .45f, Surface::Metal);
        monitorOn(w, b, w.x(main_, 2, 2.55f), 2.75f, .8f, .3f, 2);
        board(w, b, w.x(main_, 2, 4.85f), 1.4f, .5f, .8f, false);
    }
    for (float v : { 2.6f, 5.4f, 8.2f, 11.0f, 13.2f }) for (float u : { 2.6f, 6.0f }) tubes(w, u, kHigh, v, 1.6f, true, 62);
    shrub(w, w.h.at(8.0f, kFoot, 2.35f), 1.1f, .2f, kCoral, kLeafCol);

    // ---- behind the counter: the presses, the steam, everybody's good coat
    {
        const Face c = w.stand(6.3f, kFoot, kEndV + .16f, kToFront);
        crate(w.thing(c).of(K::Wood), c, -1.12f, 1.12f, .92f, .965f, -.55f, .42f, kButter, 0);
        till(w.thing(c), turnedBack(c), -.75f, .965f, .28f);
        serve(w, c, .3f, 1.0f, NyUse::Work, kParcels, "Shirts for the hotel, on hangers");
        w.person(c, -.3f, -1.05f, Act::Work, "looking for ticket forty-one");
        w.person(c, .8f, 1.0f, Act::Stand, "who has lost his ticket", true);
        const Face p = w.stand(3.0f, kFoot, 16.4f, kToRight);      // a buck press: a padded table, a lid on an arm
        NyPart& q = w.thing(p);
        crate(q.of(K::Metal), p, -.5f, .5f, 0, .80f, -.30f, .30f, kEnamelW * .8f, kNoFoot);
        blob(q.of(K::Plaster), p.at(0, .84f, .10f), p.r * .72f, kUp * .06f, p.n * .26f, kPaper, 5, 16);
        blob(q.of(K::Metal), p.at(0, 1.38f, -.06f), p.r * .74f, kUp * .07f + p.n * .03f, p.n * .27f - kUp * .12f, kChrome, 5, 16);
        for (float x : { -.2f, .2f }) beam(q.of(K::Metal), p.at(x, .8f, -.28f), p.at(x * .4f, 1.45f, -.12f), .03f, kSteelDark);
        solidOn(w.s, p, -.7f, .7f, 0, .9f, -.32f, .36f, Surface::Metal);
        w.person(p, .1f, .8f, Act::Work, "pressing trousers in a cloud", true);
        const Face i = w.stand(1.5f, kFoot, 15.4f, kToBack);
        crate(w.thing(i).of(K::Metal), i, -.6f, .6f, .1f, 1.3f, -.35f, .15f, kSteelDark * 1.4f, 0);
        gauge(w.thing(i), i, -.25f, .95f, .15f, .10f);
        gauge(w.thing(i), i, .15f, .95f, .15f, .07f);
        solidOn(w.s, i, -.6f, .6f, 0, 1.3f, -.35f, .2f, Surface::Metal);
        pipeRun(w,
                { w.h.at(1.5f, 1.4f, 15.2f), w.h.at(1.5f, 3.2f, 15.2f), w.h.at(3.0f, 3.2f, 15.2f), w.h.at(3.0f, 3.2f, 16.4f),
                  w.h.at(2.72f, 1.5f, 16.4f) },
                .035f, kBrass);
        for (float v : { 15.6f, 17.6f }) for (float u : { 2.4f, 6.2f }) tubes(w, u, kHigh, v, 1.4f, true, 60);
        for (float a : { 3.0f, 7.7f })
            for (float v : { 15.75f, 17.75f }) beam(w.of3(w.h.at(a, 0, v), K::Metal), w.h.at(a, 2.55f, v), w.h.at(a, kHigh, v), .015f, kSteelDark);
        (void)press;
    }
    w.label("Bubble and Spin", .5f * W, 9);
}

void washHouseMoves(VenueMoves& m) {
    static const Vec3 cloth[7] = { { .62f, .10f, .08f }, { .12f, .22f, .50f }, { .70f, .68f, .62f }, { .14f, .42f, .34f },
                                   { .66f, .48f, .12f }, { .44f, .20f, .42f }, { .52f, .54f, .58f } };
    int load[4];
    for (int k = 0; k < 4; ++k) {                                  // four people's washing, in the plane x = 0, seen from either side
        NyPart q;
        Dice g(300u + (uint32_t)k);
        for (int i = 0; i < 11; ++i) {
            const float a = TWO_PI * (float)i / 11 + g.in(-.2f, .2f), d = g.in(.06f, .165f);
            blob(q.of(K::Plaster), Vec3(.0012f * (float)i, d * std::cos(a), d * std::sin(a)), Vec3(.010f, 0, 0),
                 Vec3(0, std::cos(a), std::sin(a)) * g.in(.03f, .06f), Vec3(0, -std::sin(a), std::cos(a)) * g.in(.05f, .09f), cloth[(i + k * 2) % 7],
                 3, 8);
        }
        for (int i = 0; i < 7; ++i) {
            const float a = 2.4f * (float)i;
            ball(q.of(K::Plaster), Vec3(.017f, .15f * std::cos(a), .15f * std::sin(a)), Vec3(.006f, .022f, .022f), kPaper, 2, 7);
        }    // froth
        load[k] = m.add(std::move(q), 24);
    }
    int coats[3];
    for (int k = 0; k < 3; ++k) {                                  // on hangers under thin film, along z
        NyPart q;
        const Vec3 c = cloth[(k * 3 + 1) % 7] * (k == 1 ? .5f : .9f);
        beam(q.of(K::Metal), Vec3(), Vec3(0, -.12f, 0), .005f, kChrome);
        beam(q.of(K::Metal), Vec3(0, -.12f, 0), Vec3(0, -.20f, .19f), .006f, kChrome);
        beam(q.of(K::Metal), Vec3(0, -.12f, 0), Vec3(0, -.20f, -.19f), .006f, kChrome);
        const float len = k == 0 ? 1.05f : k == 1 ? .75f : 1.25f;
        for (float e : { -1.0f, 1.0f }) {
            facing(q.of(K::Plaster), Vec3(e, 0, 0), Vec3(.045f * e, -.19f, -.21f), Vec3(.045f * e, -.19f, .21f), Vec3(.055f * e, -len, .25f),
                   Vec3(.055f * e, -len, -.25f), c);
            facing(q.of(K::Plaster), Vec3(0, .1f, e), Vec3(-.045f, -.19f, .21f * e), Vec3(.045f, -.19f, .21f * e), Vec3(.055f, -len, .25f * e),
                   Vec3(-.055f, -len, .25f * e), c * .85f);
            facing(q.of(K::Plaster), Vec3(.5f * e, 1, 0), Vec3(0, -.13f, -.03f), Vec3(0, -.13f, .03f), Vec3(.045f * e, -.19f, .21f),
                   Vec3(.045f * e, -.19f, -.21f), c * 1.1f);
        }
        panel(q.of(K::Plaster), { Vec3(.058f, 0, 0), Vec3(0, 0, 1), Vec3(1, 0, 0), 0 }, -.04f, .04f, -.42f, -.34f, 0, kButter);
        coats[k] = m.add(std::move(q), 20);
    }
    int track;
    {
        NyPart q;                                                  // the conveyor's rail: a long loop, u 3.0..7.7, v 15.75..17.75
        auto rail = [&](float u0, float v0, float u1, float v1) { beam(q.of(K::Metal), Vec3(u0, 0, v0), Vec3(u1, 0, v1), .022f, kSteelDark); };
        rail(3.9f, 15.85f, 6.8f, 15.85f); rail(3.9f, 17.65f, 6.8f, 17.65f);
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < 8; ++i) {
                const float a = (k ? -HALF_PI : HALF_PI) + PI * (float)i / 8, b = a + PI / 8, c = k ? 6.8f : 3.9f;
                rail(c + .9f * std::cos(a), 16.75f + .9f * std::sin(a), c + .9f * std::cos(b), 16.75f + .9f * std::sin(b));
            }
        track = m.add(std::move(q), 24);
    }
    int drop;
    { NyPart q; ball(q.of(K::Plaster), Vec3(), Vec3(.20f, .16f, .20f), Vec3(.64f, .66f, .68f), 5, 9); drop = m.add(std::move(q), 18); }
    m.each([=, &m](VenueNow& n) {
        for (int i = 0; i < kWashers; ++i) {
            if (!turns(i)) continue;
            const float p = frac(n.t / 38 + .37f * (float)i);       // wash to and fro, then spin
            const float a = p < .7f ? 2.6f * std::sin(.9f * n.t + (float)i) : 13.0f * n.t;
            n.spun(load[i & 3], 1.262f, kFoot + .64f + (p < .7f ? 0 : .006f * std::sin(60 * n.t)), washerV(i), 0, a);
        }
        for (int i = 0; i < kDryers; ++i) for (int k = 0; k < 2; ++k) {
            const Vec3 o(7.462f, kFoot + .56f + (float)k, dryerV(i));
            const float a = -4.4f * n.t - (float)(3 * i + k), c = std::cos(a), s = std::sin(a);
            n.frame(load[(i + 2 * k) & 3], Vec3(-1, 0, 0), Vec3(0, c, s) * 1.2f, Vec3(0, s, -c) * 1.2f, o);
        }
        if (n.eye.z > 9) {
            n.at(track, 0, kFoot + 2.40f, 0);
            const float straight = 2.9f, bend = PI * .9f, round = 2 * (straight + bend);
            for (int i = 0; i < 26; ++i) {                          // every coat rides the loop; the belt runs, then waits while one is taken off
                const float go = .35f * (12 * whole(n.t / 20) + std::min(12.0f, std::fmod(n.t, 20.0f)));
                float d = std::fmod(go + round * (float)i / 26, round), u, v, yaw;
                if (d < straight) { u = 3.9f + d; v = 15.85f; yaw = 0; }
                else if ((d -= straight) < bend) { const float a = d / .9f; u = 6.8f + .9f * std::sin(a); v = 16.75f - .9f * std::cos(a); yaw = -a; }
                else if ((d -= bend) < straight) { u = 6.8f - d; v = 17.65f; yaw = PI; }
                else { const float a = (d - straight) / .9f; u = 3.9f - .9f * std::sin(a); v = 16.75f + .9f * std::cos(a); yaw = PI - a; }
                n.at(coats[i % 3], u, kFoot + 2.38f, v, yaw + .05f * std::sin(2 * n.t + (float)i));
            }
            for (int i = 0; i < 5; ++i) {
                const float p = frac(n.t / 2.6f + .2f * (float)i);
                n.at(drop, 2.8f + .15f * std::sin(3 * p + (float)i), kFoot + 1.1f + 1.7f * p, 16.2f + .1f * (float)i, (float)i,
                     std::max(.02f, 1.2f * std::sin(PI * p)));
            }    // steam
        }
        fanAt(m, n, 4.35f, kHigh, 4.2f, 2.4f);
    });
}

} } // namespace pm::nyven
