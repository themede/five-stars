// St Aldric's from inside: ten bays of nave under rib vaults thirty metres up, with
// aisles, a triforium one can walk, a crossing, three bays of choir and an apse with
// an ambulatory round it. Every opening of the walls outside has its other side here.
#include "NyHallsB.h"
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace church;

namespace {
const Vec3 kAshlar(.60f, .565f, .49f), kAshlarDim(.50f, .465f, .40f), kWeb(.62f, .57f, .47f), kRib(.64f, .61f, .55f), kCreamTile(.56f, .52f, .43f), kDarkTile(.085f, .085f, .095f), kRedTile(.28f, .09f, .06f);
constexpr float kSpring = 21.0f, kRise = 8.94f, kPoint = .25f;             // of the high vaults
constexpr float kLow = 8.6f, kLowRise = 4.6f, kLowPoint = .8f;             // of the aisles'
constexpr float kArch = 8.0f, kArchHalf = 2.6f, kArchPoint = .9f, kWallHead = 30.6f;

struct Fabric {
    Inner& s;
    NySkin S = NySkin::Stone;

    Vec3 round(float deg, float r, float y = 0.0f) const { const float t = deg * PI / 180.0f; return s.at(kApseA + std::cos(t) * r, std::sin(t) * r, y); }

    void shaft(const Vec3& p, float r, float top, int sides = 6, bool relief = false) {
        lathe(relief ? s.midAt(p, S) : s.fineAt(p, S), p, { { r, 0 }, { r, top - .55f }, { 2.0f * r, top - .05f } }, kRib, sides);
        lathe(s.midAt(p, S), p, { { 1.9f * r, 0 }, { 1.8f * r, .4f }, { r + .004f, .7f } }, kRib, sides);
    }

    // One run of the main arcade with what is over it: triforium, clerestory, vault.
    void run(float a0, float a1, int bays, float q) {
        const Wall in = s.alongA(q * kInNave, q > 0 ? kSouth : kNorth), out = s.alongA(q * kInAisle, q > 0 ? kSouth : kNorth);
        std::vector<Open> arches, small, windows, low;
        const float bay = (a1 - a0) / (float)bays;
        for (int i = 0; i < bays; ++i) {
            const float a = a0 + bay * ((float)i + .5f);
            arches.push_back({ a, kFloor, kArch, kArchHalf, kArchPoint });
            for (float d : { -2.05f, 0.0f, 2.05f }) small.push_back({ a + d, 14.9f, 16.5f, .70f, 1.0f });
            windows.push_back({ a, 20.9f, 26.0f, 1.75f, 1.0f });
            low.push_back({ a, 4.6f, 9.6f, 1.75f, 1.0f });
        }
        // Next to the crossing the wall goes on round its pier.
        const float e0 = a0 == kTransA1 ? kInTransA1 : a0, e1 = a1 == kTransA0 ? kInTransA0 : a1;
        s.through(S, in, kNaveW - kInNave, e0, e1, kFloor, 13.8f, arches, kAshlar, 4);
        s.through(S, in, 1.0f, e0, e1, 13.8f, 18.4f, small, kAshlar, 2);
        s.wall(S, in, e0, e1, 18.4f, kWallHead, windows, .25f, kAshlar, 4);
        s.wall(S, out, a0, a1, kFloor, 13.6f, low, .45f, kAshlarDim, 4);
        for (float y : { 13.45f, 18.3f, 20.3f }) s.strip(S, in, e0, e1, y, y + .28f, .16f, kRib);
        s.strip(S, out, a0, a1, kFloor, kFloor + .35f, .12f, kAshlarDim * .8f);
        s.strip(S, out, a0, a1, 4.15f, 4.4f, .14f, kRib);
        for (int i = 0; i < bays; ++i) {
            const float a = arches[(size_t)i].u, left = a - .5f * bay, right = a + .5f * bay;
            const Face f = in.face(a), g = out.face(a);
            surround(s.midAt(f.o, S), f, Open{ 0, kFloor, kArch, kArchHalf, kArchPoint }, .08f, .36f, 0, .14f, kRib, 4, false);
            s.stained(f.by(0, 0, -.25f), Open{ 0, 20.9f, 26.0f, 1.75f, 1.0f }, 3, i + (q > 0 ? 2 : 0), kRib, false);
            s.stained(g.by(0, 0, -.45f), Open{ 0, 4.6f, 9.6f, 1.75f, 1.0f }, 3, i * 2 + (q > 0 ? 1 : 0), kRib, true);
            for (int k = 0; k < 5; ++k) surround(s.tinyAt(g.o, S), g, Open{ -2.4f + 1.2f * (float)k, kFloor + .5f, 3.0f, .42f, 1.0f }, 0, .10f, 0, .08f, kRib, 2);
            const Vec3 hi[4] = { s.at(left, -kInNave), s.at(right, -kInNave), s.at(right, kInNave), s.at(left, kInNave) };
            if (q > 0) s.vault(S, hi, kSpring, kRise, kPoint, kWeb, kRib, .15f, 5);
            const Vec3 lo[4] = { s.at(left, q * kNaveW), s.at(right, q * kNaveW), s.at(right, q * kInAisle), s.at(left, q * kInAisle) };
            s.vault(S, lo, kLow, kLowRise, kLowPoint, kWeb * .95f, kRib, .11f, 4);
        }
        for (int i = 0; i <= bays; ++i) {
            const float a = a0 + bay * (float)i;
            const bool pier = !(i == 0 && a0 < 30.0f) && a != kTransA0 && a != kTransA1 && a < kApseA - .1f;
            if (!pier) { if (a < 30) shaft(s.at(a + .25f, q * kInNave, kFloor), .2f, 19.4f); continue; }
            shaft(s.at(a, q * (kInNave - .06f), kFloor), .24f, 20.2f);
            for (float d : { -.42f, .42f }) rod(s.fineAt(s.at(a, 0), S), s.at(a + d, q * (kInNave - .02f), kFloor), s.at(a + d, q * (kInNave - .02f), 20.0f), .11f, .11f, kAshlar, 5);
            shaft(s.at(a, q * (kNaveW + .05f), kFloor), .2f, kLow - kFloor, 6, true);
            shaft(s.at(a, q * (kInAisle - .05f), kFloor), .2f, kLow - kFloor, 6, true);
            slab(s.fineAt(s.at(a, 0), S), in.face(a), -.92f, .92f, kFloor, kFloor + .55f, 0, .32f, kAshlarDim);
            s.solid(a - .9f, a + .9f, std::min(q * (kInNave - .3f), q * (kNaveW + .1f)), std::max(q * (kInNave - .3f), q * (kNaveW + .1f)), kFloor, 13.3f);
        }
    }

