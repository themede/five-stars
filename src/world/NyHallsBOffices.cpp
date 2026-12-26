// The working side of the court house: the clerk behind her grille, twelve chairs for
// the jury, two cells, the stair to the gallery and the judge's own room over the door.
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace justice;

namespace {
const Vec3 kPale(.62f, .59f, .50f), kGranDim(.46f, .44f, .41f), kOak2(.36f, .20f, .10f), kTileGreen(.16f, .26f, .20f), kBuff(.52f, .46f, .33f);
constexpr float kBack = kRound + .6f;

// Lining of a room, clear of the walls the hall next door has already drawn.
struct Lined { Wall north, south, west, east; };
Lined lined(Inner& s, float a0, float a1, float w0, float w1) {
    return { s.alongA(w1, kSouth), s.alongA(w0, kNorth), s.alongW(a0, kEast), s.alongW(a1, kWest) };
}
void globe(Inner& s, float a, float w, float top, float drop, float power) {
    s.pendant(s.at(a, w, top), drop, .24f, kBrass);
    s.lamp(s.at(a, w, top - drop - .5f), power, 11);
}

void clerk(Inner& s) {
    const float y = kFloor, a0 = kCourtA0, a1 = 86.4f, w0 = kBack, w1 = kInWide, top = 9.6f;
    const Lined r = lined(s, a0, a1, w0 + .012f, w1);
    const Open in{ 79.0f, y, 7.6f, 1.1f, -1 }, on{ 13.6f, y, 6.8f, .75f, -1 };
    s.tiles(NySkin::Terrazzo, a0, a1, w0 - .6f, 14.9f, y + .014f, .6f, kGranDim, kGranDim * .75f); s.boards(a0, a1, 14.9f, w1, y + .014f, .35f, kPine * .7f, true);
    s.wall(NySkin::Plaster, r.south, a0, a1, y, top, { in }, 0, kBuff); s.wall(NySkin::Plaster, r.north, a0, a1, y, top, {}, 0, kBuff); s.wall(NySkin::Plaster, r.west, w0, w1, y, top, {}, 0, kBuff);
    s.partition(NySkin::Plaster, r.east, .6f, w0, w1, y, top, { on }, kBuff, kPale);
    s.doorCase(NySkin::Wood, r.south.face(in.u), Open{ 0, y, 7.6f, 1.1f, -1 }, .2f, .1f, kOak2); s.doorCase(NySkin::Wood, r.east.face(on.u), Open{ 0, y, 6.8f, .75f, -1 }, .16f, .1f, kOak2);
    for (const Wall* w : { &r.south, &r.north }) s.strip(NySkin::Wood, *w, a0, a1, y, y + 1.2f, .03f, kTileGreen, w == &r.south ? std::vector<Open>{ in } : std::vector<Open>{}, .2f);
    s.coffers(NySkin::Plaster, a0, a1, w0, w1, top, 3, 3, .25f, .12f, kPale, kPale * .9f);
    s.solid(a0 - .6f, a0, w0, w1, y, top); s.solid(a0, 94.1f, w0, w1, top, top + .4f);
    // The counter and its brass grille, three windows in it; the flap at the end is up.
    const Face c(s.at(0, 14.9f, y), kSouth);
    s.counter(c, a0 + .05f, 84.6f, 1.1f, .6f, kOak2, kMahogany);
    Mesh& b = s.tinyAt(s.at(80, 15, y), NySkin::Metal);
    for (int i = 0; i < 4; ++i) {
        const float x0 = a0 + .15f + 2.36f * (float)i, x1 = x0 + 2.3f, m = .5f * (x0 + x1);
        for (float x : { x0, m - .42f, m + .42f, x1 }) slab(b, c, x - .03f, x + .03f, 1.1f, 2.15f, -.16f, -.10f, kBrass);
        slab(b, c, x0, x1, 2.15f, 2.24f, -.18f, -.08f, kBrass); slab(b, c, m - .42f, m + .42f, 1.62f, 1.66f, -.15f, -.11f, kBrass);
        for (float x = x0 + .13f; x < x1 - .05f; x += .13f) if (std::fabs(x - m) > .45f) slab(b, c, x - .008f, x + .008f, 1.1f, 2.15f, -.14f, -.12f, kBrass);
        const char* const over[4] = { "FILINGS", "FINES", "DEEDS", "WILLS" };
        s.sign(c.by(0, 0, -.12f), m, 2.4f, .13f, over[i], kBlack, kGilt, .03f);
        s.papers(s.at(m, 15.2f, y + 1.13f), .3f * (float)i, 3);
    }
    s.solid(c, a0, 84.6f, 1.1f, 2.24f, -.2f, -.08f, Surface::Metal);
    // Behind it: four desks, a wall of drawers, a ledger on a slope.
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = s.at(77.2f + 4.6f * (float)(i % 2), 17.6f + 2.5f * (float)(i / 2), y);
        s.desk(p, kSouth, .75f, kOak2); s.chair(p + Vec3(0, 0, .95f), kSouth, kOak2, kLeather, true);
        s.typewriter(p + Vec3(-.15f, .77f, 0), kSouth); s.papers(p + Vec3(.45f, .775f, .1f), .3f, 5); s.deskLamp(p + Vec3(-.62f, .77f, 0), kSouth, kLeatherGreen * 2.0f);
        if (i % 3 == 0) s.telephone(p + Vec3(.62f, .77f, -.15f), kNorth);
    }
    const Face back = r.north.face(80.7f, y);
    for (int i = 0; i < 12; ++i) if (i != 6) s.cabinet(back, -4.95f + .8f * (float)i, i % 4 == 1 ? 5 : 4, i % 5 == 2 ? kOak2 : kTileGreen * 1.3f);
    s.solid(back, -5.4f, 5.4f, 0, 1.5f, 0, .65f, Surface::Metal);
    s.wallClock(back, 0, 3.6f, .36f, 11.4f, kOak2); s.framed(back, -3.2f, 3.3f, .6f, .75f, 2); s.framed(back, 3.2f, 3.3f, .9f, .6f, 0);
    const Face side = r.west.face(18.8f, y);
    s.bookcase(side, -2.6f, 2.6f, 0, 2.9f, kOak2, .4f); s.solid(side, -2.6f, 2.6f, 0, 2.9f, 0, .42f, Surface::Wood);
    s.bench(s.at(82.6f, 12.65f, y), kNorth, 1.3f, kLeather);
    globe(s, 78.0f, 13.3f, top, 1.6f, 80); globe(s, 83.4f, 13.3f, top, 1.6f, 70); globe(s, 79.5f, 18.6f, top, 1.6f, 120);
    s.place(NyUse::Work, s.at(79.9f, 14.1f, y), kNorth, "Clerk of the court, filings", 1.2f, 4);
    s.room("Court House, clerk", a0, a1, w0, w1, y, top, .28f, .85f);
}

