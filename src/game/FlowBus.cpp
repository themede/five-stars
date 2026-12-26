#include "FlowBus.h"
#include "../world/LandHeight.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kDoors = 3.2f;           // to open and to close
constexpr float kOn = 1.9f, kOff = 1.1f; // seconds each; on by one door, off by two
constexpr float kSeats = 62.0f;
float hash01(uint32_t v) { v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15; v *= 0x846ca68bu; v ^= v >> 16; return (float)(v & 0xFFFFFFu) / 16777216.0f; }
float bump(float h, float at, float wide) { float d = std::fabs(h - at); d = std::min(d, 24.0f - d); return std::exp(-sq(d / wide)); }
}

float FlowBus::headway(float hour) {
    if (hour < 5.0f) return 900.0f;
    return 330.0f - 150.0f * std::max(bump(hour, 8.3f, 1.4f), bump(hour, 17.6f, 1.7f)) + 240.0f * bump(hour, 23.5f, 2.2f);
}

float FlowBus::crowd(float hour) {
    return 0.05f + 0.95f * bump(hour, 13.0f, 5.0f) + 1.5f * bump(hour, 8.3f, 1.1f) + 1.7f * bump(hour, 17.6f, 1.4f) + 0.35f * bump(hour, 22.5f, 1.8f);
}

int FlowBus::stopOf(int line, int index) const {
    if (line < 0 || line >= (int)m_first.size()) return -1;
    const int i = m_first[(size_t)line] + index;
    return i >= 0 && i < (int)m_stops.size() && m_stops[(size_t)i].line == line ? i : -1;
}

void FlowBus::init(const RoadNet& net, const CityFleet& fleet, uint32_t seed) {
    m_net = &net; m_stops.clear(); m_first.clear(); counts = Counts();
    m_lane.assign((size_t)net.linkCount() * 2, -1);
    for (int l = 0; l < (int)fleet.lines().size(); ++l) {
        m_first.push_back((int)m_stops.size());
        const BusLine& L = fleet.lines()[(size_t)l];
        for (int k = 0; k < (int)L.stops.size(); ++k) {
            FlowStop s;
            s.line = l; s.index = k; s.at = L.stops[(size_t)k].at; s.yaw = L.stops[(size_t)k].yaw;
            s.seed = (seed * 31u + (uint32_t)m_stops.size() * 2654435761u) | 1u;
            s.rate = 0.5f + 1.6f * hash01(s.seed);
            s.waiting = 3.0f * hash01(s.seed + 7u); s.last = 120.0f * hash01(s.seed + 9u);
            m_stops.push_back(s);
        }
    }
    m_rides.assign(fleet.buses().size(), FlowRide());
    for (size_t i = 0; i < m_rides.size(); ++i) m_rides[i].aboard = 8.0f + 18.0f * hash01(seed + (uint32_t)i * 77u);
    // Wherever a line runs and one lane out of three can be spared.
    for (const FlowStop& s : m_stops) {
        std::vector<int> near_;
        net.linksNear(s.at, 6.0f, near_);
        for (int li : near_) {
            const Vec3 way(std::sin(s.yaw), 0, std::cos(s.yaw));
            const int dir = dot(way, net.link(li).dir) > 0.0f ? 0 : 1;
            if (std::fabs(dot(way, net.link(li).dir)) < 0.9f || net.lanesOn(li, dir) < 3 || net.link(li).fast()) continue;
            // The whole avenue, not only the block with the stop.
            int at = li, d = dir;
            for (int hop = 0; hop < 40 && at >= 0; ++hop) {
                int8_t& mark = m_lane[(size_t)(at * 2 + d)];
                if (mark >= 0) break;
                mark = (int8_t)(net.lanesOn(at, d) - 1);
                const int n = net.nodeAhead({ at, d, 0 });
                int next = -1, nd = 0;
                for (int k = 0; n >= 0 && k < net.node(n).legs; ++k) {
                    const int o = net.node(n).leg[k], od = net.link(o).a == n ? 0 : 1;
                    if (o == at || net.lanesOn(o, od) < 3) continue;
                    if (dot(net.laneDirAt({ o, od, 0 }, 0.0f), way) > 0.95f) { next = o; nd = od; }
                }
                at = next; d = nd;
            }
        }
    }
}

