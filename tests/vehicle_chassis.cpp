// =============================================================================
//  vehicle_chassis.cpp - does the car behave like a car?
//
//  The powertrain already had TestCar for its longitudinal behaviour. What can
//  only be checked once there is a chassis is everything that needs four
//  contact patches and a body between them: does it sit at the right height,
//  does the weight move under braking, does it corner, does it stop, does the
//  handbrake break the rear away, does a slope pull it downhill, and does
//  none of it depend on the frame rate.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_chassis.cpp
//        src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /Fobuild\tobj\ /Fe:build\vehicle_chassis.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/vehicle/Chassis.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-46s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-46s %.3f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// A driver that only knows how to keep the engine in its band. Automatic boxes
// shift themselves; a manual needs someone to pull the lever.
static void autoShift(Vehicle& car, CarInput& in) {
    // Even an automatic has to be put in D by somebody.
    if (car.pt().gear() == 0) { in.gearRequest = 1; return; }
    if (car.pt().spec().gearbox.automatic) return;
    const float rpm = car.out().engineRpm;
    if (rpm > 6300.0f && car.pt().gear() < car.pt().gearCount()) in.shiftUp = true;
    else if (rpm < 1250.0f && car.pt().gear() > 1)               in.shiftDown = true;
}

struct Run {
    float time = 0.0f;
    float distance = 0.0f;
    float peakSkid = 0.0f;
    bool  sane = true;
};

// Drives `car` for `seconds`, calling `drive` every frame to fill the input.
template <class Fn>
static Run drive(Vehicle& car, float seconds, float dt, Fn fn) {
    Run r;
    Vec3 start = car.position();
    const int steps = (int)(seconds / dt);
    for (int i = 0; i < steps; ++i) {
        CarInput in;
        fn(car, in, r.time);
        car.update(dt, in);
        r.time += dt;
        r.peakSkid = std::max(r.peakSkid, car.skid());
        if (!finite3(car.position()) || !finite3(car.velocity()) ||
            car.position().y < -5.0f || car.position().y > 20.0f)
            { r.sane = false; break; }
    }
    r.distance = lengthXZ(car.position() - start);
    return r;
}

// ---------------------------------------------------------------------------
static void testRest(CarKind kind) {
    Vehicle car;
    car.init(kind);
    car.place(Vec3(0, 0, 0), 0.0f);

    drive(car, 3.0f, 1.0f / 120.0f, [](Vehicle&, CarInput& in, float) {
        in.brake = 1.0f;
    });

    std::printf("[%s] parked\n", carName(kind));
    check(std::fabs(car.position().y - car.spec.cgHeight) < 0.02f,
          "ride height back to the static one", car.position().y - car.spec.cgHeight);
    check(lengthXZ(car.position()) < 0.05f, "did not wander off", lengthXZ(car.position()));
    check(car.up().y > 0.999f, "still level", car.up().y);

    float total = 0.0f, front = 0.0f;
    for (int i = 0; i < WheelCount; ++i) {
        total += car.wheel(i).load;
        if (wheelIsFront(i)) front += car.wheel(i).load;
    }
    const float weight = car.spec.mass * 9.81f;
    check(std::fabs(total - weight) < weight * 0.02f, "springs carry exactly the car",
          total / weight);
    check(std::fabs(front / total - car.spec.frontWeight) < 0.02f,
          "static front/rear split as specified", front / total);
}

static void testAcceleration(CarKind kind, float minSec, float maxSec) {
    Vehicle car;
    car.init(kind);
    car.place(Vec3(0, 0, 0), 0.0f);

    float t100 = -1.0f;
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < (int)(30.0f / dt); ++i) {
        CarInput in;
        in.throttle = 1.0f;
        autoShift(car, in);
        car.update(dt, in);
        if (t100 < 0.0f && car.speedKmh() >= 100.0f) { t100 = (float)(i + 1) * dt; break; }
    }
    std::printf("[%s] 0-100 km/h\n", carName(kind));
    checkRange(t100 < 0.0f ? 99.0f : t100, minSec, maxSec, "seconds to 100 km/h");
    check(std::fabs(car.position().x) < 1.5f, "pulls straight, no torque steer drift",
          car.position().x);
}

