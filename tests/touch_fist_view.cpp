// =============================================================================
//  touch_fist_view.cpp - looking at punches. The numbers are touch_fist.cpp's.
//
//    touch_fist_view.exe [sheet ...]      no names = all of them
//      jab cross hook      one punch, three pairs of heights, five moments
//      guard               the three against somebody who is covered
//      miss                they step away and it goes past
//      fight               two people left to it, every hit
//      six                 six people
//
//  Build: node tools\phys\ctest.js touch_fist_view --wx --dir build_touch_fist
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\touch_fist_view.cpp src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\body\HitReact.cpp
//       src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//       src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\touch_fist_view.exe
//       /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#define TOUCH_STAGE_PICTURES
#include "touch_fist_bout.h"
#include <cstring>

using namespace pm;

static int g_argc;
static char** g_argv;
static bool want(const char* name) {
    if (g_argc < 2) return true;
    for (int i = 1; i < g_argc; ++i) if (!std::strcmp(g_argv[i], name)) return true;
    return false;
}
static float fistGap(const Bout& w, int a, int b, int h) {
    const TouchCap& c = w.sc[a].shape.at(sided(Part::HandL, h));
    return -touchBall(w.sc[b].shape, c.b, c.r).depth;
}
// The stage makes its palettes from the plan, so the closed hand goes in there
// for as long as the picture takes: the same stretch fistClench gives the game.
static void shoot(TouchPictures& pic, Bout& w, const char* what) {
    std::vector<Vec3> kept;
    for (int i = 0; i < w.sc.count(); ++i) {
        Vec3& f = w.sc[i].rig.plan.at(BodyZone::Hand);
        kept.push_back(f);
        const float c = std::max(w.sc[i].fists.clenched(0), w.sc[i].fists.clenched(1));
        f = f * lerp(Vec3(1, 1, 1), Vec3(2.0f, 0.50f, 0.92f), c);
    }
    pic.shot(w.sc, what);
    for (int i = 0; i < w.sc.count(); ++i) w.sc[i].rig.plan.at(BodyZone::Hand) = kept[(size_t)i];
}
static void head(TouchPictures& pic, const Bout& w, float dist, float angle) {
    pic.look(w.sc.middle(0, 1) + Vec3(0, 0.18f, 0), dist, 0.15f, angle);
}

// One punch, five moments of it: loading, half way, the hit, 0.1 s and 0.3 s on.
static void row(TouchPictures& pic, PunchKind k, float a, float b, float d, bool cover, const Vec3& run, float angle, Part part) {
    const char* n[3] = { "jab", "cross", "hook" };
    // The dice pick the place, so throw them until it is the one asked for.
    for (uint32_t seed = 1; seed < 200; ++seed) {
        Bout w;
        w.sc.dt = 1.0f / 120.0f;
        w.add(a, Vec3(), 0.0f, 0.0f, seed);
        w.add(b, Vec3(0, 0, d), PI, 0.0f, seed + 9);
        w.b[0]->foe = 1; w.b[1]->foe = 0; w.b[1]->cover = cover; w.b[1]->skill = 2.0f;
        if (seed & 1) w.sc[0].fists.punch(1, PunchKind::Jab);
        for (int i = 0; i < 100; ++i) w.step();
        if (lengthSq(run) > 0.0f) {             // running past, thrown as they come by
            w.sc.parting = TouchParting::None;
            w.b[1]->foe = -1;
            w.sc[1].ctrl.setAimLock(false, 0.0f);
            w.sc[1].ctrl.teleport(Vec3(-3.0f * run.x, 0, d));
            for (int i = 0; i < 2000 && w.sc[1].pos().x * run.x < 0.0f; ++i) { w.sc[1].walk(run, 2); w.step(); }
        }
        const int hand = w.sc[0].fists.nextHand();
        if (!w.throwAt(0, k) || w.sc[0].fists.kindOf(hand) != k || w.b[0]->st.part != part) continue;
        if ((seed & 1) != (part == Part::Head ? 0u : 1u) && seed < 40) continue;
        char s[128];
        bool met = false, shotMid = false;
        int after = 0;
        const bool past = lengthSq(run) > 0.0f;
        const Vec3 stand = w.sc[0].pos() + Vec3(0, 1.25f, 0.45f);
        for (int i = 0; i < 110; ++i) {
            if (lengthSq(run) > 0.0f) w.sc[1].walk(run, 2);
            w.step();
            const ArmPhase p = w.sc[0].fists.phase(hand);
            head(pic, w, 2.5f, angle);
            if (past) pic.look(stand, 3.6f, 0.5f, angle);
            if (i == 6) { std::snprintf(s, sizeof s, "%s %.2f on %.2f: loading", n[(int)k], a, b); shoot(pic, w, s); }
            if (p == ArmPhase::Strike && !shotMid && fistGap(w, 0, 1, hand) < 0.16f) { shotMid = true; std::snprintf(s, sizeof s, "on the way, %.0f cm", 100 * fistGap(w, 0, 1, hand)); shoot(pic, w, s); }
            for (const FistHit& h : w.hits) if (h.by == 0 && !met) {
                met = true;
                std::snprintf(s, sizeof s, "%s %s %.0f Ns, %+.0f mm", h.guarded ? "BLOCK" : "HIT", partName(h.part), h.impulse, 1000 * fistGap(w, 0, 1, hand));
                shoot(pic, w, s);
            }
            if (!met && p == ArmPhase::Recover) { met = true; std::snprintf(s, sizeof s, "missed, open %.1f", w.sc[0].fists.open()); shoot(pic, w, s); }
            if (met && ++after == 10) { std::snprintf(s, sizeof s, "+0.08 s, %+.0f mm", 1000 * fistGap(w, 0, 1, hand)); shoot(pic, w, s); }
            if (after == 34) { shoot(pic, w, "+0.28 s"); break; }
        }
        return;
    }
    std::printf("  no %s at %s from %.2f m, %.2f on %.2f\n", n[(int)k], partName(part), d, a, b);
}

