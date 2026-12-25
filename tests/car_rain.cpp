// =============================================================================
//  car_rain.cpp - does a car feel the water that stands in the street?
//
//  The chassis alone first, on so many millimetres everywhere: how far it takes
//  to stop, whether it floats only above its speed, which way a gutter pulls.
//  Then the same car on the real field (world/StreetWater.h), at three frame
//  rates; then the traffic, over many seeds, dry against wet.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /Gy /I"%VULKAN_SDK%\Include" tests\car_rain.cpp
//       src\game\CarWater.cpp src\game\Traffic.cpp src\game\TrafficWater.cpp
//       src\vehicle\Chassis.cpp src\vehicle\VehicleDef.cpp src\vehicle\VehicleFile.cpp
//       src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       src\world\StreetWater.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Roads.cpp
//       src\world\Sidewalks.cpp src\world\Weather.cpp src\world\Wind.cpp
//       /Fobuild\tobj\ /link /OPT:REF /OUT:build\car_rain.exe
// =============================================================================
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <future>
#include <vector>
#include "../src/game/CarWater.h"
#include "../src/game/Traffic.h"
#include "../src/render/Renderer.h"
#include "../src/vehicle/TyreWater.h"
#include "../src/world/Ground.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/StreetWater.h"
#include "../src/world/Weather.h"
namespace pm {
void Renderer::drawParticles(const std::vector<ParticleVertex>&) {}
void Renderer::line(const Vec3&, const Vec3&, const Vec3&, float) {}
}
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static const float kWet = 0.82f;             // Weather::traction() of a film and no puddle

static void roll(Vehicle& c, CarKind k, const Vec3& at, float yaw, float kmh) {
    c.init(k);
    c.place(at, yaw);
    const float v = kmh / 3.6f;
    c.addImpulse(c.forward() * (c.spec.mass * v), c.position());
    for (int i = 0; i < 4; ++i) c.setWheelMotion(i, v / c.tyreRadius(i), c.wheel(i).compression, 0.0f);
}
static void all(Vehicle& c, float mm) { for (int i = 0; i < 4; ++i) c.setWheelWater(i, mm); }

static float stopping(float kmh, float grip, float mm, float dt = 1.0f / 60.0f) {
    Vehicle c; roll(c, CarKind::Hatchback, Vec3(), 0.0f, kmh);
    c.setGrip(grip);
    CarInput in; in.brake = 1.0f; in.gearRequest = 0;
    const Vec3 a = c.position();
    for (int i = 0; i < (int)(40.0f / dt) && c.speedKmh() > 0.5f; ++i) { all(c, mm); c.update(dt, in); }
    return lengthXZ(c.position() - a);
}

// Sideways g half a second into a steady turn of the wheel.
static float turning(float kmh, float mm, float* afloat = nullptr) {
    Vehicle c; roll(c, CarKind::Hatchback, Vec3(), 0.0f, kmh);
    c.setGrip(kWet);
    CarInput in; in.gearRequest = 0; in.steer = 0.5f;
    float most = 0.0f, up = 0.0f;
    for (int i = 0; i < 45; ++i) {
        all(c, mm);
        const Vec3 v = c.velocity();
        c.update(1.0f / 60.0f, in);
        up = std::max(up, c.wheel(0).afloat);
        most = std::max(most, std::fabs(dot(c.velocity() - v, c.right())) * 60.0f / 9.81f);
    }
    if (afloat) *afloat = up;
    return most;
}

