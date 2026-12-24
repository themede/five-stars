// =============================================================================
//  body_fall_rig.h - one person falling on the shared stage (header only).
//
//  The smallest director there can be: it runs FallReact, AirReact and what
//  they hand over to, and writes down what happened - when each part first met
//  the ground, how fast, how deep it went, when the body came to rest. The
//  numbers (body_fall.cpp) and the pictures (body_fall_view.cpp) both use it,
//  so what is photographed is what was measured.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include "body_stage.h"
#include "../src/body/FallReact.h"
#include "../src/body/AirReact.h"

namespace pm {

struct FallRng {
    uint32_t s;
    explicit FallRng(uint32_t seed) : s(seed * 2654435761u + 12345u) {}
    float next() { s = s * 1664525u + 1013904223u; return (float)((s >> 8) & 0xFFFFFF) / 16777216.0f; }
    float in(float a, float b) { return a + (b - a) * next(); }
};

// What one part went through.
struct PartTrack { float first = -1.0f; float speed = 0.0f; float J = 0.0f; };

struct Faller {
    HumanRig   rig;
    Physique   phys;
    ActiveBody body;
    FallReact  fall;
    AirReact   air;
    BodyMode   mode = BodyMode::Animated;
    Pose       pose;
    BodyGoal   goal;
    BodyStage* st = nullptr;

    float clock = 0.0f;              // s since start()
    PartTrack part[kPartCount];
    float deepest = 0.0f, deepHeld = 0.0f, joint = 0.0f, gap = 0.0f;
    struct { float t, d; } deepAt[8] = {};
    int   deepN = 0;
    float restAt = -1.0f;            // s the mode became Lie / Balance / Limp
    bool  rolled = false;            // a fall that went on as a roll
    bool  cleanUp = false;           // handed to Balance on the feet and upright
    float topSpeed = 0.0f;
    float lastSpin = 0.0f;
    bool  sane = true;
    std::string blame;               // who was the first to stop being a number
    std::string trail;               // the modes it went through
    std::string lieTrail;            // ... as it lay down last
    fallkit::Ease lying;             // the pose it lay down in

    // Standing (or running, by the speed) at a spot, nobody quite like anybody
    // else: arms, stance and lean a little different with every seed.
    void place(BodyStage& stage, const Physique& p, const Spot& at, const Vec3& v, uint32_t seed, float yaw) {
        st = &stage;
        phys = p;
        rig.build(p.height);
        body.init(rig, phys, stage.phys);
        fall.init(rig, phys, seed);
        air.init(rig, phys, seed);
        goal.pose.init(rig.skel);
        FallRng r(seed);
        const float speed = length(v), run = saturate(speed / 4.0f);
        fallkit::Shape sh;
        sh.bend = 0.05f + 0.15f * run + r.in(-0.04f, 0.04f);
        const float stride = 0.12f + 0.40f * run, phase = r.next() < 0.5f ? 1.0f : -1.0f;
        for (int i = 0; i < 2; ++i) {
            const float s = (i ? 1.0f : -1.0f) * phase;
            sh.hip[i] = s * stride * r.in(0.5f, 1.0f) + 0.08f;
            sh.knee[i] = 0.12f + 0.55f * run * (s < 0.0f ? 1.0f : 0.35f);
            sh.splay[i] = r.in(0.02f, 0.10f);
            sh.raise[i] = -s * (0.10f + 0.50f * run);
            sh.spread[i] = r.in(0.08f, 0.20f);
            sh.elbow[i] = 0.25f + 1.0f * run;
        }
        pose.init(rig.skel);
        fallkit::writeShape(sh, rig, pose);
        pose.localPos[(size_t)rig.root] = at.at;
        pose.localRot[(size_t)rig.root] = Quat::rotY(yaw);
        pose.computeWorld(rig.skel);
        // Whatever the legs do, the lower sole is on the ground.
        float low = 1.0e9f;
        for (int i = 0; i < 2; ++i)
            low = std::min(low, pose.worldPos[(size_t)rig.foot[i]].y - rig.ankleHeight - at.at.y);
        pose.localPos[(size_t)rig.root].y -= low;
        pose.computeWorld(rig.skel);
        const float dt = 1.0f / 60.0f;
        body.takeOver(pose, movedBack(rig, pose, v, dt), dt);
    }

    void person(float health, float strain = 0.0f, bool conscious = true) {
        const float limp[2] = { 0, 0 };
        body.setPerson(health, strain, limp, conscious, true);
    }

    void start(BodyMode m, const BodyEvent& why) {
        mode = m;
        trail = bodyModeName(m);
        clock = 0.0f;
        const BodySense& s = body.sense();
        if (m == BodyMode::Fall) fall.begin(s, why);
        if (m == BodyMode::Air) air.begin(s, why);
    }

