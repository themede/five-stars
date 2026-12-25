// =============================================================================
//  body_fall_view.cpp - contact sheets of falling, on the real body.
//
//    body_fall_view.exe [scene ...] [-h 1.55 -m 46] [-seed 3] [-rest]
//
//  Writes build_body_fall\fall_<scene>.png. No names = all of them. The numbers
//  are body_fall.cpp's; this is what the eye is for.
//
//  Build: node tools\phys\ctest.js body_fall_view --wx --dir build_body_fall
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_fall_view.cpp
//       src\body\ActiveBody.cpp src\body\BodyTypes.cpp src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp
//       src\body\Tumble.cpp src\body\AirReact.cpp src\body\Dive.cpp
//       src\anim\Skeleton.cpp src\anim\Vault.cpp src\game\Physique.cpp src\game\Character.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_fall_view.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>
#include "body_fall_rig.h"
#include "body_acro_sheet.h"

using namespace pm;

static HumanRig     g_meshRig;
static SkinMeshData g_mesh;

struct Scene {
    const char* name;
    Spot BodyStage::* spot;
    Vec3  v;                 // starting speed
    float yaw;               // facing against +Z
    Vec3  J;                 // N s on the chest at the start
    BodyMode mode;
    std::vector<float> at;   // s
    float camYaw;
    float dist = 3.6f;
    float health = 100.0f;
    float spin = 0.0f;       // N s sideways on one shoulder: turns the body as it falls
};

static float topAt(const StaticWorld& w, float x, float z) {
    float y = 0.0f;
    for (int i = 0; i < w.count(); ++i) {
        const StaticShape& s = w.shape(i);
        if (s.kind == StaticKind::Capsule || x < s.lo.x || x > s.hi.x || z < s.lo.z || z > s.hi.z) continue;
        if (s.kind == StaticKind::Box) y = std::max(y, s.hi.y);
        else if (s.kind == StaticKind::OBox) {
            const Vec3 n = rotate(s.q, Vec3(0, 1, 0)), p = s.c + n * s.h.y;
            const float t = p.y - ((x - p.x) * n.x + (z - p.z) * n.z) / n.y;
            if (t > s.lo.y && t < s.hi.y + 0.001f) y = std::max(y, t);
        }
    }
    return y;
}

static void run(const Scene& sc, const Physique& ph, uint32_t seed) {
    auto st = std::make_unique<BodyStage>();
    st->build();
    auto f = std::make_unique<Faller>();
    Spot at = (*st).*(sc.spot);
    if (sc.mode == BodyMode::Air) at.at.z += BodyStage::kEdgeZ + 0.30f;      // already off the edge
    f->place(*st, ph, at, sc.v, seed, sc.yaw);
    f->person(sc.health);
    BodyEvent why;
    why.kind = sc.mode == BodyMode::Air ? BodyEventKind::Drop : BodyEventKind::Push;
    why.impulse = sc.J;
    const float m = ph.mass / kRefMass;
    if (lengthSq(sc.J) > 0.0f) f->body.impulse(Part::Chest, sc.J * m, f->body.sense().at(Part::Chest).pos);
    if (sc.spin != 0.0f) f->body.impulse(Part::UpperArmL, rotate(Quat::rotY(sc.yaw), Vec3(0, 0, sc.spin * m)), f->body.sense().at(Part::UpperArmL).pos);
    f->start(sc.mode, why);
    const int n = (int)sc.at.size(), cols = 4;
    Sheet sheet(cols, (n + cols - 1) / cols, 440, 330);
    const float dt = 1.0f / 60.0f;
    const bool ramp = sc.spot == &BodyStage::slope35 || sc.spot == &BodyStage::slope10;
    int next = 0;
    std::string log;
    for (int i = 0; next < n; ++i) {
        const float t = (float)i * dt;
        while (next < n && t >= sc.at[(size_t)next] - 1.0e-4f) {
            const BodySense& s = f->body.sense();
            f->body.writePose(f->pose);
            SheetCam c;
            c.at = Vec3(s.com.x, std::max(s.com.y - 0.15f, s.groundY + 0.35f), s.com.z);
            c.yaw = sc.camYaw; c.pitch = 0.20f; c.dist = sc.dist;
            sheet.cell(next, c);
            const StaticWorld& w = st->world;
            const auto top = [&w](float x, float z) { return topAt(w, x, z); };
            if (ramp) sheet.setGround(top); else sheet.setGround(nullptr);
            sheet.ground(c.at, 4.0f);
            if (!ramp)
                for (int k = 0; k < w.count(); ++k) {
                    const StaticShape& q = w.shape(k);
                    if (q.kind == StaticKind::Box && lengthXZ(q.c - s.com) < 7.0f)
                        sheet.box(q.c, q.h, 0.0f, Vec3(0.62f, 0.58f, 0.50f));
                }
            sheet.setGround(top);
            sheet.body(g_mesh, g_meshRig, f->pose, f->rig.scale);
            for (int h = 0; h < 2; ++h)
                if (f->goal.reach[h].weight > 0.05f) sheet.dot3(f->goal.reach[h].at, h ? Vec3(1, 0.2f, 0.1f) : Vec3(0.1f, 0.3f, 1), 3);
            char b[96];
            std::snprintf(b, sizeof b, "%.2f %s v%.1f", t, bodyModeName(f->mode), length(s.comVel));
            sheet.text(6, 6, b);
            ++next;
        }
        if (next < n) f->tick(dt);
    }
    const std::string path = std::string("build_body_fall/fall_") + sc.name + ".png";
    sheet.save(path.c_str());
    char b[400];
    std::snprintf(b, sizeof b, "%-10s %-34s hands %.2f knee %.2f pelvis %.2f chest %.2f head %.2f | head %.1f chest %.1f m/s | deep %.0f mm joint %.1f deg rest %.2f",
                  sc.name, f->trail.c_str(), f->hands(), std::min(f->first(Part::ShinL), f->first(Part::ShinR)),
                  f->first(Part::Pelvis), f->first(Part::Chest), f->first(Part::Head), f->part[3].speed, f->part[2].speed,
                  f->deepest * 1000.0f, f->joint * RAD2DEG, f->restAt);
    std::printf("%s\n", b);
}

