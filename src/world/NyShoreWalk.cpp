// NyShoreWalk.cpp - the boardwalk carried on from where the old one ends, and the lawn
// with the band shell and the playground at the two ends of the park.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
// A pavilion on the boardwalk: open sides, a hipped roof with a lantern, seats all round
// a glass screen that keeps the wind off whichever side one chooses.
void pavilion(Sheets& s, float x, int k) {
    Hand h(s, s.mid, Frame(Vec3(x, kWalkY, kWalkZ0 + 6.6f), 0));
    const Vec3 paint = paintOf(k * 2 + 2), pale = hue::cream;
    for (float a : { -5.6f, -1.9f, 1.9f, 5.6f })
        for (float b : { -2.6f, 2.6f }) {
            h.turned(S::Metal, a, 0, b, { { .16f, 0 }, { .16f, .25f }, { .09f, .4f }, { .08f, 2.7f }, { .16f, 2.95f }, { .16f, 3.1f } }, pale, 8);
            h.solid(a, 1.5f, b, .1f, 1.5f, .1f, Surface::Metal);
            for (float d : { -1.0f, 1.0f })
                if (std::fabs(a + d) < 5.7f)
                    for (int i = 0; i < 4; ++i) {    // brackets, a quarter ring of iron
                        const float u = HALF_PI * (float)i / 4, v = HALF_PI * (float)(i + 1) / 4;
                        h.bar(S::Metal, Vec3(a + d * (.9f - .9f * std::cos(u)), 2.2f + .9f * std::sin(u), b),
                            Vec3(a + d * (.9f - .9f * std::cos(v)), 2.2f + .9f * std::sin(v), b), .025f, paint);
                    }
        }
    for (float b : { -2.6f, 2.6f }) h.box(S::Wood, 0, 3.22f, b, 6.0f, .13f, .1f, pale);
    for (float a : { -5.9f, 5.9f }) h.box(S::Wood, a, 3.22f, 0, .1f, .13f, 2.5f, pale);
    h.hip(S::Metal, 0, 3.35f, 0, 6.0f, 2.9f, 1.5f, .8f, paint);
    h.box(S::Wood, 0, 5.05f, 0, 2.2f, .35f, .5f, pale);
    for (int i = -3; i <= 3; ++i)
        for (float d : { -1.0f, 1.0f })
            block(h.glow(), h.f.p(.58f * (float)i, 5.05f, d * .51f), Vec3(.22f, 0, 0), kUp * .24f, Vec3(0, 0, .012f), Vec3(.62f, .48f, .26f));
    h.hip(S::Metal, 0, 5.4f, 0, 2.3f, .6f, .6f, .3f, paint);
    h.flag(0, 5.9f, 0, 2.2f, paint, 1);
    // The screen, and the seats on its two sides and at its ends.
    h.box(S::Wood, 0, .5f, 0, 4.3f, .5f, .05f, paint);
    for (int i = 0; i <= 6; ++i) h.bar(S::Wood, Vec3(-4.3f + 8.6f * (float)i / 6, 1, 0), Vec3(-4.3f + 8.6f * (float)i / 6, 2.3f, 0), .04f, pale);
    h.box(S::Wood, 0, 2.34f, 0, 4.4f, .05f, .06f, pale);
    h.solid(0, 1.1f, 0, 4.3f, 1.1f, .06f);
    NyPart& q = s.fine.at(h.f.o);
    for (float d : { -1.0f, 1.0f })
        for (float a : { -3.0f, 0.0f, 3.0f }) bench(s.out, q, h.f.p(a, 0, d * .55f), d > 0 ? 0.0f : PI, hue::plank * 1.3f, paint * .7f);
    h.string(Vec3(-6.7f, 3.15f, 3.62f), Vec3(6.7f, 3.15f, 3.62f), .42f, k);
    h.string(Vec3(6.7f, 3.15f, -3.62f), Vec3(-6.7f, 3.15f, -3.62f), .42f, k);
    for (float a : { -3.4f, 3.4f }) h.globe(a, 2.85f, 1.3f, .13f, hue::warm, 150, 11);
}
void glasses(Hand& h, float x, float z) {    // a coin telescope, on a step
    h.box(S::Brushed, x, .08f, z, .3f, .08f, .3f, hue::steel);
    h.turned(S::Metal, x, .16f, z, { { .13f, 0 }, { .07f, .1f }, { .06f, 1.0f }, { .1f, 1.08f } }, hue::teal, 8);
    h.orb(S::Brushed, x, 1.42f, z, .2f, .19f, .24f, hue::steel, 6, 10);
    for (float d : { -.09f, .09f }) {
        h.pole(S::Ironwork, Vec3(x + d, 1.46f, z - .2f), Vec3(x + d, 1.42f, z - .42f), .06f, hue::iron, 8);
        h.pole(S::Ironwork, Vec3(x + d, 1.46f, z + .2f), Vec3(x + d, 1.47f, z + .29f), .04f, hue::iron, 6);
    }
    h.box(S::GoldLeaf, x, 1.2f, z + .12f, .05f, .07f, .05f, hue::gold);
    h.solid(x, .8f, z, .2f, .8f, .2f, Surface::Metal);
    h.place(NyUse::Look, x, 0, z + .75f, 1.0f, PI, "Sail, gulls, and the far shore: 25 cents");
}
void shower(Hand& h, float x, float z) {
    h.floor(S::Stone, x - 1.1f, z - 1.1f, x + 1.1f, z + 1.1f, .03f, hue::tile);
    h.wall(S::Stone, x, 1.05f, z, .2f, 1.05f, .2f, hue::teal, Surface::Stone);
    for (float d : { -1.0f, 1.0f }) {
        h.bar(S::Brushed, Vec3(x + d * .2f, 1.95f, z), Vec3(x + d * .6f, 2.1f, z), .02f, hue::steel);
        h.turned(S::Brushed, x + d * .6f, 1.98f, z, { { .09f, 0 }, { .09f, .02f }, { .02f, .11f }, { 0, .11f } }, hue::steel, 8);
    }
    h.box(S::GoldLeaf, x, .55f, z + .22f, .05f, .05f, .03f, hue::gold);
}
}