static void testBraking() {
    Vehicle car;
    car.init(CarKind::Sports);
    car.place(Vec3(0, 0, 0), 0.0f);

    // Get up to ~100 km/h first.
    const float dt = 1.0f / 200.0f;
    for (int i = 0; i < (int)(20.0f / dt) && car.speedKmh() < 100.0f; ++i) {
        CarInput in;
        in.throttle = 1.0f;
        autoShift(car, in);
        car.update(dt, in);
    }
    const float v0 = car.speedKmh();
    const Vec3 from = car.position();

    float peakTransfer = 0.0f;
    int steps = 0;
    while (car.speedKmh() > 1.0f && steps < (int)(12.0f / dt)) {
        CarInput in;
        in.brake = 1.0f;
        in.clutch = 1.0f;
        car.update(dt, in);
        float frontLoad = 0.0f, rearLoad = 0.0f;
        for (int i = 0; i < WheelCount; ++i)
            (wheelIsFront(i) ? frontLoad : rearLoad) += car.wheel(i).load;
        if (car.speedKmh() > 20.0f)          // before the nose comes back up
            peakTransfer = std::max(peakTransfer, frontLoad / std::max(rearLoad, 1.0f));
        ++steps;
    }
    const float dist = lengthXZ(car.position() - from);

    std::printf("[braking from %.0f km/h]\n", v0);
    // v^2 / (2 mu g) is ~37 m at 100 km/h on mu 1.2, plus the reaction of a
    // locked-ish wheel and the first metres before the load settles.
    checkRange(dist, 30.0, 60.0, "stopping distance, metres");
    check(car.speedKmh() < 1.5f, "actually stopped", car.speedKmh());
    check(peakTransfer > 1.6f, "weight moved onto the nose", peakTransfer);
    check(car.position().y < car.spec.cgHeight, "and the nose dived",
          car.spec.cgHeight - car.position().y);
}

static void testCornering() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);

    // Roll up to speed, then hold a steady right hand steer.
    const float dt = 1.0f / 200.0f;
    Run r = drive(car, 16.0f, dt, [](Vehicle& c, CarInput& in, float t) {
        in.throttle = (c.speedKmh() < 55.0f) ? 0.9f : 0.25f;
        autoShift(c, in);
        if (t > 6.0f) in.steer = 0.5f;
    });

    const float yaw = car.angularVel().y;
    float outer = 0.0f, inner = 0.0f;
    for (int i = 0; i < WheelCount; ++i)
        (wheelIsLeft(i) ? outer : inner) += car.wheel(i).load;   // right hand turn

    std::printf("[steady state cornering]\n");
    check(r.sane, "stayed a car", r.sane ? 1.0 : 0.0);
    check(yaw > 0.15f, "turning right, rad/s", yaw);
    check(outer > inner * 1.15f, "load transferred to the outside", outer / inner);
    check(car.up().y > 0.90f, "leaned but did not roll over", car.up().y);
    check(std::fabs(car.driftAngle()) < 0.30f, "grip driving, not sliding, rad",
          car.driftAngle());
    // Lateral acceleration has to stay inside what the tyre can do.
    const float lat = std::fabs(yaw) * lengthXZ(car.velocity());
    checkRange(lat, 1.5, 1.4 * 9.81, "lateral acceleration, m/s^2");
}

static void testHandbrake() {
    Vehicle car;
    car.init(CarKind::Muscle);
    car.place(Vec3(0, 0, 0), 0.0f);

    const float dt = 1.0f / 200.0f;
    drive(car, 8.0f, dt, [](Vehicle& c, CarInput& in, float t) {
        in.throttle = (c.speedKmh() < 60.0f) ? 0.9f : 0.3f;
        autoShift(c, in);
        if (t > 5.0f) { in.steer = 0.7f; in.handbrake = 1.0f; in.throttle = 0.0f; }
    });

    std::printf("[handbrake turn]\n");
    check(std::fabs(car.driftAngle()) > 0.12f, "rear stepped out, rad", car.driftAngle());
    check(car.wheel(WheelRL).omega < car.wheel(WheelFL).omega * 0.6f,
          "rear wheels dragging behind the front",
          car.wheel(WheelRL).omega / std::max(car.wheel(WheelFL).omega, 0.01f));
}

static void testFrameRate() {
    // The same drive at 30 and at 240 fps has to end up in the same place, or
    // the physics is a frame rate lottery.
    Vec3 ends[2];
    const float rates[2] = { 1.0f / 30.0f, 1.0f / 240.0f };
    for (int k = 0; k < 2; ++k) {
        Vehicle car;
        car.init(CarKind::Hatchback);
        car.place(Vec3(0, 0, 0), 0.0f);
        drive(car, 8.0f, rates[k], [](Vehicle& c, CarInput& in, float t) {
            in.throttle = 0.8f;
            autoShift(c, in);
            in.steer = 0.35f * std::sin(t * 0.7f);
        });
        ends[k] = car.position();
    }
    std::printf("[frame rate independence]\n");
    check(lengthXZ(ends[0] - ends[1]) < 4.0f, "30 fps vs 240 fps, metres apart",
          lengthXZ(ends[0] - ends[1]));
}

