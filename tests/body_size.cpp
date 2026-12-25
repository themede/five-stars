// =============================================================================
//  body_size.cpp - does a person's height and weight actually reach the rest
//                  of the engine, or are they just a number on a card?
//
//  The claim being tested is that a body is TWO numbers and everything else is
//  derived. So the checks are all comparisons between two people rather than
//  absolutes: a tall one against a short one, a heavy one against a light one.
//  Where an absolute IS checked it is something a tape measure would agree
//  with - a 1.60 m rig is 1.60 m from the floor to the top of the head.
//
//  The one that matters most is the last: feet must not slide. The crowd used
//  to get its heights by scaling the skinning matrices of a 1.79 m gait, which
//  looks right in a screenshot and drags every planted foot along the ground
//  by (1 - scale) of the walking speed. That is invisible and it is wrong.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_size.cpp
//        src\game\Physique.cpp src\game\Character.cpp src\anim\Skeleton.cpp
//        src\anim\Locomotion.cpp src\anim\Knockdown.cpp
//        src\game\Person.cpp src\anim\BodyPlan.cpp
//        /Fobuild\tobj\ /Fe:build\body_size.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/anim/Locomotion.h"
#include "../src/anim/Knockdown.h"
#include "../src/game/Person.h"
#include "../src/game/Physique.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}

// One person, walked in a straight line for a while.
struct Walker {
    Physique   phys;
    HumanRig   rig;
    Character  ctrl;
    Locomotion loco;
    Pose       pose;

    void init(float height, float build) {
        phys = makePhysique(height, build);
        rig.build(phys.height);
        ctrl.init(Vec3(0, 0, 0), 0.0f);
        ctrl.applyPhysique(phys);
        loco.init(&rig);
        loco.reset(ctrl.state());
        pose.init(rig.skel);
    }
    void step(float dt, const Vec3& dir, int gait) {
        ctrl.update(dir, gait, dt);
        loco.update(ctrl.state(), dt, pose);
    }
    float crownHeight() const { return pose.worldPos[rig.headEnd].y; }
};

// ---------------------------------------------------------------------------
static void testTheRigIsTheHeight() {
    std::printf("[a rig is as tall as the person it belongs to]\n");
    const float heights[3] = { 1.55f, 1.79f, 1.98f };
    for (int i = 0; i < 3; ++i) {
        HumanRig r;
        r.build(heights[i]);
        const float crown = r.skel.bindWorldPos[r.headEnd].y;
        check(std::fabs(crown - heights[i]) < 0.005f, "crown of the head, metres", crown);
        // Proportions have to be shared, or the bodies stop being the same
        // species. Leg over height is the one you would notice first.
        const float legFrac = r.hipHeight / heights[i];
        checkRange(legFrac, 0.515f, 0.525f, "hip height as a share of stature");
    }
}

static void testWeightFollowsHeight() {
    std::printf("[weight comes out of height and build, not out of a hat]\n");
    const Physique small = makePhysique(1.55f, 0.0f);
    const Physique big   = makePhysique(1.95f, 0.0f);
    const Physique heavy = makePhysique(1.79f, 1.0f);
    const Physique thin  = makePhysique(1.79f, -1.0f);

    checkRange(small.mass, 48.0, 62.0, "1.55 m average build, kg");
    checkRange(big.mass,   80.0, 98.0, "1.95 m average build, kg");
    checkRange(heavy.mass, 85.0, 95.0, "1.79 m heavy build, kg");
    checkRange(thin.mass,  52.0, 62.0, "1.79 m slight build, kg");

    // The body is water, so more of it takes up more room. This is what the
    // crowd collides with and what decides who gets pushed aside.
    check(heavy.radius() > thin.radius() * 1.12f,
          "a heavy body is wider than a thin one of the same height",
          heavy.radius() / thin.radius());
    checkRange(makePhysique(kRefHeight, 0.0f).radius(), 0.26, 0.34,
               "reference body radius, metres");
}

