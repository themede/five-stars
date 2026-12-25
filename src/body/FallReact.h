// =============================================================================
//  FallReact.h - the race for balance is lost: meet the ground.
//
//  Nobody chooses how to fall, but a body does not fall like a sack either.
//  About an eighth of a second after the balance goes the arms are already on
//  their way to the place where the ground is going to be, the head turns away
//  from it, and the knees fold so that there is less far to fall. What each of
//  those looks like depends only on which side of the trunk will arrive first:
//
//      on the front   hands out at the landing point, palms down, elbows
//                     wide; they give and soak the speed up; face up and
//                     aside; one knee down first when there is time for it;
//      on the back    chin on the chest, back rounded, the seat goes down
//                     first, then the forearms slap the ground;
//      on the side    the near arm out, the far one across, the head held
//                     off, the hip and the shoulder take it.
//
//  There is no switch between the three. The ground side is a VECTOR in the
//  trunk's own frame, read from how the trunk leans and how it is turning
//  (fallkit::groundSide), and the poses are mixed by it: a body that spins half
//  way down turns its hands to the new side smoothly, which is the whole
//  difference between a fall and a canned clip.
//
//  Everything here is a wish. The muscles of ActiveBody have a limited torque,
//  so an arm that meets the ground at 4 m/s gives, and how much it slowed the
//  chest is the solver's answer, not a number in this file.
//
//  On stairs and on a steep slope the fall is not over when the body is down;
//  Tumble takes the muscles from there, still in mode Fall.
// =============================================================================
#pragma once
#include "FallKit.h"
#include "FallRoll.h"
#include "Tumble.h"

namespace pm {

class FallReact : public BodyBehaviour {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);

    BodyMode mode() const override { return BodyMode::Fall; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    // --- what it is doing, for tests, sounds and wounds ---
    const ImpactLog& impacts() const { return m_log; }
    float front() const { return m_front; }      // the mix, they add up to 1
    float back()  const { return m_back; }
    float side()  const { return m_sideW; }
    int   nearArm() const { return m_near; }     // 0 left, 1 right
    bool  reacted() const { return m_clock >= m_delay; }
    float reaction() const { return m_delay; }
    bool  down() const { return m_down > 0.0f; } // the trunk has met the ground
    bool  tumbling() const { return m_tumbling; }
    bool  rolling() const { return m_roll.active(); }    // over the shoulder, on RollPath
    // Legs that have just been broken (BodyLanding::staysDown) neither roll nor
    // come up. Stays set until it is taken back.
    void  setSpent(bool v) { m_spent = v; }

private:
    void shapeFront(const BodySense& s, float t, fallkit::Shape& o) const;
    void shapeBack (const BodySense& s, float t, fallkit::Shape& o) const;
    void shapeSide (const BodySense& s, float t, fallkit::Shape& o) const;
    void shapeRest (const BodySense& s, fallkit::Shape& o) const;
    float stalled(const BodySense& s, float dt);
    void topple(const BodySense& s, float soft, float able, BodyGoal& goal);
    void arms(const BodySense& s, float t, float dt, BodyGoal& goal);
    float rnd01();

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    fallkit::Ease m_ease;
    Pose      m_want;
    ImpactLog m_log;
    Tumble    m_tumble;
    FallRoll  m_roll;
    bool      m_rolled = false;      // one roll to a fall
    bool      m_spent = false;
    bool      m_ran = false;         // it began at a run
    float     m_fromY = 0.0f;        // the ground where it began
    Spring1   m_headlong;            // 0..1, coming in head first
    float     m_loose = 0.0f;        // s left of the way out of a roll
    bool      m_tumbling = false;

    float m_clock = 0.0f;
    float m_delay = 0.12f;           // s before the muscles answer
    float m_down = 0.0f;             // s since the trunk met the ground
    float m_still = 0.0f;            // s it has been lying quietly
    float m_flight = 0.0f;           // s with nothing touching
    float m_stall = 0.0f;            // s stopped half way down
    float m_folded = 0.0f;           // 1 .. 0: it began on the haunches, the legs are spent
    Spring1 m_gx, m_gz;              // the ground side, smoothed as a vector
    float m_front = 1.0f, m_back = 0.0f, m_sideW = 0.0f;
    int   m_near = 0;
    float m_faceSide = 1.0f;         // which way the face turns, front falls
    float m_mood = 0.0f;             // 0..1, how much this one has their wits about them
    int   m_firstKnee = 0;           // which knee goes down first
    // How this one comes to rest: drawn once a fall, so that no two lie alike.
    struct Rest {
        int   leg = 0;               // the one that is drawn up
        float draw = 0.0f;           // ... how far, 0..1
        float arm = 0.0f;            // 0..1, how far up the hand by the face is
        float low = 0.0f;            // 0..1, how far from the body the other hand is
        float roll = 0.0f;           // rad, onto one shoulder
    } m_rest;
    // The hands: where each is going, and whether it has got there.
    struct Hand {
        Vec3  at;                    // where the palm is going
        bool  set = false;
        bool  down = false;          // it has met the ground
        float weight = 0.0f;         // how much of the arm is after it
        float held = 0.0f;           // s on the ground
    } m_hand[2];
    uint32_t m_rng = 1u;
};

} // namespace pm
