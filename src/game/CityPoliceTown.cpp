// The town as the services know it, and what goes on in it when nobody runs. See CityPoliceWorks.h.
#include "CityPoliceStage.h"
#include "CurbCars.h"
#include "../world/NyRelief.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ---- the cars at the kerbs, which come and go: near the player, every second ----------------------
void CityPolice::kerbs(const CurbCars& curb, const Vec3& eye, float dt) {
    std::vector<ParkedAt>& all = m->parked;
    if (all.size() != curb.places().size()) {
        all.clear();
        for (size_t i = 0; i < curb.places().size(); ++i) {
            const CurbPlace& c = curb.places()[i];
            all.push_back({ Vec3(c.at.x, 0, c.at.z), Vec3(std::sin(c.yaw), 0, std::cos(c.yaw)), 0.5f * c.len, (int)i, false });
        }
        m_kerbIn = 0.0f;
    }
    if ((m_kerbIn -= dt) > 0.0f) return;
    m_kerbIn = 1.0f;
    // relief: not ready for a slope
    for (ParkedAt& p : all) p.here = lengthXZ(p.at - eye) < 130.0f && !NyRelief::raised(p.at, 3.0f) && curb.carAt(p.place).here;
}

// ---- once: where everything is ---------------------------------------------------------------------
void PoliceWorks::survey(const NyDetail* detail) {
    const NewYork& city = ground.city();
    posts.clear(); parked.clear(); hydrants.clear(); doorways.clear(); corners.clear(); ride.clear(); crowns.clear();
    // Before the great buildings, on the side of their street and of their avenue.
    static const char* const name[(int)NySite::Count] = { "the tower", "the terminal", "the library", "the crown", "the plaza", "the cathedral", "the wedge", "the museum", "the courthouse", "the market" };
    for (int i = 0; i < (int)NySite::Count; ++i) {
        const NyBlock& b = city.site((NySite)i);
        const float x = .5f * (b.x0 + b.x1), z = .5f * (b.z0 + b.z1);
        const struct { Vec3 at; float yaw; } side[4] = { { Vec3(b.x0 - 1.1f, 0, z + 4), -.5f * PI }, { Vec3(x + 5, 0, b.z0 - 1.1f), PI }, { Vec3(b.x1 + 1.1f, 0, z - 4), .5f * PI }, { Vec3(x - 5, 0, b.z1 + 1.1f), 0 } };
        int n = 0;
        for (int k = 0; k < 4 && n < 2; ++k) {
            PolicePost p{ side[k].at, side[k].yaw, n ? 1 : 2, name[i] };
            if (ground.settle(p.at, .34f, 3.0f) && std::fabs(p.at.y) < .5f && !ground.onRoad(p.at)) { posts.push_back(p); ++n; }
        }
    }
    // At the head of the subway's stairs, and one down on the platform's side of them.
    for (const PoliceStation& s : ground.stations()) {
        for (size_t k = 0; k < s.stairs.size() && k < 2; ++k) {
            PolicePost p{ s.stairs[k] + Vec3(1.4f, 0, 0), policeYaw(s.at, s.stairs[k]), k ? 1 : 2, "the subway" };
            if (ground.settle(p.at, .34f, 2.5f) && !ground.onRoad(p.at)) posts.push_back(p);
        }
        PolicePost p{ s.at, 0.0f, 2, "the station" };
        if (ground.settle(p.at, .34f, 3.0f)) posts.push_back(p);
    }
    for (const NyBlock* b : city.allBlocks()) {
        // relief: not ready for a slope
        for (const CityFixture& f : b->fixtures) if (f.kind == FixtureKind::Hydrant && !NyRelief::raised(f.base, 6.0f)) hydrants.push_back(f.base);
        for (const NyTree& t_ : b->trees) if (t_.radius > 2.2f) crowns.push_back(Vec3(t_.pos.x, t_.radius * .8f, t_.pos.z));
    }
    if (detail) for (const NyTree& t_ : detail->trees) if (t_.radius > 2.2f) crowns.push_back(Vec3(t_.pos.x, t_.radius * .8f, t_.pos.z));
    for (const PoliceDoor& d : ground.doors()) if (std::fabs(d.out.y) < .5f && ground.fits(d.out)) doorways.push_back(d.out);
    // One place for each corner of a junction, though two pavements meet at it.
    for (int i = 0; i < walk->nodeCount(); ++i) {
        const Vec3& p = walk->node(i).pos;
        bool had = false;
        for (size_t k = corners.size() > 40 ? corners.size() - 40 : 0; k < corners.size(); ++k) had |= lengthSq(corners[k] - p) < sq(5.0f);
        Vec3 q = p;
        if (!had && ground.settle(q, .32f, 1.6f)) corners.push_back(q);
    }
    // Round the park inside its fence, for the horses: straight sides, wide corners.
    const float x0 = ny::kParkX0 + 18.0f, x1 = ny::kParkX1 - 18.0f, z0 = ny::kParkZ0 + 18.0f, z1 = ny::kParkZ1 - 18.0f;
    for (int side = 0; side < 4; ++side) {
        const Vec3 a = side == 0 ? Vec3(x0, 0, z0) : side == 1 ? Vec3(x1, 0, z0) : side == 2 ? Vec3(x1, 0, z1) : Vec3(x0, 0, z1);
        const Vec3 b = side == 0 ? Vec3(x1, 0, z0) : side == 1 ? Vec3(x1, 0, z1) : side == 2 ? Vec3(x0, 0, z1) : Vec3(x0, 0, z0);
        const int n = (int)(length(b - a) / 14.0f);
        for (int k = 0; k < n; ++k) { Vec3 p = lerp(a, b, ((float)k + .5f) / (float)n); if (ground.settle(p, .7f, 5.0f)) ride.push_back(p); }
    }
    // The Forty-seventh: before the high desk, behind it, the bunk, the street.
    desk = Vec3(-270.25f, .2f, 301.7f); clerk = Vec3(-270.25f, .36f, 298.95f); cell = Vec3(-258.1f, .2f, 273.7f); street = Vec3(-270.25f, 0, 311.3f);
    deskYaw = PI; streetYaw = 0.0f;
    ground.settle(desk, .32f, 2.0f); ground.settle(clerk, .25f, 1.0f); ground.settle(cell, .32f, 2.0f); ground.settle(street, .32f, 2.5f);
    ended.assign(policeScenes().size(), 0);
    lastOf.assign(policeScenes().size(), -1e9);
}

