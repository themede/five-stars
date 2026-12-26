// What stands in St Aldric's: pews in blocks between the piers, a raised choir with
// its stalls, the high altar under a canopy, altars and tombs along the aisles, the
// pulpit, and a great many candles.
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace church;

namespace {
const Vec3 kAshlar(.60f, .565f, .49f), kRib(.64f, .61f, .55f), kSnow(.72f, .71f, .68f), kGreenStone(.07f, .15f, .11f), kRedStone(.26f, .08f, .06f);
const Vec3 kPewOak(.24f, .135f, .07f), kDarkOak(.13f, .07f, .035f), kCloth(.68f, .66f, .60f);
constexpr float kChoir = 1.5f, kSanctuary = 1.95f, kPace = 2.25f, kSanctA = 121.0f;

struct Ware {
    Inner& s;
    NySkin S = NySkin::Stone;

    void pews() {
        for (int i = 0; i < 9; ++i) {
            const float a0 = kTowerA1 + 7.0f * (float)i + 2.2f;
            for (float q : { -1.0f, 1.0f }) {
                for (int r = 0; r < 6; ++r) s.pew(s.at(a0 + .95f * (float)r, q * 3.95f, kFloor), kEast, 2.55f, kPewOak * (1.0f + .06f * (float)((r + i) % 3)));
                s.solid(a0 - .45f, a0 + 5.05f, std::min(q * 1.35f, q * 6.55f), std::max(q * 1.35f, q * 6.55f), kFloor, kFloor + .95f, Surface::Wood);
            }
            if (i % 2 == 0) s.seat(s.at(a0 - .95f, i % 4 ? 3.0f : -3.0f, kFloor), kEast, "A pew");
        }
        for (float q : { -1.0f, 1.0f }) {                    // shorter rows of chairs in the arms, looking at the crossing
            for (int r = 0; r < 3; ++r) for (int i = 0; i < 7; ++i) if (i != 4 && i != 3) s.chair(s.at(96.6f + 1.1f * (float)i, q * (11.0f + 1.1f * (float)r), kFloor), q > 0 ? kSouth : kNorth, kPewOak, kLeather);
            s.seat(s.at(101.0f, q * 14.6f, kFloor), q > 0 ? kSouth : kNorth, "A chair in the transept");
        }
    }

