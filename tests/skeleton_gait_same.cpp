// =============================================================================
//  skeleton_gait_same.cpp - is the adult of build(float) still the same adult?
//
//  The movement code is being taught that a leg, an arm and a trunk are three
//  different lengths. A rig made by HumanRig::build(float) has them all at one
//  ratio, so for that rig nothing may change: not by a millimetre, by a bit.
//  This walks one through everything the four modules do and hashes every
//  joint of every frame. The numbers below were taken on 23 December 2026
//  from the sources as they were before the first edit. The rows "in a car" and
//  "in water" were taken again on 24 December from those same old sources with
//  the exact spring step of core/Math.h, which replaced the explicit one. The
//  four rows on foot were taken once more that day: the old gait was removed
//  and the adult of build(float) walks and runs like everybody else. Once more
//  when he learned to run and to take a corner (docs/skeleton/motion.md, "The run"),
//  and again when his legs stopped tangling left and right ("Left and right").
//  The two "armed" rows only: the gun came out of the chest (docs/movement/arms.md).
//  Those two rows once more when that work met the legs of "Left and right": each
//  had been taken without the other.
//  All four rows on foot on 25 December: the walk is swung from the joints now
//  (docs/skeleton/motion.md, "The walk").
//
//  `--print` writes the table instead of checking it. Only do that for a change
//  of the movement that is meant, or the check checks nothing.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\skeleton_gait_same.cpp
//        src\anim\Locomotion.cpp src\anim\Seated.cpp src\anim\Swim.cpp
//        src\anim\WeaponHold.cpp src\anim\Skeleton.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\skeleton_gait_same.exe
// =============================================================================
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include "../src/anim/Locomotion.h"
#include "../src/anim/Seated.h"
#include "../src/anim/Swim.h"
#include "../src/anim/WeaponHold.h"
#include "../src/game/Physique.h"

using namespace pm;

struct Hash {
    uint64_t h = 1469598103934665603ull;
    void add(float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        for (int i = 0; i < 4; ++i) { h ^= (u >> (8 * i)) & 0xFFu; h *= 1099511628211ull; }
    }
    void add(const Vec3& v) { add(v.x); add(v.y); add(v.z); }
    void add(const Quat& q) { add(q.x); add(q.y); add(q.z); add(q.w); }
    // The deform joints only: another session may append sockets.
    void add(const Pose& p) {
        for (int b = 0; b < kHumanSkinBoneCount; ++b) { add(p.worldPos[b]); add(p.worldRot[b]); }
    }
};

static float bumpy(void*, float x, float z) {
    return 0.05f * std::sin(x * 0.9f) + 0.06f * std::sin(z * 0.6f) + (z > 14.0f ? 0.16f : 0.0f);
}

// 20 seconds on foot: stand, walk, jog, sprint, cut, reverse, stop, crouch,
// crouch walk, rise, strafe under aim, limp, tired, a hard landing.
static uint64_t onFoot(float height, int hz, bool rough, bool armed) {
    Physique shape;
    shape.height = height;
    shape.mass = 23.0f * height * height;
    Character body;
    body.init(Vec3(0.3f, 0.0f, -0.2f), 0.1f);
    body.applyPhysique(shape);
    HumanRig rig;
    rig.build(height);
    Locomotion loco;
    loco.init(&rig);
    if (rough) { loco.setHeightQuery(&bumpy, nullptr); loco.setSurface(Surface::Sand); }
    loco.reset(body.state());
    WeaponHold hold;
    hold.init(&rig);
    Pose pose;
    pose.init(rig.skel);

    Hash h;
    const float dt = 1.0f / (float)hz;
    for (int i = 0; i < 20 * hz; ++i) {
        const float t = i * dt;
        Vec3 dir;
        int gait = 0;
        if (t >= 2 && t < 5)    dir = Vec3(0, 0, 1);
        if (t >= 5 && t < 7)  { dir = Vec3(0, 0, 1); gait = 1; }
        if (t >= 7 && t < 9)  { dir = Vec3(0, 0, 1); gait = 2; }
        if (t >= 9 && t < 10) { dir = Vec3(1, 0, 0); gait = 2; }
        if (t >= 10 && t < 11.2f) { dir = Vec3(0, 0, -1); gait = 1; }
        if (t >= 12.5f && t < 14.0f) dir = normalize(Vec3(1, 0, 1));
        if (t >= 15.0f && t < 16.5f) dir = Vec3(-1, 0, 0);
        if (t >= 17.0f && t < 19.0f) { dir = normalize(Vec3(std::sin(t), 0, std::cos(t))); gait = 1; }
        body.setCrouch(t >= 11.8f && t < 14.4f);
        const bool aim = t >= 15.0f && t < 16.8f;
        body.setAimLock(aim, 0.4f);
        loco.setAim(aim && !armed, normalize(Vec3(0.4f, 0.15f, 1.0f)));
        loco.setLimp(t >= 17.0f && t < 18.0f ? 0.7f : 0.0f, 1);
        loco.setBurden(t > 16 ? 0.5f : 0.0f, t > 17 ? -0.6f : 0.0f, t > 18 ? 0.8f : 0.0f, armed ? 1.0f : 0.0f);
        if (t >= 3 && t < 3.5f) loco.setLook(Vec3(1, 0.2f, 0.4f)); else loco.setLook(Vec3());
        if (i == (int)(16.9f * hz)) loco.absorbLand(0.7f);
        if (rough) {
            const Vec3 p = body.state().pos;
            body.setGroundHeight(bumpy(nullptr, p.x, p.z));
        }
        body.update(dir, gait, dt);
        if (rough) loco.setGroundY(body.state().pos.y);
        loco.update(body.state(), dt, pose);
        h.add(pose);
        h.add(loco.gripPos());
        h.add(loco.stride()); h.add(loco.cadence()); h.add(loco.duty()); h.add(loco.contactTravel());
        for (int s = 0; s < 2; ++s) { h.add(loco.legDebug(s).ankleTarget); h.add(loco.legDebug(s).contact); }
        if (armed) {
            WeaponHoldInput in;
            in.armed = true;
            in.hands = t < 17.5f;
            in.slung = t >= 18.5f;
            in.aim = aim ? 1.0f : 0.0f;
            in.aimDir = normalize(Vec3(0.4f, 0.15f, 1.0f));
            in.sprint = gait == 2 ? 1.0f : 0.0f;
            WeaponGrip grip;
            grip.longGun = t < 16.0f;
            hold.update(dt, in, grip, pose);
            h.add(pose);
            h.add(hold.gripPos()); h.add(hold.gripRot()); h.add(hold.leftSlide());
        }
    }
    return h.h;
}

