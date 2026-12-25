// =============================================================================
//  getup_game.cpp - getting up the way the game does it: Knockdown throws the
//  body down, Rise (src/body/Rise) draws it up, the gait gets it back.
//
//    getup_game.exe check [-j threads] [-v]          numbers, exit 1 on a FAIL
//    getup_game.exe sheet <case ...> [-h 1.79 -m 73.7] [-hp 100] [-limp l r] [-cam deg] [-from s -step s -n k] [-secs riseTime] [-old]
//
//    getup_game.exe steps [-v]                       trips and slips caught on the feet
//
//  Cases: front back left right (knocked down that way), sideL sideR heap sit
//  (a lying pose nobody's pendulum makes), slope, wall; walk jog run slip fence
//  (his feet taken at that gait; a wall 1.2 m ahead). Sheets go to
//  build_body_getup\getup_<case>.png.
//
//  Build: node tools\phys\ctest.js getup_game --wx --dir build_body_getup
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\getup_game.cpp
//       src\body\Rise.cpp src\body\Recover.cpp src\body\Stumble.cpp src\body\Balance.cpp src\body\GetUp.cpp src\body\BalancePose.cpp src\body\BodyTypes.cpp
//       src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//       src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Collide.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\getup_game.exe
// =============================================================================
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include "body_acro_sheet.h"
#include "../src/anim/Locomotion.h"
#include "../src/body/Recover.h"

using namespace pm;

static HumanRig     g_meshRig;
static SkinMeshData g_mesh;

struct Case {
    std::string name = "front";
    float h = 1.79f, m = 73.7f, hp = 100.0f, limp[2] = { 0, 0 };
    float hz = 60.0f, seconds = 1.50f;
    Vec3  origin;
    uint32_t seed = 7;
    bool  old = false;
    bool  player = false;            // steady, quick, and a key held from the trip or the landing on
    float stick = 0.0f;              // deg he pushes it to the left of where he went; 999 = lets go
    int   pace = -1;                 // the gait of a slip
};

static bool g_slope = false;
static float slopeAt(void*, float, float z) { return 0.12f * z; }
static float flatAt(void*, float, float) { return 0.0f; }

struct Body {
    Case       c;
    HumanRig   rig;
    Physique   phys;
    Character  ctrl;
    Locomotion loco;
    Knockdown  fall;
    RiseWorld  world;
    std::shared_ptr<Rise> rise;
    std::shared_ptr<Recover> steps;
    int   gait = -1;                 // he goes that fast and is tripped at `trip`
    float trip = 1.6f;
    bool  slips = false;
    Pose       pose;
    std::vector<Vec3> wall;
    float      t = 0, riseAt = -1, upAt = -1;

