// =============================================================================
//  slow_frames.cpp - does a body survive a slow frame rate?
//
//  A game on a heavy street runs at 30 frames a second, or at 20 for a while.
//  The springs under every animation used to be stepped explicitly, and such a
//  step only holds while omega * dt < 0.83: the 5 Hz spring in everybody's hips
//  ran away below 38 frames a second. Nobody saw it, because the runaway starts
//  tiny - and then one npc's fist was NaN, the NaN "reached" the player (every
//  comparison with a NaN is false), and from the player it went to the camera,
//  the weather and the exposure. The session was over without a crash.
//
//  So: the springs on their own against the exact answer, a real brawl at slow
//  and uneven frame rates, and then the doors a bad value came through.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\slow_frames.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\anim\Jump.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp
//        src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp
//        src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//        src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp
//        /Fobuild\tobj\ /Fe:build\slow_frames.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <limits>
#include <vector>
#include "../src/anim/Jump.h"
#include "../src/damage/Wound.h"
#include "../src/game/Crowd.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.4g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-58s %.4g\n", what, got);
}

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
static bool finitePose(const Pose& p) {
    for (const Vec3& b : p.worldPos)
        if (!finite3(b)) return false;
    return true;
}
static float yawOf(const Quat& q) {
    const Vec3 f = rotate(q, Vec3(0, 0, 1));
    return std::atan2(f.x, f.z);
}
static bool finiteBody(const Character& c) {
    return finite3(c.state().pos) && finite3(c.state().velocity) &&
           std::isfinite(c.state().yaw);
}

static const float kNaN = std::numeric_limits<float>::quiet_NaN();
static const float kRates[] = { 10.0f, 15.0f, 20.0f, 30.0f, 36.0f, 60.0f, 144.0f };

// ---------------------------------------------------------------------------
static void testSpringsSettle() {
    std::printf("[a spring settles at any frame rate]\n");
    // Every frequency the engine asks for, from the lens to the pistol's kick.
    const float hz[] = { 1.6f, 3.6f, 5.0f, 7.5f, 9.0f };
    double worstLeft = 0.0, worstOver = 0.0, worst3 = 0.0;
    for (float fps : kRates) {
        for (float f : hz) {
            Spring1 s;
            Spring3 s3;
            float top = 0.0f;
            for (int i = 0; i < (int)(fps * 3.0f); ++i) {
                s.updateCritical(1.0f, f, 1.0f / fps);
                s3.updateCritical(Vec3(1.0f, -2.0f, 3.0f), f, 1.0f / fps);
                if (!(s.value <= top)) top = s.value;
            }
            const double left = std::fabs((double)s.value - 1.0);
            if (!(left <= worstLeft)) worstLeft = left;
            if (!(top - 1.0 <= worstOver)) worstOver = top - 1.0;
            const double left3 = length(s3.value - Vec3(1.0f, -2.0f, 3.0f));
            if (!(left3 <= worst3)) worst3 = left3;
        }
    }
    check(worstLeft < 1.0e-3, "three seconds on, how far off the target", worstLeft);
    check(worst3 < 5.0e-3, "and the same for a point in space", worst3);
    check(worstOver < 1.0e-3, "critically damped: it never overshoots", worstOver);
}

static void testSameSpringAtAnyRate() {
    std::printf("[and it is the same spring]\n");
    // A quarter of a second of a 5 Hz spring, against the formula.
    const double w = 2.0 * 3.14159265358979 * 5.0, t = 0.2;
    const double exact = 1.0 - (1.0 + w * t) * std::exp(-w * t);
    double worst = 0.0;
    for (float fps : { 10.0f, 15.0f, 20.0f, 30.0f, 60.0f, 240.0f }) {
        Spring1 s;
        for (int i = 0; i < (int)(fps * t + 0.5); ++i) s.updateCritical(1.0f, 5.0f, 1.0f / fps);
        const double off = std::fabs((double)s.value - exact);
        if (!(off <= worst)) worst = off;
    }
    check(worst < 1.0e-3, "0.2 s at 10..240 fps, worst distance from the formula", worst);

    // An angle takes the short way, across the seam at 180 degrees.
    Spring1 a;
    a.reset(3.0f);
    float least = 10.0f;
    for (int i = 0; i < 60; ++i) {
        a.updateAngle(-3.0f, 3.0f, 1.0f / 20.0f);
        least = std::min(least, std::fabs(a.value));
    }
    check(std::fabs(wrapPi(a.value + 3.0f)) < 1.0e-3f, "an angle gets there too, radians off",
          std::fabs(wrapPi(a.value + 3.0f)));
    check(least > 2.9f, "and went over the seam, not round through zero", least);
}

