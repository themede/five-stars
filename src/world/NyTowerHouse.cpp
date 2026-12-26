// See NyTowerRooms.h: the rooms that keep a tower going, and what stands in its lobby.
#include "NyTowerRooms.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

// ------------------------------------------------------------------- lobby ---
void reception(Storey& k, const Face& f, float wide, const Vec3& body, const Vec3& top, const char* name, const char* what) {
    const float a = .5f * wide;
    buffet(k.w, f, -a, a, 1.06f, .42f, K::Wood, body, top, std::max(2, (int)(wide / .7f)));
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -a, a, .72f, .76f, -1.05f, -.42f, body * 1.2f, 0);                // the clerk's own table behind the counter
    k.solid(f, -a, a, 0, .76f, -1.05f, -.42f);
    const Face back = turnedBack(shifted(f, 0, -.62f, .76f));
    monitorOn(k.w, back, .30f * a, .10f, .46f, .06f, 0);
    papers(q.of(K::Plaster), f, -.4f * a, .765f, -.75f, 4, 91);
    lathe(q.of(K::Bronze), f.at(.6f * a, 1.06f, -.12f), { { .045f, 0 }, { .04f, .02f }, { 0, .045f } }, kBrass, 9);       // a bell
    const int n = wide > 3.4f ? 2 : 1;
    for (int i = 0; i < n; ++i) {
        const float x = n > 1 ? (i ? .45f : -.45f) * a : 0.0f;
        const Face c = shifted(f, x, -1.48f);
        deskChair(k.w, c, kSlate);
        TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitType, TowerUse::Post, what);
        s.table = .76f; s.tableAt = .40f; s.seat = .48f; s.from = 0; s.to = 24;
    }
    k.act(f, 0, .75f, TowerAct::Desk, name, 0, 1.0f);
    k.spot(f, .55f * a, .70f, FolkAct::Wait, TowerUse::Wait, "visitor", true);
}
void guardDesk(Storey& k, const Face& f, float wide, const Vec3& body, const Vec3& top, const char* keeper) {
    reception(k, f, wide, body, top, "Ask at the desk", keeper);
    // Screens that watch the doors.
    const Face back = turnedBack(shifted(f, 0, -.60f, .76f));
    for (int i = 0; i < 2; ++i) monitorOn(k.w, back, -.45f * wide + .30f + .34f * (float)i, .02f, .30f, .04f, 2 + i);
}
void directory(Storey& k, const Face& f, float cx, const Vec3& metal) {
    NyPart& q = k.part(shifted(f, cx));
    Mesh& m = q.of(K::Metal);
    const std::vector<TowerStoreyPlan>& all = towerPlans(k.index);
    const int lines = std::min(28, (int)all.size() - 1), half = (lines + 1) / 2;
    const float high = .068f * (float)half + .30f, y1 = 1.02f + high;
    bar(m, f, cx - .86f, cx + .86f, .98f, y1 + .04f, 0, .05f, metal, 0);
    panel(m, f, cx - .81f, cx + .81f, 1.03f, y1 - .01f, .054f, kBlack);
    written(m, f, cx, y1 - .12f, .085f, 1.5f, k.t.name, .057f, kGold * 1.4f);
    const int from = (int)all.size() - 1 > lines ? (int)all.size() - 1 - lines : 0;
    for (int i = 0; i < lines; ++i) {
        const TowerStoreyPlan& p = all[(size_t)(from + i)];
        const float x = cx - .77f + (i >= half ? .80f : 0.0f), y = y1 - .24f - .068f * (float)(i % half);
        char no[8];
        if (from + i == 0) std::snprintf(no, sizeof no, "G"); else std::snprintf(no, sizeof no, "%d", from + i + 1);
        print(m, f, x, y, .036f, no, .057f, kGold);
        const char* who = *p.tenant ? p.tenant : p.name;
        const float size = std::min(.034f, .62f / std::max(1.0f, textWidth(who, 1.0f)));
        print(m, f, x + .11f, y, size, who, .057f, kPaper);
    }
    k.act(f, cx, 1.1f, TowerAct::Read, "Read the board of tenants", 1, 1.0f);
    k.spot(f, cx + .3f, 1.0f, FolkAct::Stand, TowerUse::Gaze, "visitor", true);
}
void turnstiles(Storey& k, float u0, float u1, float v, const Vec3& metal) {
    const int n = std::max(2, (int)((u1 - u0) / 1.06f));
    const float step = (u1 - u0) / (float)n;
    for (int i = 0; i <= n; ++i) {
        const Face f = k.at(u0 + step * (float)i, v, kToFront);
        NyPart& q = k.part(f);
        Mesh& m = q.of(K::Metal);
        crate(m, f, -.10f, .10f, 0, .96f, -.55f, .55f, metal, kNoFoot);
        crate(q.of(K::Stone), f, -.12f, .12f, .96f, 1.0f, -.58f, .58f, kBlack, 0);
        bar(q.glow, f, -.03f, .03f, 1.0f, 1.008f, .30f, .42f, kNeonGreen * .5f, 0);
        k.solid(f, -.10f, .10f, 0, 1.0f, -.55f, .55f, Surface::Metal);
    }
}
void newsstand(Storey& k, const Face& f, float x0, float x1) {
    const float c = .5f * (x0 + x1);
    counter(k.w.h, shifted(f, 0, 1.75f), x0, x1, .98f, .55f, NySkin::Wood, kWalnut * 1.2f, kBlack, 3);
    stock(k.w.h, f, x0, x1, .5f, 4, .36f, .30f, Goods::Papers, kWalnut);
    NyPart& q = k.part(shifted(f, c));
    for (int i = 0; i < 6; ++i) crate(q.of(K::Paper), shifted(f, 0, 1.6f), lerpf(x0 + .2f, x1 - .5f, (float)i / 5.0f), lerpf(x0 + .2f, x1 - .5f, (float)i / 5.0f) + .24f, .98f, 1.03f + .02f * (float)(i % 3), -.36f, -.04f, i % 2 ? kPaper : Vec3(.50f, .12f, .08f), 0);
    till(q, shifted(f, 0, 1.6f), x1 - .3f, .98f, -.2f);
    signOver(k.w, f, c, 2.45f, .20f, "NEWS  TOBACCO  SWEETS", kRed * .6f, kPaper, true);
    TowerSpot& s = k.spot(f, c, .75f, FolkAct::Counter, TowerUse::Work, "newsagent");
    s.from = 6.5f; s.to = 19; s.table = .98f;
    k.act(f, c, 2.5f, TowerAct::Vend, "Buy a paper and a sweet", 2, 1.0f);
    k.spot(f, x0 + .5f, 2.4f, FolkAct::Paper, TowerUse::Gaze, "reading the headlines", true);
}
void shoeStand(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Wood), &c = q.of(K::Plaster), &b = q.of(K::Metal);
    bar(m, f, x - .8f, x + .8f, 0, .34f, 0, .95f, kWalnut * 1.2f, kNoFoot);
    for (float e : { -.4f, .4f }) {
        bar(c, f, x + e - .28f, x + e + .28f, .34f, .78f, .05f, .60f, kLeather, 0);
        bar(c, f, x + e - .28f, x + e + .28f, .78f, 1.45f, .05f, .16f, kLeather, 0);
        for (float o : { -.12f, .12f }) bar(b, f, x + e + o - .05f, x + e + o + .05f, .34f, .52f, .72f, .92f, kBrass, 0);
    }
    k.solid(f, x - .8f, x + .8f, 0, .8f, 0, .95f);
    TowerSpot& s = k.spot(f, x + .35f, 1.35f, FolkAct::Kneel, TowerUse::Work, "shoeshine", true);
    s.from = 7.5f; s.to = 18;
    k.act(f, x - .4f, 1.35f, TowerAct::Shoes, "Have your shoes shined", 0, .8f);
}