void juryRoom(Inner& s) {
    const float y = kFloor, a0 = 87.0f, a1 = 93.5f, w0 = kBack, w1 = kInWide, top = 9.6f;
    const Lined r = lined(s, a0 + .012f, a1, w0 + .012f, w1);
    const Open in{ 90.4f, y, 7.6f, .8f, -1 }, on{ 13.6f, y, 6.8f, .75f, -1 };
    const Vec3 wallCol(.34f, .36f, .33f);
    s.boards(a0, a1, w0 - .6f, w1, y + .014f, .35f, kPine * .6f, false); s.floor(NySkin::Softwood, a0 - .6f, a0, 12.85f, 14.35f, y + .014f, kOak2);
    s.wall(NySkin::Plaster, r.south, a0, a1, y, top, { in }, 0, wallCol); s.wall(NySkin::Plaster, r.north, a0, a1, y, top, {}, 0, wallCol); s.wall(NySkin::Plaster, r.west, w0, w1, y, top, { on }, 0, wallCol); s.wall(NySkin::Plaster, r.east, w0, w1, y, top, {}, 0, wallCol);
    s.solid(a1, a1 + .6f, w0, w1, y, top);
    s.ceiling(NySkin::Plaster, a0, a1, w0, w1, top, kPale); s.cornice(NySkin::Plaster, a0, a1, w0, w1, top - .35f, { { .04f, 0 }, { .2f, .2f }, { .25f, .35f } }, kPale);
    s.dado(NySkin::Wood, r.east, w0, w1, y, y + 1.3f, .9f, kOak2); s.dado(NySkin::Wood, r.north, a0, a1, y, y + 1.3f, .9f, kOak2);
    s.doorCase(NySkin::Wood, r.south.face(in.u), Open{ 0, y, 7.6f, .8f, -1 }, .16f, .1f, kOak2); s.doorCase(NySkin::Wood, r.west.face(on.u), Open{ 0, y, 6.8f, .75f, -1 }, .16f, .1f, kOak2);
    const Vec3 t = s.at(90.3f, 18.4f, y);
    s.table(t, kEast, 2.5f, .65f, .77f, kMahogany);
    for (int i = 0; i < 12; ++i) {                            // one of them has pushed his chair back
        const bool end = i >= 10; const float q = i % 2 ? 1.0f : -1.0f;
        const Vec3 at = end ? Vec3(0, 0, q * (i == 11 ? 3.4f : 2.95f)) : Vec3(q * 1.05f, 0, -2.0f + 1.0f * (float)(i / 2));
        s.chair(t + at, end ? Vec3(0, 0, -q) : Vec3(-q, 0, 0), kOak2, kLeather, end);
        if (i % 3) s.papers(t + Vec3(end ? 0 : q * .42f, .775f, end ? q * 2.1f : -2.0f + 1.0f * (float)(i / 2)), .4f * (float)i, 1 + i % 2);
    }
    for (int i = 0; i < 5; ++i) lathe(s.tinyAt(t, NySkin::Paper), t + Vec3(.2f - .1f * (float)i, .775f, -1.6f + .8f * (float)i), { { .05f, 0 }, { .055f, .1f }, { .045f, .1f }, { 0, .03f } }, i % 2 ? kPaper : Vec3(.3f, .16f, .1f), 7);
    const Face board = r.north.face(90.3f, y);                // eleven strokes and one
    slab(s.midAt(board.o, NySkin::Wood), board, -1.6f, 1.6f, 1.5f, 3.0f, 0, .07f, kOak2); panel(s.midAt(board.o, NySkin::Plaster), board, -1.5f, 1.5f, 1.6f, 2.9f, .08f, Vec3(.04f, .07f, .06f));
    text(s.tinyAt(board.o, NySkin::Paper), board, -.7f, 2.5f, .18f, "GUILTY", kPaper, .085f, .09f); text(s.tinyAt(board.o, NySkin::Paper), board, .75f, 2.5f, .18f, "NOT", kPaper, .085f, .09f);
    for (int i = 0; i < 11; ++i) { const float u = -1.25f + .1f * (float)(i % 5) + .62f * (float)(i / 5); bar(s.tinyAt(board.o, NySkin::Paper), board, u, 1.85f, u + .02f, 2.25f, .012f, .08f, .09f, kPaper); }
    bar(s.tinyAt(board.o, NySkin::Paper), board, .75f, 1.85f, .77f, 2.25f, .012f, .08f, .09f, kPaper);
    const Vec3 h = s.at(87.6f, 21.9f, y);                     // hats
    rod(s.midAt(h, NySkin::Wood), h, h + kUpY * 1.9f, .03f, .025f, kOak2, 6);
    for (int i = 0; i < 6; ++i) { const Vec3 d = turned(TWO_PI * (float)i / 6.0f), p = h + kUpY * (1.55f + .12f * (float)(i % 3)) + d * .2f; rod(s.tinyAt(h, NySkin::Wood), h + kUpY * 1.5f, p, .012f, .012f, kOak2, 4); if (i % 2) lathe(s.tinyAt(h, NySkin::Plaster), p, { { .17f, 0 }, { .11f, .02f }, { .10f, .12f }, { 0, .13f } }, i == 3 ? Vec3(.30f, .22f, .14f) : Vec3(.07f, .07f, .08f), 9); }
    s.out.solid(h + kUpY * .9f, Vec3(.2f, .9f, .2f), Surface::Wood);
    s.radiator(r.east.face(15.0f, y), 0, 0, .7f); s.framed(r.east.face(18.4f, y), 0, 2.8f, .8f, .6f, 6);
    globe(s, 90.3f, 17.0f, top, 1.9f, 80); globe(s, 90.3f, 20.0f, top, 1.9f, 80);
    s.seat(s.at(89.0f, 21.8f, y), kSouth, "The twelfth chair");
    s.room("Court House, jury room", a0, a1, w0, w1, y, top, .2f, .92f);
}

