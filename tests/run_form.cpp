//  Does a run look like a person running?
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\run_form.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\anim\BodyPlan.cpp src\anim\Skeleton.cpp src\render\MeshBuilder.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\run_form.exe
//
//  Every other gait test asks whether something is wrong: a foot that slides, a
//  joint that jumps. A man who ran sitting down with his arms hanging passed
//  them all. Here the run of the adult is measured the way a motion capture lab
//  does it and held against what they published for people. The numbers and
//  their sources are in docs/skeleton/motion.md, "The run".
#include "skeleton_gait.h"

using namespace pm;

namespace {

int bad = 0;

struct Form {
    float strike = 0, loaded = 0, leaves = 0, fold = 0;        // knee, deg
    float thighFront = -99, thighStrike = 0, thighBack = 99;   // to the vertical, + in front
    float contact = 0, flight = 0, cadence = 0;                // s, s, steps a minute
    float bob = 0, lean = 0;                                   // m, deg
    float elbowLeast = 999, elbowMost = 0, armFront = -99, armBack = 99;  // arm against the trunk
    float hips = 0, chest = 0;                                 // yaw, peak to peak, deg
    float jolt = 0;                                            // change of the knee's speed in a frame, deg/s
    float speed = 0;
};

float bend(const Pose& p, int a, int b, int c) {
    const Vec3 u = p.worldPos[(size_t)b] - p.worldPos[(size_t)a], v = p.worldPos[(size_t)c] - p.worldPos[(size_t)b];
    return std::acos(clampf(dot(normalize(u), normalize(v)), -1.0f, 1.0f)) * RAD2DEG;
}

float pitch(const Vec3& down) { return std::atan2(down.z, -down.y) * RAD2DEG; }

float yawOf(const Pose& p, int left, int right) {
    const Vec3 v = p.worldPos[(size_t)right] - p.worldPos[(size_t)left];
    return std::atan2(v.z, v.x) * RAD2DEG;
}

// Three seconds of a steady run with fresh legs. A sprint that is measured late is
// measured winded, and that is another gait.
Form measure(const GaitPerson& who, int gait, int hz) {
    GaitWalker w;
    w.init(who.rig);
    const HumanRig& r = w.rig;
    const float dt = 1.0f / (float)hz;
    Form f;
    float standing = 0, lo = 9, hi = -9, hipsLo = 99, hipsHi = -99, chestLo = 99, chestHi = -99;
    float k1[2] = {}, k2[2] = {};
    bool was[2] = {};
    int down = 0, frames = 0, both = 0, strikes = 0, lifts = 0;
    float z0 = 0;
    for (int i = 0; i < 6 * hz; ++i) {
        GaitCommand g;
        const float t = (float)i * dt;
        if (t >= 1.0f) { g.dir = Vec3(0, 0, 1); g.gait = gait; }
        w.step(dt, g);
        const Pose& p = w.pose;
        const Vec3 trunk = p.worldPos[(size_t)r.neck] - p.worldPos[(size_t)r.pelvis];
        const float lean = std::atan2(trunk.z, trunk.y) * RAD2DEG;
        if (t < 1.0f) standing = lean;
        const bool on = t >= 3.0f;
        if (i == 3 * hz) z0 = w.body.state().pos.z;
        bool air = true;
        for (int s = 0; s < 2; ++s) {
            const float k = bend(p, r.thigh[s], r.calf[s], r.foot[s]);
            const float th = pitch(p.worldPos[(size_t)r.calf[s]] - p.worldPos[(size_t)r.thigh[s]]);
            const auto& leg = w.loco.legDebug(s);
            const bool d = !leg.swinging;
            if (d) air = false;
            if (on) {
                if (d) { ++down; f.loaded = std::max(f.loaded, k); }
                if (d && !was[s]) { f.strike += k; f.thighStrike += th; ++strikes; }
                if (!d && was[s]) { f.leaves += k1[s]; ++lifts; }
                f.fold = std::max(f.fold, k);
                f.thighFront = std::max(f.thighFront, th);
                f.thighBack = std::min(f.thighBack, th);
                f.jolt = std::max(f.jolt, std::fabs(k - 2.0f * k1[s] + k2[s]) * (float)hz);
                const float e = bend(p, r.upperarm[s], r.lowerarm[s], r.hand[s]);
                f.elbowLeast = std::min(f.elbowLeast, e);
                f.elbowMost = std::max(f.elbowMost, e);
                const float a = pitch(p.worldPos[(size_t)r.lowerarm[s]] - p.worldPos[(size_t)r.upperarm[s]]) + lean;
                f.armFront = std::max(f.armFront, a);
                f.armBack = std::min(f.armBack, a);
            }
            was[s] = d;
            k2[s] = k1[s];
            k1[s] = k;
        }
        if (!on) continue;
        ++frames;
        if (air) ++both;
        f.lean += lean - standing;
        lo = std::min(lo, p.worldPos[(size_t)r.pelvis].y);
        hi = std::max(hi, p.worldPos[(size_t)r.pelvis].y);
        const float hy = yawOf(p, r.thigh[0], r.thigh[1]), cy = yawOf(p, r.upperarm[0], r.upperarm[1]);
        hipsLo = std::min(hipsLo, hy);   hipsHi = std::max(hipsHi, hy);
        chestLo = std::min(chestLo, cy); chestHi = std::max(chestHi, cy);
    }
    const float time = (float)frames * dt;
    f.strike /= (float)std::max(strikes, 1);
    f.thighStrike /= (float)std::max(strikes, 1);
    f.leaves /= (float)std::max(lifts, 1);
    f.lean /= (float)frames;
    f.cadence = w.loco.cadence() * 120.0f;
    const float steps = std::max(f.cadence / 60.0f * time, 1.0f);
    f.contact = (float)down * dt / steps;
    f.flight = (float)both * dt / steps;
    f.bob = hi - lo;
    f.hips = hipsHi - hipsLo;
    f.chest = chestHi - chestLo;
    f.speed = (w.body.state().pos.z - z0) / time;
    return f;
}

void row(const char* what, float got, float people, float least, float most) {
    const bool ok = got >= least && got <= most;
    if (!ok) ++bad;
    std::printf("  %s  %-46s %8.2f   people %7.2f   (%.2f to %.2f)\n", ok ? "ok  " : "FAIL", what, got, people, least, most);
}

}  // namespace

