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
//    * square on, the hands come up and the arms take the speed out over their
//      own length. That holds a jog: one short step back and he stands. A sprint
//      is more than arms can hold: the rest of it is a blow, and he goes back two
//      or three steps before the stick has him again;
//    * something low - a bench, a planter - stops the legs and not the chest: he
//      folds over it with his hands on its top, and then steps back;
//    * two walls in a corner: he stands and faces it, and does not dither.
//
//  All of that is the gait's: the legs step, the arms and the trunk are a layer
//  over them, and no pose is swapped for another. Knockdown::slam only gets a
//  sprint on legs that will not catch it - on ice, hurt or spent - and that is
//  the one that puts him down.
//
//      want = walls.steer(dt, me, fallen, want, gait);
//      me.update(want, gait, dt);      walls.soften(dt, me);
//      loose.shoveBody(...);  crowd.resolve(...);
//      walls.shoved(me, fall, velocityBefore, loose.lastShoveOnBody());
//      walls.met(crowd.playerInto(), crowd.playerWall());
//      gait.absorbLand(walls.blow());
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
    // ---- straight on ----
    float armReach  = 0.45f;    // m the arms work over: 3.9 m/s, a jog and no more
    float legReach  = 0.16f;    // m the knees have for it when the thing is low
    float crush     = 90.0f;    // m/s^2 of the blow itself, over the last hand's breadth
    float backFrom  = 2.20f;    // m/s: slower than that he just stands there
    float backFull  = 6.00f;    // m/s: and that is the whole of it
    float backStep[2] = { 0.16f, 0.72f };       // m he goes back, from the one to the other
    float backTime[2] = { 0.33f, 0.56f };       // s it takes him
    float backHeld  = 0.34f;    // s of the longest one that the stick has to wait; a jog never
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
    bool  goingBack() const { return m_back.on; }   // ... and off it again
    // Once per hit, 0..1: what the knees have to give (Locomotion::absorbLand).
    float blow() { const float b = m_blow; m_blow = 0.0f; return b; }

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

    // Off the thing again. The way is a curve of time, so it is as long at any
    // frame rate; whatever the feet brake of it is put back.
    struct Back {
        bool  on = false;
        Vec3  n;
        float t = 0.0f, time = 0.0f, way = 0.0f, held = 0.0f, how = 0.0f;
        float gone = 0.0f, set = 0.0f;
    };
    void  carried(const CharacterState& cs);
    void  goBack(Character& me);
    void  stepBack(float dt, Character& me);
    // 1 = below the hips, 0 = something for the chest.
    float lowness(float top) const { return 1.0f - saturate((top / m_height - 0.36f) / 0.22f); }
    void  fold(Pose& pose, float bow, float sink) const;

    const HumanRig* m_rig = nullptr;
    const std::vector<Obstacle>* m_obs = nullptr;
    const std::vector<VehicleSense>* m_cars = nullptr;
    const LooseWorld* m_loose = nullptr;
    float m_radius = 0.30f, m_height = 1.79f;

    // Flat faces within an arm's length, for the arms to stay out of.
    struct Face { Vec3 n, along; float d = 0.0f, mid = 0.0f, half = 0.0f, top = 0.0f; };
    int  faces(const Vec3& pos, Face* out, int most) const;
    void keepArms(const Vec3& pos, Pose& pose, bool busyLeft, bool busyRight) const;
    // The wrist to `to`, the elbow towards `bend`, the hand turned as it was.
    void reachTo(Pose& pose, int side, const Vec3& to, const Vec3& bend) const;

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
    Back  m_back;
    float m_came = 0.0f;            // m/s he came at the wall in front of him with
    bool  m_there = false;          // he is on it with the frame that comes
    bool  m_spent = false;          // he has been, and the stick still says the same
    Vec3  m_spentWant;
    float m_blow = 0.0f;
    float m_low = 0.0f;             // lowness of what the palms go to
    Ease  m_fold, m_sink, m_fling;  // the trunk over it, the knees, the arms off it
    int   m_flung = 0;              // which arm goes higher, turn about
};

} // namespace pm
