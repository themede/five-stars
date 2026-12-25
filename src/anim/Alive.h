// =============================================================================
//  Alive.h - what a body does when it is doing nothing.
//
//  A layer over a finished pose. Locomotion says where the feet are and how the
//  body walks; this stands it at ease between two walks, makes it breathe, look,
//  settle after a stop and now and then fidget. It reads the gait and never
//  writes it, so switched off (AliveInput::allow = 0) the pose passes through
//  untouched to the last bit.
//
//    1. ease      weight on one straight leg, the other one loose, hips and
//                 shoulders tilted against each other, arms hanging by gravity
//    2. breath    ribs and collarbones, deeper and faster after a run
//    3. gaze      eyes first, then the head, then the chest; gaze() is for a face
//    4. follow    head, shoulders, elbows and hands are late for a start or stop
//    5. idles     rare, and gone within a tenth of a second when he moves
//
//  The feet: a sole on the ground is never moved. A foot changes its place only
//  by a small step of its own, off the ground, with the weight on the other one;
//  what that step added is given back while the gait swings the same foot.
//
//  Time: every spring is the exact solution for a target that moves in a straight
//  line over the frame, and everything rare happens at a moment on the clock, so
//  15 and 144 frames a second show the same person. docs/body/alive.md
// =============================================================================
#pragma once
#include <cstdint>
#include "Skeleton.h"
#include "Locomotion.h"

namespace pm {

struct AliveInput {
    float allow = 1.0f;        // 0: something else owns the body (water, air, a fall,
                               // a seat, fists, an aim). Leaves in 0.15 s.
    float arms = 1.0f;         // 0: the hands hold something, leave them alone
    float effort = 0.0f;       // how spent the runner is, 0..1 (Character::effort)
    Vec3  look;                // where he should look, world; zero = nowhere in particular
    bool  lookAt = false;      // ... and it is a thing or a person, not just the camera
    bool  calm = true;         // false: no idles (talking, being photographed)
};

// Where the eyes point. The head has already done its share in the pose.
struct AliveGaze {
    Vec3  dir = Vec3(0, 0, 1); // world, unit
    float yaw = 0;             // against the head, rad, + to his right
    float pitch = 0;           // ... + up
    float jump = 0;            // 1 as a big shift of the gaze starts, dies in 0.15 s:
                               // people blink there
};

class Alive {
public:
    enum class Idle { None, LookRound, Shoulders, Neck, Sleeve, Count };

    struct Config {
        float standIn = 0.42f, standOut = 1.6f;    // Hz of the way in and out of the ease
        float holdMin = 6.0f, holdMax = 13.0f;     // seconds on one leg
        float idleMin = 9.0f, idleMax = 21.0f;     // seconds between two idles
        float hipShift = 0.70f;                    // share of the weight on the leg that carries
        float hipRoll = 0.095f, chestRoll = 0.050f;// rad, against each other
        float supportReach = 0.9970f;              // of the leg: a soft, straight knee
    } cfg;

    void init(const HumanRig* rig, uint32_t seed = 1);
    void reset();
    // After Locomotion::update of the same frame, before anything puts the hands
    // on a thing. Leaves the world transforms of the pose computed.
    void update(const AliveInput& in, const CharacterState& cs, const Locomotion& loco,
                float dt, Pose& pose);

    const AliveGaze& gaze() const { return m_gaze; }
    float standing() const { return m_ease; }          // 0 moving, 1 at ease
    float side() const { return m_load.x; }            // -1 on the left leg .. +1 on the right
    float breath() const { return m_breathNow; }       // -0.1 .. 1, for a chest, a sound, steam
    float breathEffort() const { return m_wind; }      // 0 rested, 1 gasping
    Idle  idle() const { return m_idle; }
    void  play(Idle what);                             // now, if he stands
    bool  footOffset(int i, Vec3& off, float& yaw) const;

private:
    // x'' = w^2 (T - x) - 2 z w x', solved exactly for T going from the last
    // target to this one in a straight line.
    struct Lag {
        float x = 0, v = 0, to = 0;
        void  reset(float at) { x = to = at; v = 0; }
        float step(float target, float hz, float damping, float dt);
    };
    struct Foot {
        Vec3  off;                 // from the gait's sole, world axes: a turn does not drag it
        float yaw = 0;
        Vec3  from, to;            // the step under way
        float yawFrom = 0, yawTo = 0;
        double t0 = -1.0;          // < 0: no step
        float lift = 0;            // 0..1 over the step
        bool  given = false;       // the gait has this foot in the air
        float left0 = 0, gone = 0;
        Vec3  off0;
        float yaw0 = 0;
        Vec3  was;                 // the gait's contact, to notice a teleport
        bool  seen = false;
    };

    float rnd(float a, float b);
    void  feet(const CharacterState& cs, const Locomotion& loco, float dt);
    void  clocks(const AliveInput& in, float dt);
    void  look(const AliveInput& in, const CharacterState& cs, float dt);
    void  ease(const CharacterState& cs, const Locomotion& loco, const Vec3 ankle[2], float w,
               float arms, Pose& pose);
    void  hangArms(Pose& p, float arms, const Pose& under);
    void  sleeve(Pose& p, float w);
    void  legs(const Vec3 ankle[2], const Quat foot[2], const Vec3 knee[2], float yaw, Pose& pose);

    const HumanRig* m_rig = nullptr;
    Pose     m_stand;
    uint32_t m_seed = 1, m_rng = 1;
    double   m_t = 0;
    float    m_allow = 1, m_ease = 0;
    Lag      m_easeLag;
    float    m_quiet = 0;              // seconds with both feet down and no order
    Lag      m_load;                   // which leg carries, -1..1
    float    m_loadTo = 1;
    double   m_loadAt = 0;             // when it changes over
    Foot     m_foot[2];
    bool     m_replant[2] = { true, true };
    Vec3     m_stood[2];               // the ankles, the last time both were down
    float    m_wind = 0, m_breathPhase = 0, m_breathNow = 0;

    float    m_stillLook = 0, m_wander = 0;
    Vec3     m_lookWas = Vec3(0, 0, 1);
    double   m_fixAt = 0;
    float    m_fixYaw = 0, m_fixPitch = 0;
    float    m_wantYaw = 0, m_wantPitch = 0;
    Lag      m_eyeYaw, m_eyePitch, m_headYaw, m_headPitch, m_chestYaw;
    AliveGaze m_gaze;

    Lag      m_headNod, m_headSway, m_armLag, m_armOut, m_handLag, m_shrug;

    Idle     m_idle = Idle::None;
    double   m_idleT0 = 0, m_idleAt = 0;
    float    m_idleSide = 1, m_idleW = 0;
    int      m_idleLast = 0;
    Vec3     m_sleeveAt;
};

} // namespace pm
