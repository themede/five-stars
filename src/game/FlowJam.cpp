#include "FlowJam.h"
#include "FlowRoute.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {

const char* flowCauseName(FlowCause c) {
    static const char* const n[(int)FlowCause::Count] = { "nothing", "a light", "the street beyond is full", "people in the road", "somebody in the second row", "an accident", "road works", "a junction that has locked", "a bus" };
    return n[(int)c];
}

void FlowJam::init(const RoadNet& net, FlowLights& lights, FlowRoute& route, uint32_t seed) {
    m_net = &net; m_lights = &lights; m_route = &route;
    m_ways.assign((size_t)net.linkCount() * 2, FlowQueue());
    m_locks.assign((size_t)net.nodeCount(), Lock());
    m_officers.clear();
    m_clock = 0; m_worst = -1; m_dice = seed * 1597334677u | 1u;
    counts = Counts();
}

void FlowJam::look(Traffic& t, const std::vector<TrafficObstacle>* others, float dt) {
    const int n = t.count();
    // Whom each one waits for in the end.
    m_head.assign((size_t)n, -1);
    for (int i = 0; i < n; ++i) {
        int k = i, steps = 0;
        while (steps++ < 60) {
            const TrafficCar& c = t.car(k);
            if (c.sees.ahead < 0 || c.sees.ahead >= n || c.sees.gap > 9.0f || c.sees.ahead == k || t.car(c.sees.ahead).speed > 3.5f) break;
            k = c.sees.ahead;
        }
        m_head[(size_t)i] = k;
    }
    for (FlowQueue& q : m_ways) { q.cars = 0; q.from = -1; }
    std::vector<int> why((size_t)n, 0);
    const auto cause = [&](int h) {
        const TrafficCar& c = t.car(h);
        if (c.wrecked()) return FlowCause::Wreck;
        if (c.order.blink == 2 || c.will.shut) return FlowCause::SecondRow;
        if (c.inJunction && locked(c.node)) return FlowCause::Locked;
        if (c.sees.wall < 5.0f) {
            if (c.sees.wallCar) {
                if (others) for (const TrafficObstacle& o : *others) if (o.id == c.sees.wallId && o.vehicle) return o.halfLength > 5.0f ? FlowCause::Bus : FlowCause::SecondRow;
                return FlowCause::SecondRow;
            }
            return FlowCause::People;
        }
        if (c.sees.halt & HaltExit) return FlowCause::Full;
        if (c.sees.halt & (HaltCrossing | HaltTurn)) return FlowCause::People;
        if (c.sees.halt & HaltLight) return FlowCause::Light;
        return FlowCause::None;
    };
    std::vector<int> count((size_t)m_net->laneCount(), 0);
    for (int i = 0; i < n; ++i) {
        const TrafficCar& c = t.car(i);
        if (!c.lane.valid() || c.speed > 3.0f || c.inJunction || c.wrecked()) continue;
        const int w = FlowRoads::way(c.lane), k = ++count[(size_t)m_net->laneId(c.lane)];
        FlowQueue& q = m_ways[(size_t)w];
        if (k <= q.cars) continue;
        q.cars = k;
        const int h = m_head[(size_t)i];
        q.cause = cause(h);
        const int hw = t.car(h).lane.valid() ? FlowRoads::way(t.car(h).lane) : w;
        q.from = hw != w ? hw : -1;
    }
    m_worst = -1;
    int most = 7;
    for (int w = 0; w < (int)m_ways.size(); ++w) {
        FlowQueue& q = m_ways[(size_t)w];
        const bool jam = q.cars >= 8;
        if (jam) {
            if (q.since <= 0.0f) ++counts.jams;
            q.since += dt; counts.seconds += dt;
            counts.longest = std::max(counts.longest, q.cars);
            // Everybody hears of it: two seconds and a bit for each who stands there.
            m_route->stands(w, m_route->usual(w) + 2.4f * (float)q.cars);
            if (q.cars > most) { most = q.cars; m_worst = w; }
        } else if (q.since > 0.0f && q.cars < 5) { q.since = 0.0f; ++counts.dissolved; }
        if (q.cars == 0) q.cause = FlowCause::None;
    }
}

// Four tails in each other's way. One of them turns off where he can, or waits while the rest goes.
void FlowJam::unlock(Traffic& t, float dt) {
    std::vector<int> in(m_locks.size(), 0), moves(m_locks.size(), 0);
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        if (!c.inJunction || c.node < 0 || c.wrecked()) continue;
        ++in[(size_t)c.node];
        if (c.speed > 0.8f) ++moves[(size_t)c.node];
    }
    for (size_t k = 0; k < m_locks.size(); ++k) {
        Lock& l = m_locks[k];
        const bool was = l.since > kLocked;
        l.since = in[k] >= 2 && moves[k] == 0 ? l.since + dt : std::max(l.since - 4.0f * dt, 0.0f);
        if (l.since > kLocked && !was) ++counts.locks;
        l.stood = in[k] && !moves[k] ? l.stood + dt : 0.0f;
    }
    // Nobody drives into one that is locked, green or not.
    for (int i = 0; i < t.count(); ++i) {
        TrafficCar& c = t.car(i);
        c.order.keepOut = !c.inJunction && c.lane.valid() && locked(m_net->nodeAhead(c.lane));
        // Whoever is inside and held only by somebody of another road creeps on past him.
        c.order.pushOn = c.inJunction && locked(c.node) && c.sees.gap > 2.0f;
    }
}