int main() {
    const GaitPerson man = gaitAdult();
    // At 30 frames a second a foot is first seen on the ground when the knee has
    // already given way under it, and that is all that differs between the rates.
    for (int hz : { 30, 60, 144 }) {
        const Form j = measure(man, 1, hz);
        std::printf("\n[a jog of %.2f m/s at %d fps]\n", j.speed, hz);
        row("knee as the foot lands, deg", j.strike, 13, 8, 26);
        row("knee under the load, deg", j.loaded, 44, 38, 48);
        row("knee folds in the swing, deg", j.fold, 106, 92, 114);
        row("thigh in front, deg", j.thighFront, 35, 30, 42);
        row("thigh behind, deg", j.thighBack, -25, -30, -20);
        row("foot on the ground, s", j.contact, 0.25f, 0.18f, 0.28f);
        row("both feet off the ground, s", j.flight, 0.10f, 0.07f, 0.17f);
        row("steps a minute", j.cadence, 169, 155, 180);
        row("the hips rise and fall, m", j.bob, 0.08f, 0.045f, 0.095f);
        row("trunk leans forward, deg", j.lean, 6.5f, 4, 10);
        row("elbow, least bent, deg", j.elbowLeast, 82, 72, 95);
        row("elbow, most bent, deg", j.elbowMost, 101, 92, 112);
        row("upper arm behind the trunk, deg", j.armBack, -38, -52, -28);
        row("hips turn, deg", j.hips, 16, 8, 24);
        row("shoulders turn, deg", j.chest, 32, 18, 42);
        row("knee's speed jumps in a frame, deg/s", j.jolt, 0, 0, 1000);

        const Form s = measure(man, 2, hz);
        std::printf("\n[a sprint of %.2f m/s at %d fps, fresh]\n", s.speed, hz);
        row("knee as the foot lands, deg", s.strike, 20, 10, hz > 30 ? 34.0f : 38.0f);
        row("knee under the load, deg", s.loaded, 36, 30, 52);
        row("knee folds in the swing, deg", s.fold, 123, 108, 132);
        row("thigh in front, deg", s.thighFront, 52, 44, 62);
        row("thigh behind, deg", s.thighBack, -28, -34, -20);
        row("foot on the ground, s", s.contact, 0.16f, 0.11f, 0.18f);
        row("both feet off the ground, s", s.flight, 0.14f, 0.11f, 0.20f);
        row("steps a minute", s.cadence, 198, 180, 215);
        row("the hips rise and fall, m", s.bob, 0.07f, 0.045f, 0.09f);
        row("trunk leans forward, deg", s.lean, 9, 6, 13);
        row("elbow, most bent, deg", s.elbowMost, 105, 95, 118);
        row("upper arm in front of the trunk, deg", s.armFront, 22, 10, 34);
        row("upper arm behind the trunk, deg", s.armBack, -56, -68, -42);
        row("hips turn, deg", s.hips, 25, 14, 32);
        row("shoulders turn, deg", s.chest, 40, 24, 50);
        row("knee's speed jumps in a frame, deg/s", s.jolt, 0, 0, 1300);
    }
    std::printf("\n%s (%d red)\n", bad ? "RED" : "ALL GREEN", bad);
    return bad ? 1 : 0;
}
