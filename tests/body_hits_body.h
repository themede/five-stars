// =============================================================================
//  body_hits_body.h - a person who walks somewhere, is hit there, and is a
//  physical body from then on (header only). What body_hits measures for
//  Collapse and CarHit and what body_hits_body_view draws.
//
//    BodyStage st;  st.build();
//    Falling f;     f.init(st, bodies3()[1], seed);
//    f.walk(st.kerb.at, st.kerb.yaw, 0, dt);       // arrives there walking
//    f.die(why);                                   // or f.faint(), f.take()
//    each frame: f.step(dt);
// =============================================================================
#pragma once
#include "body_hits_scene.h"
#include "body_stage.h"
#include "../src/body/Collapse.h"

namespace pm {

struct Falling {
    BodyStage* st = nullptr;
    Walker     w;
    ActiveBody body;
    Collapse   col;
    BodyGoal   goal;
    Pose       pose, before;
    float      t = 0.0f, dt = 1.0f / 60.0f;
    bool       alive = true, conscious = true;
    BodyMode   next = BodyMode::Limp;
    HitImpactLog impacts;
    float      deepest = 0.0f, joint = 0.0f, jointWhen = 0.0f;
    Part       jointWho = Part::Pelvis;

    void init(BodyStage& stage, const Person3& p, uint32_t seed) {
        st = &stage;
        w.init(p, seed);
        body.init(w.rig, w.phys, stage.phys);
        col.init(w.rig, w.phys, seed);
        col.setHits(&w.react);
        goal.reset(w.rig.skel);
        pose = before = w.pose;
        impacts.reset();
    }
    // Moved so that the root stands at `at`, `lift` metres of it up.
    void placeAt(const Vec3& at) {
        const size_t r = (size_t)w.rig.root;
        const Vec3 d = at - w.pose.localPos[r];
        pose = w.pose;
        before = w.prev;
        pose.localPos[r] += d;
        before.localPos[r] += d;
        pose.computeWorld(w.rig.skel);
        before.computeWorld(w.rig.skel);
    }
    // Two seconds of gait (-1 stands), arriving at `at` on the last frame.
    void walk(const Vec3& at, float yaw, int gait, float step, float secs = 2.0f) {
        dt = step;
        w.ctrl.init(Vec3(), yaw);
        w.ctrl.applyPhysique(w.phys);
        w.loco.reset(w.ctrl.state());
        for (float s = 0.0f; s < secs; s += dt) w.step(dt, gait);
        placeAt(at);
    }
    // A blow while the gait still has the body, then dt more of it.
    void hitWalking(const Blow& b) {
        BodyEvent e = blowEvent(w, b);
        w.react.hit(w.pose, e);
    }
    void take() {
        const float limp[2] = { 0, 0 };
        body.takeOver(pose, before, dt);
        body.setPerson(alive ? 60.0f : 0.0f, 0.0f, limp, conscious, alive);
        t = 0.0f;
        deepest = joint = 0.0f;
    }
    void begin(const BodyEvent& why) {
        take();
        col.begin(body.sense(), why);
    }
    void die(Part part, float energy, const Vec3& J = Vec3()) {
        alive = conscious = false;
        BodyEvent e;
        e.kind = BodyEventKind::Death;
        e.part = part;
        e.energy = energy;
        e.impulse = J;
        begin(e);
        if (lengthSq(J) > 0.0f) body.impulse(part, J, body.sense().at(part).pos);
    }
    // Shot standing or walking, and that was the end of them: the layer knows
    // where the hole is, the body takes the round's own small push.
    void shoot(const Blow& b) {
        BodyEvent e = blowEvent(w, b);
        const Vec3 d = pose.localPos[(size_t)w.rig.root] - w.pose.localPos[(size_t)w.rig.root];
        w.react.hit(w.pose, e);
        e.point += d;
        alive = conscious = false;
        e.kind = BodyEventKind::Bullet;
        begin(e);
        body.impulse(b.part, e.impulse * 0.3f, e.point);
    }
    void faint() {
        conscious = false;
        BodyEvent e;
        e.kind = BodyEventKind::Faint;
        begin(e);
    }
    void wakeUp() {
        const float limp[2] = { 0, 0 };
        conscious = true;
        body.setPerson(60.0f, 0.0f, limp, true, true);
    }
    void step() {
        goal.reset(w.rig.skel);
        next = col.update(body.sense(), dt, goal);
        body.setGoal(goal);
        st->phys.step(dt);
        impacts.feed(body.sense(), dt);
        if (col.settled() && !body.asleep()) st->phys.rigids().sleepGroup(body.group());
        body.writePose(pose);
        deepest = std::max(deepest, body.deepest());
        Part who = Part::Pelvis;
        const float je = body.worstJointError(&who);
        if (je > joint) { joint = je; jointWho = who; jointWhen = t; }
        t += dt;
    }
};

} // namespace pm
