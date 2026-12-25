// =============================================================================
//  traffic_mix.cpp - is the new street the old street with other people in it?
//
//  A mix of cars and a set of temperaments can be looked at for ten minutes and
//  seem fine, and still seize the town one run in six. So this one counts: the
//  roads the game drives on (City::installRoads), the crowd that uses its
//  crossings, a camera that wanders the way a player does, forty eight seeds,
//  three minutes each - and then the distribution, because every single run of
//  a city is chaos and only the spread of them means anything.
//
//  The same file builds against a tree from BEFORE the mix: define OLD_TREE and
//  it reports the same numbers without touching a field that tree does not have.
//  The two reports side by side are the comparison; the bounds further down are
//  what the old tree measured.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\traffic_mix.cpp ^
//       src\world\Roads.cpp src\world\City.cpp src\world\Sidewalks.cpp ^
//       src\game\Traffic.cpp src\game\Pedestrian.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp ^
//       src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp ^
//       src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\anim\Knockdown.cpp ^
//       src\anim\Melee.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp ^
//       src\vehicle\Engine.cpp src\damage\Wound.cpp src\world\Ground.cpp ^
//       src\world\Water.cpp /Fobuild\tobj\ /Fe:build\traffic_mix.exe
//
//  Run:  traffic_mix [-seeds 48] [-first 0] [-sec 180] [-town] [-csv out.csv]
//        -town drives the bare grid of traffic_flow.cpp instead of the village
// =============================================================================
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/game/Traffic.h"
#include "../src/game/Crowd.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-58s %.3f\n", what, got);
}

constexpr int   kCars = 22;             // what main.cpp asks for
constexpr float kDt   = 1.0f / 60.0f;
constexpr int   kKinds = (int)CarKind::Count;

// --------------------------------------------------------------- the camera ---
// Four players: one drives the long way round the district, one walks round the
// square, one stands in it and turns on the spot, and one drives in bursts. The
// streaming follows the camera, so a town that only works for one of them does
// not work.
struct Camera {
    int   style = 0;
    float dist = 0.0f, t = 0.0f;
    Vec3  pos, fwd = Vec3(0, 0, 1);

    void step(float dt) {
        t += dt;
        const Vec3 outer[4] = { Vec3(-112, 0, -164), Vec3(112, 0, -164),
                                Vec3(112, 0, -28),   Vec3(-112, 0, -28) };
        const Vec3 inner[4] = { Vec3(-36, 0, -100), Vec3(36, 0, -100),
                                Vec3(36, 0, -28),   Vec3(-36, 0, -28) };
        if (style == 2) {
            pos = Vec3(0.0f, 1.6f, -74.0f);
            fwd = Vec3(std::sin(t * 0.12f), 0.0f, std::cos(t * 0.12f));
            return;
        }
        const Vec3* loop = (style == 0) ? outer : inner;
        float speed = (style == 0) ? 9.0f : 1.5f;
        if (style == 3) speed = (std::fmod(t, 35.0f) < 20.0f) ? 9.0f : 0.0f;
        dist += speed * dt;
        float total = 0.0f;
        for (int i = 0; i < 4; ++i) total += lengthXZ(loop[(i + 1) % 4] - loop[i]);
        float at = std::fmod(dist, total);
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = loop[i], b = loop[(i + 1) % 4];
            const float L = lengthXZ(b - a);
            if (at <= L) {
                pos = a + (b - a) * (at / L);
                pos.y = 1.6f;
                fwd = normalizeSafe(b - a, Vec3(0, 0, 1));
                return;
            }
            at -= L;
        }
    }
};

// ---------------------------------------------------------------- one run ----
struct Run {
    uint32_t seed = 0;
    int    crashes = 0;          // pairs of traffic cars that hit each other
    int    newWrecks = 0;        // cars that came off the rail, for any reason
    int    bodies = 0;           // people a bumper reached at speed
    double meanSpeed = 0.0;
    double minSpeed = 0.0;       // lowest the town average got after the start
    double stoppedShare = 0.0;   // of all car seconds
    double longestStop = 0.0;    // any car, its own light not red, s
    double busStopped = 0.0;     // share of car seconds spent at a bus stop
    int    gridlocks = 0;        // nobody moves for 25 s
    int    laneChanges = 0;
    int    throughput = 0;       // cars through a junction
    int    overlaps = 0;         // frames of one car inside another
    int    minCars = 0;
    int    longMost = 0;         // long vehicles alive at once, worst
    int    busStops = 0;
    int    badBusStops = 0;      // ... somewhere nobody could pass, or at a junction
};

// A car, followed from one frame to the next. The vector is compacted as cars
// leave, so an index is nobody - but the clock every car carries only ever goes
// up by dt, and the order never changes.
struct Track {
    float clock = 0.0f;
    float stop = 0.0f;
    bool  changing = false;
    bool  junction = false;
    bool  wreck = false;
    bool  atStop = false;
};

// Per class, over every run.
struct Behaviour {
    int       spawned = 0;
    long long alive = 0;
    double following = 0.0, followSamples = 0.0;     // time gap, s
    double ratio = 0.0, ratioSamples = 0.0;          // speed over limit, free road
    double corner = 0.0, cornerSamples = 0.0;        // speed in a turn, m/s
    double laneChanges = 0.0;
    double seconds = 0.0, avenueSeconds = 0.0, kerbSeconds = 0.0;
    double stopSeconds = 0.0;
    double crashes = 0.0, bodies = 0.0;

    void add(const Behaviour& b) {
        spawned += b.spawned; alive += b.alive;
        following += b.following; followSamples += b.followSamples;
        ratio += b.ratio; ratioSamples += b.ratioSamples;
        corner += b.corner; cornerSamples += b.cornerSamples;
        laneChanges += b.laneChanges; seconds += b.seconds;
        avenueSeconds += b.avenueSeconds; kerbSeconds += b.kerbSeconds;
        stopSeconds += b.stopSeconds;
        crashes += b.crashes; bodies += b.bodies;
    }
    double gap() const     { return following / std::max(followSamples, 1.0); }
    double pace() const    { return ratio / std::max(ratioSamples, 1.0); }
    double turn() const    { return corner / std::max(cornerSamples, 1.0); }
    double changes() const { return 60.0 * laneChanges / std::max(avenueSeconds, 1.0); }
    double kerb() const    { return kerbSeconds / std::max(avenueSeconds, 1.0); }
};

