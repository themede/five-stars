// =============================================================================
//  crowd_motion.cpp - do people in the street walk like people?
//
//  Two halves. "Staged" puts a few people on open ground with one thing to deal
//  with - somebody coming the other way, a bench, a corner, a shot - over many
//  seeds and at 30, 60 and 144 fps. "Street" is the game's own Theatre District
//  with its walls, benches, lights, 22 cars and 44 people, and counts what no
//  screenshot shows: how often a heading or a speed trembles, who turns on the
//  spot, who is stuck, who touches whom, and how fast they walk.
//
//  City runs are chaos: one seed proves nothing. The same file builds against an
//  older tree (copy it there), and the two reports over the same seeds are the
//  comparison. docs/movement/crowd.md has both.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\crowd_motion.cpp ^
//       src\world\Roads.cpp src\world\City.cpp src\world\TimesSquare.cpp src\world\Sidewalks.cpp ^
//       src\game\Traffic.cpp src\game\Pedestrian.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp ^
//       src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp ^
//       src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\anim\Knockdown.cpp ^
//       src\anim\Melee.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp ^
//       src\vehicle\Engine.cpp src\damage\Wound.cpp src\world\Ground.cpp ^
//       src\world\Water.cpp /Fobuild\tobj\ /Fe:build\crowd_motion.exe
//
//  Run:  crowd_motion [-seeds 12] [-sec 60] [-fps 60] [-staged] [-street] [-trace <case> <seed>]
// =============================================================================
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <thread>
#include <vector>
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/game/Traffic.h"
#include "../src/game/Crowd.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got, double limit) {
    std::printf("  %s  %-58s %8.3f  (limit %.3f)\n", ok ? "ok  " : "FAIL", what, got, limit);
    if (!ok) ++g_fail;
}
static void most(const char* what, double got, double limit) { check(got <= limit, what, got, limit); }
static void least(const char* what, double got, double limit) { check(got >= limit, what, got, limit); }

// Counts the times a signal turns round by more than `swing`: a curve is one, a
// tremble is many.
struct Turns {
    float swing = 0.4f, lo = 0, hi = 0;
    int   dir = 0, n = 0;
    void add(float v) {
        if (dir == 0) {
            lo = std::min(lo, v); hi = std::max(hi, v);
            if (v > lo + swing) { dir = 1; hi = v; }
            else if (v < hi - swing) { dir = -1; lo = v; }
        } else if (dir > 0) {
            hi = std::max(hi, v);
            if (v < hi - swing) { dir = -1; lo = v; ++n; }
        } else {
            lo = std::min(lo, v);
            if (v > lo + swing) { dir = 1; hi = v; ++n; }
        }
    }
    void restart(float v) { dir = 0; lo = hi = v; }
};

static float boxGap(const Obstacle& o, const Vec3& p) {
    const float dx = std::max(std::fabs(p.x - o.center.x) - o.half.x, 0.0f);
    const float dz = std::max(std::fabs(p.z - o.center.z) - o.half.z, 0.0f);
    return std::sqrt(dx * dx + dz * dz);
}

// ================================= staged =====================================
struct Result {
    double wobble = 0, surge = 0;       // turnings of the turn rate and of the speed, per person
    double late = 0;                    // seconds over a straight free walk, per person
    double touch = 0;                   // seconds skin was on skin, per run
    double inside = 0;                  // deepest two cylinders were in one another, m
    double wall = 0;                    // seconds pressed on a box, per person
    double lost = 0;                    // people who never got there
    double extra = 0;                   // one number of the case's own
    int runs = 0;
};

struct Stage {
    HumanRig rig;
    RoadNet net;
    WalkNet walk;
    std::vector<VehicleSense> cars;
    std::vector<Obstacle> obs;
    Crowd crowd;
    Character player;
    std::vector<Vec3> ends;
    uint32_t rng = 1;
    // Far from every road: only the walking is on trial here.
    const Vec3 o = Vec3(900.0f, 0.0f, 900.0f);

    float r01() { rng = rng * 1664525u + 1013904223u; return (float)((rng >> 8) & 0xFFFFFF) / 16777216.0f; }
    float r(float a, float b) { return a + (b - a) * r01(); }

    Stage(int people, uint32_t seed) {
        rig.build();
        City city;
        city.buildTimesSquare();
        city.installRoads(net);
        walk.build(net);
        rng = seed * 7919u + 13u;
        crowd.init(&rig, people, seed * 2654435761u + 5u, 20.0f);
        crowd.setObstacles(&obs);
        crowd.setCity(&walk, &net, &cars);
        player.init(o + Vec3(0, 0, 200.0f), 0.0f);
        for (int i = 0; i < people; ++i) {
            Actor& a = crowd.actor(i);
            a.nerve = 0.0f;                     // no quarrels
            a.buddy = -1;
            a.ped.traits.haste = 0.3f;
        }
        ends.resize((size_t)people);
    }
    void send(int i, const Vec3& to) {
        Actor& a = crowd.actor(i);
        a.ped.phase = PedPhase::Walk;
        a.ped.path.assign(1, WalkStep{ o + to, -1 });
        a.ped.at = 0;
        a.ped.rethink = 1e6f;
        a.ped.dare = 1e6f;
        ends[(size_t)i] = o + to;
    }
    void put(int i, const Vec3& from, const Vec3& to) {
        Actor& a = crowd.actor(i);
        const Vec3 d = normalizeSafe(to - from, Vec3(0, 0, 1));
        a.ctrl.init(o + from, std::atan2(d.x, d.z));
        a.ctrl.setVelocity(d * a.ctrl.config.walkSpeed);
        a.steer = d;
        a.loco.reset(a.ctrl.state());
        send(i, to);
    }
    void box(const Vec3& c, float hx, float hz, float h = 1.0f) {
        obs.push_back(Obstacle{ o + Vec3(c.x, h * 0.5f, c.z), Vec3(hx, h * 0.5f, hz) });
    }
    void frame(float dt) {
        walk.decay(dt);
        crowd.think(dt, player.state().pos, 0.34f, false, player.state().velocity);
        crowd.resolve(player, 0.34f, dt);
        crowd.animate(dt);
        crowd.touch(dt);
    }
};