    void floors() {
        s.tiles(NySkin::Terrazzo, kFrontA + 3.0f, kInTransA0, -kInNave, kInNave, kFloor + .014f, 1.45f, kCreamTile, kDarkTile);
        s.tiles(NySkin::Terrazzo, kInTransA0, kInTransA1, -kInTrans, kInTrans, kFloor + .014f, 1.45f, kCreamTile, kRedTile);
        s.tiles(NySkin::Terrazzo, kInTransA1, 110.5f, -kInNave, kInNave, kFloor + .014f, 1.2f, kCreamTile, kDarkTile);
        for (float q : { -1.0f, 1.0f }) {
            s.tiles(NySkin::Terrazzo, kInTowerA1, kTransA0, std::min(q * kNaveW, q * kInAisle), std::max(q * kNaveW, q * kInAisle), kFloor + .014f, 1.9f, kCreamTile, kRedTile * .8f);
            s.floor(S, kInTowerA1, kTransA0, std::min(q * kInNave, q * kNaveW), std::max(q * kInNave, q * kNaveW), kFloor + .012f, kAshlarDim * .8f);
            s.floor(S, kTransA0, kInTransA0, std::min(q * kInNave, q * kInAisle), std::max(q * kInNave, q * kInAisle), kFloor + .012f, kAshlarDim * .8f);
            s.tiles(NySkin::Terrazzo, kInTransA1, kApseA, std::min(q * kInNave, q * kInAisle), std::max(q * kInNave, q * kInAisle), kFloor + .014f, 1.9f, kCreamTile, kRedTile * .8f);
        }
        // A compass in the crossing, let into the slabs.
        const Vec3 c = s.at(101, 0, kFloor + .03f);
        Mesh& m = s.midAt(c, S);
        annulus(m, c, 0, 3.6f, kDarkTile, kDarkTile, 32);
        annulus(m, c + kUpY * .012f, 3.0f, 3.3f, kGilt, kCreamTile, 32);
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16.0f, r = i % 4 == 0 ? 2.9f : i % 2 == 0 ? 2.1f : 1.3f, y = .012f * (float)(i % 4 == 0 ? 3 : i % 2 == 0 ? 2 : 1);
            for (float q : { -1.0f, 1.0f }) tri(m, kUpY, c + kUpY * y, c + turned(a) * r + kUpY * y, c + turned(a + q * PI / 16.0f) * (.32f * r) + kUpY * y, q > 0 ? kCreamTile : kRedTile);
        }
        for (float a = 26.5f; a < 92; a += 7.0f) {              // a brass grating in the middle walk, bay after bay
            const Vec3 g = s.at(a, 0, kFloor + .02f);
            Mesh& b = s.tinyAt(g, NySkin::Metal);
            for (int k = 0; k < 7; ++k) facing(b, kUpY, g + Vec3(-.6f, 0, -.33f + .1f * (float)k), g + Vec3(.6f, 0, -.33f + .1f * (float)k), g + Vec3(.6f, 0, -.27f + .1f * (float)k), g + Vec3(-.6f, 0, -.27f + .1f * (float)k), kBrass * .7f);
        }
    }

