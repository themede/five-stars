// The Vandermeer Building: 1931, 86 floors in setbacks, limestone piers with
// steel between them, a mast meant for airships. The first thing a player sees.
// Front (u) on the avenue, 63 m; the block runs 236 m back from it.
#include "NyLandmarksA.h"
#include "NyLandmarksAKit.h"
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {

const Vec3 kSpandrel(.17f, .175f, .18f);

// One stage of the tower. `notch` cuts the corners back, which is what makes the
// long walls read as a slab standing in front of another.
struct Stage { float u0, u1, v0, v1, notch, y0, y1; int floors; };

Grid towerGrid() {
    Grid g;
    g.bay = 5.2f; g.pier = 1.5f; g.pierOut = .45f; g.sill = 1.0f; g.head = .45f; g.spanOut = -.12f; g.glassIn = .42f;
    g.panes = 2; g.mullion = .34f; g.mullionOut = .10f; g.spanCol = kSpandrel; g.lit = .32f;
    return g;
}

// Piers run past the roof and end in a fluted cap: the edge against the sky.
void crest(Site& s, const Face& f, float len, float y, const Grid& g, float high) {
    const int n = std::max(1, (int)std::lround((len - g.pier) / g.bay));
    const float step = (len - g.pier) / (float)n;
    SimpleMeshData& m = s.of(NySkin::Stone);
    for (int i = 0; i <= n; ++i) {
        const float x = (float)i * step;
        bar(m, f, x, x + g.pier, y, y + high, -.4f, g.pierOut, kLime, kNoFoot);
        bar(m, f, x + .3f, x + g.pier - .3f, y + high, y + high + .7f, -.3f, g.pierOut - .15f, kLime, kNoFoot);
        if (i < n) {
            const float a = x + g.pier, b = x + step;
            bar(m, f, a, b, y, y + .72f * high, -.4f, .06f, kLimeDark, kNoFoot);
            for (int k = 0; k < 3; ++k) {                       // three steel reeds to a bay
                const float c = a + (b - a) * ((float)k + .5f) / 3.0f;
                bar(s.fine.at(f.at(c, 0, 0)).of(NySkin::Brushed), f, c - .16f, c + .16f, y - 1.3f, y + (k == 1 ? .95f : .6f) * high, .06f, .20f, kSteel, kNoFoot);
            }
        }
    }
}

void stage(Site& s, const Stage& t, int sash) {
    Grid g = towerGrid();
    g.sash = sash;
    const float n = t.notch;
    struct Edge { Face f; int end0, end1; };
    std::vector<Edge> walls;
    for (int i = 0; i < 4; ++i) {
        const Face f = s.plan.wall(i, t.u0, t.u1, t.v0, t.v1);
        if (n <= 0) { walls.push_back({ f, 1, 1 }); continue; }
        Face mid = f.moved(n, 0); mid.len = f.len - 2 * n;
        Face a = f.moved(0, -n); a.len = n;                    // set back, at the left end
        Face b = f.moved(f.len - n, -n); b.len = n;
        walls.push_back({ mid, 1, 1 });
        walls.push_back({ a, 1, -1 });
        walls.push_back({ b, -1, 1 });
    }
    for (const Edge& e : walls) {
        windowWall(s, e.f, 0, e.f.len, t.y0, t.y1, t.floors, g, e.end0, e.end1);
        crest(s, e.f, e.f.len, t.y1, g, 1.9f);
    }
    const float y = t.y1 + .02f;
    if (n <= 0) roof(s, t.u0, t.u1, t.v0, t.v1, y, 0, kLime);
    else {
        roof(s, t.u0 + n, t.u1 - n, t.v0, t.v1, y, 0, kLime);
        roof(s, t.u0, t.u0 + n, t.v0 + n, t.v1 - n, y, 0, kLime);
        roof(s, t.u1 - n, t.u1, t.v0 + n, t.v1 - n, y, 0, kLime);
    }
    s.solid(t.u0, t.u1, t.y0, t.y1, t.v0, t.v1);
}

// Show cases let into a long wall between black pilasters, each lit from inside.
void vitrines(Site& s, const Face& f, float x0, float x1, float high) {
    const int n = std::max(1, (int)std::lround((x1 - x0) / 4.6f));
    const float step = (x1 - x0) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float a = x0 + step * (float)i + .8f, b = a + step - 1.6f;
        NyPart& p = s.fine.at(f.at(a, 0, 0));
        bar(p.of(NySkin::Stone), f, a - .8f, a - .25f, 0, high, 0, .16f, kBlack * 2.0f, kNoFoot | kNoTop);
        bar(p.of(NySkin::Bronze), f, a, b, 1.0f, 4.7f, 0, .10f, kBronze);
        panel(p.glow, f, a + .14f, b - .14f, 1.16f, 4.54f, .12f, kRoom * 1.6f);
        bar(p.of(NySkin::Bronze), f, a + .14f, b - .14f, 3.6f, 3.68f, .10f, .16f, kBronze, kNoEnds);
        for (int k = 0; k < 3; ++k) {                              // stepped plaque over it
            const float w = .5f * (b - a) - .35f * (float)k, c = .5f * (a + b);
            bar(p.of(NySkin::Brushed), f, c - w, c + w, 4.7f + .16f * (float)k, 4.86f + .16f * (float)k, 0, .14f - .03f * (float)k, kSteel * .8f, kNoFoot);
        }
    }
}

