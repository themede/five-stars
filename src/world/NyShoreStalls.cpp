// NyShoreStalls.cpp - the midway: six stalls that are played, their prizes, and on the
// back of the same row the people who sell something to eat. See NyShoreStalls.h.
#include "NyShoreMove.h"
#include "NyShoreStalls.h"

namespace pm {
namespace nyshore {
namespace {
Frame frameOf(Stall s) {
    const StallAt& a = stallAt(s);
    return Frame(a.at, a.yaw);
}
}
Vec3 stallPoint(Stall s, const Vec3& l) { return frameOf(s).p(l.x, l.y, l.z); }
Vec3 stallWay(Stall s, const Vec3& l) { return frameOf(s).d(l.x, l.y, l.z); }
Vec3 peg(int i) {
    const int row = i / 7;
    return Vec3(-1.35f + .45f * (float)(i % 7) + (row & 1 ? .2f : 0), .98f + .07f * (float)row, -1.7f - .42f * (float)row);
}
Vec3 duck(double t, int i) {
    const int row = i / 7;
    const double lap = row == 0 ? 17.0 : row == 1 ? 12.0 : 21.0, u = t / lap + (double)(i % 7) / 7;
    const float f = (float)(u - std::floor(u)), x = 5.2f * (f - .5f);
    return Vec3(row == 1 ? -x : x, 1.42f + .58f * (float)row, -3.9f - .45f * (float)row);
}
float duckR(int i) {
    static const float r[3] = { .165f, .135f, .10f };
    return r[i / 7];
}
int duckWorth(int i) {
    static const int w[3] = { 10, 20, 40 };
    return w[i / 7];
}
bool duckShown(double t, int i) { return std::fabs(duck(t, i).x) < 2.35f; }
Vec3 mouth(double t, int lane) {
    return Vec3(-3.25f + 1.3f * (float)lane + .10f * std::sin((float)std::fmod(t * .9 + lane * 1.7, (double)TWO_PI)), 1.50f, -2.9f);
}
Vec3 bottle(int i) {
    const int k = i % 6, row = k < 3 ? 0 : k < 5 ? 1 : 2, n = row == 0 ? k - 1 : row == 1 ? k - 3 : 0;
    return Vec3(
        -2.0f + 2.0f * (float)(i / 6) + (row == 1 ? -.06f + .12f * (float)n : .12f * (float)n), 1.05f + kBottleHigh * ((float)row + .5f), -3.6f);
}
Vec3 hoop(int i) { return Vec3(i ? 1.5f : -1.5f, 2.95f, -3.5f); }

namespace {
// Somebody won this for somebody: a bear, in its own space with the feet at the origin.
void bear(SimpleMeshData& m, const Vec3& at, float k, const Vec3& c, float yaw) {
    const Vec3 f = heading(yaw), r = cross(kUp, f);
    ball(m, at + kUp * (.26f * k), Vec3(.20f, .24f, .18f) * k, c, 4, 7);
    ball(m, at + kUp * (.60f * k), Vec3(.16f, .15f, .15f) * k, c, 4, 7);
    ball(m, at + kUp * (.57f * k) + f * (.13f * k), Vec3(.07f, .06f, .07f) * k, c * .5f + hue::cream * .5f, 4, 6);
    ball(m, at + kUp * (.24f * k) + f * (.09f * k), Vec3(.13f, .16f, .11f) * k, c * .5f + hue::cream * .5f, 4, 7);
    for (float s : { -1.0f, 1.0f }) {
        ball(m, at + r * (s * .12f * k) + kUp * (.73f * k), Vec3(.055f, .06f, .035f) * k, c * .85f, 3, 6);
        ball(m, at + r * (s * .22f * k) + kUp * (.36f * k) + f * (.07f * k), Vec3(.06f, .15f, .07f) * k, c, 3, 5);
        ball(m, at + r * (s * .12f * k) + kUp * (.07f * k) + f * (.15f * k), Vec3(.075f, .07f, .15f) * k, c, 3, 5);
        ball(m, at + r * (s * .055f * k) + kUp * (.64f * k) + f * (.14f * k), Vec3(.018f, .02f, .014f) * k, hue::black, 3, 4);
    }
    ball(m, at + kUp * (.59f * k) + f * (.20f * k), Vec3(.022f, .018f, .015f) * k, hue::black, 3, 4);
}
struct Goods {
    Vec3 a, b;
};
const Goods kGoods[kStalls] = { { hue::red, hue::cream }, { hue::blue, hue::yellow }, { hue::teal, hue::white }, { hue::plum, hue::yellow },
    { hue::green, hue::cream }, { hue::orange, hue::navy } };

void booth(Sheets& s, Stall which) {
    const StallAt& a = stallAt(which);
    const Goods& g = kGoods[(int)which];
    Hand h(s, s.mid, frameOf(which)), q(s, s.fine, frameOf(which));
    const float w = a.half, d = kStallDeep, high = 3.7f;
    h.counter(0, -.22f, w, .22f, g.a, hue::plank * 1.4f);
    h.wall(S::Wood, 0, 1.84f, -d, w + .04f, 1.84f, .06f, g.b);
    for (float k : { -1.0f, 1.0f }) {
        h.wall(S::Wood, k * (w + .05f), 1.85f, -.5f * d - .3f, .05f, 1.85f, .5f * d - .3f, g.a);
        h.turned(S::Wood, k * (w + .02f), 0, .02f, { { .12f, 0 }, { .12f, .2f }, { .07f, .3f }, { .09f, 1.3f }, { .06f, 1.5f }, { .07f, high } },
            hue::white, 9);
    }
    h.floor(S::Planks, -w, -d, w, -.45f, .03f, hue::plank * .8f);
    for (int i = 0; i < 9; ++i)
        h.box(S::Wood, lerpf(-w, w, ((float)i + .5f) / 9), 1.85f, -d + .07f, w / 9 - .02f, 1.8f, .012f, i & 1 ? g.b : g.a * 1.1f);
    h.gable(S::Metal, 0, high, -.5f * d, w + .1f, .5f * d + .1f, .8f, .1f, hue::steel, S::Wood, g.a);
    h.ceiling(S::Plaster, -w, -d, w, 0, high - .03f, hue::white * .8f);
    h.awning(-w - .1f, w + .1f, high - .1f, high - .75f, .1f, 1.35f, g.a, g.b);
    h.board(a.name, 0, high + .55f, .28f, std::min(w - .1f, 3.0f), .46f, g.a * .6f, bulbOf((int)which), (int)which);
    q.string(Vec3(-w, high - .15f, .06f), Vec3(-w, 1.2f, .06f), .3f, 0);
    q.string(Vec3(w, 1.2f, .06f), Vec3(w, high - .15f, .06f), .3f, 0);
    char price[24];
    snprintf(price, sizeof(price), "%d BUCKS", a.cents / 100);
    q.box(S::Metal, w - .55f, 1.32f, -.1f, .42f, .16f, .015f, hue::white);
    q.words(price, w - .55f, 1.27f, -.08f, .13f, hue::red);
    q.lamp(0, high - .35f, -.9f, hue::warm, 210, 9, true);
    q.lamp(0, high - .35f, -4.2f, hue::warm, 170, 8, true);
}
// Prizes on hooks under the roof and along a shelf: `low` where the shelf is.
void prizes(Sheets& s, Stall which, float low, float z, uint32_t seed) {
    const float w = stallAt(which).half;
    Hand q(s, s.tiny, frameOf(which));
    SimpleMeshData& m = q.of(S::Plaster);
    for (float x = -w + .35f; x < w - .2f; x += .62f) {
        const Vec3 c = paintOf(dice(seed, 10));
        bear(m, q.f.p(x, low, z), pick(seed, .55f, .85f), dice(seed, 3) ? c : hue::timber * 2, q.f.yaw());
    }
    q.box(S::SignBoard, 0, low - .03f, z, w - .05f, .03f, .24f, hue::white);
    for (float x = -w + .4f; x < w - .2f; x += .8f) {
        q.bar(S::Brushed, Vec3(x, 3.6f, -.75f), Vec3(x, 3.1f, -.75f), .006f, hue::steel);
        if (dice(seed, 2)) bear(m, q.f.p(x, 2.3f, -.75f), 1.0f, paintOf(dice(seed, 10)), q.f.yaw());
        else {
            q.orb(S::Plaster, x, 2.75f, -.75f, .17f, .17f, .17f, paintOf(dice(seed, 10)), 6, 9);
            q.orb(S::Moulded, x + .15f, 2.86f, -.70f, .10f, .10f, .10f, hue::yellow, 5, 7);
        }
    }
}
void kiosk(Sheets& s, float x, int k) {
    // Its back against the stalls, its front to the palace.
    static const char* const name[5] = { "POLAR PETE", "FLOSS", "TWISTS", "HOT NUTS", "LEMON AID" };
    static const char* const note[5] = { "Eleven kinds of ice, one of them brave", "Sugar, spun until it forgets itself",
        "Pretzels, salted by the sea", "Nuts in burnt sugar, from the drum", "Lemons, ice, a paper umbrella" };
    const Vec3 a = k == 0 ? hue::sky : k == 1 ? hue::pink : k == 2 ? hue::rust * 1.4f : k == 3 ? hue::orange : hue::yellow, b = hue::white;
    Hand h(s, s.mid, Frame(Vec3(x, 0, -700.6f), 0)), q(s, s.fine, h.f);
    h.counter(0, -.25f, 1.9f, .25f, a, hue::steel);
    h.wall(S::Wood, 0, 1.39f, -2.9f, 2.06f, 1.39f, .06f, b);
    for (float e : { -1.0f, 1.0f }) h.wall(S::Wood, e * 2.05f, 1.4f, -1.45f, .06f, 1.4f, 1.45f, a);
    h.box(S::Metal, 0, 2.87f, -1.3f, 2.3f, .08f, 1.7f, b);
    h.awning(-2.1f, 2.1f, 2.8f, 2.2f, .3f, 1.1f, a, b);
    h.board(name[k], 0, 3.35f, .25f, 1.7f, .34f, a * .6f, bulbOf(k + 1), k);
    q.lamp(0, 2.6f, -.5f, hue::warm, 130, 7, true);
    q.box(S::Brushed, 0, .45f, -2.4f, 1.8f, .45f, .4f, hue::steel);
    q.place(NyUse::Shop, 0, 0, .9f, 1.2f, PI, name[k], 0);
    q.place(NyUse::Look, 1.7f, 0, 1.0f, .8f, PI, note[k]);
    uint32_t rng = 0x111u * (uint32_t)(k + 3);
    switch (k) {
    case 0:    // a cone as tall as a man on the roof; tubs under the glass; a bear in a hat
        h.turned(S::Plaster, 0, 3.7f, -1.4f, { { .10f, 0 }, { .62f, 1.7f }, { .66f, 1.8f } }, hue::plank * 1.6f, 14);
        h.orb(S::Plaster, 0, 5.75f, -1.4f, .72f, .62f, .72f, hue::pink, 7, 14);
        h.orb(S::Plaster, 0, 6.45f, -1.4f, .56f, .50f, .56f, hue::cream, 7, 14);
        h.orb(S::Moulded, 0, 7.0f, -1.4f, .14f, .14f, .14f, hue::red, 5, 8);
        for (int i = 0; i < 11; ++i)
            q.turned(S::Plaster, -1.6f + .32f * (float)i, 1.02f, -.28f, { { .14f, 0 }, { .15f, .05f }, { .10f, .11f }, { 0, .13f } }, paintOf(i), 8);
        break;
    case 1:
        q.turned(S::Brushed, .8f, .9f, -2.3f, { { .42f, 0 }, { .46f, .3f }, { .44f, .3f }, { .40f, .08f }, { 0, .08f } }, hue::steel, 14);
        for (int i = 0; i < 9; ++i) {
            const float X = -1.6f + .4f * (float)i;
            q.bar(S::Moulded, Vec3(X, 1.05f, -.15f), Vec3(X, 1.45f, -.15f), .008f, hue::white);
            q.orb(S::Plaster, X, 1.68f + .04f * (float)(i % 2), -.15f, .16f, .22f, .16f, i % 3 == 0 ? hue::sky * 1.4f : hue::pink * 1.2f, 5, 8);
        }
        break;
    case 2:
        for (int i = 0; i < 12; ++i) {
            const float X = -1.4f + .56f * (float)(i % 6), Y = 1.35f + .5f * (float)(i / 6);
            if (i < 6) q.bar(S::Brushed, Vec3(X, 1.06f, -.2f), Vec3(X, 2.0f, -.2f), .012f, hue::steel);
            for (int j = 0; j < 9; ++j) {
                const float u = -2.4f + .6f * (float)j, v = u + .6f;
                auto p = [&](float t) { return Vec3(X + .15f * std::sin(t) * (1 + .3f * std::cos(2 * t)), Y + .13f * std::cos(t), -.14f); };
                q.bar(S::Plaster, p(u), p(v), .022f, hue::rust * 1.2f);
            }
        }
        break;
    case 3:
        q.turned(S::GoldLeaf, -.7f, .95f, -2.3f, { { .34f, 0 }, { .40f, .12f }, { .34f, .34f }, { .20f, .40f }, { .20f, .5f } }, hue::gold, 14);
        for (int i = 0; i < 12; ++i) {
            const float X = -1.5f + .27f * (float)i;
            q.turned(S::Moulded, X, 1.06f, -.16f, { { .01f, 0 }, { .08f, .24f }, { .06f, .27f }, { 0, .30f } }, i & 1 ? hue::cream : hue::red, 7);
        }
        break;
    default:
        h.orb(S::Moulded, 0, 3.98f + .3f, -1.4f, .85f, .62f, .62f, hue::yellow * 1.15f, 9, 16);
        h.orb(S::Moulded, .85f, 4.28f, -1.4f, .16f, .12f, .12f, hue::yellow, 5, 8);
        for (int i = 0; i < 26; ++i)
            q.orb(S::Moulded, pick(rng, -1.6f, .2f), 1.10f + .06f * (float)(i % 3), pick(rng, -.36f, -.12f), .055f, .045f, .045f, hue::yellow * 1.15f,
                4, 6);
        q.turned(S::Metal, 1.1f, 1.06f, -.25f, { { .20f, 0 }, { .20f, .5f }, { .17f, .52f }, { 0, .53f } }, hue::pane * 3, 12);
        break;
    }
}
}

void midway(Sheets& s) {
    for (int i = 0; i < kStalls; ++i)
        if ((Stall)i != Stall::Striker) booth(s, (Stall)i);
    prizes(s, Stall::Rings, 1.9f, -5.5f, 3);
    prizes(s, Stall::Gallery, .5f, -.9f, 5);
    prizes(s, Stall::Pistols, .55f, -5.4f, 7);
    prizes(s, Stall::Bottles, 2.3f, -5.5f, 9);
    prizes(s, Stall::Hoops, .35f, -4.8f, 11);
    {    // Rings: the table of bottles, full of coloured water.
        Hand q(s, s.fine, frameOf(Stall::Rings));
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = peg(i * 7);
            q.box(S::SignBoard, 0, .5f * (a.y - .30f), a.z, 1.75f, .5f * (a.y - .30f), .205f, i & 1 ? hue::cream : hue::red);
        }
        for (int i = 0; i < kPegs; ++i) {
            const Vec3 a = peg(i);
            q.turned(S::Metal, a.x, a.y - .30f, a.z,
                { { .055f, 0 }, { .058f, .14f }, { .03f, .21f }, { kNeckR - .004f, .28f }, { kNeckR, .30f }, { 0, .301f } },
                i % 7 == 3 && i / 7 == 2 ? hue::gold * 1.2f : paintOf(i * 3) * .7f, 9);
        }
        q.solid(0, .5f, -2.35f, 1.75f, .5f, .85f);
        for (int i = 0; i < 9; ++i) {
            const float x = -1.8f + .13f * (float)i;
            for (int k = 0; k < 8; ++k) {
                const float a = .785f * (float)k, b = a + .785f;
                q.bar(S::Plaster, Vec3(x + .02f * (float)(i % 2), 1.10f + kRingR * std::sin(a), -.2f + kRingR * std::cos(a)),
                    Vec3(x + .02f * (float)(i % 2), 1.10f + kRingR * std::sin(b), -.2f + kRingR * std::cos(b)), .008f, hue::red);
            }
        }
    }
    {    // The gallery: painted waves in three rows with slots between, a moon, a lighthouse; rifles on the counter.
        Hand q(s, s.fine, frameOf(Stall::Gallery));
        for (int row = 0; row < 3; ++row) {
            const Vec3 a = duck(0, row * 7);
            const float z = a.z + .10f, y = a.y - duckR(row * 7) - .02f;
            q.box(S::Metal, 0, y - .20f, z, 2.7f, .17f, .02f, hue::blue * (1.6f - .3f * (float)row));
            for (int i = 0; i < 14; ++i) q.orb(S::Plaster, -2.5f + .385f * (float)i, y - .04f, z + .02f, .19f, .07f, .02f, hue::sky, 4, 8);
            for (float k : { -1.0f, 1.0f })
                q.box(S::Wood, k * 3.75f, a.y, z, 1.40f, .32f, .03f, row & 1 ? hue::green : hue::green * .8f);    // where they come from and go
        }
        q.box(S::Plaster, 0, 2.2f, -5.88f, 5.0f, 1.45f, .02f, hue::navy * 2);
        q.orb(S::Plaster, -3.4f, 3.05f, -5.8f, .36f, .36f, .04f, hue::cream, 7, 14);
        for (int i = 0; i < 26; ++i)
            block(q.glow(), q.f.p(-4.8f + .385f * (float)i, 2.55f + .5f * std::sin(i * 2.4f) * std::sin(i * .7f) + .35f, -5.85f), q.f.r * .02f,
                kUp * .02f, q.f.f * .01f, hue::white);
        q.solid(0, 1.0f, -4.4f, 5.0f, 1.0f, .9f);
        for (int i = 0; i < 5; ++i) {
            const float x = -4.0f + 2.0f * (float)i;
            q.bar(S::Ironwork, Vec3(x, 1.06f, -.25f), Vec3(x, 1.18f, -.25f), .02f, hue::iron);
            if (i == 2) continue;
            q.bar(S::Ironwork, Vec3(x, 1.22f, -.75f), Vec3(x, 1.22f, -.15f), .016f, hue::iron);
            q.box(S::Planks, x, 1.17f, .05f, .022f, .05f, .24f, hue::timber * 1.8f);
        }
    }
    {    // The regatta: six clowns, over each a lane with a boat, and a finish of bells.
        Hand q(s, s.fine, frameOf(Stall::Pistols));
        for (int i = 0; i < kLanes; ++i) {
            const float x = -3.25f + 1.3f * (float)i;
            q.box(S::Wood, x, .55f, -3.0f, .55f, .55f, .30f, paintOf(i));
            q.box(S::Wood, x, 2.85f, -4.4f, .5f, .75f, .03f, i & 1 ? hue::navy * 1.8f : hue::blue);
            for (int k = 1; k < 5; ++k) q.box(S::SignBoard, x, 2.1f + .3f * (float)k, -4.36f, .5f, .008f, .01f, hue::white);
            const char no[2] = { (char)('1' + i), 0 };
            q.words(no, x, .35f, -2.69f, .4f, hue::white);
            q.stool(x, .75f, paintOf(i));
            q.box(S::Ironwork, x, 1.12f, -.25f, .05f, .07f, .05f, hue::iron);
            q.turned(S::GoldLeaf, x, 3.42f, -4.25f, { { .10f, 0 }, { .08f, .06f }, { .03f, .11f }, { 0, .12f } }, hue::gold, 9);
        }
        q.solid(0, .6f, -3.0f, 4.2f, .6f, .32f);
    }
    {    // The milk round: three churns with a board on each.
        Hand q(s, s.fine, frameOf(Stall::Bottles));
        for (int i = 0; i < 3; ++i) {
            const float x = -2.0f + 2.0f * (float)i;
            q.turned(S::Brushed, x, 0, -3.6f, { { .30f, 0 }, { .30f, .65f }, { .18f, .82f }, { .20f, .95f } }, hue::steel, 12);
            q.box(S::Planks, x, 1.02f, -3.6f, .36f, .03f, .20f, hue::plank * 1.3f);
            q.solid(x, .5f, -3.6f, .3f, .5f, .2f);
        }
        for (int i = 0; i < 8; ++i) {
            q.cloth(S::Plaster, Vec3(-3.5f + .875f * (float)i, 3.4f, -5.2f), Vec3(-2.625f + .875f * (float)i, 3.4f, -5.2f),
                Vec3(-2.625f + .875f * (float)i, .1f, -5.0f), Vec3(-3.5f + .875f * (float)i, .1f, -5.0f), i & 1 ? hue::green * .8f : hue::green);
        }
        for (int i = 0; i < 9; ++i)
            q.orb(S::Moulded, -.5f + .12f * (float)(i % 5), 1.11f + .07f * (float)(i / 5), -.25f, .045f, .045f, .045f, hue::white, 5, 7);
    }
    {    // Swish: boards, hoops with nets, a cage behind, a ramp that brings the ball back.
        Hand q(s, s.fine, frameOf(Stall::Hoops));
        for (int i = 0; i < 2; ++i) {
            const Vec3 c = hoop(i);
            q.box(S::SignBoard, c.x, c.y + .28f, c.z - .36f, .65f, .45f, .03f, hue::white);
            for (float k : { -1.0f, 1.0f }) {
                q.box(S::SignBoard, c.x + k * .24f, c.y + .22f, c.z - .32f, .02f, .18f, .008f, hue::red);
                q.box(S::SignBoard, c.x, c.y + .22f + k * .18f, c.z - .32f, .25f, .02f, .008f, hue::red);
            }
            q.bar(S::Ironwork, Vec3(c.x, 0, c.z - .5f), Vec3(c.x, c.y + .3f, c.z - .5f), .05f, hue::iron);
            for (int k = 0; k < 12; ++k) {
                const float a = TWO_PI * (float)k / 12, b = TWO_PI * (float)(k + 1) / 12;
                const Vec3 p(std::sin(a), 0, std::cos(a)), r(std::sin(b), 0, std::cos(b));
                q.bar(S::Metal, c + p * kHoopR, c + r * kHoopR, .012f, hue::orange);
                q.bar(S::Moulded, c + p * kHoopR, c + r * (kHoopR * .62f) - kUp * .38f, .006f, hue::white);
                q.bar(S::Moulded, c + r * kHoopR, c + p * (kHoopR * .62f) - kUp * .38f, .006f, hue::white);
            }
        }
        q.cloth(S::Plaster, Vec3(-3.4f, .15f, -4.4f), Vec3(3.4f, .15f, -4.4f), Vec3(3.4f, .75f, -.6f), Vec3(-3.4f, .75f, -.6f), hue::green);
        for (float x = -3.4f; x < 3.5f; x += .425f) q.bar(S::Ironwork, Vec3(x, .1f, -4.55f), Vec3(x, 3.6f, -4.55f), .008f, hue::iron * 2);
        for (int i = 0; i < 4; ++i)
            q.orb(S::Plaster, -1.2f + .8f * (float)i, 1.18f, -.22f, kBasketR, kBasketR, kBasketR, i & 1 ? hue::rust * 1.5f : hue::orange, 6, 10);
    }
    {    // The strength tester: a tower with a scale of insults.
        Hand h(s, s.mid, frameOf(Stall::Striker)), q(s, s.fine, h.f);
        h.wall(S::SignBoard, 0, .2f, -1.0f, 1.3f, .2f, .9f, hue::red);
        h.wall(S::Wood, 0, 3.2f, -1.3f, .55f, 3.0f, .12f, hue::navy * 1.6f);
        for (float k : { -1.0f, 1.0f }) {
            h.box(S::Wood, k * .58f, 3.2f, -1.25f, .05f, 3.0f, .14f, hue::gold);
            q.string(Vec3(k * .58f, .8f, -1.06f), Vec3(k * .58f, 6.2f, -1.06f), .28f, k > 0 ? 0 : 1);
            h.bar(S::SignBoard, Vec3(k * 1.2f, .4f, -1.7f), Vec3(k * .4f, 4.2f, -1.42f), .05f, hue::red);
        }
        q.box(S::Brushed, 0, 3.2f, -1.16f, .04f, 2.5f, .02f, hue::steel);
        static const char* const say[6] = { "AUNTIE", "CLERK", "SWIMMER", "DOCKER", "OX", "LEGEND" };
        for (int i = 0; i < 6; ++i) {
            const float y = lerpf(kStrikerLow, kStrikerHigh, ((float)i + .55f) / 6);
            q.words(say[i], 0, y - .07f, -1.13f, .13f, bulbOf(i));
            q.box(S::GoldLeaf, 0, y + .2f, -1.15f, .5f, .012f, .012f, hue::gold);
        }
        q.turned(S::Metal, 0, kStrikerHigh + .1f, -1.05f, { { .26f, 0 }, { .20f, .12f }, { .16f, .28f }, { .05f, .36f }, { 0, .37f } },
            hue::gold * 1.2f, 14);
        h.board("RING THE BELL", 0, 6.75f, -1.15f, 1.3f, .42f, hue::red, bulbOf(0), 0);
        q.turned(S::Moulded, 0, .40f, -.55f, { { .24f, 0 }, { .24f, .10f }, { .19f, .14f }, { 0, .14f } }, hue::black * 2.4f, 14);
        q.lamp(0, 5.0f, .8f, hue::warm, 260, 11);
    }
    float x = 2965.0f;
    for (int k = 0; k < 5; ++k, x += 11.8f) kiosk(s, x, k);
    // Between the kiosks: tables under umbrellas, and what a gull would want to know about.
    for (int k = 0; k < 4; ++k) {
        Hand t(s, s.fine, Frame(Vec3(2970.9f + 11.8f * (float)k, 0, -700.9f), 0));
        t.table(0, 0, hue::steel, true, paintOf(k * 2));
        t.table(.4f, -2.2f, hue::steel, false, paintOf(k * 2 + 1));
        t.bin(-1.9f, .6f, hue::red);
    }
    for (int i = 0; i < kStalls; ++i) {
        const StallAt& b = stallAt((Stall)i);
        Hand q(s, s.fine, Frame(b.at, b.yaw));
        q.place(NyUse::Look, 0, 0, 1.4f, 1.0f, PI, b.name);
    }
}

void stallMoves(Moves& m) {
    int duckModel[3], down[3];
    for (int r = 0; r < 3; ++r)
        for (int flat = 0; flat < 2; ++flat) {
            NyPart p;
            SimpleMeshData& b = p.of(S::Metal);
            const float k = duckR(r * 7) / .165f;
            const Vec3 c = r == 0 ? hue::yellow : r == 1 ? hue::red : hue::white;
            pebble(b, Vec3(0, -.03f, 0) * k, Vec3(.165f, .10f, .03f) * k, c, 5, 10);
            pebble(b, Vec3(.11f, .09f, 0) * k, Vec3(.065f, .06f, .025f) * k, c, 5, 8);
            block(b, Vec3(.19f, .085f, 0) * k, Vec3(.035f, 0, 0) * k, Vec3(0, .014f, 0) * k, Vec3(0, 0, .012f) * k, hue::orange);
            pebble(b, Vec3(.125f, .105f, .024f) * k, Vec3(.012f, .012f, .01f) * k, hue::black, 3, 5);
            beam(b, Vec3(0, -.1f, 0) * k, Vec3(0, -.22f, 0) * k, .012f, hue::iron);
            pebble(b, Vec3(-.02f, -.03f, .03f) * k, Vec3(.05f, .05f, .008f) * k, hue::white, 4, 9);
            pebble(b, Vec3(-.02f, -.03f, .036f) * k, Vec3(.022f, .022f, .008f) * k, hue::red, 3, 7);
            (flat ? down : duckModel)[r] = m.add(std::move(p), 40);
        }
    NyPart cl;    // a clown's head, its mouth a hole
    {
        SimpleMeshData& b = cl.of(S::Plaster);
        ball(b, Vec3(0, .06f, -.12f), Vec3(.26f, .32f, .20f), hue::white, 8, 12);
        ball(b, Vec3(0, .10f, .08f), Vec3(.06f, .06f, .06f), hue::red, 5, 8);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12, c = a + TWO_PI / 12;
            beam(b, Vec3(.12f * std::sin(a), .12f * std::cos(a), .06f), Vec3(.12f * std::sin(c), .12f * std::cos(c), .06f), .03f, hue::red);
        }
        ball(b, Vec3(0, 0, .05f), Vec3(kMouthR, kMouthR, .02f), hue::black, 5, 10);
        for (float x : { -1.0f, 1.0f }) {
            ball(b, Vec3(x * .10f, .22f, .04f), Vec3(.035f, .05f, .02f), hue::blue, 4, 7);
            ball(b, Vec3(x * .27f, .18f, -.12f), Vec3(.13f, .17f, .13f), hue::orange, 5, 8);
        }
        lathe(b, Vec3(0, .34f, -.12f), { { .14f, 0 }, { .02f, .34f }, { 0, .35f } }, hue::teal, 10);
    }
    const int clown = m.add(std::move(cl), 50);
    int boat[kLanes];
    for (int i = 0; i < kLanes; ++i) {
        NyPart p;
        SimpleMeshData& b = p.of(S::Wood);
        block(b, Vec3(0, 0, 0), Vec3(.14f, 0, 0), Vec3(0, .035f, 0), Vec3(0, 0, .03f), paintOf(i));
        beam(b, Vec3(0, .03f, 0), Vec3(0, .32f, 0), .008f, hue::white);
        tri(b, Vec3(0, 0, 1), Vec3(.012f, .06f, 0), Vec3(.012f, .31f, 0), Vec3(.15f, .06f, 0), hue::white);
        tri(b, Vec3(0, 0, 1), Vec3(-.012f, .06f, 0), Vec3(-.012f, .27f, 0), Vec3(-.11f, .06f, 0), hue::white);
        boat[i] = m.add(std::move(p), 45);
    }
    NyPart bo;
    lathe(bo.of(S::Metal), Vec3(0, -.5f * kBottleHigh, 0),
        { { kBottleR, 0 }, { kBottleR, .12f }, { .028f, .18f }, { .032f, kBottleHigh - .004f }, { 0, kBottleHigh - .003f } }, hue::steel * 1.5f, 10);
    lathe(bo.of(S::Metal), Vec3(0, -.05f, 0), { { kBottleR + .002f, 0 }, { kBottleR + .002f, .04f } }, hue::red, 10);
    const int milk = m.add(std::move(bo), 45);
    int shot[(int)ShoreScene::Shot::Count];
    {
        NyPart p;
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12, c = a + TWO_PI / 12;
            beam(p.of(S::Moulded), heading(a) * kRingR, heading(c) * kRingR, .008f, hue::red);
        }
        shot[0] = m.add(std::move(p), 40);
    }
    {
        NyPart p;
        ball(p.of(S::Moulded), Vec3(), Vec3(1, 1, 1) * .045f, hue::white, 6, 9);
        for (float z : { -.02f, .02f }) lathe(p.of(S::Moulded), Vec3(0, z, 0), { { .042f, 0 }, { .042f, .004f } }, hue::red, 9);
        shot[1] = m.add(std::move(p), 40);
    }
    {
        NyPart p;
        beam(p.of(S::Brushed), Vec3(0, 0, -.06f), Vec3(0, 0, .06f), .004f, hue::steel);
        shot[2] = m.add(std::move(p), 40);
    }
    {
        NyPart p;
        ball(p.of(S::Plaster), Vec3(), Vec3(1, 1, 1) * kBasketR, hue::orange, 8, 12);
        lathe(p.of(S::Moulded), Vec3(0, -.004f, 0), { { kBasketR + .001f, 0 }, { kBasketR + .001f, .008f } }, hue::black, 14);
        shot[3] = m.add(std::move(p), 40);
    }
    int gun[2];
    {
        NyPart p;
        SimpleMeshData &b = p.of(S::Metal), &w = p.of(S::Wood);
        beam(b, Vec3(0, .02f, .05f), Vec3(0, .02f, .62f), .012f, hue::iron);
        beam(b, Vec3(0, -.012f, .05f), Vec3(0, -.012f, .52f), .010f, hue::iron);
        block(b, Vec3(0, 0, 0), Vec3(.018f, 0, 0), Vec3(0, .035f, 0), Vec3(0, 0, .10f), hue::steel);
        block(w, Vec3(0, -.04f, -.24f), Vec3(.018f, 0, 0), Vec3(0, .045f, .012f), Vec3(0, -.02f, .17f), hue::timber * 1.9f);
        block(w, Vec3(0, -.03f, .24f), Vec3(.02f, 0, 0), Vec3(0, .018f, 0), Vec3(0, 0, .12f), hue::timber * 1.9f);
        block(b, Vec3(0, .045f, .60f), Vec3(.004f, 0, 0), Vec3(0, .014f, 0), Vec3(0, 0, .006f), hue::gold);
        gun[0] = m.add(std::move(p), 30);
    }
    {
        NyPart p;
        SimpleMeshData& b = p.of(S::Plaster);
        rod(b, Vec3(0, 0, -.12f), Vec3(0, 0, .16f), .045f, .035f, hue::red, 10);
        rod(b, Vec3(0, 0, .16f), Vec3(0, 0, .26f), .014f, .010f, hue::yellow, 8);
        block(b, Vec3(0, -.09f, -.08f), Vec3(.02f, 0, 0), Vec3(0, .07f, 0), Vec3(0, 0, .03f), hue::red);
        lathe(b, Vec3(0, .04f, -.02f), { { .05f, 0 }, { .06f, .06f }, { 0, .09f } }, hue::sky, 9);
        gun[1] = m.add(std::move(p), 30);
    }
    NyPart je;
    ball(je.of(S::Metal), Vec3(), Vec3(.012f, .012f, .06f), Vec3(.6f, .75f, .85f), 3, 5);
    const int drop = m.add(std::move(je), 30);
    NyPart pu;
    block(pu.of(S::Metal), Vec3(), Vec3(.09f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, .03f), hue::red);
    const int puck = m.add(std::move(pu), 60);
    NyPart ma;
    beam(ma.of(S::Planks), Vec3(0, 0, 0), Vec3(0, 0, .95f), .018f, hue::plank * 1.3f);
    rod(ma.of(S::Planks), Vec3(0, -.16f, .95f), Vec3(0, .16f, .95f), .09f, .09f, hue::timber * 1.7f, 10);
    const int mallet = m.add(std::move(ma), 50);
    m.piece(Vec3(2993, 0, -712), 75, [=](const Now& n) {
        const ShoreScene& sc = n.scene;
        auto at = [&](Stall s, const Vec3& l, float yaw = 0, float pitch = 0, float roll = 0) {
            return pose(stallPoint(s, l), stallAt(s).yaw + yaw, pitch, roll);
        };
        for (int i = 0; i < kDucks; ++i) {
            const bool hit = sc.duckDown >> i & 1;
            const float turnBack = i / 7 == 1 ? PI : 0;
            if (duckShown(n.t, i))
                n.put(hit ? down[i / 7] : duckModel[i / 7],
                    hit ? at(Stall::Gallery, duck(n.t, i) - Vec3(0, .12f, .1f), turnBack, turnBack ? 1.35f : -1.35f)
                        : at(Stall::Gallery, duck(n.t, i), 0));
        }
        const bool play = sc.stall == (int)Stall::Pistols;
        for (int i = 0; i < kLanes; ++i) {
            n.put(clown, at(Stall::Pistols, mouth(n.t, i)));
            const float show = n.beat(23), run = play ? sc.race[i]
                                                      : clampf((show - 3) / (12.0f + 1.3f * (float)((i * 5) % 6)), 0, 1) *
                                                            (show < 21 ? 1.0f : 0.0f);    // when nobody plays, somebody else has just
            n.put(boat[i], at(Stall::Pistols, Vec3(-3.25f + 1.3f * (float)i, 2.2f + 1.05f * run, -4.32f), 0, 0, .06f * n.wave(1.5, (float)i)));
        }
        for (int i = 0; i < kBottles; ++i)
            if (sc.stall != (int)Stall::Bottles || !(sc.bottlesDown >> i & 1)) n.put(milk, at(Stall::Bottles, bottle(i)));
        for (const ShoreScene::Flying& f : sc.flying) n.put(shot[(int)f.what], f.at);
        if (sc.gun >= 0) {
            const float yaw = std::atan2(sc.gunDir.x, sc.gunDir.z), pitch = std::asin(clampf(sc.gunDir.y, -1, 1));
            n.put(gun[sc.gun & 1], pose(sc.gunAt, yaw, pitch));
            for (int i = 0; i < 26 && sc.jet > .1f; ++i) {
                const float u = ((float)i + n.beat(.05) * 20) / 26 * sc.jet;
                const float t = u / 11.0f;
                n.put(drop, pose(sc.gunAt + sc.gunDir * (.26f + u) - kUp * (4.9f * t * t), yaw, pitch));
            }
        }
        const float idle = n.beat(9), self = idle < .35f   ? .55f * smoothstep01(idle / .35f)
                                             : idle < 1.0f ? .55f * (1 - smoothstep01((idle - .35f) / .65f))
                                                           : 0;
        const bool strike = sc.stall == (int)Stall::Striker;
        n.put(puck, at(Stall::Striker, Vec3(0, lerpf(kStrikerLow, kStrikerHigh, strike ? sc.puck : self), -1.10f)));
        const float raise = strike ? sc.hammer : 0;
        n.put(mallet, strike ? at(Stall::Striker, Vec3(0, .75f + .75f * raise, .45f), PI, -.20f + 1.9f * raise)
                             : at(Stall::Striker, Vec3(.95f, .02f, -.2f), 0, HALF_PI - .12f));
    });
}
}    // namespace nyshore
}    // namespace pm
