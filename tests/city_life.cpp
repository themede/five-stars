// =============================================================================
//  city_life.cpp - does the town behave like a town?
//
//  Everything in here is invisible from street level and impossible to judge by
//  eye at sixty frames a second: whether the footways are actually off the
//  asphalt, whether a route across a road uses a crossing or just cuts over,
//  whether somebody waiting at a kerb really is reading the gap rather than a
//  timer, whether a driver stops for a crossing in use and - the one that only
//  a long run can answer - whether a hundred person-minutes of a crowd and
//  twenty cars sharing the same streets produces anybody being run over.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\city_life.cpp ^
//       src\world\Roads.cpp src\world\Sidewalks.cpp src\game\Traffic.cpp ^
//       src\game\Pedestrian.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp ^
//       src\game\Character.cpp src\game\Physique.cpp src\anim\Locomotion.cpp ^
//       src\anim\Skeleton.cpp src\anim\Knockdown.cpp src\anim\Melee.cpp ^
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp ^
//       src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp ^
//       /Fobuild\tobj\ /Fe:build\city_life.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/game/Traffic.h"
#include "../src/game/Crowd.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-52s %.3f\n", what, got);
}

// The demo layout, the same one the traffic test drives on.
static void buildTown(RoadNet& net) {
    net.buildGrid({ -140.0f, -70.0f, 0.0f, 70.0f, 140.0f },
                  { -152.0f, -90.0f, -26.0f }, 2, 3.5f, 15.0f);
}

// How far into the asphalt a point is, ignoring the hairline case: a kerb is a
// line, and a corner of pavement sits exactly on the kerb of the road it turns
// into. Being ON the line is being out of the road.
// Signed clearance between a body and a car's box: negative is inside it.
static float carClearance(const VehicleSense& c, const Vec3& p, float radius) {
    const Vec3 f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
    const Vec3 r(f.z, 0.0f, -f.x);
    const Vec3 rel(p.x - c.pos.x, 0.0f, p.z - c.pos.z);
    const float dx = std::fabs(dot(rel, r)) - c.halfWidth;
    const float dz = std::fabs(dot(rel, f)) - c.halfLength;
    const float d = (dx > 0.0f && dz > 0.0f) ? std::sqrt(dx * dx + dz * dz)
                                             : std::max(dx, dz);
    return d - radius;
}

static float intoRoad(const WalkNet& w, const Vec3& p) {
    Vec3 escape;
    return w.roadwayDepth(p, escape);
}

// ---------------------------------------------------------------- geometry ---
static void testGeometry(const RoadNet& net, const WalkNet& walk) {
    std::printf("\n[geometry]\n");

    check(walk.nodeCount() >= net.linkCount() * 4, "four corners per road, and the bends",
          (double)walk.nodeCount());
    check(walk.crossingCount() == net.linkCount() * 2, "a crossing per leg of each road",
          (double)walk.crossingCount());

    // Nowhere anybody stands is in the road.
    float worstNode = 0.0f;
    for (int i = 0; i < walk.nodeCount(); ++i)
        worstNode = std::max(worstNode, intoRoad(walk, walk.node(i).pos));
    check(worstNode < 0.02f, "no corner of pavement is in the roadway", (double)worstNode);

    // Nor is anything between them, which is the part that the obvious way of
    // joining up a junction gets wrong: it runs the pavement straight over the
    // road it was supposed to cross.
    float worstEdge = 0.0f;
    int crossings = 0;
    for (int i = 0; i < walk.edgeCount(); ++i) {
        const WalkEdge& e = walk.edge(i);
        const Vec3 a = walk.node(e.a).pos, b = walk.node(e.b).pos;
        if (e.kind == WalkKind::Crossing) { ++crossings; continue; }
        for (int k = 1; k < 10; ++k)
            worstEdge = std::max(worstEdge, intoRoad(walk, a + (b - a) * (0.1f * (float)k)));
    }
    check(worstEdge < 0.05f, "no pavement or corner crosses the asphalt", (double)worstEdge);
    check(crossings == walk.crossingCount(), "every crossing is an edge you can walk",
          (double)crossings);

    // A crossing, on the other hand, had better be in the road - and it had
    // better be at the stop line, because the driver stopping for it and the
    // driver stopping for a red are the same piece of code.
    float worstLine = 0.0f;
    float thinnest = 1e9f;
    for (int i = 0; i < walk.crossingCount(); ++i) {
        const Crossing& x = walk.crossing(i);
        thinnest = std::min(thinnest, intoRoad(walk, x.mid));
        // The lane on that link which runs into that junction ends here.
        for (int dir = 0; dir < 2; ++dir) {
            const LaneRef lane{ x.link, dir, 0 };
            if (net.nodeAhead(lane) != x.node) continue;
            const Vec3 endOfLane = net.lanePoint(lane, net.laneLength(lane));
            const Vec3 d = endOfLane - x.mid;
            worstLine = std::max(worstLine, std::fabs(dot(d, net.laneDir(lane))));
        }
    }
    check(thinnest > 1.0f, "every crossing is out in the road", (double)thinnest);
    check(worstLine < 0.01f, "and exactly on the stop line", (double)worstLine);
}

