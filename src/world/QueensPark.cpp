// QueensPark.cpp - Exposition Meadows, the great park of the third borough: its paths and
// groves, and what people come for on a Sunday. The relics of the fair are in
// QueensParkGlobe.cpp, the lake and the museum in QueensParkLake.cpp.
#include "QueensParkKit.h"

namespace pm { namespace queenspart {
namespace qpark {
namespace {
// Lines limed on grass, a hand wide.
struct Lines {
    Grounds& g;
    Vec3 c;
    void line(float x0, float z0, float x1, float z1, float half = .075f) const {
        const Vec3 a = c + Vec3(x0, 0, z0), b = c + Vec3(x1, 0, z1), u = normalizeSafe(b - a, Vec3(1, 0, 0)), s = cross(kUp, u) * half, e = u * half,
            y = kUp * .031f;
        facing(g.of(a, S::Moulded), kUp, a - s - e + y, b - s + e + y, b + s + e + y, a + s - e + y, kWhite);
    }
    void arc(float x, float z, float rx, float rz, float from, float to, int n) const {
        for (int i = 0; i < n; ++i) { const float a = lerpf(from, to, (float)i / (float)n), b = lerpf(from, to, (float)(i + 1) / (float)n);
            line(x + rx * std::sin(a), z + rz * std::cos(a), x + rx * std::sin(b), z + rz * std::cos(b)); }
    }
};
}

void sportsFields(Grounds& g) {
    for (float x : { kField0X, kField1X }) {
        const Vec3 c(x, 0, kFieldZ);
        const Lines l{ g, c };
        const float X = kFieldHx, Z = kFieldHz;
        l.line(-X, -Z, X, -Z); l.line(-X, Z, X, Z); l.line(0, -Z, 0, Z);
        l.arc(0, 0, 7, 7, 0, TWO_PI, 28);
        for (float s : { -1.0f, 1.0f }) {
            l.line(s * X, -Z, s * X, Z);
            l.line(s * X, -13, s * (X - 12), -13); l.line(s * X, 13, s * (X - 12), 13); l.line(s * (X - 12), -13, s * (X - 12), 13);
            l.line(s * X, -6, s * (X - 4.4f), -6); l.line(s * X, 6, s * (X - 4.4f), 6); l.line(s * (X - 4.4f), -6, s * (X - 4.4f), 6);
            l.arc(s * (X - 9), 0, 7, 7, s > 0 ? PI * 1.36f : PI * .36f, s > 0 ? PI * 1.64f : PI * .64f, 8);
            // The goal: posts, a bar, a net that hangs back from it. The mouth is worn bare.
            const Vec3 o = c + Vec3(s * (X + .06f), 0, 0), back(s * 1.6f, 0, 0);
            Mesh& m = g.of(o, S::Metal);
            for (float z : { -3.3f, 3.3f }) {
                rod(m, o + Vec3(0, 0, z), o + Vec3(0, 2.4f, z), .06f, .06f, kWhite, 7);
                beam(m, o + Vec3(0, 2.4f, z), o + back + Vec3(0, .05f, z), .025f, kWhite);
                g.d.solid(o + Vec3(0, 1.2f, z), Vec3(.08f, 1.2f, .08f), Surface::Metal);
            }
            rod(m, o + Vec3(0, 2.4f, -3.3f), o + Vec3(0, 2.4f, 3.3f), .06f, .06f, kWhite, 7);
            Mesh& net = g.fine(o, S::Plaster);
            for (int i = 0; i <= 16; ++i) { const float z = -3.3f + .4125f * (float)i; beam(net, o + Vec3(0, 2.38f, z), o + back + Vec3(0, .05f, z),
                .006f, kWhite * .8f); }
            for (int i = 0; i < 7; ++i) { const float t = (float)i / 7; beam(net, o + back * t + Vec3(0, 2.38f - 2.33f * t, -3.3f),
                o + back * t + Vec3(0, 2.38f - 2.33f * t, 3.3f), .006f, kWhite * .8f); }
            g.disc(c + Vec3(s * (X - 1.6f), 0, 0), 0, 2.6f, .026f, Vec3(.30f, .22f, .14f), S::Pavement, NyFinish::Turf, 14);
            for (float z : { -Z, Z }) { const Vec3 f = c + Vec3(s * X, 0, z); rod(g.fine(f, S::Enamel), f, f + kUp * 1.5f, .015f, .015f, kWhite, 5);
                cloth(g.fine(f, S::Moulded), f + kUp * 1.1f, f + kUp * 1.5f, f + Vec3(.4f, 1.45f, .1f), f + Vec3(.4f, 1.12f, .1f), kRed); }
        }
        for (int i = 0; i < 4; ++i) {                                           // substitutes, and somebody's mother
            const Vec3 b = c + Vec3(-15 + 10.0f * (float)i, 0, Z + 2.0f);
            bench(g.d, g.small.at(b), b, PI, kOak, kIron);
            for (float e : { -.5f, .3f }) if ((i + (e > 0)) % 3) sitter(g, b + Vec3(e, .46f, 0), PI, seedAt(b.x + e, b.z));
            append(g.small.at(b), anybody(i & 1 ? Pose::Reach : Pose::Stand, 610u + (uint32_t)i), nykit::pose(b + Vec3(3.6f, 0, -.6f), PI + .3f));
        }
        g.hold(c.x, c.z, X + 2.5f, Z + 3);
    }
    // Cricket, for there is always cricket here: a strip of clay, a rope round the outfield, men in white.
    const Vec3 c(3425, 0, 1208);
    const Lines l{ g, c };
    mat(g.of(c, S::Pavement), c.x - 1.6f, c.z - 11.5f, c.x + 1.6f, c.z + 11.5f, .028f, Vec3(.58f, .47f, .30f));
    for (float s : { -1.0f, 1.0f }) {
        l.line(-1.35f, s * 10, 1.35f, s * 10, .03f); l.line(-1.6f, s * 8.8f, 1.6f, s * 8.8f, .03f);
        for (int i = -1; i <= 1; ++i) rod(g.fine(c, S::Wood), c + Vec3(.11f * (float)i, 0, s * 10.06f), c + Vec3(.11f * (float)i, .71f, s * 10.06f),
            .019f, .019f, kOak * 1.5f, 6);
        beam(g.fine(c, S::Wood), c + Vec3(-.12f, .72f, s * 10.06f), c + Vec3(.12f, .72f, s * 10.06f), .012f, kOak);
        const Vec3 b = c + Vec3(0, 0, s * 37.5f);
        block(g.of(b, S::SignBoard), b + kUp * 1.6f, Vec3(2.6f, 0, 0), kUp * 1.3f, Vec3(0, 0, .05f), kWhite);
        for (float x : { -2.0f, 2.0f }) beam(g.of(b, S::Wood), b + Vec3(x, 0, s * .9f), b + Vec3(x, 2.4f, 0), .05f, kOak);
        g.d.solid(b + kUp * 1.5f, Vec3(2.6f, 1.5f, .12f), Surface::Wood);
    }
    for (int i = 0; i < 72; ++i) { const float a = TWO_PI * (float)i / 72, b = TWO_PI * (float)(i + 1) / 72;
        beam(g.of(c + heading(a) * 38, S::Plaster), c + Vec3(41 * std::sin(a), .06f, 35 * std::cos(a)), c + Vec3(41 * std::sin(b), .06f,
        35 * std::cos(b)), .04f, kWhite); }
    const Vec3 cream(.68f, .66f, .58f), men[12] = { { .9f, 0, 9.1f }, { -.9f, 0, -9.0f }, { .2f, 0, 13.4f }, { 4.5f, 0, 13 }, { 9, 0, 7 },
        { -11, 0, 4 }, { -14, 0, -9 }, { 15, 0, -8 }, { 27, 0, 12 }, { -28, 0, 14 }, { -20, 0, -22 }, { 2, 0, -26 } };
    for (int i = 0; i < 12; ++i) {
        uint32_t s = 0x1C0u + (uint32_t)i * 57u;
        const Vec3 p = c + men[i], to = c - p;
        append(g.small.at(p), figure(i < 3 || i % 3 ? Pose::Hold : Pose::Stand, cream, cream * .95f, i % 4 ? Vec3(.36f, .21f, .14f) : Vec3(.55f,
            .36f, .27f), i % 2 ? kBlue * .6f : cream), nykit::pose(p, std::atan2(to.x, to.z) + pick(s, -.3f, .3f)));
        if (i < 2) block(g.fine(p, S::Wood), p + Vec3(.25f, .45f, i ? .35f : -.35f), Vec3(.055f, 0, 0), Vec3(0, .42f, 0), Vec3(0, 0, .02f),
            kOak * 1.5f);
    }
    for (int i = 0; i < 5; ++i) table(g, c + Vec3(-22 + 9.0f * (float)i, 0, 39.5f), true, 0x3A51u * (uint32_t)(i + 3));
    g.hold(c.x, c.z, 42, 36);
}

void skateBowl(Grounds& g) {
    const Vec3 c(kPipeX, 0, kPipeZ), grey(.50f, .49f, .47f);
    g.slab(c.x - 23, c.z - 12, c.x + 23, c.z + 12, .043f, grey, false);
    Mesh& m = g.far_(c, S::Pavement);
    Mesh& r = g.of(c, S::Metal);
    // The pipe: the solids are its steps, a hand's breadth under the curve one sees.
    const float w = 4.6f, run = std::sqrt(sq(kPipeR) - sq(kPipeR - kPipeTop)), deck = 1.7f;
    for (float s : { -1.0f, 1.0f }) {
        const float x0 = kPipeFlat, z = c.z - 4.5f;
        Vec3 last;
        for (int i = 0; i <= 8; ++i) {
            const float x = x0 + run * (float)i / 8;
            const Vec3 p(c.x + s * x, pipeY(x) + .046f, z);
            if (i) {
                facing(m, Vec3(-s, 1, 0), last - Vec3(0, 0, w), last + Vec3(0, 0, w), p + Vec3(0, 0, w), p - Vec3(0, 0, w),
                    grey * (i & 1 ? 1.1f : 1.05f));
                for (float e : { -1.0f, 1.0f }) facing(m, Vec3(0, 0, e), Vec3(last.x, 0, z + e * w), Vec3(p.x, 0, z + e * w), p + Vec3(0, 0, e * w),
                    last + Vec3(0, 0, e * w), i % 3 ? grey * .9f : kRed);
            }
            last = p;
        }
        const Vec3 d(c.x + s * (x0 + run + .5f * deck), .5f * kPipeTop, z);
        box(m, d, Vec3(.5f * deck, .5f * kPipeTop + .023f, w), grey);
        rod(r, last + Vec3(0, .02f, -w), last + Vec3(0, .02f, w), .035f, .035f, kStainless, 7);
        for (int i = 0; i < 9; ++i) {
            const float y = .18f * (float)(i + 1), x = x0 + std::sqrt(sq(kPipeR) - sq(kPipeR - y + .09f)), e = x0 + run + deck;
            g.d.solid(Vec3(c.x + s * .5f * (x + e), .5f * y, z), Vec3(.5f * (e - x), .5f * y, w), Surface::Concrete);
        }
        rail(g.d, r, Vec3(d.x + s * .5f * deck, kPipeTop, z - w), Vec3(d.x + s * .5f * deck, kPipeTop, z + w), kYellow, 1.6f, 2);
        for (int i = 0; i < 2; ++i) append(g.small.at(d), anybody(i ? Pose::Stand : Pose::Hold, 333u + (uint32_t)i * 5 + (s > 0) * 71u),
            nykit::pose(Vec3(d.x, kPipeTop, z - 2 + 3.2f * (float)i), s > 0 ? -HALF_PI : HALF_PI));
    }
    // A pyramid with a flat top, a kerb to grind, a handrail, words on everything.
    const Vec3 q = c + Vec3(-9, 0, 6.4f);
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = heading(HALF_PI * (float)i), b = cross(kUp, a);
        facing(m, a + kUp, q + a * 3.2f - b * 3.2f + kUp * .046f, q + a * 3.2f + b * 3.2f + kUp * .046f, q + a * 1.2f + b * 1.2f + kUp * .72f,
            q + a * 1.2f - b * 1.2f + kUp * .72f, grey * (i & 1 ? 1.12f : .95f));
    }
    mat(m, q.x - 1.2f, q.z - 1.2f, q.x + 1.2f, q.z + 1.2f, .72f, kBlue);
    for (int i = 0; i < 4; ++i) { const float e = 2.95f - .53f * (float)i, y = .18f * (float)(i + 1);
        g.d.solid(q + kUp * (.5f * y), Vec3(e, .5f * y, e), Surface::Concrete); }
    box(m, c + Vec3(6, .2f, 7), Vec3(4, .2f, .3f), grey * .8f); beam(r, c + Vec3(2, .4f, 6.7f), c + Vec3(10, .4f, 6.7f), .03f, kStainless);
    g.d.solid(c + Vec3(6, .2f, 7), Vec3(4, .2f, .32f), Surface::Concrete);
    railing(r, c + Vec3(-2, 0, 9), c + Vec3(3.5f, 0, 9), .5f, 2.7f, kRed, 1, .03f);
    static const char* const tag[6] = { "ZEPH", "KRILL 7", "NO COMPLY", "ORBIT", "MEADOW RATS", "LUZ" };
    for (int i = 0; i < 6; ++i) {
        const float s = i & 1 ? 1.0f : -1.0f;
        const Vec3 p(c.x + s * (kPipeFlat + run + deck + .012f), .45f + .3f * (float)(i % 3 == 1), c.z - 7.2f + 2.6f * (float)(i / 2));
        letters(g.fine(p, S::Plaster), p, Vec3(0, 0, s), normalize(Vec3(0, 1, .12f * s)), Vec3(s, 0, 0),
            std::min(.62f, 2.6f / ((float)std::strlen(tag[i]) * .95f)), tag[i], i % 3 == 0 ? kRed : i % 3 == 1 ? Vec3(.10f, .42f, .46f) : kYellow,
            .11f);
    }
    for (int i = 0; i < 3; ++i) { const Vec3 b = c + Vec3(-19.5f + 19 * (float)i, 0, 10.8f); bench(g.d, g.small.at(b), b, PI, kOak, kIron);
        sitter(g, b + kUp * .46f, PI, 1200u + (uint32_t)i * 91u); }
    lampPost(g.d, g.posts.at(c), c + Vec3(-22, 0, 0), 6, kIron, kCool, 380); lampPost(g.d, g.posts.at(c), c + Vec3(22, 0, 3), 6, kIron, kCool, 380);
    g.hold(c.x, c.z, 24, 13);
    g.d.labels.push_back({ "Skate park", c, 2 });
}

void playground(Grounds& g) {
    const Vec3 c(3400, 0, 1292);
    g.slab(c.x - 20, c.z - 12, c.x + 20, c.z + 12, .043f, Vec3(.17f, .23f, .22f), false);
    for (int i = 0; i < 9; ++i) { uint32_t s = seedAt((float)i, 4, 5); g.disc(c + Vec3(-17 + 4.2f * (float)i, 0, pick(s, -8, 8)), 0,
        pick(s, 1.1f, 2.3f), .054f + .002f * (float)i, i % 3 ? Vec3(.12f, .30f, .40f) : Vec3(.56f, .34f, .10f), S::Pavement, NyFinish::Turf, 18); }
    Mesh& m = g.of(c, S::Metal);
    Mesh& w = g.fine(c, S::Wood);
    {   // Swings: the frame here, the seats are the mover's.
        const Vec3 s(kSwingX, 0, kSwingZ);
        rod(m, s + Vec3(-4.2f, kSwingY, 0), s + Vec3(4.2f, kSwingY, 0), .06f, .06f, kRed, 8);
        for (float x : { -4.2f, 0.0f, 4.2f }) { for (float z : { -1.1f, 1.1f }) rod(m, s + Vec3(x, 0, z), s + Vec3(x, kSwingY, 0), .05f, .05f, kRed,
            7); g.d.solid(s + Vec3(x, .8f, 0), Vec3(.08f, .8f, 1), Surface::Metal); }
        for (float x : { -3.1f, 1.1f }) append(g.small.at(s), anybody(Pose::Reach, 77u + (uint32_t)(x > 0)), nykit::pose(s + Vec3(x, 0, -2.6f), 0));
    }
    {   // A mast with a net of ropes, a crow's nest at the top.
        const Vec3 o = c + Vec3(3.5f, 0, 2.5f);
        rod(m, o, o + kUp * 6.2f, .12f, .08f, kYellow, 9);
        lathe(m, o + kUp * 4.6f, { { .1f, 0 }, { .75f, .15f }, { .75f, .75f }, { .7f, .75f }, { .7f, .2f }, { 0, .2f } }, kBlue, 12);
        for (int i = 0; i < 8; ++i) {
            const Vec3 a = onRing(o, 4.2f, (float)i, 8), t = o + kUp * 4.8f;
            beam(m, a, t, .02f, kRed);
            for (int k = 1; k < 7; ++k) { const float u = (float)k / 7; beam(g.fine(c, S::Plaster), lerp(a, t, u),
                lerp(onRing(o, 4.2f, (float)i + 1, 8), t, u), .014f, kRed * 1.2f); beam(g.fine(c, S::Moulded), lerp(a, t, u - 1.0f / 7),
                lerp(onRing(o, 4.2f, (float)i + 1, 8), t, u), .010f, kRed); }
        }
        for (float k : { 3.0f, 2.1f }) g.d.solid(o + kUp * (k > 2.5f ? .5f : 1.2f), Vec3(k * .8f, k > 2.5f ? .5f : 1.2f, k * .8f), Surface::Metal);
    }
    {   // Two huts on legs, a bridge between, a slide from each.
        const float D = 1.6f;
        for (int k = 0; k < 2; ++k) {
            const Vec3 t = c + Vec3(k ? -4.6f : -12.2f, 0, -5.2f), roof = k ? kBlue : kRed;
            const float s = k ? 1.0f : -1.0f;
            box(w, t + kUp * (D - .05f), Vec3(1.2f, .05f, 1.2f), kOak);
            g.d.solid(t + kUp * (D - .15f), Vec3(1.2f, .15f, 1.2f), Surface::Wood);
            for (float x : { -1.13f, 1.13f }) for (float z : { -1.13f, 1.13f }) { rod(m, t + Vec3(x, 0, z), t + Vec3(x, 3.6f, z), .06f, .06f,
                kYellow, 7); g.d.solid(t + Vec3(x, 1.8f, z), Vec3(.07f, 1.8f, .07f), Surface::Metal); }
            for (int i = 0; i < 4; ++i) { const Vec3 a = t + heading(HALF_PI * (float)i + .785f) * 1.9f + kUp * 3.5f,
                b = t + heading(HALF_PI * (float)(i + 1) + .785f) * 1.9f + kUp * 3.5f; tri(m, a + b - t * 2, a, b, t + kUp * 4.7f,
                roof * (i & 1 ? 1.0f : .85f)); tri(m, -kUp, a, b, t + kUp * 4.66f, roof * .5f); }
            if (!k) stairs(g.d, w, t + Vec3(0, 0, -3.9f), Vec3(0, 0, 1), 1.3f, D, 2.7f, 9, kOak * .9f, 0, Surface::Wood);
            else rail(g.d, m, t + Vec3(-1.13f, D, -1.13f), t + Vec3(1.13f, D, -1.13f), kRed, .3f, 1);
            rail(g.d, m, t + Vec3(-1.13f, D, 1.13f), t + Vec3(1.13f, D, 1.13f), kRed, .3f, 1);
            const Vec3 a = t + Vec3(s * 1.2f, D, 0), b = t + Vec3(s * 3.9f, .42f, 0), e = t + Vec3(s * 4.8f, .36f, 0);
            for (int i = 0; i < 2; ++i) {
                const Vec3 p = i ? b : a, q = i ? e : b;
                for (float o : { 1.0f, -1.0f }) facing(m, kUp * o, p + Vec3(0, .012f * o, -.32f), p + Vec3(0, .012f * o, .32f),
                    q + Vec3(0, .012f * o, .32f), q + Vec3(0, .012f * o, -.32f), kStainless);
                for (float z : { -.34f, .34f }) block(m, (p + q) * .5f + Vec3(0, .1f, z), (q - p) * .5f, kUp * .1f, Vec3(0, 0, .02f), roof);
            }
            g.d.solid(t + Vec3(s * 3.1f, .45f, 0), Vec3(1.6f, .45f, .34f), Surface::Metal);
        }
        const Vec3 a = c + Vec3(-11, D, -5.2f), b = c + Vec3(-5.8f, D, -5.2f);
        for (int i = 0; i < 16; ++i) { const float t = ((float)i + .5f) / 16; box(w, lerp(a, b, t) - kUp * (.03f + .16f * std::sin(PI * t)),
            Vec3(.14f, .03f, .6f), kOak * (i & 1 ? 1.1f : .9f)); }
        g.d.solid((a + b) * .5f - kUp * .2f, Vec3(2.6f, .12f, .6f), Surface::Wood);
        for (float z : { -.62f, .62f }) { railing(m, a + Vec3(0, 0, z), b + Vec3(0, 0, z), .95f, .35f, kRed, 2, .014f);
            fenceSolid(g.d, a + Vec3(0, 0, z), b + Vec3(0, 0, z), .95f); }
        for (size_t i = g.d.solids.size() - 2; i < g.d.solids.size(); ++i) g.d.solids[i].center.y += D;
    }
    {   // Sand, castles, and a shoal of beasts on springs.
        const Vec3 o = c + Vec3(13.5f, 0, 4.5f);
        mat(g.of(o, S::Pavement), o.x - 4, o.z - 3.4f, o.x + 4, o.z + 3.4f, .16f, kSand);
        for (float s : { -1.0f, 1.0f }) { box(w, o + Vec3(0, .12f, s * 3.5f), Vec3(4.2f, .12f, .14f), kOak);
            box(w, o + Vec3(s * 4.1f, .12f, 0), Vec3(.14f, .12f, 3.4f), kOak); }
        uint32_t s = 5;
        for (int i = 0; i < 14; ++i) { const Vec3 p = o + Vec3(pick(s, -3.4f, 3.4f), .16f, pick(s, -2.8f, 2.8f));
            lathe(g.fine(o, S::Pavement), p, { { .2f, 0 }, { .15f, .26f }, { 0, .3f } }, kSand * .85f, 8);
            if (i % 3 == 0) lathe(m, p + Vec3(.5f, 0, .2f), { { .09f, 0 }, { .13f, .24f }, { .11f, .24f }, { 0, .05f } }, i % 2 ? kRed : kBlue, 9); }
        for (int i = 0; i < 4; ++i) {
            const Vec3 p = c + Vec3(9.5f + 2.6f * (float)i, 0, -5.5f);
            for (int k = 0; k < 12; ++k) { const float a = .9f * (float)k; beam(m, p + Vec3(std::sin(a) * .1f, .035f * (float)k, std::cos(a) * .1f),
                p + Vec3(std::sin(a + .9f) * .1f, .035f * (float)(k + 1), std::cos(a + .9f) * .1f), .014f, kStainless); }
            append(g.small.at(c), nypark::horse(i & 1 ? kBlue * 1.5f : kYellow, kWhite, kRed, true), nykit::pose(p + kUp * .22f, PI, 0, 0, .52f));
            g.d.solid(p + kUp * .45f, Vec3(.2f, .45f, .45f), Surface::Wood);
        }
    }
    for (int i = 0; i < 5; ++i) { const Vec3 b = c + Vec3(-16 + 8.0f * (float)i, 0, 11); bench(g.d, g.small.at(b), b, PI, kOak, kIron);
        if (i != 2) sitter(g, b + Vec3(.3f, .46f, 0), PI, 777u + (uint32_t)i * 19u); }
    g.hold(c.x, c.z, 21, 13);
    g.d.labels.push_back({ "Playground", c, 2 });
}

void carouselHouse(Grounds& g) {
    const Vec3 c(kRideX, 0, kRideZ);
    const float R = 8.0f, eave = 3.6f;
    Mesh& st = g.far_(c, S::Stone);
    Mesh& m = g.far_(c, S::Metal);
    lathe(st, c, { { R + .7f, 0 }, { R + .7f, .15f }, { R + .3f, .15f }, { R + .3f, .30f }, { 0, .30f } }, kLime, 32);
    for (int k = 0; k < 2; ++k) { const float r = k ? R + .3f : R + .7f, y = .15f * (float)(k + 1);
        g.d.solid(c + kUp * (.5f * y), Vec3(r * .92f, .5f * y, r * .40f)); g.d.solid(c + kUp * (.5f * y), Vec3(r * .40f, .5f * y, r * .92f));
        g.d.solid(c + kUp * (.5f * y), Vec3(r * .70f, .5f * y, r * .70f)); }
    const Vec3 cream(.66f, .60f, .46f);
    for (int i = 0; i < 16; ++i) {
        const Vec3 a = onRing(c, R, (float)i, 16), b = onRing(c, R, (float)i + 1, 16), col = i & 1 ? kRed : cream;
        if (i % 2 == 0) { lathe(m, a, { { .16f, .30f }, { .09f, .6f }, { .07f, 3.3f }, { .18f, eave } }, kGilt, 8);
            g.d.solid(a + kUp * 1.8f, Vec3(.1f, 1.8f, .1f), Surface::Metal); }
        const float k = 1.12f;
        auto out = [&](const Vec3& p, float s, float y) { return Vec3(c.x + (p.x - c.x) * s, y, c.z + (p.z - c.z) * s); };
        facing(m, kUp * 3 + (a + b - c * 2) * .1f, out(a, k, eave), out(b, k, eave), out(b, .28f, 6.2f), out(a, .28f, 6.2f), col);
        facing(m, -kUp, out(a, k, eave - .02f), out(b, k, eave - .02f), out(b, .28f, 6.15f), out(a, .28f, 6.15f), kBlue);
        tri(m, kUp + (a + b - c * 2) * .1f, out(a, .28f, 6.2f), out(b, .28f, 6.2f), c + kUp * 7.8f, col);
        for (float s : { 1.0f, -1.0f }) facing(m, (a + b - c * 2) * s, out(a, k, eave - .5f), out(b, k, eave - .5f), out(b, k, eave),
            out(a, k, eave), i & 1 ? cream : kBlue);
        ball(g.mid.at(c).glow, out(a, k + .01f, eave - .25f), Vec3(.08f, .08f, .08f), kWarm * .8f, 4, 6);
    }
    lathe(m, c + kUp * 7.7f, { { .2f, 0 }, { .07f, .25f }, { .2f, .5f }, { .03f, .8f }, { 0, 1.8f } }, kGilt, 9);
    for (int i = 0; i < 4; ++i) g.d.lamps.push_back({ onRing(c, 5, (float)i + .5f, 4, 3.3f), kWarm, 170, 12, 80, 40 });
    const Vec3 k = c + Vec3(-10.8f, 0, 3.5f);                                   // the ticket box
    box(g.fine(k, S::SignBoard), k + kUp * 1.15f, Vec3(.8f, 1.15f, .8f), kRed * .8f);
    hip(g.fine(k, S::Metal), k + kUp * 2.3f, .8f, .8f, .8f, .2f, cream);
    for (float s : { -1.0f, 1.0f }) { block(g.fine(k, S::Metal), k + Vec3(s * .81f, 1.45f, 0), Vec3(.01f, 0, 0), kUp * .35f, Vec3(0, 0, .5f), kPane);
        text(g.fine(k, S::GoldLeaf), k + Vec3(0, 1.95f, s * .82f), Vec3(0, 0, s), .19f, "TICKETS", kGilt); }
    g.d.solid(k + kUp * 1.2f, Vec3(.8f, 1.2f, .8f), Surface::Wood);
    for (int i = 0; i < 3; ++i) append(g.small.at(k), anybody(i ? Pose::Stand : Pose::Hold, 41u + (uint32_t)i * 6u),
        nykit::pose(k + Vec3(.1f * (float)i, 0, 1.7f + .8f * (float)i), PI));
    g.hold(c.x - 1, c.z, 11.2f, 9.4f);
    g.d.labels.push_back({ "Carousel", c, 2 });
}

void aviary(Grounds& g) {
    // The fair's own dome of triangles, given to the birds.
    const Vec3 c(3304, 0, 1192), bar(.44f, .46f, .47f);
    const float R = 9.5f;
    Mesh& m = g.far_(c, S::Metal);
    Mesh& n = g.of(c, S::Metal);
    const int rows = 6, cols = 20;
    auto at = [&](int j, float i) { const float t = HALF_PI * (float)j / rows, a = TWO_PI * (i + .5f * (float)(j & 1)) / cols;
        return c + Vec3(-std::cos(a) * std::cos(t) * R, R * .82f * std::sin(t) + 1.2f, std::sin(a) * std::cos(t) * R); };
    for (int j = 0; j < rows; ++j)
        for (int i = 0; i < cols; ++i) {
            const Vec3 p = at(j, (float)i), q = j + 1 == rows ? c + kUp * (R * .82f + 1.2f) : at(j + 1, (float)i);
            const Vec3 e = j + 1 == rows ? q : at(j + 1, (float)i + ((j & 1) ? 1.0f : -1.0f));
            beam(j ? n : m, p, at(j, (float)i + 1), .045f, bar);
            beam(m, p, q, .045f, bar);
            if (j + 1 < rows) beam(m, p, e, .045f, bar);
        }
    for (int i = 0; i < cols; ++i) {                                            // the wall under it, a door to the west
        const Vec3 a = at(0, (float)i), b = at(0, (float)i + 1), a0(a.x, 0, a.z), b0(b.x, 0, b.z);
        if (i == 0) { beam(m, a0, a, .08f, bar); beam(m, b0, b, .08f, bar); continue; }
        block(g.far_(c, S::BoardConcrete), (a0 + b0) * .5f + kUp * .6f, (b0 - a0) * .5f, kUp * .6f, normalize(cross(b0 - a0, kUp)) * .12f, kConcrete);
        g.d.solid((a0 + b0) * .5f + kUp * 1.6f, Vec3(.5f * std::fabs(b0.x - a0.x) + .1f, 1.6f, .5f * std::fabs(b0.z - a0.z) + .1f));
    }
    g.disc(c, 0, R - .1f, .024f, Vec3(.40f, .33f, .23f), S::Pavement, NyFinish::Turf, 28);
    const Vec3 r = c + Vec3(3.4f, 0, 0);
    crag(g.far_(c, S::Stone), r, Vec3(2.6f, 2.2f, 3.2f), 71u, Vec3(.33f, .31f, .28f), 11);
    g.d.solid(r + kUp * .9f, Vec3(1.9f, .9f, 2.4f));
    Mesh& w = g.fine(c, S::Wood);
    Mesh& b = g.fine(c, S::Plaster);
    static const Vec3 hue[5] = { { .60f, .08f, .05f }, { .08f, .26f, .56f }, { .12f, .44f, .14f }, { .64f, .48f, .08f }, { .66f, .36f, .40f } };
    for (int i = 0; i < 4; ++i) {
        const Vec3 t = c + heading(1.1f + 1.5f * (float)i) * 5.2f;
        rod(w, t, t + Vec3(.3f, 4.6f, .2f), .13f, .06f, kOak * .7f, 7);
        for (int k = 0; k < 5; ++k) {
            const Vec3 o = lerp(t, t + Vec3(.3f, 4.6f, .2f), .4f + .13f * (float)k), e = o + heading(1.9f * (float)k + (float)i) * 1.4f + kUp * .3f,
                col = hue[(i + k * 2) % 5];
            rod(w, o, e, .035f, .02f, kOak * .7f, 5);
            ball(g.fine(c, S::Grass), e + kUp * .5f, Vec3(.5f, .3f, .5f), kLeaf, 4, 7);
            if (k % 2) continue;
            ball(b, e + kUp * .15f, Vec3(.07f, .14f, .08f), col, 5, 7); ball(b, e + kUp * .32f, Vec3(.055f, .055f, .065f), col, 4, 6);
            block(b, e - kUp * .12f, Vec3(.025f, 0, 0), kUp * .18f, Vec3(0, 0, .012f), hue[(i + k + 1) % 5]);
        }
    }
    for (int i = 0; i < 4; ++i) {                                               // the pink ones, on one leg
        const Vec3 p = c + Vec3(-1.5f - .9f * (float)(i % 2), 0, 3.2f + 1.1f * (float)(i / 2));
        beam(b, p, p + kUp * .7f, .012f, hue[4]);
        ball(b, p + kUp * .82f, Vec3(.13f, .12f, .22f), hue[4], 5, 8);
        rod(b, p + Vec3(0, .86f, .18f), p + Vec3(0, 1.25f, .30f), .03f, .025f, hue[4], 5); rod(b, p + Vec3(0, 1.25f, .30f), p + Vec3(0, 1.12f, .44f),
            .035f, .012f, hue[4] * .7f, 5);
    }
    place(g.d, NyUse::Look, c + Vec3(-3, 0, 0), "Parrots and flamingos of the fair", HALF_PI);
    poster(g, c + Vec3(-11.5f, 0, 3.2f), Vec3(-1, 0, 0), "THE BIRD DOME", "PLEASE CLOSE YOUR SANDWICH");
    g.hold(c.x, c.z, 10.5f, 10.5f);
}

void rocket(Grounds& g) {
    const Vec3 c(3352, 0, 1264), white(.56f, .54f, .49f);
    Mesh& st = g.far_(c, S::Stone);
    Mesh& m = g.far_(c, S::Metal);
    for (int k = 0; k < 3; ++k) { const float h = 4.2f - .45f * (float)k, y = .17f * (float)(k + 1);
        box(st, c + kUp * (.5f * y), Vec3(h, .5f * y, h), kConcrete * (k & 1 ? 1.1f : 1.0f)); g.d.solid(c + kUp * (.5f * y), Vec3(h, .5f * y, h)); }
    box(st, c + kUp * 1.0f, Vec3(2.2f, .5f, 2.2f), kConcrete); g.d.solid(c + kUp * 1.0f, Vec3(2.2f, .5f, 2.2f));
    const Vec3 o = c + kUp * 1.5f;
    // First stage in bands of paint and rust, second narrower, a capsule and its needle.
    lathe(m, o, { { 1.0f, 0 }, { .55f, .9f } }, kIron * 2, 14);
    uint32_t s = 77;
    for (int k = 0; k < 9; ++k) lathe(m, o, { { 1.55f, .9f + 1.45f * (float)k }, { 1.55f, .9f + 1.45f * (float)(k + 1) } },
        k % 4 == 2 ? kIron * 1.5f : lerp(white, kRust, pick(s, .05f, .55f)), 18);
    lathe(m, o, { { 1.55f, 13.95f }, { 1.05f, 15.2f } }, kRust * 1.2f, 18);
    for (int k = 0; k < 3; ++k) lathe(m, o, { { 1.05f, 15.2f + 1.7f * (float)k }, { 1.05f, 16.9f + 1.7f * (float)k } },
        k == 1 ? kIron * 1.5f : lerp(white, kRust, .15f), 16);
    lathe(m, o, { { 1.05f, 20.3f }, { 1.2f, 20.5f }, { .42f, 22.3f }, { .12f, 22.6f }, { .06f, 26.0f }, { 0, 26.0f } }, white * .9f, 14);
    for (int i = 0; i < 4; ++i) {
        const Vec3 u = heading(HALF_PI * (float)i + .785f), w = cross(kUp, u) * .05f, a = o + u * 1.5f, b = o + u * 3.0f;
        for (float e : { -1.0f, 1.0f }) facing(m, w * e, a + w * e + kUp * .4f, b + w * e - kUp * .1f, b + w * e + kUp * 1.2f,
            a + w * e + kUp * 4.4f, i & 1 ? kRed * .8f : white * .8f);
        facing(m, u, b - w - kUp * .1f, b + w - kUp * .1f, b + w + kUp * 1.2f, b - w + kUp * 1.2f, kRust);
        facing(m, u + kUp, b - w + kUp * 1.2f, b + w + kUp * 1.2f, a + w + kUp * 4.4f, a - w + kUp * 4.4f, kRust);
        for (int k = 0; k < 6; ++k) { const Vec3 q = o + heading(1.047f * (float)k + .2f * (float)i) * 1.56f + kUp * (2.5f + 3.0f * (float)i);
            block(g.of(c, S::Metal), q, cross(kUp, normalize(q - o - kUp * (q.y - o.y))) * pick(s, .1f, .4f), kUp * pick(s, .1f, .5f),
            normalize(Vec3(q.x - o.x, 0, q.z - o.z)) * .015f, kRust * pick(s, .7f, 1.1f)); }
    }
    text(m, o + Vec3(0, 7.5f, -1.60f), Vec3(0, 0, -1), .62f, "FAIR", kRed, .03f);
    // The tower that served it, open steel.
    const Vec3 t = c + Vec3(3.1f, 1.5f, 0);
    for (int i = 0; i < 4; ++i) beam(m, onRing(t, .8f, (float)i + .5f, 4), onRing(t, .8f, (float)i + .5f, 4, 18), .06f, kRust);
    for (int k = 0; k < 9; ++k) for (int i = 0; i < 4; ++i) { const float y = 2.0f * (float)k; beam(m, onRing(t, .8f, (float)i + .5f, 4, y),
        onRing(t, .8f, (float)i + 1.5f, 4, y + 2), .03f, kRust); beam(m, onRing(t, .8f, (float)i + .5f, 4, y + 2), onRing(t, .8f, (float)i + 1.5f, 4,
        y + 2), .03f, kRust); }
    for (float y : { 6.0f, 12.0f, 17.6f }) block(m, t + Vec3(-.9f, y, 0), Vec3(.75f, 0, 0), kUp * .05f, Vec3(0, 0, .4f), kRust * .8f);
    place(g.d, NyUse::Look, c + Vec3(0, 0, -5), "Traveller II, which never flew", 0);
    g.hold(c.x, c.z, 5.5f, 5.5f);
}

namespace {
void barbecue(Grounds& g, const Vec3& c, uint32_t seed) {
    table(g, c, seed & 1, seed);
    const Vec3 p = c + ((seed & 1) ? Vec3(2.2f, 0, .4f) : Vec3(.4f, 0, 2.2f));
    Mesh& m = g.fine(p, S::Metal);
    rod(m, p, p + kUp * .85f, .05f, .05f, kIron, 6);
    box(m, p + kUp * .92f, Vec3(.32f, .08f, .22f), kIron * 1.4f);
    for (int i = 0; i < 6; ++i) beam(m, p + Vec3(-.28f + .11f * (float)i, 1.02f, -.2f), p + Vec3(-.28f + .11f * (float)i, 1.02f, .2f), .008f,
        kStainless);
    for (int i = 0; i < 4; ++i) lathe(g.fine(p, S::Plaster), p + Vec3(-.2f + .13f * (float)i, 1.03f, .06f * (float)(i % 3 - 1)),
        { { .045f, 0 }, { .045f, .02f }, { 0, .025f } }, Vec3(.26f, .10f, .06f), 7);
    g.d.solid(p + kUp * .5f, Vec3(.3f, .5f, .2f), Surface::Metal);
    append(g.small.at(p), anybody(Pose::Hold, seed * 3 + 1), nykit::pose(p + Vec3(0, 0, -.6f), 0));
}
}
void blanket(Grounds& g, const Vec3& c, uint32_t s) {
    static const Vec3 dye[4] = { { .58f, .12f, .10f }, { .12f, .26f, .46f }, { .60f, .50f, .22f }, { .30f, .46f, .34f } };
    const float yaw = pick(s, 0, PI);
    const Vec3 f = heading(yaw), r = cross(kUp, f), col = dye[dice(s, 4)];
    Mesh& m = g.fine(c, S::Plaster);
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) {
        const Vec3 o = c + r * (-.9f + .45f * (float)i) + f * (-.9f + .45f * (float)k) + kUp * .034f;
        facing(m, kUp, o, o + r * .45f, o + r * .45f + f * .45f, o + f * .45f, (i + k) & 1 ? col : kWhite * .9f); }
    lathe(g.fine(c, S::Wood), c + r * .55f + f * .5f + kUp * .034f, { { .17f, 0 }, { .22f, .2f }, { 0, .2f } }, kOak * 1.2f, 9);
    append(g.small.at(c), anybody(Pose::Lie, s), nykit::pose(c - r * .45f + kUp * .02f, yaw));
    if (s & 2) append(g.small.at(c), anybody(Pose::Lie, s * 5), nykit::pose(c + r * .15f + kUp * .02f, yaw + .1f));
    else append(g.small.at(c), anybody(Pose::Stand, s * 7), nykit::pose(c + r * 1.6f, yaw - 1.9f));
}
namespace {
// Hoops of iron along the edge of the grass, open where a path comes in.
void edging(Grounds& g) {
    struct Edge { bool alongX; float at, from, to; std::vector<float> gate; std::vector<float> half; };
    const Edge all[4] = { { true, kFair.z1 - .35f, kFair.x0 + .4f, kFair.x1 - .4f, { kGlobeX, 3275 }, { 13.5f, 2.6f } }, { true, kFair.z0 + .35f,
        kFair.x0 + .4f, kFair.x1 - .4f, { 3126, 3254 }, { 2.6f, 2.6f } },
                          { false, kFair.x0 + .35f, kFair.z0 + .8f, kFair.z1 - .8f, { 1140, 1250 }, { 2.6f, 2.6f } }, { false, kFair.x1 - .35f,
                              kFair.z0 + .8f, kFair.z1 - .8f, { 1150, 1262 }, { 2.6f, 2.6f } } };
    for (const Edge& e : all) {
        auto at = [&](float s, float y) { return e.alongX ? Vec3(s, y, e.at) : Vec3(e.at, y, s); };
        float s = e.from;
        for (int k = 0; k <= 2; ++k) {
            const float end = k < 2 ? e.gate[(size_t)k] - e.half[(size_t)k] : e.to;
            fenceSolid(g.d, at(s, 0), at(end, 0), .5f);
            const int n = (int)((end - s) / 1.1f);
            for (int i = 0; i < n; ++i) {
                const float a = lerpf(s, end, (float)i / (float)n), b = lerpf(s, end, (float)(i + 1) / (float)n);
                Mesh& m = g.fine(at(a, 0), S::Metal);
                beam(m, at(a, 0), at(a, .5f), .022f, kParkGreen); beam(m, at(a, .5f), at(b, .5f), .022f, kParkGreen);
            }
            if (k < 2) {
                for (float q : { -1.0f, 1.0f }) { const Vec3 p = at(e.gate[(size_t)k] + q * (e.half[(size_t)k] + .3f), 0);
                    if (e.half[(size_t)k] > 5) continue; box(g.of(p, S::Granite), p + kUp * .75f, Vec3(.3f, .75f, .3f), kGranite);
                    ball(g.of(p, S::Granite), p + kUp * 1.72f, Vec3(.26f, .26f, .26f), kGranite, 6, 9); g.d.solid(p + kUp * .9f, Vec3(.3f, .9f, .3f)); }
                s = e.gate[(size_t)k] + e.half[(size_t)k];
            }
        }
    }
}
}
} // namespace qpark

