// =============================================================================
//  touch_contact.cpp - people parted by their bodies: how much air is left, how
//  deep anybody goes, does it shake, what does it cost. docs/touch/PLAN.md, 6.
//
//  Everything is asked of the BodyShape of the finished pose, the frame as it
//  is drawn. "core" leaves the arms out: an arm that gives way is Brush's.
//
//    touch_contact.exe [cylinders] [fps=60] [1] [2] ...    "cylinders" = how the game was;
//                                                 numbers = only those parts
//
//  Build: node tools\phys\ctest.js touch_contact --wx --dir build_touch_shape
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\touch_contact.cpp
//        src\touch\BodyShape.cpp src\touch\BodyContact.cpp src\body\BodyTypes.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp
//        src\game\Physique.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//        /Fobuild\tobj\ /Fe:build\touch_contact.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "touch_stage.h"

using namespace pm;

static int g_fail = 0;
static bool g_old = false;
static float g_fps = 0.0f;                                      // "fps=60": only that one
static bool rate(float fps) { return g_fps <= 0.0f || fps == g_fps; }
static void check(bool ok, const char* what, double got, const char* unit = "") {
    std::printf("  %s  %-64s %8.3f %s\n", ok ? "ok  " : "FAIL", what, got, unit);
    if (!ok) ++g_fail;
}
static void setUp(TouchScene& sc, float dt) {
    sc.dt = dt;
    if (g_old) sc.parting = TouchParting::Cylinders;
}

