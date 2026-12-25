// folk_pose.cpp - are the folk's bodies possible ones? Every act over many people and
// a minute of their time, and then walks: straight, bends, stops, turns, stairs.
//   bash build_ny/part.sh folk_pose src/game/Folk{Body,PoseStand,PoseSit,PoseWork,Gait}.cpp src/anim/Skeleton.cpp
#include "folk_fit.h"
#include "../src/game/FolkGait.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, const char* s = "") { char b[128]; std::snprintf(b, sizeof(b), f, a, s); return b; }

struct Worst {
    float v = 0; std::string who = "-"; std::map<std::string, float> all;
    void add(float x, const char* n) { if (!(x <= v)) { v = x; who = n; } float& a = all[n]; a = std::max(a, x); }
    // Everybody over a limit, for whoever has to mend it.
    void list(const char* what, float over) const { std::printf("      %s:", what); for (auto& a : all) if (a.second > over) std::printf(" %s %.3f,", a.first.c_str(), a.second); std::printf("\n"); }
};

struct Limits {
    Worst knee, kneeSide, elbow, elbowSide, wrist, neck, grip, bones, bad;
    void see(const FolkPose& p, const char* name) {
        const HumanRig& r = folkRig();
        const Pose& q = p.pose;
        auto at = [&](int b) { return q.worldPos[(size_t)b]; };
        auto dir = [&](int b, const Vec3& v) { return rotate(q.worldRot[(size_t)b], v); };
        const Vec3 down(0, -1, 0), ahead(0, 0, 1);
        for (int b = 0; b < kHumanSkinBoneCount; ++b) if (!std::isfinite(at(b).x + at(b).y + at(b).z + q.worldRot[(size_t)b].w)) bad.add(1, name);
        for (int i = 0; i < 2; ++i) {
            // A hinge: how far it is bent, and whether to the side it bends to.
            const Vec3 t = dir(r.thigh[i], down), c = dir(r.calf[i], down);
            knee.add(std::acos(clampf(dot(t, c), -1, 1)), name);
            kneeSide.add(dot(c, dir(r.thigh[i], ahead)), name);                 // the shin never goes ahead of the thigh
            const Vec3 u = dir(r.upperarm[i], down), f = dir(r.lowerarm[i], down);
            elbow.add(std::acos(clampf(dot(u, f), -1, 1)), name);
            elbowSide.add(-dot(f, dir(r.upperarm[i], ahead)), name);
            wrist.add(std::acos(clampf(dot(f, dir(r.hand[i], down)), -1, 1)), name);
            const float l[4] = { length(at(r.calf[i]) - at(r.thigh[i])) - r.thighLen, length(at(r.foot[i]) - at(r.calf[i])) - r.calfLen,
                                 length(at(r.lowerarm[i]) - at(r.upperarm[i])) - r.upperArmLen, length(at(r.hand[i]) - at(r.lowerarm[i])) - r.forearmLen };
            for (float e : l) bones.add(std::fabs(e), name);
        }
        neck.add(2.0f * std::acos(std::min(1.0f, std::fabs(dot(q.worldRot[(size_t)r.head], q.worldRot[(size_t)r.chest])))), name);
        for (int k = 0; k < p.items; ++k)
            for (int i = 0; i < 2; ++i) if (p.item[k].hands >> i & 1) grip.add(length(folkPalm(p, i) - p.item[k].grip[i]), name);
    }
    void say() const {
        const float deg = 180.0f / PI;
        check(bad.v == 0, "every joint is a number", bad.who);
        check(bones.v < 0.002f, "bones keep their length", fmt("%.1f mm ", bones.v * 1000) + bones.who);
        check(knee.v < 2.55f, "knees bend no further than 146 deg", fmt("%.0f deg ", knee.v * deg) + knee.who);
        check(kneeSide.v < 0.02f, "and only backwards", fmt("%.3f ", kneeSide.v) + kneeSide.who);
        check(elbow.v < 2.62f, "elbows bend no further than 150 deg", fmt("%.0f deg ", elbow.v * deg) + elbow.who);
        check(elbowSide.v < 0.02f, "and only forwards", fmt("%.3f ", elbowSide.v) + elbowSide.who);
        check(wrist.v < 1.31f, "wrists under 75 deg", fmt("%.0f deg ", wrist.v * deg) + wrist.who);
        if (elbow.v > 2.62f) elbow.list("elbow", 2.62f);
        if (wrist.v > 1.31f) wrist.list("wrist", 1.31f);
        if (grip.v > 0.02f) grip.list("grip", 0.02f);
        check(neck.v < 1.20f, "the head within 69 deg of the chest", fmt("%.0f deg ", neck.v * deg) + neck.who);
        check(grip.v < 0.02f, "hands within 2 cm of what they hold", fmt("%.1f cm ", grip.v * 100) + grip.who);
    }
};

static bool stepsInPlace(FolkAct a) { return a == FolkAct::Dance; }

