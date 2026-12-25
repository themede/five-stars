// =============================================================================
//  jump_view.cpp - looking at the hop, on its own.
//
//  jump_logic.cpp checks the numbers. This checks the picture: that the body
//  leaves the ground, that the knees tuck at the apex, that a drop is a fall
//  rather than a teleport, and that the feet meet the bed they will land on.
//
//  It links the jumper, the pose and the renderer. It does not link main,
//  the crowd, the weather or the wildlife - those are mid-edit elsewhere,
//  and a picture that shares a process with a broken AnimalAI tells you
//  nothing about the hop.
//
//  It flies past on its own and writes numbered BMPs.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\jump_view.cpp src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\render\MeshBuilder.cpp src\anim\Skeleton.cpp src\anim\Jump.cpp
//       src\game\Jumper.cpp src\game\Character.cpp src\game\Physique.cpp
//       /Fobuild\tobj\ /Fe:build\jump_view.exe
//       /link user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/render/MeshBuilder.h"
#include "../src/render/Shadows.h"
#include "../src/game/Jumper.h"
#include "../src/anim/Jump.h"

using namespace pm;

static void standPose(const HumanRig& rig, const CharacterState& cs, Pose& pose) {
    pose.resetToBind(rig.skel);
    pose.localPos[rig.root] = cs.pos;
    pose.localRot[rig.root] = Quat::rotY(cs.yaw);
    pose.computeWorld(rig.skel);
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    Window win;
    if (!win.create(L"jump view", 1280, 720)) return 1;

    Renderer gfx;
    if (!gfx.init(win.hwnd(), win.width(), win.height())) {
        MessageBoxA(win.hwnd(), gfx.lastError().c_str(), "renderer", MB_ICONERROR);
        return 1;
    }

    HumanRig rig;
    rig.build();

    SkinMeshData body;
    MeshBuilder::buildCharacter(rig, body);
    GpuMesh mesh = gfx.createSkinMesh(body.verts, body.idx);

    SimpleMeshData md;
    MeshBuilder::buildGround(18.0f, 24, Vec3(0.34f, 0.38f, 0.30f), md);
    GpuMesh ground = gfx.createSimpleMesh(md.verts, md.idx);
    MeshBuilder::buildBox(Vec3(0.8f, 0.06f, 0.8f), Vec3(0.45f, 0.42f, 0.36f), md);
    GpuMesh pad = gfx.createSimpleMesh(md.verts, md.idx);

    Character hero;
    hero.init(Vec3(0, 0, 0), 0.25f);
    hero.setGroundHeight(0.0f);

    Jumper jumper;
    jumper.init();
    jumper.setBody(hero.physique());

    JumpPose jumpPose;
    jumpPose.init(&rig);

    Pose pose;
    pose.init(rig.skel);
    std::vector<Mat4> bones;

    const float kStep = 1.0f / 60.0f;
    const struct { float t; const wchar_t* name; } shots[] = {
        { 0.12f, L"jump0_stand.bmp" },
        { 0.52f, L"jump1_apex.bmp"  },
        { 0.88f, L"jump2_land.bmp"  },
        { 1.45f, L"jump3_fall.bmp"  },
        { 2.05f, L"jump4_drop.bmp"  },
    };
    const int shotCount = (int)(sizeof(shots) / sizeof(shots[0]));
    int nextShot = 0;
    float t = 0.0f;
    float apex = 0.0f;
    bool jumped = false, dropped = false;

    FILE* log = nullptr;
    fopen_s(&log, "jump_view.log", "w");

    while (nextShot < shotCount) {
        win.beginFrame();
        if (!win.pumpMessages()) break;
        t += kStep;

        if (!jumped && t >= 0.16f) {
            jumped = true;
            JumpInput in;
            in.pressed = true;
            jumper.update(kStep, hero, in);
        } else if (!dropped && t >= 1.05f) {
            dropped = true;
            hero.setGroundHeight(-1.35f);
            JumpInput in;
            jumper.update(kStep, hero, in);
        } else {
            JumpInput in;
            jumper.update(kStep, hero, in);
        }
        hero.update(Vec3(), 1, kStep);
        if (jumper.airborne() && !jumper.state().falling)
            apex = std::max(apex, jumper.state().height);

        const CharacterState& cs = hero.state();
        if (jumper.airborne()) jumpPose.update(jumper.state(), cs, kStep, pose);
        else                   standPose(rig, cs, pose);
        pose.skinningMatrices(rig.skel, bones);

        const Vec3 focus = cs.pos + Vec3(0.0f, 0.95f, 0.0f);
        const float ang = 0.55f + t * 0.12f;
        const Vec3 eye = focus + Vec3(std::sin(ang) * 4.6f, 1.55f, std::cos(ang) * 4.6f);
        const float aspect = (float)win.width() / (float)std::max(1, win.height());
        const Mat4 viewM = matLookAtLH(eye, focus, Vec3(0, 1, 0));
        const Mat4 projM = matPerspectiveLH(50.0f * DEG2RAD, aspect, 0.15f, 80.0f);
        const Vec3 fwd = normalize(focus - eye);
        const Vec3 rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
        const Vec3 upv = cross(fwd, rgt);
        const Vec3 lightDir = normalize(Vec3(0.42f, 0.82f, 0.28f));

        CascadeView cv;
        cv.camPos = eye;
        cv.camFwd = fwd;
        cv.camRight = rgt;
        cv.camUp = upv;
        cv.tanHalfFovY = std::tan(25.0f * DEG2RAD);
        cv.aspect = aspect;
        cv.nearZ = 0.2f;
        cv.farZ = 28.0f;
        cv.lightDir = lightDir;
        gfx.fitShadowCascades(cv);

        FrameConstants fc;
        fc.viewProj = viewM * projM;
        fc.camPos[0] = eye.x; fc.camPos[1] = eye.y; fc.camPos[2] = eye.z; fc.camPos[3] = t;
        fc.lightDir[0] = lightDir.x; fc.lightDir[1] = lightDir.y; fc.lightDir[2] = lightDir.z;
        fc.lightDir[3] = 0.78f;
        fc.lightColor[0] = 1.05f; fc.lightColor[1] = 0.98f;
        fc.lightColor[2] = 0.88f; fc.lightColor[3] = 0.90f;
        fc.fog[0] = 18.0f; fc.fog[1] = 70.0f;
        fc.sky[0] = 0.55f; fc.sky[1] = 0.68f; fc.sky[2] = 0.86f;
        fc.camRight[0] = rgt.x; fc.camRight[1] = rgt.y; fc.camRight[2] = rgt.z;
        fc.camRight[3] = cv.tanHalfFovY * aspect;
        fc.camUp[0] = upv.x; fc.camUp[1] = upv.y; fc.camUp[2] = upv.z;
        fc.camUp[3] = cv.tanHalfFovY;
        fc.camFwd[0] = fwd.x; fc.camFwd[1] = fwd.y; fc.camFwd[2] = fwd.z;
        gfx.setFrameConstants(fc);
        gfx.clearLights();
        gfx.post().focusDist = length(eye - focus);

        auto drawScene = [&](bool shadowPass) {
            gfx.setBones(bones.data(), (int)bones.size());
            gfx.drawSkinned(mesh, Vec3(1, 1, 1), shadowPass);
            if (!shadowPass) gfx.setMaterial(Materials::concrete());
            gfx.drawStatic(pad, matTranslate(Vec3(0.0f, -0.06f, 0.0f)),
                           Vec3(0.55f, 0.50f, 0.42f), shadowPass);
        };

        for (int c = 0; c < kShadowCascades; ++c) {
            gfx.beginShadowPass(c);
            drawScene(true);
        }
        gfx.beginDepthPrepass();
        gfx.setMaterial(Materials::dirt());
        gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), true);
        drawScene(true);
        gfx.endDepthPrepass();

        gfx.beginScenePass();
        gfx.drawSky();
        gfx.setMaterial(Materials::dirt());
        gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), false);
        drawScene(false);
        gfx.present(false, kStep);

        if (t >= shots[nextShot].t) {
            const bool ok = gfx.saveScreenshot(shots[nextShot].name);
            if (log) {
                std::fprintf(log, "%ls  t=%.2f  y=%.3f  vy=%.3f  air=%d  fall=%d  ok=%d\n",
                             shots[nextShot].name, t, cs.pos.y, jumper.state().vy,
                             jumper.airborne() ? 1 : 0,
                             jumper.state().falling ? 1 : 0, ok ? 1 : 0);
                std::fflush(log);
            }
            ++nextShot;
        }
    }

    if (log) {
        std::fprintf(log, "apex %.4f m  want %.4f m\n",
                     apex, Jumper::apexOf(jumper.takeoffSpeed(), jumper.cfg.gravity));
        std::fclose(log);
    }

    mesh.release();
    ground.release();
    pad.release();
    gfx.shutdown();
    win.destroy();
    return 0;
}
