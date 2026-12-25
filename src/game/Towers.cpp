// See Towers.h.
#include "Towers.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
using namespace towercore;
namespace {
enum Page { kPanel = 1, kAsk = 2, kStuck = 3, kCradle = 199 };
constexpr float kNear = 42.0f;               // the ground floor is there for whoever comes this close
}

void Towers::init(const NyTiles& tiles) { m_render.create(tiles); }

// Which tower and storey the feet and the eye are on, and which storeys that calls for.
void Towers::where(const TowerFeed& f) {
    m_tower = m_storey = m_eyeTower = m_eyeStorey = -1;
    m_eyeStair = false;
    int close = -1;
    for (int i = 0; i < kTowers; ++i) {
        const TowerAt& t = towers()[(size_t)i];
        if (!t.found) continue;
        if (t.inside(f.player) && f.player.y > -.5f && f.player.y < t.top() + 12) m_tower = i;
        if (t.inside(f.eye) && f.eye.y < t.top() + 12) m_eyeTower = i;
        if (t.inside(f.player, kNear) || t.inside(f.eye, kNear)) {
            if (f.eye.y < 14) m_store.want(i, 0);
            if (close < 0 || t.inside(f.player)) close = i;
        }
    }
    if (close >= 0 && m_lifts.tower() != close) m_lifts.reset(close, (uint32_t)(f.day * 97 + close * 13 + 5));
    if (m_tower >= 0) {
        m_storey = towerStoreyAt(m_tower, f.player.y);
        m_car = m_lifts.carOf(f.player);
        const bool shut = m_car >= 0 && m_lifts.car(m_car).door <= 0 && m_lifts.car(m_car).state == LiftState::Moving;
        if (shut) {
            // Nothing is to be seen from a closed car: only where it is going matters.
            m_store.want(m_tower, m_lifts.car(m_car).to);
        } else for (int d : { 0, 1, -1 }) m_store.want(m_tower, m_storey + d);
    } else m_car = -1;
    if (m_eyeTower >= 0) {
        m_eyeStorey = towerStoreyAt(m_eyeTower, f.eye.y);
        const TowerAt& t = towers()[(size_t)m_eyeTower];
        const Vec3 q = t.inPlan(f.eye), c = towerCore(t);
        const float u = q.x - c.x, v = std::fabs(q.z - c.z);
        m_eyeStair = v < kHalfV && ((u > kStairA0 - .3f && u < kStairA1 + .2f) || (u > kStairB0 - .2f && u < kStairB1 + .3f));
        if (m_eyeStair) for (int d : { 2, -2 }) m_store.want(m_eyeTower, m_eyeStorey + d);
    }
}

void Towers::solidsChanged() {
    std::vector<uint32_t> ids;
    for (const auto& f : m_store.all()) if (f->tower == m_tower || (m_tower < 0 && f->number == 0)) ids.push_back(f->id);
    ids.push_back((uint32_t)(m_tower + 1));
    std::sort(ids.begin(), ids.end());
    const int band = m_tower < 0 ? 0 : (int)std::floor(m_in.player.y / 1.7f);
    // In a moving car the walls about it are the car's own.
    const bool ride = m_car >= 0 && m_lifts.car(m_car).state == LiftState::Moving;
    if (ids != m_solidIds) {
        m_solidIds = ids;
        ++m_version;
        m_tops.clear();
        if (m_tower >= 0) for (const auto& f : m_store.all()) if (f->tower == m_tower) for (const NewYork::Solid& s : f->s->rooms.solids) m_tops.add(s.center, s.half);
    } else if (band != m_band && !ride) ++m_version;
    if (!ride) m_band = band;
}

void Towers::solids(const Vec3& at, std::vector<NewYork::Solid>& near_) const {
    std::vector<NewYork::Solid> mine;
    for (int i = 0; i < kTowers; ++i) {
        const TowerAt& t = towers()[(size_t)i];
        if (!t.inside(at, 60.0f)) continue;
        const TowerFloor* ground = nullptr;
        for (const auto& f : m_store.all()) if (f->tower == i && f->number == 0) ground = f.get();
        if (!ground && i != m_tower) continue;                  // from afar the tower is the block it always was
        near_.erase(std::remove_if(near_.begin(), near_.end(), [&](const NewYork::Solid& s) { return t.owns(s.center, s.half); }), near_.end());
        if (i != m_tower)                                       // over the open ground floor it still is one
            for (const TowerBody& b : t.bodies) {
                NewYork::Solid s = ground->s->rooms.solids.empty() ? NewYork::Solid{} : ground->s->rooms.solids.front();
                s.center = t.plan.at(.5f * (b.u0 + b.u1), .5f * (b.y0 + b.y1), .5f * (b.v0 + b.v1));
                s.half = t.plan.half(.5f * (b.u1 - b.u0), .5f * (b.y1 - b.y0), .5f * (b.v1 - b.v0));
                s.deck = false;
                mine.push_back(s);
            }
        for (const auto& f : m_store.all()) {
            if (f->tower != i) continue;
            for (const NewYork::Solid& s : f->s->rooms.solids) {
                if (i == m_tower && (s.center.y + s.half.y < at.y - 2.2f || s.center.y - s.half.y > at.y + 3.6f)) continue;
                const float dx = std::max(0.0f, std::fabs(s.center.x - at.x) - s.half.x), dz = std::max(0.0f, std::fabs(s.center.z - at.z) - s.half.z);
                if (dx * dx + dz * dz < sq(30.0f)) mine.push_back(s);
            }
        }
    }
    near_.insert(near_.begin(), mine.begin(), mine.end());
}

