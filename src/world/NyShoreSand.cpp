// NyShoreSand.cpp - what lies, stands and flies on the new piece of beach. The sand
// itself and the towels as far as x = 2880 are KingsBeach.cpp's.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
constexpr float kFrom = 2888.0f, kTo = 3126.0f;
const Vec3 kCourt[2] = { Vec3(2990.0f, 0, -846), Vec3(3084.0f, 0, -846) };
const float kJetty[3] = { 2886.0f, 3010.0f, 3128.0f };

void parasol(Hand& h, float x, float z, float yaw, const Vec3& a, const Vec3& b, float r) {
    Hand q = h.in(x, 0, z, yaw);
    q.bar(S::SignBoard, Vec3(0, 0, 0), Vec3(.14f, 2.15f, .08f), .02f, hue::white);
    q.tent(.13f, 1.85f, .07f, r, .12f, .42f, 10, a, b);
}
void camp(Hand& h, uint32_t& rng, int i) {
    // One party's things on the sand, the origin the middle of their towels.
    const Vec3 a = paintOf(dice(rng, 10)), b = dice(rng, 2) ? hue::white : hue::cream;
    const int towels = 1 + dice(rng, 3);
    for (int k = 0; k < towels; ++k) {
        const float x = (float)k * 1.15f - .55f * (float)(towels - 1), z = pick(rng, -.2f, .2f);
        const Vec3 c = k ? paintOf(dice(rng, 10)) : a;
        h.floor(S::Plaster, x - .44f, z - .95f, x + .44f, z + .95f, .05f, c);
        if (dice(rng, 2))
            for (int s = -2; s <= 2; ++s) h.floor(S::Plaster, x + .16f * (float)s - .035f, z - .95f, x + .16f * (float)s + .035f, z + .95f, .054f, b);
        else
            for (float s : { -.7f, .7f }) h.floor(S::Plaster, x - .44f, z + s - .09f, x + .44f, z + s + .09f, .054f, b);
    }
    if (i % 5 != 4) parasol(h, -.55f * (float)towels - .3f, .6f, pick(rng, 0, 6), a, b, pick(rng, 1.05f, 1.4f));
    const float side = .6f * (float)towels + .55f;
    switch (dice(rng, 6)) {
    case 0:
        h.box(S::Metal, side, .2f, .3f, .28f, .2f, .18f, dice(rng, 2) ? hue::red : hue::blue);
        h.box(S::Metal, side, .42f, .3f, .29f, .03f, .19f, hue::white);
        break;    // a cool box
    case 1:
        h.orb(S::Plaster, side, .22f, -.6f, .22f, .22f, .22f, paintOf(dice(rng, 10)), 7, 10);
        h.orb(S::Moulded, side, .22f, -.6f, .225f, .225f, .07f, hue::white, 7, 10);
        break;    // a ball
    case 2:
        for (float t : { -.24f, .24f }) h.bar(S::Planks, Vec3(side + t, .0f, .45f), Vec3(side + t, .95f, -.35f), .018f, hue::plank * 1.4f);
        h.cloth(S::Plaster, Vec3(side - .24f, .30f, .42f), Vec3(side + .24f, .30f, .42f), Vec3(side + .24f, .24f, .05f),
            Vec3(side - .24f, .24f, .05f), a);
        h.cloth(S::Plaster, Vec3(side - .24f, .24f, .05f), Vec3(side + .24f, .24f, .05f), Vec3(side + .24f, .93f, -.36f),
            Vec3(side - .24f, .93f, -.36f), a);
        break;    // a deck chair
    case 3: {     // a castle with four towers, half trodden down
        const float x = side + .3f;
        h.box(S::Plaster, x, .14f, -.5f, .36f, .14f, .36f, hue::sand * .72f);
        for (float u : { -.36f, .36f })
            for (float v : { -.36f, .36f })
                h.turned(
                    S::Plaster, x + u, 0, -.5f + v, { { .15f, 0 }, { .12f, .36f }, { .15f, .38f }, { .13f, .44f }, { 0, .45f } }, hue::sand * .7f, 8);
        h.turned(S::Moulded, x + .85f, 0, -.2f, { { .09f, 0 }, { .13f, .24f }, { .12f, .24f }, { .08f, .04f }, { 0, .04f } }, hue::red, 9);
        h.bar(S::Planks, Vec3(x - .7f, .0f, -.9f), Vec3(x - .62f, .5f, -.8f), .014f, hue::plank);
        break;
    }
    case 4:
        h.orb(S::Plaster, side, .16f, .2f, .26f, .16f, .15f, paintOf(dice(rng, 10)), 4, 8);
        for (float t : { -.12f, .12f }) h.box(S::Plaster, side + t + .5f, .06f, .5f, .05f, .02f, .13f, a);
        break;
    default:
        h.turned(S::Plaster, side + .2f, .02f, 0, { { .30f, .10f }, { .46f, 0 }, { .62f, .10f }, { .46f, .22f }, { .30f, .10f } },
            paintOf(dice(rng, 10)), 14);
        break;    // a swimming ring
    }
}
void guardHut(Sheets& s, float x, int number) {
    // A hut on legs, painted by a different school every spring, with a ramp to the sea.
    Hand h(s, s.mid, Frame(Vec3(x, 0, -880), PI));
    const Vec3 a = paintOf(number * 3), b = paintOf(number * 3 + 3);
    for (float u : { -1.4f, 1.4f })
        for (float v : { -1.3f, 1.3f }) h.bar(S::SignBoard, Vec3(u * 1.1f, -.1f, v * 1.1f), Vec3(u, 1.4f, v), .08f, hue::white);
    h.wall(S::Planks, 0, 1.45f, .3f, 1.9f, .06f, 2.1f, hue::plank);
    for (int i = 0; i < 7; ++i) {
        const float y = 1.65f + .3f * (float)i;
        h.box(S::Wood, 0, y, -1.5f, 1.45f, .148f, .05f, i & 1 ? a : b);
        for (float d : { -1.0f, 1.0f }) h.box(S::Wood, d * 1.4f, y, -.6f, .05f, .148f, .95f, i & 1 ? a : b);
        if (i < 2 || i == 6) h.box(S::Wood, 0, y, .4f, 1.45f, .148f, .05f, i & 1 ? a : b);
    }
    h.solid(0, 2.5f, -.6f, 1.45f, 1.0f, 1.0f);
    h.gable(S::Metal, 0, 3.62f, -.5f, 1.5f, 1.25f, .7f, .35f, a, S::Wood, b);
    char no[4] = { (char)('1' + number), 0 };
    h.words(no, .9f, 3.0f, .46f, .5f, hue::white, .01f);
    for (int i = 0; i < 9; ++i) {
        const float t = (float)i / 9;
        h.box(S::Planks, 0, 1.42f * (1 - t) - .02f, 2.5f + 3.4f * t, .5f, .05f, .21f, hue::plank * (i & 1 ? 1.1f : .95f));
    }
    for (int i = 0; i < 7; ++i) h.solid(0, .5f * (1.4f - .2f * (float)i), 2.62f + .48f * (float)i, .5f, .5f * (1.4f - .2f * (float)i), .26f);
    for (float d : { -1.85f, 1.85f }) h.bar(S::SignBoard, Vec3(d, 2.35f, -1.7f), Vec3(d, 2.35f, 2.35f), .035f, hue::white);
    for (float z : { -1.7f, .3f, 2.35f })
        for (float d : { -1.85f, 1.85f }) h.bar(S::SignBoard, Vec3(d, 1.5f, z), Vec3(d, 2.35f, z), .035f, hue::white);
    h.box(S::Moulded, 1.86f, 2.0f, 1.3f, .05f, .16f, .5f, hue::red);    // the can on a line
    h.flag(-1.7f, 1.5f, 2.2f, 3.3f, number % 2 ? hue::green : hue::yellow);
    h.solid(-1.85f, 1.95f, .3f, .05f, .42f, 2.0f);
    h.solid(1.85f, 1.95f, .3f, .05f, .42f, 2.0f);
}
}

