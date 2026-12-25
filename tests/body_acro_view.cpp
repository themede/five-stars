// =============================================================================
//  body_acro_view.cpp - contact sheets of the moves a person makes on purpose.
//
//    body_acro_view.exe <move> [height mass]      writes build_body_acro\sheet_<move>.png
//
//  Moves: run, stand, crouch, prone, left, right, back, backright, land, slope,
//         kerb, small, big. No argument = all of them.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_acro_view.cpp
//       src\body\Dive.cpp src\body\Climb.cpp src\body\HoodSlide.cpp src\body\BodyTypes.cpp src\anim\Vault.cpp src\anim\Skeleton.cpp
//       src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_acro_view.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "body_acro_sheet.h"
#include "body_acro_lab.h"
#include "../src/body/Climb.h"
#include "../src/body/HoodSlide.h"

using namespace pm;

static LabMesh      g_mesh;
static std::string  g_dir = "build_body_acro/sheet_";

static std::string stamp(float t, const char* what) {
    char b[64];
    std::snprintf(b, sizeof b, "%.2f %s", t, what);
    return b;
}

struct Look { float yaw = HALF_PI, pitch = 0.10f, dist = 3.6f, up = -1.0f; };

static const Bonnet* g_bonnet = nullptr;    // drawn when there is one

template <class Step>
static void film(const char* name, const Someone& who, const AcroWorld& w, float seconds, int frames,
                 const Look& look, Sheet::HeightFn ground, Step step) {
    const int cols = 6;
    Sheet sh(cols, (frames + cols - 1) / cols, 300, 260);
    sh.setGround(ground);
    const float dt = 1.0f / 120.0f;
    const int every = std::max(1, (int)std::floor(seconds / dt / (float)(frames - 1) + 0.5f));
    Pose p = who.pose;
    std::string label = "start";
    int shot = 0;
    for (int i = 0; shot < frames; ++i) {
        if (i % every == 0) {
            SheetCam cam;
            const Vec3 c = acro::comOf(who.rig, p);
            cam.at = Vec3(c.x, w.height(c.x, c.z) + 0.62f, c.z);
            if (look.up >= 0.0f) cam.at.y = c.y + look.up;      // on a wall: with the body
            cam.yaw = look.yaw; cam.pitch = look.pitch; cam.dist = look.dist * (0.4f + 0.6f * who.rig.scale);
            sh.cell(shot, cam);
            sh.ground(cam.at, 3.0f);
            for (int b = 0; b < w.count; ++b)
                sh.box(w.boxes[b].center, w.boxes[b].half, 0.0f, Vec3(0.55f, 0.42f, 0.34f));
            if (g_bonnet) sh.box(g_bonnet->centre, g_bonnet->half, g_bonnet->yaw, Vec3(0.62f, 0.16f, 0.14f));
            sh.body(g_mesh.mesh, g_mesh.rig, p, who.rig.scale);
            sh.text(6, 6, stamp((float)i * dt, label.c_str()));
            ++shot;
        }
        label = step(dt, p);
    }
    const std::string path = g_dir + name + ".png";
    sh.save(path.c_str());
    std::printf("%s\n", path.c_str());
}

static void dive(const char* name, float h, float m, int gait, float dirDeg, bool low, bool prone,
                 const AcroWorld& w = AcroWorld(), Sheet::HeightFn ground = nullptr, Look look = Look(),
                 float yaw0 = 0.0f) {
    Someone who;
    who.init(h, m);
    who.ctrl.setGroundHeight(w.height(0, 0));
    const Vec3 dir = gait >= 0 ? acro::yawFwd(yaw0) : Vec3();
    who.go(1.63f, dir, gait < 0 ? 0 : gait, low);
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, Vec3(-ran.x, 0, -ran.z));
    Dive d;
    d.init(&who.rig, who.phys);
    DiveAsk a;
    a.from = &who.pose;
    a.vel = who.ctrl.state().velocity;
    a.yaw = who.ctrl.state().yaw;
    a.haveDir = true;
    a.dirYaw = a.yaw + dirDeg * DEG2RAD;
    a.crouch = who.ctrl.state().crouch;
    a.stayDown = prone;
    a.keepFacing = dirDeg != 0.0f;
    if (!d.begin(a, w)) { std::printf("%s: refused\n", name); return; }
    std::printf("%-10s in %.2f m/s total %.2f s\n", name, lengthXZ(a.vel), d.roll().total());
    film(name, who, w, d.roll().total(), 18, look, ground, [&](float dt, Pose& p) {
        d.update(dt, w, p);
        return std::string(rollPhaseName(d.roll().phase()));
    });
}

