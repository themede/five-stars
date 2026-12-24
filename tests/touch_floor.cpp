// =============================================================================
//  touch_floor.cpp - getting past somebody on the ground, measured on the drawn
//  body: over the legs, round the trunk, tripping at a run, coming down on
//  somebody, two who fell together, getting up where another stands.
//
//    touch_floor.exe [old]       old = the cylinders of 24 December, judged by nobody
//
//  Build: node tools\phys\ctest.js touch_floor --wx --dir build_touch_floor
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\touch_floor.cpp
//       src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       /Fobuild\tobj\ /Fe:build\touch_floor.exe
// =============================================================================
#include <chrono>
#include <cstring>
#include "touch_floor_scene.h"

using namespace pm;

static bool g_old = false;
static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (g_old) { std::printf("  old   %-62s %.3f\n", what, got); return; }
    std::printf("  %s  %-62s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Walked {
    float in = -1e9f, jump = 0.0f, slip = 0.0f, stretch = 0.0f, time = 0.0f, hips = 0.0f;
    int inside = 0;
    bool passed = false, fell = false;
    Part a = Part::Chest, b = Part::Chest;
    float at = 0.0f;
    char state = '-';                    // the leg that was in: s swinging, p planted
};

static Walked walkPast(float hw, float hl, const Cross& c, int gait, bool faceDown, float side, float dt) {
    FloorScene f;
    f.old = g_old;
    f.sc.dt = 1.0f / 60.0f;
    const int me = crossing(f, hw, hl, c, gait, faceDown, side);
    f.sc.dt = dt;
    Walked r;
    TouchPerson& p = f.sc[me];
    Vec3 foot[2], hips;
    for (int i = 0; i < (int)(6.0f / dt); ++i) {
        f.step();
        if (p.fall.active()) { r.fell = true; break; }
        const TouchContact t = f.sc.nearest(me, 0);
        if (t.depth > r.in) { r.in = t.depth; r.a = t.a; r.b = t.b; r.at = f.sc.time;
            r.state = t.a < Part::ThighL ? '-' : p.loco.legDebug(((int)t.a - (int)Part::ThighL) & 1).swinging ? 's' : 'p'; }
        if (t.depth > 0.03f) ++r.inside;
        for (int s = 0; s < 2; ++s) {
            const Vec3 a = p.at(p.rig.foot[s]);
            if (i > 0) {
                r.jump = std::max(r.jump, length(a - foot[s]) / dt);
                if (!p.loco.legDebug(s).swinging && a.y < p.rig.ankleHeight * 1.05f)
                    r.slip = std::max(r.slip, lengthXZ(a - foot[s]) / dt);
            }
            foot[s] = a;
        }
        const Vec3 h = p.at(p.rig.pelvis);
        if (i > 1) r.hips = std::max(r.hips, std::fabs(h.y - hips.y) / dt);
        hips = h;
        if (p.pos().z * side > f.sc[0].pos().z * side + 1.0f) { r.passed = true; r.time = (float)i * dt; break; }
    }
    return r;
}

