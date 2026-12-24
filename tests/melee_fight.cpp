// =============================================================================
//  melee_fight.cpp - can these people actually hit each other?
//
//  A punch is the one thing in this engine where "looks fine" and "is right"
//  come apart hardest: the arm animation can be perfectly convincing while the
//  fist never arrives anywhere, or arrives with the momentum of a bus. So the
//  measurements here are all about the knuckles as a physical object - where
//  they get to, how fast, how much they carry, and what that does to a body of
//  a given weight.
//
//  The one worth reading twice is the last pair. A punch does NOT knock a
//  healthy person over: the impulse is nowhere near enough, and any engine
//  where it does is lying to you. What puts somebody down is that being hurt
//  takes away the recovery step, so the same punch that rocked them when they
//  were fresh wins the balance race when they are not.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\melee_fight.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\game\Crowd.cpp src\touch\Brush.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\game\CarContact.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//        src\body\BodyTypes.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp
//        /Fobuild\tobj\ /Fe:build\melee_fight.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/game/Crowd.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}

// One person who can stand there and throw punches.
struct Fighter {
    Physique   phys;
    HumanRig   rig;
    Character  ctrl;
    Locomotion loco;
    Knockdown  fall;
    Melee      fists;
    Pose       pose;
    float      health = 100.0f;

    void init(float height, float build, const Vec3& at, float yaw, uint32_t seed = 3u) {
        phys = makePhysique(height, build);
        rig.build(phys.height);
        ctrl.init(at, yaw);
        ctrl.applyPhysique(phys);
        loco.init(&rig);
        loco.reset(ctrl.state());
        fall.init(&rig, seed);
        fall.setBody(phys);
        fists.init(&rig, seed + 11u);
        fists.setBody(phys);
        pose.init(rig.skel);
    }
    void step(float dt) {
        if (fall.active()) {
            fists.reset();
            ctrl.update(Vec3(), 1, dt);
            fall.update(dt, ctrl, pose);
            if (!fall.active()) loco.reset(ctrl.state());
        } else {
            ctrl.update(Vec3(), 1, dt);
            loco.update(ctrl.state(), dt, pose);
            fists.update(dt, ctrl.state(), pose);
        }
    }
    Vec3 fist(int hand) const { return pose.worldPos[rig.handEnd[hand]]; }
};

// Throws one punch and reports the best strike it produced.
struct Swing {
    float impulse = 0.0f;
    float speed = 0.0f;
    float height = 0.0f;
    float reach = 0.0f;      // furthest the knuckles got from the body centre
    float duration = 0.0f;   // from the call to the arm being home again
    float lowest = 1.0e9f;   // lowest the fist ever went
};

static Swing throwOne(Fighter& f, PunchKind kind, float dt) {
    for (int i = 0; i < 60; ++i) f.step(dt);       // settle the idle pose
    f.fists.punch(1, kind);

    Swing s;
    float t = 0.0f;
    while (t < 2.0f) {
        f.step(dt);
        t += dt;
        const Melee::Strike& st = f.fists.strike();
        if (st.live && st.impulse > s.impulse) {
            s.impulse = st.impulse;
            s.speed = st.speed;
            s.height = st.height;
        }
        const Vec3 fist = f.fist(1);
        s.reach = std::max(s.reach, lengthXZ(fist - f.ctrl.state().pos));
        s.lowest = std::min(s.lowest, fist.y);
        if (!f.fists.busy()) break;
    }
    s.duration = t;
    return s;
}

// ---------------------------------------------------------------------------
static void testAPunchGoesOutAndComesBack() {
    std::printf("[a punch is an arm going somewhere]\n");
    Fighter f;
    f.init(1.79f, 0.0f, Vec3(), 0.0f);
    const Swing s = throwOne(f, PunchKind::Cross, 1.0f / 200.0f);

    checkRange(s.reach, f.phys.armLength() * 0.80, f.phys.armLength() * 1.35,
               "knuckles get out to about an arm, metres");
    checkRange(s.speed, 3.5, 14.0, "and they are moving when they get there, m/s");
    checkRange(s.height, 1.20, 1.75, "at about chest and head height, metres");
    checkRange(s.duration, 0.15, 0.85, "the whole punch takes, seconds");
    check(s.lowest > 0.55f, "the fist never goes anywhere near the ground, metres",
          s.lowest);
    check(!f.fists.busy(), "and the arm is home again", f.fists.busy() ? 1.0 : 0.0);
}

