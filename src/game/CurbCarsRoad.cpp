// CurbCarsRoad.cpp - see the header.
#include "CurbCarsRoad.h"
#include "StreetFleet.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float dice(uint32_t seed, uint32_t what) {
    uint32_t h = seed * 2654435761u ^ (what * 0x9E3779B9u);
    h ^= h >> 15; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return (float)(h >> 8) / 16777216.0f;
}
bool boxy(NyCarSort s) { return s == NyCarSort::Van || s == NyCarSort::Lorry; }
constexpr int bit(NyCarLamp l) { return 1 << (int)l; }
} // namespace

// ================================ the traffic ================================
CurbRoadCar curbRoadCar(uint32_t seed, float hour) {
    const bool work = hour > 7 && hour < 19, late = hour > 22 || hour < 5;
    float share[kNyCars], all = 0;
    for (int i = 0; i < kNyCars; ++i) {
        const NyCarInfo& f = nyCarInfo((NyCarId)i);
        float w = f.common;
        if (f.year < 1978) w *= .35f;                                               // taken out on Sundays
        if (boxy(f.sort)) w *= work ? 1.6f : .3f;
        if (!streetFleetOn() && (NyCarId)i == NyCarId::Requiem) w = hour > 9 && hour < 15 ? .4f : 0;
        if ((NyCarId)i == NyCarId::Embassy) w = work ? .8f : 1.6f;
        if (f.sort == NyCarSort::Cab) w = 0;
        all += share[i] = w;
    }
    share[(int)NyCarId::Fareway] = all * (late ? .75f : .33f);                      // three in seven at night, one in four by day
    all += share[(int)NyCarId::Fareway];
    float r = dice(seed, 1) * all;
    int id = (int)NyCarId::Civility;
    for (int i = 0; i < kNyCars; ++i) { if (share[i] > 0) id = i; if ((r -= share[i]) < 0) break; }
    CurbRoadCar c;
    c.model = (NyCarId)id;
    const NyCarInfo& f = nyCarInfo(c.model);
    c.look = dice(seed, 2) < (f.year < 1990 ? .4f : .22f) ? 1 : 0;
    const float p = dice(seed, 3);
    c.paint = f.paint[p < .37f ? 0 : p < .63f ? 1 : p < .83f ? 2 : 3] * (.92f + .16f * dice(seed, 4));
    return c;
}

CurbPose curbRoadPose(const CurbRoadCar& car, const CurbRoadState& s) {
    CurbPose p;
    p.model = car.model; p.look = car.look; p.paint = car.paint;
    p.yaw = s.yaw; p.pitch = s.pitch; p.steer = s.steer; p.spin = s.wheelSpin;
    p.moving = true;
    // From the centre of mass down to the ground, the way the car stands.
    p.pos = Vec3(s.pos.x, s.pos.y - curbChassis(car.model).cgHeight, s.pos.z);
    if (streetFleetOn()) p.pos += Vec3(std::sin(s.yaw), 0, std::cos(s.yaw)) * streetFleetOrigin(car.model).z;
    if (s.damage > .22f) p.broken |= 1 << (int)NyCarPane::Screen;
    if (s.damage > .45f) p.broken |= 1 << (int)NyCarPane::Left;
    if (s.damage > .55f) {                                                          // it goes no further
        p.broken = (1 << kNyCarPanes) - 1;
        p.flat = 1;
        p.roll = .10f * s.damage;
        p.pitch -= .04f * s.damage;
        p.pos.y -= .05f;
        return p;                                                                   // and its lamps are out
    }
    if (s.night > .05f) p.lit |= bit(NyCarLamp::Head) | bit(NyCarLamp::Tail);
    if (s.brakeLight > .1f) p.lit |= bit(NyCarLamp::Stop);
    if (std::fmod(s.clock, .72f) < .38f) {
        if (s.blinker >= 1.5f || s.blinker < -.5f) p.lit |= bit(NyCarLamp::TurnLeft);
        if (s.blinker > .5f) p.lit |= bit(NyCarLamp::TurnRight);
    }
    return p;
}
Vec3 curbHeadlight(const CurbRoadCar& car, const CurbRoadState& s, Vec3& ahead) {
    const NyCarInfo& f = nyCarInfo(car.model);
    const Vec3 dir(std::sin(s.yaw), 0, std::cos(s.yaw));
    const float grade = Land::gradeAt(s.pos.x, s.pos.z, dir);                       // its nose is higher uphill, and looks up it
    ahead = normalize(dir + Vec3(0, -.22f + grade, 0));
    return Vec3(s.pos.x, s.pos.y - curbChassis(car.model).cgHeight + .47f * f.belt + .15f + grade * (.5f * f.len + .15f), s.pos.z) + dir * (.5f * f.len + .15f);
}

