// =============================================================================
//  bike.cpp - does a motorcycle stay up, go round, stop and fall as one does?
//
//  The three machines in assets/vehicles, ridden by CarInput alone at 15, 30,
//  60 and 144 frames a second. The figures of real ones they are held against,
//  and where those are printed, are in docs/vehicle/BIKE.md.
//
//    bike.exe --trace <machine> <what> [fps]     every tenth of a second of it
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\bike.cpp
//       src\vehicle\Bike.cpp src\vehicle\BikeWreck.cpp src\vehicle\VehicleDef.cpp src\vehicle\VehicleFile.cpp src\vehicle\Chassis.cpp
//       src\vehicle\Locators.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\Hull.cpp
//       src\phys\PhysMaterial.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /I src /Fobuild\tobj\ /Fe:build\bike.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include "../src/vehicle/Bike.h"
#include "../src/vehicle/BikeWreck.h"
#include "../src/vehicle/VehicleFile.h"

using namespace pm;

static int g_fail = 0;
static bool g_trace = false;

static void check(bool ok, const std::string& what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.4f\n", what.c_str(), got); ++g_fail; }
    else       std::printf("  ok    %-66s %.4f\n", what.c_str(), got);
}

static const char* kNames[3] = { "bike_sport", "bike_cruiser", "bike_scooter" };
static const float kRates[4] = { 15.0f, 30.0f, 60.0f, 144.0f };

static VehicleDef defOf(const char* name) {
    std::string err;
    VehicleDef d = vehicleNamed(name, err, "assets/vehicles");
    if (d.axles.empty()) std::printf("        %s\n", err.c_str());
    return d;
}

static Bike made(const char* name) {
    Bike b;
    b.init(defOf(name));
    return b;
}

// Rides it for so many seconds; `hands` is asked for the input every frame.
using Hands = std::function<CarInput(float t, const Bike& b)>;
static void ride(Bike& b, float seconds, float fps, const Hands& hands, const std::function<void(float t)>& seen = nullptr) {
    const int n = (int)std::lround(seconds * fps);
    float said = -1.0f;
    for (int i = 0; i < n; ++i) {
        const float t = (float)i / fps;
        const CarInput in = hands(t, b);
        b.update(1.0f / fps, in);
        if (seen) seen(t + 1.0f / fps);
        if (g_trace && t >= said + 0.0999f) {
            said = t;
            const WheelState &f = b.wheel(BikeFront), &r = b.wheel(BikeRear);
            std::printf("%6.2f  v %6.1f  lean %6.1f  bar %5.1f  nose %5.1f  yaw %5.2f | F %5.0f %5.3f sr %5.2f sa %5.1f | R %5.0f %5.3f sr %5.2f sa %5.1f | g%d %5.0f st%d fall%d x %.2f z %.2f\n", t, b.speed() * 3.6f,
                        b.lean() * RAD2DEG, b.barAngle() * RAD2DEG, b.pitch() * RAD2DEG, b.angularVel().y, f.load, f.compression, f.slipRatio, f.slipAngle * RAD2DEG,
                        r.load, r.compression, r.slipRatio, r.slipAngle * RAD2DEG, b.pt().gear(), b.pt().out().engineRpm, (int)b.state(), (int)b.fall(), b.position().x, b.position().z);
        }
    }
}

static CarInput keep(const Bike& b, float speed) {
    CarInput in;
    in.throttle = saturate(0.25f + 0.35f * (speed - b.speed()));
    return in;
}

static std::string at(const char* name, float fps, const char* what) {
    char s[160];
    std::snprintf(s, sizeof s, "%s at %.0f fps: %s", name + 5, fps, what);
    return s;
}

static void testMade() {
    std::printf("made of\n");
    for (const char* name : kNames) {
        const VehicleDef d = defOf(name);
        const std::vector<std::string> bad = checkVehicleDef(d);
        for (const std::string& s : bad) std::printf("        %s\n", s.c_str());
        check(!d.axles.empty() && bad.empty(), std::string(name) + " can be built", (double)bad.size());
        Bike b;
        check(b.init(d), "and is a motorcycle", 1);
        Vehicle car;
        check(!car.init(d), "and no car", 0);
        std::printf("        crank %.1f kW, combined %.0f kg\n", b.pt().engine().peakOutputKW(), b.spec.mass + b.spec.riderMass);
    }
    Bike b;
    check(!b.init(vehicleDef("hatch")), "a car is not a motorcycle", 0);
}

static CarInput none(float, const Bike&) { return CarInput(); }

