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
//  the punch inherits all of it. The hips turn and
//  sink with it, but the feet stay where the gait planted them: the legs are
//  seated again under the hips, and only the heel behind a blow comes up.
// =============================================================================
#pragma once
#include <cstdint>
#include "Skeleton.h"
#include "../game/Character.h"
#include "../game/Physique.h"

namespace pm {

// Three punches, which is all "hit with your hands" needs: a fast one you throw to
// keep somebody off, a straight one with the shoulder behind it, and a wide
// one with the whole body behind it.
enum class PunchKind { Jab, Cross, Hook };

// Land: the knuckles are on somebody and stay there for a moment.
enum class ArmPhase { Idle, Wind, Strike, Land, Recover };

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

    // Only for a punch aimed at a body (aimAt).
    float landJab   = 0.050f;     // s the knuckles stay on what they met
    float landCross = 0.065f;
    float landHook  = 0.080f;
    float missOpen  = 1.45f;      // a miss is this much longer coming home
    float twistGain = 0.085f;     // m the turning trunk adds to the arm
    float spotStraight = 1.70f;   // top speed of the fist over fistSpeed, straight
    float spotCross    = 1.95f;   // ... with the shoulder behind it
    float spotHook     = 0.84f;   // ... and round the side

    // Close the hand. The body mesh has no finger joints, so a fist is the hand
    // folded short: the last bone of the hand comes in to where the knuckles
    // are, and fistClench (src/touch/Fist.h) folds the skin to match. Only for
    // whoever draws it with that; off, the hand stays open and long.
    bool  clench      = false;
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
    // The hands are wanted for something else, a gun say: whatever they were
    // doing they come down from where they are. Go on calling update() until
    // raised() is false; reset() would drop them in one frame.
    void drop();
    bool raised() const { return m_arm[0].w > 0.004f || m_arm[1].w > 0.004f; }
    // Would punch() with the next hand be taken? A button pressed too early is
    // kept by whoever reads the buttons until this says yes.
    bool ready() const { return m_cool <= 0.0f && !striking() && m_recoil <= 0.55f &&
                                m_arm[nextHand()].phase == ArmPhase::Idle; }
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
        Vec3  from;          // ... and where they were a frame ago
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

    // Aimed at a place on somebody rather than along a direction: where the
    // centre of the fist is when the knuckles touch. World, given again every
    // frame, because the other person moves. src/touch/Fist works it out. The
    // swing goes THROUGH the place to the end of the arm: what stops it is the
    // body, and if the body has gone, nothing does. Overrides setTarget.
    void  aimAt(const Vec3& place) { m_hasSpot = true; m_spot = place; }
    void  clearAim()               { m_hasSpot = false; }
    bool  aimed() const            { return m_hasSpot; }

    // 0 = open hand, 1 = a fist. For the skin of the hand.
    float clenched(int hand) const { return m_clench[hand & 1]; }

    // Shoulder to knuckles that this punch can use, trunk included, metres.
    float reachOf(PunchKind kind) const;
    // Can this hand put this punch on that place from where the body stands?
    bool  canReach(int hand, PunchKind kind, const Pose& pose, const Vec3& place) const;
    int   nextHand() const { return 1 - m_lastHand; }

    // The arm that is out, -1 = none, and what it is doing.
    int       swingHand() const;
    ArmPhase  phase(int hand) const { return m_arm[hand & 1].phase; }
    PunchKind kindOf(int hand) const { return m_arm[hand & 1].kind; }
    // This arm moved as a blow this frame, the last frame of the swing
    // included, and has not met anybody yet.
    bool      swinging(int hand) const { return m_arm[hand & 1].swing && !m_arm[hand & 1].spent; }
    // 1 = just missed and hanging out there, 0 = covered.
    float     open() const { return m_open; }
    // Momentum of that fist at that speed, with what is behind it.
    float     impulseAt(PunchKind kind, float speed) const {
        return armMass(kind) * speed * (1.0f + cfg.restitution);
    }

