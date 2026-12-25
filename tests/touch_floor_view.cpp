// =============================================================================
//  touch_floor_view.cpp - looking at people get past somebody on the ground.
//  The numbers are touch_floor.cpp's.
//
//    touch_floor_view.exe [old] [sheet ...]     no names = all of them
//
//  Build: node tools\phys\ctest.js touch_floor_view --wx --dir build_touch_floor
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\touch_floor_view.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//       src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\touch_floor_view.exe
//       /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#define TOUCH_STAGE_PICTURES
#include "touch_floor_scene.h"
#include <cstring>

using namespace pm;

static bool g_old = false;
static std::vector<std::string> g_only;
static bool want(const std::string& n) {
    if (g_only.empty()) return true;
    for (const std::string& s : g_only) if (s == n) return true;
    return false;
}

// `shots` pictures `every` seconds apart from the moment `start` says so.
static void film(TouchPictures& pic, FloorScene& f, const std::string& name, float dist, float lift, float angle,
                 const std::function<bool()>& start, float every, int shots, int across, bool follow = false) {
    for (int i = 0; i < 400 && !start(); ++i) f.step();
    pic.begin((g_old ? "old_" : "") + name, across);
    const Vec3 fixed = f.sc[0].at(f.sc[0].rig.pelvis);
    const float t0 = f.sc.time;
    for (int k = 0; k < shots; ++k) {
        while (f.sc.time - t0 < every * (float)k - 1e-4f) f.step();
        Vec3 at = follow ? lerp(f.sc[1].at(f.sc[1].rig.pelvis), fixed, 0.5f) : fixed;
        at.y = 0.55f;
        pic.look(at, dist, lift, angle, 40.0f);
        const TouchContact c = f.sc.nearest(0, 1);
        char cap[120];
        std::snprintf(cap, sizeof cap, "%.2f s  %+.0f mm %s-%s", f.sc.time - t0, 1000.0f * c.depth, partName(c.b), partName(c.a));
        pic.shot(f.sc, cap);
    }
    pic.end();
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "old")) g_old = true;
        else g_only.push_back(argv[i]);
    }
    TouchPictures pic;
    if (!pic.open()) return 0;

    const char* gait[3] = { "walk", "jog", "run" };
    for (int g = 0; g < 3; ++g) for (const Cross& c : kCross) {
        const std::string name = std::string(gait[g]) + "_" + c.name;
        if (!want(name) && !want(gait[g])) continue;
        FloorScene f; f.old = g_old;
        const int me = crossing(f, 1.79f, 1.79f, c, g, g != 1);
        const float from = g == 0 ? 0.95f : g == 1 ? 1.2f : 1.3f;
        film(pic, f, name, 3.6f, 1.5f, 1.2f, [&] { return f.sc[me].pos().z > f.sc[0].pos().z - from; },
             g == 0 ? 0.13f : g == 1 ? 0.075f : 0.09f, 12, 4, true);
    }
    if (want("onto")) {
        FloorScene f; f.old = g_old;
        f.add(1.79f, Vec3(), 0.0f); f.add(1.79f, Vec3(0.1f, 0, 1.0f), PI);
        for (int i = 0; i < 30; ++i) f.step();
        f.sc[0].fall.knock(f.sc[0].ctrl, Vec3(0, 0, 3.0f), 1.4f);
        f.hold[0] = 1;
        film(pic, f, "onto", 4.4f, 0.9f, 1.4f, [] { return true; }, 0.12f, 12, 4, true);
    }
    if (want("together")) {
        FloorScene f; f.old = g_old;
        f.add(1.79f, Vec3(), 0.0f); f.add(1.70f, Vec3(0, 0, 0.8f), 0.0f);
        f.sc[0].fall.knock(f.sc[0].ctrl, Vec3(0, 0, 3), 1.4f);
        f.sc[1].fall.knock(f.sc[1].ctrl, Vec3(-1.5f, 0, -2.6f), 1.4f);
        f.hold[0] = f.hold[1] = 1;
        film(pic, f, "together", 4.0f, 2.2f, 1.2f, [] { return true; }, 0.2f, 12, 4, true);
    }
    if (want("riser")) {
        FloorScene f; f.old = g_old;
        f.add(1.79f, Vec3(), 0.0f);
        f.sc[0].fall.knock(f.sc[0].ctrl, Vec3(0, 0, 3.0f), 1.2f);
        for (int i = 0; i < 40; ++i) f.step();
        const Vec3 at = f.sc[0].pos();
        f.add(1.79f, Vec3(at.x + 0.34f, 0, at.z), 0.0f);
        film(pic, f, "riser", 4.0f, 1.0f, 0.5f, [&] { return f.sc[0].fall.phase() == FallPhase::Rising; }, 0.17f, 12, 4, true);
    }
    return 0;
}
