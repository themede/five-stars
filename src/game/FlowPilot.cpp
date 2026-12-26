#include "FlowPilot.h"
#include "FlowBus.h"
#include "Traffic.h"
#include "Drivers.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float next01(uint32_t& d) { d ^= d << 13; d ^= d >> 17; d ^= d << 5; return (float)(d >> 8) / 16777216.0f; }
float hump(float h, float at, float wide) { float d = std::fabs(h - at); d = std::min(d, 24.0f - d); return std::exp(-sq(d / wide)); }

// How well this one knows the town, and what he thinks of left turns.
FlowTaste tasteOf(const Driver* d, uint32_t id) {
    FlowTaste t;
    t.seed = id * 747796405u + 2891336453u;
    t.knows = 0.45f + 0.5f * unit01(t.seed);
    t.fast = 0.85f + 0.4f * unit01(t.seed ^ 5u);
    if (!d) return t;
    switch (d->kind) {
    case DriverKind::Cabbie:     t.knows = 0.95f; t.left = 12.0f; t.turn = 6.0f; break;
    case DriverKind::HailRide:   t.knows = 1.0f; break;                    // he does what the telephone says
    case DriverKind::Chauffeur: case DriverKind::OldHand: t.knows = 0.85f; break;
    case DriverKind::LateVan: case DriverKind::Tradesman: t.knows = 0.8f; t.turn = 7.0f; break;
    case DriverKind::Tourist:    t.knows = 0.15f; t.turn = 16.0f; break;
    case DriverKind::Learner:    t.knows = 0.2f; t.left = 45.0f; t.fast = 2.5f; break;
    case DriverKind::Nervous:    t.left = 40.0f; t.fast = 1.8f; break;
    case DriverKind::Sunday:     t.fast = 1.6f; t.left = 26.0f; break;
    case DriverKind::ShowOff: case DriverKind::NightOwl: t.fast = 0.75f; break;
    default: break;
    }
    return t;
}
}

const char* flowErrandName(FlowErrand e) {
    static const char* const n[kFlowErrands] = { "to work", "home", "to the shops", "to the school", "with a delivery", "to see somebody", "out for the evening", "with a fare", "through town" };
    return n[(int)e];
}

void FlowPilot::init(const RoadNet& net, const FlowRoads& roads, FlowRoute& route, uint32_t seed) {
    m_net = &net; m_roads = &roads; m_route = &route;
    m_all.clear();
    m_dice = seed * 2654435761u | 1u;
    counts = Counts();
    m_pull.assign((size_t)roads.ways(), FlowPull());
    guess();
}

// Offices in the middle, houses round it, shops along the avenues, goods by the water.
void FlowPilot::guess() {
    for (int w = 0; w < m_roads->ways(); ++w) {
        const LaneRef l = FlowRoads::lane(w);
        FlowPull& p = m_pull[(size_t)w];
        if (m_net->lanesOn(l.link, l.dir) <= 0 || m_net->link(l.link).fast() || m_net->laneLength(l) < 30.0f) { p = { 0, 0, 0, 0, 0 }; continue; }
        const Vec3 at = m_net->lanePoint(l, 0.5f * m_net->laneLength(l));
        const float mid = std::exp(-lengthXZ(at - Vec3(60, 0, -120)) / 420.0f), avenue = m_net->link(l.link).cls == RoadClass::Avenue ? 1.0f : 0.35f;
        const bool water = (at.x > 560.0f && at.x < 760.0f) || at.x < -540.0f || (at.x > 1890.0f && at.x < 2180.0f);
        p.work = 0.08f + 0.9f * mid * (0.5f + 0.5f * avenue);
        p.homes = (1.0f - 0.8f * mid) * (1.2f - 0.7f * avenue);
        p.shops = avenue * (0.35f + 0.5f * mid);
        p.night = (at.z < -480.0f && at.x < 760.0f ? 0.8f : 0.25f) * (0.4f + 0.6f * avenue) + 0.4f * mid;
        p.goods = 0.25f * avenue + (water ? 0.7f : 0.0f) + 0.2f * mid;
    }
    m_drawn = false;
}