// Twelve seeds of one fall as they lie, from above: no two may be alike.
static void runRest(const Scene& sc, const Physique& ph) {
    Sheet sheet(6, 2, 293, 330);
    for (int k = 0; k < 12; ++k) {
        auto st = std::make_unique<BodyStage>();
        st->build();
        auto f = std::make_unique<Faller>();
        f->place(*st, ph, st->flat, sc.v, (uint32_t)k + 1u, sc.yaw);
        f->person(100.0f);
        BodyEvent why;
        why.kind = BodyEventKind::Push;
        why.impulse = sc.J;
        f->body.impulse(Part::Chest, sc.J * (ph.mass / kRefMass), f->body.sense().at(Part::Chest).pos);
        f->start(sc.mode, why);
        for (int i = 0; i < 160; ++i) f->tick(1.0f / 60.0f);
        f->body.writePose(f->pose);
        const BodySense& s = f->body.sense();
        SheetCam c;
        c.at = Vec3(s.com.x, s.groundY + 0.1f, s.com.z);
        c.yaw = HALF_PI; c.pitch = 1.15f; c.dist = 3.6f;
        sheet.cell(k, c);
        sheet.setGround(nullptr);
        sheet.ground(c.at, 4.0f);
        sheet.body(g_mesh, g_meshRig, f->pose, f->rig.scale);
        sheet.text(6, 6, bodyModeName(f->mode));
    }
    sheet.save((std::string("build_body_fall/rest_") + sc.name + ".png").c_str());
}

