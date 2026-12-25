// =============================================================================
//  muscle_work.cpp - do the muscles that hold a pose pull, and only those?
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\muscle_work.cpp ^
//         src\anim\MuscleWork.cpp src\anim\SoftFlesh.cpp src\anim\Skeleton.cpp ^
//         src\anim\BodyPlan.cpp src\game\Physique.cpp /Fobuild\tobj\ /Fe:build\muscle_work.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "../src/anim/MuscleWork.h"
#include "../src/anim/Skeleton.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, float got) {
    std::printf("%s  %-66s %.4g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Stance { float hip = 0, knee = 0, ankle = 0, shoulder = 0, elbow = 0, back = 0, armOut = 0; bool oneLeg = false; Vec3 at; Quat body; };   // degrees; hip, shoulder, elbow forward
static HumanRig g_rig;
// The skinning palette of a stance, the lowest foot on the ground at `at`.
static std::vector<Mat4> posed(const Stance& s) {
    const Skeleton& sk = g_rig.skel; Pose p; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    const auto turn = [&](int b, const Quat& q) { p.setWorldRot(sk, b, q); p.computeWorld(sk); };
    const float D = PI / 180;
    turn(g_rig.chest, Quat::rotX(s.back * D));
    for (int i = 0; i < 2; ++i) {
        const float a = s.oneLeg && i ? 60.0f : 0.0f;
        turn(g_rig.thigh[i], Quat::rotX(-(s.hip + a) * D)); turn(g_rig.calf[i], Quat::rotX((s.knee - s.hip + a * .3f) * D)); turn(g_rig.foot[i], Quat::rotX(s.ankle * D));
        turn(g_rig.upperarm[i], Quat::rotZ((i ? 1 : -1) * s.armOut * D) * Quat::rotX(-s.shoulder * D));
        turn(g_rig.lowerarm[i], Quat::rotZ((i ? 1 : -1) * s.armOut * D) * Quat::rotX(-(s.shoulder + s.elbow) * D));
        turn(g_rig.hand[i], Quat::rotZ((i ? 1 : -1) * s.armOut * D) * Quat::rotX(-(s.shoulder + s.elbow) * D));
    }
    std::vector<Mat4> m; p.skinningMatrices(sk, m);
    float low = 9; for (int i = 0; i < 2; ++i) low = std::min(low, std::min(transformPoint(m[g_rig.foot[i]], Vec3(0, .025f, .135f)).y, transformPoint(m[g_rig.foot[i]], Vec3(0, .025f, -.05f)).y));
    const Mat4 to = matTranslate(Vec3(0, .025f - low, 0)) * matFromQuatPos(s.body, s.at);
    for (Mat4& x : m) x = x * to;
    return m;
}
static MuscleWork held(const Stance& s, const FigureShape& f = FigureShape(), const MuscleLoad& l = MuscleLoad(), float fps = 60) {
    MuscleWork w; const auto m = posed(s); for (int i = 0; i < (int)(2 * fps); ++i) w.update(f, m.data(), (int)m.size(), 1 / fps, l);
    return w;
}
static MuscleWork moved(const std::function<Stance(float)>& at, float seconds, float fps, const FigureShape& f = FigureShape()) {
    MuscleWork w; for (int i = 0; i <= (int)(seconds * fps + .5f); ++i) { const auto m = posed(at(i / fps)); w.update(f, m.data(), (int)m.size(), 1 / fps); }
    return w;
}
static float most(const MuscleWork& w, int from = 0, int to = kBellies) { float m = 0; for (int b = from; b < to; ++b) m = std::max(m, w.rise(b)); return m; }

int main() {
    g_rig.build(1.79f);
    const FigureShape big = figureShape(Figure::Bodybuilder), stout = figureShape(Figure::Obese);

    std::puts("-- standing");
    const MuscleWork stand = held(Stance());
    check(most(stand) < .0008f, "a man who stands: nothing stands out, m", most(stand));
    check(stand.zones()[kThighL] < .1f && stand.zones()[kBelly] < .1f, "and his thighs are slack", stand.zones()[kThighL]);
    check(most(held(Stance(), big)) < .0015f, "a bodybuilder at ease neither, m", most(held(Stance(), big)));

    std::puts("-- legs");
    Stance squat; squat.hip = 80; squat.knee = 110; squat.ankle = 0; squat.back = 35;
    MuscleLoad big100; big100.mass = 100;                          // muscle weighs
    const MuscleWork low = held(squat), lowBig = held(squat, big, big100);
    check(low.pull(kQuadL) > .22f && low.pull(kGluteL) > .07f, "a squat: the front of the thigh", low.pull(kQuadL));
    check(lowBig.rise(kQuadR) > 1.4f * low.rise(kQuadR), "more of it on a bodybuilder, m", lowBig.rise(kQuadR));
    check(held(squat, stout).rise(kQuadR) < low.rise(kQuadR), "less seen under fat, m", held(squat, stout).rise(kQuadR));
    Stance toes; toes.ankle = 40;
    check(held(toes).pull(kCalfL) > .35f && held(toes).rise(kCalfL) > .003f, "on the toes: the calves, m", held(toes).rise(kCalfL));
    Stance one = squat; one.hip = 45; one.knee = 65; one.oneLeg = true;
    check(moved([&](float t) { Stance s = one; s.oneLeg = true; if (t < .2f) s.oneLeg = false; return s; }, 2, 60).pull(kQuadL) > .12f, "on one leg it works", held(one).pull(kQuadL));
    MuscleLoad seat; seat.carried = 1;
    check(held(squat, big, seat).pull(kQuadL) < .02f, "the same pose on a seat: nothing", held(squat, big, seat).pull(kQuadL));
    Stance lying = squat; lying.body = Quat::rotX(-PI * .5f);
    check(held(lying).pull(kQuadL) < .05f, "lying with the knees up: nothing", held(lying).pull(kQuadL));
    const MuscleWork fall = moved([&](float t) { Stance s = squat; s.at.y = 20 - 4.905f * t * t; return s; }, 1, 60);
    check(fall.pull(kQuadL) < .05f, "falling: nothing to carry", fall.pull(kQuadL));
    const auto landing = [&](float t) { Stance s = squat; const float y = .8f - 4.905f * t * t; s.at.y = std::max(0.0f, y); return s; };
    float peak = 0; for (float t = .38f; t < .7f; t += .02f) peak = std::max(peak, moved(landing, t, 60).pull(kQuadL));
    check(peak > 1.25f * low.pull(kQuadL) || peak > .95f, "landing takes more than standing there", peak);

    MuscleLoad heavy; heavy.mass = 130; MuscleLoad slight; slight.mass = 50;
    check(held(squat, FigureShape(), heavy).pull(kQuadL) > 1.7f * held(squat, FigureShape(), slight).pull(kQuadL), "130 kg on the same legs work harder than 50", held(squat, FigureShape(), heavy).pull(kQuadL));
    const auto kick = [](float t) { Stance s; const float k = smoothstep01((t - .5f) / .22f); s.oneLeg = true; s.hip = 0; s.knee = 80 * (1 - k); return s; };
    float quad = 0, ham = 0; for (float t = .5f; t < 1.0f; t += .02f) { const MuscleWork w = moved(kick, t, 60); quad = std::max(quad, w.pull(kQuadR)); ham = std::max(ham, w.pull(kHamR)); }
    check(quad > .15f && ham > .15f, "a kick: the front of the thigh throws the shin, the back of it stops it", std::min(quad, ham));

    std::puts("-- arms");
    Stance curl; curl.elbow = 90; MuscleLoad ten; ten.held[0] = ten.held[1] = 10;
    const MuscleWork c = held(curl, FigureShape(), ten), light = held(curl);
    check(c.pull(kBicepsR) > .4f && c.pull(kTricepsR) < .02f, "ten kilograms at a right angle: the biceps", c.pull(kBicepsR));
    check(light.pull(kBicepsR) < .2f && light.rise(kBicepsR) > .0008f, "an empty bent arm: hardly, but it is round, m", light.rise(kBicepsR));
    Stance press; press.shoulder = 60; press.elbow = 60; MuscleLoad wall; wall.push[0] = wall.push[1] = Vec3(0, 0, -150);
    check(held(press, FigureShape(), wall).pull(kTricepsL) > .2f, "pushing a wall: the triceps", held(press, FigureShape(), wall).pull(kTricepsL));
    check(held(press, FigureShape(), wall).pull(kPecL) > .15f, "and the chest", held(press, FigureShape(), wall).pull(kPecL));
    Stance hang; hang.shoulder = 100; hang.elbow = 110; MuscleLoad bar; bar.carried = 1; bar.grip[0] = bar.grip[1] = 1; bar.push[0] = bar.push[1] = Vec3(0, 330, 0);
    check(held(hang, FigureShape(), bar).pull(kBicepsL) > .5f, "hanging on bent arms: the biceps", held(hang, FigureShape(), bar).pull(kBicepsL));
    check(held(hang, FigureShape(), bar).pull(kLatL) > .4f && held(curl, FigureShape(), ten).pull(kLatL) < .02f, "the broad back too, and not in a curl", held(hang, FigureShape(), bar).pull(kLatL));
    check(held(hang, FigureShape(), bar).pull(kForearmL) > .6f, "and the grip", held(hang, FigureShape(), bar).pull(kForearmL));
    // A straight blow: 0.18 s out.
    const auto blow = [](float t) { Stance s; const float k = smoothstep01((t - .5f) / .18f); s.shoulder = 30 + 55 * k; s.elbow = 115 * (1 - k); return s; };
    const auto peakOf = [&](float fps) { MuscleWork w; float m = 0; for (int i = 0; i < (int)fps; ++i) { const auto p = posed(blow(i / fps)); w.update(FigureShape(), p.data(), (int)p.size(), 1 / fps); m = std::max(m, w.pull(kTricepsR)); } return m; };
    const float at60 = peakOf(60);
    check(at60 > .2f, "a blow: the triceps throws it", at60);
    for (float fps : { 20.0f, 30.0f, 144.0f }) { char line[80]; std::snprintf(line, sizeof line, "the same at %.0f frames a second, share of 60", fps); const float s = peakOf(fps) / at60; check(s > .65f && s < 1.4f, line, s); }

    MuscleLoad sea; sea.water = 1; sea.carried = .95f;
    const auto stroke = [](float t) { Stance s; s.elbow = 20; s.shoulder = 90 + 80 * std::sin(t * 7); s.body = Quat::rotX(PI * .5f); return s; };
    { MuscleWork w; float lat = 0; for (int i = 0; i < 120; ++i) { const auto p = posed(stroke(i / 60.0f)); w.update(FigureShape(), p.data(), (int)p.size(), 1 / 60.0f, sea); lat = std::max(lat, w.pull(kLatR)); }
      check(lat > .08f, "a stroke in the water: the broad back", lat); }

    {
        const auto at = [&](float female) { MuscleWork w; const auto p = posed(squat); for (int i = 0; i < 120; ++i) w.update(FigureShape(), p.data(), (int)p.size(), 1 / 60.0f, MuscleLoad(), female); return w.rise(kQuadR); };
        check(at(1) < .9f * at(0) && at(1) > .4f * at(0), "a woman at the same work: less of it seen, but some, share", at(1) / at(0));
        MuscleLoad rifle; rifle.held[0] = rifle.held[1] = 1.7f; Stance aims; aims.elbow = 90; aims.shoulder = 40;
        const auto arm = [&](float female) { MuscleWork w; const auto p = posed(aims); for (int i = 0; i < 120; ++i) w.update(FigureShape(), p.data(), (int)p.size(), 1 / 60.0f, rifle, female); return w.pull(kBicepsR); };
        check(arm(1) > 1.3f * arm(0) && arm(1) < .9f, "a rifle in her arms is more of what they can, share", arm(1) / arm(0));
    }

    std::puts("-- not a blow, and never a broken number");
    {
        MuscleWork w; auto m = posed(Stance());
        for (int i = 0; i < 60; ++i) w.update(FigureShape(), m.data(), (int)m.size(), 1 / 60.0f);
        Stance far_; far_.at = Vec3(80, 0, 30); m = posed(far_); float top = 0;
        for (int i = 0; i < 60; ++i) { w.update(FigureShape(), m.data(), (int)m.size(), 1 / 60.0f); top = std::max(top, most(w)); }
        check(top < .001f, "a teleport, m", top);
        const float before = most(w); auto bad = m; bad[14].m[3][1] = std::numeric_limits<float>::quiet_NaN();
        w.update(FigureShape(), bad.data(), (int)bad.size(), 1 / 60.0f); w.update(FigureShape(), m.data(), (int)m.size(), 0); w.update(FigureShape(), m.data(), (int)m.size(), 1 / 60.0f);
        check(std::fabs(most(w) - before) < .0005f, "a bone that is not a number, a pause", most(w));
        const MuscleWork car = moved([](float t) { Stance s; s.at = Vec3(900, 0, 42 * t); return s; }, 2, 60);
        check(most(car) < .001f, "carried along at 150 km/h, m", most(car));
        uint32_t rng = 7; const auto rnd = [&] { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) / 16777216.0f; };
        MuscleWork t; bool good = true;
        for (int i = 0; i < 20000; ++i) {
            Stance s; s.hip = 120 * rnd(); s.knee = 130 * rnd(); s.shoulder = 180 * rnd(); s.elbow = 140 * rnd(); s.ankle = 40 * rnd(); s.at = Vec3(rnd(), rnd(), rnd()) * .3f;
            const auto p = posed(s); t.update(big, p.data(), (int)p.size(), 1.0f / (15 + 129 * rnd()));
            for (int b = 0; b < kBellies; ++b) good = good && t.pull(b) >= 0 && t.pull(b) <= 1 && t.rise(b) <= kBulgeRange;
        }
        check(good, "20000 wild frames stay inside", 1);
    }

    std::puts("-- the surface, and the shader's table");
    {
        // Sum of the slopes of all bellies at their most and of all flesh at its limit stays under 1: no fold.
        float worst = 0;
        for (int k = 1; k < (int)Figure::Count; ++k) for (int f = 0; f < 2; ++f) {
            const FigureShape s = figureShape((Figure)k); const FleshBody b = fleshBody(s, (float)f, 0);
            const float bare = 1 - .7f * saturate(s.fat / 1.3f);
            for (float x = 0; x < .28f; x += .012f) for (float y = .2f; y < 1.6f; y += .012f) for (float z = -.2f; z < .2f; z += .012f) {
                float sum = 0;
                const auto slope = [&](const Vec3& at, const Vec3& r, float h) { const Vec3 d = fromZone(at, r, Vec3(x, y, z)); const float q = lengthSq(d); if (q < 1) sum += h * 4 * (1 - q) * length(Vec3(d.x / r.x, d.y / r.y, d.z / r.z)); };
                for (int i = 0; i < kFleshZones; ++i) slope(fleshPlace(i).at, fleshPlace(i).radius, b.zone[i].limit);
                // Biceps and triceps never pull together, nor does the skin of the arm lie on the chest.
                float arm[2] = {}; const float keep = sum; for (int i = 0; i < 2; ++i) { sum = 0; const BellyPlace& p = bellyPlace(i ? kTricepsR : kBicepsR); slope(p.at, p.radius, std::min(kBulgeRange, p.thick * (.4f + 1.2f * s.muscle[p.group]) * bare)); arm[i] = sum; } sum = keep + std::max(arm[0], arm[1]);
                for (int i = kForearmR; i < kBellies; i += 2) { const BellyPlace& p = bellyPlace(i); slope(p.at, p.radius, std::min(kBulgeRange, p.thick * (.4f + 1.2f * s.muscle[p.group]) * bare)); }
                worst = std::max(worst, sum);
            }
        }
        check(worst < 1, "the worst stretch with the flesh together, 1 is a fold", worst);
        std::string s; FILE* f = nullptr;
        if (fopen_s(&f, "shaders/living.hlsli", "rb") == 0 && f) { char buf[4096]; size_t n; while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n); std::fclose(f); }
        float off = s.empty() ? 1.0f : 0.0f;
        for (int part = 0; part < 2; ++part) {
            size_t at = s.find(part ? "kBellyReach[BELLIES] =" : "kBellyAt[BELLIES] =");
            for (int b = 0; b < kBellies && at != std::string::npos; ++b) {
                at = s.find("float3(", at + 1); float v[3] = {};
                if (at == std::string::npos || sscanf_s(s.c_str() + at, "float3(%f,%f,%f", &v[0], &v[1], &v[2]) != 3) { off = 1; break; }
                off = std::max(off, length(Vec3(v[0], v[1], v[2]) - (part ? bellyPlace(b).radius : bellyPlace(b).at)));
            }
            if (at == std::string::npos) off = 1;
        }
        check(off < 1e-5f, "living.hlsli says the same (run from the repo root), m", off);
    }
    std::printf("\n%s, %d failed\n", g_fail ? "RED" : "GREEN", g_fail);
    return g_fail != 0;
}