// Where an accident came from, read off what the two were doing the frame before.
enum Cause { PileOn, BothInJunction, IntoJunction, RearEnd, LaneChange, Other, CauseCount };
static const char* kCauseName[CauseCount] = { "into a wreck", "both in a junction",
    "one in a junction, one not", "same lane", "during a lane change", "anything else" };

struct Totals { Behaviour kind[kKinds]; int cause[CauseCount] = {}; };

static void buildTown(RoadNet& net) {
    net.buildGrid({ -140.0f, -70.0f, 0.0f, 70.0f, 140.0f },
                  { -152.0f, -90.0f, -26.0f }, 2, 3.5f, 15.0f);
}

static uint32_t mixSeed(uint32_t i) {
    uint32_t h = i * 2654435761u + 0x9E3779B9u;
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h ? h : 1u;
}

static Run runCity(uint32_t seedIndex, float seconds, bool town, Totals& tot) {
    Run out;
    out.seed = seedIndex;
    const uint32_t seed = mixSeed(seedIndex + 1u);

    RoadNet net;
    if (town) buildTown(net);
    else { City city; city.installRoads(net); }
    WalkNet walk;
    walk.build(net);

    Traffic tr;
    tr.cfg.maxCars = town ? 24 : kCars;
    if (town) tr.cfg.recklessFrac = 0.0f;
    tr.init(&net, seed);

    std::vector<TrafficObstacle> obstacles;
    std::vector<VehicleSense> cars;
    HumanRig rig;
    rig.build();
    Crowd crowd;
    Character player;
    Camera cam;
    cam.style = (int)(seedIndex & 3u);
    cam.dist = 37.0f * (float)(seedIndex % 11u);
    const Vec3 townEye(0.0f, 1.6f, -90.0f);

    if (!town) {
        cam.step(0.0f);
        tr.setObstacles(&obstacles);
        tr.setCrossings(&walk.crossings());
        crowd.init(&rig, 16, mixSeed(seedIndex + 7777u), 18.0f);
        crowd.setCity(&walk, &net, &cars);
        crowd.populate(cam.pos, 58.0f);
        player.init(Vec3(0.0f, 0.0f, -74.0f), 0.0f);
        tr.prime(cam.pos);
    } else {
        tr.prime(townEye);
    }

    std::vector<Track> tracks, now;
    float lastBody[64];                  // when each of the crowd was last touched
    for (float& t : lastBody) t = -10.0f;
    for (int i = 0; i < tr.count(); ++i) {
        Track t;
        t.clock = tr.car(i).clock;
        t.junction = tr.car(i).inJunction;
        tracks.push_back(t);
        ++tot.kind[(int)tr.car(i).kind].spawned;
    }

    const int steps = (int)(seconds / kDt);
    double speedSum = 0.0, carSum = 0.0, stopSum = 0.0, busSum = 0.0;
    float  frozen = 0.0f;
    bool   counted = false;
    out.minSpeed = 1e9;
    out.minCars = 999;

    for (int step = 0; step < steps; ++step) {
        Vec3 eye = townEye, fwd(1, 0, 0);
        if (!town) {
            cam.step(kDt);
            eye = cam.pos;
            fwd = cam.fwd;
            obstacles.clear();
            for (int i = 0; i < crowd.count(); ++i) {
                const Actor& a = crowd.actor(i);
                TrafficObstacle o;
                o.pos = a.pos();
                o.vel = a.ctrl.state().velocity;
                o.radius = a.radius;
                o.id = a.entity;
                obstacles.push_back(o);
            }
        }
        tr.update(kDt, eye, fwd);

        // Who is still here. Everything in the old list either survived with its
        // clock one step further on or left; whatever is past the end is new.
        size_t k = 0;
        now.clear();
        for (int i = 0; i < tr.count(); ++i) {
            const float clock = tr.car(i).clock;
            size_t j = k;
            while (j < tracks.size() && tracks[j].clock + kDt != clock) ++j;
            Track t;
            if (j < tracks.size()) {
                t = tracks[j];
                k = j + 1;
            } else {
                t.junction = tr.car(i).inJunction;
                ++tot.kind[(int)tr.car(i).kind].spawned;
            }
            t.clock = clock;
            now.push_back(t);
        }
        tracks.swap(now);

        for (const TrafficImpact& im : tr.impacts()) {
            if (im.other > im.car) {
                const TrafficCar& a = tr.car(im.car);
                const TrafficCar& b = tr.car(im.other);
                // Two cars already lying in a heap that shift against each other
                // are one accident, not a new one every frame.
                if (a.wreckAge == 0.0f || b.wreckAge == 0.0f) {
                    ++out.crashes;
                    const Track& ta = tracks[(size_t)im.car];
                    const Track& tb = tracks[(size_t)im.other];
                    const int why = (ta.wreck || tb.wreck) ? PileOn
                                  : (ta.junction && tb.junction) ? BothInJunction
                                  : (ta.junction || tb.junction) ? IntoJunction
                                  : (ta.changing || tb.changing) ? LaneChange
                                  : a.lane.sameLane(b.lane) ? RearEnd : Other;
                    ++tot.cause[why];
                    tot.kind[(int)a.kind].crashes += 1.0;
                    tot.kind[(int)b.kind].crashes += 1.0;
                }
            }
            if (im.other < 0 && im.obstacleId >= 0 && im.speed > 2.2f) {
                // A bumper that stays in contact reports it every frame.
                float& last = lastBody[im.obstacleId & 63];
                const float at = (float)step * kDt;
                if (at - last > 1.0f) {
                    ++out.bodies;
                    tot.kind[(int)tr.car(im.car).kind].bodies += 1.0;
                }
                last = at;
            }
        }

        double sum = 0.0;
        int moving = 0, live = 0, longs = 0;
        for (int i = 0; i < tr.count(); ++i) {
            const TrafficCar& c = tr.car(i);
            Track& t = tracks[(size_t)i];
            t.wreck = c.wrecked();
            if (c.wrecked()) {
                if (c.wreckAge == 0.0f) ++out.newWrecks;
                t.stop = 0.0f;
                continue;
            }
            ++live;
            sum += c.speed;
            carSum += 1.0;
            if (c.kind == CarKind::Van) ++longs;
#ifndef OLD_TREE
            if (c.kind == CarKind::Minibus || c.kind == CarKind::BoxTruck) ++longs;
#endif
            if (c.speed > 0.3f) ++moving;
            if (c.speed < 0.5f) stopSum += 1.0;

            Behaviour& b = tot.kind[(int)c.kind];
            ++b.alive;
            b.seconds += kDt;

            bool red = false;
            if (!c.inJunction)
                red = net.light(net.nodeAhead(c.lane), c.lane.link) != Light::Green;
            if (c.speed > 1.0f) t.stop = 0.0f;
            else if (c.speed < 0.3f && !red) {
                t.stop += kDt;
                out.longestStop = std::max(out.longestStop, (double)t.stop);
            }

            const bool ch = (c.state == DriveState::Changing);
            if (ch && !t.changing) { ++out.laneChanges; b.laneChanges += 1.0; }
            t.changing = ch;
            if (c.inJunction && !t.junction) ++out.throughput;
            t.junction = c.inJunction;

            const int lanes = net.lanesOn(c.lane.link, c.lane.dir);
            if (lanes >= 2 && !c.inJunction) {
                b.avenueSeconds += kDt;
                if (c.lane.index == lanes - 1) b.kerbSeconds += kDt;
            }
            if (c.inJunction && c.turnCap < 50.0f && c.speed > 0.5f) {
                b.corner += c.speed;
                b.cornerSamples += 1.0;
            }
#ifndef OLD_TREE
            const bool atStop = c.stopping() && c.speed < 0.3f;
            if (atStop) {
                busSum += 1.0;
                b.stopSeconds += kDt;
                if (!t.atStop) {
                    ++out.busStops;
                    const float left = net.laneLength(c.lane) - c.s - c.halfLength;
                    if (lanes < 2 || c.inJunction || left < 14.0f ||
                        c.lane.index != lanes - 1) ++out.badBusStops;
                }
            }
            t.atStop = atStop;
#endif

            // The gap they keep, in seconds, to whoever is in front in the same
            // lane - only while both are rolling along together, which is when
            // a gap is a choice rather than a queue. And with nobody in front
            // and no corner coming, the speed they choose.
            if (!c.inJunction && !ch && c.speed > 4.0f) {
                float gap = 1e9f, ahead = 0.0f;
                for (int j = 0; j < tr.count(); ++j) {
                    if (j == i) continue;
                    const TrafficCar& o = tr.car(j);
                    if (o.inJunction || o.wrecked() || !o.lane.sameLane(c.lane)) continue;
                    const float d = o.s - c.s - o.halfLength - c.halfLength;
                    if (o.s > c.s && d < gap) { gap = d; ahead = o.speed; }
                }
                if (gap < 24.0f && std::fabs(ahead - c.speed) < 1.2f) {
                    b.following += gap / c.speed;
                    b.followSamples += 1.0;
                }
            }
        }
        for (int i = 0; i < tr.count(); ++i)
            for (int j = i + 1; j < tr.count(); ++j) {
                const TrafficCar& a = tr.car(i);
                const TrafficCar& b = tr.car(j);
                if (a.wrecked() || b.wrecked()) continue;
                if (lengthXZ(b.pos - a.pos) < a.halfWidth + b.halfWidth) ++out.overlaps;
            }

        speedSum += sum;
        out.longMost = std::max(out.longMost, longs);
        out.minCars = std::min(out.minCars, tr.count());
        if (step > 60 * 5 && live > 0)
            out.minSpeed = std::min(out.minSpeed, sum / (double)live);
        if (moving == 0 && live >= 6) {
            frozen += kDt;
            if (frozen > 25.0f && !counted) { ++out.gridlocks; counted = true; }
        } else { frozen = 0.0f; counted = false; }

        if (!town) {
            cars.clear();
            for (int i = 0; i < tr.count(); ++i) {
                const TrafficCar& c = tr.car(i);
                VehicleSense v;
                v.pos = c.pos;
                v.fwd = c.forward();
                v.pred1 = tr.predict(i, 1.0f);
                v.pred2 = tr.predict(i, 2.0f);
                v.vel = v.pred1 - c.pos;
                v.halfLength = c.halfLength;
                v.halfWidth = c.halfWidth;
                v.horn = c.horn > 0.0f;
                v.blinker = c.blinker;
                v.bodyVel = c.wrecked() ? c.vel : c.forward() * c.speed;
                v.yawRate = c.yawRate;
                cars.push_back(v);
            }
            walk.decay(kDt);
            crowd.stream(eye, fwd);
            crowd.think(kDt, player.state().pos, 0.34f);
            crowd.resolve(player, 0.34f, kDt);
        }
    }

    out.meanSpeed = carSum > 0.0 ? speedSum / carSum : 0.0;
    out.stoppedShare = carSum > 0.0 ? stopSum / carSum : 0.0;
    out.busStopped = carSum > 0.0 ? busSum / carSum : 0.0;
    return out;
}

