// =============================================================================
//  veh_running.cpp - the running gear of anything on two to twelve wheels.
//
//  vehicle_chassis asks whether a car behaves like a car. This asks whether a
//  4.7 t box truck, a 26 t three-axle rigid, a 12 m bus and a 40 t tractor with
//  its trailer behave like those, against figures measured on real ones:
//
//    [1] a road test of a 420 hp 4x2 tractor at 40 tonnes, Commercial Motor,
//        8 October 2020: 0-80 km/h 54.8 s, 48-80 km/h 35.0 s, 32-64 km/h 18.0 s
//        https://www.volvotrucks.co.uk/content/dam/volvo-trucks/markets/uk/home/CMO_081020_VOLVO%20ROADTEST.pdf
//    [2] C. Winkler, "Rollover of heavy commercial vehicles", UMTRI 1999: a
//        laden heavy truck rolls over well below 0.5 g, a car slides first
//        https://deepblue.lib.umich.edu/items/706edf3c-066d-4eea-ac0f-f73f71ff1d28/full
//    [3] UNECE R13, trucks and buses from 60 km/h: s <= 0.15 v + v^2/130 =
//        36.7 m, mean fully developed deceleration >= 5.0 m/s^2; three quarters
//        of the brake force within 0.6 s of the pedal; type IIA, a 7% descent
//        at 30 km/h held without the wheel brakes; parking brake on 18% alone,
//        on 12% with a trailer
//    [4] Directive 97/27/EC: a full circle between radii of 12.5 and 5.3 m;
//        starting on a 12% grade at full train weight
//    [5] a laden 80,000 lb van semi-trailer rolls over at 0.36 g: FHWA, Western
//        Uniformity Scenario Analysis, 2004
//        https://www.fhwa.dot.gov/policy/otps/truck/wusr/fig07_2desc.cfm
//    [3] and [4] are quoted from memory, not from the page.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_running.cpp
//        src\vehicle\Chassis.cpp src\vehicle\Coupling.cpp src\vehicle\VehicleDef.cpp
//        src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /Fobuild\tobj\ /Fe:build\veh_running.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "../src/vehicle/Coupling.h"
#include "veh_defs.h"

using namespace pm;
using namespace vehdefs;

static int g_fail = 0;
static const float DT = 1.0f / 120.0f;
static const float G = 9.81f;

static void check(bool ok, const char* what, double got, const char* want) {
    std::printf("  %s  %-62s %8.3f   (%s)\n", ok ? "ok  " : "FAIL", what, got, want);
    if (!ok) ++g_fail;
}
static void note(const char* what, double got, const char* about) { std::printf("  ..    %-62s %8.3f   (%s)\n", what, got, about); }

// ------------------------------------------------------------ the machines --
// A vehicle, or a tractor with its trailer: driven the same way.
struct Machine {
    Vehicle a, b;
    Coupling c;
    bool two = false;
    explicit Machine(CarKind k) { a.init(k); a.place(Vec3(), 0.0f); }
    explicit Machine(VehicleDef d, float cargo = 0.0f) { d.cargo = cargo; ok = a.init(d); }
    Machine(VehicleDef d, VehicleDef t, float cargo) { t.cargo = cargo; ok = a.init(d) && b.init(t) && c.join(a, b); two = true; }
    bool ok = true;

    void place(float angle = 0.0f) { if (two) c.place(Vec3(), 0.0f, angle); else a.place(Vec3(), 0.0f); }
    void step(const CarInput& in) { if (two) c.update(DT, in); else a.update(DT, in); }
    void surface(Vehicle::GroundHeightFn fn) { a.setGroundHeightFn(fn, nullptr); b.setGroundHeightFn(fn, nullptr); }
    void grip(float g) { a.setGrip(g); b.setGrip(g); }
    float v() const { return lengthXZ(a.velocity()); }
    float kmh() const { return v() * 3.6f; }
    // The part that tips first and slides first is the last one.
    Vehicle& tail() { return two ? b : a; }
    bool sane() const {
        const Vec3 p = a.position(), q = b.position();
        return std::isfinite(p.x + p.y + p.z) && std::isfinite(q.x + q.y + q.z) && std::fabs(p.y) < 400.0f;
    }
};

static void shift(Vehicle& v, CarInput& in) {
    if (v.pt().gear() == 0) { in.gearRequest = 1; return; }
    if (v.pt().spec().gearbox.automatic) return;
    const float top = v.pt().spec().engine.limiterRpm;
    if (v.out().engineRpm > 0.9f * top && v.pt().gear() < v.pt().gearCount()) in.shiftUp = true;
    else if (v.out().engineRpm < 0.2f * top && v.pt().gear() > 1) in.shiftDown = true;
}
static void hold(Machine& m, CarInput& in, float kmh) {
    const float e = kmh / 3.6f - m.v();
    in.throttle = clampf(0.6f * e + 0.12f, 0.0f, 1.0f);
    if (e < -1.0f) in.brake = clampf(-0.15f * e, 0.0f, 0.4f);
}
static bool upTo(Machine& m, float kmh, float within = 200.0f) {
    m.place();
    for (float t = 0.0f; t < within; t += DT) {
        if (m.kmh() >= kmh) return true;
        CarInput in;
        in.throttle = 1.0f;
        shift(m.a, in);
        m.step(in);
    }
    return false;
}