    void init(const Case& cs) {
        c = cs;
        phys.height = c.h; phys.mass = c.m;
        rig.build(c.h);
        const auto fn = c.name == "slope" ? &slopeAt : &flatAt;
        const float y = fn(nullptr, c.origin.x, c.origin.z);
        ctrl.init(Vec3(c.origin.x, y, c.origin.z), 0.0f);
        ctrl.applyPhysique(phys);
        ctrl.setGroundHeight(y);
        ctrl.setHurtScale(c.hp * 0.01f);
        loco.init(&rig);
        loco.setHeightQuery(fn, nullptr);
        loco.setGroundY(y);
        loco.reset(ctrl.state());
        pose.init(rig.skel);
        fall.init(&rig, c.seed);
        fall.setBody(phys);
        fall.setHeightQuery(fn, nullptr);
        fall.cfg.riseTime = c.seconds;
        world.height = fn;
        if (c.name == "wall") {
            world.solids = [](void* user, const Vec3&, float, StaticWorld& into) {
                const Vec3 o = *static_cast<const Vec3*>(user);
                into.addBox(o + Vec3(0.75f, 1.5f, 1.0f), Vec3(0.2f, 1.5f, 3.0f));
            };
            world.solidsUser = &c.origin;
        }
        rise = makeRise(rig, phys, c.seed + 5u, &world);
        rise->setLimp(c.limp[0], c.limp[1]);
        steps = makeRecover(rig, phys, c.seed + 9u, &world);
        if (!c.old) { fall.setRise(rise); fall.setSteps(steps); }
        steps->setSteady(c.player);
        rise->setQuick(c.player);
        fall.setWantsUp(c.player && c.stick < 900.0f);
        gait = c.name == "walk" || c.name == "slip" || c.name == "fence" ? 0 : c.name == "jog" ? 1 : c.name == "run" ? 2 : -1;
        slips = c.name == "slip";
        if (c.pace >= 0) gait = c.pace;
        trip = 1.6f + 0.13f * (float)(c.seed % 8u);
        if (c.name == "fence") {
            world.solids = [](void* user, const Vec3&, float, StaticWorld& into) { into.addBox(*static_cast<const Vec3*>(user), Vec3(3.0f, 1.5f, 0.1f)); };
            world.solidsUser = &fence;
        }
        for (int i = 0; i < 30; ++i) loco.update(ctrl.state(), 1.0f / 60.0f, pose);
    }
    // A pose of his own, put on the ground by its lowest bone.
    void lay(float pitch, float roll, const std::function<void(Pose&)>& shape) {
        pose.resetToBind(rig.skel);
        shape(pose);
        pose.localRot[(size_t)rig.root] = Quat::rotX(pitch * DEG2RAD) * Quat::rotY(roll * DEG2RAD);
        pose.computeWorld(rig.skel);
        float low = 1.0e9f;
        const float k = rig.scale;
        for (int b : { rig.pelvis, rig.chest, rig.head, rig.calf[0], rig.calf[1], rig.hand[0], rig.hand[1], rig.foot[0], rig.foot[1], rig.upperarm[0], rig.upperarm[1] })
            low = std::min(low, pose.worldPos[(size_t)b].y - (b == rig.pelvis || b == rig.chest ? 0.13f : b == rig.head ? 0.09f : b == rig.upperarm[0] || b == rig.upperarm[1] ? 0.09f : 0.05f) * k);
        const Vec3 p = pose.worldPos[(size_t)rig.pelvis];
        pose.localPos[(size_t)rig.root] += Vec3(c.origin.x - p.x, c.origin.y - low, c.origin.z - p.z);
        pose.computeWorld(rig.skel);
        ctrl.setDown(true);
        laid = pose;
        direct = true;
        fall.knock(ctrl, Vec3(0, 0, 3), 1.2f);
    }
    Vec3 fence;
    bool direct = false;             // `laid` stands in for what the fall left
    Pose laid;
    void start() {
        const std::string& n = c.name;
        const auto knock = [&](float x, float z) { fall.knock(ctrl, Vec3(x, 0, z) * 3.0f, 1.2f * c.h / 1.79f); };
        if (n == "back") knock(0, -1);
        else if (n == "left") knock(-1, 0);
        else if (n == "right") knock(1, 0);
        else if (n == "sideL" || n == "sideR") {
            lay(90.0f, n == "sideL" ? 90.0f : -90.0f, [&](Pose& p) {
                for (int i = 0; i < 2; ++i) {
                    p.localRot[(size_t)rig.thigh[i]] = Quat::rotX(-0.7f - 0.3f * (float)i);
                    p.localRot[(size_t)rig.calf[i]] = Quat::rotX(1.0f);
                    p.localRot[(size_t)rig.upperarm[i]] = Quat::rotX(-1.0f);
                    p.localRot[(size_t)rig.lowerarm[i]] = Quat::rotX(-0.9f);
                }
            });
        } else if (n == "heap") {
            lay(-80.0f, 25.0f, [&](Pose& p) {
                p.localRot[(size_t)rig.thigh[0]] = Quat::rotX(-1.2f) * Quat::rotZ(-0.3f);
                p.localRot[(size_t)rig.calf[0]] = Quat::rotX(1.7f);
                p.localRot[(size_t)rig.upperarm[1]] = Quat::rotZ(1.3f);
                p.localRot[(size_t)rig.spine2] = Quat::rotY(0.4f);
            });
        } else if (n == "sit") {
            lay(-15.0f, 0.0f, [&](Pose& p) {
                for (int i = 0; i < 2; ++i) {
                    p.localRot[(size_t)rig.thigh[i]] = Quat::rotX(-1.4f);
                    p.localRot[(size_t)rig.upperarm[i]] = Quat::rotX(-0.7f);      // off the ground: straight down they would start in it
                }
            });
        } else if (gait < 0) knock(0, 1);
    }
    void step(float dt) {
        t += dt;
        Vec3 move = gait >= 0 && t < trip ? Vec3(0, 0, 1) : Vec3();
        if (c.player && gait >= 0 && t >= trip && c.stick < 900.0f) move = Vec3(std::sin(c.stick * DEG2RAD), 0, std::cos(c.stick * DEG2RAD));
        if (!c.player && gait >= 0 && t < trip + 0.05f) move = Vec3(0, 0, 1);
        steps->setHurry(c.player ? move : Vec3());
        ctrl.update(move, std::max(gait, 0), dt);
        if (gait >= 0 && t >= trip && t - dt < trip) {
            fence = ctrl.state().pos + Vec3(0, 1.0f, 0.85f);
            if (slips) fall.slip(ctrl, 0.5f); else fall.trip(ctrl, 0.7f);
        }
        if (fall.active()) {
            if (direct && fall.phase() == FallPhase::Down) {
                pose = laid;
                const Vec3 h = laid.worldPos[(size_t)rig.pelvis], o = ctrl.state().pos;
                pose.localPos[(size_t)rig.root] += Vec3(o.x - h.x, 0, o.z - h.z);
                pose.computeWorld(rig.skel);
            }
            fall.update(dt, ctrl, pose);
            if (riseAt < 0 && fall.phase() == FallPhase::Rising) riseAt = t;
            if (!fall.active()) { loco.reset(ctrl.state()); loco.absorbLand(ctrl.recover()); upAt = t; }
            return;
        }
        loco.setGroundY(ctrl.groundHeight());
        loco.update(ctrl.state(), dt, pose);
        fall.handOver(dt, ctrl, pose);
    }
};