// ------------------------------------------------------------------ routes ---
static void testRoutes(const RoadNet& net, const WalkNet& walk) {
    std::printf("\n[routes]\n");

    // Two points on the same pavement, a block apart: no reason to cross.
    const LaneRef lane{ 0, 0, 0 };
    const Vec3 mid = net.lanePoint(lane, net.laneLength(lane) * 0.5f);
    const Vec3 side = net.laneRight(lane) * (net.link(0).halfWidth() + 1.7f);
    const Vec3 a = walk.nearestPavement(mid + side);
    const Vec3 b = walk.nearestPavement(mid + side + net.laneDir(lane) * 20.0f);

    std::vector<WalkStep> path;
    check(walk.route(a, b, path), "a route down one pavement exists", (double)path.size());
    int used = 0;
    for (const WalkStep& s : path) if (s.crossing >= 0) ++used;
    check(used == 0, "and it does not cross the road to get there", (double)used);

    // The far side of the same road: now there is a reason, and exactly one.
    const Vec3 c = walk.nearestPavement(mid - side);
    check(walk.route(a, c, path), "a route to the far pavement exists", (double)path.size());
    used = 0;
    for (const WalkStep& s : path) if (s.crossing >= 0) ++used;
    check(used == 1, "over exactly one crossing", (double)used);

    // And every step of it that is not a crossing stays out of the road.
    float worst = 0.0f;
    Vec3 at = a;
    for (const WalkStep& s : path) {
        if (s.crossing < 0)
            for (int k = 0; k <= 10; ++k)
                worst = std::max(worst, intoRoad(walk, at + (s.pos - at) * (0.1f * (float)k)));
        at = s.pos;
    }
    check(worst < 0.05f, "the walking half of the route is on the pavement", (double)worst);

    // Right across town, over four junctions.
    const Vec3 far1 = walk.nearestPavement(net.node(0).pos + Vec3(9.0f, 0, 9.0f));
    const Vec3 far2 = walk.nearestPavement(net.node(net.nodeCount() - 1).pos + Vec3(-9.0f, 0, -9.0f));
    check(walk.route(far1, far2, path), "a route across the whole town exists",
          (double)path.size());
}

// ------------------------------------------------------------------- gaps ----
// One person at a kerb, one car coming, nothing else in the world. Driving the
// brain directly is the only way to see the decision: in the game it is hidden
// behind a body that takes a moment to turn round.
struct SoloWalk {
    Ped   ped;
    Vec3  pos;
    float speed = 1.45f;
    bool  steppedOut = false;
    float steppedAt = -1.0f;
    float minGapToCar = 1e9f;
};

static void setupCrossing(SoloWalk& s, const WalkNet& walk, int crossing, bool fromA) {
    const Crossing& x = walk.crossing(crossing);
    s.pos = fromA ? walk.node(x.a).pos : walk.node(x.b).pos;
    s.ped = Ped();
    s.ped.phase = PedPhase::Walk;
    s.ped.path.clear();
    s.ped.path.push_back(WalkStep{ fromA ? walk.node(x.b).pos : walk.node(x.a).pos, crossing });
    s.ped.at = 0;
    s.ped.rethink = 1e6f;          // this person has exactly one errand
}