static float g_grade = 0.0f;       // rise over run, from z = 0 on
static float slope(void*, float, float z) { return g_grade * z; }

// ------------------------------------------------------------ 1. the cars ---
// They were tuned before any of this: a hundred km/h, back to a stop and a
// slalom, to the numbers printed on the day the axles became six.
static void testCars() {
    std::printf("the seven cars, from their kind and from their def, against what they did before\n");
    struct Was { CarKind k; float t100, stop; };
    const Was was[] = {
        { CarKind::Hatchback, 10.8916f, 42.5491028f },
        { CarKind::HotHatch, 7.54164f, 41.7439117f },
        { CarKind::Sports, 5.10834f, 39.2445068f },
        { CarKind::Muscle, 7.15831f, 42.7624359f },
        { CarKind::Rally, 6.57499f, 41.1278152f },
        { CarKind::Van, 9.24161f, 47.0163116f },
        { CarKind::EV, 9.03328f, 41.0095673f },
    };
    double worst = 0.0;
    for (const Was& w : was) for (int def = 0; def < 2; ++def) {
        Vehicle v;
        if (def) v.init(vehicleDefOf(w.k)); else v.init(w.k);
        v.place(Vec3(), 0.0f);
        float t = 0.0f;
        for (bool done = false; t < 40.0f && !done; t += done ? 0.0f : DT) {
            CarInput in; in.throttle = 1.0f;
            if (v.pt().gear() == 0) in.gearRequest = 1;
            else if (!v.pt().spec().gearbox.automatic) {
                if (v.out().engineRpm > 0.9f * v.pt().engine().spec().limiterRpm && v.pt().gear() < v.pt().gearCount()) in.shiftUp = true;
                else if (v.out().engineRpm < 1250.0f && v.pt().gear() > 1) in.shiftDown = true;
            }
            v.update(DT, in);
            done = v.speedKmh() >= 100.0f;
        }
        const Vec3 p = v.position();
        for (float s = 0.0f; s < 15.0f && v.speedKmh() > 1.0f; s += DT) { CarInput in; in.brake = in.clutch = 1.0f; v.update(DT, in); }
        const float s = lengthXZ(v.position() - p);
        worst = std::fmax(worst, std::fmax(std::fabs(t / w.t100 - 1.0), std::fabs(s / w.stop - 1.0)) * 100.0);
    }
    check(worst < 0.1, "0-100 and 100-0 moved by, %", worst, "< 0.1");
}

// ---------------------------------------------------------- 2. axle loads ---
static void testLoads() {
    std::printf("\nstatic axle loads\n");
    struct L { const char* n; VehicleDef d; float cargo; };
    const L all[] = { { "box truck", vehicleDef("box_truck"), 2800.0f }, { "26 t rigid", vehicleDef("tipper"), 13900.0f }, { "6x4 tractor", vehicleDef("tractor"), 0.0f },
                      { "4x2 tractor", tractor42(), 0.0f }, { "bus", vehicleDef("bus"), 6000.0f } };
    for (const L& l : all) for (int full = 0; full < (l.cargo > 0.0f ? 2 : 1); ++full) {
        Machine m(l.d, full ? l.cargo : 0.0f);
        char what[96];
        for (int i = 0; i < 480; ++i) { CarInput in; in.brake = 1.0f; m.step(in); }
        float sum = 0.0f, err = 0.0f, over = 0.0f;
        for (int a = 0; a < m.a.axleCount(); ++a) {
            const float kg = (m.a.wheel(2 * a).load + m.a.wheel(2 * a + 1).load) / G;
            sum += kg;
            err = std::fmax(err, std::fabs(kg / l.d.axles[(size_t)a].load - 1.0f));
            over = std::fmax(over, kg / l.d.axles[(size_t)a].ratedLoad);
        }
        std::snprintf(what, sizeof what, "%s %s: stands with its own weight, off by %%", l.n, full ? "laden" : "empty");
        check(m.ok && std::fabs(sum / m.a.spec.mass - 1.0f) < 0.005f, what, 100.0 * (sum / m.a.spec.mass - 1.0f), "< 0.5");
        if (!full) { std::snprintf(what, sizeof what, "%s empty: worst axle against its plate, %%", l.n); check(err < 0.03f, what, 100.0 * err, "< 3"); }
        else { std::snprintf(what, sizeof what, "%s laden: fullest axle, of what it is rated for", l.n); check(over < 1.0f, what, over, "< 1"); }
    }
    // The published combination: 7 t trailer, 25.9 t on board, tractor plated
    // 8 t in front and 11.5 t behind, the trailer's three for 24 t together.
    Machine m(tractor42(), vehicleDef("semi_trailer"), 25680.0f);
    for (int i = 0; i < 480; ++i) { CarInput in; in.brake = 1.0f; m.step(in); }
    auto axle = [](const Vehicle& v, int a) { return (v.wheel(2 * a).load + v.wheel(2 * a + 1).load) / G / 1000.0f; };
    const float bogie = axle(m.b, 0) + axle(m.b, 1) + axle(m.b, 2);
    check(axle(m.a, 0) < 8.0f && axle(m.a, 0) > 6.0f, "40 t rig: steer axle, t", axle(m.a, 0), "6 - 8");
    check(axle(m.a, 1) < 11.5f && axle(m.a, 1) > 9.0f, "40 t rig: drive axle, t", axle(m.a, 1), "9 - 11.5");
    check(bogie < 24.0f && bogie > 20.0f, "40 t rig: trailer's three, t", bogie, "20 - 24");
    check(std::fabs(axle(m.a, 0) + axle(m.a, 1) + bogie - 40.0f) < 0.2f, "40 t rig: all of it, t", axle(m.a, 0) + axle(m.a, 1) + bogie, "40");
    check(m.c.gap() < 0.005f, "40 t rig: pin out of the plate, m", m.c.gap(), "< 0.005");
}

