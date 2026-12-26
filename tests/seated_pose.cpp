// =============================================================================
//  seated_pose.cpp - does the driver actually sit in the car?
//
//  A pose is easy to eyeball and hard to eyeball correctly: hands that float a
//  few centimetres off the rim, a foot that stops short of the pedal or a knee
//  that bends the wrong way all look "roughly right" in a screenshot at 60 fps.
//  So the things that must be exact are measured instead.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\seated_pose.cpp
//        src\anim\Seated.cpp src\anim\Skeleton.cpp /Fobuild\tobj\ /Fe:build\seated_pose.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/anim/Seated.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-48s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-48s %.4f\n", what, got);
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// The Sports car (cgHeight 0.44, ground clearance 0.12, 1.90 m wide), with its
// cockpit lifted into world space and the car sitting at the origin. The
// numbers come from `cockpitFor`, the same call CarPlay makes, so this test
// cannot quietly drift away from the car the game actually builds.
static const float kCgHeight = 0.44f;

static SeatRig sportsCockpit(float yaw = 0.0f) {
    const Cockpit c = cockpitFor(kCgHeight, 0.12f, 1.90f);

    SeatRig s;
    s.bodyRot = Quat::rotY(yaw);
    const Vec3 origin(0.0f, kCgHeight, 0.0f);
    auto toWorld = [&](const Vec3& local) { return origin + rotate(s.bodyRot, local); };

    s.hip = toWorld(c.hip);
    s.wheelHub = toWorld(c.wheelHub);
    s.wheelRot = s.bodyRot * c.wheelRot;
    s.wheelRadius = c.wheelRadius;
    s.pedal[0] = toWorld(c.pedal[0]);
    s.pedal[1] = toWorld(c.pedal[1]);
    return s;
}

// Settle the spring driven parts before measuring, the same way the game would
// after a second of driving.
static void settle(SeatedPose& sp, const SeatRig& s, Pose& pose, float seconds = 1.5f) {
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < (int)(seconds / dt); ++i) sp.update(s, dt, pose);
}

