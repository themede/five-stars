// =============================================================================
//  BodyDirector.h - who has the body right now, and how it changes hands.
//
//  A person is moved by the gait until something happens to them. Then the
//  parts take over (ActiveBody) with the speeds the gait had, one BodyBehaviour
//  at a time says what the muscles are for, and when the last of them is on its
//  feet the gait gets the body back. This class is that sequence and nothing
//  else: it knows the modes and not the skills, which are given to it with
//  use(). BodyPerson.h is a director with all of them.
//
//  It answers to every name Knockdown has, so it goes where a Knockdown was.
//  Further from the camera than BodyCompany::range, or with enough bodies
//  awake already, it IS a Knockdown: the pendulum, at no cost.
//
//      once a frame, first:   physWorld.step(dt)
//      something happens:     director.hit(...) / trip / strike / event(...)
//      then for each person:  if (director.active()) director.update(dt, ctrl, pose)
//                             else { the gait -> pose;  director.after(dt, ctrl, pose); }
//
//  after() keeps the last two poses, which is where the speeds of all sixteen
//  parts come from, and slides the pose back to the gait's when the physics
//  lets go. Without it things still work: the body then starts with the
//  controller's speed for every part and comes back with a jerk.
//
//  Everything here runs on the thread that steps the world, between steps.
// =============================================================================
#pragma once
#include <initializer_list>
#include <memory>
#include <vector>
#include "ActiveBody.h"
#include "../anim/FallBody.h"
#include "../anim/Knockdown.h"

namespace pm {

// What the people of one world share: where they are looked at from, and how
// many of them the physics can carry at once.
struct BodyCompany {
    Vec3  eye;
    float range = 60.0f;        // m from the eye a body is worth its sixteen parts
    int   most = 16;            // bodies awake at once: 3 ms of one core
    int   awake = 0;            // kept by the directors
};

class BodyDirector : public FallBody {
public:
    using HeightFn = Knockdown::HeightFn;

    BodyDirector();
    virtual ~BodyDirector();
    BodyDirector(BodyDirector&&) noexcept;              // a crowd is a vector of people
    BodyDirector& operator=(BodyDirector&&) noexcept;

    // ---- setting up: in this order -----------------------------------------
    virtual void init(HumanRig* rig, uint32_t seed = 1u);
    virtual void setBody(const Physique& p);
    // Null: a Knockdown and nothing else. `world` and `company` must outlive
    // this, or be taken back with setWorld(nullptr).
    virtual void setWorld(PhysWorld* world, BodyCompany* company = nullptr);
    // The player: always worth the sixteen parts.
    void setAlways(bool on) { m_always = on; }
    void setHeightQuery(HeightFn fn, void* user) { m_far.setHeightQuery(fn, user); }
    void setLidQuery(HeightFn fn, void* user) { m_far.setLidQuery(fn, user); }
    // The skill for a mode. With `kinds` it is the one for those events only
    // (a stumble is a Balance too). Not owned. A skill may answer to two modes
    // (GetUp lies and rises): name both.
    void use(BodyBehaviour* b, BodyMode mode, std::initializer_list<BodyEventKind> kinds = {});
    // The state of the person, which the physics cannot know. Once a frame:
    // losing consciousness is a thing that happens to a body too.
    void setPerson(float health, float strain, const float limp[2], bool conscious = true, bool alive = true);
    void reset();                                       // the gait has it, now, with no sliding

    // ---- as Knockdown ------------------------------------------------------
    HitResult hit(Character& body, const Vec3& impulse, float height);
    HitResult strike(Character& body, const Vec3& dv, float height);
    bool      knock(Character& body, const Vec3& dv, float height);
    HitResult trip(Character& body, float strength);
    void      holdDown();
    bool      active() const { return m_far.active() || m_mode != BodyMode::Animated; }
    bool      staggering() const { return phase() == FallPhase::Stagger; }
    bool      grounded() const { const FallPhase p = phase(); return p == FallPhase::Down || p == FallPhase::Rising; }
    FallPhase phase() const;
    float     tilt() const;                             // rad from upright
    float     riseFrac() const;
    float     landingSpeed() const { return m_far.active() ? m_far.landingSpeed() : m_landing; }
    bool      consumeLanded();
    static float landHurt(float speed) { return Knockdown::landHurt(speed); }
    void      update(float dt, Character& body, Pose& pose);
    KnockdownConfig cfg;

    // ---- in the body's own words -------------------------------------------
    // The same, for a caller that knows the part, the point and the impulse.
    HitResult event(Character& body, const BodyEvent& e);
    // Straight into a mode, whatever the blow: a car has them, they were
    // pushed off a roof. False: too far away, or nobody knows how.
    bool      start(Character& body, BodyMode mode, const BodyEvent& why);
    // On the finished pose of a frame in which active() was false.
    void      after(float dt, const Character& body, Pose& pose);

