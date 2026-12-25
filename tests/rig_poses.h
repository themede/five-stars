// =============================================================================
//  rig_poses.h - a few poses made on any rig, and the skin of the body in them
//  (header only). For rig_retarget, rig_morph and rig_view.
//
//  A pose is built from the measures of the rig it is built on, so the same
//  function makes an adult with the hands on the hips and a child with theirs.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "rig_people.h"
#include "../src/anim/BodyFit.h"
#include "../src/anim/Retarget.h"
#include "../src/render/MeshBuilder.h"

namespace pm {

// ---------------------------------------------------------------------------
//  The body mesh on a person, in a pose, and how far a point is from it.
// ---------------------------------------------------------------------------
struct RigSkin {
    std::vector<Vec3> p;
    const SkinMeshData* mesh = nullptr;

    // How deep a point is in the skin: + inside. `use` says which triangles
    // count, by the bone that holds most of their first vertex.
    float distance(const Vec3& q, const std::function<bool(int)>& use = nullptr) const {
        // Inside or out is asked of the whole skin (how much of the sky it covers
        // from here): the nearest face alone lies at an edge, in the crease of a
        // knee and where a shoe goes into a leg.
        float best = 1.0e9f;
        double sky = 0.0;
        const std::vector<uint32_t>& ix = mesh->idx;
        for (size_t t = 0; t + 2 < ix.size(); t += 3) {
            if (use && !use(owner(ix[t]))) continue;
            const Vec3& a = p[ix[t]], &b = p[ix[t + 1]], &c = p[ix[t + 2]];
            const Vec3 ab = b - a, ac = c - a, aq = q - a, n = cross(ab, ac);
            const float d1 = dot(ab, aq), d2 = dot(ac, aq), d00 = dot(ab, ab), d01 = dot(ab, ac), d11 = dot(ac, ac);
            const float den = d00 * d11 - d01 * d01;
            if (den < 1.0e-16f) continue;
            const float v = (d11 * d1 - d01 * d2) / den, w = (d00 * d2 - d01 * d1) / den;
            Vec3 o = a + ab * v + ac * w;
            if (v < 0.0f || w < 0.0f || v + w > 1.0f) {
                const auto seg = [&](const Vec3& s, const Vec3& e) {
                    const Vec3 d = e - s;
                    return s + d * saturate(dot(q - s, d) / std::max(dot(d, d), 1.0e-12f));
                };
                o = seg(a, b);
                for (const Vec3& alt : { seg(b, c), seg(c, a) })
                    if (lengthSq(q - alt) < lengthSq(q - o)) o = alt;
            }
            best = std::min(best, length(q - o));
            const Vec3 b1 = b - q, c1 = c - q, a1 = a - q;
            const float la = length(a1), lb = length(b1), lc = length(c1);
            sky += 2.0 * std::atan2((double)dot(a1, cross(b1, c1)),
                                    (double)(la * lb * lc + dot(a1, b1) * lc + dot(b1, c1) * la + dot(c1, a1) * lb));
        }
        return std::fabs(sky) > 2.0 * 3.14159265 ? best : -best;
    }
    int owner(uint32_t vertex) const {
        const SkinVertex& v = mesh->verts[vertex];
        int b = 0;
        for (int j = 1; j < 4; ++j) if (v.weight[j] > v.weight[b]) b = j;
        return v.bone[b];
    }
};

struct RigBody {                        // the shared mesh and the rig it was made around
    HumanRig rig;
    SkinMeshData mesh;
    HeadMarks marks;                    // where its face is
    RigBody() { rig.build(); MeshBuilder::buildCharacter(rig, mesh); }
    RigBody(SkinMeshData m, const HeadMarks& face) : mesh(std::move(m)), marks(face) { rig.build(); }

    RigSkin on(const HumanRig& person, const Pose& pose) const {
        BodyFit fit;
        fit.build(rig, person, marks);
        // In the bind pose the fit gives the place; the person's own rig poses it.
        std::vector<Mat4> bones;
        pose.skinningMatrices(person.skel, bones);
        RigSkin s;
        s.mesh = &mesh;
        s.p.resize(mesh.verts.size());
        for (size_t i = 0; i < mesh.verts.size(); ++i) {
            const SkinVertex& v = mesh.verts[i];
            const Vec3 at = fit.point(v.pos, v.bone, v.weight);
            Vec3 o; float sum = 0.0f;
            for (int j = 0; j < 4; ++j) {
                o += transformPoint(bones[v.bone[j]], at) * (float)v.weight[j];
                sum += (float)v.weight[j];
            }
            s.p[i] = o / std::max(sum, 1.0f);
        }
        return s;
    }
    RigSkin on(const HumanRig& person) const {
        Pose p; p.init(person.skel); p.computeWorld(person.skel);
        return on(person, p);
    }
};

// ---------------------------------------------------------------------------
//  Poses.
// ---------------------------------------------------------------------------
inline Vec3 palmOf(const HumanRig& r, const Pose& p, int side) {
    return (p.worldPos[(size_t)r.hand[side]] + p.worldPos[(size_t)r.handEnd[side]]) * 0.5f;
}

struct PoseMaker {
    const HumanRig& r;
    Pose p;
    explicit PoseMaker(const HumanRig& rig) : r(rig) { p.init(rig.skel); p.computeWorld(rig.skel); }

