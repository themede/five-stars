// =============================================================================
//  TrunkClear.h - the trunk as something an arm or a gun cannot be in, and the
//  arm solver of the layers that put a hand somewhere. Header only.
//
//  The trunk is one flattened tube from the hips to the collar, sized by the
//  body plan, on the spine of the finished pose. It is asked two things: how far
//  a point is inside, and which way is out.
//
//  solveTwoBoneIK (Skeleton.h) is made for legs: it lays the front of both bones
//  on the side the joint points to. A knee points forward and an elbow back, so
//  an arm solved with it is rolled half a turn against the one the gait swings,
//  and any blend between the two takes the hand through anywhere. solveArmIK
//  lays the front of the bones on the inside of the elbow, where the gait has it.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include "Skeleton.h"

namespace pm {

class TrunkClear {
public:
    TrunkClear(const HumanRig& rig, const Pose& pose) {
        const auto P = [&](BodyZone z) { return rig.plan.at(z); };
        const int bone[5] = { rig.pelvis, rig.spine1, rig.spine2, rig.chest, rig.chest };
        const BodyZone zone[5] = { BodyZone::Pelvis, BodyZone::Belly, BodyZone::Waist, BodyZone::Chest, BodyZone::Chest };
        // Half depth and half width, measured on the reference mesh.
        const float deep[5] = { 0.120f, 0.124f, 0.150f, 0.150f, 0.128f };
        const float wide[5] = { 0.200f, 0.150f, 0.190f, 0.192f, 0.180f };
        for (int i = 0; i < 5; ++i) {
            m_at[i] = pose.worldPos[(size_t)bone[i]];
            const Quat q = pose.worldRot[(size_t)bone[i]];
            m_x[i] = rotate(q, Vec3(1, 0, 0)); m_z[i] = rotate(q, Vec3(0, 0, 1));
            const Vec3 f = P(zone[i]);
            m_r[i] = deep[i] * f.z;
            m_h[i] = std::max(wide[i] * f.x - m_r[i], 0.0f);
        }
        m_at[4] = lerp(m_at[3], pose.worldPos[(size_t)rig.neck], 0.72f);
        for (int s = 0; s < 2; ++s) { m_hip[s] = pose.worldPos[(size_t)rig.thigh[s]]; m_knee[s] = pose.worldPos[(size_t)rig.calf[s]]; }
        m_leg = 0.098f * std::max(P(BodyZone::Thigh).x, P(BodyZone::Thigh).z);
    }
    // Metres a ball of radius `skin` at `p` is inside; `out` = the way out, unit.
    float inside(const Vec3& p, float skin, Vec3* out = nullptr) const {
        float worst = 0.0f;
        for (int i = 0; i < 4; ++i) {
            const Vec3 d = m_at[i + 1] - m_at[i];
            const float raw = dot(p - m_at[i], d) / std::max(lengthSq(d), 1e-6f);
            // Past either end it thins out instead of stopping at a wall.
            if ((raw < 0.0f && i > 0) || (raw > 1.0f && i < 3)) continue;
            const float t = saturate(raw), past = std::fabs(raw - t) * length(d);
            const Vec3 e = p - (m_at[i] + d * t);
            const Vec3 X = normalizeSafe(lerp(m_x[i], m_x[i + 1], t), m_x[i]), Z = normalizeSafe(lerp(m_z[i], m_z[i + 1], t), m_z[i]);
            const float h = lerpf(m_h[i], m_h[i + 1], t), r = lerpf(m_r[i], m_r[i + 1], t);
            const float x = dot(e, X), z = dot(e, Z), ax = std::max(std::fabs(x) - h, 0.0f);
            const float len = std::sqrt(ax * ax + z * z);
            const float in = r + skin - past - len;
            if (in <= worst) continue;
            worst = in;
            if (out) *out = len > 1e-4f ? normalizeSafe(X * (x < 0.0f ? -ax : ax) + Z * z, Z) : Z;
        }
        return worst;
    }
    // The same against the thighs: what is held low meets a knee on its way up.
    float insideLegs(const Vec3& p, float skin, Vec3* out = nullptr) const {
        float worst = 0.0f;
        for (int s = 0; s < 2; ++s) {
            const Vec3 d = m_knee[s] - m_hip[s];
            const Vec3 e = p - (m_hip[s] + d * saturate(dot(p - m_hip[s], d) / std::max(lengthSq(d), 1e-6f)));
            const float in = m_leg + skin - length(e);
            if (in <= worst) continue;
            worst = in;
            if (out) *out = normalizeSafe(e, Vec3(0, 1, 0));
        }
        return worst;
    }
private:
    Vec3  m_hip[2], m_knee[2];
    float m_leg = 0.1f;
    Vec3  m_at[5], m_x[5], m_z[5];
    float m_r[5], m_h[5];
};

// The elbow goes round the line from the shoulder to the wrist, outwards, until
// the sleeve lies on the ribs and not in them. `bend` = towards the elbow, unit
// and square to that line.
inline Vec3 clearElbow(const TrunkClear& trunk, const HumanRig& rig, const Vec3& chestRight, int side,
                       const Vec3& sh, const Vec3& wrist, float L1, float L2, Vec3 bend, float w = 1.0f) {
    const Vec3 d = wrist - sh;
    const float dl = clampf(length(d), std::fabs(L1 - L2) + 0.01f, (L1 + L2) * 0.995f);
    const Vec3 u = normalizeSafe(d, Vec3(0, -1, 0));
    const float ca = clampf((L1 * L1 + dl * dl - L2 * L2) / (2.0f * L1 * dl), -1.0f, 1.0f);
    const float sa = std::sqrt(std::max(0.0f, 1.0f - ca * ca));
    if (L1 * sa < 0.02f) return bend;
    const float sleeve = 0.048f * rig.plan.at(BodyZone::Forearm).x;
    const Vec3 away = chestRight * (side == 1 ? 1.0f : -1.0f);
    const Vec3 aside = normalizeSafe(away - u * dot(away, u), bend);
    for (int it = 0; it < 8; ++it) {
        const Vec3 e = sh + u * (L1 * ca) + bend * (L1 * sa), end = sh + u * dl;
        float in = 0.0f;
        for (int k = 0; k < 3; ++k) in = std::max(in, trunk.inside(lerp(e, end, 0.3f * (float)k), sleeve) / (1.0f - 0.3f * (float)k));
        if (in <= 0.001f) break;
        bend = normalizeSafe(bend + aside * std::min(1.2f * w * in / (L1 * sa), 0.6f), bend);
    }
    return bend;
}

// Shoulder and elbow so that the wrist is at `wrist`. World rotations of the two
// bones are left valid, everything below them is not.
inline void solveArmIK(Pose& pose, const Skeleton& sk, int upper, int lower, const Vec3& wrist,
                       const Vec3& pole, float L1, float L2, float w = 1.0f) {
    const Vec3 sh = pose.worldPos[(size_t)upper], d = wrist - sh;
    const float dl = clampf(length(d), std::fabs(L1 - L2) + 0.01f, (L1 + L2) * 0.995f);
    const Vec3 u = normalizeSafe(d, Vec3(0, -1, 0));
    const Vec3 v = normalizeSafe(pole - u * dot(pole, u), normalizeSafe(Vec3(0, -1, 0) + u * u.y, Vec3(0, 0, -1)));
    const float ca = clampf((L1 * L1 + dl * dl - L2 * L2) / (2.0f * L1 * dl), -1.0f, 1.0f);
    const float sa = std::sqrt(std::max(0.0f, 1.0f - ca * ca));
    const Vec3 mid = sh + u * (L1 * ca) + v * (L1 * sa), end = sh + u * dl;
    const Quat a = boneLook(normalizeSafe(mid - sh, Vec3(0, -1, 0)), v * -1.0f);
    const Quat b = boneLook(normalizeSafe(end - mid, Vec3(0, -1, 0)), v * -1.0f);
    const int pa = sk.bones[(size_t)upper].parent;
    const Quat above = pa >= 0 ? pose.worldRot[(size_t)pa] : Quat::identity();
    Quat& lu = pose.localRot[(size_t)upper];
    Quat& ll = pose.localRot[(size_t)lower];
    lu = slerp(lu, conjugate(above) * a, w);
    pose.worldRot[(size_t)upper] = above * lu;
    ll = slerp(ll, conjugate(pose.worldRot[(size_t)upper]) * b, w);
    pose.worldRot[(size_t)lower] = pose.worldRot[(size_t)upper] * ll;
}

} // namespace pm
