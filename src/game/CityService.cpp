// CityService.cpp - who works when, where they go and what they do there.
#include "CityService.h"
#include "../world/Highway.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
struct Staff {
    WagonKind  kind;
    ServiceJob job;
    int   count;
    float on0, off0, on1, off1;          // two shifts; off < on goes past midnight
    float hurry, top, accel, brake, corner;
    float side;                          // to the right of the lane
    bool  fast, narrow, inner;
    float left, right, bus;
};
constexpr Staff kStaff[] = {
    //                                         hours                   hurry  top  acc  brk  cor  side  fast   narrow inner  L   R   bus
    { WagonKind::BoxLorry,   ServiceJob::Deliver,  8,  6, 19,  0,  0,   .85f, 30, 1.3f, 2.2f, 1.7f, 0,    true,  true,  false,  9,  3,  4 },
    { WagonKind::Refuse,     ServiceJob::Collect,  3,  5, 11, 20, 24,   .80f, 14, 1.0f, 2.0f, 1.4f, .15f, false, true,  false,  9,  4,  9 },
    { WagonKind::FireEngine, ServiceJob::Watch,    2,  0, 24,  0,  0,  1.10f, 22, 1.7f, 2.8f, 2.1f, 0,    true,  true,  false,  5,  3,  2 },
    { WagonKind::Ambulance,  ServiceJob::Watch,    3,  0, 24,  0,  0,  1.10f, 24, 2.1f, 3.0f, 2.4f, 0,    true,  true,  false,  4,  2,  2 },
    { WagonKind::PoliceCar,  ServiceJob::Patrol,   4,  0, 24,  0,  0,   .85f, 30, 2.6f, 3.4f, 3.0f, 0,    true,  true,  false,  4,  1,  0 },
    { WagonKind::PoliceVan,  ServiceJob::Patrol,   1,  0, 24,  0,  0,   .82f, 28, 1.9f, 2.8f, 2.3f, 0,    true,  true,  false,  4,  2,  0 },
    { WagonKind::Artic,      ServiceJob::Haul,     3,  0, 24,  0,  0,   .80f, 21, 0.9f, 1.8f, 1.1f, 0,    true,  false, true,   9, 26,  0 },
    { WagonKind::Tanker,     ServiceJob::Haul,     1,  7, 21,  0,  0,   .80f, 21, 0.9f, 1.8f, 1.2f, 0,    true,  false, false,  9,  6,  2 },
    { WagonKind::Flatbed,    ServiceJob::Haul,     2,  6, 18,  0,  0,   .82f, 22, 1.1f, 2.0f, 1.4f, 0,    true,  true,  false,  9,  5,  2 },
    { WagonKind::Mixer,      ServiceJob::Haul,     2,  7, 17,  0,  0,   .80f, 20, 0.9f, 1.8f, 1.2f, 0,    true,  true,  false,  9,  5,  2 },
    { WagonKind::Tow,        ServiceJob::Haul,     1,  6, 23,  0,  0,   .82f, 20, 1.3f, 2.2f, 1.4f, 0,    true,  true,  false,  9,  5,  2 },
    { WagonKind::Sweeper,    ServiceJob::Sweep,    3,  0,  6, 23, 24,   .80f, 3.4f, 1.0f, 2.0f, 1.3f, .62f, false, false, false, 60, 1, 90 },
    { WagonKind::FoodTruck,  ServiceJob::Pitch,    3, 10.5f, 15, 17, 22, .80f, 12, 1.2f, 2.2f, 1.5f, 0,   false, true,  false,  9,  3,  6 },
    { WagonKind::SchoolBus,  ServiceJob::School,   3,  7,  9, 14.5f, 16.5f, .80f, 12, 1.1f, 1.9f, 1.4f, 0, false, true, false, 14,  5,  8 },
    { WagonKind::Coach,      ServiceJob::Terminal, 3,  6, 23.5f, 0, 0,  .84f, 22, 1.0f, 1.8f, 1.3f, 0,    true,  false, false, 12,  8,  0 },
    { WagonKind::Motorcycle, ServiceJob::Ride,     3,  7, 24,  0,  0,  1.00f, 30, 3.2f, 3.8f, 3.4f, 0,    true,  true,  false,  4,  1,  0 },
    { WagonKind::Scooter,    ServiceJob::Ride,     4,  9, 24,  0,  1,   .85f, 12, 2.2f, 3.0f, 2.6f, .4f,  false, true,  false,  5,  1,  0 },
    { WagonKind::Courier,    ServiceJob::Ride,     6,  8, 23,  0,  0,   .80f, 6.4f, 1.3f, 2.4f, 2.0f, 9.0f, false, true, false, 28, 0, 0 },
    { WagonKind::Pedicab,    ServiceJob::Park,     2, 10, 23,  0,  0,   .80f, 4.2f, 0.8f, 1.8f, 1.4f, .85f, false, true, false, 14, 1, 40 },
    { WagonKind::Carriage,   ServiceJob::Park,     2, 10, 22,  0,  0,   .80f, 2.9f, 0.6f, 1.4f, 1.0f, .55f, false, true, false, 14, 1, 40 } };
