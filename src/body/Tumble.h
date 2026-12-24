// =============================================================================
//  Tumble.h - down the stairs, down the slope.
//
//  A fall on the flat is over when the body is down. On anything steep it only
//  starts there, and what happens next is a contest between the slope and the
//  friction of clothes on it. Three things a body does about it, mixed by how
//  fast it is going and how it is turning, never picked from a list:
//
//      roll    going over and over: tucked, forearms round the head, knees
//              up, so that the edges meet the back and the thighs;
//      brake   sliding: arms and legs spread and pressed into the ground,
//              which is all the friction there is to be had;
//      rest    slow, on ground that holds: let go and lie.
//
//  The slope that matters is not the normal under the body. On a staircase
//  every tread is level and the staircase is not, so the grade is read over
//  the length of the body: a line through probes half a metre either way.
//
//  Never stuck: a body that has come to a stop on ground that does not hold it
//  - draped over the edge of a step - is not at rest, it is caught. It heaves:
//  the free limbs swing over to the low side and the hips follow, which is what
//  a person half way down a staircase does without thinking.
//
//  Runs in mode Fall. FallReact hands the body to it and takes it back.
// =============================================================================
#pragma once
#include "FallKit.h"

namespace pm {

class Tumble : public BodyBehaviour {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);

    BodyMode mode() const override { return BodyMode::Fall; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    // The ground over the length of a body: how steep, which way is down, and
    // how much of that is steps rather than a slope.
    struct Grade {
        float angle = 0.0f;          // rad
        Vec3  down;                  // flat, unit, downhill (0 on the level)
        float steps = 0.0f;          // m, how far the ground strays from that line
        float drop = 0.0f;           // m, how far the ground falls 1 m downhill
        float below = 0.0f;          // m, how much further down there is to go close by
    };
    static Grade gradeUnder(const BodySense& s) { return gradeAt(s, s.com); }
    static Grade gradeAt(const BodySense& s, const Vec3& com);    // the same for where it is going to be
    // Is this ground one a body goes on moving on?
    // Not above 16 degrees, and not on the last step or two of a staircase.
    static bool holds(const Grade& g) { return g.angle < 0.28f || (g.steps > 0.02f && g.below < 0.30f); }
    static bool wanted(const BodySense& s);

    const ImpactLog& impacts() const { return m_log; }
    const Grade& grade() const { return m_grade; }
    float rolling() const { return m_roll.value; }     // 0..1
    float braking() const { return m_brake.value; }
    int   heaves() const { return m_heaves; }          // times it had to free itself
    bool  finished() const { return m_done; }

private:
    void downStairs(const BodySense& s, float w, fallkit::Shape& o, BodyGoal& goal) const;

    const HumanRig* m_rig = nullptr;
    Physique m_phys;
    fallkit::Ease m_ease;
    Pose     m_want;
    ImpactLog m_log;
    Grade    m_grade;
    Spring1  m_roll, m_brake;
    float m_clock = 0.0f;
    float m_slow = 0.0f;             // s of hardly moving
    float m_heave = 0.0f;            // s left of the present heave
    float m_heaveRest = 0.0f;        // s until the next one may start
    int   m_heaves = 0;
    float m_heaveSide = 1.0f;
    bool  m_done = false;
    uint32_t m_rng = 1u;
};

} // namespace pm
