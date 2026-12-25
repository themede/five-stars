// drivers_run.h - the district's roads with 260 cars on them, people at the crossings and,
// where it is asked for, Drivers at the wheel. DRIVERS_OFF: Traffic by itself, to compare with.
#pragma once
#include "../src/world/NewYork.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#ifdef DRIVERS_OFF
#include "../src/game/Traffic.h"
#else
#include "../src/game/Traffic.h"
#include "../src/game/DriversTraffic.h"
#endif
#include "../src/game/CurbCarsRoad.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <unordered_map>
namespace pm {
inline double wallClock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct RoadTally {
    double seconds = 0, speed = 0, stood = 0, carSeconds = 0, crossed = 0, cost = 0, ownCost = 0, worstCost = 0;
    int    frames = 0, wrecks = 0, reds = 0, overlaps = 0, persons = 0, bad = 0, stuck = 0, born = 0;
    float  longest = 0.0f;                                   // the longest anybody stood
    void add(const RoadTally& o) {
        seconds += o.seconds; speed += o.speed; stood += o.stood; carSeconds += o.carSeconds; crossed += o.crossed; cost += o.cost; ownCost += o.ownCost;
        worstCost = std::max(worstCost, o.worstCost); frames += o.frames; wrecks += o.wrecks; reds += o.reds; overlaps += o.overlaps; persons += o.persons;
        bad += o.bad; stuck += o.stuck; born += o.born; longest = std::max(longest, o.longest);
    }
    double mean() const { return carSeconds > 0 ? speed / carSeconds : 0; }
    double still() const { return carSeconds > 0 ? stood / carSeconds : 0; }
    double through() const { return carSeconds > 0 ? 60.0 * crossed / carSeconds : 0; }          // junctions a car gets past in a minute
};

struct DriversRun {
    static const char* reds() { static size_t n = 0; static char b[32] = ""; static const bool have = getenv_s(&n, b, sizeof b, "REDS") == 0 && n > 0; return have ? b : nullptr; }      // REDS=1: who went over a red; REDS=<car>: its last metres
    static RoadNet& roads() { static RoadNet net; static bool made = false; if (!made) { made = true; NewYork::layRoads(net); } return net; }
    RoadNet  net = roads();
    WalkNet  walk;
    std::unique_ptr<Traffic> traffic;
    std::vector<TrafficObstacle> in;                         // what else is in the road; the test's own first
    std::vector<TrafficObstacle> own;
    Vec3 eye, fwd = Vec3(0, 0, 1);
    float hour = 17.0f, rain = 0.0f, yaw = 0.0f;
    int   day = 1;
    double seconds = 0;
    uint32_t dice = 1;
    bool  walkers = true;
#ifndef DRIVERS_OFF
    Drivers drivers;
    DriverFeed feed;
#endif
    struct Known { float stood = 0; int node = -1; bool was = false, wreck = false; bool seen = false; };
    std::unordered_map<int, Known> known;                    // by id, or by place in the list
    struct Walker { int cross; float at, speed, wait; bool on; };
    std::vector<Walker> feet;
    std::vector<int> near_;
    RoadTally tally;

    float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (float)(dice >> 8) / 16777216.0f; }

