// =============================================================================
//  skeleton_gait.h - who walks in the skeleton_gait tests, how fast, and what is
//  measured on them. Header only.
//
//  Everything about contact is measured on vertices of the body mesh put on the
//  person (BodyFit) and pushed through the skinning matrices, because that is
//  what the eye sees; a bone that stands still says nothing about the shoe.
//
//  Needs: Locomotion, Skeleton, BodyPlan, BodyFit, Character, Physique,
//  MeshBuilder.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "../src/anim/BodyFit.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/Seated.h"
#include "../src/anim/Swim.h"
#include "../src/anim/WeaponHold.h"
#include "../src/render/MeshBuilder.h"
#include "rig_people.h"

namespace pm {

// ---------------------------------------------------------------------------
//  Measured walking, straight out of the papers (docs/skeleton/motion.md).
//  height 0 = the paper gives none, use the typical one.
// ---------------------------------------------------------------------------
struct GaitStudy { float age, height, female, speed, step; const char* who; };
inline const std::vector<GaitStudy>& gaitStudies() {
    static const std::vector<GaitStudy> t = {
        { 2.0f, 0.0f,   0.5f, 0.770f, 0.279f, "Sutherland 1980" },
        { 2.4f, 0.932f, 0.5f, 0.900f, 0.340f, "Rygelova 2023" },
        { 3.0f, 0.0f,   0.5f, 0.870f, 0.335f, "Sutherland 1980" },
        { 3.5f, 0.989f, 0.5f, 0.990f, 0.380f, "Rygelova 2023" },
        { 4.0f, 0.0f,   0.5f, 1.020f, 0.395f, "Sutherland 1980" },
        { 5.0f, 0.0f,   0.5f, 1.065f, 0.432f, "Sutherland 1980" },
        { 5.7f, 1.148f, 0.5f, 1.270f, 0.545f, "Lythgo 2011" },
        { 6.0f, 0.0f,   0.5f, 1.130f, 0.450f, "Sutherland 1980" },
        { 6.4f, 1.202f, 0.5f, 1.130f, 0.490f, "Rygelova 2023" },
        { 7.0f, 0.0f,   0.5f, 1.190f, 0.490f, "Sutherland 1980" },
        { 7.5f, 1.266f, 0.5f, 1.325f, 0.597f, "Lythgo 2011" },
        { 8.5f, 1.317f, 0.5f, 1.371f, 0.631f, "Lythgo 2011" },
        { 9.5f, 1.376f, 0.5f, 1.345f, 0.631f, "Lythgo 2011" },
        { 10.5f, 1.428f, 0.5f, 1.388f, 0.674f, "Lythgo 2011" },
        { 11.5f, 1.497f, 0.5f, 1.373f, 0.687f, "Lythgo 2011" },
        { 12.6f, 1.561f, 0.5f, 1.386f, 0.726f, "Lythgo 2011" },
        { 19.7f, 1.691f, 0.5f, 1.524f, 0.778f, "Lythgo 2011" },
        { 77.0f, 0.0f,  0.0f, 1.220f, 0.680f, "Hollman 2011" },
        { 77.0f, 0.0f,  1.0f, 1.120f, 0.590f, "Hollman 2011" },
    };
    return t;
}

struct GaitPerson {
    std::string name;
    BodySpec who;
    HumanRig rig;
    bool child() const { return who.age < 18.0f; }
};

inline GaitPerson gaitPerson(const char* name, const BodySpec& who) {
    GaitPerson p;
    p.name = name; p.who = who;
    p.rig.build(planFor(who));
    return p;
}

// The row of docs/skeleton/PLAN.md, and the odd adults after it.
inline std::vector<GaitPerson> gaitRow(bool odd = true) {
    std::vector<GaitPerson> r;
    for (const RigPerson& p : rigPeople()) r.push_back(gaitPerson(p.name, p.spec));
    if (!odd) return r;
    const auto add = [&](const char* name, float female, float legs, float arms, float hips) {
        BodySpec s; s.height = 1.76f; s.female = female; s.legs = legs; s.arms = arms; s.hips = hips;
        r.push_back(gaitPerson(name, s));
    };
    add("legs +2.5", 0, 2.5f, 0, 0);   add("legs -2.5", 0, -2.5f, 0, 0);
    add("arms +2.5", 0, 0, 2.5f, 0);   add("arms -2.5", 0, 0, -2.5f, 0);
    add("hips +2.5", 1, 0, 0, 2.5f);   add("hips -2.5", 1, 0, 0, -2.5f);
    add("legs+ arms-", 0, 2.5f, -2.5f, -2.5f);
    add("legs- arms+", 1, -2.5f, 2.5f, 2.5f);
    return r;
}

// The adult the game has: build(1.79), who may not change, whatever is wrong with
// him. He is measured with the rest and never counted against them.
inline GaitPerson gaitAdult() {
    GaitPerson p; p.name = "build(1.79)"; p.who.age = 30.0f;
    p.rig.build();
    return p;
}

// How fast this person goes when nothing else is said. The leg gives the square
// root, the age gives the rest: a two year old walks at 0.8, not at 0.95.
struct TestPace { float walk, jog, sprint; };
inline TestPace paceOf(const HumanRig& r) {
    const float vk = std::sqrt(r.legScale), age = r.plan.age;
    const auto ramp = [&](float a, float b) { return saturate((age - a) / (b - a)); };
    const float old = ramp(55.0f, 80.0f);
    TestPace g;
    g.walk   = 1.45f * vk * lerpf(0.86f, 1.0f, ramp(2.0f, 5.0f)) * lerpf(1.0f, 0.84f, old);
    g.jog    = 3.30f * vk * lerpf(0.62f, 1.0f, ramp(2.0f, 9.0f)) * lerpf(1.0f, 0.72f, old);
    g.sprint = 6.20f * vk * lerpf(0.52f, 1.0f, ramp(2.0f, 12.0f)) * lerpf(1.0f, 0.60f, old);
    return g;
}

// ---------------------------------------------------------------------------
//  The mesh, and which of its vertices matter.
// ---------------------------------------------------------------------------
struct GaitMesh {
    HumanRig ref;
    SkinMeshData body;
    std::vector<int> sole[2], arm[2], trunk, thigh[2], head;
    static int mainBone(const SkinVertex& v) {
        int b = 0;
        for (int i = 1; i < 4; ++i) if (v.weight[i] > v.weight[b]) b = i;
        return v.bone[b];
    }
    GaitMesh() {
        ref.build();
        MeshBuilder::buildCharacter(ref, body);
        for (int i = 0; i < (int)body.verts.size(); ++i) {
            const SkinVertex& v = body.verts[(size_t)i];
            const int b = mainBone(v);
            for (int s = 0; s < 2; ++s) {
                if ((b == ref.foot[s] || b == ref.toe[s]) && v.pos.y < 0.012f) sole[s].push_back(i);
                if (b == ref.lowerarm[s] || b == ref.hand[s] || b == ref.handEnd[s]) arm[s].push_back(i);
                if (b == ref.thigh[s]) thigh[s].push_back(i);
            }
            if (b == ref.head || b == ref.headEnd) head.push_back(i);
            if (b == ref.pelvis || b == ref.spine1 || b == ref.spine2 || b == ref.chest) trunk.push_back(i);
        }
    }
};
inline const GaitMesh& gaitMesh() { static const GaitMesh m; return m; }

// How far the surface of a trunk or a thigh is from its bone in each direction:
// a point is inside the body when it is nearer than that.
class RadialBody {
public:
    static constexpr int kY = 10, kA = 24;
    void build(const GaitMesh& m, const BodyFit& fit, const HumanRig& person) {
        m_parts.clear();
        const auto add = [&](int bone, const std::vector<int>& from) {
            Part p; p.bone = bone; p.lo = 9.0f; p.hi = -9.0f;
            std::vector<Vec3> pts;
            for (int i : from) {
                const SkinVertex& v = m.body.verts[(size_t)i];
                if (GaitMesh::mainBone(v) != bone) continue;
                const Vec3 q = fit.point(v.pos, v.bone, v.weight) - person.skel.bindWorldPos[(size_t)bone];
                pts.push_back(q); p.lo = std::min(p.lo, q.y); p.hi = std::max(p.hi, q.y);
            }
            if (pts.size() < 8) return;
            std::fill(p.r, p.r + kY * kA, -1.0f);
            for (const Vec3& q : pts) { float& r = p.r[p.cell(q)]; r = std::max(r, std::sqrt(q.x * q.x + q.z * q.z)); }
            // Holes take the nearest filled cell round the ring, then along the bone.
            for (int pass = 0; pass < kA; ++pass)
                for (int y = 0; y < kY; ++y) for (int a = 0; a < kA; ++a) {
                    float& r = p.r[y * kA + a];
                    if (r >= 0.0f) continue;
                    const float n[4] = { p.r[y * kA + (a + 1) % kA], p.r[y * kA + (a + kA - 1) % kA],
                                         y ? p.r[(y - 1) * kA + a] : -1.0f, y < kY - 1 ? p.r[(y + 1) * kA + a] : -1.0f };
                    float s = 0; int c = 0;
                    for (float x : n) if (x >= 0.0f) { s += x; ++c; }
                    if (c) r = s / (float)c;
                }
            m_parts.push_back(p);
        };
        const HumanRig& r = m.ref;
        add(r.pelvis, m.trunk); add(r.spine1, m.trunk); add(r.spine2, m.trunk); add(r.chest, m.trunk);
        add(r.thigh[0], m.thigh[0]); add(r.thigh[1], m.thigh[1]);
        add(r.head, m.head);
    }
    // Metres under the skin; negative = clear of it.
    float depth(const Pose& pose, const Vec3& p, int* where = nullptr) const {
        float worst = -9.0f;
        for (const Part& b : m_parts) {
            const Vec3 q = rotate(conjugate(pose.worldRot[(size_t)b.bone]), p - pose.worldPos[(size_t)b.bone]);
            if (q.y < b.lo || q.y > b.hi) continue;
            const float d = b.r[b.cell(q)] - std::sqrt(q.x * q.x + q.z * q.z);
            if (d > worst) { worst = d; if (where) *where = b.bone; }
        }
        return worst;
    }
private:
    struct Part {
        int bone; float lo, hi; float r[kY * kA];
        int cell(const Vec3& q) const {
            const int y = clampi((int)((q.y - lo) / std::max(hi - lo, 1e-4f) * kY), 0, kY - 1);
            const int a = clampi((int)((std::atan2(q.z, q.x) + PI) / TWO_PI * kA), 0, kA - 1);
            return y * kA + a;
        }
        static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
    };
    std::vector<Part> m_parts;
};

// ---------------------------------------------------------------------------
struct GaitCommand { Vec3 dir; int gait = 0; bool crouch = false; };

struct GaitWalker {
    HumanRig  rig;
    Character body;
    Locomotion loco;
    Pose      pose;
    BodyFit   fit;
    RadialBody solid;
    std::vector<Mat4> bones;