// ---------------------------------------------------------------------------
struct Seen {
    float palm = 0, sole = 0, knee = 0;  // m a carrying one drifted
    float deep = 0, gap = 0;             // m the skin is in the ground; m a carrying sole is off it
    float deepAt = 0; int deepBone = 0;
    float over = 0, overAt = 0; int overLimb = 0;     // m a limb that carries hangs above the ground
    float acc = 0, accAt = 0; int accBone = 0;     // m/s^2, the wildest bone
    float off = 0, offAt = 0;            // m the weight is outside what carries it, worst after a moment
    float palmAt = 0, soleAt = 0, kneeAt = 0;      // when, in the plan
    float took = 0, away = 0;            // s, m from where the hips lay
    bool  up = false;
};

static float outside(const Vec3& p, const std::vector<Vec3>& s) {       // flat distance to the hull of the points
    if (s.empty()) return 9.0f;
    float worst = -9.0f;
    for (int a = 0; a < 32; ++a) {
        const Vec3 d(std::cos(PI * (float)a / 16.0f), 0, std::sin(PI * (float)a / 16.0f));
        float most = -9.0e9f;
        for (const Vec3& q : s) most = std::max(most, dot(q, d));
        worst = std::max(worst, dot(p, d) - most);
    }
    return worst;
}

