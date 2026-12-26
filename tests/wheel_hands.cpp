// =============================================================================
//  wheel_hands.cpp - do the driver's hands work the wheel, or slide over it?
//
//  The rim is turned the way a player turns it - by keys through a real car, slowly,
//  to the stops, back and forth, at random - and on every frame of it is asked:
//
//    is somebody holding the rim, always
//    does a hand that holds go exactly where the rim goes
//    is the palm where it should be, or did the arm run out
//    did a hand jump
//    do both come back to a quarter to three
//  and, before all that, does the rim turn the way the car does.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\wheel_hands.cpp src\anim\Seated.cpp
//        src\anim\Skeleton.cpp src\vehicle\Chassis.cpp src\vehicle\VehicleDef.cpp
//        src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp src\vehicle\Locators.cpp
//        /Fobuild\tobj\ /Fe:build\wheel_hands.exe
//    wheel_hands talk     prints every hold of a slow turn
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include "../src/anim/Seated.h"
#include "../src/game/DriveInput.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) ++g_fail;
    std::printf("  %s %-62s %.4f\n", ok ? "ok  " : "FAIL", what, got);
}

static const float kRim = 2.6f;           // CarPlay's kRimLock

static SeatRig seatOf(const ChassisSpec& c, float radius) {
    const Cockpit k = cockpitFor(c.cgHeight, c.cabinClearance(), c.bodyWidth, true, c.cabForward);
    SeatRig s;
    s.hip = k.hip; s.wheelHub = k.wheelHub; s.wheelRot = k.wheelRot;
    s.wheelRadius = radius > 0.0f ? radius : k.wheelRadius;
    s.pedal[0] = k.pedal[0]; s.pedal[1] = k.pedal[1];
    s.grip = true; s.elbows = true;
    return s;
}

// The palm of a hand that has fingers: where WeaponHold and Seated put a grip.
static Vec3 palmOf(const HumanRig& rig, const Pose& p, int i) {
    const Quat q = p.worldRot[rig.hand[i]];
    const float out = i ? 1.0f : -1.0f;
    return p.worldPos[rig.hand[i]] - rotate(q, Vec3(out * 0.036f, 0.083f, 0)) * rig.handScale;
}

struct Worst {
    float bothOff = 0, slip = 0, miss = 0, jump = 0, homeOff = 0, wrist = 0, straight = 0, crossed = -9;
    float wristAt = 0, wristRest = 0;
    int   holds = 0;
    void add(const Worst& o) {
        bothOff = std::max(bothOff, o.bothOff); slip = std::max(slip, o.slip); miss = std::max(miss, o.miss);
        if (o.wrist > wrist) wristAt = o.wristAt;
        wristRest = std::max(wristRest, o.wristRest);
        jump = std::max(jump, o.jump); homeOff = std::max(homeOff, o.homeOff); wrist = std::max(wrist, o.wrist);
        straight = std::max(straight, o.straight); crossed = std::max(crossed, o.crossed); holds += o.holds;
    }
};