// A post narrower than the car, dead ahead. It fits between the corners of the
// body, so anything that only asks "is a corner of the car inside the box"
// lets the car drive straight through it.
static void testThinPost() {
    std::vector<SolidBox> blocks;
    blocks.push_back({ Vec3(0.0f, 1.2f, 16.0f), Vec3(0.20f, 1.2f, 0.20f) });

    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setBlocks(&blocks);

    Run r = drive(car, 9.0f, 1.0f / 200.0f, [](Vehicle& c, CarInput& in, float) {
        in.throttle = 0.7f;
        autoShift(c, in);
    });

    std::printf("[a post thinner than the car]\n");
    check(r.sane, "survived it", r.sane ? 1.0 : 0.0);
    check(car.position().z < 16.0f, "did not drive through the post", car.position().z);
}

// A roof on posts: low enough to be a roof, and the posts are to the side, so
// the car has to pass underneath without touching anything.
static void testDriveUnder() {
    std::vector<SolidBox> blocks;
    blocks.push_back({ Vec3(0.0f, 2.6f, 14.0f), Vec3(3.0f, 0.15f, 1.5f) });   // the roof
    blocks.push_back({ Vec3(-2.6f, 1.3f, 14.0f), Vec3(0.2f, 1.3f, 0.2f) });   // its posts
    blocks.push_back({ Vec3( 2.6f, 1.3f, 14.0f), Vec3(0.2f, 1.3f, 0.2f) });

    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setBlocks(&blocks);

    Run r = drive(car, 8.0f, 1.0f / 200.0f, [](Vehicle& c, CarInput& in, float) {
        in.throttle = 0.7f;
        autoShift(c, in);
    });

    std::printf("[under a roof on posts]\n");
    check(r.sane, "still a car", r.sane ? 1.0 : 0.0);
    check(car.position().z > 20.0f, "drove straight under it", car.position().z);
}

static void testObstacles() {
    std::vector<SolidBox> blocks;
    blocks.push_back({ Vec3(0.0f, 1.0f, 18.0f), Vec3(6.0f, 1.0f, 0.5f) });  // a wall
    blocks.push_back({ Vec3(0.0f, 0.06f, 8.0f), Vec3(6.0f, 0.06f, 1.0f) }); // a kerb

    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setBlocks(&blocks);

    Run r = drive(car, 9.0f, 1.0f / 200.0f, [](Vehicle& c, CarInput& in, float) {
        in.throttle = 0.7f;
        autoShift(c, in);
    });

    std::printf("[wall and kerb]\n");
    check(r.sane, "survived the impact", r.sane ? 1.0 : 0.0);
    check(car.position().z < 18.0f, "stopped on this side of the wall", car.position().z);
    check(car.position().y > 0.2f, "not through the floor", car.position().y);
}

static void testIce() {
    Vehicle a, b;
    a.init(CarKind::Sports); a.place(Vec3(0, 0, 0), 0.0f);
    b.init(CarKind::Sports); b.place(Vec3(0, 0, 0), 0.0f);
    b.setGrip(0.35f);                         // Weather::traction() in a blizzard
    // TCS would sand the spin off, and this test is about the tyre, not the aid.
    a.setTcs(false);
    b.setTcs(false);

    auto launch = [](Vehicle& c) {
        drive(c, 4.0f, 1.0f / 200.0f, [](Vehicle& v, CarInput& in, float) {
            in.throttle = 1.0f;
            autoShift(v, in);
        });
        return c.speedKmh();
    };
    const float dry = launch(a), ice = launch(b);
    std::printf("[grip]\n");
    check(ice < dry * 0.7f, "ice launch is far slower, km/h ratio", ice / dry);
    check(std::fabs(b.wheel(WheelRL).slipRatio) > 0.15f, "and it is spinning the wheels",
          b.wheel(WheelRL).slipRatio);
}

// Sand under the tyres is not weather ice: it is a per-corner mu and a much
// higher rolling resistance. A car that only knows a global grip number would
// launch the same on the beach as on the road.
static void testSandTyres() {
    Vehicle a, b;
    a.init(CarKind::Sports); a.place(Vec3(0, 0, 0), 0.0f);
    b.init(CarKind::Sports); b.place(Vec3(0, 0, 0), 0.0f);
    for (int i = 0; i < WheelCount; ++i) {
        b.setWheelGrip(i, 0.66f);   // GroundFeel for Surface::Sand
        b.setWheelRoll(i, 3.60f);
    }

    auto launch = [](Vehicle& c) {
        drive(c, 4.0f, 1.0f / 200.0f, [](Vehicle& v, CarInput& in, float) {
            in.throttle = 1.0f;
            autoShift(v, in);
        });
        return c.speedKmh();
    };
    const float tarmac = launch(a), sand = launch(b);
    std::printf("[sand under the tyres]\n");
    check(sand < tarmac * 0.82f, "sand launch is slower, km/h ratio", sand / tarmac);
}

