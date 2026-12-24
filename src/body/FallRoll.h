// =============================================================================
//  FallRoll.h - a fall with too much speed goes on as a roll.
//
//  A hard shove or a trip at a run throws the body off its feet already
//  turning. Arms cannot stop that, and somebody who tries lands on the head. A
//  person lets it go on: over the arm, the shoulder, the back.
//
//  The roll itself is the one the dive and the landing use (RollPath in
//  Dive.h), only that it starts in the middle: the trunk is already well over
//  and both feet are in the air. So the path is run dry to the moment where it
//  is turned as far as the body is, moved to where the body is, and let in
//  from there, no faster than the body falls. Then one of two things:
//
//      up        a person who is all right comes up on the feet with it;
//      let go    the others are let out of it half way, on the back or the
//                hip, and the solver has them from there.
// =============================================================================
#pragma once
#include "FallKit.h"
#include "Dive.h"

namespace pm {

class FallRoll {
public:
    enum class State : uint8_t { Off, On, LetGo, Up, Lost };     // the last three: this frame it ended

    void init(const HumanRig& rig, const Physique& phys);
    void reset() { m_state = State::Off; m_path.reset(); }
    // Is this a fall that turns over anyway, or one too fast to stop?
    static bool wanted(const BodySense& s);
    // `up` = come up on the feet with it.
    bool begin(const BodySense& s, bool up);
    // Writes pose, strength and path of the goal.
    State update(const BodySense& s, float dt, BodyGoal& goal);

    State state() const { return m_state; }
    bool  active() const { return m_state == State::On; }
    const RollPath& path() const { return m_path; }

    // How far over its heading the trunk is turned, rad, -pi..pi.
    static float over(const BodySense& s, const Vec3& dir);
    // ... and how fast it is turning.
    static float overRate(const BodySense& s, const Vec3& dir);

private:
    float overOf(const Pose& p) const;

    const HumanRig* m_rig = nullptr;
    RollPath  m_path;
    Pose      m_from, m_out, m_mix;
    AcroWorld m_world;
    Vec3      m_dir;
    Vec3      m_vel;                 // the body's as it began
    Vec3      m_off;                 // from the path to the body, gone as it lands
    Vec3      m_com;                 // the com as it began
    float     m_y0 = 0.0f;           // ... its height
    float     m_spin = 0.0f;         // rad/s it was turning over at
    float     m_t = 0.0f;
    float     m_land = 0.2f;         // s until the shoulder is down
    float     m_rate = 1.0f;         // path seconds per second until then
    float     m_turned = 0.0f, m_last = 0.0f;      // rad round, counted on
    float     m_letGo = 99.0f;       // rad at which it is let go
    State     m_state = State::Off;
};

} // namespace pm