#ifndef OLD_TREE
// ------------------------------------------------------- one driver at a time ---
// Averages over a city say what a class does among others; these say what it
// does. A driver of the wanted class is found the way the game finds one - by
// letting the streaming roll until it comes up - and then put on an empty road.
static bool rollKind(Traffic& tr, RoadNet& net, CarKind kind, int cars, uint32_t& seed,
                     int& who) {
    for (int tries = 0; tries < 20000; ++tries) {
        tr.cfg.maxCars = cars;
        tr.init(&net, mixSeed(seed++));
        tr.prime(Vec3(0, 0, 0));
        if (tr.count() < cars) continue;
        for (int i = 0; i < cars; ++i)
            if (tr.car(i).kind == kind) { who = i; return true; }
    }
    return false;
}

static void straightRoad(RoadNet& net, float half, int lanes, float speed) {
    net.clear();
    const int a = net.addNode(Vec3(0, 0, -half));
    const int b = net.addNode(Vec3(0, 0, half));
    net.addLink(a, b, lanes, lanes, 3.5f, speed);
    net.finish();
}

// The position as well as the place on the lane: the streaming asks where a car
// is before anything has moved it.
static void park(const RoadNet& net, TrafficCar& c, const LaneRef& lane, float s, float speed) {
    c.lane = lane;
    c.s = s;
    c.pos = net.lanePoint(lane, s);
    c.speed = speed;
    c.accel = 0.0f;
    c.lateral = c.lateralRate = 0.0f;
    c.state = DriveState::Cruise;
    c.inJunction = false;
    c.nextLane = LaneRef();
    c.turnCap = 99.0f;
    c.intentTurn = -2;
}