    // ---- choir and sanctuary
    void raised(float a0, float a1, float hw, float y0, float y1, int steps, const Vec3& c0, const Vec3& c1) {
        const float rise = (y1 - y0) / (float)steps, tread = .36f;
        const Face f(s.at(a0, 0), kWest);
        for (int i = 0; i < steps; ++i) {
            slab(s.midAt(f.o, S), f, -hw, hw, y0 + rise * (float)i, y0 + rise * (float)(i + 1), -(tread * (float)(i + 1)) - .05f, -tread * (float)i, kRib * (i & 1 ? .94f : 1.0f));
            s.solid(a0 + tread * (float)i, a1, -hw, hw, y0 - .3f, y0 + rise * (float)(i + 1));
        }
        const float top = a0 + tread * (float)steps;
        s.tiles(NySkin::Terrazzo, top, a1, -hw, hw, y1 + .012f, .9f, c0, c1);
    }
    void choir() {
        raised(109.4f, kSanctA + 1.0f, 6.85f, kFloor, kChoir, 3, kSnow, kGreenStone);
        raised(kSanctA, kApseA, 6.85f, kChoir, kSanctuary, 3, kSnow, kRedStone);
        // The round end of the sanctuary, its edge a step the ambulatory looks up at.
        std::vector<Vec3> edge{ s.at(kApseA, -6.85f) };
        for (int i = 1; i <= 10; ++i) { const float t = (-90.0f + 18.0f * (float)i) * PI / 180.0f; edge.push_back(s.at(kApseA + std::cos(t) * 6.85f, std::sin(t) * 6.85f)); }
        lid(s.fineAt(s.at(133, 0), S), edge, kSanctuary + .012f, kSnow * .92f);
        for (size_t i = 0; i + 1 < edge.size(); ++i) {
            const Face f = Face::between(edge[i], edge[i + 1]);
            const float run = lengthXZ(edge[i + 1] - edge[i]);
            panel(s.midAt(f.o, S), f, 0, run, kFloor, kSanctuary, 0, kAshlar);
            grille(f, 0, run, kSanctuary, 2.0f);
        }
        s.solid(kApseA, kApseA + 3.4f, -6.0f, 6.0f, kFloor, kSanctuary + 2.0f - 2.0f);
        s.solid(kApseA + 3.4f, kApseA + 6.0f, -3.6f, 3.6f, kFloor, kSanctuary);
        for (float q : { -1.0f, 1.0f }) {
            s.solid(kApseA + .4f, kApseA + 3.4f, std::min(q * 5.9f, q * 6.6f), std::max(q * 5.9f, q * 6.6f), kFloor, 3.9f, Surface::Metal);
            s.solid(kApseA + 3.0f, kApseA + 5.9f, std::min(q * 3.5f, q * 4.9f), std::max(q * 3.5f, q * 4.9f), kFloor, 3.9f, Surface::Metal);
        }
        s.solid(kApseA + 5.8f, kApseA + 6.8f, -4.0f, 4.0f, kFloor, 3.9f, Surface::Metal);
        for (float q : { -1.0f, 1.0f }) stalls(q);
        rail();
        altar();
    }
    // Bars with a leafed top, seen through from the walk behind.
    void grille(const Face& f, float u0, float u1, float y, float h) {
        Mesh& m = s.midAt(f.at(u0, y), NySkin::Metal);
        for (float v : { .12f, h - .3f, h }) slab(m, f, u0, u1, y + v - .02f, y + v + .02f, -.14f, -.10f, kIron * 1.6f);
        const int n = std::max(2, (int)((u1 - u0) / .27f));
        Mesh& t = s.tinyAt(f.at(u0, y), NySkin::Metal);
        for (int i = 0; i <= n; ++i) {
            const float u = lerpf(u0, u1, (float)i / (float)n);
            rod(t, f.at(u, y, -.12f), f.at(u, y + h, -.12f), .013f, .013f, kIron * 1.6f, 3);
            if (i % 2 == 0) lathe(t, f.at(u, y + h, -.12f), { { 0, 0 }, { .035f, .06f }, { 0, .18f } }, kGilt, 4);
        }
    }
    void stalls(float q) {
        const Vec3 in = q > 0 ? kSouth : kNorth;
        const Wall f = s.alongA(q * 6.6f, in);
        // The screen in the arches behind them.
        for (int i = 0; i < 3; ++i) {
            const float a = 112.5f + 7.0f * (float)i, base = i == 2 ? kSanctuary : kChoir;
            const Face g = f.face(a, base, -.2f);
            Mesh& w = s.midAt(g.o, NySkin::Wood);
            slab(w, g, -2.65f, 2.65f, -.4f, 1.2f, -.12f, .12f, kDarkOak);
            slab(w, g, -2.65f, 2.65f, 2.7f, 2.95f, -.16f, .16f, kDarkOak * 1.3f);
            for (int k = 0; k < 6; ++k) { const Open o{ -2.2f + .88f * (float)k, 1.2f, 2.1f, .36f, 1.0f }; surround(w, g, o, 0, .09f, -.05f, .06f, kDarkOak * 1.4f, 3); pinnacle(s.tinyAt(g.o, NySkin::Wood), g.at(o.u + .44f, 2.95f), .05f, .12f, .4f, kGilt); }
            s.solid(f, f.k * (a - 2.65f) < f.k * (a + 2.65f) ? f.k * (a - 2.65f) : f.k * (a + 2.65f), f.k * (a - 2.65f) < f.k * (a + 2.65f) ? f.k * (a + 2.65f) : f.k * (a - 2.65f), kFloor, base + 2.9f, -.35f, -.05f, Surface::Wood);
        }
        for (int row = 0; row < 2; ++row) {                  // the back row a step higher and under canopies
            const float d = row ? .45f : 1.75f, y = kChoir + (row ? .16f : 0.0f);
            const int n = row ? 11 : 10;
            for (int i = 0; i < n; ++i) {
                const Face g = f.face(111.9f + .78f * (float)i + (row ? 0.0f : .39f), y, d);
                Mesh& w = s.tinyAt(g.o, NySkin::Wood);
                bit(w, g, .38f, .55f, 0, .03f, .55f, .27f, kDarkOak);
                if (!row) continue;
                infill(w, g, Open{ 0, 1.35f, 1.95f, .27f, 1.0f }, -.22f, kPewOak * 1.2f, 2);
                gable(w, g, -.33f, .33f, 2.44f, 2.95f, .3f, kDarkOak * 1.2f);
                lathe(w, g.at(.39f, 2.44f, .28f), { { .045f, 0 }, { .035f, .2f }, { 0, .7f } }, kGilt * .8f, 4);
            }
            const Face base = f.face(115.8f, kChoir, d);
            Mesh& wood = s.midAt(base.o, NySkin::Wood);
            bit(wood, base, 0, .44f, 0, 4.3f, .03f, .22f, kPewOak);
            bit(wood, base, 0, row ? 1.35f : .8f, -.25f, 4.3f, row ? .95f : .4f, .02f, kDarkOak * 1.1f);
            if (row) { bit(wood, base, 0, .08f, .1f, 4.35f, .08f, .5f, kDarkOak); bit(wood, base, 0, 2.38f, .02f, 4.35f, .06f, .32f, kDarkOak * 1.3f); }
            else {                                           // the desks before them, with books left open
                bit(s.midAt(base.o, NySkin::Wood), base, 0, .45f, .62f, 4.2f, .45f, .03f, kDarkOak * 1.2f);
                bit(s.midAt(base.o, NySkin::Wood), base, 0, .93f, .52f, 4.2f, .02f, .2f, kPewOak * 1.2f);
                for (int i = 0; i < 6; ++i) s.papers(base.at(-3.6f + 1.35f * (float)i, .955f, .5f), q > 0 ? 0 : PI, 2);
                for (float u : { -2.8f, 0.0f, 2.8f }) { s.candle(base.at(u, .95f, .6f), .3f); ball(s.fine.at(base.o).glow, base.at(u, 1.3f, .6f), Vec3(.06f, .07f, .06f), kMilkGlass, 4, 6); }
            }
        }
        s.solid(111.4f, 120.2f, std::min(q * 6.65f, q * 4.15f), std::max(q * 6.65f, q * 4.15f), kFloor, kChoir + 1.0f, Surface::Wood);
    }
    void rail() {
        const Face f(s.at(kSanctA + 1.25f, 0, kSanctuary), kWest);
        for (float q : { -1.0f, 1.0f }) {
            const float u0 = q > 0 ? 1.2f : -4.6f, u1 = q > 0 ? 4.6f : -1.2f;
            Mesh& m = s.midAt(f.o, S);
            for (int i = 0; i <= 8; ++i) lathe(m, f.at(lerpf(u0, u1, (float)i / 8.0f), 0), { { .07f, 0 }, { .04f, .1f }, { .07f, .3f }, { .035f, .55f }, { .07f, .66f } }, kSnow, 7);
            bit(m, f, .5f * (u0 + u1), .70f, 0, .5f * (u1 - u0) + .1f, .05f, .16f, kSnow);
            s.solid(f, u0 - .1f, u1 + .1f, 0, .75f, -.16f, .16f);
        }
        s.carpet(110.6f, 120.9f, -1.1f, 1.1f, kChoir + .03f, Vec3(.30f, .04f, .04f), kGilt);
    }
    void altar() {
        raised(124.6f, 130.4f, 3.6f, kSanctuary, kPace, 2, kSnow, kGreenStone);
        const Vec3 c = s.at(127.9f, 0, kPace);
        const Face f(c, kWest);
        Mesh& m = s.midAt(c, S);
        bit(m, f, 0, .5f, 0, 1.75f, .48f, .52f, kSnow);
        bit(m, f, 0, 1.02f, 0, 1.95f, .06f, .66f, kSnow * 1.05f);
        for (int i = 0; i < 5; ++i) {                        // five niches of gold on its front
            const Open o{ -1.32f + .66f * (float)i, .15f, .6f, .22f, 1.0f };
            infill(s.midAt(c, NySkin::GoldLeaf), f, o, .53f, i == 2 ? kGilt * 1.3f : Vec3(.10f, .16f, .34f), 3);
            surround(m, f, o, 0, .06f, .52f, .58f, kGilt, 3);
            if (i != 2) figure(s.midAt(c, NySkin::GoldLeaf), f.at(o.u, .15f, .56f), kWest, .62f, kGilt, Pose::Blessing, 0);
        }
        bit(s.midAt(c, NySkin::Plaster), f, 0, 1.09f, 0, 1.8f, .012f, .5f, kCloth);
        bit(s.midAt(c, NySkin::GoldLeaf), f, 0, 1.33f, -.32f, .32f, .25f, .2f, kGilt);
        stoneCross(s.midAt(c, NySkin::GoldLeaf), f.at(0, 1.58f, -.32f), kNorth, 1.1f, kGilt * 1.3f);
        for (float q : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) {
            const Vec3 p = f.at(q * (.62f + .42f * (float)i), 1.1f, -.3f);
            lathe(s.tinyAt(c, NySkin::GoldLeaf), p, { { .1f, 0 }, { .03f, .06f }, { .05f, .25f }, { .025f, .3f }, { .06f, .48f } }, kGilt, 7);
            s.candle(p + kUpY * .48f, .42f, .025f);
        }
        s.solid(f, -1.95f, 1.95f, 0, 1.1f, -.6f, .6f);
        // The canopy: four columns of red stone, gables on four sides, a spire over all.
        for (float q : { -1.0f, 1.0f }) for (float d : { -1.0f, 1.0f }) {
            const Vec3 p = f.at(q * 2.75f, 0, d * 1.75f);
            lathe(s.fineAt(c, S), p, { { .32f, 0 }, { .32f, .18f }, { .22f, .3f }, { .2f, .4f }, { .17f, 4.4f } }, kRedStone * 1.6f, 10);
            lathe(s.midAt(c, NySkin::GoldLeaf), p, { { .18f, 4.4f }, { .22f, 4.46f }, { .2f, 4.55f }, { .34f, 4.9f }, { .36f, 5.0f } }, kGilt, 8);
            pinnacle(s.midAt(c, NySkin::GoldLeaf), p + kUpY * 5.0f, .17f, 1.2f, 1.3f, kGilt);
            s.out.solid(p + kUpY * 2.5f, Vec3(.26f, 2.5f, .26f));
        }
        const Face sides[4] = { f.by(0, 0, 1.75f), Face(f.at(0, 0, -1.75f), -f.n), Face(f.at(2.75f, 0), f.u), Face(f.at(-2.75f, 0), -f.u) };
        for (int i = 0; i < 4; ++i) {
            const float hw = i < 2 ? 2.75f : 1.75f;
            const Open o{ 0, 4.4f, 5.0f, hw - .3f, .35f };
            Mesh& g = s.fineAt(c, NySkin::Metal);
            const float peak = 5.6f + 1.1f * hw;
            surround(g, sides[i], Open{ 0, 5.0f, 5.0f, hw - .22f, .35f }, -.02f, .24f, -.12f, .14f, kGilt, 6);
            raking(g, sides[i], -hw, hw, 5.3f, peak, .16f, -.1f, .16f, kGilt * 1.15f);
            ring(g, sides[i], 0, 5.3f + .62f * (peak - 5.3f), .2f, .34f, -.05f, .1f, kGilt, 10);
            panel(s.midAt(c, S), sides[i], -.5f * hw, .5f * hw, 5.05f + o.rise() + .1f, 5.3f + .5f * (peak - 5.3f), -.05f, Vec3(.07f, .12f, .28f));
        }
        lathe(s.fineAt(c, NySkin::GoldLeaf), c + kUpY * 6.2f, { { 1.55f, 0 }, { 1.2f, .5f }, { .9f, 1.1f }, { .9f, 2.0f }, { 1.0f, 2.1f } }, kGilt * .8f, 8);
        spire(s.fineAt(c, NySkin::GoldLeaf), c + kUpY * 8.3f, .95f, 4.2f, 8, kGilt, 2);
        hollow(s.midAt(c, NySkin::Plaster), c + kUpY * 5.0f, { { 3.2f, 0 }, { 2.4f, .8f }, { 1.3f, 1.2f }, { 0, 1.3f } }, Vec3(.07f, .12f, .28f), 8);
        s.lamp(f.at(0, 4.3f, 1.0f), 160, 13);
        s.lamp(s.at(117.0f, 0, 8.0f), 190, 16);
        // Its throne, its credence, a lamp that never goes out.
        const Face t(s.at(124.2f, 5.6f, kSanctuary), kSouth);
        for (float u : { -.7f, .7f }) pinnacle(s.midAt(t.o, NySkin::Wood), t.at(u, 0, -.35f), .07f, 2.6f, .9f, kDarkOak * 1.5f);
        bit(s.midAt(t.o, NySkin::Wood), t, 0, 1.3f, -.38f, .65f, 1.3f, .04f, kDarkOak);
        gable(s.midAt(t.o, NySkin::Wood), t, -.75f, .75f, 2.6f, 3.6f, -.3f, kDarkOak * 1.3f);
        s.sofa(t.o, kSouth, .5f, Vec3(.30f, .04f, .04f));
        s.table(s.at(124.4f, -5.9f, kSanctuary), kNorth, .8f, .3f, .85f, kDarkOak * 1.4f);
        const Vec3 lampAt = s.at(122.8f, 0, 9.2f);
        rod(s.midAt(lampAt, NySkin::Ironwork), lampAt, lampAt + kUpY * 20.0f, .015f, .015f, kIron, 4);
        lathe(s.midAt(lampAt, NySkin::GoldLeaf), lampAt - kUpY * .5f, { { 0, -.15f }, { .16f, .05f }, { .2f, .25f }, { .12f, .4f }, { 0, .6f } }, kGilt, 8);
        ball(s.mid.at(lampAt).glow, lampAt + kUpY * .02f, Vec3(.12f, .16f, .12f), Vec3(.9f, .08f, .04f), 4, 8);
        s.look(s.at(123.6f, 0, kSanctuary), kEast, "The high altar");
        s.look(s.at(120.6f, 1.6f, kChoir), kSouth, "The choir stalls, sixty saints and one cat");
    }

