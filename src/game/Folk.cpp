#include "Folk.h"
#include "Townsfolk.h"
#include "FolkBody.h"
#include "../world/LandHeight.h"
#include "../world/NyElevated.h"
#include "../world/NySubway.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
using folk::mix;
using folk::unit;

constexpr uint32_t kPath = 0x10000000u, kTrain = 0x20000000u, kKind = 0xF0000000u;
constexpr int   kSlots = 128;                     // walkers a way has at the most
constexpr float kThink = 0.2f;                    // seconds between two looks at who should be there

constexpr float kHold = 8.0f;                     // metres beyond the reach before they are let go

Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }

// How long somebody stays at a place, seconds.
float stay(FolkJob j) {
    switch (j) {
    case FolkJob::Work:   return 5400.0f;
    case FolkJob::Sit:    return 260.0f;
    case FolkJob::Busk:   return 7200.0f;
    case FolkJob::Sport:  return 300.0f;
    case FolkJob::Listen: return 120.0f;
    case FolkJob::Wait:   return 110.0f;
    case FolkJob::Browse: case FolkJob::Look: return 75.0f;
    default: return 130.0f;
    }
}
uint32_t turn(double seconds, float each, uint32_t seed) { return (uint32_t)(int64_t)std::floor(seconds / (double)each + (double)unit(seed, 21)); }

// How far an eye is from a box.
float awayFrom(const Vec3& e, const Vec3& lo, const Vec3& hi) {
    const float dx = std::max({ lo.x - e.x, e.x - hi.x, 0.0f }), dz = std::max({ lo.z - e.z, e.z - hi.z, 0.0f });
    return std::sqrt(dx * dx + dz * dz);
}
} // namespace

void Folk::survey(const NewYork& city, const NyDetail& detail, const StandTops& tops, uint32_t seed) {
    m_plan.survey(city, detail, tops, seed);
    m_city = &city;
    m_tops = &tops;
    m_seed = seed;
    m_people.clear(); m_by.clear();
    m_fresh = true;
}

void Folk::surveyStreets(const NewYork& city, const StandTops& tops, WalkNet& walk, const RoadNet& roads, uint32_t seed) {
    m_plan.surveyStreets(city, tops, walk, seed);
    m_city = &city;
    m_tops = &tops; m_walk = &walk; m_roads = &roads;
    m_seed = seed;
    m_people.clear(); m_by.clear();
    m_fresh = true;
}

void Folk::sortCells() {
    if (m_cells.empty()) m_cells.resize(64 * 64);
    for (int c : m_used) m_cells[(size_t)c].clear();
    m_used.clear();
    for (size_t i = 0; i < m_people.size(); ++i) {
        const int c = cellOf(m_people[i]->pos.x, m_people[i]->pos.z);
        if (m_cells[(size_t)c].empty()) m_used.push_back(c);
        m_cells[(size_t)c].push_back((int)i);
    }
}

// Time enough to get over while the cars that would come through are held.
bool Folk::mayCross(int crossing, float metres) const {
    const Crossing& x = m_walk->crossing(crossing);
    return m_roads->light(x.node, x.link) == Light::Red && m_roads->lightRemaining(x.node, x.link) > metres / 1.35f + 0.5f;
}

void Folk::init(const HumanRig& mesh) { m_mesh = mesh; }

std::unique_ptr<NyMover> Folk::makeProps() {
    auto p = std::make_unique<FolkProps>();
    m_props = p.get();
    return p;
}

float Folk::Floor::under(float x, float z, float near_) const {
    const float land = hill ? Land::floorAt(x, z) : 0.0f;
    if (level || !tops) return flat + land;
    float y = 0.0f;
    near_ -= land;
    const bool on = tops->below(x, z, near_ + 0.36f, y);
    const bool ground = !tops->noGround(x, z, near_) && near_ > -0.36f;
    if (on) return (ground ? std::max(y, 0.0f) : y) + land;
    return (ground ? 0.0f : near_) + land;
}