int main(int argc, char** argv) {
    bool some = false, part[10] = {};
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "cylinders")) g_old = true;
        else if (!std::strncmp(argv[i], "fps=", 4)) g_fps = (float)std::atof(argv[i] + 4);
        else if (argv[i][0] >= '1' && argv[i][0] <= '9' && !argv[i][1]) some = part[argv[i][0] - '0'] = true;
    }
    const auto on = [&](int k) { return !some || part[k]; };
    char what[240];

    if (on(1)) std::printf("[1] leaning on each other: air between bodies, and the shake of it\n");
    const struct { const char* n; float yawMe, yawHim; } W[] = {
        { "face", 0.0f, PI }, { "back", 0.0f, 0.0f }, { "side", PI * 0.5f, PI * 0.5f }, { "corner", 0.6f, PI + 0.9f } };
    if (on(1)) for (const auto& w : W) for (float h : { 1.55f, 1.79f, 1.96f }) for (float fps : { 30.0f, 60.0f, 144.0f }) if (rate(fps)) {
        TouchScene sc; setUp(sc, 1.0f / fps);
        sc.add(1.79f, Vec3(0, 0, -0.5f), w.yawMe);
        sc.add(h, Vec3(0, 0, 0.5f), w.yawHim);
        // Each walks at the other and keeps walking, shoulders held as they are.
        sc[0].ctrl.setAimLock(true, w.yawMe); sc[1].ctrl.setAimLock(true, w.yawHim);
        sc.before = [&](float) {
            const Vec3 to = normalizeSafe(sc[1].pos() - sc[0].pos(), Vec3(0, 0, 1));
            const bool go = sc.time < 3.0f;
            sc[0].walk(go ? to : Vec3(), 0); sc[1].walk(go ? -to : Vec3(), 0);
        };
        float lo = 1e9f, hi = -1e9f, shake = 0.0f, press = 0.0f;
        int in = 0, seen = 0, run = 0, runMax = 0, shook = 0;           // frames deeper than 1 cm; 2.5 cm in a row
        float trunk = 0.0f, worstAt = 0.0f; TouchContact worst;
        const int n = (int)(5.0f * fps), from = (int)(2.0f * fps);      // pressing till 3 s, standing after
        for (int i = 0; i < n; ++i) {
            const Vec3 a = sc[0].pos(), b = sc[1].pos();
            sc.step();
            if (i < from) continue;
            const float gap = -sc.nearest(0, 1).depth;
            lo = std::min(lo, -sc.nearestCore(0, 1).depth);
            const TouchContact k = sc.nearestCore(0, 1);
            ++seen; if (k.depth > 0.0105f) ++in;
            run = k.depth > 0.025f ? run + 1 : 0; runMax = std::max(runMax, run);
            if (k.depth > worst.depth) { worst = k; worstAt = sc.time; }
            for (Part x : { Part::Pelvis, Part::Belly, Part::Chest, Part::Head })
                for (Part y : { Part::Pelvis, Part::Belly, Part::Chest, Part::Head })
                    trunk = std::max(trunk, touchCaps(sc[0].shape.at(x), sc[1].shape.at(y)).depth);
            const float move = std::max(lengthXZ(sc[0].pos() - a), lengthXZ(sc[1].pos() - b));
            if (sc.time < 3.0f) { press = std::max(press, move); hi = std::max(hi, gap); }
            if (sc.time > 3.5f) { shake = std::max(shake, move); if (move > 0.001f) ++shook; }
        }
        std::snprintf(what, sizeof what, "%-6s 1.79 / %.2f at %3.0f fps: gap %+.0f..%+.0f mm, trunks %+.0f; legs %s-%s at %.2f s, over 10 in %d%% of frames, over 25 for %d; a step of %.1f; standing (over 1 mm: %d frames)", w.n, h, fps,
                      lo * 1000, hi * 1000, -trunk * 1000, partName(worst.a), partName(worst.b), worstAt, 100 * in / seen, runMax, press * 1000, shook);
        check(trunk < 0.0105f && runMax <= 2 && hi < 0.04f && shake < 0.001f, what, shake * 1000, "mm/fr");
    }

    if (on(2)) std::printf("[2] going straight into somebody who stands\n");
    if (on(2)) for (float fps : { 30.0f, 60.0f, 144.0f }) if (rate(fps)) for (int gait : { 0, 1, 2 }) for (float off : { 0.0f, 0.3f, 0.5f }) {
        TouchScene sc; setUp(sc, 1.0f / fps);
        TouchPerson& me = sc.add(1.79f, Vec3(), 0.0f);
        TouchPerson& him = sc.add(1.79f, Vec3(off, 0, 5), PI);
        me.walk(Vec3(0, 0, 1), gait);
        float core = 0, all = 0, jerk = 0, speed = 0; int run = 0, runMax = 0, runAll = 0, runAllMax = 0;
        TouchContact wc, wa;
        float met = -1.0f, past = -1.0f;                                // when they met, and when he was behind
        for (int i = 0; i < (int)(6.0f * fps); ++i) {
            const Vec3 p = him.pos();
            speed = std::max(speed, me.ctrl.state().speed);
            sc.step();
            jerk = std::max(jerk, lengthXZ(him.pos() - p));
            if (met < 0.0f && sc.nearest(0, 1).depth > -0.05f) met = sc.time;
            if (past < 0.0f && me.pos().z > him.pos().z + 0.1f) past = sc.time;
            const TouchContact k = sc.nearestCore(0, 1), a = sc.nearest(0, 1);
            if (k.depth > core) { core = k.depth; wc = k; }
            if (a.depth > all) { all = a.depth; wa = a; }
            run = k.depth > 0.02f ? run + 1 : 0; runMax = std::max(runMax, run);
            runAll = a.depth > 0.02f ? runAll + 1 : 0; runAllMax = std::max(runAllMax, runAll);
        }
        std::snprintf(what, sizeof what, "%3.0f fps %.1f m/s off %.1f: core %s-%s %.0f mm/%d fr; arms too %.0f mm/%d fr; past in %.1f s; he %.0f mm/fr, moved, m",
                      fps, speed, off, partName(wc.a), partName(wc.b), core * 1000, runMax, all * 1000, runAllMax, past < 0.0f ? 99.0f : past - met, jerk * 1000);
        check((core < 0.02f || runMax <= 2) && (off < 0.2f || (past > 0.0f && past - met < 2.0f)), what, lengthXZ(him.pos() - Vec3(off, 0, 5)));
    }

    if (on(3)) std::printf("[3] six in a huddle, everybody wants the middle\n");
    if (on(3)) for (float fps : { 30.0f, 60.0f, 144.0f }) if (rate(fps)) {
        TouchScene sc; setUp(sc, 1.0f / fps);
        const float H[6] = { 1.79f, 1.55f, 1.96f, 1.70f, 1.85f, 1.62f };
        for (int i = 0; i < 6; ++i) {
            const float a = TWO_PI * (float)i / 6.0f;
            sc.add(H[i], Vec3(std::sin(a), 0, std::cos(a)) * 2.0f, a + PI);
        }
        sc.before = [&](float) {
            for (int i = 0; i < 6; ++i) {
                const Vec3 to = -sc[i].pos();
                sc[i].walk(sc.time < 3.0f && lengthXZ(to) > 0.05f ? normalize(to) : Vec3(), 0);
            }
        };
        float core = 0, shake = 0; int run = 0, runMax = 0, shook = 0;
        for (int i = 0; i < (int)(6.0f * fps); ++i) {
            Vec3 p[6]; for (int k = 0; k < 6; ++k) p[k] = sc[k].pos();
            sc.step();
            float d = 0;
            for (int a = 0; a < 6; ++a) for (int b = a + 1; b < 6; ++b) d = std::max(d, sc.nearestCore(a, b).depth);
            core = std::max(core, d); run = d > 0.02f ? run + 1 : 0; runMax = std::max(runMax, run);
            float moved = 0;
            for (int k = 0; k < 6; ++k) moved = std::max(moved, lengthXZ(sc[k].pos() - p[k]));
            if (sc.time > 5.0f) { shake = std::max(shake, moved); if (moved > 0.001f) ++shook; }
        }
        std::snprintf(what, sizeof what, "%3.0f fps: core %.0f mm, %d frames in a row over 20; at rest %d frames over 1 mm, worst", fps, core * 1000, runMax, shook);
        check((core < 0.02f || runMax <= 2) && shake < 0.001f, what, shake * 1000);
    }

    if (on(4)) {
        std::printf("[4] cost: 40 people, 10 pairs pressed together\n");
        TouchScene sc;
        for (int i = 0; i < 40; ++i) {
            const bool near = i < 20;
            sc.add(1.60f + 0.01f * (float)i, Vec3((float)(i / 2) * 4.0f, 0, i % 2 ? (near ? 0.6f : 2.5f) : 0.0f), i % 2 ? PI : 0.0f);
            if (near) sc[i].walk(Vec3(0, 0, i % 2 ? -1.0f : 1.0f), 0);
        }
        for (int i = 0; i < 90; ++i) sc.step();
        std::vector<Pose> keep;
        for (int i = 0; i < 40; ++i) keep.push_back(sc[i].pose);
        std::vector<double> all; double feet = 0;
        int pairs = 0;
        for (int i = 0; i < 20; i += 2) pairs += sc.nearest(i, i + 1).depth > -0.01f;
        using Clock = std::chrono::high_resolution_clock;
        for (int r = 0; r < 600; ++r) {
            for (int i = 0; i < 40; ++i) sc[i].pose = keep[(size_t)i];
            const auto t0 = Clock::now();
            sc.contact.begin();
            for (int i = 0; i < 40; ++i) sc.contact.add(sc[i].rig, sc[i].pose, sc[i].ctrl, false, i);
            sc.contact.solve(sc.dt);
            const auto t1 = Clock::now();
            sc.contact.settle(sc.dt);
            const auto t2 = Clock::now();
            all.push_back(std::chrono::duration<double, std::milli>(t2 - t0).count());
            feet += std::chrono::duration<double, std::milli>(t2 - t1).count() / 600;
        }
        double sum = 0; for (double x : all) sum += x / 600;
        std::sort(all.begin(), all.end());
        std::snprintf(what, sizeof what, "median ms (average %.3f, feet of it %.3f, 95%% under %.3f; %d pairs touch)", sum, feet, all[570], pairs);
        check(all[300] < 0.3 && pairs == 10, what, all[300], "ms");
    }

    if (on(5)) std::printf("[5] walking over somebody who has been knocked down, and staying there while they get up\n");
    if (on(5)) for (float fps : { 30.0f, 60.0f, 144.0f }) if (rate(fps)) for (float from : { 0.0f, 0.5f, 1.0f, 1.5f }) {
        TouchScene sc; setUp(sc, 1.0f / fps);
        TouchPerson& me = sc.add(1.79f, Vec3(0, 0, 6), PI);
        TouchPerson& him = sc.add(1.79f, Vec3(), 0.0f);
        him.fall.knock(him.ctrl, Vec3(0, 0, -4.0f), 1.3f);
        for (int i = 0; i < (int)(1.6f * fps); ++i) sc.step();
        const Vec3 lies = him.at(him.rig.spine2);
        const Vec3 side(std::sin(from * PI), 0, std::cos(from * PI));
        me.ctrl.init(Vec3(lies.x, 0, lies.z) + side * 1.6f, from * PI + PI);
        me.loco.reset(me.ctrl.state()); me.loco.update(me.ctrl.state(), sc.dt, me.pose);
        float trunk = 0, stand = 0, jerk = 0, nearest = 9; int run = 0, runMax = 0; const float down = him.fall.grounded() ? 1.0f : 0.0f;
        for (int i = 0; i < (int)(7.0f * fps); ++i) {
            const Vec3 to(him.at(him.rig.spine2).x - me.pos().x, 0, him.at(him.rig.spine2).z - me.pos().z);
            me.walk(sc.time < 5.0f && length(to) > 0.05f ? normalize(to) : Vec3(), 0);
            const Vec3 p = me.pos();
            sc.step();
            jerk = std::max(jerk, lengthXZ(me.pos() - p));
            nearest = std::min(nearest, length(to));
            float d = 0;
            for (Part x : { Part::Pelvis, Part::Belly, Part::Chest, Part::Head })
                for (Part y : { Part::Pelvis, Part::Belly, Part::Chest, Part::Head })
                    d = std::max(d, touchCaps(sc[0].shape.at(x), sc[1].shape.at(y)).depth);
            trunk = std::max(trunk, d);
            run = d > 0.02f ? run + 1 : 0; runMax = std::max(runMax, run);
            if (!him.fall.active()) stand = std::max(stand, sc.nearestCore(0, 1).depth);
        }
        std::snprintf(what, sizeof what, "%3.0f fps from %3.0f deg (down %.0f, up %d): trunks %.0f mm in, %d frames over 20; came to %.2f m; up again core %.0f; biggest step, mm", fps, from * 180, down,
                      him.fall.active() ? 0 : 1, trunk * 1000, runMax, nearest, stand * 1000);
        check(runMax <= 2 && jerk * fps < 3.0f, what, jerk * 1000);
    }

    if (part[9]) {                                              // one meeting, frame by frame
        TouchScene sc; setUp(sc, 1.0f / 60.0f);
        const float off = argc > 2 ? (float)std::atof(argv[2]) : 0.0f;
        const int gait = argc > 3 ? std::atoi(argv[3]) : 0;
        sc.add(1.79f, Vec3(0, 0, 0), 0.0f).walk(Vec3(0, 0, 1), gait);
        sc.add(1.79f, Vec3(off, 0, 2.5f), PI);
        for (int i = 0; i < 260; ++i) {
            if (argc > 5) {
                const Vec3 to = normalizeSafe(sc[1].pos() - sc[0].pos(), Vec3(0, 0, 1));
                sc[0].ctrl.setAimLock(true, (float)std::atof(argv[4])); sc[1].ctrl.setAimLock(true, (float)std::atof(argv[5]));
                sc[0].walk(sc.time < 3.0f ? to : Vec3(), 0); sc[1].walk(sc.time < 3.0f ? -to : Vec3(), 0);
            }
            sc.step();
            const TouchContact k = sc.nearestCore(0, 1), a = sc.nearest(0, 1);
            if (k.depth < -0.25f) continue;
            std::printf("%3d me %+.3f %+.3f v %+.2f  him %+.3f %+.3f v %+.2f %+.2f | core %+4.0f %s-%s  all %+4.0f %s-%s  rows %d\n", i, sc[0].pos().x, sc[0].pos().z,
                        sc[0].ctrl.state().velocity.z, sc[1].pos().x, sc[1].pos().z, sc[1].ctrl.state().velocity.x, sc[1].ctrl.state().velocity.z,
                        k.depth * 1000, partName(k.a), partName(k.b), a.depth * 1000, partName(a.a), partName(a.b), (int)sc.contact.touches().size());
        }
    }

    std::printf(g_fail ? "%d FAILED\n" : "all ok\n", g_fail);
    return g_fail ? 1 : 0;
}
