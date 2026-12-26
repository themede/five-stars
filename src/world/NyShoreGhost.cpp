// NyShoreGhost.cpp - Hotel Mortlake, a ride in the dark: a leaning wooden hotel outside,
// five corridors inside, and in them eleven scenes. A scene sleeps until a car comes by:
// each stands at so many metres of the way and asks ghostSince() how long ago one passed.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
const Vec3 kBone(.62f, .58f, .46f), kMould(.10f, .13f, .11f), kPaper(.20f, .07f, .10f), kOldWood(.13f, .09f, .065f);
constexpr float kInside = 4.4f;    // the ceilings of the ride
// A place beside the way: `s` metres along, `side` to the right, looking at the riders.
Frame beside(float s, float side) {
    const Pose p = corridors().at(s);
    const Vec3 at = p.at(side, 0, 0), look = p.right() * (side > 0 ? -1.0f : 1.0f);
    return Frame(Vec3(at.x, .16f, at.z), std::atan2(look.x, look.z));
}
enum Scene { Clerk, Portraits, Dinner, Bath, Piano, Spider, Kitchen, Coffin, Laundry, Lift, Bride, kScenes };
constexpr float kWhere[kScenes] = { 27, 35, 46, 57, 66, 76, 86, 96, 107, 117, 131 };
constexpr float kSide[kScenes] = { 1.6f, -1.95f, 1.75f, 1.7f, -1.65f, 1.7f, -1.7f, 1.7f, -1.9f, 1.8f, 1.7f };

void skull(NyPart& p, const Vec3& c, float r) {
    SimpleMeshData& m = p.of(S::Plaster);
    ball(m, c, Vec3(r * .82f, r, r * .95f), kBone, 7, 10);
    ball(m, c + Vec3(0, -r * .85f, r * .25f), Vec3(r * .5f, r * .42f, r * .55f), kBone * .9f, 5, 8);
    for (float x : { -.34f, .34f }) {
        ball(m, c + Vec3(r * x, -.02f * r, r * .80f), Vec3(r * .23f, r * .26f, r * .18f), hue::black, 4, 7);
        ball(p.glow, c + Vec3(r * x, -.02f * r, r * .95f), Vec3(r * .07f, r * .07f, r * .05f), Vec3(.9f, .1f, .04f), 3, 5);
    }
    for (int i = 0; i < 5; ++i)
        block(m, c + Vec3(r * (-.28f + .14f * (float)i), -r * .82f, r * .78f), Vec3(r * .05f, 0, 0), Vec3(0, r * .10f, 0), Vec3(0, 0, r * .03f),
            hue::white);
}
// Ribs, a spine and arms; the origin where the spine meets whatever hides the rest.
void bones(NyPart& p, float armsUp) {
    SimpleMeshData& m = p.of(S::Plaster);
    rod(m, Vec3(0, 0, 0), Vec3(0, .74f, 0), .035f, .03f, kBone, 6);
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 6; ++k) {
            const float a = TWO_PI * (float)k / 6, b = TWO_PI * (float)(k + 1) / 6, y = .28f + .075f * (float)i, r = .13f + .02f * (float)(i % 4);
            beam(m, Vec3(r * std::sin(a), y, .7f * r * std::cos(a)), Vec3(r * std::sin(b), y, .7f * r * std::cos(b)), .014f, kBone);
        }
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 sh(s * .20f, .62f, 0), el(s * .34f, lerpf(.30f, .78f, armsUp), .12f), ha(s * .24f, lerpf(.34f, 1.12f, armsUp), .38f);
        beam(m, Vec3(0, .64f, 0), sh, .018f, kBone);
        rod(m, sh, el, .024f, .02f, kBone, 5);
        rod(m, el, ha, .02f, .016f, kBone, 5);
        for (int f = 0; f < 4; ++f) beam(m, ha, ha + Vec3(-.03f + .02f * (float)f, .07f, .06f), .007f, kBone);
    }
    skull(p, Vec3(0, .88f, .02f), .13f);
}
void shroud(NyPart& p, float r, float high, const Vec3& c) {    // a sheet with somebody in it, or nobody
    const int n = 12;
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < n; ++i) {
            auto v = [&](int a, int b) {
                const float t = (float)b / 4, u = TWO_PI * (float)a / n;
                const float q = r * (b == 0 ? .28f : .45f + .55f * t) * (1 + (b == 4 ? .16f * std::sin(u * 4) : 0));
                return Vec3(q * std::sin(u), high * (1 - t) + (b == 4 ? .05f * std::cos(u * 5) : 0), q * std::cos(u));
            };
            cloth(p.of(S::Plaster), v(i, k), v(i + 1, k), v(i + 1, k + 1), v(i, k + 1), c);
        }
    ball(p.of(S::Plaster), Vec3(0, high, 0), Vec3(r * .34f, r * .36f, r * .34f), c, 6, 10);
    for (float x : { -.13f, .13f })
        ball(p.of(S::Moulded), Vec3(r * x, high + r * .05f, r * .31f), Vec3(r * .06f, r * .10f, r * .05f), hue::black, 4, 6);
}
}

