// =============================================================================
//  hand_pose.cpp - fingers: joints, poses, blending (src/anim/Hands.*).
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\hand_pose.cpp src\anim\Hands.cpp
//
//  A finger is a capsule per bone here, as thick as the modelled one. In every
//  pose no finger may run through another, through the palm or through what the
//  hand holds; both hands, both people.
//    hand_pose solve     looks for the thumb of every pose again and prints it
// =============================================================================
#include "../src/anim/Hands.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace pm;

static int g_bad = 0;
static void check(bool ok, const char* what, double got = 0) {
    if (!ok) ++g_bad;
    std::printf("  %s %-62s %.4f\n", ok ? "ok  " : "FAIL", what, got);
}
static const char* kName[] = { "relaxed", "walk", "run", "fist", "grip", "trigger", "wheel", "flat", "open", "paddle", "point", "lap" };
// Radii of the bones, mm, the man's (forge/recipes/person/hands.h, kWide).
static const float kR[kFingers][3] = { { 11.0f, 11.2f, 9.6f }, { 9.4f, 8.5f, 7.4f }, { 9.6f, 8.7f, 7.6f }, { 9.0f, 8.2f, 7.1f }, { 7.7f, 7.0f, 6.2f } };

struct Hand { Vec3 at[kFingers][4]; float k; bool woman; };        // mm from the wrist, right hand
static Hand pose(const HandPose& p, bool woman) {
    static HandPalette pal; handPalette(p, p, pal);
    Hand h; const HandFrame& f = handFrame(woman); h.k = f.girth; h.woman = woman;
    const Vec3 w(0.175f, 0.920f, 0);
    for (int i = 0; i < kFingers; ++i) for (int j = 0; j < 4; ++j)
        h.at[i][j] = (transformPoint(pal.m[fingerBone(woman, 1, i, std::max(0, j - 1)) - kFingerFirst], f.joint[i][j] + w) - w) * 1000.0f;
    return h;
}
static float segSeg(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    const Vec3 u = b - a, v = d - c; float s = 0.5f, t = 0.5f;
    for (int i = 0; i < 12; ++i) { t = saturate(dot(a + u * s - c, v) / dot(v, v)); s = saturate(dot(c + v * t - a, u) / dot(u, u)); }
    return length(a + u * s - c - v * t);
}
// Clearance of two finger bones, mm; negative = one is in the other.
static float gap(const Hand& h, int f, int j, int g, int k) {
    return segSeg(h.at[f][j], h.at[f][j+1], h.at[g][k], h.at[g][k+1]) - (kR[f][j] + kR[g][k]) * h.k;
}
// The palm: four rays from the wrist to the knuckles.
static float overPalm(const Hand& h, int f, int j) {
    static const float root[4] = { 14, 5, -5, -13 }; float d = 1e9f;
    for (int i = kIndex; i <= kLittle; ++i) {
        const Vec3 a(0, -14, root[i-1] * h.k), b = h.at[i][0] + Vec3(-2, 0, 0);
        d = std::min(d, segSeg(h.at[f][j], h.at[f][j+1], a, b) - (12.0f + kR[f][j]) * h.k);
    }
    return d;
}
// What WeaponHold and the wheel put into the hand: a bar along Z, 36 mm off the
// wrist and 83 down it.
static float overBar(const Hand& h, int f, int j, float radius) {
    return segSeg(h.at[f][j], h.at[f][j+1], Vec3(-36, -83, -60), Vec3(-36, -83, 60)) - radius - kR[f][j] * h.k;
}
static bool holds(int s) { return s == (int)HandShape::Grip || s == (int)HandShape::Trigger || s == (int)HandShape::Wheel; }
static const float kBar = 15.0f;

static float thumbWorst(const Hand& h, bool bar) {
    float w = 1e9f;
    for (int j = 1; j < 3; ++j) {
        for (int g = kIndex; g <= kLittle; ++g) for (int k = 0; k < 3; ++k) w = std::min(w, gap(h, kThumb, j, g, k));
        w = std::min(w, overPalm(h, kThumb, j) + (j == 1 ? 6.0f : 0.0f));
        if (bar) w = std::min(w, overBar(h, kThumb, j, kBar));
    }
    return w;
}