// ---------------------------------------------------------------------------
static void testFistsAndJump() {
    std::printf("[one body: fists and a jump, a minute at each rate]\n");
    float worstTwist = 0.0f;
    bool fine = true, spun = false;
    for (float fps : kRates) {
        HumanRig rig; rig.build();
        Character body; body.init(Vec3(), 0.0f);
        Locomotion loco; loco.init(&rig); loco.reset(body.state());
        Melee fists; fists.init(&rig, 5u);
        JumpPose jump; jump.init(&rig);
        Pose pose; pose.init(rig.skel);
        const float dt = 1.0f / fps;
        for (int i = 0; i < (int)(fps * 60.0f); ++i) {
            const float t = (float)i * dt;
            if (!fists.busy()) fists.punch(i & 1, (PunchKind)(i % 3));
            body.update(Vec3(), 1, dt);
            loco.update(body.state(), dt, pose);
            fists.update(dt, body.state(), pose);
            // The chest turns into a punch by a fraction of a radian. A runaway
            // spring has it spinning long before it stops being a number.
            const float yaw = std::fabs(yawOf(pose.worldRot[rig.chest]));
            if (yaw > worstTwist) worstTwist = yaw;
            if (!(yaw < 1.2f)) spun = true;
            if (!finitePose(pose)) fine = false;
            JumpState hop;
            hop.airborne = std::fmod(t, 1.2f) < 0.6f;
            hop.height = hop.airborne ? 0.3f : 0.0f;
            hop.vy = std::fmod(t, 1.2f) < 0.3f ? 1.5f : -1.5f;
            jump.update(hop, body.state(), dt, pose);
            if (!finitePose(pose)) fine = false;

        }
    }
    check(fine, "every bone was a number on every frame", fine ? 1.0 : 0.0);
    check(!spun, "and the chest never spun, radians at the most", worstTwist);
}

