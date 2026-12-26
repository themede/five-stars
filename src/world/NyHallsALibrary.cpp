// Inside the Aldersey Library: a marble hall whose two stairs climb either side to
// the catalogue, the room of treasures between them, the great reading room with
// its iron gallery, and the map room over the side street.
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {
const Vec3 kUp(0, 1, 0), kWarmStone(.60f, .56f, .47f), kGreenGlass(.05f, .26f, .15f), kSkyBlue(.24f, .36f, .46f);
const float kPorch = 3.0f, kMain = 8.1f, kLoft = 11.4f;     // the door's floor, the books' floor, the iron gallery
const Box3 kEntry{ 17, 46, kPorch, 14.4f, 24.4f, 38.4f };
const Box3 kTreasure{ 20, 43, kPorch, 7.4f, 39.2f, 51.0f };
const Box3 kCards{ 17, 46, kMain, 15.6f, 39.2f, 51.0f };
const Box3 kRead{ 13.6f, 49.4f, kMain, 24.0f, 51.8f, 107.4f };
const Box3 kMaps{ 3.7f, 12.8f, kMain, 14.6f, 54.0f, 76.4f };
const float kLand = 36.0f, kFlightW = 3.4f;
const Box3 kToTreasure{ 29.9f, 33.1f, kPorch, 6.4f, 38.0f, 39.6f }, kToCards{ 29.7f, 33.3f, kMain, 11.6f, 38.0f, 39.6f };
const Box3 kToRead{ 29.7f, 33.3f, kMain, 11.0f, 50.6f, 52.2f }, kToMaps{ 12.4f, 14.0f, kMain, 10.7f, 64.0f, 65.8f };

// A lining of the doorway between two rooms, floor included.
void between(Inside& h, NyPart& q, const Box3& d, bool alongV, const Vec3& col) {
    const Face f = alongV ? h.p.front(0, 100, d.v0 + .4f) : h.p.left(d.u0 + .4f, 0, 100);
    const float a = alongV ? d.u0 : 100 - d.v1, b = alongV ? d.u1 : 100 - d.v0, deep = (alongV ? d.v1 - d.v0 : d.u1 - d.u0) - .8f;
    reveal(q.of(NySkin::Stone), f, { a, b, d.y0, d.y1 }, deep, col);
    flat(h, q.of(NySkin::Stone), alongV ? d.u0 : d.u0 + .4f, alongV ? d.u1 : d.u1 - .4f, alongV ? d.v0 + .4f : d.v0, alongV ? d.v1 - .4f : d.v1, d.y0 + .02f, true, col * .9f);
}

// ----------------------------------------------------------- the marble hall ---
void entrance(Inside& h) {
    const Box3& b = kEntry;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.shell(mid, 31);
    SimpleMeshData& stone = q.of(NySkin::Stone);
    tiles(h, q.of(NySkin::Terrazzo), b, kPorch + .02f, 1.04f, {}, [](int i, int k, int nu, int nv) {
        const int e = std::min(std::min(i, nu - 1 - i), std::min(k, nv - 1 - k));
        return e == 1 ? Vec3(.22f, .10f, .07f) : (i + k) % 2 ? kMarble * .92f : (i % 4 == 0 && k % 4 == 0) ? Vec3(.10f, .16f, .13f) : kMarble * .74f; });
    // The wall to the porch: doors, and half-round lights over them.
    const Face f = inner(h.p, b, 0);
    std::vector<Gap> gaps;
    for (int i = 0; i < 3; ++i) { const float c = along(b, 0, mid + 8.2f * (float)(i - 1)); gaps.push_back({ c - 1.7f, c + 1.7f, b.y0, 6.7f }); }
    std::sort(gaps.begin(), gaps.end(), [](const Gap& x, const Gap& y) { return x.x0 < y.x0; });
    holed(stone, f, 0, f.len, b.y0, 7.4f, gaps, 0, kMarble * .95f);
    for (int i = 0; i < 3; ++i) {
        const Gap& g = gaps[(size_t)i];
        reveal(stone, f, g, .5f, kMarble * .9f);
        casing(stone, f, g, .28f, .10f, kWarmStone);
        const float x0 = i ? .5f * (gaps[(size_t)i - 1].x1 + g.x0) : 0, x1 = i < 2 ? .5f * (gaps[(size_t)i + 1].x0 + g.x1) : f.len;
        const Arch a{ .5f * (g.x0 + g.x1), 1.7f, 7.4f, 8.2f, 1.7f };
        archWall(stone, f, x0, x1, b.y1, a, 0, .5f, kMarble * .95f, 14);
        archRing(stone, f, a, .30f, 0, .12f, kWarmStone, 14);
        archBars(h.thing(mid, 25).of(NySkin::Bronze), f, a, 6, .8f, .035f, -.4f, -.3f, kBronze);
        flat(h, stone, mid + 8.2f * (float)(i - 1) - 1.7f, mid + 8.2f * (float)(i - 1) + 1.7f, 23.4f, b.v0, kPorch + .02f, true, kGranite * 1.3f);
    }
    // The other three: tall blind arches, a doorway below and one above on the far side.
    for (int w = 1; w < 4; ++w) {
        const Face g = inner(h.p, b, w);
        if (w == 2) {
            const float c = .5f * g.len;
            holed(stone, g, 0, g.len, b.y0, 7.5f, { { c - 1.6f, c + 1.6f, b.y0, kToTreasure.y1 } }, 0, kMarble * .95f);
            const Arch a{ c, 1.8f, kMain, 9.8f, 1.8f };
            archWall(stone, g, c - 3.4f, c + 3.4f, b.y1, a, 0, .4f, kMarble * .95f, 14);
            archRing(stone, g, a, .34f, 0, .14f, kWarmStone, 14);
            for (float e : { -1.0f, 1.0f }) {
                panel(stone, g, e < 0 ? 0 : c + 3.4f, e < 0 ? c - 3.4f : g.len, kMain, b.y1, 0, kMarble * .95f);
                painting(h, g, c + e * 8.6f, kMain + 1.5f, 5.4f, 3.0f, e < 0 ? Picture::Hills : Picture::Harbour, kGold);
            }
            casing(stone, g, { c - 1.6f, c + 1.6f, b.y0, kToTreasure.y1 }, .26f, .10f, kWarmStone);
            print(h.thing(mid, 38).of(NySkin::Bronze), g, c - .5f * textWidth("CATALOGUE", .42f), 12.4f, .42f, "CATALOGUE", .05f, kBronze);
            print(h.thing(mid, 38).of(NySkin::Bronze), g, c - .5f * textWidth("TREASURES", .30f), 6.68f, .30f, "TREASURES", .05f, kBronze);
            continue;
        }
        panel(stone, g, 0, g.len, b.y0, kMain + 1.2f, 0, kMarble * .95f);
        for (int i = 0; i < 3; ++i) {
            const float x0 = g.len * (float)i / 3.0f, x1 = g.len * (float)(i + 1) / 3.0f, c = .5f * (x0 + x1);
            const Arch a{ c, 1.6f, kMain + 1.2f, 11.4f, 1.6f };
            archWall(stone, g, x0, x1, b.y1, a, 0, .3f, kMarble * .95f, 12);
            archSheet(stone, g, a, -.3f, Vec3(.40f, .30f, .24f), 12);
            archRing(stone, g, a, .24f, 0, .10f, kWarmStone, 12);
            if (i) { bar(stone, g, x0 - .35f, x0 + .35f, b.y0, 13.2f, 0, .18f, kMarble, kNoFoot); moulding(stone, g, x0 - .35f, x0 + .35f, 12.6f, { { .18f, 0 }, { .26f, .1f }, { .2f, .2f }, { .36f, .5f }, { .38f, .6f } }, kGold * .7f); }
        }
    }
    for (int w = 0; w < 4; ++w) { const Face g = inner(h.p, b, w); moulding(stone, g, 0, g.len, 13.2f, cornice(1.2f, .7f), kWarmStone, -1, -1); }
    coffers(h, h.form(mid, 31), b, b.y1 - .02f, 9, 4, .7f, .7f, kWarmStone, Vec3(.20f, .30f, .36f), true);
    // Stairs and the landing they meet on.
    for (float e : { -1.0f, 1.0f }) {
        const float u = e < 0 ? b.u0 + .5f * kFlightW : b.u1 - .5f * kFlightW, foot = kLand - 30 * .32f, in = u - e * (.5f * kFlightW - .20f);
        flight(h, h.form(u, 31).of(NySkin::Marble), h.stand(u, kPorch, foot, kToBack), kFlightW, kMain - kPorch, 30, .32f, 0, kMarble, kMarble * .8f);
        railing(h, h.at(in, kPorch + .1f, foot + .3f), h.at(in, kMain, kLand), 1.0f, Rail::Marble);
        SimpleMeshData& post = h.thing(in, foot).of(NySkin::Stone);
        const float px = in, pv = foot;
        h.s.box(post, px - .3f, px + .3f, kPorch, kPorch + 1.3f, pv - .3f, pv + .3f, kMarble);
        h.s.solid(px - .3f, px + .3f, kPorch, kPorch + 1.3f, pv - .3f, pv + .3f);
        lathe(h.thing(in, foot).of(NySkin::Bronze), h.at(px, kPorch + 1.3f, pv), { { .26f, 0 }, { .22f, .1f }, { .07f, .25f }, { .10f, .7f }, { .05f, 1.0f }, { .05f, 1.9f }, { .12f, 2.0f } }, kBronze, 9);
        for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5.0f; const Vec3 o = h.at(px, kPorch + 3.0f, pv), d(std::sin(a), 0, std::cos(a)); beam(h.thing(o).of(NySkin::Bronze), o, o + d * .36f + kUp * .15f, .02f, kBronze); ball(h.thing(o).glow, o + d * .38f + kUp * .32f, Vec3(.13f, .15f, .13f), kWarm * .8f, 4, 7); }
    }
    h.s.solid(b.u0, b.u1, kMain - .5f, kMain, kLand, b.v1);
    const Box3 land{ b.u0, b.u1, 0, 0, kLand, b.v1 + .8f };
    tiles(h, q.of(NySkin::Terrazzo), { b.u0, b.u1, 0, 0, kLand, b.v1 }, kMain + .02f, 1.2f, {}, [](int i, int k, int, int) { return (i + k) & 1 ? kMarble * .92f : kMarble * .74f; });
    flat(h, stone, b.u0, b.u1, kLand, b.v1, kMain - .5f, false, kWarmStone);
    const Face edge = h.p.front(b.u0 + kFlightW, b.u1 - kFlightW, kLand);
    bar(stone, edge, 0, edge.len, kMain - .5f, kMain + .02f, 0, .10f, kWarmStone);
    railing(h, h.at(b.u0 + kFlightW - .2f, kMain, kLand + .15f), h.at(b.u1 - kFlightW + .2f, kMain, kLand + .15f), 1.0f, Rail::Marble);
    for (float e : { -1.0f, 1.0f }) for (float d : { 3.6f, 8.6f }) { column(h.form(mid, 36).of(NySkin::Stone), h.at(mid + e * d, kPorch, kLand + .5f), kMain - .5f - kPorch, .30f, Capital::Ionic, Vec3(.36f, .20f, .15f), 10); h.s.solid(mid + e * d - .32f, mid + e * d + .32f, kPorch, kMain - .5f, kLand + .18f, kLand + .82f); }
    // Between the stairs: the porter's desk, ropes, and Learning herself in bronze.
    const Face desk = h.stand(mid, kPorch, 31.6f, kToFront);
    counter(h, desk, -1.9f, 1.9f, 1.08f, .7f, NySkin::Varnished, kWalnut * 1.6f, kMarble, 4);
    for (float x : { -1.1f, 1.1f }) deskLamp(h.thing(desk.o), desk.at(x, 1.08f, -.3f), desk.r, kGreenGlass);
    for (int i = 0; i < 4; ++i) block(h.thing(desk.o).of(NySkin::Linen), desk.at(-.45f + .3f * (float)i, 1.11f, -.15f), desk.r * .10f, kUp * .03f, desk.n * .14f, i & 1 ? Vec3(.30f, .08f, .06f) : kLinen);
    h.s.box(h.thing(mid, 34).of(NySkin::Stone), mid - .8f, mid + .8f, kPorch, kPorch + 1.1f, 34.0f, 35.4f, Vec3(.16f, .22f, .19f));
    h.s.solid(mid - .8f, mid + .8f, kPorch, kPorch + 3.6f, 34.0f, 35.4f);
    figure(h.thing(mid, 34).of(NySkin::Bronze), h.at(mid, kPorch + 1.1f, 34.7f), 2.4f, -h.p.in, kBronze * 1.8f, .6f);
    h.place(NyUse::Work, mid, kPorch, 30.5f, kToBack, "Porter's desk", kFinds);
    for (int i = 0; i < 3; ++i) pendant(h, h.at(mid + 9.2f * (float)(i - 1), 14.3f, 30.4f), 4.2f, 1.1f, Light::Rings, 230);
    h.room({ b.u0, b.u1, kPorch, b.y1, 23.4f, b.v1 + .4f }, .32f, .35f, "Aldersey Library");
}

