// What the Ashgrove has to show: marble in the court, horsemen and swords, a temple
// brought up a river stone by stone, pots, a shop; upstairs the pictures.
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace gallery;

namespace {
const Vec3 kMarble(.70f, .68f, .62f), kSand(.55f, .43f, .27f), kSandDark(.40f, .30f, .18f), kSteel(.42f, .44f, .46f), kPale(.66f, .63f, .55f);
const Vec3 kClay(.46f, .20f, .09f), kNile(.06f, .22f, .30f);
constexpr float kRoomTop = 15.4f, kWing0 = 11.9f;

struct Shown {
    Inner& s;
    NySkin S = NySkin::Stone;

    // ---- the court
    void stand(const Vec3& p, float h, const Vec3& col) { s.plinth(p, .52f, h, col); s.out.solid(p + kUpY * (.5f * h + .8f), Vec3(.57f, .5f * h + .8f, .57f)); }
    void knot(const Vec3& p) {                               // a band of bronze that has no end
        Mesh& m = s.midAt(p, NySkin::Metal);
        std::vector<Vec3> c;
        for (int i = 0; i <= 40; ++i) { const float t = TWO_PI * (float)i / 40.0f; const float r = .55f + .22f * std::cos(3 * t); c.push_back(p + Vec3(r * std::cos(2 * t), 1.0f + r * std::sin(2 * t), .26f * std::sin(3 * t))); }
        for (int i = 0; i < 40; ++i) rod(m, c[(size_t)i], c[(size_t)i + 1], .085f, .085f, kBronze * 2.2f, 6);
    }
    void bird(const Vec3& p) {                               // stone worn down to a wing
        Mesh& m = s.midAt(p, S);
        for (int i = 0; i < 9; ++i) { const float t = (float)i / 8.0f; ball(m, p + Vec3(.35f * std::sin(2.4f * t), .15f + 1.9f * t, .1f * t), Vec3(.09f + .20f * std::sin(PI * std::min(1.0f, t * 1.1f)), .22f, .07f + .13f * std::sin(PI * t)), kMarble, 5, 8); }
    }
    void court() {
        const Pose poses[5] = { Pose::Reaching, Pose::Reading, Pose::Blessing, Pose::Still, Pose::Scales };
        const char* const names[8] = { "Woman of the harbour, marble", "The surveyor's daughter", "Knot, bronze", "The baker, found under a road", "A wing", "Lion from a bank that failed", "Winter", "Two centuries of rain" };
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 2; ++k) {
            const float q = k ? 1.0f : -1.0f;
            const Vec3 p = s.at(88.6f + 7.6f * (float)i, q * 7.6f, kFloor), d(0, 0, -q);
            const int n = i * 2 + k;
            stand(p, n == 5 ? .8f : 1.05f, n % 3 == 1 ? Vec3(.16f, .20f, .18f) : kPale);
            const Vec3 top = p + kUpY * (n == 5 ? .8f : 1.05f);
            if (n == 2) knot(top);
            else if (n == 4) bird(top);
            else if (n == 5) lion(s.midAt(p, S), top, d, 1.1f, kPale);
            else figure(s.midAt(p, S), top, d, 2.1f + .1f * (float)(n % 3), n == 7 ? kPale * .8f : kMarble, poses[n % 5]);
            if (n % 2 == 0) s.look(p + d * 1.5f, -d, names[n]);
        }
        // A pool down the middle with a runner over it, benches by its sides.
        const Vec3 c = s.at(101.5f, 0, kFloor);
        const std::vector<Vec3> r = rect(c - Vec3(6.5f, 0, 1.7f), c + Vec3(6.5f, 0, 1.7f));
        sweep(s.midAt(c, S), r, true, kFloor, { { .1f, 0 }, { .1f, .34f }, { .18f, .38f }, { .18f, .48f }, { -.25f, .48f }, { -.25f, .2f } }, kPale);
        lid(s.midAt(c, NySkin::Metal), offset(r, true, -.25f), kFloor + .32f, kWaterTint * 1.6f);
        s.solid(94.9f, 108.1f, -1.8f, 1.8f, kFloor, kFloor + .48f);
        stand(c, .9f, Vec3(.16f, .20f, .18f));
        Mesh& m = s.midAt(c, NySkin::Metal);
        const Vec3 b = c + kUpY * .95f, col = kBronze * 2.0f;
        rod(m, b, b + Vec3(.15f, .55f, 0), .05f, .07f, col, 7); rod(m, b + Vec3(.15f, .55f, 0), b + Vec3(.05f, 1.05f, 0), .08f, .11f, col, 7);
        rod(m, b + Vec3(.05f, 1.05f, 0), b + Vec3(.55f, .95f, .1f), .10f, .07f, col, 7); rod(m, b + Vec3(.55f, .95f, .1f), b + Vec3(.35f, .55f, .1f), .06f, .045f, col, 7);
        rod(m, b + Vec3(.05f, 1.0f, 0), b + Vec3(.28f, 1.65f, 0), .13f, .19f, col, 8); ball(m, b + Vec3(.42f, 1.98f, 0), Vec3(.12f, .15f, .11f), col, 6, 9); rod(m, b + Vec3(.30f, 1.7f, 0), b + Vec3(.4f, 1.9f, 0), .06f, .05f, col, 6);
        for (float q : { -1.0f, 1.0f }) { const Vec3 sh = b + Vec3(.28f, 1.6f, q * .2f), el = sh + Vec3(q * .3f, -.22f, q * .1f), h = el + Vec3(.22f, q * .2f, 0); rod(m, sh, el, .06f, .05f, col, 6); rod(m, el, h, .045f, .035f, col, 6); ball(m, h, Vec3(.045f, .045f, .045f), col, 3, 5); }
        for (float q : { -1.0f, 1.0f }) for (float a : { 97.0f, 106.0f }) s.bench(s.at(a, q * 3.6f, kFloor), q > 0 ? kNorth : kSouth, 1.2f, kLeatherGreen * 1.5f);
        s.seat(s.at(97.0f, 4.4f, kFloor), kNorth, "A bench by the pool");
        for (float q : { -1.0f, 1.0f }) for (float a : { 86.3f, 117.2f }) s.palm(s.at(a, q * 10.2f, kFloor), 3.4f, kPale * .7f);
    }