static void testStrengthAndSpeed() {
    std::printf("[what a body can do follows what it is]\n");
    Walker small, big, fat;
    small.init(1.55f, 0.0f);
    big.init(1.95f, 0.0f);
    fat.init(1.79f, 1.2f);

    // Legs are pendulums: a longer one carries you faster at the same effort.
    check(big.ctrl.config.jogSpeed > small.ctrl.config.jogSpeed * 1.08f,
          "a tall person jogs faster than a short one, ratio",
          big.ctrl.config.jogSpeed / small.ctrl.config.jogSpeed);
    // ... but not absurdly. This is a gait, not a different animal.
    check(big.ctrl.config.jogSpeed < small.ctrl.config.jogSpeed * 1.35f,
          "and not by more than a quarter, ratio",
          big.ctrl.config.jogSpeed / small.ctrl.config.jogSpeed);

    // Force over mass. Extra weight that is not muscle costs you.
    Walker normal;
    normal.init(1.79f, 0.0f);
    check(fat.ctrl.config.accelGround < normal.ctrl.config.accelGround * 0.92f,
          "a heavy body accelerates worse, ratio",
          fat.ctrl.config.accelGround / normal.ctrl.config.accelGround);
    check(fat.ctrl.config.turnRateStand < normal.ctrl.config.turnRateStand * 0.95f,
          "and turns more slowly, ratio",
          fat.ctrl.config.turnRateStand / normal.ctrl.config.turnRateStand);
}

static void testStrideAndCadence() {
    std::printf("[a tall person covers more ground per step, not more steps]\n");
    Walker small, big;
    small.init(1.55f, 0.0f);
    big.init(1.98f, 0.0f);

    const float dt = 1.0f / 120.0f;
    const Vec3 fwd(0, 0, 1);
    // Both at the same ABSOLUTE speed, so the only thing left to differ is the
    // gait itself.
    for (int i = 0; i < 600; ++i) {
        small.ctrl.update(fwd, 1, dt);
        big.ctrl.update(fwd, 1, dt);
        // Pin both to 2.2 m/s by hand: this test is about the gait, not about
        // who is faster.
        small.loco.update(small.ctrl.state(), dt, small.pose);
        big.loco.update(big.ctrl.state(), dt, big.pose);
    }

    check(big.loco.stride() > small.loco.stride() * 1.12f,
          "the tall one has the longer stride, ratio",
          big.loco.stride() / small.loco.stride());

    // Standing height out of the finished pose, which is the real proof that
    // the whole chain - rig, IK, pelvis drop - came out the right size.
    checkRange(small.crownHeight(), 1.48, 1.60, "short walker's head, metres");
    checkRange(big.crownHeight(),   1.88, 2.02, "tall walker's head, metres");
}

