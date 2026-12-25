// =============================================================================
//  player_steady.cpp - the player keeps his feet (docs/body/ROUND2.md, "The player
//  is steady"): a trip, a slip, a kerb, somebody lying, a bump and a wall never
//  put him down, at any speed he has, and never keep the stick from him for long.
//  The same things put others down, and a real fall is still one for him too.
//  Second part: a blow from the fists is caught on feet that stand.
//
//    player_steady.exe [fps]
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\player_steady.cpp
//        src\anim\Knockdown.cpp src\anim\Skeleton.cpp src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\player_steady.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "../src/anim/Knockdown.h"

using namespace pm;

static int g_red = 0;
static void check(bool ok, const char* what, double got, double want) {
    std::printf("  %s  %-60s %8.3f  (%.3f)\n", ok ? "ok  " : "FAIL", what, got, want);
    if (!ok) ++g_red;
}

static const Vec3 O(1000.0f, 0.0f, -730.0f);

struct Man {
    HumanRig rig; Character ctrl; Knockdown fall; Pose pose; Physique phys;
    void init(float height, bool player) {
        phys = makePhysique(height, 0.0f);
        rig.build(height);
        ctrl.init(O, 0.0f); ctrl.applyPhysique(phys);
        fall.init(&rig, 9u); fall.setBody(phys);
        fall.cfg.peopleProof = player;
        pose.init(rig.skel);
        stand();
    }
    void stand() {
        pose.resetToBind(rig.skel);
        pose.localPos[(size_t)rig.root] = ctrl.state().pos;
        pose.localRot[(size_t)rig.root] = Quat::rotY(ctrl.state().yaw);
        pose.computeWorld(rig.skel);
    }
};

enum What { Trip, Slip, Kerb, Lying, Bump, Wall, LowWall, kWhat };
static const char* const kName[kWhat] = { "a trip", "a slip on ice", "a kerb", "somebody lying", "run into by a sprinter", "a wall", "a bench" };

static HitResult meet(Man& m, What w) {
    const Vec3 v = m.ctrl.state().velocity;
    const float speed = lengthXZ(v);
    switch (w) {
    case Trip:    return m.fall.trip(m.ctrl, 1.15f);
    case Slip:    return m.fall.slip(m.ctrl, 1.0f);
    case Kerb:    return m.fall.stumble(m.ctrl, 0.22f);
    case Lying:   return m.fall.overSomebody(m.ctrl, 1.0f);
    case Bump:    return m.fall.bumped(m.ctrl, Vec3(0.4f, 0, -1.0f) * (3.2f * m.phys.mass), 0.64f * m.phys.height);
    case Wall:    return m.fall.slam(m.ctrl, speed, Vec3(0, 0, -1));
    default:      return m.fall.slam(m.ctrl, speed, Vec3(0, 0, -1), 0.45f);
    }
}