void FlowPilot::draw() {
    m_drawn = true;
    for (auto& s : m_sum) s.assign(m_pull.size(), 0.0f);
    float sum[5] = {};
    for (size_t w = 0; w < m_pull.size(); ++w) {
        const FlowPull& p = m_pull[w];
        const float v[5] = { p.homes, p.work, p.shops, p.night, p.goods };
        for (int k = 0; k < 5; ++k) m_sum[k][w] = sum[k] += v[k];
    }
}

FlowErrand FlowPilot::errandAt(float h, float dice) const {
    const float w[kFlowErrands] = {
        0.15f + 2.2f * hump(h, 8.3f, 1.4f), 0.35f + 2.0f * hump(h, 17.8f, 1.9f) + 0.8f * hump(h, 23.5f, 2.0f), 0.05f + 1.0f * hump(h, 13.0f, 3.5f) + 0.5f * hump(h, 18.0f, 1.5f),
        1.1f * hump(h, 7.9f, 0.5f) + 0.9f * hump(h, 14.9f, 0.6f), 0.12f + 1.1f * hump(h, 10.5f, 3.0f), 0.35f + 0.3f * hump(h, 15.0f, 5.0f),
        1.4f * hump(h, 20.5f, 2.2f) + 0.7f * hump(h, 0.8f, 2.0f), 0.25f, 0.7f };
    float all = 0;
    for (float x : w) all += x;
    dice *= all;
    for (int i = 0; i < kFlowErrands; ++i) if ((dice -= w[i]) <= 0.0f) return (FlowErrand)i;
    return FlowErrand::Through;
}

int FlowPilot::somewhere(FlowErrand e, const Vec3& from, uint32_t& dice) {
    if (!m_drawn) draw();
    int k = 0;
    switch (e) {
    case FlowErrand::Work: k = 1; break;
    case FlowErrand::Shop: case FlowErrand::School: k = 2; break;
    case FlowErrand::Evening: k = 3; break;
    case FlowErrand::Deliver: k = next01(dice) < 0.5f ? 2 : 4; break;
    case FlowErrand::Fare: case FlowErrand::Through: k = (int)(next01(dice) * 4.0f); break;
    default: break;
    }
    const std::vector<float>& S = m_sum[k];
    if (S.empty() || S.back() <= 0.0f) return -1;
    // Of a few such streets the one that is about as far as such errands are.
    // Every third of those with a place to go to lives or works round the corner.
    const float like = e != FlowErrand::Through && next01(dice) < 0.33f ? 210.0f : e == FlowErrand::Through ? 1500.0f : e == FlowErrand::School || e == FlowErrand::Shop ? 420.0f : e == FlowErrand::Deliver || e == FlowErrand::Fare ? 600.0f : 900.0f;
    int best = -1; float least = 1e9f;
    for (int i = 0; i < 4; ++i) {
        const int w = (int)(std::lower_bound(S.begin(), S.end(), next01(dice) * S.back()) - S.begin());
        if (w >= (int)S.size() || m_net->shut(w / 2)) continue;
        const LaneRef l = FlowRoads::lane(w);
        const float d = lengthXZ(m_net->lanePoint(l, 0.5f * m_net->laneLength(l)) - from), off = std::fabs(d - like) / like + (d < 90.0f ? 2.0f : 0.0f);
        if (off < least) { least = off; best = w; }
    }
    return best;
}

bool FlowPilot::send(FlowTrip& t, const TrafficCar& c, int way, float s, FlowErrand e) {
    // From inside a junction the way begins where it comes out.
    const LaneRef& from = c.inJunction && c.nextLane.valid() ? c.nextLane : c.lane;
    if (way < 0 || !m_route->find(FlowRoads::way(from), way, t.taste, m_scratch) || m_scratch.size() < 1) return false;
    t.ways = m_scratch;
    t.at = 0; t.goalS = s; t.errand = e; t.planned = true; t.last = t.ways.size() == 1; t.look = 6.0f;
    t.began = m_now; t.rounds = 0;
    ++counts.trips;
    return true;
}