static Seen watch(const Case& c, bool verbose) {
    Body b;
    b.init(c);
    b.start();
    const float dt = 1.0f / c.hz;
    Seen r;
    std::vector<Vec3> p1, p2;
    std::vector<Mat4> bones;
    Vec3 anchor[4]; bool held[4] = {};
    Vec3 lay;
    float outFor = 0;
    for (int i = 0; i < (int)(16.0f * c.hz); ++i) {
        b.step(dt);
        if (b.riseAt < 0) { p1.clear(); p2.clear(); p1 = b.pose.worldPos; continue; }
        if (lengthSq(lay) == 0.0f) lay = b.pose.worldPos[(size_t)b.rig.pelvis];
        const float since = b.t - b.riseAt;
        if (p2.size() == b.pose.worldPos.size() && (!b.direct || since > 0.10f))
            for (int k = 0; k < b.rig.skel.count(); ++k) {
                if (!b.rig.skel.bones[(size_t)k].isDeform() || k == b.rig.root) continue;
                const float a = length(b.pose.worldPos[(size_t)k] - p1[(size_t)k] * 2.0f + p2[(size_t)k]) / (dt * dt);
                if (a > r.acc) { r.acc = a; r.accAt = since; r.accBone = k; }
            }
        p2 = p1; p1 = b.pose.worldPos;
        if (b.rise->on()) {
            const BodyPoser& P = b.rise->plan().poser();
            b.pose.skinningMatrices(g_meshRig.skel, b.rig.scale, bones);
            float low = 1.0e9f;
            int lowBone = 0;
            std::vector<float> limbLow(256, 9.0f);
            Vec3 at;
            for (const auto& v : g_mesh.verts) {
                Vec3 q;
                for (int j = 0; j < 4; ++j) if (v.weight[j]) q += transformPoint(bones[v.bone[j]], v.pos) * ((float)v.weight[j] / 255.0f);
                const float y = q.y - b.world.height(nullptr, q.x, q.z);
                if (y < low) { low = y; at = q; lowBone = v.bone[0]; }
                limbLow[v.bone[0]] = std::min(limbLow[v.bone[0]], y);
            }
            if (-low > r.deep && b.rise->plan().riseTime() > 0.25f && since > 0.15f) { r.deep = -low; r.deepAt = since; r.deepBone = lowBone; }
            std::vector<Vec3> stand;
            for (int l = 0; l < 4; ++l) {
                const BodyPoser::Place& g = P.goingTo(l);
                const bool on = P.carrying(l) && g.kind != BodyPoser::Hold::Thigh;
                const bool kneel = g.kind == BodyPoser::Hold::Kneel || g.kind == BodyPoser::Hold::Elbow;
                const int bone = l < 2 ? (kneel ? b.rig.lowerarm[l] : b.rig.hand[l]) : (kneel ? b.rig.calf[l - 2] : b.rig.foot[l - 2]);
                const Vec3 w = b.pose.worldPos[(size_t)bone];
                if (P.carryOf(l) > 0.5f && g.kind != BodyPoser::Hold::Thigh) {
                    stand.push_back(w);
                    if (l >= 2 && !kneel) stand.push_back(b.pose.worldPos[(size_t)b.rig.toe[l - 2]]);
                    if (kneel) stand.push_back(b.pose.worldPos[(size_t)(l < 2 ? b.rig.hand[l] : b.rig.toe[l - 2])]);
                }
                if (on) {
                    const Vec3 w2 = l < 2 && !kneel ? b.pose.worldPos[(size_t)b.rig.hand[l]] + rotate(b.pose.worldRot[(size_t)b.rig.hand[l]], Vec3(0, -0.17f * b.rig.scale, 0))      // a hand stays on its tips
                                  : l >= 2 && !kneel ? b.pose.worldPos[(size_t)b.rig.toe[l - 2]] : w;                            // a foot on its ball, the heel may lift
                    if (!held[l]) anchor[l] = w2;
                    float y = limbLow[(size_t)bone];
                    if (l >= 2) y = std::min(y, limbLow[(size_t)(kneel ? b.rig.thigh[l - 2] : b.rig.toe[l - 2])]);
                    else for (int k = 0; k < b.rig.skel.count(); ++k) if (b.rig.skel.bones[(size_t)k].parent == bone) y = std::min(y, limbLow[(size_t)k]);
                    if (y < 8.0f && y > r.over) { r.over = y; r.overAt = since; r.overLimb = l; }
                    float& d = l < 2 ? r.palm : kneel ? r.knee : r.sole;
                    if (length(w2 - anchor[l]) > d) { d = length(w2 - anchor[l]); (l < 2 ? r.palmAt : kneel ? r.kneeAt : r.soleAt) = b.rise->plan().riseTime(); }
                }
                held[l] = on;
            }
            const float hips = b.pose.worldPos[(size_t)b.rig.pelvis].y - b.world.height(nullptr, at.x, at.z);
            if (hips > 0.30f * b.rig.scale && b.rise->plan().riseTime() > 0.8f) {
                const BodySense s = senseFromPose(b.rig, b.phys, b.pose, b.pose, dt, 0.0f);
                const float o = outside(s.com, stand);
                outFor = o > 0.10f * b.rig.scale ? outFor + dt : 0.0f;
                if (outFor > 0.20f && o > r.off) { r.off = o; r.offAt = since; }
            }
            if (verbose) {
                std::printf("  %.3f plan %.2f hips %.2f low %.3f %s off %.2f |", since, b.rise->plan().riseTime(), hips, low, g_meshRig.skel.bones[(size_t)lowBone].name.c_str(), r.off);
                for (int l = 0; l < 4; ++l) {
                    const Vec3 e = b.pose.worldPos[(size_t)(l < 2 ? b.rig.hand[l] : b.rig.foot[l - 2])], m = b.pose.worldPos[(size_t)(l < 2 ? b.rig.lowerarm[l] : b.rig.calf[l - 2])];
                    std::printf(" %d%c%.2f %.3f,%.3f,%.3f/%.3f,%.3f,%.3f", (int)P.goingTo(l).kind, held[l] ? '*' : ' ', P.progress(l), e.x, e.y, e.z, m.x, m.y, m.z);
                }
                std::printf("\n");
            }
        }
        if (b.upAt >= 0 && !r.up) { r.up = true; r.took = b.upAt - b.riseAt; r.away = lengthXZ(b.ctrl.state().pos - lay); }
        if (r.up && b.t > b.upAt + 0.5f) break;
    }
    return r;
}

