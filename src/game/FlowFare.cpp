#include "FlowFare.h"
#include "Drivers.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {

void FlowFare::init(const RoadNet& net, uint32_t seed) { m_net = &net; m_men.clear(); m_cars.clear(); m_dice = seed * 668265263u | 1u; m_next = 2.0f; counts = Counts(); }

bool FlowFare::spot(const Vec3& near_, float least, float most_, LaneRef& l, float& s) {
    if (!m_net->spotNear(near_, least, most_, m_dice, l, s) || m_net->link(l.link).fast()) return false;
    l.index = m_net->lanesOn(l.link, l.dir) - 1;
    const float len = m_net->laneLength(l);
    // Not on a crossing, not in a queue's first places.
    if (len < 60.0f) return false;
    s = clampf(s, 14.0f, len - 26.0f);
    return true;
}

void FlowFare::place(FlowFareMan& m) const {
    const RoadLink& L = m_net->link(m.lane.link);
    const Vec3 r = m_net->laneRightAt(m.lane, m.s), mid = m_net->lanePoint(m.lane, m.s);
    const float edge = 0.5f * L.laneWidth + (L.parking > 0.0f ? 0.5f * L.parking : 0.0f);
    m.kerb = mid + r * (edge + 0.7f);
    m.kerb.y += 0.15f;
    m.door = mid + r * 1.35f - m_net->laneDirAt(m.lane, m.s) * 0.7f;
    m.door.y += Land::streetAt(m.door.x, m.door.z) - Land::streetAt(mid.x, mid.z);
}