static void testSandSink() {
    Vehicle a, b;
    a.init(CarKind::Hatchback);
    b.init(CarKind::Hatchback);
    a.place(Vec3(0, 0, 0), 0.0f);
    b.place(Vec3(0, 0, 0), 0.0f);
    for (int i = 0; i < WheelCount; ++i)
        b.setWheelSink(i, 0.048f);

    auto park = [](Vehicle& c) {
        drive(c, 2.5f, 1.0f / 120.0f, [](Vehicle&, CarInput& in, float) {
            in.brake = 1.0f;
        });
    };
    park(a);
    park(b);
    std::printf("[sand is not a hard crust]\n");
    check(b.position().y < a.position().y - 0.030f,
          "the body sits lower in the sand, m",
          a.position().y - b.position().y);
    const float aPatch = 0.25f * (a.wheel(0).contactPoint.y + a.wheel(1).contactPoint.y
                                + a.wheel(2).contactPoint.y + a.wheel(3).contactPoint.y);
    const float bPatch = 0.25f * (b.wheel(0).contactPoint.y + b.wheel(1).contactPoint.y
                                + b.wheel(2).contactPoint.y + b.wheel(3).contactPoint.y);
    check(bPatch < aPatch - 0.030f, "and the patches are in the sink, m",
          aPatch - bPatch);
}

// A sloped ground function, not a single plane: the four contact patches sit
// at four heights, so the body pitches instead of hovering level.
static float rampHeight(void*, float, float z) { return 0.10f * z; }

static void testSlope() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.setGroundHeightFn(&rampHeight, nullptr);
    car.place(Vec3(0, 0, 0), 0.0f);

    drive(car, 2.5f, 1.0f / 200.0f, [](Vehicle&, CarInput& in, float) {
        in.brake = 1.0f;
    });

    const float frontY = 0.5f * (car.wheel(WheelFL).contactPoint.y +
                                 car.wheel(WheelFR).contactPoint.y);
    const float rearY  = 0.5f * (car.wheel(WheelRL).contactPoint.y +
                                 car.wheel(WheelRR).contactPoint.y);
    std::printf("[a slope under the wheels]\n");
    check(frontY > rearY + 0.12f, "front contact higher than rear, m", frontY - rearY);
    check(car.forward().y > 0.04f, "body pitched to match, fwd.y", car.forward().y);
    check(car.wheel(WheelFL).contactNormal.z < -0.06f,
          "contact normal leans up the slope", car.wheel(WheelFL).contactNormal.z);
}

// Height alone used to pitch the body and then leave it there: every spring
// still pushed straight up, so gravity never got a downhill. Neutral and
// no pedal has to roll; the same car with the brakes on has to stay.
static void testSlopeRoll() {
    auto sit = [](bool brakes) {
        Vehicle car;
        car.init(CarKind::Hatchback);
        car.setGroundHeightFn(&rampHeight, nullptr);
        car.place(Vec3(0, 0, 0), 0.0f);
        drive(car, 4.0f, 1.0f / 200.0f, [brakes](Vehicle&, CarInput& in, float) {
            in.brake = brakes ? 1.0f : 0.0f;
            in.handbrake = brakes ? 1.0f : 0.0f;
            in.gearRequest = 0;
        });
        return car.position().z;
    };

    const float freeZ = sit(false);
    const float heldZ = sit(true);
    std::printf("[a slope pulls downhill]\n");
    check(freeZ < -1.20f, "neutral rolls downhill, m", freeZ);
    check(std::fabs(heldZ) < 0.70f, "brakes hold a 10 percent grade, m", heldZ);
}

