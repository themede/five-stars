// =============================================================================
//  touch_brush_rig.h - a few people on an empty floor, stepped in the order the
//  game will step them once Brush is wired in, and what a watcher would measure
//  on the finished pose. Shared by touch_brush.cpp and touch_brush_view.cpp.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "../src/anim/Knockdown.h"
#include "../src/anim/Locomotion.h"
#include "../src/touch/BodyContact.h"
#include "../src/touch/Brush.h"

namespace pm {

struct BrushMan {
    Physique phys; HumanRig rig; Character ctrl; Locomotion loco; Knockdown fall;
    Pose pose, before, before2, bareNow, bareWas, bareWas2, laid, laidWas, laidWas2; Brush brush; BodyShape shape;
    Vec3 want; int gait = 1; bool hold = false; float holdYaw = 0.0f;   // what the legs are asked for
    Vec3 start;
    // --- measured ---
    Vec3 sole[4], bare[4]; bool down[4] = { false, false, false, false }; bool stood = false;
    float slip = 0.0f;              // m, the most a sole on the floor moved in one frame ...
    float ours = 0.0f;              // ... and how much of that the gait did not do itself
    float slipSum = 0.0f;
    float moved = 0.0f;             // m from where it started
    float baseTurn = 0.0f;          // rad, trunk against the root before anybody came
    float maxTurn = 0.0f, turnAt01 = 0.0f;
    float bumpT = -1.0f, bump = 0.0f;   // when they were first bumped, and how fast

    Vec3 soleAt(int i) const {      // heels, then balls
        const size_t f = (size_t)rig.foot[i & 1];
        return pose.worldPos[f] + rotate(pose.worldRot[f], Vec3(0, -rig.ankleHeight, (i & 2) ? 0.135f * rig.footScale : -0.04f));
    }
    Vec3 mine[4], mineWas[4];       // and Brush's, before legs are parted
    Vec3 raw[4];                    // the gait's own soles, this frame
    float trunkTurn() const {
        return wrapPi(quatYawOf(pose.worldRot[(size_t)rig.chest]) - quatYawOf(pose.worldRot[(size_t)rig.root]));
    }
};

struct BrushScene {
    std::vector<std::unique_ptr<BrushMan>> men;
    BodyParting contact;
    bool useBrush = true;
    float t = 0.0f;
    // --- measured over all pairs ---
    TouchContact worst; int runIn = 0, longest = 0; float touchT = -1.0f;

    BrushMan& add(float h, const Vec3& at, float yaw, float build = 0.0f) {
        men.push_back(std::make_unique<BrushMan>());
        BrushMan& m = *men.back();
        m.phys = makePhysique(h, build); m.rig.build(m.phys.height);
        m.ctrl.init(at, yaw); m.ctrl.applyPhysique(m.phys);
        m.loco.init(&m.rig); m.loco.reset(m.ctrl.state());
        m.fall.init(&m.rig, 5u + (uint32_t)men.size()); m.fall.setBody(m.phys);
        m.pose.init(m.rig.skel); m.brush.init(&m.rig);
        m.start = at; m.holdYaw = yaw;
        m.loco.update(m.ctrl.state(), 1.0f / 60.0f, m.pose);
        worst.depth = -9.0f;
        return m;
    }

    void step(float dt) {
        for (auto& p : men) {
            BrushMan& m = *p;
            m.ctrl.setAimLock(m.hold, m.holdYaw);
            m.ctrl.update(m.fall.active() ? Vec3() : m.want, m.gait, dt);
            if (useBrush && !m.fall.active()) m.ctrl.addImpulse(m.brush.push(dt, m.ctrl.state().velocity));
        }
        // A tackle, as Crowd::bowlInto will have it: what is slower is Brush's.
        for (auto& a : men) for (auto& b : men) {
            if (a == b || b->fall.grounded() || b->fall.phase() == FallPhase::Falling) continue;
            const Vec3 d = b->ctrl.state().pos - a->ctrl.state().pos;
            if (lengthXZ(d) > 0.62f) continue;
            const Vec3 n = normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1));
            const float in = dot(a->ctrl.state().velocity, n), closing = in - dot(b->ctrl.state().velocity, n);
            if (in < 3.6f || closing < 3.6f) continue;
            a->ctrl.addImpulse(n * (-closing * 0.35f));
            b->fall.hit(b->ctrl, n * (closing * a->phys.mass * 0.55f), b->phys.height * 0.64f);
        }
        contact.begin();
        for (auto& m : men) contact.add(m->rig, m->pose, m->ctrl, m->fall.active());
        contact.solve(dt);
        for (size_t i = 0; i < men.size(); ++i) contact.apply((int)i, men[i]->ctrl);

