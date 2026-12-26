// relief_drive - over Kiln Hill by car: the player's own chassis up Third Avenue and down again, a
// stop and a start on the steepest of it, cars left standing there; and the traffic over dozens of
// minutes against the flat city.
//   relief_drive                       every check
//   relief_drive cars                  the chassis only
//   relief_drive traffic [seeds] [seconds] [threads]
#include "drivers_run.h"
#include "../src/game/RouteDriver.h"
#include "../src/world/Ground.h"
#include "../src/world/Highway.h"
#include "../src/world/LandHeight.h"
#include "../src/world/NyRelief.h"
#include "../src/world/Water.h"
#include <atomic>
#include <cstring>
#include <mutex>
#include <thread>
using namespace pm;

static int g_bad = 0, g_all = 0;
static void check(bool ok, const char* what, double got) {
    ++g_all;
    if (!ok) ++g_bad;
    std::printf("%s  %s: %.3f\n", ok ? "ok  " : "FAIL", what, got);
}
static Ground g_ground;
static Water  g_water;
static NewYork g_city;
static const char* const kKind[] = { "hatchback", "hot hatch", "sports", "muscle", "rally", "van", "electric", "?" };
static const char* kindName(CarKind k) { return kKind[std::min((int)k, 7)]; }
static bool whole(const Vehicle& c) {
    const Vec3 p = c.position(), v = c.velocity(), w = c.angularVel();
    return std::isfinite(p.x + p.y + p.z + v.x + v.y + v.z + w.x + w.y + w.z + c.rotation().w);
}
// The probe the game drives on: the ground, and the decks no higher than the car.
struct Wheel {
    GroundProbe probe;
    Vehicle car;
    explicit Wheel(CarKind k) {
        probe.ground = &g_ground;
        probe.decks = &g_city.decks();
        car.init(k);
        car.setGroundHeightFn(&GroundProbe::cb, &probe);
    }
    void put(const Vec3& p, float yaw) { probe.refY = p.y; car.place(p, yaw); }
    void step(float dt, const CarInput& in) { probe.refY = car.position().y - car.spec.cgHeight; car.update(dt, in); }
    float over() const { const Vec3 p = car.position(); return p.y - car.spec.cgHeight - NyRelief::street(p.x, p.z); }
    // Nose up, radians, and what the road under both axles would have it be.
    float pitch() const { return std::asin(clampf(car.forward().y, -1.0f, 1.0f)); }
    float road() const {
        const Vec3 p = car.position(), f = normalizeSafe(Vec3(car.forward().x, 0, car.forward().z), Vec3(0, 0, 1)) * (.5f * car.spec.wheelbase);
        return std::atan((NyRelief::street(p.x + f.x, p.z + f.z) - NyRelief::street(p.x - f.x, p.z - f.z)) / car.spec.wheelbase);
    }
};

// ---- along Third Avenue -----------------------------------------------------
struct Drive {
    bool there = false, sane = true;
    float slowest = 1e9f, fastest = 0, air = 0, jumped = 0, kick = 0, lean = 0, leanMean = 0, sink = 0, rise = 0, off = 0, up = 0;
};
static float laneX(const RoadNet& net) {                     // the lane by the kerb, northbound
    const int l = net.nearestLink(Vec3(430, NyRelief::street(430, 600), 600), 5.0f);
    if (l < 0) return 435.4f;
    const int dir = net.link(l).dir.z > 0 ? 0 : 1;
    return net.lanePoint({ l, dir, net.lanesOn(l, dir) - 1 }, 5.0f).x;
}
static Drive along(float x, CarKind kind, float kmh, float fps, bool south) {
    Drive r;
    std::vector<RoutePoint> line;
    for (float z = 150; z <= 1040; z += 5) line.push_back({ Vec3(x, NyRelief::street(x, z), z), kmh / 3.6f });
    if (south) { std::reverse(line.begin(), line.end()); for (RoutePoint& p : line) p.p.x = 860.0f - x; }
    Wheel w(kind);
    w.put(line[0].p, south ? PI : 0.0f);
    RouteDriver driver;
    driver.set(line);
    const float dt = 1.0f / fps;
    float free_[kMaxWheels] = {}, all = 0, was = 0;
    double lean = 0; int n = 0;
    for (float t = 0; t < 240.0f; t += dt) {
        if (driver.finished(w.car.position())) { r.there = true; break; }
        CarInput in;
        driver.drive(w.car, in);
        shiftForDriver(w.car, in);
        w.step(dt, in);
        if (!whole(w.car)) { r.sane = false; break; }
        const float z = w.car.position().z, v = w.car.speedKmh();
        if (z > 300 && z < 900) {
            r.slowest = std::min(r.slowest, v); r.fastest = std::max(r.fastest, v);
            r.kick = std::max(r.kick, std::fabs(v - was) / 3.6f / dt);
            for (int i = 0; i < w.car.wheelCount(); ++i) { free_[i] = w.car.wheel(i).contact ? 0.0f : free_[i] + dt; r.air = std::max(r.air, free_[i]); }
            all = w.car.airborne() ? all + dt : 0.0f; r.jumped = std::max(r.jumped, all);
            const float e = w.pitch() - w.road();
            r.lean = std::max(r.lean, std::fabs(e)); lean += std::fabs(e); ++n;
            r.sink = std::min(r.sink, w.over()); r.rise = std::max(r.rise, w.over());
            r.up = std::max(r.up, std::fabs(w.car.velocity().y));
            r.off = std::max(r.off, std::fabs(w.car.position().x - line[0].p.x));
        }
        was = v;
    }
    r.leanMean = n ? (float)(lean / n) : 9.0f;
    return r;
}