void boardwalk(Sheets& s) {
    uint32_t rng = 0xB0A3u;
    NyDetail& out = s.out;
    const float x0 = kX0, x1 = kX1, z0 = kWalkZ0, z1 = kWalkZ1, y = kWalkY;
    for (float x = x0; x < x1; x += 46) {
        const float to = std::min(x + 46, x1);
        out.solid(Vec3(.5f * (x + to), .5f * y, .5f * (z0 + z1)), Vec3(.5f * (to - x), .5f * y, .5f * (z1 - z0)), Surface::Wood);
    }
    // Boards laid slanting both ways off a middle strip, as they are further west; every twentieth is new wood.
    for (float x = x0; x < x1 - .1f; x += .62f) {
        SimpleMeshData& w = s.wide.at(Vec3(x, 0, z0)).of(S::Planks);
        auto plank = [&](float za, float zb, float slant) {
            auto c = [&](float v) { return clampf(v, x0, x1); };
            if (std::min(c(x + .6f + slant) - c(x + slant), c(x + .6f) - c(x)) < .05f) return;
            const Vec3 tint = hue::plank * (dice(rng, 20) ? pick(rng, .84f, 1.12f) : 1.45f);
            boards(w, kUp, Vec3(c(x + slant), y + .012f, za), Vec3(c(x + .6f + slant), y + .012f, za), Vec3(c(x + .6f), y + .012f, zb),
                Vec3(c(x), y + .012f, zb), tint);
        };
        plank(z0 + .1f, z0 + 9, 5);
        plank(z0 + 9.05f, z0 + 14, 0);
        plank(z0 + 14.05f, z1 - .1f, -5);
    }
    for (float x = x0; x < x1; x += 6) {
        SimpleMeshData& w = s.wide.at(Vec3(x, 0, z0)).of(S::Wood);
        const float to = std::min(x + 6, x1);
        for (float d : { -1.0f, 1.0f }) {
            const float z = d < 0 ? z0 : z1;
            facing(w, Vec3(0, 0, d), Vec3(x, y - .32f, z), Vec3(to, y - .32f, z), Vec3(to, y + .012f, z), Vec3(x, y + .012f, z), hue::timber * 1.3f);
            facing(w, Vec3(0, 0, d), Vec3(x, 0, z - d * .5f), Vec3(to, 0, z - d * .5f), Vec3(to, y - .3f, z - d * .5f), Vec3(x, y - .3f, z - d * .5f),
                hue::timber * .35f);
            box(w, Vec3(x + .2f, .45f, z - d * .2f), Vec3(.14f, .45f, .14f), hue::timber);
        }
    }
    facing(s.wide.at(Vec3(x1 - 1, 0, z0)).of(S::Wood), Vec3(1, 0, 0), Vec3(x1, 0, z0), Vec3(x1, 0, z1), Vec3(x1, y + .012f, z1),
        Vec3(x1, y + .012f, z0), hue::timber);

    // Ways down, and the railing between them.
    struct Gap {
        float x, half;
        bool stair;
    };
    const std::vector<Gap> park{ { 2786, 2.5f, true }, { 2849, 2.2f, true }, { kGateX, 6, true }, { 2972, 3.4f, false }, { 3094, 1.8f, true },
        { 3113, 9, false } };
    const std::vector<Gap> sand{ { 2776, 1.8f, true }, { 2836, 1.8f, true }, { 2896, 1.8f, true }, { kGateX, 5, true }, { 3000, 1.8f, true },
        { 3060, 1.8f, true }, { 3118, 1.8f, true } };
    auto side = [&](const std::vector<Gap>& gaps, float z, float dir) {    // dir: the way the stairs lead up
        float a = x0 + .2f;
        auto run = [&](float to) {
            for (float x = a; x < to - .2f; x += 9) {
                const float e = std::min(x + 9, to);
                rail(out, s.fine.at(Vec3(x, 0, z)).of(S::Metal), Vec3(x, y, z + dir * .1f), Vec3(e, y, z + dir * .1f), hue::teal, 2.25f, 3);
            }
        };
        for (const Gap& g : gaps) {
            run(g.x - g.half);
            a = g.x + g.half;
            if (!g.stair) continue;
            NyPart& q = s.fine.at(Vec3(g.x, 0, z));
            stairs(out, s.wide.at(Vec3(g.x, 0, z)).of(S::Planks), Vec3(g.x, 0, z - dir * 2.1f), Vec3(0, 0, dir), 2 * g.half, y, 2.1f, 7, hue::plank, 0,
                Surface::Wood);
            for (float k : { -1.0f, 1.0f }) {
                const Vec3 lo(g.x + k * g.half, 0, z - dir * 2.1f), hi(g.x + k * g.half, y, z);
                beam(q.of(S::Metal), lo + kUp * .95f, hi + kUp * .95f, .03f, hue::teal);
                beam(q.of(S::Metal), lo, lo + kUp * .95f, .03f, hue::teal);
                beam(q.of(S::Metal), hi, hi + kUp * .95f, .03f, hue::teal);
            }
        }
        run(x1);
    };
    side(park, z1, -1);
    side(sand, z0, 1);
    rail(out, s.fine.at(Vec3(x1 - 1, 0, z0)).of(S::Metal), Vec3(x1 - .1f, y, z0 + .1f), Vec3(x1 - .1f, y, z1 - .1f), hue::teal, 2.25f, 3);

    // Benches in pairs, one at the sea and one at the park; lamps like bent masts; bins, telescopes, flags.
    int n = 0;
    for (float x = x0 + 8; x < x1 - 4; x += 12.5f, ++n) {
        const float shelter = std::min(std::fabs(x - 2812), std::min(std::fabs(x - 2920), std::fabs(x - 3034)));
        NyPart& q = s.fine.at(Vec3(x, 0, z0));
        if (shelter > 9) bench(out, q, Vec3(x, y, z0 + 2.2f), PI, hue::plank * 1.3f, hue::teal * .6f);
        if (std::fabs(x - kGateX) > 9 && std::fabs(x - 2972) > 7 && x < 3098)
            bench(out, q, Vec3(x, y, z1 - 1.5f), 0, hue::plank * 1.3f, hue::teal * .6f);
        Hand h(s, s.mid, Frame(Vec3(x + 6.2f, y, z0 + 15.6f), 0));
        if (n % 2 == 0) {
            h.turned(S::Metal, 0, 0, 0, { { .22f, 0 }, { .22f, .2f }, { .1f, .45f }, { .07f, 5.0f } }, hue::teal * .7f, 8);
            h.solid(0, 2.5f, 0, .13f, 2.5f, .13f, Surface::Metal);
            for (float d : { -1.0f, 1.0f }) {
                for (int i = 0; i < 5; ++i) {
                    const float a = HALF_PI * (float)i / 5, b = HALF_PI * (float)(i + 1) / 5;
                    h.bar(S::Metal, Vec3(0, 4.7f + 1.1f * std::sin(a), d * 1.3f * (1 - std::cos(a))),
                        Vec3(0, 4.7f + 1.1f * std::sin(b), d * 1.3f * (1 - std::cos(b))), .04f, hue::teal * .7f);
                }
                h.turned(S::Metal, 0, 5.55f, d * 1.45f, { { .3f, 0 }, { .24f, .16f }, { .05f, .24f }, { 0, .24f } }, hue::teal * .7f, 10);
                h.globe(0, 5.5f, d * 1.45f, .19f, hue::warm, 0, 0);
            }
            h.lamp(0, 5.2f, 0, hue::warm, 420, 22);
            h.flag(0, 5.8f, 0, 1.5f, paintOf(n), 1);
        } else {
            Hand b(s, s.fine, Frame(Vec3(x + 3.2f, y, z0 + 2.2f), 0));
            if (shelter > 9) b.bin(0, 0, hue::teal * .8f);
        }
        if (n % 4 == 2 && shelter > 9) {
            Hand b(s, s.fine, Frame(Vec3(x - 3, y, z0 + 1.0f), 0));
            glasses(b, 0, 0);
        }
    }
    int k = 0;
    for (float x : { 2812.0f, 2920.0f, 3034.0f }) pavilion(s, x, k++);
    for (const Gap& g : sand) {
        Hand h(s, s.fine, Frame(Vec3(g.x + g.half + 1.6f, 0, z0 - 1.6f), 0));
        if (g.half < 4) shower(h, 0, 0);
    }
    // The names of those who gave a plank: brass in the middle strip, seen only when one looks down.
    for (float x = x0 + 4; x < x1 - 4; x += 7.3f) {
        NyPart& q = s.tiny.at(Vec3(x, y, z0 + 11));
        facing(q.of(S::Metal), kUp, Vec3(x - .2f, y + .016f, z0 + 11.2f), Vec3(x + .2f, y + .016f, z0 + 11.2f), Vec3(x + .2f, y + .016f, z0 + 11.34f),
            Vec3(x - .2f, y + .016f, z0 + 11.34f), hue::gold);
    }
}