// Five floors that fill the frontage: shops, tall windows, a cornice of its own.
void base(Site& s, float u0, float u1, float v1, float y1) {
    const Plan& p = s.plan;
    const float shop = 6.2f, door0 = 20.5f, door1 = 42.5f;
    Grid g = towerGrid();
    g.bay = 5.0f; g.pierOut = .30f; g.sash = 4; g.ribs = 5; g.lit = .4f; g.sills = false;
    const Face front = p.front(u0, u1, 0), right = p.right(u1, 0, v1), left = p.left(u0, 0, v1), back = p.back(u0, u1, v1);
    windowWall(s, front, 0, door0 - u0, shop + 1.0f, y1, 4, g, 1, 0);
    windowWall(s, front, door1 - u0, front.len, shop + 1.0f, y1, 4, g, 0, 1);
    for (const Face* f : { &right, &left, &back }) windowWall(s, *f, 0, f->len, shop + 1.0f, y1, 4, g);
    shops(s, front, 1.2f, door0 - u0, shop, { "DELANCEY SHOES", "TOBACCO" }, kBronze);
    shops(s, front, door1 - u0, front.len - 1.2f, shop, { "CAFE MERIDIAN", "HATS" }, kBronze);
    shops(s, right, 1.2f, 63.0f, shop, { "FLORIST", "HARGROVE CAMERAS", "LUNCH ROOM", "STATIONER", "RECORDS", "OPTICIAN", "TAILOR" }, kBronze);
    shops(s, left, left.len - 63.0f, left.len - 1.2f, shop, { "TRAVEL", "BOOKS", "BARBER", "COSTELLO DRUGS", "JEWELER", "LUGGAGE", "CIGARS" }, kBronze);
    // Behind the shops: the side lobbies and the goods entrance.
    SimpleMeshData& stone = s.of(NySkin::Stone);
    for (int e = 0; e < 2; ++e) {
        const Face& f = e ? left : right;
        const float a = e ? 1.2f : 63.0f, b = e ? left.len - 63.0f : right.len - 1.2f, mid = .5f * (a + b);
        panel(stone, f, a, mid - 5, 0, shop, 0, kLime);
        panel(stone, f, mid + 5, b, 0, shop, 0, kLime);
        panel(stone, f, mid - 5, mid + 5, 4.6f, shop, 0, kLime);
        for (float x : { mid - 5, mid + 4.2f }) bar(stone, f, x, x + .8f, 0, shop, -.5f, .5f, kBlack, kNoTop | kNoFoot);
        bar(stone, f, mid - 4.2f, mid + 4.2f, 4.6f, shop, -.5f, .35f, kBlack);
        for (int i = 0; i < 3; ++i) openDoors(s, f, mid + 2.8f * (float)(i - 1) - 1.36f, mid + 2.8f * (float)(i - 1) + 1.36f, 0, 4.4f, -.45f, kBronze);
        bar(stone, f, mid - 4.2f, mid + 4.2f, 4.4f, 4.6f, -.5f, .2f, kBlack, 0);
        canopy(s, f, mid - 5.2f, mid + 5.2f, 4.7f, 2.4f, kBronze);
        vitrines(s, f, a, mid - 5, shop);
        vitrines(s, f, mid + 5, b, shop);
    }
    panel(stone, back, 0, back.len, 0, shop, 0, kLime);
    vitrines(s, back, 2, back.len - 2, shop);
    for (const Face* f : { &front, &right, &left }) for (float x : { 0.0f, f->len - 1.2f }) bar(stone, *f, x, x + 1.2f, 0, shop, -.3f, .12f, kGranite, kNoTop | kNoFoot | (x == 0.0f ? (unsigned)kNoLeft : (unsigned)kNoRight));
    // A steel string course with a running chevron, then the parapet.
    const std::vector<Pt> course = { { 0, 0 }, { .5f, .12f }, { .5f, .75f }, { .32f, .85f }, { .32f, 1.0f }, { 0, 1.0f } };
    moulding(stone, front, 0, door0 - u0, shop, course, kLime, 1, 0);
    moulding(stone, front, door1 - u0, front.len, shop, course, kLime, 0, 1);
    for (const Face* f : { &right, &back, &left }) moulding(stone, *f, 0, f->len, shop, course, kLime, 1, 1);
    band(stone, p, u0, u1, 0, v1, y1, { { .30f, 0 }, { .75f, .2f }, { .75f, .9f }, { .5f, 1.1f }, { .5f, 2.0f }, { 0, 2.0f } }, kLime);
    for (const Face* f : { &front, &right, &left })
        for (float x = .9f; x < f->len - .5f; x += 1.5f) {
            if (f == &front && x > door0 - u0 - 1 && x < door1 - u0 + 1) continue;
            SimpleMeshData& m = s.fine.at(f->at(x, 0, 0)).of(NySkin::Metal);
            for (float e : { -1.0f, 1.0f }) tri(m, f->n, f->at(x + e * .6f, shop + .2f, .53f), f->at(x, shop + .66f, .53f), f->at(x + e * .2f, shop + .2f, .53f), kSteel);
        }
    roof(s, u0, u1, 0, v1, y1 + 2.0f, 0, kLime);
}

