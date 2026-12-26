// TradeSites.cpp - see TradeSites.h.
#include "TradeSites.h"
#include "PlanLand.h"
#include "Shops.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
// A stretch near a point with so much room across it. The same answer every time.
bool ground(IncidentGround& g, IncidentSpot kind, const Vec3& near_, float room, uint32_t seed, const std::vector<TradeSpot>& taken, IncidentPlace& out) {
    uint32_t rng = tradeMix(seed) | 1u;
    for (int ring = 0; ring < 4; ++ring)
        for (int go = 0; go < 40; ++go) {
            IncidentPlace p;
            if (!g.find(kind, near_, 0.0f, 70.0f + 90.0f * (float)ring, rng, p) || p.toWall + p.toKerb < room || std::fabs(p.at.y) > .6f) continue;
            // Along the whole length of the thing, not only in its middle.
            bool clear = true;
            for (float a : { -1.5f, -.75f, 0.0f, .75f, 1.5f }) for (float i : { -.8f, 0.0f, .8f }) clear = clear && g.free(p.p(a, i * std::min(p.toWall, 1.6f)), .25f);
            for (const TradeSpot& t : taken) clear = clear && (!t.placed || lengthXZ(t.thing - p.at) > 14.0f);
            if (!clear) continue;
            out = p;
            return true;
        }
    return false;
}
Cents priced(int base, float by, uint32_t seed) {
    TradeRand r(seed);
    return dollars(std::floor((double)base * by * r.in(.92f, 1.08f) / 10.0 + .5) * 10.0);
}
}

void TradeSites::firm(int id, FirmKind k, const char* name, const char* street, float foot, float purse, float offices, float homes, float night, float visitors, const Vec3& near_, IncidentGround* g, const NyDetail* d) {
    const FirmInfo& f = firmInfo(k);
    TradeSpot s;
    s.site.id = id; s.site.kind = k; s.site.name = name; s.site.street = street;
    s.site.foot = foot; s.site.purse = purse; s.site.offices = offices; s.site.homes = homes; s.site.night = night; s.site.visitors = visitors;
    // Where more people pass and have more on them, the ground costs more: nearly as much more as it is worth.
    const float good = std::pow(foot, .85f) * std::pow(purse, .7f);
    s.site.price = priced(f.price, good, tradeKey(name));
    s.site.rent = priced(f.rent * 10, good, tradeKey(name) + 1u) / 10 / 100 * 100;
    IncidentPlace p;
    if (k == FirmKind::Bodega || k == FirmKind::Bar) {
        // The nearest counter of the kind, and its name is the shop's.
        const NyPlace* best = nullptr;
        float most = 1e9f;
        const int want = (int)(k == FirmKind::Bar ? ShopKind::Bar : ShopKind::Deli);
        if (d) for (const NyPlace& q : d->places) {
            if (q.use != NyUse::Shop || q.id != want || shop(q.name)) continue;
            const float a = lengthXZ(q.pos - near_);
            if (a < most) { most = a; best = &q; }
        }
        if (best) {
            s.shop = s.site.name = best->name;
            s.at = best->pos; s.radius = best->radius; s.yaw = best->yaw; s.inside = s.placed = true;
            const Vec3 to(std::sin(best->yaw), 0, std::cos(best->yaw));       // toward the counter
            s.thing = s.at + to * .7f; s.behind = s.at + to * 1.5f;
            s.queue = s.at - to * .2f; s.along = to * -1.0f;
            if (g && g->ready()) { uint32_t r = 7u + (uint32_t)id; for (int i = 0; i < 30 && !s.hasRoad; ++i) if (g->find(IncidentSpot::Kerb, s.at, 0, 45, r, p)) { s.road = p.road; s.roadYaw = p.roadYaw; s.hasRoad = true; } }
        }
    } else if (k == FirmKind::Garage) {
        // Where a job is given in a workshop: the nearest such desk to the point.
        const NyPlace* best = nullptr;
        float most = 60.0f;
        if (d) for (const NyPlace& q : d->places) { const float a = lengthXZ(q.pos - near_); if (q.use == NyUse::Work && a < most) { most = a; best = &q; } }
        if (best) {
            const Vec3 to(std::sin(best->yaw), 0, std::cos(best->yaw)), side(to.z, 0, -to.x);
            s.at = best->pos + side * 1.6f; s.yaw = best->yaw; s.inside = s.placed = true; s.radius = 1.3f;
            s.thing = s.at + to * .7f; s.behind = s.at + to * 1.3f; s.queue = s.at - to * .4f; s.along = side;
        }
    } else if (g && g->ready()) {
        const bool hut = k == FirmKind::CabFirm;
        if (ground(*g, hut ? IncidentSpot::Wall : IncidentSpot::Pavement, near_, hut ? 3.0f : 3.1f, tradeKey(name), m_all, p)) {
            const Vec3 in = p.in, out = in * -1.0f;
            if (hut) {                                 // its back to the houses, its window to the kerb
                s.thing = p.p(0, p.toWall + .30f - .85f); s.yaw = p.yawOut();
                s.at = s.thing + out * 1.45f; s.behind = s.thing - out * .1f; s.queue = s.thing + out * 1.5f + p.along * 1.0f; s.along = p.along;
            } else {                                   // its back to the road, its counter to the houses
                const float deep = k == FirmKind::NewsStand ? .70f : .95f;
                s.thing = p.p(0, -p.toKerb - .15f + deep); s.yaw = p.yawIn();
                s.at = s.thing + in * (k == FirmKind::NewsStand ? 1.35f : 1.0f); s.behind = s.thing - in * (k == FirmKind::NewsStand ? .05f : .72f);
                s.queue = s.at + p.along * .1f; s.along = p.along;
            }
            s.road = p.road; s.roadYaw = p.roadYaw; s.hasRoad = lengthXZ(p.road - p.at) > .5f && lengthXZ(p.road - p.at) < 15.0f;
            s.thing.y = 0; s.at.y = s.behind.y = s.queue.y = p.at.y;
            s.placed = true;
            s.site.street = g->where(p.at);
        }
    }
    m_all.push_back(s);
}