static void testChassis() {
    std::printf("[stopping]\n");
    const float d50 = stopping(50, 1.0f, 0), w50 = stopping(50, kWet, 0), p50 = stopping(50, kWet, 8);
    const float d100 = stopping(100, 1.0f, 0), w100 = stopping(100, kWet, 0), t100 = stopping(100, kWet, 3), p100 = stopping(100, kWet, 8);
    std::printf("        50 km/h: dry %.1f, wet %.1f, 8 mm %.1f m;  100 km/h: dry %.1f, wet %.1f, 3 mm %.1f, 8 mm %.1f m\n", d50, w50, p50, d100, w100, t100, p100);
    check(w50 > d50 * 1.1f && w50 < d50 * 1.4f, "a wet road takes longer at 50, times", w50 / d50);
    check(p50 > w50 && p50 < w50 * 1.4f, "8 mm at 50 a little more: it does not float yet, times", p50 / w50);
    check(t100 > w100 * 1.1f, "3 mm at 100 takes longer than the film, times", t100 / w100);
    check(p100 > t100 && p100 > w100 * 1.3f, "8 mm at 100 longer still, times", p100 / w100);

    std::printf("[floating]\n");
    Vehicle c; c.init(CarKind::Hatchback);
    const float v8 = c.aquaplaneSpeed(0, 8) * 3.6f, v3 = c.aquaplaneSpeed(0, 3) * 3.6f, v40 = c.aquaplaneSpeed(0, 40) * 3.6f;
    std::printf("        speed: 3 mm %.0f, 8 mm %.0f, 40 mm %.0f km/h\n", v3, v8, v40);
    check(v40 > 85 && v40 < 105, "deep water floats a car at about the 96 km/h of the formula", v40);
    check(v3 > v8 && v8 >= v40, "shallower water needs more speed", v3 - v8);
    check(c.aquaplaneSpeed(0, 0.4f) > 1000, "a film never does", c.aquaplaneSpeed(0, 0.4f));
    c.setTyreInflation(0, 0.3f);
    check(c.aquaplaneSpeed(0, 8) * 3.6f < v8 * 0.85f, "a soft tyre floats sooner, km/h", c.aquaplaneSpeed(0, 8) * 3.6f);
    float af = 0, below = 0, above = 0;
    const float g60 = turning(60, 8, &below), g60d = turning(60, 0, &af);
    const float g120 = turning(120, 8, &above), g120d = turning(120, 0);
    std::printf("        turn in: 60 km/h %.2f g (film %.2f), 120 km/h %.2f g (film %.2f)\n", g60, g60d, g120, g120d);
    check(af == 0.0f, "no water, no floating", af);
    check(below < 0.6f && g60 > 0.6f * g60d, "at 60 on 8 mm it still steers, share", g60 / g60d);
    check(above > 0.99f && g120 < 0.2f * g120d, "at 120 it goes straight on, share", g120 / g120d);
    Vehicle b; roll(b, CarKind::Hatchback, Vec3(), 0.0f, 130);
    CarInput in; in.gearRequest = 0;
    for (int i = 0; i < 30; ++i) { all(b, 10); b.update(1.0f / 60.0f, in); }
    check(b.wheel(0).omega * b.tyreRadius(0) < b.speed() - 0.3f, "a floating wheel falls behind the car, m/s", b.speed() - b.wheel(0).omega * b.tyreRadius(0));

    std::printf("[one side of it]\n");
    float off[2], turn[2], lost[2];
    for (int side = 0; side < 2; ++side) {
        Vehicle a; roll(a, CarKind::Hatchback, Vec3(), 0.0f, 60);
        a.setGrip(kWet);
        for (int i = 0; i < 60; ++i) { a.setWheelWater(side, 30); a.setWheelWater(side + 2, 15); a.update(1.0f / 60.0f, in); }
        off[side] = a.position().x; turn[side] = std::atan2(a.forward().x, a.forward().z) * 57.3f; lost[side] = 60 - a.speedKmh();
    }
    std::printf("        a second at 60 km/h: %.2f m, %.1f deg, %.0f km/h lost\n", off[1], turn[1], lost[1]);
    check(off[0] < -0.15f && off[1] > 0.15f, "water on one side pulls to that side, m", off[1]);
    check(std::fabs(off[0] + off[1]) < 0.02f, "the same to the left as to the right, m", off[0] + off[1]);
    check(turn[1] > 0.3f && turn[1] < 25.0f, "a tug and not a spin, degrees", turn[1]);

    std::printf("[dry]\n");
    float worst = 0.0f;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        Vehicle a, w; roll(a, (CarKind)k, Vec3(), 0.3f, 70); roll(w, (CarKind)k, Vec3(), 0.3f, 70);
        all(w, 20); all(w, 0);                                     // it was wet once
        for (int i = 0; i < 400; ++i) {
            CarInput u; u.steer = std::sin(i * 0.03f); u.throttle = i % 200 < 120 ? 0.8f : 0.0f; u.brake = i % 200 > 160 ? 1.0f : 0.0f;
            a.update(1.0f / 60.0f, u); w.update(1.0f / 60.0f, u);
        }
        const Vec3 pa = a.position(), pw = w.position();
        if (std::memcmp(&pa, &pw, sizeof(Vec3)) != 0) worst = std::max(worst, length(pa - pw) + 1.0e-9f);
    }
    check(worst == 0.0f, "without water all seven drive to the last bit as before, m", worst);
}