const Staff& staffOf(WagonKind k) {
    for (const Staff& s : kStaff) if (s.kind == k) return s;
    return kStaff[0];
}
bool within(float h, float on, float off) { return on <= off ? h >= on && h < off : h >= on || h < off; }

// Round the park against the clock: down one avenue and up the next, which is the way
// round without a bus line on it.
struct Corner { float x, z; float fx, fz; };
constexpr Corner kRound[] = { { ny::kAvenueX[1], ny::streetZ(19), 0, -1 }, { -195.0f, ny::streetZ(16), 1, 0 },
                              { ny::kAvenueX[2], ny::streetZ(19), 0, 1 },  { -195.0f, ny::streetZ(21), -1, 0 } };
constexpr float kFar = 850.0f;           // further than this from the viewer nobody is missed
}

// ================================ the staff ===================================
void CityService::build(const RoadNet& net, const CityMap& map, const Decks* decks, const CityFleet* fleet, uint32_t seed) {
    m_net = &net;
    m_map = &map;
    m_fleet = fleet;
    m_traffic = nullptr;
    m_rng = seed | 1u;
    m_units.clear(); m_piles.clear(); m_seen.clear(); m_boxes.clear();
    m_stats = ServiceStats();
    m_clock = 0.0f;
    m_nextCall = 25.0f;
    m_open = net;
    m_open.setPlan(nullptr);                 // its lights are the ones below, always green
    // A cycle that never leaves the first green: every approach may go.
    m_open.signals.green = 10.0f;
    m_open.signals.yellow = m_open.signals.allRed = -4.5f;
    m_openMap.setRoads(&m_open);
    m_roads.build(net, decks);
    if (fleet)
        for (const BusLine& l : fleet->lines())
            for (size_t i = 0; i < l.stops.size(); ++i) {
                LaneRider r;
                r.place(net, l.stops[i].at);
                if (!r.go(map, l.stops[(i + 1) % l.stops.size()].at)) continue;
                for (float s = 0; s < r.left(); s += 15.0f) {
                    const Vec3 a = r.aheadAt(s), b = r.aheadAt(s + 1.0f);
                    m_roads.banBus(a, normalizeSafe(Vec3(b.x - a.x, 0, b.z - a.z), Vec3(0, 0, 1)));
                }
            }
    for (const Staff& s : kStaff)
        for (int i = 0; i < s.count; ++i) {
            ServiceUnit u;
            u.kind = s.kind; u.job = s.job;
            u.look = i % wagon::kLooks;
            const WagonSize& z = wagonSize(s.kind);
            ServiceManners& m = u.how;
            m.half = z.half; m.wide = z.wide; m.high = z.high; m.tail = z.half;
            if (wagon::trailer(s.kind)) { const wagon::Hitch h = wagon::hitch(s.kind); m.tail = h.aft - h.pin; m.high = std::max(m.high, h.high); }
            m.accel = s.accel; m.brake = s.brake; m.corner = s.corner; m.hurry = s.hurry; m.top = s.top;
            m.side = s.side; m.fast = s.fast; m.narrow = s.narrow; m.inner = s.inner;
            m.left = s.left; m.right = s.right; m.bus = s.bus;
            m.gap = wagon::light(s.kind) ? 1.4f : 2.3f;
            u.wait = rnd(0.0f, 12.0f);
            m_units.push_back(u);
        }
}

bool CityService::onShift(const ServiceUnit& u) const {
    const Staff& s = staffOf(u.kind);
    return within(m_hour, s.on0, s.off0) || (s.off1 > 0.0f && within(m_hour, s.on1, s.off1));
}

