// =============================================================================
//  veh_mech.cpp - what stops working when which part is crushed.
//
//  What has to hold:
//    * into a wall at 30 km/h the car drives away and nothing under the bonnet
//      knows of it; at 60 the radiator is gone and the engine with it, there or
//      within the minutes an engine lives without water; hit from behind at 50
//      everything in front is whole and the tank is tight [1];
//    * a holed radiator, an empty sump: how long the engine lasts [2];
//    * one half of the brakes torn off still stops a car from 100 in 168 m [3];
//    * a half shaft, a propshaft, a tie rod, a battery, a tank: what the driver
//      still has and what he has not;
//    * a truck's air: filled as fast as it must be, eight pushes on the pedal,
//      the lamp, the springs that come on by themselves [4], [5];
//    * trucks and a bus on their own lattices, by the same rules;
//    * every event once; repair() gives back a car that drives to the last bit
//      like a new one, save() and load() one that goes on breaking where it was;
//      an undamaged car drives to the last bit as one without any of this;
//    * asleep it costs next to nothing.
//
//  [1] 49 CFR 571.301: no more than 28 g of fuel lost from the impact until the
//      car stands. (The rule's car is hit by an 80 km/h trolley that crumples;
//      50 km/h backwards into a wall is about as much for the car.)
//  [2] https://www.science.ca/askascientist/viewquestion.php?qID=1532: without
//      water "a few minutes or an hour depending how hard"; without oil and
//      water 47 s (https://autos.yahoo.com/long-car-run-without-oil-200052908.html)
//  [3] 49 CFR 571.135 S7.5 (70 m whole), S7.10 (168 m on half the brakes),
//      https://www.law.cornell.edu/cfr/text/49/571.135
//  [4] 49 CFR 571.121 S5.1.1, S5.1.2.1, S5.1.5,
//      https://www.law.cornell.edu/cfr/text/49/571.121
//  [5] spring brakes drag below 70 psi and are on between 45 and 20,
//      https://sgi.sk.ca/air-brake/-/knowledge_base/air-brake/parking-brake-system
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_mech.cpp
//       src\phys\CarMech.cpp src\phys\CarParts.cpp src\phys\CarHybrid.cpp src\phys\CarLattice.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp
//       src\phys\Jobs.cpp src\vehicle\AirBrakes.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp
//       src\vehicle\Engine.cpp src\vehicle\VehicleDef.cpp
//       /I src /Fobuild\tobj\ /Fe:build\veh_mech.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/phys/CarMech.h"
#include "../src/phys/CarParts.h"
#include "../src/vehicle/AirBrakes.h"
#include "veh_defs.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got) {
    std::printf("  %s  %-72s %g\n", ok ? "ok  " : "FAIL", what.c_str(), got);
    if (!ok) ++g_fail;
}

static const float kDt = 1.0f / 240.0f;
static const float kWall = 60.0f;

struct Scene {
    StaticWorld world;
    PhysWorld pw;
    CarHybrid car;
    CarParts parts;
    CarMech mech;
    std::vector<CrashEvent> log;
    explicit Scene(CarKind kind, bool withMech = true) {
        ground();
        car.init(kind, pw);
        car.addSystem(&parts);
        if (withMech) car.addSystem(&mech);
        away();
    }
    explicit Scene(const VehicleDef& def) {
        ground();
        ok = car.init(def, pw);
        car.addSystem(&parts);
        car.addSystem(&mech);
        away();
    }
    bool ok = true;
    void ground() {
        world.setGround(0.0f);
        world.addBox(Vec3(0, 2, kWall + 0.5f), Vec3(5, 2, 0.5f));
        world.build();
        pw.init(&world, 0);
    }
    ~Scene() { car.shutdown(); pw.shutdown(); }
    // Off to the side of the wall, with the road free ahead.
    void away() { car.place(Vec3(200.0f, 0, 0), 0.0f); }
    void step(const CarInput& in = CarInput()) {
        const bool on = in.ignition;
        CarInput& ci = car.input;
        ci.steer = in.steer; ci.throttle = in.throttle; ci.brake = in.brake; ci.handbrake = in.handbrake;
        ci.ignition = on; ci.starter = in.starter;
        ci.gearRequest = in.gearRequest; ci.shiftUp = in.shiftUp; ci.shiftDown = in.shiftDown;
        pw.stepOnce();
        log.insert(log.end(), car.events.begin(), car.events.end());
        car.events.clear();
    }
    int count(CrashEventType t, int index = -2) const {
        int n = 0;
        for (const CrashEvent& e : log) n += e.type == t && (index < -1 || e.index == index);
        return n;
    }
    // Of the kinds CarMech sends.
    int mechEvents() const {
        int n = 0;
        for (const CrashEvent& e : log)
            n += (e.type >= CrashEventType::RadiatorLeak && e.type <= CrashEventType::DrivelineBroken) || e.type >= CrashEventType::SteeringBroken;
        return n;
    }
    // Into the wall, nose or tail first, and until it lies still.
    void crash(float kmh, bool tail = false) {
        car.place(Vec3(0, 0, kWall - 0.5f * car.def.length - 0.8f), tail ? 3.14159265f : 0.0f);
        for (int i = 0; i < 60; ++i) step();
        car.car.setBodyState(car.car.position(), car.car.rotation(), Vec3(0, 0, kmh / 3.6f), Vec3());
        for (int i = 0; i < 240 * 3; ++i) step();
    }
};