void FlowFare::update(Traffic& t, const Drivers& d, const Vec3& eye, float hour, float rain, float dt) {
    // ---- who is taken, and for how long yet
    for (auto i = m_cars.begin(); i != m_cars.end();) { i->second.seen += dt; if (i->second.seen > 5.0f) i = m_cars.erase(i); else ++i; }
    const auto carOf = [&](uint32_t id) { for (int i = 0; i < t.count(); ++i) if (t.car(i).id == id) return i; return -1; };
    const auto busy = [&](uint32_t id) { for (const FlowFareMan& m : m_men) if (m.car == id && m.step != FlowFareMan::Leaves) return true; return false; };
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        const Driver* w = d.driver(c.id);
        if (!w || (w->kind != DriverKind::Cabbie && w->kind != DriverKind::HailRide)) continue;
        Car& k = m_cars[c.id];
        k.seen = 0.0f;
        if (k.fresh) { k.fresh = false; k.ride = roll() < 0.55f ? 20.0f + 160.0f * roll() : 0.0f; }          // some have been driving since before they were seen
        if (k.ride <= 0.0f) continue;
        k.ride = std::max(k.ride - dt, 0.02f);
        // There. Somewhere in this block, if there is still room to stop in it.
        if (k.ride > 0.03f || c.inJunction || c.wrecked() || !c.lane.valid() || busy(c.id) || (int)m_men.size() >= most + 3) continue;
        if (c.lane.index != m_net->lanesOn(c.lane.link, c.lane.dir) - 1 || m_net->link(c.lane.link).fast()) continue;
        const float len = m_net->laneLength(c.lane), at = std::max(c.s + 8.0f + c.speed * c.speed / 3.0f, 14.0f);
        if (at > len - 26.0f) continue;
        FlowFareMan m;
        m.step = FlowFareMan::GetsOut; m.car = c.id; m.seed = (uint32_t)(roll() * 1e9f) | 1u; m.lane = c.lane; m.s = at;
        place(m); m.pos = m.door;
        m_men.push_back(m);
    }
    // ---- who steps to the kerb
    const float many = clampf(0.5f + 0.9f * std::exp(-sq((hour - 18.5f) / 3.0f)) + 0.6f * std::exp(-sq((hour - 8.6f) / 1.5f)) + (hour > 22.0f || hour < 2.0f ? 0.5f : 0.0f) + 1.2f * saturate(rain * 2.0f), 0.0f, 2.4f);
    if ((m_next -= dt) <= 0.0f) {
        m_next = (9.0f + 14.0f * roll()) / many;
        int waiting = 0;
        for (const FlowFareMan& m : m_men) waiting += m.step <= FlowFareMan::Stopping;
        LaneRef l; float s;
        if (waiting < most && spot(eye, 28.0f, 110.0f, l, s)) {
            FlowFareMan m;
            m.phone = roll() < 0.45f; m.seed = (uint32_t)(roll() * 1e9f) | 1u; m.lane = l; m.s = s;
            place(m); m.pos = m.kerb;
            // Looks at what is coming.
            const Vec3 back = m_net->laneDirAt(l, s) * -1.0f;
            m.yaw = std::atan2(back.x, back.z);
            m_men.push_back(m); ++counts.came;
        }
    }
    for (size_t k = 0; k < m_men.size();) {
        FlowFareMan& m = m_men[k];
        m.clock += dt;
        const float off = lengthXZ(m.pos - eye);
        const int at = m.car ? carOf(m.car) : -1;
        bool over = off > 170.0f;
        const auto pull = [&](TrafficCar& c, float where) {
            c.order.stop = c.order.stop < 0.0f ? where : std::min(c.order.stop, where);
            c.order.blink = 1; c.order.on = false;
        };
        const auto walk = [&](const Vec3& to, float v) {
            const Vec3 e = Vec3(to.x - m.pos.x, 0, to.z - m.pos.z);
            const float left = lengthXZ(e), go = std::min(v * dt, left), high = Land::over(m.pos);
            if (left > 0.02f) { m.pos += e * (go / left); m.yaw = dampAngle(m.yaw, std::atan2(e.x, e.z), 8.0f, dt); m.travel += go; }
            m.pos.y = damp(high, Land::over(to), 6.0f, dt) + Land::streetAt(m.pos.x, m.pos.z);       // kerb or asphalt, up or down the hill
            m.speed = left > 0.02f ? v : 0.0f;
            return left < 0.08f;
        };
        switch (m.step) {
        case FlowFareMan::Waits: {
            m.waited += dt; m.speed = 0.0f;
            // The nearest free one that can still stop for him without standing on its nose.
            int best = -1; float least = 1e9f;
            for (int i : t.inLane(m.lane)) {
                if (i < 0 || i >= t.count()) continue;
                const TrafficCar& c = t.car(i);
                const Driver* w = d.driver(c.id);
                const float left = m.s - c.s;
                if (!w || c.wrecked() || c.inJunction || c.state != DriveState::Cruise || left < 5.0f + c.speed * c.speed / 3.2f || left > 85.0f) continue;
                if (w->kind != (m.phone ? DriverKind::HailRide : DriverKind::Cabbie) || taken(c.id) || busy(c.id)) continue;
                if (left < least) { least = left; best = i; }
            }
            if (best >= 0) { m.car = t.car(best).id; m.step = FlowFareMan::Stopping; m.clock = 0.0f; }
            else if (m.waited > 150.0f) { m.step = FlowFareMan::Leaves; m.clock = 0.0f; ++counts.gaveUp; }
            break;
        }
        case FlowFareMan::Stopping:
            m.waited += dt;
            if (at < 0 || t.car(at).wrecked() || !t.car(at).lane.sameLane(m.lane) || t.car(at).s > m.s + 2.5f || m.clock > 50.0f) { m.car = 0; m.step = FlowFareMan::Waits; m.clock = 0.0f; break; }
            pull(t.car(at), m.s);
            // It stands, perhaps a few metres short behind somebody: he walks to it.
            if (t.car(at).speed < 0.1f && m.s - t.car(at).s < 9.0f) {
                const float s = t.car(at).s;
                const Vec3 mid = m_net->lanePoint(m.lane, s);
                m.door = mid + m_net->laneRightAt(m.lane, s) * 1.35f - m_net->laneDirAt(m.lane, s) * 0.7f;
                m.door.y += Land::streetAt(m.door.x, m.door.z) - Land::streetAt(mid.x, mid.z);
                m.s = s; m.step = FlowFareMan::GetsIn; m.clock = 0.0f;
            }
            break;
        case FlowFareMan::GetsIn:
            if (at < 0 || t.car(at).wrecked()) { m.car = 0; m.step = FlowFareMan::Leaves; m.clock = 0.0f; break; }
            pull(t.car(at), m.s);
            if (walk(m.door, 1.5f) || m.clock > 12.0f) { m.step = FlowFareMan::Gone; m.clock = 0.0f; }
            break;
        case FlowFareMan::Gone:
            // The door, the address, the belt.
            if (at >= 0 && m.clock < 2.6f) { pull(t.car(at), m.s); break; }
            if (at >= 0) { m_cars[m.car].ride = 45.0f + 150.0f * roll(); ++counts.picked; counts.waited += m.waited; }
            over = true;
            break;
        case FlowFareMan::GetsOut:
            if (at < 0 || t.car(at).wrecked() || !t.car(at).lane.sameLane(m.lane)) { over = true; break; }
            pull(t.car(at), m.s);
            if (t.car(at).speed > 0.1f || m.s - t.car(at).s > 12.0f) { if (m.clock > 60.0f) over = true; else m.speed = -1.0f; break; }
            if (m.speed < 0.0f) {                                        // it has come to rest: pays, then opens the door
                m.speed = -1.0f; m.waited += dt;
                if (m.waited < 3.0f) break;
                m.s = t.car(at).s; place(m); m.pos = m.door; m.speed = 0.0f; m.clock = 0.0f;
                const Vec3 r = m_net->laneRightAt(m.lane, m.s); m.yaw = std::atan2(r.x, r.z);
                break;
            }
            if (walk(m.kerb, 1.3f) || m.clock > 9.0f) { m_cars[m.car].ride = 0.0f; ++counts.dropped; m.step = FlowFareMan::Leaves; m.clock = 0.0f; m.car = 0; }
            break;
        case FlowFareMan::Leaves: {
            // Along the pavement, one way or the other, until nobody would notice.
            const Vec3 way = m_net->laneDirAt(m.lane, m.s) * (m.seed & 2u ? 1.0f : -1.0f), in = m_net->laneRightAt(m.lane, m.s);
            const float len = m_net->laneLength(m.lane), gone = dot(m.pos - m.kerb, way), room = (m.seed & 2u ? len - m.s : m.s) - 9.0f;
            Vec3 to = m.kerb + way * (gone + 3.0f) + in * 1.1f;
            to.y += Land::streetAt(to.x, to.z) - Land::streetAt(m.kerb.x, m.kerb.z);
            if (gone < room) walk(to, 1.35f); else m.speed = 0.0f;
            over = over || (m.clock > 8.0f && off > 55.0f) || (m.clock > 90.0f && off > 30.0f);
            break;
        }
        }
        if (over) { m_men[k] = m_men.back(); m_men.pop_back(); } else ++k;
    }
}

void FlowFare::scene(EventScene& out) const {
    for (const FlowFareMan& m : m_men) {
        if (m.step == FlowFareMan::Gone || (m.step == FlowFareMan::GetsOut && m.speed < 0.0f)) continue;
        EventPerson p;
        p.pos = m.pos; p.yaw = m.yaw; p.seed = m.seed; p.travel = m.travel; p.speed = std::max(m.speed, 0.0f);
        if (m.speed > 0.1f) p.pose = EventPose::Walk;
        else if (m.step == FlowFareMan::Waits && !m.phone) { p.pose = EventPose::Signal; p.hold = Vec3(0, 1.5f, 9.0f); }
        else p.act = m.phone ? FolkAct::Phone : FolkAct::Stand;
        out.people.push_back(p);
    }
}

} // namespace pm
