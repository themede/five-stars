// TradeScene.cpp - see TradeScene.h.
#include "TradeScene.h"
#include "PlanLand.h"
#include "../world/NyHarbourKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
using nykit::kUp;
namespace {
constexpr float kWalk = 1.32f, kGap = .78f, kAway = 24.0f;
Mat4 place(const Vec3& p, float yaw, float y = 0) { return nykit::pose(Vec3(p.x, p.y + y, p.z), yaw); }
// relief: the ways of those who come are on the plan; each stands on his own ground.
Vec3 stood(Vec3 p) { if (Land::floor) p.y = Land::floorAt(p.x, p.z); return p; }
float turnTo(float a, float b, float most) { float d = std::remainder(b - a, TWO_PI); return a + std::min(std::max(d, -most), most); }
}

void TradeScene::init(IncidentGround* g, const TradeSites& sites) {
    clear();
    m_ground = g && g->ready() ? g : nullptr;
    for (const TradeSpot& s : sites.all()) if (s.placed) { Stand k; k.site = s.id(); m_stand.push_back(k); }
    m_ready = true;
}
const std::vector<TradeScene::Park>* TradeScene::parks(int site) const { for (const Stand& s : m_stand) if (s.site == site) return &s.parks; return nullptr; }

// What there is round a stand, found out the first time somebody comes near.
void TradeScene::look(Stand& s, const TradeSpot& t) {
    s.looked = true;
    if (!m_ground) return;
    if (!t.inside) for (float side : { 1.0f, -1.0f }) for (float far_ : { kAway, 16.0f, 11.0f }) {
        Vec3 e = t.queue + t.along * (side * far_);
        std::vector<Vec3> way;
        if (m_ground->settle(e, .3f, 1.2f) && m_ground->paved(e) && m_ground->path(e, t.queue, way) && !way.empty()) { s.ends.push_back(e); break; }
    }
    // Between the lane and the kerb, where cars stand and nobody drives.
    if (t.hasRoad && !t.inside) {
        const Vec3 along(std::sin(t.roadYaw), 0, std::cos(t.roadYaw));
        const Vec3 out = normalize(Vec3(t.road.x - t.at.x, 0, t.road.z - t.at.z) - along * dot(Vec3(t.road.x - t.at.x, 0, t.road.z - t.at.z), along));
        float kerb = 0;
        while (kerb < 12.0f && m_ground->paved(t.at + out * kerb)) kerb += .1f;
        const float lane = dot(t.road - t.at, out) - kerb;
        if (kerb < 11.0f && lane > 2.7f)
            for (float a = -14; a <= 14.01f && s.parks.size() < 4; a += 6.4f) {
                const Vec3 p = t.at + out * (kerb + 1.12f) + along * a;
                bool ok = true;
                for (float k : { -2.6f, -1.3f, 0.0f, 1.3f, 2.6f }) ok = ok && m_ground->free(Vec3(p.x, 0, p.z) + along * k, .85f);
                if (ok) s.parks.push_back({ Vec3(p.x, 0, p.z), t.roadYaw });
            }
    }
}

