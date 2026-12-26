// NyShoreSpin.cpp - three rides that go round on the flat: the Mad Tea's cups, the
// bumper cars in their hall, and the children's train round its pond.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
// ================================== the teacups ==================================
namespace {
constexpr int kLeaves = 16;
void cupBody(NyPart& p, const Vec3& glaze, const Vec3& deco, int look) {
    // A cup one steps into: a gap in the rim for the door, a bench round the inside, the wheel in the middle.
    const int n = 20;
    const float r[5] = { .66f, .92f, 1.02f, 1.04f, 1.12f }, y[5] = { .10f, .30f, .62f, .92f, 1.04f };
    for (int i = 0; i < n; ++i) {
        if (i == 0 || i == n - 1) continue;    // the way in, at +z
        const Vec3 a = heading(TWO_PI * ((float)i) / n), b = heading(TWO_PI * (float)(i + 1) / n);
        for (int k = 0; k < 4; ++k) {
            const Vec3 q[4] = { a * r[k] + kUp * y[k], b * r[k] + kUp * y[k], b * r[k + 1] + kUp * y[k + 1], a * r[k + 1] + kUp * y[k + 1] };
            facing(p.of(S::Plaster), a + b, q[0], q[1], q[2], q[3], k == 2 ? deco : glaze);
            facing(p.of(S::Plaster), -(a + b), q[0], q[1], q[2], q[3], glaze * .8f);
        }
        if (look == 0 ? i % 3 == 0 : i % 2 == 0)
            ball(p.of(S::Plaster), (a + b) * (.5f * 1.04f) + kUp * .77f, Vec3(.10f, look == 2 ? .05f : .10f, .10f),
                look == 1 ? hue::yellow : hue::white, 3, 6);
        facing(p.of(S::Plaster), kUp, a * .55f + kUp * .50f, b * .55f + kUp * .50f, b * .98f + kUp * .50f, a * .98f + kUp * .50f, deco * .7f);
        facing(p.of(S::Plaster), -(a + b), a * .55f + kUp * .10f, b * .55f + kUp * .10f, b * .55f + kUp * .50f, a * .55f + kUp * .50f, deco * .5f);
    }
    lathe(p.of(S::Metal), Vec3(), { { 1.02f, 0 }, { 1.10f, .05f }, { .7f, .10f }, { 0, .101f } }, glaze, 20);    // the saucer
    lathe(p.of(S::Metal), Vec3(), { { .10f, .1f }, { .05f, .2f }, { .05f, .74f }, { .30f, .76f }, { .32f, .79f }, { .30f, .82f }, { 0, .82f } },
        hue::gold, 14);
    for (int i = 0; i < 7; ++i) {    // the ear, opposite the door
        const float a = -1.2f + .4f * (float)i, b = a + .4f;
        beam(p.of(S::Plaster), Vec3(0, .62f + .28f * std::sin(a), -1.02f - .30f * std::cos(a)),
            Vec3(0, .62f + .28f * std::sin(b), -1.02f - .30f * std::cos(b)), .045f, glaze);
    }
}
}
void cups(Sheets& s) {
    Hand h(s, s.mid, Frame(kCups, 0));
    h.turned(S::Stone, 0, 0, 0, { { 9.6f, 0 }, { 9.6f, .30f }, { 9.4f, .34f }, { kDiscR + .06f, .34f }, { kDiscR + .06f, .28f }, { 0, .281f } },
        hue::stone, 40);
    for (int i = 0; i < 5; ++i) h.solid(0, .15f, -7.2f + 3.6f * (float)i, i == 0 || i == 4 ? 5.6f : i == 2 ? 9.4f : 8.7f, .16f, 1.8f, Surface::Stone);
    for (int i = 0; i < 2; ++i) h.wall(S::Stone, 0, .08f - .0f, 9.6f + .3f * (float)i, 2.2f, .17f - .085f * (float)i, .3f, hue::stone);
    // Eight posts carry a roof like a tablecloth, and out of the middle grows a teapot.
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 8;
        const Vec3 p(9.1f * std::sin(a), .34f, 9.1f * std::cos(a));
        h.turned(S::Metal, p.x, p.y, p.z,
            { { .20f, 0 }, { .20f, .2f }, { .10f, .4f }, { .10f, 1.9f }, { .15f, 2.0f }, { .10f, 2.1f }, { .10f, 4.0f } },
            i & 1 ? hue::pink : hue::mint, 8);
        h.solid(p.x, 2.2f, p.z, .11f, 1.9f, .11f, Surface::Metal);
        const float b = TWO_PI * ((float)i + 1.5f) / 8;
        const Vec3 q(9.1f * std::sin(b), .34f, 9.1f * std::cos(b));
        if (i != 7) h.fence(lerpf(p.x, q.x, .02f), lerpf(p.z, q.z, .02f), lerpf(p.x, q.x, .02f), lerpf(p.z, q.z, .02f), .1f, hue::mint);
        if (i != 7) railing(h.of(S::Metal), h.f.p(p.x, p.y, p.z), h.f.p(q.x, q.y, q.z), .95f, 1.7f, hue::white, 2, .022f);
        if (i != 7)
            for (int k = 0; k < 6; ++k) {
                const Vec3 c = lerp(p, q, ((float)k + .5f) / 6);
                h.solid(c.x, .82f, c.z, std::fabs(q.x - p.x) / 12 + .03f, .5f, std::fabs(q.z - p.z) / 12 + .03f, Surface::Metal);
            }
        h.bar(S::SignBoard, Vec3(p.x, 4.3f, p.z), Vec3(q.x, 4.3f, q.z), .10f, hue::white);
        h.string(Vec3(p.x, 4.05f, p.z), Vec3(q.x, 4.05f, q.z), .5f, i & 1 ? 0 : 5, i);
        h.string(Vec3(p.x, 4.3f, p.z), Vec3(p.x * .33f, 6.3f, p.z * .33f), .55f, 4, i * 2);
    }
    const Vec3 a = hue::white, b = hue::pink;
    h.tent(0, 4.4f, 0, 10.0f, .5f, 2.7f, kLeaves, a, b);
    Hand p = h.in(0, 6.9f, 0);
    p.turned(S::Metal, 0, 0, 0,
        { { .9f, 0 }, { 1.7f, .6f }, { 1.95f, 1.3f }, { 1.6f, 2.0f }, { .9f, 2.35f }, { 1.0f, 2.42f }, { .8f, 2.7f }, { .22f, 2.95f },
            { .30f, 3.15f }, { .12f, 3.4f }, { 0, 3.42f } },
        hue::sky, 20);
    for (int i = 0; i < 10; ++i)
        p.orb(S::Plaster, 1.92f * std::sin(.628f * (float)i), 1.2f + .15f * (float)(i % 2), 1.92f * std::cos(.628f * (float)i), .24f, .24f, .24f,
            i & 1 ? hue::white : hue::yellow, 4, 8);
    for (int i = 0; i < 6; ++i) {
        const float u = (float)i / 6, v = (float)(i + 1) / 6;
        auto spout = [](float t) { return Vec3(1.6f + 1.5f * t, .8f + 1.6f * t * t, 0); };
        p.pole(S::Metal, spout(u), spout(v), lerpf(.34f, .16f, u), hue::sky, 9);
    }
    for (int i = 0; i < 9; ++i) {
        const float u = -1.3f + .29f * (float)i, v = u + .29f;
        p.pole(S::Metal, Vec3(-1.6f - 1.0f * std::cos(u), 1.35f + .85f * std::sin(u), 0),
            Vec3(-1.6f - 1.0f * std::cos(v), 1.35f + .85f * std::sin(v), 0), .13f, hue::sky, 7);
    }
    h.board("THE MAD TEA", 0, 4.75f, 9.75f, 2.9f, .5f, hue::plum, bulbOf(5), 0);
    for (float x : { -4.0f, 0.0f, 4.0f })
        for (float z : { -3.6f, 3.6f }) h.lamp(x, 4.0f, z, hue::warm, 170, 11);
    // The operator's box, and a queue between rails.
    Hand k = h.in(-4.6f, 0, 10.6f);
    k.wall(S::Wood, 0, .5f, 0, .7f, .5f, .7f, hue::mint);
    for (float x : { -.6f, .6f })
        for (float z : { -.6f, .6f }) k.bar(S::SignBoard, Vec3(x, 1, z), Vec3(x, 2.3f, z), .04f, hue::white);
    k.hip(S::Metal, 0, 2.3f, 0, .7f, .7f, .5f, .2f, hue::plum);
    k.box(S::Brushed, 0, 1.12f, 0, .4f, .12f, .25f, hue::steel);
    for (int i = 0; i < 3; ++i) k.orb(S::Metal, -.2f + .2f * (float)i, 1.27f, .05f, .05f, .04f, .05f, paintOf(i * 3), 3, 6);
    for (int i = 0; i < 2; ++i) h.fence(2.4f + 1.3f * (float)i, 10.4f, 2.4f + 1.3f * (float)i, 14.0f, .95f, hue::gold, 1);
}
void cupMoves(Moves& m) {
    NyPart disc;
    lathe(disc.of(S::Wood), Vec3(0, .30f, 0), { { kDiscR, -.02f }, { kDiscR, .035f }, { 0, .036f } }, hue::pink * .8f, 36);
    for (int i = 0; i < kLeaves; ++i) {    // a doily painted on it
        const Vec3 a = heading(TWO_PI * (float)i / kLeaves), b = heading(TWO_PI * ((float)i + .5f) / kLeaves),
                   c = heading(TWO_PI * ((float)i + 1) / kLeaves);
        facing(disc.of(S::Wood), kUp, a * 6.6f + kUp * .339f, b * 8.2f + kUp * .339f, c * 6.6f + kUp * .339f, b * 5.6f + kUp * .339f, hue::cream);
    }
    lathe(disc.of(S::Plaster), Vec3(0, .33f, 0), { { 1.1f, 0 }, { 1.1f, .4f }, { .7f, .55f }, { .75f, 1.6f }, { .35f, 1.9f }, { .30f, 5.6f } },
        hue::white, 14);
    for (int i = 0; i < 12; ++i) ball(disc.glow, heading(TWO_PI * (float)i / 12) * .78f + kUp * 1.85f, Vec3(.07f, .07f, .07f), bulbOf(i), 3, 5);
    const int floor_ = m.add(std::move(disc), 200);
    NyPart table;
    lathe(table.of(S::Wood), Vec3(), { { kTableR, 0 }, { kTableR, .05f }, { 0, .051f } }, hue::teal, 28);
    for (int i = 0; i < 12; ++i) {
        const Vec3 a = heading(TWO_PI * (float)i / 12), b = heading(TWO_PI * ((float)i + .45f) / 12);
        facing(table.of(S::Wood), kUp, a * .8f + kUp * .054f, b * .8f + kUp * .054f, b * 3.2f + kUp * .054f, a * 3.2f + kUp * .054f, hue::yellow);
    }
    lathe(table.of(S::GoldLeaf), Vec3(), { { .34f, .05f }, { .2f, .5f }, { .26f, .7f }, { .1f, .9f }, { 0, .92f } }, hue::gold, 10);
    const int round_ = m.add(std::move(table), 170);
    int cup[3];
    const Vec3 glaze[3] = { hue::white, hue::sky, hue::cream }, deco[3] = { hue::red, hue::white, hue::green };
    for (int i = 0; i < 3; ++i) {
        NyPart c;
        cupBody(c, glaze[i], deco[i], i);
        cup[i] = m.add(std::move(c), 170);
    }
    m.piece(kCups, 230, [=](const Now& n) {
        n.put(floor_, turned(kCups, discAngle(n.t)));
        for (int i = 0; i < kTables; ++i) n.put(round_, turned(tableMiddle(n.t, i), tableAngle(n.t, i)));
        for (int i = 0; i < kTables * kCupsEach; ++i) n.put(cup[i % 3], turned(cupMiddle(n.t, i), cupAngle(n.t, i) + PI / 3));
    });
}

