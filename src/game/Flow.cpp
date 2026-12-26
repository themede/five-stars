#include "Flow.h"
#include "Traffic.h"
#include "Drivers.h"
#include "../world/NewYork.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>

namespace pm {

void Flow::init(RoadNet& net, WalkNet& walk, uint32_t seed, const CityFleet* fleet) {
    m_net = &net; m_walk = &walk; m_look = 0;
    lights.init(net);
    roads.init(net);
    route.init(net, roads);
    pilot.init(net, roads, route, seed);
    kerb.init(net, pilot, seed);
    narrow.init(net);
    jam.init(net, lights, route, seed);
    crash.init(net, seed);
    bike.init(net, seed);
    fare.init(net, seed);
    school.init(net, seed);
    cabby.init(seed);
    m_fleet = fleet;
    if (fleet) { bus.init(net, *fleet, seed); pilot.buses = &bus; }
    m_count.assign((size_t)net.laneCount(), 0);
    // Where whole trainloads of people come up at once every car stands and they go as they like.
    for (const Vec3& p : { Vec3(ny::kAvenueX[2], 0, ny::streetZ(10)), Vec3(ny::kAvenueX[1], 0, ny::streetZ(10)), Vec3(ny::kAvenueX[3], 0, ny::streetZ(7)) })
        for (int i = 0; i < net.nodeCount(); ++i) if (lengthXZ(net.node(i).pos - p) < 2.0f && net.node(i).signalled) lights.setAlone(i, true);
    if (enabled) net.setPlan(&lights);
}

// What a loop in the asphalt and a camera on the pole would tell each junction.
void Flow::sense(const FlowFeed& f) {
    std::fill(m_count.begin(), m_count.end(), (uint8_t)0);
    const Traffic& t = *f.traffic;
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        if (c.wrecked() || c.inJunction || c.speed > 1.5f || !c.lane.valid()) continue;
        const int n = m_net->nodeAhead(c.lane), ax = m_net->axisOf(c.lane.link);
        if (!m_net->node(n).signalled) continue;
        uint8_t& q = m_count[(size_t)m_net->laneId(c.lane)];
        if (q < 250) ++q;
        const bool leftWaits = c.intentTurn == -1 && m_net->laneLength(c.lane) - c.s < 34.0f;
        lights.sense(n, ax, (float)q, 0.0f, false);
        if (leftWaits) {
            float lefts = 0;
            for (int j : t.inLane(c.lane)) if (j >= 0 && j < t.count() && !t.car(j).inJunction && t.car(j).intentTurn == -1 && t.car(j).speed < 1.5f && m_net->laneLength(c.lane) - t.car(j).s < 34.0f) ++lefts;
            // One who has seen a whole green go by counts for two.
            const FlowTrip* trip = pilot.trip(c.id);
            if (trip && trip->stands > 20.0f) lefts += 1.0f;
            lights.sense(n, ax, 0.0f, lefts, false);
        }
    }
    m_net->linksNear(f.eye, 300.0f, m_near);
    for (int l : m_near)
        for (size_t k = 2 * (size_t)l; k < 2 * (size_t)l + 2 && (int)k < m_walk->crossingCount(); ++k) {
            const Crossing& x = m_walk->crossing((int)k);
            if (x.signalled && x.link == l && x.waiting > 0.0f) lights.sense(x.node, m_net->axisOf(l), 0.0f, 0.0f, true);
        }
}

