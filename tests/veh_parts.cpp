// =============================================================================
//  veh_parts.cpp - what hangs on a car, what falls off it, and what breaks.
//
//  What has to hold:
//    * a door whose latch has gone swings as a door does: in a bend, on the
//      brakes, on a slope in the time a plate on a hinge takes, and stops at
//      its strap; the same whether the lattice sleeps or not;
//    * what comes off takes its momentum with it (a percent) and makes no
//      energy; it lands, slides as far as steel does, and sleeps;
//    * a wheel rolls away and the car it left still comes to rest and sleeps;
//    * glass and lamps break when they should and not when they should not, and
//      every event comes once;
//    * repair() gives back the car as built, any number of times; save() and
//      load() give back the car as it was;
//    * the same goes for a truck on six wheels, which has no lattice of its own
//      here yet and gets a plain grid of the right weight;
//    * all of it costs next to nothing while everything is asleep.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_parts.cpp
//       src\phys\CarParts.cpp src\phys\CarHybrid.cpp src\phys\CarLattice.cpp src\phys\Static.cpp
//       src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\veh_parts.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>
#include "../src/phys/CarParts.h"
#include "veh_defs.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static const float kDt = 1.0f / 240.0f;

struct Scene {
    StaticWorld world;
    PhysWorld pw;
    CarHybrid car;
    CarParts parts;
    std::vector<CrashEvent> log;       // everything that has happened but
    int scrapes = 0;
    explicit Scene(CarKind kind, const std::function<void(StaticWorld&)>& build = nullptr, bool withParts = true) {
        ground(build);
        car.init(kind, pw);
        if (withParts) car.addSystem(&parts);
        car.place(Vec3(), 0.0f);
    }
    Scene(const VehicleDef& def, const SoftBody& nodes, const CarLattice& names) {
        ground(nullptr);
        check(car.init(def, nodes, names, pw), "a hybrid on that many wheels", names.wheels);
        car.addSystem(&parts);
        car.place(Vec3(), 0.0f);
    }
    explicit Scene(const VehicleDef& def, const std::function<void(StaticWorld&)>& build = nullptr) {
        ground(build);
        if (!car.init(def, pw)) { check(false, "a hybrid of that def", 0.0f); return; }
        car.addSystem(&parts);
        car.place(Vec3(), 0.0f);
    }
    void ground(const std::function<void(StaticWorld&)>& build) {
        world.setGround(0.0f);
        if (build) build(world);
        world.build();
        pw.init(&world, 0);
    }
    ~Scene() { car.shutdown(); pw.shutdown(); }
    void step(const CarInput& in = CarInput()) {
        CarInput& ci = car.input;
        ci.steer = in.steer; ci.throttle = in.throttle; ci.brake = in.brake; ci.handbrake = in.handbrake;
        if (in.gearRequest != kGearKeep) ci.gearRequest = in.gearRequest;
        if (in.shiftUp) ci.shiftUp = true;
        if (in.shiftDown) ci.shiftDown = true;
        pw.stepOnce();
        for (const CrashEvent& e : car.events) if (e.type != CrashEventType::Scrape) log.push_back(e); else ++scrapes;
        car.events.clear();
    }
    int part(const char* n) const { return car.def.part(n); }
    int count(CrashEventType t, int part = -1) const {
        int n = 0;
        for (const CrashEvent& e : log) n += e.type == t && (part < 0 || e.part == part);
        return n;
    }
};

// ----------------------------------------------------------------- driving --
static void autoShift(const Vehicle& car, CarInput& in) {
    if (car.pt().gear() == 0) { in.gearRequest = 1; return; }
    if (car.pt().spec().gearbox.automatic) return;
    const float rpm = car.out().engineRpm;
    if (rpm > 0.95f * car.pt().spec().engine.redlineRpm && car.pt().gear() < car.pt().gearCount()) in.shiftUp = true;
    else if (rpm < 1250.0f && car.pt().gear() > 1) in.shiftDown = true;
}

static void hold(Scene& s, float seconds) {
    CarInput in;
    in.handbrake = 1.0f;
    for (int i = 0; i < (int)(seconds / kDt); ++i) s.step(in);
}

static void speedUp(Scene& s, float kmh) {
    for (int i = 0; i < 240 * 40 && s.car.car.speedKmh() < kmh; ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        in.throttle = 1.0f;
        s.step(in);
    }
}

// Speed held, wheel turned.
static void bend(Scene& s, float kmh, float steer) {
    CarInput in;
    autoShift(s.car.car, in);
    in.steer = steer;
    in.throttle = s.car.car.speedKmh() < kmh ? 0.5f : 0.1f;
    s.step(in);
}

// Everything there is, car and pieces and wheels: momentum and kinetic energy.
struct Sum { Vec3 p; float e = 0.0f; };
static Sum total(const Scene& s) {
    Sum r;
    r.p = s.car.body.momentum();
    r.e = s.car.body.kineticEnergy();
    std::vector<const SoftBody*> seen;
    for (size_t i = 0; i < s.car.def.parts.size(); ++i) {
        const SoftBody* b = s.parts.piece((int)i);
        if (!b || std::find(seen.begin(), seen.end(), b) != seen.end()) continue;
        seen.push_back(b);
        r.p += b->momentum();
        r.e += b->kineticEnergy();
    }
    for (int k = 0; k < s.car.lat.wheels; ++k) {
        if (s.parts.wheelBody(k) < 0) continue;
        const RigidBody& b = s.pw.rigids().body(s.parts.wheelBody(k));
        r.p += b.v * (1.0f / b.invMass);
        const Vec3 w = rotate(conjugate(b.q), b.w);
        r.e += 0.5f * lengthSq(b.v) / b.invMass + 0.5f * (w.x * w.x / b.invI.x + w.y * w.y / b.invI.y + w.z * w.z / b.invI.z);
    }
    return r;
}

// ---------------------------------------------------------------- hanging ---
static void testDoorSwings() {
    std::printf("[a door whose latch has gone]\n");
    const float open = 1.15f;      // what the def's doors are made to
    // Standing: ajar, and no further.
    {
        Scene s(CarKind::Hatchback);
        hold(s, 1.0f);
        const int d = s.part("door_fl");
        s.parts.unlatch(d);
        hold(s, 3.0f);
        const float a = s.parts.opening(d);
        check(s.parts.state(d) == PartState::Loose && s.count(CrashEventType::PartLoose, d) == 1, "it is loose, told once",
              s.count(CrashEventType::PartLoose));
        check(a > 0.005f && a < 0.1f, "on the flat it stands ajar (0.3 to 6 deg), deg", a / DEG2RAD);
        check(!s.car.latticeAwake() && s.car.wakes == 0, "the lattice did not wake for it", s.car.wakes);
        s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, 20.0f), Vec3());
        s.step();
        s.car.place(Vec3(50.0f, 0.0f, 0.0f), 1.0f);
        hold(s, 1.0f);
        check(std::fabs(s.parts.opening(d) - a) < 0.1f, "put down elsewhere at a stroke it does not fly open (6 deg), deg",
              (s.parts.opening(d) - a) / DEG2RAD);
    }
    // In a bend, lattice asleep and lattice awake.
    float at[2] = {}, worst[2] = {}, last[2] = {};
    for (int m = 0; m < 2; ++m) {
        Scene s(CarKind::Hatchback);
        const int d = s.part("door_fl");
        speedUp(s, 50.0f);
        if (m) { s.car.allowSleep = false; s.car.wakeNow(); bend(s, 50.0f, 0.0f); }
        s.parts.unlatch(d);
        for (int i = 0; i < 240 * 6; ++i) {
            bend(s, 50.0f, 0.3f);
            const float a = s.parts.opening(d);
            if (at[m] == 0.0f && a > 0.785f) at[m] = i * kDt;
            worst[m] = std::max(worst[m], a);
            last[m] = a;
        }
    }
    std::printf("        right bend, 50 km/h, 0.8 g: 45 deg open after %.2f s asleep, %.2f awake; furthest %.1f and %.1f deg;"
                " settles at %.1f and %.1f\n", at[0], at[1], worst[0] / DEG2RAD, worst[1] / DEG2RAD, last[0] / DEG2RAD, last[1] / DEG2RAD);
    // A plate 1.04 m wide on its edge, thrown by 8 m/s^2: sqrt(2 a L 2/3 / g').
    const float plate = std::sqrt(2.0f * 0.785f * 0.69f / 7.9f);
    check(at[0] > plate && at[0] < 2.5f * plate, "opens in the time a plate does (1 to 2.5 times 0.37 s), s", at[0]);
    check(worst[0] < open + 0.1f && worst[1] < open + 0.1f, "its strap stops it (under 72 deg), deg",
          std::max(worst[0], worst[1]) / DEG2RAD);
    check(std::fabs(at[0] - at[1]) < 0.15f * at[1], "the same asleep as awake: time to open within 15%, %",
          100.0f * std::fabs(at[0] - at[1]) / at[1]);
    check(std::fabs(last[0] - last[1]) < 0.09f, "... and where it settles within 5 deg, deg", std::fabs(last[0] - last[1]) / DEG2RAD);
    // The brakes throw it open: its weight is behind its hinges.
    {
        Scene s(CarKind::Hatchback);
        const int d = s.part("door_fl");
        speedUp(s, 50.0f);
        s.parts.unlatch(d);
        float most = 0.0f;
        for (int i = 0; i < 240 * 4; ++i) {
            CarInput in;
            in.brake = 0.7f;
            s.step(in);
            most = std::max(most, s.parts.opening(d));
        }
        check(most > 0.5f && most < open + 0.1f, "hard on the brakes from 50 it flies open (over 30 deg), deg", most / DEG2RAD);
    }
    // A bend the other way keeps it shut.
    {
        Scene s(CarKind::Hatchback);
        const int d = s.part("door_fl");
        speedUp(s, 50.0f);
        s.parts.unlatch(d);
        for (int i = 0; i < 240 * 3; ++i) bend(s, 50.0f, -0.3f);
        check(s.parts.opening(d) < 0.05f, "a bend the other way keeps it shut (under 3 deg), deg", s.parts.opening(d) / DEG2RAD);
    }
    // On a hill: gravity along the car's floor swings it like a pendulum about
    // where it hangs, 30 degrees open. The car itself does not know (its
    // chassis has its own gravity), so it stands.
    {
        Scene s(CarKind::Hatchback);
        const int d = s.part("door_fl");
        hold(s, 1.0f);
        const float slope = 15.0f * DEG2RAD, g = 9.81f * std::sin(slope);
        s.pw.gravity = Vec3(-g * std::sin(0.524f), -9.81f * std::cos(slope), -g * std::cos(0.524f));
        s.parts.unlatch(d);
        float t = 0.0f, a = 0.0f;
        for (int i = 0; i < 240 * 10; ++i) {
            hold(s, kDt * 1.01f);
            const float now = s.parts.opening(d);
            if (now > 0.3f && now < a) { t = i * kDt; break; }
            a = now;
        }
        hold(s, 12.0f);
        const float plateT = 3.14159f * std::sqrt(0.69f / g);
        std::printf("        on a 15 deg slope: first swing to %.1f deg in %.2f s (a plate as wide: %.2f), comes to rest at %.1f\n",
                    a / DEG2RAD, t, plateT, s.parts.opening(d) / DEG2RAD);
        check(t > 0.8f * plateT && t < 1.3f * plateT, "half a swing takes what a plate's does (0.8 to 1.3 of it)", t / plateT);
        check(a > 0.524f && a < 1.05f, "it swings past where it hangs and not twice as far (30 to 60 deg), deg", a / DEG2RAD);
        check(std::fabs(s.parts.opening(d) - 0.524f) < 0.35f, "and stops near where it hangs (30 +- 20 deg), deg", s.parts.opening(d) / DEG2RAD);
    }
}

