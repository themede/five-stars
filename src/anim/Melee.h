// =============================================================================
//  Melee.h - throwing a punch.
//
//  A punch is not a clip either. It is the hand travelling to a point and the
//  body turning to put weight behind it, and everything interesting about it
//  falls out of that:
//
//    * how far you can hit is your arm, so a tall person reaches further and
//      a short one has to close the distance first;
//    * how fast the fist goes is strength over the mass of the arm, so a big
//      body hits harder and slower and a light one faster and softer;
//    * how HARD it lands is the effective mass behind the knuckles times their
//      speed. A jab is an arm. A cross is an arm with the shoulder turning
//      behind it. A hook is an arm with the whole torso behind it, which is
//      why it is slow, short and the one that puts people down.
//
//  So there are no damage numbers here. The layer produces a fist with a
//  position, a speed and an effective mass, and whoever owns the world turns
//  that into an impulse - the same impulse the knockdown solver already takes
//  from a car bumper. A punch and a Škoda differ by two orders of magnitude,
//  not by which code path they go down.
//
//  It runs LAST, over a finished pose, exactly like the aim layer: it reads
//  where the gait actually put the shoulder - breathing, footfall, lean - so
//  the punch inherits all of it. It never touches the pelvis or the legs, so
//  the body keeps walking underneath and the foot IK below is left alone.
// =============================================================================
#pragma once
#include <cstdint>
#include "Skeleton.h"
#include "../game/Character.h"
#include "../game/Physique.h"

namespace pm {

// Three punches, which is all "бить руками" needs: a fast one you throw to
// keep somebody off, a straight one with the shoulder behind it, and a wide
// one with the whole body behind it.
enum class PunchKind { Jab, Cross, Hook };

enum class ArmPhase { Idle, Wind, Strike, Recover };

struct MeleeConfig {
    // How much of the body goes into each punch, as a share of body mass. The
    // arm alone is about 5% of a person; a hook brings the trunk with it.
    float massJab   = 0.032f;
    float massCross = 0.070f;
    float massHook  = 0.125f;

    // Fraction of full arm extension the fist reaches. A hook lands with the
    // elbow still bent, which is exactly why it is a shorter punch.
    float reachJab   = 0.98f;
    float reachCross = 1.00f;
    float reachHook  = 0.80f;

    float windJab   = 0.055f;   // seconds of load before it goes
    float windCross = 0.090f;
    float windHook  = 0.130f;

    float recoverJab   = 0.170f;  // ... and back to the guard
    float recoverCross = 0.240f;
    float recoverHook  = 0.320f;

    float cooldown    = 0.085f;   // between one punch and the next
    float restitution = 0.45f;    // how much of the blow comes back off a body

    // Peak fist speed for the reference body, m/s. Everything else scales off
    // strength per kilo, so a heavier person swings the same arm slower.
    float fistSpeed   = 7.2f;

    // A guard costs you the punch but keeps the hit off: what it lets through.
    float guardLet    = 0.30f;

    // A landed punch buys the next one: wind-up shrinks, the fist leaves
    // sooner. A miss spends it. 0 = first punch of the exchange.
    float chainWind   = 0.38f;    // how much of the wind a full chain removes
    float chainGain   = 0.40f;    // added to the chain when a punch lands
    float chainDecay  = 1.35f;    // 1/s, how fast the pocket goes cold
};

class Melee {
public:
    void init(HumanRig* rig, uint32_t seed = 1u);
    void setBody(const Physique& p);
    void reset();

    // Throw one. `hand` 0 = left, 1 = right. Fails if that arm is still busy,
    // the body is inside the beat between punches, or it is still recoiling
    // from being hit.
    bool punch(int hand, PunchKind kind);

    // Alternates hands and picks the punch: a quick one while closing, a heavy
    // one when the body is set. This is what the player button and the NPC
    // brain both actually call.
    bool throwPunch(bool heavy);

