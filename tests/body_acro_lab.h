// =============================================================================
//  body_acro_lab.h - people to throw about, and what is measured on them
//  (header only, shared by body_acro.cpp and body_acro_view.cpp).
//
//  Everything is measured on the SKIN: the character mesh put through the same
//  matrices the game draws with. A pose whose bones are above the ground can
//  still have a shoulder in it, and nobody looks at bones.
// =============================================================================
#pragma once
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "../src/anim/Locomotion.h"
#include "../src/body/Dive.h"
#include "../src/render/MeshBuilder.h"
#include "body_stage.h"

namespace pm {

struct LabMesh {
    HumanRig     rig;                // the reference body the mesh was made on
    SkinMeshData mesh;
    std::vector<uint8_t> part;       // per vertex: the part it mostly belongs to
    void build() {
        rig.build();
        MeshBuilder::buildCharacter(rig, mesh);
        part.resize(mesh.verts.size());
        for (size_t i = 0; i < mesh.verts.size(); ++i) {
            const SkinVertex& v = mesh.verts[i];
            int k = 0;
            for (int j = 1; j < 4; ++j) if (v.weight[j] > v.weight[k]) k = j;
            part[i] = (uint8_t)partOfBone(v.bone[k]);
        }
    }
    int partOfBone(int b) const {
        const HumanRig& r = rig;
        for (int i = 0; i < 2; ++i) {
            if (b == r.upperarm[i]) return idx(sided(Part::UpperArmL, i));
            if (b == r.lowerarm[i]) return idx(sided(Part::ForearmL, i));
            if (b == r.hand[i] || b == r.handEnd[i]) return idx(sided(Part::HandL, i));
            if (b == r.thigh[i]) return idx(sided(Part::ThighL, i));
            if (b == r.calf[i]) return idx(sided(Part::ShinL, i));
            if (b == r.foot[i] || b == r.toe[i]) return idx(sided(Part::FootL, i));
        }
        if (b == r.pelvis) return idx(Part::Pelvis);
        if (b == r.spine1 || b == r.spine2) return idx(Part::Belly);
        if (b == r.head || b == r.headEnd) return idx(Part::Head);
        return idx(Part::Chest);
    }
};

// Somebody who has been walking, running or standing for a while.
struct Someone {
    Physique   phys;
    HumanRig   rig;
    Character  ctrl;
    Locomotion loco;
    Pose       pose;
    void init(float h, float m, const Vec3& at = Vec3(), float yaw = 0.0f) {
        phys.height = h; phys.mass = m;
        rig.build(h);
        ctrl.init(at, yaw);
        ctrl.applyPhysique(phys);
        ctrl.setGroundHeight(at.y);
        loco.init(&rig);
        loco.setGroundY(at.y);
        loco.reset(ctrl.state());
        pose.init(rig.skel);
    }
    void go(float seconds, const Vec3& dir, int gait, bool crouch = false) {
        const int n = (int)(seconds * 60.0f + 0.5f);
        for (int i = 0; i < n; ++i) {
            ctrl.setCrouch(crouch);
            ctrl.update(dir, gait, 1.0f / 60.0f);
            loco.update(ctrl.state(), 1.0f / 60.0f, pose);
        }
    }
};

// What the core's joints say to a pose: how far, in rad, it asks for more than
// a body has. One dummy per stature, never thrown.
class JointJudge {
public:
    void init(const HumanRig& rig, const Physique& ph) {
        m_rig = rig;
        m_stage.build();
        m_body.init(m_rig, ph, m_stage.phys);
    }
    float excess(const Pose& p, Part* which) const { return m_body.poseExcess(p, which); }
private:
    HumanRig   m_rig;
    BodyStage  m_stage;
    ActiveBody m_body;
};
inline const JointJudge& judgeFor(const HumanRig& rig) {
    static std::vector<std::pair<float, std::unique_ptr<JointJudge>>> all;
    for (auto& a : all) if (std::fabs(a.first - rig.height) < 1.0e-4f) return *a.second;
    all.emplace_back(rig.height, std::make_unique<JointJudge>());
    all.back().second->init(rig, makePhysique(rig.height, 0));
    return *all.back().second;
}

// Watches a move frame by frame.
class Watch {
public:
    void init(const LabMesh& mesh, const HumanRig& rig) {
        m_mesh = &mesh;
        m_rig = &rig;
        m_judge = &judgeFor(rig);
        shape.build(rig);
        for (float& f : firstTouch) f = -1.0f;
        for (float& f : partLow) f = 1.0e9f;
    }