    void westEnd() {
        const Wall f = s.alongW(kInFront, kEast);
        const Open door{ 0, kFloor, 5.75f, 2.3f, -1 };
        s.wall(S, f, -kInNave, kInNave, kFloor, 13.8f, { door }, .05f, kAshlar);
        s.doorCase(S, f, door, .32f, .12f, kRib);
        leaves(f, 0, 2.3f, 5.75f);
        // The rose from behind: the wall round it, its deep reveal, the glass.
        const float y = 23.2f, r = 4.5f, deep = 1.30f;
        const std::vector<P2> arc = outline(Open{ 0, y, y, r, 0 }, 0, 10);
        Mesh& m = s.fineAt(f.at(0, y), S);
        for (float v : { -1.0f, 1.0f }) {
            const float edge = v > 0 ? kWallHead : 13.8f;
            for (float q : { -1.0f, 1.0f }) panel(m, f, q < 0 ? -kInNave : r, q < 0 ? -r : kInNave, std::min(y, edge), std::max(y, edge), 0, kAshlar);
            for (size_t i = 1; i + 2 < arc.size(); ++i) {
                const P2 a{ arc[i].x, y + v * (arc[i].y - y) }, b{ arc[i + 1].x, y + v * (arc[i + 1].y - y) };
                facing(m, f.n, f.at(a.x, a.y), f.at(b.x, b.y), f.at(b.x, edge), f.at(a.x, edge), kAshlar);
                facing(m, f.at(0, y) - f.at(.5f * (a.x + b.x), .5f * (a.y + b.y)), f.at(a.x, a.y), f.at(b.x, b.y), f.at(b.x, b.y, -deep), f.at(a.x, a.y, -deep), kAshlarDim);
            }
        }
        ring(s.midAt(f.at(0, y), S), f, 0, y, r + .1f, r + .5f, 0, .2f, kRib, 28);
        rose(f.by(0, y, -deep), r);
        // The first bay stands between the towers: walls of its own, two vaults.
        for (float q : { -1.0f, 1.0f }) {
            const Wall side = s.alongA(q * kInNave, q > 0 ? kSouth : kNorth);
            s.wall(S, side, kInFront, kTowerA1, kFloor, 13.8f, {}, 0, kAshlar);
            s.wall(S, side, kInFront, kTowerA1, kLoft, kWallHead, { Open{ 21.45f, kLoft, 15.6f, .6f, .6f } }, 1.0f, kAshlar);
            for (float y2 : { 18.3f, 20.3f }) s.strip(S, side, kInFront, kTowerA1, y2, y2 + .28f, .16f, kRib);
            surround(s.tinyAt(side.on(21.45f, 15), S), side.face(21.45f), Open{ 0, kLoft, 15.6f, .6f, .6f }, .04f, .24f, 0, .1f, kRib, 4);
        }
        const Vec3 q4[4] = { s.at(kInFront, -kInNave), s.at(kTowerA1, -kInNave), s.at(kTowerA1, kInNave), s.at(kInFront, kInNave) };
        s.vault(S, q4, kSpring, kRise, kPoint, kWeb, kRib, .15f, 5);
        s.vault(S, q4, 6.1f, 6.9f, 0, kWeb * .95f, kRib, .13f, 6);
        // The loft's edge towards the nave: a wall over a wide low arch.
        const Wall edge = s.alongW(kTowerA1 + .02f, kEast);
        s.wall(S, edge, -kInNave, kInNave, 5.0f, kLoft + .05f, { Open{ 0, 5.0f, 6.1f, kInNave - .3f, 0 } }, .5f, kAshlar, 8);
        s.solid(kInFront, kTowerA1, -kInNave, kInNave, 13.3f, kLoft);
    }