static void testTheThreePunches() {
    std::printf("[three punches, three trades]\n");
    Fighter f;
    f.init(1.79f, 0.0f, Vec3(), 0.0f);
    const float dt = 1.0f / 200.0f;

    const Swing jab   = throwOne(f, PunchKind::Jab, dt);
    f.fists.reset();
    const Swing cross = throwOne(f, PunchKind::Cross, dt);
    f.fists.reset();
    const Swing hook  = throwOne(f, PunchKind::Hook, dt);

    std::printf("        jab %.0f Ns %.1f m/s | cross %.0f Ns %.1f m/s | hook %.0f Ns %.1f m/s\n",
                jab.impulse, jab.speed, cross.impulse, cross.speed, hook.impulse, hook.speed);

    // A jab is the fastest fist and the lightest punch; a hook is the reverse.
    // Nothing declares this - it comes out of how much of the body is behind
    // each one and how much of the body each one has to turn.
    check(jab.speed > hook.speed, "the jab is the faster fist, m/s", jab.speed);
    check(hook.impulse > cross.impulse, "the hook carries the most, Ns", hook.impulse);
    check(cross.impulse > jab.impulse, "and the cross more than the jab, Ns",
          cross.impulse);
    check(hook.reach < cross.reach, "the hook is the shorter punch, metres",
          cross.reach - hook.reach);

    // A punch is tens of newton-seconds. A car is thousands. If these numbers
    // drift into each other the whole model has come loose.
    checkRange(hook.impulse, 25.0, 110.0, "a hook, in newton seconds");
}

static void testBodySizeChangesThePunch() {
    std::printf("[who is throwing it matters]\n");
    const float dt = 1.0f / 200.0f;

    Fighter small, big;
    small.init(1.58f, -0.3f, Vec3(), 0.0f);
    big.init(1.95f, 0.8f, Vec3(), 0.0f);

    const Swing a = throwOne(small, PunchKind::Cross, dt);
    const Swing b = throwOne(big, PunchKind::Cross, dt);
    std::printf("        %.0f kg: %.0f Ns, %.2f m reach | %.0f kg: %.0f Ns, %.2f m reach\n",
                small.phys.mass, a.impulse, a.reach, big.phys.mass, b.impulse, b.reach);

    check(b.reach > a.reach * 1.12f, "the big one can hit from further away, ratio",
          b.reach / a.reach);
    check(b.impulse > a.impulse * 1.25f, "and hits harder when they do, ratio",
          b.impulse / a.impulse);
    check(b.speed < a.speed, "but the fist itself is slower, m/s", b.speed);
}

static void testFrameRate() {
    std::printf("[the same punch at 30 fps and at 240]\n");
    Swing s[2];
    const float rates[2] = { 1.0f / 30.0f, 1.0f / 240.0f };
    for (int i = 0; i < 2; ++i) {
        Fighter f;
        f.init(1.79f, 0.0f, Vec3(), 0.0f);
        s[i] = throwOne(f, PunchKind::Cross, rates[i]);
    }
    const float ratio = s[0].impulse / std::max(s[1].impulse, 1.0f);
    checkRange(ratio, 0.70, 1.30, "impulse at 30 fps over impulse at 240");
    check(std::fabs(s[0].duration - s[1].duration) < 0.12f,
          "and it takes the same time, seconds apart",
          std::fabs(s[0].duration - s[1].duration));
}

// ---------------------------------------------------------------------------
//  Landing one. Everything below goes through the crowd, because that is where
//  a fist meets a body.
// ---------------------------------------------------------------------------
struct Ring {
    Crowd crowd;
    HumanRig meshRig;
    void init(int n, uint32_t seed) {
        meshRig.build();
        crowd.init(&meshRig, n, seed, 20.0f);
    }
};

// The strike is swept against the body as it stands, so it has to stand first.
static void stand(Actor& v) {
    v.loco.reset(v.ctrl.state());       // the feet are still where they were spawned
    v.ctrl.setAimLock(true, 0.0f);
    for (int i = 0; i < 60; ++i) {
        v.ctrl.update(Vec3(), 1, 1.0f / 120.0f);
        v.loco.update(v.ctrl.state(), 1.0f / 120.0f, v.pose);
        v.fists.update(1.0f / 120.0f, v.ctrl.state(), v.pose);
    }
}

// Puts the striker's fist onto a victim by hand: builds a strike the way the
// melee layer would and hands it to the crowd. `at` is where the fist would be
// if nothing stopped it, 30 cm on from where it was a frame ago.
static Melee::Strike madeUpStrike(const Vec3& at, const Vec3& dir, float impulse) {
    Melee::Strike s;
    s.live = true;
    s.hand = 1;
    s.kind = PunchKind::Hook;
    s.pos = at;
    s.from = at - dir * 0.30f;
    s.dir = dir;
    s.speed = 7.0f;
    s.impulse = impulse;
    s.height = at.y;
    return s;
}