    // One frame. `skip` leaves out the parts that are meant to be past a
    // surface (fingers over a lip).
    void frame(const Pose& p, float dt, const AcroWorld& w, int stride = 3) {
        const HumanRig& r = *m_rig;
        time += dt;
        ++frames;
        std::vector<Mat4> mats;
        p.skinningMatrices(m_mesh->rig.skel, r.scale, mats);
        float low[kPartCount];
        for (float& f : low) f = 1.0e9f;
        const float under = p.worldPos[(size_t)r.pelvis].y + 0.5f;
        lowestNow = 1.0e9f;
        for (size_t i = 0; i < m_mesh->mesh.verts.size(); i += (size_t)stride) {
            const SkinVertex& v = m_mesh->mesh.verts[i];
            Vec3 q;
            for (int k = 0; k < 4; ++k)
                if (v.weight[k]) q += transformPoint(mats[v.bone[k]], v.pos) * ((float)v.weight[k] / 255.0f);
            float g = q.y - w.height(q.x, q.z);
            for (int b = 0; b < w.count; ++b) {
                const VaultBox& bx = w.boxes[b];
                const float top = bx.center.y + bx.half.y;
                const float dx = bx.half.x - std::fabs(q.x - bx.center.x), dz = bx.half.z - std::fabs(q.z - bx.center.z);
                if (dx < 0.0f || dz < 0.0f) continue;
                if (q.y < bx.center.y - bx.half.y) continue;
                // Inside it, the nearest face says how far; above it, the top.
                const float in = std::min({ dx, dz, top - q.y });
                if (top < under) g = std::min(g, q.y > top ? q.y - top : -in);
                else if (in > inWall) { inWall = in; inWallPart = m_mesh->part[i]; inWallAt = time; }
            }
            float& l = low[m_mesh->part[i]];
            l = std::min(l, g);
        }
        for (int i = 0; i < kPartCount; ++i) {
            partLow[i] = std::min(partLow[i], low[i]);
            lowestNow = std::min(lowestNow, low[i]);
            if (low[i] < touchGap && firstTouch[i] < 0.0f) firstTouch[i] = time;
            if (low[i] < deepest) { deepest = low[i]; deepestPart = i; deepestAt = time; }
            now[i] = low[i];
        }
        pelvisLow = std::min(pelvisLow, p.worldPos[(size_t)r.pelvis].y - w.height(p.worldPos[(size_t)r.pelvis].x, p.worldPos[(size_t)r.pelvis].z));

        // A pop: what a bone did this frame beyond what it was already doing.
        popNow = 0.0f;
        if (m_n >= 2)
            for (int b = 0; b < kHumanSkinBoneCount; ++b) {
                const Vec3 d = (p.worldPos[(size_t)b] - m_p1[(size_t)b]) - (m_p1[(size_t)b] - m_p2[(size_t)b]);
                const float e = length(d);
                if (e > popNow) { popNow = e; popBoneNow = b; }
                // The trunk and where the limbs leave it: nothing there stops
                // dead. A hand or a foot does, against the ground.
                if (b <= 9 || b == 13 || b == 14 || b == 18 || b == 22) {
                    if (e > popTrunk) { popTrunk = e; popTrunkBone = b; popTrunkAt = time; }
                }
                if (e > pop) { pop = e; popBone = b; popAt = time; }
            }
        m_p2 = m_p1;
        m_p1 = p.worldPos;
        ++m_n;

        // Joints: how far each hinge is bent, and bones that changed length.
        for (int i = 0; i < 2; ++i) {
            const Vec3 up = p.worldPos[(size_t)r.calf[i]] - p.worldPos[(size_t)r.thigh[i]];
            const Vec3 dn = p.worldPos[(size_t)r.foot[i]] - p.worldPos[(size_t)r.calf[i]];
            const float bend = std::acos(clampf(dot(normalize(up), normalize(dn)), -1.0f, 1.0f));
            kneeMost = std::max(kneeMost, bend);
            // Forward of the thigh's own front is the only way a knee goes.
            const Vec3 f = rotate(p.worldRot[(size_t)r.thigh[i]], Vec3(0, 0, 1));
            if (bend > 0.12f && dot(normalize(dn), f) > 0.12f) kneeBack = std::max(kneeBack, dot(normalize(dn), f));
        }
        for (int b = 1; b < kHumanSkinBoneCount; ++b) {
            const int pa = r.skel.bones[(size_t)b].parent;
            if (pa == r.root) continue;
            const float L = length(p.worldPos[(size_t)b] - p.worldPos[(size_t)pa]);
            stretch = std::max(stretch, std::fabs(L - r.skel.boneLength(b)));
        }
        {
            // Not while the running pose it came from is still letting go.
            Part which = Part::Pelvis;
            excessNow = m_judge->excess(p, &which);
            excessPart = (int)which;
            if (time > excessFrom && excessNow > excess) { excess = excessNow; excessWhich = excessPart; excessAt = time; }
        }
        for (const Vec3& v : p.worldPos)
            finite = finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }

    float touched(Part p) const { return firstTouch[(int)p]; }
    float firstOf(std::initializer_list<Part> ps) const {
        float t = 1.0e9f;
        for (Part p : ps) if (firstTouch[(int)p] >= 0.0f) t = std::min(t, firstTouch[(int)p]);
        return t;
    }
    void forgetTouches() { for (float& f : firstTouch) f = -1.0f; }

    BodyBalls shape;
    float touchGap = 0.016f;         // this close to the ground is on it
    float time = 0.0f;
    int   frames = 0;
    float now[kPartCount] = {};      // lowest skin of each part this frame
    float lowestNow = 0.0f;
    float partLow[kPartCount];
    float firstTouch[kPartCount];
    float deepest = 0.0f;            // m below a surface, negative = in it
    int   deepestPart = 0;
    float deepestAt = 0.0f;
    float inWall = 0.0f;
    int   inWallPart = 0;
    float inWallAt = 0.0f;
    float pelvisLow = 1.0e9f;
    float pop = 0.0f;
    int   popBone = 0;
    float popAt = 0.0f;
    float popTrunk = 0.0f;
    int   popTrunkBone = 0;
    float popTrunkAt = 0.0f;
    float popNow = 0.0f;
    int   popBoneNow = 0;
    float excess = 0.0f, excessNow = 0.0f, excessAt = 0.0f, excessFrom = 0.12f;   // rad past the joints
    int   excessWhich = 0, excessPart = 0;
    float kneeMost = 0.0f, kneeBack = 0.0f;
    float stretch = 0.0f;
    bool  finite = true;

private:
    const LabMesh*  m_mesh = nullptr;
    const JointJudge* m_judge = nullptr;
    const HumanRig* m_rig = nullptr;
    std::vector<Vec3> m_p1, m_p2;
    int m_n = 0;
};

} // namespace pm