    // `pace` = the three speeds; 0 = paceOf(rig). `game`: the controller as the
    // game has it, speeds and turning untouched.
    void init(const HumanRig& who, const TestPace* pace = nullptr, Vec3 at = Vec3(), bool game = false) {
        rig = who;
        pose.init(rig.skel);
        Physique ph;
        ph.height = rig.height;
        ph.mass = (rig.plan.age < 18.0f ? lerpf(16.0f, 21.0f, saturate((rig.plan.age - 6.0f) / 12.0f)) : 23.0f)
                  * rig.height * rig.height;
        body.init(at, 0);
        body.applyPhysique(ph);
        if (!game) {
            const TestPace g = pace ? *pace : paceOf(rig);
            body.config.walkSpeed = g.walk; body.config.jogSpeed = g.jog; body.config.sprintSpeed = g.sprint;
            // The controller lets a light body spin at 17 rad/s. Nobody does.
            body.config.turnRateStand = std::min(body.config.turnRateStand, 6.5f);
            body.config.turnRateDash  = std::min(body.config.turnRateDash, 6.5f);
            body.config.turnRateWalk  = std::min(body.config.turnRateWalk, 3.6f);
            body.config.turnRateRun   = std::min(body.config.turnRateRun, 3.0f);
            body.config.turnAccel     = std::min(body.config.turnAccel, 18.0f);
            body.config.turnRateJog   = std::min(body.config.turnRateJog, 5.4f);
            body.config.turnAccelRun  = std::min(body.config.turnAccelRun, 20.0f);
        }
        loco.init(&rig);
        loco.reset(body.state());
        fit.build(gaitMesh().ref, rig, loftedMarks());
        solid.build(gaitMesh(), fit, rig);
    }
    void step(float dt, const GaitCommand& c) {
        body.setCrouch(c.crouch);
        body.update(c.dir, c.gait, dt);
        loco.update(body.state(), dt, pose);
    }
    Vec3 skinned(int vertex) const {
        const SkinVertex& v = gaitMesh().body.verts[(size_t)vertex];
        Vec3 p(0, 0, 0);
        for (int i = 0; i < 4; ++i)
            if (v.weight[i]) p += transformPoint(bones[v.bone[i]], v.pos) * ((float)v.weight[i] / 255.0f);
        return p;
    }
};

// ---------------------------------------------------------------------------
//  What a stretch of motion looked like. Metres and radians.
// ---------------------------------------------------------------------------
struct GaitMetrics {
    float slip = 0, sink = 0;                  // worst stance; deepest sole vertex under the floor
    float kneeMin = 9, kneeMax = 0, kneeBack = 0;
    float elbowMin = 9, elbowMax = 0, elbowBack = 0;
    float armIn = -9; int armWhere = -1; float armAt = 0;
    float ankleMiss = 0, airMiss = 0, dropMax = 0, dropMean = 0;
    float distance = 0, time = 0; int steps = 0;
    float width = 0;                           // mean gap between plants across the path
    float shake = 0;                           // fastest wrist against the pelvis, m/s
    float handHigh = -9;                       // highest wrist over the shoulder line, share of the arm
    float swing = 0;                           // wrist travel fore and aft against the chest, metres
    float stance = 0;                          // share of the cycle a foot is down
    float hipX = 0, headX = 0, headY = 0;      // side to side and up-down travel, metres
    bool  finite = true;
    float span = 0, spanTime = 0;              // from the first touch-down to the last
    float step()    const { return steps > 1 ? span / (float)(steps - 1) : 0.0f; }
    float cadence() const { return spanTime > 0 ? 60.0f * (float)(steps - 1) / spanTime : 0.0f; }
};

inline GaitMetrics measureGait(GaitWalker& w, int hz, float settle, float seconds,
                               const std::function<GaitCommand(float)>& drive, bool mesh = true) {
    const GaitMesh& m = gaitMesh();
    const HumanRig& r = w.rig;
    const float dt = 1.0f / (float)hz;
    GaitMetrics g;
    struct Track { std::vector<Vec3> prev; std::vector<float> moved; bool down = false, have = false; } tr[2];
    for (int s = 0; s < 2; ++s) { tr[s].prev.resize(m.sole[s].size()); tr[s].moved.resize(m.sole[s].size()); }
    const int warm = (int)(settle * (float)hz), n = (int)(seconds * (float)hz);
    Vec3 prevWrist[2], from, plant[2]; bool havePlant[2] = { false, false };
    Vec3 firstAt; float firstT = 0;
    int widths = 0, downFrames = 0;
    float lo[4] = { 9, 9, 9, 9 }, hi[4] = { -9, -9, -9, -9 };   // wrist z, hip x, head x, head y
    Vec3 pathRight;
    for (int i = 0; i < warm + n; ++i) {
        w.step(dt, drive((float)i * dt));
        const CharacterState& cs = w.body.state();
        if (i == warm) from = cs.pos;
        if (i < warm) {
            Locomotion::Footstep f; while (w.loco.consumeFootstep(f)) {}
            for (int s = 0; s < 2; ++s) prevWrist[s] = w.pose.worldPos[(size_t)r.hand[s]] - w.pose.worldPos[(size_t)r.pelvis];
            continue;
        }
        const Pose& p = w.pose;
        for (const Vec3& q : p.worldPos)
            if (!std::isfinite(q.x + q.y + q.z)) g.finite = false;
        const Vec3 fwd(std::sin(cs.yaw), 0, std::cos(cs.yaw)), right(std::cos(cs.yaw), 0, -std::sin(cs.yaw));
        Locomotion::Footstep f;
        while (w.loco.consumeFootstep(f)) {
            if (!g.steps++) { firstAt = cs.pos; firstT = (float)i * dt; }
            g.span = lengthXZ(cs.pos - firstAt); g.spanTime = (float)i * dt - firstT;
            if (havePlant[1 - f.side]) { g.width += std::fabs(dot(f.pos - plant[1 - f.side], right)); ++widths; }
            plant[f.side] = f.pos; havePlant[f.side] = true;
        }
        if (mesh) w.fit.palette(p, w.bones);
        const float floorY = w.loco.groundY();
        for (int s = 0; s < 2; ++s) {
            const size_t h = (size_t)r.thigh[s], k = (size_t)r.calf[s], a = (size_t)r.foot[s];
            const Vec3 H = p.worldPos[h], K = p.worldPos[k], A = p.worldPos[a];
            const float flex = std::acos(clampf(dot(normalizeSafe(K - H, Vec3(0, -1, 0)), normalizeSafe(A - K, Vec3(0, -1, 0))), -1, 1));
            g.kneeMin = std::min(g.kneeMin, flex); g.kneeMax = std::max(g.kneeMax, flex);
            const Vec3 line = normalizeSafe(A - H, Vec3(0, -1, 0)), off = (K - H) - line * dot(K - H, line);
            const Vec3 toe = rotate(p.worldRot[a], Vec3(0, 0, 1));
            g.kneeBack = std::max(g.kneeBack, -dot(off, normalizeSafe(fwd + Vec3(toe.x, 0, toe.z), fwd)));
            // In the air a tidy leg comes as far as it comes; on the ground it is there.
            float& miss = w.loco.legDebug(s).swinging ? g.airMiss : g.ankleMiss;
            miss = std::max(miss, length(A - w.loco.legDebug(s).ankleTarget));

            const size_t u = (size_t)r.upperarm[s], e = (size_t)r.lowerarm[s], ha = (size_t)r.hand[s];
            const Vec3 S = p.worldPos[u], E = p.worldPos[e], W = p.worldPos[ha];
            const Vec3 fore = normalizeSafe(W - E, Vec3(0, -1, 0));
            const float bend = std::acos(clampf(dot(normalizeSafe(E - S, Vec3(0, -1, 0)), fore), -1, 1));
            g.elbowMin = std::min(g.elbowMin, bend); g.elbowMax = std::max(g.elbowMax, bend);
            g.elbowBack = std::max(g.elbowBack, -rotate(conjugate(p.worldRot[u]), fore).z);
            g.handHigh = std::max(g.handHigh, (W.y - S.y) / r.armReach);
            const Vec3 rel = W - p.worldPos[(size_t)r.pelvis];
            g.shake = std::max(g.shake, length(rel - prevWrist[s]) / dt);
            prevWrist[s] = rel;
            if (s == 0) { const float z = dot(W - p.worldPos[(size_t)r.chest], fwd); lo[0] = std::min(lo[0], z); hi[0] = std::max(hi[0], z); }

            const bool down = !w.loco.legDebug(s).swinging;
            downFrames += down ? 1 : 0;
            Track& t = tr[s];
            if (!mesh) continue;
            if (down && !t.down) { std::fill(t.moved.begin(), t.moved.end(), 0.0f); t.have = false; }
            for (size_t v = 0; v < m.sole[s].size(); ++v) {
                const Vec3 q = w.skinned(m.sole[s][v]);
                g.sink = std::max(g.sink, floorY - q.y);
                if (down && t.have && q.y - floorY < 0.006f && t.prev[v].y - floorY < 0.006f)
                    t.moved[v] += lengthXZ(q - t.prev[v]);
                if (down) g.slip = std::max(g.slip, t.moved[v]);
                t.prev[v] = q;
            }
            t.down = down; t.have = true;
            if (i % std::max(1, hz / 30) == 0)
                for (int v : m.arm[s]) {
                    int where = -1;
                    const float d = w.solid.depth(p, w.skinned(v), &where);
                    if (d > g.armIn) { g.armIn = d; g.armWhere = where; g.armAt = (float)i * dt; }
                }
        }
        const float drop = r.skel.bindWorldPos[(size_t)r.pelvis].y - (p.worldPos[(size_t)r.pelvis].y - floorY);
        g.dropMax = std::max(g.dropMax, drop); g.dropMean += drop / (float)n;
        const float v[4] = { 0, dot(p.worldPos[(size_t)r.pelvis] - cs.pos, right), dot(p.worldPos[(size_t)r.head] - cs.pos, right),
                             p.worldPos[(size_t)r.head].y };
        for (int k = 1; k < 4; ++k) { lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); }
        if (i == warm + n - 1) g.distance = lengthXZ(cs.pos - from);
    }
    g.time = (float)n * dt;
    g.width = widths ? g.width / (float)widths : 0.0f;
    g.stance = (float)downFrames / (float)(2 * n);
    g.swing = hi[0] - lo[0]; g.hipX = hi[1] - lo[1]; g.headX = hi[2] - lo[2]; g.headY = hi[3] - lo[3];
    return g;
}

