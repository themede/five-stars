// =============================================================================
//  body_fall_logic.cpp - does a falling person decide the right things?
//
//  No physics here. The sense is made by hand: a body tipping over its feet in
//  a chosen direction, spinning while it falls, stepping off a roof. What is
//  asked is only what FallReact, AirReact and Tumble want from it: which side
//  they think the ground is on, when they start, where the hands are sent, how
//  a landing is classed. Whether the muscles can do it is body_fall.cpp.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_fall_logic.cpp
//        src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp src\body\Tumble.cpp
//        src\body\AirReact.cpp src\body\Dive.cpp src\body\BodyTypes.cpp
//        src\anim\Skeleton.cpp src\anim\Vault.cpp src\game\Physique.cpp
//        src\game\Character.cpp src\phys\Static.cpp
//        /Fobuild\tobj\ /Fe:build\body_fall_logic.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/body/FallReact.h"
#include "../src/body/AirReact.h"
#include "../src/phys/Static.h"

using namespace pm;

static int g_fail = 0;
static void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-62s %.3f\n", ok ? "ok  " : "FAIL", what, v);
    if (!ok) ++g_fail;
}

// A straight body tipped by `tilt` towards the world direction `dirYaw`,
// facing `yaw`, its feet at `at`.
static Pose tipped(const HumanRig& rig, const Vec3& at, float yaw, float dirYaw, float tilt) {
    Pose p;
    p.init(rig.skel);
    p.resetToBind(rig.skel);
    const Vec3 dir(std::sin(dirYaw), 0, std::cos(dirYaw));
    p.localPos[(size_t)rig.root] = at;
    p.localRot[(size_t)rig.root] = Quat::axisAngle(cross(Vec3(0, 1, 0), dir), tilt) * Quat::rotY(yaw);
    p.computeWorld(rig.skel);
    return p;
}

