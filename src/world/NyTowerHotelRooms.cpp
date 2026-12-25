// NyTowerHotelRooms.cpp - where the guests of the Aldergate sleep: rooms, suites, the
// floor of those who never leave, the floor hired by the hat trade, the one being
// painted, and the one under the roof that is a single apartment. The furniture both
// hotels use is here as well; see NyTowerHotel.h.
#include "NyTowerHotel.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

// ------------------------------------------------------------------- units ---
int Unit::room(float x0, float x1, float d0, float d1, const RoomLook& l, const char* name) const {
    const float p = std::min(A(x0), A(x1)), q = std::max(A(x0), A(x1)), e = std::min(D(d0), D(d1)), f = std::max(D(d0), D(d1));
    return sun & 1 ? k->room(e, f, p, q, l, name) : k->room(p, q, e, f, l, name);
}
Unit unitOf(Storey& k, const Ring& r, const Bay& bay, bool mirrored) {
    Unit u;
    u.k = &k; u.sun = bay.wall; u.way = across(bay.wall); u.a = bay.a; u.b = bay.b;
    float lo = r.u0, hi = r.u1;                              // the stretch of corridor before it
    switch (bay.wall) {
    case 0:  u.in = r.v0 - kPart; u.deep = u.in - k.V0; u.s = -1; break;
    case 2:  u.in = r.v1 + kPart; u.deep = k.V1 - u.in; u.s = 1; break;
    case 1:  u.in = r.u1 + kPart; u.deep = k.U1 - u.in; u.s = 1; break;
    default: u.in = r.u0 - kPart; u.deep = u.in - k.U0; u.s = -1; break;
    }
    if (bay.wall & 1) {
        u.a = std::fabs(bay.a - r.v0) < 1.3f ? r.v0 : std::max(bay.a, r.v0);
        u.b = std::fabs(bay.b - r.v1) < 1.3f ? r.v1 : std::min(bay.b, r.v1);
        lo = r.v0; hi = r.v1;
        if (r.ends < 0) {                                    // only the ends of two corridors reach it
            if (bay.a < r.v0 + kHall - 1.2f) hi = lo + kHall; else lo = hi - kHall;
        }
    }
    lo = std::max(lo, u.a); hi = std::min(hi, u.b);
    const bool plain = lo < u.a + .1f && hi > u.a + 1.4f, other = hi > u.b - .1f && lo < u.b - 1.4f;
    u.flip = mirrored ? other : !plain && other;
    const int low = bay.wall & 1 ? 0 : 3, high = bay.wall & 1 ? 2 : 1;
    u.hither = u.flip ? high : low; u.yonder = u.flip ? low : high;
    if (!plain && !other) u.gate = .5f * (lo + hi) - u.a;
    return u;
}
std::vector<Bay> byPanes(const Storey& k, int s, float from, float to, const std::vector<int>& panes) {
    const float pitch = k.t.bodies[(size_t)std::max(k.plan.body, 0)].pitch[s], lo = s & 1 ? k.V0 : k.U0, hi = s & 1 ? k.V1 : k.U1;
    const float end = to >= hi - .3f ? hi : k.pier(s, to);
    // What is left at the end is a room only if it is as wide as the narrowest asked for.
    const float least = pitch * ((float)*std::min_element(panes.begin(), panes.end()) - .4f);
    std::vector<Bay> all;
    float at = from <= lo + .3f ? lo : k.pier(s, from);
    for (size_t i = 0; at < end - .5f * pitch && i < 40; ++i) {
        const float want = at + pitch * (float)panes[i % panes.size()];
        float cut = want > end - least ? end : k.pier(s, want);
        Bay b{};
        b.wall = s; b.first = -1;
        b.a = at + (at > lo + .01f ? .5f * kPart : 0); b.b = cut - (cut < hi - .01f ? .5f * kPart : 0);
        all.push_back(b);
        at = cut;
    }
    return all;
}

Vec3 planAt(const Unit& u, float x, float d) { return u.sun & 1 ? Vec3(u.D(d), 0, u.A(x)) : Vec3(u.A(x), 0, u.D(d)); }
void rugIn(const Unit& u, float x0, float x1, float d0, float d1, const Vec3& field, const Vec3& border) {
    const Vec3 a = planAt(u, x0, d0), b = planAt(u, x1, d1);
    rug(u.k->w, std::min(a.x, b.x), std::max(a.x, b.x), std::min(a.z, b.z), std::max(a.z, b.z), u.k->y, field, border);
}

// --------------------------------------------------------------- furniture ---
void nightTable(Storey& k, const Face& f, float x, const Vec3& wood, const Vec3& shade, bool telephone, bool solid) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Wood), &p = q.of(K::Plaster);
    bar(m, f, x - .22f, x + .22f, .06f, .56f, .02f, .42f, wood, 0);
    bar(m, f, x - .19f, x + .19f, .34f, .51f, .42f, .435f, wood * 1.2f, 0);
    bar(q.of(K::Metal), f, x - .04f, x + .04f, .42f, .44f, .435f, .455f, kBrass, 0);
    if (solid) k.solid(f, x - .22f, x + .22f, 0, .56f, 0, .42f);
    lathe(p, f.at(x - .06f, .56f, .17f), { { .06f, 0 }, { .08f, .09f }, { .025f, .20f }, { .02f, .27f } }, shade, 9);
    lathe(q.glow, f.at(x - .06f, .56f, .17f), { { .14f, .25f }, { .09f, .44f } }, Vec3(.95f, .74f, .46f), 10);
    if (!telephone) return;
    const Vec3 o = f.at(x + .11f, .56f, .28f);
    block(p, o + kUp * .035f, f.r * .075f, kUp * .035f, f.n * .08f, kBlack);
    for (float e : { -.075f, .075f }) ball(p, o + f.r * e + kUp * .095f, Vec3(.032f, .028f, .032f), kBlack, 3, 6);
    rod(p, o - f.r * .075f + kUp * .10f, o + f.r * .075f + kUp * .10f, .015f, .015f, kBlack, 5);
}
void armchair(Storey& k, const Face& f, const Vec3& col, bool solid) {
    chair(k.part(f), f, Seat::Club, col);
    if (solid) k.solid(f, -.40f, .40f, 0, .45f, -.42f, .36f);
}
void teaTable(Storey& k, const Face& f, float r, const Vec3& top, bool cloth, bool solid) {
    roundTable(k.part(f), f.o, r, top, cloth);
    if (solid) k.solid(f, -.75f * r, .75f * r, 0, .75f, -.75f * r, .75f * r);
}
void wardrobe(Storey& k, const Face& f, float x0, float x1, const Vec3& wood, bool open, uint32_t seed) {
    if (x0 > x1) std::swap(x0, x1);
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh &m = q.of(K::Wood), &c = q.of(K::Plaster);
    const float deep = .55f, high = 2.10f, mid = .5f * (x0 + x1);
    for (float x : { x0, x1 - .03f }) bar(m, f, x, x + .03f, 0, high, .02f, deep, wood, kNoFoot);
    bar(m, f, x0 - .03f, x1 + .03f, high, high + .07f, 0, deep + .05f, wood * 1.15f, 0);
    bar(m, f, x0, x1, .05f, .10f, .02f, deep, wood, 0);
    panel(m, f, x0, x1, .1f, high, .025f, wood * .5f);
    // One door is always shut; what hangs behind the other shows when it stands open.
    auto leaf = [&](float a, float b) {
        bar(m, f, a + .005f, b - .005f, .11f, high - .01f, deep - .02f, deep + .012f, wood * 1.08f, 0);
        bar(m, f, a + .07f, b - .07f, .22f, .95f, deep + .012f, deep + .024f, wood * 1.25f, 0);
        bar(m, f, a + .07f, b - .07f, 1.05f, high - .12f, deep + .012f, deep + .024f, wood * 1.25f, 0);
    };
    leaf(x0, mid);
    if (!open) leaf(mid, x1);
    else {
        Dice g(seed);
        static const Vec3 cloth[6] = { { .10f, .12f, .20f }, { .34f, .08f, .08f }, { .50f, .44f, .32f }, { .06f, .06f, .07f }, { .20f, .28f, .20f }, { .56f, .52f, .46f } };
        rod(q.of(K::Metal), f.at(mid, 1.86f, .28f), f.at(x1 - .03f, 1.86f, .28f), .012f, .012f, kBrass, 5);
        for (float x = mid + .07f; x < x1 - .08f; x += .09f) crate(c, f, x - .028f, x + .028f, 1.80f - g.in(.75f, 1.35f), 1.80f, .10f, .47f, g.of(cloth), 0);
        const Vec3 h = f.at(x1 - .015f, 0, deep);                                     // swung flat against its own side
        block(m, h + f.n * (.5f * (x1 - mid)) + kUp * (.5f * high + .05f), f.n * (.5f * (x1 - mid) - .01f), kUp * (.5f * high - .06f), f.r * .012f, wood * 1.08f);
    }
    for (float x : { mid - .05f, mid + .05f }) if (!open || x < mid) ball(q.of(K::Metal), f.at(x, 1.0f, deep + .03f), Vec3(.018f, .018f, .018f), kBrass, 3, 6);
    k.solid(f, x0, x1, 0, high, 0, deep);
}
void dresser(Storey& k, const Face& f, float x, float wide, const Vec3& wood, bool mirror) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Wood), &b = q.of(K::Metal);
    const float a = .5f * wide;
    bar(m, f, x - a, x + a, .08f, .80f, .02f, .46f, wood, 0);
    bar(m, f, x - a - .02f, x + a + .02f, .80f, .83f, 0, .49f, wood * 1.15f, 0);
    for (float e : { x - a + .03f, x + a - .09f }) bar(m, f, e, e + .06f, 0, .08f, .04f, .44f, wood * .8f, kNoTop);
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 2; ++c) {
        const float p = x - a + .03f + (float)c * (a - .015f), w = a - .045f, y0 = .11f + .23f * (float)r;
        bar(m, f, p, p + w, y0, y0 + .21f, .46f, .475f, wood * 1.22f, 0);
        bar(b, f, p + .5f * w - .06f, p + .5f * w + .06f, y0 + .10f, y0 + .12f, .475f, .50f, kBrass, 0);
    }
    if (mirror) mirrorOn(k.w, f, x - .8f * a, x + .8f * a, 1.02f, 1.86f, wood * 1.2f);
    lathe(q.of(K::Plaster), f.at(x - .6f * a, .83f, .2f), { { .05f, 0 }, { .07f, .10f }, { .03f, .19f }, { .045f, .23f } }, kTileWhite, 9);
    bar(q.of(K::Plaster), f, x + .2f * a, x + .2f * a + .26f, .83f, .85f, .10f, .28f, kLinen, 0);
    k.solid(f, x - a, x + a, 0, .83f, 0, .48f);
}
void writingDesk(Storey& k, const Face& f, float x, const Vec3& wood, const char* who, float from, float to) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Wood);
    bar(m, f, x - .58f, x + .58f, .70f, .76f, .02f, .58f, wood * 1.1f, 0);
    bar(m, f, x - .54f, x + .54f, .60f, .70f, .05f, .54f, wood, kNoTop);
    for (float e : { -.52f, .52f }) for (float d : { .08f, .52f }) beam(m, f.at(x + e, 0, d), f.at(x + e, .60f, d), .022f, wood * .8f);
    crate(q.of(K::Plaster), f, x - .22f, x + .22f, .76f, .766f, .16f, .48f, kBottle, 0);
    papers(q.of(K::Plaster), f, x + .05f, .767f, .32f, 2, (uint32_t)(x * 91.0f) + 7u);
    deskLamp(q, f.at(x - .38f, .76f, .20f), f.r, kBottle * 1.6f);
    k.solid(f, x - .58f, x + .58f, 0, .76f, 0, .58f);
    const Face c = turnedBack(shifted(f, x, .80f));
    chair(k.part(c), c, Seat::Slat, wood);
    TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitRead, TowerUse::Home, who);
    s.table = .76f; s.tableAt = .25f; s.from = from; s.to = to;
}
void suitcase(Storey& k, const Face& f, float x, float d, const Vec3& col, bool open, float up) {
    NyPart& q = k.part(shifted(f, x, d));
    Mesh &m = q.of(K::Plaster), &b = q.of(K::Metal);
    if (!open) {                                             // stands on its long side
        crate(m, f, x - .32f, x + .32f, up + .01f, up + .44f, d - .10f, d + .10f, col, 0);
        for (float e : { -.20f, .20f }) crate(m, f, x + e - .02f, x + e + .02f, up + .005f, up + .446f, d - .106f, d + .106f, col * .5f, 0);
        rod(b, f.at(x - .06f, up + .48f, d), f.at(x + .06f, up + .48f, d), .012f, .012f, kBrass, 5);
        return;
    }
    crate(m, f, x - .32f, x + .32f, up, up + .13f, d - .22f, d + .22f, col, kNoFoot);
    crate(m, f, x - .29f, x + .29f, up + .13f, up + .16f, d - .19f, d + .19f, kLinen, kNoFoot);
    for (int i = 0; i < 3; ++i) crate(m, f, x - .26f + .18f * (float)i, x - .10f + .18f * (float)i, up + .16f, up + .19f + .02f * (float)(i % 2), d - .16f, d + .14f, i == 1 ? kNavy * 3.0f : kRed * .6f, kNoFoot);
    block(m, f.at(x, up + .33f, d - .27f), f.r * .32f, kUp * .21f - f.n * .05f, f.n * .05f, col * .9f);
}
void radiator(Storey& k, const Face& f, float x, float wide, const Vec3& col) {
    Mesh& m = k.part(shifted(f, x)).of(K::Metal);
    const int n = std::max(3, (int)(wide / .085f));
    for (int i = 0; i < n; ++i) {
        const float c = x - .5f * wide + wide * ((float)i + .5f) / (float)n;
        bar(m, f, c - .028f, c + .028f, .10f, .72f, .06f, .20f, col * (i & 1 ? 1.0f : .93f), 0);
    }
    for (float y : { .16f, .64f }) rod(m, f.at(x - .5f * wide, y, .13f), f.at(x + .5f * wide, y, .13f), .022f, .022f, col, 6);
    rod(m, f.at(x + .5f * wide + .05f, 0, .13f), f.at(x + .5f * wide + .05f, .18f, .13f), .018f, .018f, col * .8f, 6);
    ball(m, f.at(x + .5f * wide + .05f, .22f, .13f), Vec3(.035f, .03f, .035f), kRed * .7f, 4, 7);
    k.solid(f, x - .5f * wide, x + .5f * wide, 0, .72f, 0, .21f, Surface::Metal);
}
void tray(Storey& k, const Face& f, float x, float d) {
    NyPart& q = k.part(shifted(f, x, d));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(m, f, x - .27f, x + .27f, .012f, .03f, d - .18f, d + .18f, kSteel, 0);
    lathe(m, f.at(x - .10f, .03f, d), { { .13f, 0 }, { .125f, .05f }, { .07f, .11f }, { .015f, .125f }, { .02f, .15f }, { 0, .155f } }, kChrome, 12);
    plateAt(p, f.at(x + .16f, .03f, d - .05f), .09f, Vec3(.46f, .26f, .10f));
    glassAt(m, f.at(x + .12f, .03f, d + .11f), .12f, Vec3(.36f, .06f, .05f));
    block(p, f.at(x + .21f, .045f, d + .08f), f.r * .05f + f.n * .02f, kUp * .014f, f.n * .04f, kLinen);
}
void shoesOut(Storey& k, const Face& f, float x, float d) {
    Mesh& m = k.part(shifted(f, x, d)).of(K::Plaster);
    for (float e : { -.06f, .06f }) {
        const size_t from = m.verts.size();
        crate(m, f, x + e - .04f, x + e + .04f, .01f, .06f, d - .13f, d + .14f, kLeather * .6f, 0);
        crate(m, f, x + e - .035f, x + e + .035f, .06f, .11f, d - .13f, d + .0f, kLeather * .7f, 0);
        smooth(m, from, .2f);
    }
}
void linenCart(Storey& k, const Face& f, const Vec3& bag) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (float x : { -.52f, .52f }) for (float d : { -.22f, .22f }) {
        rod(m, f.at(x, .10f, d), f.at(x, 1.02f, d), .013f, .013f, kSteel, 5);
        ball(m, f.at(x, .055f, d), Vec3(.045f, .055f, .045f), kBlack, 3, 6);
    }
    for (float y : { .16f, .56f, .98f }) crate(m, f, -.54f, .54f, y, y + .02f, -.24f, .24f, kSteel * .8f, 0);
    for (int s = 0; s < 2; ++s) for (int i = 0; i < 3; ++i) {
        const float x = -.42f + .29f * (float)i, y = .18f + .40f * (float)s;
        crate(p, f, x, x + .24f, y, y + .10f + .05f * (float)((i + s) % 4), -.20f, .20f, (i + s) % 3 ? kLinen : kMint * 1.2f, kNoFoot);
    }
    for (int i = 0; i < 5; ++i) lathe(p, f.at(-.40f + .16f * (float)i, 1.0f, .06f * (float)(i % 2 ? 1 : -1)), { { .04f, 0 }, { .04f, .11f }, { .015f, .15f }, { 0, .17f } }, i & 1 ? Vec3(.10f, .30f, .42f) : kRed * .8f, 7);
    const size_t from = p.verts.size();                      // the sack for what comes off the beds
    crate(p, f, .55f, .84f, .24f, 1.0f, -.22f, .22f, bag, 0);
    smooth(p, from, .1f);
    k.solid(f, -.54f, .84f, 0, 1.05f, -.24f, .24f, Surface::ThinMetal);
}
void keyRack(Storey& k, const Face& f, float x0, float x1, float y0, int rows, const Vec3& wood) {
    const int cols = std::max(4, (int)((x1 - x0) / .19f));
    const float w = (x1 - x0) / (float)cols, h = .19f, y1 = y0 + h * (float)rows;
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh &m = q.of(K::Wood), &b = q.of(K::Metal), &p = q.of(K::Plaster);
    panel(m, f, x0, x1, y0, y1, .012f, wood * .45f);
    for (int i = 0; i <= cols; ++i) bar(m, f, x0 + w * (float)i - .006f, x0 + w * (float)i + .006f, y0, y1, 0, .16f, wood, 0);
    for (int i = 0; i <= rows; ++i) bar(m, f, x0 - .02f, x1 + .02f, y0 + h * (float)i - .006f, y0 + h * (float)i + .006f, 0, .17f, wood * 1.1f, 0);
    for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) {
        const float x = x0 + w * ((float)c + .5f), y = y0 + h * (float)r;
        const int what = k.g.n(5);
        if (what < 3) {                                      // the key on its brass pear
            bar(b, f, x - .007f, x + .007f, y + .06f, y + .14f, .165f, .172f, kSteel, 0);
            lathe(b, f.at(x, y + .015f, .175f), { { 0, 0 }, { .018f, .015f }, { .012f, .04f }, { 0, .05f } }, kBrass, 6);
        }
        if (what == 1 || what == 4) block(p, f.at(x + .02f, y + .075f, .09f), f.r * .012f + kUp * .02f, kUp * .055f, f.n * .06f, kPaper);
    }
}
void coinPhone(Storey& k, const Face& f, float x, const char* order, int id) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Metal), &w = q.of(K::Wood);
    for (float e : { -.36f, .34f }) bar(w, f, x + e, x + e + .02f, .85f, 2.05f, 0, .42f, kWalnut * 1.4f, 0);
    bar(w, f, x - .36f, x + .36f, 2.05f, 2.09f, 0, .44f, kWalnut * 1.4f, 0);
    bar(w, f, x - .34f, x + .34f, .92f, .95f, 0, .32f, kWalnut * 1.4f, 0);
    bar(m, f, x - .13f, x + .13f, 1.15f, 1.68f, .02f, .17f, kBlack * 1.5f, 0);
    lathe(m, f.at(x, 1.28f, .19f), { { 0, 0 }, { .06f, .0f }, { .06f, .012f }, { 0, .012f } }, kChrome, 9);
    for (float e : { -.07f, 0.0f, .07f }) bar(m, f, x + e - .02f, x + e + .02f, 1.62f, 1.64f, .17f, .18f, kChrome, 0);
    rod(m, f.at(x - .19f, 1.22f, .12f), f.at(x - .19f, 1.44f, .12f), .018f, .018f, kBlack, 6);
    for (float y : { 1.22f, 1.44f }) ball(m, f.at(x - .19f, y, .14f), Vec3(.032f, .035f, .032f), kBlack, 4, 7);
    bar(q.of(K::Plaster), f, x - .12f, x + .16f, .95f, 1.0f, .10f, .30f, kGold * .8f, 0);
    bar(q.glow, f, x - .26f, x + .26f, 1.94f, 2.03f, .40f, .43f, kNavy * 6.0f, 0);
    written(q.of(K::Plaster), f, x, 1.955f, .055f, .46f, "TELEPHONE", .435f, kPaper);
    k.solid(f, x - .36f, x + .36f, .85f, 2.1f, 0, .20f, Surface::Metal);
    k.act(f, x, .75f, TowerAct::Service, order, id, .7f);
    k.spot(f, x, .62f, FolkAct::Call, TowerUse::Chat, "on the telephone", true);
}
void standLamp(Storey& k, const Face& f, float x, float d, const Vec3& shade, float power) {
    NyPart& q = k.part(shifted(f, x, d));
    lathe(q.of(K::Metal), f.at(x, 0, d), { { .15f, 0 }, { .14f, .03f }, { .02f, .06f }, { .014f, 1.42f } }, kBrass, 9);
    lathe(q.glow, f.at(x, 1.38f, d), { { .22f, 0 }, { .13f, .28f } }, shade, 12);
    if (power > 0) { const Vec3 p = k.t.inPlan(f.at(x, 0, d)); k.lamp(p.x, 1.80f, p.z, power, 8.0f); }
}
void basket(Storey& k, const Face& f, float x, float d, const Vec3& linen) {
    NyPart& q = k.part(shifted(f, x, d));
    lathe(q.of(K::Wood), f.at(x, 0, d), { { .24f, 0 }, { .31f, .55f }, { .33f, .58f }, { .29f, .58f }, { 0, .5f } }, kCard * 1.2f, 12);
    Mesh& p = q.of(K::Plaster);
    const size_t from = p.verts.size();
    blob(p, f.at(x, .60f, d), f.r * .27f, kUp * .16f, f.n * .25f, linen, 5, 9);
    blob(p, f.at(x + .16f, .66f, d + .08f), f.r * .14f, kUp * .09f, f.n * .16f, linen * .92f, 4, 7);
    smooth(p, from, .2f);
}
TowerSpot& sleeper(Storey& k, const Face& f, float x, float side, float half, float top, const char* what, float from, float to) {
    const Face edge{ f.at(x + side * (half - .22f), 0, 1.15f), f.n * -side, f.r * side, 0 };
    TowerSpot& s = k.spot(edge, 0, 0, FolkAct::SitDoze, TowerUse::Bed, what);
    s.seat = top; s.from = from; s.to = to;
    return s;
}
void knockAt(Storey& k, int hall, int wall, float at, int number, bool answered) {
    char t[40];
    std::snprintf(t, sizeof t, answered ? "Knock at %d" : "Listen at the door of %d", number);
    k.act(k.wall(hall, wall), k.x(hall, wall, at), .55f, TowerAct::Knock, t, number, .6f);
}

