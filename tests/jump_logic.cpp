// =============================================================================
//  jump_logic.cpp - does a body leave the ground and come back like a body?
//
//  The interesting failures here are all invisible in a screenshot: an apex
//  that is not v^2/2g, a hop that teleports down a drop, a second jump in the
//  air, a knockdown that is still allowed to hop, a heavy body that jumps as
//  high as a light one, a press on the way down that is eaten.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\jump_logic.cpp
//        src\game\Jumper.cpp src\game\Character.cpp src\game\Physique.cpp
//        src\anim\Jump.cpp src\anim\Skeleton.cpp
//        /Fobuild\tobj\ /Fe:build\jump_logic.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Jumper.h"
#include "../src/game/Physique.h"
#include "../src/anim/Jump.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static void tick(Jumper& j, Character& c, bool press, float dt) {
    JumpInput in;
    in.pressed = press;
    j.update(dt, c, in);
    c.update(Vec3(), 1, dt);
}

// ---------------------------------------------------------------------------
static void testApexMatchesPhysics() {
    std::printf("[apex is v^2 / 2g]\n");
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(0, 0, 0), 0.0f);
    c.setGroundHeight(0.0f);

    const float dt = 1.0f / 120.0f;
    const float want = Jumper::apexOf(j.takeoffSpeed(), j.cfg.gravity);
    tick(j, c, true, dt);

    float apex = 0.0f;
    int frames = 0;
    while (j.airborne() && frames < 240) {
        tick(j, c, false, dt);
        apex = std::max(apex, c.state().pos.y);
        ++frames;
    }
    check(std::fabs(apex - want) < 0.035f, "standing apex matches v^2/2g, m", apex);
    check(want > 0.50f && want < 0.80f, "and it is a person's hop, m", want);
    check(!j.airborne(), "the hop ends on the ground", j.airborne() ? 1.0 : 0.0);
    check(std::fabs(c.state().pos.y) < 1.0e-4f, "feet are back on the bed, m",
          c.state().pos.y);
    check(j.state().landed, "the land flag fires once", j.state().landed ? 1.0 : 0.0);
}

// ---------------------------------------------------------------------------
static void testApexSurvivesFramerate() {
    std::printf("[apex does not depend on the clock]\n");
    auto run = [](float hz) {
        Jumper j;
        Character c;
        j.init();
        c.init(Vec3(), 0.0f);
        c.setGroundHeight(0.0f);
        const float dt = 1.0f / hz;
        tick(j, c, true, dt);
        float apex = 0.0f;
        for (int i = 0; i < 400 && (j.airborne() || i < 2); ++i) {
            tick(j, c, false, dt);
            apex = std::max(apex, c.state().pos.y);
        }
        return apex;
    };
    const float a60  = run(60.0f);
    const float a120 = run(120.0f);
    check(std::fabs(a60 - a120) < 0.03f, "60 Hz and 120 Hz agree, m",
          std::fabs(a60 - a120));
}

// ---------------------------------------------------------------------------
static void testNoDoubleJump() {
    std::printf("[no second hop in the air]\n");
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(), 0.0f);
    c.setGroundHeight(0.0f);
    const float dt = 1.0f / 120.0f;
    tick(j, c, true, dt);
    // Let coyote expire and climb past the apex-ish middle.
    for (int i = 0; i < 20; ++i) tick(j, c, false, dt);
    const float vyBefore = j.state().vy;
    tick(j, c, true, dt);
    check(j.airborne(), "still in the air", j.airborne() ? 1.0 : 0.0);
    check(j.state().vy < vyBefore + 0.05f,
          "a second press does not reset vy, m/s", j.state().vy);
    check(!j.state().tookOff, "and does not count as a takeoff",
          j.state().tookOff ? 1.0 : 0.0);
}

// ---------------------------------------------------------------------------
static void testDownedCannotJump() {
    std::printf("[downed body cannot hop]\n");
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(0, 0, 0), 0.0f);
    c.setGroundHeight(0.0f);
    c.setDown(true);
    tick(j, c, true, 1.0f / 60.0f);
    check(!j.airborne(), "input does not lift a downed body",
          j.airborne() ? 1.0 : 0.0);
    check(std::fabs(c.state().pos.y) < 1.0e-5f, "height stays on the bed, m",
          c.state().pos.y);
}

// ---------------------------------------------------------------------------
static void testHeavyJumpsLower() {
    std::printf("[mass is the takeoff]\n");
    const Physique light = makePhysique(1.58f, -0.8f);
    const Physique heavy = makePhysique(1.92f,  1.2f);

    auto apexOf = [](const Physique& p) {
        Jumper j;
        Character c;
        j.init();
        j.setBody(p);
        c.init(Vec3(), 0.0f);
        c.applyPhysique(p);
        c.setGroundHeight(0.0f);
        const float dt = 1.0f / 120.0f;
        tick(j, c, true, dt);
        float apex = 0.0f;
        for (int i = 0; i < 300 && (j.airborne() || i < 2); ++i) {
            tick(j, c, false, dt);
            apex = std::max(apex, c.state().pos.y);
        }
        return apex;
    };
    const float aL = apexOf(light);
    const float aH = apexOf(heavy);
    check(aL > aH + 0.04f, "a light body jumps higher, m", aL - aH);
    check(light.strengthPerKg() > heavy.strengthPerKg(),
          "because strength-per-kilo said so",
          light.strengthPerKg() / heavy.strengthPerKg());
}