    void pulpit() {
        const Vec3 c = s.at(91.0f, 5.4f, kFloor);
        Mesh& m = s.midAt(c, S);
        lathe(m, c, { { .75f, 0 }, { .75f, .15f }, { .3f, .3f }, { .24f, 1.2f }, { .45f, 1.6f }, { .95f, 1.95f }, { 1.0f, 2.05f } }, kRib, 8);
        for (int i = 0; i < 8; ++i) {                        // its sides carved, one of them missing for the stair
            const float t = TWO_PI * ((float)i + .5f) / 8.0f;
            const Vec3 d = turned(t);
            const Face f(c + d * .90f, d);
            if (i == 1) continue;
            panel(m, f, -.38f, .38f, 2.05f, 3.15f, 0, kAshlar);
            panel(m, Face(c + d * .82f, -d), -.36f, .36f, 2.05f, 3.15f, 0, kAshlar * .8f);
            surround(m, f, Open{ 0, 2.2f, 2.7f, .22f, 1.0f }, 0, .07f, 0, .07f, kRib, 3);
            infill(m, f, Open{ 0, 2.2f, 2.7f, .22f, 1.0f }, .012f, i & 1 ? kGreenStone : kRedStone, 3);
            bit(m, f, 0, 3.18f, -.04f, .42f, .05f, .10f, kRib * 1.1f);
        }
        annulus(m, c + kUpY * 2.07f, 0, .88f, kDarkOak, kDarkOak, 8);
        lathe(s.midAt(c, NySkin::Wood), c + kUpY * 5.1f, { { 0, 0 }, { 1.25f, .02f }, { 1.3f, .25f }, { 1.05f, .35f }, { .5f, .7f }, { .3f, 1.3f } }, kDarkOak * 1.4f, 8);
        spire(s.midAt(c, NySkin::Wood), c + kUpY * 6.4f, .3f, 1.8f, 8, kDarkOak * 1.4f, 3);
        const Face up(c + Vec3(0, 0, .25f), kWest);          // its stair, for the preacher only
        for (int i = 0; i < 9; ++i) bit(m, up, 0, .11f + .22f * (float)i, 3.0f - .25f * (float)i, .38f, .1f, .16f, kRib);
        s.rail(up.at(-.42f, 0, 3.1f), up.at(-.42f, 1.95f, 1.0f), .95f, Inner::Rail::Iron, false);
        s.rail(up.at(.42f, 0, 3.1f), up.at(.42f, 1.95f, 1.0f), .95f, Inner::Rail::Iron, false);
        s.solid(up, -.45f, .45f, 0, 1.9f, .8f, 3.15f);
        s.out.solid(c + kUpY * 1.6f, Vec3(.85f, 1.6f, .85f));
        const Vec3 l = s.at(92.0f, -4.6f, kFloor);           // the lectern across from it: a bird with a book on its back
        lathe(s.midAt(l, NySkin::Bronze), l, { { .34f, 0 }, { .3f, .08f }, { .08f, .16f }, { .11f, .5f }, { .06f, .6f }, { .1f, .95f }, { .16f, 1.0f }, { .05f, 1.06f } }, kBrass, 8);
        ball(s.midAt(l, NySkin::Bronze), l + kUpY * 1.2f, Vec3(.13f, .17f, .15f), kBrass * 1.2f, 5, 8);
        ball(s.midAt(l, NySkin::Bronze), l + Vec3(-.1f, 1.42f, 0), Vec3(.07f, .07f, .06f), kBrass * 1.2f, 4, 6);
        const Face b(l, kWest);
        for (float q : { -1.0f, 1.0f }) { const Vec3 p0 = l + Vec3(-.10f, 1.22f, 0), p1 = l + Vec3(-.14f, 1.32f, q * .36f), p2 = l + Vec3(.2f, 1.58f, q * .36f), p3 = l + Vec3(.2f, 1.5f, 0); facing(s.midAt(l, NySkin::Bronze), kUpY + kEast * -.2f, p0, p1, p2, p3, kBrass); facing(s.midAt(l, NySkin::Bronze), -kUpY, p0, p1, p2, p3, kBrass * .8f); }
        for (float q : { -1.0f, 1.0f }) facing(s.tinyAt(l, NySkin::Paper), kUpY, l + Vec3(-.08f, 1.33f, 0), l + Vec3(-.08f, 1.37f, q * .24f), l + Vec3(.18f, 1.60f, q * .24f), l + Vec3(.18f, 1.56f, 0), kPaper);
        s.out.solid(l + kUpY * .8f, Vec3(.32f, .8f, .32f), Surface::Metal);
        s.look(l + Vec3(1.1f, 0, 0), kWest, "The lectern: the day's reading");
    }

