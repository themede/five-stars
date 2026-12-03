// =============================================================================
//  phys_human.h - a plain human of sixteen rigid parts, for the physics tests
//  and phys_view (header only).
//
//  The real builder (stage F8, src/phys/Ragdoll) takes the sizes from the
//  character's rig and the limits from phys_ragdoll with their anatomical
//  asymmetry; this one is a fixed 1.8 m, 75 kg body that only has to be a
//  fair load for the solver: the right masses, the right joint kinds, limits
//  that bend the right way.
// =============================================================================
#pragma once
#include <vector>
#include "../src/phys/World.h"

namespace pm {

// A plain human of sixteen parts, standing, 1.8 m and 75 kg, facing +Z, left
// arm along +X. Limits are symmetric here; the real builder (stage F8) takes
// them from phys_ragdoll with the anatomical asymmetry.
struct Human {
    int body[16];
    std::vector<int> joints;
};

inline int addPart(RigidSet& rs, int group, RigidShapeKind k, const Vec3& at, const Quat& q,
                   const Vec3& half, float radius, float mass) {
    RigidBody b;
    b.shape = k;
    b.x = at;
    b.q = q;
    b.half = half;
    b.radius = radius;
    b.group = group;
    b.friction = 0.8f;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return rs.addBody(b);
}

// Joint at world point `at`, frame X along `axis`, Y along `up` (made square).
inline int addJoint(RigidSet& rs, int child, int parent, JointKind kind, const Vec3& at,
                    const Vec3& axis, const Vec3& up, float swingY, float swingZ, float tmin, float tmax) {
    const Vec3 bx = normalize(axis);
    const Vec3 bz = normalize(cross(bx, up));
    const Vec3 by = cross(bz, bx);
    const Quat F = quatFromBasis(bx, by, bz);
    const RigidBody& a = rs.body(child);
    const RigidBody& b = rs.body(parent);
    Joint j;
    j.a = child; j.b = parent;
    j.kind = kind;
    j.pa = rotate(conjugate(a.q), at - a.x);
    j.pb = rotate(conjugate(b.q), at - b.x);
    j.fa = conjugate(a.q) * F;
    j.fb = conjugate(b.q) * F;
    j.swingY = swingY * DEG2RAD; j.swingZ = swingZ * DEG2RAD;
    j.twistMin = tmin * DEG2RAD; j.twistMax = tmax * DEG2RAD;
    return rs.addJoint(j);
}

inline Human buildHuman(RigidSet& rs, const Quat& turn, const Vec3& lift) {
    Human h;
    const int g = rs.newGroup();
    const float M = 75.0f;
    auto P = [&](const Vec3& p) { return rotate(turn, p) + lift; };
    const Quat side = turn * Quat::rotZ(0.5f * PI);   // capsule Y along X
    const RigidShapeKind Cap = RigidShapeKind::Capsule, Box = RigidShapeKind::Box, Sph = RigidShapeKind::Sphere;
    h.body[0] = addPart(rs, g, Box, P(Vec3(0, 0.98f, 0)), turn, Vec3(0.16f, 0.09f, 0.10f), 0, 0.142f * M);   // pelvis
    h.body[1] = addPart(rs, g, Cap, P(Vec3(0, 1.15f, 0)), turn, Vec3(0, 0.05f, 0), 0.12f, 0.139f * M);        // abdomen
    h.body[2] = addPart(rs, g, Box, P(Vec3(0, 1.37f, 0)), turn, Vec3(0.17f, 0.12f, 0.11f), 0, 0.216f * M);   // chest
    h.body[3] = addPart(rs, g, Sph, P(Vec3(0, 1.66f, 0)), turn, Vec3(), 0.11f, 0.081f * M);                   // head
    for (int s = 0; s < 2; ++s) {
        const float sx = s == 0 ? 1.0f : -1.0f;                                                                // 0 left (+X)
        h.body[4 + s]  = addPart(rs, g, Cap, P(Vec3(sx * 0.36f, 1.45f, 0)), side, Vec3(0, 0.10f, 0), 0.05f, 0.028f * M);   // upper arm
        h.body[6 + s]  = addPart(rs, g, Cap, P(Vec3(sx * 0.64f, 1.45f, 0)), side, Vec3(0, 0.09f, 0), 0.04f, 0.016f * M);   // forearm
        h.body[8 + s]  = addPart(rs, g, Box, P(Vec3(sx * 0.86f, 1.45f, 0)), turn, Vec3(0.08f, 0.02f, 0.045f), 0, 0.006f * M);  // hand
        h.body[10 + s] = addPart(rs, g, Cap, P(Vec3(sx * 0.10f, 0.70f, 0)), turn, Vec3(0, 0.13f, 0), 0.075f, 0.100f * M);   // thigh
        h.body[12 + s] = addPart(rs, g, Cap, P(Vec3(sx * 0.10f, 0.28f, 0)), turn, Vec3(0, 0.15f, 0), 0.055f, 0.0465f * M);  // shin
        h.body[14 + s] = addPart(rs, g, Box, P(Vec3(sx * 0.10f, 0.035f, 0.05f)), turn, Vec3(0.05f, 0.035f, 0.12f), 0, 0.0145f * M);  // foot
    }
    const Vec3 X = rotate(turn, Vec3(1, 0, 0)), Y = rotate(turn, Vec3(0, 1, 0)), Z = rotate(turn, Vec3(0, 0, 1));
    const JointKind C = JointKind::Cone, H = JointKind::Hinge, U = JointKind::Universal;
    h.joints.push_back(addJoint(rs, h.body[1], h.body[0], C, P(Vec3(0, 1.06f, 0)), Y, X, 25, 20, -20, 20));   // abdomen-pelvis
    h.joints.push_back(addJoint(rs, h.body[2], h.body[1], C, P(Vec3(0, 1.25f, 0)), Y, X, 32, 25, -30, 30));   // chest-abdomen
    h.joints.push_back(addJoint(rs, h.body[3], h.body[2], C, P(Vec3(0, 1.53f, 0)), Y, X, 55, 40, -70, 70));   // neck
    for (int s = 0; s < 2; ++s) {
        const float sx = s == 0 ? 1.0f : -1.0f;
        const Vec3 out = X * sx;
        h.joints.push_back(addJoint(rs, h.body[4 + s], h.body[2], C, P(Vec3(sx * 0.21f, 1.45f, 0)), out, Y, 100, 85, -80, 80));  // shoulder
        // Elbow: flexion brings the forearm forward (+Z); see the axis notes in STATUS.
        h.joints.push_back(addJoint(rs, h.body[6 + s], h.body[4 + s], H, P(Vec3(sx * 0.51f, 1.45f, 0)), Y * -sx, Z, 0, 0, 0, 145));
        h.joints.push_back(addJoint(rs, h.body[8 + s], h.body[6 + s], U, P(Vec3(sx * 0.77f, 1.45f, 0)), out, Y, 70, 25, 0, 0));   // wrist
        h.joints.push_back(addJoint(rs, h.body[10 + s], h.body[0], C, P(Vec3(sx * 0.10f, 0.90f, 0)), Y * -1.0f, X, 70, 35, -40, 40));  // hip
        // Knee: flexion takes the foot back (-Z), a positive turn about +X.
        h.joints.push_back(addJoint(rs, h.body[12 + s], h.body[10 + s], H, P(Vec3(sx * 0.10f, 0.49f, 0)), X, Y, 0, 0, 0, 140));
        h.joints.push_back(addJoint(rs, h.body[14 + s], h.body[12 + s], U, P(Vec3(sx * 0.10f, 0.08f, 0)), Y * -1.0f, Z, 45, 20, 0, 0));   // ankle
    }
    return h;
}

} // namespace pm