    // ---- arms and armour
    void horse(const Vec3& p, const Vec3& dir, const Vec3& cloth, int leg) {
        const Face f(p, dir);
        Mesh& m = s.midAt(p, NySkin::Metal);
        Mesh& t = s.midAt(p, NySkin::Plaster);
        const Vec3 hide(.09f, .06f, .045f);
        ball(m, f.at(0, 1.22f, -.1f), Vec3(std::fabs(dir.x) > .5f ? .86f : .36f, .40f, std::fabs(dir.x) > .5f ? .36f : .86f), hide, 7, 12);
        rod(m, f.at(0, 1.35f, .55f), f.at(0, 1.95f, 1.0f), .27f, .15f, kSteel * .8f, 9);
        rod(m, f.at(0, 1.98f, .92f), f.at(0, 1.70f, 1.42f), .15f, .075f, kSteel, 8);
        for (float q : { -.07f, .07f }) lathe(m, f.at(q, 2.02f, .9f), { { .04f, 0 }, { 0, .16f } }, hide, 5);
        rod(m, f.at(0, 1.4f, -.9f), f.at(0, .75f, -1.12f), .07f, .11f, hide, 6);
        for (int i = 0; i < 4; ++i) {
            const float q = i & 1 ? .2f : -.2f, d = i < 2 ? .5f : -.72f;
            const bool up = i == leg;
            const Vec3 knee = f.at(q, up ? .82f : .55f, d + (up ? .3f : .02f)), foot = f.at(q, up ? .48f : 0.0f, d + (up ? .12f : 0.0f));
            rod(m, f.at(q, 1.1f, d), knee, .13f, .065f, hide, 7); rod(m, knee, foot, .06f, .055f, hide, 6);
        }
        // A cloth to the knees, the saddle, and the man.
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 a = f.at(q * .39f, 1.36f, .5f), b = f.at(q * .39f, 1.36f, -.85f), c = f.at(q * .46f, .66f, -.95f), d = f.at(q * .46f, .66f, .62f);
            facing(t, f.u * q, a, b, c, d, cloth);
            for (int k = 0; k < 5; ++k) { const Vec3 e = lerp(c, d, ((float)k + .5f) / 5.0f), g = lerp(c, d, (float)k / 5.0f), h = lerp(c, d, (float)(k + 1) / 5.0f); tri(t, f.u * q, g, h, e - kUpY * .16f, k & 1 ? cloth : kGilt * .8f); }
            disc(t, Face(f.at(q * .43f, 1.0f, -.4f), f.u * q), 0, 0, .17f, .02f, kGilt, 10);
        }
        facing(t, kUpY, f.at(-.39f, 1.63f, .4f), f.at(.39f, 1.63f, .4f), f.at(.39f, 1.63f, -.7f), f.at(-.39f, 1.63f, -.7f), cloth * 1.1f);
        bit(m, f, 0, 1.70f, -.08f, .2f, .07f, .3f, kLeather);
        rod(m, f.at(0, 1.72f, -.1f), f.at(0, 2.2f, -.1f), .19f, .25f, kSteel, 10);
        ball(m, f.at(0, 2.2f, -.08f), Vec3(.27f, .16f, .24f), kSteel * 1.1f, 5, 10);
        helm(f.at(0, 2.38f, -.06f), dir, cloth);
        for (float q : { -1.0f, 1.0f }) {
            rod(m, f.at(q * .2f, 1.75f, 0), f.at(q * .42f, 1.28f, .3f), .12f, .09f, kSteel, 7); rod(m, f.at(q * .42f, 1.28f, .3f), f.at(q * .44f, .82f, .22f), .085f, .06f, kSteel, 7);
            bit(m, f, q * .44f, .76f, .32f, .05f, .05f, .16f, kSteel * .8f);
            const Vec3 el = f.at(q * .42f, 1.92f, .1f), hand = f.at(q * .3f, 1.80f, .42f);
            ball(m, f.at(q * .3f, 2.22f, -.08f), Vec3(.12f, .1f, .12f), kSteel * 1.15f, 4, 7);
            rod(m, f.at(q * .32f, 2.18f, -.08f), el, .08f, .065f, kSteel, 7); rod(m, el, hand, .065f, .05f, kSteel, 7);
        }
        rod(s.midAt(p, NySkin::Wood), f.at(.3f, 1.2f, .3f), f.at(.42f, 4.0f, .75f), .025f, .02f, kOldAsh(), 6);
        lathe(m, f.at(.42f, 4.0f, .75f), { { .05f, 0 }, { 0, .3f } }, kSteel * 1.3f, 5);
    }
    static Vec3 kOldAsh() { return Vec3(.34f, .22f, .12f); }
    void helm(const Vec3& p, const Vec3& dir, const Vec3& plume) {
        const Face f(p, dir);
        Mesh& m = s.midAt(p, NySkin::Metal);
        lathe(m, p, { { .13f, -.06f }, { .125f, .12f }, { .13f, .2f }, { .09f, .31f }, { 0, .36f } }, kSteel * 1.15f, 9);
        bit(m, f, 0, .16f, .11f, .085f, .013f, .03f, kBlack);
        tri(m, f.n + f.u, f.at(0, .2f, .2f), f.at(0, -.02f, .15f), f.at(.1f, .1f, .08f), kSteel); tri(m, f.n - f.u, f.at(0, .2f, .2f), f.at(0, -.02f, .15f), f.at(-.1f, .1f, .08f), kSteel);
        bent(s.midAt(p, NySkin::Plaster), { p + kUpY * .34f, p + kUpY * .52f - dir * .06f, p + kUpY * .5f - dir * .24f, p + kUpY * .3f - dir * .34f }, .05f, plume, 5);
    }
    void armour(const Vec3& p, const Vec3& dir, int kind) {  // an empty suit, standing
        const Face f(p, dir);
        Mesh& m = s.midAt(p, NySkin::Metal);
        const Vec3 st = kind % 3 == 0 ? kSteel : kind % 3 == 1 ? kSteel * .55f : Vec3(.44f, .36f, .20f);
        for (float q : { -1.0f, 1.0f }) {
            rod(m, f.at(q * .13f, .08f, 0), f.at(q * .13f, .52f, .02f), .055f, .075f, st, 7); rod(m, f.at(q * .13f, .52f, .02f), f.at(q * .11f, .98f, 0), .08f, .11f, st, 7);
            ball(m, f.at(q * .13f, .53f, .05f), Vec3(.08f, .08f, .08f), st * 1.2f, 3, 6);
            bit(m, f, q * .14f, .04f, .07f, .055f, .045f, .15f, st);
            ball(m, f.at(q * .25f, 1.47f, 0), Vec3(.12f, .1f, .12f), st * 1.15f, 4, 7);
            const Vec3 el = f.at(q * .36f, 1.15f, .02f), hand = q > 0 ? f.at(.26f, 1.05f, .26f) : f.at(-.33f, .88f, .1f);
            rod(m, f.at(q * .28f, 1.45f, 0), el, .065f, .055f, st, 7); rod(m, el, hand, .055f, .05f, st, 7); ball(m, hand, Vec3(.06f, .06f, .06f), st, 3, 6);
        }
        lathe(m, p, { { .24f, .88f }, { .16f, 1.05f }, { .22f, 1.3f }, { .21f, 1.46f }, { .08f, 1.55f } }, st, 10);
        helm(p + kUpY * 1.6f, dir, kind & 1 ? Vec3(.40f, .05f, .05f) : Vec3(.08f, .12f, .30f));
        if (kind % 2) { rod(s.midAt(p, NySkin::Wood), f.at(.26f, 0, .28f), f.at(.26f, 2.4f, .28f), .02f, .02f, kOldAsh(), 5); slab(m, f, .2f, .42f, 1.95f, 2.25f, .27f, .29f, kSteel * 1.2f); lathe(m, f.at(.26f, 2.4f, .28f), { { .03f, 0 }, { 0, .3f } }, kSteel * 1.2f, 4); }
        else { bit(m, f, .26f, .55f, .28f, .025f, .5f, .006f, kSteel * 1.3f); bit(m, f, .26f, 1.0f, .28f, .13f, .018f, .018f, kGilt); }
    }
    void trophy(const Face& f, float y, int n) {             // swords in a wheel round a shield
        Mesh& m = s.midAt(f.at(0, y), NySkin::Metal);
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n;
            const Vec3 d = f.u * std::sin(a) + kUpY * std::cos(a), r = f.u * std::cos(a) - kUpY * std::sin(a), c = f.at(0, y, .05f);
            facing(m, f.n, c + d * .5f - r * .03f, c + d * .5f + r * .03f, c + d * 1.42f + r * .012f, c + d * 1.42f - r * .012f, kSteel * 1.3f);
            block(m, c + d * .47f, r * .11f, d * .014f, f.n * .02f, kGilt); block(m, c + d * .38f, r * .016f, d * .08f, f.n * .016f, kLeather);
        }
        disc(m, f, 0, y, .32f, .09f, Vec3(.34f, .06f, .05f), 14); ring(m, f, 0, y, .28f, .34f, .02f, .12f, kGilt, 14); disc(m, f, 0, y, .1f, .13f, kGilt, 8);
    }
    void arms() {
        const Vec3 cloth[3] = { { .40f, .06f, .05f }, { .08f, .14f, .32f }, { .46f, .36f, .10f } };
        const float w = -18.4f;
        bit(s.midAt(s.at(80, w), S), Face(s.at(80, w, kFloor), kWest), 0, .14f, 0, 1.6f, .14f, 9.0f, Vec3(.20f, .18f, .16f));
        s.solid(71.0f, 89.0f, w - 1.6f, w + 1.6f, kFloor, kFloor + 2.4f);
        for (int i = 0; i < 3; ++i) horse(s.at(85.2f - 5.4f * (float)i, w + (i & 1 ? .45f : -.45f), kFloor + .28f), kWest, cloth[i], i);
        const Wall outer = s.alongA(-kInSide, kNorth), inner = s.alongA(-kWing0, kSouth), west = s.alongW(kInHallA1 + .6f, kEast), east = s.alongW(112.0f, kWest);
        for (int i = 0; i < 7; ++i) {
            const float a = kWallA + 1.0f + kFlankBay * (float)(i + 5);
            if (a > 110) break;
            const Face f = outer.face(a, kFloor);
            s.plinth(f.at(0, 0, .75f), .46f, .4f, kWalnut);
            armour(f.at(0, .4f, .75f), kNorth, i);
            s.solid(f, -.5f, .5f, 0, 2.3f, .2f, 1.3f, Surface::Metal);
        }
        trophy(west.face(-15.5f), 7.6f, 14); trophy(west.face(-21.5f), 7.6f, 10); trophy(east.face(-18.4f), 7.8f, 18);
        trophy(inner.face(77.0f), 7.8f, 12); trophy(inner.face(86.0f), 7.8f, 12);
        s.framed(inner.face(81.5f), 0, 7.0f, 2.2f, 1.5f, 8); s.framed(inner.face(103.0f), 0, 7.0f, 2.2f, 1.5f, 8);
        for (int i = 0; i < 4; ++i) {
            const Vec3 p = s.at(74.8f + 5.6f * (float)i + (i > 2 ? 14.0f : 0.0f), -13.4f, kFloor);
            s.vitrine(p, kNorth, 1.1f, .45f, .85f, .95f, kWalnut);
            for (int k = 0; k < 3; ++k) { const Vec3 q = p + Vec3(-.66f + .66f * (float)k, .87f, 0); if ((i + k) % 2) helm(q + kUpY * .06f, kNorth * (k % 2 ? 1.0f : -1.0f), cloth[(i + k) % 3]); else for (int j = 0; j < 3; ++j) bit(s.tinyAt(q, NySkin::Metal), Face(q, kNorth), -.12f + .12f * (float)j, .03f, 0, .022f, .008f, .32f, j & 1 ? kGilt : kSteel * 1.2f); }
        }
        // A tent and a table of maps at the end, for the children's hour.
        const Vec3 t = s.at(103.5f, -19.0f, kFloor);
        for (int i = 0; i < 10; ++i) {
            if (i == 2 || i == 7) continue;
            const Vec3 a = turned(TWO_PI * (float)i / 10.0f), b = turned(TWO_PI * (float)(i + 1) / 10.0f), col = i & 1 ? Vec3(.50f, .08f, .07f) : kPaper * .8f;
            Mesh& m = s.midAt(t, NySkin::Plaster);
            for (float side : { -1.0f, 1.0f }) { facing(m, (a + b) * side, t + a * 2.6f, t + b * 2.6f, t + b * 2.4f + kUpY * 2.3f, t + a * 2.4f + kUpY * 2.3f, col); }
        }
        for (int i = 0; i < 10; ++i) { const Vec3 a = turned(TWO_PI * (float)i / 10.0f), b = turned(TWO_PI * (float)(i + 1) / 10.0f), col = i & 1 ? Vec3(.50f, .08f, .07f) : kPaper * .8f; for (float side : { -1.0f, 1.0f }) tri(s.midAt(t, NySkin::Paper), kUpY * side, t + a * 2.6f + kUpY * 2.3f, t + b * 2.6f + kUpY * 2.3f, t + kUpY * 4.6f, col); }
        rod(s.midAt(t, NySkin::Wood), t, t + kUpY * 5.3f, .05f, .04f, kOldAsh(), 6);
        s.table(t + Vec3(0, 0, .9f), kNorth, .8f, .45f, .75f, kWalnut); s.papers(t + Vec3(0, .75f, .9f), .3f, 5); s.candle(t + Vec3(.55f, .75f, .9f), .2f);
        s.solid(101.0f, 106.0f, -21.5f, -21.1f, kFloor, kFloor + 2.3f, Surface::Wood);
        for (float a : { 67.0f, 80.0f, 94.0f, 106.0f }) { const Vec3 p = s.at(a, -16.0f, 10.4f); s.chandelier(p, 2.6f, .8f, 8, kIron * 2.0f); s.lamp(p - kUpY * 3.4f, 130, 12); }
        s.look(s.at(80.0f, -15.9f, kFloor), kSouth, "Three riders, who never met");
        s.look(s.at(66.9f, -15.5f, kFloor), kWest, "Fourteen swords and the shield they missed");
    }

    // ---- the river kingdom
    void relief(const Face& f, float u0, float u1, float y0, float y1, int seed) {
        // Rows of people walking, all to the same side, and signs over them.
        Mesh& m = s.tinyAt(f.at(.5f * (u0 + u1), y0), S);
        const Vec3 ink[4] = { { .34f, .12f, .06f }, { .05f, .20f, .26f }, { .10f, .09f, .08f }, { .50f, .34f, .08f } };
        const float h = y1 - y0;
        panel(m, f, u0, u1, y0 - .06f * h, y0, .012f, ink[1]); panel(m, f, u0, u1, y1, y1 + .06f * h, .012f, ink[0]);
        const int n = std::max(1, (int)((u1 - u0) / (.52f * h)));
        for (int i = 0; i < n; ++i) {
            const float u = lerpf(u0, u1, ((float)i + .4f) / (float)n), k = .001f * (float)((seed * 7 + i * 3) % 5);
            const Vec3 skin = ink[0], linen = kPaper * .85f;
            patch(m, f, .012f, { { u - .10f * h, y0 + .30f * h }, { u + .11f * h, y0 + .30f * h }, { u + .05f * h, y0 + .52f * h }, { u - .05f * h, y0 + .52f * h } }, linen);
            patch(m, f, .013f + k, { { u - .05f * h, y0 + .5f * h }, { u + .05f * h, y0 + .5f * h }, { u + .10f * h, y0 + .72f * h }, { u - .10f * h, y0 + .72f * h } }, skin);
            bar(m, f, u - .05f * h, y0, u - .03f * h, y0 + .3f * h, .02f * h, 0, .014f, skin); bar(m, f, u + .11f * h, y0, u + .04f * h, y0 + .3f * h, .02f * h, 0, .014f, skin);
            ellipse(m, f, u + .01f * h, y0 + .81f * h, .055f * h, .075f * h, .014f, skin, 7);
            patch(m, f, .020f, { { u - .08f * h, y0 + .74f * h }, { u - .01f * h, y0 + .74f * h }, { u + .02f * h, y0 + .90f * h }, { u - .06f * h, y0 + .90f * h } }, ink[2]);
            bar(m, f, u + .08f * h, y0 + .69f * h, u + .21f * h, y0 + .60f * h, .016f * h, 0, .014f, skin);
            if ((i + seed) % 3 == 0) { bar(m, f, u + .21f * h, y0, u + .21f * h, y0 + .95f * h, .009f * h, 0, .02f, ink[3]); }
            else if ((i + seed) % 3 == 1) ellipse(m, f, u + .22f * h, y0 + .64f * h, .06f * h, .05f * h, .02f, ink[3], 7);
            else patch(m, f, .02f, { { u + .16f * h, y0 + .62f * h }, { u + .28f * h, y0 + .62f * h }, { u + .22f * h, y0 + .74f * h } }, ink[1]);
        }
    }
    // Walls that lean in as they rise, the front of the river people's gates.
    void battered(const Vec3& c, float ha, float hw, float y0, float y1, float lean, const Vec3& col) {
        Mesh& m = s.midAt(c, S);
        const Vec3 lo[4] = { { -ha, y0, -hw }, { ha, y0, -hw }, { ha, y0, hw }, { -ha, y0, hw } };
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = lo[i], b = lo[(i + 1) % 4];
            const Vec3 A(a.x * (1 - lean / ha), y1, a.z - (a.z > 0 ? lean : -lean)), B(b.x * (1 - lean / ha), y1, b.z - (b.z > 0 ? lean : -lean)), out = Vec3((a + b).x, 0, (a + b).z);
            facing(m, out, c + a, c + b, c + B, c + A, col);
            for (int k = 1; k < 5; ++k) { const float t = (float)k / 5.0f; const Vec3 p = lerp(a, A, t), q = lerp(b, B, t), n = normalize(out) * .008f; facing(m, out, c + p + n, c + q + n, c + q + n + kUpY * .025f, c + p + n + kUpY * .025f, kSandDark); }
        }
        const float ta = ha - lean, tw = hw - lean;           // a hollow cornice, as reeds bend over a wall
        sweep(m, rect(c - Vec3(ta, 0, tw), c + Vec3(ta, 0, tw)), true, y1 + c.y, { { 0, 0 }, { .06f, .05f }, { 0, .1f }, { .03f, .25f }, { .2f, .45f }, { .2f, .55f } }, col * 1.05f);
        lid(m, offset(rect(c - Vec3(ta, 0, tw), c + Vec3(ta, 0, tw)), true, .2f), y1 + .55f + c.y, col);
    }
    void sunDisc(const Face& f, float y, float w) {
        Mesh& m = s.midAt(f.o, S);
        disc(m, f, 0, y, .17f, .05f, Vec3(.56f, .16f, .06f), 12);
        for (float q : { -1.0f, 1.0f }) for (int k = 0; k < 3; ++k) patch(m, f, .04f + .006f * (float)k, { { q * .16f, y - .06f - .05f * (float)k }, { q * w * (1 - .2f * (float)k), y - .01f - .07f * (float)k }, { q * w * (1 - .2f * (float)k), y + .07f - .05f * (float)k }, { q * .16f, y + .06f } }, k & 1 ? kNile * 1.4f : kGilt * .9f);
    }
    void river() {
        // Temple: a gate, a court's length of stone path, then the house of the god.
        const float w = 18.4f, y = kFloor;
        const float g = 86.0f, h = 96.0f, deck = y + .30f;
        s.solid(83.6f, 105.6f, w - 4.6f, w + 4.6f, y, y + .15f); s.solid(83.95f, 105.25f, w - 4.25f, w + 4.25f, y, deck);
        const Vec3 pc = s.at(94.6f, w, y);
        bit(s.fineAt(pc, S), Face(pc, kWest), 0, .075f, 0, 4.6f, .075f, 11.0f, kSandDark * 1.2f); bit(s.fineAt(pc, S), Face(pc, kWest), 0, .225f, 0, 4.25f, .075f, 10.65f, kSand * .9f);
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 c = s.at(g, w + q * 1.75f, deck);
            battered(c, .75f, .85f, 0, 3.2f, .16f, kSand);
            s.out.solid(c + kUpY * 1.85f, Vec3(.75f, 1.85f, .85f));
            for (const Vec3& n : { kWest, kEast }) relief(Face(c + n * .74f, n), -.6f, .6f, .5f, 1.9f, q > 0 ? 1 : 2);
        }
        const Vec3 lintel = s.at(g, w, deck + 2.95f);
        block(s.midAt(lintel, S), lintel + kUpY * .4f, Vec3(.55f, 0, 0), kUpY * .4f, Vec3(0, 0, 1.4f), kSand);
        for (const Vec3& n : { kWest, kEast }) sunDisc(Face(lintel + n * .56f, n), .42f, 1.0f);
        s.solid(g - .55f, g + .55f, w - .9f, w + .9f, deck + 2.95f, deck + 3.8f);
        // The house: a porch on two columns, one dark room behind it with a boat.
        const float x0 = h - 2.2f, x1 = h + 5.4f, hw = 3.0f, top = deck + 4.1f;
        const Wall south = s.alongA(w - hw, kSouth), north = s.alongA(w + hw, kNorth), east = s.alongW(x1, kEast);
        s.partition(S, south, .6f, x0, x1, deck, top, {}, kSand, kSand * .9f); s.partition(S, north, .6f, x0, x1, deck, top, {}, kSand, kSand * .9f);
        s.partition(S, east, .6f, w - hw, w + hw, deck, top, {}, kSand, kSand * .9f);
        s.partition(S, s.alongW(h + 1.0f, kWest), .55f, w - hw, w + hw, deck, top, { { w, deck, deck + 2.7f, .8f, -1 } }, kSand, kSand * .8f);
        for (int r = 0; r < 2; ++r) { relief(south.face(.5f * (x0 + x1)), -3.3f, 3.3f, deck + .7f + 1.7f * (float)r, deck + 2.0f + 1.7f * (float)r, r); relief(north.face(.5f * (x0 + x1)), -3.3f, 3.3f, deck + .7f + 1.7f * (float)r, deck + 2.0f + 1.7f * (float)r, r + 3); }
        for (float q : { -1.0f, 1.0f }) {
            const Wall in = s.alongA(w + q * (hw - .6f), q > 0 ? kSouth : kNorth);
            relief(in.face(.5f * (h + 1.55f + x1 - .6f)), -1.5f, 1.5f, deck + 1.0f, deck + 2.5f, q > 0 ? 5 : 6);
            const Vec3 c = s.at(x0 + .45f, w + q * 1.05f, deck);
            Mesh& m = s.midAt(c, S);
            lathe(m, c, { { .46f, 0 }, { .46f, .12f }, { .3f, .14f }, { .36f, .4f }, { .30f, 2.5f }, { .32f, 2.52f }, { .30f, 2.6f }, { .36f, 2.75f }, { .55f, 3.25f }, { .3f, 3.28f }, { .3f, 3.6f } }, kSand * 1.05f, 12);
            for (int k = 0; k < 8; ++k) { const Vec3 d = turned(TWO_PI * (float)k / 8.0f); facing(m, d, c + d * .37f + kUpY * 2.75f + rightOfDir(d) * .03f, c + d * .37f + kUpY * 2.75f - rightOfDir(d) * .03f, c + d * .555f + kUpY * 3.2f - rightOfDir(d) * .11f, c + d * .555f + kUpY * 3.2f + rightOfDir(d) * .11f, k & 1 ? kNile * 1.5f : Vec3(.44f, .14f, .07f)); }
            s.out.solid(c + kUpY * 1.8f, Vec3(.4f, 1.8f, .4f));
        }
        const Vec3 rc = s.at(.5f * (x0 + x1), w, 0);
        block(s.fineAt(rc, S), rc + kUpY * (top + .2f), Vec3(.5f * (x1 - x0), 0, 0), kUpY * .2f, Vec3(0, 0, hw), kSand);
        sweep(s.midAt(rc, S), rect(s.at(x0, w - hw), s.at(x1, w + hw)), true, top + .3f, { { 0, 0 }, { .06f, .05f }, { 0, .1f }, { .03f, .2f }, { .22f, .45f }, { .22f, .55f }, { -.3f, .55f } }, kSand * 1.05f);
        sunDisc(s.alongW(x0, kWest).face(w), top + .2f, 1.1f);
        s.tiles(S, x0, x1 - .6f, w - hw + .6f, w + hw - .6f, deck + .014f, .8f, kSand * .85f, kSand * .7f);
        const Vec3 altar = s.at(x1 - 1.7f, w, deck);
        battered(altar, .6f, .7f, 0, .7f, .06f, Vec3(.14f, .13f, .13f));
        bent(s.midAt(altar, NySkin::Wood), { altar + Vec3(0, 1.75f, -.95f), altar + Vec3(0, 1.42f, -.6f), altar + Vec3(0, 1.34f, 0), altar + Vec3(0, 1.42f, .6f), altar + Vec3(0, 1.75f, .95f) }, .09f, kGilt, 7);
        bit(s.midAt(altar, NySkin::Wood), Face(altar, kWest), 0, 1.62f, 0, .22f, .22f, .16f, Vec3(.12f, .20f, .34f));
        s.out.solid(altar + kUpY * .9f, Vec3(.6f, .9f, .9f));
        s.lamp(altar + Vec3(-.95f, 2.6f, 0), 60, 6); ball(s.mid.at(altar).glow, altar + Vec3(-.9f, 3.0f, 0), Vec3(.09f, .12f, .09f), kFlame, 4, 7);
        rod(s.midAt(altar, NySkin::Ironwork), altar + Vec3(-.9f, 3.1f, 0), s.at(x1 - 2.6f, w, top), .012f, .012f, kIron, 4);
        s.look(s.at(x1 - 3.0f, w, deck), kEast, "The boat that carries the sun home");
        // Water on two sides, where the river would be, with reeds.
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 c = s.at(94.6f, w + q * 5.35f, y);
            const std::vector<Vec3> r = rect(c - Vec3(9.0f, 0, .55f), c + Vec3(9.0f, 0, .55f));
            sweep(s.midAt(c, S), r, true, y, { { .06f, 0 }, { .06f, .3f }, { -.12f, .3f }, { -.12f, .1f } }, kSandDark); lid(s.midAt(c, NySkin::Metal), offset(r, true, -.12f), y + .2f, kWaterTint * 1.7f);
            s.solid(85.5f, 103.7f, w + q * 5.35f - .62f, w + q * 5.35f + .62f, y, y + .3f);
            for (int i = 0; i < 26; ++i) { const Vec3 p = c + Vec3(-8.5f + .68f * (float)i, .15f, .5f * (s.rnd() - .5f)); const float t = .7f + .8f * s.rnd(); rod(s.tinyAt(p, NySkin::Grass), p, p + Vec3(.12f * (s.rnd() - .5f), t, 0), .014f, .008f, Vec3(.16f, .28f, .09f), 3); if (i % 2) lathe(s.tinyAt(p, NySkin::Grass), p + kUpY * t, { { 0, -.1f }, { .11f, .12f }, { 0, .06f } }, Vec3(.22f, .34f, .11f), 5); }
        }
        // Sitting kings on the way in, a row of cats, the painted coffins.
        for (float q : { -1.0f, 1.0f }) king(s.at(80.6f, w + q * 3.4f, y), kWest);
        for (int i = 0; i < 3; ++i) {
            const Vec3 p = s.at(66.6f + 3.2f * (float)i, 22.6f, y);
            s.vitrine(p, kSouth, .75f, .5f, .5f, 2.2f, kWalnut);
            coffin(p + kUpY * .52f, kSouth, i);
        }
        const Wall end = s.alongW(118.0f, kWest), by = s.alongA(kWing0, kNorth);
        relief(by.face(80.0f, y), -6.5f, 6.5f, 1.3f, 3.3f, 3); relief(by.face(93.5f, y), -5.0f, 5.0f, 1.3f, 3.3f, 1);
        relief(end.face(18.4f, y), -5.5f, 5.5f, 1.4f, 3.0f, 2); relief(end.face(18.4f, y), -5.5f, 5.5f, 3.6f, 5.2f, 4);
        for (int i = 0; i < 4; ++i) { const Vec3 p = s.at(110.0f + 1.6f * (float)i, 15.2f, y); s.plinth(p, .26f, 1.1f, kSandDark); cat(p + kUpY * 1.1f, kNorth); s.out.solid(p + kUpY * .8f, Vec3(.3f, .8f, .3f)); }
        const Vec3 stele = s.at(112.5f, 21.8f, y);
        slab(s.midAt(stele, S), Face(stele, kWest), -.8f, .8f, 0, 2.2f, -.3f, 0, Vec3(.17f, .16f, .16f)); slab(s.midAt(stele, S), Face(stele, kEast), -.8f, .8f, 0, 2.2f, 0, .3f, Vec3(.17f, .16f, .16f));
        for (int r = 0; r < 13; ++r) for (int k = 0; k < 9; ++k) if (s.rnd() < .8f) panel(s.tinyAt(stele, S), Face(stele, kWest), -.7f + .16f * (float)k, -.7f + .16f * (float)k + .04f + .07f * s.rnd(), .25f + .14f * (float)r, .30f + .14f * (float)r + .05f * s.rnd(), .008f, Vec3(.46f, .43f, .38f));
        s.solid(112.2f, 112.8f, 21.0f, 22.6f, y, y + 2.2f);
        s.look(s.at(111.3f, 21.8f, y), kEast, "A decree on taxes, in three scripts");
        s.look(s.at(80.6f - 2.2f, w, y), kEast, "The gate of Senet-Ra, moved here in 1911");
        for (float a : { 68.0f, 81.0f, 95.0f, 111.0f }) for (float q : { -1.0f, 1.0f }) { if (a > 90 && a < 100 && q < 0) continue; const Vec3 p = s.at(a, w + q * 3.6f, 10.3f); s.pendant(p, .7f, .3f, kBronze); s.lamp(p - kUpY * 1.8f, 95, 11); }
    }
    void king(const Vec3& p, const Vec3& dir) {
        const Face f(p, dir);
        Mesh& m = s.midAt(p, S);
        const Vec3 c(.20f, .18f, .17f);
        bit(m, f, 0, .2f, -.1f, .75f, .2f, 1.1f, c * .9f); bit(m, f, 0, .95f, -.45f, .6f, .55f, .55f, c); bit(m, f, 0, 1.75f, -.95f, .5f, .5f, .12f, c);
        for (float q : { -1.0f, 1.0f }) {
            bit(m, f, q * .24f, .85f, .38f, .17f, .5f, .18f, c * 1.1f); bit(m, f, q * .24f, 1.5f, .02f, .19f, .16f, .52f, c * 1.1f); bit(m, f, q * .24f, .46f, .62f, .15f, .07f, .3f, c * 1.1f);
            rod(m, f.at(q * .5f, 2.45f, -.5f), f.at(q * .5f, 1.85f, -.4f), .14f, .12f, c * 1.1f, 7); rod(m, f.at(q * .5f, 1.85f, -.4f), f.at(q * .28f, 1.70f, .3f), .11f, .08f, c * 1.1f, 7);
            patch(m, f, .0f, { { q * .12f, 2.62f }, { q * .42f, 2.55f }, { q * .34f, 3.05f }, { q * .12f, 3.1f } }, c * 1.2f);      // the cloth beside the face
        }
        rod(m, f.at(0, 1.6f, -.5f), f.at(0, 2.6f, -.5f), .36f, .48f, c * 1.1f, 9);
        ball(m, f.at(0, 2.95f, -.4f), Vec3(.23f, .29f, .24f), c * 1.15f, 7, 10);
        lathe(m, f.at(0, 3.05f, -.48f), { { .34f, -.35f }, { .33f, .0f }, { .24f, .22f }, { .16f, .6f }, { .2f, .85f }, { 0, 1.0f } }, c * 1.2f, 10);
        rod(m, f.at(0, 2.72f, -.2f), f.at(0, 2.45f, -.16f), .045f, .055f, c, 6);
        s.out.solid(p + kUpY * 1.6f, Vec3(1.0f, 1.6f, .75f));
    }
    void coffin(const Vec3& p, const Vec3& dir, int i) {
        const Face f(p, dir);
        Mesh& m = s.midAt(p, NySkin::Wood);
        const Vec3 base = i == 1 ? Vec3(.10f, .09f, .10f) : Vec3(.46f, .34f, .14f);
        const std::vector<P2> o{ { -.18f, 0 }, { .18f, 0 }, { .27f, .5f }, { .36f, 1.35f }, { .24f, 1.6f }, { .2f, 1.9f }, { 0, 2.0f }, { -.2f, 1.9f }, { -.24f, 1.6f }, { -.36f, 1.35f }, { -.27f, .5f } };
        for (size_t k = 0; k < o.size(); ++k) { const P2 a = o[k], b = o[(k + 1) % o.size()]; const Vec3 A = f.at(a.x, a.y), B = f.at(b.x, b.y); facing(m, (A + B) * .5f - f.at(0, 1.0f), A - f.n * .15f, B - f.n * .15f, B + f.n * .15f, A + f.n * .15f, base * .8f); }
        std::vector<P2> half = o; patch(m, f, .15f, { half[0], half[1], half[2], half[3], half[4], half[5], half[6], half[7], half[8], half[9], half[10] }, base);
        ellipse(m, f, 0, 1.72f, .13f, .17f, .165f, Vec3(.58f, .42f, .18f), 10);
        for (float q : { -.05f, .05f }) ellipse(s.tinyAt(p, NySkin::SignBoard), f, q, 1.75f, .03f, .014f, .175f, kBlack, 6);
        const Vec3 bandCol[3] = { kNile * 1.5f, { .46f, .12f, .06f }, kPaper * .8f };
        for (int k = 0; k < 9; ++k) { const float y = .14f + .145f * (float)k, w = (y < .5f ? lerpf(.18f, .27f, y / .5f) : lerpf(.27f, .35f, (y - .5f) / .85f)) - .03f; panel(m, f, -w, w, y, y + .075f, .16f, bandCol[(k + i) % 3]); }
        patch(m, f, .165f, { { -.3f, 1.42f }, { 0, 1.28f }, { .3f, 1.42f }, { .2f, 1.56f }, { -.2f, 1.56f } }, bandCol[i % 3] * 1.1f);
    }
    void cat(const Vec3& p, const Vec3& dir) {
        const Face f(p, dir);
        Mesh& m = s.tinyAt(p, S);
        const Vec3 c(.09f, .10f, .09f);
        lathe(m, f.at(0, 0, -.05f), { { .13f, 0 }, { .15f, .1f }, { .09f, .34f }, { .06f, .42f } }, c, 8);
        ball(m, f.at(0, .49f, 0), Vec3(.075f, .07f, .085f), c, 5, 8);
        for (float q : { -.045f, .045f }) { lathe(m, f.at(q, .53f, -.01f), { { .025f, 0 }, { 0, .09f } }, c, 4); rod(m, f.at(q, 0, .09f), f.at(q, .3f, .03f), .025f, .035f, c, 5); }
        ring(m, f, 0, .39f, .06f, .075f, -.02f, .04f, kGilt, 8);
    }

    // ---- pots, and the shop
    void pot(const Vec3& p, float h, int kind) {
        Mesh& m = s.tinyAt(p, S);
        const Vec3 glaze[5] = { kClay, { .06f, .10f, .30f }, { .50f, .54f, .50f }, { .07f, .22f, .15f }, { .12f, .10f, .09f } }, c = glaze[kind % 5];
        const std::vector<nymesh::Ring> shape[3] = { { { .12f, 0 }, { .26f, .3f }, { .28f, .5f }, { .1f, .78f }, { .09f, .88f }, { .16f, 1 } }, { { .1f, 0 }, { .09f, .1f }, { .3f, .55f }, { .34f, .85f }, { .3f, .9f } }, { { .18f, 0 }, { .3f, .25f }, { .24f, .6f }, { .08f, .7f }, { .07f, .95f }, { .1f, 1 } } };
        std::vector<nymesh::Ring> r = shape[kind % 3];
        for (nymesh::Ring& q : r) { q.r *= h; q.y *= h; }
        lathe(m, p, r, c, 9);
        for (int k = 0; k < 2; ++k) { const size_t j = 1 + (size_t)k; const float y = lerpf(r[j].y, r[j + 1].y, .4f), x = lerpf(r[j].r, r[j + 1].r, .4f) + .006f; lathe(m, p, { { x, y }, { x, y + .07f * h } }, glaze[(kind + 2) % 5], 9); }
    }
    void pots() {
        const Wall in = s.alongA(kInHallW + .7f, kNorth);
        for (int i = 0; i < 4; ++i) {
            const Vec3 p = s.at(37.4f + 7.0f * (float)i, 22.2f, kFloor);
            s.vitrine(p, kSouth, 1.25f, .55f, .8f, 1.5f, kWalnut);
            for (int k = 0; k < 5; ++k) pot(p + Vec3(-1.0f + .5f * (float)k, .83f, .14f * (float)(k % 2 * 2 - 1)), .5f + .13f * (float)((k * 3 + i) % 5), i * 2 + k);
        }
        for (int i = 0; i < 3; ++i) {                        // shelves between the windows' piers
            const Face f = in.face(i == 0 ? 36.4f : i == 1 ? 47.2f : 58.4f, kFloor);
            const float hw = i == 1 ? 3.4f : 1.5f;
            slab(s.midAt(f.o, NySkin::Varnished), f, -hw, hw, .6f, 3.4f, 0, .06f, kWalnut);
            for (int r = 0; r < 3; ++r) { slab(s.midAt(f.o, NySkin::Varnished), f, -hw, hw, .7f + .85f * (float)r, .74f + .85f * (float)r, .06f, .42f, kWalnut * 1.4f); for (float u = -hw + .3f; u < hw - .1f; u += .5f) pot(f.at(u, .74f + .85f * (float)r, .23f), .34f + .22f * s.rnd(), (int)(s.rnd() * 14)); }
            s.solid(f, -hw, hw, 0, 3.4f, 0, .42f, Surface::Wood);
        }
        for (float a : { 40.5f, 53.9f }) { s.pendant(s.at(a, 22.0f, 10.3f), 3.0f, .26f, kBrass); s.lamp(s.at(a, 21.4f, 6.6f), 110, 11); }
        s.look(s.at(44.4f, 20.9f, kFloor), kNorth, "Bowls from eleven rivers");
    }
    void shop() {
        const Face c(s.at(47.2f, -22.9f, kFloor), kNorth);
        s.counter(c, -2.6f, 2.6f, 1.0f, .65f, kPine * .9f, kPale);
        s.till(c.at(1.9f, 1.03f, -.3f), kSouth); s.till(c.at(-1.9f, 1.03f, -.3f), kSouth);
        for (int i = 0; i < 6; ++i) s.papers(c.at(-1.2f + .45f * (float)i, 1.02f, -.25f), .1f * (float)i, 2);
        s.place(NyUse::Shop, c.at(0, 0, .6f), kSouth, "The museum shop");
        const Wall out = s.alongA(-kInSide, kNorth), in = s.alongA(-kInHallW - .7f, kSouth);
        s.sign(out.face(47.4f, kFloor), 0, 1.35f, .3f, "MUSEUM SHOP", kWalnut, kPaper);
        for (float a : { 36.0f, 58.6f }) { const Face f = in.face(a, kFloor); s.bookcase(f, -1.6f, 1.6f, 0, 2.9f, kPine * .8f); s.solid(f, -1.6f, 1.6f, 0, 2.9f, 0, .34f, Surface::Wood); }
        const Face mid = in.face(47.2f, kFloor);                 // prints, hung close
        for (int r = 0; r < 2; ++r) for (int i = 0; i < 5; ++i) s.framed(mid, -2.8f + 1.4f * (float)i, 1.5f + 1.2f * (float)r, .5f, .38f, i * 3 + r, i & 1 ? kBlack * 2 : kPine);
        for (float a : { 38.0f, 56.6f }) {                      // tables of cards, casts and mugs
            const Vec3 p = s.at(a, -22.1f, kFloor);
            s.table(p, kNorth, 1.2f, .6f, .8f, kPine);
            for (int i = 0; i < 4; ++i) s.bust(p + Vec3(-.9f + .35f * (float)i, .8f, .25f), kNorth, .38f, i & 1 ? kMarble : kBronze * 2.0f, i);
            for (int i = 0; i < 6; ++i) lathe(s.tinyAt(p, NySkin::Plaster), p + Vec3(.55f + .16f * (float)(i % 4), .8f, -.3f + .2f * (float)(i / 4)), { { .04f, 0 }, { .045f, .1f }, { .038f, .1f }, { 0, .02f } }, i & 1 ? Vec3(.12f, .20f, .36f) : Vec3(.56f, .16f, .10f), 7);
            s.books(p + Vec3(-.5f, .8f, -.3f), kNorth, 5); s.books(p + Vec3(0, .8f, -.3f), kNorth, 3);
        }
        for (float a : { 40.5f, 53.9f }) { s.pendant(s.at(a, -22.0f, 10.3f), 3.0f, .26f, kBrass); s.lamp(s.at(a, -21.4f, 6.6f), 110, 11); }
    }
};

