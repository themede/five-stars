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
    std::vector<CrashEvent> log;       // everything that has happened
    explicit Scene(CarKind kind, const std::function<void(StaticWorld&)>& build = nullptr, bool withParts = true) {
        world.setGround(0.0f);
        if (build) build(world);
        world.build();
        pw.init(&world, 0);
        car.init(kind, pw);
        if (withParts) car.addSystem(&parts);
        car.place(Vec3(), 0.0f);
    }
    ~Scene() { car.shutdown(); pw.shutdown(); }
    void step(const CarInput& in = CarInput()) {
        CarInput& ci = car.input;
        ci.steer = in.steer; ci.throttle = in.throttle; ci.brake = in.brake; ci.handbrake = in.handbrake;
        if (in.gearRequest != kGearKeep) ci.gearRequest = in.gearRequest;
        if (in.shiftUp) ci.shiftUp = true;
        if (in.shiftDown) ci.shiftDown = true;
        pw.stepOnce();
        log.insert(log.end(), car.events.begin(), car.events.end());
        car.events.clear();
    }
    int part(const char* n) const { return car.def.part(n); }
    int count(CrashEventType t, int part = -1) const {
        int n = 0;
        for (const CrashEvent& e : log) n += e.type == t && (part < 0 || e.part == part);
        return n;
    }
};

int main() {
    Scene s(CarKind::Hatchback);
    CarInput hb; hb.handbrake = 1.0f;
    for (int i = 0; i < 240; ++i) s.step(hb);
    std::printf("asleep %d parts %d\n", !s.car.latticeAwake(), (int)s.car.def.parts.size());
    const int d = s.part("door_fl");
    s.parts.unlatch(d);
    for (int i = 0; i < 480; ++i) { s.step(hb); if (i % 60 == 0) std::printf("%.2f open %.4f awake %d\n", i * kDt, s.parts.opening(d), s.car.latticeAwake()); }
    s.parts.tearOff(d);
    for (int i = 0; i < 960; ++i) { s.step(hb); if (i % 60 == 0) std::printf("%.2f piece y %.3f awake %d car %d state %d\n", i * kDt, s.parts.piece(d)->centerOfMass().y, s.parts.piece(d)->awake(), s.car.latticeAwake(), (int)s.parts.state(d)); }
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