bool FlowPilot::plan(FlowTrip& t, const TrafficCar& c, float hour) {
    if (m_left <= 0) return false;
    --m_left;
    const FlowErrand e = errandAt(hour, next01(m_dice));
    const int to = somewhere(e, c.pos, m_dice);
    if (to < 0) return false;
    const float l = m_net->laneLength(FlowRoads::lane(to));
    if (send(t, c, to, l * (0.25f + 0.5f * next01(m_dice)), e)) return true;
    ++counts.failed;
    t.look = 2.0f;
    return false;
}

// Another way to the same place. `must`: this one is no longer possible.
bool FlowPilot::replan(FlowTrip& t, const TrafficCar& c, bool must) {
    if (m_left <= 0) return false;
    --m_left;
    const LaneRef& from = c.inJunction && c.nextLane.valid() ? c.nextLane : c.lane;
    float secs = 0.0f;
    if (!m_route->find(FlowRoads::way(from), t.ways.back(), t.taste, m_scratch, &secs)) { if (must) t.planned = false; return false; }
    if (!must) {
        const float old = m_route->cost(t.ways, t.at, t.taste);
        if (secs > 0.82f * old - 4.0f) return false;         // not worth the turning of a wheel
        ++counts.detours; ++t.detours;
    }
    t.ways = m_scratch; t.at = 0; t.last = t.ways.size() == 1;
    return true;
}

int FlowPilot::bestLane(const FlowTrip& t, const TrafficCar& c, const Traffic& all) const {
    const int lanes = m_net->lanesOn(c.lane.link, c.lane.dir);
    if (lanes < 2 || m_net->link(c.lane.link).fast()) return -1;
    // What comes after the next junction: two turns close together are one manoeuvre.
    float way = m_net->laneLength(c.lane) - c.s;
    for (size_t k = t.at + 1; k + 1 < t.ways.size() && way < 230.0f; ++k) {
        const FlowTurn* q = m_roads->find(t.ways[k], t.ways[k + 1]);
        way += m_net->link(t.ways[k] / 2).length;
        if (!q || q->turn == 0) continue;
        if (way > 150.0f && unit01(t.taste.seed ^ 77u) > 0.5f + 0.4f * t.taste.knows) break;      // not everybody thinks so far
        return q->turn < 0 ? 0 : lanes - 1;
    }
    if (t.at + 2 >= t.ways.size() && t.ways.size() > 1) return lanes - 1;  // it is in the next street: to the kerb
    // Nothing to be in a lane for: the one that moves. Not the buses' by day, unless he is the sort who does.
    const int theirs = buses && FlowBus::inForce(m_hour) ? buses->lane(c.lane.link, c.lane.dir) : -1;
    const bool keeps = theirs >= 0 && unit01(t.taste.seed ^ 131u) > 0.12f + 0.25f * (t.taste.left < 15.0f ? 1.0f : 0.0f);
    float worst = 1e9f, mine = 1e9f; int best = -1;
    for (int i = 0; i < lanes; ++i) {
        if (keeps && i == theirs) continue;
        float n = 0.0f;
        for (int j : all.inLane({ c.lane.link, c.lane.dir, i })) {
            if (j < 0 || j >= all.count()) continue;
            const TrafficCar& o = all.car(j);
            if (o.id == c.id || o.inJunction || o.s < c.s + 1.0f || o.s > c.s + 70.0f) continue;
            n += o.wrecked() || o.will.shut ? 6.0f : o.intentTurn < 0 && o.intentTurn > -2 ? 2.5f : 1.0f;
        }
        if (i == c.lane.index) mine = n;
        if (n < worst) { worst = n; best = i; }
    }
    return worst + 1.5f < mine ? best : -1;
}

void FlowPilot::order(FlowTrip& t, TrafficCar& c, const Traffic& all, float dt) {
    if (c.inJunction || !t.planned || t.at + 1 >= t.ways.size()) return;
    const int to = t.ways[t.at + 1];
    const FlowTurn* q = m_roads->find(t.ways[t.at], to);
    if (!q) { t.planned = false; return; }
    TrafficOrder& o = c.order;
    o.on = true; o.node = m_net->nodeAhead(c.lane); o.link = to / 2; o.dir = to & 1; o.turn = q->turn;
    t.think -= dt;
    if (t.think <= 0.0f) { t.think = 0.5f + 0.4f * unit01(c.id ^ (uint32_t)(m_now * 3.0)); o.lane = q->turn == 0 ? bestLane(t, c, all) : -1; if (o.lane >= 0) ++counts.early; }
}

