#include "Weather.h"
#include "Snow.h"

namespace pm {

// ============================================================================
//  The physics constants. Everything below is SI: metres, seconds, kilograms.
//  Nothing in this file types in a fall speed - every one of them comes out of
//  a radius, a density and the air.
// ============================================================================
constexpr float kGravity  = 9.81f;      // m/s^2
constexpr float kAirVisc  = 1.8e-5f;    // Pa*s, dynamic viscosity of air at 15 C

constexpr float kRhoWater = 1000.0f;    // kg/m^3
constexpr float kRhoIce   = 900.0f;     // hail is solid ice with some trapped air
constexpr float kRhoDust  = 700.0f;     // pollen, spindrift, light grit

// Drag coefficients for a body of this shape at the Reynolds number it lives
// at. A sphere is 0.47; a snowflake is a ragged plate and much worse.
constexpr float kCdDrop   = 0.50f;
constexpr float kCdHail   = 0.47f;

// Newton drag: F = 1/2 rho Cd A v^2 over m = 4/3 pi r^3 rho_p, which reduces to
// this. Units are 1/m, and it multiplies the speed to give a rate.
inline float newtonDrag(float radius, float density, float cd, float rhoAir) {
    return 3.0f * cd * rhoAir / (8.0f * radius * density);
}

// Stokes drag: F = 6 pi mu r v over the same mass. Units are 1/s, no speed
// needed. This is the regime a dust mote lives in, where the quadratic law is
// simply the wrong law - it would have motes hitting the floor in seconds.
inline float stokesDrag(float radius, float density) {
    return 9.0f * kAirVisc / (2.0f * radius * radius * density);
}

// Steady state of  dragL * v + dragQ * v^2 = g. The speed nothing exceeds.
inline float terminalSpeed(float dragL, float dragQ) {
    if (dragQ < 1e-6f) return dragL > 1e-6f ? kGravity / dragL : 0.0f;
    float d = dragL * dragL + 4.0f * dragQ * kGravity;
    return (-dragL + std::sqrt(d)) / (2.0f * dragQ);
}

// ---------------------------------------------------------------------------
const char* weatherName(WeatherKind k) {
    static const char* names[] = { "Clear", "Cloudy", "Overcast", "Fog",
                                   "Rain", "Storm", "Snow", "Blizzard" };
    int i = (int)k;
    return (i >= 0 && i < (int)WeatherKind::Count) ? names[i] : "?";
}

WeatherPreset lerpPreset(const WeatherPreset& a, const WeatherPreset& b, float t) {
    WeatherPreset r;
    r.rain            = lerpf(a.rain, b.rain, t);
    r.snow            = lerpf(a.snow, b.snow, t);
    r.hail            = lerpf(a.hail, b.hail, t);
    r.dust            = lerpf(a.dust, b.dust, t);
    r.windSpeed       = lerpf(a.windSpeed, b.windSpeed, t);
    r.gustiness       = lerpf(a.gustiness, b.gustiness, t);
    r.turbulence      = lerpf(a.turbulence, b.turbulence, t);
    r.cloudiness      = lerpf(a.cloudiness, b.cloudiness, t);
    r.fogDensity      = lerpf(a.fogDensity, b.fogDensity, t);
    r.lightningPerMin = lerpf(a.lightningPerMin, b.lightningPerMin, t);
    r.skyColor        = lerp(a.skyColor, b.skyColor, t);
    r.sunColor        = lerp(a.sunColor, b.sunColor, t);
    r.ambient         = lerpf(a.ambient, b.ambient, t);
    r.shadow          = lerpf(a.shadow, b.shadow, t);
    r.temperature     = lerpf(a.temperature, b.temperature, t);
    r.evapScale       = lerpf(a.evapScale, b.evapScale, t);
    return r;
}

// ---------------------------------------------------------------------------
float Weather::rnd01() {
    // xorshift32 - deterministic, so a replay with the same seed matches
    m_rng ^= m_rng << 13;
    m_rng ^= m_rng >> 17;
    m_rng ^= m_rng << 5;
    return (float)(m_rng >> 8) * (1.0f / 16777216.0f);
}
float Weather::rndRange(float a, float b) { return a + (b - a) * rnd01(); }

float Weather::groundAt(float x, float z) const {
    return m_groundFn ? m_groundFn(m_groundUser, x, z) : 0.0f;
}

float Weather::landingAt(float x, float z) const {
    return m_landFn ? m_landFn(m_landUser, x, z) : groundAt(x, z);
}

// A roof is a column: any xz inside a shelter AABB is covered, whatever the
// height. Used when seeding rain so a drop is not born already under a ledge.
static bool columnHasRoof(const std::vector<Shelter>& shelters, float x, float z) {
    for (const Shelter& s : shelters) {
        if (x >= s.mn.x && x <= s.mx.x && z >= s.mn.z && z <= s.mx.z)
            return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
void Weather::init(uint32_t seed, WeatherKind start) {
    m_rng = seed ? seed : 1u;
    m_parts.clear();
    m_splashQueue.clear();
    m_scratch.clear();
    m_shelters.clear();
    m_loose.clear();

    WeatherPreset p;

    // ---- Clear -------------------------------------------------------------
    p = WeatherPreset();
    p.dust = 0.12f; p.windSpeed = 2.0f; p.gustiness = 0.25f; p.turbulence = 0.20f;
    p.cloudiness = 0.05f; p.fogDensity = 0.10f;
    p.skyColor = Vec3(0.55f, 0.68f, 0.86f); p.sunColor = Vec3(1.05f, 1.00f, 0.92f);
    p.ambient = 1.00f; p.shadow = 1.00f; p.temperature = 22.0f; p.evapScale = 1.30f;
    presets[(int)WeatherKind::Clear] = p;

    // ---- Cloudy ------------------------------------------------------------
    p = WeatherPreset();
    p.dust = 0.08f; p.windSpeed = 4.0f; p.gustiness = 0.40f; p.turbulence = 0.30f;
    p.cloudiness = 0.45f; p.fogDensity = 0.16f;
    p.skyColor = Vec3(0.60f, 0.66f, 0.76f); p.sunColor = Vec3(0.92f, 0.92f, 0.90f);
    p.ambient = 0.98f; p.shadow = 0.80f; p.temperature = 16.0f; p.evapScale = 1.00f;
    presets[(int)WeatherKind::Cloudy] = p;

    // ---- Overcast ----------------------------------------------------------
    p = WeatherPreset();
    p.windSpeed = 5.0f; p.gustiness = 0.45f; p.turbulence = 0.35f;
    p.cloudiness = 0.85f; p.fogDensity = 0.28f;
    p.skyColor = Vec3(0.62f, 0.64f, 0.68f); p.sunColor = Vec3(0.60f, 0.62f, 0.66f);
    p.ambient = 0.92f; p.shadow = 0.35f; p.temperature = 12.0f; p.evapScale = 0.70f;
    presets[(int)WeatherKind::Overcast] = p;

    // ---- Fog ---------------------------------------------------------------
    p = WeatherPreset();
    p.dust = 0.35f; p.windSpeed = 1.2f; p.gustiness = 0.15f; p.turbulence = 0.25f;
    p.cloudiness = 0.70f; p.fogDensity = 0.88f;
    p.skyColor = Vec3(0.72f, 0.74f, 0.76f); p.sunColor = Vec3(0.64f, 0.66f, 0.68f);
    p.ambient = 1.02f; p.shadow = 0.18f; p.temperature = 9.0f; p.evapScale = 0.25f;
    presets[(int)WeatherKind::Fog] = p;

    // ---- Rain --------------------------------------------------------------
    p = WeatherPreset();
    p.rain = 0.55f; p.windSpeed = 6.0f; p.gustiness = 0.50f; p.turbulence = 0.50f;
    p.cloudiness = 0.90f; p.fogDensity = 0.38f;
    p.skyColor = Vec3(0.52f, 0.55f, 0.60f); p.sunColor = Vec3(0.54f, 0.57f, 0.62f);
    p.ambient = 0.86f; p.shadow = 0.25f; p.temperature = 11.0f; p.evapScale = 0.30f;
    presets[(int)WeatherKind::Rain] = p;

    // ---- Storm -------------------------------------------------------------
    p = WeatherPreset();
    p.rain = 1.00f; p.hail = 0.15f; p.windSpeed = 13.0f; p.gustiness = 0.90f;
    p.turbulence = 0.90f; p.cloudiness = 1.00f; p.fogDensity = 0.50f;
    p.lightningPerMin = 7.0f;
    p.skyColor = Vec3(0.38f, 0.40f, 0.46f); p.sunColor = Vec3(0.40f, 0.42f, 0.50f);
    p.ambient = 0.72f; p.shadow = 0.15f; p.temperature = 13.0f; p.evapScale = 0.30f;
    presets[(int)WeatherKind::Storm] = p;

    // ---- Snow --------------------------------------------------------------
    p = WeatherPreset();
    p.snow = 0.60f; p.windSpeed = 3.5f; p.gustiness = 0.40f; p.turbulence = 0.55f;
    p.cloudiness = 0.85f; p.fogDensity = 0.45f;
    p.skyColor = Vec3(0.76f, 0.78f, 0.82f); p.sunColor = Vec3(0.80f, 0.82f, 0.88f);
    p.ambient = 1.06f; p.shadow = 0.30f; p.temperature = -4.0f; p.evapScale = 0.40f;
    presets[(int)WeatherKind::Snow] = p;

    // ---- Blizzard ----------------------------------------------------------
    p = WeatherPreset();
    p.snow = 1.00f; p.dust = 0.30f; p.windSpeed = 16.0f; p.gustiness = 1.00f;
    p.turbulence = 1.00f; p.cloudiness = 1.00f; p.fogDensity = 0.85f;
    p.skyColor = Vec3(0.80f, 0.82f, 0.85f); p.sunColor = Vec3(0.78f, 0.80f, 0.85f);
    p.ambient = 1.02f; p.shadow = 0.10f; p.temperature = -12.0f; p.evapScale = 0.30f;
    presets[(int)WeatherKind::Blizzard] = p;

    forceKind(start);
    m_time = 0.0f;
    m_cells = false;
    setWindDirection(rndRange(0.0f, TWO_PI) * RAD2DEG);
    m_camPos = {};
    m_camForward = Vec3(0,0,1);
    m_strikeThreshold = m_boltSeed = 0;
    m_boltPosition = {};
    m_pendingThunder.clear();
    m_flashTime = 1.e9f;
    m_out = {};
    m_thunder = {};

    // The wind is its own engine; the weather only ever drives it. Seeding it
    // off the weather seed keeps one number in charge of the whole day.
    m_wind.init(seed ^ 0x9E3779B9u);
    m_wind.setGroundHeightFn(m_groundFn, m_groundUser);
    WindParams wp;
    wp.speed = m_cur.windSpeed;
    wp.directionDeg = m_windYawTarget * RAD2DEG;
    wp.gustiness = m_cur.gustiness;
    wp.turbulence = m_cur.turbulence;
    m_wind.forceParams(wp);
    // Re-init must not lose the world: whatever roofs were registered before
    // it are still roofs afterwards.
    for (const Shelter& s : m_shelters) m_wind.addObstacle(s.mn, s.mx, 0.0f);
}

void Weather::forceKind(WeatherKind k) {
    m_from = m_to = k;
    m_fromPreset = presets[(int)k];
    m_regional = m_cur = m_fromPreset;
    m_blendT = 1.0f;
    m_blendSpeed = 0.0f;
    // Start with the ground already in the state this weather would have put it
    // in, rather than making the player watch an hour of rain soak in.
    m_filmMM = saturate(m_cur.rain) * 0.35f;
    m_puddleMM = saturate(m_cur.rain) * saturate(m_cur.rain) * 1.6f;
    {
        snow::Pack pack = snow::presetPack(m_cur.snow, m_cur.temperature);
        m_snowMM = pack.depthMM;
        m_snowFreshMM = pack.freshMM;
        m_snowDensity = pack.density;
    }
}

void Weather::setKind(WeatherKind k, float blendSeconds) {
    if (k == m_to && m_blendT >= 1.0f) return;
    m_from = m_to;
    m_fromPreset = m_regional;          // don't bake local rain or temperature bias into the next blend
    m_to = k;
    m_blendT = 0.0f;
    m_blendSpeed = 1.0f / std::max(blendSeconds, 0.001f);
}

void Weather::setAutoCycle(bool on, float minSeconds, float maxSeconds) {
    m_autoCycle = on;
    m_cycleMin = minSeconds;
    m_cycleMax = std::max(maxSeconds, minSeconds + 1.0f);
    m_cycleTimer = rndRange(m_cycleMin, m_cycleMax);
}

void Weather::setWindDirection(float degrees) {
    m_windYawTarget = degrees * DEG2RAD;
    // Seed the first front upwind of the centre of town. Subsequent wind
    // changes steer the existing front without teleporting it.
    if (m_time == 0.f) {
        const float s = std::sin(m_windYawTarget), c = std::cos(m_windYawTarget);
        m_cellCentre = Vec3(145.f*c - 860.f*s, 0, -145.f*s - 860.f*c);
    }
}

float Weather::windDirection() const {
    float d = m_windYawTarget * RAD2DEG;
    d = std::fmod(d, 360.0f);
    return d < 0.0f ? d + 360.0f : d;
}

// Plausible neighbours, so the sky does not jump from blizzard to clear.
static WeatherKind nextInCycle(WeatherKind k, float u) {
    switch (k) {
        case WeatherKind::Clear:    return u < 0.7f ? WeatherKind::Cloudy   : WeatherKind::Fog;
        case WeatherKind::Cloudy:   return u < 0.4f ? WeatherKind::Clear    :
                                          (u < 0.8f ? WeatherKind::Overcast : WeatherKind::Fog);
        case WeatherKind::Overcast: return u < 0.45f ? WeatherKind::Rain    :
                                          (u < 0.7f ? WeatherKind::Cloudy   :
                                          (u < 0.9f ? WeatherKind::Snow     : WeatherKind::Fog));
        case WeatherKind::Fog:      return u < 0.6f ? WeatherKind::Cloudy   : WeatherKind::Overcast;
        case WeatherKind::Rain:     return u < 0.4f ? WeatherKind::Storm    :
                                          (u < 0.85f ? WeatherKind::Overcast : WeatherKind::Snow);
        case WeatherKind::Storm:    return WeatherKind::Rain;
        case WeatherKind::Snow:     return u < 0.35f ? WeatherKind::Blizzard : WeatherKind::Overcast;
        case WeatherKind::Blizzard: return WeatherKind::Snow;
        default:                    return WeatherKind::Clear;
    }
}

// World-space moving rain cells. Keep the ellipse in sync with stormCell()
// in clouds.hlsli. The transition is wider than the particle simulation.
WeatherPreset Weather::weatherAt(const Vec3& p) const {
    WeatherPreset w = m_regional;
    if (m_cells) {
        const float x = std::remainder(p.x - m_cellCentre.x, 3200.f) / 560.f;
        const float z = std::remainder(p.z - m_cellCentre.z, 3200.f) / 420.f;
        const float k = 1.f - smoothstep01(invlerp(.28f, 1.f, std::sqrt(x*x + z*z)));
        const WeatherKind core = w.temperature + m_tempBias < 0.f ? WeatherKind::Blizzard : WeatherKind::Storm;
        w = lerpPreset(w, presets[(int)core], k);
    }
    w.temperature += m_tempBias;
    w.windSpeed *= m_windScale;
    const float total = w.rain + w.snow;
    w.snow = total * saturate((2.f - w.temperature) * .25f);
    w.rain = total - w.snow;
    if (w.temperature < 0.f) w.hail *= .5f;
    return w;
}

void Weather::update(float dt, const Vec3& camPos, const Vec3& camFwd) {
    dt = clampf(dt, 0.0f, 0.1f);        // a long hitch must not teleport the rain
    m_time += dt;
    if (m_blendT < 1.0f) m_blendT = std::min(1.0f, m_blendT + m_blendSpeed * dt);
    m_regional = lerpPreset(m_fromPreset, presets[(int)m_to], smootherstep01(m_blendT));
    // Advect with the regional wind, independent of which district the camera visits.
    if (m_cells) {
        const float travel = dt * (6.f + m_regional.windSpeed) * m_windScale;
        m_cellCentre.x = std::remainder(m_cellCentre.x + std::sin(m_windYawTarget)*travel, 3200.f);
        m_cellCentre.z = std::remainder(m_cellCentre.z + std::cos(m_windYawTarget)*travel, 3200.f);
    }
    m_cur = weatherAt(camPos);

    // ---- automatic cycle ---------------------------------------------------
    if (m_autoCycle) {
        m_cycleTimer -= dt;
        if (m_cycleTimer <= 0.0f && m_blendT >= 1.0f) {
            setKind(nextInCycle(m_to, rnd01()), rndRange(15.0f, 45.0f));
            m_cycleTimer = rndRange(m_cycleMin, m_cycleMax);
        }
    }

    // ---- where the simulation volume sits ---------------------------------
    m_camPos = camPos;
    Vec3 f = camFwd; f.y = 0.0f;
    f = normalizeSafe(f, Vec3(0, 0, 1));
    m_camForward = f;
    m_volCenter = camPos + f * settings.volumeAhead;
    m_volCenter.y = camPos.y;
    m_camSheltered = sheltered(camPos);

    updateWind(dt);
    updateLightning(dt);
    updateAccumulation(dt);

    // ---- keep the particle population in step with the weather -------------
    m_count[0] = m_count[1] = m_count[2] = m_count[3] = m_count[4] = 0;
    for (const Particle& p : m_parts) m_count[(int)p.kind]++;

    // Superlinear at the bottom so a light rain is still a curtain, linear
    // at the top so a storm does not just add more of the same.
    retarget(PKind::Rain, (int)(std::pow(saturate(m_cur.rain), 0.78f) * settings.maxRain));
    retarget(PKind::Snow, (int)(saturate(m_cur.snow) * settings.maxSnow));
    retarget(PKind::Hail, (int)(saturate(m_cur.hail) * settings.maxHail));
    // Dust is pollen in fair weather and blowing snow once a pack is down
    // and the wind can lift it. The loft term is what makes a blizzard hug
    // the ground instead of only filling the sky with more flakes.
    {
        const float loft = snow::lofting(length(m_out.wind), m_snowMM,
                                         m_cur.temperature, snowFreshness());
        retarget(PKind::Dust, (int)(saturate(m_cur.dust + loft * 0.85f) * settings.maxDust));
    }

    integrate(dt);

    // ---- publish -----------------------------------------------------------
    m_out.skyColor       = m_cur.skyColor;
    m_out.sunColor       = m_cur.sunColor;
    m_out.ambient        = m_cur.ambient;
    m_out.shadowStrength = m_cur.shadow;
    m_out.temperature    = m_cur.temperature;

    float d = saturate(m_cur.fogDensity);
    // Falling rain scatters: a downpour eats range beyond the cloud preset.
    // Snow keeps the fog the snow presets already asked for.
    d = saturate(d + saturate(m_cur.rain) * 0.14f);
    float k = std::pow(d, 0.55f);
    m_out.fogEnd   = lerpf(settings.fogNear, settings.fogFar, k);
    m_out.fogStart = m_out.fogEnd * lerpf(0.25f, 0.03f, k);

    m_out.precipitation = saturate(m_cur.rain + m_cur.snow * 0.8f + m_cur.hail);
    // After the rain stops the wet ground still ticks; under a roof the fall
    // is muffled but the drip off the eaves is not gone.
    float falling = saturate(m_cur.rain + m_cur.hail * 0.8f);
    float drip    = saturate(m_filmMM / 0.40f) * 0.22f;
    m_out.rainLoudness = (falling + drip * (1.0f - falling))
                       * (m_camSheltered ? 0.55f : 1.0f);
    // Wind noise is what the ear at the camera hears, not what the map average
    // is: step into the lee of a wall and the roar drops with the wind.
    m_out.windLoudness  = m_wind.loudness(m_camPos);
}

// ---------------------------------------------------------------------- wind
// The weather does not own the wind any more: it drives it. Everything that
// used to live here - the profile, the gusts, the turbulence, the wake behind
// a roof - is world/Wind.*, and it is a field now rather than one vector with
// noise on it.
void Weather::updateWind(float dt) {
    WindParams wp;
    wp.speed = m_cur.windSpeed;                 // m/s at the 10 m reference
    wp.directionDeg = m_windYawTarget * RAD2DEG;
    wp.gustiness = m_cur.gustiness;
    wp.turbulence = m_cur.turbulence;
    m_wind.setTarget(wp);

    // The camera is the focus point: the mean the rest of the game reads is
    // the gust the player is standing in, not an average over the map.
    m_wind.update(dt, m_camPos);

    m_out.wind = m_wind.mean();
    m_out.gust = m_wind.gust();
}

Vec3 Weather::windAt(const Vec3& p) const {
    return m_wind.velocity(p);
}

// What a falling particle sees. The same field, minus the obstacle scan: with
// thousands of particles a box test per shelter per particle is not worth what
// it buys, and particles inside a lee get cut by the roof test anyway.
Vec3 Weather::airAt(const Vec3& p) const {
    return m_wind.velocityFast(p);
}

// Drag on a flat-ish body of this frontal area. Cd 1.0 keeps the number the
// same as the constant that used to be folded in here (0.5 * 1.225 ~ 0.6).
Vec3 Weather::windForce(const Vec3& p, float dragArea) const {
    return m_wind.force(p, dragArea, 1.0f);
}

// ----------------------------------------------------------------- lightning
// One strike: the flash envelope starts now, and the thunder is queued for
// when the sound gets here. Distance decides both how bright and how late.
void Weather::strike(float distanceMetres) {
    const float yaw = rndRange(0.f, TWO_PI);
    startBolt(distanceMetres, Vec3(std::sin(yaw), 0.f, std::cos(yaw)));
}

void Weather::strikeAhead(float distanceMetres) {
    startBolt(distanceMetres, m_camForward);
}

void Weather::startBolt(float distanceMetres, const Vec3& direction) {
    const float dist = clampf(distanceMetres, 40.0f, 8000.0f);
    const float close = 1.0f - saturate((dist - 150.0f) / 2000.0f);
    m_flashTime = 0.0f;
    m_flashDur  = 0.26f + rnd01() * 0.35f;
    m_flashPeak = 0.30f + close * 0.90f;

    m_boltPosition = m_camPos + direction * dist;
    m_boltPosition.y = groundAt(m_boltPosition.x, m_boltPosition.z);
    m_boltSeed = rndRange(1.f, 1000.f);
    // A nearby second strike can be heard before the first one.
    m_pendingThunder.push_back({dist / 343.f,
        {true, dist, .25f + close * .75f, direction, m_boltPosition}});
}

void Weather::updateLightning(float dt) {
    m_thunder.fired = false;
    m_flashTime += dt;

    float rate = m_cur.lightningPerMin / 60.0f;         // strikes per second
    if (rate > 1e-5f) {
        // Integrate the changing rate. Dividing by the tiny rate at the
        // edge of a storm could postpone every other bolt for hours.
        m_strikeThreshold -= dt * rate;
        if (dt > 0 && m_strikeThreshold <= 0.0f && m_flashTime >= m_flashDur) {
            float u = clampf(rnd01(), 1.0e-4f, 1.0f);
            m_strikeThreshold = -std::log(u);
            if (m_cells && m_regional.lightningPerMin == 0.f) {
                Vec3 delta(std::remainder(m_cellCentre.x - m_camPos.x, 3200.f) + rndRange(-180.f,180.f),
                           0, std::remainder(m_cellCentre.z - m_camPos.z, 3200.f) + rndRange(-120.f,120.f));
                startBolt(length(delta), normalizeSafe(delta, m_camForward));
            } else strike(rndRange(150.0f, 2600.0f));
        }
    } else {
        m_strikeThreshold = 0.0f;
    }

    // Flash envelope: an exponential decay chopped by a fast flicker, which is
    // what makes a strike read as a strike and not as a fade.
    float flash = 0.0f;
    if (m_flashTime < m_flashDur) {
        float t = m_flashTime / m_flashDur;
        float env = std::exp(-t * 4.2f);
        float flicker = 0.55f + 0.45f * std::sin(t * 46.0f);
        flash = m_flashPeak * env * flicker;
    }
    m_out.lightningFlash = saturate(flash) * (m_camSheltered ? 0.6f : 1.0f);

    for (auto& pending : m_pendingThunder) pending.delay -= dt;
    for (auto it = m_pendingThunder.begin(); it != m_pendingThunder.end(); ++it) {
        if (it->delay <= 0.f) {
            m_thunder = it->event;
            if (m_camSheltered) m_thunder.loudness *= .7f;
            m_pendingThunder.erase(it);
            break;
        }
    }
}

// -------------------------------------------------------------- accumulation
void Weather::updateAccumulation(float dt) {
    const float T = m_cur.temperature;
    const float hours = (dt / 3600.0f) * std::max(settings.accumulationSpeed, 0.0f);

    // ---- what is falling ---------------------------------------------------
    // Intensity in mm/h, the unit rain is actually measured in: 2 is a steady
    // rain, 10 is heavy, 30 is the kind that empties a street. The exponent is
    // what makes "heavy" a different thing rather than more of the same.
    float rainMMH = 34.0f * std::pow(saturate(m_cur.rain), 1.6f)
                  + 10.0f * saturate(m_cur.hail);

    // ---- the water balance -------------------------------------------------
    float film = m_filmMM + rainMMH * hours;
    float puddle = m_puddleMM;

    // Evaporation, also mm/h. Temperature and sunlight drive it, but so does
    // wind - moving air carries the vapour off and keeps the gradient steep,
    // which is why a breezy day dries a road faster than a hot still one.
    float sun = 1.0f - m_cur.cloudiness * 0.65f;
    float evapMMH = (0.04f + 0.018f * std::max(T, -5.0f)) * (0.45f + 0.55f * sun)
                  + 0.030f * length(m_out.wind);
    evapMMH *= m_cur.evapScale;
    if (T < 0.0f) evapMMH *= 0.15f;                 // ice only sublimates
    film -= std::max(evapMMH, 0.0f) * hours;

    // Runoff. The pavement holds a thin sheet; anything past that runs to the
    // hollows (puddles) and then the gutter. The sheet saturates in minutes,
    // the puddles keep growing through a storm and take much longer to dry.
    constexpr float kHoldMM = 0.40f;
    constexpr float kPuddleHoldMM = 4.0f;
    if (film > kHoldMM) {
        float leave = (film - kHoldMM) * (1.0f - std::exp(-dt / 16.0f));
        film -= leave;
        puddle += leave * 0.60f;                    // the rest is gutter runoff
    }
    // Deeper water, less surface per volume: puddles evaporate slower, and
    // overflow only once the hollow is full.
    puddle -= std::max(evapMMH, 0.0f) * 0.28f * hours;
    if (puddle > kPuddleHoldMM)
        puddle -= (puddle - kPuddleHoldMM) * (1.0f - std::exp(-dt / 80.0f));

    // ---- the snow balance --------------------------------------------------
    // Stick, density, melt, sublimation, wind scour and compaction live in
    // Snow.h so they can be tested without the renderer. Meltwater still
    // has to re-enter THIS film, because puddles are the water engine's.
    snow::Forcing forcing;
    forcing.snowIntensity = saturate(m_cur.snow);
    forcing.temperature   = T;
    forcing.rainMMH       = rainMMH;
    forcing.windSpeed     = length(m_out.wind);
    forcing.cloudiness    = m_cur.cloudiness;
    forcing.evapScale     = m_cur.evapScale;

    snow::Pack pack;
    pack.depthMM = m_snowMM;
    pack.freshMM = m_snowFreshMM;
    pack.density = m_snowDensity;
    snow::StepResult sr = snow::step(pack, forcing, dt, settings.accumulationSpeed);
    m_snowMM      = sr.pack.depthMM;
    m_snowFreshMM = sr.pack.freshMM;
    m_snowDensity = sr.pack.density;
    film += sr.meltWaterMM;
    if (film > kHoldMM) {
        float leave = (film - kHoldMM) * (1.0f - std::exp(-dt / 16.0f));
        film -= leave;
        puddle += leave * 0.60f;
    }

    m_filmMM = std::max(film, 0.0f);
    m_puddleMM = std::max(puddle, 0.0f);

    // ---- what everything downstream reads ----------------------------------
    // A surface reads as wet at a fraction of a millimetre and no wetter at ten,
    // so the visual saturates long before the physics does. Same for snow: the
    // ground is white well before the drift is deep.
    m_out.rainRate    = rainMMH;
    m_out.waterFilm   = m_filmMM + m_puddleMM;
    m_out.puddleDepth = m_puddleMM;
    m_out.snowDepth   = m_snowMM;
    m_out.wetness     = saturate((1.0f - std::exp(-m_filmMM * 6.0f))
                               + 0.22f * (1.0f - std::exp(-m_puddleMM * 0.35f)));
    m_out.snowCover   = snow::coverFromDepth(m_snowMM);
}

float Weather::traction() const {
    // Most of what a wet road costs you is spent in the first tenth of a
    // millimetre: the water fills the texture of the surface and the rubber
    // stops touching stone. After that it levels off until there is enough
    // standing water to float on.
    float wet = 0.18f * saturate(m_filmMM / 0.25f)
              + 0.12f * saturate(m_puddleMM / 2.5f);

    // The same water below freezing is a different problem entirely.
    float frozen = saturate((0.5f - m_out.temperature) * 2.0f);
    float ice = 0.48f * saturate(m_filmMM / 0.15f) * frozen;

    float snow = snow::tractionLoss(m_snowMM, snowFreshness(), m_out.temperature);

    return clampf(1.0f - std::max(wet, ice) - snow, 0.30f, 1.0f);
}

float Weather::snowFreshness() const {
    return (m_snowMM > 1.0e-4f) ? saturate(m_snowFreshMM / m_snowMM) : 0.0f;
}

float Weather::chill() const {
    // The wind chill index, the real one: below 10 C moving air strips the
    // boundary layer off exposed skin and the body reads several degrees colder
    // than the thermometer. v is in km/h, which is the unit the fit is in.
    float T = m_out.temperature;
    float v = length(m_out.wind) * 3.6f;
    float apparent = T;
    if (T <= 10.0f && v > 4.8f) {
        float f = std::pow(v, 0.16f);
        apparent = 13.12f + 0.6215f * T - 11.37f * f + 0.3965f * T * f;
    }
    apparent -= m_out.wetness * 6.0f;     // wet clothing loses heat far faster
    if (m_camSheltered) apparent += 3.0f;
    return saturate((14.0f - apparent) / 30.0f);
}

// ---------------------------------------------------------------- shelters --
void Weather::setLooseShelters(const Shelter* s, int n) {
    m_loose.clear();
    if (s && n > 0) m_loose.assign(s, s + n);
    WindObstacle tmp[64];
    int k = 0;
    for (size_t i = 0; i < m_loose.size() && k < 64; ++i) {
        tmp[k].mn = m_loose[i].mn;
        tmp[k].mx = m_loose[i].mx;
        tmp[k].porosity = 0.35f;   // boards, not a brownstone
        ++k;
    }
    m_wind.setLooseObstacles(tmp, k);
}

bool Weather::sheltered(const Vec3& p) const {
    auto under = [&](const std::vector<Shelter>& list) {
        for (const Shelter& s : list) {
            if (p.x >= s.mn.x && p.x <= s.mx.x && p.z >= s.mn.z && p.z <= s.mx.z
                && p.y <= s.mx.y)
                return true;
        }
        return false;
    };
    return under(m_shelters) || under(m_loose);
}

bool Weather::hitRoof(const Vec3& prev, const Vec3& now, float& roofY) const {
    auto hit = [&](const std::vector<Shelter>& list) {
        for (const Shelter& s : list) {
            if (now.x < s.mn.x || now.x > s.mx.x || now.z < s.mn.z || now.z > s.mx.z)
                continue;
            if (prev.y >= s.mx.y && now.y <= s.mx.y) { roofY = s.mx.y; return true; }
            if (now.y <= s.mx.y) { roofY = s.mx.y; return true; }
        }
        return false;
    };
    return hit(m_shelters) || hit(m_loose);
}

// --------------------------------------------------------------- particles --
void Weather::recycle(Particle& p, bool atTop) {
    float R = settings.volumeRadius;
    float H = settings.volumeHeight;
    float top = m_volCenter.y + H * 0.65f;
    float bot = m_volCenter.y - H * 0.35f;

    p.pos.x = m_volCenter.x + rndRange(-R, R);
    p.pos.z = m_volCenter.z + rndRange(-R, R);
    // Rain and hail that spawn under a ledge are recycled on the next step
    // anyway; pick another column so the curtain does not waste itself on
    // roofs the player is standing under.
    if ((p.kind == PKind::Rain || p.kind == PKind::Hail || p.kind == PKind::Snow) && !m_shelters.empty()) {
        for (int t = 0; t < 5 && (columnHasRoof(m_shelters, p.pos.x, p.pos.z) ||
                                  columnHasRoof(m_loose, p.pos.x, p.pos.z)); ++t) {
            p.pos.x = m_volCenter.x + rndRange(-R, R);
            p.pos.z = m_volCenter.z + rndRange(-R, R);
        }
    }
    p.pos.y = atTop ? top - rnd01() * H * 0.06f : rndRange(bot, top);
    p.rnd   = rnd01();
    p.life  = 0.0f;

    p.maxLife = 0.0f;

    const float rhoAir = settings.airDensity;
    const float u = clampf(rnd01(), 1.0e-3f, 1.0f);
    float density = kRhoWater, cd = kCdDrop;

    switch (p.kind) {
        case PKind::Rain: {
            // Marshall and Palmer: drop sizes in rain are exponentially
            // distributed - many small, few large - and the mean size grows
            // with the intensity. Sampling -log(u) gives exactly that curve,
            // which is why a downpour looks coarser and not merely denser.
            float mean = lerpf(0.00035f, 0.00110f, saturate(m_cur.rain));
            p.radius = clampf(-std::log(u) * mean, 0.00015f, 0.00300f);
            // Big drops flatten as they fall and drag worse than a sphere, which
            // is what stops terminal velocity from running away with radius:
            // real drops top out around 9 m/s no matter how big they get.
            density = kRhoWater;
            cd      = kCdDrop + 100.0f * p.radius;
            p.size  = 0.0065f + p.radius * 3.2f;
            break;
        }
        case PKind::Snow: {
            // Cold powder is small and light; near freezing the flakes clump
            // into heavier aggregates that fall faster and sway less.
            float mean = snow::flakeMeanRadius(m_cur.snow, m_cur.temperature);
            p.radius = clampf(-std::log(u) * mean, 0.0004f, 0.0100f);
            density = snow::flakeDensity(m_cur.temperature);
            cd      = snow::flakeCd(m_cur.temperature);
            float wet = saturate((m_cur.temperature + 2.0f) / 6.0f);
            p.size  = lerpf(0.012f, 0.007f, wet) + p.radius * lerpf(3.8f, 2.4f, wet);
            break;
        }
        case PKind::Hail: {
            p.radius = lerpf(0.0030f, 0.0140f, u * u);
            density = kRhoIce;
            cd      = kCdHail;
            p.size  = 0.008f + p.radius * 0.9f;
            break;
        }
        case PKind::Dust: {
            p.radius = lerpf(0.000020f, 0.000090f, u);
            density = kRhoDust;
            cd      = 1.0f;
            p.size  = 0.012f + p.rnd * 0.030f;
            break;
        }
        case PKind::Splash:
            return;
    }

    // Both regimes, always. Their sum is the real drag curve: the linear term
    // rules the small end, the quadratic one the large end, and adding them
    // handles the transition without anyone having to decide where it is. It is
    // also what makes drizzle fall at 1.6 m/s instead of the 2.5 the quadratic
    // law alone would give it.
    p.dragL = stokesDrag(p.radius, density);
    p.dragQ = newtonDrag(p.radius, density, cd, rhoAir);

    // Enter already moving at the speed it would have reached on the way down,
    // so a new particle does not visibly accelerate from rest.
    p.vel = airAt(p.pos) + Vec3(0.0f, -terminalSpeed(p.dragL, p.dragQ), 0.0f);
}

void Weather::spawnOne(PKind k, bool atTop) {
    Particle p;
    p.kind = k;
    recycle(p, atTop);
    m_parts.push_back(p);
}

void Weather::retarget(PKind k, int want) {
    int idx = (int)k;
    int have = m_count[idx];
    if (want > have) {
        // The very first fill seeds the whole volume, later top-ups fall in
        // from above so the extra density does not appear as a flat sheet.
        bool atTop = (have > 0);
        int add = want - have;
        m_parts.reserve(m_parts.size() + (size_t)add);
        for (int i = 0; i < add; ++i) spawnOne(k, atTop);
        m_count[idx] = want;
    } else if (want < have) {
        int kill = have - want;
        for (size_t i = m_parts.size(); i-- > 0 && kill > 0; ) {
            if (m_parts[i].kind != k) continue;
            m_parts[i] = m_parts.back();
            m_parts.pop_back();
            --kill;
        }
        m_count[idx] = want;
    }
}

void Weather::addSplash(const Vec3& pos, float dropRadius, float impactSpeed, bool icy) {
    if (m_count[(int)PKind::Splash] >= settings.maxSplash) return;

    // The crown a drop throws up scales with the drop and with how hard it
    // lands, and the ripple that follows spreads much further on standing water
    // than on dry stone - which is why a puddle in rain looks alive and a wet
    // pavement barely registers.
    float energy = saturate(impactSpeed / 9.0f);
    float wet    = 0.6f + 0.8f * saturate((m_filmMM + m_puddleMM * 0.35f) / 0.4f);

    Particle p;
    p.kind    = PKind::Splash;
    p.pos     = pos;
    p.vel     = Vec3(0, 0, 0);
    p.life    = 0.0f;
    p.radius  = dropRadius;
    p.maxLife = (0.22f + 14.0f * dropRadius + 0.14f * energy) * wet;
    p.size    = (0.016f + 11.0f * dropRadius + 0.028f * energy) * wet;
    p.rnd     = icy ? 1.0f : 0.0f;
    m_splashQueue.push_back(p);            // merged in at the end of integrate()
    m_count[(int)PKind::Splash]++;

    // A fat drop on standing water throws a second, wider ring - the crown
    // collapsing. Drizzle and dry stone do not.
    if (!icy && dropRadius > 0.0009f && wet > 1.05f
        && m_count[(int)PKind::Splash] < settings.maxSplash) {
        Particle c = p;
        c.maxLife *= 0.70f;
        c.size    *= 1.55f;
        c.rnd      = 0.0f;
        m_splashQueue.push_back(c);
        m_count[(int)PKind::Splash]++;
    }
}

void Weather::integrate(float dt) {
    const float R = settings.volumeRadius;
    const float H = settings.volumeHeight;
    const float top = m_volCenter.y + H * 0.65f;
    const float bot = m_volCenter.y - H * 0.35f;

    for (size_t i = 0; i < m_parts.size(); ) {
        Particle& p = m_parts[i];

        // ---- splashes are the only particles with a lifetime ---------------
        if (p.kind == PKind::Splash) {
            p.life += dt;
            if (p.life >= p.maxLife) {
                m_count[(int)PKind::Splash]--;
                p = m_parts.back();
                m_parts.pop_back();
                continue;
            }
            ++i;
            continue;
        }

        Vec3 prev = p.pos;

        // The air this particle is actually sitting in: mean wind on a log
        // profile, plus the turbulent eddies.
        Vec3 air = airAt(p.pos);

        // Flakes and motes do not fall straight. They shed vortices off their
        // own edges and sway across the fall line, faster the smaller they are -
        // which is why fine snow shimmers while wet aggregates drift.
        if (p.kind == PKind::Snow || p.kind == PKind::Dust) {
            float f = (p.kind == PKind::Snow)
                    ? 0.9f + 0.004f / std::max(p.radius, 0.0005f)
                    : 0.5f;
            float flutter = (p.kind == PKind::Snow)
                          ? snow::flutterScale(m_cur.temperature) : 1.0f;
            float ph = m_time * f + p.rnd * TWO_PI;
            float amp = terminalSpeed(p.dragL, p.dragQ)
                      * (0.45f + 0.35f * m_cur.turbulence) * flutter;
            // Dry flakes bob on the vortices they shed; wet ones just drift.
            float vy = (p.kind == PKind::Snow)
                     ? std::sin(ph * 1.73f + p.rnd) * 0.40f : 0.0f;
            air += Vec3(std::sin(ph), vy, std::cos(ph * 0.83f)) * amp;
        } else if (p.kind == PKind::Rain) {
            // Small gust flutter so neighbouring streaks are not parallel
            // rulers. A few tenths of a metre per second - not flake sway.
            float ph = m_time * 17.0f + p.rnd * TWO_PI;
            float amp = 0.12f + 0.55f * m_cur.turbulence;
            air += Vec3(std::sin(ph), 0.0f, std::cos(ph * 1.27f)) * amp;
        }

        // ---- drag ----------------------------------------------------------
        // One integrator for every kind of precipitation, because there is only
        // one law: gravity pulls, the air resists in proportion to the relative
        // speed. The magnitude of that relative speed is taken from the start of
        // the step and the direction implicitly, which makes the step stable at
        // any dt - an explicit step with a dust mote's relaxation rate of 300/s
        // would detonate at 60 Hz - and lands on exactly the right terminal
        // velocity, which is the one number the whole model has to get right.
        Vec3  rel  = air - p.vel;
        float rate = p.dragL + p.dragQ * length(rel);
        float inv  = 1.0f / (1.0f + rate * dt);
        p.vel = (p.vel + Vec3(0.0f, -kGravity * dt, 0.0f) + air * (rate * dt)) * inv;

        p.pos += p.vel * dt;

        // ---- roofs ---------------------------------------------------------
        float roofY = 0.0f;
        if (!m_shelters.empty() && hitRoof(prev, p.pos, roofY)) {
            if (p.kind == PKind::Rain)
                addSplash(Vec3(p.pos.x, roofY + 0.01f, p.pos.z), p.radius,
                          length(p.vel), m_cur.temperature < 1.0f);
            recycle(p, true);
            ++i;
            continue;
        }

        // ---- ground / water surface ----------------------------------------
        // The pack has thickness. Everything lands on top of it, not on the
        // dirt the height field still reports underneath.
        float g = landingAt(p.pos.x, p.pos.z) + m_snowMM * 0.001f;
        if (p.pos.y <= g) {
            switch (p.kind) {
                case PKind::Rain:
                    // Drizzle is felt as wetness, not as a ring. Spend the
                    // splash budget on drops the eye can actually see.
                    if (p.radius >= 0.00028f)
                        addSplash(Vec3(p.pos.x, g + 0.005f, p.pos.z), p.radius,
                                  length(p.vel), m_cur.temperature < 1.0f);
                    recycle(p, true);
                    break;
                case PKind::Hail:
                    if (p.vel.y < -1.0f) {
                        // Ice on stone gives back about a third of the impact,
                        // and less of it the harder the hit - past a point the
                        // stone stops bouncing the hail and starts cracking it.
                        // A snowpack eats most of that bounce.
                        float e = clampf(0.42f - 0.012f * (-p.vel.y), 0.12f, 0.42f);
                        e *= 1.0f - saturate(m_snowMM / 40.0f) * 0.70f;
                        p.pos.y = g + p.radius;
                        p.vel.y = -p.vel.y * e;
                        p.vel.x *= 0.70f;                   // and it scrubs sideways
                        p.vel.z *= 0.70f;
                        addSplash(Vec3(p.pos.x, g + 0.005f, p.pos.z),
                                  p.radius * 0.5f, length(p.vel), true);
                    } else {
                        recycle(p, true);                   // it has come to rest
                    }
                    break;
                case PKind::Dust:
                    // Motes do not land, they get carried back up on the eddy
                    // that the ground itself throws off.
                    p.pos.y = g + 0.01f;
                    p.vel.y = std::fabs(p.vel.y) * 0.5f + 0.05f;
                    break;
                case PKind::Snow: {
                    // Saltation: dry fresh snow hops back into the air once
                    // the wind is past the threshold. Wet or still air just
                    // swallows the flake (it is already in the pack budget).
                    float windH = std::sqrt(air.x * air.x + air.z * air.z);
                    float thr = snow::saltationThreshold(m_cur.temperature, snowFreshness());
                    bool lift = (m_snowMM > 0.5f) && (windH > thr)
                             && (p.rnd > 0.25f) && (m_cur.temperature < 1.0f);
                    if (lift) {
                        float hop = saturate((windH - thr) / 8.0f);
                        p.pos.y = g + 0.02f;
                        p.vel.x = air.x * (0.50f + 0.40f * hop);
                        p.vel.z = air.z * (0.50f + 0.40f * hop);
                        p.vel.y = (0.30f + 1.50f * hop) * (0.35f + 0.65f * p.rnd);
                    } else {
                        recycle(p, true);
                    }
                    break;
                }
                default:
                    recycle(p, true);
                    break;
            }
        } else if (p.pos.y > top) {
            p.pos.y -= H;                                   // updraft wrap
        }

        // ---- wrap around the camera ---------------------------------------
        float rx = p.pos.x - m_volCenter.x;
        float rz = p.pos.z - m_volCenter.z;
        if (rx >  R) p.pos.x -= 2.0f * R;
        if (rx < -R) p.pos.x += 2.0f * R;
        if (rz >  R) p.pos.z -= 2.0f * R;
        if (rz < -R) p.pos.z += 2.0f * R;
        if (p.pos.y < bot) p.pos.y += H;

        ++i;
    }

    if (!m_splashQueue.empty()) {
        m_parts.insert(m_parts.end(), m_splashQueue.begin(), m_splashQueue.end());
        m_splashQueue.clear();
    }
}

// ----------------------------------------------------------------- render --
void Weather::applyTo(FrameConstants& fc) const {
    float flash = m_out.lightningFlash;

    Vec3 sky = m_out.skyColor + Vec3(0.55f, 0.58f, 0.70f) * flash;
    fc.sky[0] = sky.x; fc.sky[1] = sky.y; fc.sky[2] = sky.z;

    Vec3 sun = m_out.sunColor + Vec3(0.50f, 0.55f, 0.70f) * flash;
    fc.lightColor[0] = sun.x; fc.lightColor[1] = sun.y; fc.lightColor[2] = sun.z;
    fc.lightColor[3] = m_out.shadowStrength * (1.0f - flash * 0.5f);

    fc.lightDir[3] = m_out.ambient * (1.0f + flash * 1.2f);   // xyz stays the app's sun

    fc.fog[0] = m_out.fogStart;
    fc.fog[1] = m_out.fogEnd;
}

WeatherConstants Weather::constants() const {
    WeatherConstants c;
    c.wet[0] = m_out.wetness;
    c.wet[1] = m_out.snowCover;
    c.wet[2] = m_out.lightningFlash;
    c.wet[3] = m_out.precipitation;
    c.wind[0] = m_out.wind.x; c.wind[1] = m_out.wind.y; c.wind[2] = m_out.wind.z;
    c.wind[3] = m_out.gust;
    c.atmos[0] = m_cur.fogDensity;
    c.atmos[1] = m_out.temperature;
    c.atmos[2] = m_cur.rain;
    c.atmos[3] = m_cur.snow;
    // The cloud deck travels faster than the wind at the 10 m reference.
    // Use its accumulated displacement so changes of speed never jump the sky.
    const Vec3 drift = m_wind.advection() * 2.0f;
    c.clouds[0] = saturate(m_cur.cloudiness);
    c.clouds[1] = drift.x;
    c.clouds[2] = drift.z;
    c.clouds[3] = m_time;
    c.cells[0] = m_cellCentre.x;
    c.cells[1] = m_cellCentre.z;
    c.cells[2] = m_cells ? 1.f : 0.f;
    c.cells[3] = saturate(m_regional.cloudiness);
    const WeatherKind core = m_regional.temperature + m_tempBias < 0.f ? WeatherKind::Blizzard : WeatherKind::Storm;
    const WeatherPreset& storm = presets[(int)core];
    c.precip[0] = m_regional.rain + m_regional.snow;
    c.precip[1] = storm.rain + storm.snow;
    c.precip[2] = m_regional.temperature + m_tempBias;
    c.precip[3] = storm.temperature + m_tempBias;
    c.bolt[0] = m_boltPosition.x;
    c.bolt[1] = m_boltPosition.y;
    c.bolt[2] = m_boltPosition.z;
    c.bolt[3] = m_boltSeed;
    return c;
}

void Weather::buildParticleVerts(std::vector<ParticleVertex>& out, const Vec3& camPos) const {
    out.clear();
    out.reserve(m_parts.size());

    const float fadeStart = settings.volumeRadius * 0.55f;
    const float fadeRange = std::max(settings.volumeRadius * 0.45f, 1.0f);

    for (const Particle& p : m_parts) {
        Vec3 d = p.pos - camPos;
        float dist = length(d);

        // Fade out right in front of the lens, and towards the volume edge so
        // particles never pop in at the wrap boundary.
        float a = saturate((dist - 0.30f) / 0.55f);
        a *= saturate(1.0f - (dist - fadeStart) / fadeRange);
        if (a <= 0.01f) continue;

        ParticleVertex v;
        v.pos  = p.pos;
        v.size = p.size;
        v.rnd  = p.rnd;

        switch (p.kind) {
            case PKind::Rain: {
                v.vel   = p.vel * settings.rainStreak;      // already a streak vector
                // Fat drops catch more light; drizzle stays a veil.
                float fat = saturate(p.radius / 0.0014f);
                v.alpha = a * lerpf(0.42f, 0.80f, fat);
                v.kind  = 0.0f;
                break;
            }
            case PKind::Snow:
                v.vel   = p.vel * 0.02f;
                v.alpha = a * 0.90f;
                v.kind  = 1.0f;
                break;
            case PKind::Hail:
                v.vel   = p.vel * (settings.rainStreak * 0.5f);
                v.alpha = a * 0.95f;
                v.kind  = 2.0f;
                break;
            case PKind::Dust:
                v.vel   = Vec3(0, 0, 0);
                v.alpha = a * 0.22f;
                v.kind  = 3.0f;
                break;
            case PKind::Splash: {
                float t = p.maxLife > 0.0f ? saturate(p.life / p.maxLife) : 1.0f;
                v.vel   = Vec3(0, 0, 0);
                v.size  = p.size * (0.28f + 2.6f * t);      // the ring expands
                v.alpha = a * 0.70f * (1.0f - t) * (1.0f - t);
                v.kind  = 4.0f;
                v.rnd   = p.rnd;                            // 1 = icy, 0 = water
                break;
            }
        }
        if (v.alpha > 0.004f) out.push_back(v);
    }
}

void Weather::render(Renderer& r, const Vec3& camPos) const {
    buildParticleVerts(m_scratch, camPos);
    r.drawParticles(m_scratch);
}

void Weather::debugDraw(Renderer& r) const {
    const float R = settings.volumeRadius;
    const float H = settings.volumeHeight;
    const Vec3 c = m_volCenter;
    float top = c.y + H * 0.65f, bot = c.y - H * 0.35f;

    Vec3 col(0.30f, 0.80f, 0.95f);
    Vec3 a0(c.x - R, bot, c.z - R), a1(c.x + R, bot, c.z - R);
    Vec3 a2(c.x + R, bot, c.z + R), a3(c.x - R, bot, c.z + R);
    Vec3 b0(a0.x, top, a0.z), b1(a1.x, top, a1.z), b2(a2.x, top, a2.z), b3(a3.x, top, a3.z);
    r.line(a0, a1, col, 0.4f); r.line(a1, a2, col, 0.4f);
    r.line(a2, a3, col, 0.4f); r.line(a3, a0, col, 0.4f);
    r.line(b0, b1, col, 0.4f); r.line(b1, b2, col, 0.4f);
    r.line(b2, b3, col, 0.4f); r.line(b3, b0, col, 0.4f);
    r.line(a0, b0, col, 0.4f); r.line(a1, b1, col, 0.4f);
    r.line(a2, b2, col, 0.4f); r.line(a3, b3, col, 0.4f);

    // wind arrow, length proportional to the current speed
    Vec3 base = m_camPos + Vec3(0, 1.0f, 0);
    Vec3 tip  = base + m_out.wind * 0.25f;
    Vec3 wcol(1.0f, 0.85f, 0.25f);
    r.line(base, tip, wcol);
    Vec3 side = normalizeSafe(cross(m_out.wind, Vec3(0, 1, 0)), Vec3(1, 0, 0)) * 0.2f;
    Vec3 back = normalizeSafe(base - tip, Vec3(0, 0, 1)) * 0.35f;
    r.line(tip, tip + back + side, wcol);
    r.line(tip, tip + back - side, wcol);

    // The field itself, on a grid at chest height: the one view in which a
    // gust front is a THING that crosses the square rather than a number that
    // goes up. Red where a roof has taken the wind away, green where it runs
    // free, and each stroke is one tenth of a second of that air's travel.
    const float step = R * 0.4f;
    for (int iz = -3; iz <= 3; ++iz) {
        for (int ix = -3; ix <= 3; ++ix) {
            Vec3 p(c.x + ix * step, 0.0f, c.z + iz * step);
            p.y = groundAt(p.x, p.z) + 1.4f;
            const WindSample s = m_wind.sample(p);
            if (s.speed < 0.05f) continue;
            const Vec3 fcol = lerp(Vec3(0.35f, 0.95f, 0.45f), Vec3(0.95f, 0.30f, 0.25f), s.shelter);
            r.line(p, p + s.velocity * 0.10f, fcol, 0.5f + 0.5f * s.gust);
        }
    }

    for (const Shelter& s : m_shelters) {
        Vec3 sc(0.95f, 0.45f, 0.30f);
        Vec3 p0(s.mn.x, s.mx.y, s.mn.z), p1(s.mx.x, s.mx.y, s.mn.z);
        Vec3 p2(s.mx.x, s.mx.y, s.mx.z), p3(s.mn.x, s.mx.y, s.mx.z);
        r.line(p0, p1, sc, 0.7f); r.line(p1, p2, sc, 0.7f);
        r.line(p2, p3, sc, 0.7f); r.line(p3, p0, sc, 0.7f);
    }
}

} // namespace pm