// ------------------------------------------------------------- hands off -----
static void testStraight() {
    std::printf("straight on, nobody steering, half a minute at 60 km/h\n");
    const float v = 60.0f / 3.6f;
    for (const char* name : kNames)
        for (float fps : kRates) {
            Bike b = made(name);
            b.roll(Vec3(), 0.0f, v);
            float lean = 0.0f;
            ride(b, 30.0f, fps, [&](float, const Bike& k) { return keep(k, v); }, [&](float) { lean = std::max(lean, std::fabs(b.lean())); });
            check(b.state() == BikeState::Riding && lean < 0.5f * DEG2RAD, at(name, fps, "upright, deg"), lean * RAD2DEG);
            check(std::fabs(b.position().x) < 0.5f && std::fabs(b.position().z - 500.0f) < 25.0f, "and in its lane, m to the side", b.position().x);
        }
    std::printf("a gust and a nudge\n");
    for (const char* name : kNames) {
        Bike b = made(name);
        b.roll(Vec3(), 0.0f, v);
        ride(b, 1.0f, 60.0f, [&](float, const Bike& k) { return keep(k, v); });
        b.addImpulse(Vec3(0.5f * (b.spec.mass + b.spec.riderMass), 0, 0), b.position() + Vec3(0, 0.3f, 0));
        float lean = 0.0f;
        ride(b, 4.0f, 60.0f, [&](float, const Bike& k) { return keep(k, v); }, [&](float) { lean = std::max(lean, std::fabs(b.lean())); });
        check(b.state() == BikeState::Riding && lean > 1.0f * DEG2RAD && std::fabs(b.lean()) < 0.5f * DEG2RAD, at(name, 60, "half a metre a second from the side: leans, comes back"), lean * RAD2DEG);
    }
}

// --------------------------------------------------------------- corners -----
struct Corner { float lean = 0, formula = 0, radius = 0, v = 0; bool up = false; };
static Corner corner(const char* name, float v, float keys, float fps) {
    Bike b = made(name);
    b.roll(Vec3(), 0.0f, v);
    Corner c;
    int n = 0;
    ride(b, 9.0f, fps, [&](float t, const Bike& k) { CarInput in = keep(k, v); in.steer = t > 0.5f ? keys : 0.0f; return in; },
         [&](float t) {
             if (t < 5.0f) return;
             const float go = lengthXZ(b.velocity()), yaw = b.angularVel().y;
             c.lean += b.lean() * RAD2DEG;
             c.formula += std::atan(go * yaw / 9.81f) * RAD2DEG;
             c.radius += go / yaw;
             c.v += go;
             ++n;
         });
    c.lean /= n; c.formula /= n; c.radius /= n; c.v /= n;
    c.up = b.state() == BikeState::Riding;
    return c;
}

static void testCorners() {
    std::printf("steady corners: the lean and atan(v^2 / (r g))\n");
    for (const char* name : kNames)
        for (float kmh : { 30.0f, 50.0f, 80.0f })
            for (float keys : { 0.5f, 1.0f }) {
                const Corner r = corner(name, kmh / 3.6f, keys, 60.0f), l = corner(name, kmh / 3.6f, -keys, 60.0f);
                std::printf("        %-8s %2.0f km/h keys %.1f: r %.1f m, lean %.1f, by the formula %.1f\n", name + 5, r.v * 3.6f, keys, r.radius, r.lean, r.formula);
                check(r.up && std::fabs(r.lean - r.formula) < 3.0f, at(name, 60, "within three degrees of it"), r.lean - r.formula);
                check(l.up && std::fabs(r.lean + l.lean) < 0.05f && std::fabs(r.radius + l.radius) < 0.05f, "left as right", r.lean + l.lean);
            }
    for (const char* name : kNames) {
        const Corner a = corner(name, 14.0f, 0.7f, 60.0f);
        for (float fps : { 15.0f, 30.0f, 144.0f }) {
            const Corner c = corner(name, 14.0f, 0.7f, fps);
            check(c.up && std::fabs(c.lean - a.lean) < 1.0f, at(name, fps, "the same corner as at 60"), c.lean - a.lean);
        }
    }
    // The other way first.
    Bike b = made("bike_sport");
    b.roll(Vec3(), 0.0f, 20.0f);
    float left = 0.0f;
    ride(b, 0.6f, 60.0f, [](float, const Bike& k) { CarInput in = keep(k, 20.0f); in.steer = 1.0f; return in; }, [&](float) { left = std::min(left, b.barAngle()); });
    check(left < -0.2f * DEG2RAD && b.lean() > 0.2f, "to lean right the bars go left first, deg", left * RAD2DEG);
}

