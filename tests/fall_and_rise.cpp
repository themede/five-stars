// =============================================================================
//  fall_and_rise.cpp - does a body that gets knocked over fall, lie and stand up
//                  like a body?
//
//  The parts that matter here are all measurable and none of them are visible
//  in a screenshot: how long the fall takes for a given hit, whether the body
//  ends up ON the ground rather than in it, whether it is lying out straight
//  or folded into itself, whether it gets back up on its feet near where it
//  landed, and whether any of that depends on the frame rate.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\fall_and_rise.cpp
//        src\anim\Knockdown.cpp src\anim\Skeleton.cpp src\game\Character.cpp
//        /Fobuild\tobj\ /Fe:build\fall_and_rise.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/anim/Knockdown.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.3f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}

struct Body {
    HumanRig  rig;
    Character ctrl;
    Knockdown kd;
    Pose      pose;

    void init(uint32_t seed = 7u) {
        rig.build();
        ctrl.init(Vec3(0, 0, 0), 0.0f);
        kd.init(&rig, seed);
        pose.init(rig.skel);
    }
    // Which bone is deepest matters as much as how deep: "the left toe is
    // 3 cm under" is a tuning note, "the head is 30 cm under" is a broken pose.
    mutable const char* deepest = "";
    const char* worstName = "";
    float worstBelow = 0.0f;
    float lowestBone() const {
        float lo = 1.0e9f;
        for (int i = 0; i < rig.skel.count(); ++i) {
            if (pose.worldPos[i].y >= lo) continue;
            lo = pose.worldPos[i].y;
            deepest = rig.skel.bones[i].name.c_str();
        }
        return lo;
    }
    bool finite() const {
        for (int i = 0; i < rig.skel.count(); ++i) {
            const Vec3& p = pose.worldPos[i];
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return false;
        }
        return true;
    }
};

// Runs the solver until `stop` says so or the time runs out. Returns the
// seconds elapsed, and tracks the worst ground penetration on the way.
template <class Fn>
static float run(Body& b, float dt, float maxSeconds, float& worstBelow, bool& sane, Fn stop) {
    float t = 0.0f;
    worstBelow = 0.0f;
    sane = true;
    while (t < maxSeconds) {
        b.ctrl.update(Vec3(), 1, dt);
        b.kd.update(dt, b.ctrl, b.pose);
        t += dt;
        const float low = b.lowestBone();
        if (low < worstBelow) { worstBelow = low; b.worstBelow = low; b.worstName = b.deepest; }
        if (!b.finite()) { sane = false; break; }
        if (stop()) break;
    }
    return t;
}

// ---------------------------------------------------------------------------
static void testShoveIsNotAKnockdown() {
    Body b;
    b.init();
    const bool knocked = b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 0.9f), 1.0f);
    std::printf("[a shove is not a knockdown]\n");
    check(!knocked, "a 0.9 m/s nudge leaves it standing", knocked ? 1.0 : 0.0);
    check(!b.ctrl.down(), "and the controller keeps the body", b.ctrl.down() ? 1.0 : 0.0);
}

static void testFall() {
    Body b;
    b.init();
    // Clipped by a car at about 20 km/h, taken at bumper height.
    const bool knocked = b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 5.5f), 0.55f);

    std::printf("[knocked down by a car]\n");
    check(knocked, "it takes the feet away", knocked ? 1.0 : 0.0);
    check(b.ctrl.down(), "the controller hands the body over", b.ctrl.down() ? 1.0 : 0.0);

    float below = 0.0f;
    bool sane = true;
    const float fall = run(b, 1.0f / 200.0f, 4.0f, below, sane,
                           [&] { return b.kd.phase() != FallPhase::Falling; });

    checkRange(fall, 0.20, 1.00, "seconds from the hit to the ground");
    check(sane, "still a body", sane ? 1.0 : 0.0);
    check(b.kd.tilt() > 1.30f, "and it is on the ground, rad from upright", b.kd.tilt());

    // Let it settle, then look at how it is lying.
    run(b, 1.0f / 200.0f, 0.5f, below, sane, [] { return false; });

    const Vec3 head = b.pose.worldPos[b.rig.head];
    const Vec3 foot = b.pose.worldPos[b.rig.foot[0]];
    const float stretch = lengthXZ(head - foot);
    checkRange(stretch, 1.05, 1.95, "lying out straight: head to foot, metres");
    checkRange(head.y, 0.05, 0.55, "head is at ground level, metres");
    std::printf("        deepest bone: %s\n", b.worstName);
    check(below > -0.06f, "nothing sank through the floor, metres", below);

    // A bumper takes the legs: the feet are carried along by the car while the
    // shoulders go back over it.
    check(foot.z > 0.6f, "the feet were carried along by the car, metres", foot.z);
    check(head.z < foot.z - 1.0f, "and the head went back over it, metres",
          head.z - foot.z);
}