    // Hands up. Costs nothing, blocks most of what lands on the arms, and you
    // cannot punch out of it - which is the whole trade.
    void setGuard(bool on) { m_wantGuard = on; }
    bool guarding() const { return m_guardW > 0.35f; }
    float guardWeight() const { return m_guardW; }

    bool busy() const { return m_arm[0].phase != ArmPhase::Idle ||
                               m_arm[1].phase != ArmPhase::Idle; }
    bool striking() const;

    // Where the knuckles are, and what they would do to a body. Read once per
    // frame after update(); `live` is only true while the fist is travelling
    // fast enough and far enough out to be a hit.
    struct Strike {
        bool  live = false;
        int   hand = 1;
        PunchKind kind = PunchKind::Jab;
        Vec3  pos;           // knuckles, world
        Vec3  dir;           // unit, where they are going
        float speed = 0.0f;  // m/s
        float impulse = 0.0f;// kg*m/s into a body that stops it
        float height = 0.0f; // metres off the ground
    };
    const Strike& strike() const { return m_strike; }

    // One punch, one victim: takes the strike off the table for this swing
    // and keeps the exchange alive, so the next punch leaves sooner.
    void consumeStrike();

    // The punch stopped on something solid - a body, a guard. The arm snaps
    // back rather than following through into thin air, which is what makes a
    // landed hit read differently from a miss.
    void reportContact();

    // Where the punches are aimed. Normally the way the body faces; give it a
    // direction (including elevation) and the fists travel along it instead of
    // flattening onto the ground plane. Looking up is a head hunt; looking
    // down is a body shot. The same call the camera already makes.
    void setTarget(bool on, const Vec3& dir) { m_hasTarget = on; m_target = dir; }

    // 0 fresh, 1 spent. Same number Character already publishes as strain:
    // a body that has nothing left is slower on the way out and softer when
    // it lands, because the shoulder has less to put into the arm.
    void setStrain(float s) { m_strain = saturate(s); }
    float strain() const { return m_strain; }
    float chain() const { return m_chain; }

    // Advances both arms and writes them over the pose. Must run after the
    // gait, on a pose whose world transforms are valid.
    void update(float dt, const CharacterState& cs, Pose& pose);

    // Recoil from being hit: the arm and shoulder on that side give way. Pure
    // presentation - the knockdown solver owns what the body does.
    void takeHit(float amount) { m_recoil = std::min(1.0f, m_recoil + amount); }

    MeleeConfig cfg;

private:
    struct Arm {
        ArmPhase phase = ArmPhase::Idle;
        PunchKind kind = PunchKind::Jab;
        float t = 0.0f;          // seconds into the phase
        float dur = 0.1f;        // how long this phase lasts
        float ext = 0.0f;        // 0 = guard, 1 = full extension
        float prevExt = 0.0f;
        Vec3  fist;              // knuckles last frame, for the speed
        bool  hadFist = false;
        bool  spent = false;     // this swing has already hit something
    };

    float rnd01();
    float armMass(PunchKind k) const;
    Vec3  fistTarget(const Arm& a, int hand, const CharacterState& cs,
                     const Pose& pose, float ext) const;

    HumanRig* m_rig = nullptr;
    Physique  m_phys;
    Arm       m_arm[2];
    Strike    m_strike;

    float windScale() const;
    float speedScale() const;

    int   m_lastHand = 0;
    float m_cool = 0.0f;
    float m_recoil = 0.0f;
    float m_strain = 0.0f;
    float m_chain = 0.0f;
    bool  m_wantGuard = false;
    float m_guardW = 0.0f;
    bool  m_hasTarget = false;
    Vec3  m_target = Vec3(0, 0, 1);

    // Torso drive. The shoulder does not arrive before the hip does, so the
    // chest chases the punch through a spring and lands a beat behind it -
    // that lag IS the kinetic chain.
    Spring1 m_hipTwist, m_chestTwist, m_leanIn;

    uint32_t m_rng = 1u;
};

} // namespace pm
