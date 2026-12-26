// NyShoreFun.cpp - Topsy Hall, the fun house: in at the laughing mouth, through a maze
// of mirrors, past the glass that makes one fat, through a barrel that turns, over a
// floor that slides, up to a room hung upside down, and out by the slide.
//
// All of it is walked, so whatever moves only looks as if it carried you: the way itself
// is a flat plank through it (the game has no floors that move people sideways).
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
constexpr float kDeep = 43.0f, kWide = 18.0f, kHigh = 6.6f;    // the hall; half its width
constexpr float kBarrelZ0 = -24.0f, kBarrelZ1 = -33.0f, kBarrelX = 9.0f, kBarrelR = 1.75f;
Frame front() { return Frame(Vec3(kFunhouse.mid().x, 0, kFunhouse.z0), PI); }    // looks south, into the park; z < 0 is inside
}
void funhouse(Sheets& s) {
    Hand h(s, s.wide, front());
    Shell b;
    b.half = kWide;
    b.deep = kDeep;
    b.high = kHigh;
    b.skin = S::Plaster;
    b.out = hue::yellow;
    b.in = hue::plum * 1.3f;
    b.floor = hue::plank * .8f;
    b.ambient = .30f;
    b.muffle = .45f;
    b.name = "Topsy Hall";
    b.front = { { kWide - 1.5f - 8, kWide + 1.5f - 8, 0, 2.9f },
        { kWide + 8.4f, kWide + 11.6f, 0, 2.9f } };    // out at the left hand, in by the mouth
    shell(h, b);
    // The front: one great face. The way in is its mouth.
    const float fx = 10.0f - 0.0f;
    for (int i = 0; i < 24; ++i) {    // rays behind it, all over the wall
        const float a = TWO_PI * (float)i / 24, c = TWO_PI * ((float)i + .5f) / 24;
        auto edge = [&](float u) {
            const float dx = std::sin(u), dy = std::cos(u);
            float k = 60;
            if (dx > .01f) k = std::min(k, (kWide - fx) / dx);
            if (dx < -.01f) k = std::min(k, (-kWide - fx) / dx);
            if (dy > .01f) k = std::min(k, (kHigh - 4.0f) / dy);
            if (dy < -.01f) k = std::min(k, -1.0f / dy);
            return Vec3(fx + dx * k, 4.0f + dy * k, .02f);
        };
        const Vec3 p = edge(a), q = edge(c);
        if (length(p - q) > .1f && std::min(p.y, q.y) > 2.95f)
            nymesh::tri(h.of(S::Moulded), h.f.f, h.f.p(fx, 4.0f, .02f), h.f.p(p.x, p.y, .02f), h.f.p(q.x, q.y, .02f), i % 3 ? hue::orange : hue::red);
    }
    const Vec3 face(fx, 5.6f, .25f);
    h.orb(S::Plaster, face.x, face.y, 0, 3.6f, 3.9f, .9f, hue::pink * 1.05f, 12, 24);
    for (float k : { -1.0f, 1.0f }) {
        h.orb(S::Moulded, face.x + k * 1.35f, 6.6f, .75f, .85f, 1.0f, .35f, hue::white, 8, 14);
        h.orb(S::Moulded, face.x + k * 1.2f, 6.45f, 1.05f, .34f, .44f, .14f, hue::blue, 6, 10);
        h.orb(S::Moulded, face.x + k * 1.17f, 6.42f, 1.17f, .16f, .22f, .06f, hue::black, 5, 8);
        h.orb(S::Moulded, face.x + k * 2.3f, 4.9f, .62f, .65f, .55f, .30f, hue::red, 6, 12);
        for (int i = 0; i < 6; ++i) {
            const float a = -1.1f + .37f * (float)i;
            h.bar(S::Plaster, Vec3(face.x + k * 1.35f + .95f * std::sin(a), 7.5f + .35f * std::cos(a), .8f),
                Vec3(face.x + k * 1.35f + .95f * std::sin(a + .37f), 7.5f + .35f * std::cos(a + .37f), .8f), .10f, hue::rust);
        }
        for (int i = 0; i < 9; ++i)
            h.orb(S::Plaster, face.x + k * (3.2f + .4f * std::sin(i * 1.9f)), 6.0f + .5f * (float)i, .3f + .2f * (float)(i % 2), .62f, .55f, .55f,
                hue::orange, 5, 8);    // hair
    }
    h.orb(S::Moulded, face.x, 5.5f, 1.05f, .62f, .55f, .5f, hue::red, 8, 14);
    h.bulb(face.x, 5.5f, 1.62f, 0, 1);
    for (int i = 0; i < 12; ++i) {    // lips round the door, teeth under the upper one
        const float a = PI * (float)i / 12, c = PI * (float)(i + 1) / 12;
        h.bar(S::Plaster, Vec3(face.x - 2.0f * std::cos(a), 2.3f + 1.4f * std::sin(a), .55f),
            Vec3(face.x - 2.0f * std::cos(c), 2.3f + 1.4f * std::sin(c), .55f), .24f, hue::red);
        h.bulb(face.x - 2.3f * std::cos(a), 2.3f + 1.75f * std::sin(a), .75f, i, 0);
        if (i > 1 && i < 10) h.box(S::Moulded, face.x - 1.35f + .30f * (float)(i - 2) + .28f, 3.02f, .35f, .135f, .24f, .06f, hue::white);
    }
    for (float x : { fx - 2.0f, fx + 2.0f }) h.box(S::Moulded, x, 1.15f, .5f, .22f, 1.15f, .22f, hue::red);
    h.board("TOPSY HALL", -5.0f, 5.4f, .1f, 5.6f, .8f, hue::blue, bulbOf(0), 0);
    h.board("OUT", -8.0f, 3.35f, .1f, 1.1f, .26f, hue::green, bulbOf(4), 3);
    h.words("MIND YOUR HEAD - AND WHERE YOU LEFT IT", -5.0f, 4.15f, .1f, .24f, hue::navy);
    for (float x : { -14.0f, -3.0f, 3.0f })
        for (int k = 0; k < 2; ++k) {
            h.pole(S::Metal, Vec3(x, 1.6f + 1.2f * (float)k, .02f), Vec3(x, 1.6f + 1.2f * (float)k, .10f), .5f, k ? hue::teal : hue::red, 16);
            h.orb(S::Moulded, x, 1.6f + 1.2f * (float)k, .14f, .22f, .22f, .06f, hue::white, 5, 9);
        }
    for (float x : { -12.0f, fx }) h.lamp(x, 4.6f, 3.2f, hue::warm, 330, 14);
    // To Surf Row it shows a painted sea with things in it that do not live there.
    Hand r = h.in(0, 0, -kDeep, PI);
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < 18; ++i) {
            const float x = -17.0f + 2.0f * (float)i + (k & 1 ? 1.0f : 0);
            r.orb(S::Plaster, std::min(x, 17.0f), 1.0f + .9f * (float)k, .02f, 1.0f, .8f, .06f, lerp(hue::navy * 2, hue::sky, .3f * (float)k), 4, 9);
        }
    for (float x : { -10.0f, 2.0f, 12.0f }) {
        r.orb(S::Moulded, x, 5.0f, .06f, 1.6f, .55f, .10f, x > 5 ? hue::red : x > 0 ? hue::yellow : hue::mint, 6, 14);
        nymesh::tri(r.of(S::Plaster), r.f.f, r.f.p(x + 1.4f, 5.0f, .1f), r.f.p(x + 2.4f, 5.6f, .1f), r.f.p(x + 2.4f, 4.4f, .1f), hue::orange);
        r.orb(S::Moulded, x - 1.0f, 5.12f, .16f, .13f, .13f, .03f, hue::black, 4, 7);
    }

    // ---- inside: x to the left hand of one who comes out, z from the front backwards ----
    Hand q(s, s.fine, h.f);
    const Vec3 mirror(.50f, .56f, .60f), frame = hue::gold * .8f;
    // The maze: six by six cells of 1.9 m between x 5 and 16.4, some sides glass, some mirror, one way through.
    const float cell = 1.9f, mx = 5.4f, mz = -3.6f;
    static const char* const along[7] = { "111101", "001100", "110010", "010110", "101001", "010100",
        "101111" };    // sides across z, by row then column (1: closed)
    static const char* const up[6] = { "1010001", "1101011", "1010101", "1001011", "1100101", "1010001" };    // sides across x
    for (int k = 0; k <= 6; ++k)
        for (int i = 0; i < 6; ++i)
            if (along[k][i] == '1') {
                const float x = mx + cell * ((float)i + .5f), z = mz - cell * (float)k;
                if ((i + k) % 3) q.box(S::Metal, x, 1.3f, z, .5f * cell - .05f, 1.25f, .02f, mirror * (.85f + .05f * (float)((i * k) % 4)));
                else
                    for (float yy : { .04f, 2.5f }) q.box(S::Metal, x, yy, z, .5f * cell - .05f, .04f, .03f, frame);    // glass: only its rails show
                q.solid(x, 1.3f, z, .5f * cell - .05f, 1.3f, .04f);
            }
    for (int k = 0; k < 6; ++k)
        for (int i = 0; i <= 6; ++i)
            if (up[k][i] == '1') {
                const float x = mx + cell * (float)i, z = mz - cell * ((float)k + .5f);
                if ((i * 2 + k) % 3) q.box(S::Metal, x, 1.3f, z, .02f, 1.25f, .5f * cell - .05f, mirror * (.85f + .05f * (float)((i + k) % 4)));
                else
                    for (float yy : { .04f, 2.5f }) q.box(S::Metal, x, yy, z, .03f, .04f, .5f * cell - .05f, frame);
                q.solid(x, 1.3f, z, .04f, 1.3f, .5f * cell - .05f);
            }
    for (int k = 0; k <= 6; ++k)
        for (int i = 0; i <= 6; ++i) {
            q.box(S::Wood, mx + cell * (float)i, 1.3f, mz - cell * (float)k, .06f, 1.3f, .06f, frame);
            block(q.glow(), q.f.p(mx + cell * (float)i, 2.66f, mz - cell * (float)k), q.f.r * .05f, kUp * .05f, q.f.f * .05f,
                (i + k) & 1 ? Vec3(.75f, .25f, .6f) : Vec3(.2f, .55f, .8f));
        }
    // A wall behind the maze with one door, and the hall of bent glass along it.
    const float hall = -16.6f;
    q.wall(S::Plaster, 1.0f, 2.2f, hall + .8f, 4.2f, 2.2f, .08f, hue::plum);
    q.wall(S::Plaster, 10.0f, 2.2f, hall + .8f, 2.1f, 2.2f, .08f, hue::plum);
    q.wall(S::Plaster, 16.0f, 2.2f, hall + .8f, 1.7f, 2.2f, .08f, hue::plum);
    q.wall(S::Plaster, 5.2f, 2.2f, -9.4f, .08f, 2.2f, 6.4f, hue::plum);    // the way out runs on the other side of it
    for (int i = 0; i < 6; ++i) {
        const float x = -1.5f + 3.1f * (float)i, z = -22.6f;
        const int n = 12;
        auto bend = [i](float u) {
            switch (i % 3) {
            case 0: return .16f * std::sin(u * PI);
            case 1: return .13f * std::sin(u * TWO_PI);
            default: return -.16f * std::sin(u * PI);
            }
        };
        for (int k = 0; k < n; ++k) {
            const float a = (float)k / n, c = (float)(k + 1) / n;
            facing(q.of(S::Metal), q.f.d(0, (bend(a) - bend(c)) * 6, 1), q.f.p(x - .7f, .3f + 2.2f * a, z + .2f + bend(a)),
                q.f.p(x + .7f, .3f + 2.2f * a, z + .2f + bend(a)), q.f.p(x + .7f, .3f + 2.2f * c, z + .2f + bend(c)),
                q.f.p(x - .7f, .3f + 2.2f * c, z + .2f + bend(c)), mirror * (k & 1 ? .95f : 1.05f));
        }
        for (float k : { -.76f, .76f }) q.box(S::Wood, x + k, 1.4f, z + .15f, .07f, 1.25f, .12f, paintOf(i));
        for (float yy : { .2f, 2.6f }) q.box(S::Wood, x, yy, z + .15f, .83f, .09f, .12f, paintOf(i));
        q.solid(x, 1.4f, z + .12f, .8f, 1.4f, .2f);
        const char* tag[6] = { "THE UNCLE", "THE WAVE", "THE GIRAFFE", "THE TOAD", "THE BOTTLE", "TOMORROW" };
        q.words(tag[i], x, 2.75f, z + .28f, .16f, hue::yellow);
        q.place(NyUse::Look, x, 0, z + 1.5f, .9f, PI,
            i % 3 == 0   ? "You, after a week of Kaspar's franks"
            : i % 3 == 1 ? "You, coming off the flume"
                         : "You, as you told them you were");
    }
    q.wall(S::Plaster, 5.0f, 2.2f, -23.0f, 6.0f - .8f, 2.2f, .08f, hue::plum);
    q.wall(S::Plaster, 14.4f, 2.2f, -23.0f, 3.3f, 2.2f, .08f, hue::plum);
    q.wall(S::Plaster, -1.6f, 2.2f, -30.0f, .08f, 2.2f, 7.0f, hue::plum);
    // The barrel: what turns is in funMoves; here its cradle and the plank through it.
    q.wall(S::Planks, kBarrelX, .10f, .5f * (kBarrelZ0 + kBarrelZ1), .55f, .10f, .5f * (kBarrelZ0 - kBarrelZ1) + .5f, hue::plank * 1.2f);
    for (float z : { kBarrelZ0 + .15f, kBarrelZ1 - .15f }) {
        for (int k = 0; k < 16; ++k) {
            const float a = TWO_PI * (float)k / 16, c = TWO_PI * (float)(k + 1) / 16;
            q.bar(S::Metal, Vec3(kBarrelX + 1.95f * std::sin(a), 1.85f + 1.95f * std::cos(a), z),
                Vec3(kBarrelX + 1.95f * std::sin(c), 1.85f + 1.95f * std::cos(c), z), .11f, hue::gold);
            q.bulb(kBarrelX + 1.95f * std::sin(a), 1.85f + 1.95f * std::cos(a), z + (z > -28 ? .16f : -.16f), k, k & 1 ? 0 : 2);
        }
    }
    for (float k : { -1.0f, 1.0f }) {
        q.solid(kBarrelX + k * 1.75f, 1.5f, .5f * (kBarrelZ0 + kBarrelZ1), .55f, 1.5f, 4.5f);
        q.box(S::SignBoard, kBarrelX + k * 1.6f, .12f, -28.5f, .25f, .12f, 4.4f, hue::red);
    }
    q.wall(S::Plaster, 14.4f, 2.2f, -33.4f, 3.3f, 2.2f, .08f, hue::plum);
    q.wall(S::Plaster, 2.8f, 2.2f, -33.4f, 4.3f, 2.2f, .08f, hue::plum);
    // The room upside down: table, chairs, lamp and dinner on the ceiling, a chandelier up out of the floor.
    Hand u = q.in(-9.6f, 0, -33.0f);
    const float top = 3.9f;
    u.ceiling(S::Planks, -7.8f, -9.5f, 7.8f, 8.0f, top, hue::plank * 1.1f);
    u.box(S::Planks, -2.0f, top - .72f, -2, 1.2f, .04f, .7f, hue::plank * 1.4f);
    for (float x : { -1.1f, 1.1f })
        for (float z : { -.6f, .6f }) u.box(S::Planks, -2.0f + x, top - .36f, -2 + z, .04f, .36f, .04f, hue::plank);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i;
        Hand c = u.in(-2.0f + 1.7f * std::sin(a), 0, -2 + 1.2f * std::cos(a), a);
        c.box(S::SignBoard, 0, top - .45f, 0, .22f, .03f, .22f, hue::red);
        c.box(S::SignBoard, 0, top - .72f, .20f, .22f, .26f, .025f, hue::red);
        for (float x : { -.18f, .18f })
            for (float z : { -.18f, .18f }) c.box(S::SignBoard, x, top - .22f, z, .02f, .22f, .02f, hue::red);
        u.turned(S::Plaster, -2.0f + .7f * std::sin(a), top - .79f, -2 + .42f * std::cos(a), { { .06f, 0 }, { .15f, .02f }, { .15f, .03f } },
            hue::white, 10);
    }
    u.turned(S::GoldLeaf, 3.0f, 0, -2, { { .20f, .02f }, { .03f, .08f }, { .03f, .9f }, { .10f, .95f }, { .03f, 1.0f }, { .02f, 1.4f } }, hue::gold, 9);
    u.solid(3.0f, .7f, -2, .30f, .7f, .30f, Surface::Metal);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8;
        u.bar(S::GoldLeaf, Vec3(3.0f, .92f, -2), Vec3(3.0f + .75f * std::sin(a), 1.05f, -2 + .75f * std::cos(a)), .015f, hue::gold);
        block(u.glow(), u.f.p(3.0f + .75f * std::sin(a), .92f, -2 + .75f * std::cos(a)), u.f.r * .03f, kUp * .09f, u.f.f * .03f, hue::warm * .9f);
    }
    for (float x : { -6.5f, 0.0f, 6.5f }) {
        Hand w = u.in(x, 0, -9.5f);
        w.box(S::Wood, 0, 1.6f, .03f, .7f, .9f, .05f, hue::cream);
        w.sheet(S::Metal, -.6f, .85f, .6f, 2.35f, .09f, x == 0 ? hue::sky : hue::mint);
        w.orb(S::Plaster, 0, 1.25f, .10f, .22f, .28f, .03f, hue::skin, 6, 10);
        w.box(S::Plaster, 0, 1.75f, .10f, .28f, .26f, .02f, hue::navy);
    }    // ancestors on their heads
    u.lamp(3.0f, 1.9f, -2, hue::warm, 110, 9, true);
    // The sliding boards, and the slide home: up nine steps, down on the other side of a hump.
    for (int i = 0; i < 9; ++i) q.solid(9.0f, .1f, -35.0f - .0f * (float)i, .6f, .1f, .8f);
    Hand e = q.in(-12.0f, 0, -21.5f);
    stairs(s.out, e.of(S::Planks), e.f.p(0, 0, 3.2f), -e.f.f, 2.4f, 1.8f, 2.9f, 9, hue::plank, 0, Surface::Wood);
    e.wall(S::SignBoard, 0, .9f, -.7f, 1.2f, .9f, 1.0f, hue::red);
    for (float k : { -1.25f, 1.25f }) e.fence(k, -1.7f, k, .3f, 2.7f, hue::yellow, 1);
    // (one goes over it from behind; the steps are on the way out's side so that it can be taken twice)
    for (int i = 0; i < 12; ++i) q.box(S::Wood, -9.5f, .035f, -4.0f - 1.1f * (float)i, 2.2f, .014f, .5f, paintOf(i));    // the way out, striped
    for (float z : { -8.0f, -14.0f }) {
        q.turned(
            S::Plaster, -16.4f, 0, z, { { .5f, 0 }, { .38f, .9f }, { .6f, 1.8f }, { .3f, 2.4f }, { 0, 2.9f } }, z < -10 ? hue::mint : hue::pink, 12);
        q.solid(-16.4f, 1.2f, z, .4f, 1.2f, .4f);
        q.orb(S::Moulded, -15.95f, 1.9f, z, .08f, .1f, .12f, hue::white, 4, 7);
    }
    // Air jets in the floor, a crooked door frame every few metres on the way to them.
    for (int i = 0; i < 4; ++i) {
        const float z = -26.0f + 5.6f * (float)i, tilt = i & 1 ? .22f : -.22f;
        for (float k : { -1.0f, 1.0f })
            q.bar(S::Wood, Vec3(-9.5f + k * 1.6f, 0, z), Vec3(-9.5f + k * 1.6f + tilt * 3, 3.1f, z), .09f, paintOf(i * 2 + 1));
        q.bar(S::Wood, Vec3(-11.1f + tilt * 3, 3.1f + tilt, z), Vec3(-7.9f + tilt * 3, 3.1f - tilt, z), .09f, paintOf(i * 2 + 1));
    }
    for (float z : { -7.0f, -13.0f, -19.6f, -28.0f, -38.0f })
        for (float x : { -9.5f, 10.5f }) q.lamp(x, 4.6f, z, z > -15 ? hue::rose : z < -30 ? hue::warm : hue::cool, 90, 9, true);
}