static void testBonnetFlies() {
    std::printf("[a bonnet whose latch has gone]\n");
    Scene s(CarKind::Hatchback);
    const int h = s.part("hood");
    s.parts.unlatch(h);
    float at50 = 0.0f, flew = 0.0f;
    for (int i = 0; i < 240 * 40 && s.car.car.speedKmh() < 150.0f; ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        in.throttle = 1.0f;
        s.step(in);
        const float a = s.parts.opening(h);
        if (s.car.car.speedKmh() < 50.0f) at50 = std::max(at50, a);
        if (flew == 0.0f && a > 0.5f) flew = s.car.car.speedKmh();
        if (flew > 0.0f && a > 0.9f) break;
    }
    // It beats up and down over its strap and its stops, or tears off: it does
    // not go down through them into the engine.
    float lowest = 1.0f;
    for (int i = 0; i < 240 * 10; ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        in.throttle = s.car.car.speedKmh() < 110.0f ? 1.0f : 0.2f;
        s.step(in);
        lowest = std::min(lowest, s.parts.opening(h));
    }
    hold(s, 8.0f);
    std::printf("        lies still up to 50 km/h (%.1f deg), flies up at %.0f km/h; then loose %d, off %d\n", at50 / DEG2RAD, flew,
                s.count(CrashEventType::PartLoose, h), s.count(CrashEventType::PartOff, h));
    check(at50 < 0.1f, "lies on its stops at 50 km/h (under 6 deg), deg", at50 / DEG2RAD);
    check(flew > 60.0f && flew < 140.0f, "flies up on a fast road (60 to 140 km/h), km/h", flew);
    check(lowest > -0.12f, "10 s at 110 km/h: never below where it shuts (7 deg), deg", lowest / DEG2RAD);
    check(!s.car.latticeAwake(), "stopped, the car sleeps under it", s.car.latticeAwake());
}

// ---------------------------------------------------------------- leaving ---
static void testPartLeaves() {
    std::printf("[a door off at 50 km/h]\n");
    Scene s(CarKind::Hatchback);
    const int d = s.part("door_fl"), glass = s.part("glass_fl"), mirror = s.part("mirror_l");
    speedUp(s, 50.0f);
    const Vec3 p0 = s.car.body.momentum();
    const float e0 = s.car.body.kineticEnergy(), kg = s.car.car.spec.mass;
    const Vec3 at = s.car.body.pos(s.car.lat.hubOut[0]);
    s.parts.tearOff(d);
    const Sum now = total(s);
    const float dp = length(now.p - p0) / length(p0), de = now.e / e0 - 1.0f;
    std::printf("        momentum moved %.4f%%, energy %+.4f%%; the car %.0f kg, was %.0f\n", 100.0 * dp, 100.0 * de, s.car.car.spec.mass, kg);
    check(dp < 0.01f, "momentum kept as it leaves (under 1%), %", 100.0f * dp);
    check(de < 0.001f, "no energy made (under 0.1%), %", 100.0f * de);
    check(std::fabs(kg - s.car.car.spec.mass - s.parts.piece(d)->mass()) < 0.5f, "the car is lighter by the door, kg off",
          std::fabs(kg - s.car.car.spec.mass - s.parts.piece(d)->mass()));
    check(s.parts.state(glass) == PartState::Off && s.parts.state(mirror) == PartState::Off &&
          s.parts.piece(glass) == s.parts.piece(d), "its window and its mirror went with it", (int)s.parts.state(glass));
    float slept = -1.0f, fastest = 0.0f;
    for (int i = 0; i < 240 * 20 && slept < 0.0f; ++i) {
        CarInput in;
        in.brake = 0.5f;
        s.step(in);
        fastest = std::max(fastest, s.parts.piece(d)->maxSpeed());
        if (!s.parts.piece(d)->awake()) slept = i * kDt;
    }
    const float slid = lengthXZ(s.parts.piece(d)->centerOfMass() - at);
    std::printf("        it slid %.1f m and slept after %.1f s, %.3f m up; car asleep %d\n", slid, slept,
                s.parts.piece(d)->centerOfMass().y, !s.car.latticeAwake());
    // v^2 / 2 mu g with steel on asphalt between 0.3 and 0.9.
    check(slid > 10.0f && slid < 40.0f, "slides as steel on asphalt does from 50 km/h (10 to 40 m), m", slid);
    check(slept > 0.0f && slept < 10.0f, "and sleeps (within 10 s), s", slept);
    check(s.parts.piece(d)->centerOfMass().y < 0.15f, "flat on the road (middle under 15 cm), m", s.parts.piece(d)->centerOfMass().y);
    check(!s.car.latticeAwake(), "the car's lattice went back to sleep", s.car.latticeAwake());
    check(s.count(CrashEventType::PartOff) == 1, "told once", s.count(CrashEventType::PartOff));
}

static void testWheelLeaves(CarKind kind) {
    std::printf("[%s: a front wheel off at 60 km/h]\n", carName(kind));
    Scene s(kind);
    speedUp(s, 60.0f);
    const float y0 = s.car.car.position().y;
    s.parts.tearWheel(0);
    const Sum was = total(s);
    s.step();
    const Sum now = total(s);
    const int b = s.parts.wheelBody(0);
    check(b >= 0 && s.count(CrashEventType::WheelOff) == 1, "off, told once", s.count(CrashEventType::WheelOff));
    if (b < 0) return;
    const RigidBody& w = s.pw.rigids().body(b);
    const float dp = length(now.p - was.p) / length(was.p);
    // The spin is not in the lattice before: a wheel of 11 kg at 60 km/h turning.
    std::printf("        momentum moved %.3f%%; wheel %.0f kg at %.1f m/s turning %.0f rad/s\n", 100.0 * dp, 1.0f / w.invMass, length(w.v), length(w.w));
    check(dp < 0.01f, "momentum kept through the step (under 1%), %", 100.0f * dp);
    const Vec3 at = w.x;
    const float v0 = length(w.v);
    float vMax = 0.0f, fell = -1.0f, stopped = -1.0f, carStill = -1.0f, carSlept = -1.0f;
    for (int i = 0; i < 240 * 120; ++i) {
        CarInput in;
        in.brake = 1.0f;
        s.step(in);
        const float t = i * kDt;
        vMax = std::max(vMax, length(w.v));
        if (fell < 0.0f && std::fabs(rotate(w.q, Vec3(1, 0, 0)).y) > 0.8f) fell = t;
        if (carStill < 0.0f && s.car.car.speedKmh() < 0.5f) carStill = t;
        if (carStill >= 0.0f && carSlept < 0.0f && !s.car.latticeAwake()) carSlept = t;
        if (!w.awake) { stopped = t; break; }
    }
    const float rolled = lengthXZ(w.x - at);
    std::printf("        the wheel rolled %.0f m, fell over after %.1f s, slept after %.1f s, its middle %.2f m up; fastest %.1f m/s\n",
                rolled, fell, stopped, w.x.y, vMax);
    std::printf("        the car stopped after %.1f s, asleep %.1f s later, that corner down: %.0f mm at the middle\n", carStill,
                carSlept - carStill, 1000.0f * (y0 - s.car.car.position().y));
    check(rolled > 40.0f && rolled < 400.0f, "a wheel off at 60 rolls 40 to 400 m, m", rolled);
    check(stopped > 0.0f, "then lies and sleeps (within 2 min), s", stopped);
    check(vMax < 1.05f * v0, "never faster than it left (5%), m/s", vMax);
    check(w.x.y < 0.75f * w.radius, "on its side (middle under 3/4 of its radius up), m", w.x.y);
    check(carSlept >= 0.0f && carSlept - carStill < 3.0f, "the car sleeps within 3 s of stopping, s", carSlept - carStill);
    check(!s.car.latticeAwake(), "and stays asleep", s.car.latticeAwake());
}