bool CityService::clear(const Vec3& p, float room) const {
    for (const ServiceSeen& o : m_seen)
        if (o.what != ServiceSeen::Person && lengthXZ(o.pos - p) < room + o.half && std::fabs(o.pos.y - p.y) < 4.0f) return false;
    return true;
}

// Somewhere on a road this one may use, between `least` and `most` from `around`. One
// that is to stand there leaves the bus its lane and the corner its view.
bool CityService::place(const ServiceUnit& u, const Vec3& around, float least, float most, bool stand, int& way, float& s) {
    for (int tries = 0; tries < 60; ++tries) {
        const int w = (int)(rnd() * (float)(2 * m_net->linkCount() - 1));
        const RoadLink& L = m_net->link(w / 2);
        if (L.lanes[w & 1] <= 0 || L.fast() || !m_roads.open(w, u.how) || !m_roads.leads(w, u.how)) continue;
        const float len = m_roads.length(w), rim = u.how.tail + 10.0f;
        if (len < rim + u.how.half + 10.0f) continue;
        if (stand && (m_roads.hasBus(w) || (L.lanes[w & 1] < 2 && u.job != ServiceJob::Ride))) continue;
        const float at = rnd(rim, len - u.how.half - 10.0f), d = lengthXZ(m_roads.spot(w, at) - around);
        if (d < least || d > most) continue;
        way = w; s = at;
        return true;
    }
    return false;
}

void CityService::sendAway(ServiceUnit& u, float seconds) {
    u.doing = ServiceDoing::Away;
    u.wait = seconds;
    u.siren = u.hazards = u.beacon = u.working = u.between = u.gate = u.called = false;
    u.inside = u.pile = u.call = -1;
    u.stuck = u.stood = u.held = u.blockedFor = u.pastFor = 0.0f;
    u.state = WagonState();
    u.state.pos = Vec3(0, -500, 0);
}

bool CityService::bring(ServiceUnit& u) {
    int way;
    float s;
    if (u.job == ServiceJob::Park) {
        const Corner& c = kRound[(size_t)(rnd() * 3.99f)];
        const Vec3 f(c.fx, 0, c.fz), at = Vec3(c.x, 0, c.z) + Vec3(f.z, 0, -f.x) * 5.0f + f * rnd(-25.0f, 25.0f);
        way = m_roads.wayAt(at, f);
        if (way < 0 || lengthXZ(at - m_viewer) < safeSight) return false;
        s = 0.5f * m_roads.length(way) + rnd(-8.0f, 8.0f);
    } else if (!place(u, m_viewer, safeSight, 560.0f, false, way, s)) return false;
    const Vec3 at = m_roads.spot(way, s);
    if (!clear(at, u.how.tail + 9.0f) || !u.ride.place(*m_net, at, u.how)) return false;
    u.doing = ServiceDoing::Driving;
    u.wait = 0.0f;
    u.leg = -1;
    u.state = WagonState();
    u.state.clock = rnd(0.0f, 3.0f);
    u.state.work = u.kind == WagonKind::Tow && rnd() < 0.6f ? 1.0f : 0.0f;
    u.state.pos = u.ride.pos();
    pose(u, 0.0f);
    if (!nextLeg(u)) { sendAway(u, rnd(2.0f, 6.0f)); return false; }
    return true;
}

// ================================ the next errand =============================
bool CityService::head(ServiceUnit& u, int way, float s, float kerb) {
    std::vector<int> ways;
    ++m_stats.plans;
    const Vec3 f = u.ride.forward();
    const int from = m_roads.wayAt(u.ride.ride.pos(), f);
    if (from < 0) return false;
    float along, side;
    m_net->project(from / 2, u.ride.ride.pos(), along, side);
    const RoadLink& L = m_net->link(from / 2);
    along = ((from & 1) ? L.length - along : along) - L.trim[from & 1];
    ServiceManners m = u.how;
    if (u.siren) { m.top = 99.0f; m.left = m.right = 3.0f; m.bus = 0.0f; }
    if (!m_roads.find(m, from, along, way, s, ways)) { ++m_stats.failed; return false; }
    if (!u.ride.drive(u.siren ? m_openMap : *m_map, m_roads, ways, s, m, u.siren, kerb)) { ++m_stats.failed; return false; }
    u.between = u.siren;
    u.kerb = kerb;
    u.gate = false;
    return true;
}