// ---- who should be there --------------------------------------------------------------
bool Folk::wants(int i, const float* full, const FolkFeed& f, uint32_t& life) const {
    const FolkSpot& s = m_plan.spots[(size_t)i];
    // Two who talk come and go together: both ask the first one's number.
    const uint32_t seed = s.job == FolkJob::Talk && s.role ? m_plan.spots[(size_t)s.mate].seed : s.seed;
    life = turn(f.seconds, stay(s.job) * (0.75f + 0.5f * unit(seed, 22)), seed);
    if (s.busker >= 0) {
        const FolkBusker& b = m_plan.buskers[(size_t)s.busker];
        if (!b.playing(f.seconds, f.hour, f.rain, b.at.y < -1.5f)) return false;
        if (s.job == FolkJob::Busk) return true;
    }
    if (s.act[0] == FolkAct::Barber) { uint32_t other; if (s.mate < 0 || !wants(s.mate, full, f, other)) return false; }
    return unit(seed, 1000u + life) < full[(int)s.job] * s.busy;
}

void Folk::gatherRoom(int i, const FolkFeed& f, float extra) {
    const FolkRoom& r = m_plan.rooms[(size_t)i];
    float full[(int)FolkJob::Count];
    for (int j = 0; j < (int)FolkJob::Count; ++j) full[j] = folkCrowd(r, (FolkJob)j, f.hour, f.rain);
    const Vec3 low = f.eye - Vec3(0, 1.0f, 0);
    for (int k = r.spot0; k < r.spot0 + r.spots; ++k) {
        const FolkSpot& s = m_plan.spots[(size_t)k];
        const float d = length(s.at - low);
        uint32_t life;
        if (d > reach || !wants(k, full, f, life)) continue;
        bool shut = false;
        for (const Keep& c : closed) shut |= lengthXZ(s.at - c.at) < c.radius && std::fabs(s.at.y - c.at.y) < 2.0f;
        if (shut) continue;
        // Whoever makes the place what it is comes before the rest.
        const float first = s.job == FolkJob::Work || s.job == FolkJob::Busk ? -12.0f : 0.0f;
        m_want.push_back({ d + extra + first, (uint32_t)k, life, s.at });
    }
    const float share = walkers(i, f);
    if (share <= 0.0f) return;
    for (int k = r.path0; k < r.path0 + r.paths; ++k) {
        const FolkPath& p = m_plan.paths[(size_t)k];
        const int most = std::min(kSlots, 1 + (int)(p.way.long_ / (r.kind == FolkHall::Street ? (p.way.gates.empty() ? 7.0f : 3.2f) : 16.0f)));
        for (int n = 0; n < most; ++n) {
            const uint32_t key = kPath + (uint32_t)(k * kSlots + n), seed = mix(p.seed, (uint32_t)n);
            const uint32_t life = turn(f.seconds, 200.0f, seed);
            if (unit(seed, 1000u + life) > share * p.busy) continue;
            const auto had = m_by.find(key);
            const Vec3 at = had != m_by.end() && had->second->life == life ? had->second->pos : p.real(p.way.spot(p.way.long_ * unit(seed, 2000u + life)).p);
            const float d = length(at - low);
            if (had == m_by.end()) {                        // nobody begins in the middle of a road
                const float s = p.way.long_ * unit(seed, 2000u + life);
                bool over = false;
                for (const FolkWay::Gate& g : p.way.gates) over |= s > g.a - 0.5f && s < g.b + 0.5f;
                if (over) continue;
            }
            if (d < reach) m_want.push_back({ d + extra - 2.0f, key, life, at });
        }
    }
}

// The places in a car, all trains alike: benches down both sides, the rail over
// them, the poles by the doors.
const std::vector<Folk::Seat>& Folk::seats() {
    static const std::vector<Seat> all = [] {
        std::vector<Seat> v;
        for (int side = 0; side < 2; ++side) {
            const float e = side ? 1.0f : -1.0f;
            for (float z : { -6.80f, -6.22f, -3.62f, -3.04f, -2.46f, -1.88f, -1.30f, 1.30f, 1.88f, 2.46f, 3.04f, 3.62f, 6.22f })
                v.push_back({ Vec3(e * 1.04f, 0, z + 0.02f * e), -e * HALF_PI, 0 });
            for (float z : { -3.4f, -1.7f, 1.8f, 3.3f }) v.push_back({ Vec3(e * 0.36f, 0, z + 0.3f * e), e * HALF_PI, 1 });
        }
        for (float z : { -4.9f, 0.0f, 4.9f }) for (int k = 0; k < 2; ++k) v.push_back({ Vec3(k ? 0.42f : -0.42f, 0, z), k ? -HALF_PI : HALF_PI, 2 });
        return v;
    }();
    return all;
}

