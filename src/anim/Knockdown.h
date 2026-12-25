// =============================================================================
//  Knockdown.h - losing your balance, hitting the ground, and getting back up.
//
//  A body that loses its balance is not an animation, it is a falling object:
//  an inverted pendulum pivoting about its own feet. Gravity does the work,
//  the hit only sets the initial angular velocity, and how long the fall takes
//  therefore depends on how hard it was - a shoulder barge topples slowly, a
//  car takes the legs out instantly. Nothing here is keyed to a clock.
//
//  But most hits do NOT put a person on the ground, and the interesting part
//  is why. A standing person is an unstable pendulum that stays up by moving
//  its feet, so a hit starts a race: the centre of mass falls away from the
//  support, and the feet run to get back underneath it. There is a point on
//  the ground - the capture point, com + comVel / sqrt(g/l) - where a foot
//  planted now brings the body exactly to rest. Reach it and you stagger a few
//  steps and walk away; miss it and nothing you do stops the fall.
//
//  That race is the whole difference between a stagger and a knockdown, and it
//  is what decides it here: no threshold constant, no "was it a big hit". A
//  short person with a short step loses a race a tall one wins. Take somebody
//  at the shins and there is no race at all - the feet are gone.
//
//  Getting up is the part that cannot be physics: standing up is a decision,
//  not a consequence. So the rise is a scripted PATH rather than a scripted
//  pose - tilt, crouch and where the feet end up - and everything on top of it
//  (spine, arms, legs) runs through the same critically damped springs the
//  gait uses, so the body carries its own weight through the move.
//
//  The solver owns the body while it is off balance: it writes the position
//  back through `Character::teleport`, because a body being carried by its own
//  momentum is no longer following a movement controller.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include "FallBody.h"
#include "Skeleton.h"
#include "../game/Character.h"
#include "../game/Physique.h"

namespace pm {

enum class FallPhase { None, Stagger, Falling, Down, Rising };

// What a hit actually did. The caller usually only cares whether the body is
// still on its feet, but a stagger is worth knowing about: it is the hit that
// nearly worked.
enum class HitResult { None, Stagger, Fall };

struct KnockdownConfig {
    // The rod that tips over: feet to crown. Its length sets how fast a body
    // falls, through 3g/2L, and nothing else needs tuning for that.
    float bodyLength    = 1.79f;
    float mass          = 73.7f;   // kg - what turns an impulse into a speed
    float comHeight     = 0.552f;  // centre of mass, as a fraction of the length:
                                   // the pivot the hit's lever arm is measured from
    float contactAngle  = 1.38f;   // rad, where a shoulder or hip reaches the ground
    float lieHeight     = 0.16f;   // how far off the ground a lying body sits
    float slideFromHit  = 0.60f;   // share of the hit speed the feet take with them
    float carryOwnSpeed = 0.80f;   // ... and of the speed the body already had
    float groundDrag    = 4.5f;    // m/s^2 a sliding body sheds
    float bounce        = 0.16f;   // how much of the impact comes back
    float restMin       = 0.55f;   // seconds lying still before trying to rise
    float restMax       = 1.60f;
    float riseTime      = 1.85f;   // seconds from lying to standing
    float minKnockSpeed = 1.6f;    // under this knock() calls it a shove, not a fall