// An eagle, folded wings, looking down the avenue: stacked wedges, as carved ones are.
void eagle(SimpleMeshData& m, const Face& f, float x, float y, float h, const Vec3& col) {
    bar(m, f, x - .30f * h, x + .30f * h, y - .12f * h, y, -.1f, .42f * h, col, 0);
    for (int i = 0; i < 6; ++i) {
        const float t = (float)i / 5.0f, w = h * (.13f + .10f * std::sin(PI * (.15f + .75f * t)));
        bar(m, f, x - w, x + w, y + h * .13f * (float)i, y + h * .13f * (float)(i + 1), 0, h * (.20f + .13f * std::sin(PI * (.2f + .7f * t))), col, kNoFoot);
        for (float e : { -1.0f, 1.0f }) {                        // wing feathers, longer toward the outside
            const float c = x + e * (w + h * .055f);
            bar(m, f, c - .055f * h, c + .055f * h, y + h * (.02f + .10f * (float)i), y + h * (.14f + .125f * (float)i), 0, h * (.30f - .02f * (float)i), col * 1.1f, 0);
        }
    }
    const Vec3 c = f.at(x, y + .88f * h, .20f * h);
    const size_t from = m.verts.size();
    blob(m, c, f.r * (.10f * h), Vec3(0, .11f * h, 0), f.n * (.15f * h), col, 6, 10);
    smooth(m, from);
    rod(m, c + f.n * (.12f * h), c + f.n * (.26f * h) - Vec3(0, .07f * h, 0), .045f * h, .008f * h, kGold, 6);
}