static void autoShift(const Vehicle& car, CarInput& in) {
    if (car.pt().gear() == 0) { in.gearRequest = 1; return; }
    if (car.pt().spec().gearbox.automatic) return;
    const float rpm = car.out().engineRpm;
    if (rpm > 0.85f * car.pt().spec().engine.redlineRpm && car.pt().gear() < car.pt().gearCount()) in.shiftUp = true;
    else if (rpm < 1250.0f && car.pt().gear() > 1) in.shiftDown = true;
}

// A driver who wants that speed, straight ahead: he steers against a bent car.
// One who gets nowhere takes his foot off.
struct Driver {
    float kmh = 50.0f, stuck = 0.0f, x = 200.0f, most = 0.0f, off = 0.0f;
    CarInput at(const Vehicle& car) {
        CarInput in;
        autoShift(car, in);
        const float v = car.speedKmh();
        stuck = v < 3.0f ? stuck + kDt : 0.0f;
        if (stuck < 10.0f) in.throttle = clampf((kmh - v) * 0.08f, 0.0f, 0.6f);
        const float side = car.position().x - x;
        in.steer = clampf(-2.0f * std::atan2(car.forward().x, car.forward().z) - 0.05f * side, -1.0f, 1.0f);
        most = std::max(most, std::fabs(in.steer));
        off = std::max(off, std::fabs(side));
        // A gear up when there is no need of the revs.
        if (!car.pt().spec().gearbox.automatic && car.out().engineRpm > 3000.0f && v > 0.8f * kmh && car.pt().gear() < car.pt().gearCount()) in.shiftUp = true;
        return in;
    }
};

// Seconds until `done`, or `most`.
template <class F>
static float drive(Scene& s, float kmh, float most, F done, Driver* who = nullptr) {
    Driver own;
    Driver& d = who ? *who : own;
    d.kmh = kmh;
    float t = 0.0f;
    for (; t < most && !done(); t += kDt) s.step(d.at(s.car.car));
    return t;
}

static const char* const kPart[] = { "radiator", "belt", "sump", "engine", "gearbox", "battery", "tank", "air tanks" };

static std::string whatBroke(const CarMech& m) {
    std::string s;
    for (int p = 0; p < (int)MechPart::Count; ++p) if (m.broken((MechPart)p)) s += std::string(s.empty() ? "" : " ") + kPart[p];
    static const char* const link[] = { "shaft", "tie rod", "hose" };
    for (int l = 0; l < 3; ++l) for (int k = 0; k < 4; ++k)
        if (m.broken((MechLink)l, k)) s += " " + std::string(link[l]) + "_" + std::to_string(k);
    if (m.propshaftBroken()) s += " propshaft";
    return s.empty() ? "nothing" : s;
}