bool Towers::cabView(float yaw, float pitch, Vec3& eye, Vec3& target, float& fov) const {
    if (m_tower < 0 || m_car < 0 || m_doings.aboard()) return false;
    const auto& plan = towers()[(size_t)m_tower].plan;
    const float down = clampf(pitch, -.35f, .75f);
    const Vec3 dir(std::sin(yaw) * std::cos(down), -std::sin(down), std::cos(yaw) * std::cos(down));
    // As far back as the walls let it, on whichever side that is.
    const float u = dot(dir, plan.dir(1, 0, 0)), v = dot(dir, plan.dir(0, 0, 1)), room = kCarU - .14f;
    const float back = room / std::max(.2f, std::max(std::fabs(u), std::fabs(v)));
    eye = m_lifts.middle(m_car) + plan.dir(clampf(-u * back, -room, room), 0, clampf(-v * back, -room, room)) + Vec3(0, kCarHigh - .42f, 0);
    target = eye + dir + Vec3(0, -.22f, 0);
    fov = 1.36f;
    return true;
}
bool Towers::rides(const Vec3& p, float& floor) const {
    if (m_doings.aboard()) { floor = m_doings.cradle().at.y; return true; }
    if (m_tower < 0) return false;
    const int c = m_lifts.carOf(p);
    if (c < 0) return false;
    const LiftCar& k = m_lifts.car(c);
    if (p.y > k.y + .9f) return false;
    floor = k.y + .012f * k.jolt * std::sin(k.jolt * 60.0f);
    return true;
}
void Towers::movers(std::vector<EventSolid>& out) const {
    if (m_doings.aboard()) {                                    // the rails of the cradle
        const TowerDoings::Lift& c = m_doings.cradle();
        const Vec3 n = c.face, r = cross(Vec3(0, 1, 0), n);
        auto rail = [&](const Vec3& at, const Vec3& along, float half) { out.push_back({ c.at + at + Vec3(0, .55f, 0), Vec3(std::fabs(along.x) * half + .04f, .55f, std::fabs(along.z) * half + .04f) }); };
        rail(n * .42f, r, 1.2f); rail(n * -.42f, r, 1.2f);
        rail(r * 1.24f, n, .42f); rail(r * -1.24f, n, .42f);
    }
    if (m_tower < 0) return;
    const TowerAt& t = towers()[(size_t)m_tower];
    auto box = [&](const Vec3& mid, float u, float y0, float y1, float v) { out.push_back({ mid + Vec3(0, .5f * (y0 + y1), 0), t.plan.half(u, .5f * (y1 - y0), v) }); };
    for (int i = 0; i < kCars; ++i) {
        const LiftCar& c = m_lifts.car(i);
        float looks;
        const Vec3 mid = towerCar(t, i, c.y, &looks);
        if (lengthXZ(mid - m_in.player) > 5.5f) continue;
        const Vec3 u = t.plan.dir(looks, 0, 0), v = t.plan.dir(0, 0, 1);
        if (i == m_car) {
            box(mid - u * (kCarU + .10f), .10f, 0, kCarHigh, kCarV + .2f);
            for (float s : { -1.0f, 1.0f }) {
                box(mid + v * (s * (kCarV + .10f)), kCarU + .2f, 0, kCarHigh, .10f);
                box(mid + u * (kCarU + .07f) + v * (s * .5f * (kCarV + .5f * kDoorWide)), .07f, 0, kCarHigh, .5f * (kCarV - .5f * kDoorWide));
            }
            if (c.door < .75f) box(mid + u * (kCarU + .10f), .06f, 0, kDoorHigh, .5f * kDoorWide);
        }
        // The door on the landing, for whoever stands before it.
        if (m_storey >= m_lifts.storeys() || (c.at == m_storey && c.door > .75f)) continue;
        const float wall = i < 3 ? kLobby0 - .11f - .5f * (kShaftL0 + kShaftL1) : .5f * (kShaftR0 + kShaftR1) - kLobby1 - .11f;
        Vec3 d = mid + u * wall;
        d.y = m_lifts.landing(m_storey);
        if (i != m_car) box(d, .06f, 0, kDoorHigh, .5f * kDoorWide);
    }
    // Locked doors, and those that are still swinging.
    for (const auto& f : m_store.all()) {
        if (f->tower != m_tower || f->number != m_storey) continue;
        for (size_t i = 0; i < f->s->doors.size(); ++i) {
            const TowerDoor& d = f->s->doors[i];
            if (f->open[i] > .35f || lengthXZ(d.middle() - m_in.player) > 3.0f) continue;
            const Vec3 h = Vec3(std::fabs(d.along.x), 0, std::fabs(d.along.z)) * (.5f * d.wide) + Vec3(std::fabs(d.into.x), 0, std::fabs(d.into.z)) * .04f + Vec3(0, .5f * d.high, 0);
            out.push_back({ d.middle() + Vec3(0, .5f * d.high, 0), h });
        }
    }
}