struct Case {
    const char* name;
    int people;
    float seconds;
    std::function<void(Stage&)> set;
    std::function<void(Stage&, float t, float dt, double& extra)> during;    // may be empty
    const char* extraName = "";
};

static std::vector<Case> cases() {
    std::vector<Case> c;
    c.push_back({ "alone, straight on", 1, 14.0f, [](Stage& s) { s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8)); }, nullptr });
    c.push_back({ "a corner of 90 degrees", 1, 16.0f, [](Stage& s) {
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 0));
        s.crowd.actor(0).ped.path.push_back(WalkStep{ s.o + Vec3(8, 0, 0), -1 });
        s.ends[0] = s.o + Vec3(8, 0, 0);
    }, nullptr });
    c.push_back({ "five points in a line", 1, 16.0f, [](Stage& s) {
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, -5));
        for (int k = 1; k <= 4; ++k) s.crowd.actor(0).ped.path.push_back(WalkStep{ s.o + Vec3(0, 0, -5.0f + 3.25f * k), -1 });
        s.ends[0] = s.o + Vec3(0, 0, 8);
    }, nullptr });
    c.push_back({ "two head on", 2, 16.0f, [](Stage& s) {
        const float x = s.r(-0.35f, 0.35f);
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8));
        s.put(1, Vec3(x, 0, 8), Vec3(x, 0, -8));
    }, nullptr });
    c.push_back({ "overtaking", 2, 44.0f, [](Stage& s) {
        const float x = s.r(-0.25f, 0.25f);
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 14));
        s.put(1, Vec3(x, 0, -5.5f), Vec3(x, 0, 14));
        s.crowd.actor(1).ctrl.config.walkSpeed = 0.62f * s.crowd.actor(0).ctrl.config.walkSpeed;
    }, nullptr });
    c.push_back({ "paths that cross", 2, 16.0f, [](Stage& s) {
        const float k = s.r(-0.8f, 0.8f);
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8));
        s.put(1, Vec3(-8 + k, 0, 0), Vec3(8, 0, 0));
    }, nullptr });
    c.push_back({ "3 against 3 between walls 2.4 m apart", 6, 26.0f, [](Stage& s) {
        s.box(Vec3(-1.7f, 0, 0), 0.5f, 5.0f, 4.0f);
        s.box(Vec3(1.7f, 0, 0), 0.5f, 5.0f, 4.0f);
        for (int i = 0; i < 3; ++i) {
            const float a = s.r(-0.5f, 0.5f), b = s.r(-0.5f, 0.5f);
            s.put(i, Vec3(a, 0, -7.5f - 1.3f * i), Vec3(0, 0, 9.0f + i));
            s.put(i + 3, Vec3(b, 0, 7.5f + 1.3f * i), Vec3(0, 0, -9.0f - i));
        }
    }, nullptr });
    c.push_back({ "round the player who stands", 1, 16.0f, [](Stage& s) {
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8));
        s.player.init(s.o + Vec3(s.r(-0.3f, 0.3f), 0, 0), PI);
    }, nullptr });
    c.push_back({ "round a bench", 1, 18.0f, [](Stage& s) {
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8));
        s.box(Vec3(s.r(-0.7f, 0.7f), 0, 0), 0.95f, 0.30f, 0.9f);
    }, nullptr });
    c.push_back({ "round a pole", 1, 16.0f, [](Stage& s) {
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8));
        s.box(Vec3(s.r(-0.25f, 0.25f), 0, 0), 0.08f, 0.08f, 3.5f);
    }, nullptr });
    c.push_back({ "a pole and somebody coming", 2, 18.0f, [](Stage& s) {
        const float x = s.r(-0.3f, 0.3f);
        s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8));
        s.put(1, Vec3(x, 0, 8), Vec3(x, 0, -8));
        s.box(Vec3(s.r(-0.25f, 0.25f), 0, s.r(-1.0f, 1.0f)), 0.08f, 0.08f, 3.5f);
    }, nullptr });
    c.push_back({ "turning back", 1, 18.0f, [](Stage& s) { s.put(0, Vec3(0, 0, -8), Vec3(0, 0, 8)); },
        [](Stage& s, float t, float dt, double&) {
            if (t < 3.0f && t + dt >= 3.0f) s.send(0, Vec3(0, 0, -8));
        } });
    c.push_back({ "shot at beside a wall", 3, 14.0f, [](Stage& s) {
        // The wall is behind them, the shooter in front: straight away is into it.
        s.box(Vec3(0, 0, 3.5f), 14.0f, 0.5f, 6.0f);
        for (int i = 0; i < 3; ++i) {
            s.put(i, Vec3(-3.0f + 3.0f * i, 0, 0), Vec3(-3.0f + 3.0f * i + 9.0f, 0, 0));
            s.crowd.actor(i).ped.rethink = 1e6f;
        }
        s.player.init(s.o + Vec3(s.r(-3.0f, 3.0f), 0, -6.0f), 0.0f);
    }, [](Stage& s, float t, float dt, double& extra) {
        if (t < 1.0f && t + dt >= 1.0f)
            for (int i = 0; i < 3; ++i) {
                Actor& a = s.crowd.actor(i);
                a.fleeTimer = 4.5f;                 // what applyHit leaves, without the blow
                a.fleeFrom = s.player.state().pos;
                a.flinch = 1.0f;
            }
        // Seconds a person in flight stands still.
        if (t > 1.8f && t < 5.0f)
            for (int i = 0; i < 3; ++i)
                if (s.crowd.actor(i).ctrl.state().speed < 1.0f) extra += dt / 3.0;
    }, "s still in flight" });
    // The same shot, looked at once it is over.
    Case after = c.back();
    after.name = "after the shot is over";
    after.seconds = 18.0f;
    after.during = [](Stage& s, float t, float dt, double& extra) {
        if (t < 1.0f && t + dt >= 1.0f)
            for (int i = 0; i < 3; ++i) {
                s.crowd.actor(i).fleeTimer = 4.5f;
                s.crowd.actor(i).fleeFrom = s.player.state().pos;
                s.crowd.actor(i).ped.traits.haste = 0.55f + 0.19f * i;   // those with somewhere to be
            }
        if (t > 8.5f)
            for (int i = 0; i < 3; ++i)
                if (s.crowd.actor(i).ctrl.state().speed > 2.3f) extra += dt / 3.0;
    };
    after.extraName = "s still running 3 s after it";
    c.push_back(after);
    return c;
}

