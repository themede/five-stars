// Tannery Market from inside: iron columns in two rows, a roof one can see the bones
// of, light from the clerestory and the lantern on the ridge. Stalls down the nave and
// both aisles, the docks up six steps on the north, a gallery of tables over that
// aisle and a cellar of barrels and cheese under the other.
#include "NyHallsB.h"
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace hall;

namespace {
const Vec3 kPaint(.07f, .20f, .15f), kPaintLight(.13f, .30f, .23f), kBrick(.40f, .17f, .12f), kCreamTile(.64f, .61f, .50f), kCream(.66f, .62f, .52f), kDeal(.42f, .29f, .17f), kGold(.62f, .48f, .18f);
constexpr float kIn0 = kFrontA + .85f, kIn1 = kBackA - .85f, kInA = kAisle - .5f;

struct Shed {
    Inner& s;
    NySkin M = NySkin::Metal;

    void floors() {
        // Flags, with a hole for the cellar stair; a gutter down each side of the nave.
        const Vec3 a(.36f, .34f, .31f), b(.31f, .295f, .27f);
        const float y = .035f, h0 = 101.0f, h1 = 107.0f, g0 = -12.1f, g1 = -10.2f;
        s.tiles(NySkin::Pavement, kFrontA, h0, -kAisle, kInA, y, 2.0f, a, b);
        s.tiles(NySkin::Pavement, h1, kBackA, -kAisle, kInA, y, 2.0f, a, b);
        s.tiles(NySkin::Pavement, h0, h1, -kAisle, g0, y, 2.0f, a, b);
        s.tiles(NySkin::Pavement, h0, h1, g1, kInA, y, 2.0f, a, b);
        for (float q : { -1.0f, 1.0f }) for (float x = kIn0; x < kIn1 - 1; x += 12.6f) s.floor(NySkin::Stone, x, std::min(x + 12.6f, kIn1), q * 8.2f - .12f, q * 8.2f + .12f, .046f, b * .6f);
    }

    void walls() {
        const Wall south = s.alongA(-kInA, kNorth), north = s.alongA(kInA, kSouth);
        const float top = kAisleY + .1f;
        std::vector<Open> hs, hn, ds, dn;
        for (int i = 0; i < kBays; ++i) {
            const float a = bayA(i);
            hs.push_back({ a, southGate(i) ? 0.0f : 1.3f, 4.3f, 2.0f, 0 });
            if (southGate(i)) ds.push_back(hs.back());
            if (!dockDoor(i)) hn.push_back({ a, 1.3f, 4.3f, 2.0f, 0 });
            if (dockOpen(i)) { hn.push_back({ a, kDock, 4.2f, 1.7f, -1 }); dn.push_back({ a, 0, 4.2f, 1.7f, -1 }); }
        }
        s.wall(NySkin::Brick, south, kIn0, kIn1, 0, top, hs, 0, kBrick, 5);
        s.wall(NySkin::Brick, north, kIn0, kIn1, 0, top, hn, 0, kBrick, 5);
        // White tiles as high as the hose reaches, a green line on top.
        for (int k = 0; k < 2; ++k) {
            const Wall& w = k ? north : south;
            const std::vector<Open>& d = k ? dn : ds;
            s.strip(NySkin::Stone, w, kIn0, kIn1, 0, 1.15f, .03f, kCreamTile, d); s.strip(NySkin::Stone, w, kIn0, kIn1, 1.15f, 1.3f, .06f, kPaintLight, d);
        }
        for (int i = 0; i < kBays; ++i) if (dockDoor(i) && !dockOpen(i)) {
            const Face f = north.face(bayA(i));
            for (float y = kDock; y < 4.1f; y += .31f) slab(s.midAt(f.at(0, 2), M), f, -1.7f, 1.7f, y, y + .25f, .01f, .07f, kPaint * 1.5f);
            slab(s.midAt(f.at(0, 2), M), f, -1.95f, -1.7f, kDock - .2f, 4.5f, 0, .16f, kIron * 1.5f); slab(s.midAt(f.at(0, 2), M), f, 1.7f, 1.95f, kDock - .2f, 4.5f, 0, .16f, kIron * 1.5f);
        } else if (dockOpen(i)) {
            const float a = bayA(i), t = .28f;
            s.flight(s.at(a, kInA - 6 * t, 0), kNorth, 1.62f, 6, kDock / 6.0f, t, Vec3(.40f, .38f, .35f), NySkin::Stone);
            s.floor(NySkin::Stone, a - 1.7f, a + 1.7f, kInA, kAisle, kDock + .012f, Vec3(.40f, .38f, .35f));
            for (float q : { -1.0f, 1.0f }) s.rail(s.at(a + q * 1.6f, kInA - 6 * t, .18f), s.at(a + q * 1.6f, kInA, kDock), .95f, Inner::Rail::Iron, false);
        }
        for (int e = 0; e < 2; ++e) {
            const Wall w = s.alongW(e ? kIn1 : kIn0, e ? kWest : kEast);
            s.wall(NySkin::Brick, w, -kNave, kNave, 0, kNaveY - .1f, { { 0, 0, 6.2f, 4.4f, 0 } }, 0, kBrick, 10);
            surround(s.midAt(w.on(0, 6), NySkin::Brick), w.face(0), Open{ 0, 0, 6.2f, 4.4f, 0 }, .02f, .5f, 0, .1f, kCream * .9f, 10, false);
            const Face f = w.face(0);
            tri(s.fineAt(f.at(0, 15), NySkin::Brick), f.n, f.at(-kNave, kNaveY - .1f), f.at(kNave, kNaveY - .1f), f.at(0, kRidgeY - .2f), kBrick);
            for (float q : { -1.0f, 1.0f }) {
                s.wall(NySkin::Brick, w, q > 0 ? kNave : -kInA, q > 0 ? kInA : -kNave, 0, top, { { q * 15.0f, 1.3f, 4.6f, 2.6f, 0 } }, .35f, kBrick, 6);
                const Face g = w.face(0);
                tri(s.fineAt(g.at(0, 9), NySkin::Brick), g.n, g.at(q * kNave, top), g.at(q * kInA, top), g.at(q * kNave, kLeanY - .1f), kBrick);
            }
            // Over the doors, so that one finds the way home.
            s.sign(f.by(0, 11.6f), 0, 0, .7f, e ? "YARD - ICE HOUSE" : "THIRD AVENUE", kPaint * .7f, kGold);
            s.wallClock(f, 0, 14.6f, 1.0f, 10.15f, kPaint);
        }
    }

