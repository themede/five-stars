// =============================================================================
//  veh_handling.cpp - how every car of the game drives, in numbers.
//
//  The other tests ask whether a car is a car. This one is a ruler: the same
//  few manoeuvres a road tester does, driven the way the player does it - with
//  keys, through game/DriveInput.h, at 60 frames a second - and a table of what
//  came out. docs/vehicle/HANDLING.md has the table from before the driving was
//  worked on; run this after a change and put the two side by side.
//
//  It fails only on what is wrong in any car: a run that ends in no number, a
//  right turn that is not the left one in a mirror, a turn that depends on the
//  frame rate.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_handling.cpp
//        src\vehicle\Chassis.cpp src\vehicle\VehicleDef.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /I src /Fobuild\tobj\ /Fe:build\veh_handling.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>
#include "../src/game/DriveInput.h"
#include "../src/vehicle/VehicleDef.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got) {
    std::printf("  %s  %-64s %g\n", ok ? "ok  " : "FAIL", what.c_str(), got);
    if (!ok) ++g_fail;
}

static constexpr float kKmh = 1.0f / 3.6f;
static constexpr float kDeg = 180.0f / PI;
static constexpr float kNever = std::numeric_limits<float>::quiet_NaN();   // it does not get that fast

// A name that is one word: a table's.
static std::string nameOf(CarKind k) { return powertrainName(k); }

// A car, a player at its keys, and what a passenger with a notebook sees.
struct Drive {
    Vehicle car;
    PlayerDrive hands;
    float dt, t = 0.0f;
    float turned = 0.0f;            // radians, + right
    bool  sane = true;

    explicit Drive(CarKind k, float step = 1.0f / 60.0f) : dt(step) {
        car.init(k);
        car.place(Vec3(0, 0, 0), 0.0f);
    }
    void step(const DriveKeys& k) {
        CarInput in = hands.update(dt, k, car.speed(), car.pt().gear());
        autoGear(car, in);
        car.update(dt, in);
        t += dt;
        turned += car.angularVel().y * dt;
        const Vec3& p = car.position();
        if (!std::isfinite(p.x + p.y + p.z) || p.y < -2.0f || p.y > 5.0f) sane = false;
    }
    // W held or let go to stay at a speed.
    DriveKeys at(float v) const {
        DriveKeys k;
        k.ahead = car.speed() < v;
        return k;
    }
    // Up to a speed, and a second to settle there.
    bool reach(float v) {
        while (car.speed() < v && t < 60.0f && sane) step(at(v));
        const bool there = car.speed() >= v;
        for (float s = 0.0f; s < 1.0f; s += dt) step(at(v));
        t = turned = 0.0f;
        return there;
    }
    float slide() const { return std::fabs(car.driftAngle()) * kDeg; }
    float roll() const { return std::fabs(std::asin(clampf(car.right().y, -1.0f, 1.0f))) * kDeg; }
    float pitch() const { return std::asin(clampf(car.forward().y, -1.0f, 1.0f)) * kDeg; }
};

struct Sheet {
    float top = 0;                                  // km/h after 40 s of W
    float to100 = 0, squat = 0;                     // s, degrees nose up
    float stop = 0, dive = 0, stray = 0;            // m from 100 km/h, degrees nose down, m off the line
    float yaw = 0, half = 0, over = 0, latG = 0, roll = 0, slide = 0;   // the key held at 80 km/h
    float tap = 0, tapYaw = 0;                      // a tenth and a half of a second of it: degrees, deg/s
    float lift = 0, liftSlide = 0;                  // W let go in the middle of a corner
    float hand = 0, handLeft = 0;                   // degrees round, km/h left
    float cones = 0;                                // km/h
    bool  sane = true;
};

struct Held { float yaw = 0, peak = 0, half = 0, latG = 0, roll = 0, slide = 0; bool sane = true; };

