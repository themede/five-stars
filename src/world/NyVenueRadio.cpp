// NyVenueRadio.cpp - Radio Ferry: a station in a narrow house. The studio is in the window,
// so that the street sees who is talking; behind it the desk, a room for bands, a wall of
// tape that turns, and the transmitter humming to itself at the back.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 3.7f, kStudU = 4.0f, kStudB = 6.4f, kPassU = 2.35f, kCtrlB = 10.9f, kLiveB = 17.8f, kTapeB = 21.4f;
const Vec3 kFoamGrey(.13f, .13f, .15f), kTealR(.08f, .26f, .28f), kRusset(.44f, .16f, .07f), kBirch(.52f, .37f, .21f), kOat(.60f, .55f, .44f);
const Vec3 kDesk(6.9f, kFoot, 3.2f);

void foamWall(VenueHouse& w, const Face& f, float a, float b, float y0, float y1, const Vec3& col) {   // wedges, turned every other one
    const float x0 = std::min(a, b), x1 = std::max(a, b), s = .46f;
    const int nx = std::max(1, (int)((x1 - x0) / s)), ny = std::max(1, (int)((y1 - y0) / s));
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    const float sx = (x1 - x0) / (float)nx, sy = (y1 - y0) / (float)ny;
    for (int i = 0; i < nx; ++i) for (int k = 0; k < ny; ++k) {
        const Vec3 c = f.at(x0 + sx * ((float)i + .5f), y0 + sy * ((float)k + .5f), .02f);
        const bool across = (i + k) & 1;
        const Vec3 u = across ? f.r * (.5f * sx - .008f) : kUp * (.5f * sy - .008f), v = across ? kUp * (.5f * sy - .008f) : f.r * (.5f * sx - .008f);
        for (int t = 0; t < 2; ++t) {
            const Vec3 p = c + v * (-1.0f + (float)t), q = c + v * (float)t, top = (p + q) * .5f + f.n * .09f, n = normalize(f.n + v * 2.0f);
            facing(m, n, top - u, top + u, q + u, q - u, col * 1.12f);
            facing(m, normalize(f.n - v * 2.0f), top - u, top + u, p + u, p - u, col * .8f);
        }
    }
}
void micArm(NyPart& q, const Vec3& foot, const Vec3& to, const Vec3& side) {        // sprung arm, foam ball
    const Vec3 e = lerp(foot, to, .45f) + kUp * .34f, m = to + kUp * .04f;
    rod(q.of(K::Metal), foot, foot + kUp * .06f, .035f, .03f, kSteelDark, 9);
    for (float s : { -.014f, .014f }) {
        beam(q.of(K::Brushed), foot + side * s + kUp * .05f, e + side * s, .007f, kSteel);
        beam(q.of(K::Brushed), e + side * s, m + side * s, .007f, kSteel);
    }
    ball(q.of(K::Metal), e, Vec3(.022f, .022f, .022f), kSteelDark, 4, 7);
    rod(q.of(K::Chrome), m + kUp * .02f, m - kUp * .10f, .026f, .026f, kChrome, 9);
    ball(q.of(K::Plaster), m - kUp * .13f, Vec3(.05f, .055f, .05f), kRusset * 1.4f, 5, 9);
}
void headphones(NyPart& q, const Vec3& o, const Vec3& r) {
    for (float e : { -.075f, .075f })
        rod(q.of(K::Moulded), o + r * (e - .014f) + kUp * .04f, o + r * (e + .014f) + kUp * .04f, .04f, .04f, kBlack * 1.8f, 9);
    for (int i = 0; i < 7; ++i) {
        const float a = PI * (float)i / 7, b = PI * (float)(i + 1) / 7;
        beam(q.of(K::Metal), o + r * (.075f * std::cos(a)) + kUp * (.06f + .09f * std::sin(a)),
             o + r * (.075f * std::cos(b)) + kUp * (.06f + .09f * std::sin(b)), .007f, kChrome);
    }
}
// A sloping desk of faders: f looks at who stands before it, the player sits at d < 0.
void mixer(VenueHouse& w, const Face& f, float half, int strips, uint32_t seed) {
    NyPart& q = w.thing(f);
    crate(q.of(K::Wood), f, -half - .06f, half + .06f, 0, .70f, -.55f, .28f, kBirch, kNoFoot);
    const Vec3 n = normalize(kUp - f.n * .28f), up = normalize(f.n + kUp * .28f), o = f.at(0, .74f, -.56f);
    block(q.of(K::Metal), o + up * .44f, f.r * half, n * .03f, up * .44f, kFoamGrey * 1.6f);
    Dice g(seed);
    const float s = 2 * half / (float)strips;
    for (int i = 0; i < strips; ++i) {
        const Vec3 b = o + f.r * (-half + s * ((float)i + .5f)) + n * .031f;
        block(q.of(K::Moulded), b + up * .20f, f.r * .004f, n * .002f, up * .14f, kBlack * .6f);
        block(q.of(K::Plaster), b + up * g.in(.09f, .31f) + n * .012f, f.r * std::min(.018f, .35f * s), n * .010f, up * .026f,
              i % 5 == 0 ? kRed : kOat);
        for (int k = 0; k < 4; ++k)
            rod(q.of(K::Plaster), b + up * (.44f + .085f * (float)k), b + up * (.44f + .085f * (float)k) + n * .022f, .014f, .012f,
                k == 0   ? kRusset * 1.5f
                : k == 1 ? kTealR * 2.4f
                         : kOat,
                7);
        rod(q.glow, b + up * .385f, b + up * .385f + n * .008f, .008f, .008f, g.chance(.6f) ? kNeonGreen : kNeonRed, 5);
    }
    solidOn(w.s, f, -half - .06f, half + .06f, 0, 1.0f, -.55f, .32f);
}
void rack(VenueHouse& w, const Face& f, float x, int units, uint32_t seed) {        // nineteen inches of somebody's pride
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    const float high = .2f + .16f * (float)units;
    crate(q.of(K::Metal), f, x - .30f, x + .30f, 0, high, 0, .55f, kFoamGrey * 1.2f, kNoFoot);
    Dice g(seed);
    for (int i = 0; i < units; ++i) {
        const float y = .10f + .16f * (float)i;
        bar(q.of(K::Metal), f, x - .27f, x + .27f, y + .008f, y + .152f, .55f, .562f,
            i % 3 == 0   ? kSteel * .8f
            : i % 3 == 1 ? kFoamGrey * 2.2f
                         : kBirch * .8f,
            0);
        const Face p = shifted(f, 0, .562f);
        if (i % 3 == 0)
            for (int k = 0; k < 5; ++k)
                rod(q.of(K::Metal), p.at(x - .20f + .10f * (float)k, y + .08f, 0), p.at(x - .20f + .10f * (float)k, y + .08f, .02f), .022f, .019f,
                    kBlack * 1.6f, 8);
        else if (i % 3 == 1)
            for (int k = 0; k < 8; ++k)
                panel(q.glow, p, x - .22f + .056f * (float)k, x - .19f + .056f * (float)k, y + .06f, y + .06f + g.in(.015f, .07f), .004f,
                      k > 5 ? kNeonGold : kNeonGreen * .8f);
        else
            for (int k = 0; k < 6; ++k)
                rod(q.of(K::Plaster), p.at(x - .21f + .084f * (float)k, y + .08f, 0), p.at(x - .21f + .084f * (float)k, y + .08f, .012f), .016f,
                    .016f, k & 1 ? kRusset * 1.4f : kBlack, 7);
    }
    solidOn(w.s, f, x - .30f, x + .30f, 0, high, 0, .57f, Surface::Metal);
}
void onAirBox(VenueHouse& w, const Face& f, float x, float y) {
    crate(w.h.things.at(f.at(x, 0, 0)).of(K::Metal), f, x - .42f, x + .42f, y, y + .28f, 0, .09f, kFoamGrey * 1.5f, 0);
}
void recordShelf(VenueHouse& w, const Face& f, float a, float b, int rows, uint32_t seed) {
    const float x0 = std::min(a, b), x1 = std::max(a, b);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Dice g(seed);
    static const Vec3 back[8] = { { .60f, .12f, .08f }, { .10f, .22f, .42f }, { .66f, .60f, .46f }, { .12f, .32f, .22f },
                                  { .62f, .42f, .08f }, { .10f, .10f, .11f }, { .46f, .18f, .36f }, { .30f, .44f, .48f } };
    for (int k = 0; k <= rows; ++k) crate(q.of(K::Wood), f, x0, x1, .08f + .38f * (float)k, .11f + .38f * (float)k, 0, .36f, kBirch, 0);
    const float bay = (x1 - x0) / (float)std::max(1, (int)std::lround((x1 - x0) / .8f));
    for (float x = x0; x <= x1 + .01f; x += bay)
        crate(q.of(K::Wood), f, x - .015f, x + .015f, 0, .11f + .38f * (float)rows, 0, .37f, kBirch * .9f, kNoFoot);
    for (int k = 0; k < rows; ++k)
        for (float x = x0 + .03f; x < x1 - .10f;) {
            const float t = g.in(.02f, .07f), post_ = x0 + bay * std::floor((x + t + .022f - x0) / bay);
            if (post_ > x - .022f) {
                x = post_ + .023f;
                continue;
            }
            crate(q.of(K::Plaster), f, x, x + t, .11f + .38f * (float)k, .11f + .38f * (float)k + g.in(.29f, .32f), .03f, g.in(.30f, .34f),
                  back[g.n(8)]);
            x += t + (g.chance(.06f) ? .08f : .004f);
        }
    solidOn(w.s, f, x0, x1, 0, .11f + .38f * (float)rows, 0, .38f);
}
void lobby(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), b = w.wallOf(room, 2);
    const Face d = w.stand(1.15f, kFoot, 4.9f, kToFront);
    buffet(w, d, -.75f, .75f, 1.05f, .5f, K::Wood, kBirch, kTealR, 3);
    w.person(d, 0, -.8f, Act::Work, "answering every phone at once");
    serve(w, d, .3f, .75f, NyUse::Work, kGuide, "Show the choir up to the microphones");
    bankette(w, shifted(l, w.x(room, 3, 2.35f), .05f), -.9f, .9f, kRusset, .95f);
    w.person(shifted(l, w.x(room, 3, 2.35f), .05f), -.4f, .3f, Act::Sit, "a guest with his notes upside down");
    for (int i = 0; i < 3; ++i) {
        const Vec3 c = l.at(w.x(room, 3, 1.7f + .75f * (float)i), 2.1f, .02f);
        rod(w.of3(c, K::Moulded), c, c + l.n * .012f, .27f, .27f, i == 1 ? Vec3(.62f, .46f, .14f) : kBlack * 1.4f, 22);
        rod(w.of3(c, K::Plaster), c + l.n * .012f, c + l.n * .018f, .09f, .09f, i ? kRusset * 1.4f : kTealR * 2, 14);
    }
    signOver(w, b, w.x(room, 2, 2.9f), 2.62f, .13f, "THIS WAY QUIETLY", kFoamGrey, kNeonGold, true);
    for (float v : { 2.2f, 4.9f }) globe(w, 2.1f, kHigh, v, .15f, 60, .5f);
}
void studio(VenueHouse& w, int room) {
    const Face r = w.wallOf(room, 1), a = w.wallOf(room, 0);
    const Vec3 o = w.h.at(kDesk.x, kFoot, kDesk.z);
    NyPart& q = w.h.things.at(o);
    lathe(q.of(K::Wood), o,
          { { .35f, 0 }, { .30f, .10f }, { .16f, .16f }, { .16f, .68f }, { 1.12f, .72f }, { 1.15f, .74f }, { 1.15f, .78f }, { 0, .78f } }, kBirch,
          24);
    rod(q.of(K::Plaster), o + kUp * .781f, o + kUp * .786f, .82f, .82f, kTealR * 1.3f, 24);
    w.s.solid(kDesk.x - 1.05f, kDesk.x + 1.05f, kFoot, kFoot + .78f, kDesk.z - .6f, kDesk.z + .6f);
    w.s.solid(kDesk.x - .6f, kDesk.x + .6f, kFoot, kFoot + .78f, kDesk.z - 1.05f, kDesk.z + 1.05f);
    for (int i = 0; i < 4; ++i) {                                  // four mouths, four arms, four pairs of ears
        const float t = HALF_PI * (float)i + .785f;
        const Vec3 d = w.s.plan.r * std::cos(t) + w.s.plan.in * std::sin(t), s = cross(kUp, d);
        micArm(q, o + d * .55f + s * .35f + kUp * .78f, o + d * .80f + kUp * 1.22f, s);
        headphones(q, o + d * .85f - s * .30f + kUp * .78f, s);
        for (int k = 0; k < 3; ++k) {
            const Face p{ o + d * (.92f - .01f * (float)k) + s * (.03f * (float)k) + kUp * (.788f + .002f * (float)k), s, d, 0 };
            facing(q.of(K::Plaster), kUp, p.at(-.10f, 0, -.14f), p.at(.10f, 0, -.14f), p.at(.10f, 0, .14f), p.at(-.10f, 0, .14f),
                   kPaper * (1 - .06f * (float)k));
        }
        if (i != 1) mugAt(q.of(K::Plaster), o + d * .72f + s * .22f + kUp * .786f, i ? kRusset * 1.4f : kTealR * 2);
        const Vec3 at = o + d * 1.55f;
        const Face c{ at, s, d * -1.0f, 0 };
        chair(q, c, Seat::Shell, i & 1 ? kRusset * 1.3f : kTealR * 2);
        w.person(c, 0, .02f, Act::Sit,
                 i == 0   ? "on the air, reading the ferry times"
                 : i == 1 ? "waiting for the red light"
                 : i == 2 ? "disagreeing about the mayor"
                          : "a poet, twelve minutes over");
    }
    foamWall(w, r, w.x(room, 1, 6.3f), w.x(room, 1, .9f), .7f, 2.8f, kFoamGrey * 1.6f);
    foamWall(w, a, w.x(room, 0, 9.5f), w.x(room, 0, 8.95f), .7f, 2.8f, kTealR * 1.2f);
    onAirBox(w, w.wallOf(room, 2), w.x(room, 2, 6.85f), 2.75f);
    for (int i = 0; i < 2; ++i) spotlight(w, w.h.at(5.0f + 3.6f * (float)i, kHigh - .15f, 1.4f), o + kUp * .8f, kWarm, .6f);
    pendant(w.h, w.h.at(kDesk.x, kHigh, kDesk.z), 1.0f, .5f, nya::Light::Rings, 95);
    w.h.lamp(w.h.at(8.8f, 2.8f, 5.4f), 35, 5);
    look(w, w.stand(4.6f, kFoot, 4.4f, kToRight), 0, .35f, "Say hello to the city. No, off the desk");
}
void control(VenueHouse& w, int room) {
    const Face r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    const Face f = w.stand(6.1f, kFoot, 7.85f, kToFront);           // the desk looks through glass at the studio
    mixer(w, f, 1.5f, 26, 77);
    for (float x : { -.75f, .75f }) deskChair(w, turnedBack(shifted(f, x, -1.25f)), kBlack * 2);
    w.person(shifted(f, -.75f, -1.25f), 0, 0, Act::Sit, "one finger on a fader, counting down");
    w.person(shifted(f, .75f, -1.25f), 0, 0, Act::Sit, "eating a sandwich between two songs");
    for (float e : { -1.0f, 1.0f }) {
        const Face s = shifted(f, 1.15f * e, .22f);
        crate(w.thing(f).of(K::SignBoard), turnedBack(s), -.16f, .16f, 1.12f, 1.62f, -.14f, .14f, kBlack * 1.5f, 0);
        for (int k = 0; k < 2; ++k)
            rod(w.thing(f).of(K::Plaster), s.at(0, k ? 1.48f : 1.28f, -.14f), s.at(0, k ? 1.48f : 1.28f, -.152f), k ? .045f : .10f, k ? .045f : .10f,
                kOat * .5f, 12);
    }
    for (int i = 0; i < 3; ++i) rack(w, shifted(r, 0, .05f), w.x(room, 1, 8.0f + .64f * (float)i), 11 - i, 80u + (uint32_t)i);
    const Face t = shifted(b, w.x(room, 2, 5.4f), .68f);          // two turntables and a case of what is next (they turn: moves)
    buffet(w, t, -1.3f, 1.3f, .92f, .62f, K::Wood, kBirch, kFoamGrey, 4);
    for (float x : { -.75f, .15f }) {
        crate(w.thing(t).of(K::Metal), t, x - .24f, x + .24f, .92f, 1.0f, -.50f, -.06f, kSteelDark * 1.4f, 0);
        beam(w.thing(t).of(K::Chrome), t.at(x + .19f, 1.05f, -.42f), t.at(x + .11f, 1.03f, -.20f), .008f, kChrome);
        rod(w.thing(t).of(K::Chrome), t.at(x + .19f, 1.0f, -.42f), t.at(x + .19f, 1.06f, -.42f), .025f, .025f, kChrome, 8);
    }
    for (int i = 0; i < 12; ++i)
        crate(w.thing(t).of(K::Plaster), t, .62f + .045f * (float)i, .65f + .045f * (float)i, .92f, 1.22f, -.46f, -.14f,
              i % 4 == 0   ? kRusset * 1.4f
              : i % 4 == 1 ? kOat
              : i % 4 == 2 ? kTealR * 2
                           : kBlack * 2,
              kNoFoot);
    w.person(t, -.3f, .75f, Act::Work, "cueing up the next one with a fingertip", true);
    serve(w, t, .6f, .75f, NyUse::Work, kFinds, "Find the record that was here a minute ago");
    foamWall(w, r, w.x(room, 1, 10.7f), w.x(room, 1, 6.95f), 2.1f, 3.4f, kRusset * .8f);
    clockOn(w, b, w.x(room, 2, 7.4f), 2.5f, .26f);
    w.h.lamp(w.h.at(6.0f, 3.0f, 9.0f), 50, 7);
    w.h.lamp(w.h.at(8.4f, 2.6f, 7.6f), 28, 4.5f, kCool);
    globe(w, 4.0f, kHigh, 9.6f, .13f, 40, .4f);
}
void live(VenueHouse& w, int room) {                               // the room for bands: birch, baffles, everything a wedding needs
    const Face r = w.wallOf(room, 1), b = w.wallOf(room, 2), l = w.wallOf(room, 3);
    rug(w, 4.0f, 8.4f, 12.8f, 16.6f, kFoot, kRusset * .8f, kOat);
    piano(w, w.stand(4.3f, kFoot, 16.0f, kToRight), true);
    drums(w, w.stand(8.1f, kFoot, 16.2f, kToFront), kRusset * 1.6f);
    doubleBass(w, w.stand(6.3f, kFoot, 16.7f, kToFront));
    saxophone(w, w.stand(8.6f, kFoot, 13.3f, kToLeft));
    for (int i = 0; i < 3; ++i) microphone(w, w.stand(5.2f + 1.1f * (float)i, kFoot, 13.4f + .3f * (float)(i % 2), kToFront), 1.35f + .1f * (float)i);
    w.person(5.2f, kFoot, 13.95f, kToFront, Act::Dance, "singing with a hand over one ear");
    w.person(7.4f, kFoot, 13.95f, kToFront, Act::Dance, "singing the low part");
    w.person(8.1f, kFoot, 16.95f, kToFront, Act::Sit, "counting four with the sticks");
    w.person(6.3f, kFoot, 17.15f, kToFront, Act::Work, "walking up and down a double bass");
    foamWall(w, r, w.x(room, 1, 17.7f), w.x(room, 1, 11.4f), .5f, 3.2f, kTealR);
    foamWall(w, b, w.x(room, 2, 4.6f), w.x(room, 2, 9.5f), .5f, 3.2f, kFoamGrey * 1.5f);
    for (int i = 0; i < 4; ++i) {
        const Face f = shifted(l, w.x(room, 3, 12.6f + 1.25f * (float)i), .02f);
        for (int k = 0; k < 9; ++k)
            crate(w.thing(f).of(K::Wood), f, -.50f + .115f * (float)k, -.43f + .115f * (float)k, .4f, 3.1f, 0, .06f + .05f * (float)((k * 5 + i) % 4),
                  kBirch * (1 - .06f * (float)(k % 3)), 0);
    }
    for (float v : { 13.0f, 16.2f }) for (float u : { 4.6f, 7.8f }) { downlight(w, u, kHigh, v, 58, kWarm); }
    onAirBox(w, w.wallOf(room, 0), w.x(room, 0, 6.3f), 3.0f);
    look(w, w.stand(6.3f, kFoot, 12.2f, kToBack), 0, 0, "Everything is in tune except the piano stool");
}
void tapeRoom(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), a = w.wallOf(room, 0), r = w.wallOf(room, 1);
    {   // four machines side by side along the back, eight reels (moves), little needles
        const Face f = shifted(b, 0, .05f);
        for (int i = 0; i < 6; ++i) {
            const float x = w.x(room, 2, 4.02f + .92f * (float)i);
            NyPart& q = w.h.things.at(f.at(x, 0, 0));
            crate(q.of(K::Metal), f, x - .44f, x + .44f, 0, 2.15f, 0, .30f, kFoamGrey * 1.7f, kNoFoot);
            bar(q.of(K::Brushed), f, x - .40f, x + .40f, .62f, 2.05f, .30f, .312f, kSteel * .85f, 0);
            for (float y : { .44f, .52f })
                for (int k = 0; k < 6; ++k)
                    panel(q.glow, f, x - .32f + .11f * (float)k, x - .25f + .11f * (float)k, y, y + .03f, .305f,
                          (k + i) % 4 == 0 ? kNeonRed * .7f : kNeonGold * .7f);
            for (float e : { -.12f, 0.0f, .12f }) rod(q.of(K::Chrome), f.at(x + e, 1.30f, .312f), f.at(x + e, 1.30f, .35f), .02f, .02f, kChrome, 8);
            solidOn(w.s, f, x - .44f, x + .44f, 0, 2.15f, 0, .32f, Surface::Metal);
        }
        w.person(f, w.x(room, 2, 5.8f), 1.05f, Act::Work, "threading a tape by feel", true);
        w.person(f, w.x(room, 2, 8.0f), 1.05f, Act::Look, "listening for a hum", true);
    }
    recordShelf(w, shifted(a, 0, .05f), w.x(room, 0, 9.4f), w.x(room, 0, 4.0f), 6, 21);
    recordShelf(w, shifted(r, 0, .05f), w.x(room, 1, 20.6f), w.x(room, 1, 18.7f), 6, 22);
    look(w, shifted(a, w.x(room, 0, 6.6f)), 0, 1.0f, "Every song since the tall ships, by colour of sleeve");
    tubes(w, 6.4f, kHigh, 19.5f, 3.0f, true, 85);
}
void transmitter(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), r = w.wallOf(room, 1);
    for (int i = 0; i < 5; ++i) {                                  // tall grey doors with valves glowing behind a grille
        const Face f = shifted(b, w.x(room, 2, 4.0f + 1.15f * (float)i), .05f);
        NyPart& q = w.thing(f);
        crate(q.of(K::Metal), f, -.55f, .55f, 0, 2.6f, 0, .85f, kTealR * 1.5f, kNoFoot);
        panel(q.of(K::Moulded), f, -.40f, .40f, 1.05f, 1.75f, .855f, kBlack * .8f);
        for (int k = 0; k < 3; ++k) {
            const Vec3 p = f.at(-.25f + .25f * (float)k, 1.12f, .88f);
            lathe(q.glow, p, { { .05f, 0 }, { .07f, .10f }, { .07f, .30f }, { .03f, .40f } },
                  Vec3(1.0f, .45f, .12f) * (.8f + .1f * (float)((i + k) % 3)), 9);
        }
        for (int k = 0; k < 7; ++k)
            beam(q.of(K::Brushed), f.at(-.36f + .12f * (float)k, 1.05f, .97f), f.at(-.36f + .12f * (float)k, 1.75f, .97f), .008f, kSteel);
        for (float y : { 1.05f, 1.75f }) crate(q.of(K::Brushed), f, -.42f, .42f, y - .02f, y + .02f, .85f, .98f, kSteel, 0);
        gauge(q, f, -.25f, 2.1f, .86f, .12f); gauge(q, f, .20f, 2.1f, .86f, .12f);
        solidOn(w.s, f, -.55f, .55f, 0, 2.6f, 0, .98f, Surface::Metal);
    }
    pipeRun(w, { w.h.at(4.0f, 2.8f, 25.1f), w.h.at(4.0f, 3.4f, 25.1f), w.h.at(8.6f, 3.4f, 25.1f), w.h.at(8.6f, 3.4f, 22.4f) }, .07f, kBrass);
    const Face d = shifted(r, w.x(room, 1, 22.9f), .75f);
    desk(w, d, 1.3f, Desk::Steel, false);
    w.person(6.2f, kFoot, 23.6f, kToBack, Act::Work, "tapping a dial that is always right");
    w.person(4.6f, kFoot, 22.6f, kToRight, Act::Look, "warming his hands on the signal");
    w.h.lamp(w.h.at(6.0f, 1.9f, 23.6f), 45, 6, Vec3(1.0f, .6f, .3f));
    dish(w, 5.2f, kHigh, 22.8f, 60, kTealR, .7f);
}
void passage(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3);
    for (int i = 0; i < 8; ++i)
        painting(w.h, l, w.x(room, 3, 7.7f + 2.1f * (float)i), 1.35f, .8f, 1.0f,
                 i % 3 == 0   ? Picture::Portrait
                 : i % 3 == 1 ? Picture::Bars
                              : Picture::Discs,
                 kBirch);
    for (float v : { 8.4f, 12.6f, 16.8f, 21.0f, 24.8f }) globe(w, 1.35f, kHigh - .4f, v, .12f, 42, .25f);
    for (float v : { 9.6f, 14.8f }) onAirBox(w, w.wallOf(room, 1), w.x(room, 1, v), 2.55f);
    const Face p = shifted(l, w.x(room, 3, 24.6f), .05f);          // the machine that prints the news of the world by itself
    crate(w.thing(p).of(K::Metal), p, -.35f, .35f, 0, .85f, 0, .48f, kFoamGrey * 1.6f, kNoFoot);
    crate(w.thing(p).of(K::Metal), p, -.32f, .32f, .85f, 1.08f, .02f, .30f, kFoamGrey * 2, 0);
    solidOn(w.s, p, -.35f, .35f, 0, 1.08f, 0, .5f, Surface::Metal);
    w.person(1.5f, kFoot, 23.4f, kToBack, Act::Look, "tearing off the news");
    w.person(1.4f, kFoot, 14.0f, kToFront, Act::Stand, "waiting for the light to go out");
}
}