static void testGetUp() {
    Body b;
    b.init();
    b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 4.5f), 0.9f);

    float below = 0.0f;
    bool sane = true;
    // Where the hips were lying, at the moment it decides to get up: that is
    // where a body ends up standing, because it pulls its feet under itself
    // rather than walking back to where it was hit.
    float rest = run(b, 1.0f / 200.0f, 6.0f, below, sane,
                     [&] { return b.kd.phase() == FallPhase::Rising; });
    const Vec3 hipsWhenDown = b.pose.worldPos[b.rig.pelvis];

    float below2 = 0.0f;
    const float total = rest + run(b, 1.0f / 200.0f, 8.0f, below2, sane,
                                   [&] { return !b.kd.active(); });
    below = std::min(below, below2);

    std::printf("[and it gets back up]\n");
    check(sane, "no bone went to infinity", sane ? 1.0 : 0.0);
    checkRange(total, 2.0, 6.0, "seconds from knocked down to standing");
    check(!b.ctrl.down(), "the controller has the body back", b.ctrl.down() ? 1.0 : 0.0);
    std::printf("        deepest bone: %s\n", b.worstName);
    check(below > -0.06f, "never sank through the floor, metres", below);

    const Vec3 head = b.pose.worldPos[b.rig.head];
    checkRange(head.y, 1.50, 1.80, "head back at standing height, metres");
    const Vec3 hips = b.pose.worldPos[b.rig.pelvis];
    checkRange(hips.y, 0.85, 1.05, "hips back at standing height, metres");

    // It stands up under its own hips, not back where it was hit.
    const float fromHips = lengthXZ(b.ctrl.state().pos -
                                    Vec3(hipsWhenDown.x, 0.0f, hipsWhenDown.z));
    check(fromHips < 0.70f, "it stood up where its hips were lying, metres", fromHips);
    check(std::fabs(b.ctrl.state().yaw) < 0.05f, "still facing the way it was", b.ctrl.state().yaw);
    check(b.ctrl.recover() > 0.18f, "the first plants still owe the get-up",
          b.ctrl.recover());
}

// Same push, three heights. Where it lands decides which way the body goes
// over, and a push straight through the centre of mass barely turns it at all.
static void testWhereTheHitLands() {
    const float heights[3] = { 0.25f, 0.97f, 1.45f };
    float times[3] = { 0, 0, 0 };
    float headZ[3] = { 0, 0, 0 };

    for (int i = 0; i < 3; ++i) {
        Body b;
        b.init();
        b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 3.5f), heights[i]);
        float below = 0.0f;
        bool sane = true;
        times[i] = run(b, 1.0f / 200.0f, 6.0f, below, sane,
                       [&] { return b.kd.phase() != FallPhase::Falling; });
        headZ[i] = b.pose.worldPos[b.rig.head].z - b.pose.worldPos[b.rig.foot[0]].z;
    }

    std::printf("[where the hit lands decides which way you go over]\n");
    check(headZ[0] < -0.5f, "swept at the shins: head goes back over the hit", headZ[0]);
    check(headZ[2] > 0.5f, "shoved in the chest: head goes away from it", headZ[2]);
    check(times[1] > times[0] * 1.3f && times[1] > times[2] * 1.3f,
          "a push through the centre of mass topples slowest, seconds", times[1]);
    checkRange(times[0], 0.15, 1.20, "swept at the shins, seconds to the ground");
}

