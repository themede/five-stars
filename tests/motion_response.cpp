// Build with the same inputs as gait_turn.cpp:
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\motion_response.cpp
//        src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\motion_response.exe
#include "../src/anim/Locomotion.h"
#include <cstdio>

using namespace pm;

static int failures = 0;
static void check(bool ok, const char* what, float v) {
    std::printf("  %s  %-50s %.6f\n", ok ? "ok  " : "FAIL", what, v);
    if (!ok) ++failures;
}

struct Walker {
    HumanRig rig;
    Character body;
    Locomotion loco;
    Pose pose;
    explicit Walker(Vec3 origin = Vec3()) {
        rig.build();
        pose.init(rig.skel);
        body.init(origin, 0);
        loco.init(&rig);
        loco.reset(body.state());
    }
    void step(float dt, Vec3 dir = Vec3(), int gait = 0) {
        body.update(dir, gait, dt);
        loco.update(body.state(), dt, pose);
    }
    Vec3 facing(int bone) const { return rotate(pose.worldRot[bone], Vec3(0, 0, 1)); }
};

static void testCuts(int hz) {
    std::printf("[idle, accelerate, cut right, brake, reverse, settle at %d Hz]\n", hz);
    const float dt = 1.0f / hz;
    float worstIK = 0, airIK = 0, cross = 0, hipSpeed = 0, drift = 0, wristSpeed = 0;
    int plantedFrames = 0;
    bool finite = true;
    for (int gait = 0; gait < 3; ++gait) {
        Walker w;
        Vec3 lastHand[2];
        float lastHeight = 0;
        for (int i = 0; i < 14 * hz; ++i) {
            const auto left = w.loco.legDebug(0), right = w.loco.legDebug(1);
            int sec = i / hz;
            Vec3 dir;
            if (sec >= 2 && sec < 5) dir.z = 1;
            if (sec == 5 || sec == 8) dir.x = 1;
            if (sec == 7) dir.z = 1;
            if (sec == 9 || sec == 10) dir.z = -1;
            w.step(dt, dir, gait);
            const auto& cs = w.body.state();
            const Vec3 lateral(std::cos(cs.yaw), 0, -std::sin(cs.yaw));
            const float y = w.pose.worldPos[w.rig.pelvis].y;
            if (i) hipSpeed = std::max(hipSpeed, std::fabs(y - lastHeight) / dt);
            lastHeight = y;
            for (const Vec3& p : w.pose.worldPos)
                finite &= std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
            for (int side = 0; side < 2; ++side) {
                const auto& old = side == 0 ? left : right;
                const auto& leg = w.loco.legDebug(side);
                if (i && !old.swinging && !leg.swinging) {
                    drift = std::max(drift, lengthXZ(old.contact - leg.contact));
                    ++plantedFrames;
                }
                const Vec3 foot = w.pose.worldPos[w.rig.foot[side]];
                const Vec3 hand = w.pose.worldPos[w.rig.hand[side]] - w.pose.worldPos[w.rig.chest];
                const float along = dot(leg.contact - cs.pos, lateral);
                cross = std::max(cross, side == 0 ? along : -along);
                // A leg in the air falls short on purpose, so that it does not pull the hips down.
                float& miss = leg.swinging ? airIK : worstIK;
                miss = std::max(miss, length(foot - leg.ankleTarget) / (leg.swinging ? w.rig.legReach : 1.0f));
                if (i) wristSpeed = std::max(wristSpeed, length(hand - lastHand[side]) / dt);
                lastHand[side] = hand;
            }
        }
        check(!w.loco.moving() && w.loco.gaitIntensity() < 0.02f,
              "returns to idle after the last stride", w.loco.gaitIntensity());
    }
    check(finite && worstIK < 0.002f, "finite pose with ankles reaching targets (m)", worstIK);
    check(airIK < 0.06f, "a foot in the air near its way (of the leg)", airIK);
    check(plantedFrames > hz && drift < 1e-5f, "firm ground contact stays locked (m)", drift);
    check(cross < 0.05f, "maximum crossover in a sharp cut (m)", cross);
    check(hipSpeed < 2.5f, "vertical pelvis speed including lift-off (m/s)", hipSpeed);
    check(wristSpeed < 4.0f, "wrist speed relative to chest (m/s)", wristSpeed);
}