// ---------------------------------------------------------------------------
static void testDropIsAFall() {
    std::printf("[walking off a drop is a fall]\n");
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(0, 0, 0), 0.0f);
    c.setGroundHeight(0.0f);
    const float dt = 1.0f / 120.0f;
    tick(j, c, false, dt);

    c.setGroundHeight(-1.60f);
    tick(j, c, false, dt);
    check(j.airborne(), "the body is falling, not snapped", j.airborne() ? 1.0 : 0.0);
    check(j.state().falling, "and it is a fall, not a hop",
          j.state().falling ? 1.0 : 0.0);
    check(j.state().vy < 0.05f, "takeoff was zero, m/s", j.state().vy);

    int frames = 0;
    while (j.airborne() && frames < 400) {
        tick(j, c, false, dt);
        ++frames;
    }
    const float want = std::sqrt(2.0f * j.cfg.gravity * 1.60f);
    check(j.state().landed, "it lands", j.state().landed ? 1.0 : 0.0);
    check(std::fabs(-j.state().landVy - want) < 0.45f,
          "impact is sqrt(2gh), m/s", -j.state().landVy);
    check(std::fabs(c.state().pos.y + 1.60f) < 1.0e-3f,
          "and the feet meet the new bed, m", c.state().pos.y);
}

// ---------------------------------------------------------------------------
static void testCoyoteAndBuffer() {
    std::printf("[coyote and the buffer]\n");
    {
        Jumper j;
        Character c;
        j.init();
        c.init(Vec3(), 0.0f);
        c.setGroundHeight(0.0f);
        const float dt = 1.0f / 120.0f;
        tick(j, c, false, dt);
        c.setGroundHeight(-0.80f);
        tick(j, c, false, dt);
        check(j.state().falling, "off the ledge", j.state().falling ? 1.0 : 0.0);
        tick(j, c, true, dt);
        check(j.state().tookOff || j.state().vy > 2.0f,
              "a tap inside coyote is still a jump, m/s", j.state().vy);
        check(!j.state().falling, "so it is no longer a fall",
              j.state().falling ? 1.0 : 0.0);
    }
    {
        Jumper j;
        Character c;
        j.init();
        c.init(Vec3(), 0.0f);
        c.setGroundHeight(0.0f);
        const float dt = 1.0f / 120.0f;
        tick(j, c, true, dt);
        bool sawSecond = false;
        // Hold the buffer on the way down: the last air frames get a press,
        // and the landing frame should eat it as a new takeoff.
        for (int i = 0; i < 200; ++i) {
            const bool goingDown = j.airborne() && j.state().vy < 0.0f;
            tick(j, c, goingDown, dt);
            if (j.state().tookOff && i > 4) { sawSecond = true; break; }
        }
        check(sawSecond, "a press on the way down fires on landing",
              sawSecond ? 1.0 : 0.0);
        check(j.airborne(), "and the body is in the air again",
              j.airborne() ? 1.0 : 0.0);
    }
}

// ---------------------------------------------------------------------------
static void testCancelLetsGo() {
    std::printf("[cancel drops the hop]\n");
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(), 0.0f);
    c.setGroundHeight(0.0f);
    tick(j, c, true, 1.0f / 60.0f);
    check(j.airborne(), "left the ground", j.airborne() ? 1.0 : 0.0);
    j.cancel(&c);
    c.update(Vec3(), 1, 1.0f / 60.0f);
    check(!j.airborne(), "cancel clears airborne", j.airborne() ? 1.0 : 0.0);
    check(std::fabs(c.state().pos.y) < 1.0e-4f,
          "and floating is released so the bed wins, m", c.state().pos.y);
}