static void testGapAcceptance(const RoadNet& net, WalkNet& walk) {
    std::printf("\n[gaps]\n");

    // A crossing on a road with a straight run at it, and the lane that arrives
    // over it. Crossing 0 belongs to link 0 at its a end.
    int xi = -1;
    for (int i = 0; i < walk.crossingCount() && xi < 0; ++i) {
        const Crossing& x = walk.crossing(i);
        const LaneRef probe{ x.link, 1, 0 };
        if (net.nodeAhead(probe) == x.node) xi = i;
    }
    const Crossing& x = walk.crossing(xi);
    const LaneRef lane{ x.link, 1, 1 };            // the kerb lane, aimed at it
    const float laneLen = net.laneLength(lane);

    std::vector<VehicleSense> cars;
    PedWorld world;
    world.walk = &walk;
    world.net = &net;
    world.cars = &cars;
    world.home = x.mid;

    // ---- 1. nothing coming: they simply go --------------------------------
    {
        SoloWalk s;
        setupCrossing(s, walk, xi, true);
        uint32_t rng = 7u;
        float t = 0.0f;
        const float dt = 1.0f / 60.0f;
        for (int i = 0; i < 60 * 30 && !s.steppedOut; ++i, t += dt) {
            PedDrive d;
            pedestrianStep(s.ped, world, s.pos, 0.30f, s.speed, dt, rng, d);
            s.pos = s.pos + d.desired * (s.speed * dt);
            if (intoRoad(walk, s.pos) > 0.1f) { s.steppedOut = true; s.steppedAt = t; }
        }
        check(s.steppedOut && s.steppedAt < 3.0f, "an empty road is crossed at once",
              (double)s.steppedAt);
        check(s.steppedAt > 0.20f, "but not before they have looked both ways",
              (double)s.steppedAt);
    }

    // ---- 2. a car coming: they wait for it, then go -----------------------
    {
        SoloWalk s;
        setupCrossing(s, walk, xi, true);
        uint32_t rng = 11u;
        const float dt = 1.0f / 60.0f;
        const float carSpeed = 13.0f;
        float carS = laneLen - 75.0f;              // 75 m out, five seconds away

        float passedAt = -1.0f, crossedAt = -1.0f;
        float worstTtc = 1e9f;
        float t = 0.0f;
        for (int i = 0; i < 60 * 40; ++i, t += dt) {
            VehicleSense v;
            v.pos = net.lanePoint(lane, carS);
            v.fwd = net.laneDir(lane);
            v.vel = v.fwd * carSpeed;
            cars.clear();
            cars.push_back(v);

            PedDrive d;
            pedestrianStep(s.ped, world, s.pos, 0.30f, s.speed, dt, rng, d);
            s.pos = s.pos + d.desired * (s.speed * dt);
            const bool inRoad = intoRoad(walk, s.pos) > 0.1f;
            const float along = dot(s.pos - v.pos, v.fwd);
            if (inRoad && along > 0.0f) {
                // Standing in front of a moving car: how long before it is here?
                worstTtc = std::min(worstTtc, along / carSpeed);
                s.minGapToCar = std::min(s.minGapToCar, lengthXZ(s.pos - v.pos));
            }
            if (passedAt < 0.0f && carS > laneLen) passedAt = t;
            // Over means out the far side and back on a pavement, not standing
            // on a particular paving slab: what happens after that is a new
            // errand, and it may well be back the other way.
            if (crossedAt < 0.0f && !inRoad && dot(s.pos - x.mid, x.axis) > 6.0f)
                crossedAt = t;
            carS += carSpeed * dt;
        }
        check(worstTtc > 1.6f, "never steps out in front of a moving car",
              (double)std::min(worstTtc, 99.0f));
        check(crossedAt > 0.0f && crossedAt > passedAt,
              "crosses once it has gone by, not before", (double)(crossedAt - passedAt));
        check(crossedAt < passedAt + 16.0f, "and does not stand there all day",
              (double)(crossedAt - passedAt));
    }

    // ---- 3. a signalled crossing is read, not guessed ---------------------
    {
        RoadNet timed;
        buildTown(timed);
        WalkNet tw;
        tw.build(timed);
        PedWorld w2;
        w2.walk = &tw;
        w2.net = &timed;
        w2.cars = &cars;
        cars.clear();

        // A signalled leg, and somebody who does what the light says.
        int si = -1;
        for (int i = 0; i < tw.crossingCount() && si < 0; ++i)
            if (tw.crossing(i).signalled) si = i;
        const Crossing& sx = tw.crossing(si);
        w2.home = sx.mid;

        SoloWalk s;
        setupCrossing(s, tw, si, true);
        s.ped.traits.lawful = 1.0f;
        s.ped.traits.caution = 0.5f;
        uint32_t rng = 23u;

        const float dt = 1.0f / 60.0f;
        bool wasOut = false;
        int steppedOnGreen = 0, steps = 0;
        for (int i = 0; i < 120 * 60; ++i) {
            timed.updateSignals(dt);
            PedDrive d;
            pedestrianStep(s.ped, w2, s.pos, 0.30f, s.speed, dt, rng, d);
            s.pos = s.pos + d.desired * (s.speed * dt);
            const bool out = intoRoad(tw, s.pos) > 0.1f;
            if (out && !wasOut) {
                ++steps;
                if (timed.light(sx.node, sx.link) == Light::Green) ++steppedOnGreen;
            }
            wasOut = out;
            // Off the far kerb: send them back over, so the run measures several
            // decisions rather than one.
            if (!out && s.ped.phase == PedPhase::Walk && s.ped.path.empty())
                setupCrossing(s, tw, si, lengthXZ(s.pos - tw.node(sx.a).pos) < 1.0f);
        }
        check(steps >= 2, "a lawful walker crossed more than once", (double)steps);
        check(steppedOnGreen == 0, "and never stepped off the kerb on a green",
              (double)steppedOnGreen);
    }
}