void FlowJam::walk(float dt, const Vec3& eye) {
    // Wanted where a junction has been the head of long queues for a while: near enough to be seen, for
    // elsewhere it is only the pattern that changes.
    if ((int)m_officers.size() < mostOfficers) {
        int best = -1; float worst = 60.0f;
        for (int w = 0; w < (int)m_ways.size(); ++w) {
            const FlowQueue& q = m_ways[(size_t)w];
            if (q.since < 30.0f) continue;
            const int n = m_net->nodeAhead(FlowRoads::lane(w));
            if (!m_net->node(n).signalled || lengthXZ(m_net->node(n).pos - eye) > 260.0f) continue;
            bool there = false;
            for (const FlowOfficer& o : m_officers) there = there || o.node == n;
            const float bad = q.since + 3.0f * (float)q.cars + (locked(n) ? 200.0f : 0.0f);
            if (!there && bad > worst) { worst = bad; best = n; }
        }
        // One corner in three has somebody near enough to come.
        if (best >= 0 && roll() < 0.02f) {
            FlowOfficer o;
            const RoadNode& N = m_net->node(best);
            o.node = best; o.seed = (uint32_t)(roll() * 1e9f) | 1u;
            const float r = N.radius + 5.0f, sx = roll() < 0.5f ? -1.0f : 1.0f, sz = roll() < 0.5f ? -1.0f : 1.0f;
            o.from = o.pos = N.pos + Vec3(sx * r, 0.12f, sz * r);
            // On the corner, one step off the kerb line: in the middle every left turn would go through him.
            float hx = 3.5f, hz = 3.5f;
            for (int k = 0; k < N.legs; ++k) {
                const RoadLink& L = m_net->link(N.leg[k]);
                (std::fabs(L.dir.x) > 0.7f ? hz : hx) = std::max(std::fabs(L.dir.x) > 0.7f ? hz : hx, L.halfWidth());
            }
            o.to = N.pos + Vec3(sx * (hx + 0.55f), 0.12f, sz * (hz + 0.55f));
            o.from = o.to + Vec3(sx * 5.0f, 0.0f, sz * 0.6f);
            for (Vec3* p : { &o.to, &o.from }) p->y += Land::streetAt(p->x, p->z);
            o.pos = o.from;
            m_officers.push_back(o);
            ++counts.officers;
        }
    }
    for (size_t i = 0; i < m_officers.size();) {
        FlowOfficer& o = m_officers[i];
        o.clock += dt;
        const Vec3 goal = o.step == FlowOfficer::Going ? o.from : o.to, d = goal - o.pos;
        const float left = lengthXZ(d);
        if (o.step != FlowOfficer::Works) {
            o.speed = std::min(1.45f, left / std::max(dt, 1e-3f));
            if (left > 0.05f) { o.pos += Vec3(d.x, 0, d.z) * (o.speed * dt / left); o.yaw = std::atan2(d.x, d.z); o.travel += o.speed * dt; }
            o.pos.y = lerpf(Land::over(o.to), Land::over(o.from), saturate(lengthXZ(o.pos - o.to) / std::max(lengthXZ(o.from - o.to), 0.1f) * 4.0f - 3.0f)) + Land::streetAt(o.pos.x, o.pos.z);
            if (left < 0.1f) {
                if (o.step == FlowOfficer::Going) { m_officers.erase(m_officers.begin() + (ptrdiff_t)i); continue; }
                o.step = FlowOfficer::Works; o.clock = 0.0f; o.speed = 0.0f;
                m_lights->setPattern(o.node, FlowPattern::Hand);
            }
        } else {
            // He faces those he stops: across the road that has its turn.
            const int up = m_lights->axisUp(o.node);
            const RoadNode& N = m_net->node(o.node);
            for (int k = 0; k < N.legs && up >= 0; ++k)
                if (m_net->axisOf(N.leg[k]) != up) {
                    const RoadLink& L = m_net->link(N.leg[k]);
                    const Vec3 to = (L.a == o.node ? L.dir : L.dir * -1.0f);
                    o.yaw += clampf(wrapPi(std::atan2(to.x, to.z) - o.yaw), -2.6f * dt, 2.6f * dt);
                    break;
                }
            int stands = 0;
            for (int k = 0; k < N.legs; ++k) for (int dir = 0; dir < 2; ++dir) {
                const int w = N.leg[k] * 2 + dir;
                if (m_net->lanesOn(w / 2, dir) > 0 && m_net->nodeAhead(FlowRoads::lane(w)) == o.node) stands = std::max(stands, m_ways[(size_t)w].cars);
            }
            o.calm = stands < 6 ? o.calm + dt : 0.0f;
            if (o.calm > 25.0f || o.clock > 420.0f || lengthXZ(o.pos - eye) > 330.0f) { o.step = FlowOfficer::Going; m_lights->setPattern(o.node, FlowPattern::Wave); }
        }
        ++i;
    }
}

void FlowJam::update(Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye, double now, float dt) {
    m_now = now;
    if ((m_clock -= dt) <= 0.0f) { m_clock = 1.0f; look(t, others, 1.0f); }
    unlock(t, dt);
    walk(dt, eye);
}

void FlowJam::scene(std::vector<EventPerson>& people, std::vector<EventNoise>& noise) const {
    for (const FlowOfficer& o : m_officers) {
        EventPerson p;
        p.pos = o.pos; p.yaw = o.yaw; p.seed = o.seed; p.member = "the guard";
        if (o.step == FlowOfficer::Works) { p.pose = EventPose::Direct; p.hold = Vec3(0.3f, 1.3f, 6.0f); }
        else { p.pose = EventPose::Walk; p.travel = o.travel; p.speed = o.speed; }
        people.push_back(p);
    }
    (void)noise;
}


} // namespace pm