// ------------------------------------------------------------------ field --
struct Street {
    RoadNet net; WalkNet walk; Ground ground;
    float half = 0.0f;
    Street() {
        const int a = net.addNode(Vec3(0, 0, -400)), b = net.addNode(Vec3(0, 0, 400));
        net.addLink(a, b, 2, 2);
        net.finish();
        walk.build(net);
        ground.setRoads(&net); ground.setWalk(&walk);
        half = net.link(0).halfWidth();
    }
};
struct Trip { float x = 0, z = 0, v = 0, deg = 0, litres = 0; int hits = 0; bool tyres = true; WaterHit last; };

static Trip trip(Street& s, float hz, float fill, float x, float kmh, float seconds) {
    StreetWater w; w.init(&s.net, &s.ground); w.setFill(fill);
    Vehicle c; roll(c, CarKind::Hatchback, Vec3(x, 0, -60), 0.0f, kmh);
    c.setGrip(kWet);
    WheelWater ww;
    CarInput in; in.gearRequest = 0;
    Trip t;
    const float dt = 1.0f / hz;
    for (int i = 0; i < (int)(seconds * hz + 0.5f); ++i) {
        w.update(dt, c.position(), 0, -1, 0);                      // frozen in time: nothing rains, nothing dries
        ww.feel(c, w, dt);
        c.update(dt, in);
        t.litres += ww.push(c, w, 7);
        for (const WaterHit& h : w.hits()) {
            ++t.hits; t.last = h;
            t.tyres &= h.kind == WaterHitKind::Tyre && h.who == 7 && h.litres > 0 && h.width > 0.1f && h.width < 0.4f && h.vel.z > 1.0f;
        }
    }
    t.x = c.position().x; t.z = c.position().z; t.v = c.speedKmh();
    t.deg = std::atan2(c.forward().x, c.forward().z) * 57.3f;
    return t;
}

