#include "CityFleet.h"
#include "CityMap.h"
#include "../world/LandHeight.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

bool boxesTouch(const Vec3& a, const Vec3& af, float al, float aw,
                const Vec3& b, const Vec3& bf, float bl, float bw, BoxTouch& out) {
    const Vec3 ar(af.z, 0, -af.x), br(bf.z, 0, -bf.x), d(a.x - b.x, 0, a.z - b.z);
    float least = 1e9f;
    Vec3 n;
    for (const Vec3& axis : { af, ar, bf, br }) {
        const float ra = al * std::fabs(dot(af, axis)) + aw * std::fabs(dot(ar, axis));
        const float rb = bl * std::fabs(dot(bf, axis)) + bw * std::fabs(dot(br, axis));
        const float s = dot(d, axis), over = ra + rb - std::fabs(s);
        if (over <= 0.0f) return false;
        if (over < least) { least = over; n = s < 0.0f ? -axis : axis; }
    }
    out.normal = n;
    out.depth = least;
    // The corner of either that is deepest inside the other.
    float deep = -1e9f;
    auto corners = [&](const Vec3& c, const Vec3& f, const Vec3& r, float l, float w,
                       const Vec3& o, const Vec3& of, const Vec3& orr, float ol, float ow) {
        for (int i = 0; i < 4; ++i) {
            const Vec3 p = c + f * (i & 1 ? l : -l) + r * (i & 2 ? w : -w);
            const Vec3 q(p.x - o.x, 0, p.z - o.z);
            const float in = std::min(ol - std::fabs(dot(q, of)), ow - std::fabs(dot(q, orr)));
            if (in > deep) { deep = in; out.point = p; }
        }
    };
    corners(a, af, ar, al, aw, b, bf, br, bl, bw);
    corners(b, bf, br, bl, bw, a, af, ar, al, aw);
    if (deep < 0.0f) out.point = (a + b) * 0.5f;       // crossed, no corner inside
    return true;
}

void CityFleet::build(const RoadNet& net, const CityMap& map, int perLine) {
    m_net = &net;
    m_map = &map;
    m_lines.clear();
    m_buses.clear();
    m_cabOut = false;
    m_cab = LaneRider();
    layLines();
    for (int l = 0; l < (int)m_lines.size(); ++l) {
        const BusLine& L = m_lines[(size_t)l];
        const int n = (int)L.stops.size();
        for (int k = 0; k < perLine; ++k) {
            Bus b;
            b.line = l;
            b.next = k * n / perLine;
            b.ride.cfg.half = kBusHalf;
            b.ride.cfg.width = 2.0f * kBusWide;
            b.ride.cfg.accel = 1.15f;
            b.ride.cfg.brake = 1.6f;
            b.ride.cfg.corner = 1.5f;
            b.ride.cfg.hurry = 0.85f;
            b.ride.place(net, L.stops[(size_t)b.next].at);
            b.atStop = true;
            b.wait = dwell * (0.3f + 0.35f * (float)k);
            m_buses.push_back(b);
        }
    }
    refresh();
}

