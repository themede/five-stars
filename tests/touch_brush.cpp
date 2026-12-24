// =============================================================================
//  touch_brush.cpp - do two people who meet look like it (src/touch/Brush).
//
//  Everything is measured on the capsules of the finished pose, with the roots
//  parted by BodyParting, in the order of the game's frame.
//    touch_brush            every section
//    touch_brush walk       one of: walk pass still fps cost
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /D_CRT_SECURE_NO_WARNINGS tests\touch_brush.cpp
//        src\touch\Brush.cpp src\touch\BodyContact.cpp src\touch\BodyShape.cpp
//        src\body\BodyTypes.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp
//        src\game\Physique.cpp src\world\Ground.cpp src\world\Water.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp
//        /Fobuild\tobj\ /Fe:build\touch_brush.exe
// =============================================================================
#include <chrono>
#include <cstring>
#include "touch_brush_rig.h"

using namespace pm;

static int g_bad = 0;
static const char* mark(bool ok) { if (!ok) ++g_bad; return ok ? "" : " <<"; }

// Somebody coming at somebody standing, the stick held forward all the time.
static void walkIn(int gait, float off, float yaw, float hMe, float hHe, float fps, bool brush, bool judge) {
    BrushScene s; s.useBrush = brush;
    BrushMan& a = s.add(hMe, Vec3(0, 0, 0), 0.0f);
    s.add(hHe, Vec3(off, 0, 5.0f), yaw);
    a.want = Vec3(0, 0, 1); a.gait = gait;
    const float dt = 1.0f / fps;
    float top = 0.0f, clear0 = 0.0f; bool fell = false;
    for (int i = 0; i < (int)(5.0f * fps); ++i) {
        s.step(dt);
        top = std::max(top, a.ctrl.state().speed);
        fell = fell || s.men[1]->fall.active();
    }
    BrushMan& he = *s.men[1];
    clear0 = a.ctrl.state().pos.z;
    std::printf("  %.1f m/s off %.2f %-5s %.2f>%.2f %3.0ffps%s: deep %+.3f %s-%s, run %2d%s | he bump %.1f, %2.0f deg by 0.1 s, %2.0f most%s | moved %.2f%s | me %4.0f deg | slip %.1f/%.1f ours %.1f/%.1f mm%s | z %.1f%s\n",
        top, off, yaw > 3.0f ? "face" : yaw > 0.1f ? "side" : "back", hMe, hHe, fps, brush ? "" : " no brush",
        s.worst.depth, partName(s.worst.a), partName(s.worst.b), s.longest,
        judge ? mark(s.worst.depth < 0.02f || s.longest <= 2) : "",
        he.bump, he.turnAt01 * RAD2DEG, he.maxTurn * RAD2DEG,
        judge && !fell && he.bump > 0 ? mark(he.maxTurn * RAD2DEG <= 36 && he.turnAt01 * RAD2DEG >= 10) : "",
        he.moved, judge && !fell ? mark(he.moved <= 0.5f) : "", a.maxTurn * RAD2DEG,
        a.slip * 1000, he.slip * 1000, a.ours * 1000, he.ours * 1000, judge ? mark(std::max(a.ours, he.ours) < 0.003f) : "",
        clear0, fell ? " FELL" : clear0 < 5.3f ? " stuck" : "");
}

// Two people the other way round on one line.
static void pass(int gait, float off, float h, float fps) {
    BrushScene s;
    BrushMan& a = s.add(1.79f, Vec3(0, 0, 0), 0.0f);
    s.add(h, Vec3(off, 0, 7.0f), PI);
    BrushMan& b = *s.men[1];
    s.men[0]->want = Vec3(0, 0, 1); b.want = Vec3(0, 0, -1); s.men[0]->gait = b.gait = gait;
    float slow = 9.0f, jerk = 0.0f; Vec3 va, vb;
    for (int i = 0; i < (int)(6.0f * fps); ++i) {
        s.step(1.0f / fps);
        const CharacterState& sa = a.ctrl.state(); const CharacterState& sb = b.ctrl.state();
        if (s.t > 1.0f) {
            slow = std::min(slow, std::min(sa.speed, sb.speed));
            jerk = std::max(jerk, std::max(length(sa.velocity - va), length(sb.velocity - vb)));
        }
        va = sa.velocity; vb = sb.velocity;
    }
    std::printf("  gait %d off %.2f, %.2f m %3.0ffps: deep %+.3f %s-%s, run %2d%s | slowest %.2f m/s%s, jump %.2f m/s | turn %3.0f %3.0f deg | aside %.2f %.2f | slip %.1f %.1f mm\n",
        gait, off, h, fps, s.worst.depth, partName(s.worst.a), partName(s.worst.b), s.longest,
        mark(s.worst.depth < 0.02f || s.longest <= 2), slow, mark(slow > 0.4f), jerk,
        a.maxTurn * RAD2DEG, b.maxTurn * RAD2DEG,
        std::fabs(a.ctrl.state().pos.x), std::fabs(b.ctrl.state().pos.x - off), a.slip * 1000, b.slip * 1000);
}