// A wall of the given height in front of somebody who runs up or stands.
struct ClimbShow {
    float wall = 1.30f;              // of stature
    int   gait = 2;
    float at = 0.55f;                // the feet, from the wall
    float depth = 3.0f;
    float along = 0.0f, alongFor = 0.0f;
    float hangFor = 0.0f;
    bool  up = true, drop = false;
    float seconds = 2.0f;
    int   frames = 18;
    float strain = 0.0f;
    float bottom = 0.0f;             // the wall starts this high
};
static void climb(const char* name, float h, float m, const ClimbShow& c, Look look = Look()) {
    Someone who;
    who.init(h, m);
    who.go(1.63f, c.gait >= 0 ? Vec3(0, 0, 1) : Vec3(), std::max(c.gait, 0));
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, Vec3(-ran.x, 0, -ran.z));
    VaultBox b;
    const float top = c.wall * h;
    b.half = Vec3(1.6f, 0.5f * (top - c.bottom), 0.5f * c.depth);
    b.center = Vec3(0, 0.5f * (top + c.bottom), c.at + 0.5f * c.depth);
    AcroWorld w; w.boxes = &b; w.count = 1;
    Climb cl;
    cl.init(&who.rig, who.phys);
    ClimbFitness fit; fit.strain = c.strain;
    cl.setFitness(fit);
    const Vec3 v = who.ctrl.state().velocity;
    const LedgeOffer o = findLedge(Vec3(), 0.0f, 0.0f, std::max(v.z, 0.0f), who.rig, who.phys, w, fit);
    if (!cl.begin(o, who.pose, v)) { std::printf("%s: refused\n", name); return; }
    float t = 0.0f;
    look.up = 0.12f;
    film(name, who, w, c.seconds, c.frames, look, nullptr, [&](float dt, Pose& p) {
        t += dt;
        ClimbInput in;
        in.along = t > 0.8f && t < 0.8f + c.alongFor ? c.along : 0.0f;
        in.up = c.up && t > c.hangFor;
        in.drop = c.drop && t > c.hangFor;
        cl.update(dt, in, p);
        return std::string(climbStageName(cl.stage()));
    });
    std::printf("%-10s in %.2f m/s end %s\n", name, lengthXZ(v), climbEndName(cl.end()));
}
static void lower(const char* name, float h, float m, float yaw0, Look look = Look()) {
    Someone who;
    who.init(h, m, Vec3(), yaw0);
    who.go(1.0f, Vec3(), 0);
    VaultBox b;
    b.half = Vec3(1.6f, 1.6f, 1.5f);
    b.center = Vec3(0, 1.6f, 1.5f - 0.35f);
    acro::shift(who.pose, who.rig, Vec3(0, 3.2f, 0));
    AcroWorld w; w.boxes = &b; w.count = 1;
    Climb cl;
    cl.init(&who.rig, who.phys);
    const LedgeOffer o = findLowering(Vec3(0, 3.2f, 0), yaw0, 3.2f, who.rig, w);
    if (!cl.begin(o, who.pose, Vec3())) { std::printf("%s: refused\n", name); return; }
    look.up = 0.12f;
    film(name, who, w, 3.0f, 18, look, nullptr, [&](float dt, Pose& p) {
        cl.update(dt, ClimbInput(), p);
        return std::string(climbStageName(cl.stage()));
    });
}

static void hood(const char* name, float h, float m, int gait, float angle, float car, const Look& look, float at = 1.15f) {
    Someone who;
    who.init(h, m);
    who.go(1.63f, Vec3(0, 0, 1), gait);
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, Vec3(-ran.x, 0, -ran.z));
    Bonnet b;
    b.half = Vec3(0.90f, 0.33f, 0.62f);
    b.yaw = HALF_PI + angle * DEG2RAD;
    b.vel = acro::yawFwd(b.yaw) * car;
    b.centre = Vec3(-b.vel.x * 0.35f, 0.53f, at + 0.90f);
    AcroWorld w;
    HoodSlide sl;
    sl.init(&who.rig, who.phys);
    const Vec3 v = who.ctrl.state().velocity;
    const BonnetOffer o = findBonnet(Vec3(), v, 0.0f, who.rig, b, w);
    if (!sl.begin(o, b, who.pose, v)) { std::printf("%s: refused\n", name); return; }
    std::printf("%-10s in %.2f m/s total %.2f s\n", name, lengthXZ(v), sl.total());
    g_bonnet = &b;
    film(name, who, w, sl.total(), 18, look, nullptr, [&](float dt, Pose& p) {
        b.centre += b.vel * dt;
        sl.update(dt, b, w, p);
        return std::string(hoodStageName(sl.stage()));
    });
    g_bonnet = nullptr;
}