// Three lines: up one avenue and down the next, and one across town. Stops every
// two or three blocks, as the real ones are, in the middle of a block.
void CityFleet::layLines() {
    auto stop = [&](BusLine& l, const Vec3& near_, const Vec3& way, const char* street, const char* at) {
        // The kerb lane of the side that runs this way: ask a little to the right.
        BusStop s;
        const Vec3 right(way.z, 0, -way.x);
        if (!LaneRider::kerb(*m_net, near_ + right * 5.0f, s.at, s.yaw)) return;
        s.name = std::string(street) + " and " + at;
        l.stops.push_back(s);
    };
    auto avenue = [&](BusLine& l, int i, bool up) {
        for (int n = 1; n + 1 < ny::kStreets; n += 3) {
            const int k = up ? n : ny::kStreets - 1 - n;
            if (k == ny::kCross || k == ny::kCross - 1) continue;
            char st[32];
            ny::streetName(k, st, 32);
            stop(l, Vec3(ny::kAvenueX[i], 0, ny::streetZ(k) + (up ? 40.0f : -40.0f)),
                 Vec3(0, 0, up ? 1.0f : -1.0f), ny::avenueName(i), st);
        }
    };
    auto close = [&](BusLine& l) {
        l.length = 0.0f;
        for (size_t i = 0; i < l.stops.size(); ++i) {
            LaneRider r;
            r.place(*m_net, l.stops[i].at);
            if (r.go(*m_map, l.stops[(i + 1) % l.stops.size()].at)) l.length += r.left();
        }
        if (l.stops.size() > 2) m_lines.push_back(std::move(l));
    };
    BusLine west{ "M10", {}, 0 }, east{ "M3", {}, 0 }, cross{ "M42", {}, 0 };
    avenue(west, 1, true);
    avenue(west, 0, false);
    close(west);
    avenue(east, 3, true);
    avenue(east, 2, false);
    close(east);
    int k = ny::kStreets / 2;                       // a wide street near the middle
    for (int d = 0; d < 6; ++d) {
        if (ny::wideStreet(k - d)) { k -= d; break; }
        if (k + d != ny::kCross && ny::wideStreet(k + d)) { k += d; break; }
    }
    char st[32];
    ny::streetName(k, st, 32);
    for (int way : { 1, -1 })
        for (int n = 0; n + 1 < ny::kAvenues; ++n) {
            const int i = way > 0 ? n : ny::kAvenues - 2 - n;
            stop(cross, Vec3(0.5f * (ny::kAvenueX[i] + ny::kAvenueX[i + 1]), 0, ny::streetZ(k)),
                 Vec3((float)way, 0, 0), st, ny::avenueName(way > 0 ? i : i + 1));
        }
    close(cross);
}

void CityFleet::depart(Bus& b) {
    const BusLine& L = m_lines[(size_t)b.line];
    b.atStop = false;
    b.next = (b.next + 1) % (int)L.stops.size();
    if (!b.ride.go(*m_map, L.stops[(size_t)b.next].at)) b.atStop = true;
}

void CityFleet::watch(const Vec3& at, const Vec3& vel, float hl, float hw) {
    if (m_cabOut) m_cab.watch(at, vel, hl, hw);
    for (Bus& b : m_buses)
        if (!b.atStop) b.ride.watch(at, vel, hl, hw);
}

void CityFleet::update(float dt) {
    // They are in each other's way too.
    for (size_t i = 0; i < m_poses.size(); ++i) {
        const FleetPose& p = m_poses[i];
        if (i == 0 && !m_cabOut) continue;
        const Vec3 v = p.forward() * p.speed;
        if (i != 0 && m_cabOut) m_cab.watch(p.pos, v, p.halfLength, p.halfWidth);
        for (size_t k = 0; k < m_buses.size(); ++k)
            if (k + 1 != i && !m_buses[k].atStop) m_buses[k].ride.watch(p.pos, v, p.halfLength, p.halfWidth);
    }
    if (m_cabOut) {
        const float was = m_cab.gone();
        m_cab.update(dt);
        m_cabSpin += (m_cab.gone() - was) / 0.32f;
        m_cabStill = m_cab.arrived() || m_cab.gone() - was > 0.2f * dt ? 0.0f : m_cabStill + dt;
    }
    for (Bus& b : m_buses) {
        if (b.atStop) {
            b.wait -= dt; b.stood += dt;
            if (b.wait <= 0.0f) depart(b);
            continue;
        }
        const float was = b.ride.gone();
        b.ride.update(dt);
        b.spin += (b.ride.gone() - was) / 0.48f;
        if (b.ride.arrived()) { b.atStop = true; b.wait = dwell; b.stood = 0.0f; }
    }
    refresh();
}

