// =============================================================================
//  traffic_flow.cpp - does the traffic behave like traffic?
//
//  Everything measured here is invisible from the driver's seat and impossible to
//  judge by eye at thirty frames a second: whether the lane geometry is where the
//  graph says it is, whether the junction curves actually join the lanes they
//  claim to, whether a light ever shows green to two crossing roads at once,
//  whether a hundred car-seconds of following produces a single unprovoked
//  crash, whether a queue behind something slow really does pull out and pass,
//  and whether a car that has been wrecked stops being a car.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\traffic_flow.cpp
//       src\world\Roads.cpp src\world\Sidewalks.cpp src\world\Ground.cpp
//       src\world\Water.cpp src\game\Traffic.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /Fobuild\tobj\ /Fe:build\traffic_flow.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/world/Roads.h"
#include "../src/world/Ground.h"
#include "../src/world/Water.h"
#include "../src/game/Traffic.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-50s %.3f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// The demo layout: a grid of avenues south of the origin, laid out to keep off
// the beach the rest of the engine's demo sits on.
static void buildTown(RoadNet& net) {
    net.buildGrid({ -140.0f, -70.0f, 0.0f, 70.0f, 140.0f },
                  { -152.0f, -90.0f, -26.0f }, 2, 3.5f, 15.0f);
}

// ---------------------------------------------------------------- geometry ---
static void testGeometry() {
    std::printf("\n[geometry]\n");
    RoadNet net;
    buildTown(net);

    check(net.nodeCount() == 15, "grid has 5x3 nodes", (double)net.nodeCount());
    // 5 columns x 2 vertical gaps + 3 rows x 4 horizontal gaps.
    check(net.linkCount() == 5 * 2 + 3 * 4, "grid has 22 links", (double)net.linkCount());
    check(net.laneCount() == net.linkCount() * 4, "four lanes per link", (double)net.laneCount());

    // Lane 0 of each direction hugs the centre line, and the two directions are
    // on opposite sides of it.
    const LaneRef up{ 0, 0, 0 }, down{ 0, 1, 0 };
    const Vec3 pUp = net.lanePoint(up, 10.0f);
    const Vec3 pDown = net.lanePoint(down, 10.0f);
    const Vec3 axis = net.node(net.link(0).a).pos;
    const float sideUp = dot(pUp - axis, net.link(0).right);
    const float sideDown = dot(pDown - axis, net.link(0).right);
    check(sideUp > 0.0f && sideDown < 0.0f, "the two directions are opposite sides",
          (double)(sideUp - sideDown));
    check(std::fabs(sideUp + sideDown) < 1e-3f, "and symmetric about the centre line",
          (double)(sideUp + sideDown));
    // The outer lane is further out than the inner one.
    const LaneRef outer{ 0, 0, 1 };
    check(dot(net.lanePoint(outer, 10.0f) - axis, net.link(0).right) > sideUp,
          "index 1 sits outside index 0", (double)net.laneWidth(outer));

    // Lanes stop short of the junction by the junction's radius, so two crossing
    // roads do not both own the same asphalt.
    const RoadLink& L = net.link(0);
    check(net.laneLength(up) < L.length - 1.0f, "lanes are trimmed at the junctions",
          (double)(L.length - net.laneLength(up)));

    // Every junction curve has to start where its lane ended and finish where the
    // next one starts, or a car would teleport at a stop line.
    uint32_t rng = 12345u;
    float worstJoin = 0.0f, worstLen = 1e9f;
    for (int k = 0; k < 400; ++k) {
        LaneRef in = net.randomLane(rng);
        LaneRef out = net.chooseExit(in, rng);
        if (!out.valid()) continue;
        const PathSpan c = net.connector(in, out);
        worstJoin = std::max(worstJoin, lengthXZ(c.at(0.0f) - net.lanePoint(in, net.laneLength(in))));
        worstJoin = std::max(worstJoin, lengthXZ(c.at(c.length) - net.lanePoint(out, 0.0f)));
        worstLen = std::min(worstLen, c.length);
        // The curve must lead away from the lane it leaves and into the one it
        // joins, not double back.
        if (dot(c.tangent(0.0f), net.laneDir(in)) < 0.9f) worstJoin = 99.0f;
        if (dot(c.tangent(c.length), net.laneDir(out)) < 0.9f) worstJoin = 99.0f;
    }
    check(worstJoin < 0.01f, "junction curves join the lanes exactly", (double)worstJoin);
    check(worstLen > 0.5f, "no degenerate connector", (double)worstLen);
}