void TradeSites::flat(int id, const char* name, int rooms, float light, float quiet, float dear, const Vec3& near_, IncidentGround* g) {
    TradeSpot s;
    s.isFlat = true;
    FlatSite& f = s.flat;
    f.id = id; f.name = name; f.rooms = rooms; f.light = light; f.quiet = quiet;
    f.price = priced(1500 + 1450 * rooms, dear * (.80f + .25f * light + .20f * quiet), tradeKey(name));
    f.rent = priced(1100 + 570 * rooms, dear * (.80f + .25f * light + .20f * quiet), tradeKey(name) + 1u) / 10 / 100 * 100;
    IncidentPlace p;
    if (g && g->ready() && ground(*g, IncidentSpot::Wall, near_, 1.7f, tradeKey(name), m_all, p)) {
        // The very wall: felt for from the free room outwards.
        float d = p.toWall;
        while (d < p.toWall + 1.0f && g->free(p.p(0, d), .05f)) d += .04f;
        s.thing = p.p(0, d + .02f); s.thing.y = 0; s.yaw = p.yawOut();
        s.at = p.p(0, d - .75f); s.radius = 1.3f; s.queue = s.at; s.along = p.along; s.behind = s.thing;
        s.road = p.road; s.roadYaw = p.roadYaw; s.hasRoad = lengthXZ(p.road - p.at) < 15.0f;
        s.placed = true;
        f.street = g->where(p.at);
    }
    m_all.push_back(s);
}

