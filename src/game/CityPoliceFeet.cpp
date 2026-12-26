// People of the services: who they are, how they get there, how they walk. See CityPoliceWorks.h.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr float kNear = 42.0f;                             // so far a way is searched square by square, beyond by the pavements
constexpr float kShoulder = 0.23f;                         // what may not go through a wall while walking; ways are found for more

const char* unitName(uint32_t seed) {
    static const char* const word[] = { "Adam", "Boy", "Charlie", "David", "Edward", "Frank", "George", "Henry" };
    static const char* const number[] = { "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Nine" };
    static char text[24];
    std::snprintf(text, sizeof text, "%s %s", number[mix(seed, 71) & 7u], word[mix(seed, 72) & 7u]);
    return text;
}
}

// ---- who they are -----------------------------------------------------------------------------------
int PoliceWorks::enlist(PoliceRole role, const Vec3& at, float yaw, uint32_t seed) {
    int id = -1;
    for (size_t i = 0; i < men.size() && id < 0; ++i) if (!men[i].here) id = (int)i;
    if (id < 0) { men.emplace_back(); id = (int)men.size() - 1; }
    men[(size_t)id] = PoliceMan();
    PoliceMan& m = men[(size_t)id];
    m.here = true; m.id = id; m.serial = ++serial; m.role = role;
    m.seed = seed ? seed : mix(rng, serial);
    m.pos = m.was = m.goal = at; m.yaw = m.yawWas = m.turnTo = yaw;
    const uint32_t s = m.seed;
    m.woman = unit(s, 1) < (role == PoliceRole::TowHand || role == PoliceRole::Fireman ? .15f : .40f);
    m.scale = (m.woman ? .925f : .985f) + .055f * folk::both(s, 2);
    m.temper = (PoliceTemper)std::min((int)(unit(s, 3) * (float)kPoliceTempers), kPoliceTempers - 1);
    m.skin = (uint8_t)(mix(s, 4) % 12u);
    m.unit = unitName(s);
    m.travel = m.travelWas = 3.0f * unit(s, 5);
    const std::string sur = PoliceWords::surname(s);
    switch (role) {
    case PoliceRole::Warden:   m.wear = PoliceWear::Warden; m.outfit = 11; m.name = "Warden " + sur; break;
    case PoliceRole::TowHand:  m.wear = PoliceWear::Tow; m.outfit = 10; m.name = sur + ", tow crew"; break;
    case PoliceRole::Medic:    m.wear = PoliceWear::Medic; m.outfit = 3; m.name = "Medic " + sur; break;
    case PoliceRole::Fireman:  m.wear = PoliceWear::Fireman; m.outfit = 5; m.name = "Firefighter " + sur; break;
    case PoliceRole::Sergeant: m.wear = PoliceWear::Sergeant; m.outfit = 7; m.name = "Sergeant " + sur; break;
    case PoliceRole::Rider:    m.wear = PoliceWear::Rider; m.outfit = 7; m.name = "Officer " + sur; m.mounted = true; m.horse = (uint8_t)(mix(s, 6) % 3u); break;
    case PoliceRole::Civilian: {
        // Anything but the navy of those they have to do with.
        m.outfit = (uint8_t)(mix(s, 7) % 12u);
        if (m.outfit == 7) m.outfit = 4;
        m.name = m.woman ? "A woman" : "A man";
        break;
    }
    default:                   m.wear = role == PoliceRole::Guard ? PoliceWear::OfficerVest : PoliceWear::Officer; m.outfit = 7; m.name = "Officer " + sur; break;
    }
    m.vest = policeOfficer(role) && !m.mounted && (night() || feed.rain > .4f) && unit(s, 8) < .5f;
    m.lookIn = .2f * unit(s, 9);
    return id;
}
void PoliceWorks::dismiss(int id) {
    if (!valid(id)) return;
    PoliceMan& m = men[(size_t)id];
    for (PoliceMan& o : men) { if (o.mate == id) o.mate = -1; if (o.face == id) o.face = -9; }
    for (PoliceSpeech& s : speech) if (s.man == id) s.man = -2;
    m.here = false; m.search.reset(); m.way.clear(); m.route.clear();
}
bool PoliceWorks::looked(const Vec3& p) const {
    const Vec3 d = landUp(p) + Vec3(0, 1.0f, 0) - eyeAt;
    const float away = length(d);
    if (away < 7.0f) return true;
    if (away > 190.0f || dot(d, feed.look) < away * (feed.cosView - .06f)) return false;
    return ground.sees(feed.eye, p + Vec3(0, 1.5f, 0)) || ground.sees(feed.eye, p + Vec3(0, .5f, 0));
}
bool PoliceWorks::mayCome(const Vec3& p) const { return lengthXZ(p - you) > 24.0f && lengthXZ(p - feed.eye) > 18.0f && !looked(p); }