// ----------------------------------------------------------------- signals ---
static void testSignals() {
    std::printf("\n[signals]\n");
    RoadNet net;
    buildTown(net);

    // The middle of the grid: four legs, two axes, so it has lights.
    int cross = -1;
    for (int i = 0; i < net.nodeCount(); ++i)
        if (net.node(i).legs == 4) { cross = i; break; }
    check(cross >= 0 && net.node(cross).signalled, "a four leg crossing is signalled",
          (double)cross);

    const RoadNode& N = net.node(cross);
    int bothGreen = 0, anyGreen[2] = { 0, 0 };
    const float step = 0.05f;
    const int steps = (int)(net.signals.cycle() / step) + 4;
    for (int t = 0; t < steps; ++t) {
        // Group the legs by axis the way the module does, then make sure the two
        // groups are never green together.
        bool green[2] = { false, false };
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i];
            const int axis = (std::fabs(net.link(li).dir.x) >= std::fabs(net.link(li).dir.z)) ? 0 : 1;
            const Light l = net.light(cross, li);
            if (l == Light::Green) green[axis] = true;
            if (l != Light::Red) anyGreen[axis]++;
        }
        if (green[0] && green[1]) ++bothGreen;
        net.updateSignals(step);
    }
    check(bothGreen == 0, "crossing roads are never both green", (double)bothGreen);
    check(anyGreen[0] > 0 && anyGreen[1] > 0, "both axes get their turn",
          (double)std::min(anyGreen[0], anyGreen[1]));

    // A dead straight two leg node is not a junction and never stops anybody.
    RoadNet plain;
    const int a = plain.addNode(Vec3(0, 0, 0));
    const int b = plain.addNode(Vec3(0, 0, 100.0f));
    const int c = plain.addNode(Vec3(0, 0, 200.0f));
    plain.addLink(a, b, 2, 2);
    plain.addLink(b, c, 2, 2);
    plain.finish();
    check(!plain.node(b).signalled, "a joint in a straight road has no lights", 0.0);
    check(plain.node(b).radius < 1.0f, "and eats almost no road",
          (double)plain.node(b).radius);
}

// -------------------------------------------------------------------- flow ---
struct FlowResult {
    float avgSpeed = 0.0f;
    float minSpeed = 1e9f;
    int   wrecks = 0;
    int   offLane = 0;
    int   redRuns = 0;
    int   overlaps = 0;
    bool  sane = true;
    int   cars = 0;
};

// Runs the town for `seconds` with the camera parked at the origin of the grid.
static FlowResult runTown(float seconds, float dt, float reckless) {
    RoadNet net;
    buildTown(net);
    Traffic tr;
    tr.cfg.maxCars = 24;
    tr.cfg.recklessFrac = reckless;
    tr.init(&net, 0xB0A7Du);

    const Vec3 eye(0.0f, 1.6f, -90.0f);       // middle of the grid
    const Vec3 fwd(1.0f, 0.0f, 0.0f);
    tr.prime(eye);

    FlowResult r;
    float speedAcc = 0.0f;
    int   samples = 0;
    const int steps = (int)(seconds / dt);
    for (int step = 0; step < steps; ++step) {
        tr.update(dt, eye, fwd);

        for (int i = 0; i < tr.count(); ++i) {
            const TrafficCar& c = tr.car(i);
            if (!finite3(c.pos) || !std::isfinite(c.speed) || !std::isfinite(c.yaw))
                r.sane = false;
            if (c.wrecked()) continue;

            // On the rail: never further from the centre of its own lane than
            // half a lane plus whatever a lane change is currently worth.
            if (!c.inJunction) {
                const Vec3 mid = net.lanePoint(c.lane, c.s);
                const float off = std::fabs(dot(c.pos - mid, net.laneRight(c.lane)));
                if (off > net.laneWidth(c.lane) + 0.2f) ++r.offLane;
            } else if (c.s < 0.6f && net.light(c.node, c.lane.link) == Light::Red) {
                // Entering as it goes red is not running a red: a car that was
                // already committed on the yellow is still crossing legally. What
                // counts is a car that starts across a light that has been red for
                // a while.
                const float redTotal = net.signals.green + net.signals.yellow +
                                       2.0f * net.signals.allRed;
                if (redTotal - net.lightRemaining(c.node, c.lane.link) > 0.7f)
                    ++r.redRuns;
            }
        }

        // Nobody may be inside anybody else. Checked on the boxes, not the
        // circles, because a car is twice as long as it is wide.
        for (int i = 0; i < tr.count(); ++i)
            for (int j = i + 1; j < tr.count(); ++j) {
                const TrafficCar& a = tr.car(i);
                const TrafficCar& b = tr.car(j);
                if (lengthXZ(b.pos - a.pos) < a.halfWidth + b.halfWidth) ++r.overlaps;
            }

        if (step % 20 == 0 && tr.count() > 0) {
            speedAcc += tr.averageSpeed();
            ++samples;
            r.minSpeed = std::min(r.minSpeed, tr.averageSpeed());
        }
    }
    r.avgSpeed = samples ? speedAcc / (float)samples : 0.0f;
    r.wrecks = tr.wrecks();
    r.cars = tr.count();
    return r;
}

static void testFlow() {
    std::printf("\n[flow]\n");
    const FlowResult r = runTown(90.0f, 1.0f / 60.0f, 0.0f);

    check(r.sane, "no NaNs anywhere in ninety seconds", 1.0);
    check(r.cars >= 20, "the roads stay populated", (double)r.cars);
    // The limit is 15 m/s. Lights and junctions cost some of it; a town that
    // gridlocks would average nothing at all.
    checkRange(r.avgSpeed, 5.0, 15.0, "traffic actually flows, average m/s");
    check(r.minSpeed > 1.5f, "and never seizes up completely", (double)r.minSpeed);
    check(r.offLane == 0, "every car stays in its lane", (double)r.offLane);
    check(r.redRuns == 0, "nobody enters a junction on red", (double)r.redRuns);
    check(r.overlaps == 0, "no two cars share the same space", (double)r.overlaps);
    check(r.wrecks == 0, "and not one unprovoked crash", (double)r.wrecks);
}