// Two black pylons, a five storey screen of steel and glass between them, the
// name over it, a sunburst at its head.
void entrance(Site& s, float cu) {
    const Face f = s.plan.front(cu - 11, cu + 11, 0);
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float mid = 11, top = 26, gate = 6.6f;                 // half width of the opening
    // The surround steps in three times, like an organ case.
    for (int i = 0; i < 3; ++i) {
        const float h = top - 1.5f * (float)i, d = .9f - .45f * (float)i, in = gate + 1.45f * (float)(2 - i), out = in + 1.45f;
        for (float e : { -1.0f, 1.0f }) {
            const float a = mid + (e < 0 ? -out : in), b = mid + (e < 0 ? -in : out);
            bar(stone, f, a, b, 0, i == 0 ? h - 4 : h - 1, -2.4f, i == 0 ? .30f : i == 1 ? .60f : d + .9f, kLime, kNoFoot);
        }
    }
    bar(stone, f, mid - gate, mid + gate, 19.6f, top - 3, -2.4f, .75f, kLime);
    bar(stone, f, mid - gate + 1.2f, mid + gate - 1.2f, top - 3, top, -2.4f, .62f, kLime, kNoFoot);
    bar(stone, f, mid - gate + 2.8f, mid + gate - 2.8f, top, top + 1.8f, -2.4f, .50f, kLime, kNoFoot);
    letters(metal, f, mid, 20.55f, 1.1f, "VANDERMEER", .82f, kSteel);
    NyPart& near_ = s.fine.at(f.at(mid, 0, 0));
    SimpleMeshData& fm = near_.of(NySkin::Metal);
    // The sunburst: rays of three lengths from a half disc.
    const Vec3 hub = f.at(mid, top - 2.7f, .66f);
    for (int i = 0; i < 19; ++i) {
        const float a = PI * ((float)i + .5f) / 19.0f, l = i % 3 == 1 ? 3.6f : i % 3 ? 2.9f : 2.2f;
        const Vec3 d = f.r * std::cos(a) + Vec3(0, std::sin(a), 0), w = cross(d, f.n) * .10f;
        if (hub.y + d.y * l > top + 1.6f) continue;
        block(fm, hub + d * (.5f * (l + .8f)), d * (.5f * (l - .8f)), w, f.n * .09f, i % 3 == 1 ? kGold : kSteel);
    }
    rod(fm, hub, hub + f.n * .25f, .8f, .7f, kGold, 24);
    // The screen, 1.6 m back in the wall.
    const Face g = f.moved(0, -1.7f);
    panel(s.body.glow, g, mid - gate, mid + gate, 5.2f, 19.6f, 0, kRoom * 2.4f);
    for (int i = 0; i <= 8; ++i) {
        const float x = mid - gate + 2 * gate * (float)i / 8.0f, w = i % 4 == 0 ? .22f : .10f;
        bar(metal, g, std::max(mid - gate, x - w), std::min(mid + gate, x + w), 5.2f, 19.6f, 0, i % 4 == 0 ? .5f : .25f, i % 4 == 0 ? kSteel : kBronze, kNoTop | kNoFoot);
    }
    for (int k = 0; k < 4; ++k) {
        const float y = 5.2f + 3.6f * (float)k;
        bar(metal, g, mid - gate, mid + gate, y, y + .5f, 0, .42f, kBronze, kNoEnds);
        for (int i = 0; i < 8; ++i) {                             // zigzag grilles in every light
            const float a = mid - gate + 2 * gate * ((float)i + .5f) / 8.0f;
            for (int q = 0; q < 3; ++q)
                for (float e : { -1.0f, 1.0f })
                    beam(fm, g.at(a + e * .72f, y + .8f + .62f * (float)q, .1f), g.at(a, y + 1.3f + .62f * (float)q, .1f), .035f, kSteel);
        }
    }
    bar(stone, g, mid - gate, mid + gate, 3.9f, 5.2f, 0, .9f, kBlack);
    letters(fm, g, mid, 4.25f, .55f, "THE VANDERMEER BUILDING", .95f, kGold);
    for (float e : { -1.0f, 1.0f }) bar(stone, g, mid + e * 3.4f - .5f, mid + e * 3.4f + .5f, 0, 3.9f, 0, .8f, kBlack, kNoTop | kNoFoot);
    for (const Pt& x : { Pt{ -gate, -3.9f }, Pt{ -2.9f, -.05f }, Pt{ .05f, 2.9f }, Pt{ 3.9f, gate } }) openDoors(s, g, mid + x.d, mid + x.y, 0, 3.9f, .1f, kBronze);
    for (float x = mid - 5.6f; x < mid + 6; x += 2.8f)
        facing(near_.glow, Vec3(0, -1, 0), g.at(x - .3f, 3.89f, .5f), g.at(x + .3f, 3.89f, .5f), g.at(x + .3f, 3.89f, .8f), g.at(x - .3f, 3.89f, .8f), kWarm * .6f);
    // A patterned floor of three stones, from the doors to the building line.
    for (int i = 0; i < 11; ++i) {
        const float x = mid - gate + 2 * gate * (float)i / 11.0f, e = x + 2 * gate / 11.0f;
        facing(near_.of(NySkin::Stone), Vec3(0, 1, 0), g.at(x, .035f, .1f), g.at(e, .035f, .1f), g.at(e, .035f, 2.0f), g.at(x, .035f, 2.0f), i % 5 == 0 ? kBlack * 2 : i & 1 ? kGranite : kLimeDark);
    }
    for (float e : { -1.0f, 1.0f }) {
        eagle(near_.of(NySkin::Stone), f, mid + e * (gate + .72f), 19.0f, 4.0f, kLime * 1.05f);
        lantern(s, f.moved(0, 1.8f), mid + e * (gate + .72f), 4.4f, 1.5f, kSteel);
        const Vec3 a = f.at(mid + e * (gate + 3.6f), 9.0f, .3f), b = a + f.n * 3.4f + Vec3(0, 3.6f, 0);
        rod(fm, a, b, .07f, .04f, kSteel, 8);                     // flags lean out over the pavement
        ball(fm, b, Vec3(.12f, .12f, .12f), kGold, 5, 8);
        for (int i = 0; i < 6; ++i) for (float q : { -1.0f, 1.0f }) {
            auto c = [&](int k, float drop) { const float t = (float)k / 6.0f; return lerp(b, a, t * .75f) - Vec3(0, .06f + drop * (1.0f + .1f * std::sin(5 * t)), 0) + f.r * (.12f * std::sin(4.0f * t + drop)); };
            facing(near_.of(NySkin::Plaster), f.r * q, c(i, 0), c(i + 1, 0), c(i + 1, 1.0f), c(i, 1.0f), Vec3(.05f, .09f, .22f));
            facing(near_.of(NySkin::Plaster), f.r * q, c(i, 1.0f), c(i + 1, 1.0f), c(i + 1, 2.0f), c(i, 2.0f), Vec3(.62f, .56f, .40f));
        }
    }
    s.lamp(g.at(mid, 3.8f, .7f), 320, 20);
}