// The street of the bug report: everybody angry, the player among them.
static void testABrawl() {
    std::printf("[a brawl around the player, 40 s at each rate]\n");
    for (float fps : { 15.0f, 20.0f, 30.0f, 36.0f, 0.0f }) {
        HumanRig meshRig; meshRig.build();
        Crowd crowd;
        crowd.init(&meshRig, 24, 0xB4A71u, 7.0f);
        Character player; player.init(Vec3(), 0.0f);
        const Physique body = makePhysique(1.79f, 0.0f);
        player.applyPhysique(body);
        HumanRig rig; rig.build();
        Knockdown fall; fall.init(&rig, 1u); fall.setBody(body);
        Melee fists; fists.init(&rig, 2u);
        Locomotion loco; loco.init(&rig); loco.reset(player.state());
        Pose pose; pose.init(rig.skel);
        BodyWounds wounds; wounds.init(body);
        float health = 100.0f;

        float t = 0.0f, badAt = -1.0f;
        int hits = 0, n = 0;
        while (t < 40.0f && badAt < 0.0f) {
            // 0 means an uneven rate: mostly 25, with hitches down to 10.
            const float dt = fps > 0.0f ? 1.0f / fps : (n % 17 == 0 ? 0.1f : 0.04f);
            t += dt; ++n;
            for (int i = 0; i < crowd.count(); ++i) {
                Actor& a = crowd.actor(i);
                a.nerve = 1.0f;
                a.health = std::max(a.health, 40.0f);
                if (a.foe < 0) { a.foe = (i % 3 == 0) ? 0 : crowd.actor((i + 1) % crowd.count()).entity; a.foeTimer = 30.0f; }
            }
            health = std::max(health, 40.0f);

            player.update(Vec3(), 1, dt);
            crowd.think(dt, player.state().pos, body.radius(), fall.grounded());
            crowd.resolve(player, body.radius(), dt, &fall);
            if (fall.active()) {
                fall.update(dt, player, pose);
                if (!fall.active()) loco.reset(player.state());
            } else {
                loco.update(player.state(), dt, pose);
                fists.update(dt, player.state(), pose);
            }
            { crowd.animate(dt); crowd.touch(dt); }
            const float was = health;
            crowd.resolveFight(player, fall, fists, body, health, &wounds);
            if (health < was) ++hits;

            bool ok = finiteBody(player) && finitePose(pose) && std::isfinite(health) &&
                      std::isfinite(wounds.bloodL());
            for (int i = 0; i < crowd.count() && ok; ++i) {
                const Actor& a = crowd.actor(i);
                ok = finiteBody(a.ctrl) && finitePose(a.pose) && std::isfinite(a.health) &&
                     length(a.pose.worldPos[a.rig.pelvis] - a.pos()) < 5.0f;
            }
            if (!ok) badAt = t;
        }
        char what[96];
        if (fps > 0.0f) std::snprintf(what, sizeof what, "%.0f fps: nobody broke; second it happened", fps);
        else            std::snprintf(what, sizeof what, "uneven, 10 to 25 fps: nobody broke; second it happened");
        check(badAt < 0.0f, what, badAt);
        std::printf("        the player was hit %d times\n", hits);
    }
}

// ---------------------------------------------------------------------------
//  The doors. Whatever makes the next bad value, it must not spread.
// ---------------------------------------------------------------------------
static void testABadFistHitsNobody() {
    std::printf("[a fist that is not a number hits nobody]\n");
    HumanRig meshRig; meshRig.build();
    Crowd crowd;
    crowd.init(&meshRig, 8, 0x77u, 6.0f);

    Melee::Strike s;
    s.live = true;
    s.pos = Vec3(kNaN, kNaN, kNaN);
    s.dir = Vec3(kNaN, 0.0f, kNaN);
    s.speed = kNaN;
    s.impulse = kNaN;
    const PunchHit h = crowd.resolvePunch(-7, Vec3(), 80.0f, s);
    check(h.entity < 0, "it found nobody", (double)h.entity);
    bool ok = true;
    for (int i = 0; i < crowd.count(); ++i)
        ok = ok && std::isfinite(crowd.actor(i).health) && finiteBody(crowd.actor(i).ctrl);
    check(ok, "and everybody is as they were", ok ? 1.0 : 0.0);

    HumanRig rig; rig.build();
    Character body; body.init(Vec3(), 0.0f);
    Knockdown fall; fall.init(&rig, 3u);
    fall.hit(body, Vec3(kNaN, 0.0f, kNaN), 1.4f);
    fall.strike(body, Vec3(kNaN, 0.0f, 0.0f), 1.0f);
    fall.knock(body, Vec3(0.0f, 0.0f, kNaN), 1.0f);
    check(!fall.active(), "a shove that is not a number is no shove", fall.active() ? 1.0 : 0.0);
    check(finiteBody(body), "and the body it was meant for is fine", 1.0);
}

static void testABadArmThrowsNothing() {
    std::printf("[an arm that is not a number throws no punch]\n");
    HumanRig rig; rig.build();
    Character body; body.init(Vec3(), 0.0f);
    Locomotion loco; loco.init(&rig); loco.reset(body.state());
    Melee fists; fists.init(&rig, 5u);
    Pose pose; pose.init(rig.skel);
    const float dt = 1.0f / 60.0f;
    int live = 0;
    for (int i = 0; i < 180; ++i) {
        if (!fists.busy()) fists.punch(i & 1, PunchKind::Cross);
        body.update(Vec3(), 1, dt);
        loco.update(body.state(), dt, pose);
        pose.localRot[rig.pelvis] = Quat(kNaN, kNaN, kNaN, kNaN);
        fists.update(dt, body.state(), pose);
        if (fists.strike().live) ++live;
        fists.consumeStrike();
    }
    check(live == 0, "live strikes in three seconds of trying", (double)live);
}