// A door that is not locked opens to whoever comes up to it, and falls shut behind them.
void Towers::doors(const TowerFeed& f) {
    for (const auto& have : m_store.all()) {
        const bool mine = have->tower == m_tower && have->number == m_storey;
        for (size_t i = 0; i < have->open.size(); ++i) {
            const TowerDoor& d = have->s->doors[i];
            bool want = have->held[i] != 0;
            have->held[i] = 0;
            if (mine && f.afoot && !d.locked) {
                const Vec3 to = d.middle() - f.player;
                const float across = std::fabs(dot(to, d.into)), beside = std::fabs(dot(to, d.along));
                // The leaf comes towards whoever stands behind it: it needs to begin sooner.
                want = want || (across < (dot(to, d.into) < 0 ? 1.45f : 1.20f) && beside < .5f * d.wide + .35f);
            }
            float& a = have->open[i];
            a = want ? std::min(1.0f, a + f.dt / .42f) : std::max(0.0f, a - f.dt / 1.1f);
        }
    }
}

bool Towers::lights(Renderer& gfx, const Vec3& eye) const {
    struct Pick { const CityLamp* lamp; float away; };
    static thread_local std::vector<Pick> all;
    all.clear();
    if (m_eyeTower < 0) {
        // From the pavement one looks into a lit lobby: a few of its lamps, and the street keeps its own.
        for (const auto& f : m_store.all()) if (f->number == 0 && !m_alarm.dark(f->tower))
            for (const CityLamp& l : f->s->rooms.lamps) if (const float d = lengthSq(l.pos - eye); d < sq(26.0f)) all.push_back({ &l, d });
        const size_t few = std::min<size_t>(6, all.size());
        std::partial_sort(all.begin(), all.begin() + (std::ptrdiff_t)few, all.end(), [](const Pick& a, const Pick& b) { return a.away < b.away; });
        for (size_t i = 0; i < few; ++i) {
            PunctualLight p;
            p.position = all[i].lamp->pos - Vec3(0, .4f, 0); p.color = all[i].lamp->color; p.intensity = all[i].lamp->intensity * .8f; p.range = std::max(9.0f, all[i].lamp->range);
            gfx.addLight(p);
        }
        return false;
    }
    const float floor = towerPlans(m_eyeTower)[(size_t)m_eyeStorey].y;
    for (const auto& f : m_store.all()) {
        if (f->tower != m_eyeTower || std::abs(f->number - m_eyeStorey) > (m_eyeStair ? 1 : 0)) continue;
        for (const CityLamp& l : f->s->rooms.lamps) {
            Vec3 d = l.pos - eye;
            d.y = l.pos.y < floor ? 3.0f * d.y : d.y;
            all.push_back({ &l, lengthSq(d) });
        }
    }
    const bool dark = m_alarm.dark(m_eyeTower);
    // The one in the lift.
    CityLamp cab;
    if (m_car >= 0 && !dark && m_lifts.car(m_car).state != LiftState::Dead) {
        cab.pos = m_lifts.middle(m_car) + Vec3(0, kCarHigh - .15f, 0);
        cab.color = Vec3(1, .86f, .66f); cab.intensity = 26; cab.range = 4.5f; cab.outerDeg = 0;
        all.push_back({ &cab, 0 });
    }
    const size_t n = std::min<size_t>(16, all.size());
    std::partial_sort(all.begin(), all.begin() + (std::ptrdiff_t)n, all.end(), [](const Pick& a, const Pick& b) { return a.away < b.away; });
    for (size_t i = 0; i < n; ++i) {
        const CityLamp& l = *all[i].lamp;
        if (all[i].away > sq(34.0f)) break;
        PunctualLight p;
        p.position = l.pos; p.color = l.color; p.intensity = l.intensity; p.range = l.range;
        if (l.outerDeg > 0) { p.direction = Vec3(0, -1, 0); p.outerDeg = l.outerDeg; p.innerDeg = l.outerDeg * .45f; }
        if (dark) {                                             // one in four, on a battery, green like all of them
            if (((int)std::floor(l.pos.x * 1.7f) + (int)std::floor(l.pos.z * 1.7f)) & 3) continue;
            p.color = Vec3(.35f, 1.0f, .55f); p.intensity *= .10f;
        }
        p.castsShadow = i < 6 && all[i].lamp != &cab;                                  // the far ones light a wall one cannot see behind
        gfx.addLight(p);
        // What the floor throws back: without it the ceiling over a lamp is black, and so is whatever stands between two of them.
        if (i < 10 && !dark) {
            PunctualLight q;
            q.position = l.pos - Vec3(0, 1.3f, 0); q.color = l.color * .92f; q.intensity = l.intensity * .20f; q.range = 11.0f;
            q.castsShadow = false;
            gfx.addLight(q);
        }
    }
    // By night there is no sky to lend a room its base of light: whoever stands between the eye and a lamp
    // would be cut out of black paper.
    if (!dark && n) {
        PunctualLight q;
        q.position = eye + Vec3(0, .7f, 0); q.color = all[0].lamp->color; q.intensity = 3.2f; q.range = 8.0f;
        q.castsShadow = false;
        gfx.addLight(q);
    }
    return true;
}

