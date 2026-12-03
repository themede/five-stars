// =============================================================================
//  gait_turn.cpp - do the feet stay on their own sides through a turn?
//
//  The interesting failure is invisible in a still frame: the body yaws
//  around the hips while a planted foot stays put, and that foot's local X
//  flips sign. The other foot then lands on the same side. That is the
//  pretzel. These checks walk, jog and pivot through 90° and 180° and
//  refuse a crossed plant, a collapsed stance, or a shin that swings
//  through the other ankle.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\gait_turn.cpp
//        src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\gait_turn.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "../src/anim/Locomotion.h"
#include "../src/game/Physique.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

struct TurnProbe {
    float worstCross = 0.0f;   // how far a foot went onto the wrong side, metres
    float minSep     = 99.0f;  // closest XZ the two plants got
    float minLat     = 99.0f;  // smallest on-side laterality (negative = crossed)
    float midSep     = 99.0f;  // closest a swinging foot got to the other plant
    float travelled  = 0.0f;
    float yawAbs     = 0.0f;
};

static float laterality(const Vec3& contact, const CharacterState& cs, float sideSign) {
    const Vec3 d(contact.x - cs.pos.x, 0.0f, contact.z - cs.pos.z);
    const Vec3 right(std::cos(cs.yaw), 0.0f, -std::sin(cs.yaw));
    return dot(d, right) * sideSign;
}

static TurnProbe runScenario(Character& body, Locomotion& loco, Pose& pose,
                             const Vec3& dir, int gait, float seconds) {
    TurnProbe p;
    const float dt = 1.0f / 120.0f;
    Vec3 prev = body.state().pos;
    float prevYaw = body.state().yaw;
    const int n = (int)(seconds / dt);
    for (int i = 0; i < n; ++i) {
        body.update(dir, gait, dt);
        loco.update(body.state(), dt, pose);
        const CharacterState& cs = body.state();

        const Vec3 c0 = loco.legDebug(0).contact;
        const Vec3 c1 = loco.legDebug(1).contact;
        const float lat0 = laterality(c0, cs, -1.0f);
        const float lat1 = laterality(c1, cs,  1.0f);
        p.minLat = std::min(p.minLat, std::min(lat0, lat1));
        p.worstCross = std::max(p.worstCross, std::max(0.0f, -lat0));
        p.worstCross = std::max(p.worstCross, std::max(0.0f, -lat1));
        p.minSep = std::min(p.minSep, lengthXZ(c0 - c1));

        for (int s = 0; s < 2; ++s) {
            if (!loco.legDebug(s).swinging) continue;
            const Vec3 other = loco.legDebug(1 - s).contact;
            p.midSep = std::min(p.midSep, lengthXZ(loco.legDebug(s).contact - other));
        }

        p.travelled += lengthXZ(cs.pos - prev);
        p.yawAbs += std::fabs(wrapPi(cs.yaw - prevYaw));
        prev = cs.pos;
        prevYaw = cs.yaw;
    }
    return p;
}

static void testWalkTurns() {
    std::printf("[walk 90 and 180]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 180; ++i) {
        body.update(Vec3(0, 0, 1), 0, dt);
        loco.update(body.state(), dt, pose);
    }

    TurnProbe right = runScenario(body, loco, pose, Vec3(1, 0, 0), 0, 1.6f);
    check(right.worstCross < 0.035f, "walk 90, crossed plant, metres",
          right.worstCross);
    check(right.minSep > 0.10f, "walk 90, feet stay apart, metres",
          right.minSep);
    check(right.midSep > 0.07f, "walk 90, swing clears the other ankle, metres",
          right.midSep);
    check(right.yawAbs > 1.2f, "walk 90, the body actually turned, rad",
          right.yawAbs);
    check(right.travelled > 1.2f, "walk 90, still moving, metres",
          right.travelled);

    TurnProbe about = runScenario(body, loco, pose, Vec3(0, 0, -1), 0, 2.0f);
    check(about.worstCross < 0.040f, "walk 180, crossed plant, metres",
          about.worstCross);
    check(about.minSep > 0.09f, "walk 180, feet stay apart, metres",
          about.minSep);
    check(about.midSep > 0.06f, "walk 180, swing clears the other ankle, metres",
          about.midSep);
}

