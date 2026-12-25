// =============================================================================
//  carriage_test - the layer of anim/Carriage.h, on the real controller and gait.
//  Not called carriage.cpp: its object file and that of Carriage.cpp are one on Windows.
//
//    carriage_test                 everything
//    carriage_test same clear      some of the parts: same slide clear grow rates stairs look real
//    carriage_test table           a report on arms and frame rates; cannot fail
//    carriage_test girth           likewise, on the girths of the new bodies
//
//  same    an ordinary figure of thirty: configs and pose equal to the last bit
//  slide   soles on the ground slide no more than without the layer
//  clear   arms out of the trunk and the thighs, legs out of each other
//  grow    thin -> stout -> obese -> bodybuilder -> ordinary while walking: no jump
//  rates   15 .. 144 frames a second show the same person
//  stairs  up and down a flight
//  people  forty of the street with habits of their own
//  halt    stopping from a jog
//  arms    the trunk opens them as far as it must, at any frame rate
//  alive   over anim/Alive.h: soles stay, hands that meet stay together
//  push    pushed people slide and trip no more than without the layer
//  ends    any body, any frame, wrong numbers; what one person costs
//  norms   a report: what a gait laboratory would measure
//  look    are the figures told apart, by numbers
//  real    the same in the new bodies, skin against skin. Needs build_carriage\bodies,
//          made by carriage_bake (see there); says so and passes over it when there are none
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\carriage_test.cpp
//        src\anim\Carriage.cpp src\anim\Alive.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Fitness.cpp src\game\BodyMass.cpp src\game\Person.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\carriage_test.exe
// =============================================================================
#include "carriage_walk.h"
#include <chrono>
#include <cstring>
#include <thread>
using namespace pm;

static int fails = 0;
static void check(const std::string& what, double v, double lo, double hi) {
    const bool ok = v >= lo && v <= hi;                 // a NaN is not
    if (!ok) ++fails;
    std::printf("  %s %-58s %9.4f  [%g .. %g]\n", ok ? "ok " : "BAD", what.c_str(), v, lo, hi);
}

static Vec3 heading(float a) { return Vec3(std::sin(a), 0, std::cos(a)); }

// What one walk of one person looked like.
struct Seen {
    float slip = 0, moved = 0;               // sole on the ground, m a stance; planted ankle moved by the layer
    float armIn = -9, legIn = -9;            // skin of the arm under the skin of trunk or thigh; one leg in the other
    float width = 0, stride = 0, cadence = 0, sway = 0, hips = 0, stoop = 0, swing = 0, out = 0, knee = 9, tilt = 0, yaw = 0;
    float jump = 0;                          // fastest change of a joint's speed against the hips, m/s a frame
    bool  finite = true;
};
enum What { Walk, Jog, Sprint, Turn, Stand, Stop, Crouch };
static const char* const kWhat[] = { "walk", "jog", "sprint", "turn", "stand", "stop", "crouch" };
static GaitCommand order(What what, float t) {
    GaitCommand c;
    c.gait = what == Jog ? 1 : what == Sprint ? 2 : 0;
    c.crouch = what == Crouch;
    if (what == Turn) c.dir = heading(0.9f * std::floor(t / 1.2f));
    else if (what == Stop) { c.gait = 1; if (std::fmod(t, 3.0f) < 1.8f) c.dir = heading(0); }
    else if (what != Stand) c.dir = heading(0);
    return c;
}

static float legGap(const FigureWalker& f, const Manner& m) {
    // The knees and the shins as round as this body's. Thighs above the middle are
    // left out: flesh on flesh there is what a stout person is.
    const HumanRig& r = f.w.rig; const Pose& p = f.w.pose;
    const auto P = [&](int b) { return p.worldPos[(size_t)b]; };
    const float R[3] = { 0.066f * r.scale * (1 + 0.6f * m.thigh), 0.055f * r.scale * (1 + m.shin), 0.040f * r.scale };
    float worst = -9;
    for (int i = 0; i <= 12; ++i) for (int j = 0; j <= 12; ++j) {
        const auto at = [&](int s, int n, float& rad) {
            const float u = (float)n / 12.0f;                       // knee .. calf .. ankle
            rad = u < 0.4f ? lerpf(R[0], R[1], u / 0.4f) : lerpf(R[1], R[2], (u - 0.4f) / 0.6f);
            return lerp(P(r.calf[s]), P(r.foot[s]), u);
        };
        float a, b; const Vec3 A = at(0, i, a), B = at(1, j, b);
        worst = std::max(worst, a + b - length(A - B));
    }
    return worst;
}