    void begin(const Vec3& at, uint32_t seed, float hour_ = 17.0f, float rain_ = 0.0f, int cars = -1) {
        eye = at; hour = hour_; rain = rain_; dice = seed * 2654435761u | 1u; seconds = 100.0; tally = RoadTally(); known.clear(); feet.clear();
        walk.build(net);
        traffic = std::make_unique<Traffic>();
        const NewYorkSettings s;
        traffic->cfg.maxCars = cars >= 0 ? cars : s.traffic; traffic->cfg.spawnMin = s.trafficMin; traffic->cfg.spawnMax = s.trafficMax;
        traffic->cfg.despawn = s.trafficDrop; traffic->cfg.behind = s.trafficMax + 20.0f; traffic->cfg.popDist = 220.0f; traffic->cfg.room = s.trafficRoom;
        traffic->dress = [this](uint32_t sd, TrafficCar& c) { const CurbRoadCar b = curbRoadCar(sd, hour); c.model = (int)b.model; c.modelLook = b.look; c.paint = b.paint;
            c.kind = curbKind(b.model); return curbChassis(b.model); };
        traffic->init(&net, seed * 7919u + 13u);
        traffic->setCrossings(&walk.crossings());
        traffic->setObstacles(&in);
        traffic->prime(eye);
#ifndef DRIVERS_OFF
        drivers.init(&net, seed);
#endif
        near_.clear();
        for (int i = 0; i < walk.crossingCount(); ++i) if (lengthXZ(walk.crossing(i).mid - eye) < 260.0f && walk.crossing(i).signalled) near_.push_back(i);
        // as many as Folk has near the eye, who cross at lights only
        for (int i = 0; i < 40 && !near_.empty(); ++i) feet.push_back({ near_[(size_t)(roll() * (float)near_.size())], 0.0f, 1.1f + 0.5f * roll(), 12.0f * roll(), false });
    }

    // People who cross when the light is theirs, or where there is none, when nothing comes or somebody stops.
    void cross(float dt) {
        for (Walker& w : feet) {
            Crossing& x = walk.crossing(w.cross);
            if (!w.on) {
                if ((w.wait -= dt) > 0.0f) continue;
                x.waiting = 0.4f;
                bool go = false;
                if (x.signalled) go = net.light(x.node, x.link) == Light::Red && net.lightRemaining(x.node, x.link) > x.length / w.speed + 1.0f;
                else {
                    go = true;
                    for (int i = 0; i < traffic->count() && go; ++i) {
                        const TrafficCar& c = traffic->car(i);
                        const Vec3 e = x.mid - c.pos; const float d = dot(e, c.forward());
                        if (d > -c.halfLength && lengthXZ(e) < 45.0f && std::fabs(cross_(e, c.forward())) < 6.0f && d - c.halfLength < c.speed * x.length / w.speed + c.speed * c.speed / 7.0f + 0.5f &&
                            c.speed > 0.25f) go = false;
                        if (std::fabs(d) < c.halfLength + 1.2f && std::fabs(cross_(e, c.forward())) < 6.0f) go = false;
                    }
                }
                if (go) { w.on = true; w.at = 0.0f; }
            }
            if (w.on) {
                w.at += w.speed * dt; x.occupied = 0.5f;
                if (w.at > x.length) { w.on = false; w.wait = 2.0f + 14.0f * roll(); w.cross = near_[(size_t)(roll() * (float)near_.size())]; }
            }
        }
    }
    static float cross_(const Vec3& a, const Vec3& f) { return a.x * f.z - a.z * f.x; }
    Vec3 where(const Walker& w) const { const Crossing& x = walk.crossing(w.cross); return x.mid + x.axis * (w.at - 0.5f * x.length); }

    void step(float dt) {
        seconds += dt; yaw += 0.05f * dt; fwd = Vec3(std::sin(yaw), 0, std::cos(yaw));
        walk.decay(dt);
        if (walkers) cross(dt);
        in = own;
        if (walkers) for (const Walker& w : feet) if (w.on) { TrafficObstacle o; o.pos = where(w); o.vel = walk.crossing(w.cross).axis * w.speed; o.radius = 0.35f; o.id = 100000; in.push_back(o); }
        const double t0 = wallClock();
#ifndef DRIVERS_OFF
        drivers.obstacles(in);
        feed.seconds = seconds; feed.day = day; feed.hour = hour; feed.rain = rain; feed.eye = eye;
        driversSee(*traffic, net, feed.cars);
        drivers.update(feed, dt);
        driversTell(drivers, *traffic); driversFeet(drivers, *traffic, in);
#endif
        const double t1 = wallClock();
        traffic->update(dt, eye, fwd);
        const double t2 = wallClock();
#ifndef DRIVERS_OFF
        driversAfter(drivers, *traffic, in);
#endif
        const double t3 = wallClock();
        const double mine = t1 - t0 + t3 - t2;
        tally.cost += t2 - t1; tally.ownCost += mine; tally.worstCost = std::max(tally.worstCost, mine);
        count(dt);
    }