// A 6 cm plank under one axle of each bogie: how unevenly its axles press.
static float g_plank = 0.0f;
static float plank(void*, float, float z) { return std::fabs(z - g_plank) < 0.45f ? 0.06f : 0.0f; }
static void testBogies() {
    std::printf("\nload sharing, one axle of the bogie on a 6 cm plank\n");
    struct B { const char* n; VehicleDef d; float cargo; int first, count; };
    const B all[] = { { "tandem on a balancer (26 t rigid)", vehicleDef("tipper"), 13900.0f, 1, 2 }, { "tandem on air (6x4 tractor)", vehicleDef("tractor"), 0.0f, 1, 2 } };
    auto most = [](const Vehicle& v, int first, int count) {
        float top = 0.0f, sum = 0.0f;
        for (int a = first; a < first + count; ++a) { const float f = v.wheel(2 * a).load + v.wheel(2 * a + 1).load; top = std::fmax(top, f); sum += f; }
        return top * (float)count / std::fmax(sum, 1.0f);
    };
    for (const B& b : all) {
        Machine m(b.d, b.cargo);
        g_plank = m.a.axle(b.first).z;
        m.surface(plank);
        for (int i = 0; i < 960; ++i) { CarInput in; in.brake = in.handbrake = 1.0f; m.step(in); }
        const float k = most(m.a, b.first, b.count);
        check(k < 1.10f, b.n, k, "heaviest axle / mean, < 1.10");
    }
    Machine m(tractor42(), vehicleDef("semi_trailer"), 25680.0f);
    g_plank = m.b.position().z + m.b.axle(1).z;
    m.surface(plank);
    for (int i = 0; i < 960; ++i) { CarInput in; in.brake = in.handbrake = 1.0f; m.step(in); }
    const float k = most(m.b, 0, 3);
    check(k < 1.10f, "tridem on air (semi-trailer)", k, "heaviest axle / mean, < 1.10");
}

