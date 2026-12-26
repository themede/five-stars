// NyVenueHammam.cpp - Salt and Steam: a Turkish bath behind a tiled front. A desk, a tea
// room, a court with a fountain to cool in, and under a dome full of stars the hot stone.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kLow = 4.2f, kCourtA = 6.95f, kCourtB = 14.2f, kHotA = 14.55f, kCourtTop = 5.6f, kHotTop = 6.9f;
const Vec3 kIznik(.05f, .20f, .42f), kSea(.06f, .38f, .38f), kMarbleW(.66f, .65f, .62f), kMarbleG(.46f, .47f, .47f), kSand(.58f, .44f, .27f),
    kPome(.44f, .05f, .07f), kWaterCol(.09f, .40f, .42f);
const Vec3 kStone(11.5f, kFoot, 20.0f), kFountain(8.6f, kFoot, 10.55f);
const float kPoolU0 = 1.5f, kPoolU1 = 5.0f, kPoolV0 = 17.2f, kPoolV1 = 23.6f, kPoolY = kFoot + .46f;

// A dome seen from under it: a flat ceiling with a round hole, rings going up, and the
// little glass eyes in it through which the day comes in rays.
void domeIn(VenueHouse& w, float u, float v, float half, float r, float y, float rise, const Vec3& col, int eyes) {
    NyPart& q = w.h.form(u, v);
    Mesh& m = q.of(K::Plaster);
    const Vec3 o = w.h.at(u, y, v);
    const int n = 32, rings = 8;
    auto dir = [&](int i) { const float a = TWO_PI * (float)i / (float)n; return w.s.plan.r * std::cos(a) + w.s.plan.in * std::sin(a); };
    auto edge = [&](int i) {
        const float a = TWO_PI * (float)i / (float)n, c = std::cos(a), s = std::sin(a), k = half / std::max(std::fabs(c), std::fabs(s));
        return o + (w.s.plan.r * c + w.s.plan.in * s) * k;
    };
    for (int i = 0; i < n; ++i) {
        const Vec3 d = dir(i), e = dir(i + 1);
        facing(m, kUp * -1.0f, o + d * r, o + e * r, edge(i + 1), edge(i), col * .92f);
        facing(m, (d + e) * -1.0f, o + d * r, o + e * r, o + e * r + kUp * .16f, o + d * r + kUp * .16f, kIznik * 1.6f);
        for (int k = 0; k < rings; ++k) {
            const float a = HALF_PI * (float)k / (float)rings, b = HALF_PI * (float)(k + 1) / (float)rings;
            const Vec3 p = o + kUp * (.16f + rise * std::sin(a)), t = o + kUp * (.16f + rise * std::sin(b)),
                       in = (d + e) * (-.5f * std::cos(a)) - kUp * std::sin(a + .1f);
            const float ra = r * std::cos(a), rb = r * std::cos(b);
            if (k == rings - 1) tri(m, in, p + d * ra, p + e * ra, t, col);
            else facing(m, in, p + d * ra, p + e * ra, t + e * rb, t + d * rb, (i + k) % 8 == 0 ? col * .93f : col);
        }
    }
    for (int k = 0; k < eyes; ++k) for (int i = 0; i < 12 - 3 * k; ++i) {
        const float a = TWO_PI * ((float)i + .5f * (float)(k & 1)) / (float)(12 - 3 * k), b = .35f + .32f * (float)k;
        const Vec3 d = w.s.plan.r * std::cos(a) + w.s.plan.in * std::sin(a), n_ = normalize(d * (std::cos(b) / r) + kUp * (std::sin(b) / rise));
        const Vec3 c = o + d * (r * std::cos(b)) + kUp * (.16f + rise * std::sin(b));
        rod(q.glow, c - n_ * .07f, c - n_ * .05f, .13f, .13f, i % 3 == 0 ? Vec3(.35f, .75f, .85f) : kDay, 6);
    }
}
void domeOut(VenueHouse& w, float u, float v, float r, float y, float rise) {
    const Vec3 o = w.h.at(u, y, v);
    NyPart& q = w.s.fine.at(o);
    Mesh& m = q.of(K::Metal);
    const size_t from = m.verts.size();
    lathe(m, o,
          { { r + .2f, 0 },
            { r + .2f, .3f },
            { r, .35f },
            { r * .97f, .35f + .24f * rise },
            { r * .87f, .35f + .50f * rise },
            { r * .67f, .35f + .74f * rise },
            { r * .38f, .35f + .93f * rise },
            { 0, .35f + rise } },
          Vec3(.22f, .34f, .30f), 26);
    smooth(m, from, .7f);
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 10 - 4 * k; ++i) {
            const float a = TWO_PI * (float)i / (float)(10 - 4 * k), b = .45f + .45f * (float)k;
            ball(q.glow, o + Vec3(std::cos(a) * r * std::cos(b), .37f + rise * std::sin(b), std::sin(a) * r * std::cos(b)), Vec3(.16f, .12f, .16f),
                 Vec3(.95f, .75f, .45f), 4, 8);
        }
    lathe(m, o + kUp * (.35f + rise), { { .08f, -.05f }, { .05f, .2f }, { .13f, .32f }, { .04f, .45f }, { .07f, .55f }, { 0, .9f } }, kBrass, 9);
}
// Tiles in a frieze: eight-pointed stars, blue on white.
void frieze(VenueHouse& w, const Face& f, float x0, float x1, float y, float d) {
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    if (x1 < x0) std::swap(x0, x1);
    bar(m, f, x0, x1, y, y + .42f, 0, d, kMarbleW, 0);
    const int n = std::max(1, (int)std::lround((x1 - x0) / .46f));
    for (int i = 0; i < n; ++i) {
        const Vec3 c = f.at(lerpf(x0, x1, ((float)i + .5f) / (float)n), y + .21f, d);
        for (int k = 0; k < 2; ++k) {
            const float a = .785f * (float)k;
            const Vec3 u = f.r * std::cos(a) + kUp * std::sin(a), v = kUp * std::cos(a) - f.r * std::sin(a);
            block(m, c + f.n * (.004f + .004f * (float)k), u * .105f, v * .105f, f.n * .003f, i & 1 ? kSea : kIznik * 1.4f);
        }
        rod(m, c + f.n * .010f, c + f.n * .015f, .05f, .05f, i & 1 ? kPome * 1.3f : Vec3(.62f, .44f, .12f), 8);
    }
}
void arch(VenueHouse& w, const Face& f, float cx, float half, float spring, float d, const Vec3& a,
          const Vec3& b) {    // a horseshoe of two marbles over a doorway
    Mesh& m = w.h.things.at(f.at(cx, 0, 0)).of(K::Plaster);
    const int n = 13;
    for (int i = 0; i < n; ++i) {
        const float t = -.35f + (PI + .7f) * (float)i / (float)n, e = -.35f + (PI + .7f) * (float)(i + 1) / (float)n, r0 = half, r1 = half + .26f;
        const Vec3 p = f.at(cx + r0 * std::cos(t), spring + r0 * std::sin(t), d), q = f.at(cx + r0 * std::cos(e), spring + r0 * std::sin(e), d),
                   s = f.at(cx + r1 * std::cos(e), spring + r1 * std::sin(e), d), z = f.at(cx + r1 * std::cos(t), spring + r1 * std::sin(t), d);
        facing(m, f.n, p, q, s, z, i & 1 ? a : b);
    }
}
void lanternAt(VenueHouse& w, const Vec3& p, float drop, const Vec3& glass) {      // pierced brass, coloured glass
    NyPart& q = w.h.things.at(p);
    beam(q.of(K::Bronze), p, p - kUp * drop, .008f, kBrass);
    const Vec3 o = p - kUp * (drop + .42f);
    lathe(q.of(K::Bronze), o, { { .02f, 0 }, { .05f, .04f }, { .14f, .10f } }, kBrass, 10);
    lathe(q.glow, o, { { .135f, .10f }, { .17f, .20f }, { .135f, .30f } }, glass, 10);
    lathe(q.of(K::Bronze), o, { { .15f, .30f }, { .09f, .37f }, { .02f, .42f } }, kBrass, 10);
}
void cushions(VenueHouse& w, const Face& f, float x0, float x1) {  // a low divan along a wall
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    crate(m, f, x0, x1, 0, .24f, 0, .78f, kSand * .8f, kNoFoot);
    crate(m, f, x0 + .02f, x1 - .02f, .24f, .40f, .02f, .80f, kPome, 0);
    const int n = std::max(1, (int)((x1 - x0) / .55f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
        const Vec3 col = i % 3 == 0 ? kIznik * 1.5f : i % 3 == 1 ? kSand : kSea;
        blob(m, f.at(x, .60f, .17f), f.r * .23f, kUp * .19f + f.n * -.03f, f.n * .09f, col, 5, 10);
    }
    solidOn(w.s, f, x0, x1, 0, .42f, 0, .8f, Surface::Default);
}
void teaTable(VenueHouse& w, const Vec3& foot) {
    NyPart& q = w.h.things.at(foot);
    lathe(q.of(K::Varnished), foot, { { .20f, 0 }, { .16f, .2f }, { .22f, .38f } }, kWalnut * 1.8f, 8);
    lathe(q.of(K::Bronze), foot, { { .34f, .38f }, { .36f, .41f }, { .33f, .40f }, { 0, .40f } }, kBrass * 1.2f, 18);
    for (int i = 0; i < 4; ++i) {
        const float a = 1.7f * (float)i;
        glassAt(q.of(K::Metal), foot + Vec3(.2f * std::cos(a), .40f, .2f * std::sin(a)), .085f, Vec3(.46f, .13f, .03f));
    }
    lathe(q.of(K::Chrome), foot + kUp * .40f, { { .05f, 0 }, { .08f, .05f }, { .06f, .12f }, { .02f, .16f }, { 0, .18f } }, kChrome, 10);
    w.s.out.solid(foot + kUp * .2f, Vec3(.22f, .2f, .22f), Surface::Wood);
}
void frontRooms(VenueHouse& w, int lob, int tea) {
    const Face l = w.wallOf(lob, 3), b = w.wallOf(lob, 2);
    const Face c = w.stand(2.7f, kFoot, 4.4f, kToRight);
    buffet(w, c, -1.6f, 1.6f, 1.1f, .6f, K::Varnished, kWalnut * 1.5f, kMarbleW, 4);
    till(w.thing(c), turnedBack(c), -.9f, 1.1f, .3f);
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 5; ++k)
            crate(w.thing(c).of(K::Plaster), c, -1.4f + .36f * (float)i, -1.08f + .36f * (float)i, 1.1f + .055f * (float)k, 1.15f + .055f * (float)k,
                  -.45f, -.12f, (i + k) & 1 ? kLinen : kPome * 1.4f, 0);
    serve(w, c, .1f, .8f, NyUse::Work, kFinds, "Find the ring he left in the steam");
    w.person(c, 0, -.9f, Act::Work, "handing out towels and advice");
    w.person(c, -.7f, .8f, Act::Stand, "taking off his watch", true);
    for (int k = 0; k < 4; ++k)
        bar(w.thing(l).of(K::Varnished), l, w.x(lob, 3, 2.6f), w.x(lob, 3, 6.2f), .9f + .42f * (float)k, .93f + .42f * (float)k, 0, .32f, kWalnut * 1.6f,
            0);
    for (int i = 0; i < 26; ++i) {
        const Vec3 p = l.at(w.x(lob, 3, 2.8f + .5f * (float)(i % 7)), .93f + .42f * (float)(i / 7), .17f);
        if (i % 3 == 2)
            bottleAt(w.of3(p, K::Metal), p, .24f, i & 1 ? kSea * 1.3f : kSand);
        else
            rod(w.of3(p, K::Plaster), p + kUp * .09f - w.s.plan.in * .11f, p + kUp * .09f + w.s.plan.in * .11f, .085f, .085f,
                i & 1 ? kLinen : kPome * 1.4f, 9);
    }
    signOver(w, b, w.x(lob, 2, 5.6f), 2.95f, .17f, "LEAVE YOUR HURRY HERE", kWalnut * 1.4f, kBrass * 1.4f);
    for (float v : { 2.4f, 5.0f }) {
        lanternAt(w, w.h.at(5.6f, kLow, v), .7f, v < 3 ? Vec3(.95f, .55f, .2f) : Vec3(.25f, .7f, .8f));
        w.h.lamp(w.h.at(5.6f, 2.8f, v), 62, 7.5f);
    }
    shrub(w, w.h.at(8.4f, kFoot, 1.5f), 1.6f, .3f, kIznik * 1.6f, kLeafCol);
    frieze(w, l, w.x(lob, 3, .9f), w.x(lob, 3, 6.5f), 2.95f, .03f);

    // The tea room: divans on three sides, brass trays, a samovar that is never let go out.
    const Face r = w.wallOf(tea, 1), g = w.wallOf(tea, 2);
    cushions(w, shifted(r, 0, .05f), w.x(tea, 1, 6.2f), w.x(tea, 1, 1.4f));
    cushions(w, shifted(g, 0, .05f), w.x(tea, 2, 12.6f), w.x(tea, 2, 15.7f));
    teaTable(w, w.h.at(14.9f, kFoot, 2.4f)); teaTable(w, w.h.at(14.9f, kFoot, 4.4f)); teaTable(w, w.h.at(13.4f, kFoot, 4.7f));
    for (float v : { 2.0f, 2.9f, 4.4f })
        w.person(shifted(r, 0, .05f), w.x(tea, 1, v), .45f, Act::Sit,
                 v < 2.5f   ? "losing at backgammon"
                 : v < 3.5f ? "winning at it"
                            : "stirring for a very long time");
    w.person(shifted(g, 0, .05f), w.x(tea, 2, 13.6f), .45f, Act::Sit, "pink as a prawn, wrapped in a sheet");
    sit(w, shifted(g, 0, .05f), w.x(tea, 2, 13.0f), 1.15f, "Sit down among the cushions");
    {
        const Face s = w.stand(10.6f, kFoot, 2.2f, kToRight);
        buffet(w, s, -1.0f, 1.0f, .95f, .55f, K::Varnished, kWalnut * 1.5f, kMarbleW, 3);
        const Vec3 p = s.at(-.3f, .95f, -.28f);
        lathe(w.of3(p, K::Metal), p,
              { { .13f, 0 },
                { .10f, .06f },
                { .08f, .10f },
                { .19f, .24f },
                { .21f, .44f },
                { .13f, .54f },
                { .09f, .56f },
                { .11f, .62f },
                { .05f, .74f },
                { 0, .75f } },
              kBrass * 1.3f, 16);
        beam(w.of3(p, K::Bronze), p + kUp * .18f + s.n * .15f, p + kUp * .16f + s.n * .27f, .014f, kBrass);
        for (int i = 0; i < 10; ++i)
            glassAt(w.of3(p, K::Metal), s.at(.05f + .12f * (float)(i % 5), .95f, i > 4 ? -.12f : -.3f), .085f,
                    i % 3 ? kPaper * .6f : Vec3(.46f, .13f, .03f));
        for (int i = 0; i < 7; ++i)
            crate(w.of3(p, K::Plaster), s, .72f + .05f * (float)(i % 3), .77f + .05f * (float)(i % 3), .95f + .04f * (float)(i / 3),
                  .985f + .04f * (float)(i / 3), -.3f, -.24f, i & 1 ? kPome * 1.5f : kPaper, 0);
        serve(w, s, .2f, .75f, NyUse::Shop, (int)ShopKind::Coffee, "Salt and Steam tea room");
        w.person(s, 0, -.85f, Act::Work, "pouring from a great height");
    }
    rug(w, 12.0f, 14.3f, 1.5f, 5.0f, kFoot, kPome * .9f, kSand);
    for (float u : { 12.4f, 15.0f }) {
        lanternAt(w, w.h.at(u, kLow, 3.4f), .9f, u < 13 ? Vec3(.85f, .2f, .15f) : Vec3(.95f, .6f, .2f));
        w.h.lamp(w.h.at(u, 2.6f, 3.4f), 48, 6.5f, Vec3(1.0f, .72f, .45f));
    }
    frieze(w, g, w.x(tea, 2, 9.6f), w.x(tea, 2, 11.0f), 2.95f, .03f);
}
void court(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), a = w.wallOf(room, 0), b = w.wallOf(room, 2);
    const Vec3 o = w.h.at(kFountain.x, kFountain.y, kFountain.z);
    NyPart& q = w.h.things.at(o);
    lathe(q.of(K::Stone), o, { { 1.15f, 0 }, { 1.15f, .10f }, { 1.02f, .14f }, { 1.02f, .42f }, { 1.12f, .48f }, { .98f, .48f }, { .94f, .30f } },
          kMarbleW, 8);
    rod(q.of(K::Plaster), o + kUp * .34f, o + kUp * .36f, .96f, .96f, kWaterCol, 8);
    lathe(q.of(K::Stone), o,
          { { .16f, .30f }, { .10f, .45f }, { .09f, .95f }, { .20f, 1.02f }, { .44f, 1.14f }, { .47f, 1.18f }, { .42f, 1.17f }, { 0, 1.12f } },
          kMarbleW * .95f, 14);
    lathe(q.of(K::Marble), o, { { .06f, 1.10f }, { .05f, 1.5f }, { .20f, 1.6f }, { .19f, 1.61f }, { 0, 1.58f } }, kMarbleW, 12);
    solidOn(w.s, w.stand(kFountain.x, kFoot, kFountain.z, kToFront), -1.05f, 1.05f, 0, .48f, -1.05f, 1.05f);
    look(w, w.stand(kFountain.x, kFoot, kFountain.z, kToFront), 0, 1.5f, "The fountain. A coin says you will come back");
    // Stalls with curtains on the left and right, a couch in each, slippers under it.
    for (int side = 0; side < 2; ++side) for (int i = 0; i < 3; ++i) {
        const Face f = shifted(side ? r : l, w.x(room, side ? 1 : 3, 8.05f + 2.45f * (float)i), .05f);
        NyPart& z = w.thing(f);
        for (float x : { -1.18f, 1.14f }) crate(z.of(K::Varnished), f, x, x + .05f, 0, 2.3f, 0, 2.1f, kWalnut * 1.6f, kNoFoot);
        for (float x : { -1.18f, 1.14f }) solidOn(w.s, f, x - .01f, x + .06f, 0, 2.3f, 0, 2.1f);
        beam(z.of(K::Bronze), f.at(-1.15f, 2.2f, 2.05f), f.at(1.15f, 2.2f, 2.05f), .015f, kBrass);
        curtain(z.of(K::Velvet), f, i == 1 ? -1.12f : -.1f - .3f * (float)side, i == 1 ? -.4f : 1.12f, .12f, 2.2f, 2.05f, .05f, .22f,
                i & 1 ? kPome * 1.3f : kIznik * 1.5f, true);
        crate(z.of(K::Linen), f, -.42f, .42f, .10f, .40f, .05f, 1.75f, kLinen, kNoFoot);
        blob(z.of(K::Paper), f.at(0, .46f, .28f), f.r * .32f, kUp * .09f, f.n * .17f, kPaper, 5, 10);
        crate(z.of(K::Plaster), f, -.43f, .43f, .40f, .43f, .8f, 1.6f, i & 1 ? kIznik * 1.6f : kPome * 1.4f, 0);
        solidOn(w.s, f, -.42f, .42f, 0, .44f, .05f, 1.75f, Surface::Default);
        for (float x : { .6f, .74f }) blob(z.of(K::Plaster), f.at(x, .035f, 1.3f), f.r * .05f, kUp * .035f, f.n * .13f, kSand * .7f, 4, 7);
        for (int h = 0; h < 2; ++h) {
            beam(z.of(K::Bronze), f.at(-.8f + .3f * (float)h, 1.7f, -.03f), f.at(-.8f + .3f * (float)h, 1.72f, .09f), .010f, kBrass);
            if ((i + h) % 2) {
                panel(z.of(K::Plaster), f, -.98f + .3f * (float)h, -.62f + .3f * (float)h, .75f, 1.7f, .07f, h ? kSlate * 1.6f : kSand * .6f);
            }
        }
        if ((i + side) % 2 == 0) w.person(f, 0, .5f, Act::Sit, side ? "lying down and thinking of soup" : "asleep in a towel");
        else w.person(f, -.75f, 1.2f, Act::Stand, "looking for his other slipper");
    }
    for (float u : { 5.0f, 12.2f }) for (float v : { 8.0f, 13.1f }) {      // four columns carry the gallery that is not there any more
        post(w, u, kFoot, kCourtTop, v, .15f, Post::Iron, kSea * 1.2f);
        palm(w.h, u + (u < 8 ? .85f : -.85f), kFoot, v, 2.1f, kSand);
    }
    arch(w, shifted(a, 0, .03f), w.x(room, 0, 5.6f), 1.05f, 2.15f, .0f, kIznik * 1.5f, kMarbleW);
    arch(w, shifted(b, 0, .03f), w.x(room, 2, 11.5f), 1.05f, 2.15f, .0f, kPome * 1.4f, kMarbleW);
    arch(w, shifted(b, 0, .03f), w.x(room, 2, 3.2f), 1.05f, 2.15f, .0f, kIznik * 1.5f, kMarbleW);
    frieze(w, a, w.x(room, 0, 16.6f), w.x(room, 0, .6f), 3.9f, .03f);
    frieze(w, b, w.x(room, 2, .6f), w.x(room, 2, 16.6f), 3.9f, .03f);
    for (float u : { 5.0f, 8.6f, 12.2f }) {
        lanternAt(w, w.h.at(u, kCourtTop, 10.55f), u == 8.6f ? .9f : 1.5f,
                  u < 6   ? Vec3(.25f, .7f, .8f)
                  : u < 9 ? Vec3(.95f, .6f, .2f)
                          : Vec3(.85f, .2f, .15f));
        w.h.lamp(w.h.at(u, 3.4f, 9.6f), 62, 8);
    }
    w.person(6.7f, kFoot, 12.6f, kToFront, Act::Work, "carrying a tray of tea on three fingers");
    w.person(10.8f, kFoot, 9.0f, kToLeft, Act::Stand, "telling a bank manager the truth");
    w.person(10.0f, kFoot, 9.0f, kToRight, Act::Stand, "a bank manager in a sheet");
}
void hot(VenueHouse& w, int room) {
    const Vec3 o = w.h.at(kStone.x, kFoot, kStone.z);
    NyPart& q = w.h.things.at(o);
    lathe(q.of(K::Marble), o, { { 2.0f, 0 }, { 2.0f, .08f }, { 1.88f, .12f }, { 1.88f, .40f }, { 2.02f, .46f }, { 2.02f, .52f } }, kMarbleG, 8);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8, b = TWO_PI * (float)(i + 1) / 8;
        const Vec3 d(std::cos(a), 0, std::sin(a)), e(std::cos(b), 0, std::sin(b)), t = o + kUp * .52f;
        tri(q.of(K::Marble), kUp, t, t + d * 1.3f, t + e * 1.3f, i & 1 ? kMarbleW : kMarbleW * .9f);
        facing(q.of(K::Marble), kUp, t + d * 1.3f, t + d * 2.02f, t + e * 2.02f, t + e * 1.3f, i & 1 ? kSea * 1.1f : kMarbleG);
    }
    const Face s = w.stand(kStone.x, kFoot, kStone.z, kToFront);
    solidOn(w.s, s, -1.9f, 1.9f, 0, .52f, -.95f, .95f);
    solidOn(w.s, s, -.95f, .95f, 0, .52f, -1.9f, 1.9f);
    w.person(s, -.6f, .7f, Act::Sit, "being scrubbed until he shines");
    w.person(s, .7f, -.5f, Act::Sit, "steaming gently on the stone");
    w.person(s, -.6f, 2.35f, Act::Work, "scrubbing with a glove of goat hair", true);
    sit(w, s, .6f, 2.35f, "Lie on the hot stone");
    // Basins round the walls, each with a brass tap and a bowl, on a step of marble.
    for (int side = 1; side < 3; ++side) for (int i = 0; i < 3; ++i) {
        const float c = side == 1 ? w.x(room, 1, 16.6f + 3.2f * (float)i) : w.x(room, 2, 8.2f + 3.2f * (float)i);
        const Face f = shifted(w.wallOf(room, side), c, .05f);
        NyPart& z = w.thing(f);
        crate(z.of(K::Marble), f, -1.35f, 1.35f, 0, .36f, 0, .62f, kMarbleW * .9f, kNoFoot);
        lathe(z.of(K::Marble), f.at(0, .36f, .34f), { { .20f, 0 }, { .32f, .16f }, { .36f, .34f }, { .30f, .34f }, { .26f, .22f } }, kMarbleW, 12);
        rod(z.of(K::Plaster), f.at(0, .60f, .34f), f.at(0, .62f, .34f), .27f, .27f, kWaterCol, 12);
        rod(z.of(K::Bronze), f.at(0, 1.02f, 0), f.at(0, 1.02f, .30f), .022f, .022f, kBrass * 1.3f, 7);
        for (float x : { -.12f, .12f }) rod(z.of(K::Bronze), f.at(x, 1.06f, .0f), f.at(x, 1.06f, .08f), .035f, .035f, kBrass * 1.3f, 7);
        lathe(z.of(K::Bronze), f.at(.62f, .36f, .3f), { { .06f, 0 }, { .12f, .04f }, { .13f, .06f }, { .10f, .04f }, { 0, .02f } }, kBrass * 1.2f, 11);
        solidOn(w.s, f, -1.35f, 1.35f, 0, .40f, 0, .62f);
        solidOn(w.s, f, -.34f, .34f, .3f, .72f, 0, .66f);
        if (i != 1) w.person(f, .85f, .35f, Act::Sit, i ? "pouring water over his own head" : "humming, for the echo");
        arch(w, f, 0, .75f, 1.35f, .02f, side == 1 ? kIznik * 1.5f : kSea * 1.1f, kMarbleW);
    }
    domeIn(w, .5f * (6.2f + 16.8f), .5f * (kHotA + 25.5f), 5.47f, 4.3f, 4.0f, 2.45f, kSand * 1.05f, 3);
    for (float u : { 8.4f, 14.6f })
        for (float v : { 17.0f, 23.0f }) w.h.lamp(w.h.at(u, 3.4f, v), 60, 8, u < 10 ? Vec3(1.0f, .78f, .52f) : Vec3(.72f, .9f, .92f));
    w.h.lamp(w.h.at(kStone.x, 5.0f, kStone.z), 60, 8, kDay);
}
void plunge(VenueHouse& w, int room) {
    const Face f = w.stand(.5f * (kPoolU0 + kPoolU1), kFoot, .5f * (kPoolV0 + kPoolV1), kToFront);
    const float hu = .5f * (kPoolU1 - kPoolU0), hv = .5f * (kPoolV1 - kPoolV0);
    Mesh &m = w.h.form(3, 20).of(K::Stone), &c = w.h.form(3, 20).of(K::Plaster);
    for (float e : { -1.0f, 1.0f }) {
        crate(m, f, e < 0 ? -hu - .3f : hu, e < 0 ? -hu : hu + .3f, 0, .56f, -hv - .3f, hv + .3f, kMarbleW, kNoFoot);
        crate(m, f, -hu, hu, 0, .56f, e < 0 ? -hv - .3f : hv, e < 0 ? -hv : hv + .3f, kMarbleW, kNoFoot | kNoEnds);
    }
    flat(w.h, c, kPoolU0, kPoolU1, kPoolV0, kPoolV1, kPoolY, true, kWaterCol);
    for (int i = 0; i < 26; ++i) {
        const float x = -hu - .3f + .16f * (float)i;
        if (x + .14f > hu + .3f) break;
        panel(c, shifted(f, 0, hv + .3f), x, x + .14f, .12f, .40f, .004f, i % 3 == 0 ? kIznik * 1.4f : i % 3 == 1 ? kSea : kMarbleW);
    }
    solidOn(w.s, f, -hu - .3f, hu + .3f, 0, .56f, -hv - .3f, hv + .3f);
    look(w, f, .3f, hv + 1.1f, "The plunge. Colder than your aunt");
    w.person(f, -.8f, hv + .9f, Act::Look, "trying it with one toe", true);
    w.person(f, 1.0f, -hv + .3f, Act::Sit, "up to his neck, not speaking");
    const Face l = w.wallOf(room, 3), b = w.wallOf(room, 2);
    frieze(w, l, w.x(room, 3, 14.8f), w.x(room, 3, 25.3f), 2.7f, .03f);
    for (int i = 0; i < 3; ++i) shower(w, shifted(b, 0, .05f), w.x(room, 2, 1.4f + 1.6f * (float)i));
    for (int i = 0; i < 5; ++i) {
        const Vec3 p = w.wallOf(room, 0).at(w.x(room, 0, 5.4f - .35f * (float)i), 1.7f, 0);
        beam(w.of3(p, K::Bronze), p, p + w.wallOf(room, 0).n * .09f, .012f, kBrass);
    }
    for (float v : { 17.0f, 21.0f, 24.6f }) {
        lanternAt(w, w.h.at(3.2f, 3.8f, v), .35f, Vec3(.25f, .7f, .85f));
        w.h.lamp(w.h.at(3.2f, 2.6f, v), 45, 6.5f, Vec3(.6f, .88f, 1.0f));
    }
}
}