// ------------------------------------------------------------------- waiting ---
void waitingRoom(Storey& k, int room, int way, const Vec3& cloth, const char* desk_, bool passed) {
    const Face s = k.wall(room, (way + 3) & 3), o = k.wall(room, (way + 1) & 3), f = k.wall(room, across(way));
    auto along_ = [&](const Face& w, float a, float b) {
        if (b - a < 1.0f) return;
        const float wide = std::min(b - a, 2.4f), c = .5f * (a + b);
        const Face p = shifted(w, c, .48f);
        sofa(k.w, p, wide, cloth);
        const int n = std::max(1, (int)(wide / .75f));
        for (int i = 0; i < n; ++i) k.spot(p, wide * ((float)i + .5f) / (float)n - .5f * wide, .10f, i % 3 == 0 ? FolkAct::SitPaper : i % 3 == 1 ? FolkAct::SitCrossed : FolkAct::SitPhone, TowerUse::Wait, "visitor");
        painting(k.w.h, w, c, 1.35f, 1.0f, .65f, (Picture)k.g.n(8), kGold);
    };
    const float deep = s.len;
    if (desk_) {
        reception(k, shifted(f, .5f * f.len, 2.0f), clampf(f.len - 2.2f, 1.6f, 3.2f), kWalnut, kSlate, desk_);
        along_(s, 1.3f, deep - 2.3f);
        along_(o, 2.3f, deep - 1.3f);
    } else {
        if (!passed) along_(f, .3f, f.len - .3f);
        along_(s, 1.3f, deep - 1.1f);
        along_(o, 1.1f, deep - 1.3f);
        const Box3& b = k.box(room);
        if (f.len > 3.6f && deep > 3.6f) lowTable(k, .5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1), .55f, .32f, kWalnut);
    }
    if (!passed) shrub(k.w, f.at(.35f, 0, .35f), 1.2f, .26f, kSlate, kLeafCol);
    k.spots(room, 2.0f, 65);
}