void fairground(const Here& h, NyDetail& out) {
    using namespace qpark;
    Grounds g(out);
    g.hold(kGlobeX, kGlobeZ, 36.5f, 36.5f);
    g.hold(kGlobeX, .5f * (kAxisZ0 + kAxisZ1), kAxisHalf, .5f * (kAxisZ1 - kAxisZ0) + 5);
    lake(g);
    sportsFields(g);
    skateBowl(g);
    playground(g);
    carouselHouse(g);
    aviary(g);
    rocket(g);
    museum(g, h);
    pavilion(g);
    auto V = [](float x, float z) { return Vec3(x, 0, z); };
    // Round the lake, a stride back from the bank, and behind the boathouse.
    std::vector<Vec3> ring;
    for (int i = 0; i < 44; ++i) { const float a = TWO_PI * (float)i / 44; ring.push_back(V(kLakeX, kLakeZ) + heading(a) * pathR(a)); }
    g.walk(ring, 1.35f, kPath, true);
    g.walk({ V(kGlobeX - 35.5f, 1140), V(3030, 1143), V(3012, 1140) }, 1.8f);
    g.walk({ V(kGlobeX, 1104.5f), V(3095, 1092), V(3118, 1080), V(3126, 1050), V(3126, 1009) }, 1.8f);
    g.walk({ V(kGlobeX + 35.5f, 1140), V(3140, 1150), V(3165, 1166), V(3205, 1178), V(3236, 1176), V(3250, 1181), V(3275, 1182) }, 1.8f);
    g.walk({ V(3098, 1240), V(3125, 1232), V(3148, 1198), V(3190, 1193.5f), V(3240, 1193), V(3276, 1200) }, 1.5f);
    g.walk({ V(3275, 1318), V(3277, 1290), V(3279, 1240), V(3276, 1200), V(3276, 1165), V(3278, 1140), V(3293, 1112) }, 1.8f);
    g.walk({ V(3279, 1240), V(3300, 1243.5f), V(3320, 1243.5f), V(3350, 1245), V(3368, 1256), V(3378, 1272), V(3400, 1274.5f), V(3430, 1270),
        V(3460, 1266), V(3498, 1262) }, 1.5f);
    g.walk({ V(3368, 1256), V(3374, 1215), V(3368, 1175), V(3354, 1150), V(3345, 1132) }, 1.5f);
    g.walk({ V(3498, 1150), V(3480, 1153), V(3440, 1152), V(3400, 1147), V(3356, 1152) }, 1.5f);
    g.walk({ V(3293, 1080), V(3265, 1080), V(3254, 1045), V(3254, 1009) }, 1.5f);
    g.walk({ V(3260, 1070), V(3230, 1088), V(3180, 1084), V(3140, 1088), V(3110, 1086) }, 1.35f);
    g.walk({ V(3276, 1195), V(3284, 1192), V(3292.5f, 1192) }, 1.2f);
    g.walk({ V(3098, 1212), V(3060, 1212), V(3030, 1246), V(3012, 1250) }, 1.35f);
    g.walk({ V(3476, 1290), V(3478, 1262) }, 1.2f);
    globe(g);
    avenueOfPools(g);
    edging(g);
    // People's Sunday: smoke and cards under the trees by the lake, blankets on the meadow.
    for (int i = 0; i < 8; ++i) { const Vec3 p(3236.0f + 9.5f * (float)(i % 4), 0, i < 4 ? 1022.0f : 1112.0f);
        if (!g.taken(p, 2) && g.toWalk(p) > 3) { barbecue(g, p, seedAt(p.x, p.z)); g.hold(p.x, p.z, 2.6f, 2.6f); } }
    for (int i = 0; i < 9; ++i) { uint32_t s = seedAt((float)i, 9, 31); const Vec3 p(pick(s, 3150, 3236), 0, pick(s, 1095, 1160));
        if (g.taken(p, 2) || g.toWalk(p) < 2.5f) continue; blanket(g, p, s); g.hold(p.x, p.z, 1.6f, 1.6f); }
    for (int i = 0; i < 4; ++i) append(g.small.at(V(kKiteX, kKiteZ)), anybody(Pose::Reach, 505u + (uint32_t)i * 3),
        nykit::pose(V(kKiteX - 24 + 15.0f * (float)i, kKiteZ + (i & 1 ? 8.0f : -9.0f)), .9f));
    append(g.small.at(V(kKiteX, kKiteZ)), anybody(Pose::Hold, 640), nykit::pose(V(kKiteX + 3, kKiteZ), 1.2f));     // he flies the aeroplane
    for (int i = 0; i < 70; ++i) {                                              // clover and buttercups in drifts, where nobody mows
        uint32_t s = seedAt((float)i, 3, 53);
        const Vec3 p(pick(s, 3016, 3494), 0, pick(s, 1012, 1314));
        if (g.taken(p, 2) || g.toWalk(p) < 2 || toShore(p) < 4) continue;
        static const Vec3 bloom[3] = { { .68f, .66f, .60f }, { .66f, .52f, .08f }, { .46f, .24f, .52f } };
        for (int k = 0; k < 12; ++k) {
            const Vec3 o = p + heading(pick(s, 0, 6.28f)) * (3.4f * std::sqrt(rnd(s)));
            tuft(g.fine(p, S::Grass), o, .22f, .16f, kLeaf, s, 3);
            ball(g.fine(p, S::Plaster), o + kUp * .2f, Vec3(.05f, .035f, .05f), bloom[i % 3], 2, 4);
        }
    }
    cart(g, V(3102.5f, 1186), -HALF_PI, "HOT DOGS", kRed * .9f);
    cart(g, V(3067.5f, 1290), HALF_PI, "PRETZELS", kYellow * .8f);
    cart(g, V(3271.5f, 1224), HALF_PI, "ARROZ Y POLLO", kBlue);
    cart(g, V(3363, 1238), HALF_PI, "ICES", Vec3(.12f, .40f, .46f));
    cart(g, V(3282.5f, 1128), -HALF_PI, "MANGO AND LIME", kParkGreen * 3);
    cart(g, V(3121.5f, 1090.5f), PI, "TAMALES", Vec3(.60f, .30f, .08f));
    poster(g, V(3281.5f, 1312), Vec3(0, 0, 1), "EXPOSITION MEADOWS", "OPEN FROM DAWN TO ONE");
    poster(g, V(3493, 1266), Vec3(1, 0, 0), "EXPOSITION MEADOWS", "OPEN FROM DAWN TO ONE");
    g.furnish(17, kIron);
    // Trees last, where there is room: rows along the streets, groves behind.
    for (float x = kFair.x0 + 8; x < kFair.x1 - 4; x += 9.5f) { g.tree(V(x, kFair.z0 + 5), 11.5f, 3.3f);
        if (std::fabs(x - kGlobeX) > 26) g.tree(V(x, kFair.z1 - 5), 11.5f, 3.3f); }
    struct Wood { NyRect r; float every, thick; int most; };
    const Wood woods[] = { { { 3015, 1178, 3066, 1310 }, 7.5f, .72f, 58 }, { { 3104, 1178, 3160, 1312 }, 7.5f, .70f, 52 },
        { { 3015, 1076, 3048, 1104 }, 7, .8f, 14 }, { { 3122, 1092, 3148, 1140 }, 7.5f, .7f, 12 },
                           { { 3230, 1014, 3278, 1140 }, 7.5f, .66f, 34 }, { { 3165, 1274, 3270, 1312 }, 8, .72f, 38 }, { { 3283, 1206, 3372, 1312 },
                               8, .72f, 42 }, { { 3290, 1134, 3470, 1170 }, 8, .66f, 44 }, { { 3474, 1012, 3496, 1312 }, 8, .75f, 40 } };
    uint32_t salt = 1;
    for (const Wood& w : woods) g.grove(w.r, w.every, w.thick, w.most, salt++);
}
}} // namespace pm::queenspart