    // ---- against the walls. f stands at the wall's foot and looks into the church.
    void sideAltar(const Face& f, int who) {
        const Vec3 stones[4] = { kRedStone * 1.5f, kGreenStone * 1.5f, Vec3(.12f, .16f, .28f), Vec3(.42f, .32f, .16f) }, col = stones[who % 4];
        Mesh& m = s.midAt(f.o, S);
        slab(m, f, -1.5f, 1.5f, 0, .15f, 0, 1.75f, kRib);
        slab(m, f, -1.1f, 1.1f, .15f, 1.1f, 0, .8f, kSnow);
        slab(m, f, -1.2f, 1.2f, 1.1f, 1.2f, 0, .9f, kSnow * 1.05f);
        slab(m, f, -.95f, .95f, .3f, .95f, .8f, .82f, col);
        disc(s.midAt(f.o, NySkin::GoldLeaf), f, 0, .62f, .2f, .835f, kGilt, 10);
        slab(m, f, -1.2f, 1.2f, 1.2f, 1.45f, 0, .3f, col);
        for (float q : { -1.0f, 1.0f }) { rod(m, f.at(q * .85f, 1.45f, .22f), f.at(q * .85f, 2.75f, .22f), .07f, .06f, col, 8); bit(m, f, q * .85f, 2.8f, .2f, .12f, .06f, .14f, kGilt); }
        const Open o{ 0, 1.45f, 2.5f, .62f, who & 1 ? 1.0f : 0.0f };
        infill(m, f, o, .02f, Vec3(.06f, .09f, .20f), 5);
        surround(m, f, o, 0, .1f, 0, .2f, kGilt, 5);
        gable(m, f, -1.1f, 1.1f, 2.9f, 3.75f, .16f, kRib);
        raking(m, f, -1.1f, 1.1f, 2.9f, 3.75f, .14f, .1f, .34f, kGilt);
        figure(m, f.at(0, 1.45f, .22f), f.n, 1.15f, kSnow, (Pose)(who % 5), 0);
        for (float q : { -1.0f, 1.0f }) for (int i = 0; i < 2; ++i) s.candle(f.at(q * (.42f + .3f * (float)i), 1.2f, .55f), .3f + .08f * (float)i, .02f);
        urnOfFlowers(f.at(-1.32f, .15f, .4f), who);
        urnOfFlowers(f.at(1.32f, .15f, .4f), who + 1);
        s.solid(f, -1.5f, 1.5f, 0, 1.2f, 0, .9f);
    }
    void urnOfFlowers(const Vec3& p, int kind) {
        const Vec3 petals[3] = { { .74f, .70f, .62f }, { .66f, .12f, .14f }, { .72f, .50f, .10f } };
        lathe(s.tinyAt(p, S), p, { { .1f, 0 }, { .06f, .1f }, { .15f, .4f }, { .13f, .48f } }, kSnow, 7);
        for (int i = 0; i < 9; ++i) { const Vec3 q = p + turned(2.4f * (float)i) * (.05f + .017f * (float)i) + kUpY * (.78f - .025f * (float)i); ball(s.tinyAt(p, NySkin::Plaster), q, Vec3(.055f, .045f, .055f), i % 4 == 3 ? Vec3(.08f, .22f, .06f) : petals[(kind + (i & 1)) % 3], 2, 5); }
    }
    void confessional(const Face& f) {
        Mesh& w = s.midAt(f.o, NySkin::Wood);
        for (int i = 0; i < 3; ++i) {
            const float u = -1.05f + 1.05f * (float)i;
            const Open o{ u, .1f, 1.75f, .36f, 0 };
            pierced(w, f.by(0, 0, 1.05f), u - .525f, u + .525f, 0, 2.6f, o, .12f, kPewOak, 5);
            surround(w, f, o, 0, .06f, 1.05f, 1.1f, kPewOak * 1.5f, 5);
            if (i == 1) {                                    // the door in the middle, half high, a curtain over it
                slab(w, f, u - .36f, u + .36f, .1f, 1.15f, .95f, 1.0f, kDarkOak * 1.5f);
                infill(s.midAt(f.o, NySkin::Plaster), f, Open{ u, 1.15f, 1.75f, .36f, 0 }, .9f, Vec3(.10f, .03f, .12f), 5);
            } else for (int k = 0; k < 6; ++k) { const float x = u - .30f + .12f * (float)k; rod(s.tinyAt(f.o, NySkin::Plaster), f.at(x, .25f, .9f), f.at(x, 2.05f - .5f * std::fabs(x - u), .9f), .065f, .055f, Vec3(.26f, .03f, .04f), 5); }
        }
        for (float q : { -1.575f, 1.575f }) { const Face e(f.at(q, 0), f.u * (q > 0 ? 1.0f : -1.0f)); panel(w, e, std::min(0.0f, dot(e.u, f.n) * 1.05f), std::max(0.0f, dot(e.u, f.n) * 1.05f), 0, 2.6f, 0, kPewOak * .9f); }
        slab(w, f, -1.65f, 1.65f, 2.6f, 2.78f, 0, 1.15f, kPewOak * 1.4f);
        gable(w, f, -.6f, .6f, 2.78f, 3.5f, 1.0f, kPewOak * 1.2f);
        raking(w, f, -.6f, .6f, 2.78f, 3.5f, .1f, .95f, 1.1f, kPewOak * 1.6f);
        stoneCross(w, f.at(0, 3.5f, 1.02f), f.u, .5f, kPewOak * 1.6f);
        ball(s.tiny.at(f.o).glow, f.at(0, 2.35f, 1.12f), Vec3(.045f, .045f, .045f), Vec3(.2f, .8f, .25f), 3, 6);
        s.solid(f, -1.65f, 1.65f, 0, 2.7f, 0, 1.1f, Surface::Wood);
    }
    void tomb(const Face& f, int who) {
        Mesh& m = s.midAt(f.o, S);
        slab(m, f, -1.35f, 1.35f, 0, .2f, 0, 1.25f, kRib);
        slab(m, f, -1.2f, 1.2f, .2f, .95f, 0, 1.05f, kAshlar);
        slab(m, f, -1.3f, 1.3f, .95f, 1.06f, 0, 1.15f, kSnow);
        for (int i = 0; i < 5; ++i) { const Open o{ -.92f + .46f * (float)i, .28f, .62f, .16f, 1.0f }; infill(m, f, o, 1.062f, i & 1 ? kRedStone : Vec3(.08f, .12f, .26f), 3); surround(m, f, o, 0, .05f, 1.05f, 1.1f, kGilt * .9f, 3); }
        // The bishop asleep: head on a cushion, hands together, a dog at his feet.
        bit(m, f, -.92f, 1.12f, .55f, .2f, .06f, .24f, kSnow);
        ball(m, f.at(-.88f, 1.28f, .55f), Vec3(.13f, .12f, .11f), kSnow, 5, 8);
        lathe(m, f.at(-1.0f, 1.18f, .55f), { { .10f, 0 }, { .12f, .1f }, { 0, .3f } }, kSnow, 6);
        ball(m, f.at(-.42f, 1.18f, .55f), Vec3(.40f, .19f, .27f), kSnow, 5, 9);
        ball(m, f.at(.32f, 1.14f, .55f), Vec3(.62f, .15f, .22f), kSnow, 5, 9);
        for (float q : { -.03f, .03f }) beam(m, f.at(-.42f, 1.34f, .55f + q), f.at(-.25f, 1.52f, .55f + q), .028f, kSnow);
        ball(m, f.at(1.0f, 1.18f, .55f), Vec3(.15f, .11f, .18f), kSnow, 4, 7);
        const Open arch{ 0, 1.06f, 1.9f, 1.2f, .3f };
        infill(m, f, arch, .015f, Vec3(.30f, .27f, .22f), 6);
        surround(m, f, arch, 0, .2f, 0, .24f, kRib, 6);
        text(s.tinyAt(f.o, NySkin::GoldLeaf), f, 0, 2.35f, .15f, who & 1 ? "BISHOP HALE" : "DEAN ORRERY", kGilt * 1.2f, .02f, .04f);
        text(s.tinyAt(f.o, NySkin::GoldLeaf), f, 0, 2.08f, .11f, who & 1 ? "1822 - 1897" : "1846 - 1919", kGilt * 1.2f, .02f, .04f);
        s.solid(f, -1.35f, 1.35f, 0, 1.3f, 0, 1.2f);
    }
    void memorial(const Face& f) {
        Mesh& m = s.midAt(f.o, S);
        slab(m, f, -1.5f, 1.5f, .9f, 3.4f, 0, .12f, kSnow * .9f);
        slab(m, f, -1.65f, 1.65f, 3.4f, 3.6f, 0, .25f, kRib);
        slab(m, f, -1.65f, 1.65f, .7f, .9f, 0, .3f, kRib);
        text(s.tinyAt(f.o, NySkin::Enamel), f, 0, 2.95f, .2f, "THEY WENT OUT", kBlack * 2, .12f, .13f);
        for (int c = 0; c < 3; ++c) for (int r = 0; r < 13; ++r) { const float w = .2f + .16f * s.rnd(); panel(s.tinyAt(f.o, NySkin::Enamel), f, -1.35f + .95f * (float)c, -1.35f + .95f * (float)c + 2 * w, 1.05f + .135f * (float)r, 1.10f + .135f * (float)r, .128f, kBlack * 3); }
        const Vec3 cloth[2] = { { .06f, .10f, .28f }, { .40f, .05f, .05f } };
        for (int q = 0; q < 2; ++q) {
            const float u = q ? 1.9f : -1.9f;
            rod(s.midAt(f.o, NySkin::Wood), f.at(u, .5f, .15f), f.at(u, 3.9f, .75f), .022f, .022f, kPewOak, 5);
            const Vec3 a = f.at(u, 3.75f, .72f), b = f.at(u, 2.3f, .47f);
            Mesh& p = s.midAt(f.o, NySkin::Plaster);
            const Vec3 out = f.u * (q ? .55f : -.55f) + Vec3(0, -.35f, 0);
            quad(p, a, a + out, b + out * .8f, b, cloth[q]); quad(p, b, b + out * .8f, a + out, a, cloth[q]);
        }
        urnOfFlowers(f.at(-.7f, 0, .5f), 1); urnOfFlowers(f.at(.7f, 0, .5f), 1);
    }