static Vec3 steepest(float x, float& grade) {
    Vec3 at(x, 0, 400);
    grade = 0;
    for (float z = 300; z < 900; z += 0.5f) { const float g = NyRelief::grade(x, z, Vec3(0, 0, 1)); if (g > grade) { grade = g; at = Vec3(x, NyRelief::street(x, z), z); } }
    return at;
}

static void cars(const RoadNet& net) {
    const float x = laneX(net);
    std::printf("  the northbound kerb lane of Third Avenue is at x %.2f\n", x);
    std::printf("  %-10s %4s %4s  %13s %6s %6s %7s %13s %12s %5s\n", "car", "km/h", "fps", "speed", "wheel", "all", "m/s2", "lean mean/max", "height", "aside");
    for (CarKind k : { CarKind::Sports, CarKind::Hatchback, CarKind::Van })
        for (float kmh : { 30.0f, 50.0f, 80.0f }) {
            bool there = true, sane = true;
            float air = 0, jumped = 0, slow = 1e9f, fast = 0, kick = 0, lean = 0, mean = 0, high = 0, aside = 0, up = 0;
            for (float fps : { 15.0f, 30.0f, 60.0f }) for (bool south : { false, true }) {
                const Drive r = along(x, k, kmh, fps, south);
                std::printf("  %-10s %4.0f %4.0f  %5.1f..%5.1f  %.3fs %.3fs %6.1f  %.4f/%.4f  %+.2f..%+.2f %5.2f  %s\n", kindName(k), kmh, fps, r.slowest, r.fastest, r.air, r.jumped, r.kick, r.leanMean, r.lean, r.sink, r.rise, r.off, south ? "south" : "north");
                there = there && r.there; sane = sane && r.sane;
                air = std::max(air, r.air); jumped = std::max(jumped, r.jumped); slow = std::min(slow, r.slowest); fast = std::max(fast, r.fastest); kick = std::max(kick, r.kick);
                lean = std::max(lean, r.lean); mean = std::max(mean, r.leanMean); high = std::max(high, std::max(-r.sink, r.rise)); aside = std::max(aside, r.off); up = std::max(up, r.up);
            }
            char what[120];
            auto say = [&](const char* s) { std::snprintf(what, sizeof what, "%s at %.0f: %s", kindName(k), kmh, s); return what; };
            check(sane, say("only numbers"), sane);
            check(there, say("over the hill and down"), there);
            if (kmh < 60) check(air <= .1f, say("no wheel off the ground for over .1 s"), air);
            check(jumped <= .1f, say("the car never flies for over .1 s"), jumped);
            check(fast < kmh + 10.0f, say("the hill does not run away with it, km/h"), fast);
            check(slow > .6f * std::min(kmh, fast), say("nor stop it, km/h"), slow);
            check(kick < 14.0f, say("no jerk along the road, m/s2"), kick);
            check(up < kmh / 3.6f * .12f + .5f, say("it goes up as fast as the road does, m/s"), up);
            check(mean < .02f && lean < .07f, say("the body follows the grade, radians at worst"), lean);
            check(high < .2f, say("at its height over the road, metres off"), high);
            check(aside < .6f, say("in its lane"), aside);
        }

    // ---- stop and start where it is steepest --------------------------------
    float grade;
    const Vec3 at = steepest(x, grade);
    std::printf("  steepest at z %.1f: %.1f %%\n", at.z, 100 * grade);
    check(grade > .05f, "a real slope to start on", grade);
    for (int k = 0; k < (int)CarKind::Count; ++k)
        for (float fps : { 15.0f, 60.0f }) {
            Wheel w((CarKind)k);
            w.put(Vec3(x, NyRelief::street(x, at.z - 45), at.z - 45), 0.0f);
            const float dt = 1.0f / fps;
            RouteDriver driver;
            std::vector<RoutePoint> line;
            for (float z = at.z - 50; z <= at.z + 200; z += 5) line.push_back({ Vec3(x, NyRelief::street(x, z), z), 40.0f / 3.6f });
            driver.set(line);
            bool sane = true;
            auto go = [&](float secs, bool brake) {
                for (float t = 0; t < secs && sane; t += dt) {
                    CarInput in;
                    if (brake) in.brake = 1.0f; else driver.drive(w.car, in);
                    shiftForDriver(w.car, in);          // the game shifts while it brakes too
                    w.step(dt, in);
                    sane = whole(w.car);
                    if (!brake && secs > 20.0f && w.car.position().z > at.z - 6) return;
                }
            };
            go(30.0f, false);
            const float v0 = w.car.speedKmh();
            const Vec3 from = w.car.position();
            go(4.0f, true);
            const Vec3 stood = w.car.position();
            const float ran = lengthXZ(stood - from), v1 = w.car.speedKmh();
            go(6.0f, true);
            const float crept = lengthXZ(w.car.position() - stood);
            float back = 0, z0 = w.car.position().z, took = 99.0f;
            for (float t = 0; t < 12.0f && sane; t += dt) {
                CarInput in;
                driver.drive(w.car, in); shiftForDriver(w.car, in);
                w.step(dt, in);
                sane = whole(w.car);
                back = std::max(back, z0 - w.car.position().z);
                if (w.car.speedKmh() > 15.0f && w.car.position().z > z0) { took = t; break; }
            }
            char what[200];
            std::printf("  %-10s %2.0f fps: %.0f km/h, stood after %.1f m, crept %.3f m in 6 s, rolled back %.3f m, 15 km/h after %.1f s\n", kindName((CarKind)k), fps, v0, ran, crept, back, took);
            std::snprintf(what, sizeof what, "%s at %.0f fps stops uphill and stays, crept", kindName((CarKind)k), fps);
            check(sane && v0 > 15.0f && ran < 20.0f && v1 < .5f && crept < .1f, what, crept);
            std::snprintf(what, sizeof what, "%s at %.0f fps starts again uphill, seconds", kindName((CarKind)k), fps);
            check(sane && took < 10.0f, what, took);
            std::snprintf(what, sizeof what, "... without rolling back, metres");
            check(back < .6f, what, back);
        }

    // ---- left standing -------------------------------------------------------
    // As CarPlay leaves a car nobody sits in: the handbrake, neutral, nothing else.
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        float worst = 0, early = 0, tilt = 0;
        bool sane = true;
        for (float fps : { 15.0f, 60.0f }) for (float yaw : { 0.0f, PI, .5f * PI, .25f * PI }) for (float grip : { 1.0f, .6f }) {
            Wheel w((CarKind)k);
            w.car.setGrip(grip);
            w.put(at, yaw);
            CarInput in;
            in.handbrake = 1.0f; in.gearRequest = 0;
            Vec3 settled = at;
            for (int i = 0, n = (int)(60.0f * fps); i < n && sane; ++i) {
                w.step(1.0f / fps, in);
                sane = whole(w.car);
                if (i == (int)fps) { settled = w.car.position(); early = std::max(early, lengthXZ(settled - at)); }
            }
            const float d = lengthXZ(w.car.position() - settled);
            if (d > .1f) std::printf("    %s, yaw %.2f, grip %.1f, %.0f fps: %.2f m in a minute\n", kindName((CarKind)k), yaw, grip, fps, d);
            worst = std::max(worst, d); tilt = std::max(tilt, std::fabs(w.pitch() - w.road()));
        }
        std::printf("  %-10s left standing: %.3f m in the first second, %.3f m in the minute after, %.3f rad off the road\n", kindName((CarKind)k), early, worst, tilt);
        char what[120];
        std::snprintf(what, sizeof what, "%s stays where it was left, metres", kindName((CarKind)k));
        check(sane && worst < .1f && early < .2f, what, std::max(worst, early));
        std::snprintf(what, sizeof what, "%s stands along the slope, radians off", kindName((CarKind)k));
        check(tilt < .05f, what, tilt);
    }
}