void hammam(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Hammam, out, plan, 731, 24, 42);
    const float W = plan.w, D = plan.deep, R = W - .4f, B = D - .4f;
    const int house = w.volume({ 0, W, 0, 7.4f, .4f, D }, K::Plaster, kSand * 1.05f, .6f);
    w.base(house, K::Marble, kMarbleG * .7f, .7f);
    Finish warm = finish(kSand, 1.35f, kIznik * 1.5f, Ground::Checks, kMarbleW, kIznik * 1.3f);
    warm.dress.dadoSkin = K::Paper; warm.dress.crown = .16f; warm.grain = .5f; warm.ceiling = kPaper * .9f;
    Finish cool = finish(kPaper * .95f, 1.6f, kSea * 1.1f, Ground::Checks, kMarbleW, kMarbleG);
    cool.dress.dadoSkin = K::Plaster; cool.dress.crown = .2f; cool.grain = .7f; cool.ceiling = kIznik * .8f;
    Finish wet = finish(kMarbleW * .92f, 0, kSea, Ground::Tiles, kMarbleG * 1.1f, kMarbleG);
    wet.dress.skin = K::Stone; wet.dress.crown = 0; wet.grain = .55f; wet.ceiling = kSand;
    const int lob = w.space({ .4f, 9.0f, kFoot, kLow, .8f, 6.6f }, warm, "Salt and Steam", .2f, .6f);
    const int tea = w.space({ 9.35f, R, kFoot, kLow, .8f, 6.6f }, warm, "Salt and Steam tea room", .17f, .75f);
    const int mid = w.space({ .4f, R, kFoot, kCourtTop, kCourtA, kCourtB }, cool, "Salt and Steam court", .2f, .5f);
    const int hot_ = w.space({ 6.2f, R, kFoot, kHotTop, kHotA, B }, wet, "Salt and Steam, the hot stone", .22f, .15f);
    const int cold = w.space({ .4f, 5.85f, kFoot, 3.8f, kHotA, B }, wet, "Salt and Steam, the plunge", .18f, .2f);
    w.entrance(house, lob, 0, 4.7f, 6.5f, 2.5f, kSea);
    w.glass(tea, 0, 10.4f, 15.8f, .9f, 3.3f, 6, 3, kSea);
    w.door(lob, 1, 4.6f, 6.0f, 2.2f, kWalnut);
    w.door(lob, 2, 4.8f, 6.4f, 2.4f, kMarbleW, .06f);
    w.door(mid, 2, 10.7f, 12.3f, 2.2f, kMarbleW, .06f);
    w.door(mid, 2, 2.4f, 4.0f, 2.2f, kMarbleW, .06f);
    w.door(cold, 1, 22.6f, 24.0f, 2.2f, kMarbleW, .06f);
    w.raise();

    // ---- the front: stripes of two stones, a great horseshoe, tiles, a dome over the roof
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(6, 0, 0));
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 3; ++k) {
            static const float x0[3] = { 0, 7.8f, 16.0f }, x1[3] = { 3.35f, 10.2f, 17.2f };
            bar(s.of(K::Stone), o, x0[k], x1[k], .75f + .72f * (float)i, 1.08f + .72f * (float)i, 0, .03f, kPome * .9f + kSand * .25f, 0);
        }
    {
        const Face f = shifted(o, 5.6f, .05f);
        for (int ring = 0; ring < 2; ++ring) for (int i = 0; i < 15; ++i) {
                const float t = -.3f + (PI + .6f) * (float)i / 15, e = -.3f + (PI + .6f) * (float)(i + 1) / 15, r0 = 1.55f + .42f * (float)ring,
                            r1 = r0 + .40f;
                auto at = [&](float r, float a) { return f.at(r * std::cos(a), 2.55f + r * std::sin(a), .04f * (float)(1 - ring)); };
                facing(s.of(K::Plaster), f.n, at(r0, t), at(r0, e), at(r1, e), at(r1, t),
                       ring ? (i & 1 ? kIznik * 1.5f : kSea) : (i & 1 ? kPome * 1.3f : kMarbleW));
        }
        for (float e : { -1.72f, 1.72f }) {
            lathe(s.of(K::Stone), f.at(e, 0, .18f),
                  { { .19f, 0 }, { .19f, .14f }, { .12f, .22f }, { .11f, 1.85f }, { .20f, 2.05f }, { .20f, 2.18f } }, kMarbleW, 12);
            w.s.out.solid(f.at(e, 1.1f, .18f), Vec3(.12f, 1.1f, .12f), Surface::Stone);
        }
    }
    bar(s.of(K::Plaster), o, .3f, W - .3f, 5.15f, 5.95f, 0, .05f, kIznik * 1.3f, 0);
    named(s.of(K::Bronze), o, .5f * W, 5.32f, .46f, 14.0f, "SALT AND STEAM BATHS", .06f, kBrass * 1.5f);
    course(w, o, 0, W, 6.1f, .2f, .2f, kMarbleW);
    course(w, o, 0, W, 6.95f, .45f, .4f, kSand);
    for (int i = 0; i < 17; ++i) {
        const float x = .6f + 1.0f * (float)i;
        tri(s.of(K::Stone), o.n, o.at(x - .32f, 8.0f, -.04f), o.at(x + .32f, 8.0f, -.04f), o.at(x, 8.6f, -.04f), kSand * 1.1f);
        tri(s.of(K::Stone), o.n * -1.0f, o.at(x - .32f, 8.0f, -.04f), o.at(x + .32f, 8.0f, -.04f), o.at(x, 8.6f, -.04f), kSand);
    }
    domeOut(w, 11.5f, 20.0f, 4.4f, 7.4f, 3.3f);
    domeOut(w, 8.6f, 10.5f, 2.4f, 7.4f, 1.8f);
    domeOut(w, 3.1f, 20.0f, 1.9f, 7.4f, 1.4f);
    w.s.lamp(o.at(5.6f, 2.8f, .9f), 70, 8);
    w.person(o, 8.6f, 1.0f, Act::Stand, "pink, damp, lighting a cigar");
    w.person(o, 12.6f, 1.1f, Act::Look, "looking in at the tea", true);

    frontRooms(w, lob, tea);
    court(w, mid);
    hot(w, hot_);
    plunge(w, cold);
    w.label("Salt and Steam Baths", .5f * W, 14);
}