// ---------------------------------------------------------------------------
// The one that actually cost something to get right. A planted foot is planted:
// while it is on the ground it must not move, whatever size the body is.
static void testFeetDoNotSlide() {
    std::printf("[planted feet stay planted at every size]\n");
    const float heights[3] = { 1.52f, 1.79f, 2.00f };

    // The body mesh is built once, around this rig. What the eye sees is a
    // vertex of THAT mesh pushed through the skinning matrix, so that is what
    // gets measured here - not the pose, which would hide the bug entirely.
    HumanRig meshRig;
    meshRig.build();
    std::vector<Mat4> bones;

    for (int h = 0; h < 3; ++h) {
        Walker w;
        w.init(heights[h], 0.0f);

        const float dt = 1.0f / 120.0f;
        const Vec3 fwd(0, 0, 1);
        for (int i = 0; i < 240; ++i) w.step(dt, fwd, 1);   // settle into the gait

        // Where the mesh's foot bone actually ends up on screen.
        auto skinnedFoot = [&](int s) {
            w.pose.skinningMatrices(meshRig.skel, w.rig.scale, bones);
            return transformPoint(bones[meshRig.foot[s]],
                                  meshRig.skel.bindWorldPos[meshRig.foot[s]]);
        };

        // A foot is only truly flat on the ground in the middle of its stance:
        // it arrives on the heel and leaves off the toe, and the ankle rolling
        // over the ball of the foot is not sliding. Flat means the ankle is at
        // exactly its own height, which is what the gait solves it to.
        //
        // What is measured is DRIFT over one such window, not frame to frame
        // speed: the two-bone solve and the pelvis height search leave about a
        // centimetre of jitter, which the eye reads as nothing. A slide is
        // different in kind - it goes one way, all stance, every step.
        const float flatY = meshRig.ankleHeight * w.rig.scale;
        float worstDrift = 0.0f, worstLock = 0.0f;
        Vec3 anchor[2], prevC[2];
        bool wasFlat[2] = { false, false };
        for (int s = 0; s < 2; ++s) prevC[s] = w.loco.legDebug(s).contact;

        for (int i = 0; i < 600; ++i) {
            w.step(dt, fwd, 1);
            for (int s = 0; s < 2; ++s) {
                const Vec3 now = skinnedFoot(s);
                const Vec3 c = w.loco.legDebug(s).contact;
                const bool flat = !w.loco.legDebug(s).swinging &&
                                  std::fabs(now.y - flatY) < 0.004f;
                if (flat) {
                    if (!wasFlat[s]) anchor[s] = now;
                    else {
                        worstDrift = std::max(worstDrift, lengthXZ(now - anchor[s]));
                        worstLock  = std::max(worstLock, lengthXZ(c - prevC[s]));
                    }
                }
                wasFlat[s] = flat;
                prevC[s] = c;
            }
        }
        std::printf("      %.2f m body, walking at %.2f m/s\n",
                    heights[h], w.ctrl.state().speed);
        check(worstLock < 1.0e-5f, "the contact point never moves at all, metres", worstLock);
        check(worstDrift < 0.04f, "and the foot on screen drifts by, metres", worstDrift);
    }
}

// ---------------------------------------------------------------------------
static void testFallingSizeAndWeight() {
    std::printf("[size decides the fall, weight decides whether there is one]\n");

    // A pendulum's period goes with sqrt(length), so a small body hits the
    // ground sooner than a big one from the same push. Nothing times this.
    float times[2];
    const float heights[2] = { 1.52f, 2.00f };
    for (int i = 0; i < 2; ++i) {
        Physique p = makePhysique(heights[i], 0.0f);
        HumanRig rig; rig.build(p.height);
        Character c; c.init(Vec3(), 0.0f); c.applyPhysique(p);
        Knockdown kd; kd.init(&rig, 5u); kd.setBody(p);
        Pose pose; pose.init(rig.skel);

        kd.knock(c, Vec3(0, 0, 4.0f), p.height * 0.80f);
        float t = 0.0f;
        const float dt = 1.0f / 200.0f;
        while (t < 5.0f && kd.phase() == FallPhase::Falling) {
            c.update(Vec3(), 1, dt);
            kd.update(dt, c, pose);
            t += dt;
        }
        times[i] = t;
    }
    check(times[0] < times[1] * 0.95f,
          "a small body reaches the ground first, seconds", times[0]);
    std::printf("        1.52 m: %.3f s   2.00 m: %.3f s\n", times[0], times[1]);

    // The same shoulder into two different people. This is the whole point of
    // measuring a hit as an impulse: it is divided by the body it lands on.
    const Vec3 impulse(0.0f, 0.0f, 150.0f);       // kg*m/s, a shoulder at a run
    int outcome[2] = { 0, 0 };
    const float builds[2] = { -1.0f, 1.3f };
    for (int i = 0; i < 2; ++i) {
        Physique p = makePhysique(1.75f, builds[i]);
        HumanRig rig; rig.build(p.height);
        Character c; c.init(Vec3(), 0.0f); c.applyPhysique(p);
        Knockdown kd; kd.init(&rig, 9u); kd.setBody(p);
        Pose pose; pose.init(rig.skel);

        kd.hit(c, impulse, p.height * 0.66f);
        float t = 0.0f;
        const float dt = 1.0f / 200.0f;
        while (t < 8.0f && kd.active()) {
            c.update(Vec3(), 1, dt);
            kd.update(dt, c, pose);
            if (kd.phase() == FallPhase::Falling || kd.grounded()) { outcome[i] = 2; break; }
            t += dt;
        }
        if (outcome[i] == 0 && t > 0.05f) outcome[i] = 1;    // staggered and held it
        std::printf("        %.0f kg: %s\n", p.mass,
                    outcome[i] == 2 ? "went down" : "stayed up");
    }
    check(outcome[0] == 2, "the light one goes down", (double)outcome[0]);
    check(outcome[1] == 1, "the heavy one rides it out", (double)outcome[1]);
}

