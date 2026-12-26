// =============================================================================
//  HelperBones.h - joints that keep their thickness when they bend.
//
//  Two bones that share a point put it on the straight line between their two
//  places, so a knee bent far loses half its section. A helper bone turns half
//  the way: a point shared e : 1-e becomes (1-e)^2 of the one, 2e(1-e) of the
//  helper and e^2 of the other, and each of the two steps is half as long.
//
//  Files keep the plain bones of the rig. withHelpers() deals the shares out when
//  a mesh of the anatomical body, or cloth cut on it, goes to the card; the
//  helpers themselves follow from the pose alone (Renderer::setBones).
//  The slots are those of anim/Hands.h; the scheme is docs/anatomy/arm.md, "Bends".
// =============================================================================
#pragma once
#include "Hands.h"
#include "Skeleton.h"

namespace pm {

enum HelperBone { kHelpShoulder, kHelpElbow, kHelpTurn, kHelpWrist, kArmHelpers, kHelpHip = 0, kHelpKnee, kHelpAnkle, kLegHelpers };

inline float helperEase(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }

// `at` is the point in the bind pose. Weights are bytes that add up to 255 and still do afterwards.
inline void withHelpers(const Vec3& at, uint8_t bone[4], uint8_t weight[4]) {
    struct Share { int b; float w; } s[16]; int n = 0;
    auto add = [&](int b, float w) { if (w <= 0) return; for (int i = 0; i < n; ++i) if (s[i].b == b) { s[i].w += w; return; } if (n < 16) s[n++] = { b, w }; };
    for (int i = 0; i < 4; ++i) add(bone[i], weight[i] / 255.0f);
    auto mine = [](int b, int side, int part) {                 // 0 trunk, 1 upper arm, 2 forearm, 3 hand and fingers, 4 thigh, 5 calf, 6 foot
        const int a = 9 + side * 5, l = 18 + side * 4;
        if (part == 0) return b < 9 || b == 13;
        if (part == 3) return b == a + 2 || b == a + 3 || (isFingerBone(b) && rigBone(b) == a + 2);
        if (part < 3)  return b == a + part - 1;
        return part == 6 ? b == l + 2 || b == l + 3 : b == l + part - 4;
    };
    auto split = [&](int side, int from, int to, int helper) {
        float a = 0, b = 0; for (int i = 0; i < n; ++i) { if (mine(s[i].b, side, from)) a += s[i].w; else if (mine(s[i].b, side, to)) b += s[i].w; }
        if (a <= 0 || b <= 0) return;
        const float e = b / (a + b);
        for (int i = 0; i < n; ++i) { if (mine(s[i].b, side, from)) s[i].w *= 1 - e; else if (mine(s[i].b, side, to)) s[i].w *= e; }
        add(helper, 2 * e * (1 - e) * (a + b));
    };
    for (int side = 0; side < 2; ++side) {
        const int A = kArmHelperFirst + side * 5, L = kLegHelperFirst + side * 5;
        split(side, 0, 1, A + kHelpShoulder); split(side, 1, 2, A + kHelpElbow); split(side, 2, 3, A + kHelpWrist);
        split(side, 0, 4, L + kHelpHip); split(side, 4, 5, L + kHelpKnee); split(side, 5, 6, L + kHelpAnkle);
        // The skin of the forearm turns with the hand more and more towards the wrist.
        const int fore = 10 + side * 5; const float r = helperEase(1.115f, 0.935f, at.y);
        for (int i = 0, m = n; i < m; ++i) if (s[i].b == fore) { const float w = s[i].w * r; s[i].w -= w; add(A + kHelpTurn, w); }
    }
    for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) if (s[j].w > s[i].w) std::swap(s[i], s[j]);
    const int k = n < 4 ? n : 4; float sum = 0; for (int i = 0; i < k; ++i) sum += s[i].w;
    int left = 255;
    for (int i = 3; i >= 1; --i) { const int w = i < k ? (int)(s[i].w / sum * 255.0f + 0.5f) : 0; bone[i] = (uint8_t)(w ? s[i].b : 0); weight[i] = (uint8_t)w; left -= w; }
    bone[0] = (uint8_t)s[0].b; weight[0] = (uint8_t)left;
}