static void testField() {
    std::printf("[the street]\n");
    Street s;
    const float gutter = s.half - 0.35f - 0.775f;                 // the right wheels run in it
    const Trip dry = trip(s, 60, 0.0f, gutter, 60, 1.5f), wet = trip(s, 60, 0.9f, gutter, 60, 1.5f), mid = trip(s, 60, 0.9f, 1.8f, 60, 1.5f);
    std::printf("        gutter, 60 km/h, 1.5 s: %.2f m to the kerb, %.0f km/h lost (dry %.0f), %.0f litres in %d hits\n",
                wet.x - dry.x, dry.v - wet.v, 60 - dry.v, wet.litres, wet.hits);
    check(dry.hits == 0 && std::fabs(dry.x - gutter) < 0.02f, "a dry gutter does nothing", dry.x - gutter);
    check(wet.x - dry.x > 0.05f, "a full one pulls to the kerb, m", wet.x - dry.x);
    check(wet.v < dry.v - 1.0f, "and slows, km/h", dry.v - wet.v);
    check(wet.litres > mid.litres && mid.litres > 0.0f, "less water in the lane than in the gutter, litres", mid.litres);
    check(wet.tyres && wet.hits > 50, "every hit is a tyre with a speed, a width and an owner", wet.hits);

    const float rates[3] = { 30, 60, 144 };
    Trip t[3];
    for (int k = 0; k < 3; ++k) {
        t[k] = trip(s, rates[k], 0.9f, gutter, 60, 1.5f);
        std::printf("        %3.0f Hz: x %+.3f  z %.2f  %.2f km/h  %.2f deg  %.0f litres\n", rates[k], t[k].x - gutter, t[k].z, t[k].v, t[k].deg, t[k].litres);
    }
    float dx = 0, dv = 0, dz = 0, dl = 0;
    for (int k = 0; k < 3; k += 2) {
        dx = std::max(dx, std::fabs(t[k].x - t[1].x)); dv = std::max(dv, std::fabs(t[k].v - t[1].v));
        dz = std::max(dz, std::fabs(t[k].z - t[1].z)); dl = std::max(dl, std::fabs(t[k].litres / t[1].litres - 1.0f));
    }
    const float pull = t[1].x - dry.x;
    check(dx < 0.15f * std::fabs(pull) + 0.02f, "the pull is the same at 30, 60 and 144 Hz, m", dx);
    check(dv < 0.10f * (dry.v - t[1].v) + 0.1f, "so is the speed lost, km/h", dv);
    check(dz < 0.35f, "and the way gone, m", dz);
    check(dl < 0.20f, "and the water thrown, share", dl);

    // The track: what is left where the wheels went against what stood there.
    StreetWater w; w.init(&s.net, &s.ground); w.setFill(0.9f); w.update(0, Vec3(), 0, -1, 0);
    Vehicle c; roll(c, CarKind::Hatchback, Vec3(gutter, 0, -10), 0.0f, 50);
    WheelWater ww;
    const float px = s.half - 0.35f;
    // The field flows all the while, as it does in the game: a fast track closes fast.
    float still[80];
    for (int k = 0; k < 80; ++k) still[k] = w.depthMM(px, -10.0f + 0.25f * (float)k);
    float left[3] = { 0, 0, 0 };                    // half a metre behind the rear wheel, three, eight
    int n = 0;
    for (int i = 0; i < 60; ++i) {
        w.update(1 / 60.0f, Vec3(), 0, -1, 0);
        ww.feel(c, w, 1 / 60.0f); c.update(1 / 60.0f, CarInput()); ww.push(c, w);
        if (i < 40) continue;
        const float back[3] = { 0.5f, 3.0f, 8.0f };
        for (int k = 0; k < 3; ++k) {
            const int at = (int)std::floor((c.wheel(3).contactPoint.z - back[k] + 10.0f) / 0.25f + 0.5f);
            if (at >= 0 && at < 80) left[k] += w.depthMM(px, -10.0f + 0.25f * (float)at) / std::max(still[at], 0.1f);
        }
        ++n;
    }
    std::printf("        track, share of the water left: %.2f half a metre behind the wheel, %.2f at 3 m, %.2f at 8 m\n", left[0] / n, left[1] / n, left[2] / n);
    check(left[0] < 0.75f * n, "it leaves a track behind it, share of the water left", left[0] / n);
    check(left[2] > left[0], "that closes behind it", left[2] / n);

    c.place(Vec3(gutter, 3.0f, 0), 0.0f);
    c.setGroundHeight(3.0f);
    ww.feel(c, w, 1 / 60.0f);
    check(c.wheelWater(1) == 0.0f, "not on a bridge over it, mm", c.wheelWater(1));
}

