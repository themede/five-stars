// =============================================================================
//  Jumper.h - leaving the ground, and coming back to it.
//
//  Character owns XZ and snaps Y to the ground (or to whatever is floating it).
//  Swimmer owns Y in the water. Knockdown owns a body that has lost its feet.
//  Nothing owned the hop. Space on land did nothing; Space in the water is a
//  kick; Space in the car is the handbrake. This is the missing vertical.
//
//  The model is a jump, not a fly:
//
//    * Takeoff is an impulse along the ground normal. On the flat that is
//      world-up and height is v^2 / 2g. On a slope the same push has an XZ
//      leftover and a shorter apex, because the legs pushed the ground they
//      were standing on, not the sky. A heavy body jumps lower because the
//      same legs push more mass (Physique::strengthPerKg).
//    * In the air the legs cannot push. XZ still belongs to Character, but
//      acceleration is scaled down - that is air control, not a second jump.
//    * Landing is when the feet meet the ground they left, or a higher or
//      lower one. The impact is the speed into the plane, not world-Y, and
//      the tangent is kept: a drop onto a slope leaves you running downhill.
//    * Walking off a drop is the same machine with a zero takeoff. Character
//      used to teleport down the moment the bed fell away.
//
//  Height is written through Character::setFloating, the same door the
//  swimmer uses. The two never run on the same body in the same frame: the
//  caller keeps the water and the hop apart.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "Character.h"
#include "Physique.h"

namespace pm {

struct JumpConfig {
    float takeoff     = 3.55f;    // standing vy, m/s. apex = v^2 / 2g ~ 0.64 m
    float gravity     = 9.81f;
    float coyote      = 0.10f;    // seconds after leaving a ledge
    float buffer      = 0.20f;    // press slightly early still fires
    float runBoost    = 0.14f;    // extra takeoff from a sprint, as a fraction
    float airSpeed    = 1.00f;    // keep the horizontal speed you took off with
    float airAccel    = 0.28f;    // how much Character can still steer
    float airTurn     = 0.50f;
    float stepOff     = 0.14f;    // a drop bigger than this is not a slope, m
    float stepDown    = 0.36f;    // ... and up to this one it is a stair: the leg just reaches down
    float sureDrop    = 2.30f;    // m below its start a jump always ends on the feet
    float sureTime    = 1.00f;    // s after a landing in which nothing trips him
    float landHard    = 7.00f;    // |vy| that is a hard landing, m/s
    float landHurt    = 5.60f;    // |vy| that begins to bruise, m/s: a drop of 1.6 m
    float windup      = 0.00f;    // s a standing body bends its knees first; a run never waits
};

struct JumpState {
    bool  airborne = false;
    float height   = 0.0f;        // feet above the ground they will meet
    float vy       = 0.0f;
    float airTime  = 0.0f;
    float apex     = 0.0f;        // max height this hop, metres
    float landVy   = 0.0f;        // impact speed, 0 if this frame is not a land
    bool  landed   = false;       // true the frame the feet met the ground
    bool  tookOff  = false;       // true the frame the impulse was applied
    bool  falling  = false;       // airborne with no jump this hop (a drop)
    float windup   = 0.0f;        // 0..1, how far down the knees are before a standing jump
};

struct JumpInput {
    bool pressed = false;         // edge: the hop is a tap, not a hold
};

class Jumper {
public:
    void init();
    void reset();
    void setBody(const Physique& p);
    const Physique& body() const { return m_phys; }

    // Runs after the swimmer (or anything else that writes ground height) and
    // before Character::update, so the controller writes the height we own.
    void update(float dt, Character& body, const JumpInput& in);

    // Drop the hop without landing. A knockdown or a swim has taken the body;
    // leaving floating latched would fight them for the height.
    void cancel(Character* body = nullptr);

    bool  airborne() const { return m_st.airborne; }
    // The last landing was off a jump and not off a step into nothing.
    bool  jumped() const { return m_own; }
    bool  hardLand() const { return m_st.landed && -m_st.landVy >= cfg.landHard; }
    const JumpState& state() const { return m_st; }

    // Three things a landing can be. Up to absorbSpeed() the feet catch it; over
    // that the next strides are short (landingEffort), and only over giveWay() do
    // the legs fold. A jump the body made itself is never more than the first on
    // dry ground: landing on your own feet is not an accident.
    float giveWay(float grip, float limp, float horizSpeed, bool jumped = true) const;
    // What Character::absorbLand should hear of a landing at `impactVy`, m/s down.
    float landingEffort(float impactVy) const;

    // How fast a landing these shoes and this limp can catch, m/s into
    // the plane. A standing hop is under this on dry ground; the same
    // hop on ice, or a metre drop, is not. Horizontal leftover shrinks
    // it because the feet are already busy keeping you up.
    float absorbSpeed(float grip, float limp, float horizSpeed) const;

    // Standing takeoff for this body, before the run bonus. Tests use it to
    // predict the apex from v^2 / 2g.
    float takeoffSpeed() const;

    // Continuous apex for a takeoff of `v` under `g`. The integrator is close.
    static float apexOf(float v, float g);

    JumpConfig cfg;

private:
    void beginAir(float y, float vy, bool jumped);
    void applyAir(Character& body, float y);

    Physique  m_phys;
    JumpState m_st;
    bool  m_air = false;
    float m_y = 0.0f;
    float m_vy = 0.0f;
    float m_buffer = 0.0f;
    float m_coyote = 0.0f;
    float m_apex = 0.0f;
    float m_airTime = 0.0f;
    bool  m_jumped = false, m_own = false;
    float m_bend = 0.0f;          // s of the wind-up already done
    bool  m_bending = false;
};

} // namespace pm