void TradeSites::init(IncidentGround* g, const NyDetail* d) {
    m_all.clear();
    using K = FirmKind;
    //     id  kind        name                       street                 foot  purse  off  home night visit  near
    firm(1,  K::Cart,      "The onion cart",          "Third Avenue",        1.00f, .95f, .55f, .30f, .15f, .30f, Vec3(430, 0, -200), g, d);
    firm(2,  K::Cart,      "Cart by the green",       "Hamilton Green",      1.10f, 1.00f, .15f, .30f, .10f, .90f, Vec3(-60, 0, 560), g, d);
    firm(3,  K::Cart,      "Courthouse cart",         "the courthouse",      1.05f, 1.10f, .95f, .05f, .05f, .25f, Vec3(-60, 0, -760), g, d);
    firm(4,  K::Cart,      "Boardwalk end cart",      "Kings",               .85f,  .80f, .05f, .60f, .35f, .70f, Vec3(2372, 0, -560), g, d);
    firm(11, K::NewsStand, "Late Edition",            "Madison Avenue",      1.05f, 1.05f, .90f, .20f, .15f, .35f, Vec3(200, 0, -80), g, d);
    firm(12, K::NewsStand, "Terminal News",           "the terminal",        1.30f, 1.00f, .80f, .15f, .30f, .60f, Vec3(-60, 0, -240), g, d);
    firm(13, K::NewsStand, "The Corner Box",          "the West Side",       .85f,  .90f, .25f, .80f, .20f, .10f, Vec3(-330, 0, 60), g, d);
    firm(14, K::NewsStand, "Bridge News",             "Kings",               .90f,  .80f, .30f, .85f, .15f, .10f, Vec3(2160, 0, 340), g, d);
    firm(21, K::Bodega,    "Bodega on Third",         "the Lower East Side", 1.00f, .95f, .45f, .60f, .40f, .15f, Vec3(216, 0, -683), g, d);
    firm(22, K::Bodega,    "Bodega in the west",      "the West Side",       .90f,  .85f, .15f, .95f, .35f, .05f, Vec3(-584, 0, 107), g, d);
    firm(23, K::Bodega,    "Bodega uptown",           "Uptown, west", .95f,  1.10f, .15f, .90f, .20f, .20f, Vec3(-616, 0, 759), g, d);
    firm(24, K::Bodega,    "Bodega in Queens",       "Queens",              .90f,  .75f, .10f, 1.0f, .35f, .10f, Vec3(2905, 0, 1309), g, d);
    firm(31, K::Bar,       "Bar on Third",            "Third Avenue",        1.05f, 1.00f, .10f, .50f, .95f, .50f, Vec3(447, 0, -346), g, d);
    firm(32, K::Bar,       "Bar at the slip",         "the harbour",         1.00f, 1.10f, .50f, .50f, .70f, .20f, Vec3(794, 0, -350), g, d);
    firm(33, K::Bar,       "Bar in Kings",            "Kings",               .85f,  .80f, .10f, .85f, .60f, .15f, Vec3(2372, 0, 450), g, d);
    firm(41, K::Garage,    "Fourth Gear",             "the far west",        1.00f, 1.00f, .60f, .40f, .05f, 0, Vec3(-574, 0, 248), g, d);
    firm(42, K::Garage,    "Duarte Brothers",         "Queens",              1.10f, .82f, .40f, .60f, .05f, 0, Vec3(2448, 0, 1016), g, d);
    firm(51, K::CabFirm,   "Two-Tone Cabs",           "the East Side",       1.05f, 1.00f, .60f, .40f, .70f, .40f, Vec3(630, 0, 80), g, d);
    firm(52, K::CabFirm,   "Parkway Cars",            "Kings",               .85f,  .85f, .25f, .80f, .50f, .15f, Vec3(2540, 0, 560), g, d);
    flat(1001, "One room at the back",       1, .25f, .70f, .80f, Vec3(430, 0, -420), g);
    flat(1002, "Two rooms over the baker's", 2, .55f, .35f, .95f, Vec3(-330, 0, -500), g);
    flat(1003, "Three rooms with a bath",    3, .70f, .60f, 1.05f, Vec3(200, 0, 420), g);
    flat(1004, "The corner flat",            3, .95f, .30f, 1.10f, Vec3(-60, 0, 80), g);
    flat(1005, "Four rooms by the park",     4, .85f, .85f, 1.45f, Vec3(-330, 0, 620), g);
    flat(1006, "Garden floor, Kings",        3, .45f, .90f, .85f, Vec3(2160, 0, 560), g);
    flat(1007, "Under the elevated",         2, .20f, .05f, .60f, Vec3(430, 0, -640), g);
    flat(1008, "Top floor, no lift",         2, 1.0f, .65f, .78f, Vec3(2705, 0, 30), g);
    // relief: found on the plan, kept where they are. What is on a wall or in a box goes with the ground before it.
    if (Land::floor) for (TradeSpot& s : m_all) {
        const float at = landAt(s.at), box = s.isFlat ? at : landAt(s.thing);
        const bool own = s.inside || s.site.kind == FirmKind::Cart;
        s.behind.y += !s.isFlat && own ? landAt(s.behind) : box;
        s.thing.y += box; s.at.y += at;
        s.queue = landUp(s.queue); s.road = landUp(s.road);
    }
}
const TradeSpot* TradeSites::find(int id) const {
    for (const TradeSpot& s : m_all) if (s.id() == id) return &s;
    return nullptr;
}
const TradeSpot* TradeSites::near_(const Vec3& p) const {
    const TradeSpot* best = nullptr;
    float most = 1e9f;
    for (const TradeSpot& s : m_all) {
        if (!s.placed || std::fabs(p.y - s.at.y) > 1.2f) continue;
        const float d = lengthXZ(p - s.at);
        if (d < s.radius && d < most) { most = d; best = &s; }
    }
    return best;
}
const TradeSpot* TradeSites::shop(const std::string& counter) const {
    for (const TradeSpot& s : m_all) if (!s.shop.empty() && s.shop == counter) return &s;
    return nullptr;
}

} // namespace pm
