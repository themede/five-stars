// NyShoreShow.cpp - the Palace of Peculiar Arts: a sideshow of skill, not of people's
// misfortunes. Six pictures on canvas outside, a stage and forty chairs inside, and on
// it, turn about, a juggler, a balancer of plates, a sword that seems to be swallowed.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
Frame doorway() { return Frame(Vec3(kSideshow.mid().x, 0, kSideshow.z1), 0); }    // to Surf Row
constexpr float kStageZ = -33.5f, kStageY = .95f;
}
void sideshow(Sheets& s) {
    const Plot& p = kSideshow;
    const float w = .5f * (p.x1 - p.x0), d = p.z1 - p.z0;
    Hand h(s, s.wide, doorway()), q(s, s.fine, h.f);
    Shell b;
    b.half = w;
    b.deep = d;
    b.high = 7.0f;
    b.skin = S::Plaster;
    b.out = hue::rust * 1.3f;
    b.in = hue::plum * .9f;
    b.floor = hue::timber * 1.5f;
    b.ambient = .25f;
    b.muffle = .5f;
    b.name = "Peculiar Arts";
    b.front = { { w - 1.6f, w + 1.6f, 0, 3.0f } };
    b.back = { { 3.0f, 5.4f, 0, 2.6f } };
    shell(h, b);
    // The front: canvas banners in gilt frames, each with its act.
    static const char* const act[6] = { "MISS QUILL", "THE GREAT ORLO", "MADAM SPARK", "OLD NINE FINGERS", "THE PLATE MAN", "DOCTOR HUSH" };
    static const char* const does[6] = { "WALKS ON WIRE", "SWALLOWS STEEL", "TAMES LIGHTNING", "NEVER DROPS ONE", "SPINS FORTY", "READS YOUR HAT" };
    for (int side = 0; side < 2; ++side) {
        Hand g = side ? h.in(0, 0, -d, PI) : h;
        for (int i = 0; i < 6; ++i) {
            const float x = (i < 3 ? 4.0f + 4.6f * (float)i : -4.0f - 4.6f * (float)(i - 3)), y = 3.6f;
            if (side && std::fabs(x) > 12) { continue; }
            const Vec3 c = paintOf(i * 2 + 2);
            g.box(S::Plaster, x, y, .12f, 2.05f, 2.4f, .03f, c);
            for (float e : { -1.0f, 1.0f }) {
                g.box(S::Wood, x + e * 2.1f, y, .15f, .08f, 2.5f, .07f, hue::gold);
                g.box(S::Wood, x, y + e * 2.45f, .15f, 2.1f, .08f, .07f, hue::gold);
            }
            for (int k = 0; k < 14; ++k) {
                const float a = .4488f * (float)k;
                nymesh::tri(g.of(S::Plaster), g.f.f, g.f.p(x, y + .1f, .16f), g.f.p(x + 1.7f * std::sin(a), y + .1f + 1.7f * std::cos(a), .16f),
                    g.f.p(x + 1.7f * std::sin(a + .22f), y + .1f + 1.7f * std::cos(a + .22f), .16f), hue::cream);
            }
            // The figure, cut out of board: head, body, arms at what they do.
            const Vec3 coat = paintOf(i * 3 + 1);
            g.orb(S::Plaster, x, y + .75f, .2f, .22f, .27f, .05f, hue::skin * 1.15f, 6, 10);
            g.orb(S::Moulded, x, y + .93f, .22f, .24f, .14f, .05f, i & 1 ? hue::black * 2 : hue::rust, 5, 9);
            g.orb(S::Plaster, x, y + .05f, .2f, .36f, .55f, .06f, coat, 6, 11);
            for (float e : { -.16f, .16f }) g.bar(S::Plaster, Vec3(x + e, y - .4f, .2f), Vec3(x + e * 1.7f, y - 1.35f, .2f), .10f, hue::navy);
            const float up = i == 1 || i == 4 ? 1.0f : i == 3 ? .5f : .1f;
            for (float e : { -1.0f, 1.0f })
                g.bar(S::Plaster, Vec3(x + e * .3f, y + .35f, .22f), Vec3(x + e * .95f, y + .35f + up * .9f, .22f), .08f, coat);
            if (i == 0) {
                g.bar(S::Ironwork, Vec3(x - 1.9f, y - 1.4f, .2f), Vec3(x + 1.9f, y - 1.4f, .2f), .02f, hue::iron);
                g.bar(S::Planks, Vec3(x - 1.5f, y + .5f, .26f), Vec3(x + 1.5f, y + .38f, .26f), .025f, hue::timber);
            }
            if (i == 1) g.bar(S::Brushed, Vec3(x, y + 1.0f, .28f), Vec3(x, y + 1.75f, .28f), .03f, hue::steel);
            if (i == 2)
                for (float e : { -1.0f, 1.0f })
                    for (int k = 0; k < 4; ++k)
                        g.bar(S::Plaster, Vec3(x + e * (.95f + .15f * (float)k), y + .45f + .25f * (float)(k & 1), .27f),
                            Vec3(x + e * (1.1f + .15f * (float)k), y + .45f + .25f * (float)((k + 1) & 1), .27f), .03f, hue::yellow * 1.2f);
            if (i == 3)
                for (int k = 0; k < 7; ++k) {
                    const float a = -1.3f + .43f * (float)k;
                    g.orb(S::Plaster, x + 1.1f * std::sin(a), y + .8f + .75f * std::cos(a), .25f, .11f, .11f, .04f, paintOf(k), 4, 8);
                }
            if (i == 4)
                for (float e : { -.95f, .95f }) g.orb(S::Moulded, x + e, y + 1.45f, .25f, .36f, .07f, .05f, hue::white, 4, 10);
            if (i == 5) {
                g.box(S::Moulded, x, y + 1.22f, .26f, .24f, .22f, .04f, hue::black * 2);
                g.box(S::Moulded, x, y + 1.02f, .26f, .38f, .03f, .05f, hue::black * 2);
            }
            g.words(act[i], x, y + 1.98f, .16f, std::min(.32f, 3.5f / textWidth(act[i], 1.0f)), hue::navy);
            g.words(does[i], x, y - 2.2f, .16f, std::min(.25f, 3.6f / textWidth(does[i], 1.0f)), hue::red);
            g.lamp(x, 6.4f, 1.6f, hue::warm, 90, 7);
        }
        g.board(side ? "PECULIAR ARTS" : "PALACE OF PECULIAR ARTS", 0, 7.9f, .1f, side ? 6.0f : 11.0f, .75f, hue::navy, bulbOf(0), 1);
    }
    // The bally: a platform by the door for the talker, with a rope and a till.
    Hand t(s, s.mid, h.f);
    t.wall(S::SignBoard, 3.4f, .4f, 1.5f, 1.3f, .4f, .8f, hue::red);
    for (int i = 0; i < 2; ++i) t.wall(S::Planks, 1.95f - .0f + .0f * (float)i, .13f + .0f, 1.5f, .15f, .13f, .6f, hue::plank);
    for (float x : { 2.2f, 4.6f }) { t.pole(S::GoldLeaf, Vec3(x, .8f, 2.2f), Vec3(x, 1.75f, 2.2f), .03f, hue::gold, 7); }
    for (int i = 0; i < 6; ++i) {
        const float a = (float)i / 6, c = (float)(i + 1) / 6;
        t.bar(S::Plaster, Vec3(2.2f + 2.4f * a, 1.7f - .5f * a * (1 - a) * 1.6f, 2.2f), Vec3(2.2f + 2.4f * c, 1.7f - .5f * c * (1 - c) * 1.6f, 2.2f),
            .025f, hue::red);
    }
    t.wall(S::Wood, -2.9f, .55f, .9f, .6f, .55f, .5f, hue::gold * .8f);
    t.words("ADMIT ONE", -2.9f, .6f, 1.42f, .16f, hue::navy);
    // Inside: benches on two sides of an aisle, a stage with a curtain, a cabinet of things in jars that are all vegetables.
    q.place(NyUse::Look, 0, 0, 1.6f, 1.3f, PI, "Next show whenever the last one ends");
    for (int row = 0; row < 7; ++row)
        for (float e : { -1.0f, 1.0f })
            for (int i = 0; i < 2; ++i) {
                const Vec3 at = h.f.p(e * (3.4f + 4.3f * (float)i), 0, -10.5f - 2.4f * (float)row);
                bench(s.out, s.fine.at(at), at, 0 + PI, hue::plank * 1.1f, hue::iron);
            }
    q.wall(S::Planks, 0, .5f * kStageY, -.5f * (31.0f + d), w - .4f, .5f * kStageY, .5f * (d - 31.0f) - .3f, hue::timber * 1.4f);
    q.floor(S::Planks, -w + .4f, -d + .3f, w - .4f, -31.0f, kStageY + .012f, hue::plank);
    stairs(s.out, q.of(S::Planks), h.f.p(-12.0f, 0, -29.4f), -h.f.f, 1.6f, kStageY, 1.6f, 5, hue::plank, 0, Surface::Wood);
    for (int i = 0; i < 40; ++i) {
        const float x = lerpf(-w + .6f, w - .6f, ((float)i + .5f) / 40);
        q.pole(S::Plaster, Vec3(x, kStageY, -39.5f + .12f * (float)(i % 2)), Vec3(x, 6.3f, -39.5f + .12f * (float)(i % 2)), .24f,
            hue::red * (i & 1 ? .8f : 1.0f), 7);
    }
    for (float e : { -1.0f, 1.0f }) {
        q.box(S::Wood, e * 13.0f, 3.6f, -31.2f, 1.0f, 2.65f, .2f, hue::gold * .8f);
        q.solid(e * 13.0f, 3.6f, -31.2f, 1.0f, 2.65f, .2f);
        q.string(Vec3(e * 12.0f, 1.2f, -31.0f), Vec3(e * 12.0f, 5.6f, -31.0f), .34f, 0);
    }
    q.box(S::Wood, 0, 6.0f, -31.2f, 14.0f, .4f, .22f, hue::gold * .8f);
    q.string(Vec3(-12, 5.55f, -31.0f), Vec3(12, 5.55f, -31.0f), .34f, 0);
    for (int i = 0; i < 9; ++i) {
        const float x = -8.0f + 2.0f * (float)i;
        q.turned(S::GoldLeaf, x, kStageY, -31.25f, { { .10f, 0 }, { .13f, .08f }, { .10f, .16f }, { 0, .17f } }, hue::gold, 8);
        block(q.glow(), q.f.p(x, kStageY + .1f, -31.4f), q.f.r * .06f, kUp * .05f, q.f.f * .02f, hue::warm * .9f);
    }
    for (float x : { -7.0f, 0.0f, 7.0f }) q.lamp(x, 5.4f, -32.4f, x == 0 ? hue::warm : hue::rose, 240, 10, true);
    for (float z : { -8.0f, -18.0f, -26.0f }) q.lamp(0, 5.6f, z, hue::warm, 90, 10, true);
    for (int e = 0; e < 2; ++e)
        for (int k = 0; k < 3; ++k) {
            Hand c = q.in(e ? w - .5f : -w + .5f, 0, -4.0f - 4.2f * (float)k, e ? -HALF_PI : HALF_PI);
            c.box(S::Planks, 0, .5f, 0, 1.3f, .5f, .28f, hue::timber * 1.6f);
            c.solid(0, 1.0f, 0, 1.3f, 1.0f, .28f);
            for (int i = 0; i < 5; ++i) {
                const float x = -1.0f + .5f * (float)i;
                c.turned(S::Metal, x, 1.0f, 0, { { .15f, 0 }, { .16f, .38f }, { .10f, .44f }, { .11f, .5f }, { 0, .51f } },
                    i & 1 ? hue::green * 1.4f : hue::gold * .7f, 10);
                c.orb(S::Plaster, x, 1.60f, 0, .10f, .10f + .03f * (float)(i % 3), .10f, i % 2 ? hue::orange : hue::pink, 5, 8);
            }
            c.words("TURNIPS - MOSTLY", 0, .55f, .29f, .17f, hue::cream);
        }
}
void showMoves(Moves& m) {
    // Performers are of painted wood here only when far; near by they are movers of balls, plates and sparks round a doll.
    NyPart a;
    doll(a, Mat4::identity(), hue::red, hue::navy, hue::skin, hue::black * 2, false, .35f);
    block(a.of(S::Moulded), Vec3(0, .95f, 0), Vec3(.11f, 0, 0), Vec3(0, .10f, 0), Vec3(0, 0, .11f), hue::black * 2);
    const int man = m.add(std::move(a), 60);
    NyPart b;
    doll(b, Mat4::identity(), hue::teal, hue::plum, hue::skin * .7f, hue::rust, false, 1.0f);
    const int high = m.add(std::move(b), 60);
    NyPart c;
    ball(c.of(S::Moulded), Vec3(), Vec3(.075f, .075f, .075f), hue::yellow, 6, 9);
    const int toss = m.add(std::move(c), 60);
    NyPart e;
    lathe(e.of(S::Moulded), Vec3(), { { .05f, 0 }, { .19f, .03f }, { .20f, .045f }, { 0, .02f } }, hue::white, 14);
    ball(e.of(S::Moulded), Vec3(.12f, .035f, 0), Vec3(.03f, .008f, .03f), hue::blue, 3, 6);
    const int plate = m.add(std::move(e), 60);
    NyPart st;
    beam(st.of(S::Planks), Vec3(0, 0, 0), Vec3(0, 1.5f, 0), .012f, hue::plank * 1.4f);
    const int stick = m.add(std::move(st), 60);
    NyPart sw;
    block(sw.of(S::Brushed), Vec3(0, -.32f, 0), Vec3(.022f, 0, 0), Vec3(0, .34f, 0), Vec3(0, 0, .006f), hue::steel * 1.5f);
    block(sw.of(S::GoldLeaf), Vec3(0, .03f, 0), Vec3(.13f, 0, 0), Vec3(0, .015f, 0), Vec3(0, 0, .02f), hue::gold);
    beam(sw.of(S::Metal), Vec3(0, .03f, 0), Vec3(0, .20f, 0), .018f, hue::black * 2);
    const int sword = m.add(std::move(sw), 60);
    const Frame f = doorway();
    m.piece(f.p(0, 0, -30), 48, [=](const Now& n) {
        const float u = n.beat(66);    // three turns of 22 s, each walked on from the side
        const int act = (int)(u / 22);
        const float in = u - 22 * (float)act, on = smoothstep01(in / 2.5f) * (1 - smoothstep01((in - 19.5f) / 2.5f)), x = -9.5f * (1 - on);
        const Vec3 at = f.p(x, kStageY + .90f, kStageZ);
        if (act == 1) {    // eight plates on eight sticks, one always about to fall
            n.put(high, turned(at + f.f * .8f + f.r * (3.0f * n.wave(9) * on), f.yaw()));
            for (int i = 0; i < 8; ++i) {
                const Vec3 q = f.p(-3.5f + (float)i, kStageY, kStageZ - .6f);
                const float w = .05f + .09f * n.beat(9.0 + i) / (9.0f + (float)i);
                n.put(stick, turned(q, 0));
                if (on > .3f) n.put(plate, pose(q + kUp * 1.5f, 9 * n.beat(.7), w * n.wave(.7), w * n.wave(.7, 1.57f)));
            }
        } else {
            n.put(man, turned(at, f.yaw() + .15f * n.wave(3)));
            if (act == 0)
                for (int i = 0; i < 5; ++i) {
                    const float t = n.beat(1.5) / 1.5f + .2f * (float)i, k = t - std::floor(t);
                    const bool back = i & 1;
                    n.put(toss,
                        turned(f.p(x + (back ? -1.0f : 1.0f) * lerpf(-.28f, .28f, k), kStageY + 1.20f + 4 * 1.25f * k * (1 - k), kStageZ + .40f),
                            k * 6));
                }
            else {
                const float down = smoothstep01((in - 5) / 4) * (1 - smoothstep01((in - 13) / 3));
                n.put(sword, turned(f.p(x, kStageY + 1.62f + .72f - .60f * down, kStageZ + .06f), f.yaw()));
            }
        }
    });
}
}    // namespace nyshore
}    // namespace pm
