// NyShoreSea.cpp - the aquarium: a white hall like a ship's bridge, eight tanks and a
// glass tunnel in it, a pool of rays to touch, and outside at its west end the seals.
//
// A tank is a box cut into the wall, its back painted with deep water that glows; the
// fish are in aquariumMoves, where every one follows its own closed line for ever.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
constexpr float kHallX0 = 2884.0f, kHallHigh = 6.4f;
const Vec3 kSeals(2867.5f, 0, -770.0f);    // the middle of their pool
constexpr float kPoolX = 11.5f, kPoolZ = 15.5f, kSealWater = 1.05f;
struct Tank {
    float x, z, yaw, half, deep, low, high;
    int kind;
    const char* name;
    const char* note;
};
// The glass's middle at the floor, the way it looks, and how much water is behind it.
const Tank kTank[] = {
    { 2893.0f, -793.4f, 0, 4.2f, 2.4f, .7f, 3.6f, 0, "THE WRECK", "Bass and porgy round a barge that sank with onions" },
    { 2904.0f, -793.4f, 0, 4.6f, 2.4f, .5f, 3.9f, 1, "OPEN WATER", "Sand tigers. They look angry; they are only thinking" },
    { 2915.0f, -793.4f, 0, 4.2f, 2.4f, .7f, 3.6f, 2, "WARM REEF", "Colours the harbour has never seen" },
    { 2926.0f, -793.4f, 0, 4.2f, 2.4f, .7f, 3.6f, 3, "KELP WOOD", "Forty feet of weed and what hides in it" },
    { 2893.0f, -746.6f, PI, 3.8f, 2.4f, .9f, 3.1f, 4, "HARBOUR MUD", "What lives under the ferry pier" },
    { 2926.0f, -746.6f, PI, 4.2f, 2.4f, .7f, 3.4f, 5, "THE DARK", "Jellies drift through, lit from below" },
};
constexpr int kTanks = (int)(sizeof(kTank) / sizeof(kTank[0]));
Frame glassOf(const Tank& t) { return Frame(Vec3(t.x, 0, t.z), t.yaw); }
const Vec3 kSea[6] = { Vec3(.05f, .24f, .30f), Vec3(.03f, .16f, .34f), Vec3(.06f, .40f, .50f), Vec3(.05f, .28f, .16f), Vec3(.14f, .17f, .10f),
    Vec3(.03f, .03f, .12f) };