void ghostHotel(Sheets& s) {
    const Plot& p = kGhost;
    const Track& t = corridors();
    const float w = .5f * (p.x1 - p.x0), d = p.z1 - p.z0;
    Hand h(s, s.wide, Frame(Vec3(.5f * (p.x0 + p.x1), 0, p.z1), 0));
    // The box the ride is in, dark; its two doors are where the way goes through the front.
    Shell box_;
    box_.half = w;
    box_.deep = d;
    box_.high = 5.2f;
    box_.skin = S::Wood;
    box_.out = hue::plum * .55f;
    box_.in = kPaper * .6f;
    box_.floor = kOldWood * .6f;
    box_.ambient = .08f;
    box_.muffle = .7f;
    box_.name = "Hotel Mortlake";
    const float out = 3.6f, in = 2 * w - 4.2f;
    box_.front = { { out - 1.15f, out + 1.15f, 0, 2.5f }, { in - 1.15f, in + 1.15f, 0, 2.5f } };
    shell(h, box_);
    // The front above it: a house that has slid off its own plumb line. Each floor leans the other way.
    Hand g = h;
    float lean = 0;
    for (int k = 0; k < 3; ++k) {
        const float y = 5.3f + 3.4f * (float)k, half = w - 2.5f - 4.0f * (float)k, next = lean + (k & 1 ? -.65f : .8f), z = -1.2f - 1.4f * (float)k;
        const Vec3 tone = lerp(hue::plum, hue::black, .25f * (float)k) * .8f;
        const Vec3 a = Vec3(lean - half, y, z), b = Vec3(lean + half, y, z), c = Vec3(next + half * .96f, y + 3.4f, z),
                   e = Vec3(next - half * .96f, y + 3.4f, z), back(0, 0, -7);
        facing(g.of(S::Wood), g.f.f, g.f.p(a.x, a.y, a.z), g.f.p(b.x, b.y, b.z), g.f.p(c.x, c.y, c.z), g.f.p(e.x, e.y, e.z), tone);
        facing(g.of(S::Wood), -g.f.f, g.f.p(a.x, a.y, a.z - 7), g.f.p(b.x, b.y, b.z - 7), g.f.p(c.x, c.y, c.z - 7), g.f.p(e.x, e.y, e.z - 7), tone);
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 l = q < 0 ? a : b, u = q < 0 ? e : c;
            facing(
                g.of(S::Wood), g.f.r * q, g.f.p(l.x, l.y, l.z), g.f.p(l.x, l.y, l.z - 7), g.f.p(u.x, u.y, u.z - 7), g.f.p(u.x, u.y, u.z), tone * .9f);
        }
        for (int i = 0; i < 11; ++i) {
            const float u = (float)(i + 1) / 12, y1 = y + 3.4f * u, mid = lerpf(lean, next, u);
            g.box(S::Wood, mid, y1, z + .03f, half * lerpf(1, .96f, u), .025f, .03f, tone * .55f);
        }    // clapboards
        g.box(S::Planks, next, y + 3.4f, z - 3.5f, half + .5f, .12f, 4.0f, kOldWood);
        const int n = 5 - k;
        for (int i = 0; i < n; ++i) {    // windows, none straight, some boarded, some with a light that should not be there
            const float x = lerpf(-half + 1.5f, half - 1.5f, n > 1 ? (float)i / (float)(n - 1) : .5f) + .5f * (lean + next),
                        tilt = .09f * std::sin(i * 2.7f + (float)k * 1.9f);
            Hand q = g.in(x, y + 1.75f, z + .08f);
            const Vec3 r = q.f.r * std::cos(tilt) + kUp * std::sin(tilt), u = cross(q.f.f, r) * (dot(cross(q.f.f, r), kUp) < 0 ? -1.0f : 1.0f);
            const bool lit = (i * 3 + k) % 4 != 1;
            block(lit ? q.glow() : q.of(S::Metal), q.f.o, r * .52f, u * .85f, q.f.f * .02f,
                lit ? ((i + k) & 1 ? Vec3(.20f, .55f, .16f) : Vec3(.62f, .28f, .05f)) : hue::pane);
            for (float e1 : { -1.0f, 1.0f }) {
                block(q.of(S::Wood), q.f.o + r * (.60f * e1) + q.f.f * .02f, r * .09f, u * .98f, q.f.f * .07f, hue::cream * .55f);
                block(q.of(S::Wood), q.f.o + u * (.93f * e1) + q.f.f * .02f, r * .72f, u * .08f, q.f.f * .09f, hue::cream * .55f);
            }
            block(q.of(S::Wood), q.f.o + q.f.f * .03f, r * .025f, u * .85f, q.f.f * .02f, hue::cream * .5f);
            block(q.of(S::Wood), q.f.o + q.f.f * .03f, r * .5f, u * .025f, q.f.f * .02f, hue::cream * .5f);
            if (!lit)
                for (int j = 0; j < 2; ++j)
                    block(q.of(S::Wood), q.f.o + u * (.4f - .7f * (float)j) + q.f.f * .10f, r * .75f + u * (j ? .22f : -.2f), u * .11f, q.f.f * .02f,
                        kOldWood * 1.6f);
            else if ((i + k) % 3 == 0) {
                q.orb(S::Moulded, 0, -.15f, .04f, .18f, .23f, .03f, hue::black, 5, 8);
                q.orb(S::Moulded, 0, -.62f, .04f, .36f, .28f, .03f, hue::black, 5, 8);
            }    // somebody looking down
            for (float e1 : { -1.0f, 1.0f })
                if ((i + k + (int)e1) % 3)
                    block(q.of(S::Wood), q.f.o + r * (.98f * e1) + u * (e1 * .1f), r * .28f + u * (.10f * e1), u * .82f, q.f.f * .03f,
                        hue::teal * .5f);    // a shutter by one hinge
        }
        lean = next;
    }
    g.hip(S::Metal, lean, 15.6f, -7.6f, w - 10.0f, 4.2f, 3.4f, .8f, hue::black * 1.8f);
    // A tower at the right end that leans out over the queue, with a cap like a candle snuffer.
    const Vec3 base(-w + 3.6f, 5.2f, -2.2f);
    for (int k = 0; k < 6; ++k) {
        const float u = (float)k / 6, v = (float)(k + 1) / 6;
        const Vec3 a = base + Vec3(1.4f * u * u, 11 * u, .9f * u), b = base + Vec3(1.4f * v * v, 11 * v, .9f * v);
        g.pole(S::Wood, a, b, 2.1f - .5f * u, hue::plum * (k & 1 ? .62f : .75f), 10);
        if (k % 2)
            for (float q : { -.5f, .5f })
                block(
                    g.glow(), g.f.p(a.x + q * 1.2f, a.y + .9f, a.z + 1.95f - .4f * u), g.f.r * .25f, kUp * .5f, g.f.f * .03f, Vec3(.25f, .60f, .20f));
    }
    const Vec3 cap = base + Vec3(1.4f, 11, .9f);
    g.turned(S::Metal, cap.x, cap.y, cap.z, { { 0, -.01f }, { 2.3f, 0 }, { 1.4f, 1.6f }, { .5f, 4.0f }, { .1f, 6.4f }, { 0, 6.5f } },
        hue::black * 1.8f, 10);
    g.flag(cap.x, cap.y + 6.3f, cap.z, 1.8f, hue::black * 2, 0);
    // The veranda over the cars, on bones for posts; the name hangs from one chain.
    g.box(S::Planks, 0, 3.25f, 2.6f, w, .10f, 2.6f, kOldWood);
    g.box(S::Metal, 0, 3.40f, 2.6f, w + .2f, .05f, 2.8f, hue::black * 1.6f);
    for (int i = 0; i < 7; ++i) {
        const float x = lerpf(-w + .5f, w - .5f, (float)i / 6);
        if (i == 3) continue;
        g.turned(S::Plaster, x, .0f, 5.0f,
            { { .24f, 0 }, { .17f, .16f }, { .09f, .35f }, { .075f, 2.6f }, { .17f, 2.9f }, { .13f, 3.05f }, { .2f, 3.18f } }, kBone * .8f, 8);
        g.solid(x, 1.6f, 5.0f, .1f, 1.6f, .1f);
    }
    g.wall(S::Stone, 0, .08f, 2.8f, w, .08f, 2.8f, hue::stone * .5f);
    for (float x : { -11.0f, 11.0f }) g.fence(x - 6.6f, 5.0f, x + 6.6f, 5.0f, 1.05f, hue::black * 2, 2);
    Hand sign = g.in(0, 0, 5.35f);
    sign.board("HOTEL MORTLAKE", 0, 4.45f, 0, 6.4f, .70f, hue::black * 1.6f, bulbOf(3), 3);
    sign.board("VACANCIES - ALWAYS", 4.6f, 3.0f, .0f, 1.9f, .22f, hue::black * 1.6f, bulbOf(1), 1);
    for (float x : { -12.0f, -4.0f, 4.0f, 12.0f }) g.globe(x, 2.9f, 3.0f, .12f, Vec3(.6f, 1, .5f), 90, 9);
    // The rail in the floor, all the way round, and the floor boards of the porch.
    for (float q = 0; q < t.length(); q += 1.2f) {
        const Pose a = t.at(q), b = t.at(std::min(q + 1.2f, t.length()));
        beam(s.mid.at(a.pos).of(S::Ironwork), a.pos + kUp * .015f, b.pos + kUp * .015f, .03f, hue::iron);
    }
    // Inside: the walls between the corridors, papered, with a dado, and lamps that hardly try.
    auto z = [&](int i) { return -4.6f - 4.7f * (float)i; };
    const float west = -w + 3.6f, east = w - 4.2f;
    auto partition = [&](float x0, float x1, float zz) {
        for (float a = x0; a < x1 - .1f; a += 7) {
            const float b = std::min(a + 7, x1), m = .5f * (a + b), hx = .5f * (b - a);
            Hand q(s, s.fine, h.f.to(m, 0, zz));
            q.wall(S::Paper, 0, .5f * kInside, 0, hx, .5f * kInside, .09f, kPaper);
            for (float k : { -1.0f, 1.0f }) {
                q.box(S::Planks, 0, .5f, k * .11f, hx, .5f, .02f, kOldWood);
                q.box(S::Planks, 0, 1.03f, k * .132f, hx, .035f, .04f, kOldWood * 1.5f);
                for (float x = -hx + .5f; x < hx; x += .7f) q.box(S::Paper, x, 2.7f, k * .095f, .10f, 1.5f, .006f, kPaper * 1.6f);
            }
        }
    };
    for (int i = 0; i < 4; ++i) partition(i & 1 ? west + 2.4f : west + 7.6f, i & 1 ? east - 2.3f : w - .3f, z(i) - 2.35f);
    {
        Hand q(s, s.fine, h.f.to(west + 2.35f, 0, 0));
        q.wall(S::Paper, 0, .5f * kInside, -10.6f, .09f, .5f * kInside, 10.2f, kPaper);
    }
    for (int i = 0; i < 5; ++i)
        for (float x : { -6.0f, 5.0f })
            h.lamp(x, 3.8f, z(i), i & 1 ? Vec3(.5f, 1, .45f) : i % 4 ? Vec3(1, .35f, .2f) : Vec3(.6f, .45f, 1), 26, 5.5f, true);
    // What stands still in each scene.
    auto at = [&](int k) { return Hand(s, s.fine, beside(kWhere[k], kSide[k])); };
    {
        Hand q = at(Clerk);
        q.box(S::Planks, 0, .55f, .35f, 1.6f, .55f, .30f, kOldWood * 1.5f);
        q.box(S::Planks, 0, 1.13f, .35f, 1.7f, .04f, .36f, kOldWood * 2.2f);
        for (int i = 0; i < 24; ++i) {
            const float x = -1.1f + .31f * (float)(i % 8), y = 1.55f + .36f * (float)(i / 8);
            q.box(S::Planks, x, y, -.45f, .14f, .16f, .05f, kOldWood);
            if (i % 5) q.box(S::GoldLeaf, x, y - .02f, -.38f, .025f, .07f, .01f, hue::gold);
        }
        q.turned(S::GoldLeaf, .9f, 1.17f, .4f, { { .09f, 0 }, { .08f, .05f }, { .02f, .09f }, { 0, .1f } }, hue::gold, 10);
        q.words("CHECK OUT NEVER", 0, 2.75f, -.35f, .22f, kBone);
    }
    {
        Hand q = at(Portraits);
        for (int i = 0; i < 5; ++i) {
            const float x = -3.0f + 1.5f * (float)i;
            q.box(S::Wood, x, 2.1f, .0f, .55f, .72f, .04f, hue::gold * .6f);
            q.box(S::Plaster, x, 2.1f, .05f, .46f, .62f, .01f, kMould);
            q.orb(S::Plaster, x, 1.75f, .06f, .30f, .28f, .02f, i & 1 ? hue::navy : hue::plum, 5, 9);
            q.orb(S::Plaster, x, 2.22f, .06f, .16f, .21f, .02f, kBone, 6, 9);
        }
    }
    {
        Hand q = at(Dinner);
        q.box(S::Planks, 0, .74f, 0, 2.1f, .04f, .55f, kOldWood * 1.8f);
        for (float x : { -1.8f, 1.8f }) q.box(S::Planks, x, .36f, 0, .08f, .36f, .4f, kOldWood);
        q.box(S::Plaster, 0, .785f, 0, 2.0f, .008f, .5f, kBone * .8f);
        for (int i = 0; i < 4; ++i) {
            const float x = -1.4f + .93f * (float)i;
            q.turned(S::Moulded, x, .79f, .25f, { { .15f, 0 }, { .17f, .02f }, { 0, .012f } }, hue::white, 10);
            q.box(S::Planks, x, .75f, -.75f, .22f, .75f, .04f, kOldWood * 1.4f);
        }
    }
    {
        Hand q = at(Bath);
        q.turned(S::Plaster, 0, 0, 0, { { .42f, 0 }, { .5f, .1f }, { .62f, .55f }, { .66f, .62f }, { .56f, .6f }, { .45f, .2f }, { 0, .2f } },
            hue::white, 16);
        for (int i = 0; i < 40; ++i)
            q.box(S::Stone, -1.9f + .42f * (float)(i % 10), .5f + .42f * (float)(i / 10), -.45f, .195f, .195f, .02f,
                (i % 7) ? hue::tile * .7f : Vec3(.30f, .04f, .03f));
        q.bar(S::Brushed, Vec3(-.9f, 2.4f, .5f), Vec3(.9f, 2.4f, .5f), .02f, hue::steel);
    }
    {
        Hand q = at(Piano);
        q.box(S::Wood, 0, .55f, 0, .85f, .55f, .30f, hue::black * 2);
        q.box(S::Wood, 0, 1.19f, -.12f, .85f, .09f, .18f, hue::black * 2);
        q.box(S::Wood, 0, .74f, .40f, .8f, .03f, .14f, hue::black * 2);
        for (int i = 0; i < 30; ++i)
            q.box(S::Moulded, -.75f + .0517f * (float)i, .785f, .41f, .023f, .014f, .12f, i % 7 == 2 || i % 7 == 5 ? hue::black : kBone);
        for (float x : { -.6f, .6f })
            q.turned(S::GoldLeaf, x, 1.28f, -.1f, { { .07f, 0 }, { .02f, .04f }, { .02f, .2f }, { .05f, .24f } }, hue::gold, 7);
    }
    {
        Hand q = at(Spider);
        for (int i = 0; i < 9; ++i) {
            const float a = PI * (float)i / 8;
            const Vec3 e(-1.7f * std::cos(a), 1.4f + 1.9f * std::sin(a), -.1f);
            q.bar(S::Moulded, Vec3(0, 1.9f, -.1f), e, .006f, hue::white);
            if (i < 8)
                for (int k = 1; k < 5; ++k) {
                    const float b = PI * (float)(i + 1) / 8, u = .2f * (float)k;
                    const Vec3 f(-1.7f * std::cos(b), 1.4f + 1.9f * std::sin(b), -.1f), c(0, 1.9f, -.1f);
                    q.bar(S::Moulded, lerp(c, e, u), lerp(c, f, u), .005f, hue::white);
                }
        }
    }
    {
        Hand q = at(Kitchen);
        q.box(S::Brushed, 0, .45f, 0, 1.2f, .45f, .4f, hue::steel * .5f);
        q.turned(S::Ironwork, -.5f, .9f, 0, { { .30f, 0 }, { .32f, .38f }, { .28f, .38f }, { .27f, .28f }, { 0, .28f } }, hue::iron, 12);
        q.turned(S::Metal, -.5f, 1.18f, 0, { { .26f, 0 }, { 0, .01f } }, Vec3(.14f, .40f, .06f), 12);
        q.box(S::Planks, .55f, .94f, .05f, .38f, .04f, .26f, hue::plank);
        for (int i = 0; i < 6; ++i) {
            q.bar(S::Brushed, Vec3(-1.1f + .4f * (float)i, 2.6f, -.2f), Vec3(-1.1f + .4f * (float)i, 2.1f, -.2f), .012f, hue::steel);
            q.turned(S::Metal, -1.1f + .4f * (float)i, 1.95f, -.2f, { { .05f, 0 }, { .12f, .05f }, { .13f, .15f } }, hue::rust, 8);
        }
    }
    {
        Hand q = at(Coffin);
        q.box(S::Planks, 0, .30f, 0, 1.15f, .06f, .42f, kOldWood * 1.6f);
        for (float x : { -1.1f, 1.1f }) q.box(S::Planks, x, .55f, 0, .05f, .30f, .42f, kOldWood * 1.6f);
        for (float zz : { -.4f, .4f }) q.box(S::Planks, 0, .55f, zz, 1.15f, .30f, .04f, kOldWood * 1.6f);
        q.box(S::Plaster, 0, .40f, 0, 1.05f, .05f, .34f, hue::plum);
        for (float x : { -1.5f, 1.5f }) {
            q.pole(S::Ironwork, Vec3(x, 0, .1f), Vec3(x, 1.3f, .1f), .025f, hue::iron, 6);
            q.turned(S::Plaster, x, 1.3f, .1f, { { .04f, 0 }, { .035f, .3f }, { 0, .31f } }, kBone, 7);
            q.orb(S::Plaster, x, 1.0f, .1f, .02f, .02f, .02f, kBone, 3, 4);
            block(q.glow(), q.f.p(x, 1.66f, .1f), q.f.r * .015f, kUp * .04f, q.f.f * .015f, Vec3(1, .6f, .2f));
        }
    }
    {
        Hand q = at(Laundry);
        q.bar(S::Metal, Vec3(-3, 2.6f, .3f), Vec3(3, 2.6f, .3f), .01f, kBone);
        for (int i = 0; i < 5; ++i) {
            const float x = -2.6f + 1.2f * (float)i;
            q.cloth(S::Plaster, Vec3(x, 2.6f, .3f), Vec3(x + .9f, 2.6f, .3f), Vec3(x + .85f, 1.2f - .2f * (float)(i % 2), .36f),
                Vec3(x + .05f, 1.15f, .26f), i == 3 ? Vec3(.32f, .05f, .04f) : hue::white * .8f);
        }
    }
    {
        Hand q = at(Lift);
        q.box(S::Metal, 0, 1.35f, -.35f, .85f, 1.35f, .04f, hue::black);
        for (float x : { -.95f, .95f }) q.box(S::GoldLeaf, x, 1.4f, .0f, .10f, 1.4f, .32f, hue::gold * .5f);
        q.box(S::GoldLeaf, 0, 2.95f, 0, 1.05f, .18f, .32f, hue::gold * .5f);
        q.words("13", 0, 2.84f, .34f, .22f, hue::red);
    }
    {
        Hand q = at(Bride);
        for (int i = 0; i < 6; ++i)
            q.box(S::Wood, 0, .09f + .18f * (float)i, -.3f - .0f + .28f * (float)(3 - i) * .6f, .95f, .09f, .20f,
                kOldWood * (1.4f + .15f * (float)(i & 1)));
        for (float x : { -.95f, .95f }) q.bar(S::Planks, Vec3(x, .9f, .5f), Vec3(x, 2.0f, -.7f), .05f, kOldWood * 2);
    }
}