int main(int argc, char** argv) {
    const float only = argc > 1 ? (float)std::atof(argv[1]) : 0.0f;      // of the blows: that frame rate alone
    std::printf("Small things and the player\n");
    for (int w = 0; w < kWhat; ++w) {
        int runs = 0, down = 0, others = 0;
        float held = 0.0f, over = 0.0f, kept = 9.0f;
        for (int gait = 0; gait < 3; ++gait) for (float fps : { 15.0f, 20.0f, 30.0f, 60.0f, 144.0f })
            for (float h : { 1.55f, 1.79f, 1.96f }) for (float grip : { 1.0f, 0.25f }) for (int who = 0; who < 2; ++who) {
                static Man m;
                m.init(h, who == 0);
                m.ctrl.setTraction(grip);
                const float dt = 1.0f / fps;
                for (float t = 0.0f; t < 4.0f; t += dt) m.ctrl.update(Vec3(0, 0, 1), gait, dt);
                m.stand();
                const float had = lengthXZ(m.ctrl.state().velocity);
                meet(m, (What)w);
                bool fell = false;
                float lost = 0.0f;
                for (float t = 0.0f; t < 2.0f; t += dt) {
                    m.ctrl.update(Vec3(0, 0, 1), gait, dt);
                    if (m.fall.active()) { m.fall.update(dt, m.ctrl, m.pose); lost += dt; }
                    else m.stand();
                    fell = fell || m.fall.phase() > FallPhase::Stagger;
                }
                if (who) { others += fell; continue; }
                ++runs; down += fell;
                held = std::max(held, lost);
                over = std::max(over, lost - dt);
                if (w < Wall) kept = std::min(kept, lengthXZ(m.ctrl.state().velocity) / std::max(had, 0.1f));
            }
        char line[96];
        std::snprintf(line, sizeof line, "%s: the player down, of %d (others %d)", kName[w], runs, others);
        check(down == 0, line, down, 0);
        check(over <= 0.35f, "   ... longest without the stick, a frame less, s", over, 0.35);
        if (w < Wall) check(kept > 0.85f, "   ... of his speed again after 2 s", kept, 0.85);
        if (w == Trip) check(others > 0, "   ... and it does put others down", others, 1);
    }

    std::printf("\nReal falls are his too\n");
    for (int how = 0; how < 4; ++how) {
        int down = 0, runs = 0;
        for (float fps : { 15.0f, 60.0f, 144.0f }) for (int gait = -1; gait < 3; ++gait) {
            static Man m;
            m.init(1.79f, true);
            const float dt = 1.0f / fps;
            for (float t = 0.0f; t < 3.0f && gait >= 0; t += dt) m.ctrl.update(Vec3(0, 0, 1), gait, dt);
            m.stand();
            if (how == 0) m.fall.collapse(m.ctrl);
            if (how == 1) m.fall.strike(m.ctrl, Vec3(6, 0, 0), 0.5f);
            if (how == 2) m.fall.hit(m.ctrl, Vec3(0, 0, -4.5f * m.phys.mass), 1.5f);
            if (how == 3) { m.fall.slam(m.ctrl, 5.0f, Vec3(0, 0, -1)); m.fall.collapse(m.ctrl); }
            bool fell = false;
            for (float t = 0.0f; t < 2.0f && !fell; t += dt) { m.fall.update(dt, m.ctrl, m.pose); fell = m.fall.grounded(); }
            ++runs; down += fell;
        }
        const char* const n[4] = { "health gone", "a car at 6 m/s", "a finishing blow", "health gone in a stagger" };
        check(down == runs, n[how], down, runs);
    }

    std::printf("\nA blow to the face, caught on his feet\n");
    float slide = 0.0f, air = 0.0f, both = 0.0f, longest = 0.0f, jump = 0.0f, sink = 0.0f;
    int fell = 0, steps = 0;
    for (float fps : { 15.0f, 30.0f, 60.0f, 144.0f }) for (float h : { 1.55f, 1.79f, 1.96f }) for (float share : { 0.3f, 0.6f, 0.9f, 1.4f })
        for (float deg : { 0.0f, 90.0f, 180.0f }) {
            if (only > 0.0f && fps != only) continue;
            static Man m;
            m.init(h, false);
            const float dt = 1.0f / fps;
            BalanceRace r;
            r.setBody(m.fall.cfg);
            const Vec3 way(std::sin(deg * DEG2RAD), 0, std::cos(deg * DEG2RAD));
            const float J = share * r.losingSpeed() / Knockdown::comSpeedOf(m.fall.cfg, 1.0f, 0.92f * h);
            m.fall.hit(m.ctrl, way * J, 0.92f * h);
            Vec3 sole[2], head = m.pose.worldPos[(size_t)m.rig.head];
            bool was[2] = {};
            float up[2] = {}, none = 0.0f, t = 0.0f;
            for (; t < 4.0f && m.fall.active(); t += dt) {
                m.fall.update(dt, m.ctrl, m.pose);
                if (m.fall.phase() > FallPhase::Stagger) { ++fell; break; }
                const Vec3 now = m.pose.worldPos[(size_t)m.rig.head];
                jump = std::max(jump, length(now - head) / dt);
                head = now;
                for (int i = 0; i < 2; ++i) {
                    const Vec3 at = m.pose.worldPos[(size_t)m.rig.toe[i]];
                    const bool on = m.fall.staggering() && m.fall.planted(i);
                    if (on && was[i]) slide = std::max(slide, lengthXZ(at - sole[i]) / dt);
                    sole[i] = at; was[i] = on;
                    up[i] = on ? 0.0f : up[i] + dt;
                    air = std::max(air, up[i] - dt);             // it left and came down within a frame
                    sink = std::max(sink, -at.y);
                }
                none = was[0] || was[1] ? 0.0f : none + dt;
                both = std::max(both, none - dt);
            }
            steps = std::max(steps, m.fall.steps());
            longest = std::max(longest, t);
        }
    std::printf("  of 144 blows %d put him down, longest stagger %.2f s, up to %d steps\n", fell, longest, steps);
    check(slide < 0.20f, "a standing foot along the ground, m/s", slide, 0.20);
    check(air < 0.50f, "one foot off the ground at a time, s", air, 0.50);
    check(both < 0.20f, "both off it, a running step, s", both, 0.20);
    check(jump < 7.0f, "his head from frame to frame, m/s", jump, 7.0);
    check(sink < 0.03f, "a toe under the ground, m", sink, 0.03);
    check(fell == (only > 0.0f ? 9 : 36), "only blows over what he can catch put him down", fell, only > 0.0f ? 9 : 36);

    std::printf("\n%s, %d red\n", g_red ? "FAILED" : "PASSED", g_red);
    return g_red ? 1 : 0;
}