// How much of a wheel's hold may go before it goes: its mounts cut one by one,
// standing.
static void testWheelHold() {
    std::printf("[a wheel's mounts cut one by one]\n");
    Scene s(CarKind::Hatchback);
    hold(s, 0.5f);
    const int g = s.car.lat.wheelGroup[2];
    float all = 0.0f, left = 0.0f, went = -1.0f, held = 1.0f;
    std::vector<int> mounts;
    for (int e = 0; e < s.car.body.beamCount(); ++e) {
        const Beam& b = s.car.body.beams[(size_t)e];
        if ((s.car.body.ngroup[b.a] == g) == (s.car.body.ngroup[b.b] == g)) continue;
        mounts.push_back(e);
        all += b.yt;
    }
    left = all;
    for (int e : mounts) {
        left -= s.car.body.beams[(size_t)e].yt;
        s.car.body.beams[(size_t)e].broken = 1;
        s.car.body.beamsChanged();
        s.car.wakeNow();
        hold(s, 0.05f);
        if (s.parts.wheelBody(2) >= 0) { went = left / all; break; }
        held = left / all;
    }
    std::printf("        %d mounts; still on with %.0f%% of its hold, off with %.0f%%\n", (int)mounts.size(), 100.0f * held, 100.0f * went);
    check(held <= 0.67f && held >= 0.34f, "on with half to a third of its hold left (one arm of two gone), %", 100.0f * held);
    check(went >= 0.0f && went < 0.4f, "off before the last mount goes, %", 100.0f * went);
}

// Every part and every wheel off at once, at speed, every car there is.
// Nodes on a box-shaped grid, two wide and two high, weighing `kg` with their
// middle at `mid`; each braced to all of its own station and the next.
static std::vector<int> grid(SoftBody& b, int group, float halfX, float y0, float y1, float z0, float z1, int stations, float kg, const Vec3& mid) {
    const float ym = 0.5f * (y0 + y1), zm = 0.5f * (z0 + z1), step = (z1 - z0) / (float)(stations - 1);
    float zz = 0.0f;
    for (int i = 0; i < stations; ++i) zz += sq(z0 + step * i - zm) / (float)stations;
    const float a = (mid.y - ym) / sq(0.5f * (y1 - y0)), c = (mid.z - zm) / zz;
    std::vector<int> out;
    for (int i = 0; i < stations; ++i)
        for (int k = 0; k < 4; ++k) {
            const Vec3 p(k & 1 ? halfX : -halfX, k & 2 ? y1 : y0, z0 + step * i);
            const float m = kg / (4.0f * stations) * (1.0f + a * (p.y - ym)) * (1.0f + c * (p.z - zm));
            out.push_back(b.addNode(p, m, 0.05f, group, NodeSurface));
        }
    BeamSpec s;
    s.k = 1.5e7f; s.c = 4.0e3f; s.yieldC = s.yieldT = 4.0e5f; s.breakStrain = 0.3f; s.group = group;
    for (int i = 0; i < (int)out.size(); ++i)
        for (int j = i + 1; j < (int)out.size() && j / 4 <= i / 4 + 1; ++j) {
            s.a = out[(size_t)i]; s.b = out[(size_t)j];
            b.addBeam(s);
        }
    return out;
}

static void bolt(SoftBody& b, int node, std::vector<int> to, int group) {
    std::sort(to.begin(), to.end(), [&](int p, int q) { return lengthSq(b.x[(size_t)p] - b.x[(size_t)node]) < lengthSq(b.x[(size_t)q] - b.x[(size_t)node]); });
    BeamSpec s;
    s.kind = BeamKind::Mount; s.k = 1.0e7f; s.c = 4.0e3f; s.yieldC = s.yieldT = 2.0e5f; s.breakStrain = 0.1f; s.group = group; s.a = node;
    for (int i = 0; i < 4; ++i) { s.b = to[(size_t)i]; b.addBeam(s); }
}

// Rails, a box bolted to them and six hubs: the right weight in the right
// place and nothing more. How a truck folds is veh_lattice's business.
static void plainTruck(const VehicleDef& d, SoftBody& b, CarLattice& lat) {
    const PartDef& box = d.parts[(size_t)d.part("box")];
    lat.wheels = d.wheelCount();
    lat.groups = { { "frame", "body" }, { "box", "box" } };
    lat.groupOfPart.assign(d.parts.size(), -1);
    lat.groupOfPart[0] = 0;
    lat.groupOfPart[(size_t)d.part("box")] = 1;
    float kg = d.mass - box.mass;
    Vec3 mid = d.cg * d.mass - Vec3(0, 2.6f, box.center.z) * box.mass;
    for (const AxleDef& a : d.axles) {
        kg -= 2.0f * a.wheelMass;
        mid -= Vec3(0, a.tyreRadius, a.z) * (2.0f * a.wheelMass);
    }
    b.clear();
    const std::vector<int> frame = grid(b, 0, 0.9f, 0.4f, 1.5f, -4.6f, 4.1f, 10, kg, mid / kg);
    const std::vector<int> load = grid(b, 1, 1.2f, 1.6f, 3.6f, -4.8f, 2.2f, 5, box.mass, Vec3(0, 2.6f, box.center.z));
    for (int i = 0; i < (int)load.size(); ++i) if (i % 4 < 2) bolt(b, load[(size_t)i], frame, 1);
    for (int k = 0; k < lat.wheels; ++k) {
        const AxleDef& a = d.axles[(size_t)(k / 2)];
        const float side = wheelIsLeft(k) ? -1.0f : 1.0f;
        lat.wheelGroup[k] = (int)lat.groups.size();
        lat.groups.push_back({ "wheel_" + std::to_string(k), "wheel" });
        lat.hubOut[k] = b.addNode(Vec3(side * 0.5f * a.track, a.tyreRadius, a.z), 0.5f * a.wheelMass, a.tyreRadius, lat.wheelGroup[k], NodeSurface | NodeHub);
        lat.hubIn[k] = b.addNode(Vec3(side * (0.5f * a.track - 0.2f), a.tyreRadius, a.z), 0.5f * a.wheelMass, 0.1f, lat.wheelGroup[k], NodeHub);
        BeamSpec s;
        s.a = lat.hubIn[k]; s.b = lat.hubOut[k]; s.k = 1.0e7f; s.c = 4.0e3f; s.group = lat.wheelGroup[k];
        b.addBeam(s);
        std::vector<int> near = frame;
        near.erase(std::remove_if(near.begin(), near.end(), [&](int n) { return b.x[(size_t)n].x * side < 0.0f; }), near.end());
        bolt(b, lat.hubIn[k], near, lat.wheelGroup[k]);
        bolt(b, lat.hubOut[k], near, lat.wheelGroup[k]);
        lat.strut[k] = *std::min_element(near.begin(), near.end(), [&](int p, int q) {
            const Vec3 top(side * 0.9f, 1.5f, a.z);
            return lengthSq(b.x[(size_t)p] - top) < lengthSq(b.x[(size_t)q] - top);
        });
    }
    for (Vec3& p : b.x) p -= d.cg;
    b.setGroupCount((int)lat.groups.size());
    b.finalize();
}

