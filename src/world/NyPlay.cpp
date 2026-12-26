// NyPlay.cpp - Pier 19 and the mover. See NyPlay.h.
#include "NyPlay.h"
#include "NyHarbourBoats.h"
#include "NyHarbourPiers.h"
#include "NyParkPlan.h"
#include "NyPlayWays.h"
#include "../game/Shops.h"

namespace pm {
namespace nyplay {
using namespace nyharbour;
namespace {
const Vec3 kBoard(.20f, .29f, .30f), kCream(.64f, .60f, .48f), kRed(.48f, .08f, .05f), kFloor(.30f, .20f, .12f), kBaize(.03f, .22f, .13f), kWalnut(.20f, .11f, .06f),
           kBrass(.52f, .37f, .12f), kConcrete(.46f, .46f, .44f), kSun(.62f, .44f, .06f);

// ================================= the tavern ==================================
void dartBoard(NyPart& p) {
    // Twenty beds, each in four pieces, in its case on the west wall.
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const float x = kDarts.x;
    rod(p.of(NySkin::Wood), kDarts - Vec3(.085f, 0, 0), kDarts - Vec3(.012f, 0, 0), .235f, .228f, Vec3(.03f, .03f, .03f), 24);
    box(p.of(NySkin::Varnished), kDarts - Vec3(.075f, 0, 0), Vec3(.015f, .62f, .56f), kWalnut * 1.4f);
    static const float r[7] = { .0159f, .099f, .107f, .162f, .170f, .0f, .0f };
    const Vec3 green(.02f, .24f, .09f), red(.52f, .04f, .03f), pale(.62f, .56f, .42f), dark(.035f, .035f, .035f);
    auto at = [&](float q, float a) { return Vec3(x, kDarts.y + q * std::cos(a), kDarts.z + q * std::sin(a)); };
    for (int i = 0; i < 20; ++i) {
        const float a = TWO_PI * ((float)i - .5f) / 20, b = a + TWO_PI / 20;
        for (int k = 0; k < 4; ++k) {
            const Vec3 c = k % 2 == 0 ? (i % 2 ? pale : dark) : (i % 2 ? green : red);
            facing(m, Vec3(1, 0, 0), at(r[k], a), at(r[k], b), at(r[k + 1], b), at(r[k + 1], a), c);
        }
        tri(m, Vec3(1, 0, 0), at(0, 0), at(.0159f, a), at(.0159f, b), green);
        tri(m, Vec3(1, 0, 0), at(0, 0) + Vec3(.001f, 0, 0), at(.0064f, a) + Vec3(.001f, 0, 0), at(.0064f, b) + Vec3(.001f, 0, 0), red);
        static const char* const no[20] = { "20", "1", "18", "4", "13", "6", "10", "15", "2", "17", "3", "19", "7", "16", "8", "11", "14", "9", "12", "5" };
        text(p.of(NySkin::Plaster), at(.198f, .5f * (a + b)) + Vec3(.001f, -.014f, 0), Vec3(1, 0, 0), .028f, no[i], pale);
    }
}
void poolTable(NyDetail& d, NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& g = p.of(NySkin::Grass);
    SimpleMeshData& b = p.of(NySkin::Plaster);
    const float L = .5f * kPoolL, W = .5f * kPoolW, y = kPool.y, rail = .14f, nose = .05f;
    box(b, kPool - kUp * .03f, Vec3(L + nose, .03f, W + nose), kBaize);
    box(w, kPool - kUp * .16f, Vec3(L + rail - .02f, .10f, W + rail - .02f), kWalnut);
    // Rails and cushions between the six pockets, a brass corner on each corner one.
    auto side = [&](float x0, float z0, float x1, float z1, const Vec3& out) {
        const Vec3 a(kPool.x + x0, y, kPool.z + z0), e(kPool.x + x1, y, kPool.z + z1), c = (a + e) * .5f, half = (e - a) * .5f;
        block(w, c + out * (.5f * (rail + nose)) + kUp * .022f, half, kUp * .022f, out * (.5f * (rail - nose)), kWalnut * 1.6f);
        block(b, c + out * (.5f * nose) + kUp * .020f, half * .985f, kUp * .018f, out * (.5f * nose), kBaize * 1.25f);
    };
    const float cc = .075f, mid = .062f;
    for (float s : { -1.0f, 1.0f }) {
        side(-L + cc, s * W, -mid, s * W, Vec3(0, 0, s));
        side(mid, s * W, L - cc, s * W, Vec3(0, 0, s));
        side(s * L, -W + cc, s * L, W - cc, Vec3(s, 0, 0));
        for (float e : { -1.0f, 0.0f, 1.0f }) {
            const Vec3 o = kPool + Vec3(e * (L + .025f), 0, s * (W + (e == 0 ? .045f : .025f)));
            lathe(b, o, { { .062f, .004f }, { 0, .004f } }, Vec3(.02f, .02f, .02f), 14);
            lathe(p.of(NySkin::Bronze), o, { { .066f, .003f }, { .080f, .045f }, { .066f, .045f } }, kBrass, 14);
        }
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 leg = kPool + Vec3(e * (L - .12f), -kPool.y + kDeckY, s * (W - .10f));
            lathe(w, leg, { { .05f, 0 }, { .07f, .05f }, { .045f, .15f }, { .075f, .36f }, { .085f, .54f } }, kWalnut * 1.3f, 10);
        }
    }
    (void)g;
    d.solid(Vec3(kPool.x, kDeckY + .42f, kPool.z), Vec3(L + rail, .42f, W + rail), Surface::Wood);
    // The lamp over it: a brass bar with three green shades.
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 lamp = kPool + kUp * .98f;
    rod(m, lamp + Vec3(-.62f, .22f, 0), lamp + Vec3(.62f, .22f, 0), .014f, .014f, kBrass, 7);
    for (float x : { -.45f, .45f }) beam(m, lamp + Vec3(x, .22f, 0), Vec3(kPool.x + x, kDeckY + 3.4f, kPool.z), .006f, kBrass);
    for (float x : { -.56f, 0.0f, .56f }) {
        lathe(m, lamp + Vec3(x, 0, 0), { { .19f, 0 }, { .15f, .07f }, { .04f, .15f }, { .02f, .22f } }, Vec3(.03f, .26f, .13f), 14);
        lathe(p.glow, lamp + Vec3(x, .01f, 0), { { 0, -.03f }, { .06f, 0 }, { .05f, .04f } }, Vec3(.85f, .70f, .44f), 10);
    }
    d.lamps.push_back({ lamp, Vec3(1, .82f, .55f), 150, 8, 70, 24 });
}
void cabinet(NyDetail& d, NyPart& p) {
    // Two games in one box: a dark side panel cut like a wave, a marquee, a hood over the tube.
    const Vec3 o = kArcade, panel(.05f, .06f, .16f), edge(.60f, .10f, .30f);
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    static const float cut[8][2] = { { .40f, 0 }, { -.38f, 0 }, { -.38f, .78f }, { -.44f, .92f }, { -.10f, 1.06f }, { -.02f, 1.52f }, { -.30f, 1.62f }, { -.30f, 1.86f } };
    for (float s : { -1.0f, 1.0f }) {
        for (int i = 1; i + 1 < 8; ++i)                                  // a fan from the back corner
            for (float k : { -1.0f, 1.0f })
                tri(w, Vec3(k, 0, 0), o + Vec3(s * .35f + k * .012f, cut[0][1], cut[0][0]), o + Vec3(s * .35f + k * .012f, cut[i][1], cut[i][0]), o + Vec3(s * .35f + k * .012f, cut[i + 1][1], cut[i + 1][0]), panel);
        for (float k : { -1.0f, 1.0f }) tri(w, Vec3(k, 0, 0), o + Vec3(s * .35f + k * .012f, 0, .40f), o + Vec3(s * .35f + k * .012f, 1.86f, -.30f), o + Vec3(s * .35f + k * .012f, 1.86f, .40f), panel);
        for (int i = 1; i + 1 < 8; ++i) beam(m, o + Vec3(s * .35f, cut[i][1], cut[i][0]), o + Vec3(s * .35f, cut[i + 1][1], cut[i + 1][0]), .015f, edge);
    }
    box(w, o + Vec3(0, .94f, .20f), Vec3(.338f, .92f, .19f), panel * .6f);
    box(w, o + Vec3(0, .40f, -.18f), Vec3(.338f, .38f, .18f), panel * .8f);
    block(m, o + Vec3(0, .96f, -.26f), Vec3(.338f, 0, 0), Vec3(0, .012f, -.005f), Vec3(0, .062f, .165f), Vec3(.08f, .08f, .09f));
    rod(m, o + Vec3(-.17f, .95f, -.28f), o + Vec3(-.17f, 1.03f, -.29f), .006f, .006f, Vec3(.6f, .6f, .6f), 6);
    ball(m, o + Vec3(-.17f, 1.045f, -.29f), Vec3(.018f, .018f, .018f), edge, 5, 8);
    for (int i = 0; i < 2; ++i) lathe(m, o + Vec3(.08f + .10f * (float)i, .955f, -.28f), { { .018f, 0 }, { .016f, .016f }, { 0, .018f } }, i ? kSun : edge, 9);
    facing(p.glow, Vec3(0, .15f, -1), o + Vec3(-.27f, 1.10f, -.085f), o + Vec3(.27f, 1.10f, -.085f), o + Vec3(.27f, 1.48f, -.02f), o + Vec3(-.27f, 1.48f, -.02f), Vec3(.10f, .26f, .42f));
    for (int i = 0; i < 9; ++i) facing(p.glow, Vec3(0, .15f, -1), o + Vec3(-.25f + .055f * (float)i, 1.12f, -.092f), o + Vec3(-.215f + .055f * (float)i, 1.12f, -.092f),
                                       o + Vec3(-.215f + .055f * (float)i, 1.16f + .022f * (float)((i * 5) % 9), -.092f + .007f * (float)((i * 5) % 9) * .5f), o + Vec3(-.25f + .055f * (float)i, 1.16f + .022f * (float)((i * 5) % 9), -.092f + .007f * (float)((i * 5) % 9) * .5f), Vec3(.75f, .50f, .16f));
    box(p.glow, o + Vec3(0, 1.74f, -.305f), Vec3(.325f, .10f, .012f), Vec3(.80f, .30f, .12f));
    text(m, o + Vec3(0, 1.71f, -.319f), Vec3(0, 0, -1), .062f, "SWITCHYARD", Vec3(.03f, .03f, .05f));
    d.solid(o + kUp * .93f, Vec3(.37f, .93f, .43f), Surface::Wood);
}
void tavern(Quay& q) {
    const float D = kDeckY, high = 3.4f, x0 = kBarX0, x1 = kBarX1, z0 = kBarZ0, z1 = kBarZ1, t = .26f;
    const Vec3 mid(.5f * (x0 + x1), D, .5f * (z0 + z1));
    NyPart& p = q.big.at(mid);
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    // Clapboard, the door and four windows to the walk, more to the river and the street.
    const std::vector<Hole> south = { { 1.0f, 3.2f, .9f, 2.5f }, { 4.2f, 6.4f, .9f, 2.5f }, { 8.0f, 9.7f, 0, 2.5f }, { 11.2f, 13.4f, .9f, 2.5f }, { 14.4f, 16.6f, .9f, 2.5f } };
    wall(q.d, w, Vec3(x0, D, z0), Vec3(1, 0, 0), x1 - x0, high, t, south, kBoard, Surface::Wood);
    wall(q.d, w, Vec3(x0, D, z1), Vec3(1, 0, 0), x1 - x0, high, t, { { 6.0f, 8.2f, .9f, 2.5f }, { 9.4f, 11.6f, .9f, 2.5f } }, kBoard, Surface::Wood);
    wall(q.d, w, Vec3(x0, D, z0 + .5f * t), Vec3(0, 0, 1), z1 - z0 - t, high, t, { { 1.4f, 3.6f, .9f, 2.5f } }, kBoard, Surface::Wood);
    wall(q.d, w, Vec3(x1, D, z0 + .5f * t), Vec3(0, 0, 1), z1 - z0 - t, high, t, {}, kBoard, Surface::Wood);
    auto window = [&](const Vec3& foot, const Vec3& r, const Hole& h) {
        const Vec3 o = cross(kUp, r);
        for (float x : { h.x0 + .04f, .5f * (h.x0 + h.x1), h.x1 - .04f }) beam(m, foot + r * x + kUp * h.y0, foot + r * x + kUp * h.y1, .03f, kCream);
        for (float y : { h.y0 + .03f, .5f * (h.y0 + h.y1), h.y1 - .03f }) beam(m, foot + r * h.x0 + kUp * y, foot + r * h.x1 + kUp * y, .03f, kCream);
        for (float s : { -1.0f, 1.0f }) block(w, foot + r * (.5f * (h.x0 + h.x1)) + kUp * (h.y0 - .05f) + o * (s * .20f), r * (.5f * (h.x1 - h.x0) + .08f), kUp * .04f, o * .07f, kCream);
        q.d.solid(foot + r * (.5f * (h.x0 + h.x1)) + kUp * (.5f * (h.y0 + h.y1)), Vec3(std::fabs(r.x) * .5f * (h.x1 - h.x0) + .05f, .5f * (h.y1 - h.y0), std::fabs(r.z) * .5f * (h.x1 - h.x0) + .05f), Surface::Glass);
    };
    for (const Hole& h : south) if (h.y0 > 0) window(Vec3(x0, D, z0), Vec3(1, 0, 0), h);
    for (const Hole& h : { Hole{ 6.0f, 8.2f, .9f, 2.5f }, Hole{ 9.4f, 11.6f, .9f, 2.5f } }) window(Vec3(x0, D, z1), Vec3(1, 0, 0), h);
    window(Vec3(x0, D, z0 + .5f * t), Vec3(0, 0, 1), { 1.4f, 3.6f, .9f, 2.5f });
    // Boards along the outside, a door case, a ceiling, a low gabled roof with eaves.
    for (float y = .28f; y < .88f; y += .28f)
        for (float s : { -1.0f, 1.0f }) beam(w, Vec3(x0, D + y, s < 0 ? z0 - .5f * t - .01f : z1 + .5f * t + .01f), Vec3(s < 0 ? x0 + 7.9f : x1, D + y, s < 0 ? z0 - .5f * t - .01f : z1 + .5f * t + .01f), .012f, kBoard * .7f);
    for (float x : { 7.95f, 9.75f }) box(w, Vec3(x0 + x, D + 1.27f, z0), Vec3(.07f, 1.27f, .5f * t + .04f), kCream);
    box(w, Vec3(x0 + 8.85f, D + 2.58f, z0), Vec3(1.05f, .09f, .5f * t + .06f), kCream);
    facing(w, -kUp, Vec3(x0 + .1f, D + high - .01f, z0 + .1f), Vec3(x1 - .1f, D + high - .01f, z0 + .1f), Vec3(x1 - .1f, D + high - .01f, z1 - .1f), Vec3(x0 + .1f, D + high - .01f, z1 - .1f), kCream * .7f);
    q.d.solid(mid + kUp * (high + .5f), Vec3(.5f * (x1 - x0) + .2f, .5f, .5f * (z1 - z0) + .2f), Surface::Wood);
    const float e = .8f, rise = 2.1f, y0 = D + high - .12f, zc = mid.z;
    for (float s : { -1.0f, 1.0f })
        for (float k : { 1.0f, -1.0f })
            facing(m, Vec3(0, 1, s * .4f) * k, Vec3(x0 - e, y0 - .03f * (1 - k), zc + s * (.5f * (z1 - z0) + e)), Vec3(x1 + e, y0 - .03f * (1 - k), zc + s * (.5f * (z1 - z0) + e)),
                   Vec3(x1 + e, y0 + rise - .03f * (1 - k), zc), Vec3(x0 - e, y0 + rise - .03f * (1 - k), zc), k > 0 ? Vec3(.16f, .20f, .20f) : kCream * .8f);
    for (float x : { x0 - .13f, x1 + .13f }) tri(w, Vec3(x < mid.x ? -1.0f : 1.0f, 0, 0), Vec3(x, D + high, z0 - .1f), Vec3(x, D + high, z1 + .1f), Vec3(x, y0 + rise - .1f, zc), kBoard * 1.1f);
    // The sign: a board on the eave over the door.
    box(w, Vec3(x0 + 8.85f, D + 3.05f, z0 - .24f), Vec3(2.9f, .30f, .04f), kRed * .5f);
    text(m, Vec3(x0 + 8.85f, D + 2.88f, z0 - .29f), Vec3(0, 0, -1), .34f, "THE SLIP TAVERN", Vec3(.66f, .56f, .32f), .008f);

    // Inside: a planked floor, a wainscot, the bar along the east wall with its shelves.
    for (int i = 0; i < 24; ++i) facing(w, kUp, Vec3(x0 + .13f, D + .012f, z0 + .13f + .40f * (float)i), Vec3(x1 - .13f, D + .012f, z0 + .13f + .40f * (float)i),
                                        Vec3(x1 - .13f, D + .012f, z0 + .52f + .40f * (float)i), Vec3(x0 + .13f, D + .012f, z0 + .52f + .40f * (float)i), kFloor * pick(q.rng, .8f, 1.15f));
    const float bx = 795.2f, b0 = z0 + .6f, b1 = z0 + 6.8f;
    box(w, Vec3(bx, D + .52f, .5f * (b0 + b1)), Vec3(.28f, .52f, .5f * (b1 - b0)), kWalnut * 1.3f);
    box(w, Vec3(bx - .06f, D + 1.07f, .5f * (b0 + b1)), Vec3(.40f, .03f, .5f * (b1 - b0) + .06f), kWalnut * 2.0f);
    rod(m, Vec3(bx - .42f, D + .20f, b0), Vec3(bx - .42f, D + .20f, b1), .022f, .022f, kBrass, 7);
    q.d.solid(Vec3(bx - .04f, D + .55f, .5f * (b0 + b1)), Vec3(.40f, .55f, .5f * (b1 - b0) + .05f), Surface::Wood);
    for (int i = 0; i < 6; ++i) {
        const float z = b0 + .6f + (b1 - b0 - 1.2f) * (float)i / 5;
        if (i != 2) {
            lathe(m, Vec3(bx - .82f, D, z), { { .18f, 0 }, { .16f, .03f }, { .03f, .06f }, { .03f, .70f }, { .17f, .73f } }, kBlack * 2, 10);
            lathe(p.of(NySkin::Moulded), Vec3(bx - .82f, D + .73f, z), { { .18f, 0 }, { .17f, .05f }, { 0, .06f } }, kRed, 12);
        }
        if (i < 3) rod(m, Vec3(bx - .02f, D + 1.10f, z + 1.6f), Vec3(bx - .02f, D + 1.45f, z + 1.6f), .02f, .03f, i == 1 ? kRed : i ? kSun : kCream, 7);      // taps
    }
    const float sx = x1 - .30f;
    box(w, Vec3(sx, D + .45f, .5f * (b0 + b1)), Vec3(.17f, .45f, .5f * (b1 - b0)), kWalnut);
    for (int s = 0; s < 3; ++s) {
        const float y = D + .92f + .46f * (float)s;
        box(w, Vec3(sx, y, .5f * (b0 + b1)), Vec3(.17f, .02f, .5f * (b1 - b0)), kWalnut * 1.6f);
        for (float z = b0 + .1f; z < b1 - .05f; z += .125f) {
            if (rnd(q.rng) < .15f) continue;
            const Vec3 glassy[5] = { Vec3(.05f, .16f, .06f), Vec3(.30f, .14f, .03f), Vec3(.40f, .42f, .40f), Vec3(.22f, .05f, .03f), Vec3(.06f, .10f, .20f) };
            const float h = pick(q.rng, .20f, .30f), r = pick(q.rng, .030f, .042f);
            lathe(q.fine.at(mid).of(NySkin::Metal), Vec3(sx, y + .02f, z), { { r, 0 }, { r, h * .62f }, { r * .35f, h * .76f }, { r * .33f, h }, { 0, h } }, glassy[dice(q.rng, 5)], 7);
        }
    }
    facing(m, Vec3(-1, 0, 0), Vec3(x1 - .14f, D + .95f, b0), Vec3(x1 - .14f, D + .95f, b1), Vec3(x1 - .14f, D + 2.3f, b1), Vec3(x1 - .14f, D + 2.3f, b0), Vec3(.34f, .40f, .43f));
    q.d.solid(Vec3(sx, D + 1.1f, .5f * (b0 + b1)), Vec3(.18f, 1.1f, .5f * (b1 - b0)), Surface::Wood);
    // Two tables by the windows, cues on the wall, a chalked slate by the darts, a mark to throw from.
    for (float x : { x0 + 2.1f, x0 + 5.3f }) {
        const Vec3 o(x, D, z0 + 1.15f);
        lathe(w, o, { { .26f, 0 }, { .22f, .04f }, { .045f, .09f }, { .045f, .68f }, { .12f, .72f }, { .42f, .73f }, { .42f, .76f }, { 0, .76f } }, kWalnut * 1.7f, 16);
        q.d.solid(o + kUp * .38f, Vec3(.34f, .38f, .34f), Surface::Wood);
        for (float s : { -.75f, .75f }) {
            box(w, o + Vec3(s, .44f, 0), Vec3(.20f, .025f, .20f), kWalnut * 1.4f);
            for (float a : { -.17f, .17f }) for (float b : { -.17f, .17f }) beam(w, o + Vec3(s + a, 0, b), o + Vec3(s + a, .44f, b), .018f, kWalnut);
            block(w, o + Vec3(s * 1.25f, .70f, 0), Vec3(.018f, 0, 0), kUp * .24f, Vec3(0, 0, .19f), kWalnut * 1.4f);
        }
    }
    for (int i = 0; i < 6; ++i) rod(w, Vec3(x0 + 12.4f + .10f * (float)i, D + .35f, z1 - .18f), Vec3(x0 + 12.4f + .10f * (float)i, D + 1.78f, z1 - .18f), .014f, .006f, i & 1 ? kWalnut * 2 : kFloor * 1.6f, 6);
    for (float y : { .55f, 1.45f }) box(w, Vec3(x0 + 12.65f, D + y, z1 - .16f), Vec3(.36f, .025f, .03f), kWalnut);
    box(w, Vec3(x0 + .16f, D + 1.75f, kDarts.z - 1.05f), Vec3(.025f, .42f, .30f), Vec3(.03f, .035f, .035f));
    box(p.of(NySkin::Bronze), Vec3(kDarts.x + 2.37f, D + .022f, kDarts.z), Vec3(.03f, .006f, .45f), kBrass);
    dartBoard(p);
    poolTable(q.d, p);
    cabinet(q.d, p);
    q.d.lamps.push_back({ Vec3(bx - .7f, D + 2.6f, z0 + 3.6f), Vec3(1, .74f, .44f), 120, 9, 80, 22 });
    q.d.lamps.push_back({ kDarts + Vec3(1.2f, .9f, 0), Vec3(1, .86f, .62f), 80, 6, 60, 26 });
    for (float z : { z0 + 1.9f, z0 + 3.7f, z0 + 5.5f }) lathe(p.glow, Vec3(bx - .1f, D + 2.35f, z), { { 0, 0 }, { .10f, .05f }, { .11f, .15f }, { .04f, .24f } }, Vec3(.85f, .60f, .30f), 10);
    for (float z : { z0 + 1.9f, z0 + 3.7f, z0 + 5.5f }) beam(m, Vec3(bx - .1f, D + 2.59f, z), Vec3(bx - .1f, D + high, z), .006f, kBrass);
    lathe(p.glow, kDarts + Vec3(.55f, .62f, 0), { { 0, 0 }, { .06f, .04f }, { .04f, .12f } }, Vec3(.85f, .74f, .50f), 9);
    NyRoom room;
    room.lo = Vec3(x0 + .13f, D, z0 + .13f); room.hi = Vec3(x1 - .13f, D + high, z1 - .13f);
    room.ambient = .28f; room.muffle = .55f;
    std::snprintf(room.name, sizeof room.name, "The Slip Tavern");
    q.d.rooms.push_back(room);
    NyPlace bar;
    bar.use = NyUse::Shop; bar.id = (int)ShopKind::Bar;
    bar.pos = Vec3(bx - .82f, D, b0 + .6f + (b1 - b0 - 1.2f) * .4f);
    bar.yaw = HALF_PI; bar.radius = 1.3f;
    std::snprintf(bar.name, sizeof bar.name, "The Slip Tavern");
    q.d.places.push_back(bar);
    lampPost(q.d, p, Vec3(x0 + 7.0f, D, z0 - 1.0f), 3.6f, kRailing);
    q.d.labels.push_back({ "The Slip Tavern", mid, 2 });
}

// ============================== the rest of the pier ============================
void wallCourt(Quay& q) {
    const float D = kDeckY;
    const Vec3 c(kWallX + .16f, D + .5f * kWallHigh, kWallZ);
    NyPart& p = q.big.at(c);
    box(p.of(NySkin::Pavement), c, Vec3(.16f, .5f * kWallHigh, kWallHalf), kConcrete * 1.1f);
    q.d.solid(c, Vec3(.16f, .5f * kWallHigh, kWallHalf));
    for (float s : { -1.0f, 1.0f }) block(p.of(NySkin::Pavement), c + Vec3(.62f, -.9f, s * 1.7f), Vec3(.46f, -.02f, 0), Vec3(0, 1.5f, 0), Vec3(0, 0, .14f), kConcrete * .8f);
    // Something somebody painted on the back: the bridge at sundown, in flat colours.
    SimpleMeshData& paint = p.of(NySkin::Plaster);
    const float x = kWallX + .328f;
    auto patch = [&](float z0, float y0, float z1, float y1, const Vec3& col, float off) { facing(paint, Vec3(1, 0, 0), Vec3(x + off, D + y0, kWallZ + z0), Vec3(x + off, D + y0, kWallZ + z1), Vec3(x + off, D + y1, kWallZ + z1), Vec3(x + off, D + y1, kWallZ + z0), col); };
    patch(-2.9f, .15f, 2.9f, 1.3f, Vec3(.05f, .14f, .22f), 0);
    patch(-2.9f, 1.3f, 2.9f, 3.0f, Vec3(.62f, .26f, .08f), 0);
    patch(-2.9f, 3.0f, 2.9f, 4.75f, Vec3(.34f, .10f, .18f), 0);
    for (int i = 0; i < 14; ++i) { const float a = PI * (float)i / 14, b = PI * (float)(i + 1) / 14; tri(paint, Vec3(1, 0, 0), Vec3(x + .008f, D + 1.3f, kWallZ), Vec3(x + .008f, D + 1.3f + .9f * std::sin(a), kWallZ + .9f * std::cos(a)), Vec3(x + .008f, D + 1.3f + .9f * std::sin(b), kWallZ + .9f * std::cos(b)), Vec3(.72f, .50f, .10f)); }
    for (float z : { -1.6f, 1.6f }) { patch(z - .16f, .9f, z - .07f, 3.9f, Vec3(.03f, .03f, .05f), .016f); patch(z + .07f, .9f, z + .16f, 3.9f, Vec3(.03f, .03f, .05f), .016f); patch(z - .16f, 3.2f, z + .16f, 3.35f, Vec3(.03f, .03f, .05f), .018f); }
    patch(-2.9f, 1.55f, 2.9f, 1.68f, Vec3(.03f, .03f, .05f), .020f);
    // The court: a slab, the side lines, the short line half way and the long line.
    SimpleMeshData& f = q.of(c, NySkin::Pavement);
    facing(f, kUp, Vec3(kWallX - kWallCourt - 1.4f, D + .012f, kWallZ - 3.9f), Vec3(kWallX, D + .012f, kWallZ - 3.9f), Vec3(kWallX, D + .012f, kWallZ + 3.9f), Vec3(kWallX - kWallCourt - 1.4f, D + .012f, kWallZ + 3.9f), Vec3(.13f, .22f, .20f));
    auto line = [&](float x0, float z0, float x1, float z1) { facing(paint, kUp, Vec3(kWallX - x0, D + .024f, kWallZ + z0), Vec3(kWallX - x1, D + .024f, kWallZ + z0), Vec3(kWallX - x1, D + .024f, kWallZ + z1), Vec3(kWallX - x0, D + .024f, kWallZ + z1), Vec3(.64f, .62f, .52f)); };
    for (float s : { -1.0f, 1.0f }) line(0, s * kWallHalf - .025f, kWallCourt, s * kWallHalf + .025f);
    line(4.9f, -kWallHalf, 4.95f, kWallHalf);
    line(kWallCourt, -kWallHalf, kWallCourt + .05f, kWallHalf);
}
void landingPad(Quay& q) {
    const float y = kPad.y;
    NyPart& p = q.big.at(kPad);
    SimpleMeshData& s = p.of(NySkin::Pavement);
    SimpleMeshData& paint = p.of(NySkin::Plaster);
    auto flat = [&](SimpleMeshData& m, float x0, float z0, float x1, float z1, float h, const Vec3& c) { facing(m, kUp, kPad + Vec3(x0, h, z0), kPad + Vec3(x1, h, z0), kPad + Vec3(x1, h, z1), kPad + Vec3(x0, h, z1), c); };
    flat(s, -kPadHalf, -kPadHalf, kPadHalf, kPadHalf, -.010f, Vec3(.15f, .16f, .17f));
    for (float k : { -1.0f, 1.0f }) { flat(paint, -kPadHalf, k * (kPadHalf - .15f) - .12f, kPadHalf, k * (kPadHalf - .15f) + .12f, 0, Vec3(.62f, .62f, .58f)); flat(paint, k * (kPadHalf - .15f) - .12f, -kPadHalf + .3f, k * (kPadHalf - .15f) + .12f, kPadHalf - .3f, 0, Vec3(.62f, .62f, .58f)); }
    for (int i = 0; i < 32; ++i) {
        const Vec3 a = heading(TWO_PI * (float)i / 32), b = heading(TWO_PI * (float)(i + 1) / 32);
        facing(paint, kUp, kPad + a * 4.6f, kPad + b * 4.6f, kPad + b * 5.0f, kPad + a * 5.0f, kSun);
    }
    flat(paint, -1.4f, -1.3f, 1.4f, -.8f, 0, Vec3(.66f, .66f, .62f)); flat(paint, -1.4f, .8f, 1.4f, 1.3f, 0, Vec3(.66f, .66f, .62f)); flat(paint, -.25f, -.8f, .25f, .8f, 0, Vec3(.66f, .66f, .62f));
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 12, k = kPadHalf / std::max(std::fabs(std::sin(a)), std::fabs(std::cos(a))) - .35f;
        const Vec3 o = Vec3(kPad.x, y, kPad.z) + heading(a) * k;
        lathe(p.of(NySkin::Enamel), o, { { .11f, 0 }, { .09f, .05f } }, kBlack * 2, 8);
        lathe(p.glow, o, { { .06f, .05f }, { .05f, .10f }, { 0, .12f } }, i & 1 ? Vec3(.10f, .70f, .25f) : Vec3(.80f, .60f, .20f), 7);
    }
    // The office, its sign, a wind sock at the corner.
    const Vec3 o(872.0f, kDeckY, kPierZ + 9.6f);
    NyPart& h = q.big.at(o);
    SimpleMeshData& w = h.of(NySkin::Wood);
    SimpleMeshData& m = h.of(NySkin::Metal);
    box(w, o + kUp * 1.3f, Vec3(2.2f, 1.3f, 1.4f), kCream);
    box(m, o + kUp * 2.68f, Vec3(2.6f, .08f, 1.8f), Vec3(.12f, .20f, .30f));
    box(m, o + Vec3(-.4f, 1.55f, -1.42f), Vec3(1.2f, .55f, .02f), kPane);
    for (float x : { -1.6f, .8f }) beam(m, o + Vec3(x, 1.0f, -1.45f), o + Vec3(x, 2.1f, -1.45f), .03f, kWhite);
    box(w, o + Vec3(-.4f, .98f, -1.55f), Vec3(1.3f, .03f, .18f), kWalnut * 1.8f);
    box(w, o + Vec3(1.5f, 1.02f, -1.43f), Vec3(.42f, 1.02f, .03f), Vec3(.12f, .20f, .30f));
    text(m, o + Vec3(0, 2.24f, -1.44f), Vec3(0, 0, -1), .26f, "SKY TOURS", Vec3(.12f, .20f, .30f));
    q.d.solid(o + kUp * 1.38f, Vec3(2.2f, 1.38f, 1.45f), Surface::Wood);
    const Vec3 pole(898.8f, kDeckY, kPierZ + 11.6f);
    rod(m, pole, pole + kUp * 5.2f, .05f, .035f, kWhite, 8);
    for (int i = 0; i < 4; ++i) rod(h.of(NySkin::Moulded), pole + Vec3(.10f + .38f * (float)i, 5.05f - .05f * (float)i, .30f * .38f * (float)i), pole + Vec3(.48f + .38f * (float)i, 5.0f - .05f * (float)i, .30f * .38f * (float)(i + 1)), .20f - .035f * (float)i, .165f - .035f * (float)i, i & 1 ? kWhite : Vec3(.66f, .22f, .03f), 9);
    q.d.solid(pole + kUp * 2.6f, Vec3(.07f, 2.6f, .07f), Surface::Metal);
    q.d.labels.push_back({ "Sky Tours", kPad, 2 });
}
void hireFloat(Quay& q) {
    const float F = kWater + .5f, z1 = kPierZ - kPierHalf, z0 = z1 - 4.0f, D = kDeckY;
    const Vec3 c(853, F, z0 - 1.5f);
    stairs(q.d, q.of(c, NySkin::Planks), Vec3(848, F, z0), Vec3(0, 0, 1), 2.2f, D - F, 4.0f, 6, kTimber * 1.6f, F - .5f, Surface::Wood);
    for (float s : { -1.1f, 1.1f }) railing(q.small(c, NySkin::Enamel), Vec3(848 + s, D, z1), Vec3(848 + s, F, z0), 1.0f, 1.0f, kWhite * .8f, 2);
    box(q.of(c, NySkin::Pavement), c - kUp * .40f, Vec3(9, .32f, 1.5f), Vec3(.36f, .37f, .36f));
    for (int i = 0; i < 18; ++i) facing(q.of(c, NySkin::Planks), kUp, Vec3(844.02f + (float)i, F, z0 - 3), Vec3(844.98f + (float)i, F, z0 - 3), Vec3(844.98f + (float)i, F, z0), Vec3(844.02f + (float)i, F, z0), kTimber * pick(q.rng, 1.4f, 1.9f));
    q.d.solid(Vec3(c.x, F - .6f, c.z), Vec3(9, .6f, 1.5f), Surface::Wood);
    for (float x : { 844.4f, 861.6f }) {
        rod(q.of(c, NySkin::Enamel), Vec3(x, kBed, z0 + .25f), Vec3(x, kWater + 3.0f, z0 + .25f), .17f, .17f, kBlack * 2, 8);
        lathe(q.of(c, NySkin::Enamel), Vec3(x, kWater + 3.0f, z0 + .25f), { { .2f, 0 }, { 0, .3f } }, kWhite, 8);
    }
    for (float x : { 849.5f, 856.0f }) box(q.small(c, NySkin::Enamel), Vec3(x, F + .06f, z0 - 2.8f), Vec3(.16f, .035f, .04f), kBlack * 2);
    const Vec3 b(860.0f, F, z0 - .5f);                                 // what it costs, on a post
    rod(q.small(c, NySkin::SignBoard), b, b + kUp * 1.9f, .05f, .05f, kWhite, 7);
    box(q.small(c, NySkin::Wood), b + kUp * 1.65f, Vec3(.62f, .22f, .03f), Vec3(.05f, .16f, .30f));
    text(q.small(c, NySkin::Enamel), b + Vec3(0, 1.59f, -.035f), Vec3(0, 0, -1), .125f, "BOAT HIRE", kWhite);
}
}
}

