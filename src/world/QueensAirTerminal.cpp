// QueensAirTerminal.cpp - the terminal of Marsh Point: cream and sea green, long
// lines and rounded ends, the year aeroplanes were still a wonder. A hall with a
// painted wall all round it, desks, a board, a line to be searched in, a cafe, a
// lounge the length of the building with the aeroplanes behind its glass, a belt
// where bags come round, and a stair to a roof to watch from.
//
// In the plan of the building u runs east from x = 2900, v north from z = 1774.
#include "QueensAir.h"
#include "NyCivicThings.h"

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
struct Toss {                                      // chance, the same every time
    uint32_t s;
    explicit Toss(uint32_t seed) : s(seed | 1u) { for (int i = 0; i < 4; ++i) nykit::rnd(s); }
    float in(float a, float b) { return nykit::pick(s, a, b); }
    bool  chance(float p) { return nykit::rnd(s) < p; }
    template <class T, int N> const T& of(const T (&a)[N]) { return a[nykit::dice(s, N)]; }
};
const Vec3 kStucco(.64f, .60f, .50f), kSea(.10f, .30f, .31f), kSeaPale(.36f, .50f, .47f), kTerrazzo(.50f, .47f, .41f), kTerrazzoDark(.20f, .27f,
    .26f), kOrange(.62f, .26f, .05f), kAlu(.55f, .57f, .58f);

// ---- the painting: from a paper balloon to a jet, over the towns below it ----------
void balloon(Mesh& m, const Face& f, float x, float y, float r, float d, const Vec3& a, const Vec3& b) {
    const int n = 12;
    for (int i = 0; i < n; ++i) {
        const float s = TWO_PI * (float)i / (float)n, e = TWO_PI * (float)(i + 1) / (float)n;
        tri(m, f.n, f.at(x, y, d), f.at(x + r * std::sin(s), y + r * std::cos(s), d), f.at(x + r * std::sin(e), y + r * std::cos(e), d),
            i / 2 & 1 ? a : b);
    }
    panel(m, f, x - .16f * r, x + .16f * r, y - 1.65f * r, y - 1.42f * r, d, kWalnut * 1.6f);
    for (float e : { -1.0f, 1.0f }) tri(m, f.n, f.at(x + e * .14f * r, y - 1.42f * r, d), f.at(x + e * .17f * r, y - 1.42f * r, d),
        f.at(x + e * .62f * r, y - .74f * r, d), kWalnut);
}
// A flying machine from the side, `era` 0 cloth and wire to 3 swept and silver; way: which way it goes.
void flyer(Mesh& m, const Face& f, float x, float y, float size, float way, int era, float d, const Vec3& col) {
    auto P = [&](float a, float b) { return f.at(x + way * a * size, y + b * size, d); };
    auto poly = [&](std::initializer_list<Vec3> q, const Vec3& c) { const Vec3* p = q.begin(); for (size_t i = 1; i + 1 < q.size(); ++i) tri(m, f.n,
        p[0], p[i], p[i + 1], c); };
    if (era == 0) {
        for (float h : { -.10f, .20f }) poly({ P(-.30f, h), P(.35f, h + .02f), P(.35f, h + .06f), P(-.30f, h + .04f) }, col);
        for (float a : { -.22f, .02f, .27f }) poly({ P(a, -.08f), P(a + .02f, -.08f), P(a + .02f, .21f), P(a, .21f) }, kWalnut);
        poly({ P(-1.0f, .02f), P(.1f, -.03f), P(.1f, .02f), P(-1.0f, .05f) }, kWalnut * 1.5f);
        poly({ P(-1.05f, -.02f), P(-.85f, -.02f), P(-.9f, .22f), P(-1.05f, .20f) }, col);
        return;
    }
    const float sweep = era == 3 ? .5f : .08f;
    poly({ P(-1.0f, .06f), P(-.5f, -.10f), P(.7f, -.11f), P(.98f, -.02f), P(.80f, .09f), P(-.4f, .11f) }, col);
    poly({ P(-1.0f, .05f), P(-.72f, .08f), P(-.92f - .2f * sweep, .42f), P(-1.12f - .2f * sweep, .42f) }, col * .8f);
    poly({ P(.25f, -.04f), P(-.12f, -.05f), P(-.35f - sweep, -.40f), P(-.12f - sweep, -.40f) }, col * .65f);
    if (era < 3) for (int i = 0; i < era; ++i) poly({ P(.22f - .16f * (float)i, -.16f - .11f * (float)i), P(.42f - .16f * (float)i,
        -.16f - .11f * (float)i), P(.42f - .16f * (float)i, -.08f - .11f * (float)i), P(.22f - .16f * (float)i, -.08f - .11f * (float)i) },
        col * .5f);
    for (int i = 0; i < 7; ++i) poly({ P(.50f - .15f * (float)i, .0f), P(.56f - .15f * (float)i, .0f), P(.56f - .15f * (float)i, .045f),
        P(.50f - .15f * (float)i, .045f) }, kSlate);
}
void mural(Works& w, const Face& f, float len, float y0, float y1, int wall) {
    Toss g(0x3A11u + (uint32_t)wall * 97u);
    const float high = y1 - y0;
    for (float x = 0; x < len - .1f; x += 14.8f) {                   // skies: bands from dusk to noon as one walks round
        Mesh& m = w.h.shells.at(f.at(x + 5, 0, 1)).of(K::Plaster);
        const float a = x, b = std::min(len, x + 14.8f), t = (float)wall * .25f + .25f * x / len;
        const Vec3 top = lerp(Vec3(.09f, .19f, .33f), Vec3(.20f, .42f, .56f), t), low = lerp(Vec3(.62f, .32f, .14f), Vec3(.62f, .60f, .44f), t);
        for (int i = 0; i < 6; ++i) panel(m, f, a, b, y0 + high * (float)i / 6, y0 + high * (float)(i + 1) / 6, .012f, lerp(low, top, (float)i / 5));
    }
    auto sheet_ = [&](float x) -> Mesh& { return w.h.shells.at(f.at(x, 0, 1)).of(K::Plaster); };
    // Far hills, then a town or a harbour along the foot, then those who look up.
    for (float x = 0; x < len; x += 3.7f) { const float h = g.in(.35f, .8f), e = std::min(len, x + 6.2f); tri(sheet_(x), f.n, f.at(x, y0, .018f),
        f.at(e, y0, .018f), f.at(.5f * (x + e), y0 + h, .018f), Vec3(.20f, .30f, .30f)); }
    for (float x = .2f; x < len - 1.2f;) {
        const float wide = g.in(.35f, .95f), h = g.in(.3f, wall == 2 ? 1.55f : 1.05f);
        const Vec3 c = g.chance(.5f) ? Vec3(.34f, .24f, .17f) * g.in(.7f, 1.2f) : Vec3(.24f, .30f, .32f) * g.in(.7f, 1.3f);
        Mesh& m = sheet_(x);
        panel(m, f, x, x + wide, y0, y0 + h, .024f, c);
        if (h > .8f) panel(m, f, x + .25f * wide, x + .75f * wide, y0 + h, y0 + h + .18f, .024f, c * 1.2f);
        for (float yy = y0 + .14f; yy < y0 + h - .1f; yy += .24f) for (float a = x + .09f; a < x + wide - .1f;
            a += .22f) if (g.chance(.36f)) panel(m, f, a, a + .09f, yy, yy + .12f, .028f, Vec3(.66f, .50f, .22f));
        x += wide + g.in(.02f, .6f);
    }
    const float sun = len * (.2f + .17f * (float)wall);
    for (int i = 0; i < 18; ++i) { const float a = PI * (float)i / 18, b = PI * (float)(i + 1) / 18, r = i & 1 ? 1.6f : 1.05f;
        tri(sheet_(sun), f.n, f.at(sun, y0 + .4f * high, .015f), f.at(sun + r * std::cos(a), y0 + .4f * high + r * std::sin(a), .015f),
        f.at(sun + r * std::cos(b), y0 + .4f * high + r * std::sin(b), .015f), Vec3(.68f, .52f, .20f)); }
    for (int i = 0; i < (int)(len / 4.5f); ++i) { const float x = g.in(1.5f, len - 1.5f), y = y0 + high * g.in(.62f, .93f); for (int j = 0; j < 3;
        ++j) panel(sheet_(x), f, x - .7f + .2f * (float)j, x + .7f - .24f * (float)j, y + .075f * (float)j, y + .06f + .075f * (float)j, .017f,
        Vec3(.64f, .60f, .52f)); }
    const float step = 5.6f;
    int k = 0;
    for (float x = 2.6f; x < len - 2; x += step, ++k) {
        const float y = y0 + high * g.in(.52f, .74f);
        if (wall == 3 || (wall == 0 && k < 3)) {
            if (k & 1) flyer(sheet_(x), f, x, y, 1.1f, 1, 0, .032f, Vec3(.62f, .56f, .42f));
            else balloon(sheet_(x), f, x, y + .15f, .52f, .032f, k & 2 ? kOrange : Vec3(.52f, .08f, .06f), Vec3(.64f, .58f, .42f));
        } else flyer(sheet_(x), f, x, y, 1.25f + .2f * (float)(k % 2), 1, wall == 2 ? 1 + k % 3 : wall == 1 ? 3 : 1 + (k & 1), .032f,
            k % 3 ? kAlu : k & 1 ? kSea * 1.4f : Vec3(.56f, .12f, .07f));
    }
    for (int i = 0; i < 2; ++i) bar(w.h.shells.at(f.at(.5f * len, 0, 1)).of(K::Metal), f, .02f, len - .02f, i ? y1 : y0 - .10f, i ? y1 + .10f : y0,
        0, .06f, kBrass * 1.1f);
}

