#include "LaneRider.h"
#include "CityMap.h"
#include "../world/LandHeight.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
Vec3 flat(const Vec3& v) { return normalizeSafe(Vec3(v.x, 0, v.z), Vec3(0, 0, 1)); }
}

bool LaneRider::kerb(const RoadNet& net, const Vec3& p, Vec3& at, float& yaw) {
    float best = 1e18f;
    for (int i = 0; i < net.linkCount(); ++i) {
        const RoadLink& L = net.link(i);
        if (L.fast()) continue;
        float s, side;
        net.project(i, p, s, side);
        for (int d = 0; d < 2; ++d) {
            if (L.lanes[d] <= 0) continue;
            const float in = L.trim[0] + 9.0f, out = L.length - L.trim[1] - 9.0f;
            if (out <= in) continue;
            const LaneRef r{ i, d, L.lanes[d] - 1 };
            // project() measures from a; a lane that runs from b counts from there.
            const float a = clampf(s, in, out), along = (d ? L.length - a : a) - L.trim[d];
            const Vec3 q = net.lanePoint(r, along);
            // Over the land: `p` may be of the flat plan, or on the hill.
            Vec3 e = q - p;
            e.y = Land::over(q) - Land::over(p);
            const float c = lengthSq(e);
            if (c >= best) continue;
            best = c;
            at = q;
            const Vec3 f = net.laneDirAt(r, along);
            yaw = std::atan2(f.x, f.z);
        }
    }
    return best < 1e17f;
}

bool LaneRider::place(const RoadNet& net, const Vec3& p) {
    halt();
    m_net = &net;
    m_v = m_gone = m_pitch = 0.0f;
    m_braking = m_red = false;
    m_blink = 0;
    if (!kerb(net, p, m_pos, m_yaw)) return false;
    m_pitch = std::atan(Land::gradeAt(m_pos.x, m_pos.z, Vec3(std::sin(m_yaw), 0, std::cos(m_yaw))));
    return true;
}

bool LaneRider::go(const CityMap& map, const Vec3& to) { return goVia(map, { to }); }

bool LaneRider::goVia(const CityMap& map, const std::vector<Vec3>& stops) {
    m_net = map.roads();
    std::vector<int> all;
    float first = 0.0f, last = 0.0f;
    Vec3 from = m_pos;
    float heading = m_yaw;
    for (const Vec3& to : stops) {
        std::vector<int> ways;
        float s0, s1;
        // Up to the side of the road the address is on, not across from it.
        int endDir = -1;
        const int li = m_net->nearestLink(to, 12.0f);
        if (li >= 0) {
            float s, side;
            m_net->project(li, to, s, side);
            const RoadLink& L = m_net->link(li);
            if (std::fabs(side) > 0.5f && L.lanes[side > 0 ? 0 : 1] > 0) endDir = side > 0 ? 0 : 1;
        }
        // Round the block rather than about in the road: it is not that short a car.
        if (!map.findPath(from, heading, true, to, ways, s0, s1, 300.0f, endDir) || ways.empty()) return false;
        if (all.empty()) { all = ways; first = s0; }
        else all.insert(all.end(), ways.begin() + (all.back() == ways.front() ? 1 : 0), ways.end());
        last = s1;
        from = to;
        const int w = ways.back();
        const RoadLink& L = m_net->link(w / 2);
        const Vec3 f = L.shape >= 0 ? m_net->shape(L.shape).tangent((w & 1) ? L.length - s1 : s1) : L.dir;
        const float sign = (w & 1) ? -1.0f : 1.0f;
        heading = std::atan2(f.x * sign, f.z * sign);
    }
    if (all.empty()) return false;
    const float keep = m_v;
    build(map, all, first, last);
    m_v = keep;
    return !m_line.empty();
}

