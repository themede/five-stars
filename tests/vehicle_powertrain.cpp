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

int main() {
    testIdleHolds();
    testStallHysteresis();
    testAutoClutchDoesNotStall();
    testAutomaticSelectsDrive();
    testAntiLagHoldsBoost();
    testEvRegen();
    testOverheatFadesTorque();

    std::printf("\n%s (%d failure%s)\n",
                g_fail ? "FAILED" : "ALL OK", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