void radio(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Radio, out, plan, 751, 20, 34);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 12.4f, .4f, D }, K::Brick, kBrickBuff * .9f, .9f);
    w.base(house, K::Stone, kTealR * 1.5f, 4.0f);
    Finish hall = finish(kOat, 1.1f, kBirch, Ground::Checks, kOat * 1.1f, kTealR * 1.6f);
    hall.dress.crown = .08f; hall.grain = .4f;
    Finish quiet = finish(kTealR * 1.3f, 0, kBirch, Ground::Carpet, kFoamGrey * 1.7f, kFoamGrey * 1.4f);
    quiet.dress.crown = 0; quiet.dress.trim = kBirch; quiet.ceiling = kFoamGrey * 1.8f;
    Finish birch = finish(kBirch * .9f, 0, kBirch, Ground::Boards, kBirch * 1.15f, kBirch);
    birch.dress.crown = 0; birch.dress.trim = kFoamGrey; birch.ceiling = kFoamGrey * 2; birch.grain = .12f;
    Finish plant = finish(kInstitute * .9f, 0, kSlate, Ground::Tiles, kConcrete, kConcrete * .85f);
    plant.dress.crown = 0; plant.grain = .5f;
    const int lob = w.space({ .4f, kStudU - .35f, kFoot, kHigh, .8f, kStudB }, hall, "Radio Ferry", .22f, .6f);
    const int stud = w.space({ kStudU, R, kFoot, kHigh, .8f, kStudB }, quiet, "Radio Ferry, on the air", .16f, .95f);
    const int pass = w.space({ .4f, kPassU, kFoot, kHigh, kStudB + .35f, D - .4f }, hall, "Radio Ferry passage", .17f, .7f);
    const int ctrl = w.space({ kPassU + .35f, R, kFoot, kHigh, kStudB + .35f, kCtrlB }, quiet, "Radio Ferry control", .13f, .95f);
    const int band = w.space({ kPassU + .35f, R, kFoot, kHigh, kCtrlB + .35f, kLiveB }, birch, "Radio Ferry live room", .17f, .9f);
    const int tape = w.space({ kPassU + .35f, R, kFoot, kHigh, kLiveB + .35f, kTapeB }, plant, "Radio Ferry tapes", .18f, .8f);
    const int mast = w.space({ kPassU + .35f, R, kFoot, kHigh, kTapeB + .35f, D - .4f }, plant, "Radio Ferry transmitter", .14f, .5f);
    w.entrance(house, lob, 0, 1.2f, 2.8f, 2.4f, kBirch);
    w.glass(stud, 0, 4.5f, 8.8f, .7f, 3.2f, 2, 1, kBirch);
    w.door(lob, 1, 5.0f, 6.1f, 2.2f, kBirch);
    w.door(lob, 2, .75f, 2.0f, 2.3f, kBirch);
    w.glass(stud, 2, 4.6f, 9.1f, 1.1f, 2.6f, 2, 1, kBirch);
    w.glass(ctrl, 2, 7.0f, 9.1f, 1.1f, 2.2f, 1, 1, kBirch);
    w.door(pass, 1, 9.0f, 10.2f, 2.2f, kBirch);
    w.door(pass, 1, 11.7f, 13.0f, 2.2f, kBirch);
    w.door(pass, 1, 18.7f, 19.9f, 2.2f, kBirch);
    w.door(pass, 1, 22.2f, 23.4f, 2.2f, kBirch);
    for (int k = 0; k < 2; ++k) w.windows(house, 0, .6f, W - .6f, 4, 1.35f, 5.2f + 3.4f * (float)k, 7.5f + 3.4f * (float)k, 2, 2, kPaper, kLimeDark);
    w.raise();

    // ---- the front, and on its roof a mast with rings of red
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(5, 0, 0));
    course(w, o, 0, W, 4.0f, .3f, .25f, kLimeDark);
    course(w, o, 0, W, 11.6f, .5f, .45f, kLimeDark);
    neon(s, o, .5f * W, 3.42f, .40f, "RADIO FERRY", .06f, kNeonGold);
    written(s.of(K::Plaster), o, 6.6f, .34f, .16f, 4.0f, "WE CAN SEE YOU TOO", .02f, kOat);
    blade(w, o, .7f, 5.2f, 10.6f, 1.25f, "ON AIR", kFoamGrey * 1.5f, kNeonRed);
    w.s.lamp(o.at(2.0f, 2.8f, .9f), 60, 7);
    {
        const Vec3 f = w.h.at(5.0f, 12.4f, 12.0f);
        Mesh& m = s.of(K::Metal);
        Vec3 leg[3], top = f + kUp * 15.0f;
        for (int i = 0; i < 3; ++i) {
            const float a = 2.09f * (float)i;
            leg[i] = f + Vec3(1.3f * std::cos(a), 0, 1.3f * std::sin(a));
            beam(m, leg[i], top + (leg[i] - f) * .08f, .05f, kRed * 1.1f);
        }
        for (int k = 1; k < 9; ++k) {
            const float t = (float)k / 9;
            for (int i = 0; i < 3; ++i) {
                const int j = (i + 1) % 3;
                auto at = [&](int e, float h) { return lerp(leg[e], top + (leg[e] - f) * .08f, h); };
                beam(m, at(i, t), at(j, t), .025f, k & 1 ? kPaper : kRed);
                beam(m, at(i, t - .111f), at(j, t), .018f, k & 1 ? kPaper : kRed);
            }
        }
        rod(m, top, top + kUp * 2.6f, .045f, .02f, kPaper, 8);
    }
    for (int i = 0; i < 3; ++i)
        w.person(o, 4.9f + 1.5f * (float)i, 1.0f, Act::Look,
                 i == 1 ? "waving at the announcer"
                 : i    ? "reading his lips"
                        : "making a face at the poet",
                 true);

    lobby(w, lob); studio(w, stud); control(w, ctrl); live(w, band); tapeRoom(w, tape); transmitter(w, mast); passage(w, pass);
    w.label("Radio Ferry", .5f * W, 14);
}