void funMoves(Moves& m) {
    const Frame f = front();
    NyPart b;    // staves of the barrel, spiral painted inside
    const int n = 20, deep = 9;
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < deep; ++k) {
            const float a = TWO_PI * (float)i / n, c = TWO_PI * (float)(i + 1) / n, z0 = -4.5f + (float)k, z1 = z0 + 1;
            const Vec3 u(std::sin(a), std::cos(a), 0), v(std::sin(c), std::cos(c), 0), d(0, 0, 1);
            const Vec3 col = paintOf(((i + k * 2) / 5) % 4 == 0 ? 0 : ((i + k * 2) / 5) % 4 == 1 ? 1 : ((i + k * 2) / 5) % 4 == 2 ? 3 : 2);
            facing(b.of(S::Wood), -(u + v), u * kBarrelR + d * z0, v * kBarrelR + d * z0, v * kBarrelR + d * z1, u * kBarrelR + d * z1, col);
            facing(b.of(S::Wood), u + v, u * (kBarrelR + .08f) + d * z0, v * (kBarrelR + .08f) + d * z0, v * (kBarrelR + .08f) + d * z1,
                u * (kBarrelR + .08f) + d * z1, hue::plank);
        }
    const int barrel = m.add(std::move(b), 60);
    NyPart e;
    block(e.of(S::Wood), Vec3(0, .02f, 0), Vec3(1.0f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .34f), hue::orange);
    for (float x : { -.9f, .9f }) block(e.of(S::Brushed), Vec3(x, .045f, 0), Vec3(.03f, 0, 0), Vec3(0, .01f, 0), Vec3(0, 0, .34f), hue::steel);
    const int slat = m.add(std::move(e), 50);
    NyPart lid;
    for (int i = 0; i < 8; ++i) {
        const float a = PI * (float)i / 8, c = PI * (float)(i + 1) / 8;
        for (float k : { 1.0f })
            tri(lid.of(S::Plaster), Vec3(0, 0, k), Vec3(), Vec3(-std::cos(a) * .92f, std::sin(a) * 1.05f, 0),
                Vec3(-std::cos(c) * .92f, std::sin(c) * 1.05f, 0), hue::pink * .9f);
    }
    const int blink = m.add(std::move(lid), 170);
    NyPart w;
    for (int i = 0; i < 7; ++i)
        for (int k = 0; k < 2; ++k) {
            const float a = .55f * (float)i + (k ? PI : 0), c = a + .55f, r = .12f + .16f * (float)i;
            for (float z : { 0.0f })
                beam(w.of(S::Metal), Vec3(r * std::sin(a), r * std::cos(a), z), Vec3((r + .16f) * std::sin(c), (r + .16f) * std::cos(c), z), .07f,
                    k ? hue::red : hue::black);
        }
    const int spiral = m.add(std::move(w), 150);
    m.piece(kFunhouse.mid(), 180, [=](const Now& q) {
        const float shut = q.beat(5.3);    // it winks, now and then with one eye
        for (int k = 0; k < 2; ++k)
            if (shut < .22f && !(k == 1 && q.beat(21.2) > 15.9f)) q.put(blink, turned(f.p(10.0f + (k ? 1.35f : -1.35f), 6.45f, 1.24f), f.yaw()));
        for (float x : { -14.0f, 3.0f }) q.put(spiral, rolled(f.p(x, 2.2f, .30f), f.yaw(), -TWO_PI * q.beat(3.0) / 3));
    });
    m.piece(f.p(0, 0, -22), 60, [=](const Now& q) {
        q.put(barrel, rolled(f.p(kBarrelX, 1.85f, .5f * (kBarrelZ0 + kBarrelZ1)), f.yaw(), TWO_PI * q.beat(11.0) / 11));
        for (int i = 0; i < 9; ++i)
            q.put(slat, turned(f.p(7.6f - 1.1f * (float)i, .02f, -36.4f + .45f * q.wave(2.2, i & 1 ? PI : 0.0f)), f.yaw() + HALF_PI));
    });
}
}    // namespace nyshore
}    // namespace pm