static void acts() {
    std::printf("acts\n");
    Limits l;
    Worst feet, floorGap, speed, jerk, trunk, reach, dance;
    const HumanRig& r = folkRig();
    for (int a = 0; a < kFolkActs; ++a) {
        const FolkAct act = (FolkAct)a;
        const char* name = folkActName(act);
        for (uint32_t s = 0; s < 24; ++s) {
            FolkWho who;
            who.seed = s * 7919u + (uint32_t)a; who.scale = 0.86f + 0.012f * (float)s; who.pair = s / 2 + 5; who.role = (int)(s & 1);
            const FolkFit fit = folkFitFor(act);
            const bool sits = folkSits(act) || (act >= FolkAct::Sax && act <= FolkAct::Guitar && who.role);
            if (act == FolkAct::Strap && who.scale < 0.95f) continue;          // too short for it: the folk give them a pole
            FolkPose p, was, first;
            folkPose(act, 0.0f, who, fit, first);
            was = first;
            Vec3 v0[2];
            const float dt = 1.0f / 60.0f;
            for (int k = 1; k <= 60 * 24; ++k) {
                const float t = (float)k * dt + 13.0f * (float)s;
                if (k == 1) { folkPose(act, t - dt, who, fit, was); }
                folkPose(act, t, who, fit, p);
                if (k % 3 == 0) l.see(p, name);
                for (int i = 0; i < 2; ++i) {
                    const Vec3 f = p.joint(r.foot[i]), h = p.joint(r.hand[i]);
                    const float moved = length(f - was.joint(r.foot[i]));
                    if (stepsInPlace(act)) { if (f.y < 0.09005f * who.scale && was.joint(r.foot[i]).y < 0.09005f * who.scale) dance.add(moved, name); }
                    else if (!sits) feet.add(length(f - first.joint(r.foot[i])), name);
                    if (act != FolkAct::Lean && act != FolkAct::Kneel && act != FolkAct::Dance && !sits) floorGap.add(std::fabs(f.y - r.ankleHeight * who.scale), name);
                    const Vec3 v = (h - was.joint(r.hand[i])) * (1.0f / dt);
                    speed.add(length(v), name);
                    if (k > 1 && act != FolkAct::Box) jerk.add(length(v - v0[i]), name);
                    v0[i] = v;
                    // Forearms do not pass through the ribs.
                    const Vec3 w = p.joint(r.hand[i]), c = p.joint(r.chest), b = p.joint(r.pelvis);
                    const float u = clampf(dot(w - b, c - b) / lengthSq(c - b), 0, 1);
                    trunk.add(0.12f * who.scale - length(w - lerp(b, c, u)), name);
                }
                if ((act == FolkAct::Strap || act == FolkAct::Pole) && k % 7 == 0) reach.add(length(folkPalm(p, fit.hold.x < 0 ? 0 : 1) - fit.hold), name);
                was = p;
            }
        }
    }
    l.say();
    check(feet.v < 0.001f, "standing feet do not move at all", fmt("%.2f mm ", feet.v * 1000) + feet.who);
    check(floorGap.v < 0.001f, "and are on the floor", fmt("%.2f mm ", floorGap.v * 1000) + floorGap.who);
    check(dance.v < 0.001f, "a dancer's foot on the floor is still", fmt("%.2f mm ", dance.v * 1000) + dance.who);
    if (floorGap.v > 0.001f) floorGap.list("floor", 0.001f);
    if (jerk.v > 1.6f) jerk.list("jump", 1.0f);
    if (reach.v > 0.02f) reach.list("reach", 0.01f);
    if (trunk.v > 0) trunk.list("trunk", 0.0f);
    check(speed.v < 7.5f, "hands no faster than 7.5 m/s", fmt("%.1f ", speed.v) + speed.who);
    check(jerk.v < 2.2f, "and never jump (change of speed in a frame)", fmt("%.2f m/s ", jerk.v) + jerk.who);
    check(trunk.v <= 0.0f, "wrists stay out of the body", fmt("%.1f cm ", trunk.v * 100) + trunk.who);
    check(reach.v < 0.02f, "straps and poles are held", fmt("%.1f cm ", reach.v * 100) + reach.who);
}

struct Flat : FolkFeet::Floor { float under(float, float, float) const override { return 0; } };
struct Stairs : FolkFeet::Floor { float under(float, float z, float) const override { return 0.16f * clampf(std::floor((z - 3.0f) / 0.30f), 0.0f, 12.0f); } };

