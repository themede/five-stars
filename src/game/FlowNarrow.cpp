#include "FlowNarrow.h"
#include "Traffic.h"
#include <algorithm>
#include <cmath>

namespace pm {

void FlowNarrow::init(const RoadNet& net) {
    m_net = &net; m_places.clear(); m_stood.clear(); m_round.clear(); m_clock = 0; counts = Counts();
}

void FlowNarrow::hold(int id, int link, int dir, float s0, float s1, float side, bool works) {
    for (FlowPlace& p : m_places) if (p.id == id) { p.s0 = s0; p.s1 = s1; p.side = side; p.quiet = 0.0f; return; }
    if (link < 0 || m_net->lanesOn(link, dir) != 1 || m_net->lanesOn(link, 1 - dir) != 1) return;
    FlowPlace p;
    p.link = link; p.dir = dir; p.s0 = s0; p.s1 = s1; p.side = side; p.id = id; p.works = works;
    m_places.push_back(p);
    ++counts.places;
}

void FlowNarrow::release(int id) {
    for (FlowPlace& p : m_places) if (p.id == id) p.quiet = 1e6f;
}

void FlowNarrow::note(int link, int dir, float s0, float s1, float side) {
    const float len = m_net->laneLength({ link, dir, 0 });
    // Without room to steer out and back in there is no way round; at the corner everybody waits.
    if (s0 < kBefore + 9.0f || s1 + kAfter + 8.0f > len || side > m_net->laneWidth({ link, dir, 0 }) + 0.9f) return;
    for (FlowPlace& p : m_places) {
        if (p.link != link) continue;
        // Close behind one another they are one place. On both sides of the road there is no way through.
        const float a = p.dir == dir ? p.s0 : len - p.s1, b = p.dir == dir ? p.s1 : len - p.s0;
        if (s0 > b + kBefore + kAfter + 6.0f || s1 < a - kBefore - kAfter - 6.0f) continue;
        if (p.dir != dir) return;
        if (p.id) { p.quiet = 0.0f; return; }
        // Grows at once, shrinks only by going away.
        p.s0 = std::min(p.s0, s0); p.s1 = std::max(p.s1, s1); p.side = std::max(p.side, side); p.quiet = 0.0f;
        return;
    }
    FlowPlace p;
    p.link = link; p.dir = dir; p.s0 = s0; p.s1 = s1; p.side = side;
    m_places.push_back(p);
    ++counts.places;
}

void FlowNarrow::find(const Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye) {
    const float dt = 0.5f;
    for (Stood& s : m_stood) s.seen = false;
    // What has stood still in one place for a few seconds, and is wide enough to be in the way.
    const auto stands = [&](int id, const Vec3& at) {
        for (Stood& s : m_stood) if (s.id == id) {
            if (lengthXZ(s.at - at) > 0.5f) { s.at = at; s.since = 0.0f; }
            s.since += dt; s.seen = true;
            return s.since;
        }
        m_stood.push_back({ id, at, 0.0f, true });
        return 0.0f;
    };
    const auto block = [&](const Vec3& pos, const Vec3& fwd, float hl, float hw, int link, int dir) {
        const LaneRef lane{ link, dir, 0 };
        const Vec3 zero = m_net->lanePoint(lane, 0.0f), d = m_net->laneDirAt(lane, 0.0f), r = m_net->laneRightAt(lane, 0.0f);
        const float c = std::fabs(dot(fwd, d)), q = std::fabs(dot(fwd, r)), along = hl * c + hw * q, wide = hl * q + hw * c;
        const float s = dot(pos - zero, d), side = dot(pos - zero, r);
        // Its left flank, and a car of ordinary width with a hand between.
        const float off = -(side - wide) + 0.98f + 0.35f;
        if (side - wide > 0.98f + 0.2f || side + wide < -1.3f) return;                // beside the lane
        note(link, dir, s - along, s + along, std::max(off, 0.4f));
    };
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        if (!c.lane.valid() || c.inJunction || m_net->link(c.lane.link).fast()) continue;
        if (m_net->lanesOn(c.lane.link, c.lane.dir) != 1 || m_net->lanesOn(c.lane.link, 1 - c.lane.dir) != 1) continue;
        const bool stays = c.wrecked() ? lengthXZ(c.vel) < 0.1f && c.wreckAge > 4.0f : c.order.blink == 2 && c.speed < 0.1f;
        if (!stays || stands((int)c.id, c.pos) < 2.0f) continue;
        block(c.pos, c.forward(), c.halfLength, c.halfWidth, c.lane.link, c.lane.dir);
    }
    if (others)
        for (const TrafficObstacle& o : *others) {
            if (!o.vehicle || o.halfLength <= 0.0f || lengthXZ(o.vel) > 0.1f || lengthXZ(o.pos - eye) > 240.0f) continue;
            // Not all of them have a number; one that stands is known by where it stands.
            const int id = -2 - (int)(((uint32_t)(int)std::lround(o.pos.x * 2.0f) * 73856093u ^ (uint32_t)(int)std::lround(o.pos.z * 2.0f) * 19349663u) & 0x3FFFFFFFu);
            // A lorry that only waits for a light is not a lorry that unloads. Ten seconds with a free road ahead of
            // it would tell; a cycle of the lights is the simple way to be sure, unless it says so itself.
            if (stands(id, o.pos) < (o.stays ? 2.0f : 28.0f)) continue;
            LaneRef lane;
            m_net->linksNear(o.pos, 9.0f, m_near);
            for (int l : m_near) {
                if (m_net->lanesOn(l, 0) != 1 || m_net->lanesOn(l, 1) != 1 || m_net->link(l).fast()) continue;
                float at, side;
                m_net->project(l, o.pos, at, side);
                if (std::fabs(side) < 5.5f && at > m_net->link(l).trim[0] && at < m_net->link(l).length - m_net->link(l).trim[1]) lane = { l, dot(o.fwd, m_net->link(l).dir) > 0 ? 0 : 1, 0 };
            }
            if (!lane.valid()) continue;
            block(o.pos, o.fwd, o.halfLength > 0 ? o.halfLength : o.radius, o.halfWidth > 0 ? o.halfWidth : o.radius, lane.link, lane.dir);
        }
    for (size_t i = 0; i < m_stood.size();) if (!m_stood[i].seen) { m_stood[i] = m_stood.back(); m_stood.pop_back(); } else ++i;
}