// ---------------------------------------------------------------------------
//  One pose after another, whoever made it: joints and skin, no footsteps.
// ---------------------------------------------------------------------------
struct PoseCheck {
    float kneeMin = 9, kneeBack = -9, elbowMin = 9, elbowBack = -9, armIn = -9, low = 9;
    int   armWhere = -1;
    bool  finite = true;
    void take(GaitWalker& w, bool mesh = true) {
        const Pose& p = w.pose; const HumanRig& r = w.rig; const GaitMesh& m = gaitMesh();
        for (const Vec3& q : p.worldPos) if (!std::isfinite(q.x + q.y + q.z)) finite = false;
        if (mesh) w.fit.palette(p, w.bones);
        for (int s = 0; s < 2; ++s) {
            const auto bend = [&](int a, int b, int c, float& least, Vec3& local) {
                const Vec3 A = p.worldPos[(size_t)a], B = p.worldPos[(size_t)b], C = p.worldPos[(size_t)c];
                const Vec3 low1 = normalizeSafe(C - B, Vec3(0, -1, 0));
                least = std::min(least, std::acos(clampf(dot(normalizeSafe(B - A, Vec3(0, -1, 0)), low1), -1, 1)));
                local = rotate(conjugate(p.worldRot[(size_t)a]), low1);
            };
            Vec3 l;
            bend(r.thigh[s], r.calf[s], r.foot[s], kneeMin, l);  kneeBack = std::max(kneeBack, l.z);
            bend(r.upperarm[s], r.lowerarm[s], r.hand[s], elbowMin, l); elbowBack = std::max(elbowBack, -l.z);
            if (!mesh) continue;
            for (int v : m.arm[s]) {
                int where = -1;
                const float d = w.solid.depth(p, w.skinned(v), &where);
                if (d > armIn) { armIn = d; armWhere = where; }
            }
            for (int v : m.sole[s]) low = std::min(low, w.skinned(v).y);
        }
    }
};