int main() {
    HumanRig rig;
    rig.build();
    const Skeleton& sk = rig.skel;

    SeatedPose sp;
    sp.init(&rig);
    Pose pose;
    pose.init(sk);

    // ------------------------------------------------------------- straight --
    SeatRig s = sportsCockpit();
    settle(sp, s, pose);

    std::printf("[hands on the rim]\n");
    for (int i = 0; i < 2; ++i) {
        const Vec3 want = sp.gripPoint(s, i == 0);
        const Vec3 got = pose.worldPos[rig.hand[i]];
        check(length(got - want) < 0.05f, i == 0 ? "left hand reaches its grip"
                                                 : "right hand reaches its grip",
              length(got - want));
    }

    std::printf("[feet on the pedals]\n");
    for (int i = 0; i < 2; ++i) {
        const Vec3 got = pose.worldPos[rig.foot[i]];
        check(length(got - s.pedal[i]) < 0.04f,
              i == 0 ? "left foot reaches the floor" : "right foot reaches the pedal",
              length(got - s.pedal[i]));
    }

    std::printf("[sitting, not standing]\n");
    const float headUp = pose.worldPos[rig.head].y - s.hip.y;
    check(headUp > 0.52f && headUp < 0.78f, "head sits this far above the hips", headUp);
    // A seated head has to clear the roof of the car it is sitting in. The
    // Sports cabin tops out 1.28 m above the ground, and the skull mesh carries
    // on a few centimetres past the head bone, so the bone needs margin.
    check(pose.worldPos[rig.headEnd].y < 1.21f, "and stays under the roof",
          pose.worldPos[rig.headEnd].y);

    std::printf("[limbs bend the right way]\n");
    for (int i = 0; i < 2; ++i) {
        // The knee must be above the straight line from hip to ankle, or the
        // driver is lying down with their legs through the floor.
        const Vec3 hip = pose.worldPos[rig.thigh[i]];
        const Vec3 ankle = pose.worldPos[rig.foot[i]];
        const Vec3 knee = pose.worldPos[rig.calf[i]];
        const float above = knee.y - (hip.y + ankle.y) * 0.5f;
        check(above > 0.02f, i == 0 ? "left knee bends upward" : "right knee bends upward",
              above);
        // Elbows hang below the shoulders rather than sticking out like wings.
        const float drop = pose.worldPos[rig.upperarm[i]].y - pose.worldPos[rig.lowerarm[i]].y;
        check(drop > 0.05f, i == 0 ? "left elbow hangs below the shoulder"
                                   : "right elbow hangs below the shoulder", drop);
    }

    bool allFinite = true;
    for (int i = 0; i < sk.count(); ++i) allFinite = allFinite && finite3(pose.worldPos[i]);
    check(allFinite, "every bone is a number", allFinite ? 1.0 : 0.0);

    // --------------------------------------------------------------- steering --
    std::printf("[the hands follow the rim]\n");
    SeatRig turned = sportsCockpit();
    Pose turnedPose;
    turnedPose.init(sk);
    SeatedPose sp2;
    sp2.init(&rig);
    settle(sp2, turned, turnedPose);
    // Turned, not found turned: hands hold what moves under them. What they do
    // when that is further than an arm goes is tests/wheel_hands.cpp.
    for (int i = 1; i <= 60; ++i) {
        turned.steerAngle = 0.7f * (float)i / 60.0f;
        turned.steerNorm = 0.77f * (float)i / 60.0f;
        sp2.update(turned, 1.0f / 120.0f, turnedPose);
    }

    for (int i = 0; i < 2; ++i) {
        const Vec3 want = sp2.gripPoint(turned, i == 0);
        const Vec3 got = turnedPose.worldPos[rig.hand[i]];
        check(length(got - want) < 0.05f,
              i == 0 ? "left hand still on its grip, wheel turned"
                     : "right hand still on its grip, wheel turned", length(got - want));
    }
    const float moved = length(turnedPose.worldPos[rig.hand[0]] - pose.worldPos[rig.hand[0]]);
    check(moved > 0.10f, "and the grip moved with the wheel", moved);
    // Eyes lead into the corner.
    const float headYaw = quatYawOf(turnedPose.worldRot[rig.head]) -
                          quatYawOf(turnedPose.worldRot[rig.chest]);
    check(std::fabs(headYaw) > 0.10f, "the head turns into the corner, rad", headYaw);

    // ------------------------------------------------------------- the body ---
    std::printf("[the car throws the body around]\n");
    SeatRig braking = sportsCockpit();
    braking.accel = Vec3(0.0f, 0.0f, -9.0f);    // decelerating hard
    braking.brake = 1.0f;
    Pose brakePose;
    brakePose.init(sk);
    SeatedPose sp3;
    sp3.init(&rig);
    settle(sp3, braking, brakePose);
    const float lean = brakePose.worldPos[rig.chest].z - pose.worldPos[rig.chest].z;
    check(lean > 0.015f, "braking throws the chest forward, m", lean);

    SeatRig cornering = sportsCockpit();
    cornering.accel = Vec3(8.0f, 0.0f, 0.0f);   // pulling right
    Pose cornerPose;
    cornerPose.init(sk);
    SeatedPose sp4;
    sp4.init(&rig);
    settle(sp4, cornering, cornerPose);
    const float roll = cornerPose.worldPos[rig.head].x - pose.worldPos[rig.head].x;
    check(std::fabs(roll) > 0.01f, "and a corner leans it sideways, m", roll);

    // --------------------------------------------------------- car rotation ---
    // The whole pose rides in the car's frame: yaw the car and the driver must
    // come with it, still holding the same rim.
    std::printf("[the driver rides in the car's frame]\n");
    SeatRig yawed = sportsCockpit(1.1f);
    Pose yawPose;
    yawPose.init(sk);
    SeatedPose sp5;
    sp5.init(&rig);
    settle(sp5, yawed, yawPose);
    for (int i = 0; i < 2; ++i) {
        const Vec3 want = sp5.gripPoint(yawed, i == 0);
        const Vec3 got = yawPose.worldPos[rig.hand[i]];
        check(length(got - want) < 0.05f, i == 0 ? "left hand, car yawed"
                                                 : "right hand, car yawed",
              length(got - want));
    }
    check(std::fabs(quatYawOf(yawPose.worldRot[rig.pelvis]) - 1.1f) < 0.35f,
          "and the body faces where the car does",
          quatYawOf(yawPose.worldRot[rig.pelvis]));

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
