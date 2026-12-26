// QueensParkLake.cpp - water without a hole in the ground: a lake a hand above the lawn
// inside a planted bank, its islands, bridges, boathouse; and the museum with the whole
// city on a table.
#include "QueensParkKit.h"

namespace pm { namespace queenspart { namespace qpark {
namespace {
constexpr float kDeck = .90f, kIsleY = .45f;

// A timber bridge along z from a (low, y0) to b (y1): steps, a level deck, a rail with a cross in each bay.
void footbridge(Grounds& g, float x, float za, float ya, float zb, float yb) {
    const float s = zb > za ? 1.0f : -1.0f, wide = 1.25f;
    const Vec3 c(x, 0, .5f * (za + zb));
    Mesh& w = g.of(c, S::Wood);
    const int na = (int)std::ceil((kDeck - ya) / .16f), nb = (int)std::ceil((kDeck - yb) / .16f);
    const float ra = .42f * (float)na, rb = .42f * (float)nb;
    stairs(g.d, w, Vec3(x, ya, za), Vec3(0, 0, s), 2 * wide, kDeck - ya, ra, na, kPlank, ya > .1f ? ya - .1f : 0, Surface::Wood);
    stairs(g.d, w, Vec3(x, yb, zb), Vec3(0, 0, -s), 2 * wide, kDeck - yb, rb, nb, kPlank, yb > .1f ? yb - .1f : 0, Surface::Wood);
    const float d0 = za + s * ra, d1 = zb - s * rb, len = std::fabs(d1 - d0), mid = .5f * (d0 + d1);
    uint32_t r = seedAt(x, mid);
    for (float t = .15f; t < len; t += .3f) box(w, Vec3(x, kDeck - .03f, std::min(d0, d1) + t), Vec3(wide, .03f, .14f), kPlank * pick(r, .82f,
        1.12f));
    g.d.solid(Vec3(x, kDeck - .15f, mid), Vec3(wide, .15f, .5f * len + .05f), Surface::Wood);
    const int bays = std::max(2, (int)(len / 2.2f));
    for (float e : { -1.0f, 1.0f }) {
        const float X = x + e * (wide - .06f);
        block(w, Vec3(X, kDeck - .2f, mid), Vec3(.09f, 0, 0), kUp * .14f, Vec3(0, 0, .5f * len), kPlank * .6f);
        for (int i = 0; i <= bays; ++i) {
            const Vec3 p(X, 0, lerpf(d0, d1, (float)i / (float)bays));
            beam(w, p, p + kUp * (kDeck + 1.08f), .065f, kPlank * .7f);
            if (i == bays) break;
            const Vec3 q(X, 0, lerpf(d0, d1, (float)(i + 1) / (float)bays));
            for (float y : { .12f, 1.05f }) beam(w, p + kUp * (kDeck + y), q + kUp * (kDeck + y), y > .5f ? .055f : .035f, kPlank * .85f);
            beam(w, p + kUp * (kDeck + .12f), q + kUp * (kDeck + 1.0f), .03f, kPlank * .8f);
            beam(w, p + kUp * (kDeck + 1.0f), q + kUp * (kDeck + .12f), .03f, kPlank * .8f);
        }
        g.d.solid(Vec3(X, kDeck + .5f, mid), Vec3(.07f, .55f, .5f * len), Surface::Wood);
    }
}

void boathouse(Grounds& g) {
    const Vec3 c(kBoatX, 0, kBoatZ);
    const float hx = 8, hz = 4.6f, high = 3.5f;
    NyPart& p = g.big.at(c);
    const Vec3 board(.52f, .60f, .55f), trim(.66f, .64f, .57f);
    g.slab(c.x - hx - 2.5f, c.z - hz - 2.6f, c.x + hx + 2.5f, c.z + hz + 1.8f, .046f, kFlag);
    Mesh& w = p.of(S::Wood);
    // Wide open to the lake, one door to the path, windows at the ends.
    wall(g.d, w, c + Vec3(-hx, 0, -hz), Vec3(1, 0, 0), 2 * hx, high, .24f, { { .9f, 4.3f, 1.0f, 2.7f }, { 5.6f, 7.6f, 0, 2.6f },
        { 8.4f, 10.4f, 0, 2.6f }, { 11.7f, 15.1f, 1.0f, 2.7f } }, board, Surface::Wood);
    wall(g.d, w, c + Vec3(-hx, 0, hz), Vec3(1, 0, 0), 2 * hx, high, .24f, { { 2.0f, 4.4f, 1.0f, 2.6f }, { 7.0f, 8.8f, 0, 2.6f },
        { 11.6f, 14.0f, 1.0f, 2.6f } }, board, Surface::Wood);
    for (float s : { -1.0f, 1.0f }) wall(g.d, w, c + Vec3(s * hx, 0, -hz + .12f), Vec3(0, 0, 1), 2 * hz - .24f, high, .24f,
        { { 2.6f, 6.2f, 1.0f, 2.7f } }, board, Surface::Wood);
    for (float x : { -hx, hx }) for (float z : { -hz, hz }) box(w, c + Vec3(x, .5f * high, z), Vec3(.17f, .5f * high, .17f), trim);
    for (float z : { -hz - .13f, hz + .13f }) box(w, c + Vec3(0, high - .15f, z), Vec3(hx + .1f, .14f, .03f), trim);
    box(w, c + kUp * (high + .06f), Vec3(hx - .1f, .06f, hz - .1f), trim * .9f);
    g.d.solid(c + kUp * (high + .1f), Vec3(hx, .1f, hz), Surface::Wood);
    hip(p.of(S::Metal), c + kUp * high, hx, hz, 2.7f, 1.3f, Vec3(.16f, .28f, .24f));
    box(w, c + kUp * (high + 2.9f), Vec3(.8f, .7f, .8f), trim);
    hip(p.of(S::Metal), c + kUp * (high + 3.6f), .8f, .8f, .9f, .25f, Vec3(.16f, .28f, .24f));
    for (float s : { -1.0f, 1.0f }) { const Vec3 o(0, 0, s); box(p.of(S::Metal), c + Vec3(0, 3.02f, s * (hz + .16f)), Vec3(2.6f, .26f, .03f),
        kParkGreen); text(p.of(S::GoldLeaf), c + Vec3(0, 2.88f, s * (hz + .20f)), o, .30f, "THE PADDLE CAFE", kGilt); }
    // Inside: boards, a counter with an urn and cakes, stools, tables by the windows, oars on the wall.
    Mesh& f = g.fine(c, S::Wood);
    Mesh& m = g.fine(c, S::Metal);
    Mesh& t = g.fine(c, S::Plaster);
    for (int i = 0; i < 16; ++i) mat(f, c.x - hx + .12f, c.z - hz + .12f + .56f * (float)i, c.x + hx - .12f, c.z - hz + .12f + .56f * (float)(i + 1),
        .062f, kOak * (i & 1 ? .95f : 1.08f));
    const Vec3 k = c + Vec3(4.6f, 0, 2.2f);
    box(f, k + kUp * .53f, Vec3(2.6f, .53f, .34f), kParkGreen * 2);
    box(f, k + kUp * 1.09f, Vec3(2.7f, .03f, .42f), kOak * 1.2f);
    g.d.solid(k + kUp * .56f, Vec3(2.7f, .56f, .42f), Surface::Wood);
    lathe(m, k + Vec3(-1.9f, 1.12f, 0), { { .16f, 0 }, { .18f, .12f }, { .18f, .46f }, { .08f, .58f }, { 0, .64f } }, kGilt, 10);
    for (int i = 0; i < 4; ++i) { const Vec3 o = k + Vec3(-.9f + .75f * (float)i, 1.12f, 0);
        lathe(t, o, { { .05f, 0 }, { .04f, .09f }, { .17f, .11f }, { 0, .115f } }, kWhite, 10);
        lathe(t, o + kUp * .115f, { { .13f, 0 }, { .12f, .10f }, { 0, .11f } }, i & 1 ? Vec3(.36f, .20f, .10f) : Vec3(.62f, .34f, .36f), 9); }
    box(f, k + Vec3(0, 1.75f, 2.1f), Vec3(2.2f, .03f, .15f), kOak); box(f, k + Vec3(0, 2.2f, 2.1f), Vec3(2.2f, .03f, .15f), kOak);
    uint32_t r = 0xCAFE1u;
    for (int i = 0; i < 26; ++i) lathe(t, k + Vec3(-2.0f + .33f * (float)(i % 13), i < 13 ? 1.78f : 2.23f, 2.1f), { { .05f, 0 }, { .06f, .12f },
        { .03f, .2f }, { 0, .2f } }, i % 3 ? kWhite : pick(r, 0, 1) < .5f ? kRed : kBlue, 6);
    append(g.small.at(c), anybody(Pose::Hold, 71), nykit::pose(k + Vec3(.6f, .06f, 1.0f), PI));
    place(g.d, NyUse::Shop, k + Vec3(0, 0, -1.0f), "The Paddle Cafe", 0, 3);
    for (int i = 0; i < 4; ++i) {
        const Vec3 q = c + Vec3(-6.0f + 3.2f * (float)(i % 2), 0, i / 2 ? 2.5f : -2.5f);
        lathe(m, q, { { .26f, .062f }, { .04f, .10f }, { .04f, .70f }, { .42f, .72f }, { .42f, .76f }, { 0, .76f } }, kWhite, 12);
        g.d.solid(q + kUp * .38f, Vec3(.34f, .38f, .34f), Surface::Metal);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 o = q + Vec3(s * .72f, 0, 0);
            box(f, o + kUp * .46f, Vec3(.2f, .02f, .2f), kOak);
            box(f, o + Vec3(s * .19f, .74f, 0), Vec3(.015f, .16f, .18f), kOak);
            for (float a : { -.17f, .17f }) for (float b : { -.17f, .17f }) beam(m, o + Vec3(a, .06f, b), o + Vec3(a, .45f, b), .013f, kIron);
            if ((i + (s > 0)) % 3 == 0) sitter(g, o + kUp * .48f, s > 0 ? -HALF_PI : HALF_PI, 300u + (uint32_t)i * 13u + (s > 0));
        }
    }
    for (int i = 0; i < 4; ++i) { const Vec3 o = c + Vec3(-hx + .18f, 1.2f + .28f * (float)i, 1.5f); if (i > 1) continue;
        rod(f, o + Vec3(0, 1.3f, .4f), o + Vec3(0, 1.3f, 2.6f), .025f, .025f, kOak * 1.3f, 6); block(f, o + Vec3(0, 1.3f, 2.8f), Vec3(.012f, 0, 0),
        kUp * .09f, Vec3(0, 0, .28f), kRed); }
    for (float x : { -4.6f, 1.2f, 5.2f }) { roomLamp(g.d, c + Vec3(x, 2.85f, 0), kWarm, 90, 10); beam(m, c + Vec3(x, 3.0f, 0), c + Vec3(x, high, 0),
        .012f, kIron); lathe(g.small.at(c).glow, c + Vec3(x, 2.8f, 0), { { .05f, 0 }, { .16f, .08f }, { .05f, .2f } }, kWarm * .8f, 8); }
    room(g.d, c + Vec3(-hx + .12f, 0, -hz + .12f), c + Vec3(hx - .12f, high, hz - .12f), "The Paddle Cafe", .42f, .35f);
    g.d.labels.push_back({ "Boathouse", c, 2 });
    // Terrace tables under parasols; the jetty, and boats that wait at it.
    for (float x : { -8.6f, 8.6f }) { const Vec3 q = c + Vec3(x * .82f, .046f, -hz - 1.5f);
        table(g, Vec3(q.x, 0, q.z), true, 0x5B8u + (uint32_t)(x > 0) * 77u); parasol(g.fine(c, S::Enamel), q, 1.4f, 2.6f, kParkGreen * 2.5f, kWhite); }
    const float z1 = c.z - hz - 2.4f, z0 = z1 - 15;
    for (float z = z0 + .15f; z < z1; z += .3f) box(g.of(c, S::Planks), Vec3(c.x, .33f, z), Vec3(1.3f, .03f, .14f), kPlank * pick(r, .82f, 1.1f));
    g.d.solid(Vec3(c.x, .18f, .5f * (z0 + z1)), Vec3(1.3f, .18f, .5f * (z1 - z0)), Surface::Wood);
    box(g.of(c, S::Planks), Vec3(c.x, .09f, z1 + .2f), Vec3(1.3f, .09f, .2f), kPlank);
    g.d.solid(Vec3(c.x, .09f, z1 + .2f), Vec3(1.3f, .09f, .2f), Surface::Wood);
    for (float z = z0 + .2f; z < z1; z += 3.6f) for (float s : { -1.36f, 1.36f }) { rod(g.of(c, S::Wood), Vec3(c.x + s, 0, z),
        Vec3(c.x + s, .95f, z), .09f, .08f, kPlank * .6f, 7); }
    const Vec3 paint[6] = { kRed, kBlue, kParkGreen * 2, kYellow, Vec3(.60f, .58f, .52f), Vec3(.14f, .38f, .42f) };
    for (int i = 0; i < 6; ++i) append(g.small.at(c), nypark::rowboat(paint[i], false), nykit::pose(Vec3(c.x + (i & 1 ? 2.5f : -2.5f), kLakeY + .02f,
        z0 + 1.6f + 3.3f * (float)(i / 2)), (i & 1 ? 1.0f : -1.0f) * 2.3f));
    poster(g, c + Vec3(-11.5f, 0, -3), Vec3(0, 0, 1), "BOATS BY THE HOUR", "MIND THE SWANS");
}
}

void lake(Grounds& g) {
    const Vec3 c(kLakeX, 0, kLakeZ);
    std::vector<float> turn;
    for (int i = 0; i < 112; ++i) turn.push_back(TWO_PI * (float)i / 112);
    for (float x : { kLake.x0, kLake.x1 }) for (float z : { kLake.z0, kLake.z1 }) { const float a = std::atan2(x - c.x, z - c.z);
        turn.push_back(a < 0 ? a + TWO_PI : a); }
    std::sort(turn.begin(), turn.end());
    auto border = [&](float a) { const Vec3 u = heading(a); return std::min(95.0f / std::max(std::fabs(u.x), 1e-4f), 50.0f / std::max(std::fabs(u.z),
        1e-4f)); };
    const size_t n = turn.size();
    for (size_t i = 0; i < n; ++i) {
        const float a = turn[i], b = turn[(i + 1) % n];
        const Vec3 u = heading(a), v = heading(b);
        const float ra = shoreR(a), rb = shoreR(b);
        auto ring = [&](Mesh& m, float ka, float kb, float ya, float la, float lb, float yb, const Vec3& col) {
            facing(m, kUp * 3 + (u + v) * (ya - yb), c + u * ka + kUp * ya, c + v * kb + kUp * ya, c + v * lb + kUp * yb, c + u * la + kUp * yb,
            col); };
        // Water in rings, darker to the middle.
        Mesh& w = g.far_(c, S::Metal);
        const float k[4] = { 1, .93f, .7f, .34f };
        const Vec3 deep[4] = { { .060f, .085f, .062f }, { .040f, .064f, .056f }, { .026f, .046f, .046f }, { .020f, .038f, .042f } };
        for (int j = 0; j < 3; ++j) ring(w, ra * k[j], rb * k[j], kLakeY, ra * k[j + 1], rb * k[j + 1], kLakeY, deep[j]);
        tri(w, kUp, c + kUp * kLakeY, c + u * (ra * k[3]) + kUp * kLakeY, c + v * (rb * k[3]) + kUp * kLakeY, deep[3]);
        // The bank: low enough to step over, stones where it is worn, turf from it to the old lawn.
        const Vec3 at = c + u * ra;
        uint32_t s = seedAt(at.x, at.z);
        const bool stone = (int)(i / 9) % 3 == 0;
        Mesh& bank = g.far_(at, stone ? S::Stone : S::Grass);
        const size_t first = bank.verts.size();
        const Vec3 tint = stone ? kGranite * pick(s, .7f, 1.0f) : kTurf * .9f;
        ring(bank, ra - .5f, rb - .5f, .10f, ra + .1f, rb + .1f, .235f, tint * .8f);
        ring(bank, ra + .1f, rb + .1f, .235f, ra + .8f, rb + .8f, .235f, tint);
        ring(bank, ra + .8f, rb + .8f, .235f, ra + 2.3f, rb + 2.3f, .018f, tint);
        if (!stone) nyFinish(bank, first, NyFinish::Turf);
        Mesh& turf = g.far_(at, S::Grass);
        const size_t from = turf.verts.size();
        ring(turf, ra + 2.3f, rb + 2.3f, .018f, border(a), border(b), .018f, kTurf);
        nyFinish(turf, from, NyFinish::Turf);
        // Reeds, lilies, boulders: a stretch of each.
        if (std::fabs(at.x - kBoatX) < 14 && at.z > c.z) continue;
        if (std::fabs(at.x - kIsleX) < 3.4f) continue;
        if (i % 11 < 4) for (int j = 0; j < 5; ++j) {
            const Vec3 o = at - u * pick(s, .1f, 1.9f) + cross(kUp, u) * pick(s, -2, 2) + kUp * kLakeY;
            tuft(g.fine(o, S::Grass), o, 1.35f, .35f, kReed * .8f, s, 6);
            if (j % 2) { const Vec3 e = o + Vec3(pick(s, -.1f, .1f), 1.5f, pick(s, -.1f, .1f)); rod(g.fine(o, S::Wood), lerp(o, e, .84f), e, .028f,
                .028f, Vec3(.20f, .11f, .06f), 5); }
        }
        else if (i % 11 == 6) for (int j = 0; j < 7; ++j) {
            const Vec3 o = at - u * pick(s, 2, 5) + cross(kUp, u) * pick(s, -2.2f, 2.2f) + kUp * (kLakeY + .012f + .004f * (float)j);
            for (int e = 0; e < 7; ++e) tri(g.fine(o, S::Grass), kUp, o, o + heading(.8f * (float)e) * .27f,
                o + heading(.8f * (float)(e + 1)) * .27f, kLeaf * .8f);
            if (j % 3 == 0) ball(g.fine(o, S::Plaster), o + kUp * .05f, Vec3(.09f, .06f, .09f), Vec3(.68f, .42f, .50f), 3, 6);
        }
        else if (i % 11 == 8) crag(g.far_(at, S::Stone), at + u * .2f, Vec3(pick(s, .6f, 1.1f), pick(s, .4f, .75f), pick(s, .6f, 1.0f)), s,
            Vec3(.28f, .28f, .28f), 8);
        else if (i % 11 == 9) { const Vec3 p = at + u * 3.2f; g.d.trees.push_back({ p, pick(s, 8, 11), pick(s, 3.2f, 4.4f), dice(s, 1000) }); }
    }
    // The island with the summerhouse, and a bridge from either bank.
    const Vec3 isle(kIsleX, 0, kIsleZ);
    auto island = [&](const Vec3& o, float rx, float rz, float top) {
        Mesh& m = g.far_(o, S::Grass);
        const size_t first = m.verts.size();
        for (int i = 0; i < 32; ++i) {
            auto p = [&](int j, float k, float y) { const float a = TWO_PI * (float)j / 32, q = k * (1 + .05f * std::sin(3 * a));
                return o + Vec3(std::sin(a) * rx * q, y, std::cos(a) * rz * q); };
            facing(m, p(i, 1, 0) + p(i + 1, 1, 0) - o * 2 + kUp * 3, p(i, 1.08f, .1f), p(i + 1, 1.08f, .1f), p(i + 1, .94f, top + .02f),
                p(i, .94f, top + .02f), kTurf * .75f);
            tri(m, kUp, p(i, .94f, top + .02f), p(i + 1, .94f, top + .02f), o + kUp * (top + .02f), kTurf);
            if (i % 3 == 1) crag(g.far_(o, S::Stone), p(i, 1.0f, .05f), Vec3(.7f, .45f, .6f), 60u + (uint32_t)i, Vec3(.28f, .28f, .28f), 7);
        }
        nyFinish(m, first, NyFinish::Turf);
        for (float k : { .94f, .72f, .42f }) g.d.solid(o + kUp * (.5f * top), Vec3(rx * k, .5f * top, rz * std::sqrt(1 - k * k * .95f)),
            Surface::Grass);
    };
    island(isle, kIsleRx, kIsleRz, kIsleY);
    float north = kIsleZ, south = kIsleZ;
    while (toShore(Vec3(kIsleX, 0, north)) < 1.2f) north += .1f;
    while (toShore(Vec3(kIsleX, 0, south)) < 1.2f) south -= .1f;
    footbridge(g, kIsleX, north, 0, kIsleZ + kIsleRz * .72f, kIsleY);
    footbridge(g, kIsleX, south, 0, kIsleZ - kIsleRz * .72f, kIsleY);
    {
        const Vec3 p = isle + Vec3(4.6f, kIsleY, 0);
        Mesh& st = g.far_(isle, S::Stone);
        lathe(st, p, { { 3.5f, 0 }, { 3.5f, .12f }, { 0, .125f } }, kFlag, 16);
        for (int i = 0; i < 8; ++i) {
            const Vec3 q = onRing(p, 3.0f, (float)i, 8);
            lathe(g.far_(isle, S::SignBoard), q, { { .13f, .12f }, { .10f, .4f }, { .09f, 2.7f }, { .15f, 2.85f } }, kWhite, 8);
            g.d.solid(q + kUp * 1.4f, Vec3(.1f, 1.4f, .1f), Surface::Wood);
            if (i != 6) { const Vec3 e = onRing(p, 3.0f, (float)i + 1, 8); if (i != 5) railing(g.fine(isle, S::Wood), q + kUp * .12f, e + kUp * .12f,
                .85f, .3f, kWhite, 2, .018f); beam(g.far_(isle, S::SignBoard), q + kUp * 2.8f, e + kUp * 2.8f, .10f, kWhite); }
            else beam(g.far_(isle, S::SignBoard), q + kUp * 2.8f, onRing(p, 3.0f, 7, 8, 2.8f), .10f, kWhite);
        }
        lathe(g.far_(isle, S::Metal), p + kUp * 2.85f, { { 0, .02f }, { 3.7f, 0 }, { 3.7f, .1f }, { 1.9f, .95f }, { .7f, 1.9f }, { .1f, 2.6f },
            { 0, 3.3f } }, Vec3(.18f, .32f, .28f), 16);
        bench(g.d, g.small.at(p), p + Vec3(1.7f, .12f, 0), -HALF_PI, kOak, kIron);
        sitter(g, p + Vec3(1.7f, .58f, .4f), -HALF_PI, 4711); sitter(g, p + Vec3(1.7f, .58f, -.4f), -HALF_PI, 4243);
        for (const Vec3& t : { Vec3(-6.4f, 0, 4.0f), Vec3(-7.0f, 0, -3.4f), Vec3(4.0f, 0, 7.4f), Vec3(4.6f, 0, -7.0f) }) g.d.trees.push_back({
            isle + t + kUp * kIsleY, 9.5f, 3.6f, (int)(t.x * 31) + 400 });
    }
    // The herons' own: no bridge, a dead tree, a nest.
    const Vec3 wild(kHeronX, 0, kHeronZ);
    island(wild, kHeronR, kHeronR * .8f, .5f);
    crag(g.far_(wild, S::Stone), wild + Vec3(-2.4f, .4f, 1.2f), Vec3(2.0f, 1.3f, 1.5f), 991u, Vec3(.27f, .27f, .28f), 10);
    g.d.trees.push_back({ wild + Vec3(2.2f, .5f, -1.8f), 8.5f, 3.6f, 17 });
    {
        Mesh& w = g.of(wild, S::Wood);
        const Vec3 t = wild + Vec3(-1.6f, .4f, -2.2f), e = t + Vec3(.5f, 5.2f, .2f), grey(.42f, .39f, .35f);
        rod(w, t, e, .2f, .1f, grey, 7);
        for (int i = 0; i < 5; ++i) { const Vec3 a = lerp(t, e, .5f + .1f * (float)i);
            rod(w, a, a + heading(2.2f * (float)i) * (1.9f - .2f * (float)i) + kUp * 1.0f, .06f, .025f, grey, 5); }
        lathe(w, e, { { .15f, 0 }, { .55f, .25f }, { .45f, .3f }, { 0, .2f } }, kOak * .6f, 9);
        for (int i = 0; i < 2; ++i) {                                           // herons
            const Vec3 b = i ? wild + Vec3(3.9f, .5f, 1.6f) : e + kUp * .3f;
            Mesh& h = g.fine(b, S::Plaster);
            const Vec3 blue(.34f, .39f, .45f);
            for (float s : { -.05f, .05f }) beam(h, b + Vec3(s, 0, 0), b + Vec3(s, .5f, 0), .01f, kYellow * .6f);
            ball(h, b + kUp * .62f, Vec3(.11f, .13f, .27f), blue, 5, 8);
            rod(h, b + Vec3(0, .70f, .2f), b + Vec3(0, 1.0f, .12f), .045f, .03f, blue * 1.4f, 6);
            rod(h, b + Vec3(0, 1.0f, .12f), b + Vec3(0, 1.12f, .24f), .03f, .035f, kWhite, 6);
            rod(h, b + Vec3(0, 1.12f, .24f), b + Vec3(0, 1.08f, .48f), .02f, .004f, kYellow, 5);
        }
    }
    boathouse(g);
    g.hold(kBoatX, kBoatZ - 3, 11.2f, 8.4f);
}

// =============================== the museum ===========================================
void museum(Grounds& g, const Here& h) {
    const Vec3 c(3320, 0, 1262);
    const float hx = 10.6f, hz = 8.6f, high = 6.2f, top = 13.5f;
    Mesh& st = g.far_(c, S::Stone);
    Mesh& p = g.far_(c, S::Plaster);
    // The hall itself, square; and round it a curtain of concrete that ripples, chips of
    // coloured glass set in it. The door goes through both.
    const Vec3 night(.050f, .070f, .13f), shell(.52f, .50f, .46f);
    wall(g.d, p, c + Vec3(-hx, 0, -hz), Vec3(1, 0, 0), 2 * hx, high, .3f, { { hx - 1.5f, hx + 1.5f, 0, 2.8f } }, night, Surface::Concrete);
    wall(g.d, p, c + Vec3(-hx, 0, hz), Vec3(1, 0, 0), 2 * hx, high, .3f, {}, night, Surface::Concrete);
    for (float s : { -1.0f, 1.0f }) wall(g.d, p, c + Vec3(s * hx, 0, -hz + .15f), Vec3(0, 0, 1), 2 * hz - .3f, high, .3f, {}, night,
        Surface::Concrete);
    box(p, c + kUp * (high + .1f), Vec3(hx + .15f, .1f, hz + .15f), night * .7f);
    g.d.solid(c + kUp * (high + .3f), Vec3(hx + .15f, .3f, hz + .15f), Surface::Concrete);
    static const Vec3 chip[6] = { { .10f, .30f, .66f }, { .60f, .12f, .10f }, { .66f, .50f, .10f }, { .10f, .46f, .42f }, { .46f, .20f, .56f },
        { .62f, .64f, .66f } };
    uint32_t r = 0x51DEu;
    for (int i = 0; i < 4; ++i) {
        const Side f(c, heading(HALF_PI * (float)i));
        const float L = (i & 1 ? hz : hx) + .9f, D = i & 1 ? hx : hz;
        const int waves = i & 1 ? 5 : 6, n = waves * 8;
        auto off = [&](int k) { return D + .9f - .55f * (.5f - .5f * std::cos(TWO_PI * (float)(k * waves) / (float)n)); };
        for (int k = 0; k < n; ++k) {
            const float a = -L + 2 * L * (float)k / (float)n, b = -L + 2 * L * (float)(k + 1) / (float)n,
                y0 = i == 2 && b > -1.75f && a < 1.75f ? 3.15f : 0.0f;
            const Vec3 q0 = f.p(a, 0, off(k)), q1 = f.p(b, 0, off(k + 1)), out = cross(q1 - q0, kUp) * (dot(cross(q1 - q0, kUp),
                f.out) > 0 ? 1.0f : -1.0f);
            const float shade = .92f + .08f * std::cos((float)k);
            facing(st, out, q0 + kUp * y0, q1 + kUp * y0, q1 + kUp * top, q0 + kUp * top, shell * shade);
            facing(st, -out, q0 + kUp * (top - 1), q1 + kUp * (top - 1), q1 + kUp * top, q0 + kUp * top, shell * .7f);
            const Vec3 u = normalize(q1 - q0), o = normalize(out) * .02f;
            for (int j = 0; j < 5; ++j) {
                const Vec3 m = lerp(q0, q1, pick(r, .25f, .75f)) + o + kUp * pick(r, y0 + .5f, top - .4f);
                facing(g.of(c, S::Metal), out, m - u * .11f - kUp * .16f, m + u * .11f - kUp * .16f, m + u * .11f + kUp * .16f,
                    m - u * .11f + kUp * .16f, chip[dice(r, 6)]);
            }
        }
    }
    mat(st, c.x - hx - .5f, c.z - hz - .5f, c.x + hx + .5f, c.z + hz + .5f, top - .8f, kPitch);
    const Side d(c + Vec3(0, 0, -hz), Vec3(0, 0, -1));                          // the porch
    for (float s : { -1.0f, 1.0f }) { d.box(st, s * 1.68f, 1.58f, 1.0f, .18f, 1.58f, .86f, kConcrete); solidAt(g.d, d, s * 1.68f, 1.58f, 1.0f, .18f,
        1.58f, .86f, Surface::Concrete); }
    d.box(st, 0, 3.0f, 1.0f, 1.5f, .2f, .86f, kConcrete);
    d.box(g.far_(c, S::Metal), 0, 3.75f, 1.55f, 4.4f, .42f, .06f, night);
    text(g.far_(c, S::Enamel), d.p(0, 3.5f, 1.62f), d.out, .5f, "CITY IN MINIATURE", kWhite, .015f);
    g.d.lamps.push_back({ d.p(0, 2.7f, 1.9f), kWarm, 220, 14, 78, 30 });
    g.slab(c.x - 6, c.z - hz - 11, c.x + 6, c.z - hz - 1.0f, .044f, kFlag);

    // ---- the hall ----
    mat(g.fine(c, S::Wood), c.x - hx + .15f, c.z - hz + .15f, c.x + hx - .15f, c.z + hz - .15f, .056f, Vec3(.11f, .085f, .07f));
    NyPatches near_(40.0f, 24.0f);
    NyPart& q = near_.at(c);
    for (int i = 0; i < 150; ++i) {                                             // glass in the walls, lit from behind
        const Side f(c, heading(HALF_PI * (float)(i % 4)));
        const float L = (i & 1 ? hz : hx) - .5f, D = -(i & 1 ? hx : hz) + .17f, x = pick(r, -L, L), y = pick(r, 2.6f, high - .2f);
        if (i % 4 == 0 && std::fabs(x) < 2) continue;
        f.sheet(q.glow, x - .07f, x + .07f, y - .12f, y + .12f, D, chip[dice(r, 6)] * .7f);
    }
    // The table, and on it every block of the three boroughs from the plans themselves.
    const float k = 1 / 400.0f, tall = 1.5f * k, tx = 5.6f, tz = 3.95f, ty = .82f;
    const Vec3 mid(1420, 0, 520);
    auto on = [&](float x, float y, float z) { return c + Vec3((x - mid.x) * k, ty + .012f + y * tall, (z - mid.z) * k); };
    box(q.of(S::Wood), c + kUp * .39f, Vec3(tx - .25f, .39f, tz - .25f), Vec3(.13f, .08f, .05f));
    box(q.of(S::Wood), c + kUp * .77f, Vec3(tx, .04f, tz), kOak * .8f);
    g.d.solid(c + kUp * .41f, Vec3(tx, .41f, tz), Surface::Wood);
    mat(q.of(S::Plaster), c.x - tx + .1f, c.z - tz + .1f, c.x + tx - .1f, c.z + tz - .1f, ty + .002f, Vec3(.07f, .17f, .26f));
    auto plate = [&](float x0, float z0, float x1, float z1, float y, const Vec3& col) {
        const float X0 = std::max(x0, mid.x - (tx - .14f) / k), X1 = std::min(x1, mid.x + (tx - .14f) / k),
            Z0 = std::max(z0, mid.z - (tz - .14f) / k), Z1 = std::min(z1, mid.z + (tz - .14f) / k);
        if (X1 <= X0 || Z1 <= Z0) return;
        const Vec3 a = on(X0, 0, Z0), b = on(X1, 0, Z1);
        mat(q.of(S::Plaster), a.x, a.z, b.x, b.z, ty + y, col);
    };
    for (const NyRect& l : NewYork::land()) plate(l.x0, l.z0, l.x1, l.z1, .005f, Vec3(.20f, .20f, .20f));
    std::vector<const NyBlock*> blocks = h.city.allBlocks();
    bool third = false;
    for (const NyBlock* b : blocks) third = third || covers(b->x0, b->z0);
    if (!third) for (const NyBlock& b : h.town.blocks) blocks.push_back(&b);
    struct Low { Vec3 c, h, tint; };
    for (const NyBlock* b : blocks) {
        const bool green = b->zone == NyZone::Park;
        plate(b->px0, b->pz0, b->px1, b->pz1, .010f, green ? Vec3(.16f, .30f, .12f) : Vec3(.42f, .41f, .38f));
        // Houses in a row that differ by less than a storey are cut from one stick, as a
        // modelmaker would.
        std::vector<Low> cut;
        for (const NyBox& x : b->boxes) {
            if (!x.solid || x.fence || x.half.y < 1.6f || x.half.x * x.half.z < 30 || (x.center.y - x.half.y > 3 && x.half.x * x.half.z < 90)) continue;
            bool joined = false;
            for (size_t i = cut.size(); i-- > 0 && !joined && i + 12 > cut.size();) {
                Low& l = cut[i];
                if (std::fabs(l.c.y + l.h.y - x.center.y - x.half.y) > 4.4f + .15f * (l.c.y + l.h.y) || std::fabs(l.c.y - l.h.y - x.center.y + x.half.y) > .6f) continue;
                for (int ax = 0; ax < 2 && !joined; ++ax) {
                    auto A = [&](const Vec3& v) { return ax ? v.z : v.x; };
                    auto B = [&](const Vec3& v) { return ax ? v.x : v.z; };
                    if (std::fabs(B(l.c) - B(x.center)) > 4 || std::fabs(B(l.h) - B(x.half)) > 4 || std::fabs(A(l.c) - A(x.center)) > A(l.h) + A(x.half) + 2.0f) continue;
                    const float lo = std::min(A(l.c) - A(l.h), A(x.center) - A(x.half)), hi = std::max(A(l.c) + A(l.h), A(x.center) + A(x.half));
                    if (hi - lo > 140) continue;
                    (ax ? l.c.z : l.c.x) = .5f * (lo + hi); (ax ? l.h.z : l.h.x) = .5f * (hi - lo);
                    joined = true;
                }
            }
            if (!joined) cut.push_back({ x.center, x.half, x.tint });
        }
        for (const Low& l : cut) {
            const Vec3 at = on(l.c.x, l.c.y, l.c.z);
            if (std::fabs(at.x - c.x) > tx - .15f || std::fabs(at.z - c.z) > tz - .15f) continue;
            const float grey = (l.tint.x + l.tint.y + l.tint.z) / 3;
            const Vec3 col = l.tint * .55f + Vec3(.30f, .26f, .20f) * (.6f + .5f * grey), roof = col * .72f;
            const Vec3 e(l.h.x * k, l.h.y * tall, l.h.z * k);
            Mesh& m = q.of(S::Plaster);
            facing(m, kUp, at + Vec3(-e.x, e.y, -e.z), at + Vec3(e.x, e.y, -e.z), at + Vec3(e.x, e.y, e.z), at + Vec3(-e.x, e.y, e.z), roof);
            for (float s : { -1.0f, 1.0f }) {
                facing(m, Vec3(s, 0, 0), at + Vec3(s * e.x, -e.y, -e.z), at + Vec3(s * e.x, -e.y, e.z), at + Vec3(s * e.x, e.y, e.z),
                    at + Vec3(s * e.x, e.y, -e.z), col * .9f);
                facing(m, Vec3(0, 0, s), at + Vec3(-e.x, -e.y, s * e.z), at + Vec3(e.x, -e.y, s * e.z), at + Vec3(e.x, e.y, s * e.z),
                    at + Vec3(-e.x, e.y, s * e.z), col);
            }
        }
    }
    // Brass wire for the bridges and the railways, a bead for the globe, a pin: you are here.
    Mesh& w = q.of(S::Metal);
    auto wire = [&](const Vec3& a, const Vec3& b) { beam(w, on(a.x, a.y, a.z), on(b.x, b.y, b.z), .005f, kGilt); };
    for (float z : { ny::kCrossZ, kBridgeZ, 1500.0f }) for (float s : { -9.0f, 9.0f }) {
        wire(Vec3(770, 30, z + s), Vec3(2180, 30, z + s));
        for (float x : { 890.0f, 1250.0f, 1600.0f }) wire(Vec3(x, 0, z + s), Vec3(x, 100, z + s));
        for (float x : { 890.0f, 1250.0f }) wire(Vec3(x, 100, z + s), Vec3(x + 180, 34, z + s));
    }
    wire(Vec3(kElX0, 14, kElZ), Vec3(kElX1, 14, kElZ)); wire(Vec3(430, 14, -930), Vec3(430, 14, 140));
    ball(w, on(kGlobeX, 22, kGlobeZ), Vec3(.055f, .055f, .055f), kStainless * 1.3f, 6, 9);
    for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16;
        wire(Vec3(3203 + 33 * std::sin(a), 24, 1236 + 26 * std::cos(a)), Vec3(3203 + 33 * std::sin(b), 24, 1236 + 26 * std::cos(b))); }
    rod(w, on(c.x, 10, c.z), on(c.x, 90, c.z), .004f, .006f, kRed, 5);
    ball(q.glow, on(c.x, 95, c.z), Vec3(.03f, .03f, .03f), Vec3(.85f, .08f, .05f), 5, 7);
    railing(w, c + Vec3(-tx - .1f, .82f, -tz - .1f), c + Vec3(tx + .1f, .82f, -tz - .1f), .16f, 1.4f, kGilt, 1, .012f);
    railing(w, c + Vec3(-tx - .1f, .82f, tz + .1f), c + Vec3(tx + .1f, .82f, tz + .1f), .16f, 1.4f, kGilt, 1, .012f);
    for (float s : { -1.0f, 1.0f }) railing(w, c + Vec3(s * (tx + .1f), .82f, -tz - .1f), c + Vec3(s * (tx + .1f), .82f, tz + .1f), .16f, 1.4f,
        kGilt, 1, .012f);
    text(q.of(S::GoldLeaf), c + Vec3(0, .45f, -tz + .235f), Vec3(0, 0, -1), .2f, "ONE STEP IS FOUR HUNDRED METRES", kGilt);
    // Round the walls: the fair in glass cases, what it promised, a bench, a keeper.
    static const char* const said[4] = { "THE CAR THAT FLIES", "A HOUSE UNDER THE SEA", "THE PICTURE TELEPHONE", "BREAD FROM THE SUN" };
    for (int i = 0; i < 4; ++i) {
        const Side f(c + Vec3((i & 1 ? 1.0f : -1.0f) * (hx - .75f), 0, i / 2 ? 4.2f : -4.2f), Vec3(i & 1 ? -1.0f : 1.0f, 0, 0));
        f.box(q.of(S::Wood), 0, .42f, 0, .95f, .42f, .38f, Vec3(.12f, .08f, .055f));
        solidAt(g.d, f, 0, .8f, 0, .95f, .8f, .38f, Surface::Glass);
        for (float a : { -.93f, .93f }) for (float o : { -.36f, .36f }) f.box(q.of(S::GoldLeaf), a, 1.2f, o, .02f, .38f, .02f, kGilt);
        f.box(q.of(S::GoldLeaf), 0, 1.6f, 0, .95f, .02f, .38f, kGilt);
        f.sheet(q.of(S::Plaster), -.95f, .95f, 1.9f, 2.4f, -.58f, Vec3(.60f, .55f, .42f));
        text(q.of(S::Plaster), f.p(0, 2.08f, -.565f), f.out, .11f, said[i], kIron);
        const Vec3 o = f.p(0, .85f, 0);
        Mesh& e = q.of(S::Metal);
        if (i == 0) { ball(e, o + kUp * .22f, Vec3(.14f, .1f, .34f), kRed, 5, 9); ball(e, o + kUp * .31f, Vec3(.1f, .08f, .14f), kPane * 3, 4, 8);
            block(e, o + kUp * .24f, Vec3(.05f, 0, 0), kUp * .008f, Vec3(0, 0, .6f), kWhite); }
        else if (i == 1) { ball(e, o + Vec3(0, .12f, -.2f), Vec3(.24f, .22f, .24f), kStainless, 6, 10);
            ball(e, o + Vec3(0, .09f, .3f), Vec3(.17f, .16f, .17f), kStainless, 6, 10); rod(e, o + Vec3(0, .09f, -.2f), o + Vec3(0, .09f, .3f), .05f,
            .05f, kStainless, 7); }
        else if (i == 2) { box(e, o + kUp * .14f, Vec3(.13f, .14f, .16f), Vec3(.60f, .55f, .42f)); f.sheet(q.glow, -.11f, .11f, .92f, 1.08f, .135f,
            Vec3(.30f, .50f, .55f)); }
        else for (int j = 0; j < 5; ++j) { lathe(e, o + Vec3(0, 0, -.55f + .27f * (float)j), { { .10f, 0 }, { .10f, .05f }, { .02f, .06f },
            { .02f, .25f }, { .13f, .4f }, { 0, .3f } }, j & 1 ? kYellow : kStainless, 9); }
        place(g.d, NyUse::Look, f.p(0, .056f, 1.1f), said[i], i & 1 ? HALF_PI : -HALF_PI);
    }
    append(near_.at(c), anybody(Pose::Stand, 88), nykit::pose(c + Vec3(-3.6f, .056f, -6.9f), .5f));
    append(near_.at(c), anybody(Pose::Reach, 93), nykit::pose(c + Vec3(2.1f, .056f, 4.7f), PI));
    append(near_.at(c), anybody(Pose::Stand, 104), nykit::pose(c + Vec3(3.0f, .056f, 4.9f), PI - .4f));
    bench(g.d, near_.at(c), c + Vec3(0, .02f, 7.9f), PI, kOak, kIron);
    place(g.d, NyUse::Look, c + Vec3(0, .056f, -5.1f), "The city, every block of it", 0);
    for (float x : { -5.0f, 0.0f, 5.0f }) {
        roomLamp(g.d, c + Vec3(x, 4.6f, 0), kWarm, 150, 12);
        beam(w, c + Vec3(x, 4.9f, 0), c + Vec3(x, high, 0), .015f, kIron);
        lathe(w, c + Vec3(x, 4.7f, 0), { { .42f, 0 }, { .10f, .26f }, { 0, .28f } }, kIron, 12);
        lathe(q.glow, c + Vec3(x, 4.66f, 0), { { 0, 0 }, { .22f, .05f }, { 0, .08f } }, kWarm * .8f, 10);
    }
    near_.into(g.d);
    room(g.d, c + Vec3(-hx + .15f, 0, -hz + .15f), c + Vec3(hx - .15f, high, hz - .15f), "City in Miniature", .20f, .6f);
    g.d.labels.push_back({ "City in Miniature", c, 2 });
    g.hold(c.x, c.z - 4, hx + 1.5f, hz + 6);
}
}}} // namespace pm::queenspart::qpark
