// The west end of St Aldric's above and beside the great door: a stair that climbs
// once round the south tower, the font in the north one, the ringers' floor over it,
// the organ loft between them and the triforium, a gallery along either side.
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace church;

namespace {
const Vec3 kAshlar(.60f, .565f, .49f), kAshlarDim(.50f, .465f, .40f), kRib(.64f, .61f, .55f), kTile(.56f, .52f, .43f), kDark(.085f, .085f, .095f);
const Vec3 kOldOak(.19f, .11f, .06f), kPipe(.52f, .50f, .44f);

struct Towers {
    Inner& s;
    NySkin S = NySkin::Stone;
    const float a0 = kInTowerA0, a1 = kInTowerA1;

    static float lo(float q, float x, float y) { return std::min(q * x, q * y); }
    static float hi(float q, float x, float y) { return std::max(q * x, q * y); }

    // The four walls of a tower room with its doors and the two windows it has.
    void walls(float q, float head) {
        const float w0 = lo(q, kInTowerW0, kInTowerW1), w1 = hi(q, kInTowerW0, kInTowerW1);
        const Wall west = s.alongW(a0, kEast), east = s.alongW(a1, kWest), outer = s.alongA(q * kInTowerW1, q > 0 ? kSouth : kNorth), inner = s.alongA(q * kInTowerW0, q > 0 ? kNorth : kSouth);
        const Open street{ q * kTowerW, kFloor, 4.45f, 1.45f, -1 }, high{ q * kTowerW, 12.6f, 14.6f, 1.7f, 1.0f }, side{ 17.5f, 5.0f, head > 15 ? 11.5f : 9.7f, 1.9f, 1.0f };
        const Open aisle{ q * 12.0f, kFloor, 2.9f, 1.2f, .6f }, upper{ q * 10.2f, kLoft, 15.6f, .6f, .6f }, loft{ 21.45f, kLoft, 15.6f, .6f, .6f };
        s.wall(S, west, w0, w1, kFloor, 11.0f, { street }, .05f, kAshlarDim);
        s.wall(S, west, w0, w1, 11.0f, head, { high }, head > 15 ? .85f : 0.0f, kAshlarDim, 4);
        if (head > 15) s.stained(west.face(q * kTowerW, 0, -.85f), Open{ 0, 12.6f, 14.6f, 1.7f, 1.0f }, 2, 4, kRib, false);
        s.wall(S, outer, a0, a1, kFloor, head, { side }, .3f, kAshlarDim, 4);
        s.stained(outer.face(17.5f, 0, -.3f), Open{ 0, 5.0f, side.spring, 1.9f, 1.0f }, 3, q > 0 ? 2 : 0, kRib, true);
        s.wall(S, east, w0, w1, kFloor, kLoft, { aisle }, a1 - kTowerA1 < 0 ? kTowerA1 - a1 : 0, kAshlarDim);
        s.wall(S, inner, a0, a1, kFloor, kLoft, {}, 0, kAshlarDim);
        s.wall(S, east, w0, w1, kLoft, 18, { upper }, kTowerA1 - a1, kAshlarDim);
        s.wall(S, inner, a0, a1, kLoft, 18, { loft }, 1.1f, kAshlarDim);
        if (head < 15) { s.wall(S, west, w0, w1, kLoft, 18, {}, 0, kAshlarDim); s.wall(S, outer, a0, a1, kLoft, 18, {}, 0, kAshlarDim); }
        // The same two doors from the aisle and from the triforium.
        const Wall face = s.alongW(kTowerA1 + .01f, kEast);
        s.wall(S, face, q * kInNave, q * kInAisle, kFloor, 13.6f, { aisle }, 0, kAshlar);
        s.wall(S, face, q * 7.9f, q * 11.7f, kLoft, 19.7f, { upper }, 0, kAshlarDim);
        surround(s.midAt(face.on(q * 12, 3), S), face.face(q * 12), Open{ 0, kFloor, 2.9f, 1.2f, .6f }, .04f, .3f, 0, .14f, kRib, 5);
        surround(s.midAt(east.on(q * 12, 3), S), east.face(q * 12), Open{ 0, kFloor, 2.9f, 1.2f, .6f }, .04f, .24f, 0, .1f, kRib, 5);
        facing(s.fineAt(s.at(a1, q * 12.0f), S), kUpY, s.at(a1 - .1f, q * 10.8f, kFloor + .015f), s.at(kTowerA1 + .1f, q * 10.8f, kFloor + .015f), s.at(kTowerA1 + .1f, q * 13.2f, kFloor + .015f), s.at(a1 - .1f, q * 13.2f, kFloor + .015f), kAshlarDim);
        // Sills of the two doors above.
        s.floor(S, a1, kTowerA1, lo(q, 9.6f, 10.8f), hi(q, 9.6f, 10.8f), kLoft + .012f, kAshlarDim);
        s.floor(S, 20.85f, 22.05f, lo(q, kInNave, kInTowerW0), hi(q, kInNave, kInTowerW0), kLoft + .012f, kAshlarDim);
        const Vec3 c = s.at(kInFront, q * kInTowerW1, 0);
        for (const Vec3& p : { c + Vec3(-1.1f, 0, 0), s.at(a1 - .15f, q * (kInTowerW1 - .15f)) }) rod(s.fineAt(p, S), p + kUpY * kFloor, p + kUpY * head, .16f, .16f, kRib, 6);
    }

