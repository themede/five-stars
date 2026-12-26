// =============================================================================
//  CurbKnocks.h - a parked car that is driven into is a car, not a wall.
//
//  Thousands of them stand at the kerbs as boxes nobody can move. The moment one
//  that moves - the player's, or a wreck sliding - is about to be in one, it is
//  taken from its place and given to the traffic as a body with nobody inside:
//  the traffic already knows how two cars share a blow, spin and come to rest.
//
//      if (curbKnocks(curb, traffic, carplay.bodyHull())) ...the solids of the kerb have changed
//
//  Before the cars are moved, every frame.
// =============================================================================
#pragma once
#include "CurbCars.h"
#include "CurbCarsRoad.h"
#include "Traffic.h"
#include "../damage/Debris.h"

namespace pm {

inline int curbKnocks(CurbCars& curb, Traffic& traffic, const MovingHull& mine) {
    constexpr float kLook = 0.12f, kLeast = 0.7f;         // seconds ahead; below this much, m/s, it does stand like a wall
    std::vector<int> places;
    int n = 0;
    auto pass = [&](const Vec3& at, float yaw, float hw, float hl, const Vec3& vel) {
        const float speed = lengthXZ(vel);
        if (speed < kLeast) return;
        places.clear();
        curb.inTheWay(at, yaw, hw, hl, Vec3(vel.x, 0, vel.z), kLook, places);
        for (const int i : places) {
            CurbPose p;
            if (!curb.knock(i, speed, p)) continue;
            TrafficCar c;
            c.model = (int)p.model; c.modelLook = p.look; c.paint = p.paint; c.kind = curbKind(p.model);
            const ChassisSpec sp = curbChassis(p.model);
            c.yaw = p.yaw;
            c.pos = p.pos - Vec3(std::sin(p.yaw), 0, std::cos(p.yaw)) * curbOrigin(p.model).z + Vec3(0, sp.cgHeight, 0);
            traffic.stray(c, sp);
            ++n;
        }
    };
    pass(mine.center, quatYawOf(mine.rot), mine.half.x, mine.half.z, mine.vel);
    for (int i = 0, all = traffic.count(); i < all; ++i) {
        const TrafficCar c = traffic.car(i);
        if (c.wrecked()) pass(c.pos, c.yaw, c.halfWidth, c.halfLength, c.vel);
    }
    return n;
}

} // namespace pm