// ================================ crashes ====================================
static void testCrashes() {
    std::printf("\ninto a wall at 30, at 60, and backwards at 50\n");
    for (int k = 0; k < 7; ++k) {
        const CarKind kind = (CarKind)k;
        const std::string name = carName(kind);
        const bool ev = kind == CarKind::EV;
        {
            Scene s(kind);
            s.crash(30.0f);
            std::printf("  -- %s, 30 km/h: %s\n", name.c_str(), whatBroke(s.mech).c_str());
            check(s.mechEvents() == 0, name + " at 30: nothing mechanical broke, events", s.mechEvents());
            s.away();
            const Vec3 from = s.car.car.position();
            float hot = 0.0f;
            Driver who;
            drive(s, 50.0f, 80.0f, [&] { hot = std::max(hot, s.car.car.pt().engine().coolantC()); return false; }, &who);
            const float went = length(s.car.car.position() - from);
            Scene fresh(kind);
            const Vec3 start = fresh.car.car.position();
            drive(fresh, 50.0f, 80.0f, [] { return false; });
            const float whole = length(fresh.car.car.position() - start);
            check(went > 0.95f * whole, name + " at 30: drives on, m in 80 s against " + std::to_string((int)whole) + " whole", went);
            check(who.off < 1.0f, name + " at 30: ... in its lane, m off it at worst", who.off);
            std::printf("        with at most %.0f%% of the lock\n", 100.0f * who.most);
            check(s.mechEvents() == 0 && hot < 115.0f, name + " at 30: ... and does not boil, C", hot);
        }
        {
            Scene s(kind);
            s.crash(60.0f);
            std::printf("  -- %s, 60 km/h: %s\n", name.c_str(), whatBroke(s.mech).c_str());
            check(s.mech.broken(MechPart::Radiator) && s.count(CrashEventType::RadiatorLeak) == 1, name + " at 60: the radiator leaks, said once", s.mech.leaking(MechPart::Radiator));
            const bool there = s.count(CrashEventType::EngineDead) == 1;
            s.away();
            const Vec3 from = s.car.car.position();
            // An electric motor has no water to boil: its own is only what cools it.
            const float t = drive(s, 50.0f, 3600.0f, [&] { return s.count(CrashEventType::EngineDead) > 0; });
            const float went = length(s.car.car.position() - from);
            std::printf("        engine: %s, %.0f s of trying, %.0f m, %.0f C\n", there ? "dead where it stands" : "dies on the way", t, went, s.car.car.pt().engine().coolantC());
            check(t < 3600.0f, name + " at 60: the engine is finished within the hour, s", t);
            check(there || t > 40.0f, name + " at 60: ... and not of a sudden later, s", t);
            check(s.count(CrashEventType::EngineDead) == 1, name + " at 60: ... said once", s.count(CrashEventType::EngineDead));
            // Smashed where it stands, it has had no time to run dry.
            for (int i = 0; i < 240 * 600 && s.mech.coolant() >= 0.02f; ++i) s.step();
            check(s.mech.coolant() < 0.02f || ev, name + " at 60: its water is gone ten minutes on, share left", s.mech.coolant());
        }
        {
            Scene s(kind);
            s.crash(50.0f, true);
            std::printf("  -- %s, backwards 50 km/h: %s\n", name.c_str(), whatBroke(s.mech).c_str());
            int broke = 0;
            float worst = 0.0f;
            for (MechPart p : { MechPart::Radiator, MechPart::Belt, MechPart::Sump, MechPart::Engine, MechPart::Gearbox, MechPart::Battery }) {
                broke += s.mech.broken(p);
                worst = std::max(worst, s.mech.strain(p));
            }
            check(broke == 0 && worst < 0.5f, name + " backwards: what makes it go is whole, strain at worst", worst);
            check(!s.mech.broken(MechPart::FuelTank), name + " backwards: the tank is tight, strain", s.mech.strain(MechPart::FuelTank));
            check(s.car.car.pt().engine().running(), name + " backwards: the engine runs", s.car.car.out().engineRpm);
        }
    }
}

// ============================= one at a time =================================
static void testEngine() {
    std::printf("\nan engine without water, and without oil\n");
    for (CarKind kind : { CarKind::Hatchback, CarKind::Muscle, CarKind::Van }) {
        const std::string name = carName(kind);
        auto life = [&](MechPart p, float kmh, bool both) {
            Scene s(kind);
            drive(s, kmh, kmh > 0.0f ? 20.0f : 1.0f, [] { return false; });
            s.mech.breakPart(s.car, p);
            if (both) s.mech.breakPart(s.car, MechPart::Sump);
            return drive(s, kmh, 3700.0f, [&] { return s.car.car.pt().engine().seized(); });
        };
        const float road = life(MechPart::Radiator, 90.0f, false), idle = life(MechPart::Radiator, 0.0f, false);
        const float oil = life(MechPart::Sump, 90.0f, false), both = life(MechPart::Radiator, 90.0f, true);
        check(road > 120.0f && road < 900.0f, name + ", radiator holed at 90 km/h: a few minutes, s", road);
        check(idle > road && idle > 300.0f, name + ", the same standing at idle: longer, s", idle);
        check(oil > 30.0f && oil < 300.0f, name + ", sump cracked at 90 km/h: a minute or few, s", oil);
        check(both <= oil + 1.0f, name + ", both: no longer than the oil, s", both);
    }
}

static float stopFrom(Scene& s, float kmh) {
    drive(s, kmh + 5.0f, 60.0f, [&] { return s.car.car.speedKmh() > kmh + 0.5f; });
    CarInput in;
    in.brake = 1.0f;
    in.gearRequest = 0;
    while (s.car.car.speedKmh() > kmh) s.step(in);
    const Vec3 from = s.car.car.position();
    for (int i = 0; i < 240 * 40 && s.car.car.speedKmh() > 0.5f; ++i) s.step(in);
    return length(s.car.car.position() - from);
}

