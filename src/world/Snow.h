// =============================================================================
//  Snow.h - the pack and the flake, isolated from the renderer.
//
//  Weather.cpp owns the particles and the water film; this file owns every
//  number that decides whether snow STICKS, how deep it sits, how it melts,
//  how the wind lifts it, and how slippery the result is. The weather engine
//  calls step() once a frame. The tests call the same functions without
//  dragging Direct3D in.
//
//  Depth is millimetres of snow, not water equivalent. A cold powder fall
//  that would be a millimetre of rain is a couple of centimetres on the
//  ground, which is why the same intensity reads as a dusting as rain and
//  as a burial as snow. Density (kg/m^3) is what converts between the two.
//
//  Units: millimetres, seconds, °C, m/s, kg/m^3.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {
namespace snow {

constexpr float kRhoWater     = 1000.0f;
constexpr float kRhoPowder    = 40.0f;     // cold, dry, mostly air
constexpr float kRhoFreshWet  = 180.0f;    // near-freezing aggregates
constexpr float kRhoPacked    = 320.0f;    // after a day of settling
constexpr float kRefDensity   = 80.0f;     // the density the 45 mm/h curve was built at

// ---- falling snow ----------------------------------------------------------

// Fresh-snow bulk density. Cold crystals are open and light; near 0 C they
// stick to each other and the fall is a much shorter pile of the same water.
inline float fallDensity(float temperatureC) {
    const float T = temperatureC;
    if (T <= -15.0f) return kRhoPowder;
    if (T <  -5.0f)  return lerpf(kRhoPowder, 80.0f, (T + 15.0f) / 10.0f);
    if (T <   0.0f)  return lerpf(80.0f, 150.0f, (T + 5.0f) / 5.0f);
    if (T <   2.0f)  return lerpf(150.0f, kRhoFreshWet, T / 2.0f);
    return kRhoFreshWet;
}

// Fraction of the falling snow that stays on the ground instead of melting
// on contact. Full stick a degree below freezing; almost nothing by +3.5 C.
// The old code refused to accumulate at all above +1 C, so a sleet mix
// (rain and snow in the same air) never left a mark.
inline float stickFraction(float temperatureC) {
    return saturate((3.5f - temperatureC) / 4.5f);
}

// Settled-depth fall rate, mm/h. Intensity 1 is a heavy fall; the density
// ratio turns the same water into a deeper powder or a shallower slush.
inline float depthRateMMH(float snowIntensity, float temperatureC) {
    const float I = saturate(snowIntensity);
    const float base = 45.0f * std::pow(I, 1.3f);
    const float rho  = std::max(fallDensity(temperatureC), 20.0f);
    return base * (kRefDensity / rho) * stickFraction(temperatureC);
}

inline float flakeDensity(float temperatureC) { return fallDensity(temperatureC); }

// Dry flakes are ragged plates (Cd ~ 1.2). Wet aggregates collapse toward
// a blob and fall faster, which is why sleet streaks and powder drifts.
inline float flakeCd(float temperatureC) {
    return lerpf(1.20f, 0.70f, saturate((temperatureC + 2.0f) / 6.0f));
}

inline float flakeMeanRadius(float snowIntensity, float temperatureC) {
    const float mean = lerpf(0.0012f, 0.0035f, saturate(snowIntensity));
    const float agg  = saturate((temperatureC + 8.0f) / 10.0f);
    return mean * lerpf(0.65f, 1.25f, agg);
}

// 1 = dry powder shimmer, ~0.3 = wet blobs that barely sway.
inline float flutterScale(float temperatureC) {
    return lerpf(1.0f, 0.30f, saturate((temperatureC + 2.0f) / 6.0f));
}

// ---- the pack --------------------------------------------------------------

// Degree-day melt plus rain-on-snow plus a little radiation that still
// works a couple of degrees below zero on a clear day.
inline float meltRateMMH(float temperatureC, float rainMMH, float sun) {
    float melt = 1.2f * std::max(temperatureC, 0.0f);
    melt += std::max(rainMMH, 0.0f) * 0.35f;
    melt += 0.55f * saturate(sun) * saturate((temperatureC + 3.0f) / 6.0f);
    return melt;
}

// Below freezing the pack does not melt, it slowly goes to vapour. Wind
// keeps the gradient steep; still cold air barely moves the needle.
inline float sublimateRateMMH(float temperatureC, float windSpeed, float evapScale) {
    if (temperatureC >= 0.5f) return 0.0f;
    const float wind = std::max(windSpeed, 0.0f);
    const float cold = saturate((-temperatureC + 1.0f) / 12.0f);
    return (0.03f + 0.018f * wind) * cold * std::max(evapScale, 0.0f);
}

// Wind speed at which dry fresh snow starts to hop. Wet or packed snow
// needs a much harder blow - that is why a crust sits still in a gale
// that is smoking yesterday's powder off the fields.
inline float saltationThreshold(float temperatureC, float freshness) {
    const float wet = saturate((temperatureC + 2.0f) / 5.0f);
    return lerpf(6.0f, 11.0f, wet) + (1.0f - saturate(freshness)) * 2.5f;
}

inline float scourRateMMH(float windSpeed, float freshness, float temperatureC, float depthMM) {
    const float thr = saltationThreshold(temperatureC, freshness);
    const float excess = std::max(windSpeed - thr, 0.0f);
    return saturate(freshness) * excess * 0.55f * saturate(depthMM / 8.0f);
}

// 0..1 how much of the near-ground air is blowing snow. Feeds the dust
// budget so a blizzard reads as a ground-hugging sheet, not just more flakes.
inline float lofting(float windSpeed, float depthMM, float temperatureC, float freshness) {
    const float thr = saltationThreshold(temperatureC, freshness);
    const float over = saturate((windSpeed - thr) / 10.0f);
    return over * saturate(depthMM / 8.0f) * saturate(freshness);
}

inline float coverFromDepth(float depthMM) {
    return saturate(1.0f - std::exp(-std::max(depthMM, 0.0f) / 10.0f));
}

// Grip lost to the pack. Powder you sink into, slush you skate on, a
// settled cold crust is the least bad of the three. The engine still
// floors traction at 0.30 - this is only the snow term.
inline float tractionLoss(float depthMM, float freshness, float temperatureC) {
    const float cover  = saturate(depthMM / 30.0f);
    const float powder = saturate(freshness) * (1.0f - saturate((temperatureC + 1.0f) / 4.0f));
    const float slush  = saturate(temperatureC / 2.5f) * saturate(depthMM / 8.0f);
    return clampf(0.22f * cover
                + 0.20f * powder * saturate(depthMM / 20.0f)
                + 0.28f * slush, 0.0f, 0.70f);
}

struct Pack {
    float depthMM  = 0.0f;
    float freshMM  = 0.0f;
    float density  = kRefDensity;
};

inline Pack presetPack(float snowIntensity, float temperatureC) {
    Pack p;
    const float I = saturate(snowIntensity);
    if (I < 0.05f) return p;
    p.depthMM = lerpf(5.0f, 48.0f, I);
    p.freshMM = p.depthMM * lerpf(0.30f, 0.65f, I);
    p.density = lerpf(fallDensity(temperatureC), kRhoPacked, 0.35f);
    return p;
}

struct Forcing {
    float snowIntensity = 0.0f;
    float temperature   = 0.0f;
    float rainMMH       = 0.0f;
    float windSpeed     = 0.0f;
    float cloudiness    = 0.0f;
    float evapScale     = 1.0f;
};

struct StepResult {
    Pack  pack;
    float meltWaterMM = 0.0f;   // SWE added to the water film this step
    float loft        = 0.0f;
};

// One step of the pack. `accSpeed` is the gameplay clock on the water and
// snow balances (and on compaction) so a storm can bury a street in minutes.
inline StepResult step(Pack p, const Forcing& f, float dt, float accSpeed) {
    StepResult r;
    const float clock = std::max(accSpeed, 0.0f);
    const float hours = (dt / 3600.0f) * clock;
    const float T = f.temperature;

    p.depthMM = std::max(p.depthMM, 0.0f);
    p.freshMM = clampf(p.freshMM, 0.0f, p.depthMM);
    if (p.density < 20.0f) p.density = kRefDensity;

    // ---- compaction first --------------------------------------------------
    // What is already on the ground settles. Snow that lands this step is
    // still a pile of air, and a large gameplay timestep must not compact
    // it in the same breath it arrives.
    if (p.freshMM > 0.0f) {
        constexpr float kTau = 1800.0f;
        const float settled = p.freshMM * (1.0f - std::exp(-(dt * clock) / kTau));
        p.freshMM -= settled;
        p.depthMM -= settled * 0.35f;
        p.density = std::min(p.density + settled * 0.12f, kRhoPacked);
        p.depthMM = std::max(p.depthMM, 0.0f);
        p.freshMM = clampf(p.freshMM, 0.0f, p.depthMM);
    }

    // ---- fall --------------------------------------------------------------
    const float fell = depthRateMMH(f.snowIntensity, T) * hours;
    if (fell > 0.0f) {
        const float rhoNew = fallDensity(T);
        const float mass = p.depthMM * p.density + fell * rhoNew;
        p.depthMM += fell;
        p.freshMM += fell;
        p.density = mass / std::max(p.depthMM, 1.0e-4f);
    }

    // ---- melt (fresh surface first) ----------------------------------------
    const float sun = 1.0f - saturate(f.cloudiness) * 0.65f;
    const float melted = std::min(p.depthMM, meltRateMMH(T, f.rainMMH, sun) * hours);
    if (melted > 0.0f) {
        r.meltWaterMM = melted * (p.density / kRhoWater);
        p.depthMM -= melted;
        p.freshMM = std::min(p.freshMM, p.depthMM);
    }

    // ---- sublimation: mass leaves, no water --------------------------------
    const float sub = std::min(p.depthMM, sublimateRateMMH(T, f.windSpeed, f.evapScale) * hours);
    if (sub > 0.0f) {
        p.depthMM -= sub;
        p.freshMM = std::min(p.freshMM, p.depthMM);
    }

    // ---- wind scour: the fresh layer smokes off first ----------------------
    const float freshFrac = (p.depthMM > 1.0e-4f) ? saturate(p.freshMM / p.depthMM) : 0.0f;
    const float scoured = std::min(p.freshMM,
        scourRateMMH(f.windSpeed, freshFrac, T, p.depthMM) * hours);
    if (scoured > 0.0f) {
        p.freshMM -= scoured;
        p.depthMM -= scoured;
    }

    p.depthMM = std::max(p.depthMM, 0.0f);
    p.freshMM = clampf(p.freshMM, 0.0f, p.depthMM);
    if (p.depthMM <= 1.0e-4f) {
        p.depthMM = 0.0f;
        p.freshMM = 0.0f;
        p.density = fallDensity(T);
    }

    r.pack = p;
    r.loft = lofting(f.windSpeed, p.depthMM, T,
                     (p.depthMM > 1.0e-4f) ? (p.freshMM / p.depthMM) : 0.0f);
    return r;
}

} // namespace snow
} // namespace pm