static void testAPunchLands() {
    std::printf("[a punch that connects]\n");
    Ring r;
    r.init(1, 0x5150u);
    Actor& v = r.crowd.actor(0);
    v.ctrl.teleport(Vec3(0, 0, 0));
    v.health = 100.0f;
    stand(v);

    const Vec3 at(0.0f, v.phys.height * 0.80f, 0.06f);
    const PunchHit h = r.crowd.resolvePunch(0, Vec3(0, 0, 1.0f), 80.0f,
                                            madeUpStrike(at, Vec3(0, 0, -1), 70.0f));
    std::printf("        %.2f m, %.0f kg, took %.0f damage\n",
                v.phys.height, v.phys.mass, h.damage);
    check(h.entity == v.entity, "it found the body", (double)h.entity);
    checkRange(h.damage, 20.0, 80.0, "and it hurt, out of a hundred");
    check(v.health < 80.0f, "the victim is down on health", v.health);
    check(!h.guarded, "nobody had their hands up", h.guarded ? 1.0 : 0.0);

    // A punch that missed the body entirely finds nobody.
    const PunchHit miss = r.crowd.resolvePunch(0, Vec3(0, 0, 4.0f),
                                               80.0f,
                                               madeUpStrike(Vec3(3.0f, 1.4f, 0.0f),
                                                            Vec3(-1, 0, 0), 70.0f));
    check(miss.entity < 0, "and a punch into thin air hits nothing",
          (double)miss.entity);
}

static void testGuard() {
    std::printf("[hands up]\n");
    Ring r;
    r.init(1, 0x6161u);
    Actor& v = r.crowd.actor(0);
    v.ctrl.teleport(Vec3(0, 0, 0));
    v.health = 100.0f;

    // Facing the punch, with the guard fully up.
    v.fists.setGuard(true);
    stand(v);
    check(v.fists.guarding(), "the guard is up", v.fists.guarding() ? 1.0 : 0.0);

    // At the hand that is up: what is not on an arm is not a block.
    const Vec3 at = v.pose.worldPos[(size_t)v.rig.hand[1]] - Vec3(0, 0, 0.02f);
    const PunchHit h = r.crowd.resolvePunch(0, Vec3(0, 0, 1.0f), 80.0f,
                                            madeUpStrike(at, Vec3(0, 0, -1), 90.0f));
    check(h.guarded, "the punch was blocked", h.guarded ? 1.0 : 0.0);
    check(h.damage < 30.0f, "most of it did not get through, damage", h.damage);
    check(!h.knockedDown && !h.staggered, "and it did not take the feet",
          h.knockedDown ? 1.0 : 0.0);
    check(!v.fall.active(), "still standing", v.fall.active() ? 1.0 : 0.0);
}

static void testWhatAPunchCanAndCannotDo() {
    std::printf("[one punch does not put a healthy person on the floor]\n");
    Ring r;
    r.init(1, 0x7070u);
    Actor& v = r.crowd.actor(0);
    v.ctrl.teleport(Vec3(0, 0, 0));
    v.health = 100.0f;
    v.fall.cfg.stepSpeed = v.baseStepSpeed;
    stand(v);

    const Vec3 at(0.0f, v.phys.height * 0.86f, 0.06f);
    const PunchHit h = r.crowd.resolvePunch(0, Vec3(0, 0, 1.0f), 85.0f,
                                            madeUpStrike(at, Vec3(0, 0, -1), 85.0f));
    check(!h.knockedDown, "a fresh body stays up", h.knockedDown ? 1.0 : 0.0);
    check(h.staggered, "but it is not nothing: they stagger",
          h.staggered ? 1.0 : 0.0);
    check(v.fall.staggering(), "and the solver knows it", v.fall.staggering() ? 1.0 : 0.0);

    // The feet win the race and the body walks away from it.
    float t = 0.0f;
    const float dt = 1.0f / 200.0f;
    const Vec3 before = v.pos();
    while (t < 4.0f && v.fall.active()) {
        v.ctrl.update(Vec3(), 1, dt);
        v.fall.update(dt, v.ctrl, v.pose);
        t += dt;
    }
    check(!v.fall.grounded(), "they got their feet back under them",
          v.fall.grounded() ? 1.0 : 0.0);
    checkRange(t, 0.15, 3.0, "it took, seconds");
    checkRange(lengthXZ(v.pos() - before), 0.10, 1.90,
               "and it carried them, metres");

    std::printf("[the same punch on somebody who has nothing left]\n");
    Ring r2;
    r2.init(1, 0x7070u);
    Actor& w = r2.crowd.actor(0);
    w.ctrl.teleport(Vec3(0, 0, 0));
    // Beaten down: what that costs is the recovery step, which is exactly what
    // the balance race is won with.
    w.health = 6.0f;
    w.fall.cfg.stepSpeed = w.baseStepSpeed * (0.40f + 0.60f * saturate(w.health * 0.01f));

    stand(w);
    const Vec3 at2(0.0f, w.phys.height * 0.86f, 0.06f);
    const PunchHit h2 = r2.crowd.resolvePunch(0, Vec3(0, 0, 1.0f), 85.0f,
                                              madeUpStrike(at2, Vec3(0, 0, -1), 85.0f));
    check(h2.knockedDown, "this one goes down", h2.knockedDown ? 1.0 : 0.0);
}

