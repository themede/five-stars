// =============================================================================
//  phys_hybrid.cpp - Ф5: the car drives on its chassis and crashes as a lattice.
//
//  What has to hold (PLAN Ф5):
//    * with the lattice asleep, the chassis' own numbers do not move (2%);
//      and driven THROUGH an awake lattice, they barely do;
//    * waking up and falling asleep do not kick the car (under 0.05 m/s);
//    * after 30 km/h into a wall the car drives away under its own power;
//    * after a corner hit a wheel stands bent and the car pulls (a number);
//    * after 100 km/h a wheel is off or turned more than 10 degrees.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_hybrid.cpp
//       src\phys\CarHybrid.cpp src\phys\CarLattice.cpp src\phys\Static.cpp src\phys\Soft.cpp
//       src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\phys_hybrid.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>
#include "../src/phys/CarHybrid.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static const float kDt = 1.0f / 240.0f;

// Puts an automatic in D, and keeps a manual in its band.
static void autoShift(const Vehicle& car, CarInput& in) {
    if (car.pt().gear() == 0) { in.gearRequest = 1; return; }
    if (car.pt().spec().gearbox.automatic) return;
    const float rpm = car.out().engineRpm;
    if (rpm > 6300.0f && car.pt().gear() < car.pt().gearCount()) in.shiftUp = true;
    else if (rpm < 1250.0f && car.pt().gear() > 1) in.shiftDown = true;
}

// A flat world with whatever the scene adds, a physics world and one car.
struct Scene {
    StaticWorld world;
    PhysWorld pw;
    CarHybrid car;
    explicit Scene(CarKind kind, const std::function<void(StaticWorld&)>& build = nullptr) {
        world.setGround(0.0f);
        if (build) build(world);
        world.build();
        pw.init(&world, 0);
        car.init(kind, pw);
    }
    ~Scene() { car.shutdown(); pw.shutdown(); }
    void step(const CarInput& in) {
        // Edge-triggered inputs: whatever the driver sets now fires once.
        CarInput& ci = car.input;
        ci.steer = in.steer; ci.throttle = in.throttle; ci.brake = in.brake; ci.handbrake = in.handbrake;
        if (in.gearRequest != kGearKeep) ci.gearRequest = in.gearRequest;
        if (in.shiftUp) ci.shiftUp = true;
        if (in.shiftDown) ci.shiftDown = true;
        pw.stepOnce();
    }
};

// ------------------------------------------------------------------ driving --
// The same manoeuvres on a bare chassis, on a hybrid whose lattice sleeps, and
// on one whose lattice is kept awake: the hybrid must not change the car.
struct Numbers {
    float restY = 0, frontShare = 0;     // standing: centre of mass height, front axle load share
    float t100 = 0;                      // s, 0-100 km/h
    float stop = 0;                      // m, 100-0 km/h on the brakes
    float yaw = 0, latG = 0, roll = 0;   // 60 km/h, steer 0.3, after 3 s
    float slalomZ = 0, slalomX = 0;      // where a 6 s slalom ends
    int   wakes = 0;
};

using Driver = std::function<void(const Vehicle&, CarInput&, float)>;

// Runs `seconds` of a manoeuvre; `stepper` advances one outer step.
static void run(const Vehicle& v, float seconds, const Driver& d, const std::function<void(const CarInput&)>& stepper,
                const std::function<bool(float)>& stop = nullptr) {
    float t = 0.0f;
    const int n = (int)std::lround(seconds / kDt);
    for (int i = 0; i < n; ++i) {
        CarInput in;
        d(v, in, t);
        stepper(in);
        t += kDt;
        if (stop && stop(t)) break;
    }
}