// The band shell: seven rings, each smaller and further back, lit from between them;
// a stage a step up, and rows of benches on the grass before it.
void bandShell(Sheets& s) {
    const Plot& p = kShell;
    const float zc = .5f * (p.z0 + p.z1);
    Hand h(s, s.wide, Frame(Vec3(p.x0 + 13, 0, zc), HALF_PI));    // looks east, over the lawn
    const int rings = 7, sides = 18;
    const float R0 = 9.5f;
    h.wall(S::Stone, 0, .5f, -5.6f, 10.4f, .5f, 6.2f, hue::stone);    // the stage
    h.floor(S::Planks, -10.2f, -11.7f, 10.2f, .5f, 1.012f, hue::plank * 1.2f);
    for (float x : { -8.6f, 8.6f }) { stairs(s.out, h.of(S::Stone), h.f.p(x, 0, 1.95f), -h.f.f, 2.4f, 1.0f, 1.35f, 5, hue::stone, 0); }
    auto at = [&](int k, int i) {
        const float r = R0 - .98f * (float)k, a = PI * (float)i / (float)sides, y = 1.0f + std::sin(a) * r * 1.06f;
        return Vec3(-std::cos(a) * r, y, -.2f - 1.65f * (float)k);
    };
    for (int k = 0; k < rings; ++k)
        for (int i = 0; i < sides; ++i) {
            const Vec3 a = at(k, i), b = at(k, i + 1), dz(0, 0, -1.65f), in = Vec3(0, 1, 0) - (a + b) * .5f;
            const Vec3 tone = lerp(hue::cream * 1.02f, hue::teal * 1.1f, (float)k / rings);
            facing(h.of(S::Plaster), h.f.d(in.x, in.y, 0), h.f.p(a.x, a.y, a.z), h.f.p(b.x, b.y, b.z), h.f.p(b.x, b.y, b.z + dz.z),
                h.f.p(a.x, a.y, a.z + dz.z), tone);
            const Vec3 c = at(k + 1, i), d = at(k + 1, i + 1);    // the step to the next ring looks at the people
            if (k + 1 < rings)
                facing(h.of(S::Plaster), h.f.f, h.f.p(a.x, a.y, c.z), h.f.p(b.x, b.y, c.z), h.f.p(d.x, d.y, c.z), h.f.p(c.x, c.y, c.z), tone * .9f);
            else nymesh::tri(h.of(S::Plaster), h.f.f, h.f.p(a.x, a.y, a.z + dz.z), h.f.p(b.x, b.y, b.z + dz.z), h.f.p(0, 1, a.z + dz.z), tone * .9f);
            const Vec3 o = at(0, i) * 1.07f - kUp * .07f, q = at(0, i + 1) * 1.07f - kUp * .07f, a0 = at(0, i), b0 = at(0, i + 1);
            if (k == 0) {
                facing(h.of(S::Plaster), h.f.f, h.f.p(a0.x, a0.y, -.2f), h.f.p(b0.x, b0.y, -.2f), h.f.p(q.x, q.y, -.2f), h.f.p(o.x, o.y, -.2f),
                    hue::red);
                facing(h.of(S::Metal), h.f.d(-in.x, -in.y, 0), h.f.p(o.x, o.y, -.2f), h.f.p(q.x, q.y, -.2f),
                    h.f.p(q.x * .3f, 1 + (q.y - 1) * .45f, -11.8f), h.f.p(o.x * .3f, 1 + (o.y - 1) * .45f, -11.8f), hue::stone * .8f);
                for (float t : { .25f, .75f }) {
                    const Vec3 b1 = lerp(o, q, t);
                    h.bulb(b1.x, b1.y, -.1f, i * 2 + (t > .5f), 0);
                }
            }
            if (i % 2)
                block(h.glow(), h.f.p(.5f * (a.x + b.x) * .985f, 1 + ((a.y + b.y) * .5f - 1) * .985f, a.z - 1.58f), h.f.r * .3f, kUp * .05f,
                    h.f.f * .02f, k & 1 ? Vec3(.75f, .32f, .30f) : Vec3(.30f, .60f, .80f));
        }
    for (float x : { -1.0f, 1.0f })
        for (int k = 0; k < 4; ++k) h.solid(x * (9.2f - 1.5f * (float)k), 3.4f, -1.4f - 2.9f * (float)k, .3f, 2.4f, 1.4f, Surface::Stone);
    h.solid(0, 3.0f, -11.6f, 4.0f, 2.0f, .3f, Surface::Stone);
    for (float x : { -5.0f, 0.0f, 5.0f }) h.lamp(x, 6.6f, -2.0f, x == 0 ? hue::rose : hue::warm, 260, 13);
    // The band's things: stands, stools, a drum kit, a piano, two loudspeakers.
    Hand b(s, s.fine, h.f);
    for (int i = 0; i < 9; ++i) {
        const float a = lerpf(-1.0f, 1.0f, (float)i / 8), x = 5.2f * std::sin(a), z = -1.4f - 3.4f * std::cos(a) + (float)(i % 2) * .5f;
        b.stool(x, z, hue::black * 3, 1);
        b.bar(S::Ironwork, Vec3(x * .88f, 1, z + .62f), Vec3(x * .88f, 2.0f, z + .62f), .014f, hue::iron);
        b.box(S::Ironwork, x * .88f, 2.1f, z + .60f, .24f, .16f, .012f, hue::iron);
        b.box(S::Moulded, x * .88f, 2.12f, z + .575f, .17f, .12f, .006f, hue::white);
    }
    for (const Vec3& d : { Vec3(0, .32f, .30f), Vec3(-.45f, .62f, .16f), Vec3(.42f, .58f, .16f), Vec3(.75f, .40f, .24f) })
        b.turned(S::Metal, 3.2f + d.x, 1.0f + d.y - .2f, -7.2f, { { d.z, 0 }, { d.z, .3f }, { 0, .31f } }, hue::red, 14);
    for (float x : { 2.4f, 4.3f }) {
        b.bar(S::Brushed, Vec3(x, 1, -7.3f), Vec3(x, 2.15f, -7.3f), .012f, hue::steel);
        b.turned(S::GoldLeaf, x, 2.15f, -7.3f, { { .26f, 0 }, { .04f, .05f }, { 0, .05f } }, hue::gold, 14);
    }
    b.wall(S::Wood, -4.4f, 1.6f, -7.3f, .75f, .6f, .32f, hue::black * 2);
    b.box(S::Wood, -4.4f, 1.75f, -6.88f, .72f, .04f, .14f, hue::black * 2);
    for (int i = 0; i < 26; ++i)
        b.box(S::Moulded, -5.05f + .052f * (float)i, 1.80f, -6.88f, .024f, .012f, .12f, i % 7 == 1 || i % 7 == 4 ? hue::black : hue::white);
    for (float x : { -9.2f, 9.2f }) {
        b.wall(S::Wood, x, 1.9f, .0f, .45f, .9f, .4f, hue::black * 2);
        for (float y : { 1.5f, 2.3f }) b.pole(S::Ironwork, Vec3(x, y, .4f), Vec3(x, y, .43f), .3f, hue::iron * 2, 12);
    }
    h.board("SEASIDE SERENADES", 0, 11.9f, .05f, 5.6f, .75f, hue::navy, bulbOf(0), 1);
    b.place(NyUse::Look, 0, 1.0f, .1f, 1.6f, 0, "The Shell: concerts at eight, dancing after");
    // The lawn, mown in bands, with a hedge round three sides and rows of benches on a fan.
    Hand g(s, s.mid, Frame(Vec3(p.x0 + 46, 0, zc), HALF_PI));
    for (int i = 0; i < 14; ++i)
        g.floor(
            S::Grass, -24.4f + 3.486f * (float)i, -30.4f + 0.0f, -24.4f + 3.486f * (float)(i + 1), 31.4f, .035f, hue::leaf * (i & 1 ? 1.35f : 1.1f));
    for (float x : { -24.7f, 24.7f })
        for (float z = -30; z < 28; z += 3.0f) {
            if (x > 0 && z > -6 && z < 6) continue;
            g.orb(S::Grass, x, .5f, z + 1.5f, .55f, .62f, 1.8f, hue::leaf * .8f, 4, 8);
        }
    for (float x : { -24.7f, 24.7f }) {
        const bool gap = x > 0;
        g.solid(x, .5f, gap ? -18.0f : -1.0f, .4f, .5f, gap ? 12.0f : 29.0f, Surface::Dirt);
        if (gap) g.solid(x, .5f, 17.0f, .4f, .5f, 11.0f, Surface::Dirt);
    }
    for (int row = 0; row < 7; ++row)
        for (int i = -3; i <= 3; ++i) {
            if (i == 0) continue;
            const Vec3 spot = g.f.p(3.1f * (float)i + (i > 0 ? -1.0f : 1.0f), 0, -21.0f + 3.4f * (float)row);
            bench(s.out, s.fine.at(spot), spot, -HALF_PI, hue::plank * 1.2f, hue::green * .5f);
        }
    for (float z : { 8.0f, 18.0f, 27.0f })
        for (float x : { -19.0f, 19.0f }) {
            const Vec3 spot = g.f.p(x, 0, z);
            s.out.trees.push_back({ spot, 7.0f, 2.4f, (int)(z * 13) });
            s.out.solid(spot + kUp * 1.5f, Vec3(.16f, 1.5f, .16f), Surface::Wood);
        }
    for (float z = -16; z < 30; z += 15)
        for (float x : { -22.5f, 22.5f }) {    // poles, and strings of lamps from side to side
            g.pole(S::SignBoard, Vec3(x, 0, z), Vec3(x, 5.6f, z), .08f, hue::white, 6);
            g.solid(x, 2.8f, z, .1f, 2.8f, .1f);
            if (x > 0) continue;
            Vec3 last(x, 5.5f, z);
            for (int i = 1; i <= 30; ++i) {
                const float t = (float)i / 30;
                const Vec3 q(lerpf(-22.5f, 22.5f, t), 5.5f - 5.2f * t * (1 - t), z);
                g.bar(S::Ironwork, last, q, .012f, hue::iron);
                g.bulb(q.x, q.y - .1f, q.z, i, i % 5);
                last = q;
            }
            g.lamp(0, 3.9f, z, hue::warm, 200, 17);
        }
}