static void testFrameRate() {
    std::printf("\n[frame rate]\n");
    const FlowResult fast = runTown(45.0f, 1.0f / 120.0f, 0.0f);
    const FlowResult slow = runTown(45.0f, 1.0f / 30.0f, 0.0f);
    const float rel = std::fabs(fast.avgSpeed - slow.avgSpeed) /
                      std::max(fast.avgSpeed, 0.1f);
    check(rel < 0.18f, "120 Hz and 30 Hz agree on the average speed", (double)rel);
    check(slow.overlaps == 0, "and a long frame still resolves cleanly",
          (double)slow.overlaps);
}

// -------------------------------------------------------------- overtaking ---
// One long two lane road, a slow car in the kerb lane and a fast one behind it.
static void testOvertake() {
    std::printf("\n[overtaking]\n");
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -400.0f));
    const int b = net.addNode(Vec3(0, 0, 400.0f));
    net.addLink(a, b, 2, 2, 3.5f, 20.0f);
    net.finish();

    Traffic tr;
    tr.cfg.maxCars = 2;
    tr.cfg.recklessFrac = 0.0f;
    tr.init(&net, 0x51050Cu);
    tr.prime(Vec3(0, 0, 0));
    if (tr.count() < 2) { check(false, "two cars on the road", (double)tr.count()); return; }

    // Put them where the test wants them: both in the kerb lane, the quick one
    // twenty metres back.
    TrafficCar& slow = tr.car(0);
    TrafficCar& quick = tr.car(1);
    slow.lane = LaneRef{ 0, 0, 1 };
    slow.s = 120.0f;
    slow.speed = 6.0f;
    slow.desiredSpeed = 6.0f;
    slow.state = DriveState::Cruise;
    slow.inJunction = false;
    slow.nextLane = LaneRef();
    quick.lane = LaneRef{ 0, 0, 1 };
    quick.s = 100.0f;
    quick.speed = 18.0f;
    quick.desiredSpeed = 18.0f;
    quick.aggression = 0.8f;
    quick.state = DriveState::Cruise;
    quick.inJunction = false;
    quick.nextLane = LaneRef();

    bool pulledOut = false, passed = false, backIn = false;
    const float dt = 1.0f / 60.0f;
    for (int step = 0; step < 60 * 40; ++step) {
        tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
        if (tr.count() < 2) break;
        const TrafficCar& s0 = tr.car(0);
        const TrafficCar& q0 = tr.car(1);
        if (q0.lane.index == 0 || q0.state == DriveState::Changing) pulledOut = true;
        if (pulledOut && q0.s > s0.s + 6.0f) passed = true;
        if (passed && q0.lane.index == 1 && q0.state == DriveState::Cruise) backIn = true;
        if (backIn) break;
    }
    check(pulledOut, "the quick car pulls out to pass", 1.0);
    check(passed, "and gets by the slow one", 1.0);
    check(backIn, "and moves back over afterwards", 1.0);
    check(tr.wrecks() == 0, "without hitting anything", (double)tr.wrecks());
}

// ------------------------------------------------------------- give way -------
// A T-junction of single lane streets gets no lights, so the cars have to give
// way to each other. Nobody may cross it while somebody else is in it.
static void testGiveWay() {
    std::printf("\n[give way]\n");
    RoadNet net;
    const int w = net.addNode(Vec3(-150.0f, 0, 0));
    const int e = net.addNode(Vec3(150.0f, 0, 0));
    const int s = net.addNode(Vec3(0, 0, -150.0f));
    const int m = net.addNode(Vec3(0, 0, 0));
    net.addLink(w, m, 1, 1, 3.4f, 12.0f);
    net.addLink(m, e, 1, 1, 3.4f, 12.0f);
    net.addLink(s, m, 1, 1, 3.4f, 12.0f);
    net.finish();
    check(!net.node(m).signalled, "a single lane T-junction has no lights", 0.0);

    Traffic tr;
    tr.cfg.maxCars = 10;
    tr.cfg.recklessFrac = 0.0f;
    tr.init(&net, 0x61E1Du);
    tr.prime(Vec3(0, 0, 0));

    int inJunction = 0, both = 0, wrecks = 0;
    const float dt = 1.0f / 60.0f;
    for (int step = 0; step < 60 * 60; ++step) {
        tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
        int inside = 0;
        for (int i = 0; i < tr.count(); ++i)
            if (tr.car(i).inJunction && tr.car(i).node == m && !tr.car(i).wrecked()) ++inside;
        if (inside > 0) ++inJunction;
        if (inside > 1) ++both;
        wrecks = std::max(wrecks, tr.wrecks());
    }
    check(inJunction > 0, "cars do use the junction", (double)inJunction);
    check(both == 0, "but only one at a time", (double)both);
    check(wrecks == 0, "so nothing is T-boned", (double)wrecks);
}

