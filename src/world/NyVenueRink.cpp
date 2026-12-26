// NyVenueRink.cpp - Cold Feet: an ice rink in an old tram shed in Kings. Skates over the
// counter, chocolate behind glass, a sheet of ice with a mirror ball above it, and every
// four minutes the machine everybody has really come to see.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 8.8f, kFrontB = 9.0f, kHallA = 9.4f, kHallB = 43.0f, kGarA = 43.4f;
const float kIceU = 20.0f, kIceV = 28.0f, kIceX = 13.4f, kIceZ = 13.6f,
            kBend = 5.0f;    // the middle of the ice, its half sides, the bend of its corners
const float kGate = 1.0f, kBigGate = 1.8f;    // half widths: for people in front, for the machine behind
const Vec3 kIceCol(.52f, .62f, .68f), kNavy(.06f, .11f, .24f), kCherry(.60f, .07f, .09f), kMintR(.36f, .56f, .52f), kRubberF(.075f, .08f, .09f),
    kBoardW(.66f, .67f, .66f), kPine2(.52f, .37f, .20f);
const Vec3 kBallAt(kIceU, 7.35f, kIceV);

// A walk round a rectangle with round corners, from the middle of its back side, going to
// smaller u first. Gives the place and the way at a distance along it.
struct RoundWay {
    float hx, hz, r;
    float length() const { return 4 * (hx + hz - 2 * r) + TWO_PI * r; }
    Vec3 at(float d, Vec3& dir) const {
        const float sx = hx - r, sz = hz - r, q = HALF_PI * r;
        d = std::fmod(d, length());
        const float part[9] = { sx, q, 2 * sz, q, 2 * sx, q, 2 * sz, q, sx };
        const Vec3 from[9] = { { 0, 0, hz },   { -sx, 0, sz }, { -hx, 0, sz }, { -sx, 0, -sz }, { -sx, 0, -hz },
                               { sx, 0, -sz }, { hx, 0, -sz }, { sx, 0, sz },  { sx, 0, hz } };
        const Vec3 way[5] = { { -1, 0, 0 }, { 0, 0, -1 }, { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 } };
        for (int i = 0; i < 9; ++i) {
            if (d > part[i] && i < 8) { d -= part[i]; continue; }
            const Vec3 a = way[i / 2];
            if (i % 2 == 0) { dir = a; return Vec3(kIceU, 0, kIceV) + from[i] + a * d; }
            const Vec3 b = way[i / 2 + 1];                          // a bend: its centre is `from`, it comes in along a, goes out along b
            const float t = d / r;
            dir = a * std::cos(t) + b * std::sin(t);
            return Vec3(kIceU, 0, kIceV) + from[i] + (b * -std::cos(t) + a * std::sin(t)) * r;
        }
        return Vec3();
    }
};
const RoundWay kEdge{ kIceX, kIceZ, kBend },
    kLap[2] = { { kIceX - 1.55f, kIceZ - 1.55f, kBend - 1.2f }, { kIceX - 3.6f, kIceZ - 3.6f, kBend - 2.4f } };