// ---------------------------------------------------------------- treasures ---
void treasures(Inside& h) {
    const Box3& b = kTreasure;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.form(mid, 45);
    Dress d; d.wall = Vec3(.20f, .055f, .05f); d.dado = 1.1f; d.dadoCol = kWalnut * 1.3f; d.trim = kGold * .8f; d.crown = .35f;
    walls(h, q, b, { { 0, kToTreasure.u0, kToTreasure.u1, b.y0, kToTreasure.y1 } }, d);
    coffers(h, q, b, b.y1 - .02f, 7, 4, .4f, .3f, kWalnut * 1.4f, kCream * .8f, false);
    tiles(h, q.of(NySkin::Wood), b, kPorch + .02f, .58f, {}, [](int i, int k, int, int) { return (i / 2 + k) & 1 ? kOak * .8f : kOak * .62f; });
    // Eight cases, each with a thing of its own under glass and a lamp in the lid.
    for (int i = 0; i < 8; ++i) {
        const float u = b.u0 + 3.6f + 5.25f * (float)(i % 4), v = b.v0 + 3.9f + 4.4f * (float)(i / 4);
        const Face f = h.stand(u, kPorch, v, kToFront);
        NyPart& c = h.thing(f.o);
        SimpleMeshData &w = c.of(NySkin::Wood), &m = c.of(NySkin::Metal), &p = c.of(NySkin::Plaster);
        crate(w, f, -.85f, .85f, 0, .85f, -.45f, .45f, kWalnut * 1.4f);
        crate(w, f, -.90f, .90f, .85f, .92f, -.50f, .50f, kWalnut * 1.8f, 0);
        for (float x : { -.86f, .86f }) for (float z : { -.46f, .46f }) beam(m, f.at(x, .92f, z), f.at(x, 1.62f, z), .014f, kBrass);
        for (float z : { -.46f, .46f }) beam(m, f.at(-.86f, 1.62f, z), f.at(.86f, 1.62f, z), .014f, kBrass);
        for (float x : { -.86f, .86f }) beam(m, f.at(x, 1.62f, -.46f), f.at(x, 1.62f, .46f), .014f, kBrass);
        block(p, f.at(0, .94f, 0), f.r * .8f, kUp * .015f, f.n * .42f, Vec3(.10f, .13f, .22f));
        const Vec3 o = f.at(0, .955f, 0);
        switch (i) {
        case 0: case 5:                                            // an open book, painted capitals
            for (float e : { -1.0f, 1.0f }) { block(p, f.at(e * .22f, 1.02f, 0), f.r * .21f + kUp * (e * .03f), kUp * .02f, f.n * .28f, kLinen); for (int k = 0; k < 8; ++k) block(p, f.at(e * .22f + .02f, 1.045f, .20f - .05f * (float)k), f.r * (.15f - .02f * (float)(k % 3)), kUp * .002f, f.n * .008f, k ? kBlack : Vec3(.5f, .1f, .05f)); }
            block(m, f.at(-.36f, 1.05f, .18f), f.r * .05f, kUp * .004f, f.n * .05f, kGold);
            break;
        case 1: { const size_t from = p.verts.size(); ball(p, o + kUp * .28f, Vec3(.25f, .25f, .25f), Vec3(.42f, .33f, .18f), 8, 14); smooth(p, from); lathe(m, o, { { .16f, 0 }, { .04f, .04f }, { .04f, .06f } }, kBrass, 10); beam(m, o + kUp * .02f + f.r * .28f, o + kUp * .55f + f.r * .10f, .012f, kBrass); break; }
        case 2: for (int k = 0; k < 9; ++k) block(p, f.at(-.6f + .15f * (float)k, 1.02f, .05f * (float)(k % 3 - 1)), f.r * .055f, kUp * .07f - f.n * .03f, f.n * .012f, Vec3(.36f, .24f, .15f) * (1.0f + .1f * (float)(k % 3))); break;     // clay tablets
        case 3: rod(p, f.at(-.6f, 1.03f, 0), f.at(-.45f, 1.03f, 0), .07f, .07f, kLinen, 10); rod(p, f.at(.45f, 1.03f, 0), f.at(.6f, 1.03f, 0), .07f, .07f, kLinen, 10); block(p, f.at(0, .97f, 0), f.r * .46f, kUp * .006f, f.n * .22f, kLinen * .92f); for (int k = 0; k < 6; ++k) block(p, f.at(-.37f + .15f * (float)k, .98f, 0), f.r * .045f, kUp * .003f, f.n * .17f, kLinen * .55f); break;
        case 4: lathe(m, o, { { .16f, 0 }, { .14f, .03f }, { .03f, .07f }, { .03f, .20f }, { .10f, .25f }, { .13f, .42f }, { .11f, .42f }, { .02f, .28f } }, kGold, 14); break;
        case 6: for (int k = 0; k < 14; ++k) { const Vec3 c0 = f.at(-.6f + .2f * (float)(k % 7), .965f, k < 7 ? -.13f : .13f); rod(m, c0, c0 + kUp * .012f, .055f, .055f, k % 3 ? kBronze * 2.0f : kSteel, 12); } break;
        default: crate(w, f, -.3f, .3f, .955f, 1.22f, -.2f, .2f, Vec3(.30f, .16f, .07f), 0); crate(m, f, -.05f, .05f, 1.05f, 1.15f, .2f, .22f, kGold, 0); for (float x : { -.2f, .2f }) crate(m, f, x - .02f, x + .02f, .955f, 1.23f, -.21f, .21f, kBronze, 0); break;
        }
        panel(c.glow, f, -.7f, .7f, 1.56f, 1.60f, -.455f, kWarm * .8f);
        solidOn(h.s, f, -.9f, .9f, 0, 1.62f, -.5f, .5f);
    }
    const Face far_ = inner(h.p, b, 2), l = inner(h.p, b, 3), r = inner(h.p, b, 1);
    for (int i = 0; i < 4; ++i) painting(h, far_, 3.0f + 5.65f * (float)i, b.y0 + 1.5f, 1.5f, 2.0f, Picture::Portrait, kGold);
    for (const Face& f : { l, r }) for (float x : { 3.4f, 8.4f }) painting(h, f, x, b.y0 + 1.5f, 3.0f, 1.8f, x < 5 ? Picture::Chart : Picture::Hills, kGold);
    for (float u : { -5.6f, 5.6f }) pendant(h, h.at(mid + u, b.y1, 45.2f), .8f, .4f, Light::Dish, 150);
    h.place(NyUse::Look, b.u0 + 3.6f, kPorch, b.v0 + 2.6f, kToBack, "Book of the Aldersey hours");
    h.place(NyUse::Look, b.u0 + 8.85f, kPorch, b.v0 + 2.6f, kToBack, "Old globe");
    h.room({ b.u0, b.u1, b.y0, b.y1, 38.8f, b.v1 }, .14f, .6f, "Treasures");
}