void beachThings(Sheets& s) {
    uint32_t rng = 0x5EA7u;
    // Parties, thick near the main stairs and by the water, none on the courts or the ways.
    std::vector<Vec3> took;
    for (int i = 0; i < 520 && took.size() < 175; ++i) {
        const float t = rnd(rng);
        const Vec3 at(i % 3 ? lerpf(kFrom, kTo, t) : kGateX + (t - .5f) * 90, 0, pick(rng, -891, -834));
        bool ok = std::fabs(at.x - kGateX) > 3.2f && at.x > kFrom + 5 && at.x < kTo - 6;
        for (const Vec3& c : kCourt) ok = ok && (std::fabs(at.x - c.x) > 12 || std::fabs(at.z - c.z) > 8);
        for (const Vec3& q : took) ok = ok && length(q - at) > 3.7f;
        for (float x : { 2925.0f, 3040.0f, 3106.0f }) ok = ok && (std::fabs(at.x - x) > 5 || at.z > -870);
        for (float x : { 3010.0f }) ok = ok && std::fabs(at.x - x) > 4;
        if (!ok) continue;
        Hand h(s, s.fine, Frame(at + kUp * .02f, pick(rng, -.5f, .5f)));
        camp(h, rng, (int)took.size());
        took.push_back(at);
    }
    int k = 0;
    for (float x : { 2925.0f, 3040.0f, 3106.0f }) guardHut(s, x, k++);
    for (const Vec3& c : kCourt) {
        Hand h(s, s.fine, Frame(c + kUp * .02f, 0));
        for (float d : { -4.8f, 4.8f }) {
            h.pole(S::Planks, Vec3(0, -.1f, d), Vec3(0, 2.55f, d), .06f, hue::plank, 7);
            h.solid(0, 1.25f, d, .08f, 1.25f, .08f);
            h.bar(S::Metal, Vec3(0, 2.4f, d), Vec3(0, 0, d * 1.35f), .008f, hue::white);
        }
        for (float y : { 1.45f, 2.42f }) h.bar(S::Moulded, Vec3(0, y, -4.8f), Vec3(0, y, 4.8f), .025f, hue::yellow);
        for (float z = -4.6f; z < 4.7f; z += .24f) h.bar(S::Plaster, Vec3(0, 1.45f, z), Vec3(0, 2.4f, z), .005f, hue::iron * 3);
        for (float y = 1.6f; y < 2.4f; y += .2f) h.bar(S::Plaster, Vec3(0, y, -4.8f), Vec3(0, y, 4.8f), .005f, hue::iron * 3);
        for (float d : { -1.0f, 1.0f }) {
            h.floor(S::Plaster, -8, d * 4 - .04f, 8, d * 4 + .04f, .04f, hue::blue);
            h.floor(S::Plaster, d * 8 - .04f, -4, d * 8 + .04f, 4, .04f, hue::blue);
        }
    }
    // Jetties of tumbled granite, as further west, out to where one does not stand.
    for (float x : kJetty)
        for (float z = -872; z > -962; z -= 3.0f) {
            const Vec3 c(x + pick(rng, -.7f, .7f), sandAt(z) - .3f, z);
            const float top = 1.0f + std::min(0.0f, (z + 900) * .012f) - c.y;
            crag(s.wide.at(c).of(S::Stucco), c, Vec3(pick(rng, 2.0f, 2.8f), top * pick(rng, .82f, 1.12f), pick(rng, 1.8f, 2.5f)),
                7u + (uint32_t)dice(rng, 1 << 20), hue::stone * pick(rng, .55f, .9f), 7);
            uint32_t own = (uint32_t)(int)std::lround(x * 5.0f) * 2654435761u ^ (uint32_t)(int)std::lround(-z * 10.0f) * 40503u | 1u;
            for (int i = 0; i < (z > -915.0f ? 3 : 1); ++i) {          // what is wedged between them and has rolled off
                const float e = i == 0 ? -1.0f : i == 1 ? 1.0f : (dice(own, 2) ? .4f : -.4f), r = pick(own, .55f, 1.15f), up = i == 2 ? .55f * top : 0.0f;
                const Vec3 q(c.x + e * pick(own, 2.0f, 2.9f), sandAt(z) - .25f + up, z + pick(own, .7f, 2.3f));
                const float high = r * pick(own, .65f, .95f), tone = pick(own, .5f, .95f), long_ = pick(own, .8f, 1.25f);
                nymesh::rock(s.mid.at(q).of(S::Stucco), q, Vec3(r * long_, high, r), 7u + (uint32_t)dice(own, 1 << 20), hue::stone * tone, 8);
            }
            if ((int)(-z) % 4 == 0) s.out.solid(Vec3(x, -2.1f + std::min(0.0f, (z + 900) * .012f), z), Vec3(1.7f, 2.8f, 6), Surface::Stone);
        }
    // A hire place: rows of folded chairs and boards under a sail; a raft beached; a line of posts with rules nobody reads.
    Hand h(s, s.mid, Frame(Vec3(2962, .02f, -834), PI));
    for (float x : { -3.0f, 3.0f })
        for (float z : { -1.6f, 1.6f }) {
            h.pole(S::SignBoard, Vec3(x, 0, z), Vec3(x, 2.6f + (z < 0 ? .4f : 0), z), .05f, hue::white, 6);
            h.solid(x, 1.3f, z, .06f, 1.3f, .06f);
        }
    for (int i = 0; i < 7; ++i)
        h.cloth(S::Plaster, Vec3(-3.3f + .943f * (float)i, 3.05f, -2), Vec3(-2.36f + .943f * (float)i, 3.05f, -2),
            Vec3(-2.36f + .943f * (float)i, 2.55f, 2.1f), Vec3(-3.3f + .943f * (float)i, 2.55f, 2.1f), i & 1 ? hue::white : hue::teal);
    h.counter(-1, 1.0f, 1.6f, .3f, hue::teal, hue::plank * 1.4f);
    h.words("CHAIRS 8 - SHADE 12", -1, .5f, 1.35f, .22f, hue::white);
    for (int i = 0; i < 9; ++i) {
        const float x = 1.0f + .2f * (float)i;
        h.box(S::Moulded, x, .7f, -1.3f + .02f * (float)i, .05f, .68f, .32f, i & 1 ? hue::blue : hue::white);
    }
    for (int i = 0; i < 6; ++i) {
        Hand b = h.in(4.6f + .55f * (float)i, 0, -.6f, .1f);
        b.orb(S::Plaster, 0, 1.05f, 0, .24f, 1.05f, .035f, paintOf(i * 3 + 1), 8, 8);
        b.box(S::Moulded, 0, 1.05f, .035f, .015f, .8f, .006f, hue::white);
    }
    h.solid(6.0f, 1.0f, -.6f, 1.7f, 1.0f, .12f);
    h.place(NyUse::Look, -1, 0, 1.9f, 1.3f, PI, "Chairs and umbrellas by the day");
    for (float x : { 2905.0f, 2975.0f, 3025.0f, 3095.0f }) {
        Hand b(s, s.fine, Frame(Vec3(x, 0, -829.5f), 0));
        b.pole(S::Planks, Vec3(0, 0, 0), Vec3(0, 2.4f, 0), .05f, hue::plank, 6);
        b.solid(0, 1.2f, 0, .07f, 1.2f, .07f);
        b.box(S::Metal, 0, 1.95f, .07f, .55f, .38f, .02f, hue::white);
        b.words("NO DOGS", 0, 2.08f, .095f, .15f, hue::red);
        b.words("NO GLASS", 0, 1.86f, .095f, .15f, hue::red);
        b.words("NO DIVING", 0, 1.64f, .095f, .15f, hue::red);
        b.bin(1.2f, 0, hue::orange);
    }
}