void hammamMoves(VenueMoves& m) {
    int ring, drops, cloud, fall, glint, trickle;
    {
        NyPart q;
        lathe(q.of(K::Plaster), Vec3(), { { .94f, 0 }, { .97f, .006f }, { 1.0f, .0f } }, kWaterCol * 1.7f, 20);
        ring = m.add(std::move(q), 24);
    }
    {
        NyPart q;                                                  // a crown of drops leaving the upper bowl; it falls and starts again
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14;
            ball(q.of(K::Plaster), Vec3(std::cos(a), 0, std::sin(a)), Vec3(.035f, .06f, .035f), kWaterCol * 1.8f + Vec3(.1f, .1f, .1f), 3, 5);
        }
        drops = m.add(std::move(q), 22);
    }
    {
        NyPart q;
        for (int i = 0; i < 7; ++i) {
            const float a = .9f * (float)i;
            ball(q.of(K::Plaster), Vec3(.30f * std::cos(a), .06f * (float)(i % 3), .30f * std::sin(a)), Vec3(.30f, .17f, .26f),
                 Vec3(.60f, .60f, .57f), 4, 8);
        }
        cloud = m.add(std::move(q), 26);
    }
    { NyPart q; rod(q.of(K::Plaster), Vec3(0, -.42f, .02f), Vec3(0, 0, 0), .012f, .016f, kWaterCol * 1.9f, 6); fall = m.add(std::move(q), 18); }
    {
        NyPart q;                                                  // light off the water, wandering
        Dice g(17);
        for (int i = 0; i < 26; ++i) {
            const float a = g.in(0, PI), l = g.in(.10f, .32f), x = g.in(-1.5f, 1.5f), z = g.in(-2.9f, 2.9f);
            const Vec3 d(std::cos(a) * l, 0, std::sin(a) * l), s(-std::sin(a) * .018f, 0, std::cos(a) * .018f), c(x, 0, z);
            facing(q.of(K::Plaster), kUp, c - d, c + s, c + d, c - s, kWaterCol * 1.9f);
        }
        glint = m.add(std::move(q), 26);
    }
    { NyPart q; ball(q.of(K::Plaster), Vec3(), Vec3(.02f, .035f, .02f), kWaterCol * 1.9f, 3, 5); trickle = m.add(std::move(q), 16); }
    m.each([=](VenueNow& n) {
        for (int i = 0; i < 3; ++i) {
            const float p = frac(n.t / 2.7f + (float)i / 3);
            n.at(ring, kFountain.x, kFoot + .362f, kFountain.z, 0, .30f + .58f * p);
        }
        for (int i = 0; i < 4; ++i) {                              // from the top bowl to the next, from that into the pool
            const float p = frac(1.5f * n.t + .25f * (float)i), a = .3f * (float)i;
            n.at(drops, kFountain.x, kFoot + 1.60f - .42f * p * p, kFountain.z, a, .20f + .10f * p);
            n.at(drops, kFountain.x, kFoot + 1.17f - .78f * p * p, kFountain.z, a + 1, .47f + .20f * p);
        }
        if (n.eye.z < 11) return;
        for (int i = 0; i < 9; ++i) {                              // steam off the stone goes up into the dome
            const float s = n.t / 9 + spread((uint32_t)i), p = frac(s), a = TWO_PI * spread((uint32_t)i * 3 + (uint32_t)whole(s) * 11),
                        r = 2.4f * spread((uint32_t)i * 5 + (uint32_t)whole(s) * 7);
            n.at(cloud, kStone.x + r * std::cos(a), kFoot + .8f + 4.4f * p, kStone.z + r * std::sin(a), a + .3f * n.t,
                 std::max(.03f, 1.15f * std::sin(PI * p)));
        }
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < 3; ++i) {    // the taps are never quite shut
                const float u = side ? 8.2f + 3.2f * (float)i : 16.8f - .05f - .30f, v = side ? 25.5f - .05f - .30f : 16.6f + 3.2f * (float)i;
                if ((i + side) % 2 == 0)
                    n.at(fall, u, kFoot + 1.02f, v, side ? 0 : HALF_PI);
                else {
                    const float p = frac(1.3f * n.t + .4f * (float)i);
                    n.at(trickle, u, kFoot + 1.0f - .38f * p * p, v);
                }
            }
        const float cu = .5f * (kPoolU0 + kPoolU1), cv = .5f * (kPoolV0 + kPoolV1);
        n.at(glint, cu + .12f * std::sin(.5f * n.t), kPoolY + .008f, cv + .15f * std::cos(.37f * n.t));
        n.at(glint, cu + .12f * std::cos(.43f * n.t), kPoolY + .012f, cv - .15f * std::sin(.6f * n.t), PI);
        for (int i = 0; i < 3; ++i) {
            const float s = n.t / 4 + .33f * (float)i, p = frac(s);
            const uint32_t k = (uint32_t)whole(s) * 3 + (uint32_t)i;
            n.at(ring, cu + 1.9f * (spread(k) - .5f), kPoolY + .016f + .002f * (float)i, cv + 4.0f * (spread(k + 77) - .5f), 0, .05f + .55f * p);
        }
    });
}

} } // namespace pm::nyven