static Seen watch(FigureWalker& f, What what, int hz, float settle, float seconds, bool mesh = true) {
    const GaitMesh& gm = gaitMesh();
    const HumanRig& r = f.w.rig;
    const float dt = 1.0f / (float)hz;
    const Manner man = f.carriage.manner();
    Seen g;
    std::vector<Vec3> prev[2]; std::vector<float> slid[2]; bool have[2] = { false, false };
    for (int s = 0; s < 2; ++s) { prev[s].resize(gm.sole[s].size()); slid[s].assign(gm.sole[s].size(), 0.0f); }
    Vec3 was[6], vel[6], plant[2], first; int seen = 0, steps = 0, widths = 0; bool planted[2] = { false, false };
    float firstT = 0, lastT = 0, span = 0;
    float lo[5] = { 9, 9, 9, 9, 9 }, hi[5] = { -9, -9, -9, -9, -9 }; double sums[2] = { 0, 0 }; int frames = 0;
    const int warm = (int)(settle * hz), n = warm + (int)(seconds * hz);
    for (int i = 0; i < n; ++i) {
        const float t = (float)i * dt;
        f.step(dt, order(what, t));
        const CharacterState& cs = f.w.body.state(); const Pose& p = f.w.pose;
        Locomotion::Footstep st;
        if (i < warm) { while (f.w.loco.consumeFootstep(st)) {} continue; }
        ++frames;
        const auto P = [&](int b) { return p.worldPos[(size_t)b]; };
        for (const Vec3& q : p.worldPos) if (!std::isfinite(q.x + q.y + q.z)) g.finite = false;
        const Vec3 fwd = heading(cs.yaw), right(std::cos(cs.yaw), 0, -std::sin(cs.yaw));
        while (f.w.loco.consumeFootstep(st)) {
            if (!steps++) { first = cs.pos; firstT = t; }
            span = lengthXZ(cs.pos - first); lastT = t;
            if (planted[1 - st.side]) { g.width += std::fabs(dot(st.pos - plant[1 - st.side], right)); ++widths; }
            plant[st.side] = st.pos; planted[st.side] = true;
        }
        const Vec3 up = P(r.neck) - P(r.pelvis);
        const Vec3 hipLine = P(r.thigh[1]) - P(r.thigh[0]);
        const float v[5] = { std::atan2(dot(up, right), up.y), dot(P(r.pelvis) - cs.pos, right), dot(P(r.hand[0]) - P(r.chest), fwd),
                             std::atan2(hipLine.y, dot(hipLine, right)), std::atan2(dot(hipLine, fwd), dot(hipLine, right)) };
        for (int k = 0; k < 5; ++k) { lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); }
        sums[0] += std::atan2(dot(P(r.neck) - P(r.spine2), fwd), P(r.neck).y - P(r.spine2).y);
        for (int s = 0; s < 2; ++s) sums[1] += 0.5 * (dot(P(r.lowerarm[s]) - P(r.upperarm[s]), right) * (s ? 1 : -1)) / r.upperArmLen;
        // Against the hips, so that the walk itself is not a jump.
        const int joints[6] = { r.headEnd, r.hand[0], r.hand[1], r.lowerarm[0], r.lowerarm[1], r.chest };
        for (int k = 0; k < 6; ++k) {
            const Vec3 now = P(joints[k]) - P(r.pelvis), u = (now - was[k]) * (float)hz;
            if (seen > 1) g.jump = std::max(g.jump, length(u - vel[k]));
            was[k] = now; vel[k] = u;
        }
        ++seen;
        g.legIn = std::max(g.legIn, legGap(f, man));
        if (mesh) f.w.fit.palette(p, f.w.bones);
        for (int s = 0; s < 2; ++s) {
            const Vec3 H = P(r.thigh[s]), K = P(r.calf[s]), A = P(r.foot[s]);
            g.knee = std::min(g.knee, std::acos(clampf(dot(normalize(K - H), normalize(A - K)), -1, 1)));
            const bool down = !f.w.loco.legDebug(s).swinging;
            if (down) g.moved = std::max(g.moved, length(A - f.plain.worldPos[(size_t)r.foot[s]]));
            if (!mesh) continue;
            if (!down) { have[s] = false; std::fill(slid[s].begin(), slid[s].end(), 0.0f); }
            else for (size_t q = 0; q < gm.sole[s].size(); ++q) {
                const Vec3 x = f.w.skinned(gm.sole[s][q]);
                if (have[s] && x.y < 0.006f && prev[s][q].y < 0.006f) g.slip = std::max(g.slip, slid[s][q] += lengthXZ(x - prev[s][q]));
                prev[s][q] = x;
            }
            if (down) have[s] = true;
            if (i % std::max(1, hz / 30) == 0)
                for (int q : gm.arm[s]) g.armIn = std::max(g.armIn, f.w.solid.depth(p, f.w.skinned(q)));
        }
    }
    if (widths) g.width /= (float)widths;
    if (steps > 1) { g.stride = 2 * span / (float)(steps - 1); g.cadence = 60.0f * (float)(steps - 1) / (lastT - firstT); }
    g.sway = (hi[0] - lo[0]) / DEG2RAD; g.hips = hi[1] - lo[1]; g.tilt = (hi[3] - lo[3]) / DEG2RAD; g.yaw = (hi[4] - lo[4]) / DEG2RAD; g.swing = hi[2] - lo[2];
    g.stoop = (float)(sums[0] / frames) / DEG2RAD; g.out = std::asin((float)(sums[1] / frames)) / DEG2RAD;
    g.knee /= DEG2RAD;
    return g;
}
static Seen watch(const FigurePerson& p, bool layer, What what, int hz = 60, float seconds = 5, bool mesh = true) {
    FigureWalker f; f.init(p, layer);
    return watch(f, what, hz, 3.0f, seconds, mesh);
}

// The figures, men and women, and the same people old.
static std::vector<FigurePerson> everybody() {
    std::vector<FigurePerson> r;
    for (int w = 0; w < 2; ++w) {
        for (int f = 1; f < (int)Figure::Count; ++f) r.push_back(figureOf(f, 30, (float)w));
        r.push_back(figureOf(0, 75, (float)w)); r.push_back(figureOf(6, 75, (float)w));
    }
    return r;
}

static bool samePose(const Pose& a, const Pose& b) {
    const auto eq = [](const auto& x, const auto& y) { return x.size() == y.size() && !std::memcmp(x.data(), y.data(), x.size() * sizeof(x[0])); };
    return eq(a.localPos, b.localPos) && eq(a.localRot, b.localRot) && eq(a.worldPos, b.worldPos) && eq(a.worldRot, b.worldRot);
}

static void same() {
    std::printf("same\n");
    for (int who = 0; who < 4; ++who) {
        // A man only: an ordinary woman has a walk of her own.
        const float tall[4] = { 0.0f, 1.95f, 1.60f, 1.72f };
        const FigurePerson p = figureOf(0, 30, 0, tall[who]);
        int odd = 0;
        for (int hz : { 15, 60, 144 }) {
            FigureWalker a, b; a.init(p, true); b.init(p, false);
            for (int i = 0; i < 24 * hz; ++i) {
                const float t = (float)i / (float)hz;
                const What what = (What)((int)(t / 4.0f) % 6);
                a.step(1.0f / (float)hz, order(what, t)); b.step(1.0f / (float)hz, order(what, t));
                if (!samePose(a.w.pose, b.w.pose)) ++odd;
            }
            const LocoConfig c = a.carriage.gait(a.base); const MoveConfig m = a.carriage.tune(a.move);
            if (std::memcmp(&c, &a.base, sizeof c) || std::memcmp(&m, &a.move, sizeof m) || a.carriage.stairPace() != 1.0f) ++odd;
        }
        check(p.name + " " + std::to_string((int)(100 * p.phys.height + .5f)) + " cm: frames that differ", odd, 0, 0);
    }
    const FigurePerson p = figureOf(0), q = figureOf((int)Figure::Obese);
    FigureWalker f; f.init(p, true);
    f.carriage.setBody(q.shape, q.phys);
    for (int i = 0; i < 900; ++i) f.step(1 / 60.0f, order(Walk, 0));
    check("grown stout: the manner is not ordinary", f.carriage.manner().ordinary(), 0, 0);
    f.carriage.setBody(p.shape, p.phys);
    for (int i = 0; i < 1800; ++i) f.step(1 / 60.0f, order(Walk, 0));
    check("... and thirty seconds after the diet it is, exactly", f.carriage.manner().ordinary(), 1, 1);
    check("... frame equal to the gait's own", samePose(f.w.pose, f.plain), 1, 1);
}

static void slide() {
    std::printf("slide: most a sole on the ground moves in one stance, m\n");
    for (const FigurePerson& p : everybody()) {
        float worst = -9, own = 0, moved = 0; const char* where = "";
        for (What what : { Walk, Jog, Turn, Stand, Stop }) {
            const Seen a = watch(p, true, what, 60, 4), b = watch(p, false, what, 60, 4);
            if (a.slip - b.slip > worst) { worst = a.slip - b.slip; own = a.slip; where = kWhat[what]; }
            moved = std::max(moved, a.moved);
        }
        check(p.name + ": more than today (" + where + ", " + std::to_string(own).substr(0, 6) + ")", worst, -1, 0.003);
        check(p.name + ": planted ankle moved by the layer", moved, 0, 0.0015);
    }
}

