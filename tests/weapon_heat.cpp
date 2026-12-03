// =============================================================================
//  weapon_heat.cpp - does the barrel remember it has been firing?
//
//  Bloom closes the moment you stop. Heat does not: a mag dump leaves the
//  chamber hot, the cone a little loose, and a round sitting in there can go
//  off on its own. None of that existed - every shot was as cold as the first.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\weapon_heat.cpp
//        src\weapon\Weapon.cpp src\weapon\WeaponSystem.cpp src\weapon\WeaponSpecs.cpp
//        src\weapon\Ballistics.cpp
//        /Fobuild\tobj\ /Fe:build\weapon_heat.exe
// =============================================================================
#include <cstdio>
#include "../src/weapon/Weapon.h"
#include "../src/weapon/WeaponSystem.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static ShooterState makeShooter() {
    ShooterState s;
    s.entity = 0;
    s.eyePos = Vec3(0, 1.65f, 0);
    s.aimDir = Vec3(0, 0, 1);
    return s;
}

static void settleEquip(Weapon& w, WeaponSystem& sys, const ShooterState& sh, float dt) {
    for (int i = 0; i < 90; ++i) w.update(dt, sh, sys);
}

static int drainFire(WeaponSystem& sys) {
    int n = 0;
    for (const WeaponEvent& e : sys.events())
        if (e.type == WeaponEventType::Fire) ++n;
    sys.clearEvents();
    return n;
}

static WeaponSpec hotRifle() {
    WeaponSpec s = makeAssaultRifle();
    s.heat.perShot   = 0.12f;
    s.heat.cool      = 0.08f;
    s.heat.spreadAdd = 0.008f;
    s.heat.cookoff   = 0.55f;
    s.heat.cookoffHz = 8.0f;
    s.heat.jam       = 2.0f;
    s.magSize        = 40;
    s.startReserve   = 80;
    return s;
}

int main() {
    TestWorld world;
    WeaponSystem sys;
    sys.init(&world, 11u);
    const float dt = 1.0f / 120.0f;
    const ShooterState sh = makeShooter();

    // ----------------------------------------------------------- heats up --
    {
        std::printf("[a mag dump heats the barrel]\n");
        const WeaponSpec spec = hotRifle();
        Weapon w;
        w.init(&spec, 0, 3u);
        w.equip();
        settleEquip(w, sys, sh, dt);
        check(w.heat() < 0.02f, "cold on the first shot", w.heat());

        w.setTrigger(true);
        for (int i = 0; i < 240; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        w.setTrigger(false);
        const int shots = drainFire(sys);
        check(shots >= 18, "dumped a burst, rounds", (double)shots);
        check(w.heat() > 0.55f, "and the barrel is hot", w.heat());
        check(w.spreadAngle() > spec.spread.base + 0.002f,
              "hot metal opens the cone past bloom's floor", w.spreadAngle());
    }

    // ----------------------------------------------------------- cools off --
    {
        std::printf("[and then it cools]\n");
        WeaponSpec spec = hotRifle();
        spec.heat.cookoff = 2.0f;     // this test is about cooling, not cook-off
        spec.heat.cookoffHz = 0.0f;
        spec.heat.cool = 0.55f;
        Weapon w;
        w.init(&spec, 0, 5u);
        w.equip();
        settleEquip(w, sys, sh, dt);
        w.setTrigger(true);
        for (int i = 0; i < 200; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        w.setTrigger(false);
        sys.clearEvents();
        const float hot = w.heat();
        for (int i = 0; i < 600; ++i) w.update(dt, sh, sys);
        check(w.heat() < hot * 0.45f, "five seconds later it has shed heat", w.heat());
        check(hot > 0.4f, "it really was hot to start with", hot);
    }

    // ----------------------------------------------------------- cook-off --
    {
        std::printf("[a chambered round can cook off]\n");
        WeaponSpec spec = hotRifle();
        spec.heat.cookoff = 0.20f;
        spec.heat.cookoffHz = 20.0f;
        spec.heat.cool = 0.02f;
        Weapon w;
        w.init(&spec, 0, 9u);
        w.equip();
        settleEquip(w, sys, sh, dt);
        w.setTrigger(true);
        for (int i = 0; i < 180; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        w.setTrigger(false);
        sys.clearEvents();

        int cooked = 0;
        for (int i = 0; i < 240; ++i) {
            w.update(dt, sh, sys);
            sys.update(dt);
            if (w.cookedOff()) ++cooked;
        }
        check(cooked >= 1, "at least one round went off by itself", (double)cooked);
        check(drainFire(sys) >= 1, "and the system saw those shots", 1.0);
    }

    // ----------------------------------------------------------- jam --------
    {
        std::printf("[glowing metal can seize the action]\n");
        WeaponSpec spec = hotRifle();
        spec.heat.jam = 0.35f;
        spec.heat.perShot = 0.20f;
        Weapon w;
        w.init(&spec, 0, 13u);
        w.equip();
        settleEquip(w, sys, sh, dt);
        w.setTrigger(true);
        for (int i = 0; i < 300; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        w.setTrigger(false);
        check(w.jammed() || w.heat() > 0.9f, "either seized or the barrel is white",
              w.jammed() ? 1.0 : w.heat());

        if (w.jammed()) {
            check(!w.canFire(), "a seized action will not fire", w.canFire() ? 1.0 : 0.0);
            w.requestReload();
            for (int i = 0; i < 400; ++i) w.update(dt, sh, sys);
            check(!w.jammed(), "working the action clears it", w.jammed() ? 1.0 : 0.0);
        }
    }

    // ----------------------------------------------------------- stock gun --
    {
        std::printf("[a stock rifle still behaves for a short burst]\n");
        const WeaponSpec rifle = makeAssaultRifle();
        Weapon w;
        w.init(&rifle, 0, 17u);
        w.equip();
        settleEquip(w, sys, sh, dt);
        sys.clearEvents();
        w.setTrigger(true);
        for (int i = 0; i < 120; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        w.setTrigger(false);
        const int shots = drainFire(sys);
        const float expect = rifle.rpm / 60.0f;
        check(shots >= (int)(expect - 1.6f) && shots <= (int)(expect + 1.6f),
              "stock rpm is unchanged by a short burst", (double)shots);
        check(!w.jammed(), "a one-second burst does not seize it", w.jammed() ? 1.0 : 0.0);
        for (int i = 0; i < 240; ++i) w.update(dt, sh, sys);
        check(w.spreadAngle() <= rifle.spread.base * 1.05f,
              "and bloom+heat have both gone after two seconds", w.spreadAngle());
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