void LaneRider::build(const CityMap& map, const std::vector<int>& ways, float s0, float s1) {
    m_line.clear(); m_stops.clear(); m_bends.clear();
    m_s = m_length = 0.0f;
    auto add = [&](const Vec3& p, float limit) {
        if (!m_line.empty()) {
            const float d = length(p - m_line.back().p);
            if (d < 0.25f) { m_line.back().top = std::min(m_line.back().top, limit); return; }
            m_length += d;
        }
        m_line.push_back({ p, m_length, limit });
    };
    // Out of wherever it stands and into the lane, over a few metres.
    Vec3 dir(std::sin(m_yaw), 0, std::cos(m_yaw));
    const Vec3 tail = m_pos - (dir + Vec3(0, std::tan(m_pitch), 0)) * (1.3f * cfg.half);
    add(tail, 9.0f);
    Vec3 exit = m_pos;
    for (size_t i = 0; i < ways.size(); ++i) {
        const float a = i == 0 ? s0 : 0.0f, b = i + 1 == ways.size() ? s1 : 1e9f;
        std::vector<RoutePoint> leg = map.driveLine({ ways[i] }, a, i + 1 == ways.size() ? b : m_net->link(ways[i] / 2).length);
        if (leg.size() < 2) continue;
        const RoadLink& L = m_net->link(ways[i] / 2);
        // Where a highway gains or loses a lane the kerb lane steps sideways. Leave
        // a gap either side of such a node, and the curve below drifts across it.
        auto drift = [&](int way, bool end) {
            const RoadLink& W = m_net->link(way / 2);
            const float room = 0.35f * W.length;
            return m_net->node(((way & 1) != 0) == end ? W.a : W.b).freeFlow ? std::min(24.0f, room) : 0.0f;
        };
        if (i > 0) {
            const float cut = drift(ways[i], false);
            const Vec3 p0 = leg.front().p;
            size_t n = 0;
            while (n + 3 < leg.size() && length(leg[n].p - p0) < cut) ++n;
            leg.erase(leg.begin(), leg.begin() + (ptrdiff_t)n);
        }
        if (i + 1 < ways.size()) {
            const float cut = drift(ways[i], true);
            const Vec3 p1 = leg.back().p;
            while (leg.size() > 2 && length(leg.back().p - p1) < cut) leg.pop_back();
        }
        size_t k = 0;
        if (m_line.size() == 1)                       // pull out ahead of itself, not beside
            while (k + 2 < leg.size() && dot(leg[k].p - m_pos, dir) < 5.0f) ++k;
        const Vec3 in = leg[k].p, into = flat(leg[k + 1].p - leg[k].p);
        if (m_line.size() == 1) add(m_pos, 9.0f);
        const float across = lengthXZ(in - exit);
        if (across > 0.5f) {
            // The corner: a curve from one heading to the other, with the handles
            // that make it an arc when the two lanes meet evenly.
            const float turn = dir.x * into.z - dir.z * into.x;     // > 0: to the left
            const float angle = clampf(std::fabs(std::atan2(turn, dot(dir, into))), 0.02f, 3.1f);
            const float h = across * (2.0f / 3.0f) * std::tan(0.25f * angle) / std::sin(0.5f * angle);
            const Vec3 b1 = exit + dir * h, b2 = in - into * h;
            const float at = m_length;
            const int n = std::max(3, (int)(across / 1.5f));
            for (int j = 1; j < n; ++j) {
                const float t = (float)j / (float)n, u = 1.0f - t;
                Vec3 q = exit * (u * u * u) + b1 * (3 * u * u * t) + b2 * (3 * u * t * t) + in * (t * t * t);
                // Pulling out on a hill it stays on the ground between the two.
                q.y += Land::streetAt(q.x, q.z) - lerpf(Land::streetAt(exit.x, exit.z), Land::streetAt(in.x, in.z), t * t * (3 - 2 * t));
                add(q, L.speed);
            }
            if (i > 0 && std::fabs(turn) > 0.5f) m_bends.push_back({ at, turn > 0 ? -1 : 1 });
        }
        for (; k < leg.size(); ++k) add(leg[k].p, leg[k].speed);
        if (m_s == 0.0f) m_s = 1.3f * cfg.half;
        exit = leg.back().p;
        dir = flat(leg.back().p - leg[leg.size() - 2].p);
        const int node = (ways[i] & 1) ? L.a : L.b;
        if (i + 1 < ways.size() && m_net->node(node).signalled)
            m_stops.push_back({ m_length, node, ways[i] / 2 });
    }
    if (m_line.size() < 2) { halt(); return; }
    // The front axle has to have somewhere to stand when the middle has arrived.
    const float end = m_length;
    Vec3 nose = exit + dir * cfg.half;
    nose.y += Land::streetAt(nose.x, nose.z) - Land::streetAt(exit.x, exit.z);
    add(nose, 9.0f);
    m_length = end;
    limits();
}