// ------------------------------------------------------- 3. going forward ---
static void testPower() {
    std::printf("\nspeed and grades\n");
    {   // the road test, on its own numbers
        Machine m(tractor42(), vehicleDef("semi_trailer"), 25680.0f);
        m.place();
        float t = 0.0f, at[4] = { -1, -1, -1, -1 };
        const float mark[4] = { 32.0f, 48.0f, 64.0f, 80.0f };
        for (; t < 150.0f && at[3] < 0.0f; t += DT) {
            CarInput in; in.throttle = 1.0f;
            shift(m.a, in); m.step(in);
            for (int k = 0; k < 4; ++k) if (at[k] < 0.0f && m.kmh() >= mark[k]) at[k] = t;
        }
        check(std::fabs(at[3] / 54.8f - 1.0f) < 0.10f, "40 t, 420 hp: 0-80 km/h, s", at[3], "54.8 on the road, within 10%");
        check(std::fabs((at[3] - at[1]) / 35.0f - 1.0f) < 0.10f, "40 t, 420 hp: 48-80 km/h, s", at[3] - at[1], "35.0 on the road, within 10%");
        note("40 t, 420 hp: 32-64 km/h, s", at[2] - at[0], "18.0 on the road: all 309 kW with no time to shift");
    }
    struct P { const char* n; std::unique_ptr<Machine> m; float lo60, hi60, loTop, hiTop, grade; };
    std::vector<P> all;
    // 0-60 and top speed: the class' range. Grades: [4] for the heavy ones; a
    // light truck is asked for the 20% of its data sheets.
    all.push_back({ "box truck laden", std::make_unique<Machine>(vehicleDef("box_truck"), 2800.0f), 11.0f, 20.0f, 105.0f, 145.0f, 0.20f });
    all.push_back({ "26 t rigid laden", std::make_unique<Machine>(vehicleDef("tipper"), 13900.0f), 20.0f, 35.0f, 90.0f, 130.0f, 0.12f });
    all.push_back({ "bus laden", std::make_unique<Machine>(vehicleDef("bus"), 6000.0f), 14.0f, 25.0f, 75.0f, 120.0f, 0.12f });
    all.push_back({ "6x4 rig, 40 t", std::make_unique<Machine>(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f), 20.0f, 40.0f, 90.0f, 140.0f, 0.12f });
    for (P& p : all) {
        Machine& m = *p.m;
        char what[96];
        m.place();
        float t = 0.0f, t60 = -1.0f;
        for (; t < 240.0f; t += DT) {
            CarInput in; in.throttle = 1.0f;
            shift(m.a, in); m.step(in);
            if (t60 < 0.0f && m.kmh() >= 60.0f) t60 = t;
        }
        const float top = m.kmh();
        char want[48];
        std::snprintf(what, sizeof what, "%s: 0-60 km/h, s", p.n); std::snprintf(want, sizeof want, "%g - %g", p.lo60, p.hi60);
        check(t60 > p.lo60 && t60 < p.hi60, what, t60, want);
        std::snprintf(what, sizeof what, "%s: flat out after four minutes, km/h", p.n); std::snprintf(want, sizeof want, "%g - %g", p.loTop, p.hiTop);
        check(top > p.loTop && top < p.hiTop, what, top, want);
        // Stand on the grade on the parking brake, then pull away up it.
        const float park = m.two ? 0.12f : 0.18f;
        g_grade = park;
        m.surface(slope);
        m.place();
        for (int i = 0; i < 360; ++i) { CarInput in; in.brake = 1.0f; in.handbrake = 1.0f; m.step(in); }
        const Vec3 parked = m.a.position();
        for (int i = 0; i < 1200; ++i) { CarInput in; in.handbrake = 1.0f; m.step(in); }
        std::snprintf(what, sizeof what, "%s: rolls on %.0f%% on the parking brake in 10 s, m", p.n, 100.0f * park);
        check(length(m.a.position() - parked) < 0.05f, what, length(m.a.position() - parked), "< 0.05");
        g_grade = p.grade;
        m.place();
        for (int i = 0; i < 360; ++i) { CarInput in; in.brake = 1.0f; in.handbrake = 1.0f; m.step(in); }
        const float z0 = m.a.position().z;
        float back = 0.0f;
        for (int i = 0; i < 2400; ++i) {
            CarInput in; in.throttle = 1.0f; in.handbrake = i < 60 ? 1.0f : 0.0f;
            shift(m.a, in); m.step(in);
            back = std::fmin(back, m.a.position().z - z0);
        }
        std::snprintf(what, sizeof what, "%s: pulls away up %.0f%%, km/h after 20 s", p.n, 100.0f * p.grade);
        check(m.kmh() > 5.0f && back > -0.5f, what, m.kmh(), "> 5, and rolls back under 0.5 m");
        m.surface(nullptr);
    }
    {   // 7% down at 30 km/h on the engine brake alone
        Machine m(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f);
        upTo(m, 30.0f);
        g_grade = -0.07f;
        m.surface(slope);
        const Vec3 p = m.a.position();
        m.place();
        for (int i = 0; i < 120; ++i) { CarInput in; in.brake = 1.0f; m.step(in); }
        float t = 0.0f, most = 0.0f, rpm = 0.0f;
        while (m.kmh() < 30.0f && t < 30.0f) { CarInput in; in.throttle = 0.3f; shift(m.a, in); m.step(in); t += DT; }
        for (t = 0.0f; t < 90.0f; t += DT) {
            CarInput in; in.engineBrake = 1.0f; shift(m.a, in); m.step(in);
            most = std::fmax(most, m.kmh()); rpm = std::fmax(rpm, m.a.out().engineRpm);
        }
        (void)p;
        check(most < 40.0f, "6x4 rig, 40 t: 7% down on the engine brake, fastest, km/h", most, "< 40 from 30");
        check(rpm < m.a.pt().spec().engine.redlineRpm, "... its engine's highest speed, rpm", rpm, "under the redline");
        m.surface(nullptr);
    }
}