// ---------------------------------------------------------------- yielding ---
static void testYield() {
    std::printf("\n[yielding]\n");

    RoadNet net;
    buildTown(net);
    WalkNet walk;
    walk.build(net);

    Traffic traffic;
    traffic.cfg.maxCars = 20;
    traffic.init(&net, 0x51DEu);
    traffic.setCrossings(&walk.crossings());

    // A busy signalled crossing, held by somebody who never quite gets over it.
    int xi = -1;
    for (int i = 0; i < walk.crossingCount() && xi < 0; ++i)
        if (walk.crossing(i).signalled) xi = i;
    const Crossing& x = walk.crossing(xi);

    const Vec3 view = x.mid;
    traffic.prime(view);

    const float dt = 1.0f / 60.0f;
    float overlap = 0.0f;                  // deepest a car got onto the crossing
    int stoppedNear = 0;
    for (int step = 0; step < 60 * 45; ++step) {
        walk.decay(dt);
        walk.crossing(xi).occupied = 0.5f;       // somebody is out there, always
        traffic.update(dt, view, Vec3(0, 0, 1));

        if (step < 60 * 3) continue;             // let the town settle first
        for (int i = 0; i < traffic.count(); ++i) {
            const TrafficCar& c = traffic.car(i);
            if (c.wrecked()) continue;
            if (c.lane.link != x.link && !(c.inJunction && c.node == x.node)) continue;
            // How far past the crossing line the body has reached, along the
            // road it is on.
            const Vec3 d = c.pos - x.mid;
            const float across = std::fabs(dot(d, x.axis));
            if (across > x.halfRoad) continue;   // not on this road at all
            const float along = std::fabs(dot(d, Vec3(x.axis.z, 0.0f, -x.axis.x)));
            overlap = std::max(overlap, c.halfLength - along);
            if (c.speed < 0.4f && along < 28.0f) ++stoppedNear;
        }
    }
    check(overlap < 0.05f, "no car ever reaches a crossing that is in use", (double)overlap);
    check(stoppedNear > 0, "and cars really were held at it", (double)stoppedNear);
    check(traffic.wrecks() == 0, "stopping for it caused no crashes",
          (double)traffic.wrecks());
}

