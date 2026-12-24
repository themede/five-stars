// =============================================================================
//  body_hits_body_view.cpp - looking at bodies that have lost their strength or
//  met a car. Same sheets as body_hits_view, drawn on the CPU.
//
//    body_hits_body_view.exe <sheet or group> [out dir]
//
//  Groups: collapse, car
//    body_hits_body_view.exe road <road> <body> <fps 0..2> <k>    one case of body_hits car
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_hits_body_view.cpp
//        src\body\HitReact.cpp src\body\Collapse.cpp src\body\CarHit.cpp src\body\BodyTypes.cpp src\body\ActiveBody.cpp
//        src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp src\body\Tumble.cpp src\body\AirReact.cpp src\body\Dive.cpp
//        src\body\Balance.cpp src\body\BalancePose.cpp src\anim\Knockdown.cpp src\anim\Vault.cpp src\game\CarContact.cpp
//        src\anim\Skeleton.cpp src\anim\Locomotion.cpp src\game\Character.cpp
//        src\game\Physique.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//        src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//        src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\body_hits_body_view.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include "body_hits_draw.h"
#include "body_hits_body.h"
#include "body_hits_car.h"

using namespace pm;

static HumanRig g_meshRig;
static SkinMeshData g_mesh;
static std::string g_out = "build_body_hits/sheets/";

static void drawStage(Sheet& s, const BodyStage& st, const Vec3& mid) {
    s.ground(st.origin.y, mid, 5.0f);
    for (int i = 0; i < st.world.count(); ++i) {
        const StaticShape& h = st.world.shape(i);
        if (h.kind == StaticKind::Tri) continue;
        if (h.lo.x > mid.x + 4.0f || h.hi.x < mid.x - 4.0f || h.lo.z > mid.z + 4.0f || h.hi.z < mid.z - 4.0f) continue;
        const Vec3 col = (i & 1) ? Vec3(0.62f, 0.60f, 0.56f) : Vec3(0.68f, 0.66f, 0.62f);
        if (h.kind == StaticKind::Capsule) s.rod(h.c, h.h, h.r, Vec3(0.35f, 0.37f, 0.40f));
        else s.box(h.c, h.h, h.kind == StaticKind::OBox ? h.q : Quat::identity(), col);
    }
}

struct Look { float side = 1.0f, dist = 4.6f, lift = 1.3f, turn = 0.15f; };

// Two rows of moments of one falling body: from its side and from its front.
static void sheet(const std::string& name, BodyStage& st, Falling& f, const std::vector<float>& when, Look look,
                  const std::function<void(float)>& tick = nullptr) {
    const int n = (int)when.size();
    Sheet s(n, 2, 230, 330);
    const float yaw = quatYawOf(f.pose.worldRot[(size_t)f.w.rig.root]);
    Vec3 focus = f.pose.worldPos[(size_t)f.w.rig.pelvis];
    int k = 0;
    while (k < n) {
        if (f.t + 1.0e-4f >= when[(size_t)k]) {
            const Vec3 p = f.pose.worldPos[(size_t)f.w.rig.pelvis];
            focus = lerp(focus, Vec3(p.x, std::max(p.y, f.body.sense().groundY + 0.45f), p.z), 0.8f);
            char lab[64];
            std::snprintf(lab, sizeof(lab), "%.2f%s", f.t, f.body.asleep() ? " SLEEP" : "");
            for (int v = 0; v < 2; ++v) {
                const float a = yaw + (v == 0 ? PI * 0.5f * look.side + look.turn : 0.25f);
                s.begin(k + v * n, lab);
                s.camera(focus + Vec3(std::sin(a) * look.dist, look.lift, std::cos(a) * look.dist), focus, 0.46f);
                drawStage(s, st, focus);
                s.body(g_mesh, g_meshRig, f.w.rig, f.pose);
            }
            ++k;
            if (k >= n) break;
        }
        if (tick) tick(f.t);
        f.step();
    }
    const std::string path = g_out + name + ".png";
    std::printf("%s %s   kind %d fade wall %d  deepest %.3f joint %.3f\n", s.save(path.c_str()) ? "wrote" : "COULD NOT WRITE", path.c_str(),
                (int)f.col.kind(), f.col.onWall() ? 1 : 0, f.deepest, f.joint);
}