// ------------------------------------------------------------ the Aldergate ---
Theme themeOf(int storey) {
    static const Theme all[5] = {
        { { .52f, .47f, .36f }, { .10f, .16f, .13f }, { .12f, .26f, .20f }, { .14f, .24f, .18f } },      // champagne and bottle green
        { { .50f, .40f, .36f }, { .20f, .055f, .05f }, { .42f, .10f, .10f }, { .36f, .07f, .07f } },     // rose and claret
        { { .40f, .45f, .48f }, { .06f, .09f, .17f }, { .14f, .22f, .40f }, { .10f, .15f, .29f } },      // grey blue
        { { .56f, .50f, .34f }, { .22f, .14f, .06f }, { .52f, .36f, .10f }, { .46f, .33f, .12f } },      // gold and tobacco
        { { .46f, .48f, .40f }, { .17f, .10f, .16f }, { .32f, .18f, .32f }, { .29f, .16f, .28f } },      // sage and plum
    };
    return all[(storey * 3 / 4) % 5];
}
namespace grand {
Looks looks(const Storey& k) {
    const Theme t = themeOf(k.n);
    Looks l;
    l.hall = look(t.wall * 1.05f, Ground::Carpet, t.carpet, t.carpet, k.plan.zone);
    l.hall.f.dress.dado = .95f; l.hall.f.dress.dadoCol = kCream * .95f; l.hall.f.dress.trim = kCream;
    l.hall.f.dress.crown = .10f; l.hall.f.dress.crownOut = .10f; l.hall.muffle = .85f;
    l.lobby = look(kMarble * .9f, Ground::Checks, kMarble * .8f, kBottle * .8f, k.plan.zone);
    l.lobby.f.dress.skin = K::Stone; l.lobby.f.grain = .5f;
    l.stair = look(kCream * .85f, Ground::Plain, kSlate, kSlate); l.stair.f.dress.dadoCol = kBottle * 1.6f;
    l.tiled = look(kTileWhite * .95f, Ground::Checks, kTileWhite * .85f, kBottle * .9f); l.tiled.f.grain = .25f; l.tiled.f.dress.dadoCol = kBottle * 1.6f;
    l.room = look(t.wall, Ground::Carpet, lerp(t.carpet, t.wall, .30f), t.carpet, TowerZone::Private);
    l.room.f.dress.crown = .09f; l.room.f.dress.crownOut = .07f; l.room.f.dress.trim = kCream; l.room.blind = Blind::Drapes; l.room.cloth = t.drape; l.room.frame = kBronze; l.room.muffle = .88f;
    l.bath = l.tiled; l.bath.zone = TowerZone::Private; l.bath.f.dress.dado = 1.3f; l.bath.f.dress.dadoSkin = K::Stone; l.bath.f.dress.dadoCol = lerp(kTileWhite, t.cloth, .35f);
    l.bath.blind = Blind::Net; l.bath.cloth = kLinen;
    l.plain = look(kInstitute * 1.05f, Ground::Tiles, kSlate * 2.4f, kSlate * 2.0f, TowerZone::Staff); l.plain.f.grain = .4f; l.plain.blind = Blind::Roller; l.plain.cloth = kCream * .9f; l.plain.frame = kSage * .7f;
    l.rich = look(kWalnut * 1.6f, Ground::Carpet, t.carpet, kGold, TowerZone::Private);
    l.rich.f.dress.skin = K::Wood; l.rich.f.dress.crown = .14f; l.rich.f.dress.crownOut = .12f; l.rich.blind = Blind::Drapes; l.rich.cloth = t.drape; l.rich.frame = kBronze;
    return l;
}
DoorSpec numbered(int number, bool locked, char (&text)[24]) {
    std::snprintf(text, sizeof text, "%d", number);
    DoorSpec d;
    d.look = TowerDoorLook::Hotel; d.label = text; d.locked = locked; d.casing = kWalnut * 1.5f;
    return d;
}

namespace {
enum class Stay { Empty, In, Out, Cleaning, Night };
Stay stayOf(Storey& k) {
    const float r = k.g.f();
    return r < .22f ? Stay::Empty : r < .60f ? Stay::In : r < .74f ? Stay::Out : r < .88f ? Stay::Cleaning : Stay::Night;
}
DoorSpec inside(const char* label = "") {
    DoorSpec d;
    d.label = label; d.casing = kCream * .9f; d.wide = .85f;
    return d;
}
struct Hall { int room; Face f; float x; };
Hall outside(const Unit& u) {
    Storey& k = *u.k;
    const float p = u.A(u.gate), q = u.D(-.6f);
    Hall h;
    h.room = u.sun & 1 ? k.roomOf(q, p) : k.roomOf(p, q);
    h.f = k.wall(h.room, u.sun);
    h.x = k.x(h.room, u.sun, p);
    return h;
}
// Before the door: a light over the number, and what the guest wants the house to see.
void doorstep(const Unit& u, int number, Stay stay) {
    Storey& k = *u.k;
    const Hall h = outside(u);
    const float side = k.x(h.room, u.sun, u.A(u.gate + 1)) > h.x ? 1.0f : -1.0f;      // away from the neighbour's door
    sconce(k.w.h, h.f, h.x + .82f * side, 1.72f, .42f, Light::Globe);
    if (stay == Stay::In || stay == Stay::Night) {
        const float what = k.g.f();
        if (what < .35f) tray(k, h.f, h.x + .95f * side, .26f);
        else if (what < .6f) shoesOut(k, h.f, h.x + .72f * side, .20f);
        else if (what < .8f) papers(k.part(h.f).of(K::Plaster), h.f, h.x + .15f, .012f, .22f, 1, (uint32_t)number);
    }
    if (stay == Stay::Cleaning) linenCart(k, shifted(h.f, h.x + 1.55f * side, .30f), kLinen * .9f);
    knockAt(k, h.room, u.sun, u.A(u.gate), number, stay == Stay::In || stay == Stay::Night);
}
void hearth(Storey& k, const Face& f, float x, const Vec3& stone) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Stone);
    for (float e : { -.82f, .56f }) bar(m, f, x + e, x + e + .26f, 0, 1.02f, 0, .24f, stone, kNoFoot);
    bar(m, f, x - .82f, x + .82f, .84f, 1.02f, 0, .22f, stone, 0);
    bar(m, f, x - .92f, x + .92f, 1.02f, 1.08f, 0, .32f, stone * 1.08f, 0);
    bar(m, f, x - .90f, x + .90f, 0, .05f, 0, .52f, stone * .7f, kNoFoot);
    panel(q.of(K::Metal), f, x - .56f, x + .56f, .05f, .84f, .012f, kBlack * .7f);
    for (int i = 0; i < 3; ++i) rod(q.of(K::Wood), f.at(x - .26f + .04f * (float)i, .12f + .07f * (float)i, .08f + .04f * (float)(i % 2)), f.at(x + .27f - .06f * (float)i, .13f + .06f * (float)i, .13f), .045f, .04f, kWalnut * .6f, 6);
    for (int i = 0; i < 5; ++i) tri(q.glow, f.n, f.at(x - .24f + .10f * (float)i, .14f, .16f), f.at(x - .12f + .10f * (float)i, .14f, .16f), f.at(x - .18f + .10f * (float)i, .32f + .10f * (float)((i * 2) % 3), .15f), Vec3(1.0f, .42f, .08f));
    k.solid(f, x - .9f, x + .9f, 0, 1.08f, 0, .26f, Surface::Stone);
    dial(q.of(K::Metal), q.glow, f.at(x, 1.24f, .16f), f.r, f.n, .12f, kBrass);
    for (float e : { -.62f, .62f }) lathe(q.of(K::Plaster), f.at(x + e, 1.08f, .15f), { { .04f, 0 }, { .07f, .12f }, { .03f, .24f }, { .05f, .28f } }, kNavy * 3.0f, 9);
    const Vec3 p = k.t.inPlan(f.at(x, 0, .7f));
    k.lamp(p.x, .55f, p.z, 26, 5, Vec3(1.0f, .48f, .16f));
}