static void testBrakes() {
    std::printf("\nfrom 100 km/h on all the brakes and on half of them\n");
    for (int k = 0; k < 7; ++k) {
        const std::string name = carName((CarKind)k);
        Scene s((CarKind)k);
        const float whole = stopFrom(s, 100.0f);
        s.away();
        s.mech.breakLink(s.car, MechLink::BrakeHose, 0);
        const float half = stopFrom(s, 100.0f);
        const float turned = std::fabs(std::atan2(s.car.car.forward().x, s.car.car.forward().z)) / DEG2RAD;
        check(whole < 70.0f, name + ": all of them, m", whole);
        check(half > 1.2f * whole && half < 168.0f, name + ": a front hose torn off, m", half);
        std::printf("        it ended up turned %.0f degrees\n", turned);
        check(s.count(CrashEventType::BrakeLeak, 0) == 1, name + ": said once", s.count(CrashEventType::BrakeLeak));
    }
}

static float reach(Scene& s, float seconds, float* revs = nullptr) {
    const Vec3 from = s.car.car.position();
    for (int i = 0; i < (int)(seconds / kDt); ++i) {
        CarInput in;
        autoShift(s.car.car, in);
        in.throttle = 0.5f;
        s.step(in);
        if (revs) *revs = std::max(*revs, s.car.car.out().engineRpm);
    }
    return length(s.car.car.position() - from);
}

static void testDriveline() {
    std::printf("\nbroken shafts\n");
    auto with = [](CarKind kind, int wheel, bool prop, bool box, float* revs) {
        Scene s(kind);
        if (wheel >= 0) s.mech.breakLink(s.car, MechLink::HalfShaft, wheel);
        if (prop) s.mech.breakPropshaft(s.car);
        if (box) s.mech.breakPart(s.car, MechPart::Gearbox);
        return reach(s, 8.0f, revs);
    };
    float revs = 0.0f, none = 0.0f;
    const float whole = with(CarKind::Hatchback, -1, false, false, &none);
    check(whole > 60.0f, "a hatch, whole: m in 8 s", whole);
    float went = with(CarKind::Hatchback, 0, false, false, &revs);
    check(went < 0.1f * whole, "... its left half shaft broken: the open differential gives it all away, m", went);
    check(revs > 4000.0f, "... and the engine runs up, rpm", revs);
    revs = 0.0f;
    went = with(CarKind::Muscle, -1, true, false, &revs);
    check(went < 1.0f && revs > 4000.0f, "rear drive, no propshaft: it stands and revs, m", went);
    const float rally = with(CarKind::Rally, -1, false, false, &none);
    went = with(CarKind::Rally, -1, true, false, &none);
    std::printf("        all wheel drive: %.1f m whole, %.1f m without its propshaft\n", rally, went);
    check(went < rally, "all wheel drive, no propshaft: less, m", went);
    went = with(CarKind::Sports, -1, false, true, &none);
    check(went < 1.0f, "a smashed gearbox: nothing, m", went);
}

static void testSteering() {
    std::printf("\ntie rods, a hatch at 40 km/h with the wheel held over\n");
    auto yaw = [](bool left, bool right) {
        Scene s(CarKind::Hatchback);
        s.car.car.setEsc(false);                  // it steers with the brakes, and well
        drive(s, 40.0f, 12.0f, [] { return false; });
        if (left) s.mech.breakLink(s.car, MechLink::TieRod, 0);
        if (right) s.mech.breakLink(s.car, MechLink::TieRod, 1);
        Driver d;
        d.kmh = 40.0f;
        float sum = 0.0f;
        for (int i = 0; i < 480; ++i) {
            CarInput in = d.at(s.car.car);
            in.steer = 0.25f;
            s.step(in);
            if (i >= 240) sum += s.car.car.angularVel().y / 240.0f;
        }
        return sum / DEG2RAD;
    };
    const float both = yaw(false, false), one = yaw(true, false), none = yaw(true, true);
    check(both > 5.0f, "whole: degrees a second", both);
    check(one > 0.05f * both && one < 0.9f * both, "the left one off: it still turns, but less", one);
    check(std::fabs(none) < 0.05f * both, "both off: it goes straight on", none);

    // Straight on only as long as nothing pushes it. A road falls 2% to its
    // edge; the front wheels follow and hold nothing, so the car goes down it
    // as a ball would: a lane (3.65 m) in sqrt(2 d / (g 0.02)) = 6.1 s.
    std::printf("\na road that falls 2%% to the side, 60 km/h, the driver steering for his lane\n");
    auto lane = [](CarKind k, bool off, bool esc, float& left) {
        Vehicle v;
        v.init(k);
        v.setEsc(esc);
        v.setGroundHeightFn([](void*, float x, float) { return -0.02f * x; }, nullptr);
        v.place(Vec3(), 0.0f);
        Driver d;
        d.kmh = 60.0f; d.x = 0.0f;
        for (int i = 0; i < 240 * 15; ++i) v.update(kDt, d.at(v));
        ChassisFaults f = v.faults();
        if (off) { f.tieRod[0] = f.tieRod[1] = true; f.brakeLine[0] = f.brakeLine[1] = 0.0f; }
        v.setFaults(f);
        left = 99.0f;
        d.off = 0.0f;
        for (int i = 0; i < 240 * 15; ++i) {
            v.update(kDt, d.at(v));
            if (left > 90.0f && d.off > 3.65f) left = (float)i * kDt;
        }
        return d.off;
    };
    for (CarKind k : { CarKind::Sports, CarKind::Hatchback }) {
        const std::string n = carName(k);
        float left;
        check(lane(k, false, false, left) < 0.2f, n + " whole: keeps to it within, m", lane(k, false, false, left));
        lane(k, true, false, left);
        check(std::fabs(left / 6.1f - 1.0f) < 0.20f, n + ", rods and front brakes off, no ESC: a lane off after, s (6.1)", left);
        const float held = lane(k, true, true, left);
        std::printf("  ..    %s, the same with ESC, which steers with the brakes it has left: off by %.2f m in 15 s\n", n.c_str(), held);
    }
}