        std::vector<BrushBody> body;
        for (auto& p : men) {
            BrushMan& m = *p;
            m.before2 = m.before; m.before = m.pose;
            const bool off = m.fall.active();
            if (off) { m.fall.update(dt, m.ctrl, m.pose); if (!m.fall.active()) m.loco.reset(m.ctrl.state()); }
            else m.loco.update(m.ctrl.state(), dt, m.pose);
            body.push_back({ &m.brush, &m.rig, &m.pose, m.ctrl.state().velocity,
                             m.want * (m.gait == 0 ? m.ctrl.config.walkSpeed : m.ctrl.config.jogSpeed), m.phys.mass, off });
        }
        for (auto& m : men) {
            for (int i = 0; i < 4; ++i) m->raw[i] = m->soleAt(i);
            m->bareWas2 = m->bareWas; m->bareWas = m->bareNow; m->bareNow = m->pose;
        }
        if (useBrush) brushAll(body.data(), (int)body.size(), dt);
        for (auto& m : men) {
            for (int i = 0; i < 4; ++i) m->mine[i] = m->soleAt(i);
            m->laidWas2 = m->laidWas; m->laidWas = m->laid; m->laid = m->pose;
        }
        contact.settle(dt);                             // session 1's: legs out of each other
        t += dt;
        measure(dt);
    }

    TouchContact gap() const {
        TouchContact g; g.depth = -9.0f;
        for (size_t i = 0; i < men.size(); ++i) for (size_t j = i + 1; j < men.size(); ++j) {
            const TouchContact c = nearestTouch(men[i]->shape, men[j]->shape);
            if (c.depth > g.depth) g = c;
        }
        return g;
    }

private:
    void measure(float dt) {
        bool lying = false;
        for (auto& p : men) {
            BrushMan& m = *p;
            shapeFromPose(m.rig, m.pose, m.shape);
            lying = lying || m.fall.grounded() || m.fall.phase() == FallPhase::Falling;
            m.moved = std::max(m.moved, lengthXZ(m.ctrl.state().pos - m.start));
            if (t < 0.25f) m.baseTurn = m.trunkTurn();
            for (int i = 0; i < 4; ++i) {
                const Vec3 s = m.soleAt(i);
                const bool on = s.y < 0.004f;
                if (on && m.down[i] && !m.fall.active()) {
                    const float d = lengthXZ(s - m.sole[i]);
                    m.slip = std::max(m.slip, d); m.slipSum += d;
                    m.ours = std::max(m.ours, lengthXZ(m.mine[i] - m.mineWas[i]) - lengthXZ(m.raw[i] - m.bare[i]));
                }
                m.bare[i] = m.raw[i]; m.mineWas[i] = m.mine[i]; m.sole[i] = s; m.down[i] = on;
            }
        }
        if (lying) { runIn = 0; return; }               // that is Underfoot's
        const TouchContact g = gap();
        if (g.depth > worst.depth) worst = g;
        if (g.depth > 0.02f) longest = std::max(longest, ++runIn); else runIn = 0;
        if (touchT < 0.0f && g.depth > -0.004f) touchT = t;
        for (auto& p : men) {
            const float a = std::fabs(wrapPi(p->trunkTurn() - p->baseTurn));
            if (p->bumpT < 0.0f && p->brush.bumped() > 0.7f) { p->bumpT = t; p->bump = p->brush.bumped(); }
            p->maxTurn = std::max(p->maxTurn, a);
            if (p->bumpT >= 0.0f && t <= p->bumpT + 0.1f + 0.5f * dt) p->turnAt01 = std::max(p->turnAt01, a);
        }
    }
};

} // namespace pm
