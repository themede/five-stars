// =============================================================================
//  FolkGait.h - a pair of feet that carry somebody along.
//
//  The body is moved from outside, along whatever line it likes; the feet keep up.
//  A foot on the ground is a place in the world and stays there until it is lifted,
//  so nothing can slide, on a bend or in a side-step. Where it comes down next is
//  worked out from where the body will be by then.
//
//  At a stop the foot in the air is put down and the other brought beside it;
//  turning on the spot is done in small steps too.
// =============================================================================
#pragma once
#include "FolkPose.h"

namespace pm {

class FolkFeet {
public:
    // The height of the floor under a foot; `near_` is about where it is.
    struct Floor { virtual ~Floor() = default; virtual float under(float x, float z, float near_) const = 0; };

    void place(const Vec3& pos, float yaw, float scale, uint32_t seed);
    // The body is at `pos` facing `yaw` now, and going at `vel`.
    void step(float dt, const Vec3& pos, float yaw, const Vec3& vel, const Floor& floor);

    // For folkWalk, and where to draw what comes out of it.
    void stride(FolkStride& out) const;
    Vec3  at() const { return Vec3(m_pos.x, m_y, m_pos.z); }
    float yaw() const { return m_yaw; }
    bool  still() const { return m_speed < 0.05f && !m_foot[0].air && !m_foot[1].air; }

    // For tests: the part of the sole that is on the ground, if any.
    bool  contact(int side, Vec3& p) const;

private:
    struct Foot {
        Vec3  at, from, to;            // the ankle's place on the floor; where it left; where it is going
        float yaw = 0, fromYaw = 0;
        float u = 0;                   // through the air, 0..1
        bool  air = false, own = false;    // `own`: on its own clock, not the walk's
    };
    Vec3  rest(int side, const Vec3& pos, float yaw) const;
    // As high as the higher of heel and ball: a foot on a stair does not go through the next one.
    float ground(const Vec3& at, float yaw, const Floor& floor) const;
    float pitch(int side) const;
    float phaseOf(int side) const { return wrap01(m_phase + (side ? 0.5f : 0.0f)); }
    void  lift(Foot& f, bool own) const { f.air = true; f.own = own; f.u = 0; f.from = f.at; f.fromYaw = f.yaw; }

    Vec3  m_pos;
    float m_yaw = 0, m_y = 0, m_scale = 1, m_speed = 0, m_phase = 0, m_wide = 0.075f, m_turn = 0, m_slope = 0, m_hips = 2.0f;
    bool  m_walking = false;
    Foot  m_foot[2];
};

} // namespace pm