// ================================== upstairs ===================================
struct Rooms {
    Inner& s;
    void hang(const Wall& w, float t0, float t1, float y, int first, float big, const Vec3& frame) {
        // Pictures of different widths with a hand's breadth more between them than looks right.
        float t = t0 + .5f;
        for (int i = 0; t < t1 - 1.2f && i < 12; ++i) {
            const float hw = big * (.62f + .5f * s.rnd()), hh = std::min(1.25f, big * (.55f + .3f * s.rnd()));
            if (t + 2 * hw > t1 - .3f) break;
            s.framed(w.face(t + hw, 0), 0, y, hw, hh, first + i, frame);
            t += 2 * hw + 1.0f;
        }
    }
    void room(int which, float a0, float a1, float q, const Vec3& wallCol, const char* title, const char* placard, int first, float big, const Vec3& frame) {
        const float in = q * kWing0, out = q * kInSide, w0 = std::min(in, out), w1 = std::max(in, out), y = kUpper, mid = .5f * (w0 + w1), a = .5f * (a0 + a1);
        s.boards(a0, a1, w0, w1, y + .014f, .45f, kPine * (.8f + .1f * (float)(which % 3)), which & 1);
        const Wall outer = s.alongA(out, q > 0 ? kSouth : kNorth), inner = s.alongA(in + q * .012f, q > 0 ? kNorth : kSouth), west = s.alongW(a0 + .012f, kEast), east = s.alongW(a1, kWest);
        s.wall(NySkin::Plaster, outer, a0, a1, y, kRoomTop, {}, 0, wallCol);
        std::vector<Open> toCourt;
        for (float d : { 80.0f, 121.0f }) if (d > a0 && d < a1) toCourt.push_back({ d, y, 13.4f, 1.25f, -1 });
        s.wall(NySkin::Plaster, inner, a0, a1, y, kRoomTop, toCourt, 0, wallCol);
        for (const Open& o : toCourt) s.doorCase(NySkin::Varnished, inner.face(o.u), Open{ 0, y, 13.4f, 1.25f, -1 }, .2f, .1f, kWalnut);
        const Open door{ mid, y, 13.6f, 1.2f, -1 };
        const bool first_ = a0 < 65, last = a1 > 123;
        if (first_) s.wall(NySkin::Plaster, west, w0, w1, y, kRoomTop, {}, 0, wallCol);
        if (last) s.wall(NySkin::Plaster, east, w0, w1, y, kRoomTop, {}, 0, wallCol);
        for (int k = 0; k < 2; ++k) if (k ? !last : !first_) {
            const Wall& w = k ? east : west;
            s.wall(NySkin::Plaster, w, w0, w1, y, kRoomTop, { door }, k ? .5f : 0, wallCol);
            s.doorCase(NySkin::Varnished, w.face(mid), Open{ 0, y, 13.6f, 1.2f, -1 }, .22f, .12f, kWalnut);
            if (k) { for (float e : { -1.0f, 1.0f }) s.solid(a1, a1 + .5f, std::min(mid + e * 1.2f, e > 0 ? w1 : w0), std::max(mid + e * 1.2f, e > 0 ? w1 : w0), y, kRoomTop); s.solid(a1, a1 + .5f, mid - 1.2f, mid + 1.2f, 13.6f, kRoomTop); s.floor(NySkin::Varnished, a1, a1 + .5f, mid - 1.2f, mid + 1.2f, y + .013f, kWalnut); }
        }
        for (const Wall& w : { outer }) s.strip(NySkin::Varnished, w, a0, a1, y, y + .9f, .04f, kWalnut);
        s.cornice(NySkin::Plaster, a0, a1, w0, w1, kRoomTop - .5f, { { .05f, 0 }, { .1f, .2f }, { .35f, .4f }, { .4f, .5f } }, kPale);
        // Daylight falls through milk glass; round it a flat border.
        const float x0 = a0 + 2.2f, x1 = a1 - 2.2f, z0 = mid - 3.2f, z1 = mid + 3.2f, t = kRoomTop;
        s.ceiling(NySkin::Plaster, a0, a1, w0, z0, t, kPale); s.ceiling(NySkin::Plaster, a0, a1, z1, w1, t, kPale); s.ceiling(NySkin::Plaster, a0, x0, z0, z1, t, kPale); s.ceiling(NySkin::Plaster, x1, a1, z0, z1, t, kPale);
        const Vec3 c = s.at(a, mid, t + .35f);
        const int n = 6;
        for (int i = 0; i < n; ++i) for (int k = 0; k < 3; ++k) { const float p0 = lerpf(x0, x1, (float)i / (float)n) + .05f, p1 = lerpf(x0, x1, (float)(i + 1) / (float)n) - .05f, r0 = lerpf(z0, z1, (float)k / 3.0f) + .05f, r1 = lerpf(z0, z1, (float)(k + 1) / 3.0f) - .05f; facing(s.fine.at(c).glow, -kUpY, s.at(p0, r0, t + .35f), s.at(p1, r0, t + .35f), s.at(p1, r1, t + .35f), s.at(p0, r1, t + .35f), Vec3(.70f, .74f, .74f) * (i + k & 1 ? 1.0f : .95f)); }
        facing(s.fineAt(c, NySkin::Brushed), -kUpY, s.at(x0, z0, t + .37f), s.at(x1, z0, t + .37f), s.at(x1, z1, t + .37f), s.at(x0, z1, t + .37f), kSteel * .6f);
        for (const Vec3& d : { kNorth, kSouth, kEast, kWest }) { const Face f(s.at(d.x > 0 ? x0 : d.x < 0 ? x1 : a, d.z > 0 ? z0 : d.z < 0 ? z1 : mid, 0), d); const float r = d.x != 0 ? 3.2f : .5f * (x1 - x0); panel(s.fineAt(c, NySkin::Plaster), f, -r, r, t, t + .37f, 0, kPale * .9f); }
        s.lamp(s.at(a, mid, t - .7f), 190, 15);
        // The pictures, three walls or four; benches; a rope before the best one.
        hang(outer, a0 + .5f, a1 - .4f, y + 2.35f, first, big, frame);
        if (toCourt.empty()) hang(inner, a0 + .5f, a1 - .4f, y + 2.35f, first + 5, big, frame);
        else { hang(inner, a0 + .4f, toCourt[0].u - 1.7f, y + 2.35f, first + 5, big, frame); hang(inner, toCourt[0].u + 1.7f, a1 - .4f, y + 2.35f, first + 3, big, frame); }
        for (int k = 0; k < 2; ++k) {
            const Wall& w = k ? east : west;
            if (k ? last : first_) s.framed(w.face(mid), 0, y + 2.5f, 2.6f, 1.45f, first + 7 + k, frame);
            else for (float e : { -4.0f, 4.0f }) s.framed(w.face(mid + e), 0, y + 2.3f, .85f, 1.05f, first + 2 + k + (e > 0 ? 4 : 0), frame);
        }
        if (first_ || last) { const float x = first_ ? a0 + 1.3f : a1 - 1.3f; s.ropes({ s.at(x, mid - 2.6f, y), s.at(x, mid, y), s.at(x, mid + 2.6f, y) }, Vec3(.34f, .05f, .05f)); s.look(s.at(first_ ? x + .8f : x - .8f, mid, y), first_ ? kWest : kEast, placard); }
        else s.look(s.at(a + 2.6f, mid + q * 4.9f, y), q > 0 ? kNorth : kSouth, placard);
        for (float e : { -2.0f, 2.0f }) s.bench(s.at(a + e, mid, y), e < 0 ? kSouth : kNorth, .95f, kLeather);
        s.seat(s.at(a - 2.0f, mid - .8f, y), kSouth, "A bench among the pictures");
        s.room(title, a0, a1, w0, w1, y, kRoomTop, .36f, .8f);
    }
};
} // namespace