    // Two leaves of bronze, swung right back against the wall.
    void leaves(const Face& f, float u, float w, float top) {
        for (float q : { -1.0f, 1.0f }) {
            const float a = u + q * (w + .06f), b = u + q * (2 * w - .02f), x0 = std::min(a, b), x1 = std::max(a, b);
            Mesh& m = s.midAt(f.at(u, 2), NySkin::Metal);
            slab(m, f, x0, x1, kFloor + .03f, top - .05f, .12f, .22f, kBronze * 1.6f);
            const int rows = 4;
            const float h = (top - kFloor - .3f) / (float)rows;
            for (int i = 0; i < rows; ++i) {
                const float y = kFloor + .18f + h * (float)i, c = .5f * (x0 + x1);
                slab(m, f, x0 + .14f, x1 - .14f, y, y + h - .16f, .22f, .245f, kBronze * 1.1f);
                ring(m, f, c, y + .5f * h - .08f, .22f * w, .27f * w, .245f, .29f, kGilt * .8f, 10);
                patch(m, f, .262f, { { c - .13f * w, y + .2f * h }, { c + .13f * w, y + .2f * h }, { c, y + .72f * h } }, kGilt * .7f);
            }
        }
    }

    void rose(const Face& f, float r) {
        const Vec3 pot[5] = { { .05f, .13f, .66f }, { .66f, .05f, .04f }, { .82f, .56f, .12f }, { .08f, .34f, .56f }, { .36f, .08f, .42f } };
        disc(s.fineAt(f.o, NySkin::Metal), f, 0, 0, r, -.02f, Vec3(.02f, .035f, .10f), 32);
        Mesh& g = s.fine.at(f.o).glow;
        Mesh& m = s.fineAt(f.o, S);
        const int petals = 16;
        for (int i = 0; i < petals; ++i) {
            const float a = TWO_PI * (float)i / (float)petals, b = a + PI / (float)petals;
            auto on = [&](float t, float q, float d) { return f.at(std::sin(t) * q * r, std::cos(t) * q * r, d); };
            for (int k = 0; k < 3; ++k) {                    // three panes to a petal, then a round, then two corners
                const float q0 = .24f + .1f * (float)k, q1 = q0 + .088f, w = .155f;
                facing(g, f.n, on(b - w, q0, 0), on(b + w, q0, 0), on(b + w, q1, 0), on(b - w, q1, 0), pot[(i + k) % 3 == 0 ? 2 : (i + k) & 1 ? 0 : 1]);
            }
            ellipse(g, f, std::sin(b) * .76f * r, std::cos(b) * .76f * r, .125f * r, .125f * r, .0f, pot[i % 2 ? 0 : 4], 10);
            ellipse(g, f, std::sin(b) * .76f * r, std::cos(b) * .76f * r, .06f * r, .06f * r, .012f, pot[2], 8);
            for (float q : { -1.0f, 1.0f }) tri(g, f.n, on(b + q * .17f, .94f, 0), on(b + q * .02f, .94f, 0), on(b + q * .17f, .80f, 0), pot[1]);
            bar(m, f, std::sin(a) * .2f * r, std::cos(a) * .2f * r, std::sin(a) * .97f * r, std::cos(a) * .97f * r, .06f, 0, .22f, kRib);
            ring(m, f, std::sin(b) * .76f * r, std::cos(b) * .76f * r, .13f * r, .155f * r, 0, .2f, kRib, 10, false);
        }
        for (int k = 0; k < 6; ++k) { const float a = TWO_PI * (float)k / 6.0f; ellipse(g, f, std::sin(a) * .1f * r, std::cos(a) * .1f * r, .048f * r, .048f * r, 0, pot[k % 2 ? 2 : 1], 8); }
        ring(m, f, 0, 0, .17f * r, .22f * r, 0, .24f, kRib, 20, false);
        ring(m, f, 0, 0, .55f * r, .585f * r, 0, .2f, kRib, 32, false);
        ring(m, f, 0, 0, .95f * r, 1.0f * r, 0, .25f, kRib, 32, false);
    }