static int testTwoPeopleHaveAFight(uint32_t seed) {
    std::printf("[two of them, left to it]\n");
    Ring r;
    r.init(2, seed);
    Actor& a = r.crowd.actor(0);
    Actor& b = r.crowd.actor(1);
    a.ctrl.teleport(Vec3(-0.6f, 0, 0));
    b.ctrl.teleport(Vec3(0.6f, 0, 0));
    a.nerve = 1.0f;
    b.nerve = 1.0f;
    a.foe = b.entity;
    b.foe = a.entity;
    a.foeTimer = b.foeTimer = 60.0f;

    Character player;
    player.init(Vec3(0, 0, 40.0f), 0.0f);
    player.applyPhysique(makePhysique(1.79f, 0.0f));
    Knockdown playerFall;
    HumanRig playerRig; playerRig.build();
    playerFall.init(&playerRig, 1u);
    Melee playerFists; playerFists.init(&playerRig, 2u);
    float playerHealth = 100.0f;

    const float dt = 1.0f / 120.0f;
    int punchesLanded = 0;
    int everDown = 0;
    float lowestHealth = 100.0f;
    for (int i = 0; i < 120 * 25; ++i) {
        r.crowd.think(dt, player.state().pos, 0.32f);
        r.crowd.resolve(player, 0.32f, dt);
        { r.crowd.animate(dt); r.crowd.touch(dt); }

        const float hpA = a.health, hpB = b.health;
        r.crowd.resolveFight(player, playerFall, playerFists,
                             makePhysique(1.79f, 0.0f), playerHealth);
        if (a.health < hpA - 0.01f || b.health < hpB - 0.01f) ++punchesLanded;
        if (a.fall.grounded() || b.fall.grounded()) ++everDown;
        lowestHealth = std::min(lowestHealth, std::min(a.health, b.health));
    }

    std::printf("        %d punches landed, %.0f health at the worst, %d frames on the floor\n",
                punchesLanded, lowestHealth, everDown);
    check(playerHealth > 99.9f, "the bystander was left out of it", playerHealth);
    check(lengthXZ(a.pos()) < 25.0f && lengthXZ(b.pos()) < 25.0f,
          "and nobody ended up in orbit, metres from the middle",
          std::max(lengthXZ(a.pos()), lengthXZ(b.pos())));
    check(lowestHealth < 60.0f, "and it told, lowest health", lowestHealth);
    return punchesLanded;
}

static void testACrowdStaysSane() {
    std::printf("[sixteen of them, twenty seconds, nobody explodes]\n");
    Ring r;
    r.init(16, 0xC0FFEEu);

    Character player;
    player.init(Vec3(0, 0, 0), 0.0f);
    player.applyPhysique(makePhysique(1.79f, 0.0f));
    Knockdown playerFall;
    HumanRig playerRig; playerRig.build();
    playerFall.init(&playerRig, 1u);
    Melee playerFists; playerFists.init(&playerRig, 2u);
    const Physique playerBody = makePhysique(1.79f, 0.0f);
    float playerHealth = 100.0f;

    const float dt = 1.0f / 60.0f;
    bool sane = true;
    float deepest = 0.0f;
    for (int i = 0; i < 60 * 20; ++i) {
        r.crowd.think(dt, player.state().pos, playerBody.radius());
        r.crowd.resolve(player, playerBody.radius(), dt);
        { r.crowd.animate(dt); r.crowd.touch(dt); }
        r.crowd.resolveFight(player, playerFall, playerFists, playerBody, playerHealth);

        for (int k = 0; k < r.crowd.count(); ++k) {
            const Actor& a = r.crowd.actor(k);
            const Vec3 p = a.pos();
            if (!std::isfinite(p.x) || !std::isfinite(p.z)) { sane = false; break; }
            if (lengthXZ(p) > 60.0f) { sane = false; break; }
            for (int bIdx = 0; bIdx < a.rig.skel.count(); ++bIdx)
                deepest = std::min(deepest, a.pose.worldPos[bIdx].y);
        }
        if (!sane) break;
    }
    check(sane, "everybody is still a person in a place", sane ? 1.0 : 0.0);
    check(deepest > -0.10f, "and nothing sank through the pavement, metres", deepest);
    std::printf("        %d fighting, %d staggering, %d down at the end\n",
                r.crowd.fighting(), r.crowd.staggering(), r.crowd.down());
}