void FlowNarrow::update(Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye, float dt) {
    if ((m_clock -= dt) <= 0.0f) { m_clock = 0.5f; find(t, others, eye); }
    for (int i = 0; i < t.count(); ++i) { TrafficCar& c = t.car(i); c.order.around = 0.0f; }
    if (m_places.empty()) { m_round.clear(); return; }
    std::vector<uint32_t> round;
    for (size_t k = 0; k < m_places.size();) {
        FlowPlace& p = m_places[k];
        p.age += dt; p.quiet += dt; p.turnFor += dt;
        counts.longest = std::max(counts.longest, p.age);
        const float len = m_net->laneLength({ p.link, p.dir, 0 });
        const float in0 = p.s0 - kBefore, out0 = p.s1 + kAfter;                      // of the blocked lane
        int there[2] = { 0, 0 };                                                     // inside, by direction
        p.waits[0] = p.waits[1] = 0;
        int first[2] = { -1, -1 }; float best[2] = { 1e9f, 1e9f };
        const auto who = [&](const TrafficCar& c, int& a, float& s) {
            if (!c.lane.valid() || c.lane.link != p.link || c.wrecked() || c.inJunction) return false;
            a = c.lane.dir == p.dir ? 0 : 1;
            s = a == 0 ? c.s : c.s - (len - out0) + in0;                             // the same numbers for both: in0 is where it begins
            return true;
        };
        for (int i = 0; i < t.count(); ++i) {
            const TrafficCar& c = t.car(i);
            int a; float s;
            if (!who(c, a, s)) continue;
            const float nose = s + c.halfLength;
            if (nose > in0 + 0.6f && s - c.halfLength < in0 + (out0 - in0)) {
                // Whoever is the obstacle himself does not count.
                if (a == 0 && (c.will.shut || c.order.blink == 2) && c.speed < 0.1f) continue;
                // Bumper to bumper with it: he cannot get out, and nobody waits for him.
                if (a == 0 && c.speed < 0.1f && nose < p.s0 && nose > p.s0 - 1.3f && std::fabs(c.lateral) < 0.3f) continue;
                ++there[a];
            } else if (nose <= in0 + 0.6f && in0 - nose < 45.0f) {
                ++p.waits[a];
                if (in0 - nose < best[a]) { best[a] = in0 - nose; first[a] = i; }
            }
        }
        if (p.quiet > 1.5f && !there[0] && !there[1]) { m_places[k] = m_places.back(); m_places.pop_back(); continue; }
        const bool over = p.quiet > 1.5f;
        // Turns: as long as somebody comes and it has not been too long; then the others'.
        const int me = p.turn, they = 1 - me;
        const float turnMost = p.works ? 26.0f : 14.0f;
        if ((p.waits[they] && (p.turnFor > turnMost || !p.waits[me])) && p.turnFor > 2.5f) { p.turn = they; p.turnFor = 0.0f; ++counts.turns; }
        for (int i = 0; i < t.count(); ++i) {
            TrafficCar& c = t.car(i);
            int a; float s;
            if (!who(c, a, s)) continue;
            const float nose = s + c.halfLength;
            const bool inside = nose > in0 + 0.6f && s - c.halfLength < out0;
            const bool was = std::find(m_round.begin(), m_round.end(), c.id) != m_round.end();
            const bool itself = a == 0 && (c.will.shut || c.order.blink == 2) && c.speed < 0.1f;
            if (inside && !itself) {
                // On its way past: out, along, and back in time.
                // Those who had driven up to it before there were turns go when nobody comes, with more wheel.
                if (a == 0) {
                    const bool can = was || (nose < p.s0 - 1.3f && there[1] == 0);
                    if (can && s < p.s1 + 0.5f) { c.order.around = -p.side; c.order.aroundTo = p.s1; }
                    if (can) { round.push_back(c.id); if (!was) { ++p.went; ++counts.round; } }
                }
                continue;
            }
            if (nose > in0 + 0.6f || over) continue;
            // Before it. Their turn, the others are through, and there is room to come out at the far end.
            bool go = p.turn == a && there[1 - a] == 0;
            // Buses and lorries of the town know nothing of turns: nobody drives out at one.
            if (go && a == 0 && nose > in0 - 6.0f && others) {
                const Vec3 zero = m_net->lanePoint({ p.link, p.dir, 0 }, 0.0f), d = m_net->laneDirAt({ p.link, p.dir, 0 }, 0.0f);
                for (const TrafficObstacle& o : *others) {
                    if (!o.vehicle || dot(o.vel, d) > -0.4f) continue;
                    const Vec3 e = o.pos - zero;
                    const float at = dot(e, d);
                    if (std::fabs(e.x * d.z - e.z * d.x) < 7.0f && at > in0 && at < out0 + 9.0f * -dot(o.vel, d) + 12.0f) go = false;
                }
            }
            if (go && a == 0 && i == first[0]) {
                for (int j : t.inLane(c.lane)) {
                    if (j < 0 || j >= t.count() || j == i) continue;
                    const TrafficCar& o = t.car(j);
                    if (o.wrecked() || (o.will.shut && o.s < p.s1)) continue;
                    if (o.s > p.s1 && o.s - o.halfLength < out0 + 2.0f * c.halfLength + 2.0f && o.speed < 2.0f) go = false;       // the queue at the light reaches back to here
                }
            }
            if (!go) {
                const float line = (a == 0 ? in0 : in0 - in0 + (len - out0)) - c.halfLength;
                if (c.order.stop < 0.0f || line < c.order.stop) c.order.stop = std::max(line, 0.1f);
                c.order.waits = true;
            } else if (a == 0) { c.order.around = nose > in0 - 2.0f ? -p.side : 0.0f; c.order.aroundTo = p.s1; if (nose > in0 - 0.5f) { round.push_back(c.id); if (!was) { ++p.went; ++counts.round; } } }
        }
        ++k;
    }
    m_round.swap(round);
}

} // namespace pm