    // The knuckles met somebody: they stay at `knuckles` for a moment, give
    // way along `dir` a little, and come home from there.
    void  land(int hand, const Vec3& knuckles, const Vec3& dir);
    // Writes one arm over a finished pose so that the centre of the fist is at
    // `knuckles`. The elbow stays on the side it is on.
    void  placeFist(Pose& pose, int hand, const Vec3& knuckles) const;

    // A blow is coming: this hand goes where its forearm is in the way.
    // Knuckles, world, given every frame while it is coming. Works only
    // through the guard: hands that are down stop nothing.
    void  setBlock(int hand, const Vec3& knuckles) { m_blockOn[hand & 1] = true; m_blockAt[hand & 1] = knuckles; }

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
        float from = 0.0f;       // ... when this phase began
        float load = 0.0f;       // how far back it still was when the way home began
        float w = 0.0f;          // how much of the arm is this layer's, 0 = the gait has it
        float w0 = 0.0f;         // ... when the punch or the way home began
        float up = 0.0f, rise = 0.1f;   // seconds since the button, and until it is all ours
        Vec3  fist;              // knuckles last frame, for the speed
        bool  hadFist = false;
        bool  spent = false;     // this swing has already hit something
        bool  swing = false;     // moved as a blow this frame
        bool  met = false;       // coming home from a body, not from thin air
        bool  rel = false;       // `held` is from the shoulder already
        bool  spotted = false;   // this swing was aimed at a place
        float fit = 1.0f, sit = 0.0f;   // of the turn of the body there is room for; m to sit back
        float outHeld = 1.0f;    // outShare when it met somebody
        float pull = 0.0f;       // 1 = still at `held`, 0 = home
        Vec3  held, heldDir;     // where it met somebody: world, then from the shoulder
    };

    float rnd01();
    float armMass(PunchKind k) const;
    Vec3  fistTarget(const Arm& a, int hand, const CharacterState& cs,
                     const Pose& pose, float ext) const;
    Vec3  guardPoint(int hand, const Vec3& flat, const Pose& pose) const;
    Vec3  inFront(const Vec3& aim, const Pose& pose, float most = 0.60f) const;
    Vec3  loadBack(const Arm& a, int hand, const Vec3& flat, float ext) const;
    void  next(Arm& a, ArmPhase to, float dur) const;
    float recoverOf(PunchKind k) const;
    float fullExt(PunchKind k) const;
    float outOf(const Arm& a, float ext) const;
    float loadOf(const Arm& a, float ext) const;
    Vec3  spotPath(const Arm& a, int hand, const Vec3& flat, const Pose& pose, float ext) const;
    float outShare(const Arm& a) const;
    // `swivel`: how far the elbow is out from under the arm, radians. `pron`: the turn of the hand about the
    // forearm, radians, 0 = thumb on the side of the biceps, + = palm down.
    void  writeArm(Pose& pose, int hand, const Vec3& knuckles, float swivel, float pron,
                   const Vec3& aim, float w, float dt);
    void  driveBody(Pose& pose, const CharacterState& cs, float stance);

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
    float m_guardW = 0.0f, m_guardT = 0.0f;     // eased, and the ramp under it
    bool  m_hasTarget = false;
    Vec3  m_target = Vec3(0, 0, 1);
    bool  m_hasSpot = false;
    Vec3  m_spot;
    float m_open = 0.0f;
    float m_readyT = 0.0f;
    float m_ready = 0.0f;        // the other hand stays up while one is out
    float m_clench[2] = { 0, 0 };
    float handLen(int hand) const;
    bool  m_blockOn[2] = { false, false };
    Vec3  m_blockAt[2];
    float m_blockW[2] = { 0, 0 };
    Vec3  m_blockOff[2];         // from the shoulder, eased

    // The body behind the fist: hips over planted feet, the trunk on top of them
    // a beat later, radians; how far it sinks into the knees, metres.
    Spring1 m_hipTwist, m_chestTwist, m_leanIn, m_sink, m_sit;
    float   m_turned = 0.0f;     // of the chest by this layer, this frame
    // Which side the elbow is on, see elbowSide(): of the arm wanted, of the arm as it is.
    struct ElbowTrack { Vec3 want, is; bool on = false; };       // in the chest's own axes
    ElbowTrack m_elbow[2];

    uint32_t m_rng = 1u;
};

} // namespace pm