// -------------------------------------------------------------- below stairs ---
namespace {
// The middle of a large back room: what stands there in rows, with ways round it. `one` puts a
// thing 2.2 m by 1.0 m down on a Face in its middle.
void inRows(Storey& k, int room, int way, float before, const std::function<void(const Face&)>& one) {
    const Face f = k.wall(room, across(way));
    const Box3& b = k.box(room);
    const float deep = (way & 1) ? b.u1 - b.u0 : b.v1 - b.v0;
    for (float d = before; d < deep - 2.8f; d += 2.9f)
        for (float x = 2.6f; x < f.len - 2.4f; x += 3.3f) one(shifted(f, x, d));
}
void sortingTable(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Wood), &p = q.of(K::Plaster);
    bar(m, f, -1.1f, 1.1f, .84f, .90f, -.5f, .5f, kOak, 0);
    for (float x : { -1.02f, 1.02f }) for (float z : { -.42f, .42f }) crate(m, f, x - .04f, x + .04f, 0, .84f, z - .04f, z + .04f, kOak * .8f, kNoFoot);
    bar(m, f, -1.0f, 1.0f, .20f, .24f, -.42f, .42f, kOak * .7f, 0);
    for (int i = 0; i < 5; ++i) {                                // trays of letters, and what has not been touched yet
        const float x = -.88f + .44f * (float)i, h = .03f + .12f * k.g.f();
        if (k.g.chance(.75f)) bar(p, f, x - .13f, x + .13f, .90f, .90f + h, -.40f, -.12f, kPaper * k.g.in(.8f, 1.0f), 0);
        if (k.g.chance(.55f)) crate(p, f, x - .15f, x + .15f, .24f, .24f + .1f + .2f * k.g.f(), -.2f, .2f, kCard * k.g.in(.8f, 1.1f), kNoFoot);
    }
    papers(p, f, .2f, .90f, .22f, 5, 3);
    k.solid(f, -1.1f, 1.1f, 0, .90f, -.5f, .5f);
}
void transformer(Storey& k, const Face& f, float high) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(q.of(K::Pavement), f, -1.0f, 1.0f, 0, .14f, -.55f, .55f, kConcrete, kNoFoot);
    crate(m, f, -.80f, .80f, .14f, 1.55f, -.38f, .38f, kSage * 1.1f, kNoFoot);
    for (int i = 0; i < 9; ++i) { const float x = -.72f + .18f * (float)i; for (float z : { -.50f, .38f }) crate(m, f, x - .02f, x + .02f, .25f, 1.40f, z, z + .12f, kSage * .9f, kNoFoot); }      // cooling fins
    for (float x : { -.45f, 0.0f, .45f }) {                      // three phases, up to the ceiling
        lathe(m, f.at(x, 1.55f, 0), { { .09f, 0 }, { .05f, .05f }, { .09f, .09f }, { .05f, .14f }, { .08f, .18f }, { .03f, .26f } }, Vec3(.34f, .16f, .10f), 10);
        rod(m, f.at(x, 1.80f, 0), f.at(x, high, 0), .018f, .018f, Vec3(.72f, .40f, .24f), 6);
    }
    k.solid(f, -1.0f, 1.0f, 0, 1.6f, -.55f, .55f, Surface::Metal);
}
}