static void testFaceUpAndDown() {
    // Pushed from behind, both times. High in the back and you go down on your
    // face; swept at the shins and you land on your back. Either way the body
    // has to end up flat and ON the ground - the pose has no idea where the
    // floor is, so whatever it does with the limbs has to be safe from both
    // sides.
    const float heights[2] = { 1.45f, 0.30f };
    for (int i = 0; i < 2; ++i) {
        Body b;
        b.init(11u + (uint32_t)i);
        b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 4.5f), heights[i]);
        float below = 0.0f;
        bool sane = true;
        run(b, 1.0f / 200.0f, 4.0f, below, sane,
            [&] { return b.kd.phase() == FallPhase::Down && b.kd.tilt() > 1.5f; });

        std::printf("[%s]\n", i == 0 ? "shoved in the back: face down"
                                     : "swept at the shins: on its back");
        check(sane, "stayed a body", sane ? 1.0 : 0.0);
        std::printf("        deepest bone: %s\n", b.worstName);
        check(below > -0.06f, "lying on the ground, not in it, metres", below);
        const float headZ = b.pose.worldPos[b.rig.head].z - b.pose.worldPos[b.rig.foot[0]].z;
        check(i == 0 ? headZ > 0.5f : headZ < -0.5f, "and the head fell the right way",
              headZ);
    }
}

static void testFrameRate() {
    Vec3 ends[2];
    float totals[2];
    const float rates[2] = { 1.0f / 30.0f, 1.0f / 240.0f };
    for (int i = 0; i < 2; ++i) {
        Body b;
        b.init(3u);
        b.kd.knock(b.ctrl, Vec3(1.5f, 0.0f, 4.0f), 0.85f);
        float below = 0.0f;
        bool sane = true;
        totals[i] = run(b, rates[i], 12.0f, below, sane, [&] { return !b.kd.active(); });
        ends[i] = b.ctrl.state().pos;
    }
    std::printf("[frame rate independence]\n");
    check(lengthXZ(ends[0] - ends[1]) < 0.35f, "30 fps vs 240 fps, metres apart",
          lengthXZ(ends[0] - ends[1]));
    check(std::fabs(totals[0] - totals[1]) < 0.4f, "and the same length, seconds apart",
          std::fabs(totals[0] - totals[1]));
}

static void testPushedWhileDown() {
    // Somebody walks into the body while it is lying there: the crowd pushes
    // the controller, and the solver has to carry the whole body with it
    // rather than snapping back.
    Body b;
    b.init();
    b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 4.0f), 0.9f);
    float below = 0.0f;
    bool sane = true;
    run(b, 1.0f / 200.0f, 2.0f, below, sane,
        [&] { return b.kd.phase() == FallPhase::Down; });

    const Vec3 before = b.pose.worldPos[b.rig.head];
    b.ctrl.pushOut(Vec3(0.6f, 0.0f, 0.0f), Vec3(1, 0, 0));   // shoved sideways
    b.ctrl.update(Vec3(), 1, 1.0f / 200.0f);
    b.kd.update(1.0f / 200.0f, b.ctrl, b.pose);
    const Vec3 after = b.pose.worldPos[b.rig.head];

    std::printf("[shoved while lying down]\n");
    check(after.x - before.x > 0.5f, "the whole body moved with the push, metres",
          after.x - before.x);
    check(std::fabs((after.z - before.z)) < 0.15f, "and did not jump lengthways, metres",
          after.z - before.z);
}

static void testLandingIsAHit() {
    Body b;
    b.init();
    b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 5.0f), 0.90f);
    float below = 0.0f;
    bool sane = true;
    run(b, 1.0f / 200.0f, 3.0f, below, sane,
        [&] { return b.kd.phase() == FallPhase::Down; });

    std::printf("[the pavement is a hit]\n");
    check(sane, "stayed a body", sane ? 1.0 : 0.0);
    check(b.kd.landingSpeed() > 1.5f, "shoulder speed on arrival, m/s",
          b.kd.landingSpeed());
    check(b.kd.consumeLanded(), "and the landing is a single edge", 1.0);
    check(!b.kd.consumeLanded(), "which clears itself", 0.0);
    check(Knockdown::landHurt(b.kd.landingSpeed()) > 0.0f,
          "and it is worth health", Knockdown::landHurt(b.kd.landingSpeed()));
    check(Knockdown::landHurt(0.5f) == 0.0f, "a soft sit-down is free",
          Knockdown::landHurt(0.5f));
}

static float roofY(void*, float, float) { return 2.40f; }
static float hillY(void*, float, float z) { return -0.40f * z; }

