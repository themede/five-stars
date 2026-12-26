// =============================================================================
//  drive_camera.cpp - the lens and the driver's head go the way a body goes.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\drive_camera.cpp src\game\DriveCamera.cpp
//        src\vehicle\Chassis.cpp src\vehicle\VehicleDef.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /I src /Fobuild\tobj\ /Fe:build\drive_camera.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include "../src/game/DriveCamera.h"
#include "../src/game/DriveInput.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-58s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static float g_kerb = 1.0e9f;
static float road(void*, float, float z) { return z > g_kerb ? 0.13f : 0.0f; }

struct Ride {
    Vehicle car;
    PlayerDrive hands;
    DriveCamera cam;
    float dt;
    explicit Ride(float step) : dt(step) {
        g_kerb = 1.0e9f;
        car.init(CarKind::Hatchback);
        car.setGroundHeightFn(&road, nullptr);
        car.place(Vec3(), 0.0f);
    }
    void go(const DriveKeys& k, float seconds) {
        for (float t = 0.0f; t < seconds; t += dt) {
            CarInput in = hands.update(dt, k, DriveSticks(), DriveSense::of(car));
            autoGear(car, in);
            car.update(dt, in);
            cam.update(dt, car);
        }
    }
    CharacterState seen() const {
        CharacterState cs;
        cs.yaw = quatYawOf(car.rotation());
        return cam.follow(cs);
    }
};

int main() {
    DriveKeys gas, brake, right, left, none;
    gas.ahead = brake.back = right.right = right.ahead = left.left = left.ahead = true;
    for (float fps : { 15.0f, 30.0f, 60.0f, 144.0f }) {
        std::printf("at %.0f frames a second\n", fps);
        Ride r(1.0f / fps);
        r.go(none, 0.6f);
        check(std::fabs(r.cam.head().by.z) < 0.004f && std::fabs(r.cam.chase().roll) < 0.002f && r.cam.rumbleLow() < 0.05f, "standing, nothing moves", r.cam.head().by.z);
        r.go(gas, 1.5f);
        check(r.cam.head().by.z < -0.012f && r.seen().pos.z < -0.10f, "gas: the head goes back and the car runs ahead, m", r.seen().pos.z);
        r.go(gas, 6.0f);
        r.go(brake, 0.7f);
        check(r.cam.head().by.z > 0.03f && r.seen().pos.z > 0.20f, "brake: forward, both, m", r.seen().pos.z);

        Ride a(1.0f / fps), b(1.0f / fps);
        a.go(gas, 6.0f); b.go(gas, 6.0f);
        a.go(right, 1.0f); b.go(left, 1.0f);
        const float ya = wrapPi(a.seen().yaw - quatYawOf(a.car.rotation())), yb = wrapPi(b.seen().yaw - quatYawOf(b.car.rotation()));
        check(ya > 0.10f && a.cam.head().yaw > 0.05f && a.cam.head().by.x < -0.015f && a.cam.chase().roll > 0.008f, "right: looks into it, is pushed out of it, rad", ya);
        check(std::fabs(ya + yb) < 0.02f, "and left is the same in a mirror", ya + yb);

        Ride k(1.0f / fps);
        k.go(gas, 4.0f);
        g_kerb = k.car.position().z + 3.0f;
        float knock = 0.0f, low = 0.0f;
        for (float t = 0.0f; t < 1.0f; t += k.dt) { k.go(none, 0.5f * k.dt); knock = std::max(knock, std::fabs(k.cam.chase().by.y)); low = std::max(low, k.cam.rumbleLow()); }
        check(knock > 0.012f && knock < 0.12f, "a kerb knocks the lens, m", knock);
        check(low > 0.25f, "and the hands", low);
        k.go(none, 2.0f);
        check(std::fabs(k.cam.chase().by.y) < 0.006f, "and is over in two seconds", k.cam.chase().by.y);
    }
    // Taken out of the car and put on the other side of town.
    Ride r(1.0f / 60.0f);
    r.go(gas, 4.0f);
    r.car.place(Vec3(900.0f, 0.0f, -400.0f), 2.0f);
    r.go(none, 0.1f);
    check(std::isfinite(r.cam.chase().by.y) && std::fabs(r.cam.head().by.z) < 0.09f, "a car that is put somewhere else does not throw it", r.cam.head().by.z);
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
