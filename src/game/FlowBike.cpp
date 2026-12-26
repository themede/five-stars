#include "FlowBike.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace { constexpr float kHalf = 0.9f, kWide = 0.32f; }

float FlowBike::crowd(float h, float rain) {
    const auto bump = [&](float at, float w) { return std::exp(-sq((h - at) / w)); };
    return clampf(0.06f + 0.45f * bump(13.5f, 4.5f) + 0.7f * bump(8.5f, 1.2f) + 0.75f * bump(18.0f, 1.6f), 0.0f, 1.0f) * (1.0f - 0.75f * saturate(rain * 1.4f));
}

void FlowBike::init(const RoadNet& net, uint32_t seed) { m_net = &net; m_all.clear(); m_dice = seed * 3266489917u | 1u; counts = Counts(); m_clock = 0.0f; }

float FlowBike::edge(const LaneRef& l) const {
    // The line of the parked cars' mirrors, a hand away from them; without any, half a metre from the kerb.
    const RoadLink& L = m_net->link(l.link);
    return 0.5f * (L.laneWidth - L.parking) - (L.parking > 0.0f ? 0.25f : 0.55f);
}

bool FlowBike::spawn(const Traffic& t, const Vec3& eye) {
    LaneRef l; float s;
    if (!m_net->spotNear(eye, 70.0f, 150.0f, m_dice, l, s)) return false;
    if (m_net->link(l.link).fast()) return false;
    l.index = m_net->lanesOn(l.link, l.dir) - 1;
    if (edge(l) < 1.4f) return false;                        // no strip to ride in
    for (const FlowCyclist& o : m_all) if (o.lane.sameLane(l) && std::fabs(o.s - s) < 6.0f) return false;
    const Vec3 at = m_net->lanePoint(l, s);
    for (int j : t.inLane(l)) if (j >= 0 && j < t.count() && lengthXZ(t.car(j).pos - at) < 6.5f) return false;
    FlowCyclist c;
    c.id = ++m_ids; c.lane = l; c.s = s; c.side = c.want = edge(l);
    c.courier = roll() < 0.35f; c.top = c.courier ? 6.6f + 1.8f * roll() : 4.0f + 1.8f * roll();
    c.nerve = c.courier ? 0.5f + 0.5f * roll() : 0.45f * roll();
    c.v = 0.8f * c.top; c.look = (int)(roll() * 1000.0f);
    c.pos = m_net->lanePoint(l, s) + m_net->laneRightAt(l, s) * c.side;
    const Vec3 d = m_net->laneDirAt(l, s); c.yaw = std::atan2(d.x, d.z);
    if (!onward(c)) return false;
    m_all.push_back(c);
    ++counts.came;
    return true;
}

bool FlowBike::onward(FlowCyclist& c) {
    const int n = m_net->nodeAhead(c.lane);
    if (n < 0) return false;
    // Straight on or round the kerb corner; hardly anybody crosses three lanes to go left.
    for (int k = 0; k < 6; ++k) {
        const LaneRef o = m_net->chooseExit(c.lane, m_dice);
        if (!o.valid() || m_net->link(o.link).fast()) continue;
        if (m_net->turnSign(c.lane, o) < 0 && k < 5) continue;
        c.next = o; c.next.index = m_net->lanesOn(o.link, o.dir) - 1;
        if (edge(c.next) < 1.4f && k < 5) continue;
        return true;
    }
    return false;
}

