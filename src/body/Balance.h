// =============================================================================
//  Balance.h - staying up: steps after the falling body, arms, a wall to hold.
//
//  A blow starts the same race Knockdown runs (BalanceRace): the centre of mass
//  gets away from the feet and the feet run to get back underneath it. There it
//  is one support point sliding along the ground; here two real feet have to
//  buy the same ground in steps. The free foot swings to where the race will
//  have its support when the foot arrives, each step longer than the last, and
//  what the steps cannot cover shows in the trunk (folding at the hips) and in
//  the arms (swung round the way the body is turning, which takes the turn out
//  of the legs). The race decides who wins, so a person near the camera and a
//  person far away go down from the same shove.
//
//  A wall, a rail, a car in reach changes the race: a hand on it pushes, and
//  what it pushes is taken off the speed. A flat wall can only be pushed, a
//  rail can be held. A grip asked for more than it has lets go.
//
//      StepRace   the feet, the arms, the hands: shared with Stumble
//      Balance    a blow -> StepRace -> on its feet again, or BodyMode::Fall
// =============================================================================
#pragma once
#include "BodyTypes.h"
#include "BalancePose.h"
#include "../anim/Knockdown.h"

namespace pm {

// Something to hold that is not in the static world: a parked car's side, a
// door, another person. A turned box, moving at `vel`.
struct GrabBox {
    Vec3 c, h;
    Quat q = Quat::identity();
    Vec3 vel;
};

class StepRace {
public:
    enum class Style : uint8_t { Shove, Trip, Drop, Slip };
    enum class State : uint8_t { Off, Racing, Gathering, Standing, Lost };

    void init(const HumanRig& rig, const Physique& phys, uint32_t seed);

    // `dir` flat and unit: where the centre of mass is going. `speed`: how fast
    // it leaves the feet. `carry`: what the body was doing anyway (a walk).
    void start(const BodySense& s, const Vec3& dir, float speed, const Vec3& carry, Style style);
    // One frame. Fills the goal; false once the race is lost.
    bool update(const BodySense& s, float dt, BodyGoal& goal);

    // Keep a foot where it is for a while: caught on an edge, still sliding.
    void holdFoot(int side, float seconds);
    // The same with the sole running away over ice, m/s.
    void slideFoot(int side, const Vec3& vel, float seconds);
    // A leg reaching for a floor lower than it thought.
    void reachDown(int side, const Vec3& to, float seconds);
    // The next step is this foot's, over at least this much height.
    void firstStep(int side, float clear) { m_first = side; m_firstClear = clear; }
    // ... and it comes down beyond this point.
    void stepOver(const Vec3& edge) { m_overAt = edge; m_overOn = true; }
    void setLook(const Vec3& at, float seconds) { m_lookAt = at; m_lookT = seconds; }

    // Nobody has to follow the plan with muscles (body/Recover).
    void setDrawn(bool on) { m_poser.drawn = m_poser.heelGives = on; }
    // He does not lose this race, whatever took his feet: what would is a run he keeps (the player).
    void setSteady(bool on) { m_steady = on; }
    // ... and he means to go on: little of the walk is braked away.
    void setGoing(bool on) { m_brake = on ? 0.8f : 2.6f; }
    // Turns where he is going, and himself, by `rad`; planted feet stay.
    void steer(float rad);
    float yaw() const { return m_yaw; }
    Vec3  going() const { return m_dir * std::max(m_race.v, 0.0f) + m_carry; }   // m/s, flat
    bool  against() const { return m_against > 0.0f; }
    void setNearby(const GrabBox* boxes, int n) { m_boxes = boxes; m_boxN = n; }
    void setTraction(float t) { m_grip = clampf(t, 0.1f, 1.0f); }

    // How firmly the body is drawn to the plan (BodyGoal's path and aid), and
    // how much of a leg is solved from the real hips instead of the pose.
    struct Tune { float path = 0.35f, aid = 0.42f, swing = 0.85f, stance = 0.32f; } tune;