// -------------------------------------------------------------- 4. brakes ---
struct Stop { float metres = 0.0f, mfdd = 0.0f, yaw = 0.0f, bend = 0.0f, v0 = 0.0f, build = -1.0f; bool sane = true; };
static Stop brakeFrom(Machine& m, float kmh, bool abs = true, float steer = 0.0f) {
    Stop r;
    upTo(m, kmh);
    m.a.setAbs(abs); m.b.setAbs(abs);
    for (float t = 0.0f; steer != 0.0f && t < 1.0f; t += DT) { CarInput in; in.steer = steer; hold(m, in, kmh); m.step(in); }
    const Vec3 p = m.a.position();
    const float yaw0 = std::atan2(m.a.forward().x, m.a.forward().z);
    r.v0 = m.v();
    float s8 = 0.0f, s1 = 0.0f, path = 0.0f;
    for (float t = 0.0f; t < 40.0f && m.v() > 0.15f; t += DT) {
        CarInput in; in.brake = 1.0f; in.steer = steer; m.step(in);
        path += m.v() * DT;
        if (m.v() > 0.8f * r.v0) s8 = path;
        if (m.v() > 0.1f * r.v0) s1 = path;
        if (r.build < 0.0f && m.tail().brakePressure() >= 0.75f) r.build = t;
        if (m.two) r.bend = std::fmax(r.bend, std::fabs(m.c.angle()));
        r.sane = r.sane && m.sane();
    }
    r.metres = path;
    r.mfdd = 0.63f * r.v0 * r.v0 / (2.0f * std::fmax(s1 - s8, 0.01f));
    r.yaw = std::fabs(wrapPi(std::atan2(m.a.forward().x, m.a.forward().z) - yaw0)) * RAD2DEG;
    (void)p;
    return r;
}
static void testBrakes() {
    std::printf("\nstopping from 60 km/h on a dry road\n");
    struct B { const char* n; std::unique_ptr<Machine> m; };
    std::vector<B> all;
    all.push_back({ "box truck empty", std::make_unique<Machine>(vehicleDef("box_truck")) });
    all.push_back({ "box truck laden", std::make_unique<Machine>(vehicleDef("box_truck"), 2800.0f) });
    all.push_back({ "26 t rigid empty", std::make_unique<Machine>(vehicleDef("tipper")) });
    all.push_back({ "26 t rigid laden", std::make_unique<Machine>(vehicleDef("tipper"), 13900.0f) });
    all.push_back({ "bus empty", std::make_unique<Machine>(vehicleDef("bus")) });
    all.push_back({ "bus laden", std::make_unique<Machine>(vehicleDef("bus"), 6000.0f) });
    all.push_back({ "6x4 tractor alone", std::make_unique<Machine>(vehicleDef("tractor")) });
    all.push_back({ "6x4 rig empty", std::make_unique<Machine>(vehicleDef("tractor"), vehicleDef("semi_trailer"), 0.0f) });
    all.push_back({ "6x4 rig, 40 t", std::make_unique<Machine>(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f) });
    for (B& b : all) {
        const Stop s = brakeFrom(*b.m, 60.0f);
        const float v = s.v0 * 3.6f;
        char what[96];
        std::snprintf(what, sizeof what, "%s: metres (%.2f m/s2, pressure in %.2f s)", b.n, s.mfdd, s.build);
        check(s.sane && s.metres < 0.15f * v + v * v / 130.0f && s.mfdd > 5.0f && s.mfdd < G && s.build < 0.6f && s.yaw < 2.0f && s.bend < 0.05f,
              what, s.metres, "< 36.7, over 5 m/s2, straight");
    }
}