static void clear() {
    std::printf("clear: skin of the arm under the skin of trunk, thigh or head; leg in leg; m\n");
    float own[7];
    const FigurePerson plain = figureOf(0);
    for (int w = 0; w < 7; ++w) own[w] = watch(plain, false, (What)w).armIn;
    for (const FigurePerson& p : everybody()) {
        float worst = -9, today = -9, legs = -9, legsToday = -9; const char *where = "", *at = "";
        for (int w = 0; w < 7; ++w) {
            const Seen a = watch(p, true, (What)w), b = watch(p, false, (What)w);
            const float over = a.armIn - std::max(own[w], 0.0f);
            if (over > worst) { worst = over; where = kWhat[w]; }
            today = std::max(today, b.armIn);
            if (w == Turn || w == Stop || w == Crouch) continue;
            if (a.legIn > legs) { legs = a.legIn; at = kWhat[w]; }
            legsToday = std::max(legsToday, b.legIn);
        }
        check(p.name + ": arm (" + where + "; without " + std::to_string(today).substr(0, 6) + ")", worst, -1, p.shape.fat > 0.7f ? 0.020 : 0.012);
        check(p.name + ": legs (" + at + "; without " + std::to_string(legsToday).substr(0, 6) + ")", legs, -1, 0.012);
    }
}

static void grow() {
    std::printf("grow: thin, stout, obese, bodybuilder, ordinary, 12 s each, at a walk\n");
    const int row[] = { 1, 6, 7, 4, 0 };
    for (int hz : { 15, 30, 60, 144 }) {
        // The rig stays as it is: this asks about the movement, not about the mesh.
        float steady = 0;
        for (int k : row) {
            FigurePerson p = figureOf(0); p.shape = figureShape((Figure)k);
            FigureWalker g; g.init(p, true);
            const float own = watch(g, Walk, hz, 4, 12, false).jump;       // as long as below: the worst moment is rare
            steady = std::max(steady, own);
        }
        FigurePerson p = figureOf(0); p.shape = figureShape((Figure)row[0]);
        FigureWalker f; f.init(p, true);
        watch(f, Walk, hz, 3, 1, false);
        float worst = 0, moved = 0; bool finite = true;
        for (int k : row) {
            f.carriage.setBody(figureShape((Figure)k), p.phys);
            const Seen s = watch(f, Walk, hz, 0, 12, false);
            worst = std::max(worst, s.jump); moved = std::max(moved, s.moved); finite = finite && s.finite;
        }
        check(std::to_string(hz) + " fps: jump of a joint over the worst of a steady walk", worst / steady, 0, 1.15);
        check(std::to_string(hz) + " fps: planted ankle moved by the layer, m", moved, 0, 0.0015);
        check(std::to_string(hz) + " fps: finite", finite, 1, 1);
    }
    // And between two figures the numbers themselves have no step.
    float most = 0; std::string which;
    for (int a = 0; a < (int)Figure::Count; ++a) for (int b = 0; b < a; ++b) {
        const FigureShape A = figureShape((Figure)a), B = figureShape((Figure)b);
        Manner was; Physique who;
        const auto between = [&](float t) {
            FigureShape s;
            for (int g = 0; g < kMuscleGroups; ++g) s.muscle[g] = lerpf(A.muscle[g], B.muscle[g], t);
            s.fat = lerpf(A.fat, B.fat, t); s.fatPlace = lerpf(A.fatPlace, B.fatPlace, t);
            return mannerOf(s, who);
        };
        // A share of the most the number is anywhere on the way: some rise between two figures and fall again.
        float top[Manner::kCount] = {};
        for (int i = 0; i <= 20; ++i) { const Manner m = between((float)i / 20); for (int k = 0; k < Manner::kCount; ++k) top[k] = std::max(top[k], std::fabs(m.data()[k])); }
        for (int i = 0; i <= 200; ++i) {
            const Manner m = between((float)i / 200);
            for (int k = 0; k < Manner::kCount && i; ++k) {
                float full = std::max(0.02f, top[k]);
                const float d = std::fabs(m.data()[k] - was.data()[k]) / full;
                if (d > most) { most = d; which = std::string(figureName(a)) + " to " + figureName(b) + ", number " + std::to_string(k); }
            }
            was = m;
        }
    }
    check("one two-hundredth of the way: largest share of a number (" + which + ")", most, 0, 0.06);
}

static void rates() {
    std::printf("rates: the same person at 15, 20, 30, 144 frames a second against 60\n");
    for (int fig : { 1, 4, 7 }) for (int old = 0; old < 2; ++old) {
        const FigurePerson p = figureOf(fig, old ? 75.0f : 30.0f);
        for (What what : { Walk, Sprint }) {
            const Seen a = watch(p, true, what, 60, 6, false);
            float width = 0, stride = -9, sway = 0, out = 0; bool finite = a.finite;
            for (int hz : { 15, 20, 30, 144 }) {
                const Seen b = watch(p, true, what, hz, 6, false), c = watch(p, false, what, hz, 6, false), d = watch(p, false, what, 60, 6, false);
                finite = finite && b.finite;
                // The gait has a difference of its own; the layer may not add to it.
                const auto apart = [](float x, float y, float x0, float y0) { return std::fabs(x - y) - std::fabs(x0 - y0); };
                width = std::max(width, apart(b.width, a.width, c.width, d.width));
                // A step is a whole number of frames: a sprinter's at 15 is four or five. A stride is two steps.
                const float frame = 2.0f * a.stride * a.cadence / 120 / (float)hz;
                stride = std::max(stride, std::fabs(b.stride - a.stride) - frame);
                sway = std::max(sway, apart(b.sway, a.sway, c.sway, d.sway));
                out = std::max(out, apart(b.out, a.out, c.out, d.out));
            }
            const std::string n = p.name + " " + kWhat[what] + ": ";
            if (stride > 0.06f) for (int hz : { 15, 20, 30, 60, 144 }) std::printf("      %d fps: stride %.3f with, %.3f without\n", hz, watch(p, true, what, hz, 6, false).stride, watch(p, false, what, hz, 6, false).stride);
            check(n + "finite", finite, 1, 1);
            check(n + "feet apart, m", width, 0, 0.012);
            check(n + "stride past a frame of way a step, m", stride, -9, 0.06);
            check(n + "sway, deg", sway, 0, 1.5);
            check(n + "upper arm out, deg", out, 0, 2.5);
        }
    }
}