bool CityService::headAnywhere(ServiceUnit& u, float least, bool stand, float kerb) {
    for (int k = 0; k < 4; ++k) {
        int way;
        float s;
        // Not too far from whoever may be looking, and not where we are.
        if (!place(u, m_viewer, 0.0f, 640.0f, stand, way, s)) continue;
        const Vec3 at = m_roads.spot(way, s);
        if (lengthXZ(at - u.ride.pos()) < least) continue;
        if (stand && !clear(at, u.how.tail + 4.0f)) continue;
        if (head(u, way, s, stand ? std::max(kerb, 0.01f) : 0.0f)) return true;
    }
    return false;
}

// Bags wait along a street; the lorry goes from one heap to the next. When there is no
// street of them left ahead another is found, out of sight.
bool CityService::collect(ServiceUnit& u) {
    const int self = indexOf(u);
    int next = -1;
    for (size_t i = 0; i < m_piles.size(); ++i)
        if (!m_piles[i].gone && m_piles[i].taker == self) { next = (int)i; break; }
    if (next < 0) {
        int way;
        float s;
        if (!place(u, m_viewer, safeSight, 620.0f, false, way, s) || m_roads.hasBus(way)) return false;
        const float len = m_roads.length(way);
        const RoadLink& L = m_net->link(way / 2);
        const Vec3 mid = m_roads.spot(way, 0.5f * len);
        if (mid.x > ny::kParkX0 - 40.0f && mid.x < ny::kParkX1 + 40.0f && mid.z > ny::kParkZ0 - 20.0f && mid.z < ny::kParkZ1 + 20.0f) return false;
        for (float at = u.how.tail + 12.0f + rnd(0.0f, 8.0f); at < len - u.how.half - 9.0f; at += rnd(28.0f, 48.0f)) {
            // Level with the lorry's tail when it stops there.
            const Vec3 f = m_roads.dir(way, at), r(f.z, 0, -f.x);
            ServicePile p;
            p.pos = m_roads.spot(way, at - 5.0f) + r * (0.5f * (L.laneWidth + L.parking) + 1.05f) + Vec3(0, 0.15f, 0);
            p.yaw = std::atan2(f.x, f.z);
            p.which = (int)(rnd() * 2.99f);
            p.taker = self;
            if (lengthXZ(p.pos - m_viewer) < 0.7f * safeSight) continue;
            size_t slot = 0;
            while (slot < m_piles.size() && !m_piles[slot].gone) ++slot;
            if (slot == m_piles.size()) m_piles.push_back(p); else m_piles[slot] = p;
            if (next < 0) next = (int)slot;
        }
        if (next < 0) return false;
    }
    // The first of them along the road.
    float best = 1e18f;
    for (size_t i = 0; i < m_piles.size(); ++i) {
        const ServicePile& p = m_piles[i];
        if (p.gone || p.taker != self) continue;
        const Vec3 f(std::sin(p.yaw), 0, std::cos(p.yaw));
        const float d = dot(p.pos, f);
        if (d < best) { best = d; next = (int)i; }
    }
    const ServicePile& p = m_piles[(size_t)next];
    const Vec3 f(std::sin(p.yaw), 0, std::cos(p.yaw)), r(f.z, 0, -f.x), at = p.pos - r * 3.0f + f * 5.0f;
    const int way = m_roads.wayAt(at, f);
    if (way >= 0) {
        float along, side;
        m_net->project(way / 2, at, along, side);
        const RoadLink& L = m_net->link(way / 2);
        along = ((way & 1) ? L.length - along : along) - L.trim[way & 1];
        if (head(u, way, along, 0.5f)) { u.pile = next; return true; }
    }
    for (ServicePile& q : m_piles) if (q.taker == self && !q.gone && lengthXZ(q.pos - m_viewer) > 0.7f * safeSight) q.gone = true;
    return false;
}