void FlowBike::update(const Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye, float hour, float rain, float dt) {
    const int want = (int)std::lround(crowd(hour, rain) * (float)most);
    if ((m_clock -= dt) <= 0.0f) { m_clock = 0.7f; if ((int)m_all.size() < want) spawn(t, eye); }
    for (size_t i = 0; i < m_all.size();) {
        FlowCyclist& c = m_all[i];
        const float off = lengthXZ(c.pos - eye);
        // One too many goes where nobody looks.
        if (off > 175.0f || ((int)m_all.size() > want + 1 && off > 90.0f)) { m_all[i] = m_all.back(); m_all.pop_back(); continue; }
        c.age += dt; c.bell = std::max(c.bell - dt, 0.0f);
        float top = c.top * (1.0f - 0.25f * rain);
        const float grip = 2.4f - 0.9f * rain;               // what he brakes with, m/s^2
        if (!c.inside) {
            const float len = m_net->laneLength(c.lane), toEnd = len - c.s - kHalf;
            const int n = m_net->nodeAhead(c.lane);
            const float room = edge(c.lane);
            c.want = room;
            const Vec3 d = m_net->laneDirAt(c.lane, c.s), r = m_net->laneRightAt(c.lane, c.s), mid = m_net->lanePoint(c.lane, c.s);
            // What is ahead in the strip: a lorry in the second row, a door, somebody slower.
            float gap = 1e9f, lead = 0.0f; bool out = false;
            const auto meet = [&](const Vec3& p, const Vec3& vel, float hl, float hw) {
                const Vec3 e = p - mid;
                const float a = dot(e, d) - hl - kHalf, q = dot(e, r);
                if (a < -2.0f * hl - 1.0f || a > 18.0f || std::fabs(e.y) > 3.0f) return;
                const float free = hw + kWide + 0.25f, along = std::max(dot(vel, d), 0.0f);
                if (std::fabs(q - room) < free && along < std::min(c.v + 0.3f, 1.5f)) {
                    // By the left of it, if that stays in the lane.
                    const float by = q - free - 0.15f;
                    if (by > -0.5f * m_net->laneWidth(c.lane) + 0.15f && by < c.want) { c.want = by; out = true; }
                }
                if (std::fabs(q - c.side) < free - 0.1f && a > -0.2f && a < gap) { gap = a; lead = along; }
            };
            for (int j : t.inLane(c.lane)) if (j >= 0 && j < t.count()) { const TrafficCar& o = t.car(j); meet(o.pos, o.vel, o.halfLength, o.halfWidth); }
            if (others) for (const TrafficObstacle& o : *others) if (lengthXZ(o.pos - c.pos) < 24.0f) meet(o.pos, o.vel, o.halfLength > 0 ? o.halfLength : o.radius, o.halfWidth > 0 ? o.halfWidth : o.radius);
            for (const FlowCyclist& o : m_all) if (&o != &c && o.lane.sameLane(c.lane) && !o.inside && o.s > c.s) meet(o.pos, d * o.v, kHalf, kWide);
            // Out into the lane only when no car is about to take that place.
            if (c.want < c.side - 0.2f)
                for (int j : t.inLane(c.lane)) {
                    if (j < 0 || j >= t.count()) continue;
                    const TrafficCar& o = t.car(j);
                    const float back = c.s - o.s - o.halfLength;
                    if (back > -o.halfLength && back < 2.0f + 1.6f * std::max(o.speed - c.v, 0.0f) && std::fabs(o.lateral - c.want) < o.halfWidth + 0.5f) c.want = c.side;
                }
            if (out && c.want < room - 0.3f && c.bell <= 0.0f) { ++counts.round; c.bell = 8.0f; }
            if (gap < 1e8f) top = std::min(top, std::sqrt(std::max(2.0f * grip * std::max(gap - 0.5f, 0.0f), 0.0f)) + lead);
            // The light. Up to the front past everybody, and there one waits, or looks both ways and goes.
            const Light lt = n >= 0 ? m_net->light(n, c.lane.link) : Light::Green;
            const bool held = lt == Light::Red || (lt == Light::Yellow && toEnd > c.v * c.v / (2.0f * grip));
            c.waits = false;
            if (held && toEnd < 30.0f) {
                bool go = false;
                if (c.nerve > 0.55f && toEnd < 2.5f) {
                    go = true;
                    const Vec3 corner = m_net->node(n).pos;
                    for (int j = 0; j < t.count() && go; ++j) {
                        const TrafficCar& o = t.car(j);
                        const Vec3 e = corner - o.pos;
                        const float a = lengthXZ(e);
                        if (o.lane.link != c.lane.link && a < 14.0f + 3.2f * o.speed && o.speed > 0.6f && dot(o.vel, e) > 0.0f) go = false;
                    }
                    if (go) go = c.stood > 1.2f + 3.0f * (1.0f - c.nerve);
                }
                if (go && !c.runs) { c.runs = true; ++counts.reds; }
                if (c.runs) {}
                else { top = std::min(top, std::sqrt(2.0f * grip * std::max(toEnd - 0.4f, 0.0f))); c.waits = true; }
            }
        } else {
            top = std::min(top, 4.6f);
            for (int j = 0; j < t.count(); ++j) {
                const TrafficCar& o = t.car(j);
                const Vec3 e = o.pos - c.pos, f(std::sin(c.yaw), 0, std::cos(c.yaw));
                const float a = dot(e, f);
                if (a > 0.0f && a < 5.0f && std::fabs(e.x * f.z - e.z * f.x) < o.halfWidth + 0.6f) top = std::min(top, std::max(a - o.halfLength - 1.2f, 0.0f));
            }
        }
        c.v = top > c.v ? std::min(c.v + 1.1f * dt, top) : std::max(c.v - (top < 0.2f ? 4.5f : 3.2f) * dt, top);
        if (c.v < 0.12f && top < 0.12f) c.v = 0.0f;
        if (c.v < 0.3f) { if (c.stood == 0.0f && c.waits) ++counts.waited; c.stood += dt; } else if (c.v > 1.5f) c.stood = 0.0f;
        const float ds = c.v * dt, was = c.yaw;
        counts.metres += ds; c.turned += ds;
        Vec3 p, d;
        if (!c.inside) {
            c.s += ds;
            float to = moveTowards(c.side, c.want, std::min(0.35f * c.v, 1.1f) * dt);
            // Not into the flank of one who is beside him just now.
            const Vec3 d0 = m_net->laneDirAt(c.lane, c.s), r0 = m_net->laneRightAt(c.lane, c.s);
            const auto beside = [&](const Vec3& at, float hl, float hw) {
                const Vec3 e = at - m_net->lanePoint(c.lane, c.s);
                if (std::fabs(dot(e, d0)) > hl + kHalf + 0.3f || std::fabs(e.y) > 3.0f) return;
                const float q = dot(e, r0), room = hw + kWide + 0.12f;
                if (std::fabs(to - q) < room && std::fabs(to - q) < std::fabs(c.side - q)) to = c.side;
            };
            for (int j : t.inLane(c.lane)) if (j >= 0 && j < t.count()) beside(t.car(j).pos, t.car(j).halfLength, t.car(j).halfWidth);
            if (others) for (const TrafficObstacle& o : *others) if (o.vehicle && lengthXZ(o.pos - c.pos) < 12.0f) beside(o.pos, o.halfLength > 0 ? o.halfLength : o.radius, o.halfWidth > 0 ? o.halfWidth : o.radius);
            c.side = to;
            if (c.s >= m_net->laneLength(c.lane)) {
                if (!c.next.valid()) { m_all[i] = m_all.back(); m_all.pop_back(); continue; }
                const float over = c.s - m_net->laneLength(c.lane);
                c.span = m_net->connector(c.lane, c.next); c.inside = true; c.t = over;
            }
        } else c.t += ds;
        if (c.inside && c.t >= c.span.length) {
            c.s = c.t - c.span.length; c.lane = c.next; c.inside = false;
            c.runs = false;
            if (!onward(c)) c.next = LaneRef();
            c.want = edge(c.lane);
        }
        if (c.inside) {
            p = c.span.at(c.t); d = c.span.tangent(c.t);
            const float to = edge(c.next); c.side = moveTowards(c.side, to, 0.6f * dt);
        } else { p = m_net->lanePoint(c.lane, c.s); d = m_net->laneDirAt(c.lane, c.s); }
        const Vec3 r(d.z, 0, -d.x);
        const Vec3 to = p + normalizeSafe(r, Vec3(1, 0, 0)) * c.side;
        // The wheel points where he goes, which is not quite where the lane goes while he moves over.
        const Vec3 went = to - c.pos;
        if (lengthXZ(went) > 0.004f && dt > 0.0f && lengthXZ(went) < 3.0f) c.yaw = dampAngle(c.yaw, std::atan2(went.x, went.z), 9.0f, dt);
        c.pos = to;
        const float rate = dt > 0.0f ? wrapPi(c.yaw - was) / dt : 0.0f;
        c.lean = damp(c.lean, clampf(std::atan(rate * c.v / 9.81f), -0.35f, 0.35f), 6.0f, dt);
        ++i;
    }
}