static void stairs() {
    std::printf("stairs: ten up, ten down\n");
    float seconds[3] = { 0, 0, 0 };
    const FigurePerson who[3] = { figureOf(0), figureOf(0, 75), figureOf(7) };
    for (int k = 0; k < 3; ++k) for (int layer = 0; layer < 2; ++layer) {
        FigureWalker f; f.init(who[k], layer != 0); f.useStairs();
        const float dt = 1 / 60.0f; float moved = 0, most = 0, down = 0, t0 = 0; bool finite = true; int i = 0;
        for (; i < 60 * 40 && f.w.body.state().pos.z < 13.5f; ++i) {
            f.step(dt, order(Walk, 0));
            const float z = f.w.body.state().pos.z;
            if (z < 4.0f) t0 = (float)i * dt;
            most = std::max(most, f.carriage.stairs());
            for (int s = 0; s < 2; ++s) if (!f.w.loco.legDebug(s).swinging) {
                const size_t b = (size_t)f.w.rig.foot[s];
                moved = std::max(moved, length(f.w.pose.worldPos[b] - f.plain.worldPos[b]));
            }
            for (const Vec3& q : f.w.pose.worldPos) if (!std::isfinite(q.x + q.y + q.z)) finite = false;
        }
        down = (float)i * dt - t0;
        const std::string n = who[k].name + (layer ? ": " : " without the layer: ");
        if (!layer) { std::printf("      %-58s %9.4f\n", (n + "over the flight, s").c_str(), down); continue; }
        seconds[k] = down;
        check(n + "gets over, s", down, 3, 30);
        check(n + "the stair is noticed", most, k ? 0.4 : 0.0, 1.05);
        check(n + "planted ankle moved by the layer, m", moved, 0, 0.0015);
        check(n + "finite", finite, 1, 1);
    }
    check("the old man takes longer than the ordinary one, times", seconds[1] / seconds[0], 1.25, 2.5);
    check("the obese one too", seconds[2] / seconds[0], 1.1, 2.5);
}

static void look() {
    std::printf("look: at their own walk          m/s  stride  steps  apart  sway  hips stoop swing elbow  knee  tilt   yaw\n");
    std::vector<Seen> s; std::vector<FigurePerson> row;
    for (int f = 0; f < (int)Figure::Count; ++f) row.push_back(figureOf(f));
    row.push_back(figureOf(0, 75)); row.push_back(figureOf(0, 75, 1)); row.push_back(figureOf(7, 30, 1));
    for (int f : { 0, 1, 2, 4, 6 }) row.push_back(figureOf(f, 30, 1));
    for (const FigurePerson& p : row) for (int layer = 0; layer < 2; ++layer) {
        const Seen g = watch(p, layer != 0, Walk, 60, 8, false);
        std::printf("      %-16s %-8s %5.2f %6.2f %6.0f %6.3f %5.1f %5.3f %5.1f %5.2f %5.1f %5.1f %5.1f %5.1f\n", p.name.c_str(), layer ? "" : "today",
                    g.stride * g.cadence / 120, g.stride, g.cadence, g.width, g.sway, g.hips, g.stoop, g.swing, g.out, g.knee, g.tilt, g.yaw);
        if (layer) s.push_back(g);
    }
    check("obese: feet further apart than ordinary, times", s[7].width / s[0].width, 1.3, 1.9);
    check("stout: ...", s[6].width / s[0].width, 1.12, 1.45);
    check("runner: feet nearer", s[2].width / s[0].width, 0.75, 0.97);
    check("obese: sways more, deg", s[7].sway - s[0].sway, 3, 14);
    check("obese: shorter stride, m", s[0].stride - s[7].stride, 0.08, 0.40);
    check("bodybuilder: elbows further out, deg", s[4].out - s[0].out, 8, 35);
    check("bodybuilder: arms swing less, times", s[4].swing / s[0].swing, 0.4, 0.85);
    check("woman: her pelvis tips further than his, deg", s[11].tilt - s[0].tilt, 0.8, 4);
    check("woman: ... and turns further", s[11].yaw - s[0].yaw, 0.5, 5);
    check("woman: her chest leans no more, deg", s[11].sway - s[0].sway, -1.0, 0.5);
    check("woman: arms swing for her size at least as far, times", s[11].swing / s[0].swing * 1.79 / 1.66, 1.0, 1.25);
    check("old man: stoops, deg", s[8].stoop - s[0].stoop, 6, 22);
    check("old man: his knee straightens under him, deg (Boyer 2016: 3 more than the young)", s[8].knee, 5, 13);
    check("obese: his does as anybody's, deg (Capodaglio 2021)", s[7].knee - s[0].knee, -3, 2);
    check("old man: shorter stride, m", s[0].stride - s[8].stride, 0.12, 0.45);
    check("old man: arms swing less, times", s[8].swing / s[0].swing, 0.3, 0.85);
}

// ---------------------------------------------------------------------------
//  The new bodies. Every number is of skin on skin, sampled fifteen times a second.
// ---------------------------------------------------------------------------
static const char* const kBodies = "build_carriage\\bodies";
struct Skin { float armIn = 0, gap = 9, mean = 0, legIn = 0; };
static Skin skinOf(const FigurePerson& p, bool layer, What what) {
    FigureWalker f; f.init(p, layer);
    SkinSolid solid; Skin r; int n = 0;
    for (int i = 0; i < 60 * 7; ++i) {
        f.step(1 / 60.0f, order(what, (float)i / 60));
        if (i < 180 || i % 4) continue;
        f.w.fit.palette(f.w.pose, f.w.bones);
        solid.pose(*p.real, f.w.bones);
        const Quat q = f.w.pose.worldRot[(size_t)f.w.rig.root];
        const SkinMeasure m = solid.measure(*p.real, f.w.pose.worldPos[(size_t)f.w.rig.pelvis], rotate(q, Vec3(1, 0, 0)), rotate(q, Vec3(0, 0, 1)));
        r.armIn = std::max(r.armIn, m.armIn); r.gap = std::min(r.gap, m.gap); r.mean += m.gap; r.legIn = std::max(r.legIn, m.legIn); ++n;
    }
    r.mean /= (float)n;
    return r;
}

static void real() {
    std::printf("real: skin on skin in the new bodies, mm. in = arm under the skin, gap = least and mean room, legs = one in the other\n");
    std::vector<FigurePerson> row;
    for (int w = 0; w < 2; ++w) {
        for (int f = 0; f < 8; ++f) row.push_back(realOf(kBodies, f, 30, (float)w));
        row.push_back(realOf(kBodies, 0, 75, (float)w)); row.push_back(realOf(kBodies, 6, 75, (float)w));
    }
    // Who has not been baked is left out, aloud.
    const size_t all = row.size();
    row.erase(std::remove_if(row.begin(), row.end(), [](const FigurePerson& p) { return !p.real; }), row.end());
    if (row.size() < all) std::printf("      %zu of %zu bodies are missing and NOT looked at\n", all - row.size(), all);
    if (row.empty()) return;
    std::vector<Skin> got(row.size() * 14);
    std::vector<std::thread> crew;
    for (int t = 0; t < 6; ++t) crew.emplace_back([&, t] {
        for (size_t i = (size_t)t; i < got.size(); i += 6) got[i] = skinOf(row[i / 14], (i & 1) != 0, (What)(i / 2 % 7));
    });
    for (auto& t : crew) t.join();
    for (size_t i = 0; i < row.size(); ++i) {
        std::printf("      %s\n", row[i].name.c_str());
        for (int layer = 0; layer < 2; ++layer) {
            std::printf("        %-7s", layer ? "with" : "without");
            for (int w = 0; w < 7; ++w) { const Skin& g = got[i * 14 + (size_t)w * 2 + (size_t)layer];
                std::printf(" %s %2.0f %2.0f/%2.0f %2.0f |", kWhat[w], g.armIn * 1000, g.gap * 1000, g.mean * 1000, g.legIn * 1000); }
            std::printf("\n");
        }
    }
}