bool CityService::nextLeg(ServiceUnit& u) {
    switch (u.job) {
    case ServiceJob::Deliver:  return headAnywhere(u, 120.0f, true, 0.55f);
    case ServiceJob::Collect:  return collect(u);
    case ServiceJob::Sweep:    return headAnywhere(u, 200.0f, false, 0.0f);
    case ServiceJob::Watch:    return headAnywhere(u, 150.0f, true, 0.5f);
    case ServiceJob::Pitch:    return headAnywhere(u, 150.0f, true, 0.6f);
    case ServiceJob::School:   return headAnywhere(u, 110.0f, true, 0.45f);
    case ServiceJob::Haul:     return headAnywhere(u, 420.0f, false, 0.0f);
    case ServiceJob::Patrol:   return headAnywhere(u, 300.0f, false, 0.0f);
    case ServiceJob::Ride:     return headAnywhere(u, 260.0f, u.kind != WagonKind::Motorcycle && rnd() < 0.5f, 9.0f);
    case ServiceJob::Terminal: {
        // In to the terminal, out again to anywhere.
        ++u.leg;
        if (u.leg % 2) return headAnywhere(u, 420.0f, false, 0.0f);
        const NySiteAt site = ny::kSites[(int)NySite::Terminal];
        const int way = m_roads.wayAt(Vec3(ny::kAvenueX[site.avenue] + 5.4f, 0, ny::streetZ(site.street) + 40.0f), Vec3(0, 0, 1));
        if (way < 0) return false;
        return head(u, way, 0.5f * m_roads.length(way) + rnd(0.0f, 14.0f), 0.45f);
    }
    case ServiceJob::Park: {
        if (u.leg < 0) {                                  // which side it stands on
            float best = 1e18f;
            for (int i = 0; i < 4; ++i) {
                const float d = lengthSq(Vec3(kRound[i].x, 0, kRound[i].z) - u.ride.pos()) - 9000.0f * dot(u.ride.forward(), Vec3(kRound[i].fx, 0, kRound[i].fz));
                if (d < best) { best = d; u.leg = i; }
            }
        }
        u.leg = (u.leg + 1) % 4;
        const Corner& c = kRound[u.leg];
        const Vec3 f(c.fx, 0, c.fz);
        const int way = m_roads.wayAt(Vec3(c.x, 0, c.z) + Vec3(f.z, 0, -f.x) * 5.0f, f);
        return way >= 0 && head(u, way, 0.5f * m_roads.length(way) + rnd(-6.0f, 6.0f), 0.0f);
    }
    }
    return false;
}

void CityService::arrive(ServiceUnit& u) {
    u.stood = 0.0f;
    if (u.doing == ServiceDoing::Call) {
        u.doing = ServiceDoing::Scene;
        u.siren = false;
        u.beacon = true;
        u.working = true;
        u.wait = u.kind == WagonKind::FireEngine ? rnd(45.0f, 70.0f) : rnd(28.0f, 50.0f);
        ++m_stats.served;
        return;
    }
    float stay = 0.0f;
    switch (u.job) {
    case ServiceJob::Deliver:  stay = rnd(25.0f, 45.0f); u.hazards = u.working = true; break;
    case ServiceJob::Collect:  stay = rnd(9.0f, 14.0f); u.beacon = u.working = true; break;
    case ServiceJob::Watch:    stay = rnd(50.0f, 140.0f); break;
    case ServiceJob::Pitch:    stay = rnd(240.0f, 480.0f); u.working = true; break;
    case ServiceJob::School:   stay = rnd(14.0f, 20.0f); u.beacon = u.working = true; break;
    case ServiceJob::Terminal: if (u.leg % 2 == 0) { stay = rnd(28.0f, 45.0f); u.hazards = u.working = true; } break;
    case ServiceJob::Ride:     if (u.kerb > 0.0f) stay = rnd(8.0f, 18.0f); break;
    case ServiceJob::Park:     if (u.leg == 1) stay = rnd(10.0f, 22.0f); break;
    default: break;
    }
    if (stay > 0.0f) ++m_stats.served;
    u.doing = ServiceDoing::Standing;
    u.wait = stay;
}

// ================================ calls =======================================
bool CityService::call(WagonKind kind, const Vec3& at) {
    ServiceUnit* best = nullptr;
    float least = 1e18f;
    for (ServiceUnit& u : m_units) {
        if (u.kind != kind || (u.doing != ServiceDoing::Driving && u.doing != ServiceDoing::Standing) || u.call >= 0) continue;
        const float d = lengthXZ(u.ride.pos() - at);
        if (d < least) { least = d; best = &u; }
    }
    if (!best) return false;
    Vec3 stand;
    float yaw;
    if (!LaneRider::kerb(*m_net, at, stand, yaw)) return false;
    const int way = m_roads.wayAt(stand, Vec3(std::sin(yaw), 0, std::cos(yaw)));
    if (way < 0 || !m_roads.open(way, best->how)) return false;
    float along, side;
    m_net->project(way / 2, stand, along, side);
    const RoadLink& L = m_net->link(way / 2);
    along = ((way & 1) ? L.length - along : along) - L.trim[way & 1];
    // Behind whoever is there already.
    for (const ServiceUnit& u : m_units)
        if (u.call == way && &u != best) along -= u.how.tail + best->how.half + 5.0f;
    if (along < best->how.tail + 3.0f) return false;
    best->call = way;
    best->pile = -1;
    best->wait = 0.0f;
    best->hazards = best->working = false;
    best->scene = m_roads.spot(way, along);
    best->called = true;
    return true;
}

