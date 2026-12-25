// =============================================================================
//  Brush.h - meeting somebody on foot, as it looks.
//
//  BodyContact keeps two bodies out of each other by moving their roots. This
//  is what the bodies themselves do about it, a layer over the finished gait:
//
//    * about to pass close by: the near shoulder goes back before they are
//      level, and the arm on that side is drawn in along the hip;
//    * bumped: the shoulder that was met gives way at once, the trunk goes
//      with it, the head comes round to see who it was, and the feet are asked
//      for a step out of the way;
//    * walking straight into somebody: the hands come up and the palms land on
//      the other one's body, wherever its skin is this frame, and hold him off;
//    * standing packed: the arm between them is folded in front of the belly.
//
//  Both people react, the lighter one more. Nothing here moves a root: a step
//  is a velocity handed to the controller (push), and the gait takes it with
//  its own plants, so soles do not slide. The feet of the pose are left where
//  the gait has them; the legs are solved again under the hips.
//
//      for (everybody) body[i] = { &brush, &rig, &pose, vel, want, mass, off };
//      brushAll(body, n, dt);              // after the gait and the fists
//      ...
//      ctrl.update(...);  ctrl.addImpulse(brush.push(dt, ctrl.state().velocity));
//
//  A hard hit is Knockdown's: while it owns the body say `off`, and what is
//  left of the layer fades out over the fall. No allocation.
//
//  A foot is only ever moved in the air. One that stands in somebody's way, or
//  would land on somebody's foot, is lifted and set down beside, and stays
//  there until the gait picks it up itself.
// =============================================================================
#pragma once
#include <cstdint>
#include "BodyShape.h"

namespace pm {

struct BrushConfig {
    float early     = 0.62f;    // s before they are level that a shoulder starts back
    float passTurn  = 0.62f;    // rad of the trunk for somebody who has to squeeze by
    float room      = 0.11f;    // m wanted between two people passing
    float bumpTurn  = 0.60f;    // rad at most from a bump: 34 degrees
    float handsFrom = 0.72f;    // s before the bodies meet that the hands come up
    float tackle    = 3.60f;    // m/s: a faster meeting belongs to Knockdown
    float stepMax   = 0.42f;    // m, the longest step asked for
    float lookTime  = 1.10f;    // s of looking at whoever it was
};

class Brush {
public:
    void init(const HumanRig* rig);
    void reset();

    // The velocity to add to the controller this frame: the step out of the
    // way, and the hands holding off whoever they are on. Call after
    // Character::update with the velocity it came to.
    Vec3 push(float dt, const Vec3& vel);
    bool stepping() const { return m_stepT < m_stepDur; }
    // A shove dealt with elsewhere (Crowd::pushes) as this body feels it: the
    // shoulder at `at` gives, the trunk goes along `n`, the eyes go to `face`.
    // `dv`: what it did to the speed, m/s.
    void jolt(const Pose& pose, const Vec3& at, const Vec3& n, float dv, const Vec3& face);

    // How hard they were bumped this frame, m/s of closing speed; 0 = not.
    // For a voice, a flinch, the health of a toe.
    float bumped() const { return m_bumped; }

    // Guns, wheels, ledges: these hands are not to be used.
    void setHandsBusy(bool left, bool right) { m_busy[0] = left; m_busy[1] = right; }

    float turn() const { return m_turn.v; }             // rad, trunk over the gait
    float palm(int side) const { return m_palm[side].v; } // 0..1 on the way to a body
    bool  active() const { return m_awake; }

    BrushConfig cfg;

private:
    friend void brushAll(struct BrushBody* body, int n, float dt);

