// =============================================================================
//  body_balance_view.cpp - contact sheets of staying up, tripping, getting up.
//
//    body_balance_view.exe [scene ...] [-h 1.79 -m 73.7] [-s seed]
//
//  Writes build_body_balance\sheet_<scene>.png. No scene named = all of them.
//  The numbers are body_balance.cpp's; this is for the eye.
//
//  Build: node tools\phys\ctest.js body_balance_view --wx --dir build_body_balance
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_balance_view.cpp
//       src\body\Balance.cpp src\body\Stumble.cpp src\body\GetUp.cpp src\body\BalancePose.cpp src\body\ActiveBody.cpp src\body\BodyTypes.cpp
//       src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//       src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_balance_view.exe
// =============================================================================
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include "body_acro_sheet.h"
#include "body_balance_rig.h"

using namespace pm;

static HumanRig     g_meshRig;
static SkinMeshData g_mesh;
static BodySize     g_size = kBodies[1];
static uint32_t     g_seed = 7;

static void drawWorld(Sheet& sh, const StaticWorld& w, const Vec3& around) {
    for (int i = 0; i < w.count(); ++i) {
        const StaticShape& q = w.shape(i);
        const Vec3 col(0.62f, 0.60f, 0.56f);
        if (q.kind == StaticKind::Box) {                       // cut near: a face with a corner behind the lens is not drawn
            const Vec3 lo = maxV(q.c - q.h, around - Vec3(2.6f, 9, 2.6f)), hi = minV(q.c + q.h, around + Vec3(2.6f, 9, 2.6f));
            if (hi.x > lo.x && hi.z > lo.z) sh.box((lo + hi) * 0.5f, (hi - lo) * 0.5f, 0.0f, col);
        }
        else if (q.kind == StaticKind::Capsule) {
            const Vec3 c = (q.c + q.h) * 0.5f, h = (q.h - q.c) * 0.5f;
            sh.box(c, Vec3(std::fabs(h.x) + q.r, std::fabs(h.y) + q.r, std::fabs(h.z) + q.r), 0.0f, Vec3(0.75f, 0.35f, 0.2f));
        }
    }
}

struct Scene {
    const char* name;
    float yaw;                                  // camera
    std::vector<float> at;                      // s
    std::function<void(Person&, BodyStage&)> begin;
};

static void tripAt(Person& p, int gait) {
    BodyEvent e;
    if (!p.walkUntilTrip(6.0f, 1.0f / 60.0f, yawForward(p.ctrl.state().yaw), gait, e)) std::printf("  never tripped\n");
    std::printf("  %s part %s at %.2f %.2f %.2f, strength %.2f, going %.2f m/s\n", e.kind == BodyEventKind::Drop ? "missed" : "caught",
                partName(e.part), e.point.x, e.point.y, e.point.z, e.strength, p.ctrl.state().speed);
    p.trip(e);
}
// The front foot goes the moment it takes weight.
static void slipOn(Person& p, int gait, float strength) {
    BodyEvent e;
    e.kind = BodyEventKind::Slip;
    e.strength = strength;
    bool was[2] = { true, true };
    for (int i = 0; i < 600; ++i) {
        p.gait(1.0f / 60.0f, Vec3(0, 0, 1), gait);
        const BodySense s = senseFromPose(p.rig, p.phys, p.pose, p.prev, 1.0f / 60.0f, p.ctrl.state().pos.y);
        for (int f = 0; f < 2; ++f) {
            const PartSense& q = s.at(sided(Part::FootL, f));
            const bool down = std::fabs(q.vel.y) < 0.12f && lengthXZ(q.vel) < 0.4f && q.pos.y - s.groundY < 0.09f * p.rig.scale;
            if (down && !was[f] && i > 100) { e.part = sided(Part::FootL, f); e.point = q.pos; p.trip(e); return; }
            was[f] = down;
        }
    }
    std::printf("  never slipped\n");
}