void LaneRider::limits() {
    const size_t n = m_line.size();
    for (size_t i = 0; i < n; ++i) {
        size_t a = i, b = i;
        while (a > 0 && m_line[i].s - m_line[a].s < 4.0f) --a;
        while (b + 1 < n && m_line[b].s - m_line[i].s < 4.0f) ++b;
        const Vec3 u = m_line[i].p - m_line[a].p, w = m_line[b].p - m_line[i].p;
        float v = m_line[i].top * cfg.hurry;
        const float lu = lengthXZ(u), lw = lengthXZ(w);
        if (lu > 0.3f && lw > 0.3f) {
            const float turn = std::fabs(std::atan2(u.x * w.z - u.z * w.x, u.x * w.x + u.z * w.z));
            // A body turns through a kink in its own length, however long the
            // straight pieces either side of it are.
            const float bend = turn / std::min(0.5f * (lu + lw), 1.2f * cfg.half);
            if (bend > 1e-4f) v = std::min(v, std::sqrt(cfg.corner / bend));
        }
        m_line[i].top = std::max(v, 2.0f);
    }
    for (Point& p : m_line) if (p.s >= m_length - 0.01f) p.top = 0.0f;
    for (size_t i = n; i-- > 1;) {
        const float d = m_line[i].s - m_line[i - 1].s;
        m_line[i - 1].top = std::min(m_line[i - 1].top, std::sqrt(sq(m_line[i].top) + 2.0f * 0.8f * cfg.brake * d));
    }
}

size_t LaneRider::index(float s) const {
    size_t lo = 0, hi = m_line.size() - 1;
    while (hi - lo > 1) {
        const size_t mid = (lo + hi) / 2;
        if (m_line[mid].s <= s) lo = mid; else hi = mid;
    }
    return lo;
}

Vec3 LaneRider::at(float s, Vec3* dir) const {
    s = clampf(s, 0.0f, m_line.back().s);
    const size_t i = index(s);
    const Point &a = m_line[i], &b = m_line[i + 1];
    if (dir) *dir = normalizeSafe(b.p - a.p, Vec3(0, 0, 1));
    return lerp(a.p, b.p, clampf((s - a.s) / std::max(b.s - a.s, 1e-4f), 0.0f, 1.0f));
}

Vec3 LaneRider::aheadAt(float d) const { return m_line.size() < 2 ? m_pos : at(m_s + d); }

void LaneRider::watch(const Vec3& p, const Vec3& vel, float half, float halfWide) {
    if (m_line.size() < 2) return;
    // Two nose to flank in a junction would stand for ever: after a while the way is
    // tight and it is taken all the same. Never past somebody on foot.
    const float spare = half < 0.7f || m_squeeze <= 0.0f ? 0.25f : m_held > 30.0f ? -0.45f : -0.10f;
    const float reach = 12.0f + m_v * m_v / (2.0f * cfg.brake) + m_v;
    if (lengthSq(p - m_pos) > sq(reach + half + cfg.half)) return;
    // Along its own path, so a car round the corner counts and one going by does not.
    for (float d = 0.0f; d <= reach; d += 1.5f) {
        if (m_s + d > m_length + 1.0f) break;
        Vec3 f;
        const Vec3 q = at(m_s + d, &f);
        const Vec3 o = p - q;
        if (std::fabs(o.y) > 2.5f) continue;
        const float along = o.x * f.x + o.z * f.z, side = std::fabs(o.x * f.z - o.z * f.x);
        if (std::fabs(along) > 0.9f || side > 0.5f * cfg.width + halfWide + spare) continue;
        const float gap = d + along - half - cfg.half;
        if (d + along < 0.5f) return;                       // beside or behind it
        if (gap < m_clear) { m_clear = gap; m_clearV = std::max(vel.x * f.x + vel.z * f.z, 0.0f); }
        return;
    }
}