static void testElectrics() {
    std::printf("\nbattery, belt, tank\n");
    Scene s(CarKind::Hatchback);
    auto& e = s.car.car.pt().engine();
    s.mech.breakPart(s.car, MechPart::Battery);
    drive(s, 50.0f, 20.0f, [] { return false; });
    check(e.running(), "a dead battery: a running engine runs on, rpm", e.rpm());
    CarInput off;
    off.ignition = false;
    off.brake = 1.0f;
    for (int i = 0; i < 240 * 8; ++i) s.step(off);
    CarInput key;
    key.gearRequest = 0;
    for (int i = 0; i < 240 * 5; ++i) { key.starter = i == 0; s.step(key); }
    check(!e.running(), "... but once stopped it does not start", e.rpm());

    Scene b(CarKind::Hatchback);
    b.mech.breakPart(b.car, MechPart::Belt);
    drive(b, 50.0f, 20.0f, [] { return false; });
    check(b.car.car.pt().engine().running(), "a belt off: it runs from the battery", b.car.car.out().engineRpm);
    b.mech.breakPart(b.car, MechPart::Battery);
    const float t = drive(b, 50.0f, 120.0f, [&] { return b.count(CrashEventType::EngineStalled) > 0; });
    check(t < 120.0f && b.count(CrashEventType::EngineStalled) == 1, "... and with no battery either it stops with the car, s", t);

    Scene f(CarKind::Hatchback);
    f.mech.breakPart(f.car, MechPart::FuelTank);
    const float dry = drive(f, 60.0f, 3600.0f, [&] { return f.count(CrashEventType::EngineStalled) > 0; });
    check(f.mech.fuel() == 0.0f && dry > 60.0f && dry < 3600.0f, "a tank with a seam open runs dry and the engine stops, s", dry);
    check(!f.car.car.pt().engine().seized() && f.count(CrashEventType::EngineDead) == 0, "... which does it no harm", 0);

    Scene v(CarKind::EV);
    drive(v, 50.0f, 15.0f, [] { return false; });
    v.mech.breakPart(v.car, MechPart::Battery);
    drive(v, 50.0f, 90.0f, [&] { return v.car.car.speedKmh() < 2.0f; });
    check(v.car.car.speedKmh() < 2.0f && v.count(CrashEventType::EngineDead) == 1, "an electric car whose pack has cut off rolls out, km/h", v.car.car.speedKmh());
}

// ============================== the same again ===============================
static bool same(const Vehicle& a, const Vehicle& b) {
    const Vec3 dp = a.position() - b.position(), dv = a.velocity() - b.velocity();
    return lengthSq(dp) == 0.0f && lengthSq(dv) == 0.0f && a.out().engineRpm == b.out().engineRpm &&
           a.pt().engine().coolantC() == b.pt().engine().coolantC();
}

