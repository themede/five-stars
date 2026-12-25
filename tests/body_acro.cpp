// =============================================================================
//  body_acro.cpp - row 10 of docs/body/PLAN.md: the moves made on purpose.
//
//  A dive that is a roll and not a tumble, a wall that is climbed from a hang
//  and a wall that is not, a bonnet that is slid over, a car that is left at
//  speed. On three bodies, at 30, 60 and 144 frames a second, at the origin
//  and a kilometre from it. Everything about contact is measured on the skin.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_acro.cpp
//       src\body\Dive.cpp src\body\Climb.cpp src\body\HoodSlide.cpp src\body\BodyTypes.cpp src\anim\Vault.cpp src\anim\Skeleton.cpp
//       src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\body\ActiveBody.cpp src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_acro.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "body_acro_lab.h"

using namespace pm;

static int  g_fail = 0;
static bool g_loud = false;
static bool g_trace = false;
static int  g_leg = -1;            // a leg to print, frame by frame
static LabMesh g_mesh;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-58s %.4f\n", what, got);
}

struct BodyRow { float h, m; const char* name; };
static const BodyRow kBodies[3] = { { 1.55f, 46.0f, "1.55 m / 46 kg" }, { 1.79f, 73.7f, "1.79 m / 73.7 kg" },
                                    { 1.96f, 108.0f, "1.96 m / 108 kg" } };
static const float kFps[3] = { 30.0f, 60.0f, 144.0f };

// The worst of a set of runs, and which run it was.
struct Worst {
    double v; bool wantMax; std::string who;
    explicit Worst(bool max) : v(max ? -1e30 : 1e30), wantMax(max) {}
    void add(double x, const std::string& w) { if (wantMax ? x > v : x < v) { v = x; who = w; } }
    void show(const char* what, bool ok) const {
        check(ok, what, v);
        if (!ok || g_loud) std::printf("          at %s\n", who.c_str());
    }
};

// ---------------------------------------------------------------------------
//  Dive
// ---------------------------------------------------------------------------
struct DiveRun {
    Watch watch;
    bool  began = false;
    float in = 0, out = 0, onFeet = 0;
    float floatMost = 0;             // the lowest skin above the ground while rolling
    float headLow = 1e9f;            // the head's own gap from palms to feet
    float palms = 0, shoulder = 0, back = 0, hip = 0, feet = 0;
    Vec3  end;
    float slip = 0;
    RollEnd how = RollEnd::None;
};