void LaneRider::update(float dt) {
    m_red = false;
    m_blink = 0;
    if (m_line.size() < 2 || dt <= 0.0f) {
        m_v = 0.0f;
        m_braking = false;
        m_clear = 1e9f;
        return;
    }
    const size_t i = index(m_s);
    const Point &a = m_line[i], &b = m_line[i + 1];
    float want = lerpf(a.top, b.top, clampf((m_s - a.s) / std::max(b.s - a.s, 1e-4f), 0.0f, 1.0f));
    // The last metre is crept, or a stop that is approached for ever.
    if (m_length - m_s < 1.5f) want = std::max(want, m_length - m_s > 0.05f ? 0.5f : 0.0f);
    float hard = cfg.brake;
    for (const Stop& s : m_stops) {
        float d = s.s - m_s - cfg.half;
        if (d < 0.0f) continue;
        // Behind the line where the line is; whoever is over it already stops at the end of the lane.
        if (const float back = m_net->lineBack(s.link, s.node); d > back) d -= back;
        if (d > 90.0f) break;
        const Light l = m_net->light(s.node, s.link);
        if (l == Light::Green) break;
        // A yellow it can still clear is driven through, as people do.
        const float through = std::min(m_v, m_line[index(s.s)].top);
        if (l == Light::Yellow && d < through * (m_net->lightRemaining(s.node, s.link) - 0.2f)) break;
        want = std::min(want, std::sqrt(2.0f * 0.85f * cfg.brake * std::max(d - 0.4f, 0.0f)));
        m_red = d < 12.0f;
        break;
    }
    if (m_clear < 1e8f) {
        const float room = m_clear - cfg.gap - 0.4f * m_v;
        const float v = std::sqrt(sq(m_clearV) + 2.0f * 0.8f * cfg.brake * std::max(room, 0.0f));
        want = std::min(want, room > 0.0f ? v : 0.0f);
        const float need = (sq(m_v) - sq(m_clearV)) / (2.0f * std::max(m_clear - 0.8f, 0.3f));
        if (need > hard) hard = std::min(need, cfg.hardBrake);
    }
    if (m_v > 2.0f || m_red) m_held = 0.0f;
    else if (m_clear < 4.0f && m_clearV < 0.2f && m_v < 0.1f) m_held += dt;
    m_squeeze = m_held > 15.0f ? 4.0f : std::max(m_squeeze - dt, 0.0f);
    m_clear = 1e9f;
    m_clearV = 0.0f;
    const float before = m_v;
    // Behind a braking profile that is already bending down, follow it exactly.
    m_v = m_v < want ? std::min(want, m_v + cfg.accel * dt) : std::max(want, m_v - 1.25f * hard * dt);
    m_braking = m_v < before - 0.4f * dt || m_v < 0.1f;
    const float step = std::min(m_v * dt, m_length - m_s);
    m_s += step;
    m_gone += step;
    // The body lies between the axles, not on one point: heading and slope from
    // the line under the front and the back of it.
    const float axle = 0.6f * cfg.half;
    const Vec3 f = at(m_s + axle), r = at(m_s - axle);
    m_pos = (f + r) * 0.5f;
    const Vec3 d = f - r;
    if (lengthXZ(d) > 0.2f) {
        const float yaw = std::atan2(d.x, d.z);
        float turn = std::remainder(yaw - m_yaw, TWO_PI);
        // Off the mark it is still turning out of the space it stood in.
        const float most = std::max(step / 3.2f, 0.02f * dt);
        m_yaw = std::remainder(m_yaw + clampf(turn, -most, most), TWO_PI);
        m_pitch = std::atan2(d.y, lengthXZ(d));
    }
    for (const Bend& c : m_bends)
        if (c.s > m_s - 6.0f && c.s < m_s + 30.0f) { m_blink = c.side; break; }
}

} // namespace pm
