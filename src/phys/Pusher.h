// =============================================================================
//  Pusher.h - a person among loose things: walks into them, stands on them.
//
//  The game says where a person wants to go; this says where they get to. The
//  person is an upright rod that never tips, with a person's weight, moved by
//  legs that have so much strength and so much grip on what is under them.
//
//    * Walking into a thing shares the person's momentum with it, and leaning
//      on it is the legs' force: an empty box goes along at walking pace, a
//      full crate at half of it, a safe not at all. The heavier the push, the
//      slower the steps. On ice the feet slip before the crate moves.
//    * Standing on a thing puts the person's weight on it at their feet, as a
//      force and not as a contact: a cardboard box under seventy-five kilos
//      never has to be balanced against them by the solver, so it does not
//      buzz, and there is nothing to throw anybody off it.
//    * What is under the feet carries them, turning and all, as far as the
//      soles grip, and takes the other end of every step they make.
//    * The knees are a spring: a landing is a second's worth of softness and
//      a load on what was landed on, not a hammer.
//
//  It is not a body in the solver: a body there pushes with whatever force it
//  takes, and people do not.
// =============================================================================
#pragma once
#include "Prop.h"

namespace pm {

class Hold;

struct PusherSpec {
    float mass = 75.0f;             // kg
    float radius = 0.25f;
    float height = 1.75f;
    float push = 400.0f;            // N the legs put into a thing in the way (see HoldSpec)
    PhysMat sole = PhysMat::Rubber;
    float step = 0.30f;             // m: a kerb this high is a step, not a wall
    float stepLoose = 0.20f;        // m: the same for a light thing; what weighs 25 kg is a step like any other
};

class Pusher : public PhysStepHook {
public:
    ~Pusher() override { shutdown(); }
    // `feet`: the point on the ground between them.
    void init(PropWorld& props, const Vec3& feet, const PusherSpec& spec = PusherSpec());
    void shutdown();
    void place(const Vec3& feet);           // put there, at rest

    Vec3 want;                              // m/s along the ground, relative to what they stand on
    void jump(float speed);                 // m/s up; only from the ground
    // What they carry: its weight comes on their legs, and it is not in their way.
    void setHold(const Hold* h) { m_hold = h; }

    Vec3 feet() const { return Vec3(m_x.x, m_x.y + m_crouch, m_x.z); }
    Vec3 feet(float alpha) const { return lerp(m_px, feet(), saturate(alpha)); }    // for drawing, see Prop.h
    Vec3 vel() const { return m_v; }
    float crouch() const { return m_crouch; }               // m the knees are bent
    bool grounded() const { return m_grounded; }
    PropHandle standingOn() const { return m_props->ofBody(m_under); }
    Vec3 carried() const { return m_carry; }                // m/s of what is under them
    float carriedYaw() const { return m_carryYaw; }         // rad it has turned them, in all
    float pushing() const { return m_push; }                // N on what is in the way, smoothed
    float blow() const { return m_blow; }                   // N s, the hardest hit since last asked, a hard landing too
    void clearBlow() { m_blow = 0.0f; }

    void beforeStep(float dt) override;
    void afterStep(float) override {}

    static constexpr float kDeepest = 0.5f;     // m the knees bend

    PusherSpec spec;

private:
    struct Under {
        bool  ok = false;
        float y = 0.0f;
        Vec3  at;                           // where the weight goes
        int   body = -1;
        uint8_t material = 0;
    };
    void findNear();
    int  inHands() const;                   // body carried, which is not in their way; what is dragged is
    Under probe() const;
    float stepOf(const RigidBody& b) const;
    bool canStandOn(const RigidBody& b) const;
    void standOn(const Under& u, const Vec3& force, float dt);
    void meetBodies(const Under& u, float dt);
    void meetWalls(float dt);

    PropWorld* m_props = nullptr;
    const Hold* m_hold = nullptr;
    Vec3  m_x;                              // feet, as if the knees were straight
    Vec3  m_px;                             // where feet() was a step ago
    Vec3  m_v;
    float m_crouch = 0.0f;
    bool  m_grounded = false;
    int   m_under = -1;                     // body stood on
    PropHandle m_underProp;                 // whose it was: bodies change hands
    Vec3  m_carry;
    float m_carryYaw = 0.0f;
    float m_push = 0.0f, m_blow = 0.0f;
    float m_spring = 0.0f;                  // N still to be put down after a jump
    float m_springT = 0.0f;
    float m_stride = 0.0f;                  // m since the last footfall
    float m_leg = 0.0f;                     // N s the leg in the air has left to kick with
    int   m_tick = 0;
    std::vector<int> m_near;                // bodies close enough to matter, looked for 30 times a second
    std::vector<int> m_walls;
    int   m_wasHeld = -1;
    bool  m_wasDrag = false;
    float m_reach = 0.0f;                   // m from what they drag, at most: arms are that long
    PropHandle m_skipProp;
    int   m_skip = -1;                      // just let go of: passes through until clear
    // What the thing underfoot was last loaded with, so that it can sleep
    // under someone who stands still.
    Vec3  m_loadAt;
    float m_load = 0.0f;
};

} // namespace pm