    void stair() {
        const float rise = (kLoft - kFloor) / (float)(2 * kStairA + 2 * kStairW), ta = (a1 - a0 - 3.0f) / (float)kStairA, tw = (kInTowerW1 - kInTowerW0 - 3.0f) / (float)kStairW, T = .32f, n = -kInTowerW0, z = -kInTowerW1;
        s.tiles(NySkin::Terrazzo, a0, a1, z, n, kFloor + .014f, 1.3f, kTile, kDark);
        const float y1 = kFloor + (float)kStairA * rise, y2 = y1 + (float)kStairW * rise, y3 = y2 + (float)kStairA * rise;
        s.flight(s.at(a1 - 1.5f, n - .75f, kFloor), kWest, .75f, kStairA, rise, ta, kAshlarDim, S, T);
        landing(a0, a0 + 1.5f, n - 1.5f, n, y1);
        s.flight(s.at(a0 + .75f, n - 1.5f, y1), kSouth, .75f, kStairW, rise, tw, kAshlarDim, S, T);
        landing(a0, a0 + 1.5f, z, z + 1.5f, y2);
        s.flight(s.at(a0 + 1.5f, z + .75f, y2), kEast, .75f, kStairA, rise, ta, kAshlarDim, S, T);
        landing(a1 - 1.5f, a1, z, z + 1.5f, y3);
        s.flight(s.at(a1 - .75f, z + 1.5f, y3), kNorth, .75f, kStairW, rise, tw, kAshlarDim, S, T);
        landing(a1 - 1.5f, a1, n - 1.5f, n, kLoft);
        const float in = 1.44f;
        s.rail(s.at(a1 - 1.5f, n - in, kFloor + rise), s.at(a0 + in, n - in, y1), 1.0f, Inner::Rail::Iron, false);
        s.rail(s.at(a0 + in, n - in, y1), s.at(a0 + in, z + in, y2), 1.0f, Inner::Rail::Iron, false);
        s.rail(s.at(a0 + in, z + in, y2), s.at(a1 - in, z + in, y3), 1.0f, Inner::Rail::Iron, false);
        s.rail(s.at(a1 - in, z + in, y3), s.at(a1 - in, n - 1.5f, kLoft), 1.0f, Inner::Rail::Iron, false);
        s.rail(s.at(a1 - 1.5f, n - 1.44f, kLoft), s.at(a1 - 1.5f, n - .05f, kLoft), 1.0f, Inner::Rail::Iron);
        s.boards(a0, a1, z, n, 17.99f, .9f, kOldOak);
        s.ceiling(NySkin::Wood, a0, a1, z, n, 17.95f, kOldOak);
        for (float a = a0 + .8f; a < a1; a += 1.4f) beam(s.fineAt(s.at(a, -14), NySkin::Wood), s.at(a, z, 17.8f), s.at(a, n, 17.8f), .13f, kOldOak * .8f);
        s.chandelier(s.at(18, -14, 17.7f), 7.0f, .9f, 8, kIron * 1.5f);
        s.lamp(s.at(18, -14, 10.2f), 170, 15);
        s.lamp(s.at(18, -13.4f, 4.4f), 110, 9);
        s.look(s.at(a1 - .75f, n - 1.0f, kLoft), kSouth, "The stair of the south tower");
        // Candles, cards and a guide to the church, sold from under the stair.
        const Face f(s.at(18.0f, -15.3f, kFloor), kNorth);
        s.counter(f, -1.7f, 1.7f, 1.0f, .6f, kOldOak * 1.3f, kOldOak * 1.8f);
        s.till(f.at(1.2f, 1.02f, -.3f), kSouth);
        for (int i = 0; i < 9; ++i) s.candle(f.at(-1.5f + .1f * (float)(i % 5), 1.02f, -.2f - .16f * (float)(i / 5)), .16f + .03f * (float)(i % 3), .022f);
        for (int i = 0; i < 4; ++i) {                        // cards in a rack
            bit(s.tinyAt(f.o, NySkin::Wood), f, -.3f + .28f * (float)i, 1.16f, -.3f, .012f, .14f, .16f, kOldOak);
            for (int k = 0; k < 3; ++k) bit(s.tinyAt(f.o, NySkin::Plaster), f, -.16f + .28f * (float)(i % 3), 1.10f + .06f * (float)k, -.2f - .08f * (float)k, .10f, .07f, .004f, Vec3(.3f + .1f * (float)k, .2f + .1f * (float)i, .45f - .1f * (float)k));
        }
        s.sign(Face(f.at(0, 0, -1.2f), kNorth), 0, 2.45f, .16f, "CANDLES AND CARDS", kOldOak, kGilt);
        for (float u : { -1.3f, 1.3f }) rod(s.tinyAt(f.o, NySkin::Ironwork), f.at(u, 2.6f, -1.17f), f.at(u, 3.6f, -1.17f), .01f, .01f, kIron, 4);
        s.place(NyUse::Shop, f.at(0, 0, .55f), kSouth, "Candles and cards");
    }
    void landing(float x0, float x1, float w0, float w1, float y) {
        const Vec3 c = s.at(.5f * (x0 + x1), .5f * (w0 + w1), y - .16f);
        block(s.fineAt(c, S), c, Vec3(.5f * (x1 - x0), 0, 0), kUpY * .16f, Vec3(0, 0, .5f * (w1 - w0)), kAshlarDim);
        s.solid(x0, x1, w0, w1, y - .32f, y);
    }