int main() {
    const float dt = 1.0f / 60.0f;
    const float heights[3] = { 1.55f, kRefHeight, 1.96f };
    const float masses[3] = { 46.0f, 73.7f, 108.0f };

    for (int b = 0; b < 3; ++b) {
        HumanRig rig;
        rig.build(heights[b]);
        Physique ph = makePhysique(heights[b], 0.0f);
        ph.mass = masses[b];
        std::printf("[%.2f m, %.1f kg]\n", ph.height, ph.mass);

        // --- which side the ground is on, for sixteen directions ---------------
        float worstDir = 0.0f, worstHand = -1.0f, worstLag = 0.0f;
        for (int d = 0; d < 16; ++d) {
            const float rel = TWO_PI * (float)d / 16.0f;         // against the facing
            const float yaw = 0.7f;
            FallReact fall;
            fall.init(rig, ph, 11u + (uint32_t)d);
            float tilt = 0.05f, w = 1.2f;
            Pose before = tipped(rig, Vec3(0, 0, 0), yaw, yaw + rel, tilt - w * dt);
            BodyGoal goal;
            BodyEvent why;
            why.kind = BodyEventKind::Push;
            bool begun = false;
            float t = 0.0f, handAt = -1.0f;
            BodySense s;
            while (tilt < 1.35f) {
                const Pose now = tipped(rig, Vec3(0, 0, 0), yaw, yaw + rel, tilt);
                s = senseFromPose(rig, ph, now, before, dt, 0.0f);
                if (!begun) { fall.begin(s, why); begun = true; }
                goal.reset(rig.skel);
                fall.update(s, dt, goal);
                before = now;
                w += 1.5f * 9.81f / ph.height * std::sin(tilt) * dt;
                tilt += w * dt;
                t += dt;
                if (handAt < 0.0f && fall.reacted()) handAt = t;
            }
            worstLag = std::max(worstLag, handAt);
            const float c = std::cos(rel), si = std::sin(rel);
            const float wantF = c > 0 ? c * c : 0.0f, wantB = c < 0 ? c * c : 0.0f;
            worstDir = std::max(worstDir, std::fabs(fall.front() - wantF) + std::fabs(fall.back() - wantB) +
                                          std::fabs(fall.side() - si * si));
            // A forward fall: with the goal's own arms on this trunk the palms
            // are at the ground and ahead of the face, not behind it.
            if (d == 0) {
                Pose p = goal.pose;
                p.localPos[(size_t)rig.root] = Vec3(0, 0, 0);
                p.localRot[(size_t)rig.root] = Quat::identity();
                p.localPos[(size_t)rig.pelvis] = s.at(Part::Pelvis).pos;
                p.localRot[(size_t)rig.pelvis] = s.at(Part::Pelvis).rot;
                p.computeWorld(rig.skel);
                for (int i = 0; i < 2; ++i) worstHand = std::max(worstHand, p.worldPos[(size_t)rig.hand[i]].y / rig.scale);
            }
        }
        range(worstDir, 0.0, 0.12, "front/back/side against the true direction, worst of 16");
        range(worstLag, 0.09, 0.18, "s before the muscles answer");
        range(worstHand, -0.15, 0.22, "m, the hands' height as the chest comes down in front");

        // --- half a turn on the way down: no jump in the wish -------------------
        {
            FallReact fall;
            fall.init(rig, ph, 5u);
            float tilt = 0.10f, w = 1.5f, yaw = 0.0f;
            Pose before = tipped(rig, Vec3(0, 0, 0), yaw, 0.0f, tilt);
            BodyGoal goal, last;
            BodyEvent why;
            why.kind = BodyEventKind::Push;
            float worst = 0.0f, startFront = 0.0f, endFront = 0.0f;
            for (int i = 0; tilt < 1.3f; ++i) {
                const Pose now = tipped(rig, Vec3(0, 0, 0), yaw, 0.0f, tilt);
                const BodySense s = senseFromPose(rig, ph, now, before, dt, 0.0f);
                if (i == 0) fall.begin(s, why);
                goal.reset(rig.skel);
                fall.update(s, dt, goal);
                if (i == 0) startFront = fall.front();
                if (i > 0)
                    for (size_t k = 1; k < goal.pose.localRot.size(); ++k) {
                        const float c = std::fabs(dot(goal.pose.localRot[k], last.pose.localRot[k]));
                        worst = std::max(worst, 2.0f * std::acos(clampf(c, 0.0f, 1.0f)) / dt);
                    }
                last = goal;
                endFront = fall.front();
                before = now;
                w += 1.5f * 9.81f / ph.height * std::sin(tilt) * dt;
                tilt += w * dt;
                yaw += 6.0f * dt;
            }
            range(startFront, 0.0, 1.0, "facing the ground at the start (it sees the turn coming)");
            range(endFront, 0.0, 0.35, "... and half a turn later no longer");
            range(worst, 0.0, 32.0, "rad/s, the fastest any joint's wish moved");
        }

        // --- unconscious: nothing at all ---------------------------------------
        {
            FallReact fall;
            fall.init(rig, ph);
            const Pose p = tipped(rig, Vec3(0, 0, 0), 0, 0, 0.5f);
            BodySense s = senseFromPose(rig, ph, p, p, dt, 0.0f);
            s.conscious = false;
            BodyGoal goal;
            goal.reset(rig.skel);
            fall.begin(s, BodyEvent());
            const BodyMode m = fall.update(s, dt, goal);
            float sum = 0.0f;
            for (float v : goal.strength) sum += v;
            range(sum, 0.0, 0.0, "strength left in an unconscious body");
            range(m == BodyMode::Limp ? 1 : 0, 1, 1, "and it is handed over as limp");
        }

        // --- the landing: what is chosen, by height and by speed along --------
        {
            AirReact air;
            air.init(rig, ph);
            const Pose p = tipped(rig, Vec3(0, 0, 0), 0, 0, 0.1f);
            BodySense s = senseFromPose(rig, ph, p, p, dt, 0.0f);
            const auto v = [](float h) { return std::sqrt(2.0f * 9.81f * h); };
            range(air.choose(s, v(1.5f), 0.0f, 0.1f) == LandingKind::Absorb, 1, 1, "1.5 m: the legs take it");
            range(air.choose(s, v(1.5f), 1.5f, 0.1f) == LandingKind::Absorb, 1, 1, "1.5 m at a walk: the legs take it");
            range(air.choose(s, v(3.5f), 4.5f, 0.1f) == LandingKind::Roll, 1, 1, "3.5 m at a run: a roll");
            range(air.choose(s, v(3.5f), 0.0f, 0.1f) == LandingKind::Buckle, 1, 1, "3.5 m from standing: the knees go");
            range(air.choose(s, v(8.0f), 4.5f, 0.1f) == LandingKind::Break, 1, 1, "8 m: broken, speed or not");
            range(air.choose(s, v(3.5f), 4.5f, 1.3f) == LandingKind::Flat, 1, 1, "3.5 m lying in the air: flat");
            s.health = 25.0f;
            range(air.choose(s, v(3.5f), 4.5f, 0.1f) == LandingKind::Roll, 0, 0, "a badly hurt body does not roll");
            s.health = 100.0f; s.limp[0] = 1.0f;
            range(air.legSpeed(s) / v(1.5f), 0.2, 0.95, "a leg that cannot carry: 1.5 m is too much");
        }

        // --- the grade over a staircase and over a slope ------------------------
        {
            StaticWorld w;
            w.setGround(0.0f);
            for (int i = -4; i < 16; ++i) {
                const float top = 0.17f * (float)(16 - i);
                w.addBox(Vec3(0, 0.5f * top, 0.28f * (float)i), Vec3(2, 0.5f * top, 0.14f));
            }
            w.build();
            const Pose p = tipped(rig, Vec3(0, 0.17f * 13.0f, 0.28f * 3.0f), 0, 0, 1.3f);
            BodySense s = senseFromPose(rig, ph, p, p, dt, 0.17f * 10.0f);
            s.world = &w;
            const Tumble::Grade g = Tumble::gradeUnder(s);
            range(g.angle * RAD2DEG, 24.0, 40.0, "deg, the grade of a 17/28 staircase (31.3 true)");
            range(g.down.z, 0.95, 1.0, "downhill is down the stairs");
            range(Tumble::wanted(s), 1, 1, "stairs do not hold a body");
        }
    }
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
