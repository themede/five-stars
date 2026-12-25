// The working vehicles of New York among the traffic and the buses: eight cities at
// once, twenty minutes each, at different hours. Nobody jumps, nobody drives through
// anybody, lights are obeyed, trailers follow, a siren gets through, and what it costs.
//   bash build_ny/part.sh city_service src/game/City{Service,ServiceDrive,ServiceContact,ServiceRider,Fleet,Map}.cpp \
//        src/game/{LaneRider,Traffic,FleetContact}.cpp src/vehicle/{Chassis,Drivetrain,Engine,VehicleDef}.cpp
//   build_ny/city_service.exe                                       all eight, 20 minutes each: ten seconds
//   build_ny/city_service.exe seed [minutes [service 0/1 [unit]]]   one, with every incident told; and one unit each second
#include "../src/audio/CitySound.h"
#include "../src/game/CityService.h"
#include "../src/game/Pedestrian.h"
#include "../src/game/Traffic.h"
#include "../src/game/DriversTraffic.h"
#include <cstdlib>
#include "../src/vehicle/Chassis.h"
#include "../src/world/NewYork.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <thread>

using namespace pm;

static int g_failed = 0;
static int g_watch = -1;            // the number of one to tell about every second
static void check(bool ok, const char* what, float got) {
    std::printf("  %s  %-64s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}

struct Result {
    float jump = 0, hitch = 0, longest = 0, fastest = 0, over = 0, cost = 0, worst = 0, sirenV = 0, sirenT = 0, plainV = 0, plainT = 0, response = 0;
    float deepest = 0;
    int   waits = 0;                   // in traffic for over a minute
    int   deep = 0;                    // frames with somebody more than half a metre in
    int   own = 0, bus = 0, cars = 0, born = 0, carsAll = 0, red = 0, passed = 0, wrecks = 0, calls = 0, arrived = 0, side = 0, badTurn = 0;
    int   fresh = 0;                   // crashes of cars that had only just been put there
    int   kinds[kWagonKinds] = {}, most = 0;
    long  frames = 0, unitFrames = 0;
    int   wrong = 0, asked = 0;        // of contact()
    float carStood = 0, carV = 0;      // the longest any car of the traffic stood, and their mean speed
    int   carStuck = 0;                // how many stood over a minute
    ServiceStats stats;
};

// What everybody else asks: feet, bullets, lamps, sounds. `R.wrong` counts bad answers.
static void contact(CityService& s, Result& R) {
    std::vector<PunctualLight> lamps;
    std::vector<CityCar> cars;
    std::vector<CitySiren> sirens;
    std::vector<TrafficObstacle> obs;
    std::vector<VehicleSense> senses;
    const std::vector<CityService::Box> B = s.boxes();
    if (B.empty()) { ++R.wrong; return; }
    s.lights(B[0].pose.pos, 1.0f, 24, lamps);
    s.sounds(cars, sirens);
    s.obstacles(obs);
    s.senses(senses);
    R.wrong += lamps.empty() || lamps.size() > 24;
    R.wrong += cars.empty() || obs.size() < B.size() || senses.empty();
    R.wrong += (int)sirens.size() != s.stats().sirens;
    int rider = -1;
    for (const CityService::Box& b : B) {
        const FleetPose& p = b.pose;
        if (wagon::twoWheeler(s.units()[(size_t)b.unit].kind)) { rider = b.unit; continue; }
        bool crowded = false;           // with a neighbour a car away there may be nowhere to go
        BoxTouch q;
        for (const CityService::Box& o : B) crowded = crowded || (&o != &b && std::fabs(o.pose.pos.y - p.pos.y) < 4.0f && boxesTouch(p.pos, p.forward(), p.halfLength + 0.8f, p.halfWidth + 2.3f, o.pose.pos, o.pose.forward(), o.pose.halfLength, o.pose.halfWidth, q));
        if (crowded) continue;
        // The nose of a car a hand's breadth into its flank is taken out again.
        const Vec3 side(p.forward().z, 0, -p.forward().x);
        Vehicle car;
        car.init(CarKind::Hatchback);
        car.place(p.pos + side * (p.halfWidth + 0.5f * car.spec.bodyWidth - 0.15f), p.yaw);
        const float x0 = dot(car.position() - p.pos, side);
        R.wrong += !s.holdOff(car) || dot(car.position() - p.pos, side) <= x0;
        // Somebody inside is put outside, and one who stands clear is left alone.
        Vec3 feet = p.pos + p.forward() * (0.4f * p.halfLength), away = p.pos + Vec3(0, 40, 0);
        const bool moved = s.push(feet, 0.3f);
        const Vec3 rel = feet - p.pos, f = p.forward();
        const bool outside = std::fabs(dot(rel, f)) > p.halfLength + 0.1f || std::fabs(rel.x * f.z - rel.z * f.x) > p.halfWidth + 0.1f;
        R.wrong += !moved || !outside || s.push(away, 0.3f);
        // A shot from three metres beside it strikes its side.
        const Vec3 r(f.z, 0, -f.x), from = p.pos + r * (p.halfWidth + 3.0f) + Vec3(0, 0.45f * p.height, 0);
        ServiceHit hit;
        R.wrong += !s.ray(from, r * -1.0f, 30.0f, hit) || hit.t > 3.9f || dot(hit.normal, r) < 0.5f;
        ++R.asked;
    }
    if (rider >= 0) { s.knock(rider, Vec3(2, 0, 0)); R.wrong += s.units()[(size_t)rider].doing != ServiceDoing::Down; }
}

static void city(int seed, float hour, bool service, bool tell, float minutes, Result& R) {
    struct World { RoadNet net; CityMap map; CityFleet fleet; Traffic traffic; CityService service; Drivers drivers; DriverFeed feed; };
    auto w = std::make_unique<World>();
    NewYork::layRoads(w->net);
    w->map.setRoads(&w->net);
    w->fleet.build(w->net, w->map, 3);
    w->traffic.init(&w->net, 0x7A4F1Cu + 977u * (uint32_t)seed);
    w->traffic.cfg.maxCars = 90; w->traffic.cfg.spawnMin = 90; w->traffic.cfg.spawnMax = 330; w->traffic.cfg.despawn = 400;
    w->service.build(w->net, w->map, nullptr, &w->fleet, 0x5E21u + 7919u * (uint32_t)seed);
    std::vector<TrafficObstacle> obs;
    w->traffic.setObstacles(&obs);
    // As in the game, unless DRIVERS_OFF is set: somebody with a character at every wheel.
    static const bool minded = std::getenv("DRIVERS_OFF") == nullptr;
    if (minded) w->drivers.init(&w->net, 0xD21Eu + 31u * (uint32_t)seed);
    // The viewer walks up and down an avenue.
    Vec3 eye(seed % 2 ? 200.0f : -60.0f, 0, -500.0f + 130.0f * (float)(seed % 12));
    w->traffic.prime(eye);
    const float dt = 1.0f / 30.0f;
    const auto& U = w->service.units();
    std::vector<Vec3> was(U.size());
    std::vector<float> gone(U.size(), 0.0f);           // in the frame before: no step is much longer than the last
    std::vector<uint8_t> out(U.size(), 0), next(U.size(), 0), alarm(U.size(), 0);
    std::vector<int> crosses(U.size(), 0);
    std::vector<float> redFor;                         // how long the light ahead has been red
    std::vector<float> callT(U.size(), 0.0f), lastOwn(U.size(), -9.0f);
    std::vector<std::pair<Vec3, float>> stood, stood0; // where a car is, and for how long
    const int frames = (int)(minutes * 60.0f / dt);
    for (int f = 0; f < frames; ++f) {
        const float t = (float)f * dt, h = hour + t / 1200.0f;
        eye.z += 1.4f * dt * (std::fmod(t, 800.0f) < 400.0f ? 1.0f : -1.0f);
        for (int i = 0; i < w->traffic.count(); ++i) {
            const TrafficCar& tc = w->traffic.car(i);
            w->fleet.watch(tc.pos - Vec3(0, tc.cgHeight, 0), tc.wrecked() ? tc.vel : tc.forward() * tc.speed, tc.halfLength, tc.halfWidth);
        }
        if (service) w->service.seenBy(w->fleet);
        w->fleet.update(dt);
        std::vector<Light> lights(U.size(), Light::Green);
        if (service) redFor.resize(U.size(), 0.0f);
        if (service) {
            for (size_t i = 0; i < U.size(); ++i) {
                crosses[i] = U[i].ride.next;
                if (U[i].out() && U[i].ride.next < (int)U[i].ride.crosses().size()) {
                    const ServiceCross& c = U[i].ride.crosses()[(size_t)U[i].ride.next];
                    if (w->net.node(c.node).signalled) lights[i] = w->net.light(c.node, c.wayIn / 2);
                }
                redFor[i] = lights[i] == Light::Red ? redFor[i] + dt : 0.0f;
            }
            const auto a = std::chrono::steady_clock::now();
            w->service.seeTraffic(w->traffic);
            w->service.seeFleet(w->fleet);
            w->service.seePerson(eye + Vec3(9.5f, 0, 0), Vec3());
            const size_t plans = (size_t)w->service.stats().plans;
            w->service.update(dt, h, eye);
            if (!minded) w->service.yield(w->traffic, dt);
            const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count();
            R.cost += ms;
            if ((size_t)w->service.stats().plans > plans) R.worst = std::max(R.worst, ms);
        }
        obs.clear();
        for (const FleetPose& p : w->fleet.poses()) {
            TrafficObstacle o;
            o.pos = p.pos; o.vel = p.forward() * p.speed; o.radius = 0.5f * std::max(2.0f * p.halfWidth, p.halfLength * 1.44f);
            o.vehicle = true; o.fwd = p.forward(); o.halfLength = p.halfLength; o.halfWidth = p.halfWidth; o.mass = p.mass;
            obs.push_back(o);
        }
        if (service) w->service.obstacles(obs);
        if (minded) {
            DriverFeed& df = w->feed;
            df.seconds = t; df.hour = h; df.eye = df.player = eye; df.afoot = false; df.driving = false;
            df.sirens.clear();
            if (service) for (const ServiceUnit& u : U) if (u.siren && u.doing == ServiceDoing::Call) df.sirens.push_back({ u.ride.pos(), u.ride.forward() * u.ride.speed() });
            w->drivers.obstacles(obs);
            driversSee(w->traffic, w->net, df.cars);
            w->drivers.update(df, dt);
            driversTell(w->drivers, w->traffic);
            driversFeet(w->drivers, w->traffic, obs);
            if (service) w->service.yield(w->traffic, dt);
        }
        w->traffic.update(dt, eye + Vec3(0, 1.7f, 0), Vec3(0, 0, 1));
        if (minded) driversAfter(w->drivers, w->traffic, obs);
        for (const TrafficImpact& k : w->traffic.impacts()) if (!k.soft) {
            ++R.wrecks;
            if (w->traffic.car(k.car).clock < 4.5f) ++R.fresh;       // put on the road a moment ago, and into something
            if (!tell) continue;
            const TrafficCar& c = w->traffic.car(k.car);
            std::printf("%7.1f crash car %d (age %.0f lat %.2f to %.2f inJ %d s %.1f) at %.1f %.1f yaw %.2f closing %.1f normal %.1f %.1f with", t, k.car, c.clock, c.lateral, c.changeTo, (int)c.inJunction, c.s, c.pos.x, c.pos.z, c.yaw, k.speed, k.normal.x, k.normal.z);
            if (k.other >= 0) std::printf(" car %d", k.other);
            else for (const CityService::Box& b : w->service.boxes()) if (lengthXZ(b.pose.pos - k.point) < b.pose.halfLength + 1.0f) { const ServiceUnit& u = U[(size_t)b.unit]; std::printf(" %s %d%s at %.1f %.1f yaw %.2f v %.1f do %d siren %d off %.1f in %d", wagonSize(u.kind).name, b.unit, b.trailer ? " trailer" : "", b.pose.pos.x, b.pose.pos.z, b.pose.yaw, b.pose.speed, (int)u.doing, (int)u.siren, u.ride.offAt(u.ride.s()), u.inside); }
            if (k.other < 0) std::printf(" thing %d", k.obstacleId);
            std::printf("\n");
        }
        stood0.swap(stood);
        stood.clear();
        for (int i = 0; i < w->traffic.count(); ++i) {
            const TrafficCar& c = w->traffic.car(i);
            if (c.wrecked()) continue;
            R.carV += c.speed / (float)w->traffic.count() / (float)frames;
            float q = 0.0f;
            if (c.speed < 0.1f) for (const auto& o : stood0) if (lengthSq(o.first - c.pos) < 0.04f) { q = o.second + dt; break; }
            if (c.speed < 0.1f) stood.push_back({ c.pos, q });
            R.carStood = std::max(R.carStood, q);
            if (q <= 60.0f || q > 60.0f + dt) continue;
            ++R.carStuck;
            if (tell) std::printf("%7.1f carstuck %d at %.1f %.1f yaw %.2f s %.1f/%.1f inJ %d node %d lane %d eye %.0f\n", t, i, c.pos.x, c.pos.z, c.yaw, c.s, c.inJunction ? c.conn.length : w->net.laneLength(c.lane), (int)c.inJunction, c.inJunction ? c.node : w->net.nodeAhead(c.lane), c.lane.index, lengthXZ(c.pos - eye));
            if (tell && c.inJunction) {
                std::printf("          round it: goes to yaw %.2f;", w->net.laneDirAt(c.nextLane, 0).x > 0.5f ? 1.57f : w->net.laneDirAt(c.nextLane, 0).x < -0.5f ? -1.57f : w->net.laneDirAt(c.nextLane, 0).z > 0 ? 0.0f : 3.14f);
                for (int j = 0; j < w->traffic.count(); ++j) if (const TrafficCar& o = w->traffic.car(j); j != i && lengthXZ(o.pos - c.pos) < 13) std::printf(" car %d %.1f %.1f yaw %.2f v %.1f inJ %d s %.1f;", j, o.pos.x, o.pos.z, o.yaw, o.speed, (int)o.inJunction, o.s);
                for (const FleetPose& o : w->fleet.poses()) if (lengthXZ(o.pos - c.pos) < 16) std::printf(" bus %.1f %.1f yaw %.2f v %.1f;", o.pos.x, o.pos.z, o.yaw, o.speed);
                if (service) for (const CityService::Box& b : w->service.boxes()) if (lengthXZ(b.pose.pos - c.pos) < 16) std::printf(" %s %d %.1f %.1f yaw %.2f v %.1f;", wagonSize(U[(size_t)b.unit].kind).name, b.unit, b.pose.pos.x, b.pose.pos.z, b.pose.yaw, b.pose.speed);
                std::printf("\n");
            }
        }
        if (!service) continue;

        ++R.frames;
        const auto& B = w->service.boxes();
        int abroad = 0;
        for (size_t i = 0; i < U.size(); ++i) {
            const ServiceUnit& u = U[i];
            if (!u.out()) { out[i] = 0; gone[i] = 0; continue; }
            ++abroad;
            ++R.unitFrames;
            ++R.kinds[(int)u.kind];
            if (out[i]) {
                const float went = lengthXZ(u.state.pos - was[i]), before = gone[i], leap = went - before;
                gone[i] = went;
                if (leap > R.jump) { R.jump = leap; if (tell && leap > 0.05f) std::printf("%7.1f jump %.2f %s %zu at %.1f %.1f v %.1f s %.1f bend %.3f went %.3f after %.3f\n", t, leap, wagonSize(u.kind).name, i, u.state.pos.x, u.state.pos.z, u.ride.speed(), u.ride.s(), u.ride.bend(), went, before); }
                if (u.ride.next > crosses[i] && !u.ride.crosses().empty() && u.ride.next - 1 < (int)u.ride.crosses().size() && w->net.node(u.ride.crosses()[(size_t)u.ride.next - 1].node).signalled) {
                    ++R.passed;
                    if (!u.siren && redFor[i] > 0.5f) { ++R.red; if (tell) std::printf("%7.1f red  %s %zu at %.1f %.1f v %.1f\n", t, wagonSize(u.kind).name, i, u.state.pos.x, u.state.pos.z, u.ride.speed()); }
                }
            }
            if (tell && g_watch == (int)i && f % 30 == 0) {
                std::printf("%7.1f w %.1f %.1f yaw %.2f v %.1f light %d gate %d held %.1f stuck %.0f to %.1f blocked %.1f by %d off %.1f", t, u.state.pos.x, u.state.pos.z, u.state.yaw, u.ride.speed(), (int)lights[i], (int)u.gate, u.held, u.stuck, u.ride.next < (int)u.ride.crosses().size() ? u.ride.crosses()[(size_t)u.ride.next].in - u.ride.s() - u.how.half : -1, u.blocked - u.ride.s() - u.how.half, u.blockedBy, u.ride.offAt(u.ride.s()));
                const int g = u.gateBy;
                if (u.gate && g / 1000 == 1 && g % 1000 < w->traffic.count()) { const TrafficCar& c = w->traffic.car(g % 1000); std::printf(" for car %.1f %.1f yaw %.2f v %.1f inJ %d s %.1f", c.pos.x, c.pos.z, c.yaw, c.speed, (int)c.inJunction, c.s); }
                else if (u.gate && g >= 0) std::printf(" for %d", g);
                std::printf("\n");
            }
            out[i] = 1;
            was[i] = u.state.pos;
            R.fastest = std::max(R.fastest, u.ride.speed());
            if (u.towing()) R.hitch = std::max(R.hitch, std::fabs(std::remainder(u.state.tyaw - u.state.yaw, TWO_PI)));
            if (u.stuck > R.longest) R.longest = u.stuck;
            if (u.stuck > 60.0f && u.stuck < 60.0f + dt) ++R.waits;
            if (tell && u.stuck > 60.0f && u.stuck < 60.0f + dt)
                std::printf("%7.1f stuck %s %zu at %.1f %.1f yaw %.2f eye %.0f s %.1f left %.1f blocked %.1f by %d held %.1f gate %d next %d/%zu to %.1f\n", t, wagonSize(u.kind).name, i, u.state.pos.x, u.state.pos.z, u.state.yaw, lengthXZ(eye - u.state.pos), u.ride.s(), u.ride.left(),
                            u.blocked - u.ride.s() - u.how.half, u.blockedBy, u.held, (int)u.gate, u.ride.next, u.ride.crosses().size(), u.ride.next < (int)u.ride.crosses().size() ? u.ride.crosses()[(size_t)u.ride.next].in - u.ride.s() - u.how.half : -1.0f);
            if (tell && ((u.stuck > 60.0f && u.stuck < 60.0f + dt) || (u.gate && u.held > 12.0f && u.held < 12.0f + dt))) {
                auto who = [&](const char* what, int code) {
                    if (code < 0) return;
                    if (code / 1000 == 1 && code % 1000 < w->traffic.count()) { const TrafficCar& c = w->traffic.car(code % 1000); std::printf("          %s car %d at %.1f %.1f yaw %.2f v %.2f a %.1f state %d inJ %d s %.1f/%.1f lat %.2f node %d wreck %.0f\n", what, code % 1000, c.pos.x, c.pos.z, c.yaw, c.speed, c.accel, (int)c.state, (int)c.inJunction, c.s, c.inJunction ? c.conn.length : w->net.laneLength(c.lane), c.lateral, c.node, c.wreckAge); }
                    if (code / 1000 == 2) { const FleetPose& c = w->fleet.poses()[(size_t)(code % 1000)]; std::printf("          %s bus %d at %.1f %.1f yaw %.2f v %.2f atStop %d red %d\n", what, code % 1000, c.pos.x, c.pos.z, c.yaw, c.speed, code % 1000 ? (int)w->fleet.buses()[(size_t)(code % 1000) - 1].atStop : 0, code % 1000 ? (int)w->fleet.buses()[(size_t)(code % 1000) - 1].ride.heldByLight() : 0); }
                    if (code / 1000 == 3) { const ServiceUnit& c = U[(size_t)(code % 1000)]; std::printf("          %s %s %d at %.1f %.1f yaw %.2f v %.2f do %d inside %d gate %d by %d blocked by %d\n", what, wagonSize(c.kind).name, code % 1000, c.state.pos.x, c.state.pos.z, c.state.yaw, c.ride.speed(), (int)c.doing, c.inside, (int)c.gate, c.gateBy, c.blockedBy); }
                };
                // The one at the head of the queue, and what that waits for.
                if (u.blocked < 1e8f) {
                    int at = u.blockedBy;
                    for (int k = 0; k < 20 && at / 1000 == 3 && U[(size_t)(at % 1000)].blocked < 1e8f && U[(size_t)(at % 1000)].blockedBy >= 0; ++k) at = U[(size_t)(at % 1000)].blockedBy;
                    who("behind", u.blockedBy);
                    if (at != u.blockedBy) who("root  ", at);
                    if (at / 1000 == 1 && at % 1000 < w->traffic.count()) {
                        const TrafficCar& c = w->traffic.car(at % 1000);
                        std::printf("          its obstacles:");
                        for (const TrafficObstacle& o : obs) { const Vec3 rel = o.pos - c.pos; const float al = dot(rel, c.forward()); if (al > 0 && al < 12 && std::fabs(dot(rel, c.right())) < c.halfWidth + o.radius + 0.2f) std::printf(" %.1f/%.1f r %.1f hl %.1f v %.1f;", al, dot(rel, c.right()), o.radius, o.halfLength, lengthXZ(o.vel)); }
                        for (int j = 0; j < w->traffic.count(); ++j) { const TrafficCar& q = w->traffic.car(j); const Vec3 rel = q.pos - c.pos; const float al = dot(rel, c.forward()); if (j != at % 1000 && al > 0 && al < 12 && std::fabs(dot(rel, c.right())) < 3) std::printf(" car %d %.1f/%.1f yaw %.1f v %.1f;", j, al, dot(rel, c.right()), q.yaw, q.speed); }
                        std::printf("\n");
                    }
                }
                if (u.gate && lights[i] == Light::Green) { std::printf("%7.1f gate %s %zu at %.1f %.1f way out %d turn %d\n", t, wagonSize(u.kind).name, i, u.state.pos.x, u.state.pos.z, u.ride.crosses()[(size_t)u.ride.next].node, u.ride.crosses()[(size_t)u.ride.next].turn); who("after ", u.gateBy); }
            }
            if (u.siren) { R.sirenV += u.ride.speed() * dt; R.sirenT += dt; callT[i] += dt; if (!alarm[i]) { ++R.calls; callT[i] = 0; } alarm[i] = 1; }
            else { if (alarm[i]) { if (u.doing == ServiceDoing::Scene) { ++R.arrived; R.response = std::max(R.response, callT[i]); } alarm[i] = 0; } }
            if (!u.siren && u.doing == ServiceDoing::Driving && (u.kind == WagonKind::PoliceCar || u.kind == WagonKind::Ambulance || u.kind == WagonKind::BoxLorry)) { R.plainV += u.ride.speed() * dt; R.plainT += dt; }
        }
        R.most = std::max(R.most, abroad);
        // Who is inside whom.
        for (size_t i = 0; i < B.size(); ++i) {
            const FleetPose& p = B[i].pose;
            BoxTouch q;
            auto told = [&](const char* who, const Vec3& at, float depth, int& n, float v) {
                ++n;
                if (&n != &R.born) { R.deepest = std::max(R.deepest, depth); R.deep += depth > 0.5f; }
                if (tell && (t > lastOwn[(size_t)B[i].unit] + 5.0f || (depth > 0.5f && depth < 0.53f))) {
                    const ServiceUnit& u = U[(size_t)B[i].unit];
                    std::printf("%7.1f over %s%s %d (v %.1f do %d off %.1f in %d) and %s (v %.1f) at %.1f %.1f / %.1f %.1f deep %.2f\n", t, wagonSize(u.kind).name, B[i].trailer ? " trailer" : "", B[i].unit, p.speed, (int)u.doing, u.ride.offAt(u.ride.s()), u.inside, who, v, p.pos.x, p.pos.z, at.x, at.z, depth);
                    lastOwn[(size_t)B[i].unit] = t;
                }
            };
            for (size_t j = i + 1; j < B.size(); ++j) {
                if (B[j].unit == B[i].unit) continue;
                const FleetPose& o = B[j].pose;
                if (std::fabs(o.pos.x - p.pos.x) > 14 || std::fabs(o.pos.z - p.pos.z) > 14 || std::fabs(o.pos.y - p.pos.y) > 3) continue;
                if (boxesTouch(p.pos, p.forward(), p.halfLength, p.halfWidth, o.pos, o.forward(), o.halfLength, o.halfWidth, q) && q.depth > 0.30f) told(wagonSize(U[(size_t)B[j].unit].kind).name, o.pos, q.depth, R.own, o.speed);
            }
            for (size_t j = 0; j < w->fleet.poses().size(); ++j) {
                const FleetPose& o = w->fleet.poses()[j];
                if (std::fabs(o.pos.x - p.pos.x) > 14 || std::fabs(o.pos.z - p.pos.z) > 14 || std::fabs(o.pos.y - p.pos.y) > 3) continue;
                if (boxesTouch(p.pos, p.forward(), p.halfLength, p.halfWidth, o.pos, o.forward(), o.halfLength, o.halfWidth, q) && q.depth > 0.30f) told("bus", o.pos, q.depth, R.bus, o.speed);
            }
            for (int j = 0; j < w->traffic.count(); ++j) {
                const TrafficCar& o = w->traffic.car(j);
                if (std::fabs(o.pos.x - p.pos.x) > 14 || std::fabs(o.pos.z - p.pos.z) > 14 || std::fabs(o.pos.y - p.pos.y) > 3) continue;
                if (boxesTouch(p.pos, p.forward(), p.halfLength, p.halfWidth, o.pos, o.forward(), o.halfLength, o.halfWidth, q) && q.depth > 0.30f) { if (o.wrecked()) ++R.carsAll; else { const float age = o.clock; bool fresh = age < 12.0f; told(fresh ? "car just born" : o.state == DriveState::Changing ? "car changing" : o.inJunction ? "car turning" : "car", o.pos, q.depth, fresh ? R.born : R.cars, o.speed); } }
            }
        }
    }
    R.stats = w->service.stats();
    if (service && !tell) contact(w->service, R);
}

// Cars that belong to nobody we count (the player parks across the lane) have no number.
// Taken for one of ours they were looked up far behind the end of the list, and the game fell.
static void stranger() {
    RoadNet net; CityMap map; CityFleet fleet; CityService service;
    NewYork::layRoads(net);
    map.setRoads(&net);
    fleet.build(net, map, 3);
    service.build(net, map, nullptr, &fleet, 0x5E21u);
    const auto& U = service.units();
    int one = -1, wrong = 0, met = 0;
    float longest = 0.0f;
    Vec3 at, fwd;
    for (int f = 0; f < 240 * 30; ++f) {
        for (size_t i = 0; i < U.size() && one < 0; ++i)
            if (U[i].out() && !U[i].standing() && !U[i].siren && U[i].inside < 0 && U[i].ride.speed() > 5.0f) {
                one = (int)i; fwd = U[i].ride.forward(); at = U[i].ride.pos() + fwd * (U[i].how.half + 22.0f);
            }
        // A wall of them, or it would go round.
        if (one >= 0) for (int k = -3; k <= 3; ++k) service.seeCar(at + Vec3(fwd.z, 0, -fwd.x) * (2.2f * (float)k), Vec3(), fwd, 2.3f, 1.1f);
        service.seeFleet(fleet);
        service.update(1.0f / 30.0f, 13.0f, Vec3(-60, 0, 0));
        if (one < 0) continue;
        for (const ServiceUnit& u : U) if (u.out() && u.blocked < 1e8f) {
            const int what = u.blockedBy / 1000, who = u.blockedBy % 1000;
            if (what == (int)ServiceSeen::Service && who >= (int)U.size()) ++wrong;
            if (what == (int)ServiceSeen::Other) { ++met; longest = std::max(longest, u.stuck); }
        }
    }
    check(met > 0 && longest > 20.0f, "somebody stands behind a strange car, s", longest);
    check(wrong == 0, "... and takes it for one of ours", (float)wrong);
}

int main(int argc, char** argv) {
    stranger();
    const float hours[8] = { 7.2f, 8.3f, 11.0f, 13.0f, 15.0f, 18.0f, 21.5f, 1.0f };
    if (argc > 1) {
        const int seed = std::atoi(argv[1]);
        if (argc > 4) g_watch = std::atoi(argv[4]);
        Result R;
        city(seed, hours[seed % 8], argc < 4 || std::atoi(argv[3]) != 0, true, argc > 2 ? (float)std::atof(argv[2]) : 20.0f, R);
        R.frames = std::max(R.frames, 1L);
        std::printf("out %.1f, ms %.3f (planning %.2f), served %d calls %d recovered %d plans %d failed %d, longest %.0f, cars stuck %d (%.0f s) mean %.2f m/s, deep %d own %d bus %d cars %d (wrecks lying %d, born %d) red %d wrecks %d\n", (float)R.unitFrames / (float)R.frames, R.cost / (float)R.frames, R.worst,
                    R.stats.served, R.stats.calls, R.stats.recovered, R.stats.plans, R.stats.failed, R.longest, R.carStuck, R.carStood, R.carV, R.deep, R.own, R.bus, R.cars, R.carsAll, R.born, R.red, R.wrecks);
        for (int k = 0; k < kWagonKinds; ++k) std::printf("  %-13s %.1f\n", wagonSize((WagonKind)k).name, (float)R.kinds[k] / (float)R.frames);
        std::printf("CITY %.1f %.1f %.1f %.1f %d %d %d %.3f\n", R.sirenV, R.sirenT, R.plainV, R.plainT, R.waits, R.calls, R.arrived, R.carV);
        return 0;
    }
    Result with[8], without[8];
    std::vector<std::thread> crew;
    for (int i = 0; i < 8; ++i) {
        crew.emplace_back([&, i] { city(i, hours[i], true, false, 20.0f, with[i]); });
        crew.emplace_back([&, i] { city(i, hours[i], false, false, 20.0f, without[i]); });
    }
    for (std::thread& t : crew) t.join();
    Result A;
    int before = 0, kinds = 0, freshBefore = 0;
    std::printf("  hour   out  served  calls  siren m/s  ms/frame  longest  own  bus  cars  red  wrecks (without)\n");
    for (int i = 0; i < 8; ++i) {
        const Result& r = with[i];
        std::printf("  %4.1f  %4.1f  %5d  %5d  %8.1f  %8.3f  %7.0f %4d %4d %5d %4d  %5d  (%d)\n", hours[i], (float)r.unitFrames / (float)r.frames, r.stats.served, r.stats.calls, r.sirenV / std::max(r.sirenT, 1.0f), r.cost / (float)r.frames, r.longest, r.own, r.bus, r.cars, r.red, r.wrecks, without[i].wrecks);
        A.jump = std::max(A.jump, r.jump); A.hitch = std::max(A.hitch, r.hitch); A.longest = std::max(A.longest, r.longest); A.waits += r.waits; A.fastest = std::max(A.fastest, r.fastest);
        A.deepest = std::max(A.deepest, r.deepest); A.deep += r.deep;
        A.own += r.own; A.bus += r.bus; A.cars += r.cars; A.red += r.red; A.passed += r.passed; A.wrecks += r.wrecks; A.calls += r.calls; A.arrived += r.arrived;
        A.cost = std::max(A.cost, r.cost / (float)r.frames); A.sirenV += r.sirenV; A.sirenT += r.sirenT; A.plainV += r.plainV; A.plainT += r.plainT; A.unitFrames += r.unitFrames;
        A.wrong += r.wrong; A.asked += r.asked; A.fresh += r.fresh; freshBefore += without[i].fresh;
        A.stats.recovered += r.stats.recovered; A.response = std::max(A.response, r.response);
        A.worst = std::max(A.worst, r.worst);
        before += without[i].wrecks;
        for (int k = 0; k < kWagonKinds; ++k) A.kinds[k] += r.kinds[k];
    }
    for (int k = 0; k < kWagonKinds; ++k) kinds += A.kinds[k] > 0;
    const float share = 1000.0f / (float)A.unitFrames;
    check(kinds == kWagonKinds, "every kind has been at work", (float)kinds);
    check(A.jump < 0.06f, "nobody jumps, m further than the frame before", A.jump);
    // Not nought: a long one that swings round and somebody at the line there still catch
    // each other's corners now and then, and then pull free through one another.
    check((float)A.deep * share < 0.2f, "more than 0.5 m into anybody, frames in a thousand", (float)A.deep * share);
    // Over 48 cities: 0.055, 0.022 and 0.007. In eight, one that stands touching somebody for
    // half a minute is 0.05 by itself.
    check((float)A.own * share < 0.2f, "a corner (0.3 m) into another, frames in a thousand", (float)A.own * share);
    check((float)A.bus * share < 0.2f, "... into a bus", (float)A.bus * share);
    check((float)A.cars * share < 0.2f, "... into a car of the traffic", (float)A.cars * share);
    std::printf("        %.2f m at the deepest\n", A.deepest);
    // Traffic puts new cars on the road without a look at what is not its own, and those
    // hit ours from behind in their first seconds. Told apart: it is not how these drive.
    check(A.wrecks - A.fresh < before - freshBefore + 60, "crashes in the traffic, more than without them", (float)(A.wrecks - A.fresh - before + freshBefore));
    std::printf("        and %d of cars put on the road less than 4.5 s before (%d without)\n", A.fresh, freshBefore);
    check(A.red == 0, "red lights run without a siren (red for over 0.5 s)", (float)A.red);
    std::printf("        %d lights passed\n", A.passed);
    check(A.hitch < 1.5f, "the trailer's angle at the most, rad", A.hitch);
    check(A.fastest < 24.5f, "nobody races, m/s", A.fastest);
    // Over 48 cities (seeds 0 to 47) it was 15 waits of over a minute in 16 hours, the longest 168 s:
    // mostly a car of the traffic half way through its turn, which cannot back out. Eight cities
    // are too few to ask for none; one small change anywhere and other vehicles meet.
    check(A.waits <= 6, "waits of over a minute, in 160 minutes of the city", (float)A.waits);
    check(A.longest < 240.0f, "... the longest, s", A.longest);
    check(A.stats.recovered < 40, "taken out of a jam out of sight, in 160 minutes", (float)A.stats.recovered);
    check(A.arrived > A.calls * 3 / 4, "calls answered, share", (float)A.arrived / (float)std::max(A.calls, 1));
    check(A.sirenV / A.sirenT > 1.25f * A.plainV / A.plainT, "a siren is that much faster than the same without", (A.sirenV / A.sirenT) / (A.plainV / A.plainT));
    check(A.wrong == 0 && A.asked > 100, "the player's car, feet, shots, lamps, sounds: wrong answers", (float)A.wrong);
    check(A.cost < 0.3f, "cost, ms a frame", A.cost);
    std::printf("        %.2f ms in the worst frame that plans a route\n", A.worst);
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