static void testKeeping() {
    std::printf("\nundamaged, mended, saved\n");
    int bare = 0, mended = 0, crashed = 0, saved = 0, eventsAfter = 0, twice = 0;
    for (int k = 0; k < 7; ++k) {
        const CarKind kind = (CarKind)k;
        CarInput in;
        auto play = [&](Scene& a, Scene& b, int steps) {
            for (int i = 0; i < steps; ++i) {
                in = CarInput();
                autoShift(a.car.car, in);
                in.throttle = i < steps * 2 / 3 ? 0.8f : 0.0f;
                in.steer = 0.2f * std::sin((float)i * 0.01f);
                in.brake = i > steps * 5 / 6 ? 0.7f : 0.0f;
                a.step(in);
                b.step(in);
            }
            return same(a.car.car, b.car.car);
        };
        {
            Scene a(kind), b(kind, false);
            bare += play(a, b, 240 * 12);
        }
        {
            Scene a(kind), b(kind);
            a.crash(60.0f);
            a.away();
            a.car.repair();
            b.car.repair();
            a.log.clear();
            mended += play(a, b, 240 * 12);
            crashed += whatBroke(a.mech) == "nothing";
            a.away();
            a.log.clear();
            a.crash(60.0f);                              // and it breaks again as it did
            crashed += a.count(CrashEventType::RadiatorLeak) == 1;
        }
        {
            // Saved with the water still running out, into another car.
            Scene a(kind), b(kind);
            a.crash(60.0f);
            std::vector<float> file, again;
            a.car.save(file);
            const bool ok = b.car.load(file.data(), (int)file.size());
            b.car.save(again);
            bool equal = ok && file.size() == again.size() && whatBroke(a.mech) == whatBroke(b.mech);
            a.log.clear();
            b.log.clear();
            for (int i = 0; i < 240 * 20; ++i) { a.step(); b.step(); }
            equal = equal && a.mech.coolant() == b.mech.coolant() && a.mech.oil() == b.mech.oil() && a.mech.fuel() == b.mech.fuel() &&
                    std::fabs(a.car.car.pt().engine().coolantC() - b.car.car.pt().engine().coolantC()) < 1.0f;
            saved += equal;
            eventsAfter += std::abs(a.mechEvents() - b.mechEvents());
            // And nothing is said a second time when it is hit again.
            Scene c(kind);
            c.crash(60.0f);
            const int first = c.count(CrashEventType::RadiatorLeak) + c.count(CrashEventType::BeltBroken) + c.count(CrashEventType::OilLeak);
            c.crash(40.0f);
            twice += c.count(CrashEventType::RadiatorLeak) == 1 && c.count(CrashEventType::BeltBroken) <= 1 && c.count(CrashEventType::OilLeak) <= 1 && first >= 1;
        }
    }
    check(bare == 7, "a whole car drives to the last bit as one without CarMech, of 7", bare);
    check(mended == 7, "a mended one as one that was never hit, of 7", mended);
    check(crashed == 14, "... and is whole, and breaks again, of 14", crashed);
    check(saved == 7, "a saved wreck goes on losing what it was losing, of 7", saved);
    check(eventsAfter == 0, "... and says no more than the first did, events apart", eventsAfter);
    check(twice == 7, "hit twice, everything is said once, of 7", twice);
    Scene a(CarKind::Hatchback), b(CarKind::EV);
    std::vector<float> file;
    a.car.save(file);
    check(!b.car.load(file.data(), (int)file.size()), "another car's numbers are refused", 0);
}

// ================================= air =======================================
struct AirTruck {
    Vehicle car;
    AirBrakes air;
    float worked = 0.0f;
    explicit AirTruck(const VehicleDef& d) {
        car.init(d);
        car.place(Vec3(), 0.0f);
        air.init(car);
    }
    void step(const CarInput& in) {
        air.update(kDt, car, in.brake);
        ChassisFaults f;
        air.apply(f);
        car.setFaults(f);
        car.update(kDt, in);
    }
    void go(float kmh) {
        for (int i = 0; i < 240 * 90 && car.speedKmh() < kmh; ++i) { CarInput in; autoShift(car, in); in.throttle = 1.0f; step(in); }
    }
    // Mean deceleration to a stop, m/s^2.
    float stop(const CarInput& in) {
        const float v = car.speedKmh() / 3.6f;
        const Vec3 from = car.position();
        for (int i = 0; i < 240 * 60 && car.speedKmh() > 0.5f; ++i) step(in);
        return 0.5f * v * v / std::max(length(car.position() - from), 0.01f);
    }
};