// Panic stop from ~90 km/h. A locked front does not steer; ABS is the
// difference between "the car goes where it was pointed" and "the car
// ploughs straight on with the wheel frozen".
static void testAbs() {
    auto panic = [](bool absOn, float& lock, float& heading, float& side, bool& lit) {
        Vehicle car;
        car.init(CarKind::Sports);
        car.place(Vec3(0, 0, 0), 0.0f);
        car.setAbs(absOn);
        car.setTcs(false);
        car.setEsc(false);
        const float dt = 1.0f / 200.0f;
        for (int i = 0; i < (int)(16.0f / dt) && car.speedKmh() < 90.0f; ++i) {
            CarInput in;
            in.throttle = 1.0f;
            autoShift(car, in);
            car.update(dt, in);
        }
        const float startYaw = std::atan2(car.forward().x, car.forward().z);
        lock = 0.0f;
        int n = 0;
        bool sawAbs = false;
        for (int i = 0; i < (int)(3.0f / dt) && car.speedKmh() > 12.0f; ++i) {
            CarInput in;
            in.brake = 1.0f;
            in.steer = 0.70f;
            in.clutch = 1.0f;
            car.update(dt, in);
            lock += 0.5f * (std::fabs(car.wheel(WheelFL).slipRatio) +
                            std::fabs(car.wheel(WheelFR).slipRatio));
            ++n;
            sawAbs = sawAbs || car.absWorking();
        }
        lock = n ? lock / (float)n : 0.0f;
        heading = std::fabs(wrapPi(std::atan2(car.forward().x, car.forward().z) - startYaw));
        side = std::fabs(car.position().x);
        lit = sawAbs;
    };

    float lockOn = 0, lockOff = 0, headOn = 0, headOff = 0, sideOn = 0, sideOff = 0;
    bool lit = false, unused = false;
    panic(true,  lockOn,  headOn,  sideOn,  lit);
    panic(false, lockOff, headOff, sideOff, unused);
    (void)headOn; (void)headOff; (void)sideOn; (void)sideOff;

    std::printf("[ABS]\n");
    check(lockOn < lockOff * 0.72f, "ABS holds front slip below a lock",
          lockOn / std::max(lockOff, 1e-3f));
    check(lockOn < 0.55f, "and the fronts keep rolling, |slip|", lockOn);

    // The lamp has to come on during a panic stop, or it is not doing anything.
    Vehicle lamp;
    lamp.init(CarKind::Sports);
    lamp.place(Vec3(0, 0, 0), 0.0f);
    const float dt = 1.0f / 200.0f;
    for (int i = 0; i < (int)(16.0f / dt) && lamp.speedKmh() < 90.0f; ++i) {
        CarInput in; in.throttle = 1.0f; autoShift(lamp, in); lamp.update(dt, in);
    }
    bool flashed = false;
    for (int i = 0; i < (int)(1.5f / dt); ++i) {
        CarInput in; in.brake = 1.0f; in.clutch = 1.0f; lamp.update(dt, in);
        flashed = flashed || lamp.absWorking();
    }
    check(flashed, "the ABS lamp lights on a panic stop", flashed ? 1.0 : 0.0);
}

// Same ice launch, with and without TCS. The aid has to leave the tyre nearer
// the peak instead of letting it light up and go nowhere.
static void testTcs() {
    auto launch = [](bool tcsOn, float& slip, float& speed, bool& lit) {
        Vehicle car;
        car.init(CarKind::Sports);
        car.place(Vec3(0, 0, 0), 0.0f);
        car.setGrip(0.32f);
        car.setTcs(tcsOn);
        car.setEsc(false);
        const float dt = 1.0f / 200.0f;
        slip = 0.0f;
        int n = 0;
        bool saw = false;
        for (int i = 0; i < (int)(3.2f / dt); ++i) {
            CarInput in;
            in.throttle = 1.0f;
            autoShift(car, in);
            car.update(dt, in);
            if (i > (int)(0.4f / dt)) {
                slip += std::max(0.0f, car.wheel(WheelRL).slipRatio);
                ++n;
                saw = saw || car.tcsWorking();
            }
        }
        slip = n ? slip / (float)n : 0.0f;
        speed = car.speedKmh();
        lit = saw;
    };

    float slipOn = 0, slipOff = 0, vOn = 0, vOff = 0;
    bool lit = false, unused = false;
    launch(true,  slipOn,  vOn,  lit);
    launch(false, slipOff, vOff, unused);

    std::printf("[TCS]\n");
    check(slipOn < slipOff * 0.70f, "TCS cuts the spin, slip ratio",
          slipOn / std::max(slipOff, 1e-3f));
    check(vOn > vOff * 1.08f, "and the car goes further in the same time, km/h",
          vOn / std::max(vOff, 1e-3f));
    check(lit, "the TCS lamp lights on an icy launch", lit ? 1.0 : 0.0);
}

