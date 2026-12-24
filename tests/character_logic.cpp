// =============================================================================
//  character_logic.cpp - does the movement controller behave like a body?
//
//  The interesting failures here are all invisible in a screenshot: a second
//  applyPhysique stacking the scale, a knockdown that reports zero speed so
//  the crowd never sees the slide, a backpedal that keeps the old sprint, a
//  sprint that never empties the legs, a slope that costs nothing uphill.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\character_logic.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\anim\Knockdown.cpp
//        src\anim\Skeleton.cpp /Fobuild\tobj\ /Fe:build\character_logic.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/anim/Knockdown.h"
#include "../src/game/Physique.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

// ---------------------------------------------------------------------------
static void testApplyPhysiqueIsIdempotent() {
    std::printf("[applyPhysique does not stack]\n");
    const Physique p = makePhysique(1.82f, 0.15f);
    Character c;
    c.init(Vec3(), 0.0f);
    c.applyPhysique(p);
    const float sprint = c.config.sprintSpeed;
    const float accel  = c.config.accelGround;
    c.applyPhysique(p);
    c.applyPhysique(p);
    check(std::fabs(c.config.sprintSpeed - sprint) < 1.0e-5f,
          "sprint speed after two more applies, m/s", c.config.sprintSpeed);
    check(std::fabs(c.config.accelGround - accel) < 1.0e-5f,
          "and acceleration, m/s^2", c.config.accelGround);
    check(sprint > 5.5f && sprint < 7.5f, "and it is still a person's sprint, m/s",
          sprint);
}

// ---------------------------------------------------------------------------
static void testDownKeepsPublishedVelocity() {
    std::printf("[down stops steering, not motion]\n");
    Character c;
    c.init(Vec3(1.0f, 0.0f, 2.0f), 0.0f);
    c.setGroundHeight(0.4f);
    c.setDown(true);
    c.setVelocity(Vec3(0.0f, 0.0f, 3.2f));
    const Vec3 before = c.state().pos;
    c.update(Vec3(1.0f, 0.0f, 0.0f), 2, 1.0f / 60.0f);
    check(std::fabs(c.state().pos.x - before.x) < 1.0e-5f &&
          std::fabs(c.state().pos.z - before.z) < 1.0e-5f,
          "input does not walk a downed body, metres",
          lengthXZ(c.state().pos - before));
    check(std::fabs(c.state().speed - 3.2f) < 1.0e-4f,
          "published slide speed survives the tick, m/s", c.state().speed);
    check(std::fabs(c.state().pos.y - 0.4f) < 1.0e-5f,
          "height still tracks the ground, metres", c.state().pos.y);
}

// ---------------------------------------------------------------------------
static void testAimReverseBrakes() {
    std::printf("[backpedal sheds the old sprint]\n");
    Character c;
    c.init(Vec3(), 0.0f);
    c.setAimLock(true, 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 240; ++i) c.update(Vec3(0.0f, 0.0f, 1.0f), 2, dt);
    const float forward = c.state().velocity.z;
    check(forward > 3.0f, "it reached a run, m/s", forward);

    for (int i = 0; i < 36; ++i) c.update(Vec3(0.0f, 0.0f, -1.0f), 2, dt);
    check(c.state().velocity.z < forward - 2.2f,
          "0.3 s of backpedal cuts +Z by more than 2.2 m/s",
          forward - c.state().velocity.z);
}

