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
#include <cstdlib>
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
        CarInput in = hands.update(dt, k, DriveSticks(), DriveSense::of(car));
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
    float dab = 0, dabSlide = 0;                    // a tenth of a second of the key at 100 km/h: degrees round, degrees of slide
    float brakeSlide = 0, brakeYaw = 0, gasSlide = 0, flick = 0;   // the brake, or all the gas, in a corner: degrees of slide, deg/s more
    float held = 0, least = 0, most = 0;            // a slide by the keys: s, and between which angles
    bool  sane = true;
};

// W or the brake, and whichever of A and D brings the tail to where the driver
// wants it: from the parking brake into a slide, and there for as long as it goes.
struct Drift { float held = 0, least = 90, most = 0, speed = 0; bool sane = true; };

static Drift holdSlide(CarKind kind, float dt) {
    Drift r;
    Drive d(kind, dt);
    r.sane = d.reach(65.0f * kKmh);
    const float want = 20.0f / kDeg;
    float slid = 0.0f, was = 0.0f;
    bool in = false;
    while (d.t < 9.0f && d.sane) {
        DriveKeys k;
        const float s = -d.car.driftAngle();              // + the tail out in a right turn
        const float ahead = s + 0.22f * (s - was) / dt;   // where it will be, by feel
        was = s;
        if (!in) {
            k.right = true;
            k.hand = d.t < 0.55f;
            k.ahead = d.t > 0.45f;
            in = s > 0.75f * want;
            if (d.t > 1.6f && !in) break;
        } else {
            k.right = ahead < want + 0.20f;
            k.left = ahead > want + 0.40f;
            k.ahead = ahead < want + 0.30f;
        }
        d.step(k);
        if (!in) continue;
        if (d.slide() < 8.0f || d.slide() > 60.0f || d.car.speed() < 3.0f) break;
        slid += dt;
        if (slid > 0.6f) { r.least = std::min(r.least, d.slide()); r.most = std::max(r.most, d.slide()); }
        r.speed = lengthXZ(d.car.velocity()) / kKmh;
        r.held = slid;
        if (slid >= 5.0f) break;
    }
    r.sane = r.sane && d.sane;
    return r;
}

// The parking brake and then right, left, right with the gas held down through all
// of it, and nothing but the gas after: the furthest the tail gets, degrees.
static float throwAbout(CarKind kind, bool mirror, float dt) {
    Drive d(kind, dt);
    if (!d.reach(65.0f * kKmh)) return kNever;
    float most = 0.0f;
    while (d.t < 6.7f && d.sane) {
        DriveKeys k;
        const bool one = d.t < 1.7f || (d.t >= 2.9f && d.t < 4.1f), other = d.t >= 1.7f && d.t < 2.9f;
        k.ahead = true;
        k.hand = d.t < 0.7f;
        k.right = mirror ? other : one;
        k.left = mirror ? one : other;
        d.step(k);
        most = std::max(most, d.slide());
    }
    return most;
}

struct Held { float round = 0, yaw = 0, peak = 0, half = 0, latG = 0, roll = 0, slide = 0; bool sane = true; };