// ------------------------------------------------------------------ living ---
// The whole thing at once: a crowd on the pavements, traffic on the road, and
// the two of them told about each other through nothing but the crossings.
static void testCrowd(uint32_t seed) {
    std::printf("\n[a crowd in a town, seed %08X]\n", seed);

    RoadNet net;
    buildTown(net);
    WalkNet walk;
    walk.build(net);

    HumanRig rig;
    rig.build();

    Traffic traffic;
    traffic.cfg.maxCars = 18;
    traffic.init(&net, seed * 2654435761u + 1u);
    traffic.setCrossings(&walk.crossings());

    std::vector<TrafficObstacle> obstacles;
    std::vector<VehicleSense> cars;
    traffic.setObstacles(&obstacles);

    Crowd crowd;
    crowd.init(&rig, 14, seed, 40.0f);
    crowd.setCity(&walk, &net, &cars);

    // The junction in the middle of the grid, which is where the crossings are
    // busiest and where anything that is going to go wrong will.
    const Vec3 here = net.node(7).pos;
    crowd.populate(here, 45.0f);
    traffic.prime(here);

    Character player;
    player.init(here + Vec3(0.0f, 0.0f, 60.0f), 0.0f);

    const float dt = 1.0f / 60.0f;
    const int steps = 60 * 120;
    long long inRoad = 0, stray = 0, samples = 0;
    int crossingFrames = 0, hitPeople = 0, waitFrames = 0, carHits = 0;
    float worstInCar = 0.0f;
    bool crossed[64] = { false };
    float straying = 0.0f;

    for (int step = 0; step < steps; ++step) {
        // What the people see coming.
        cars.clear();
        // What the cars have to brake for.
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

        traffic.update(dt, here, Vec3(0, 0, 1));
        // Anything that arrived hard enough to put somebody on the ground - the
        // same threshold the game uses before it calls the knockdown solver.
        for (const TrafficImpact& im : traffic.impacts())
            if (im.obstacleId >= 1 && im.speed > 2.2f) ++hitPeople;

        // ... and what the people see coming, where it now is - the same order
        // the game runs in. As a solid too: the bodywork's own speed and turn.
        cars.clear();
        for (int i = 0; i < traffic.count(); ++i) {
            const TrafficCar& c = traffic.car(i);
            VehicleSense v;
            v.pos = c.pos;
            v.fwd = c.forward();
            v.pred1 = traffic.predict(i, 1.0f);
            v.pred2 = traffic.predict(i, 2.0f);
            v.vel = v.pred1 - c.pos;   // the path, not the nose
            v.halfLength = c.halfLength;
            v.halfWidth = c.halfWidth;
            v.horn = c.horn > 0.0f;
            v.blinker = c.blinker;
            v.bodyVel = c.wrecked() ? c.vel : c.forward() * c.speed;
            v.yawRate = c.yawRate;
            cars.push_back(v);
        }

        walk.decay(dt);
        crowd.think(dt, player.state().pos, 0.34f);
        crowd.resolve(player, 0.34f, dt);
        carHits += crowd.carHits();
        { crowd.animate(dt); crowd.touch(dt); }

        for (int i = 0; i < crowd.count(); ++i) {
            const Actor& a = crowd.actor(i);
            // A car is a solid: nobody on their feet stands inside one, moving
            // or not. (Lying in the road under one is being driven over.)
            if (!a.fall.active())
                for (const VehicleSense& v : cars)
                    worstInCar = std::min(worstInCar, carClearance(v, a.pos(), a.radius));
            ++samples;
            Vec3 escape;
            if (walk.roadwayDepth(a.pos(), escape) > 0.25f) {
                ++inRoad;
                // In the road with a reason is a pedestrian; in the road
                // without one is a bug. Crossing counts, jumping out of the
                // way counts, and so does the walk back to the kerb that
                // follows a dodge - that is Retreat, not a stray.
                if (a.ped.phase != PedPhase::Cross && a.ped.phase != PedPhase::Dodge &&
                    a.ped.phase != PedPhase::Retreat)
                    ++stray;
            }
            if (a.ped.phase == PedPhase::Cross) { ++crossingFrames; crossed[i] = true; }
            if (a.ped.phase == PedPhase::Wait) ++waitFrames;
            straying = std::max(straying, lengthXZ(a.pos() - here));
            if (!std::isfinite(a.pos().x) || !std::isfinite(a.pos().z)) {
                check(false, "a body went to infinity", 0.0);
                return;
            }
        }
    }

    int whoCrossed = 0;
    for (int i = 0; i < crowd.count(); ++i) if (crossed[i]) ++whoCrossed;

    // Crossing a fourteen metre road takes ten seconds and a block takes fifty,
    // so a fifth of a pedestrian's life being spent on asphalt is not a fault -
    // it is what a grid of streets costs. What would be a fault is any of it
    // being spent there for no reason.
    const double roadFraction = (double)inRoad / (double)samples;
    const double strayFraction = (double)stray / (double)samples;
    check(roadFraction < 0.35, "time in the road is what a grid costs", roadFraction);
    check(strayFraction < 0.03, "and next to none of it is unaccounted for",
          strayFraction);
    check(whoCrossed >= crowd.count() / 3, "most of the crowd used a crossing",
          (double)whoCrossed);
    check(waitFrames > 0, "and somebody had to wait at a kerb for one",
          (double)waitFrames);
    check(hitPeople == 0, "nobody was run over in two minutes", (double)hitPeople);
    std::printf("        (bumpers that actually reached a body: %d)\n", carHits);
    check(worstInCar > -0.05f, "nobody on their feet ever stands inside a car",
          (double)worstInCar);
    check(straying < 160.0f, "nobody wandered out of town", (double)straying);
    check(traffic.wrecks() <= 1, "the traffic still got through it",
          (double)traffic.wrecks());
}