static void crossings() {
    const char* gaits[3] = { "walk", "jog", "run" };
    for (int gait = 0; gait < 3; ++gait) {
        std::printf("[%s across somebody lying down]\n", gaits[gait]);
        for (const Cross& c : kCross) {
            Walked worst;
            int inside = 0, n = 0, fell = 0, passed = 0;
            float jump = 0, slip = 0, time = 0, hips = 0;
            char where[96] = "";
            for (const float hw : { 1.55f, 1.79f, 1.96f }) for (const bool down : { true, false })
                for (const float side : { 1.0f, -1.0f }) for (const float fps : { 30.0f, 60.0f, 144.0f }) {
                    const Walked w = walkPast(hw, 1.79f, c, gait, down, side, 1.0f / fps);
                    ++n; fell += w.fell; passed += w.passed; inside += w.inside > 0;
                    jump = std::max(jump, w.jump); slip = std::max(slip, w.slip);
                    time = std::max(time, w.time); hips = std::max(hips, w.hips);
                    if (w.in > worst.in) {
                        worst = w;
                        std::snprintf(where, sizeof where, "%s%c-%s h%.2f %s side%+.0f %.0ffps", partName(w.a), w.state, partName(w.b),
                                      hw, down ? "prone" : "supine", side, fps);
                    }
                }
            std::printf("  %-6s in %+.3f (%s), runs over 3 cm %d of %d; passed %d, fell %d, %.1f s; foot %.1f m/s, planted slip %.2f, hips %.2f m/s\n",
                        c.name, worst.in, where, inside, n, passed, fell, time, jump, slip, hips);
            char what[80];
            std::snprintf(what, sizeof what, "%s over the %s: deepest, m", gaits[gait], c.name);
            check(worst.in <= 0.03f, what, worst.in);
            check(passed + fell == n, "  everybody got past or fell", passed + fell);
            if (gait < 2) check(fell == 0, "  nobody falls at this pace", fell);
        }
    }
}

// Deepest overlap while both are on the ground, and how it ends.
static void falls() {
    std::printf("[a run into somebody lying: the fall itself]\n");
    for (const Cross& c : kCross) {
        FloorScene f; f.old = g_old;
        const int me = crossing(f, 1.79f, 1.79f, c, 2, true);
        f.bend[(size_t)me] = 0;
        float in = -1e9f, last = 0; int frames = 0; bool fell = false; Part a = Part::Chest, b = Part::Chest; float at = 0;
        for (int i = 0; i < 240; ++i) {
            f.step();
            TouchPerson& p = f.sc[me];
            if (p.fall.active()) { fell = true; p.walk(Vec3(), 0); }
            if (fell && p.fall.grounded()) p.fall.holdDown();
            const TouchContact t = f.sc.nearest(me, 0);
            last = t.depth;
            if (t.depth > in) { in = t.depth; a = t.a; b = t.b; at = f.sc.time; }
            frames += t.depth > 0.03f;
        }
        std::printf("  %-6s fell %d, deepest %+.3f (%s-%s at %.2f s), %d frames, at rest %+.3f\n", c.name, fell, in, partName(a), partName(b), at, frames, last);
        check(fell, "  a sprint into a body is a fall", fell);
        check(in <= 0.06f, "  deepest while falling over it, m", in);
        check(last <= 0.01f, "  lying beside each other in the end, m", last);
    }
}

static void onto() {
    std::printf("[somebody falls on somebody standing]\n");
    float soft = 0, hard = 0;
    for (const float v : { 1.8f, 3.0f, 5.0f }) {
        FloorScene f; f.old = g_old;
        TouchPerson& a = f.add(1.79f, Vec3(), 0.0f);
        TouchPerson& b = f.add(1.79f, Vec3(0.1f, 0, 1.0f), PI);
        for (int i = 0; i < 30; ++i) f.step();
        a.fall.knock(a.ctrl, Vec3(0, 0, v), 1.4f);
        int hits = 0, long_ = 0; float blow = 0, core = -1e9f; float in = -1e9f, fast = 0; bool stag = false, down = false; const Vec3 from = b.pos();
        Vec3 was = b.at(b.rig.chest); float last = 0;
        for (int i = 0; i < 150; ++i) {
            f.hold[0] = 1; if (b.fall.grounded()) f.hold[1] = 1;
            f.step(); hits += f.floor.hits();
            if (f.floor.hits()) blow = length(b.ctrl.state().velocity);
            {
                BodyShape x = f.sc[0].shape, y = f.sc[1].shape;
                for (int k = (int)Part::UpperArmL; k <= (int)Part::HandR; ++k) x.cap[k].a = x.cap[k].b = y.cap[k].a = y.cap[k].b = Vec3(0, 90, 0);
                for (int k = (int)Part::UpperArmL; k <= (int)Part::HandR; ++k) y.cap[k].a = y.cap[k].b = Vec3(0, -90, 0);
                const float d = nearestTouch(x, y).depth;
                core = std::max(core, d); long_ += d > 0.05f;
            }
            stag |= b.fall.staggering(); down |= b.fall.grounded();
            fast = std::max(fast, length(b.at(b.rig.chest) - was) * 60.0f); was = b.at(b.rig.chest);
            last = f.sc.nearest(0, 1).depth; in = std::max(in, last);
        }
        std::printf("  %.1f m/s: %d blows, %s, moved %.2f m, chest up to %.1f m/s, deepest %+.3f, without arms %+.3f, %d frames over 5 cm, end %+.3f\n", v, hits,
                    down ? "down" : stag ? "staggered" : "stood", lengthXZ(b.pos() - from), fast, in, core, long_, last);
        check(hits == 1, "  one blow", hits);
        check(last <= 0.01f, "  not in each other in the end, m", last);
        if (v < 2) soft = blow; else hard = blow;
    }
    check(hard > soft, "a harder fall is a harder blow, m/s", hard - soft);
}