// Seconds from rest to 40 km/h, with nothing in the way.
static double launchTime(CarKind kind, int cars = 12) {
    uint32_t seed = 101u;
    double sum = 0.0;
    for (int n = 0; n < cars; ++n) {
        RoadNet net;
        straightRoad(net, 450.0f, 1, 22.0f);
        Traffic tr;
        int who = 0;
        if (!rollKind(tr, net, kind, 1, seed, who)) return -1.0;
        TrafficCar& c = tr.car(0);
        park(net, c, LaneRef{ 0, 0, 0 }, 100.0f, 0.0f);
        c.desiredSpeed = std::max(c.desiredSpeed, 17.0f);
        float t = 0.0f;
        while (t < 60.0f && tr.count() > 0 && tr.car(0).speed < 11.11f) {
            tr.update(kDt, tr.car(0).pos, Vec3(0, 0, 1));
            t += kDt;
        }
        sum += t;
    }
    return sum / (double)cars;
}

// Seconds of gap kept behind somebody doing a steady 36 km/h.
static double followGap(CarKind kind, int cars = 12) {
    uint32_t seed = 909u;
    double sum = 0.0;
    for (int n = 0; n < cars; ++n) {
        RoadNet net;
        straightRoad(net, 450.0f, 1, 18.0f);
        Traffic tr;
        int who = 0;
        if (!rollKind(tr, net, kind, 2, seed, who)) return -1.0;
        const int lead = 1 - who;
        park(net, tr.car(lead), LaneRef{ 0, 0, 0 }, 160.0f, 10.0f);
        park(net, tr.car(who), LaneRef{ 0, 0, 0 }, 120.0f, 10.0f);
        tr.car(who).desiredSpeed = 16.0f;
        double gap = 0.0;
        int samples = 0;
        for (int step = 0; step < 60 * 30; ++step) {
            tr.car(lead).speed = 10.0f;
            tr.car(lead).accel = 0.0f;
            tr.car(lead).desiredSpeed = 10.0f;
            tr.update(kDt, tr.car(who).pos, Vec3(0, 0, 1));
            if (tr.count() < 2) break;
            const TrafficCar& f = tr.car(who);
            const TrafficCar& l = tr.car(lead);
            if (step > 60 * 24 && f.speed > 4.0f) {
                gap += (l.s - f.s - l.halfLength - f.halfLength) / f.speed;
                ++samples;
            }
        }
        sum += gap / (double)std::max(samples, 1);
    }
    return sum / (double)cars;
}

// Where a car is round the bend of two streets, and how fast at the slowest.
static double cornerSpeed(CarKind kind, int cars = 12) {
    uint32_t seed = 5005u;
    double sum = 0.0;
    for (int n = 0; n < cars; ++n) {
        RoadNet net;
        const int a = net.addNode(Vec3(0, 0, -200.0f));
        const int b = net.addNode(Vec3(0, 0, 0));
        const int c0 = net.addNode(Vec3(-200.0f, 0, 0));      // a left hander
        net.addLink(a, b, 1, 1, 3.5f, 14.0f);
        net.addLink(b, c0, 1, 1, 3.5f, 14.0f);
        net.finish();
        Traffic tr;
        int who = 0;
        if (!rollKind(tr, net, kind, 1, seed, who)) return -1.0;
        park(net, tr.car(0), LaneRef{ 0, 0, 0 }, 110.0f, 9.0f);
        float slow = 99.0f;
        for (int step = 0; step < 60 * 30; ++step) {
            tr.update(kDt, tr.car(0).pos, Vec3(0, 0, 1));
            if (tr.count() < 1) break;
            if (tr.car(0).inJunction) slow = std::min(slow, tr.car(0).speed);
            else if (slow < 90.0f) break;
        }
        sum += slow;
    }
    return sum / (double)cars;
}

static void testClasses() {
    std::printf("\n[one driver at a time]\n");
    const CarKind who[] = { CarKind::Sports, CarKind::Muscle, CarKind::HotHatch, CarKind::EV,
                            CarKind::Police, CarKind::Taxi, CarKind::Executive, CarKind::Hatchback,
                            CarKind::Sedan, CarKind::SUV, CarKind::Estate, CarKind::Pickup,
                            CarKind::Van, CarKind::Minibus, CarKind::BoxTruck };
    double launch[kKinds] = {}, gap[kKinds] = {}, corner[kKinds] = {};
    std::printf("  %-18s %12s %14s %13s\n", "class", "0-40 km/h, s", "gap at 36, s", "corner, m/s");
    for (CarKind k : who) {
        launch[(int)k] = launchTime(k);
        gap[(int)k] = followGap(k);
        corner[(int)k] = cornerSpeed(k);
        std::printf("  %-18.18s %12.2f %14.2f %13.2f\n", carName(k), launch[(int)k],
                    gap[(int)k], corner[(int)k]);
    }
    auto L = [&](CarKind k) { return launch[(int)k]; };
    auto G = [&](CarKind k) { return gap[(int)k]; };
    auto C = [&](CarKind k) { return corner[(int)k]; };
    check(L(CarKind::Sports) < L(CarKind::Sedan) * 0.80, "a sports car is off the line before a sedan",
          L(CarKind::Sedan) - L(CarKind::Sports));
    check(L(CarKind::EV) < L(CarKind::Sedan), "and so is an electric one",
          L(CarKind::Sedan) - L(CarKind::EV));
    check(L(CarKind::BoxTruck) > L(CarKind::Sedan) * 1.5, "a box truck takes half as long again",
          L(CarKind::BoxTruck) - L(CarKind::Sedan));
    check(L(CarKind::Minibus) > L(CarKind::Van) && L(CarKind::Van) > L(CarKind::Sedan),
          "a bus is slower than a van, a van than a sedan", L(CarKind::Minibus));
    check(G(CarKind::Taxi) < G(CarKind::Sedan) * 0.92, "a cab follows closer than a sedan, s",
          G(CarKind::Taxi));
    check(G(CarKind::BoxTruck) > G(CarKind::Sedan) * 1.25, "a truck follows further back, s",
          G(CarKind::BoxTruck));
    check(G(CarKind::Taxi) > 0.65, "but nobody sits on anybody's bumper, s", G(CarKind::Taxi));
    check(C(CarKind::Sports) > C(CarKind::Sedan) * 1.15, "a sports car corners faster, m/s",
          C(CarKind::Sports));
    check(C(CarKind::BoxTruck) < C(CarKind::Sedan) * 0.80, "a truck creeps round, m/s",
          C(CarKind::BoxTruck));
}