    void iron() {
        const float beamY = 9.4f, over = 10.5f;
        for (float q : { -1.0f, 1.0f }) {
            const float w = q * (kNave - .1f);
            const Wall in = s.alongA(q * (kNave - .22f), q > 0 ? kSouth : kNorth);
            std::vector<Open> clere;
            for (int i = 0; i < kBays; ++i) for (float e : { -.25f, .25f }) clere.push_back({ bayA(i) + e * kBay, kLeanY + .7f, kLeanY + 1.5f, .8f, 0 });
            s.wall(NySkin::Brick, in, kIn0, kIn1, over, kNaveY, clere, .2f, kCream * .85f, 4);
            s.strip(NySkin::Brick, Wall(s.at(0, q * (kNave + .02f)), q > 0 ? kNorth : kSouth, q > 0 ? -1.0f : 1.0f), kIn0, kIn1, over, kLeanY, .02f, kCream * .8f);
            for (int i = 0; i < kBays; ++i) {                // lattice girder along the columns
                const float a0 = kFrontA + kBay * (float)i, a1 = a0 + kBay;
                Mesh& m = s.midAt(s.at(.5f * (a0 + a1), w, 10), M);
                Mesh& f = s.fineAt(s.at(.5f * (a0 + a1), w, 10), M);
                for (float y : { beamY, over }) block(f, s.at(.5f * (a0 + a1), w, y), Vec3(.5f * kBay, 0, 0), kUpY * .07f, Vec3(0, 0, .16f), kPaint);
                for (int k = 0; k < 4; ++k) { const float x = a0 + 1.5f * (float)k; beam(m, s.at(x, w, beamY), s.at(x + 1.5f, w, over), .035f, kPaintLight); beam(m, s.at(x + 1.5f, w, beamY), s.at(x, w, over), .035f, kPaintLight); }
                if (i == 0) continue;
                // Column: a stone foot, a fluted shaft, leaves, and arms that reach four ways.
                const Vec3 p = s.at(a0, w, 0);
                lathe(f, p, { { .30f, .5f }, { .22f, .62f }, { .17f, .8f }, { .145f, 7.2f }, { .2f, 7.3f }, { .17f, 7.4f }, { .32f, 7.95f }, { .32f, 8.1f }, { .13f, 8.12f }, { .13f, beamY } }, kPaint, 8);
                lathe(s.midAt(p, NySkin::Stone), p, { { .46f, 0 }, { .46f, .4f }, { .36f, .5f }, { .2f, .52f } }, kCreamTile * .7f, 8);
                lathe(s.midAt(p, M), p, { { .155f, 5.0f }, { .21f, 5.06f }, { .155f, 5.12f } }, kGold, 8);
                for (int k = 0; k < 4; ++k) {
                    const Vec3 d = k == 0 ? kEast : k == 1 ? kWest : k == 2 ? kNorth : kSouth;
                    Vec3 last = p + kUpY * 7.9f + d * .2f;
                    for (int j = 1; j <= 3; ++j) { const float t = .5f * PI * (float)j / 3.0f; const Vec3 e = p + kUpY * (7.9f + 1.45f * std::sin(t)) + d * (.2f + 1.7f * (1 - std::cos(t))); beam(m, last, e, .045f, kPaintLight); last = e; }
                }
                s.out.solid(p + kUpY * 2.0f, Vec3(.32f, 2.0f, .32f), Surface::Metal);
            }
            // Boards under the roofs, and glass in the lean-to where the skylights are.
            const float e0 = q * kInA, e1 = q * kNave;
            for (int i = 0; i < kBays; ++i) {
                const float a0 = std::max(kIn0, kFrontA + kBay * (float)i), a1 = std::min(kIn1, kFrontA + kBay * (float)(i + 1)), m = bayA(i);
                auto on = [&](float a, float t) { return s.at(a, lerpf(e0, e1, t), lerpf(kAisleY + .02f, kLeanY - .08f, t)); };
                Mesh& wd = s.fineAt(on(m, .5f), NySkin::Wood);
                facing(wd, -kUpY, on(a0, 0), on(a1, 0), on(a1, 1), on(a0, 1), kDeal * (i % 2 ? .85f : .9f));
                if (i % 2 == 0) facing(s.fine.at(on(m, .5f)).glow, -kUpY, on(m - 1.1f, .3f) - kUpY * .03f, on(m + 1.1f, .3f) - kUpY * .03f, on(m + 1.1f, .72f) - kUpY * .03f, on(m - 1.1f, .72f) - kUpY * .03f, Vec3(.55f, .68f, .72f));
                if (i) { beam(s.fineAt(on(a0, .5f), M), on(a0, 0) - kUpY * .1f, on(a0, 1) - kUpY * .1f, .09f, kPaint); beam(s.midAt(on(a0, .5f), M), on(a0, .02f) - kUpY * 1.3f, on(a0, .25f) - kUpY * .15f, .04f, kPaintLight); }
                const bool lantern = m > kFrontA + 6 && m < kBackA - 6;
                auto up = [&](float a, float x) { return s.at(a, q * x, lerpf(kRidgeY - .15f, kNaveY - .05f, x / kNave)); };
                facing(s.fineAt(up(m, 5), NySkin::Softwood), -kUpY, up(a0, kNave), up(a1, kNave), up(a1, lantern ? 2.5f : 0), up(a0, lantern ? 2.5f : 0), kDeal * (i % 2 ? .75f : .8f));
                for (float x : { 7.0f, 4.8f, 2.6f }) beam(s.fineAt(up(m, x), NySkin::Softwood), up(a0, x) - kUpY * .07f, up(a1, x) - kUpY * .07f, .06f, kDeal * .6f);
            }
        }
        // Trusses: a bowed tie, a king rod, struts to the purlins.
        for (int i = 1; i < kBays; ++i) {
            const float a = kFrontA + kBay * (float)i;
            Mesh& f = s.fineAt(s.at(a, 0, 15), M);
            Mesh& m = s.midAt(s.at(a, 0, 15), M);
            const Vec3 top = s.at(a, 0, kRidgeY - .55f), mid = s.at(a, 0, 14.5f);
            for (float q : { -1.0f, 1.0f }) {
                const Vec3 heel = s.at(a, q * (kNave - .25f), kNaveY - .25f), half = s.at(a, q * 4.8f, lerpf(kRidgeY - .15f, kNaveY - .05f, 4.8f / kNave) - .25f);
                beam(f, heel, s.at(a, q * 2.5f, lerpf(kRidgeY - .15f, kNaveY - .05f, 2.5f / kNave) - .25f), .09f, kPaint);
                rod(m, heel, mid, .035f, .035f, kPaintLight, 5); beam(m, mid, half, .045f, kPaintLight); beam(m, half, s.at(a, q * 4.8f, 14.15f), .03f, kPaintLight);
                beam(m, s.at(a, q * 2.5f, 16.9f), top, .06f, kPaint);
            }
            rod(m, mid, top, .03f, .03f, kPaintLight, 5);
            ring(m, Face(mid, kEast), 0, 0, .14f, .22f, -.03f, .03f, kGold, 10); ring(m, Face(mid, kWest), 0, 0, .14f, .22f, -.03f, .03f, kGold, 10);
        }
        for (int k = 0; k < 2; ++k) {                        // inside of the lantern: a sill and its uprights
            const float a0 = kFrontA + 6.0f, a1 = kBackA - 6.0f, w = k ? 2.55f : -2.55f;
            const Face f(s.at(0, w), k ? kSouth : kNorth);
            for (int i = 0; i < 6; ++i) { const float x0 = lerpf(a0, a1, (float)i / 6.0f), x1 = lerpf(a0, a1, (float)(i + 1) / 6.0f), u = f.u.x; panel(s.fineAt(s.at(.5f * (x0 + x1), w, 17), NySkin::SignBoard), f, std::min(u * x0, u * x1), std::max(u * x0, u * x1), 16.7f, 17.72f, 0, kCream); }
            const Face g(s.at(k ? a1 : a0, 0), k ? kWest : kEast);
            panel(s.fineAt(g.at(0, 18), NySkin::SignBoard), g, -2.6f, 2.6f, 17.0f, 19.6f, 0, kCream);
        }
        // Lamps under green shades, and strings of flags for no reason but Saturday.
        for (int i = 0; i < 8; ++i) {
            const float a = 22.0f + 12.86f * (float)i;
            shade(s.at(a, 0, 14.5f), 6.0f, .55f); s.lamp(s.at(a, 0, 7.9f), 210, 17);
            for (float q : { -1.0f, 1.0f }) { if (q > 0 && a > 27 && a < 95) continue; shade(s.at(a, q * 14.8f, 9.4f), 4.4f, .4f); s.lamp(s.at(a, q * 14.8f, 4.5f), 120, 13); }
        }
        const Vec3 flags[4] = { { .55f, .08f, .06f }, kCream, { .08f, .24f, .42f }, { .66f, .46f, .10f } };
        for (int i = 1; i < 16; i += 2) {
            const Vec3 p = s.at(kFrontA + 6.0f * (float)i, -kNave + .3f, 8.9f), q = s.at(kFrontA + 6.0f * (float)(i + 1), kNave - .3f, 8.9f);
            Vec3 last = p;
            for (int k = 1; k <= 14; ++k) {
                const float t = (float)k / 14.0f; const Vec3 e = lerp(p, q, t) - kUpY * (4.2f * t * (1 - t)), c = (last + e) * .5f, run = normalize(e - last);
                beam(s.tinyAt(c, NySkin::Plaster), last, e, .008f, kIron);
                for (const Vec3& n : { rightOfDir(run), -rightOfDir(run) }) tri(s.midAt(c, NySkin::Plaster), n, c - run * .28f, c + run * .28f, c - kUpY * .55f, flags[(k + i) % 4]);
                last = e;
            }
        }
    }
    void shade(const Vec3& hook, float drop, float r) {
        const Vec3 p = hook - kUpY * drop;
        Mesh& m = s.midAt(p, M);
        rod(m, p + kUpY * .3f, hook, .02f, .02f, kIron, 4);
        lathe(m, p, { { r, 0 }, { .8f * r, .12f }, { .3f * r, .26f }, { .06f, .4f } }, kPaintLight, 12); hollow(m, p, { { r, .0f }, { .78f * r, .10f }, { .3f * r, .22f }, { 0, .24f } }, kCream, 12);
        ball(s.mid.at(p).glow, p + kUpY * .02f, Vec3(.13f, .15f, .13f), kLampWarm, 5, 8);
    }
};
} // namespace

void marketRooms(const NewYork& city, NyDetail& out) {
    {
        Inner s(city, NySite::Market, out, 85, 18, 12);
        s.mid = NyPatches(12, 18);
        Shed h{ s };
        h.floors();
        h.walls();
        h.iron();
        s.room("Tannery Market, great nave", kIn0, kIn1, -kNave, kNave, 0, kNaveY, .42f, .5f);
        s.room("Tannery Market, south aisle", kIn0, kIn1, -kInA, -kNave, 0, kAisleY, .36f, .5f);
        s.room("Tannery Market, dock aisle", kIn0, kIn1, kNave, kInA, 0, kMezz - .3f, .26f, .55f);
        s.done();
    }
    {
        Inner s(city, NySite::Market, out, 40, 14, 12);
        s.mid = NyPatches(12, 14);
        s.tiny = NyPatches(9, 12);                          // so many small things that a patch holds one stall
        marketStalls(s);
        marketGallery(s);
        s.done();
    }
}

} // namespace nyb
} // namespace pm