    void transept(float q) {
        const float mid = .5f * (kTransA0 + kTransA1);
        const Wall end = s.alongA(q * kInTrans, q > 0 ? kSouth : kNorth);
        const Open door{ mid, kFloor, 4.95f, 1.7f, -1 }, big{ mid, 14.4f, 21.6f, 4.0f, .9f };
        s.wall(S, end, kInTransA0, kInTransA1, kFloor, 11.5f, { door }, .05f, kAshlar);
        s.wall(S, end, kInTransA0, kInTransA1, 11.5f, kWallHead, { big }, .7f, kAshlar, 7);
        const Face e = end.face(mid);
        s.stained(e.by(0, 0, -.7f), Open{ 0, 14.4f, 21.6f, 4.0f, .9f }, 6, q > 0 ? 0 : 1, kRib, true);
        s.doorCase(S, e, Open{ 0, kFloor, 4.95f, 1.7f, -1 }, .28f, .12f, kRib);
        leaves(e, 0, 1.7f, 4.95f);
        for (float y : { 7.4f, 11.4f }) s.strip(S, end, kInTransA0, kInTransA1, y, y + .28f, .16f, kRib);
        for (int i = 0; i < 9; ++i) {                        // saints in a row under the great window
            const float u = -5.6f + 1.4f * (float)i;
            surround(s.midAt(e.o, S), e, Open{ u, 8.2f, 10.0f, .5f, 1.0f }, 0, .1f, 0, .2f, kRib, 3);
            if (i % 3 == 1) figure(s.midAt(e.o, S), e.at(u, 7.75f, .22f), e.n, 1.9f, kAshlarDim, i % 4 ? Pose::Reading : Pose::Still, 0);
        }
        for (int k = 0; k < 2; ++k) {                        // its two long sides, open to the aisles
            const float a = k ? kInTransA1 : kInTransA0;
            const Wall g = s.alongW(a, k ? kWest : kEast);
            const Open arch{ q * 11.4f, kFloor, kArch, kArchHalf, kArchPoint }, win{ q * 20.15f, 15.5f, 23.0f, 1.8f, 1.0f };
            s.wall(S, g, q * kInNave, q * kInTrans, kFloor, 13.8f, { arch }, .9f, kAshlar, 6);
            s.wall(S, g, q * kInNave, q * kInTrans, 13.8f, kWallHead, { win }, .14f, kAshlar, 5);
            s.stained(g.face(q * 20.15f, 0, -.14f), Open{ 0, 15.5f, 23.0f, 1.8f, 1.0f }, 3, 3 + k, kRib, false);
            surround(s.midAt(g.o, S), g.face(q * 11.4f), Open{ 0, kFloor, kArch, kArchHalf, kArchPoint }, .08f, .36f, 0, .14f, kRib, 4, false);
            for (float y : { 13.45f, 20.3f }) s.strip(S, g, q * kInNave, q * kInTrans, y, y + .28f, .16f, kRib);
            const Wall back = s.alongW(k ? kTransA1 : kTransA0, k ? kEast : kWest);
            s.wall(S, back, q * kNaveW, q * kInAisle, kFloor, 13.6f, { arch }, 0, kAshlar, 6);
            s.wall(S, back, q * 8.0f, q * 11.7f, kLoft, 19.6f, {}, 0, kAshlarDim);
            const Vec3 c = s.at(a + (k ? -.05f : .05f), q * (kInNave - .05f), kFloor);
            shaft(c, .42f, 20.2f, 12);
            shaft(s.at(a + (k ? -.15f : .15f), q * (kInTrans - .15f), kFloor), .26f, 20.2f);
            const float p0 = k ? kInTransA1 - .2f : kTransA0 - .9f, p1 = k ? kTransA1 + .9f : kInTransA0 + .2f;
            s.solid(p0, p1, std::min(q * (kInNave - .35f), q * 8.8f), std::max(q * (kInNave - .35f), q * 8.8f), kFloor, 13.3f);
        }
        const Vec3 v[4] = { s.at(kTransA0, q * kInNave), s.at(kTransA1, q * kInNave), s.at(kTransA1, q * kInTrans), s.at(kTransA0, q * kInTrans) };
        s.vault(S, v, kSpring, kRise, kPoint, kWeb, kRib, .17f, 8);
    }

