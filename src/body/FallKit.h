// =============================================================================
//  FallKit.h - what the falling behaviours share.
//
//  FallReact, AirReact and Tumble all say the same kind of thing to the
//  muscles, so they say it with the same words: a pose in angles a person
//  would name, the side of the trunk the ground is on, how long until it gets
//  there, and a memory of what each part took on landing. Hands and feet that
//  have an exact place to go to are sent there with BodyGoal::reach.
//
//  Signs, on this rig (left is -X, limbs hang along local -Y): a forward swing
//  of a limb is a negative turn about X, a trunk leaning forward a positive
//  one; the elbow folds towards local +Z, the knee towards -Z; the palm faces
//  the thigh.
// =============================================================================
#pragma once
#include <vector>
#include "BodyTypes.h"

namespace pm {

namespace fallkit {

constexpr float kGravity = 9.81f;

// A critically damped spring taken to its exact answer after dt. Spring1's own
// step is an explicit one: at 30 frames a second and 5 Hz it runs away.
inline float settle(Spring1& s, float target, float freq, float dt) {
    const float w = TWO_PI * freq, e = s.value - target, b = s.vel + w * e, k = std::exp(-w * dt);
    s.value = target + (e + b * dt) * k;
    s.vel = (s.vel - w * b * dt) * k;
    return s.value;
}

// A pose in angles, radians. All zero is the bind pose: standing, arms down.
struct Shape {
    float bend = 0.0f;               // trunk forward (+) / arched back (-)
    float lean = 0.0f;               // trunk to its left (+) / right (-)
    float twist = 0.0f;              // shoulders turned to the right (+)
    float nod = 0.0f;                // chin to chest (+), face up (-)
    float turn = 0.0f;               // face to the right (+)
    float tip = 0.0f;                // ear to the left shoulder (+)
    float raise[2]  = { 0, 0 };      // arm forward and up
    float spread[2] = { 0, 0 };      // arm out to its side
    float roll[2]   = { 0, 0 };      // arm turned inwards about itself
    float elbow[2]  = { 0, 0 };
    float hip[2]    = { 0, 0 };      // thigh forward and up
    float splay[2]  = { 0, 0 };      // thigh out to its side
    float knee[2]   = { 0, 0 };
    float ankle[2]  = { 0, 0 };      // toes down (+)
    float turnout[2] = { 0, 0 };     // the toes away from the middle (+), from the hip
};
Shape mix(const Shape& a, const Shape& b, float t);
void  addScaled(Shape& sum, const Shape& s, float w);
void  writeShape(const Shape& s, const HumanRig& rig, Pose& pose);

// The joints as they are, eased towards a pose. A muscle that has not reacted
// yet holds what it was holding, so this starts from the sense, not from bind.
class Ease {
public:
    void begin(const HumanRig& rig, const BodySense& s);
    // `rate` in 1/s: how fast the wish itself moves. Same at any frame rate.
    void towards(const Pose& want, float rate, float dt);
    void write(Pose& out) const;
    bool ready() const { return !m_rot.empty(); }
private:
    std::vector<Quat> m_rot;
};

// The whole body as a pose, from the sixteen parts: for whoever wants to carry
// on from where the physics is with a path of their own.
void poseFromSense(const HumanRig& rig, const BodySense& s, Pose& out);

// A seed as it comes (1, 2, 3 ...) starts the generators below all in the same
// place, and a crowd of neighbours would all fall alike.
inline uint32_t mixSeed(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x ? x : 1u;
}

// An ankle bends up by some 35 degrees and no further: a foot that would have
// to stay flat under a shin leaning more than that comes up on its ball. For
// any pose made with the feet planted (the end of a roll, a deep crouch); one
// that is already possible is left alone.
// The foot has no toes to the physics: one that stands on its tip is lifted
// until the tip is on the ground, which is what `s` is asked for.
void freeHeels(const HumanRig& rig, const BodySense& s, Pose& p, float most = 0.55f);

// A chin comes down to the chest at about 50 degrees. A pose that asks for more
// makes the neck of a real body fight its own stop, and lose.
void easeNeck(const HumanRig& rig, Pose& p, float most = 0.80f);

// The same for the back: about 70 degrees from the pelvis to the shoulders.
// What is too much goes to the end that is off the ground, so that the end the
// body is rolling on stays where the pose has it.
void easeTrunk(const HumanRig& rig, const BodySense& s, Pose& p, float most = 1.14f);

// A thigh comes up to the belly at about 120 degrees; for more than that the
// pelvis tips under and the back rounds, as in anyone who squats down low.
void easeHips(const HumanRig& rig, Pose& p, float most = 2.02f);

// A knee folds to about 140 degrees, then the calf is against the thigh. Sitting
// deeper than that on its heels the body is lifted by what is missing; a leg in
// the air opens instead.
void easeKnees(const HumanRig& rig, const BodySense& s, Pose& p, float most = 2.36f);

// All of them, in the order they depend on each other.
void withinReason(const HumanRig& rig, const BodySense& s, Pose& p);

// The ground to give a RollPath as its lowest: the lowest along the way. It
// takes this for ground everywhere and only what is higher from the world, so
// downhill the ground right here would leave its feet standing in the air.
float lowestAlong(const BodySense& s, const Vec3& dir);

// Where the shoulder joint is and how it moves, from the chest part itself.
Vec3 shoulderPos(const HumanRig& rig, const BodySense& s, int side);
Vec3 shoulderVel(const HumanRig& rig, const BodySense& s, int side);
Vec3 hipPos(const HumanRig& rig, const BodySense& s, int side);
float armLength(const HumanRig& rig);    // shoulder to wrist

// The ground under a point: a ray down through the world if there is one,
// else the plane the sense carries.
float groundUnder(const BodySense& s, const Vec3& p, Vec3* normal = nullptr);

// Which side of the trunk is going to meet the ground, in the chest's own
// frame: x to the right, y out of the front. Length 0..1 is how sure that is.
struct Side2 { float x = 0.0f, z = 0.0f; };
Side2 groundSide(const BodySense& s, float ahead);

// Seconds until the shoulders arrive, for a body still turning over its feet
// as well as for one in the air.
float timeToChest(const BodySense& s);

// How far from upright the trunk is, rad.
inline float tiltOf(const BodySense& s) { return std::acos(clampf(s.up.y, -1.0f, 1.0f)); }

// What the person can still do, 0..1: health, breath.
float ability(const BodySense& s);

} // namespace fallkit

// ---------------------------------------------------------------------------
//  What a landing did to each part. Whoever owns the wounds reads it when the
//  body has come to rest (or at any moment before).
// ---------------------------------------------------------------------------
struct ImpactLog {
    float impulse[kPartCount];       // N s, all of it so far
    float speed[kPartCount];         // m/s into the surface, the worst
    float first[kPartCount];         // s since the fall began, -1 = never touched
    float energy[kPartCount];        // J the part soaked up, for hitBlunt()
    float clock = 0.0f;
    ImpactLog() { reset(); }
    void  reset();
    void  add(const BodySense& s, float dt);
    void  merge(const ImpactLog& o);
    float worstSpeed() const;
    // Which part took the most energy, and which one arrived first.
    Part  worst() const;
    Part  earliest() const;
};

} // namespace pm