bool Towers::offer(char* line, size_t n) const {
    if (m_doings.aboard()) return m_doings.offer(line, n);
    if (m_tower < 0 || !m_in.afoot) return false;
    if (m_doings.busy()) return m_doings.offer(line, n);
    if (m_access.asked()) { std::snprintf(line, n, "F  answer"); return true; }
    if (m_car >= 0) {
        const LiftCar& c = m_lifts.car(m_car);
        std::snprintf(line, n, c.state == LiftState::Stuck || c.state == LiftState::Dead ? "F  the buttons" : "F  choose a floor");
        return true;
    }
    if (m_storey < m_lifts.storeys()) {
        const TowerAt& t = towers()[(size_t)m_tower];
        const Vec3 q = t.inPlan(m_in.player), c = towerCore(t);
        if (q.x - c.x > kLobby0 - .1f && q.x - c.x < kLobby1 + .1f && std::fabs(q.z - c.z) < 4.0f && m_lifts.openAt(m_storey) < 0) {
            std::snprintf(line, n, m_lifts.called(m_storey) ? "the lift is coming" : "F  call the lift");
            return true;
        }
    }
    if (m_doings.offer(line, n)) return true;
    if (m_talk.whom()) { std::snprintf(line, n, "F  speak to the %s", m_talk.whom()); return true; }
    return false;
}

