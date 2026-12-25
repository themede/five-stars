// =============================================================================
//  alive_layer - the layer of anim/Alive.h: standing at ease, breath, gaze,
//  follow-through, idles. Runs one script (stand, look, sprint, stop, rest) on
//  the real controller and gait and measures the pose.
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\alive_layer.cpp
//        src\anim\Alive.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\alive_layer.exe
// =============================================================================
#include "../src/anim/Alive.h"
#include <cstdio>
#include <vector>
using namespace pm;

static int fails = 0;
static void check(const char* what, double v, double lo, double hi) {
    const bool ok = v >= lo && v <= hi;                 // a NaN is not
    if (!ok) ++fails;
    printf("  %s %-58s %9.4f  [%g .. %g]\n", ok ? "ok " : "BAD", what, v, lo, hi);
}
static float angle(const Quat& q) { return 2.0f * std::acos(std::min(1.0f, std::fabs(normalize(q).w))); }

struct Sim {
    HumanRig rig; Character ctrl; Locomotion loco; Alive alive; Pose pose, plain;
    AliveInput in; Vec3 move; int gait = 1; double t = 0;
    Sim(float height, const Vec3& at, float yaw, uint32_t seed) {
        rig.build(height);
        ctrl.init(at, yaw);
        ctrl.applyPhysique(makePhysique(height, 0.15f));
        loco.init(&rig); loco.setGroundY(at.y); loco.reset(ctrl.state());
        ctrl.setGroundHeight(at.y);
        pose.init(rig.skel);
        alive.init(&rig, seed);
    }
    void step(float dt) {
        ctrl.update(move, gait, dt);
        in.effort = std::max(ctrl.effort(), 0.8f * sq(ctrl.state().speedNorm));
        loco.setLook(in.look);
        loco.update(ctrl.state(), dt, pose);
        plain = pose;
        alive.update(in, ctrl.state(), loco, dt, pose);
        t += dt;
    }
};