static Result runCase(const Case& c, uint32_t seed, float fps, bool trace) {
    Stage s(c.people, seed);
    c.set(s);
    const float dt = 1.0f / fps;
    Result r;
    r.runs = 1;
    std::vector<Turns> yaw((size_t)c.people), spd((size_t)c.people);
    std::vector<float> doneAt((size_t)c.people, -1.0f), free((size_t)c.people);
    for (int i = 0; i < c.people; ++i) {
        yaw[(size_t)i].swing = 0.35f;
        spd[(size_t)i].swing = 0.12f;
        spd[(size_t)i].restart(s.crowd.actor(i).ctrl.state().speed);
        float way = 0; Vec3 at = s.crowd.actor(i).pos();
        for (const WalkStep& w : s.crowd.actor(i).ped.path) { way += lengthXZ(w.pos - at); at = w.pos; }
        free[(size_t)i] = way / s.crowd.actor(i).ctrl.config.walkSpeed;
    }
    const bool goals = !std::strstr(c.name, "shot") && !std::strstr(c.name, "back");
    for (float t = 0.0f; t < c.seconds; t += dt) {
        if (c.during) c.during(s, t, dt, r.extra);
        s.frame(dt);
        for (int i = 0; i < c.people; ++i) {
            const Actor& a = s.crowd.actor(i);
            const CharacterState& st = a.ctrl.state();
            if (doneAt[(size_t)i] >= 0.0f) continue;
            if (lengthXZ(a.pos() - s.ends[(size_t)i]) < 1.0f) {
                doneAt[(size_t)i] = t;
                Actor& m = s.crowd.actor(i);
                m.held = true;                      // there, and out of the measuring
                continue;
            }
            yaw[(size_t)i].add(st.angVel);
            spd[(size_t)i].add(st.speed);
            if (trace && (int)(t / dt) % std::max(1, (int)(fps / 10)) == 0)
                std::printf("%5.2f  %d  x %6.2f z %6.2f  yaw %6.1f  w %5.2f  v %4.2f  steer %5.2f %5.2f  ph %d\n", t, i,
                            a.pos().x - s.o.x, a.pos().z - s.o.z, st.yaw * RAD2DEG, st.angVel, st.speed,
                            a.steer.x, a.steer.z, (int)a.ped.phase);
            for (const Obstacle& o : s.obs)
                if (boxGap(o, a.pos()) < a.radius + 0.01f) { r.wall += dt / c.people; break; }
            for (int j = i + 1; j < c.people; ++j) {
                if (doneAt[(size_t)j] >= 0.0f) continue;
                const Actor& b = s.crowd.actor(j);
                r.inside = std::max(r.inside, (double)(a.radius + b.radius - lengthXZ(a.pos() - b.pos())));
            }
        }
        if (!s.crowd.touches().empty()) r.touch += dt;
    }
    for (int i = 0; i < c.people; ++i) {
        r.wobble += (double)yaw[(size_t)i].n / c.people;
        r.surge += (double)spd[(size_t)i].n / c.people;
        if (!goals) continue;
        if (doneAt[(size_t)i] < 0.0f) r.lost += 1.0 / c.people;
        else r.late += (doneAt[(size_t)i] - free[(size_t)i]) / c.people;
    }
    return r;
}

// The older tree this file is also built against has nobody who hears a shot.
template <class C> static auto shout(C& c, const Vec3& at, float r, int) -> decltype(c.alarm(at, r), true) { c.alarm(at, r); return true; }
template <class C> static bool shout(C&, const Vec3&, float, long) { return false; }

