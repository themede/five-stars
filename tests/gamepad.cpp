// =============================================================================
//  gamepad.cpp - does the pad produce the same numbers WASD already does?
//
//  A stick that crawls at rest, a diagonal that snaps to an axis, a trigger
//  that fires from noise, a look rate that ignores ADS, a rumble that never
//  ends - those are all things a screenshot cannot catch. So they are measured.
//
//  Build (separate objs - Windows is case-blind, gamepad.cpp vs Gamepad.cpp):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\gamepad.cpp
//       /Fobuild\tobj\gamepad_test.obj
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\input\Gamepad.cpp
//       /Fobuild\tobj\gamepad_mod.obj
//    link /nologo /OUT:build\gamepad.exe build\tobj\gamepad_test.obj
//       build\tobj\gamepad_mod.obj
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/input/Gamepad.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}

static GamepadRaw stick(float lx, float ly) {
    GamepadRaw r;
    r.lx = lx; r.ly = ly;
    r.connected = true;
    return r;
}

static void feed(Gamepad& p, const GamepadRaw& r) {
    p.inject(r);
    p.poll();
}

int main() {
    Gamepad pad;
    pad.reset();

    // ----------------------------------------------------------- deadzone --
    std::printf("[radial deadzone]\n");
    feed(pad, stick(0.10f, 0.10f));
    check(pad.move().mag < 1e-5f, "rest noise inside the disc is zero", pad.move().mag);

    feed(pad, stick(0.20f, 0.00f));
    check(pad.move().mag < 1e-5f, "axial rest inside the radius is zero", pad.move().mag);

    feed(pad, stick(1.00f, 0.00f));
    check(std::fabs(pad.move().x - 1.0f) < 0.02f && std::fabs(pad.move().y) < 0.02f,
          "full right tilt remaps to 1", pad.move().x);

    feed(pad, stick(0.0f, 1.0f));
    check(std::fabs(pad.move().y - 1.0f) < 0.02f, "full up tilt remaps to 1", pad.move().y);

    // A diagonal just outside the inner radius must stay a diagonal, not
    // collapse onto the nearer axis - that snap is the axial-deadzone bug.
    const float d = 0.24f + 0.08f;
    const float h = d * 0.70710678f;
    feed(pad, stick(h, h));
    check(std::fabs(pad.move().x - pad.move().y) < 0.03f,
          "diagonal just outside the disc stays diagonal",
          std::fabs(pad.move().x - pad.move().y));
    check(pad.move().mag > 0.05f && pad.move().mag < 0.30f,
          "that diagonal is a crawl, not a sprint", pad.move().mag);

    // ----------------------------------------------------------- triggers --
    std::printf("[triggers]\n");
    GamepadRaw trig;
    trig.connected = true;
    trig.lt = 0.08f;
    trig.rt = 0.08f;
    feed(pad, trig);
    check(pad.leftTrigger() < 1e-5f && pad.rightTrigger() < 1e-5f,
          "trigger noise under the threshold is zero", pad.leftTrigger());

    trig.lt = 1.0f;
    trig.rt = 0.5f;
    feed(pad, trig);
    check(std::fabs(pad.leftTrigger() - 1.0f) < 1e-4f, "full left trigger is 1", pad.leftTrigger());
    check(pad.rightTrigger() > 0.35f && pad.rightTrigger() < 0.50f,
          "half right trigger remaps above the deadzone", pad.rightTrigger());

    // ----------------------------------------------------------- buttons ---
    std::printf("[button edges]\n");
    GamepadRaw btn;
    btn.connected = true;
    feed(pad, btn);
    btn.buttons = (unsigned)PadButton::A;
    feed(pad, btn);
    check(pad.pressed(PadButton::A) && pad.down(PadButton::A),
          "A pressed on the rising edge", pad.pressed(PadButton::A) ? 1.0 : 0.0);
    feed(pad, btn);
    check(!pad.pressed(PadButton::A) && pad.down(PadButton::A),
          "held A is down, not a second press", pad.pressed(PadButton::A) ? 1.0 : 0.0);
    btn.buttons = 0;
    feed(pad, btn);
    check(pad.released(PadButton::A) && !pad.down(PadButton::A),
          "A released on the falling edge", pad.released(PadButton::A) ? 1.0 : 0.0);

    // ----------------------------------------------------------- look ------
    std::printf("[look rates]\n");
    GamepadRaw look;
    look.connected = true;
    look.rx = 1.0f;
    feed(pad, look);
    float yaw = 0, pitch = 0;
    pad.lookRates(yaw, pitch, false);
    check(yaw > 2.0f, "full right stick is a fast yaw", yaw);
    look.rx = 0.0f;
    look.ry = 1.0f;
    feed(pad, look);
    pad.lookRates(yaw, pitch, false);
    check(pitch < -1.0f, "stick up looks up (negative pitch)", pitch);
    look.rx = 1.0f;
    look.ry = 0.0f;
    feed(pad, look);
    pad.lookRates(yaw, pitch, false);
    float yawAds = 0, pitchAds = 0;
    pad.lookRates(yawAds, pitchAds, true);
    check(yawAds < yaw * 0.5f, "ADS scales the look rate down", yawAds);

    // Expo: a small deflection on look is quieter than the same fraction of
    // the move stick, which stays linear. Same raw 0.5 on both sticks.
    GamepadRaw mid;
    mid.connected = true;
    mid.lx = 0.55f;
    mid.rx = 0.55f;
    feed(pad, mid);
    check(pad.look().mag + 0.02f < pad.move().mag,
          "look expo tames the centre more than move",
          pad.look().mag);

    // ----------------------------------------------------------- move xz ---
    std::printf("[camera-relative move]\n");
    GamepadRaw walk;
    walk.connected = true;
    walk.ly = 1.0f;
    feed(pad, walk);
    const Vec3 camF(0, 0, 1), camR(1, 0, 0);
    Vec3 m = pad.moveWorld(camF, camR);
    check(std::fabs(m.z - 1.0f) < 0.02f && std::fabs(m.x) < 0.02f,
          "stick up walks +Z when the camera faces +Z", m.z);

    // Camera yawed 90 deg: stick up must follow the camera, not world +Z.
    const Vec3 camF2(1, 0, 0), camR2(0, 0, -1);
    m = pad.moveWorld(camF2, camR2);
    check(std::fabs(m.x - 1.0f) < 0.02f && std::fabs(m.z) < 0.02f,
          "stick up follows a camera facing +X", m.x);

    walk.ly = 1.0f;
    feed(pad, walk);
    m = pad.moveWorld(camF, camR, true, false, false, false);
    check(lengthXZ(m) <= 1.001f, "stick + W cannot exceed unit length", lengthXZ(m));

    // ----------------------------------------------------------- gait ------
    std::printf("[gait]\n");
    GamepadRaw g;
    g.connected = true;
    g.ly = 0.30f;                   // inside walkMag after deadzone
    feed(pad, g);
    check(pad.gait() == 0, "short stick is a walk", (double)pad.gait());

    g.ly = 0.75f;
    feed(pad, g);
    check(pad.gait() == 1, "mid stick is a run", (double)pad.gait());

    g.ly = 1.0f;
    g.buttons = (unsigned)PadButton::RShoulder;
    feed(pad, g);
    check(pad.gait() == 2, "RB forces a sprint", (double)pad.gait());

    g.buttons = (unsigned)PadButton::LShoulder;
    feed(pad, g);
    check(pad.gait() == 0, "LB forces a walk even at full tilt", (double)pad.gait());

    // ----------------------------------------------------------- drive -----
    std::printf("[drive mapping]\n");
    GamepadRaw car;
    car.connected = true;
    car.rt = 1.0f;
    car.lt = 0.8f;
    car.lx = -1.0f;
    car.buttons = (unsigned)PadButton::A;
    feed(pad, car);
    const PadDrive drv = pad.asDrive();
    check(drv.throttle > 0.98f, "RT is throttle", drv.throttle);
    check(drv.brake > 0.70f, "LT is brake", drv.brake);
    check(drv.steer < -0.98f, "left stick is steering", drv.steer);
    check(drv.handbrake > 0.5f, "A is the handbrake", drv.handbrake);

    // ----------------------------------------------------------- rumble ----
    std::printf("[rumble]\n");
    pad.reset();
    pad.inject(stick(0, 0));
    pad.poll();
    pad.pulse(0.80f, 0.20f, 0.40f);
    check(pad.rumbleLo() > 0.79f && pad.rumbleHi() > 0.19f,
          "pulse sets both motors", pad.rumbleLo());
    pad.pulse(0.30f, 0.90f, 0.10f);
    check(pad.rumbleLo() > 0.79f, "a quieter crash does not duck the loud one", pad.rumbleLo());
    check(pad.rumbleHi() > 0.89f, "a louder shot raises the light motor", pad.rumbleHi());
    for (int i = 0; i < 90; ++i) pad.update(1.0f / 60.0f);
    check(pad.rumbleLo() < 0.02f && pad.rumbleHi() < 0.02f,
          "rumble decays to silence", pad.rumbleLo());

    // ----------------------------------------------------------- unplug ----
    std::printf("[disconnect]\n");
    GamepadRaw live = stick(1.0f, 0.0f);
    live.rt = 1.0f;
    live.buttons = (unsigned)PadButton::A;
    feed(pad, live);
    GamepadRaw dead;
    dead.connected = false;
    feed(pad, dead);
    check(pad.move().mag < 1e-5f && pad.rightTrigger() < 1e-5f && !pad.down(PadButton::A),
          "unplug zeros sticks, triggers and buttons", pad.move().mag);

    if (g_fail) {
        std::printf("\n%d check(s) failed\n", g_fail);
        return 1;
    }
    std::printf("\nall checks passed\n");
    return 0;
}