void CityService::dispatch(float dt) {
    m_nextCall -= dt;
    if (m_nextCall > 0.0f) return;
    m_nextCall = rnd(45.0f, 110.0f);
    // Somewhere the viewer may hear it go by.
    const float what = rnd();
    const WagonKind kind = what < 0.3f ? WagonKind::FireEngine : what < 0.65f ? WagonKind::Ambulance : WagonKind::PoliceCar;
    for (const ServiceUnit& u : m_units) {
        if (u.kind != kind) continue;
        int way;
        float s;
        if (!place(u, m_viewer, 60.0f, 420.0f, true, way, s)) return;
        const Vec3 at = m_roads.spot(way, s);
        if (!call(kind, at)) { m_nextCall = 6.0f; return; }
        ++m_stats.calls;
        if (kind == WagonKind::FireEngine && rnd() < 0.6f) call(WagonKind::Ambulance, at);
        else if (kind == WagonKind::Ambulance && rnd() < 0.4f) call(WagonKind::PoliceCar, at);
        return;
    }
}

// ================================ one frame ===================================
void CityService::manage(ServiceUnit& u, float dt) {
    const float away = lengthXZ(u.ride.pos() - m_viewer);
    switch (u.doing) {
    case ServiceDoing::Away:
        u.wait -= dt;
        if (u.wait > 0.0f || !onShift(u) || m_plansLeft <= 0) return;
        --m_plansLeft;
        if (!bring(u)) u.wait = std::max(u.wait, rnd(0.6f, 2.5f));
        return;
    case ServiceDoing::Down:
        u.wait -= dt;
        if (u.wait < 0.0f && away > 0.5f * safeSight) sendAway(u, rnd(10.0f, 30.0f));
        else if (u.wait < -9.0f && std::fabs(u.state.lean) < 0.03f) {
            // Up again; back into the lane from there, if the lane is still beside it.
            const Vec3 at = u.state.pos;
            if (lengthXZ(at - u.ride.pos()) < 0.4f) { u.doing = ServiceDoing::Standing; u.wait = 0.5f; }
            else u.wait = -1.0f, u.fall = u.fall == 0.0f ? 1.0f : u.fall;
        }
        return;
    default: break;
    }
    const bool stands = u.ride.speed() < 0.1f;
    u.stood = stands ? u.stood + dt : 0.0f;
    // Waiting at one's own red is not being stuck.
    const bool red = u.ride.next < (int)u.ride.crosses().size() && m_net->node(u.ride.crosses()[(size_t)u.ride.next].node).signalled &&
                     m_net->light(u.ride.crosses()[(size_t)u.ride.next].node, u.ride.crosses()[(size_t)u.ride.next].wayIn / 2) == Light::Red &&
                     u.ride.crosses()[(size_t)u.ride.next].in - u.ride.s() - u.how.half < 4.0f;
    if (!stands || u.standing()) u.stuck = 0.0f;
    else if (!red) u.stuck += dt;
    if (away > safeSight && (away > kFar || !onShift(u) || u.stuck > 55.0f) && (!u.siren || u.stuck > 55.0f)) {
        if (u.stuck > 55.0f) ++m_stats.recovered;
        if (u.pile >= 0) for (ServicePile& p : m_piles) if (p.taker == indexOf(u) && lengthXZ(p.pos - m_viewer) > 0.7f * safeSight) p.gone = true;
        sendAway(u, u.stuck > 55.0f ? 5.0f : rnd(3.0f, 15.0f));
        return;
    }
    // A call: turn the siren on where a new route can be laid.
    if (u.called) {
        if ((!u.standing() && !u.ride.settled()) || m_plansLeft <= 0 || (u.state.work > 0.02f && u.kind == WagonKind::FireEngine)) { if (u.standing()) u.working = false; }
        else {
            --m_plansLeft;
            float along, side;
            m_net->project(u.call / 2, u.scene, along, side);
            const RoadLink& L = m_net->link(u.call / 2);
            along = ((u.call & 1) ? L.length - along : along) - L.trim[u.call & 1];
            u.siren = true;
            u.called = false;
            u.hazards = u.working = false;
            if (head(u, u.call, along, 0.5f)) { u.doing = ServiceDoing::Call; u.stuck = 0.0f; u.held = 0.0f; }
            else { u.siren = false; u.call = -1; }
        }
    }
    if (u.standing()) {
        u.wait -= dt;
        if (u.wait < 3.0f && u.kind != WagonKind::FireEngine) u.working = false;
        if (u.wait < 11.0f && u.kind == WagonKind::FireEngine) u.working = false;
        if (u.pile >= 0 && u.wait < 4.0f) { m_piles[(size_t)u.pile].gone = true; u.pile = -1; }
        if (u.wait > 0.0f || m_plansLeft <= 0 || u.called) return;
        // Hooked and unhooked where nobody sees the car come out of nothing.
        if (u.kind == WagonKind::Tow && away > safeSight && rnd() < 0.4f) { u.state.work = 1.0f - u.state.work; pose(u, 0.0f); }
        --m_plansLeft;
        u.hazards = u.beacon = u.siren = false;
        u.call = -1;
        if (nextLeg(u)) { u.doing = ServiceDoing::Driving; u.stuck = 0.0f; }
        else u.wait = rnd(1.0f, 3.0f);
        return;
    }
    if (u.job == ServiceJob::Sweep) u.beacon = true;
    // Drivers without a stop in mind lay the next road before this one ends.
    const bool rolls = u.doing == ServiceDoing::Driving && (u.job == ServiceJob::Haul || u.job == ServiceJob::Patrol || u.job == ServiceJob::Sweep || (u.job == ServiceJob::Ride && u.kerb == 0.0f) ||
                       (u.job == ServiceJob::Park && u.leg != 1) || (u.job == ServiceJob::Terminal && u.leg % 2));
    if (rolls && u.ride.left() < 10.0f + 2.2f * u.ride.speed() && m_plansLeft > 0 && !u.called && u.ride.settled()) {
        --m_plansLeft;
        if (nextLeg(u)) return;
    }
    // Nearly there, and somebody stands where it was to stand: here will do.
    const bool near_ = u.stuck > 3.0f && u.ride.left() < (u.siren ? 40.0f : 24.0f) && u.inside < 0 && u.ride.next >= (int)u.ride.crosses().size();
    if (u.ride.ride.arrived() || near_) arrive(u);
}