static void testAir() {
    std::printf("\na truck's air\n");
    std::vector<VehicleDef> defs = { vehicleDef("box_truck"), vehdefs::rigid3(), vehdefs::tractor42() };
    for (VehicleDef& d : defs) {
        d.hasPowertrain = true;
        const std::string name = d.name;
        {
            // Empty, engine at its rated speed: 85 to 100 psi in 25 s.
            AirTruck t(d);
            check(t.air.springs() == 0.0f && !t.air.warning(), name + ", tanks full: nothing is on, bar", t.air.pressure(AirBrakes::Park));
            t.air.setPressure(0.0f);
            check(t.air.springs() == 1.0f && t.air.warning(), name + ", tanks empty: the springs are on and the lamp too", t.air.springs());
            float from = -1.0f, took = 0.0f, all = 0.0f;
            const float red = t.car.pt().spec().engine.redlineRpm;
            float turn = 0.0f;
            int n = 0;
            for (int i = 0; i < 240 * 1200 && t.air.pressure(AirBrakes::Front) < 8.4f; ++i) {
                CarInput in;
                in.gearRequest = 0;
                in.throttle = 1.0f;
                t.step(in);
                all += kDt;
                const float p = t.air.pressure(AirBrakes::Front);
                if (p >= 5.86f && from < 0.0f) from = all;
                if (from >= 0.0f && p < 6.895f) { took = all - from; turn += t.car.out().engineRpm / red; ++n; }
            }
            check(took <= 25.0f / (turn / (float)std::max(n, 1)) + 1.0f && took > 5.0f, name + ": 85 to 100 psi in no more than 25 s of rated speed, s", took);
            check(all < 540.0f, name + ": from empty to full, s", all);
        }
        {
            // Eight pushes with the engine off, and the ninth still stops it.
            AirTruck t(d);
            t.go(50.0f);
            CarInput in;
            in.ignition = false;
            in.gearRequest = 0;
            for (int i = 0; i < 8; ++i) {
                in.brake = 1.0f;
                for (int j = 0; j < 12; ++j) t.step(in);
                in.brake = 0.0f;
                for (int j = 0; j < 12; ++j) t.step(in);
            }
            const float left = t.air.pressure(AirBrakes::Rear);
            AirTruck u(d);
            u.go(50.0f);
            u.air.setPressure(left);
            CarInput b;
            b.brake = 1.0f;
            b.ignition = false;
            b.gearRequest = 0;
            const float a = u.stop(b);
            check(left > 3.5f && left < 6.0f, name + ": after eight full pushes, bar", left);
            check(a > 2.2f, name + ": the ninth stops it as the emergency brake must, m/s^2", a);
        }
        {
            // A hose at the front: that wheel is lost, and in a few stops its axle.
            AirTruck t(d);
            t.air.tearHose(0);
            t.go(50.0f);
            CarInput b;
            b.brake = 1.0f;
            b.gearRequest = 0;
            const float a = t.stop(b);
            check(a > 2.2f && t.air.springs() == 0.0f, name + ", a front hose torn: the rear still stops it, m/s^2", a);
            // At the back it holds the springs off too: they come on.
            AirTruck r(d);
            r.go(50.0f);
            r.air.tearHose(2);
            float when = 0.0f;
            CarInput roll;
            roll.gearRequest = 0;
            while (when < 60.0f && r.air.springs() < 1.0f) { r.step(roll); when += kDt; }
            check(when < 20.0f, name + ", a rear one torn: the springs are on in, s", when);
            const float drag = r.stop(roll);
            check(r.car.speedKmh() < 1.0f, name + ": ... and it stops with nobody braking, m/s^2", drag);
            const Vec3 at = r.car.position();
            // The drivers' tug test: a gentle pull in a low gear. (All of the
            // engine in first drags a truck over its own springs.)
            float crept[2];
            for (int full = 0; full < 2; ++full) {
                CarInput push;
                push.throttle = full ? 1.0f : 0.2f;
                push.gearRequest = 1;
                const Vec3 was = full ? r.car.position() : at;
                for (int i = 0; i < 240 * 10; ++i) { r.step(push); push.gearRequest = kGearKeep; }
                crept[full] = length(r.car.position() - was);
            }
            check(crept[0] < 0.05f, name + ": ... and holds against a tug in first, m in 10 s", crept[0]);
            std::printf("        with all of the engine: %.2f m in 10 s\n", crept[1]);
        }
        {
            // The tanks themselves: nothing left to push with, and the springs do it.
            AirTruck t(d);
            t.go(50.0f);
            for (int c = 0; c < AirBrakes::Circuits; ++c) t.air.holeTank((AirBrakes::Circuit)c, 150.0f);
            CarInput b;
            b.brake = 1.0f;
            b.gearRequest = 0;
            for (int i = 0; i < 240 * 10; ++i) t.step(b);
            check(t.car.speedKmh() < 0.5f && t.air.springs() == 1.0f, name + ", its tanks holed: it stops on its springs, km/h", t.car.speedKmh());
        }
        {
            // The lamp comes before the springs are on.
            AirTruck t(d);
            float lamp = 0.0f, on = 0.0f;
            for (float p = 8.5f; p > 0.0f; p -= 0.01f) {
                t.air.setPressure(p);
                if (lamp == 0.0f && t.air.warning()) lamp = p;
                if (on == 0.0f && t.air.springs() >= 1.0f) on = p;
            }
            check(lamp >= 4.10f && lamp < 5.0f, name + ": the lamp, bar (60 psi is 4.14)", lamp);
            check(on >= 1.38f && on <= 3.11f && on < lamp, name + ": the springs fully on, bar (45 to 20 psi)", on);
        }
    }
}