void FlowBike::scene(EventScene& out, float seconds, float night) const {
    for (const FlowCyclist& c : m_all) {
        EventWagon w;
        w.kind = WagonKind::Courier; w.look = c.look;
        w.state.pos = c.pos; w.state.yaw = c.yaw;
        w.state.pitch = std::atan(Land::gradeAt(c.pos.x, c.pos.z, Vec3(std::sin(c.yaw), 0, std::cos(c.yaw))));
        // On one foot when he stands.
        w.state.lean = c.v < 0.2f ? 0.09f : c.lean;
        w.state.spin = c.turned / wagonSize(WagonKind::Courier).wheel; w.state.turn = c.turned / 0.95f;
        w.state.clock = seconds; w.state.lamps = night > 0.35f && c.nerve < 0.8f; w.state.brake = c.waits;
        out.wagons.push_back(w);
    }
}

void FlowBike::obstacles(std::vector<TrafficObstacle>& out) const {
    for (const FlowCyclist& c : m_all) {
        TrafficObstacle o;
        o.pos = c.pos; o.fwd = Vec3(std::sin(c.yaw), 0, std::cos(c.yaw)); o.vel = o.fwd * c.v;
        o.radius = 0.45f; o.mass = 85.0f; o.id = 930000 + (int)(c.id % 10000u);
        out.push_back(o);
    }
}

} // namespace pm