// Not a check: half widths and depths of the baked bodies beside what the layer believes, mm.
static void girth() {
    HumanRig ref; ref.build();
    const int bone[5] = { ref.pelvis, ref.spine1, ref.spine2, ref.chest, ref.neck };
    std::printf("half width / half depth of the trunk at hips, belly, waist, chest; thigh at a fifth and a half; upper arm, forearm; as shares of the ordinary man's\n");
    std::vector<float> plain;
    for (int w = 0; w < 2; ++w) for (int f = 0; f < 10; ++f) {
        const FigurePerson p = realOf(kBodies, f == 8 ? 0 : f == 9 ? 6 : f, f > 7 ? 75.0f : 30.0f, (float)w);
        if (!p.real) continue;
        std::vector<float> v;
        const auto span = [&](float y, bool leg, bool arm, const Vec3& mid) {
            float x = 0, zl = 9, zh = -9;
            for (uint32_t i = 0; i < p.real->file.skin; ++i) {
                const BakedVert& q = p.real->file.verts[i];
                if (std::fabs(q.pos.y - y) > 0.012f || (leg && q.pos.x < 0)) continue;
                int m = 0; for (int k = 1; k < 4; ++k) if (q.weight[k] > q.weight[m]) m = k;
                const int b = q.bone[m];
                const bool isArm = b == ref.upperarm[1] || b == ref.lowerarm[1], limb = b >= 7 && b <= 17 && b != ref.neck && b != ref.chest;
                if (arm != isArm || (!arm && limb)) continue;
                x = std::max(x, std::fabs(q.pos.x - (leg || arm ? mid.x : 0))); zl = std::min(zl, q.pos.z); zh = std::max(zh, q.pos.z);
            }
            v.push_back(x * 1000); v.push_back((zh - zl) * 500);
        };
        const auto B = [&](int b) { return ref.skel.bindWorldPos[(size_t)b]; };
        for (int k = 0; k < 4; ++k) span(B(bone[k]).y, false, false, Vec3());
        const Vec3 H = B(ref.thigh[1]), K = B(ref.calf[1]), S = B(ref.upperarm[1]), E = B(ref.lowerarm[1]), A = B(ref.hand[1]);
        span(lerpf(H.y, K.y, 0.25f), true, false, lerp(H, K, 0.25f)); span(lerpf(H.y, K.y, 0.5f), true, false, lerp(H, K, 0.5f));
        span(lerpf(S.y, E.y, 0.55f), false, true, lerp(S, E, 0.55f)); span(lerpf(E.y, A.y, 0.25f), false, true, lerp(E, A, 0.25f));
        if (plain.empty()) plain = v;
        const Manner m = mannerOf(p.shape, p.phys);
        std::printf("  %-16s", p.name.c_str()); for (size_t i = 0; i < v.size(); i += 2) std::printf(" %3.0f/%3.0f", v[i], v[i + 1]);
        std::printf("\n     grown          "); for (size_t i = 0; i < v.size(); i += 2) std::printf(" %.2f/%.2f", v[i] / plain[i], v[i + 1] / plain[i + 1]);
        std::printf("\n     layer          "); const float l[8][2] = { { m.hipsX, m.hipsZ }, { m.bellyX, m.bellyZ }, { lerpf(m.bellyX, m.chestX, .65f), lerpf(m.bellyZ, m.chestZ, .65f) }, { m.chestX, m.chestZ },
            { m.thigh, m.thigh }, { m.thigh, m.thigh }, { m.upperArm, m.upperArm }, { m.forearm, m.forearm } };
        for (const auto& q : l) std::printf(" %.2f/%.2f", 1 + q[0], 1 + q[1]);
        std::printf("\n");
    }
}

// Not a check: what the rows of clear and rates are made of.
static void table() {
    std::printf("arm under the skin, m: with the layer / without\n");
    for (int f = 0; f < 8; ++f) {
        const FigurePerson p = figureOf(f);
        std::printf("  %-12s", p.name.c_str());
        for (int w = 0; w < 7; ++w) std::printf(" %s %.3f/%.3f", kWhat[w], watch(p, true, (What)w).armIn, watch(p, false, (What)w).armIn);
        std::printf("\n");
    }
    for (int f : { 0, 4, 7 }) for (int layer = 0; layer < 2; ++layer) for (int hz : { 15, 20, 30, 60, 144 }) {
        const Seen g = watch(figureOf(f, 75), layer != 0, Sprint, hz, 6, false);
        std::printf("  %-14s %d %3d fps stride %.3f steps %.1f\n", figureName(f), layer, hz, g.stride, g.cadence);
    }
}

// Arms open as far as asked and no further, at any frame rate.
static void arms() {
    std::printf("arms: how far the trunk opens them at a walk, rad\n");
    for (int f : { 4, 5, 6, 7 }) {
        float most[3]; const int hz[3] = { 15, 60, 144 };
        for (int k = 0; k < 3; ++k) {
            FigureWalker w; w.init(figureOf(f), true); most[k] = 0;
            for (int i = 0; i < 12 * hz[k]; ++i) { w.step(1.0f / (float)hz[k], order(i < 6 * hz[k] ? Walk : Jog, 0)); for (int s = 0; s < 2; ++s) most[k] = std::max(most[k], w.carriage.armOpen(s)); }
        }
        check(std::string(figureName(f)) + ": never past the limit", std::max({ most[0], most[1], most[2] }), 0, 0.501);
        check(std::string(figureName(f)) + ": 15 against 144 fps", std::fabs(most[0] - most[2]), 0, 0.06);
    }
}