static float downhill(void*, float, float z) { return -0.30f * std::max(z - 0.4f, 0.0f); }
static float uphill(void*, float, float z)   { return  0.30f * std::max(z - 0.4f, 0.0f); }
static float groundDown(float x, float z)    { return downhill(nullptr, x, z); }
static float groundUp(float x, float z)      { return uphill(nullptr, x, z); }

int main(int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    const float H = argc > 3 ? (float)std::atof(argv[2]) : 1.79f, M = argc > 3 ? (float)std::atof(argv[3]) : 73.7f;
    g_mesh.build();
    auto on = [&](const char* n) { return which.empty() || which == n; };
    const AcroWorld flat;
    Look front; front.yaw = 0.62f; front.dist = 3.8f;
    if (on("run"))    dive("run", H, M, 2, 0, false, false);
    if (on("runf"))   dive("runf", H, M, 2, 0, false, false, flat, nullptr, front);
    if (on("stand"))  dive("stand", H, M, -1, 0, false, false);
    if (on("crouch")) dive("crouch", H, M, -1, 0, true, false);
    if (on("prone"))  dive("prone", H, M, -1, 0, false, true);
    if (on("right"))  { Look l; l.yaw = PI; dive("right", H, M, -1, 90, false, false, flat, nullptr, l); }
    if (on("left"))   { Look l; l.yaw = PI; dive("left", H, M, -1, -90, false, false, flat, nullptr, l); }
    if (on("back"))   dive("back", H, M, -1, 180, false, false);
    if (on("backright")) dive("backright", H, M, -1, 135, false, false);
    if (on("jogback")) dive("jogback", H, M, 1, 180, false, false);
    if (on("slope")) {
        AcroWorld w; w.heightFn = downhill;
        dive("slope", H, M, 2, 0, false, false, w, groundDown);
    }
    if (on("uphill")) {
        AcroWorld w; w.heightFn = uphill;
        dive("uphill", H, M, 2, 0, false, false, w, groundUp);
    }
    if (on("kerb")) {
        VaultBox k; k.half = Vec3(20, 0.15f, 20); k.center = Vec3(0, 0, 23.4f);
        AcroWorld w; w.boxes = &k; w.count = 1;
        dive("kerb", H, M, 2, 0, false, false, w);
    }
    Look side; side.dist = 3.6f; side.pitch = 0.04f;
    Look rear; rear.yaw = PI; rear.dist = 3.6f; rear.pitch = 0.05f;
    Look quarter; quarter.yaw = PI - 0.75f; quarter.dist = 3.7f; quarter.pitch = 0.14f;
    if (on("climb"))  { ClimbShow c; climb("climb", H, M, c, side); }
    if (on("climbq")) { ClimbShow c; climb("climbq", H, M, c, quarter); }
    if (on("climbs")) { ClimbShow c; c.gait = -1; climb("climbs", H, M, c, side); }
    if (on("low"))    { ClimbShow c; c.wall = 0.70f; c.gait = 1; c.seconds = 1.5f; climb("low", H, M, c, side); }
    if (on("hang"))   { ClimbShow c; c.up = false; c.seconds = 2.4f; climb("hang", H, M, c, side); }
    if (on("hangb"))  { ClimbShow c; c.up = false; c.seconds = 2.4f; climb("hangb", H, M, c, rear); }
    if (on("free"))   { ClimbShow c; c.up = false; c.seconds = 2.4f; c.bottom = 2.0f; climb("free", H, M, c, side); }
    if (on("shimmy")) { ClimbShow c; c.up = false; c.along = 1; c.alongFor = 1.2f; c.seconds = 2.6f; climb("shimmy", H, M, c, rear); }
    if (on("lower"))  lower("lower", H, M, PI, side);
    if (on("lowerq")) lower("lowerq", H, M, PI, quarter);
    Look over; over.yaw = HALF_PI; over.dist = 3.9f; over.pitch = 0.22f;
    Look ahead; ahead.yaw = 0.7f; ahead.dist = 4.0f; ahead.pitch = 0.25f;
    if (on("hood"))   hood("hood", H, M, 2, 0, 0, over);
    if (on("hoodq"))  hood("hoodq", H, M, 2, 0, 0, ahead);
    if (on("hoodj"))  hood("hoodj", H, M, 1, 20, 3.0f, ahead);
    if (on("small")) dive("small", 1.55f, 46.0f, 2, 0, false, false);
    if (on("big"))   dive("big", 1.96f, 108.0f, 2, 0, false, false);
    return 0;
}