    // Critically damped and solved exactly: the same curve at any frame rate.
    struct Ease {
        float v = 0.0f, dv = 0.0f;
        void step(float target, float w, float dt);
    };
    struct Known {                      // somebody close, remembered between frames
        const Brush* who = nullptr;
        float side = 0.0f;              // which way round, decided once
        float give = 0.0f;              // which way my trunk turns for them
        float cool = 0.0f;              // s until the same touch counts again
        float felt = 0.0f;              // s they are still known to be there, seen or not
        float wait = 0.0f;              // s until another step because of them
        float seen = 0.0f;              // s since they were last near
    };
    struct Foot {                       // how far the drawn foot is from the gait's
        Vec3  off, from, to;            // world, flat, m
        float t = 1.0f, dur = 0.0f;     // a step of its own
        Vec3  ankle, ball, went;        // the gait's, last frame
        bool  known = false, air = false;
        Vec3  shove;                    // out of whoever's leg it is in
    };
    struct Want {                       // gathered from every neighbour this frame
        float turn = 0.0f, shrug[2] = { 0, 0 }, fold[2] = { 0, 0 }, tuck[2] = { 0, 0 };
        float palm[2] = { 0, 0 };
        int   on = -1;                  // whose body the palms go to
        Vec3  onWay;                    // my way to it, flat, unit
        float onSpeed = 0.0f;           // m/s we close at
        float brake = 1.0e9f;           // m/s, the closing speed the arms allow
        Vec3  brakeDir;
        float brakeOther = 0.0f;        // that body's own speed along it
    };

    Known& know(const Brush* who);
    void tick(float dt, bool off);
    void meet(const struct BrushBody& me, const struct BrushBody& he, int heIs,
              const BodyShape& mine, const BodyShape& his);
    // Something met this body: at a point, pushing along n, closing at speed.
    void bump(const struct BrushBody& me, const struct BrushBody& by, const Vec3& at,
              const Vec3& n, float speed, float soft);
    void askStep(const Vec3& way);
    void moveFoot(int side, const Vec3& by);
    void feet(const Pose& pose, float dt, float speed);
    void feetClear(const BodyShape& mine, const BodyShape& his, const Vec3& closing, float dt);
    void ease(const struct BrushBody& me, float dt);
    void trunk(Pose& pose);
    void legs(Pose& pose, const Vec3* ankle, const Quat* foot, const Vec3* knee) const;
    void arms(const struct BrushBody& me, const struct BrushBody* on, const BodyShape* his, float dt);
    void clear(Pose& pose, const BodyShape* const* his, int n, float dt);

    const HumanRig* m_rig = nullptr;
    float m_k = 1.0f;
    bool  m_awake = false;
    bool  m_busy[2] = { false, false };
    float m_on = 1.0f;                  // 0 while somebody else owns the body

    Ease  m_turn, m_lean, m_side, m_sway[2];    // lean forward, to the right; hips, m, right and forward
    Ease  m_shrug[2], m_fold[2], m_tuck[2], m_palm[2], m_look, m_lookW;
    Vec3  m_palmAt[2], m_palmN[2];      // where the palms are, from the shoulder, yaw frame
    bool  m_palmSet[2] = { false, false };

    static constexpr int kKnown = 6;
    Known m_known[kKnown];
    Want  m_want;

    Foot  m_foot[2];
    Vec3  m_elbowOff[2], m_wristOff[2]; // where clear() left the arms, yaw frame

    Vec3  m_stepWay;                    // metres
    float m_stepDone = 0.0f;
    float m_stepT = 1.0f, m_stepDur = 0.0f;
    float m_lookT = 0.0f;
    Vec3  m_lookAt;
    const Brush* m_lookWho = nullptr;
    float m_bumped = 0.0f;
};

struct BrushBody {
    Brush*          brush = nullptr;    // null: only somebody to be met (a child, a guest)
    const HumanRig* rig = nullptr;
    Pose*           pose = nullptr;     // world transforms valid, before and after
    Vec3            vel;                // the root's, m/s
    Vec3            want;               // m/s asked of the legs: somebody blocked still pushes
    float           mass = kRefMass;
    bool            off = false;        // staggering, falling, lying, seated
    bool            upright = false;    // ... but on their feet: the others still see them
    bool            blind = false;      // does not see it coming; touched, he feels it
    bool            shoves = false;     // walks on into people: the arms do not stop him short
};

// The whole pass over everybody. Costs a distance check for people with nobody
// near.
void brushAll(BrushBody* body, int n, float dt);

} // namespace pm