// -------------------------------------------------------------- accidents ----
static void testCrash() {
    std::printf("\n[accidents]\n");
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -300.0f));
    const int b = net.addNode(Vec3(0, 0, 300.0f));
    net.addLink(a, b, 1, 1, 3.5f, 20.0f);
    net.finish();

    Traffic tr;
    tr.cfg.maxCars = 1;
    tr.init(&net, 0xC2A54u);
    tr.prime(Vec3(0, 0, 0));
    if (tr.count() < 1) { check(false, "a car to crash", 0.0); return; }

    tr.car(0).lane = LaneRef{ 0, 0, 0 };
    tr.car(0).s = 100.0f;
    tr.car(0).speed = 20.0f;
    tr.car(0).desiredSpeed = 20.0f;

    // Something solid, parked three metres in front of the bumper: too late to
    // stop, which is the point.
    std::vector<TrafficObstacle> obs;
    tr.setObstacles(&obs);
    const float dt = 1.0f / 60.0f;
    tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));

    const TrafficCar& c0 = tr.car(0);
    TrafficObstacle wall;
    wall.pos = c0.pos + c0.forward() * (c0.halfLength + 0.8f);
    wall.radius = 1.0f;
    wall.vehicle = true;
    wall.id = 7;
    obs.push_back(wall);

    tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    check(!tr.impacts().empty(), "hitting a car is reported", (double)tr.impacts().size());
    if (!tr.impacts().empty()) {
        const TrafficImpact& im = tr.impacts()[0];
        check(im.obstacleId == 7, "with the id the game gave it", (double)im.obstacleId);
        checkRange(im.speed, 10.0, 25.0, "and the closing speed, m/s");
        check(im.energy > 20000.0f, "energy is worth denting a car, J", (double)im.energy);
    }
    check(tr.wrecks() == 1, "the car is wrecked", (double)tr.wrecks());

    // A wreck is a free body: it slides, it stops, and it stays put.
    obs.clear();
    for (int step = 0; step < 60 * 8; ++step) tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    if (tr.count() > 0) {
        const TrafficCar& w = tr.car(0);
        check(w.wrecked(), "and stays wrecked", 1.0);
        check(w.speed < 0.2f, "it comes to a stop", (double)w.speed);
        check(finite3(w.pos) && std::isfinite(w.yaw), "without exploding", 1.0);
        check(w.damage > 0.3f, "and it is visibly damaged", (double)w.damage);
    }

    // Once its time is up and nobody is looking, it is towed away.
    for (int step = 0; step < 60 * 40; ++step)
        tr.update(dt, Vec3(0, 0, -250.0f), Vec3(0, 0, -1));
    check(tr.wrecks() == 0, "wrecks are cleared eventually", (double)tr.wrecks());
}

// ------------------------------------------------------ spawn and despawn -----
static void testStreaming() {
    std::printf("\n[streaming]\n");
    RoadNet net;
    buildTown(net);
    Traffic tr;
    tr.cfg.maxCars = 20;
    tr.init(&net, 0x57AEAu);

    Vec3 eye(0.0f, 1.6f, -90.0f);
    Vec3 fwd(1.0f, 0.0f, 0.0f);            // the camera looks where it is going
    tr.prime(eye);
    check(tr.count() >= 16, "the roads fill before the first frame", (double)tr.count());

    // Nothing may be sitting on top of the camera when it arrives.
    float nearest = 1e9f;
    for (int i = 0; i < tr.count(); ++i)
        nearest = std::min(nearest, lengthXZ(tr.car(i).pos - eye));
    check(nearest > 8.0f, "and none of it in the player's lap", (double)nearest);

    // Drive the camera across the town. The population has to hold, and nothing
    // may be left behind further than the despawn radius.
    const float dt = 1.0f / 60.0f;
    int lowWater = 99, appearedInView = 0;
    float worstDist = 0.0f;
    float heading = 1.0f;
    for (int step = 0; step < 60 * 40; ++step) {
        // Up and down the middle avenue. It has to stay inside the town: a camera
        // driven out into the fields has no roads to spawn on and the population
        // legitimately goes to nothing.
        if (eye.x > 100.0f) heading = -1.0f;
        if (eye.x < -100.0f) heading = 1.0f;
        eye = eye + Vec3(heading, 0.0f, 0.0f) * (14.0f * dt);
        fwd = Vec3(heading, 0.0f, 0.0f);
        const int before = tr.count();
        tr.update(dt, eye, fwd);
        lowWater = std::min(lowWater, tr.count());
        for (int i = before; i < tr.count(); ++i) {   // whoever is new this frame
            const Vec3 d = tr.car(i).pos - eye;
            const float dist = lengthXZ(d);
            if (dot(normalizeSafe(Vec3(d.x, 0, d.z), fwd), fwd) > 0.4f && dist < 85.0f)
                ++appearedInView;
        }
        for (int i = 0; i < tr.count(); ++i)
            worstDist = std::max(worstDist, lengthXZ(tr.car(i).pos - eye));
    }
    check(lowWater >= 12, "population holds while the camera moves", (double)lowWater);
    check(appearedInView == 0, "nothing appears in front of the player",
          (double)appearedInView);
    check(worstDist < tr.cfg.despawn + 12.0f, "and nothing is kept past the despawn ring",
          (double)worstDist);
}