void museumGround(Inner& s) {
    Shown x{ s };
    x.court();
    x.arms();
    x.river();
    x.pots();
    x.shop();
}

void museumPictures(Inner& s) {
    Rooms r{ s };
    const float a0 = kInHallA1 + .6f, a1 = 83.3f, a2 = 103.6f, a3 = kCourtA1 + .1f;
    const Vec3 red(.30f, .07f, .07f), white(.62f, .60f, .55f), green(.10f, .20f, .16f), blue(.10f, .15f, .28f), ochre(.44f, .32f, .13f), plum(.24f, .12f, .20f);
    r.room(0, a0, a1 - .5f, -1, red, "Ashgrove Museum, portraits", "The Ashgrove family, all of them at once", 2, .95f, kGilt);
    r.room(1, a1, a2 - .5f, -1, green, "Ashgrove Museum, landscapes", "Orchard at noon, painted from memory", 4, 1.25f, kGilt * .9f);
    r.room(2, a2, a3, -1, white, "Ashgrove Museum, modern room", "Untitled. The painter would not say.", 1, 1.35f, kBlack * 2.5f);
    r.room(3, a0, a1 - .5f, 1, blue, "Ashgrove Museum, sea pictures", "Harbour, evening, the ferry late", 9, 1.2f, kGilt);
    r.room(4, a1, a2 - .5f, 1, ochre, "Ashgrove Museum, still lifes", "Seven fruits, one of them wax", 3, .85f, kWalnut * 1.8f);
    r.room(5, a2, a3, 1, plum, "Ashgrove Museum, weavings", "Hanging from a house on stilts", 8, 1.3f, kPine);
}