// A wall is not only a crash. After the bounce the body is still touching,
// and that touch has a point, a kind and a closing speed.
static void testContacts() {
    std::vector<SolidBox> blocks;
    blocks.push_back({ Vec3(0.0f, 1.0f, 18.0f), Vec3(6.0f, 1.0f, 0.5f) });

    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setBlocks(&blocks);

    bool sawImpact = false;
    BodyImpact hit;
    float peakE = 0.0f;
    const float dt = 1.0f / 200.0f;
    for (int i = 0; i < (int)(8.0f / dt); ++i) {
        CarInput in;
        in.throttle = 0.85f;
        autoShift(car, in);
        car.update(dt, in);
        for (const BodyImpact& im : car.impacts()) {
            if (im.energy > peakE) { peakE = im.energy; hit = im; }
            if (im.energy > 500.0f) sawImpact = true;
        }
        if (sawImpact && car.position().z > 14.0f) break;
    }

    std::printf("[body contacts]\n");
    check(sawImpact, "head-on wall reports an impact, J", peakE);
    check(hit.point.z > car.position().z + 0.35f, "on the nose, m ahead of CG",
          hit.point.z - car.position().z);
    check(hit.speed > 5.0f, "closing speed is real, m/s", hit.speed);

    bool sawTouch = false;
    int restN = 0, scrapeN = 0;
    Vec3 lastPt;
    for (int i = 0; i < (int)(2.0f / dt); ++i) {
        CarInput in;
        in.throttle = 0.55f;
        autoShift(car, in);
        car.update(dt, in);
        for (const BodyContact& c : car.contacts()) {
            sawTouch = true;
            lastPt = c.point;
            if (c.kind == BodyContactKind::Rest)   ++restN;
            if (c.kind == BodyContactKind::Scrape) ++scrapeN;
        }
    }
    check(sawTouch, "leaning on the wall is still a contact",
          (double)(restN + scrapeN));
    check(restN + scrapeN > 0, "and it is not a crash every frame", (double)restN);
    check(lastPt.z > car.position().z, "the touch stays on the front",
          lastPt.z - car.position().z);
}

static void testParkedContact() {
    // Nose already inside a wall, handbrake on: a rest, not an impact.
    std::vector<SolidBox> wall;
    wall.push_back({ Vec3(0.0f, 1.0f, 2.0f), Vec3(4.0f, 1.0f, 0.4f) });
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setBlocks(&wall);
    CarInput in;
    in.brake = 1.0f;
    in.handbrake = 1.0f;
    bool saw = false, rest = false, anyImpact = false;
    for (int i = 0; i < 8; ++i) {
        car.update(1.0f / 120.0f, in);
        if (!car.impacts().empty()) anyImpact = true;
        for (const BodyContact& c : car.contacts()) {
            saw = true;
            if (c.kind == BodyContactKind::Rest) rest = true;
        }
    }

    std::printf("[parked overlap]\n");
    check(saw, "parked overlap is a contact", saw ? 1.0 : 0.0);
    check(!anyImpact, "and not an impact", anyImpact ? 1.0 : 0.0);
    check(rest, "kind is rest", rest ? 1.0 : 0.0);
}

static void testScrapeContact() {
    // A corridor 2.0 m wide around a 1.80 m hatch: both flanks stay in the
    // walls, and once there is speed the contacts have to be scrapes.
    std::vector<SolidBox> walls;
    walls.push_back({ Vec3( 1.2f, 1.0f, 8.0f), Vec3(0.4f, 1.0f, 10.0f) });
    walls.push_back({ Vec3(-1.2f, 1.0f, 8.0f), Vec3(0.4f, 1.0f, 10.0f) });
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setBlocks(&walls);

    bool sawScrape = false;
    float peakVt = 0.0f;
    int maxTouches = 0;
    const float dt = 1.0f / 200.0f;
    for (int i = 0; i < (int)(4.0f / dt); ++i) {
        CarInput in;
        in.throttle = 0.75f;
        autoShift(car, in);
        car.update(dt, in);
        maxTouches = std::max(maxTouches, (int)car.contacts().size());
        for (const BodyContact& c : car.contacts()) {
            if (c.kind == BodyContactKind::Scrape) {
                sawScrape = true;
                peakVt = std::max(peakVt, c.vt);
            }
        }
    }

    std::printf("[scrape]\n");
    check(maxTouches >= 2, "both walls are touched", (double)maxTouches);
    check(sawScrape, "sliding along a wall is a scrape, m/s", peakVt);
}

static void testNoteContact() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.noteContact(Vec3(0.0f, 0.5f, 2.0f), Vec3(0, 0, -1), Vec3(0, 0, 1),
                    4000.0f, 7.0f, 0.6f);
    std::printf("[outside hit]\n");
    check(car.contacts().size() == 1, "noteContact writes a point",
          (double)car.contacts().size());
    check(car.impacts().empty(), "without inventing an impact",
          (double)car.impacts().size());
    check(car.contacts()[0].kind == BodyContactKind::Impact,
          "a 4 kJ shunt is an impact-kind touch",
          (double)car.contacts()[0].kind);
    car.update(1.0f / 120.0f, CarInput());
    check(car.contacts().empty(), "the next update clears it",
          (double)car.contacts().size());
}