void CityService::seenBy(CityFleet& fleet) const {
    for (const Box& b : m_boxes) {
        const FleetPose& p = b.pose;
        const Vec3 f = p.forward();
        const int n = std::max(1, (int)std::ceil(p.halfLength / std::max(p.halfWidth, 0.6f) - 0.2f));
        const float half = p.halfLength / (float)n;
        for (int i = 0; i < n; ++i) fleet.watch(p.pos + f * (half * (float)(2 * i + 1) - p.halfLength), f * p.speed, half, p.halfWidth);
    }
}

void CityService::update(float dt, float hour, const Vec3& viewer) {
    if (!m_net) return;
    m_hour = std::fmod(hour + 24.0f, 24.0f);
    m_viewer = viewer;
    m_clock += dt;
    // The lights run in the net the traffic uses; this one only has to stay green.
    m_plansLeft = 1;
    look();
    dispatch(dt);
    m_stats.out = m_stats.sirens = 0;
    // From another one each frame, or the first would always have the only route.
    const size_t n = m_units.size(), first = n ? (size_t)(rnd() * (float)n) % n : 0;
    for (size_t k = 0; k < n; ++k) {
        ServiceUnit& u = m_units[(first + k) % n];
        manage(u, dt);
        if (!u.out()) continue;
        ++m_stats.out;
        m_stats.sirens += u.siren;
        if (!u.standing()) drive(u, dt);
        pose(u, dt);
    }
    // As they are now, for whoever asks until the next frame.
    m_boxes.clear();
    for (size_t i = 0; i < n; ++i)
        if (m_units[i].out()) box(m_units[i], (int)i);
    m_last.swap(m_seen);
    m_seen.clear();
}

} // namespace pm