static void testRest(int hz) {
    std::printf("[relaxed stance at %d Hz]\n", hz);
    Walker w;
    Vec3 foot[2], toes[2];
    float hipLeft = 0, hipRight = 0, drift = 0;
    float minBend = PI, maxBend = 0, nearest = 1.0f, farthest = 0;
    for (int frame = 0; frame < 10 * hz; ++frame) {
        w.step(1.0f / hz);
        const auto& p = w.pose.worldPos;
        const float hip = p[w.rig.pelvis].x;
        hipLeft = std::min(hipLeft, hip);
        hipRight = std::max(hipRight, hip);
        for (int i = 0; i < 2; ++i) {
            const int ankle = w.rig.foot[i];
            if (!frame) {
                foot[i] = p[ankle];
                toes[i] = w.facing(ankle);
            }
            drift = std::max(drift, length(foot[i] - p[ankle]));
            drift = std::max(drift, length(toes[i] - w.facing(ankle)) * 0.2f);
            const Vec3 upper = p[w.rig.lowerarm[i]] - p[w.rig.upperarm[i]];
            const Vec3 lower = p[w.rig.hand[i]] - p[w.rig.lowerarm[i]];
            const float bend = std::acos(clampf(dot(normalize(upper), normalize(lower)), -1, 1));
            minBend = std::min(minBend, bend);
            maxBend = std::max(maxBend, bend);
            const float clearance = (p[w.rig.hand[i]].x - hip) * (i ? 1.0f : -1.0f);
            nearest = std::min(nearest, clearance);
            farthest = std::max(farthest, clearance);
        }
    }
    check(hipLeft < -0.04f && hipRight > 0.04f, "weight transfers between hips (m)", hipRight - hipLeft);
    check(drift < 1e-5f, "both heels and toes hold during a weight shift (m)", drift);
    check(toes[1].x - toes[0].x > 0.35f && foot[1].z - foot[0].z > 0.08f,
          "resting stance is staggered and toes open out", toes[1].x - toes[0].x);
    check(minBend > 0.25f && maxBend < 0.70f, "elbows stay gently bent (rad)", minBend);
    check(nearest > 0.18f, "wrists stay clear of hips (m)", nearest);
    check(farthest < 0.30f, "wrists hang close to the body (m)", farthest);
}

static void testBreathing() {
    Walker a, b(Vec3(1, 0, 0));
    const float dt = 1.0f / 60;
    float separation = 0, peakRate = 0, prev = 0;
    for (int f = 0; f < 125 * 60; ++f) {
        // Trigger a change of effort late in a session. Recomputing phase
        // as elapsed time times the new rate would produce large jumps.
        if (f == 120 * 60) a.loco.setBurden(0, 0, 1, 0);
        a.step(dt);
        const float pitch = a.facing(a.rig.chest).y;
        if (f < 240) {
            b.step(dt);
            separation = std::max(separation, std::fabs(pitch - b.facing(b.rig.chest).y));
        }
        if (f >= 120 * 60) peakRate = std::max(peakRate, std::fabs(pitch - prev) / dt);
        prev = pitch;
    }
    check(separation > 0.025f, "nearby people breathe independently", separation);
    check(peakRate < 0.5f, "chest pitch changes smoothly with effort", peakRate);
}

static void testAttention() {
    Walker w;
    const float dt = 1.0f / 60;
    CharacterState turn;
    turn.hasInput = true;
    turn.turnError = PI * 0.5f;
    for (int i = 0; i < 12; ++i) w.loco.update(turn, dt, w.pose);
    const float lead = w.facing(w.rig.head).x - w.facing(w.rig.chest).x;
    check(lead > 0.10f, "head leads the chest into a requested turn", lead);
    w.loco.setLook(Vec3(-1, 0.5f, 1));
    for (int i = 0; i < 60; ++i) w.loco.update(turn, dt, w.pose);
    const Vec3 face = w.facing(w.rig.head);
    check(face.x < -0.5f && face.y > 0.18f, "explicit look up and left overrides turn", face.y);
    w.loco.setAim(true, Vec3(0, 0, 1));
    for (int i = 0; i < 120; ++i) w.loco.update(turn, dt, w.pose);
    const float error = length(w.pose.worldPos[w.rig.hand[1]] - w.loco.gripPos());
    check(std::fabs(w.facing(w.rig.head).x) < 0.03f, "aim overrides attention", w.facing(w.rig.head).x);
    check(error < 0.001f, "shoulder motion preserves the aimed grip (m)", error);
}

int main() {
    for (int hz : {15, 20, 30, 60, 120}) testCuts(hz);
    for (int hz : {30, 60, 120}) testRest(hz);
    testBreathing();
    testAttention();
    std::printf("%d failures\n", failures);
    return failures ? 1 : 0;
}