    // --- staying on your feet ---
    float minStaggerSpeed = 0.55f; // under this a hit is absorbed without a step
    float stepSpeed       = 2.60f; // how fast the support can travel, m/s at 1.79 m
    float staggerTravel   = 0.90f; // ... and how far it may, as a fraction of height
    float slamSpeed       = 4.30f; // m/s into a wall that the arms cannot hold
    float handOverTime    = 0.22f; // s the pose takes from one owner to the next
    bool  peopleProof = false;       // the player: no person, kerb, slip, trip or wall puts this one down
    float shortStagger = 0.35f;      // s, the longest such a thing keeps the stick from him
    // --- pushed by a person (shove) ---
    float shoveTime       = 0.11f; // s two bodies need to hand the speed over
    float feltAt          = 0.10f; // s until the feet have understood and go
    float sweepHeight     = 0.35f; // a hit below this share of the body is a sweep:
                                   // there is no recovery step to take
};

// ---------------------------------------------------------------------------
//  Somebody better at getting up (src/body/Rise). Knockdown keeps the phases and
//  asks it for the pose and the place from Down to None; without one, or where it
//  says no, the path of its own is used.
// ---------------------------------------------------------------------------
struct RiseHook {
    virtual ~RiseHook() = default;
    // `lying`: the pose as it was last drawn. False: not from this one.
    virtual bool begin(const Character& body, const Pose& lying, float landing) = 0;
    // Writes the pose, the place, the facing and the speed. False once it stands.
    // `seconds` is cfg.riseTime, which may change under way.
    virtual bool update(float dt, float seconds, Character& body, Pose& pose) = 0;
    virtual float frac() const = 0;
    virtual void reset() = 0;
    // 0 sound .. 1 carries nothing.
    virtual void setLimp(float left, float right) = 0;
};

// Somebody who catches a trip or a slip with real steps (src/body/Recover).
// Knockdown keeps the phase (Stagger) and what comes after a lost race.
struct StepHook {
    enum class End : uint8_t { Running, Stands, Lost };
    virtual ~StepHook() = default;
    // Is this one worth a try? `way` -1: the feet were held back, +1: they ran away.
    virtual bool wants(const Character& body, float strength, float way) = 0;
    // Or is it no more than a broken stride, with the gait and the stick going on?
    virtual bool shrugs(const Character&, float /*way*/) { return false; }
    // `pose` as last drawn, `vel` what the body had.
    virtual bool begin(const Character& body, const Pose& pose, const Vec3& vel, float strength, float way) = 0;
    virtual End  update(float dt, Character& body, Pose& pose) = 0;
    virtual void reset() = 0;
    // Lost: which way it goes over and how fast, m/s.
    virtual Vec3 falling() const = 0;
};

// ---------------------------------------------------------------------------
//  The race itself, with no body attached: the centre of mass is a linear
//  inverted pendulum over the support, the support runs after the capture
//  point as fast as feet can. Knockdown runs one of these; so does the
//  physical body's Balance (src/body/Balance), so near and far people lose
//  their balance at the same blow.
// ---------------------------------------------------------------------------
struct BalanceRace {
    enum class End { Running, Won, Lost };
    // ---- this body (setBody) ----
    float l = 0.99f;            // m, pendulum length: height of the centre of mass
    float w = 3.15f;            // 1/s, sqrt(g / l)
    float footSpeed = 2.60f;    // m/s the support can travel
    float room = 1.61f;         // m it may travel before the legs are spent
    float leanLimit = 0.73f;    // m the centre of mass may get ahead of it
    float still = 0.036f;       // m, closer than this and slow is standing
    // ---- state ----
    float x = 0.0f;             // m, centre of mass ahead of the support
    float v = 0.0f;             // m/s, how fast it is getting away
    float travel = 0.0f;        // m of ground the feet have bought

    void setBody(const KnockdownConfig& cfg);
    void start(float speed) { x = 0.0f; v = speed; travel = 0.0f; }
    // `accel`: anything else pushing along the race, m/s^2 - a slope, or less
    // than nothing for a hand on a wall. `moved` gets the support's step.
    End  step(float dt, float accel = 0.0f, float* moved = nullptr);
    float lean() const;         // rad
    // The speed this body just loses at, m/s.
    float losingSpeed() const;
};

class Knockdown {
public:
    void init(HumanRig* rig, uint32_t seed = 1u);
    void reset();

    // The body doing the falling. A pendulum's period is set by its length, so
    // this is what makes a small person go down quickly and a tall one slowly,
    // and the mass is what turns an impulse into a change of speed.
    void setBody(const Physique& p);

    // `dv` is the velocity change the hit gave the body (world, m/s) and
    // `height` is where it landed, metres above the ground - a hit at the knees
    // spins the body far harder than the same hit at the chest. This entry
    // point does NOT run the balance race: it is for the things that simply
    // take your feet away - a car, a tackle at a sprint. Returns false if it
    // was not even enough for that.
    bool knock(Character& body, const Vec3& dv, float height);

    // A hit measured the way a hit actually arrives: an impulse in kg*m/s, at
    // a height. The same shoulder that flattens a 50 kg body barely moves a
    // 100 kg one, so the mass belongs here rather than at every call site.
    // Whether the body goes down is decided by the race, not by this function.
    HitResult hit(Character& body, const Vec3& impulse, float height);