static void testTruck() {
    std::printf("[a truck on three axles: a dual pair off the last at 40 km/h, then its box]\n");
    const VehicleDef d = vehdefs::rigid3();
    SoftBody b;
    CarLattice lat;
    plainTruck(d, b, lat);
    check(std::fabs(b.mass() - d.mass) < 1.0f && length(b.centerOfMass()) < 0.01f, "the grid weighs what the def does, about its middle, kg", b.mass());
    Scene s(d, b, lat);
    hold(s, 2.0f);
    float was[6], y0 = s.car.car.position().y;
    for (int k = 0; k < 6; ++k) was[k] = s.car.car.wheel(k).load;
    s.car.wakeNow();
    hold(s, 3.0f);
    float moved = 0.0f;
    for (int k = 0; k < 6; ++k) moved = std::max(moved, std::fabs(s.car.car.wheel(k).load / was[k] - 1.0f));
    check(s.car.wakes == 1 && !s.car.latticeAwake(), "woken where it stands it sleeps again", s.car.wakes);
    check(moved < 0.02f && std::fabs(s.car.car.position().y - y0) < 0.005f, "the same load on all six (2%), %", 100.0f * moved);

    speedUp(s, 40.0f);
    check(s.car.car.speedKmh() >= 40.0f, "it drives, km/h", s.car.car.speedKmh());
    s.parts.tearWheel(5);
    Sum p = total(s);
    s.step();
    Sum q = total(s);
    const int wb = s.parts.wheelBody(5);
    check(wb >= 0 && s.count(CrashEventType::WheelOff) == 1, "the sixth wheel off, told once", s.count(CrashEventType::WheelOff));
    if (wb < 0) return;
    const RigidBody& w = s.pw.rigids().body(wb);
    check(std::fabs(1.0f / w.invMass - d.axles[2].wheelMass) < 1.0f && w.half.x > d.axles[2].tyreWidth, "both tyres of it, kg", 1.0f / w.invMass);
    check(length(q.p - p.p) < 0.01f * length(p.p), "momentum kept (under 1%), %", 100.0f * length(q.p - p.p) / length(p.p));
    const Vec3 from = w.x;
    CarInput brake;
    brake.brake = 1.0f;
    float still = -1.0f, slept = -1.0f;
    for (int i = 0; i < 240 * 120 && (w.awake || slept < 0.0f); ++i) {
        s.step(brake);
        if (still < 0.0f && s.car.car.speedKmh() < 0.5f) still = i * kDt;
        if (still >= 0.0f && slept < 0.0f && !s.car.latticeAwake()) slept = i * kDt;
    }
    const Vec3 up = rotate(s.car.car.rotation(), Vec3(0, 1, 0));
    std::printf("        it rolled %.0f m; the truck stood after %.1f s, asleep %.1f s later, leaning %.1f degrees; loads kN", lengthXZ(w.x - from), still, slept - still,
                std::acos(clampf(up.y, -1.0f, 1.0f)) / DEG2RAD);
    for (int k = 0; k < 6; ++k) std::printf(" %.1f", s.car.car.wheel(k).load / 1000.0f);
    std::printf("\n");
    check(!w.awake && lengthXZ(w.x - from) > 20.0f && lengthXZ(w.x - from) < 400.0f, "it rolls away and lies down, m", lengthXZ(w.x - from));
    check(slept >= 0.0f && slept - still < 3.0f, "the truck sleeps within 3 s of stopping, s", slept - still);
    check(s.car.car.wheel(5).load == 0.0f && up.y > std::cos(5.0f * DEG2RAD), "stands on five, within 5 degrees, degrees", std::acos(clampf(up.y, -1.0f, 1.0f)) / DEG2RAD);

    const int box = s.part("box");
    s.parts.tearOff(box);
    s.step();
    const float kg = d.mass - d.axles[2].wheelMass - d.parts[(size_t)box].mass;
    check(s.parts.state(box) == PartState::Off && s.count(CrashEventType::PartOff, box) == 1, "the box off its bolts, told once", s.count(CrashEventType::PartOff, box));
    check(std::fabs(s.car.car.spec.mass - kg) < 2.0f, "and the truck that much lighter, kg", s.car.car.spec.mass);

    s.car.repair();
    s.car.place(Vec3(), 0.0f);
    hold(s, 2.0f);
    moved = 0.0f;
    for (int k = 0; k < 6; ++k) moved = std::max(moved, std::fabs(s.car.car.wheel(k).load / was[k] - 1.0f));
    check(moved < 0.01f && s.pw.softCount() == 1, "repaired: six wheels and the loads it began with (1%), %", 100.0f * moved);
}

struct Hit {
    const char* name;
    float kmh;
    int   how;             // 0 wall ahead, 1 post ahead, 2 wall at the left side, 3 post at the left side
};

// Thrown at it from a metre away, no driving.
static void throwAt(Scene& s, const Hit& h) {
    s.car.place(Vec3(), 0.0f);
    const float v = h.kmh / 3.6f;
    s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), h.how >= 2 ? Vec3(-v, 0, 0) : Vec3(0, 0, v), Vec3());
    CarInput in;
    for (int i = 0; i < 240 * 2; ++i) s.step(in);
}

static std::function<void(StaticWorld&)> obstacle(const Hit& h) {
    return [h](StaticWorld& w) {
        if (h.how == 0) w.addBox(Vec3(0, 1.5f, 4.0f), Vec3(5.0f, 1.5f, 0.5f));
        else if (h.how == 1) w.addCapsule(Vec3(0, -0.5f, 3.6f), Vec3(0, 4.0f, 3.6f), 0.15f);
        else if (h.how == 2) w.addBox(Vec3(-2.5f, 1.5f, 0), Vec3(0.5f, 1.5f, 5.0f));
        else w.addCapsule(Vec3(-1.6f, -0.5f, 0.27f), Vec3(-1.6f, 4.0f, 0.27f), 0.15f);   // the middle of the front door
    };
}

// ------------------------------------------------- doors in a heavy crush ---
// What pulls a shut door off its latch: straight out at the latch, the rest of
// the car pulled the other way, a little more every step.
static float latchHolds(const VehicleDef& d, int door) {
    Scene s(d);
    hold(s, 0.5f);
    s.car.allowSleep = false;
    s.car.wakeNow();
    SoftBody& b = s.car.body;
    const int g = s.car.lat.groupOfPart[(size_t)door];
    std::vector<int> at;
    for (const Beam& bm : b.beams)
        if (bm.kind == BeamKind::Latch && (b.ngroup[bm.a] == g) != (b.ngroup[bm.b] == g)) {
            const int n = b.ngroup[bm.a] == g ? bm.a : bm.b;
            if (std::find(at.begin(), at.end(), n) == at.end()) at.push_back(n);
        }
    if (at.empty()) return 0.0f;
    const float side = d.parts[(size_t)door].center.x < 0.0f ? -1.0f : 1.0f, mass = b.mass();
    for (int i = 0; i < 240 * 4; ++i) {
        const float f = 40.0e3f * i / (240.0f * 4.0f);
        const Vec3 out = rotate(s.car.car.rotation(), Vec3(side, 0, 0));
        for (int n : at) b.addForce(n, out * (f / at.size()));
        for (int n = 0; n < b.nodeCount(); ++n) b.addForce(n, out * (-f * b.nmass[(size_t)n] / mass));
        s.step();
        if (s.parts.state(door) != PartState::On) return f;
    }
    return 0.0f;
}