    State state() const { return m_state; }
    bool  standing() const { return m_state == State::Standing; }
    bool  done() const { return standing() && m_settle >= 1.0f; }
    int   steps() const { return m_steps; }
    float speedShare() const { return m_v0 / std::max(m_vLose, 0.1f); }     // of what puts this body down
    float losingSpeed() const { return m_vLose; }
    const BalanceRace& race() const { return m_race; }
    const KnockdownConfig& person() const { return m_cfg; }
    bool  handOn(int side) const { return m_hand[side].on; }
    Vec3  handAt(int side) const { return m_hand[side].at; }
    float handPush() const { return m_push; }               // m/s^2 the hands take off
    bool  footSwinging(int side) const { return m_foot[side].swing; }
    bool  footHeld(int side) const { return m_foot[side].hold > 0.0f; }
    bool  footCarries(int side) const { return !m_foot[side].swing && m_foot[side].y < 0.001f; }
    Vec3  footGround(int side) const { return m_foot[side].at; }   // under the ankle
    float footLift(int side) const { return m_foot[side].y; }      // sole above `at`
    const BodyPoser& poser() const { return m_poser; }
    const StandPose& stand() const { return m_stand; }

private:
    struct Foot {
        Vec3  at;                    // ground point under the ankle (y = floor there)
        float yaw = 0, pitch = 0;
        bool  swing = false;
        Vec3  from, to;
        float t = 0, dur = 0.25f;    // 0..1 along the ground
        float y = 0;                 // m the sole is above at.y
        float wait = 0;              // s spent getting high enough for an edge
        float clear = 0;             // m this swing has to clear at least
        float hold = 0, held = 0;    // s it may not leave where it is; of how many
        bool  caught = false;        // held in the air, toes against an edge
        bool  over = false;          // this swing has to come down beyond m_overAt
        bool  down = false;          // reaching for a lower floor
        Vec3  slide;                 // m/s, while held on ice
        float age = 1.0f;            // s since it landed
    };
    struct Hand {
        bool  going = false, on = false;
        Vec3  at, n;
        bool  pull = false;          // can be held, not only pushed
        float t = 0, left = 0;       // s since it set off; s it still stays
        int   box = -1, shape = -1;  // what it is on: a GrabBox or a static shape
        Vec3  local;                 // at, in the box it is on
        float off = 0;               // s before it looks for something again
    };

    void  pickHands(const BodySense& s, float dt);
    bool  probe(const BodySense& s, int side, Vec3& at, Vec3& n, bool& pull, int& box, int& shape) const;
    void  startStep(const BodySense& s, int side);
    Vec3  stepTarget(const BodySense& s, int side, float landIn) const;
    int   chooseFoot() const;
    void  moveFoot(const BodySense& s, Foot& f, int side, float dt);
    float pathTop(const BodySense& s, const Vec3& a, const Vec3& b, float yaw) const;
    void  shape(const BodySense& s, float dt);
    void  fill(const BodySense& s, BodyGoal& goal);
    Vec3  supportAt(float ahead) const;
    float rnd();

    const HumanRig* m_rig = nullptr;
    Physique        m_phys;
    KnockdownConfig m_cfg;
    BalanceRace     m_race;
    BodyPoser       m_poser;
    StandPose       m_stand;
    uint32_t        m_rng = 1;

    State m_state = State::Off;
    Style m_style = Style::Shove;
    float m_vLose = 2.2f, m_v0 = 0, m_k = 1.0f;
    float m_grip = 1.0f;
    bool  m_steady = false;
    float m_brake = 2.6f;            // m/s^2 the carried walk loses
    Vec3  m_dir = Vec3(0, 0, 1);
    Vec3  m_support;                 // the race's one foot, world
    Vec3  m_carry;                   // the walk still in the body, m/s
    Vec3  m_off;                     // pelvis from the centre of mass when it began
    Vec3  m_drift;                   // where the real body is against the plan
    float m_yaw = 0, m_time = 0, m_calm = 0, m_react = 0;
    int   m_steps = 0, m_last = -1, m_first = -1;
    float m_firstClear = 0;
    Vec3  m_overAt;
    bool  m_overOn = false;
    Foot  m_foot[2];
    Hand  m_hand[2];
    float m_push = 0;
    float m_swingArm = 0, m_armBias = 0, m_urge = 0;
    Vec3  m_lookAt; float m_lookT = 0;
    int   m_gathered = 0;            // steps made to stand properly again
    Vec3  m_place, m_from;           // where it will stand, where it was when it chose
    float m_shift = 0;               // 0..1 of the way between them
    float m_against = 0;             // s the trunk still counts as up against something
    float m_settle = 0;              // 0..1 into the gait's own standing pose
    float m_air = 0;
    float m_jolt = 0, m_dip = 0;     // a landing in the knees
    float m_firm = 0;                // how much more firmly it is held to the plan
    const GrabBox* m_boxes = nullptr;
    int   m_boxN = 0;
    Pose  m_out;
};

class Balance final : public BodyBehaviour {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);
    BodyMode mode() const override { return BodyMode::Balance; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    // Is this blow one a person feels at all? Below it the gait goes on.
    bool worthIt(const BodyEvent& why) const;

    StepRace&       core()       { return m_core; }
    const StepRace& core() const { return m_core; }

private:
    StepRace m_core;
    Physique m_phys;
};

} // namespace pm
