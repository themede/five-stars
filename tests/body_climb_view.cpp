// =============================================================================
//  body_climb_view.cpp - contact sheets of a body on a wall, drawn on the
//  processor (body_acro_sheet.h), for looking at Climb without the game.
//
//    body_climb_view.exe <out.png> [name=value ...]
//      body=0..2        1.55, 1.79, 1.96 m
//      wall=1.30        of his height; or metres when over 1.6
//      gait=-1..2       stand, walk, jog, sprint       at=0.55  feet to the wall
//      view=side|back|quarter|front|top                dist=3.4
//      from=0 to=2.4 n=18 cols=6                       seconds, frames
//      hang=0           s in the hang before going up  (99: never)
//      along=0 for=1    hand after hand                drop=-1  s after the catch
//      depth=3 bottom=0 lower=0|1  yaw=180             down over the edge
//      cw=300 ch=340    one cell
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_climb_view.cpp
//       src\body\Dive.cpp src\body\Climb.cpp src\body\BodyTypes.cpp src\anim\Vault.cpp src\anim\Skeleton.cpp
//       src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_climb_view.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include "body_acro_sheet.h"
#include "body_acro_lab.h"
#include "../src/body/Climb.h"

using namespace pm;

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("body_climb_view <out.png> [name=value ...]\n"); return 2; }
    std::map<std::string, std::string> a;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        const size_t e = s.find('=');
        if (e != std::string::npos) a[s.substr(0, e)] = s.substr(e + 1);
    }
    const auto num = [&](const char* k, float d) { return a.count(k) ? (float)std::atof(a[k].c_str()) : d; };
    static const float kH[3] = { 1.55f, 1.79f, 1.96f }, kM[3] = { 46.0f, 73.7f, 108.0f };
    const int body = (int)num("body", 1), gait = (int)num("gait", -1);
    const float H = kH[body], wall = num("wall", 1.30f), top = wall > 1.6f ? wall : wall * H;
    LabMesh mesh;
    mesh.build();
    Someone who;
    const bool lower = num("lower", 0) > 0;
    const float yaw0 = lower ? num("yaw", 180.0f) * DEG2RAD : 0.0f;
    who.init(H, kM[body], Vec3(), yaw0);
    who.go(1.63f, gait >= 0 && !lower ? Vec3(0, 0, 1) : Vec3(), std::max(gait, 0));
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, Vec3(-ran.x, lower ? top : 0.0f, -ran.z));
    const float depth = num("depth", 3.0f), bottom = num("bottom", 0.0f), at = lower ? -num("at", 0.35f) : num("at", 0.55f);
    VaultBox b;
    b.half = Vec3(1.6f, 0.5f * (top - bottom), 0.5f * depth);
    b.center = Vec3(0, 0.5f * (top + bottom), at + 0.5f * depth);
    AcroWorld w; w.boxes = &b; w.count = 1;
    Climb cl;
    cl.init(&who.rig, who.phys);
    const Vec3 v = who.ctrl.state().velocity;
    const LedgeOffer o = lower ? findLowering(Vec3(0, top, 0), yaw0, top, who.rig, w)
                               : findLedge(Vec3(), 0.0f, 0.0f, std::max(v.z, 0.0f), who.rig, who.phys, w);
    if (!cl.begin(o, who.pose, v)) { std::printf("refused\n"); return 1; }

    const float from = num("from", 0.0f), to = num("to", 2.4f);
    const int n = (int)num("n", 18), cols = (int)num("cols", 6);
    Sheet sh(cols, (n + cols - 1) / cols, (int)num("cw", 300), (int)num("ch", 340));
    const std::string view = a.count("view") ? a["view"] : "side";
    const float dt = 1.0f / 120.0f;
    float t = 0.0f, caught = -1.0f;
    Pose p = who.pose;
    int shot = 0;
    while (shot < n) {
        if (t + 1.0e-4f >= from + (to - from) * (float)shot / (float)std::max(n - 1, 1)) {
            SheetCam cam;
            const Vec3 c = acro::comOf(who.rig, p);
            cam.at = Vec3(c.x, c.y + 0.15f, c.z);
            cam.dist = num("dist", 3.4f) * (0.4f + 0.6f * who.rig.scale);
            cam.yaw = view == "back" ? PI : view == "quarter" ? PI - 0.75f : view == "front" ? 0.45f : HALF_PI;
            cam.pitch = view == "top" ? 1.0f : view == "front" ? 0.5f : view == "side" ? 0.02f : 0.12f;
            sh.cell(shot, cam);
            sh.ground(cam.at, 3.0f);
            sh.box(b.center, b.half, 0.0f, Vec3(0.55f, 0.42f, 0.34f));
            sh.body(mesh.mesh, mesh.rig, p, who.rig.scale);
            char s[64];
            std::snprintf(s, sizeof s, "%.2f %s", t, climbStageName(cl.stage()));
            sh.text(6, 6, s);
            ++shot;
        }
        t += dt;
        if (caught < 0.0f && (cl.stage() == ClimbStage::Hang || cl.stage() == ClimbStage::Pull)) caught = t;
        const float held = caught < 0.0f ? -1.0f : t - caught;
        ClimbInput in;
        in.up = held >= num("hang", 0.0f);
        in.along = held >= 0.2f && held < 0.2f + num("for", 1.0f) ? num("along", 0.0f) : 0.0f;
        in.drop = num("drop", -1.0f) >= 0.0f && held >= num("drop", -1.0f);
        cl.update(dt, in, p);
    }
    sh.save(argv[1]);
    std::printf("%s: lip %.2f m, in at %.2f m/s, ends %s\n", argv[1], top, lengthXZ(v), climbEndName(cl.end()));
    return 0;
}