static void solve() {
    for (int s = 0; s < (int)HandShape::Count; ++s) {
        HandPose start = handPose((HandShape)s); const bool bar = holds(s);
        uint32_t r = 7; const auto rnd = [&] { r = r * 1664525u + 1013904223u; return ((r >> 8) & 0xffff) / 32767.5f - 1.0f; };
        if (bar) for (int f = s == (int)HandShape::Trigger ? kMiddle : kIndex; f <= kLittle; ++f) {
            // every bone of the finger on the bar, bent in the order fingers bend
            const auto fc = [&](const HandPose& p) { float c = 0; for (int w = 0; w < 2; ++w) { const Hand h = pose(p, w == 1); for (int j = 0; j < 3; ++j) c += sq(overBar(h, f, j, kBar) + (j ? 0.5f : -1.0f)); c += 4.0f * sq(std::min(0.0f, overPalm(h, f, 2))); }
                const float a = p.flex[f][0] / DEG2RAD, b = p.flex[f][1] / DEG2RAD, e = p.flex[f][2] / DEG2RAD;
                return c + sq(std::min(0.0f, a - 5)) + sq(std::max(0.0f, b - 100)) + sq(std::max(0.0f, e - 0.70f * b)) + sq(std::min(0.0f, e - 0.35f * b)); };
            float bc = fc(start); for (int i = 0; i < 6000; ++i) { HandPose p = start; for (float& x : p.flex[f]) x += rnd() * (i % 2 ? 0.05f : 0.3f); const float c = fc(p); if (c < bc) { bc = c; start = p; } }
            std::printf("  finger %d: %.0f, %.0f, %.0f  cost %.2f\n", f, start.flex[f][0] / DEG2RAD, start.flex[f][1] / DEG2RAD, start.flex[f][2] / DEG2RAD, bc);
        }
        const bool closed = bar || s == (int)HandShape::Fist || s == (int)HandShape::Point || s == (int)HandShape::Run;
        const auto cost = [&](const HandPose& p) {
            float c = 0;
            for (int w = 0; w < 2; ++w) {
                const Hand h = pose(p, w == 1); const float clear = thumbWorst(h, bar);
                c += sq(std::min(0.0f, clear - 0.3f)) * 12.0f;
                if (bar) {
                    c += 0.5f * sq(overBar(h, kThumb, 2, kBar)) + 0.15f * sq(overBar(h, kThumb, 1, kBar));
                    if (s != (int)HandShape::Wheel) c += 0.02f * sq(std::max(0.0f, length(h.at[kThumb][3] - h.at[kMiddle][3]) - 14.0f));
                } else if (closed) {
                    // The last bone lies across the fingers it closes over: the
                    // middle bones of the first two, or their ends round a bar.
                    const int f = s == (int)HandShape::Point ? kMiddle : kIndex;
                    const int bone = 1; const Vec3 mid = lerp(h.at[f][bone], h.at[f][bone+1], 0.5f);
                    const Vec3 pad = lerp(h.at[kThumb][2], h.at[kThumb][3], 0.7f);
                    c += sq(std::max(0.0f, length(pad - mid) - (kR[f][bone] + kR[0][2]) * h.k - (s == (int)HandShape::Run ? 6.0f : 0.5f))) * 0.6f;
                    // across the fingers, not along them
                    c += 9.0f * sq(1.0f - std::fabs(normalize(h.at[kThumb][3] - h.at[kThumb][2]).z));
                }
            }
            // no further than a thumb goes, and no more bent than it has to be
            const float lo[5] = { -25, -12, -12, -58, -30 }, hi[5] = { 42, 55, 75, 58, 60 };
            const float v[5] = { p.flex[0][0], p.flex[0][1], p.flex[0][2], p.spread[0], p.twist };
            const float v0[5] = { start.flex[0][0], start.flex[0][1], start.flex[0][2], start.spread[0], start.twist };
            for (int i = 0; i < 5; ++i) { const float d = v[i] / DEG2RAD; c += sq(std::max(0.0f, std::max(lo[i] - d, d - hi[i]))) + (closed ? 0.0008f : 0.02f) * sq(d - v0[i] / DEG2RAD); }
            return c;
        };
        HandPose best = start; float bc = cost(best);
        for (int i = 0; i < 60000; ++i) {
            HandPose p = i < 6000 ? start : best; const float step = i < 6000 ? 1.0f : (i % 3 == 0 ? 0.4f : 0.06f) * (1.0f - i / 66000.0f);
            for (float& x : p.flex[0]) x += rnd() * step;
            p.spread[0] += rnd() * step; p.twist += rnd() * step;
            const float c = cost(p); if (c < bc) { bc = c; best = p; }
        }
        std::printf("%-8s thumb %.0f, %.0f, %.0f  spread %.0f  twist %.0f   cost %.3f  clear %.1f %.1f mm\n", kName[s], best.flex[0][0] / DEG2RAD, best.flex[0][1] / DEG2RAD,
                    best.flex[0][2] / DEG2RAD, best.spread[0] / DEG2RAD, best.twist / DEG2RAD, bc, thumbWorst(pose(best, false), bar), thumbWorst(pose(best, true), bar));
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "solve")) { solve(); return 0; }
    std::printf("[slots]\n");
    check(fingerBone(false, 0, 0, 0) == 32 && fingerBone(true, 1, 4, 2) == 91, "after the body and the head shape, up to 91", fingerBone(true, 1, 4, 2));

    std::printf("[the bind pose moves nothing]\n");
    for (int w = 0; w < 2; ++w) {
        HandPose p; const HandFrame& f = handFrame(w == 1);
        for (int i = 0; i < kFingers; ++i) for (int j = 0; j < 3; ++j) p.flex[i][j] = f.bent[i][j];
        const Hand h = pose(p, w == 1); float worst = 0;
        for (int i = 0; i < kFingers; ++i) for (int j = 0; j < 4; ++j) worst = std::max(worst, length(h.at[i][j] - f.joint[i][j] * 1000.0f));
        check(worst < 0.01f, w ? "woman: joints stay, mm" : "man: joints stay, mm", worst);
        const float len = length(f.joint[kMiddle][0]) * 1000 + length(f.joint[kMiddle][1] - f.joint[kMiddle][0]) * 1000 + length(f.joint[kMiddle][2] - f.joint[kMiddle][1]) * 1000 + length(f.joint[kMiddle][3] - f.joint[kMiddle][2]) * 1000;
        check(len > (w ? 170 : 184) && len < (w ? 184 : 198), "length of the hand, mm", len);
    }

    std::printf("[every pose]\n");
    for (int s = 0; s < (int)HandShape::Count; ++s) {
        float bones = 0, side = 1e9f, palm = 1e9f, thumb = 1e9f, bar = 1e9f, mirror = 0;
        const HandPose& p = handPose((HandShape)s);
        for (int w = 0; w < 2; ++w) {
            const Hand h = pose(p, w == 1); const HandFrame& f = handFrame(w == 1);
            for (int i = 0; i < kFingers; ++i) for (int j = 0; j < 3; ++j)
                bones = std::max(bones, std::fabs(length(h.at[i][j+1] - h.at[i][j]) - length(f.joint[i][j+1] - f.joint[i][j]) * 1000));
            for (int i = kIndex; i < kLittle; ++i) for (int j = 0; j < 3; ++j) for (int k = 0; k < 3; ++k) if (j || k) side = std::min(side, gap(h, i, j, i + 1, k));
            for (int i = kIndex; i <= kLittle; ++i) { palm = std::min(palm, overPalm(h, i, 2)); if (holds(s)) for (int j = 0; j < 3; ++j) bar = std::min(bar, overBar(h, i, j, kBar)); }
            thumb = std::min(thumb, thumbWorst(h, holds(s)));
        }
        static HandPalette pal; handPalette(p, p, pal);
        for (int i = 0; i < kFingerPerBody; ++i) if (i < kFingerPerHand) for (int r = 0; r < 4; ++r) for (int c = 0; c < 3; ++c)
            mirror = std::max(mirror, std::fabs(pal.m[i].m[r][c] - pal.m[i + kFingerPerHand].m[r][c] * (((r == 0) != (c == 0)) && r < 3 ? -1.0f : (r == 3 && c == 0) ? -1.0f : 1.0f)));
        std::printf(" %s\n", kName[s]);
        check(bones < 0.01f, "bones keep their length, mm", bones);
        check(mirror < 1e-5f, "the left hand is the right one mirrored", mirror);
        check(side > -2.6f, "fingers beside each other, soft skin gives 2.6 mm", side);
        check(palm > -2.5f, "fingertips on the palm, not in it", palm);
        check(thumb > -2.5f, "the thumb runs through nothing", thumb);
        // The pads of a gripping hand give: up to 5 mm of squeeze into the bar is flesh, not a clip.
        if (holds(s)) check(bar > -5.0f && bar < 5.0f, "fingers lie on a 30 mm bar", bar);
    }

    std::printf("[from anything to anything]\n");
    {
        const Mat4 id = Mat4::identity(); float jump = 0, last = 0; bool finite = true;
        for (const float fps : { 15.0f, 30.0f, 60.0f, 240.0f }) {
            HandMotion m; HandCue c; m.update(1 / fps, c, id, id); HandPose was = m.pose(1); float worst = 0;
            for (int f = 0; f < (int)(fps * 12); ++f) {
                const float t = f / fps; const int k = (int)t;
                c = HandCue(); c.speed = 6.0f * std::fabs(std::sin(t)); c.armed = k % 4 == 1; c.weapon = c.armed ? 1.0f : 0.0f; c.fist[0] = c.fist[1] = k % 4 == 2 ? 1.0f : 0.0f;
                c.swimming = k % 4 == 3; c.falling = k == 8;
                // an arm that is thrown about
                const Mat4 hand = matTranslate(Vec3(0.3f * std::sin(9 * t), 0.2f * std::cos(7 * t), 0));
                m.update(1 / fps, c, hand, hand);
                for (int i = 0; i < kFingers; ++i) for (int j = 0; j < 3; ++j) worst = std::max(worst, std::fabs(m.pose(1).flex[i][j] - was.flex[i][j]) * fps);
                was = m.pose(1);
                for (const Mat4& x : m.palette().m) for (int r = 0; r < 4; ++r) for (int q = 0; q < 4; ++q) finite = finite && std::isfinite(x.m[r][q]) && std::fabs(x.m[r][q]) < 9.0f;
            }
            jump = std::max(jump, worst); last = worst;
        }
        check(finite, "every number is a number at 15 to 240 frames a second");
        check(jump < 40.0f, "fastest finger, rad/s", jump);
        check(last > 5.0f, "and they do move", last);
    }
    {
        HandCue c; c.armed = true; c.weapon = 1; HandGoal g[2]; handGoals(c, g);
        check(g[0].holds && g[1].holds, "a gun is held with both hands");
        check(std::fabs(g[1].pose.flex[kIndex][0] - handPose(HandShape::Trigger).flex[kIndex][0]) < 1e-5f, "the right forefinger is on the trigger");
        c.weapon = 0; handGoals(c, g); check(!g[0].holds && g[1].holds, "the left lets go, the right keeps it");
        c = HandCue(); c.seated = c.wheel = true; c.armed = true; c.weapon = 1; handGoals(c, g);
        check(std::fabs(g[1].pose.flex[kMiddle][0] - handPose(HandShape::Wheel).flex[kMiddle][0]) < 1e-5f, "behind the wheel it is the wheel");
        c = HandCue(); c.fist[1] = 1; handGoals(c, g); check(g[1].pose.flex[kMiddle][1] > 1.6f && g[0].pose.flex[kMiddle][1] < 0.8f, "one fist is one fist");
    }
    std::printf(g_bad ? "\n%d FAILED\n" : "\nall ok\n", g_bad);
    return g_bad ? 1 : 0;
}