static Held holdKey(CarKind kind, bool right, float dt) {
    Held h;
    Drive d(kind, dt);
    h.sane = d.reach(80.0f * kKmh);
    std::vector<float> yaw;
    float sum = 0.0f, g = 0.0f;
    int n = 0;
    while (d.t < 3.0f) {
        DriveKeys k = d.at(80.0f * kKmh);
        (right ? k.right : k.left) = true;
        d.step(k);
        const float w = d.car.angularVel().y * (right ? 1.0f : -1.0f);
        yaw.push_back(w);
        h.peak = std::max(h.peak, w);
        h.roll = std::max(h.roll, d.roll());
        h.slide = std::max(h.slide, d.slide());
        if (d.t > 2.0f) { sum += w; g += w * lengthXZ(d.car.velocity()) / 9.81f; ++n; }
    }
    h.yaw = sum / (float)n;
    h.latG = g / (float)n;
    for (size_t i = 0; i < yaw.size(); ++i) if (yaw[i] >= 0.5f * h.yaw) { h.half = (float)(i + 1) * dt; break; }
    h.sane = h.sane && d.sane;
    return h;
}

// Eight cones 18 m apart, the first to be passed on the right. The driver looks
// a third of a second ahead and holds a key until the car goes where they look.
static bool slalom(CarKind kind, float kmh) {
    Drive d(kind);
    const float v = kmh * kKmh, gap = 18.0f;
    if (!d.reach(v)) return false;
    const Vec3 from = d.car.position();
    int next = 0;
    while (next < 8 && d.t < 40.0f && d.sane) {
        const Vec3 p = d.car.position() - from, m = d.car.velocity();
        const float z = p.z + m.z * 0.35f, x = p.x + m.x * 0.35f;
        // The line: 1.8 m to one side at each cone, eased in from the straight.
        const float want = 1.8f * std::cos(PI * (z / gap - 1.0f)) * saturate(z / gap);
        DriveKeys k = d.at(v);
        k.right = x < want - 0.25f;
        k.left = x > want + 0.25f;
        d.step(k);
        const Vec3 q = d.car.position() - from;
        if (q.z >= gap * (float)(next + 1)) {
            if (q.x * ((next & 1) ? -1.0f : 1.0f) < 1.0f) return false;   // on the cone, or the wrong side of it
            ++next;
        }
    }
    return next == 8;
}

static Sheet measure(CarKind kind) {
    Sheet s;
    const std::string n = nameOf(kind);
    {
        Drive d(kind);
        DriveKeys w;
        w.ahead = true;
        while (d.t < 40.0f && d.sane) { d.step(w); s.top = std::max(s.top, d.car.speed() / kKmh); }
        s.sane = d.sane;
        check(d.car.pt().gear() > 1 || d.car.pt().gearCount() < 2, n + ": W alone gets it out of first gear, km/h after 40 s", s.top);
    }
    const bool to100 = s.top > 101.0f, to80 = s.top > 81.0f, to60 = s.top > 61.0f;
    if (!to100) s.to100 = s.squat = s.stop = s.dive = s.stray = kNever;
    if (!to80) s.yaw = s.half = s.over = s.latG = s.roll = s.slide = s.tap = s.tapYaw = s.lift = s.liftSlide = kNever;
    if (!to60) s.hand = s.handLeft = kNever;
    if (to100) {
        Drive d(kind);
        const float level = d.pitch();
        DriveKeys w;
        w.ahead = true;
        while (d.car.speed() < 100.0f * kKmh && d.t < 60.0f) { d.step(w); s.squat = std::max(s.squat, d.pitch() - level); }
        s.to100 = d.t;
        s.sane = s.sane && d.sane && d.t < 60.0f;
    }
    if (to100) {
        Drive d(kind);
        s.sane = d.reach(100.0f * kKmh) && s.sane;
        const Vec3 from = d.car.position();
        const float level = d.pitch();
        DriveKeys b;
        b.back = true;
        while (d.car.speed() > 0.7f && d.t < 20.0f) { d.step(b); s.dive = std::max(s.dive, level - d.pitch()); }
        s.stop = d.car.position().z - from.z;
        s.stray = std::fabs(d.car.position().x - from.x);
        s.sane = s.sane && d.sane && d.t < 20.0f;
    }
    if (to80) {
        const Held h = holdKey(kind, true, 1.0f / 60.0f), l = holdKey(kind, false, 1.0f / 60.0f), slow = holdKey(kind, true, 1.0f / 30.0f);
        s.yaw = h.yaw * kDeg; s.half = h.half; s.over = 100.0f * (h.peak / h.yaw - 1.0f); s.latG = h.latG; s.roll = h.roll; s.slide = h.slide;
        s.sane = s.sane && h.sane && l.sane && slow.sane;
        check(std::fabs(l.yaw / h.yaw - 1.0f) < 0.02f, n + ": a left turn is the right one in a mirror, ratio", l.yaw / h.yaw);
        // A spin is decided by which frame let go of W: nothing to compare there.
        if (h.slide < 20.0f && slow.slide < 20.0f)
            check(std::fabs(slow.yaw / h.yaw - 1.0f) < 0.05f, n + ": and the same at 30 frames a second, ratio", slow.yaw / h.yaw);
    }
    if (to80) {
        Drive d(kind);
        s.sane = d.reach(80.0f * kKmh) && s.sane;
        while (d.t < 1.5f) {
            DriveKeys k = d.at(80.0f * kKmh);
            k.right = d.t < 0.145f;
            d.step(k);
            s.tapYaw = std::max(s.tapYaw, d.car.angularVel().y * kDeg);
        }
        s.tap = d.turned * kDeg;
    }
    if (to80) {
        Drive d(kind);
        s.sane = d.reach(80.0f * kKmh) && s.sane;
        float before = 0.0f, most = -1.0e9f;
        while (d.t < 3.5f) {
            DriveKeys k;
            k.right = true;
            k.ahead = d.t < 1.5f;                 // flat out in the corner, then nothing
            d.step(k);
            if (d.t < 1.5f) before = d.car.angularVel().y * kDeg;
            else { most = std::max(most, d.car.angularVel().y * kDeg); s.liftSlide = std::max(s.liftSlide, d.slide()); }
        }
        s.lift = most - before;
        s.sane = s.sane && d.sane;
    }
    if (to60) {
        Drive d(kind);
        s.sane = d.reach(60.0f * kKmh) && s.sane;
        while (d.t < 1.5f) {
            DriveKeys k;
            k.right = k.hand = true;
            d.step(k);
        }
        s.hand = d.turned * kDeg;
        s.handLeft = lengthXZ(d.car.velocity()) / kKmh;
        s.sane = s.sane && d.sane;
    }
    for (float v = 20.0f; v <= 120.0f && v < s.top && slalom(kind, v); v += 5.0f) s.cones = v;
    return s;
}