static void testJogArc() {
    std::printf("[jog arc]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 240; ++i) {
        body.update(Vec3(0, 0, 1), 1, dt);
        loco.update(body.state(), dt, pose);
    }

    // Hold a changing heading so this is an arc, not a snap.
    TurnProbe p;
    Vec3 prev = body.state().pos;
    float prevYaw = body.state().yaw;
    for (int i = 0; i < 240; ++i) {
        const float a = (float)i / 240.0f * 1.8f;
        const Vec3 dir(std::sin(a), 0.0f, std::cos(a));
        body.update(dir, 1, dt);
        loco.update(body.state(), dt, pose);
        const CharacterState& cs = body.state();
        const Vec3 c0 = loco.legDebug(0).contact;
        const Vec3 c1 = loco.legDebug(1).contact;
        const float lat0 = laterality(c0, cs, -1.0f);
        const float lat1 = laterality(c1, cs,  1.0f);
        p.minLat = std::min(p.minLat, std::min(lat0, lat1));
        p.worstCross = std::max(p.worstCross, std::max(0.0f, -std::min(lat0, lat1)));
        p.minSep = std::min(p.minSep, lengthXZ(c0 - c1));
        p.travelled += lengthXZ(cs.pos - prev);
        p.yawAbs += std::fabs(wrapPi(cs.yaw - prevYaw));
        prev = cs.pos;
        prevYaw = cs.yaw;
    }
    check(p.worstCross < 0.030f, "jog arc, crossed plant, metres", p.worstCross);
    check(p.minSep > 0.10f, "jog arc, feet stay apart, metres", p.minSep);
    check(p.yawAbs > 1.0f, "jog arc, heading changed, rad", p.yawAbs);
    check(p.travelled > 3.0f, "jog arc, still a jog, metres", p.travelled);
}

