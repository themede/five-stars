// =============================================================================
//  carriage_walk.h - the figures of FigureShape on their feet, with and without
//  the layer of anim/Carriage.h. Shared by carriage.cpp and carriage_view.cpp.
//
//  The new body does not exist yet: the present mesh wears the figure through
//  BodyFit, with the flesh of the plan taken to the shape (wearShape).
// =============================================================================
#pragma once
#include "../src/anim/Carriage.h"
#include "skeleton_gait.h"

namespace pm {

struct FigurePerson {
    std::string name;
    FigureShape shape;
    Physique  phys;
    HumanRig  rig;
};

inline const char* figureName(int f) {
    static const char* n[] = { "ordinary", "thin", "runner", "athlete", "bodybuilder", "strongman", "stout", "obese" };
    return n[f];
}

inline FigurePerson personOf(const FigureShape& shape, const std::string& name, float age = 30, float female = 0, float height = 0) {
    FigurePerson p;
    p.name = name; p.shape = shape;
    BodySpec s; s.age = age; s.female = female; s.height = height > 0 ? height : (female > 0.5f ? 1.66f : 1.79f);
    BodyPlan plan = planFor(s);
    const float grown = (1.0f - fatShareOf(0.3f, female)) / (1.0f - fatShareOf(shape.fat, female));
    float muscle = 0; for (float x : shape.muscle) muscle += (x - 0.5f) / (float)kMuscleGroups;
    p.phys = physiqueFor(age, female, plan.height, 0.0f, plan.bmi * grown * (1.0f + 0.18f * muscle));
    // Slower the more there is to carry: what personOf() of anat-fitness says.
    const float k = p.phys.strengthPerKg() / physiqueFor(age, female, plan.height, 0.0f).strengthPerKg();
    p.phys.pace *= clampf(std::pow(k, 0.20f), 0.6f, 1.0f);
    p.phys.dash *= clampf(std::pow(k, 0.45f), 0.4f, 1.12f);
    wearShape(plan, shape, female);
    p.rig.build(plan);
    return p;
}
inline FigurePerson figureOf(int f, float age = 30, float female = 0, float height = 0) {
    std::string n = figureName(f);
    if (female > 0.5f) n += " w";
    if (age != 30) n += " " + std::to_string((int)age);
    return personOf(figureShape((Figure)f), n, age, female, height);
}

// A flight of stairs along +Z: level, ten steps up, level, ten down.
inline float stairsAt(void*, float, float z) {
    const float rise = 0.165f, tread = 0.29f, from = 4.0f, top = 3.0f;
    const auto step = [&](float d) { return rise * clampf(std::floor(d / tread) + 1.0f, 0.0f, 10.0f); };
    return z < from + 10 * tread + top ? step(z - from) : 10 * rise - step(z - from - 10 * tread - top);
}

struct FigureWalker {
    GaitWalker w;                    // rig, controller, gait, pose, mesh
    Carriage   carriage;
    LocoConfig base;
    MoveConfig move;
    Pose       plain;                // what the gait alone made of this frame
    CarriageInput in;
    bool       on = true, stairs = false;

    void init(const FigurePerson& p, bool layer, Vec3 at = Vec3()) {
        on = layer;
        w.init(p.rig, nullptr, at, true);
        w.body = Character();
        w.body.init(at, 0);
        w.body.applyPhysique(p.phys);
        w.loco = Locomotion();
        base = w.loco.cfg; move = w.body.config;
        carriage.init(&w.rig);
        carriage.setBody(p.shape, p.phys);
        if (on) w.loco.cfg = carriage.gait(base);
        w.loco.init(&w.rig);
        w.loco.reset(w.body.state());
        plain = w.pose;
    }
    void useStairs() { stairs = true; w.loco.setHeightQuery(&stairsAt, nullptr); }
    void step(float dt, const GaitCommand& c) {
        if (on) { w.loco.cfg = carriage.gait(base); w.body.config = carriage.tune(move); }
        w.body.setCrouch(c.crouch);
        if (stairs) {
            const Vec3 p = w.body.state().pos;
            const float y = 0.5f * (stairsAt(nullptr, p.x, p.z - 0.15f) + stairsAt(nullptr, p.x, p.z + 0.15f));
            m_y = damp(m_y, y, 8.0f, dt);
            w.loco.setGroundY(m_y);
        }
        w.body.update(c.dir * (on ? carriage.stairPace() : 1.0f), c.gait, dt);
        w.loco.update(w.body.state(), dt, w.pose);
        plain = w.pose;
        if (on) carriage.update(in, w.body.state(), w.loco, dt, w.pose);
    }
private:
    float m_y = 0;
};

} // namespace pm
