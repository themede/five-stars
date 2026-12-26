// flow_city.h - the street as the game wires it: traffic with drivers, buses, the cab, the city's
// working vehicles and people at the crossings, without a device. Counts what the player would
// notice: how fast it goes, who stands for over a minute, who is hit, how long the cab takes.
// FLOW_OFF: compiled against the traffic as it was before stream `flow`, to compare with.
#pragma once
#include "drivers_run.h"
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/CityService.h"
#ifndef FLOW_OFF
#include "../src/game/Flow.h"
#include <map>
#include <mutex>
#endif
#include <cstring>
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>

#ifdef FLOW_OFF
#define FLOW_POISED(o) 0
#define FLOW_LIGHT(net, c) (net).light((c).node, (c).lane.link)
#else
#define FLOW_POISED(o) (int)(o).poised
#define FLOW_LIGHT(net, c) (net).lightFor((c).node, (c).lane.link, (c).intentTurn)
#endif

namespace pm {

struct FlowTally {
    double carSeconds = 0, speed = 0, still = 0, crossed = 0, seconds = 0;
    int    waits = 0, inside = 0, crashes = 0, persons = 0, reds = 0, bad = 0;      // inside: stood over 20 s in the middle of a junction
    int    busWaits = 0; double busSeconds = 0, busSpeed = 0;
    int    fares = 0, lost = 0; double fetch = 0, ride = 0, worstFetch = 0, worstRide = 0;
    double cost = 0, worst = 0, flow = 0, flowWorst = 0; long frames = 0;
    float  longest = 0;
    void add(const FlowTally& o) {
        carSeconds += o.carSeconds; speed += o.speed; still += o.still; crossed += o.crossed; seconds += o.seconds; waits += o.waits; inside += o.inside; crashes += o.crashes;
        persons += o.persons; reds += o.reds; bad += o.bad; busWaits += o.busWaits; busSeconds += o.busSeconds; busSpeed += o.busSpeed; fares += o.fares; lost += o.lost;
        fetch += o.fetch; ride += o.ride; worstFetch = std::max(worstFetch, o.worstFetch); worstRide = std::max(worstRide, o.worstRide); cost += o.cost; worst = std::max(worst, o.worst);
        flow += o.flow; flowWorst = std::max(flowWorst, o.flowWorst); frames += o.frames; longest = std::max(longest, o.longest);
    }
    double hours() const { return std::max(carSeconds / 3600.0, 1e-9); }
};

struct FlowCity : DriversRun {
    CityMap map;
    CityFleet fleet;
    CityService service;
    FlowTally got;
#ifndef FLOW_OFF
    Flow flow;
    bool thinks = true;                                      // false: the new code is there and switched off
    CurbCars curb;
    CurbFeed curbFeed;
    std::vector<CurbSight> sights;
    bool parks = true;
    static const NewYork& houses() { static NewYork c; static std::once_flag made; std::call_once(made, [] { c.build(roads()); }); return c; }
#endif
    bool cabs = true;
    int  rides = 0;                                          // 0 idle, 1 it is coming, 2 it drives
    float cabFor = 0, cabRest = 5;
    Vec3 stand, goal;
    struct Bus { float stood = 0; };
    std::vector<Bus> bus;
    std::unordered_map<uint32_t, float> inJ, stoodFor;
    std::unordered_map<uint32_t, double> hitAt;
    std::function<void(FlowCity&, const TrafficCar&, const char*)> tell;

    void start(const Vec3& at, uint32_t seed, float h, float wet = 0.0f) {
        begin(at, seed, h, wet);
        got = FlowTally();
        map.setRoads(&net);
        fleet.build(net, map, 3);
#ifndef FLOW_OFF
        flow.bus.init(net, fleet, seed);
#endif
        service.build(net, map, nullptr, &fleet, 0x5E21u + 7919u * seed);
        bus.assign(fleet.buses().size(), Bus());
#ifndef FLOW_OFF
        if (const char* e = std::getenv("FLOW_CYCLE")) for (float& c : flow.lights.cfg.cycle) c = (float)std::atof(e);
        flow.init(net, walk, seed, &fleet);
        flow.enabled = thinks;
        // FLOW_WITHOUT=lights,manners,routes: what each part does to the numbers.
        const char* no = std::getenv("FLOW_WITHOUT");
        if (!thinks || (no && std::strstr(no, "lights"))) net.setPlan(nullptr);
        parks = thinks && !(no && std::strstr(no, "kerb"));
        if (parks) { curb = CurbCars(); curb.survey(houses(), net); }
        flow.manners = !(no && std::strstr(no, "manners"));
        flow.jams = !(no && std::strstr(no, "jam")); flow.crashes = !(no && std::strstr(no, "crash"));
        flow.pilot.searchesPerFrame = no && std::strstr(no, "routes") ? 0 : 2;
#endif
    }