static Numbers manoeuvres(CarKind kind, int mode) {   // 0 bare, 1 asleep, 2 awake
    Numbers out;
    auto one = [&](const std::function<void(Vehicle&, const std::function<void(const CarInput&)>&)>& body) {
        if (mode == 0) {
            Vehicle car;
            car.init(kind);
            car.setGroundHeight(0.0f);
            car.place(Vec3(), 0.0f);
            body(car, [&](const CarInput& in) { car.update(kDt, in); });
        } else {
            Scene s(kind);
            s.car.place(Vec3(), 0.0f);
            if (mode == 2) { s.car.allowSleep = false; s.car.wakeNow(); }
            body(s.car.car, [&](const CarInput& in) { s.step(in); });
            out.wakes += s.car.wakes;
        }
    };
    // Standing.
    one([&](Vehicle& car, const std::function<void(const CarInput&)>& st) {
        run(car, 2.0f, [](const Vehicle&, CarInput& in, float) { in.handbrake = 1.0f; }, st);
        out.restY = car.position().y;
        float f = 0, all = 0;
        for (int i = 0; i < WheelCount; ++i) { all += car.wheel(i).load; if (wheelIsFront(i)) f += car.wheel(i).load; }
        out.frontShare = all > 0 ? f / all : 0;
    });
    // 0-100, then 100-0.
    one([&](Vehicle& car, const std::function<void(const CarInput&)>& st) {
        float t100 = -1;
        float t = 0;
        run(car, 20.0f, [&](const Vehicle& c, CarInput& in, float tt) { autoShift(c, in); in.throttle = 1.0f; t = tt; }, st,
            [&](float tt) { if (car.speedKmh() >= 100.0f) { t100 = tt; return true; } return false; });
        out.t100 = t100;
        const Vec3 at = car.position();
        run(car, 10.0f, [](const Vehicle&, CarInput& in, float) { in.brake = 1.0f; }, st,
            [&](float) { return car.speedKmh() < 0.5f; });
        out.stop = lengthXZ(car.position() - at);
        (void)t;
    });
    // A steady corner at 60 km/h.
    one([&](Vehicle& car, const std::function<void(const CarInput&)>& st) {
        run(car, 20.0f, [&](const Vehicle& c, CarInput& in, float) { autoShift(c, in); in.throttle = 1.0f; }, st,
            [&](float) { return car.speedKmh() >= 60.0f; });
        run(car, 3.0f, [&](const Vehicle& c, CarInput& in, float) {
            autoShift(c, in);
            in.steer = 0.3f;
            in.throttle = c.speedKmh() < 60.0f ? 0.6f : 0.15f;
        }, st);
        out.yaw = car.angularVel().y;
        out.latG = std::fabs(car.angularVel().y) * length(car.velocity()) / 9.81f;   // v w: the steady state's
        out.roll = std::asin(clampf(car.right().y, -1.0f, 1.0f));
    });
    // A slalom: where it ends is everything that happened on the way.
    one([&](Vehicle& car, const std::function<void(const CarInput&)>& st) {
        run(car, 20.0f, [&](const Vehicle& c, CarInput& in, float) { autoShift(c, in); in.throttle = 1.0f; }, st,
            [&](float) { return car.speedKmh() >= 50.0f; });
        const Vec3 at = car.position();
        run(car, 6.0f, [&](const Vehicle& c, CarInput& in, float t) {
            autoShift(c, in);
            in.steer = 0.5f * std::sin(t * 2.0f);
            in.throttle = c.speedKmh() < 50.0f ? 0.6f : 0.1f;
        }, st);
        out.slalomZ = car.position().z - at.z;
        out.slalomX = car.position().x - at.x;
    });
    return out;
}

static float rel(float a, float b) { return std::fabs(a - b) / std::max(std::fabs(b), 1.0e-6f); }

