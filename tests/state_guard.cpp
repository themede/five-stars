// =============================================================================
//  state_guard.cpp - when something does stop being a number, is it put back?
//
//  tests/slow_frames.cpp is about the bug that made a NaN. This one is about
//  the next bug: it breaks the player, a passer-by, the camera and the weather
//  by hand, one at a time, and checks that each is back where it was a frame
//  ago, that nobody else was touched, and that the log names the stage.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /Gy /I%VULKAN_SDK%\Include tests\state_guard.cpp
//        src\game\StateGuard.cpp src\game\BodyHeat.cpp src\render\Camera.cpp
//        src\world\Weather.cpp src\world\Wind.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        /Fobuild\tobj\ /link /OPT:REF /OUT:build\state_guard.exe
//  It writes build\state_guard_test.log and reads it back.
// =============================================================================
#include <cstdio>
#include <cmath>
#include <limits>
#include <string>
#include "../src/game/StateGuard.h"

using namespace pm;

// The weather can draw itself; nothing here asks it to (as in rain.cpp).
namespace pm {
void Renderer::drawParticles(const std::vector<ParticleVertex>&) {}
void Renderer::line(const Vec3&, const Vec3&, const Vec3&, float) {}
}

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.4g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-58s %.4g\n", what, got);
}

static const float kNaN = std::numeric_limits<float>::quiet_NaN();
static const char* kLog = "build/state_guard_test.log";

static std::string readLog() {
    std::string s;
    FILE* f = nullptr;
    if (fopen_s(&f, kLog, "r") != 0 || !f) return s;
    for (int c; (c = std::fgetc(f)) != EOF; ) s += (char)c;
    std::fclose(f);
    return s;
}

int main() {
    std::remove(kLog);

    const Physique body = makePhysique(1.79f, 0.0f);
    HumanRig rig; rig.build();
    Character hero; hero.init(Vec3(3.0f, 0.0f, -2.0f), 0.5f);
    hero.applyPhysique(body);
    Locomotion loco; loco.init(&rig); loco.reset(hero.state());
    Knockdown fall; fall.init(&rig, 1u); fall.setBody(body);
    Melee fists; fists.init(&rig, 2u);
    Pose pose; pose.init(rig.skel);
    float health = 80.0f;
    BodyWounds wounds; wounds.init(body);
    BodyHeat heat; heat.init(body);
    HumanRig meshRig; meshRig.build();
    Crowd crowd; crowd.init(&meshRig, 6, 0x31u, 9.0f);
    Weather weather; weather.init(0x5EEDu, WeatherKind::Rain);
    ThirdPersonCamera cam; cam.init(hero.state());

    StateGuard guard({ hero, loco, fall, fists, pose, health, wounds, heat },
                     crowd, weather, cam, kLog);
    const float dt = 1.0f / 60.0f;
    const auto step = [&]() {
        guard.begin(dt);
        weather.update(dt, cam.position(), cam.forward());
        hero.update(Vec3(0, 0, 1), 1, dt);
        loco.update(hero.state(), dt, pose);
        crowd.think(dt, hero.state().pos, body.radius());
        crowd.resolve(hero, body.radius(), dt, &fall);
        { crowd.animate(dt); crowd.touch(dt); }
        cam.update(hero.state(), 0.0f, 0.0f, 0.0f, dt);
        return guard.after("a healthy frame");
    };

    std::printf("[nothing is wrong]\n");
    bool touched = false;
    for (int i = 0; i < 120; ++i) touched = step() || touched;
    check(!touched && guard.repairs() == 0, "two healthy seconds: nothing was put back", guard.repairs());
    check(readLog().empty(), "and no log was made", (double)readLog().size());

    std::printf("[the player breaks]\n");
    guard.begin(dt);
    const Vec3 was = hero.state().pos;
    const Vec3 passer = crowd.actor(2).pos();
    hero.setVelocity(Vec3(kNaN, 0.0f, 1.0f));
    hero.setDown(true);
    health = kNaN;
    check(guard.after("stage one"), "the guard says it was the player", 1.0);
    check(length(hero.state().pos - was) < 1.0e-4f, "back where they were, metres off",
          length(hero.state().pos - was));
    check(std::isfinite(lengthXZ(hero.state().velocity)), "with a speed again",
          lengthXZ(hero.state().velocity));
    check(health == 80.0f, "and their health", health);
    check(!hero.down() && !fall.active(), "on their feet", hero.down() ? 0.0 : 1.0);
    check(length(crowd.actor(2).pos() - passer) == 0.0f, "nobody else moved", 0.0);
    check(readLog().find("after <stage one> the velocity of the player") != std::string::npos,
          "the log names the stage", 1.0);

    std::printf("[somebody in the crowd breaks]\n");
    guard.begin(dt);
    const Vec3 four = crowd.actor(4).pos();
    crowd.actor(4).ctrl.teleport(Vec3(kNaN, 0.0f, 0.0f));
    crowd.actor(1).pose.worldPos[(size_t)rig.pelvis] = Vec3(0.0f, 1.0e20f, 0.0f);
    check(!guard.after("stage two"), "not the player this time", 0.0);
    check(length(crowd.actor(4).pos() - four) < 1.0e-4f, "they are back, metres off",
          length(crowd.actor(4).pos() - four));
    check(crowd.actor(1).pose.worldPos[(size_t)rig.pelvis].y < 3.0f,
          "a bone on its way to infinity counts as broken",
          crowd.actor(1).pose.worldPos[(size_t)rig.pelvis].y);
    check(readLog().find("after <stage two> the position of the person 4") != std::string::npos,
          "the log says who", 1.0);

    std::printf("[the camera and the weather]\n");
    guard.begin(dt);
    CharacterState bad = hero.state();
    bad.pos = Vec3(kNaN, 0.0f, kNaN);
    cam.update(bad, 0.0f, 0.0f, 0.0f, dt);
    weather.update(dt, Vec3(kNaN, 1.0f, kNaN), Vec3(0, 0, 1));
    for (int i = 0; i < 5; ++i) weather.update(dt, Vec3(kNaN, 1.0f, kNaN), Vec3(0, 0, 1));
    const bool camBroke = !std::isfinite(cam.position().x);
    guard.after("stage three");
    check(camBroke, "a broken target does break the camera", camBroke ? 1.0 : 0.0);
    check(std::isfinite(length(cam.position())), "it is put back", length(cam.position()));
    check(std::isfinite(length(weather.out().wind)) && std::isfinite(weather.wetness()),
          "and there is a wind and a wetness", length(weather.out().wind));

    std::printf("[and the game goes on]\n");
    const int before = guard.repairs();
    for (int i = 0; i < 120; ++i) step();
    check(guard.repairs() == before, "two more seconds with nothing to repair",
          guard.repairs() - before);
    check(std::isfinite(weather.out().waterFilm) && weather.kind() == WeatherKind::Rain,
          "it is still raining, mm on the road", weather.out().waterFilm);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