// ------------------------------------------------------------ the catalogue ---
void cabinet(Inside& h, const Face& f, float wide, float high) {           // drawers of cards on both faces
    NyPart& q = h.thing(f.o);
    SimpleMeshData &w = q.of(NySkin::Wood), &m = q.of(NySkin::Metal), &c = q.of(NySkin::Plaster);
    const float a = .5f * wide, d = .46f;
    crate(w, f, -a, a, 0, high, -d, d, kOak);
    crate(w, f, -a - .06f, a + .06f, high, high + .06f, -d - .06f, d + .06f, kOak * 1.35f, 0);
    const int nx = std::max(1, (int)(wide / .34f)), ny = std::max(1, (int)((high - .35f) / .21f));
    for (float e : { -1.0f, 1.0f }) {
        const Face g{ f.at(0, 0, e * d), f.r * e, f.n * e, 0 };
        for (int i = 0; i < nx; ++i) for (int k = 0; k < ny; ++k) {
            const float x = -a + .04f + (wide - .08f) * (float)i / (float)nx, y = .30f + (high - .35f) * (float)k / (float)ny, sx = (wide - .08f) / (float)nx - .025f, sy = (high - .35f) / (float)ny - .02f;
            const float out = (i * 7 + k * 5) % 41 == 3 && e > 0 ? .24f : .012f;       // someone left one open
            if (out > .1f) bar(w, g, x, x + sx, y, y + sy, 0, out, kOak * 1.25f, 0); else panel(w, g, x, x + sx, y, y + sy, out, kOak * 1.25f);
            panel(c, g, x + .25f * sx, x + .75f * sx, y + .45f * sy, y + .85f * sy, out + .004f, kLinen);
            panel(m, g, x + .42f * sx, x + .58f * sx, y + .12f * sy, y + .32f * sy, out + .010f, kBrass);
        }
    }
    solidOn(h.s, f, -a, a, 0, high + .06f, -d, d);
}
void catalogue(Inside& h) {
    const Box3& b = kCards;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.form(mid, 45);
    Dress d; d.wall = Vec3(.50f, .44f, .33f); d.dado = 3.4f; d.dadoCol = kOak * .8f; d.trim = kOak * 1.2f; d.crown = .8f; d.crownOut = .6f;
    walls(h, q, b, { { 0, kToCards.u0, kToCards.u1, b.y0, kToCards.y1 }, { 2, kToRead.u0, kToRead.u1, b.y0, kToRead.y1 } }, d);
    coffers(h, q, b, b.y1 - .02f, 8, 3, .8f, .7f, kOak * 1.1f, Vec3(.13f, .22f, .20f), true);
    tiles(h, q.of(NySkin::Terrazzo), b, b.y0 + .02f, .72f, {}, [](int i, int k, int, int) { return i % 4 == 0 || k % 4 == 0 ? Vec3(.26f, .13f, .09f) : Vec3(.50f, .44f, .35f) * ((i + k) & 1 ? 1.0f : .88f); });
    for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 4; ++i) cabinet(h, h.stand(mid + e * (4.6f + 2.75f * (float)i), b.y0, 45.1f, kToRight), 5.6f, 1.36f);
    // Pictures over the panelling: the city as each century had it.
    const Face far_ = inner(h.p, b, 2), back = inner(h.p, b, 0);
    for (int i = 0; i < 2; ++i) for (float e : { -1.0f, 1.0f }) painting(h, i ? back : far_, .5f * far_.len + e * 8.6f, b.y0 + 3.7f, 8.4f, 2.7f, !i ? (e > 0 ? Picture::Harbour : Picture::Hills) : (e > 0 ? Picture::Hills : Picture::Harbour), kGold * .9f);
    print(q.of(NySkin::GoldLeaf), far_, .5f * far_.len - .5f * textWidth("ASK AND IT IS BROUGHT", .30f), b.y0 + 3.75f, .30f, "ASK AND IT IS BROUGHT", .05f, kGold);
    casing(q.of(NySkin::Wood), far_, { .5f * far_.len - 1.8f, .5f * far_.len + 1.8f, b.y0, kToRead.y1 }, .35f, .16f, kOak * 1.2f);
    between(h, q, kToRead, true, kWarmStone);
    between(h, h.form(mid, 36), kToCards, true, kWarmStone);
    between(h, h.form(mid, 36), kToTreasure, true, kWarmStone);
    // Slips are handed in at a grille on either side of the great door.
    for (float e : { -1.0f, 1.0f }) {
        const Face g = h.stand(mid + e * 9.0f, b.y0, b.v1 - 1.5f, kToFront);
        counter(h, g, -3.0f, 3.0f, 1.1f, .6f, NySkin::Wood, kOak * .9f, kMarble, 6);
        NyPart& c = h.thing(g.o);
        for (int i = 0; i <= 6; ++i) beam(c.of(NySkin::Bronze), g.at(-3.0f + (float)i, 1.1f, -.3f), g.at(-3.0f + (float)i, 2.0f, -.3f), .018f, kBrass);
        beam(c.of(NySkin::Bronze), g.at(-3.0f, 2.0f, -.3f), g.at(3.0f, 2.0f, -.3f), .025f, kBrass);
        for (int i = 0; i < 40; ++i) if (i / 7 % 2 == 0) beam(c.of(NySkin::Bronze), g.at(-2.93f + .15f * (float)i, 1.1f, -.3f), g.at(-2.93f + .15f * (float)i, 2.0f, -.3f), .006f, kBrass);
        for (float x : { -1.5f, 1.5f }) deskLamp(c, g.at(x, 1.1f, -.15f), g.r, kGreenGlass);
        h.place(NyUse::Look, mid + e * 9.0f, b.y0, b.v1 - 2.5f, kToBack, e < 0 ? "Requests" : "Returns");
    }
    for (int i = 0; i < 4; ++i) pendant(h, h.at(mid + 7.4f * ((float)i - 1.5f), b.y1, 45.1f), 3.4f, .95f, Light::Rings, 170);
    h.room({ b.u0, b.u1, b.y0, b.y1, 38.8f, b.v1 + .4f }, .18f, .6f, "Catalogue room");
}

