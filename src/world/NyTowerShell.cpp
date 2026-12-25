// NyTowerShell.cpp - what of the twelve towers the street sees: the walls and roofs that
// towerOpen took away from the layout, and the fronts of the ground floors with their
// doors. The panes of the upper windows are still the layout's own.
//
// The front has real holes where the ground storey's lobby has them. From farther than
// that storey is kept (src/game/Towers), a dark sheet closes them: buildNyTowerShut.
#include "NyTowerKit.h"
#include <cmath>

namespace pm {
using namespace nytower;
using namespace nymesh;

namespace {
struct FrontLook { K skin; Vec3 stone, base, metal; bool classical; const char* over; };
FrontLook lookOf(TowerKind k) {
    switch (k) {
    case TowerKind::Offices:    return { K::Stone, kLime, kGranite, kBronze, true, "" };
    case TowerKind::Trading:    return { K::Stone, kGranite * 1.2f, kBlack, kSteel, false, "" };
    case TowerKind::GrandHotel: return { K::Stone, kLime * 1.05f, kLimeDark, kBrass, true, "" };
    case TowerKind::CheapHotel: return { K::Brick, kBrickDark * 1.3f, kGranite, kIron * 2.0f, false, "ROOMS BY DAY OR WEEK" };
    case TowerKind::Newspaper:  return { K::Stone, kLimeDark * 1.1f, kGranite, kBronze, true, "ALL THE CITY EVERY MORNING" };
    case TowerKind::LawFirm:    return { K::Stone, kGranite * 1.7f, kGranite, kBronze, false, "" };
    case TowerKind::Studio:     return { K::Stone, kMarble * .75f, kBlack, kSteel, false, "TELEVISION AND RECORDS" };
    case TowerKind::Hospital:   return { K::Stone, kMarble * .9f, kGranite, kSteel, false, "WARDS AND CLINICS" };
    case TowerKind::GrandFlats: return { K::Stone, kLime, kLimeDark, kBrass, true, "" };
    case TowerKind::PlainFlats: return { K::Brick, kBrickBuff, kGranite, kIron * 2.0f, false, "" };
    case TowerKind::Lofts:      return { K::Brick, kBrick * 1.1f, kGranite, kIron * 1.6f, false, "CUTTERS  TRIMMERS  SHOWROOMS" };
    default:                    return { K::Stone, kConcrete, kConcrete * .8f, kSteel, false, "" };
    }
}
// Whether the ground floor's wall on this side can be seen: not where a neighbour leans on it.
void blindWall(Site& s, const Face& f, const FrontLook& l, float y0, float y1, const std::vector<Gap>& ways) {
    holed(s.of(l.skin), f, 0, f.len, y0, y1, ways, 0, l.stone);
    const int bays = std::max(3, (int)std::lround(f.len / 5.6f));
    const float step = f.len / (float)bays;
    SimpleMeshData &m = s.fine.at(f.at(.5f * f.len, 0, 0)).of(K::Metal), &st = s.fine.at(f.at(.5f * f.len, 0, 0)).of(l.skin);
    for (int i = 0; i < bays; ++i) {
        const float a = step * (float)i + .75f, b = a + step - 1.5f;
        bool clear = true;
        for (const Gap& g : ways) clear = clear && (g.x1 < a - .2f || g.x0 > b + .2f);
        if (!clear) continue;
        // A shut window of the stores behind: a grating over dark glass.
        panel(m, f, a, b, 1.5f, 3.05f, .012f, kGlassTint);
        for (float x = a + .3f; x < b; x += .45f) bar(m, f, x - .012f, x + .012f, 1.5f, 3.05f, .02f, .05f, l.metal, kNoEnds);
        bar(st, f, a - .12f, b + .12f, 1.36f, 1.5f, 0, .14f, l.stone * .95f);
        bar(st, f, a - .12f, b + .12f, 3.05f, 3.28f, 0, .09f, l.stone * .95f);
    }
    bar(s.of(K::Stone), f, 0, f.len, 0, .62f, 0, .07f, l.base, kNoFoot);
}

void frontOf(Site& s, const TowerAt& t) {
    const FrontLook l = lookOf(t.kind);
    const float w = t.plan.w, D = t.plan.deep, top = kTowerGround;
    const Face f = t.plan.wall(0, 0, w, 0, D);
    std::vector<Gap> gaps;
    for (const TowerFront& q : towerFront(t)) gaps.push_back({ q.a, q.b, q.door ? 0.0f : q.y0 + kFoot, q.y1 + kFoot });
    holed(s.of(l.skin), f, 0, w, 0, top, gaps, 0, l.stone);
    NyPart& near_ = s.fine.at(f.at(.5f * w, 0, 0));
    SimpleMeshData &m = near_.of(K::Metal), &st = near_.of(l.skin);
    for (const Gap& g : gaps) reveal(st, f, g, .14f, l.stone * .92f, g.y0 > .1f);
    // Plinth between the doors, a course over the openings, a cornice under the first row of windows.
    float from = 0;
    for (const TowerFront& q : towerFront(t)) if (q.door) { bar(s.of(K::Stone), f, from, q.a - .02f, 0, .55f, 0, .08f, l.base, kNoFoot); from = q.b + .02f; }
    bar(s.of(K::Stone), f, from, w, 0, .55f, 0, .08f, l.base, kNoFoot);
    moulding(s.of(K::Stone), f, 0, w, 3.62f, l.classical ? cornice(.42f, .38f) : std::vector<Pt>{ { 0, 0 }, { .16f, 0 }, { .16f, .30f }, { 0, .36f } }, l.stone * 1.05f, 0, 0);
    if (l.classical) dentils(near_.of(K::Stone), f, .2f, w - .2f, 3.52f, .10f, .13f, .13f, 0, .12f, l.stone);
    // Piers between the bays.
    const std::vector<TowerFront> all = towerFront(t);
    for (size_t i = 0; i + 1 < all.size(); ++i) {
        const float a = all[i].b, b = all[i + 1].a;
        if (b - a < .5f) continue;
        bar(st, f, a + .06f, b - .06f, .55f, 3.52f, 0, .10f, l.stone * 1.04f, kNoFoot);
        if (l.classical) bar(st, f, a, b, 3.36f, 3.52f, 0, .15f, l.stone * 1.08f);
    }
    // A step for each door, and a lamp beside it.
    float lo = w, hi = 0;
    for (const TowerFront& q : all) if (q.door) {
        lo = std::min(lo, q.a); hi = std::max(hi, q.b);
        bar(s.of(K::Stone), f, q.a - .15f, q.b + .15f, 0, kFoot, -.02f, .32f, l.base * 1.2f, kNoFoot);
        const float c = .5f * (q.a + q.b), h = .5f * (q.b - q.a) + .15f;
        const Vec3 p = f.at(c, .5f * kFoot, .16f);
        s.out.solid(p, Vec3(std::fabs(f.r.x) * h + std::fabs(f.n.x) * .16f, .5f * kFoot, std::fabs(f.r.z) * h + std::fabs(f.n.z) * .16f));
    }
    for (float x : { lo - 1.0f, hi + 1.0f }) lantern(s, f, x, 2.35f, l.classical ? .42f : .30f, l.metal);
    const float mid = .5f * w;
    const float size = std::min(.50f, (hi - lo + 7.0f) / std::max(1.0f, textWidth(t.name, 1.0f)));
    if (t.kind == TowerKind::Site) return;                     // a hoarding with a gate, not a front: SiteYard draws it
    if (t.kind == TowerKind::Lofts || t.kind == TowerKind::PlainFlats) letters(m, f, mid, 3.20f, std::min(.30f, size), t.name, .05f, l.metal * 2.0f);
    else {
        canopy(s, f, lo - .5f, hi + .5f, 3.18f, t.kind == TowerKind::GrandHotel ? 3.0f : 1.7f, l.metal);
        letters(m, f, mid, 4.24f, size, t.name, .10f, l.metal * (l.classical ? 2.4f : 1.3f));
    }
    if (*l.over) written(m, f, mid, 4.24f - .5f * size, .16f, hi - lo + 9, l.over, .08f, kPaper);
    if (t.kind == TowerKind::CheapHotel) {
        NyPart& q = near_;
        for (int i = 0; i < 5; ++i) letters(q.glow, f, w - 2.4f, 9.6f - .9f * (float)i, .7f, std::string(1, "HOTEL"[i]), 1.0f, kNeonRed);
        bar(m, f, w - 2.8f, w - 2.0f, 5.7f, 10.5f, .35f, .95f, kBlack);
    }
    if (t.kind == TowerKind::GrandHotel || t.kind == TowerKind::Newspaper || t.kind == TowerKind::Hospital) {
        for (float x : { lo - 3.2f, hi + 3.2f }) flagpole(s, f.at(x, 4.6f, .2f), 3.2f, t.kind == TowerKind::GrandHotel ? Vec3(.10f, .16f, .30f) : kRed, kPaper);
    }
}

// The hoarding round the building site: boards, a gate standing open, a board with the names.
void hoarding(Site& s, const TowerAt& t) {
    const Face f = t.plan.wall(0, 0, t.plan.w, 0, t.plan.deep);
    NyPart& q = s.fine.at(f.at(.5f * t.plan.w, 0, 0));
    const std::vector<TowerFront> all = towerFront(t);
    for (const TowerFront& o : all) {
        if (o.door) { bar(q.of(K::Metal), f, o.a - .12f, o.a, 0, 2.7f, .02f, .16f, kRed, kNoFoot); bar(q.of(K::Metal), f, o.b, o.b + .12f, 0, 2.7f, .02f, .16f, kRed, kNoFoot); continue; }
        const int boards = std::max(1, (int)((o.b - o.a) / .6f));
        for (int i = 0; i < boards; ++i) {
            const float a = o.a + (o.b - o.a) * (float)i / (float)boards, b = o.a + (o.b - o.a) * (float)(i + 1) / (float)boards;
            panel(q.of(K::Wood), f, a + .01f, b - .01f, .62f, 2.5f, .05f + .012f * (float)(i & 1), Vec3(.10f, .22f, .32f) * (.85f + .1f * (float)(i % 3)));
        }
    }
    sign(*std::make_unique<Inside>(s), f, .28f * t.plan.w, 2.7f, .28f, "ONE LARCH PLACE  -  OPENING IN SPRING", kPaper, kNavy, false);
    sign(*std::make_unique<Inside>(s), f, .74f * t.plan.w, 2.7f, .20f, "HARD HATS BEYOND THIS POINT", kGold, kBlack, false);
}

void bodiesOf(Site& s, const TowerAt& t) {
    const Vec3 roofCol = kRoof;
    const Vec3 c = towerCore(t);
    using namespace towercore;
    for (size_t i = 0; i < t.bodies.size(); ++i) {
        const TowerBody& b = t.bodies[i];
        if (!b.open)
            for (int k = 0; k < 4; ++k) panel(s.of(t.skin), t.plan.wall(k, b.u0, b.u1, b.v0, b.v1), 0, k & 1 ? b.v1 - b.v0 : b.u1 - b.u0, b.y0, b.y1, 0, t.tint);
        // The roof, or the ledge round the body that stands on it.
        std::vector<NyRect> cut;
        if (i + 1 < t.bodies.size()) { const TowerBody& n = t.bodies[i + 1]; cut.push_back({ n.u0, n.v0, n.u1, n.v1 }); }
        else cut.push_back({ c.x + kStairB0, c.z - kInV, c.x + kStairB1, c.z + kInV });      // the stair comes up here
        for (const NyRect& r : nyWithout({ b.u0, b.v0, b.u1, b.v1 }, cut))
            facing(s.of(K::Stone), kUp, t.plan.at(r.x0, b.y1, r.z0), t.plan.at(r.x1, b.y1, r.z0), t.plan.at(r.x1, b.y1, r.z1), t.plan.at(r.x0, b.y1, r.z1), roofCol);
    }
}
}

void buildNyTowerShell(NyDetail& out) {
    for (const TowerAt& t : towers()) {
        if (!t.found) continue;
        Site s(out, t.plan, 77u + (uint32_t)t.kind);
        bodiesOf(s, t);
        frontOf(s, t);
        if (t.kind == TowerKind::Site) hoarding(s, t);
        const FrontLook l = lookOf(t.kind);
        for (int k = 1; k < 4; ++k) {
            const Face f = t.plan.wall(k, 0, t.plan.w, 0, t.plan.deep);
            std::vector<Gap> ways;
            float v0 = 0, v1 = 0;
            if (k == 1 && towerSideDoor(t, v0, v1)) {
                ways.push_back({ v0, v1, 0, kSideDoorHigh + kFoot });
                reveal(s.of(l.skin), f, ways[0], .14f, l.stone * .9f);
                letters(s.fine.at(f.at(v0, 0, 0)).of(K::Metal), f, .5f * (v0 + v1), 3.0f, .20f, "DELIVERIES", .02f, kPaper);
                const Vec3 p = f.at(.5f * (v0 + v1), .5f * kFoot, .2f);
                bar(s.of(K::Stone), f, v0 - .1f, v1 + .1f, 0, kFoot, -.02f, .4f, l.base * 1.2f, kNoFoot);
                s.out.solid(p, Vec3(std::fabs(f.r.x) * .5f * (v1 - v0) + std::fabs(f.n.x) * .2f, .5f * kFoot, std::fabs(f.r.z) * .5f * (v1 - v0) + std::fabs(f.n.z) * .2f));
            }
            blindWall(s, f, l, 0, kTowerGround, ways);
        }
        s.out.labels.push_back({ t.name, t.plan.at(.5f * t.plan.w, 0, -1), 2 });
    }
}

// The same openings closed: glass with a dim light behind it, for whoever is too far off to look in.
void buildNyTowerShut(int tower, NyPart& q) {
    const TowerAt& t = towers()[(size_t)tower];
    if (!t.found) return;
    const Face f = t.plan.wall(0, 0, t.plan.w, 0, t.plan.deep);
    for (const TowerFront& o : towerFront(t)) {
        const float y0 = o.door ? 0.0f : o.y0 + kFoot;
        panel(q.of(K::Metal), f, o.a, o.b, y0, o.y1 + kFoot, -.13f, kGlassTint);
        panel(q.glow, f, o.a + .05f, o.b - .05f, y0 + .05f, o.y1 + kFoot - .05f, -.125f, kRoom);
    }
    float v0 = 0, v1 = 0;
    if (towerSideDoor(t, v0, v1)) panel(q.of(K::Metal), t.plan.wall(1, 0, t.plan.w, 0, t.plan.deep), v0, v1, 0, kSideDoorHigh + kFoot, -.13f, kIron * 1.5f);
}

} // namespace pm