// ----------------------------------------------------------------- stops -----
static void testStops() {
    std::printf("to a stand, and off again\n");
    for (const char* name : kNames)
        for (float fps : kRates) {
            Bike b = made(name);
            b.roll(Vec3(), 0.0f, 11.0f);
            ride(b, 5.0f, fps, [](float, const Bike&) { CarInput in; in.brake = 0.6f; return in; });
            const Vec3 was = b.position();
            const bool foot = b.state() == BikeState::Foot && b.rider().foot > 0.99f;
            ride(b, 10.0f, fps, none);
            check(foot && b.state() == BikeState::Foot && std::fabs(b.lean()) < 6.0f * DEG2RAD, at(name, fps, "stands on a foot, deg"), b.lean() * RAD2DEG);
            check(length(b.position() - was) < 0.02f, "and stays where it is, m", length(b.position() - was));
            ride(b, 5.0f, fps, [](float, const Bike&) { CarInput in; in.throttle = 0.6f; return in; });
            check(b.state() == BikeState::Riding && b.speed() > 8.0f, "rides off", b.speed() * 3.6f);
        }
    for (const char* name : kNames) {
        Bike b = made(name);
        b.place(Vec3(3, 0, 4), 1.0f);
        ride(b, 20.0f, 30.0f, none);
        check(b.state() == BikeState::Stand && length(b.position() - Vec3(3, b.position().y, 4)) < 0.25f, at(name, 30, "on its stand, nobody on it, deg"), b.lean() * RAD2DEG);
        b.mount(true);
        ride(b, 2.0f, 30.0f, none);
        ride(b, 3.0f, 30.0f, [](float, const Bike&) { CarInput in; in.gearRequest = -1; return in; });
        check(b.state() != BikeState::Down && b.speed() < -0.4f, "is walked backwards", b.speed());
    }
}

// ------------------------------------------------- whatever the keys say -----
static float ridden(const char* name, float fps, const Vec3& from, unsigned seed, float seconds, Bike* out = nullptr) {
    Bike b = made(name);
    b.roll(from, 0.3f, 12.0f);
    unsigned s = seed * 7919u + 17u;
    CarInput in;
    float next = 0.0f, fell = -1.0f;
    ride(b, seconds, fps, [&](float t, const Bike&) {
        if (t >= next) {
            auto r = [&]() { s = s * 1664525u + 1013904223u; return (float)((s >> 8) & 0xFFFF) / 65535.0f; };
            next = t + 0.2f + 1.8f * r();
            const float turn = r(), go = r();
            in.steer = turn < 0.35f ? -1.0f : turn < 0.70f ? 1.0f : 0.0f;
            in.throttle = go < 0.6f ? 1.0f : 0.0f;
            in.brake = go > 0.75f ? 1.0f : 0.0f;
        }
        return in;
    }, [&](float t) { if (b.state() == BikeState::Down && fell < 0.0f) fell = t; });
    if (out) *out = b;
    return fell;
}

static void testKeepsUp() {
    std::printf("does not fall by itself: keys thrown at it for a minute, eight ways\n");
    for (const char* name : kNames)
        for (float fps : kRates) {
            int falls = 0;
            float first = 0.0f;
            for (unsigned k = 0; k < 8; ++k) { const float f = ridden(name, fps, Vec3(), k, 60.0f); if (f >= 0.0f) { ++falls; first = f; } }
            check(falls == 0, at(name, fps, "falls (last one at s below)"), falls);
            if (falls) std::printf("        at %.2f s\n", first);
        }
    std::printf("a kilometre from the origin\n");
    for (const char* name : kNames) {
        Bike near, far;
        const Vec3 off(1000.0f, 0.0f, -1000.0f);
        const float a = ridden(name, 60.0f, Vec3(), 3, 8.0f, &near), b = ridden(name, 60.0f, off, 3, 8.0f, &far);
        const float d = length(far.position() - off - near.position());
        check(a < 0.0f && b < 0.0f && d < 0.5f, at(name, 60, "the same ride there, m apart"), d);
        int falls = 0;
        for (unsigned k = 0; k < 4; ++k) falls += ridden(name, 30.0f, off, 10 + k, 60.0f) >= 0.0f;
        check(falls == 0, "falls there", falls);
    }
}