// ------------------------------------------------------------- 5. turning ---
struct Swept { float out = 0.0f, in = 1e9f, bend = 0.0f; };
// A full circle from the straight, a point of the first vehicle (def axes)
// kept on `radius`.
static Swept sweep(Machine& m, float radius, const Vec3& lead) {
    Swept r;
    m.place();
    auto at = [](const Vehicle& v, float x, float z) {
        const VehicleDef& e = *v.def();
        const Vec3 p = v.position() + rotate(v.rotation(), e.toBody(Vec3(x, 0.0f, z)));
        return Vec3(p.x, 0.0f, p.z);
    };
    // It starts on the circle, heading along it: the centre is abeam.
    const Vec3 c = at(m.a, lead.x, lead.z) + Vec3(radius, 0.0f, 0.0f);
    float turned = 0.0f, was = 0.0f, lock = 0.0f;
    for (float t = 0.0f; t < 200.0f && turned < TWO_PI; t += DT) {
        const Vec3 nose = at(m.a, lead.x, lead.z);
        const float off = lengthXZ(nose - c) - radius;
        // The corner's own velocity against the tangent leads the correction.
        const Vec3 out = (nose - c) * (1.0f / std::fmax(lengthXZ(nose - c), 0.1f));
        const Vec3 vn = m.a.velocity() + cross(m.a.angularVel(), nose - m.a.position());
        lock = clampf(lock + (1.5f * off + 3.0f * (vn.x * out.x + vn.z * out.z)) * DT, 0.0f, 1.0f);
        CarInput in; in.steer = clampf(lock + 0.8f * off, 0.0f, 1.0f);
        hold(m, in, 6.0f);
        shift(m.a, in);
        m.step(in);
        const float a = std::atan2(nose.x - c.x, nose.z - c.z);
        if (t > 0.0f) turned += std::fabs(wrapPi(a - was));
        was = a;
        auto edges = [&](const Vehicle& v) {
            const VehicleDef& e = *v.def();
            for (float z = e.zFront - e.length; z <= e.zFront; z += 0.1f) for (float x = -0.5f; x < 1.0f; x += 1.0f) {
                const float q = lengthXZ(at(v, x * e.width, z) - c);
                r.in = std::fmin(r.in, q);
                if (turned > 0.5f * PI) r.out = std::fmax(r.out, q);
            }
        };
        edges(m.a);
        if (m.two) { edges(m.b); r.bend = std::fmax(r.bend, std::fabs(m.c.angle())); }
    }
    return r;
}
static Vec3 corner(const Machine& m) { const VehicleDef& d = *m.a.def(); return Vec3(-0.5f * d.width, 0.0f, d.zFront); }
// Kerb to kerb at full lock, m across.
static float lockCircle(Machine m) {
    m.place();
    Vec3 lo(1e9f), hi(-1e9f);
    for (float t = 0.0f; t < 90.0f; t += DT) {
        CarInput in; in.steer = 1.0f; hold(m, in, 5.0f); shift(m.a, in); m.step(in);
        if (t < 30.0f) continue;
        lo = minV(lo, m.a.wheel(0).pos); hi = maxV(hi, m.a.wheel(0).pos);
    }
    const float across = 0.5f * ((hi.x - lo.x) + (hi.z - lo.z)) + m.a.axle(0).tyre.width;
    return across;
}
static void lockCircle(Machine m, const char* what, float least, float most) {
    const float across = lockCircle(std::move(m));
    char want[48];
    std::snprintf(want, sizeof want, "%g - %g", least, most);
    check(across > least && across < most, what, across, want);
}
static void testTurning() {
    std::printf("\nturning circles\n");
    // Data sheets of the classes.
    lockCircle(Machine(vehicleDef("box_truck")), "box truck, kerb to kerb, m", 12.0f, 16.5f);
    lockCircle(Machine(vehicleDef("tipper"), 13900.0f), "26 t rigid, kerb to kerb, m", 16.0f, 21.0f);
    lockCircle(Machine(bus12(), 6000.0f), "12 m bus, kerb to kerb, m", 17.0f, 22.0f);
    lockCircle(Machine(tractor42()), "4x2 tractor alone, kerb to kerb, m", 12.0f, 16.0f);
    {   // 7.2 m between its axles, not 5.9: no 12.5 m circle for it. A 40 ft
        // city bus sweeps 42 to 45 ft with its front corner (from memory).
        const VehicleDef d = vehicleDef("bus");
        const float across = lockCircle(Machine(d, 6000.0f)), base = d.axles[0].z - d.axles[1].z;
        const float mid = std::sqrt(sq(0.5f * across) - sq(base)) - 0.5f * d.axles[0].track;
        note("40 ft bus of the catalogue, kerb to kerb, m", across, "driven, its tyres slipping as they do");
        const float corner = std::sqrt(sq(mid + 0.5f * d.width) + sq(d.zFront - d.axles[1].z));
        check(corner > 12.8f && corner < 13.7f, "... its front corner swings round at, m", corner, "12.8 - 13.7");
    }
    {
        Machine b(bus12(), 6000.0f);
        const Swept s = sweep(b, 12.45f, corner(b));
        check(s.out < 12.5f && s.in > 5.3f, "12 m bus round the 12.5 m circle: its inner side at, m", s.in, "> 5.3");
    }
    {   // A trailer is judged by itself, its pin taken round at 12.5 - 2.04 m:
        // the tractor in front of it is taken to need that much.
        Machine m(tractor42(), vehicleDef("semi_trailer"), 25680.0f);
        const Swept s = sweep(m, 10.46f, m.a.def()->parts[(size_t)m.a.def()->firstOf(PartKind::FifthWheel)].center);
        check(s.in > 5.3f, "13.6 m trailer, pin round at 10.46 m: its inner side at, m", s.in, "> 5.3");
        note("... bent at the pin by, degrees", s.bend * RAD2DEG, "and never touches the cab");
        Machine q(tractor42(), vehicleDef("semi_trailer"), 25680.0f);
        const Swept w = sweep(q, 12.45f, corner(q));
        note("the whole rig with the corner of its cab at 12.5: inner side, m", w.in, "this cab's corner is square, a real one is round");
    }
    {   // Off-tracking in a steady turn: the trailer's axles run inside the
        // pin's circle by the length of the trailer, Pythagoras' way.
        Machine m(tractor42(), vehicleDef("semi_trailer"), 25680.0f);
        m.place();
        const float R = 25.0f;
        std::vector<Vec3> pin, mid;
        const float pinAhead = m.b.def()->parts[(size_t)m.b.def()->firstOf(PartKind::Hitch)].center.z;   // of the middle axle
        float i = 0.0f;
        for (float t = 0.0f; t < 130.0f; t += DT) {
            CarInput in; hold(m, in, 10.0f); shift(m.a, in);
            const float e = 1.0f / R - m.a.angularVel().y / std::fmax(m.v(), 1.0f);
            i = clampf(i + e * DT, -0.05f, 0.1f);
            in.steer = clampf((std::atan(3.7f / R) + 3.7f * (e + 2.0f * i)) / m.a.spec.steerMax, -1.0f, 1.0f);
            m.step(in);
            if (t < 50.0f) continue;
            const VehicleDef &d = *m.a.def(), &e2 = *m.b.def();
            const Vec3 w = d.parts[(size_t)d.firstOf(PartKind::FifthWheel)].center;
            pin.push_back(m.a.position() + rotate(m.a.rotation(), d.toBody(w)));
            mid.push_back(m.b.position() + rotate(m.b.rotation(), e2.toBody(Vec3())));
        }
        auto radius = [](const std::vector<Vec3>& p) { Vec3 lo(1e9f), hi(-1e9f); for (const Vec3& q : p) { lo = minV(lo, q); hi = maxV(hi, q); } return 0.25f * ((hi.x - lo.x) + (hi.z - lo.z)); };
        const float rp = radius(pin), rt = radius(mid), want = std::sqrt(rp * rp - sq(pinAhead));
        check(std::fabs((rp - rt) / (rp - want) - 1.0f) < 0.10f, "rig at R 25: trailer cuts in by, m", rp - rt, "sqrt law within 10%");
        note("... the law itself, m", rp - want, "R - sqrt(R^2 - L^2)");
    }
}