static void testDriving() {
    std::printf("[the chassis' numbers through the hybrid]\n");
    const Numbers b = manoeuvres(CarKind::Hatchback, 0);
    const Numbers s = manoeuvres(CarKind::Hatchback, 1);
    const Numbers w = manoeuvres(CarKind::Hatchback, 2);
    const char* names[3] = { "bare chassis", "lattice asleep", "lattice awake" };
    const Numbers* all[3] = { &b, &s, &w };
    for (int k = 0; k < 3; ++k) {
        const Numbers& n = *all[k];
        std::printf("        %-15s rest y %.4f m, front %.3f; 0-100 %.2f s; 100-0 %.2f m; corner yaw %.4f rad/s, %.3f g,"
                    " roll %.2f deg; slalom ends (%.2f, %.2f) m; woke %d times\n",
                    names[k], n.restY, n.frontShare, n.t100, n.stop, n.yaw, n.latG, n.roll / DEG2RAD, n.slalomX, n.slalomZ,
                    n.wakes);
    }
    auto worst = [&](const Numbers& n) {
        float m = 0.0f;
        m = std::max(m, rel(n.restY, b.restY));
        m = std::max(m, rel(n.frontShare, b.frontShare));
        m = std::max(m, rel(n.t100, b.t100));
        m = std::max(m, rel(n.stop, b.stop));
        m = std::max(m, rel(n.yaw, b.yaw));
        m = std::max(m, rel(n.latG, b.latG));
        m = std::max(m, rel(n.slalomZ, b.slalomZ));
        return m;
    };
    check(s.wakes == 0, "lattice asleep: it never woke on an empty road", s.wakes);
    check(worst(s) <= 0.02f, "lattice asleep: worst number against the bare chassis (2%), share", worst(s));
    check(worst(w) <= 0.05f, "lattice awake: worst number against the bare chassis (5%), share", worst(w));
    check(std::fabs(w.slalomX - b.slalomX) < 0.5f, "lattice awake: the slalom ends within 0.5 m sideways, m",
          std::fabs(w.slalomX - b.slalomX));
}


// -------------------------------------------------------------- the switches --
// Wakes the lattice every 3 s of a slalom and lets it fall asleep again;
// the car must not feel either. A kick shows as a step in the acceleration:
// the second difference of the velocity at the switch, against its usual.
static void testSwitches() {
    std::printf("[waking up and falling asleep]\n");
    Scene s(CarKind::Hatchback);
    s.car.place(Vec3(), 0.0f);
    std::vector<Vec3> v, w;
    std::vector<int> awake;
    float t = 0.0f;
    for (int i = 0; i < (int)(32.0f / kDt); ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        const float kmh = s.car.car.speedKmh();
        if (t < 8.0f) in.throttle = 1.0f;
        else {
            in.steer = 0.35f * std::sin((t - 8.0f) * 2.2f);
            in.throttle = kmh < 50.0f ? 0.5f : 0.1f;
            if (i % 720 == 0) s.car.wakeNow();   // every 3 s
        }
        s.step(in);
        v.push_back(s.car.car.velocity());
        w.push_back(s.car.car.angularVel());
        awake.push_back(s.car.latticeAwake() ? 1 : 0);
        t += kDt;
    }
    float atSwitch = 0.0f, usual = 0.0f, spinAtSwitch = 0.0f, spinUsual = 0.0f;
    for (size_t i = 2; i + 1 < v.size(); ++i) {
        if ((float)i * kDt < 8.5f) continue;
        const float d2 = length((v[i + 1] - v[i]) - (v[i] - v[i - 1]));
        const float s2 = length((w[i + 1] - w[i]) - (w[i] - w[i - 1])) * 2.0f;   // at the ends of the car, 2 m out
        // the step a switch happened at, and the one after it
        const bool sw = awake[i] != awake[i - 1] || awake[i + 1] != awake[i];
        if (sw) { atSwitch = std::max(atSwitch, d2); spinAtSwitch = std::max(spinAtSwitch, s2); }
        else { usual = std::max(usual, d2); spinUsual = std::max(spinUsual, s2); }
    }
    std::printf("        %d wakes, %d sleeps; velocity step at a switch %.4f m/s (usually up to %.4f), spin at 2 m %.4f m/s"
                " (usually %.4f); last fell asleep with a node %.4f m/s off the rigid motion\n",
                s.car.wakes, s.car.sleeps, atSwitch, usual, spinAtSwitch, spinUsual, s.car.lastSleepJump);
    check(s.car.wakes >= 8 && s.car.sleeps >= 8, "woke and slept every 3 s of the slalom (8 each)",
          std::min(s.car.wakes, s.car.sleeps));
    check(atSwitch < 0.05f, "velocity step at a switch (under 0.05 m/s), m/s", atSwitch);
    check(spinAtSwitch < 0.05f, "spin step at a switch, at 2 m from the centre (under 0.05 m/s), m/s", spinAtSwitch);
    check(s.car.lastSleepJump < 0.05f, "worst node against the rigid motion as it fell asleep, m/s", s.car.lastSleepJump);
}

