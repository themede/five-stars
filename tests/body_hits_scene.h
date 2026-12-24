// =============================================================================
//  body_hits_scene.h - the people and the blows body_hits measures and
//  body_hits_view draws (header only).
// =============================================================================
#pragma once
#include <cmath>
#include <vector>
#include "../src/anim/Locomotion.h"
#include "../src/body/HitReact.h"
#include "../src/game/Character.h"

namespace pm {

struct Person3 { float height, mass; const char* name; };
inline const Person3* bodies3() {
    static const Person3 b[3] = { { 1.55f, 46.0f, "1.55 m / 46 kg" }, { 1.79f, 73.7f, "1.79 m / 73.7 kg" },
                                  { 1.96f, 108.0f, "1.96 m / 108 kg" } };
    return b;
}
inline Physique physiqueOf(const Person3& p) {
    Physique ph = makePhysique(p.height, 0.0f);
    ph.mass = p.mass;
    return ph;
}

// Somebody walking (or standing) with the reaction layer on top.
struct Walker {
    Physique   phys;
    HumanRig   rig;
    Character  ctrl;
    Locomotion loco;
    HitReact   react;
    Pose       pose, prev;
    float      t = 0.0f;

    void init(const Person3& p, uint32_t seed, const Vec3& at = Vec3(), float yaw = 0.0f) {
        phys = physiqueOf(p);
        rig.build(phys.height);
        ctrl.init(at, yaw);
        ctrl.applyPhysique(phys);
        loco.init(&rig);
        loco.reset(ctrl.state());
        react.init(&rig, phys, seed);
        pose.init(rig.skel);
        prev = pose;
        t = 0.0f;
    }
    // gait -1 stands still.
    void step(float dt, int gait, bool obey = false) {
        prev = pose;
        if (obey) {
            // What the game does with a wound: the legs hear about it.
            ctrl.setHurtScale(react.speedMul());
            loco.setLimp(react.limp(), react.limpSide());
        }
        const float yaw = ctrl.state().yaw;
        ctrl.update(gait >= 0 ? Vec3(std::sin(yaw), 0, std::cos(yaw)) : Vec3(), std::max(gait, 0), dt);
        loco.update(ctrl.state(), dt, pose);
        react.layer(dt, pose);
        t += dt;
    }
    // A point on the skin of a part, from the body's own directions: x right,
    // y up the part (0..1 from its far end for a limb, bind metres for the
    // trunk), z in front.
    Vec3 spot(Part p, const Vec3& local) const {
        const size_t b = (size_t)partBone(rig, p);
        return pose.worldPos[b] + rotate(pose.worldRot[b], local * rig.scale);
    }
};

// The blows. Position is relative to the part's bone, reference metres; the
// direction is in the body's own yaw frame.
struct Blow {
    const char* name;
    BodyEventKind kind;
    Part  part;
    Vec3  at;            // from the bone
    Vec3  dir;           // body frame
    float J;             // N s
    float energy;        // J
};

inline BodyEvent blowEvent(const Walker& w, const Blow& b) {
    BodyEvent e;
    e.kind = b.kind;
    e.part = b.part;
    e.point = w.spot(b.part, b.at);
    e.impulse = rotate(Quat::rotY(w.ctrl.state().yaw), normalize(b.dir)) * b.J;
    e.energy = b.energy;
    return e;
}

} // namespace pm
