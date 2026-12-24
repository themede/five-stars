// =============================================================================
//  body_core_rig.h - what the tests of the active body share: the row of ok and
//  FAIL, three bodies, somebody who walks, and a run that watches every frame.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "body_stage.h"
#include "../src/anim/Locomotion.h"

using namespace pm;

static int g_fail = 0;
static int g_passes = 0;        // "passes N" on the command line: RigidSet::jointPasses
inline void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-76s %.4f\n", ok ? "ok  " : "FAIL", what, v);
    if (!ok) ++g_fail;
}

struct BodySize { float height, mass; };
static const BodySize kBodies[3] = { { 1.55f, 46.0f }, { 1.79f, 73.7f }, { 1.96f, 108.0f } };
static const int kRates[3] = { 30, 60, 144 };

inline Physique person(const BodySize& b) {
    Physique p;
    p.height = b.height;
    p.mass = b.mass;
    return p;
}

// ------------------------------------------------------------- following ----
// Every bone against the part it hangs from: how far it moved in a frame that
// the part did not carry it. That is the jerk a hand-over can add; the parts
// themselves are integrated and cannot jump.
struct Follower {
    const ActiveBody* b = nullptr;
    int owner[kHumanSkinBoneCount] = {};
    Vec3 local[kHumanSkinBoneCount];
    float slip = 0.0f, stretch = 0.0f;
    int slipBone = -1;

    void start(const ActiveBody& body, const Pose& p) {
        b = &body;
        slip = stretch = 0.0f;
        const HumanRig& r = *body.rig();
        for (int i = 0; i < kHumanSkinBoneCount; ++i) {
            int k = i;
            owner[i] = 0;
            for (bool found = false; !found && k >= 0; k = r.skel.bones[(size_t)k].parent)
                for (int q = 0; q < kPartCount; ++q)
                    if (partBone(r, (Part)q) == k) { owner[i] = q; found = true; break; }
        }
        keep(p);
    }
    // Where a part is at the end of the frame, which is part way into a step.
    void place(int i, Vec3& x, Quat& q) const {
        const RigidBody& part = b->world()->rigids().body(b->rigidOf((Part)owner[i]));
        const float lead = b->world()->alpha() * b->world()->stepDt, a = length(part.w) * lead;
        x = part.x + part.v * lead;
        q = a > 1.0e-6f ? Quat::axisAngle(normalize(part.w), a) * part.q : part.q;
    }
    void keep(const Pose& p) {
        for (int i = 0; i < kHumanSkinBoneCount; ++i) {
            Vec3 x; Quat q;
            place(i, x, q);
            local[i] = rotate(conjugate(q), p.worldPos[(size_t)i] - x);
        }
    }
    void frame(const Pose& p) {
        const HumanRig& r = *b->rig();
        for (int i = 0; i < kHumanSkinBoneCount; ++i) {
            if (i == r.root) continue;                       // the character's place, not a bone
            Vec3 x; Quat q;
            place(i, x, q);
            const float d = length(p.worldPos[(size_t)i] - (x + rotate(q, local[i])));
            if (d > slip) { slip = d; slipBone = i; }
            const int par = r.skel.bones[(size_t)i].parent;
            if (par != r.root)
                stretch = std::max(stretch, std::fabs(length(p.worldPos[(size_t)i] - p.worldPos[(size_t)par]) -
                                                      r.skel.boneLength(i)));
        }
        keep(p);
    }
};

// The worst of something, and where and when it was.
struct Worst {
    float v = 0.0f, at = 0.0f;
    char who[24] = "";
    void take(float x, const char* name, float t) {
        if (x <= v) return;
        v = x; at = t;
        std::snprintf(who, sizeof who, "%s", name);
    }
    void take(const Worst& w) { take(w.v, w.who, w.at); }
    operator float() const { return v; }
};
inline void range(const Worst& w, double scale, double lo, double hi, const char* what) {
    char s[128];
    if (w.v > 0.0f) std::snprintf(s, sizeof s, "%s (%s, %.2f s)", what, w.who, w.at);
    else std::snprintf(s, sizeof s, "%s", what);
    range(w.v * scale, lo, hi, s);
}

struct Run {
    HumanRig rig;
    Physique phys;
    ActiveBody body;
    Pose pose;
    BodyGoal goal;
    Follower follow;
    float gap = 0.0f, sinceBlow = 9.0f;
    // Slip and joints are kept apart for the frames of a blow: a part meeting
    // something at over 1.5 m/s, or carrying more than three times the body's
    // weight, and every frame that begins in the 0.06 s after it. "drawn" is of all frames once the gait's
    // own pose, which has limits of its own, has faded.
    Worst jointErr, deep, slip, blowErr, blowSlip, drawn;
    void init(PhysWorld& w, const BodySize& s) {
        rig.build(s.height);
        phys = person(s);
        body.init(rig, phys, w);
        if (g_passes) w.rigids().jointPasses = g_passes;
        pose.init(rig.skel);
        goal.reset(rig.skel);
    }
    void take(const Pose& now, const Pose& before, float dt) {
        body.takeOver(now, before, dt);
        body.writePose(pose);
        follow.start(body, pose);
        gap = 0.0f;
        jointErr = deep = slip = blowErr = blowSlip = drawn = Worst();
        sinceBlow = 9.0f;
    }
    void step(float dt) {
        body.setGoal(goal);
        body.world()->step(dt);
        body.sense();
        body.writePose(pose);
        follow.frame(pose);
        Part w = Part::Pelvis;
        const float t = body.takeoverAge(), e = body.worstJointError(&w);
        sinceBlow += dt;
        for (int i = 0; i < kPartCount; ++i)
            if (body.sense().part[i].hitSpeed > 1.5f ||
                body.sense().part[i].hit > 3.0f * phys.mass * 9.81f * dt) sinceBlow = 0.0f;
        const bool blow = sinceBlow - dt < 0.06f;            // the frame began in it
        (blow ? blowErr : jointErr).take(e, partName(w), t);
        if (!blow) gap = std::max(gap, body.worstJointGap());
        if (t > body.cfg.blendIn) drawn.take(body.poseExcess(pose, &w), partName(w), t);
        const float d = body.deepest(&w);
        deep.take(d, partName(w), t);
        if (follow.slipBone >= 0)
            (blow ? blowSlip : slip).take(follow.slip, rig.skel.bones[(size_t)follow.slipBone].name.c_str(), t);
        follow.slip = 0.0f;
    }
};

inline float worstBone(const Pose& a, const Pose& b) {
    float w = 0.0f;         // bone 0 is the character's place, which nobody sees
    for (int i = 1; i < kHumanSkinBoneCount; ++i) w = std::max(w, length(a.worldPos[(size_t)i] - b.worldPos[(size_t)i]));
    return w;
}

// --------------------------------------------------------- out of a walk ----
struct Walker {
    Character ctrl;
    Locomotion loco;
    Pose now, before;
    void init(HumanRig& rig, const Physique& ph, const Vec3& at) {
        ctrl.init(at, 0.0f);
        ctrl.applyPhysique(ph);
        ctrl.setGroundHeight(at.y);
        loco.init(&rig);
        loco.setGroundY(at.y);
        loco.reset(ctrl.state());
        now.init(rig.skel);
        before = now;
    }
    void step(float dt, const Vec3& dir, int gait) {
        ctrl.update(dir, gait, dt);
        before = now;
        loco.update(ctrl.state(), dt, now);
    }
};
