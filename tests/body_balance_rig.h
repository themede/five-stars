// =============================================================================
//  body_balance_rig.h - one person on the common stage who can be shoved,
//  tripped and left to get up (header only; used by body_balance.cpp for the
//  numbers and body_balance_view.cpp for the pictures).
//
//  The loop is the one the game will run: the gait while nothing has happened,
//  then ActiveBody with one of our behaviours, then the gait again. What comes
//  after a lost race is another session's work, so here it is a plain limp
//  fall: enough to lie down from.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <memory>
#include "body_stage.h"
#include "../src/anim/Locomotion.h"
#include "../src/body/Stumble.h"
#include "../src/body/GetUp.h"

namespace pm {

struct BodySize { float h, m; };
static const BodySize kBodies[3] = { { 1.55f, 46.0f }, { 1.79f, 73.7f }, { 1.96f, 108.0f } };

inline Physique physiqueOf(const BodySize& b) {
    Physique p;
    p.height = b.h;
    p.mass = b.m;
    p.build = 0.0f;
    return p;
}

struct Person {
    BodyStage*  st = nullptr;
    HumanRig    rig;
    Physique    phys;
    Character   ctrl;
    Locomotion  loco;
    ActiveBody  body;
    Balance     balance;
    Stumble     stumble;
    GetUp       getup;
    Pose        pose, prev;
    BodyGoal    goal;
    BodyMode    mode = BodyMode::Animated;
    BodyBehaviour* run = nullptr;
    BodySense   sense;
    float       t = 0, modeT = 0;
    float       lastDt = 1.0f / 60.0f;
    float       health = 100, strain = 0, limp[2] = { 0, 0 };
    // hand-over back to the gait
    Pose        left;
    float       back = 1.0f;
    float       worstJump = 0;       // m a bone moved past its own speed at a hand-over

