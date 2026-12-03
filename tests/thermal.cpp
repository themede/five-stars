// =============================================================================
//  thermal.cpp - does a body actually lose heat the way a body does?
//
//  Comfort sliders are easy to fake. The things that cannot be faked:
//
//    * rest in a room holds 37 C
//    * wind cools faster than still air
//    * cold water cools much faster than cold air
//    * a coat holds heat that a T-shirt loses
//    * rain plus wind is worse than wind alone
//    * a sprint raises the core
//    * noon sun raises it, shade does not
//    * a bigger body cools slower than a small one
//    * hypothermia is a temperature, not a flag you set
//    * cold hands lose dexterity before the core does
//    * staminaMul and dexterity are the numbers the legs and the reload read
//    * a flame is a load on the skin, not the same air at 18 C
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\thermal.cpp ^
//         src\game\BodyHeat.cpp src\game\Physique.cpp ^
//         /Fobuild\tobj\ /Fe:build\thermal.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/BodyHeat.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static void run(BodyHeat& b, const ThermalEnv& e, float seconds, float dt = 1.0f / 30.0f) {
    const int n = (int)std::ceil(seconds / dt);
    for (int i = 0; i < n; ++i) b.update(dt, e);
}

static BodyHeat person() {
    BodyHeat b;
    b.init();
    return b;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    // -------------------------------------------------------------- room ----
    {
        std::printf("[room holds]\n");
        BodyHeat b = person();
        ThermalEnv room = thermalStreet(20.0f, 0.15f);
        run(b, room, 20.0f * 60.0f);
        check(std::fabs(b.coreC() - 37.0f) < 0.45f, "core stays near 37 in a 20 C room", b.coreC());
        check(!b.hypothermic() && !b.hyperthermic(), "neither flag in a room",
              b.hypothermic() ? -1.0 : (b.hyperthermic() ? 1.0 : 0.0));
        check(std::fabs(b.comfort()) < 0.45f, "comfort near neutral", b.comfort());
    }

    // -------------------------------------------------------------- wind ----
    {
        std::printf("[wind cools]\n");
        BodyHeat still = person();
        BodyHeat windy = person();
        ThermalClothing shirt;
        shirt.clo = 0.35f;
        still.setClothing(shirt);
        windy.setClothing(shirt);
        ThermalEnv calm = thermalStreet(4.0f, 0.10f);
        ThermalEnv gale = thermalStreet(4.0f, 9.0f);
        run(still, calm, 22.0f * 60.0f);
        run(windy, gale, 22.0f * 60.0f);
        check(windy.coreC() < still.coreC() - 0.05f,
              "9 m/s wind cools more than still 4 C air",
              still.coreC() - windy.coreC());
        check(windy.skinC() < still.skinC(),
              "skin is colder in the wind",
              still.skinC() - windy.skinC());
    }

    // ------------------------------------------------------------- water ----
    {
        std::printf("[water vs air]\n");
        BodyHeat air = person();
        BodyHeat sea = person();
        ThermalEnv coldAir = thermalStreet(10.0f, 1.0f);
        ThermalEnv coldSea = thermalStreet(10.0f, 0.4f);
        coldSea.immersed = 1.0f;
        coldSea.waterC = 10.0f;
        run(air, coldAir, 8.0f * 60.0f);
        run(sea, coldSea, 8.0f * 60.0f);
        check(sea.coreC() < air.coreC() - 0.8f,
              "10 C water drops the core much faster than 10 C air",
              air.coreC() - sea.coreC());
        check(sea.hypothermic() || sea.coreC() < 36.0f,
              "minutes in 10 C water is a real problem",
              sea.coreC());
    }

    // -------------------------------------------------------------- coat ----
    {
        std::printf("[coat vs shirt]\n");
        BodyHeat tee = person();
        BodyHeat coat = person();
        ThermalClothing t; t.clo = 0.28f;
        ThermalClothing c; c.clo = 1.35f;
        tee.setClothing(t);
        coat.setClothing(c);
        ThermalEnv night = thermalStreet(0.0f, 3.5f);
        run(tee, night, 20.0f * 60.0f);
        run(coat, night, 20.0f * 60.0f);
        check(coat.coreC() > tee.coreC() + 0.06f,
              "a coat holds more heat than a T-shirt at 0 C",
              coat.coreC() - tee.coreC());
        check(coat.skinC() > tee.skinC() + 2.0f,
              "the coat also keeps the skin warmer",
              coat.skinC() - tee.skinC());
    }

    // --------------------------------------------------------------- rain ---
    {
        std::printf("[rain and wind]\n");
        BodyHeat dry = person();
        BodyHeat wet = person();
        ThermalClothing street; street.clo = 0.55f;
        dry.setClothing(street);
        wet.setClothing(street);
        ThermalEnv breeze = thermalStreet(6.0f, 5.0f, 0.0f);
        ThermalEnv storm = thermalStreet(6.0f, 5.0f, 1.0f);
        run(dry, breeze, 20.0f * 60.0f);
        run(wet, storm, 20.0f * 60.0f);
        check(wet.coreC() < dry.coreC() - 0.03f,
              "soaked clothes lose more than dry ones in the same wind",
              dry.coreC() - wet.coreC());
        check(wet.wetSkin() > dry.wetSkin(),
              "rain raises skin wettedness",
              wet.wetSkin() - dry.wetSkin());
    }

    // ------------------------------------------------------------- sprint ---
    {
        std::printf("[sprint heats]\n");
        BodyHeat rest = person();
        BodyHeat run_ = person();
        run_.setGait(2);
        ThermalEnv mild = thermalStreet(18.0f, 1.2f);
        run(rest, mild, 6.0f * 60.0f);
        run(run_, mild, 6.0f * 60.0f);
        check(run_.coreC() > rest.coreC() + 0.12f,
              "six minutes of sprint raises the core",
              run_.coreC() - rest.coreC());
        check(run_.sweat() > rest.sweat(),
              "the same run starts a sweat",
              run_.sweat() - rest.sweat());
        check(run_.metabolism() > rest.metabolism() + 200.0f,
              "sprint metabolism is hundreds of watts above rest",
              run_.metabolism() - rest.metabolism());
    }

    // --------------------------------------------------------------- sun ----
    {
        std::printf("[sun and shade]\n");
        BodyHeat noon = person();
        BodyHeat shade = person();
        ThermalClothing t; t.clo = 0.30f;
        noon.setClothing(t);
        shade.setClothing(t);
        ThermalEnv hot = thermalStreet(30.0f, 0.8f, 0.0f, 1.0f, 0.0f);
        ThermalEnv hid = thermalStreet(30.0f, 0.8f, 0.0f, 1.0f, 1.0f);
        run(noon, hot, 12.0f * 60.0f);
        run(shade, hid, 12.0f * 60.0f);
        check(noon.coreC() > shade.coreC() + 0.08f,
              "noon sun heats more than the same air in shade",
              noon.coreC() - shade.coreC());
        check(noon.comfort() > shade.comfort(),
              "comfort reads warmer in the sun",
              noon.comfort() - shade.comfort());
    }

    // -------------------------------------------------------------- mass ----
    {
        std::printf("[mass]\n");
        BodyHeat smallB;
        smallB.init();
        smallB.setBody(48.0f, 1.55f);
        BodyHeat bigB;
        bigB.init();
        bigB.setBody(105.0f, 1.92f);
        ThermalEnv sea = thermalStreet(8.0f, 0.3f);
        sea.immersed = 1.0f;
        sea.waterC = 8.0f;
        const float s0 = smallB.coreC();
        const float b0 = bigB.coreC();
        run(smallB, sea, 5.0f * 60.0f);
        run(bigB, sea, 5.0f * 60.0f);
        const float dSmall = s0 - smallB.coreC();
        const float dBig   = b0 - bigB.coreC();
        check(dSmall > dBig + 0.05f,
              "a small body loses core heat faster in the same water",
              dSmall - dBig);
    }

    // -------------------------------------------------------- hypothermia ---
    {
        std::printf("[hypothermia]\n");
        BodyHeat b = person();
        ThermalClothing t; t.clo = 0.20f;
        b.setClothing(t);
        ThermalEnv sea = thermalStreet(4.0f, 0.5f);
        sea.immersed = 1.0f;
        sea.waterC = 4.0f;
        run(b, sea, 25.0f * 60.0f);
        check(b.hypothermic(), "25 min in 4 C water is hypothermia", b.coreC());
        check(b.staminaMul() < 0.75f, "cold cuts what the legs can do", b.staminaMul());
        check(b.dexterity() < 0.85f, "cold skin costs the hands", b.dexterity());
        check(b.shiver() > 0.4f, "the body is shivering for its life", b.shiver());
    }

    // ----------------------------------------------------------- recovery ---
    {
        std::printf("[recovery]\n");
        BodyHeat b = person();
        b.setCoreC(35.2f);
        b.setSkinC(24.0f);
        ThermalEnv fire = thermalStreet(24.0f, 0.15f);
        fire.radiantC = 32.0f;
        ThermalClothing blanket; blanket.clo = 1.6f;
        b.setClothing(blanket);
        const float before = b.coreC();
        run(b, fire, 15.0f * 60.0f);
        check(b.coreC() > before + 0.25f,
              "a blanket by a fire raises a cold core",
              b.coreC() - before);
        check(!b.hypothermic(), "fifteen warm minutes leave hypothermia", b.coreC());
    }

    // ---------------------------------------------------------- dexterity ---
    {
        std::printf("[dexterity before core]\n");
        BodyHeat b = person();
        ThermalClothing t; t.clo = 0.25f;
        b.setClothing(t);
        ThermalEnv night = thermalStreet(-2.0f, 6.0f);
        run(b, night, 4.0f * 60.0f);
        check(b.dexterity() < 0.92f, "minutes of frost bite the hands", b.dexterity());
        check(b.coreC() > 36.0f, "the core is still up while the hands go", b.coreC());
    }

    // --------------------------------------------------------------- fire ---
    {
        std::printf("[a fire is not the same air]\n");
        BodyHeat roomB = person();
        BodyHeat fireB = person();
        ThermalEnv room = thermalStreet(18.0f, 0.20f);
        ThermalEnv blaze = room;
        blaze.fire = 1.0f;
        run(roomB, room, 6.0f * 60.0f);
        run(fireB, blaze, 6.0f * 60.0f);
        check(fireB.skinC() > roomB.skinC() + 1.20f,
              "the skin feels the flame first",
              fireB.skinC() - roomB.skinC());
        check(fireB.coreC() > roomB.coreC() + 0.12f,
              "six minutes in a flame raise the core",
              fireB.coreC() - roomB.coreC());
        check(fireB.sweat() > roomB.sweat() + 0.08f,
              "and the body sweats for it",
              fireB.sweat() - roomB.sweat());
        check(fireB.staminaMul() < roomB.staminaMul(),
              "hot legs have less left",
              fireB.staminaMul() / std::max(roomB.staminaMul(), 1.0e-3f));
    }

    // ----------------------------------------------------------- physique ---
    {
        std::printf("[physique hook]\n");
        Physique p = makePhysique(1.90f, 0.4f);
        BodyHeat b;
        b.init(p);
        check(std::fabs(b.physique().height - 1.90f) < 0.001f,
              "applyPhysique keeps the height", b.physique().height);
        check(b.area() > 1.9f, "a 1.90 m body has more skin than the reference", b.area());
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