    // Speed of the centre of mass an impulse is worth to this body when it
    // lands at `height`: all of it as momentum, and the turn on top.
    static float comSpeedOf(const KnockdownConfig& cfg, float impulse, float height);

    // Balance lost with nobody to blame: a kerb, a step, somebody already
    // lying on the pavement. The body pitches forward at whatever speed it was
    // already travelling, so tripping at a sprint is a very different event
    // from tripping at a walk. `strength` 0..1 scales how badly.
    HitResult trip(Character& body, float strength);

    // The other way to lose your feet: on ice they shoot out in front, and the
    // body sits down on its back behind them. Same `strength` as trip().
    HitResult slip(Character& body, float strength);

    // He ran into a wall himself: `into` is the speed it took out of him, `n`
    // faces out of it. The hands and a step hold a jog; a sprint straight into
    // masonry is a step or two back, and only somebody hurt, spent or on ice
    // loses that race. `top` is how high the thing stands above his feet, m: what
    // is below the hips stops the legs, and the trunk folds over it.
    HitResult slam(Character& body, float into, const Vec3& n, float top = 9.0f);
    // Consciousness or health gone: down where he stands or runs, whoever he is.
    void collapse(Character& body);
    // Legs that will not catch what a sound pair does without a thought.
    static bool unsteady(const Character& body);

    // A toe caught a lip `rise` metres high (Locomotion::Snag). Sound legs on dry
    // ground catch it - a dip and a few short strides, Stagger, with the stick
    // still in charge. Hurt, winded at full speed or on ice it is trip().
    HitResult stumble(Character& body, float rise);

    // Somebody ran or fell into him (bumped), or lies under his feet (overSomebody).
    // A hit() and a trip() like any other - but with cfg.peopleProof, the player's,
    // a shove and a few short strides: always upright, and the stick stays his.
    HitResult bumped(Character& body, const Vec3& impulse, float height);
    HitResult overSomebody(Character& body, float strength);
    // Somebody walked or ran into this one. `dv` is what the push will have given
    // the body once it is over, m/s: it comes over shoveTime, not in one frame, on
    // top of whatever way the body was going. `turn`, rad/s, is what an
    // off-centre one does about the spine, `from` the face of whoever it was. The
    // trunk goes first, the hips after it, and two real feet step after the weight
    // (docs/touch/bump.md). Again while it still runs: the rest of a longer push.
    // Nobody falls by decree: the race for balance says who does.
    HitResult shove(Character& body, const Vec3& dv, float height, float turn, const Vec3& from);
    // Somebody goes on pressing: their next steps are that way, m/s.
    void      press(const Vec3& pace, float dt);
    bool      shoved() const { return m_sh.on; }
    int       steps()  const { return m_sh.steps; }     // taken since the shove
    // Where a sole stands, and whether it does. Only while shoved().
    bool      planted(int side) const { return m_sh.foot[side].t >= 1.0f; }

    // Sure of his feet: the player in a jump of his own and for a moment after it.
    // trip() and slip() are nothing then; a blow (hit, strike, knock) is a blow.
    void setSure(bool on) { m_sure = on; }
    bool sure() const { return m_sure; }

    // A moving thing arrived: a bumper, a crate, a body. Slow enough and
    // the feet still have a race to run (a parking nudge is a stagger, not
    // the pavement). Fast enough and the feet are simply gone.
    HitResult strike(Character& body, const Vec3& dv, float height);

    bool      active() const { return m_phase != FallPhase::None; }
    bool      staggering() const { return m_phase == FallPhase::Stagger; }
    bool      grounded() const { return m_phase == FallPhase::Down ||
                                        m_phase == FallPhase::Rising; }
    FallPhase phase()  const { return m_phase; }
    float     tilt()   const { return m_tilt; }      // rad from upright
    float     riseFrac() const { return m_rise; }    // 0..1 through the get up
    // Lying, and about to get up within `s` seconds: they stir, people step back.
    bool stirs(float s) const { return m_phase == FallPhase::Down && m_timer + s >= m_restTime; }

    // How hard the body last met the ground, m/s at the shoulder. Whoever owns
    // the health reads it when the body lands: hitting the pavement hurts, and
    // being put there by a car hurts more than tripping over a kerb.
    float     landingSpeed() const { return m_landing; }