int main(int argc, char** argv) {
    g_meshRig.build();
    MeshBuilder::buildCharacter(g_meshRig, g_mesh);
    float h = kRefHeight, m = kRefMass;
    uint32_t seed = 3;
    bool rest = false;
    std::vector<std::string> names;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-h") && i + 1 < argc) h = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-m") && i + 1 < argc) m = (float)std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "-seed") && i + 1 < argc) seed = (uint32_t)std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-rest")) rest = true;
        else names.push_back(argv[i]);
    }
    Physique ph = makePhysique(h, 0.0f);
    ph.mass = m;

    const std::vector<float> quick = { 0.0f, 0.15f, 0.30f, 0.40f, 0.50f, 0.60f, 0.70f, 0.80f, 0.95f, 1.2f, 1.6f, 2.4f };
    const std::vector<float> air35 = { 0.10f, 0.35f, 0.60f, 0.80f, 0.90f, 1.0f, 1.1f, 1.25f, 1.45f, 1.7f, 2.1f, 2.8f };
    const std::vector<float> air80 = { 0.10f, 0.40f, 0.70f, 0.95f, 1.15f, 1.3f, 1.4f, 1.5f, 1.65f, 1.9f, 2.3f, 3.2f };
    const std::vector<float> air15 = { 0.10f, 0.30f, 0.45f, 0.55f, 0.65f, 0.75f, 0.85f, 1.0f, 1.2f, 1.4f, 1.7f, 2.2f };
    const std::vector<float> down = { 0.2f, 0.45f, 0.7f, 0.95f, 1.2f, 1.45f, 1.7f, 2.0f, 2.4f, 2.9f, 3.6f, 5.0f };
    const Vec3 none(0, 0, 0);
    const std::vector<Scene> scenes = {
        { "front", &BodyStage::flat, none, 0.0f, Vec3(0, 0, 180), BodyMode::Fall, quick, HALF_PI },
        { "back", &BodyStage::flat, none, PI, Vec3(0, 0, 180), BodyMode::Fall, quick, HALF_PI },
        { "side", &BodyStage::flat, none, HALF_PI, Vec3(0, 0, 180), BodyMode::Fall, quick, HALF_PI * 0.4f },
        { "diag", &BodyStage::flat, none, 0.8f, Vec3(0, 0, 180), BodyMode::Fall, quick, HALF_PI * 0.7f },
        { "backdiag", &BodyStage::flat, none, 2.3f, Vec3(0, 0, 180), BodyMode::Fall, quick, HALF_PI * 0.7f },
        { "spin", &BodyStage::flat, none, PI, Vec3(0, 0, 150), BodyMode::Fall, quick, HALF_PI, 3.6f, 100.0f, -45.0f },
        { "fast", &BodyStage::flat, Vec3(0, 0, 5.5f), 0.0f, Vec3(0, 0, 60), BodyMode::Fall, quick, HALF_PI, 4.4f },
        { "trip", &BodyStage::flat, Vec3(0, 0, 1.6f), 0.0f, Vec3(0, 0, 45), BodyMode::Fall, quick, HALF_PI },
        { "jog", &BodyStage::flat, Vec3(0, 0, 3.0f), 0.0f, Vec3(0, 0, 45), BodyMode::Fall, quick, HALF_PI },
        { "hurt", &BodyStage::flat, none, 0.0f, Vec3(0, 0, 180), BodyMode::Fall, quick, HALF_PI, 3.6f, 20.0f },
        { "drop15", &BodyStage::drop15, Vec3(0, 0, 1.4f), 0.0f, none, BodyMode::Air, air15, HALF_PI, 4.6f },
        { "drop35", &BodyStage::drop35, Vec3(0, 0, 1.3f), 0.0f, none, BodyMode::Air, air35, HALF_PI, 4.6f },
        { "drop35run", &BodyStage::drop35, Vec3(0, 0, 5.0f), 0.0f, none, BodyMode::Air, air35, HALF_PI, 4.6f },
        { "drop80", &BodyStage::drop80, Vec3(0, 0, 1.6f), 0.0f, none, BodyMode::Air, air80, HALF_PI, 4.8f },
        { "steps", &BodyStage::stepsTop, Vec3(0, 0, 0.6f), 0.0f, Vec3(15, 0, 100), BodyMode::Fall, down, HALF_PI, 4.8f },
        { "stepsback", &BodyStage::stepsTop, none, PI, Vec3(10, 0, 125), BodyMode::Fall, down, HALF_PI, 4.8f },
        { "slope35", &BodyStage::slope35, Vec3(0, 0, 1.0f), 0.0f, Vec3(0, 0, 150), BodyMode::Fall, down, HALF_PI, 4.8f },
        { "slope10", &BodyStage::slope10, Vec3(0, 0, 1.0f), 0.0f, Vec3(0, 0, 150), BodyMode::Fall, down, HALF_PI, 4.8f },
    };
    std::vector<std::thread> pool;
    for (const Scene& s : scenes) {
        bool on = names.empty();
        for (const std::string& n : names) on = on || n == s.name;
        if (on) pool.emplace_back([&s, ph, seed, rest] { if (rest) runRest(s, ph); else run(s, ph, seed); });
    }
    for (std::thread& t : pool) t.join();
    return 0;
}
