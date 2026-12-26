// QueensGantryMore.cpp - Gantry Point behind its railings: the great script sign, a tug
// for children, sand, dogs, allotments, hammocks, a table that breathes mist.
#include "QueensParkKit.h"

namespace pm { namespace queenspart { namespace qpark {
namespace {
struct Pt { float x, y; };
// Through every point, round: the way a neon bender reads a drawing.
std::vector<Pt> smooth(const std::vector<Pt>& p, int per) {
    std::vector<Pt> o;
    const int n = (int)p.size();
    for (int i = 0; i + 1 < n; ++i) {
        const Pt &a = p[(size_t)std::max(0, i - 1)], &b = p[(size_t)i], &c = p[(size_t)(i + 1)], &d = p[(size_t)std::min(n - 1, i + 2)];
        for (int k = 0; k < per; ++k) {
            const float t = (float)k / (float)per, t2 = t * t, t3 = t2 * t;
            auto f = [&](float e, float g, float h, float j) {
                return .5f * (2 * g + (h - e) * t + (2 * e - 5 * g + 4 * h - j) * t2 + (3 * g - e - 3 * h + j) * t3); };
            o.push_back({ f(a.x, b.x, c.x, d.x), f(a.y, b.y, c.y, d.y) });
        }
    }
    o.push_back(p.back());
    return o;
}
const Vec3 kSlat(.46f, .30f, .16f), kSoil(.22f, .15f, .095f), kTar(.09f, .09f, .095f);
}

void lounger(Grounds& g, const Vec3& at, uint32_t seed) {
    // Head to the east. The curve is one sum of sines; it is sat on at its hollow.
    auto y = [](float u) { return .42f - .20f * std::sin(1.9f * u + .5f) + .22f * smootherstep01((u - .3f) / 1.1f); };
    Mesh& w = g.fine(at, S::Wood);
    for (int i = 0; i < 17; ++i) {
        const float u = -1.35f + .17f * (float)i, s = (y(u + .05f) - y(u - .05f)) / .1f;
        const Vec3 along = normalize(Vec3(1, s, 0));
        block(w, at + Vec3(u, y(u), 0), along * .070f, cross(Vec3(0, 0, 1), along) * .022f, Vec3(0, 0, .95f), kSlat * (i & 1 ? 1.1f : .95f));
    }
    for (float z : { -.9f, .9f }) for (int i = 0; i < 6; ++i) { const float u = -1.4f + .48f * (float)i, v = u + .48f;
        const Vec3 a = at + Vec3(u, 0, z), b = at + Vec3(v, 0, z); for (float e : { -1.0f, 1.0f }) facing(g.fine(at, S::Metal), Vec3(0, 0, e), a, b,
        b + kUp * (y(v) - .03f), a + kUp * (y(u) - .03f), kRust); }
    g.d.solid(at + kUp * .27f, Vec3(1.4f, .27f, .95f), Surface::Wood);
    if (seed % 3) append(g.small.at(at), anybody(Pose::Lie, seed), nykit::pose(at + Vec3(.15f, .33f, seed & 4 ? .4f : -.4f), -HALF_PI, -.14f));
    if (seed % 5 == 0) place(g.d, NyUse::Seat, at + Vec3(-.1f, .4f, 0), "A wave to lie on", -HALF_PI);
}

void scriptSign(Grounds& g) {
    // It stood on a bottling works that is gone; the word outlived what was in the bottles.
    // One line, as the hand writes it, then what the hand adds after. A unit is 2.9 m.
    static const std::vector<Pt> hand[4] = {
        { { 1.0f, 2.35f }, { .15f, 1.95f }, { -.25f, 1.15f }, { .1f, .28f }, { .9f, 0 }, { 1.65f, .4f }, { 1.92f, 1.2f }, { 1.6f, 2.05f },
            { .95f, 2.36f }, { .55f, 2.2f } },
        { { .75f, .62f }, { 1.15f, .5f }, { 1.6f, -.05f }, { 2.1f, -.12f }, { 2.6f, .3f }, { 2.95f, 1 }, { 2.88f, .35f }, { 3.15f, 0 },
            { 3.55f, .3f }, { 3.78f, 1 }, { 3.7f, .3f }, { 3.92f, 0 }, { 4.25f, .3f }, { 4.52f, 1 }, { 4.42f, .3f }, { 4.62f, 0 },
          { 4.95f, .35f }, { 5.18f, 1 }, { 5.14f, .05f }, { 5.32f, .7f }, { 5.7f, 1 }, { 5.95f, .72f }, { 5.93f, .22f }, { 6.12f, 0 },
              { 6.4f, .35f }, { 6.6f, .97f }, { 7.2f, .95f }, { 6.88f, .5f }, { 6.52f, .04f }, { 7.0f, .06f }, { 7.4f, .05f }, { 7.68f, .4f },
          { 8.1f, 1 }, { 8.48f, .75f }, { 8.45f, .25f }, { 8.1f, 0 }, { 7.78f, .3f }, { 7.9f, .85f }, { 8.35f, .93f }, { 8.8f, .8f },
              { 9.12f, 1.3f }, { 9.34f, 2.1f }, { 9.14f, 2.38f }, { 8.96f, 1.8f }, { 8.98f, .4f }, { 9.22f, 0 }, { 9.55f, .3f },
          { 9.95f, .95f }, { 10.3f, .95f }, { 9.85f, .85f }, { 9.68f, .3f }, { 9.95f, 0 }, { 10.28f, .35f }, { 10.42f, .98f }, { 10.38f, .25f },
              { 10.62f, 0 }, { 11.2f, .3f } },
        { { 11.0f, -.62f }, { 8.5f, -.42f }, { 5.6f, -.50f }, { 3.2f, -.78f }, { 1.3f, -.62f }, { 2.6f, -.98f }, { 5.4f, -.80f } },
            { { 4.60f, 1.45f }, { 4.72f, 1.62f } } };
    const Side f(Vec3(1951, 0, 1110), Vec3(-1, 0, 0));
    const float u = 2.9f, base = 6.2f, left = -5.5f;
    Mesh& m = g.far_(f.at, S::Metal);
    NyPart& glow = g.big.at(f.at);
    auto at = [&](const Pt& p, float o) { return f.p(-u * (p.x + left), base + u * p.y, o); };
    for (int h = 0; h < 4; ++h) {
        const std::vector<Pt> line = smooth(hand[h], h == 3 ? 2 : 4);
        for (size_t i = 0; i + 1 < line.size(); ++i) {
            const Vec3 a = at(line[i], .55f), b = at(line[i + 1], .55f), d = normalizeSafe(b - a, f.right),
                n = cross(f.out, d) * (h == 2 ? .16f : .30f), half = (b - a) * .5f + d * .08f, c = (a + b) * .5f;
            block(m, c, half, n, f.out * .16f, kRed);                           // the tin channel, and three tubes in it
            for (float k : h == 2 ? std::initializer_list<float>{ 0.0f } : std::initializer_list<float>{ -.55f, .0f, .55f }) {
                const Vec3 q = n * k + f.out * .18f, w = normalize(n) * .035f; facing(glow.glow, f.out, a + q - w, b + q - w, b + q + w, a + q + w,
                Vec3(.80f, .30f, .22f)); }
        }
    }
    // The frame: posts, rails, braces behind; legs back to the ground.
    const float x0 = -17.5f, x1 = 18.0f;
    for (int i = 0; i <= 8; ++i) {
        const float x = lerpf(x0, x1, (float)i / 8), top = i == 0 || i == 1 || i == 7 ? 13.6f : 10.4f;
        beam(m, f.p(x, 0, 0), f.p(x, top, 0), .10f, kIron); beam(m, f.p(x, 0, -3.6f), f.p(x, top - 2, 0), .09f, kIron);
        beam(m, f.p(x, 3.4f, 0), f.p(x, 3.4f, -2.4f), .06f, kIron);
        for (float o : { 0.0f, -3.6f }) box(g.of(f.at, S::BoardConcrete), f.p(x, .2f, o), Vec3(.4f, .2f, .4f), kConcrete);
        solidAt(g.d, f, x, 1.5f, 0, .16f, 1.5f, .16f, Surface::Metal); solidAt(g.d, f, x, .6f, -3.5f, .3f, .6f, .3f, Surface::Metal);
        if (i < 8) { const float x2 = lerpf(x0, x1, (float)(i + 1) / 8); beam(m, f.p(x, i & 1 ? 10.3f : 3.4f, 0), f.p(x2, i & 1 ? 3.4f : 10.3f, 0),
            .05f, kIron); }
    }
    for (float y : { 3.4f, 5.4f, 7.9f, 10.3f }) beam(m, f.p(x0, y, 0), f.p(x1, y, 0), .07f, kIron);
    for (float r : { -11.0f, 0.0f, 11.0f }) g.d.lamps.push_back({ f.p(r, 6.5f, 4.5f), Vec3(1, .28f, .20f), 520, 22, 85, 28 });
    text(g.of(f.at, S::Enamel), f.p(0, 2.55f, .1f), f.out, .5f, "THE TONIC OF THE SHORE  SINCE 1911", kWhite * .8f, .02f);
    for (float y : { 2.45f, 3.15f }) beam(g.of(f.at, S::Ironwork), f.p(-9, y, .05f), f.p(9, y, .05f), .03f, kIron);
    g.hold(1952.5f, 1110, 4, 19.5f);
    place(g.d, NyUse::Look, Vec3(1921, 0, 1110), "Quineola: nobody remembers the taste", HALF_PI);
    for (int i = 0; i < 6; ++i) { const float z = 1093.0f + 7.0f * (float)i; lounger(g, Vec3(1924 + 3.0f * (float)(i % 2), .02f, z),
        seedAt(1924, z)); }
}

void tugPlay(Grounds& g) {
    const Vec3 c(1938, 0, kTugZ);
    g.slab(c.x - 15, c.z - 17, c.x + 15, c.z + 17, .043f, Vec3(.07f, .22f, .32f), false);
    for (int i = 0; i < 7; ++i) for (int k = 0; k < 48; ++k) {                  // waves
        const float x = c.x - 14.4f + .6f * (float)k, z = c.z - 14.5f + 4.8f * (float)i;
        auto w = [&](float q) { return Vec3(q, .056f, z + .5f * std::sin(1.3f * q + (float)i)); };
        facing(g.of(c, S::Pavement), kUp, w(x), w(x + .6f), w(x + .6f) + Vec3(0, 0, .22f), w(x) + Vec3(0, 0, .22f), Vec3(.20f, .42f, .50f));
    }
    // The hull by its sections: half its breadth at a distance from the stern.
    const float D = .8f, stern = c.z - 7.5f, len = 15;
    auto beam_ = [](float t) { return 2.7f * std::sqrt(std::min(1.0f, t * 7 + .35f)) * std::sqrt(std::max(0.0f,
        1 - std::pow(std::max(0.0f, (t - .45f) / .55f), 2.4f))); };
    auto sheer = [&](float t) { return D + .45f + .75f * sq(std::max(0.0f, t - .45f) / .55f); };
    Mesh& m = g.of(c, S::Metal);
    Mesh& w = g.of(c, S::Wood);
    const int n = 18;
    const Vec3 hull = kRed * .95f, trim = kTar;
    for (int i = 0; i < n; ++i) {
        const float t0 = (float)i / n, t1 = (float)(i + 1) / n, z0 = stern + len * t0, z1 = stern + len * t1, b0 = beam_(t0), b1 = beam_(t1);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 a(c.x + s * b0 * .9f, 0, z0), b(c.x + s * b1 * .9f, 0, z1), e(c.x + s * b1, .5f, z1), d(c.x + s * b0, .5f, z0),
                a2(c.x + s * b0, sheer(t0), z0), b2(c.x + s * b1, sheer(t1), z1);
            facing(m, Vec3(s, 0, 0), a, b, e, d, trim); facing(m, Vec3(s, 0, 0), d, e, b2, a2, hull);
            const Vec3 in(-s * .12f, 0, 0);
            if (b1 > .15f) { facing(m, Vec3(-s, 0, 0), Vec3(a2.x, D, z0) + in, Vec3(b2.x, D, z1) + in, b2 + in, a2 + in, hull * .8f);
                facing(m, kUp, a2, b2, b2 + in, a2 + in, kWhite); }
            // tyres
            if (i % 3 == 1 && i < 16) { const Vec3 q = (a2 + b2) * .5f - kUp * .42f + Vec3(s * .10f, 0, 0); for (int k = 0; k < 10;
                ++k) { auto o = [&](int j) { const float r = TWO_PI * (float)j / 10; return q + Vec3(0, .30f * std::sin(r), .30f * std::cos(r)); };
                beam(m, o(k), o(k + 1), .09f, Vec3(.05f, .05f, .05f)); } }
        }
        facing(w, kUp, Vec3(c.x - b0, D, z0), Vec3(c.x + b0, D, z0), Vec3(c.x + b1, D, z1), Vec3(c.x - b1, D, z1), kPlank);
    }
    facing(m, Vec3(0, 0, -1), Vec3(c.x - beam_(0) * .9f, 0, stern), Vec3(c.x + beam_(0) * .9f, 0, stern), Vec3(c.x + beam_(0), D + .02f, stern),
        Vec3(c.x - beam_(0), D + .02f, stern), hull);
    // The floor in three boxes that fit the curve, the steps up at the stern, the sides.
    g.d.solid(Vec3(c.x, .5f * D, stern + 5.6f), Vec3(2.55f, .5f * D, 5.6f), Surface::Wood); g.d.solid(Vec3(c.x, .5f * D, stern + 12.0f),
        Vec3(1.9f, .5f * D, .9f), Surface::Wood); g.d.solid(Vec3(c.x, .5f * D, stern + 13.6f), Vec3(1.0f, .5f * D, .8f), Surface::Wood);
    for (float s : { -1.0f, 1.0f }) { g.d.solid(Vec3(c.x + s * 2.6f, .7f, stern + 6.2f), Vec3(.09f, .7f, 5.0f), Surface::Metal);
        g.d.solid(Vec3(c.x + s * 1.9f, .75f, stern + 12.3f), Vec3(.3f, .75f, 1.1f), Surface::Metal); }
    stairs(g.d, w, Vec3(c.x, 0, stern - 1.4f), Vec3(0, 0, 1), 1.6f, D, 1.4f, 5, kOak, 0, Surface::Wood);
    // A wheelhouse one can stand in, with a wheel; the funnel; a mast with flags.
    const Vec3 h(c.x, D, stern + 8.2f);
    const float a = 1.5f, hi = 2.4f;
    wall(g.d, w, h + Vec3(-a, 0, -a), Vec3(1, 0, 0), 2 * a, hi, .12f, { { a - .55f, a + .55f, 0, 2.05f } }, kWhite, Surface::Wood);
    wall(g.d, w, h + Vec3(-a, 0, a), Vec3(1, 0, 0), 2 * a, hi, .12f, { { .3f, 1.3f, 1.0f, 1.9f }, { 1.7f, 2.7f, 1.0f, 1.9f } }, kWhite,
        Surface::Wood);
    for (float s : { -1.0f, 1.0f }) wall(g.d, w, h + Vec3(s * (a - .06f), 0, -a + .07f), Vec3(0, 0, 1), 2 * a - .14f, hi, .12f,
        { { .7f, 2.1f, 1.0f, 1.9f } }, kWhite * .97f, Surface::Wood);
    box(w, h + kUp * (hi + .07f), Vec3(a + .35f, .07f, a + .35f), kRed); g.d.solid(h + kUp * (hi + .07f), Vec3(a + .3f, .07f, a + .3f),
        Surface::Wood);
    hoop(g.fine(h, S::Wood), h + Vec3(0, 1.15f, 1.0f), Vec3(.38f, 0, 0), kUp * .38f, .025f, kOak, 12); for (int i = 0; i < 4;
        ++i) { const float q = .785f * (float)i; const Vec3 r(.5f * std::cos(q), .5f * std::sin(q), 0);
        beam(g.fine(h, S::Wood), h + Vec3(0, 1.15f, 1.0f) - r, h + Vec3(0, 1.15f, 1.0f) + r, .016f, kOak); }
    rod(g.fine(h, S::GoldLeaf), h + Vec3(0, 1.15f, 1.0f), h + Vec3(0, 1.0f, 1.4f), .05f, .05f, kGilt, 7);
    text(m, h + Vec3(0, hi + .22f, a + .40f), Vec3(0, 0, 1), .34f, "LITTLE NORA", kGilt, .02f); text(m, Vec3(c.x, .52f, stern - .02f),
        Vec3(0, 0, -1), .20f, "LITTLE NORA", kWhite);
    const Vec3 k(c.x, D, stern + 4.4f);
    lathe(m, k, { { .62f, 0 }, { .62f, .5f }, { .55f, .55f }, { .52f, 3.1f } }, kTar, 14); lathe(m, k, { { .56f, 1.7f }, { .55f, 2.4f } }, kYellow,
        14); lathe(m, k, { { .60f, 3.1f }, { .60f, 3.25f }, { .45f, 3.25f }, { .45f, 2.9f }, { 0, 2.9f } }, kTar * 1.3f, 14);
    g.d.solid(k + kUp * 1.6f, Vec3(.55f, 1.6f, .55f), Surface::Metal);
    const Vec3 mast = h + Vec3(0, hi + .14f, -.6f);
    rod(m, mast, mast + kUp * 3.4f, .05f, .03f, kWhite, 6);
    for (int i = 0; i < 12; ++i) { const float t = ((float)i + .5f) / 12; const Vec3 p = lerp(mast + kUp * 3.3f, Vec3(c.x, 1.9f, stern + len - .4f),
        t); for (float e : { -1.0f, 1.0f }) tri(g.fine(p, S::Plaster), Vec3(e, 0, 0), p, p + Vec3(0, -.06f, .34f), p + Vec3(0, -.42f, .14f),
        i % 3 ? i % 3 > 1 ? kYellow : kBlue * 1.4f : kRed); }
    // Off the side, a slide; off the other, a net. Barrels, a crane that lifts sand.
    const Vec3 s0(c.x + 2.65f, D + .5f, stern + 11.4f);
    for (float e : { 1.0f, -1.0f }) facing(m, kUp * e, s0 + Vec3(-.6f, .01f * e, -.35f), s0 + Vec3(-.6f, .01f * e, .35f),
        s0 + Vec3(3, -.95f + .01f * e, .35f), s0 + Vec3(3, -.95f + .01f * e, -.35f), kYellow);
    for (float e : { -.37f, .37f }) block(m, s0 + Vec3(1.2f, -.38f, e), Vec3(1.8f, -.475f, 0), kUp * .12f, Vec3(0, 0, .02f), kYellow * .8f);
    for (int i = 0; i < 5; ++i) { const Vec3 p = c + Vec3(-7.5f + .9f * (float)(i % 3), 0, -6.5f + 1.2f * (float)(i / 2));
        lathe(g.fine(p, S::Wood), p, { { .26f, 0 }, { .34f, .4f }, { .26f, .8f }, { .23f, .8f }, { 0, .76f } }, i & 1 ? kOak : kBlue, 10);
        g.d.solid(p + kUp * .4f, Vec3(.28f, .4f, .28f), Surface::Wood); }
    // buoys, ashore
    for (int i = 0; i < 3; ++i) { const Vec3 p = c + Vec3(-8, 0, 2.5f + 3.6f * (float)i);
        lathe(m, p, { { .7f, 0 }, { .75f, .35f }, { .3f, 1.5f }, { .3f, 1.9f }, { 0, 2.0f } }, i == 1 ? Vec3(.10f, .36f, .18f) : kRed, 12);
        lathe(g.posts.at(p).glow, p, { { .12f, 2.0f }, { .10f, 2.25f }, { 0, 2.3f } }, i == 1 ? Vec3(.2f, .8f, .4f) : Vec3(.8f, .25f, .15f), 7);
        g.d.solid(p + kUp * .9f, Vec3(.5f, .9f, .5f), Surface::Metal); }
    for (int i = 0; i < 4; ++i) { const Vec3 p = c + Vec3(12.6f, 0, -12 + 8.0f * (float)i); bench(g.d, g.small.at(p), p, -HALF_PI, kOak, kIron);
        if (i != 1) sitter(g, p + Vec3(0, .46f, .3f), -HALF_PI, 1234u + (uint32_t)i * 57u); }
    for (int i = 0; i < 5; ++i) { uint32_t s = seedAt((float)i, 9, 81); const Vec3 p = i < 2 ? h + Vec3(-.5f + (float)i, 0, .4f) : c + Vec3(pick(s,
        4, 9), .05f, pick(s, -9, 9)); append(g.small.at(p), anybody(i & 1 ? Pose::Reach : Pose::Stand, s), nykit::pose(p, i < 2 ? 0 : pick(s, 0, 6),
        0, 0, .68f)); }
    g.hold(c.x, c.z, 16, 18);
    g.d.labels.push_back({ "Tug playground", c, 2 });
}

void beach(Grounds& g) {
    const float x0 = 1919, x1 = 1959, z0 = 994, z1 = 1052;
    for (int i = 0; i < 6; ++i) { const float a = lerpf(z0, z1, (float)i / 6), b = lerpf(z0, z1, (float)(i + 1) / 6);
        Mesh& m = g.far_(Vec3(1939, 0, a), S::Pavement); const size_t first = m.verts.size(); mat(m, x0, a, x1, b, .045f, kSand);
        nyFinish(m, first, NyFinish::Turf); }
    for (int i = 0; i < 24; ++i) { const float u = (float)i / 24, z = lerpf(z0, z1, u);
        for (float x : { x0, x1 }) if (i % 6 != 2) block(g.fine(Vec3(x, 0, z), S::Wood), Vec3(x, .10f, z + 1.2f), Vec3(.13f, 0, 0), kUp * .10f,
        Vec3(0, 0, 1.19f), kOak * .8f); }
    static const Vec3 dye[5] = { { .60f, .08f, .06f }, { .10f, .28f, .50f }, { .64f, .46f, .08f }, { .10f, .42f, .34f }, { .58f, .26f, .10f } };
    for (int i = 0; i < 20; ++i) {
        const Vec3 p(x0 + 5 + 7.6f * (float)(i % 5), .05f, z0 + 6 + 11.0f * (float)(i / 5));
        uint32_t s = seedAt(p.x, p.z);
        if (i / 5 == 2 && i % 5 > 1) continue;                                  // the net stands there
        const Vec3 a = dye[dice(s, 5)];
        parasol(g.of(p, S::Moulded), p, 1.7f, 2.5f, a, kWhite);
        g.d.solid(p + kUp * 1.1f, Vec3(.05f, 1.1f, .05f), Surface::Metal);
        for (float e : { -1.05f, 1.05f }) {                                     // canvas chairs, both to the west
            const Vec3 q = p + Vec3(.3f, 0, e);
            Mesh& w = g.fine(q, S::Wood);
            for (float o : { -.3f, .3f }) { beam(w, q + Vec3(-.65f, 0, o), q + Vec3(.55f, .95f, o), .02f, kOak);
                beam(w, q + Vec3(.45f, 0, o), q + Vec3(-.45f, .45f, o), .02f, kOak); }
            cloth(g.fine(q, S::Plaster), q + Vec3(-.45f, .44f, -.27f), q + Vec3(-.45f, .44f, .27f), q + Vec3(.05f, .30f, .27f),
                q + Vec3(.05f, .30f, -.27f), a); cloth(g.fine(q, S::Plaster), q + Vec3(.05f, .30f, -.27f), q + Vec3(.05f, .30f, .27f),
                q + Vec3(.55f, .94f, .27f), q + Vec3(.55f, .94f, -.27f), a);
            if (rnd(s) < .4f) sitter(g, q + Vec3(.02f, .32f, 0), -HALF_PI, s);
        }
        lathe(g.fine(p, S::Plaster), p + Vec3(-1.1f, 0, .2f), { { .11f, 0 }, { .15f, .22f }, { .13f, .22f }, { 0, .04f } }, dye[dice(s, 5)], 8);
    }
    {   // Volleyball: a net, four who wait for the ball.
        const Vec3 c(1948, .05f, z0 + 28);
        for (float e : { -4.0f, 4.0f }) { rod(g.of(c, S::Metal), c + Vec3(0, 0, e), c + Vec3(0, 2.4f, e), .05f, .05f, kYellow, 7);
            g.d.solid(c + Vec3(0, 1.2f, e), Vec3(.07f, 1.2f, .07f), Surface::Metal); }
        for (int i = 0; i <= 5; ++i) beam(g.fine(c, S::Plaster), c + Vec3(0, 1.4f + .2f * (float)i, -4), c + Vec3(0, 1.4f + .2f * (float)i, 4),
            i == 5 ? .03f : .006f, kWhite);
        for (int i = 1; i < 28; ++i) beam(g.stones.at(c).of(S::Plaster), c + Vec3(0, 1.4f, -4 + 8.0f * (float)i / 28),
            c + Vec3(0, 2.4f, -4 + 8.0f * (float)i / 28), .006f, kWhite);
        for (int i = 0; i < 4; ++i) { const float e = i < 2 ? -1.0f : 1.0f; const Vec3 p = c + Vec3(e * (2.2f + (float)(i & 1) * 1.8f), 0,
            i & 1 ? 1.7f : -1.5f); append(g.small.at(p), anybody(i & 1 ? Pose::Hold : Pose::Reach, 88u + (uint32_t)i * 13u),
            nykit::pose(p, -e * HALF_PI)); }
    }
    {   // Nobody may swim here; somebody watches all the same.
        const Vec3 p(1922.5f, .05f, z0 + 23);
        Mesh& w = g.of(p, S::Wood);
        for (float x : { -.6f, .6f }) for (float z : { -.6f, .6f }) beam(w, p + Vec3(x * 1.4f, 0, z * 1.4f), p + Vec3(x, 2.0f, z), .06f, kWhite);
        box(w, p + kUp * 2.0f, Vec3(.75f, .05f, .75f), kWhite); block(w, p + Vec3(.55f, 2.7f, 0), Vec3(.04f, 0, 0), kUp * .45f, Vec3(0, 0, .6f),
            kRed); box(w, p + Vec3(.1f, 2.4f, 0), Vec3(.35f, .04f, .55f), kWhite);
        for (int i = 0; i < 6; ++i) beam(w, p + Vec3(-.80f + .035f * (float)i, .3f * (float)(i + 1), -.5f), p + Vec3(-.80f + .035f * (float)i,
            .3f * (float)(i + 1), .5f), .03f, kOak);
        sitter(g, p + Vec3(-.05f, 2.45f, 0), -HALF_PI, 911); parasol(g.of(p, S::Moulded), p + Vec3(.5f, 2.0f, .5f), 1.2f, 2.0f, kRed, kWhite);
        g.d.solid(p + kUp * 1.3f, Vec3(.8f, 1.3f, .8f), Surface::Wood);
    }
    g.hold(1939, 1023, 21, 30);
    cart(g, Vec3(1915.4f, 0, 1034), HALF_PI, "ICES", kBlue * 1.6f);
    g.d.labels.push_back({ "Gantry beach", Vec3(1939, 0, 1023), 2 });
    place(g.d, NyUse::Seat, Vec3(1924.3f, .1f, 1001), "Beach chair", -HALF_PI);
}

void kayaks(Grounds& g) {
    // A boathouse of corrugated tin with its doors up, racks, a float to launch from.
    const Side f(Vec3(1936, 0, 958), Vec3(-1, 0, 0));
    const Vec3 c = f.at;
    NyPart& p = g.big.at(c);
    Mesh& m = p.of(S::Metal);
    const float hx = 6, hz = 9, high = 3.8f;
    const Vec3 tin(.12f, .30f, .36f);
    wall(g.d, m, c + Vec3(-hx, 0, -hz), Vec3(0, 0, 1), 2 * hz, high, .2f, { { 1.2f, 5.4f, 0, 3.0f }, { 6.9f, 11.1f, 0, 3.0f },
        { 12.6f, 16.8f, 0, 3.0f } }, tin, Surface::Metal);
    wall(g.d, m, c + Vec3(hx, 0, -hz), Vec3(0, 0, 1), 2 * hz, high, .2f, { { 3, 6, 1.8f, 2.8f }, { 12, 15, 1.8f, 2.8f } }, tin, Surface::Metal);
    for (float s : { -1.0f, 1.0f }) wall(g.d, m, c + Vec3(-hx + .1f, 0, s * (hz - .1f)), Vec3(1, 0, 0), 2 * hx - .2f, high, .2f, {}, tin * .95f,
        Surface::Metal);
    gable(p, c + kUp * high, Vec3(0, 0, 1), hz, hx, 1.9f, .5f, kStainless * .8f, S::Metal, tin);
    g.d.solid(c + kUp * (high + .3f), Vec3(hx, .3f, hz), Surface::Metal);
    mat(g.far_(c, S::Pavement), c.x - hx + .1f, c.z - hz + .1f, c.x + hx - .1f, c.z + hz - .1f, .05f, kConcrete);
    facing(m, -kUp, c + Vec3(-hx + .1f, high - .02f, -hz + .1f), c + Vec3(hx - .1f, high - .02f, -hz + .1f), c + Vec3(hx - .1f, high - .02f,
        hz - .1f), c + Vec3(-hx + .1f, high - .02f, hz - .1f), kStainless * .5f);
    text(m, f.p(0, 3.12f, hx + .13f), f.out, .40f, "KAYAKS FREE TODAY", kWhite, .02f);
    static const Vec3 dye[5] = { { .64f, .46f, .07f }, { .58f, .22f, .06f }, { .10f, .30f, .54f }, { .16f, .44f, .20f }, { .60f, .08f, .10f } };
    auto hull = [&](const Vec3& at, bool alongZ, int i) { NyPart q; ball(q.of(S::Plaster), Vec3(), Vec3(.31f, .17f, 2.0f), dye[i % 5], 5, 9);
        lathe(q.of(S::Plaster), Vec3(0, .12f, -.1f), { { .27f, 0 }, { .27f, .07f }, { .20f, .07f }, { 0, .055f } }, kIron, 9);
        append(g.small.at(at), q, nykit::pose(at, alongZ ? 0 : HALF_PI)); };
    for (int s = 0; s < 2; ++s) for (int k = 0; k < 3; ++k) {                   // racks indoors at both ends, one outside
        const float z = c.z + (s ? 1.0f : -1.0f) * (hz - .85f), y = .55f + .95f * (float)k;
        hull(Vec3(c.x, y + .2f, z), false, k + 2 * s);
        for (float x : { -1.4f, 1.4f }) beam(g.fine(c, S::Ironwork), Vec3(c.x + x, y, z - .45f), Vec3(c.x + x, y, z + .45f), .035f, kIron);
        if (!k) { for (float x : { -1.4f, 1.4f }) for (float e : { -.45f, .45f }) beam(g.fine(c, S::Metal), Vec3(c.x + x, 0, z + e),
            Vec3(c.x + x, 2.9f, z + e), .035f, kIron); g.d.solid(Vec3(c.x, 1.4f, z), Vec3(2, 1.4f, .5f), Surface::Metal); }
    }
    for (int i = 0; i < 12; ++i) { const Vec3 q = c + Vec3(hx - .16f, 0, -2.6f + .45f * (float)i); if (i & 1) lathe(g.fine(q, S::Plaster),
        q + Vec3(-.12f, 1.15f, 0), { { .15f, 0 }, { .17f, .4f }, { .07f, .5f } }, kYellow, 7);
        else { beam(g.fine(q, S::Wood), q + kUp * .15f, q + kUp * 1.9f, .016f, kIron); block(g.fine(q, S::Plaster), q + kUp * 2.05f,
        Vec3(.01f, 0, 0), kUp * .2f, Vec3(0, 0, .08f), dye[i % 5]); } }
    const Vec3 t = c + Vec3(1.5f, .05f, 0);
    box(g.fine(t, S::Wood), t + kUp * .45f, Vec3(.4f, .45f, 1.3f), kOak); g.d.solid(t + kUp * .45f, Vec3(.4f, .45f, 1.3f), Surface::Wood);
    append(g.small.at(t), anybody(Pose::Reach, 2024), nykit::pose(t + Vec3(1.0f, 0, 0), -HALF_PI));
    for (float z : { -4.5f, 4.5f }) roomLamp(g.d, c + Vec3(0, high - .3f, z), kCool, 90, 11);
    room(g.d, c + Vec3(-hx + .1f, 0, -hz + .1f), c + Vec3(hx - .1f, high, hz - .1f), "Kayak shed", .5f, .35f);
    place(g.d, NyUse::Look, t + Vec3(-1.4f, 0, 0), "Kayaks: sign here, get wet", HALF_PI);
    // The float, a step down from the quay, paddlers' things on it.
    const Vec3 o(1892.5f, 0, 958);
    box(g.far_(o, S::Planks), o + kUp * -.10f, Vec3(7.5f, .22f, 5), kPlank); g.d.solid(o + kUp * -.10f, Vec3(7.5f, .22f, 5), Surface::Wood);
    for (int i = 0; i < 9; ++i) mat(g.of(o, S::Wood), o.x - 7.4f, o.z - 4.9f + 1.09f * (float)i, o.x + 7.3f, o.z - 3.86f + 1.09f * (float)i, .134f,
        kPlank * (i & 1 ? 1.15f : .95f));
    for (float x : { -5.0f, 5.0f }) for (float e : { -5.4f, 5.4f }) { rod(g.of(o, S::Metal), o + Vec3(x, -2.2f, e), o + Vec3(x, 2.2f, e), .2f, .2f,
        kSteel, 9); }
    for (int i = 0; i < 4; ++i) hull(o + Vec3(-3.5f + 1.1f * (float)i, .32f, i & 1 ? 1.6f : -1.8f), true, i);
    append(g.small.at(o), anybody(Pose::Hold, 87), nykit::pose(o + Vec3(4, .14f, 1.5f), -HALF_PI));
    g.hold(1936, 958, 8, 11);
    g.d.labels.push_back({ "Kayak shed", c, 2 });
}

void dogRun(Grounds& g) {
    const float hx = 16, hz = 15.5f;
    const Vec3 c(kDogX, 0, kDogZ);
    for (int i = 0; i < 2; ++i) { Mesh& m = g.far_(c, S::Pavement); const size_t first = m.verts.size();
        mat(m, c.x - hx + 16.0f * (float)i, c.z - hz, c.x - hx + 16.0f * (float)(i + 1), c.z + hz, .034f, Vec3(.40f, .33f, .23f));
        nyFinish(m, first, NyFinish::Turf); }
    auto side = [&](const Vec3& a, const Vec3& b) { chain(g.fine((a + b) * .5f, S::Ironwork), a, b, 1.3f, kIron * 2, .4f);
        railing(g.of((a + b) * .5f, S::Ironwork), a, b, 1.3f, 4, kIron * 2, 1); fenceSolid(g.d, a, b, 1.3f); };
    side(c + Vec3(-hx, 0, -hz), c + Vec3(hx, 0, -hz)); side(c + Vec3(-hx, 0, hz), c + Vec3(hx, 0, hz));
    side(c + Vec3(hx, 0, -hz), c + Vec3(hx, 0, hz));
    side(c + Vec3(-hx, 0, -hz), c + Vec3(-hx, 0, -1)); side(c + Vec3(-hx, 0, 1), c + Vec3(-hx, 0, hz));
    // Two gates with a pen between, or half the dogs would be on the ferry.
    for (float z : { -1.0f, 1.0f }) side(c + Vec3(-hx - 2.4f, 0, z), c + Vec3(-hx, 0, z));
    for (int i = 0; i < 2; ++i) { const Vec3 p = c + Vec3(-hx - 2.4f * (float)i, 0, 1); railing(g.fine(p, S::Metal), p, p + Vec3(i ? -.9f : .9f, 0,
        .1f), 1.2f, .15f, kRed, 1, .012f); }
    // Logs to jump, a tunnel, a trough, a post much visited.
    for (int i = 0; i < 3; ++i) { const Vec3 p = c + Vec3(13.6f, 0, -9 + 8.0f * (float)i); rod(g.of(p, S::Wood), p + Vec3(0, .28f, -1.8f),
        p + Vec3(0, .28f, 1.8f), .28f, .25f, kOak * .7f, 9); g.d.solid(p + kUp * .27f, Vec3(.25f, .27f, 1.8f), Surface::Wood); }
    { const Vec3 p = c + Vec3(-14.6f, 0, 12.6f); lathe(g.of(p, S::Metal), p, { { .3f, 0 }, { .24f, .12f }, { .22f, .7f }, { .3f, .78f },
        { .2f, .95f }, { 0, 1.02f } }, kRed, 10); g.d.solid(p + kUp * .5f, Vec3(.25f, .5f, .25f), Surface::Metal);
        lathe(g.fine(p, S::Metal), p + Vec3(1.3f, 0, 0), { { .4f, 0 }, { .46f, .22f }, { .4f, .22f }, { 0, .15f } }, kStainless, 12); }
    for (int i = 0; i < 4; ++i) { const Vec3 p = c + Vec3(-11 + 6.5f * (float)i, .02f, hz - .9f); bench(g.d, g.small.at(p), p, PI, kOak, kIron);
        if (i & 1) sitter(g, p + Vec3(.2f, .46f, 0), PI, 5550u + (uint32_t)i);
        else append(g.small.at(p), anybody(Pose::Stand, 99u + (uint32_t)i * 5u), nykit::pose(p + Vec3(1.4f, 0, -.4f), 2.8f)); }
    poster(g, c + Vec3(-hx - 1.2f, 0, -2.6f), Vec3(-1, 0, 0), "DOG RUN", "SHUT BOTH GATES");
    g.hold(c.x - 1, c.z, hx + 2.5f, hz + 1);
    g.d.labels.push_back({ "Dog run", c, 2 });
}

void allotments(Grounds& g) {
    // Raised beds in three rows, each somebody's pride; a glasshouse, a scarecrow, a pump.
    const float x0 = 1922, z0 = 1640;
    static const Vec3 crop[6] = { { .34f, .56f, .22f }, { .20f, .42f, .20f }, { .52f, .62f, .24f }, { .30f, .22f, .34f }, { .42f, .60f, .30f },
        { .60f, .56f, .24f } }, fruit[4] = { { .62f, .10f, .05f }, { .66f, .42f, .06f }, { .30f, .10f, .36f }, { .64f, .60f, .20f } };
    g.slab(x0 - 1.5f, z0 - 1.5f, x0 + 34, z0 + 40, .040f, Vec3(.40f, .34f, .25f), false);
    for (int i = 0; i < 27; ++i) {
        const Vec3 p(x0 + 5 + 11.5f * (float)(i % 3), .04f, z0 + 2 + 4.3f * (float)(i / 3));
        if (i % 3 == 1 && i / 3 == 4) continue;
        uint32_t s = seedAt(p.x, p.z);
        box(g.of(p, S::Wood), p + kUp * .2f, Vec3(3.6f, .2f, 1.0f), kOak * pick(s, .7f, 1.1f)); box(g.fine(p, S::Pavement), p + kUp * .39f,
            Vec3(3.5f, .03f, .9f), kSoil);
        g.d.solid(p + kUp * .21f, Vec3(3.6f, .21f, 1.0f), Surface::Wood);
        const int kind = dice(s, 4);
        const Vec3 col = crop[dice(s, 6)], f = fruit[dice(s, 4)];
        for (int k = 0; k < 12; ++k) {
            const Vec3 q = p + Vec3(-3.0f + .55f * (float)k, .41f, (k & 1 ? .38f : -.38f));
            // cabbages
            if (kind == 0) ball(g.fine(q, S::Grass), q + kUp * .1f, Vec3(.22f, .16f, .22f), col, 3, 7);
            // canes
            else if (kind == 1) { if (k % 2 == 0) { beam(g.fine(q, S::Wood), q, q + Vec3(.05f, 1.6f, .38f), .014f, kOak);
                beam(g.fine(q, S::Wood), q + Vec3(0, 0, .76f), q + Vec3(.05f, 1.6f, .38f), .014f, kOak); } tuft(g.fine(q, S::Grass), q + kUp * .1f,
                1.2f, .15f, col, s, 4); ball(g.fine(q, S::Plaster), q + Vec3(.05f, pick(s, .5f, 1.1f), 0), Vec3(.05f, .06f, .05f), f, 3, 5); }
            else if (kind == 2) { tuft(g.fine(q, S::Grass), q, .45f, .16f, col, s, 4); }
            // sunflowers
            else { tuft(g.fine(q, S::Grass), q, .9f, .05f, kLeaf, s, 3); ball(g.fine(q, S::Plaster), q + kUp * .95f, Vec3(.13f, .13f, .05f),
                k % 3 ? fruit[1] : kWhite, 3, 7); }
        }
        if (i % 5 == 0) append(g.small.at(p), anybody(i & 1 ? Pose::Reach : Pose::Hold, s), nykit::pose(p + Vec3(1, 0, -1.6f), 0));
    }
    const Vec3 h(x0 + 16.5f, .04f, z0 + 19.2f);                                 // the scarecrow has the middle bed
    beam(g.fine(h, S::Wood), h, h + kUp * 1.75f, .03f, kOak); beam(g.fine(h, S::Wood), h + Vec3(-.8f, 1.35f, 0), h + Vec3(.8f, 1.35f, 0), .025f,
        kOak);
    lathe(g.fine(h, S::Moulded), h, { { .30f, .7f }, { .22f, 1.1f }, { .24f, 1.4f }, { .06f, 1.5f } }, kRed * .8f, 8);
    ball(g.fine(h, S::Plaster), h + kUp * 1.72f, Vec3(.13f, .16f, .13f), kSand, 4, 7);
        lathe(g.fine(h, S::Plaster), h, { { .3f, 1.80f }, { .15f, 1.84f }, { .12f, 2.02f }, { 0, 2.02f } }, kOak, 9);
    const Vec3 v(x0 + 28, .04f, z0 + 35.2f);
    NyPart& q = g.posts.at(v);
    for (float s : { -1.0f, 1.0f }) { block(q.glass, v + Vec3(0, 1, s * 1.6f), Vec3(2.6f, 0, 0), kUp, Vec3(0, 0, .012f), Vec3(.42f, .50f, .48f));
        for (float e : { -1.0f, 1.0f }) facing(q.glass, kUp * e, v + Vec3(-2.6f, 2, s * 1.6f), v + Vec3(2.6f, 2, s * 1.6f), v + Vec3(2.6f, 2.9f, 0),
        v + Vec3(-2.6f, 2.9f, 0), Vec3(.42f, .50f, .48f)); }
    for (int i = 0; i <= 4; ++i) { const float x = -2.6f + 1.3f * (float)i;
        for (float s : { -1.0f, 1.0f }) { beam(q.of(S::Enamel), v + Vec3(x, 0, s * 1.6f), v + Vec3(x, 2, s * 1.6f), .03f, kWhite);
        beam(q.of(S::Enamel), v + Vec3(x, 2, s * 1.6f), v + Vec3(x, 2.9f, 0), .03f, kWhite); } }
    beam(q.of(S::Enamel), v + Vec3(-2.6f, 2.9f, 0), v + Vec3(2.6f, 2.9f, 0), .035f, kWhite); g.d.solid(v + kUp * 1.2f, Vec3(2.65f, 1.2f, 1.65f),
        Surface::Glass);
    for (int i = 0; i < 10; ++i) { const Vec3 p = v + Vec3(-2.2f + .48f * (float)i, .05f, i & 1 ? .8f : -.8f); uint32_t s = seedAt(p.x, p.z);
        tuft(g.fine(p, S::Grass), p, 1.3f, .15f, kLeaf, s, 4); }
    g.hold(x0 + 16, z0 + 19, 19, 22);
    poster(g, Vec3(1919.2f, 0, z0 + 6), Vec3(-1, 0, 0), "POINT ALLOTMENTS", "WAITING LIST 9 YEARS");
    g.d.labels.push_back({ "Allotments", Vec3(x0 + 16, 0, z0 + 19), 2 });
}

void lawns(Grounds& g) {
    // Hammocks slung in threes from red posts.
    for (int i = 0; i < 5; ++i) {
        const Vec3 c(1938 + 6.0f * (float)(i % 2), 0, 1344.5f + 7.0f * (float)i);
        const float yaw = -HALF_PI;
        for (float s : { -1.0f, 1.0f }) { const Vec3 p = c + Vec3(s * 1.9f, 0, 0); rod(g.of(p, S::Metal), p, p + Vec3(s * .2f, 1.5f, 0), .06f, .05f,
            kRed, 7); g.d.solid(p + kUp * .75f, Vec3(.09f, .75f, .09f), Surface::Metal); }
        auto y = [](float u) { return .50f + .85f * u * u; };
        const Vec3 col = i & 1 ? kYellow : kBlue * 1.8f;
        for (int k = 0; k < 8; ++k) { const float a = -1 + .25f * (float)k, b = a + .25f, wa = .5f * std::sqrt(std::max(.02f, 1 - a * a)),
            wb = .5f * std::sqrt(std::max(.02f, 1 - b * b)); cloth(g.fine(c, S::Plaster), c + Vec3(1.95f * a, y(a), -wa), c + Vec3(1.95f * a, y(a),
            wa), c + Vec3(1.95f * b, y(b), wb), c + Vec3(1.95f * b, y(b), -wb), col * (k & 1 ? 1.0f : .85f)); }
        if (i != 2) append(g.small.at(c), anybody(Pose::Lie, 340u + (uint32_t)i * 11u), nykit::pose(c + kUp * .47f, yaw, -.05f));
        g.hold(c.x, c.z, 3, 1.5f);
    }
    place(g.d, NyUse::Seat, Vec3(1938, .5f, 1358.5f), "Hammock", -HALF_PI);
    // The misting table: twenty-four metres of blue stone under a wave of steel, cold smoke rising.
    const Vec3 c(1930, 0, 1604);
    g.slab(c.x - 4, c.z - 14, c.x + 4, c.z + 14, .046f, kGranite * 1.15f);
    box(g.of(c, S::Stone), c + kUp * .38f, Vec3(.35f, .38f, 11.5f), kGranite * .7f); box(g.of(c, S::Stone), c + kUp * .80f, Vec3(.95f, .05f, 12),
        kGranite * .55f);
    g.d.solid(c + kUp * .42f, Vec3(.95f, .43f, 12), Surface::Stone);
    Mesh& m = g.far_(c, S::Metal);
    auto roof = [](float z) { return 3.1f + .45f * std::sin(.42f * z); };
    for (int i = 0; i < 24; ++i) { const float a = -12.5f + 25.0f * (float)i / 24, b = a + 25.0f / 24; for (float e : { 1.0f, -1.0f }) facing(m,
        kUp * e, c + Vec3(-1.7f, roof(a) + .03f * e, a), c + Vec3(1.7f, roof(a) + .03f * e, a), c + Vec3(1.7f, roof(b) + .03f * e, b),
        c + Vec3(-1.7f, roof(b) + .03f * e, b), kStainless * (e > 0 ? .95f : .6f)); }
    for (int i = 0; i < 5; ++i) { const float z = -11 + 5.5f * (float)i; for (float x : { -1.4f, 1.4f }) { beam(m, c + Vec3(x, 0, z),
        c + Vec3(x, roof(z), z), .05f, kStainless * .7f); g.d.solid(c + Vec3(x, 1.4f, z), Vec3(.07f, 1.4f, .07f), Surface::Metal); } }
    for (int i = 0; i < 30; ++i) { uint32_t s = seedAt((float)i, 5, 91); const Vec3 p = c + Vec3(pick(s, -.5f, .5f), .92f + pick(s, 0, .5f),
        -11.5f + .79f * (float)i); ball(g.fine(p, S::Plaster), p, Vec3(.20f, .07f, .30f) * pick(s, .6f, 1.2f), Vec3(.62f, .66f, .67f), 3, 6); }
    for (int i = 0; i < 16; ++i) { uint32_t s = seedAt((float)i, 6, 92); const float e = i & 1 ? 1.0f : -1.0f; const Vec3 p = c + Vec3(e * 1.5f, 0,
        -10 + 1.35f * (float)i); if (std::fabs(std::remainder(p.z - c.z + 11, 5.5f)) < .5f) continue;
        lathe(g.fine(p, S::Metal), p, { { .2f, 0 }, { .04f, .04f }, { .04f, .56f }, { .2f, .6f }, { .2f, .64f }, { 0, .64f } }, kStainless, 9);
        if (rnd(s) < .4f) sitter(g, p + kUp * .65f, -e * HALF_PI, s); }
    g.hold(c.x, c.z, 4.5f, 14.5f);
    place(g.d, NyUse::Look, c + Vec3(-3.2f, .05f, 0), "The misting table. Children vanish in it", HALF_PI);
    for (int i = 0; i < 8; ++i) { const float z = 1692.0f + 5.6f * (float)i; lounger(g, Vec3(1922 + 4.0f * (float)(i % 2), .02f, z),
        seedAt(1922, z)); }
    g.hold(1924, 1712, 5, 25);
    // Bocce: two lanes of crushed oyster shell, old men, a scoreboard.
    for (int i = 0; i < 2; ++i) {
        const Vec3 b(1931 + 6.0f * (float)i, 0, 1860);
        mat(g.of(b, S::Pavement), b.x - 1.9f, b.z - 11, b.x + 1.9f, b.z + 11, .045f, Vec3(.56f, .52f, .44f));
        for (float s : { -1.0f, 1.0f }) { box(g.of(b, S::Wood), b + Vec3(s * 2.0f, .11f, 0), Vec3(.09f, .11f, 11.2f), kOak);
            box(g.of(b, S::Wood), b + Vec3(0, .11f, s * 11.1f), Vec3(1.9f, .11f, .09f), kOak); }
        uint32_t s = seedAt(b.x, b.z);
        for (int k = 0; k < 7; ++k) { const Vec3 p = b + Vec3(pick(s, -1.2f, 1.2f), .10f, 6 + pick(s, -1.6f, 1.6f));
            ball(g.fine(p, S::Moulded), p, k ? Vec3(.055f, .055f, .055f) : Vec3(.03f, .03f, .03f), k ? k & 1 ? kRed : kParkGreen * 3 : kWhite, 5,
            7); }
        for (int k = 0; k < 3; ++k) { const Vec3 p = b + Vec3(k ? 2.6f : -.3f, .05f, k ? -5.0f + 9.0f * (float)(k - 1) : -9.5f);
            append(g.small.at(p), anybody(k ? Pose::Stand : Pose::Reach, 700u + (uint32_t)(i * 3 + k) * 23u), nykit::pose(p, k ? -HALF_PI : 0)); }
    }
    g.hold(1934, 1860, 7, 13);
    // Old channel buoys, each as tall as a house used to be to a child.
    static const Vec3 paint[4] = { { .58f, .08f, .06f }, { .08f, .32f, .18f }, { .62f, .46f, .08f }, { .10f, .22f, .42f } };
    for (int i = 0; i < 4; ++i) {
        const Vec3 p(1927 + 8.0f * (float)(i % 3), 0, 1780.0f + 48.0f * (float)i);
        if (g.taken(p, 1.5f)) continue;
        Mesh& w = g.far_(p, S::Metal);
        const float k = 1 + .15f * (float)(i % 3);
        lathe(w, p, { { 1.0f * k, .1f }, { 1.35f * k, .5f }, { 1.35f * k, 1.3f }, { .9f * k, 1.6f }, { 0, 1.65f } }, paint[i], 14);
        for (int q = 0; q < 4; ++q) beam(w, onRing(p, .85f * k, (float)q, 4, 1.6f), onRing(p, .28f, (float)q, 4, 4.0f * k), .05f, paint[i] * .9f);
        for (float y : { 2.4f, 3.2f }) hoop(w, p + kUp * (y * k), Vec3(.60f - .14f * (y - 2.4f), 0, 0) * k, Vec3(0, 0, .60f - .14f * (y - 2.4f)) * k,
            .03f, paint[i] * .9f, 10);
        lathe(w, p + kUp * (2.2f * k), { { .30f, 0 }, { .22f, .3f }, { .10f, .5f }, { 0, .52f } }, kGilt * .7f, 10);
        lathe(w, p + kUp * (4 * k), { { .3f, 0 }, { .3f, .08f }, { .12f, .1f }, { .12f, .45f }, { 0, .5f } }, kIron * 2, 9);
        const char name[2] = { (char)('2' + i * 2), 0 };
        text(w, p + Vec3(-1.36f * k, .62f, 0), Vec3(-1, 0, 0), .5f, name, kWhite);
        g.d.solid(p + kUp * .85f, Vec3(1.1f * k, .85f, 1.1f * k), Surface::Metal);
        g.hold(p.x, p.z, 1.8f, 1.8f);
    }
    // Reeds and meadow flowers in long beds by the paving.
    for (int i = 0; i < 260; ++i) { uint32_t s = seedAt((float)i, 8, 93); const Vec3 p(1917.8f + pick(s, 0, 1.6f), .02f, pick(s, 990, 1966));
        if (g.taken(p,
        .3f) || (p.z > 1165 && p.z < 1177) || (p.z > 1222 && p.z < 1258) || std::fabs(p.z - 1330) < 13 || std::fabs(p.z - 1570) < 13 || std::fabs(p.z - 1750) < 13) continue; tuft(g.fine(p, S::Grass), p, pick(s, .5f, 1.1f), .25f, i & 1 ? kReed : kLeaf, s, 5); if (i % 4 == 0) ball(g.fine(p, S::Plaster), p + kUp * .6f, Vec3(.07f, .05f, .07f), i & 8 ? kYellow : Vec3(.46f, .24f, .52f), 3, 5); }
}
}}} // namespace pm::queenspart::qpark