static DiveRun runDive(const BodyRow& b, float fps, int gait, float dirDeg, bool crouch, bool prone,
                       const AcroWorld& w = AcroWorld(), const Vec3& at = Vec3(), float stand = 0.0f) {
    DiveRun r;
    Someone who;
    who.init(b.h, b.m, Vec3(at.x, w.height(at.x, at.z) + stand, at.z));
    who.go(1.63f, gait >= 0 ? Vec3(0, 0, 1) : Vec3(), std::max(gait, 0), crouch);
    // The run-up was somewhere else: the dive itself always starts at `at`.
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, Vec3(at.x - ran.x, 0, at.z - ran.z));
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
    r.in = lengthXZ(a.vel);
    r.watch.init(g_mesh, who.rig);
    r.began = d.begin(a, w);
    if (!r.began) return r;
    const float dt = 1.0f / fps;
    Pose p = who.pose;
    const float hipStand = who.rig.hipHeight;
    bool left = false;
    while (d.active() && r.watch.time < 4.0f) {
        const RollPhase before = d.roll().phase();
        d.update(dt, w, p);
        r.watch.frame(p, dt, w);
        const RollPhase ph = d.roll().phase();
        if (g_trace) {
            const Watch& W = r.watch;
            std::printf("%.3f %-6s com %.2f %.2f low %6.3f", W.time, rollPhaseName(before), d.roll().com().z, d.roll().com().y, W.lowestNow);
            for (int i = 0; i < kPartCount; ++i) if (W.now[i] < -0.012f) std::printf(" %s %.3f", partName((Part)i), W.now[i]);
            if (W.excessNow > 0.03f) std::printf(" JOINT %.2f %s", W.excessNow, partName((Part)W.excessPart));
            if (W.popNow > 0.012f) std::printf("   POP %.3f %s", W.popNow, who.rig.skel.bones[(size_t)W.popBoneNow].name.c_str());
            {
                int wh = 0;
                const float g = W.shape.gap(p, w, true, &wh);
                const BodyBall& bb = W.shape.balls()[(size_t)wh];
                std::printf("  [%s %.0f %.0f %.0f: %.3f]", partName(bb.part), bb.at.x * 1000, bb.at.y * 1000, bb.at.z * 1000, g);
            }
            if (g_leg >= 0) {
                const HumanRig& R = who.rig;
                // 0 and 1 are the legs, 2 and 3 the arms.
                const int sd = g_leg & 1;
                const bool up = g_leg > 1;
                const Vec3 h = p.worldPos[(size_t)(up ? R.upperarm : R.thigh)[sd]], n = p.worldPos[(size_t)(up ? R.lowerarm : R.calf)[sd]] - h,
                           a2 = p.worldPos[(size_t)(up ? R.hand : R.foot)[sd]] - h;
                std::printf("   root y %.2f mid %5.2f %5.2f %5.2f foot %5.2f %5.2f %5.2f", h.y, n.x, n.y, n.z, a2.x, a2.y, a2.z);
            }
            std::printf("\n");
        }
        if (!left && ph != RollPhase::Push) { left = true; r.watch.forgetTouches(); }
        // The toes are still at the ground they pushed off as the flight starts.
        if (ph == RollPhase::Hands) r.watch.firstTouch[idx(Part::FootL)] = r.watch.firstTouch[idx(Part::FootR)] = -1.0f;
        if (ph == RollPhase::Hands || ph == RollPhase::Roll) {
            r.headLow = std::min(r.headLow, r.watch.now[idx(Part::Head)]);
            if (ph == RollPhase::Roll) r.floatMost = std::max(r.floatMost, r.watch.lowestNow);
        }
        const Vec3 hip = p.worldPos[(size_t)who.rig.pelvis];
        if (r.onFeet == 0.0f && ph == RollPhase::Rise && hip.y - w.height(hip.x, hip.z) > 0.80f * hipStand)
            r.onFeet = r.watch.time;
    }
    const Watch& W = r.watch;
    r.palms = W.firstOf({ Part::HandL, Part::HandR });
    r.shoulder = W.firstOf({ Part::UpperArmL, Part::UpperArmR, Part::Chest });
    r.back = W.firstOf({ Part::Belly });
    r.hip = W.firstOf({ Part::Pelvis, Part::ThighL, Part::ThighR });
    r.feet = W.firstOf({ Part::FootL, Part::FootR });
    r.out = lengthXZ(d.roll().velocity());
    // Where it ends, whatever part of a frame the end fell on.
    r.end = d.roll().com() - d.roll().velocity() * (r.watch.time - d.roll().total());
    r.how = d.roll().end();
    return r;
}

static std::string tag(const BodyRow& b, float fps, float deg, const char* how) {
    char s[96];
    std::snprintf(s, sizeof s, "%s, %.0f fps, %s %.0f deg", b.name, fps, how, deg);
    return s;
}