void rockery(Hand& h, uint32_t& rng, float half, float deep, float low, int kind) {
    const Vec3 base = kind == 2 ? hue::pink * .7f : kind == 4 ? hue::timber * .8f : hue::stone * .55f;
    for (int i = 0; i < 16; ++i)
        crag(h.of(S::Stone), h.f.p(pick(rng, -half + .4f, half - .4f), low, pick(rng, -deep + .3f, -.6f)),
            Vec3(pick(rng, .25f, .8f), pick(rng, .15f, .9f), pick(rng, .2f, .5f)), 100u + (uint32_t)dice(rng, 9999), base * pick(rng, .7f, 1.2f), 7);
    if (kind == 2)
        for (int i = 0; i < 30; ++i) {    // corals: fans, brains, fingers
            const float x = pick(rng, -half + .4f, half - .4f), z = pick(rng, -deep + .4f, -.4f), y = low + pick(rng, .1f, .8f);
            const Vec3 c = paintOf(dice(rng, 10));
            if (i % 3 == 0) h.orb(S::Plaster, x, y, z, .22f, .18f, .2f, c, 5, 9);
            else
                for (int k = 0; k < 5; ++k) {
                    const float a = -.7f + .35f * (float)k;
                    h.bar(S::Plaster, Vec3(x, y - .1f, z), Vec3(x + .35f * std::sin(a), y + .4f * std::cos(a), z + .05f * (float)(k & 1)), .025f, c);
                }
        }
    if (kind == 0) {
        Hand b = h.in(.6f, low + .15f, -1.3f, .35f);
        for (int i = 0; i < 9; ++i)
            for (float k : { -1.0f, 1.0f })
                b.bar(S::Planks, Vec3(-1.8f + .45f * (float)i, 0, 0), Vec3(-1.8f + .45f * (float)i, .95f, k * .55f), .035f, hue::timber);
        for (float k : { -1.0f, 1.0f })
            for (int i = 0; i < 3; ++i)
                b.box(S::Wood, -.3f * (float)i, .3f + .25f * (float)i, k * (.25f + .15f * (float)i), 1.6f - .2f * (float)i, .09f, .02f,
                    hue::timber * 1.3f);
        for (int i = 0; i < 7; ++i)
            b.orb(S::Plaster, 2.3f - .25f * (float)(i % 4), .1f + .06f * (float)(i / 4), .7f + .1f * (float)(i % 3), .09f, .08f, .09f, hue::cream, 4,
                7);
    }
    if (kind == 4) {
        for (int i = 0; i < 4; ++i)
            h.pole(S::Wood, Vec3(-half + 1.0f + 2.0f * (float)i, low - .1f, -1.5f), Vec3(-half + 1.1f + 2.0f * (float)i, low + 3.0f, -1.45f), .16f,
                hue::timber * .8f, 8);
        h.turned(S::Metal, .8f, low, -.8f, { { .32f, 0 }, { .38f, .2f }, { .38f, .28f }, { .26f, .32f }, { .24f, .1f }, { 0, .1f } },
            hue::black * 1.8f, 12);
    }
}
}
void aquarium(Sheets& s) {
    uint32_t rng = 0xF15Bu;
    const Plot& p = kAquarium;
    // The hall: front to the park (north), a second door to the boardwalk side at its east end.
    Hand h(s, s.wide, Frame(Vec3(.5f * (kHallX0 + p.x1), 0, p.z1), 0));
    const float w = .5f * (p.x1 - kHallX0), d = p.z1 - p.z0;
    Shell b;
    b.half = w;
    b.deep = d;
    b.high = kHallHigh;
    b.thick = .3f;
    b.skin = S::Plaster;
    b.out = hue::white;
    b.in = hue::navy * 1.6f;
    b.floor = hue::navy * 3;
    b.ambient = .16f;
    b.muffle = .6f;
    b.name = "The Aquarium";
    b.front = { { w - 2.2f, w + 2.2f, 0, 3.0f } };
    b.left = { { 21, 24, 0, 2.8f } };    // to the seals' terrace... (-half is the west)
    shell(h, b);
    // Outside: round corners, portholes in a row, a wave of blue tile, and a mast with a fish for a vane.
    for (int i = 0; i < 10; ++i) {
        const float x = -w + 2.4f + (2 * w - 4.8f) * (float)i / 9;
        if (std::fabs(x) < 3.2f) continue;
        for (float y : { 3.2f }) {
            h.pole(S::Metal, Vec3(x, y, .0f), Vec3(x, y, .14f), .78f, hue::teal, 18);
            h.pole(S::Metal, Vec3(x, y, .10f), Vec3(x, y, .17f), .60f, hue::pane, 16);
        }
    }
    for (int side = 0; side < 2; ++side) {
        Hand q = side ? h.in(0, 0, -d, PI) : h;
        for (int i = 0; i < 50; ++i) {
            const float x0 = lerpf(-w, w, (float)i / 50), x1 = lerpf(-w, w, (float)(i + 1) / 50);
            if (!side && x1 > -2.3f && x0 < 2.3f) continue;
            const float a = .9f + .35f * std::sin(x0 * .8f), c = .9f + .35f * std::sin(x1 * .8f);
            facing(q.of(S::Stone), q.f.f, q.f.p(x0, 0, .03f), q.f.p(x1, 0, .03f), q.f.p(x1, c, .03f), q.f.p(x0, a, .03f), hue::blue * 1.3f);
            facing(q.of(S::Stone), q.f.f, q.f.p(x0, a, .03f), q.f.p(x1, c, .03f), q.f.p(x1, c + .28f, .03f), q.f.p(x0, a + .28f, .03f), hue::sky);
        }
        for (float y : { 4.7f, 5.1f }) q.box(S::Metal, 0, y, .05f, w, .05f, .06f, hue::teal);
    }
    Hand sea = h.in(0, 0, -d, PI);
    sea.board("AQUARIUM", 0, 7.5f, .1f, 6.5f, .95f, hue::navy, bulbOf(2), 2);
    h.board("AQUARIUM", 0, 7.5f, .1f, 6.5f, .95f, hue::navy, bulbOf(2), 2);
    for (float x : { -5.0f, 5.0f })
        for (float z : { -.3f, -d + .3f }) h.bar(S::Brushed, Vec3(x, kHallHigh, z), Vec3(x, 7.0f, z), .06f, hue::steel);
    h.box(S::Moulded, 0, 3.25f, 1.1f, 3.4f, .12f, 1.2f, hue::teal);
    for (float x : { -3.0f, 3.0f }) {
        h.pole(S::Brushed, Vec3(x, 0, 2.0f), Vec3(x, 3.2f, 2.0f), .06f, hue::steel, 8);
        h.solid(x, 1.6f, 2.0f, .06f, 1.6f, .06f, Surface::Metal);
    }
    h.lamp(0, 3.0f, 1.2f, hue::cool, 260, 12);
    h.box(S::Moulded, 10, 7.4f, -20, 4.5f, 1.1f, 6.5f, hue::white);
    for (int i = 0; i < 6; ++i) h.box(S::Metal, 14.52f, 7.5f, -25.2f + 2.1f * (float)i, .03f, .5f, .85f, hue::pane);
    h.pole(S::Metal, Vec3(10, 8.5f, -20), Vec3(10, 16, -20), .10f, hue::white, 8);
    h.orb(S::GoldLeaf, 10, 15.0f, -19.0f, .12f, .55f, 1.5f, hue::gold, 7, 14);
    nymesh::tri(h.of(S::GoldLeaf), h.f.r, h.f.p(10.04f, 15, -20.3f), h.f.p(10.04f, 15.8f, -21.2f), h.f.p(10.04f, 14.2f, -21.2f), hue::gold);
    nymesh::tri(h.of(S::GoldLeaf), -h.f.r, h.f.p(9.96f, 15, -20.3f), h.f.p(9.96f, 15.8f, -21.2f), h.f.p(9.96f, 14.2f, -21.2f), hue::gold);
    // The tanks, let into a thick wall that runs in front of the real one.
    for (int i = 0; i < kTanks; ++i) {
        const Tank& t = kTank[i];
        Hand q(s, s.fine, glassOf(t).to(0, 0, t.deep));    // z: 0 at the glass, back to -deep
        const float hi = t.low + t.high;
        q.sheet(S::Plaster, -t.half, t.low, t.half, hi, -t.deep + .03f, kSea[t.kind]);
        block(q.glow(), q.f.p(0, .5f * (t.low + hi), -t.deep + .04f), q.f.r * t.half, kUp * (.5f * t.high), q.f.f * .008f, kSea[t.kind] * .8f);
        for (float k : { -1.0f, 1.0f })
            facing(q.glow(), q.f.r * -k, q.f.p(k * t.half, t.low, -t.deep), q.f.p(k * t.half, t.low, -.085f), q.f.p(k * t.half, hi, -.085f),
                q.f.p(k * t.half, hi, -t.deep), kSea[t.kind] * .42f);
        facing(q.glow(), -kUp, q.f.p(-t.half, hi, -t.deep), q.f.p(t.half, hi, -t.deep), q.f.p(t.half, hi, -.085f), q.f.p(-t.half, hi, -.085f),
            kSea[t.kind] * 1.7f + Vec3(.05f, .06f, .06f));
        q.floor(S::Plaster, -t.half, -t.deep, t.half, -.05f, t.low + .02f, t.kind == 4 ? hue::timber : t.kind == 5 ? hue::navy : hue::sand);
        rockery(q, rng, t.half, t.deep, t.low, t.kind);
        // Frame, sill to lean on, label under a small light.
        for (float k : { -1.0f, 1.0f }) {
            q.box(S::Metal, k * (t.half + .11f), .5f * (t.low + hi), .02f, .11f, .5f * t.high + .2f, .10f, hue::teal * .6f);
        }
        for (float y : { t.low - .10f, hi + .10f }) q.box(S::Metal, 0, y, .02f, t.half, .10f, .10f, hue::teal * .6f);
        q.box(S::Stone, 0, .5f * (t.low - .2f), -.05f, t.half + .2f, .5f * (t.low - .2f), .15f, hue::navy * 2.4f);
        q.solid(0, .5f * hi, -.10f, t.half + .22f, .5f * hi, .16f);
        for (float k : { -1.0f, 1.0f })
            q.box(S::Plaster, k * (t.half + .65f), .5f * kHallHigh - .2f, -.6f * t.deep, .43f, .5f * kHallHigh - .2f, .6f * t.deep, hue::navy * 1.8f),
                q.solid(k * (t.half + .65f), 1.5f, -.6f * t.deep, .43f, 1.5f, .6f * t.deep);
        q.box(S::Plaster, 0, .5f * (hi + .2f + kHallHigh - .43f), -.05f, t.half + .22f, .5f * (kHallHigh - .63f - hi), .06f, hue::navy * 1.8f);
        q.neon(t.name, 0, hi + .38f, .06f, .34f, bulbOf(2));
        q.box(S::Metal, 0, t.low - .42f, .16f, .8f, .16f, .02f, hue::cream);
        q.words("DO NOT TAP", 0, t.low - .48f, .19f, .13f, hue::navy);
        q.lamp(0, hi - .3f, .9f, lerp(hue::cool, kSea[t.kind] * 2.5f, .5f), t.kind == 5 ? 40.0f : 95.0f, 7.5f, true, 75);
        q.place(NyUse::Look, 0, 0, 1.3f, 1.6f, PI, t.note);
    }
    // The tunnel: an arch of water one walks through, down the middle of the hall, ribs of steel.
    Hand t(s, s.fine, Frame(Vec3(2909.0f, 0, -770.0f), 0));
    const float len = 10.0f, r0 = 1.8f, r1 = 3.1f;
    const int ribs = 10, n = 14;
    auto arch = [&](float u, float r) { return Vec3(-std::cos(u) * r, .35f + std::sin(u) * r * 1.12f, 0); };
    for (int k = 0; k < ribs; ++k)
        for (int i = 0; i < n; ++i) {
            const float a = PI * (float)i / n, c = PI * (float)(i + 1) / n, z0 = -len + 2 * len * (float)k / ribs, z1 = z0 + 2 * len / ribs;
            const Vec3 p0 = arch(a, r1), p1 = arch(c, r1);
            facing(t.glow(), t.f.d(-(p0.x + p1.x), -(p0.y + p1.y), 0), t.f.p(p0.x, p0.y, z0), t.f.p(p1.x, p1.y, z0), t.f.p(p1.x, p1.y, z1),
                t.f.p(p0.x, p0.y, z1), kSea[1] * (.55f + .5f * std::sin(a)));
            facing(t.of(S::Plaster), t.f.d(p0.x + p1.x, p0.y + p1.y, 0), t.f.p(p0.x * 1.03f, p0.y * 1.03f, z0), t.f.p(p1.x * 1.03f, p1.y * 1.03f, z0),
                t.f.p(p1.x * 1.03f, p1.y * 1.03f, z1), t.f.p(p0.x * 1.03f, p0.y * 1.03f, z1), hue::navy * 2.2f);
            const Vec3 q0 = arch(a, r0), q1 = arch(c, r0);
            t.bar(S::Brushed, Vec3(q0.x, q0.y, z0), Vec3(q1.x, q1.y, z0), .04f, hue::steel);
            if (k == 0 || k == ribs - 1) {
                const float z = k ? len : -len;
                facing(t.of(S::Metal), t.f.f * (k ? 1.0f : -1.0f), t.f.p(q0.x, q0.y, z), t.f.p(q1.x, q1.y, z), t.f.p(p1.x * 1.03f, p1.y * 1.03f, z),
                    t.f.p(p0.x * 1.03f, p0.y * 1.03f, z), hue::teal * .7f);
            }
        }
    for (float k : { -1.0f, 1.0f }) {
        t.box(S::Stone, k * (r0 - .02f), .20f, 0, .10f, .20f, len, hue::stone * .5f);
        t.solid(k * 2.45f, 1.5f, 0, .65f, 1.5f, len, Surface::Stone);
        for (int i = 0; i < 12; ++i)
            crag(t.of(S::Stone), t.f.p(k * 2.45f, .3f, -9.2f + 1.65f * (float)i), Vec3(.45f, pick(rng, .3f, .7f), .7f),
                31u * (uint32_t)i + (k > 0 ? 7u : 3u), hue::stone * .4f, 6);
    }
    for (int i = 0; i < 3; ++i) t.lamp(0, 2.1f, -6.5f + 6.5f * (float)i, hue::cool, 45, 6, true, 80);
    for (float z : { len + .06f, -len - .06f }) {
        Hand q = t.in(0, 0, z, z > 0 ? 0 : PI);
        q.neon("SHARK TUNNEL", 0, 4.1f, .05f, .36f, bulbOf(2));
    }
    // The touch pool, knee high, with a step for the small; and a round tank of jellies by the door.
    Hand k(s, s.fine, Frame(Vec3(2892.0f, 0, -770.0f), 0));
    k.turned(S::Stone, 0, 0, 0, { { 2.6f, 0 }, { 2.6f, .62f }, { 2.45f, .70f }, { 2.2f, .70f }, { 2.2f, .45f } }, hue::teal, 28);
    k.turned(S::Plaster, 0, 0, 0, { { 2.25f, .30f }, { 0, .301f } }, hue::sand, 24);
    k.turned(S::Stone, 0, 0, 0, { { 3.0f, 0 }, { 3.0f, .16f }, { 2.6f, .161f } }, hue::stone, 28);
    for (int i = 0; i < 5; ++i) k.solid(0, .35f, -2.0f + 1.0f * (float)i, i == 0 || i == 4 ? 1.6f : 2.45f, .35f, .5f, Surface::Stone);
    for (int i = 0; i < 24; ++i) {
        const float a = pick(rng, 0, TWO_PI), r = pick(rng, .3f, 2.0f);
        if (i % 3) k.orb(S::Stone, r * std::sin(a), .33f, r * std::cos(a), .10f, .05f, .08f, hue::stone * pick(rng, .6f, 1.2f), 3, 6);
        else
            for (int j = 0; j < 5; ++j) {
                const float q = a + 1.257f * (float)j;
                k.bar(S::Plaster, Vec3(r * std::sin(a), .34f, r * std::cos(a)),
                    Vec3(r * std::sin(a) + .13f * std::sin(q), .335f, r * std::cos(a) + .13f * std::cos(q)), .02f, hue::orange);
            }
    }
    k.lamp(0, 3.6f, 0, hue::cool, 120, 7, true);
    k.place(NyUse::Look, 0, 0, 3.5f, 1.4f, PI, "Two fingers, flat, and wait for the ray");
    for (float x : { 2887.2f, 2931.0f })
        for (float z : { -762.0f, -778.0f }) {
            const Vec3 at(x, 0, z);
            bench(s.out, s.fine.at(at), at, x < 2900 ? HALF_PI : -HALF_PI, hue::plank, hue::iron);
        }
    // A whale's bones over it all, hung from the roof, longer than the tunnel.
    Hand y(s, s.fine, Frame(Vec3(2909.0f, 5.35f, -770.0f), HALF_PI));
    for (int i = 0; i < 26; ++i) {
        const float z = 9.0f - .72f * (float)i, r = .85f * std::sin(PI * clampf((float)(i - 5) / 13.0f, 0, 1));
        y.orb(S::Plaster, 0, .10f * std::sin(i * .24f), z, .13f, .14f, .22f, hue::cream, 4, 7);
        if (r > .15f)
            for (float q : { -1.0f, 1.0f }) {
                y.bar(S::Plaster, Vec3(0, .05f, z), Vec3(q * r, -.15f - .1f * r, z - .1f), .035f, hue::cream);
                y.bar(S::Plaster, Vec3(q * r, -.15f - .1f * r, z - .1f), Vec3(q * r * .7f, -.80f * r - .1f, z - .25f), .03f, hue::cream);
            }
    }
    for (float q : { -1.0f, 1.0f }) {
        y.bar(S::Plaster, Vec3(q * .15f, 0, 9.0f), Vec3(q * .62f, -.1f, 11.0f), .10f, hue::cream);
        y.bar(S::Plaster, Vec3(q * .62f, -.1f, 11.0f), Vec3(0, -.05f, 13.6f), .09f, hue::cream);
    }

    // ---- the seals: a pool behind a low wall, rocks, a haul-out, benches in three rows ----
    Hand o(s, s.mid, Frame(kSeals, 0));
    o.floor(S::Metal, -kPoolX + .3f, -kPoolZ + .3f, kPoolX - .3f, kPoolZ - .3f, kSealWater, hue::water * 1.4f);
    for (float q : { -1.0f, 1.0f }) {
        o.wall(S::Stone, q * kPoolX, .7f, 0, .3f, .7f, kPoolZ + .3f, hue::stone, Surface::Stone);
        o.wall(S::Stone, 0, .7f, q * kPoolZ, kPoolX - .3f, .7f, .3f, hue::stone, Surface::Stone);
        o.box(S::Stone, q * kPoolX, 1.44f, 0, .38f, .05f, kPoolZ + .4f, hue::teal);
        o.box(S::Stone, 0, 1.44f, q * kPoolZ, kPoolX - .38f, .05f, .38f, hue::teal);
    }
    for (int i = 0; i < 11; ++i) {
        const float a = .57f * (float)i;
        crag(o.of(S::Stone), o.f.p(3.0f * std::sin(a), .2f, -2 + 3.4f * std::cos(a)),
            Vec3(pick(rng, 1.1f, 1.9f), pick(rng, 1.0f, 2.3f), pick(rng, 1.1f, 1.9f)), 500u + (uint32_t)i, hue::stone * pick(rng, .75f, 1.0f), 9);
    }
    crag(o.of(S::Stone), o.f.p(0, .2f, -2), Vec3(2.8f, 3.4f, 2.6f), 611u, hue::stone * .9f, 11);
    for (float x : { -1.4f, 0.0f, 1.4f }) o.wall(S::Planks, x, .5f * kSealWater + .12f, 9.0f, .68f, .5f * kSealWater + .12f, 1.8f, hue::plank);
    o.board("FEEDING AT 11 - 2 - 5", 0, 2.7f, kPoolZ + .1f, 2.8f, .32f, hue::navy, bulbOf(0), 2);
    for (float x : { -2.4f, 2.4f }) o.bar(S::Brushed, Vec3(x, 1.4f, kPoolZ), Vec3(x, 2.5f, kPoolZ), .04f, hue::steel);
    for (int i = 0; i < 5; ++i) {
        const Vec3 at = kSeals + Vec3(-9.5f + 4.6f * (float)i, 0, kPoolZ + 5.5f);
        bench(s.out, s.fine.at(at), at, PI, hue::plank, hue::teal * .5f);
    }
    for (float x : { -9.0f, 9.0f }) {
        o.pole(S::Metal, Vec3(x, 1.4f, -kPoolZ), Vec3(x, 5.5f, -kPoolZ), .06f, hue::white, 7);
        o.globe(x, 5.5f, -kPoolZ + .1f, .2f, hue::cool, 240, 17);
    }
    o.place(NyUse::Look, 0, 0, kPoolZ + 1.4f, 2.2f, PI, "Harbour seals: Bosun, Pickle, Duchess and Ferry");
}