    void baptistery() {
        const float w0 = kInTowerW0, w1 = kInTowerW1;
        s.tiles(NySkin::Terrazzo, a0, a1, w0, w1, kFloor + .014f, 1.1f, kTile, Vec3(.10f, .20f, .22f));
        const Vec3 v[4] = { s.at(a0, w0), s.at(a1, w0), s.at(a1, w1), s.at(a0, w1) };
        s.vault(S, v, 8.6f, 4.6f, .5f, Vec3(.10f, .17f, .34f), kGilt, .13f, 7);
        for (int i = 0; i < 60; ++i) {                       // gold stars on the blue, thicker towards the middle
            const float t = TWO_PI * .381966f * (float)i, r = .75f + 3.1f * std::sqrt((float)i / 60.0f), x = std::cos(t) * r, z = std::sin(t) * r;
            const float n = std::max(std::fabs(x) / 4.19f, std::fabs(z) / 4.5f), over = std::min(std::fabs(x) / 4.19f, std::fabs(z) / 4.5f), k = n - over < .05f ? 0.0f : over;
            if (k == 0.0f || n > .92f) continue;
            const float y = 8.6f + 4.6f * std::sqrt(std::max(2.25f - (over + .5f) * (over + .5f), 0.0f)) / 1.41421f - .16f;
            ball(s.midAt(s.at(18, 14), NySkin::GoldLeaf), s.at(18.01f + x, 13.9f + z, y), Vec3(.07f, .02f, .07f), kGilt * 1.3f, 2, 5);
        }
        // The font: three steps, eight sides, a spire of oak hung over it on a chain.
        const Vec3 c = s.at(17.6f, 14.4f, kFloor);
        for (int i = 0; i < 3; ++i) { const float r = 1.95f - .4f * (float)i; lathe(s.midAt(c, S), c, { { r, .15f * (float)i }, { r, .15f * (float)(i + 1) }, { r - .42f, .15f * (float)(i + 1) } }, i & 1 ? kAshlarDim : kRib, 8); s.out.solid(c + kUpY * (.075f + .15f * (float)i), Vec3(r * .86f, .075f, r * .86f)); }
        const Vec3 b = c + kUpY * .45f;
        lathe(s.midAt(c, S), b, { { .5f, 0 }, { .32f, .15f }, { .28f, .5f }, { .62f, .74f }, { .70f, .80f }, { .70f, 1.12f }, { .56f, 1.14f }, { .5f, .95f } }, kRib, 8);
        annulus(s.midAt(c, NySkin::Metal), b + kUpY * 1.02f, 0, .53f, kWaterTint * 1.5f, kWaterTint * 1.7f, 12);
        for (int i = 0; i < 8; ++i) { const Vec3 d = turned(TWO_PI * (float)i / 8.0f + PI / 8.0f); disc(s.tinyAt(c, NySkin::GoldLeaf), Face(b + d * .655f + kUpY * .96f, d), 0, 0, .1f, .01f, kGilt, 8); }
        s.out.solid(b + kUpY * .55f, Vec3(.55f, .55f, .55f));
        const Vec3 cover = b + kUpY * 3.1f;
        spire(s.midAt(c, NySkin::Wood), cover, .62f, 2.6f, 8, kOldOak * 1.3f, 5);
        lathe(s.midAt(c, NySkin::Wood), cover, { { 0, -.12f }, { .60f, -.10f }, { .66f, .02f }, { .6f, .08f } }, kGilt, 8);
        rod(s.midAt(c, NySkin::Ironwork), cover + kUpY * 2.55f, s.at(17.6f, 14.4f, 12.6f), .018f, .018f, kIron, 5);
        s.lamp(s.at(18.9f, 13.0f, 5.6f), 150, 11);
        s.pendant(s.at(18.9f, 13.0f, 12.6f), 6.4f, .22f, kBrass);
        const Wall outer = s.alongA(kInTowerW1, kSouth);
        for (float a : { 14.9f, 20.4f }) { figure(s.midAt(outer.on(a, 0), S), outer.on(a, kFloor + 1.2f, .45f), kSouth, 1.9f, kAshlar, a < 16 ? Pose::Blessing : Pose::Reading); s.plinth(outer.on(a, kFloor, .45f), .36f, 1.2f, kRib); s.out.solid(outer.on(a, kFloor + 1.5f, .45f), Vec3(.4f, 1.5f, .4f)); }
        s.votives(s.at(21.7f, 16.6f, kFloor), kWest, 3, 8);
        s.look(s.at(15.35f, 14.4f, kFloor), kEast, "The font, cut from one stone in 1874");
        for (float w : { 10.3f, 11.4f }) s.chair(s.at(14.7f, w - .0f, kFloor), kEast, kOldOak, kLeather);
    }

