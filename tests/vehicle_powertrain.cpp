// =============================================================================
//  vehicle_powertrain.cpp - does the motor and the box behave like a driveline?
//
//  Chassis tests already cover four contact patches. This file is the other
//  half: idle that does not die on a dip, a clutch that opens before it stalls
//  the crank, an automatic that puts itself in Drive, a turbo that can hold
//  boost off the throttle, and an EV that actually slows down when you lift.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_powertrain.cpp
//        src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /Fobuild\tobj\ /Fe:build\vehicle_powertrain.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/vehicle/Drivetrain.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.4f\n", what, got);
}

static void tick(Engine& e, float seconds, float dt, float throttle, float load) {
    const int n = (int)(seconds / dt);
    for (int i = 0; i < n; ++i) e.update(dt, throttle, load);
}

// ----------------------------------------------------------------------------
static void testIdleHolds() {
    std::printf("\n-- idle ------------------------------------------------------\n");
    Engine e;
    e.init(EngineKind::InlineFour, true);
    tick(e, 2.5f, 1.0f / 120.0f, 0.0f, 0.0f);
    check(e.running(), "still running after two seconds at idle", e.rpm());
    check(std::fabs(e.rpm() - e.spec().idleRpm) < 90.0f, "governor holds idle", e.rpm());
}

static void testStallHysteresis() {
    std::printf("\n-- stall hysteresis ------------------------------------------\n");
    Engine e;
    e.init(EngineKind::InlineFour, true);
    tick(e, 0.6f, 1.0f / 120.0f, 0.0f, 0.0f);

    // A 40 ms dip under stallRpm used to kill the motor in one integrate()
    // call. A real idle can bounce through that line and live.
    e.setSpeed(1.0f / 120.0f, rpmToRad(e.spec().stallRpm * 0.7f));
    e.prepare(1.0f / 120.0f, 0.0f);
    e.integrate(1.0f / 120.0f, 0.0f);
    check(e.running(), "one frame under stallRpm is not a stall", e.rpm());

    // Hold it there and it must die.
    for (int i = 0; i < 40; ++i) {
        e.setSpeed(1.0f / 120.0f, rpmToRad(e.spec().stallRpm * 0.5f));
        e.prepare(1.0f / 120.0f, 0.0f);
        e.integrate(1.0f / 120.0f, 80.0f);
    }
    check(!e.running(), "held under stallRpm it does die", e.rpm());
}

static void testAutoClutchDoesNotStall() {
    std::printf("\n-- auto clutch at rest ---------------------------------------\n");
    TestCar car;
    car.init(CarKind::Hatchback);
    DriveInput in;
    in.throttle = 0.0f;
    in.gearRequest = 1;
    in.autoClutch = true;
    in.ignition = true;
    car.update(1.0f / 120.0f, in, 1.0f, 1.0f);
    in.gearRequest = kGearKeep;
    for (int i = 0; i < (int)(4.0f * 120.0f); ++i)
        car.update(1.0f / 120.0f, in, 1.0f, 1.0f);

    check(car.pt().engine().running(), "braking to a stop in gear does not stall",
          car.pt().engine().rpm());
    check(car.pt().engine().rpm() > car.pt().engine().spec().stallRpm + 80.0f,
          "crank stays above stall on the idle governor", car.pt().engine().rpm());
    check(std::fabs(car.speed()) < 0.35f, "and the car is actually stopped", car.speed());
}

static void testAutomaticSelectsDrive() {
    std::printf("\n-- automatic from N ------------------------------------------\n");
    TestCar car;
    car.init(CarKind::HotHatch);
    check(car.pt().gear() == 0, "DSG wakes in neutral", (double)car.pt().gear());

    DriveInput in;
    in.throttle = 0.55f;
    in.autoClutch = true;
    in.ignition = true;
    for (int i = 0; i < (int)(1.2f * 120.0f); ++i)
        car.update(1.0f / 120.0f, in, 0.0f, 1.0f);

    check(car.pt().gear() >= 1, "pedal down takes it out of N by itself",
          (double)car.pt().gear());
    check(car.speedKmh() > 8.0f, "and the car actually moves", car.speedKmh());
}