int main(int argc, char** argv) {
    std::vector<std::string> want;
    StepRace::Tune tune;
    bool plan = false, trace = false, limbs = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-h")) g_size.h = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-m")) g_size.m = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-s")) g_seed = (uint32_t)std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-plan")) plan = true;   // what the muscles were told, not what they did
        else if (!std::strcmp(argv[i], "-trace")) trace = true;
        else if (!std::strcmp(argv[i], "-limbs")) trace = limbs = true;
        else if (!std::strcmp(argv[i], "-tune")) {              // path aid swing stance
            tune.path = (float)std::atof(argv[++i]);
            tune.aid = (float)std::atof(argv[++i]);
            tune.swing = (float)std::atof(argv[++i]);
            tune.stance = (float)std::atof(argv[++i]);
        }
        else want.push_back(argv[i]);
    }
    g_meshRig.build();
    MeshBuilder::buildCharacter(g_meshRig, g_mesh);

    const std::vector<float> steps = { 0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.65f, 0.8f, 1.0f, 1.2f, 1.5f, 2.0f };
    const std::vector<float> ups = { 0.0f, 0.4f, 0.6f, 0.8f, 1.0f, 1.2f, 1.4f, 1.6f, 1.8f, 2.0f, 2.2f, 2.4f, 2.6f, 2.8f, 3.1f, 3.5f };
    const std::vector<float> slow = { 0.0f, 0.8f, 1.6f, 2.0f, 2.4f, 2.8f, 3.2f, 3.6f, 4.0f, 4.4f, 4.8f, 5.2f, 5.6f, 6.2f, 6.8f, 7.5f };
    const float M = g_size.m / 73.7f;
    std::vector<Scene> scenes = {
        { "shove60", HALF_PI, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, 60 * M), 0.72f); } },
        { "shove100", HALF_PI, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, 100 * M), 0.72f); } },
        { "shove125", HALF_PI, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, 125 * M), 0.72f); } },
        { "shove180", HALF_PI, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, 180 * M), 0.72f); } },
        { "back100", HALF_PI, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, -100 * M), 0.72f); } },
        { "side100", 0.0f, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(100 * M, 0, 0), 0.72f); } },
        { "wall", HALF_PI + 0.0f, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, 150 * M), 0.72f); } },
        { "trip_walk", HALF_PI, steps, [&](Person& p, BodyStage&) { tripAt(p, 0); } },
        { "trip_jog", HALF_PI, steps, [&](Person& p, BodyStage&) { tripAt(p, 1); } },
        { "trip_run", HALF_PI, steps, [&](Person& p, BodyStage&) { tripAt(p, 2); } },
        { "stepdown", -HALF_PI, steps, [&](Person& p, BodyStage&) { tripAt(p, 0); } },
        { "ice_walk", HALF_PI, steps, [&](Person& p, BodyStage&) { slipOn(p, 0, 0.6f); } },
        { "ice_run", HALF_PI, steps, [&](Person& p, BodyStage&) { slipOn(p, 1, 1.0f); } },
        { "up_front", HALF_PI, ups, [&](Person& p, BodyStage&) { p.lay(90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_back", HALF_PI, ups, [&](Person& p, BodyStage&) { p.lay(-90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_left", HALF_PI, ups, [&](Person& p, BodyStage&) { p.lay(90, 90, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_right", HALF_PI, ups, [&](Person& p, BodyStage&) { p.lay(90, -90, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_lame", HALF_PI, ups, [&](Person& p, BodyStage&) { p.limp[1] = 0.8f; p.health = 60; p.lay(90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_back_lame", HALF_PI, ups, [&](Person& p, BodyStage&) { p.limp[1] = 0.8f; p.health = 60; p.lay(-90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_tired", HALF_PI, slow, [&](Person& p, BodyStage&) { p.strain = 0.95f; p.lay(-90, 0, 1.2f, 1.0f / 60.0f); p.rise(3.0f); } },
        { "up_weak", HALF_PI, slow, [&](Person& p, BodyStage&) { p.health = 12; p.lay(90, 0, 1.2f, 1.0f / 60.0f); p.rise(3.0f); } },
        { "up_arm", HALF_PI, ups, [&](Person& p, BodyStage&) { p.getup.setWeakArm(1, 0); p.lay(90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_hit", HALF_PI, ups, [&](Person& p, BodyStage&) { p.lay(90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "up_wall", HALF_PI, ups, [&](Person& p, BodyStage&) { p.lay(90, 0, 1.2f, 1.0f / 60.0f); p.rise(2.0f); } },
        { "rail", HALF_PI + 0.35f, steps, [&](Person& p, BodyStage&) { p.shove(Vec3(0, 0, 150 * M), 0.72f); } },
    };
    for (const Scene& sc : scenes) {
        bool on = want.empty();
        for (const std::string& w : want) on = on || w == sc.name;
        if (!on) continue;
        BodyStage st;
        st.build();
        Person p;
        const std::string n = sc.name;
        const Spot spot = n == "wall" ? st.wall : n == "up_wall" ? Spot{ st.wall.at + Vec3(0, 0, 0.1f), HALF_PI } : n == "rail" ? st.rail
                        : n.rfind("trip", 0) == 0 ? Spot{ st.kerb.at + Vec3(0, 0, n == "trip_walk" ? -1.0f : -4.0f), 0.0f }
                        : n == "stepdown" ? Spot{ st.kerb.at + Vec3(0, 0.15f, 3.2f), PI } : st.flat;
        p.init(st, g_size, spot, g_seed);
        p.balance.core().tune = p.stumble.core().tune = tune;
        p.walk(0.5f, 1.0f / 60.0f, Vec3(), 0);
        sc.begin(p, st);
        Sheet sh(4, ((int)sc.at.size() + 3) / 4, 420, 340);
        size_t next = 0;
        const float dt = 1.0f / 60.0f;
        {
            const StepRace& c = p.stood == &p.stumble.core().stand() ? p.stumble.core() : p.balance.core();
            std::printf("[%s]  speed %.2f of %.2f\n", sc.name, c.speedShare(), c.losingSpeed());
        }
        for (float t = 0.0f; next < sc.at.size(); t += dt) {
            if (t >= sc.at[next] - 1.0e-4f) {
                SheetCam cam;
                const Vec3 c = p.pose.worldPos[(size_t)p.rig.pelvis];
                cam.at = Vec3(c.x, spot.at.y + 0.75f, c.z);
                cam.yaw = sc.yaw;
                cam.dist = 3.9f;
                sh.cell((int)next, cam);
                sh.setGround([&](float x, float z) { (void)x; (void)z; return st.world.groundAt(x, z); });
                sh.ground(cam.at);
                drawWorld(sh, st.world, cam.at);
                sh.body(g_mesh, g_meshRig, plan && p.run && p.modeT > 0.0f ? p.goal.pose : p.pose, p.rig.scale);
                char b[80];
                const StepRace& c2 = p.stood == &p.stumble.core().stand() ? p.stumble.core() : p.balance.core();
                std::snprintf(b, sizeof b, "%.2f %s %d", t, bodyModeName(p.mode), c2.steps());
                sh.text(8, 8, b);
                std::printf("  %.2f %-8s steps %d  race x %.2f v %.2f  com v %.2f %.2f  hip %.2f  up %.2f push %.1f\n", t, bodyModeName(p.mode),
                            c2.steps(), c2.race().x, c2.race().v, p.sense.comVel.x, p.sense.comVel.z,
                            p.pose.worldPos[(size_t)p.rig.pelvis].y - spot.at.y, p.sense.up.y, c2.handPush());
                ++next;
            }
            if (n == "up_hit" && std::fabs(t - 2.45f) < dt * 0.5f) p.hitAgain(Vec3(140 * M, 0, 0));
            const Vec3 vWas = p.sense.comVel;
            p.frame(dt);
            if (trace && p.run == &p.getup) {
                const Vec3 hip = p.goal.pose.worldPos[(size_t)p.rig.pelvis], got = p.sense.at(Part::Pelvis).pos;
                static Vec3 hipWas, hipV;
                const Vec3 hv = (hip - hipWas) * (1.0f / dt);
                std::printf("    %.3f plan %.2f dv %.2f rise %.2f path %.2f hip want %.2f %.2f got %.2f %.2f miss %.3f up %.2f\n", t, length(hv - hipV), length(p.sense.comVel - vWas), p.getup.riseTime(), p.goal.path,
                            hip.y - spot.at.y, hip.z - spot.at.z, got.y - spot.at.y, got.z - spot.at.z, length(hip - got), p.sense.up.y);
                static Vec3 was[kPartCount], vel[kPartCount], rwas[kPartCount];
                static int seen = 0;
                float wp = 0, wr = 0, lag = 0;
                int ip = 0, ir = 0, il = 0;
                for (int i = 0; i < kPartCount; ++i) {          // what the plan jumps by, and what the body does
                    const Vec3 c = partCentre(p.rig, p.goal.pose, (Part)i), v = (c - was[i]) * (1.0f / dt);
                    if (length(v - vel[i]) > wp) { wp = length(v - vel[i]); ip = i; }
                    if (length(p.sense.part[i].vel - rwas[i]) > wr) { wr = length(p.sense.part[i].vel - rwas[i]); ir = i; }
                    if (length(c - p.sense.part[i].pos) > lag) { lag = length(c - p.sense.part[i].pos); il = i; }
                    was[i] = c; vel[i] = v; rwas[i] = p.sense.part[i].vel;
                }
                if (lag > 0.06f) std::printf("    LAG %.3f rise %.2f %s %.3f\n", t, p.getup.riseTime(), partName((Part)il), lag);
                if (++seen > 2 && (wp > 1.5f || wr > 2.5f)) std::printf("    JUMP %.3f rise %.2f plan %s %.2f  body %s %.2f com %.2f\n", t, p.getup.riseTime(), partName((Part)ip), wp, partName((Part)ir), wr, length(p.sense.comVel - vWas));
                if (limbs) for (int f = 0; f < 2; ++f) {
                    const Pose& g = p.goal.pose;
                    const Vec3 a = g.worldPos[(size_t)p.rig.foot[f]], k = g.worldPos[(size_t)p.rig.calf[f]], d = rotate(g.worldRot[(size_t)p.rig.foot[f]], Vec3(0, 0, 1));
                    std::printf("      leg%d t %.2f kind %d carry %.2f ankle %.3f %.3f %.3f knee %.3f %.3f %.3f footdir %.2f %.2f %.2f tuck %.2f\n", f, p.getup.poser().progress(2 + f), (int)p.getup.poser().goingTo(2 + f).kind,
                                p.getup.poser().carryOf(2 + f), a.x - spot.at.x, a.y - spot.at.y, a.z - spot.at.z, k.x - spot.at.x, k.y - spot.at.y, k.z - spot.at.z, d.x, d.y, d.z, p.getup.poser().tuck());
                }
                if (limbs) for (int h = 0; h < 2; ++h) {
                    const Pose& g = p.goal.pose;
                    const Vec3 a = partCentre(p.rig, g, sided(Part::HandL, h)), e = partCentre(p.rig, g, sided(Part::ForearmL, h));
                    const PartSense& ra = p.sense.at(sided(Part::HandL, h)), & re = p.sense.at(sided(Part::ForearmL, h));
                    std::printf("      arm%d t %.2f kind %d hand want %.2f %.2f %.2f real %.2f %.2f %.2f touch %d | fore want %.2f %.2f %.2f real %.2f %.2f %.2f touch %d\n", h, p.getup.poser().progress(h), (int)p.getup.poser().goingTo(h).kind,
                                a.x - spot.at.x, a.y - spot.at.y, a.z - spot.at.z, ra.pos.x - spot.at.x, ra.pos.y - spot.at.y, ra.pos.z - spot.at.z, ra.touching,
                                e.x - spot.at.x, e.y - spot.at.y, e.z - spot.at.z, re.pos.x - spot.at.x, re.pos.y - spot.at.y, re.pos.z - spot.at.z, re.touching);
                }
                hipWas = hip;
                hipV = hv;
                for (int f = 0; f < 2; ++f) {
                    const PartSense& q = p.sense.at(sided(Part::FootL, f));
                    const Vec3 w = partCentre(p.rig, p.goal.pose, sided(Part::FootL, f));
                    const auto pitch = [](const Quat& r) { return std::asin(clampf(-rotate(r, Vec3(0, 0, 1)).y, -1.0f, 1.0f)) * RAD2DEG; };
                    std::printf("        %s%c want y %.2f z %.2f pitch %4.0f | real y %.2f z %.2f pitch %4.0f touch %d hit %.1f\n", f == p.getup.lead() ? "lead " : "trail", f ? 'R' : 'L',
                                w.y - spot.at.y, w.z - spot.at.z, pitch(p.goal.pose.worldRot[(size_t)p.rig.foot[f]]),
                                q.pos.y - spot.at.y, q.pos.z - spot.at.z, pitch(q.rot), q.touching, q.hit);
                    const PartSense& c = p.sense.at(sided(Part::ShinL, f));
                    const PartSense& h = p.sense.at(sided(Part::ThighL, f));
                    const Vec3 cw = partCentre(p.rig, p.goal.pose, sided(Part::ShinL, f)), hw = partCentre(p.rig, p.goal.pose, sided(Part::ThighL, f));
                    std::printf("        %s shin want %.2f %.2f real %.2f %.2f pitch %4.0f/%4.0f touch %d hit %.1f | thigh want %.2f %.2f real %.2f %.2f touch %d hit %.1f\n", f == p.getup.lead() ? "lead " : "trail",
                                cw.y - spot.at.y, cw.z - spot.at.z, c.pos.y - spot.at.y, c.pos.z - spot.at.z, pitch(p.goal.pose.worldRot[(size_t)p.rig.calf[f]]), pitch(c.rot), c.touching, c.hit,
                                hw.y - spot.at.y, hw.z - spot.at.z, h.pos.y - spot.at.y, h.pos.z - spot.at.z, h.touching, h.hit);
                }
            }
        }
        const std::string f = std::string("build_body_balance/sheet_") + sc.name + (plan ? "_plan.png" : ".png");
        if (!sh.save(f.c_str())) std::printf("  could not write %s\n", f.c_str());
    }
    return 0;
}