// Above the last office floor: a deck to look from, then the mooring mast.
void mast(Site& s, float cu, float cv, float y) {
    const Plan& p = s.plan;
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const Vec3 up(0, 1, 0), c = p.at(cu, 0, cv);
    // The deck's fence, bars curving in at the top.
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, cu - 14, cu + 14, cv - 18, cv + 18);
        SimpleMeshData& m = s.fine.at(f.at(.5f * f.len, 0, 0)).of(NySkin::Metal);
        for (float x = .5f; x < f.len; x += .75f) {
            beam(m, f.at(x, y + 1.9f, -.9f), f.at(x, y + 4.0f, -.9f), .025f, kSteel);
            beam(m, f.at(x, y + 4.0f, -.9f), f.at(x, y + 4.5f, -1.4f), .025f, kSteel);
        }
        for (float h : { 2.4f, 3.9f }) bar(m, f, .9f, f.len - .9f, y + h, y + h + .06f, -.96f, -.88f, kSteel);
    }
    const float r0 = 8.5f;
    Grid g = towerGrid();
    g.bay = 3.4f; g.pier = .8f; g.pierOut = .25f; g.panes = 1; g.lit = .8f; g.spanCol = kSteel;
    // Two floors of glass; below, the middle bay to front and back is a door.
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, cu - r0, cu + r0, cv - r0, cv + r0);
        windowWall(s, f, 0, f.len, y + 4, y + 8, 1, g);
        if (i & 1) { windowWall(s, f, 0, f.len, y, y + 4, 1, g); continue; }
        windowWall(s, f, 0, 7.28f, y, y + 4, 1, g, 1, 0);
        windowWall(s, f, 9.72f, f.len, y, y + 4, 1, g, 0, 1);
        bar(metal, f, 7.28f, 9.72f, y + 2.7f, y + 4, -.4f, 0, kSteel, kNoEnds);
        openDoors(s, f, 7.28f, 9.72f, y, y + 2.7f, -.25f, kSteel);
    }
    band(stone, p, cu - r0, cu + r0, cv - r0, cv + r0, y + 8, { { .25f, 0 }, { .7f, .3f }, { .7f, 1.1f }, { 0, 1.5f } }, kLime);
    roof(s, cu - r0, cu + r0, cv - r0, cv + r0, y + 9, 0, kLime);
    // The shaft: glass between eight steel ribs, four winged buttresses.
    const float y0 = y + 9, y1 = y0 + 27, r = 4.6f;
    lathe(s.body.glow, c, { { r - .35f, y0 }, { r - .75f, y1 } }, Vec3(.13f, .11f, .07f), 24);
    for (int i = 0; i < 24; ++i) {
        const float a = TWO_PI * (float)i / 24.0f;
        const Vec3 d(std::sin(a), 0, std::cos(a));
        beam(metal, c + d * r + up * y0, c + d * (r - .4f) + up * y1, i % 3 ? .07f : .20f, kSteel);
    }
    for (int k = 1; k < 9; ++k) lathe(metal, c, { { r - .2f - .04f * (float)k, y0 + 3 * (float)k - .35f }, { r - .04f * (float)k, y0 + 3 * (float)k }, { r - .2f - .04f * (float)k, y0 + 3 * (float)k + .35f } }, kSteel * .8f, 24);
    for (int i = 0; i < 4; ++i) {
        const float a = PI * (.25f + .5f * (float)i);
        const Vec3 d(std::sin(a), 0, std::cos(a)), sd(std::cos(a), 0, -std::sin(a));
        for (int k = 0; k < 5; ++k) {                              // stepped, each step a feather
            const float out = 4.6f - .85f * (float)k, a0 = y0 + (k ? 3.0f + 3.6f * (float)k : 0.0f), a1 = y0 + 6.6f + 3.9f * (float)k;
            block(metal, c + d * (r - .5f + .5f * out) + up * (.5f * (a0 + a1)), d * (.5f * out), up * (.5f * (a1 - a0)), sd * (.62f - .07f * (float)k), kSteel * (1.0f + .06f * (float)(k & 1)));
        }
    }
    const size_t from = metal.verts.size();
    lathe(metal, c, { { r - .4f, y1 }, { r + .7f, y1 + .5f }, { r + .7f, y1 + 1.3f }, { r - .4f, y1 + 1.6f } }, kSteel, 32);
    lathe(s.body.glow, c, { { r - .7f, y1 + 1.6f }, { r - .8f, y1 + 4.0f } }, Vec3(.34f, .29f, .19f), 32);
    lathe(metal, c, { { r - .5f, y1 + 4.0f }, { r - .3f, y1 + 4.5f }, { r - .9f, y1 + 6.0f }, { r - 2.0f, y1 + 7.8f }, { r - 3.2f, y1 + 9.0f }, { 1.0f, y1 + 9.4f }, { 1.0f, y1 + 12 }, { .62f, y1 + 12.4f } }, kSteel, 32);
    smooth(metal, from);
    // The aerial: a needle in three lengths with rings, red lights up it.
    const float t = y1 + 12;
    rod(metal, c + up * t, c + up * (t + 9), .60f, .42f, kSteel, 10);
    rod(metal, c + up * (t + 9), c + up * (t + 18), .30f, .20f, kSteel, 8);
    rod(metal, c + up * (t + 18), c + up * (t + 26), .12f, .04f, kSteel, 6);
    for (float h : { 3.0f, 6.0f, 9.0f, 13.0f, 18.0f }) {
        lathe(metal, c, { { .4f, t + h - .1f }, { .95f - .025f * h, t + h }, { .4f, t + h + .1f } }, kSteel * .7f, 12);
        ball(s.body.glow, c + up * (t + h + .5f) + Vec3(.62f - .015f * h, 0, 0), Vec3(.2f, .25f, .2f), Vec3(.8f, .05f, .03f), 4, 6);
    }
}

