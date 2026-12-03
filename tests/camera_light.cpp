// =============================================================================
//  camera_light.cpp - headless checks for the third-person boom and the
//  day/night lighting layer.
//
//  The camera used to go through walls, apply a face orbit a frame late, and
//  leave the sun shining up through the floor after 18:00. These tests pin
//  the replacements: collision shortens the arm, an orbit lock is the pose
//  that update produces, and every hour of the clock has a key light above
//  the horizon.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\camera_light.cpp ^
//       src\render\Camera.cpp src\render\Lighting.cpp src\render\Shadows.cpp ^
//       /Fobuild\tobj\ /Fe:build\camera_light.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "../src/render/Camera.h"
#include "../src/render/Lighting.h"
#include "../src/render/Shadows.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got = 0.0) {
    if (!ok) { std::printf("  FAIL  %-56s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-56s %.4f\n", what, got);
}

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static CharacterState standing(const Vec3& pos = Vec3(0, 0, 0), float yaw = 0.0f) {
    CharacterState cs;
    cs.pos = pos;
    cs.yaw = yaw;
    cs.maxSpeed = 6.2f;
    return cs;
}

static void tick(ThirdPersonCamera& cam, const CharacterState& cs, int frames,
                 float mdx = 0.0f, float mdy = 0.0f, float wheel = 0.0f,
                 float dt = 1.0f / 60.0f) {
    for (int i = 0; i < frames; ++i) cam.update(cs, mdx, mdy, wheel, dt);
}

// A wall 2 m behind the focus, along -forward. tHit is metres from `from`.
static bool wallAt2m(void*, const Vec3& from, const Vec3& to, float& tHit) {
    Vec3 d = to - from;
    float len = length(d);
    if (len < 1e-6f) return false;
    if (len < 2.0f) return false;
    tHit = 2.0f;
    return true;
}

static void testCameraFollow() {
    std::printf("\n-- camera follow / orbit --------------------------------------\n");
    ThirdPersonCamera cam;
    CharacterState cs = standing(Vec3(0, 0, 0), 0.0f);
    cam.init(cs);
    tick(cam, cs, 30);

    check(cam.position().z < cs.pos.z, "boom starts behind +Z facing", cam.position().z);
    check(cam.position().y > 1.0f, "lens sits above the chest", cam.position().y);
    check(cam.fov() > 0.9f && cam.fov() < 1.2f, "default FOV is gameplay-wide", cam.fov());
    check(cam.focusDistance() > 1.0f, "focus distance is the arm", cam.focusDistance());

    cam.lockOrbit(1.20f, 0.25f);
    tick(cam, cs, 10, 80.0f, -40.0f);   // mouse would have walked it off
    check(std::fabs(wrapPi(cam.yaw() - 1.20f)) < 1e-4f, "lockOrbit ignores the mouse (yaw)", cam.yaw());
    check(std::fabs(cam.pitch() - 0.25f) < 1e-4f, "lockOrbit ignores the mouse (pitch)", cam.pitch());
    cam.unlockOrbit();

    cam.lookAt(cs.pos + Vec3(4.0f, 1.34f, 0.0f));
    check(std::fabs(wrapPi(cam.yaw() - HALF_PI)) < 0.05f, "lookAt aims the boom at +X", cam.yaw());
}

static void testCameraCollision() {
    std::printf("\n-- camera collision -------------------------------------------\n");
    ThirdPersonCamera cam;
    CharacterState cs = standing();
    cam.init(cs);
    cam.setArmLength(4.0f);
    tick(cam, cs, 45);
    const float clear = cam.armLength();
    check(clear > 3.0f, "unobstructed arm settles near the requested length", clear);

    cam.setCollider(wallAt2m, nullptr);
    tick(cam, cs, 8);
    check(cam.armLength() < 2.0f, "a hit pulls the lens short of the wall", cam.armLength());
    check(cam.armLength() > 0.30f, "collision never collapses the boom into the body", cam.armLength());

    // Recovery is damped: one clear frame must not teleport the arm back out.
    cam.setCollider(nullptr, nullptr);
    cam.update(cs, 0, 0, 0, 1.0f / 60.0f);
    check(cam.armLength() < clear * 0.85f, "recovery does not snap on the first clear frame",
          cam.armLength());
}