static void testStandPivot() {
    std::printf("[standstill pivot]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    body.setAimLock(true, 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    TurnProbe p;
    for (int i = 0; i < 180; ++i) {
        const float yaw = (float)i / 180.0f * PI;
        body.setAimLock(true, yaw);
        body.update(Vec3(), 1, dt);
        loco.update(body.state(), dt, pose);
        const CharacterState& cs = body.state();
        const Vec3 c0 = loco.legDebug(0).contact;
        const Vec3 c1 = loco.legDebug(1).contact;
        const float lat0 = laterality(c0, cs, -1.0f);
        const float lat1 = laterality(c1, cs,  1.0f);
        p.worstCross = std::max(p.worstCross, std::max(0.0f, -std::min(lat0, lat1)));
        p.minSep = std::min(p.minSep, lengthXZ(c0 - c1));
        for (int s = 0; s < 2; ++s) {
            if (!loco.legDebug(s).swinging) continue;
            p.midSep = std::min(p.midSep,
                                lengthXZ(loco.legDebug(s).contact - loco.legDebug(1 - s).contact));
        }
        p.yawAbs = std::fabs(wrapPi(cs.yaw));
    }
    check(p.yawAbs > 2.4f, "pivot reached about 180, rad", p.yawAbs);
    check(p.worstCross < 0.045f, "pivot, crossed plant, metres", p.worstCross);
    check(p.minSep > 0.09f, "pivot, feet stay apart, metres", p.minSep);
    check(p.midSep > 0.06f, "pivot, swing clears the other ankle, metres",
          p.midSep);
}

static void testWalkTurnSlowerThanPivot() {
    std::printf("[walk turn is not a pivot]\n");
    Character stand, walk;
    stand.init(Vec3(), 0.0f);
    walk.init(Vec3(), 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 200; ++i)
        walk.update(Vec3(0, 0, 1), 0, dt);

    float standYaw = 0.0f, walkYaw = 0.0f;
    for (int i = 0; i < 24; ++i) {
        stand.update(Vec3(1, 0, 0), 0, dt);
        walk.update(Vec3(1, 0, 0), 0, dt);
        standYaw += std::fabs(stand.state().angVel) * dt;
        walkYaw  += std::fabs(walk.state().angVel) * dt;
    }
    check(walkYaw < standYaw * 0.70f,
          "a walking 90 is slower than a standstill one, rad",
          walkYaw / std::max(standYaw, 1e-4f));
    check(walk.state().speed > 0.8f, "and the walk did not stall, m/s",
          walk.state().speed);
}

static float slopeY(void*, float x, float z) {
    return x * 0.26f + z * 0.22f;
}

static float kerbZ(void*, float, float z) {
    return z > 2.20f ? 0.22f : 0.0f;
}

static void testFeetOnASlope() {
    std::printf("[feet follow a slope]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    loco.setHeightQuery(&slopeY, nullptr);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    float maxErr = 0.0f;
    float maxFootDelta = 0.0f;
    for (int i = 0; i < 360; ++i) {
        const Vec3 p = body.state().pos;
        body.setGroundHeight(slopeY(nullptr, p.x, p.z));
        body.update(Vec3(1, 0, 0), 0, dt);
        loco.setGroundY(slopeY(nullptr, body.state().pos.x, body.state().pos.z));
        loco.update(body.state(), dt, pose);
        const Vec3 c0 = loco.legDebug(0).contact;
        const Vec3 c1 = loco.legDebug(1).contact;
        if (!loco.legDebug(0).swinging)
            maxErr = std::max(maxErr, std::fabs(c0.y - slopeY(nullptr, c0.x, c0.z)));
        if (!loco.legDebug(1).swinging)
            maxErr = std::max(maxErr, std::fabs(c1.y - slopeY(nullptr, c1.x, c1.z)));
        if (!loco.legDebug(0).swinging && !loco.legDebug(1).swinging)
            maxFootDelta = std::max(maxFootDelta, std::fabs(c0.y - c1.y));
    }
    check(body.state().pos.x > 1.2f, "walked up the slope, metres", body.state().pos.x);
    check(maxErr < 0.04f, "each sole sits on the ground under it, metres", maxErr);
    check(maxFootDelta > 0.02f, "the two plants are not on one plane, metres",
          maxFootDelta);
}

static void testKerbIsASnag() {
    std::printf("[a kerb at speed is a catch]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    loco.setHeightQuery(&kerbZ, nullptr);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    bool snagged = false;
    float rise = 0.0f;
    for (int i = 0; i < 480; ++i) {
        body.update(Vec3(0, 0, 1), 2, dt);
        loco.update(body.state(), dt, pose);
        Locomotion::Snag sn;
        while (loco.consumeSnag(sn)) {
            snagged = true;
            rise = std::max(rise, sn.rise);
        }
        if (snagged && body.state().pos.z > 2.0f) break;
    }
    check(body.state().speed > 2.8f, "it was a sprint, m/s", body.state().speed);
    check(snagged, "the swing caught the lip", snagged ? 1.0 : 0.0);
    check(rise > 0.13f, "and the lip was a kerb, metres", rise);
}

static void testRampIsNotASnag() {
    std::printf("[a ramp is not a kerb]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    loco.setHeightQuery(&slopeY, nullptr);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    bool snagged = false;
    for (int i = 0; i < 360; ++i) {
        const Vec3 p = body.state().pos;
        body.setGroundHeight(slopeY(nullptr, p.x, p.z));
        body.update(Vec3(1, 0, 0), 1, dt);
        loco.update(body.state(), dt, pose);
        Locomotion::Snag sn;
        while (loco.consumeSnag(sn)) snagged = true;
    }
    check(body.state().speed > 2.4f, "it was a jog, m/s", body.state().speed);
    check(!snagged, "a steady ramp is not a catch", snagged ? 1.0 : 0.0);
}

static void testLimpShortensTheHurtStep() {
    std::printf("[a hurt plant is a short one]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    loco.setLimp(0.90f, 0);          // left
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());

    const float dt = 1.0f / 120.0f;
    float lMin = 1.0e9f, lMax = -1.0e9f, rMin = 1.0e9f, rMax = -1.0e9f;
    for (int i = 0; i < 480; ++i) {
        body.update(Vec3(0, 0, 1), 1, dt);
        loco.update(body.state(), dt, pose);
        const CharacterState& cs = body.state();
        const Vec3 fwd(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));
        for (int s = 0; s < 2; ++s) {
            if (loco.legDebug(s).swinging) continue;
            const float lead = dot(loco.legDebug(s).contact - cs.pos, fwd);
            if (s == 0) { lMin = std::min(lMin, lead); lMax = std::max(lMax, lead); }
            else        { rMin = std::min(rMin, lead); rMax = std::max(rMax, lead); }
        }
    }
    const float lTravel = lMax - lMin;
    const float rTravel = rMax - rMin;
    check(body.state().speed > 2.2f, "it was still a jog, m/s", body.state().speed);
    check(lTravel + 0.04f < rTravel,
          "the hurt plant travels less under the body, metres",
          rTravel - lTravel);
}

static void testLookGoesToTheCamera() {
    std::printf("[the head looks where it is told]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());
    loco.setLook(Vec3(1.0f, 0.0f, 0.0f));   // +X, body faces +Z
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 80; ++i)
        loco.update(body.state(), dt, pose);
    check(loco.lookYaw() > 0.45f, "standing, the head yaws toward +X, rad",
          loco.lookYaw());

    for (int i = 0; i < 200; ++i) {
        body.update(Vec3(0, 0, 1), 2, dt);
        loco.setLook(Vec3(1.0f, 0.0f, 0.0f));
        loco.update(body.state(), dt, pose);
    }
    check(std::fabs(loco.lookYaw()) < 0.55f,
          "at a run the head comes back onto the path, rad",
          loco.lookYaw());
}

static void testChestFollowsALongLook() {
    std::printf("[the chest follows a long look]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());
    loco.setLook(Vec3(1.0f, 0.0f, 0.0f));
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 100; ++i)
        loco.update(body.state(), dt, pose);
    const float standChest = loco.chestYaw();
    check(standChest > 0.08f, "standing, the chest yaws toward +X, rad",
          standChest);
    check(loco.lookYaw() > standChest, "and the head still leads it, rad",
          loco.lookYaw() - standChest);

    float runChest = 0.0f;
    int n = 0;
    for (int i = 0; i < 240; ++i) {
        body.update(Vec3(0, 0, 1), 2, dt);
        loco.setLook(Vec3(1.0f, 0.0f, 0.0f));
        loco.update(body.state(), dt, pose);
        if (i >= 160) {
            runChest += loco.chestYaw();
            ++n;
        }
    }
    runChest /= std::max(n, 1);
    check(runChest < standChest * 0.55f,
          "at a run the chest comes back onto the path, rad",
          runChest);
}

static void testBurdenHunches() {
    std::printf("[rain and a spent body close the chest]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 80; ++i)
        loco.update(body.state(), dt, pose);
    const float dry = loco.hunch();
    loco.setBurden(1.0f, -0.85f, 0.0f, 0.0f);
    for (int i = 0; i < 160; ++i)
        loco.update(body.state(), dt, pose);
    check(loco.hunch() > dry + 0.10f, "rain and cold hunch the ribs, rad",
          loco.hunch() - dry);
    loco.reset(body.state());
    loco.setBurden(0.0f, 0.0f, 0.90f, 0.0f);
    for (int i = 0; i < 160; ++i)
        loco.update(body.state(), dt, pose);
    check(loco.hunch() > 0.05f, "an empty tank drops the chest too, rad",
          loco.hunch());
    loco.reset(body.state());
    loco.setBurden(0.0f, 0.0f, 0.0f, 1.0f);
    for (int i = 0; i < 160; ++i)
        loco.update(body.state(), dt, pose);
    check(loco.hunch() > 0.02f && loco.hunch() < 0.10f,
          "a gun in the hand is a small ready, rad",
          loco.hunch());
}

static void testFirstStepLeavesTheLoadedHip() {
    std::printf("[the first step leaves the loaded hip]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion loco;
    loco.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    loco.reset(body.state());
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 16; ++i)
        loco.update(body.state(), dt, pose);

    int first = -1;
    for (int i = 0; i < 80; ++i) {
        body.update(Vec3(0, 0, 1), 0, dt);
        loco.update(body.state(), dt, pose);
        const bool l = loco.legDebug(0).swinging;
        const bool r = loco.legDebug(1).swinging;
        if (l || r) {
            first = l ? 0 : 1;
            break;
        }
    }
    check(first == 0, "reset parks the right hip, so the left steps off",
          (double)first);
}

static void testSpentShortensTheStride() {
    std::printf("[an empty tank shortens the stride]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion fresh, spent;
    fresh.init(&rig);
    spent.init(&rig);
    Pose a, b;
    a.init(rig.skel);
    b.init(rig.skel);
    fresh.reset(body.state());
    spent.reset(body.state());
    spent.setBurden(0.0f, 0.0f, 1.0f, 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 200; ++i) {
        body.update(Vec3(0, 0, 1), 1, dt);
        fresh.update(body.state(), dt, a);
        spent.update(body.state(), dt, b);
    }
    check(fresh.stride() > 1.10f, "fresh stride is a jog, metres",
          fresh.stride());
    check(spent.stride() < fresh.stride() * 0.92f,
          "spent stride is shorter, ratio",
          spent.stride() / std::max(fresh.stride(), 1.0e-3f));
}

static void testLandShortensTheCatch() {
    std::printf("[a landing shortens the next plant]\n");
    HumanRig rig;
    rig.build();
    Character body;
    body.init(Vec3(), 0.0f);
    Locomotion fresh, land;
    fresh.init(&rig);
    land.init(&rig);
    Pose a, b;
    a.init(rig.skel);
    b.init(rig.skel);
    fresh.reset(body.state());
    land.reset(body.state());
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 160; ++i) {
        body.update(Vec3(0, 0, 1), 1, dt);
        fresh.update(body.state(), dt, a);
        land.update(body.state(), dt, b);
    }
    land.absorbLand(0.85f);
    land.update(body.state(), dt, b);
    check(land.landW() > 0.55f, "the catch is still in the hips",
          land.landW());
    check(land.stride() < fresh.stride() * 0.90f,
          "and the next stride is short, ratio",
          land.stride() / std::max(fresh.stride(), 1.0e-3f));
    check(land.hunch() > fresh.hunch() + 0.04f,
          "the chest folds over the plant, rad",
          land.hunch() - fresh.hunch());
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testWalkTurnSlowerThanPivot();
    testWalkTurns();
    testJogArc();
    testStandPivot();
    testFeetOnASlope();
    testKerbIsASnag();
    testRampIsNotASnag();
    testLimpShortensTheHurtStep();
    testLookGoesToTheCamera();
    testChestFollowsALongLook();
    testBurdenHunches();
    testFirstStepLeavesTheLoadedHip();
    testSpentShortensTheStride();
    testLandShortensTheCatch();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