// ---- the traffic --------------------------------------------------------------
struct Seen {
    RoadTally road;
    double carSeconds = 0, metres = 0, stood = 0;            // on the hill's ground only, raised or not
    int    stuck = 0, wrecks = 0;
    float  feet = 0, pitch = 0, wreck = 0;
    Vec3   feetAt, pitchAt;
    long   looked = 0;
    void add(const Seen& o) {
        road.add(o.road); carSeconds += o.carSeconds; metres += o.metres; stood += o.stood; stuck += o.stuck; wrecks += o.wrecks; looked += o.looked;
        if (o.feet > feet) { feet = o.feet; feetAt = o.feetAt; }
        if (o.pitch > pitch) { pitch = o.pitch; pitchAt = o.pitchAt; }
        wreck = std::max(wreck, o.wreck);
    }
    double mean() const { return metres / std::max(carSeconds, 1.0); }
};
static Seen watch(uint32_t seed, float secs) {
    Seen r;
    auto run = std::make_unique<DriversRun>();
    run->begin(Vec3(430, NyRelief::street(430, 600) + 1.7f, 600), seed);
    run->traffic->setGroundFn(&Ground::heightCb, &g_ground);
    // Nobody crosses on the hill, as in the game until stage 2, and not on the flat either, to compare.
    std::vector<int> off;
    for (int i : run->near_) { const Vec3 p = run->walk.crossing(i).mid; if (p.x < NyRelief::kX0 || p.x > NyRelief::kX1 || p.z < NyRelief::kZ0 || p.z > NyRelief::kZ1) off.push_back(i); }
    run->near_ = off;
    if (off.empty()) run->feet.clear();
    for (DriversRun::Walker& w : run->feet) w.cross = off[(size_t)(run->roll() * (float)off.size())];
    const float dt = 1.0f / 30.0f;
    struct Mine { float stood = 0; bool wreck = false; };
    std::unordered_map<uint32_t, Mine> mine;
    for (int i = 0, n = (int)(secs / dt); i < n; ++i) {
        run->step(dt);
        for (int c = 0; c < run->traffic->count(); ++c) {
            const TrafficCar& t = run->traffic->car(c);
            if (t.pos.x < NyRelief::kX0 || t.pos.x > NyRelief::kX1 || t.pos.z < NyRelief::kZ0 || t.pos.z > NyRelief::kZ1 || run->net.fast(t.lane)) { mine.erase(t.id); continue; }
            Mine& m = mine[t.id];
            const float feet = std::fabs(t.pos.y - t.cgHeight - NyRelief::street(t.pos.x, t.pos.z));
            if (t.wrecked()) { r.wreck = std::max(r.wreck, feet); r.wrecks += !m.wreck; m.wreck = true; continue; }
            m.wreck = false;
            r.carSeconds += dt; r.metres += t.speed * dt; r.stood += t.speed < .3f ? dt : 0.0f;
            m.stood = t.speed < .3f ? m.stood + dt : 0.0f;
            if (m.stood > 90.0f && m.stood - dt <= 90.0f) ++r.stuck;
            ++r.looked;
            if (!(feet <= r.feet)) { r.feet = std::isfinite(feet) ? feet : 1e9f; r.feetAt = t.pos; }
            const float lean = std::fabs(t.pitch - std::atan(NyRelief::grade(t.pos.x, t.pos.z, t.forward())));
            if (!(lean <= r.pitch)) { r.pitch = std::isfinite(lean) ? lean : 1e9f; r.pitchAt = t.pos; }
        }
    }
    r.road = run->tally;
    return r;
}
static std::vector<Seen> runs(int seeds, float secs, int threads) {
    std::vector<Seen> all((size_t)seeds);
    std::atomic<int> next{ 0 };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) pool.emplace_back([&] { for (int k; (k = next++) < seeds;) all[(size_t)k] = watch((uint32_t)k + 1, secs); });
    for (std::thread& t : pool) t.join();
    return all;
}
static void traffic(int seeds, float secs, int threads) {
    // One after the other: the relief is one switch for everybody.
    const double t0 = wallClock();
    const std::vector<Seen> hill = runs(seeds, secs, threads);
    NyRelief::on(false);
    const std::vector<Seen> flat = runs(seeds, secs, threads);
    NyRelief::on(true);
    Seen h, f;
    double diff = 0, sq_ = 0;
    std::printf("  seed   hill: speed standing wrecks stuck   flat: speed standing wrecks stuck\n");
    for (int k = 0; k < seeds; ++k) {
        const Seen &a = hill[(size_t)k], &b = flat[(size_t)k];
        std::printf("  %4d        %6.2f  %5.1f%%  %5d %5d         %6.2f  %5.1f%%  %5d %5d\n", k + 1, a.mean(), 100 * a.stood / std::max(a.carSeconds, 1.0), a.wrecks, a.stuck, b.mean(), 100 * b.stood / std::max(b.carSeconds, 1.0), b.wrecks, b.stuck);
        diff += a.mean() - b.mean(); sq_ += (a.mean() - b.mean()) * (a.mean() - b.mean());
        h.add(a); f.add(b);
    }
    diff /= seeds;
    const double err = seeds > 1 ? std::sqrt(std::max(0.0, sq_ / seeds - diff * diff) / (seeds - 1)) : 9.0;
    auto line = [](const char* n, const Seen& s) {
        std::printf("  %s: on the hill %.1f car hours, %.2f m/s, standing %.1f%%, wrecks %d, stood over 90 s %d; everywhere %.2f m/s, standing %.1f%%, wrecks %d, persons %d, stuck %d, reds %d, overlaps %d, longest wait %.0f s\n", n, s.carSeconds / 3600, s.mean(), 100 * s.stood / std::max(s.carSeconds, 1.0), s.wrecks, s.stuck, s.road.mean(), 100 * s.road.still(), s.road.wrecks, s.road.persons, s.road.stuck, s.road.reds, s.road.overlaps, s.road.longest);
    };
    line("hill", h); line("flat", f);
    std::printf("  the hill makes %+.3f m/s, +- %.3f; %d seeds of %.0f s twice in %.0f s\n", diff, err, seeds, secs, wallClock() - t0);
    check(h.looked > 1000 && h.road.bad == 0, "cars on the hill, and only numbers", (double)h.looked);
    check(h.feet <= .05f, "their wheels are on the street, metres off", h.feet);
    if (h.feet > .05f) std::printf("      at %.2f %.2f %.2f\n", h.feetAt.x, h.feetAt.y, h.feetAt.z);
    check(h.pitch <= .05f, "their pitch is the street's, radians off", h.pitch);
    if (h.pitch > .05f)       // a bus lies on the chord of its wheels, not on the bend under its middle
        std::printf("      at %.2f %.2f %.2f\n", h.pitchAt.x, h.pitchAt.y, h.pitchAt.z);
    check(h.wreck <= .1f, "wrecks lie on it too", h.wreck);
    check(f.feet <= .001f && f.pitch <= .001f, "and on the flat all is flat", f.feet);
    const double stoodH = h.stood / std::max(h.carSeconds, 1.0), stoodF = f.stood / std::max(f.carSeconds, 1.0);
    check(h.mean() > .92 * f.mean() - 2 * err, "as fast as on the flat, share", h.mean() / std::max(f.mean(), .01));
    check(stoodH < stoodF + .05, "no more of them stand, share more", stoodH - stoodF);
    check(h.stuck <= f.stuck + 2 + (int)(2 * std::sqrt((double)f.stuck)), "nobody is stuck who would not be on the flat, more", h.stuck - f.stuck);
    check(h.wrecks <= f.wrecks + 2 + (int)(3 * std::sqrt((double)f.wrecks)), "no more crashes, more", h.wrecks - f.wrecks);
}

int main(int argc, char** argv) {
    NyRelief::on(true);
    RoadNet& net = DriversRun::roads();                       // made here, before the threads ask for it
    g_city.build(net);
    { static const NyDetail none; NyRelief::settle(g_city, none); }
    { Shore s; NewYork::setShore(s); g_water.setShore(s); }
    g_ground.setWater(&g_water);
    const bool onlyCars = argc > 1 && !std::strcmp(argv[1], "cars"), onlyTraffic = argc > 1 && !std::strcmp(argv[1], "traffic");
    if (!onlyTraffic) cars(net);
    if (!onlyCars) traffic(argc > 2 ? std::max(1, std::atoi(argv[2])) : 12, argc > 3 ? (float)std::atof(argv[3]) : 120.0f, argc > 4 ? std::max(1, std::atoi(argv[4])) : 4);
    std::printf("%d of %d failed\n", g_bad, g_all);
    return g_bad ? 1 : 0;
}