void FlowBus::update(CityFleet& fleet, float hour, float dt) {
    const auto& buses = fleet.buses();
    if (m_rides.size() != buses.size()) m_rides.resize(buses.size());
    const float many = crowd(hour);
    for (FlowStop& s : m_stops) {
        s.last += dt;
        // Beyond fifteen people walk to the next stop, or home.
        s.waiting = std::min(s.waiting + s.rate * many * dt / 60.0f, 15.0f);
        counts.waited += s.waiting * dt;
    }
    for (size_t i = 0; i < buses.size(); ++i) {
        const CityFleet::Bus& b = buses[i];
        FlowRide& r = m_rides[i];
        if (!b.atStop) { r.since += dt; if (r.was) { ++counts.left; if (r.held) ++counts.held; } r.was = r.held = false; r.stop = -1; r.holding = false; continue; }
        const int at = stopOf(b.line, b.next);
        if (at < 0) continue;
        FlowStop& s = m_stops[(size_t)at];
        if (!r.was) {
            r.was = true; r.stop = at; r.stood = 0.0f;
            ++counts.calls;
            if (r.since > 0.0f) { counts.gap += s.last; counts.gapSq += (double)s.last * s.last; ++counts.gaps; }
            // By how much this one is behind the one before it, against what the timetable says for so many buses.
            int same = 0;
            for (const CityFleet::Bus& o : buses) same += o.line == b.line;
            const float round = fleet.lines()[(size_t)b.line].length / 4.2f, keeps = std::max(headway(hour), round / (float)std::max(same, 1));
            r.late = s.last - keeps;
            r.alight = std::floor(r.aboard * (0.12f + 0.2f * hash01(s.seed + (uint32_t)counts.calls)));
            r.skips = false;
            for (size_t k = 0; k < buses.size() && !r.skips; ++k)
                if (k != i && buses[k].line == b.line && buses[k].next == b.next && !buses[k].atStop && buses[k].ride.left() < 60.0f && r.aboard > 30.0f) r.skips = true;
            r.board = r.skips ? 0.0f : std::min(std::floor(s.waiting), std::max(kSeats - r.aboard + r.alight, 0.0f));
            if (r.skips) ++counts.skipped;
            r.since = 0.0f;
        }
        r.stood += dt;
        if (r.stood > 0.5f * kDoors) {
            const float off = std::min(r.alight, dt / kOff), on = std::min(r.board, dt / kOn);
            r.alight -= off; r.aboard = std::max(r.aboard - off, 0.0f);
            r.board -= on; r.aboard += on; s.waiting = std::max(s.waiting - on, 0.0f);
            // Whoever comes running while the doors are open still gets on.
            if (r.board <= 0.0f && !r.skips && s.waiting >= 1.0f && r.aboard < kSeats) r.board = 1.0f;
        }
        // An early one waits, not longer than anybody would put up with, and only where there is a clock.
        r.holding = r.late < -40.0f && s.index % 4 == 0 && r.stood < std::min(-0.5f * r.late, 45.0f);
        r.held = r.held || (r.holding && r.board <= 0.0f);
        const bool done = r.stood > 0.5f * kDoors && r.board <= 0.0f && r.alight <= 0.0f && !r.holding;
        const float need = done ? 1.6f : 1.6f + std::max(r.board * kOn, r.alight * kOff) + 1.0f;
        fleet.stand((int)i, done ? std::min(b.wait, need) : need);

        s.last = 0.0f;
    }
}

float FlowBus::minutes(const CityFleet& fleet, int line, int stop) const {
    if (line < 0 || line >= (int)fleet.lines().size()) return -1.0f;
    const int n = (int)fleet.lines()[(size_t)line].stops.size();
    float best = -1.0f;
    for (const CityFleet::Bus& b : fleet.buses()) {
        if (b.line != line || n == 0) continue;
        const int hops = ((stop - b.next) % n + n) % n;
        const float each = fleet.lines()[(size_t)line].length / (float)n;
        const float s = (b.atStop ? b.wait : b.ride.left() / 4.2f) + (float)hops * (each / 4.2f + 14.0f);
        if (best < 0.0f || s < best) best = s;
    }
    return best < 0.0f ? -1.0f : best / 60.0f;
}

void FlowBus::scene(EventScene& out, const CityFleet& fleet, const Vec3& eye, float night, float rain) const {
    (void)night;
    for (size_t k = 0; k < m_stops.size(); ++k) {
        const FlowStop& s = m_stops[k];
        const float off = lengthXZ(s.at - eye);
        if (off > 75.0f || s.waiting < 1.0f) continue;
        const Vec3 way(std::sin(s.yaw), 0, std::cos(s.yaw)), right(std::cos(s.yaw), 0, -std::sin(s.yaw));
        bool here = false;
        for (size_t i = 0; i < m_rides.size() && i < fleet.buses().size(); ++i) here = here || (m_rides[i].stop == (int)k && fleet.buses()[i].atStop);
        std::vector<int> near_;
        m_net->linksNear(s.at, 5.0f, near_);
        float kerb = 3.4f;
        for (int li : near_) {
            const float across = std::fabs(dot(s.at - m_net->node(m_net->link(li).a).pos, right));
            if (std::fabs(dot(m_net->link(li).dir, way)) > 0.9f) kerb = std::max(m_net->link(li).halfWidth() - across, 1.6f);
        }
        static const FolkAct acts[6] = { FolkAct::Phone, FolkAct::ArmsFolded, FolkAct::Gaze, FolkAct::Paper, FolkAct::Phone, FolkAct::Talk };
        const int n = std::min((int)s.waiting, 7);
        for (int i = 0; i < n; ++i) {
            const uint32_t h = s.seed + (uint32_t)i * 40503u;
            // A loose line back from the pole; close together under a roof when it rains; at the door when the bus is there.
            const float back = here ? 0.75f * (float)i - 1.6f : (rain > 0.2f ? 0.62f : 1.05f) * (float)i + 0.4f * hash01(h);
            const float in = here ? 0.7f + 0.15f * (float)(i & 1) : 1.0f + (rain > 0.2f ? 0.7f : 1.3f) * hash01(h + 1u);
            EventPerson p;
            p.pos = s.at + right * (kerb + in) - way * back;
            p.pos.y = s.at.y + 0.15f + (Land::streetAt(p.pos.x, p.pos.z) - Land::streetAt(s.at.x, s.at.z));
            // Most look where it will come from.
            p.yaw = here ? s.yaw - 0.5f * PI : s.yaw + (hash01(h + 2u) < 0.4f ? PI : -0.5f * PI) + 0.6f * (hash01(h + 3u) - 0.5f);
            p.seed = h | 1u; p.act = acts[h % 6u];
            p.settle = saturate(s.waiting - (float)i);
            out.people.push_back(p);
        }
    }
}

} // namespace pm