// A shot six metres off, nobody hit: do they get away from it, and calm down?
static void heard(float fps, double& away, double& after) {
    away = after = 0;
    for (uint32_t seed = 1; seed <= 24; ++seed) {
        Stage s(3, seed);
        for (int i = 0; i < 3; ++i) {
            s.put(i, Vec3(-3.0f + 3.0f * i, 0, 0), Vec3(6.0f + 3.0f * i, 0, 0));
            s.crowd.actor(i).ped.traits.haste = 0.5f;
        }
        const Vec3 at = s.o + Vec3(s.r(-3.0f, 3.0f), 0, -6.0f);
        s.player.init(at, 0.0f);
        const float dt = 1.0f / fps;
        bool shot = false, seen = false;
        for (float t = 0; t < 14.0f; t += dt) {
            if (!shot && t >= 1.0f) { shot = true; shout(s.crowd, at, 60.0f, 0); }
            s.frame(dt);
            if (!seen && t >= 5.0f) {
                seen = true;
                for (int i = 0; i < 3; ++i) away += lengthXZ(s.crowd.actor(i).pos() - at) / 72.0;
            }
            if (t > 10.0f)
                for (int i = 0; i < 3; ++i) if (s.crowd.actor(i).ctrl.state().speed > 2.3f) after += dt / 72.0;
        }
    }
}

template <class F>
static void parallel(int n, F f) {
    std::atomic<int> next(0);
    std::vector<std::thread> pool;
    const int workers = std::max(1u, std::min(12u, std::thread::hardware_concurrency()));
    for (int w = 0; w < workers; ++w)
        pool.emplace_back([&] { for (int i; (i = next++) < n;) f(i); });
    for (std::thread& t : pool) t.join();
}

static Result staged(const Case& c, int seeds, float fps) {
    std::vector<Result> all((size_t)seeds);
    parallel(seeds, [&](int i) { all[(size_t)i] = runCase(c, (uint32_t)i + 1u, fps, false); });
    Result m;
    for (const Result& r : all) {
        m.wobble += r.wobble / seeds; m.surge += r.surge / seeds; m.late += r.late / seeds;
        m.touch += r.touch / seeds; m.inside = std::max(m.inside, r.inside);
        m.wall += r.wall / seeds; m.lost += r.lost / seeds; m.extra += r.extra / seeds;
    }
    m.runs = seeds;
    return m;
}

// ================================= the street =================================
struct Street {
    double step = 0, stepN = 0;     // how far the walkers' steps fall together: 0 none, 1 a column
    double hours = 0;               // person hours watched
    double walkMin = 0;             // minutes of them on the move, on the pavement
    double wobble = 0, surge = 0, jolt = 0;
    double spins = 0;               // turned more than 230 degrees within half a metre
    double stuck = 0;               // seconds getting nowhere while wanting to
    double wall = 0;                // seconds pressed on a wall or a bench
    double touch = 0;               // pair seconds shoulder to shoulder
    double inside = 0;              // pair seconds the cylinders are a third in each other
    double paveRun = 0, paveAll = 0, crossRun = 0, crossAll = 0;    // seconds
    double paceSum = 0, paceSq = 0; int paceN = 0;                  // free walking, one per person
    double cadSum = 0, cadSq = 0; int cadN = 0;
    double stray = 0;               // seconds in the road with no business there
    double falls = 0, carHits = 0, runOver = 0;
    double crossings = 0, arrivals = 0;
    double why[5] = {};             // of the heading: somebody near, a wall near, a car near, at a run, nothing
    double thinkUs = 0; long long frames = 0;
};

static bool g_split = false;   // -split: who the trembles, the touching and the standing still belong to
static std::atomic<long long> g_who[4][8];
static int g_watch = -1;       // -watch <person>: ten lines a second about one of them