// ---- the kinds ------------------------------------------------------------------------------------------
const std::vector<PoliceSceneInfo>& policeScenes() {
    static const PoliceSceneList all = [] { PoliceSceneList a; policeScenesBeat(a); policeScenesKerb(a); policeScenesCrime(a); policeScenesPeace(a); policeScenesCare(a); policeScenesFire(a); return a; }();
    return all;
}
int policeSceneKind(const char* key) {
    const auto& all = policeScenes();
    for (size_t i = 0; i < all.size(); ++i) if (std::string(all[i].key) == key) return (int)i;
    return -1;
}
void PoliceScene::clear() {
    for (int i : cast) if (mine(i)) {
        if (!m(i).leaving) leave(i, m(i).want > 3.0f ? m(i).want : 1.35f);
        // Far from the player nobody has to walk off to be gone.
        if (lengthXZ(m(i).pos - W->you) > 130.0f && !W->looked(m(i).pos)) W->dismiss(i);
    }
}
PoliceScene* PoliceWorks::scene(int number) {
    for (auto& s : scenes) if (s->number == number) return s.get();
    return nullptr;
}
void PoliceWorks::leaveScene(int id) {
    PoliceMan& m = man(id);
    const int number = m.scene;
    m.scene = -1; m.does = PoliceDo::Nothing; m.pose = EventPose::Folk; m.act = FolkAct::Stand; m.carry = FolkCarry::Free; m.held = PoliceThing::Count; m.face = -9; m.leaving = false; m.aims = false; m.paused = 0.0f;
    if (m.going) halt(id);
    if (PoliceScene* s = scene(number)) s->taken(id);
}