static void testCameraFovAndFloor() {
    std::printf("\n-- camera fov / floor -----------------------------------------\n");
    ThirdPersonCamera cam;
    CharacterState cs = standing();
    cam.init(cs);
    cam.setAim(1.0f, 12.0f);          // optic past the 8x clamp
    tick(cam, cs, 40);
    check(cam.fov() >= 0.18f && cam.fov() <= 1.32f, "FOV stays inside the hard stops", cam.fov());

    cam.setAim(0.0f, 1.0f);
    cam.floorHeight = 4.0f;           // force the clamp
    tick(cam, cs, 4);
    check(cam.position().y >= 4.0f - 1e-4f, "floor clamp holds the lens up", cam.position().y);
    check(finite3(cam.forward()) && finite3(cam.up()), "basis stays finite after the clamp", 1.0);
}

static void testLightingClock() {
    std::printf("\n-- lighting clock ---------------------------------------------\n");
    const LightingState noon = evaluateLighting(12.0f);
    check(!noon.moon && noon.daylight > 0.95f, "noon is full daylight", noon.daylight);
    check(noon.lightDir.y > 0.70f, "noon key is high in the sky", noon.lightDir.y);
    check(noon.lampDim < 0.05f, "lamps are off at noon", noon.lampDim);

    const LightingState midn = evaluateLighting(0.0f);
    check(midn.moon && midn.daylight < 0.05f, "midnight is a moon, not a buried sun", midn.daylight);
    check(midn.lightDir.y > 0.04f, "midnight key stays above the horizon", midn.lightDir.y);
    check(midn.lampDim > 0.85f, "lamps are up at midnight", midn.lampDim);
    check(midn.skyColor.x < 0.05f && midn.skyColor.z > midn.skyColor.x,
          "night sky is a dark blue, not black", midn.skyColor.z);

    const LightingState dawn = evaluateLighting(6.2f);
    check(dawn.daylight > 0.02f && dawn.daylight < 0.90f, "civil twilight after sunrise",
          dawn.daylight);
    check(dawn.lightDir.x > 0.35f, "sunrise key is in the east (+X)", dawn.lightDir.x);

    const LightingState dusk = evaluateLighting(17.8f);
    check(dusk.daylight > 0.02f && dusk.daylight < 0.90f, "civil twilight before sunset",
          dusk.daylight);
    check(dusk.lightDir.x < -0.35f, "sunset key is in the west (-X)", dusk.lightDir.x);

    float minY = 1.0f, maxDay = 0.0f, minDay = 1.0f;
    bool allFinite = true, fogOk = true;
    for (int i = 0; i <= 48; ++i) {
        LightingState L = evaluateLighting((float)i * 0.5f);
        minY = std::min(minY, L.lightDir.y);
        maxDay = std::max(maxDay, L.daylight);
        minDay = std::min(minDay, L.daylight);
        allFinite = allFinite && finite3(L.lightDir) && finite3(L.sunColor) && finite3(L.skyColor);
        fogOk = fogOk && (L.fogStart < L.fogEnd);
    }
    check(fogOk, "fog start stays below fog end every hour", 1.0);
    check(minY > 0.03f, "no hour lights from under the floor", minY);
    check(maxDay > 0.99f && minDay < 0.02f, "the clock still reaches day and night", maxDay);
    check(allFinite, "every hour produces a finite lighting state", 1.0);
}