// --------------------------------------------------------- the reading room ---
void skies(Inside& h, float u0, float u1, float v0, float v1, float y) {   // three ceilings of evening cloud
    SimpleMeshData& m = h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(NySkin::Plaster);
    const int nu = 14, nv = 12;
    const size_t from = m.verts.size();
    (void)from;
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const float a = lerpf(u0, u1, (float)i / nu), b = lerpf(u0, u1, (float)(i + 1) / nu), c = lerpf(v0, v1, (float)k / nv), d = lerpf(v0, v1, (float)(k + 1) / nv);
        const float n = .5f + .25f * std::sin(.55f * a + .9f * std::sin(.33f * c)) + .25f * std::sin(.8f * c + 1.7f * std::sin(.41f * a)), s = saturate((n - .35f) * 1.8f);
        flat(h, m, a, b, c, d, y, false, lerp(kSkyBlue, lerp(Vec3(.62f, .46f, .36f), Vec3(.66f, .60f, .52f), n), s));
    }
}
void table(Inside& h, float u, float v, float len, bool chairs) {
    const Face f = h.stand(u, kMain + .02f, v, kToFront);
    NyPart& q = h.thing(f.o);
    SimpleMeshData& w = q.of(NySkin::Wood);
    const float a = .5f * len;
    crate(w, f, -a, a, .70f, .77f, -.62f, .62f, kOak * 1.25f, 0);
    crate(w, f, -a + .1f, a - .1f, .60f, .70f, -.52f, .52f, kOak * .85f);
    for (int i = 0; i < 3; ++i) { const float x = lerpf(-a + .5f, a - .5f, .5f * (float)i); crate(w, f, x - .10f, x + .10f, 0, .60f, -.45f, .45f, kOak * .85f, kNoFoot | kNoTop); crate(w, f, x - .14f, x + .14f, 0, .09f, -.55f, .55f, kOak * .9f); }
    crate(q.of(NySkin::Bronze), f, -a + .4f, a - .4f, .77f, .80f, -.05f, .05f, kBronze);
    const int n = (int)(len / 1.95f);
    for (int i = 0; i < n; ++i) {
        const float x = -a + len * ((float)i + .5f) / (float)n;
        deskLamp(q, f.at(x, .80f, 0), f.r, kGreenGlass);
        if (h.s.rnd() < .55f) { const float z = h.s.rnd() < .5f ? .36f : -.36f; for (float e : { -1.0f, 1.0f }) block(q.of(NySkin::Linen), f.at(x + .5f + e * .11f, .795f, z), f.r * .105f + kUp * (e * .012f), kUp * .012f, f.n * .15f, kLinen); }
        if (h.s.rnd() < .4f) for (int k = 0; k < 3; ++k) block(q.of(NySkin::Plaster), f.at(x - .55f, .795f + .045f * (float)k, .30f), f.r * (.14f - .01f * (float)k), kUp * .02f, f.n * .10f, k == 0 ? Vec3(.06f, .10f, .07f) : k == 1 ? Vec3(.26f, .05f, .04f) : Vec3(.07f, .08f, .17f));
    }
    solidOn(h.s, f, -a, a, 0, .77f, -.60f, .60f);
    if (!chairs) return;
    const int m = (int)(len / 2.0f);
    for (float e : { -1.0f, 1.0f }) for (int i = 0; i < m; ++i) {
        const float x = -a + len * ((float)i + .5f) / (float)m, out = .78f + .14f * h.s.rnd();
        chair(q, { f.at(x, 0, e * out), f.r * -e, f.n * -e, 0 }, Seat::Slat, kOak * .95f);
    }
}
void readingRoom(Inside& h, Inside& far_) {
    const Box3& b = kRead;
    const float mid = .5f * (b.u0 + b.u1), wide = 1.75f;           // the gallery
    NyPart &q = h.form(mid, 70), &p = h.form(mid, 100);
    // Below the gallery and above it all four walls are books; over them a plain
    // frieze, then the windows of the clerestory, seen out of.
    for (int w = 0; w < 4; ++w) {
        const Face f = inner(h.p, b, w);
        std::vector<Gap> gaps;
        if (w == 0) gaps.push_back({ along(b, 0, kToRead.u1), along(b, 0, kToRead.u0), b.y0, kToRead.y1 });
        if (w == 3) gaps.push_back({ along(b, 3, kToMaps.v1), along(b, 3, kToMaps.v0), b.y0, kToMaps.y1 });
        for (Gap& g : gaps) if (g.x0 > g.x1) std::swap(g.x0, g.x1);
        NyPart& s = w == 2 ? p : q;
        holed(s.of(NySkin::Wood), f, 0, f.len, b.y0, 17.4f, gaps, 0, kOak * .8f);
        for (const Gap& g : gaps) casing(s.of(NySkin::Wood), f, g, .30f, .42f, kOak * 1.2f);
        for (const Gap& g : spans(0, f.len, b.y0 + 1, gaps)) {
            const float x0 = std::max(g.x0 + (g.x0 > .1f ? .32f : 0), .37f), x1 = std::min(g.x1 - (g.x1 < f.len - .1f ? .32f : 0), f.len - .37f);
            books(far_, f, x0, x1, b.y0, 6, .485f, .23f, kOak);
            solidOn(h.s, f, x0 - .3f, x1 + .3f, b.y0, kLoft - .15f, 0, .36f);
        }
        books(far_, f, .37f, f.len - .37f, kLoft, 5, .50f, .32f, kOak);
        solidOn(h.s, f, 0, f.len, kLoft, kLoft + 2.6f, 0, .36f);
        moulding(s.of(NySkin::Wood), f, 0, f.len, kLoft + 2.62f, { { 0, 0 }, { .40f, 0 }, { .44f, .08f }, { .52f, .24f }, { .54f, .34f }, { 0, .36f } }, kOak * 1.2f, -1, -1);
        const int panels = (int)(f.len / 5.2f);
        for (int i = 0; i < panels; ++i) { const float x = f.len * ((float)i + .5f) / (float)panels; bar(s.of(NySkin::Wood), f, x - 2.1f, x + 2.1f, 14.7f, 16.7f, 0, .05f, kOak * 1.0f, 0); bar(s.of(NySkin::Wood), f, x - 1.9f, x + 1.9f, 14.9f, 16.5f, .05f, .07f, kOak * .75f, 0); }
        moulding(s.of(NySkin::Plaster), f, 0, f.len, 17.0f, { { 0, 0 }, { .15f, 0 }, { .2f, .1f }, { .15f, .2f }, { .4f, .6f }, { .5f, .75f }, { 0, .8f } }, kGold * .8f, -1, -1);
        // Where the lights outside are: bays of 5.4 and 5.3 m from the wall's own end.
        const float from = w & 1 ? 38.0f : 13.0f, len = w & 1 ? 70.0f : 37.0f;
        const int n = (int)std::lround(len / 5.2f);
        const float step = len / (float)n;
        std::vector<float> at_;
        for (int k = 0; k < n; ++k) { const float x = along(b, w, from + step * ((float)k + .5f)); if (x > 2.2f && x < f.len - 2.2f) at_.push_back(x); }
        std::sort(at_.begin(), at_.end());
        for (size_t k = 0; k < at_.size(); ++k) {
            const float x0 = k ? .5f * (at_[k - 1] + at_[k]) : 0, x1 = k + 1 < at_.size() ? .5f * (at_[k] + at_[k + 1]) : f.len;
            const Arch a{ at_[k], 1.7f, 18.8f, 21.4f, 1.7f };
            panel(s.of(NySkin::Plaster), f, x0, x1, 17.4f, a.foot, 0, kCream * .92f);
            archWall(s.of(NySkin::Plaster), f, x0, x1, b.y1, a, 0, .2f, kCream * .92f, 12);
            archRing(s.of(NySkin::Plaster), f, a, .26f, 0, .10f, kGold * .75f, 12);
            archBars(s.of(NySkin::Bronze), f, a, 6, .8f, .03f, -.2f, -.12f, kBronze);
        }
        moulding(s.of(NySkin::Plaster), f, 0, f.len, b.y1 - .8f, cornice(.8f, .7f), kGold * .75f, -1, -1);
    }
    // Ceiling: skies in a deep frame of gilded coffers.
    const float in = 5.1f, y = b.y1 - .02f, cut = (b.v1 - b.v0 - 2 * in) / 3.0f;
    const Vec3 rib = kOak * 1.1f, pan(.16f, .24f, .22f);
    coffers(h, q, { b.u0, b.u1, 0, 0, b.v0, b.v0 + in }, y, 14, 2, .5f, .5f, rib, pan, false);
    coffers(h, p, { b.u0, b.u1, 0, 0, b.v1 - in, b.v1 }, y, 14, 2, .5f, .5f, rib, pan, false);
    for (float u : { b.u0, b.u1 - in }) for (int i = 0; i < 2; ++i) { const float v = b.v0 + in + 1.5f * cut * (float)i; coffers(h, i ? p : q, { u, u + in, 0, 0, v, v + 1.5f * cut }, y, 2, 8, .5f, .5f, rib, pan, false); }
    for (int i = 0; i < 3; ++i) {
        const float v0 = b.v0 + in + cut * (float)i + .6f, v1 = v0 + cut - 1.2f, u0 = b.u0 + in + .6f, u1 = b.u1 - in - .6f;
        const Box3 well{ u0, u1, y, y + .7f, v0, v1 };
        skies(h, u0, u1, v0, v1, y + .7f);
        for (int w = 0; w < 4; ++w) { const Face f = inner(h.p, well, w); panel(q.of(NySkin::Plaster), f, 0, f.len, well.y0, well.y1, 0, kGold * .7f); }
        for (const NyRect& r : nyWithout({ b.u0 + in, v0 - .6f, b.u1 - in, v1 + .6f }, { { u0, v0, u1, v1 } })) flat(h, q.of(NySkin::Plaster), r.x0, r.x1, r.z0, r.z1, y, false, kGold * .85f);
    }
    for (int half = 0; half < 2; ++half) {
        Box3 c = b;
        (half ? c.v0 : c.v1) = 79.6f;
        tiles(h, (half ? p : q).of(NySkin::Terrazzo), c, b.y0 + .02f, 1.12f, {}, [](int i, int k, int nu, int) { return i == 15 || i == nu - 16 ? Vec3(.30f, .10f, .07f) : (i + k) & 1 ? Vec3(.40f, .27f, .18f) : Vec3(.46f, .33f, .23f); });
    }
    // The gallery of iron: a slab on brackets round the room, and two stairs up to it.
    struct G { Box3 b; };
    const G slab[4] = { { { b.u0, b.u1, 0, 0, b.v0, b.v0 + wide } }, { { b.u0, b.u1, 0, 0, b.v1 - wide, b.v1 } }, { { b.u0, b.u0 + wide, 0, 0, b.v0 + wide, b.v1 - wide } }, { { b.u1 - wide, b.u1, 0, 0, b.v0 + wide, b.v1 - wide } } };
    for (const G& g : slab) {
        h.s.solid(g.b.u0, g.b.u1, kLoft - .15f, kLoft, g.b.v0, g.b.v1, Surface::Metal);
        SimpleMeshData& m = h.form(.5f * (g.b.u0 + g.b.u1), .5f * (g.b.v0 + g.b.v1)).of(NySkin::Metal);
        flat(h, m, g.b.u0, g.b.u1, g.b.v0, g.b.v1, kLoft + .01f, true, Vec3(.20f, .19f, .16f)); flat(h, m, g.b.u0, g.b.u1, g.b.v0, g.b.v1, kLoft - .15f, false, kIron * 1.6f);
    }
    const Box3 hole{ b.u0 + wide, b.u1 - wide, kLoft - .32f, kLoft + .02f, b.v0 + wide, b.v1 - wide };
    const float sw = 1.15f, run = 19 * .27f;                       // the stairs' width and length
    for (int w = 0; w < 4; ++w) {
        Face f = inner(h.p, hole, w);
        SimpleMeshData& m = (w == 2 ? p : q).of(NySkin::Metal);
        panel(m, f, 0, f.len, hole.y0, hole.y1, 0, kGold * .6f);
        const int n = (int)(f.len / 2.9f);
        for (int i = 0; i <= n; ++i) { const Vec3 o = f.at(f.len * (float)i / (float)n, 0, 0); beam(h.thing(o).of(NySkin::Ironwork), o + kUp * (kLoft - 1.1f) - f.n * (wide - .37f), o + kUp * (kLoft - .2f) - f.n * .05f, .04f, kIron); }
        // Rails; each long side leaves out the head of its stair.
        const float gap = w == 3 ? along(hole, 3, 92.0f) : along(hole, 1, 64.0f);
        const float g0 = w & 1 ? gap - .5f * sw : f.len, g1 = w & 1 ? gap + .5f * sw : f.len;
        for (int part = 0; part < 2; ++part) {
            const float r0 = part ? g1 : 0.0f, r1 = part ? f.len : g0;
            if (r1 - r0 < .2f) continue;
            const int pieces = std::max(1, (int)((r1 - r0) / 18));
            for (int i = 0; i < pieces; ++i) railing(h, f.at(lerpf(r0, r1, (float)i / (float)pieces), kLoft, -.10f), f.at(lerpf(r0, r1, (float)(i + 1) / (float)pieces), kLoft, -.10f), 1.0f, Rail::Iron);
        }
    }
    for (float e : { -1.0f, 1.0f }) {
        const float u = e < 0 ? hole.u0 + .5f * sw : hole.u1 - .5f * sw, top = e < 0 ? 92.0f : 64.0f, dir = e < 0 ? 1.0f : -1.0f, foot = top - dir * (.5f * sw + run);
        flight(h, h.thing(u, foot).of(NySkin::Ironwork), h.stand(u, b.y0, foot, dir > 0 ? kToBack : kToFront), sw, kLoft - b.y0, 19, .27f, 0, Vec3(.22f, .21f, .18f), kIron * 1.5f);
        const float v0 = top - .5f * sw, v1 = top + .5f * sw;
        h.s.solid(u - .5f * sw, u + .5f * sw, kLoft - .15f, kLoft, v0, v1, Surface::Metal);
        h.s.box(h.thing(u, foot).of(NySkin::Metal), u - .5f * sw, u + .5f * sw, kLoft - .15f, kLoft + .01f, v0, v1, Vec3(.22f, .21f, .18f));
        flat(h, h.thing(u, foot).of(NySkin::Ironwork), u - .5f * sw, u + .5f * sw, v0, v1, kLoft - .15f, false, kIron);
        const float x = u - e * (.5f * sw - .05f);
        railing(h, h.at(x, b.y0 + .1f, foot + dir * .2f), h.at(x, kLoft, top - dir * .5f * sw), 1.0f, Rail::Iron);
        railing(h, h.at(x, kLoft, v0), h.at(x, kLoft, v1), 1.0f, Rail::Iron);
        railing(h, h.at(u - .5f * sw, kLoft, top + dir * (.5f * sw - .05f)), h.at(u + .5f * sw, kLoft, top + dir * (.5f * sw - .05f)), 1.0f, Rail::Iron);
    }
    // Tables in two ranks, and where they would meet in the middle the issue desk.
    for (int i = 0; i < 11; ++i) for (float e : { -1.0f, 1.0f }) if (i != 5) table(h, mid + e * 6.4f, 58.4f + 4.25f * (float)i, 8.4f, true);
    const float dv = 79.65f;
    for (int w = 0; w < 4; ++w) {
        const Box3 o{ mid - 7.5f, mid + 7.5f, b.y0, 0, dv - 1.7f, dv + 1.7f };
        const Face f = h.p.wall(w, o.u0, o.u1, o.v0, o.v1);
        Face g = f; g.o.y = b.y0;
        counter(h, g, 0, f.len, 1.12f, .6f, NySkin::Wood, kOak * .95f, Vec3(.13f, .20f, .16f), w & 1 ? 2 : 10);
        if (!(w & 1)) for (int i = 0; i < 4; ++i) deskLamp(h.thing(f.o), g.at(1.9f + 3.7f * (float)i, 1.12f, -.3f), g.r, kGreenGlass);
        if (!(w & 1)) for (int i = 0; i < 9; ++i) for (int k = 0; k < 1 + i % 4; ++k) block(h.thing(f.o).of(NySkin::Plaster), g.at(1.0f + 1.5f * (float)i, 1.145f + .05f * (float)k, -.35f), g.r * .15f, kUp * .022f, g.n * .11f, k & 1 ? Vec3(.26f, .06f, .04f) : i & 1 ? Vec3(.07f, .12f, .09f) : Vec3(.30f, .22f, .11f));
    }
    SimpleMeshData& post = h.thing(mid, dv).of(NySkin::Metal);
    lathe(post, h.at(mid, b.y0, dv), { { .5f, 0 }, { .3f, .3f }, { .10f, .5f }, { .08f, 3.0f }, { .3f, 3.2f } }, kBronze, 10);
    for (int i = 0; i < 4; ++i) { const Face f = h.stand(mid, b.y0, dv, .5f * PI * (float)i); dial(post, h.thing(mid, dv).glow, f.at(0, 3.7f, .34f), f.r, f.n, .42f, kGold); }
    ball(post, h.at(mid, b.y0 + 3.7f, dv), Vec3(.40f, .42f, .40f), kBronze, 7, 12);
    for (int i = 0; i < 4; ++i) for (float e : { -1.0f, 1.0f }) pendant(h, h.at(mid + e * 6.4f, y, b.v0 + 8.2f + 13.1f * (float)i), 8.0f, 1.35f, Light::Rings, 240);
    for (float v : { 66.0f, 93.0f }) h.glowLamp(h.at(mid, 18.5f, v), 420, 30);
    h.place(NyUse::Look, mid, b.y0, dv - 2.8f, kToBack, "Issue desk");
    for (int i = 0; i < 4; ++i) h.place(NyUse::Seat, mid + (i & 1 ? 6.4f : -6.4f), b.y0, 60.5f + 17.0f * (float)(i / 2), kToBack, "Reading table");
    h.place(NyUse::Look, b.u0 + 1.1f, kLoft, 100, kToLeft, "Bound newspapers");
    h.room({ b.u0, b.u1, b.y0, b.y1 + .7f, b.v0 - .4f, b.v1 }, .30f, .55f, "Reading room");
}