// ------------------------------------------------------------ 6. tipping ----
struct Tip { float most = 0.0f, lift = -1.0f, roll = 0.0f; bool over = false; };
// 60 km/h, and the wheel wound on slowly until it slides wide or goes over.
static Tip wind(Machine& m) {
    Tip r;
    upTo(m, 60.0f);
    m.a.setEsc(false);
    float ay = 0.0f;
    for (float t = 0.0f; t < 34.0f; t += DT) {
        CarInput in; in.steer = std::fmin(0.03f * t, 1.0f);
        in.throttle = clampf(0.6f * (60.0f / 3.6f - m.v()) + 0.2f, 0.0f, 1.0f);
        if (!m.a.pt().spec().gearbox.automatic && m.a.out().engineRpm < 1600.0f && m.a.pt().gear() > 1) in.shiftDown = true;
        m.step(in);
        ay = damp(ay, m.v() * m.a.angularVel().y / G, 4.0f, DT);
        r.most = std::fmax(r.most, ay);
        const Vehicle& v = m.tail();
        const float lean = std::fabs(std::asin(clampf(v.right().y, -1.0f, 1.0f)));
        if (r.roll == 0.0f && ay > 0.2f) r.roll = lean * RAD2DEG / ay;
        for (int a = m.two ? 0 : 1; a < v.axleCount() && r.lift < 0.0f; ++a) if (v.wheel(2 * a + 1).load <= 0.0f) r.lift = ay;
        if (lean > 0.6f) { r.over = true; break; }
    }
    return r;
}
static void testTipping() {
    std::printf("\na slowly tightening turn at 60 km/h\n");
    auto laden = [](const char* n, Machine& m) {
        const Tip t = wind(m);
        char what[96];
        std::snprintf(what, sizeof what, "%s: goes over at, g (leans %.1f deg/g)", n, t.roll);
        check(t.over && t.lift > 0.35f && t.lift < 0.50f, what, t.lift, "inner wheels off at 0.35 - 0.5, then over");
    };
    { Machine m(rigid3(), 15800.0f); laden("26 t rigid laden", m); }
    { Machine m(vehicleDef("tipper"), 13900.0f); const Tip t = wind(m); note("tipper laden: inner wheels lift at, g", t.lift, "its load lies half a metre lower than in a box"); }
    { Machine m(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f); laden("6x4 rig, 40 t", m); }
    { Machine m(vehicleDef("box_truck"), 2800.0f); const Tip t = wind(m); note("box truck laden: inner rear wheel lifts at, g", t.lift, t.over ? "and goes over" : "and slides"); }
    { Machine m(vehicleDef("tractor"), vehicleDef("semi_trailer"), 0.0f); const Tip t = wind(m); check(!t.over && t.most > 0.5f, "6x4 rig empty: most it holds, g", t.most, "slides, does not go over"); }
    { Machine m(vehicleDef("bus"), 6000.0f); const Tip t = wind(m); check(!t.over && t.most > 0.5f, "bus laden: most it holds, g", t.most, "slides, does not go over"); }
    for (CarKind k : { CarKind::Hatchback, CarKind::Van }) {
        Machine m(k);
        const Tip t = wind(m);
        char what[96];
        std::snprintf(what, sizeof what, "%s: most it holds, g", carName(k));
        check(!t.over && t.most > 0.6f && t.most < 1.1f, what, t.most, "slides, does not go over");
    }
}