static void testDive() {
    std::printf("[dive and roll: three bodies, three frame rates]\n");
    Worst hips(false), tmin(false), tmax(true), keep(false), deep(false), fl(true), head(false), pop(true), popT(true),
          knee(true), bent(true), stretch(true), spread(true), joints(true);
    bool order = true, finite = true, running = true;
    std::string orderWho;
    for (const BodyRow& b : kBodies) {
        Vec3 ends[3];
        for (int f = 0; f < 3; ++f) {
            const DiveRun r = runDive(b, kFps[f], 2, 0, false, false);
            const std::string who = tag(b, kFps[f], 0, "run");
            const Watch& W = r.watch;
            hips.add(W.pelvisLow, who);
            tmin.add(r.onFeet, who); tmax.add(r.onFeet, who);
            keep.add(r.out / std::max(r.in, 0.1f), who);
            deep.add(W.deepest, who + " " + partName((Part)W.deepestPart) + " t " + std::to_string(W.deepestAt));
            fl.add(r.floatMost, who);
            head.add(r.headLow, who);
            if (f == 2) popT.add(W.popTrunk, who + " bone " + std::to_string(W.popTrunkBone) + " t " + std::to_string(W.popTrunkAt));
            if (f == 2) pop.add(W.pop, who + " " + who + " bone " + std::to_string(W.popBone) + " t " + std::to_string(W.popAt));
            knee.add(W.kneeBack, who); bent.add(W.kneeMost * RAD2DEG, who);
            stretch.add(W.stretch, who);
            joints.add(W.excess, who + " " + partName((Part)W.excessWhich) + " t " + std::to_string(W.excessAt));
            finite = finite && W.finite;
            running = running && r.how == RollEnd::Running;
            const bool ok = r.palms < r.shoulder && r.shoulder < r.back && r.back <= r.hip && r.hip < r.feet;
            if (!ok) { order = false; orderWho = who; }
            if (g_loud || !ok)
                std::printf("    %-40s palms %.2f shoulder %.2f back %.2f hip %.2f feet %.2f up %.2f  %.2f -> %.2f m/s\n",
                            who.c_str(), r.palms, r.shoulder, r.back, r.hip, r.feet, r.onFeet, r.in, r.out);
            ends[f] = r.end;
        }
        for (int f = 0; f < 2; ++f) spread.add(length(ends[f] - ends[2]), b.name);
    }
    hips.show("pelvis never lower than, m", hips.v >= 0.15);
    tmin.show("on the feet no sooner than, s", tmin.v >= 0.9);
    tmax.show("on the feet no later than, s", tmax.v <= 1.3);
    keep.show("share of the speed left", keep.v >= 0.60);
    check(order, "palms, shoulder, back, hip, feet, in that order", order ? 1 : 0);
    head.show("the head clears the ground by, m", head.v >= 0.01);
    deep.show("deepest skin below the ground, m", deep.v >= -0.02);
    fl.show("highest the rolling body floats, m", fl.v <= 0.02);
    popT.show("the trunk's worst jump in a 144 fps frame, m", popT.v <= 0.025);
    // Rolling at 13 rad/s from the back on to a hip a quarter of a metre away
    // is a thump of 3 m/s, 0.022 a frame, however well it is curled.
    // A palm that lands at a run loses 6 m/s along the ground and 3 m/s down:
    // that is 0.047 a frame, and a running knee that has to turn back is as fast.
    pop.show("a hand's or a foot's, m", pop.v <= 0.07);
    knee.show("a knee bent the wrong way", knee.v <= 0.0);
    bent.show("a knee folded no further than, deg", bent.v <= 146.0);
    joints.show("asks more than the joints have by, rad", joints.v <= 0.10);
    stretch.show("bones keep their length, m", stretch.v <= 0.001);
    spread.show("30 and 60 fps end where 144 does, m", spread.v <= 0.03);
    check(finite, "every pose is finite", finite ? 1 : 0);
    check(running, "it ends running", running ? 1 : 0);
}

