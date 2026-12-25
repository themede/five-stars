// =============================================================================
//  jump_sheet.cpp - contact sheets of jumps and drops, drawn on the processor.
//
//    jump_sheet.exe <out.png> <height m> <pace -1..2> <jump 0|1|2> [old] [stature] [fps] [yawDeg] [grip]
//
//  The frame of the game (jump_game.h), off a ledge or on the flat (height 0),
//  a cell every 1/15 s from just before he leaves the ground. jump 2 is a dive.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\jump_sheet.cpp
//       src\anim\Jump.cpp src\anim\HeroMotion.cpp src\anim\Vault.cpp src\anim\Locomotion.cpp src\anim\Knockdown.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Jumper.cpp src\game\Character.cpp
//       src\game\Physique.cpp src\body\AirBody.cpp src\body\Dive.cpp src\body\BodyTypes.cpp src\phys\Static.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\jump_sheet.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "jump_game.h"
#include "body_acro_sheet.h"

int main(int argc, char** argv) {
    if (argc < 5) { std::printf("jump_sheet <out.png> <height> <pace> <jump> [old] [stature] [fps] [yaw]\n"); return 2; }
    const float H = (float)std::atof(argv[2]);
    const int pace = std::atoi(argv[3]), jump = std::atoi(argv[4]);
    const bool old = argc > 5 && std::strcmp(argv[5], "old") == 0;
    const float tall = argc > 6 ? (float)std::atof(argv[6]) : 1.79f;
    const float fps = argc > 7 ? (float)std::atof(argv[7]) : 60.0f;
    const float view = argc > 8 ? (float)std::atof(argv[8]) * DEG2RAD : HALF_PI;

    const float x0 = 12.0f, z0 = -60.0f;              // not the origin
    const float room = pace < 0 ? 0.30f : pace == 0 ? 1.8f : pace == 1 ? 4.5f : 8.0f;
    Game g;
    g.phys = makePhysique(tall, 0.0f);
    g.newAir = !old;
    if (H > 0.0f) g.ground = [=](float, float z) { return z < z0 + room ? H : 0.0f; };
    g.init(Vec3(x0, 0, z0), 0);
    if (argc > 9) { g.traction = (float)std::atof(argv[9]); }          // ice is .14
    if (!old) g.jumper.cfg.windup = AirConfig().windup;

    HumanRig meshRig;
    meshRig.build();
    SkinMeshData mesh;
    MeshBuilder::buildCharacter(meshRig, mesh);

    const int cols = 9, rows = H > 5.0f ? 5 : 4;
    Sheet s(cols, rows, 260, 260);
    s.setGround(g.ground);
    const float dt = 1.0f / fps;
    bool pressed = false;
    float from = -1.0f, next = 0.0f;
    int n = 0;
    while (n < cols * rows && g.t < 14.0f) {
        const float along = g.hero.state().pos.z - z0;
        Move m;
        m.gait = std::max(pace, 0);
        if (g.t > 0.5f && !(pace < 0 && (H <= 0.0f || along > room))) m.dir = Vec3(0, 0, 1);
        const float lead = pace < 0 ? (H > 0.0f ? 0.05f : 0.0f) : 0.25f + 0.12f * (float)pace;
        const bool key = jump > 0 && !pressed && g.t > 0.5f && along >= (H > 0.0f || pace >= 0 ? room - lead : 0.0f);
        if (key) {
            pressed = true;
            if (jump == 1) m.jump = true;
            else g.air.dive(g.hero.state(), Vec3(0, 0, 1), g.pose);
        }
        g.step(m, dt);
        if (from < 0.0f && (key || along > room - 0.12f)) { from = g.t; next = g.t; }
        if (from >= 0.0f && g.t >= next - 1e-4f) {
            next += 1.0f / 15.0f;
            SheetCam c;
            const Vec3 p = g.pose.worldPos[(size_t)g.rig.pelvis];
            c.at = Vec3(p.x, g.hero.state().pos.y + 0.80f, p.z);
            c.yaw = view; c.dist = 3.9f; c.pitch = 0.10f;
            s.cell(n, c);
            s.ground(Vec3(p.x, 0, p.z), 3.0f);
            if (H > 0.0f) s.box(Vec3(x0, 0.5f * H - 0.01f, z0 + room - 5.0f), Vec3(3.0f, 0.5f * H, 5.0f), 0.0f, Vec3(0.55f, 0.36f, 0.32f));
            s.body(mesh, meshRig, g.pose, g.rig.scale);
            char b[64];
            std::snprintf(b, sizeof b, "%.2f %s", g.t - from, g.fall.active() ? "fall" : g.air.rolling() ? "roll" : g.air.owns() ? "hands" : g.jumper.airborne() ? "air" : "");
            s.text(6, 6, b);
            ++n;
        }
    }
    std::printf("%s: landed at %.2f m/s, %s, rolls %d hands %d trips %d, end speed %.2f\n", argv[1], g.landVy, airLandingName(g.landed), g.rolls, g.onHands, g.trips, g.hero.state().speed);
    return s.save(argv[1]) ? 0 : 1;
}
