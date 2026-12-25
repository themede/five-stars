#pragma once
#include "../core/Math.h"

namespace pm {

// Hair follows the actual animated head. Offsets are in the mesh's bind
// frame so the strand roots can be skinned normally in all render passes.
struct HairPose {
    Vec3 offset;                  // tip deflection of a long lock, metres
    float flutter = 0.0f;         // strength of the travelling ripple
    Vec3 turn;                    // angular lag, radians
    float exposure = 0.0f;        // local wind after sheltering
};

class HairMotion {
public:
    static Vec3 centre(const Mat4& head) {
        return transformPoint(head, Vec3(0, 1.678f, 0));
    }

    const HairPose& pose() const { return m_pose; }

    // Call once after choosing the walking or seated skin palette. Submitting
    // a second shadow cascade must not advance physics another frame.
    void update(const Mat4& head, const Vec3& wind, float dt, bool seated = false) {
        if (dt <= 0.0f) return;
        const Vec3 p = centre(head);
        Vec3 axis[3];
        for (int i = 0; i < 3; ++i)
            axis[i] = normalize(Vec3(head.m[i][0], head.m[i][1], head.m[i][2]));
        auto local = [&](Vec3 v) { return Vec3(dot(axis[0],v), dot(axis[1],v), dot(axis[2],v)); };
        // A respawn, camera cut into a vehicle, or debugger pause is not an
        // impulse. Reset the reference frame before differencing positions.
        if (!m_ready || dt > .25f || seated != m_seated ||
            lengthSq(p - m_prev) > sq(.46f + (seated ? 95.0f : 18.0f) * dt)) {
            *this = HairMotion{};
            m_ready = true;
            m_seated = seated;
            m_prev = p;
            for (int i = 0; i < 3; ++i) m_axis[i] = axis[i];
            return;
        }
        const float inv = 1.0f / std::max(dt, 1e-5f);
        Vec3 spin;
        for (int i = 0; i < 3; ++i) {
            spin += cross(m_axis[i], axis[i]);
            m_axis[i] = axis[i];
        }
        const Vec3 omega = local(spin) * (.5f * inv);
        const Vec3 velocity = (p - m_prev) * inv;
        m_prev = p;
        // Filter the measured velocity before differentiating it. This also
        // suppresses submillimetre IK jitter at high frame rates.
        const Vec3 previous = m_velocity;
        m_velocity = dampV(previous, velocity, 25.0f, dt);
        const Vec3 acceleration = limit((m_velocity - previous) * inv, 32.0f);
        const Vec3 relativeAir = seated ? Vec3() : wind - m_velocity;
        const Vec3 down = local(Vec3(0,-1,0));
        Vec3 target = local(relativeAir) * .0036f - local(acceleration) * .00165f
                    + (down + Vec3(0,1,0)) * .076f;
        target.y *= .40f;
        follow(m_pose.offset, m_speed, limit(target, .054f), 16.0f, dt);
        follow(m_pose.turn, m_spin, limit(omega * -.052f, .26f), 20.0f, dt);
        m_pose.offset = limit(m_pose.offset, .061f);
        m_pose.turn = limit(m_pose.turn, .29f);
        const float energy = length(relativeAir) * .10f + length(omega) * .09f +
                             length(acceleration) * .014f;
        m_pose.flutter = damp(m_pose.flutter, saturate(energy), 8.0f, dt);
        m_pose.exposure = damp(m_pose.exposure, seated ? 0.0f : saturate(length(wind) * .35f), 7.0f, dt);
    }

private:
    static Vec3 limit(Vec3 v, float r) {
        const float d = lengthSq(v);
        return d > r*r ? v * (r/std::sqrt(d)) : v;
    }
    // Exact underdamped oscillator for a held target. The lock can swing
    // through its rest pose after braking, even with a long frame.
    static void follow(Vec3& x, Vec3& v, Vec3 target, float w, float dt) {
        const float d = .54f*w, f = std::sqrt(w*w-d*d);
        const float c = std::cos(f*dt), s = std::sin(f*dt)/f, decay = std::exp(-d*dt);
        const Vec3 dx = x - target;
        x = target + (dx * c + (v + dx * d) * s) * decay;
        v = (v * c - (v*d + dx*(w*w)) * s) * decay;
    }
    HairPose m_pose;
    Vec3 m_prev, m_axis[3], m_velocity, m_speed, m_spin;
    bool m_ready = false, m_seated = false;
};

} // namespace pm
