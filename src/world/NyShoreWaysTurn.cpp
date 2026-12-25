// NyShoreWaysTurn.cpp - the rides that turn or bump, and every seat on the shore.
// See NyShoreWays.h.
#include "NyShoreWays.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace pm {
namespace nyshore {
namespace {
constexpr float kG = 9.81f;
const Vec3 kY(0, 1, 0);
Vec3 way(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
float dice01(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (float)(s >> 8) * (1.0f / 16777216.0f);
}
double inCycle(double t, double cycle) { return t - std::floor(t / cycle) * cycle; }
}

// ================================= the teacups ================================
const Rounds kCupRounds{ 84.0, 24.0f, 9.0f, 5.0f };
float discAngle(double t) { return turnOf(kCupRounds.turned(t)); }
float tableAngle(double t, int n) { return turnOf(-kCupRounds.turned(t) * 1.6 + (double)n * .19); }
float cupAngle(double t, int cup) {
    // Each is turned by its riders, some more than others, back and forth with the ride's own pace.
    const double u = kCupRounds.turned(t);
    return turnOf(u * (1.4 + .35 * (cup % 5)) * (cup % 2 ? 1 : -1) + .55 * std::sin(u * TWO_PI * .5 + cup));
}
Vec3 tableMiddle(double t, int n) { return kCups + Vec3(0, .34f, 0) + way(discAngle(t) + TWO_PI * (float)n / kTables) * kTableAt; }
Vec3 cupMiddle(double t, int cup) {
    const int n = cup / kCupsEach;
    return tableMiddle(t, n) + Vec3(0, .06f, 0) + way(tableAngle(t, n) + TWO_PI * (float)(cup % kCupsEach) / kCupsEach) * kCupAt;
}

// ================================= the dodgems ================================
// Two minutes of twelve bad drivers, driven once when first asked for and then
// remembered; at the end every car is steered back to where it stood.
Plot dodgemFloor() { return { kDodgems.x0 + 1.6f, kDodgems.z0 + 1.6f, kDodgems.x1 - 1.6f, kDodgems.z1 - 1.6f }; }
namespace {
constexpr float kFloorY = .32f;
constexpr int kRate = 30;
struct Bump {
    float x, z, yaw, speed, jolt;
};
struct Film {
    std::vector<std::array<Bump, kDodgemCars>> frame;
};
const Film& film() {
    static const Film whole = [] {
        Film f;
        struct Car {
            Vec3 at, v, home;
            float yaw, homeYaw, jolt, wheel;
            Vec3 goal;
            float bored;
            uint32_t rng;
        };
        std::array<Car, kDodgemCars> car{};
        const Plot p = dodgemFloor();
        for (int i = 0; i < kDodgemCars; ++i) {    // parked nose out along both long sides
            Car& c = car[(size_t)i];
            const bool south = i < kDodgemCars / 2;
            const float t = ((float)(i % (kDodgemCars / 2)) + .5f) / (float)(kDodgemCars / 2);
            c.home = c.at = Vec3(lerpf(p.x0 + 1.4f, p.x1 - 1.4f, t), 0, south ? p.z0 + 1.35f : p.z1 - 1.35f);
            c.homeYaw = c.yaw = south ? 0.0f : PI;
            c.rng = 0x9E37u * (uint32_t)(i + 3) + 11u;
            c.goal = c.at;
        }
        const float run = (float)kDodgemCycle - kDodgemStill;
        const int sub = 4, frames = (int)(run * kRate);
        const float dt = 1.0f / (float)(kRate * sub);
        for (int n = 0; n <= frames; ++n) {
            std::array<Bump, kDodgemCars> now;
            for (int i = 0; i < kDodgemCars; ++i) {
                const Car& c = car[(size_t)i];
                now[(size_t)i] = { c.at.x, c.at.z, c.yaw, length(c.v), c.jolt };
            }
            f.frame.push_back(now);
            const float left = run - (float)n / kRate;
            for (int k = 0; k < sub; ++k) {
                for (int i = 0; i < kDodgemCars; ++i) {
                    Car& c = car[(size_t)i];
                    const bool homing = left < 17.0f - .5f * (float)(i % 6);
                    c.bored -= dt;
                    if (homing) c.goal = c.home + way(c.homeYaw) * (left > 6 ? 2.2f : 0.0f);
                    else if (c.bored < 0 || length(c.goal - c.at) < 1.5f) {
                        c.bored = 1.5f + 3 * dice01(c.rng);
                        const float r = dice01(c.rng);
                        if (r < .6f) {
                            const Car& o = car[(size_t)((i + 1 + (int)(dice01(c.rng) * (kDodgemCars - 1))) % kDodgemCars)];
                            c.goal = o.at + o.v * .7f;
                        }    // at somebody
                        else
                            c.goal = Vec3(lerpf(p.x0 + 2, p.x1 - 2, dice01(c.rng)), 0, lerpf(p.z0 + 2, p.z1 - 2, dice01(c.rng)));
                    }
                    const Vec3 to = c.goal - c.at;
                    const float far_ = length(to), want = std::atan2(to.x, to.z), off = wrapPi(want - c.yaw);
                    c.wheel = damp(c.wheel, clampf(off * 1.8f, -1.9f, 1.9f), 7, dt);
                    const float top = homing ? std::min(2.0f, far_ * .9f) : 3.1f, push = std::fabs(off) > 1.9f && !homing ? -.3f : 1.0f;
                    if (far_ > .12f || !homing) c.yaw += c.wheel * dt * (homing ? 1.0f : 1.0f);
                    const Vec3 nose = way(c.yaw), sideways = c.v - nose * dot(c.v, nose);
                    c.v = c.v +
                          nose * (clampf(top * push * (homing ? std::max(std::cos(off), 0.0f) : 1.0f) - dot(c.v, nose), -3.5f, 3.0f) * 2.2f * dt) -
                          sideways * std::min(1.0f, 4.5f * dt);
                    c.jolt = std::max(0.0f, c.jolt - 1.6f * dt);
                    c.at += c.v * dt;
                }
                for (int i = 0; i < kDodgemCars; ++i)
                    for (int j = i + 1; j < kDodgemCars; ++j) {
                        Car &a = car[(size_t)i], &b = car[(size_t)j];
                        const Vec3 d = b.at - a.at;
                        const float gap = length(d), deep = 2 * kDodgemR - gap;
                        if (deep <= 0 || gap < 1e-4f) continue;
                        const Vec3 m = d * (1 / gap);
                        a.at -= m * (.5f * deep);
                        b.at += m * (.5f * deep);
                        const float in = dot(a.v - b.v, m);
                        if (in <= 0) continue;
                        a.v -= m * (.85f * in);
                        b.v += m * (.85f * in);
                        if (in > .8f) a.jolt = b.jolt = std::max({ a.jolt, b.jolt, std::min(1.0f, in / 3) });
                    }
                for (Car& c : car) {
                    auto edge = [&](float& x, float& v, float lo, float hi) {
                        if (x < lo) {
                            x = lo;
                            if (v < -.8f) c.jolt = std::max(c.jolt, std::min(1.0f, -v / 3));
                            v = std::fabs(v) * .5f;
                        }
                        if (x > hi) {
                            x = hi;
                            if (v > .8f) c.jolt = std::max(c.jolt, std::min(1.0f, v / 3));
                            v = -std::fabs(v) * .5f;
                        }
                    };
                    edge(c.at.x, c.v.x, p.x0 + kDodgemR, p.x1 - kDodgemR);
                    edge(c.at.z, c.v.z, p.z0 + kDodgemR, p.z1 - kDodgemR);
                }
            }
        }
        // The attendant pushes them straight: the last four seconds lead into the parked places.
        const int last = 4 * kRate;
        for (int n = 0; n <= last; ++n)
            for (int i = 0; i < kDodgemCars; ++i) {
                Bump& b = f.frame[f.frame.size() - 1 - (size_t)n][(size_t)i];
                const float u = 1 - smootherstep01((float)n / (float)last);
                const Car& c = car[(size_t)i];
                b.x = lerpf(b.x, c.home.x, u);
                b.z = lerpf(b.z, c.home.z, u);
                b.yaw = b.yaw + wrapPi(c.homeYaw - b.yaw) * u;
                b.speed *= 1 - u;
                b.jolt *= 1 - u;
            }
        return f;
    }();
    return whole;
}
}
bool dodgemsRun(double t) { return inCycle(t, kDodgemCycle) > kDodgemStill; }
Dodgem dodgem(double t, int i) {
    const auto& f = film().frame;
    const float s = std::max(0.0f, (float)inCycle(t, kDodgemCycle) - kDodgemStill) * kRate;
    const size_t a = std::min((size_t)s, f.size() - 1), b = std::min(a + 1, f.size() - 1);
    const Bump &p = f[a][(size_t)i], &q = f[b][(size_t)i];
    const float u = clampf(s - (float)a, 0, 1);
    return { Vec3(lerpf(p.x, q.x, u), kFloorY, lerpf(p.z, q.z, u)), p.yaw + wrapPi(q.yaw - p.yaw) * u, lerpf(p.speed, q.speed, u),
        lerpf(p.jolt, q.jolt, u) };
}

// ================================== the seats ==================================
const RideInfo& rideInfo(Ride r) {
    static const RideInfo info[kRides] = {
        { "The Mad Tea", "spin in a cup", 500, kTables * kCupsEach * 3, Vec3(2970, .34f, -729.2f), Vec3(2968.4f, .34f, -729.4f), 1.7f },
        { "Bump Hall", "drive a dodgem", 700, kDodgemCars, Vec3(3051, .32f, -728.9f), Vec3(3049, .32f, -728.9f), 1.9f },
        { "Hotel Mortlake", "check in to the ghost hotel", 700, kGhostCars * 2, Vec3(3008, .16f, -719.9f), Vec3(3012, .16f, -719.9f), 1.8f },
        { "Sawmill Run", "take a log", 800, kLogs * 4, Vec3(2972, 1.2f, -795.6f), Vec3(2975, 1.2f, -795.6f), 1.8f },
        { "The Sandpiper", "ride the little train", 300, (kWaggons - 1) * 4, Vec3(3070.8f, .20f, -737), Vec3(3070.8f, .20f, -739.5f), 1.7f },
    };
    return info[(int)r];
}
Pose seat(Ride r, double t, int i) {
    Pose p;
    switch (r) {
    case Ride::Cups: {
        const int cup = i / 3;
        const float a = cupAngle(t, cup) + TWO_PI * (float)(i % 3) / 3;
        p.fwd = -way(a);
        p.pos = cupMiddle(t, cup) + way(a) * .62f + Vec3(0, .56f, 0);
        return p;
    }
    case Ride::Dodgems: {
        const Dodgem d = dodgem(t, i);
        p.fwd = way(d.yaw);
        p.pos = d.at + Vec3(0, .50f, 0) - p.fwd * .30f;
        return p;
    }
    case Ride::Ghost:
        p = ghostCar(t, i / 2);
        p.pos = p.at(i % 2 ? .30f : -.30f, .62f, -.18f);
        return p;
    case Ride::Flume:
        p = logBoat(t, i / 4);
        p.pos = p.at(0, .28f, .85f - .62f * (float)(i % 4));
        return p;
    case Ride::Little:
        p = waggon(t, 1 + i / 4);
        p.pos = p.at(i % 2 ? .26f : -.26f, .52f, i % 4 < 2 ? .42f : -.42f);
        return p;
    default: return p;
    }
}
float seatLeft(Ride r, double t, int i) {
    switch (r) {
    case Ride::Cups: return kCupRounds.left(t);
    case Ride::Dodgems: {
        const double in = inCycle(t, kDodgemCycle);
        return in < kDodgemStill ? kDodgemStill - (float)in : (float)(in - kDodgemCycle);
    }
    case Ride::Ghost: return corridors().left(t, i / 2, kGhostCars);
    case Ride::Flume: return channel().left(t, i / 4, kLogs);
    case Ride::Little: return littleTrack().left(t, 0, 1);
    default: return -1;
    }
}
int freeSeat(Ride r, double t) {
    const RideInfo& info = rideInfo(r);
    int best = -1;
    float near_ = 1e9f;
    for (int i = 0; i < info.seats; ++i) {
        if (seatLeft(r, t, i) < 1.5f) continue;
        const float d = length(seat(r, t, i).pos - info.gate);
        const float want = d - (r == Ride::Flume && i % 4 == 0 ? .5f : 0.0f);    // the front of the log is worth a step more
        if (want < near_) {
            near_ = want;
            best = i;
        }
    }
    return best;
}

// ================================== the stalls =================================
const StallAt& stallAt(Stall s) {
    static const StallAt all[kStalls] = {
        { Stall::Rings, Vec3(2964.0f, 0, kMidwayZ - 3.2f), PI, 3.4f, "RING O ROSES", 200 },
        { Stall::Gallery, Vec3(2975.0f, 0, kMidwayZ - 3.2f), PI, 5.2f, "DEAD EYE", 300 },
        { Stall::Pistols, Vec3(2987.0f, 0, kMidwayZ - 3.2f), PI, 4.4f, "REGATTA", 300 },
        { Stall::Striker, Vec3(3022.0f, 0, kMidwayZ - 3.2f), PI, 1.4f, "RING THE BELL", 200 },
        { Stall::Bottles, Vec3(3000.5f, 0, kMidwayZ - 3.2f), PI, 3.6f, "MILK ROUND", 300 },
        { Stall::Hoops, Vec3(3011.0f, 0, kMidwayZ - 3.2f), PI, 3.6f, "SWISH", 300 },
    };
    return all[(int)s];
}
}    // namespace nyshore
}    // namespace pm