// Where somebody sleeps: the bed on the wall yonder, a chest across from it, and by the
// window whatever the length of the room allows.
struct Cell { int room; float x0, x1, d0, d1; float way = 0; };     // way: kept free before a door on the wall with the bed
void bedroom(const Unit& u, const Cell& c, const Theme& t, int number, Stay stay, const char* who) {
    Storey& k = *u.k;
    const float dc = c.d0 + 1.72f, len = c.d1 - c.d0;
    const Face h = k.wall(c.room, u.yonder), o = k.wall(c.room, u.hither);
    const float x = u.along(c.room, u.yonder, dc), side = u.along(c.room, u.yonder, dc + 1) > x ? 1.0f : -1.0f, y = u.along(c.room, u.hither, dc);
    const Vec3 wood = k.n % 3 ? kWalnut * 1.5f : kOak * 1.2f;
    bed(k.w, shifted(h, x), Bed::Hotel, stay == Stay::Cleaning ? kLinen * .95f : t.cloth);
    nightTable(k, h, x - 1.14f, wood, t.cloth * 1.2f, side < 0, false);
    nightTable(k, h, x + 1.14f, wood, t.cloth * 1.2f, side > 0, false);
    k.solid(h, x - 1.36f, x + 1.36f, 0, .56f, 0, .42f);       // both of them and the pillows between: one is enough
    painting(k.w.h, h, x, 1.45f, 1.2f, .70f, (Picture)k.g.n(8), kGold);
    dresser(k, o, y, 1.30f, wood, true);
    if (k.g.chance(.5f)) monitorOn(k.w, o, y + .28f, .85f, .52f, .34f, 3 + number % 3);
    k.act(h, x + side * 1.16f, .95f, TowerAct::Service, "Ring room service", number, .55f);
    k.act(h, x + side * 1.16f, 1.60f, TowerAct::Bed, "Lie down", number, .6f);
    const Vec3 mid = planAt(u, .5f * (c.x0 + c.x1), dc);
    globe(k.w, mid.x, k.box(c.room).y1, mid.z, .16f, 80, .36f);
    // The night before last is still on the floor.
    if (stay == Stay::Out || stay == Stay::In || stay == Stay::Night) suitcase(k, o, y + (u.along(c.room, u.hither, dc + 1) > y ? 1.05f : -1.05f), .16f, k.g.chance(.5f) ? kLeather * 1.6f : kBottle, false);
    if (stay == Stay::Cleaning) {
        basket(k, h, x + side * 1.75f, .55f, kLinen);
        TowerSpot& s = k.spot(h, x + side * 1.35f, 1.35f, FolkAct::Wipe, TowerUse::Work, "maid", true);
        s.from = 9; s.to = 14.5f;
    }
    if (len > 5.2f) {
        const float by = c.d1 - 1.02f, cx = c.x1 - .62f - c.way;     // two chairs and a table where the light is
        const Face a = u.at(cx, by, u.hither), b = u.at(cx - 1.66f, by, u.yonder);
        armchair(k, a, t.cloth, false);
        armchair(k, b, t.cloth, false);
        k.solid(u.at(cx - .83f, by, u.sun), -1.22f, 1.22f, 0, .5f, -.38f, .38f);       // the three of them
        teaTable(k, u.at(cx - .83f, by, u.sun), .30f, kMarble, false, false);
        if (stay == Stay::In) { TowerSpot& s = k.spot(a, 0, 0, k.g.chance(.5f) ? FolkAct::SitPaper : FolkAct::SitBook, TowerUse::Home, who); s.from = 18; s.to = 23; }
        if (stay == Stay::Night) { TowerSpot& s = k.spot(b, 0, 0, FolkAct::SitCrossed, TowerUse::Home, "musician"); s.from = 14; s.to = 19.5f; }
        writingDesk(k, o, u.along(c.room, u.hither, dc + 2.35f), wood, who, 7.5f, 9);
    } else {                                                 // short and wide: one chair in the corner by the window
        const Face a = u.at(c.x0 + .62f, c.d1 - .55f, u.way);
        armchair(k, a, t.cloth);
        if (stay == Stay::In) { TowerSpot& s = k.spot(a, 0, 0, FolkAct::SitPaper, TowerUse::Home, who); s.from = 18; s.to = 23; }
    }
    if (len > 7.5f) {                                        // a long one has a sofa as well
        const float d = dc + 3.35f, p = u.along(c.room, u.yonder, d);
        sofa(k.w, shifted(h, p, .48f), 1.7f, t.cloth * .8f);
        painting(k.w.h, h, p, 1.35f, .9f, .6f, (Picture)k.g.n(8), wood);
        const Vec3 m = planAt(u, .5f * (c.x0 + c.x1), d + .4f);
        downlight(k.w, m.x, k.box(c.room).y1, m.z, 60);
        if (number % 4 == 1) k.act(o, u.along(c.room, u.hither, dc + 3.9f), .7f, TowerAct::Read, "Read the letter on the carpet", 1200 + number % 97, .7f);
    }
    if (stay == Stay::In) sleeper(k, h, x, side, .82f, .66f, who, 23, 7.5f);
    if (stay == Stay::Night) sleeper(k, h, x, side, .82f, .66f, "musician", 5, 13);
}

// A room as most of the house has it: a passage with the wardrobe, the bath beside it.
void guestRoom(const Unit& u, const Looks& l, const Theme& t, int number, Stay stay) {
    Storey& k = *u.k;
    const float W = u.wide(), e = 2.98f, w = 1.55f;
    static const char* const who[] = { "guest", "traveller", "salesman", "aunt from the country", "engineer", "newly wed", "buyer" };
    const char* one = k.g.of(who);
    char text[24];
    const int entry = u.room(0, w, 0, e, l.room, "Entry");
    k.door(entry, u.way, u.A(u.gate), numbered(number, stay != Stay::Cleaning, text));
    const bool dressing = W > 6.2f;
    const float bathTo = dressing ? w + kPart + 2.7f : W;
    const int bath = u.room(w + kPart, bathTo, 0, e, l.bath, "Bath");
    k.door(bath, u.hither, u.D(1.0f), inside());
    bathroom(k, bath, u.hither, l.bath.f.dress.dadoCol);
    const Cell c{ u.room(0, W, e + kPart, u.deep, l.room, "Bedroom"), 0, W, e + kPart, u.deep };
    k.opening(entry, u.sun, std::min(u.A(.22f), u.A(1.42f)), std::max(u.A(.22f), u.A(1.42f)), 2.3f, kCream * .9f);
    const Face h = k.wall(entry, u.hither);
    wardrobe(k, h, u.along(entry, u.hither, 1.55f), u.along(entry, u.hither, 2.75f), kWalnut * 1.5f, stay == Stay::Out, (uint32_t)number);
    const Vec3 m = planAt(u, .5f * w, 1.1f);
    downlight(k.w, m.x, k.box(entry).y1, m.z, 34);
    if (dressing) {                                          // a wide one keeps its clothes behind a door
        const int d = u.room(bathTo + kPart, W, 0, e, l.room, "Dressing room");
        const float at = .5f * (bathTo + kPart + W);
        k.door(d, u.sun, u.A(W - .72f), inside());
        const Face f = k.wall(d, u.way);
        rail(k.w, shifted(f, 0, .34f), .2f, f.len - .2f, stay == Stay::Empty ? 0 : 9, (uint32_t)number);
        const Vec3 p = planAt(u, at, 1.7f);
        downlight(k.w, p.x, k.box(d).y1, p.z, 36);
    }
    bedroom(u, c, t, number, stay, one);
    doorstep(u, number, stay);
}