static Street street(uint32_t seed, float seconds, float fps) {
    City city;
    city.buildTimesSquare();
    RoadNet net;
    city.installRoads(net);
    WalkNet walk;
    walk.build(net);
    city.connectPlazas(walk);
    std::vector<Obstacle> obs;
    for (const CityBox& b : city.boxes())
        obs.push_back(b.tread ? Obstacle{ Vec3(0, -1000, 0), Vec3() } : Obstacle{ b.center, b.half });

    HumanRig rig;
    rig.build();
    Traffic traffic;
    traffic.cfg.maxCars = 22;
    traffic.init(&net, seed * 2654435761u + 1u);
    traffic.setCrossings(&walk.crossings());
    std::vector<TrafficObstacle> inRoad;
    std::vector<VehicleSense> cars;
    traffic.setObstacles(&inRoad);

    const int kPeople = 44;
    Crowd crowd;
    crowd.setObstacles(&obs);
    crowd.init(&rig, kPeople, seed * 40503u + 77u, 18.0f);
    crowd.setCity(&walk, &net, &cars);
    crowd.populate(city.spawn(), 58.0f);
    traffic.prime(city.spawn());
    Character player;
    player.init(city.spawn(), city.spawnYaw());

    struct Track {
        Turns yaw, spd;
        Vec3 mark, spinAt; float markT = 0, want = 0, spin = 0, lastYaw = 0, lastV = 0;
        double free = 0, freeT = 0, cad = 0, cadT = 0;
        PedPhase was = PedPhase::Walk; bool down = false;
        int at = 0; bool walking = false;
    };
    std::vector<Track> tr((size_t)kPeople);
    for (int i = 0; i < kPeople; ++i) {
        tr[(size_t)i].yaw.swing = 0.35f;
        tr[(size_t)i].spd.swing = 0.15f;
        tr[(size_t)i].mark = tr[(size_t)i].spinAt = crowd.actor(i).pos();
        tr[(size_t)i].lastYaw = crowd.actor(i).ctrl.state().yaw;
    }

    std::vector<int> together((size_t)(kPeople * kPeople), 0);
    Street r;
    const float dt = 1.0f / fps;
    const int steps = (int)(seconds * fps);
    const Vec3 view = city.spawn();
    for (int step = 0; step < steps; ++step) {
        inRoad.clear();
        for (int i = 0; i < kPeople; ++i) {
            const Actor& a = crowd.actor(i);
            TrafficObstacle o;
            o.pos = a.pos(); o.vel = a.ctrl.state().velocity; o.radius = a.radius; o.id = a.entity;
            inRoad.push_back(o);
        }
        traffic.update(dt, view, Vec3(0, 0, 1));
        cars.clear();
        for (int i = 0; i < traffic.count(); ++i) {
            const TrafficCar& c = traffic.car(i);
            VehicleSense v;
            v.pos = c.pos; v.fwd = c.forward();
            v.pred1 = traffic.predict(i, 1.0f); v.pred2 = traffic.predict(i, 2.0f);
            v.vel = v.pred1 - c.pos;
            v.halfLength = c.halfLength; v.halfWidth = c.halfWidth;
            v.horn = c.horn > 0.0f; v.blinker = c.blinker;
            v.bodyVel = c.wrecked() ? c.vel : c.forward() * c.speed;
            v.yawRate = c.yawRate;
            cars.push_back(v);
        }
        walk.decay(dt);
        const auto t0 = std::chrono::steady_clock::now();
        crowd.think(dt, player.state().pos, 0.34f);
        const auto t1 = std::chrono::steady_clock::now();
        crowd.resolve(player, 0.34f, dt);
        crowd.animate(dt);
        crowd.touch(dt);
        r.thinkUs += std::chrono::duration<double, std::micro>(t1 - t0).count();
        ++r.frames;
        r.carHits += crowd.carHits();
        r.runOver += crowd.runOvers();
        if (step < (int)(4.0f * fps)) {
            for (int i = 0; i < kPeople; ++i) tr[(size_t)i].lastYaw = crowd.actor(i).ctrl.state().yaw;
            continue;                                       // everybody sets off at once
        }
        // Two in a fist fight are meant to be close.
        for (int i = 0; i < kPeople; ++i)
            for (int j = i + 1; j < kPeople; ++j) {
                const Actor& a = crowd.actor(i); const Actor& b = crowd.actor(j);
                if (a.fall.active() || b.fall.active() || a.foe >= 0 || b.foe >= 0) continue;
                const float gap = lengthXZ(a.pos() - b.pos()) - a.radius - b.radius;
                if (gap < 0.01f) r.touch += dt;
            }
        if (g_split)
            for (int i = 0; i < kPeople; ++i)
                for (int j = i + 1; j < kPeople; ++j) {
                    const Actor& a = crowd.actor(i); const Actor& b = crowd.actor(j);
                    if (a.fall.active() || b.fall.active() || a.foe >= 0 || b.foe >= 0 || lengthXZ(a.pos() - b.pos()) > a.radius + b.radius + 0.02f) {
                        together[(size_t)(i * kPeople + j)] = 0;
                        continue;
                    }
                    ++g_who[1][(int)a.ped.phase]; ++g_who[1][(int)b.ped.phase];
                    int& held = together[(size_t)(i * kPeople + j)];
                    if (++held == (int)(1.5f * fps)) {
                        const Vec3 va = a.ctrl.state().velocity, vb = b.ctrl.state().velocity, d = b.pos() - a.pos();
                        std::printf("leaning: seed %u %d+%d at %.1f s, phases %d %d, x %.1f z %.1f, apart %.2f %.2f, v %.2f %.2f / %.2f %.2f, steer %.2f %.2f / %.2f %.2f\n",
                                    seed, i, j, step * dt, (int)a.ped.phase, (int)b.ped.phase, a.pos().x, a.pos().z, d.x, d.z, va.x, va.z, vb.x, vb.z,
                                    a.steer.x, a.steer.z, b.steer.x, b.steer.z);
                    }
                    if (a.buddy == b.entity || b.buddy == a.entity) ++g_who[1][7];
                }

        double cs = 0, sn = 0; int feet = 0;
        for (int i = 0; i < kPeople; ++i) {
            const Actor& a = crowd.actor(i);
            if (a.ped.phase != PedPhase::Walk || a.fall.active() || a.ctrl.state().speed < 0.8f) continue;
            cs += std::cos(TWO_PI * a.loco.gaitPhase()); sn += std::sin(TWO_PI * a.loco.gaitPhase()); ++feet;
        }
        if (feet > 5) { r.step += std::sqrt(cs * cs + sn * sn) / feet * std::sqrt((double)feet); ++r.stepN; }

        for (int i = 0; i < kPeople; ++i) {
            const Actor& a = crowd.actor(i);
            const CharacterState& st = a.ctrl.state();
            Track& k = tr[(size_t)i];
            r.hours += dt / 3600.0;
            const bool down = a.fall.active();
            if (down && !k.down) ++r.falls;
            k.down = down;
            const float dyaw = wrapPi(st.yaw - k.lastYaw);
            k.lastYaw = st.yaw;
            if (down || a.foe >= 0) {
                k.walking = false; k.mark = k.spinAt = a.pos(); k.markT = k.want = k.spin = 0; k.lastV = st.speed;
                continue;
            }
            const PedPhase ph = a.ped.phase;
            if (i == g_watch && step % std::max(1, (int)(fps / 10)) == 0)
                std::printf("%6.2f  x %7.2f z %7.2f  yaw %6.1f  w %5.2f  v %4.2f  steer %5.2f at %6.1f  ph %d  at %d/%d  near",
                            (float)step * dt, a.pos().x, a.pos().z, st.yaw * RAD2DEG, st.angVel, st.speed, lengthXZ(a.steer),
                            std::atan2(a.steer.x, a.steer.z) * RAD2DEG, (int)ph, a.ped.at, (int)a.ped.path.size());
            if (i == g_watch && step % std::max(1, (int)(fps / 10)) == 0) {
                for (int j = 0; j < kPeople; ++j) {
                    const Vec3 d = crowd.actor(j).pos() - a.pos();
                    if (j != i && lengthXZ(d) < 3.0f)
                        std::printf(" [%d %.2f %.2f v %.1f %s]", j, d.x, d.z, crowd.actor(j).ctrl.state().speed, crowd.actor(j).fall.active() ? "down" : crowd.actor(j).entity == a.buddy ? "buddy" : "");
                }
                std::printf("\n");
            }
            if (ph == PedPhase::Cross && k.was != PedPhase::Cross) ++r.crossings;
            if (ph == PedPhase::Idle && k.was != PedPhase::Idle) ++r.arrivals;
            k.was = ph;

            const bool walking = ph == PedPhase::Walk;
            if (walking && !k.walking) { k.yaw.restart(st.angVel); k.spd.restart(st.speed); }
            k.walking = walking;
            if (walking) {
                r.walkMin += dt / 60.0;
                const int a0 = k.yaw.n, b0 = k.spd.n;
                k.yaw.add(st.angVel); k.spd.add(st.speed);
                r.wobble += k.yaw.n - a0; r.surge += k.spd.n - b0;
                if (k.yaw.n != a0) {
                    float man = 1e9f, wallAt = 1e9f, car = 1e9f;
                    for (int j = 0; j < kPeople; ++j)
                        if (j != i) man = std::min(man, lengthXZ(crowd.actor(j).pos() - a.pos()));
                    man = std::min(man, lengthXZ(player.state().pos - a.pos()));
                    for (const Obstacle& o : obs) if (o.blocksBody()) wallAt = std::min(wallAt, boxGap(o, a.pos()));
                    for (const VehicleSense& v : cars) car = std::min(car, lengthXZ(v.pos - a.pos()));
                    if (g_split && man < 2.2f) {
                        int at = 0; float best = 1e9f;
                        for (int j = 0; j < kPeople; ++j) {
                            const float d = j == i ? 1e9f : lengthXZ(crowd.actor(j).pos() - a.pos());
                            if (d < best) { best = d; at = j; }
                        }
                        const Actor& b = crowd.actor(at);
                        const Vec3 d = b.pos() - a.pos(), bv = b.ctrl.state().velocity;
                        const Vec3 fw(std::sin(st.yaw), 0, std::cos(st.yaw));
                        const int q = b.entity == a.buddy ? 0 : lengthXZ(bv) < 0.3f ? 1 : dot(bv, fw) < -0.5f * lengthXZ(bv) ? 2
                                    : dot(bv, fw) < 0.6f * lengthXZ(bv) ? 3 : dot(d, fw) > 0.35f ? 4 : dot(d, fw) > -0.35f ? 5 : 6;
                        ++g_who[0][q];
                    }
                    ++r.why[man < 2.2f ? 0 : wallAt < 1.2f ? 1 : car < 5.0f ? 2 : st.speed > 2.1f ? 3 : 4];
                }
                if (std::fabs(st.speed - k.lastV) > 9.0f * dt) r.jolt += 1;
                r.paveAll += dt;
                if (st.speed > 2.1f) r.paveRun += dt;
            }
            if (ph == PedPhase::Cross) { r.crossAll += dt; if (st.speed > 2.1f) r.crossRun += dt; }

            // Free of everybody: this is how fast they like to walk.
            if (walking && a.fleeTimer <= 0.0f && std::fabs(st.angVel) < 0.3f && st.speed > 0.5f &&
                std::fabs(st.speed - k.lastV) < 0.3f * dt) {
                bool alone = true;
                for (int j = 0; j < kPeople && alone; ++j)
                    alone = j == i || lengthXZ(crowd.actor(j).pos() - a.pos()) > 2.0f;
                if (alone) {
                    k.free += st.speed * dt; k.freeT += dt;
                    k.cad += a.loco.cadence() * dt; k.cadT += dt;
                }
            }

            k.lastV = st.speed;
            if (lengthXZ(a.pos() - k.spinAt) > 0.5f) { k.spinAt = a.pos(); k.spin = 0; }
            k.spin += dyaw;
            if (std::fabs(k.spin) > 4.0f) { ++r.spins; k.spin = 0; }

            k.markT += dt;
            if (lengthXZ(a.steer) > 0.3f) k.want += dt;
            if (lengthXZ(a.pos() - k.mark) > 0.6f) { k.mark = a.pos(); k.markT = k.want = 0; }
            else if (k.markT > 3.0f) { if (k.want > 1.8f) {
                r.stuck += 3.0; ++g_who[2][(int)ph];
                if (g_split) std::printf("stuck: seed %u person %d at %.1f s, phase %d, x %.1f z %.1f, steer %.2f %.2f v %.2f;", seed, i, step * dt, (int)ph, a.pos().x, a.pos().z, a.steer.x, a.steer.z, st.speed);
                if (g_split) {
                    { Vec3 q; std::printf(" depth here/W/E %.2f %.2f %.2f;", walk.roadwayDepth(a.pos(), q), walk.roadwayDepth(a.pos() + Vec3(-1.5f,0,0), q), walk.roadwayDepth(a.pos() + Vec3(1.5f,0,0), q)); }
                    if (a.ped.at < (int)a.ped.path.size()) std::printf(" to %.1f %.1f;", a.ped.path[(size_t)a.ped.at].pos.x, a.ped.path[(size_t)a.ped.at].pos.z);
                    for (const Obstacle& o : obs) if (o.blocksBody() && boxGap(o, a.pos()) < 1.0f)
                        std::printf(" box %.2f %.2f half %.2f %.2f h %.2f", o.center.x, o.center.z, o.half.x, o.half.z, o.half.y);
                    for (const VehicleSense& v : cars) if (lengthXZ(v.pos - a.pos()) < 4) std::printf(" car %.1f %.1f", v.pos.x, v.pos.z);
                    std::printf("\n");
                }
            } k.mark = a.pos(); k.markT = k.want = 0; }

            for (const Obstacle& o : obs)
                if (o.blocksBody() && boxGap(o, a.pos()) < a.radius + 0.01f && dot(a.steer, o.center - a.pos()) > 0.0f) {
                    r.wall += dt; break;
                }
            for (int j = i + 1; j < kPeople; ++j) {
                const Actor& b = crowd.actor(j);
                if (b.fall.active() || b.foe >= 0) continue;
                if (lengthXZ(a.pos() - b.pos()) < 0.67f * (a.radius + b.radius)) r.inside += dt;
            }
            Vec3 esc;
            if (!a.ped.crossingNow() && a.fleeTimer <= 0 && walk.roadwayDepth(a.pos(), esc) > 0.25f) r.stray += dt;
        }
    }
    if (g_watch >= 0) {
        std::printf("trembles by person:");
        for (int i = 0; i < kPeople; ++i) std::printf(" %d:%d", i, tr[(size_t)i].yaw.n);
        std::printf("\n");
    }
    for (const Track& k : tr) {
        if (k.freeT < 4.0) continue;
        const double v = k.free / k.freeT, c = k.cad / k.cadT;
        r.paceSum += v; r.paceSq += v * v; ++r.paceN;
        r.cadSum += c; r.cadSq += c * c; ++r.cadN;
    }
    return r;
}

