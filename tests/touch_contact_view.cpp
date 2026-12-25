// =============================================================================
//  touch_contact_view.cpp - looking at people who meet. Worked example of
//  tests/touch_stage.h with pictures; the numbers are touch_contact.cpp's.
//
//    touch_contact_view.exe [sheet ...]      no names = all of them
//
//  Build: node tools\phys\ctest.js touch_contact_view --wx --dir build_touch_shape
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\touch_contact_view.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//       src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\touch_contact_view.exe
//       /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#define TOUCH_STAGE_PICTURES
#include "touch_stage.h"
#include <cstring>

using namespace pm;

static int g_argc;
static char** g_argv;
static bool want(const char* name) {
    if (g_argc < 2) return true;
    for (int i = 1; i < g_argc; ++i) if (!std::strcmp(g_argv[i], name)) return true;
    return false;
}
static std::string gap(const char* what, const TouchScene& sc) {
    const TouchContact c = sc.nearest(0, 1), k = sc.nearestCore(0, 1);
    char b[120];
    std::snprintf(b, sizeof b, "%s %+.0f mm %s-%s, core %+.0f", what, -1000.0f * c.depth, partName(c.a), partName(c.b), -1000.0f * k.depth);
    return b;
}

int main(int argc, char** argv) {
    g_argc = argc; g_argv = argv;
    TouchPictures pic;
    if (!pic.open()) return 0;

    // Pressed together: before (cylinders) above, now below, then the capsules.
    if (want("pressed")) {
        pic.begin("pressed", 3);
        const struct { const char* n; float yawMe, yawHim, view; } W[] = {
            { "face", 0.0f, PI, PI * 0.5f }, { "back", 0.0f, 0.0f, PI * 0.5f }, { "side", PI * 0.5f, PI * 0.5f, PI * 0.5f } };
        for (int row = 0; row < 3; ++row)
            for (const auto& w : W) {
                TouchScene sc;
                sc.parting = row ? TouchParting::Bodies : TouchParting::Cylinders;
                sc.add(1.79f, Vec3(0, 0, -0.35f), w.yawMe);
                sc.add(1.79f, Vec3(0, 0, 0.35f), w.yawHim);
                sc[0].ctrl.setAimLock(true, w.yawMe); sc[1].ctrl.setAimLock(true, w.yawHim);
                sc.before = [&](float) {
                    const Vec3 to = normalizeSafe(sc[1].pos() - sc[0].pos(), Vec3(0, 0, 1));
                    sc[0].walk(to, 0); sc[1].walk(-to, 0);
                };
                for (int i = 0; i < 90; ++i) sc.step();
                pic.capsules = row == 2;
                pic.look(sc.middle(0, 1), 3.6f, 0.2f, w.view);
                pic.shot(sc, gap(w.n, sc));
            }
        pic.end();
    }

    for (int gait : { 1, 2 }) {
        const char* name = gait == 1 ? "jog_into" : "sprint_into";
        if (!want(name)) continue;
        pic.capsules = false;
        pic.begin(name, 4);
        for (int row = 0; row < 2; ++row) {
            TouchScene sc;
            sc.parting = row ? TouchParting::Bodies : TouchParting::Cylinders;
            sc.add(1.79f, Vec3(0, 0, 0), 0.0f);
            sc.add(1.79f, Vec3(0.3f, 0, 5), PI);
            sc[0].walk(Vec3(0, 0, 1), gait);
            int shots = 0, since = 0;
            for (int i = 0; i < 400 && shots < 4; ++i) {
                sc.step();
                if (sc.nearest(0, 1).depth < -0.05f && !since) continue;
                if (since++ % 12 == 0) {
                    pic.look(sc.middle(0, 1), 3.6f, 0.4f, PI * 0.5f);
                    pic.shot(sc, gap(row ? "now" : "was", sc));
                    ++shots;
                }
            }
        }
        pic.end();
    }
    if (want("huddle")) {                       // six who all want the middle, then stand
        pic.capsules = false;
        pic.begin("huddle", 4);
        for (int row = 0; row < 2; ++row) {
            TouchScene sc;
            sc.parting = row ? TouchParting::Bodies : TouchParting::Cylinders;
            const float H[6] = { 1.79f, 1.55f, 1.96f, 1.70f, 1.85f, 1.62f };
            for (int i = 0; i < 6; ++i) {
                const float a = TWO_PI * (float)i / 6.0f;
                sc.add(H[i], Vec3(std::sin(a), 0, std::cos(a)) * 2.0f, a + PI);
            }
            for (int i = 0; i < 300; ++i) {
                for (int k = 0; k < 6; ++k) {
                    const Vec3 to = -sc[k].pos();
                    sc[k].walk(sc.time < 3.0f && lengthXZ(to) > 0.05f ? normalize(to) : Vec3(), 0);
                }
                sc.step();
                if (i != 80 && i != 170 && i != 299) continue;
                char b[60]; std::snprintf(b, sizeof b, "%s %.1f s", row ? "now" : "was", sc.time);
                pic.look(Vec3(0, 0.9f, 0), 5.2f, 1.6f, 0.4f); pic.shot(sc, b);
                if (i == 299) { pic.look(Vec3(0, 0.9f, 0), 5.5f, 4.5f, 0.4f); pic.shot(sc, b); }
            }
        }
        pic.end();
    }

    if (want("lying")) {                        // walking at somebody on the floor, and there while they get up
        pic.capsules = false;
        pic.begin("lying", 4);
        TouchScene sc;
        TouchPerson& me = sc.add(1.79f, Vec3(0, 0, 6), PI);
        TouchPerson& him = sc.add(1.79f, Vec3(), 0.0f);
        him.fall.knock(him.ctrl, Vec3(0, 0, -4.0f), 1.3f);
        for (int i = 0; i < 96; ++i) sc.step();
        const Vec3 lies = him.at(him.rig.spine2);
        me.ctrl.init(Vec3(lies.x + 1.6f, 0, lies.z), -PI * 0.5f);
        me.loco.reset(me.ctrl.state());
        for (int i = 0; i < 288; ++i) {
            const Vec3 to = him.at(him.rig.spine2) - me.pos();
            me.walk(lengthXZ(to) > 0.05f ? normalize(Vec3(to.x, 0, to.z)) : Vec3(), 0);
            sc.step();
            if (i % 36 != 35) continue;
            pic.look(sc.middle(0, 1), 4.0f, 0.9f, 0.5f);
            pic.shot(sc, gap("now", sc));
        }
        pic.end();
    }
    return 0;
}
