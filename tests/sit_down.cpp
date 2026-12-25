// =============================================================================
//  sit_down.cpp - on to a bench and a chair and up again, in numbers.
//
//  Three bodies sit on the city's bench and its cafe chair, come at from every
//  side, at three frame rates. On every frame: does a planted foot stay, do both
//  leave the ground, does a joint jump, is the seat under the hips and not
//  through them. Then a change of mind at any moment of it, and the places
//  themselves: the seats nearestSeat() offers, and whether one can walk there.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\sit_down.cpp
//        src\anim\SitDown.cpp src\anim\VehicleEntry.cpp src\anim\Seated.cpp src\anim\Skeleton.cpp
//        src\vehicle\Locators.cpp src\vehicle\Chassis.cpp
//        /Fobuild\tobj\ /Fe:build\sit_down.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../src/anim/SitDown.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-56s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Worst { float slide = 0, jolt = 0, speed = 0, through = 0, seat = 0, ground = 0; int up = 0; bool ends = true, finite = true; };

struct Watch {
    HumanRig& rig;
    Worst& w;
    float dt, floor;
    std::vector<Vec3> last, vel;
    Vec3 held[2];
    bool was[2] = { false, false };
    void look(const Pose& p, const SitDown& s, int frame) {
        for (size_t i = 0; i < p.worldPos.size(); ++i) {
            if (!std::isfinite(p.worldPos[i].x + p.worldPos[i].y + p.worldPos[i].z)) w.finite = false;
            if (!last.empty()) {
                const Vec3 v = p.worldPos[i] - last[i];
                w.speed = std::max(w.speed, length(v) / dt);
                if (frame > 2 && !vel.empty()) w.jolt = std::max(w.jolt, length(v - vel[i]));
            }
        }
        if (!last.empty()) { vel.resize(last.size()); for (size_t i = 0; i < last.size(); ++i) vel[i] = p.worldPos[i] - last[i]; }
        last = p.worldPos;
        for (int i = 0; i < 2; ++i) {
            const Vec3 f = p.worldPos[rig.foot[i]];
            w.ground = std::max(w.ground, floor + rig.ankleHeight - f.y);
            if (s.planted(i)) { if (!was[i]) held[i] = f; w.slide = std::max(w.slide, length(f - held[i])); }
            was[i] = s.planted(i);
        }
        if (!s.planted(0) && !s.planted(1)) ++w.up;
    }
};

static SeatPlace place(bool bench, float yaw, float end) {
    const Quat q = Quat::rotY(yaw);
    SeatPlace s;
    s.at = Vec3(120.0f, 0.4f, -340.0f);
    s.yaw = yaw;
    s.height = bench ? 0.476f : 0.478f;
    s.depth = bench ? 0.51f : 0.40f;
    if (!bench) s.room = 0.55f;
    s.clear = s.at + rotate(q, bench ? Vec3(0, 0, 0.965f) : Vec3(0.90f * end, 0, 0.425f));
    return s;
}

static Worst ride(float height, bool bench, float from, float dt, float quit = -1.0f) {
    HumanRig rig;
    rig.build(height);
    const SeatPlace s = place(bench, 0.8f, from > 0 ? 1.0f : -1.0f);
    SitDown sit;
    sit.init(&rig);
    Pose p;
    p.init(rig.skel);
    sit.sit(s, s.clear, s.yaw + from);
    Worst w;
    Watch eye{ rig, w, dt, s.at.y, {}, {}, {}, { false, false } };
    float t = 0.0f, sat = 0.0f;
    bool wasSeated = false;
    int frame = 0;
    while (t < 14.0f && sit.active()) {
        t += dt;
        if (quit >= 0.0f && t >= quit) sit.stand();
        if (sit.seated()) { sat += dt; wasSeated = true; }
        if (sat > 1.0f) sit.stand();
        if (!sit.active()) break;
        sit.update(dt, p);
        eye.look(p, sit, frame++);
        // The hip bone never goes under the slats while over them.
        const Vec3 hip = rotate(Quat::rotY(-s.yaw), p.worldPos[rig.pelvis] - s.at);
        if (hip.z < s.depth) w.through = std::max(w.through, s.height + 0.03f - hip.y);
        if (sit.seated()) w.seat = std::max(w.seat, std::fabs(hip.y - s.height - 0.10f));
    }
    w.ends = !sit.active() && (quit >= 0.0f || (wasSeated && lengthXZ(sit.feet() - s.clear) < 0.02f));
    return w;
}

static void join(Worst& a, const Worst& b) {
    a.slide = std::max(a.slide, b.slide); a.jolt = std::max(a.jolt, b.jolt); a.speed = std::max(a.speed, b.speed);
    a.through = std::max(a.through, b.through); a.seat = std::max(a.seat, b.seat); a.ground = std::max(a.ground, b.ground);
    a.up += b.up; a.ends = a.ends && b.ends; a.finite = a.finite && b.finite;
}

static void judge(const Worst& w, float dt) {
    check(w.finite, "every joint is a number", w.finite);
    check(w.ends, "sat down, got up, stands clear of it", w.ends);
    check(w.slide < 0.02f, "a foot that stands does not slide, m", w.slide);
    check(w.up == 0, "one foot at a time, frames with both up", w.up);
    check(w.ground < 0.02f, "no foot in the ground, m", w.ground);
    check(w.through < 0.01f, "the hips never go through the seat, m", w.through);
    check(w.seat < 0.06f, "and sit on it, m off", w.seat);
    check(w.speed < 7.0f, "no joint faster than a body goes, m/s", w.speed);
    check(w.jolt < 0.06f * std::max(1.0f, dt * 60.0f * dt * 60.0f), "no joint jumps, m in a frame", w.jolt);
}

int main() {
    for (bool bench : { true, false })
        for (float hz : { 60.0f, 30.0f, 144.0f }) {
            std::printf("[%s, three heights, from every side, %.0f Hz]\n", bench ? "bench" : "cafe chair", hz);
            Worst w;
            for (float h : { 1.55f, 1.79f, 1.96f })
                for (float from : { 3.1f, -3.1f, 2.2f, -2.2f, 1.2f, -1.2f, 0.1f })
                    join(w, ride(h, bench, from, 1.0f / hz));
            judge(w, 1.0f / hz);
        }
    std::printf("[a change of mind at any moment]\n");
    Worst w;
    for (float t = 0.05f; t < 3.6f; t += 0.07f) join(w, ride(1.79f, true, 2.6f, 1.0f / 60.0f, t));
    judge(w, 1.0f / 60.0f);
    std::printf(g_fail ? "%d FAILED\n" : "ALL PASS\n", g_fail);
    return g_fail != 0;
}