// Fills the slots of the helpers in a skinning palette whose first bones are the rig's.
inline void placeHelpers(Mat4* m) {
    static const HumanRig rig = [] { HumanRig r; r.build(); return r; }();
    struct Turn { Quat q; float size; };
    auto turnOf = [&](int b) { const Mat4& a = m[b]; const Vec3 x(a.m[0][0], a.m[0][1], a.m[0][2]), y(a.m[1][0], a.m[1][1], a.m[1][2]), z(a.m[2][0], a.m[2][1], a.m[2][2]);
        const float lx = length(x), ly = length(y), lz = length(z); if (lx < 1e-6f || ly < 1e-6f || lz < 1e-6f) return Turn{ Quat::identity(), 1 };
        return Turn{ normalize(quatFromBasis(x * (1 / lx), y * (1 / ly), z * (1 / lz))), (lx + ly + lz) / 3 }; };
    auto put = [&](int slot, const Quat& q, float size, int joint) {       // turned so, with the joint where `joint` has it
        const Vec3 at = rig.skel.bindWorldPos[(size_t)joint], to = transformPoint(m[joint], at); Mat4 r = matFromQuatPos(q, Vec3());
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) r.m[i][j] *= size;
        const Vec3 p = to - transformPoint(r, at); r.m[3][0] = p.x; r.m[3][1] = p.y; r.m[3][2] = p.z; m[slot] = r; };
    // Half of the way of the arm against the chest, always round the outside: past 180 degrees the short way leads
    // through the ribs. The sign is taken against an arm half raised to the side, which no pose is 180 from.
    auto raised = [](Quat r, int side) { if (dot(r, Quat::rotZ(side ? 1.2f : -1.2f)) < 0) r = Quat(-r.x, -r.y, -r.z, -r.w);
        const float s = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z); if (s < 1e-5f) return Quat::identity(); const float half = std::atan2(s, r.w) * 0.5f, k = std::sin(half) / s; return Quat(r.x * k, r.y * k, r.z * k, std::cos(half)); };
    const Turn chest = turnOf(rig.chest), pelvis = turnOf(rig.pelvis);
    for (int i = 0; i < 2; ++i) {
        const Turn u = turnOf(rig.upperarm[i]), l = turnOf(rig.lowerarm[i]), h = turnOf(rig.hand[i]), t = turnOf(rig.thigh[i]), c = turnOf(rig.calf[i]), f = turnOf(rig.foot[i]);
        const int A = kArmHelperFirst + i * 5, L = kLegHelperFirst + i * 5;
        const Quat rel = conjugate(l.q) * h.q; Quat turn(0, rel.y, 0, rel.w); turn = std::fabs(rel.y) + std::fabs(rel.w) < 1e-5f ? Quat::identity() : normalize(turn);      // limbs point along -Y in the bind pose
        put(A + kHelpShoulder, chest.q * raised(conjugate(chest.q) * u.q, i), (chest.size + u.size) * .5f, rig.upperarm[i]);
        put(A + kHelpElbow, slerp(u.q, l.q, .5f), (u.size + l.size) * .5f, rig.lowerarm[i]);
        put(A + kHelpTurn, l.q * slerp(Quat::identity(), turn, .55f), l.size, rig.hand[i]);
        put(A + kHelpWrist, l.q * slerp(Quat::identity(), rel * conjugate(turn), .5f) * turn, (l.size + h.size) * .5f, rig.hand[i]);
        put(L + kHelpHip, slerp(pelvis.q, t.q, .5f), (pelvis.size + t.size) * .5f, rig.thigh[i]);
        put(L + kHelpKnee, slerp(t.q, c.q, .5f), (t.size + c.size) * .5f, rig.calf[i]);
        put(L + kHelpAnkle, slerp(c.q, f.q, .5f), (c.size + f.size) * .5f, rig.foot[i]);
    }
}

} // namespace pm