void Folk::gatherTrains(const FolkFeed& f) {
    const std::vector<Seat>& s = seats();
    const Vec3 low = f.eye - Vec3(0, 1.0f, 0);
    for (int line = 0; line < 2; ++line) {
        const bool el = line == 0;
        if (!el && noSubway) continue;     // under:
        // From the street the trains overhead are boxes with lit windows; from below ground there are none.
        if (el ? f.eye.y < 3.0f || f.eye.y > 40.0f : f.eye.y > -3.0f) continue;
        FolkRoom r;
        r.kind = el ? FolkHall::Elevated : FolkHall::Subway;
        const float full = 0.55f * folkCrowd(r, FolkJob::Wait, f.hour, 0.0f);
        for (int t = 0; t < (el ? nyel::kTrains : nysub::kTrains); ++t)
            for (int c = 0; c < (el ? nyel::kCars : nysub::carsOf(t)); ++c) {
                const Vec3 mid = el ? nyel::car(f.seconds, t, c).pos : nysub::car(f.seconds, t, c).pos;
                const float d = length(mid - low);
                if (d > 58.0f) { if (d > 160.0f) c += 5; continue; }
                Person probe;
                probe.rides = true; probe.el = el; probe.train = t; probe.car = c;
                for (int k = 0; k < (int)s.size(); ++k) {
                    const uint32_t key = kTrain + (uint32_t)(((line * 8 + t) * 8 + c) * 64 + k), seed = mix(m_seed, key);
                    const uint32_t life = turn(f.seconds, 260.0f, seed);
                    if (unit(seed, 1000u + life) > full * (s[(size_t)k].kind ? 0.45f : 1.0f)) continue;
                    probe.in = s[(size_t)k].in;
                    ride(probe, f.seconds);
                    m_want.push_back({ length(probe.pos - low) + 1.0f, key, life, probe.pos });
                }
            }
    }
}

bool Folk::looked(const FolkFeed& f, const Vec3& p) const {
    const Vec3 d = p + Vec3(0, 0.9f, 0) - f.eye;
    const float l = length(d);
    if (l > farOff) return false;
    if (l < 2.0f) return true;
    // A body is wider than its middle: some more when it is close.
    return dot(d, f.fwd) > l * (f.cosView - std::min(0.35f, 1.2f / l));
}

void Folk::think(const FolkFeed& f) {
    m_want.clear();
    for (int i = 0; i < (int)m_plan.rooms.size(); ++i) {
        const FolkRoom& r = m_plan.rooms[(size_t)i];
        if (!r.spots && !r.paths) continue;
        const float d = awayFrom(f.eye, r.lo, r.hi);
        if (d > reach) continue;
        if (noSubway && r.floor < -3.0f && std::any_of(nysub::ground().begin(), nysub::ground().end(), [&](const NyRect& g) { const Vec3 m = (r.lo + r.hi) * 0.5f; return m.x > g.x0 && m.x < g.x1 && m.z > g.z0 && m.z < g.z1; })) continue;     // under:
        const bool openAir = r.kind == FolkHall::Park || r.kind == FolkHall::Plaza || r.kind == FolkHall::Elevated || r.kind == FolkHall::Street;
        const float over = std::max({ r.lo.y - f.eye.y, f.eye.y - std::max(r.hi.y, r.floor + 3.0f), 0.0f });
        // Behind a wall, over a ceiling: seen through a door at best, so last in the queue.
        const float extra = openAir ? 1.5f * over : (d > 0.0f ? 8.0f + 0.6f * d : 0.0f) + 6.0f * over;
        if (d + extra > (openAir ? reach : 42.0f)) continue;
        gatherRoom(i, f, extra);
    }
    if (!m_walk) gatherTrains(f);
    std::sort(m_want.begin(), m_want.end(), [](const Want& a, const Want& b) { return a.score != b.score ? a.score < b.score : a.key < b.key; });

    for (auto& p : m_people) p->wanted = false;
    int n = 0;
    for (const Want& w : m_want) {
        if (n >= cap) break;
        ++n;
        const auto had = m_by.find(w.key);
        if (had != m_by.end() && (had->second->life == w.life || looked(f, had->second->pos))) had->second->wanted = true;
    }
    // Out go those nobody would miss, and only then is there room for others.
    for (size_t i = 0; i < m_people.size();) {
        Person& p = *m_people[i];
        const bool gone = p.away > reach + kHold;
        if (p.wanted || (!m_fresh && !gone && looked(f, p.pos))) { ++i; continue; }
        m_by.erase(p.key);
        m_spare.push_back(std::move(m_people[i]));
        m_people[i] = std::move(m_people.back());
        m_people.pop_back();
    }
    n = 0;
    for (const Want& w : m_want) {
        if (n++ >= cap || (int)m_people.size() >= cap) break;
        if (m_by.count(w.key) || (!m_fresh && looked(f, w.pos))) continue;
        if (f.afoot && lengthXZ(w.pos - f.player) < 0.75f && std::fabs(w.pos.y - f.player.y) < 1.5f) continue;      // the player stands there
        if (m_walk || (w.key & kKind) == kPath) {           // nor does anybody set off on top of somebody
            bool on = false;
            for (const auto& o : m_people) on |= std::fabs(o->pos.x - w.pos.x) < 0.6f && std::fabs(o->pos.z - w.pos.z) < 0.6f && std::fabs(o->pos.y - w.pos.y) < 1.0f;
            if (on) continue;
        }
        arrive(w, f);
    }
    m_fresh = false;
}