static void testDiveWays() {
    std::printf("[eight ways, standing, running, crouched]\n");
    Worst hips(false), tmax(true), deep(false), fl(true), head(false), pop(true), popT(true), knee(true), joints(true);
    bool all = true;
    for (const BodyRow& b : kBodies)
        for (int mode = 0; mode < 3; ++mode)
            for (int k = 0; k < 8; ++k) {
                const float deg = (float)(k <= 4 ? k * 45 : k * 45 - 360);
                const DiveRun r = runDive(b, 144.0f, mode == 1 ? 1 : -1, deg, mode == 2, false);
                const char* how = mode == 0 ? "stand" : mode == 1 ? "jog" : "crouch";
                const std::string who = tag(b, 144, deg, how);
                all = all && r.began && r.how == RollEnd::Running;
                hips.add(r.watch.pelvisLow, who);
                tmax.add(r.onFeet, who);
                deep.add(r.watch.deepest, who + " " + partName((Part)r.watch.deepestPart) + " t " + std::to_string(r.watch.deepestAt));
                fl.add(r.floatMost, who);
                head.add(r.headLow, who);
                knee.add(r.watch.kneeBack, who);
                joints.add(r.watch.excess, who + " " + partName((Part)r.watch.excessWhich) + " t " + std::to_string(r.watch.excessAt));
                popT.add(r.watch.popTrunk, who + " bone " + std::to_string(r.watch.popTrunkBone) + " t " + std::to_string(r.watch.popTrunkAt));
                pop.add(r.watch.pop, who + " bone " + std::to_string(r.watch.popBone) + " t " + std::to_string(r.watch.popAt));
            }
    check(all, "all of them are taken and end on the feet", all ? 1 : 0);
    hips.show("pelvis never lower than, m", hips.v >= 0.14);
    tmax.show("on the feet no later than, s", tmax.v <= 1.6);
    head.show("the head clears the ground by, m", head.v >= 0.005);
    deep.show("deepest skin below the ground, m", deep.v >= -0.02);
    fl.show("highest the rolling body floats, m", fl.v <= 0.025);
    popT.show("the trunk's worst jump in a 144 fps frame, m", popT.v <= 0.025);
    // Rolling at 13 rad/s from the back on to a hip a quarter of a metre away
    // is a thump of 3 m/s, 0.022 a frame, however well it is curled.
    // A palm that lands at a run loses 6 m/s along the ground and 3 m/s down:
    // that is 0.047 a frame, and a running knee that has to turn back is as fast.
    pop.show("a hand's or a foot's, m", pop.v <= 0.07);
    knee.show("a knee bent the wrong way", knee.v <= 0.0);
    joints.show("asks more than the joints have by, rad", joints.v <= 0.10);
}

// ---------------------------------------------------------------------------
static float slopeAt(void* user, float, float z) { return *(const float*)user * std::max(z - 0.4f, 0.0f); }
static float acrossAt(void* user, float x, float) { return *(const float*)user * x; }