// What the pictures cannot be asked: how far, how fast, how equal.
struct Tally {
    double nan = 0, miss = 0, slide = 0, yawSlide = 0, sink = 0, ankleErr = 0;
    double kneeMin = 9, kneeMax = 0, elbowMin = 9, elbowMax = 0, neck = 0, wrist = 0, spine = 0, clav = 0;
    double jerkHead = 0, jerkHand = 0, jerkPelvis = 0, eyes = 0;
    Vec3 plant[2]; Quat rot[2]; bool held[2] = { false, false };
    Vec3 was[4]; bool have = false;
    void see(const Sim& s, float dt, bool speeds) {
        const HumanRig& r = s.rig; const Pose& p = s.pose;
        for (int b = 0; b < r.skel.count(); ++b) {
            const Vec3 v = p.worldPos[b]; const Quat q = p.worldRot[b];
            if (!std::isfinite(v.x + v.y + v.z + q.x + q.y + q.z + q.w)) nan += 1;
        }
        const AliveGaze& g = s.alive.gaze();
        if (!std::isfinite(g.dir.x + g.dir.y + g.dir.z + g.yaw + g.pitch)) nan += 1;
        eyes = std::max(eyes, (double)std::fabs(g.yaw));
        for (int i = 0; i < 2; ++i) {
            Vec3 off; float yaw;
            const bool stepping = s.alive.footOffset(i, off, yaw);
            const bool still = !stepping && !s.loco.legDebug(i).swinging && s.ctrl.state().speed < 0.02f;
            // The gait itself still rolls a sole down as it stops; that is its own.
            const Quat gaitRot = s.plain.worldRot[r.foot[i]];
            const Vec3 f = p.worldPos[r.foot[i]], added = f - s.plain.worldPos[r.foot[i]];
            // Walking or standing: is a sole that is down where it was put?
            if (!stepping && !s.loco.legDebug(i).swinging) {
                const Vec3 c = s.loco.legDebug(i).contact;
                const Vec3 due = c + rotate(Quat::rotY(yaw), s.plain.worldPos[r.foot[i]] - c) + off;
                miss = std::max(miss, (double)length(f - due));
            }
            const Quat turned = conjugate(gaitRot) * p.worldRot[r.foot[i]];
            if (still && held[i]) {
                slide = std::max(slide, (double)length(added - plant[i]));
                yawSlide = std::max(yawSlide, (double)angle(conjugate(rot[i]) * turned));
            }
            if (still && !held[i]) { plant[i] = added; rot[i] = turned; }
            held[i] = still;
            sink = std::max(sink, (double)(s.loco.groundY() - p.worldPos[r.locPlant[i]].y));
            const Vec3 h = p.worldPos[r.thigh[i]], k = p.worldPos[r.calf[i]];
            const Vec3 sh = p.worldPos[r.upperarm[i]], e = p.worldPos[r.lowerarm[i]], w = p.worldPos[r.hand[i]];
            if (s.alive.standing() > 0.9f) {
                const double knee = std::acos(clampf(dot(normalize(k - h), normalize(f - k)), -1, 1));
                kneeMin = std::min(kneeMin, knee); kneeMax = std::max(kneeMax, knee);
            }
            const double el = std::acos(clampf(dot(normalize(e - sh), normalize(w - e)), -1, 1));
            elbowMin = std::min(elbowMin, el); elbowMax = std::max(elbowMax, el);
            wrist = std::max(wrist, (double)angle(p.localRot[r.hand[i]]));
            clav = std::max(clav, (double)angle(p.localRot[r.clav[i]]));
        }
        neck = std::max(neck, (double)angle(p.localRot[r.neck] * p.localRot[r.head]));
        spine = std::max(spine, (double)angle(p.localRot[r.spine1] * p.localRot[r.spine2] * p.localRot[r.chest]));
        const Vec3 now[4] = { p.worldPos[r.headEnd], p.worldPos[r.hand[0]], p.worldPos[r.hand[1]], p.worldPos[r.pelvis] };
        if (have && speeds) {
            jerkHead = std::max(jerkHead, (double)length(now[0] - was[0]) / dt);
            jerkHand = std::max(jerkHand, (double)std::max(length(now[1] - was[1]), length(now[2] - was[2])) / dt);
            jerkPelvis = std::max(jerkPelvis, (double)length(now[3] - was[3]) / dt);
        }
        for (int i = 0; i < 4; ++i) was[i] = now[i];
        have = true;
    }
};

static void script(Sim& s, double t) {
    const Vec3 f(std::sin(0.7f), 0, std::cos(0.7f));
    const double b = std::fmod(t, 60.0);
    s.move = b > 30 && b < 35 ? f : (b > 35 && b < 40 ? f * -1.0f : Vec3());
    s.gait = 2;
    const float y = 0.7f + (b > 12 && b < 15 ? 1.1f : b > 15 && b < 18 ? -1.1f : 0.0f);
    s.in.look = Vec3(std::sin(y), -0.1f, std::cos(y));
}

static const float kRates[4] = { 15.0f, 30.0f, 60.0f, 144.0f };

static void limits() {
    for (float hz : kRates) for (float height : { 1.55f, 1.82f, 2.00f }) {
        printf("%.0f Hz, %.2f m, two minutes, 900 m from the origin\n", hz, height);
        Sim s(height, Vec3(910.0f, 3.5f, -640.0f), 0.7f, 77u + (uint32_t)(height * 100));
        Tally y;
        while (s.t < 120.0) { script(s, s.t); s.step(1.0f / hz); y.see(s, 1.0f / hz, s.alive.standing() > 0.99f); }
        check("numbers that are not numbers", y.nan, 0, 0);
        check("sole on the ground slides, m", y.slide, 0, 0.002);
        check("... on the move, misses its place by, m", y.miss, 0, 0.002);
        check("... and turns, rad", y.yawSlide, 0, 0.004);
        check("sole under the ground, m", y.sink, -1, 0.012);
        check("straightest knee at ease, rad", y.kneeMin, 0.05, 0.30);
        check("most bent knee at ease, rad", y.kneeMax, 0.20, 0.95);
        check("elbow, least, rad", y.elbowMin, 0.03, 3);
        check("elbow, most, rad", y.elbowMax, 0, 2.45);
        check("neck and head against the chest, rad", y.neck, 0, 1.25);
        check("spine, rad", y.spine, 0, 1.0);
        check("collarbone, rad", y.clav, 0, 0.50);
        check("wrist, rad", y.wrist, 0, 1.15);
        check("eyes against the head, rad", y.eyes, 0, 0.61);
        check("head at ease, m/s", y.jerkHead, 0.005, 0.75);
        check("hand at ease, m/s", y.jerkHand, 0.005, 1.9);
        check("hips at ease, m/s", y.jerkPelvis, 0.003, 0.22);
    }
}