void skate(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n, const Vec3& col, float s = 1) {        // one boot on its blade, toe along n
    Mesh& p = q.of(K::Plaster);
    blob(p, o + kUp * (.085f * s) + n * (.03f * s), r * (.042f * s), kUp * (.045f * s), n * (.125f * s), col, 5, 8);
    rod(p, o + kUp * (.09f * s) - n * (.05f * s), o + kUp * (.24f * s) - n * (.065f * s), .045f * s, .05f * s, col, 8);
    beam(q.of(K::Chrome), o + n * (.15f * s) + kUp * .008f, o - n * (.11f * s) + kUp * .008f, .005f, kChrome);
    for (float e : { -.07f, .08f }) beam(q.of(K::Chrome), o + n * (e * s) + kUp * .01f, o + n * (e * s) + kUp * (.05f * s), .006f, kChrome);
    for (int i = 0; i < 3; ++i)
        beam(p, o + r * (.028f * s) + n * ((.045f - .04f * (float)i) * s) + kUp * ((.13f + .035f * (float)i) * s),
             o - r * (.028f * s) + n * ((.045f - .04f * (float)i) * s) + kUp * ((.13f + .035f * (float)i) * s), .005f * s, kPaper);
}
void penguin(VenueHouse& w, float u, float v, float turn) {        // stands on the ice for beginners to hold on to
    const Face f = w.stand(u, kFoot + .015f, v, turn);
    Mesh& m = w.thing(f).of(K::Plaster);
    const size_t from = m.verts.size();
    blob(m, f.at(0, .38f, 0), f.r * .19f, kUp * .36f, f.n * .17f, kBlack * 1.7f, 8, 12);
    blob(m, f.at(0, .36f, .05f), f.r * .145f, kUp * .30f, f.n * .15f, kPaper, 7, 11);
    blob(m, f.at(0, .80f, 0), f.r * .125f, kUp * .125f, f.n * .12f, kBlack * 1.7f, 6, 10);
    smooth(m, from, .4f);
    lathe(m, f.at(0, .755f, .15f), { { .03f, 0 }, { .035f, .02f }, { 0, .05f } }, Vec3(.68f, .34f, .05f), 6);
    for (float e : { -1.0f, 1.0f }) {
        ball(m, f.at(.045f * e, .83f, .105f), Vec3(.022f, .026f, .022f), kPaper, 4, 7);
        ball(m, f.at(.045f * e, .83f, .125f), Vec3(.010f, .012f, .010f), kBlack, 3, 5);
        blob(m, f.at(.10f * e, .03f, .10f), f.r * .07f, kUp * .03f, f.n * .11f, Vec3(.68f, .34f, .05f), 4, 7);
        beam(w.thing(f).of(K::Metal), f.at(.17f * e, .55f, -.05f), f.at(.20f * e, .92f, -.20f), .014f, kCherry);
    }
    beam(w.thing(f).of(K::Metal), f.at(-.20f, .92f, -.20f), f.at(.20f, .92f, -.20f), .016f, kCherry);
    rod(m, f.at(0, .655f, 0), f.at(0, .70f, 0), .15f, .14f, kCherry, 11);
}
void foyer(VenueHouse& w, int room) {
    const Face r = w.wallOf(room, 1), l = w.wallOf(room, 3), b = w.wallOf(room, 2);
    const Face t = shifted(l, w.x(room, 3, 4.4f), 1.6f);           // hire: a long counter, behind it every size there is
    buffet(w, t, -2.6f, 2.6f, 1.05f, .55f, K::SignBoard, kNavy * 1.8f, kPine2, 6);
    till(w.thing(t), turnedBack(t), 1.6f, 1.05f, .28f);
    const Face s = shifted(l, w.x(room, 3, 4.4f), .05f);
    for (int k = 0; k < 6; ++k) crate(w.thing(s).of(K::Wood), s, -2.6f, 2.6f, .22f + .36f * (float)k, .25f + .36f * (float)k, 0, .34f, kPine2, 0);
    for (int i = 0; i <= 4; ++i)
        crate(w.thing(s).of(K::Wood), s, -2.62f + 1.30f * (float)i, -2.58f + 1.30f * (float)i, 0, 2.4f, 0, .35f, kPine2 * .85f, kNoFoot);
    Dice g(5);
    for (int k = 0; k < 6; ++k)
        for (int i = 0; i < 16; ++i) {
            if (g.chance(.18f)) continue;
            const float x = -2.42f + .325f * (float)i;
            for (float e : { -.052f, .052f })
                skate(w.h.things.at(s.at(x, 0, 0)), s.at(x + e, .25f + .36f * (float)k, .17f), s.r, s.n,
                      k < 2   ? kCherry
                      : k < 4 ? kNavy * 2
                              : kPaper,
                      .80f + .03f * (float)k);
        }
    solidOn(w.s, s, -2.6f, 2.6f, 0, 2.4f, 0, .36f);
    signOver(w, shifted(s, 0, .03f), 0, 2.66f, .20f, "SKATES  ALL SIZES  NO LEFTS WITHOUT RIGHTS", kNavy * 1.4f, kPaper);
    w.person(t, -.8f, -.8f, Act::Work, "guessing a size from across the room");
    w.person(t, 1.2f, -.8f, Act::Work, "sharpening one blade, watching the clock");
    w.person(t, -.4f, .85f, Act::Stand, "admitting to a bigger size", true);
    serve(w, t, 0, .85f, NyUse::Shop, 13, "Cold Feet Skate Hire");
    for (int i = 0; i < 3; ++i) {                                  // benches with boots under them and people wrestling laces
        const Face c = w.stand(7.8f + 3.6f * (float)i, kFoot, 5.0f, i % 2 ? kToFront : kToBack);
        bench(w, c, -1.4f, 1.4f, kMintR, true);
        for (int k = 0; k < 3; ++k) {
            const float x = -.95f + .8f * (float)k;
            for (float e : { -.06f, .06f }) skate(w.thing(c), c.at(x + e, 0, .62f + .04f * (float)k), c.r, c.n, k & 1 ? kNavy * 2 : kCherry);
        }
        w.person(c, -.7f, .26f, Act::Sit, i == 0 ? "lacing a boot with all her strength" : i == 1 ? "blowing on his fingers" : "deciding against it");
        if (i == 1) sit(w, c, .5f, .8f, "Pull. Harder. Now the other one");
    }
    lockers(w, shifted(r, 0, .05f), w.x(room, 1, 7.9f), 6, kNavy * 2.4f);
    board(w, b, w.x(room, 2, 5.6f), 1.4f, 2.6f, 1.2f, false);
    bill(w, b, w.x(room, 2, 9.0f), 1.45f, .8f, 1.1f, 31); bill(w, b, w.x(room, 2, 10.2f), 1.45f, .8f, 1.1f, 47);
    signOver(w, b, w.x(room, 2, 14.4f), 3.05f, .22f, "TO THE ICE", kNavy, kNeonCyan, true);
    for (float u : { 4.4f, 10.4f, 16.4f }) for (float v : { 2.8f, 6.8f }) dish(w, u, 4.2f, v, 85, kNavy * 1.6f, .8f);
    w.person(17.4f, kFoot, 3.4f, kToBack, Act::Stand, "counting children, starting again");
    extinguisher(w, r, w.x(room, 1, 1.6f));
}
void chocolate(VenueHouse& w, int room) {                          // the warm side of the glass
    const Face r = w.wallOf(room, 1);
    const Face c = shifted(r, w.x(room, 1, 4.6f), 1.5f);
    buffet(w, c, -2.3f, 2.3f, 1.05f, .6f, K::Wood, kPine2, kCherry * .9f, 5);
    w.person(c, 0, -.8f, Act::Work, "pouring chocolate from a great height");
    serve(w, c, -.6f, .85f, NyUse::Shop, 3, "The Warm Side");
    till(w.thing(c), turnedBack(c), 1.2f, 1.05f, .28f);
    for (int i = 0; i < 5; ++i) mugAt(w.thing(c).of(K::Stone), c.at(-1.9f + .2f * (float)i, 1.05f, -.3f), i & 1 ? kCherry : kMintR);
    for (int i = 0; i < 2; ++i) {
        const Vec3 u = c.at(.2f + .55f * (float)i, 1.05f, -.35f);
        lathe(w.of3(u, K::Metal), u,
              { { .16f, 0 }, { .16f, .06f }, { .14f, .10f }, { .17f, .42f }, { .10f, .52f }, { .02f, .55f }, { .02f, .60f }, { 0, .61f } },
              i ? kChrome : kBrass * 1.3f, 13);
        beam(w.of3(u, K::Chrome), u + c.n * .15f + kUp * .15f, u + c.n * .24f + kUp * .15f, .014f, kChrome);
    }
    const Face s = shifted(r, w.x(room, 1, 4.6f), .05f);
    for (int k = 0; k < 3; ++k) {
        crate(w.thing(s).of(K::Wood), s, -2.2f, 2.2f, 1.3f + .42f * (float)k, 1.33f + .42f * (float)k, 0, .26f, kPine2, 0);
        for (int i = 0; i < 14; ++i)
            if ((i * 5 + k) % 6)
                mugAt(w.thing(s).of(K::Stone), s.at(-2.0f + .305f * (float)i, 1.33f + .42f * (float)k, .13f),
                      (i + k) % 3 == 0   ? kCherry
                      : (i + k) % 3 == 1 ? kMintR
                                         : kPaper);
    }
    static const char* const doing[6] = { "both hands round the mug", "drawing on the steamed glass",   "waving at someone who has fallen over",
                                          "with cream on her nose",   "nursing a bruise and a biscuit", "telling it better than it was" };
    for (int i = 0; i < 6; ++i) {
        const Vec3 p = w.h.at(24.2f + 3.2f * (float)(i % 3), kFoot, 2.9f + 3.6f * (float)(i / 3));
        lathe(w.of3(p, K::Wood), p, { { .26f, 0 }, { .24f, .03f }, { .05f, .06f }, { .05f, .68f }, { .44f, .72f }, { .45f, .75f }, { 0, .75f } },
              kPine2 * 1.1f, 16);
        w.s.solid(24.2f + 3.2f * (float)(i % 3) - .32f, 24.2f + 3.2f * (float)(i % 3) + .32f, kFoot, kFoot + .75f,
                  2.9f + 3.6f * (float)(i / 3) - .32f, 2.9f + 3.6f * (float)(i / 3) + .32f);
        for (int k = 0; k < 3; ++k) {
            const float t = 2.09f * (float)k + .5f * (float)i;
            const Vec3 d = w.s.plan.r * std::cos(t) + w.s.plan.in * std::sin(t);
            const Face q{ p + d * .78f, cross(kUp, d), d * -1.0f, 0 };
            chair(w.h.things.at(p), q, Seat::Slat, k & 1 ? kMintR : kCherry);
            if (k == 0 || (k == 1 && i % 2)) w.person(q, 0, .02f, Act::Sit, doing[(i + 2 * k) % 6]);
            if (k < 2) mugAt(w.of3(p, K::Stone), p + d * .25f + kUp * .75f, k ? kPaper : kCherry);
        }
        pendant(w.h, w.h.at(24.2f + 3.2f * (float)(i % 3), 4.2f, 2.9f + 3.6f * (float)(i / 3)), 1.5f, .24f, nya::Light::Dish, i % 2 ? 0.0f : 62.0f);
    }
    look(w, w.stand(28.0f, kFoot, 8.2f, kToBack), 0, 0, "It looks easy from here");
}
void boards(VenueHouse& w) {
    // The wall round the ice: straight runs and bends out of one walk along the edge, gaps where the gates are.
    const float len = kEdge.length(), half = .5f * len;
    const int n = 96;
    for (int i = 0; i < n; ++i) {
        const float d0 = len * (float)i / n, d1 = len * (float)(i + 1) / n, mid = .5f * (d0 + d1);
        if (std::min(mid, len - mid) < kBigGate + .1f || std::fabs(mid - half) < kGate + .1f) continue;
        Vec3 t0, t1;
        const Vec3 a = kEdge.at(d0, t0), b = kEdge.at(d1, t1), n0(t0.z, 0, -t0.x), n1(t1.z, 0, -t1.x);
        const Vec3 A = w.h.at(a.x, kFoot, a.z), B = w.h.at(b.x, kFoot, b.z), na = w.s.plan.r * n0.x + w.s.plan.in * n0.z,
                   nb = w.s.plan.r * n1.x + w.s.plan.in * n1.z;
        NyPart& q = w.h.form(.5f * (a.x + b.x), .5f * (a.z + b.z));
        const Vec3 up = kUp;
        for (float s : { 1.0f, -1.0f }) {                          // both faces: a yellow foot, white boards, a rail
            const Vec3 pa = A + na * (.05f * s), pb = B + nb * (.05f * s), h = (na + nb) * s;
            facing(q.of(K::Plaster), h, pa, pb, pb + up * .20f, pa + up * .20f, Vec3(.66f, .50f, .06f));
            facing(q.of(K::Plaster), h, pa + up * .20f, pb + up * .20f, pb + up * 1.02f, pa + up * 1.02f,
                   (i / 6) % 4 == 1   ? kNavy * 2.2f
                   : (i / 6) % 4 == 3 ? kCherry
                                      : kBoardW);
            facing(q.of(K::Plaster), h, pa + na * (.02f * s) + up * 1.02f, pb + nb * (.02f * s) + up * 1.02f, pb + nb * (.02f * s) + up * 1.10f,
                   pa + na * (.02f * s) + up * 1.10f, kNavy * 2);
        }
        facing(q.of(K::Plaster), up, A + na * .07f + up * 1.10f, B + nb * .07f + up * 1.10f, B - nb * .07f + up * 1.10f, A - na * .07f + up * 1.10f,
               kNavy * 2.4f);
        const bool bend = std::fabs(t0.x * t1.x + t0.z * t1.z) < .9999f;
        if (bend)
            w.s.solid(std::min(a.x, b.x) - .05f, std::max(a.x, b.x) + .05f, kFoot, kFoot + 1.1f, std::min(a.z, b.z) - .05f,
                      std::max(a.z, b.z) + .05f);
    }
    const float sx = kIceX - kBend + .1f, sz = kIceZ - kBend + .1f, y1 = kFoot + 1.1f;
    for (float e : { -1.0f, 1.0f }) {
        w.s.solid(kIceU + e * kIceX - .06f, kIceU + e * kIceX + .06f, kFoot, y1, kIceV - sz, kIceV + sz);
        const float a = e < 0 ? kIceU - sx : kIceU, b = e < 0 ? kIceU : kIceU + sx;
        w.s.solid(e < 0 ? a : a + kGate, e < 0 ? b - kGate : b, kFoot, y1, kIceV - kIceZ - .06f, kIceV - kIceZ + .06f);
        w.s.solid(e < 0 ? a : a + kBigGate, e < 0 ? b - kBigGate : b, kFoot, y1, kIceV + kIceZ - .06f, kIceV + kIceZ + .06f);
    }
    // The ice, a fan of wedges; two circles and a line under it; scratches from a day's skating.
    for (int i = 0; i < 64; ++i) {
        Vec3 t;
        const Vec3 a = kEdge.at(len * (float)i / 64, t), b = kEdge.at(len * (float)(i + 1) / 64, t);
        tri(w.h.form(kIceU, kIceV).of(K::Stone), kUp, w.h.at(kIceU, kFoot + .012f, kIceV), w.h.at(a.x, kFoot + .012f, a.z),
            w.h.at(b.x, kFoot + .012f, b.z), kIceCol);
    }
    auto ring = [&](float u, float v, float r, float wide, float a0, float a1, int k, const Vec3& col, float y) {
        for (int i = 0; i < k; ++i) {
            const float t = a0 + (a1 - a0) * (float)i / (float)k, s = a0 + (a1 - a0) * (float)(i + 1) / (float)k;
            facing(w.h.form(u, v).of(K::Stone), kUp, w.h.at(u + r * std::cos(t), y, v + r * std::sin(t)),
                   w.h.at(u + r * std::cos(s), y, v + r * std::sin(s)), w.h.at(u + (r - wide) * std::cos(s), y, v + (r - wide) * std::sin(s)),
                   w.h.at(u + (r - wide) * std::cos(t), y, v + (r - wide) * std::sin(t)), col);
        }
    };
    ring(kIceU, kIceV, 3.2f, .12f, 0, TWO_PI, 32, kNavy * 3.5f, kFoot + .018f);
    ring(kIceU, kIceV, .35f, .34f, 0, TWO_PI, 12, kCherry * 1.1f, kFoot + .018f);
    Dice g(17);
    for (int i = 0; i < 70; ++i) {
        const float a = TWO_PI * g.in(0, 1);
        ring(kIceU + g.in(-8, 8), kIceV + g.in(-8, 8), g.in(.9f, 3.4f), .022f, a, a + g.in(.5f, 2.0f), 7, kIceCol * (i % 3 ? 1.12f : .90f),
             kFoot + .024f + .004f * (float)(i % 3));
    }
}
void hallOfIce(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2), a = w.wallOf(room, 0);
    boards(w);
    for (int k = 0; k < 3; ++k) {                                  // stands on the left: three steps up to the wall, two ways through them
        const float d1 = 3.9f - 1.25f * (float)k, h = .40f * (float)(k + 1);
        const float x0 = w.x(room, 3, 39.0f), x1 = w.x(room, 3, 14.6f), lo = std::min(x0, x1), hi = std::max(x0, x1);
        crate(w.h.form(2, 27).of(K::Wood), l, lo, hi, 0, h, d1 - 1.25f, d1, kPine2 * (.7f + .1f * (float)k), kNoFoot);
        solidOn(w.s, l, lo, hi, 0, h, k == 2 ? .05f : d1 - 1.25f, d1);
        for (int j = 0; j < 3; ++j) {
            const float c = lo + 4.0f + 8.2f * (float)j;
            crate(w.h.things.at(l.at(c, 0, 0)).of(K::Plaster), l, c - 3.2f, c + 3.2f, h + .36f, h + .42f, d1 - 1.0f, d1 - .62f,
                  j == 1 ? kCherry : kNavy * 2.2f, 0);
            for (float e : { -2.9f, 0.0f, 2.9f })
                crate(w.h.things.at(l.at(c, 0, 0)).of(K::Metal), l, c + e - .03f, c + e + .03f, h, h + .36f, d1 - .95f, d1 - .67f, kSteelDark,
                      kNoFoot);
            solidOn(w.s, l, c - 3.2f, c + 3.2f, h, h + .42f, d1 - 1.0f, d1 - .62f);
        }
        for (float s : { lo + 7.75f, lo + 15.95f }) {
            crate(w.h.things.at(l.at(s, 0, 0)).of(K::Wood), l, s - .5f, s + .5f, h - .40f, h - .20f, d1, d1 + .32f, kPine2 * 1.3f, kNoFoot);
            solidOn(w.s, l, s - .5f, s + .5f, h - .40f, h - .20f, d1, d1 + .32f);
        }
    }
    static const char* const fan[6] = { "holding five coats",       "filming the wrong child", "cold, loyal",
                                        "shouting bend your knees", "asleep under a hat",      "a judge of nothing, giving marks" };
    for (int i = 0; i < 6; ++i) {
        const int k = i % 3;
        const float c = std::min(w.x(room, 3, 39.0f), w.x(room, 3, 14.6f)) + 2.4f + 4.05f * (float)i;
        w.person(shifted(l, 0, 0, .40f * (float)(k + 1) - .02f), c, 3.9f - 1.25f * (float)k - .80f, Act::Sit, fan[i]);
    }
    for (int i = 0; i < 5; ++i) {
        const Vec3 p = l.at(w.x(room, 3, 15.4f + 5.4f * (float)i), 6.6f, .10f);
        facing(w.h.form(1, 14 + 5.4f * (float)i).of(K::Plaster), l.n, p - l.r * .9f, p + l.r * .9f, p + l.r * .9f - kUp * 2.4f,
               p - l.r * .9f - kUp * 2.4f, i & 1 ? kCherry : kNavy * 2);
        tri(w.h.form(1, 14 + 5.4f * (float)i).of(K::Plaster), l.n, p - l.r * .9f - kUp * 2.4f, p + l.r * .9f - kUp * 2.4f, p - kUp * 3.0f,
            i & 1 ? kCherry : kNavy * 2);
        static const char* const year[5] = { "SPINS", "WALTZ", "SPRINT", "PAIRS", "FALLS" };
        written(w.h.form(1, 14 + 5.4f * (float)i).of(K::Paper), l, w.x(room, 3, 15.4f + 5.4f * (float)i), 5.1f, .34f, 1.5f, year[i], .108f, kPaper);
    }
    static const char* const skater[9] = { "gliding backwards, apologising",
                                           "arms out like a scarecrow",
                                           "a girl turning on one toe",
                                           "holding hands, both blaming the other",
                                           "holding hands and laughing",
                                           "sitting down suddenly",
                                           "an old man, perfect, in a tie",
                                           "racing nobody",
                                           "following a penguin" };
    const float at[9][3] = { { 15.0f, 24.0f, 0 }, { 24.6f, 22.6f, 0 }, { kIceU, 28.4f, 0 }, { 16.8f, 33.0f, 0 }, { 17.7f, 33.2f, 0 },
                             { 25.4f, 31.6f, 0 }, { 14.4f, 29.4f, 0 }, { 22.4f, 34.6f, 0 }, { 25.6f, 26.4f, 0 } };
    for (int i = 0; i < 9; ++i)
        w.person(at[i][0], kFoot, at[i][1], (i % 4 == 0 ? kToRight : i % 4 == 1 ? kToFront : i % 4 == 2 ? kToLeft : kToBack), Act::Dance, skater[i]);
    penguin(w, 25.9f, 25.6f, kToLeft); penguin(w, 18.2f, 21.0f, kToFront); penguin(w, 13.6f, 32.0f, kToRight); penguin(w, 21.6f, 20.2f, kToFront);
    look(w, w.stand(kIceU, kFoot, 13.2f, kToBack), 0, 0, "One foot, then the other. Hold on to the penguin");
    serve(w, w.stand(17.4f, kFoot, 13.3f, kToFront), 0, 0, NyUse::Work, kGuide, "Teach a small boy to stop");
    w.person(22.6f, kFoot, 13.2f, kToBack, Act::Stand, "a marshal with a whistle he is saving");
    // The board over the ice: four faces; the time is the mover's. The mirror ball under it is too.
    const Face c = w.stand(kIceU, kFoot, kIceV, kToFront);
    crate(w.h.form(kIceU, kIceV).of(K::Enamel), c, -1.5f, 1.5f, 7.5f, 8.35f, -1.5f, 1.5f, kBlack * 1.6f, 0);
    for (float t : { kToFront, kToBack, kToLeft, kToRight }) {
        const Face f = w.stand(kIceU, kFoot, kIceV, t);
        neonBox(w.h.form(kIceU, kIceV), f, -1.44f, 1.44f, 7.56f, 8.29f, 1.51f, kNeonCyan, .014f);
        written(w.h.form(kIceU, kIceV).of(K::Paper), f, 0, 8.08f, .13f, 2.6f, "NEXT NEW ICE IN", 1.505f, kPaper);
    }
    for (int i = 0; i < 4; ++i) {
        const float t = HALF_PI * (float)i + .785f, u = kIceU + 5.5f * std::cos(t), v = kIceV + 5.5f * std::sin(t);
        static const Vec3 gel[4] = { kNeonPink, kNeonCyan, kNeonGold, kNeonBlue };
        spotlight(w, w.h.at(u, kHigh - 1.2f, v), w.h.at(kBallAt.x, kBallAt.y - .4f, kBallAt.z), gel[i], 1.2f);
    }
    for (float v : { 12.4f, 18.6f, 24.8f, 31.2f, 37.4f }) joist(w, .4f, v, 35.6f, v, kHigh, 1.0f, kMintR * .8f);
    for (float v : { 15.5f, 23.0f, 33.0f, 40.4f })
        for (float u : { 10.0f, 20.0f, 30.0f }) {
            if (u == 20.0f && v > 20 && v < 35) continue;
            dish(w, u, kHigh, v, 150, kNavy * 1.4f, 1.6f);
        }
    named(w.h.form(18, 43).of(K::Moulded), b, w.x(room, 2, 29.0f), 5.2f, .9f, 12.0f, "BEND YOUR KNEES", .03f, kNavy * 2);
    named(w.h.form(18, 43).of(K::Plaster), b, w.x(room, 2, 8.4f), 5.2f, .9f, 12.0f, "FALL WELL", .03f, kCherry);
    signOver(w, a, w.x(room, 0, 14.4f), 3.05f, .22f, "BOOTS OFF THIS WAY", kNavy, kPaper);
    clockOn(w, b, w.x(room, 2, kIceU), 4.6f, .55f);
    for (float v : { 17.0f, 28.0f, 39.0f }) speaker(w, shifted(r, 0, .05f), w.x(room, 1, v), 5.2f, .6f, 1.0f, .5f, 2);
    duct(w, w.h.at(34.6f, 7.4f, 10.6f), w.h.at(34.6f, 7.4f, 42.0f), .42f, kMintR);
    for (int i = 0; i < 3; ++i) {
        const Face f = shifted(r, w.x(room, 1, 18.0f + 9.0f * (float)i), .05f);
        bench(w, f, -1.3f, 1.3f, kMintR, false);
        if (i == 1) w.person(f, 0, .24f, Act::Sit, "out of breath, delighted");
    }
}
void garage(VenueHouse& w, int room) {                             // where the machine lives; a heap of today's snow beside it
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    const Vec3 o = w.h.at(15.6f, kFoot, 45.9f);
    Dice g(23);
    for (int i = 0; i < 16; ++i)
        blob(w.of3(o, K::Plaster), o + Vec3(g.in(-.8f, .8f), g.in(.05f, .45f), g.in(-.6f, .6f)), Vec3(.5f, 0, 0), Vec3(0, g.in(.2f, .35f), 0),
             Vec3(0, 0, .45f), kPaper * g.in(.95f, 1.1f), 5, 8);
    w.s.solid(14.6f, 16.6f, kFoot, kFoot + .6f, 45.2f, 46.7f, Surface::Default);
    cabinets(w, shifted(r, 0, .05f), w.x(room, 1, 47.2f), 3, kCherry * .9f);
    pipeRun(w, { l.at(w.x(room, 3, 44.0f), .5f, .12f), l.at(w.x(room, 3, 44.0f), 2.6f, .12f), l.at(w.x(room, 3, 47.0f), 2.6f, .12f) }, .05f,
            kNavy * 2.4f);
    gauge(w.thing(l), l, w.x(room, 3, 44.7f), 1.7f, .06f, .14f); gauge(w.thing(l), l, w.x(room, 3, 45.2f), 1.7f, .06f, .14f);
    for (int i = 0; i < 4; ++i) {
        const float x = w.x(room, 2, 22.6f + .5f * (float)i);
        beam(w.h.things.at(b.at(x, 0, 0)).of(K::Wood), b.at(x, .1f, .25f), b.at(x, 1.7f, .08f), .018f, kPine2);
        crate(w.h.things.at(b.at(x, 0, 0)).of(K::Brushed), b, x - .20f, x + .20f, .02f, .30f, .22f, .27f, i & 1 ? kCherry : kSteel, 0);
    }
    named(w.h.form(20, 47).of(K::Plaster), b, w.x(room, 2, 19.4f), 2.7f, .4f, 5.0f, "BERTHA SLEEPS HERE", .03f, kCherry);
    w.person(24.6f, kFoot, 45.6f, kToLeft, Act::Work, "waiting with a hose, talking to her engine");
    for (float u : { 16.4f, 23.4f }) dish(w, u, 4.0f, 45.4f, 85, kNavy * 1.6f, .7f);
}
void machineInto(NyPart& q) {                                      // Bertha: her nose along +z, five metres of her
    const Face f{ Vec3(), Vec3(-1, 0, 0), Vec3(0, 0, 1), 0 };
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(m, f, -.95f, .95f, .42f, 1.25f, -1.5f, 1.75f, kNavy * 2.2f, 0);
    crate(m, f, -.95f, .95f, 1.25f, 2.05f, .15f, 1.75f, kPaper, 0);                       // the snow tank
    crate(m, f, -.90f, .90f, 2.05f, 2.10f, .20f, 1.70f, kCherry, 0);
    for (float s : { -1.0f, 1.0f }) {
        const Face e = s > 0 ? Face{ Vec3(), Vec3(0, 0, 1), Vec3(1, 0, 0), 0 } : Face{ Vec3(), Vec3(0, 0, -1), Vec3(-1, 0, 0), 0 };
        bar(p, e, s > 0 ? -1.45f : -1.70f, s > 0 ? 1.70f : 1.45f, .92f, 1.05f, .95f, .962f, kCherry, 0);
        named(p, e, .95f * s, 1.45f, .36f, 1.4f, "BERTHA", .955f, kNavy * 2);
    }
    for (float x : { -.80f, .80f }) for (float z : { -1.0f, 1.1f }) { tyre(q, Vec3(x, .42f, z), Vec3(1, 0, 0), .42f, .28f); }
    crate(m, f, -1.15f, 1.15f, .06f, .55f, -2.45f, -1.65f, kPaper * .95f, 0);             // what does the work: blade, water, towel
    crate(p, f, -1.12f, 1.12f, .012f, .06f, -2.62f, -2.40f, kNavy * 3, 0);
    for (float x : { -.7f, .7f }) beam(m, f.at(x, .7f, -1.45f), f.at(x, .5f, -1.8f), .05f, kSteel);
    crate(p, f, .15f, .75f, 1.25f, 1.40f, -1.25f, -.70f, kBlack * 1.6f, 0); crate(p, f, .15f, .75f, 1.40f, 1.95f, -1.32f, -1.20f, kBlack * 1.6f, 0);
    beam(m, f.at(.45f, 1.25f, -.05f), f.at(.45f, 1.78f, -.32f), .03f, kSteelDark);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12;
        auto at = [&](float t) { return f.at(.45f + .19f * std::cos(t), 1.80f + .13f * std::sin(t), -.33f + .13f * std::sin(t)); };
        beam(p, at(a), at(b), .014f, kBlack);
    }
    for (float x : { -.75f, .75f }) rod(q.glow, f.at(x, 1.62f, 1.75f), f.at(x, 1.62f, 1.79f), .11f, .11f, Vec3(1.0f, .9f, .65f), 12);
    // Her driver, who has done this for thirty years: a coat, a cap, one hand on the wheel.
    const Vec3 s = f.at(.45f, 1.40f, -.95f);
    blob(p, s + kUp * .32f, Vec3(.21f, 0, 0), Vec3(0, .33f, 0), Vec3(0, 0, .15f), kCherry * .9f, 7, 11);
    ball(p, s + kUp * .78f, Vec3(.095f, .12f, .105f), kSkinTone, 6, 10);
    rod(p, s + kUp * .82f, s + kUp * .92f, .112f, .10f, kNavy * 1.6f, 11);
    block(p, s + Vec3(0, .835f, .13f), Vec3(.085f, 0, 0), Vec3(0, .01f, 0), Vec3(0, 0, .06f), kNavy * 1.6f);
    for (float e : { -1.0f, 1.0f }) {
        rod(p, s + Vec3(.20f * e, .50f, 0), s + Vec3(.24f * e, .26f, .24f), .062f, .052f, kCherry * .85f, 7);
        rod(p, s + Vec3(.24f * e, .26f, .24f), s + Vec3(.17f * e, .42f, .55f), .050f, .042f, kCherry * .85f, 7);
        ball(p, s + Vec3(.17f * e, .42f, .57f), Vec3(.045f, .045f, .05f), kSkinTone, 4, 7);
        rod(p, s + Vec3(.09f * e, .08f, .06f), s + Vec3(.10f * e, .06f, .46f), .085f, .07f, kNavy, 7);
    }
}
}

