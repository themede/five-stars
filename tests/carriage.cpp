// =============================================================================
//  carriage - the layer of anim/Carriage.h, on the real controller and gait.
//
//    carriage                 everything
//    carriage same clear      some of the parts: same slide clear grow rates stairs look
//
//  same    an ordinary figure of thirty: configs and pose equal to the last bit
//  slide   soles on the ground slide no more than without the layer
//  clear   arms out of the trunk and the thighs, legs out of each other
//  grow    thin -> stout -> obese -> bodybuilder -> ordinary while walking: no jump
//  rates   15 .. 144 frames a second show the same person
//  stairs  up and down a flight
//  look    are the figures told apart, by numbers
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\carriage.cpp
//        src\anim\Carriage.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\carriage.exe
// =============================================================================
#include "carriage_walk.h"
#include <cstring>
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
    float width = 0, stride = 0, cadence = 0, sway = 0, hips = 0, stoop = 0, swing = 0, out = 0, knee = 9;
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
    float lo[3] = { 9, 9, 9 }, hi[3] = { -9, -9, -9 }; double sums[2] = { 0, 0 }; int frames = 0;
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
        const float v[3] = { std::atan2(dot(up, right), up.y), dot(P(r.pelvis) - cs.pos, right), dot(P(r.hand[0]) - P(r.chest), fwd) };
        for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); }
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
    g.sway = (hi[0] - lo[0]) / DEG2RAD; g.hips = hi[1] - lo[1]; g.swing = hi[2] - lo[2];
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
        const FigurePerson p = figureOf(0, 30, (float)(who & 1), who > 1 ? 1.95f : 0.0f);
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
        check(p.name + ": arm (" + where + "; without " + std::to_string(today).substr(0, 6) + ")", worst, -1, 0.012);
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
            steady = std::max(steady, watch(p, true, Walk, hz, 6, false).jump);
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
    float most = 0;
    for (int a = 0; a < (int)Figure::Count; ++a) for (int b = 0; b < a; ++b) {
        const FigureShape A = figureShape((Figure)a), B = figureShape((Figure)b);
        Manner was; Physique who;
        const Manner m0 = mannerOf(A, who), m1 = mannerOf(B, who);
        for (int i = 0; i <= 200; ++i) {
            FigureShape s; const float t = (float)i / 200;
            for (int g = 0; g < kMuscleGroups; ++g) s.muscle[g] = lerpf(A.muscle[g], B.muscle[g], t);
            s.fat = lerpf(A.fat, B.fat, t); s.fatPlace = lerpf(A.fatPlace, B.fatPlace, t);
            const Manner m = mannerOf(s, who);
            for (int k = 0; k < Manner::kCount && i; ++k) {
                float full = 0.02f; for (const Manner* e : { &m0, &m1 }) full = std::max(full, std::fabs(e->data()[k]));
                most = std::max(most, std::fabs(m.data()[k] - was.data()[k]) / full);
            }
            was = m;
        }
    }
    check("one two-hundredth of the way: largest share of a number", most, 0, 0.06);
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
                // A step is a whole number of frames: a sprinter's at 15 is four or five.
                const float frame = a.stride * a.cadence / 120 / (float)hz;
                stride = std::max(stride, std::fabs(b.stride - a.stride) - frame);
                sway = std::max(sway, apart(b.sway, a.sway, c.sway, d.sway));
                out = std::max(out, apart(b.out, a.out, c.out, d.out));
            }
            const std::string n = p.name + " " + kWhat[what] + ": ";
            check(n + "finite", finite, 1, 1);
            check(n + "feet apart, m", width, 0, 0.012);
            check(n + "stride past one frame of way, m", stride, -9, 0.06);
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
    std::printf("look: at their own walk          m/s  stride  steps  apart  sway  hips stoop swing elbow  knee\n");
    std::vector<Seen> s; std::vector<FigurePerson> row;
    for (int f = 0; f < (int)Figure::Count; ++f) row.push_back(figureOf(f));
    row.push_back(figureOf(0, 75)); row.push_back(figureOf(0, 75, 1)); row.push_back(figureOf(7, 30, 1));
    for (const FigurePerson& p : row) for (int layer = 0; layer < 2; ++layer) {
        const Seen g = watch(p, layer != 0, Walk, 60, 8, false);
        std::printf("      %-16s %-8s %5.2f %6.2f %6.0f %6.3f %5.1f %5.3f %5.1f %5.2f %5.1f %5.1f\n", p.name.c_str(), layer ? "" : "today",
                    g.stride * g.cadence / 120, g.stride, g.cadence, g.width, g.sway, g.hips, g.stoop, g.swing, g.out, g.knee);
        if (layer) s.push_back(g);
    }
    check("obese: feet further apart than ordinary, times", s[7].width / s[0].width, 1.3, 1.9);
    check("stout: ...", s[6].width / s[0].width, 1.12, 1.45);
    check("runner: feet nearer", s[2].width / s[0].width, 0.75, 0.97);
    check("obese: sways more, deg", s[7].sway - s[0].sway, 3, 14);
    check("obese: shorter stride, m", s[0].stride - s[7].stride, 0.08, 0.40);
    check("bodybuilder: elbows further out, deg", s[4].out - s[0].out, 8, 35);
    check("bodybuilder: arms swing less, times", s[4].swing / s[0].swing, 0.4, 0.85);
    check("old man: stoops, deg", s[8].stoop - s[0].stoop, 6, 22);
    check("old man: shorter stride, m", s[0].stride - s[8].stride, 0.12, 0.45);
    check("old man: arms swing less, times", s[8].swing / s[0].swing, 0.3, 0.85);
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

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "table")) { table(); return 0; }
    const struct { const char* name; void (*run)(); } parts[] = {
        { "same", same }, { "slide", slide }, { "clear", clear }, { "grow", grow }, { "rates", rates }, { "stairs", stairs }, { "look", look } };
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