static void testDoorsCrushed() {
    std::printf("[doors in a heavy crush: held, wedged, or open, and why]\n");
    const char* doors[4] = { "door_fl", "door_fr", "door_rl", "door_rr" };
    // A man pulls some 400 N at a handle: more than that and it takes tools.
    const float byHand = 400.0f;
    for (const char* n : { "hatch", "van", "pickup", "box_truck", "tractor" }) {
        const VehicleDef d = vehicleDef(n);
        const float f = latchHolds(d, d.part("door_fl")), made = d.parts[(size_t)d.part("door_fl")].joint.latchStrength;
        char what[120];
        std::snprintf(what, sizeof what, "%s: pulled outward the front door's latch holds the 9 kN FMVSS 206 wants, kN", n);
        check(f > 9.0e3f, what, f / 1000.0f);
        std::snprintf(what, sizeof what, "... and gives near what its def says (%.0f kN, within 30%%), of it", made / 1000.0f);
        check(std::fabs(f / made - 1.0f) < 0.3f, what, f / made);
    }
    for (const char* n : { "hatch", "muscle", "van", "pickup", "suv" }) {
        const VehicleDef d = vehicleDef(n);
        float most = 0.0f;
        for (float kmh : { 32.0f, 56.0f }) {
            for (int how : { 3, 0 }) {
                if ((how == 3) != (kmh == 32.0f)) continue;     // Euro NCAP's pole at 32, a full wall at 56
                const float half = 0.5f * d.width;
                Scene s(d, [&](StaticWorld& w) {
                    if (how == 3) w.addCapsule(Vec3(-half - 0.6f, -0.5f, 0.27f), Vec3(-half - 0.6f, 4.0f, 0.27f), 0.127f);
                    else w.addBox(Vec3(0, 1.5f, d.zFront + 1.5f), Vec3(5.0f, 1.5f, 0.5f));
                });
                if (how == 0) { hold(s, 0.5f); for (const char* k : doors) if (s.part(k) >= 0) most = std::max(most, s.parts.openingForce(s.part(k))); }
                throwAt(s, { n, kmh, how });
                int open = 0, struck = 0, rows = 0, usable = 0;
                for (int r = 0; r < 4; r += 2) {
                    bool any = false, hand = false;
                    for (int k = r; k < r + 2; ++k) {
                        const int p = s.part(doors[k]);
                        if (p < 0) continue;
                        any = true;
                        // FMVSS 214: the door the pole strikes stays on the
                        // car, the others stay latched. The van's pole stands at
                        // its middle pillar, 6 cm ahead of the rear door hung on
                        // it: the pillar goes in and that door may open too.
                        const PartDef& dr = d.parts[(size_t)p];
                        const bool hit = how == 3 && dr.center.x < 0.0f && std::fabs(d.toBody(dr.center).z - 0.27f) < dr.half.z + 0.127f + 0.10f;
                        open += hit ? s.parts.state(p) == PartState::Off : s.parts.state(p) != PartState::On;
                        struck += hit && s.parts.state(p) == PartState::Loose;
                        hand |= s.parts.openingForce(p) < byHand;
                    }
                    rows += any;
                    usable += any && hand;
                }
                char what[120];
                if (struck) std::printf("        %s: the latch of the struck door goes (%.0f deg)\n", n, s.parts.opening(s.part(doors[0])) / DEG2RAD);
                std::snprintf(what, sizeof what, "%s, %s: no door comes off or open but the struck one (FMVSS 214), doors", n, how == 3 ? "side on into a pole at 32" : "a wall at 56");
                check(open == 0, what, open);
                std::snprintf(what, sizeof what, "%s, %s: a door in every row opens by hand (R94, under 400 N), rows of %d", n,
                              how == 3 ? "side on into a pole at 32" : "a wall at 56", rows);
                check(usable == rows, what, usable);
            }
        }
        check(most > 0.0f && most < 50.0f, "... and as built they need a push (under 50 N), N", most);
    }
    // Past what they are made for the near door is in the cabin and stays there.
    const Hit h = { "side post 90", 90, 3 };
    Scene s(CarKind::Hatchback, obstacle(h));
    throwAt(s, h);
    const int nearDoor = s.part("door_fl"), farDoor = s.part("door_fr");
    std::printf("        side on into a post at 90: near door %.0f deg, far door %.0f deg\n", s.parts.opening(nearDoor) / DEG2RAD, s.parts.opening(farDoor) / DEG2RAD);
    // The struck door either stays rammed in its opening or has been torn out
    // of its latch and stands open; both are seen on wrecks. What must not be
    // is a door that looks shut and whole and swings at a touch.
    check(s.parts.state(nearDoor) != PartState::On || s.parts.openingForce(nearDoor) > byHand, "at 90 the near door is open or does not open by hand, deg",
          s.parts.opening(nearDoor) / DEG2RAD);
    check(s.parts.state(farDoor) != PartState::On && s.parts.opening(farDoor) >= 0.0f, "the far one's latch goes, and it hangs outside, deg", s.parts.opening(farDoor) / DEG2RAD);
}

// ----------------------------------------------- everything in the catalogue ---
static void testCatalogue() {
    std::printf("[every vehicle of the catalogue: what opens opens, what is torn off leaves, on any wheels it sleeps]\n");
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        int hung = 0, bad = 0, torn = 0, kept = 0;
        float fast = 0.0f, longest = 0.0f;
        std::string which;
        for (size_t i = 1; i < d.parts.size(); ++i) {
            const PartDef& p = d.parts[i];
            Scene s(d);
            if (s.car.lat.groupOfPart[i] <= 0) continue;
            const bool slides = p.joint.kind == HoldKind::Sliding;
            if ((slides || p.joint.kind == HoldKind::Hinged) && s.parts.state((int)i) == PartState::On) {
                // Pushed the way it goes, by gravity turned round to that side.
                const Vec3 u = normalize(p.joint.axis * (p.joint.open < 0.0f ? -1.0f : 1.0f));
                Vec3 at;
                for (const Vec3& q : p.joint.at) at += q / (float)p.joint.at.size();
                s.parts.unlatch((int)i);
                float most = 0.0f;
                for (int k = 0; k < 960; ++k) {
                    s.pw.gravity = (slides ? u : normalizeSafe(rotate(Quat::axisAngle(u, s.parts.opening((int)i)), cross(u, p.center - at)), u)) * 6.0f;
                    s.car.input.handbrake = 1.0f;
                    s.step();
                    most = std::max(most, s.parts.opening((int)i));
                }
                s.pw.gravity = Vec3(0, -9.81f, 0);
                ++hung;
                const float full = std::fabs(p.joint.open);
                if (most < 0.8f * full || most > 1.15f * full) { ++bad; which += " " + p.name; }
                s.car.repair();
                s.car.place(Vec3(), 0.0f);
            }
            hold(s, 0.5f);
            s.parts.tearOff((int)i);
            ++torn;
            for (int k = 0; k < 240; ++k) { s.step(); fast = std::max(fast, length(s.car.car.velocity())); }
            // Glass leaves as splinters, not as a piece.
            const bool glass = p.material == PartMaterial::Tempered || p.material == PartMaterial::Laminated;
            if (glass ? s.parts.glass((int)i) == GlassState::Whole : s.parts.state((int)i) != PartState::Off) { ++kept; which += " " + p.name; }
        }
        for (int w = 0; w < (int)d.axles.size() * 2; ++w) {
            Scene s(d);
            hold(s, 0.5f);
            s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, 40.0f / 3.6f), Vec3());
            s.parts.tearWheel(w);
            CarInput brake;
            brake.brake = 0.4f;
            float still = -1.0f, slept = -1.0f;
            for (int k = 0; k < 240 * 30 && slept < 0.0f; ++k) {
                s.step(brake);
                if (still < 0.0f && s.car.car.speedKmh() < 0.5f) still = k * kDt;
                if (still >= 0.0f && !s.car.latticeAwake()) slept = k * kDt - still;
            }
            longest = std::max(longest, slept < 0.0f ? 99.0f : slept);
        }
        std::printf("      %s%s%s\n", name.c_str(), which.empty() ? "" : ":", which.c_str());
        check(bad == 0, "its hinged and sliding parts open to 0.8 to 1.15 of what they are made to, those that do not", bad);
        check(kept == 0 && torn > 0, "every part comes off, its glass broken, those that do not", kept);
        check(fast < 2.0f, "the vehicle settles without it, thrown nowhere (under 2 m/s), m/s", fast);
        check(longest < 5.0f, "without any one wheel from 40 km/h it sleeps within 5 s of stopping, s", longest);
        (void)hung;
    }
}

static void testTruckCrash() {
    std::printf("[the real trucks into a wall, and a bumper by one end]\n");
    for (const char* n : { "box_truck", "tipper", "tractor", "bus", "van" })
        for (float kmh : { 50.0f, 80.0f }) {
            const VehicleDef d = vehicleDef(n);
            Scene s(d, [&](StaticWorld& w) { w.addBox(Vec3(0, 2.5f, d.zFront + 1.6f), Vec3(6.0f, 2.5f, 0.5f)); });
            s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, kmh / 3.6f), Vec3());
            float slept = -1.0f;
            for (int i = 0; i < 240 * 15 && slept < 0.0f; ++i) {
                CarInput in;
                in.brake = i > 120 ? 0.5f : 0.0f;
                s.step(in);
                if (i > 240 && !s.car.latticeAwake() && length(s.car.car.velocity()) < 0.1f) slept = i * kDt;
            }
            char what[96];
            std::snprintf(what, sizeof what, "%s at %.0f: it comes to rest and sleeps (within 5 s; 10 over ten tonnes), s", n, kmh);
            // Twelve tonnes of bus rock on their springs for seconds longer
            // than a van, with a door swinging: nobody sees when it sleeps, only
            // that it does.
            check(slept > 0.0f && slept < (d.mass > 10.0e3f ? 10.0f : 5.0f), what, slept);
            check(s.count(CrashEventType::GlassCracked, s.part("windscreen")) == 1, "... with its windscreen cracked, once", s.count(CrashEventType::GlassCracked));
        }
    for (const char* n : { "box_truck", "pickup" }) {
        const VehicleDef d = vehicleDef(n);
        Scene s(d);
        hold(s, 0.5f);
        const int p = s.part("bumper_f"), g = s.car.lat.groupOfPart[(size_t)p];
        SoftBody& b = s.car.body;
        for (Beam& bm : b.beams) {
            if ((b.ngroup[bm.a] == g) == (b.ngroup[bm.b] == g) || bm.kind == BeamKind::Support || bm.kind == BeamKind::Limit) continue;
            if (s.car.factory()[b.ngroup[bm.a] == g ? bm.a : bm.b].x < 0.0f) bm.broken = 1;
        }
        b.beamsChanged();
        s.car.wakeNow();
        hold(s, 10.0f);
        float low = 1.0f;
        for (int k = 0; k < b.nodeCount(); ++k) if (b.ngroup[(size_t)k] == g) low = std::min(low, s.parts.nodePos(k).y);
        std::printf("        %s, its bumper on the right bolts: %.0f deg, woke %d times\n", n, s.parts.opening(p) / DEG2RAD, s.car.wakes);
        check(s.parts.state(p) == PartState::Loose, "the bumper left by one end is loose", (double)s.parts.state(p));
        check(low < 0.15f && low > -0.03f, "... its free end on the road, not in it (-3 to 15 cm), m", low);
        check(!s.car.latticeAwake(), "... and the car sleeps with it", s.car.latticeAwake());
    }
}