TowerTalkFeed Towers::talking() const {
    TowerTalkFeed t;
    t.dt = std::min(m_in.dt, .1f); t.hour = m_in.hour; t.day = m_in.day; t.player = m_in.player; t.yaw = m_in.yaw; t.speed = m_in.speed;
    t.tower = m_tower; t.storey = m_storey; t.car = m_car;
    t.alarm = m_tower >= 0 && m_alarm.ringing(m_tower); t.dark = m_tower >= 0 && m_alarm.dark(m_tower);
    return t;
}
TowerAccessFeed Towers::asking() const {
    TowerAccessFeed a;
    a.dt = std::min(m_in.dt, .1f); a.hour = m_in.hour; a.day = m_in.day; a.player = m_in.player; a.speed = m_in.speed;
    a.tower = m_tower; a.storey = m_storey; a.room = m_roomAt; a.car = m_car; a.afoot = m_in.afoot;
    a.alarm = m_tower >= 0 && m_alarm.ringing(m_tower); a.dark = m_tower >= 0 && m_alarm.dark(m_tower);
    return a;
}
void Towers::openAsk() {
    std::vector<TowerLine> l;
    for (const auto& a : m_access.answers(asking(), m_in.cash)) l.push_back({ a.first, a.second, "" });
    m_page.open(kAsk, m_access.question(), "", std::move(l));
}
void Towers::bad(const std::string& what) {
    const int t = m_tower >= 0 ? m_tower : m_lifts.tower();
    if (t < 0) return;
    if (what == "press") m_press = true;
    else if (what == "cut") m_alarm.cut(t, 90);
    else if (what == "ride" || what == "panel") {
        const LiftCar& c = m_lifts.car(0);
        m_give.moved = true; m_give.to = towerCar(towers()[(size_t)t], 0, c.y); m_give.yaw = m_in.yaw;
        if (what == "ride") m_lifts.go(0, c.at > m_lifts.storeys() / 2 ? 0 : m_lifts.storeys() - 2); else m_pressIn = 1.0f;
    } else if (what == "hoist") {
        if (const TowerFloor* s = here())
            for (const TowerDo& d : s->s->dos) if (d.act == TowerAct::Cradle || d.act == TowerAct::Hoist) { m_give.moved = true; m_give.to = d.pos; m_give.to.y = s->s->y; m_give.yaw = d.yaw; m_pressIn = 1.0f; }
    }
    else if (what == "stuck") { m_alarm.stick(m_lifts, std::max(0, m_car)); }
    else if (what == "bell") m_alarm.bell(t, "pulled");
    else if (what == "fire") {
        // Three metres before his nose and a step aside, or he hides it; or wherever there is floor near that.
        Vec3 at = m_in.player + Vec3(std::sin(m_in.yaw), 0, std::cos(m_in.yaw)) * 3.2f + Vec3(std::cos(m_in.yaw), 0, -std::sin(m_in.yaw)) * 1.1f;
        if (const TowerFloor* s = here()) s->nav.nearest(at, 3.0f, at);
        m_alarm.fire(t, m_storey, at);
    }
}
void Towers::scene(EventScene& out) const {
    if (m_eyeTower < 0) return;
    m_alarm.show(out);
    auto noise = [&](CityVoiceKind k, const Vec3& p, float gain, uint32_t id) { EventNoise n; n.kind = k; n.pos = p; n.gain = gain; n.id = 0x70E50000u + id; out.noise.push_back(n); };
    const Vec3 up = m_in.eye + Vec3(0, 1.2f, 0);
    if (m_alarm.ringing(m_eyeTower)) noise(CityVoiceKind::Siren, up + Vec3(6, 1, 4), .5f, 1);
    if (!m_alarm.dark(m_eyeTower)) {
        noise(CityVoiceKind::RoomTone, up, .5f, 2);
        const int here_ = m_folk.count(m_eyeTower, m_eyeStorey);
        if (here_ > 5) noise(CityVoiceKind::Murmur, up + Vec3(0, -.8f, 3), std::min(.7f, .03f * (float)here_), 3);
    }
    if (m_chime > 0) noise(CityVoiceKind::DoorChime, m_chimeAt + Vec3(0, 2, 0), .6f, 4);
}

void Towers::happen(const TowerFeed& f) {
    m_roomAt = -1;
    if (const TowerFloor* s = here()) m_roomAt = s->s->roomAt(f.player + Vec3(0, .5f, 0));
    // ---- who may be here ----
    const TowerMood was = m_access.mood();
    TowerAccessGive a = m_access.update(asking(), m_store, m_folk);
    if (!a.note.empty()) m_give.notes.push_back(a.note);
    m_give.trespass = m_give.trespass || a.police;
    if (a.out && m_tower >= 0) {
        const TowerAt& t = towers()[(size_t)m_tower];
        float v = 1e9f;
        for (const TowerBody& b : t.bodies) v = std::min(v, b.v0);
        m_give.moved = true; m_give.to = t.plan.at(towerCore(t).x, .02f, v - 2.2f);
        m_give.yaw = std::atan2(-t.plan.in.x, -t.plan.in.z);
        m_page.close(); m_doings.leave();
    }
    if (m_page.who() == kAsk && !m_access.asked()) m_page.close();
    if (was != m_access.mood() && m_access.mood() == TowerMood::Escort) { m_page.close(); m_doings.leave(); }
    // ---- the bad days ----
    TowerAlarmFeed w;
    w.dt = std::min(f.dt, .1f); w.hour = f.hour; w.seconds = f.seconds; w.day = f.day; w.player = f.player; w.eye = f.eye; w.fwd = f.fwd;
    w.tower = m_tower; w.storey = m_storey; w.car = m_car; w.spray = m_doings.spraying();
    TowerAlarmGive b = m_alarm.update(w, m_store, m_lifts, m_folk);
    m_give.health += b.health; m_give.cash += b.thanks;
    for (std::string& n : b.notes) m_give.notes.push_back(std::move(n));
    m_talk.update(talking(), m_store, m_folk);
    // ---- what he does ----
    const bool other = m_car >= 0 || m_access.asked() || m_page.isOpen();
    TowerDoingFeed d;
    d.dt = std::min(f.dt, .1f); d.hour = f.hour; d.seconds = f.seconds; d.day = f.day; d.cash = f.cash; d.health = f.health;
    d.player = f.player; d.yaw = f.yaw; d.speed = f.speed; d.held = f.held;
    char line[128];
    bool lift = false;
    if (f.press && !other && !m_doings.busy() && !m_doings.aboard() && offer(line, sizeof line)) lift = std::string(line).find("lift") != std::string::npos && !m_doings.at();
    d.press = f.press && !other && !lift;
    d.tower = m_tower; d.storey = m_storey; d.room = m_roomAt;
    d.news = f.news;
    const bool aboard = m_doings.aboard();
    TowerDid g = m_doings.update(d, m_store, m_folk, m_access, m_alarm, m_page);
    m_give.cash += g.cash; m_give.health += g.health; m_give.hours += g.hours;
    for (std::string& n : g.notes) m_give.notes.push_back(std::move(n));
    if (g.theft && m_access.mood() != TowerMood::Calm) m_give.theft = true;
    if (!aboard && m_doings.aboard()) {
        const TowerDoings::Lift& c = m_doings.cradle();
        m_give.moved = true; m_give.to = c.at; m_give.yaw = std::atan2(c.face.x, c.face.z);
    }
    if (f.press && f.afoot && !m_page.isOpen() && m_tower >= 0 && !m_doings.busy()) {
        if (m_access.asked()) openAsk();
        else if (m_car >= 0) {
            if (m_alarm.stuckCar() == m_car || m_lifts.car(m_car).state == LiftState::Dead) {
                m_page.open(kStuck, "The lift stands", "Between two floors, by the feel of it", { { 0, "The bell button", "" }, { 1, "Lean on the doors", "" }, { 2, "Throw your weight about", "" }, { 9, "Wait", "" } });
            } else openPanel(m_car);
        } else if (lift) m_lifts.call(m_storey, 0);
        else if (!m_doings.at() && !m_doings.extinguisher() && m_talk.whom()) {
            int code[3];
            const TowerFloor* s = here();
            m_talk.speak(talking(), m_store, m_folk, m_access, s && m_doings.safeOn(*s, f.day, code) ? code : nullptr);
        }
    }
    // A chime where a door has just opened.
    m_chime = std::max(0.0f, m_chime - f.dt);
    if (m_tower >= 0 && m_chime <= 0) for (int i = 0; i < kCars; ++i) if (m_lifts.car(i).state == LiftState::Opening && m_lifts.car(i).at == m_storey) { m_chime = 1.6f; m_chimeAt = m_lifts.middle(i); }
}