// ---- who they are ------------------------------------------------------------------------
void Folk::dress(Person& p, uint32_t seed) const {
    p.look = (int)(mix(seed, 31) >> 4);
    p.who.seed = mix(seed, 32);
    // As tall as people are, men and women.
    p.who.scale = p.look & 1 ? 0.915f + 0.045f * (unit(seed, 33) + unit(seed, 34) - 1.0f) * 1.4f : 0.985f + 0.05f * (unit(seed, 33) + unit(seed, 34) - 1.0f) * 1.4f;
    p.who.pair = 0; p.who.role = 0;
}

void Folk::arrive(const Want& w, const FolkFeed& f) {
    std::unique_ptr<Person> p;
    if (m_spare.empty()) p = std::make_unique<Person>();
    else { p = std::move(m_spare.back()); m_spare.pop_back(); }
    p->key = w.key; p->life = w.life; p->wanted = true; p->seen = false;
    p->walks = p->rides = false; p->path = -1; p->hall = -1; p->carry = FolkCarry::Free; p->fit = FolkFit();
    if ((w.key & kKind) == kTrain) board(*p, w.key, w.life);
    else if ((w.key & kKind) == kPath) setOff(*p, (int)((w.key - kPath) / kSlots), (int)((w.key - kPath) % kSlots), w.life, f);
    else sitOrStand(*p, (int)w.key, w.life, f);
    p->away = length(p->pos + Vec3(0, 0.9f, 0) - f.eye);
    m_by[p->key] = p.get();
    m_people.push_back(std::move(p));
}

namespace { bool openAir(FolkHall h) { return h == FolkHall::Street || h == FolkHall::Park || h == FolkHall::Plaza || h == FolkHall::Elevated; } }

// Which of the townsfolk this is, in what they put on for this weather. It may turn out
// to be a child, or somebody with a bag already: the act and the hands follow.
void Folk::clothe(Person& p, uint32_t seed, bool outdoors, FolkHall hall) const {
    p.town = -1;
    if (!town || !town->built()) return;
    TownsfolkMoment m;
    m.degrees = m_now.degrees; m.rain = m_now.rain; m.hour = m_now.hour;
    m.outdoors = outdoors; m.act = p.act; m.walks = p.walks;
    m.place = Townsfolk::placeOf(hall, p.job, p.act, m_city ? Townsfolk::zoneAt(*m_city, p.pos) : NyZone::Shops);
    const TownsfolkGuest g = town->arrive(seed, m, p.carry);
    p.town = g.look; p.act = g.act; p.carry = g.carry; p.who.scale = g.scale;
    p.look = (p.look & ~1) | (g.woman ? 1 : 0);
}