static void together() {
    std::printf("[two fall in the same place]\n");
    int n = 0, bad = 0; float worst = -1e9f, moved = 0, step = 0;
    for (float yaw = 0.0f; yaw < 6.2f; yaw += 0.7f) for (const float d : { 0.45f, 0.8f }) {
        FloorScene f; f.old = g_old;
        TouchPerson& a = f.add(1.79f, Vec3(), 0.0f);
        TouchPerson& b = f.add(1.70f, Vec3(0, 0, d), 0.0f);
        a.fall.knock(a.ctrl, Vec3(0, 0, 3), 1.4f);
        b.fall.knock(b.ctrl, Vec3(std::sin(yaw) * 3, 0, std::cos(yaw) * 3), 1.4f);
        f.hold[0] = f.hold[1] = 1;
        Vec3 pa = a.pos(); float in = 0;
        for (int i = 0; i < 240; ++i) {
            f.step(); in = f.sc.nearest(0, 1).depth;
            if (i > 90) step = std::max(step, lengthXZ(a.pos() - pa) * 60.0f);
            pa = a.pos();
        }
        ++n; bad += in > 0.02f; worst = std::max(worst, in); moved = std::max(moved, lengthXZ(a.pos()));
    }
    std::printf("  %d pairs, %d still inside each other after 4 s, worst %+.3f, up to %.1f m/s apart\n", n, bad, worst, step);
    check(bad == 0, "nobody rests inside anybody, m", worst);
}

static void riser() {
    std::printf("[getting up where somebody stands]\n");
    for (const float off : { 0.0f, 0.25f }) {
        FloorScene f; f.old = g_old;
        TouchPerson& a = f.add(1.79f, Vec3(), 0.0f);
        a.fall.knock(a.ctrl, Vec3(0, 0, 3.0f), 1.2f);
        for (int i = 0; i < 40; ++i) f.step();
        const Vec3 at = a.pos();
        TouchPerson& b = f.add(1.79f, Vec3(at.x + 0.34f, 0, at.z + off), 0.0f);
        float in = -1e9f, fast = 0; Vec3 pb = b.pos(); const Vec3 b0 = pb; int late = 0;
        for (int i = 0; i < 300; ++i) {
            f.step();
            // He was put there, half on the other's arm: count from the get up.
            if (a.fall.phase() == FallPhase::Down || a.fall.phase() == FallPhase::Falling) { pb = b.pos(); continue; }
            const float d = f.sc.nearest(0, 1).depth;
            if (d > in) in = d;
            late += d > 0.03f;
            fast = std::max(fast, lengthXZ(b.pos() - pb) * 60.0f); pb = b.pos();
        }
        std::printf("  off %.2f: deepest %+.3f, %d frames over 3 cm, bystander moved %.2f m at up to %.1f m/s, up: %d\n",
                    off, in, late, lengthXZ(b.pos() - b0), fast, !a.fall.active());
        check(in <= 0.03f, "  not through each other, m", in);
        check(!a.fall.active(), "  and is up", !a.fall.active());
    }
}