void departures(Works& w, const Face& f, float cx, float y) {
    NyPart& q = w.h.form(90, 20);
    const float half = 6.4f, high = 3.0f;
    crate(q.of(K::Metal), f, cx - half - .15f, cx + half + .15f, y - .15f, y + high + .15f, 0, .16f, kSea * .8f, 0);
    panel(q.of(K::Enamel), f, cx - half, cx + half, y, y + high, .165f, kBlack * .8f);
    print(q.glow, f, cx - half + .25f, y + high - .42f, .28f, "DEPARTURES", .175f, Vec3(1, .85f, .45f));
    struct Row { const char *time, *to, *gate, *say; const char* flight; };
    const Row row[6] = { { "0915", "LAKE HARBOR", "5", "BOARDING", queenspart::flightName(0) }, { "0930", "CAPE MERCY", "3", "ON TIME", queenspart::flightName(1) }, { "0940", "PORT ALDER", "2", "ON TIME", queenspart::flightName(2) }, { "0955", "WHITE RIVER", "4", "ON TIME", queenspart::flightName(4) },
                         { "1010", "SAN CORVO", "5", "LATE", "LK 318" }, { "1105", "PINE ISLAND", "4", "CANCELLED", "TY 12" } };
    for (int i = 0; i < 6; ++i) {
        const float yy = y + high - .86f - .37f * (float)i;
        const Vec3 c = row[i].say[0] == 'C' ? Vec3(1, .2f, .1f) : row[i].say[0] == 'L' ? Vec3(1, .55f, .1f) : row[i].say[0] == 'B' ? Vec3(.3f, 1,
            .45f) : Vec3(.95f, .92f, .80f), ink(.95f, .92f, .80f);
        print(q.glow, f, cx - half + .25f, yy, .19f, row[i].time, .175f, ink); print(q.glow, f, cx - half + 1.5f, yy, .19f, row[i].flight, .175f,
            ink); print(q.glow, f, cx - half + 3.5f, yy, .19f, row[i].to, .175f, ink);
        print(q.glow, f, cx - half + 8.2f, yy, .19f, row[i].gate, .175f, ink); print(q.glow, f, cx - half + 9.4f, yy, .19f, row[i].say, .175f, c);
        panel(q.of(K::Metal), f, cx - half + .15f, cx + half - .15f, yy - .065f, yy - .055f, .170f, kSlate * 1.5f);
    }
}
// Bags of any colour on a belt or a floor.
void bag(Mesh& m, const Vec3& c, float yaw, Toss& g) {
    static const Vec3 col[6] = { { .08f, .10f, .18f }, { .40f, .06f, .05f }, { .20f, .23f, .20f }, { .34f, .22f, .11f }, { .05f, .05f, .06f },
        { .08f, .28f, .30f } };
    const Vec3 r(std::cos(yaw), 0, -std::sin(yaw)), f(std::sin(yaw), 0, std::cos(yaw));
    const float a = g.in(.26f, .38f), b = g.in(.17f, .25f), h = g.in(.10f, .16f);
    const Vec3 k = g.of(col);
    block(m, c + kUp * h, r * a, kUp * h, f * b, k);
    block(m, c + kUp * (h * 1.02f), r * .03f, kUp * (h * 1.02f), f * (b + .006f), k * .5f + Vec3(.1f, .09f, .07f));
}
void seatRow(Works& w, float u, float v, float turn, int n, const Vec3& col) {       // joined seats on a beam
    const Face f = w.stand(u, kFoot, v, turn);
    NyPart& q = w.thing(f);
    const float half = .31f * (float)n;
    crate(q.of(K::Metal), f, -half, half, .30f, .35f, -.05f, .05f, kAlu, 0);
    for (float e : { -.7f * half, .7f * half }) { crate(q.of(K::Metal), f, e - .03f, e + .03f, 0, .30f, -.03f, .03f, kAlu, 0);
        crate(q.of(K::Metal), f, e - .03f, e + .03f, 0, .03f, -.26f, .26f, kAlu, kNoFoot); }
    for (int i = 0; i < n; ++i) {
        const float x = -half + .62f * ((float)i + .5f);
        crate(q.of(K::Plaster), f, x - .26f, x + .26f, .38f, .45f, -.22f, .26f, col, 0);
        block(q.of(K::Plaster), f.at(x, .70f, -.27f), f.r * .26f, kUp * .25f - f.n * .06f, f.n * .035f + kUp * .008f, col);
    }
    solidOn(w.s, f, -half, half, 0, .44f, -.30f, .28f, Surface::Metal);
}
}