// ------------------------------------------------------------------ suites ---
struct Rooms { Cell parlour, bed, bath; };
Rooms suiteOf(const Unit& u, const Looks& l, int number, bool locked, const char* name) {
    Storey& k = *u.k;
    const float W = u.wide(), cut = clampf(u.pierD(6.2f), 4.9f, 7.4f), x = clampf(u.pierX(W - 3.3f), W - 4.6f, W - 2.3f), h = .5f * kPart;
    Rooms r;
    r.parlour = { u.room(0, W, 0, cut - h, l.room, name), 0, W, 0, cut - h };
    r.bed = { u.room(0, x - h, cut + h, u.deep, l.room, "Bedroom"), 0, x - h, cut + h, u.deep, .95f };
    r.bath = { u.room(x + h, W, cut + h, u.deep, l.bath, "Bath"), x + h, W, cut + h, u.deep };
    char text[24];
    DoorSpec d = numbered(number, locked, text);
    k.door(r.parlour.room, u.way, u.A(u.gate), d);
    k.door(r.bed.room, u.way, u.A(.85f), inside());
    k.door(r.bath.room, u.hither, u.D(u.deep - .95f), inside());
    // The bath stands under the window; everything that needs a wall hangs on those without one.
    const Face y = k.wall(r.bath.room, u.yonder), w = k.wall(r.bath.room, u.way), t = k.wall(r.bath.room, u.hither);
    const float c = .5f * y.len;
    bathtub(k.w, y, c - .85f, c + .85f);
    k.act(y, c, 1.15f, TowerAct::Bath, "Run a bath", 1, .7f);
    const float mid = .5f * w.len;
    for (float e : { -.36f, .36f }) basin(k.w, w, mid + e, true);
    k.act(w, mid, .85f, TowerAct::Wash, "Wash your face", 0, .6f);
    toilet(k.w, t, u.along(r.bath.room, u.hither, cut + h + 1.35f));
    rugIn(u, W - 1.75f, W - .85f, .5f * (cut + u.deep) - .6f, .5f * (cut + u.deep) + .6f, l.room.cloth * 1.4f, kLinen);
    const Vec3 p = planAt(u, .5f * (x + W), .5f * (cut + u.deep));
    globe(k.w, p.x, k.box(r.bath.room).y1, p.z, .15f, 75, .3f);
    return r;
}
// A sitting room: the fire on the corridor's side, a sofa before it, chairs to left and right.
void fireside(const Unit& u, const Cell& c, const Theme& t, const char* who, float from, float to) {
    Storey& k = *u.k;
    const Face w = k.wall(c.room, u.way);
    const float x = .58f * (c.x1 - c.x0) + .3f, fx = u.along(c.room, u.way, x);
    hearth(k, w, fx, kMarble);
    painting(k.w.h, w, fx, 1.55f, 1.0f, .8f, k.g.chance(.5f) ? Picture::Portrait : Picture::Harbour, kGold);
    const Face s = u.at(x, 2.95f, u.way);
    sofa(k.w, s, 2.1f, t.cloth);
    TowerSpot& p = k.spot(s, .45f, .10f, FolkAct::SitBook, TowerUse::Home, who);
    p.from = from; p.to = to;
    const Face a = u.at(x + 1.65f, 1.75f, u.hither), b = u.at(x - 1.65f, 1.75f, u.yonder);
    if (c.x1 - x > 2.2f) armchair(k, a, t.cloth * .8f);
    if (x > 3.2f) { armchair(k, b, t.cloth * .8f); k.spot(b, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "caller"); }
    const Vec3 m = planAt(u, x, 1.85f);
    rugIn(u, x - 1.7f, x + 1.7f, 1.0f, 3.2f, t.carpet * 1.5f, kGold * .7f);
    lowTable(k, m.x, m.z, .34f, .34f, kWalnut * 1.6f);
    pendant(k.w.h, k.w.h.at(m.x, k.box(c.room).y1, m.z), .55f, .30f, Light::Rings, 115);
}
void barTable(Storey& k, const Face& f, float x) {           // bottles and a bucket on a table against the wall
    NyPart& q = k.part(shifted(f, x));
    bar(q.of(K::Wood), f, x - .55f, x + .55f, .06f, .86f, .02f, .44f, kWalnut * 1.4f, 0);
    bar(q.of(K::Metal), f, x - .57f, x + .57f, .86f, .88f, 0, .46f, kBrass, 0);
    static const Vec3 glass[4] = { { .30f, .14f, .04f }, { .05f, .18f, .08f }, { .52f, .50f, .44f }, { .36f, .06f, .05f } };
    for (int i = 0; i < 6; ++i) bottleAt(q.of(K::Metal), f.at(x - .46f + .11f * (float)i, .88f, .13f + .05f * (float)(i % 2)), .27f + .03f * (float)(i % 3), glass[i % 4]);
    lathe(q.of(K::Metal), f.at(x + .36f, .88f, .22f), { { .08f, 0 }, { .11f, .18f }, { .12f, .19f }, { .10f, .18f }, { 0, .15f } }, kChrome, 11);
    for (int i = 0; i < 4; ++i) glassAt(q.of(K::Metal), f.at(x - .30f + .12f * (float)i, .88f, .34f), .09f, Vec3(.40f, .43f, .45f));
    k.solid(f, x - .55f, x + .55f, 0, .88f, 0, .45f);
}
void suiteRoom(const Unit& u, const Looks& l, const Theme& t, int number, bool taken) {
    Storey& k = *u.k;
    const Rooms r = suiteOf(u, l, number, true, "Parlour");
    static const char* const who[] = { "oil man", "opera singer", "ambassador", "heiress", "boxing promoter", "film producer" };
    const char* one = k.g.of(who);
    fireside(u, r.parlour, t, taken ? one : "guest", 18.5f, 23.5f);
    const Face p = k.wall(r.parlour.room, u.sun), h = k.wall(r.parlour.room, u.hither);
    barTable(k, p, u.along(r.parlour.room, u.sun, 2.3f));
    k.act(p, u.along(r.parlour.room, u.sun, 2.3f), .85f, TowerAct::Vend, "Pour yourself a drink", 10, .7f);
    // Supper for four by the partition, or a piano for whoever asked for one.
    const float sx = .72f * u.wide(), sd = r.parlour.d1 - 1.05f;
    if (number % 3 == 0 && u.wide() > 8) {
        const Face f = u.at(sx, sd - .35f, u.sun);
        piano(k.w, shifted(f, 0, 0), false);
        k.act(turnedBack(f), 0, .80f, TowerAct::Piano, "Sit down at the piano", 1, .9f);
    } else if (sd > 4.3f) {
        cloche(k.w, u.at(sx, sd - .05f, u.sun), .48f, kLinen, 3, kGold * .8f, true);
    }
    writingDesk(k, h, u.along(r.parlour.room, u.hither, 3.6f), kWalnut * 1.5f, one, 9, 12);
    if (number % 2) {
        painting(k.w.h, h, u.along(r.parlour.room, u.hither, 2.2f), 1.2f, .6f, .75f, Picture::Portrait, kGold);
        k.act(h, u.along(r.parlour.room, u.hither, 2.2f), .7f, TowerAct::Safe, "Look behind the picture", 100 + number % 100, .7f);
    }
    bedroom(u, r.bed, t, number, taken ? Stay::In : Stay::Empty, one);
    doorstep(u, number, taken ? Stay::In : Stay::Empty);
}

// ---------------------------------------------------------------- the halls ---
void runner(Storey& k, int room, const Theme& t) {
    const Box3 b = k.box(room);
    Mesh& m = k.part(room).of(K::Plaster);
    const float c = .5f * (b.v0 + b.v1), h = .5f * kHall - .27f, y = k.y;
    flat(k.w.h, m, b.u0, b.u1, c - h, c + h, y + .008f, true, kGold * .55f);
    flat(k.w.h, m, b.u0, b.u1, c - h + .06f, c + h - .06f, y + .013f, true, t.carpet * .8f);
    const int n = (int)((b.u1 - b.u0) / 1.2f);
    for (int i = 0; i < n; ++i) {                            // a lozenge at every pace
        const float u = b.u0 + (b.u1 - b.u0) * ((float)i + .5f) / (float)n;
        facing(m, kUp, k.w.h.at(u - .30f, y + .018f, c), k.w.h.at(u, y + .018f, c - .22f), k.w.h.at(u + .30f, y + .018f, c), k.w.h.at(u, y + .018f, c + .22f), i & 1 ? kGold * .5f : t.cloth * .9f);
    }
}
void halls(Storey& k, const Ring& r, const Theme& t) {
    HallLook h;
    h.cooler = false; h.notice = false; h.pictures = true; h.lights = false; h.metal = kGold;
    dressHalls(k, r, h);
    for (int room : { r.front, r.back }) {
        const Box3 b = k.box(room);
        runner(k, room, t);
        const int n = std::max(3, (int)std::lround((b.u1 - b.u0) / 5.2f));
        for (int i = 0; i < n; ++i) downlight(k.w, lerpf(b.u0, b.u1, ((float)i + .5f) / (float)n), b.y1, .5f * (b.v0 + b.v1), 62);
        // A table with flowers under a mirror on the core's side.
        const int in = room == r.front ? 2 : 0;
        const Face f = k.wall(room, in);
        const float x = k.x(room, in, k.cu + (room == r.front ? 8.4f : -8.2f));
        NyPart& q = k.part(shifted(f, x));
        bar(q.of(K::Wood), f, x - .45f, x + .45f, .74f, .79f, 0, .32f, kGold * .7f, 0);
        for (float e : { -.38f, .38f }) beam(q.of(K::Wood), f.at(x + e, 0, .26f), f.at(x + .8f * e, .74f, .10f), .024f, kGold * .6f);
        k.solid(f, x - .45f, x + .45f, 0, .79f, 0, .30f);
        mirrorOn(k.w, f, x - .36f, x + .36f, 1.05f, 1.85f, kGold);
        lathe(q.of(K::Plaster), f.at(x, .79f, .15f), { { .05f, 0 }, { .08f, .10f }, { .04f, .19f }, { .06f, .22f } }, kTileWhite, 9);
        for (int i = 0; i < 7; ++i) { const float a = .9f * (float)i; ball(q.of(K::Plaster), f.at(x + .11f * std::sin(a), 1.10f + .05f * (float)(i % 3), .15f + .09f * std::cos(a)), Vec3(.05f, .045f, .05f), i % 3 ? t.cloth * 1.3f : kLinen, 3, 6); }
    }
}
// What lies beside the lifts and at the ends of the core on a floor of bedrooms.
Storey::Services quietServices(const Looks& l) {
    Storey::Services s;
    s.look = l.plain; s.lobby = l.lobby; s.stair = l.stair;
    s.metal = kBrass; s.art = true; s.a = "Linen"; s.b = "Ice and vases";
    return s;
}
void floorDesk(Storey& k, int room, int way) {               // the floor clerk, who misses nothing
    const Face f = k.wall(room, across(way));
    reception(k, shifted(f, .5f * f.len, 1.95f), 2.2f, kWalnut * 1.5f, kMarble * .6f, "Ask the floor clerk", "floor clerk");
    keyRack(k, f, .5f * f.len - 1.1f, .5f * f.len + 1.1f, 1.15f, 5, kWalnut * 1.5f);
    const Face s = k.wall(room, (way + 3) & 3), o = k.wall(room, (way + 1) & 3);
    const float d = std::min(s.len - 1.4f, 2.6f);
    sofa(k.w, shifted(s, d, .48f), 1.9f, kLeather * 1.5f);
    k.spot(shifted(s, d, .48f), .3f, .1f, FolkAct::SitPaper, TowerUse::Wait, "guest");
    books(k.w.h, o, o.len - 3.3f, o.len - 1.5f, 0, 5, .36f, .035f, kWalnut * 1.4f);
    k.spots(room, 2.4f, 75);
}
void innerPair(Storey& k, const Looks& l, const Ring& r) {
    RoomLook front = l.room; front.zone = TowerZone::Visitors; front.blind = Blind::None;
    const Inner in = innerRooms(k, r, k.n % 2 ? front : l.plain, k.n % 2 ? "Floor clerk" : "Valet", "Housekeeping");
    DoorSpec d;
    d.casing = kWalnut * 1.5f;
    if (in.left >= 0) {
        d.label = k.n % 2 ? "FLOOR CLERK" : "VALET";
        k.door(in.left, 3, k.cv, d);
        if (k.n % 2) floorDesk(k, in.left, 3);
        else {                                               // pressing, brushing, buttons
            const Face f = k.wall(in.left, 1), s = k.wall(in.left, 0);
            const Face t = k.at(.5f * (k.box(in.left).u0 + k.box(in.left).u1), k.cv + .6f, kToLeft);
            NyPart& q = k.part(t);
            crate(q.of(K::Plaster), t, -.75f, .75f, .86f, .90f, -.22f, .22f, kLinen, 0);
            for (float x : { -.6f, .6f }) for (float e : { -.2f, .2f }) beam(q.of(K::Metal), t.at(x, 0, e), t.at(-.4f * x, .86f, -.2f * e), .013f, kSteel);
            block(q.of(K::Metal), t.at(.35f, .945f, 0), t.r * .12f, kUp * .045f, t.n * .06f, kChrome);
            k.solid(t, -.75f, .75f, 0, .9f, -.22f, .22f, Surface::ThinMetal);
            TowerSpot& v = k.spot(t, 0, -.55f, FolkAct::Wipe, TowerUse::Work, "valet"); v.from = 7; v.to = 19; v.table = .9f;
            rail(k.w, shifted(f, 0, .45f), .5f, f.len - .5f, 16, (uint32_t)k.n);
            rack(k, s, .6f, s.len - .6f, 1.9f, .42f, 1);
            k.act(t, .1f, .65f, TowerAct::Sew, "Sew on a button", 2, .8f);
            k.troughs(in.left, 3, 70);
        }
    }
    if (in.right >= 0) { d.label = "HOUSEKEEPING"; k.door(in.right, 1, k.cv, d); pantry(k, in.right, 1, false); }
}
}

// The maids' room: shelves of linen, their carts in a row, a sink, a board of numbers.
void pantry(Storey& k, int room, int way, bool ice) {
    const Face f = k.wall(room, across(way)), a = k.wall(room, (way + 1) & 3), b = k.wall(room, (way + 3) & 3);
    rack(k, f, .1f, f.len - .1f, 2.2f, .5f, 1);
    if (ice) {                                               // a chest of ice with a scoop in it
        const float x = .5f * a.len;
        NyPart& q = k.part(shifted(a, x));
        bar(q.of(K::Metal), a, x - .55f, x + .55f, .05f, .95f, .03f, .68f, kSteel, kNoFoot | kNoTop);
        for (int i = 0; i < 26; ++i) block(q.of(K::Metal), a.at(x + k.g.in(-.46f, .46f), .86f + k.g.in(0, .08f), k.g.in(.12f, .58f)), Vec3(.035f, .01f, .01f), Vec3(-.01f, .035f, 0), Vec3(0, .008f, .035f), Vec3(.60f, .68f, .72f) * k.g.in(.8f, 1.1f));
        k.solid(a, x - .55f, x + .55f, 0, .95f, 0, .7f, Surface::Metal);
        k.act(a, x, 1.05f, TowerAct::Vend, "Fill a bucket with ice", 12, .7f);
    } else {
        const float len = a.len;
        for (int i = 0; i < 2; ++i) if (1.0f + 1.7f * (float)(i + 1) < len - .7f) linenCart(k, shifted(a, 1.55f + 1.7f * (float)i, .36f), kLinen * .9f);
        board(k.w, b, .45f * b.len, 1.15f, 1.3f, .8f, false);
        basin(k.w, b, b.len - 1.0f, false);
        TowerSpot& m = k.spot(a, 1.6f, 1.15f, FolkAct::Shelf, TowerUse::Work, "maid", true); m.from = 8; m.to = 16;
        TowerSpot& n = k.spot(f, .5f * f.len, 1.0f, FolkAct::Shelf, TowerUse::Work, "housekeeper", true); n.from = 7; n.to = 15;
        TowerSpot& c = k.spot(f, .3f * f.len, 1.5f, FolkAct::Sweep, TowerUse::Clean, "night maid"); c.from = 22; c.to = 6;
        k.act(a, .75f, .8f, TowerAct::Read, "Read the list of rooms", 1300 + k.n, .8f);
    }
    k.troughs(room, 2.8f, 70);
}

void guestFloor(Storey& k, const Looks& l, const Ring& r) {
    const Theme t = themeOf(k.n);
    Storey::Services s = quietServices(l);
    s.first = [&k](int o) { storeRoom(k, o, 0, 1); };
    s.second = [&k](int o) { pantry(k, o, 2, true); };
    k.core(s);
    // How a side is shared out changes from floor to floor; the corners are always suites.
    static const std::vector<int> cuts[4] = { { 2 }, { 2, 3, 3 }, { 3, 2, 2, 2 }, { 3 } };
    int no = (k.n + 1) * 100;
    for (int w = 0; w < 4; ++w) {
        if (w & 1) {
            for (const Bay& b : k.bays(w, 5.4f, r.v0, r.v1)) guestRoom(unitOf(k, r, b, b.a > k.cv), l, t, ++no, stayOf(k));
            continue;
        }
        const float a = k.pier(w, r.u0 + 2.2f), z = k.pier(w, r.u1 - 2.2f);
        const Bay left{ k.U0, a - .5f * kPart, w, -1, 0 }, right{ z + .5f * kPart, k.U1, w, -1, 0 };
        suiteRoom(unitOf(k, r, left, true), l, t, ++no, k.g.chance(.6f));
        int i = 0;
        for (const Bay& b : byPanes(k, w, a, z, cuts[(k.n + w) % 4])) guestRoom(unitOf(k, r, b, (i++ & 1) != 0), l, t, ++no, stayOf(k));
        suiteRoom(unitOf(k, r, right, false), l, t, ++no, k.g.chance(.6f));
    }
    innerPair(k, l, r);
    halls(k, r, t);
}