    void count(float dt) {
        tally.seconds += dt; ++tally.frames;
        for (auto& k : known) k.second.seen = false;
        const int n = traffic->count();
        for (int i = 0; i < n; ++i) {
            const TrafficCar& c = traffic->car(i);
#ifdef DRIVERS_OFF
            const int id = (int)(c.temper * 1e6f) ^ (int)(c.reaction * 3e7f);       // it has no name, but nobody else has these two numbers
#else
            const int id = (int)c.id;
#endif
            const bool fresh = !known.count(id);
            Known& k = known[id];
            k.seen = true;
            tally.born += fresh;
            if (!std::isfinite(c.pos.x + c.pos.z + c.speed + c.yaw)) ++tally.bad;
            if (c.wrecked()) { if (!k.wreck) { ++tally.wrecks; k.wreck = true; } continue; }
            k.wreck = false;
            tally.carSeconds += dt; tally.speed += c.speed * dt; tally.stood += c.speed < 0.3f ? dt : 0.0f;
            k.stood = c.speed < 0.3f ? k.stood + dt : 0.0f;
            if (k.stood > 90.0f && k.stood - dt <= 90.0f) ++tally.stuck;
            tally.longest = std::max(tally.longest, k.stood);
            if (c.inJunction && !k.was) {
                ++tally.crossed;
                if (net.node(c.node).signalled && net.light(c.node, c.lane.link) == Light::Red && c.s < 1.0f) {
                    const float all = net.signals.green + net.signals.yellow + 2.0f * net.signals.allRed;
                    if (all - net.lightRemaining(c.node, c.lane.link) > 0.7f) { ++tally.reds; if (reds()) std::printf("red: car %d at %.1f s, v %.1f, half %.1f, red for %.1f s, stood %.1f s before, limit %.0f, turn %d, crossings busy %d\n", id, tally.seconds, c.speed, c.halfLength, all - net.lightRemaining(c.node, c.lane.link), k.stood, net.link(c.lane.link).speed, c.intentTurn, c.reckless); }
                }
            }
            k.was = c.inJunction;
#ifndef DRIVERS_OFF
            { const Driver* d = drivers.driver(c.id); if (d && reds() && std::atoi(reds()) == id && !c.inJunction && c.sees.toLine < 8.0f && tally.frames % 14 == 0) std::printf("   %.1f s: %s, %s, v %.2f, to line %.2f, halt %d, green %d, reckless %d, shy %.1f, light %d, %s\n", tally.seconds, driverWays(d->kind).name, driverActName(d->act), c.speed, c.sees.toLine, c.sees.halt, c.sees.green, c.reckless, c.will.shy, (int)net.light(net.nodeAhead(c.lane), c.lane.link), d->why.c_str()); }
#endif
        }
        for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) {
            const TrafficCar& a = traffic->car(i); const TrafficCar& b = traffic->car(j);
            if (std::fabs(a.pos.x - b.pos.x) > 3.0f || std::fabs(a.pos.z - b.pos.z) > 3.0f || std::fabs(a.pos.y - b.pos.y) > 3.0f) continue;
            if (lengthXZ(b.pos - a.pos) < 0.9f * (a.halfWidth + b.halfWidth)) ++tally.overlaps;
        }
        for (const TrafficImpact& m : traffic->impacts()) tally.persons += m.obstacleId >= 100000 && m.speed > 1.0f;
        for (auto i = known.begin(); i != known.end();) if (!i->second.seen) i = known.erase(i); else ++i;
    }
    void run(float secs, float dt) { for (int i = 0, n = (int)(secs / dt + 0.5f); i < n; ++i) step(dt); }
};
}