    void init(BodyStage& stage, const BodySize& size, const Spot& at, uint32_t seed) {
        st = &stage;
        phys = physiqueOf(size);
        rig.build(phys.height);
        ctrl.init(at.at, at.yaw);
        ctrl.applyPhysique(phys);
        ctrl.setGroundHeight(at.at.y);
        loco.init(&rig);
        loco.setGroundY(at.at.y);
        loco.reset(ctrl.state());
        pose.init(rig.skel);
        body.init(rig, phys, stage.phys);
        balance.init(rig, phys, seed);
        stumble.init(rig, phys, seed);
        getup.init(rig, phys, seed);
        gait(1.0f / 60.0f, Vec3(), 0);
        prev = pose;
    }
    void gait(float dt, const Vec3& dir, int g) {
        prev = pose;
        ctrl.update(dir, g, dt);
        loco.update(ctrl.state(), dt, pose);
        lastDt = dt;
        t += dt;
    }
    void walk(float seconds, float dt, const Vec3& dir, int g) {
        for (float a = 0; a < seconds; a += dt) gait(dt, dir, g);
    }
    void take() {
        body.takeOver(pose, prev, lastDt);
        body.setPerson(health, strain, limp, true, true);
        sense = body.sense();
        ctrl.setDown(true);
    }
    // The gait goes on until a toe meets something (or `limit` seconds pass).
    bool walkUntilTrip(float limit, float dt, const Vec3& dir, int g, BodyEvent& e) {
        for (float a = 0; a < limit; a += dt) {
            gait(dt, dir, g);
            BodySense s = senseFromPose(rig, phys, pose, prev, dt, ctrl.state().pos.y);
            s.world = &st->world;
            if (findTrip(rig, s, dt, e)) return true;
        }
        return false;
    }
    void trip(const BodyEvent& e) {
        take();
        stood = &stumble.core().stand();
        start(stumble, e);
    }
    // Dropped a hand's breadth on to the ground, slack, and left to settle:
    // `pitch` 90 = on its face, -90 = on its back, `roll` turns it about its
    // own length (90 = on its right side). Degrees.
    void lay(float pitch, float roll, float settle, float dt) {
        const Vec3 at = ctrl.state().pos;
        const Quat face = Quat::rotY(ctrl.state().yaw);
        const Quat q = face * Quat::rotX(pitch * DEG2RAD) * Quat::rotY(roll * DEG2RAD);
        const int root = rig.root;
        const Vec3 c = pose.worldPos[(size_t)rig.pelvis];
        const Quat rq = pose.worldRot[(size_t)root];
        const Vec3 off = rotate(conjugate(rq), c - pose.worldPos[(size_t)root]);
        pose.localRot[(size_t)root] = q;
        pose.localPos[(size_t)root] = Vec3(at.x, at.y + 0.26f * rig.scale, at.z) - rotate(q, off);
        pose.computeWorld(rig.skel);
        prev = pose;
        lastDt = dt;
        take();
        run = nullptr;
        mode = BodyMode::Limp;
        for (float a = 0; a < settle; a += dt) frame(dt);
    }
    void rise(float landing) {
        sense = body.sense();
        stood = &getup.stand();
        getup.setLanding(landing);
        start(getup, BodyEvent());
    }
    // Hit in the chest while it gets up.
    void hitAgain(const Vec3& J) {
        if (run == &getup) getup.hit(sense, J);
        body.impulse(Part::Chest, J, sense.at(Part::Chest).pos);
    }
    void start(BodyBehaviour& b, const BodyEvent& why) {
        run = &b;
        mode = b.mode();
        modeT = 0;
        b.begin(sense, why);
    }
    // A shove at a height, share of the stature.
    void shove(const Vec3& J, float share) {
        take();
        BodyEvent e;
        e.kind = BodyEventKind::Push;
        e.impulse = J;
        const float y = ctrl.state().pos.y + share * phys.height;
        e.part = share > 0.62f ? Part::Chest : (share > 0.52f ? Part::Belly : Part::Pelvis);
        const Vec3 c = sense.at(e.part).pos;
        e.point = Vec3(c.x, y, c.z);
        stood = &balance.core().stand();
        start(balance, e);
        body.impulse(e.part, J, e.point);
    }
    // One frame. True while a behaviour (or the limp fall) has the body.
    void frame(float dt) {
        t += dt;
        modeT += dt;
        lastDt = dt;
        if (mode == BodyMode::Animated) {
            prev = pose;
            ctrl.update(Vec3(), 0, dt);
            Pose g;
            g.init(rig.skel);
            loco.update(ctrl.state(), dt, g);
            back = std::min(back + dt / 0.25f, 1.0f);
            blendPoses(rig, left, g, smootherstep01(back), pose);
            return;
        }
        sense = body.sense();
        goal.reset(rig.skel);
        if (run) {
            const BodyMode next = run->update(sense, dt, goal);
            if (next == BodyMode::Animated) { finish(); return; }
            if (next != mode) { mode = next; modeT = 0; if (next != BodyMode::Lie && next != BodyMode::Rise) run = nullptr; }
        } else {
            goal.setStrength(0.30f);
            goal.stiffness = 0.5f;
        }
        body.setGoal(goal);
        st->phys.step(dt);
        sense = body.sense();
        prev = pose;
        body.writePose(pose);
    }
    void finish() {
        const StandPose& sp = stood ? *stood : balance.core().stand();
        left = pose;
        back = 0.0f;
        body.release();
        run = nullptr;
        mode = BodyMode::Animated;
        modeT = 0;
        ctrl.setDown(false);
        ctrl.setGroundHeight(sp.state().pos.y);
        ctrl.teleport(sp.state().pos);
        ctrl.setYaw(sp.state().yaw);
        ctrl.setVelocity(Vec3());
        loco.setGroundY(sp.state().pos.y);
        loco.reset(ctrl.state());
    }
    const StandPose* stood = nullptr;    // whoever put it on its feet

    bool down() const { return mode == BodyMode::Fall || mode == BodyMode::Limp || mode == BodyMode::Lie; }
};

} // namespace pm
