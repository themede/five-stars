// See NyTowerStorey.h: the list of a tower's storeys, and one of them made.
#include "NyTowerKit.h"
#include <cmath>
#include <cstdio>
#include <iterator>
#include <mutex>

namespace pm {
using namespace nytower;

namespace {
// Asked for by the thread that builds storeys as well as by the game's own.
struct Lists {
    std::mutex lock;
    std::vector<TowerStoreyPlan> of[kTowers];
    int storeys[kTowers] = {};
};
Lists& lists() { static Lists l; return l; }

void write(const TowerAt& t, std::vector<TowerStoreyPlan>& all) {
    all.clear();
    TowerStoreyPlan p;
    p.body = -1; p.y = nyciv::kFoot; p.high = kTowerGround - nyciv::kFoot; p.zone = TowerZone::Public;
    std::snprintf(p.name, sizeof p.name, "LOBBY");
    all.push_back(p);
    for (size_t b = 0; b < t.bodies.size(); ++b)
        for (int i = 0; i < t.bodies[b].floors; ++i) {
            TowerStoreyPlan q;
            q.body = (int)b; q.high = t.bodies[b].step; q.y = t.bodies[b].y0 + q.high * (float)i;
            std::snprintf(q.name, sizeof q.name, "%s FLOOR", ordinal((int)all.size() + 1));
            all.push_back(q);
        }
    TowerStoreyPlan r;
    r.body = (int)t.bodies.size() - 1; r.y = t.top(); r.high = 3.4f; r.zone = TowerZone::Shut;
    std::snprintf(r.name, sizeof r.name, "ROOF");
    all.push_back(r);
    ruleOf(t.kind).plans(t, all);
}
}

const std::vector<TowerStoreyPlan>& towerPlans(int tower) {
    Lists& l = lists();
    const TowerAt& t = towers()[(size_t)tower];
    std::lock_guard<std::mutex> hold(l.lock);
    if (t.found && l.storeys[tower] != t.storeys()) {
        write(t, l.of[tower]);
        l.storeys[tower] = t.storeys();
    }
    return l.of[tower];
}
int towerStoreyAt(int tower, float y) {
    const std::vector<TowerStoreyPlan>& all = towerPlans(tower);
    int n = 0;
    for (size_t i = 0; i < all.size(); ++i) if (all[i].y <= y + .45f) n = (int)i;
    return n;
}

std::unique_ptr<TowerStorey> buildTowerStorey(int tower, int number) {
    if (tower < 0 || tower >= kTowers || !towers()[(size_t)tower].found) return nullptr;
    const TowerAt& t = towers()[(size_t)tower];
    if (number < 0 || number > t.storeys()) return nullptr;
    auto s = std::make_unique<TowerStorey>();
    // The venues' furniture notes who sits at it in a list all threads share.
    static std::mutex one;
    std::lock_guard<std::mutex> hold(one);
    nyven::takeSpots();
    {
        // Works hands its patches over when it goes: nothing is whole before the brace.
        Storey k(t, number, *s);
        if (number == t.storeys()) roofStorey(k);
        else if (number == 0) ruleOf(t.kind).ground(k);
        else ruleOf(t.kind).floor(k);
        k.close();
    }
    for (const NyVenueSpot& v : nyven::takeSpots()) {
        if (v.act != nyven::Act::Sit) continue;                  // who stands and serves, the storey has said itself
        TowerSpot p;
        p.pos = Vec3(v.x, s->y, v.z); p.yaw = v.yaw; p.act = FolkAct::SitEat; p.use = TowerUse::Lunch; p.what = "at lunch";
        p.seat = v.y > s->y + .1f ? v.y - s->y : .46f; p.table = .76f;
        p.seed = (uint32_t)((int)(v.x * 53.0f) * 7919 ^ (int)(v.z * 53.0f)) | 1u;
        p.room = s->roomAt(p.pos + Vec3(0, .5f, 0));
        if (p.room >= 0) s->spots.push_back(p);
    }
    auto take = [](auto& to, auto& from) { to.insert(to.end(), from.begin(), from.end()); from.clear(); };
    take(s->rooms.solids, s->wells.solids);
    take(s->rooms.lamps, s->wells.lamps);
    take(s->rooms.rooms, s->wells.rooms);
    for (TowerDoor& d : s->doors) if (d.room >= 0 && d.room < (int)s->places.size()) d.zone = s->places[(size_t)d.room].zone;
    return s;
}

namespace nytower {
const KindRule& ruleOf(TowerKind k) {
    static const KindRule* const all[kTowers] = { &kOffices, &kTrading, &kGrandHotel, &kCheapHotel, &kNewspaper, &kLawFirm, &kStudio, &kHospital, &kGrandFlats, &kPlainFlats, &kLofts, &kSite };
    return *all[(size_t)k];
}
const char* ordinal(int n) {
    static const char* const low[] = { "GROUND", "FIRST", "SECOND", "THIRD", "FOURTH", "FIFTH", "SIXTH", "SEVENTH", "EIGHTH", "NINTH", "TENTH", "ELEVENTH", "TWELFTH", "THIRTEENTH", "FOURTEENTH",
        "FIFTEENTH", "SIXTEENTH", "SEVENTEENTH", "EIGHTEENTH", "NINETEENTH", "TWENTIETH", "TWENTY-FIRST", "TWENTY-SECOND", "TWENTY-THIRD", "TWENTY-FOURTH", "TWENTY-FIFTH", "TWENTY-SIXTH",
        "TWENTY-SEVENTH", "TWENTY-EIGHTH", "TWENTY-NINTH", "THIRTIETH", "THIRTY-FIRST", "THIRTY-SECOND", "THIRTY-THIRD", "THIRTY-FOURTH", "THIRTY-FIFTH", "THIRTY-SIXTH", "THIRTY-SEVENTH", "THIRTY-EIGHTH", "THIRTY-NINTH", "FORTIETH" };
    return n >= 0 && n < (int)std::size(low) ? low[n] : "UPPER";
}
}

} // namespace pm
