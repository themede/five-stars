// =============================================================================
//  touch_base.cpp - how two people touch today, measured on the drawn body.
//
//  The old tests ask whether two CYLINDERS overlap. This one puts capsules on
//  the limbs of the finished pose and asks what a person watching would ask: is
//  there air between bodies that are "touching", does an arm go through a
//  chest, does the fist stop on skin. It judges nothing and always returns 0:
//  it is the "before" the touch sessions compare with (docs/touch/PLAN.md).
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\touch_base.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        /Fobuild\tobj\ /Fe:build\touch_base.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "../src/game/Crowd.h"
#include "../src/body/HitReact.h"

using namespace pm;

struct Cap { Vec3 a, b; float r; const char* name; };

// The capsules measured on the body mesh (src/touch/BodyShape.*). The numbers
// of "before" in docs/touch/PLAN.md were taken with rough ones, 1 cm off.
static std::vector<Cap> capsules(const HumanRig& g, const Pose& p) {
    BodyShape s;
    shapeFromPose(g, p, s);
    std::vector<Cap> c;
    for (int i = 0; i < kPartCount; ++i) c.push_back({ s.cap[i].a, s.cap[i].b, s.cap[i].r, partName((Part)i) });
    return c;
}

static float segSeg(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2) {
    const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
    const float a = std::max(dot(d1, d1), 1e-9f), e = std::max(dot(d2, d2), 1e-9f);
    const float f = dot(d2, r), c = dot(d1, r), b = dot(d1, d2);
    const float den = a * e - b * b;
    float s = den > 1e-9f ? clampf((b * f - c * e) / den, 0.0f, 1.0f) : 0.0f;
    float t = (b * s + f) / e;
    if (t < 0.0f)      { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
    else if (t > 1.0f) { t = 1.0f; s = clampf((b - c) / a, 0.0f, 1.0f); }
    return length((p1 + d1 * s) - (p2 + d2 * t));
}

struct Gap { float d = 1e9f; const char* a = ""; const char* b = ""; };
static Gap bodyGap(const std::vector<Cap>& x, const std::vector<Cap>& y) {
    Gap g;
    for (const Cap& i : x) for (const Cap& j : y) {
        const float d = segSeg(i.a, i.b, j.a, j.b) - i.r - j.r;
        if (d < g.d) g = { d, i.name, j.name };
    }
    return g;
}

struct Man {                        // the player's side of the pair
    Physique phys; HumanRig rig; Character ctrl; Locomotion loco;
    Knockdown fall; Melee fists; Pose pose;
    Brush brush; Underfoot under; FistState aim;
    void init(float h, const Vec3& at, float yaw) {
        phys = makePhysique(h, 0.0f); rig.build(phys.height);
        ctrl.init(at, yaw); ctrl.applyPhysique(phys);
        loco.init(&rig); loco.reset(ctrl.state());
        fall.init(&rig, 3u); fall.setBody(phys);
        fists.init(&rig, 14u); fists.setBody(phys); pose.init(rig.skel);
        brush.init(&rig); under.init(&rig); fists.cfg.clench = true;
    }
    // The player's frame, in the order of main.cpp.
    void animate(float dt, Crowd& c) {
        if (fall.active()) {
            fists.reset(); fall.update(dt, ctrl, pose);
            under.fall(dt, c.floor(), 0, fall, pose);
            if (!fall.active()) loco.reset(ctrl.state());
        } else {
            loco.update(ctrl.state(), dt, pose);
            under.walk(dt, c.floor(), 0, ctrl.state(), loco, pose);
            float met = 0.0f;
            if (under.consumeTrip(met) && !fall.active()) fall.trip(ctrl, met);
            c.playerAim(dt); fists.update(dt, ctrl.state(), pose);
        }
        c.playerReact(dt);
    }
    void move(const Vec3& dir, int gait, float dt, Crowd& c, bool hands = false) {
        CrowdPlayer me;
        me.rig = &rig; me.pose = &pose; me.fists = &fists; me.aim = &aim; me.phys = &phys;
        me.yaw = ctrl.state().yaw; me.hands = hands;
        c.setPlayerBody(me);
        want = gait < 2 ? c.floor().bend(0, ctrl.state().pos, dir) : dir;
        ctrl.update(want, gait, dt);
        off = fall.active() || hands;
        if (!off) ctrl.addImpulse(brush.push(dt, ctrl.state().velocity));
        want = want * (gait <= 0 ? ctrl.config.walkSpeed : ctrl.config.jogSpeed);
        c.setPlayerGround(&rig, &pose, under.raised());
    }
    void finish(float dt, Crowd& c) {
        c.animate(dt);
        const BrushBody b{ &brush, &rig, &pose, ctrl.state().velocity, want, ctrl.mass(), off };
        c.touch(dt, &b);
    }
    Vec3 want; bool off = false;
};

static void place(Actor& a, HumanRig& mesh, float h, const Vec3& at, float yaw) {
    a.phys = makePhysique(h, 0.0f); a.rig.build(a.phys.height);
    a.radius = a.phys.radius();
    a.ctrl.init(at, yaw); a.ctrl.applyPhysique(a.phys);
    a.loco.init(&a.rig); a.loco.reset(a.ctrl.state());
    a.fall.init(&a.rig, 9u); a.fall.setBody(a.phys);
    a.brush.init(&a.rig); a.under.init(&a.rig); a.react->init(&a.rig, a.phys, 5u);
    a.fists.init(&a.rig, 21u); a.fists.setBody(a.phys);
    a.pose.init(a.rig.skel); (void)mesh;
}

static void stand(Actor& a, float dt) {
    a.ctrl.update(Vec3(), 1, dt);
    a.ctrl.addImpulse(a.brush.push(dt, a.ctrl.state().velocity));
}

static const float kDt = 1.0f / 60.0f;

int main() {
    HumanRig mesh; mesh.build();

    std::printf("[1] pressed together until the game says 'touching': air between bodies, m\n");
    const struct { const char* n; float yawMe, yawHim; } W[] = {
        { "face to face", 0.0f, PI }, { "chest to back", 0.0f, 0.0f },
        { "side by side", PI * 0.5f, PI * 0.5f } };
    for (const auto& w : W) for (float h : { 1.55f, 1.79f, 1.96f }) {
        Crowd c; c.init(&mesh, 1, 7u, 20.0f);
        Man m; m.init(1.79f, Vec3(), w.yawMe);
        place(c.actor(0), mesh, h, Vec3(0, 0, 1.2f), w.yawHim);
        for (int i = 0; i < 260; ++i) {
            if (i < 200) {                  // slid together at 0.5 m/s, then left alone
                m.ctrl.teleport(m.ctrl.state().pos + Vec3(0, 0, 0.004f));
                c.actor(0).ctrl.teleport(c.actor(0).pos() - Vec3(0, 0, 0.004f));
            }
            m.move(Vec3(), 1, kDt, c); stand(c.actor(0), kDt);
            c.resolve(m.ctrl, m.phys.radius(), kDt, &m.fall);
            m.animate(kDt, c); m.finish(kDt, c);
        }
        const Gap g = bodyGap(capsules(m.rig, m.pose), capsules(c.actor(0).rig, c.actor(0).pose));
        std::printf("  %-14s other %.2f m: %+.3f  (%s - %s)\n", w.n, h, g.d, g.a, g.b);
    }

    std::printf("[2] walking / running straight into somebody standing\n");
    for (int gait : { 1, 2, 3 }) for (float off : { 0.0f, 0.30f, 0.50f }) {
        Crowd c; c.init(&mesh, 1, 7u, 20.0f);
        Man m; m.init(1.79f, Vec3(), 0.0f);
        Actor& a = c.actor(0); place(a, mesh, 1.79f, Vec3(off, 0, 5.0f), PI);
        Gap worst; float top = 0.0f, armMove = 0.0f, chestTurn = 0.0f; int through = 0;
        Vec3 hand0; Quat ch0; bool have = false; float pushed = 0.0f;
        for (int i = 0; i < 300; ++i) {
            m.move(Vec3(0, 0, 1), gait, kDt, c); stand(a, kDt);
            c.resolve(m.ctrl, m.phys.radius(), kDt, &m.fall);
            m.animate(kDt, c); m.finish(kDt, c);
            top = std::max(top, lengthXZ(m.ctrl.state().velocity));
            if (i == 10) { have = true; hand0 = a.pose.worldPos[a.rig.hand[0]] - a.pose.worldPos[a.rig.chest];
                           ch0 = a.pose.worldRot[a.rig.chest]; }
            const Gap g = bodyGap(capsules(m.rig, m.pose), capsules(a.rig, a.pose));
            if (g.d < worst.d) worst = g;
            if (g.d < -0.02f) ++through;
            if (have && !a.fall.active()) {
                armMove = std::max(armMove, length(a.pose.worldPos[a.rig.hand[0]] - a.pose.worldPos[a.rig.chest] - hand0));
                const Vec3 f0 = rotate(ch0, Vec3(0, 0, 1)), f1 = rotate(a.pose.worldRot[a.rig.chest], Vec3(0, 0, 1));
                chestTurn = std::max(chestTurn, std::acos(clampf(dot(f0, f1), -1.0f, 1.0f)) * 57.2958f);
            }
            pushed = std::max(pushed, lengthXZ(a.pos() - Vec3(off, 0, 5.0f)));
        }
        std::printf("  gait %d (%.1f m/s) off %.2f: deepest %+.3f (%s - %s), %3d frames inside; "
                    "his hand moved %.3f m, chest turned %.0f deg, pushed %.2f m\n",
                    gait, top, off, worst.d, worst.a, worst.b, through, armMove, chestTurn, pushed);
    }

    std::printf("[3] punches the game counts as hits: fist to skin, m (- is inside)\n");
    for (PunchKind k : { PunchKind::Jab, PunchKind::Cross, PunchKind::Hook })
        for (float dist : { 0.60f, 0.75f, 0.90f, 1.05f }) for (float off : { 0.0f, 0.25f }) {
        Crowd c; c.init(&mesh, 1, 7u, 20.0f);
        Man m; m.init(1.79f, Vec3(), 0.0f);
        Actor& a = c.actor(0); place(a, mesh, 1.79f, Vec3(off, 0, dist), PI);
        float hp = 100.0f; bool hit = false; float at = 0.0f, deepest = 1e9f; const char* where = "";
        for (int i = 0; i < 90; ++i) {
            m.move(Vec3(), 1, kDt, c, true); stand(a, kDt);
            c.resolve(m.ctrl, m.phys.radius(), kDt, &m.fall);
            if (i == 40) c.playerPunch(k != PunchKind::Jab, Vec3(0, 0, 1));
            m.animate(kDt, c); m.finish(kDt, c);
            hp = 100.0f;
            const float was = a.health;
            c.resolveFight(m.ctrl, m.fall, m.fists, m.phys, hp, nullptr);
            BodyShape me;
            shapeFromPose(m.rig, m.pose, me);
            const Part hand = me.at(Part::HandL).b.z > me.at(Part::HandR).b.z ? Part::HandL : Part::HandR;
            const Vec3 fist = me.at(hand).b;
            float d = 1e9f; const char* n = "";
            for (const Cap& q : capsules(a.rig, a.pose)) {
                const float e = segSeg(fist, fist, q.a, q.b) - q.r - me.at(hand).r;
                if (e < d) { d = e; n = q.name; }
            }
            if (i >= 40) deepest = std::min(deepest, d);
            if (!hit && a.health < was) { hit = true; at = d; where = n; }
        }
        const char* kn = k == PunchKind::Jab ? "jab  " : k == PunchKind::Cross ? "cross" : "hook ";
        if (hit) std::printf("  %s %.2f m, off %.2f: HIT  %+.3f (%s), closest %+.3f\n", kn, dist, off, at, where, deepest);
        else     std::printf("  %s %.2f m, off %.2f: miss, closest %+.3f\n", kn, dist, off, deepest);
    }

    std::printf("[4] walking over somebody lying down\n");
    for (float z : { 0.0f, 0.45f, 0.8f, -0.45f, -0.8f }) {
        Crowd c; c.init(&mesh, 1, 7u, 20.0f);
        Actor& a = c.actor(0); place(a, mesh, 1.79f, Vec3(), PI * 0.5f);
        a.fall.knock(a.ctrl, Vec3(4.0f, 0, 0), 1.2f);
        for (int i = 0; i < 90; ++i) { a.ctrl.update(Vec3(), 1, kDt); c.animate(kDt); }
        const Vec3 pelvis = a.pose.worldPos[a.rig.pelvis];
        Man m; m.init(1.79f, Vec3(pelvis.x + z, 0, pelvis.z - 1.8f), 0.0f);
        Gap worst; int inside = 0;
        for (int i = 0; i < 150; ++i) {
            a.fall.holdDown(); m.move(Vec3(0, 0, 1), 1, kDt, c); a.ctrl.update(Vec3(), 1, kDt);
            c.resolve(m.ctrl, m.phys.radius(), kDt, &m.fall); m.animate(kDt, c); m.finish(kDt, c);
            const Gap g = bodyGap(capsules(m.rig, m.pose), capsules(a.rig, a.pose));
            if (g.d < worst.d) worst = g;
            if (g.d < -0.02f) ++inside;
        }
        std::printf("  %+.2f m along the body: deepest %+.3f (%s - %s), %d frames inside, still down: %s\n",
                    z, worst.d, worst.a, worst.b, inside, a.fall.grounded() ? "yes" : "no");
    }
    return 0;
}
