// =============================================================================
//  touch_fist_bout.h - a fight on the touch stage, wired the way docs/touch/
//  fist.md wires it into the crowd: stance and throwing with the steering, aim
//  and guard before the fists, the meeting when every pose is finished.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "touch_stage.h"
#include "../src/body/HitReact.h"
#include "../src/touch/Fist.h"

namespace pm {

struct Boxer {
    FistState st;
    HitReact  react;
    int   foe = -1;
    bool  brain = false;                // steers and throws by itself
    bool  cover = false;                // keeps the guard up
    float skill = 0.45f;                 // of the blows it reads in time
    float wait = 0.5f, health = 100.0f, heavy = 0.4f;
    float baseStep = 2.6f;
};

struct Bout {
    TouchScene sc;
    std::vector<std::unique_ptr<Boxer>> b;
    std::vector<FistHit> hits;          // of the last frame
    int thrown = 0;
    inline static bool react = true;    // touch_fist.exe -noreact: contact must not need it
    bool reacting = react, falling = true;

    Bout() {
        sc.before = [this](float dt) { think(dt); };
        sc.layer = [this](int i, float dt) { if (i == 0) meet(dt); };
    }
    Bout(const Bout&) = delete;

    int add(float h, const Vec3& at, float yaw, float build = 0.0f, uint32_t seed = 1u) {
        TouchPerson& p = sc.add(h, at, yaw, build);
        b.push_back(std::make_unique<Boxer>());
        Boxer& x = *b.back();
        x.st.rng = seed * 7919u + 17u * (uint32_t)b.size();
        x.react.init(&p.rig, p.phys, seed + (uint32_t)b.size());
        x.baseStep = p.fall.cfg.stepSpeed;
        p.fists.cfg.clench = true;
        x.heavy = 0.25f + 0.35f * saturate(p.phys.build + 0.5f);
        return (int)b.size() - 1;
    }
    BodyShape shapeNow(int i) const { return shapeAt(sc[i].rig, sc[i].pose, sc[i].pos()); }
    float yaw(int i) const { return sc[i].ctrl.state().yaw; }

    bool throwAt(int i, PunchKind k, bool force = false) {
        b[(size_t)i]->st.plan = k;
        const bool ok = fistThrow(b[(size_t)i]->st, sc[i].fists, sc[i].rig, sc[i].pose, yaw(i),
                                  shapeNow(b[(size_t)i]->foe), force);
        if (ok) ++thrown;
        return ok;
    }

    void think(float dt) {
        for (int i = 0; i < sc.count(); ++i) {
            Boxer& x = *b[(size_t)i];
            TouchPerson& p = sc[i];
            if (x.brain) p.walk(Vec3(), 0);
            if (x.foe < 0 || p.fall.active()) { p.fists.setGuard(false); continue; }
            const TouchPerson& f = sc[x.foe];
            const BodyShape s = shapeNow(x.foe);
            const Vec3 to = normalizeSafe(Vec3(f.pos().x - p.pos().x, 0, f.pos().z - p.pos().z), Vec3(0, 0, 1));
            p.ctrl.setAimLock(true, std::atan2(to.x, to.z));
            bool guard = x.cover;
            if (x.brain && !f.fall.grounded()) {
                x.wait -= dt;
                p.fall.cfg.stepSpeed = x.baseStep * (0.40f + 0.60f * saturate(x.health * 0.01f));
                const FistStance g = fistStance(x.st, p.fists, p.rig, p.pos(), s, x.heavy, dt);
                p.walk(to * g.along, 0);
                if (g.ready && x.wait <= 0.0f && !f.fall.active()) {
                    if (fistThrow(x.st, p.fists, p.rig, p.pose, yaw(i), s)) {
                        ++thrown;
                        x.wait = 0.40f + 0.70f * x.st.rnd();
                    }
                } else guard = true;
            }
            p.fists.setGuard(guard);
        }
        // The aim, with where everybody stands now.
        for (int i = 0; i < sc.count(); ++i) {
            Boxer& x = *b[(size_t)i];
            if (x.foe < 0) continue;
            fistAim(x.st, sc[i].fists, sc[i].rig, sc[i].pose, yaw(i), shapeNow(x.foe), dt);
            fistGuard(sc[x.foe].fists, sc[x.foe].rig, sc[x.foe].pose, yaw(x.foe), x.st, sc[i].fists, b[(size_t)x.foe]->skill);
        }
    }

    void meet(float dt) {
        std::vector<FistMan> men((size_t)sc.count());
        for (int i = 0; i < sc.count(); ++i) {
            TouchPerson& p = sc[i];
            Boxer& x = *b[(size_t)i];
            x.react.setHandsBusy(p.fists.busy() || p.fists.guarding(), p.fists.busy() || p.fists.guarding());
            if (reacting && !p.fall.grounded()) x.react.layer(dt, p.pose);
            FistMan& m = men[(size_t)i];
            m.id = i; m.rig = &p.rig; m.pose = &p.pose; m.fists = &p.fists; m.state = &x.st;
            m.react = reacting ? &x.react : nullptr;
            m.pos = p.pos(); m.yaw = yaw(i); m.down = p.fall.grounded();
        }
        FistHit h[16];
        const int n = fistMeet(men.data(), (int)men.size(), dt, h, 16);
        hits.assign(h, h + n);
        for (const FistHit& k : hits) {
            TouchPerson& v = sc[k.who];
            Boxer& x = *b[(size_t)k.who];
            const float J = k.impulse * (k.guarded ? v.fists.cfg.guardLet : 1.0f);
            x.health = std::max(0.0f, x.health - J * 0.75f);
            v.fists.takeHit(k.guarded ? 0.25f : 0.85f);
            if (!falling) continue;
            if (k.guarded) v.ctrl.addImpulse(k.dir * (J / v.phys.mass));
            else           v.fall.hit(v.ctrl, k.dir * J, k.height);
        }
    }
    void step() { sc.step(); }
};

} // namespace pm