// --------------------------------------------------------------- streaming ---
// Sixteen people cannot cover a town, so they follow the player round it. The
// two things that can go wrong are opposite: the street empties because nobody
// is ever brought back, or somebody is brought back in plain sight.
static void testStreaming() {
    std::printf("\n[streaming]\n");

    RoadNet net;
    buildTown(net);
    WalkNet walk;
    walk.build(net);

    HumanRig rig;
    rig.build();

    std::vector<VehicleSense> cars;
    Crowd crowd;
    crowd.init(&rig, 14, 0x5EEDu, 40.0f);
    crowd.setCity(&walk, &net, &cars);

    const Vec3 view = net.node(7).pos + Vec3(10.0f, 0.0f, 0.0f);
    const Vec3 fwd(0.0f, 0.0f, 1.0f);
    crowd.populate(view, 45.0f);

    Character player;
    player.init(view, 0.0f);

    const float dt = 1.0f / 60.0f;
    int appearedInShot = 0;
    float worstFar = 0.0f;
    std::vector<Vec3> was((size_t)crowd.count());
    for (int i = 0; i < crowd.count(); ++i) was[(size_t)i] = crowd.actor(i).pos();

    for (int step = 0; step < 60 * 180; ++step) {
        walk.decay(dt);
        crowd.stream(view, fwd);
        for (int i = 0; i < crowd.count(); ++i) {
            const Vec3 p = crowd.actor(i).pos();
            // A jump means it was moved rather than walked. It had better not
            // have landed anywhere the player is looking.
            if (lengthXZ(p - was[(size_t)i]) > 5.0f) {
                const Vec3 rel = p - view;
                if (dot(normalizeSafe(rel, fwd), fwd) > 0.2f && lengthXZ(rel) < 46.0f)
                    ++appearedInShot;
            }
            was[(size_t)i] = p;
        }
        crowd.think(dt, player.state().pos, 0.34f);
        crowd.resolve(player, 0.34f, dt);

        if (step > 60 * 20)
            for (int i = 0; i < crowd.count(); ++i)
                worstFar = std::max(worstFar, lengthXZ(crowd.actor(i).pos() - view));
    }

    int closeBy = 0, ahead = 0;
    for (int i = 0; i < crowd.count(); ++i) {
        const Vec3 rel = crowd.actor(i).pos() - view;
        if (lengthXZ(rel) < 70.0f) ++closeBy;
        if (dot(normalizeSafe(rel, fwd), fwd) > 0.2f) ++ahead;
    }
    check(closeBy >= crowd.count() * 2 / 3, "the street round the player stays peopled",
          (double)closeBy);
    check(ahead >= 2, "and some of them are in front of it", (double)ahead);
    check(worstFar < 160.0f, "nobody is left on the far side of town", (double)worstFar);
    check(appearedInShot == 0, "nobody is moved into plain sight", (double)appearedInShot);
}