// ----------------------------------------------------------- the population ---
static float chroma(const Vec3& c) {
    return std::max(c.x, std::max(c.y, c.z)) - std::min(c.x, std::min(c.y, c.z));
}

static void testPopulation() {
    std::printf("\n[the population]\n");
    RoadNet net;
    buildTown(net);
    int n[kKinds] = {}, reckless[kKinds] = {};
    int all = 0, neutral = 0, civil = 0, loudOther = 0, cabPaint = 0, policePaint = 0;
    int vans = 0, whiteVans = 0, longWorst = 0, sameSeed = 0;
    float worstHeadway = 9.0f, worstReaction = 9.0f;
    std::vector<uint32_t> seen;
    for (uint32_t k = 0; k < 400; ++k) {
        Traffic tr;
        tr.cfg.maxCars = kCars;
        tr.init(&net, mixSeed(k + 31u));
        tr.prime(Vec3(0.0f, 0.0f, -90.0f));
        int longs = 0;
        for (int i = 0; i < tr.count(); ++i) {
            const TrafficCar& c = tr.car(i);
            ++all;
            ++n[(int)c.kind];
            if (c.reckless) ++reckless[(int)c.kind];
            if (c.kind == CarKind::Van || c.kind == CarKind::Minibus ||
                c.kind == CarKind::BoxTruck) ++longs;
            worstHeadway = std::min(worstHeadway, c.drive.headway);
            worstReaction = std::min(worstReaction, c.reaction);
            for (int j = 0; j < i; ++j) if (tr.car(j).seed == c.seed) ++sameSeed;

            const bool cab = c.kind == CarKind::Taxi;
            const bool toy = c.kind == CarKind::Sports || c.kind == CarKind::Muscle ||
                             c.kind == CarKind::HotHatch;
            if (cab) {
                if (std::fabs(c.paint.x - 0.93f) < 0.01f && std::fabs(c.paint.y - 0.60f) < 0.01f) ++cabPaint;
                continue;
            }
            ++civil;
            if (chroma(c.paint) < 0.06f) ++neutral;
            if (!toy && chroma(c.paint) > 0.40f) ++loudOther;
            if (c.kind == CarKind::Police && chroma(c.paint) < 0.06f) ++policePaint;
            if (c.kind == CarKind::Van || c.kind == CarKind::BoxTruck) {
                ++vans;
                if (c.paint.x > 0.75f && chroma(c.paint) < 0.06f) ++whiteVans;
            }
        }
        longWorst = std::max(longWorst, longs);
    }
    auto share = [&](CarKind k) { return 100.0 * n[(int)k] / (double)std::max(all, 1); };
    auto wild  = [&](CarKind k) { return 100.0 * reckless[(int)k] / (double)std::max(n[(int)k], 1); };
    const double toys = share(CarKind::Sports) + share(CarKind::Muscle) + share(CarKind::HotHatch);
    check(std::fabs(share(CarKind::Taxi) - 25.0) < 3.0, "a quarter of the street is cabs, %",
          share(CarKind::Taxi));
    check(share(CarKind::Sedan) > 13.0 && share(CarKind::SUV) > 13.0,
          "then sedans and SUVs, %", share(CarKind::Sedan) + share(CarKind::SUV));
    check(share(CarKind::Police) > 1.0 && share(CarKind::Police) < 3.5, "a couple of police, %",
          share(CarKind::Police));
    check(toys > 1.0 && toys < 4.5, "and the odd toy, %", toys);
    check(share(CarKind::Rally) < 0.4, "a rally car about never, %", share(CarKind::Rally));
    check(longWorst <= 3, "never more than three long ones at once", (double)longWorst);
    check(cabPaint == n[(int)CarKind::Taxi], "every cab is cab yellow", (double)cabPaint);
    check(std::fabs(100.0 * neutral / (double)civil - 78.0) < 7.0,
          "most of the rest is white, black, grey or silver, %", 100.0 * neutral / (double)civil);
    check(loudOther == 0, "nothing sensible is painted a primary", (double)loudOther);
    check(policePaint == n[(int)CarKind::Police], "the police are white or black", (double)policePaint);
    check(whiteVans > vans / 2, "vans and trucks mostly white, %",
          100.0 * whiteVans / (double)std::max(vans, 1));
    check(reckless[(int)CarKind::Police] + reckless[(int)CarKind::Minibus] == 0,
          "no policeman or bus driver runs a yellow", 0.0);
    check(wild(CarKind::Taxi) > wild(CarKind::Sedan) * 1.5, "cabs do, more than sedans, %",
          wild(CarKind::Taxi));
    check(sameSeed == 0, "no two cars on the road share a seed", (double)sameSeed);
    check(worstHeadway > 0.45f, "the shortest headway anybody has, x", (double)worstHeadway);
    check(worstReaction > 0.12f, "the quickest reaction, s", (double)worstReaction);
}