// What a gait laboratory would write down of each of them, for comparison with published tables.
static void norms() {
    std::printf("norms: walk      height   m/s str/H steps/min width/leg toe-out  trunk  hip+  hip-  knee stance/swing  elbow  rise  duty | stairs up m/s  down  treads a step\n");
    std::vector<FigurePerson> row;
    for (int f = 0; f < (int)Figure::Count; ++f) row.push_back(figureOf(f));
    for (int f : { 0, 1, 2, 4, 6, 7 }) row.push_back(figureOf(f, 30, 1));
    for (float age : { 45.0f, 75.0f }) for (float w : { 0.0f, 1.0f }) row.push_back(figureOf(0, age, w));
    row.push_back(figureOf(7, 75, 1));
    for (const FigurePerson& p : row) {
        FigureWalker f; f.init(p, true); const HumanRig& r = f.w.rig;
        float toe = 0, trunk = 0, hipF = -9, hipE = 9, kneeSt = 9, kneeSw = -9, elbow = 0, lo = 9, hi = -9; int down = 0, all = 0, toes = 0;
        const Seen g = watch(p, true, Walk, 60, 8, false);
        for (int i = 0; i < 60 * 12; ++i) {
            f.step(1 / 60.0f, order(Walk, 0)); if (i < 240) continue;
            const Pose& q = f.w.pose; const auto P = [&](int b) { return q.worldPos[(size_t)b]; };
            const float yaw = f.w.body.state().yaw; const Vec3 fwd = heading(yaw), right(std::cos(yaw), 0, -std::sin(yaw));
            lo = std::min(lo, P(r.pelvis).y); hi = std::max(hi, P(r.pelvis).y); ++all;
            const Vec3 up = P(r.neck) - P(r.pelvis); trunk += std::atan2(dot(up, fwd), up.y);
            for (int s = 0; s < 2; ++s) {
                const Vec3 t = P(r.calf[s]) - P(r.thigh[s]), c = P(r.foot[s]) - P(r.calf[s]);
                const float hip = std::atan2(dot(t, fwd), -t.y), knee = std::acos(clampf(dot(normalize(t), normalize(c)), -1, 1));
                hipF = std::max(hipF, hip); hipE = std::min(hipE, hip); elbow += 0.5f * std::acos(clampf(dot(normalize(P(r.lowerarm[s]) - P(r.upperarm[s])), normalize(P(r.hand[s]) - P(r.lowerarm[s]))), -1, 1));
                if (f.w.loco.legDebug(s).swinging) kneeSw = std::max(kneeSw, knee);
                else { ++down; kneeSt = std::min(kneeSt, knee); const Vec3 a = P(r.toe[s]) - P(r.foot[s]); if (a.y < 0) { toe += std::atan2(dot(a, right) * (s ? 1 : -1), dot(a, fwd)); ++toes; } }
            }
        }
        FigureWalker v; v.init(p, true); v.useStairs(); float t[4] = { 0, 0, 0, 0 }; int steps[2] = { 0, 0 };
        for (int i = 0; i < 60 * 40; ++i) {
            v.step(1 / 60.0f, order(Walk, 0)); const float z = v.w.body.state().pos.z; const float at[4] = { 4.0f, 6.9f, 9.9f, 12.8f };
            for (int k = 0; k < 4; ++k) if (t[k] == 0 && z > at[k]) t[k] = (float)i / 60;
            Locomotion::Footstep st; while (v.w.loco.consumeFootstep(st)) { if (st.pos.z > 4.0f && st.pos.z < 6.9f) ++steps[0]; if (st.pos.z > 9.9f && st.pos.z < 12.8f) ++steps[1]; }
        }
        const float D = 1 / DEG2RAD, slope = std::sqrt(1.0f + sq(0.165f / 0.29f));
        std::printf("  %-14s %5.2f %5.2f %5.2f %6.0f %9.3f %7.1f %7.1f %6.1f %5.1f %6.1f %5.1f %9.1f %6.3f %5.3f | %6.2f %6.2f %6.2f %5.2f\n", p.name.c_str(), p.phys.height, g.stride * g.cadence / 120,
                    g.stride / p.phys.height, g.cadence, g.width / (r.thighLen + r.calfLen), toe / (float)toes * D, trunk / (float)all * D, hipF * D, hipE * D, kneeSt * D, kneeSw * D, elbow / (float)all * D, hi - lo, (float)down / (2.0f * (float)all),
                    2.9f * slope / (t[1] - t[0]), 2.9f * slope / (t[3] - t[2]), 10.0f / (float)std::max(steps[0], 1), 10.0f / (float)std::max(steps[1], 1));
    }
}

// From a jog to a stand: how long it takes, and how long one foot hangs in the air at the end.
static void halt() {
    std::printf("halt: from a jog; seconds to stand on both feet, longest time on one foot after the order\n");
    float ordinary = 0;
    for (const FigurePerson& p : everybody()) {
        float time = 0, hang = 0;
        for (int start = 0; start < 6; ++start) {
            FigureWalker f; f.init(p, true); const int go = 240 + start * 6; float air = 0, last = 0;
            for (int i = 0; i < go + 240; ++i) {
                f.step(1 / 60.0f, order(i < go ? Jog : Stand, 0)); if (i < go) continue;
                const bool up = f.w.loco.legDebug(0).swinging || f.w.loco.legDebug(1).swinging;
                air = up ? air + 1 / 60.0f : 0; hang = std::max(hang, air); if (up) last = (float)(i - go) / 60;
            }
            time += last / 6;
        }
        if (ordinary == 0) ordinary = hang;
        std::printf("      %-16s %.2f s, on one foot %.2f\n", p.name.c_str(), time, hang);
        check(p.name + ": hangs on one foot no longer than the ordinary man, times", hang / ordinary, 0, 1.25);
    }
}

// People of the street by number, with habits of their own: told apart, nobody strange, soles stay.
static void people() {
    std::printf("people: 40 of the street and twins of one build        m/s stride  apart toes  sway stoop swing elbow\n");
    std::vector<Seen> s; int strange = 0; float slip = 0, extra = 0;
    for (uint32_t i = 1; i <= 40; ++i) {
        const FigurePerson p = streetPerson("", i); 
        const Seen a = watch(p, true, Walk, 60, 6), b = watch(p, false, Walk, 60, 6);
        const float k = p.phys.height;
        if (i <= 12) std::printf("      %-28s %5.2f %5.2f %6.3f %5.1f %5.1f %5.1f %5.2f %5.1f\n", p.name.c_str(), a.stride * a.cadence / 120, a.stride, a.width, mannerOf(p.shape, p.phys, i).toeOut / DEG2RAD + 6.9f, a.sway, a.stoop, a.swing, a.out);
        slip = std::max(slip, a.slip); extra = std::max(extra, a.slip - b.slip);
        const float cadence = a.cadence;
        if (!a.finite || a.stride / k < 0.6f || a.stride / k > 1.05f || cadence < 90 || cadence > 145 || a.width / k < 0.045f || a.width / k > 0.17f || a.sway > 11) { ++strange; std::printf("      strange: %s\n", p.name.c_str()); }
    }
    check("people outside what is walked by healthy ones", strange, 0, 0);
    check("soles slide more than without the layer, m", extra, -9, 0.003);
    float least = 9; std::vector<Manner> m;
    for (uint32_t i = 1; i <= 40; ++i) m.push_back(mannerOf(FigureShape(), Physique(), i));
    double mean[7] = {}, dev[7] = {};
    for (const Manner& q : m) for (int k = 0; k < 7; ++k) mean[k] += q.data()[k] / 40;
    for (const Manner& q : m) for (int k = 0; k < 7; ++k) dev[k] += sq(q.data()[k] - (float)mean[k]) / 40;
    for (size_t a = 0; a < m.size(); ++a) for (size_t b = 0; b < a; ++b) {
        float d = 0; const float unit[7] = { 0.035f, 0.11f, 1, 1, 0.06f, 0.08f, 0.15f };
        for (int k : { 0, 1, 4, 5, 6 }) d += sq((m[a].data()[k] - m[b].data()[k]) / unit[k]);
        least = std::min(least, std::sqrt(d));
    }
    check("the two most alike of 40 twins, in spreads", least, 0.35, 9);
    check("the average twin takes the step of the build, share", mean[0], -0.015, 0.015);
    check("spread of the step, share", std::sqrt(dev[0]), 0.02, 0.05);
}

