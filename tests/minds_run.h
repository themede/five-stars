// minds_run.h - the district with its traffic, its buses and its people, run without a picture.
#pragma once
#include "folk_city.h"
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/Minds.h"
#include "../src/game/MindsBids.h"
#include "../src/game/MindsRegulars.h"
#include "../src/game/SoulKnownFrom.h"
#include "../src/game/SoulLegs.h"
#include "../src/game/Traffic.h"
#include "../src/world/Sidewalks.h"
#include <memory>
namespace pm {
struct MindsRun {
    RoadNet roads; NewYork city; NyDetail detail; StandTops tops; WalkNet walk; CityMap map; CityFleet fleet;
    std::unique_ptr<Traffic> traffic;
    Minds minds;
    Souls souls; SoulLegs legs;
    bool withSouls = false;                                   // to be said before build()
    MindFeed f;
    std::vector<MindCar> cars; std::vector<MindBus> buses; std::vector<MindSight> sights; std::vector<MindKeep> keeps; std::vector<MindBid> bids;
    float clockSpeed = 0.0f;                                  // hours a second
    float turn = 0.05f;                                       // the eye looks round, rad/s
    float yaw = 0.0f;
    std::vector<TrafficObstacle> block;
    bool withCars = true;
    void build() {
        NewYork::layRoads(roads);
        city.build(roads);
        buildNyParts(city, roads, detail);
        city.addSolids(detail.solids);
        city.addUnder(detail.cuts, detail.vaults);
        city.standTops(tops);
        walk.build(roads);
        map.setRoads(&roads);
        fleet.build(roads, map);
        minds.init(city, roads, walk, tops, detail, &fleet);
        f.seconds = 1000.0;
        if (withSouls) {
            souls.init(SoulGround::of(minds.places(), minds.net()), 0x50A15u, {}, soulsKnownFrom(minds.regulars(), minds.places()));
            legs.init(souls, minds.net(), minds.places());
            minds.setLegs(&legs);
        }
    }
    SoulFeed soulFeed() const { SoulFeed s; s.day = f.day; s.hour = f.hour; s.year = 290; s.rain = f.rain; s.degrees = f.degrees; return s; }
    void go(const Vec3& eye, float hour, float rain = 0.0f, uint32_t seed = 1) {
        f.eye = eye; f.player = Vec3(eye.x, 0, eye.z); f.afoot = false; f.hour = hour; f.rain = rain;
        f.cars = withCars ? &cars : nullptr; f.buses = &buses; f.sights = &sights; f.keeps = &keeps; f.bids = &bids;
        sights.clear(); keeps.clear(); bids.clear();
        if (withCars) {
            traffic = std::make_unique<Traffic>();
            traffic->init(&roads, seed);
            traffic->setCrossings(&walk.crossings());
            traffic->setObstacles(&block);
            const NewYorkSettings s;
            traffic->cfg.maxCars = s.traffic; traffic->cfg.spawnMin = s.trafficMin; traffic->cfg.spawnMax = s.trafficMax;
            traffic->cfg.despawn = s.trafficDrop; traffic->cfg.behind = s.trafficMax + 20.0f; traffic->cfg.popDist = 220.0f;
            traffic->prime(eye);
        }
        minds.refill();
        // A test may go back in time; the residents only go on.
        if (withSouls) { while (24.0 * f.day + f.hour < souls.now()) f.day += 7; souls.live(24.0 * f.day + f.hour); }
    }
    void step(float dt) {
        yaw += turn * dt;
        f.fwd = Vec3(std::sin(yaw), 0, std::cos(yaw));
        f.seconds += dt;
        f.hour += clockSpeed * dt;
        if (f.hour >= 24.0f) { f.hour -= 24.0f; ++f.day; }
        if (!withCars) roads.updateSignals(dt);
        walk.decay(dt);
        fleet.update(dt);
        block.clear();
        for (const auto& w : minds.inRoad()) { TrafficObstacle o; o.pos = w.pos; o.vel = w.vel; o.radius = 0.35f; block.push_back(o); }
        if (withCars) traffic->update(dt, f.eye, f.fwd);
        cars.clear();
        auto add = [&](const Vec3& p, const Vec3& v, float yaw_, float l, float w) {
            if (p.y > 2.5f || lengthXZ(p - f.eye) > 170.0f) return;
            MindCar c; c.pos = Vec3(p.x, 0, p.z); c.vel = Vec3(v.x, 0, v.z); c.fwd = Vec3(std::sin(yaw_), 0, std::cos(yaw_)); c.halfLength = l; c.halfWidth = w;
            cars.push_back(c);
        };
        if (withCars) for (int i = 0; i < traffic->count(); ++i) { const TrafficCar& c = traffic->car(i); add(c.pos, Vec3(std::sin(c.yaw), 0, std::cos(c.yaw)) * c.speed, c.yaw, c.halfLength, c.halfWidth); }
        for (size_t i = 1; i < fleet.poses().size(); ++i) { const FleetPose& p = fleet.poses()[i]; add(p.pos, p.forward() * p.speed, p.yaw, p.halfLength, p.halfWidth); }
        mindBuses(fleet, buses);
        if (withSouls) { souls.update(soulFeed()); legs.update(f, clockSpeed); }
        minds.update(f, dt);
    }
};
}