void aquariumMoves(Moves& m) {
    // A fish: body, tail and fins; the tail's swing is the turning of the whole about its nose, small and quick.
    auto fish = [&](const Vec3& c, const Vec3& c2, float len, float high, float thick, bool shark, float range) {
        NyPart p;
        SimpleMeshData& b = p.of(S::Plaster);
        ball(b, Vec3(0, 0, 0), Vec3(thick, high, len * .5f), c, 5, 8);
        ball(b, Vec3(0, -high * .25f, .02f), Vec3(thick * .9f, high * .78f, len * .46f), c2, 4, 8);
        for (float f : { 1.0f, -1.0f }) {
            const Vec3 o(f, 0, 0);
            const float z = -len * .44f;
            tri(b, o, Vec3(0, 0, z), Vec3(0, high * (shark ? 1.7f : 1.0f), z - len * .26f), Vec3(0, 0, z - len * .12f), c);
            tri(b, o, Vec3(0, 0, z), Vec3(0, -high * (shark ? 1.0f : .9f), z - len * .22f), Vec3(0, 0, z - len * .12f), c);
            tri(b, o, Vec3(0, high * .8f, len * .12f), Vec3(0, high * (shark ? 2.0f : 1.5f), -len * .06f), Vec3(0, high * .7f, -len * .14f),
                c * .85f);
        }
        for (float s : { -1.0f, 1.0f }) {
            if (shark || len > .5f)
                for (float f : { 1.0f, -1.0f })
                    tri(b, Vec3(0, f, 0), Vec3(s * thick * .7f, -high * .3f, len * .18f), Vec3(s * (thick + len * .17f), -high * .7f, -len * .04f),
                        Vec3(s * thick * .7f, -high * .3f, len * .02f), c * .85f);
            ball(b, Vec3(s * thick * .72f, high * .18f, len * .33f), Vec3(.012f, .014f, .014f) * (len * 1.8f + .4f), hue::black, 3, 5);
        }
        return m.add(std::move(p), range);
    };
    const int bass = fish(hue::steel, hue::white, .62f, .13f, .06f, false, 45),
              porgy = fish(hue::gold * .8f, hue::cream, .34f, .12f, .035f, false, 40),
              shark = fish(Vec3(.24f, .22f, .20f), Vec3(.42f, .40f, .35f), 2.1f, .24f, .20f, true, 60);
    int reef[4];
    const Vec3 rc[4] = { hue::yellow * 1.2f, hue::blue * 1.9f, hue::orange, hue::pink }, rs[4] = { hue::white, hue::yellow, hue::white, hue::plum };
    for (int i = 0; i < 4; ++i) reef[i] = fish(rc[i], rs[i], .20f + .03f * (float)i, .085f, .022f, false, 35);
    const int eel = fish(hue::timber * 1.4f, hue::sand * .8f, .55f, .06f, .05f, false, 35);
    int jelly[2];    // the bell closed and the bell open
    for (int k = 0; k < 2; ++k) {
        NyPart p;
        const float r = k ? .20f : .15f, y = k ? .11f : .16f;
        lathe(
            p.glow, Vec3(), { { r * .92f, -.03f }, { r, .02f }, { r * .8f, y * .6f }, { r * .4f, y * .95f }, { 0, y } }, Vec3(.38f, .22f, .60f), 12);
        for (int i = 0; i < 7; ++i) {
            const float a = .9f * (float)i;
            Vec3 q(r * .6f * std::sin(a), 0, r * .6f * std::cos(a));
            for (int j = 0; j < 4; ++j) {
                const Vec3 n = q + Vec3(.03f * std::sin(a * 3 + j), -.12f - .02f * (float)(i % 3), .03f * std::cos(a * 2 + j));
                beam(p.glow, q, n, .004f, Vec3(.30f, .16f, .42f));
                q = n;
            }
        }
        jelly[k] = m.add(std::move(p), 40);
    }
    NyPart w;
    for (int j = 0; j < 7; ++j) {
        const float y = .5f * (float)j, x = .05f * std::sin(j * 1.3f), x2 = .05f * std::sin((j + 1) * 1.3f);
        for (float s : { -1.0f, 1.0f })
            cloth(w.of(S::Grass), Vec3(x, y, 0), Vec3(x, y + .04f, 0), Vec3(x + s * .24f, y + .42f, .05f), Vec3(x + s * .20f, y + .22f, .05f),
                Vec3(.45f, .50f, .16f));
        beam(w.of(S::Grass), Vec3(x, y, 0), Vec3(x2, y + .5f, 0), .014f, Vec3(.35f, .40f, .12f));
    }
    const int kelp = m.add(std::move(w), 45);
    NyPart by;
    for (int i = 0; i < 9; ++i)
        ball(by.of(S::Metal), Vec3(.05f * std::sin(i * 2.3f), .16f * (float)i, .05f * std::cos(i * 1.7f)),
            Vec3(1, 1, 1) * (.012f + .004f * (float)(i % 3)), hue::white * 1.3f, 3, 5);
    const int bubbles = m.add(std::move(by), 30);
    NyPart ra;    // a ray, wings a little up
    {
        SimpleMeshData& b = ra.of(S::Plaster);
        ball(b, Vec3(), Vec3(.09f, .04f, .22f), hue::timber * 1.6f, 4, 8);
        for (float s : { -1.0f, 1.0f }) {
            cloth(b, Vec3(0, .01f, .24f), Vec3(0, .01f, -.20f), Vec3(s * .24f, .02f, -.10f), Vec3(s * .30f, .05f, .02f), hue::timber * 1.6f);
        }
        beam(b, Vec3(0, 0, -.2f), Vec3(0, 0, -.62f), .009f, hue::timber);
    }
    const int ray = m.add(std::move(ra), 40);
    NyPart se;    // a seal, nose at +z
    {
        SimpleMeshData& b = se.of(S::Plaster);
        const Vec3 c(.13f, .13f, .14f);
        ball(b, Vec3(0, 0, -.1f), Vec3(.24f, .23f, .66f), c, 7, 11);
        ball(b, Vec3(0, .12f, .56f), Vec3(.15f, .15f, .19f), c, 6, 9);
        ball(b, Vec3(0, .08f, .72f), Vec3(.08f, .07f, .08f), c * 1.8f, 4, 7);
        for (float s : { -1.0f, 1.0f }) {
            ball(b, Vec3(s * .09f, .18f, .68f), Vec3(.022f, .025f, .02f), hue::black, 3, 5);
            cloth(b, Vec3(s * .18f, -.05f, .22f), Vec3(s * .16f, -.05f, .05f), Vec3(s * .48f, -.16f, -.12f), Vec3(s * .50f, -.14f, .02f), c);
            cloth(b, Vec3(0, 0, -.68f), Vec3(s * .04f, 0, -.62f), Vec3(s * .26f, .02f, -1.0f), Vec3(s * .10f, .02f, -1.02f), c);
        }
    }
    const int seal = m.add(std::move(se), 120);
    NyPart rg;
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16, c = TWO_PI * (float)(i + 1) / 16;
        facing(rg.of(S::Moulded), kUp, heading(a) * .92f, heading(c) * .92f, heading(c), heading(a), hue::white);
    }
    const int ring = m.add(std::move(rg), 80);
    NyPart bl;
    ball(bl.of(S::Moulded), Vec3(), Vec3(.17f, .17f, .17f), hue::red, 6, 10);
    ball(bl.of(S::Moulded), Vec3(), Vec3(.173f, .06f, .173f), hue::yellow, 6, 10);
    const int toy = m.add(std::move(bl), 90);

    // Round and round a tank: an ellipse that breathes, each fish a little off the others.
    auto swim = [](const Now& n, const Frame& f, float half, float deep, float low, float high, double lap, float phase, float wobble) {
        auto at = [&](double t) {
            const float a = turnOf(t / lap + phase), b = turnOf(t / (lap * 1.7) + phase * 2.3);
            return f.p(std::sin(a) * half, low + high * (.5f + .42f * std::sin(b + wobble)), -.5f * deep + std::cos(a) * .32f * deep);
        };
        const Vec3 p = at(n.t), v = at(n.t + .08) - p;
        const float flat = std::sqrt(v.x * v.x + v.z * v.z);
        return pose(p, std::atan2(v.x, v.z) + .16f * n.wave(.42 + .05 * lap, phase * 40), clampf(std::atan2(v.y, flat), -.5f, .5f));
    };
    m.piece(Vec3(2909, 0, -770), 62, [=](const Now& n) {
        for (int i = 0; i < kTanks; ++i) {
            const Tank& t = kTank[i];
            const Frame f = glassOf(t).to(0, 0, t.deep);
            if (dot(n.eye - f.o, f.f) < -.5f) continue;    // from behind there is only a wall
            const float h = t.half - .5f, y = t.low + .35f, up = t.high - .7f;
            auto go = [&](int model, double lap, float phase, float w) {
                n.put(model, swim(n, f, h * (.72f + .28f * std::fabs(std::sin(phase * 9))), t.deep - .4f, y, up, lap, phase, w));
            };
            switch (t.kind) {
            case 0:
                for (int k = 0; k < 7; ++k) go(bass, 16 + k, .143f * (float)k, 1.1f * (float)k);
                for (int k = 0; k < 14; ++k) go(porgy, 21, .02f * (float)k + (k > 7 ? .5f : 0), .3f * (float)k);
                break;
            case 1:
                for (int k = 0; k < 2; ++k) go(shark, 19 + 4 * k, .4f * (float)k, 2.0f * (float)k);
                for (int k = 0; k < 18; ++k) go(porgy, 12, .012f * (float)k, .22f * (float)k);
                break;
            case 2:
                for (int k = 0; k < 28; ++k) go(reef[k % 4], 9 + k % 5 * 2, .11f * (float)k, .9f * (float)k);
                break;
            case 3:
                for (int k = 0; k < 9; ++k)
                    n.put(kelp, rolled(f.p(-t.half + .7f + .95f * (float)k, t.low, -.7f - .5f * (float)(k % 3)), .7f * (float)k,
                                    .10f * n.wave(4.2, .5f * (float)k)));
                for (int k = 0; k < 8; ++k) go(k & 1 ? bass : reef[2], 18 + k, .125f * (float)k, (float)k);
                break;
            case 4:
                for (int k = 0; k < 4; ++k) n.put(eel, swim(n, f, h * .8f, t.deep - .5f, y - .2f, .5f, 26 + 5 * k, .27f * (float)k, 0));
                for (int k = 0; k < 6; ++k) go(porgy, 24 + k, .17f * (float)k, 1.3f * (float)k);
                break;
            default:
                for (int k = 0; k < 15; ++k) {    // up on a stroke, then sinking
                    const double beat = 2.6 + .13 * (k % 5);
                    const float u = n.beat(beat) / (float)beat, rise = u < .3f ? smoothstep01(u / .3f) : 1 - smoothstep01((u - .3f) / .7f);
                    const float drift = n.beat(61.0 + 7 * (k % 4)) / (61.0f + 7 * (float)(k % 4)),
                                x = -h + 2 * h * (drift + .37f * (float)k - std::floor(drift + .37f * (float)k));
                    n.put(jelly[u < .3f ? 0 : 1], pose(f.p(x, y + up * (.5f + .4f * std::sin(k * 2.1f)) + .12f * rise, -.5f - .45f * (float)(k % 4)),
                                                      (float)k, .15f * n.wave(5.3, (float)k)));
                }
            }
            for (int k = 0; k < 3; ++k) {
                const float u = n.beat(3.1 + k);
                if (u < 2.6f) n.put(bubbles, turned(f.p(-h + 1.2f * (float)k, t.low + (t.high - 1.4f) * u / 2.6f, -t.deep + .4f), u));
            }
        }
        const Frame t(Vec3(2909.0f, 0, -770.0f), 0);
        for (int k = 0; k < 4; ++k) {    // over the tunnel and back, on the outside of the ribs
            const float u = n.beat(26) / 26 + .25f * (float)k, z = 8.8f * std::sin(TWO_PI * u),
                        a = lerpf(.5f, PI - .5f, .5f + .5f * std::cos(TWO_PI * u)), r = 2.42f;
            const Vec3 p(-std::cos(a) * r, .35f + std::sin(a) * r * 1.12f, z);
            n.put(shark, pose(t.p(p.x, p.y, p.z), (std::cos(TWO_PI * u) > 0 ? 0.0f : PI) + .10f * n.wave(1.3, (float)k), 0, 0, .8f));
        }
        for (int k = 0; k < 40; ++k) {
            const float u = n.beat(34) / 34 + .013f * (float)k + (k > 20 ? .45f : 0), z = 9.4f * std::sin(TWO_PI * u),
                        a = .75f + .055f * (float)(k % 9) + (k % 2 ? 1.2f : 0);
            n.put(k % 3 ? porgy : reef[1], pose(t.p(-std::cos(a) * 2.6f, .35f + std::sin(a) * 2.75f, z), std::cos(TWO_PI * u) > 0 ? 0.0f : PI));
        }
        for (int k = 0; k < 4; ++k) {
            const float a = TWO_PI * n.beat(17.0 + 3 * k) / (17.0f + 3 * (float)k), r = 1.0f + .32f * (float)k;
            n.put(ray, turned(Vec3(2892, .40f + .02f * n.wave(1.6, (float)k), -770) + heading(a) * r, a + HALF_PI));
        }
    });
    m.piece(kSeals, 150, [=](const Now& n) {
        for (int k = 0; k < 4; ++k) {
            // Three swim round the rocks, dive, and come up; one of them leaps through nothing in particular. The Duchess suns herself.
            if (k == 2) {
                n.put(seal, pose(kSeals + Vec3(.2f, 1.62f, 9.0f), .6f + .3f * n.wave(9), .12f + .10f * n.wave(3.7)));
                continue;
            }
            const double lap = 13.0 + 2.2 * k;
            const float a = TWO_PI * n.beat(lap) / (float)lap + 2.1f * (float)k, dir = k == 1 ? -1.0f : 1.0f;
            const Vec3 r(7.6f + .6f * (float)k, 0, 7.0f + .5f * (float)k),
                at = kSeals + Vec3(std::sin(a * dir) * r.x, 0, -2 + std::cos(a * dir) * r.z);
            const Vec3 v(std::cos(a * dir) * dir * r.x, 0, -std::sin(a * dir) * dir * r.z);
            const float leap = n.beat(lap * .5) / (float)(lap * .5), jump = k == 0 && leap < .10f ? std::sin(PI * leap / .10f) : 0,
                        dive = std::min(0.0f, .55f * n.wave(5.1, (float)k));
            n.put(seal, pose(at + kUp * (kSealWater - .02f + 1.3f * jump + (jump > 0 ? 0 : dive)), std::atan2(v.x, v.z),
                            jump > 0 ? .9f * std::cos(PI * leap / .10f) : .06f * n.wave(1.1)));
            if (k == 0)
                for (float w : { .10f, .0f }) {
                    const float since = (leap - w) * (float)(lap * .5);
                    if (since > 0 && since < 1.6f)
                        n.put(ring, sized(turned(at - normalize(v) * (since * 4.0f) + kUp * (kSealWater + .02f), 0), .4f + since, 1, .4f + since));
                }
        }
        const float b = n.beat(1.4) / 1.4f;
        n.put(toy, turned(kSeals + Vec3(.55f, 2.25f + 1.1f * 4 * b * (1 - b), 9.55f), 4 * b));
    });
}
}    // namespace nyshore
}    // namespace pm