    void frame(float dt) {
        seconds += dt; yaw += 0.05f * dt; fwd = Vec3(std::sin(yaw), 0, std::cos(yaw)); hour += dt / 1200.0f;
        walk.decay(dt);
        cross(dt);
        for (int i = 0; i < traffic->count(); ++i) {
            const TrafficCar& c = traffic->car(i);
            fleet.watch(c.pos - Vec3(0, c.cgHeight, 0), c.wrecked() ? c.vel : c.forward() * c.speed, c.halfLength, c.halfWidth);
        }
        for (const Walker& w : feet) if (w.on) fleet.watch(where(w), walk.crossing(w.cross).axis * w.speed, 0.4f, 0.4f);
        service.seenBy(fleet);
        if (cabs) cab(dt);
        fleet.update(dt);
        service.seeTraffic(*traffic);
        service.seeFleet(fleet);
        for (const Walker& w : feet) if (w.on) service.seePerson(where(w), walk.crossing(w.cross).axis * w.speed);
        service.update(dt, std::fmod(hour, 24.0f), eye);
        in = own;
        for (const Walker& w : feet) if (w.on) { TrafficObstacle o; o.pos = where(w); o.vel = walk.crossing(w.cross).axis * w.speed; o.radius = 0.35f; o.id = 100000; in.push_back(o); }
        for (const FleetPose& p : fleet.poses()) {
            TrafficObstacle o; o.pos = p.pos; o.vel = p.forward() * p.speed; o.radius = 0.5f * std::max(2.0f * p.halfWidth, p.halfLength * 1.44f);
            o.vehicle = true; o.fwd = p.forward(); o.halfLength = p.halfLength; o.halfWidth = p.halfWidth; o.mass = p.mass; in.push_back(o);
        }
        service.obstacles(in);
#ifndef FLOW_OFF
        flow.obstacles(in);
#endif
#ifndef FLOW_OFF
        if (parks) {
            sights.clear();
            for (int i = 0; i < traffic->count(); ++i) { const TrafficCar& c = traffic->car(i); sights.push_back({ c.pos, c.wrecked() ? c.vel : c.forward() * c.speed, c.halfLength }); }
            for (const FleetPose& p : fleet.poses()) sights.push_back({ p.pos, p.forward() * p.speed, p.halfLength });
            curbFeed.day = day; curbFeed.hour = std::fmod(hour, 24.0f); curbFeed.eye = eye; curbFeed.look = fwd; curbFeed.player = eye; curbFeed.road = &sights;
            curb.update(curbFeed, dt);
            for (const CurbBlock& b : curb.blocks()) {
                TrafficObstacle o; o.pos = b.pos; o.vel = b.vel; o.fwd = b.fwd; o.halfLength = b.halfLength; o.halfWidth = b.halfWidth; o.radius = 0.5f * std::max(2.0f * b.halfWidth, b.halfLength * 1.44f); o.mass = 1500.0f; o.vehicle = true; in.push_back(o);
            }
        }
#endif
        feed.sirens.clear();
        for (const ServiceUnit& u : service.units()) if (u.siren && u.doing == ServiceDoing::Call) feed.sirens.push_back({ u.ride.pos(), u.ride.forward() * u.ride.speed() });
        drivers.obstacles(in);
        feed.seconds = seconds; feed.day = day; feed.hour = std::fmod(hour, 24.0f); feed.rain = rain; feed.eye = eye;
        driversSee(*traffic, net, feed.cars);
        drivers.update(feed, dt);
        driversTell(drivers, *traffic); driversFeet(drivers, *traffic, in);
        double mine = 0;
#ifndef FLOW_OFF
        { FlowFeed f; f.rain = rain; f.seconds = seconds; f.day = day; f.hour = std::fmod(hour, 24.0f); f.eye = eye; f.traffic = traffic.get(); f.fleet = &fleet; f.service = &service; f.drivers = &drivers; f.curb = parks ? &curb : nullptr; f.obstacles = &in;
          const double a = wallClock(); flow.update(f, dt); mine = wallClock() - a; }
#endif
        service.yield(*traffic, dt);
        traffic->setGrip(1.0f - 0.35f * rain); traffic->setRain(rain, rain);
        const double t0 = wallClock();
        traffic->update(dt, eye, fwd);
        const double t1 = wallClock();
        driversAfter(drivers, *traffic, in);
        got.cost += t1 - t0; got.worst = std::max(got.worst, t1 - t0); got.flow += mine; got.flowWorst = std::max(got.flowWorst, mine); ++got.frames;
        tallyUp(dt);
    }