// Boxes, slopes and edges in the way of the same dive.
static void testDiveWorld() {
    std::printf("[a slope, a kerb, a wall, an edge]\n");
    {
        Worst deep(false), fl(true), pop(true), head(false);
        bool all = true;
        for (const BodyRow& b : kBodies)
            for (float grade : { -0.36f, -0.18f, 0.18f, 0.36f })
                for (int across = 0; across < 2; ++across) {
                    float g = grade;
                    AcroWorld w;
                    w.heightFn = across ? acrossAt : slopeAt;
                    w.heightUser = &g;
                    const DiveRun r = runDive(b, 60.0f, 2, 0, false, false, w);
                    char how[40];
                    std::snprintf(how, sizeof how, "%s slope %.2f", across ? "across a" : "down/up a", grade);
                    const std::string who = tag(b, 60, 0, how);
                    all = all && r.how == RollEnd::Running;
                    if (r.how != RollEnd::Running) std::printf("    %s: %s\n", who.c_str(), rollEndName(r.how));
                    deep.add(r.watch.deepest, who + " " + partName((Part)r.watch.deepestPart) + " t " + std::to_string(r.watch.deepestAt));
                    fl.add(r.floatMost, who);
                    head.add(r.headLow, who);
                }
        check(all, "slopes to 20 degrees end on the feet", all ? 1 : 0);
        deep.show("slope: deepest skin below the ground, m", deep.v >= -0.05);
        fl.show("slope: highest the rolling body floats, m", fl.v <= 0.05);
        head.show("slope: the head clears by, m", head.v >= 0.0);
    }
    for (int down = 0; down < 2; ++down) {
        // A kerb anywhere under the move: from the take-off to the last step.
        Worst deep(false), fl(true), pop(true);
        bool all = true;
        std::string bad;
        for (const BodyRow& b : kBodies)
            for (int i = 0; i < 14; ++i) {
                AcroWorld w;
                VaultBox kerb;
                kerb.half = Vec3(20, 0.15f, 20);
                const float at = 0.5f + 0.4f * (float)i;
                kerb.center = Vec3(0, 0, down ? at - 20.0f : at + 20.0f);
                w.boxes = &kerb; w.count = 1;
                w.groundY = 0.0f;
                const DiveRun r = runDive(b, 144.0f, 2, 0, false, false, w, Vec3(0, 0, 0), down ? 0.15f : 0.0f);
                const std::string who = tag(b, 144, 0, down ? "off a kerb" : "onto a kerb") + " at " + std::to_string(at);
                if (r.how != RollEnd::Running) { all = false; bad = who + " " + rollEndName(r.how); }
                deep.add(r.watch.deepest, who + " " + partName((Part)r.watch.deepestPart) + " t " + std::to_string(r.watch.deepestAt));
                fl.add(r.floatMost, who);
                pop.add(r.watch.popTrunk, who + " t " + std::to_string(r.watch.popTrunkAt));
            }
        check(all, down ? "down a 15 cm kerb it still ends on the feet" : "over a 15 cm kerb it still ends on the feet", all ? 1 : 0);
        if (!all) std::printf("          at %s\n", bad.c_str());
        deep.show("kerb: deepest skin below the ground, m", deep.v >= -0.06);
        fl.show("kerb: highest the rolling body floats, m", fl.v <= 0.17);
        pop.show("kerb: the trunk's worst jump, m", pop.v <= 0.045);
    }
    {
        // A wall somewhere along it, square and aslant.
        Worst in(true);
        bool hit = true, back = true;
        std::string bad;
        for (const BodyRow& b : kBodies)
            for (float fps : kFps)
                for (int i = 0; i < 10; ++i) {
                    AcroWorld w;
                    VaultBox wall;
                    const float at = 1.3f + 0.33f * (float)i;
                    wall.half = Vec3(10, 1.5f, 0.2f);
                    wall.center = Vec3(0, 1.5f, at + 0.2f);
                    w.boxes = &wall; w.count = 1;
                    const DiveRun r = runDive(b, fps, 2, 0, false, false, w);
                    const std::string who = tag(b, fps, 0, "wall") + " at " + std::to_string(at);
                    in.add(r.watch.inWall, who + " " + partName((Part)r.watch.inWallPart) + " t " + std::to_string(r.watch.inWallAt));
                    if (r.how != RollEnd::HitWall) { hit = false; bad = who + " " + rollEndName(r.how); }
                    if (r.out < 2.0f) back = false;
                }
        check(hit, "a wall in the way ends it as a real fall", hit ? 1 : 0);
        if (!hit) std::printf("          at %s\n", bad.c_str());
        check(back, "... with the speed still in it", back ? 1 : 0);
        in.show("skin inside the wall as the physics takes over, m", in.v <= 0.05);
    }
    {
        // An edge with nothing beyond it.
        bool off = true;
        std::string bad;
        Worst below(false);
        for (const BodyRow& b : kBodies)
            for (int i = 0; i < 9; ++i) {
                AcroWorld w;
                VaultBox roof;
                const float at = 0.9f + 0.4f * (float)i;
                roof.half = Vec3(20, 2.0f, 20);
                roof.center = Vec3(0, -2.0f, at - 20.0f);
                w.boxes = &roof; w.count = 1;
                w.groundY = -2.0f;
                const DiveRun r = runDive(b, 60.0f, 2, 0, false, false, w, Vec3(), 2.0f);
                const std::string who = tag(b, 60, 0, "edge") + " at " + std::to_string(at);
                if (r.how != RollEnd::OffLedge && r.end.z > at + 0.15f) { off = false; bad = who + " " + rollEndName(r.how) + " z " + std::to_string(r.end.z); }
                below.add(r.watch.deepest, who + " " + partName((Part)r.watch.deepestPart) + " t " + std::to_string(r.watch.deepestAt));
            }
        check(off, "over an edge it ends as a real flight", off ? 1 : 0);
        if (!off) std::printf("          at %s\n", bad.c_str());
        below.show("edge: deepest skin below a surface, m", below.v >= -0.06);
    }
    {
        // The flat one, and all of it a kilometre away.
        Worst deep(false), away(true), hips(false);
        bool all = true;
        for (const BodyRow& b : kBodies) {
            const DiveRun p = runDive(b, 60.0f, 2, 0, false, true);
            all = all && p.how == RollEnd::Prone;
            deep.add(p.watch.deepest, tag(b, 60, 0, "prone") + " " + partName((Part)p.watch.deepestPart) + " t " + std::to_string(p.watch.deepestAt));
            const DiveRun a = runDive(b, 60.0f, 2, 0, false, false), c = runDive(b, 60.0f, 2, 0, false, false, AcroWorld(), Vec3(1000, 0, 1000));
            away.add(length(c.end - Vec3(1000, 0, 1000) - a.end), tag(b, 60, 0, "1 km out"));
            away.add(std::fabs(c.watch.deepest - a.watch.deepest), tag(b, 60, 0, "1 km out, depth"));
            hips.add(p.watch.pelvisLow, tag(b, 60, 0, "prone"));
        }
        check(all, "staying down ends flat on the front", all ? 1 : 0);
        deep.show("prone: deepest skin below the ground, m", deep.v >= -0.02);
        hips.show("prone: pelvis never lower than, m", hips.v >= 0.08);
        away.show("a kilometre from the origin it is the same, m", away.v <= 0.02);
    }
}