// ---- where, and when ----------------------------------------------------------------------------------------
bool PoliceWorks::place(const Vec3& around, float least, float most, PolicePlace& out, bool hidden) {
    for (int tries = 0; tries < 8; ++tries) {
        Vec3 p;
        if (!walk->randomSpot(around, least, most, rng, p) || !ground.settle(p, .34f, 1.2f)) continue;
        if (hidden && !mayCome(p)) continue;
        const int l = roads->nearestLink(p, 9.0f);
        if (l < 0) continue;
        float s = 0.0f, side = 0.0f;
        roads->project(l, p, s, side);
        const RoadLink& k = roads->link(l);
        if (k.fast() || s < k.trim[0] + 8.0f || s > k.length - k.trim[1] - 8.0f) continue;
        out.at = p; out.along = k.dir * (rnd() < .5f ? 1.0f : -1.0f); out.in = k.right * (side > 0 ? 1.0f : -1.0f);
        return true;
    }
    return false;
}
bool PoliceWorks::start(int kind, const PolicePlace& at, bool forced) {
    if (kind < 0 || kind >= (int)policeScenes().size()) return false;
    std::unique_ptr<PoliceScene> s = policeScenes()[(size_t)kind].make();
    const int number = ++sceneCount;
    const bool ok = s->begin(*this, kind, number, at, folk::mix(rng, (uint32_t)number));
    // Nobody pops up in the picture: a place that turned out to be looked at is given up.
    bool shown_ = false;
    if (ok && !forced) for (int i : s->cast) shown_ |= valid(i) && !mayCome(man(i).pos);
    if (!ok || shown_) { for (int i : s->cast) if (valid(i) && man(i).scene == number) dismiss(i); return false; }
    lastOf[(size_t)kind] = t;
    scenes.push_back(std::move(s));
    return true;
}
void PoliceWorks::townStep() {
    for (size_t i = 0; i < scenes.size(); ++i) {
        PoliceScene& s = *scenes[i];
        s.step();
        if (!s.over() && !s.cast.empty()) {
            // Left behind: nobody would know how it ended.
            bool near_ = false;
            for (int id : s.cast) near_ |= valid(id) && man(id).scene == s.number && (lengthXZ(man(id).pos - you) < 190.0f || looked(man(id).pos));
            if (!near_) s.quit();
        }
    }
    for (size_t i = 0; i < scenes.size();) {
        if (!scenes[i]->gone()) { ++i; continue; }
        if (scenes[i]->finished) ++ended[(size_t)scenes[i]->kind];
        scenes.erase(scenes.begin() + (std::ptrdiff_t)i);
    }
    // Somebody of the crowd lies there: an ambulance, and two who run.
    if (steps % 30 == 0) {
        tended.erase(std::remove_if(tended.begin(), tended.end(), [&](const std::pair<Vec3, double>& p) { return t - p.second > 90.0; }), tended.end());
        for (int i = 0; i < feed.peopleCount; ++i) {
            const PolicePasser& p = feed.people[i];
            if (!p.hurt || lengthXZ(p.pos - you) > 90.0f || std::fabs(p.pos.y) > 4.0f || NyRelief::raised(p.pos, 3.0f)) continue;      // relief: not ready for a slope
            bool had = false;
            for (const auto& o : tended) had |= lengthXZ(o.first - p.pos) < 3.0f;
            if (had) continue;
            tended.push_back({ p.pos, t });
            callCar(WagonKind::Ambulance, p.pos);
            onAir(PoliceSay::AirMedic, -1, p.pos, Vec3());
            PolicePlace at;
            at.at = p.pos;
            start(policeSceneKind("called"), at, true);
            break;
        }
    }
    if (!tuning->town || stance >= PoliceStance::Cuffs || (sceneIn -= kDt) > 0.0f) return;
    sceneIn = 1.2f;
    const bool chase = stance == PoliceStance::Hunt || stance == PoliceStance::Search;
    const float h = feed.hour;
    const int want = chase ? 2 : h > 7.0f && h < 21.0f ? 8 : h > 21.0f || h < 1.0f ? 6 : 4;
    int people = 0, on = 0;
    for (const PoliceMan& m : men) people += m.here;
    for (const auto& s : scenes) on += !s->over();
    if (on >= want || people > 44) return;
    // Which: by weight, of those whose hour it is; what was seen lately waits.
    const auto& all = policeScenes();
    float sum = 0.0f;
    int pick = -1;
    for (int i = 0; i < (int)all.size(); ++i) {
        const PoliceSceneInfo& k = all[(size_t)i];
        const bool hour = k.hour0 < k.hour1 ? h >= k.hour0 && h < k.hour1 : h >= k.hour0 || h < k.hour1;
        if (!hour || (k.dry && feed.rain > .25f) || (k.crime && chase) || t - lastOf[(size_t)i] < (k.crime ? 100.0 : 25.0)) continue;
        int n = 0;
        for (const auto& s : scenes) n += s->kind == i;
        if (n >= k.most) continue;
        sum += k.weight;
        if (rnd() * sum < k.weight) pick = i;
    }
    PolicePlace at;
    // Ahead of him rather than behind: he is to come upon it.
    const Vec3 round = you + normalizeSafe(Vec3(youVel.x, 0, youVel.z), Vec3()) * 25.0f;
    if (pick >= 0 && place(round, 26.0f, 110.0f, at)) { if (!start(pick, at)) lastOf[(size_t)pick] = std::max(lastOf[(size_t)pick], t - 21.0); }
}

} // namespace pm