void FlowPilot::update(Traffic& all, const Drivers& drivers, double now, float hour, float dt) {
    m_now = now; m_hour = hour; m_left = searchesPerFrame;
    m_route->step(dt);
    for (int i = 0; i < all.count(); ++i) {
        TrafficCar& c = all.car(i);
        FlowTrip& t = m_all[c.id];
        if (t.id != c.id) { t = FlowTrip(); t.id = c.id; t.taste = tasteOf(drivers.driver(c.id), c.id); t.since = now; t.way = FlowRoads::way(c.lane); }
        c.order.over = c.order.waits = false; c.order.stop = -1.0f; c.order.blink = 0;
        if (c.wrecked() || !c.lane.valid()) { c.order.on = false; t.since = now; continue; }
        const int way = FlowRoads::way(c.lane);
        if (!c.inJunction && way != t.way) {
            if (t.whole) m_route->took(t.way, (float)(now - t.since));
            t.whole = true; t.way = way; t.since = now; t.stands = 0.0f;
            c.order.on = false;
            if (c.missed) { c.missed = false; ++counts.misses; ++t.misses; }
            if (t.planned) {
                size_t k = t.at;
                while (k < t.ways.size() && t.ways[k] != way && k < t.at + 3) ++k;
                if (k < t.ways.size() && t.ways[k] == way) { t.at = k; t.last = k + 1 == t.ways.size(); }
                else if (!replan(t, c, true)) t.at = t.ways.size();          // off the way: until there is time to look, wherever
            }
        }
        if (t.planned && t.at >= t.ways.size() && !c.inJunction && !replan(t, c, true)) continue;
        t.stands = c.speed < 0.5f && !c.will.shut ? t.stands + dt : 0.0f;
        if (!t.planned) { t.look -= dt; if (t.look <= 0.0f && !plan(t, c, hour)) continue; if (!t.planned) continue; }
        if (c.inJunction) continue;
        if (t.last) {
            if (arrive && arrive(arriveWho, t, c, dt)) continue;
            // Nothing keeps him: on to the next thing.
            ++counts.arrived;
            t.planned = false; t.look = 0.0f;
            if (!plan(t, c, hour)) continue;
        }
        // Something stands just past the corner he means to take: not there, then.
        if (c.exitShut > 1.5f && m_left > 0 && t.at + 1 < t.ways.size() && c.order.on && t.shutAt != way) {
            t.shutAt = way;
            m_route->close(t.ways[t.at + 1], 45.0f);
            if (!replan(t, c, true)) continue;
        }
        // It stands, or somebody says that it does: is there a better way?
        t.look -= dt;
        if (t.look <= 0.0f && m_left > 0) {
            t.look = 5.0f + 4.0f * unit01(c.id ^ (uint32_t)now);
            if (t.stands > 8.0f) m_route->stands(way, (float)(now - t.since));
            bool ask = t.stands > 10.0f, no = false;
            for (size_t k = t.at + 1; k < t.ways.size() && k < t.at + 6; ++k) { ask = ask || m_route->jam(t.ways[k]) > 2.3f; no = no || m_net->shut(t.ways[k] / 2); }
            // Not in the last metres: he is in his lane, and that is that.
            if ((ask || no) && m_net->laneLength(c.lane) - c.s > 18.0f) replan(t, c, no);
        }
        order(t, c, all, dt);
    }
    // Whoever has gone.
    if (++m_sweep % 240 == 0) {
        std::unordered_map<uint32_t, bool> here;
        for (int i = 0; i < all.count(); ++i) here[all.car(i).id] = true;
        for (auto i = m_all.begin(); i != m_all.end();) if (!here.count(i->first)) i = m_all.erase(i); else ++i;
    }
}

} // namespace pm