void Folk::sitOrStand(Person& p, int spot, uint32_t life, const FolkFeed& f) {
    const FolkSpot& s = m_plan.spots[(size_t)spot];
    // Two who talk in the street come and go by one number; they are not twins for that.
    const uint32_t seed = mix(s.role ? mix(s.seed, 71) : s.seed, life);
    dress(p, seed);
    p.hall = s.hall; p.job = s.job; p.fit = s.fit; p.pos = s.at; p.yaw = s.yaw;
    p.act = s.acts ? s.act[mix(seed, 35) % s.acts] : FolkAct::Stand;
    if (s.mate >= 0 && s.act[0] != FolkAct::Barber) {
        p.who.pair = mix(std::min(s.seed, m_plan.spots[(size_t)s.mate].seed), 36);
        p.who.role = s.role;
        if (s.job == FolkJob::Sit) {                       // they talk if there is somebody to talk to
            const FolkRoom& r = m_plan.rooms[(size_t)s.hall];
            float full[(int)FolkJob::Count];
            for (int j = 0; j < (int)FolkJob::Count; ++j) full[j] = folkCrowd(r, (FolkJob)j, f.hour, f.rain);
            uint32_t other;
            if (wants(s.mate, full, f, other)) p.act = FolkAct::SitTalk;
        }
    }
    if (p.act == FolkAct::Counter || p.act == FolkAct::Till) p.act = mix(seed, 37) % 3u ? FolkAct::Counter : FolkAct::Till;
    if (s.job == FolkJob::Busk && p.act == FolkAct::Violin) p.who.role = 0;
    const FolkHall h = m_plan.rooms[(size_t)s.hall].kind;
    clothe(p, seed, openAir(h), h);
}

void Folk::setOff(Person& p, int path, int slot, uint32_t life, const FolkFeed& f) {
    const FolkPath& w = m_plan.paths[(size_t)path];
    const uint32_t seed = mix(mix(w.seed, (uint32_t)slot), life);
    dress(p, seed);
    p.walks = true; p.path = path; p.hall = w.hall; p.job = FolkJob::Stand; p.act = FolkAct::Stand;
    const FolkHall kind = m_plan.rooms[(size_t)w.hall].kind;
    const bool rush = kind == FolkHall::Subway || kind == FolkHall::Terminal || kind == FolkHall::Tickets || kind == FolkHall::Elevated;
    p.pace = (rush ? 1.12f : 0.84f) + 0.26f * unit(seed, 41);
    p.dir = mix(seed, 42) & 1u ? 1.0f : -1.0f;
    p.s = w.way.long_ * unit(mix(w.seed, (uint32_t)slot), 2000u + life);
    p.side = 0; p.speed = p.pace; p.wait = 0; p.stuck = 0;
    const float u = unit(seed, 43);
    p.carry = u < 0.34f ? FolkCarry::Free : u < 0.50f ? FolkCarry::Phone : u < 0.68f ? FolkCarry::Bag : u < 0.82f ? FolkCarry::Case : u < 0.93f ? FolkCarry::Cup : FolkCarry::Paper;
    const bool wet = f.rain > 0.2f && (kind == FolkHall::Park || kind == FolkHall::Plaza || kind == FolkHall::Elevated || kind == FolkHall::Street);
    if (wet && unit(seed, 44) < 0.8f) p.carry = FolkCarry::Umbrella;
    Vec3 d;
    const FolkNode at = w.way.spot(p.s, &d);
    p.pos = at.p;
    if (kind == FolkHall::Street) {
        // Each has a line of their own, mostly on the right hand side of the pavement.
        p.pace = 1.12f + 0.42f * unit(seed, 41);
        p.lane = 0.12f + 0.88f * std::sqrt(unit(seed, 45));
        const float right = p.dir > 0 ? at.right : at.left, left = p.dir > 0 ? at.left : at.right;
        p.side = lerpf(-left, right, p.lane);
        p.pos += Vec3(d.z, 0, -d.x) * (p.dir * p.side);
    }
    p.pos = w.real(p.pos);
    p.yaw = std::atan2(d.x * p.dir, d.z * p.dir);
    clothe(p, seed, openAir(kind), kind);
    p.feet.place(p.pos, p.yaw, p.who.scale, p.who.seed);
}