void TradeScene::callers(Stand& s, const TradeSpot& t, float dt, int want, bool serving) {
    // Those who are here.
    int first = 99;
    for (const Caller& c : s.in) if (!c.leaves) first = std::min(first, c.slot);
    for (size_t i = 0; i < s.in.size();) {
        Caller& c = s.in[i];
        const Vec3 was = c.at;
        if (c.moves && !c.way.empty()) {
            c.d += kWalk * (.92f + .16f * (float)(c.seed % 7u) / 6.0f) * dt;
            float left = c.d; size_t k = 1;
            while (k < c.way.size()) { const float l = lengthXZ(c.way[k] - c.way[k - 1]); if (left <= l) { c.at = c.way[k - 1] + (c.way[k] - c.way[k - 1]) * (left / std::max(l, .001f)); break; } left -= l; ++k; }
            if (k >= c.way.size()) { c.at = c.way.back(); c.moves = false; if (c.leaves) { s.in.erase(s.in.begin() + (std::ptrdiff_t)i); continue; } }
            c.walked += lengthXZ(c.at - was);
            const Vec3 v = c.at - was;
            if (lengthXZ(v) > 1e-4f) c.yaw = turnTo(c.yaw, std::atan2(v.x, v.z), 5.0f * dt);
            c.settle = 0;
        } else if (!c.leaves) {
            // In the queue: looks at the counter, moves up when there is room.
            c.settle = std::min(1.0f, c.settle + dt * 2.0f);
            const Vec3 to = t.behind - c.at;
            c.yaw = turnTo(c.yaw, std::atan2(to.x, to.z), 3.0f * dt);
            c.wait += dt;
            bool free = c.slot > 0;
            for (const Caller& o : s.in) free = free && (o.leaves || o.slot != c.slot - 1);
            if (free) { --c.slot; c.way = { c.at, t.queue + t.along * (kGap * (float)c.slot) }; c.d = 0; c.moves = true; }
            else if (c.slot == 0 && serving && c.wait > 5.0f + (float)(c.seed % 8u) && !s.ends.empty() && m_ground) {
                std::vector<Vec3> way;
                const Vec3 e = s.ends[(c.seed >> 4) % s.ends.size()];
                if (m_ground->path(c.at, e, way) && way.size() > 1) { way.insert(way.begin(), c.at); c.way = way; c.d = 0; c.moves = c.leaves = true; }
                else c.wait = 0;
            }
        }
        ++i;
    }
    // And the next one, from out of sight or at least from a way off.
    s.next -= dt;
    int here = 0; for (const Caller& c : s.in) here += !c.leaves;
    if (s.next > 0 || here >= want || s.ends.empty() || !m_ground || s.in.size() > 7) return;
    s.next = m_r.in(3.0f, 9.0f);
    std::vector<Vec3> way;
    Caller c; c.seed = m_r.next() | 1u; c.slot = 0;
    for (const Caller& o : s.in) if (!o.leaves) c.slot = std::max(c.slot, o.slot + 1);
    const Vec3 from = s.ends[(size_t)m_r.dice((int)s.ends.size())], to = t.queue + t.along * (kGap * (float)c.slot);
    if (!m_ground->path(from, to, way) || way.empty()) return;
    way.insert(way.begin(), from);
    if (lengthXZ(way.back() - to) > .05f) way.push_back(to);
    c.way = way; c.at = from;
    const Vec3 v = way[1] - way[0]; c.yaw = std::atan2(v.x, v.z);
    s.in.push_back(c);
}

void TradeScene::say(int site, const std::string& text, float seconds) {
    for (TradeLine& l : m_lines) if (l.site == site) { l.text = text; l.left = seconds; return; }
    TradeLine l; l.text = text; l.left = seconds; l.site = site;
    m_lines.push_back(l);
}