static uint64_t inCar(float height, int hz) {
    HumanRig rig;
    rig.build(height);
    SeatedPose sp;
    sp.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    Hash h;
    const float dt = 1.0f / (float)hz;
    for (int car = 0; car < 2; ++car) {
        const float cg = car ? 0.75f : 0.44f;
        const Cockpit c = cockpitFor(cg, car ? 0.20f : 0.12f, car ? 2.0f : 1.9f, car == 0);
        for (int i = 0; i < 6 * hz; ++i) {
            const float t = i * dt;
            SeatRig s;
            s.bodyRot = Quat::rotY(0.3f * t) * Quat::rotX(0.04f * std::sin(t)) * Quat::rotZ(0.03f * std::cos(t));
            const Vec3 at(t, cg, 2.0f * t);
            auto W = [&](const Vec3& l) { return at + rotate(s.bodyRot, l); };
            s.hip = W(c.hip); s.wheelHub = W(c.wheelHub);
            s.wheelRot = s.bodyRot * c.wheelRot; s.wheelRadius = c.wheelRadius;
            s.pedal[0] = W(c.pedal[0]); s.pedal[1] = W(c.pedal[1]);
            s.steerAngle = 2.0f * std::sin(t * 1.3f); s.steerNorm = 0.7f * std::sin(t * 1.3f);
            s.throttle = saturate(std::sin(t)); s.brake = saturate(-std::sin(t));
            s.accel = Vec3(5.0f * std::sin(t * 1.1f), 0.0f, 6.0f * std::cos(t * 0.9f));
            sp.update(s, dt, pose);
            h.add(pose);
        }
    }
    return h.h;
}

static uint64_t inWater(float height, int hz) {
    HumanRig rig;
    rig.build(height);
    SwimPose sw;
    sw.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    Hash h;
    const float dt = 1.0f / (float)hz;
    for (int i = 0; i < 12 * hz; ++i) {
        const float t = i * dt;
        SwimState s;
        s.phase = SwimPhase::Surface;
        s.centre = Vec3(0.2f * t, -0.3f + 0.05f * std::sin(t), t);
        s.yaw = 0.2f * t;
        s.prone = smoothstep01((t - 3.0f) * 0.7f) * (1.0f - smoothstep01(t - 10.5f));
        s.glide = smoothstep01(t - 7.0f) * (1.0f - smoothstep01(t - 8.5f));
        s.pitch = -0.5f * s.glide;
        s.roll = 0.3f * std::sin(t * 5.0f) * s.prone;
        s.stroke = wrap01(t * 0.8f);
        s.effort = saturate(0.3f + 0.1f * t);
        s.breath = saturate(1.0f - 0.05f * t);
        s.underwater = t > 7.0f && t < 9.0f;
        s.centreHeight = 0.55f * height;
        sw.update(s, dt, pose);
        h.add(pose);
        h.add(sw.handPoint(0)); h.add(sw.handPoint(1));
    }
    return h.h;
}

static const float kH[4] = { 1.55f, 1.79f, 1.82f, 1.96f };
static const int kHz[3] = { 30, 60, 144 };
static const char* kWhat[6] = { "on foot", "rough ground", "armed", "armed, rough", "in a car", "in water" };

static uint64_t run(int what, float height, int hz) {
    switch (what) {
    case 0: return onFoot(height, hz, false, false);
    case 1: return onFoot(height, hz, true, false);
    case 2: return onFoot(height, hz, false, true);
    case 3: return onFoot(height, hz, true, true);
    case 4: return inCar(height, hz);
    default: return inWater(height, hz);
    }
}

// [what][height][hz]
static const uint64_t kWas[6][4][3] = {
#include "skeleton_gait_same.inl"
};

int main(int argc, char** argv) {
    const bool print = argc > 1 && std::strcmp(argv[1], "--print") == 0;
    int bad = 0;
    for (int w = 0; w < 6; ++w) {
        if (print) std::printf("{ // %s\n", kWhat[w]);
        for (int i = 0; i < 4; ++i) {
            if (print) std::printf("  {");
            for (int j = 0; j < 3; ++j) {
                const uint64_t v = run(w, kH[i], kHz[j]);
                if (print) { std::printf(" 0x%016llxull,", (unsigned long long)v); continue; }
                const bool ok = v == kWas[w][i][j];
                if (!ok) {
                    ++bad;
                    std::printf("  FAIL  %-14s %.2f m %3d Hz: the adult moved\n", kWhat[w], kH[i], kHz[j]);
                }
            }
            if (print) std::printf(" },\n");
        }
        if (print) std::printf("},\n");
        else std::printf("  %-14s checked\n", kWhat[w]);
    }
    if (print) return 0;
    std::printf("%s (%d of 72 differ)\n", bad ? "FAILED" : "all good, bit for bit", bad);
    return bad ? 1 : 0;
}