// ------------------------------------------------------- a car hits it -------
struct Struck { bool down = false; float speed = 0.0f, t = -1.0f; };
static Struck struck(const char* name, float bikeSpeed, float carKmh, float fps, float side) {
    Bike b = made(name);
    if (bikeSpeed > 0.0f) b.roll(Vec3(), 0.0f, bikeSpeed); else b.mount(true);
    ride(b, 1.0f, fps, [&](float, const Bike& k) { return bikeSpeed > 0.0f ? keep(k, bikeSpeed) : CarInput(); });
    // A car's front, two metres away at first, straight at its side.
    Vec3 car(b.position().x - side * 4.6f, 0.62f, b.position().z + bikeSpeed * 1.6f / std::max(carKmh / 3.6f, 0.1f));
    Vec3 vel(side * carKmh / 3.6f, 0, 0);
    const Quat rot = Quat::rotY(side * HALF_PI);
    Struck out;
    // The car has it, and has it still when it is down: a body in the world by then.
    StaticWorld ground;
    ground.build();
    PhysWorld world;
    world.init(&ground, 0);
    world.maxStepsPerFrame = 24;
    BikeWreck wreck;
    ride(b, 3.0f, fps, [&](float, const Bike& k) { return bikeSpeed > 0.0f ? keep(k, bikeSpeed) : CarInput(); }, [&](float t) {
        if (b.state() == BikeState::Down) {
            if (out.t < 0.0f) {
                out.t = t;
                out.down = b.fall() == BikeFall::Hit;
                wreck.take(world, b);
                RigidBody c;
                c.half = Vec3(0.9f, 0.45f, 2.2f);
                c.invMass = 1.0f / 1300.0f;
                c.invI = Vec3(1.0f / 2180.0f, 1.0f / 2450.0f, 1.0f / 440.0f);
                c.x = c.xp = car;
                c.q = c.qp = rot;
                c.v = vel;
                c.friction = 0.2f;
                world.rigids().addBody(c);
            }
            world.step(1.0f / fps);
            wreck.follow(1.0f / fps);
            out.speed = std::max(out.speed, b.velocity().x * side);
            return;
        }
        car += vel / fps;
        vel -= b.struckBy(car, rot, Vec3(0.9f, 0.45f, 2.2f), vel, 1300.0f) / 1300.0f;
    });
    return out;
}

static void testStruck() {
    std::printf("a car into its side\n");
    for (const char* name : kNames) {
        for (float fps : kRates)
            for (float side : { -1.0f, 1.0f }) {
                const Struck s = struck(name, 0.0f, 40.0f, fps, side), r = struck(name, 10.0f, 40.0f, fps, side);
                check(s.down && s.speed > 5.0f && s.speed < 18.0f, at(name, fps, "standing, 40 km/h: down, thrown at m/s"), s.speed);
                check(r.down && r.speed > 4.0f, "riding across its bows: down as well", r.speed);
            }
        const Struck s = struck(name, 0.0f, 2.5f, 60.0f, 1.0f);
        check(!s.down, at(name, 60, "a nudge at 2.5 km/h is stood"), s.speed);
    }
    for (const char* name : kNames) {
        std::vector<SolidBox> wall(1);
        wall[0].center = Vec3(0, 1.5f, 30);
        wall[0].half = Vec3(5, 1.5f, 0.5f);
        Bike b = made(name);
        b.setBlocks(&wall);
        b.roll(Vec3(), 0.0f, 12.0f);
        ride(b, 4.0f, 60.0f, none);
        Vec3 seat;
        const bool thrown = b.consumeThrown(seat);
        check(b.state() == BikeState::Down && b.fall() == BikeFall::Hit && thrown, at(name, 60, "into a wall at 43 km/h: down, the rider goes on at m/s"), seat.z);
        check(b.position().z < 29.5f, "and not through it", b.position().z);
    }
}

// ---------------------------------------------- what the real ones do --------
struct Figures { float to60 = 0, to96 = 0, to100 = 0, quarter = 0, trap = 0, top = 0, stop = 0; };
static float stopFrom(const char* name, float v) {
    Bike b = made(name);
    b.roll(Vec3(), 0.0f, v + 0.3f);
    float from = -1.0f, to = 0.0f;
    ride(b, 8.0f, 60.0f, [](float, const Bike&) { CarInput in; in.brake = 1.0f; return in; }, [&](float) {
        if (b.speed() <= v && from < 0.0f) from = b.position().z;
        if (b.speed() > 0.05f) to = b.position().z;
    });
    return b.state() == BikeState::Down ? 999.0f : to - from;
}
static Figures figures(const char* name, float stopV) {
    Bike b = made(name);
    b.mount(true);
    Figures f;
    float clock = -1.0f, start = 0.0f;
    ride(b, 1.0f, 144.0f, none);
    const float z0 = b.position().z;
    ride(b, 90.0f, 144.0f, [](float, const Bike&) { CarInput in; in.throttle = 1.0f; return in; }, [&](float t) {
        const float z = b.position().z - z0, v = b.speed();
        if (clock < 0.0f && z > 0.3048f) { clock = t; start = z; }       // the timing lights: a foot out
        if (clock < 0.0f) return;
        const float s = t - clock;
        if (!f.to60 && v >= 60.0f / 3.6f) f.to60 = s;
        if (!f.to96 && v >= 26.8224f) f.to96 = s;
        if (!f.to100 && v >= 100.0f / 3.6f) f.to100 = s;
        if (!f.quarter && z - start >= 402.336f) { f.quarter = s; f.trap = v * 3.6f; }
        f.top = std::max(f.top, v * 3.6f);
    });
    f.stop = stopFrom(name, stopV);
    return f;
}

