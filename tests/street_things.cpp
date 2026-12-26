// =============================================================================
//  street_things.cpp - a car knocks the street down: what it costs, where things
//  end up, and that neither the frame rate, nor the place, nor a hill changes it.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\street_things.cpp
//       src\game\StreetHit.cpp src\world\StreetKinds.cpp
//       src\phys\Break.cpp src\phys\BreakNet.cpp src\phys\Shatter.cpp src\phys\PropDef.cpp src\phys\PhysMaterial.cpp
//       src\phys\Collide.cpp src\phys\World.cpp src\phys\Rigid.cpp src\phys\Soft.cpp src\phys\Static.cpp src\phys\Jobs.cpp
//       src\phys\Hull.cpp src\phys\Constraint.cpp src\phys\Rope.cpp src\phys\SoftContact.cpp
// =============================================================================
#include <algorithm>
#include <cstdio>
#include "../src/game/StreetHit.h"
#include "../src/phys/PropDef.h"
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-62s %.4g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}
static float g_slope = 0.0f;
static Vec3  g_at;
static float ground(void*, float, float z) { return g_slope * (z - g_at.z); }

struct Out {
    float lost = 0, turned = 0, far_ = 0, under = 0, high = 0, asleepAt = -1, worst = 0, mean = 0, side = 0;
    int down = 0, awake = 0, pieces = 0;
};
struct Setup { float kmh = 50, off = 0.15f, fps = 60, slope = 0, seconds = 7; Vec3 at; int copies = 1; bool wall = false; };

static Out drive(StreetKind kind, const Setup& s) {
    g_slope = s.slope; g_at = s.at;
    std::vector<StreetThing> all;
    for (int i = 0; i < s.copies; ++i) {
        const Vec3 p = s.at + Vec3(s.copies > 1 ? 0.7f * (float)(i % 3 - 1) : 0.0f, 0, 1.2f * (float)(i / 3));
        all.push_back({ kind, Vec3(p.x, ground(nullptr, p.x, p.z), p.z), 0.0f, kind == StreetKind::Lamp ? 7.6f : 3.6f });
    }
    StreetHit w;
    w.init(all, &ground, nullptr);
    if (s.wall) w.setWalls({ { s.at + Vec3(1.3f, 2, 0), Vec3(0.5f, 2, 60) } });
    StreetCar car;
    car.half = Vec3(0.9f, 0.55f, 2.2f);
    car.mass = 1400;
    car.vel = Vec3(0, 0, s.kmh / 3.6f);
    car.center = s.at + Vec3(s.off, 0, -2.2f - 12.0f);
    float yaw = 0;
    Out o;
    const float dt = 1.0f / s.fps, v0 = car.vel.z;
    const int frames = (int)(s.seconds * s.fps);
    bool gone = false;
    double sum = 0;
    for (int f = 0; f < frames; ++f) {
        car.center += car.vel * dt;
        yaw += car.spin.y * dt;
        car.center.y = 0.73f + ground(nullptr, car.center.x, car.center.z);
        car.vel.y = s.slope * car.vel.z;
        car.rot = Quat::rotY(yaw);
        const StreetPush p = w.update(dt, gone ? nullptr : &car, s.at, Vec3(0, 0, 1));
        if (p.any) { car.vel += p.dv; car.center += p.dx; car.spin.y += p.dw; yaw += p.dyaw; }
        sum += w.stats().ms; o.worst = std::max(o.worst, w.stats().ms);
        if (!gone && car.center.z > s.at.z - 2.4f && (float)f * dt < 12.0f / v0 + 0.5f) { o.lost = v0 - lengthXZ(car.vel); o.turned = car.spin.y * RAD2DEG; }
        if (car.center.z > s.at.z + 25 || (float)f * dt > 12.0f / v0 + 1.2f) gone = true;
        for (const StreetPiece& q : w.pieces()) {
            const float h = q.pos.y - ground(nullptr, q.pos.x, q.pos.z);
            o.side = std::max(o.side, q.pos.x - s.at.x);
            o.high = std::max(o.high, h); o.under = std::min(o.under, h);
        }
        if (w.stats().down && !w.stats().awake) { if (o.asleepAt < 0) o.asleepAt = (float)f * dt - 12.0f / v0; } else o.asleepAt = -1;
    }
    for (const StreetPiece& q : w.pieces()) o.far_ = std::max(o.far_, lengthXZ(q.pos - s.at));
    o.down = w.stats().down; o.awake = w.stats().awake; o.pieces = (int)w.pieces().size(); o.mean = (float)(sum / frames);
    return o;
}