// Standing at ease (anim/Alive.h) and the carriage over it.
static void alive() {
    std::printf("alive: 40 s at ease, a cuff pulled at 20 s\n");
    for (const FigurePerson& p : everybody()) {
        FigureWalker f, g; f.init(p, true); g.init(p, false); f.living = g.living = true;
        float ankle = 0, apart = 0, jump[2] = { 0, 0 }, closest = 9; bool finite = true; Vec3 was[2][3], vel[2][3]; int seen = 0;
        for (int i = 0; i < 60 * 40; ++i) {
            f.step(1 / 60.0f, order(i < 120 ? Walk : Stand, 0)); g.step(1 / 60.0f, order(i < 120 ? Walk : Stand, 0));
            if (i == 1200) { f.alive.play(Alive::Idle::Sleeve); g.alive.play(Alive::Idle::Sleeve); }
            if (i < 300) continue;
            const HumanRig& r = f.w.rig;
            const auto P = [](const FigureWalker& w, int b) { return w.w.pose.worldPos[(size_t)b]; };
            for (int s = 0; s < 2; ++s) ankle = std::max(ankle, length(P(f, r.foot[s]) - f.plain.worldPos[(size_t)r.foot[s]]));
            const float a = length(P(f, r.hand[0]) - P(f, r.hand[1])), b = length(f.plain.worldPos[(size_t)r.hand[0]] - f.plain.worldPos[(size_t)r.hand[1]]);
            closest = std::min(closest, b);
            if (b < 0.20f * r.scale) apart = std::max(apart, std::fabs(a - b));
            const int joints[3] = { r.head, r.hand[0], r.hand[1] };
            for (int k = 0; k < 2; ++k) for (int j = 0; j < 3; ++j) {
                const Vec3 now = P(k ? g : f, joints[j]), v = (now - was[k][j]) * 60.0f;
                if (seen > 1) jump[k] = std::max(jump[k], length(v - vel[k][j]));
                was[k][j] = now; vel[k][j] = v; finite = finite && std::isfinite(now.x + now.y + now.z);
            }
            ++seen;
        }
        check(p.name + ": ankles stay, m", ankle, 0, 0.0015);
        check(p.name + ": hands that meet stay together (" + std::to_string(closest).substr(0, 4) + "), m", closest < 0.20f ? apart : 9, 0, 0.035);
        // A joint of theirs changes by 0.44 to 0.52 in a steady walk (part grow).
        check(p.name + ": jump of a hand, m/s a frame", jump[0], 0, 0.44);
        check(p.name + ": finite", finite, 1, 1);
    }
}

// Pushed as people push. The layer may not make anybody slide on: that is what a fall asks for
// (main.cpp and Crowd.cpp: slideExcess over 3.6).
static void push() {
    std::printf("push: from the side and from behind, walking, jogging, stopping\n");
    for (const FigurePerson& p : everybody()) {
        float slide[2] = { 0, 0 }, way[2] = { 0, 0 }; int snags[2] = { 0, 0 };
        for (int layer = 0; layer < 2; ++layer) for (What what : { Stand, Walk, Jog, Stop }) for (int side = 0; side < 2; ++side) {
            FigureWalker f; f.init(p, layer != 0); Vec3 at;
            for (int i = 0; i < 60 * 7; ++i) {
                f.step(1 / 60.0f, order(what, (float)i / 60));
                if (i % 90 == 89 && i > 180) { if (i < 270) at = f.w.body.state().pos; f.w.body.addImpulse(side ? Vec3(1.8f, 0, 0) : Vec3(0, 0, 1.8f)); }
                slide[layer] = std::max(slide[layer], f.w.body.slideExcess());
                Locomotion::Snag sn; while (f.w.loco.consumeSnag(sn)) ++snags[layer];
            }
            if (what == Stand) way[layer] = std::max(way[layer], length(f.w.body.state().pos - at));
        }
        check(p.name + ": sliding on past that without the layer, m/s", slide[1] - slide[0], -9, 0.15);
        check(p.name + ": pushed off the spot further, m", way[1] - way[0], -9, 0.05);
        check(p.name + ": trips more", snags[1] - snags[0], -99, 0);
    }
}

// Bodies from all over the scale and beyond, at uneven frames, with nonsense in between; and the price.
static void ends() {
    std::printf("ends: 240 bodies at random, frames of 5 to 100 ms, wrong numbers put in\n");
    unsigned rng = 77; const auto R = [&](float a, float b) { rng = rng * 1664525u + 1013904223u; return a + (b - a) * (float)(rng >> 8) / 16777215.0f; };
    const float nan = std::nanf(""), inf = INFINITY;
    int broken = 0, moved = 0; float worst = 0, open = 0;
    for (int n = 0; n < 240; ++n) {
        FigureShape shape; for (float& m : shape.muscle) m = R(-0.3f, 2.6f); shape.fat = R(-0.2f, 2.4f); shape.fatPlace = R(-1.3f, 1.3f);
        const float age = R(18, 95), female = saturate(R(-0.6f, 1.6f));
        FigurePerson p = personOf(FigureShape(), "any", age, female, R(1.45f, 2.05f)); p.shape = shape; p.seed = (uint32_t)(n % 3) * 91u;
        FigureWalker f; f.init(p, true); f.living = n % 2 == 0; bool fine = true; float off = 0;
        const What doing[4] = { (What)(int)R(0, 6.99f), (What)(int)R(0, 6.99f), (What)(int)R(0, 6.99f), (What)(int)R(0, 6.99f) }; float t = 0;
        for (int i = 0; i < 260; ++i) {
            const float dt = R(0, 1) > 0.3f ? 1 / 60.0f : R(0.005f, 0.1f); t += dt;
            if (i == 90) { FigureShape bad = shape; bad.fat = n % 3 == 0 ? nan : inf; bad.muscle[1] = -inf; f.carriage.setBody(bad, p.phys); Physique who = p.phys; who.age = nan; f.carriage.setBody(shape, who); }
            if (i == 150) f.carriage.setBody(figureShape((Figure)(n % 8)), p.phys);
            if (i % 50 == 49) f.in.allow = R(0, 1) > 0.4f ? 1.0f : 0.0f;
            if (i % 70 == 69) f.in.arms = R(0, 1) > 0.4f ? 1.0f : 0.0f;
            if (i == 200) { Pose copy = f.w.pose; f.carriage.update(f.in, f.w.body.state(), f.w.loco, 0.0f, copy); f.carriage.update(f.in, f.w.body.state(), f.w.loco, nan, copy); f.w.pose = copy; }
            f.step(dt, order(doing[i / 65], t));
            for (const Vec3& q : f.w.pose.worldPos) if (!std::isfinite(q.x + q.y + q.z)) fine = false;
            if (!fine) break;
            for (int k = 0; k < 2; ++k) {
                const size_t a = (size_t)f.w.rig.foot[k];
                if (!f.w.loco.legDebug(k).swinging) off = std::max(off, length(f.w.pose.worldPos[a] - f.plain.worldPos[a]));
                open = std::max(open, f.carriage.armOpen(k));
            }
        }
        if (!fine) { ++broken; if (broken < 4) std::printf("      broken: body %d after %.2f s\n", n, t); }
        if (off > 0.004f) ++moved;
        worst = std::max(worst, off);
    }
    check("bodies whose pose is not a number", broken, 0, 0);
    check("a planted ankle moved by the layer (" + std::to_string(moved) + " bodies), m", worst, 0, 0.004);
    check("the arm never opens past its limit, rad", open, 0, 0.55);
    FigureWalker f; f.init(figureOf(7), true); for (int i = 0; i < 120; ++i) f.step(1 / 60.0f, order(Walk, 0));
    const auto from = std::chrono::steady_clock::now(); Pose copy; const int times = 20000; float keep = 0;
    for (int i = 0; i < times; ++i) { copy = f.plain; f.carriage.update(f.in, f.w.body.state(), f.w.loco, 1 / 60.0f, copy); keep += copy.worldPos[3].x; }
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count() / times;
    check("one person a frame, microseconds" + std::string(keep == 12345.0f ? " " : ""), us, 0, 40);
    std::printf("      memory of one: %d bytes\n", (int)sizeof(Carriage));
}

