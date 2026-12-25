// =============================================================================
//  Tyre.h - one contact patch: what rubber gives for how it slips.
//
//  Taken out of Chassis.cpp so that a car and a motorcycle roll on the same
//  tyre. It knows no vehicle: whoever owns the wheel says how fast the patch
//  goes over the road, what stands on it and what the road is worth, and puts
//  the forces where they act. Header only, as TyreWater.h.
//
//  The order of the multiplications is part of it: the cars were tuned on these
//  numbers and the tests hold them to the last digit.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include "../core/Math.h"

namespace pm {

struct TyreSpec {
    float radius     = 0.32f;
    float width      = 0.21f;
    float inertia    = 0.90f;   // kg m^2 per wheel, rim + tyre + brake disc
    float mu         = 1.05f;   // peak friction at the nominal corner load
    float loadSens   = 0.22f;   // mu lost per unit of load above nominal. This
                                // single number is why a car understeers when
                                // the outside front is overloaded in a corner.
    float Blong = 10.0f, Clong = 1.50f;   // peaks near 17% slip ratio
    float Blat  = 11.0f, Clat  = 1.42f;   // peaks near 9 degrees of slip angle
    float relaxLat   = 0.45f;   // relaxation length, m: lateral force needs
                                // rolling distance to build, not just time
    float rollResist = 0.014f;
    // Side force of a leaning tyre, of mu * load per radian. A car's is flat
    // and gives little; a motorcycle's round one carries most of a corner.
    float camberThrust = 0.55f;
};

namespace tyre {

// Friction of the patch. `weather`: of the whole road, `ground`: under this
// wheel, `shape`: what a flat, a bent corner or water leave of it.
// Load sensitivity: the more you press a tyre, the less it gives back
// per newton. Weight transfer therefore always costs total grip.
inline float friction(const TyreSpec& t, float weather, float ground, float shape, float load, float nominal) {
    return t.mu * weather * ground * shape *
           clampf(1.0f - t.loadSens * (load / nominal - 1.0f), 0.35f, 1.6f);
}

// Slip is measured against a floor speed, so a standing wheel does not divide
// by nothing and report infinite slip.
inline float slipFloor(float vLong) { return std::max(std::fabs(vLong), 1.5f); }

// Lateral force needs rolling distance to build, not time: that is the
// relaxation length, and it is what stops the tyre from screaming into
// an oscillation the moment the car is nudged sideways at a standstill.
inline void relaxSlipAngle(const TyreSpec& t, float vLong, float vLat, float dt, float& slipAngle) {
    const float target = std::atan2(-vLat, std::max(std::fabs(vLong), 1.0f));
    const float build = saturate((std::fabs(vLong) + 0.8f) * dt / std::max(t.relaxLat, 0.05f));
    slipAngle += (target - slipAngle) * build;
}

struct Force { float x = 0.0f, y = 0.0f; };     // along the wheel and across it, N

// `camber`: radians, + leans toward +X and pushes that way.
inline Force force(const TyreSpec& t, float mu, float load, float slipRatio, float slipAngle, float camber) {
    Force f;
    f.x = mu * load * std::sin(t.Clong * std::atan(t.Blong * slipRatio));
    f.y = mu * load * std::sin(t.Clat * std::atan(t.Blat * slipAngle));

    // Camber thrust: a leaning tyre pushes sideways the way it leans, even
    // going dead straight. On a healthy car the cambers are zero and this
    // line does nothing; on a car with a folded corner it is the reason it
    // will not track straight however carefully it is driven.
    f.y += mu * load * t.camberThrust * camber;

    // One contact patch, one friction budget: drive hard enough and the
    // tyre stops steering. Understeer on power and a lift-off snap are both
    // this line.
    const float total = std::sqrt(f.x * f.x + f.y * f.y);
    const float limit = mu * load;
    if (total > limit && total > 1.0e-3f) {
        const float s = limit / total;
        f.x *= s;
        f.y *= s;
    }
    return f;
}

// How hard the tyre resists a change in wheel speed, N m per rad/s: for the
// implicit wheel step. Past the peak the derivative goes negative and is
// dropped: that is wheelspin, and it is supposed to run away.
inline float spinStiffness(const TyreSpec& t, float mu, float load, float slipRatio, float r, float slipFloorSpeed) {
    const float bk = t.Blong * slipRatio;
    const float dShape = t.Clong * t.Blong * std::cos(t.Clong * std::atan(bk)) / (1.0f + bk * bk);
    return std::max(mu * load * dShape, 0.0f) * (r / slipFloorSpeed) * r;
}

// 0..1 past the grip limit: smoke, marks, noise.
inline float skid(float slipRatio, float slipAngle) {
    return saturate(std::sqrt(sq(slipRatio / 0.28f) + sq(slipAngle / 0.22f)) - 1.0f);
}

} // namespace tyre
} // namespace pm