// ---------------------------------------------------------------- sideswipe ---
// Along a wall at 12 degrees, and past a post that takes 4 or 12 cm of the near
// side: the outer parts there suffer, the far side does not know of it.
// What has come off, has come to rest and is on nothing: neither the road nor
// anything level enough to lie on under the middle of it.
static int floating(const Scene& s, const std::vector<float>& offFor) {
    int n = 0;
    std::vector<const SoftBody*> all;
    for (size_t p = 1; p < s.car.def.parts.size(); ++p) {
        const SoftBody* b = s.car.lat.groupOfPart[p] > 0 ? s.parts.piece((int)p) : nullptr;
        if (b && std::find(all.begin(), all.end(), b) == all.end()) all.push_back(b);
    }
    for (size_t p = 1; p < s.car.def.parts.size(); ++p) {
        if (s.car.lat.groupOfPart[p] <= 0 || offFor[p] < 1.0f) continue;
        const SoftBody* b = s.parts.piece((int)p);
        if (!b || length(b->momentum()) > 0.1f * b->mass()) continue;
        // Pinned to a wall by the car that still stands against it: let it be.
        if (b->touching() > 0 && b->contactCount() > b->touching()) continue;
        const Vec3 c = b->centerOfMass();
        float low = c.y;
        for (int i = 0; i < b->nodeCount(); ++i) low = std::min(low, b->pos(i).y - b->radius[(size_t)i]);
        SurfaceHit hit;
        bool under = s.world.raycast(c, Vec3(c.x, low - 0.06f, c.z), hit);
        std::vector<const SoftBody*> on = all;
        on.push_back(&s.car.body);
        for (const SoftBody* o : on) {
            if (o == b) continue;
            // Another piece will do under any of its nodes.
            for (int i = o == &s.car.body ? -1 : 0; i < b->nodeCount() && !under; ++i) {
                const Vec3 at = i < 0 ? c : b->pos(i);
                for (const SoftTri& t : o->tris) {
                    if (t.bits & TriGone) continue;
                    const Vec3 q0 = o->pos(t.a), q1 = o->pos(t.b), q2 = o->pos(t.c), k = cross(q1 - q0, q2 - q0);
                    if (std::fabs(k.y) < 0.5f * length(k) || k.y == 0.0f) continue;
                    const float up = q0.y - (k.x * (at.x - q0.x) + k.z * (at.z - q0.z)) / k.y;
                    const Vec3 on3(at.x, up, at.z);
                    if (dot(cross(q1 - q0, on3 - q0), k) < 0.0f || dot(cross(q2 - q1, on3 - q1), k) < 0.0f || dot(cross(q0 - q2, on3 - q2), k) < 0.0f) continue;
                    if (up < at.y + 0.06f && up > low - 0.2f) { under = true; break; }
                }
            }
        }
        if (!under) {
            ++n;
            std::printf("        %s is on nothing, %.2f m up\n", s.car.def.parts[p].name.c_str(), low);
        }
    }
    return n;
}

static void testSideswipe() {
    std::printf("[past a wall and a post at 60 km/h, by the side]\n");
    for (const char* n : { "hatch", "van", "pickup", "suv", "box_truck" }) {
        const VehicleDef d = vehicleDef(n);
        const float half = 0.5f * d.width, v = 60.0f / 3.6f;
        int none = 0, far = 0, awake = 0, sunk = 0, doors = 0, hung = 0, cracked = 0;
        float up = 0.0f, fast = 0.0f;
        for (int how = 0; how < 4; ++how) {
            Scene s(d, [&](StaticWorld& w) {
                if (how == 0) w.addBox(Vec3(-half - 1.6f, 1.0f, 12.0f), Vec3(0.3f, 1.0f, 12.0f));
                else {
                    const float x = -half - 0.10f + (how == 1 ? 0.04f : how == 2 ? 0.12f : 0.25f);
                    w.addCapsule(Vec3(x, -0.5f, d.zFront + 3.0f), Vec3(x, 2.2f, d.zFront + 3.0f), 0.10f);
                }
            });
            s.car.place(Vec3(), how == 0 ? -12.0f * DEG2RAD : 0.0f);
            s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), s.car.car.forward() * v, Vec3());
            std::vector<float> offFor(d.parts.size(), 0.0f);
            int most = 0;
            for (int i = 0; i < 240 * 12; ++i) {
                CarInput in;
                in.brake = i > 240 ? 0.5f : 0.0f;
                s.step(in);
                if (how < 3) up = std::max(up, s.car.car.velocity().y);
                for (size_t p = 1; p < d.parts.size(); ++p) {
                    if (s.parts.state((int)p) != PartState::Off) continue;
                    offFor[p] += kDt;
                    // In the step it tears it still springs against the post.
                    const SoftBody* b = s.car.lat.groupOfPart[p] > 0 ? s.parts.piece((int)p) : nullptr;
                    if (b && how < 3 && offFor[p] > 0.1f) fast = std::max(fast, length(b->momentum()) / b->mass());
                }
                if (i % 240 == 239) most = std::max(most, floating(s, offFor));
            }
            hung += most;
            if (how == 3) continue;                       // a hard crash: only what floats is asked
            int hurt = 0;
            for (const CrashEvent& e : s.log) {
                if (e.part < 0 || (e.type != CrashEventType::PartLoose && e.type != CrashEventType::PartOff && e.type != CrashEventType::GlassBurst && e.type != CrashEventType::LampBroken)) continue;
                hurt += d.parts[(size_t)e.part].side <= 0;
                far += d.parts[(size_t)e.part].side > 0;
                doors += how == 0 && e.type == CrashEventType::PartOff && d.parts[(size_t)e.part].kind == PartKind::Door;
            }
            none += hurt == 0;
            cracked += how < 2 && s.parts.glass(d.part("windscreen")) != GlassState::Whole;
            awake += s.car.latticeAwake();
            for (size_t p = 1; p < d.parts.size(); ++p) {
                if (s.car.lat.groupOfPart[p] <= 0 || s.parts.state((int)p) != PartState::Off) continue;
                const SoftBody* b = s.parts.piece((int)p);
                if (b && (b->centerOfMass().y < -0.02f || b->centerOfMass().y > 3.0f)) ++sunk;
            }
        }
        std::printf("      %s\n", n);
        check(none == 0, "something outside breaks or hangs each time, times nothing did", none);
        check(far == 0, "nothing on the far side does, parts", far);
        check(cracked == 0, "along the wall and past the post by 4 cm the windscreen stays whole, times cracked", cracked);
        check(doors == 0, "along the wall no door comes off, doors", doors);
        check(up < 1.5f, "it is not thrown up (under 1.5 m/s), m/s", up);
        check(fast < 1.5f * v, "a tenth of a second after it came off nothing goes faster than 1.5 times the car did, m/s", fast);
        check(sunk == 0, "... and none ends under the road or over 3 m up, pieces that do", sunk);
        check(hung == 0, "a second after it came off no part hangs in the air, parts", hung);
        check(awake == 0, "all asleep 12 s later, awake", awake);
    }
}

// A car's own bumper: along a wall at 60 it springs off at the struck end and
// hangs by the other; a brush at 30 leaves it on, and so does a wall met square.
static void testBumperEnd() {
    std::printf("[a car's bumper comes loose at one end]\n");
    for (const char* n : { "hatch", "sports", "muscle", "ev", "van" }) {
        const VehicleDef d = vehicleDef(n);
        const int p = d.part("bumper_f");
        const float half = 0.5f * d.width;
        int kept = 0, end = 0;
        float drop = 0.0f;
        for (int how = 0; how < 4; ++how) {
            const float deg = how == 0 ? 5.0f : how == 1 ? 12.0f : 20.0f, v = (how == 0 ? 30.0f : 60.0f) / 3.6f;
            Scene s(d, [&](StaticWorld& w) {
                if (how == 3) w.addBox(Vec3(0, 1.0f, d.zFront + 3.0f), Vec3(5.0f, 1.0f, 0.5f));
                else w.addBox(Vec3(-half - 1.6f, 1.0f, 12.0f), Vec3(0.3f, 1.0f, 12.0f));
            });
            s.car.place(Vec3(), how == 3 ? 0.0f : -deg * DEG2RAD);
            s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), s.car.car.forward() * v, Vec3());
            float left = 9.0f, right = 9.0f, moved[2] = {};
            for (int i = 0; i < 240 * 6; ++i) {
                CarInput in;
                in.brake = i > 240 ? 0.5f : 0.0f;
                s.step(in);
            }
            for (int i = 0; i < s.car.body.nodeCount(); ++i) {
                if (s.car.body.ngroup[(size_t)i] != s.car.lat.groupOfPart[(size_t)p]) continue;
                const Vec3 was = s.car.factory()[(size_t)i];
                const float x = was.x, y = s.parts.nodePos(i).y;
                if (std::fabs(x) > 0.4f) {
                    float& m = moved[x > 0.0f];
                    m = std::max(m, length(rotate(conjugate(s.car.car.rotation()), s.parts.nodePos(i) - s.car.car.position()) - was));
                }
                if (x < -0.4f) left = std::min(left, y);
                if (x > 0.4f) right = std::min(right, y);
            }
            if (how == 0 || how == 3) std::printf("        %s, %s: %s\n", n, how ? "square" : "brush", s.parts.state(p) == PartState::On ? "on" : "loose");
            if (how == 0 || how == 3) kept += s.parts.state(p) == PartState::On;
            else {
                end += s.parts.state(p) == PartState::Loose;
                drop = std::max(drop, moved[0]);
                std::printf("        %s, %.0f deg: ends at %.2f and %.2f m, %.2f and %.2f from where they were\n", n, deg, left, right, moved[0], moved[1]);
            }
        }
        char what[120];
        std::snprintf(what, sizeof what, "%s: along a wall at 60 km/h, 12 and 20 degrees, it hangs by one end, times of 2", n);
        check(end == 2, what, end);
        check(drop > 0.10f, "... the struck end over 10 cm from where it was, m", drop);
        check(kept == 2, "a 5 degree brush at 30 and a wall met square leave it on, times of 2", kept);
    }
}