static float boneClearance(const Body& b, Knockdown::HeightFn h) {
    float lo = 1.0e9f;
    for (int i = 0; i < b.rig.skel.count(); ++i) {
        const Vec3& p = b.pose.worldPos[i];
        lo = std::min(lo, p.y - h(nullptr, p.x, p.z));
    }
    return lo;
}

static void testFallOnARoof() {
    // The solver used to write the pivot at y = 0. A body that was
    // standing on a roof then fell through two metres of air that
    // was not there.
    Body b;
    b.init();
    b.ctrl.setGroundHeight(2.40f);
    b.kd.setHeightQuery(roofY, nullptr);
    b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 4.5f), 0.90f);

    float below = 0.0f;
    bool sane = true;
    run(b, 1.0f / 200.0f, 3.0f, below, sane,
        [&] { return b.kd.phase() == FallPhase::Down && b.kd.tilt() > 1.5f; });

    std::printf("[a fall on a roof stays on the roof]\n");
    check(sane, "stayed a body", sane ? 1.0 : 0.0);
    const float headY = b.pose.worldPos[b.rig.head].y;
    checkRange(headY, 2.45, 3.05, "head is on the roof, not the yard, metres");
    check(boneClearance(b, roofY) > -0.08f, "nothing sank through the roof, metres",
          boneClearance(b, roofY));
    check(std::fabs(b.ctrl.groundHeight() - 2.40f) < 0.02f,
          "the controller is still on the roof, metres", b.ctrl.groundHeight());
}

static void testSlideDownAHill() {
    // Same blow, ice, two floors. The hill's leftover is the same
    // Coulomb the walk already lost, so a body on a 22° icy slope
    // keeps going after the flat one has stopped.
    const float ice = 0.28f;
    auto dump = [&](Knockdown::HeightFn h, float traction) {
        Body b;
        b.init(19u);
        b.ctrl.setTraction(traction);
        if (h) b.kd.setHeightQuery(h, nullptr);
        b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 4.0f), 0.90f);
        float below = 0.0f;
        bool sane = true;
        run(b, 1.0f / 200.0f, 2.5f, below, sane,
            [&] { return b.kd.phase() == FallPhase::Down; });
        const float z0 = b.ctrl.state().pos.z;
        run(b, 1.0f / 200.0f, 1.20f, below, sane, [] { return false; });
        return b.ctrl.state().pos.z - z0;
    };

    const float onFlat = dump(nullptr, ice);
    const float onHill = dump(hillY, ice);

    std::printf("[ice on a hill keeps a lying body moving]\n");
    check(onHill > onFlat + 0.35f, "further downhill than the same fall on ice, metres",
          onHill - onFlat);
    check(onHill > 0.50f, "and it is actually going downhill, metres", onHill);

    Body lie;
    lie.init();
    lie.ctrl.setTraction(ice);
    lie.kd.setHeightQuery(hillY, nullptr);
    lie.kd.knock(lie.ctrl, Vec3(0.0f, 0.0f, 4.0f), 0.90f);
    float below = 0.0f;
    bool sane = true;
    run(lie, 1.0f / 200.0f, 3.0f, below, sane,
        [&] { return lie.kd.phase() == FallPhase::Down && lie.kd.tilt() > 1.5f; });
    check(sane, "the hill did not break the pose", sane ? 1.0 : 0.0);
    check(boneClearance(lie, hillY) > -0.10f, "lying on the slope, not in it, metres",
          boneClearance(lie, hillY));
}

static void testStrikeIsNotAlwaysAFall() {
    std::printf("[a bumper is not always the pavement]\n");

    Body nudge;
    nudge.init();
    const HitResult none = nudge.kd.strike(nudge.ctrl, Vec3(0, 0, 0.8f), 0.40f);
    check(none == HitResult::None, "a parking roll is nothing",
          none == HitResult::None ? 1.0 : 0.0);

    Body shove;
    shove.init();
    const HitResult stagger = shove.kd.strike(shove.ctrl, Vec3(0, 0, 1.8f), 0.40f);
    check(stagger == HitResult::Stagger, "a slow bumper is a stagger",
          stagger == HitResult::Stagger ? 1.0 : 0.0);
    check(!shove.kd.grounded(), "and the body is still up",
          shove.kd.grounded() ? 1.0 : 0.0);

    Body dump;
    dump.init();
    const HitResult fall = dump.kd.strike(dump.ctrl, Vec3(0, 0, 4.2f), 0.40f);
    check(fall == HitResult::Fall, "a car at speed takes the legs",
          fall == HitResult::Fall ? 1.0 : 0.0);
}

