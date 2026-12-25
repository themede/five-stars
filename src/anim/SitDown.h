// =============================================================================
//  SitDown.h - on to a chair or a bench, and up again.
//
//  The walk ends a pace away from the seat. From there on it is steps: the body
//  turns its back to the seat and comes up against it, one foot at a time, then
//  the hips go back and down while the trunk leans over the feet, and the pose
//  ends as the one the seated solver makes. Getting up is the same way back, and
//  a step clear of the furniture.
//
//  A foot is planted or it is stepping, and never both feet at once. Going down
//  can be thought better of at any moment. tests/sit_down.cpp measures it.
// =============================================================================
#pragma once
#include "Seated.h"

namespace pm {

struct SeatPlace {
    Vec3  at;                           // on the floor under the backrest
    float yaw = 0.0f;                   // the way the sitter looks
    float height = 0.45f, depth = 0.42f;
    float room = 1.0e6f;                // from the backrest to a table in front of it
    Vec3  clear;                        // on the floor: where the body is free of it all
};

class SitDown {
public:
    void init(HumanRig* rig);
    void reset();

    // The body at `feet` facing `yaw`, in the pose it walked here in (null: standing).
    void sit(const SeatPlace& s, const Vec3& feet, float yaw, const Pose* from = nullptr);
    void stand();                       // from the seat, or on the way to it

    bool  active() const { return m_stage != Stage::None; }
    bool  seated() const { return m_stage == Stage::Down && m_u >= 1.0f; }
    bool  leaving() const { return m_leave; }
    // On its feet, between the seat and the way off: free to walk.
    bool  canWalkOff() const { return m_stage == Stage::Out || (m_stage == Stage::In && m_t < 0.30f); }
    bool  consumeFinished() { const bool f = m_finished; m_finished = false; return f; }
    Vec3  feet() const { return m_feet; }
    float yaw() const { return m_yaw; }
    bool  planted(int side) const { return m_planted[side]; }
    void  update(float dt, Pose& out);

private:
    enum class Stage : uint8_t { None, In, Down, Out };
    static constexpr int kMost = 12;
    struct Step { int foot; Vec3 to; float yaw; };
    void plan(const Vec3& to, float yaw);
    void solve(const Vec3& pelvis, float yaw, float bend, float seat, const Vec3* foot, const float* footYaw,
               const float* footPitch, const Pose& seated, Pose& out);
    Vec3 ankle(const Vec3& centre, float yaw, int side) const;
    float standY() const;

    HumanRig* m_rig = nullptr;
    SeatPlace m_seat;
    SeatRig   m_chair;
    SeatedPose m_seated;
    Stage m_stage = Stage::None;
    bool  m_leave = false, m_finished = false;
    Vec3  m_stand;                      // the ground under the hips, back to the seat
    // the steps under way
    Step  m_step[kMost];
    int   m_steps = 0;
    float m_t = 0.0f;
    Vec3  m_foot[2], m_from0, m_to0;
    float m_footYaw[2] = { 0, 0 }, m_yaw0 = 0.0f, m_yaw1 = 0.0f, m_hip0 = 0.0f;
    // 0 on the feet, 1 on the seat
    float m_u = 0.0f, m_rate = 0.0f, m_idle = 0.0f;
    float m_fade = 0.0f;
    Pose  m_fromPose, m_seatPose, m_own;
    Vec3  m_feet;
    float m_yaw = 0.0f;
    bool  m_planted[2] = { true, true };
};

} // namespace pm