void Folk::board(Person& p, uint32_t key, uint32_t life) {
    const uint32_t n = key - kTrain;
    const Seat& s = seats()[n % 64];
    dress(p, mix(mix(m_seed, key), life));
    p.rides = true; p.car = (int)(n / 64 % 8); p.train = (int)(n / 512 % 8); p.el = n / 4096 == 0;
    p.job = FolkJob::Sit; p.in = s.in;
    p.fit.sway = 0.8f;
    p.fit.seat = p.el ? 0.47f : 0.445f;
    p.act = s.kind == 0 ? FolkAct::Sit : FolkAct::Stand;
    clothe(p, mix(mix(m_seed, key), life), false, p.el ? FolkHall::Elevated : FolkHall::Subway);
    const uint32_t h = mix(p.who.seed, 51) % 6u;
    if (s.kind == 0) p.act = h < 2 ? FolkAct::SitPhone : h == 2 ? FolkAct::Sit : h == 3 ? FolkAct::SitPaper : h == 4 ? FolkAct::SitBook : FolkAct::SitDoze;
    else {
        p.job = FolkJob::Stand;
        // The rail is over the bench they face; for the short ones, too high.
        const float rail = p.el ? 1.88f : 1.82f;
        if (s.kind == 1 && p.who.scale >= 0.955f) { p.act = FolkAct::Strap; p.fit.hold = Vec3(0.10f, rail, 0.44f - 0.02f); }
        else if (s.kind == 2 && std::fabs(p.in.z) < 5.5f) {
            // Under the ground they stand a little before the door's middle; the old cars have only that one.
            if (!p.el) p.in.z -= 0.35f;
            p.act = FolkAct::Pole; p.fit.hold = Vec3(0.02f, p.in.x > 0 ? 1.20f : 1.34f, 0.42f);
        } else p.act = FolkAct::Bags;
    }
}

void Folk::ride(Person& p, double seconds) const {
    float yaw;
    if (p.el) {
        const nyel::Car c = nyel::car(seconds, p.train, p.car);
        const Vec3 d = heading(c.yaw), r(d.z, 0, -d.x);
        p.pos = c.pos + r * p.in.x + d * p.in.z + Vec3(0, nyel::kFloorY - nyel::kRailY, 0);
        yaw = c.yaw;
    } else {
        const nysub::Car c = nysub::car(seconds, p.train, p.car);
        p.pos = nysub::inside(c, p.in.x, 0.0f, p.in.z);
        yaw = c.yaw;
    }
    const Seat* at = nullptr;
    if (p.key) at = &seats()[(p.key - kTrain) % 64];
    p.yaw = yaw + (at ? at->yaw : 0.0f);
}