void CityFleet::refresh() {
    m_poses.clear();
    FleetPose c;
    c.pos = m_cabOut ? m_cab.pos() : Vec3(0, -500, 0);
    c.yaw = m_cab.yaw(); c.pitch = m_cab.pitch(); c.speed = m_cabOut ? m_cab.speed() : 0.0f;
    c.spin = m_cabSpin; c.braking = m_cab.braking(); c.blinker = m_cab.blinker();
    m_poses.push_back(c);
    for (const Bus& b : m_buses) {
        FleetPose p;
        p.kind = FleetKind::Bus;
        p.pos = b.ride.pos(); p.yaw = b.ride.yaw(); p.pitch = b.ride.pitch();
        p.speed = b.atStop ? 0.0f : b.ride.speed();
        p.spin = b.spin;
        p.halfLength = kBusHalf; p.halfWidth = kBusWide; p.height = kBusHigh; p.mass = 13000.0f;
        p.braking = b.atStop || b.ride.braking();
        p.blinker = b.atStop ? (b.wait < 2.0f ? -1 : 1) : b.ride.blinker();
        p.doors = b.atStop && b.wait > 1.5f && b.stood > 0.8f;
        m_poses.push_back(p);
    }
}

bool CityFleet::callCab(const Vec3& player, const Vec3& from, Vec3& stand) {
    float yaw;
    if (!LaneRider::kerb(*m_net, player, stand, yaw)) return false;
    const Vec3 off = m_cab.pos() - player;
    bool other = !m_cabOut || lengthXZ(off) > 160.0f || m_cab.pos().y < -100.0f;
    // The one that stands about would have to go round half the town, and nobody watches it.
    if (!other && (dot(off, from - player) > 0.0f || lengthXZ(off) > 90.0f)) other = !m_cab.go(*m_map, stand) || m_cab.left() > 350.0f;
    if (other) {
        // Of the free ones about, the one with the shortest way: across the avenue is half a
        // mile of one-way streets. None from nearer than `from`: it would come out of nothing.
        const Vec3 d = from - player;
        LaneRider best;
        float least = 1e9f;
        for (float turn : { 0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.45f, -1.45f })
            for (float far_ : { 1.0f, 1.35f }) {
                const float c = std::cos(turn) * far_, s = std::sin(turn) * far_;
                LaneRider r = m_cab;
                if (!r.place(*m_net, player + Vec3(d.x * c + d.z * s, 0, d.z * c - d.x * s))) continue;
                if (lengthXZ(r.pos() - player) < 0.6f * lengthXZ(d) || !r.go(*m_map, stand)) continue;
                if (r.left() < least) { least = r.left(); best = r; }
            }
        if (least > 1e8f) return false;
        m_cab = best;
        ++m_cabNumber;
        m_cabOut = true;
        m_cabStill = 0.0f;
    }
    if (!m_cab.go(*m_map, stand)) return false;
    refresh();
    return true;
}
bool CityFleet::sendCab(const Vec3& to) { return m_cabOut && m_cab.go(*m_map, to); }
void CityFleet::parkCab(const Vec3& at) { m_cabOut = m_cab.place(*m_net, at); refresh(); }

int CityFleet::boardable(const Vec3& p, float reach) const {
    for (size_t i = 0; i < m_buses.size(); ++i) {
        const FleetPose& b = m_poses[i + 1];
        if (!b.doors || std::fabs(p.y - b.pos.y) > 1.5f) continue;
        const Vec3 d = p - b.pos;
        const float along = std::fabs(dot(d, b.forward())) - b.halfLength, side = std::fabs(dot(d, b.right())) - b.halfWidth;
        if (along < 0.5f && side < reach) return (int)i;
    }
    return -1;
}
Vec3 CityFleet::aboard(int i) const {
    const FleetPose& b = m_poses[(size_t)i + 1];
    return b.pos + b.forward() * 1.6f + Vec3(0, 0.38f + 1.6f * Land::gradeAt(b.pos.x, b.pos.z, b.forward()), 0);
}
Vec3 CityFleet::stepOff(int i) const {
    const FleetPose& b = m_poses[(size_t)i + 1];
    return b.pos + b.forward() * 0.4f + b.right() * (b.halfWidth + 1.1f);
}
const BusStop& CityFleet::nextStop(int i) const {
    const Bus& b = m_buses[(size_t)i];
    return m_lines[(size_t)b.line].stops[(size_t)b.next];
}

} // namespace pm