// ================================== the dodgems ==================================
void dodgems(Sheets& s) {
    const Plot& p = kDodgems;
    Hand h(s, s.wide, Frame(Vec3(.5f * (p.x0 + p.x1), 0, p.z1), 0));
    const float w = .5f * (p.x1 - p.x0), d = p.z1 - p.z0, y = .32f;
    // A steel floor a step up, walls to the waist, posts, and over it the net the current comes from.
    h.wall(S::Stone, 0, .15f, -.5f * d, w, .15f, .5f * d, hue::stone, Surface::Metal);
    const Plot f = dodgemFloor();
    for (float x = f.x0; x < f.x1 - .1f; x += 2.68f)
        for (float z = f.z0; z < f.z1 - .1f; z += 2.35f)
            facing(s.mid.at(Vec3(p.mid().x, 0, p.mid().z)).of(S::Metal), kUp, Vec3(x, y, z), Vec3(std::min(x + 2.66f, f.x1), y, z),
                Vec3(std::min(x + 2.66f, f.x1), y, std::min(z + 2.33f, f.z1)), Vec3(x, y, std::min(z + 2.33f, f.z1)),
                hue::steel * (((int)(x + z)) & 1 ? .55f : .62f));
    for (float q : { -1.0f, 1.0f }) {
        h.wall(S::Wood, q * (w - 1.55f), .55f, -.5f * d, .10f, .25f, .5f * d - 1.5f, hue::black * 2.4f);    // the bumper rail
        h.wall(S::Wood, 0, .55f, q > 0 ? -1.5f : -d + 1.5f, w - 1.5f, .25f, .10f, hue::black * 2.4f);
        h.floor(S::Planks, q > 0 ? w - 1.45f : -w, -d, q > 0 ? w : -w + 1.45f, 0, y, hue::plank);
    }
    for (float z : { -1.4f, -d }) h.floor(S::Planks, -w + 1.45f, z, w - 1.45f, z + 1.4f, y, hue::plank);
    for (int i = 0; i <= 5; ++i)
        for (float z : { -.3f, -d + .3f }) {
            const float x = lerpf(-w + .3f, w - .3f, (float)i / 5);
            h.box(S::Metal, x, 2.4f, z, .13f, 2.1f, .13f, hue::cream);
            h.solid(x, 2.4f, z, .13f, 2.1f, .13f, Surface::Metal);
            for (float k : { 1.0f, 2.2f, 3.4f }) h.bulb(x, .5f + k, z + (z > -2 ? .18f : -.18f), i + (int)(k * 2), i % 2 ? 1 : 0);
        }
    for (float q : { -1.0f, 1.0f })
        for (int i = 1; i < 4; ++i) {
            const float z = -d * (float)i / 4;
            h.box(S::Metal, q * (w - .3f), 2.4f, z, .13f, 2.1f, .13f, hue::cream);
            h.solid(q * (w - .3f), 2.4f, z, .13f, 2.1f, .13f, Surface::Metal);
        }
    // The back and the sides are painted boards to head height; the front stands open but for a rail with two gaps.
    for (int i = 0; i < 12; ++i) {
        const float x0 = lerpf(-w, w, (float)i / 12), x1 = lerpf(-w, w, (float)(i + 1) / 12);
        h.box(S::SignBoard, .5f * (x0 + x1), 1.45f, -d + .06f, .5f * (x1 - x0), 1.15f, .05f, i & 1 ? hue::red : hue::yellow);
        const Vec3 at(.5f * (x0 + x1), 1.6f, -d + .14f);
        for (int k = 0; k < 5; ++k)
            nymesh::tri(h.of(S::Plaster), h.f.f, h.f.p(at.x, at.y, at.z),
                h.f.p(at.x + .75f * std::sin(1.257f * (float)k - .28f), at.y + .75f * std::cos(1.257f * (float)k - .28f), at.z),
                h.f.p(at.x + .75f * std::sin(1.257f * (float)k + .28f), at.y + .75f * std::cos(1.257f * (float)k + .28f), at.z), hue::white);
    }
    h.solid(0, 1.45f, -d + .06f, w, 1.15f, .06f);
    for (float q : { -1.0f, 1.0f }) h.wall(S::SignBoard, q * (w - .06f), .85f, -.5f * d, .05f, .55f, .5f * d - .1f, hue::red);
    for (float x : { -11.0f, -5.6f, 5.6f, 11.0f }) h.fence(x - (x > 0 ? 2.4f : 2.6f), -.15f, x + (x > 0 ? 2.6f : 2.4f), -.15f, 1.05f, hue::teal, 1);
    h.wall(S::Stone, 0, .08f, .3f, w - 1, .08f, .3f, hue::stone);
    const float top = 4.5f;
    for (float x = -w + .2f; x < w; x += 1.24f) h.box(S::Ironwork, x, top - .55f, -.5f * d, .012f, .012f, .5f * d - .3f, hue::iron * 3);
    for (float z = -d + .5f; z < 0; z += 1.24f) h.box(S::Ironwork, 0, top - .53f, z, w - .3f, .012f, .012f, hue::iron * 3);
    h.box(S::Metal, 0, top + .1f, -.5f * d, w + .38f, .1f, .5f * d + .38f, hue::cream);
    h.gable(S::Metal, 0, top + .2f, -.5f * d, w + .3f, .5f * d + .3f, 2.2f, .1f, hue::teal, S::Wood, hue::cream);
    for (float z : { .45f, -d - .45f }) {
        Hand g = h.in(0, 0, z, z > 0 ? 0 : PI);
        g.string(Vec3(-w, top + .1f, .05f), Vec3(w, top + .1f, .05f), .4f, 0);
    }
    // The name stands up on the ridge side, letters as tall as a child, each on its own disc.
    const char* name = "BUMP HALL";
    for (int i = 0; name[i]; ++i) {
        if (name[i] == ' ') continue;
        const float x = 8.8f - 2.2f * (float)i, up = top + 1.7f + .22f * (i & 1 ? 1.0f : -1.0f);
        h.pole(S::Metal, Vec3(x, up, .55f), Vec3(x, up, .75f), .98f, paintOf(i * 3), 18);
        h.bar(S::Ironwork, Vec3(x, top, .5f), Vec3(x, up, .5f), .06f, hue::iron);
        const char one[2] = { name[i], 0 };
        h.neon(one, x, up - .6f, .78f, 1.2f, bulbOf(i));
        for (int k = 0; k < 10; ++k) h.bulb(x + 1.0f * std::sin(.628f * (float)k), up + 1.0f * std::cos(.628f * (float)k), .8f, k, i % 6);
    }
    for (float x : { -10.0f, 0.0f, 10.0f })
        for (float z : { -6.0f, -16.0f }) h.globe(x, top - .8f, z, .16f, z < -10 ? hue::rose : hue::cool, 300, 14);
    NyRoom r;
    r.lo = Vec3(p.x0, 0, p.z0);
    r.hi = Vec3(p.x1, top, p.z1);
    r.ambient = .7f;
    r.muffle = .15f;
    strncpy_s(r.name, "Bump Hall", sizeof(r.name) - 1);
    s.out.rooms.push_back(r);
    // The man with the switch.
    Hand c = Hand(s, s.fine, h.f.to(-w - 1.3f, 0, -1.6f));
    c.wall(S::Wood, 0, .5f, 0, .7f, .5f, .9f, hue::yellow);
    c.box(S::Ironwork, 0, 1.1f, 0, .4f, .1f, .5f, hue::iron);
    c.bar(S::Metal, Vec3(.1f, 1.2f, 0), Vec3(.2f, 1.55f, .1f), .02f, hue::red);
    c.words("NO HEAD-ON BUMPING", 0, .55f, .92f, .11f, hue::black);
}
void dodgemMoves(Moves& m) {
    int car[4];
    for (int i = 0; i < 4; ++i) {
        const Vec3 c = paintOf(i * 3), k = i & 1 ? hue::cream : hue::yellow;
        NyPart p;
        SimpleMeshData &b = p.of(S::Plaster), &e = p.of(S::Metal);
        lathe(b, Vec3(0, .06f, 0), { { kDodgemR - .10f, 0 }, { kDodgemR, .05f }, { kDodgemR, .20f }, { kDodgemR - .10f, .25f }, { .78f, .26f } },
            hue::black * 2, 22);
        // A tub: high round the nose and behind the seat, low at the sides to step over.
        const int n = 22;
        auto rim = [](float a) {
            return .52f + .20f * std::pow(std::fabs(std::cos(a)), 1.5f) + (std::cos(a) < 0 ? .16f : 0) * std::fabs(std::cos(a));
        };
        for (int q = 0; q < n; ++q) {
            const float a = TWO_PI * (float)q / n, z = TWO_PI * (float)(q + 1) / n;
            const Vec3 u = heading(a), v = heading(z), lo(0, .28f, 0), ya = kUp * rim(a), yb = kUp * rim(z);
            facing(b, u + v, u * .82f + lo, v * .82f + lo, v * .70f + yb, u * .70f + ya, q % 11 < 1 ? k : c);
            facing(b, kUp, u * .70f + ya, v * .70f + yb, v * .60f + yb, u * .60f + ya, k);
            facing(b, -(u + v), u * .60f + ya, v * .60f + yb, v * .56f + kUp * .20f, u * .56f + kUp * .20f, c * .5f);
        }
        lathe(b, Vec3(), { { .6f, .20f }, { 0, .201f } }, hue::iron, 14);
        block(b, Vec3(0, .40f, -.28f), Vec3(.42f, 0, 0), Vec3(0, .08f, 0), Vec3(0, 0, .22f), hue::black * 3);
        block(b, Vec3(0, .66f, -.52f), Vec3(.40f, 0, 0), Vec3(0, .22f, 0), Vec3(0, .02f, .05f), hue::black * 3);
        beam(e, Vec3(0, .45f, .45f), Vec3(0, .74f, .20f), .02f, hue::steel);
        for (int q = 0; q < 10; ++q) {
            const float a = TWO_PI * (float)q / 10, z = TWO_PI * (float)(q + 1) / 10;
            beam(e, Vec3(.17f * std::cos(a), .75f + .12f * std::sin(a), .19f + .10f * std::sin(a)),
                Vec3(.17f * std::cos(z), .75f + .12f * std::sin(z), .19f + .10f * std::sin(z)), .015f, hue::black * 2);
        }
        beam(e, Vec3(0, .85f, -.62f), Vec3(0, 3.55f, -.72f), .018f, hue::steel);
        beam(e, Vec3(0, 3.55f, -.72f), Vec3(0, 3.66f, -.85f), .03f, hue::gold);
        for (float x : { -.34f, .34f }) ball(p.glow, Vec3(x, .52f, .66f), Vec3(.08f, .08f, .05f), Vec3(.85f, .75f, .5f), 4, 7);
        for (int q = 0; q < 3; ++q) ball(p.glow, Vec3(-.2f + .2f * (float)q, .72f, -.74f), Vec3(.04f, .04f, .03f), bulbOf(1), 3, 5);
        car[i] = m.add(std::move(p), 150);
    }
    NyPart sp;
    for (int i = 0; i < 6; ++i) {
        const float a = 1.05f * (float)i;
        beam(sp.glow, Vec3(), Vec3(.16f * std::sin(a), -.05f - .12f * (float)(i % 3), .16f * std::cos(a)), .006f, Vec3(.6f, .8f, 1));
    }
    const int spark = m.add(std::move(sp), 90);
    m.piece(kDodgems.mid(), 190, [=](const Now& n) {
        for (int i = 0; i < kDodgemCars; ++i) {
            const bool his = n.scene.dodgem == i;
            const Dodgem d = dodgem(n.t, i);
            const Mat4 at = his ? n.scene.dodgemAt : pose(d.at, d.yaw, .10f * d.jolt);
            n.put(car[i % 4], at);
            // The pole spits where it crosses a wire of the net.
            const Vec3 tip = transformPoint(at, Vec3(0, 3.66f, -.85f));
            if (dodgemsRun(n.t) && std::fabs(std::remainder(tip.x - kDodgems.x0, 1.24f)) < .10f && (i * 7 + (int)(tip.z * 3)) % 3 == 0)
                n.put(spark, turned(tip, tip.z));
        }
    });
}