// ---- on their way ---------------------------------------------------------------------------
void Folk::walk(Person& p, const FolkFeed& f, float dt) {
    const FolkPath& path = m_plan.paths[(size_t)p.path];
    const FolkWay& way = path.way;
    Vec3 d;
    const FolkNode here = way.spot(p.s, &d);
    d = d * p.dir;
    const Vec3 r(d.z, 0, -d.x);
    const float right = p.dir > 0 ? here.right : here.left, left = p.dir > 0 ? here.left : here.right;

    // What is in the way, and to which side of it there is more room. Everybody keeps
    // to the right a little, as people do, so most of it settles itself.
    const bool street = m_walk && m_plan.rooms[(size_t)p.hall].kind == FolkHall::Street;
    float want = street ? lerpf(-left, right, p.lane) : std::min(0.32f, 0.6f * right), brake = 1.0f;
    auto meet = [&](const Vec3& o, float wide, const Vec3& vel) {
        const Vec3 e = o - p.pos;
        if (std::fabs(e.y) > 1.2f) return;
        const float a = dot(e, d), b = dot(e, r), closing = std::max(0.0f, p.speed - dot(vel, d));
        const float big = std::max(0.0f, wide - 0.65f);              // a stall, a crowd: seen sooner and passed for longer
        const float see = 1.3f + 1.4f * closing + 2.2f * big;
        if (a < -0.25f - big || a > see || std::fabs(b) > wide + 0.35f) return;
        // Pass where there is room, by preference on the side one is on already.
        const float need = wide + 0.10f, atR = p.side + b + need, atL = p.side + b - need;
        const bool fitsR = atR <= right, fitsL = atL >= -left;
        if (fitsR && (!fitsL || std::fabs(atR - p.side) <= std::fabs(atL - p.side) + 0.12f)) want = std::max(want, atR);
        else if (fitsL) want = std::min(want, atL);
        const float gap = std::fabs(b);
        if (gap < wide) brake = std::min(brake, saturate((a - 0.55f - big) / 0.9f));
    };
    // Whoever is inside already just walks out.
    if (street) for (const Keep& c : closed) if (lengthXZ(c.at - p.pos) > c.radius) meet(c.at, c.radius, Vec3());
    if (f.afoot) meet(f.player, 0.62f, Vec3());
    nearTo(p.pos, [&](const Person& o) {
        if (&o != &p && !o.rides) meet(o.pos, 0.52f, o.walks ? heading(o.yaw) * o.speed : Vec3());
    });
    want = clampf(want, -left, right);
    p.side += clampf(want - p.side, -0.75f * dt, 0.75f * dt) * saturate(p.speed / 0.5f + 0.15f);
    p.side = clampf(p.side, -left - 0.5f * dt, right + 0.5f * dt);

    // The end of the way, or somebody who will not move: a look round and back again.
    const float rest = way.ring ? 1e6f : p.dir > 0 ? way.long_ - p.s : p.s;
    float pace = p.pace * brake;
    // The kerb, and the light.
    bool queues = false;
    for (const FolkWay::Gate& g : way.gates) {
        const float to = p.dir > 0 ? g.a - p.s : p.s - g.b;
        if (to > 9.0f || to < g.a - g.b) continue;
        Crossing& x = m_walk->crossing(g.crossing);
        if (to <= 0.0f) { x.occupied = std::max(x.occupied, 0.6f); pace = std::max(pace, 1.25f * brake); queues = true; }
        else if (!mayCross(g.crossing, g.b - g.a)) {
            // Not all of them with their toes on the kerb.
            const float line = to - 0.25f - 1.6f * unit(p.who.seed, 46);
            pace = line <= 0.0f ? 0.0f : std::min(pace, 0.2f + 0.9f * line);
            x.waiting = std::max(x.waiting, 0.6f);
            queues = true;
        }
    }
    if (!way.level) {
        const float ahead = way.spot(p.s + 0.5f * p.dir).p.y;
        if (std::fabs(ahead - here.p.y) > 0.05f) pace = std::min(pace, 0.60f);
    }
    pace = std::min(pace, 0.10f + 1.1f * std::max(rest - 0.05f, 0.0f));
    if (p.wait > 0.0f) { p.wait -= dt; pace = 0.0f; }
    const float off = std::fabs(wrapPi(std::atan2(d.x, d.z) - p.yaw));
    pace *= saturate(1.35f - off * 0.9f);
    p.speed += clampf(pace - p.speed, -2.4f * dt, 1.3f * dt);
    p.speed = std::max(p.speed, 0.0f);
    p.stuck = (brake < 0.25f || p.barred) && p.wait <= 0.0f && !queues ? p.stuck + dt : 0.0f;
    const bool there = rest < 0.12f && p.speed < 0.25f && p.wait <= 0.0f;
    if (there || p.stuck > 2.6f) {
        const uint32_t h = mix(p.who.seed, (uint32_t)(int64_t)(f.seconds * 3.0));
        p.dir = -p.dir; p.side = -p.side; p.stuck = 0.0f;
        p.lane = 1.0f - p.lane;
        p.wait = there ? 1.5f + 6.0f * unit(h) : 0.3f;
        p.speed = 0.0f;
        d = -d;
    }
    const float was = p.s;
    p.s += p.dir * p.speed * dt;
    if (way.ring) p.s -= way.long_ * std::floor(p.s / way.long_);
    else p.s = clampf(p.s, 0.0f, way.long_);

    Vec3 d1;
    const FolkNode now = way.spot(p.s, &d1);
    d1 = d1 * p.dir;
    const Vec3 at = now.p + Vec3(d1.z, 0, -d1.x) * p.side;
    // A step to the side is a step, not a slide: no faster than feet go.
    Vec3 go = at - p.pos;
    go.y = 0;
    const float l = length(go), most = std::max(0.9f * p.speed + 0.35f, 1.15f * p.speed) * dt + 1e-5f;
    if (l > most) go = go * (most / l);
    // Whatever it was that did not fit after all: not one step nearer than an arm.
    p.barred = false;
    auto bar = [&](const Vec3& o, float room) {
        const Vec3 e = p.pos - o, n = e + go;
        if (std::fabs(e.y) < 1.2f && lengthXZ(n) < room && lengthXZ(n) < lengthXZ(e)) p.barred = true;
    };
    if (f.afoot) bar(f.player, 0.50f);
    nearTo(p.pos, [&](const Person& o) {
        if (&o != &p && !o.rides && std::fabs(o.pos.x - p.pos.x) < 1.0f && std::fabs(o.pos.z - p.pos.z) < 1.0f && (!o.walks || o.key < p.key)) bar(o.pos, 0.42f);
    });
    if (p.barred) { go = Vec3(); p.s = was; p.speed = std::max(0.0f, p.speed - 4.0f * dt); }
    const Vec3 vel = dt > 1e-5f ? go * (1.0f / dt) : Vec3();
    p.pos = path.real(Vec3(p.pos.x + go.x, now.p.y, p.pos.z + go.z));
    // While they wait they look at what is there; when it is over they turn.
    const float face = p.wait > 1.2f ? p.yaw : std::atan2(d1.x, d1.z) + clampf(0.6f * (want - p.side), -0.25f, 0.25f) * saturate(p.speed);
    p.yaw = wrapPi(p.yaw + clampf(wrapPi(face - p.yaw) * std::min(1.0f, 6.0f * dt), -2.6f * dt, 2.6f * dt));

    Floor floor;
    floor.tops = m_tops; floor.level = way.level; floor.flat = now.p.y; floor.hill = path.hill;
    p.feet.step(dt, p.pos, p.yaw, vel, floor);
}

