#include "Lighting.h"
#include <cmath>

namespace pm {

static float wrapHour(float h) {
    h = std::fmod(h, 24.0f);
    if (h < 0.0f) h += 24.0f;
    return h;
}

// East at sunrise, south at noon, west at sunset. Y is sin(altitude) scaled
// so the sun never sits exactly on the pole - a vertical light flips the
// shadow basis every frame as the up reference chatters.
static Vec3 skyBodyDir(float azimuth, float elev) {
    const float ce = std::sqrt(std::max(1.0f - elev * elev, 0.0f));
    return normalizeSafe(Vec3(-std::sin(azimuth) * ce, elev, -std::cos(azimuth) * ce),
                         Vec3(0.0f, 1.0f, 0.0f));
}

LightingState evaluateLighting(float timeOfDayHours, const AtmosphereIn& a) {
    const float hour = wrapHour(timeOfDayHours);

    // 0 at 06:00, PI/2 at noon, PI at 18:00. The same clock the moon is
    // twelve hours out of phase with, so one of them is up.
    const float sunTau  = (hour - 6.0f)  / 12.0f * PI;
    const float moonTau = (hour - 18.0f) / 12.0f * PI;
    const float azim    = (hour - 12.0f) / 12.0f * PI;

    const float sunElev  = std::sin(sunTau)  * 0.92f;
    const float moonElev = std::sin(moonTau) * 0.78f;
    const Vec3  sunDir   = skyBodyDir(azim, sunElev);
    const Vec3  moonDir  = skyBodyDir(azim + PI, moonElev);

    const float sunAlt  = std::asin(clampf(sunElev,  -1.0f, 1.0f));
    const float moonAlt = std::asin(clampf(moonElev, -1.0f, 1.0f));

    // Civil twilight: full day once the sun is ~10° up, night once it is 6°
    // down. The old `elev * 3.2` snapped to night the moment the disc touched
    // the horizon and left no dusk for the lamps to cross.
    const float daylight = smootherstep01(invlerp(-6.0f * DEG2RAD, 10.0f * DEG2RAD, sunAlt));
    const float twilight = 4.0f * daylight * (1.0f - daylight);

    LightingState L;
    L.daylight        = daylight;
    L.twilight        = twilight;
    L.sunAltitudeDeg  = sunAlt  * RAD2DEG;
    L.moonAltitudeDeg = moonAlt * RAD2DEG;
    L.lampDim         = saturate(1.0f - daylight * 1.55f);

    const float moonAmt = saturate(moonElev / 0.78f) * saturate(1.0f - daylight * 2.0f);
    L.moon = (daylight < 0.22f && moonElev > 0.02f);

    // Never light from below: a negative Y is a sun that has set, and the
    // shaders treat gLightDir as a real direction. Hold the last body that is
    // still above the horizon, then park it a couple of degrees up so the
    // cascade basis stays well defined.
    Vec3 key = L.moon ? moonDir : sunDir;
    if (key.y < 0.04f) {
        key = (moonElev > sunElev) ? moonDir : sunDir;
        if (key.y < 0.04f) key.y = 0.04f;
        key = normalizeSafe(key, Vec3(0.0f, 1.0f, 0.0f));
    }
    L.lightDir = key;

    // Key colour. Weather already tinted the sun; dusk warms that same
    // channel so a stormy sunset stays stormy. Night swaps in a dim cool moon.
    const float warm = saturate(1.0f - std::max(sunElev, 0.0f) * 2.2f) * daylight;
    const Vec3 sunset(1.15f, 0.52f, 0.22f);
    Vec3 sunCol = a.sunColor;
    sunCol.x *= lerpf(1.0f, sunset.x, warm * 0.85f) * daylight;
    sunCol.y *= lerpf(1.0f, sunset.y, warm * 0.85f) * daylight;
    sunCol.z *= lerpf(1.0f, sunset.z, warm * 0.85f) * daylight;

    // The sun against the sky. Weather hands both over as colours near one,
    // which lit a clear noon like an overcast one: the open sky put about twice
    // as much light on the street as the sun did, and shadows had nothing to be
    // darker than. Outside it is the other way round, roughly five to one.
    // Cloud takes that away again, and so does the long path near the horizon.
    const float clear = smootherstep01(invlerp(0.30f, 1.0f, a.shadowStrength));
    const float high  = lerpf(0.42f, 1.0f, saturate(std::max(sunElev, 0.0f) * 2.6f));
    sunCol = sunCol * (1.0f + 4.6f * clear * high);

    const Vec3 moonCol(0.20f, 0.24f, 0.36f);
    if (L.moon) {
        sunCol = moonCol * (0.28f + 0.72f * moonAmt);
        L.shadowStrength = a.shadowStrength * 0.20f * moonAmt;
    } else {
        L.shadowStrength = a.shadowStrength * daylight;
        if (moonAmt > 0.05f && daylight < 0.45f)
            sunCol += moonCol * (moonAmt * 0.22f);
    }

    const float flash = saturate(a.lightningFlash);
    sunCol += Vec3(0.50f, 0.55f, 0.70f) * flash;
    L.sunColor = sunCol;

    const Vec3 night(0.010f, 0.016f, 0.032f);
    L.skyColor = lerp(night, a.skyColor, daylight) + Vec3(0.55f, 0.58f, 0.70f) * flash;

    // Fill: ambient follows daylight, then a twilight bump so the hour when
    // both sun and lamps are weak does not go flat, plus a little bounce off
    // snow that the IBL capture will agree with on the next rebuild.
    float amb = a.ambient * lerpf(0.36f, 1.0f, daylight);
    amb *= lerpf(1.0f, 1.20f, twilight);
    amb *= 1.0f + saturate(a.snowCover) * 0.12f;
    amb *= 1.0f + flash * 1.2f;
    L.ambient = amb;

    // Fog. Night has no skylight in the volume; wet air and spindrift shorten
    // the range further. Start stays a fraction of the end so the ramp never
    // inverts when the weather already asked for a short fog.
    float fogEnd = a.fogEnd;
    fogEnd *= lerpf(1.0f, 0.68f, 1.0f - daylight);
    fogEnd *= lerpf(1.0f, 0.86f, saturate(a.wetness));
    fogEnd *= lerpf(1.0f, 0.90f, saturate(a.snowCover));
    fogEnd = std::max(fogEnd, 8.0f);
    L.fogEnd   = fogEnd;
    L.fogStart = std::min(a.fogStart * lerpf(1.0f, 0.55f, 1.0f - daylight),
                          fogEnd * lerpf(0.22f, 0.06f, saturate(a.wetness)));
    L.fogStart = std::max(L.fogStart, 0.5f);

    // Snow lifts the meter and the faces go under; wet darkens the ground and
    // the meter opens onto the lamps. A fraction of a stop, not a new exposure
    // model - auto exposure still does the work.
    // Clear daylight is allowed to look bright: a meter alone turns noon grey.
    L.exposureHint = saturate(a.snowCover) * 0.30f
                   + 0.06f * daylight * clear
                   // White air and white ground meter as grey. Both are bright.
                   + 0.55f * daylight * saturate(a.snowCover)
                   + 0.60f * daylight * saturate((95.0f - a.fogEnd) / 60.0f)
                   + 0.22f * daylight * saturate(a.cloudiness) * (1.0f - clear)
                   - saturate(a.wetness) * 0.12f * (1.0f - daylight * 0.45f);

    L.shadowFar = clampf(fogEnd * 0.92f, 40.0f, 140.0f);

    // Haze from the range the weather asked for. That range used to be a wall
    // the city vanished into; read as visibility instead, a clear day carries
    // most of a kilometre and only real fog closes the street.
    L.haze = 0.0011f * std::pow(149.0f / std::max(a.fogEnd, 12.0f), 2.7f);
    L.haze *= lerpf(1.35f, 1.0f, daylight);
    L.haze = clampf(L.haze, 0.0004f, 0.14f);
    L.cloudiness = saturate(a.cloudiness);
    return L;
}

void applyLightingTo(float lightDir[4], float lightColor[4],
                     float sky[4], float fog[4], const LightingState& L) {
    lightDir[0] = L.lightDir.x;
    lightDir[1] = L.lightDir.y;
    lightDir[2] = L.lightDir.z;
    lightDir[3] = L.ambient;

    lightColor[0] = L.sunColor.x;
    lightColor[1] = L.sunColor.y;
    lightColor[2] = L.sunColor.z;
    lightColor[3] = L.shadowStrength;

    sky[0] = L.skyColor.x;
    sky[1] = L.skyColor.y;
    sky[2] = L.skyColor.z;
    sky[3] = L.cloudiness;

    fog[0] = L.fogStart;
    fog[1] = L.fogEnd;
    fog[2] = L.haze;
    fog[3] = 1.0f - L.daylight;
}

} // namespace pm