void mailRoom(Storey& k, int room, int way) {
    inRows(k, room, way, 3.4f, [&](const Face& at) { sortingTable(k, at); });
    const Face f = k.wall(room, across(way));
    NyPart& q = k.part(shifted(f, .5f * f.len));
    Mesh &m = q.of(K::Wood), &p = q.of(K::Plaster);
    // A wall of pigeonholes, one for each floor, over a bench.
    const float a = .15f, b = std::min(f.len - .15f, a + 5.4f);
    const int cols = std::max(4, (int)((b - a) / .30f)), rows = 5;
    bar(m, f, a, b, .84f, .90f, 0, .72f, kOak, 0);
    for (float x : { a + .06f, .5f * (a + b), b - .06f }) crate(m, f, x - .04f, x + .04f, 0, .84f, .04f, .66f, kOak * .8f, kNoFoot);
    panel(m, f, a, b, 1.02f, 2.10f, .01f, kWalnut * .6f);
    for (int c = 0; c <= cols; ++c) { const float x = lerpf(a, b, (float)c / (float)cols); bar(m, f, x - .008f, x + .008f, 1.02f, 2.10f, 0, .30f, kOak, 0); }
    for (int r = 0; r <= rows; ++r) { const float y = 1.02f + 1.08f * (float)r / (float)rows; bar(m, f, a, b, y - .008f, y + .008f, 0, .30f, kOak, 0); }
    for (int c = 0; c < cols; ++c) for (int r = 0; r < rows; ++r) {
        const float x = lerpf(a, b, ((float)c + .5f) / (float)cols), y = 1.03f + 1.08f * (float)r / (float)rows, h = .10f * k.g.f();
        if (h > .02f) bar(p, f, x - .10f, x + .10f, y, y + h, .03f, .26f, kPaper * k.g.in(.8f, 1.0f), 0);
    }
    k.solid(f, a, b, 0, .90f, 0, .72f);
    k.solid(f, a, b, 1.0f, 2.1f, 0, .30f);
    papers(p, f, .5f * (a + b), .90f, .45f, 8, 3);
    TowerSpot& s = k.spot(f, lerpf(a, b, .3f), 1.08f, FolkAct::Shelf, TowerUse::Work, "mail clerk", true);
    s.from = 7; s.to = 16; s.table = .9f;
    k.spot(f, lerpf(a, b, .8f), 1.08f, FolkAct::Counter, TowerUse::Work, "mail clerk", true).table = .9f;
    k.act(f, lerpf(a, b, .55f), 1.15f, TowerAct::Sort, "Sort the mail", 0, .9f);
    const Face o = k.wall(room, (way + 1) & 3);
    if (o.len > 3.4f) parcels(k.w, o, .4f, o.len - 1.6f, .7f, 1.4f, 7);
    for (int i = 0; i < 3; ++i) sack(k.w, f, std::min(b + .5f + .45f * (float)i, f.len - .35f), 1.7f + .1f * (float)i, .26f, kCard * 1.1f, "MAIL");
    k.troughs(room, 2.8f, 75);
}
void switchRoom(Storey& k, int room, int way) {
    inRows(k, room, way, 4.2f, [&](const Face& at) { transformer(k, at, k.ceiling(room)); });
    const Face f = k.wall(room, across(way));
    NyPart& q = k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    const int n = std::max(2, (int)((f.len - .4f) / .85f));
    const float w = (f.len - .3f) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float a = .15f + w * (float)i;
        bar(m, f, a + .01f, a + w - .01f, .06f, 2.05f, .02f, .48f, kSage * 1.35f * (1.0f - .04f * (float)(i & 1)), kNoFoot);
        bar(m, f, a + .06f, a + w - .06f, .20f, 1.95f, .48f, .495f, kSage * 1.6f, 0);
        for (int r = 0; r < 6; ++r) for (int c = 0; c < 2; ++c) bar(m, f, a + .16f + .30f * (float)c * w, a + .24f + .30f * (float)c * w, .55f + .16f * (float)r, .63f + .16f * (float)r, .495f, .52f, kBlack, 0);
        gauge(q, shifted(f, 0, .5f), a + .5f * w, 1.72f, 0, .09f);
        bar(q.glow, f, a + .12f, a + .16f, 1.70f, 1.74f, .495f, .505f, i % 3 ? kNeonGreen * .5f : kNeonGold * .6f, 0);
    }
    bar(m, f, .5f * f.len - .05f, .5f * f.len + .05f, 1.02f, 1.36f, .50f, .66f, kRed, 0);
    signOver(k.w, f, .5f * f.len, 2.2f, .10f, "DANGER   HIGH VOLTAGE", kGold, kBlack);
    k.solid(f, .1f, f.len - .1f, 0, 2.05f, 0, .5f, Surface::Metal);
    k.act(f, .5f * f.len, 1.1f, TowerAct::Breaker, "Pull the main switch", 0, .8f);
    k.spot(f, .5f * f.len + .9f, 1.2f, FolkAct::Stand, TowerUse::Patrol, "engineer", true);
    k.troughs(room, 3.2f, 60);
}
void plantRoom(Storey& k, int room, int way) {
    const Box3 b = k.box(room);
    const bool longU = b.u1 - b.u0 > b.v1 - b.v0;
    const float len = longU ? b.u1 - b.u0 : b.v1 - b.v0, wide = longU ? b.v1 - b.v0 : b.u1 - b.u0;
    // Two boilers or fans down the middle, tanks on the far wall, pipes over it all.
    const int n = std::max(1, (int)((len - 2.6f) / 2.6f));
    const float c = .5f * wide;
    for (int i = 0; i < n && wide > 3.6f; ++i) {
        const float s = 1.6f + (len - 3.2f) * ((float)i + .5f) / (float)n;
        const Face f = longU ? k.at(b.u0 + s, b.v0 + c, kToFront) : k.at(b.u0 + c, b.v0 + s, kToRight);
        NyPart& q = k.part(f);
        Mesh& m = q.of(K::Metal);
        crate(q.of(K::BoardConcrete), f, -.95f, .95f, 0, .14f, -.62f, .62f, kConcrete, kNoFoot);
        if (i & 1) {                                            // a pump
            rod(m, f.at(-.75f, .55f, 0), f.at(.1f, .55f, 0), .28f, .28f, kSage * 1.4f, 14);
            rod(m, f.at(.1f, .55f, 0), f.at(.55f, .55f, 0), .16f, .16f, kSteel, 10);
            ball(m, f.at(.62f, .55f, 0), Vec3(.27f, .30f, .27f), kRed, 6, 12);
            rod(m, f.at(.62f, .8f, 0), f.at(.62f, b.y1 - k.y - .2f, 0), .07f, .07f, kRed, 8);
        } else {                                                // a boiler
            rod(m, f.at(-.85f, .86f, 0), f.at(.85f, .86f, 0), .56f, .56f, kSlate * 2.0f, 18);
            for (float x : { -.86f, .86f }) rod(m, f.at(x - .02f, .86f, 0), f.at(x + .02f, .86f, 0), .50f, .50f, kIron * 2.0f, 18);
            for (float x : { -.5f, .5f }) crate(m, f, x - .06f, x + .06f, .14f, .5f, -.4f, .4f, kIron * 2.0f);
            gauge(q, shifted(f, 0, .565f), .25f, 1.0f, 0, .08f);
            rod(m, f.at(-.3f, 1.4f, 0), f.at(-.3f, b.y1 - k.y - .15f, 0), .12f, .12f, kSteel * .8f, 10);
        }
        k.solid(f, -.95f, .95f, 0, 1.4f, -.6f, .6f, Surface::Metal);
    }
    const Face w = k.wall(room, across(way));
    for (int i = 0; i < 3; ++i) {
        const float d = .10f + .11f * (float)i, y = 2.15f + .13f * (float)i;
        pipeRun(k.w, { w.at(.1f, y, d), w.at(w.len - .1f, y, d) }, .035f + .012f * (float)i, i == 0 ? kRed : i == 1 ? kSage * 1.8f : kSteel);
    }
    k.spot(w, .6f * w.len, .6f, FolkAct::OnHips, TowerUse::Patrol, "engineer");
    k.act(w, .3f * w.len, .75f, TowerAct::Read, "Read the engineer's log", 300 + k.n, 1.0f);
    k.troughs(room, 3.4f, 70);
}
void guardRoom(Storey& k, int room, int way) {
    const Face f = k.wall(room, across(way));
    // The back wall is screens: every one a door or a corridor of this house.
    for (int r = 0; r < 2; ++r) for (int c = 0; c < std::min(4, (int)(f.len / .75f)); ++c) monitorOn(k.w, f, .5f * f.len + .70f * ((float)c - .5f * (float)(std::min(4, (int)(f.len / .75f)) - 1)), 1.10f + .46f * (float)r, .62f, .08f, (r * 4 + c) % 6);
    const Face d = turnedBack(shifted(f, .5f * f.len, .30f));
    NyPart& q = k.part(d);
    const float a = std::min(1.5f, .5f * f.len - .3f);
    crate(q.of(K::Metal), d, -a, a, .72f, .76f, -.95f, -.25f, kSlate * 2, 0);
    k.solid(d, -a, a, 0, .76f, -.95f, -.25f);
    for (float x : { -.5f * a, .5f * a }) {
        const Face c = turnedBack(shifted(d, x, -1.40f));
        const Face sits{ c.o, c.r * -1.0f, c.n * -1.0f, 0 };
        deskChair(k.w, sits, kBlack);
        TowerSpot& s = k.spot(sits, 0, 0, FolkAct::SitTable, TowerUse::Post, "guard");
        s.table = .76f; s.from = x < 0 ? 7.0f : 19.0f; s.to = x < 0 ? 19.0f : 7.0f;
    }
    k.act(f, .5f * f.len, 1.95f, TowerAct::Computer, "Look at the screens", 900, .8f);
    const Face s = k.wall(room, (way + 1) & 3);
    if (s.len > 3.0f) lockers(k.w, s, .4f, std::min(5, (int)((s.len - 1.9f) / .36f)), kNavy * 2.2f);
    k.troughs(room, 2.8f, 60);
}
void lockerRoom(Storey& k, int room, int way, const Vec3& col) {
    const Face a = k.wall(room, (way + 1) & 3), b = k.wall(room, (way + 3) & 3), f = k.wall(room, across(way));
    lockers(k.w, a, .3f, std::max(1, (int)((a.len - 1.6f) / .36f)), col);
    lockers(k.w, b, 1.35f, std::max(1, (int)((b.len - 1.7f) / .36f)), col);
    if (f.len > 3.6f) {
        const Box3& r = k.box(room);
        const Face m = k.at(.5f * (r.u0 + r.u1), .5f * (r.v0 + r.v1), way & 1 ? kToFront : kToRight);
        const float h = std::min(1.2f, .5f * a.len - 1.4f);
        if (h > .5f) { bench(k.w, m, -h, h, kOak, false); k.spot(m, .3f, .30f, FolkAct::Sit, TowerUse::Chat, "changing shifts"); }
    }
    k.spot(a, .4f * a.len, .85f, FolkAct::Shelf, TowerUse::Chat, "changing shifts", true);
    k.troughs(room, 3.0f, 60);
}
void canteen(Storey& k, int room, int way, bool kitchen) {
    const Box3 b = k.box(room);
    const Face f = k.wall(room, across(way));
    float used = .2f;
    if (kitchen) {                                              // the line: trays, hot plates, the till
        const Face c = shifted(f, 0, 2.05f);
        const float x0 = .4f, x1 = f.len - 1.3f;
        buffet(k.w, c, x0, x1, .92f, .70f, K::Brushed, kSteel, kSteel * 1.1f, std::max(3, (int)((x1 - x0) / 1.1f)));
        NyPart& q = k.part(shifted(c, .5f * f.len));
        for (float x = x0 + .4f; x < x1 - .5f; x += .55f) {
            crate(q.of(K::Brushed), c, x, x + .46f, .92f, .95f, -.58f, -.14f, kSteel * .6f, 0);
            crate(q.of(K::Plaster), c, x + .03f, x + .43f, .94f, .965f, -.55f, -.17f, lerp(Vec3(.52f, .22f, .05f), Vec3(.22f, .34f, .07f), k.g.f()), 0);
        }
        pipeRun(k.w, { c.at(x0, .82f, .22f), c.at(x1, .82f, .22f) }, .018f, kChrome);
        till(q, c, x1 - .3f, .92f, -.3f);
        buffet(k.w, shifted(f, 0, .62f), x0, x1, .90f, .60f, K::Brushed, kSteel * .9f, kSteel, 4);
        for (float x : { lerpf(x0, x1, .25f), lerpf(x0, x1, .7f) }) { TowerSpot& s = k.spot(c, x, -1.02f, FolkAct::Cook, TowerUse::Work, "cook"); s.from = 6.5f; s.to = 15.5f; s.table = .92f; }
        k.act(c, lerpf(x0, x1, .5f), .6f, TowerAct::Vend, "Take a tray", 3, 1.2f);
        k.act(turnedBack(c), -(x0 + .5f * (x1 - x0)), 1.02f, TowerAct::Cook, "Work the hot plates", 0, .8f);
        used = 3.2f;
    }
    // Tables over what is left.
    const float wide = wideOf(k, room, way), deep = deepOf(k, room, way), y0 = 1.5f, y1 = deep - used - .75f;
    const int nx = std::max(1, (int)((wide - .8f) / 2.5f)), ny_ = std::max(1, (int)((y1 - y0) / 2.15f));
    const Face w = k.wall(room, way);
    for (int i = 0; i < nx; ++i) for (int j = 0; j < ny_; ++j) {
        const float x = wide * ((float)i + .5f) / (float)nx, d = lerpf(y0, y1, ((float)j + .5f) / (float)ny_);
        if (y1 - y0 < 1.6f) continue;
        const Face t = shifted(w, x, d);
        NyPart& q = k.part(t);
        crate(q.of(K::Paper), t, -.60f, .60f, .71f, .745f, -.38f, .38f, kPaper, 0);
        rod(q.of(K::Brushed), t.at(0, 0, 0), t.at(0, .71f, 0), .04f, .04f, kSteel, 8);
        k.solid(t, -.56f, .56f, 0, .745f, -.34f, .34f);
        spotsAround(k, t, .60f, .38f, 2, false, Seat::Shell, j & 1 ? Vec3(.48f, .16f, .06f) : kSage, FolkAct::SitEat, TowerUse::Lunch, "at lunch");
    }
    const Face s = k.wall(room, (way + 1) & 3);
    vending(k, s, std::max(.6f, s.len - 1.9f), 0);
    (void)b;
    k.troughs(room, 2.8f, 80);
}
void loadingDock(Storey& k, int room) {
    const Face f = k.wall(room, 2), l = k.wall(room, 3);
    parcels(k.w, f, .4f, std::min(4.2f, f.len - 5.0f), 1.0f, 1.7f, 23);
    if (l.len > 3.4f) rack(k, l, 1.3f, l.len - 1.4f, 2.2f, .55f, 0);
    const Face t = shifted(f, .55f * f.len, 2.0f);
    trolley(k.w, t, kSteel, 2);
    const Face c = k.wall(room, 0);
    clockOn(k.w, c, .62f * c.len, 2.1f, .18f);
    TowerSpot& s = k.spot(f, .45f * f.len, 1.7f, FolkAct::Bags, TowerUse::Work, "porter", true);
    s.from = 6; s.to = 15;
    TowerSpot& g = k.spot(k.wall(room, 1), .28f * k.wall(room, 1).len, .7f, FolkAct::Stand, TowerUse::Post, "guard");
    g.from = 6; g.to = 20;
    k.act(f, 1.6f, 1.5f, TowerAct::Sort, "Carry parcels up to the floors", 1, 1.1f);
    k.troughs(room, 3.6f, 80);
}

} } // namespace pm::nytower