int main() {
    const int cars = (int)CarKind::Count;
    std::vector<Sheet> s((size_t)cars);
    std::printf("every car, by the keys\n");
    for (int k = 0; k < cars; ++k) {
        s[(size_t)k] = measure((CarKind)k);
        check(s[(size_t)k].sane, nameOf((CarKind)k) + ": every run was driven to its end", s[(size_t)k].sane);
    }
    struct Column { const char* name; float Sheet::* v; int digits; };
    const std::vector<Column> tables[] = {
        { { "top after 40 s, km/h", &Sheet::top, 0 }, { "0-100, s", &Sheet::to100, 1 }, { "nose up, deg", &Sheet::squat, 1 },
          { "100-0, m", &Sheet::stop, 1 }, { "nose down, deg", &Sheet::dive, 1 }, { "off the line, m", &Sheet::stray, 2 },
          { "handbrake turn, deg", &Sheet::hand, 0 }, { "km/h left", &Sheet::handLeft, 0 }, { "slalom, km/h", &Sheet::cones, 0 } },
        { { "turns, deg/s", &Sheet::yaw, 1 }, { "half of it after, s", &Sheet::half, 2 }, { "overshoot, %", &Sheet::over, 0 },
          { "sideways, g", &Sheet::latG, 2 }, { "leans, deg", &Sheet::roll, 1 }, { "slides, deg", &Sheet::slide, 1 },
          { "tap: turned, deg", &Sheet::tap, 1 }, { "tap: deg/s", &Sheet::tapYaw, 1 },
          { "gas off: turns more, deg/s", &Sheet::lift, 1 }, { "gas off: slides, deg", &Sheet::liftSlide, 1 } } };
    for (const std::vector<Column>& t : tables) {
        std::printf("\n| car |");
        for (const Column& c : t) std::printf(" %s |", c.name);
        std::printf("\n|---|");
        for (size_t i = 0; i < t.size(); ++i) std::printf("---|");
        for (int k = 0; k < cars; ++k) {
            std::printf("\n| %s |", nameOf((CarKind)k).c_str());
            for (const Column& c : t) {
                const float v = s[(size_t)k].*c.v;
                if (std::isfinite(v)) std::printf(" %.*f |", c.digits, v); else std::printf(" - |");
            }
        }
        std::printf("\n");
    }
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