static void near(float got, float real, float share, const char* what) {
    char s[120];
    std::snprintf(s, sizeof s, "%s, printed %.2f, within %.0f%%", what, real, share * 100.0f);
    check(std::fabs(got - real) <= share * real, s, got);
}

static void testFigures() {
    std::printf("against printed road tests (docs/vehicle/BIKE.md says whose)\n");
    const Figures s = figures("bike_sport", 26.8224f);
    near(s.to96, 3.0f, 0.10f, "sport: 0-60 mph, s");
    near(s.quarter, 10.67f, 0.05f, "sport: quarter mile, s");
    near(s.trap, 210.5f, 0.05f, "sport: at the end of it, km/h");
    near(s.top, 257.0f, 0.05f, "sport: top, km/h");
    near(s.stop, 37.3f, 0.10f, "sport: 60-0 mph, m");
    const Figures c = figures("bike_cruiser", 26.8224f);
    near(c.to96, 4.42f, 0.10f, "cruiser: 0-60 mph, s");
    near(c.quarter, 13.25f, 0.05f, "cruiser: quarter mile, s");
    near(c.stop, 43.4f, 0.10f, "cruiser: 60-0 mph, m");
    const Figures k = figures("bike_scooter", 60.0f / 3.6f);
    near(k.to60, 5.7f, 0.12f, "scooter: 0-60 km/h, s");
    near(k.to100, 16.9f, 0.10f, "scooter: 0-100 km/h, s");
    near(k.top, 115.8f, 0.05f, "scooter: top, km/h");
    near(k.stop, 20.3f, 0.10f, "scooter: 60-0 km/h, m");
}

// ---------------------------------------------------- up on one wheel --------
static void testAids() {
    std::printf("up on one wheel\n");
    for (int aids = 0; aids < 2; ++aids) {
        Bike b = made("bike_sport");
        b.spec.antiWheelie = b.spec.tcs = aids != 0;
        b.roll(Vec3(), 0.0f, 9.0f);
        float nose = 0.0f;
        ride(b, 4.0f, 60.0f, [](float, const Bike&) { CarInput in; in.throttle = 1.0f; return in; }, [&](float) { if (b.state() == BikeState::Riding) nose = std::max(nose, b.pitch()); });
        if (aids) check(b.state() == BikeState::Riding && nose < 14.0f * DEG2RAD, "full throttle in first, helped: stays down, deg", nose * RAD2DEG);
        else check(nose > 20.0f * DEG2RAD, "not helped: the front comes up, deg", nose * RAD2DEG);
    }
    {   // Held there by hand: that is a wheelie, and it comes down again.
        Bike b = made("bike_sport");
        b.spec.antiWheelie = false;
        b.roll(Vec3(), 0.0f, 10.0f);
        float up = 0.0f;
        ride(b, 6.0f, 60.0f, [](float t, const Bike& k) {
            CarInput in;
            const float rate = -dot(k.angularVel(), rotate(k.rotation(), Vec3(1, 0, 0)));
            in.throttle = t < 4.0f ? saturate(0.55f + 3.0f * (0.35f - k.pitch()) - 1.2f * rate) : 0.0f;
            return in; }, [&](float) { if (!b.wheel(BikeFront).contact) up += 1.0f / 60.0f; });
        check(b.state() == BikeState::Riding && up > 1.0f && b.wheel(BikeFront).contact, "a wheelie held on the throttle, s, and put down", up);
    }
    for (float fps : { 30.0f, 60.0f, 144.0f }) {        // the same on the front wheel, by the brake
        Bike b = made("bike_sport");
        b.spec.antiStoppie = b.spec.abs = false;
        b.roll(Vec3(), 0.0f, 20.0f);
        float up = 0.0f, most = 0.0f;
        ride(b, 6.0f, fps, [](float t, const Bike& k) {
            CarInput in;
            const float rate = dot(k.angularVel(), rotate(k.rotation(), Vec3(1, 0, 0)));
            in.brake = t < 0.5f ? 0.0f : k.speed() > 3.0f ? saturate(0.78f + 1.6f * (0.35f + k.pitch()) - 0.7f * rate) : 0.25f;
            return in; }, [&](float) { if (!b.wheel(BikeRear).contact) up += 1.0f / fps; most = std::max(most, -b.pitch()); });
        std::printf("        nose down %.1f deg at most\n", most * RAD2DEG);
        check(b.state() != BikeState::Down && up > 0.5f && b.wheel(BikeRear).contact, at("bike_sport", fps, "a stoppie held on the brake, s, and put down"), up);
    }
    for (int aids = 0; aids < 2; ++aids) {
        Bike b = made("bike_sport");
        b.spec.antiStoppie = b.spec.abs = aids != 0;
        b.roll(Vec3(), 0.0f, 22.0f);
        float nose = 0.0f;
        ride(b, 4.0f, 60.0f, [&](float, const Bike&) { CarInput in; in.brake = aids ? 1.0f : 0.85f; return in; }, [&](float) { if (b.state() != BikeState::Down) nose = std::min(nose, b.pitch()); });
        if (aids) check(b.state() == BikeState::Foot && nose > -12.0f * DEG2RAD, "everything on the brakes, helped: the rear stays low, deg", nose * RAD2DEG);
        else check(nose < -15.0f * DEG2RAD, "not helped: the rear comes up, deg", nose * RAD2DEG);
    }
    std::printf("the rear stepping out\n");
    for (const char* name : kNames) {
        Bike b = made(name);
        b.roll(Vec3(), 0.0f, 14.0f);
        float most = 0.0f, skid = 0.0f;
        ride(b, 6.0f, 60.0f, [](float t, const Bike&) { CarInput in; in.steer = t < 1.5f ? 0.25f : 0.0f; in.handbrake = t > 0.8f && t < 1.2f ? 1.0f : 0.0f; return in; },
             [&](float) { most = std::max(most, std::fabs(b.wheel(BikeRear).slipAngle)); skid = std::max(skid, b.wheel(BikeRear).skid); });
        check(b.state() != BikeState::Down && skid > 0.9f && most > 2.5f * DEG2RAD, at(name, 60, "locked for 0.4 s in a gentle bend: slides, stays up, deg"), most * RAD2DEG);
    }
}