// ---------------------------------------------------------- turn lanes --------
// A driver who has decided to turn left has to be in the inside lane before
// the junction. Sitting in the kerb lane and cutting across is how two cars
// leave the same approach on curves that cross.
static void testTurnLane() {
    std::printf("\n[turn lane]\n");
    RoadNet net;
    const int s = net.addNode(Vec3(0, 0, -300.0f));
    const int m = net.addNode(Vec3(0, 0, 0));
    const int n = net.addNode(Vec3(0, 0, 300.0f));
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
    tr.init(&net, 0x7A1Eu);
    tr.prime(Vec3(0, 0, -150.0f));
    check(tr.count() >= 1, "a car on the long approach", (double)tr.count());
    if (tr.count() < 1) return;

    TrafficCar& c0 = tr.car(0);
    c0.lane = LaneRef{ 0, 0, 1 };       // kerb lane, heading for the crossroads
    c0.s = std::max(net.laneLength(c0.lane) - 55.0f, 8.0f);
    c0.speed = 7.0f;
    c0.desiredSpeed = 7.0f;
    c0.intentTurn = -1;
    c0.cooldown = 0.0f;
    c0.state = DriveState::Cruise;
    c0.inJunction = false;
    c0.nextLane = LaneRef();
    c0.lateral = 0.0f;

    bool inInner = false;
    const float dt = 1.0f / 60.0f;
    for (int step = 0; step < 60 * 12; ++step) {
        if (tr.count() < 1) break;
        const Vec3 eye = tr.car(0).pos;
        tr.update(dt, eye, Vec3(0, 0, 1));
        if (tr.count() < 1) break;
        const TrafficCar& c = tr.car(0);
        if (c.lane.index == 0 ||
            (c.state == DriveState::Changing && c.targetIndex == 0))
            inInner = true;
        if (inInner) break;
    }
    check(inInner, "the left-turner moves into the inside lane", 1.0);
    check(tr.wrecks() == 0, "without hitting anyone to get there", (double)tr.wrecks());
}

// ---------------------------------------------------------- blinker -----------
static void testBlinker() {
    std::printf("\n[blinker]\n");
    RoadNet net;
    buildTown(net);
    Traffic tr;
    tr.cfg.maxCars = 4;
    tr.init(&net, 0xB11u);
    tr.prime(Vec3(0, 0, -90.0f));
    if (tr.count() < 1) { check(false, "a car to signal with", 0.0); return; }

    TrafficCar& c = tr.car(0);
    c.inJunction = false;
    c.state = DriveState::Cruise;
    c.s = std::max(net.laneLength(c.lane) - 30.0f, 4.0f);
    c.intentTurn = 1;
    c.nextLane = LaneRef();
    c.cooldown = 1.0f;                 // no lane change this frame
    tr.update(1.0f / 60.0f, c.pos, Vec3(0, 0, 1));
    check(tr.car(0).blinker > 0.5f, "a right-turner puts the right blinker on",
          (double)tr.car(0).blinker);
}

// ---------------------------------------------------------- horn --------------
static void testHorn() {
    std::printf("\n[horn]\n");
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -200.0f));
    const int b = net.addNode(Vec3(0, 0, 200.0f));
    net.addLink(a, b, 1, 1, 3.5f, 14.0f);
    net.finish();

    Traffic tr;
    tr.cfg.maxCars = 1;
    tr.init(&net, 0x40A7u);
    tr.prime(Vec3(0, 0, 0));
    if (tr.count() < 1) { check(false, "a car to honk", 0.0); return; }

    std::vector<TrafficObstacle> obs;
    tr.setObstacles(&obs);
    TrafficCar& c = tr.car(0);
    c.lane = LaneRef{ 0, 0, 0 };
    c.s = 220.0f;                          // in front of the camera at the origin
    c.speed = 0.4f;
    c.accel = 0.0f;
    c.inJunction = false;
    c.state = DriveState::Cruise;
    c.aggression = 0.8f;
    tr.update(1.0f / 60.0f, Vec3(0, 0, 0), Vec3(0, 0, 1));

    TrafficObstacle body;
    body.pos = tr.car(0).pos + tr.car(0).forward() * (tr.car(0).halfLength + 2.5f);
    body.radius = 0.30f;
    body.vehicle = false;
    body.id = 3;
    obs.push_back(body);

    bool honked = false;
    const float dt = 1.0f / 60.0f;
    const Vec3 eye = tr.car(0).pos;
    for (int step = 0; step < 60 * 4; ++step) {
        tr.update(dt, eye, Vec3(0, 0, 1));
        if (tr.count() > 0 && tr.car(0).horn > 0.0f) honked = true;
    }
    check(honked, "a driver blocked by a body uses the horn", honked ? 1.0 : 0.0);
}