static void testAimElevation() {
    std::printf("[looking up and down actually aims the fist]\n");
    const float dt = 1.0f / 200.0f;
    float hi = 0.0f, lo = 0.0f;
    for (int pass = 0; pass < 2; ++pass) {
        Fighter f;
        f.init(1.79f, 0.0f, Vec3(), 0.0f);
        for (int i = 0; i < 60; ++i) f.step(dt);
        const Vec3 dir = (pass == 0) ? normalize(Vec3(0.0f, 0.45f, 1.0f))
                                     : normalize(Vec3(0.0f, -0.45f, 1.0f));
        f.fists.setTarget(true, dir);
        f.fists.punch(1, PunchKind::Cross);
        float atHit = 0.0f;
        float best = 0.0f;
        float t = 0.0f;
        while (t < 2.0f && (f.fists.busy() || t < 0.05f)) {
            f.step(dt);
            t += dt;
            const Melee::Strike& st = f.fists.strike();
            if (st.live && st.impulse > best) {
                best = st.impulse;
                atHit = st.height;
            }
        }
        if (pass == 0) hi = atHit;
        else           lo = atHit;
    }
    std::printf("        look-up hit %.2f m | look-down hit %.2f m\n", hi, lo);
    check(hi > lo + 0.08f, "looking up puts the knuckles higher, metres", hi - lo);
}

static void testStrainSlowsThePunch() {
    std::printf("[a spent body hits softer and later]\n");
    const float dt = 1.0f / 200.0f;
    Fighter fresh, spent;
    fresh.init(1.79f, 0.0f, Vec3(), 0.0f);
    spent.init(1.79f, 0.0f, Vec3(), 0.0f);
    spent.fists.setStrain(1.0f);
    const Swing a = throwOne(fresh, PunchKind::Cross, dt);
    const Swing b = throwOne(spent, PunchKind::Cross, dt);
    std::printf("        fresh %.0f Ns %.1f m/s | spent %.0f Ns %.1f m/s\n",
                a.impulse, a.speed, b.impulse, b.speed);
    check(b.speed < a.speed * 0.92f, "strain slows the fist, m/s", b.speed / a.speed);
    check(b.impulse < a.impulse * 0.92f, "and it lands softer, Ns", b.impulse / a.impulse);
}

static void testALandedPunchBuysTheNext() {
    std::printf("[a landed punch buys the next one]\n");
    const float dt = 1.0f / 200.0f;
    Fighter f;
    f.init(1.79f, 0.0f, Vec3(), 0.0f);
    for (int i = 0; i < 60; ++i) f.step(dt);

    f.fists.punch(1, PunchKind::Jab);
    bool landed = false;
    float t = 0.0f;
    while (t < 2.0f) {
        f.step(dt);
        t += dt;
        if (f.fists.strike().live) {
            f.fists.consumeStrike();
            landed = true;
        }
        if (!f.fists.busy()) break;
    }
    check(landed, "the first jab produced a live strike", landed ? 1.0 : 0.0);
    check(f.fists.chain() > 0.15f, "and the pocket is still warm", f.fists.chain());

    // Next punch, no idle settle: that would spend the chain.
    const float chain = f.fists.chain();
    check(f.fists.punch(0, PunchKind::Jab), "the other hand can go now", 1.0);
    (void)chain;
}

int main() {
    testAPunchGoesOutAndComesBack();
    testTheThreePunches();
    testBodySizeChangesThePunch();
    testFrameRate();
    testAimElevation();
    testStrainSlowsThePunch();
    testALandedPunchBuysTheNext();
    testAPunchLands();
    testGuard();
    testWhatAPunchCanAndCannotDo();
    // One bout is luck: the same people land 2 or 20. Eight of them say something.
    int landed = 0;
    for (uint32_t s = 1; s <= 8; ++s) landed += testTwoPeopleHaveAFight(s * 7919u);
    check(landed > 8 * 6, "they actually hit each other, in eight bouts", (double)landed);
    testACrowdStaysSane();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