// ---------------------------------------------------------------------------
static void testSprintWinds() {
    std::printf("[a sprint empties the legs]\n");
    Character c;
    c.init(Vec3(), 0.0f);
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < (int)(11.0f / dt); ++i)
        c.update(Vec3(0.0f, 0.0f, 1.0f), 2, dt);
    check(c.winded(), "eleven seconds of sprinting winds the body",
          c.effort());
    check(c.gaitUsed() <= 1, "and the legs will not hold a sprint",
          (double)c.gaitUsed());
    check(c.effort() > 0.85f, "effort is near empty", c.effort());

    // Shift held for forty seconds more: never slower than a jog, and the legs
    // come back while jogging.
    float slowest = 99.0f, fastest = 0.0f;
    for (int i = 0; i < (int)(40.0f / dt); ++i) {
        c.update(Vec3(0.0f, 0.0f, 1.0f), 2, dt);
        slowest = std::min(slowest, c.state().speed);
        fastest = std::max(fastest, c.state().speed);
    }
    check(slowest > 0.97f * c.config.jogSpeed, "held on, it never gets slower than a jog, m/s", slowest);
    check(fastest > 0.80f * c.config.sprintSpeed, "and it sprints again once the breath is back, m/s", fastest);

    c.setGaitCap(0);
    c.update(Vec3(0.0f, 0.0f, 1.0f), 2, dt);
    check(c.gaitUsed() == 0, "a punch cap forces a walk even on shift",
          (double)c.gaitUsed());

    Character hurt;
    hurt.init(Vec3(), 0.0f);
    hurt.setStrain(1.0f);
    hurt.update(Vec3(0.0f, 0.0f, 1.0f), 2, dt);
    check(hurt.gaitUsed() <= 1, "a beaten body cannot sprint either",
          (double)hurt.gaitUsed());
}

// ---------------------------------------------------------------------------
static void testKnockdownPublishesSlide() {
    std::printf("[a fall reports the slide]\n");
    HumanRig rig;
    rig.build();
    Character c;
    c.init(Vec3(), 0.0f);
    Knockdown kd;
    kd.init(&rig, 7u);
    Pose pose;
    pose.init(rig.skel);

    check(kd.knock(c, Vec3(0.0f, 0.0f, 5.5f), 0.55f),
          "a bumper takes the feet", 1.0);
    check(c.down(), "the controller lets go", c.down() ? 1.0 : 0.0);
    check(c.state().speed > 1.5f, "and the body is already sliding, m/s",
          c.state().speed);

    const float dt = 1.0f / 200.0f;
    c.update(Vec3(), 1, dt);
    kd.update(dt, c, pose);
    check(c.state().speed > 1.0f, "the slide is still visible a frame later, m/s",
          c.state().speed);
}

// ---------------------------------------------------------------------------
static void testSlopeWalk() {
    std::printf("[a slope costs speed uphill]\n");
    Character up, flat;
    up.init(Vec3(), 0.0f);
    flat.init(Vec3(), 0.0f);
    up.setGroundNormal(normalize(Vec3(0.0f, 1.0f, -0.28f)));
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 200; ++i) {
        up.update(Vec3(0.0f, 0.0f, 1.0f), 1, dt);
        flat.update(Vec3(0.0f, 0.0f, 1.0f), 1, dt);
    }
    check(up.state().speed < flat.state().speed * 0.94f,
          "uphill jog is slower than the yard, m/s",
          up.state().speed / std::max(flat.state().speed, 0.01f));
    check(up.state().velocity.z > 0.80f, "but the body still climbs, m/s",
          up.state().velocity.z);
}

// ---------------------------------------------------------------------------
static void testIcySlopeSlides() {
    std::printf("[ice on a grade slides]\n");
    Character ice, dry;
    ice.init(Vec3(), 0.0f);
    dry.init(Vec3(), 0.0f);
    const Vec3 n = normalize(Vec3(0.0f, 1.0f, -0.55f));
    ice.setGroundNormal(n);
    dry.setGroundNormal(n);
    ice.setTraction(0.22f);
    dry.setTraction(1.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 240; ++i) {
        ice.update(Vec3(), 0, dt);
        dry.update(Vec3(), 0, dt);
    }
    check(ice.state().velocity.z < -0.50f,
          "ice slides downhill, m/s", ice.state().velocity.z);
    check(std::fabs(dry.state().velocity.z) < 0.15f,
          "dry shoes hold the same grade, m/s", dry.state().velocity.z);
}

static Vec3 slopeNormal(float deg, float downZ) {
    const float th = deg * DEG2RAD;
    return Vec3(0.0f, std::cos(th), downZ * std::sin(th));
}