// The rest of the block: a planted passage through from street to street, then
// the older building the tower's offices spilled into, with its goods yard.
void annex(Site& s, float v0) {
    const Plan& p = s.plan;
    const float w = p.w, court = v0 + 18, v1 = p.deep;
    SimpleMeshData& pave = s.of(NySkin::Stone);
    for (int i = 0; i < 12; ++i) for (int k = 0; k < 3; ++k) {
        const float a = w * (float)i / 12.0f, b = w * (float)(i + 1) / 12.0f, c = v0 + 6.0f * (float)k;
        facing(pave, Vec3(0, 1, 0), p.at(a, .04f, c), p.at(b, .04f, c), p.at(b, .04f, c + 6), p.at(a, .04f, c + 6), (i + k) & 1 ? kPave * 1.15f : kPave * .85f);
    }
    for (int i = 0; i < 4; ++i) {
        const float u = 7.0f + 14.0f * (float)i;
        planter(s, u, u + 7, v0 + 6.6f, v0 + 9.6f, .55f, kGranite, 9);
        for (float q : { 1.8f, 5.2f }) tree(s, p.at(u + q, .45f, v0 + 8.1f), 7.0f + s.rnd(), 1.9f, false);
        bench(s, p.at(u + 3.5f, .03f, v0 + 5.8f), p.r, Vec3(.32f, .20f, .11f), kIron, false);
        bench(s, p.at(u + 3.5f, .03f, v0 + 10.4f), -p.r, Vec3(.32f, .20f, .11f), kIron, false);
        if (i < 3) lampPost(s, p.at(u + 10.5f, 0, v0 + 8.1f), 3.9f, 1, kIron);
    }
    bollards(s, p.at(1.0f, 0, v0 + 1.5f), p.at(1.0f, 0, court - 1.5f), 7);
    bollards(s, p.at(w - 1.0f, 0, v0 + 1.5f), p.at(w - 1.0f, 0, court - 1.5f), 7);
    // Brick on a stone ground floor, fourteen floors stepping back twice.
    Grid g;
    g.bay = 3.6f; g.pier = 1.9f; g.pierOut = 0; g.panes = 1; g.sill = .95f; g.head = .55f; g.spanOut = -.02f; g.glassIn = .28f; g.lit = .28f;
    g.pierSkin = g.spanSkin = NySkin::Brick; g.pierCol = Vec3(.45f, .33f, .22f); g.spanCol = Vec3(.42f, .31f, .21f); g.sash = 8; g.sills = true;
    const float yard = 24, u0 = 0, u1 = w, shop = 5.2f, a1 = v1 - yard;
    windowBox(s, u0, u1, court, a1, shop + .8f, 34.0f, 8, g);
    band(s.of(NySkin::Stone), p, u0, u1, court, a1, shop, { { 0, 0 }, { .3f, .15f }, { .3f, .6f }, { 0, .8f } }, kLime);
    band(s.of(NySkin::Stone), p, u0, u1, court, a1, 34.0f, cornice(1.3f, .9f), kLime);
    roof(s, u0, u1, court, a1, 35.4f, 0, kLime);
    g.sash = 0;
    windowBox(s, 7, w - 7, court + 7, a1 - 6, 35.4f, 50.4f, 4, g);
    band(s.of(NySkin::Stone), p, 7, w - 7, court + 7, a1 - 6, 50.4f, cornice(1.0f, .7f), kLime);
    roof(s, 7, w - 7, court + 7, a1 - 6, 51.5f, .9f, g.pierCol, NySkin::Brick);
    roofPlant(s, 9, w - 9, court + 9, a1 - 8, 51.5f, 10, true);
    s.solid(u0, u1, 0, 35.4f, court, a1);
    s.solid(7, w - 7, 35.4f, 51.5f, court + 7, a1 - 6);
    shops(s, p.front(u0, u1, court), 0, w, shop, { "COFFEE", "GRAND COURT BOOKS", "PIANOS", "TEA ROOM", "PRINTS", "UMBRELLAS", "GROCER", "BAKERY" }, kIron);
    const Face right = p.right(u1, court, a1), left = p.left(u0, court, a1);
    const float len = right.len;
    shops(s, right, 0, len, shop, { "HARDWARE", "VALET", "NEWS", "FRAMES", "SEWING", "TOYS" }, kIron);
    shops(s, left, 0, len, shop, { "RADIO REPAIR", "KEYS", "DELICATESSEN", "FURS", "MAPS", "COINS" }, kIron);
    // The yard: a wall, gates, a dock with roller doors under a steel roof.
    const Face dock = p.back(u0, u1, a1);
    panel(s.of(NySkin::Brick), dock, 0, w, 0, shop, 0, g.pierCol);
    bar(s.of(NySkin::Granite), dock, 6, w - 6, 0, 1.1f, 0, 3.2f, kGranite, kNoFoot);
    s.solid(6, w - 6, 0, 1.1f, a1, a1 + 3.2f);
    for (int i = 0; i < 6; ++i) { Face d = dock; d.o.y = 1.1f; rollDoor(s, d, 9 + 8.0f * (float)i, 13 + 8.0f * (float)i, 3.2f); }
    SimpleMeshData& iron = s.fine.at(dock.at(.5f * w, 0, 2)).of(NySkin::Metal);
    bar(iron, dock, 5, w - 5, 5.2f, 5.45f, 0, 4.6f, Vec3(.20f, .21f, .20f));
    for (float x = 8; x < w - 6; x += 8) beam(iron, dock.at(x, 5.4f, 4.4f), dock.at(x, 8.0f, 0), .05f, kIron);
    for (float x : { 14.0f, 38.0f }) s.lamp(dock.at(x, 5.0f, 3.0f), 200, 16);
    facing(s.of(NySkin::Asphalt), Vec3(0, 1, 0), p.at(.4f, .03f, a1 + .1f), p.at(w - .4f, .03f, a1 + .1f), p.at(w - .4f, .03f, v1 - .4f), p.at(.4f, .03f, v1 - .4f), Vec3(1, 1, 1));
    SimpleMeshData& brick = s.of(NySkin::Brick);
    const Vec3 wall(.40f, .19f, .13f);
    s.box(brick, 0, w, 0, 3.2f, v1 - .4f, v1, wall);
    s.box(s.of(NySkin::Stone), -.05f, w + .05f, 3.2f, 3.35f, v1 - .45f, v1 + .05f, kLimeDark);
    s.solid(0, w, 0, 3.3f, v1 - .4f, v1);
    for (float u : { 0.0f, w - .4f }) {
        s.box(brick, u, u + .4f, 0, 3.2f, a1 + 13, v1 - .4f, wall);
        s.solid(u, u + .4f, 0, 3.2f, a1 + 13, v1 - .4f);
        s.box(brick, u - .1f, u + .5f, 0, 3.6f, a1 + 12.2f, a1 + 13, wall * .9f);
        const float hinge = u + .2f;                              // gates standing open
        SimpleMeshData& gate = s.small.at(p.at(u, 0, a1 + 12)).of(NySkin::Metal);
        const float in = u < 1 ? 1.0f : -1.0f;
        for (int i = 0; i <= 14; ++i) beam(gate, p.at(hinge + in * .28f * (float)i, .1f, a1 + 12.1f), p.at(hinge + in * .28f * (float)i, 2.8f, a1 + 12.1f), .02f, kIron);
        for (float y : { .3f, 2.5f }) beam(gate, p.at(hinge, y, a1 + 12.1f), p.at(hinge + in * 3.95f, y, a1 + 12.1f), .035f, kIron);
    }
    // What stands in it: crates, bins and an oil tank.
    NyPart& junk = s.small.at(p.at(20, 0, v1 - 4));
    for (int i = 0; i < 9; ++i) {
        const float u = 10 + 1.35f * (float)(i % 5) + .3f * s.rnd(), y = i < 5 ? .06f : 1.12f, h = .5f;
        s.box(junk.of(NySkin::Wood), u, u + 1.05f, y, y + 2 * h, v1 - 2.4f, v1 - 1.3f, Vec3(.40f, .28f, .16f) * (.8f + .4f * s.rnd()));
    }
    s.solid(10, 17, 0, 2.1f, v1 - 2.5f, v1 - 1.2f, Surface::Wood);
    for (int i = 0; i < 4; ++i) {
        const float u = 26 + 2.4f * (float)i;
        SimpleMeshData& m = s.small.at(p.at(u, 0, v1 - 3)).of(NySkin::Metal);
        s.box(m, u, u + 1.9f, .15f, 1.3f, v1 - 2.3f, v1 - 1.0f, Vec3(.06f, .13f, .08f));
        s.box(m, u - .05f, u + 1.95f, 1.3f, 1.4f, v1 - 2.4f, v1 - .95f, Vec3(.04f, .05f, .05f));
    }
    s.solid(26, 35.2f, 0, 1.4f, v1 - 2.4f, v1 - .9f, Surface::Metal);
    SimpleMeshData& oil = s.small.at(p.at(48, 0, v1 - 3)).of(NySkin::Metal);
    rod(oil, p.at(44, 1.5f, v1 - 2.4f), p.at(51, 1.5f, v1 - 2.4f), 1.1f, 1.1f, Vec3(.25f, .27f, .26f), 16);
    for (float u : { 45.5f, 49.5f }) s.box(oil, u - .2f, u + .2f, 0, .8f, v1 - 3.2f, v1 - 1.6f, kGranite);
    s.solid(44, 51, 0, 2.6f, v1 - 3.5f, v1 - 1.3f, Surface::Metal);
}
}