static void testLightingWeatherHooks() {
    std::printf("\n-- lighting weather hooks -------------------------------------\n");
    AtmosphereIn snow;
    snow.snowCover = 1.0f;
    snow.wetness = 0.0f;
    const LightingState s = evaluateLighting(12.0f, snow);
    check(s.exposureHint > 0.15f, "snow opens a fraction of a stop", s.exposureHint);
    check(s.ambient > evaluateLighting(12.0f).ambient,
          "snow bounce lifts the fill", s.ambient);

    AtmosphereIn wet;
    wet.wetness = 1.0f;
    const LightingState nightDry = evaluateLighting(0.0f);
    const LightingState nightWet = evaluateLighting(0.0f, wet);
    check(nightWet.exposureHint < -0.04f, "wet night pulls exposure back from the lamps",
          nightWet.exposureHint);
    check(nightWet.fogEnd < nightDry.fogEnd * 0.95f, "wet air shortens the night fog",
          nightWet.fogEnd);

    const LightingState dayFog = evaluateLighting(12.0f);
    check(nightDry.fogEnd < dayFog.fogEnd * 0.85f, "night fog is shorter than day fog",
          nightDry.fogEnd);

    AtmosphereIn flash;
    flash.lightningFlash = 1.0f;
    const LightingState bolt = evaluateLighting(0.0f, flash);
    check(bolt.skyColor.x > nightDry.skyColor.x + 0.3f, "a strike lifts the night sky",
          bolt.skyColor.x);
}

static void testLightingApply() {
    std::printf("\n-- lighting apply ---------------------------------------------\n");
    float dir[4] = {}, col[4] = {}, sky[4] = {}, fog[4] = {};
    LightingState L = evaluateLighting(15.0f);
    applyLightingTo(dir, col, sky, fog, L);
    check(std::fabs(dir[0] - L.lightDir.x) < 1e-6f && dir[3] == L.ambient,
          "apply writes direction and ambient", dir[3]);
    check(col[3] == L.shadowStrength, "apply writes shadow strength", col[3]);
    check(fog[0] == L.fogStart && fog[1] == L.fogEnd, "apply writes the fog range", fog[1]);
}

static void testShadowFovFloor() {
    std::printf("\n-- shadow cascade FOV floor -----------------------------------\n");
    CascadeView v;
    v.camPos = Vec3(0, 1.8f, 0);
    v.camFwd = Vec3(0, 0, 1);
    v.camRight = Vec3(1, 0, 0);
    v.camUp = Vec3(0, 1, 0);
    v.aspect = 16.0f / 9.0f;
    v.nearZ = 0.25f;
    v.farZ = 120.0f;
    v.lightDir = Vec3(0.35f, 0.85f, 0.28f);

    v.tanHalfFovY = 0.05f;          // 8x optic
    ShadowCascades z8;
    z8.fit(v, 2048);
    v.tanHalfFovY = 0.10f;          // 4x, still under the floor
    ShadowCascades z4;
    z4.fit(v, 2048);
    v.tanHalfFovY = 0.55f;          // gameplay
    ShadowCascades play;
    play.fit(v, 2048);

    check(z8.texelWorld(0) > 0.0f, "cascades produce a texel size", z8.texelWorld(0));
    check(std::fabs(z8.texelWorld(0) - z4.texelWorld(0)) < 1e-5f,
          "two zoomed optics share the FOV floor", z8.texelWorld(0));
    check(z8.texelWorld(0) / play.texelWorld(0) > 0.70f,
          "zoom does not collapse the first cascade",
          z8.texelWorld(0) / play.texelWorld(0));
    check(play.split(0) < play.split(1) && play.split(1) < play.split(3),
          "splits are monotonic", play.split(3));
}

int main() {
    std::printf("camera / lighting\n");
    testCameraFollow();
    testCameraCollision();
    testCameraFovAndFloor();
    testLightingClock();
    testLightingWeatherHooks();
    testLightingApply();
    testShadowFovFloor();

    if (g_fail) {
        std::printf("\n%d failed\n", g_fail);
        return 1;
    }
    std::printf("\nall checks passed\n");
    return 0;
}
