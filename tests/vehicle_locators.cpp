// =============================================================================
//  vehicle_locators.cpp - named support points on the car, not deform bones.
//
//  A wheel plant has to sit under the tyre the chassis just solved, a door
//  handle has to be the same millimetres doorwayFor already used, and a name
//  lookup has to survive a yaw. That is the whole of this file.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_locators.cpp
//        src\vehicle\Locators.cpp src\vehicle\Chassis.cpp
//        src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        src\anim\VehicleEntry.cpp src\anim\Seated.cpp src\anim\Skeleton.cpp
//        /Fobuild\tobj\ /Fe:build\vehicle_locators.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/vehicle/Locators.h"
#include "../src/anim/VehicleEntry.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}
static float dist(const Vec3& a, const Vec3& b) { return length(a - b); }

static const char* kAlways[] = {
    "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr",
    "seat_driver", "seat_passenger",
    "door_l", "door_r", "hinge_l", "hinge_r",
    "steering_wheel", "pedal_gas", "pedal_brake",
    "hood", "trunk", "bumper_front", "bumper_rear",
    "headlight_l", "headlight_r", "taillight_l", "taillight_r",
};
static const int kAlwaysN = (int)(sizeof(kAlways) / sizeof(kAlways[0]));

static void bindEval(VehicleLocators& loc, Vehicle& car) {
    loc.bind(car.spec);
    loc.evaluate(car);
}

static void testNames() {
    std::printf("\n-- names -----------------------------------------------------\n");
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    VehicleLocators loc;
    bindEval(loc, car);

    for (int i = 0; i < kAlwaysN; ++i)
        check(loc.has(kAlways[i]), kAlways[i], (double)loc.find(kAlways[i]));

    check(!loc.has("no_such_point"), "unknown name is a miss", (double)loc.find("no_such_point"));
    check(!loc.has(nullptr), "null name is a miss", 0.0);

    Mat4 M;
    Vec3 p;
    check(loc.worldMatrix("seat_driver", M), "world matrix by name", 1.0);
    check(loc.worldPosition("seat_driver", p), "world position by name", 1.0);
    const Vec3 fromM(M.m[3][0], M.m[3][1], M.m[3][2]);
    check(dist(fromM, p) < 1.0e-5f, "matrix translation is the point", dist(fromM, p));
    check(!loc.worldMatrix("no_such_point", M), "matrix miss", 0.0);
}

static void testWheelPlants(CarKind kind) {
    std::printf("\n-- wheel plants [%s] ----------------------------------------\n", carName(kind));
    Vehicle car;
    car.init(kind);
    car.place(Vec3(2.0f, 0.0f, -1.5f), 0.35f);
    for (int i = 0; i < 80; ++i) {
        CarInput in;
        in.brake = 1.0f;
        car.update(1.0f / 120.0f, in);
    }

    VehicleLocators loc;
    bindEval(loc, car);

    static const char* wn[WheelCount] = { "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr" };
    for (int i = 0; i < WheelCount; ++i) {
        const VehicleLocator* L = loc.get(wn[i]);
        check(L != nullptr, wn[i], (double)i);
        if (!L) continue;
        const WheelState& w = car.wheel(i);
        const float toPatch = dist(L->worldPos, w.contactPoint);
        const float under = lengthXZ(L->worldPos - w.pos);
        check(toPatch < 0.03f, "plant is the contact patch", toPatch);
        check(under < car.spec.tyre.width * 0.65f, "plant sits under the tyre", under);
        check(L->worldPos.y < w.pos.y - car.tyreRadius(i) * 0.55f,
              "plant is below the hub", L->worldPos.y - w.pos.y);
    }
}

static void testDoorAndCabin() {
    std::printf("\n-- doorwayFor / cockpitFor ----------------------------------\n");
    Vehicle car;
    car.init(CarKind::HotHatch);
    car.place(Vec3(0, 0, 0), 0.0f);
    VehicleLocators loc;
    bindEval(loc, car);

    const ChassisSpec& s = car.spec;
    const Doorway dL = doorwayFor(car.position(), car.rotation(),
                                  s.cgHeight, s.groundClearance, s.bodyWidth,
                                  s.bodyLength, true);
    const Doorway dR = doorwayFor(car.position(), car.rotation(),
                                  s.cgHeight, s.groundClearance, s.bodyWidth,
                                  s.bodyLength, false);
    check(dist(loc.get("door_l")->worldPos,  dL.handleOuter) < 1.0e-4f,
          "door_l is doorwayFor handle", dist(loc.get("door_l")->worldPos, dL.handleOuter));
    check(dist(loc.get("door_r")->worldPos,  dR.handleOuter) < 1.0e-4f,
          "door_r is doorwayFor handle", dist(loc.get("door_r")->worldPos, dR.handleOuter));
    check(dist(loc.get("hinge_l")->worldPos, dL.hinge) < 1.0e-4f,
          "hinge_l is doorwayFor hinge", dist(loc.get("hinge_l")->worldPos, dL.hinge));
    check(dist(loc.get("hinge_r")->worldPos, dR.hinge) < 1.0e-4f,
          "hinge_r is doorwayFor hinge", dist(loc.get("hinge_r")->worldPos, dR.hinge));

    const Cockpit c = cockpitFor(s.cgHeight, s.groundClearance, s.bodyWidth);
    const Vec3 hip = car.position() + rotate(car.rotation(), c.hip);
    const Vec3 hub = car.position() + rotate(car.rotation(), c.wheelHub);
    const Vec3 gas = car.position() + rotate(car.rotation(), c.pedal[1]);
    const Vec3 brk = car.position() + rotate(car.rotation(), c.pedal[0]);
    check(dist(loc.get("seat_driver")->worldPos, hip) < 1.0e-4f,
          "seat_driver is cockpit hip", dist(loc.get("seat_driver")->worldPos, hip));
    check(dist(loc.get("steering_wheel")->worldPos, hub) < 1.0e-4f,
          "steering_wheel is cockpit hub", dist(loc.get("steering_wheel")->worldPos, hub));
    check(dist(loc.get("pedal_gas")->worldPos, gas) < 1.0e-4f,
          "pedal_gas is right pedal", dist(loc.get("pedal_gas")->worldPos, gas));
    check(dist(loc.get("pedal_brake")->worldPos, brk) < 1.0e-4f,
          "pedal_brake is left pedal", dist(loc.get("pedal_brake")->worldPos, brk));
}