static void testSlopeIsWork() {
    std::printf("[a slope is not a flat yard]\n");
    const float dt = 1.0f / 120.0f;
    Character flat, up, down;
    flat.init(Vec3(), 0.0f);
    up.init(Vec3(), 0.0f);
    down.init(Vec3(), 0.0f);
    up.setGroundNormal(slopeNormal(22.0f, -1.0f));   // downhill -Z, walk +Z is uphill
    down.setGroundNormal(slopeNormal(22.0f, 1.0f));  // downhill +Z

    for (int i = 0; i < 240; ++i) {
        flat.update(Vec3(0, 0, 1), 0, dt);
        up.update(Vec3(0, 0, 1), 0, dt);
        down.update(Vec3(0, 0, 1), 0, dt);
    }
    check(flat.state().speed > 1.2f, "flat walk reaches a walk, m/s",
          flat.state().speed);
    check(up.state().speed < flat.state().speed * 0.88f,
          "uphill is slower than flat, ratio",
          up.state().speed / std::max(flat.state().speed, 1e-3f));
    check(down.state().speed > flat.state().speed * 1.04f,
          "downhill is faster than flat, ratio",
          down.state().speed / std::max(flat.state().speed, 1e-3f));
}

static void testIceSlidesDryHolds() {
    std::printf("[shoes hold dry ground, ice does not]\n");
    const float dt = 1.0f / 120.0f;
    Character dry, ice;
    dry.init(Vec3(), 0.0f);
    ice.init(Vec3(), 0.0f);
    dry.setGroundNormal(slopeNormal(20.0f, 1.0f));
    ice.setGroundNormal(slopeNormal(20.0f, 1.0f));
    dry.setTraction(1.0f);
    ice.setTraction(0.20f);

    for (int i = 0; i < 180; ++i) {
        dry.update(Vec3(), 0, dt);
        ice.update(Vec3(), 0, dt);
    }
    check(dry.state().speed < 0.20f, "dry 20 deg, standing still, m/s",
          dry.state().speed);
    check(ice.state().velocity.z > 1.10f, "ice 20 deg slides downhill, m/s",
          ice.state().velocity.z);
    check(ice.slideExcess() > 1.00f, "and the feet did not ask for it, m/s",
          ice.slideExcess());
}

static void testHeadwindIsWork() {
    std::printf("[a headwind is not still air]\n");
    const float dt = 1.0f / 120.0f;
    Character calm, into, with;
    calm.init(Vec3(), 0.0f);
    into.init(Vec3(), 0.0f);
    with.init(Vec3(), 0.0f);
    into.setWind(Vec3(0.0f, 0.0f, -12.0f));   // air toward -Z: walking +Z is into it
    with.setWind(Vec3(0.0f, 0.0f, 12.0f));

    for (int i = 0; i < 240; ++i) {
        calm.update(Vec3(0, 0, 1), 0, dt);
        into.update(Vec3(0, 0, 1), 0, dt);
        with.update(Vec3(0, 0, 1), 0, dt);
    }
    check(calm.state().speed > 1.2f, "still air reaches a walk, m/s",
          calm.state().speed);
    check(into.state().speed < calm.state().speed * 0.90f,
          "into 12 m/s is slower, ratio",
          into.state().speed / std::max(calm.state().speed, 1e-3f));
    check(with.state().speed >= into.state().speed,
          "and downwind is not the hard way, m/s",
          with.state().speed - into.state().speed);
}

static void testHeadwindLean() {
    std::printf("[the body leans into a headwind]\n");
    Character c;
    c.init(Vec3(), 0.0f);
    c.setWind(Vec3(0.0f, 0.0f, -16.0f));
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 40; ++i)
        c.update(Vec3(), 0, dt);
    check(c.state().accelFwd > 0.80f, "standing, brace is forward, m/s^2",
          c.state().accelFwd);
    check(c.state().speed < 0.20f, "and dry shoes still hold, m/s",
          c.state().speed);
}