static Street streets(int seeds, float seconds, float fps) {
    std::vector<Street> all((size_t)seeds);
    parallel(seeds, [&](int i) { all[(size_t)i] = street((uint32_t)i + 1u, seconds, fps); });
    Street m;
    for (const Street& r : all) {
        m.hours += r.hours; m.walkMin += r.walkMin; m.wobble += r.wobble; m.surge += r.surge; m.jolt += r.jolt;
        m.spins += r.spins; m.stuck += r.stuck; m.wall += r.wall; m.touch += r.touch; m.inside += r.inside;
        m.paveRun += r.paveRun; m.paveAll += r.paveAll; m.crossRun += r.crossRun; m.crossAll += r.crossAll;
        m.paceSum += r.paceSum; m.paceSq += r.paceSq; m.paceN += r.paceN;
        m.cadSum += r.cadSum; m.cadSq += r.cadSq; m.cadN += r.cadN;
        m.stray += r.stray; m.falls += r.falls; m.carHits += r.carHits; m.runOver += r.runOver;
        for (int q = 0; q < 5; ++q) m.why[q] += r.why[q];
        m.step += r.step; m.stepN += r.stepN;
        m.crossings += r.crossings; m.arrivals += r.arrivals; m.thinkUs += r.thinkUs; m.frames += r.frames;
    }
    return m;
}

