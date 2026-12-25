// =============================================================================
//  FallBody.h - somebody else carries the body while it is off its feet.
//
//  Knockdown decides that a person falls and with what push; the pose of the
//  fall itself is a pendulum. Whoever has something better (the sixteen parts
//  of src/body/BodyDirector) is given the body for as long as it lies between
//  "the feet are gone" and "he stands again". Knockdown stays the one the rest
//  of the game talks to: phase, tilt and landing are asked of it as before.
//
//      fall.setFallBody(&body);      // null: the pendulum, as always
//
//  take() may say no (too far away, too many of them already), and then this
//  fall is the pendulum's.
// =============================================================================
#pragma once
#include <cstdint>
#include "Skeleton.h"
#include "../game/Character.h"

namespace pm {

enum class FallPhase;            // Knockdown.h

// What took the feet away.
struct FallStart {
    enum class Kind : uint8_t {
        Blow,                   // knocked over
        Trip,                   // a foot was held back
        Slip,                   // the feet ran on ahead
        Race                    // a stagger that was lost: no new push, he is falling already
    } kind = Kind::Blow;
    Vec3  dv;                   // m/s the blow is worth to the whole body, flat; Trip, Slip, Race: zero
    float height = 1.0f;        // m above the feet where it came in
    float strength = 1.0f;      // Trip, Slip
};

class FallBody {
public:
    virtual ~FallBody() = default;
    // Every frame carry() is not called: the finished pose, for the speeds in it.
    virtual void watch(float dt, const Character& body, const Pose& pose) = 0;
    virtual bool take(const FallStart& why, Character& body, const Pose& pose) = 0;
    // A frame of it: moves the controller, writes the pose. Falling, Down,
    // Rising; None is "he stands, the gait may have him".
    virtual FallPhase carry(float dt, Character& body, Pose& pose) = 0;
    // Meanwhile: hit again; stay down (every frame it is wanted); let go at once.
    virtual void push(Character& body, const Vec3& dv, float height) = 0;
    virtual void stayDown() = 0;
    virtual void hurry(bool) {}                     // he wants to be up: no lying about
    virtual void drop() = 0;
    virtual float fallTilt() const = 0;             // rad from upright
    virtual float risen() const = 0;                // 0..1
    virtual bool  landedAt(float& speed) = 0;       // true once for each arrival, m/s
};

} // namespace pm
