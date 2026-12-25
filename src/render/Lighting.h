// =============================================================================
//  Lighting.h - key / fill / ambient, sun and moon, exposure and fog hints.
//
//  Weather owns the *colour* of the sky and the sun. The clock owns the
//  *direction*. This file is the layer that puts the two together so a stormy
//  sunset stays stormy, a clear night has a moon instead of a sun shining up
//  through the floor, and wet or snowy ground only moves the exposure by the
//  fraction of a stop the meter cannot be trusted to get right on its own.
//
//  Pure maths. The renderer reads the result; the weather engine is not
//  included from here, so a headless test does not pull in D3D.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

// What the weather (or a test) already decided, before the clock is applied.
struct AtmosphereIn {
    Vec3  skyColor        = Vec3(0.55f, 0.68f, 0.86f);
    Vec3  sunColor        = Vec3(1.05f, 1.00f, 0.92f);
    float ambient         = 1.0f;
    float shadowStrength  = 1.0f;
    float fogStart        = 25.0f;
    float fogEnd          = 140.0f;
    float wetness         = 0.0f;
    float snowCover       = 0.0f;
    float lightningFlash  = 0.0f;
    float cloudiness      = 0.05f;  // 0 clear .. 1 a closed deck
};

struct LightingState {
    Vec3  lightDir        = Vec3(0.0f, 1.0f, 0.0f); // TO the key light
    Vec3  sunColor        = Vec3(1.05f, 1.00f, 0.92f);
    Vec3  skyColor        = Vec3(0.55f, 0.68f, 0.86f);
    float ambient         = 1.0f;
    float shadowStrength  = 1.0f;
    float fogStart        = 25.0f;
    float fogEnd          = 140.0f;
    float haze            = 0.0011f; // extinction per metre at street level
    float cloudiness      = 0.05f;
    float daylight        = 1.0f;   // 0 night .. 1 full day (civil twilight in between)
    float twilight        = 0.0f;   // peaks at dusk/dawn, 0 at noon and midnight
    float lampDim         = 0.0f;   // 0 day .. 1 full night lamps
    float exposureHint    = 0.0f;   // EV, added on top of the meter (snow +, wet -)
    float shadowFar       = 130.0f; // cascade far, pulled in when the fog is short
    float sunAltitudeDeg  = 0.0f;
    float moonAltitudeDeg = 0.0f;
    bool  moon            = false;
};

// Hours wrap into [0, 24). 6 = sunrise, 12 = noon, 18 = sunset, 0 = midnight.
LightingState evaluateLighting(float timeOfDayHours, const AtmosphereIn& a = AtmosphereIn());

// Writes the four lighting registers a FrameConstants holds. Lightning, wet
// albedo and the night sky are already folded into `L` - call this AFTER
// weather.applyTo so the clock wins the direction and the composed colours
// replace the daylight-only ones applyTo wrote.
void applyLightingTo(float lightDir[4], float lightColor[4],
                     float sky[4], float fog[4], const LightingState& L);

} // namespace pm