// ------------------------------------------------------------ the residents ---
// Twelve who took a room for a winter once and stayed. Each parlour is somebody.
namespace {
void cat(Storey& k, const Vec3& o, const Vec3& to, const Vec3& col) {
    Mesh& m = k.w.h.things.at(o).of(K::Plaster);
    const Vec3 side = cross(kUp, to);
    ball(m, o + kUp * .09f, Vec3(.10f, .09f, .10f), col, 5, 9);
    ball(m, o + to * .12f + kUp * .10f, Vec3(.09f, .08f, .09f), col, 5, 9);
    ball(m, o + to * .23f + kUp * .15f, Vec3(.058f, .055f, .058f), col * 1.05f, 5, 8);
    for (float e : { -.03f, .03f }) tri(m, to, o + to * .23f + side * (e - .02f) + kUp * .19f, o + to * .23f + side * (e + .02f) + kUp * .19f, o + to * .23f + side * e + kUp * .235f, col * .8f);
    rod(m, o - to * .08f + kUp * .04f, o - to * .02f + side * .16f + kUp * .03f, .018f, .012f, col * .85f, 5);
}
void chessBoard(NyPart& q, const Face& f, float y) {
    Mesh& m = q.of(K::Wood);
    crate(m, f, -.20f, .20f, y, y + .02f, -.20f, .20f, kWalnut, 0);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) if ((i + j) & 1) bar(m, turnedBack(f), -.18f + .045f * (float)i, -.135f + .045f * (float)i, y + .02f, y + .022f, -.18f + .045f * (float)j, -.135f + .045f * (float)j, kCream, 0);
    for (int i = 0; i < 9; ++i) {                            // a game stopped in the middle
        const float x = -.157f + .045f * (float)((i * 5) % 8), d = -.157f + .045f * (float)((i * 3 + i / 4) % 8);
        lathe(m, f.at(x, y + .022f, d), { { .015f, 0 }, { .007f, .02f }, { .012f, .04f }, { 0, .055f } }, i & 1 ? kBlack * 1.5f : kLinen, 6);
    }
}
void parlourOf(const Unit& u, const Rooms& r, const Theme& t, int kind, int number) {
    Storey& k = *u.k;
    const Cell& c = r.parlour;
    const Face p = k.wall(c.room, u.sun), h = k.wall(c.room, u.hither), w = k.wall(c.room, u.way);
    auto onP = [&](float x) { return u.along(c.room, u.sun, x); };
    auto onH = [&](float d) { return u.along(c.room, u.hither, d); };
    const float W = c.x1, mid = .58f * W + .3f;
    auto home = [&](TowerSpot& s, float from, float to) { s.from = from; s.to = to; };
    const Vec3 cm = planAt(u, mid, .5f * c.d1);
    switch (kind) {
    case 0: {                                                // a widow, her piano, everybody she ever knew
        fireside(u, c, t, "old lady", 10, 21.5f);
        const Face f = u.at(.68f * W, c.d1 - .66f, u.way);
        piano(k.w, turnedBack(f), false);
        k.act(f, 0, .80f, TowerAct::Piano, "Sit down at the piano", 2, .9f);
        for (int i = 0; i < 5; ++i) painting(k.w.h, h, onH(1.7f + .62f * (float)i), 1.25f + .22f * (float)(i % 2), .36f, .46f, Picture::Portrait, kGold);
        cat(k, u.at(mid - .6f, 2.95f, u.way).at(0, .46f, .1f), u.at(0, 0, u.way).n, Vec3(.46f, .30f, .16f));
        k.act(h, onH(2.3f), .8f, TowerAct::Visit, "Sit with the old lady a while", number, .9f);
        break;
    }
    case 1: {                                                // she played queens; the gowns are still here
        const Face m = k.wall(c.room, u.way);
        const float x = onP(.55f * W + .6f);
        rail(k.w, shifted(p, 0, .34f), x - 1.5f, x + 1.5f, 16, (uint32_t)number);
        for (int i = 0; i < 4; ++i) bill(k.w, h, onH(1.7f + .75f * (float)i), 1.05f, .6f, .9f, (uint32_t)(number + i));
        const float mx = u.along(c.room, u.way, mid);
        dresser(k, m, mx, 1.4f, kGold * .8f, true);
        for (float e : { -.70f, .70f }) for (int i = 0; i < 5; ++i) ball(k.part(shifted(m, mx)).glow, m.at(mx + e, 1.05f + .20f * (float)i, .05f), Vec3(.035f, .035f, .035f), kWarm, 3, 6);
        const Face s = turnedBack(shifted(m, mx, .95f));
        chair(k.part(s), s, Seat::Club, kRed * .8f);
        home(k.spot(s, 0, 0, FolkAct::Sit, TowerUse::Home, "actress"), 12, 23);
        suitcase(k, p, onP(W - .7f), .4f, kLeather * 1.4f, true);
        k.act(m, mx + 1.1f, 1.3f, TowerAct::Visit, "Ask her about the old days", number, .8f);
        rugIn(u, mid - 1.5f, mid + 1.5f, 1.5f, 3.6f, kRed * .5f, kGold * .6f);
        globe(k.w, cm.x, k.box(c.room).y1, cm.z, .18f, 110, .4f);
        break;
    }
    case 2: {                                                // the colonel fights one battle again and again
        const Face f = u.at(mid, .52f * c.d1, u.way);
        NyPart& q = k.part(f);
        const float a = std::min(1.35f, .5f * (W - 4.2f));
        crate(q.of(K::Wood), f, -a, a, .80f, .86f, -.80f, .80f, kWalnut * 1.4f, 0);
        for (float x : { -a + .1f, a - .1f }) for (float d : { -.7f, .7f }) crate(q.of(K::Wood), f, x - .05f, x + .05f, 0, .80f, d - .05f, d + .05f, kWalnut, kNoFoot);
        crate(q.of(K::Plaster), f, -a + .06f, a - .06f, .86f, .875f, -.74f, .74f, Vec3(.20f, .28f, .11f), 0);
        for (int i = 0; i < 3; ++i) { const size_t from = q.of(K::Plaster).verts.size(); blob(q.of(K::Plaster), f.at(-.6f * a + .6f * a * (float)i, .875f, .25f - .3f * (float)(i % 2)), f.r * .30f, kUp * .10f, f.n * .22f, Vec3(.26f, .30f, .12f), 4, 10); smooth(q.of(K::Plaster), from, .1f); }
        for (int side = 0; side < 2; ++side) for (int i = 0; i < 18; ++i) {
            const float x = lerpf(-a + .2f, a - .2f, ((float)(i % 9) + .5f) / 9.0f), d = (side ? .48f : -.52f) + .09f * (float)(i / 9);
            rod(q.of(K::Metal), f.at(x, .875f, d), f.at(x, .93f, d), .012f, .008f, side ? kRed : kNavy * 3.5f, 5);
        }
        k.solid(f, -a, a, 0, .87f, -.8f, .8f);
        home(k.spot(f, .3f, 1.08f, FolkAct::OnHips, TowerUse::Home, "colonel", true), 9, 20);
        k.act(turnedBack(f), 0, 1.12f, TowerAct::Visit, "Take the other army", number, .8f);
        painting(k.w.h, h, onH(2.6f), 1.1f, 1.6f, 1.1f, Picture::Chart, kWalnut);
        books(k.w.h, p, std::min(onP(2.4f), onP(W - .4f)), std::max(onP(2.4f), onP(W - .4f)), 0, 5, .36f, .035f, kWalnut * 1.4f);
        dish(k.w, cm.x, k.box(c.room).y1, cm.z, 130, kBottle, .75f);
        break;
    }
    case 3: {                                                // a book he will not finish
        for (int i = 0; i < 2; ++i) {
            const Face& f = i ? p : w;
            const float a = u.along(c.room, i ? u.sun : u.way, i ? 1.9f : 2.0f), b = u.along(c.room, i ? u.sun : u.way, W - .3f);
            books(k.w.h, f, std::min(a, b), std::max(a, b), 0, 6, .36f, .035f, kOak);
        }
        const Face d = u.at(mid, .5f * c.d1 + .35f, u.yonder);
        desk(k.w, d, 1.7f, Desk::Boss, false);
        const Face s = shifted(d, 0, -1.40f);
        deskChair(k.w, s, kLeather);
        TowerSpot& q = k.spot(s, 0, 0, FolkAct::SitRead, TowerUse::Home, "professor");
        q.table = .76f; q.from = 9; q.to = 1;
        Dice g((uint32_t)number);
        for (int i = 0; i < 7; ++i) {                        // what does not fit on the shelves
            const Vec3 o = planAt(u, mid + g.in(-1.5f, 1.7f), .5f * c.d1 + (i & 1 ? 1.35f : -1.10f) + g.in(-.08f, .08f));
            const Face e = k.at(o.x, o.z, g.in(0, 3));
            for (int j = 0; j < 3 + g.n(4); ++j) crate(k.part(e).of(K::Plaster), e, -.12f + .01f * (float)(j % 3), .12f, .045f * (float)j, .045f * (float)j + .04f, -.09f, .09f, lerp(kLeather, kSage, g.f()) * g.in(.8f, 1.6f), kNoFoot);
        }
        k.act(turnedBack(d), -.45f, 1.45f, TowerAct::Read, "Read a page of the great work", 1340 + number % 40, .7f);
        dish(k.w, cm.x, k.box(c.room).y1, cm.z, 130, kBottle, .75f);
        break;
    }
    case 4: {                                                // cards every afternoon, for matches
        const Face f = u.at(mid, .5f * c.d1, u.sun);
        teaTable(k, f, .52f, kBottle * 1.3f, false);
        for (int i = 0; i < 4; ++i) {
            const Face s = shifted(u.at(mid, .5f * c.d1, i), 0, .86f);
            const Face e = turnedBack(s);
            chair(k.part(e), e, Seat::Slat, kGold * .7f);
            TowerSpot& q = k.spot(e, 0, 0, FolkAct::SitTable, TowerUse::Home, i ? "card player" : "old gentleman");
            q.table = .74f; q.tableAt = .34f; q.group = number; q.from = 14; q.to = 19;
            for (int j = 0; j < 4; ++j) block(k.part(f).of(K::Plaster), s.at(-.09f + .06f * (float)j, .748f, -.52f), s.r * .025f + s.n * (.005f * (float)(j - 2)), kUp * .002f, s.n * .038f, j & 1 ? kRed : kPaper);
        }
        k.act(u.at(mid, .5f * c.d1, u.hither), .75f, 1.0f, TowerAct::Visit, "Make a fourth at cards", number, .9f);
        barTable(k, p, onP(W - 1.2f));
        painting(k.w.h, h, onH(2.4f), 1.25f, 1.1f, .8f, Picture::Hills, kGold);
        sofa(k.w, shifted(w, u.along(c.room, u.way, W - 1.4f), .48f), 1.9f, t.cloth);
        pendant(k.w.h, k.w.h.at(cm.x, k.box(c.room).y1, cm.z), .8f, .34f, Light::Dish, 120);
        break;
    }
    default: {                                               // he was at sea; now the ships are small
        const float x = onP(.5f * W + .9f), wide = std::min(1.5f, .5f * W - 1.2f);
        NyPart& q = k.part(shifted(p, x));
        bar(q.of(K::Wood), p, x - wide, x + wide, .82f, .88f, 0, .72f, kOak, 0);
        for (float e : { x - wide + .08f, x + wide - .08f }) crate(q.of(K::Wood), p, e - .04f, e + .04f, 0, .82f, .05f, .66f, kOak * .8f, kNoFoot);
        k.solid(p, x - wide, x + wide, 0, .88f, 0, .72f);
        for (int i = 0; i < 2; ++i) {
            const float o = x + (i ? .55f : -.5f) * wide, l_ = i ? .30f : .42f;
            const size_t from = q.of(K::Wood).verts.size();
            blob(q.of(K::Wood), p.at(o, .97f, .34f), p.r * l_, kUp * .07f, p.n * .075f, i ? kRed * .7f : kWalnut * 1.8f, 5, 12);
            smooth(q.of(K::Wood), from, .2f);
            for (int j = -1; j <= 1; ++j) {
                const Vec3 foot = p.at(o + .24f * (float)j * (l_ / .42f), 1.0f, .34f);
                rod(q.of(K::Wood), foot, foot + kUp * (.46f - .06f * (float)std::abs(j)), .006f, .004f, kOak, 5);
                if (i == 0) for (float up : { .12f, .27f }) for (float e : { 1.0f, -1.0f }) facing(q.of(K::Plaster), p.n * e, foot + kUp * up - p.r * .09f, foot + kUp * up + p.r * .09f, foot + kUp * (up + .13f) + p.r * .07f, foot + kUp * (up + .13f) - p.r * .07f, kLinen);
            }
        }
        const Face s = turnedBack(shifted(p, x, .98f));
        chair(k.part(s), s, Seat::Slat, kOak);
        TowerSpot& v = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Home, "old captain"); v.table = .88f; v.tableAt = .25f; v.from = 8; v.to = 21;
        k.act(p, x + .9f, 1.25f, TowerAct::Visit, "Ask the captain about his ships", number, .8f);
        const float a = u.along(c.room, u.way, 2.0f), b = u.along(c.room, u.way, W - .4f);
        stock(k.w.h, w, std::min(a, b), std::max(a, b), .1f, 4, .44f, .34f, Goods::Tins, kOak);
        painting(k.w.h, h, onH(2.4f), 1.2f, 1.4f, .8f, Picture::Harbour, kWalnut);
        dish(k.w, cm.x, k.box(c.room).y1, cm.z, 130, kNavy * 3.0f, .7f);
    }
    }
}
}
void residentsFloor(Storey& k, const Looks& l, const Ring& r) {
    const Theme t = themeOf(k.n);
    Storey::Services s = quietServices(l);
    s.first = [&k](int o) { storeRoom(k, o, 0, 3); };
    s.second = [&k](int o) { kitchenette(k, o, 2, kCream * .8f); };
    s.b = "Tea kitchen";
    k.core(s);
    static const char* const who[6] = { "old lady", "actress", "colonel", "professor", "old gentleman", "old captain" };
    int no = (k.n + 1) * 100, kind = 0;
    for (int w = 0; w < 4; w += 2)
        for (const Bay& b : row(k, r, w, 9.0f)) {
            const Unit u = unitOf(k, r, b, b.b < k.cu);
            Looks own = l;                                   // they have papered as they liked
            own.room.f.dress.wall = themeOf(kind * 7 + 2).wall * 1.05f; own.room.cloth = themeOf(kind * 7 + 2).drape;
            const Rooms q = suiteOf(u, own, ++no, kind % 3 == 1, "Residents' parlour");
            parlourOf(u, q, themeOf(kind * 7 + 2), kind % 6, no);
            bedroom(u, q.bed, themeOf(kind * 7 + 2), no, Stay::Out, who[kind % 6]);
            sleeper(k, k.wall(q.bed.room, u.yonder), u.along(q.bed.room, u.yonder, q.bed.d0 + 1.72f), u.along(q.bed.room, u.yonder, q.bed.d1) > u.along(q.bed.room, u.yonder, q.bed.d0) ? 1.0f : -1.0f, .82f, .66f, who[kind % 6], 23, 7);
            doorstep(u, no, Stay::In);
            ++kind;
        }
    for (int w = 1; w < 4; w += 2) for (const Bay& b : k.bays(w, 5.4f, r.v0, r.v1)) guestRoom(unitOf(k, r, b, b.a > k.cv), l, t, ++no, k.g.chance(.7f) ? Stay::In : Stay::Empty);
    innerPair(k, l, r);
    halls(k, r, t);
}