void radioMoves(VenueMoves& m) {
    int reel, disc, needle, onAir, sheet, blink, tick;
    {
        NyPart q;                                                  // a reel, its face to the front: a rim, three holes, brown tape
        rod(q.of(K::Plaster), Vec3(0, 0, .012f), Vec3(0, 0, -.004f), .78f, .78f, Vec3(.12f, .06f, .035f), 20);
        for (float z : { -.012f, .016f })
            for (int i = 0; i < 20; ++i) {
                const float a = TWO_PI * (float)i / 20, b = TWO_PI * (float)(i + 1) / 20;
                const Vec3 d(std::cos(a), std::sin(a), 0), e(std::cos(b), std::sin(b), 0), c(0, 0, z);
                facing(q.of(K::Chrome), Vec3(0, 0, -1), c + d * .84f, c + e * .84f, c + e, c + d, kChrome);
            }
        for (int i = 0; i < 3; ++i) {
            const float a = 2.09f * (float)i;
            beam(q.of(K::Chrome), Vec3(0, 0, -.02f), Vec3(.9f * std::cos(a), .9f * std::sin(a), -.02f), .075f, kChrome * 1.05f);
        }
        rod(q.of(K::Metal), Vec3(0, 0, .0f), Vec3(0, 0, -.12f), .2f, .16f, kSteelDark, 9);
        reel = m.add(std::move(q), 20);
    }
    {
        NyPart q;
        rod(q.of(K::Moulded), Vec3(), Vec3(0, .006f, 0), .15f, .15f, kBlack * 1.3f, 20);
        rod(q.of(K::Plaster), Vec3(0, .006f, 0), Vec3(0, .009f, 0), .05f, .05f, kRusset * 1.6f, 12);
        facing(q.of(K::Plaster), kUp, Vec3(.012f, .011f, -.008f), Vec3(.044f, .011f, -.008f), Vec3(.044f, .011f, .008f), Vec3(.012f, .011f, .008f),
               kPaper);
        disc = m.add(std::move(q), 14);
    }
    {
        NyPart q;
        crate(q.of(K::Metal), { Vec3(), Vec3(-1, 0, 0), Vec3(0, 0, 1), 0 }, -.11f, .11f, -.01f, .12f, -.03f, -.012f, kSteelDark, 0);
        panel(q.glow, { Vec3(), Vec3(-1, 0, 0), Vec3(0, 0, 1), 0 }, -.10f, .10f, 0, .11f, -.010f, Vec3(.80f, .62f, .30f));
        tick = m.add(std::move(q), 14, true);
    }
    { NyPart q; beam(q.of(K::Moulded), Vec3(0, .012f, -.002f), Vec3(0, .095f, -.002f), .003f, kBlack); needle = m.add(std::move(q), 14); }
    {
        NyPart q;
        panel(q.glow, { Vec3(), Vec3(-1, 0, 0), Vec3(0, 0, 1), 0 }, -.39f, .39f, .02f, .26f, 0, kNeonRed * .75f);
        written(q.of(K::Paper), { Vec3(), Vec3(-1, 0, 0), Vec3(0, 0, 1), 0 }, 0, .07f, .14f, .7f, "ON AIR", .004f, kPaper);
        onAir = m.add(std::move(q), 30, true);
    }
    {
        NyPart q;
        for (int i = 0; i < 6; ++i) {
            const float y = -.10f * (float)i, z = .02f * (float)(i * i) * .35f;
            facing(q.of(K::Plaster), Vec3(0, .15f, 1), Vec3(-.14f, y, z), Vec3(.14f, y, z), Vec3(.14f, y - .10f, z + .02f),
                   Vec3(-.14f, y - .10f, z + .02f), i & 1 ? kPaper : kPaper * .93f);
            for (int k = 0; k < 2; ++k)
                facing(q.of(K::Plaster), Vec3(0, .15f, 1), Vec3(-.11f, y - .025f - .04f * (float)k, z + .008f + .006f * (float)k),
                       Vec3(.09f - .05f * (float)((i + k) % 3), y - .025f - .04f * (float)k, z + .008f + .006f * (float)k),
                       Vec3(.09f - .05f * (float)((i + k) % 3), y - .035f - .04f * (float)k, z + .010f + .006f * (float)k),
                       Vec3(-.11f, y - .035f - .04f * (float)k, z + .010f + .006f * (float)k), kSlate);
        }
        sheet = m.add(std::move(q), 14);
    }
    { NyPart q; ball(q.glow, Vec3(), Vec3(.16f, .20f, .16f), kNeonRed, 5, 9); blink = m.add(std::move(q), 78, true); }
    m.each([=](VenueNow& n) {
        if (std::fmod(n.t, 2.0f) < 1.0f) {
            n.at(blink, 5.0f, 30.1f, 12.0f);
            for (int i = 0; i < 3; ++i) {
                const float a = 2.09f * (float)i;
                n.at(blink, 5.0f + .75f * std::cos(a), 20.0f, 12.0f + .75f * std::sin(a), 0, .6f);
            }
        }
        // On the air for fifty seconds, music for ten: the boxes over the doors say so.
        const bool talk = std::fmod(n.t, 60.0f) < 50;
        const float face = -.095f;                                  // before each box
        if (talk) {
            n.at(onAir, 6.85f, kFoot + 2.76f, kStudB + face, PI);
            n.at(onAir, 6.3f, kFoot + 3.01f, kCtrlB + .35f - face, 0);
            for (float v : { 9.6f, 14.8f }) n.at(onAir, kPassU + face, kFoot + 2.56f, v, -HALF_PI);
        }
        for (int k = 0; k < 2; ++k)
            n.at(disc, 5.4f + (k ? -.15f : .75f) * -1.0f, kFoot + 1.0f, kCtrlB - .68f + .28f, (k == (int)whole(n.t / 60) % 2 ? 3.49f : 0.0f) * n.t);
        for (int i = 0; i < 6; ++i) {                              // the meters on the desk listen to a voice
            const float u = 5.2f + .36f * (float)i, voice = talk ? std::fabs(std::sin(7.1f * n.t + (float)(i / 2)) * std::sin(2.3f * n.t))
                                                                 : .55f + .4f * std::sin(9.4f * n.t) * std::sin(1.2f * n.t + (float)i);
            n.at(tick, u, kFoot + 1.04f, 7.62f);
            n.spun(needle, u, kFoot + 1.04f, 7.615f, 2, .8f - 1.5f * clampf(voice, 0, 1));
        }
        if (n.eye.z > 14)
            for (int i = 0; i < 12; ++i) {    // two to a machine: one gives what the other takes
                const float u = 4.02f + .92f * (float)(i / 2) + (i & 1 ? .19f : -.19f), full = frac(n.t / 400 + .17f * (float)(i / 2)), r = .165f;
                n.spun(reel, u, kFoot + 1.72f, kTapeB - .05f - .325f, 2, (i / 2) % 4 == 3 ? 0.0f : (i & 1 ? 1.4f + full : 2.4f - full) * n.t, 0, r);
            }
        n.at(sheet, .4f + .05f + .32f, kFoot + 1.02f - .10f * frac(whole(4 * n.t) / 24), 24.6f, HALF_PI);
    });
}

} } // namespace pm::nyven