static void buildTerminal(NyDetail& out) {
    using namespace queenspart::air;
    Plan plan{ NyBlock(), Plan::West };
    plan.o = Vec3(kTermX0, 0, kTermZ0); plan.r = Vec3(1, 0, 0); plan.in = Vec3(0, 0, 1);
    plan.w = kTermX1 - kTermX0; plan.deep = kWallZ - kTermZ0;
    Works w(out, plan, 40113, 33, 58);
    const float W = plan.w, D = plan.deep, deck = 5.6f;
    const int middle = w.volume({ 60, 120, 0, 10.4f, 0, 28 }, K::Plaster, kStucco, .8f), west = w.volume({ 0, 60, 0, deck, 3, 28 }, K::Plaster,
        kStucco, .7f), east = w.volume({ 120, W, 0, deck, 3, 28 }, K::Plaster, kStucco, .7f),
              air_ = w.volume({ 0, W, 0, deck, 28, D }, K::Plaster, kStucco, 0, false);
    for (int v : { middle, west, east, air_ }) w.base(v, K::Stone, kSea * .8f, .7f);

    Finish hallF = finish(kCream, 1.3f, kSeaPale, Ground::Checks, kTerrazzo, kTerrazzo * .86f);
    hallF.dress.dadoSkin = K::Stone;
    hallF.grain = 1.95f;
    Finish plain = finish(kWhitewash, 1.1f, kSeaPale, Ground::Tiles, kTerrazzo * .9f, Vec3());
    plain.dress.dadoSkin = K::Plaster;
    plain.grain = 1.4f;
    Finish loungeF = finish(kCream, 0, kSea, Ground::Carpet, Vec3(.09f, .19f, .20f), Vec3());
    Finish cafeF = finish(Vec3(.56f, .36f, .20f), 1.1f, kSea, Ground::Checks, Vec3(.60f, .58f, .50f), Vec3(.12f, .14f, .14f));
    cafeF.dress.dadoSkin = K::Plaster;
    cafeF.grain = .8f;
    const int hall = w.space({ 60.4f, 119.6f, kFoot, 9.5f, .4f, 21.4f }, hallF, "Departures hall", .38f, .4f),
        stair = w.space({ 100.4f, 118.4f, kFoot, 8.7f, 21.9f, 27.5f }, plain, "Stair to the roof", .28f, .5f),
              gateRoom = w.space({ 84, 97, kFoot, 3.6f, 21.9f, 27.5f }, plain, "Security", .24f, .6f), cafe = w.space({ 34, 59.6f, kFoot, 4.7f, 3.4f,
                  27.5f }, cafeF, "The Windsock cafe", .28f, .55f),
              claim = w.space({ 120.4f, 158, kFoot, 4.7f, 3.4f, 27.5f }, plain, "Baggage claim", .26f, .5f);
    const float cut[4] = { 1, 60, 120, W - 1 };
    int lounge[3];
    for (int i = 0; i < 3; ++i) lounge[i] = w.space({ cut[i], cut[i + 1], kFoot, 5.0f, 28.4f, D - .4f }, loungeF, "Gate lounge", .42f, .5f);
    w.bare(lounge[0], 1); w.bare(lounge[1], 3); w.bare(lounge[1], 1); w.bare(lounge[2], 3);

    for (float u : { 78.4f, 90.0f, 101.6f }) w.door(hall, 0, u - 1.3f, u + 1.3f, 2.8f, kSea, .14f);
    w.door(hall, 2, 88.7f, 92.3f, 2.5f, kSea, .16f); w.door(hall, 2, 100.9f, 102.5f, 2.5f, kSea, .14f);
    w.door(hall, 3, 10.8f, 13.6f, 2.7f, kSea, .14f); w.door(hall, 1, 10.8f, 13.6f, 2.7f, kSea, .14f);
    w.door(gateRoom, 2, 88.7f, 92.3f, 2.5f, kSea, .14f); w.door(claim, 2, 140, 142.6f, 2.5f, kSea, .14f); w.door(claim, 0, 138, 140.6f, 2.6f, kSea,
        .14f);
    w.door(lounge[0], 2, 6.9f, 9.1f, 2.4f, kAlu, .12f); w.door(lounge[1], 2, 85.9f, 88.1f, 2.4f, kAlu, .12f); w.door(lounge[2], 2, 164.9f, 167.1f,
        2.4f, kAlu, .12f);
    w.hatch(stair, 2, 113.2f, 115.4f, deck, deck + 2.3f, kSea, .12f);

    for (float u : { 65.0f, 71.4f, 84.2f, 95.8f, 108.4f, 115.0f }) w.window(middle, 0, u - 1.7f, u + 1.7f, 1.1f, 5.4f, 3, 4, kSea, kStucco * 1.05f);
    w.windows(west, 0, 2, 32, 6, 3.6f, 1.2f, 3.6f, 4, 2, kSea, kStucco); w.windows(west, 0, 35, 59, 4, 4.4f, 1.0f, 3.8f, 4, 2, kSea, kStucco);
    w.windows(east, 0, 121, 137, 3, 3.8f, 1.2f, 3.6f, 4, 2, kSea, kStucco); w.windows(east, 0, 142, 178, 7, 3.6f, 1.2f, 3.6f, 4, 2, kSea, kStucco);
    const float span[4][3] = { { 1.2f, 6.5f, 1 }, { 9.5f, 85.5f, 14 }, { 88.5f, 164.5f, 14 }, { 167.5f, 178.8f, 2 } };
    for (const auto& a : span) w.windows(air_, 2, a[0], a[1], (int)a[2], .89f * (a[1] - a[0]) / a[2], .75f, 4.4f, 3, 2, kAlu, kStucco);
    for (int v : { middle }) for (int side : { 1, 3 }) w.windows(v, side, 1.5f, 27, 6, 2.6f, 6.6f, 9.2f, 3, 3, kSea, kStucco);
    w.raise();

    // ================= outside: bands along it, fins over the doors, rounded ends ==============
    const Face front = w.outer(middle, 0), fw = w.outer(west, 0), fe = w.outer(east, 0), back = w.outer(air_, 2);
    Mesh &metal = w.s.of(K::Metal), &body = w.s.of(K::Plaster);
    for (int i = 0; i < 3; ++i) {
        const float y = 4.25f + .34f * (float)i;
        bar(metal, fw, 0, fw.len, y, y + .13f, 0, .07f, kSea); bar(metal, fe, 0, fe.len, y, y + .13f, 0, .07f, kSea);
        bar(metal, back, 0, back.len, y + .32f, y + .44f, 0, .07f, kSea);
        bar(metal, front, 0, front.len, 8.9f + .34f * (float)i, 9.03f + .34f * (float)i, 0, .08f, kSea);
    }
    for (int side = 0; side < 2; ++side) {                           // half a drum at either end, a ribbon of glass round it
        const float s = side ? 1.0f : -1.0f, r = 7.6f;
        const Vec3 c = plan.at(side ? W : 0, 0, 11);
        for (int i = 0; i < 12; ++i) {
            const float a = PI * (float)i / 12, b = PI * (float)(i + 1) / 12;
            const Vec3 p = Vec3(s * std::sin(a), 0, std::cos(a)) * r, q = Vec3(s * std::sin(b), 0, std::cos(b)) * r, o = normalize(p + q);
            auto ring = [&](Mesh& m, float y0, float y1, float k, const Vec3& col) { facing(m, o, c + p * k + kUp * y0, c + q * k + kUp * y0,
                c + q * k + kUp * y1, c + p * k + kUp * y1, col); };
            ring(w.s.of(K::Stone), 0, .7f, 1, kSea * .8f); ring(body, .7f, 1.2f, 1, kStucco); ring(w.s.body.glow, 1.2f, 3.6f, .975f, kRoom * 1.2f);
            ring(body, 3.6f, 6.3f, 1, kStucco);
            for (int j = 0; j < 3; ++j) { ring(metal, 4.25f + .34f * (float)j, 4.38f + .34f * (float)j, 1.012f, kSea);
                facing(metal, kUp, c + p + kUp * (4.38f + .34f * (float)j), c + q + kUp * (4.38f + .34f * (float)j),
                c + q * 1.012f + kUp * (4.38f + .34f * (float)j), c + p * 1.012f + kUp * (4.38f + .34f * (float)j), kSea); }
            facing(body, kUp, c + p * .975f + kUp * 1.2f, c + q * .975f + kUp * 1.2f, c + q + kUp * 1.2f, c + p + kUp * 1.2f, kStucco);
            facing(body, -kUp, c + p * .975f + kUp * 3.6f, c + q * .975f + kUp * 3.6f, c + q + kUp * 3.6f, c + p + kUp * 3.6f, kStucco * .8f);
            beam(metal, c + p * .985f + kUp * 1.2f, c + p * .985f + kUp * 3.6f, .05f, kSea);
            tri(w.s.of(K::Stone), kUp, c + kUp * 6.3f, c + p + kUp * 6.3f, c + q + kUp * 6.3f, kRoof);
        }
        w.s.solid(side ? W : -5.4f, side ? W + 5.4f : 0, 0, 6.3f, 5.6f, 16.4f); w.s.solid(side ? W + 5.4f : -7.4f, side ? W + 7.4f : -5.4f, 0, 6.3f,
            8, 14);
    }
    // The canopy over the way in, its edge rounded and lit from below.
    const float c0 = 66, c1 = 114, cv = -5.4f, cy = 3.7f;
    w.s.box(body, c0, c1, cy, cy + .34f, cv, -.02f, kStucco * 1.05f, &kRoof);
    for (float u : { c0, c1 }) lathe(body, plan.at(u, cy, .5f * cv - .01f), { { 0, 0 }, { 2.69f, 0 }, { 2.69f, .34f }, { 0, .34f } },
        kStucco * 1.05f, 24);
    bar(metal, front, c0 - 60, c1 - 60, cy + .08f, cy + .26f, -cv, -cv + .05f, kSea);
    for (int i = 0; i < 12; ++i) {
        const float u = lerpf(c0 + 1, c1 - 1, (float)i / 11);
        NyPart& q = w.s.fine.at(plan.at(u, 0, -3));
        facing(q.glow, -kUp, plan.at(u - .5f, cy - .012f, -4.4f), plan.at(u + .5f, cy - .012f, -4.4f), plan.at(u + .5f, cy - .012f, -1),
            plan.at(u - .5f, cy - .012f, -1), kWarm * .55f);
        if (i % 3 == 0) { rod(q.of(K::Metal), plan.at(u, 0, -4.7f), plan.at(u, cy, -4.7f), .14f, .14f, kAlu, 12);
            w.s.solid(u - .14f, u + .14f, 0, cy, -4.84f, -4.56f, Surface::Metal); }
        if (i % 4 == 1) w.s.lamp(plan.at(u, cy - .3f, -3), 240, 16);
    }
    for (int i = 0; i < 5; ++i) {                                    // fins up the middle, the tallest in the centre
        const float u = 90 + 2.2f * (float)(i - 2), top = 14.6f - 1.3f * (float)std::abs(i - 2);
        w.s.box(body, u - .22f, u + .22f, 5.7f, top, -.55f, .34f, kStucco * 1.08f);
        w.s.box(metal, u - .24f, u + .24f, top, top + .18f, -.57f, .36f, kSea);
    }
    {
        NyPart& q = w.s.body;
        named(q.glow, front, 30, 6.15f, 1.35f, 30, "MARSH POINT", 1.0f, Vec3(1, .55f, .22f));
        for (float x : { 16.5f, 20.6f, 24.0f, 36.0f, 39.4f, 43.5f }) bar(metal, front, x - .04f, x + .04f, 5.7f, 6.2f, 0, 1.0f, kSea);
        bar(metal, front, 15.5f, 44.5f, 5.95f, 6.05f, .85f, 1.05f, kSea);
        letters(q.of(K::Metal), front, 9.5f, 7.4f, .62f, "AIRFIELD", .06f, kSea, .15f); letters(q.of(K::Metal), front, 50.5f, 7.4f, .62f, "EST 1938",
            .06f, kSea, .15f);
        // Wings over the clock: feathers fanned out to both sides.
        const Face crest = front.moved(30, .58f);
        for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 6; ++i) {
            const float a = .12f + .16f * (float)i, l = 3.4f - .32f * (float)i;
            const Vec3 d = crest.r * (s * std::cos(a)) + kUp * std::sin(a), e = cross(d, crest.n) * .13f,
                o = crest.at(s * .8f, 10.4f - .02f * (float)i, .03f + .03f * (float)i);
            block(q.of(K::Bronze), o + d * (.5f * l), d * (.5f * l), e, crest.n * .02f, kBrass * (i & 1 ? 1.1f : 1.3f));
        }
        clockOn(w, crest, 0, 10.4f, .95f);
    }
    letters(w.s.body.glow, back, back.len - 90, 6.7f, 1.2f, "MARSH POINT", -.5f, Vec3(1, .55f, .22f), .15f);
    roofPlant(w.s, 62, 84, 3, 20, 10.4f, 2, false); roofPlant(w.s, 6, 50, 6, 24, deck, 3, false); roofPlant(w.s, 124, 172, 6, 24, deck, 3, false);
    // The chute the bags slide out by, over the road's edge.
    {
        const Face f = w.outer(air_, 2);
        const float x = f.len - (kBeltX - kTermX0);
        NyPart& q = w.s.fine.at(f.at(x, 0, 1));
        crate(q.of(K::Metal), f, x - 3.2f, x + 3.2f, 2.9f, 3.05f, .02f, 2.6f, kSea, 0);
        crate(q.of(K::Metal), f, x - 2.6f, x + 2.6f, .55f, .72f, .02f, 1.5f, kSlate, 0);
        for (float e : { -2.4f, 2.4f }) crate(q.of(K::Metal), f, x + e - .06f, x + e + .06f, 0, .55f, 1.2f, 1.32f, kAlu, kNoFoot);
        for (int i = 0; i < 12; ++i) crate(q.of(K::Plaster), f, x - 1.5f + .25f * (float)i, x - 1.27f + .25f * (float)i, .74f, 1.75f, .02f, .06f,
            kRubber * 1.5f, 0);
        Toss g(99);
        for (int i = 0; i < 4; ++i) bag(q.of(K::Plaster), f.at(x - 2 + 1.25f * (float)i, .73f, .85f), g.in(0, 3), g);
        solidOn(w.s, f, x - 2.6f, x + 2.6f, 0, .72f, 0, 1.5f, Surface::Metal);
    }

    // ================================== the hall ================================
    const float wallY = 6.05f, wallTop = 9.05f;
    for (int i = 0; i < 4; ++i) { const Face f = w.wallOf(hall, i); mural(w, f, i & 1 ? 21.0f : 59.2f, wallY, wallTop, i); }
    departures(w, w.wallOf(hall, 2), w.x(hall, 2, 80.5f), 2.75f);
    signOver(w, w.wallOf(hall, 2), w.x(hall, 2, 90.5f), 3.0f, .26f, "TO THE GATES", kSea, kPaper, true);
    signOver(w, w.wallOf(hall, 2), w.x(hall, 2, 101.7f), 3.0f, .18f, "ROOF DECK", kSea, kPaper, true);
    signOver(w, w.wallOf(hall, 3), w.x(hall, 3, 12.2f), 3.2f, .24f, "CAFE", kSea, kPaper, true);
    signOver(w, w.wallOf(hall, 1), w.x(hall, 1, 12.2f), 3.2f, .24f, "BAGGAGE", kSea, kPaper, true);
    look(w, w.wallOf(hall, 2), w.x(hall, 2, 80.5f), 4.6f, "The departures board");
    look(w, w.wallOf(hall, 3), w.x(hall, 3, 6.5f), 3.0f, "A painting that runs right round: from paper balloons to jets");
    for (int i = 0; i < 5; ++i) {                                    // the desks: a pair of clerks each, a belt behind them all
        const float u = 65.6f + 4.2f * (float)i;
        const Face f = w.stand(u, kFoot, 13.4f, kToFront);
        static const char* const line_[5] = { "LARKLINE", "TIDEWAY", "MERIDIA", "TIDEWAY", "INFORMATION" };
        static const Vec3 tint[5] = { { .03f, .30f, .34f }, { .06f, .15f, .38f }, { .55f, .05f, .04f }, { .06f, .15f, .38f }, { .30f, .30f, .28f } };
        buffet(w, f, -1.5f, 1.5f, 1.08f, .7f, K::Metal, kStucco, tint[i], 3);
        for (float e : { -.7f, .7f }) monitorOn(w, turnedBack(shifted(f, e, -.42f)), 0, 1.10f, .46f, 0, i * 2 + (e > 0));
        NyPart& q = w.thing(f);
        for (float e : { -1.42f, 1.42f }) rod(q.of(K::Metal), f.at(e, 1.08f, -.5f), f.at(e, 2.5f, -.5f), .03f, .03f, kAlu, 6);
        crate(q.of(K::Metal), f, -1.6f, 1.6f, 2.3f, 2.75f, -.56f, -.46f, tint[i], 0);
        written(q.glow, f, 0, 2.42f, .22f, 2.9f, line_[i], -.45f, Vec3(1, .95f, .82f));
        if (i < 4) { crate(q.of(K::Metal), f, 1.6f, 2.5f, .12f, .34f, -.75f, .05f, kSlate, 0); Toss g(300u + (uint32_t)i);
            if (i & 1) bag(q.of(K::Plaster), f.at(2.05f, .35f, -.35f), .2f, g); }
        stanchions(w.h, { w.h.at(u - 1.5f, kFoot, 11.6f), w.h.at(u - 1.5f, kFoot, 8.6f) }, kSea * 1.4f);
    }
    serve(w, w.stand(82.4f, kFoot, 13.4f, kToFront), 0, .8f, NyUse::Work, 7, "Pictures wanted: aeroplanes and the bay");
    look(w, w.stand(65.6f, kFoot, 13.4f, kToFront), 0, .8f, "Larkline check-in: Lake Harbor, San Corvo");
    crate(w.h.form(75, 15).of(K::Metal), w.stand(74, kFoot, 15.6f, kToFront), -10.2f, 10.2f, .1f, .5f, -.9f, 0, kSlate * 1.2f, kNoFoot);
    { Toss g(515); for (int i = 0; i < 9; ++i) { const float u = 65 + 2.0f * (float)i; bag(w.h.thing(u, 16).of(K::Plaster),
        w.h.at(u + g.in(-.4f, .4f), kFoot + .51f, 16.05f), g.in(-.4f, .4f), g); } }
    w.s.solid(63.8f, 84.2f, 0, .65f, 15.6f, 16.5f, Surface::Metal);
    // A great compass let into the floor, and a silver aeroplane hung over it.
    {
        NyPart& q = w.h.form(98, 9);
        const Vec3 o = w.h.at(98, kFoot + .012f, 9);
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16, l = i % 4 == 0 ? 3.4f : i % 2 == 0 ? 2.4f : 1.5f, b = a + PI / 16, c = a - PI / 16;
            const Vec3 tip = o + Vec3(std::sin(a), 0, std::cos(a)) * l, up(0, .003f * (float)(i % 4), 0);
            tri(q.of(K::Stone), kUp, o + up, tip + up, o + up + Vec3(std::sin(b), 0, std::cos(b)) * .8f, i % 4 ? kTerrazzoDark : kSea);
            tri(q.of(K::Stone), kUp, o + up, tip + up, o + up + Vec3(std::sin(c), 0, std::cos(c)) * .8f, i % 4 ? kTerrazzoDark * 1.7f : kBrass);
        }
        NyPart one, prop_;
        Livery l{ kAlu, kAlu * .9f, kSea, kSea, "" };
        airframe(one, queenspart::AirKind::Light, l);
        propeller(prop_, queenspart::AirKind::Light);
        nykit::append(one, prop_, nykit::pose(Vec3(0, 1.23f, 2.43f), .0f, 0, .6f));
        nykit::append(q, one, nykit::pose(w.h.at(98, 5.0f, 9), 2.2f, .10f, .24f, .85f));
        for (float e : { -1.0f, 1.0f }) rod(q.of(K::Brushed), w.h.at(98 + e, 6.6f, 9), w.h.at(98 + e, 9.45f, 9), .012f, .012f, kSteel, 4);
    }
    for (float u : { 66.0f, 78.0f, 90.0f, 102.0f, 114.0f }) for (float v : { 5.5f, 15.5f }) {      // saucers of light
        const Vec3 c = w.h.at(u, 9.46f, v);
        NyPart& q = w.h.form(u, v);
        lathe(q.of(K::Plaster), c, { { 0, -.62f }, { 1.0f, -.52f }, { 1.5f, -.30f }, { 1.55f, -.22f } }, kCream, 12);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12;
            facing(q.glow, -kUp, c + Vec3(std::sin(a), 0, std::cos(a)) * 1.58f - kUp * .05f, c + Vec3(std::sin(b), 0,
            std::cos(b)) * 1.58f - kUp * .05f, c + Vec3(std::sin(b), 0, std::cos(b)) * 2.0f - kUp * .05f, c + Vec3(std::sin(a), 0,
            std::cos(a)) * 2.0f - kUp * .05f, kWarm * .8f); }
        if ((u > 70 && u < 110 && v < 10) || (v > 10 && (u < 70 || u > 85))) w.h.glowLamp(c - kUp * 1.2f, 230, 17);
    }
    for (float u : { 105.5f, 111.5f }) for (float v : { 5.0f, 8.2f }) { seatRow(w, u, v, v < 6 ? kToBack : kToFront, 6, kOrange); }
    sit(w, w.stand(105.5f, kFoot, 5.0f, kToBack), 0, .05f, "A seat under the painted sky");
    for (float u : { 69.0f, 83.2f, 97.0f, 111.0f }) {                // columns, fluted, a ring of light under each capital
        const Vec3 c = w.h.at(u, kFoot, 2.7f);
        NyPart& q = w.h.form(u, 3);
        lathe(q.of(K::Stone), c, { { .62f, 0 }, { .62f, .35f }, { .50f, .45f } }, kSea, 12);
        lathe(q.of(K::Plaster), c, { { .48f, .45f }, { .44f, 8.3f }, { .50f, 8.4f }, { .95f, 9.35f } }, kCream, 12);
            lathe(q.of(K::Bronze), c, { { .50f, 1.6f }, { .50f, 1.7f } }, kBrass, 12); lathe(q.glow, c, { { .55f, 8.2f }, { .55f, 8.3f } },
            kWarm * .8f, 12);
        w.s.solid(u - .45f, u + .45f, 0, 9.4f, 2.25f, 3.15f);
    }
    {   // A stand for papers and sweets, open to the way in.
        const Face f = w.stand(107.6f, kFoot, 15.4f, kToFront);
        NyPart& q = w.h.form(107, 15);
        buffet(w, f, -2.4f, 2.4f, 1.0f, .6f, K::Wood, kOak * 1.6f, kSea, 5);
        crate(q.of(K::Wood), f, -2.6f, 2.6f, 0, 2.7f, -2.4f, -2.3f, kSea, kNoFoot); crate(q.of(K::Wood), f, -2.7f, 2.7f, 2.7f, 3.15f, -2.45f, .25f,
            kSea, 0); named(q.glow, f, 0, 2.8f, .26f, 4.8f, "NEWS AND CANDY", .27f, Vec3(1, .85f, .5f));
        for (float e : { -2.6f, 2.5f }) crate(q.of(K::Wood), f, e, e + .1f, 0, 2.7f, -2.3f, .2f, kSea, kNoFoot);
        // its back is a hoarding
        for (int i = 0; i < 3; ++i) bill(w, turnedBack(shifted(f, 0, -2.4f)), -1.7f + 1.7f * (float)i, .9f, 1.1f, 1.5f, 210u + (uint32_t)i);
        Toss g(88);
        for (int i = 0; i < 54; ++i) { const float x = -2.2f + .27f * (float)(i % 17), y = 1.25f + .42f * (float)(i / 17);
            panel(q.of(K::Plaster), f, x, x + .21f, y, y + .30f, -2.28f, Vec3(g.in(.1f, .65f), g.in(.08f, .5f), g.in(.06f, .5f))); }
        for (int i = 0; i < 8; ++i) crate(q.of(K::Plaster), f, -2.1f + .53f * (float)i, -1.72f + .53f * (float)i, 1.0f,
            1.06f + .03f * (float)(i % 3), -.5f, -.08f, i % 3 ? kPaper : kOrange, kNoFoot);
        serve(w, f, 0, .8f, NyUse::Shop, (int)ShopKind::Books, "News and candy");
        w.s.solid(105.0f, 110.2f, 0, 2.7f, 17.65f, 17.85f, Surface::Wood);
    }
    palm(w.h, 62, kFoot, 2.2f, 2.8f, kSea); palm(w.h, 118, kFoot, 2.2f, 2.8f, kSea); palm(w.h, 118, kFoot, 19.8f, 2.8f, kSea);

    // ============================ searched, and through ==========================
    for (float u : { 87.0f, 94.4f }) {
        const Face f = w.stand(u, kFoot, 24.7f, u < 90 ? kToRight : kToLeft);
        NyPart& q = w.thing(f);
        buffet(w, f, -2.5f, 2.5f, .82f, .75f, K::Enamel, kAlu, kBlack, 4);
        crate(q.of(K::Metal), f, -.8f, .8f, .84f, 1.62f, -.80f, .04f, kStucco, 0); panel(q.of(K::Plaster), f, -.6f, .6f, 1.36f, 1.5f, .046f, kSea);
        Toss g((uint32_t)u);
        for (float x : { -1.9f, 1.6f }) bag(q.of(K::Plaster), f.at(x, .84f, -.35f), .1f, g);
    }
    for (float u : { 89.55f, 91.55f }) { const Vec3 c = w.h.at(u, kFoot, 24.6f); NyPart& q = w.h.things.at(c);
        for (float e : { -.62f, .62f }) block(q.of(K::Plaster), c + Vec3(e, 1.1f, 0), Vec3(.07f, 0, 0), kUp * 1.1f, Vec3(0, 0, .28f),
        kStucco * 1.05f); block(q.of(K::Plaster), c + kUp * 2.28f, Vec3(.69f, 0, 0), kUp * .08f, Vec3(0, 0, .28f), kSea);
        block(q.glow, c + Vec3(.62f, 2.05f, -.29f), Vec3(.04f, 0, 0), kUp * .04f, Vec3(0, 0, .01f), Vec3(.2f, 1, .3f)); }
    signOver(w, w.wallOf(gateRoom, 3), w.x(gateRoom, 3, 24.7f), 2.4f, .13f, "COATS AND KEYS IN THE TRAY", kSea, kPaper);
    for (float u : { 87.5f, 93.5f }) tubes(w, u, 3.6f, 24.7f, 2.4f, true, 95);

    // ============================== the lounge ===================================
    const char* const gate[3] = { "GATES 1-2", "GATES 3-4", "GATES 5-6" };
    const float gu[3] = { 8, 87, 166 };
    for (int i = 0; i < 3; ++i) {
        const Face f = w.wallOf(lounge[i], 2);
        signOver(w, f, w.x(lounge[i], 2, gu[i]), 2.95f, .30f, gate[i], kSea, kPaper, true);
        const float du = i == 2 ? -4.2f : 4.2f;
        const Face d = w.stand(gu[i] + du, kFoot, 35.4f, kToFront);
        buffet(w, d, -1.3f, 1.3f, 1.08f, .6f, K::Wood, kOak * 1.6f, kSea, 2);
        monitorOn(w, turnedBack(shifted(d, .4f, -.35f)), 0, 1.10f, .46f, 0, 3 + i);
        look(w, d, 0, .9f, i == 0 ? "Gate 2: Meridia to Port Alder" : i == 1 ? "Gates 3 and 4: Tideway" : "Gate 5: Larkline to Lake Harbor");
    }
    for (int i = 0; i < 15; ++i) {
        const float u = 16 + 10.6f * (float)i;
        if (std::fabs(u - 87) < 6 || std::fabs(u - 90.5f) < 5 || std::fabs(u - 141) < 4 || std::fabs(u - 166) < 7) continue;
        for (int k = 0; k < 2; ++k) seatRow(w, u, k ? 34.9f : 32.6f, k ? kToBack : kToFront, 6, i % 3 == 1 ? kOrange : kSea * 1.5f);
        if (i % 3 == 0) sit(w, w.stand(u, kFoot, 34.9f, kToBack), .3f, .05f, "A seat with the whole field before it");
        if (i % 4 == 1) palm(w.h, u + 3.4f, kFoot, 33.7f, 1.9f, kSea);
        else { const Face b = w.stand(u + 3.2f, kFoot, 33.7f, kToFront); bin(w, b, kAlu); }
    }
    for (int i = 0; i < 12; ++i) {
        const float u = 8 + 14.9f * (float)i;
        tubes(w, u, 5.0f, 33.0f, 3.0f, true, i % 2 ? 0.0f : 170.0f);
    }
    for (int i = 0; i < 8; ++i) { const float u = 12 + 9.2f * (float)i; if (u > 80) break; bill(w, w.wallOf(lounge[0], 0), u, 1.5f, 1.1f, 1.6f,
        70u + (uint32_t)i); if (u > 50) break; }
    clockOn(w, w.wallOf(lounge[1], 0), w.x(lounge[1], 0, 76), 3.6f, .45f);

    // =============================== the cafe ====================================
    {
        const Face bar_ = w.stand(37.4f, kFoot, 15, kToRight);
        buffet(w, bar_, -6.5f, 6.5f, 1.06f, .7f, K::Wood, kOak * 1.5f, kSea, 9);
        NyPart& q = w.thing(bar_);
        till(q, turnedBack(shifted(bar_, 1.4f, -.45f)), 0, 1.07f, -.1f);
        for (int i = 0; i < 2; ++i) { const float x = -3.2f + 2.6f * (float)i; crate(q.of(K::Metal), bar_, x - .5f, x + .5f, 1.07f, 1.55f, -.62f,
            -.2f, kAlu, 0); for (float e : { -.25f, .25f }) crate(q.of(K::Metal), bar_, x + e - .03f, x + e + .03f, 1.28f, 1.34f, -.2f, -.06f,
            kBlack, 0); }
        const Face wl = w.wallOf(cafe, 3);
        nya::stock(w.h, wl, w.x(cafe, 3, 20), w.x(cafe, 3, 17), .9f, 2, .6f, .3f, Goods::Bottles, kOak * 1.4f);
        signOver(w, wl, w.x(cafe, 3, 10.5f), 2.9f, .34f, "THE WINDSOCK", kSea, Vec3(1, .75f, .35f), true);
        serve(w, bar_, 1.4f, .8f, NyUse::Shop, (int)ShopKind::Coffee, "The Windsock cafe");
        for (int i = 0; i < 16; ++i) {
            const float u = 43.4f + 4.8f * (float)(i % 4) - (i / 4 & 1 ? 1.4f : 0), v = 6.6f + 5.9f * (float)(i / 4);
            if (u > 54 && std::fabs(v - 12.2f) < 3.0f) continue;             // the way in from the hall
            const Vec3 c = w.h.at(u, kFoot, v);
            roundTable(w.h.thing(c), c, .42f, kSea, false);
            w.s.solid(u - .32f, u + .32f, kFoot, kFoot + .74f, v - .32f, v + .32f);
            for (int k = 0; k < 2; ++k) { const float a = PI * (float)k + (float)i; const Face f = w.stand(u - std::sin(a) * .82f, kFoot,
                v + std::cos(a) * .82f, a); nya::chair(w.thing(f), f, Seat::Shell, k == 1 ? kOrange : kSeaPale); }
            if (i % 4 == 0) { const Face f = w.stand(u - .82f * std::sin((float)i), kFoot, v + .82f * std::cos((float)i), (float)i);
                sit(w, f, 0, 0, "A table at the Windsock"); }
        }
        for (float u : { 41.0f, 47.0f, 53.0f }) for (float v : { 9.0f, 20.0f }) globe(w, u, 4.7f, v, .22f, u > 46 && u < 48 ? 150.0f : 0, .7f);
        for (float v : { 8.0f, 19.0f }) globe(w, 38.6f, 4.7f, v, .16f, 90, .9f);
        for (float v : { 9.6f, 15.4f, 21.3f }) {                      // troughs of green between the rows of tables
            NyPart& t = w.h.form(49, v);
            crate(t.of(K::Wood), w.stand(48.5f, kFoot, v, kToFront), -3.6f, 3.6f, 0, .74f, -.2f, .2f, kOak * 1.5f, kNoFoot);
            for (int i = 0; i < 9; ++i) ball(t.of(K::Grass), w.h.at(45.3f + .8f * (float)i, kFoot + .86f, v),
                Vec3(.46f, .24f + .05f * (float)(i % 3), .24f), Vec3(.40f, .60f, .28f) * (i % 2 ? 1.0f : .8f), 3, 6);
            w.s.solid(44.9f, 52.1f, kFoot, kFoot + .95f, v - .2f, v + .2f, Surface::Wood);
        }
        painting(w.h, w.wallOf(cafe, 2), w.x(cafe, 2, 47), 1.5f, 3.2f, 1.8f, Picture::Harbour, kSea);
    }
    // ============================ the bags come round ============================
    {
        NyPart& q = w.h.form(132, 15);
        const float u0 = 126.5f, u1 = 137.5f, v0 = 13.6f, v1 = 17.4f, r = .5f * (v1 - v0);
        Toss g(777);
        auto loop = [&](float s, float off, Vec3& at, Vec3& side) {  // s metres round the middle of the belt
            const float l = u1 - u0, h = PI * r;
            s = std::fmod(s, 2 * l + 2 * h);
            float a;
            if (s < l) { at = w.h.at(u0 + s, 0, v0 - off); side = Vec3(0, 0, -1); }
            else if (s < l + h) { a = (s - l) / r; side = Vec3(std::sin(a), 0, -std::cos(a));
                at = w.h.at(u1, 0, .5f * (v0 + v1)) + side * (r + off); }
            else if (s < 2 * l + h) { at = w.h.at(u1 - (s - l - h), 0, v1 + off); side = Vec3(0, 0, 1); }
            else { a = (s - 2 * l - h) / r; side = Vec3(-std::sin(a), 0, std::cos(a)); at = w.h.at(u0, 0, .5f * (v0 + v1)) + side * (r + off); }
        };
        const float whole = 2 * (u1 - u0) + TWO_PI * r;
        const int n = 60;
        for (int i = 0; i < n; ++i) {
            Vec3 a, b, sa, sb;
            loop(whole * (float)i / (float)n, 0, a, sa); loop(whole * (float)(i + 1) / (float)n, 0, b, sb);
            const Vec3 o = normalize(sa + sb), y0 = kUp * kFoot, y1 = kUp * (kFoot + .42f);
            facing(q.of(K::Metal), kUp, a - sa * .45f + y1, b - sb * .45f + y1, b + sb * .45f + y1, a + sa * .45f + y1,
                i & 1 ? kBlack : kBlack * 1.7f);
            facing(q.of(K::Metal), o, a + sa * .5f + y0, b + sb * .5f + y0, b + sb * .5f + y1, a + sa * .5f + y1, kAlu);
            facing(q.of(K::Metal), kUp, a + sa * .45f + y1 + kUp * .01f, b + sb * .45f + y1 + kUp * .01f, b + sb * .5f + y1 + kUp * .01f,
                a + sa * .5f + y1 + kUp * .01f, kSea);
            facing(q.of(K::Metal), -o, a - sa * .45f + y1, b - sb * .45f + y1, b - sb * .45f + y1 + kUp * .3f, a - sa * .45f + y1 + kUp * .3f, kAlu);
            facing(q.of(K::Metal), o, a - sa * .45f + y1, b - sb * .45f + y1, b - sb * .45f + y1 + kUp * .3f, a - sa * .45f + y1 + kUp * .3f,
                kAlu * .9f);
            tri(q.of(K::Plaster), kUp, w.h.at(.5f * (u0 + u1), kFoot + .72f, .5f * (v0 + v1)), a - sa * .45f + y1 + kUp * .3f,
                b - sb * .45f + y1 + kUp * .3f, kStucco);
            if (i % 5 == 2) bag(w.h.thing(a).of(K::Plaster), a + y1 + kUp * .01f, std::atan2(sa.x, sa.z) + g.in(-.4f, .4f), g);
        }
        w.s.solid(u0 - r - .5f, u1 + r + .5f, 0, kFoot + .42f, v0 - .5f, v1 + .5f, Surface::Metal);
        w.s.solid(u0, u1, 0, kFoot + .72f, v0 + .45f, v1 - .45f, Surface::Metal);
        const Vec3 c = w.h.at(132, 0, 15.5f);
        for (float s : { 1.0f, -1.0f }) { const Face f = w.stand(132, 0, 15.5f + s * .12f, s < 0 ? kToFront : kToBack);
            crate(q.of(K::Metal), f, -1.6f, 1.6f, 2.5f, 3.2f, -.10f, 0, kSea, 0); written(q.glow, f, 0, 2.75f, .24f, 2.9f, "LK 214 - TY 61", .012f,
            Vec3(1, .9f, .5f)); }
        for (float e : { -1.4f, 1.4f }) rod(q.of(K::Metal), c + Vec3(e, kFoot + .6f, 0), c + Vec3(e, 2.5f, 0), .04f, .04f, kAlu, 6);
        look(w, w.stand(132, kFoot, 12.6f, kToFront), 0, .5f, "The belt: a brown suitcase, going round again");
        signOver(w, w.wallOf(claim, 0), w.x(claim, 0, 139.3f), 3.1f, .24f, "TAXIS - CITY", kSea, kPaper, true);
        for (int i = 0; i < 6; ++i) { const float u = 146 + 1.0f * (float)i; NyPart& t = w.h.thing(u, 5); const Vec3 o = w.h.at(u, kFoot, 4.6f);
            block(t.of(K::Metal), o + kUp * .25f, Vec3(.3f, 0, 0), kUp * .02f, Vec3(0, 0, .5f), kAlu);
            beam(t.of(K::Metal), o + Vec3(-.28f, .25f, .48f), o + Vec3(-.28f, 1.0f, .56f), .018f, kAlu);
            beam(t.of(K::Metal), o + Vec3(.28f, .25f, .48f), o + Vec3(.28f, 1.0f, .56f), .018f, kAlu);
            beam(t.of(K::Metal), o + Vec3(-.3f, 1.0f, .56f), o + Vec3(.3f, 1.0f, .56f), .025f, kOrange); }
        w.s.solid(145.6f, 151.4f, 0, 1.0f, 4.0f, 5.2f, Surface::Metal);
        for (int i = 0; i < 3; ++i) {                                // motor cars for hire, along the far wall
            const Face f = w.stand(156.4f, kFoot, 9.5f + 5.6f * (float)i, kToLeft);
            static const char* const firm[3] = { "BAY MOTORS", "HARE CARS", "CITY COACH" };
            static const Vec3 tint[3] = { { .50f, .30f, .04f }, { .08f, .28f, .14f }, { .10f, .16f, .40f } };
            buffet(w, f, -1.8f, 1.8f, 1.08f, .65f, K::Metal, kStucco, tint[i], 3); monitorOn(w, turnedBack(shifted(f, .6f, -.4f)), 0, 1.10f, .46f, 0,
                i);
            NyPart& t = w.h.form(156, 9.5f + 5.6f * (float)i);
            crate(t.of(K::Metal), f, -1.8f, 1.8f, 2.45f, 2.95f, -1.35f, -1.25f, tint[i], 0); written(t.glow, f, 0, 2.58f, .24f, 3.3f, firm[i],
                -1.24f, Vec3(1, .95f, .82f));
        }
        for (float u : { 129.0f, 148.0f }) for (float v : { 9.0f, 22.0f }) { crate(q.of(K::Plaster), w.stand(u, kFoot, v, kToFront), -.32f, .32f, 0,
            4.55f, -.32f, .32f, kStucco, kNoFoot); crate(q.of(K::Metal), w.stand(u, kFoot, v, kToFront), -.34f, .34f, 0, 1.1f, -.34f, .34f, kSea,
            kNoFoot); w.s.solid(u - .34f, u + .34f, 0, 4.7f, v - .34f, v + .34f); }
        seatRow(w, 152.5f, 24.8f, kToFront, 6, kOrange);
        for (float u : { 127.0f, 139.0f, 151.0f }) for (float v : { 9.0f, 21.0f }) tubes(w, u, 4.7f, v, 3.0f, true,
            (u > 130 && u < 145) ? 0.0f : 130.0f);
    }
    // ======================= up to the roof, and what is there ====================
    {
        const int steps = 31;
        const float rise = deck - kFoot, tread = .28f, foot = 102.9f, top = foot + tread * (float)steps;
        NyPart& q = w.h.form(109, 25);
        flight(w.h, q.of(K::Stone), w.stand(foot, kFoot, 26.2f, kToRight), 2.4f, rise, steps, tread, 0, kTerrazzo, kSea * 1.6f);
        w.s.solid(top, 118.4f, deck - .22f, deck, 21.9f, 27.5f);
        flat(w.h, q.of(K::Stone), top, 118.4f, 21.9f, 27.5f, deck, true, kTerrazzo); flat(w.h, q.of(K::Plaster), top, 118.4f, 21.9f, 27.5f,
            deck - .22f, false, kWhitewash);
        facing(q.of(K::Stone), Vec3(-1, 0, 0), w.h.at(top, deck - .22f, 21.9f), w.h.at(top, deck - .22f, 25), w.h.at(top, deck, 25),
            w.h.at(top, deck, 21.9f), kSea);
        railing(w.h, w.h.at(foot + .1f, kFoot + .15f, 24.93f), w.h.at(top, deck, 24.93f), .95f, Rail::Deco, false);
        railing(w.h, w.h.at(top + .06f, deck, 21.95f), w.h.at(top + .06f, deck, 24.9f), 1.0f, Rail::Deco);
        globe(w, 107, 8.7f, 24, .3f, 170, 1.2f); globe(w, 115, 8.7f, 24.5f, .24f, 110, .8f);
        painting(w.h, w.wallOf(stair, 1), w.x(stair, 1, 24.6f), 6.6f, 2.0f, 1.4f, Picture::Harbour, kBrass);
        const Face f = w.wallOf(stair, 0);
        for (int i = 0; i < 2; ++i) { const float x = w.x(stair, 0, 106.2f + 1.3f * (float)i); crate(q.of(K::Metal), f, x - .5f, x + .5f, 0, 1.85f,
            .02f, .72f, i ? kOrange : kSea, kNoFoot); panel(q.glow, f, x - .40f, x + .16f, .6f, 1.7f, .73f, kCool * .35f);
            solidOn(w.s, f, x - .5f, x + .5f, 0, 1.85f, 0, .72f, Surface::Metal); }
        // The roof: boards, rails, benches, glasses on posts, umbrellas.
        Mesh& b = w.s.of(K::Wood);
        flat(w.h, w.s.of(K::Stone), 0, 38, 28, D, deck + .01f, true, kRoof); flat(w.h, w.s.of(K::Stone), 142, W, 28, D, deck + .01f, true, kRoof);
        for (int i = 0; i < 26; ++i) flat(w.h, b, 38 + 4 * (float)i, 42 + 4 * (float)i, 28.41f, D, deck + .022f, true,
            Vec3(.36f, .27f, .18f) * (i & 1 ? 1.0f : .9f));
        flat(w.h, w.s.of(K::Stone), 38, 113, 28, 28.41f, deck + .01f, true, kRoof); flat(w.h, w.s.of(K::Stone), 115.6f, 142, 28, 28.41f, deck + .01f,
            true, kRoof);
        for (float u : { 0.0f, 142.0f }) w.s.box(body, u, u ? W : 38, deck, deck + .7f, D - .4f, D, kStucco);
        const Vec3 A = w.h.at(38.1f, deck + .02f, D - .12f), B = w.h.at(141.9f, deck + .02f, D - .12f), C = w.h.at(38.1f, deck + .02f, 28.2f),
            E = w.h.at(141.9f, deck + .02f, 28.2f);
        for (const auto& l : { std::pair<Vec3, Vec3>(A, B), std::pair<Vec3, Vec3>(C, A), std::pair<Vec3, Vec3>(E, B) }) {
            const int n = std::max(1, (int)(length(l.second - l.first) / 26));
            for (int i = 0; i < n; ++i) { const Vec3 p = lerp(l.first, l.second, (float)i / (float)n), r = lerp(l.first, l.second,
                (float)(i + 1) / (float)n); nykit::railing(w.s.fine.at((p + r) * .5f).of(K::Metal), p, r, 1.1f, 2.6f, kSea, 4, .018f); }
            const Vec3 c = (l.first + l.second) * .5f, h = (l.second - l.first) * .5f;
            w.s.out.solid(c + kUp * .55f, Vec3(std::fabs(h.x) + .06f, .55f, std::fabs(h.z) + .06f), Surface::Metal);
        }
        for (float u : { 38.1f, 120.2f }) w.s.solid(u, u < 100 ? 59.9f : 141.9f, deck, deck + .72f, 27.7f, 28.05f);
        for (int i = 0; i < 7; ++i) {
            const float u = 48 + 14.2f * (float)i;
            const Face f2 = w.stand(u, deck + .02f, 31.4f, kToBack);
            nyciv::bench(w, f2, -1.3f, 1.3f, kOak * 1.6f, true);
            sit(w, f2, 0, .3f, "A bench on the roof deck");
            const Vec3 g0 = w.h.at(u + 5.2f, deck + .02f, D - .8f);      // a pair of glasses for a coin
            NyPart& g = w.s.small.at(g0);
            lathe(g.of(K::Metal), g0, { { .20f, 0 }, { .10f, .08f }, { .06f, .3f }, { .06f, 1.15f }, { .12f, 1.2f } }, kSea, 10);
            for (float e : { -.10f, .10f }) rod(g.of(K::Metal), g0 + Vec3(e, 1.36f, -.22f), g0 + Vec3(e, 1.38f, .26f), .07f, .09f, kAlu, 10);
            block(g.of(K::Metal), g0 + kUp * 1.33f, Vec3(.22f, 0, 0), kUp * .11f, Vec3(0, 0, .13f), kAlu * .8f);
            w.s.solid(u + 5.0f, u + 5.4f, deck, deck + 1.4f, D - 1.0f, D - .6f, Surface::Metal);
            if (i % 2) continue;
            w.h.place(NyUse::Look, u + 5.2f, deck + .02f, D - 1.7f, kToBack, "Through the glasses: the runway, the marsh, the far bridge");
            const Vec3 t = w.h.at(u - 4.5f, deck + .02f, 33.6f);     // a table under a parasol
            NyPart& q2 = w.s.small.at(t);
            roundTable(q2, t, .5f, kStucco, false); rod(q2.of(K::Metal), t + kUp * .7f, t + kUp * 2.6f, .025f, .02f, kAlu, 6);
            for (int k = 0; k < 8; ++k) { const float a = TWO_PI * (float)k / 8, c = TWO_PI * (float)(k + 1) / 8;
                const Vec3 p = t + Vec3(std::sin(a) * 1.35f, 2.15f, std::cos(a) * 1.35f), r = t + Vec3(std::sin(c) * 1.35f, 2.15f,
                std::cos(c) * 1.35f), o = t + kUp * 2.62f; tri(q2.of(K::Plaster), kUp + p - t, o, p, r, k & 1 ? kOrange : kStucco);
                tri(q2.of(K::Plaster), -kUp, o - kUp * .03f, p - kUp * .02f, r - kUp * .02f, (k & 1 ? kOrange : kStucco) * .6f); }
            w.s.solid(u - 4.85f, u - 4.15f, deck, deck + .75f, 33.25f, 33.95f);
            for (float e : { -1.0f, 1.0f }) { const Face c = w.stand(u - 4.5f + e * .9f, deck + .02f, 33.6f, e > 0 ? kToLeft : kToRight);
                nya::chair(q2, c, Seat::Slat, kSea * 1.5f); }
        }
        for (float u : { 55.0f, 90.0f, 125.0f }) nya::lampPost(w.s, w.h.at(u, deck + .02f, 29.4f), 3.0f, 1, kSea);
    }
}
}} // namespace pm::nyciv

namespace pm { namespace queenspart { namespace air {
void terminal(NyDetail& out) { nyciv::buildTerminal(out); }
}}}