// ============================= the children's railway =============================
void littleRailway(Sheets& s) {
    const Track& t = littleTrack();
    const Plot& p = kLittle;
    Hand h(s, s.fine, Frame(p.mid(), 0));
    SimpleMeshData &m = h.of(S::Metal), &w = h.of(S::Wood);
    for (float d = 0; d < t.length() - .1f; d += .8f) {
        const Pose a = t.at(d), b = t.at(std::min(d + .8f, t.length()));
        for (float q : { -.22f, .22f }) beam(m, a.at(q, -.045f, 0), b.at(q, -.045f, 0), .022f, hue::steel);
        block(w, a.at(0, -.09f, 0), a.right() * .36f, kUp * .025f, a.fwd * .07f, hue::timber * 1.3f);
    }
    // Grass in the ring, a pond with a plaster duck, a tunnel of painted hill, a windmill, a level crossing for hedgehogs.
    const float hx = .5f * (p.x1 - p.x0), hz = .5f * (p.z1 - p.z0);
    h.floor(S::Grass, -hx + .2f, -hz + .2f, hx - .2f, hz - .2f, .03f, hue::leaf * 1.2f);
    h.turned(S::Stone, -1.0f, .03f, 7.0f, { { 4.0f, 0 }, { 3.9f, .16f }, { 3.6f, .16f }, { 3.6f, .06f } }, hue::stone, 24);
    h.turned(S::Metal, -1.0f, .03f, 7.0f, { { 3.62f, .07f }, { 0, .071f } }, hue::water, 24);
    for (int i = 0; i < 6; ++i)
        h.solid(-1.0f, .12f, 7.0f - 3.2f + 1.28f * (float)i, i == 0 || i == 5 ? 2.2f : i == 1 || i == 4 ? 3.4f : 3.9f, .12f, .64f, Surface::Stone);
    h.orb(S::Moulded, -1.5f, .42f, 7.4f, .75f, .42f, 1.0f, hue::yellow, 7, 12);
    h.orb(S::Moulded, -1.5f, 1.1f, 8.1f, .38f, .40f, .40f, hue::yellow, 7, 10);
    h.orb(S::Plaster, -1.5f, 1.05f, 8.55f, .20f, .07f, .20f, hue::orange, 4, 8);
    for (float x : { -.2f, .2f }) h.orb(S::Moulded, -1.5f + x, 1.22f, 8.40f, .05f, .07f, .05f, hue::black, 3, 6);
    const float mid = t.place(p.x1 - 2.6f, p.z1 - 9);
    for (int i = 0; i < 8; ++i) {
        const Pose a = t.at(mid - 3.5f + .875f * (float)i), b = t.at(mid - 3.5f + .875f * (float)(i + 1));
        const int n = 10;
        auto rim = [n](int k, float in) {
            const float u = PI * (float)k / (float)n;
            return Vec3(-std::cos(u) * (1.0f + in), std::sin(u) * (1.55f + in) - .1f, 0);
        };
        for (int k = 0; k < n; ++k) {
            const Vec3 q = rim(k, 0), r = rim(k + 1, 0), Q = rim(k, .45f + .12f * std::sin(k * 2.1f)),
                       R = rim(k + 1, .45f + .12f * std::sin((k + 1) * 2.1f)), n1(q.x + r.x, q.y + r.y, 0);
            facing(h.of(S::Stone), a.right() * -n1.x - kUp * n1.y, a.at(q.x, q.y, 0), a.at(r.x, r.y, 0), b.at(r.x, r.y, 0), b.at(q.x, q.y, 0),
                hue::stone * .5f);
            facing(h.of(S::Grass), a.right() * n1.x + kUp * n1.y, a.at(Q.x, Q.y, 0), a.at(R.x, R.y, 0), b.at(R.x, R.y, 0), b.at(Q.x, Q.y, 0),
                hue::leaf * (k & 1 ? .9f : 1.0f));
            if (i == 0) facing(h.of(S::Stone), -a.fwd, a.at(q.x, q.y, 0), a.at(r.x, r.y, 0), a.at(R.x, R.y, 0), a.at(Q.x, Q.y, 0), hue::stone);
            if (i == 7) facing(h.of(S::Stone), b.fwd, b.at(q.x, q.y, 0), b.at(r.x, r.y, 0), b.at(R.x, R.y, 0), b.at(Q.x, Q.y, 0), hue::stone);
        }
        if (i % 2 == 0)
            for (float x : { -1.2f, 1.2f }) {
                const Vec3 c = a.at(x, .75f, .85f);
                s.out.solid(c, Vec3(.2f, .75f, .9f), Surface::Stone);
            }
    }
    h.turned(S::Moulded, 1.0f, .03f, -11.0f, { { 1.5f, 0 }, { 1.05f, 3.4f }, { 1.2f, 3.5f }, { .9f, 4.2f }, { 0, 4.7f } }, hue::white, 12);
    h.solid(1.0f, 1.8f, -11.0f, 1.0f, 1.8f, 1.0f, Surface::Stone);
    h.box(S::SignBoard, 1.0f, .85f, -9.62f, .38f, .8f, .06f, hue::red);
    h.box(S::Metal, 1.0f, 2.4f, -9.86f, .28f, .28f, .05f, hue::pane);
    // The platform, on the west side by the track, under a tin roof.
    Hand k(s, s.mid, Frame(Vec3(p.x0, 0, -737), HALF_PI));
    k.wall(S::Stone, 0, .10f, .75f, 5.2f, .10f, .85f, hue::stone);
    for (float x : { -4.6f, 4.6f }) {
        k.turned(S::Metal, x, .20f, .15f, { { .12f, 0 }, { .06f, .2f }, { .06f, 2.4f } }, hue::blue, 8);
        k.solid(x, 1.4f, .15f, .07f, 1.2f, .07f, Surface::Metal);
    }
    k.gable(S::Metal, 0, 2.6f, .3f, 5.0f, .9f, .5f, .15f, hue::blue, S::Wood, hue::yellow);
    Hand sign = k.in(0, 0, -.7f, PI);
    sign.board("THE SANDPIPER", 0, 3.4f, .0f, 2.4f, .36f, hue::red, bulbOf(0), 0);
    k.lamp(0, 2.5f, .3f, hue::warm, 130, 9);
    auto pale = [&](float x0, float z0, float x1, float z1) { h.fence(x0, z0, x1, z1, .8f, hue::white); };
    pale(-hx, -hz, hx, -hz);
    pale(hx, -hz, hx, hz);
    pale(-hx, hz, hx, hz);
    const float gap = -737 - p.mid().z;
    pale(-hx, -hz, -hx, gap - 5.2f);
    pale(-hx, gap + 5.2f, -hx, hz);
}
void littleMoves(Moves& m) {
    NyPart e;
    SimpleMeshData &p = e.of(S::Metal), &w = e.of(S::Wood);
    // An engine a man can sit astride: boiler, dome, funnel, cab.
    block(w, Vec3(0, .22f, 0), Vec3(.36f, 0, 0), Vec3(0, .06f, 0), Vec3(0, 0, .92f), hue::red);
    rod(p, Vec3(0, .52f, -.15f), Vec3(0, .52f, .85f), .25f, .25f, hue::green, 14);
    rod(p, Vec3(0, .52f, .85f), Vec3(0, .52f, .90f), .27f, .22f, hue::black * 2, 14);
    lathe(p, Vec3(0, .74f, .62f), { { .08f, 0 }, { .07f, .28f }, { .13f, .42f }, { .11f, .43f }, { .05f, .3f } }, hue::black * 2, 10);
    lathe(p, Vec3(0, .74f, .20f), { { .11f, 0 }, { .10f, .12f }, { 0, .19f } }, hue::gold, 10);
    block(w, Vec3(0, .50f, -.62f), Vec3(.36f, 0, 0), Vec3(0, .24f, 0), Vec3(0, 0, .04f), hue::green);
    for (float x : { -.34f, .34f })
        for (float z : { -.86f, -.24f }) beam(p, Vec3(x, .3f, z), Vec3(x, 1.18f, z), .02f, hue::black * 2);
    block(p, Vec3(0, 1.20f, -.55f), Vec3(.42f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .42f), hue::red);
    ball(e.glow, Vec3(0, .62f, .95f), Vec3(.09f, .09f, .05f), Vec3(.9f, .8f, .5f), 4, 8);
    for (float x : { -.24f, .24f })
        for (float z : { -.6f, 0.0f, .5f }) rod(p, Vec3(x - .02f, .14f, z), Vec3(x + .02f, .14f, z), .14f, .14f, hue::red, 12);
    const int engine = m.add(std::move(e), 130);
    int van[2];
    for (int i = 0; i < 2; ++i) {
        NyPart v;
        SimpleMeshData& b = v.of(S::Wood);
        const Vec3 c = i ? hue::yellow : hue::blue;
        block(b, Vec3(0, .22f, 0), Vec3(.40f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, .92f), hue::timber);
        for (float x : { -.39f, .39f }) block(b, Vec3(x, .38f, 0), Vec3(.02f, 0, 0), Vec3(0, .13f, 0), Vec3(0, 0, .92f), c);
        for (float z : { .20f, -.62f }) {
            block(b, Vec3(0, .40f, z), Vec3(.37f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, .17f), hue::plank);
            block(b, Vec3(0, .62f, z - .20f), Vec3(.38f, 0, 0), Vec3(0, .20f, 0), Vec3(0, 0, .02f), c);
        }
        for (float x : { -.38f, .38f })
            for (float z : { -.88f, .88f }) beam(v.of(S::Metal), Vec3(x, .3f, z), Vec3(x, 1.5f, z), .016f, hue::white);
        block(v.of(S::Moulded), Vec3(0, 1.52f, 0), Vec3(.46f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, 1.0f), i ? hue::red : hue::white);
        for (float x : { -.24f, .24f })
            for (float z : { -.6f, .6f }) rod(v.of(S::Metal), Vec3(x - .02f, .13f, z), Vec3(x + .02f, .13f, z), .13f, .13f, hue::red, 10);
        van[i] = m.add(std::move(v), 130);
    }
    NyPart sails;
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i;
        const Vec3 u(std::sin(a), std::cos(a), 0), r(std::cos(a), -std::sin(a), 0);
        beam(sails.of(S::Planks), Vec3(), u * 2.3f, .035f, hue::timber);
        for (float f : { 1.0f, -1.0f })
            facing(sails.of(S::Moulded), Vec3(0, 0, f), u * .5f, u * 2.25f, u * 2.25f + r * .5f, u * .5f + r * .5f, i & 1 ? hue::red : hue::white);
    }
    const int mill = m.add(std::move(sails), 150);
    m.piece(kLittle.mid(), 170, [=](const Now& n) {
        n.put(engine, waggon(n.t, 0).mat());
        for (int i = 1; i < kWaggons; ++i) n.put(van[i & 1], waggon(n.t, i).mat());
        n.put(mill, rolled(kLittle.mid() + Vec3(1.0f, 3.7f, -9.75f), 0, TWO_PI * n.beat(9.0) / 9));
    });
}
}    // namespace nyshore
}    // namespace pm
