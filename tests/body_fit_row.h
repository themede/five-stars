// =============================================================================
//  body_fit_row.h - who and what body_fit_logic and body_fit_view look at.
//
//  The row of people is the one in docs/skeleton/PLAN.md, section 4.6. The
//  meshes are the ones there are: the lofted body and forge's residents.
//  Header only; needs MeshBuilder.cpp, Skeleton.cpp, BodyPlan.cpp, BodyFit.cpp.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/anim/BodyFit.h"
#include "../src/anim/Hands.h"
#include "../src/render/MeshBuilder.h"

namespace pm {

struct FitPerson {
    std::string name;
    BodySpec who;
    HumanRig rig;
};

inline std::vector<FitPerson> fitRow(bool women = true) {
    std::vector<FitPerson> r;
    const auto add = [&](const char* name, float age, float height, float female) {
        FitPerson p;
        p.name = name;
        p.who.age = age; p.who.height = height; p.who.female = female;
        p.rig.build(planFor(p.who));
        r.push_back(p);
    };
    char b[32];
    for (int a = 2; a <= 16; a += 2) {
        std::snprintf(b, sizeof b, "%d y m", a); add(b, (float)a, 0.0f, 0.0f);
        if (women) { std::snprintf(b, sizeof b, "%d y f", a); add(b, (float)a, 0.0f, 1.0f); }
    }
    for (float h : { 1.50f, 1.63f, 1.76f, 1.90f, 2.05f }) {
        std::snprintf(b, sizeof b, "%.2f m", h); add(b, 30.0f, h, 0.0f);
        if (women) { std::snprintf(b, sizeof b, "%.2f f", h); add(b, 30.0f, h, 1.0f); }
    }
    add("75 y m", 75.0f, 0.0f, 0.0f);
    if (women) add("75 y f", 75.0f, 0.0f, 1.0f);
    return r;
}

struct FitMesh {
    std::string name;
    SkinMeshData body, head;       // the lofted body is all in `body`
    HeadMarks marks;
};

inline FitMesh loftedMesh(const HumanRig& ref) {
    FitMesh m;
    m.name = "lofted";
    m.marks = loftedMarks();
    MeshBuilder::buildCharacter(ref, m.body);
    return m;
}

// The same file Soldier::load reads, one level of detail of it.
inline bool residentMesh(const std::string& dir, const std::string& name, int lod, FitMesh& out) {
    FILE* f = nullptr;
    const std::string path = dir + "/" + name + "/resident.mesh";
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) return false;
    uint32_t h[4] = {};
    bool ok = fread(h, 4, 4, f) == 4 && h[0] == 0x4B534D50u && h[1] == 1u && h[2] == sizeof(SkinVertex);
    out.name = name;
    for (int l = 0; ok && l <= lod; ++l)
        for (int part = 0; ok && part < 2; ++part) {
            uint32_t n[2] = {};
            ok = fread(n, 4, 2, f) == 2 && n[0] < 2000000u && n[1] < 12000000u;
            if (!ok) break;
            SkinMeshData& d = part ? out.head : out.body;
            d.verts.resize(n[0]); d.idx.resize(n[1]);
            ok = fread(d.verts.data(), sizeof(SkinVertex), n[0], f) == n[0] && fread(d.idx.data(), 4, n[1], f) == n[1];
            // The fingers have palette slots of their own; to the rig they are the hand.
            for (SkinVertex& v : d.verts) for (uint8_t& b : v.bone) b = (uint8_t)rigBone(b);
        }
    fclose(f);
    if (!ok) return false;
    for (const SkinVertex& v : out.head.verts)
        if (v.mat[3] == 104 || v.mat[3] == 105 || v.mat[3] == 107 || v.mat[3] == 108) { out.marks = marksForTag(v.mat[3]); break; }
    return true;
}

// A stride: one leg ahead, one behind, arms against them, a little lean and
// twist, the lower foot on the floor. `k` 0..1 = how much of it.
inline Pose stridePose(const HumanRig& r, float k, const Vec3& at = Vec3(0, 0, 0), float yaw = 0.0f) {
    Pose p;
    p.init(r.skel);
    const auto X = [&](int b, float deg) { p.localRot[(size_t)b] = Quat::rotX(-deg * DEG2RAD * k); };
    X(r.thigh[0], 28.0f);  X(r.calf[0], -10.0f); X(r.foot[0], -6.0f);
    X(r.thigh[1], -16.0f); X(r.calf[1], -26.0f); X(r.foot[1], 14.0f); X(r.toe[1], 22.0f);
    X(r.upperarm[0], -24.0f); X(r.lowerarm[0], 14.0f);
    X(r.upperarm[1], 22.0f);  X(r.lowerarm[1], 34.0f);
    p.localRot[(size_t)r.spine2] = Quat::rotY(-0.10f * k);
    p.localRot[(size_t)r.head] = Quat::rotY(0.10f * k);
    p.localRot[(size_t)r.root] = Quat::rotY(yaw);
    p.computeWorld(r.skel);
    // Lowest of heel and ball, both feet, against where they stand in the bind.
    float drop = 9.0f;
    for (int s = 0; s < 2; ++s) {
        const Vec3 ankle = p.worldPos[(size_t)r.foot[s]];
        const Quat q = p.worldRot[(size_t)r.foot[s]];
        const float a = r.ankleHeight;
        drop = std::min(drop, (ankle + rotate(q, Vec3(0, -a, -0.5f * a))).y);
        drop = std::min(drop, p.worldPos[(size_t)r.toe[s]].y - r.skel.bindWorldPos[(size_t)r.toe[s]].y);
    }
    p.localPos[(size_t)r.root] = at + Vec3(0, -drop, 0);
    p.computeWorld(r.skel);
    return p;
}
inline Pose bindPose(const HumanRig& r, const Vec3& at = Vec3(0, 0, 0), float yaw = 0.0f) { return stridePose(r, 0.0f, at, yaw); }

} // namespace pm