// ---------------------------------------------------------------------------
//  Water. The hull is a sealed volume that floats at ~45% in seawater, then
//  takes on water through the sills and becomes a rock. The grille is an
//  intake: under the surface it is wet, and that is the engine's problem.
// ---------------------------------------------------------------------------
static void tick(Vehicle& car, float seconds, const CarInput& in) {
    const float dt = 1.0f / 200.0f;
    for (int i = 0; i < (int)(seconds / dt); ++i)
        car.update(dt, in);
}

static void testWaterFloat() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.setGroundHeight(-20.0f);
    // Sit the CG near the 45% waterline so we are testing hold, not a launch.
    const float H = car.spec.bodyHeight;
    const float yGnd = -car.spec.groundClearance - 0.45f * H;
    car.place(Vec3(0.0f, yGnd, 0.0f), 0.0f);
    car.setWater(0.0f, 1025.0f);

    CarInput in;
    in.gearRequest = 0;
    tick(car, 5.0f, in);

    const float frac = car.waterFraction();
    const float keel = car.keelY();
    std::printf("[a dry hull floats]\n");
    checkRange(frac, 0.32, 0.62, "immersion around 45 percent");
    checkRange(keel, -0.95, -0.35, "keel sits below the waterline, m");
    check(car.position().y > -1.4f, "and it is not on the bed, m", car.position().y);
    check(car.flood() < 0.28f, "five seconds is not a sunk cabin", car.flood());
    check(car.airborne(), "wheels have left the bed", car.airborne() ? 1.0 : 0.0);
}

static void testWaterShallow() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);
    car.setWater(0.28f, 1025.0f);   // wheels in, grille dry

    const float dt = 1.0f / 200.0f;
    for (int i = 0; i < (int)(3.0f / dt); ++i) {
        CarInput in;
        in.throttle = 0.85f;
        autoShift(car, in);
        car.update(dt, in);
    }

    std::printf("[a shallow ford]\n");
    check(car.waterFraction() > 0.04f && car.waterFraction() < 0.28f,
          "sills are wet, cabin is not, frac", car.waterFraction());
    check(!car.intakeWet(), "intake is still in the air", car.intakeWet() ? 1.0 : 0.0);
    check(car.flood() < 0.02f, "and the cabin stays sealed", car.flood());
    check(car.position().z > 6.0f, "the car still drives, m", car.position().z);
    check(!car.airborne(), "tyres are still on the bed", car.airborne() ? 1.0 : 0.0);
}

static void testWaterFlood() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.spec.floodTime = 4.0f;
    car.setGroundHeight(-12.0f);
    const float H = car.spec.bodyHeight;
    const float yGnd = -car.spec.groundClearance - 0.45f * H;
    car.place(Vec3(0.0f, yGnd, 0.0f), 0.0f);
    car.setWater(0.0f, 1025.0f);

    CarInput in;
    in.gearRequest = 0;
    tick(car, 12.0f, in);

    std::printf("[a flooded hull sinks]\n");
    check(car.flood() > 0.85f, "the cabin fills", car.flood());
    check(car.position().y < -2.0f, "and the car is going down, m", car.position().y);
    check(car.waterFraction() > 0.70f, "the hull is under", car.waterFraction());
}

static void testWaterCurrent() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.setGroundHeight(-20.0f);
    const float H = car.spec.bodyHeight;
    const float yGnd = -car.spec.groundClearance - 0.45f * H;
    car.place(Vec3(0.0f, yGnd, 0.0f), 0.0f);
    car.setWater(0.0f, 1025.0f, Vec3(2.0f, 0.0f, 0.0f));

    CarInput in;
    in.handbrake = 1.0f;          // a floating hull is not parked
    in.gearRequest = 0;
    tick(car, 5.0f, in);

    std::printf("[a current carries a floating car]\n");
    check(car.position().x > 2.0f, "drifted with the water, m", car.position().x);
    check(car.airborne(), "still off the bed", car.airborne() ? 1.0 : 0.0);
}

static void testWaterIntake() {
    Vehicle car;
    car.init(CarKind::Hatchback);
    car.place(Vec3(0, 0, 0), 0.0f);

    car.setWater(0.30f);
    tick(car, 0.2f, CarInput());
    const bool shallow = car.intakeWet();

    car.setWater(0.90f);
    tick(car, 0.2f, CarInput());
    const bool deep = car.intakeWet();

    car.setFlood(1.0f);
    car.place(Vec3(0, 0, 0), 0.0f);

    std::printf("[the intake]\n");
    check(!shallow, "a wheel-deep ford leaves the grille dry", shallow ? 1.0 : 0.0);
    check(deep, "water at the glass swallows the intake", deep ? 1.0 : 0.0);
    check(car.flood() < 0.01f, "place() empties a flooded cabin", car.flood());
    check(car.sealedVolume() > 2.0f, "derived displacement, m^3", car.sealedVolume());
}