void TradeScene::update(float dt, double seconds, const Vec3& eye, const TradeTown& town, int work, const std::vector<int>& waiting) {
    m_scene.clear(); m_things.clear(); m_cars.clear();
    if (!m_ready) return;
    const int day = std::max(0, town.day()), h = town.hour();
    const bool dark = h < 7 || h >= 18, wet = town.now().rain > .15f;
    for (Stand& s : m_stand) {
        const TradeSpot* p = town.sites.find(s.site);
        if (!p) continue;
        const float d = lengthXZ(p->thing - eye);
        if (d > kFar + (s.near_ ? 12.0f : 0.0f) || std::fabs(eye.y - p->at.y) > 60.0f) { s.near_ = false; s.in.clear(); continue; }
        s.near_ = true;
        if (!s.looked) { look(s, *p); if (p->kind() == FirmKind::Cart || p->kind() == FirmKind::NewsStand) for (int i = 0; i < 40; ++i) callers(s, *p, .5f, 2, true); }
        const TradeFirm* f = town.firm(s.site);
        auto put = [&](TradeThing t, float a = 0, float in = 0, float y = 0, float yaw = 0) {
            // a: to the right of whoever looks out of the stand, in: toward the customer
            const Vec3 fwd = nykit::heading(p->yaw), right = cross(kUp, fwd), at = [&] { Vec3 v = p->thing + right * a + fwd * in; if (Land::street && a != 0 && y == 0) v.y = Land::streetAt(v.x, v.z); return v; }();      // beside the stand: on its own ground
            m_things.push_back({ t, place(at, p->yaw + yaw, y) });
            if (Vec3 q = tradeSolid(t); q.y > 0 && y == 0) { if (std::fabs(std::sin(p->yaw + yaw)) > .7f) std::swap(q.x, q.z); m_scene.solids.push_back({ Vec3(at.x, at.y + q.y, at.z), q }); }
        };
        auto lamp = [&](float in, float y, float power) { if (!dark) return; EventLight l; l.pos = p->thing + nykit::heading(p->yaw) * in + Vec3(0, y, 0); l.power = power; l.range = 9; m_scene.lights.push_back(l); };
        auto serves = [&](uint32_t seed, FolkAct act, const char* member = nullptr) {
            EventPerson e; e.pos = p->behind; e.yaw = p->yaw; e.act = act; e.seed = seed; e.scale = .94f + .1f * (float)(tradeMix(seed) % 100u) / 100.0f; e.member = member; e.raised = p->kind() != FirmKind::Cart;
            if (p->kind() == FirmKind::NewsStand || p->kind() == FirmKind::CabFirm) e.pos.y += .10f;
            m_scene.people.push_back(e);
        };
        if (p->isFlat) {
            const Flat* fl = town.flats.find(s.site);
            put(TradeThing::BellPanel);
            if (!fl || !fl->let()) put(TradeThing::DoorCard);
            if (std::find(waiting.begin(), waiting.end(), s.site) != waiting.end() && d < kNear && h >= 7 && h < 22) { EventPerson e; e.pos = stood(p->at + p->along * .9f); e.yaw = p->yaw; e.act = FolkAct::Wait; e.seed = tradeMix((uint32_t)s.site + (fl ? fl->who.seed : 0)); m_scene.people.push_back(e); }
            continue;
        }
        // Open: by its own hours, and for a stranger's place by the usual ones.
        const FirmInfo& info = firmInfo(p->kind());
        const bool door = f ? f->isOpen(day, h) : (info.shut > info.open ? h >= info.open && h < info.shut : info.shut == info.open || h >= info.open || h < info.shut);
        const Worker* w = nullptr;
        if (f) for (const Worker& k : f->staff) if (!w && k.role == info.role && k.works(day, shiftAt(h))) w = &k;
        const bool manned = door && (!f || w || work == s.site);
        const uint32_t face = w ? w->seed : tradeMix((uint32_t)s.site * 31u + (uint32_t)shiftAt(h));
        const bool sealed = f && f->sealed >= day;
        switch (p->kind()) {
        case FirmKind::Cart: {
            m_cars.push_back({ IncidentThing::HotDogCart, place(p->thing, p->yaw) });
            Vec3 q = incidentSolid(IncidentThing::HotDogCart); if (std::fabs(std::sin(p->yaw)) > .7f) std::swap(q.x, q.z);
            m_scene.solids.push_back({ p->thing + Vec3(0, q.y, 0), q });
            if (sealed) put(TradeThing::TapeCross, 0, .30f, -.45f);
            if (!f) { if (manned) put(TradeThing::SaleBoard, 1.55f, .1f, 0, .2f); else put(TradeThing::LetBoard, 1.55f, .1f, 0, .2f); }
            if (f) {
                if (f->has("canopy")) { put(TradeThing::CartCanopy); }
                if (f->has("lights")) { put(TradeThing::LampString); lamp(.6f, 2.2f, 90); }
                if (f->has("urn")) put(TradeThing::CoffeeUrn, -.62f, .12f, .99f);
                if (f->has("griddle")) put(TradeThing::Griddle, .28f, .12f, .99f);
                if (f->has("rice")) put(TradeThing::RiceBurner, -.15f, .14f, .99f);
                if (f->has("roaster")) put(TradeThing::ChestnutDrum, -1.45f, .0f);
                if (f->has("chest")) put(TradeThing::IceChest, 1.45f, -.25f);
                if (f->stars() > 3.2f) put(TradeThing::ChalkMenu, 1.75f, .55f, 0, -.3f);
            }
            if (manned && d < kNear && work != s.site) serves(face, w && w->role == WorkRole::Cook ? FolkAct::Cook : FolkAct::Counter);
            break;
        }
        case FirmKind::NewsStand:
            put(TradeThing::NewsKiosk);
            if (manned && !sealed) put(TradeThing::KioskPapers); else put(TradeThing::KioskShutter);
            if (sealed) put(TradeThing::TapeCross, 0, .62f, .25f);
            if (manned) lamp(.2f, 2.2f, 70);
            if (!f) put(TradeThing::SaleBoard, 1.95f, .3f, 0, .2f);
            else {
                if (f->has("rack") && manned) put(TradeThing::MagazineRack, 1.65f, .55f);
                if (f->has("lamp")) { put(TradeThing::NewsLamp); lamp(1.0f, 2.8f, 60); }
                if (f->has("heater")) put(TradeThing::Heater);
                if (f->has("slips")) put(TradeThing::SlipMachine);
            }
            if (manned && d < kNear && work != s.site) serves(face, (int)(seconds / 40.0 + s.site) % 3 ? FolkAct::Counter : FolkAct::Paper);
            break;
        case FirmKind::CabFirm: {
            put(TradeThing::CabHut); put(TradeThing::CabCard, 1.75f, -.80f);
            if (dark && manned) { put(TradeThing::CabHutLit); lamp(1.2f, 2.0f, 80); }
            if (!f) put(TradeThing::SaleBoard, -1.55f, .55f, 0, -.2f);
            if (sealed) put(TradeThing::TapeCross, 0, .80f);
            if (manned && d < kNear && work != s.site) serves(face, FolkAct::Till);
            // Those cabs that have nobody in them wait at the kerb.
            const int cabs = f ? f->units : 3, out = std::min(cabs, (int)(cabs * info.hour[h] * .9f + .4f));
            for (int i = 0; i < (int)s.parks.size() && i < cabs - out; ++i) {
                m_cars.push_back({ IncidentThing::Taxi, place(s.parks[(size_t)i].at, s.parks[(size_t)i].yaw) });
                landUp(m_cars.back().at, true);
                Vec3 q = incidentSolid(IncidentThing::Taxi); if (std::fabs(std::sin(s.parks[(size_t)i].yaw)) > .7f) std::swap(q.x, q.z);
                m_scene.solids.push_back({ landUp(s.parks[(size_t)i].at) + Vec3(0, q.y, 0), q });
            }
            break;
        }
        default: break;                                // a bodega, a bar, a garage: the city's own people are in there
        }
        // Early in the morning the goods stand on the pavement.
        if (f && f->orders && h >= 5 && h < 8 && !p->inside && p->kind() != FirmKind::CabFirm && !sealed) {
            put(p->kind() == FirmKind::NewsStand ? TradeThing::SackStack : TradeThing::CrateStack, -2.4f, -.15f);
            if (h == 5 && !s.parks.empty()) { EventWagon v; v.kind = WagonKind::BoxLorry; v.look = s.site; v.state.pos = s.parks[0].at; v.state.yaw = s.parks[0].yaw; landUp(v.state); v.state.lamps = v.state.flash = true; v.state.clock = (float)std::fmod(seconds, 3600.0); m_scene.wagons.push_back(v); }
        }
        if (p->inside) continue;
        // The queue.
        float busy = info.hour[h] * p->site.foot * (p->kind() == FirmKind::CabFirm ? 1.0f : 3.4f) * (f ? .4f + 1.3f * f->fame : 1.0f) * (wet ? 1.0f - .7f * info.sky : 1.0f);
        if (work == s.site) busy = std::max(busy, 1.2f);
        const int want = !manned || sealed ? 0 : std::min(4, (int)(busy + .5f));
        if (d < kNear) callers(s, *p, std::min(dt, .1f), want, manned);
        else s.in.clear();
        if (!manned) for (Caller& c : s.in) if (!c.leaves && c.wait > 2) c.wait = 99;
        for (const Caller& c : s.in) {
            EventPerson e; e.pos = stood(c.at); e.yaw = c.yaw; e.seed = c.seed; e.scale = .92f + .12f * (float)(c.seed % 50u) / 50.0f;
            if (c.moves) { e.pose = EventPose::Walk; e.travel = c.walked; e.speed = kWalk; e.carry = c.leaves ? (p->kind() == FirmKind::NewsStand ? FolkCarry::Paper : p->kind() == FirmKind::Cart ? FolkCarry::Cup : FolkCarry::Free) : (FolkCarry)(c.seed % 3u); }
            else { e.act = c.slot == 0 ? FolkAct::Wait : (FolkAct)((int)FolkAct::Stand + (int)(c.seed % 4u)); e.settle = c.settle; }
            m_scene.people.push_back(e);
        }
        if (d < 30 && s.in.size() > 1) { EventNoise n; n.pos = p->queue + Vec3(0, 1.5f, 0); n.gain = .35f; n.id = 0x7D00u + (uint32_t)s.site; m_scene.noise.push_back(n); }
        // Somebody who has come to talk stands a little apart.
        if (d < kNear && std::find(waiting.begin(), waiting.end(), s.site) != waiting.end() && h >= 7 && h < 22) {
            EventPerson e; e.pos = stood(p->at - p->along * 1.7f); e.act = FolkAct::ArmsFolded; e.seed = tradeMix((uint32_t)s.site * 7u + (uint32_t)day); const Vec3 v = p->at - e.pos; e.yaw = std::atan2(v.x, v.z);
            m_scene.people.push_back(e);
        }
    }
    // Over whoever is first in the queue, or where he would stand.
    for (TradeLine& l : m_lines) {
        if (const TradeSpot* p = town.sites.find(l.site)) l.pos = p->queue + Vec3(0, 1.95f, 0);
        for (const Stand& s : m_stand) if (s.site == l.site) for (const Caller& c : s.in) if (!c.leaves && c.slot == 0) l.pos = stood(c.at) + Vec3(0, 1.95f, 0);
    }
    for (size_t i = 0; i < m_lines.size();) { if ((m_lines[i].left -= dt) <= 0) m_lines.erase(m_lines.begin() + (std::ptrdiff_t)i); else ++i; }
}
void TradeScene::addTo(EventScene& a) const {
    a.people.insert(a.people.end(), m_scene.people.begin(), m_scene.people.end());
    a.wagons.insert(a.wagons.end(), m_scene.wagons.begin(), m_scene.wagons.end());
    a.lights.insert(a.lights.end(), m_scene.lights.begin(), m_scene.lights.end());
    a.noise.insert(a.noise.end(), m_scene.noise.begin(), m_scene.noise.end());
    a.solids.insert(a.solids.end(), m_scene.solids.begin(), m_scene.solids.end());
}

} // namespace pm