// ==============================================================================
int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], "-split")) g_split = true;
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    int seeds = 12;
    float sec = 60.0f, only = 0.0f;
    bool doStaged = true, doStreet = true;
    const std::vector<Case> all = cases();
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-seeds")) seeds = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-sec")) sec = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-fps")) only = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-staged")) doStreet = false;
        else if (!std::strcmp(argv[i], "-street")) doStaged = false;
        else if (!std::strcmp(argv[i], "-watch") && i + 2 < argc) {
            g_watch = std::atoi(argv[i + 1]);
            street((uint32_t)std::atoi(argv[i + 2]), sec, only > 0 ? only : 60.0f);
            return 0;
        }
        else if (!std::strcmp(argv[i], "-trace") && i + 2 < argc) {
            runCase(all[(size_t)std::atoi(argv[i + 1])], (uint32_t)std::atoi(argv[i + 2]), only > 0 ? only : 60.0f, true);
            return 0;
        }
    }
    const float rates[3] = { 30.0f, 60.0f, 144.0f };
    for (float fps : rates) {
        if (only > 0.0f && fps != only) continue;
        if (doStaged) {
            std::printf("\n[staged, %.0f fps, %d seeds]\n", fps, seeds * 2);
            std::printf("  %-40s wobble  surge  late s  touch s  inside m  wall s  lost\n", "");
            std::vector<Result> got;
            for (const Case& c : all) {
                const Result r = staged(c, seeds * 2, fps);
                std::printf("  %-40s %6.2f %6.2f %7.2f %8.2f %9.2f %7.2f %5.2f", c.name, r.wobble, r.surge, r.late,
                            r.touch, r.inside, r.wall, r.lost);
                if (*c.extraName) std::printf("  %.2f %s", r.extra, c.extraName);
                std::printf("\n");
                got.push_back(r);
            }
            auto of = [&](const char* name) -> const Result& {
                for (size_t k = 0; k < all.size(); ++k) if (!std::strcmp(all[k].name, name)) return got[k];
                std::printf("no such case: %s\n", name); std::exit(2);
            };
            most("alone the heading does not weave", of("alone, straight on").wobble, 0.5);
            most("a corner is one turn", of("a corner of 90 degrees").wobble, 1.5);
            most("points in a line are not seen", of("five points in a line").wobble, 1.5);
            most("turning back is one turn", of("turning back").wobble, 1.5);
            most("3 against 3: turns each", of("3 against 3 between walls 2.4 m apart").wobble, 5.5);
            most("3 against 3: pressed on a wall, s", of("3 against 3 between walls 2.4 m apart").wall, 0.2);
            most("flight: pressed on a wall, s", of("shot at beside a wall").wall, 0.08);
            most("flight: standing, s", of("shot at beside a wall").extra, 0.4);
            most("the danger over, still running, s", of("after the shot is over").extra, 0.5);
            double away = 0, running = 0;
            heard(fps, away, running);
            least("a shot heard: metres away 4 s later", away, 15.0);
            most("a shot heard: still running 9 s later, s", running, 0.3);
            double lost = 0, inside = 0;
            for (const Result& r : got) { lost = std::max(lost, r.lost); inside = std::max(inside, r.inside); }
            most("everybody gets there", lost, 0.05);
            most("nobody inside another, m", inside, 0.35);
        }
        if (doStreet) {
            const Street s = streets(seeds, sec, fps);
            const double pace = s.paceSum / std::max(s.paceN, 1), cad = s.cadSum / std::max(s.cadN, 1);
            std::printf("\n[the street, %.0f fps, %d seeds, %.1f person hours]\n", fps, seeds, s.hours);
            std::printf("  heading trembles, a minute of walking      %8.2f\n", s.wobble / s.walkMin);
            std::printf("    near a person, a wall, a car, running, nothing %6.2f %6.2f %6.2f %6.2f %6.2f\n", s.why[0] / s.walkMin,
                        s.why[1] / s.walkMin, s.why[2] / s.walkMin, s.why[3] / s.walkMin, s.why[4] / s.walkMin);
            if (g_split) {
                const char* rel[7] = {"partner", "standing", "oncoming", "crossing", "ahead", "beside", "behind"};
                const char* ph[6] = {"walk", "wait", "cross", "retreat", "dodge", "idle"};
                std::printf("    trembles by neighbour:");
                for (int q = 0; q < 7; ++q) std::printf(" %s %.2f", rel[q], g_who[0][q] / s.walkMin);
                std::printf("\n    bodies together, s an hour, by phase:");
                for (int q = 0; q < 6; ++q) std::printf(" %s %.0f", ph[q], g_who[1][q] / fps / s.hours);
                std::printf(" (partners %.0f)\n", g_who[1][7] / fps / s.hours);
            }
            std::printf("  speed trembles, a minute of walking        %8.2f\n", s.surge / s.walkMin);
            std::printf("  frames with a jolt, a minute of walking    %8.2f\n", s.jolt / s.walkMin);
            std::printf("  spins on the spot, a person hour           %8.2f\n", s.spins / s.hours);
            std::printf("  stuck, s a person hour                     %8.1f\n", s.stuck / s.hours);
            std::printf("  pressed on a wall, s a person hour         %8.1f\n", s.wall / s.hours);
            std::printf("  shoulder to shoulder, s a person hour      %8.1f\n", s.touch / s.hours);
            std::printf("  one inside another, s a person hour        %8.1f\n", s.inside / s.hours);
            std::printf("  running on the pavement, share of the time %8.3f\n", s.paveRun / std::max(s.paveAll, 1.0));
            std::printf("  running over a crossing, share             %8.3f\n", s.crossRun / std::max(s.crossAll, 1.0));
            std::printf("  pace when free, m/s: mean, sd              %8.2f %5.2f\n", pace,
                        std::sqrt(std::max(0.0, s.paceSq / std::max(s.paceN, 1) - pace * pace)));
            std::printf("  cadence, cycles/s: mean, sd                %8.2f %5.2f\n", cad,
                        std::sqrt(std::max(0.0, s.cadSq / std::max(s.cadN, 1) - cad * cad)));
            std::printf("  steps falling together (0.9 is chance)     %8.2f\n", s.step / std::max(s.stepN, 1.0));
            std::printf("  in the road for nothing, s a person hour   %8.1f\n", s.stray / s.hours);
            std::printf("  falls, car hits, run over, a person hour   %8.2f %6.2f %6.2f\n", s.falls / s.hours,
                        s.carHits / s.hours, s.runOver / s.hours);
            std::printf("  crossings, arrivals, a person hour         %8.1f %6.1f\n", s.crossings / s.hours, s.arrivals / s.hours);
            std::printf("  think(), us a frame                        %8.1f\n", s.thinkUs / (double)s.frames);
            most("heading trembles", s.wobble / s.walkMin, 40.0);
            most("speed trembles", s.surge / s.walkMin, 15.0);
            most("spins on the spot", s.spins / s.hours, 4.0);
            most("stuck", s.stuck / s.hours, 20.0);
            most("pressed on a wall", s.wall / s.hours, 15.0);
            most("shoulder to shoulder", s.touch / s.hours, 60.0);
            most("one inside another", s.inside / s.hours, 9.0);
            most("running on the pavement", s.paveRun / std::max(s.paveAll, 1.0), 0.10);
            most("running over a crossing", s.crossRun / std::max(s.crossAll, 1.0), 0.55);
            most("pace when free, not hurried", pace, 1.60);
            least("pace when free, not a crawl", pace, 1.20);
            most("steps falling together", s.step / std::max(s.stepN, 1.0), 1.15);
            most("in the road for nothing", s.stray / s.hours, 2.0);
            most("falls", s.falls / s.hours, 5.0);
            least("they still cross the road", s.crossings / s.hours, 75.0);
            least("they still get somewhere", s.arrivals / s.hours, 15.0);
        }
    }
    std::printf("\n%s: %d failed\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