// ---------------------------------------------------------------------------
static void testPoseTucks() {
    std::printf("[airborne pose tucks the knees]\n");
    HumanRig rig;
    rig.build();
    Pose pose;
    pose.init(rig.skel);
    JumpPose jp;
    jp.init(&rig);

    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(0, 0, 0), 0.0f);
    c.setGroundHeight(0.0f);
    const float dt = 1.0f / 60.0f;
    // The pose is asked for on every frame of the hop, as the game does: the
    // tuck is a spring, and one frame of it from rest is hardly a bend.
    for (int i = 0; i < 9; ++i) {
        tick(j, c, i == 0, dt);
        jp.update(j.state(), c.state(), dt, pose);
    }

    bool finite = true;
    for (int i = 0; i < rig.skel.count(); ++i)
        finite = finite && finite3(pose.worldPos[i]);
    check(finite, "every bone is a number", finite ? 1.0 : 0.0);

    const Vec3 hip = pose.worldPos[rig.thigh[0]];
    const Vec3 ankle = pose.worldPos[rig.foot[0]];
    const float reach = length(ankle - hip);
    check(reach < rig.legReach * 0.92f, "the knee is bent, metres of reach", reach);
    check(ankle.y > c.state().pos.y - 0.02f, "the foot is not under the bed, m",
          ankle.y);
    check(pose.worldPos[rig.head].y > pose.worldPos[rig.pelvis].y,
          "the head is still above the hips, m",
          pose.worldPos[rig.head].y - pose.worldPos[rig.pelvis].y);
}

// Height = -0.55 z: downhill is +Z. Legs push along the normal, so a hop
// on this plane is shorter and already travelling downhill.
static void testSlopeTakeoff() {
    std::printf("[legs push the slope, not the sky]\n");
    const Vec3 n = normalize(Vec3(0.0f, 1.0f, 0.55f));
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(), 0.0f);
    c.setGroundHeight(0.0f);
    c.setGroundNormal(n);

    const float dt = 1.0f / 120.0f;
    const float flatApex = Jumper::apexOf(j.takeoffSpeed(), j.cfg.gravity);
    tick(j, c, true, dt);
    check(c.state().velocity.z > 0.55f,
          "takeoff leftover is downhill, m/s", c.state().velocity.z);
    check(j.state().vy < j.takeoffSpeed() * 0.97f,
          "and the vertical is only the normal share, m/s", j.state().vy);

    float apex = 0.0f;
    for (int i = 0; i < 300 && (j.airborne() || i < 2); ++i) {
        tick(j, c, false, dt);
        apex = std::max(apex, c.state().pos.y);
    }
    const float want = Jumper::apexOf(j.takeoffSpeed() * n.y, j.cfg.gravity);
    check(apex < flatApex - 0.03f, "the hop is shorter than on the flat, m",
          flatApex - apex);
    check(std::fabs(apex - want) < 0.06f, "apex is (v n.y)^2 / 2g, m", apex);
}

static void testSlopeLanding() {
    std::printf("[a drop onto a slope starts a slide]\n");
    const Vec3 n = normalize(Vec3(0.0f, 1.0f, 0.55f));
    Jumper j;
    Character c;
    j.init();
    c.init(Vec3(0, 0, 0), 0.0f);
    c.setGroundHeight(0.0f);
    c.setGroundNormal(n);
    const float dt = 1.0f / 120.0f;
    tick(j, c, false, dt);

    c.setGroundHeight(-1.60f);
    tick(j, c, false, dt);
    int frames = 0;
    while (j.airborne() && frames < 400) {
        tick(j, c, false, dt);
        ++frames;
    }
    check(j.state().landed, "it lands", j.state().landed ? 1.0 : 0.0);
    check(c.state().velocity.z > 1.10f,
          "the normal kill leaves downhill speed, m/s", c.state().velocity.z);
    const float want = std::sqrt(2.0f * j.cfg.gravity * 1.60f);
    check(-j.state().landVy > want * 0.70f && -j.state().landVy < want + 0.2f,
          "impact is the speed into the plane, m/s", -j.state().landVy);
}

static void testLandingAbsorb() {
    std::printf("[the feet have to catch the hop]\n");
    Jumper j;
    j.init();
    const float dry = j.absorbSpeed(1.0f, 0.0f, 0.0f);
    const float ice = j.absorbSpeed(0.22f, 0.0f, 0.0f);
    const float limp = j.absorbSpeed(1.0f, 0.80f, 0.0f);
    const float run = j.absorbSpeed(1.0f, 0.0f, 5.50f);
    check(dry > 4.0f && dry < 5.0f, "dry stand still holds a hop, m/s", dry);
    check(ice < dry * 0.75f, "ice holds less, ratio", ice / dry);
    check(limp < dry * 0.80f, "a bad leg holds less, ratio", limp / dry);
    check(run < dry, "and leftover run speed spends the catch, m/s",
          dry - run);
    check(j.takeoffSpeed() < dry, "a standing takeoff is under dry catch, m/s",
          j.takeoffSpeed());
    const float drop16 = std::sqrt(2.0f * j.cfg.gravity * 1.60f);
    check(drop16 > dry, "a 1.6 m drop is not, m/s", drop16);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testApexMatchesPhysics();
    testApexSurvivesFramerate();
    testNoDoubleJump();
    testDownedCannotJump();
    testHeavyJumpsLower();
    testDropIsAFall();
    testCoyoteAndBuffer();
    testCancelLetsGo();
    testPoseTucks();
    testSlopeTakeoff();
    testSlopeLanding();
    testLandingAbsorb();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