// -------------------------------------------------------------------- kerb ---
// A bus, two lanes and a block: it stops, somewhere sensible, for a few seconds,
// with the hazards on - and the car behind goes round it. On a street with one
// lane it does not stop at all.
static void testBusStop() {
    std::printf("\n[a bus, a stop and the car behind]\n");
    uint32_t seed = 3u;
    int stops = 0, hazards = 0, passed = 0, offMiddle = 0, runs = 0, narrow = 0;
    double longest = 0.0, shortest = 99.0;
    for (int n = 0; n < 24; ++n) {
        for (int lanes = 1; lanes <= 2; ++lanes) {
            RoadNet net;
            const int a = net.addNode(Vec3(0, 0, -160.0f));
            const int b = net.addNode(Vec3(0, 0, -40.0f));
            const int c0 = net.addNode(Vec3(0, 0, 60.0f));
            net.addLink(a, b, lanes, lanes, 3.5f, 14.0f);
            net.addLink(b, c0, lanes, lanes, 3.5f, 14.0f);
            net.finish();
            Traffic tr;
            int who = 0;
            if (!rollKind(tr, net, CarKind::Minibus, 2, seed, who)) continue;
            const int other = 1 - who;
            park(net, tr.car(who), LaneRef{ 0, 0, lanes - 1 }, 95.0f, 8.0f);
            park(net, tr.car(other), LaneRef{ 0, 0, lanes - 1 }, 70.0f, 8.0f);
            tr.car(who).stopAt = tr.car(other).stopAt = -1.0f;
            tr.car(other).desiredSpeed = 13.0f;
            float held = 0.0f;
            bool went = false, behind = true;
            for (int step = 0; step < 60 * 26; ++step) {
                tr.update(kDt, tr.car(who).pos, Vec3(0, 0, 1));
                if (tr.count() < 2) break;
                const TrafficCar& bus = tr.car(who);
                const TrafficCar& o = tr.car(other);
                if (bus.lane.link != 1) continue;
                if (bus.lane.dir != 0) break;
                if (bus.stopping() && bus.speed < 0.3f) {
                    held += kDt;
                    if (bus.blinker > 1.5f) ++hazards;
                    const float left = net.laneLength(bus.lane) - bus.s - bus.halfLength;
                    if (left < 14.0f || bus.s < 10.0f) ++offMiddle;
                    if (o.lane.link == 1 && o.lane.dir == 0 && o.s > bus.s + 3.0f && behind) went = true;
                }
            }
            if (lanes == 1) { if (held > 0.5f) ++narrow; continue; }
            ++runs;
            if (held > 0.5f) {
                ++stops;
                longest = std::max(longest, (double)held);
                shortest = std::min(shortest, (double)held);
                if (went) ++passed;
            }
        }
    }
    check(stops > runs / 3, "it stops, more often than not", (double)stops);
    check(stops < runs, "but nobody rings every time", (double)(runs - stops));
    check(shortest > 2.0 && longest < 9.0, "for a few seconds, the longest", longest);
    check(hazards > 0, "with its hazards on", (double)hazards);
    check(offMiddle == 0, "in the middle of the block", (double)offMiddle);
    check(passed * 3 > stops, "and the car behind goes round it", (double)passed);
    check(narrow == 0, "never where there is nowhere to go round", (double)narrow);
}

// A cab on its own in the kerb lane of an avenue, long enough to think of it.
static void testFare() {
    std::printf("\n[a cab looking for a fare]\n");
    uint32_t seed = 77u;
    int tried = 0, crawled = 0;
    float slowest = 99.0f, over = 0.0f;
    for (int n = 0; n < 12; ++n) {
        RoadNet net;
        straightRoad(net, 450.0f, 2, 14.0f);
        Traffic tr;
        int who = 0;
        if (!rollKind(tr, net, CarKind::Taxi, 1, seed, who)) continue;
        park(net, tr.car(0), LaneRef{ 0, 0, 1 }, 60.0f, 11.0f);
        ++tried;
        bool did = false;
        for (int step = 0; step < 60 * 45; ++step) {
            tr.update(kDt, tr.car(0).pos, Vec3(0, 0, 1));
            if (tr.count() < 1 || tr.car(0).lane.dir != 0) break;
            if (tr.car(0).fareT > 0.0f) {
                did = true;
                slowest = std::min(slowest, tr.car(0).speed);
                over = std::max(over, tr.car(0).lateral);
            }
        }
        if (did) ++crawled;
    }
    check(crawled > tried / 2, "it has slowed down along the kerb", (double)crawled);
    check(slowest > 4.0f && slowest < 9.5f, "to a crawl, not a stop, m/s", (double)slowest);
    check(over > 0.12f && over < 0.45f, "and drifted over towards it, m", (double)over);
}

// A bonnet over a red stop line goes back behind it.
static void testReverse() {
    std::printf("\n[over the line]\n");
    RoadNet net;
    const int s = net.addNode(Vec3(0, 0, -200.0f));
    const int m = net.addNode(Vec3(0, 0, 0));
    const int n = net.addNode(Vec3(0, 0, 200.0f));
    const int w = net.addNode(Vec3(-200.0f, 0, 0));
    const int e = net.addNode(Vec3(200.0f, 0, 0));
    net.addLink(s, m, 2, 2, 3.5f, 14.0f);
    net.addLink(m, n, 2, 2, 3.5f, 14.0f);
    net.addLink(w, m, 2, 2, 3.5f, 14.0f);
    net.addLink(m, e, 2, 2, 3.5f, 14.0f);
    net.finish();
    Traffic tr;
    tr.cfg.maxCars = 1;
    tr.cfg.recklessFrac = 0.0f;
    tr.init(&net, 0xBACCu);
    tr.prime(Vec3(0, 0, -100.0f));
    if (tr.count() < 1) { check(false, "a car to put over the line", 0.0); return; }
    for (int k = 0; k < 60 * 40 && net.light(m, 0) != Light::Yellow; ++k) net.updateSignals(kDt);
    for (int k = 0; k < 60 * 4 && net.light(m, 0) != Light::Red; ++k) net.updateSignals(kDt);
    TrafficCar& c = tr.car(0);
    park(net, c, LaneRef{ 0, 0, 0 }, net.laneLength(LaneRef{ 0, 0, 0 }) - 0.4f, 0.0f);
    bool backed = false;
    float most = 0.0f;
    for (int step = 0; step < 60 * 7; ++step) {
        const float was = tr.car(0).s;
        tr.update(kDt, tr.car(0).pos, Vec3(0, 0, 1));
        if (tr.car(0).reversing) backed = true;
        most = std::max(most, was - tr.car(0).s);
    }
    const float nose = tr.car(0).s + tr.car(0).halfLength - net.laneLength(tr.car(0).lane);
    check(backed, "it puts it in reverse", backed ? 1.0 : 0.0);
    check(nose < 0.05f && nose > -1.0f, "until the bonnet is behind the line, m", (double)nose);
    check(most < 0.02f, "at less than a walk, m a frame", (double)most);
    check(!tr.car(0).reversing, "and then it stops", 0.0);
}