// Tripped at every gait and in every part of the stride.
static int stepsCheck(bool verbose) {
    int fails = 0;
    for (const char* n : { "walk", "slip", "jog", "run", "fence" }) {
        int fell = 0, runs = 0;
        float slide = 0, slideAt = 0, deep = 0, acc = 0, accAt = 0, hand = -1, handAt = 0, took = 0, speed = 0, in = 0; int bone = 0;
        for (int s = 0; s < 3; ++s) for (int q = 0; q < 8; ++q) for (float hz : { 60.0f, 144.0f, 20.0f }) {
            Case c;
            c.name = n; c.hz = hz; c.seed = 8u + (uint32_t)q;
            c.h = s == 0 ? 1.55f : s == 1 ? 1.79f : 1.96f; c.m = s == 0 ? 46.0f : s == 1 ? 73.7f : 108.0f;
            if (q == 3) c.origin = Vec3(1000, 0, 1000);
            Body b;
            b.init(c);
            b.start();
            const float dt = 1.0f / hz;
            std::vector<Vec3> p1, p2;
            Vec3 at[2]; bool held[2] = {};
            float up = -1;
            bool down = false;
            for (int i = 0; i < (int)(6.0f * hz); ++i) {
                b.step(dt);
                if (b.t < b.trip - 0.1f) speed = std::max(speed, lengthXZ(b.ctrl.state().velocity));
                if (b.fall.phase() == FallPhase::Falling) { down = true; break; }
                if (b.t >= b.trip + dt && p2.size() == b.pose.worldPos.size())
                    for (int k = 0; k < b.rig.skel.count(); ++k) {
                        if (!b.rig.skel.bones[(size_t)k].isDeform() || k == b.rig.root) continue;
                        const float a = length(b.pose.worldPos[(size_t)k] - p1[(size_t)k] * 2.0f + p2[(size_t)k]) / (dt * dt);
                        if (hz >= 60.0f && a > acc) { acc = a; accAt = b.t - b.trip; bone = k; if (verbose && a > 1500.0f) std::printf("    acc %s %.2f %.0f q %d %.0f @%.3f %s\n", n, c.h, hz, q, a, accAt, b.rig.skel.bones[(size_t)k].name.c_str()); }
                    }
                p2 = p1; p1 = b.pose.worldPos;
                if (n == std::string("fence") && b.t > b.trip) {
                    const float face = b.fence.z - 0.1f;
                    in = std::max(in, b.pose.worldPos[(size_t)b.rig.chest].z + 0.10f - face);
                    for (int l = 0; l < 2; ++l) {
                        const float palm = b.pose.worldPos[(size_t)b.rig.hand[l]].z - face;
                        if (palm > hand) { hand = palm; handAt = b.t - b.trip; }
                    }
                }
                for (int l = 0; l < 2; ++l) {
                    const Vec3 ball = b.pose.worldPos[(size_t)b.rig.toe[l]];
                    deep = std::max(deep, 0.02f - ball.y);
                    const bool on = b.steps->on() && b.steps->core().footCarries(l) && !b.steps->core().footHeld(l) && !b.steps->core().standing() && b.steps->core().poser().carryOf(2 + l) > 0.95f;
                    if (on && held[l] && lengthXZ(ball - at[l]) > slide) { slide = lengthXZ(ball - at[l]); slideAt = b.t - b.trip; if (verbose) std::printf("    %s %.2f %.0f seed %d: %.3f @%.2f foot %d pitch-y %.3f\n", n, c.h, hz, (int)c.seed, slide, slideAt, l, ball.y); }
                    if (on && !held[l]) at[l] = ball;
                    held[l] = on;
                }
                if (b.t > b.trip + dt && up < 0 && !b.fall.active()) up = b.t - b.trip;
                if (up >= 0 && b.t > b.trip + up + 0.5f) break;
            }
            ++runs; fell += down;
            if (!down) took = std::max(took, up);
        }
        const bool walk = std::string(n) == "walk" || std::string(n) == "slip" || std::string(n) == "fence";
        const bool ok = (!walk || fell <= runs / 10) && slide < 0.02f && deep < 0.02f && acc < 400.0f && in < 0.02f;
        fails += !ok;
        std::printf("  %s %-6s %.2f m/s: fell %d of %d, up after %.2f s, a sole slides %.3f, toe under %.3f, wall %.3f, jerk %.0f (%s @%.2f), hand in %.3f @%.2f\n", ok ? "ok  " : "FAIL", n, speed, fell, runs, took, slide, deep, in, acc,
                    g_meshRig.skel.bones[(size_t)bone].name.c_str(), accAt, hand, handAt);
    }

    return fails ? 1 : 0;
}

// Steps that are always lost, at once or after a while: the player stays up, anybody else falls.
struct Loser final : StepHook {
    int left = 0;
    bool starts = true;
    bool wants(const Character&, float, float) override { return true; }
    bool begin(const Character&, const Pose&, const Vec3&, float, float) override { return starts; }
    End  update(float, Character&, Pose&) override { return left-- > 0 ? End::Running : End::Lost; }
    void reset() override {}
    Vec3 falling() const override { return Vec3(0, 0, 2.5f); }
};