// ------------------------------------------------------------------ crashes --
// Holds a speed until the lattice wakes (it has met the wall), then lets go.
// Returns the speed it met the wall at, km/h.
static float driveInto(Scene& s, float kmh, float seconds) {
    float hit = -1.0f;
    for (int i = 0; i < (int)(seconds / kDt); ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        if (hit < 0.0f) {
            if (s.car.latticeAwake()) hit = s.car.car.speedKmh();
            else in.throttle = s.car.car.speedKmh() < kmh ? 1.0f : 0.0f;
        }
        s.step(in);
    }
    return hit;
}

static void settle(Scene& s, float seconds) {
    for (int i = 0; i < (int)(seconds / kDt); ++i) s.step(CarInput());
}

static void printWheels(const CarHybrid& h) {
    const char* n[4] = { "fl", "fr", "rl", "rr" };
    std::printf("        wheels:");
    for (int k = 0; k < 4; ++k) {
        const HybridWheel& w = h.wheel(k);
        std::printf(" %s camber %+.1f toe %+.1f deg, mount (%+.3f %+.3f %+.3f) m, torn %d%s;", n[k], w.camber / DEG2RAD,
                    w.toe / DEG2RAD, w.mount.x, w.mount.y, w.mount.z, w.mountsTorn, w.lost ? " OFF" : "");
    }
    std::printf("\n");
}

static void wall(StaticWorld& w, float z, float xLo, float xHi) {
    w.addBox(Vec3(0.5f * (xLo + xHi), 1.0f, z + 0.5f), Vec3(0.5f * (xHi - xLo), 1.0f, 0.5f));
}

// After 30 km/h into a wall: the car backs away on its own power.
static void testDriveAway() {
    std::printf("[30 km/h into a wall, then reverse]\n");
    Scene s(CarKind::Hatchback, [](StaticWorld& w) { wall(w, 25.0f, -5.0f, 5.0f); });
    s.car.place(Vec3(), 0.0f);
    const float hit = driveInto(s, 30.0f, 8.0f);
    settle(s, 2.0f);
    const int sleptAfter = s.car.sleeps;
    const float plastic = s.car.body.plasticWork();
    printWheels(s.car);
    const Vec3 at = s.car.car.position();
    for (int i = 0; i < (int)(4.0f / kDt); ++i) {
        CarInput in;
        in.gearRequest = i == 0 ? -1 : kGearKeep;
        in.throttle = i > 10 ? 0.5f : 0.0f;
        s.step(in);
    }
    const float back = at.z - s.car.car.position().z;
    std::printf("        met the wall at %.1f km/h, %.1f kJ into the metal; asleep again %s; backed away %.2f m in 4 s,"
                " %.1f km/h, %.2f m off line\n",
                hit, plastic / 1000.0f, sleptAfter > 0 ? "yes" : "no", back, s.car.car.speedKmh(),
                std::fabs(s.car.car.position().x - at.x));
    check(hit > 27.0f && hit < 32.0f, "met the wall at 30 km/h, km/h", hit);
    check(plastic > 10.0e3f, "the front end took it (over 10 kJ plastic), J", plastic);
    check(sleptAfter > 0, "the lattice fell asleep again after the crash", sleptAfter);
    check(back > 3.0f, "backed away on its own power, 4 s in reverse (over 3 m), m", back);
}