static void holdWot(Engine& e, float rpm, float seconds, float pedal) {
    const float dt = 1.0f / 120.0f;
    const float w = rpmToRad(rpm);
    const int n = (int)(seconds / dt);
    for (int i = 0; i < n; ++i) {
        e.prepare(dt, pedal);
        e.setSpeed(dt, w);
    }
}

static void testAntiLagHoldsBoost() {
    std::printf("\n-- anti-lag --------------------------------------------------\n");
    Engine street, rally;
    street.init(EngineKind::HotHatch, true);
    EngineSpec rs = engineSpec(EngineKind::HotHatch);
    rs.antiLag = 1.0f;
    rally.init(rs, true);

    // Hold both in the midrange so the limiter cannot dump the turbo.
    holdWot(street, 4200.0f, 1.6f, 1.0f);
    holdWot(rally,  4200.0f, 1.6f, 1.0f);
    const float streetUp = street.boostBar();
    const float rallyUp  = rally.boostBar();
    check(streetUp > 0.45f, "street turbo made boost on the pedal", streetUp);
    check(rallyUp  > 0.45f, "rally turbo made boost on the pedal", rallyUp);

    holdWot(street, 4200.0f, 0.35f, 0.0f);
    holdWot(rally,  4200.0f, 0.35f, 0.0f);
    check(rally.boostBar() > street.boostBar() + 0.12f,
          "anti-lag still has pressure after a lift",
          rally.boostBar() - street.boostBar());
    check(carSpec(CarKind::Rally).engine.antiLag > 0.5f,
          "the rally map actually turns anti-lag on",
          carSpec(CarKind::Rally).engine.antiLag);
}

static void testEvRegen() {
    std::printf("\n-- EV regen --------------------------------------------------\n");
    TestCar ev;
    ev.init(CarKind::EV);
    DriveInput in;
    in.throttle = 1.0f;
    in.gearRequest = 1;
    in.ignition = true;
    for (int i = 0; i < (int)(4.0f * 120.0f); ++i)
        ev.update(1.0f / 120.0f, in, 0.0f, 1.0f);
    const float v0 = ev.speed();
    check(v0 > 12.0f, "EV built some speed", v0);

    // Lift. Regen should pull harder than a coasting petrol car of the same
    // drag - we just ask the motor for a closed-throttle negative torque.
    in.throttle = 0.0f;
    in.gearRequest = kGearKeep;
    Engine& motor = ev.pt().engine();
    float minT = 0.0f;
    for (int i = 0; i < (int)(1.2f * 120.0f); ++i) {
        ev.update(1.0f / 120.0f, in, 0.0f, 1.0f);
        minT = std::min(minT, motor.crankTorque());
    }
    check(minT < -20.0f, "closed throttle makes negative motor torque", minT);
    check(ev.speed() < v0 - 1.2f, "and the car actually slows", v0 - ev.speed());
}

static void testOverheatFadesTorque() {
    std::printf("\n-- thermal fade ----------------------------------------------\n");
    Engine e;
    e.init(EngineKind::InlineFour, true);
    // Pin the crank in the midrange so a 160 Nm load cannot stall it on the
    // first frames (throttle lag, idle torque). Then WOT soaks the radiator.
    holdWot(e, 4800.0f, 28.0f, 1.0f);
    check(e.coolantC() > e.spec().coolantRunC + 4.0f,
          "sustained load walks coolant past the thermostat", e.coolantC());
    const float hot = e.wotTorque(e.spec().peakTorqueRpm);
    Engine warm;
    warm.init(EngineKind::InlineFour, true);
    holdWot(warm, 2000.0f, 0.6f, 0.15f);
    const float ok = warm.wotTorque(warm.spec().peakTorqueRpm);
    check(hot < ok * 0.97f, "hot motor makes less WOT torque than a warm one",
          hot / std::max(ok, 1.0f));
}

