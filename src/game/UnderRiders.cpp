#include "UnderRiders.h"
#include <algorithm>
#include <cmath>
#include "../world/NySubwayKit.h"

namespace pm {
using namespace nysub;
using P = UnderPerson;

namespace {
constexpr float kSeen = 62.0f;             // a car nearer than this has its people out
constexpr float kStride = 0.9f;            // metres a second, in a crowded car
Vec3 flat(const Vec3& v) { return Vec3(v.x, 0, v.z); }
Vec3 ahead(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
float yawOf(const Vec3& d) { return std::atan2(d.x, d.z); }
float turned(float from, float to, float most) { return from + clampf(std::remainder(to - from, TWO_PI), -most, most); }
float bell(float h, float at, float wide) { const float d = std::remainder(h - at, 24.0f) / wide; return std::exp(-d * d); }
}

uint32_t UnderRiders::mix(uint32_t a, uint32_t b) {
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
    h ^= h >> 15; h *= 0x85EBCA77u; h ^= h >> 13; h *= 0xC2B2AE3Du; h ^= h >> 16;
    return h;
}

const char* underRoleName(UnderRole r) {
    static const char* const n[] = { "rider", "cleaner", "police", "busker", "preacher", "platform man", "conductor", "dancer", "seller", "beggar", "child", "parent" };
    return n[(int)r];
}

// Two tides, the second one lower and longer, a lull at noon; the bars at one in the
// morning; and at four nobody but the cleaner. No tides on a Sunday.
float UnderRiders::crowd(float h, bool weekend) {
    const float day = saturate(bell(h, 14.0f, 6.5f)), night = 0.10f * bell(h, 0.6f, 1.6f);
    if (weekend) return clampf(0.04f + 0.42f * day + 1.6f * night, 0.0f, 1.0f);
    return clampf(0.03f + 0.30f * day + night + 0.80f * bell(h, 8.5f, 1.15f) + 0.72f * bell(h, 17.7f, 1.45f), 0.0f, 1.0f);
}

const std::vector<UnderRiders::Seat>& UnderRiders::seats() {
    static const std::vector<Seat> all = [] {
        std::vector<Seat> v;
        for (int side = 0; side < 2; ++side) {
            const float e = side ? 1.0f : -1.0f;
            for (float z : { -6.80f, -6.22f, -3.62f, -3.04f, -2.46f, -1.88f, -1.30f, 1.30f, 1.88f, 2.46f, 3.04f, 3.62f, 6.22f })
                v.push_back({ Vec3(e * 1.04f, 0, z + 0.02f * e), -e * HALF_PI, 0 });
            for (float z : { -3.4f, -1.7f, 1.8f, 3.3f }) v.push_back({ Vec3(e * 0.36f, 0, z + 0.3f * e), e * HALF_PI, 1 });
        }
        for (float z : { -4.9f, 0.0f, 4.9f }) for (int k = 0; k < 2; ++k) v.push_back({ Vec3(k ? 0.42f : -0.42f, 0, z - 0.35f), k ? -HALF_PI : HALF_PI, 2 });
        return v;
    }();
    return all;
}

void UnderRiders::init(const NyDetail& detail, const std::vector<NewYork::Solid>& solids) {
    m_solids = solids;
    m_benches.clear();
    for (const NyPlace& p : detail.places) if (p.use == NyUse::Seat && p.pos.y < -2.0f) m_benches.push_back(p);
    m_cars.assign((size_t)trainCount() * 8, Known{});
}
void UnderRiders::clear() { m_all.clear(); m_filled.clear(); m_hired = false; sounds.clear(); }

const Car& UnderRiders::carNow(int t, int i, double s) {
    Known& k = m_cars[(size_t)(t * 8 + i)];
    if (k.at != s) { k.at = s; k.c = nysub::car(s, t, i); }
    return k.c;
}
UnderPerson* UnderRiders::find(uint32_t id) {
    for (auto& p : m_all) if (p->id == id) return p.get();
    return nullptr;
}
bool UnderRiders::seen(const Vec3& p, const UnderRidersFeed& f) const {
    const Vec3 d = p + Vec3(0, 1, 0) - f.eye;
    const float l = length(d);
    if (l < 3.0f) return true;
    if (std::fabs(d.y) > 4.5f && l > 6.0f) return false;          // a floor between
    return l < 60.0f && dot(d, f.fwd) > 0.45f * l;
}

UnderPerson& UnderRiders::add(UnderRole role, const Vec3& at, P::State s, double now) {
    auto p = std::make_unique<UnderPerson>();
    p->id = m_ids++; p->seed = mix(m_dice, p->id); p->role = role; p->pos = at; p->state = s; p->since = now;
    dress(*p);
    m_all.push_back(std::move(p));
    return *m_all.back();
}
void UnderRiders::dress(UnderPerson& p) {
    const float u = unitOf(mix(p.seed, 1)), v = unitOf(mix(p.seed, 2)), w = unitOf(mix(p.seed, 3));
    p.scale = 0.92f + 0.10f * u;
    p.pace = 1.12f + 0.42f * v;
    p.carry = w < 0.36f ? FolkCarry::Free : w < 0.52f ? FolkCarry::Phone : w < 0.70f ? FolkCarry::Bag : w < 0.84f ? FolkCarry::Case : w < 0.92f ? FolkCarry::Cup : FolkCarry::Paper;
    p.aside = 0.35f + 0.65f * unitOf(mix(p.seed, 4));
    p.stands = unitOf(mix(p.seed, 5)) < 0.62f;
    p.jumps = unitOf(mix(p.seed, 6)) < 0.045f;
}

// ================================ which station ================================
void UnderRiders::choose(const UnderRidersFeed& f) {
    int want = -1;
    if (f.train >= 0) want = UnderWays::root(nextStation(f.seconds, f.train));
    else {
        const bool above = f.eye.y >= -1.0f;
        float best = above ? 32.0f : 160.0f;                 // from the street only a stair one stands beside: every avenue has platforms under it
        for (int i = above ? stationCount() : 0; i < stationCount(); ++i) {
            const Station& t = stationAt(i);
            const Vec3 m = wayOf(t.line).p(middle(t.line, t.mid), t.platformY(), t.mid);
            const bool ns = lineOf(t.line).ns;
            const float a = std::fabs(ns ? f.player.x - m.x : f.player.z - m.z), s = std::max(std::fabs(ns ? f.player.z - m.z : f.player.x - m.x) - t.half, 0.0f);
            const float d = std::sqrt(a * a + s * s) + 1.5f * std::max(std::fabs(f.player.y - m.y) - 4.0f, 0.0f) * (f.eye.y < -1.0f ? 1.0f : 0.0f);
            if (d < best) { best = d; want = UnderWays::root(i); }
        }
        if (want < 0 || f.eye.y >= -1.0f)
            for (const Stair& q : allStairs()) { const float d = lengthXZ(q.mouth - f.player); if (d < best && f.eye.y > -1.0f && f.eye.y < 30.0f) { best = d; want = UnderWays::root(q.station); } }
    }
    if (want >= 0 && !stationAt(want).stops() && UnderWays::joined(want).size() < 2) want = -1;
    if (m_coming.valid() && m_coming.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        m_ways = m_coming.get();
        // Those of the last station stay behind in it; those in the trains ride on.
        m_all.erase(std::remove_if(m_all.begin(), m_all.end(), [](const auto& p) { return !p->aboard(); }), m_all.end());
        for (auto& p : m_all) p->link = -1;
        m_here.clear();
        for (int i = 0; i < (int)m_benches.size(); ++i) {
            const Vec3& b = m_benches[(size_t)i].pos;
            if (b.x > m_ways->lo[0] && b.x < m_ways->hi[0] && b.z > m_ways->lo[1] && b.z < m_ways->hi[1]) m_here.push_back(i);
        }
        m_benchBy.assign(m_here.size(), 0);
        m_dueAt = -1e9; m_hired = false;
        fill(f);
    }
    if (want == m_asked) return;
    if (m_coming.valid()) return;                        // one after the other
    m_asked = want;
    if (want < 0) { m_ways.reset(); clear(); return; }
    m_coming = std::async(std::launch::async, [want, s = &m_solids] { return UnderWays::build(want, *s); });
}

// A platform when one first sees it: as many as have come since the last train went.
void UnderRiders::fill(const UnderRidersFeed& f) {
    if (!m_ways) return;
    const float full = crowd(f.hour, f.weekend) * f.quiet;
    for (int e = 0; e < (int)m_ways->edges.size(); ++e) {
        const UnderEdge& q = m_ways->edges[(size_t)e];
        const float part = m_ways->edges.size() > 4 ? 0.6f : 1.0f;
        const int n = (int)(part * 22.0f * full * (0.4f + 0.8f * unit()) + unit());
        for (int i = 0; i < n && (int)m_all.size() < cap - 20; ++i) {
            const Station& t = stationAt(q.station);
            UnderPerson& p = add(UnderRole::Rider, wayOf(t.line).p(q.a + (float)q.side * (1.0f + unit()), t.platformY(), lerpf(q.s0 + 3, q.s1 - 3, unit())), P::Walking, f.seconds);
            p.paid = true;
            if (!plan(p, f) || !m_ways->open(p.spot)) { p.state = P::Gone; continue; }
            p.pos = p.spot;
            go(p, P::Waiting, f.seconds);
        }
    }
    for (const UnderLink& l : m_ways->links) if (l.kind == UnderLink::Street && unit() < full * 1.5f) {
        UnderPerson& p = add(UnderRole::Rider, l.foot, P::Walking, f.seconds);
        if (!plan(p, f)) p.state = P::Gone;
    }
}

// ================================= their trains =================================
bool UnderRiders::plan(UnderPerson& p, const UnderRidersFeed& f) {
    if (!m_ways || m_ways->edges.empty()) return false;
    if (f.seconds - m_dueAt > 2.0) {
        m_dueAt = f.seconds;
        m_due.assign(m_ways->stations.size(), {});
        for (size_t i = 0; i < m_ways->stations.size(); ++i) if (stationAt(m_ways->stations[i]).stops()) m_due[i] = arrivals(f.seconds, m_ways->stations[i], 900.0);
    }
    // A line is chosen by how much goes along it, a direction by a coin.
    float all = 0;
    for (const auto& d : m_due) all += std::min((float)d.size(), 8.0f);
    if (all <= 0) return false;
    float u = unitOf(mix(p.seed, 11)) * all;
    size_t k = 0;
    while (k + 1 < m_due.size() && u >= std::min((float)m_due[k].size(), 8.0f)) { u -= std::min((float)m_due[k].size(), 8.0f); ++k; }
    if (m_due[k].empty()) return false;
    const int station = m_ways->stations[k];
    const bool far_ = unitOf(mix(p.seed, 12)) < 0.5f;
    const float metres = p.pos.y > stationAt(station).platformY() + 1.5f ? 70.0f : 12.0f;
    const Arrival* best = nullptr;
    for (const Arrival& a : m_due[k]) {
        if (a.leaves < f.seconds + metres / p.pace) continue;
        const bool up = stationAt(a.bound).mid > stationAt(station).mid;
        const bool end = station == services()[(size_t)serviceOf(a.train)].stops.front() || station == services()[(size_t)serviceOf(a.train)].stops.back();
        if (end || up == far_) { best = &a; break; }
    }
    if (!best) return false;
    p.train = -1; p.bound = best->bound; p.due = best->at;
    p.edge = -1;
    for (int e = 0; e < (int)m_ways->edges.size(); ++e) {
        const UnderEdge& q = m_ways->edges[(size_t)e];
        if (q.station == station && q.side == best->side && std::fabs(q.a - best->a) < 3.0f) p.edge = e;
    }
    if (p.edge < 0) return false;
    p.to = -1;
    pickSpot(p, *best);
    p.goal = m_ways->goalOfEdge(p.edge, stationAt(station).mid + (wayOf(stationAt(station).line).ns ? p.spot.z - wayOf(stationAt(station).line).p(0, 0, stationAt(station).mid).z : p.spot.x - stationAt(station).mid));
    p.link = -1;
    p.bench = best->train;                               // kept here until a seat is wanted
    return true;
}
void UnderRiders::pickSpot(UnderPerson& p, const Arrival& a) {
    const UnderEdge& e = m_ways->edges[(size_t)p.edge];
    const Station& t = stationAt(e.station);
    const Way w = wayOf(t.line);
    const int cars = carsOf(a.train);
    p.spot = Vec3(0, 1e6f, 0);
    for (int n = 0; n < 9; ++n) {
        const uint32_t h = mix(p.seed, 100u + (uint32_t)n);
        // Most crowd to the middle and to where the stair comes down; a few walk to the end.
        const float u = 0.5f * (unitOf(h) + unitOf(mix(h, 1)));
        const int car = std::clamp((int)(u * (float)cars), 0, cars - 1), door = (int)(mix(h, 2) % 3u);
        const float beside = (mix(h, 3) & 1u ? 1.0f : -1.0f) * (0.95f + 0.45f * (float)(mix(h, 4) % 3u));
        const float s = t.mid + ((float)car - 0.5f * (float)(cars - 1)) * kCarPitch + kDoorAt[door] + beside;
        const Vec3 at = w.p(e.a + (float)e.side * (0.95f + 0.62f * (float)(mix(h, 5) % 3u) + 0.1f * unitOf(mix(h, 6))), t.platformY(), s);
        if (!m_ways->open(at)) continue;
        bool taken = false;
        for (const auto& o : m_all) taken = taken || (o.get() != &p && o->state != P::Gone && lengthSq((o->state == P::Waiting ? o->pos : o->spot) - at) < sq(0.55f));
        if (taken) continue;
        p.spot = at;
        return;
    }
    for (float s = e.s0 + 3.0f; s < e.s1; s += 2.3f) {   // wherever there is room
        const Vec3 at = w.p(e.a + (float)e.side * 1.7f, t.platformY(), std::fmod(s + 97.0f * unitOf(p.seed), e.s1 - e.s0 - 4.0f) + e.s0 + 2.0f);
        if (m_ways->open(at)) { p.spot = at; return; }
    }
}

int UnderRiders::takeSeat(int train, int car, uint32_t seed, float nearZ, bool any) {
    const std::vector<Seat>& s = seats();
    std::vector<char> taken(s.size(), 0);
    for (const auto& o : m_all) if (o->train == train && o->car == car && o->seat >= 0) taken[(size_t)o->seat] = 1;
    int best = -1;
    float low = 1e9f;
    for (int i = 0; i < (int)s.size(); ++i) {
        if (taken[(size_t)i]) continue;
        // A seat before a strap, not beside a stranger while there is another, and not far.
        float bad = s[(size_t)i].kind * 3.0f + unitOf(mix(seed, 40u + (uint32_t)i)) * (any ? 12.0f : 2.0f) + 0.5f * std::fabs(s[(size_t)i].in.z - nearZ);
        for (int j : { i - 1, i + 1 }) if (j >= 0 && j < (int)s.size() && taken[(size_t)j] && std::fabs(s[(size_t)i].in.z - s[(size_t)j].in.z) < 0.7f) bad += 1.4f;
        if (bad < low) { low = bad; best = i; }
    }
    return best;
}
int UnderRiders::freeSeat(int train, int car, const Vec3& in) const {
    const std::vector<Seat>& s = seats();
    int best = -1;
    float d = 1.5f;
    for (int i = 0; i < (int)s.size(); ++i) {
        if (s[(size_t)i].kind) continue;
        bool taken = false;
        for (const auto& o : m_all) taken = taken || (o->train == train && o->car == car && o->seat == i);
        const float q = std::hypot(s[(size_t)i].in.x - in.x, s[(size_t)i].in.z - in.z);
        if (!taken && q < d) { d = q; best = i; }
    }
    return best;
}

bool UnderRiders::enter(UnderPerson& p, int train, int car, int seat, const UnderRidersFeed& f) {
    p.train = train; p.car = car; p.seat = seat;
    const Service& S = services()[(size_t)serviceOf(train)];
    const int now = nextStation(f.seconds, train), bound = lastStation(f.seconds, train);
    // Somewhere ahead; the big ones oftener.
    std::vector<int> stops;
    const bool up = stationAt(bound).mid > stationAt(now).mid;
    for (int s : S.stops) if (s != now && (stationAt(s).mid > stationAt(now).mid) == up) { stops.push_back(s); if (UnderWays::joined(UnderWays::root(s)).size() > 1) { stops.push_back(s); } }
    p.to = stops.empty() ? now : stops[mix(p.seed, 21u + (uint32_t)now) % stops.size()];
    if (seat >= 0) {
        const Seat& s = seats()[(size_t)seat];
        const uint32_t h = mix(p.seed, 51) % 12u;
        p.fit = FolkFit(); p.fit.seat = 0.445f;
        if (s.kind == 0) p.act = h < 4 ? FolkAct::SitPhone : h < 6 ? FolkAct::Sit : h < 8 ? FolkAct::SitPaper : h < 10 ? FolkAct::SitBook : FolkAct::SitDoze;
        else if (s.kind == 1 && p.scale >= 0.955f) { p.act = FolkAct::Strap; p.fit.hold = Vec3(0.10f, 1.82f, 0.42f); }
        else if (s.kind == 2) { p.act = FolkAct::Pole; p.fit.hold = Vec3(0.02f, s.in.x > 0 ? 1.20f : 1.34f, 0.42f); }
        else p.act = FolkAct::Bags;
        if (s.kind == 0 && f.hour < 5.5f && h > 5) p.act = FolkAct::SitDoze;
    }
    return seat >= 0;
}

void UnderRiders::trains(const UnderRidersFeed& f) {
    // Cars come into sight with their people in them, and take them away again.
    std::vector<int> out;
    for (int t = 0; t < trainCount(); ++t) {
        const int n = carsOf(t), line = services()[(size_t)serviceOf(t)].line;
        if (!running(serviceOf(t)) || std::fabs(dot(f.eye - wayOf(line).o, wayOf(line).across())) > kSeen + 24.0f) continue;       // another street
        if (length(carNow(t, n / 2, f.seconds).pos - f.eye) > kSeen + 0.5f * kCarPitch * (float)n) continue;
        for (int i = 0; i < n; ++i) {
            const float d = length(carNow(t, i, f.seconds).pos - f.eye);
            const int key = t * 8 + i;
            const bool had = std::find(m_filled.begin(), m_filled.end(), key) != m_filled.end();
            if (d > kSeen + (had ? 14.0f : 0.0f)) continue;
            out.push_back(key);
            if (had) continue;
            const float full = std::min(1.0f, crowd(f.hour, f.weekend) * 1.15f + 0.05f) * f.quiet * (d < 20.0f ? 1.0f : 0.6f);
            const uint32_t pass = mix((uint32_t)key, (uint32_t)(int64_t)(f.seconds / 240.0));
            for (int k = 0; k < (int)seats().size() && (int)m_all.size() < cap; ++k) {
                if (unitOf(mix(pass, (uint32_t)k)) > full * (seats()[(size_t)k].kind ? 0.42f : 0.85f)) continue;
                if (t == f.train && i == f.car && std::hypot(seats()[(size_t)k].in.x - f.playerIn.x, seats()[(size_t)k].in.z - f.playerIn.z) < 0.7f) continue;
                UnderPerson& p = add(UnderRole::Rider, Vec3(), P::Seated, f.seconds);
                p.paid = true;
                enter(p, t, i, k, f);
                if (const Car& c = carNow(t, i, f.seconds); c.station < 0 || c.door < 0.5f) if (unitOf(mix(p.seed, 23)) < 0.30f) p.to = nextStation(f.seconds, t);
                p.in = seats()[(size_t)k].in; p.inYaw = seats()[(size_t)k].yaw;
            }
        }
    }
    for (auto& p : m_all) if (p->aboard() && std::find(out.begin(), out.end(), p->train * 8 + p->car) == out.end()) p->state = P::Gone;
    m_filled = std::move(out);
}

void UnderRiders::newcomers(const UnderRidersFeed& f) {
    if (!m_ways || f.seconds < m_nextIn || (int)m_all.size() >= cap) return;
    const float full = crowd(f.hour, f.weekend) * f.quiet;
    std::vector<int> ways;
    int bit = 0;
    for (int i = 0; i < (int)m_ways->links.size(); ++i) if (m_ways->links[(size_t)i].kind == UnderLink::Street) { if (!(f.shutStairs & (1u << bit))) ways.push_back(i); ++bit; }
    m_nextIn = f.seconds + (0.5 + 1.0 * unit()) / std::max(0.012f + 0.55f * full, 0.01f);
    if (ways.empty()) return;
    const int l = ways[(size_t)(unit() * (float)ways.size()) % ways.size()];
    const UnderLink& q = m_ways->links[(size_t)l];
    const Vec3 d = normalize(flat(q.foot - q.top));
    // Round the corner, if nobody is looking there; else already on the steps, or not at all.
    const Vec3 from = q.top - d * 7.0f;
    const bool street = f.eye.y > -1.0f;
    if (street && seen(from, f)) return;
    if (!street && seen(q.top - Vec3(0, 1, 0), f)) return;
    UnderPerson& p = add(UnderRole::Rider, street ? from : q.top, street ? P::Coming : P::OnStair, f.seconds);
    p.link = l; p.down = true; p.along = 0; p.yaw = yawOf(d);
    if (!plan(p, f)) { p.state = P::Gone; return; }
    p.link = l;
    ++m_counts.down;
}

// ================================ on their feet ==================================
bool UnderRiders::stroll(UnderPerson& p, const Vec3& to, const UnderRidersFeed& f, float pace, bool careful) {
    const Vec3 d = flat(to - p.pos);
    const float l = length(d), step = pace * f.dt;
    if (l <= step + 0.02f) { p.pos = Vec3(to.x, p.pos.y, to.z); p.speed = 0; return true; }
    const Vec3 by = d * (step / l), was = p.pos;
    p.pos += by;
    if (careful && m_ways && !m_ways->open(p.pos)) {     // round a bench, or no nearer than it lets one
        if (m_ways->open(was + Vec3(by.x, 0, 0)) && std::fabs(by.x) > 0.2f * step) p.pos = was + Vec3(by.x, 0, 0);
        else if (m_ways->open(was + Vec3(0, 0, by.z)) && std::fabs(by.z) > 0.2f * step) p.pos = was + Vec3(0, 0, by.z);
        else { p.pos = was; p.speed = 0; return true; }
    }
    p.yaw = turned(p.yaw, yawOf(d), 7.0f * f.dt);
    p.speed = pace; p.travel += step;
    return false;
}

bool UnderRiders::walk(UnderPerson& p, const UnderRidersFeed& f) {
    if (!m_ways || p.goal < 0) return true;
    const float dt = f.dt;
    if (p.link >= 0) {                                   // on a stair
        const UnderLink& l = m_ways->links[(size_t)p.link];
        const Vec3 a = p.down ? l.top : l.foot, b = p.down ? l.foot : l.top;
        const float whole = length(b - a);
        const Vec3 d = flat(b - a) * (1.0f / std::max(lengthXZ(b - a), 0.01f)), r(d.z, 0, -d.x);
        const bool moving = l.kind == UnderLink::Moving && laneGoes(l.station, dot(flat(l.top) - wayOf(stationAt(l.station).line).o, wayOf(stationAt(l.station).line).across()) > shaftOf(l.station).mid ? 1 : 0, f.seconds) != 0;
        const bool rides = moving && p.stands;
        float v = (rides ? 0.0f : p.pace * (p.down ? 0.62f : 0.50f)) + (moving ? kStairSpeed : 0.0f);
        // Behind whoever is a step or two ahead.
        for (const auto& o : m_all) if (o.get() != &p && o->link == p.link && o->down == p.down && o->state == p.state && o->along > p.along && o->along - p.along < 0.62f && std::fabs(o->aside - p.aside) * l.half < 0.4f) v = std::min(v, moving ? kStairSpeed : 0.8f * o->speed);
        p.along += v * dt;
        const float u = clampf(p.along / whole, 0.0f, 1.0f);
        // The first and the last stride are on the flat.
        const float flat_ = 0.6f / whole, h = clampf((u - flat_) / (1.0f - 2.0f * flat_), 0.0f, 1.0f);
        const float side = l.half * p.aside * std::min(1.0f, std::min(p.along, whole - p.along) / 0.8f);
        p.pos = Vec3(lerpf(a.x, b.x, u), lerpf(a.y, b.y, h), lerpf(a.z, b.z, u)) + r * side;
        p.yaw = turned(p.yaw, yawOf(d), 6.0f * dt);
        p.speed = rides ? 0.0f : v - (moving ? kStairSpeed : 0.0f);
        p.travel += p.speed * dt;
        if (p.along < whole) return false;
        p.link = -1; p.pos.y = b.y; p.stuck = 0;
        return p.down ? false : l.kind == UnderLink::Street;
    }
    int link;
    const Vec3 want = m_ways->heading(p.goal, p.pos, link);
    if (link >= 0) {
        const UnderLink& l = m_ways->links[(size_t)link];
        const bool down = m_ways->left(p.goal, l.cellFoot) < m_ways->left(p.goal, l.cellTop);
        // One after another: who would step on somebody's heels waits.
        for (const auto& o : m_all) if (o.get() != &p && o->link == link && o->along < 0.55f) { p.speed = 0; return false; }
        const Vec3 at = down ? l.top : l.foot;
        if (lengthXZ(at - p.pos) > 0.03f) { stroll(p, at, f, p.pace * 0.9f); p.pos.y = at.y; return false; }
        p.link = link; p.down = down; p.along = 0;
        return false;
    }
    if (m_ways->left(p.goal, m_ways->cellAt(p.pos, 1.2f)) < 14 || lengthSq(want) < 0.5f) {
        if (lengthSq(want) < 0.5f && m_ways->left(p.goal, m_ways->cellAt(p.pos, 1.2f)) == 65535) p.state = P::Gone;        // pushed somewhere that is nowhere
        p.speed = 0;
        return true;
    }
    // Round the others: to the right by choice, slower when there is no room.
    const Vec3 r(want.z, 0, -want.x);
    float side = 0.0f, brake = 1.0f;
    auto meet = [&](const Vec3& o, float wide, bool still) {
        const Vec3 d = o - p.pos;
        if (std::fabs(d.y) > 1.0f) return;
        const float a = dot(d, want), b = dot(d, r);
        if (a < -0.2f || a > 1.9f || std::fabs(b) > wide) return;
        side += (b > 0.04f ? -1.0f : 1.0f) * (1.0f - a / 2.1f) * (still ? 1.1f : 0.8f);
        if (std::fabs(b) < 0.36f && a > 0) brake = std::min(brake, clampf((a - 0.42f) / 0.7f, 0.12f, 1.0f));
    };
    if (p.stuck < 3.0f) for (const auto& o : m_all) if (o.get() != &p && o->link < 0 && !o->aboard() && o->state != P::Gone) meet(o->pos, 0.62f, o->speed < 0.1f);
    if (f.afoot) meet(f.player, 0.75f, true);
    const Vec3 go_ = normalizeSafe(want + r * clampf(side, -1.0f, 1.0f), want);
    const float v = p.pace * brake;
    const Vec3 to = p.pos + go_ * (v * dt);
    const Vec3 before = p.pos;
    if (m_ways->open(to)) p.pos = to;
    else if (m_ways->open(p.pos + want * (v * dt))) p.pos += want * (v * dt);
    else if (m_ways->open(Vec3(to.x, to.y, p.pos.z))) p.pos.x = to.x;
    else if (m_ways->open(Vec3(p.pos.x, to.y, to.z))) p.pos.z = to.z;
    else { const int c = m_ways->cellAt(p.pos, 1.2f); if (c >= 0) { const Vec3 d = flat(m_ways->middleOf(c) - p.pos); p.pos += d * std::min(1.0f, 1.2f * dt / std::max(length(d), 1e-3f)); } }
    const float went = lengthXZ(p.pos - before);
    p.stuck = went < 0.3f * p.pace * dt ? p.stuck + dt : std::max(0.0f, p.stuck - 0.5f * dt);
    if (p.stuck > 6.0f) p.stuck = 0;
    p.speed = dt > 0 ? went / dt : 0; p.travel += went;
    p.yaw = turned(p.yaw, yawOf(go_), 6.0f * dt);
    return false;
}

void UnderRiders::strollIn(UnderPerson& p, float dt, float pace) {
    if (!p.ways) { p.speed = 0; return; }
    const Vec3 d = p.way[0] - p.in;
    const float l = std::hypot(d.x, d.z), step = pace * dt;
    if (l <= step + 0.01f) { p.in = p.way[0]; for (int i = 1; i < p.ways; ++i) p.way[i - 1] = p.way[i]; --p.ways; return; }
    p.in += d * (step / l); p.in.y = 0;
    p.inYaw = turned(p.inYaw, std::atan2(d.x, d.z), 6.0f * dt);
    p.speed = pace; p.travel += step;
}

void UnderRiders::leaveBy(UnderPerson& p, double now) {
    if (!m_ways) { p.state = P::Gone; return; }
    std::vector<int> all;
    for (const UnderLink& l : m_ways->links) if (l.kind == UnderLink::Street) if (const int g = m_ways->goalOfStair(l.stair); g >= 0) all.push_back(g);
    if (all.empty()) { p.state = P::Gone; return; }
    // Whoever knows the station takes the nearest; the rest take the first they see a sign for.
    const int cell = m_ways->cellAt(p.pos, 2.0f);
    int best = all[mix(p.seed, 31) % all.size()];
    if (unitOf(mix(p.seed, 32)) < 0.6f) for (int g : all) if (m_ways->left(g, cell) < m_ways->left(best, cell)) best = g;
    p.exit = best; p.train = -1; p.car = -1; p.edge = -1;
    walkTo(p, best, now);
}

void UnderRiders::step(UnderPerson& p, const UnderRidersFeed& f) {
    const double now = f.seconds, been = now - p.since;
    switch (p.state) {
    case P::Coming: {
        const UnderLink& l = m_ways->links[(size_t)p.link];
        if (stroll(p, l.top, f, p.pace)) { p.along = 0; p.down = true; go(p, P::OnStair, now); }
        break;
    }
    case P::OnStair:
        walk(p, f);
        if (p.link < 0) go(p, P::Walking, now);
        break;
    case P::Walking: {
        const bool out = p.exit >= 0;
        // The turnstile: a token, a push; or two hands on it and over.
        if (p.link < 0) for (const Vec3& g : m_ways->gates) {
            const bool ns = hallWay(m_ways->station).ns;
            if (std::fabs(p.pos.y - kHallY) > 0.5f || std::fabs(ns ? p.pos.z - g.z : p.pos.x - g.x) > 0.75f) continue;
            if (!p.paid && !out) {
                p.paid = true;
                const uint32_t id = 0x5B000000u + p.id;
                if (p.jumps) { ++m_counts.jumped; p.pace = 2.6f; sounds.push_back({ CityVoiceKind::Clatter, p.pos, 0.35f, id }); if (unitOf(mix(p.seed, 61)) < 0.5f) say(p, "I pay my taxes.", now); }
                else { ++m_counts.paid; go(p, P::Paying, now); sounds.push_back({ CityVoiceKind::DoorChime, p.pos, 0.12f, id }); return; }
            }
        }
        if (!walk(p, f)) break;
        if (p.state == P::Gone) break;
        if (out) {                                       // at the foot of the street stair, or at the top of it
            if (p.pos.y > -0.6f) { p.state = P::Gone; ++m_counts.up; break; }
            for (int i = 0; i < (int)m_ways->links.size(); ++i) {
                const UnderLink& l = m_ways->links[(size_t)i];
                if (l.kind == UnderLink::Street && m_ways->goalOfStair(l.stair) == p.exit) { if (lengthXZ(l.foot - p.pos) > 0.03f) stroll(p, l.foot, f, p.pace); else { p.link = i; p.down = false; p.along = 0; } }
            }
            break;
        }
        if (p.edge < 0) { leaveBy(p, now); break; }
        if (p.role != UnderRole::Rider) { go(p, P::Working, now); break; }
        if (stroll(p, p.spot, f, p.pace * 0.8f, true) || been > 90.0) {
            p.spot = p.pos;                              // as near to it as one gets
            go(p, P::Waiting, now);
            p.act = FolkAct::Wait;
        }
        break;
    }
    case P::Paying:
        p.speed = 0;
        if (been > 0.75) go(p, P::Walking, now);
        break;
    case P::Waiting: {
        p.speed = 0;
        const UnderEdge& e = m_ways->edges[(size_t)p.edge];
        const Way w = wayOf(stationAt(e.station).line);
        const float to = yawOf(w.across() * (float)-e.side);
        // Along the tunnel now and then: as if it helped.
        const float look = (float)std::fmod(now * 0.07 + unitOf(p.seed) * 9.0, 1.0);
        p.yaw = turned(p.yaw, to + (look > 0.86f ? 1.1f * (mix(p.seed, 71) & 1u ? 1.0f : -1.0f) : 0.12f * std::sin(p.seed * 0.7f)), 1.8f * f.dt);
        const uint32_t h = mix(p.seed, 72) % 10u;
        p.act = p.carry == FolkCarry::Paper ? FolkAct::Paper : p.carry == FolkCarry::Cup ? FolkAct::Cup : p.carry == FolkCarry::Bag ? FolkAct::Bags : h < 3 ? FolkAct::Phone : h < 5 ? FolkAct::ArmsFolded : h < 7 ? FolkAct::Pockets : h == 7 ? FolkAct::OnHips : FolkAct::Wait;
        // Which train is it that stands there?
        for (const Arrival& g : m_stand) {
            if (g.side != e.side || std::fabs(g.a - e.a) > 3.0f || g.bound != p.bound || lineOf(services()[(size_t)serviceOf(g.train)].line).o.x != w.o.x || lineOf(services()[(size_t)serviceOf(g.train)].line).o.z != w.o.z) continue;
            const int t = g.train, near_ = std::clamp((int)((dot(p.pos - carNow(t, 0, now).pos, w.along())) / kCarPitch + 0.5f), 0, carsOf(t) - 1);
            const Car& c = carNow(t, near_, now);
            if (c.station != e.station || c.door < 0.75f) continue;
            // The nearest door; those inside first.
            float best = 1e9f;
            const Vec3 d = p.pos - c.pos;
            const float at = dot(d, ahead(c.yaw));
            for (float q : kDoorAt) if (std::fabs(at - q) < std::fabs(at - best)) best = q;
            if (std::fabs(at - best) > 4.0f) continue;
            bool others = false;
            for (const auto& o : m_all) others = others || (o->train == t && o->car == near_ && (o->state == P::AtDoor || o->state == P::Leaving) && std::fabs(o->door - best) < 0.1f);
            const double left = g.leaves - now;
            if (left < 2.4) { if (now - p.due > 5.0) { p.due = now + 20.0; ++m_counts.missed; } continue; }
            if (others && left > 7.0) continue;
            const int seat = takeSeat(t, near_, p.seed, best, false);
            if (seat < 0) continue;                      // the next one, then
            p.train = t; p.car = near_; p.seat = seat; p.door = best;
            go(p, P::Boarding, now);
            break;
        }
        break;
    }
    case P::Boarding: {
        const Car& c = carNow(p.train, p.car, now);
        const Vec3 sill = nysub::inside(c, 0, 0, p.door) + c.out * (kCarWide + 0.45f);
        if (c.station < 0 || c.door < 0.35f) { p.train = -1; p.car = -1; p.seat = -1; ++m_counts.missed; if (!plan(p, f)) leaveBy(p, now); else go(p, P::Walking, now); break; }
        const Vec3 door = nysub::inside(c, 0, 0, p.door);
        // To the door's own line first, then over the gap.
        const Vec3 off = p.pos - sill;
        const Vec3 along = ahead(c.yaw);
        const bool line_ = std::fabs(dot(off, along)) < 0.30f;
        if (!line_) { stroll(p, sill + c.out * 0.25f, f, p.pace); break; }
        if (!stroll(p, door + c.out * 0.75f, f, p.pace)) break;
        const int seat = p.seat, t = p.train, k = p.car;
        enter(p, t, k, seat, f);
        ++m_counts.boarded;
        const Vec3 r = nysub::inside(c, 1, 0, 0) - nysub::inside(c, 0, 0, 0);
        p.in = Vec3(dot(c.out, r) * 0.75f, 0, p.door);
        const Seat& s = seats()[(size_t)seat];
        p.ways = 0;
        p.way[p.ways++] = Vec3(0, 0, p.door);
        p.way[p.ways++] = Vec3(0, 0, s.in.z);
        p.way[p.ways++] = s.in;
        go(p, P::InCar, now);
        break;
    }
    case P::Resting:
        p.speed = 0;
        break;
    case P::Working: break;                              // staff() has it
    default: break;
    }
}

void UnderRiders::stepAboard(UnderPerson& p, const UnderRidersFeed& f) {
    const double now = f.seconds;
    const Car& c = carNow(p.train, p.car, now);
    p.fit.sway = c.station < 0 ? 0.35f + 0.55f * std::min(1.0f, c.speed / 13.0f) : 0.0f;
    const int next = nextStation(now, p.train);
    const bool mine = next == p.to || (next != p.to && lastStation(now, p.train) == next);        // at the end of the line all get off
    switch (p.state) {
    case P::InCar:
        strollIn(p, f.dt, kStride);
        if (!p.ways) { p.inYaw = seats()[(size_t)p.seat].yaw; go(p, P::Seated, now); }
        break;
    case P::Seated: {
        p.speed = 0;
        const Seat& s = seats()[(size_t)p.seat];
        p.in = s.in;
        p.inYaw = turned(p.inYaw, s.yaw, 4.0f * f.dt);
        if (!mine) break;
        // Up in good time: some while it still runs, some when the doors are already open.
        const Vec3 way = wayOf(stationAt(next).line).p(middle(stationAt(next).line, stationAt(next).mid), 0, stationAt(next).mid);
        const float away = lengthXZ(way - c.pos), early = 20.0f + 130.0f * unitOf(mix(p.seed, 81));
        if (c.station == next ? c.door > 0.05f || now - p.since > 1.0 : away < early + 70.0f) {
            p.door = kDoorAt[0];
            for (float d : kDoorAt) if (std::fabs(d - p.in.z) < std::fabs(p.door - p.in.z)) p.door = d;
            p.seat = -1; p.ways = 0;
            p.way[p.ways++] = Vec3(0, 0, p.in.z);
            // In a queue before the door, whichever side it will open on.
            int before = 0;
            for (const auto& o : m_all) before += o.get() != &p && o->train == p.train && o->car == p.car && (o->state == P::AtDoor || o->state == P::Leaving) && std::fabs(o->door - p.door) < 0.1f;
            const int col = before % 3;
            p.way[p.ways++] = Vec3(0.10f * (float)(before % 2), 0, p.door + (col == 0 ? 0.0f : col == 1 ? 0.55f : -0.55f) * (1.0f + (float)(before / 3)));
            p.act = FolkAct::Stand;
            go(p, P::AtDoor, now);
        }
        break;
    }
    case P::AtDoor:
        strollIn(p, f.dt, kStride);
        if (!p.ways && c.station < 0) { p.speed = 0; }
        if (c.station >= 0 && c.door > 0.7f && c.station == next) {
            // One at a time through each door.
            for (const auto& o : m_all) if (o.get() != &p && o->state == P::Leaving && o->train == p.train && o->car == p.car && std::fabs(o->door - p.door) < 0.1f && o->id < p.id && now - o->since < 0.8) return;
            const Vec3 r = nysub::inside(c, 1, 0, 0) - nysub::inside(c, 0, 0, 0);
            const float e = dot(c.out, r);
            const float beside = clampf(p.in.z - p.door, -0.28f, 0.28f);
            p.ways = 0;
            p.way[p.ways++] = Vec3(e * 0.55f, 0, p.door + beside);
            p.way[p.ways++] = Vec3(e * (kCarWide + 1.15f), 0, p.door + beside * 2.0f);
            go(p, P::Leaving, now);
        }
        break;
    case P::Leaving:
        strollIn(p, f.dt, 1.15f);
        if (p.ways) break;
        p.pos = nysub::inside(c, p.in.x, 0, p.in.z);
        p.yaw = c.yaw + p.inYaw;
        ++m_counts.left;
        p.train = -1; p.car = -1; p.seat = -1; p.to = -1;
        if (!m_ways || UnderWays::root(c.station) != m_ways->station) { p.state = P::Gone; break; }
        p.pos.y = stationAt(c.station).platformY();
        // Up and out, or across to another line.
        if (m_ways->stations.size() > 1 && unitOf(mix(p.seed, 91)) < 0.35f && plan(p, f)) {
            if (m_ways->edges[(size_t)p.edge].station != c.station) { ++m_counts.changed; walkTo(p, p.goal, now); break; }
        }
        leaveBy(p, now);
        return;
    default: break;
    }
    if (p.aboard()) {
        const Car& q = carNow(p.train, p.car, now);
        p.pos = nysub::inside(q, p.in.x, 0, p.in.z);
        p.yaw = q.yaw + p.inYaw;
    }
}

void UnderRiders::update(const UnderRidersFeed& f) {
    sounds.clear();
    choose(f);
    if (!m_ways) return;
    if (f.seconds - m_standAt > 0.3 || f.seconds < m_standAt) {
        m_standAt = f.seconds;
        m_stand.clear();
        for (int s : m_ways->stations) if (stationAt(s).stops()) for (const Arrival& a : arrivals(f.seconds, s, 0.5)) m_stand.push_back(a);
    }
    trains(f);
    newcomers(f);
    staff(f);
    for (size_t i = 0; i < m_all.size(); ++i) {
        UnderPerson& p = *m_all[i];
        if (p.state == P::Gone) continue;
        // One long frame is several short ones: nobody steps through a wall for it.
        if (p.aboard() && p.state != P::Boarding) stepAboard(p, f); else step(p, f);
        if (!p.says.empty() && f.seconds > p.saidAt + p.saysFor) p.says.clear();
    }
    m_all.erase(std::remove_if(m_all.begin(), m_all.end(), [](const auto& p) { return p->state == P::Gone; }), m_all.end());
}

void UnderRiders::show(const Vec3& eye, std::vector<EventPerson>& out) const {
    for (const auto& q : m_all) {
        const UnderPerson& p = *q;
        if (lengthSq(p.pos - eye) > sq(74.0f)) continue;
        EventPerson e;
        e.pos = p.pos; e.yaw = p.yaw; e.seed = p.seed; e.scale = p.scale; e.member = p.member;
        e.travel = p.travel; e.speed = p.speed; e.act = p.act; e.carry = p.carry; e.fit = p.fit; e.level = p.level;
        e.pose = p.pose != EventPose::Folk ? p.pose : p.speed > 2.2f ? EventPose::Run : p.speed > 0.12f ? EventPose::Walk : EventPose::Folk;
        if (e.pose == EventPose::Folk && !p.aboard() && p.state != P::Waiting && p.state != P::Working && p.state != P::Resting) e.act = p.link >= 0 && p.carry == FolkCarry::Phone ? FolkAct::Phone : FolkAct::Stand;
        out.push_back(e);
    }
}

} // namespace pm
