// =============================================================================
//  body_core_game.h - one person the way the game runs them: the controller,
//  the gait, a BodyPerson where the Knockdown was, and the order of a frame.
//  This is the piece of src/main.cpp and src/game/Crowd.cpp that docs/body/core.md
//  asks for, on its own.
// =============================================================================
#pragma once
#include <string>
#include "body_core_rig.h"
#include "../src/body/BodyPerson.h"

// Flat ground and nothing on it.
struct Stage {
    StaticWorld world;
    PhysWorld   phys;
    void build() {
        world.clear();
        world.setGround(0.0f);
        world.build();
        phys.init(&world, 0);
        phys.maxStepsPerFrame = 12;
    }
};

struct Folk {
    HumanRig   rig;
    Physique   phys;
    Character  ctrl;
    Locomotion loco;
    BodyPerson fall;
    Pose       pose;
    float      health = 100.0f;
    bool       conscious = true, alive = true;
    Vec3       go;                   // where the stick points
    int        gait = 0;
    // what was seen
    std::string trail = "gait";
    BodyMode   mode = BodyMode::Animated;
    float      t = 0.0f, upAt = -1.0f, downAt = -1.0f;
    int        landings = 0, backs = 0;
    float      landing = 0.0f;
    bool       wasActive = false;

    void init(PhysWorld* w, BodyCompany* c, const BodySize& s, const Vec3& at, float yaw = 0.0f, uint32_t seed = 7u) {
        rig.build(s.height);
        phys = person(s);
        ctrl.init(at, yaw);
        ctrl.applyPhysique(phys);
        ctrl.setGroundHeight(at.y);
        loco.init(&rig);
        loco.setGroundY(at.y);
        loco.reset(ctrl.state());
        fall.init(&rig, seed);
        fall.setBody(phys);
        fall.setWorld(w, c);
        pose.init(rig.skel);
        pose.localPos[(size_t)rig.root] = at;
        pose.localRot[(size_t)rig.root] = Quat::rotY(yaw);
        pose.computeWorld(rig.skel);
    }
    // After physWorld.step(dt) and after whatever happened to them this frame.
    void frame(float dt) {
        const float limp[2] = { 0, 0 };
        fall.setPerson(health, 0.0f, limp, conscious, alive);
        ctrl.update(go, gait, dt);
        if (fall.active()) {
            fall.update(dt, ctrl, pose);
            if (fall.consumeLanded()) { ++landings; landing = std::max(landing, fall.landingSpeed()); }
            if (!fall.active()) {
                loco.reset(ctrl.state());
                loco.absorbLand(ctrl.recover());
                ++backs;
            }
        } else {
            loco.update(ctrl.state(), dt, pose);
            fall.after(dt, ctrl, pose);
        }
        t += dt;
        const BodyMode m = fall.active() && !fall.physical() ? BodyMode::Fall : fall.mode();
        if (m != mode) {
            mode = m;
            trail += std::string(">") + (m == BodyMode::Animated ? "gait" : bodyModeName(m));
            if (m == BodyMode::Lie || m == BodyMode::Limp) downAt = t;
            if (m == BodyMode::Animated) upAt = t;
        }
    }
};