static void testHurtLegIsSlower() {
    std::printf("[a hurt leg is not a fresh walk]\n");
    Character fresh, hurt;
    fresh.init(Vec3(), 0.0f);
    hurt.init(Vec3(), 0.0f);
    hurt.setHurtScale(0.62f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 180; ++i) {
        fresh.update(Vec3(0, 0, 1), 0, dt);
        hurt.update(Vec3(0, 0, 1), 0, dt);
    }
    check(fresh.state().speed > 1.20f, "fresh reaches a walk, m/s",
          fresh.state().speed);
    check(hurt.state().speed < fresh.state().speed * 0.80f,
          "the same walk with a bad leg is slower, ratio",
          hurt.state().speed / std::max(fresh.state().speed, 1.0e-3f));
}

static void testColdCoreIsSlower() {
    std::printf("[a cold core is not a fresh walk]\n");
    Character fresh, cold;
    fresh.init(Vec3(), 0.0f);
    cold.init(Vec3(), 0.0f);
    cold.setHeatScale(0.62f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 180; ++i) {
        fresh.update(Vec3(0, 0, 1), 0, dt);
        cold.update(Vec3(0, 0, 1), 0, dt);
    }
    check(fresh.state().speed > 1.20f, "fresh reaches a walk, m/s",
          fresh.state().speed);
    check(cold.state().speed < fresh.state().speed * 0.80f,
          "the same walk with a cold core is slower, ratio",
          cold.state().speed / std::max(fresh.state().speed, 1.0e-3f));
}

static void testWetCutsGrip() {
    std::printf("[wet soles are not dry shoes]\n");
    Character dry, wet;
    dry.init(Vec3(), 0.0f);
    wet.init(Vec3(), 0.0f);
    const Vec3 n = slopeNormal(26.0f, 1.0f);
    dry.setGroundNormal(n);
    wet.setGroundNormal(n);
    dry.setTraction(1.0f);
    wet.setTraction(1.0f);
    wet.soak(1.0f);
    check(wet.traction() < 0.48f, "soaked shoes report the wet grip",
          wet.traction());
    check(dry.traction() > 0.95f, "dry shoes keep the ground they were given",
          dry.traction());
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 180; ++i) {
        wet.soak(1.0f);
        dry.update(Vec3(), 0, dt);
        wet.update(Vec3(), 0, dt);
    }
    check(dry.state().speed < 0.20f, "dry 26 deg still holds, m/s",
          dry.state().speed);
    check(wet.state().velocity.z > 0.45f, "wet 26 deg slides downhill, m/s",
          wet.state().velocity.z);
}

static void testSprintCoasts() {
    std::printf("[a sprint is not a walk with the same brake]\n");
    Character run, walk;
    run.init(Vec3(), 0.0f);
    walk.init(Vec3(), 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 240; ++i) {
        run.update(Vec3(0, 0, 1), 2, dt);
        walk.update(Vec3(0, 0, 1), 0, dt);
    }
    check(run.state().speed > 5.0f, "it reached a sprint, m/s", run.state().speed);
    check(walk.state().speed > 1.10f && walk.state().speed < 1.80f,
          "and the walk is a walk, m/s", walk.state().speed);

    for (int i = 0; i < 48; ++i) {          // 0.40 s of nothing
        run.update(Vec3(), 2, dt);
        walk.update(Vec3(), 0, dt);
    }
    check(run.state().speed > 2.55f, "0.4 s later the sprint is still going, m/s",
          run.state().speed);
    check(walk.state().speed < 0.40f, "a walk has already died, m/s",
          walk.state().speed);

    for (int i = 0; i < 120; ++i)           // another 1.0 s
        run.update(Vec3(), 2, dt);
    check(run.state().speed < 0.45f, "and the feet have the sprint by 1.4 s, m/s",
          run.state().speed);
}