// Both hands on a thing: how far each is from its place on it.
inline float holdMiss(const HumanRig& r, const Pose& p, const WeaponHold& h, const WeaponGrip& g) {
    float worst = 0;
    for (int s = 0; s < 2; ++s) {
        const Vec3 bar = p.worldPos[(size_t)r.hand[s]]
                       + rotate(p.worldRot[(size_t)r.hand[s]], Vec3(s ? -0.036f : 0.036f, -0.083f, 0) * r.handScale);
        const Vec3 at = s ? g.right : g.left - normalize(g.leftAxis) * h.leftSlide();
        worst = std::max(worst, length(bar - (h.gripPos() + rotate(h.gripRot(), at))));
    }
    return worst;
}

// Swimming, by the state the swimmer would hand over: 0 tread, 1 crawl, 2 glide.
inline SwimState swimAt(const HumanRig& r, int how, float t) {
    SwimState s;
    s.phase = how == 2 ? SwimPhase::Under : SwimPhase::Surface;
    s.underwater = how == 2;
    s.centreHeight = 0.55f * r.height;
    s.centre = Vec3(0, s.centreHeight, 0);
    s.prone = how == 0 ? 0.0f : 1.0f;
    s.glide = how == 2 ? 1.0f : 0.0f;
    s.effort = how == 1 ? 1.0f : 0.4f;
    s.stroke = wrap01(t * (how == 1 ? 0.8f : 0.5f));
    s.breath = 1.0f;
    return s;
}