    void go(BodyMode next, const BodySense& s) {
        if (next == mode) return;
        trail += std::string(">") + bodyModeName(next);
        fall.setSpent(air.landing().staysDown);
        if (next == BodyMode::Fall) fall.begin(s, BodyEvent());
        if (next == BodyMode::Air) air.begin(s, BodyEvent());
        if (next != BodyMode::Fall && next != BodyMode::Air && restAt < 0.0f) restAt = clock;
        if (next == BodyMode::Fall || next == BodyMode::Air) restAt = -1.0f;
        if (next == BodyMode::Balance) {
            char how[96];
            std::snprintf(how, sizeof how, "(%d feet, %.0f mm up, tilt %.2f, v %.1f, com %.2f)", s.feetDown, footGap(s) * 1000.0f, fallkit::tiltOf(s), s.comVel.y, s.comAbove / s.height);
            trail += how;
        }
        if (next == BodyMode::Balance)
            cleanUp = footGap(s) < 0.05f && fallkit::tiltOf(s) < 0.6f && std::fabs(s.comVel.y) < 1.5f && s.comAbove > 0.30f * s.height;
        mode = next;
    }

    // Air under the lower sole.
    float footGap(const BodySense& s) const {
        float g = 9.0f;
        for (int i = 0; i < 2; ++i) {
            const PartSense& f = s.at(sided(Part::FootL, i));
            g = std::min(g, f.touching ? 0.0f : f.pos.y - fallkit::groundUnder(s, f.pos) - 0.5f * rig.ankleHeight);
        }
        return g;
    }

    void tick(float dt) {
        const BodySense& s = body.sense();
        goal.reset(rig.skel);
        BodyMode next = mode;
        switch (mode) {
        case BodyMode::Fall: next = fall.update(s, dt, goal); break;
        case BodyMode::Air:  next = air.update(s, dt, goal); break;
        case BodyMode::Balance:                              // session C's: here just a stand
            goal.aid = 0.8f;
            goal.aidYaw = s.yaw;
            goal.aidVel = Vec3(s.comVel.x, 0, s.comVel.z) * 0.9f;
            break;
        case BodyMode::Lie: {                                // ... and just lying
            if (trail != lieTrail) { lying.begin(rig, s); lieTrail = trail; }
            lying.write(goal.pose);
            goal.setStrength(0.15f);
            goal.stiffness = 0.4f;
            break;
        }
        default:
            goal.setStrength(0.0f);
            goal.stiffness = 0.2f;
            break;
        }
        rolled = rolled || fall.rolling();
        go(next, s);
        if (!goalFinite()) { if (sane && blame.empty()) blame = "goal"; sane = false; }
        body.setGoal(goal);
        st->phys.step(dt);
        clock += dt;
        record();
    }

    bool goalFinite() const {
        float x = goal.stiffness + goal.aid + goal.aidVel.x + goal.aidVel.z + goal.aidYaw + goal.path;
        for (float v : goal.strength) x += v;
        for (const LimbReach& l : goal.reach) x += l.weight + l.at.x + l.at.y + l.at.z + l.normal.x + l.normal.y + l.normal.z;
        for (const Quat& q : goal.pose.localRot) x += q.x + q.y + q.z + q.w;
        for (const Vec3& v : goal.pose.localPos) x += v.x + v.y + v.z;
        return std::isfinite(x);
    }

    void record() {
        const BodySense& s = body.sense();
        for (int i = 0; i < kPartCount; ++i) {
            const PartSense& p = s.part[i];
            // The face of the ledge it stepped off is not the ground.
            if (p.touching && p.touchNormal.y > 0.4f && part[i].first < 0.0f) part[i].first = clock;
            part[i].speed = std::max(part[i].speed, p.hitSpeed);
            part[i].J += p.hit;
            if (!std::isfinite(p.pos.x + p.pos.y + p.pos.z)) {
                if (sane && blame.empty()) blame = std::string("body, ") + partName((Part)i) + " at " + std::to_string(clock) + " s";
                sane = false;
            }
        }
        const float now = body.deepest();
        deepest = std::max(deepest, now);
        // What an eye can catch: as deep as it stayed for a thirtieth of a second.
        deepAt[deepN++ % 8] = { clock, now };
        float held = now;
        for (int i = 0; i < std::min(deepN, 8); ++i) if (deepAt[i].t > clock - 1.0f / 29.0f) held = std::min(held, deepAt[i].d);
        if (clock > 1.0f / 29.0f) deepHeld = std::max(deepHeld, held);
        joint = std::max(joint, body.worstJointError());
        gap = std::max(gap, body.worstJointGap());
        topSpeed = std::max(topSpeed, length(s.comVel));
    }

    float first(Part a) const { return part[idx(a)].first < 0.0f ? 99.0f : part[idx(a)].first; }
    float hands() const { return std::min(first(Part::HandL), first(Part::HandR)); }
    float trunk() const { return std::min(first(Part::Chest), std::min(first(Part::Belly), first(Part::Head))); }
};

} // namespace pm