void bars(Inner& s, const Vec3& p, const Vec3& q, float h) {
    const Vec3 run = q - p, mid = (p + q) * .5f;
    const float len = length(run);
    Mesh& m = s.midAt(mid, NySkin::Metal);
    const int n = std::max(1, (int)std::lround(len / .15f));
    for (int i = 0; i <= n; ++i) { const Vec3 b = lerp(p, q, (float)i / (float)n); rod(m, b, b + kUpY * h, .016f, .016f, kIron * 1.5f, 4); }
    for (float y : { .08f, 1.1f, h - .06f }) beam(m, p + kUpY * y, q + kUpY * y, .03f, kIron * 1.5f);
}
void cells(Inner& s) {
    const float y = kFloor, a0 = 93.6f, a1 = kCellsA1, w0 = -18.0f, w1 = -kBack, top = 8.4f, front = -14.2f, c0 = 95.6f, cm = 98.3f;
    const Lined r = lined(s, a0 + .012f, a1, w0, w1 - .012f);
    const Vec3 lower = kTileGreen, upper(.42f, .44f, .38f);
    const Open court{ -13.3f, y, 6.8f, .7f, -1 }, books{ 98.6f, y, 6.8f, .7f, -1 };
    s.tiles(NySkin::Terrazzo, a0 - .6f, a1, w0, w1 + .6f, y + .014f, .8f, kGranDim * .7f, kGranDim * .62f);
    const Wall* const all[4] = { &r.north, &r.south, &r.west, &r.east };
    for (int i = 0; i < 4; ++i) {
        const bool al = i < 2; const float t0 = al ? a0 : w0, t1 = al ? a1 : w1;
        const std::vector<Open> h = i == 0 ? std::vector<Open>{ books } : i == 2 ? std::vector<Open>{ court } : std::vector<Open>{};
        s.wall(NySkin::Plaster, *all[i], t0, t1, y, top, h, 0, upper); s.strip(NySkin::Plaster, *all[i], t0, t1, y, y + 1.5f, .02f, lower, h, .12f);
    }
    s.ceiling(NySkin::Plaster, a0, a1, w0, w1, top, upper * .9f);
    s.solid(a0, a1 + .6f, w0 - .6f, w0, y, top); s.solid(a1, a1 + .6f, w0, w1, y, top); s.solid(a0, a1, w0, w1, top, top + .4f);
    for (float a : { c0, cm }) { const Wall w = s.alongW(a - .1f, kWest); s.partition(NySkin::Plaster, w, .2f, w0, front, y, top, {}, a == c0 ? upper : lower * 1.2f, upper); }
    // One gate stands open, the other does not.
    bars(s, s.at(c0 + .1f, front, y), s.at(c0 + .7f, front, y), 2.4f); bars(s, s.at(c0 + 2.0f, front, y), s.at(cm - .1f, front, y), 2.4f); bars(s, s.at(c0 + .7f, front, y), s.at(c0 + .7f, front + 1.25f, y), 2.3f);
    bars(s, s.at(cm + .1f, front, y), s.at(a1, front, y), 2.4f);
    s.solid(c0 + .1f, c0 + .7f, front - .05f, front + .05f, y, y + 2.4f, Surface::Metal); s.solid(c0 + 2.0f, cm - .1f, front - .05f, front + .05f, y, y + 2.4f, Surface::Metal); s.solid(cm + .1f, a1, front - .05f, front + .05f, y, y + 2.4f, Surface::Metal); s.solid(c0 + .65f, c0 + .75f, front, front + 1.25f, y, y + 2.4f, Surface::Metal);
    slab(s.midAt(s.at(98, front, y), NySkin::Plaster), Face(s.at(98.3f, front - .05f, y), kNorth), -2.7f, 2.6f, 2.4f, top - y, 0, .1f, upper);
    for (float x : { c0 + .1f, cm + .1f }) {                  // a plank on chains, a blanket, a bucket, days counted on the wall
        const Face f(s.at(x + 1.3f, w0 + .02f, y), kNorth);
        slab(s.midAt(f.o, NySkin::Wood), f, -.95f, .95f, .42f, .5f, 0, .7f, kPine * .7f); slab(s.tinyAt(f.o, NySkin::Plaster), f, -.9f, .3f, .5f, .56f, .03f, .68f, Vec3(.30f, .30f, .34f)); slab(s.tinyAt(f.o, NySkin::Plaster), f, .45f, .9f, .5f, .62f, .08f, .6f, kPaper * .8f);
        for (float u : { -.9f, .9f }) rod(s.tinyAt(f.o, NySkin::Ironwork), f.at(u, .5f, .68f), f.at(u, 1.5f, 0), .012f, .012f, kIron * 1.5f, 4);
        s.solid(f, -.95f, .95f, 0, .55f, 0, .7f, Surface::Wood);
        lathe(s.tinyAt(f.o, NySkin::Metal), s.at(x + .4f, w0 + 1.6f, y), { { .12f, 0 }, { .16f, .3f }, { .15f, .3f }, { 0, .06f } }, kSteelGrey, 8);
        for (int i = 0; i < 17; ++i) { const float u = -.8f + .055f * (float)i + .1f * (float)(i / 5); if (i % 5 == 4) bar(s.tinyAt(f.o, NySkin::Paper), f, u - .22f, 1.72f, u - .03f, 1.95f, .008f, 0, .004f, kPaper); else bar(s.tinyAt(f.o, NySkin::Paper), f, u, 1.7f, u, 1.97f, .008f, 0, .004f, kPaper); }
        const Open slit{ 0, 2.6f, 3.0f, .4f, -1 }; infill(s.mid.at(f.o).glow, f, slit, .012f, Vec3(.40f, .50f, .56f)); for (int i = -1; i <= 1; ++i) slab(s.tinyAt(f.o, NySkin::Ironwork), f, .2f * (float)i - .015f, .2f * (float)i + .015f, 2.6f, 3.0f, .015f, .05f, kIron); surround(s.tinyAt(f.o, NySkin::Granite), f, slit, 0, .1f, 0, .06f, kGranDim);
    }
    const Vec3 g = s.at(94.5f, -16.4f, y);
    s.desk(g, kNorth, .62f, kOak2); s.chair(g - Vec3(0, 0, .9f), kNorth, kOak2, kLeather); s.papers(g + kUpY * .775f, .2f, 3); s.telephone(g + Vec3(-.4f, .77f, 0), kSouth);
    const Face keys = r.west.face(-16.0f, y);
    slab(s.tinyAt(keys.o, NySkin::Wood), keys, -.5f, .5f, 1.5f, 2.0f, 0, .04f, kOak2); for (int i = 0; i < 6; ++i) ring(s.tinyAt(keys.o, NySkin::Bronze), keys, -.38f + .15f * (float)i, 1.72f, .035f, .05f, .05f, .06f, kBrass, 8);
    s.sign(r.south.face(94.6f, y), 0, 2.2f, .14f, "NO TALKING", kBlack, kPaper);
    globe(s, 94.8f, -14.4f, top, .7f, 60); globe(s, 98.4f, -13.1f, top, .7f, 60); s.lamp(s.at(96.9f, -16.0f, top - .5f), 30, 6); s.pendant(s.at(96.9f, -16.0f, top), .25f, .12f, kIron);
    s.seat(s.at(96.6f, -16.7f, y), kNorth, "The bunk in the open cell");
    s.look(s.at(99.6f, -13.6f, y), kSouth, "Seventeen days, by the wall");
    s.room("Court House, cells", a0, a1, w0, w1, y, top, .1f, .95f);
}
} // namespace