    // The player calls a cab, gets in, and wants to be somewhere four hundred metres off.
    void cab(float dt) {
        if (rides == 0) {
            if ((cabRest -= dt) > 0) return;
            if (!fleet.callCab(eye + Vec3(8, 0, 0), eye + fwd * 110.0f, stand)) { cabRest = 3; return; }
            rides = 1; cabFor = 0; return;
        }
        cabFor += dt;
        if (!fleet.cab().arrived()) {
            if (fleet.cabStill() > 40.0f && rides == 1) { ++got.lost; fleet.loseCab(); rides = 0; cabRest = 2; }
            else if (cabFor > 420.0f) { ++got.lost; fleet.loseCab(); rides = 0; cabRest = 2; }
            return;
        }
        if (rides == 1) {
            got.fetch += cabFor; got.worstFetch = std::max(got.worstFetch, (double)cabFor); cabFor = 0;
            const float a = 6.2831853f * roll();
            goal = eye + Vec3(std::sin(a), 0, std::cos(a)) * 400.0f;
            float y; Vec3 at;
            if (!LaneRider::kerb(net, goal, at, y) || !fleet.sendCab(at)) { rides = 0; cabRest = 2; fleet.loseCab(); return; }
            rides = 2;
        } else { ++got.fares; got.ride += cabFor; got.worstRide = std::max(got.worstRide, (double)cabFor); rides = 0; cabRest = 4; fleet.loseCab(); }
    }

    long long lineAt[10] = {};                               // where the first of a queue stands: metres short of the line, from -1
    const char* trace = std::getenv("TRACE");
    double (*why)[4] = nullptr;
    std::map<std::string, double> things;
    std::string with;                                        // what tell() may add
    std::string met(const TrafficImpact& m) {
        char b[256] = "";
        if (m.other >= 0) { const TrafficCar& o = traffic->car(m.other); std::snprintf(b, sizeof b, "car %u at %.1f %.1f yaw %.2f v %.1f lane %d.%d.%d s %.1f inJ %d turn %d poised %d state %d", o.id, o.pos.x, o.pos.z, o.yaw, o.speed, o.lane.link, o.lane.dir, o.lane.index, o.s, o.inJunction, o.intentTurn, FLOW_POISED(o), (int)o.state); return b; }
        for (const FleetPose& p : fleet.poses()) if (lengthXZ(p.pos - m.point) < p.halfLength + 1.5f) { std::snprintf(b, sizeof b, "bus at %.1f %.1f yaw %.2f v %.1f", p.pos.x, p.pos.z, p.yaw, p.speed); return b; }
        for (const CityService::Box& q : service.boxes()) if (lengthXZ(q.pose.pos - m.point) < q.pose.halfLength + 1.5f) { std::snprintf(b, sizeof b, "%s at %.1f %.1f yaw %.2f v %.1f", wagonSize(service.units()[(size_t)q.unit].kind).name, q.pose.pos.x, q.pose.pos.z, q.pose.yaw, q.pose.speed); return b; }
        return "?";
    }

