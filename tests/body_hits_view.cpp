// =============================================================================
//  body_hits_view.cpp - looking at people being hit.
//
//    body_hits_view.exe <sheet> [out dir]
//
//  Sheets: flinch_<n> a fist, walking and standing; bullet_<n> a round. Each is
//  a row of moments from the side and a row from the front (body_hits_draw.h).
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_hits_view.cpp
//        src\body\HitReact.cpp src\body\BodyTypes.cpp
//        src\anim\Skeleton.cpp src\anim\Locomotion.cpp src\game\Character.cpp
//        src\game\Physique.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//        src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\body_hits_view.exe
// =============================================================================
#include <cstdio>
#include <cstring>
#include <string>
#include "body_hits_draw.h"
#include "body_hits_scene.h"

using namespace pm;

static HumanRig g_meshRig;
static SkinMeshData g_mesh;
static std::string g_out = "build_body_hits/sheets/";

static const Blow kPunch[] = {
    { "jaw hook from the right", BodyEventKind::Punch, Part::Head,  Vec3(0.055f, 0.03f, 0.085f), Vec3(-1.0f, 0.0f, -0.25f), 87.0f, 0 },
    { "jab to the face",         BodyEventKind::Punch, Part::Head,  Vec3(0.0f, 0.05f, 0.11f),   Vec3(0, 0, -1), 42.0f, 0 },
    { "stomach",                 BodyEventKind::Punch, Part::Belly, Vec3(0.02f, 0.04f, 0.12f),  Vec3(0, 0.05f, -1), 84.0f, 0 },
    { "right shoulder",          BodyEventKind::Punch, Part::Chest, Vec3(0.155f, 0.05f, 0.09f), Vec3(0, 0, -1), 84.0f, 0 },
    { "ribs from the left",      BodyEventKind::Punch, Part::Chest, Vec3(-0.18f, -0.10f, 0.02f), Vec3(1, 0, -0.1f), 84.0f, 0 },
};
static const Blow kRound[] = {
    { "9mm right side of the belly", BodyEventKind::Bullet, Part::Belly, Vec3(0.09f, 0.05f, 0.11f), Vec3(0, 0, -1), 14.0f, 520.0f },
    { "9mm left thigh",              BodyEventKind::Bullet, Part::ThighL, Vec3(0.0f, -0.17f, 0.10f), Vec3(0, 0, -1), 14.0f, 520.0f },
    { "9mm right upper arm",         BodyEventKind::Bullet, Part::UpperArmR, Vec3(0.0f, -0.12f, 0.07f), Vec3(0, 0, -1), 14.0f, 520.0f },
    { "5.56 left chest",             BodyEventKind::Bullet, Part::Chest, Vec3(-0.10f, 0.0f, 0.13f), Vec3(0, 0, -1), 20.0f, 1500.0f },
    { "9mm in the back",             BodyEventKind::Bullet, Part::Belly, Vec3(-0.06f, 0.06f, -0.12f), Vec3(0, 0, 1), 14.0f, 520.0f },
};

static void sheet(const std::string& name, const Blow& b, int gait, const float* when, int n, uint32_t seed) {
    Walker w;
    w.init(bodies3()[1], seed);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 260; ++i) w.step(dt, gait, true);
    const BodyEvent e = blowEvent(w, b);
    w.react.hit(w.pose, e);
    Sheet s(n, 2, 230, 400);
    int k = 0;
    float t = 0.0f;
    for (int i = 0; i < 4000 && k < n; ++i) {
        if (t + 1.0e-4f >= when[k]) {
            char lab[48];
            std::snprintf(lab, sizeof(lab), "%.2f", t);
            const Vec3 p = w.pose.worldPos[(size_t)w.rig.root] + Vec3(0, 0.92f, 0.05f);
            for (int v = 0; v < 2; ++v) {
                s.begin(k + v * n, lab);
                s.camera(p + (v == 0 ? Vec3(4.3f, 0.35f, 0.9f) : Vec3(-0.9f, 0.35f, 4.3f)), p, 0.46f);
                s.ground(0.0f, p, 5.0f);
                s.body(g_mesh, g_meshRig, w.rig, w.pose);
                if (k < 2) s.rod(e.point - normalize(e.impulse) * 0.45f, e.point, 0.008f, Vec3(0.9f, 0.1f, 0.1f));
                for (int q = 0; q < w.react.wounds(); ++q) {
                    Vec3 at, nn;
                    w.react.woundAt(w.pose, q, at, nn);
                    s.dot3(at, 0.014f, Vec3(0.75f, 0.0f, 0.0f));
                }
            }
            ++k;
        }
        w.step(dt, gait, true);
        t += dt;
    }
    const std::string path = g_out + name + ".png";
    std::printf("%s %s\n", s.save(path.c_str()) ? "wrote" : "COULD NOT WRITE", path.c_str());
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "all";
    if (argc > 2) g_out = std::string(argv[2]) + "/";
    g_meshRig.build();
    MeshBuilder::buildCharacter(g_meshRig, g_mesh);
    const float early[8] = { 0.0f, 0.05f, 0.10f, 0.18f, 0.30f, 0.50f, 0.80f, 1.40f };
    const float late[8]  = { 0.0f, 0.06f, 0.14f, 0.26f, 0.45f, 0.80f, 1.60f, 3.20f };
    for (int i = 0; i < 5; ++i) {
        const std::string n = "flinch_" + std::to_string(i);
        if (what == "all" || what == "flinch" || what == n) sheet(n, kPunch[i], i == 1 || i == 3 ? 0 : -1, early, 8, 11u + (uint32_t)i);
    }
    for (int i = 0; i < 5; ++i) {
        const std::string n = "bullet_" + std::to_string(i);
        if (what == "all" || what == "bullet" || what == n) sheet(n, kRound[i], 0, late, 8, 21u + (uint32_t)i);
    }
    return 0;
}