// -------------------------------------------------------------- jaywalk ---
// The unlawful ones cut mid-block when the far pavement is right there and
// nothing is coming. The lawful ones walk to the crossing, which is the
// whole of the trait.
static void testJaywalk(const RoadNet& net, WalkNet& walk) {
    std::printf("\n[jaywalk]\n");

    const LaneRef lane{ 0, 0, 0 };
    const Vec3 mid = net.lanePoint(lane, net.laneLength(lane) * 0.5f);
    const Vec3 side = net.laneRight(lane) * (net.link(0).halfWidth() + 1.7f);
    const Vec3 here = walk.nearestPavement(mid + side);
    const Vec3 other = walk.nearestPavement(mid - side);

    Vec3 from, to;
    const bool cut = walk.acrossRoad(here, from, to);
    check(cut, "a mid-block cut has a far kerb", (double)lengthXZ(to - from));
    check(intoRoad(walk, from) < 0.05f, "it starts on the pavement",
          (double)intoRoad(walk, from));
    check(intoRoad(walk, (from + to) * 0.5f) > 1.0f, "and crosses the asphalt",
          (double)intoRoad(walk, (from + to) * 0.5f));
    check(!walk.acrossRoad(walk.node(0).pos, from, to),
          "a junction corner is not a place to cut", 0.0);

    std::vector<VehicleSense> cars;
    PedWorld world;
    world.walk = &walk;
    world.net = &net;
    world.cars = &cars;
    world.home = here;

    auto setup = [&](Ped& p, float lawful) {
        p = Ped();
        p.traits.lawful = lawful;
        p.traits.caution = 0.15f;
        p.traits.haste = 0.8f;
        p.phase = PedPhase::Walk;
        p.goal = other;
        p.dare = 0.0f;
        p.rethink = 1e6f;
        walk.route(here, other, p.path);
        p.at = 0;
    };

    {
        Ped p;
        setup(p, 0.0f);
        uint32_t rng = 91u;
        Vec3 pos = here;
        bool out = false;
        const float dt = 1.0f / 60.0f;
        for (int i = 0; i < 60 * 8 && !out; ++i) {
            PedDrive d;
            pedestrianStep(p, world, pos, 0.30f, 1.45f, dt, rng, d);
            pos = pos + d.desired * ((d.gait > 0 ? 2.4f : 1.45f) * dt);
            if (intoRoad(walk, pos) > 0.2f || p.phase == PedPhase::Cross) out = true;
        }
        check(out, "an unlawful walker cuts mid-block when the road is empty",
              (double)p.phase);
    }
    {
        Ped p;
        setup(p, 1.0f);
        uint32_t rng = 92u;
        Vec3 pos = here;
        bool jayed = false;
        const float dt = 1.0f / 60.0f;
        for (int i = 0; i < 60 * 6; ++i) {
            PedDrive d;
            pedestrianStep(p, world, pos, 0.30f, 1.45f, dt, rng, d);
            pos = pos + d.desired * (1.45f * dt);
            if (p.phase == PedPhase::Cross && p.crossing < 0) jayed = true;
        }
        check(!jayed, "a lawful walker does not", 0.0);
    }

    {
        Ped p;
        setup(p, 1.0f);
        p.traits.haste = 0.99f;
        p.path.clear();
        p.path.push_back(WalkStep{ here + net.laneDir(lane) * 12.0f, -1 });
        uint32_t rng = 93u;
        PedDrive d;
        pedestrianStep(p, world, here, 0.30f, 1.45f, 1.0f / 60.0f, rng, d);
        check(d.gait == 1, "a hurried walker jogs the pavement", (double)d.gait);
    }
}

