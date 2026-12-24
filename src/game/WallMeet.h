// =============================================================================
//  WallMeet.h - the player and whatever does not get out of the way.
//
//  Collision only keeps a body out of a wall; what the body does about it is
//  here, and steering comes first:
//
//    * a wall met at an angle turns the way he is going along itself, a little
//      before he is on it, so the speed is kept and nothing is hit;
//    * a pole, a bollard, a bench end, the corner of a house - a thing whose
//      edge is within a step - is gone round;
//    * square on, the hands come up, the palms land on the wall and the arms
//      take the speed out over the last hand's breadth. Control is never lost;
//    * two walls in a corner: he stands and faces it, and does not dither.
//
//  Only what is left of the speed at the skin goes to Knockdown::slam, and only
//  a sprint has enough left.
//
//      want = walls.steer(dt, me, fallen, want, gait);
//      me.update(want, gait, dt);      walls.soften(dt, me);
//      loose.shoveBody(...);  crowd.resolve(...);
//      walls.shoved(me, fall, velocityBefore, loose.lastShoveOnBody());
//      walls.met(crowd.playerInto(), crowd.playerWall());
//      ... gait or fall ...            walls.layer(dt, me.state(), pose, off, busyL, busyR);
//
//  Things light enough to be pushed are left alone: they give way by themselves.
//  Nobody in the crowd needs this, they walk round things on their own.
// =============================================================================
#pragma once
#include <vector>
#include "Crowd.h"

namespace pm {

class LooseWorld;

struct WallMeetConfig {
    float ahead     = 0.38f;    // s of his own way that he sees coming
    float aheadMin  = 0.14f;    // m, at any speed
    float squareSin = 0.36f;    // closer to the normal than this he stands: 21 degrees
    float roundStep = 0.80f;    // m aside that is still "round it" and not "along it"
    float standOff  = 0.07f;    // m between the skin and the wall he stops at
    float armBrake  = 17.0f;    // m/s^2 two arms take out of a run
    float palmsFrom = 1.60f;    // m/s: slower than that nobody puts his hands up
    float palmsTime = 0.26f;    // s before the wall they start
    float palmsHold = 0.30f;    // s they stay on it
    float pushMass  = 70.0f;    // kg: a lighter loose thing is pushed, not avoided
};

class WallMeet {
public:
    void init(const HumanRig* rig) { m_rig = rig; reset(); }
    void setBody(const Physique& p) { m_radius = p.radius(); m_height = p.height; }
    void setWorld(const std::vector<Obstacle>* obstacles, const std::vector<VehicleSense>* cars,
                  const LooseWorld* loose = nullptr) {
        m_obs = obstacles; m_cars = cars; m_loose = loose;
    }
    void reset();

    // What the legs are told instead of `want`. `off`: something else has the
    // body (a fall, a car, the water) - then it is `want`, untouched.
    Vec3 steer(float dt, const Character& me, bool off, const Vec3& want, int& gait);
    // After Character::update: the arms take the speed out before the wall does.
    void soften(float dt, Character& me);
    // The push a loose thing gave him back. Running into it himself is a wall;
    // only what the thing brought along is a blow.
    void shoved(Character& me, Knockdown& fall, const Vec3& vel, const Vec3& push);
    // The speed the world took out of him this frame, and which way it faces.
    void met(float into, const Vec3& normal);
    // Over the finished pose of the gait.
    void layer(float dt, const CharacterState& cs, Pose& pose, bool off, bool busyLeft, bool busyRight);

    bool  bracing() const { return m_square; }
    float palms() const { return m_palm.v; }        // 0..1 on the way to the wall

    WallMeetConfig cfg;

private:
    // Critically damped, solved exactly: the same curve at any frame rate.
    struct Ease {
        float v = 0.0f, dv = 0.0f;
        void step(float target, float w, float dt);
    };
    // The first thing in the way along a direction, in its own frame.
    struct Hit {
        bool  ok = false;
        float t = 0.0f;             // m until the skins meet, 0 = on it
        Vec3  n, along;             // out of it; one way along its face
        float plus = 0.0f, minus = 0.0f;    // m to pass its edge that way, and the other
        float toFace = 0.0f;        // m from the skin to the face, square on
        Vec3  mid;                  // the middle of the box, and half its face
        float half = 0.0f, top = 0.0f;
        const void* what = nullptr;
    };
    Hit  first(const Vec3& pos, const Vec3& dir, float reach) const;
    void box(const Vec3& pos, const Vec3& dir, float reach, const Vec3& c, const Vec3& u, float hu,
             float hv, float top, const void* what, Hit& best) const;

    const HumanRig* m_rig = nullptr;
    const std::vector<Obstacle>* m_obs = nullptr;
    const std::vector<VehicleSense>* m_cars = nullptr;
    const LooseWorld* m_loose = nullptr;
    float m_radius = 0.30f, m_height = 1.79f;

    // Flat faces within an arm's length, for the arms to stay out of.
    struct Face { Vec3 n, along; float d = 0.0f, mid = 0.0f, half = 0.0f, top = 0.0f; };
    int  faces(const Vec3& pos, Face* out, int most) const;
    void keepArms(const Vec3& pos, Pose& pose, bool busyLeft, bool busyRight) const;

    Hit   m_wall, m_wall2;          // what he is about to be on, this frame; and the other one of a corner
    bool  m_square = false;         // ... and he is standing up to it
    bool  m_corner = false;
    Vec3  m_cornerWant;
    const void* m_roundWhat = nullptr;
    float m_roundSide = 0.0f, m_roundT = 0.0f;
    bool  m_hands = false;
    float m_hold = 0.0f;
    Vec3  m_palmN;                  // the wall the palms are on
    float m_palmD = 0.0f, m_palmTop = 9.0f;
    Ease  m_palm, m_bow;
    bool  m_off = true;
};

} // namespace pm