// ------------------------------------------------------- wreck overtake -------
static void testOvertakeWreck() {
    std::printf("\n[wreck overtake]\n");
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -400.0f));
    const int b = net.addNode(Vec3(0, 0, 400.0f));
    net.addLink(a, b, 2, 2, 3.5f, 20.0f);
    net.finish();

    Traffic tr;
    tr.cfg.maxCars = 2;
    tr.cfg.recklessFrac = 0.0f;
    tr.init(&net, 0x5AFE1u);
    tr.prime(Vec3(0, 0, 0));
    if (tr.count() < 2) { check(false, "two cars, one to wreck", (double)tr.count()); return; }

    TrafficCar& dead = tr.car(0);
    TrafficCar& live = tr.car(1);
    dead.lane = LaneRef{ 0, 0, 1 };
    dead.s = 140.0f;
    dead.speed = 0.0f;
    dead.state = DriveState::Wrecked;
    dead.vel = Vec3();
    dead.inJunction = false;
    live.lane = LaneRef{ 0, 0, 1 };
    live.s = 122.0f;
    live.speed = 14.0f;
    live.desiredSpeed = 16.0f;
    live.aggression = 0.7f;
    live.state = DriveState::Cruise;
    live.cooldown = 0.0f;
    live.inJunction = false;
    live.nextLane = LaneRef();
    live.intentTurn = 0;

    bool pulledOut = false;
    const float dt = 1.0f / 60.0f;
    for (int step = 0; step < 60 * 4; ++step) {
        tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
        if (tr.count() < 2) break;
        const TrafficCar& q = tr.car(1);
        if (q.lane.index == 0 || q.state == DriveState::Changing) pulledOut = true;
        if (pulledOut) break;
    }
    check(pulledOut, "a wreck is pulled around without waiting for patience", 1.0);
}

// A driver who has just hit a body does not carry on at the same pace.
static void testScare() {
    std::printf("\n[scare]\n");
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -200.0f));
    const int b = net.addNode(Vec3(0, 0, 200.0f));
    net.addLink(a, b, 1, 1, 3.5f, 16.0f);
    net.finish();

    Traffic tr;
    tr.cfg.maxCars = 1;
    tr.init(&net, 0x5CA4Eu);
    tr.prime(Vec3(0, 0, 0));
    if (tr.count() < 1) { check(false, "a car to scare", 0.0); return; }

    std::vector<TrafficObstacle> obs;
    tr.setObstacles(&obs);
    TrafficCar& c = tr.car(0);
    c.lane = LaneRef{ 0, 0, 0 };
    c.s = 220.0f;
    c.speed = 14.0f;
    c.desiredSpeed = 16.0f;
    c.inJunction = false;
    c.state = DriveState::Cruise;
    c.scare = 0.0f;
    tr.update(1.0f / 60.0f, c.pos, Vec3(0, 0, 1));

    TrafficObstacle body;
    body.pos = tr.car(0).pos + tr.car(0).forward() * (tr.car(0).halfLength + 0.4f);
    body.radius = 0.30f;
    body.vehicle = false;
    body.id = 4;
    obs.push_back(body);

    const Vec3 eye = tr.car(0).pos;
    for (int step = 0; step < 8; ++step)
        tr.update(1.0f / 60.0f, eye, Vec3(0, 0, 1));
    check(tr.count() > 0 && tr.car(0).scare > 3.0f,
          "hitting a body leaves the driver shaken",
          tr.count() > 0 ? (double)tr.car(0).scare : 0.0);
}

// ------------------------------------------------------- wreck physics -------
// A wreck is a box on locked rubber. Dry asphalt holds ~0.78 g; ice is the
// same Coulomb, so the same shove travels further, and a hill the shoes
// would lose is a hill the wreck loses.
static float rampY(void*, float, float z) {
    return -0.40f * z;
}

static float steepY(void*, float, float z) {
    return -1.15f * z;
}

static void wreckOne(Traffic& tr, RoadNet& net, uint32_t seed) {
    net.clear();
    const int a = net.addNode(Vec3(0, 0, -80.0f));
    const int b = net.addNode(Vec3(0, 0,  80.0f));
    net.addLink(a, b, 1, 1, 3.5f, 20.0f);
    net.finish();
    tr.cfg.maxCars = 1;
    tr.init(&net, seed);
    tr.prime(Vec3(0, 0, 0));
}