void buildNyPlay(const NewYork& city, const RoadNet&, NyDetail& out) {
    using namespace nyplay;
    Quay q{ city, out };
    q.rng = 0x19A7u;
    const float D = kDeckY, z = kPierZ, h = kPierHalf;
    q.entry(z, 2.65f, "PIER 19", Vec3(.05f, .15f, .22f));
    q.deck(kPierX, kPierEnd, z - h, z + h, true, kTimber * 1.45f);
    q.railRun(Vec3(kPierX, D, z + h - .3f), Vec3(kPierEnd, D, z + h - .3f), {});
    q.railRun(Vec3(kPierX, D, z - h + .3f), Vec3(kPierEnd, D, z - h + .3f), { { 80.9f, 83.1f } });
    // The excursion boat's gate stays shut while she is away: a yellow leaf in the end rail.
    q.railRun(Vec3(kPierEnd - .3f, D, z - h + .3f), Vec3(kPierEnd - .3f, D, z + h - .3f), {});
    q.railRun(Vec3(kPierX + .2f, D, z - h + .3f), Vec3(kPierX + .2f, D, z + h - .3f), { { h - 3.9f, h + 3.3f } });
    for (int i = 0; i < 9; ++i) beam(q.small(kTourGate, NySkin::Metal), Vec3(kPierEnd - .3f, D + .15f, z - .8f + .2f * (float)i), Vec3(kPierEnd - .3f, D + 1.25f, z - .8f + .2f * (float)i), .022f, kSun);
    for (float s : { -1.4f, 1.4f }) {
        const Vec3 p(kPierEnd - .55f, D, z + s);
        rod(q.of(p, NySkin::Enamel), p, p + kUp * 3.1f, .06f, .06f, kWhite, 8);
        q.d.solid(p + kUp * 1.5f, Vec3(.07f, 1.5f, .07f), Surface::Metal);
    }
    box(q.of(kTourGate, NySkin::Metal), Vec3(kPierEnd - .55f, D + 2.95f, z), Vec3(.04f, .24f, 1.5f), Vec3(.05f, .16f, .36f));
    text(q.of(kTourGate, NySkin::Enamel), Vec3(kPierEnd - .60f, D + 2.85f, z), Vec3(-1, 0, 0), .24f, "EXCURSIONS", kWhite);
    tavern(q);
    wallCourt(q);
    landingPad(q);
    hireFloat(q);
    for (float x : { 804.0f, 836.0f, 868.0f }) lampPost(q.d, q.big.at(Vec3(x, D, z + 1.2f)), Vec3(x, D, z + 1.2f), 4.2f, kRailing);
    for (float x : { 808.0f, 818.0f, 832.0f, 842.0f, 852.0f }) bench(q.d, q.fine.at(Vec3(x, D, z)), Vec3(x, D, z + 11.4f), PI, kTimber * 1.7f, kBlack);
    for (float x : { 806.0f, 814.0f }) bench(q.d, q.fine.at(Vec3(x, D, z)), Vec3(x, D, z - 3.4f), PI, kTimber * 1.7f, kBlack);
    for (float x : { 830.0f, 846.0f, 862.0f }) q.bollard(Vec3(x, D, z + h - 1.0f));
    q.d.labels.push_back({ "Pier 19", Vec3(834, 0, z), 2 });
    q.big.into(out);
    q.fine.into(out);
}