// Height = 0.70 x: downhill is -X. Clothes hold ~0.46 g; this grade beats
// that, so a body that has already used up the hit must keep going.
static float hillHeight(void*, float x, float) { return 0.70f * x; }

static void testSlopeSlide() {
    auto travelX = [](bool slope) {
        Body b;
        b.init();
        if (slope) {
            b.kd.setHeightQuery(&hillHeight, nullptr);
            b.ctrl.setGroundNormal(normalize(Vec3(-0.70f, 1.0f, 0.0f)));
        }
        b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 4.5f), 0.55f);
        float below = 0.0f;
        bool sane = true;
        run(b, 1.0f / 200.0f, 1.6f, below, sane,
            [&] { return b.kd.phase() == FallPhase::Down; });
        run(b, 1.0f / 200.0f, 3.6f, below, sane, [] { return false; });
        return b.ctrl.state().pos.x;
    };

    const float flatX = travelX(false);
    const float hillX = travelX(true);
    std::printf("[a slope keeps a lying body sliding]\n");
    check(std::fabs(flatX) < 0.50f, "flat ground does not invent a sideways slide, m",
          flatX);
    check(hillX < -1.20f, "the same body runs downhill, m", hillX);
}

static void testHoldDownBlocksRise() {
    Body b;
    b.init();
    b.kd.knock(b.ctrl, Vec3(0.0f, 0.0f, 5.5f), 0.55f);

    float below = 0.0f;
    bool sane = true;
    run(b, 1.0f / 200.0f, 4.0f, below, sane,
        [&] { return b.kd.phase() == FallPhase::Down && b.kd.tilt() > 1.5f; });

    std::printf("[a body that cannot choose to rise stays down]\n");
    check(b.kd.phase() == FallPhase::Down, "it is on the ground first",
          b.kd.phase() == FallPhase::Down ? 1.0 : 0.0);

    for (int i = 0; i < 1600; ++i) {
        b.kd.holdDown();
        b.ctrl.update(Vec3(), 1, 1.0f / 200.0f);
        b.kd.update(1.0f / 200.0f, b.ctrl, b.pose);
    }
    check(b.kd.phase() == FallPhase::Down, "eight seconds later it is still down",
          b.kd.phase() == FallPhase::Down ? 1.0 : 0.0);
    check(b.kd.riseFrac() < 0.02f, "and a rise never started",
          b.kd.riseFrac());
    check(b.ctrl.down(), "the controller still does not own the body",
          b.ctrl.down() ? 1.0 : 0.0);
}