static int lostCheck() {
    int fails = 0;
    for (bool proof : { true, false }) for (int kind = 0; kind < 4; ++kind) {
        int fell = 0, stuck = 0, runs = 0;
        for (float hz : { 15.0f, 30.0f, 60.0f, 144.0f }) for (const char* n : { "walk", "jog", "run", "slip" }) {
            Case c;
            c.name = n; c.hz = hz;
            Body b;
            b.init(c);
            b.start();
            auto l = std::make_shared<Loser>();
            l->starts = kind != 0;
            l->left = kind == 0 ? 0 : 4;
            b.fall.cfg.peopleProof = proof;
            b.fall.setSteps(l);
            bool down = false, hit = false;
            for (int i = 0; i < (int)(10.0f * hz); ++i) {
                b.step(1.0f / hz);
                if (kind == 2 && !hit && b.t > b.trip && b.fall.active()) { b.fall.bumped(b.ctrl, Vec3(0, 0, 1.2f * b.phys.mass), 1.2f); hit = true; }
                if (kind == 3 && !hit && b.t > b.trip && b.fall.active()) { b.fall.hit(b.ctrl, Vec3(0, 0, 0.9f * b.phys.mass), 1.2f); hit = true; }
                down |= b.fall.phase() > FallPhase::Stagger;
            }
            ++runs; fell += down; stuck += b.fall.active();
        }
        const bool ok = !stuck && (proof ? !fell : fell > 0);
        fails += !ok;
        std::printf("  %s steps lost (%s), %s: fell %d of %d, not up %d\n", ok ? "ok  " : "FAIL", kind == 0 ? "at once" : kind == 1 ? "later" : kind == 2 ? "bumped" : "a light blow", proof ? "the player" : "an NPC", fell, runs, stuck);
    }
    return fails;
}

// The player's own rules (ROUND2.md, "The player is steady").
static int playerCheck() {
    int fails = lostCheck();
    for (const char* n : { "walk", "jog", "run", "slip", "slipjog", "sliprun", "fence", "fencerun" })
        for (float stick : { 0.0f, 70.0f, 999.0f }) {
            int down = 0, runs = 0, stuck = 0;
            float held = 0, kept = 9, turned = 999, acc = 0, accAt = 0, deep = 0, slide = 0; int bone = 0;
            std::string at;
            for (int s = 0; s < 3; ++s) for (int q = 0; q < 4; ++q) for (float hz : { 15.0f, 20.0f, 30.0f, 60.0f, 144.0f }) {
                const std::string full = n;
                Case c;
                c.player = true; c.stick = stick; c.hz = hz; c.seed = 8u + (uint32_t)(q * 2 + (s & 1));
                c.name = full.substr(0, 4) == "slip" ? "slip" : full.substr(0, 5) == "fence" ? "fence" : full;
                c.pace = full == "slipjog" ? 1 : full == "sliprun" || full == "fencerun" ? 2 : -1;
                c.h = s == 0 ? 1.55f : s == 1 ? 1.79f : 1.96f; c.m = s == 0 ? 46.0f : s == 1 ? 73.7f : 108.0f;
                if (q == 3) c.origin = Vec3(1000, 0, 1000);
                Body b;
                b.init(c);
                b.start();
                const float dt = 1.0f / hz;
                float speed = 0, up = -1;
                std::vector<Vec3> p1, p2;
                Vec3 foot[2]; bool on[2] = {};
                for (int i = 0; i < (int)(7.0f * hz); ++i) {
                    if (b.t + dt < b.trip) speed = lengthXZ(b.ctrl.state().velocity);
                    b.step(dt);
                    if (b.fall.phase() > FallPhase::Stagger) { ++down; break; }
                    if (hz >= 60.0f && b.t >= b.trip + dt && p2.size() == b.pose.worldPos.size())
                        for (int k = 0; k < b.rig.skel.count(); ++k) {
                            if (!b.rig.skel.bones[(size_t)k].isDeform() || k == b.rig.root) continue;
                            const float a = length(b.pose.worldPos[(size_t)k] - p1[(size_t)k] * 2.0f + p2[(size_t)k]) / (dt * dt);
                            if (a > acc) { acc = a; accAt = b.t - b.trip; bone = k; }
                        }
                    p2 = p1; p1 = b.pose.worldPos;
                    if (b.t < b.trip) continue;
                    for (int l = 0; l < 2; ++l) {
                        const Vec3 ball = b.pose.worldPos[(size_t)b.rig.toe[l]];
                        if (b.steps->on()) deep = std::max(deep, 0.02f - ball.y);
                        const StepRace& r = b.steps->core();
                        const bool now = b.steps->on() && r.footCarries(l) && !r.footHeld(l) && !r.standing() && r.poser().carryOf(2 + l) > 0.95f;
                        if (now && on[l] && lengthXZ(ball - foot[l]) > slide) { slide = lengthXZ(ball - foot[l]); char w[96]; std::snprintf(w, sizeof w, "%.2f m %.0f fps seed %d @%.2f y %.3f", c.h, hz, (int)c.seed, b.t - b.trip, ball.y); at = w; }
                        if (now && !on[l]) foot[l] = ball;
                        on[l] = now;
                    }
                    if (up < 0 && b.t > b.trip + 0.5f * dt && !b.fall.active()) {
                        up = b.t - b.trip;
                        if (up - dt > held) held = up - dt;          // the frame that gives it back is his
                        const Vec3 v = b.ctrl.state().velocity;
                        if (lengthXZ(v) / std::max(speed, 0.1f) < kept) kept = lengthXZ(v) / std::max(speed, 0.1f);
                        turned = std::min(turned, std::fabs(b.ctrl.state().yaw) * 57.3f);
                    }
                    if (up >= 0 && b.t > b.trip + up + 0.4f) break;
                }
                ++runs; stuck += up < 0;
            }
            const bool key = stick < 900.0f;
            const bool ok = !down && !stuck && (!key || held < 0.40f) && (stick != 70.0f || held < 0.1f || turned > 30.0f) && slide < 0.02f && deep < 0.03f;
            fails += !ok;
            std::printf("  %s %-8s stick %3.0f: fell %d of %d, stuck %d, held %.2f s, speed kept %.2f, turned %.0f, sole %.3f, toe %.3f, jerk %.0f (%s @%.2f); sole at %s\n", ok ? "ok  " : "FAIL", n, stick, down, runs, stuck, held, kept, turned, slide, deep, acc, g_meshRig.skel.bones[(size_t)bone].name.c_str(), accAt, at.c_str());
        }
    return fails;
}

