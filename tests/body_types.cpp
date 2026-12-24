// =============================================================================
//  body_types.cpp - do the sixteen parts add up to the person?
//
//  The contract every body module is written against (src/body/BodyTypes.h):
//  the shares make one body, the sense read from a pose has its centre of
//  mass where Physique says a standing person has it, velocities come out of
//  two poses, a body that stands is not told it is about to hit the ground
//  and a body in the air is told when.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_types.cpp
//        src\body\BodyTypes.cpp src\anim\Skeleton.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\body_types.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/body/BodyTypes.h"

using namespace pm;

static int g_fail = 0;
static void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-54s %.4f\n", ok ? "ok  " : "FAIL", what, v);
    if (!ok) ++g_fail;
}

static Pose standing(const HumanRig& rig, const Vec3& at, float yaw) {
    Pose p;
    p.init(rig.skel);
    p.resetToBind(rig.skel);
    p.localPos[(size_t)rig.root] = at;
    p.localRot[(size_t)rig.root] = Quat::rotY(yaw);
    p.computeWorld(rig.skel);
    return p;
}

int main() {
    std::printf("[the parts]\n");
    float sum = 0.0f;
    for (int i = 0; i < kPartCount; ++i) sum += partMassShare((Part)i);
    range(sum, 0.9999, 1.0001, "shares of body mass add up to");

    const float heights[3] = { 1.55f, kRefHeight, 1.96f };
    for (float h : heights) {
        std::printf("[a %.2f m body]\n", h);
        HumanRig rig;
        rig.build(h);
        const Physique ph = makePhysique(h, 0.0f);
        int bad = 0;
        for (int i = 0; i < kPartCount; ++i)
            if (partBone(rig, (Part)i) < 0 || partEndBone(rig, (Part)i) < 0) ++bad;
        range(bad, 0, 0, "parts without a bone");

        const float dt = 1.0f / 60.0f;
        const Pose a = standing(rig, Vec3(3, 0, -2), 0.7f);
        BodySense s = senseFromPose(rig, ph, a, a, dt, 0.0f);
        range(s.com.y / ph.comHeight(), 0.95, 1.05, "centre of mass, of Physique's");
        range(s.feetDown, 2, 2, "feet on the ground");
        range(dot(s.at(Part::HandL).pos - s.at(Part::HandR).pos,
                  cross(Vec3(0, 1, 0), s.fwd)), -1.0, -0.2, "m, the left hand is on the left (-X at yaw 0)");
        range(s.timeToGround, 98.0, 99.0, "s to the ground, standing still");
        range(s.yaw, 0.699, 0.701, "facing");
        range(lengthXZ(s.capture - s.com), 0.0, 1e-3, "m, capture point under a body at rest");

        // Two poses apart: 3 m/s forward and a turn of 1 rad/s.
        const Pose b = standing(rig, Vec3(3, 0, -2) + Vec3(0, 0, 3.0f * dt), 0.7f + dt);
        s = senseFromPose(rig, ph, b, a, dt, 0.0f);
        range(s.at(Part::Pelvis).vel.z, 2.8, 3.2, "m/s, pelvis speed from two poses");
        range(s.at(Part::Chest).spin.y, 0.99, 1.01, "rad/s, spin from two poses");

        // Lifted 3 m off the ground and let go: the pelvis arrives first.
        const Pose c = standing(rig, Vec3(0, 3, 0), 0.0f);
        s = senseFromPose(rig, ph, c, c, dt, 0.0f);
        range(s.feetDown, 0, 0, "feet on the ground, in the air");
        const float gap = s.at(Part::Pelvis).pos.y - 0.11f * rig.scale;
        range(s.timeToGround / std::sqrt(2.0f * gap / 9.81f), 0.98, 1.02, "time to the ground, of free fall");
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