// Drives a car with the wheel dead straight for 8 s, gently on the throttle.
// How tightly it turns by itself (m: the path's length over how far its
// heading turned; a straight car's is huge) and how far off the line it is
// after its first 30 m.
static void straightRun(Scene& s, float& radius, float& off30) {
    const Vec3 at = s.car.car.position();
    off30 = 0.0f;
    float path = 0.0f, turned = 0.0f;
    Vec3 last = at;
    for (int i = 0; i < (int)(8.0f / kDt); ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        in.throttle = s.car.car.speedKmh() < 40.0f ? 0.5f : 0.15f;
        s.step(in);
        const Vec3 p = s.car.car.position();
        path += lengthXZ(p - last);
        turned += s.car.car.angularVel().y * kDt;
        last = p;
        if (off30 == 0.0f && path > 30.0f) off30 = p.x - at.x;
    }
    turned = std::fabs(turned);
    radius = turned > 1.0e-5f ? path / turned : 1.0e6f;
}

// A quarter of the nose into a wall at 50 km/h: the wheel behind it stands
// bent, and the car will not drive straight.
static void testCornerHit() {
    std::printf("[a quarter of the nose into a wall at 50 km/h, then a straight road]\n");
    float cleanR = 0, cleanOff = 0;
    {
        Scene c(CarKind::Hatchback);
        c.car.place(Vec3(), 0.0f);
        straightRun(c, cleanR, cleanOff);
    }
    // Car 1.80 m wide: the wall covers its left 0.45 m.
    Scene s(CarKind::Hatchback, [](StaticWorld& w) { wall(w, 30.0f, -6.0f, -0.45f); });
    s.car.place(Vec3(), 0.0f);
    const float hit = driveInto(s, 50.0f, 8.0f);
    settle(s, 2.0f);
    printWheels(s.car);
    const HybridWheel& fl = s.car.wheel(0);
    const float bent = std::max(std::fabs(fl.camber), std::fabs(fl.toe));
    s.car.place(Vec3(30.0f, 0.0f, 0.0f), 0.0f);   // a clear road; the damage comes along
    float r = 0, off = 0;
    straightRun(s, r, off);
    std::printf("        met the wall at %.1f km/h; wheel straight for 8 s: turns on a %.1f m radius, %.2f m off line after 30 m"
                " (a clean car: %.0f m, %.3f m)\n", hit, r, off, cleanR, cleanOff);
    check(hit > 46.0f && hit < 53.0f, "met the wall at 50 km/h, km/h", hit);
    check(bent > 2.0f * DEG2RAD, "front left wheel bent (camber or toe over 2 deg), deg", bent / DEG2RAD);
    check(cleanR > 5000.0f, "a clean car with the wheel straight goes straight (radius over 5 km), m", cleanR);
    check(r < 200.0f, "the bent car turns by itself (radius under 200 m), m", r);
    check(std::fabs(off) > 0.5f, "and is off the line after 30 m (over 0.5 m), m", std::fabs(off));
}

// After 100 km/h into a wall a front wheel is off or turned past 10 degrees.
static void testHundred() {
    std::printf("[100 km/h into a wall]\n");
    Scene s(CarKind::Hatchback, [](StaticWorld& w) { wall(w, 200.0f, -5.0f, 5.0f); });
    s.car.place(Vec3(), 0.0f);
    const float hit = driveInto(s, 100.0f, 22.0f);
    settle(s, 1.0f);
    printWheels(s.car);
    float worst = 0.0f;
    bool off = false;
    for (int k = 0; k < 2; ++k) {
        const HybridWheel& w = s.car.wheel(k);
        off |= w.lost;
        worst = std::max(worst, std::max(std::fabs(w.camber), std::fabs(w.toe)));
    }
    std::printf("        met the wall at %.1f km/h; worst front wheel %.1f deg%s\n", hit, worst / DEG2RAD,
                off ? ", one is off" : "");
    check(hit > 95.0f && hit < 105.0f, "met the wall at 100 km/h, km/h", hit);
    check(off || worst > 10.0f * DEG2RAD, "a front wheel off or turned over 10 deg, deg", worst / DEG2RAD);
}

int main() {
    testDriving();
    testSwitches();
    testDriveAway();
    testCornerHit();
    testHundred();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