void ghostMoves(Moves& m) {
    NyPart c;    // the car: a bath chair for two with wings
    {
        SimpleMeshData &w = c.of(S::Wood), &e = c.of(S::Metal);
        block(w, Vec3(0, .22f, .05f), Vec3(.62f, 0, 0), Vec3(0, .10f, 0), Vec3(0, 0, .75f), hue::black * 1.8f);
        block(w, Vec3(0, .48f, -.20f), Vec3(.56f, 0, 0), Vec3(0, .09f, 0), Vec3(0, 0, .28f), hue::red * .7f);
        block(w, Vec3(0, .92f, -.52f), Vec3(.60f, 0, 0), Vec3(0, .46f, 0), Vec3(0, -.04f, .05f), hue::red * .7f);
        for (float x : { -.62f, .62f }) {
            block(w, Vec3(x, .52f, .02f), Vec3(.04f, 0, 0), Vec3(0, .24f, 0), Vec3(0, 0, .60f), hue::black * 1.8f);
            lathe(e, Vec3(x, 1.35f, -.52f), { { .06f, 0 }, { .10f, .08f }, { .02f, .22f }, { 0, .23f } }, kBone, 7);
            for (float z : { -.4f, .5f }) ball(e, Vec3(x * .8f, .10f, z), Vec3(.04f, .10f, .10f), hue::iron, 5, 8);
        }
        block(w, Vec3(0, .45f, .74f), Vec3(.62f, 0, 0), Vec3(0, .24f, .03f), Vec3(0, 0, .04f), hue::plum);
        beam(e, Vec3(-.55f, .78f, .28f), Vec3(.55f, .78f, .28f), .025f, hue::steel);
        skull(c, Vec3(0, .55f, .82f), .13f);
    }
    const int car = m.add(std::move(c), 140);
    NyPart b;
    bones(b, .35f);
    const int rise = m.add(std::move(b), 45);
    NyPart b2;
    bones(b2, 1.0f);
    const int reach = m.add(std::move(b2), 45);
    NyPart g;
    shroud(g, .55f, 1.5f, hue::white * 1.05f);
    const int ghost = m.add(std::move(g), 45);
    NyPart sp;    // a spider with a lady's shoes
    ball(sp.of(S::Moulded), Vec3(0, 0, -.25f), Vec3(.34f, .30f, .42f), hue::black * 1.6f, 7, 11);
    ball(sp.of(S::Moulded), Vec3(0, -.02f, .24f), Vec3(.20f, .18f, .20f), hue::black * 1.6f, 6, 9);
    for (int i = 0; i < 8; ++i) {
        const float s = i & 1 ? 1.0f : -1.0f, a = .5f + .45f * (float)(i / 2);
        const Vec3 k(s * std::sin(a) * .62f, .38f, .55f * std::cos(a)), e(s * std::sin(a) * 1.05f, -.42f, .95f * std::cos(a));
        beam(sp.of(S::Moulded), Vec3(0, 0, .1f), k, .028f, hue::black * 1.6f);
        beam(sp.of(S::Moulded), k, e, .02f, hue::black * 1.6f);
        ball(sp.of(S::Moulded), e, Vec3(.05f, .03f, .08f), hue::red, 3, 5);
    }
    for (float x : { -.08f, 0.0f, .08f }) ball(sp.glow, Vec3(x, .06f, .41f), Vec3(.028f, .028f, .02f), Vec3(.9f, .1f, .04f), 3, 5);
    const int spider = m.add(std::move(sp), 45);
    NyPart ck;
    block(ck.of(S::Brushed), Vec3(0, .32f, 0), Vec3(.02f, 0, 0), Vec3(0, .11f, 0), Vec3(0, 0, .17f), hue::steel * 1.3f);
    beam(ck.of(S::Planks), Vec3(0, 0, -.12f), Vec3(0, .26f, -.12f), .022f, kOldWood * 2);
    const int cleaver = m.add(std::move(ck), 40);
    NyPart ld;
    block(ld.of(S::Planks), Vec3(0, 0, .42f), Vec3(1.18f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, .46f), kOldWood * 1.9f);
    block(ld.of(S::GoldLeaf), Vec3(0, .05f, .42f), Vec3(.07f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .28f), hue::gold);
    block(ld.of(S::GoldLeaf), Vec3(.2f, .05f, .42f), Vec3(.22f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .06f), hue::gold);
    const int lid = m.add(std::move(ld), 45);
    NyPart ca;
    rod(ca.of(S::Plaster), Vec3(0, 0, 0), Vec3(0, .22f, 0), .022f, .02f, kBone, 6);
    ball(ca.glow, Vec3(0, .27f, 0), Vec3(.018f, .045f, .018f), Vec3(1, .6f, .2f), 4, 6);
    const int candle = m.add(std::move(ca), 45);
    NyPart cu;
    for (int i = 0; i < 8; ++i)
        cloth(cu.of(S::Plaster), Vec3(-.9f + .14f * (float)i, 2.4f, i & 1 ? .05f : -.05f), Vec3(-.76f + .14f * (float)i, 2.4f, i & 1 ? -.05f : .05f),
            Vec3(-.76f + .14f * (float)i, .5f, i & 1 ? -.05f : .05f), Vec3(-.9f + .14f * (float)i, .5f, i & 1 ? .05f : -.05f), hue::mint * .8f);
    const int curtain = m.add(std::move(cu), 45);
    NyPart dr;
    block(dr.of(S::GoldLeaf), Vec3(0, 1.3f, 0), Vec3(.42f, 0, 0), Vec3(0, 1.28f, 0), Vec3(0, 0, .02f), hue::gold * .35f);
    for (int i = 0; i < 5; ++i)
        block(dr.of(S::GoldLeaf), Vec3(-.3f + .15f * (float)i, 1.3f, .03f), Vec3(.012f, 0, 0), Vec3(0, 1.2f, 0), Vec3(0, 0, .012f), hue::gold);
    const int door = m.add(std::move(dr), 45);
    NyPart ey;
    ball(ey.of(S::Moulded), Vec3(), Vec3(.03f, .022f, .02f), hue::white, 4, 6);
    ball(ey.of(S::Moulded), Vec3(0, 0, .017f), Vec3(.013f, .013f, .008f), hue::black, 3, 5);
    const int eye = m.add(std::move(ey), 30);
    NyPart bat;
    for (float f : { 1.0f, -1.0f })
        for (float x : { -1.0f, 1.0f }) {
            tri(bat.of(S::Moulded), Vec3(0, f, 0), Vec3(0, 0, .12f), Vec3(x * .5f, .1f, .06f), Vec3(x * .22f, 0, -.16f), hue::black * 1.5f);
        }
    ball(bat.of(S::Moulded), Vec3(), Vec3(.05f, .06f, .12f), hue::black * 1.5f, 4, 6);
    const int wing = m.add(std::move(bat), 160);

    m.piece(kGhost.mid(), 170, [=](const Now& n) {
        for (int i = 0; i < kGhostCars; ++i) n.put(car, ghostCar(n.t, i).mat());
        for (int i = 0; i < 7; ++i) {    // bats round the tower, one always the other way
            const float a = (i == 3 ? -1.0f : 1.0f) * TWO_PI * n.beat(6.0 + i) / (float)(6 + i), r = 3.4f + .5f * (float)(i % 3);
            n.put(wing, rolled(kGhost.mid() + Vec3(-14.4f + r * std::sin(a), 13.5f + .8f * (float)(i % 4) + .4f * n.wave(1.7, (float)i),
                                                  11.5f + r * std::cos(a)),
                            a + (i == 3 ? -HALF_PI : HALF_PI), .5f * n.wave(.45, (float)i)));
        }
    });
    m.piece(kGhost.mid(), 48, [=](const Now& n) {
        auto wake = [&](int k, float lead, float up, float stay, float down) {    // 0 asleep .. 1 out: starts `lead` metres before the car is level
            const float t = ghostSince(n.t, kWhere[k] - lead);
            return t < up ? smoothstep01(t / up) : t < up + stay ? 1.0f : 1 - smoothstep01((t - up - stay) / down);
        };
        auto put = [&](int k, int model, float x, float y, float z, float yaw, float pitch = 0, float roll = 0) {
            const Frame f = beside(kWhere[k], kSide[k]);
            n.put(model, pose(f.p(x, y, z), f.yaw() + yaw, pitch, roll));
        };
        const float shake = n.wave(.21);
        {
            const float u = wake(Clerk, 2.2f, .35f, 2.2f, 1.5f);
            put(Clerk, rise, 0, .25f + .82f * u, -.02f, .12f * shake * u, -.25f * u);
        }
        for (int i = 0; i < 5; ++i)
            for (float x : { -.06f, .06f }) {
                const Frame f = beside(kWhere[Portraits], kSide[Portraits]);
                const float since = ghostSince(n.t, kWhere[Portraits] - 6), at = since * 1.55f - 6, X = -3.0f + 1.5f * (float)i;
                n.put(eye, pose(f.p(X + x, 2.25f, .085f), f.yaw() + clampf(std::atan2(-at - X, 1.9f), -.7f, .7f), -.1f));
            }
        for (int i = 0; i < 4; ++i) {
            const float u = wake(Dinner, 3.0f, 1.2f, 3.0f, 2.0f);
            put(Dinner, candle, -1.4f + .93f * (float)i, .80f + u * (.55f + .16f * n.wave(1.9, 1.6f * (float)i)), .02f, 0, 0,
                .2f * u * n.wave(1.3, (float)i));
            if (i & 1) put(Dinner, rise, -1.4f + .93f * (float)i, .55f, -.50f, .5f * n.wave(2.6, (float)i) * u, -.2f * u);
        }
        {
            const float u = wake(Bath, 1.6f, .25f, 1.6f, 1.2f);
            put(Bath, reach, 0, .15f + .75f * u, 0, 0, -.2f * u);
            put(Bath, curtain, 1.0f * u, 0, .5f, 0);
        }
        {
            const float u = wake(Piano, 5, .8f, 4, 1);
            put(Piano, rise, 0, .55f + .05f * shake * u, .80f, PI + .25f * n.wave(1.1) * u, -.25f + .12f * n.wave(.6) * u);
        }
        {
            const float u = wake(Spider, 2.0f, .55f, 1.2f, 2.4f);
            put(Spider, spider, 0, 3.6f - 1.75f * u, .1f + .75f * u, .1f * shake * u, -.35f);
        }
        {
            const float u = wake(Kitchen, 2.4f, .4f, 2.6f, 1.2f), chop = std::fabs(n.wave(.9));
            put(Kitchen, rise, .55f, .70f, -.35f, .1f * shake * u, -.15f * u);
            put(Kitchen, cleaver, .55f, 1.0f + .75f * u * chop, .10f, HALF_PI, .7f * u * chop);
        }
        {
            const float u = wake(Coffin, 2.6f, .9f, 1.8f, 1.6f);
            put(Coffin, lid, 0, .88f, -.42f, 0, 1.25f * u);
            put(Coffin, reach, .1f, .28f + .62f * u, -.05f, 0, -.35f * u);
        }
        {
            const float u = ghostSince(n.t, kWhere[Laundry] - 3);
            if (u < 3.6f) put(Laundry, ghost, -3 + 1.7f * u, .5f + .15f * n.wave(1.4), .55f, HALF_PI * .8f, 0, .12f * n.wave(1.1));
        }
        {
            const float u = wake(Lift, 2.2f, .5f, 2.0f, 1.0f);
            for (float x : { -1.0f, 1.0f }) put(Lift, door, x * (.42f + .40f * u), .05f, -.1f - .02f * x, 0);
            put(Lift, reach, 0, .72f, -.25f + .55f * u, .15f * shake * u, -.15f * u);
        }
        {
            const float u = wake(Bride, 3.4f, 2.0f, 1.2f, 1.6f);
            put(Bride, ghost, 0, 1.15f - .75f * u, -.45f + 1.0f * u, .1f * n.wave(2.2));
        }
    });
}
}    // namespace nyshore
}    // namespace pm