    void tallyUp(float dt) {
        got.seconds += dt;
        for (int i = 0; i < traffic->count(); ++i) {
            const TrafficCar& c = traffic->car(i);
            if (!std::isfinite(c.pos.x + c.pos.z + c.speed + c.yaw)) ++got.bad;
#ifndef FLOW_OFF
            if (const char* q = trace; q && (std::atoi(q) == (int)c.id || (std::strchr(q, ',') && std::atoi(std::strchr(q, ',') + 1) == (int)c.id)) && ((int)(seconds * 30) % 6 == 0) && (c.inJunction || net.laneLength(c.lane) - c.s < 25))
                std::printf("%7.2f car %u v %.2f inJ %d s %.1f toLine %.1f poised %d hold %.1f turn %d halt %d light %d/%d state %d lane %d.%d.%d shy %.1f ghost %.1f cap %.1f pace %.2f wall %.1f gap %.1f shut %d acc %.2f act %s\n", seconds, c.id, c.speed, c.inJunction, c.s, c.sees.toLine, c.poised, c.holdAt, c.intentTurn, c.sees.halt, (int)net.light(net.nodeAhead(c.lane), c.lane.link), (int)net.lightFor(net.nodeAhead(c.lane), c.lane.link, -1), (int)c.state, c.lane.link, c.lane.dir, c.lane.index, c.will.shy, c.will.ghost, c.will.cap, c.will.pace, c.sees.wall, c.sees.gap, (int)c.will.shut, c.accel, drivers.driver(c.id) ? driverActName(drivers.driver(c.id)->act) : "-");
#endif
            if (c.wrecked()) { stoodFor.erase(c.id); inJ.erase(c.id); continue; }
            got.carSeconds += dt; got.speed += c.speed * dt; got.still += c.speed < 0.3f ? dt : 0.0f;
#ifndef FLOW_OFF
            if (why && c.speed < 0.3f && !c.will.shut) {
                // Only the first of a queue has a reason of its own; the others wait for his.
                int first = i;
                for (int k = 0; k < 40; ++k) { const TrafficCar& q = traffic->car(first); if (q.sees.gap > 6.0f || q.sees.ahead < 0 || q.sees.ahead >= traffic->count() || q.wrecked()) break; first = q.sees.ahead; }
                const TrafficCar& c = traffic->car(first);
                const float gap = c.sees.gap;
                const Light l = c.inJunction ? Light::Green : net.lightFor(net.nodeAhead(c.lane), c.lane.link, c.intentTurn);
                if (first == i && c.speed < 0.05f && !c.inJunction && c.sees.gap > 6.0f && c.sees.halt == 1 && c.sees.toLine < 9.0f && net.lanesOn(c.lane.link, c.lane.dir) < 2) {
                    ++lineAt[std::max(0, std::min(9, (int)(c.sees.toLine + 1.0f)))];
                    if (tell && c.sees.toLine > 6.8f && c.sees.toLine < 7.9f && lineAt[8] % 400 == 1) {
                        with = "";
                        for (int j = 0; j < traffic->count(); ++j) { const TrafficCar& o = traffic->car(j); if (j != i && lengthXZ(o.pos - c.pos) < 10.0f) { char b[128]; std::snprintf(b, sizeof b, " [%u lane %d.%d.%d s %.1f inJ %d v %.1f st %d t %d]", o.id, o.lane.link, o.lane.dir, o.lane.index, o.s, o.inJunction, o.speed, (int)o.state, o.intentTurn); with += b; } }
                        tell(*this, c, "short"); with.clear();
                    }
                }
                const int k = c.wrecked() || c.will.shut ? 0 : c.sees.wall < 4.0f ? 11 : c.speed > 0.3f ? 12 : c.inJunction ? (c.poised ? 1 : gap < 4.0f ? 2 : 3) : gap < 4.5f ? 4 : (c.sees.halt & 1) ? 5 : c.sees.halt == 2 ? 6 : c.sees.halt == 4 ? 7 : c.sees.halt == 8 ? 8 : c.sees.halt == 16 ? 9 : l == Light::Red ? 5 : 10;
                why[k][std::max(0, std::min(3, c.intentTurn + 2))] += dt;
                if (k == 11 && std::getenv("THINGS")) {
                    // What it is that stands there: person, bus, van at work, car parked badly, bicycle, or another.
                    const Vec3 f = c.forward(); const char* what = c.sees.wallCar ? "car?" : c.sees.wallId == 100000 ? "person" : "thing"; float least = 1e9f; float v = 0;
                    const auto near_ = [&](const Vec3& p, const char* n, float hl, float sp) { const Vec3 e = p - c.pos; const float a = dot(e, f), q = std::fabs(e.x * f.z - e.z * f.x); if (a > 0 && a - hl < c.halfLength + 6 && q < 2.8f && a < least) { least = a; what = n; v = sp; } };
                    if (c.sees.wallCar) {
                        for (const FleetPose& p : fleet.poses()) near_(p.pos, "bus", p.halfLength, p.speed);
                        for (const CityService::Box& q : service.boxes()) near_(q.pose.pos, "service", q.pose.halfLength, q.pose.speed);
                        for (const CurbBlock& b : curb.blocks()) near_(b.pos, "kerb car", b.halfLength, 0.0f);
                    }
                    char b[96]; std::snprintf(b, sizeof b, "%-9s %s lanes %d turn %2d line %s", what, v > 0.3f ? "moves " : "stands", net.lanesOn(c.lane.link, c.lane.dir), c.intentTurn, c.inJunction ? "in" : c.sees.toLine < 24.0f ? "<24" : ">24");
                    things[b] += dt;
                    if (c.inJunction && c.sees.wallCar) {
                        std::string by = "?"; float d = 1e9f; float mv = 0;
                        const auto close = [&](const Vec3& p, const char* n, float sp) { const float e = lengthXZ(p - c.pos); if (e < d) { d = e; by = n; mv = sp; } };
                        for (const FleetPose& p : fleet.poses()) close(p.pos, "bus", p.speed);
                        for (const CityService::Box& q : service.boxes()) close(q.pose.pos, wagonSize(service.units()[(size_t)q.unit].kind).name, q.pose.speed);
                        for (const CurbBlock& b2 : curb.blocks()) close(b2.pos, "kerb", 0.0f);
                        for (const FlowCyclist& b2 : flow.bike.all()) close(b2.pos, "bike", b2.v);
                        char q[160];
                        if (std::getenv("LORRY") && (int)(seconds * 30) % 150 == 0) for (const CityService::Box& x : service.boxes()) if (lengthXZ(x.pose.pos - c.pos) < 14.0f) {
                            const auto& u = service.units()[(size_t)x.unit]; const Vec3 o = net.lanePoint(c.nextLane, 0), d = net.laneDirAt(c.nextLane, 0), r = net.laneRightAt(c.nextLane, 0);
                            std::printf("LORRY %6.1f node %d car %u s %.1f/%.1f exit %d.%d.%d of %d | %s unit %d doing %d wait %.1f v %.2f at s %.1f side %.1f half %.1f x %.1f trailer %d yaw %.2f stood %.1f\n", seconds, c.node, c.id, c.s, c.conn.length, c.nextLane.link, c.nextLane.dir, c.nextLane.index, net.lanesOn(c.nextLane.link, c.nextLane.dir),
                                wagonSize(u.kind).name, x.unit, (int)u.doing, u.wait, x.pose.speed, dot(x.pose.pos - o, d), dot(x.pose.pos - o, r), x.pose.halfLength, x.pose.halfWidth, x.trailer, x.pose.yaw, stoodFor[c.id]);
                        }
                        std::snprintf(q, sizeof q, "  IN node %d link %d->%d by %s %.0f m, id %d, moves %d", c.node, c.lane.link, c.nextLane.link, by.c_str(), d, c.sees.wallId, mv > 0.3f);
                        things[q] += dt;
                    }
                }
            }
#endif
            float& s = stoodFor[c.id];
            // One who has stopped because he wants to is not waiting.
            if (c.speed > 0.3f || c.will.shut) s = 0; else { const float was = s; s += dt; if (was <= 60.0f && s > 60.0f) { ++got.waits; if (tell) tell(*this, c, "waits"); } got.longest = std::max(got.longest, s); }
            const auto j = inJ.find(c.id);
            if (!c.inJunction) { if (j != inJ.end()) inJ.erase(j); continue; }
            if (j == inJ.end()) {
                ++got.crossed; inJ[c.id] = 0;
                if (net.node(c.node).signalled && FLOW_LIGHT(net, c) == Light::Red && c.s < 1.0f && c.speed > 1.0f) { ++got.reds; if (tell) tell(*this, c, "red"); }
            } else if (c.speed < 0.3f && !c.will.shut) { const float was = j->second; j->second += dt; if (was <= 20.0f && j->second > 20.0f) { ++got.inside; if (tell) tell(*this, c, "inside"); } }
        }
        if (stoodFor.size() > 2000) stoodFor.clear();
        for (const TrafficImpact& m : traffic->impacts()) {
            if (m.car < 0 || m.car >= traffic->count()) continue;
            const TrafficCar& c = traffic->car(m.car);
            if (m.obstacleId == 100000) { if (m.speed > 1.0f) { double& t = hitAt[c.id]; if (seconds - t > 3.0) { ++got.persons; if (tell) tell(*this, c, "person"); } t = seconds; } }
            else if (!m.soft && m.speed > 2.0f) { double& t = hitAt[c.id]; if (seconds - t > 3.0) { ++got.crashes; if (tell) { with = met(m); tell(*this, c, "crash"); with.clear(); } } t = seconds; if (m.other >= 0 && m.other < traffic->count()) hitAt[traffic->car(m.other).id] = seconds; }
        }
        for (size_t i = 0; i < bus.size(); ++i) {
            const CityFleet::Bus& b = fleet.buses()[i];
            if (b.atStop) { bus[i].stood = 0; continue; }
            got.busSeconds += dt; got.busSpeed += b.ride.speed() * dt;
            const float was = bus[i].stood;
            bus[i].stood = b.ride.speed() < 0.3f ? was + dt : 0.0f;
            if (was <= 60.0f && bus[i].stood > 60.0f) ++got.busWaits;
        }
    }
    void go(float secs, float dt) { for (int i = 0, n = (int)(secs / dt + 0.5f); i < n; ++i) frame(dt); }
};

struct TestPlace { const char* name; Vec3 at; float hour, rain; };
inline const std::vector<TestPlace>& flowPlaces() {
    static const std::vector<TestPlace> p = {
        { "midtown, five o'clock", Vec3(-60, 0, 0), 17.0f, 0.0f }, { "Broadway side, one o'clock", Vec3(200, 0, 160), 13.0f, 0.0f }, { "the east side, morning", Vec3(430, 0, -400), 8.4f, 0.0f },
        { "the west side in the rain", Vec3(-330, 0, -240), 13.0f, 0.8f }, { "Kings, evening", Vec3(2200, 0, 0), 20.0f, 0.0f }, { "midtown, two at night", Vec3(-60, 0, 320), 2.0f, 0.0f } };
    return p;
}
inline void flowHead() {
    std::printf("%-27s %5s %6s %6s | %6s %6s %6s %6s %5s | %5s %6s | %5s %5s %6s %6s | %6s %6s\n", "", "m/s", "still", "junc/m", "waits", "inside", "crash", "people", "reds", "bus", "waits", "fares", "lost", "fetch", "ride", "trafms", "flowms");
}
inline void flowLine(const char* n, const FlowTally& t) {
    const double h = t.hours();
    std::printf("%-27s %5.2f %6.3f %6.2f | %6.2f %6.2f %6.2f %6.2f %5.2f | %5.2f %6d | %5d %5d %6.0f %6.0f | %6.3f %6.3f\n", n, t.speed / std::max(t.carSeconds, 1.0), t.still / std::max(t.carSeconds, 1.0), 60 * t.crossed / std::max(t.carSeconds, 1.0),
        t.waits / h, t.inside / h, t.crashes / h, t.persons / h, t.reds / h, t.busSpeed / std::max(t.busSeconds, 1.0), t.busWaits, t.fares, t.lost, t.fetch / std::max(t.fares, 1), t.ride / std::max(t.fares, 1),
        1000 * t.cost / std::max(t.frames, 1L), 1000 * t.flow / std::max(t.frames, 1L));
    std::fflush(stdout);
}
}