// The same person at every frame rate: joints against the 144 Hz run.
static void sameAtAnyRate() {
    printf("the same person at 15, 30, 60 and 144 frames a second\n");
    std::vector<std::vector<Vec3>> run;
    for (float hz : kRates) {
        Sim s(1.82f, Vec3(12, 0, 7), 0.7f, 5u);
        std::vector<Vec3> at;
        for (int f = 1; s.t < 28.0; ++f) {
            script(s, s.t);
            s.step(1.0f / hz);
            const double k = f / (hz / 3.0);        // three samples a second, on whole frames
            if (std::fabs(k - std::floor(k + 0.5)) < 1.0e-6)
                for (int b : { s.rig.pelvis, s.rig.chest, s.rig.headEnd, s.rig.hand[0], s.rig.hand[1], s.rig.toe[0], s.rig.toe[1] })
                    at.push_back(s.pose.worldPos[b]);
        }
        run.push_back(at);
    }
    for (int r = 0; r < 3; ++r) {
        double worst = 0, sum = 0; const size_t n = std::min(run[r].size(), run[3].size());
        for (size_t i = 0; i < n; ++i) { const double d = length(run[r][i] - run[3][i]); worst = std::max(worst, d); sum += d; }
        char what[80];
        snprintf(what, sizeof what, "%.0f against 144 Hz: mean, m (%d places)", kRates[r], (int)n);
        check(what, sum / n, 0, 0.012);
        snprintf(what, sizeof what, "%.0f against 144 Hz: worst, m", kRates[r]);
        check(what, worst, 0, 0.09);
    }
}

static void outOfTheWay() {
    printf("out of the way of everybody else\n");
    Sim s(1.82f, Vec3(3, 0, 4), 0.0f, 9u);
    while (s.t < 12.0) s.step(1.0f / 60.0f);
    check("stands at ease after 12 s", s.alive.standing(), 0.95, 1);
    s.in.allow = 0.0f;
    for (int i = 0; i < 12; ++i) s.step(1.0f / 60.0f);
    double diff = 0;
    for (int i = 0; i < 240; ++i) {
        s.step(1.0f / 60.0f);
        for (int b = 0; b < s.rig.skel.count(); ++b)
            diff += length(s.pose.worldPos[b] - s.plain.worldPos[b]) + std::fabs(s.pose.localRot[b].x - s.plain.localRot[b].x);
    }
    check("switched off, 0.2 s later: the pose is not touched", diff, 0, 0);

    // An idle does not outlive the first step.
    s.in.allow = 1.0f;
    for (int i = 0; i < 600; ++i) s.step(1.0f / 60.0f);
    s.alive.play(Alive::Idle::Sleeve);
    for (int i = 0; i < 90; ++i) s.step(1.0f / 60.0f);
    check("adjusting a sleeve", s.alive.idle() == Alive::Idle::Sleeve, 1, 1);
    s.move = Vec3(0, 0, 1);
    int n = 0;
    while (s.alive.idle() != Alive::Idle::None && n < 200) { s.step(1.0f / 60.0f); ++n; }
    check("order to idle gone, s", n / 60.0, 0, 0.16);
    while (s.alive.standing() > 0.02f && n < 200) { s.step(1.0f / 60.0f); ++n; }
    check("order to the gait's own pose, s", n / 60.0, 0, 0.60);
    // At a steady run what is left is breath and nothing else.
    s.gait = 2;
    for (int i = 0; i < 180; ++i) s.step(1.0f / 60.0f);
    double feet = 0, head = 0, hands = 0;
    for (int i = 0; i < 120; ++i) {
        s.step(1.0f / 60.0f);
        for (int k = 0; k < 2; ++k) {
            feet = std::max(feet, (double)length(s.pose.worldPos[s.rig.toe[k]] - s.plain.worldPos[s.rig.toe[k]]));
            hands = std::max(hands, (double)length(s.pose.worldPos[s.rig.hand[k]] - s.plain.worldPos[s.rig.hand[k]]));
        }
        head = std::max(head, (double)length(s.pose.worldPos[s.rig.headEnd] - s.plain.worldPos[s.rig.headEnd]));
    }
    check("steady sprint: feet moved by the layer, m", feet, 0, 1.0e-5);
    check("steady sprint: head moved by the layer, m", head, 0, 0.02);
    check("steady sprint: hands moved by the layer, m", hands, 0, 0.04);
}