int main(int argc, char** argv) {
    g_meshRig.build();
    MeshBuilder::buildCharacter(g_meshRig, g_mesh);
    Case base;
    std::vector<std::string> names;
    bool sheet = false, verbose = false, stepsOnly = false;
    int threads = 6, count = 20, trace = 10;
    float cam = 90.0f, from = -0.1f, step = 0.15f;
    for (int i = 1; i < argc; ++i) {
        const auto num = [&]() { return i + 1 < argc ? (float)std::atof(argv[++i]) : 0.0f; };
        const std::string a = argv[i];
        if (a == "sheet") sheet = true;
        else if (a == "check") sheet = false;
        else if (a == "player") return playerCheck() ? 1 : 0;
        else if (a == "-player") base.player = true;
        else if (a == "-stick") base.stick = num();
        else if (a == "-pace") base.pace = (int)num();
        else if (a == "steps") { sheet = false; stepsOnly = true; }
        else if (a == "-h") base.h = num();
        else if (a == "-m") base.m = num();
        else if (a == "-hp") base.hp = num();
        else if (a == "-limp") { base.limp[0] = num(); base.limp[1] = num(); }
        else if (a == "-cam") cam = num();
        else if (a == "-from") from = num();
        else if (a == "-step") step = num();
        else if (a == "-n") count = (int)num();
        else if (a == "-hz") base.hz = num();
        else if (a == "-seed") base.seed = (uint32_t)num();
        else if (a == "-secs") base.seconds = num();
        else if (a == "-old") base.old = true;
        else if (a == "-j") threads = (int)num();
        else if (a == "-v") { verbose = true; trace = (int)num(); }
        else names.push_back(a);
    }
    if (stepsOnly) return stepsCheck(verbose);
    if (names.empty()) names = { "front", "back", "left", "right", "sideL", "sideR", "heap", "sit", "slope", "wall" };
    if (sheet) {
        std::vector<std::thread> pool;
        for (const std::string& n : names) pool.emplace_back([&, n]() {
            Case c = base;
            c.name = n;
            Body b;
            b.init(c);
            b.start();
            Sheet sh(5, (count + 4) / 5, 380, 300);
            int next = 0;
            for (int i = 0; i < 2400 && next < count; ++i) {
                b.step(1.0f / c.hz);
                const float zero = b.gait >= 0 ? b.trip : b.riseAt;
                if (zero < 0 || b.t - zero < from + step * (float)next) continue;
                SheetCam sc;
                const Vec3 p = b.pose.worldPos[(size_t)b.rig.pelvis];
                sc.at = Vec3(p.x, b.ctrl.groundHeight() + 0.62f, p.z);
                sc.yaw = cam * DEG2RAD;
                sc.dist = 3.4f;
                sc.pitch = 0.05f;
                sh.cell(next, sc);
                sh.setGround([&](float x, float z) { return b.world.height(nullptr, x, z); });
                sh.ground(sc.at, 3.0f);
                if (n == "fence" && b.t > b.trip) sh.box(b.fence, Vec3(0.9f, 1.0f, 0.1f), 0.0f, Vec3(0.6f, 0.6f, 0.55f));
                if (n == "wall") sh.box(Vec3(0.75f, 0.6f, 1.0f), Vec3(0.02f, 0.6f, 1.0f), 0.0f, Vec3(0.6f, 0.6f, 0.55f));
                sh.body(g_mesh, g_meshRig, b.pose, b.rig.scale);
                char s[64];
                std::snprintf(s, sizeof s, "%.2f p%.2f%s", b.t - zero, b.rise->plan().riseTime(), b.upAt >= 0 ? " up" : "");
                sh.text(8, 8, s);
                ++next;
            }
            sh.save(("build_body_getup/getup_" + n + (c.old ? "_old" : "") + ".png").c_str());
        });
        for (std::thread& t : pool) t.join();
        return 0;
    }
    // ---- numbers -------------------------------------------------------------
    std::vector<Case> all;
    const float size[3][2] = { { 1.55f, 46.0f }, { 1.79f, 73.7f }, { 1.96f, 108.0f } };
    for (const std::string& n : names)
        for (int s = 0; s < 3; ++s)
            for (int f = 0; f < 4; ++f) {
                Case c = base;
                c.name = n; c.h = size[s][0]; c.m = size[s][1];
                c.hz = f == 0 ? 60.0f : f == 1 ? 30.0f : f == 2 ? 144.0f : 20.0f;
                c.seed = 7u + (uint32_t)(f + 4 * s);
                if (f == 1 && n != "slope") c.origin = Vec3(1000.0f, 0, 1000.0f);
                all.push_back(c);
            }
    std::vector<Seen> got(all.size());
    std::atomic<int> next{ 0 };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) pool.emplace_back([&]() { for (int i = next++; i < (int)all.size(); i = next++) got[(size_t)i] = watch(all[(size_t)i], verbose && i == trace); });
    for (std::thread& t : pool) t.join();
    int fails = 0;
    std::printf("case   body  hz    took away  palm  sole  knee  deep@        off@        acc@\n");
    Seen w;
    float slow = 0, quick = 99;
    int stuck = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        const Case& c = all[i];
        const Seen& r = got[i];
        std::printf("%-6s %.2f %3.0f  %5.2f %.2f %.3f %.3f %.3f %.3f@%.2f(%s) %.3f@%.2f %4.0f@%.2f %s over %.3f@%.2f(%d) plan p%.2f s%.2f k%.2f\n", c.name.c_str(), c.h, c.hz, r.took, r.away, r.palm, r.sole, r.knee, r.deep, r.deepAt, g_meshRig.skel.bones[(size_t)r.deepBone].name.c_str(),
                    r.off, r.offAt, r.acc, r.accAt, g_meshRig.skel.bones[(size_t)r.accBone].name.c_str(), r.over, r.overAt, r.overLimb, r.palmAt, r.soleAt, r.kneeAt);
        w.over = std::max(w.over, r.over);
        w.palm = std::max(w.palm, r.palm); w.sole = std::max(w.sole, r.sole); w.knee = std::max(w.knee, r.knee);
        w.deep = std::max(w.deep, r.deep); w.off = std::max(w.off, r.off); w.away = std::max(w.away, r.away);
        if (c.hz >= 60.0f) w.acc = std::max(w.acc, r.acc);
        slow = std::max(slow, r.took); quick = std::min(quick, r.took); stuck += !r.up;
    }
    const auto check = [&](bool ok, const char* what, float v) { std::printf("  %s %-60s %.4g\n", ok ? "ok  " : "FAIL", what, v); fails += !ok; };
    check(stuck == 0, "everybody gets up, did not", (float)stuck);
    if (base.player) check(slow < 1.75f && quick > 1.0f, "the player takes about 1.5 s, longest", slow);
    else check(slow < 3.5f && quick > 1.5f, "it takes 1.5 to 3.5 s, longest", slow);
    check(w.away < 0.65f, "he stands up where he lay, m away", w.away);
    check(w.palm < 0.02f, "a palm that carries stays, m", w.palm);
    check(w.sole < 0.02f, "a sole that carries stays, m", w.sole);
    check(w.knee < 0.02f, "a knee that carries stays, m", w.knee);
    check(w.deep < 0.02f, "no skin goes into the ground, m", w.deep);
    check(w.over < 0.02f, "what carries touches the ground, m above", w.over);
    check(w.off < 0.12f, "the weight is over what carries it, m outside", w.off);
    check(w.acc < 90.0f, "nothing jerks (60 and 144 a second), m/s^2", w.acc);
    return fails ? 1 : 0;
}