// The order of firing: every engine's cycle is two turns, and what is known of
// each one's sound is there to be heard.
static void testFiring() {
    std::printf("[firing] who fires when\n");
    int wrong = 0;
    for (int k = 0; k < (int)EngineKind::Count; ++k) {
        const EngineFiring f = engineFiring(engineSpec((EngineKind)k));
        for (int i = 0; i < f.count; ++i) wrong += f.at[i] < 0.0f || f.at[i] >= 720.0f || (i && f.at[i] <= f.at[i - 1]);
    }
    check(wrong == 0, "every cycle in order, inside two turns", wrong);
    check(std::fabs(firingHz(engineSpec(EngineKind::InlineFour), 3000.0f) - 100.0f) < 1.0e-3f, "a four at 3000, Hz", firingHz(engineSpec(EngineKind::InlineFour), 3000.0f));
    check(std::fabs(firingHz(engineSpec(EngineKind::V8Muscle), 3000.0f) - 200.0f) < 1.0e-3f, "a V8 at 3000, Hz", firingHz(engineSpec(EngineKind::V8Muscle), 3000.0f));
    check(engineFiring(engineSpec(EngineKind::Electric)).count == 0, "an electric one does not fire", 0);
    const EngineFiring v8 = engineFiring(engineSpec(EngineKind::V8Muscle));
    int left = 0, twice = 0;
    for (int i = 0; i < 8; ++i) { left += v8.bank[i] == 0; twice += v8.bank[i] == v8.bank[(i + 1) % 8]; }
    check(left == 4 && twice == 2, "a V8's banks: four each, twice in a row on both", twice);
}

// Three motorcycles out of their papers. The figures are of such machines from
// memory, not of any one.
static void testMotorcycles() {
    std::printf("[motorcycle] an engine from its papers\n");
    struct Paper { const char* name; MotorDrive m; float kW[2]; };
    MotorDrive four, twin, single;
    four.litres = 0.6f; four.torque = 64.0f; four.torqueRpm = 9500.0f; four.powerRpm = 11500.0f; four.limiterRpm = 13000.0f;
    four.gears = 6; four.firstGear = 2.75f; four.topGear = 1.0f; four.finalDrive = 5.8f;
    twin.litres = 1.6f; twin.cylinders = 2; twin.layout = EngineLayout::VTwin; twin.torque = 125.0f; twin.torqueRpm = 3200.0f; twin.powerRpm = 5000.0f; twin.limiterRpm = 5600.0f;
    twin.gears = 6; twin.firstGear = 3.3f; twin.topGear = 1.0f; twin.finalDrive = 3.0f;
    single.litres = 0.125f; single.cylinders = 1; single.torque = 11.5f; single.torqueRpm = 6500.0f; single.powerRpm = 8500.0f; single.limiterRpm = 9500.0f;
    single.gears = 5; single.firstGear = 2.8f; single.topGear = 0.9f; single.finalDrive = 9.0f;
    const Paper papers[] = { { "600 four", four, { 55, 95 } }, { "1600 V-twin", twin, { 40, 70 } }, { "125 single", single, { 7, 12 } } };
    for (const Paper& p : papers) {
        Powertrain t;
        t.init(motorPowertrain(p.m));
        const float kW = t.engine().peakOutputKW();
        std::printf("    %s\n", p.name);
        check(kW > p.kW[0] && kW < p.kW[1], "power, kW", kW);
        DriveInput in;
        AxleState still;
        still.inertia = 0.6f;
        for (int i = 0; i < 240 * 5; ++i) t.update(1.0f / 240.0f, in, still);
        const float want = t.spec().engine.idleRpm;
        check(t.engine().running() && std::fabs(t.engine().rpm() - want) < 0.12f * want, "idles in neutral, rpm", t.engine().rpm());
        bool down = true;
        for (int g = 2; g <= t.gearCount(); ++g) down = down && t.totalRatio(g) < t.totalRatio(g - 1);
        check(down && std::fabs(t.totalRatio(1) - p.m.firstGear * p.m.finalDrive) < 1.0e-3f, "each gear longer than the last, the first is", t.totalRatio(1));
    }
}

int main() {
    testIdleHolds();
    testStallHysteresis();
    testAutoClutchDoesNotStall();
    testAutomaticSelectsDrive();
    testAntiLagHoldsBoost();
    testEvRegen();
    testOverheatFadesTorque();
    testFiring();
    testMotorcycles();

    std::printf("\n%s (%d failure%s)\n",
                g_fail ? "FAILED" : "ALL OK", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