    void crossing() {
        const Vec3 v[4] = { s.at(kTransA0, -kInNave), s.at(kTransA1, -kInNave), s.at(kTransA1, kInNave), s.at(kTransA0, kInNave) };
        s.vault(S, v, kSpring, kRise, kPoint, kWeb, kGilt * .9f, .2f, 8);
    }

    void apse() {
        for (int i = 0; i < 5; ++i) {
            const float t0 = -90.0f + 36.0f * (float)i, t1 = t0 + 36.0f, tm = .5f * (t0 + t1);
            // Outer wall of the ambulatory, met from within.
            Face out = Face::between(round(t1, kInApse), round(t0, kInApse));
            const float w = 2 * kInApse * std::sin(PI / 10.0f);
            out.o = (round(t0, kInApse) + round(t1, kInApse)) * .5f;
            const Open low{ 0, 4.6f, 9.6f, 1.75f, 1.0f };
            pierced(s.fineAt(out.o, S), out, -.5f * w, .5f * w, kFloor, 13.6f, low, .45f, kAshlarDim, 4);
            s.stained(out.by(0, 0, -.45f), low, 3, i, kRib, true);
            surround(s.midAt(out.o, S), out, low, .1f, .3f, 0, .12f, kRib, 3, false);
            slab(s.midAt(out.o, S), out, -.5f * w, .5f * w, 4.15f, 4.4f, 0, .14f, kRib);
            // The inner arches: one face to the altar, one to the walk behind it.
            Face in = Face::between(round(t1, 7.3f), round(t0, 7.3f)), back = Face::between(round(t0, kNaveW), round(t1, kNaveW));
            const float v = 14.6f * std::sin(PI / 10.0f), vb = 2 * kNaveW * std::sin(PI / 10.0f), thick = 1.2f * std::cos(PI / 10.0f);
            in.o = (round(t0, 7.3f) + round(t1, 7.3f)) * .5f;
            back.o = (round(t0, kNaveW) + round(t1, kNaveW)) * .5f;
            const Open arch{ 0, kFloor, kArch, 1.62f, 1.1f }, hi{ 0, 20.9f, 26.0f, 1.418f, 1.0f };
            Mesh& m = s.fineAt(in.o, S);
            pierced(m, in, -.5f * v, .5f * v, kFloor, 13.8f, arch, thick, kAshlar, 5);
            pierced(m, back, -.5f * vb, .5f * vb, kFloor, 13.6f, arch, 0, kAshlar, 5);
            panel(m, in, -.5f * v, .5f * v, 13.8f, 18.4f, 0, kAshlar);
            for (float u : { -1.35f, 0.0f, 1.35f }) {        // blind here: no floor behind
                const Open o{ u, 14.9f, 16.4f, .5f, 1.0f };
                infill(s.fineAt(in.o, S), in, o, .02f, kAshlarDim * .35f, 3);
                surround(s.midAt(in.o, S), in, o, 0, .12f, .02f, .02f, kRib, 2);
            }
            pierced(m, in, -.5f * v, .5f * v, 18.4f, kWallHead, hi, .25f, kAshlar, 4);
            s.stained(in.by(0, 0, -.25f), hi, 2, i + 1, kRib, false);
            for (float y : { 13.45f, 18.3f, 20.3f }) slab(s.midAt(in.o, S), in, -.5f * v, .5f * v, y, y + .28f, 0, .16f, kRib);
            surround(s.midAt(in.o, S), in, arch, .06f, .26f, 0, .12f, kRib, 5, false);
            s.web(S, s.at(kApseA, 0), round(t0, kInNave), round(t1, kInNave), kSpring, kRise, kPoint, kWeb, kRib, .15f, 5);
            const Vec3 q4[4] = { round(t0, kNaveW), round(t1, kNaveW), round(t1, kInApse), round(t0, kInApse) };
            s.vault(S, q4, kLow, kLowRise, kLowPoint, kWeb * .95f, kRib, .11f, 4);
            for (int k = 0; k < 3; ++k) for (int j = 0; j < 4; ++j) {      // the floor in rings
                const float r0 = lerpf(7.3f, kInApse, (float)k / 3.0f), r1 = lerpf(7.3f, kInApse, (float)(k + 1) / 3.0f), b0 = t0 + 9.0f * (float)j, b1 = b0 + 9.0f;
                auto flat = [&](float t) { return 1.0f / std::cos((t - tm) * PI / 180.0f) * std::cos(PI / 10.0f); };       // the sides are straight
                facing(s.fineAt(out.o, S), kUpY, round(b0, r0 * flat(b0), kFloor + .014f), round(b1, r0 * flat(b1), kFloor + .014f), round(b1, r1 * flat(b1), kFloor + .014f), round(b0, r1 * flat(b0), kFloor + .014f), (j + k) & 1 ? kCreamTile : kRedTile * .8f);
            }
            if (i) {
                shaft(round(t0, 7.2f, kFloor), .24f, 20.2f);
                shaft(round(t0, kNaveW + .05f, kFloor), .2f, kLow - kFloor, 6);
                const Vec3 p = round(t0, 7.9f);
                s.out.solid(p + kUpY * 7.0f, Vec3(.75f, 6.0f, .75f));
            }
            shaft(round(t0, kInApse - .1f, kFloor), .2f, kLow - kFloor, 6);
        }
        for (float q : { -1.0f, 1.0f }) s.solid(kApseA - .9f, kApseA + .5f, std::min(q * 7.0f, q * 8.6f), std::max(q * 7.0f, q * 8.6f), kFloor, 13.3f);
    }
};
} // namespace