// ---- orders ---------------------------------------------------------------------------------------------
void PoliceWorks::go(int id, const Vec3& to, float pace, float near_) {
    PoliceMan& m = men[(size_t)id];
    m.goal = to; m.want = pace; m.near_ = near_; m.going = true; m.lost = m.planned = false;
    m.way.clear(); m.route.clear(); m.leg = 0; m.stuck = 0.0f; m.asked = 9.0f; m.crossing = -1;
    if (m.search) m.search->stop();
    m.face = -9;
}
void PoliceWorks::follow(PoliceMan& m, const Vec3& to, float pace, float near_) {
    if (!m.going) { go(m.id, to, pace, near_); return; }
    m.want = pace; m.near_ = near_;
    const float off = length(m.goal - to), away = lengthXZ(to - m.pos);
    if (off < std::max(.35f, .07f * away)) return;
    if (m.asked < (away < 8.0f ? .2f : .55f)) return;
    // The old way is gone on with until there is a better one.
    m.goal = to; m.planned = false; m.asked = 0.0f; m.route.clear();
    if (m.search) m.search->stop();
}
void PoliceWorks::halt(int id) {
    PoliceMan& m = men[(size_t)id];
    if (m.going) m.turnTo = m.yaw;
    m.going = false; m.goal = m.pos; m.way.clear(); m.route.clear(); m.crossing = -1;
    if (m.search) m.search->stop();
}

// ---- the way --------------------------------------------------------------------------------------------------
void PoliceWorks::plan(PoliceMan& m) {
    const float r = m.mounted ? .62f : PoliceGround::kBody;
    if (lengthXZ(m.goal - m.pos) > kNear && m.route.empty() && !m.mounted && m.pos.y > -.6f) {
        if (longWays <= 0) return;
        --longWays;
        if (!ground.road(m.pos, m.goal, m.route)) { m.lost = true; m.going = false; return; }
        ground.pull(m.pos, m.route, PoliceGround::kBody, 10);
    }
    const Vec3 to = m.route.empty() ? m.goal : m.route.front();
    const float away = lengthXZ(to - m.pos);
    if (away < 26.0f && std::fabs(to.y - m.pos.y) < 1.2f && (!m.search || m.search->state() != PoliceWay::Busy) && ground.line(m.pos, to, r)) {
        m.way.assign(1, to); m.leg = 0; m.planned = true;
        return;
    }
    if (squares <= 0) return;
    if (!m.search) m.search = std::make_unique<PoliceWay>();
    if (m.search->state() == PoliceWay::Idle || length(m.search->goal() - to) > .05f) {
        m.search->begin(m.pos, to, r, m.route.empty() ? std::max(m.near_, .4f) : 1.0f, m.mounted ? 9000 : 6000);
        if (m.part == PolicePart::Flank) m.search->avoid({ you, 14.0f, 2.4f });
    }
    const int before = m.search->opened(), share = std::min(squares, 90);
    const PoliceWay::State s = m.search->step(ground, share);
    squares -= std::max(1, m.search->opened() - before);
    if (s == PoliceWay::Busy) return;
    if (s == PoliceWay::Found && !m.search->way().empty()) {
        m.way = m.search->way(); m.leg = 0; m.planned = true;
        // He has walked on meanwhile: the first bends may lie behind him.
        for (size_t i = std::min<size_t>(m.way.size() - 1, 3); i > 0; --i) if (ground.line(m.pos, m.way[i], kShoulder)) { m.leg = i; break; }
    } else if (!m.route.empty()) { m.route.erase(m.route.begin()); }      // a corner that cannot be stood on: the next one
    else { m.lost = true; m.going = false; m.turnTo = m.yaw; }
    m.search->stop();
}
bool PoliceWorks::mayCross(int c) const {
    if (c < 0) return true;
    const Crossing& x = walk->crossing(c);
    if (x.signalled) return roads->light(x.node, x.link) == Light::Red && roads->lightRemaining(x.node, x.link) > .45f * x.length;
    for (int i = 0; i < feed.trafficCount; ++i) {
        const PoliceTraffic& v = feed.traffic[i];
        const Vec3 d = x.mid - v.pos;
        const float speed = lengthXZ(v.vel);
        if (speed > .5f && lengthXZ(d) < speed * 4.0f + 3.0f && dot(d, v.vel) > 0.0f) return false;
    }
    return true;
}