// ----------------------------------------------------------------- weather --
static void testGrip() {
    std::printf("[the same water once]\n");
    float worst = 0.0f;
    for (const WeatherKind k : { WeatherKind::Rain, WeatherKind::Storm, WeatherKind::Snow, WeatherKind::Clear })
        for (const float bias : { 0.0f, -14.0f }) {
            Weather w; w.init(5u, k); w.forceKind(k); w.setTemperatureBias(bias);
            for (int i = 0; i < 60 * 40; ++i) w.update(1 / 60.0f, Vec3(0, 1.7f, 0), Vec3(0, 0, 1));
            const float all1 = w.traction(), g = gripWithoutPuddles(w);
            // Weather's own puddle term is at most 0.12: that and nothing else comes back.
            worst = std::max(worst, std::max(all1 - g, g - all1 - 0.12001f));
            if (k == WeatherKind::Clear && bias == 0.0f) check(g == all1, "a dry day's grip is untouched", g);
        }
    check(worst <= 1.0e-5f, "only the puddles are taken out of it", worst);
    // A quarter of an hour of storm: the film is full, and hollows fill.
    Weather w; w.init(5u, WeatherKind::Storm); w.forceKind(WeatherKind::Storm);
    for (int i = 0; i < 3600; ++i) w.update(0.25f, Vec3(0, 1.7f, 0), Vec3(0, 0, 1));
    std::printf("        storm: puddles %.1f mm, Weather's grip %.2f, without them %.2f\n", w.puddleDepth(), w.traction(), gripWithoutPuddles(w));
    check(std::fabs(gripWithoutPuddles(w) - 0.82f) < 0.002f && w.traction() < 0.80f, "a storm leaves the film's 0.82", gripWithoutPuddles(w));
}

// ----------------------------------------------------------------- traffic --
struct Town { float speed = 0, gap = 0, headway = 0, crashes = 0, litres = 0, worstBrake = 0; int hits = 0; };
static Town town(uint32_t seed, bool wet) {
    RoadNet net;
    net.buildGrid({ -140.0f, -70.0f, 0.0f, 70.0f, 140.0f }, { -152.0f, -90.0f, -26.0f }, 2, 3.5f, 15.0f);
    Ground g; g.setRoads(&net);
    StreetWater w; w.init(&net, &g); w.setFill(0.85f);
    Traffic tr; tr.cfg.maxCars = 20; tr.init(&net, seed);
    if (wet) { tr.setGrip(kWet); tr.setRain(0.95f, 0.8f); }
    const Vec3 eye(0, 1.6f, -90);
    tr.prime(eye);
    Town t; double sp = 0, gp = 0, hw = 0; int n = 0, m = 0;
    const float dt = 1 / 30.0f;
    for (int i = 0; i < 30 * 90; ++i) {
        w.update(dt, eye, 0, -1, 0);
        tr.update(dt, eye, Vec3(1, 0, 0));
        if (wet) tr.wade(w, dt);
        for (const TrafficImpact& im : tr.impacts()) if (!im.soft && im.other > im.car) t.crashes += 1;
        for (const WaterHit& h : w.hits()) { t.litres += h.litres; ++t.hits; }
        if (i < 300) continue;
        for (int a = 0; a < tr.count(); ++a) {
            const TrafficCar& c = tr.car(a);
            if (c.wrecked()) continue;
            t.worstBrake = std::min(t.worstBrake, c.accel);
            if (c.inJunction || c.speed < 5.0f) continue;
            sp += c.speed; ++n;
            // The gap to whoever is next in the same lane.
            float best = 40.0f;
            for (int b = 0; b < tr.count(); ++b) {
                const TrafficCar& o = tr.car(b);
                if (b == a || o.wrecked() || o.inJunction || !o.lane.sameLane(c.lane) || o.s <= c.s) continue;
                best = std::min(best, o.s - c.s - c.halfLength - o.halfLength);
            }
            if (best < 25.0f) { gp += best; hw += best / c.speed; ++m; }
        }
    }
    t.speed = (float)(sp / std::max(n, 1)); t.gap = (float)(gp / std::max(m, 1)); t.headway = (float)(hw / std::max(m, 1));
    return t;
}