// ================================ the cost ===================================
// The same system on a truck's own lattice. Its radiator stands in its nose and
// its engine right behind it, so a wall at 60 empties it like a car; the bus has
// both at the back and a wall in front is none of their business.
static void testTrucks() {
    std::printf("\ntrucks and a bus into a wall\n");
    for (const char* name : { "box_truck", "tipper", "tractor", "bus" }) {
        const std::string n = name;
        const VehicleDef d = vehicleDef(n);
        const bool bus = n == "bus";
        auto wheels = [](const Scene& s) {
            int k = 0;
            for (int i = 0; i < s.car.lat.wheels; ++i) k += !s.car.wheel(i).lost;
            return k;
        };
        auto goes = [](Scene& s) {
            s.away();
            const Vec3 from = s.car.car.position();
            drive(s, 50.0f, 60.0f, [] { return false; });
            return length(s.car.car.position() - from);
        };
        float whole = 0.0f;
        for (float kmh : { 30.0f, 60.0f }) {
            Scene s(d);
            if (!s.ok) { check(false, n + ": it has a lattice", 0.0); break; }
            if (whole == 0.0f) { Scene fresh(d); whole = goes(fresh); }
            s.crash(kmh);
            const std::string at = n + " at " + std::to_string((int)kmh);
            std::printf("  -- %s, %.0f km/h: %s\n", name, kmh, whatBroke(s.mech).c_str());
            check(wheels(s) == s.car.lat.wheels, at + ": every wheel is on, of " + std::to_string(s.car.lat.wheels), wheels(s));
            check(s.mech.air()->springs() == 0.0f, at + ": the air holds, bar", s.mech.air()->pressure(AirBrakes::Park));
            if (kmh < 45.0f || bus) {
                check(s.mechEvents() == 0, at + ": nothing mechanical broke, events", s.mechEvents());
                const float went = goes(s);
                check(went > 0.95f * whole, at + ": drives on, m in 60 s against " + std::to_string((int)whole) + " whole", went);
            } else {
                check(s.mech.broken(MechPart::Radiator) && s.count(CrashEventType::RadiatorLeak) == 1, at + ": the radiator leaks, said once", s.mech.leaking(MechPart::Radiator));
                s.away();
                const float t = drive(s, 50.0f, 3600.0f, [&] { return s.count(CrashEventType::EngineDead) > 0; });
                check(t < 3600.0f && s.count(CrashEventType::EngineDead) == 1, at + ": the engine is finished within the hour, s", t);
            }
        }
        if (!bus) continue;
        Scene s(d);
        s.crash(50.0f, true);
        std::printf("  -- %s, backwards 50 km/h: %s\n", name, whatBroke(s.mech).c_str());
        check(s.mech.strain(MechPart::Engine) > 0.5f, "bus backwards: its engine takes it, strain", s.mech.strain(MechPart::Engine));
        check(!s.mech.broken(MechPart::Battery), "bus backwards: its battery amidships does not know, strain", s.mech.strain(MechPart::Battery));
    }
}

static void testCost() {
    std::printf("\nwhat it costs\n");
    Scene s(CarKind::Hatchback);
    s.crash(60.0f);
    using clock = std::chrono::steady_clock;
    const bool slept = !s.car.latticeAwake();
    double asleep = 1.0e9, awake = 1.0e9;
    for (int round = 0; round < 20; ++round) {
        auto t0 = clock::now();
        for (int i = 0; i < 500; ++i) { s.mech.beforeStep(s.car, kDt); s.mech.afterStep(s.car, kDt); }
        asleep = std::min(asleep, std::chrono::duration<double, std::micro>(clock::now() - t0).count() / 500.0);
    }
    s.car.wakeNow();
    s.step();
    for (int round = 0; round < 20; ++round) {
        auto t0 = clock::now();
        for (int i = 0; i < 500; ++i) { s.mech.beforeStep(s.car, kDt); s.mech.afterStep(s.car, kDt); }
        awake = std::min(awake, std::chrono::duration<double, std::micro>(clock::now() - t0).count() / 500.0);
    }
    check(slept && asleep < 1.0, "asleep, us a step", asleep);
    check(awake < 40.0, "awake, us a step (0.04 ms of the car's)", awake);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("veh_mech\n");
    testCrashes();
    testEngine();
    testBrakes();
    testDriveline();
    testSteering();
    testElectrics();
    testKeeping();
    testAir();
    testTrucks();
    testCost();
    std::printf("\n%d failure(s)\n", g_fail);
    return g_fail ? 1 : 0;
}