    void aisles() {
        const char* const north[10] = { "", "shrine", "booth", "altar", "tomb", "altar", "booth", "names", "altar", "altar" };
        const char* const south[10] = { "", "altar", "booth", "tomb", "altar", "shrine", "booth", "altar", "tomb", "altar" };
        int who = 0;
        for (float q : { -1.0f, 1.0f }) {
            const Wall wall = s.alongA(q * kInAisle, q > 0 ? kSouth : kNorth);
            for (int i = 1; i < 10; ++i) {
                const Face f = wall.face(kTowerA1 + 7.0f * ((float)i + .5f), kFloor);
                const std::string k = q > 0 ? north[i] : south[i];
                if (k == "altar") sideAltar(f, who++);
                else if (k == "booth") confessional(f);
                else if (k == "tomb") tomb(f, i);
                else if (k == "names") memorial(f);
                else {
                    s.votives(f.at(-1.6f, 0, .8f), f.n, 4, 8);
                    s.votives(f.at(1.6f, 0, .8f), f.n, 4, 8);
                    figure(s.midAt(f.o, S), f.at(0, 1.1f, .5f), f.n, 1.9f, Vec3(.18f, .26f, .46f), q > 0 ? Pose::Blessing : Pose::Reaching);
                    s.plinth(f.at(0, 0, .5f), .42f, 1.1f, kRib);
                    s.solid(f, -.5f, .5f, 0, 2.9f, 0, 1.0f);
                    s.look(f.at(0, 0, 1.9f), -f.n, q > 0 ? "Light a candle for those at sea" : "Light a candle for the city");
                }
            }
            for (int i = 0; i < 5; ++i) {
                const Vec3 p = s.at(30.0f + 14.0f * (float)i, q * 11.3f, 13.0f);
                s.chandelier(p, 5.6f, .62f, 6, kIron * 1.8f);
                s.lamp(p - kUpY * 6.4f, 115, 14);
            }
            const Vec3 c = s.at(120.0f, q * 11.4f, 13.0f);
            s.chandelier(c, 5.6f, .62f, 6, kIron * 1.8f);
            s.lamp(c - kUpY * 6.4f, 115, 14);
            const Wall end = s.alongA(q * kInTrans, q > 0 ? kSouth : kNorth);
            if (q > 0) tomb(end.face(96.0f, kFloor), 2); else sideAltar(end.face(96.4f, kFloor), who++);
        }
        for (int i = 0; i < 3; ++i) {                        // the choir aisles' outer walls
            const Face n = s.alongA(kInAisle, kSouth).face(112.5f + 7.0f * (float)i, kFloor), z = s.alongA(-kInAisle, kNorth).face(112.5f + 7.0f * (float)i, kFloor);
            if (i == 1) { tomb(n, 3); sideAltar(z, 2); } else if (i == 0) { s.bookcase(z, -1.4f, 1.4f, 0, 2.4f, kPewOak); s.solid(z, -1.4f, 1.4f, 0, 2.4f, 0, .34f, Surface::Wood); s.bench(n.at(0, 0, .5f), n.n, 1.4f, kLeather); } else { s.votives(z.at(0, 0, .6f), z.n, 3, 9); }
        }
        for (int i = 0; i < 5; ++i) {                        // round the apse: three chapels and two figures between
            const float t = (-72.0f + 36.0f * (float)i) * PI / 180.0f;
            const Vec3 d(-std::cos(t), 0, -std::sin(t));
            const Face f(s.at(kApseA + std::cos(t) * 13.54f, std::sin(t) * 13.54f, kFloor), d);
            const size_t before = s.out.solids.size();
            if (i % 2 == 0) sideAltar(f, i); else {
                s.plinth(f.at(0, 0, .75f), .45f, 1.0f, kRib);
                figure(s.midAt(f.o, S), f.at(0, 1.0f, .75f), d, 2.0f, kSnow, i == 1 ? Pose::Reading : Pose::Reaching);
                s.votives(f.at(-1.3f, 0, .7f), d, 3, 6);
            }
            s.out.solids.resize(before);                     // askew to the axes: one box in place of its own
            s.out.solid(f.at(0, .8f, .55f), Vec3(.9f, .8f, .9f));
            if (i % 2 == 0) s.lamp(f.at(0, 5.5f, 2.6f), 105, 11);
        }
        s.look(s.at(140.2f, 0, kFloor), kEast, "The chapel behind the altar");
    }