    void ringersFloor() {
        const float w0 = kInTowerW0, w1 = kInTowerW1;
        s.boards(a0, a1, w0, w1, kLoft + .014f, .5f, kOldOak * 1.4f);
        s.solid(a0, a1, w0, w1, 13.3f, kLoft, Surface::Wood);
        s.coffers(NySkin::Wood, a0, a1, w0, w1, 17.95f, 4, 4, .3f, .12f, kOldOak * .9f, kOldOak * .55f);
        // Eight ropes in a ring, each with its woollen grip and its tail tucked up.
        const Vec3 c = s.at(17.6f, 14.2f, kLoft);
        const Vec3 wool[4] = { { .50f, .07f, .06f }, { .08f, .14f, .40f }, { .62f, .58f, .48f }, { .08f, .28f, .14f } };
        for (int i = 0; i < 8; ++i) {
            const Vec3 p = c + turned(TWO_PI * (float)i / 8.0f) * 2.3f;
            Mesh& m = s.tinyAt(p, NySkin::Plaster);
            rod(m, p + kUpY * 1.1f, p + kUpY * 4.1f, .014f, .014f, Vec3(.52f, .44f, .30f), 5);
            for (int k = 0; k < 4; ++k) rod(m, p + kUpY * (1.7f + .22f * (float)k), p + kUpY * (1.92f + .22f * (float)k), .036f, .036f, k & 1 ? wool[2] : wool[i % 4], 7);
            bent(m, { p + kUpY * 1.1f, p + Vec3(.09f, .85f, 0), p + Vec3(.03f, .72f, 0), p + Vec3(-.03f, .9f, 0), p + Vec3(0, 1.25f, 0) }, .014f, Vec3(.52f, .44f, .30f));
            bit(s.tinyAt(p, NySkin::Wood), Face(p, kEast), 0, .06f, 0, .28f, .06f, .22f, kOldOak * 1.6f);       // a box to stand on
        }
        const Wall outer = s.alongA(w1, kSouth), west = s.alongW(a0, kEast);
        const char* const peals[4][3] = { { "1889", "5040 CHANGES", "3 H 11 M" }, { "1907", "A NEW TENOR", "2 TONS 4" }, { "1919", "HALF MUFFLED", "FOR THE LOST" }, { "1931", "5088 CHANGES", "3 H 24 M" } };
        for (int i = 0; i < 4; ++i) {                        // what they rang, on painted boards
            const Face f = i < 2 ? outer.face(15.6f + 3.6f * (float)i, kLoft) : west.face(11.6f + 4.2f * (float)(i - 2), kLoft);
            slab(s.midAt(f.o, NySkin::SignBoard), f, -1.05f, 1.05f, 1.5f, 3.1f, 0, .06f, kBlack * 1.5f);
            surround(s.midAt(f.o, NySkin::Wood), f, Open{ 0, 1.5f, 3.1f, 1.05f, -1 }, 0, .08f, 0, .09f, kGilt * .7f);
            for (int k = 0; k < 3; ++k) text(s.tinyAt(f.o, NySkin::Plaster), f, 0, 2.62f - .46f * (float)k, k ? .17f : .26f, peals[i][k], kGilt * 1.2f, .06f, .07f);
        }
        s.bench(s.at(17.0f, w1 - .4f, kLoft), kSouth, 1.6f, kLeather);
        s.table(s.at(15.0f, w0 + .7f, kLoft), kNorth, .8f, .4f, .76f, kOldOak * 1.3f);
        s.books(s.at(14.7f, w0 + .7f, kLoft + .76f), kNorth, 4);
        s.pendant(s.at(17.6f, 14.2f, 17.7f), .9f, .2f, kIron * 1.5f);
        s.lamp(s.at(17.6f, 14.2f, 16.4f), 130, 11);
        s.look(s.at(17.6f, 14.2f, kLoft), kNorth, "Eight bells, hung in 1881");
        s.seat(s.at(17.0f, w1 - 1.05f, kLoft), kSouth, "The ringers' bench");
    }