void Towers::openPanel(int car) {
    std::vector<TowerLine> l;
    const std::vector<TowerStoreyPlan>& all = towerPlans(m_tower);
    const LiftCar& c = m_lifts.car(car);
    for (int i = m_lifts.storeys() - 1; i >= 0; --i) {
        TowerLine q;
        q.id = i;
        char num[8];
        if (i == 0) std::snprintf(num, sizeof num, "L"); else std::snprintf(num, sizeof num, "%d", i + 1);
        q.text = num; q.note = i == 0 ? "LOBBY" : all[(size_t)i].tenant;
        q.lit = c.told[(size_t)i] != 0;
        q.on = all[(size_t)i].zone != TowerZone::Shut;
        l.push_back(q);
    }
    m_page.open(kPanel, towers()[(size_t)m_tower].name, towers()[(size_t)m_tower].street, std::move(l));
    m_page.columns(2);
    m_page.pick(m_storey);
}
void Towers::answer(int line) {
    if (line < 0) return;
    if (m_page.who() == kCradle) {
        if (line == 3) {                                       // over the parapet again
            const TowerDoings::Lift c = m_doings.cradle();
            m_doings.cradleOut();
            m_give.moved = true; m_give.to = c.at - c.face * 2.0f; m_give.to.y = c.y1;
            if (const TowerFloor* s = m_store.get(c.tower, towerStoreyAt(c.tower, c.y1))) s->nav.nearest(m_give.to, 5.0f, m_give.to);
            m_give.yaw = std::atan2(-c.face.x, -c.face.z);
        } else m_doings.cradleWay(line == 0 ? 1 : line == 1 ? -1 : 0);
        m_page.close();
        return;
    }
    if (m_tower < 0) return;
    if (m_page.who() == kAsk) { m_give.cash -= m_access.answer(line, m_in.cash, asking(), m_folk); m_page.close(); return; }
    if (m_page.who() == kStuck) { if (line == 9) m_page.close(); else m_page.say(m_alarm.help(line, m_lifts)); return; }
    if (m_page.who() >= 100) { m_doings.answer(line, m_page, m_folk, m_access, m_alarm, m_store); return; }
    if (m_page.who() == kPanel) {
        if (m_car >= 0) m_lifts.go(m_car, line);
        m_page.close();
    }
}