static void testTraffic() {
    std::printf("[traffic]\n");
    const int seeds = 24;
    Town d, w, all[2 * seeds];
    std::vector<std::future<void>> work;
    for (int j = 0; j < 4; ++j)
        work.push_back(std::async(std::launch::async, [&all, j, seeds] { for (int i = j; i < 2 * seeds; i += 4) all[i] = town(0x51EE7u + 7919u * (uint32_t)(i / 2), i % 2 == 1); }));
    for (auto& x : work) x.get();
    for (int k = 0; k < seeds; ++k)
        for (int r = 0; r < 2; ++r) {
            const Town& t = all[2 * k + r];
            Town& s = r ? w : d;
            s.speed += t.speed / seeds; s.gap += t.gap / seeds; s.headway += t.headway / seeds; s.crashes += t.crashes; s.litres += t.litres; s.hits += t.hits;
            s.worstBrake = std::min(s.worstBrake, t.worstBrake);
        }
    std::printf("        %d towns of 90 s: speed dry %.1f wet %.1f m/s, gap %.1f / %.1f m, %.2f / %.2f s, crashes %.0f / %.0f, hardest braking %.1f / %.1f\n",
                seeds, d.speed, w.speed, d.gap, w.gap, d.headway, w.headway, d.crashes, w.crashes, d.worstBrake, w.worstBrake);
    check(w.speed < 0.92f * d.speed && w.speed > 0.6f * d.speed, "they drive slower in the rain, share", w.speed / d.speed);
    check(w.headway > 1.1f * d.headway, "and leave more seconds between them, times", w.headway / d.headway);
    check(w.worstBrake > -9.5f * kWet - 0.01f, "nobody brakes harder than a wet road lets them, m/s2", w.worstBrake);
    check(w.crashes <= d.crashes + 3, "and do not crash more for it", w.crashes - d.crashes);
    check(w.hits > 1000 && d.hits == 0, "their wheels throw water, litres a town", w.litres / seeds);

    // One driver, one red wall ahead: how far before it are they down to 9 of 13 m/s?
    float from[2];
    for (int r = 0; r < 2; ++r) {
        RoadNet net;
        const int a = net.addNode(Vec3(0, 0, -300)), b = net.addNode(Vec3(0, 0, 300));
        net.addLink(a, b, 1, 1, 3.5f, 15.0f); net.finish();
        Traffic tr; tr.cfg.maxCars = 1; tr.init(&net, 0xA11CEu); tr.prime(Vec3());
        if (r) { tr.setGrip(kWet); tr.setRain(1, 0); }
        TrafficCar& c = tr.car(0);
        c.desiredSpeed = 13.0f / (r ? lerpf(0.68f, 1.0f, kWet) * (1.0f - 0.08f * (1.4f - 0.8f * c.aggression)) : 1.0f);   // both at 13 m/s
        c.speed = 13.0f; c.s = 20.0f;
        std::vector<TrafficObstacle> obs(1);
        obs[0].pos = net.lanePoint(c.lane, 20.0f + 110.0f); obs[0].radius = 1.0f;
        tr.setObstacles(&obs);
        from[r] = -1.0f;
        for (int i = 0; i < 60 * 14 && from[r] < 0.0f; ++i) {
            tr.update(1 / 60.0f, tr.car(0).pos, Vec3(0, 0, 1));
            if (tr.car(0).speed < 9.0f) from[r] = lengthXZ(obs[0].pos - tr.car(0).pos);
        }
    }
    std::printf("        down to 9 m/s %.1f m before it dry, %.1f m wet\n", from[0], from[1]);
    check(from[1] > from[0] * 1.08f, "they slow down earlier on a wet road, m", from[1] - from[0]);
}

int main() {
    const auto t0 = std::chrono::steady_clock::now();
    testChassis();
    testField();
    testGrip();
    testTraffic();
    std::printf("\n%s: %d failed, %.0f s\n", g_fail ? "FAILED" : "all good", g_fail, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return g_fail != 0;
}