static void testWalkDeparts() {
    std::printf("[a walk starts in a plant]\n");
    Character go, snap;
    go.init(Vec3(), 0.0f);
    snap.init(Vec3(), 0.0f);
    snap.config.depart = 1.0f;
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 22; ++i) {          // 0.18 s of walk
        go.update(Vec3(0, 0, 1), 0, dt);
        snap.update(Vec3(0, 0, 1), 0, dt);
    }
    check(go.state().speed < snap.state().speed * 0.86f,
          "the first metre is slower than a full shove, ratio",
          go.state().speed / std::max(snap.state().speed, 1.0e-3f));
    check(go.state().speed < 0.80f, "and it is not already a walk, m/s",
          go.state().speed);

    for (int i = 0; i < 140; ++i)
        go.update(Vec3(0, 0, 1), 0, dt);
    check(go.state().speed > 1.10f && go.state().speed < 1.80f,
          "a second later it is still a walk, m/s", go.state().speed);
}

static void testPivotBeforeTheWalk() {
    std::printf("[a 180 from stand is a pivot, not a walk]\n");
    Character c;
    c.init(Vec3(), 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 30; ++i)            // 0.25 s of reverse
        c.update(Vec3(0, 0, -1), 0, dt);
    check(std::fabs(c.state().yaw) > 0.50f, "the feet have started the heading, rad",
          std::fabs(c.state().yaw));
    check(c.state().speed < 0.50f, "and the body has not walked into it, m/s",
          c.state().speed);

    for (int i = 0; i < 144; ++i)
        c.update(Vec3(0, 0, -1), 0, dt);
    check(std::fabs(c.state().yaw) > 2.40f, "a second later the 180 is planted, rad",
          std::fabs(c.state().yaw));
    check(c.state().speed > 0.80f, "and only then is it a walk, m/s",
          c.state().speed);
}

// Until 24 December this test asked for the opposite: a sprint that turned its
// face and flew on sideways for a second, eight metres of it. On the screen that
// was a skid, so now the feet have to take the old line away. Ice still slides.
static void testCutHolds() {
    std::printf("[a cut goes where the stick goes, and only ice drifts]\n");
    const float dt = 1.0f / 120.0f;
    struct Cut { float turned = -1.0f, on = 0.0f, side = 0.0f, low = 99.0f; };
    const auto cut = [&](int gait, float deg, float grip) {
        Character c;
        c.init(Vec3(), 0.0f);
        for (int i = 0; i < 300; ++i) c.update(Vec3(0, 0, 1), gait, dt);
        c.setTraction(grip);
        const Vec3 from = c.state().pos;
        const float a = deg * DEG2RAD;
        Cut r;
        for (int i = 1; i <= 360; ++i) {
            c.update(Vec3(std::sin(a), 0, std::cos(a)), gait, dt);
            const CharacterState& s = c.state();
            const float off = std::fabs(wrapPi(a - std::atan2(s.velocity.x, s.velocity.z)));
            if (r.turned < 0.0f && s.speed > 0.5f && off < 10.0f * DEG2RAD) r.turned = (float)i * dt;
            r.on = std::max(r.on, s.pos.z - from.z);
            r.side = std::max(r.side, std::fabs(s.sideVel));
            r.low = std::min(r.low, s.speed);
        }
        return r;
    };
    const Cut jog = cut(1, 90, 1), run = cut(2, 90, 1), back = cut(2, 180, 1), left = cut(2, -90, 1), ice = cut(2, 90, 0.2f);
    check(jog.turned > 0.0f && jog.turned < 0.42f, "a jog has turned a corner after, s", jog.turned);
    check(jog.on < 0.90f, "and went on the old way for, m", jog.on);
    check(run.turned > 0.0f && run.turned < 0.55f, "a sprint has turned a corner after, s", run.turned);
    check(run.on < 2.00f, "and went on the old way for, m", run.on);
    check(run.side < 1.60f, "flying sideways at most at, m/s", run.side);
    check(run.low > 3.80f, "and is still running in the middle of it, m/s", run.low);
    check(std::fabs(left.turned - run.turned) < 0.01f, "to the left just as to the right, s", left.turned);
    check(back.turned > 0.0f && back.turned < 0.95f, "a sprint runs back after, s", back.turned);
    check(back.on < 2.40f, "and went on the old way for, m", back.on);
    check(ice.on > 2.2f * run.on && ice.side > 3.0f, "ice carries him on, m", ice.on);
}