// Put close and left alone.
static void still(const char* name, int n, float gapX, float gapZ, float yaw2, float fps) {
    BrushScene s;
    const float H[6] = { 1.79f, 1.55f, 1.96f, 1.79f, 1.70f, 1.86f };
    for (int i = 0; i < n; ++i) {
        const float yaw = i & 1 ? yaw2 : (n == 2 && gapX > 0 ? 0.0f : 0.0f);
        s.add(H[i], Vec3((float)(i % 3) * gapX, 0, n == 2 ? (float)i * gapZ : (float)(i / 3) * gapZ), yaw);
    }
    float shake = 0.0f, legs = 0.0f; const char* what = "";
    for (int i = 0; i < (int)(5.0f * fps); ++i) {
        if (i == (int)(1.5f * fps)) { s.worst.depth = -9; s.longest = 0; }
        s.step(1.0f / fps);
        if (s.t < 2.5f) continue;
        for (auto& m : s.men) for (int p = 0; p < kPartCount; ++p) {
            const size_t b = (size_t)partEndBone(m->rig, (Part)p);
            // Shaking is a change of direction every frame; breathing is not.
            const auto turnOf = [&](const Pose& a, const Pose& c, const Pose& e) { return 0.5f * length(a.worldPos[b] - c.worldPos[b] * 2.0f + e.worldPos[b]); };
            const float d = turnOf(m->pose, m->before, m->before2) - turnOf(m->bareNow, m->bareWas, m->bareWas2);
            legs = std::max(legs, d);
            const float d1 = turnOf(m->laid, m->laidWas, m->laidWas2) - turnOf(m->bareNow, m->bareWas, m->bareWas2);
            if (d1 > shake) { shake = d1; what = partName((Part)p); }
        }
    }
    const TouchContact g = s.gap();
    std::printf("  %-14s %d men %3.0ffps: air %+.3f (%s-%s), deepest %+.3f run %d%s | shake over the gait's own %.2f mm a frame (%s), after settle %.2f%s\n",
        name, n, fps, -g.depth, partName(g.a), partName(g.b), s.worst.depth, s.longest,
        mark(s.worst.depth < 0.02f || s.longest <= 2), shake * 1000, what, legs * 1000, mark(shake < 0.0010f));
}

int main(int argc, char** argv) {
    const char* only = argc > 1 ? argv[1] : "";
    const auto on = [&](const char* s) { return !*only || !std::strcmp(only, s); };
    if (on("walk")) {
        std::printf("[walk] somebody walks into somebody standing\n");
        for (int g : { 0, 1, 2 }) for (float o : { 0.0f, 0.3f, 0.5f }) {
            walkIn(g, o, PI, 1.79f, 1.79f, 60, false, false);
            walkIn(g, o, PI, 1.79f, 1.79f, 60, true, true);
        }
        for (float yaw : { 0.0f, HALF_PI }) for (int g : { 0, 1 }) for (float o : { 0.0f, 0.3f, 0.5f })
            walkIn(g, o, yaw, 1.79f, 1.79f, 60, true, true);
        for (float h : { 1.55f, 1.96f }) for (float o : { 0.0f, 0.3f }) {
            walkIn(1, o, PI, 1.79f, h, 60, true, true); walkIn(1, o, PI, h, 1.79f, 60, true, true);
        }
    }
    if (on("fps")) {
        std::printf("[fps] the same at 30 and 144\n");
        for (float f : { 30.0f, 144.0f }) for (int g : { 0, 1 }) for (float o : { 0.0f, 0.3f, 0.5f })
            walkIn(g, o, PI, 1.79f, 1.79f, f, true, true);
    }
    if (on("pass")) {
        std::printf("[pass] two people towards each other, neither steering\n");
        for (int g : { 0, 1 }) for (float o : { 0.0f, 0.2f, 0.4f, 0.55f, 0.75f }) pass(g, o, 1.79f, 60);
        for (float h : { 1.55f, 1.96f }) pass(0, 0.3f, h, 60);
        for (float f : { 30.0f, 144.0f }) pass(0, 0.3f, 1.79f, f);
    }
    if (on("still")) {
        std::printf("[still] close together\n");
        for (float f : { 30.0f, 60.0f, 144.0f }) {
            still("face to face", 2, 0, 0.30f, PI, f);
            still("chest to back", 2, 0, 0.30f, 0, f);
            still("side by side", 2, 0.40f, 0, 0, f);
            still("a lift", 6, 0.46f, 0.32f, 0, f);
        }
    }
    if (on("cost")) {
        BrushScene s;
        for (int i = 0; i < 40; ++i) s.add(1.79f, i < 20 ? Vec3((float)(i / 2) * 6.0f, 0, (float)(i & 1) * 0.42f)
                                                         : Vec3((float)i * 6.0f, 0, 40.0f), i & 1 ? PI : 0.0f);
        for (int i = 0; i < 30; ++i) s.step(1.0f / 60.0f);
        std::vector<BrushBody> b;
        for (auto& m : s.men) b.push_back({ &m->brush, &m->rig, &m->pose, Vec3(), Vec3(), m->phys.mass, false });
        double sum = 0; const int N = 400;
        for (int k = 0; k < N; ++k) {
            for (auto& m : s.men) m->loco.update(m->ctrl.state(), 1.0f / 60.0f, m->pose);
            const auto t0 = std::chrono::steady_clock::now();
            brushAll(b.data(), 40, 1.0f / 60.0f);
            sum += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        }
        std::printf("[cost] 40 people, 10 close pairs: %.3f ms a frame%s\n", sum / N, mark(sum / N < 0.3));
    }
    std::printf(g_bad ? "%d BAD\n" : "all good\n", g_bad);
    return g_bad ? 1 : 0;
}