// The same seed is the same street.
static void testSame() {
    std::printf("\n[determinism]\n");
    double sum[2] = { 0.0, 0.0 };
    for (int k = 0; k < 2; ++k) {
        Totals t;
        const Run r = runCity(5u, 30.0f, true, t);
        sum[k] = r.meanSpeed * 1000.0 + r.throughput + r.laneChanges * 0.01;
    }
    check(sum[0] == sum[1], "the same seed drives the same town twice", sum[0] - sum[1]);
}
#endif

// --------------------------------------------------------------- statistics ---
struct Dist { double mean = 0, median = 0, p90 = 0, worst = 0, se = 0; };

static Dist dist(std::vector<double> v, bool lowIsBad) {
    Dist d;
    if (v.empty()) return d;
    for (double x : v) d.mean += x;
    d.mean /= (double)v.size();
    for (double x : v) d.se += (x - d.mean) * (x - d.mean);
    d.se = std::sqrt(d.se / (double)v.size()) / std::sqrt((double)v.size());
    std::sort(v.begin(), v.end());
    if (lowIsBad) std::reverse(v.begin(), v.end());
    d.median = v[v.size() / 2];
    d.p90 = v[std::min(v.size() - 1, v.size() * 9 / 10)];
    d.worst = v.back();
    return d;
}