// ================================ the physics ================================
CarKind curbKind(NyCarId id) {
    if (streetFleetOn()) return streetFleetKind(id);
    const NyCarInfo& f = nyCarInfo(id);
    if (id == NyCarId::Wisp) return CarKind::EV;
    if (id == NyCarId::Quillon || id == NyCarId::Moonliner || id == NyCarId::Promenade) return CarKind::Muscle;
    switch (f.sort) {
    case NyCarSort::Sports: return CarKind::Sports;
    case NyCarSort::Large: case NyCarSort::Special: return f.wide > 1.95f ? CarKind::Muscle : CarKind::Hatchback;
    case NyCarSort::Van: case NyCarSort::Lorry: case NyCarSort::Pickup: return CarKind::Van;
    case NyCarSort::Coupe: return CarKind::HotHatch;
    default: return CarKind::Hatchback;
    }
}

ChassisSpec curbChassis(NyCarId id) {
    if (streetFleetOn()) return carChassis(streetFleetKind(id));
    const NyCarInfo& f = nyCarInfo(id);
    ChassisSpec c = carChassis(curbKind(id));
    const bool old = f.year < 1980, tall = f.high > 1.65f;
    c.mass = f.mass;
    c.wheelbase = f.axleF - f.axleR;
    c.trackFront = c.trackRear = 2 * f.track;
    // The heavy end: what sits between the axles is balanced so that the middle of the
    // body is as near the centre of mass as a car allows; curbOrigin() has the rest.
    c.frontWeight = clampf(-f.axleR / c.wheelbase, .42f, .58f);
    c.cgHeight = f.wheel + (tall ? .12f + .10f * (f.high - 1.65f) : .20f) * (f.high / 1.45f);
    c.bodyLength = f.len; c.bodyWidth = f.wide; c.bodyHeight = f.high;
    c.groundClearance = std::max(.12f, .5f * f.wheel);
    c.rollInertiaScale = boxy(f.sort) ? .85f : tall ? .78f : .70f;
    c.tyre.radius = f.wheel;
    c.tyre.width = clampf(.11f * f.wide, .15f, .26f);
    c.tyre.inertia = .9f * sq(f.wheel / .32f) * (f.mass > 2200 ? 1.5f : 1.0f);
    // Rubber and springs of its year.
    c.tyre.mu = f.sort == NyCarSort::Sports ? 1.12f : old ? .86f : boxy(f.sort) ? .92f : f.year < 1995 ? .95f : 1.03f;
    c.sus.rideFreqFront = f.sort == NyCarSort::Sports ? 1.75f : old ? 1.10f : 1.32f;
    c.sus.rideFreqRear = c.sus.rideFreqFront * (f.sort == NyCarSort::Pickup || f.sort == NyCarSort::Lorry ? 1.35f : 1.12f);
    c.sus.antiRollFront = old ? .30f : tall ? .52f : .42f;
    c.sus.antiRollRear = .6f * c.sus.antiRollFront;
    c.brakeTorque = f.mass * 9.81f * f.wheel * (old ? .95f : 1.25f);                // drums stop at under one g with luck
    c.handbrake = .38f * c.brakeTorque;
    c.abs = f.year >= 1992; c.tcs = f.year >= 2000; c.esc = f.year >= 2005;
    c.dragArea = (old ? .46f : boxy(f.sort) ? .42f : .32f) * f.wide * f.high * .85f;
    c.steerMax = (f.len < 4 ? 39.0f : f.len > 5.4f ? 36.0f : 35.0f) * DEG2RAD;
    c.displacement = 0;
    return c;
}

CarSetup curbSetup(NyCarId id) {
    if (streetFleetOn()) { CarSetup own; own.pt = carSpec(streetFleetKind(id)); own.ch = curbChassis(id); return own; }
    const NyCarInfo& f = nyCarInfo(id);
    CarSetup s;
    s.pt = carSpec(curbKind(id));
    s.ch = curbChassis(id);
    // What is taller than the car the gearing was made for turns its wheels slower.
    const ChassisSpec was = carChassis(curbKind(id));
    s.pt.gearbox.finalDrive *= f.wheel / was.tyre.radius;
    if (f.mass > 1.25f * was.mass) s.pt.gearbox.finalDrive *= std::min(f.mass / (1.25f * was.mass), 1.6f);
    // An engine of the size of the car: no more go than its neighbours have.
    s.pt.engine.peakTorque *= id == NyCarId::Wisp ? .26f : clampf(f.mass / was.mass, .62f, 1.25f);
    const bool rear = f.year < 1980 || f.sort == NyCarSort::Pickup || f.sort == NyCarSort::Lorry || f.sort == NyCarSort::Cab || f.sort == NyCarSort::Large || id == NyCarId::Breadbox || id == NyCarId::Baronet;
    if (rear && s.pt.layout == DriveLayout::FWD) s.pt.layout = DriveLayout::RWD;
    return s;
}

Vec3 curbOrigin(NyCarId id) {
    if (streetFleetOn()) return streetFleetOrigin(id);
    const NyCarInfo& f = nyCarInfo(id);
    const ChassisSpec c = curbChassis(id);
    // The front axle is this far before the centre of mass; the model has it at axleF.
    return Vec3(0, -c.cgHeight, (1 - c.frontWeight) * c.wheelbase - f.axleF);
}

} // namespace pm