// ==================================== the mover ================================
namespace {
using namespace nyplay;
struct PlayMover : NyPlayMover {
    PlayScene now;
    int tourBoat, tourWake, body, blades, motor, engine, motorWake, row, oars, basket, hand, net, man[16], shot[16], stick, arrow, rod_, line, bob;
    int add(NyPart&& p, float range) {
        models.emplace_back();
        models.back().part = std::move(p);
        models.back().part.range = range;
        return (int)models.size() - 1;
    }
    void put(int model, const Mat4& m) { models[(size_t)model].at.push_back(m); }

    PlayMover() {
        tourBoat = add(sightseer(), 0);
        tourWake = add(wake(34, 8.4f), 600);
        body = add(helicopter(Vec3(.46f, .07f, .05f)), 0);
        blades = add(rotor(), 0);
        motor = add(motorBoat(), 0);
        engine = add(outboard(), 160);
        motorWake = add(wake(6.2f, 2.2f), 300);
        row = add(nypark::rowboat(Vec3(.62f, .58f, .46f), false), 170);
        oars = add(oar(), 140);
        basket = add(basketball(), 120);
        hand = add(handball(), 60);
        net = add(hoopNet(), 60);
        for (int i = 0; i < 16; ++i) man[i] = add(chessPiece(i % 8 + 1, i < 8), 30);
        for (int i = 0; i < 16; ++i) shot[i] = add(poolBall(i), 30);
        stick = add(cue(), 30);
        arrow = add(dart(), 20);
        rod_ = add(rodPart(), 60);
        line = add([] { NyPart p; rod(p.of(NySkin::Metal), Vec3(), Vec3(0, 0, 1), .0016f, .0016f, Vec3(.5f, .5f, .48f), 3); return p; }(), 40);
        bob = add(fishFloat(), 60);
    }
    void show(const PlayScene& s) override { now = s; }