    // True on the single frame the body reached the ground. Clears itself.
    bool      consumeLanded() { bool l = m_landed; m_landed = false; return l; }

    // Stay on the ground. Shock, blood, a hospital gurney: the body is
    // not choosing to get up, so a rise that already started is put
    // back down and a stagger is lost.
    void holdDown();

    // Health a landing at this shoulder speed is worth. A trip onto dirt is
    // a bruise; a car dump onto the pavement is a hospital visit. Zero if
    // the arrival was nothing.
    static float landHurt(float landingSpeed) {
        if (landingSpeed <= 1.8f) return 0.0f;
        return 4.0f + 22.0f * saturate((landingSpeed - 1.8f) / 6.0f);
    }

    // From "the feet are gone" to "he stands again" this one has the body, if it
    // takes it (FallBody.h). Who falls and why is decided here all the same.
    void setFallBody(std::shared_ptr<FallBody> b);
    bool carried() const { return m_carried; }
    // The finished pose of a frame it did not carry: it goes on from its speeds.
    void watch(float dt, const Character& body, const Pose& pose) {
        if (m_flesh && !m_carried) m_flesh->watch(dt, body, pose);
    }
    void setRise(std::shared_ptr<RiseHook> r) { m_riser = std::move(r); }
    RiseHook* rise() const { return m_riser.get(); }
    // He wants to get up (a movement key): no lying about first.
    void setWantsUp(bool on) { m_wantsUp = on; }
    void setSteps(std::shared_ptr<StepHook> s) { m_stepper = std::move(s); }

    // Advances the stagger, the fall, the settle and the rise, writes the
    // body's position back through the controller and fills the pose.
    void update(float dt, Character& body, Pose& pose);

    // The gait has the body back: call it over the gait's finished pose while
    // active() is false. For a moment it is still partly the pose the fall
    // ended in, so nothing jumps. The way in needs no call: update() starts from
    // whatever `pose` was last frame.
    void handOver(float dt, const Character& body, Pose& pose);

    // The same (user, x, z) height the gait already reads. Without it a
    // fall is a fall on a plane at Character::groundHeight(), so a body
    // that starts on a roof lands on that roof, but one that slides onto
    // a beach stays at the height it fell from. The callback is what
    // lets the pivot follow the ground it is actually on.
    using HeightFn = float (*)(void* user, float x, float z);
    void setHeightQuery(HeightFn fn, void* user) { m_heightFn = fn; m_heightUser = user; }
    // A crate lid under (x, z), or a very low number if there is none.
    // A fall that started on a box stays on it; a slide off it finds the street.
    void setLidQuery(HeightFn fn, void* user) { m_lidFn = fn; m_lidUser = user; }

    KnockdownConfig cfg;

private:
    float rnd01();
    void  buildPose(float dt, Pose& pose);
    void  readFeet(const Character& body, const Pose& pose);
    bool  updateShove(float dt, Character& body);       // false: the race is lost
    void  stepFeet(float dt, const Character& body);
    void  loseShove();
    void  limbsFromShove();                             // the channels of the fall start from its arms
    Vec3  footHome(int side) const;                     // from the support, as the gait stands
    void  buildShove(float dt, const Character& body, Pose& pose);
    void  aimFall(const Vec3& hitDir, float lever, float yaw);
    void  beginFall(Character& body, const Vec3& hitDir, float speed, float lever);
    void  slideStep(float dt, Character& body);
    void  keepPose(const Character& body, const Pose& pose);
    void  mixPose(const Character& body, Pose& pose, float was) const;
    HitResult loseFeet(Character& body, float strength, float way);
    void  updateStagger(float dt, Character& body);
    bool  carryFall(float dt, Character& body, Pose& pose);
    bool  hookedRise(float dt, Character& body, Pose& pose);
    void  dropRise(const Character& body);
    bool  hookedSteps(float dt, Character& body, Pose& pose);
    void  followGround(Character& body);
    float groundAt(const Character& body, float x, float z) const;
    Vec3  sampleNormal(const Character& body, float x, float z) const;
    bool  crownHits(const Character& body) const;
    Vec3  visualUp() const;
    Vec3  lieDir() const;
    float comLength() const { return cfg.bodyLength * cfg.comHeight; }

