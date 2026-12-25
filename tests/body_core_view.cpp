// =============================================================================
//  body_core_view.cpp - looking at the active body on its own.
//
//    body_core_view.exe [scene ...]      no names = all of them
//
//  Writes a contact sheet a scene into build_body_core\shots. The numbers are
//  body_core.cpp's; this is for the eye: does a body handed over from a walk
//  look like the same body, does it bend where people bend, does it lie like
//  one. It is also the worked example of tests/body_stage.h.
//
//  Build: node tools\phys\ctest.js body_core_view --wx --dir build_body_core
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\body_core_view.cpp src\body\ActiveBody.cpp src\body\BodyTypes.cpp
//       src\anim\Skeleton.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//       src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_core_view.exe
//       /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#define BODY_STAGE_PICTURES
#include "body_stage.h"
#include <cstring>

using namespace pm;

struct Rig {
    HumanRig rig;
    Physique phys;
    ActiveBody body;
    Pose pose;
    BodyGoal goal;
    void init(BodyStage& st, float height, const Spot& at, const Vec3& v = Vec3()) {
        rig.build(height);
        phys = makePhysique(height, 0.0f);
        body.init(rig, phys, st.phys);
        pose = standAt(rig, at);
        body.takeOver(pose, movedBack(rig, pose, v, 1.0f / 60.0f), 1.0f / 60.0f);
        goal.pose.init(rig.skel);
    }
};

static std::string cap(const char* f, float a, float b, float c) {
    char s[96];
    std::snprintf(s, sizeof s, f, a, b, c);
    return s;
}

int main(int argc, char** argv) {
    const auto on = [&](const char* n) {
        for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], n)) return true;
        return argc < 2;
    };
    BodyStage st;
    st.build();
    StagePictures pic;
    if (!pic.open(st)) return 1;

    // A shove in the chest, the muscles still asking for a standing pose, then
    // half slack once it is lost.
    for (int parts = 0; parts < 2; ++parts) {
        const char* name = parts ? "push180_parts" : "push180";
        if (!on(name)) continue;
        Rig r;
        r.init(st, 1.79f, st.flat);
        pic.drawParts = parts != 0;
        pic.play(name, { 0.1f, 0.3f, 0.45f, 0.6f, 0.75f, 0.9f, 1.1f, 1.4f, 1.8f, 2.6f, 4.0f, 5.0f },
            [&](float t, float) {
                r.goal.reset(r.rig.skel);
                r.goal.setStrength(t < 0.2f ? 1.0f : 0.35f);
                r.goal.aid = t < 0.2f ? 0.3f : 0.0f;
                if (std::fabs(t - 0.2f) < 1.0e-3f) r.body.impulse(Part::Chest, Vec3(20, 0, 180), r.body.sense().at(Part::Chest).pos);
                r.body.setGoal(r.goal);
            },
            [&](float t) {
                const BodySense& s = r.body.sense();
                r.body.writePose(r.pose);
                pic.look(Vec3(s.com.x, 0.6f, s.com.z), 3.6f, 0.9f, 1.9f);
                pic.actor(r.pose, r.rig.scale);
                return cap("%.2f s  %.1f m/s  joint %.1f deg", t, length(s.comVel), r.body.worstJointError() * RAD2DEG);
            });
        pic.drawParts = false;
    }
    // Let go of altogether, at the top of the steps.
    if (on("steps_limp")) {
        Rig r;
        r.init(st, 1.79f, st.stepsTop, Vec3(0, 0, 1.6f));
        pic.play("steps_limp", { 0.2f, 0.5f, 0.8f, 1.1f, 1.4f, 1.7f, 2.0f, 2.4f, 2.8f, 3.4f, 4.5f, 6.0f },
            [&](float, float) {
                r.goal.reset(r.rig.skel);
                r.goal.setStrength(0.05f);
                r.body.setGoal(r.goal);
            },
            [&](float t) {
                const BodySense& s = r.body.sense();
                r.body.writePose(r.pose);
                pic.look(Vec3(s.com.x, s.com.y * 0.6f + 0.3f, s.com.z * 0.7f + 0.5f), 4.4f, 1.3f, 1.2f);
                pic.actor(r.pose, r.rig.scale);
                return cap("%.2f s  %.1f m/s  joint %.1f deg", t, length(s.comVel), r.body.worstJointError() * RAD2DEG);
            });
    }
    // Hands to a wall, with a grip on it.
    if (on("wall_hands")) {
        Rig r;
        r.init(st, 1.79f, st.wall);
        pic.play("wall_hands", { 0.0f, 0.2f, 0.4f, 0.7f, 1.0f, 1.5f, 2.0f, 3.0f },
            [&](float t, float) {
                r.goal.reset(r.rig.skel);
                r.goal.aid = 0.3f;
                for (int h = 0; h < 2; ++h) {
                    LimbReach& l = r.goal.reach[h];
                    l.weight = smoothstep01(t / 0.3f);
                    l.at = st.wall.at + Vec3(h ? 0.22f : -0.22f, 1.35f, BodyStage::kWallZ);
                    l.normal = Vec3(0, 0, -1);
                }
                r.body.setGoal(r.goal);
            },
            [&](float t) {
                r.body.sense();
                r.body.writePose(r.pose);
                pic.look(st.wall.at + Vec3(0, 1.1f, 0.2f), 3.2f, 0.5f, 2.3f);
                pic.actor(r.pose, r.rig.scale);
                float e = 0.0f;
                for (int h = 0; h < 2; ++h) e = std::max(e, length(r.body.palm(h) - r.goal.reach[h].at));
                return cap("%.2f s  palm off by %.3f m", t, e, 0.0f);
            });
    }
    pic.close();
    return 0;
}