// For those too small for the rides: a ship to climb with a mast and a slide, a spray
// court, a row of springing beasts, swings that push themselves.
void playground(Sheets& s) {
    const Plot& p = kPlayground;
    Hand h(s, s.mid, Frame(p.mid(), 0));
    const float hx = .5f * (p.x1 - p.x0), hz = .5f * (p.z1 - p.z0);
    for (int i = 0; i < 6; ++i)
        for (int k = 0; k < 11; ++k)
            h.floor(S::Asphalt, -hx + .3f + 5.2f * (float)i, -hz + .4f + 5.2f * (float)k, -hx + .3f + 5.2f * (float)(i + 1),
                -hz + .4f + 5.2f * (float)(k + 1), .024f, (i + k) & 1 ? hue::sky * 1.5f : hue::teal * 2.0f);
    h.fence(-hx, -hz, -hx, -3, 1.0f, hue::yellow);
    h.fence(-hx, 3, -hx, hz, 1.0f, hue::yellow);
    h.fence(-hx, hz, hx, hz, 1.0f, hue::yellow);
    h.fence(-hx, -hz, hx, -hz, 1.0f, hue::yellow);
    h.fence(hx, -hz, hx, hz, 1.0f, hue::yellow);
    // The ship lies north and south, her bow to the sea.
    const float zs = 13.0f;
    auto rib = [&](int i, float y) {
        const float t = -1 + .125f * (float)i, w = 3.0f * std::pow(std::max(0.0f, 1 - std::pow(std::fabs(t), 2.6f)), .7f);
        return Vec3(w * (.72f + .12f * y), y + .5f * t * t, zs - 8.5f * t);
    };
    for (int i = 0; i < 16; ++i)
        for (float d : { -1.0f, 1.0f })
            for (int k = 0; k < 5; ++k) {
                if (i == 7 || i == 8) {
                    if (d < 0 && k > 0) continue;
                }    // the way aboard
                Vec3 a = rib(i, .42f * (float)k), b = rib(i + 1, .42f * (float)k), c = rib(i + 1, .42f * (float)(k + 1)),
                     e = rib(i, .42f * (float)(k + 1));
                for (Vec3* v : { &a, &b, &c, &e }) v->x *= d;
                if (length(a - b) > .05f && length(b - c) > .05f)
                    h.cloth(S::SignBoard, a, b, c, e, k == 4 ? hue::yellow : k == 3 ? hue::white : hue::rust * (k & 1 ? 1.25f : 1.1f));
            }
    h.wall(S::Planks, 0, .5f, zs, 2.1f, .1f, 5.6f, hue::plank);
    h.box(S::Planks, 0, .2f, zs, 1.6f, .2f, 5.4f, hue::timber);
    for (float d : { -1.0f, 1.0f }) {
        h.solid(d * 2.5f, .9f, zs + 4.6f, .15f, .9f, 3.4f);
        h.solid(d * 2.5f, .9f, zs - 4.6f, .15f, .9f, 3.4f);
    }
    h.solid(2.5f, .9f, zs, .15f, .9f, 1.3f);
    for (int i = 0; i < 3; ++i)
        h.wall(S::Planks, -2.75f - .32f * (float)i, .25f - .08f * (float)i, zs, .17f, .25f - .08f * (float)i, .9f, hue::plank);    // steps to the gap
    h.wall(S::Wood, 0, 1.15f, zs + 4.9f, 2.0f, .55f, 1.5f, hue::rust);
    h.box(S::Planks, 0, 1.75f, zs + 4.9f, 2.1f, .05f, 1.6f, hue::plank);
    for (int i = 0; i < 4; ++i)
        h.wall(S::Planks, 1.2f, .7f + .13f * (float)i, zs + 2.4f + .3f * (float)i, .7f, .13f + .13f * (float)i, .16f, hue::plank);
    for (float z : { zs - 1.5f, zs + 4.9f }) {
        const float high = z < zs ? 8.4f : 6.4f;
        h.pole(S::Planks, Vec3(0, .5f, z), Vec3(0, high, z), .12f, hue::timber * 1.4f, 7);
        h.pole(S::Planks, Vec3(-2.6f, high - 1.6f, z), Vec3(2.6f, high - 1.6f, z), .07f, hue::timber * 1.4f, 6);
        for (int i = 0; i < 5; ++i)
            h.cloth(S::Plaster, Vec3(-2.4f + .96f * (float)i, high - 1.7f, z), Vec3(-1.44f + .96f * (float)i, high - 1.7f, z),
                Vec3(-1.36f + .92f * (float)i, high - 4.1f, z + .5f), Vec3(-2.28f + .92f * (float)i, high - 4.1f, z + .5f),
                i & 1 ? hue::white : hue::red);
        for (float d : { -1.0f, 1.0f }) {
            h.bar(S::Metal, Vec3(d * 2.4f, 2.1f, z), Vec3(0, high - 1.5f, z), .014f, hue::timber);
            for (int i = 1; i < 6; ++i) {
                const float t = (float)i / 7;
                h.bar(S::Metal, Vec3(d * 2.4f * (1 - t), lerpf(2.1f, high - 1.5f, t), z),
                    Vec3(d * 2.4f * (1 - t) * .8f, lerpf(2.1f, high - 1.5f, t), z + .7f * (1 - t)), .012f, hue::timber);
            }
        }
        h.solid(0, 2.5f, z, .13f, 2, .13f);
        h.flag(0, high, z, .9f, hue::black * 2, 0);
    }
    for (int i = 0; i < 8; ++i) {    // a slide off her stern
        const float a = (float)i / 8, b = (float)(i + 1) / 8;
        auto y = [](float t) { return 1.75f * (1 - smoothstep01(t)) + .12f; };
        h.cloth(S::Metal, Vec3(-.35f, y(a), zs + 6.4f + 3.2f * a), Vec3(.35f, y(a), zs + 6.4f + 3.2f * a), Vec3(.35f, y(b), zs + 6.4f + 3.2f * b),
            Vec3(-.35f, y(b), zs + 6.4f + 3.2f * b), hue::steel);
        for (float d : { -.36f, .36f })
            h.bar(S::Metal, Vec3(d, y(a) + .16f, zs + 6.4f + 3.2f * a), Vec3(d, y(b) + .16f, zs + 6.4f + 3.2f * b), .03f, hue::red);
    }
    // The spray court: rings to run through and a whale. Their water is in playgroundMoves.
    const float zw = -14.0f;
    h.turned(S::Stone, 0, .024f, zw, { { 8.6f, 0 }, { 8.5f, .03f }, { 0, .031f } }, hue::sky * 1.4f, 30);
    for (int i = 0; i < 3; ++i) {
        const float x = -5.0f + 2.4f * (float)i, r = 1.35f;
        for (int k = 0; k < 14; ++k) {
            const float a = PI * (float)k / 14, b = PI * (float)(k + 1) / 14;
            h.bar(S::Metal, Vec3(x, .05f + 1.6f * r * std::sin(a), zw - r * std::cos(a)),
                Vec3(x, .05f + 1.6f * r * std::sin(b), zw - r * std::cos(b)), .06f, paintOf(i * 3));
        }
        for (float d : { -r, r }) h.solid(x, .8f, zw + d, .07f, .8f, .07f, Surface::Metal);
    }
    h.orb(S::Moulded, 3.6f, .75f, zw, 1.9f, .85f, 1.1f, hue::blue * 1.5f, 8, 14);
    h.orb(S::Moulded, 3.3f, .52f, zw, 1.75f, .56f, 1.06f, hue::white, 6, 14);
    for (float d : { -1.0f, 1.0f }) {
        h.orb(S::Moulded, 5.7f, 1.25f, zw + d * .5f, .4f, .08f, .5f, hue::blue * 1.5f, 4, 8);
        h.orb(S::Moulded, 2.2f, .95f, zw + d * .86f, .09f, .11f, .06f, hue::black, 4, 6);
    }
    h.solid(3.6f, .7f, zw, 1.5f, .7f, .8f, Surface::Stone);
    Hand q(s, s.fine, h.f);
    for (int i = 0; i < 4; ++i) {    // beasts on springs
        const float x = -9.5f + 1.0f * (float)(i % 2), z = 4.0f + 3.0f * (float)i;
        for (int k = 0; k < 10; ++k) {
            const float a = 1.6f * (float)k;
            q.bar(S::Metal, Vec3(x + .12f * std::sin(a), .05f + .045f * (float)k, z + .12f * std::cos(a)),
                Vec3(x + .12f * std::sin(a + 1.6f), .095f + .045f * (float)k, z + .12f * std::cos(a + 1.6f)), .016f, hue::iron);
        }
        q.orb(S::Plaster, x, .68f, z, .17f, .2f, .42f, paintOf(i * 2 + 1), 6, 9);
        q.orb(S::Plaster, x, .98f, z + .42f, .13f, .16f, .2f, paintOf(i * 2 + 1), 5, 8);
        q.bar(S::Brushed, Vec3(x - .24f, .9f, z + .22f), Vec3(x + .24f, .9f, z + .22f), .018f, hue::steel);
        q.solid(x, .45f, z, .18f, .45f, .4f);
    }
    for (float d : { -1.0f, 1.0f }) {
        q.bar(S::Metal, Vec3(11.5f, 0, -1 + d * 3.4f), Vec3(11.0f, 2.7f, -1 + d * 3.1f), .05f, hue::red);
        q.bar(S::Metal, Vec3(10.5f, 0, -1 + d * 3.4f), Vec3(11.0f, 2.7f, -1 + d * 3.1f), .05f, hue::red);
        q.solid(11, 1.3f, -1 + d * 3.3f, .4f, 1.3f, .1f, Surface::Metal);
    }
    q.bar(S::Metal, Vec3(11, 2.7f, -4.2f), Vec3(11, 2.7f, 2.2f), .055f, hue::red);
    for (float z : { -24.0f, -6.0f, 3.0f, 24.0f })
        bench(s.out, q.part(), q.f.p(z < 0 ? 12.6f : -6.0f, 0, z), z < 0 ? -HALF_PI : HALF_PI, paintOf((int)z + 40), hue::iron);
    q.lamp(0, 5, 0, hue::warm, 200, 18);
    h.board("SMALL FRY COVE", -hx - .05f, 2.9f, 0, .1f, .1f, hue::blue, bulbOf(4), 2, .02f);
    Hand e = h.in(-hx, 0, 0, -HALF_PI);
    for (float x : { -3.0f, 3.0f }) {
        e.pole(S::Wood, Vec3(x, 0, 0), Vec3(x, 3.4f, 0), .1f, hue::yellow, 7);
        e.solid(x, 1.7f, 0, .1f, 1.7f, .1f);
    }
    e.board("SMALL FRY COVE", 0, 3.1f, 0, 3.0f, .42f, hue::blue, bulbOf(4), 2);
}