// The run-up is the same at every frame rate, and so are the moments the driver
// looks at the needle: a gear apart or a W a tenth of a second later is another
// corner, and says nothing about the frame rate.
static Held holdKey(CarKind kind, bool right, float dt) {
    Held h;
    Drive d(kind);
    h.sane = d.reach(80.0f * kKmh);
    d.dt = dt;
    bool gas = false;
    int looked = -1;
    std::vector<float> yaw;
    float sum = 0.0f, g = 0.0f;
    int n = 0;
    while (d.t < 3.0f) {
        if (const int look = (int)(d.t * 15.0f + 0.01f); look != looked) { looked = look; gas = d.at(80.0f * kKmh).ahead; }
        DriveKeys k;
        k.ahead = gas;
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
    h.round = std::fabs(d.turned);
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
    if (!to100) s.dab = s.dabSlide = kNever;
    if (!to80) s.brakeSlide = s.brakeYaw = s.gasSlide = kNever;
    if (!to80) s.held = s.least = s.most = kNever;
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
        const Held poor = holdKey(kind, true, 1.0f / 15.0f), fast = holdKey(kind, true, 1.0f / 144.0f);
        s.sane = s.sane && h.sane && l.sane && slow.sane && poor.sane && fast.sane;
        check(std::fabs(l.yaw / h.yaw - 1.0f) < 0.02f, n + ": a left turn is the right one in a mirror, ratio", l.yaw / h.yaw);
        // How far round it got in the three seconds. The rate in the last of them
        // is printed beside it: a car at its limit swings a little, and a swing a
        // twentieth of a second later is a tenth of the rate and none of the corner.
        check(std::fabs(slow.round / h.round - 1.0f) < 0.05f, n + ": round as far at 30 frames a second, ratio", slow.round / h.round);
        check(std::fabs(fast.round / h.round - 1.0f) < 0.05f, n + ": and at 144, ratio", fast.round / h.round);
        check(std::fabs(poor.round / h.round - 1.0f) < 0.12f, n + ": and near it at 15, ratio", poor.round / h.round);
        std::printf("        the rate of the last second at 30, 144 and 15: %.3f %.3f %.3f\n", slow.yaw / h.yaw, fast.yaw / h.yaw, poor.yaw / h.yaw);
        const float slide = std::max(std::max(h.slide, slow.slide), std::max(poor.slide, fast.slide));
        const float roll = std::max(std::max(h.roll, slow.roll), std::max(poor.roll, fast.roll));
        check(slide < 40.0f, n + ": a held key does not spin it, degrees of slide", slide);
        check(roll < 9.0f, n + ": nor turn it over, degrees of lean", roll);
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
    if (to100) {
        Drive d(kind);
        s.sane = d.reach(100.0f * kKmh) && s.sane;
        while (d.t < 2.0f) {
            DriveKeys k = d.at(100.0f * kKmh);
            k.left = d.t < 0.095f;
            d.step(k);
            s.dabSlide = std::max(s.dabSlide, d.slide());
        }
        s.dab = -d.turned * kDeg;
        const float still = std::fabs(d.car.angularVel().y) * kDeg;
        check(s.dabSlide < 3.0f && s.dab > 0.3f && s.dab < 6.0f && still < 1.0f, n + ": a tap of A at 100 km/h turns it a little and leaves it calm, degrees", s.dab);
    }
    // The brake into the corner at 70 km/h, and W to the floor in one at 45: which
    // end lets go first is most of what a car is like.
    if (to80) {
        Drive d(kind);
        s.sane = d.reach(70.0f * kKmh) && s.sane;
        float before = 0.0f;
        while (d.t < 1.9f) {
            DriveKeys k = d.at(70.0f * kKmh);
            k.right = true;
            if (d.t >= 0.8f) { k.ahead = false; k.back = true; } else before = d.car.angularVel().y * kDeg;
            d.step(k);
            if (d.t < 0.8f || d.car.speed() < 4.0f) continue;
            s.brakeYaw = std::max(s.brakeYaw, d.car.angularVel().y * kDeg - before);
            s.brakeSlide = std::max(s.brakeSlide, d.slide());
        }
        s.sane = s.sane && d.sane;
    }
    if (to80) {
        Drive d(kind);
        s.sane = d.reach(45.0f * kKmh) && s.sane;
        while (d.t < 2.5f) {
            DriveKeys k;
            k.right = k.ahead = true;
            d.step(k);
            s.gasSlide = std::max(s.gasSlide, d.slide());
        }
        s.sane = s.sane && d.sane;
        check(s.brakeSlide < 40.0f && s.gasSlide < 40.0f, n + ": neither the brake nor the gas in a corner spins it, degrees", std::max(s.brakeSlide, s.gasSlide));
    }
    if (to80) {
        s.flick = std::max(throwAbout(kind, false, 1.0f / 60.0f), throwAbout(kind, true, 1.0f / 60.0f));
        check(!(s.flick >= 120.0f), n + ": thrown right, left and right on full gas it comes back, degrees", s.flick);
        const Drift d = holdSlide(kind, 1.0f / 60.0f);
        s.held = d.held; s.least = d.least; s.most = d.most;
        s.sane = s.sane && d.sane;
        if (Vehicle v; v.init(kind), !v.axle(0).driven && v.spec.mass < 3000.0f)
            check(d.held >= 5.0f, n + ": rear drive, and the keys hold a slide for five seconds", d.held);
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

// veh_handling [first [one past the last]]: some of the cars, to run it in parts.
int main(int argc, char** argv) {
    const int cars = (int)CarKind::Count;
    const int from = argc > 1 ? std::atoi(argv[1]) : 0, to = argc > 2 ? std::min(std::atoi(argv[2]), cars) : cars;
    std::vector<Sheet> s((size_t)cars);
    std::printf("every car, by the keys\n");
    for (int k = from; k < to; ++k) {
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
          { "gas off: turns more, deg/s", &Sheet::lift, 1 }, { "gas off: slides, deg", &Sheet::liftSlide, 1 } },
        { { "tap at 100: turned, deg", &Sheet::dab, 1 }, { "tap at 100: slides, deg", &Sheet::dabSlide, 1 },
          { "brake in a corner: turns more, deg/s", &Sheet::brakeYaw, 1 }, { "slides, deg", &Sheet::brakeSlide, 1 }, { "gas in a corner: slides, deg", &Sheet::gasSlide, 1 },
          { "slide by the keys, s", &Sheet::held, 1 }, { "from, deg", &Sheet::least, 0 }, { "to, deg", &Sheet::most, 0 },
          { "thrown right-left-right: slides, deg", &Sheet::flick, 0 } } };
    for (const std::vector<Column>& t : tables) {
        std::printf("\n| car |");
        for (const Column& c : t) std::printf(" %s |", c.name);
        std::printf("\n|---|");
        for (size_t i = 0; i < t.size(); ++i) std::printf("---|");
        for (int k = from; k < to; ++k) {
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