void Flow::update(const FlowFeed& f, float dt) {
    if (!enabled || !m_net || !f.traffic) { if (f.traffic) f.traffic->cfg.thinks = false; return; }
    f.traffic->cfg.thinks = manners;
    lights.setHour(f.hour);
    if ((m_look -= dt) <= 0.0f) { m_look = 0.5f; sense(f); }
    kerb.update(*f.traffic, manners ? f.curb : nullptr, f.eye, f.seconds, f.hour, dt);
    pilot.update(*f.traffic, *f.drivers, f.seconds, f.hour, dt);
    m_seconds = f.seconds;
    if (!manners) return;
    m_eye = f.eye; m_rain = f.rain;
    if (f.fleet) { bus.update(*f.fleet, f.hour, dt); ride(f, dt); }
    bike.update(*f.traffic, f.obstacles, f.eye, f.hour, f.rain, dt);
    fare.update(*f.traffic, *f.drivers, f.eye, f.hour, f.rain, dt);
    if (f.service) school.update(*f.traffic, *f.service, f.eye, f.hour, dt);
    if (crashes) crash.update(*f.traffic, f.service, narrow, f.eye, dt);
    narrow.update(*f.traffic, f.obstacles, f.eye, dt);
    if (jams) jam.update(*f.traffic, f.obstacles, f.eye, f.seconds, dt);
}

float Flow::volume(float hour) {
    static const float at[13][2] = { { 0, .55f }, { 2, .32f }, { 4, .25f }, { 5.5f, .38f }, { 7, .8f }, { 8.5f, 1 }, { 10, .92f }, { 13, .9f }, { 16, .97f }, { 18.5f, 1 }, { 20.5f, .82f }, { 22.5f, .68f }, { 24, .55f } };
    hour = clampf(hour, 0.0f, 24.0f);
    for (int i = 1; i < 13; ++i) if (hour <= at[i][0]) return lerpf(at[i - 1][1], at[i][1], (hour - at[i - 1][0]) / (at[i][0] - at[i - 1][0]));
    return at[12][1];
}

void Flow::scene(EventScene& s, float night) const {
    if (!enabled || !manners) return;
    const float t = (float)std::fmod(m_seconds, 1000.0);
    jam.scene(s.people, s.noise);
    crash.scene(s, night, t);
    bike.scene(s, t, night);
    fare.scene(s);
    school.scene(s);
    if (m_fleet) bus.scene(s, *m_fleet, m_eye, night, m_rain);
    if (cabby.horn() && m_fleet && m_fleet->cabOut()) {
        EventNoise n; n.kind = CityVoiceKind::Horn; n.variant = 1; n.pos = m_fleet->cab().pos() + Vec3(0, 0.8f, 0); n.id = 0x0F10CAB0u;
        s.noise.push_back(n);
    }
}

// What the driver of the called cab sees of the road he is on.
void Flow::ride(const FlowFeed& f, float dt) {
    const LaneRider& c = f.fleet->cab();
    CabRideView v;
    v.pos = f.fleet->cabOut() ? c.pos() : Vec3(0, -500, 0);
    v.yaw = c.yaw(); v.speed = c.speed(); v.cab = (uint32_t)f.fleet->cabNumber();
    v.braking = dt > 0.0f ? std::max((m_cabSpeed - c.speed()) / dt, 0.0f) : 0.0f;
    m_cabSpeed = c.speed();
    v.hired = f.hired; v.aboard = f.aboard; v.arrived = f.arrived; v.red = c.heldByLight(); v.siren = f.siren;
    v.hour = f.hour; v.rain = f.rain; v.progress = f.progress; v.meter = f.meter; v.where = f.where;
    const Vec3 way(std::sin(v.yaw), 0, std::cos(v.yaw)), side(way.z, 0, -way.x);
    const auto before = [&](const Vec3& p, float far_, float wide) { const Vec3 e = p - v.pos; const float a = dot(e, way); return a > 0.0f && a < far_ && std::fabs(dot(e, side)) < wide; };
    if (v.aboard) {
        for (const FlowSite& s : crash.sites()) v.crash = v.crash || (s.left > 0 && before(s.pos, 40.0f, 9.0f));
        for (const FlowCyclist& b : bike.all()) v.cyclist = v.cyclist || before(b.pos, 14.0f, 2.8f);
        for (size_t i = 1; i < f.fleet->poses().size(); ++i) v.busAhead = v.busAhead || before(f.fleet->poses()[i].pos, 16.0f, 1.8f);
    }
    cabby.update(v, dt);
}

} // namespace pm