void churchFabric(Inner& s) {
    Fabric f{ s };
    f.floors();
    f.westEnd();
    for (float q : { -1.0f, 1.0f }) {
        f.run(kTowerA1, kTransA0, 10, q);
        f.run(kTransA1, kApseA, 3, q);
        f.transept(q);
    }
    f.crossing();
    f.apse();
}

void cathedralRooms(const NewYork& city, NyDetail& out) {
    Inner s(city, NySite::Cathedral, out);
    churchFabric(s);
    churchTowers(s);
    churchFurniture(s);
    s.room("St Aldric's, nave", kInFront, kInTransA0, -kInNave, kInNave, kFloor, 13.3f, .30f, .75f);
    s.room("St Aldric's, high vaults", kInFront, 137, -kNaveW, kNaveW, 13.3f, 30, .30f, .75f);
    s.room("St Aldric's, north aisle", kInTowerA1, kInTransA0, kInNave, kInAisle, kFloor, 13.3f, .24f, .78f);
    s.room("St Aldric's, south aisle", kInTowerA1, kInTransA0, -kInAisle, -kInNave, kFloor, 13.3f, .24f, .78f);
    s.room("St Aldric's, transept", kInTransA0, kInTransA1, -kInTrans, kInTrans, kFloor, 13.3f, .32f, .75f);
    s.room("St Aldric's, choir", kInTransA1, 143.5f, -kInAisle, kInAisle, kFloor, 13.3f, .26f, .78f);
    s.room("St Aldric's, south triforium", kInTowerA1, kTransA0, -11.7f, -kInNave, kLoft, 19.4f, .20f, .78f);
    s.room("St Aldric's, north triforium", kInTowerA1, kTransA0, kInNave, 11.7f, kLoft, 19.4f, .20f, .78f);
    s.room("St Aldric's, stair tower", kInTowerA0, kInTowerA1, -kInTowerW1, -kInTowerW0, kFloor, 18, .18f, .85f);
    s.room("St Aldric's, baptistery", kInTowerA0, kInTowerA1, kInTowerW0, kInTowerW1, kFloor, 13.2f, .20f, .85f);
    s.room("St Aldric's, ringers' floor", kInTowerA0, kInTowerA1, kInTowerW0, kInTowerW1, kLoft, 18, .20f, .85f);
    s.done();
}

} // namespace nyb
} // namespace pm