static void walks() {
    std::printf("walks\n");
    const char* kName[] = { "straight", "bend", "stops", "sidestep", "stairs", "about turn", "slow" };
    Limits l;
    Worst slide, step, hipJump, sink, stretch, behind, stairs_;
    const HumanRig& r = folkRig();
    int steps = 0;
    for (int c = 0; c < 7; ++c)
        for (uint32_t s = 0; s < 8; ++s)
            for (int fps = 20; fps <= 60; fps += 20) {
                const Flat flat; const Stairs stairs;
                const FolkFeet::Floor& floor = c == 4 ? (const FolkFeet::Floor&)stairs : flat;
                FolkWho who; who.seed = s + 100; who.scale = 0.90f + 0.02f * (float)s;
                const float dt = 1.0f / (float)fps, top = c == 6 ? 0.55f : 0.95f + 0.07f * (float)s;
                FolkFeet feet;
                Vec3 pos;
                float yaw = 0, speed = 0;
                feet.place(pos, yaw, who.scale, who.seed);
                Vec3 was[2]; bool on[2] = { false, false };
                float slid[2] = { 0, 0 };
                FolkPose p, before;
                Vec3 hip0;
                for (int k = 0; k < fps * 14; ++k) {
                    const float t = (float)k * dt;
                    float want = top, turn = 0, side = 0;
                    if (c == 1) turn = 0.9f * std::sin(t * 0.8f);
                    if (c == 4) want = 0.62f;
                    if (c == 2) want = std::fmod(t, 5.0f) < 2.7f ? top : 0;
                    if (c == 3) side = 0.35f * std::sin(t * 1.3f);
                    if (c == 5) { const float u = std::fmod(t, 6.0f); want = u < 3 ? top : 0; turn = u > 3.8f && u < 5.2f ? PI / 1.4f : 0; }
                    speed += clampf(want - speed, -1.6f * dt, 1.3f * dt);
                    yaw = wrapPi(yaw + turn * dt);
                    const Vec3 f(std::sin(yaw), 0, std::cos(yaw)), vel = f * speed + Vec3(f.z, 0, -f.x) * (side * saturate(speed));
                    pos = pos + vel * dt;
                    pos.y = floor.under(pos.x, pos.z, pos.y);
                    feet.step(dt, pos, yaw, vel, floor);
                    FolkStride st;
                    feet.stride(st);
                    folkWalk(st, (FolkCarry)(s % (uint32_t)FolkCarry::Count), t, who, p);
                    static const char* kCarry[] = { "free", "phone", "bag", "case", "cup", "paper", "tray", "umbrella" };
                    l.see(p, kCarry[s % 8]);
                    const Mat4 at = matFromQuatPos(Quat::rotY(feet.yaw()), feet.at());
                    for (int i = 0; i < 2; ++i) {
                        // The sole as drawn: the ball of the foot, or the heel, whichever is lower.
                        const int fb = r.foot[i];
                        const Quat q = p.pose.worldRot[(size_t)fb];
                        const float h = -r.ankleHeight;
                        const Vec3 ball = transformPoint(at, p.joint(fb) + rotate(q, Vec3(0, h, 0.135f)) * who.scale), heel = transformPoint(at, p.joint(fb) + rotate(q, Vec3(0, h, -0.055f)) * who.scale);
                        const Vec3 low = heel.y < ball.y - 0.002f ? heel : ball;
                        Vec3 plan;
                        const bool down = feet.contact(i, plan);
                        if (down) {
                            stretch.add(length(ball.y <= heel.y + 0.002f || plan.y < 0 ? (lengthSq(ball - plan) < lengthSq(heel - plan) ? ball - plan : heel - plan) : heel - plan), kName[c]);
                            const Vec3 now = lengthSq(ball - plan) < lengthSq(heel - plan) ? ball : heel;
                            const bool same = on[i] && lengthXZ(now - was[i]) < 0.10f;      // from the heel to the ball is a roll, not a slide
                            slid[i] = same ? slid[i] + lengthXZ(now - was[i]) : 0.0f;
                            slide.add(slid[i], kName[c]);
                            if (!on[i]) ++steps;
                            was[i] = now;
                        }
                        on[i] = down;
                        sink.add(floor.under(low.x, low.z, 0) - low.y, kName[c]);
                    }
                    const Vec3 hip = transformPoint(at, p.joint(r.pelvis));
                    if (k > 1 && c != 4) hipJump.add(std::fabs(hip.y - hip0.y) / dt, kName[c]);
                    if (k > 1 && c == 4) stairs_.add(std::fabs(hip.y - hip0.y) / dt, kName[c]);
                    hip0 = hip;
                    behind.add(lengthXZ(hip - pos), kName[c]);
                }
            }
    l.say();
    check(slide.v < 0.01f, "a foot on the ground slides under 1 cm per step", fmt("%.1f mm ", slide.v * 1000) + slide.who + fmt(", %.0f steps", steps));
    check(stretch.v < 0.01f, "and is where the walk put it", fmt("%.1f mm ", stretch.v * 1000) + stretch.who);
    check(sink.v < 0.035f, "soles stay above the floor", fmt("%.1f cm ", sink.v * 100) + sink.who);
    check(hipJump.v < 0.9f, "hips never jump", fmt("%.2f m/s ", hipJump.v) + hipJump.who);
    check(stairs_.v < 1.25f, "not on stairs either", fmt("%.2f m/s ", stairs_.v) + stairs_.who);
    if (sink.v > 0.035f) sink.list("sink", 0.01f);
    check(behind.v < 0.16f, "and stay over the way", fmt("%.1f cm ", behind.v * 100) + behind.who);
}

int main() {
    acts();
    walks();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