static void breathAndGaze() {
    printf("breath and gaze\n");
    Sim s(1.82f, Vec3(3, 0, 4), 0.0f, 21u);
    auto breaths = [&](double secs, double& deep) {
        int n = 0; float was = s.alive.breath(); double lo = 9, hi = -9; const double end = s.t + secs;
        while (s.t < end) {
            s.step(1.0f / 60.0f);
            const float b = s.alive.breath();
            if (was < 0.5f && b >= 0.5f) ++n;
            was = b;
            const HumanRig& r = s.rig;
            const double y = 0.5 * (s.pose.worldPos[r.upperarm[0]].y + s.pose.worldPos[r.upperarm[1]].y) - s.pose.worldPos[r.chest].y;
            lo = std::min(lo, y); hi = std::max(hi, y);
        }
        deep = hi - lo;
        return n * 60.0 / secs;
    };
    double d0, d1, d2;
    s.in.calm = false;
    breaths(5, d0);
    check("breaths a minute at rest", breaths(30, d0), 10, 18);
    s.move = Vec3(0, 0, 1); s.gait = 2;
    for (int i = 0; i < 600; ++i) s.step(1.0f / 60.0f);
    s.move = Vec3();
    for (int i = 0; i < 60; ++i) s.step(1.0f / 60.0f);
    check("... just after a ten second sprint", breaths(6, d1), 28, 46);
    breaths(40, d2);
    check("... most of a minute later", breaths(20, d2), 10, 24);
    check("shoulders ride, at rest, m", d0, 0.002, 0.02);
    check("shoulders ride, after the sprint, m", d1, 0.008, 0.05);

    s.in.lookAt = true;
    s.in.look = Vec3(std::sin(1.0f), 0, std::cos(1.0f));
    const Vec3 to = s.in.look;
    double eye = -1, head = -1; const double t0 = s.t;
    while (s.t < t0 + 3.0) {
        s.step(1.0f / 60.0f);
        const Vec3 h = rotate(s.pose.worldRot[s.rig.head], Vec3(0, 0, 1));
        if (eye < 0 && s.alive.gaze().yaw > 0.35f) eye = s.t - t0;
        if (head < 0 && std::atan2(h.x, h.z) > 0.42f) head = s.t - t0;
    }
    check("eyes are on their way after, s", eye, 0.0, 0.20);
    check("the head is half way after, s", head, eye + 0.08, 0.80);
    check("in the end he looks at it (cosine)", dot(s.alive.gaze().dir, to), 0.985, 1.001);

    // Once round him with the camera: no jump where left becomes right.
    double quick = 0; Vec3 was;
    for (int i = 0; i < 720; ++i) {
        const float y = 1.0f + TWO_PI * (float)i / 720.0f;
        s.in.lookAt = false; s.in.look = Vec3(std::sin(y), -0.2f, std::cos(y));
        s.step(1.0f / 60.0f);
        const Vec3 h = rotate(s.pose.worldRot[s.rig.head], Vec3(0, 0, 1));
        if (i) quick = std::max(quick, (double)length(h - was) * 60.0);
        was = h;
    }
    check("camera goes round him: head turns at most, rad/s", quick, 0, 2.2);
}

int main() {
    limits();
    sameAtAnyRate();
    outOfTheWay();
    breathAndGaze();
    printf("%s (%d failures)\n", fails ? "FAILED" : "all good", fails);
    return fails ? 1 : 0;
}
