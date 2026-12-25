// =============================================================================
//  touch_brush_view.cpp - looking at people who meet, with Brush on them.
//
//    touch_brush_view.exe [sheet ...]      no names = all of them
//    sheets: pass stick jog walk back side lift
//
//  Build: node tools\phys\ctest.js touch_brush_view --wx --dir build_touch_brush
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /D_CRT_SECURE_NO_WARNINGS /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\touch_brush_view.cpp src\touch\Brush.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//       src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\touch_brush_view.exe
//       /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#define TOUCH_STAGE_PICTURES
#include "touch_stage.h"
#include <cstring>
#include "../src/touch/Brush.h"

using namespace pm;

// The common scene with Brush in it, in the places the game will have it.
struct Meeting {
    TouchScene sc;
    std::vector<std::unique_ptr<Brush>> brush;
    TouchPerson& add(float h, const Vec3& at, float yaw) {
        TouchPerson& p = sc.add(h, at, yaw);
        brush.push_back(std::make_unique<Brush>());
        brush.back()->init(&p.rig);
        return p;
    }
    void start() {
        sc.before = [this](float dt) {
            for (int i = 0; i < sc.count(); ++i)
                sc[i].ctrl.addImpulse(brush[(size_t)i]->push(dt, sc[i].ctrl.state().velocity));
        };
        sc.layer = [this](int i, float dt) {
            if (i != sc.count() - 1) return;
            std::vector<BrushBody> b;
            for (int j = 0; j < sc.count(); ++j) {
                TouchPerson& p = sc[j];
                const float v = p.gait == 0 ? p.ctrl.config.walkSpeed : p.gait == 1 ? p.ctrl.config.jogSpeed : p.ctrl.config.sprintSpeed;
                b.push_back({ brush[(size_t)j].get(), &p.rig, &p.pose, p.ctrl.state().velocity, p.wish * v, p.phys.mass, p.fall.active() });
            }
            brushAll(b.data(), (int)b.size(), dt);
        };
    }
    std::string note(float t) const {
        const TouchContact c = sc.nearest(0, 1);
        char b[160];
        std::snprintf(b, sizeof b, "%+.2f s  %+.0f mm %s-%s  turn %.0f %.0f", t, -1000.0f * c.depth, partName(c.a), partName(c.b),
                      brush[0]->turn() * RAD2DEG, brush[1]->turn() * RAD2DEG);
        return b;
    }
};

int main(int argc, char** argv) {
    const auto want = [&](const char* n) {
        if (argc < 2) return true;
        for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], n)) return true;
        return false;
    };
    TouchPictures pic;
    if (!pic.open()) return 0;
    pic.width = 640; pic.height = 640;
    const struct { const char* n; int gait; float off, yaw; bool both; float from, every, view; } S[] = {
        { "pass",  0, 0.30f, PI,      true,  0.55f, 0.14f, 0.6f },
        { "stick", 0, 0.00f, PI,      true,  0.55f, 0.14f, 1.1f },
        { "jog",   1, 0.00f, PI,      false, 0.60f, 0.09f, 1.2f },
        { "off",   1, 0.30f, PI,      false, 0.30f, 0.09f, 1.2f },
        { "walk",  0, 0.00f, PI,      false, 0.55f, 0.18f, 1.2f },
        { "back",  0, 0.00f, 0.0f,    false, 0.80f, 0.15f, 1.2f },
        { "side",  1, 0.00f, HALF_PI, false, 0.30f, 0.09f, 1.2f },
    };
    for (const auto& s : S) {
        if (!want(s.n)) continue;
        Meeting m;
        m.add(1.79f, Vec3(), 0.0f).walk(Vec3(0, 0, 1), s.gait);
        TouchPerson& he = m.add(1.79f, Vec3(s.off, 0, s.both ? 7.0f : 5.0f), s.yaw);
        if (s.both) he.walk(Vec3(0, 0, -1), s.gait);
        m.start();
        pic.begin(s.n, 4);
        float level = -1.0f, next = 0.0f;
        for (int i = 0, shots = 0; i < 600 && shots < 12; ++i) {
            m.sc.step();
            const float gap = m.sc[1].pos().z - m.sc[0].pos().z;
            const float closing = std::max(m.sc[0].ctrl.state().velocity.z - m.sc[1].ctrl.state().velocity.z, 0.1f);
            if (level < 0.0f && gap / closing > s.from) continue;
            if (level < 0.0f) { level = m.sc.time + s.from; next = m.sc.time; }
            if (m.sc.time < next - 1e-4f) continue;
            next += s.every; ++shots;
            pic.look(m.sc.middle(0, 1), 3.9f, 0.5f, s.view);
            pic.shot(m.sc, m.note(m.sc.time - level));
        }
        pic.end();
    }
    if (want("lift")) {
        Meeting m;
        const float H[6] = { 1.79f, 1.55f, 1.96f, 1.79f, 1.70f, 1.86f };
        for (int i = 0; i < 6; ++i) m.add(H[i], Vec3((float)(i % 3) * 0.46f, 0, (float)(i / 3) * 0.32f), i & 1 ? 0.0f : 0.0f);
        m.start();
        pic.begin("lift", 4);
        for (int i = 0; i < 240; ++i) m.sc.step();
        for (float a : { 0.0f, 0.8f, 1.57f, 3.14f }) { pic.look(m.sc.middle(1, 4), 4.2f, 0.7f, a); pic.shot(m.sc, m.note(0)); }
        pic.end();
    }
    return 0;
}