// Lamps and glass by what rubs on them alone: nothing of the body's own
// bending or shaking can break any here.
static void testRubbed() {
    std::printf("[what a wall rubs on breaks]\n");
    int lamps = 0, panes = 0, far = 0, scrapes = 0, light = 0;
    for (const char* n : { "hatch", "van", "pickup", "suv", "ev", "sports" }) {
        for (int how = 0; how < 3; ++how) {
            const VehicleDef d = vehicleDef(n);
            const float half = 0.5f * d.width, deg = how == 0 ? 3.0f : how == 1 ? 12.0f : 20.0f, v = (how == 0 ? 15.0f : 60.0f) / 3.6f;
            Scene s(d, [&](StaticWorld& w) { w.addBox(Vec3(-half - 1.6f, 1.0f, 12.0f), Vec3(0.3f, 1.0f, 12.0f)); });
            s.parts.lampBend = s.parts.lampJerk = s.parts.burstJerk = s.parts.burstBend = 1.0e9f;
            s.parts.crackJerk = s.parts.crackBend = s.parts.crackBlow = 1.0e9f;
            s.car.place(Vec3(), -deg * DEG2RAD);
            s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), s.car.car.forward() * v, Vec3());
            for (int i = 0; i < 240 * 3; ++i) s.step();
            scrapes += s.scrapes;
            for (const CrashEvent& e : s.log) {
                if (e.type != CrashEventType::LampBroken && e.type != CrashEventType::GlassBurst && e.type != CrashEventType::GlassCracked) continue;
                std::printf("        %s, %.0f deg: %s\n", n, deg, d.parts[(size_t)e.part].name.c_str());
                (e.type == CrashEventType::LampBroken ? lamps : panes)++;
                far += d.parts[(size_t)e.part].side > 0;
                light += how == 0;
            }
        }
    }
    check(scrapes > 0, "scrapes are told, events", scrapes);
    check(lamps > 0, "lamps break by the rub alone", lamps);
    check(panes > 0, "side windows break by the rub alone", panes);
    check(far == 0, "none on the far side, of them", far);
    check(light == 0, "a brush at 15 km/h breaks none", light);
}

static void testStripped() {
    std::printf("[stripped bare at 80 km/h]\n");
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        Scene s((CarKind)k);
        const float kg = s.car.car.spec.mass;
        speedUp(s, 80.0f);
        const Sum was = total(s);
        for (size_t p = 0; p < s.car.def.parts.size(); ++p) s.parts.tearOff((int)p);
        for (int w = 0; w < s.car.lat.wheels; ++w) s.parts.tearWheel(w);
        s.step();
        const Sum now = total(s);
        float all = s.car.car.spec.mass;
        std::vector<const SoftBody*> seen;
        for (size_t p = 0; p < s.car.def.parts.size(); ++p) {
            const SoftBody* b = s.parts.piece((int)p);
            if (b && std::find(seen.begin(), seen.end(), b) == seen.end()) { seen.push_back(b); all += b->mass(); }
        }
        for (int w = 0; w < s.car.lat.wheels; ++w)
            if (s.parts.wheelBody(w) >= 0) all += 1.0f / s.pw.rigids().body(s.parts.wheelBody(w)).invMass;
        float slept = -1.0f, energy = 0.0f;
        for (int i = 0; i < 240 * 30 && slept < 0.0f; ++i) {
            s.step();
            if (i % 24 == 0) energy = std::max(energy, total(s).e);
            if (!s.car.latticeAwake()) slept = i * kDt;
        }
        float low = 1.0f;
        for (int n = 0; n < s.car.body.nodeCount(); ++n)
            if (!s.car.body.gone(n) && (s.car.body.flags[(size_t)n] & NodeSurface)) low = std::min(low, s.car.body.pos(n).y - s.car.body.radius[(size_t)n]);
        for (int i = 0; i < 240 * 5; ++i) s.step();
        int awake = 0;
        for (const SoftBody* b : seen) awake += b->awake();
        std::printf("        %-10s %d parts, %d wheels off; %.0f of %.0f kg; asleep after %.1f s, %d pieces still moving, car %s, lowest node %+.3f m\n",
                    carName((CarKind)k), (int)seen.size(), s.count(CrashEventType::WheelOff), all, kg, slept, awake,
                    s.car.propped() ? "propped" : "on its springs", low);
        check(std::fabs(all - kg) < 0.001f * kg, "all the weight is still there (0.1%), kg off", std::fabs(all - kg));
        check(length(now.p - was.p) < 0.01f * length(was.p), "and its momentum (1%), %", 100.0f * length(now.p - was.p) / length(was.p));
        check(energy < 1.01f * now.e, "no energy made on the way (1%), %", 100.0f * (energy / now.e - 1.0f));
        check(slept > 0.0f && awake == 0 && !s.car.latticeAwake(), "it all comes to rest and sleeps, s", slept);
        check(low > -0.03f, "the bare body lies on the road, not in it (3 cm), m", low);
    }
}

// ------------------------------------------------------- glass and lamps ---

static void testGlass() {
    std::printf("[what breaks in which crash]\n");
    const Hit hits[] = { { "wall 5", 5, 0 }, { "wall 30", 30, 0 }, { "wall 60", 60, 0 }, { "wall 100", 100, 0 },
                         { "post 50", 50, 1 }, { "side wall 30", 30, 2 }, { "side post 30", 30, 3 }, { "side post 50", 50, 3 }, { "side post 60", 60, 3 } };
    const char* panes[] = { "windscreen", "glass_fl", "glass_rl", "glass_fr", "glass_rr", "rear_window" };
    const char* lamps[] = { "head_l", "head_r", "tail_l", "tail_r" };
    std::printf("        %-13s", "");
    for (const char* p : panes) std::printf(" %-16s", p);
    std::printf(" lamps fl fr rl rr   loose / off / wheels\n");
    for (const Hit& h : hits) {
        Scene s(CarKind::Hatchback, obstacle(h));
        throwAt(s, h);
        std::printf("        %-13s", h.name);
        for (const char* p : panes) {
            const int i = s.part(p);
            const GlassState g = s.parts.glass(i);
            std::printf(" %-5s %4.1f%% %4.1f", g == GlassState::Whole ? "-" : (g == GlassState::Cracked ? "CRACK" : "BURST"),
                        100.0f * s.parts.glassStretch(i), s.parts.glassJerk(i));
        }
        std::printf("      ");
        for (const char* l : lamps) std::printf("  %s", s.parts.lampBroken(s.part(l)) ? "x" : "-");
        std::printf("   ");
        for (const CrashEvent& e : s.log)
            if (e.type == CrashEventType::PartLoose || e.type == CrashEventType::PartOff)
                std::printf(" %s%s", e.type == CrashEventType::PartOff ? "OFF:" : "", s.car.def.parts[(size_t)e.part].name.c_str());
            else if (e.type == CrashEventType::WheelOff) std::printf(" WHEEL%d", e.index);
        std::printf("\n");
        // Each thing breaks once.
        int most = 0;
        for (const CrashEvent& a : s.log) {
            int n = 0;
            for (const CrashEvent& b : s.log) n += a.type == b.type && a.part == b.part && a.index == b.index;
            most = std::max(most, n);
        }
        if (most > 1) check(false, "every event came once", most);
        const bool wind = s.parts.glass(s.part("windscreen")) == GlassState::Cracked;
        const bool sideL = s.parts.glass(s.part("glass_fl")) == GlassState::Burst;
        if (h.kmh == 5) check(s.log.empty(), "5 km/h into a wall: nothing breaks, events", (double)s.log.size());
        if (h.how == 0 && h.kmh == 30) check(!wind && !sideL, "30 km/h into a wall: windscreen and side glass whole", wind + sideL);
        if (h.how == 0 && h.kmh >= 60) check(wind, "60 km/h and more into a wall: the windscreen cracks", wind);
        if (h.how == 0 && h.kmh >= 60)
            check(s.parts.lampBroken(s.part("head_l")) && s.parts.lampBroken(s.part("head_r")) && !s.parts.lampBroken(s.part("tail_l")),
                  "... both headlamps go, the tail lamps do not", s.count(CrashEventType::LampBroken));
        if (h.how == 2) check(sideL, "side on into a wall at 30: the near window bursts", sideL);
        if (h.how == 3 && h.kmh == 30) {
            check(sideL && s.parts.glass(s.part("glass_fr")) == GlassState::Whole, "side on into a post at 30: only the near window bursts", sideL);
            check(s.count(CrashEventType::PartLoose) + s.count(CrashEventType::PartOff) == 0, "... and no door comes open, doors",
                  s.count(CrashEventType::PartLoose));
        }
        if (h.how == 3 && h.kmh > 30) check(wind && sideL, "side on into a post: windscreen cracks, the near window bursts", wind + sideL);
        if (h.how == 3 && h.kmh == 60) {
            const int fr = s.part("door_fr");
            check(s.parts.state(fr) == PartState::Loose, "... and at 60 the far door's latch goes and it hangs", (int)s.parts.state(fr));
            CarInput braked;        // it comes off the post rolling: in neutral it would for ten seconds
            braked.brake = 1.0f;
            for (int i = 0; i < 240 * 6; ++i) s.step(braked);
            check(!s.car.latticeAwake(), "it hangs on a car that sleeps", s.car.latticeAwake());
            const float a = s.parts.opening(fr);
            check(a > 0.0f && a < 1.4f, "... outside, not in the cabin (0 to 80 deg open), deg", a / DEG2RAD);
        }
    }
}