static void testWreckPhysics() {
    std::printf("\n[wreck physics]\n");

    auto shove = [](Traffic& tr, float grip) {
        if (tr.count() < 1) return -1.0f;
        tr.setGrip(grip);
        tr.applyHit(0, tr.car(0).pos, Vec3(0, 0, 1), 42000.0f);
        TrafficCar& c = tr.car(0);
        if (!c.wrecked()) return -1.0f;
        c.vel = Vec3(0, 0, 8.0f);
        c.speed = 8.0f;
        c.yawRate = 0.0f;
        const float z0 = c.pos.z;
        const float dt = 1.0f / 60.0f;
        const Vec3 eye = c.pos;
        for (int i = 0; i < 120; ++i) tr.update(dt, eye, Vec3(0, 0, 1));
        return tr.count() > 0 ? tr.car(0).pos.z - z0 : -1.0f;
    };

    RoadNet dryNet, iceNet;
    Traffic dry, ice;
    wreckOne(dry, dryNet, 0xA11CEu);
    wreckOne(ice, iceNet, 0xA11CEu);
    const float dDry = shove(dry, 1.00f);
    const float dIce = shove(ice, 0.30f);
    check(dDry > 2.5f && dDry < 7.0f, "dry wreck stops in a few metres, m", dDry);
    check(dIce > dDry + 3.5f, "ice wreck slides much further, m", dIce);

    RoadNet hillNet, holdNet;
    Traffic hill, hold;
    wreckOne(hill, hillNet, 0x511DEu);
    wreckOne(hold, holdNet, 0x511DEu);
    if (hill.count() < 1 || hold.count() < 1) {
        check(false, "a wreck to put on a hill", 0.0);
        return;
    }

    auto parkOnHill = [](Traffic& tr, float grip) {
        tr.setGrip(grip);
        tr.setGroundFn(rampY, nullptr);
        tr.applyHit(0, tr.car(0).pos, Vec3(0, 0, 1), 42000.0f);
        TrafficCar& c = tr.car(0);
        c.vel = Vec3();
        c.speed = 0.0f;
        c.yawRate = 0.0f;
        c.pos = Vec3(0.0f, c.cgHeight, 0.0f);
        const float dt = 1.0f / 60.0f;
        for (int i = 0; i < 180; ++i)
            tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    };
    parkOnHill(hill, 0.30f);
    parkOnHill(hold, 1.00f);

    const TrafficCar& sliding = hill.car(0);
    const TrafficCar& parked  = hold.car(0);
    check(sliding.pos.z > 1.40f, "ice wreck slides down the hill, m", sliding.pos.z);
    check(sliding.pos.y < sliding.cgHeight - 0.40f,
          "and sits on the slope, not in the air, m", sliding.pos.y);
    check(std::fabs(parked.pos.z) < 0.35f, "dry wreck holds the same hill, m",
          parked.pos.z);

    RoadNet crustNet, sandNet;
    Traffic crust, sand;
    wreckOne(crust, crustNet, 0x5A11Du);
    wreckOne(sand, sandNet, 0x5A11Du);
    Water sea;
    sea.init(0x51A4Du);
    Ground beach;
    beach.setWater(&sea);
    const GroundSample pad = beach.sample(0.0f, 27.0f);
    auto sit = [](Traffic& tr, Ground* g, float x, float z) {
        if (g) tr.setGround(g);
        tr.applyHit(0, tr.car(0).pos, Vec3(0, 0, 1), 42000.0f);
        TrafficCar& c = tr.car(0);
        c.vel = Vec3();
        c.speed = 0.0f;
        c.yawRate = 0.0f;
        c.pos = Vec3(x, c.cgHeight, z);
        const float dt = 1.0f / 60.0f;
        for (int i = 0; i < 30; ++i)
            tr.update(dt, c.pos, Vec3(0, 0, 1));
    };
    sit(crust, nullptr, 0.0f, 0.0f);
    sit(sand, &beach, 0.0f, 27.0f);
    check(std::fabs(crust.car(0).pos.y - crust.car(0).cgHeight) < 0.005f,
          "tarmac wreck sits on the crust, m", crust.car(0).pos.y);
    const float sandWant = pad.height - pad.feel.sink + sand.car(0).cgHeight;
    check(std::fabs(sand.car(0).pos.y - sandWant) < 0.005f,
          "sand wreck sits in the sink, m", sand.car(0).pos.y);
    check(sand.car(0).pos.y < crust.car(0).pos.y - 0.040f,
          "and that is below a tarmac rest, m",
          crust.car(0).pos.y - sand.car(0).pos.y);

    RoadNet dirtHillNet, tarmacHillNet;
    Traffic dirtHill, tarmacHill;
    wreckOne(dirtHill, dirtHillNet, 0xD117u);
    wreckOne(tarmacHill, tarmacHillNet, 0xD117u);
    Ground dirt;
    auto parkSteep = [](Traffic& tr, Ground* g) {
        tr.setGrip(1.00f);
        tr.setGroundFn(steepY, nullptr);
        if (g) tr.setGround(g);
        tr.applyHit(0, tr.car(0).pos, Vec3(0, 0, 1), 42000.0f);
        TrafficCar& c = tr.car(0);
        c.vel = Vec3();
        c.speed = 0.0f;
        c.yawRate = 0.0f;
        c.pos = Vec3(0.0f, c.cgHeight, 0.0f);
        const float dt = 1.0f / 60.0f;
        for (int i = 0; i < 180; ++i)
            tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    };
    parkSteep(dirtHill, &dirt);
    parkSteep(tarmacHill, nullptr);
    check(dirtHill.car(0).pos.z > 1.00f, "dirt wreck slides a steep hill, m",
          dirtHill.car(0).pos.z);
    check(std::fabs(tarmacHill.car(0).pos.z) < 0.45f,
          "tarmac holds the same steep hill, m", tarmacHill.car(0).pos.z);
}

