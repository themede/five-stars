// =============================================================================
//  TyreWater.h - one tyre on standing water: what is left of its grip, and what
//                the water takes off its speed.
//
//  Weather::traction() already says what a wet FILM costs, the same everywhere.
//  This is what the millimetres standing under one wheel add to it.
//
//  Grip. The tread and the texture of the road drain the first half millimetre.
//  What is left over is a wedge the tyre runs up on: its pressure grows with
//  the square of the speed, and where it carries the whole wheel the tyre
//  floats. NASA found that speed to depend on the inflation alone once the
//  water is deeper than the tread can drain, 6.35 sqrt(p in kPa) km/h
//  (Horne & Dreher, TN D-2056): 96 km/h at 2.3 bar, 180 at a truck's 8. In
//  shallower water the wedge is only part of that and the speed is higher.
//
//  Drag. The tyre throws aside the water in its way: 1/2 rho Cd (width x depth)
//  v^2, less once it rides on top of it. One side of the car in a gutter is
//  pulled by exactly this.
//
//  Only arithmetic, no state: the player's chassis and the traffic both use it.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include "../core/Math.h"

namespace pm {

struct TyreWater {
    float contact = 1.0f;     // 1 the tread is on the road .. 0 afloat
    float grip = 1.0f;        // on mu
    float drag = 0.0f;        // N, against the way the wheel goes
};

namespace tyrewater {

constexpr float kDrained = 0.5f;       // mm the tread and the road take care of
constexpr float kFluidGrip = 0.06f;    // what a floating tyre still has, of its mu

// What a tyre that carries `nominalN` is pumped up to, kPa: a car's 230, a
// truck's 800 at 2.8 t (the same scale Chassis' tyreFor uses).
inline float pressure(float nominalN, float inflation = 1.0f) {
    const float t = saturate((nominalN / 9.81f - 600.0f) / 2200.0f);
    return lerpf(230.0f, 800.0f, t) * lerpf(0.30f, 1.0f, saturate(inflation));
}

// How much of a full wedge this much water makes, 0..1.
inline float wedge(float mm) { return mm > kDrained ? 1.0f - std::exp((kDrained - mm) / 2.2f) : 0.0f; }

// m/s at which it floats on `mm` of water. Very large where it never does.
inline float floatSpeed(float mm, float kPa) {
    const float w = wedge(mm);
    return w > 1.0e-4f ? 6.35f / 3.6f * std::sqrt(kPa / w) : 1.0e6f;
}

// `v`: how fast the wheel goes over the ground, m/s.
inline TyreWater at(float mm, float v, float width, float kPa) {
    TyreWater t;
    if (!(mm > 0.0f)) return t;
    v = std::fabs(v);
    const float lift = v / floatSpeed(mm, kPa);
    t.contact = 1.0f - std::min(lift * lift, 1.0f);
    t.grip = lerpf(kFluidGrip, 1.0f, t.contact);
    // Cd of a rolling tyre is about 0.7 (ESDU); the spray that beats on the
    // arches and the floor behind it is the rest.
    t.drag = 0.5f * 1000.0f * 1.0f * width * mm * 0.001f * v * v * lerpf(0.55f, 1.0f, t.contact);
    return t;
}

} // namespace tyrewater
} // namespace pm
