// =============================================================================
//  engine.cpp - does the motor behave like a motor?
//
//  Idle, stall grace, the limiter, turbo spool, cold/hot torque, EV regen and
//  deceleration fuel cutoff. The chassis and the gearbox stay out of it: this
//  is the crank alone, the same way TestCar sits under the powertrain.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\engine.cpp
//        src\vehicle\Engine.cpp /Fobuild\tobj\ /Fe:build\engine.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/vehicle/Engine.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-48s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-48s %.4f\n", what, got);
}

static void run(Engine& e, float seconds, float throttle, float load, float dt = 1.0f / 120.0f) {
    const int n = (int)std::ceil(seconds / dt);
    for (int i = 0; i < n; ++i) e.update(dt, throttle, load);
}

int main() {
    // -------------------------------------------------------------- idle ----
    {
        std::printf("[idle holds]\n");
        Engine e;
        e.init(EngineKind::InlineFour, true);
        run(e, 2.5f, 0.0f, 0.0f);
        check(e.running(), "still running after 2.5 s of idle", e.running() ? 1.0 : 0.0);
        check(std::fabs(e.rpm() - e.spec().idleRpm) < 80.0f,
              "rpm near idle, no load", e.rpm());
    }

    // -------------------------------------------------------- stall grace ---
    {
        std::printf("[stallHold]\n");
        Engine brief;
        brief.init(EngineKind::InlineFour, true);
        // A locked-clutch dip: force the crank under stall for less than the
        // grace window. It has to live.
        brief.setSpeed(1.0f / 120.0f, rpmToRad(200.0f));
        brief.update(0.04f, 0.0f, 80.0f);
        check(brief.running(), "survives a 40 ms dip under stallRpm",
              brief.running() ? 1.0 : 0.0);

        Engine held;
        held.init(EngineKind::InlineFour, true);
        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 40; ++i) {
            held.setSpeed(dt, rpmToRad(180.0f));
            held.update(dt, 0.0f, 120.0f);
        }
        check(!held.running(), "dies if held under stallRpm past stallHold",
              held.running() ? 1.0 : 0.0);
    }

    // ----------------------------------------------------------- limiter ----
    {
        std::printf("[limiter]\n");
        Engine e;
        e.init(EngineKind::InlineFour, true);
        e.setSpeed(1.0f / 120.0f, rpmToRad(e.spec().limiterRpm + 80.0f));
        e.prepare(1.0f / 120.0f, 1.0f);
        check(e.fuelCut() || e.audio().limiter, "fuel cuts at the limiter",
              e.fuelCut() ? 1.0 : 0.0);
    }

    // ------------------------------------------------------------- turbo ----
    {
        std::printf("[turbo spool]\n");
        Engine e;
        e.init(EngineKind::HotHatch, true);
        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 160; ++i) {
            e.setSpeed(dt, rpmToRad(4000.0f));
            e.update(dt, 1.0f, 80.0f);
        }
        check(e.boostBar() > 0.45f, "boost builds under load at spool rpm", e.boostBar());
    }

    // -------------------------------------------------------- cold / hot ----
    {
        std::printf("[thermal torque]\n");
        EngineSpec s = engineSpec(EngineKind::InlineFour);
        Engine cold;
        cold.init(s, false);
        Engine warm;
        warm.init(s, true);
        const float tCold = cold.wotTorque(4200.0f);
        const float tWarm = warm.wotTorque(4200.0f);
        check(tCold < tWarm * 0.95f, "stone-cold WOT is below a warm motor", tCold);

        Engine hot;
        hot.init(s, true);
        // Heat soak is ~0.18 C/s at WOT. A 0-100 must not cook the motor;
        // the ignition pull shows up after about half a minute.
        for (int i = 0; i < 2160; ++i) {
            hot.setSpeed(1.0f / 60.0f, rpmToRad(4500.0f));
            hot.update(1.0f / 60.0f, 1.0f, 180.0f);
        }
        check(hot.coolantC() > s.coolantRunC + 4.0f,
              "sustained load walks coolant past the thermostat", hot.coolantC());
        check(hot.wotTorque(4200.0f) < tWarm * 0.98f,
              "overheat pulls torque vs a just-warm motor", hot.wotTorque(4200.0f));
    }

    // ---------------------------------------------------------- EV regen ----
    {
        std::printf("[EV regen]\n");
        Engine e;
        e.init(EngineKind::Electric, true);
        e.setSpeed(1.0f / 120.0f, rpmToRad(3000.0f));
        e.prepare(1.0f / 120.0f, 0.0f);
        check(e.crankTorque() < -20.0f, "closed throttle at speed is regen, Nm",
              e.crankTorque());
        for (int i = 0; i < 30; ++i) e.prepare(1.0f / 120.0f, 1.0f);
        check(e.crankTorque() > 50.0f, "full current still pulls, Nm", e.crankTorque());
        e.setSpeed(1.0f / 120.0f, rpmToRad(20.0f));
        e.prepare(1.0f / 120.0f, 0.0f);
        check(e.crankTorque() > -15.0f, "regen fades near rest so it does not creep back",
              e.crankTorque());
    }

    // --------------------------------------------------------------- DFCO ---
    {
        std::printf("[deceleration fuel cut]\n");
        Engine e;
        e.init(EngineKind::InlineFour, true);
        e.setSpeed(1.0f / 120.0f, rpmToRad(4200.0f));
        // Negative load = the wheels are driving the crank (overrun).
        e.update(1.0f / 60.0f, 0.0f, -80.0f);
        check(e.fuelFlowKgS() < 1.0e-6f, "overrun at 4200 rpm burns no fuel",
              e.fuelFlowKgS());

        Engine idle;
        idle.init(EngineKind::InlineFour, true);
        run(idle, 1.0f, 0.0f, 0.0f);
        check(idle.fuelFlowKgS() > 1.0e-5f, "idle still spends the trickle",
              idle.fuelFlowKgS());

        EngineSpec rally = engineSpec(EngineKind::HotHatch);
        rally.antiLag = 0.7f;
        Engine als;
        als.init(rally, true);
        als.setSpeed(1.0f / 120.0f, rpmToRad(4200.0f));
        als.update(1.0f / 60.0f, 0.0f, -80.0f);
        check(als.fuelFlowKgS() > 1.0e-5f, "anti-lag still dumps fuel on overrun",
              als.fuelFlowKgS());
    }

    // -------------------------------------------------------- cold oil ------
    {
        std::printf("[cold oil]\n");
        EngineSpec s = engineSpec(EngineKind::InlineFour);
        Engine cold;
        cold.init(s, false);
        cold.crank();
        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 90 && !cold.running(); ++i)
            cold.update(dt, 0.15f, 0.0f);
        check(cold.running(), "cold motor catches", cold.running() ? 1.0 : 0.0);

        Engine warm;
        warm.init(s, true);
        // Same plate opening on both: one prepare() leaves the butterfly
        // wherever it was, and a just-cranked motor is not at the same
        // angle as a warm idle.
        for (int i = 0; i < 40; ++i) {
            cold.setSpeed(dt, rpmToRad(2000.0f));
            cold.prepare(dt, 1.0f);
            warm.setSpeed(dt, rpmToRad(2000.0f));
            warm.prepare(dt, 1.0f);
        }
        check(cold.crankTorque() < warm.crankTorque() * 0.94f,
              "cold WOT net torque is below a warm motor, Nm",
              cold.crankTorque());
    }

    // ------------------------------------------------ exhaust turbo ---------
    {
        std::printf("[turbo follows exhaust]\n");
        const float dt = 1.0f / 120.0f;
        auto spool = [&](float throttle) {
            Engine e;
            e.init(EngineKind::HotHatch, true);
            for (int i = 0; i < 160; ++i) {
                e.setSpeed(dt, rpmToRad(4000.0f));
                e.update(dt, throttle, 80.0f);
            }
            return e.boostBar();
        };
        const float wot = spool(1.0f);
        const float part = spool(0.18f);
        check(wot > 0.45f, "WOT at spool rpm still fills the pipes", wot);
        check(part < wot * 0.70f, "a cracked throttle makes less boost",
              part / std::max(wot, 0.01f));
    }

    std::printf("\n%d failed\n", g_fail);
    return g_fail ? 1 : 0;
}