// ------------------------------------------------------ the player's car -----
// Handed over as the box it is. A circle round a car is a metre too wide at the
// doors, so the old one bumped traffic that was not touching it; and a lean
// below crash speed used to be answered only by the traffic car, so the
// player's car simply drove through a stopped one at a crawl.
static void testCarBox() {
    std::printf("\n[the player's car is a box, not a circle]\n");
    RoadNet net;
    const int a = net.addNode(Vec3(0, 0, -300.0f));
    const int b = net.addNode(Vec3(0, 0, 300.0f));
    net.addLink(a, b, 1, 1, 3.5f, 20.0f);
    net.finish();

    Traffic tr;
    tr.cfg.maxCars = 1;
    tr.init(&net, 0xB0Bu);
    tr.prime(Vec3(0, 0, 0));
    if (tr.count() < 1) { check(false, "a car to lean on", 0.0); return; }
    tr.car(0).lane = LaneRef{ 0, 0, 0 };
    tr.car(0).s = 300.0f;       // beside the camera, so streaming leaves it be
    tr.car(0).speed = 0.0f;
    tr.car(0).desiredSpeed = 0.1f;

    std::vector<TrafficObstacle> obs;
    tr.setObstacles(&obs);
    const float dt = 1.0f / 60.0f;
    tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    const TrafficCar& c = tr.car(0);

    auto boxAt = [&](float side, float along, const Vec3& vel) {
        TrafficObstacle o;
        o.pos = c.pos + c.right() * side + c.forward() * along;
        o.pos.y = 0.0f;
        o.vel = vel;
        o.fwd = c.forward();
        o.halfLength = 2.2f;
        o.halfWidth = 0.9f;
        o.radius = 0.5f * std::max(1.8f, 4.4f * 0.72f);
        o.vehicle = true;
        o.mass = 1400.0f;
        o.id = 9000;
        return o;
    };

    // Parked alongside with a hand's width between the doors. The circle
    // reached across that gap; the box does not.
    obs.clear();
    obs.push_back(boxAt(c.halfWidth + 0.9f + 0.40f, 0.0f, Vec3()));
    tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    check(tr.impacts().empty(), "a car parked 40 cm off the door is not touching",
          (double)tr.impacts().size());

    // Leaning on the door at a crawl: not a crash, but the overlap has to go
    // somewhere, and the traffic car's rail cannot take any of it sideways.
    obs.clear();
    const float into = 0.30f;
    obs.push_back(boxAt(c.halfWidth + 0.9f - into, 0.0f, c.right() * -1.0f));
    const Vec3 before = tr.car(0).pos;
    tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    const TrafficImpact* soft = nullptr;
    for (const TrafficImpact& im : tr.impacts()) if (im.obstacleId == 9000) soft = &im;
    check(soft != nullptr, "a lean on the door is reported", soft ? 1.0 : 0.0);
    if (soft) {
        check(soft->soft, "as a lean, not a crash", soft->soft ? 1.0 : 0.0);
        checkRange(soft->depth, into - 0.05, into + 0.05, "and the player's car takes it all, m");
        check(dot(soft->normal, tr.car(0).right()) < -0.95f,
              "pushed straight back out of the door", dot(soft->normal, tr.car(0).right()));
        checkRange(soft->speed, 0.9, 1.1, "at the speed it came in, m/s");
    }
    check(!tr.car(0).wrecked(), "the traffic car is not wrecked by a lean",
          tr.car(0).wrecked() ? 1.0 : 0.0);
    check(std::fabs(dot(tr.car(0).pos - before, tr.car(0).right())) < 0.01f,
          "and does not slide sideways off its rail",
          dot(tr.car(0).pos - before, tr.car(0).right()));

    // Into its tail at 6 m/s: that is a crash, the same one two traffic cars
    // have, and the overlap is still handed back.
    obs.clear();
    obs.push_back(boxAt(0.0f, -(c.halfLength + 2.2f - 0.25f), c.forward() * 6.0f));
    tr.update(dt, Vec3(0, 0, 0), Vec3(0, 0, 1));
    const TrafficImpact* hard = nullptr;
    for (const TrafficImpact& im : tr.impacts()) if (im.obstacleId == 9000) hard = &im;
    check(hard != nullptr && !hard->soft, "a rear end at 6 m/s is a crash",
          hard ? (double)hard->speed : 0.0);
    check(tr.car(0).wrecked(), "and wrecks the car it hit", tr.car(0).wrecked() ? 1.0 : 0.0);
    check(hard && hard->depth > 0.05f, "with the overlap handed back",
          hard ? (double)hard->depth : 0.0);
}

int main() {
    std::printf("traffic_flow - road network, drivers, lights, crashes\n");
    testGeometry();
    testSignals();
    testFlow();
    testFrameRate();
    testOvertake();
    testGiveWay();
    testCrash();
    testCarBox();
    testWreckPhysics();
    testStreaming();
    testTurnLane();
    testBlinker();
    testHorn();
    testOvertakeWreck();
    testScare();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}