// ------------------------------------------------------------ 7. the rig ----
static void testRig() {
    std::printf("\nthe rig on a wet road, and let go of\n");
    {   // The classic one: a trailer whose brakes do not work pushes a tractor
        // whose wheels have locked. Locked wheels hold nothing sideways, and
        // it comes round. With ABS they still do, and it does not.
        Machine off(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f), on(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f), empty(vehicleDef("tractor"), vehicleDef("semi_trailer"), 0.0f);
        for (Machine* m : { &off, &on, &empty }) m->grip(0.45f);
        off.b.spec.brakeTorque = on.b.spec.brakeTorque = 0.0f;
        const Stop a = brakeFrom(off, 60.0f, false, 0.08f), b = brakeFrom(on, 60.0f, true, 0.08f), e = brakeFrom(empty, 60.0f, true, 0.12f);
        check(a.sane && a.bend * RAD2DEG > 45.0f, "no trailer brakes, tractor locked: folds to, degrees", a.bend * RAD2DEG, "> 45, a jackknife");
        check(a.bend < off.c.angleLimit() + 0.05f, "... and stops at the cab, at most, degrees", off.c.angleLimit() * RAD2DEG, "where the box meets it");
        check(b.sane && b.bend * RAD2DEG < 20.0f, "no trailer brakes, tractor on its ABS: bends to, degrees", b.bend * RAD2DEG, "< 20");
        check(e.sane && e.bend * RAD2DEG < 15.0f, "empty, all brakes and ABS, in a bend: bends to, degrees", e.bend * RAD2DEG, "< 15");
    }
    {   // One quick lane change at 88 km/h, a cycle of 2.5 s (SAE J2179): the
        // trailer's sideways g against the steer axle's. A tractor with one
        // semi-trailer passes it on about as it is; doubles are the ones that
        // crack the whip (1.0 against 2 and more, from memory). Checked where
        // the wheels are; up at the load the body's swing comes on top.
        Machine m(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f);
        upTo(m, 88.0f);
        float front = 0.0f, back = 0.0f, high = 0.0f, sa = 0.0f, sb = 0.0f, sh = 0.0f;
        auto steerAxle = [&]() { return m.a.velocity() + cross(m.a.angularVel(), rotate(m.a.rotation(), Vec3(0.0f, 0.0f, m.a.axle(0).z))); };
        auto trailerRoad = [&]() { return m.b.velocity() + cross(m.b.angularVel(), rotate(m.b.rotation(), Vec3(0.0f, -m.b.spec.cgHeight, 0.0f))); };
        Vec3 va = steerAxle(), vb = trailerRoad(), vh = m.b.velocity();
        for (float t = 0.0f; t < 12.0f; t += DT) {
            CarInput in; in.steer = t < 2.5f ? 0.16f * std::sin(TWO_PI * 0.4f * t) : 0.0f; hold(m, in, 88.0f); shift(m.a, in); m.step(in);
            sa = damp(sa, dot(steerAxle() - va, m.a.right()) / DT, 30.0f, DT);
            sb = damp(sb, dot(trailerRoad() - vb, m.b.right()) / DT, 30.0f, DT);
            sh = damp(sh, dot(m.b.velocity() - vh, m.b.right()) / DT, 30.0f, DT);
            va = steerAxle(); vb = trailerRoad(); vh = m.b.velocity();
            high = std::fmax(high, std::fabs(sh));
            front = std::fmax(front, std::fabs(sa));
            back = std::fmax(back, std::fabs(sb));
        }
        check(back / front > 0.75f && back / front < 1.25f, "lane change: trailer's sideways g over the steer axle's", back / front, "about 1");
        note("... up at the load, 2.3 m, swinging in roll", high / front, "what a gauge in the load would read");
        note("... the steer axle's, g", front / G, "0.15 in the standard");
        check(m.sane() && m.tail().up().y > 0.95f && std::fabs(m.c.angle()) < 0.1f, "... and runs straight again, degrees", m.c.angle() * RAD2DEG, "< 6");
    }
    {   // Let go: the trailer stands on its legs, the tractor drives off.
        Machine m(vehicleDef("tractor"), vehicleDef("semi_trailer"), 25100.0f);
        m.place();
        for (int i = 0; i < 240; ++i) { CarInput in; in.brake = 1.0f; m.step(in); }
        const Vec3 at = m.b.position();
        m.c.release();
        for (int i = 0; i < 1200; ++i) {
            CarInput in; in.throttle = 0.4f; shift(m.a, in); m.a.update(DT, in);
            CarInput still; still.handbrake = 1.0f; m.b.update(DT, still);
        }
        const float moved = length(m.b.position() - at);
        check(moved < 0.10f && m.b.up().y > 0.999f, "let go: the trailer moved by, m", moved, "< 0.1, upright on its legs");
        check(m.a.position().z > 10.0f, "... and the tractor drove off, m", m.a.position().z, "> 10");
    }
}

int main() {
    testCars();
    testLoads();
    testBogies();
    testPower();
    testBrakes();
    testTurning();
    testTipping();
    testRig();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