int main() {
    std::printf("what each is made of\n");
    for (int k = 0; k < (int)StreetKind::Count; ++k) {
        std::vector<std::string> said;
        const PropDef d = streetDef({ (StreetKind)k, Vec3(), 0, k == (int)StreetKind::Lamp ? 7.6f : 3.6f });
        int bad = 0;
        propCheck(d, &said);
        for (const std::string& s : said) if (s.find("kg") == std::string::npos && s.find("weigh") == std::string::npos) { ++bad; std::printf("       %s: %s\n", streetName((StreetKind)k), s.c_str()); }
        check(bad == 0 && !d.pieces.empty(), streetName((StreetKind)k), bad);
    }
    // The car's loss in km/h at 20, 50 and 90 (docs/physics/STREET.md 3.2), the most a thing may slide at 90:
    // the car keeps its speed and shoves it along for 25 m first.
    struct Want { StreetKind k; float lo[3], hi[3], far_; } want[] = {
        { StreetKind::Signal,  { 1.5f, 1.5f, 2 }, { 8, 7, 9 }, 70 },
        { StreetKind::Hydrant, { 1, 2, 3.5f }, { 5, 7, 10 }, 60 },
        { StreetKind::Bin,     { .2f, .6f, 1 }, { 1.2f, 3, 5 }, 60 },
        { StreetKind::Lamp,    { 3, 2.5f, 3 }, { 20, 12, 12 }, 70 },
        { StreetKind::Lantern, { 1.5f, 1.5f, 2 }, { 9, 8, 10 }, 70 },
        { StreetKind::Cone,    { 0, 0, 0 }, { .3f, .6f, 1 }, 40 },
        { StreetKind::Barrier, { 0, .1f, .2f }, { .9f, 2, 3.5f }, 45 } };
    const float speeds[3] = { 20, 50, 90 };
    std::printf("square on, 60 fps:   km/h lost | flies m, up m | asleep s | parts | worst ms\n");
    for (const Want& q : want) for (int i = 0; i < 3; ++i) {
        Setup s; s.kmh = speeds[i];
        const Out o = drive(q.k, s);
        std::printf("   %-8s %3.0f  %6.2f | %5.1f %5.2f | %5.1f | %d | %.2f\n", streetName(q.k), speeds[i], o.lost * 3.6f, o.far_, o.high, o.asleepAt, o.pieces, o.worst);
        char t[90];
        std::snprintf(t, sizeof t, "%s at %.0f: down, and it costs what it should", streetName(q.k), speeds[i]);
        check(o.down == 1 && o.lost * 3.6f >= q.lo[i] - 0.01f && o.lost * 3.6f <= q.hi[i], t, o.lost * 3.6f);
        std::snprintf(t, sizeof t, "%s at %.0f: near enough, asleep in 6 s, above ground", streetName(q.k), speeds[i]);
        check(o.far_ <= q.far_ && o.asleepAt >= 0 && o.asleepAt <= 6.0f && o.under > -0.05f, t, o.far_);
    }
    std::printf("clipped with the wing at 50 km/h\n");
    for (StreetKind k : { StreetKind::Hydrant, StreetKind::Signal, StreetKind::Lamp }) {
        Setup s; s.off = -0.85f;
        const Out o = drive(k, s);
        check(o.down == 1 && std::fabs(o.turned) > 3.0f, streetName(k), o.turned);
    }
    std::printf("the same whatever the frame rate, far out, on a hill: worst difference of the mean of 5 places, km/h\n");
    for (StreetKind k : { StreetKind::Hydrant, StreetKind::Bin, StreetKind::Lamp }) {
        const Setup base;
        Setup v[5]; v[0].fps = 30; v[1].fps = 15; v[2].at = Vec3(3500, 0, 1740); v[3].slope = 0.075f; v[4].fps = 15; v[4].at = Vec3(3500, 0, 1740);
        auto mean = [&](Setup s) { float m = 0; s.seconds = 2.2f; for (int i = 0; i < 5; ++i) { s.off = -0.4f + 0.2f * (float)i; m += drive(k, s).lost * 3.6f / 5; } return m; };
        const float m0 = mean(base);
        float worst = 0;
        for (const Setup& s : v) worst = std::max(worst, std::fabs(mean(s) - m0));
        check(worst < std::max(0.15f * m0, 0.4f), streetName(k), worst);
    }
    std::printf("many at once\n");
    { Setup s; s.copies = 24; s.kmh = 60; const Out o = drive(StreetKind::Cone, s); check(o.mean < 1.0f && o.under > -0.05f, "24 cones, ms a frame", o.mean); std::printf("       worst frame %.2f ms\n", o.worst); }
    { Setup s; s.copies = 24; s.kmh = 60; const Out o = drive(StreetKind::Bin, s); check(o.mean < 1.0f && o.under > -0.05f, "24 bins, ms a frame", o.mean); std::printf("       worst frame %.2f ms\n", o.worst); }
    { Setup s; s.wall = true; s.kmh = 90; const Out o = drive(StreetKind::Bin, s); check(o.side < 1.0f, "a wall beside the road keeps the bin on it", o.side); check(o.lost * 3.6f < 5, "and not the stand-in: that is the chassis' business", o.lost * 3.6f); }
    std::printf("home again\n");
    {
        std::vector<StreetThing> all;
        for (int i = 0; i < 3000; ++i) all.push_back({ StreetKind::Bin, Vec3(7.0f * (float)(i % 60), 0, 7.0f * (float)(i / 60)), 0, 1 });
        g_slope = 0;
        StreetHit w;
        w.init(all, &ground, nullptr);
        int gone = 0, back = 0;
        w.onChange = [&](int, bool d) { ++(d ? gone : back); };
        StreetCar car; car.half = Vec3(.9f, .55f, 2.2f); car.mass = 1400; car.vel = Vec3(0, 0, 25); car.center = Vec3(14, .73f, -20);
        float most = 0; double sum = 0; int n = 0;
        for (; car.center.z < 330; ++n) { car.center += car.vel * (1 / 60.0f); const StreetPush p = w.update(1 / 60.0f, &car, car.center, Vec3(0, 0, 1)); car.vel = Vec3(0, 0, 25); (void)p; most = std::max(most, w.stats().ms); sum += w.stats().ms; }
        check(gone >= 48, "a row of bins, every one down", gone);
        check(w.find(Vec3(14, 5, 70)) >= 0 && w.down(Vec3(14, 0, 70)) && !w.down(Vec3(56, 0, 70)) && w.find(Vec3(15, 0, 70)) < 0, "found by where it stood", 1);
        std::printf("       planting on the go at 90 km/h: mean %.2f ms, worst %.2f ms\n", sum / n, most);
        check(sum / n < 1.0, "cost of driving past 3000 things, ms", sum / n);
        for (int i = 0; i < 200; ++i) w.update(1 / 60.0f, nullptr, Vec3(2000, 0, 0), Vec3(0, 0, 1));
        check(back == gone && w.stats().down == 0 && w.pieces().empty(), "all put back once nobody is near", back);
    }
    {   // stops among what it has knocked down: everything goes to sleep and it is left alone
        StreetHit w;
        w.init({ { StreetKind::Signal, Vec3(0.2f, 0, 0), 0, 3.55f }, { StreetKind::Bin, Vec3(-0.3f, 0, 1.5f), 0, 1 }, { StreetKind::Cone, Vec3(0.4f, 0, 2.5f), 0, 1 } }, nullptr, nullptr);
        StreetCar c;
        c.center = Vec3(0, 0.65f, -5); c.half = Vec3(0.92f, 0.45f, 2.2f); c.mass = 1300; c.vel = Vec3(0, 0, 9);
        int pushed = 0;
        for (int i = 0; i < 540; ++i) {
            const float v = length(c.vel), slow = std::min(v, 8.0f / 60.0f);
            if (v > 0) c.vel -= c.vel * (slow / v);
            c.center += c.vel / 60.0f;
            const StreetPush p = w.update(1 / 60.0f, &c, c.center, Vec3(0, 0, 1));
            c.vel += p.dv; c.center += p.dx;
            if (i >= 480 && p.any) ++pushed;
        }
        check(w.stats().down >= 2 && w.stats().awake == 0 && pushed == 0, "a car stopped among them: all asleep, no pushes", w.stats().awake + pushed);
        w.shutdown();
    }
    {   // put down on top of a post: it neither throws the car off nor falls
        StreetHit w;
        w.init({ { StreetKind::Signal, Vec3(0.5f, 0, 0.4f), 0, 3.55f }, { StreetKind::Bin, Vec3(0, 0, 8), 0, 1 } }, nullptr, nullptr);
        StreetCar c;
        c.center = Vec3(0, 0.65f, 0); c.half = Vec3(0.92f, 0.45f, 2.2f); c.mass = 1300; c.vel = Vec3(0, 0, 14);
        float took = 0;
        for (int i = 0; i < 12; ++i) { c.center += c.vel / 60.0f; const StreetPush p = w.update(1 / 60.0f, &c, c.center, Vec3(0, 0, 1)); took += length(p.dv); }
        check(took < 0.01f && !w.down(Vec3(0.5f, 0, 0.4f)), "a car put down on a post is let out, m/s", took);
        for (int i = 0; i < 40; ++i) { c.center += c.vel / 60.0f; w.update(1 / 60.0f, &c, c.center, Vec3(0, 0, 1)); }
        check(w.down(Vec3(0, 0, 8)), "and hits what stands further on", 1);
        c.vel = Vec3(0, 0, 5); c.center = Vec3(4, 0.65f, -6);                 // the post gets planted from beside it...
        for (int i = 0; i < 10; ++i) { c.center += c.vel / 60.0f; w.update(1 / 60.0f, &c, c.center, Vec3(0, 0, 1)); }
        const int stood = w.stats().planted;
        c.center = Vec3(0, 0.65f, 0); took = 0;                                // ... and then the car is put on it
        for (int i = 0; i < 12; ++i) { c.center += c.vel / 60.0f; const StreetPush p = w.update(1 / 60.0f, &c, c.center, Vec3(0, 0, 1)); took += length(p.dv); }
        check(stood > 0 && took < 0.01f && !w.down(Vec3(0.5f, 0, 0.4f)), "nor off one that was planted before, m/s", took);
        w.shutdown();
    }
    std::printf(g_fail ? "\n%d FAILED\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail != 0;
}