// ------------------------------------------------------------- the map room ---
void mapRoom(Inside& h) {
    const Box3& b = kMaps;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.form(b.u0, 65);
    Dress d; d.wall = Vec3(.16f, .27f, .25f); d.dado = 1.0f; d.trim = kOak * 1.2f; d.crown = .5f; d.wallsDrawn = 1 | 2 | 4;
    walls(h, q, b, { { 1, kToMaps.v0, kToMaps.v1, b.y0, kToMaps.y1 } }, d);
    coffers(h, q, b, b.y1 - .02f, 3, 7, .4f, .5f, kOak, kCream * .9f, false);
    tiles(h, q.of(NySkin::Wood), b, b.y0 + .02f, .62f, {}, [](int i, int k, int, int) { return (i + k) & 1 ? kOak * .85f : kOak * .65f; });
    between(h, q, kToMaps, false, kOak);
    // Windows to the side street, where the outside has them.
    const Face f = inner(h.p, b, 3);
    const float step = 96.0f / 17.0f;
    std::vector<float> at_;
    for (int k = 0; k < 17; ++k) { const float x = along(b, 3, 20 + step * ((float)k + .5f)); if (x > 1.6f && x < f.len - 1.6f) at_.push_back(x); }
    std::sort(at_.begin(), at_.end());
    for (size_t k = 0; k < at_.size(); ++k) {
        const float x0 = k ? .5f * (at_[k - 1] + at_[k]) : 0, x1 = k + 1 < at_.size() ? .5f * (at_[k] + at_[k + 1]) : f.len;
        const Arch a{ at_[k], 1.35f, b.y0 + .8f, 11.2f, 1.35f };
        panel(q.of(NySkin::Plaster), f, x0, x1, b.y0, a.foot, 0, kOak);
        archWall(q.of(NySkin::Plaster), f, x0, x1, b.y1, a, 0, .15f, d.wall, 12);
        archRing(q.of(NySkin::Wood), f, a, .22f, 0, .08f, kOak * 1.2f, 12);
        archBars(q.of(NySkin::Bronze), f, a, 4, .95f, .03f, -.15f, -.08f, kBronze);
        if (k + 1 < at_.size()) sconce(h, f, x1, b.y0 + 2.6f, 1.0f, Light::Globe);
    }
    // Plan chests with the top sheet out, a globe as tall as a man at each end.
    for (int i = 0; i < 4; ++i) {
        const Face c = h.stand(mid - .3f, b.y0, b.v0 + 5.6f + 3.75f * (float)i, kToFront);
        NyPart& t = h.thing(c.o);
        crate(t.of(NySkin::Wood), c, -1.7f, 1.7f, 0, .98f, -.7f, .7f, kOak * .9f, kNoFoot);
        for (float e : { -1.0f, 1.0f }) { const Face g{ c.at(0, 0, e * .7f), c.r * e, c.n * e, 0 }; for (int k = 0; k < 7; ++k) for (float x : { -.84f, .84f }) { bar(t.of(NySkin::Wood), g, x - .80f, x + .80f, .10f + .122f * (float)k, .21f + .122f * (float)k, 0, .015f, kOak * 1.2f, 0); for (float z : { -.45f, .45f }) bar(t.of(NySkin::Bronze), g, x + z - .05f, x + z + .05f, .14f + .122f * (float)k, .16f + .122f * (float)k, .015f, .03f, kBrass, 0); } }
        const Vec3 land(.44f, .37f, .22f), sea(.16f, .28f, .33f);
        block(t.of(NySkin::Linen), c.at(.1f, .99f, 0), c.r * 1.2f, kUp * .006f, c.n * .5f, i & 1 ? sea : kLinen);
        for (int k = 0; k < 7; ++k) blob(t.of(NySkin::Plaster), c.at(-.9f + .3f * (float)k, .995f, -.25f + .5f * h.s.rnd()), c.r * (.14f + .1f * h.s.rnd()), kUp * .006f, c.n * (.08f + .1f * h.s.rnd()), i & 1 ? land : k % 3 ? land : sea, 2, 8);
        solidOn(h.s, c, -1.7f, 1.7f, 0, .98f, -.7f, .7f);
        pendant(h, h.at(mid - .3f, b.y1, b.v0 + 5.6f + 3.75f * (float)i), 3.6f, .45f, Light::Dish, i & 1 ? 0.0f : 160.0f);
    }
    for (float v : { b.v0 + 2.2f, b.v1 - 2.2f }) {
        const Vec3 o = h.at(mid, b.y0, v), c = o + kUp * 1.25f;
        SimpleMeshData &m = h.thing(o).of(NySkin::Plaster), &br = h.thing(o).of(NySkin::Metal);
        const size_t from = m.verts.size();
        const int rings = 12, sides = 20;                          // continents nobody has been to
        auto pt = [&](int i, int k) { const float a = PI * (float)i / (float)rings, t = TWO_PI * (float)k / (float)sides; return c + Vec3(std::sin(a) * std::sin(t), -std::cos(a), std::sin(a) * std::cos(t)) * .72f; };
        for (int i = 0; i < rings; ++i) for (int k = 0; k < sides; ++k) {
            const float n = std::sin(.9f * (float)i + v) + std::sin(.8f * (float)k + .7f * (float)i) + .5f * std::sin(1.9f * (float)k);
            const Vec3 col = n > .55f ? Vec3(.46f, .38f, .20f) : Vec3(.14f, .27f, .31f), a = pt(i, k), e = pt(i, k + 1), g = pt(i + 1, k + 1), j = pt(i + 1, k), mid_ = a + g - c * 2.0f;
            if (i == 0) tri(m, mid_, a, g, j, col); else if (i == rings - 1) tri(m, mid_, a, e, g, col); else facing(m, mid_, a, e, g, j, col);
        }
        smooth(m, from);
        lathe(br, c - kUp * .03f, { { .76f, 0 }, { .86f, 0 }, { .86f, .06f }, { .76f, .06f }, { .76f, 0 } }, kBrass, 24);
        for (int i = 0; i < 4; ++i) { const float a = .5f * PI * (float)i + .785f; const Vec3 e(std::sin(a), 0, std::cos(a)); beam(h.thing(o).of(NySkin::Varnished), o + e * .7f, c + e * .82f, .035f, kWalnut * 1.5f); }
        lathe(h.thing(o).of(NySkin::Varnished), o, { { .5f, .18f }, { .5f, .24f }, { 0, .24f } }, kWalnut * 1.5f, 16);
        h.s.solid(mid - .62f, mid + .62f, b.y0, b.y0 + 2, v - .62f, v + .62f, Surface::Wood);
    }
    const Face w = inner(h.p, b, 1);
    for (float x : { 5.0f, 16.6f }) painting(h, w, x, b.y0 + 1.6f, 4.6f, 3.0f, Picture::Chart, kOak * 1.3f);
    h.place(NyUse::Look, mid + 2.0f, b.y0, b.v0 + 2.2f, kToLeft, "The great globe");
    h.room({ b.u0, b.u1 + .4f, b.y0, b.y1, b.v0, b.v1 }, .16f, .6f, "Map room");
}
}

