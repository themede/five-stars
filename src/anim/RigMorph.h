// =============================================================================
//  RigMorph.h - a person who changes size while they stand there.
//
//  A slider for the stature, a child growing up, one person turning into
//  another: the plan of a rig that is in use goes from where it is to another
//  plan in a given time, and the pose on it goes along. Nothing jumps:
//
//    * every bone keeps its rotation; only its length changes;
//    * a foot that stands stays on its spot, and the hips rise as the legs
//      under them grow; one who lies stays on the floor, one who sits on the
//      seat (say so: `seated`). Hands go where the arms take them: a pose that
//      holds something is better made afresh with transferPose() from its own
//      rig than carried along here;
//    * asked for something else half way, it turns off smoothly from the plan
//      and the speed it has, so a slider may call to() every frame.
//
//      RigMorph m;
//      m.to(rig, planFor(older), 2.0f);           // two seconds
//      every frame, after the pose is made or instead of making one:
//          if (m.active()) m.step(dt, rig, pose, groundY);
//
//  step() rebuilds the rig in place (same bones, same addresses) and refits the
//  pose. Nothing is allocated after the first to() on a rig.
//
//  Who copied lengths out of the rig finds out by HumanRig::version, see
//  Skeleton.h; nobody has to be told. Two things to keep in mind:
//    * a simulated body (ragdoll) has its capsules and masses made for one
//      size: let it lie, and go on when the pose is animated again;
//    * the skinning needs the new plan too, which it has: rig.plan.
// =============================================================================
#pragma once
#include "Skeleton.h"

namespace pm {

// Everything in a plan, `t` of the way from one to the other. Between two
// people there is always a person, so any t in 0..1 gives a sound rig.
BodyPlan blendPlans(const BodyPlan& a, const BodyPlan& b, float t);

class RigMorph {
public:
    // Start (or turn) towards `plan`, to be there in `seconds`. 0 = next step.
    void to(const HumanRig& rig, const BodyPlan& plan, float seconds);

    // Moves the rig by one frame and the pose with it, world transforms and all. `seated`: the hips are held by a seat
    // and stay, not the feet. False once the plan is reached.
    bool step(float dt, HumanRig& rig, Pose& pose, float groundY = 0.0f, bool seated = false);

    // The same without a pose: a rig whose pose is written afresh every frame
    // anyway (a walker) needs nothing more.
    bool step(float dt, HumanRig& rig);

    bool active() const { return m_active; }
    // Leave the rig as it is now.
    void stop() { m_active = false; }
    const BodyPlan& target() const { return m_to; }
    float progress() const { return m_active ? m_t / m_time : 1.0f; }

private:
    bool advance(float dt, BodyPlan& now);

    BodyPlan m_from, m_to;
    BodyPlan m_speed;              // how fast each number was changing at m_from, per second
    HumanRig m_was;                // the rig of the frame before, for the pose
    uint64_t m_made = 0;           // version of the rig as the last step left it
    float m_time = 1.0f, m_t = 0.0f;
    bool  m_active = false;
};

} // namespace pm