// -------------------------------------------------------------- the samples ---
// A week when a trade has the whole floor: beds out, goods in, and somebody by every door
// who would like to show them.
void samplesFloor(Storey& k, const Looks& l, const Ring& r) {
    const Theme t = themeOf(k.n);
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBrass; s.art = true;
    k.core(s);
    static const struct { const char* name; Goods goods; Vec3 wood; } trades[7] = {
        { "PLUME & DART HATS", Goods::Hats, { .27f, .165f, .085f } }, { "KESTER GLOVES", Goods::Boxes, { .15f, .085f, .045f } }, { "MERRIWEATHER TINS", Goods::Tins, { .50f, .48f, .42f } },
        { "FLORA SILK FLOWERS", Goods::Flowers, { .36f, .44f, .34f } }, { "GOODNIGHT SWEETS", Goods::Sweets, { .52f, .16f, .14f } }, { "OVERLAND TRUNKS", Goods::Boxes, { .20f, .12f, .07f } }, { "TONIC WATERS LTD", Goods::Bottles, { .08f, .20f, .16f } } };
    RoomLook show = l.room; show.zone = TowerZone::Visitors; show.f.ground = Ground::Carpet; show.f.fa = Vec3(.24f, .22f, .20f);
    int i = 0, no = (k.n + 1) * 100;
    for (int w = 0; w < 4; ++w) for (const Bay& b : row(k, r, w, w & 1 ? 11.0f : 7.2f)) {
        const Unit u = unitOf(k, r, b, (i & 1) != 0);
        const auto& e = trades[i++ % 7];
        const bool bar_ = w == 0 && b.a < k.U0 + 1;          // the corner where orders are celebrated
        const int o = u.room(0, u.wide(), 0, u.deep, show, bar_ ? "Hospitality" : e.name);
        char text[24];
        DoorSpec d = numbered(++no, false, text);
        k.door(o, u.way, u.A(u.gate), d);
        const float W = u.wide(), D = u.deep;
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither);
        if (bar_) {
            BarLook q; q.stools = 5; q.taps = 2; q.body = kWalnut * 1.4f; q.seat = t.cloth;
            const float a = u.along(o, u.hither, 5.2f), c = u.along(o, u.hither, D - 1.0f);
            barCounter(k.w, shifted(h, 0, 2.1f), std::min(a, c), std::max(a, c), q, "barman");
            TowerSpot& m = k.spot(h, .5f * (a + c), 1.0f, FolkAct::Counter, TowerUse::Work, "barman"); m.from = 11; m.to = 23; m.table = 1.08f;
            k.act(h, .5f * (a + c), 3.0f, TowerAct::Vend, "Have one on the hat trade", 10, 1.2f);
            for (int j = 0; j < 4; ++j) {
                const Face f = u.at(W - 1.5f - 2.4f * (float)(j % 2), 3.0f + 4.2f * (float)(j / 2), u.sun);
                cloche(k.w, f, .5f, kLinen, 4, kWalnut * 1.5f, true);
                k.spot(f, .95f, .75f, FolkAct::Talk, TowerUse::Meet, "delegate", true);
                k.spot(f, -.95f, .75f, FolkAct::Cup, TowerUse::Meet, "delegate", true);
            }
            signOver(k.w, y, .5f * y.len, 2.3f, .16f, "WELCOME  HAT AND GLOVE WEEK", kRed * .6f, kPaper, true);
            k.spots(o, 2.6f, 85);
            continue;
        }
        // Goods along both walls, an island in the middle, the order book by the window.
        auto shelf = [&](const Face& f, int wall, float d0, float d1) {
            const float a = u.along(o, wall, d0), c = u.along(o, wall, d1);
            stock(k.w.h, f, std::min(a, c), std::max(a, c), .3f, 4, .42f, .36f, e.goods, e.wood);
            k.solid(f, std::min(a, c), std::max(a, c), 0, 1.98f, 0, .36f);
        };
        shelf(y, u.yonder, 1.2f, D - 1.4f);
        if (D > 9) shelf(h, u.hither, 2.2f, .55f * D);
        const float ix = .5f * W;
        for (int j = 0; j < (D > 9 ? 2 : 1); ++j) {
            const Face f = u.at(ix, 2.9f + 2.9f * (float)j, u.yonder);
            NyPart& q = k.part(f);
            crate(q.of(K::Plaster), f, -.95f, .95f, 0, .84f, -.38f, .38f, t.cloth * .8f, kNoFoot);
            crate(q.of(K::Plaster), f, -.98f, .98f, .84f, .86f, -.41f, .41f, kLinen, 0);
            stock(k.w.h, shifted(f, 0, -.2f, 0), -.8f, .8f, .86f, 1, .34f, .34f, e.goods, e.wood);
            k.solid(f, -.95f, .95f, 0, 1.1f, -.38f, .38f);
            TowerSpot& b_ = k.spot(f, .4f, .95f, FolkAct::Gaze, TowerUse::Meet, "buyer", true); b_.from = 10; b_.to = 17;
        }
        signOver(k.w, k.wall(o, u.way), u.along(o, u.way, .5f * W + .5f), 2.35f, .14f, e.name, e.wood, kPaper);
        const Face f = u.at(.5f * W, D - 1.75f, u.way);
        desk(k.w, f, 1.4f, Desk::Clerk, false);
        const Face c = shifted(f, 0, -1.22f);
        chair(k.part(c), c, Seat::Slat, kOak);
        TowerSpot& m = k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Work, "salesman"); m.table = .76f; m.from = 9; m.to = 18;
        TowerSpot& g = k.spot(u.at(u.gate, 1.0f, u.way), .35f, 0, FolkAct::Talk, TowerUse::Work, "salesman"); g.from = 9; g.to = 18;
        if (i % 3 == 0) k.act(f, .3f, .8f, TowerAct::Vend, "Ask for a free sample", 13, .8f);
        else if (i % 3 == 1) k.act(f, .3f, .8f, TowerAct::Read, "Leaf through the order book", 1380 + i, .8f);
        k.spots(o, 2.6f, 85);
    }
    RoomLook desk_ = show; desk_.blind = Blind::None;
    const Inner in = innerRooms(k, r, desk_, "Registration", "Porters' store");
    DoorSpec d;
    d.casing = kWalnut * 1.5f;
    if (in.left >= 0) {
        d.label = "REGISTRATION"; k.door(in.left, 3, k.cv, d);
        waitingRoom(k, in.left, 3, t.cloth, "registrar");
    }
    if (in.right >= 0) {                                     // the beds of a whole floor on their sides
        d.label = "STORE"; k.door(in.right, 1, k.cv, d);
        const Face f = k.wall(in.right, 3);
        Mesh& m = k.part(f).of(K::Plaster);
        for (int j = 0; j < 9; ++j) crate(m, f, .3f, 2.35f, .02f, 1.62f, .06f + .25f * (float)j, .28f + .25f * (float)j, j % 2 ? kLinen : Vec3(.44f, .50f, .54f), kNoFoot);
        k.solid(f, .3f, 2.35f, 0, 1.62f, 0, 2.3f);
        parcels(k.w, f, 3.6f, f.len - .3f, .8f, 1.6f, 41);
        k.act(f, 1.3f, 2.9f, TowerAct::Bed, "Climb onto the mattresses", (k.n + 1) * 100 + 90, .8f);
        k.troughs(in.right, 3, 65);
    }
    halls(k, r, t);
}