// ------------------------------------------------------ repair, save, load ---
static float runApart(Scene& a, Scene& b, float seconds) {
    // How far two cars in two worlds driven alike drift apart, m.
    float worst = 0.0f;
    for (int i = 0; i < (int)(seconds / kDt); ++i) {
        CarInput in;
        in.throttle = 0.6f;
        in.steer = i > 240 ? 0.2f : 0.0f;
        CarInput ia = in, ib = in;
        autoShift(a.car.car, ia);
        autoShift(b.car.car, ib);
        a.step(ia);
        b.step(ib);
        worst = std::max(worst, length(a.car.car.position() - b.car.car.position()));
    }
    return worst;
}

static void testRepair() {
    std::printf("[wrecked and repaired twenty times]\n");
    const Hit h = { "side post 50", 50, 3 };
    Scene s(CarKind::Hatchback, obstacle(h));
    const int nodes = s.car.body.nodeCount(), beams = s.car.body.beamCount();
    const float kg = s.car.car.spec.mass;
    int bodies = 0, groups = 0, softs = 0;
    for (int i = 0; i < 20; ++i) {
        throwAt(s, h);
        s.parts.tearWheel(1);
        s.parts.tearOff(s.part("hood"));
        for (int k = 0; k < 24; ++k) s.step();
        s.car.repair();
        if (i == 0) { bodies = s.pw.rigids().bodyCount(); groups = s.pw.rigids().groupCount(); softs = s.pw.softCount(); }
    }
    check(s.car.body.nodeCount() == nodes && s.car.body.beamCount() == beams, "the lattice is as many beams as built", s.car.body.beamCount());
    check(s.pw.rigids().bodyCount() == bodies && s.pw.rigids().groupCount() == groups && s.pw.softCount() == softs && softs == 1,
          "nothing is left in the world: bodies more than after the first", s.pw.rigids().bodyCount() - bodies);
    check(s.car.car.spec.mass == kg && !s.car.wheel(1).lost, "its weight and its wheels are back, kg", s.car.car.spec.mass);
    // It drives as a new one does, side by side.
    Scene fresh(CarKind::Hatchback);
    Scene mended(CarKind::Hatchback);
    mended.parts.tearWheel(0);
    mended.parts.tearOff(mended.part("door_fl"));
    for (int k = 0; k < 480; ++k) mended.step();
    mended.car.repair();
    mended.car.place(Vec3(), 0.0f);
    fresh.car.place(Vec3(), 0.0f);
    // The powertrain is where the wreck left it: stand both a moment.
    hold(fresh, 2.0f);
    hold(mended, 2.0f);
    const float apart = runApart(fresh, mended, 6.0f);
    check(apart < 0.05f, "repaired it drives as new: 6 s side by side (under 5 cm), m apart", apart);
}

static void testSave() {
    std::printf("[saved and loaded]\n");
    const Hit h = { "side post 50", 50, 3 };
    // Once while it all still flies, once when it has settled.
    for (int when = 0; when < 2; ++when) {
        Scene a(CarKind::Hatchback, obstacle(h)), b(CarKind::Hatchback, obstacle(h));
        a.car.place(Vec3(), 0.0f);
        a.car.car.setBodyState(a.car.car.position(), a.car.car.rotation(), Vec3(-50.0f / 3.6f, 0, 0), Vec3());
        a.parts.tearWheel(1);
        for (int i = 0; i < 40; ++i) a.step();
        a.parts.tearOff(a.part("door_rr"));
        a.parts.unlatch(a.part("door_fr"));
        for (int i = 0; i < (when ? 240 * 6 : 40); ++i) a.step();
        std::vector<float> file, again;
        a.car.save(file);
        const bool ok = b.car.load(file.data(), (int)file.size());
        b.car.save(again);
        float worst = file.size() == again.size() ? 0.0f : 1.0e9f;
        for (size_t i = 0; i < file.size() && i < again.size(); ++i) worst = std::max(worst, std::fabs(file[i] - again[i]));
        check(ok && worst < 1.0e-3f, when ? "settled: what is loaded saves the same (1 mm), worst number off"
                                          : "in mid crash: what is loaded saves the same (1 mm), worst number off", worst);
        int same = 0;
        const int parts = (int)a.car.def.parts.size();
        for (int i = 0; i < parts; ++i)
            same += a.parts.state(i) == b.parts.state(i) && a.parts.glass(i) == b.parts.glass(i) && a.parts.lampBroken(i) == b.parts.lampBroken(i);
        check(same == parts, "every part in the same state, of 34", same);
        for (int i = 0; i < 240 * 2; ++i) { a.step(); b.step(); }
        float apart = 0.0f;
        for (int i = 0; i < a.car.body.nodeCount(); ++i) apart = std::max(apart, length(a.parts.nodePos(i) - b.parts.nodePos(i)));
        std::printf("        %d numbers; 2 s later the furthest node, on the car or off it, is %.3f m apart\n", (int)file.size(), apart);
        check(apart < (when ? 0.01f : 0.25f), when ? "and two seconds later (under 1 cm), m" : "and two seconds later (under 25 cm), m", apart);
        // Numbers that are not this car's.
        file.resize(file.size() / 2);
        const bool half = b.car.load(file.data(), (int)file.size());
        check(!half && b.parts.state(b.part("door_rr")) == PartState::On && b.pw.softCount() == 1,
              "half a file is refused and leaves the car whole", half);
    }
}

// -------------------------------------------------------------------- cost ---
static void testCost() {
    std::printf("[what it costs]\n");
    // Awake. The two by turns, the best of each: the machine is shared, and
    // one after the other a compiler starting up looked like 40 us of parts.
    {
        double us[2] = { 1.0e9, 1.0e9 };
        Scene s0(CarKind::Hatchback, nullptr, false), s1(CarKind::Hatchback);
        Scene* s[2] = { &s0, &s1 };
        for (Scene* c : s) {
            c->car.allowSleep = false;
            c->car.wakeNow();
            hold(*c, 0.5f);
        }
        for (int k = 0; k < 40; ++k) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < 60; ++i) s[k & 1]->step();
            us[k & 1] = std::min(us[k & 1], std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 60.0);
        }
        std::printf("        a step of an awake car: %.0f us without parts, %.0f with\n", us[0], us[1]);
        check(us[1] < 1.2 * us[0], "parts on an awake car (under a fifth of its step), %", 100.0 * (us[1] / us[0] - 1.0));
    }
    auto time = [](Scene& s) {
        double best = 1.0e9;
        for (int k = 0; k < 7; ++k) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < 960; ++i) s.step();
            const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 960.0;
            best = std::min(best, us);
        }
        return best;
    };
    Scene bare(CarKind::Hatchback, nullptr, false), with(CarKind::Hatchback), torn(CarKind::Hatchback);
    torn.parts.unlatch(torn.part("door_fl"));
    torn.parts.tearOff(torn.part("door_fr"));
    torn.parts.tearWheel(3);
    for (int i = 0; i < 240 * 12; ++i) torn.step();
    hold(bare, 1.0f);
    hold(with, 1.0f);
    const double b = time(bare), w = time(with), t = time(torn);
    std::printf("        a step of a sleeping car: %.2f us without parts, %.2f with, %.2f with a door hanging, a door and a wheel off\n", b, w, t);
    check(!torn.car.latticeAwake(), "the torn car sleeps", torn.car.latticeAwake());
    check(w - b < 2.0, "parts on a sleeping car (under 2 us a step), us", w - b);
    check(t - b < 10.0, "... with things hanging and lying about (under 10), us", t - b);
}

int main() {
    testDoorSwings();
    testBonnetFlies();
    testPartLeaves();
    testWheelLeaves(CarKind::Hatchback);
    testWheelLeaves(CarKind::Van);
    testWheelHold();
    testTruck();
    testCatalogue();
    testTruckCrash();
    testSideswipe();
    testBumperEnd();
    testRubbed();
    testDoorsCrushed();
    testStripped();
    testGlass();
    testRepair();
    testSave();
    testCost();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
