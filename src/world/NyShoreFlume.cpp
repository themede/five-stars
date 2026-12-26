// NyShoreFlume.cpp - Sawmill Run: a trough on trestles, a lift that clanks, a mill with
// a turning wheel, a stand of stone pines, and one drop into a pool by the boardwalk.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
constexpr float kHalf = .62f;    // the trough, inside
}
void flume(Sheets& s) {
    const Track& t = channel();
    const FlumeMarks& mk = flumeMarks();
    const Vec3 wood = hue::plank * .95f, dark = hue::timber * 1.2f;
    for (float d = 0; d < t.length() - .05f; d += 1.0f) {
        const float e = std::min(d + 1.0f, t.length());
        const Pose a = t.at(d), b = t.at(e);
        NyPart& p = s.mid.at(a.pos);
        SimpleMeshData& w = p.of(S::Wood);
        const bool lift = d > mk.lift - 1 && d<mk.top, drop = d> mk.drop - 1 && d < mk.splash;
        auto flat = [](Pose q) {
            q.up = Vec3(0, 1, 0);
            return q;
        };
        const Pose A = flat(a), B = flat(b);
        for (float k : { -1.0f, 1.0f }) {
            facing(w, A.right() * -k, A.at(k * kHalf, -.42f, 0), B.at(k * kHalf, -.42f, 0), B.at(k * kHalf, .28f, 0), A.at(k * kHalf, .28f, 0),
                wood * .8f);
            facing(w, A.right() * k, A.at(k * (kHalf + .07f), -.5f, 0), B.at(k * (kHalf + .07f), -.5f, 0), B.at(k * (kHalf + .07f), .28f, 0),
                A.at(k * (kHalf + .07f), .28f, 0), wood);
            facing(w, kUp, A.at(k * kHalf, .28f, 0), B.at(k * kHalf, .28f, 0), B.at(k * (kHalf + .07f), .28f, 0), A.at(k * (kHalf + .07f), .28f, 0),
                wood * 1.15f);
            if ((int)d % 2 == 0) block(w, A.at(k * (kHalf + .11f), -.12f, 0), A.right() * .04f, kUp * .42f, A.fwd * .05f, dark);
        }
        facing(w, kUp, A.at(-kHalf, -.42f, 0), A.at(kHalf, -.42f, 0), B.at(kHalf, -.42f, 0), B.at(-kHalf, -.42f, 0), dark);
        facing(w, -kUp, A.at(-kHalf - .07f, -.5f, 0), A.at(kHalf + .07f, -.5f, 0), B.at(kHalf + .07f, -.5f, 0), B.at(-kHalf - .07f, -.5f, 0), dark);
        if (!lift)
            facing(p.of(S::Metal), kUp, A.at(-kHalf, drop ? -.30f : -.06f, 0), A.at(kHalf, drop ? -.30f : -.06f, 0),
                B.at(kHalf, drop ? -.30f : -.06f, 0), B.at(-kHalf, drop ? -.30f : -.06f, 0), drop ? hue::water * 2.6f : hue::water * 1.3f);
        else
            for (float k : { -.12f, .12f }) beam(p.of(S::Ironwork), A.at(k, -.38f, 0), B.at(k, -.38f, 0), .03f, hue::iron);    // the chain's rails
        // Trestles where it is high: two raking legs, a cap, cross braces.
        const float high = a.pos.y - .5f;
        if ((int)d % 3 == 0 && high > .75f) {
            const float foot = .012f;
            // Where another stretch of the trough runs below, the legs stand wider.
            const float rake = 1.05f + .10f * high;
            const Vec3 l = A.at(-.72f, -.5f, 0), r = A.at(.72f, -.5f, 0), fl(A.at(-rake, 0, 0).x, foot, A.at(-rake, 0, 0).z),
                       fr(A.at(rake, 0, 0).x, foot, A.at(rake, 0, 0).z);
            beam(w, l, fl, .10f, dark);
            beam(w, r, fr, .10f, dark);
            beam(w, l - A.right() * .25f, r + A.right() * .25f, .10f, dark);
            for (float y = high - 2.6f; y > 1.0f; y -= 2.6f) {
                const float u = y / high, v = std::min(1.0f, (y + 2.4f) / high);
                beam(w, lerp(fl, l, u), lerp(fr, r, u), .07f, dark);
                beam(w, lerp(fl, l, u), lerp(fr, r, v), .05f, dark);
            }
            for (const Vec3& q : { fl, fr }) {
                block(p.of(S::Stone), q + kUp * .1f, Vec3(.22f, 0, 0), kUp * .12f, Vec3(0, 0, .22f), hue::stone);
                s.out.solid(q + kUp * .9f, Vec3(.14f, .9f, .14f), Surface::Wood);
            }
        } else if (high <= .75f && (int)d % 6 == 0) {
            const Vec3 c = A.at(0, 0, 0), h2 = A.right() * (kHalf + .1f) + A.fwd * 3.0f;
            s.out.solid(Vec3(c.x, .62f, c.z) + A.fwd * 2.5f,
                Vec3(std::max(std::fabs(h2.x), kHalf + .1f), .62f, std::max(std::fabs(h2.z), kHalf + .1f)), Surface::Wood);
            for (float k : { -.6f, .6f }) block(w, Vec3(A.at(k, 0, 0).x, .24f, A.at(k, 0, 0).z), A.right() * .07f, kUp * .24f, A.fwd * .07f, dark);
        }
        // A plank walk beside the lift for whoever has to go up when it stops.
        if (lift) {
            for (float k : { 1.05f }) {
                block(w, A.at(k, -.48f, .5f), A.right() * .30f, kUp * .03f, normalize(b.pos - a.pos) * .52f, wood);
                beam(p.of(S::Ironwork), A.at(k + .30f, .5f, 0), B.at(k + .30f, .5f, 0), .02f, hue::iron);
                if ((int)d % 2 == 0) beam(p.of(S::Ironwork), A.at(k + .30f, -.45f, 0), A.at(k + .30f, .5f, 0), .02f, hue::iron);
            }
        }
        if (d > mk.lift && d < mk.splash && (int)d % 1 == 0) bulbs().push_back({ A.at(-kHalf - .12f, .32f, .5f), (uint8_t)((int)d & 3), 4 });
    }
    // The splash pool: a long basin with a lip, foam painted where it always breaks.
    const Pose land = t.at(mk.splash + 6);
    Hand h(s, s.mid, Frame(Vec3(land.pos.x, 0, land.pos.z), std::atan2(land.fwd.x, land.fwd.z)));
    for (float k : { -1.0f, 1.0f }) {
        h.wall(S::Stone, k * 2.4f, .45f, 0, .2f, .45f, 8.4f, hue::stone, Surface::Stone);
        h.wall(S::Stone, k * 1.65f, .45f, 8.6f, .75f, .45f, .2f, hue::stone, Surface::Stone);
        h.wall(S::Stone, k * 1.65f, .45f, -8.6f, .75f, .45f, .2f, hue::stone, Surface::Stone);
        h.floor(S::Metal, k > 0 ? .70f : -2.2f, -8.4f, k > 0 ? 2.2f : -.70f, 8.4f, .72f, hue::water * 1.4f);
    }
    for (int i = 0; i < 9; ++i) {
        const float z = -7.5f + 1.7f * (float)i;
        for (float k : { -1.0f, 1.0f }) h.orb(S::Moulded, k * (1.2f + .3f * (float)(i % 3)), .74f, z, .45f, .05f, .5f, hue::white * 1.1f, 3, 8);
    }
    // The station: a deck on a level with the boardwalk, and a roof of slabs with the bark on.
    Hand d(s, s.mid, Frame(Vec3(2976.0f, 0, -800.0f), 0));
    d.wall(S::Wood, 0, .6f, 2.7f, 10.5f, .6f, 2.7f, wood);
    d.floor(S::Planks, -10.5f, 0, 10.5f, 5.4f, 1.214f, hue::plank * 1.15f);
    for (float x : { -9.6f, -3.4f, 3.4f, 9.6f })
        for (float z : { .5f, 5.0f }) {
            d.pole(S::Planks, Vec3(x, 1.2f, z), Vec3(x, 4.2f, z), .15f, hue::timber * 1.5f, 7);
            d.solid(x, 2.7f, z, .14f, 1.5f, .14f);
        }
    d.gable(S::Wood, 0, 4.2f, 2.8f, 10.2f, 2.6f, 1.6f, .6f, hue::rust * .8f, S::Wood, wood);
    d.fence(-10.4f, 5.25f, -7.2f, 5.25f, 0.1f, dark, 1);
    for (float x : { -7.0f, 5.8f }) d.box(S::Wood, x, 1.7f, 5.2f, 3.2f, .04f, .06f, dark), d.solid(x, 1.7f, 5.2f, 3.2f, .5f, .06f);
    for (float x : { -10.35f, 10.35f }) d.fence(x, .1f, x, 5.2f, 2.15f, dark, 1);
    Hand sea = d.in(0, 0, -.35f, PI);
    sea.board("SAWMILL RUN", 0, 4.75f, .0f, 3.6f, .55f, hue::timber, bulbOf(0), 4);
    for (float x : { -5.0f, 5.0f }) d.globe(x, 3.7f, 2.8f, .15f, hue::warm, 200, 12);
    d.place(NyUse::Look, 6.5f, 1.2f, 3.6f, 1.2f, 0, "You will get wet. This is a fact, not a warning");
    // The mill over the top turn: the logs come out of its door before the drop.
    const Pose door = t.at(mk.drop - 8);
    Hand m(s, s.wide, Frame(Vec3(door.pos.x, 0, door.pos.z), std::atan2(door.fwd.x, door.fwd.z)));
    const float y = door.pos.y - .5f;
    for (float k : { -1.0f, 1.0f }) {
        m.box(S::Wood, k * 2.3f, y + 1.3f, 0, .08f, 1.7f, 3.4f, hue::rust);
        m.box(S::Wood, 0, y - .45f, k * 3.0f, 2.5f, .12f, .15f, dark);
        for (float z : { -3.3f, 3.3f }) {
            m.bar(S::Wood, Vec3(k * 3.3f, 0, z), Vec3(k * 2.3f, y - .3f, z), .16f, dark);
            m.solid(k * 3.3f, 1, z, .2f, 1, .2f);
            m.box(S::Wood, k * 1.65f, y + 1.3f, z, .7f, 1.7f, .06f, hue::rust);
            m.box(S::Wood, 0, y + 2.75f, z, 1.0f, .28f, .06f, hue::rust);
        }
        m.box(S::Metal, k * 2.4f, y + 1.7f, 1.2f, .03f, .45f, .4f, hue::pane);
        for (int i = 0; i < 6; ++i) m.box(S::Wood, k * 2.4f, y + 1.3f, -3.0f + 1.2f * (float)i, .03f, 1.7f, .05f, hue::rust * .7f);
    }
    m.gable(S::Metal, 0, y + 3.0f, 0, 2.4f, 3.5f, 1.4f, .35f, hue::rust * .6f, S::Wood, hue::rust);
    m.flag(0, y + 4.4f, 0, 2.6f, hue::red, 0);
    Hand face = m.in(2.42f, 0, 0, HALF_PI);
    face.board("IX SAWS NO WAITING", 0, y + 2.55f, 0, 2.7f, .3f, hue::timber, bulbOf(0), 0);
    // Pines that keep the salt off: a trunk, and three skirts of needles each; crates of logs.
    uint32_t rng = 0x10A5u;
    int stood = 0;
    for (int i = 0; i < 240 && stood < 30; ++i) {
        const Vec3 p(pick(rng, kFlume.x0 + 2, kFlume.x1 - 1), 0, pick(rng, -790.5f, -770.0f));
        bool ok = true;
        for (float q = 0; q < t.length() && ok; q += 1) {
            const Vec3 c = t.at(q).pos;
            ok = sq(c.x - p.x) + sq(c.z - p.z) > sq(c.y > 5 ? 2.9f : 2.3f);
        }
        if (!ok || (std::fabs(p.x - land.pos.x) < 11 && std::fabs(p.z - land.pos.z) < 4)) continue;
        ++stood;
        Hand q(s, s.mid, Frame(p, 0));
        const float high = pick(rng, 4.5f, 9.0f);
        q.pole(S::Planks, Vec3(0, 0, 0), Vec3(0, high * .5f, 0), .13f, hue::timber, 6);
        for (int k = 0; k < 4; ++k) {
            const float a = high * (.22f + .19f * (float)k), r = high * (.21f - .042f * (float)k);
            q.turned(S::Grass, 0, a, 0, { { r, 0 }, { r * .55f, high * .13f }, { .03f, high * .27f }, { 0, high * .27f } },
                Vec3(.16f, .34f, .17f) * pick(rng, .85f, 1.15f), 8);
        }
        q.solid(0, 1, 0, .16f, 1, .16f);
    }
    for (int i = 0; i < 3; ++i) {
        Hand q(s, s.fine, Frame(Vec3(3050.0f + 9 * (float)i, 0, -781.5f), .3f * (float)i));
        for (int k = 0; k < 6; ++k) {
            const int row = k < 3 ? 0 : k < 5 ? 1 : 2;
            q.pole(S::Wood,
                Vec3(-1.6f, .22f + .38f * (float)row,
                    (float)(k - (row == 0      ? 1
                                    : row == 1 ? 3.5f
                                               : 5)) *
                        .46f),
                Vec3(1.6f, .22f + .38f * (float)row,
                    (float)(k - (row == 0      ? 1
                                    : row == 1 ? 3.5f
                                               : 5)) *
                        .46f),
                .21f, hue::timber * 1.5f, 8);
        }
        q.solid(0, .5f, 0, 1.6f, .5f, .75f);
    }
    // A fence round, open at the station side; a viewing step by the pool where one gets wet too.
    Hand f(s, s.mid, Frame(Vec3(0, 0, 0), 0));
    for (float x = kFlume.x0; x < kFlume.x1 - 1; x += 22)
        f.fence(x, kFlume.z1 + .3f, std::min(x + 22, kFlume.x1), kFlume.z1 + .3f, 1.1f, hue::timber * 1.6f);
    f.fence(kFlume.x0, -799.6f, kFlume.x0, kFlume.z1 + .3f, 1.1f, hue::timber * 1.6f);
    f.fence(kFlume.x1, -799.6f, kFlume.x1, kFlume.z1 + .3f, 1.1f, hue::timber * 1.6f);
}
void flumeMoves(Moves& m) {
    NyPart b;
    SimpleMeshData& w = b.of(S::Wood);
    const int n = 12;
    auto rim = [n](int i) {
        const float a = PI * (float)i / (float)n;
        return Vec3(-std::cos(a) * .46f, -std::sin(a) * .34f, 0);
    };
    for (int i = 0; i < n; ++i) {    // half a hollow log with the bark on
        const Vec3 p = rim(i), q = rim(i + 1), z(0, 0, 1.45f);
        facing(w, (p + q), p - z, q - z, q + z, p + z, hue::timber * (i % 3 ? 1.5f : 1.1f));
        facing(w, -(p + q), p * .8f - z, q * .8f - z, q * .8f + z, p * .8f + z, hue::plank * 1.2f);
        for (float k : { -1.0f, 1.0f }) nymesh::tri(w, Vec3(0, 0, k), p + z * k, q + z * k, Vec3(0, .02f, k * 1.62f), hue::plank * 1.3f);
    }
    for (float x : { -.41f, .41f }) block(w, Vec3(x, .06f, 0), Vec3(.06f, 0, 0), Vec3(0, .08f, 0), Vec3(0, 0, 1.45f), hue::plank * 1.3f);
    for (int i = 0; i < 4; ++i)
        block(b.of(S::Moulded), Vec3(0, .12f, .62f - .62f * (float)i), Vec3(.30f, 0, 0), Vec3(0, .14f, .03f), Vec3(0, 0, .04f), hue::red);
    beam(b.of(S::Brushed), Vec3(-.36f, .34f, 1.18f), Vec3(.36f, .34f, 1.18f), .02f, hue::steel);
    for (float x : { -.36f, .36f }) beam(b.of(S::Brushed), Vec3(x, .1f, 1.18f), Vec3(x, .34f, 1.18f), .02f, hue::steel);
    const int log = m.add(std::move(b), 260);
    NyPart wh;    // the mill's wheel, twenty paddles
    for (int i = 0; i < 20; ++i) {
        const float a = TWO_PI * (float)i / 20, c = TWO_PI * (float)(i + 1) / 20;
        const Vec3 u(0, std::cos(a), std::sin(a)), v(0, std::cos(c), std::sin(c)), x(.45f, 0, 0);
        for (float k : { -1.0f, 1.0f }) beam(wh.of(S::Planks), u * 2.4f + x * k, v * 2.4f + x * k, .06f, hue::timber * 1.4f);
        if (i % 4 == 0)
            for (float k : { -1.0f, 1.0f }) beam(wh.of(S::Planks), x * k, u * 2.4f + x * k, .06f, hue::timber * 1.4f);
        block(wh.of(S::Planks), u * 2.25f, x, u * .22f, cross(u, Vec3(1, 0, 0)) * .025f, hue::plank);
    }
    rod(wh.of(S::Ironwork), Vec3(-.8f, 0, 0), Vec3(.8f, 0, 0), .09f, .09f, hue::iron, 8);
    const int wheel = m.add(std::move(wh), 260);
    NyPart sp;    // a clot of spray, many of which make the splash
    uint32_t rng = 77;
    for (int i = 0; i < 26; ++i)
        ball(sp.of(S::Plaster), Vec3(pick(rng, -.5f, .5f), pick(rng, -.4f, .4f), pick(rng, -.5f, .5f)), Vec3(1, 1, 1) * pick(rng, .03f, .10f),
            hue::white * 1.35f, 3, 5);
    const int spray = m.add(std::move(sp), 230);
    const Pose land = channel().at(flumeMarks().splash + 1), mill = channel().at(flumeMarks().drop - 8);
    m.piece(kFlume.mid(), 330, [=](const Now& n) {
        for (int i = 0; i < kLogs; ++i) n.put(log, logBoat(n.t, i).mat());
        n.put(wheel, nodded(Vec3(mill.pos.x, mill.pos.y + .1f, mill.pos.z) + mill.right() * -2.95f, std::atan2(mill.fwd.x, mill.fwd.z),
                         -TWO_PI * n.beat(8.0) / 8));
        const float q = splashSince(n.t);
        if (q < 2.4f)
            for (int i = 0; i < 22; ++i) {    // two wings and a curtain in front
                const float a = 2.4f * (float)i, side = i % 2 ? 1.0f : -1.0f, u = q - .03f * (float)(i % 7);
                if (u < 0) continue;
                const Vec3 v = land.right() * (side * (1.4f + 1.5f * std::fabs(std::sin(a)))) + land.fwd * (4.0f + 3.2f * std::cos(a)) +
                               kUp * (3.6f + 2.4f * std::sin(a * 1.7f));
                const Vec3 at = land.pos + v * u - kUp * (4.9f * u * u);
                if (at.y > .4f) n.put(spray, sized(turned(at, a), 1 + u, 1 + .6f * u, 1 + u));
            }
    });
}
}    // namespace nyshore
}    // namespace pm