int main(int argc, char** argv) {
    int seeds = 48, first = 0;
    float seconds = 180.0f;
    bool town = false;
    const char* csv = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-seeds") && i + 1 < argc) seeds = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-first") && i + 1 < argc) first = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-sec") && i + 1 < argc) seconds = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-town")) town = true;
        else if (!std::strcmp(argv[i], "-csv") && i + 1 < argc) csv = argv[++i];
    }

    std::printf("traffic_mix - %d seeds x %.0f s, %s\n", seeds, seconds,
                town ? "the grid of traffic_flow" : "the village and its crowd");

    std::vector<Run> runs((size_t)seeds);
    std::vector<Totals> part((size_t)seeds);
    std::atomic<int> next(0);
    const int n = std::max(1, std::min(10, (int)std::thread::hardware_concurrency() / 2));
    std::vector<std::thread> pool;
    for (int t = 0; t < n; ++t)
        pool.emplace_back([&]() {
            for (int i = next++; i < seeds; i = next++)
                runs[(size_t)i] = runCity((uint32_t)(first + i), seconds, town, part[(size_t)i]);
        });
    for (std::thread& t : pool) t.join();

    Totals tot;
    for (const Totals& p : part) {
        for (int k = 0; k < kKinds; ++k) tot.kind[k].add(p.kind[k]);
        for (int k = 0; k < CauseCount; ++k) tot.cause[k] += p.cause[k];
    }

    if (csv) {
        FILE* f = nullptr;
        if (fopen_s(&f, csv, "w") == 0 && f) {
            std::fprintf(f, "seed,crashes,wrecks,bodies,speed,minspeed,stopped,longest,"
                            "gridlock,changes,through,overlaps,mincars\n");
            for (const Run& r : runs)
                std::fprintf(f, "%u,%d,%d,%d,%.3f,%.3f,%.4f,%.1f,%d,%d,%d,%d,%d\n", r.seed,
                             r.crashes, r.newWrecks, r.bodies, r.meanSpeed, r.minSpeed,
                             r.stoppedShare, r.longestStop, r.gridlocks, r.laneChanges,
                             r.throughput, r.overlaps, r.minCars);
            std::fclose(f);
        }
    }

    auto column = [&](const char* name, bool lowIsBad, auto get) {
        std::vector<double> v;
        for (const Run& r : runs) v.push_back((double)get(r));
        const Dist d = dist(v, lowIsBad);
        std::printf("  %-34s mean %8.3f +- %6.3f  median %8.3f  p90 %8.3f  worst %8.3f\n",
                    name, d.mean, d.se, d.median, d.p90, d.worst);
        return d;
    };
    std::printf("\n[distribution over the seeds]\n");
    const Dist dCrash = column("crashes, pairs", false, [](const Run& r) { return r.crashes; });
    column("cars wrecked", false, [](const Run& r) { return r.newWrecks; });
    column("bumpers into bodies", false, [](const Run& r) { return r.bodies; });
    const Dist dSpeed = column("mean speed, m/s", true, [](const Run& r) { return r.meanSpeed; });
    column("town average at its lowest, m/s", true, [](const Run& r) { return r.minSpeed; });
    const Dist dHalt = column("share of time stopped", false, [](const Run& r) { return r.stoppedShare; });
    const Dist dBus = column("... of which at a bus stop", false, [](const Run& r) { return r.busStopped; });
    const Dist dStop = column("longest stop, light not red, s", false, [](const Run& r) { return r.longestStop; });
    const Dist dGrid = column("gridlocks (nobody moves 25 s)", false, [](const Run& r) { return r.gridlocks; });
    column("lane changes", true, [](const Run& r) { return r.laneChanges; });
    const Dist dThru = column("junction passes", true, [](const Run& r) { return r.throughput; });
    const Dist dOver = column("frames of one car inside another", false, [](const Run& r) { return r.overlaps; });
    column("bus stops made", true, [](const Run& r) { return r.busStops; });
    const Dist dLong = column("long vehicles alive, most", false, [](const Run& r) { return r.longMost; });
    column("cars on the road, fewest", true, [](const Run& r) { return r.minCars; });
    int anyCrash = 0, anyGrid = 0, busStops = 0, badStops = 0, slow = 0, anyOver = 0;
    for (const Run& r : runs) {
        if (r.crashes > 0) ++anyCrash;
        if (r.gridlocks > 0) ++anyGrid;
        if (r.meanSpeed < 5.0) ++slow;
        if (r.overlaps > 0) ++anyOver;
        busStops += r.busStops;
        badStops += r.badBusStops;
    }
    std::printf("  of %d seeds: %d with a crash, %d with a gridlock, %d under 5 m/s, %d with an overlap\n",
                seeds, anyCrash, anyGrid, slow, anyOver);

    std::printf("\n[accidents, by what the two were doing]\n");
    for (int k = 0; k < CauseCount; ++k)
        std::printf("  %-28s %5d  (%.3f a run)\n", kCauseName[k], tot.cause[k],
                    (double)tot.cause[k] / (double)std::max(seeds, 1));

    std::printf("\n[who is on the road]\n");
    int all = 0;
    long long aliveAll = 0;
    for (int k = 0; k < kKinds; ++k) {
        all += tot.kind[k].spawned;
        aliveAll += tot.kind[k].alive;
    }
    std::printf("  %-18s %8s %8s %7s %8s %9s %7s %8s %8s %7s\n", "class", "spawned", "alive",
                "gap, s", "turn m/s", "changes/m", "kerb", "at stops", "crash/h", "body/h");
    for (int k = 0; k < kKinds; ++k) {
        const Behaviour& b = tot.kind[k];
        std::printf("  %-18.18s %7.2f%% %7.2f%% %7.2f %8.2f %9.2f %6.1f%% %7.2f%% %8.2f %7.2f\n",
                    carName((CarKind)k),
                    100.0 * b.spawned / std::max(all, 1),
                    100.0 * (double)b.alive / (double)std::max(aliveAll, 1LL),
                    b.gap(), b.turn(), b.changes(), 100.0 * b.kerb(),
                    100.0 * b.stopSeconds / std::max(b.seconds, 1.0),
                    3600.0 * b.crashes / std::max(b.seconds, 1.0),
                    3600.0 * b.bodies / std::max(b.seconds, 1.0));
    }
    // What the tree before the mix measured, same roads, same crowd, same camera,
    // over 960 seeds of it. A mean over forty eight runs wanders by a few percent,
    // so each bound is the old figure and the width of that.
    std::printf("\n[against the street before the mix]\n");
    if (!town) {
        check(dSpeed.mean > 3.671 * 0.92, "mean speed, at worst 8% down on 3.67 m/s", dSpeed.mean);
        check(dCrash.mean < 1.849 * 1.10, "crashes a run, no more than 1.85", dCrash.mean);
        check(dHalt.mean - dBus.mean < 0.416 + 0.045, "time stopped, no more than 0.416", dHalt.mean);
        check(dStop.mean < 62.1 + 14.0, "longest stop off a red, no more than 62 s", dStop.mean);
        check(dGrid.mean < 0.036 + 0.065, "gridlocks a run, no more than 0.036", dGrid.mean);
        check(dThru.mean > 188.9 * 0.92, "junction passes, at worst 8% down on 189", dThru.mean);
        check(dOver.mean < 0.512 + 0.45, "frames of overlap, no more than 0.51", dOver.mean);
    } else {
        check(dSpeed.mean > 5.199 * 0.92, "mean speed, at worst 8% down on 5.20 m/s", dSpeed.mean);
        check(dCrash.mean < 0.121, "crashes a run, no more than 0.12", dCrash.mean);
        check(dHalt.mean - dBus.mean < 0.252 + 0.012, "time stopped, no more than 0.252", dHalt.mean);
        check(dGrid.mean < 0.02, "no gridlocks", dGrid.mean);
        check(dThru.mean > 168.6 * 0.96, "junction passes, no fewer than 169", dThru.mean);
    }
#ifndef OLD_TREE
    auto B = [&](CarKind k) -> const Behaviour& { return tot.kind[(int)k]; };
    std::printf("\n[what the classes do among others]\n");
    check(B(CarKind::Taxi).gap() < B(CarKind::Sedan).gap() &&
          B(CarKind::Sedan).gap() < B(CarKind::BoxTruck).gap(),
          "cabs follow closest, then sedans, then trucks, s", B(CarKind::Taxi).gap());
    check(B(CarKind::Taxi).changes() > B(CarKind::Sedan).changes(),
          "cabs change lane more than sedans, a minute", B(CarKind::Taxi).changes());
    check(B(CarKind::Minibus).changes() < B(CarKind::Sedan).changes(),
          "a bus less, a minute", B(CarKind::Minibus).changes());
    check(B(CarKind::Minibus).kerb() > 0.60 && B(CarKind::BoxTruck).kerb() > 0.55,
          "buses and trucks keep to the kerb lane", B(CarKind::Minibus).kerb());
    check(B(CarKind::BoxTruck).turn() < B(CarKind::Sedan).turn() &&
          B(CarKind::Sedan).turn() < B(CarKind::Sports).turn(),
          "trucks turn slower than sedans, sedans than sports cars, m/s",
          B(CarKind::Sedan).turn());
    check((double)tot.cause[LaneChange] / (double)seeds < 0.10,
          "nobody is created beside a car that is moving over",
          (double)tot.cause[LaneChange] / (double)seeds);
    check(busStops > 0, "buses did stop", (double)busStops);
    check(badStops == 0, "and never in a single lane or at a junction", (double)badStops);
    check(dLong.worst <= 3.0, "three long vehicles at the most", dLong.worst);

    testClasses();
    testPopulation();
    testBusStop();
    testFare();
    testReverse();
    testSame();
#else
    (void)dLong; (void)busStops; (void)badStops;
#endif

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}