#include "body_acro_climb.h"
#include "body_acro_car.h"

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], "-v")) g_loud = true;
    g_mesh.build();
    // body_acro.exe -trace <body 0..2> <gait -1..2> <deg> <crouch>: one dive, every frame.
    if (argc > 5 && !std::strcmp(argv[1], "-trace")) {
        g_trace = true;
        if (argc > 6) g_leg = std::atoi(argv[6]);
        runDive(kBodies[std::atoi(argv[2])], 144.0f, std::atoi(argv[3]), (float)std::atof(argv[4]), std::atoi(argv[5]) != 0, argc > 7);
        return 0;
    }
    // -climb <body> <wall, of stature> <gait> : up a wall, every frame.
    if (argc > 4 && !std::strcmp(argv[1], "-climb")) {
        g_trace = true;
        ClimbTry c;
        c.wall = (float)std::atof(argv[3]); c.gait = std::atoi(argv[4]);
        if (argc > 5) g_leg = std::atoi(argv[5]);
        if (argc > 6) { c.hangFor = 1.0f; }
        runClimb(kBodies[std::atoi(argv[2])], 144.0f, c);
        return 0;
    }
    // -hood <body> <gait> <angle> <car m/s> [limb] : over a bonnet, every frame.
    if (argc > 5 && !std::strcmp(argv[1], "-hood")) {
        g_trace = true;
        HoodTry c;
        c.gait = std::atoi(argv[3]); c.angle = (float)std::atof(argv[4]); c.car = (float)std::atof(argv[5]);
        if (argc > 6) g_leg = std::atoi(argv[6]);
        runHood(kBodies[std::atoi(argv[2])], 144.0f, c);
        return 0;
    }
    // -edge <body> <at> : off a roof, every frame.
    if (argc > 3 && !std::strcmp(argv[1], "-edge")) {
        g_trace = true;
        AcroWorld w;
        VaultBox roof;
        const float at = (float)std::atof(argv[3]);
        roof.half = Vec3(20, 2.0f, 20);
        roof.center = Vec3(0, -2.0f, at - 20.0f);
        w.boxes = &roof; w.count = 1;
        w.groundY = -2.0f;
        const DiveRun r = runDive(kBodies[std::atoi(argv[2])], 60.0f, 2, 0, false, false, w, Vec3(), 2.0f);
        std::printf("%s z %.2f\n", rollEndName(r.how), r.end.z);
        return 0;
    }
    if (argc > 3 && !std::strcmp(argv[1], "-slope")) {
        g_trace = true;
        AcroWorld w;
        float g = (float)std::atof(argv[3]);
        w.heightFn = slopeAt;
        w.heightUser = &g;
        const DiveRun r = runDive(kBodies[std::atoi(argv[2])], 60.0f, 2, 0, false, false, w);
        std::printf("%s z %.2f\n", rollEndName(r.how), r.end.z);
        return 0;
    }
    // A name runs one part: body_acro.exe dive | ways. The parts share nothing.
    const char* only = argc > 1 && argv[1][0] != '-' ? argv[1] : "";
    auto on = [&](const char* n) { return !*only || !std::strcmp(only, n); };
    if (on("dive")) testDive();
    if (on("ways")) testDiveWays();
    if (on("world")) testDiveWorld();
    if (on("climb")) testClimb();
    if (on("hang"))  testHang();
    if (on("lower")) testLower();
    if (on("hood"))  testHood();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