    // The organ stands either side of the rose, its keys in the middle of the loft.
    void loft() {
        s.boards(kInFront, kTowerA1, -kInNave, kInNave, kLoft + .014f, .6f, kOldOak * 1.5f, false);
        const Face edge(s.at(kTowerA1 - .25f, 0, kLoft), kEast);
        balustrade(s.midAt(edge.o, S), edge, -kInNave, kInNave, 0, 0, kRib, 1.1f);
        s.solid(edge, -kInNave, kInNave, 0, 1.1f, -.17f, .17f);
        const Wall west = s.alongW(kInFront, kEast);
        for (float q : { -1.0f, 1.0f }) {
            const Face f = west.face(q * 5.95f, kLoft);
            Mesh& w = s.midAt(f.o, NySkin::Wood);
            slab(w, f, -1.25f, 1.25f, 0, 2.3f, 0, 1.3f, kOldOak * 1.2f);
            slab(w, f, -1.35f, 1.35f, 2.3f, 2.5f, 0, 1.45f, kOldOak * 1.6f);
            slab(w, f, -1.15f, 1.15f, 2.5f, 7.6f, 0, .5f, kOldOak * .7f);
            for (float u : { -1.2f, -.42f, .42f, 1.2f }) { slab(w, f, u - .06f, u + .06f, 2.5f, 7.4f, .5f, 1.3f, kOldOak * 1.3f); pinnacle(w, f.at(u, 7.4f, 1.2f), .09f, .3f, .9f, kGilt); }
            for (int g = 0; g < 3; ++g) {                    // three towers of pipes, tallest outside
                const float u = -.81f + .81f * (float)g;
                for (int i = 0; i < 5; ++i) {
                    const float x = u + .13f * (float)(i - 2), top = 6.5f - .28f * (float)std::abs(i - 2) - (g == 1 ? .9f : 0.0f), r = .058f;
                    Mesh& m = s.midAt(f.o, NySkin::Metal);
                    const float d = 1.18f - .05f * (float)std::abs(i - 2);
                    rod(m, f.at(x, 2.5f, d), f.at(x, 3.0f, d), .015f, r, kPipe, 7);
                    rod(m, f.at(x, 3.0f, d), f.at(x, top, d), r, r, kPipe, 7);
                    bit(m, f, x, 3.12f, d + r, .03f, .05f, .008f, kBlack);
                }
                const float y = 6.75f - (g == 1 ? .9f : 0.0f);
                surround(w, f, Open{ u, y - .2f, y, .33f, 1.0f }, 0, .07f, 1.0f, 1.3f, kGilt, 4, false);
            }
            s.solid(f, -1.3f, 1.3f, 0, 7.4f, 0, 1.4f, Surface::Wood);
        }
        const Face c(s.at(18.6f, 0, kLoft), kWest);            // the organist looks east over the keys
        Mesh& w = s.midAt(c.o, NySkin::Wood);
        bit(w, c, 0, .6f, -.55f, .95f, .6f, .35f, kOldOak * 1.4f);
        bit(w, c, 0, 1.35f, -.72f, .95f, .22f, .1f, kOldOak * 1.4f);
        for (int r = 0; r < 3; ++r) {
            bit(s.tinyAt(c.o, NySkin::Paper), c, 0, .86f + .09f * (float)r, -.12f - .12f * (float)r, .5f, .018f, .07f, kPaper);
            for (int i = 0; i < 24; ++i) if (i % 7 != 2 && i % 7 != 6) bit(s.tinyAt(c.o, NySkin::Moulded), c, -.48f + .04f * (float)i, .885f + .09f * (float)r, -.14f - .12f * (float)r, .009f, .012f, .045f, kBlack);
        }
        for (float q : { -.75f, .75f }) for (int i = 0; i < 12; ++i) rod(s.tinyAt(c.o, NySkin::Paper), c.at(q + .09f * (float)(i % 3 - 1), .9f + .1f * (float)(i / 3), -.2f), c.at(q + .09f * (float)(i % 3 - 1), .9f + .1f * (float)(i / 3), -.13f), .018f, .02f, kPaper, 6);
        s.papers(c.at(-.15f, 1.38f, -.55f), 1.57f, 2);
        s.solid(c, -.95f, .95f, 0, 1.55f, -.9f, -.1f, Surface::Wood);
        s.bench(c.at(0, 0, .45f), kEast, .6f, kLeather);
        s.deskLamp(c.at(.62f, 1.57f, -.72f), kWest, kLeatherGreen * 2);
        s.seat(c.at(0, 0, 1.05f), kEast, "The organ bench");
        s.lamp(c.at(0, 3.2f, .6f), 120, 11);
        s.chandelier(s.at(19.0f, 0, 29.6f), 12.2f, .7f, 8, kGilt * .8f);
        for (int i = 0; i < 8; ++i) s.chair(s.at(20.4f + .9f * (float)(i / 4), (i % 4 < 2 ? -4.6f : 2.9f) + .75f * (float)(i % 2) + (i % 4 < 2 ? 0.0f : .9f), kLoft), kEast, kOldOak, kLeather);
        s.look(s.at(21.9f, 0, kLoft), kEast, "The nave from the organ loft");
    }