    Quat& rot(int b) { return p.localRot[(size_t)b]; }
    void world() { p.computeWorld(r.skel); }

    // Hips this share of the leg lower and this far back, feet flat this wide
    // and this far apart along z (shares of the leg).
    void stand(float drop, float back, float wide, float stride, float turnOut = 0.10f) {
        const float leg = r.legReach;
        // Never so high that a foot of this stance would leave the floor.
        const float flat = sqrtf(sq(wide * leg) + sq((std::fabs(stride) + back) * leg));
        drop = std::max(drop, 1.0f - sqrtf(std::max(0.0f, sq(0.993f) - sq(flat / leg))));
        p.localPos[(size_t)r.pelvis] = Vec3(0, r.plan.pelvisY - drop * leg, -back * leg);
        world();
        for (int i = 0; i < 2; ++i) {
            const float s = i == 0 ? -1.0f : 1.0f;
            const Vec3 ankle(s * (r.hipHalfWidth + wide * leg), r.ankleHeight, s * stride * leg);
            solveTwoBoneIK(p, r.skel, r.thigh[i], r.calf[i], ankle, Vec3(s * turnOut, 0, 1), r.thighLen, r.calfLen, 1.0f);
            rot(r.foot[i]) = conjugate(p.worldRot[(size_t)r.calf[i]]) * Quat::rotY(s * turnOut);
        }
        world();
    }
    void bow(float a) {                 // the trunk forward, spread over the spine; the head looks up again
        rot(r.spine1) = Quat::rotX(a * 0.35f); rot(r.spine2) = Quat::rotX(a * 0.35f); rot(r.chest) = Quat::rotX(a * 0.30f);
        rot(r.neck) = Quat::rotX(-a * 0.3f); rot(r.head) = Quat::rotX(-a * 0.3f);
        world();
    }
    void arm(int i, float forward, float out, float elbow) {
        const float s = i == 0 ? -1.0f : 1.0f;
        rot(r.upperarm[i]) = Quat::rotZ(s * out) * Quat::rotX(-forward);
        rot(r.lowerarm[i]) = Quat::rotX(-elbow);
        world();
    }
    // The palm to a place on a bone: `at` in the reference body's metres from
    // that bone, stretched by the flesh of this person.
    void palm(int i, int bone, const Vec3& at, const Vec3& pole, const Quat& hand) {
        Vec3 f = r.plan.at(zoneOfBone(bone));
        if (bone == r.head) f.y = r.headScale;
        const Vec3 on = p.worldPos[(size_t)bone] + rotate(p.worldRot[(size_t)bone], at * f);
        const Vec3 half = r.skel.bones[(size_t)r.handEnd[i]].bindLocalPos * 0.5f;
        solveTwoBoneIK(p, r.skel, r.upperarm[i], r.lowerarm[i], on - rotate(hand, half), pole, r.upperArmLen, r.forearmLen, 1.0f);
        rot(r.hand[i]) = conjugate(p.worldRot[(size_t)r.lowerarm[i]]) * hand;
        world();
    }
};

struct RigPose {
    const char* name;
    // What the palms rest on: the bone, or -1 = nothing, -2 = each other, -3 = the floor.
    std::function<int(const HumanRig&, int side)> touches;
    bool feet;                          // both soles are on the floor
    std::function<Pose(const HumanRig&)> make;
};

inline const std::vector<RigPose>& rigPoses() {
    static const auto none = [](const HumanRig&, int) { return -1; };
    static const std::vector<RigPose> all = {
        { "stand", none, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.004f, 0, 0.02f, 0);
            for (int i = 0; i < 2; ++i) m.arm(i, 0.05f, 0.08f, 0.18f);
            return m.p; } },
        { "stride", none, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.07f, 0, 0.0f, 0.32f); m.arm(0, 0.45f, 0.06f, 0.5f); m.arm(1, -0.35f, 0.06f, 0.3f);
            return m.p; } },
        { "squat", none, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.52f, 0.12f, 0.10f, 0, 0.3f); m.bow(0.55f);
            for (int i = 0; i < 2; ++i) m.arm(i, 1.6f, 0.1f, 0.3f);
            return m.p; } },
        { "arms out", none, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.01f, 0, 0.1f, 0);
            for (int i = 0; i < 2; ++i) m.arm(i, 0.0f, 1.5f, 0.05f);
            return m.p; } },
        { "hands on hips", [](const HumanRig& r, int) { return r.pelvis; }, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.01f, 0, 0.10f, 0);
            for (int i = 0; i < 2; ++i) { const float s = i ? 1.0f : -1.0f;
                m.palm(i, r.pelvis, Vec3(s * 0.165f, 0.050f, 0.03f), Vec3(s, 0, -0.35f), Quat::rotZ(-s * 0.6f) * Quat::rotX(-0.5f)); }
            return m.p; } },
        { "hands on knees", [](const HumanRig& r, int i) { return r.thigh[i]; }, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.22f, 0.22f, 0.08f, 0); m.bow(1.20f);
            for (int i = 0; i < 2; ++i) { const float s = i ? 1.0f : -1.0f;
                m.palm(i, r.calf[i], Vec3(0, 0.050f, 0.062f), Vec3(s, 0.3f, -0.4f), Quat::rotX(-0.35f)); }
            return m.p; } },
        { "phone", [](const HumanRig& r, int i) { return i ? r.head : -1; }, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.004f, 0, 0.02f, 0); m.arm(0, 0.05f, 0.08f, 0.18f);
            m.palm(1, r.head, Vec3(0.098f, 0.055f, 0.01f), Vec3(0.7f, -1, 0.1f), Quat::rotZ(2.8f));
            return m.p; } },
        { "hands on head", [](const HumanRig& r, int) { return r.head; }, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.004f, 0, 0.05f, 0);
            for (int i = 0; i < 2; ++i) { const float s = i ? 1.0f : -1.0f;
                m.palm(i, r.head, Vec3(s * 0.045f, 0.200f, -0.02f), Vec3(s, 0.1f, 0), Quat::rotZ(-s * 1.75f)); }
            return m.p; } },
        { "hand on belly", [](const HumanRig& r, int i) { return i ? r.spine1 : -1; }, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.004f, 0, 0.02f, 0); m.arm(0, 0.05f, 0.08f, 0.18f);
            m.palm(1, r.spine1, Vec3(0.02f, 0.03f, 0.125f), Vec3(1, -0.4f, -0.2f), Quat::rotZ(-1.45f));
            return m.p; } },
        { "clap", [](const HumanRig&, int) { return -2; }, true, [](const HumanRig& r) {
            PoseMaker m(r); m.stand(0.004f, 0, 0.02f, 0);
            for (int i = 0; i < 2; ++i) { const float s = i ? 1.0f : -1.0f;
                m.palm(i, r.chest, Vec3(s * 0.016f, -0.04f, 0.34f), Vec3(s, -0.8f, -0.1f), Quat::rotX(-2.2f)); }
            return m.p; } },
        { "on all fours", [](const HumanRig&, int) { return -3; }, false, [](const HumanRig& r) {
            PoseMaker m(r);
            // Knees on the floor under the hips, trunk level, palms under the shoulders.
            const float knee = 0.066f * r.plan.at(BodyZone::Shin).z;
            m.p.localPos[(size_t)r.pelvis] = Vec3(0, r.thighLen + knee + (r.plan.pelvisY - r.plan.hipY) * 0.1f, 0);
            m.rot(r.pelvis) = Quat::rotX(1.45f);
            m.rot(r.neck) = Quat::rotX(-0.4f); m.rot(r.head) = Quat::rotX(-0.5f);
            for (int i = 0; i < 2; ++i) {
                m.rot(r.thigh[i]) = Quat::rotX(-1.45f); m.rot(r.calf[i]) = Quat::rotX(1.60f); m.rot(r.foot[i]) = Quat::rotX(1.2f);
            }
            m.world();
            for (int i = 0; i < 2; ++i) { const float s = i ? 1.0f : -1.0f;
                const Vec3 sh = m.p.worldPos[(size_t)r.upperarm[i]];
                const Quat h = Quat::rotX(-1.55f);
                const Vec3 half = r.skel.bones[(size_t)r.handEnd[i]].bindLocalPos * 0.5f;
                const Vec3 on(sh.x, 0.02f * r.handScale, sh.z + 0.02f * r.scale);
                solveTwoBoneIK(m.p, r.skel, r.upperarm[i], r.lowerarm[i], on - rotate(h, half), Vec3(s * 0.4f, 0, -1), r.upperArmLen, r.forearmLen, 1.0f);
                m.rot(r.hand[i]) = conjugate(m.p.worldRot[(size_t)r.lowerarm[i]]) * h;
            }
            m.world();
            return m.p; } },
        { "lying", none, false, [](const HumanRig& r) {
            PoseMaker m(r);
            m.p.localPos[(size_t)r.root] = Vec3(0, 0.115f * r.plan.at(BodyZone::Pelvis).z, 0);
            m.p.localPos[(size_t)r.pelvis] = Vec3();
            m.rot(r.root) = Quat::rotX(-HALF_PI);
            m.world();
            for (int i = 0; i < 2; ++i) m.arm(i, 0.1f, 0.4f, 0.2f);
            return m.p; } },
    };
    return all;
}

} // namespace pm
