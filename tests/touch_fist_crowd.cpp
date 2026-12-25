// =============================================================================
//  touch_fist_crowd.cpp - the fists inside the crowd, once docs/touch/fist.md,
//  "Wiring", is applied (it does not compile before that; until then
//  `node tests/touch_fist_tree.js --wire` makes a tree where it does).
//  Every point of health lost to a fist is checked against the skin, for the
//  player as well as for the people, and forty people with ten fights are timed.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\touch_fist_crowd.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\game\Crowd.cpp src\touch\Brush.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\game\CarContact.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//        src\body\BodyTypes.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp
//        /Fobuild\tobj\ /Fe:build\touch_fist_crowd.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cstdio>
#include "../src/game/Crowd.h"

using namespace pm;

static int g_fail = 0;
static void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-58s %9.4f   [%g .. %g]\n", ok ? "ok  " : "FAIL", what, v, lo, hi);
    if (!ok) ++g_fail;
}

struct Street {
    Crowd crowd;
    HumanRig mesh, rig;
    Physique body = makePhysique(1.79f, 0.0f);
    Character me;
    Knockdown fall;
    Locomotion loco;
    Melee fists;
    FistState aim;
    Pose pose;
    float health = 100.0f;

    Street(int n, uint32_t seed) {
        mesh.build(); rig.build();
        crowd.init(&mesh, n, seed, 20.0f);
        me.init(Vec3(0, 0, 0), 0.0f); me.applyPhysique(body);
        fall.init(&rig, 1u); fall.setBody(body);
        pose.init(rig.skel);
        loco.init(&rig); loco.reset(me.state());
        fists.init(&rig, 2u); fists.setBody(body); fists.cfg.clench = true;
    }
    void put(int i, const Vec3& at) {
        Actor& a = crowd.actor(i);
        a.ctrl.teleport(at);
        a.loco.reset(a.ctrl.state());
    }
    // One frame in the order main has it.
    void step(float dt, bool guard, bool punch, bool heavy, const Vec3& look) {
        CrowdPlayer p;
        p.rig = &rig; p.phys = &body; p.pose = &pose; p.fists = &fists; p.aim = &aim;
        p.yaw = me.state().yaw; p.hands = !fall.active();
        crowd.setPlayerBody(p);
        fists.setGuard(guard && p.hands);
        fists.setTarget(true, look);
        if (punch && p.hands) crowd.playerPunch(heavy, look);
        me.setAimLock(true, std::atan2(look.x, look.z));
        me.update(Vec3(), 0, dt);
        crowd.think(dt, me.state().pos, body.radius());
        crowd.resolve(me, body.radius(), dt);
        if (fall.active()) { fists.reset(); fall.update(dt, me, pose); if (!fall.active()) loco.reset(me.state()); }
        else {
            loco.update(me.state(), dt, pose);
            crowd.playerAim(dt);
            fists.update(dt, me.state(), pose);
            crowd.playerReact(dt);
        }
        { crowd.animate(dt); crowd.touch(dt); }
        crowd.resolveFight(me, fall, fists, body, health);
    }
};
static float gapOf(const HumanRig& ra, const Pose& a, const HumanRig& rb, const Pose& b) {
    BodyShape sa, sb;
    shapeFromPose(ra, a, sa); shapeFromPose(rb, b, sb);
    float g = 9.0f;
    for (Part p : { Part::HandL, Part::HandR }) g = std::min(g, std::fabs(touchBall(sb, sa.at(p).b, sa.at(p).r).depth));
    return g;
}

int main() {
    std::printf("[the player against one of them]\n");
    for (float dt : { 1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 144.0f }) {
        int mine = 0, theirs = 0, thrown = 0;
        float worst = 0.0f, bill = 0.0f;
        for (uint32_t seed = 1; seed <= 12; ++seed) {
            Street s(1, seed * 31u);
            Actor& a = s.crowd.actor(0);
            s.put(0, Vec3(0.1f, 0, 0.72f));
            a.nerve = 1.0f; a.foe = 0; a.foeTimer = 60.0f;
            float wait = 0.6f;
            for (float t = 0; t < 12.0f; t += dt) {
                if (a.health < 30.0f) a.health = 100.0f;
                if (s.health < 30.0f) s.health = 100.0f;
                a.foe = 0; a.foeTimer = 60.0f; a.fleeTimer = 0.0f;
                const Vec3 to = normalizeSafe(Vec3(a.pos().x - s.me.state().pos.x, 0.05f, a.pos().z - s.me.state().pos.z), Vec3(0, 0, 1));
                wait -= dt;
                const bool go = wait <= 0.0f && !s.fall.active() && !a.fall.active() && lengthXZ(a.pos() - s.me.state().pos) < 0.85f;
                if (go) { wait = 0.9f; ++thrown; }
                const float ha = a.health, hm = s.health;
                float landed = 0.0f;
                s.step(dt, !go && ((int)(t * 0.5f) & 1), go, ((int)(t / 0.9f) & 1) != 0, to);
                for (const PunchHit& p : s.crowd.punches()) if (p.entity == 0) landed += p.damage;
                bill = std::max(bill, std::fabs((hm - s.health) - std::min(landed, hm)));
                if (a.health < ha - 0.01f && !a.fall.active())   { ++mine;   worst = std::max(worst, gapOf(s.rig, s.pose, a.rig, a.pose)); }
                if (s.health < hm - 0.01f && !s.fall.active()) { ++theirs; worst = std::max(worst, gapOf(a.rig, a.pose, s.rig, s.pose)); }
            }
        }
        std::printf("  %3.0f fps: player threw %d, landed %d; took %d\n", 1.0f / dt, thrown, mine, theirs);
        range(mine, 20, 1e9, "the player hits them");
        range(theirs, 20, 1e9, "they hit the player");
        range(worst, 0.0, 0.02, "fist to skin at a counted hit, worst, m");
        range(bill, 0.0, 0.01, "a blow costs the player its damage, once, worst error");
    }

    std::printf("[forty people, ten fights]\n");
    Street s(40, 0x77u);
    for (int i = 0; i < 40; ++i) s.put(i, Vec3((float)(i / 2 % 5) * 3.0f - 6.0f + (i & 1) * 0.8f, 0, (float)(i / 10) * 3.0f + 4.0f));
    double ms = 0.0; int frames = 0;
    for (int f = 0; f < 600; ++f) {
        for (int i = 0; i < 20; ++i) {
            Actor& a = s.crowd.actor(i);
            a.foe = s.crowd.actor(i ^ 1).entity; a.foeTimer = 60.0f; a.health = 100.0f; a.fleeTimer = 0.0f;
        }
        s.crowd.think(1.0f / 60.0f, Vec3(0, 0, -30), 0.3f);
        s.crowd.resolve(s.me, 0.3f, 1.0f / 60.0f);
        { s.crowd.animate(1.0f / 60.0f); s.crowd.touch(1.0f / 60.0f); }
        const auto a = std::chrono::steady_clock::now();
        s.crowd.resolveFight(s.me, s.fall, s.fists, s.body, s.health);
        ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
        ++frames;
    }
    range(ms / frames, 0.0, 0.3, "resolveFight, ms a frame");
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
