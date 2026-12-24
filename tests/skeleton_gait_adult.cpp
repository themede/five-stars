// =============================================================================
//  skeleton_gait_adult.cpp - what is wrong with the ordinary grown-up.
//
//  Not a test that can fail: a report. The body of build(1.79) with the game's
//  own controller, nothing capped, walks, sets off, stops and turns round, and
//  is put next to what people do (Perry, Gait Analysis; Winter 1991). Beside him
//  a man of 1.76 made by planFor, who has the tidier feet of skeleton_gait_logic.
//
//    skeleton_gait_adult             every scene
//    skeleton_gait_adult --series    the knee and the toe through one step as well
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\skeleton_gait_adult.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\anim\BodyPlan.cpp src\anim\Skeleton.cpp src\render\MeshBuilder.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\skeleton_gait_adult.exe
// =============================================================================
#include <cstring>
#include "skeleton_gait.h"

using namespace pm;

static bool series = false;

struct Sample {
    float t, u, knee[2], hip[2], foot[2], low[2], toe[2], pelvis, head, speed, yaw, feet[2]; bool down[2];
    Vec3 pel, wrist[2];
};

static Sample sample(GaitWalker& w, float t) {
    Sample s; s.t = t; s.u = w.loco.gaitPhase();
    const Pose& p = w.pose; const HumanRig& r = w.rig; const CharacterState& cs = w.body.state();
    const Vec3 fwd(std::sin(cs.yaw), 0, std::cos(cs.yaw));
    w.fit.palette(p, w.bones);
    for (int i = 0; i < 2; ++i) {
        const Vec3 H = p.worldPos[(size_t)r.thigh[i]], K = p.worldPos[(size_t)r.calf[i]], A = p.worldPos[(size_t)r.foot[i]];
        const Vec3 th = normalizeSafe(K - H, Vec3(0, -1, 0)), sh = normalizeSafe(A - K, Vec3(0, -1, 0));
        s.knee[i] = std::acos(clampf(dot(th, sh), -1, 1)) * RAD2DEG;
        s.hip[i] = std::atan2(dot(th, fwd), -th.y) * RAD2DEG;
        const Vec3 f = rotate(p.worldRot[(size_t)r.foot[i]], Vec3(0, 0, 1));
        s.foot[i] = std::asin(clampf(-f.y, -1, 1)) * RAD2DEG;
        s.feet[i] = std::atan2(f.x, f.z);
        s.down[i] = !w.loco.legDebug(i).swinging;
        s.low[i] = 9;
        for (int v : gaitMesh().sole[i]) s.low[i] = std::min(s.low[i], w.skinned(v).y - w.loco.groundY());
        s.wrist[i] = p.worldPos[(size_t)r.hand[i]];
    }
    s.pel = p.worldPos[(size_t)r.pelvis];
    s.pelvis = s.pel.y; s.head = p.worldPos[(size_t)r.head].y; s.speed = cs.speed; s.yaw = cs.yaw;
    return s;
}

static std::vector<Sample> run(const HumanRig& rig, int hz, float seconds, const std::function<GaitCommand(float)>& drive) {
    GaitWalker w; w.init(rig, nullptr, Vec3(), true);
    std::vector<Sample> out;
    for (int i = 0; i < (int)(seconds * (float)hz); ++i) { w.step(1.0f / (float)hz, drive((float)i / (float)hz)); out.push_back(sample(w, (float)i / (float)hz)); }
    return out;
}

// The biggest change of the knee's turning speed from one frame to the next.
static void jerk(const std::vector<Sample>& s, size_t from, int hz) {
    float worst = 0, fast = 0, down = 0; size_t at = from; int leg = 0;
    for (size_t i = from + 2; i < s.size(); ++i) for (int k = 0; k < 2; ++k) {
        const float v1 = (s[i].knee[k] - s[i - 1].knee[k]) * (float)hz, v0 = (s[i - 1].knee[k] - s[i - 2].knee[k]) * (float)hz;
        fast = std::max(fast, std::fabs(v1));
        if (s[i].down[k] && s[i - 1].down[k] && s[i - 2].down[k]) down = std::max(down, std::fabs(v1 - v0));
        if (std::fabs(v1 - v0) > worst) { worst = std::fabs(v1 - v0); at = i; leg = k; }
    }
    std::printf("      knee turns at most %4.0f deg/s; its worst jolt %4.0f deg/s in one frame, at %.2f s, %s leg %s, knee %.0f deg; of the leg that stands %4.0f\n",
                fast, worst, s[at].t, leg ? "right" : "left", s[at].down[leg] ? "standing" : "in the air", s[at].knee[leg], down);
}