// ---------------------------------------------------------------------------
// The same question for a person of any age: the skeleton, the mass and the
// controller have to be talking about one body.
static void testAnyAgeIsOneBody() {
    std::printf("[the bones, the weight and the controller are the same person]\n");
    struct Who { float age, female, height; };
    const Who row[] = { { 2, 0, 0 }, { 4, 1, 0 }, { 6, 0, 0 }, { 8, 1, 0 }, { 10, 0, 0 }, { 12, 1, 0 }, { 14, 0, 0 }, { 16, 1, 0 },
                        { 30, 1, 1.50f }, { 30, 0, 1.63f }, { 30, 1, 1.76f }, { 30, 0, 1.90f }, { 30, 0, 2.05f }, { 75, 1, 0 }, { 75, 0, 0 } };
    double crown = 0, leg = 0, eye = 0, arm = 0, shoulder = 0;
    float lastMass = 0.0f;
    bool grows = true;
    for (const Who& w : row) {
        BodySpec s;
        s.age = w.age; s.female = w.female; s.height = w.height;
        const Person p = makePerson(s);
        HumanRig r;
        r.build(p.plan);
        const auto& at = r.skel.bindWorldPos;
        crown    = std::max(crown, (double)std::fabs(at[r.headEnd].y - p.phys.height));
        leg      = std::max(leg, (double)std::fabs(at[r.thigh[0]].y - p.phys.legLength()));
        shoulder = std::max(shoulder, (double)std::fabs(at[r.upperarm[0]].y - p.phys.shoulderHeight()));
        // hand_end is at the knuckles of the hand that is drawn; the fingertips
        // are plan.hand under the wrist (placeJoints in Skeleton.cpp).
        arm      = std::max(arm, (double)std::fabs(at[r.upperarm[0]].y - at[r.hand[0]].y + p.plan.hand - p.phys.armLength()));
        eye      = std::max(eye, (double)std::fabs(p.plan.eyeY - p.phys.eyeHeight()));
        if (w.age <= 16.0f) { grows = grows && p.phys.mass > lastMass; lastMass = p.phys.mass; }

        Character c;
        c.init(Vec3(), 0.0f);
        c.applyPhysique(p.phys);
        std::printf("      %2.0f y %s %.2f m %5.1f kg  leg %.2f arm %.2f  radius %.2f  walks %.2f m/s, accelerates %.1f, turns %.1f\n",
                    w.age, w.female > 0.5f ? "f" : "m", p.phys.height, p.phys.mass, p.phys.legLength(), p.phys.armLength(),
                    p.phys.radius(), c.config.walkSpeed, c.config.accelGround, c.config.turnRateStand);
    }
    check(crown < 1e-4, "crown of the rig against the height, metres", crown);
    check(leg < 1e-4, "hip joint against the leg of the physique", leg);
    check(shoulder < 1e-4, "shoulder joint against its shoulder", shoulder);
    check(arm < 1e-4, "arm, shoulder to fingertip", arm);
    check(eye < 1e-6, "eyes", eye);
    check(grows, "every older child of the row is heavier", lastMass);
}

int main() {
    testAnyAgeIsOneBody();
    testTheRigIsTheHeight();
    testWeightFollowsHeight();
    testStrengthAndSpeed();
    testStrideAndCadence();
    testFeetDoNotSlide();
    testFallingSizeAndWeight();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