static void testGaitDropsThroughPlants() {
    std::printf("[a sprint dies in plants, not a gear]\n");
    Character c;
    c.init(Vec3(), 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 240; ++i)
        c.update(Vec3(0, 0, 1), 2, dt);
    check(c.state().speed > 5.0f, "it reached a sprint, m/s", c.state().speed);

    for (int i = 0; i < 48; ++i)            // 0.40 s of jog
        c.update(Vec3(0, 0, 1), 1, dt);
    check(c.state().speed > 4.35f, "0.4 s later it is still a run, m/s",
          c.state().speed);

    for (int i = 0; i < 216; ++i)
        c.update(Vec3(0, 0, 1), 1, dt);
    check(c.state().speed > 2.80f && c.state().speed < 3.60f,
          "and the plants have it down to a jog, m/s",
          c.state().speed);
}

static void testLandRecovers() {
    std::printf("[a landing is not a sprint]\n");
    Character fresh, land;
    fresh.init(Vec3(), 0.0f);
    land.init(Vec3(), 0.0f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 240; ++i) {
        fresh.update(Vec3(0, 0, 1), 2, dt);
        land.update(Vec3(0, 0, 1), 2, dt);
    }
    land.absorbLand(7.0f);
    for (int i = 0; i < 30; ++i) {
        fresh.update(Vec3(0, 0, 1), 2, dt);
        land.update(Vec3(0, 0, 1), 2, dt);
    }
    check(fresh.gaitUsed() == 2, "fresh still sprints",
          (double)fresh.gaitUsed());
    check(land.gaitUsed() == 0, "the catch forces a walk",
          (double)land.gaitUsed());
    check(land.recover() > 0.55f, "the legs are still paying for it",
          land.recover());
    check(land.state().speed < fresh.state().speed - 0.70f,
          "and the leftover is already dying, m/s",
          fresh.state().speed - land.state().speed);

    for (int i = 0; i < 180; ++i)
        land.update(Vec3(0, 0, 1), 2, dt);
    check(land.recover() < 0.12f, "a second later the plants have it",
          land.recover());
}

static void testSandSinksTheFeet() {
    std::printf("[sand is not a hard crust]\n");
    Character tarmac, sand;
    tarmac.init(Vec3(), 0.0f);
    sand.init(Vec3(), 0.0f);
    tarmac.setGroundHeight(0.0f);
    sand.setGroundHeight(0.0f);
    sand.setSink(0.048f);
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 30; ++i) {
        tarmac.update(Vec3(), 0, dt);
        sand.update(Vec3(), 0, dt);
    }
    check(tarmac.state().pos.y > -0.005f, "tarmac stands on the crust, m",
          tarmac.state().pos.y);
    check(sand.state().pos.y < tarmac.state().pos.y - 0.040f,
          "sand sits in the sink, m",
          tarmac.state().pos.y - sand.state().pos.y);
    sand.setFloating(true, 0.80f);
    sand.update(Vec3(), 0, dt);
    check(sand.state().pos.y > 0.70f, "a hop ignores the dirt, m",
          sand.state().pos.y);
}

int main() {
    testApplyPhysiqueIsIdempotent();
    testDownKeepsPublishedVelocity();
    testAimReverseBrakes();
    testSprintWinds();
    testKnockdownPublishesSlide();
    testSlopeIsWork();
    testIceSlidesDryHolds();
    testSlopeWalk();
    testIcySlopeSlides();
    testHeadwindIsWork();
    testHeadwindLean();
    testHurtLegIsSlower();
    testColdCoreIsSlower();
    testWetCutsGrip();
    testSprintCoasts();
    testWalkDeparts();
    testSandSinksTheFeet();
    testPivotBeforeTheWalk();
    testCutHolds();
    testGaitDropsThroughPlants();
    testLandRecovers();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