    // ---- under a Knockdown (anim/FallBody.h) -------------------------------
    // It decides who falls and why; here is only what the body does about it.
    void      watch(float dt, const Character& body, const Pose& pose) override;
    bool      take(const FallStart& why, Character& body, const Pose& pose) override;
    FallPhase carry(float dt, Character& body, Pose& pose) override;
    void      push(Character& body, const Vec3& dv, float height) override;
    void      stayDown() override { holdDown(); }
    void      drop() override { if (m_mode != BodyMode::Animated) reset(); }
    float     fallTilt() const override { return tilt(); }
    float     risen() const override { return riseFrac(); }
    bool      landedAt(float& speed) override { speed = m_landing; return consumeLanded(); }

    BodyMode  mode() const { return m_mode; }
    bool      physical() const;                         // the sixteen parts have it
    const BodySense& sense() const { return m_sense; }  // of the last update()
    ActiveBody* parts();                                // null without a world
    bool      held() const { return m_hold > 0.0f; }    // told to stay down
    const BodyBehaviour* current() const { return m_now; }

    struct Config {
        float gaitBack = 0.25f;     // s in which the pose slides back to the gait's
        float goalBlend = 0.14f;    // s in which one skill's wishes turn into the next one's
        float goalUrgent = 0.07f;   // ... when the next one is a fall
        float sureFall = 1.6f;      // times the speed they just lose at: no race to run
        float landAgain = 0.35f;    // s before another blow of the trunk is another landing
    } tune;

protected:
    // For whoever owns the skills. Each frame, before the one in charge runs.
    virtual void think(float dt, const BodySense& s);
    // Who has the body instead of `mode`, without a begin(): it never let go
    // (a car caught up with somebody it threw). `mode` itself: nobody.
    virtual BodyMode again(BodyMode mode, const BodySense& s);
    // begin() of `b` comes right after.
    virtual void beforeBegin(BodyBehaviour& b, const BodySense& s, const BodyEvent& why);
    // Something hit them while `b` had the body, before the parts feel it.
    virtual void struck(BodyBehaviour& b, const BodySense& s, const BodyEvent& e);
    // Not worth a step: the gait goes on. `pose` is the last one after() saw.
    virtual void flinch(const Pose& pose, const BodyEvent& e);
    // Each frame, on top of the gait or of the goal.
    virtual void layer(float dt, Pose& pose);
    virtual void dress(BodyMode mode, const BodySense& s, float dt, BodyGoal& goal);
    // Which mode a blow leads to: Flinch, Balance, Fall or Limp.
    virtual BodyMode verdict(const BodySense& s, const BodyEvent& e, float height) const;

    const HumanRig* rig() const { return m_rig; }
    const Physique& physique() const { return m_phys; }
    PhysWorld* world() const { return m_world; }
    const Pose* drawn() const;                          // last frame's, null when there is none
public:
    // What the skills know of the legs that the game does not, 0..1. The worse
    // of this and setPerson()'s limp is what the body has.
    virtual float legHurt(int side) const { (void)side; return 0.0f; }

private:
    struct Skill { BodyBehaviour* b; BodyMode mode; uint32_t kinds; };
    struct Near;

    BodyBehaviour* find(BodyMode mode, BodyEventKind kind) const;
    bool near(const Vec3& at) const;
    void begin(BodyMode mode, const BodyEvent& why);
    void remember(float dt, const Pose& pose);
    int  forwardFoot(const Character& body) const;
    void change(BodyMode mode, const BodyEvent& why);
    void takeOver(float dt, const Character& body, const Pose& pose);
    void giveBack(Character& body, const Pose& pose);
    void tellParts();
    void noteLanding(float dt);
    void place(Character& body, const Pose& pose);
    BodyEvent eventAt(const Character& body, const Vec3& J, float height, BodyEventKind kind) const;
    BodySense senseNow(const Character& body) const;
    void count(bool awake);

    HumanRig*  m_rig = nullptr;
    Physique   m_phys;
    Knockdown  m_far;
    std::vector<Skill> m_skills;
    PhysWorld* m_world = nullptr;
    std::unique_ptr<Near> m_near;       // the parts and the poses; made when first needed

    BodyMode       m_mode = BodyMode::Animated;
    BodyBehaviour* m_now = nullptr;
    BodyEvent      m_why;               // what began it
    BodySense      m_sense;
    bool  m_always = false;
    bool  m_fresh = false;              // the mode is set, the parts do not have the body yet
    float m_hold = 0.0f;                // s the last holdDown() is still good for
    float m_landing = 0.0f, m_sinceLanding = 9.0f;
    bool  m_landed = false, m_met = false;      // m_met: the ground has had him since he lost his feet
    float m_lain = 0.0f;                // s flat and slow, while the fall is not over yet
    float m_slackFor = 0.0f;            // s in a mode nobody has a skill for

    float m_health = 100.0f, m_strain = 0.0f, m_limp[2] = { 0, 0 };
    bool  m_conscious = true, m_alive = true;
};

} // namespace pm