void iceRink(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::IceRink, out, plan, 791, 28, 48);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 10.2f, .4f, D }, K::Brick, kBrickDark * 1.1f, .8f);
    w.base(house, K::Stone, kNavy * 2, .9f);
    Finish warm = finish(kMintR * 1.35f, 1.2f, kNavy * 2, Ground::Plain, kRubberF * 1.5f, kRubberF);
    warm.dress.dadoSkin = K::Plaster; warm.dress.crown = .1f;
    Finish cosy = finish(kCherry * .95f, 1.1f, kPine2, Ground::Boards, kPine2 * .9f, kPine2 * .8f);
    cosy.dress.crown = .12f;
    Finish ice = finish(kBoardW * .92f, 2.6f, kNavy * 2, Ground::Plain, kRubberF * 1.5f, kRubberF);
    ice.dress.skin = K::Brick; ice.dress.dadoSkin = K::Plaster; ice.dress.crown = 0; ice.ceiling = kNavy * 1.4f;
    const int a = w.space({ .4f, 21.6f, kFoot, 4.4f, .8f, kFrontB }, warm, "Cold Feet", .24f, .4f);
    const int c = w.space({ 22.0f, R, kFoot, 4.4f, .8f, kFrontB }, cosy, "Cold Feet, the Warm Side", .22f, .6f);
    const int h = w.space({ .4f, R, kFoot, kHigh, kHallA, kHallB }, ice, "Cold Feet, the ice", .26f, .15f);
    const int g = w.space({ 14.0f, 26.0f, kFoot, 4.0f, kGarA, D - .4f }, warm, "Cold Feet, Bertha's garage", .2f, .5f);
    w.entrance(house, a, 0, 15.2f, 18.0f, 2.7f, kNavy * 2);
    w.glass(a, 0, 1.4f, 7.0f, 1.0f, 3.6f, 4, 2, kNavy * 2);
    w.glass(a, 0, 8.2f, 13.8f, 1.0f, 3.6f, 4, 2, kNavy * 2);
    w.glass(c, 0, 23.0f, 34.6f, .9f, 3.6f, 7, 2, kNavy * 2);
    w.glass(c, 2, 24.0f, 34.6f, .9f, 3.4f, 5, 1, kNavy * 2);
    w.door(a, 1, 3.6f, 5.2f, 2.4f, kPine2);
    w.door(a, 2, 13.0f, 15.8f, 2.7f, kNavy * 2);
    w.door(h, 2, kIceU - kBigGate, kIceU + kBigGate, 3.2f, kCherry);
    w.raise();

    // ---- the front: a shed's round gable drawn in brick and light, and a skate as big as a boat
    const Face o = w.outer(house, 0);
    NyPart& q = w.s.fine.at(o.at(18, 0, 0));
    for (int i = 0; i < 24; ++i) {
        const float x0 = 36.0f * (float)i / 24, x1 = 36.0f * (float)(i + 1) / 24;
        auto top = [](float x) { const float t = (x - 18) / 18; return 10.2f + 3.6f * std::sqrt(std::max(0.0f, 1 - t * t)); };
        facing(q.of(K::Brick), o.n, o.at(x0, 10.1f, -.02f), o.at(x1, 10.1f, -.02f), o.at(x1, top(x1), -.02f), o.at(x0, top(x0), -.02f),
               kBrickDark * 1.1f);
        facing(q.of(K::Brick), o.n * -1.0f, o.at(x0, 10.1f, -.40f), o.at(x1, 10.1f, -.40f), o.at(x1, top(x1), -.40f), o.at(x0, top(x0), -.40f),
               kBrickDark);
        const Vec3 e0 = o.at(x0, top(x0), 0), e1 = o.at(x1, top(x1), 0), n = normalize(cross(e1 - e0, o.n)), up = n.y < 0 ? n * -1.0f : n;
        facing(q.of(K::Stone), up, e0 + o.n * .12f + up * .1f, e1 + o.n * .12f + up * .1f, e1 - o.n * .5f + up * .1f, e0 - o.n * .5f + up * .1f,
               kLimeDark);
        facing(q.of(K::Stone), o.n, e0 + o.n * .12f - up * .25f, e1 + o.n * .12f - up * .25f, e1 + o.n * .12f + up * .1f, e0 + o.n * .12f + up * .1f,
               kLimeDark);
        beam(q.glow, e0 + o.n * .17f - up * .08f, e1 + o.n * .17f - up * .08f, .035f, kNeonCyan);
    }
    for (int i = 0; i < 6; ++i) {
        const float x = 3.4f + 5.84f * (float)i;
        if (i != 2 && i != 3) w.window(house, 0, x - 1.3f, x + 1.3f, 5.6f, 8.6f, 4, 4, kNavy * 2, kLimeDark);
        pilasterOn(w, o, .45f + 7.02f * (float)i, .35f, .3f, 9.7f, .16f, kBrickDark * .85f);
    }
    course(w, o, 0, W, 4.55f, .4f, .3f, kLimeDark);
    named(q.glow, o, 18, 10.6f, 1.5f, 14.0f, "COLD FEET", .12f, kNeonCyan);
    written(q.of(K::Moulded), o, 18, 4.63f, .24f, 15.0f, "ICE EVERY DAY  WARM SOCKS EXTRA", .305f, kNavy * 2);
    {
        const Vec3 k = o.at(18, 6.4f, .55f);
        skate(q, k - kUp * .9f, o.n, o.r, kCherry, 9.0f);
        beam(q.glow, k + o.r * 1.8f - kUp * .92f, k - o.r * 1.35f - kUp * .92f, .05f, kNeonCyan);
    }
    awning(w, o, 14.6f, 18.6f, 3.5f, 1.4f, .5f, kNavy * 2, kPaper, 7);
    for (float x : { 11.0f, 25.0f }) w.s.lamp(o.at(x, 3.6f, 1.2f), 95, 11);
    w.person(o, 13.0f, 1.2f, Act::Stand, "a bus party in one enormous scarf");
    w.person(o, 27.0f, 1.0f, Act::Look, "smelling the chocolate through the glass", true);
    foyer(w, a);
    chocolate(w, c);
    hallOfIce(w, h);
    garage(w, g);
    w.label("Cold Feet Ice Rink", 18, 22);
}