bool Towers::cleaners(int tower, float hour, double seconds, TowerDraw::Cradle& at) const {
    const TowerAt& t = towers()[(size_t)tower];
    if (hour < 8 || hour >= 16 || t.kind == TowerKind::Site || t.bodies.empty()) return false;
    const TowerBody& b = t.bodies.back();
    // A bay takes them three minutes a storey, down one strip and then the next along.
    const float drop = 3.6f, high = b.y1 - b.y0 - 5.0f;
    const int rows = std::max(1, (int)(high / drop)), strips = std::max(1, (int)((b.u1 - b.u0 - 3.0f) / 2.6f));
    const double step = seconds / 45.0 + tower * 7.3;
    const long long whole = (long long)step;
    const int row = (int)(whole % rows), strip = (int)(whole / rows % strips);
    const float ease = clampf((float)(step - (double)whole) * 9.0f, 0.0f, 1.0f);       // the last five seconds' ride, then wiping
    const float y = b.y1 - 3.0f - drop * ((float)row - 1 + ease * ease * (3 - 2 * ease));
    const bool front = (tower & 1) != 0;
    at.at = t.plan.at(b.u0 + 1.6f + 2.6f * (float)strip, std::max(b.y0 + 1.0f, std::min(y, b.y1 - 1.0f)), front ? b.v0 - .62f : b.v1 + .62f);
    at.out = t.plan.dir(0, 0, front ? -1.0f : 1.0f);
    return true;
}
void Towers::people(const Vec3& eye, std::vector<EventPerson>& out) const {
    if (inside() || m_eyeTower >= 0 || !m_store.all().empty()) m_folk.show(eye, out);
    TowerDraw::Cradle c;
    for (int i = 0; i < kTowers; ++i) {
        if (!towers()[(size_t)i].found || !towers()[(size_t)i].inside(eye, 70.0f) || !cleaners(i, m_in.hour, m_in.seconds, c) || lengthSq(c.at - eye) > sq(70.0f)) continue;
        const Vec3 r = cross(Vec3(0, 1, 0), c.out);
        for (int k = 0; k < 2; ++k) {
            EventPerson p;
            p.pos = c.at + r * (k ? .65f : -.6f) - c.out * .05f; p.yaw = std::atan2(-c.out.x, -c.out.z);
            p.seed = 4400u + (uint32_t)(i * 2 + k); p.member = towerDress("cleaner", p.seed); p.act = k ? FolkAct::Wipe : FolkAct::Pole; p.settle = 1;
            out.push_back(p);
        }
    }
}

bool Towers::named(int tower, int& storey, const std::string& name, int& room) {
    if (tower < 0 || tower >= kTowers || !towers()[(size_t)tower].found) return false;
    const int last = towers()[(size_t)tower].storeys();
    for (int i = storey < 0 ? 0 : storey; i <= (storey < 0 ? last : storey); ++i) {
        const std::unique_ptr<TowerStorey> s = buildTowerStorey(tower, i);
        for (size_t r = 0; r < s->places.size(); ++r) if (std::strstr(s->places[r].name, name.c_str())) { storey = i; room = (int)r; return true; }
    }
    return false;
}
bool Towers::visit(int tower, int storey, int room, Vec3& at, float& yaw) {
    if (tower < 0 || tower >= kTowers || !towers()[(size_t)tower].found) return false;
    const TowerAt& t = towers()[(size_t)tower];
    storey = std::max(0, std::min(storey, t.storeys()));
    m_store.want(tower, storey);
    m_store.collect(0, true);
    const TowerFloor* f = m_store.get(tower, storey);
    if (!f) return false;
    const Vec3 c = towerCore(t);
    at = t.plan.at(c.x + .5f * (kLobby0 + kLobby1), f->s->y, c.z);
    const Vec3 in = t.plan.in;
    yaw = std::atan2(-in.x, -in.z);
    if (room >= 0 && room < (int)f->s->places.size()) {
        const TowerRoom& r = f->s->places[(size_t)room];
        const Vec3 mid = (r.lo + r.hi) * .5f;
        // From the door, looking in: the way one sees it first.
        Vec3 from = mid;
        for (const TowerDoor& d : f->s->doors) if (d.room == room) { from = d.middle() + d.into * .9f; break; }
        from.y = f->s->y;
        if (f->nav.nearest(from, 6.0f, at)) {}
        Vec3 look = mid - at;
        const Vec3 size = r.hi - r.lo;                          // a corridor is looked along, not at
        if (std::max(size.x, size.z) > 3 * std::min(size.x, size.z)) (size.x > size.z ? look.z : look.x) = 0;
        if (lengthXZ(look) > .3f) yaw = std::atan2(look.x, look.z);
    } else if (storey == t.storeys() && !f->s->dos.empty()) { at = f->s->dos[0].pos; at.y = f->s->y; yaw = f->s->dos[0].yaw; }
    m_in.player = at; m_in.eye = at + Vec3(0, 1.6f, 0);
    m_page.close(); m_pressIn = 0; m_doings.cradleOut();
    m_tower = tower; m_storey = storey; m_car = -1;
    m_lifts.reset(tower, 5);
    solidsChanged();
    return true;
}