static void steady(const char* name, const HumanRig& rig, int gait) {
    const int hz = 144;
    const std::vector<Sample> s = run(rig, hz, 9.0f, [&](float) { GaitCommand c; c.dir = Vec3(0, 0, 1); c.gait = gait; return c; });
    const size_t from = (size_t)(4 * hz);
    float strike = 0, load = 0, mid = 0, off = 0, peak = 0, flex = 0, ext = 0; int n = 0;
    float sink = 0, pl = 9, ph = -9, hl = 9, hh = -9;
    for (size_t i = from; i < s.size(); ++i) {
        pl = std::min(pl, s[i].pelvis); ph = std::max(ph, s[i].pelvis); hl = std::min(hl, s[i].head); hh = std::max(hh, s[i].head);
        for (int k = 0; k < 2; ++k) sink = std::max(sink, -s[i].low[k]);
    }
    for (size_t i = from; i + 1 < s.size(); ++i) {
        if (!(s[i].down[0] && !s[i - 1].down[0])) continue;                  // the left heel lands
        size_t e = i; while (e < s.size() && s[e].down[0]) ++e;              // ... and leaves
        size_t f = e; while (f < s.size() && !s[f].down[0]) ++f;             // ... and lands again
        if (f >= s.size()) break;
        float a = 0, b = 999, c = 0, hf = -999, he = 999;
        for (size_t j = i; j < e; ++j) {
            const float u = (float)(j - i) / (float)(e - i);
            if (u < 0.45f) a = std::max(a, s[j].knee[0]);
            if (u > 0.40f && u < 0.90f) b = std::min(b, s[j].knee[0]);
        }
        for (size_t j = i; j < f; ++j) { hf = std::max(hf, s[j].hip[0]); he = std::min(he, s[j].hip[0]); if (j >= e) c = std::max(c, s[j].knee[0]); }
        strike += s[i].knee[0]; load += a; mid += b; off += s[e].knee[0]; peak += c; flex += hf; ext += he; ++n;
        if (series && n == 1)
            for (size_t j = i; j < f; j += std::max<size_t>(1, (f - i) / 24))
                std::printf("        %3.0f%% %s knee %5.1f  thigh %+5.1f  foot %+5.1f  sole %+.3f  pelvis %.3f\n", 100.0f * (float)(j - i) / (float)(f - i),
                            s[j].down[0] ? "down" : "air ", s[j].knee[0], s[j].hip[0], s[j].foot[0], s[j].low[0], s[j].pelvis);
    }
    const float m = 1.0f / (float)std::max(n, 1);
    std::printf("  %-12s %.2f m/s: knee at strike %2.0f, loaded %2.0f, straightest %2.0f, toe-off %2.0f, swing %2.0f; thigh %+3.0f..%+3.0f; pelvis bobs %.1f cm, head %.1f; sole %.1f cm under\n",
                name, s.back().speed, strike * m, load * m, mid * m, off * m, peak * m, flex * m, ext * m, (ph - pl) * 100, (hh - hl) * 100, sink * 100);
    jerk(s, from, hz);
}