void Folk::pose(Person& p, const FolkFeed& f) {
    const float t = (float)std::fmod(f.seconds, 36000.0) + 900.0f * unit(p.who.seed, 61);
    Vec3 at = p.pos;
    float yaw = p.yaw;
    if (p.walks) {
        FolkStride s;
        p.feet.stride(s);
        // Somebody who comes close is looked at, once.
        const Vec3 e = f.player - p.pos;
        const float l = lengthXZ(e);
        if (f.afoot && l < 3.2f && l > 0.4f && unit(p.who.seed, 62) < 0.6f) {
            const Vec3 h = heading(p.yaw);
            const float a = dot(e, h), b = dot(e, Vec3(h.z, 0, -h.x));
            if (a > 0.3f) s.look = Vec3(b, -0.05f * l, a) * smoothstep01((3.2f - l) / 0.9f) + Vec3(0, 0, 2.0f) * (1.0f - smoothstep01((3.2f - l) / 0.9f));
        }
        folkWalk(s, p.carry, t, p.who, p.pose);
        at = p.feet.at(); yaw = p.feet.yaw();
    } else {
        // Two who talk have one clock between them, or both would nod at once.
        const float shared = p.who.pair ? (float)std::fmod(f.seconds, 36000.0) : t;
        folkPose(p.act, shared, p.who, p.fit, p.pose);
    }
    p.place = matFromQuatPos(Quat::rotY(yaw), at);
    p.bones.resize((size_t)kHumanSkinBoneCount);
    folkBones(p.pose, m_mesh, p.place, p.bones.data());
}

void Folk::update(const FolkFeed& f, float dt) {
    dt = clampf(dt, 0.0f, 0.1f);
    m_now = f;
    ++m_frame;
    if (stage) { follow(f, dt); return; }
    // Somewhere else all of a sudden, or hours later: there is nobody to be surprised.
    float later = std::fabs(f.hour - m_hourWas);
    later = std::min(later, 24.0f - later);
    if (length(f.eye - m_eyeWas) > 30.0f || (m_hourWas >= 0.0f && later > 0.5f)) m_fresh = true;
    m_eyeWas = f.eye; m_hourWas = f.hour;
    m_think -= dt;
    if (m_fresh || m_think <= 0.0f) { m_think = kThink; think(f); }

    sortCells();
    if (m_props) m_props->clear();
    for (size_t i = 0; i < m_people.size(); ++i) {
        Person& p = *m_people[i];
        const bool first = !p.seen;
        if (p.rides) ride(p, f.seconds);
        if (p.walks) walk(p, f, dt);
        p.away = length(p.pos + Vec3(0, 0.9f, 0) - f.eye);
        const bool look_ = looked(f, p.pos) || p.away > farOff;
        // The further, the fewer pictures a second; behind the back, hardly any.
        const uint32_t each = first ? 1u : !look_ ? (p.away < 12.0f ? 3u : 8u) : p.walks || p.rides ? (p.away < 26.0f ? 1u : p.away < 55.0f ? 2u : 3u) : p.away < 16.0f ? 1u : p.away < 30.0f ? 2u : 4u;
        if ((m_frame + p.key) % each == 0) {
            pose(p, f);
        } else if (p.rides) {                                  // the train goes on, whatever they do in it
            p.place = matFromQuatPos(Quat::rotY(p.yaw), p.pos);
            folkBones(p.pose, m_mesh, p.place, p.bones.data());
        }
        p.seen = true;
        if (m_props && p.away < 55.0f && look_)
            for (int k = 0; k < p.pose.items; ++k) m_props->add(p.pose.item[k].prop, matFromQuatPos(p.pose.item[k].rot, p.pose.item[k].pos) * p.place);
    }
}

} // namespace pm