void iceRinkMoves(VenueMoves& m) {
    int bertha, wet, ball_, spot[4], digit[10], colon, snow;
    { NyPart q; machineInto(q); bertha = m.add(std::move(q), 48); }
    {
        NyPart q;
        facing(q.of(K::Metal), kUp, Vec3(-1.12f, 0, -.52f), Vec3(1.12f, 0, -.52f), Vec3(1.12f, 0, .52f), Vec3(-1.12f, 0, .52f),
               Vec3(.30f, .42f, .50f));
        wet = m.add(std::move(q), 40);
    }
    {
        NyPart q;
        const int rows = 9, segs = 16;
        for (int i = 0; i < rows; ++i)
            for (int k = 0; k < segs; ++k) {
                const float a = PI * (float)i / rows, b = PI * (float)(i + 1) / rows, s = TWO_PI * (float)k / segs,
                            t = TWO_PI * (float)(k + 1) / segs;
                auto at = [](float x, float y) { return Vec3(std::sin(x) * std::cos(y), std::cos(x), std::sin(x) * std::sin(y)) * .42f; };
                const Vec3 n = at(.5f * (a + b), .5f * (s + t)), col = kChrome * (.6f + .8f * spread((uint32_t)(i * segs + k)));
                if (i == 0)
                    tri(q.of(K::Metal), n, at(a, s), at(b, s), at(b, t), col);
                else if (i == rows - 1)
                    tri(q.of(K::Metal), n, at(a, s), at(b, s), at(a, t), col);
                else
                    facing(q.of(K::Metal), n, at(a, s), at(a, t), at(b, t), at(b, s), col);
            }
        rod(q.of(K::Metal), Vec3(0, .41f, 0), Vec3(0, .62f, 0), .02f, .02f, kSteelDark, 7);
        ball_ = m.add(std::move(q), 40);
    }
    const Vec3 gel[4] = { kNeonPink * .45f, kNeonCyan * .5f, kNeonGold * .45f, kNeonBlue * .55f };
    for (int i = 0; i < 4; ++i) {
        NyPart q;
        for (int k = 0; k < 6; ++k) {
            const float a = TWO_PI * (float)k / 6, b = TWO_PI * (float)(k + 1) / 6;
            tri(q.glow, kUp, Vec3(), Vec3(.17f * std::cos(a), 0, .26f * std::sin(a)), Vec3(.17f * std::cos(b), 0, .26f * std::sin(b)), gel[i]);
        }
        spot[i] = m.add(std::move(q), 30, true);
    }
    const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 };
    for (int i = 0; i < 10; ++i) {
        NyPart q;
        const char t[2] = { (char)('0' + i), 0 };
        letters(q.glow, f, 0, 0, .40f, t, .01f, kNeonGold, .13f);
        digit[i] = m.add(std::move(q), 40, true);
    }
    {
        NyPart q;
        for (float y : { .11f, .28f }) panel(q.glow, f, -.03f, .03f, y - .03f, y + .03f, .01f, kNeonGold);
        colon = m.add(std::move(q), 40, true);
    }
    {
        NyPart q;
        for (int i = 0; i < 5; ++i)
            ball(q.of(K::Plaster), Vec3(.16f * spread((uint32_t)i) - .08f, .08f * spread((uint32_t)i + 9), .16f * spread((uint32_t)i + 20) - .08f),
                 Vec3(.03f, .03f, .03f), kPaper, 2, 5);
        snow = m.add(std::move(q), 24);
    }
    // A turn of four minutes: she backs out of her garage, goes round twice, and drives home.
    const float every = 240, speed = 3.1f, l0 = kLap[0].length(), l1 = kLap[1].length(), home = 45.45f;
    const float out_ = 9, round_ = (l0 + l1) / speed, back = 13;
    auto place = [=](float p, float& yaw) {                         // where she is p seconds into the turn
        const Vec3 rest(kIceU, 0, home), start = Vec3(kIceU, 0, kIceV + kLap[0].hz), end(kIceU, 0, kIceV + kLap[1].hz);
        yaw = 0;
        if (p < out_) { const float t = ease(p / (out_ - 3)); yaw = -HALF_PI * ease((p - out_ + 3) / 3); return lerp(rest, start, t); }
        p -= out_;
        if (p < round_) {
            const float d = speed * p;
            Vec3 a, b;
            if (d > l0) { const Vec3 o = kLap[1].at(d - l0, a); yaw = std::atan2(a.x, a.z); return o; }
            const Vec3 o = kLap[0].at(d, a), i = kLap[1].at(d / l0 * l1, b);
            const float t = ease((d / l0 - .86f) / .14f);
            const Vec3 dir = lerp(a, b, t) + (i - o) * (.12f * std::sin(PI * t));
            yaw = std::atan2(dir.x, dir.z);
            return lerp(o, i, t);
        }
        p -= round_;
        if (p < back) { yaw = -HALF_PI * (1 - ease(p / 3)); return lerp(end, rest, ease((p - 3) / (back - 3))); }
        return rest;
    };
    m.each([=](VenueNow& n) {
        const float p = std::fmod(n.t, every), busy = out_ + round_ + back;
        float yaw;
        const Vec3 at = place(p, yaw);
        n.at(bertha, at.x, kFoot + .015f, at.z, yaw);
        if (n.eye.z < 9) return;
        if (p > out_ && p < out_ + round_) {                        // new ice behind her, dark and wet for a few seconds; crumbs of snow at the blade
            for (int i = 2; i < 24; ++i) {
                const float q = p - .32f * (float)i;
                if (q < out_) break;
                float y;
                const Vec3 w = place(q, y);
                n.at(wet, w.x, kFoot + .038f - .0004f * (float)i, w.z, y);
            }
            for (int i = 0; i < 5; ++i) {
                const float t = frac(1.7f * n.t + .2f * (float)i), side = 1.15f * (i % 2 ? 1.0f : -1.0f);
                n.at(snow, at.x - std::sin(yaw) * 1.9f + std::cos(yaw) * (side + .3f * t * side), kFoot + .04f + .30f * t * (1 - t),
                     at.z - std::cos(yaw) * 1.9f - std::sin(yaw) * (side + .3f * t * side), 5 * t);
            }
        }
        n.at(ball_, kBallAt.x, kBallAt.y - .55f, kBallAt.z, .35f * n.t);
        for (int i = 0; i < 36; ++i) {                              // what the ball throws on the ice goes round with it
            const float a = .35f * n.t + 2.4f * (float)i, r = 2.0f + 9.5f * std::sqrt(spread((uint32_t)i + 3)), u = r * std::cos(a),
                        v = r * std::sin(a);
            if (std::fabs(u) + std::fabs(v) < 19) n.at(spot[i % 4], kIceU + u, kFoot + .046f, kIceV + v, HALF_PI - a, .6f + .07f * r);
        }
        const int left = p < busy ? 0 : (int)(every - p), mm = left / 60, ss = left % 60;
        for (int k = 0; k < 4; ++k) {
            const float y = HALF_PI * (float)k, sn = std::sin(y), cs = std::cos(y);
            auto put = [&](int model, float x) { n.at(model, kIceU - sn * 1.50f + cs * x, kFoot + 7.62f, kIceV - cs * 1.50f - sn * x, y); };
            put(digit[mm % 10], -.52f); if (left % 2 == 0) put(colon, -.26f); put(digit[ss / 10], .05f); put(digit[ss % 10], .42f);
        }
    });
}

} } // namespace pm::nyven