static void untouched() {
    std::printf("[nobody near: the gait to the last bit]\n");
    FloorScene a, b; b.old = true;
    a.add(1.79f, Vec3(), 0.0f); b.add(1.79f, Vec3(), 0.0f);
    a.lying(1.79f, Vec3(9, 0, 0), 0.0f, Vec3(0, 0, 4)); b.lying(1.79f, Vec3(9, 0, 0), 0.0f, Vec3(0, 0, 4));
    a.sc[0].walk(Vec3(0, 0, 1), 1); b.sc[0].walk(Vec3(0, 0, 1), 1);
    float d = 0;
    for (int i = 0; i < 200; ++i) {
        a.step(); b.step();
        for (size_t k = 0; k < a.sc[0].pose.worldPos.size(); ++k)
            d = std::max(d, length(a.sc[0].pose.worldPos[k] - b.sc[0].pose.worldPos[k]));
    }
    check(d == 0.0f, "difference, m", d);
}

static void cost() {
    std::printf("[forty people, ten on the ground, ten walking over them]\n");
    FloorScene f;
    for (int i = 0; i < 10; ++i) f.add(1.79f, Vec3(4.0f * i, 0, 0), PI * 0.5f).fall.knock(f.sc[i].ctrl, Vec3(4, 0, 0), 1.2f);
    for (int i = 0; i < 10; ++i) f.hold[(size_t)i] = 1;
    for (int i = 0; i < 90; ++i) f.step();
    for (int i = 0; i < 10; ++i) f.add(1.79f, Vec3(f.sc[i].shape.at(Part::ShinL).a.x, 0, -1.2f), 0.0f).walk(Vec3(0, 0, 1), 0);
    for (int i = 0; i < 20; ++i) f.add(1.79f, Vec3(4.0f * i, 0, 30.0f), 0.0f).walk(Vec3(0, 0, 1), 0);
    std::vector<double> all;
    for (int i = 0; i < 120; ++i) {
        f.step();
        std::vector<FloorMan> men;
        for (int j = 0; j < f.sc.count(); ++j) men.push_back({ j, &f.sc[j].rig, &f.sc[j].pose, &f.sc[j].ctrl, &f.sc[j].fall, 0.0f });
        std::vector<Pose> pose; std::vector<Underfoot> u = f.under; FloorPeople fp = f.floor;
        for (int j = 0; j < f.sc.count(); ++j) pose.push_back(f.sc[j].pose);
        const auto t0 = std::chrono::steady_clock::now();
        fp.gather(men.data(), (int)men.size(), f.sc.dt);
        fp.meet(f.sc.dt);
        for (size_t j = 0; j < u.size(); ++j)
            if (!f.sc[(int)j].fall.active()) u[j].walk(f.sc.dt, fp, (int)j, f.sc[(int)j].ctrl.state(), f.sc[(int)j].loco, pose[j]);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        all.push_back(ms);
    }
    // The middle frame: on a busy machine the mean is somebody else's program.
    std::sort(all.begin(), all.end());
    double sum = 0;
    for (double v : all) sum += v;
    const double mid = all[all.size() / 2];
    std::printf("  %.3f ms in the middle frame, mean %.3f, worst %.3f\n", mid, sum / (double)all.size(), all.back());
    check(mid <= 0.3, "ms a frame", mid);
}

int main(int argc, char** argv) {
    g_old = argc > 1 && !std::strcmp(argv[1], "old");
    crossings();
    falls();
    onto();
    together();
    riser();
    if (!g_old) { untouched(); cost(); }
    std::printf(g_fail ? "\n%d FAILED\n" : "\nall ok\n", g_fail);
    return g_fail ? 1 : 0;
}