void spireTower(const NyBlock& b, NyDetail& out) {
    const Plan plan(b, Plan::West);
    Site s(out, plan, 0x5B1E1u);
    const float w = plan.w, cu = .5f * w;
    const float deep = 126;
    base(s, 0, w, deep, 25);
    entrance(s, cu);
    // Set back 14 m from the avenue; from the pavement the shaft stands clear.
    const Stage stages[] = {
        { cu - 25.5f, cu + 25.5f, 14, 114, 8.0f, 27, 86, 17 },
        { cu - 22.5f, cu + 22.5f, 21, 107, 7.0f, 86, 107, 6 },
        { cu - 20.5f, cu + 20.5f, 31, 97, 6.0f, 107, 222, 32 },
        { cu - 18.0f, cu + 18.0f, 38, 90, 5.0f, 222, 243, 6 },
        { cu - 14.0f, cu + 14.0f, 46, 82, 0.0f, 243, 254, 3 },
    };
    for (const Stage& t : stages) stage(s, t, t.y0 < 30 ? 6 : 0);
    mast(s, cu, 64, 254);
    // Planted terraces where the first setback leaves a roof at the front.
    for (float e : { -1.0f, 1.0f }) s.box(s.fine.at(plan.at(cu, 0, 5)).of(NySkin::Grass), cu + e * 16 - 10, cu + e * 16 + 10, 27, 27.9f, 3, 5.2f, Vec3(.8f, .8f, .8f));
    annex(s, deep);
    spireHalls(s);                                 // the rooms, and the solids of base and lounge
    out.labels.push_back({ "Vandermeer Building", plan.at(cu, 0, 60), 1 });
}

} } // namespace pm::nya