// ----------------------------------------------------------------- falls -----
struct Fallen {
    BikeFall how = BikeFall::None;
    float v0 = 0, slid = 0, rest = -1, sparks = 0, low = 9, moved = 0, lean = 0, half = 0, again = 0;
    bool rides = false;
};
static Fallen fall(const char* name, float fps, const Vec3& from, const std::function<void(Bike&)>& set, const Hands& hands) {
    StaticWorld ground;
    ground.build();
    PhysWorld world;
    world.init(&ground, 0);
    world.maxStepsPerFrame = 24;
    Bike b = made(name);
    BikeWreck w;
    Fallen f;
    b.roll(from, 0.0f, 16.0f);
    if (set) set(b);
    float t = 0.0f;
    const float dt = 1.0f / fps;
    for (; t < 8.0f && b.state() != BikeState::Down; t += dt) b.update(dt, hands(t, b));
    f.how = b.fall();
    if (b.state() != BikeState::Down) return f;
    f.v0 = length(b.velocity());
    const Vec3 was = b.position();
    w.take(world, b);
    for (t = 0.0f; t < 14.0f; t += dt) {
        b.update(dt, CarInput());
        world.step(dt);
        w.follow(dt);
        for (const BikeWreck::Scrape& s : w.scrapes()) if (s.metal && length(s.vel) > 2.5f) f.sparks += dt;
        f.low = std::min(f.low, b.position().y);
        if (g_trace) { static float said = -1; if (t < said) said = -1; if (t > said + 0.1f) { said = t; std::printf("   %.2f  v %.2f w %.2f y %.2f lean %.0f nose %.0f scrapes %d\n", t, length(b.velocity()), length(b.angularVel()), b.position().y, b.lean() * RAD2DEG, b.pitch() * RAD2DEG, (int)w.scrapes().size()); } }
        if (w.resting() && f.rest < 0.0f && t > 0.5f) f.rest = t;
        if (!w.resting()) f.rest = -1.0f;
    }
    f.lean = b.lean();
    const Vec3 lies = b.position();
    f.slid = lengthXZ(lies - was);
    // Half way up, let go, and up again.
    for (int i = 1; i <= 30; ++i) w.lift((float)i / 60.0f);
    f.half = b.lean();
    w.letGo();
    for (int i = 0; i < 240; ++i) { world.step(1.0f / 60.0f); w.follow(1.0f / 60.0f); }
    f.again = b.lean();
    for (int i = 1; i <= 60; ++i) w.lift((float)i / 60.0f);
    f.moved = lengthXZ(b.position() - lies);
    b.mount(true);
    for (t = 0.0f; t < 6.0f; t += dt) b.update(dt, [&] { CarInput in; in.throttle = t > 1.0f ? 0.7f : 0.0f; return in; }());
    f.rides = b.state() == BikeState::Riding && b.speed() > 6.0f && !w.taken();
    return f;
}