// A crate lid is ground only when the body is already on it. Driving
// under a dumpster must not snap the wheels up onto the lid.
static float crateLidY(void*, float x, float z) {
    if (std::fabs(x) < 2.40f && std::fabs(z) < 2.40f) return 0.80f;
    return -1.0e9f;
}

static void testCrateLid() {
    auto patchY = [](const Vehicle& car) {
        return 0.25f * (car.wheel(0).contactPoint.y + car.wheel(1).contactPoint.y
                      + car.wheel(2).contactPoint.y + car.wheel(3).contactPoint.y);
    };

    Vehicle onPad;
    onPad.init(CarKind::Hatchback);
    onPad.setLidQuery(&crateLidY, nullptr);
    onPad.place(Vec3(0.0f, 0.80f, 0.0f), 0.0f);
    drive(onPad, 2.0f, 1.0f / 120.0f, [](Vehicle&, CarInput& in, float) {
        in.brake = 1.0f;
    });

    Vehicle under;
    under.init(CarKind::Hatchback);
    under.setLidQuery(&crateLidY, nullptr);
    under.place(Vec3(0.0f, 0.0f, 0.0f), 0.0f);
    drive(under, 2.0f, 1.0f / 120.0f, [](Vehicle&, CarInput& in, float) {
        in.brake = 1.0f;
    });

    std::printf("[a crate lid under the tyres]\n");
    check(onPad.wheel(0).contact && onPad.wheel(1).contact
          && onPad.wheel(2).contact && onPad.wheel(3).contact,
          "parked on the lid, all four patches", onPad.wheel(0).contact ? 1.0 : 0.0);
    check(std::fabs(patchY(onPad) - 0.80f) < 0.05f,
          "the patches sit on the crate, m", patchY(onPad));
    check(std::fabs(onPad.position().y - (0.80f + onPad.spec.cgHeight)) < 0.05f,
          "and the body rides that lid, m",
          onPad.position().y - onPad.spec.cgHeight);
    check(std::fabs(patchY(under)) < 0.06f,
          "the same lid under the car is not the ground, m", patchY(under));
    check(std::fabs(under.position().y - under.spec.cgHeight) < 0.04f,
          "so the car stays on the asphalt, m",
          under.position().y - under.spec.cgHeight);
}

static void testCommercial(CarKind kind) {
    Vehicle car;
    car.init(kind);
    car.place(Vec3(),0.f);
    auto start=drive(car,10.f,1.f/120,[](Vehicle& v,CarInput& in,float) {
        in.throttle=.88f;
        autoShift(v,in);
    });
    std::printf("[%s] delivery run\n",carName(kind));
    check(start.sane && car.speedKmh()>35.f,"pulls away under load, km/h",car.speedKmh());
    check(car.out().gear>1 && car.out().gear<=8,"upshifted",car.out().gear);
    check(std::fabs(car.position().x)<.55f,"tracks straight",car.position().x);
    auto stop=drive(car,6.f,1.f/120,[](Vehicle&,CarInput& in,float) { in.brake=1.f; });
    check(stop.sane && std::fabs(car.speedKmh())<1.f,"stops, km/h",car.speedKmh());
    check(car.up().y>.97f,"settles level after braking",car.up().y);
}

int main() {
    testRest(CarKind::Hatchback);
    testRest(CarKind::Van);
    for(auto kind:{CarKind::BoxTruck,CarKind::CityBus}) {
        testRest(kind);
        testCommercial(kind);
    }
    testAcceleration(CarKind::Hatchback, 7.0f, 14.0f);
    testAcceleration(CarKind::Sports, 3.5f, 7.5f);
    testAcceleration(CarKind::EV, 6.0f, 11.0f);   // 140 kW under 1.9 t: no supercar
    testBraking();
    testCornering();
    testHandbrake();
    testFrameRate();
    testObstacles();
    testThinPost();
    testDriveUnder();
    testIce();
    testSandTyres();
    testSandSink();
    testSlope();
    testSlopeRoll();
    testAbs();
    testTcs();
    testContacts();
    testParkedContact();
    testScrapeContact();
    testNoteContact();
    testWaterFloat();
    testWaterShallow();
    testWaterFlood();
    testWaterCurrent();
    testWaterIntake();
    testCrateLid();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