static void testYawMovesPoints() {
    std::printf("\n-- pose ------------------------------------------------------\n");
    Vehicle a, b;
    a.init(CarKind::EV);
    b.init(CarKind::EV);
    a.place(Vec3(4.0f, 0.0f, 1.0f), 0.0f);
    b.place(Vec3(4.0f, 0.0f, 1.0f), HALF_PI);

    VehicleLocators la, lb;
    bindEval(la, a);
    bindEval(lb, b);

    const Vec3 hoodA = la.get("hood")->worldPos - a.position();
    const Vec3 hoodB = lb.get("hood")->worldPos - b.position();
    // +Z body becomes +X after +90 yaw.
    check(std::fabs(hoodA.z - hoodB.x) < 0.02f, "hood follows yaw", hoodB.x);
    check(std::fabs(hoodB.z + hoodA.z) < 0.05f || std::fabs(hoodB.z) < 0.08f,
          "hood is no longer on +Z after yaw", hoodB.z);

    const Vec3 fl = lb.get("wheel_fl")->worldPos;
    const Vec3 fr = lb.get("wheel_fr")->worldPos;
    check(lengthXZ(fl - b.wheel(WheelFL).pos) < b.spec.tyre.width,
          "yawed plant still under FL", lengthXZ(fl - b.wheel(WheelFL).pos));
    check(lengthXZ(fr - b.wheel(WheelFR).pos) < b.spec.tyre.width,
          "yawed plant still under FR", lengthXZ(fr - b.wheel(WheelFR).pos));

    check(la.get("bumper_front")->worldPos.z > la.get("bumper_rear")->worldPos.z,
          "front bumper is forward",
          la.get("bumper_front")->worldPos.z - la.get("bumper_rear")->worldPos.z);
    check(la.get("headlight_l")->worldPos.z > la.get("taillight_l")->worldPos.z,
          "headlight is forward of tail",
          la.get("headlight_l")->worldPos.z - la.get("taillight_l")->worldPos.z);
    check(la.get("door_l")->worldPos.x < la.get("door_r")->worldPos.x,
          "door_l is to the left",
          la.get("door_r")->worldPos.x - la.get("door_l")->worldPos.x);
}

static void testRearSeats() {
    std::printf("\n-- rear seats ------------------------------------------------\n");
    Vehicle sports, van, hatch;
    sports.init(CarKind::Sports);
    van.init(CarKind::Van);
    hatch.init(CarKind::Hatchback);

    VehicleLocators ls, lv, lh;
    ls.bind(sports.spec); lv.bind(van.spec); lh.bind(hatch.spec);

    check(!ls.hasRearSeats() && !ls.has("seat_rl") && !ls.has("seat_rr"),
          "sports has no second row", (double)ls.count());
    check(lv.hasRearSeats() && lv.has("seat_rl") && lv.has("seat_rr"),
          "van has rear seats", (double)lv.count());
    check(lh.hasRearSeats() && lh.has("seat_rl"),
          "hatch has rear seats", (double)lh.count());

    lv.evaluate(Vec3(0, van.spec.cgHeight, 0), Quat::identity());
    const Vec3 rl = lv.get("seat_rl")->worldPos;
    const Vec3 drv = lv.get("seat_driver")->worldPos;
    check(rl.z < drv.z - 0.30f, "rear seat is behind the driver", drv.z - rl.z);
    checkRange(rl.x, -1.2, -0.15, "rear left is on the left");
}

int main() {
    testNames();
    testWheelPlants(CarKind::Hatchback);
    testWheelPlants(CarKind::Sports);
    testDoorAndCabin();
    testYawMovesPoints();
    testRearSeats();

    std::printf("\n%s  %d failed\n", g_fail ? "FAILED" : "OK", g_fail);
    return g_fail ? 1 : 0;
}