    void triforium(float q) {
        const Wall back = s.alongA(q * 11.7f, q > 0 ? kSouth : kNorth);
        s.boards(kTowerA1, kTransA0, lo(q, 8.3f, 11.7f), hi(q, 8.3f, 11.7f), kLoft + .014f, .57f, kOldOak * 1.3f);
        s.wall(S, back, kTowerA1, kTransA0, kLoft, 17.5f, {}, 0, kAshlarDim * .85f);
        s.solid(kTowerA1, kTransA0, lo(q, kInNave, 8.3f), hi(q, kInNave, 8.3f), kLoft, 14.9f);
        s.solid(kTransA0, kInTransA0, lo(q, kInNave, 11.7f), hi(q, kInNave, 11.7f), kLoft, 18.2f);
        for (float a = kTowerA1; a < kTransA0 - 1; a += 14.0f) {
            const float e = a + 14.0f;
            facing(s.fineAt(s.at(a + 7, q * 10), NySkin::Wood), -kUpY, s.at(a, q * 11.7f, 17.42f), s.at(e, q * 11.7f, 17.42f), s.at(e, q * 8.2f, 19.75f), s.at(a, q * 8.2f, 19.75f), kOldOak * .7f);
        }
        for (float a = kTowerA1 + 1.75f; a < kTransA0; a += 3.5f) {
            Mesh& m = s.midAt(s.at(a, q * 10), NySkin::Wood);
            beam(m, s.at(a, q * 11.65f, 17.3f), s.at(a, q * 8.3f, 19.55f), .12f, kOldOak);
            if (std::fmod(a - kTowerA1, 7.0f) > 3) continue;
            beam(m, s.at(a, q * 11.6f, 16.3f), s.at(a, q * 10.1f, 18.3f), .09f, kOldOak);
            slab(m, back.face(a), -.14f, .14f, kLoft, 17.3f, 0, .16f, kOldOak);
        }
        // What a church puts out of sight: broken saints, stacked chairs, a crib, hoses.
        for (int i = 0; i < 5; ++i) {
            const float a = 30.0f + 14.0f * (float)i;
            const Vec3 p = back.on(a, kLoft, .55f);
            if (i % 2 == (q > 0 ? 0 : 1)) {
                figure(s.midAt(p, S), p + kUpY * .25f, turned(.6f * (float)i + (q > 0 ? PI : 0.0f)), 1.7f, kAshlar, i % 3 ? Pose::Blessing : Pose::Reading, 0);
                bit(s.midAt(p, S), Face(p, back.n), 0, .125f, 0, .38f, .125f, .35f, kAshlarDim);
                s.out.solid(p + kUpY * .9f, Vec3(.38f, .9f, .35f));
            } else {
                for (int k = 0; k < 3; ++k) for (int j = 0; j < 3; ++j) s.chair(p + s.at(.62f * (float)k - .6f, 0) - s.at(0, 0) + kUpY * (.17f * (float)j), back.n, kOldOak * 1.4f, kLeather);
                s.solid(a - .9f, a + .9f, lo(q, 11.7f, 10.75f), hi(q, 11.7f, 10.75f), kLoft, kLoft + 1.2f, Surface::Wood);
            }
        }
        for (float a : { 34.0f, 55.0f, 76.0f }) { s.pendant(s.at(a, q * 10.2f, 18.35f), 1.5f, .15f, kIron * 1.5f); s.lamp(s.at(a, q * 10.2f, 16.5f), 90, 13); }
        s.look(s.at(58.0f, q * 9.0f, kLoft), q > 0 ? kSouth : kNorth, q > 0 ? "The nave from the north triforium" : "The nave from the south triforium");
    }
};
} // namespace

void churchTowers(Inner& s) {
    Towers t{ s };
    t.walls(-1, 18);
    t.walls(1, 13.6f);
    t.stair();
    t.baptistery();
    t.ringersFloor();
    t.loft();
    t.triforium(-1);
    t.triforium(1);
}

} // namespace nyb
} // namespace pm