// ------------------------------------------------------- the painters' floor ---
namespace {
void ladder(Storey& k, const Face& f, float x, float d) {    // a pair of steps standing open
    Mesh& m = k.part(shifted(f, x, d)).of(K::Wood);
    for (float s : { -1.0f, 1.0f }) for (float e : { -.24f, .24f }) beam(m, f.at(x + e, 0, d + .50f * s), f.at(x + .7f * e, 1.9f, d + .04f * s), .022f, kOak * 1.5f);
    for (int i = 1; i < 6; ++i) { const float y = .30f * (float)i, t = y / 1.9f; crate(m, f, x - .23f, x + .23f, y, y + .025f, d + .48f * (1 - t), d + .56f * (1 - t) + .04f, kOak * 1.4f, 0); }
    k.solid(f, x - .25f, x + .25f, 0, 1.9f, d - .42f, d + .42f);
}
void scaffold(Storey& k, const Face& f, float x0, float x1, float deep, float high) {
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh& m = q.of(K::Metal);
    for (float x : { x0, x1 }) for (float d : { .12f, deep }) { rod(m, f.at(x, .05f, d), f.at(x, high + .95f, d), .024f, .024f, kGold * .8f, 6); ball(m, f.at(x, .05f, d), Vec3(.05f, .05f, .05f), kBlack, 3, 6); }
    for (float x : { x0, x1 }) for (int i = 1; i < 5; ++i) rod(m, f.at(x, .36f * (float)i, .12f), f.at(x, .36f * (float)i, deep), .014f, .014f, kGold * .7f, 5);
    beam(m, f.at(x0, .2f, deep), f.at(x1, high, deep), .012f, kGold * .7f);
    beam(m, f.at(x1, .2f, deep), f.at(x0, high, deep), .012f, kGold * .7f);
    for (int i = 0; i < 3; ++i) crate(q.of(K::Wood), f, x0 - .1f, x1 + .1f, high, high + .04f, lerpf(.10f, deep, (float)i / 3.0f), lerpf(.10f, deep, (float)(i + 1) / 3.0f) - .02f, kOak * 1.3f, 0);
    k.solid(f, x0, x1, 0, high + .04f, .05f, deep, Surface::ThinMetal);
}
void pots(Storey& k, const Face& f, float x, float d, const Vec3& col) {
    NyPart& q = k.part(shifted(f, x, d));
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = f.at(x + .22f * (float)(i % 2), .012f, d + .20f * (float)(i / 2));
        lathe(q.of(K::Metal), o, { { .085f, 0 }, { .085f, .17f }, { .092f, .175f }, { .08f, .17f } }, kSteel, 10);
        lathe(q.of(K::Plaster), o, { { .08f, .150f }, { 0, .152f } }, i ? col : kLinen, 10);
    }
    rod(q.of(K::Wood), f.at(x, .15f, d), f.at(x + .10f, .30f, d + .03f), .010f, .014f, kOak * 1.4f, 5);
}
void sheeted(Storey& k, const Face& f, float a, float b, float high) {
    Mesh& m = k.part(f).of(K::Plaster);
    const size_t from = m.verts.size();
    crate(m, f, -a, a, .02f, .55f * high, -b, b, kLinen * .75f);
    crate(m, f, -.7f * a, .55f * a, .5f * high, high, -.7f * b, .5f * b, kLinen * .8f, 0);
    smooth(m, from, .05f);
    k.solid(f, -a, a, 0, high, -b, b);
}
}
void redoneFloor(Storey& k, const Looks& l, const Ring& r) {
    const Theme next = themeOf(k.n + 4);
    Storey::Services s = quietServices(l);
    s.a = "Paint store"; s.b = "Painters' wash";
    s.first = [&k](int o) { storeRoom(k, o, 0, 3); };
    s.second = [&k](int o) { washroom(k, o, 2, true); };
    k.core(s);
    RoomLook raw = l.plain;
    raw.f.ground = Ground::Boards; raw.f.fa = kOak * .8f; raw.f.fb = kOak * .6f; raw.f.grain = .14f; raw.blind = Blind::Paper; raw.f.dress.wall = Vec3(.50f, .46f, .40f); raw.zone = TowerZone::Shut;
    int i = 0, no = (k.n + 1) * 100;
    for (int w = 0; w < 4; ++w) for (const Bay& b : row(k, r, w, w & 1 ? 5.4f : 9.0f)) {
        const Unit u = unitOf(k, r, b, (i & 1) != 0);
        const int kind = i++ % 5;
        ++no;
        if (kind == 4 && !(w & 1)) {                         // the one that is done, for the owners to look at
            Looks fresh = l; fresh.room.f.dress.wall = next.wall; fresh.room.f.fa = lerp(next.carpet, next.wall, .3f); fresh.room.cloth = next.drape;
            suiteRoom(u, fresh, next, no, false);
            continue;
        }
        const int o = u.room(0, u.wide(), 0, u.deep, raw, "Being redecorated");
        char text[24];
        k.door(o, u.way, u.A(u.gate), numbered(no, false, text));
        const float W = u.wide(), D = u.deep;
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither);
        const float a = std::min(u.along(o, u.yonder, 1.6f), u.along(o, u.yonder, D - 1.4f)), c = std::max(u.along(o, u.yonder, 1.6f), u.along(o, u.yonder, D - 1.4f));
        const Vec3 m = planAt(u, .5f * W, .5f * D);
        const bool corner = b.a < k.U0 + 1 || b.b > k.U1 - 1;
        if (kind == 0 || kind == 4) {                        // new colour over the old, as far as he has come
            Mesh& p = k.part(y).of(K::Plaster);
            const int n = (int)((c - a) / .5f);
            if (!corner) for (int j = 0; j < n; ++j) panel(p, y, a + .5f * (float)j, a + .5f * (float)(j + 1), .12f, j < n * 2 / 3 ? k.ceiling(o) - .1f : 1.2f + .3f * (float)((j * 3) % 4), .006f, next.wall);
            scaffold(k, y, lerpf(a, c, .45f), lerpf(a, c, .45f) + 1.9f, 1.0f, 1.25f);
            ladder(k, y, lerpf(a, c, .30f), .75f);
            pots(k, y, lerpf(a, c, .85f), 1.0f, next.wall);
            TowerSpot& p_ = k.spot(y, lerpf(a, c, .12f), .75f, FolkAct::Wipe, TowerUse::Work, "painter", true); p_.from = 7.5f; p_.to = 16;
            k.act(y, lerpf(a, c, .85f), 1.75f, TowerAct::Read, "Read the foreman's list", 680 + no % 20, .8f);
        } else if (kind == 1) {                              // paper: the pasting table, rolls, strips already up
            const Face f = u.at(.5f * W, .55f * D, u.yonder);
            NyPart& q = k.part(f);
            crate(q.of(K::Wood), f, -1.1f, 1.1f, .76f, .79f, -.32f, .32f, kOak * 1.5f, 0);
            for (float x : { -.8f, .8f }) { beam(q.of(K::Wood), f.at(x, 0, -.3f), f.at(x, .76f, .28f), .02f, kOak); beam(q.of(K::Wood), f.at(x, 0, .3f), f.at(x, .76f, -.28f), .02f, kOak); }
            crate(q.of(K::Plaster), f, -.9f, .7f, .79f, .797f, -.26f, .26f, next.wall * 1.1f, 0);
            for (int j = 0; j < 4; ++j) rod(q.of(K::Plaster), f.at(.85f, .84f, -.24f + .13f * (float)j), f.at(1.08f, .84f, -.24f + .13f * (float)j), .05f, .05f, j & 1 ? next.wall : next.cloth, 9);
            k.solid(f, -1.1f, 1.1f, 0, .8f, -.32f, .32f);
            Mesh& p = k.part(h).of(K::Plaster);
            const float ha = std::min(u.along(o, u.hither, 1.6f), u.along(o, u.hither, D - 1.2f));
            for (int j = 0; j < 7; ++j) for (int e = 0; e < 5 && !(corner && u.hither != 1 && u.hither != 3); ++e) {
                panel(p, h, ha + .54f * (float)j, ha + .54f * (float)(j + 1) - .004f, .12f + .55f * (float)e, .12f + .55f * (float)(e + 1), .006f, next.wall * (e & 1 ? 1.0f : 1.02f));
                facing(p, h.n, h.at(ha + .54f * (float)j + .15f, .39f + .55f * (float)e, .01f), h.at(ha + .54f * (float)j + .27f, .25f + .55f * (float)e, .01f), h.at(ha + .54f * (float)j + .39f, .39f + .55f * (float)e, .01f), h.at(ha + .54f * (float)j + .27f, .55f + .55f * (float)e, .01f), next.cloth);
            }
            TowerSpot& p_ = k.spot(f, .1f, .72f, FolkAct::Counter, TowerUse::Work, "paper hanger", true); p_.table = .79f; p_.from = 8; p_.to = 16;
            ladder(k, h, ha + 4.4f, .8f);
        } else if (kind == 2) {                              // everything that was in six rooms, under sheets
            for (int j = 0; j < 6; ++j) {
                const float x = lerpf(1.6f, W - 1.0f, (float)(j % 3) / 2.0f), d = lerpf(2.6f, D - 1.4f, (float)(j / 3));
                if (W < 5 && j % 3 == 1) continue;
                sheeted(k, u.at(x, d, j & 1 ? u.sun : u.yonder), .55f + .1f * (float)(j % 2), .45f, .8f + .25f * (float)(j % 3));
            }
            k.act(u.at(1.6f, 2.6f, u.way), 0, .95f, TowerAct::Read, "Look under the sheet", 410 + no % 20, .8f);
        } else {                                             // the floor is up
            Mesh& q = k.part(o).of(K::Wood);
            for (int j = 0; j < 6; ++j) {
                const Face f = u.at(.5f * W, .35f * D + .16f * (float)j, u.yonder);
                crate(q, f, -.5f * W + .9f, .5f * W - .9f + .2f * (float)(j % 3) - .3f, .004f, .03f, -.065f, .065f, kOak * (1.4f + .1f * (float)(j % 3)), kNoFoot);
            }
            crates(k.w, k.wall(o, u.sun), u.along(o, u.sun, .5f * W) - .5f, .62f, 2, 2, kOak * 1.2f, (uint32_t)no);
            TowerSpot& p_ = k.spot(u.at(.5f * W, .35f * D + 1.6f, u.way), 0, 0, FolkAct::Kneel, TowerUse::Work, "floor layer"); p_.from = 7.5f; p_.to = 16;
            pots(k, h, u.along(o, u.hither, .7f * D), .5f, kWalnut);
        }
        dish(k.w, m.x, k.box(o).y1, m.z, 115, kIron, .5f);
        if (D > 9) { const Vec3 e = planAt(u, .5f * W, .22f * D); dish(k.w, e.x, k.box(o).y1, e.z, 70, kIron, .5f); }
    }
    const Inner in = innerRooms(k, r, raw, "Workmen's dinner", "Baths to be fitted");
    DoorSpec d;
    if (in.left >= 0) { d.label = "KEEP OUT"; k.door(in.left, 3, k.cv, d); canteen(k, in.left, 3, false); }
    if (in.right >= 0) {
        d.label = "FITTINGS"; k.door(in.right, 1, k.cv, d);
        const Face f = k.wall(in.right, 3);
        for (int j = 0; j < 3; ++j) bathtub(k.w, shifted(f, 0, .15f + 1.05f * (float)(j % 2)), .3f + 1.95f * (float)(j / 2), 2.0f + 1.95f * (float)(j / 2));
        for (int j = 0; j < 4; ++j) toilet(k.w, k.wall(in.right, 0), 1.4f + .8f * (float)j);
        k.troughs(in.right, 3, 65);
    }
    // Paper on the floor of the corridors, a plank against the wall, nobody's radio.
    for (int hall : { r.front, r.back }) {
        const Box3 b = k.box(hall);
        const float c = .5f * (b.v0 + b.v1);
        flat(k.w.h, k.part(hall).of(K::Plaster), b.u0, b.u1, c - .7f, c + .7f, k.y + .008f, true, Vec3(.46f, .38f, .26f));
        const int n = std::max(3, (int)((b.u1 - b.u0) / 5.0f));
        for (int j = 0; j < n; ++j) dish(k.w, lerpf(b.u0, b.u1, ((float)j + .5f) / (float)n), b.y1, c, 55, kIron, .35f);
        const Face f = k.wall(hall, hall == r.front ? 2 : 0);
        alarmPoint(k, f, k.x(hall, hall == r.front ? 2 : 0, k.cu + (hall == r.front ? 4.4f : -5.2f)));
        k.spot(k.at(k.cu + 4, c, kToRight), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night guard");
    }
}