static CarInput lowside(float t, const Bike&) {
    CarInput in;
    in.throttle = 0.2f;
    in.steer = 0.9f;
    in.handbrake = t > 1.6f ? 1.0f : 0.0f;
    return in;
}

static void testFalls() {
    std::printf("falls: down, along the road in sparks, still, and up again\n");
    for (const char* name : kNames)
        for (float fps : { 15.0f, 60.0f, 144.0f }) {
            const Fallen f = fall(name, fps, Vec3(), nullptr, lowside);
            check(f.how == BikeFall::LowSide, at(name, fps, "rear locked in a corner: a low side"), (double)(int)f.how);
            // v^2 / (2 mu g) with mu 0.35 .. 0.75, what is measured of machines on their sides.
            const float shortest = f.v0 * f.v0 / (2 * 9.81f * 0.75f), longest = f.v0 * f.v0 / (2 * 9.81f * 0.35f);
            check(f.slid > shortest * 0.85f && f.slid < longest, "slides, m", f.slid);
            check(f.sparks > 0.4f && f.rest > 0.0f && f.low > 0.10f && std::fabs(f.lean) > 0.9f, "sparks, then lies on its side, s", f.rest);
            check(std::fabs(f.half) > 0.2f && std::fabs(f.half) < 1.1f && std::fabs(f.again) > 0.9f, "half way up and let go it falls back, rad", f.again);
            check(f.rides && f.moved < 0.5f, "is picked up where it lies and rides off, m", f.moved);
        }
    {
        const Fallen f = fall("bike_sport", 60.0f, Vec3(1000, 0, 1000), nullptr, lowside);
        check(f.how == BikeFall::LowSide && f.rest > 0.0f && f.rides, "the same a kilometre away", f.slid);
    }
    for (const char* name : { "bike_sport", "bike_scooter" }) {
        // A dab is caught, too long lays it down, and in between the tyre bites
        // while it is sideways. The cruiser is too low and heavy to be thrown.
        const float keys = name == std::string("bike_sport") ? 0.7f : 0.5f;
        int caught = 0, over = 0, down = 0;
        for (float hold = 0.05f; hold < 0.8f; hold += 0.05f) {
            Bike b = made(name);
            b.roll(Vec3(), 0.0f, 16.0f);
            ride(b, 5.0f, 60.0f, [&](float t, const Bike&) { CarInput in; in.throttle = 0.2f; in.steer = keys; in.handbrake = t > 1.6f && t < 1.6f + hold ? 1.0f : 0.0f; return in; });
            ++(b.state() != BikeState::Down ? caught : b.fall() == BikeFall::HighSide ? over : down);
        }
        check(caught > 1 && over > 0 && down > 1, at(name, 60, "let go in mid slide: caught, a high side (how many), a low side"), over);
        const Fallen f = fall(name, 60.0f, Vec3(), nullptr, [&](float t, const Bike&) {
            CarInput in; in.throttle = 0.2f; in.steer = keys; in.handbrake = t > 1.6f && t < 1.86f - (keys < 0.6f ? 0.01f : 0.0f) ? 1.0f : 0.0f; return in; });
        check(f.how == BikeFall::HighSide ? f.rest > 0.0f && f.slid > 3.0f : f.how == BikeFall::LowSide, "and the wreck of it comes to rest, m", f.slid);
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "--falls")) {              // seconds ridden for every fall, at full lean and in all
        for (const char* name : kNames) {
            if (argc > 2 && std::strcmp(argv[2], name + 5)) continue;
            float t = 0.0f;
            int n = 0;
            for (unsigned k = 0; k < 40; ++k) { const float f = ridden(name, 60.0f, Vec3(), k, 60.0f); t += f < 0.0f ? 60.0f : f; n += f >= 0.0f; }
            std::printf("%s %d of 40 fell, %.0f s ridden; corners", name, n, t);
            for (float kmh : { 40.0f, 80.0f, 120.0f, 160.0f }) { const Corner c = corner(name, kmh / 3.6f, 1.0f, 60.0f); std::printf("  %.1f/%.1f", c.lean, c.formula); }
            std::printf("\n");
        }
        return 0;
    }
    if (argc > 1 && !std::strcmp(argv[1], "--rest")) {              // how it lies, on either side: what it is on, how high its wheels are
        for (const char* name : kNames)
            for (float side : { -1.0f, 1.0f }) {
                StaticWorld ground;
                ground.build();
                PhysWorld world;
                world.init(&ground, 0);
                Bike b = made(name);
                b.mount(false);
                BikeWreck w;
                b.drop();
                b.setBodyState(Vec3(0, 0.6f, 0), Quat::rotZ(-side * 1.2f), Vec3(), Vec3());
                w.take(world, b);
                std::vector<RigidContact> on;
                for (int i = 0; i < 240; ++i) { world.step(1.0f / 60.0f); w.follow(1.0f / 60.0f); if (!world.contacts().empty()) on = world.contacts(); }
                std::printf("%s %s: lean %.1f, wheels %.3f %.3f, on", name, side < 0 ? "left" : "right", b.lean() * RAD2DEG,
                            b.wheel(0).pos.y - b.def().axles[0].tyreRadius * std::cos(b.lean()) - 0.36f * b.def().axles[0].tyreWidth, b.wheel(1).pos.y - b.def().axles[1].tyreRadius * std::cos(b.lean()) - 0.36f * b.def().axles[1].tyreWidth);
                for (const RigidContact& c : on) {
                    const int p = std::max(c.pieceA, c.pieceB);
                    std::printf(" %s", p >= 1000 ? (p == 1000 ? "wheel_f" : "wheel_r") : p >= 0 ? b.def().parts[(size_t)p].name.c_str() : "?");
                }
                std::printf("\n");
            }
        return 0;
    }
    if (argc > 1 && !std::strcmp(argv[1], "--high")) {              // which fall for which keys and how long on the lever
        for (const char* name : kNames)
            for (float keys = 0.3f; keys < 1.0f; keys += 0.1f) {
                std::printf("%s keys %.1f: ", name, keys);
                for (float hold = 0.05f; hold < 0.8f; hold += 0.05f) {
                    Bike b = made(name);
                    b.roll(Vec3(), 0.0f, 16.0f);
                    ride(b, 5.0f, 60.0f, [&](float t, const Bike&) { CarInput in; in.throttle = 0.2f; in.steer = keys; in.handbrake = t > 1.6f && t < 1.6f + hold ? 1.0f : 0.0f; return in; });
                    std::printf("%c", ".LHOXD"[(int)b.fall()]);
                }
                std::printf("\n");
            }
        return 0;
    }
    if (argc > 3 && !std::strcmp(argv[1], "--trace")) {
        g_trace = true;
        const std::string what = argv[3];
        const float fps = argc > 4 ? (float)std::atof(argv[4]) : 60.0f;
        Bike b = made(argv[2]);
        if (what == "straight") { b.roll(Vec3(), 0.0f, 60.0f / 3.6f); ride(b, 10.0f, fps, [](float, const Bike& k) { return keep(k, 60.0f / 3.6f); }); }
        if (what == "stand") { ride(b, 1.0f, fps, [](float, const Bike&) { return CarInput(); }); b.mount(true); ride(b, 4.0f, fps, [](float, const Bike&) { return CarInput(); }); }
        if (what == "turn") { b.roll(Vec3(), 0.0f, 15.0f); ride(b, 8.0f, fps, [](float t, const Bike& k) { CarInput in = keep(k, 15.0f); in.steer = t > 1.0f ? 0.7f : 0.0f; return in; }); }
        if (what == "go") { b.mount(true); ride(b, 25.0f, fps, [](float t, const Bike&) { CarInput in; in.throttle = t > 0.5f ? 1.0f : 0.0f; return in; }); }
        if (what == "stop") { b.roll(Vec3(), 0.0f, 100.0f / 3.6f); ride(b, 6.0f, fps, [](float t, const Bike&) { CarInput in; in.brake = t > 0.5f ? 1.0f : 0.0f; return in; }); }
        if (what == "slow") { b.mount(true); ride(b, 12.0f, fps, [](float t, const Bike& k) { CarInput in = keep(k, 3.0f); in.throttle *= 0.5f; in.steer = t > 3.0f ? 1.0f : 0.0f; return in; }); }
        if (what == "slide") { b.roll(Vec3(), 0.0f, 16.0f); const float hold = argc > 5 ? (float)std::atof(argv[5]) : 0.7f; ride(b, 6.0f, fps, [hold](float t, const Bike&) { CarInput in; in.throttle = 0.2f; in.steer = 0.9f; in.handbrake = t > 1.6f && t < 1.6f + hold ? 1.0f : 0.0f; return in; }); }
        if (what == "keys") ridden(argv[2], fps, Vec3(), argc > 5 ? (unsigned)std::atoi(argv[5]) : 0u, 60.0f);
        if (what == "corner") corner(argv[2], argc > 5 ? (float)std::atof(argv[5]) / 3.6f : 14.0f, 1.0f, fps);
        return 0;
    }
    testMade();
    testStraight();
    testCorners();
    testStops();
    testKeepsUp();
    testStruck();
    testFigures();
    testAids();
    testFalls();
    std::printf("\n%s: %d failed\n", g_fail ? "FAIL" : "ok", g_fail);
    return g_fail ? 1 : 0;
}
