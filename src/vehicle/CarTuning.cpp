#include "CarTuning.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../game/DriveInput.h"

namespace pm {
namespace {

constexpr float kShare[kTuneSteps + 1] = { 0.0f, 0.36f, 0.68f, 1.0f };   // of all a part can give

enum class Breath { Own, Turbo, Diesel, Volts };
Breath breathOf(const EngineSpec& e) {
    if (e.kind == EngineKind::Electric) return Breath::Volts;
    if (e.kind == EngineKind::Diesel) return Breath::Diesel;
    return e.boostMax > 0.0f ? Breath::Turbo : Breath::Own;
}
bool heavy(const CarSetup& s) { return s.ch.kind == CarKind::BoxTruck || s.ch.kind == CarKind::CityBus; }
bool oneGear(const CarSetup& s) { return s.pt.gearbox.gearCount <= 1; }

float powerKw(const CarSetup& s) {
    Engine e;
    e.init(s.pt.engine);
    return e.peakOutputKW();
}

} // namespace

std::string CarTune::text() const {
    std::string s;
    for (int i = 0; i < kTuneParts; ++i) { if (i) s += ' '; s += (char)('0' + level[i]); }
    return s;
}

bool CarTune::read(const char* t) {
    CarTune r;
    int n = 0;
    for (; t && *t; ++t) {
        if (*t == ' ' || *t == ',' || *t == '\t' || *t == '\r' || *t == '\n') continue;
        if (*t < '0' || *t > '0' + kTuneSteps || n == kTuneParts) { *this = CarTune(); return false; }
        r.level[n++] = (uint8_t)(*t - '0');
    }
    *this = n == kTuneParts ? r : CarTune();
    return n == kTuneParts;
}

bool CarParts::read(const char* t) {
    std::string a, b;
    for (int n = 0; t && *t; ++t) if (*t >= '0' && *t <= '9') (n++ < kTuneParts ? a : b) += *t;
    CarParts p;
    bool ok = p.on.read(a.c_str()) && p.owned.read(b.c_str());
    for (int i = 0; ok && i < kTuneParts; ++i) ok = p.on.level[i] <= p.owned.level[i];
    *this = ok ? p : CarParts();
    return ok;
}

const char* tunePartName(TunePart p) {
    static const char* const n[kTuneParts] = { "Engine", "Gearbox", "Brakes", "Tyres", "Suspension", "Weight" };
    return n[(int)p];
}

const char* tuneStepName(const CarSetup& s, TunePart p, int step) {
    step = std::min(std::max(step, 0), kTuneSteps);
    if (step == 0) return "As it left the factory";
    static const char* const engine[4][kTuneSteps] = {
        { "Free intake and exhaust", "Sharper camshafts", "Rebuilt with light pistons" },
        { "New engine map", "Bigger turbo", "Forged inside, more boost" },
        { "New engine map", "Bigger injectors", "Second turbo" },
        { "New inverter map", "Better battery cooling", "Racing motor" } };
    static const char* const box[3][kTuneSteps] = {
        { "Short shifter", "Racing clutch, locking axle", "Dog gears" },
        { "Quicker valves", "Stronger clutches, locking axle", "Racing control unit" },
        { "Shorter gear", "Shorter still", "Sprint gear" } };
    static const char* const rest[4][kTuneSteps] = {
        { "Sport pads", "Bigger discs, steel hoses", "Racing brakes and ABS" },
        { "Sport tyres", "Track tyres", "Half slicks" },
        { "Sport springs", "Firm dampers, thicker bars", "Track suspension" },
        { "Light battery and seats", "Bare floor, light wheels", "Carbon where it does not show" } };
    if (p == TunePart::Engine) return engine[(int)breathOf(s.pt.engine)][step - 1];
    if (p == TunePart::Gearbox) return box[oneGear(s) ? 2 : s.pt.gearbox.automatic ? 1 : 0][step - 1];
    if (heavy(s) && p == TunePart::Tyres) { static const char* const t[kTuneSteps] = { "Softer tyres", "Wide-block tyres", "Racing lorry tyres" }; return t[step - 1]; }
    return rest[(int)p - (int)TunePart::Brakes][step - 1];
}

int tunePrice(const CarSetup& s, TunePart p, int step) {
    if (step <= 0 || step > kTuneSteps) return 0;
    static const float first[kTuneParts] = { 260, 180, 140, 160, 170, 150 };
    static const float times[kTuneSteps + 1] = { 0.0f, 1.0f, 2.3f, 4.6f };
    // Parts for a fast car are dear, and there is more of everything on a lorry.
    const float perTonne = powerKw(s) / (0.001f * s.ch.mass);
    const float dear = 0.75f + 1.6f * saturate((perTonne - 60.0f) / 260.0f) + (heavy(s) ? 0.8f : 0.0f);
    return 10 * (int)std::lround(0.1f * first[(int)p] * times[step] * dear);
}

CarSetup tunedSetup(const CarSetup& stock, const CarTune& t) {
    CarSetup s = stock;
    const bool truck = heavy(stock);

    if (const int l = t.at(TunePart::Engine)) {
        static const float most[4] = { 0.20f, 0.36f, 0.28f, 0.24f };          // own breath, turbo, diesel, volts
        const float perTonne = powerKw(stock) / (0.001f * stock.ch.mass);
        const float room = clampf((300.0f - perTonne) / 220.0f, 0.0f, 1.0f);  // how far it is from mad
        EngineSpec& e = s.pt.engine;
        e.peakTorque *= 1.0f + most[(int)breathOf(stock.pt.engine)] * (0.55f + 0.45f * room) * kShare[l];
        e.spoolTime *= 1.0f - 0.14f * (float)l;
        e.throttleLag *= 1.0f + 0.12f * (float)l;
        e.inertia *= 1.0f - 0.05f * (float)l;
    }
    if (const int l = t.at(TunePart::Gearbox)) {
        GearboxSpec& g = s.pt.gearbox;
        if (oneGear(stock)) g.finalDrive *= 1.0f + 0.045f * (float)l;
        else {
            g.shiftTime *= 1.0f - 0.21f * (float)l;
            g.shiftHold *= 1.0f - 0.12f * (float)l;
            s.pt.converter.lockupTime *= 1.0f - 0.16f * (float)l;
        }
        g.efficiency = std::min(0.985f, g.efficiency + 0.007f * (float)l);
        if (l >= 2) {
            DiffSpec* d[2] = { stock.pt.layout != DriveLayout::RWD ? &s.pt.frontDiff : nullptr, stock.pt.layout != DriveLayout::FWD ? &s.pt.rearDiff : nullptr };
            for (DiffSpec* x : d) if (x && x->kind == DiffKind::Open) { x->kind = DiffKind::LSD; x->powerLock = l == 2 ? 0.30f : 0.40f; }
        }
    }
    if (const int l = t.at(TunePart::Brakes)) {
        // Any car can lock its wheels: a shorter stop is a finer hand on the
        // pressure, not more of it.
        s.ch.abs = true;
        static const float fine[kTuneSteps + 1] = { 0.0f, 0.06f, 0.135f, 1.0f };
        s.ch.absFine = fine[l];
        s.ch.brakeTorque *= 1.0f + 0.05f * (float)l;
    }
    if (const int l = t.at(TunePart::Tyres)) {
        TyreSpec& y = s.ch.tyre;
        const float best = std::max(truck ? 1.12f : 1.40f, y.mu + 0.09f);
        y.mu += 0.80f * (best - y.mu) * kShare[l];
        y.loadSens *= 1.0f - 0.06f * (float)l;
    }
    if (const int l = t.at(TunePart::Suspension)) {
        SuspensionSpec& u = s.ch.sus;
        u.rideFreqFront *= 1.0f + 0.085f * (float)l;
        u.rideFreqRear  *= 1.0f + 0.085f * (float)l;
        u.antiRollFront += 0.05f * (float)l;
        u.antiRollRear  += 0.05f * (float)l;
        u.bumpZeta      += 0.02f * (float)l;
        u.reboundZeta   += 0.03f * (float)l;
        s.ch.steerSpeed *= 1.0f + 0.05f * (float)l;
    }
    if (const int l = t.at(TunePart::Weight))
        s.ch.mass *= 1.0f - (truck || stock.ch.mass < 1250.0f ? 0.06f : 0.12f) * kShare[l];
    return s;
}

// ------------------------------------------------------------ the tester ----
CarSheet carSheet(const CarSetup& s, float from) {
    CarSheet r;
    r.hp = powerKw(s) * 1.341f;
    r.shift = oneGear(s) ? 0.0f : s.pt.gearbox.shiftTime;
    r.final_ = s.pt.gearbox.ratios[1] * s.pt.gearbox.finalDrive;
    r.mass = s.ch.mass;
    r.hold = s.ch.tyre.mu;
    r.lorry = heavy(s);

    constexpr float dt = 1.0f / 60.0f;
    struct Run {
        Vehicle car;
        PlayerDrive hands;
        explicit Run(const CarSetup& c) { car.init(c.pt, c.ch, true); car.place(Vec3(0, 0, 0), 0.0f); }
        void step(const DriveKeys& k) {
            CarInput in = hands.update(dt, k, DriveSticks(), DriveSense::of(car));
            autoGear(car, in);
            car.update(dt, in);
        }
    };
    DriveKeys gas, brake;
    gas.ahead = true;
    brake.back = true;

    {   // As fast as it goes, and when it was at a hundred.
        Run a(s);
        float t = 0.0f, at60 = 0.0f, at100 = 0.0f, was = 0.0f, sixth = 0.0f;
        while (t < 90.0f) {
            a.step(gas);
            t += dt;
            const float v = a.car.speedKmh();
            auto crossed = [&](float line) { return t - dt * (v - line) / std::max(v - was, 1.0e-4f); };
            if (at60 <= 0.0f && v >= 60.0f) at60 = crossed(60.0f);
            if (at100 <= 0.0f && v >= 100.0f) at100 = crossed(100.0f);
            was = v;
            r.top = std::max(r.top, v);
            // Nothing gained in five seconds: that is all of it.
            if ((int)(t / 5.0f) != (int)((t - dt) / 5.0f)) { if (t > 20.0f && r.top - sixth < 0.4f) break; sixth = r.top; }
        }
        r.from = from > 0.0f ? from : r.top > 104.0f ? 100.0f : 60.0f;
        // The best of three: a wheel that spins or bites on the line is luck.
        r.sprint = r.from > 80.0f ? at100 : at60;
        for (int go = 1; go < 3; ++go) {
            Run b(s);
            for (int i = 0; i < 5 * go; ++i) b.step(DriveKeys());
            float v0 = 0.0f;
            for (t = 0.0f; t < 90.0f; ) {
                b.step(gas);
                t += dt;
                const float v = b.car.speedKmh();
                if (v >= r.from) { t -= dt * (v - r.from) / std::max(v - v0, 1.0e-4f); break; }
                v0 = v;
            }
            r.sprint = std::min(r.sprint, t);
        }
    }
    // From there to a stop: three of them, for where in its beat the ABS is caught.
    for (int go = 0; go < 3; ++go) {
        const float down = r.from + 1.5f * (float)(go - 1);
        Run a(s);
        float t = 0.0f;
        while (a.car.speedKmh() < down + 0.5f && t < 90.0f) { a.step(gas); t += dt; }
        while (a.car.speedKmh() > down) a.step(DriveKeys());
        const Vec3 p = a.car.position();
        const float v0 = a.car.speed();
        for (t = 0.0f; t < 20.0f && a.car.speed() > 0.3f; t += dt) a.step(brake);
        r.stop += lengthXZ(a.car.position() - p) * sq(r.from / 3.6f / std::max(v0, 1.0f)) / 3.0f;
    }
    {   // Round a corner at sixty with the key held, letting it roll: how it leans.
        Run a(s);
        const float v = 60.0f / 3.6f;
        float t = 0.0f;
        while (a.car.speed() < v && t < 90.0f) { a.step(gas); t += dt; }
        for (int i = 0; i < 30; ++i) a.step(DriveKeys());
        for (int i = 0; i < 90; ++i) {
            DriveKeys k;
            k.right = true;
            a.step(k);
            r.slide = std::max(r.slide, std::fabs(a.car.driftAngle()) * 57.2958f);
        }
    }
    {   // The wheel turned slowly further at seventy: the most it holds, and the lean at half a g.
        Run a(s);
        const float v = 70.0f / 3.6f;
        float t = 0.0f;
        while (a.car.speed() < v && t < 90.0f) { a.step(gas); t += dt; }
        for (int i = 0; i < 30; ++i) a.step(DriveKeys());
        float side = 0.0f;
        Vec3 was = a.car.velocity();
        for (t = 0.0f; t < 4.0f; t += dt) {
            CarInput in;
            in.wholeLock = true;
            in.steer = 0.13f * t;
            in.throttle = clampf(0.25f * (v - a.car.speed()), 0.0f, 0.4f);
            autoGear(a.car, in);
            a.car.update(dt, in);
            const Vec3 now = a.car.velocity(), push = (now - was) * (1.0f / dt);
            was = now;
            const Vec3 across = normalizeSafe(Vec3(now.z, 0.0f, -now.x), Vec3(1, 0, 0));
            side += (dot(push, across) / 9.81f - side) * std::min(1.0f, dt / 0.15f);
            const float lean = std::fabs(std::asin(clampf(a.car.right().y, -1.0f, 1.0f))) * 57.2958f;
            if (r.roll <= 0.0f && side >= 0.50f) r.roll = lean * 0.50f / side;
            // Sliding, or about to lie down: that was it.
            if (lean > 14.0f || std::fabs(a.car.driftAngle()) > 0.30f) break;
            r.grip = std::max(r.grip, side);
        }
    }
    return r;
}

TuneGauge tuneGauge(const CarSheet& s, TunePart p) {
    switch (p) {
    case TunePart::Engine:     return { "Power", "hp", s.hp, 0, false };
    case TunePart::Gearbox:    return s.shift > 0.0f ? TuneGauge{ "Gear change", "s", s.shift, 2, true } : TuneGauge{ "Gear", ": 1", s.final_, 1, false };
    case TunePart::Brakes:     return { s.from > 80.0f ? "Stop from 100 km/h" : "Stop from 60 km/h", "m", s.stop, 1, true };
    // A lorry lies down before its tyres let go: what they hold in a straight line.
    case TunePart::Tyres:      return s.lorry ? TuneGauge{ "Grip of the tyres", "g", s.hold, 2, false } : TuneGauge{ "Grip in a corner", "g", s.grip, 2, false };
    case TunePart::Suspension: return { "Lean at half a g", "deg", s.roll, 1, true };
    default:                   return { "Weight", "kg", s.mass, 0, true };
    }
}

} // namespace pm
