// =============================================================================
//  BodyWater.h - what the rain and the road have put on one car's body.
//
//  Numbers only, a few per car, kept by whoever moves the car and drawn by
//  CarRain. Distances run are summed here rather than worked out from the time,
//  or every drop would jump whenever the car changed its speed.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include <algorithm>
#include <cmath>

namespace pm {

struct BodyWater {
    float spray = 0.0f;         // 0..1 thrown on the flanks by its own wheels
    float down = 0.0f;          // m a drop has run down by its weight ...
    float back = 0.0f;          // ... and along the body, driven by the air
    float air = 0.0f;           // 0..1 how much of it the air decides
    float wiper = 0.0f;         // s into the wipers' cycle
    float cycle = 0.0f;         // s from one sweep to the next, 0 = at rest
    float wiped = 0.0f;         // s they have been going
    float idle = 1.0e3f;        // s since they stopped

    static constexpr float kSweep = 1.25f;   // s up and back

    // `litres` its wheels threw this frame; `driver` is who turns the wipers on.
    void update(float dt, float speed, float litres, float rain, bool driver) {
        spray = saturate(spray + litres * 0.004f - dt * (1.0f / 90.0f + rain / 40.0f));
        const float want = saturate((speed - 4.0f) / 16.0f);
        air += (want - air) * (1.0f - std::exp(-dt * 1.5f));
        down += dt * 0.11f;
        back += dt * 0.05f * speed;

        const bool on = driver && (rain > 0.03f || spray > 0.35f);
        if (cycle <= 0.0f) {
            idle += dt;
            if (!on) return;
            cycle = interval(rain); wiper = 0.0f; wiped = 0.0f;
        }
        wiper += dt; wiped += dt; idle = 0.0f;
        if (wiper < cycle) return;
        // A sweep that has begun is finished; the next one may be sooner.
        if (on) { wiper = std::min(wiper - cycle, 0.1f); cycle = interval(rain); }
        else    { cycle = 0.0f; wiper = 0.0f; }
    }

    static float interval(float rain) {
        return rain > 0.55f ? kSweep : (rain > 0.25f ? 2.1f : 4.2f);
    }
    // 0 at rest .. 1 all the way up.
    float swing() const {
        if (cycle <= 0.0f || wiper >= kSweep) return 0.0f;
        return 0.5f - 0.5f * std::cos(TWO_PI * wiper / kSweep);
    }
};

} // namespace pm