// ---- walking it --------------------------------------------------------------------------------------------------
void PoliceWorks::move(PoliceMan& m) {
    m.was = m.pos; m.yawWas = m.yaw; m.travelWas = m.travel;
    if (m.aboard) return;
    m.asked += kDt;
    m.flinch = std::max(0.0f, m.flinch - kDt * 2.0f);
    if (m.doesFor >= 0.0f && (m.doesFor -= kDt) < 0.0f) { m.does = PoliceDo::Nothing; m.doesFor = -1.0f; }
    if (m.down > 0.0f) m.down -= kDt;
    if (m.down > 0.0f || m.health <= 0.0f) { m.speed = 0.0f; m.settle = 1.0f; m.going = false; return; }
    Vec3 dir;
    float want = 0.0f;
    m.paused = std::max(0.0f, m.paused - kDt);
    if (m.going && m.paused <= 0.0f) {
        while (m.leg < m.way.size()) {
            const bool end_ = m.leg + 1 == m.way.size() && m.route.size() <= 1;
            const Vec3 d = m.way[m.leg] - m.pos;
            const float away = lengthXZ(d), near_ = end_ ? std::max(m.near_, .12f) : clampf(.12f * m.speed, .30f, .8f);
            if (away < near_ && std::fabs(d.y) < 1.3f) { ++m.leg; continue; }
            dir = Vec3(d.x, 0, d.z) * (1.0f / std::max(away, .001f));
            want = m.want;
            if (end_) want = std::min(want, std::max(.5f, 3.2f * away));
            else if (m.leg + 1 < m.way.size() && away < 1.6f) {                 // slower into a bend, by how sharp it is
                const Vec3 n = m.way[m.leg + 1] - m.way[m.leg];
                const float c = dot(dir, n * (1.0f / std::max(lengthXZ(n), .01f)));
                want = std::min(want, lerpf(2.0f, m.want, saturate(.5f + .5f * c)));
            }
            break;
        }
        if (m.leg >= m.way.size() && m.planned) {
            if (!m.route.empty()) { m.route.erase(m.route.begin()); m.planned = m.route.empty() && lengthXZ(m.goal - m.pos) < std::max(m.near_, .3f); m.way.clear(); m.leg = 0; if (m.planned) m.going = false; }
            else { m.going = false; m.turnTo = m.yaw; }
        }
        // A roadway ahead: whoever walks waits for the light, whoever runs for the car.
        if (want > 0.0f && !m.mounted && m.pos.y > -.4f) {
            const Vec3 next = m.pos + dir * std::max(.7f, m.speed * .25f);
            const bool in = ground.onRoad(m.pos);
            if (!in && ground.onRoad(next)) {
                if (m.want < 2.2f) {
                    if (m.crossing < 0) {
                        float least = sq(8.0f);
                        for (int i = 0; i < walk->crossingCount(); ++i) if (const float d = lengthSq(walk->crossing(i).mid - m.pos - dir * 4.0f); d < least + sq(walk->crossing(i).halfRoad)) { least = d - sq(walk->crossing(i).halfRoad); m.crossing = i; }
                        m.reach = 0.0f;
                    }
                    if (m.crossing >= 0 && (m.reach += kDt) < 40.0f && !mayCross(m.crossing)) { want = 0.0f; walk->crossing(m.crossing).waiting = .5f; }
                } else for (int i = 0; i < feed.trafficCount; ++i) {
                    const PoliceTraffic& v = feed.traffic[i];
                    const float s = lengthXZ(v.vel);
                    if (s < 1.5f || lengthSq(v.pos - next) > sq(s * 1.1f + v.half + 1.0f)) continue;
                    if (dot(next - v.pos, v.vel) > 0.0f && std::fabs(cross(v.vel * (1.0f / s), next - v.pos).y) < 1.8f) { want = 0.0f; break; }
                }
            } else if (in && m.crossing >= 0) walk->crossing(m.crossing).occupied = std::max(walk->crossing(m.crossing).occupied, .5f);
            else if (!in) m.crossing = -1;
        }
    }
    // Speed comes and goes as a body lets it.
    m.speed = moveTowards(m.speed, want, (want > m.speed ? 4.2f : 7.5f) * kDt);
    const float face = m.paused > 0.0f ? policeYaw(m.pos, you) : m.going && want > 0.0f ? std::atan2(dir.x, dir.z) : m.face == PoliceMan::kYou ? policeYaw(m.pos, you) : m.face >= 0 && valid(m.face) ? policeYaw(m.pos, men[(size_t)m.face].pos) : m.turnTo;
    const float turn = wrapPi(face - m.yaw), rate = (m.mounted ? 1.6f : m.speed > 3.0f ? 6.5f : 4.6f) * kDt;
    if (m.going || std::fabs(turn) > .05f) m.yaw = wrapPi(m.yaw + clampf(turn, -rate, rate));
    if (m.speed < .02f || !m.going || m.paused > 0.0f) { if (!m.going) m.speed = std::max(0.0f, m.speed - 4.0f * kDt); m.settle = std::min(1.0f, m.settle + kDt / .35f); if (m.speed < .02f || !m.going || m.paused > 0.0f) return; }
    m.settle = std::max(0.0f, m.settle - kDt / .2f);
    // Round each other, and round whoever is about.
    Vec3 off;
    const float rs = m.mounted ? 1.5f : .85f;
    auto shy = [&](const Vec3& p, float r) {
        const Vec3 d(m.pos.x - p.x, 0, m.pos.z - p.z);
        const float a = lengthXZ(d);
        if (a > r || a < 1e-3f || std::fabs(p.y - m.pos.y) > 1.5f) return;
        // To the side rather than back: two who meet head on both go right.
        const Vec3 right(dir.z, 0, -dir.x);
        const float s = dot(d, right);
        off += (d * (1.0f / a) + right * (s > -.05f ? .9f : -.9f)) * (1.0f - a / r);
    };
    for (const PoliceMan& o : men) if (o.here && !o.aboard && o.id != m.id && std::fabs(o.pos.x - m.pos.x) < rs) shy(o.pos, rs);
    for (int i = 0; i < feed.peopleCount; ++i) if (std::fabs(feed.people[i].pos.x - m.pos.x) < .75f) shy(feed.people[i].pos, .75f);
    if (m.part != PolicePart::Chase && m.part != PolicePart::Second) shy(you, .8f);
    const float amount = lengthXZ(off);
    if (amount > .7f) off = off * (.7f / amount);
    const float slow = clampf(std::cos(wrapPi(face - m.yaw)) + .35f, .15f, 1.0f), step = m.speed * slow * kDt;
    const float r = m.mounted ? .5f : kShoulder, high = landAt(m.pos);
    auto put = [&](const Vec3& d) {
        Vec3 p = m.pos + d;
        p.y = ground.floor(p.x, p.z, m.pos.y);
        if (p.y < m.pos.y - .62f || !ground.fits(p, r) || !PoliceGround::level(high, p.x, p.z, p.y)) return false;
        m.travel += lengthXZ(p - m.pos);
        m.pos = p;
        return true;
    };
    const Vec3 way = normalizeSafe(dir + off, dir) * step, plain = dir * step;
    const Vec3 from = m.pos;
    if (!put(way) && !put(plain) && !(std::fabs(plain.x) > 1e-4f && put(Vec3(signf(plain.x) * step * .7f, 0, 0)))) if (std::fabs(plain.z) > 1e-4f) put(Vec3(0, 0, signf(plain.z) * step * .7f));
    // Getting nowhere for a while: think again, from here.
    if (lengthXZ(m.pos - from) < .35f * step) m.stuck += kDt; else m.stuck = std::max(0.0f, m.stuck - .5f * kDt);
    if (m.stuck > .8f && m.planned) { m.planned = false; m.route.clear(); if (m.search) m.search->stop(); m.stuck = 1.0f; m.way.clear(); m.leg = 0; }
    if (m.stuck > 5.0f) { m.lost = true; m.going = false; m.speed = 0.0f; m.turnTo = m.yaw; }
}
void PoliceWorks::walkAll() {
    squares = 170; longWays = 1;
    // Each in turn is the first to be given a way, and those after the player before all.
    const int n = (int)men.size();
    for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < n; ++k) {
            PoliceMan& m = men[(size_t)((k + planTurn) % n)];
            if (m.here && m.going && !m.planned && !m.aboard && (m.part != PolicePart::None) == (pass == 0)) plan(m);
        }
    if (n) planTurn = (planTurn + 1) % n;
    for (PoliceMan& m : men) if (m.here) move(m);
    // The dead are carried off when nobody looks, after a while.
    for (PoliceMan& m : men) if (m.here && m.health <= 0.0f && (m.clock += kDt) > 45.0f && lengthXZ(m.pos - you) > 26.0f && !looked(m.pos)) dismiss(m.id);
    // Whoever leaves is gone as soon as nobody would see him go.
    for (PoliceMan& m : men) {
        if (!m.here || !m.leaving) continue;
        m.clock += kDt;
        const float away = lengthXZ(m.pos - you);
        if (m.car >= 0 && away < 90.0f && patrol(m.car)) { crewBack(m); continue; }
        if (away > 26.0f && !looked(m.pos)) { dismiss(m.id); continue; }
        if (!m.going) {
            Vec3 to;
            const float pace = std::max(m.want, 1.2f);
            if (walk->randomSpot(m.pos, 25.0f, 80.0f, rng, to) && lengthXZ(to - you) > away * .8f && ground.settle(to, .3f, 1.5f)) go(m.id, to, pace);
            m.leaving = true; m.want = pace;
        }
    }
}

} // namespace pm