    HumanRig* m_rig = nullptr;
    FallPhase m_phase = FallPhase::None;
    bool      m_sure = false;
    HeightFn  m_heightFn = nullptr;
    void*     m_heightUser = nullptr;
    HeightFn  m_lidFn = nullptr;
    void*     m_lidUser = nullptr;
    Vec3      m_groundN = Vec3(0, 1, 0);
    std::shared_ptr<FallBody> m_flesh;
    FallStart m_start = { FallStart::Kind::Race, Vec3(), 1.0f, 1.0f };     // of the fall that begins
    bool      m_carried = false;    // m_flesh has the body
    bool      m_asked = false;      // ... or did not want this fall
    std::shared_ptr<RiseHook> m_riser;
    bool      m_hooked = false;     // this rise is m_riser's
    std::shared_ptr<StepHook> m_stepper;
    bool     m_wantsUp = false;
    enum class Steps : uint8_t { No, Asked, On };
    Steps     m_steps = Steps::No;  // this stagger is m_stepper's
    float     m_stepStrength = 0.0f, m_stepWay = 0.0f;
    Vec3      m_stepVel;

    Vec3  m_pivot;        // the ground point the body turns about
    Vec3  m_written;      // what we last wrote, to notice outside pushes
    Vec3  m_fallDir;      // where the crown is heading, horizontal
    Vec3  m_slide;        // the pivot's own velocity along the ground
    Vec3  m_standPos;     // where the feet end up once it is back on them
    float m_yaw = 0.0f;
    float m_tilt = 0.0f, m_tiltVel = 0.0f;
    float m_lift = 0.0f;
    float m_crouch = 0.0f;
    float m_timer = 0.0f, m_restTime = 1.0f, m_rise = 0.0f;
    float m_landing = 0.0f;
    bool  m_landed = false;
    bool  m_faceDown = true;

    // --- the balance race ---
    BalanceRace m_race;
    bool  m_short = false;     // it is won after cfg.shortStagger, whatever
    float m_stepCycle = 0.0f;  // 0..1, which foot is under the body right now

    // Posture channels, all critically damped so the limbs never snap.
    Spring1 m_spine, m_head, m_armRaise, m_armSpread, m_elbow;
    Spring1 m_hip, m_knee, m_legSpread, m_crouchSpring;
    Spring1 m_stagger;         // 0..1, how much of the balance pose is showing
    float   m_over = 0.0f;     // rad the trunk is over what stopped the legs, fading

    // --- pushed by a person: the same race in the plane, with real feet ---
    struct Shove {
        bool  on = false, fresh = false;    // fresh: the feet are not read off the pose yet
        bool  drawn = false;                // not a push: the race of a blow, drawn on these feet
        Vec3  left;                         // m/s still to come from whoever pushes
        float rate = 0.0f;                  // ... and how fast, m/s^2
        Vec3  x, v;                         // the weight ahead of the support, m, m/s
        Vec3  sup;                          // how fast the support travels, m/s
        float room = 0.0f, time = 0.0f;     // m of ground bought, s since it began
        Vec3  dir = Vec3(0, 0, 1);          // the push
        bool  caught = false;               // the weight is over the feet again
        struct Foot {
            Vec3  at, from, to;             // under the ankle, on the ground
            float yaw = 0, yawFrom = 0;
            float t = 1.0f, dur = 0.25f, lift = 0.0f, high = 0.0f;
        } foot[2];
        int   steps = 0;
        Spring3 trunk;                      // rad, the way it leans, world
        Spring1 twist, raise[2], spread[2], elbow[2], drop, look;
        float yawVel = 0.0f;
        float high = 1.0f;                  // how far over the weight it landed
        float mid = 0.0f;                   // of the fall it ended in: update(), the reported point
        Vec3  who;
    } m_sh;

    // --- from one owner of the pose to the next ---
    std::vector<Quat> m_wasRot;
    std::vector<Vec3> m_wasPos;
    Vec3  m_wasRoot;           // from the body's position
    // A shove that is lost: the pose he staggered in goes over with him while it
    // is left, instead of standing in the air until the fall has caught up.
    bool  m_carry = false;
    float m_carryTilt = 0.0f;
    Vec3  m_carryRoot;         // from the pivot
    float m_mixT = 0.0f;       // s left of it
    bool  m_catch = false;     // the next update() is the first of this fall

    uint32_t m_rng = 1u;
};

} // namespace pm