// Turns the rim by `rim(t)` for `seconds`, then holds it straight for two more.
static Worst turn(const SeatRig& seat, float height, float fps, float seconds, const std::function<float(float)>& rim, bool talk = false) {
    HumanRig rig; rig.build(height);
    SeatedPose sp; sp.init(&rig);
    Pose p; p.init(rig.skel);
    SeatRig s = seat;
    Worst w;
    const float dt = 1.0f / fps;
    for (int i = 0; i < 30; ++i) sp.update(s, dt, p);
    Vec3 was[2] = { palmOf(rig, p, 0), palmOf(rig, p, 1) };
    float before = 0.0f, at[2] = { sp.hands().angle(0), sp.hands().angle(1) }, end = rim(seconds);
    bool away[2] = { false, false };
    float slid[2] = { 0, 0 }, held[2] = { 0, 0 };
    for (float t = dt; t < seconds + 2.0f; t += dt) {
        // Past the end the rim is let back to the middle, half a turn a second.
        s.steerAngle = t < seconds ? rim(t) : moveTowards(end, 0.0f, 3.0f * (t - seconds));
        s.steerNorm = s.steerAngle / kRim;
        sp.update(s, dt, p);
        const WheelHands& h = sp.hands();
        const float moved = s.steerAngle - before; before = s.steerAngle;
        if (h.away(0) && h.away(1)) w.bothOff += dt;
        for (int i = 0; i < 2; ++i) {
            const Vec3 palm = palmOf(rig, p, i);
            w.miss = std::max(w.miss, length(palm - sp.gripPoint(s, i == 0)));
            // Over what the rim itself did in that time: a hand in the air is quick, not endless.
            w.jump = std::max(w.jump, (length(palm - was[i]) - std::fabs(moved) * s.wheelRadius) / dt);
            was[i] = palm;
            if (h.away(i) && !away[i]) { ++w.holds; if (talk) std::printf("    %.2f s  rim %5.2f  %s lets go at %5.2f\n", t, s.steerAngle, i ? "right" : "left ", h.angle(i)); }
            if (!h.away(i) && !away[i]) { slid[i] += std::fabs(h.angle(i) - at[i] - moved); held[i] += std::fabs(moved); }
            if (!h.away(i) && away[i] && talk) std::printf("    %.2f s  rim %5.2f  %s holds at    %5.2f\n", t, s.steerAngle, i ? "right" : "left ", h.angle(i));
            away[i] = h.away(i); at[i] = h.angle(i);
            const Vec3 sh = p.worldPos[rig.upperarm[i]], el = p.worldPos[rig.lowerarm[i]], wr = p.worldPos[rig.hand[i]];
            w.straight = std::max(w.straight, length(wr - sh) / (length(el - sh) + length(wr - el)));
            const Vec3 fingers = rotate(p.worldRot[rig.hand[i]], Vec3(0, -1, 0));
            const float bend = std::acos(clampf(dot(fingers, normalize(wr - el)), -1.0f, 1.0f));
            if (bend > w.wrist) { w.wrist = bend; w.wristAt = std::fabs(h.angle(i)); }
            if (t < 2 * dt) w.wristRest = std::max(w.wristRest, bend);
        }
        w.crossed = std::max(w.crossed, h.angle(0) - h.angle(1));
    }
    for (int i = 0; i < 2; ++i) {
        w.homeOff = std::max(w.homeOff, std::fabs(std::fabs(sp.hands().angle(i)) - WheelHands::kHome));
        if (held[i] > 0.2f) w.slip = std::max(w.slip, slid[i] / held[i]);
    }
    return w;
}