void Towers::update(Renderer& gfx, const TowerFeed& f) {
    m_in = f;
    if (m_pressIn > 0 && (m_pressIn -= f.dt) <= 0) m_press = true;
    m_in.press = f.press || m_press;
    m_press = false;
    where(f);
    m_store.collect(f.dt, f.wait);
    if (m_lifts.tower() >= 0 && (m_tower >= 0 || m_eyeTower >= 0 || !m_store.all().empty())) {
        const int tower = m_lifts.tower();
        const auto ready = [&](int n) { return tower != m_tower || (n != m_storey && m_car < 0) || m_render.ready(tower, n); };
        const auto blocked = [&](int i) {
            if (tower != m_tower) return false;
            float looks;
            const TowerAt& t = towers()[(size_t)tower];
            const Vec3 d = f.player - towerCar(t, i, m_lifts.car(i).y, &looks);
            const float u = dot(d, t.plan.dir(looks, 0, 0)), v = std::fabs(dot(d, t.plan.dir(0, 0, 1)));
            return std::fabs(d.y) < 1.2f && v < .5f * kDoorWide + .2f && u > kCarU - .25f && u < 1.55f;
        };
        m_lifts.update(f.dt, ready, blocked);
    }
    {
        TowerFolkFeed w;
        w.dt = std::min(f.dt, .1f); w.hour = f.hour; w.day = f.day; w.player = f.player; w.tower = m_tower; w.storey = m_storey; w.car = m_car;
        const int t = m_tower >= 0 ? m_tower : m_lifts.tower();
        w.alarm = t >= 0 && m_alarm.ringing(t); w.dark = t >= 0 && m_alarm.dark(t); w.shut = w.alarm || w.dark;
        m_folk.update(w, m_store, m_lifts);
    }
    doors(f);
    happen(m_in);
    m_inRoom = false;
    if (const TowerFloor* h = here()) {
        const Vec3 p = f.player + Vec3(0, 1, 0);
        float least = 1e9f;
        for (const NyRoom& r : h->s->rooms.rooms) {
            if (p.x < r.lo.x || p.x > r.hi.x || p.y < r.lo.y || p.y > r.hi.y || p.z < r.lo.z || p.z > r.hi.z) continue;
            const float size = (r.hi.x - r.lo.x) * (r.hi.z - r.lo.z);
            if (size >= least) continue;
            least = size;
            std::snprintf(m_roomName, sizeof m_roomName, "%s", r.name);
            m_room.kind = RoomKind::Hideout; m_room.minp = r.lo; m_room.maxp = r.hi;
            m_room.ambient = r.ambient; m_room.muffle = r.muffle; m_room.weatherSeal = true; m_room.name = m_roomName;
            m_inRoom = true;
        }
    }
    if (!m_inRoom && m_car >= 0) {                              // the shafts are no rooms, a car is one
        const Vec3 c = m_lifts.middle(m_car);
        m_room.kind = RoomKind::Hideout; m_room.minp = c - Vec3(1.1f, .2f, 1.1f); m_room.maxp = c + Vec3(1.1f, 2.6f, 1.1f);
        m_room.ambient = .12f; m_room.muffle = .85f; m_room.weatherSeal = true; m_room.name = "lift";
        m_inRoom = true;
    }
    solidsChanged();
    TowerDraw d;
    d.store = &m_store; d.lifts = &m_lifts; d.tower = m_eyeTower; d.storey = m_eyeStorey; d.stair = m_eyeStair;
    if (m_car >= 0 && m_eyeTower == m_tower) d.next = m_lifts.car(m_car).to;
    d.seconds = f.seconds; d.lit = m_eyeTower < 0 || !m_alarm.dark(m_eyeTower);
    d.rough = m_eyeTower >= 0 && towers()[(size_t)m_eyeTower].kind == TowerKind::Site;
    if (m_eyeTower >= 0) for (const TowerFlame& q : m_alarm.flames()) d.flames.push_back({ q.pos, q.size });
    if (m_doings.cradle().out) d.cradles.push_back({ m_doings.cradle().at, m_doings.cradle().face });
    TowerDraw::Cradle hang;
    for (int i = 0; i < kTowers; ++i) if (towers()[(size_t)i].found && towers()[(size_t)i].inside(f.eye, 70.0f) && cleaners(i, f.hour, f.seconds, hang) && lengthSq(hang.at - f.eye) < sq(95.0f)) d.cradles.push_back(hang);
    m_render.update(gfx, d, f.eye, f.wait);
}

} // namespace pm