    void nave() {
        for (int i = 0; i < 4; ++i) {
            const Vec3 p = s.at(33.5f + 14.0f * (float)i, 0, 29.6f);
            s.chandelier(p, 19.0f, 1.25f, 12, kGilt * .8f);
            s.lamp(p - kUpY * 17.6f, 200, 16);
        }
        const Vec3 c = s.at(101, 0, 29.6f);
        s.chandelier(c, 17.0f, 1.7f, 16, kGilt * .8f);
        s.lamp(c - kUpY * 15.6f, 220, 16);
        for (float q : { -1.0f, 1.0f }) s.lamp(s.at(101, q * 16.5f, 8.0f), 170, 15);
        const Vec3 cloth[5] = { { .32f, .05f, .05f }, { .06f, .12f, .30f }, { .10f, .22f, .12f }, { .46f, .32f, .08f }, { .22f, .07f, .24f } };
        for (int i = 0; i < 5; ++i) for (float q : { -1.0f, 1.0f }) {         // banners of the parishes over the arcade
            const float a = 30.0f + 14.0f * (float)i;
            const Vec3 r = s.at(a, q * 7.25f, 15.9f), t = s.at(a, q * 5.6f, 16.5f);
            Mesh& p = s.midAt(r, NySkin::Plaster);
            rod(s.midAt(r, NySkin::GoldLeaf), r, t, .025f, .025f, kGilt, 5);
            const Vec3 a0 = lerp(r, t, .12f), a1 = lerp(r, t, .95f), col = cloth[(i * 2 + (q > 0 ? 1 : 0)) % 5];
            const Vec3 b0 = a0 - kUpY * 3.2f, b1 = a1 - kUpY * 3.2f, tip = (b0 + b1) * .5f - kUpY * .7f;
            for (const Vec3& side : { kEast, kWest }) {
                facing(p, side, a0, a1, b1, b0, col); tri(p, side, b0, b1, tip, col);
                const Face f((a0 + a1) * .5f - kUpY * 1.7f + side * .012f, side);
                disc(p, f, 0, 0, .45f, 0, kGilt, 12); disc(p, f, 0, 0, .36f, .01f, col * .6f, 12);
                bar(p, f, 0, -.3f, 0, .3f, .05f, .01f, .02f, kGilt); bar(p, f, -.2f, .08f, .2f, .08f, .05f, .01f, .022f, kGilt);
            }
        }
        // By the doors: holy water, a box for the poor, notices, the founder's model.
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 p = s.at(24.6f, q * 4.9f, kFloor);
            lathe(s.midAt(p, S), p, { { .3f, 0 }, { .12f, .12f }, { .1f, .7f }, { .36f, .92f }, { .38f, 1.0f }, { .3f, 1.0f }, { .24f, .92f } }, kSnow, 10);
            annulus(s.midAt(p, NySkin::Metal), p + kUpY * .95f, 0, .27f, kWaterTint * 1.5f, kWaterTint * 1.8f, 10);
            s.out.solid(p + kUpY * .5f, Vec3(.32f, .5f, .32f));
        }
        const Vec3 v = s.at(18.6f, 4.6f, kFloor);
        s.vitrine(v, kSouth, 1.2f, .55f, .8f, 1.3f, kPewOak);
        model(v + kUpY * .82f);
        s.look(v + Vec3(0, 0, -1.25f), kNorth, "The church as it was meant to be, in lime wood");
        const Face n(s.at(18.8f, -7.22f, kFloor), kNorth);
        slab(s.midAt(n.o, NySkin::Wood), n, -1.3f, 1.3f, 1.0f, 2.3f, 0, .06f, kPewOak);
        slab(s.tinyAt(n.o, NySkin::Plaster), n, -1.2f, 1.2f, 1.1f, 2.2f, .06f, .07f, kLeatherGreen * 1.5f);
        for (int i = 0; i < 9; ++i) { const float u = -1.0f + .25f * (float)i, y = 1.25f + .42f * (float)(i % 2) + .1f * s.rnd(); slab(s.tinyAt(n.o, NySkin::Paper), n, u - .1f, u + .1f, y, y + .28f, .07f, .08f, i % 4 == 2 ? Vec3(.62f, .50f, .22f) : kPaper); }
        s.look(n.at(0, 0, 1.1f), kSouth, "Notices: bells on Thursday, soup every day");
        s.lamp(s.at(19.0f, 0, 8.8f), 130, 12);
        s.pendant(s.at(19.0f, 0, 12.8f), 3.5f, .28f, kBrass);
    }
    void model(const Vec3& p) {                              // about 1:80
        const Vec3 w = kPine * 1.25f;
        Mesh& m = s.tinyAt(p, NySkin::Wood);
        const Face f(p, kSouth);
        bit(m, f, 0, .13f, 0, .85f, .13f, .10f, w); bit(m, f, 0, .08f, 0, .85f, .08f, .19f, w * .92f); bit(m, f, .22f, .13f, 0, .1f, .13f, .30f, w);
        for (float d : { -.1f, .1f }) facing(m, f.n * (d > 0 ? 1.0f : -1.0f) + kUpY, f.at(-.85f, .26f, d), f.at(.85f, .26f, d), f.at(.85f, .42f, 0), f.at(-.85f, .42f, 0), w * .8f);
        for (float d : { -.17f, .17f }) { bit(m, f, -.92f, .25f, d, .07f, .25f, .07f, w); spire(m, f.at(-.92f, .5f, d), .085f, .45f, 8, w * 1.1f, 0); }
    }
};
} // namespace

void churchFurniture(Inner& s) {
    Ware w{ s };
    w.nave();
    w.pews();
    w.choir();
    w.pulpit();
    w.aisles();
}

} // namespace nyb
} // namespace pm
