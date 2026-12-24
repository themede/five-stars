// =============================================================================
//  vehicle_classes.cpp - sixteen cars, and no two of them the same one.
//
//  vehicle_chassis asks whether the model behaves like a car. This file asks
//  whether the SHEETS do: every kind is taken round the same proving ground by
//  the same driver, the figures a road test would print are measured off the
//  real Vehicle, and then three things are checked - that each figure is inside
//  its class, that the classes are in the right order, and that none of them
//  stalls, creeps, trips over a kerb or falls over on the way.
//
//  The driver shifts with CarPlay::autoGear, copied below, because that is the
//  hand the player's keyboard has on the lever.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_classes.cpp
//        src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /Fobuild\tobj\ /Fe:build\vehicle_classes.exe
//
//  Run with a kind's number to print that one alone.
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <vector>
#include "../src/vehicle/Chassis.h"

using namespace pm;

static int g_fail = 0, g_ok = 0;
static const int kKinds = (int)CarKind::Count;
static const float kG = 9.81f;
static const float kDt = 1.0f / 60.0f;       // what the game runs at

static void check(bool ok, const char* who, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-10s %-50s got %.3f\n", who, what, got); ++g_fail; }
    else ++g_ok;
}
static void checkRange(double v, double lo, double hi, const char* who, const char* what) {
    if (v >= lo && v <= hi) { ++g_ok; return; }
    std::printf("  FAIL  %-10s %-34s got %.3f, wanted %.3f .. %.3f\n", who, what, v, lo, hi);
    ++g_fail;
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
static bool sane(const Vehicle& c) {
    if (!finite3(c.position()) || !finite3(c.velocity()) || !finite3(c.angularVel()))
        return false;
    if (!std::isfinite(c.out().engineRpm)) return false;
    return c.position().y > -5.0f && c.position().y < 12.0f;
}

// CarPlay::autoGear, line for line. If that changes, this has to.
static void autoGear(const Vehicle& car, CarInput& in) {
    const Powertrain& p = car.pt();
    if (in.gearRequest != kGearKeep) return;
    if (p.gear() == 0 && in.throttle > 0.05f) { in.gearRequest = 1; return; }
    if (p.spec().gearbox.automatic || p.gear() <= 0) return;
    const float rpm = car.out().engineRpm;
    const float up = lerpf(4200.0f, 6400.0f, saturate(in.throttle));
    if (rpm > up && p.gear() < p.gearCount())      in.shiftUp = true;
    else if (rpm < 1450.0f && p.gear() > 1)        in.shiftDown = true;
}
static void frame(Vehicle& car, CarInput in, float dt = kDt) {
    autoGear(car, in);
    car.update(dt, in);
}
static void spawn(Vehicle& car, CarKind k) {
#ifdef VEHICLE_CLASSES_SPAWN                 // a tuning rig may hand in its own sheet
    VEHICLE_CLASSES_SPAWN(car, k);
#else
    car.init(k);
    car.place(Vec3(0, 0, 0), 0.0f);
#endif
}
static float rollDeg(const Vehicle& c)  { return std::asin(clampf(c.right().y, -1.0f, 1.0f)) * RAD2DEG; }
static float pitchDeg(const Vehicle& c) { return std::asin(clampf(c.forward().y, -1.0f, 1.0f)) * RAD2DEG; }
static bool  driven(const Vehicle& c, int i) {
    const DriveLayout l = c.pt().spec().layout;
    return wheelIsFront(i) ? l != DriveLayout::RWD : l != DriveLayout::FWD;
}
static float drivenSlip(const Vehicle& c) {
    float s = 0.0f;
    for (int i = 0; i < WheelCount; ++i)
        if (driven(c, i)) s = std::max(s, c.wheel(i).slipRatio);
    return s;
}
static float rearSlipDeg(const Vehicle& c) {
    return 0.5f * RAD2DEG * std::fabs(c.wheel(WheelRL).slipAngle + c.wheel(WheelRR).slipAngle);
}
// The fraction of the wheel the driver has to ask for to get this road wheel
// angle at this speed: the rack gives less of it the faster the car goes.
static float steerFor(const Vehicle& c, float angle) {
    const ChassisSpec& s = c.spec;
    const float limit = lerpf(1.0f, s.steerFalloff,
                              saturate(std::fabs(c.speed()) / std::max(s.steerFalloffSpeed, 1.0f)));
    return clampf(angle / std::max(s.steerMax * limit, 0.01f), -1.0f, 1.0f);
}
static float holdSpeed(const Vehicle& c, float v) {
    return saturate(0.22f + (v - c.speed()) * 0.45f);
}

// ------------------------------------------------------------ the sheet -----
struct Sheet {
    float t60 = 99.0f, t100 = 99.0f, top = 0.0f;
    float spin = 0.0f;            // how hard the launch spins: the slip of the
                                  // driven wheels past 0.2, summed over 4 s
    int   hunts = 0;              // downshifts in a full throttle run
    float drift = 0.0f;           // metres off the line by 100 km/h
    float brake = 999.0f, dive = 0.0f;
    float lat = 0.0f;             // g, sustained
    float roll04 = 0.0f, rollLim = 0.0f;
    float under = 0.0f;           // understeer gradient, degrees per g
    float slalom = 0.0f;          // km/h through 18 m cones
    float liftRear = 0.0f;        // rear slip angle after a lift mid corner, deg
    float liftTuck = 0.0f;        // yaw rate after the lift over yaw rate before
    float powerRear = 0.0f;       // rear slip angle on full power mid corner, deg
    float steer90 = 0.0f;         // seconds from straight to 90% of half a g of yaw
    bool  sane = true;
};

// ---- straight line ----------------------------------------------------------
static void measureLaunch(CarKind k, Sheet& s, float dt = kDt) {
    Vehicle c;
    spawn(c, k);
    const float cap = 100.0f;
    float lastTop = 0.0f, lastCheck = 0.0f;
    int   gear = 0;
    for (float t = 0.0f; t < cap; t += dt) {
        CarInput in;
        in.throttle = 1.0f;
        frame(c, in, dt);
        const float v = c.speedKmh();
        if (s.t60 > 98.0f && v >= 60.0f)   s.t60 = t + dt;
        if (s.t100 > 98.0f && v >= 100.0f) { s.t100 = t + dt; s.drift = std::fabs(c.position().x); }
        if (t < 4.0f) s.spin += std::max(std::min(drivenSlip(c), 3.0f) - 0.20f, 0.0f) * dt;
        if (c.pt().gear() < gear) ++s.hunts;
        gear = c.pt().gear();
        s.top = std::max(s.top, v);
        if (!sane(c)) { s.sane = false; return; }
        if (t - lastCheck > 5.0f) {
            if (s.top - lastTop < 0.25f && t > 20.0f) break;
            lastTop = s.top;
            lastCheck = t;
        }
    }
}

static void measureBrakes(CarKind k, Sheet& s, float dt = kDt) {
    Vehicle c;
    spawn(c, k);
    for (float t = 0.0f; t < 60.0f && c.speedKmh() < 101.5f; t += dt) {
        CarInput in;
        in.throttle = 1.0f;
        frame(c, in, dt);
    }
    // Off the pedal long enough for the squat to come out of it.
    for (float t = 0.0f; t < 0.4f && c.speedKmh() > 100.2f; t += dt) frame(c, CarInput(), dt);
    const float v0 = c.speedKmh();
    if (v0 < 95.0f) return;
    const Vec3 from = c.position();
    float dive = 0.0f;
    for (float t = 0.0f; t < 14.0f && c.speedKmh() > 0.8f; t += dt) {
        CarInput in;
        in.brake = 1.0f;
        frame(c, in, dt);
        dive = std::min(dive, pitchDeg(c));
        if (!sane(c)) { s.sane = false; return; }
    }
    s.brake = lengthXZ(c.position() - from) * sq(100.0f / v0);
    s.dive = -dive;
}

// ---- cornering --------------------------------------------------------------
// The centripetal acceleration of the PATH, which is what a lap timer sees. A
// car that is spinning has plenty of yaw and no cornering.
struct LatMeter {
    Vec3  prev;
    float g = 0.0f;
    bool  first = true;
    void  read(const Vehicle& c, float dt) {
        const Vec3 v = c.velocity();
        if (!first) {
            const float sp = lengthXZ(v);
            const float turn = wrapPi(std::atan2(v.x, v.z) - std::atan2(prev.x, prev.z));
            g = damp(g, turn * sp / dt / kG, 5.0f, dt);
        }
        prev = v;
        first = false;
    }
};

static float rollUpTo(Vehicle& c, float kmh, float dt) {
    for (float t = 0.0f; t < 40.0f && c.speedKmh() < kmh; t += dt) {
        CarInput in;
        in.throttle = 0.9f;
        frame(c, in, dt);
    }
    for (float t = 0.0f; t < 2.0f; t += dt) {
        CarInput in;
        in.throttle = holdSpeed(c, kmh / 3.6f);
        frame(c, in, dt);
    }
    return c.speedKmh();
}

// Constant speed, the wheel wound on slowly until the car has no more to give.
static const float kRampKmh = 60.0f;
static void measureRamp(CarKind k, Sheet& s, float dt = kDt) {
    Vehicle c;
    spawn(c, k);
    rollUpTo(c, kRampKmh, dt);
    const float V = kRampKmh / 3.6f;
    LatMeter m;
    struct Pt { float g, steer, v, roll; };
    std::vector<Pt> pts;
    float window = 0.0f;
    const float seconds = 20.0f;
    for (float t = 0.0f; t < seconds; t += dt) {
        CarInput in;
        in.steer = t / seconds;
        in.throttle = holdSpeed(c, V);
        frame(c, in, dt);
        m.read(c, dt);
        if (!sane(c)) { s.sane = false; return; }
        if (std::fabs(c.driftAngle()) > 0.45f || c.speed() < V * 0.75f) break;
        const float road = 0.5f * (c.wheel(WheelFL).steer + c.wheel(WheelFR).steer);
        pts.push_back({ std::fabs(m.g), road, c.speed(), std::fabs(rollDeg(c)) });
        window = damp(window, std::fabs(m.g), 2.5f, dt);       // 0.4 s of it
        if (window > s.lat) { s.lat = window; s.rollLim = std::fabs(rollDeg(c)); }
        if (s.roll04 == 0.0f && std::fabs(m.g) >= 0.40f) s.roll04 = std::fabs(rollDeg(c));
    }
    // What the steering has to add over the geometric angle, per g, between a
    // quarter and three quarters of what the car can do.
    const float L = c.spec.wheelbase;
    float d0 = 0.0f, g0 = -1.0f, d1 = 0.0f, g1 = -1.0f;
    for (const Pt& p : pts) {
        const float extra = p.steer - std::atan(L * p.g * kG / sq(p.v));
        if (g0 < 0.0f && p.g >= 0.25f * s.lat) { g0 = p.g; d0 = extra; }
        if (g1 < 0.0f && p.g >= 0.75f * s.lat) { g1 = p.g; d1 = extra; }
    }
    if (g1 > g0 && g0 > 0.0f) s.under = (d1 - d0) * RAD2DEG / (g1 - g0);
}

// Wind the wheel on at 60 km/h until the car is at `share` of its limit, hold it
// there, then either lift right off or bury it.
static void measureMidCorner(CarKind k, Sheet& s, float share, bool lift, float dt = kDt) {
    Vehicle c;
    spawn(c, k);
    rollUpTo(c, kRampKmh, dt);
    const float V = kRampKmh / 3.6f;
    LatMeter m;
    float steer = 0.0f;
    for (float t = 0.0f; t < 14.0f && std::fabs(m.g) < share * s.lat; t += dt) {
        CarInput in;
        steer = std::min(steer + dt * 0.08f, 1.0f);
        in.steer = steer;
        in.throttle = holdSpeed(c, V);
        frame(c, in, dt);
        m.read(c, dt);
    }
    float yaw0 = 0.0f;
    for (float t = 0.0f; t < 0.8f; t += dt) {
        CarInput in;
        in.steer = steer;
        in.throttle = holdSpeed(c, V);
        frame(c, in, dt);
        yaw0 = std::fabs(c.angularVel().y);
    }
    float peakSlip = 0.0f, peakYaw = 0.0f;
    for (float t = 0.0f; t < 1.6f; t += dt) {
        CarInput in;
        in.steer = steer;
        in.throttle = lift ? 0.0f : 1.0f;
        frame(c, in, dt);
        peakSlip = std::max(peakSlip, rearSlipDeg(c));
        peakYaw = std::max(peakYaw, std::fabs(c.angularVel().y));
        if (!sane(c)) { s.sane = false; return; }
    }
    if (lift) { s.liftRear = peakSlip; s.liftTuck = peakYaw / std::max(yaw0, 0.05f); }
    else        s.powerRear = peakSlip;
}

// Ten cones 18 m apart. The path swings wide enough for the body to clear them
// - a wide car has further to go - and the driver looks a little way up it.
// Passed means no cone was ever under the car: the whole of the flank is asked,
// so six metres of minibus has to get its tail round as well as its nose.
static bool slalomAt(CarKind k, float kmh, float dt = kDt) {
    Vehicle c;
    spawn(c, k);
    rollUpTo(c, kmh, dt);
    const float V = kmh / 3.6f, gap = 18.0f;
    const float halfW = c.spec.bodyWidth * 0.5f;
    const float amp = halfW + 0.70f;
    const float z0 = c.position().z + 45.0f;                // the first cone
    const int cones = 10;
    const float lane = c.position().x;
    for (float t = 0.0f; t < 40.0f; t += dt) {
        const Vec3 p = c.position();
        auto pathX = [&](float z) {
            const float u = (z - (z0 - gap * 0.5f)) / gap;  // cone n at u = n + 0.5
            if (u < 0.0f) return lane;
            return lane + amp * std::sin(u * PI);
        };
        const float ahead = 3.0f + V * 0.42f;
        const Vec3 fwd = c.forward();
        const Vec3 target(pathX(p.z + ahead), 0.0f, p.z + ahead);
        const float hdg = std::atan2(fwd.x, fwd.z);
        const float want = std::atan2(target.x - p.x, target.z - p.z);
        const float err = wrapPi(want - hdg);
        const float angle = std::atan(2.0f * c.spec.wheelbase * std::sin(err) / ahead) * 1.55f;
        CarInput in;
        in.steer = steerFor(c, angle);
        in.throttle = holdSpeed(c, V);
        frame(c, in, dt);
        if (!sane(c) || c.up().y < 0.6f || std::fabs(c.driftAngle()) > 0.6f) return false;

        const Quat toBody = conjugate(c.rotation());
        for (int n = 0; n < cones; ++n) {
            const Vec3 cone = rotate(toBody, Vec3(lane, 0.0f, z0 + gap * (float)n) - c.position());
            if (cone.z > c.spec.noseZ() || cone.z < c.spec.tailZ()) continue;
            const float side = (n & 1) ? 1.0f : -1.0f;      // where the cone must be
            if (cone.x * side < halfW) return false;
        }
        if (c.position().z + c.spec.tailZ() > z0 + gap * (float)(cones - 1)) return true;
        if (c.speed() < V * 0.80f) return false;
    }
    return false;
}
static float measureSlalom(CarKind k) {
    float best = 0.0f;
    int misses = 0;
    for (float v = 24.0f; v < 110.0f; v += 0.5f) {
        if (slalomAt(k, v)) { best = v; misses = 0; }
        else if (++misses > 8 && best > 0.0f) break;
    }
    return best;
}

// How long the car takes to answer: a step of the wheel at 60 km/h, to 90% of
// the yaw rate it settles on. Half the hands, half the springs.
static void measureStep(CarKind k, Sheet& s, float dt = 1.0f / 120.0f) {
    Vehicle c;
    spawn(c, k);
    rollUpTo(c, kRampKmh, dt);
    const float V = kRampKmh / 3.6f;
    const float angle = std::atan(c.spec.wheelbase * 0.35f * kG / sq(V));   // ~0.35 g
    std::vector<float> yaw;
    for (float t = 0.0f; t < 2.5f; t += dt) {
        CarInput in;
        in.steer = steerFor(c, angle);
        in.throttle = holdSpeed(c, V);
        frame(c, in, dt);
        yaw.push_back(std::fabs(c.angularVel().y));
    }
    const float settle = yaw.back();
    for (size_t i = 0; i < yaw.size(); ++i)
        if (yaw[i] >= 0.9f * settle) { s.steer90 = (float)(i + 1) * dt; break; }
}

static Sheet measure(CarKind k) {
    Sheet s;
    measureLaunch(k, s);
    measureBrakes(k, s);
    measureRamp(k, s);
    measureMidCorner(k, s, 0.88f, true);
    measureMidCorner(k, s, 0.75f, false);
    measureStep(k, s);
    s.slalom = measureSlalom(k);
    return s;
}

static void printHeader() {
    std::printf("%-10s %5s %5s %5s %5s %5s | %5s %5s | %5s %5s %5s %5s %5s | %5s %5s %5s %5s | %5s\n",
                "kind", "mass", "0-60", "0-100", "top", "spin", "100-0", "dive",
                "lat g", "roll4", "rollX", "under", "step",
                "liftR", "tuck", "powR", "hunt", "slalm");
}
static void printRow(CarKind k, const Sheet& s) {
    std::printf("%-10s %5.0f %5.1f %5.1f %5.0f %5.2f | %5.1f %5.1f | %5.2f %5.1f %5.1f %5.1f %5.2f | "
                "%5.1f %5.2f %5.1f %5d | %5.1f\n",
                carName(k), carChassis(k).mass, s.t60, s.t100, s.top, s.spin, s.brake, s.dive,
                s.lat, s.roll04, s.rollLim, s.under, s.steer90,
                s.liftRear, s.liftTuck, s.powerRear, s.hunts, s.slalom);
}

// ------------------------------------------------------- does it behave -----
struct Manners {
    float t20 = 99.0f;            // full throttle from rest to 20 km/h
    float minRpm = 1.0e9f;        // the lowest the crank got while it was asked
    bool  stalled = false;
    float reverse = 0.0f;         // km/h after three seconds backwards
    float again = 0.0f;           // and three seconds forwards after that
    float hill = 0.0f;            // km/h, five seconds up a 15% grade
    float parkM = 0.0f;           // metres a parked car moved in ten seconds
    float parkV = 0.0f;           // the fastest it was going in the last five
    float holdM = 0.0f;           // the same in Drive with a foot on the brake
    float slopeM = 0.0f;          // handbrake on a 12% grade, nose up
    float sideM = 0.0f;           // ... and parked across it
    float kerbUp = 1.0f;          // worst up.y dropping off a 15 cm kerb
    float kerbEnd = 0.0f;         // ride height error when it is all over
    float settle = 0.0f;          // seconds it was still bobbing after the kerb
    float flickUp = 1.0f;         // worst up.y, full lock both ways at 60 km/h
    float flickDrift = 0.0f;      // degrees sideways at the end of it
    float lockUp = 1.0f;          // worst up.y, full lock held at 60 km/h
    float laneR = 0.0f;           // degrees sideways in a lane change at 90:
    float laneL = 0.0f;           // key right then left, and left then right
    bool  sane = true;
};

static float gradeNose(void*, float, float z) { return 0.12f * z; }
static float gradeSide(void*, float x, float) { return 0.12f * x; }
static float gradeHill(void*, float, float z) { return 0.15f * z; }

static void watchEngine(const Vehicle& c, Manners& m) {
    if (c.pt().engine().spec().stallRpm <= 0.0f) return;      // nothing to stall
    if (!c.pt().engine().running()) m.stalled = true;
    m.minRpm = std::min(m.minRpm, c.out().engineRpm);
}

static float park(CarKind k, Vehicle::GroundHeightFn fn, float seconds, float dt,
                  bool handbrake, float* lateSpeed) {
    Vehicle c;
    spawn(c, k);
    if (fn) c.setGroundHeightFn(fn, nullptr);
    // On a grade it is dropped onto it level, so the springs get two seconds to
    // find the hill before anybody starts measuring.
    const float settle = 2.0f;
    Vec3 from;
    for (float t = 0.0f; t < settle + seconds; t += dt) {
        CarInput in;
        if (handbrake) { in.handbrake = 1.0f; in.gearRequest = 0; }
        else           { in.brake = 1.0f; if (c.pt().gear() == 0) in.gearRequest = 1; }
        c.update(dt, in);
        if (t < settle) from = c.position();
        else if (lateSpeed && t > settle + seconds * 0.5f)
            *lateSpeed = std::max(*lateSpeed, length(c.velocity()));
    }
    return sane(c) ? length(c.position() - from) : 99.0f;
}

static Manners manners(CarKind k) {
    Manners m;
    // ---- off the line, then backwards, then off again. The keys do what
    // main.cpp does with them: S under 0.6 m/s is a request for reverse.
    {
        Vehicle c;
        spawn(c, k);
        for (float t = 0.0f; t < 4.0f; t += kDt) {
            CarInput in;
            in.throttle = 1.0f;
            frame(c, in);
            watchEngine(c, m);
            if (m.t20 > 98.0f && c.speedKmh() >= 20.0f) m.t20 = t + kDt;
        }
    }
    {
        Vehicle c;
        spawn(c, k);
        auto key = [&](bool w, bool s) {
            CarInput in;
            const float along = c.speed();
            if (c.pt().gear() >= 0) {
                in.throttle = w ? 1.0f : 0.0f;
                in.brake = s ? 1.0f : 0.0f;
                if (s && !w && along < 0.6f) in.gearRequest = -1;
            } else {
                in.throttle = s ? 1.0f : 0.0f;
                in.brake = w ? 1.0f : 0.0f;
                if (w && !s && along > -0.6f) in.gearRequest = 1;
            }
            frame(c, in);
            watchEngine(c, m);
            if (!sane(c)) m.sane = false;
        };
        for (float t = 0.0f; t < 1.0f; t += kDt) key(true, false);
        for (float t = 0.0f; t < 3.0f && c.speed() > 0.5f; t += kDt) key(false, true);
        for (float t = 0.0f; t < 3.0f; t += kDt) key(false, true);
        m.reverse = -c.speed() * 3.6f;
        for (float t = 0.0f; t < 3.0f && c.speed() < -0.5f; t += kDt) key(true, false);
        for (float t = 0.0f; t < 3.0f; t += kDt) key(true, false);
        m.again = c.speed() * 3.6f;
        for (float t = 0.0f; t < 4.0f; t += kDt) key(false, false);   // coast in gear
    }
    {
        Vehicle c;
        spawn(c, k);
        c.setGroundHeightFn(&gradeHill, nullptr);
        for (float t = 0.0f; t < 2.0f; t += kDt) {
            CarInput in;
            in.brake = 1.0f;
            frame(c, in);
        }
        for (float t = 0.0f; t < 5.0f; t += kDt) {
            CarInput in;
            in.throttle = 1.0f;
            frame(c, in);
            watchEngine(c, m);
        }
        m.hill = c.speed() * 3.6f;
    }

    // ---- standing still
    m.parkM = std::max(park(k, nullptr, 10.0f, 1.0f / 60.0f, true, &m.parkV),
                       park(k, nullptr, 10.0f, 1.0f / 30.0f, true, &m.parkV));
    m.holdM = park(k, nullptr, 6.0f, 1.0f / 60.0f, false, nullptr);
    m.slopeM = park(k, &gradeNose, 10.0f, 1.0f / 60.0f, true, nullptr);
    m.sideM = park(k, &gradeSide, 10.0f, 1.0f / 60.0f, true, nullptr);

    // ---- off a kerb at 30 km/h, one axle after the other
    {
        std::vector<SolidBox> deck;
        deck.push_back({ Vec3(0.0f, 0.075f, 0.0f), Vec3(4.0f, 0.075f, 34.0f) });
        Vehicle c;
        spawn(c, k);
        c.setBlocks(&deck);
        c.place(Vec3(0.0f, 0.15f, -26.0f), 0.0f);
        float off = -1.0f;                                  // when the tail came down
        for (float t = 0.0f; t < 18.0f; t += kDt) {
            CarInput in;
            in.throttle = holdSpeed(c, 30.0f / 3.6f);
            if (t > 14.0f) { in.throttle = 0.0f; in.brake = 1.0f; }
            frame(c, in);
            m.kerbUp = std::min(m.kerbUp, c.up().y);
            if (!sane(c)) m.sane = false;
            if (off < 0.0f && c.wheel(WheelRL).contactPoint.y < 0.05f) off = t;
            if (off > 0.0f && t < 14.0f &&
                (std::fabs(c.velocity().y) > 0.03f || std::fabs(c.angularVel().x) > 0.04f))
                m.settle = t - off;
        }
        m.kerbEnd = std::fabs(c.position().y - c.spec.cgHeight);
        if (c.position().z < 40.0f) m.sane = false;         // it has to have left it
    }

    // ---- a frightened driver: full lock, the other lock, and back, at 60
    {
        Vehicle c;
        spawn(c, k);
        rollUpTo(c, 60.0f, kDt);
        for (float t = 0.0f; t < 5.0f; t += kDt) {
            CarInput in;
            in.steer = t < 0.7f ? 1.0f : t < 1.7f ? -1.0f : t < 2.6f ? 1.0f : 0.0f;
            in.throttle = t < 2.6f ? 0.3f : 0.0f;
            frame(c, in);
            m.flickUp = std::min(m.flickUp, c.up().y);
            if (!sane(c)) m.sane = false;
        }
        m.flickDrift = std::fabs(c.driftAngle()) * RAD2DEG;
    }
    {
        Vehicle c;
        spawn(c, k);
        rollUpTo(c, 60.0f, kDt);
        for (float t = 0.0f; t < 5.0f; t += kDt) {
            CarInput in;
            in.steer = 1.0f;
            in.throttle = holdSpeed(c, 60.0f / 3.6f);
            frame(c, in);
            m.lockUp = std::min(m.lockUp, c.up().y);
            if (!sane(c)) m.sane = false;
        }
    }

    // ---- a lane change the way a keyboard does it: half a second of everything
    // and half a second of everything back. Both ways round, because a chassis
    // that can only catch one of them looks fine on every other test here.
    for (int way = 0; way < 2; ++way) {
        Vehicle c;
        spawn(c, k);
        rollUpTo(c, 90.0f, kDt);
        const float sense = way ? -1.0f : 1.0f;
        float worst = 0.0f;
        for (float t = 0.0f; t < 4.0f; t += kDt) {
            CarInput in;
            in.steer = sense * (t < 0.5f ? 1.0f : t < 1.0f ? -1.0f : 0.0f);
            in.throttle = holdSpeed(c, 25.0f);
            frame(c, in);
            worst = std::max(worst, std::fabs(c.driftAngle()) * RAD2DEG);
            if (!sane(c)) m.sane = false;
        }
        (way ? m.laneL : m.laneR) = worst;
    }

    // ---- and forty seconds of somebody who cannot drive, at both frame rates
    for (int r = 0; r < 2; ++r) {
        Vehicle c;
        spawn(c, k);
        uint32_t rng = 0x51A7u + (uint32_t)k;
        auto rnd = [&]() {
            rng = rng * 1664525u + 1013904223u;
            return (float)((rng >> 8) & 0xFFFF) / 65535.0f;
        };
        const float dt = r ? 1.0f / 30.0f : 1.0f / 60.0f;
        CarInput in;
        float hold = 0.0f;
        for (float t = 0.0f; t < 40.0f; t += dt) {
            hold -= dt;
            if (hold <= 0.0f) {
                hold = 0.2f + rnd() * 0.9f;
                in = CarInput();
                in.steer = std::floor(rnd() * 2.999f) - 1.0f;
                in.throttle = rnd() > 0.35f ? 1.0f : 0.0f;
                in.brake = in.throttle < 0.5f && rnd() > 0.5f ? 1.0f : 0.0f;
                in.handbrake = rnd() > 0.85f ? 1.0f : 0.0f;
            }
            frame(c, in, dt);
            if (!sane(c)) { m.sane = false; break; }
        }
    }
    return m;
}

static void printManners(CarKind k, const Manners& m) {
    std::printf("%-10s %5.2f %6.0f %5s %5.0f %5.0f %5.0f | %6.3f %6.4f %6.3f %6.3f %6.3f | "
                "%5.3f %6.3f %6.2f | %5.3f %5.1f %5.3f %5.1f %5.1f\n",
                carName(k), m.t20, m.minRpm > 1.0e8f ? 0.0f : m.minRpm, m.stalled ? "YES" : "no",
                m.reverse, m.again, m.hill, m.parkM, m.parkV, m.holdM, m.slopeM, m.sideM,
                m.kerbUp, m.kerbEnd, m.settle, m.flickUp, m.flickDrift, m.lockUp,
                m.laneR, m.laneL);
}

// --------------------------------------------------------- the tape measure --
// The bodies are modelled to these. A sheet that drifts off them puts the wheels
// outside the arches, and nothing else in the game would notice.
struct Tape {
    float L, W, H, wheelbase, trackF, trackR, tyreR, tyreW, clearance, overF, overR;
};
static const Tape kTape[] = {
    { 4.05f, 1.76f, 1.46f, 2.55f, 1.51f, 1.50f, 0.305f, 0.195f, 0.150f, 0.83f, 0.67f },  // Hatchback
    { 4.28f, 1.82f, 1.43f, 2.63f, 1.57f, 1.55f, 0.325f, 0.235f, 0.130f, 0.88f, 0.77f },  // HotHatch
    { 4.16f, 1.86f, 1.16f, 2.48f, 1.58f, 1.58f, 0.320f, 0.245f, 0.115f, 1.00f, 0.68f },  // Sports
    { 4.86f, 1.92f, 1.38f, 2.84f, 1.62f, 1.62f, 0.345f, 0.275f, 0.130f, 0.95f, 1.07f },  // Muscle
    { 4.28f, 1.86f, 1.46f, 2.63f, 1.62f, 1.61f, 0.325f, 0.225f, 0.190f, 0.88f, 0.77f },  // Rally
    { 5.40f, 2.02f, 2.35f, 3.30f, 1.73f, 1.72f, 0.345f, 0.225f, 0.180f, 0.95f, 1.15f },  // Van
    { 4.72f, 1.90f, 1.46f, 2.92f, 1.64f, 1.64f, 0.345f, 0.235f, 0.145f, 0.86f, 0.94f },  // EV
    { 4.72f, 1.83f, 1.45f, 2.75f, 1.58f, 1.57f, 0.320f, 0.215f, 0.150f, 0.92f, 1.05f },  // Sedan
    { 5.02f, 1.90f, 1.45f, 2.98f, 1.63f, 1.62f, 0.345f, 0.245f, 0.140f, 0.88f, 1.16f },  // Executive
    { 4.78f, 1.83f, 1.48f, 2.79f, 1.58f, 1.57f, 0.320f, 0.215f, 0.150f, 0.92f, 1.07f },  // Estate
    { 4.80f, 1.95f, 1.76f, 2.82f, 1.66f, 1.66f, 0.370f, 0.255f, 0.210f, 0.92f, 1.06f },  // SUV
    { 5.45f, 2.00f, 1.86f, 3.40f, 1.70f, 1.70f, 0.385f, 0.265f, 0.230f, 0.93f, 1.12f },  // Pickup
    { 4.72f, 1.83f, 1.45f, 2.75f, 1.58f, 1.57f, 0.320f, 0.215f, 0.150f, 0.92f, 1.05f },  // Taxi
    { 4.72f, 1.83f, 1.45f, 2.75f, 1.58f, 1.57f, 0.320f, 0.215f, 0.150f, 0.92f, 1.05f },  // Police
    { 6.10f, 2.05f, 2.65f, 3.75f, 1.76f, 1.72f, 0.350f, 0.225f, 0.180f, 1.00f, 1.35f },  // Minibus
    { 6.60f, 2.20f, 3.05f, 3.80f, 1.78f, 1.72f, 0.385f, 0.235f, 0.220f, 1.05f, 1.75f },  // BoxTruck
};
static_assert(sizeof(kTape) / sizeof(kTape[0]) == (size_t)CarKind::Count, "one tape per kind");

// Leans one end of the car on a wall and says how far that bumper, measured
// from the AXLE by its overhang, ended up from the face. Positive is a gap.
static float bumperGap(CarKind k, bool front) {
    const Tape& t = kTape[(int)k];
    Vehicle c;
    c.init(k);
    const float fw = c.spec.frontWeight;
    const float nose =  (1.0f - fw) * t.wheelbase + t.overF;
    const float tail = -fw * t.wheelbase - t.overR;
    const float face = front ? nose + 0.6f : tail - 0.6f;
    std::vector<SolidBox> wall;
    wall.push_back({ Vec3(0.0f, 1.5f, face + (front ? 1.0f : -1.0f)), Vec3(6.0f, 1.5f, 1.0f) });
    c.setBlocks(&wall);
    c.place(Vec3(0, 0, 0), 0.0f);
    for (float s = 0.0f; s < 6.0f; s += kDt) {
        CarInput in;
        if (s < 0.1f) in.gearRequest = front ? 1 : -1;
        in.throttle = 0.18f;
        c.update(kDt, in);
    }
    const float at = c.position().z + (front ? nose : tail);
    return front ? face - at : at - face;
}

// --------------------------------------------------------------- the classes --
struct Class {
    float t100Lo, t100Hi, topLo, topHi, brakeLo, brakeHi, latLo, latHi, rollLo, rollHi;
};
static const Class kClass[] = {
    // 0-100 s       top km/h        100-0 m       lat g         roll at 0.4 g
    { 10.5f, 12.0f, 165.0f, 190.0f, 38.0f, 46.0f, 0.77f, 0.84f, 1.8f, 3.2f },   // Hatchback
    {  5.8f,  6.6f, 225.0f, 255.0f, 34.0f, 40.0f, 0.93f, 1.02f, 0.5f, 1.2f },   // HotHatch
    {  4.0f,  4.7f, 258.0f, 285.0f, 29.0f, 35.0f, 1.05f, 1.15f, 0.2f, 0.8f },   // Sports
    {  4.6f,  5.5f, 235.0f, 260.0f, 34.0f, 41.0f, 0.86f, 0.93f, 1.6f, 3.0f },   // Muscle
    {  4.3f,  5.0f, 190.0f, 230.0f, 38.0f, 46.0f, 0.90f, 1.02f, 0.9f, 2.0f },   // Rally
    { 13.0f, 15.5f, 155.0f, 178.0f, 46.0f, 55.0f, 0.64f, 0.72f, 3.0f, 4.8f },   // Van
    {  6.0f,  7.5f, 200.0f, 230.0f, 34.0f, 41.0f, 0.88f, 0.98f, 0.6f, 1.5f },   // EV
    {  9.0f, 10.2f, 195.0f, 215.0f, 37.0f, 43.0f, 0.78f, 0.85f, 1.3f, 2.4f },   // Sedan
    {  5.5f,  6.3f, 238.0f, 255.0f, 33.0f, 39.0f, 0.87f, 0.94f, 1.0f, 2.1f },   // Executive
    {  9.2f, 10.4f, 195.0f, 220.0f, 38.0f, 44.0f, 0.78f, 0.86f, 1.3f, 2.6f },   // Estate
    {  7.0f,  8.2f, 200.0f, 225.0f, 39.0f, 45.0f, 0.72f, 0.79f, 2.2f, 3.6f },   // SUV
    {  7.4f,  8.8f, 165.0f, 185.0f, 43.0f, 52.0f, 0.68f, 0.76f, 1.5f, 3.2f },   // Pickup
    {  9.8f, 11.4f, 168.0f, 192.0f, 40.0f, 47.0f, 0.75f, 0.82f, 3.0f, 4.6f },   // Taxi
    {  5.2f,  6.0f, 235.0f, 262.0f, 32.0f, 38.0f, 0.88f, 0.96f, 0.5f, 1.3f },   // Police
    { 16.5f, 19.5f, 130.0f, 150.0f, 50.0f, 59.0f, 0.56f, 0.64f, 3.6f, 6.0f },   // Minibus
    { 20.0f, 25.0f, 115.0f, 135.0f, 59.0f, 76.0f, 0.51f, 0.59f, 4.6f, 7.5f },   // BoxTruck
};
static_assert(sizeof(kClass) / sizeof(kClass[0]) == (size_t)CarKind::Count, "one class per kind");

static void checkClass(CarKind k, const Sheet& s) {
    const Class& c = kClass[(int)k];
    const char* who = carName(k);
    check(s.sane, who, "still a car after the test track", s.sane ? 1.0 : 0.0);
    checkRange(s.t100, c.t100Lo, c.t100Hi, who, "0-100 km/h, s");
    checkRange(s.top, c.topLo, c.topHi, who, "top speed, km/h");
    checkRange(s.brake, c.brakeLo, c.brakeHi, who, "100-0 km/h, m");
    checkRange(s.lat, c.latLo, c.latHi, who, "sustained cornering, g");
    checkRange(s.roll04, c.rollLo, c.rollHi, who, "roll at 0.4 g, deg");
    checkRange(s.under, 0.0, 4.0, who, "understeers, deg/g");
    checkRange(s.dive, 0.5, 6.0, who, "dives under the brakes, deg");
    check(s.hunts == 0, who, "never hunts for a gear flat out", s.hunts);
    check(s.drift < 1.0f, who, "runs straight to 100, m off line", s.drift);
}

static void checkTape(CarKind k) {
    const Tape& t = kTape[(int)k];
    const ChassisSpec c = carChassis(k);
    const char* who = carName(k);
    const float worst = std::max({ std::fabs(c.bodyLength - t.L), std::fabs(c.bodyWidth - t.W),
        std::fabs(c.bodyHeight - t.H), std::fabs(c.wheelbase - t.wheelbase),
        std::fabs(c.trackFront - t.trackF), std::fabs(c.trackRear - t.trackR),
        std::fabs(c.tyre.radius - t.tyreR), std::fabs(c.tyre.width - t.tyreW),
        std::fabs(c.groundClearance - t.clearance) });
    check(worst < 0.0005f, who, "built to the drawing, worst error m", worst);
    const float f = bumperGap(k, true), r = bumperGap(k, false);
    check(std::fabs(f) < 0.03f, who, "the front bumper is where the wall stops it, m", f);
    check(std::fabs(r) < 0.03f, who, "and the rear one, m", r);
}

static void checkManners(CarKind k, const Manners& m) {
    const char* who = carName(k);
    const float stall = carSpec(k).engine.stallRpm;
    check(m.sane, who, "still a car after everything", m.sane ? 1.0 : 0.0);
    check(!m.stalled, who, "never stalls on the keys", m.stalled ? 1.0 : 0.0);
    if (stall > 0.0f)
        check(m.minRpm > stall * 1.15f, who, "and never gets near it, rpm", m.minRpm);
    check(m.t20 < 3.0f, who, "0-20 km/h without bogging, s", m.t20);
    check(m.reverse > 15.0f, who, "backs up, km/h in 3 s", m.reverse);
    check(m.again > 9.0f, who, "and drives away again, km/h in 3 s", m.again);
    check(m.hill > 12.0f, who, "pulls away up 15%, km/h in 5 s", m.hill);
    check(m.parkM < 0.005f, who, "parked is parked, m in 10 s", m.parkM);
    check(m.parkV < 0.002f, who, "and it does not shiver, m/s", m.parkV);
    check(m.holdM < 0.01f, who, "foot on the brake in gear holds it, m", m.holdM);
    check(m.slopeM < 0.02f, who, "holds on 12% nose up, m", m.slopeM);
    check(m.sideM < 0.02f, who, "and across it, m", m.sideM);
    check(m.kerbUp > 0.985f, who, "steps off a kerb, up.y", m.kerbUp);
    check(m.kerbEnd < 0.01f, who, "and lands at its ride height, m", m.kerbEnd);
    check(m.flickUp > 0.95f, who, "stays up in a full lock flick at 60, up.y", m.flickUp);
    check(m.lockUp > 0.95f, who, "and with the lock held, up.y", m.lockUp);
    if (carChassis(k).esc) {
        check(m.flickDrift < 6.0f, who, "and ESC has it straight again, deg", m.flickDrift);
        check(std::max(m.laneR, m.laneL) < 18.0f, who, "ESC holds a lane change at 90, deg",
              std::max(m.laneR, m.laneL));
        check(std::fabs(m.laneR - m.laneL) < 1.5f, who, "the same to the left as to the right",
              m.laneL - m.laneR);
    }
}

// The same car at 30 fps has to be the same car.
static void checkFrameRate(CarKind k, const Sheet& s) {
    Sheet t;
    measureLaunch(k, t, 1.0f / 30.0f);
    measureRamp(k, t, 1.0f / 30.0f);
    measureBrakes(k, t, 1.0f / 30.0f);
    const char* who = carName(k);
    check(std::fabs(t.t100 - s.t100) < s.t100 * 0.06f, who, "0-100 at 30 fps, s", t.t100);
    check(std::fabs(t.lat - s.lat) < 0.03f, who, "cornering at 30 fps, g", t.lat);
    check(std::fabs(t.brake - s.brake) < s.brake * 0.06f, who, "braking at 30 fps, m", t.brake);
    check(t.sane, who, "and no worse behaved", t.sane ? 1.0 : 0.0);
}

// What makes them different cars rather than different numbers.
static void checkOrder(const Sheet* s, const Manners* m) {
    auto S = [&](CarKind k) -> const Sheet& { return s[(int)k]; };
    auto M = [&](CarKind k) -> const Manners& { return m[(int)k]; };
    const char* o = "order";
    typedef CarKind K;

    // grip
    check(S(K::Sports).lat > S(K::HotHatch).lat + 0.06f, o, "sports out-grips the hot hatch, g",
          S(K::Sports).lat - S(K::HotHatch).lat);
    check(S(K::HotHatch).lat > S(K::Sedan).lat + 0.08f, o, "which out-grips the sedan",
          S(K::HotHatch).lat - S(K::Sedan).lat);
    check(S(K::Sedan).lat > S(K::SUV).lat + 0.03f, o, "which out-grips the SUV",
          S(K::Sedan).lat - S(K::SUV).lat);
    check(S(K::SUV).lat > S(K::Van).lat + 0.04f, o, "which out-grips the van",
          S(K::SUV).lat - S(K::Van).lat);
    check(S(K::Van).lat > S(K::Minibus).lat + 0.04f, o, "which out-grips the minibus",
          S(K::Van).lat - S(K::Minibus).lat);
    check(S(K::Minibus).lat > S(K::BoxTruck).lat + 0.02f, o, "which out-grips the truck",
          S(K::Minibus).lat - S(K::BoxTruck).lat);
    check(S(K::Executive).lat > S(K::Sedan).lat + 0.05f, o, "the executive out-grips the sedan",
          S(K::Executive).lat - S(K::Sedan).lat);
    check(S(K::Police).lat > S(K::Taxi).lat + 0.08f, o, "the police car out-grips the taxi",
          S(K::Police).lat - S(K::Taxi).lat);
    check(S(K::Pickup).lat < S(K::SUV).lat, o, "the pickup has less than the SUV",
          S(K::SUV).lat - S(K::Pickup).lat);

    // the straight line
    check(S(K::Muscle).spin > S(K::Sedan).spin * 10.0f + 1.0f, o,
          "muscle leaves in smoke, the sedan does not", S(K::Muscle).spin - S(K::Sedan).spin);
    check(S(K::Muscle).spin > S(K::Sports).spin * 10.0f + 1.0f, o, "and neither does the sports",
          S(K::Muscle).spin - S(K::Sports).spin);
    check(S(K::EV).t60 < S(K::Executive).t60 + 0.8f && S(K::EV).t100 > S(K::Executive).t100, o,
          "the EV is all at the bottom", S(K::EV).t100 - S(K::EV).t60);
    check(S(K::Rally).t60 < S(K::Muscle).t60, o, "four driven wheels beat two to 60",
          S(K::Muscle).t60 - S(K::Rally).t60);
    check(S(K::Taxi).t100 > S(K::Sedan).t100 + 0.5f, o, "the taxi is a slower sedan",
          S(K::Taxi).t100 - S(K::Sedan).t100);
    check(S(K::Police).t100 < S(K::Sedan).t100 - 3.0f, o, "the police car is a faster one",
          S(K::Sedan).t100 - S(K::Police).t100);

    // stopping
    check(S(K::Van).brake > S(K::Sedan).brake * 1.15f, o, "the van needs more road to stop",
          S(K::Van).brake / S(K::Sedan).brake);
    check(S(K::Minibus).brake > S(K::Van).brake, o, "the minibus more again",
          S(K::Minibus).brake / S(K::Van).brake);
    check(S(K::BoxTruck).brake > S(K::Minibus).brake * 1.1f, o, "and the truck most of all",
          S(K::BoxTruck).brake / S(K::Minibus).brake);
    check(S(K::Police).brake < S(K::Sedan).brake * 0.92f, o, "the police car has the big brakes",
          S(K::Police).brake / S(K::Sedan).brake);

    // the body moving about
    check(S(K::Van).roll04 > S(K::Sports).roll04 * 4.0f, o, "the van rolls, the sports does not",
          S(K::Van).roll04 / S(K::Sports).roll04);
    check(S(K::BoxTruck).roll04 > S(K::Van).roll04 * 1.2f, o, "the truck leans hardest",
          S(K::BoxTruck).roll04 / S(K::Van).roll04);
    check(S(K::Taxi).roll04 > S(K::Police).roll04 * 3.0f, o,
          "one body, two cars: the taxi wallows", S(K::Taxi).roll04 / S(K::Police).roll04);
    check(S(K::Taxi).dive > S(K::Police).dive * 1.8f, o, "and curtsies at every light",
          S(K::Taxi).dive / S(K::Police).dive);
    check(S(K::SUV).roll04 > S(K::Sedan).roll04 * 1.3f, o, "the SUV leans more than the sedan",
          S(K::SUV).roll04 / S(K::Sedan).roll04);
    check(M(K::Taxi).settle > M(K::Sedan).settle * 2.0f, o, "the taxi is still bobbing, s",
          M(K::Taxi).settle);
    check(M(K::Pickup).settle > M(K::Sedan).settle * 1.5f, o, "the pickup hops, s",
          M(K::Pickup).settle);
    check(M(K::Sports).settle < M(K::Sedan).settle, o, "the sports is done with it, s",
          M(K::Sports).settle);

    // turning
    check(S(K::Sports).slalom > S(K::HotHatch).slalom + 1.0f, o, "cones: sports over hot hatch",
          S(K::Sports).slalom - S(K::HotHatch).slalom);
    check(S(K::HotHatch).slalom > S(K::Hatchback).slalom + 1.0f, o, "cones: hot hatch over hatch",
          S(K::HotHatch).slalom - S(K::Hatchback).slalom);
    check(S(K::Hatchback).slalom > S(K::Sedan).slalom, o, "cones: hatch over sedan",
          S(K::Hatchback).slalom - S(K::Sedan).slalom);
    check(S(K::Sedan).slalom > S(K::Taxi).slalom + 1.0f, o, "cones: sedan over taxi",
          S(K::Sedan).slalom - S(K::Taxi).slalom);
    check(S(K::SUV).slalom > S(K::Van).slalom + 1.0f, o, "cones: SUV over van",
          S(K::SUV).slalom - S(K::Van).slalom);
    check(S(K::Van).slalom > S(K::Minibus).slalom, o, "cones: van over minibus",
          S(K::Van).slalom - S(K::Minibus).slalom);
    check(S(K::Minibus).slalom > S(K::BoxTruck).slalom + 2.0f, o, "cones: anything over the truck",
          S(K::Minibus).slalom - S(K::BoxTruck).slalom);
    check(S(K::Sports).steer90 < S(K::Sedan).steer90 * 0.8f, o, "the sports answers at once",
          S(K::Sports).steer90 / S(K::Sedan).steer90);
    check(S(K::BoxTruck).steer90 > S(K::Sedan).steer90 * 1.35f, o, "the truck thinks about it",
          S(K::BoxTruck).steer90 / S(K::Sedan).steer90);
    check(S(K::Taxi).steer90 > S(K::Police).steer90 * 1.15f, o, "the taxi is slower than the police",
          S(K::Taxi).steer90 / S(K::Police).steer90);

    // what the pedals do in the middle of a corner
    check(S(K::HotHatch).liftRear > S(K::Sedan).liftRear * 1.6f, o,
          "lift: the hot hatch swings its tail", S(K::HotHatch).liftRear / S(K::Sedan).liftRear);
    check(S(K::HotHatch).liftTuck > S(K::Sedan).liftTuck + 0.12f, o, "and tucks its nose in",
          S(K::HotHatch).liftTuck - S(K::Sedan).liftTuck);
    check(S(K::Pickup).liftRear > S(K::Sedan).liftRear * 1.5f, o,
          "lift: the empty pickup steps out", S(K::Pickup).liftRear / S(K::Sedan).liftRear);
    check(S(K::Muscle).powerRear > S(K::Sedan).powerRear * 4.0f, o,
          "power: the muscle car goes sideways", S(K::Muscle).powerRear);
    check(S(K::Sports).powerRear < S(K::Muscle).powerRear * 0.5f, o,
          "power: the sports stays planted", S(K::Sports).powerRear);
    check(S(K::Executive).powerRear < S(K::Muscle).powerRear * 0.5f, o,
          "power: and the executive is looked after", S(K::Executive).powerRear);
}

int main(int argc, char** argv) {
    const int only = argc > 1 ? std::atoi(argv[1]) : -1;
    static Sheet sheet[(int)CarKind::Count];
    static Manners man[(int)CarKind::Count];
    auto wanted = [&](int i) { return only < 0 || i == only; };

    std::printf("-- road test: s, km/h, m, g, degrees ---------------------------------------\n");
    printHeader();
    for (int i = 0; i < kKinds; ++i) {
        if (!wanted(i)) continue;
        sheet[i] = measure((CarKind)i);
        printRow((CarKind)i, sheet[i]);
    }

    std::printf("\n-- manners: on the keys, parked, off a kerb, at full lock -----------------\n");
    std::printf("%-10s %5s %6s %5s %5s %5s %5s | %6s %6s %6s %6s %6s | %5s %6s %6s | %5s %5s %5s %5s %5s\n",
                "kind", "0-20", "minrpm", "stall", "rev", "fwd", "hill", "parkM", "parkV",
                "holdM", "slopeM", "sideM", "kerb", "end", "settle", "flick", "drift", "lock",
                "laneR", "laneL");
    for (int i = 0; i < kKinds; ++i) {
        if (!wanted(i)) continue;
        man[i] = manners((CarKind)i);
        printManners((CarKind)i, man[i]);
    }

    std::printf("\n-- checks ------------------------------------------------------------------\n");
    for (int i = 0; i < kKinds; ++i) {
        if (!wanted(i)) continue;
        checkTape((CarKind)i);
        checkClass((CarKind)i, sheet[i]);
        checkManners((CarKind)i, man[i]);
        checkFrameRate((CarKind)i, sheet[i]);
    }
    if (only < 0) checkOrder(sheet, man);

    std::printf("%s (%d failures, %d ok)\n", g_fail ? "FAILED" : "all good", g_fail, g_ok);
    return g_fail ? 1 : 0;
}