void courtOffices(Inner& s) { clerk(s); juryRoom(s); cells(s); }

void courtUpstairs(Inner& s) {
    const float y = kFloor, g = kGallery, a0 = kInWest, a1 = 71.9f, top = 16.6f;
    // ---- two flights in a tall well, north of the vestibule
    {
        const float w0 = 9.3f, w1 = 14.5f, m = 11.9f, x0 = 63.5f, x1 = 69.5f, half = .5f * (y + g), rise = (g - y) / 40.0f;
        const Vec3 wallCol(.54f, .51f, .42f), stone = kGranDim * 1.05f;
        const Lined r = lined(s, a0, a1 - .012f, w0 + .012f, w1);
        const float win = 2 * kDoorPitch;
        s.wall(NySkin::Plaster, r.west, w0, w1, y, top, { { win, 13.0f, 15.8f, 1.05f, -1 } }, .6f, wallCol);
        s.wall(NySkin::Plaster, r.north, a0, a1, y, top, {}, 0, wallCol);
        s.wall(NySkin::Plaster, r.south, a0, a1, y, top, { { 70.4f, y, 7.1f, .8f, -1 } }, 0, wallCol);
        s.wall(NySkin::Plaster, r.east, w0, w1, y, top, { { 10.45f, g, 13.3f, .75f, -1 } }, 0, wallCol);
        s.ceiling(NySkin::Plaster, a0, a1, w0, w1, top, kPale); s.solid(a0, a1, w0 - .6f, w1, top, 17.0f);
        s.tiles(NySkin::Terrazzo, x1 - .2f, a1, w0 - .6f, w1, y + .014f, .7f, kGranDim, kGranDim * .8f);
        s.flight(s.at(x1, .5f * (w0 + m), y), kWest, .5f * (m - w0) - .02f, 20, rise, .3f, stone, NySkin::Stone);
        s.tiles(NySkin::Terrazzo, a0, x0, w0, w1, half + .012f, .7f, kGranDim, kGranDim * .8f); s.solid(a0, x0, w0, w1, y, half);
        s.flight(s.at(x0, .5f * (m + w1), half), kEast, .5f * (w1 - m) - .02f, 20, rise, .3f, stone, NySkin::Stone);
        s.solid(x0, x1, m, w1, y, half);
        panel(s.fineAt(s.at(x1, 13, y), NySkin::Stone), Face(s.at(x1, 0), kEast), m, w1, y, g - .3f, 0, stone * .9f);
        panel(s.fineAt(s.at(66, m, y), NySkin::Stone), Face(s.at(0, m + .02f), kSouth), x0, x1, y, half, 0, stone * .9f);
        s.tiles(NySkin::Terrazzo, x1, a1 + .6f, w0, w1, g + .012f, .7f, kGranDim, kGranDim * .8f); s.ceiling(NySkin::Plaster, x1, a1, w0, w1, g - .3f, kPale * .9f); s.solid(x1, a1, w0, w1, g - .3f, g);
        panel(s.fineAt(s.at(x1, 10, g), NySkin::Stone), Face(s.at(x1, 0), kWest), -m, -w0, g - .3f, g, 0, stone);
        s.rail(s.at(x1, m, y + .1f), s.at(x0, m, half), 1.0f, Inner::Rail::Brass, false); s.rail(s.at(x0, m, half + .1f), s.at(x1, m, g), 1.0f, Inner::Rail::Brass, false);
        s.rail(s.at(x1 + .08f, w0 + .05f, g), s.at(x1 + .08f, m, g), 1.0f, Inner::Rail::Brass, true);
        s.solid(x0, x1, m - .05f, m + .05f, half, g + 1.0f, Surface::Metal);
        for (int i = 0; i < 4; ++i) s.framed(r.north.face(61.6f + 2.7f * (float)i), 0, i == 0 ? 10.4f : 9.8f + 1.3f * (float)i, .55f, .72f, 2, kWalnut * 1.5f);
        s.sconce(r.west.face(10.5f, half), 0, 2.2f, kBrass, true); s.lamp(s.at(61.6f, 11.6f, half + 2.7f), 100, 11);
        s.pendant(s.at(70.7f, 11.0f, top), 2.0f, .26f, kBrass); s.lamp(s.at(70.7f, 11.0f, 13.9f), 80, 10); s.lamp(s.at(70.7f, 10.8f, 7.6f), 45, 8);
        s.room("Court House, stair", a0, a1, w0, w1, y, top, .28f, .75f);
    }
    // ---- the judge's room, with three windows on the square
    const float w = 8.7f;
    const Vec3 paper(.30f, .13f, .10f);
    const Lined r = lined(s, a0, a1 - .012f, -w, w);
    std::vector<Open> windows;
    for (int i = -1; i <= 1; ++i) windows.push_back({ kDoorPitch * (float)i, 13.0f, 15.8f, 1.05f, -1 });
    s.boards(a0, a1, -w, w, g + .014f, .35f, kWalnut * 1.5f, false); s.floor(NySkin::Granite, a1, a1 + .6f, -.9f, .9f, g + .014f, kGranDim);
    s.wall(NySkin::Plaster, r.west, -w, w, g, top, windows, .6f, paper);
    for (const Open& o : windows) {
        Open n = o; n.u = 0; const Face f = r.west.face(o.u); surround(s.midAt(f.at(0, 14), NySkin::Varnished), f, n, 0, .16f, 0, .08f, kWalnut * 1.4f);
        for (float q : { -1.0f, 1.0f }) for (int k = 0; k < 4; ++k) { const float u = q * (1.12f + .13f * (float)k); slab(s.tinyAt(f.at(0, 14), NySkin::Plaster), f, u - .06f, u + .06f, g + .1f, 16.1f, .09f, .15f + .05f * (float)(k % 2), Vec3(.10f, .22f, .16f)); }
        rod(s.tinyAt(f.at(0, 14), NySkin::Bronze), f.at(-1.75f, 16.15f, .16f), f.at(1.75f, 16.15f, .16f), .025f, .025f, kBrass, 6);
    }
    const Open door{ 0, g, 13.5f, .9f, -1 };
    s.wall(NySkin::Plaster, r.east, -w, w, g, top, { door }, 0, paper); s.wall(NySkin::Plaster, r.north, a0, a1, g, top, {}, 0, paper); s.wall(NySkin::Plaster, r.south, a0, a1, g, top, {}, 0, paper);
    s.solid(a0, a1, w, w + .6f, g, top); s.solid(a0, a1, -w, w, top, 17.0f);
    s.doorCase(NySkin::Varnished, r.east.face(0), door, .2f, .1f, kWalnut * 1.4f);
    s.coffers(NySkin::Varnished, a0, a1, -w, w, top, 3, 5, .25f, .12f, kWalnut * 1.4f, kPale); s.cornice(NySkin::Varnished, a0, a1, -w, w, top - .45f, { { .04f, 0 }, { .2f, .25f }, { .28f, .45f } }, kWalnut * 1.4f);
    for (const Wall* k : { &r.north, &r.south, &r.east }) s.dado(NySkin::Varnished, *k, k == &r.east ? -w : a0, k == &r.east ? w : a1, g, g + 1.1f, 1.0f, kWalnut * 1.4f, k == &r.east ? std::vector<Open>{ door } : std::vector<Open>{});
    s.carpet(62.2f, 69.8f, -4.6f, 4.6f, g + .03f, Vec3(.10f, .12f, .24f), kGilt * .7f);
    const Vec3 d = s.at(63.6f, 0, g);
    s.desk(d, kEast, 1.3f, kMahogany); s.chair(d - Vec3(1.1f, 0, 0), kEast, kMahogany, kLeather, true); for (float q : { -.8f, .8f }) s.chair(d + Vec3(1.7f, 0, q), kWest, kMahogany, kLeatherGreen, true);
    s.deskLamp(d + Vec3(0, .77f, .95f), kEast, kLeatherGreen * 2.0f); s.papers(d + Vec3(0, .775f, 0), .1f, 6); s.books(d + Vec3(.05f, .77f, -.85f), kEast, 5); s.telephone(d + Vec3(-.1f, .77f, .55f), kWest);
    for (const Wall* k : { &r.north, &r.south }) { const Face f = k->face(67.4f, g); s.bookcase(f, -3.0f, 3.0f, 0, 3.6f, kWalnut * 1.5f); s.solid(f, -3.0f, 3.0f, 0, 3.6f, 0, .36f, Surface::Wood); }
    s.sofa(s.at(69.6f, 5.2f, g), kWest, 1.1f, kLeather); s.roundTable(s.at(67.9f, 5.2f, g), .42f, kMahogany); lathe(s.tinyAt(s.at(67.9f, 5.2f, g), NySkin::Metal), s.at(67.9f, 5.2f, g + .77f), { { .06f, 0 }, { .1f, .06f }, { .04f, .2f }, { .05f, .27f }, { 0, .25f } }, Vec3(.40f, .20f, .06f), 8);
    s.framed(r.east.face(-5.0f, g), 0, 2.9f, 1.5f, 1.0f, 0); s.framed(r.east.face(5.2f, g), 0, 2.9f, 1.3f, .9f, 9);
    const Vec3 robe = s.at(70.9f, -7.6f, g);                 // where the robe hangs when he is only a man
    rod(s.midAt(robe, NySkin::Wood), robe, robe + kUpY * 1.85f, .03f, .03f, kWalnut * 1.4f, 6); lathe(s.midAt(robe, NySkin::Plaster), robe, { { .3f, .25f }, { .26f, .9f }, { .24f, 1.35f }, { .06f, 1.62f } }, kBlack, 9); s.out.solid(robe + kUpY * .9f, Vec3(.3f, .9f, .3f), Surface::Wood);
    for (float q : { -4.4f, 4.4f }) { s.chandelier(s.at(66, q, top - .25f), 1.3f, .7f, 6, kBrass, false); s.lamp(s.at(66, q, 14.4f), 110, 11); }
    s.seat(s.at(68.7f, 5.2f, g), kEast, "The judge's sofa"); s.look(s.at(61.1f, kDoorPitch, g), kWest, "The square, and Justice with her back turned");
    s.room("Court House, chambers", a0, a1, -w, w, g, top, .3f, .88f);
}

} // namespace nyb
} // namespace pm