static void testABadBodyDoesNotSpread() {
    std::printf("[one broken body does not break the street]\n");
    HumanRig meshRig; meshRig.build();
    Crowd crowd;
    crowd.init(&meshRig, 12, 0x99u, 4.0f);
    // Three metres apart, so that nobody has any business touching anybody.
    const auto spot = [](int i) { return Vec3((float)(i % 4) * 3.0f + 3.0f, 0.0f, (float)(i / 4) * 3.0f); };
    for (int i = 0; i < crowd.count(); ++i) crowd.actor(i).ctrl.teleport(spot(i));
    Character player; player.init(Vec3(), 0.0f);
    const float dt = 1.0f / 60.0f;
    crowd.actor(5).ctrl.teleport(Vec3(kNaN, 0.0f, kNaN));
    int broken = 0, contacts = 0;
    for (int i = 0; i < 30; ++i) {
        crowd.resolve(player, 0.32f, dt);
        contacts += crowd.contacts();
        broken = 0;
        for (int k = 0; k < crowd.count(); ++k)
            if (!finiteBody(crowd.actor(k).ctrl)) ++broken;
    }
    float moved = lengthXZ(player.state().pos);
    for (int k = 0; k < crowd.count(); ++k)
        if (k != 5) moved = std::max(moved, lengthXZ(crowd.actor(k).pos() - spot(k)));
    check(contacts == 0, "it touches nobody, contacts in half a second", (double)contacts);
    check(moved < 1.0e-3f, "and shoves nobody, metres", moved);
    check(broken == 1, "bodies broken in the end", (double)broken);
    check(finiteBody(player), "the player is not one of them", finiteBody(player) ? 1.0 : 0.0);

    // The player was the one who broke the street in the bug report: running
    // with a speed that is not a number, into everybody at once.
    std::printf("[a broken player does not break it either]\n");
    for (int what = 0; what < 2; ++what) {
        Crowd street;
        street.init(&meshRig, 12, 0x9Au, 4.0f);
        for (int i = 0; i < street.count(); ++i) street.actor(i).ctrl.teleport(spot(i));
        std::vector<Obstacle> walls(1);
        walls[0].center = Vec3(-30.0f, 2.0f, 0.0f);
        walls[0].half = Vec3(1.0f, 2.0f, 1.0f);
        street.setObstacles(&walls);
        Character hero; hero.init(what ? spot(0) + Vec3(0.2f, 0.0f, 0.0f) : Vec3(), 0.0f);
        if (!what) hero.teleport(Vec3(kNaN, 0.0f, kNaN));
        HumanRig rig; rig.build();
        Knockdown fall; fall.init(&rig, 4u);
        hero.setVelocity(Vec3(kNaN, 0.0f, kNaN));
        int hurt = 0, touched = 0;
        for (int i = 0; i < 30; ++i) {
            street.resolve(hero, 0.32f, dt, &fall);
            if (!what) touched += street.contacts();
        }
        for (int k = 0; k < street.count(); ++k)
            if (!finiteBody(street.actor(k).ctrl) || street.actor(k).fall.active()) ++hurt;
        check(hurt == 0, what ? "nor with a speed that is not one: people it broke"
                              : "stood where there is no place: people it broke", (double)hurt);
        if (!what) check(touched == 0, "and it walks into no walls, contacts", (double)touched);
    }
}

int main() {
    testSpringsSettle();
    testSameSpringAtAnyRate();
    testFistsAndJump();
    testABrawl();
    testABadFistHitsNobody();
    testABadArmThrowsNothing();
    testABadBodyDoesNotSpread();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