// ---- round 9: what the review of the code found
static float bumps(void* user, float, float z) {
    switch (*(int*)user) {
    case 0: return z > 6 ? 0.15f : 0.0f;                    // a kerb
    case 1: return z > 6 ? 3.0f : 0.0f;                     // a wall
    case 2: return z > 6 ? -6.0f : 0.0f;                    // a drop
    default: return std::max(0.0f, z - 4.0f) * 0.35f;       // a steep street
    }
}

static void code() {
    std::printf("code: kerbs are no stairs, a bad frame is forgotten, a fall is come back from softly\n");
    const char* what[4] = { "a kerb", "a wall", "a drop", "a slope of 35%" };
    for (int kind = 0; kind < 4; ++kind) {
        FigureWalker f; f.init(figureOf(0, 75), true); f.carriage.setHeightQuery(&bumps, &kind);
        float least = 1;
        for (int i = 0; i < 60 * 9; ++i) { f.step(1 / 60.0f, order(Walk, 0)); least = std::min(least, f.carriage.stairPace()); }
        check(std::string(what[kind]) + ": slowest pace of a man of 75", least, kind ? 0.95 : 0.80, 1);
    }
    for (int figure : { 0, 7 }) {
        FigureWalker f; f.init(figureOf(figure), true);
        for (int i = 0; i < 120; ++i) f.step(1 / 60.0f, order(Walk, 0));
        const float nan = std::nanf(""); CharacterState bad = f.w.body.state(); bad.crouch = nan; CarriageInput in = f.in; in.arms = nan;
        const LocoConfig base; Locomotion sick; sick.init(&f.w.rig); sick.cfg.strideBase = nan; sick.reset(f.w.body.state());
        Pose p = f.plain; for (int i = 0; i < 5; ++i) { sick.update(f.w.body.state(), 1 / 60.0f, p); p = f.plain; f.carriage.update(in, bad, sick, 1 / 60.0f, p); }
        p = f.plain; for (int i = 0; i < 3; ++i) { p = f.plain; f.carriage.update(f.in, f.w.body.state(), f.w.loco, 1 / 60.0f, p); }
        bool fine = std::isfinite(f.carriage.stairPace() + f.carriage.gait(base).strideBase + f.carriage.gait(base).armSwingGain);
        for (const Vec3& q : p.worldPos) fine = fine && std::isfinite(q.x + q.y + q.z);
        check(figureOf(figure).name + ": numbers again after a bad gait", fine, 1, 1);
    }
    for (const FigurePerson& who : { figureOf(5), figureOf(7), figureOf(0, 75) }) {
        FigureWalker f; f.init(who, true);
        for (int i = 0; i < 180; ++i) { f.carriage.setBody(who.shape, who.phys); f.step(1 / 60.0f, order(Walk, 0)); }
        for (int i = 0; i < 30; ++i) f.carriage.setBody(who.shape, who.phys);           // down on the ground
        f.carriage.setBody(who.shape, who.phys); f.step(1 / 60.0f, order(Walk, 0));
        float off = 0; for (size_t b = 0; b < f.plain.worldPos.size(); ++b) off = std::max(off, length(f.w.pose.worldPos[b] - f.plain.worldPos[b]));
        check(who.name + ": first frame back, m from the plain gait", off, 0, 0.012);
    }
    {   // the same Carriage for the next person
        FigureWalker f; f.init(figureOf(7), true); f.carriage.init(&f.w.rig); const FigurePerson o = figureOf(0); f.carriage.setBody(o.shape, o.phys);
        check("init again: nothing of the last person", f.carriage.manner().ordinary(), 1, 1);
    }
    float least = 1; for (uint32_t s = 1; s < 4000; ++s) { FigureShape a; a.setMuscle(2.0f); a.fat = 0.5f * (float)(s % 5); Physique who; who.age = 40.0f + (float)(s % 50); least = std::min(least, 1.0f + mannerOf(a, who, s).swing); }
    check("the arms of nobody swing the wrong way", least, 0.1, 1);
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "table")) { table(); return 0; }
    if (argc > 1 && !std::strcmp(argv[1], "girth")) { girth(); return 0; }
    const struct { const char* name; void (*run)(); } parts[] = {
        { "same", same }, { "slide", slide }, { "clear", clear }, { "grow", grow }, { "rates", rates }, { "stairs", stairs }, { "look", look }, { "real", real }, { "norms", norms }, { "arms", arms }, { "code", code }, { "alive", alive }, { "people", people }, { "halt", halt }, { "push", push }, { "ends", ends } };
    int ran = 0;
    for (const auto& p : parts) {
        bool want = argc < 2;
        for (int i = 1; i < argc; ++i) want = want || !std::strcmp(argv[i], p.name);
        if (want) { p.run(); ++ran; }
    }
    if (!ran) { std::printf("no such part\n"); return 2; }
    std::printf("%s (%d failures)\n", fails ? "FAILED" : "all good", fails);
    return fails ? 1 : 0;
}