    static Mat4 aimed(const Vec3& from, const Vec3& dir) { return pose(from, std::atan2(dir.x, dir.z), std::asin(clampf(dir.y, -1.0f, 1.0f))); }
    void foam(int model, const Mat4& at, float k) {
        const Vec3 p = transformPoint(at, Vec3()), f = transformPoint(at, Vec3(0, 0, 1)) - p;
        k = saturate(k);
        put(model, matScale(Vec3(1, std::max(k, .02f), 1)) * pose(p - kUp * (.02f + .3f * (1 - k)), std::atan2(f.x, f.z)));
    }
    void update(double t, float, const Vec3&) override {
        for (NyModel& m : models) m.at.clear();
        const Craft b = tour(t), h = copter(t);
        put(tourBoat, b.at);
        foam(tourWake, b.at, b.speed / 5.0f);
        put(body, h.at);
        const float spin = (float)(TWO_PI * (t / .163 - std::floor(t / .163)));
        put(blades, pose(Vec3(), spin) * h.at);
        if (now.motor.shown) {
            put(motor, now.motor.at);
            put(engine, pose(Vec3(0, .42f, -3.20f), -now.wheel) * now.motor.at);
            if (now.motor.wake > .02f) foam(motorWake, now.motor.at, now.motor.wake);
        }
        if (now.rowing.shown) {
            put(row, now.rowing.at);
            for (int i = 0; i < 2; ++i) {
                const float s = i ? 1.0f : -1.0f;
                put(oars, pose(Vec3(s * .60f, .52f, .32f), (i ? 0.0f : PI) + s * now.oarAngle[i], 0, -now.oarLift[i]) * now.rowing.at);
            }
        }
        if (now.ball) {
            const Quat q = Quat::axisAngle(normalizeSafe(now.ballAxis, Vec3(1, 0, 0)), now.ballTurn);
            put(now.ballKind == PlayScene::Ball::Basket ? basket : hand, matFromQuatPos(q, now.ballAt));
        }
        if (now.net) {
            // Pulled up and to one side by the ball, then hanging again.
            Mat4 m = matScale(Vec3(1.01f + .10f * std::fabs(now.netSwing), 1 - .35f * std::fabs(now.netSwing), 1.01f + .10f * std::fabs(now.netSwing)));
            m.m[1][0] = .35f * now.netSwing;
            put(net, m * pose(now.netAt, 0));
        }
        if (now.board)
            for (int i = 0; i < 64; ++i) {
                const int k = now.men[i];
                if (!k || std::abs(k) > 8) continue;
                const float x = -.35f + .1f * (float)(i % 8), z = -.35f + .1f * (float)(i / 8);
                put(man[std::abs(k) - 1 + (k < 0 ? 8 : 0)], pose(Vec3(x, 0, z), k > 0 ? 0 : PI) * now.boardAt);
            }
        if (now.pool) {
            for (const Vec3& p : now.poolBall) put(shot[std::min(std::max((int)p.y, 0), 15)], pose(kPool + Vec3(p.x, .0286f, p.z), 0));
            if (lengthSq(now.cueDir) > .5f) put(stick, aimed(kPool + Vec3(now.cueTip.x, .0286f, now.cueTip.z), normalizeSafe(now.cueDir - kUp * .06f, Vec3(0, 0, 1))));
        }
        for (const Vec3& p : now.dart) put(arrow, aimed(kDarts + Vec3(.001f, p.y, p.x), Vec3(-1, -.08f, 0)));
        if (now.rod) {
            put(rod_, aimed(now.rodAt, normalizeSafe(now.rodTip - now.rodAt, Vec3(0, 0, 1))));
            const Vec3 run = now.floatAt - now.rodTip;
            const float len = length(run);
            if (len > .05f) {
                put(line, matScale(Vec3(1, 1, len)) * aimed(now.rodTip, run * (1 / len)));
                put(bob, pose(now.floatAt, 0));
            }
        }
    }
};
}
std::unique_ptr<NyPlayMover> makeNyPlay() {
    auto m = std::make_unique<PlayMover>();
    m->update(0.0, 12.0f, Vec3());
    return m;
}
} // namespace pm