// A cautious person stays put for a gap a bold one takes. Once the bold one
// is on the crossing the cautious one follows: that is a herd, not two
// independent dice.
static void testHerd(const RoadNet& net, WalkNet& walk) {
    std::printf("\n[herd]\n");

    int xi = -1;
    for (int i = 0; i < walk.crossingCount() && xi < 0; ++i) {
        const Crossing& x = walk.crossing(i);
        const LaneRef probe{ x.link, 1, 0 };
        if (net.nodeAhead(probe) == x.node) xi = i;
    }
    const Crossing& x = walk.crossing(xi);
    const LaneRef lane{ x.link, 1, 1 };
    const float laneLen = net.laneLength(lane);

    std::vector<VehicleSense> cars;
    PedWorld world;
    world.walk = &walk;
    world.net = &net;
    world.cars = &cars;
    world.home = x.mid;

    auto place = [&](Ped& p, float caution) {
        p = Ped();
        p.traits.caution = caution;
        p.traits.haste = 1.0f - caution;
        p.traits.lawful = 0.0f;
        p.phase = PedPhase::Walk;
        p.path.clear();
        p.path.push_back(WalkStep{ walk.node(x.b).pos, xi });
        p.at = 0;
        p.rethink = 1e6f;
        p.dare = 99.0f;
    };

    const float dt = 1.0f / 60.0f;
    const float carSpeed = 10.0f;
    auto run = [&](bool occupied, float& steppedAt) {
        steppedAt = -1.0f;
        walk.crossing(xi).occupied = 0.0f;
        walk.crossing(xi).waiting = 0.0f;
        Ped shy;
        place(shy, 0.95f);
        Vec3 pos = walk.node(x.a).pos;
        float carS = laneLen - 80.0f;
        uint32_t rng = 401u;
        for (int i = 0; i < 60 * 14; ++i) {
            if (occupied) walk.crossing(xi).occupied = 0.5f;
            VehicleSense v;
            v.pos = net.lanePoint(lane, carS);
            v.fwd = net.laneDir(lane);
            v.vel = v.fwd * carSpeed;
            v.pred1 = v.pos + v.vel;
            v.pred2 = v.pos + v.vel * 2.0f;
            cars.clear();
            cars.push_back(v);

            PedDrive d;
            pedestrianStep(shy, world, pos, 0.30f, 1.45f, dt, rng, d);
            pos = pos + d.desired * ((d.gait > 0 ? 2.4f : 1.45f) * dt);
            if (shy.phase == PedPhase::Cross && steppedAt < 0.0f)
                steppedAt = (float)i * dt;
            carS += carSpeed * dt;
            walk.decay(dt);
        }
    };

    float alone = -1.0f, with = -1.0f;
    run(false, alone);
    run(true, with);
    check(alone < 0.0f || alone > 6.0f, "a cautious person waits out a tight gap",
          (double)alone);
    check(with > 0.0f && with < 2.5f, "and follows once somebody is already on it",
          (double)with);
}

int main() {
    RoadNet net;
    buildTown(net);
    WalkNet walk;
    walk.build(net);

    std::printf("town: %d nodes, %d links -> %d pavement corners, %d crossings\n",
                net.nodeCount(), net.linkCount(), walk.nodeCount(), walk.crossingCount());

    testGeometry(net, walk);
    testRoutes(net, walk);
    testGapAcceptance(net, walk);
    testJaywalk(net, walk);
    testHerd(net, walk);
    testYield();
    testCrowd(0xC0FFEEu);
    testCrowd(0x1234ABCDu);
    testCrowd(0x77777777u);
    testStreaming();

    std::printf("\n%s\n", g_fail ? "FAILURES" : "all good");
    return g_fail ? 1 : 0;
}
