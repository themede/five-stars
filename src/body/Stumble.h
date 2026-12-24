// =============================================================================
//  Stumble.h - a toe on a kerb, a step that was not there, a shoe on ice.
//
//  The mirror image of a shove: nobody touched the body, it is the SUPPORT that
//  stopped (or left). What follows is the same race for balance, so it is the
//  same StepRace; this file is how it starts.
//
//      Trip   the foot stays at the edge for a tenth of a second while the body
//             goes on. Caught early in its swing it is pulled up and over; caught
//             late it is put down short and the other foot goes over. At a walk
//             that is the end of it, with a look back at the thing. At a run the
//             body is ahead of every step it takes.
//      Drop   the leg goes on down past where the floor should have been, the
//             knees take it, the arms fly up.
//      Slip   the foot runs away forwards, the hips after it, the body the other
//             way: short quick steps back under it, or down.
//
//  findTrip() is the eye for it: which toe met which edge between two frames.
// =============================================================================
#pragma once
#include "Balance.h"

namespace pm {

class Stumble final : public BodyBehaviour {
public:
    enum class Way : uint8_t { Over, Short, Missed, Skid };   // early catch, late catch, no floor, ice

    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);
    BodyMode mode() const override { return BodyMode::Balance; }
    // Trip: part = the caught foot, point = where on the edge, strength 0..1 how
    // squarely. Drop: part = the foot that found nothing, point = the floor below
    // it. Slip: part = the foot that went, strength 0..1 how slippery.
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    StepRace&       core()       { return m_core; }
    const StepRace& core() const { return m_core; }
    Way   way() const { return m_way; }
    int   foot() const { return m_foot; }

    struct Config {
        float loseSpeed = 3.7f;      // m/s at 1.79 m: a square catch faster than this is a fall
        float catchTime = 0.12f;     // s the toes stay at the edge
    } cfg;

private:
    StepRace m_core;
    Physique m_phys;
    uint32_t m_rng = 1;
    Way      m_way = Way::Over;
    int      m_foot = 0;
    float    rnd();
};

// The gait knows the ground and says itself that a toe will catch
// (Locomotion::Snag: side, pos, rise). It says so while that foot is still a
// stride away, with `pos` where it means to stand beyond the lip; this waits
// for the toe to get there.
class SnagWatch {
public:
    void arm(int side, const Vec3& pos, float rise) { m_side = side; m_pos = pos; m_rise = rise; m_left = 0.7f; }
    void clear() { m_left = 0.0f; }
    bool armed() const { return m_left > 0.0f; }
    // Every frame the gait has the body, with the sense of its pose
    // (senseFromPose, world set). True once: `out` is for Stumble::begin.
    bool update(const HumanRig& rig, const BodySense& s, float dt, BodyEvent& out);

private:
    int   m_side = 0;
    Vec3  m_pos;
    float m_rise = 0.0f, m_left = 0.0f;
};

// Which foot, if any, has run its toes into something on the way from the last
// frame to this one: a kerb or a step (StaticWorld's edges), a low box or a
// lying body (`low`, may be null). Or has come down where the floor is lower
// than `s.groundY` by more than a sole can make up. False = walk on.
bool findTrip(const HumanRig& rig, const BodySense& s, float dt, BodyEvent& out,
              const GrabBox* low = nullptr, int lowN = 0);

} // namespace pm