static void drawCar(Sheet& s, const CarBoxes& car) {
    CarSkinShape sh[CarRam::kMaxShapes];
    const int n = car.skin(sh, CarRam::kMaxShapes);
    for (int i = 0; i < n; ++i) {
        const CarPart p = sh[i].part;
        const Vec3 col = p == CarPart::Windscreen ? Vec3(0.16f, 0.20f, 0.24f) : p == CarPart::Bumper ? Vec3(0.18f, 0.18f, 0.19f)
                       : p == CarPart::Mirror ? Vec3(0.12f, 0.12f, 0.12f) : Vec3(0.55f, 0.13f, 0.11f);
        s.box(sh[i].c, sh[i].half, sh[i].q, col);
    }
}

// The same two rows for somebody a car meets; the times count from the touch.
static void carSheet(const std::string& name, BodyStage& st, Struck& f, const std::vector<float>& when, Look look, float second = 0.45f) {
    const int n = (int)when.size();
    Sheet s(n, 2, 250, 300);
    int k = 0;
    Vec3 focus = f.pose.worldPos[(size_t)f.w.rig.pelvis];
    while (k < n && f.t < 12.0f) {
        const float now = f.since >= 0.0f ? f.since : f.mode == BodyMode::Animated ? -std::min(f.hit.timeToContact(), 1.0f) : -0.001f;
        if (now + 1.0e-4f >= when[(size_t)k]) {
            const Vec3 p = f.pose.worldPos[(size_t)f.w.rig.pelvis];
            focus = Vec3(p.x, std::max(p.y * 0.6f + 0.35f, 0.55f), p.z);
            char lab[64];
            std::snprintf(lab, sizeof(lab), "%.2f %s", now, bodyModeName(f.mode));
            for (int v = 0; v < 2; ++v) {
                const float a = v == 0 ? PI * 0.5f * look.side + look.turn : second;
                s.begin(k + v * n, lab);
                s.camera(focus + Vec3(std::sin(a) * look.dist, look.lift, std::cos(a) * look.dist), focus, 0.52f);
                drawStage(s, st, focus);
                drawCar(s, f.car);
                s.body(g_mesh, g_meshRig, f.w.rig, f.pose);
            }
            ++k;
            if (k >= n) break;
        }
        f.step();
    }
    const std::string path = g_out + name + ".png";
    std::printf("%s %s\n   %s  leg %.3f on %s, head %.3f on %s at %.1f m/s, thrown %.1f m, car lost %.1f%%, high %.2f, top %.1f, part %.1f, deep %.3f joint %.2f %s, press %.0f N\n",
                s.save(path.c_str()) ? "wrote" : "COULD NOT WRITE", path.c_str(), f.trail.c_str(), f.legAfter(), carPartName(f.legOn), f.headAfter(), carPartName(f.headOn),
                f.headV, f.thrown(), 100.0f * f.carLost / f.carV0, f.high, f.top, f.worstPart, f.deepest, f.joint, partName(f.jointWho), f.press);
    for (const BodyHitImpact& b : f.blows) std::printf("      %-10s %6.0f J  %.1f m/s\n", partName(b.part), b.energy, b.speed);
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "all";
    if (argc > 2 && what != "road") g_out = std::string(argv[2]) + "/";
    g_meshRig.build();
    MeshBuilder::buildCharacter(g_meshRig, g_mesh);
    const float dt = 1.0f / 60.0f;
    const auto wanted = [&](const char* group, const std::string& n) { return what == "all" || what == group || what == n; };
    const std::vector<float> times = { 0.0f, 0.15f, 0.30f, 0.50f, 0.70f, 0.95f, 1.30f, 1.80f, 3.0f };

    for (int i = 0; i < 9; ++i) {
        const std::string n = "collapse_" + std::to_string(i);
        if (!wanted("collapse", n)) continue;
        BodyStage st;
        st.build();
        st.phys.maxStepsPerFrame = 12;
        std::unique_ptr<Falling> f(new Falling);
        f->init(st, bodies3()[1], 31u + (uint32_t)i);
        Look look;
        switch (i) {
        case 0: f->walk(st.flat.at, 0, -1, dt); f->die(Part::Head, 500.0f); break;
        case 1: f->walk(st.flat.at, 0, 0, dt);  f->die(Part::Head, 500.0f); break;
        case 2: f->walk(st.flat.at, 0, -1, dt); f->shoot(Blow{ "", BodyEventKind::Bullet, Part::Belly, Vec3(0.09f, 0.05f, 0.11f), Vec3(0, 0, -1), 14.0f, 520.0f }); break;
        case 3: f->walk(st.flat.at, 0, -1, dt); f->die(Part::Chest, 500.0f, Vec3(0, 0, -12)); break;
        case 4: f->walk(st.flat.at, 0, 0, dt);  f->die(Part::Chest, 500.0f); break;
        case 5: f->walk(st.wall.at + Vec3(0, 0, 0.28f), PI, -1, dt); f->shoot(Blow{ "", BodyEventKind::Bullet, Part::Chest, Vec3(-0.08f, 0.0f, 0.13f), Vec3(0, 0, -1), 14.0f, 520.0f }); look.turn = -0.75f; break;
        case 6: f->walk(st.kerb.at + Vec3(0, 0, 1.05f), 0, 0, dt); f->die(Part::Belly, 500.0f); break;
        case 7: f->walk(st.stepsTop.at + Vec3(0, 0, 0.30f), 0, 0, dt); f->die(Part::Belly, 500.0f); break;
        default: f->walk(st.flat.at, 0, -1, dt); f->faint(); break;
        }
        std::vector<float> w = times;
        if (i == 8) w = { 0.0f, 0.3f, 0.5f, 0.7f, 0.95f, 1.3f, 2.5f, 3.4f, 4.2f };
        if (i == 7) w = { 0.0f, 0.3f, 0.5f, 0.75f, 1.0f, 1.4f, 1.8f, 2.6f, 4.0f };
        Falling* pf = f.get();
        sheet(n, st, *f, w, look, [pf, i](float t) { if (i == 8 && t >= 2.6f && !pf->conscious) pf->wakeUp(); });
    }
    if (what == "road" && argc > 5) {
        const int rd = std::atoi(argv[2]), bi = std::atoi(argv[3]), fi = std::atoi(argv[4]), kk = std::atoi(argv[5]);
        const float step[3] = { 1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 144.0f };
        BodyStage st;
        float warm = 1.6f;
        const Street s = roadCase((Road)rd, roadSeed(bi, kk), st, warm);
        st.build();
        std::unique_ptr<Struck> k(new Struck);
        k->init(st, bodies3()[bi], roadSeed(bi, kk));
        k->setup(s, step[fi], warm);
        if (argc > 6) {                                   // numbers instead of a picture
            for (float t = 0; t < 4.5f && k->since < 1.6f; t += step[fi]) {
                k->step();
                if (k->since < 0.0f) continue;
                const BodySense& b = k->body.sense();
                std::printf("%.3f %-9s up %.2f hip %.2f com %.2f %.2f v %.2f %.2f %.2f car %.2f off %.2f push %.0f feet %d on", k->since, bodyModeName(k->mode), b.up.y, b.at(Part::Pelvis).pos.y - b.groundY,
                            b.com.z - k->carPos.z - k->s.build.halfLength, b.comAbove, b.comVel.x, b.comVel.y, b.comVel.z, k->carVel.z, k->ram.sinceTouch(&k->body), k->ram.pushing(), b.feetDown);
                const CarTouchState* T = k->ram.touches(&k->body);
                for (int p = 0; T && p < kPartCount; ++p) if (T[p].now) std::printf(" %s:%d", partName((Part)p), (int)T[p].last);
                const float nose = k->carPos.z + k->s.build.halfLength;
                std::printf(" | goal pel %.2f y %.2f pel %.2f feet %.2f %.2f path %.2f aid %.2f aidV %.2f\n", k->goal.pose.worldPos.empty() ? 0.0f : k->goal.pose.localPos[(size_t)k->w.rig.root].z + k->goal.pose.localPos[(size_t)k->w.rig.pelvis].z - nose, k->goal.pose.localPos[(size_t)k->w.rig.root].y + k->goal.pose.localPos[(size_t)k->w.rig.pelvis].y,
                            b.at(Part::Pelvis).pos.z - nose, b.at(Part::FootL).pos.z - nose, b.at(Part::FootR).pos.z - nose, k->goal.path, k->goal.aid, k->goal.aidVel.z);
            }
            return 0;
        }
        Look look;
        look.dist = 5.5f;
        look.lift = 1.2f;
        const std::vector<float> slow = { -0.1f, 0.0f, 0.1f, 0.2f, 0.3f, 0.45f, 0.6f, 0.9f, 1.3f, 2.2f }, fast = { -0.1f, 0.0f, 0.05f, 0.1f, 0.15f, 0.25f, 0.45f, 0.8f, 1.4f, 2.6f };
        carSheet("road_" + std::to_string(rd) + "_" + std::to_string(bi) + "_" + std::to_string(fi) + "_" + std::to_string(kk), st, *k,
                 rd == 2 || rd == 4 ? slow : fast, look, rd == 4 ? 2.3f : 0.45f);
        return 0;
    }
    const std::vector<float> crash = { -0.10f, 0.0f, 0.05f, 0.10f, 0.15f, 0.25f, 0.45f, 0.80f, 1.40f, 3.0f };
    for (int i = 0; i < 9; ++i) {
        const std::string n = "car_" + std::to_string(i);
        if (!wanted("car", n)) continue;
        BodyStage st;
        if (i == 6) st.addBox(Vec3(0, 1.5f, 1.05f), Vec3(4.0f, 1.5f, 0.2f));
        st.build();
        std::unique_ptr<Struck> k(new Struck);
        k->init(st, bodies3()[i == 7 ? 0 : i == 8 ? 2 : 1], 71u + (uint32_t)i);
        Street s;
        std::vector<float> w = crash;
        Look look;
        look.dist = 6.0f;
        look.lift = 1.2f;
        switch (i) {
        case 0: break;                                                            // 40, crossing
        case 1: s.kmh = 50.0f; s.face = PI; s.gait = -1; s.sees = true; break;    // 50, faces it, sees it
        case 2: s.kmh = 10.0f; s.sees = true; s.brakeAfter = 0.1f; w = { -0.2f, 0.0f, 0.1f, 0.2f, 0.35f, 0.5f, 0.8f, 1.2f, 1.8f, 2.6f }; look.dist = 5.0f; break;
        case 3: s.kmh = 50.0f; s.brakeAfter = -1.0f; break;                       // does not brake: over the roof
        case 4: s.kmh = 40.0f; s.across = 1.20f; s.gait = -1; s.face = 0.0f; s.brakeAfter = -1.0f; break;    // the mirror
        case 5: s.kmh = 40.0f; s.across = 0.62f; break;                           // the corner
        case 6: s.kmh = 9.0f; s.face = PI; s.gait = -1; s.push = 1.5f; s.brakeAfter = 1.2f; w = { -0.2f, 0.0f, 0.1f, 0.2f, 0.35f, 0.5f, 0.8f, 1.2f, 1.8f, 2.6f }; break;    // against a wall
        case 7: s.kmh = 40.0f; s.face = PI * 0.5f; break;
        default: s.kmh = 40.0f; s.face = -PI * 0.5f; break;
        }
        k->setup(s, dt);
        carSheet(n, st, *k, w, look, i == 6 ? 2.3f : 0.45f);
    }
    return 0;
}