void playgroundMoves(Moves& m) {
    // Water as strings of drops: each goes up its nozzle's way and falls; a jet is a model
    // of one drop put at many places. Four swings; the shell's lamps are the bulbs' business.
    NyPart drop;
    ball(drop.of(S::Metal), Vec3(), Vec3(.035f, .06f, .035f), Vec3(.55f, .66f, .70f), 3, 5);
    // Drops go together in sprays: one model holds twelve, spread as they fall.
    NyPart spray;
    for (int i = 0; i < 12; ++i) {
        const float a = 2.4f * (float)i, r = .05f * std::sqrt((float)i);
        append(spray, drop, pose(Vec3(r * std::sin(a), .13f * (float)(i % 5) - .2f, r * std::cos(a)), 0));
    }
    const int wet = m.add(std::move(spray), 70);
    NyPart sw;
    for (float x : { -.24f, .24f }) beam(sw.of(S::Ironwork), Vec3(0, -2.1f, x), Vec3(0, 0, x), .010f, hue::iron);
    box(sw.of(S::Wood), Vec3(0, -2.12f, 0), Vec3(.12f, .02f, .27f), hue::blue);
    const int seat = m.add(std::move(sw), 80);
    const Vec3 mid = kPlayground.mid();
    m.piece(mid, 110, [=](const Now& n) {
        for (int i = 0; i < 4; ++i)
            n.put(seat, rolled(mid + Vec3(11, 2.7f, -3.4f + 1.6f * (float)i), 0, .55f * n.wave(2.9 + .06 * i, 1.7f * (float)i)));
        if (n.night()) return;    // the water is turned off at dusk
        const float zw = mid.z - 14;
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 5; ++k) {    // out of the hoops, inwards
                const float a = PI * (.18f + .16f * (float)k), u = n.beat(.62) + .12f * (float)k, v = u - .62f * std::floor(u / .62f);
                const Vec3 from(mid.x - 5.0f + 2.4f * (float)i, .05f + 2.16f * std::sin(a), zw - 1.35f * std::cos(a)),
                    dir(0, -std::sin(a) * 1.2f, std::cos(a) * 1.4f);
                const Vec3 at = from + dir * v - kUp * (4.9f * v * v);
                if (at.y > .05f) n.put(wet, turned(at, a));
            }
        const float pulse = n.beat(9.0);
        for (int k = 0; k < 16; ++k) {    // the whale blows for five seconds in nine
            const float u = n.beat(1.15) + 1.15f * (float)k / 16, v = u - 1.15f * std::floor(u / 1.15f);
            if (pulse - v < 0 || pulse - v > 5) continue;
            const float a = 2.4f * (float)k;
            n.put(wet, turned(Vec3(mid.x + 3.0f, 1.55f, zw) + heading(a) * (.75f * v) + kUp * (5.6f * v - 4.9f * v * v), a));
        }
    });
}
}    // namespace nyshore
}    // namespace pm