void beachMoves(Moves& m) {
    // Kites with their tails, the ball over each net, buoys on the swell, a banner plane's worth of gulls left to CityAnimals.
    int kite[3], tail;
    for (int k = 0; k < 3; ++k) {
        NyPart p;
        SimpleMeshData& c = p.of(S::Plaster);
        const Vec3 a = paintOf(k * 3), b = paintOf(k * 3 + 1), top(0, .9f, 0), low(0, -1.2f, 0), l(-.72f, .15f, -.1f), r(.72f, .15f, -.1f);
        for (float f : { 1.0f, -1.0f }) {
            tri(c, Vec3(0, 0, f), top, l, Vec3(0, .15f, .05f), a);
            tri(c, Vec3(0, 0, f), top, r, Vec3(0, .15f, .05f), b);
            tri(c, Vec3(0, 0, f), low, l, Vec3(0, .15f, .05f), b);
            tri(c, Vec3(0, 0, f), low, r, Vec3(0, .15f, .05f), a);
        }
        kite[k] = m.add(std::move(p), 260);
    }
    {
        NyPart p;
        for (float f : { 1.0f, -1.0f }) {
            tri(p.of(S::Moulded), Vec3(0, 0, f), Vec3(-.18f, .1f, 0), Vec3(-.18f, -.1f, 0), Vec3(0, 0, 0), hue::red);
            tri(p.of(S::Moulded), Vec3(0, 0, f), Vec3(.18f, .1f, 0), Vec3(.18f, -.1f, 0), Vec3(0, 0, 0), hue::white);
        }
        tail = m.add(std::move(p), 150);
    }
    NyPart line;
    beam(line.of(S::Metal), Vec3(0, 0, 0), Vec3(0, 0, 1), .004f, hue::white);
    const int thread = m.add(std::move(line), 60);
    m.piece(Vec3(3010, 0, -860), 330, [=](const Now& n) {
        if (n.night()) return;
        for (int k = 0; k < 5; ++k) {
            const float a = .55f * n.wave(17.0 + 3 * k, (float)k * 2.1f) + .3f, e = .75f + .12f * n.wave(7.3 + k, (float)k),
                        len = 22.0f + 5.0f * (float)(k % 3);
            const Vec3 hand(2905.0f + 46.0f * (float)k, 1.1f, -874.0f + 7.0f * (float)(k % 2));
            const Vec3 to = heading(a) * std::cos(e) + kUp * std::sin(e), at = hand + to * len;
            n.put(kite[k % 3], nodded(at, a + PI, -.45f + .12f * n.wave(1.9, (float)k)));
            for (int i = 1; i < 6; ++i)
                n.put(tail, rolled(at - kUp * (1.3f + .5f * (float)i) + cross(kUp, heading(a)) * (.12f * (float)i * n.wave(1.3, (float)(k + i))), a,
                                .5f * n.wave(.9, (float)i)));
            n.put(thread, sized(nodded(hand, a, e), 1, 1, len));
        }
    });
    NyPart ballp;
    ball(ballp.of(S::Moulded), Vec3(), Vec3(.11f, .11f, .11f), hue::white, 6, 9);
    ball(ballp.of(S::Moulded), Vec3(), Vec3(.113f, .04f, .113f), hue::blue, 5, 9);
    const int volley = m.add(std::move(ballp), 90);
    m.piece((kCourt[0] + kCourt[1]) * .5f, 170, [=](const Now& n) {
        if (n.night()) return;
        for (int c = 0; c < 2; ++c) {
            // Three touches a side: two short ones and the long one over. The places follow from the count of touches.
            const double beat = 1.05, u = (n.t + c * 7.7) / beat;
            const int64_t i = (int64_t)std::floor(u);
            auto touch = [&](int64_t q) {
                const int64_t side = ((q % 6) + 6) % 6 < 3 ? -1 : 1;
                const float w = (float)(((q * 37 + c * 11) % 17 + 17) % 17) / 17;
                return kCourt[c] + Vec3((float)side * (2.2f + 3.6f * w), 1.5f, -2.8f + 5.6f * (float)(((q * 23) % 13 + 13) % 13) / 13);
            };
            const float f = (float)(u - (double)i);
            const Vec3 at = lerp(touch(i), touch(i + 1), f) + kUp * (4 * 2.3f * f * (1 - f));
            n.put(volley, turned(at, 6 * f));
        }
    });
    NyPart buoy;
    lathe(buoy.of(S::Metal), Vec3(), { { .25f, -.3f }, { .34f, 0 }, { .22f, .25f }, { .05f, .7f }, { 0, .72f } }, hue::orange, 10);
    const int float_ = m.add(std::move(buoy), 260);
    m.piece(Vec3(3008, 0, -940), 330, [=](const Now& n) {
        for (int i = 0; i < 17; ++i)
            n.put(float_, nodded(Vec3(kFrom + 6 + 14.0f * (float)i, -.35f + .10f * n.wave(4.6, (float)i * .9f), -946), (float)i,
                              .16f * n.wave(4.6, (float)i * .9f + 1.2f)));
    });
}
}    // namespace nyshore
}    // namespace pm