// A caught foot and a foot on ice are opposite accidents: the one stops the
// support and the body goes over it, the other sends the support on ahead and
// the body sits down behind it.
static void testTripAndSlip() {
    std::printf("[a trip goes over forwards, a slip goes down on the back]\n");
    struct Out { bool fell = false; float ahead = 0.0f, hips = 0.0f, hand = 9.0f, knee = 9.0f; };
    // way: 0 a trip, 1 a slip, 2 a shove in the back
    const auto go = [](int way, float v, float strength) {
        Body b;
        b.init();
        b.ctrl.setVelocity(Vec3(0.0f, 0.0f, way == 2 ? 0.0f : v));
        const HitResult r = way == 0 ? b.kd.trip(b.ctrl, strength)
                          : way == 1 ? b.kd.slip(b.ctrl, strength)
                          : b.kd.hit(b.ctrl, Vec3(0.0f, 0.0f, v * b.kd.cfg.mass), 1.45f);
        Out o;
        o.fell = r != HitResult::None;
        float below = 0.0f;
        bool sane = true;
        run(b, 1.0f / 100.0f, 8.0f, below, sane, [&] {
            for (int i = 0; i < 2; ++i) {
                o.hand = std::min(o.hand, b.pose.worldPos[b.rig.hand[i]].y);
                o.knee = std::min(o.knee, b.pose.worldPos[b.rig.calf[i]].y);
            }
            if (b.kd.phase() == FallPhase::Down) {
                o.ahead = b.pose.worldPos[b.rig.head].z - b.pose.worldPos[b.rig.foot[0]].z;
                o.hips = b.pose.worldPos[b.rig.pelvis].z;
            }
            return !b.kd.active();
        });
        return o;
    };
    float trip = 9.0f, slip = -9.0f, hand = 9.0f, knee = 9.0f;
    for (float v : { 1.4f, 3.0f, 6.0f }) {
        const Out t = go(0, v, 1.0f), i = go(1, v, 1.0f);
        trip = std::min(trip, t.fell ? t.ahead : 0.0f);
        slip = std::max(slip, i.fell ? i.ahead : 0.0f);
        hand = std::min(hand, std::min(t.hand, i.hand));
        knee = std::min(knee, std::min(t.knee, i.knee));
    }
    check(trip > 1.0f, "tripped: the head lies ahead of the feet, metres", trip);
    check(slip < -1.0f, "slipped: the head lies behind the feet, metres", slip);
    const Out walk = go(0, 1.4f, 1.0f), sprint = go(0, 6.0f, 1.0f), light = go(0, 6.0f, 0.35f);
    check(sprint.hips > walk.hips + 1.0f, "a sprint throws further than a walk, metres", sprint.hips - walk.hips);
    check(sprint.hips > light.hips - 0.05f, "a bad trip no less far than a light one, metres", sprint.hips - light.hips);
    check(!go(0, 1.4f, 0.35f).fell, "a light one at a walk is only a stumble", 0.0);
    const Out shove = go(2, 4.0f, 1.0f);
    check(shove.ahead > 1.0f, "shoved in the back: on its face, metres", shove.ahead);
    check(std::min(hand, shove.hand) > 0.02f, "no hand in the ground, down or getting up, metres", std::min(hand, shove.hand));
    check(std::min(knee, shove.knee) > 0.03f, "no knee in the ground either, metres", std::min(knee, shove.knee));
}

// Whichever side the blow comes from, a body comes to rest on its chest or its
// back: on its edge one arm and one leg are in the ground and the others stand
// a metre up in the air.
static void testLiesFlat() {
    std::printf("[lies flat, whichever side the blow came from]\n");
    float high = 0.0f, low = 9.0f, turned = 0.0f;
    for (int k = 0; k < 12; ++k) {
        const float a = PI * (float)k / 6.0f;
        Body b;
        b.init();
        b.kd.knock(b.ctrl, Vec3(std::sin(a), 0.0f, std::cos(a)) * 3.0f, 1.2f);
        float below = 0.0f, t = 0.0f;
        bool sane = true;
        run(b, 1.0f / 100.0f, 3.0f, below, sane, [&] {
            b.kd.holdDown();
            t += 0.01f;
            if (t < 2.5f) return false;
            for (int i = 0; i < 2; ++i)
                for (int bone : { b.rig.hand[i], b.rig.calf[i], b.rig.foot[i] }) {
                    high = std::max(high, b.pose.worldPos[bone].y);
                    low = std::min(low, b.pose.worldPos[bone].y);
                }
            return true;
        });
        run(b, 1.0f / 100.0f, 8.0f, below, sane, [&] { return !b.kd.active(); });
        // The controller faces the way the drawn body does when it takes over.
        const Vec3 l = b.pose.worldPos[b.rig.upperarm[0]], r = b.pose.worldPos[b.rig.upperarm[1]];
        const float drawn = std::atan2(-(r.z - l.z), r.x - l.x);
        turned = std::max(turned, std::fabs(wrapPi(drawn - b.ctrl.state().yaw)));
    }
    check(high < 0.40f, "highest hand, knee or ankle, metres", high);
    check(low > -0.02f, "lowest hand, knee or ankle, metres", low);
    check(turned < 0.10f, "gets up facing where the controller faces, rad", turned);
}

int main() {
    testShoveIsNotAKnockdown();
    testFall();
    testGetUp();
    testWhereTheHitLands();
    testFaceUpAndDown();
    testFrameRate();
    testPushedWhileDown();
    testLandingIsAHit();
    testFallOnARoof();
    testSlideDownAHill();
    testStrikeIsNotAlwaysAFall();
    testSlopeSlide();
    testHoldDownBlocksRise();
    testTripAndSlip();
    testLiesFlat();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