static void change(const char* name, const HumanRig& rig, const char* what, float from, float seconds, const std::function<GaitCommand(float)>& drive) {
    const int hz = 60;
    GaitWalker w; w.init(rig, nullptr, Vec3(), true);
    std::vector<Sample> s;
    std::vector<Vec3> prev[2]; std::vector<float> moved[2]; bool was[2] = { false, false };
    float slip = 0, sink = 0, twist = 0, jump = 0, slipAt = 0; int steps = 0; Vec3 firstAt; float lift = -1, calm = 0;
    for (int i = 0; i < (int)(seconds * hz); ++i) {
        const float t = (float)i / (float)hz;
        w.step(1.0f / (float)hz, drive(t));
        s.push_back(sample(w, t));
        const Sample& q = s.back();
        Locomotion::Footstep f;
        while (w.loco.consumeFootstep(f)) if (t >= from) ++steps;
        if (i && t >= from) {
            const Sample& p = s[s.size() - 2];
            jump = std::max(jump, length(q.pel - p.pel) * (float)hz - std::max(q.speed, p.speed));
            if (lift < 0 && (!q.down[0] || !q.down[1])) { lift = t - from; }
            for (int k = 0; k < 2; ++k) if (length(q.wrist[k] - p.wrist[k]) * (float)hz > 0.12f || std::fabs(q.knee[k] - p.knee[k]) * (float)hz > 8.0f) calm = t - from;
        }
        for (int k = 0; k < 2; ++k) {
            const std::vector<int>& sole = gaitMesh().sole[k];
            if (prev[k].empty()) { prev[k].resize(sole.size()); moved[k].assign(sole.size(), 0.0f); }
            if (q.down[k] && !was[k]) std::fill(moved[k].begin(), moved[k].end(), 0.0f);
            for (size_t v = 0; v < sole.size(); ++v) {
                const Vec3 at = w.skinned(sole[v]);
                if (q.down[k] && was[k] && at.y - w.loco.groundY() < 0.006f && prev[k][v].y - w.loco.groundY() < 0.006f) moved[k][v] += lengthXZ(at - prev[k][v]);
                if (t >= from && moved[k][v] > slip) { slip = moved[k][v]; slipAt = t - from; }
                prev[k][v] = at;
            }
            was[k] = q.down[k];
            if (series && t >= from && t < from + 1.4f) std::printf("%s%.2f yaw %4.0f %s %s foot %4.0f sole %+.3f knee %3.0f%s", k ? "" : "        ", t - from, q.yaw * RAD2DEG, k ? "R" : "L",
                q.down[k] ? "down" : "air ", wrapPi(q.feet[k] - (k ? 1.0f : -1.0f) * 0.12f - q.yaw) * RAD2DEG, q.low[k], q.knee[k], k ? "\n" : "  | ");
            if (t >= from) { sink = std::max(sink, -q.low[k]); twist = std::max(twist, std::fabs(wrapPi(q.feet[k] - (k ? 1.0f : -1.0f) * 0.12f - q.yaw)) * RAD2DEG); }
        }
    }
    float hang = 0, hangAt = 0, now = 0;
    for (const Sample& q : s) { now = (q.down[0] || q.down[1] || q.t < from) ? 0.0f : now + 1.0f / (float)hz; if (now > hang) { hang = now; hangAt = q.t - from; } }
    float reach = -1, top = s.back().speed, turned = -1; const float goal = s.back().yaw, start = s[(size_t)(from * hz)].yaw;
    for (const Sample& q : s) if (q.t >= from) {
        if (reach < 0 && (top > 0.3f ? q.speed > 0.9f * top : q.speed < 0.05f)) reach = q.t - from;
        if (turned < 0 && std::fabs(wrapPi(q.yaw - goal)) < 0.1f) turned = q.t - from;
    }
    std::printf("  %-12s %-22s speed there in %.2f s", name, what, reach);
    if (std::fabs(wrapPi(goal - start)) > 0.2f) std::printf(", turned %.0f deg in %.2f s", std::fabs(wrapPi(goal - start)) * RAD2DEG, turned);
    std::printf("; first foot up after %.2f s, %d steps, quiet after %.2f s; sole slides %.1f cm (at %.2f s), %.1f cm under; foot against body %.0f deg; hips jump %.2f m/s; both feet off the ground %.2f s (till %.2f s)\n",
                lift, steps, calm, slip * 100, slipAt, sink * 100, twist, jump, hang, hangAt);
    jerk(s, (size_t)(from * hz), hz);
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], "--series")) series = true;
    HumanRig old; old.build();
    BodySpec who; who.age = 30; who.height = 1.76f; who.female = 0;
    HumanRig made; made.build(planFor(who));
    const struct { const char* name; const HumanRig* rig; } bodies[2] = { { "build(1.79)", &old }, { "man 1.76", &made } };
    std::printf("[people, walking 1.4 m/s: knee at strike 5, loaded 15..20, straightest 3..7, toe-off 35..40, swing 60; thigh +25..-15; pelvis bobs 4..5 cm]\n");
    for (int gait = 0; gait < 3; ++gait) for (const auto& b : bodies) steady(b.name, *b.rig, gait);
    const Vec3 ahead(0, 0, 1), left(-1, 0, 0), back(0, 0, -1);
    const auto turn = [&](Vec3 a, Vec3 b, float at, int gait) { return [=](float t) { GaitCommand c; c.gait = gait; c.dir = t < at ? a : b; return c; }; };
    const Vec3 none;
    std::printf("[setting off, stopping, turning]\n");
    for (const auto& b : bodies) {
        change(b.name, *b.rig, "sets off walking", 1.5f, 5, turn(none, ahead, 1.5f, 0));
        change(b.name, *b.rig, "sets off jogging", 1.5f, 5, turn(none, ahead, 1.5f, 1));
        change(b.name, *b.rig, "stops from a walk", 4, 8, turn(ahead, none, 4, 0));
        change(b.name, *b.rig, "stops from a jog", 4, 8, turn(ahead, none, 4, 1));
        change(b.name, *b.rig, "stops from a sprint", 4, 9, turn(ahead, none, 4, 2));
        change(b.name, *b.rig, "stands, goes left", 1.5f, 5, turn(none, left, 1.5f, 0));
        change(b.name, *b.rig, "stands, goes back", 1.5f, 5, turn(none, back, 1.5f, 0));
        change(b.name, *b.rig, "walks, turns left", 4, 8, turn(ahead, left, 4, 0));
        change(b.name, *b.rig, "walks, turns back", 4, 8, turn(ahead, back, 4, 0));
        change(b.name, *b.rig, "a tap: turns on spot", 1.5f, 5, [=](float t) { GaitCommand c; if (t > 1.5f && t < 1.75f) c.dir = back; return c; });
    }
    return 0;
}