// ------------------------------------------------------------ the last floor ---
// One apartment: a drawing room the width of the lifts and more, a table for eighteen, a
// study with a lock, two bedrooms, and the people who keep others out of all of it.
void presidentFloor(Storey& k, const Looks& l, const Ring& r) {
    const Theme t = themeOf(k.n);
    Storey::Services s = quietServices(l);
    s.a = "Cloakroom"; s.b = "Powder room";
    s.first = [&k](int o) { const Face f = k.wall(o, 2); rail(k.w, shifted(f, 0, .45f), .5f, f.len - .5f, 14, 77); k.spots(o, 2.4f, 55); };
    s.second = [&k](int o) { washroom(k, o, 2, false); };
    k.core(s);
    const float a = k.pier(0, r.u0 + 6.6f), b = k.pier(0, r.u1 - 6.6f), h = .5f * kPart;
    char text[24];
    RoomLook grand_ = l.room;
    grand_.f.dress.wall = Vec3(.58f, .53f, .42f); grand_.f.ground = Ground::Boards; grand_.f.fa = kOak * 1.35f; grand_.f.fb = kOak * 1.05f; grand_.f.grain = .22f; grand_.f.dress.crown = .16f; grand_.f.dress.crownOut = .12f; grand_.cloth = Vec3(.40f, .30f, .12f);

    // ---- the drawing room ----
    const int big = k.room(a + h, b - h, k.V0, r.v0 - kPart, grand_, "Drawing room");
    DoorSpec d = numbered((k.n + 1) * 100 + 1, true, text);
    d.wide = 1.5f; d.look = TowerDoorLook::Timber; d.label = "THE ALDERGATE SUITE";
    k.door(big, 2, k.cu - 2.4f, d);
    const Box3 q = k.box(big);
    const float deep = q.v1 - q.v0;
    for (int e = 0; e < 2; ++e) {                            // two circles of seats, a fire for each
        const int wall = e ? 1 : 3;
        const Face f = k.wall(big, wall);
        const float x = .5f * f.len;
        hearth(k, f, x, e ? kMarble : kBottle * 2.0f);
        painting(k.w.h, f, x, 1.5f, 1.5f, 1.0f, e ? Picture::Portrait : Picture::Hills, kGold);
        const Face g = turnedBack(shifted(f, x, 3.1f));
        sofa(k.w, g, 2.4f, t.cloth);
        TowerSpot& p = k.spot(g, .5f, .1f, FolkAct::SitTalk, TowerUse::Home, e ? "guest of honour" : "secretary of state"); p.from = 18; p.to = 24;
        k.spot(g, -.5f, .1f, FolkAct::SitDrink, TowerUse::Meet, "caller");
        for (float o : { -1.75f, 1.75f }) {
            const Face c{ f.at(x + o, 0, 1.7f), o > 0 ? f.n : f.n * -1.0f, f.r * (o > 0 ? -1.0f : 1.0f), 0 };
            armchair(k, c, t.cloth * .8f);
            k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "caller");
        }
        const Vec3 m = k.t.inPlan(f.at(x, 0, 1.75f)), c = k.t.inPlan(f.at(x, 0, 1.9f));
        lowTable(k, m.x, m.z, .32f, .45f, kGold * .8f);
        rug(k.w, c.x - 1.6f, c.x + 1.6f, c.z - 2.0f, c.z + 2.0f, k.y, t.carpet * 1.6f, kGold * .8f);
        standLamp(k, f, x - 2.6f, 2.9f, Vec3(.95f, .74f, .46f), 0);
        pendant(k.w.h, k.w.h.at(c.x, q.y1, c.z), .55f, .40f, Light::Rings, 150);
    }
    const Face pf = k.at(k.cu + 2.6f, q.v0 + 3.0f, kToRight);
    piano(k.w, pf, true);
    k.act(turnedBack(pf), 0, .80f, TowerAct::Piano, "Sit down at the grand piano", 3, .9f);
    pendant(k.w.h, k.w.h.at(k.cu, q.y1, q.v0 + .5f * deep), .6f, .5f, Light::Tiers, 190);
    // Between them a carpet somebody knotted for nine years, and what hangs on the long wall.
    rug(k.w, k.cu - 6.2f, k.cu + 6.2f, q.v0 + 2.4f, q.v1 - 2.2f, k.y, t.carpet * .8f, kGold * .7f);
    for (int i = 0; i < 6; ++i) { const float u = k.cu + (i < 2 ? -11.0f + 3.4f * (float)i : i < 4 ? 5.6f + 2.3f * (float)(i - 2) : 10.4f + 1.9f * (float)(i - 4)); if (u > q.u1 - 1.2f || u < q.u0 + 1.2f) continue; painting(k.w.h, k.wall(big, 2), k.x(big, 2, u), 1.25f, i % 2 ? 1.1f : 1.6f, i % 2 ? 1.4f : 1.0f, (Picture)((i * 3 + 4) % 8), kGold); }
    {
        const Face m = k.at(k.cu - 1.0f, q.v0 + 4.6f, kToFront);           // a round seat with a bronze in the middle of it
        lathe(k.part(m).of(K::Plaster), m.o, { { .95f, .06f }, { 1.02f, .30f }, { .96f, .43f }, { .42f, .45f }, { .36f, .86f }, { 0, .88f } }, t.cloth, 20);
        lathe(k.part(m).of(K::Metal), m.at(0, .88f, 0), { { .20f, 0 }, { .16f, .05f }, { .07f, .12f }, { .12f, .34f }, { .05f, .58f }, { .09f, .68f }, { .07f, .78f }, { 0, .82f } }, kBronze * 1.3f, 14);
        k.solid(m, -.75f, .75f, 0, .45f, -.75f, .75f);
        k.solid(m, -.3f, .3f, 0, 1.6f, -.3f, .3f, Surface::Metal);
        for (int i = 0; i < 3; ++i) { TowerSpot& s2 = k.spot(k.at(k.cu - 1.0f, q.v0 + 4.6f, HALF_PI * (float)i), 0, .68f, i ? FolkAct::SitTalk : FolkAct::SitPhone, TowerUse::Meet, "caller"); s2.from = 17; s2.to = 23; }
    }
    const Face win = k.wall(big, 0);
    {                                                        // a telescope between two curtains
        const float x = k.x(big, 0, k.pier(0, k.cu - 3.2f));
        NyPart& o = k.part(shifted(win, x, .8f));
        for (int i = 0; i < 3; ++i) { const float z = TWO_PI * (float)i / 3.0f; beam(o.of(K::Wood), win.at(x + .32f * std::sin(z), 0, .85f + .32f * std::cos(z)), win.at(x, 1.15f, .85f), .018f, kWalnut * 1.6f); }
        rod(o.of(K::Metal), win.at(x, 1.12f, 1.15f), win.at(x, 1.42f, .45f), .035f, .055f, kBrass, 12);
        k.solid(win, x - .2f, x + .2f, 0, 1.3f, .6f, 1.05f, Surface::ThinMetal);
        k.act(win, x, 1.45f, TowerAct::Telescope, "Look through the telescope", 1, .7f);
    }
    const Face in = k.wall(big, 2);
    barTable(k, in, k.x(big, 2, k.cu + 3.0f));
    k.act(in, k.x(big, 2, k.cu + 3.0f), .85f, TowerAct::Vend, "Pour yourself a drink", 10, .7f);
    k.spot(in, k.x(big, 2, k.cu + 4.4f), .7f, FolkAct::Tray, TowerUse::Post, "butler");
    for (float u : { -5.6f, 6.4f }) shrub(k.w, k.w.h.at(k.cu + u, k.y, q.v1 - .5f), 1.5f, .3f, kGold * .8f, kLeafCol);

    // ---- the corners ----
    int no = (k.n + 1) * 100 + 1;
    const Bay corner[4] = { { k.U0, a - h, 0, -1, 0 }, { b + h, k.U1, 0, -1, 0 }, { k.U0, k.pier(2, r.u0 + 6.6f) - h, 2, -1, 0 }, { k.pier(2, r.u1 - 6.6f) + h, k.U1, 2, -1, 0 } };
    for (int i = 0; i < 4; ++i) {
        const Unit u = unitOf(k, r, corner[i], (i & 1) == 0);
        if (i == 1) continue;                                // that one is the study
        const Rooms o = suiteOf(u, l, ++no, true, i == 0 ? "Boudoir" : "Guests' sitting room");
        fireside(u, o.parlour, t, i == 0 ? "first lady" : "house guest", 17, 23);
        const Face hh = k.wall(o.parlour.room, u.hither);
        writingDesk(k, hh, u.along(o.parlour.room, u.hither, 3.4f), kGold * .8f, i == 0 ? "first lady" : "house guest", 9, 12);
        bedroom(u, o.bed, themeOf(k.n + i * 2), no, i == 3 ? Stay::Empty : Stay::In, i == 0 ? "guest of honour" : "house guest");
    }
    {
        const Unit u = unitOf(k, r, corner[1], false);
        const int o = u.room(0, u.wide(), 0, u.deep, l.rich, "Study");
        DoorSpec e; e.label = "STUDY"; e.locked = true; e.casing = kWalnut * 1.4f;
        k.door(o, 2, u.A(1.1f), e);
        const Face w = k.wall(o, 2), y = k.wall(o, 3);
        books(k.w.h, y, .4f, y.len - 1.8f, 0, 7, .36f, .035f, kWalnut * 1.4f);
        const float x0 = std::min(u.along(o, 2, 2.2f), u.along(o, 2, 6.0f)), x1 = std::max(u.along(o, 2, 2.2f), u.along(o, 2, 6.0f));
        books(k.w.h, w, x0, x1, 0, 7, .36f, .035f, kWalnut * 1.4f);
        const Face f = u.at(.55f * u.wide(), u.deep - 3.0f, u.way);
        rugIn(u, .55f * u.wide() - 2.2f, .55f * u.wide() + 2.2f, u.deep - 5.2f, u.deep - 1.2f, kRed * .35f, kGold * .7f);
        desk(k.w, f, 2.2f, Desk::Boss, true);
        const Face c = shifted(f, 0, -1.42f);
        deskChair(k.w, c, kLeather);
        TowerSpot& p = k.spot(c, 0, 0, FolkAct::SitRead, TowerUse::Work, "guest of honour"); p.table = .76f; p.from = 9; p.to = 17;
        k.act(turnedBack(f), 0, 1.54f, TowerAct::Computer, "Read what is on the screen", 950, .75f);
        for (float e_ : { -.6f, .6f }) { const Face v = turnedBack(shifted(f, e_, .95f)); armchair(k, v, kLeather * 1.4f); k.spot(v, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "adviser"); }
        painting(k.w.h, w, u.along(o, 2, 7.4f), 1.2f, .9f, 1.1f, Picture::Portrait, kGold);
        k.act(w, u.along(o, 2, 7.4f), .8f, TowerAct::Safe, "Look behind the founder", 199, .8f);
        const Face g = u.at(4.0f, 3.6f, u.yonder);
        terrestrial(k.w, g, 0, .36f);
        const Face ch = u.at(7.2f, 3.2f, u.yonder);
        teaTable(k, ch, .36f, kWalnut * 1.5f, false);
        chessBoard(k.part(ch), ch, .745f);
        for (float e_ : { -1.0f, 1.0f }) { const Face v{ ch.at(0, 0, e_ * .85f), ch.r * -e_, ch.n * -e_, 0 }; chair(k.part(v), v, Seat::Slat, kWalnut * 1.4f); k.spot(v, 0, 0, FolkAct::SitTable, TowerUse::Meet, "chess player").table = .75f; }
        k.spots(o, 2.8f, 80);
    }

    // ---- behind: the table, the kitchen ----
    const float da = corner[2].b + h, db = corner[3].a - h, cut = k.pier(2, lerpf(da, db, .68f));
    const int din = k.room(da + h, cut - h, r.v1 + kPart, k.V1, l.rich, "Dining room"), kit = k.room(cut + h, db - h, r.v1 + kPart, k.V1, l.plain, "Private kitchen");
    DoorSpec e; e.wide = 1.4f; e.casing = kWalnut * 1.4f;
    k.door(din, 0, da + 2.2f, e);
    e.wide = .95f; e.look = TowerDoorLook::Steel;
    k.door(din, 1, r.v1 + kPart + 2.0f, e);
    k.door(kit, 0, db - 1.6f, e);
    {
        const Box3 o = k.box(din);
        const Face f = k.at(.5f * (o.u0 + o.u1), .5f * (o.v0 + o.v1), kToFront);
        const float hx = .5f * (o.u1 - o.u0) - 2.2f, hz = .68f;
        NyPart& p = k.part(f);
        crate(p.of(K::Wood), f, -hx, hx, .70f, .75f, -hz, hz, kWalnut * 1.7f, 0);
        for (float x : { -.72f * hx, 0.0f, .72f * hx }) lathe(p.of(K::Wood), f.at(x, 0, 0), { { .34f, 0 }, { .10f, .10f }, { .09f, .45f }, { .22f, .70f } }, kWalnut * 1.3f, 10);
        k.solid(f, -hx, hx, 0, .75f, -hz, hz);
        const int per = std::max(3, (int)(2 * hx / .86f));
        spotsAround(k, f, hx, hz, per, true, Seat::Slat, kGold * .8f, FolkAct::SitEat, TowerUse::Meet, "dinner guest");
        for (int i = 0; i < per; ++i) for (float z : { -1.0f, 1.0f }) {
            const float x = hx * (2 * ((float)i + .5f) / (float)per - 1);
            plateAt(p.of(K::Plaster), f.at(x, .752f, z * (hz - .20f)), .13f, Vec3(.48f, .30f, .12f));
            glassAt(p.of(K::Metal), f.at(x + .17f, .752f, z * (hz - .30f)), .13f, Vec3(.36f, .05f, .05f));
        }
        for (float x : { -.5f * hx, .5f * hx }) {            // candlesticks with five arms
            const Vec3 c = f.at(x, .75f, 0);
            lathe(p.of(K::Metal), c, { { .10f, 0 }, { .02f, .03f }, { .015f, .32f }, { 0, .33f } }, kChrome, 9);
            for (int i = 0; i < 5; ++i) { const float y = TWO_PI * (float)i / 5.0f; const Vec3 g = c + Vec3(.14f * std::sin(y), .33f, .14f * std::cos(y)); beam(p.of(K::Metal), c + kUp * .24f, g, .006f, kChrome); rod(p.of(K::Plaster), g, g + kUp * .14f, .011f, .009f, kLinen, 5); lathe(p.glow, g + kUp * .14f, { { .008f, 0 }, { .012f, .02f }, { 0, .055f } }, Vec3(1.0f, .6f, .2f), 5); }
        }
        const Vec3 c = k.t.inPlan(f.o);
        pendant(k.w.h, k.w.h.at(c.x - .45f * hx, o.y1, c.z), .5f, .42f, Light::Rings, 130);
        pendant(k.w.h, k.w.h.at(c.x + .45f * hx, o.y1, c.z), .5f, .42f, Light::Rings, 130);
        const Face w = k.wall(din, 3);
        buffet(k.w, shifted(w, 0, .55f), 1.8f, w.len - 1.8f, .94f, .52f, K::Wood, kWalnut * 1.5f, kMarble * .7f, 5);
        painting(k.w.h, w, .5f * w.len, 1.3f, 1.8f, 1.1f, Picture::Harbour, kGold);
        for (float x : { .3f, .7f }) lathe(k.part(w).of(K::Metal), w.at(x * w.len, .94f, .28f), { { .16f, 0 }, { .15f, .06f }, { .06f, .14f }, { .02f, .16f }, { 0, .19f } }, kChrome, 12);
        TowerSpot& m = k.spot(w, .5f * w.len, .85f, FolkAct::Tray, TowerUse::Work, "footman"); m.from = 18; m.to = 23;
        kitchenette(k, kit, 0, kWhitewash);
        const Face g = k.wall(kit, 1);
        TowerSpot& ck = k.spot(g, .5f * g.len, .8f, FolkAct::Cook, TowerUse::Work, "private cook", true); ck.from = 7; ck.to = 22; ck.table = .92f;
        buffet(k.w, shifted(g, 0, .66f), .8f, g.len - 1.6f, .92f, .64f, K::Metal, kSteel, kIron * 2, 5);
        ck.pos = g.at(.5f * g.len, 0, 1.15f);
        k.act(g, .5f * g.len - 1.0f, 1.2f, TowerAct::Cook, "Finish the sauce", 10, .8f);
    }
    // ---- at the two ends: guards, and those who type ----
    const std::vector<Bay> left = k.bays(3, 11.0f, r.v0, r.v1), right = k.bays(1, 11.0f, r.v0, r.v1);
    DoorSpec o; o.casing = kWalnut * 1.4f;
    RoomLook staff = l.plain; staff.zone = TowerZone::Shut;
    for (const Bay& c : left) {
        const Unit u = unitOf(k, r, c, false);
        const int x = u.room(0, u.wide(), 0, u.deep, staff, "Bodyguards");
        o.label = "PRIVATE"; k.door(x, u.way, u.A(.45f * u.wide()), o);
        guardRoom(k, x, u.way);
    }
    for (const Bay& c : right) {
        const Unit u = unitOf(k, r, c, false);
        const int x = u.room(0, u.wide(), 0, u.deep, l.rich, "Secretaries");
        o.label = "SECRETARIES"; k.door(x, u.way, u.A(.45f * u.wide()), o);
        DeskField f; f.desk = Desk::Clerk; f.what = "secretary"; f.most = 6;
        const Box3 v = k.box(x);
        deskField(k, v.u0 + 1.4f, v.u1 - .4f, v.v0 + .6f, v.v1 - .6f, kToLeft, f);
        k.troughs(x, 3, 80);
    }
    RoomLook inner_ = l.rich; inner_.blind = Blind::None;
    const Inner i = innerRooms(k, r, inner_, "Picture house", "Wine and silver");
    if (i.left >= 0) {                                       // six seats and a screen: the films come before they open
        o.label = "PICTURES"; k.door(i.left, 3, k.cv, o);
        const Face w = k.wall(i.left, 0);
        NyPart& p = k.part(w);
        bar(p.glow, w, .5f * w.len - 1.6f, .5f * w.len + 1.6f, .75f, 2.45f, .02f, .03f, Vec3(.30f, .34f, .40f), 0);
        bar(p.of(K::Wood), w, .5f * w.len - 1.7f, .5f * w.len + 1.7f, .65f, 2.55f, 0, .018f, kBlack, 0);
        for (int row_ = 0; row_ < 2; ++row_) for (int j = 0; j < 3; ++j) {
            const Face c = turnedBack(shifted(w, .5f * w.len + 1.15f * (float)(j - 1), 3.2f + 1.45f * (float)row_));
            armchair(k, c, kRed * .7f);
            TowerSpot& v = k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Meet, "at the pictures"); v.from = 21; v.to = 23.5f;
        }
        k.lamp(.5f * (k.box(i.left).u0 + k.box(i.left).u1), 1.7f, k.box(i.left).v0 + .9f, 70, 9, Vec3(.6f, .75f, 1.0f));
        k.spots(i.left, 3.4f, 22);
    }
    if (i.right >= 0) {
        o.label = "WINE"; o.locked = true; k.door(i.right, 1, k.cv, o);
        const Face w = k.wall(i.right, 3), n = k.wall(i.right, 0);
        stock(k.w.h, w, .3f, w.len - .3f, .15f, 5, .38f, .34f, Goods::Bottles, kWalnut * 1.3f);
        stock(k.w.h, n, .8f, n.len - 1.4f, .15f, 5, .38f, .34f, Goods::Bottles, kWalnut * 1.3f);
        for (int j = 0; j < 3; ++j) barrel(k.part(shifted(w, 1.2f + 1.1f * (float)j, 1.0f)), w.at(1.2f + 1.1f * (float)j, 0, .95f), .33f, .92f, kOak * 1.2f, kIron * 2);
        k.solid(w, .85f, 3.75f, 0, .92f, .6f, 1.3f);
        k.act(w, 2.3f, 1.9f, TowerAct::Safe, "Try the silver cabinet", 198, .8f);
        k.spots(i.right, 2.6f, 60);
    }
    halls(k, r, t);
    TowerSpot& g = k.spot(k.at(k.cu - 4.4f, .5f * (r.v0 + k.core0), kToRight), 0, 0, FolkAct::Stand, TowerUse::Post, "bodyguard");
    g.from = 0; g.to = 24;
}
} // namespace grand
} } // namespace pm::nytower