// ================================ the glass hall ===============================
void museumGarden(Inner& s) {
    const NySkin S = NySkin::Stone;
    const float a0 = kCourtA1 + .6f, a1 = kStairA0, a2 = kBackA, hw = kPassW, g = kGlassFloor;
    const Vec3 plain(.58f, .56f, .52f), slate(.20f, .22f, .23f);
    // The way down: plain modern walls, one line of light, posters of past shows.
    s.tiles(NySkin::Terrazzo, a0 - .6f, a1, -hw, hw, kFloor + .014f, 1.2f, plain, plain * .9f);
    const int n = 22;
    const float rise = (kFloor - g) / (float)n, tread = .36f, foot = a1 + tread * (float)n;
    s.flight(s.at(foot, 0, g), kWest, hw - .05f, n, rise, tread, plain, S, 0);
    s.tiles(NySkin::Terrazzo, foot, a2, -hw, hw, g + .014f, 1.2f, slate, slate * 1.15f);
    s.solid(a1, a2, -hw, hw, 0, g);
    for (float q : { -1.0f, 1.0f }) {
        const Wall w = s.alongA(q * hw, q > 0 ? kSouth : kNorth);
        s.wall(NySkin::Plaster, w, a0, a2 - .4f, 0, kPassTop, {}, 0, plain * 1.08f);
        s.rail(s.at(foot, q * (hw - .15f), g + .05f), s.at(a1, q * (hw - .15f), kFloor), .95f, Inner::Rail::Brass, false);
        for (int i = 0; i < 2; ++i) s.framed(w.face(127.0f + 3.6f * (float)i, kFloor), 0, 2.0f, .75f, 1.05f, i * 3 + (q > 0 ? 5 : 1), kBlack * 2);
        s.framed(w.face(145.6f, g), 0, 2.3f, 1.2f, 1.4f, q > 0 ? 7 : 8, kBlack * 2);
        panel(s.mid.at(w.on(138, 7)).glow, w.face(137.0f, 0, .03f), -11.5f, 11.5f, 7.9f, 8.05f, 0, Vec3(.9f, .88f, .8f));
    }
    s.ceiling(NySkin::Plaster, a0, a2 - .4f, -hw, hw, kPassTop, plain * .9f);
    const Wall end = s.alongW(a2 - .4f, kWest);
    s.wall(NySkin::Plaster, end, -hw, hw, 0, kPassTop, { Open{ 0, 0, 4.0f, hw - .4f, 0 } }, 0, plain, 6);
    for (float a : { 128.4f, 137.0f, 145.4f }) s.lamp(s.at(a, 0, 7.6f), 110, 11);
    s.room("Ashgrove Museum, passage", a0, a2, -hw, hw, g, kPassTop, .24f, .8f);

    // The hall itself: a winter garden with a pool, a cafe among palms.
    const float h1 = kGlassA, w = kGlassW - .35f;
    s.tiles(NySkin::Terrazzo, a2, h1, -w, w, g + .014f, 2.5f, slate * 1.5f, slate * 1.35f);
    const Vec3 c = s.at(173.0f, 6.0f, g);
    auto basin = [&](const Vec3& at, float ha, float hd, float h, const Vec3& in, bool water) {
        const std::vector<Vec3> r = rect(at - Vec3(ha, 0, hd), at + Vec3(ha, 0, hd));
        sweep(s.midAt(at, S), r, true, at.y, { { 0, 0 }, { 0, h - .08f }, { .05f, h - .06f }, { .05f, h }, { -.3f, h }, { -.3f, h - .15f } }, plain);
        lid(s.midAt(at, water ? NySkin::Metal : NySkin::Grass), offset(r, true, -.3f), at.y + h - .12f, in);
        s.out.solid(at + kUpY * (.5f * h), Vec3(ha + .05f, .5f * h, hd + .05f));
    };
    basin(c, 7.0f, 3.2f, .5f, kWaterTint * 1.8f, true);
    for (int i = 0; i < 14; ++i) { const Vec3 p = c + Vec3(-6.0f + 12.0f * s.rnd(), .405f, -2.4f + 4.8f * s.rnd()); annulus(s.midAt(p, NySkin::Grass), p + kUpY * (.004f * (float)(i % 5)), 0, .28f + .2f * s.rnd(), Vec3(.12f, .28f, .10f), Vec3(.16f, .34f, .12f), 9); if (i % 4 == 0) for (int k = 0; k < 6; ++k) { const Vec3 d = turned(TWO_PI * (float)k / 6.0f); tri(s.midAt(p, NySkin::Plaster), kUpY, p + kUpY * .05f, p + d * .16f + rightOfDir(d) * .06f + kUpY * .14f, p + d * .16f - rightOfDir(d) * .06f + kUpY * .14f, Vec3(.70f, .42f, .48f)); } }
    // Beds full of leaves along the low side and at the corners.
    for (int i = 0; i < 5; ++i) {
        const Vec3 b = s.at(156.0f + 9.4f * (float)i, i % 2 ? -19.2f : 19.0f, g);
        basin(b, 3.6f, 1.6f, .55f, Vec3(.07f, .05f, .035f), false);
        s.palm(b + Vec3(-1.6f, .0f, 0), 5.2f + .6f * (float)(i % 3), plain * .8f); s.palm(b + Vec3(1.7f, 0, .3f), 3.9f, plain * .8f);
        for (int k = 0; k < 12; ++k) {
            const Vec3 p = b + Vec3(-3.0f + 6.0f * s.rnd(), .45f, -1.1f + 2.2f * s.rnd());
            const Vec3 leaf(.10f + .08f * s.rnd(), .24f + .16f * s.rnd(), .08f);
            for (int j = 0; j < 5; ++j) { const Vec3 d = turned(1.3f * (float)j + s.rnd()), r = rightOfDir(d) * .09f, m = p + d * .28f + kUpY * .45f, t = p + d * .62f + kUpY * .38f; Mesh& q = s.midAt(b, NySkin::Grass); quad(q, p, m - r, t, m + r, leaf); quad(q, p, m + r, t, m - r, leaf * .8f); }
        }
    }
    // Figures of steel hung on wires, that turn when a door is opened.
    const Vec3 m0 = s.at(173.0f, 6.0f, 11.6f);
    rod(s.midAt(m0, NySkin::Ironwork), m0, m0 + kUpY * 3.6f, .015f, .015f, kIron, 4);
    const Vec3 bright[4] = { { .60f, .10f, .06f }, { .07f, .16f, .42f }, { .72f, .52f, .10f }, { .05f, .05f, .055f } };
    std::vector<std::pair<Vec3, float>> arms{ { m0, 3.4f } };
    for (int i = 0; i < 5; ++i) {
        const Vec3 p = arms[(size_t)i].first; const float len = arms[(size_t)i].second;
        const Vec3 d = turned(1.1f * (float)i + .4f), l = p - d * (.35f * len) - kUpY * .1f, r = p + d * (.65f * len) - kUpY * .1f;
        bent(s.midAt(m0, NySkin::Enamel), { l, p, r }, .02f, kBlack * 2);
        const Vec3 plate = l - kUpY * .5f; const float k = .28f * len * .7f;
        rod(s.midAt(m0, NySkin::Ironwork), l, plate + kUpY * k * .6f, .008f, .008f, kIron, 3);
        for (const Vec3& side : { rightOfDir(d), -rightOfDir(d) }) { const Face f(plate, side); std::vector<P2> o; for (int j = 0; j < 9; ++j) { const float t = TWO_PI * (float)j / 9.0f; o.push_back({ std::sin(t) * k * (1 + .3f * std::sin(2 * t)) * (side.x > 0 ? 1.0f : -1.0f), std::cos(t) * k * .65f }); } patch(s.midAt(m0, NySkin::Metal), f, .01f, o, bright[i % 4]); }
        rod(s.midAt(m0, NySkin::Ironwork), r, r - kUpY * .7f, .008f, .008f, kIron, 3);
        arms.push_back({ r - kUpY * .7f, len * .78f });
    }
    // Coffee. The counter looks at the pool.
    const Face bar_(s.at(186.0f, -15.4f, g), kNorth);
    s.counter(bar_, -3.6f, 3.6f, 1.05f, .7f, kPine, plain);
    s.till(bar_.at(3.0f, 1.08f, -.35f), kSouth);
    bit(s.midAt(bar_.o, NySkin::Metal), bar_, -2.6f, 1.32f, -.35f, .45f, .25f, .25f, kSteelGrey * 1.2f);
    for (int i = 0; i < 3; ++i) rod(s.tinyAt(bar_.o, NySkin::Enamel), bar_.at(-2.9f + .3f * (float)i, 1.35f, -.08f), bar_.at(-2.9f + .3f * (float)i, 1.28f, .06f), .02f, .025f, kBlack, 5);
    for (int i = 0; i < 4; ++i) { const Vec3 p = bar_.at(-1.4f + .95f * (float)i, 1.06f, -.3f); lathe(s.tinyAt(p, NySkin::Metal), p, { { .16f, 0 }, { .03f, .03f }, { .03f, .14f }, { .24f, .17f }, { .24f, .19f }, { 0, .19f } }, kPale, 10); lathe(s.tinyAt(p, NySkin::Plaster), p, { { .19f, .19f }, { .2f, .3f }, { .15f, .33f }, { 0, .33f } }, i % 2 ? Vec3(.24f, .11f, .05f) : Vec3(.62f, .44f, .16f), 10); }
    const Face shelf(s.at(186.0f, -17.9f, g), kNorth);
    slab(s.midAt(shelf.o, NySkin::Softwood), shelf, -3.6f, 3.6f, 0, 2.2f, -.3f, 0, kPine * .85f);
    s.solid(shelf, -3.6f, 3.6f, 0, 2.2f, -.3f, 0, Surface::Wood);
    for (int r = 0; r < 2; ++r) for (int i = 0; i < 16; ++i) lathe(s.tinyAt(shelf.o, NySkin::Paper), shelf.at(-3.3f + .43f * (float)i, 1.15f + .5f * (float)r, .14f), { { .05f, 0 }, { .06f, .11f }, { .05f, .11f }, { 0, .02f } }, i % 3 ? kPaper : Vec3(.14f, .24f, .30f), 6);
    for (int r = 0; r < 2; ++r) slab(s.tinyAt(shelf.o, NySkin::Softwood), shelf, -3.5f, 3.5f, 1.11f + .5f * (float)r, 1.15f + .5f * (float)r, 0, .28f, kPine);
    s.sign(shelf, 0, 2.35f, .3f, "GARDEN CAFE", slate, kPaper);
    s.place(NyUse::Shop, bar_.at(0, 0, .6f), kSouth, "The garden cafe");
    int k = 0;
    for (const P2& t : { P2{ 178.0f, -11.0f }, P2{ 182.0f, -8.4f }, P2{ 186.4f, -10.6f }, P2{ 190.6f, -8.0f }, P2{ 194.0f, -11.6f }, P2{ 178.2f, -6.0f }, P2{ 187.4f, -5.4f } }) {
        const Vec3 p = s.at(t.x, t.y, g);
        s.roundTable(p, .45f, kPale);
        for (int j = 0; j < 2 + k % 2; ++j) { const Vec3 d = turned(.8f * (float)k + TWO_PI * (float)j / (float)(2 + k % 2)); s.chair(p + d * .78f, -d, kSteelGrey, j & 1 ? Vec3(.50f, .13f, .08f) : Vec3(.12f, .28f, .32f)); }
        ++k;
    }
    s.seat(s.at(180.2f, -10.4f, g), kNorth, "A cafe chair under the glass");
    for (float a : { 157.0f, 165.4f }) { s.bench(s.at(a, 1.4f, g), kNorth, 1.3f, kPine); }
    const Vec3 torso = s.at(158.6f, -8.5f, g);
    s.plinth(torso, .8f, .5f, slate);
    for (int i = 0; i < 7; ++i) { const float t = (float)i / 6.0f; ball(s.midAt(torso, S), torso + Vec3(.3f * std::sin(3.0f * t), .8f + 2.3f * t, .15f * std::cos(4.0f * t)), Vec3(.55f - .25f * t, .42f, .42f - .12f * t), kMarble * (.9f + .02f * (float)i), 7, 11); }
    s.out.solid(torso + kUpY * 1.5f, Vec3(.85f, 1.5f, .85f));
    s.look(torso + Vec3(1.7f, 0, 0), kWest, "Seven stones agreeing");
    // Painted plate, bolted together until it stood up, and a gate that leads nowhere.
    const Vec3 red = s.at(167.0f, -11.0f, g), gate = s.at(192.5f, 3.0f, g);
    Mesh& iron = s.midAt(red, NySkin::Metal);
    for (int i = 0; i < 6; ++i) {
        const float t = 1.05f * (float)i;
        const Vec3 along = normalize(turned(t) + kUpY * (.5f + .35f * (float)(i % 3))), across = rightOfDir(turned(t)), up = normalize(cross(along, across)), mid = red + kUpY * (.75f + .42f * (float)i) + turned(t + 2.0f) * .35f;
        block(iron, mid, along * (1.3f - .1f * (float)i), up * .05f, across * (.42f - .04f * (float)i), bright[i % 3 ? 0 : 2]);
    }
    rod(iron, red, red + kUpY * 3.0f, .09f, .06f, kBlack * 2, 8);
    s.out.solid(red + kUpY * 1.5f, Vec3(1.0f, 1.5f, 1.0f), Surface::Metal);
    for (int i = 0; i < 5; ++i) {
        const float hw2 = 2.1f - .32f * (float)i, top2 = 4.2f - .55f * (float)i, x = .5f * (float)i;
        for (float q : { -1.0f, 1.0f }) bit(s.midAt(gate, NySkin::Metal), Face(gate + kEast * x, kWest), q * hw2, .5f * top2, 0, .08f, .5f * top2, .08f, bright[1] * (1.0f + .25f * (float)i));
        bit(s.midAt(gate, NySkin::Metal), Face(gate + kEast * x, kWest), 0, top2 + .08f, 0, hw2 + .08f, .08f, .08f, bright[1] * (1.0f + .25f * (float)i));
    }
    for (float q : { -1.0f, 1.0f }) s.out.solid(gate + Vec3(1.0f, 1.8f, q * 1.5f), Vec3(1.1f, 1.8f, .7f), Surface::Metal);
    s.look(red + Vec3(-1.9f, 0, 0), kEast, "Argument in red");
    for (const P2& t : { P2{ 158, -13 }, P2{ 158, 12 }, P2{ 173, -13 }, P2{ 173, 13.5f }, P2{ 189, -12 }, P2{ 189, 10 } }) { const Vec3 p = s.at(t.x, t.y, g); rod(s.midAt(p, NySkin::Metal), p, p + kUpY * 3.3f, .05f, .04f, kSteelGrey, 6); ball(s.fine.at(p).glow, p + kUpY * 3.5f, Vec3(.24f, .24f, .24f), kMilkGlass, 6, 10); s.lamp(p + kUpY * 3.5f, 150, 14); s.out.solid(p + kUpY * 1.6f, Vec3(.07f, 1.6f, .07f), Surface::Metal); }
    s.room("Ashgrove Museum, glass hall", a2, h1, -w, w, g, 14, .8f, .45f);
}

} // namespace nyb
} // namespace pm