int main(int argc, char** argv) {
    g_argc = argc; g_argv = argv;
    TouchPictures pic;
    if (!pic.open()) return 0;
    const char* names[3] = { "jab", "cross", "hook" };
    const float D[3] = { 0.62f, 0.66f, 0.56f };
    for (int k = 0; k < 3; ++k) {
        if (!want(names[k])) continue;
        pic.begin(std::string("fist_") + names[k], 5);
        row(pic, (PunchKind)k, 1.79f, 1.79f, D[k], false, Vec3(), 1.9f, Part::Head);
        row(pic, (PunchKind)k, 1.55f, 1.96f, D[k] - 0.08f, false, Vec3(), 1.9f, k == 2 ? Part::Belly : Part::Chest);
        row(pic, (PunchKind)k, 1.96f, 1.55f, D[k] + 0.04f, false, Vec3(), 1.9f, Part::Head);
        pic.end(400);
    }
    if (want("hand")) {                 // the closed hand, from near by
        pic.begin("fist_hand", 4);
        for (int k = 0; k < 2; ++k) {
            Bout w;
            w.sc.dt = 1.0f / 120.0f;
            w.add(1.79f, Vec3(), 0.0f);
            w.add(1.79f, Vec3(0, 0, 0.6f), PI);
            w.b[0]->foe = 1; w.b[1]->foe = 0; w.b[0]->cover = true;
            for (int i = 0; i < 60; ++i) w.step();
            if (k == 1) {
                w.throwAt(0, PunchKind::Jab);
                for (int i = 0; i < 60; ++i) { w.step(); if (!w.hits.empty()) break; }
            }
            for (float a : { 1.9f, 0.9f }) {
                const TouchCap& c = w.sc[0].shape.at(k ? (w.hits.empty() || w.hits[0].hand ? Part::HandR : Part::HandL) : Part::HandR);
                pic.look((c.a + c.b) * 0.5f, 0.8f, 0.10f, a);
                shoot(pic, w, k ? "the hit" : "guard");
            }
        }
        pic.end(480);
    }
    if (want("guard")) {
        pic.begin("fist_guard", 5);
        for (int k = 0; k < 3; ++k) row(pic, (PunchKind)k, 1.79f, 1.79f, D[k], true, Vec3(), k == 2 ? 2.4f : 1.9f, Part::Head);
        pic.end(400);
    }
    if (want("miss")) {
        pic.begin("fist_miss", 5);
        for (int k = 0; k < 3; ++k) row(pic, (PunchKind)k, 1.79f, 1.79f, D[k], false, Vec3(k == 1 ? -1.0f : 1.0f, 0, 0), 1.9f, Part::Head);
        pic.end(400);
    }
    for (int n : { 2, 6 }) {
        if (!want(n == 2 ? "fight" : "six")) continue;
        pic.begin(n == 2 ? "fist_fight" : "fist_six", 4);
        Bout w;
        const float hs[3] = { 1.79f, 1.55f, 1.96f };
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n;
            w.add(hs[i % 3], Vec3(std::sin(a), 0, std::cos(a)) * (n == 2 ? 0.9f : 1.3f), a + PI, 0.0f, 5u);
        }
        for (int i = 0; i < n; ++i) { w.b[(size_t)i]->foe = i ^ 1; w.b[(size_t)i]->brain = true; }
        int shots = 0;
        for (int i = 0; i < 60 * 30 && shots < 12; ++i) {
            w.step();
            for (const FistHit& h : w.hits) {
                char s[128];
                std::snprintf(s, sizeof s, "%.1f s %d on %d %s %s %.0f Ns %s", w.sc.time, h.by, h.who, names[(int)h.kind], partName(h.part), h.impulse, h.guarded ? "block" : "");
                const Vec3 d = w.sc[h.who].pos() - w.sc[h.by].pos();
                pic.look(w.sc.middle(h.by, h.who) + Vec3(0, 0.1f, 0), n == 2 ? 3.0f : 4.2f, 0.3f, std::atan2(d.x, d.z) + 1.7f);
                shoot(pic, w, s);
                ++shots;
                break;
            }
        }
        pic.end(480);
    }
    return 0;
}