int main(int argc, char** argv) {
    const bool talk = argc > 1 && !std::strcmp(argv[1], "talk");

    std::printf("[the rim turns the way the car does]\n");
    {
        Vehicle car; car.init(CarKind::Sports);
        PlayerDrive hands;
        DriveKeys k; k.ahead = true;
        for (int i = 0; i < 240; ++i) {
            k.right = i > 120;
            CarInput in = hands.update(1.0f / 60.0f, k, DriveSticks(), DriveSense::of(car));
            autoGear(car, in);
            car.update(1.0f / 60.0f, in);
        }
        const float right = rotate(car.rotation(), Vec3(0, 0, 1)).x;
        const SeatRig s = seatOf(car.spec, 0.0f);
        const float rim = car.steerAngle() / car.spec.steerMax * kRim;
        const Vec3 top = rotate(s.wheelRot * SeatedPose::rimTurn(rim), Vec3(0, 1, 0));
        check(right > 0.05f, "the key to the right turns the nose to the right", right);
        check(top.x > 0.05f, "and the top of the rim goes to the right", top.x);
        HumanRig rig; rig.build(1.78f);
        SeatedPose sp; sp.init(&rig); Pose p; p.init(rig.skel);
        SeatRig t = s;
        sp.update(t, 1.0f / 60.0f, p);
        const float l0 = sp.gripPoint(t, true).y, r0 = sp.gripPoint(t, false).y;
        for (int i = 1; i <= 20; ++i) { t.steerAngle = 0.4f * (float)i / 20.0f; sp.update(t, 1.0f / 60.0f, p); }
        check(sp.gripPoint(t, true).y > l0 + 0.02f && sp.gripPoint(t, false).y < r0 - 0.02f, "the left hand goes up with it and the right one down", sp.gripPoint(t, true).y - l0);
    }

    // The share a hand may slip is what the shortest arms (1.62 m) do at the top of the rim.
    struct Way { const char* name; float seconds; std::function<float(float)> rim; float slip; int least; };
    const auto ramp = [](float t, float rate) { return clampf(rate * t, -kRim, kRim); };
    uint32_t seed = 12345u;
    float knots[64]; for (float& v : knots) { seed = seed * 1664525u + 1013904223u; v = ((float)(seed >> 8) / 16777216.0f * 2.0f - 1.0f) * kRim; }
    const Way ways[] = {
        { "a bend, a third of the lock", 3.0f, [](float t) { return 0.85f * std::sin(PI * saturate(t / 3.0f)); }, 0.05f, 0 },
        { "slowly to the stop and back", 6.0f, [&](float t) { return t < 3.0f ? ramp(t, 1.5f) : kRim - ramp(t - 3.0f, 1.5f); }, 0.07f, 4 },
        { "to the left at a walk's hurry", 4.0f, [&](float t) { return t < 2.0f ? ramp(t, -3.5f) : -kRim - ramp(t - 2.0f, -2.5f); }, 0.18f, 4 },
        { "a key: all of it in a quarter of a second", 3.0f, [&](float t) { return t < 1.5f ? ramp(t, 11.0f) : kRim - ramp(t - 1.5f, 11.0f); }, 1.0f, 1 },
        { "stop to stop, three times", 6.0f, [](float t) { return kRim * std::sin(TWO_PI * t / 2.0f); }, 1.0f, 6 },
        { "at random", 16.0f, [&](float t) { const float u = t / 0.5f; const int i = (int)u; return lerpf(knots[i & 63], knots[(i + 1) & 63], smoothstep01(u - (float)i)); }, 1.0f, 8 },
    };
    ChassisSpec sports = carChassis(CarKind::Sports);
    for (const Way& y : ways) {
        std::printf("[%s]\n", y.name);
        Worst w; int fewest = 1000;
        for (const float fps : { 15.0f, 30.0f, 60.0f, 144.0f }) for (const float h : { 1.62f, 1.78f, 1.92f }) {
            const Worst o = turn(seatOf(sports, 0.0f), h, fps, y.seconds, y.rim, talk && fps == 60.0f && h == 1.78f);
            if (talk && o.slip > y.slip) std::printf("    %.0f fps, %.2f m: slid %.3f\n", fps, h, o.slip);
            fewest = std::min(fewest, o.holds);
            w.add(o);
        }
        check(w.bothOff <= 0.0f, "somebody holds the rim, seconds nobody did", w.bothOff);
        check(w.slip <= y.slip, "a hand that holds goes with the rim, share slid", w.slip);
        check(fewest >= y.least, "and lets go and takes it again, times at least", fewest);
        check(w.miss < 0.004f, "the palm is on its place, m off", w.miss);
        check(w.jump < 4.5f, "no hand flies, m/s over the rim's own", w.jump);
        check(w.homeOff < 0.35f, "both end near a quarter to three, rad off", w.homeOff);
        check(w.crossed < 0.0f, "the arms do not cross", w.crossed);
        check(w.wrist < 1.25f, "a wrist bends as far as a wrist does, rad", w.wrist);
        std::printf("       (most of it at %.2f from the top; %.2f at rest)\n", w.wristAt, w.wristRest);
        check(w.straight < 0.985f, "no arm is locked straight", w.straight);
    }

    std::printf("[every car, its own seat and rim, by the keys]\n");
    Worst all; int bad = 0;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        Vehicle car; car.init((CarKind)k);
        // A slalom from a standstill, as the player would do it.
        std::vector<float> rim;
        PlayerDrive hands;
        for (int i = 0; i < 60 * 9; ++i) {
            const float t = (float)i / 60.0f;
            DriveKeys key; key.ahead = std::fabs(car.speed()) < 11.0f;
            key.right = std::fmod(t, 3.0f) < 1.1f; key.left = !key.right && std::fmod(t, 3.0f) > 1.5f && std::fmod(t, 3.0f) < 2.6f;
            CarInput in = hands.update(1.0f / 60.0f, key, DriveSticks(), DriveSense::of(car));
            autoGear(car, in);
            car.update(1.0f / 60.0f, in);
            rim.push_back(car.steerAngle() / std::max(car.spec.steerMax, 0.01f) * kRim);
        }
        const Worst o = turn(seatOf(car.spec, 0.0f), 1.78f, 60.0f, 8.9f, [&](float t) { return rim[std::min((size_t)(t * 60.0f), rim.size() - 1)]; });
        if (o.bothOff > 0 || o.miss > 0.004f || o.jump > 4.5f || o.straight > 0.985f || o.wrist > 1.25f || o.crossed >= 0.0f || o.homeOff > 0.35f) {
            ++bad; std::printf("    car %d: off %.2f miss %.4f jump %.2f straight %.3f wrist %.2f crossed %.2f home %.2f\n", k, o.bothOff, o.miss, o.jump, o.straight, o.wrist, o.crossed, o.homeOff);
        }
        all.add(o);
    }
    check(bad == 0, "cars whose driver does it wrong", bad);
    check(all.holds > 40, "and they do work: new holds taken, all cars", all.holds);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