void libraryHalls(Site& s) {
    Inside h(s, 40, 60), lower(s, 24, 30), cards(s, 18, 30), read(s, 60, 80), shelves(s, 60, 60), maps(s, 16, 26);
    const float w = s.plan.w, mid = .5f * w;
    std::vector<Box3> doors_;
    for (int i = 0; i < 3; ++i) { const float c = mid + 8.2f * (float)(i - 1); doors_.push_back({ c - 1.7f, c + 1.7f, kPorch, 6.7f, 23, 25 }); }
    mass(s, { mid - 16.4f, mid + 16.4f, 0, 13.2f, 23.4f, 24.4f }, doors_);
    const std::vector<Box3> rooms{ kEntry, kTreasure, kCards, { kRead.u0, kRead.u1, kRead.y0, 17, kRead.v0, kRead.v1 }, kMaps, kToTreasure, kToCards, kToRead, kToMaps };
    mass(s, { 3, w - 3, 0, 17, 24.4f, 116 }, rooms);
    mass(s, { 13, w - 13, 17, 26.6f, 38, 108 }, { { kRead.u0, kRead.u1, 17, 24.8f, kRead.v0, kRead.v1 } });
    entrance(h);
    treasures(lower);
    catalogue(cards);
    readingRoom(read, shelves);
    mapRoom(maps);
}

} } // namespace pm::nya