// ---------------------------------------------------------------------------
//  Sitting: a chair (0.45 m high, 0.42 deep), the passenger's seat of a saloon,
//  the driver's. Origin on the floor under the backrest or under the car.
// ---------------------------------------------------------------------------
enum class SitOn { Chair, Passenger, Driver };
struct Sitting { SeatRig seat; float floor = 0, cushion = 0, back = 0; };

inline Sitting sittingOn(SitOn what, const HumanRig& r, float t = 0.0f) {
    Sitting k;
    if (what == SitOn::Chair) {
        k.seat = chairFor(r, Vec3(), Quat::identity());
        k.cushion = 0.45f;
        return k;
    }
    const float cg = 0.55f, clear = 0.16f;
    const bool drive = what == SitOn::Driver;
    const Cockpit c = cockpitFor(cg, clear, 1.85f, drive);
    const Vec3 at(-c.hip.x, cg, 0);
    k.floor = clear + 0.06f;
    k.seat.hip = at + c.hip;
    k.seat.wheelHub = at + c.wheelHub; k.seat.wheelRot = c.wheelRot; k.seat.wheelRadius = c.wheelRadius;
    k.seat.pedal[0] = at + c.pedal[0]; k.seat.pedal[1] = at + c.pedal[1];
    k.seat.wheel = drive;
    if (!drive) {
        k.seat.footPitch = 0.25f;
        for (int i = 0; i < 2; ++i) k.seat.pedal[i] = Vec3(i ? 0.11f : -0.11f, k.floor + r.ankleHeight + 0.03f * r.footScale, k.seat.hip.z + 0.56f);
    } else {
        k.seat.steerAngle = 1.6f * std::sin(t * 1.7f); k.seat.steerNorm = 0.8f * std::sin(t * 1.7f);
        k.seat.throttle = saturate(std::sin(t)); k.seat.brake = saturate(-std::sin(t));
    }
    k.seat.accel = Vec3(4.0f * std::sin(t * 1.3f), 0, 5.0f * std::cos(t));
    k.cushion = k.seat.hip.y - 0.135f; k.back = k.seat.hip.z - 0.115f;
    return k;
}

} // namespace pm
