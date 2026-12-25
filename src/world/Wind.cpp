#include "Wind.h"

namespace pm {

// ============================================================================
//  Deterministic noise. Nothing here keeps state: the same seed and the same
//  coordinates give the same number on every machine, every run, which is what
//  lets two clients watch the same gust cross the same field.
// ============================================================================
static inline uint32_t hashU(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
static inline float hashF(int xi, int zi, uint32_t seed) {
    uint32_t h = hashU((uint32_t)(xi * 73856093) ^ (uint32_t)(zi * 19349663) ^ seed);
    return (float)(h & 0x00FFFFFFu) * (1.0f / 16777215.0f);
}

// 2D value noise, 0..1. Smootherstep between the lattice points, so the field
// has a continuous first derivative - a gust that ramps, not one that snaps on.
static float vnoise2(float x, float z, uint32_t seed) {
    float fx = std::floor(x), fz = std::floor(z);
    int xi = (int)fx, zi = (int)fz;
    float tx = smootherstep01(x - fx), tz = smootherstep01(z - fz);
    float a = hashF(xi,     zi,     seed);
    float b = hashF(xi + 1, zi,     seed);
    float c = hashF(xi,     zi + 1, seed);
    float d = hashF(xi + 1, zi + 1, seed);
    return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), tz);
}

// ---------------------------------------------------------------- terrain ---
// Standard roughness lengths. The spread is enormous - open water is a
// thousandth of a city - and it is the reason the same 8 m/s feels like a
// different day depending on where you are standing.
float roughnessLength(Terrain t) {
    switch (t) {
        case Terrain::Water:    return 0.0002f;
        case Terrain::Grass:    return 0.03f;
        case Terrain::Farmland: return 0.10f;
        case Terrain::Suburb:   return 0.40f;
        case Terrain::Forest:   return 0.80f;
        case Terrain::City:     return 1.60f;
        default:                return 0.10f;
    }
}
const char* terrainName(Terrain t) {
    static const char* n[] = { "Water", "Grass", "Farmland", "Suburb", "Forest", "City" };
    int i = (int)t;
    return (i >= 0 && i < (int)Terrain::Count) ? n[i] : "?";
}

// ---------------------------------------------------------------------------
void Wind::init(uint32_t seed) {
    m_seed = seed ? seed : 1u;
    m_time = 0.0f;
    m_advect = Vec3(0, 0, 0);
    m_obs.clear();
    m_obsTop = -1.0e9f;

    // ---- the turbulence stack ---------------------------------------------
    // Four octaves, three modes each. The amplitudes follow Kolmogorov: in the
    // inertial subrange E(k) ~ k^-5/3, so the velocity in an octave scales as
    // k^-1/3 - each halving of the eddy size is 2^-1/3 = 0.79 of the one above.
    // The turnover time goes as k^-2/3, which is why small eddies flicker and
    // the big ones roll slowly.
    m_modes.clear();
    uint32_t s = m_seed;
    auto rnd = [&s]() { s = hashU(s + 0x9E3779B9u); return (float)(s & 0x00FFFFFFu) * (1.0f / 16777215.0f); };

    const int kOctaves = 4, kPerOctave = 3;
    for (int o = 0; o < kOctaves; ++o) {
        float scale = std::pow(2.0f, (float)o);                     // wavenumber multiplier
        float wavelength = std::max(settings.eddySize, 0.5f) / scale;
        float amp = std::pow(2.0f, -(float)o / 3.0f);               // -5/3 cascade
        float life = std::max(settings.eddyLife, 0.1f) * std::pow(2.0f, -2.0f * (float)o / 3.0f);
        for (int i = 0; i < kPerOctave; ++i) {
            Mode m;
            // A wavevector pointing anywhere, but squashed vertically: eddies
            // in the surface layer are pancakes, wider than they are tall.
            float a = rnd() * TWO_PI;
            float e = rnd() * 2.0f - 1.0f;
            Vec3 kdir = normalizeSafe(Vec3(std::cos(a), e * 1.6f, std::sin(a)), Vec3(1, 0, 0));
            m.k = kdir * (TWO_PI / wavelength);
            // Two modes in three swirl about the vertical (the horizontal
            // meander you see in grass), the third is free to lift and drop.
            Vec3 about = (i < 2) ? Vec3(0, 1, 0)
                                 : normalizeSafe(Vec3(rnd() * 2 - 1, rnd() * 2 - 1, rnd() * 2 - 1), Vec3(0, 1, 0));
            Vec3 d = cross(m.k, about);
            if (lengthSq(d) < 1e-6f) d = cross(m.k, Vec3(1, 0, 0));
            m.dir = normalize(d);                   // perpendicular to k => no divergence
            m.omega = TWO_PI / life;
            m.phase = rnd() * TWO_PI;
            m.amp = amp;
            m_modes.push_back(m);
        }
    }

    // Normalise the stack to unit RMS per component, so that asking for a
    // turbulence of sigma m/s actually gets sigma m/s and the intensity the
    // test measures is the intensity that was asked for.
    double acc = 0.0;
    const int kProbe = 512;
    for (int i = 0; i < kProbe; ++i) {
        Vec3 q(rnd() * 200.0f - 100.0f, rnd() * 40.0f, rnd() * 200.0f - 100.0f);
        float t = rnd() * 120.0f;
        Vec3 v(0, 0, 0);
        for (const Mode& m : m_modes)
            v += m.dir * (m.amp * std::cos(dot(m.k, q) + m.omega * t + m.phase));
        acc += (double)lengthSq(v);
    }
    float rms = (float)std::sqrt(acc / (double)kProbe / 3.0);
    m_modeNorm = rms > 1e-6f ? 1.0f / rms : 1.0f;

    forceParams(m_target);
}

void Wind::forceParams(const WindParams& p) {
    m_target = p;
    m_speed = std::max(p.speed, 0.0f);
    m_yaw = p.directionDeg * DEG2RAD;
    m_gustiness = saturate(p.gustiness);
    m_turbulence = saturate(p.turbulence);
    m_flowDir = Vec3(std::sin(m_yaw), 0.0f, std::cos(m_yaw));
    m_steady = m_flowDir * m_speed;
    m_mean = m_steady;
    m_gustNow = 0.0f;
}

void Wind::addObstacle(const Vec3& mn, const Vec3& mx, float porosity) {
    WindObstacle o;
    o.mn = minV(mn, mx);
    o.mx = maxV(mn, mx);
    o.porosity = saturate(porosity);
    m_obs.push_back(o);
    m_obsTop = std::max(m_obsTop, o.mx.y);
}

void Wind::setLooseObstacles(const WindObstacle* o, int n) {
    m_loose.clear();
    m_looseTop = -1.0e9f;
    if (!o || n <= 0) return;
    m_loose.assign(o, o + n);
    for (size_t i = 0; i < m_loose.size(); ++i)
        m_looseTop = std::max(m_looseTop, m_loose[i].mx.y);
}

float Wind::groundAt(float x, float z) const {
    return m_groundFn ? m_groundFn(m_groundUser, x, z) : 0.0f;
}

// ---------------------------------------------------------------------------
void Wind::update(float dt, const Vec3& focus) {
    dt = clampf(dt, 0.0f, 0.1f);        // a hitch must not teleport the gusts
    m_time += dt;

    m_speed      = damp(m_speed, std::max(m_target.speed, 0.0f), settings.speedLag, dt);
    m_gustiness  = damp(m_gustiness, saturate(m_target.gustiness), settings.speedLag, dt);
    m_turbulence = damp(m_turbulence, saturate(m_target.turbulence), settings.speedLag, dt);

    // The mean direction is never quite steady: it wanders, and it wanders
    // further the rougher the air is.
    float wander = noise1(m_time * settings.meanderRate) * settings.meanderDeg * DEG2RAD * m_turbulence;
    m_yaw = dampAngle(m_yaw, m_target.directionDeg * DEG2RAD + wander, settings.dirLag, dt);

    m_flowDir = Vec3(std::sin(m_yaw), 0.0f, std::cos(m_yaw));
    m_steady = m_flowDir * m_speed;

    // How far the frozen pattern of gusts and eddies has been carried. It is
    // integrated rather than computed as speed * time, because the speed
    // itself changes - and a pattern that jumps when the wind picks up would
    // pop every gust in the world at once.
    m_advect += m_steady * dt;

    // The mean the rest of the game reads is the wind where the camera is:
    // that is the gust the player is standing in, not an average of the map.
    float veer = 0.0f;
    float g = gustRaw(focus, veer);
    m_gustNow = g * m_gustiness;
    float mult = 1.0f, yaw = m_yaw;
    gustModulate(g, veer, mult, yaw);
    m_mean = Vec3(std::sin(yaw), 0.0f, std::cos(yaw)) * (m_speed * mult);
}

// ------------------------------------------------------------ the profile ---
// u(h) = u_ref * ln(h/z0) / ln(href/z0). Above the reference the log keeps
// climbing, which is true until the top of the boundary layer; the cap stands
// in for that, so nothing flying high gets an absurd number.
float Wind::profile(float h) const {
    const float z0 = std::max(settings.roughness, 1.0e-4f);
    if (h <= z0) return 0.0f;
    const float lnRef = std::log(std::max(settings.refHeight, z0 * 3.0f) / z0);
    return std::min(std::log(h / z0) / lnRef, 1.8f);
}

float Wind::speedAt(float heightAboveGround) const {
    return m_speed * profile(heightAboveGround);
}

// --------------------------------------------------------------- the gust ---
// Two cells of noise carried along by the flow: a slow squall that sets the
// level for a whole neighbourhood, and the gusts that ride inside it. Sampled
// at (p - advection), so the pattern is FROZEN into the air - the same gust
// reaches a point ten metres downwind ten metres / U later.
float Wind::gustRaw(const Vec3& p, float& veerOut) const {
    const float x = p.x - m_advect.x;
    const float z = p.z - m_advect.z;
    const float big = std::max(settings.squallSize, 1.0f);
    const float sml = std::max(settings.gustSize, 0.5f);

    // The pattern is not perfectly frozen either: eddies are born and die as
    // they travel, and the slow drift of the sample point is that.
    const float drift = m_time * 0.03f;

    float squall = vnoise2(x / big + drift, z / big, m_seed + 101u);
    float gust   = vnoise2(x / sml + drift * 2.0f, z / sml, m_seed + 211u);
    float g = saturate(0.55f * squall + 0.45f * gust);

    // Real gust records are skewed: long lulls, short slams. The power bends
    // the flat distribution of the noise into that shape.
    g = std::pow(g, 1.7f);

    // A gust does not arrive from the mean direction - it backs or veers as it
    // hits, which is what makes smoke and rain shiver sideways.
    veerOut = vnoise2(x / sml + 37.0f, z / sml - 17.0f, m_seed + 307u) * 2.0f - 1.0f;
    return g;
}

// Turns the 0..1 gust into the speed multiplier and direction it implies.
// Centred so that the long run average multiplier stays near one: gusts add
// above the mean only because lulls take away below it.
void Wind::gustModulate(float g, float veer, float& multOut, float& yawOut) const {
    const float kMeanG = 0.35f;                 // mean of the skewed noise
    float dev = (g - kMeanG) / 0.65f;           // about -0.54 .. +1
    float mult = 1.0f + m_gustiness * settings.gustDepth * dev;
    multOut = std::max(mult, settings.lullFloor);
    yawOut = m_yaw + veer * settings.gustVeerDeg * DEG2RAD * m_gustiness;
}

float Wind::gustAt(const Vec3& p) const {
    float veer = 0.0f;
    return gustRaw(p, veer) * m_gustiness;
}

// --------------------------------------------------------- the turbulence ---
// Sum of divergence free modes, evaluated in the frame the air is moving in.
// Every mode's direction is perpendicular to its own wavevector, so the
// divergence of the sum is identically zero - no matter how many modes, no
// matter how they are scaled. Nothing piles up, nothing thins out.
Vec3 Wind::turbulentPart(const Vec3& p, float sigma) const {
    if (sigma < 1.0e-4f || m_modes.empty()) return Vec3(0, 0, 0);
    const Vec3 q = p - m_advect;
    Vec3 v(0, 0, 0);
    for (const Mode& m : m_modes)
        v += m.dir * (m.amp * std::cos(dot(m.k, q) + m.omega * m_time + m.phase));
    return v * (sigma * m_modeNorm);
}

// ------------------------------------------------------------- free field ---
Vec3 Wind::freeField(const Vec3& p, float* gustOut, float* sigmaOut) const {
    const float h = p.y - groundAt(p.x, p.z);
    const float prof = profile(h);

    float veer = 0.0f;
    const float g = gustRaw(p, veer);
    float mult = 1.0f, yaw = m_yaw;
    gustModulate(g, veer, mult, yaw);

    // The direction also turns with height - the Ekman spiral, very small over
    // the few tens of metres a game cares about, but it is why smoke from a
    // chimney does not track the flag on the lawn exactly.
    const float veerFrac = saturate((h - 2.0f) / 40.0f) - 0.2f;
    yaw += veerFrac * settings.veerDeg * DEG2RAD;

    Vec3 w = Vec3(std::sin(yaw), 0.0f, std::cos(yaw)) * (m_speed * prof * mult);

    // Turbulence intensity rises towards the ground as 1/ln(h/z0), while the
    // mean falls the same way - so sigma itself is nearly constant through the
    // surface layer, which is exactly what anemometers see.
    const float z0 = std::max(settings.roughness, 1.0e-4f);
    const float lnRef = std::log(std::max(settings.refHeight, z0 * 3.0f) / z0);
    const float lnH = std::log(std::max(h, z0 * 1.5f) / z0);
    const float intensity = settings.turbScale * m_turbulence *
                            clampf(lnRef / std::max(lnH, 0.25f), 1.0f, 3.0f);
    const float sigma = intensity * m_speed * std::max(prof, 0.15f);

    w += turbulentPart(p, sigma);

    if (gustOut)  *gustOut = g;
    if (sigmaOut) *sigmaOut = sigma;
    return w;
}

// --------------------------------------------------------------- obstacles --
float Wind::applyObstacles(const Vec3& p, Vec3& w) const {
    const float top = std::max(m_obsTop, m_looseTop);
    if ((m_obs.empty() && m_loose.empty()) || p.y > top + 4.0f) return 0.0f;

    const Vec3 dir = m_flowDir;
    const Vec3 side = cross(dir, Vec3(0, 1, 0));
    float shelter = 0.0f;

    auto hitOne = [&](const WindObstacle& o) {
        const float height = std::max(o.mx.y - o.mn.y, 0.25f);
        if (p.y > o.mx.y + height * 0.8f) return;

        const Vec3 c = (o.mn + o.mx) * 0.5f;
        const Vec3 half = (o.mx - o.mn) * 0.5f;
        Vec3 d = p - c; d.y = 0.0f;

        const float along = dot(d, dir);                  // + = downwind of it
        const float across = std::fabs(dot(d, side));
        const float halfW = std::max(std::max(half.x, half.z), 0.05f);
        const float solid = 1.0f - o.porosity;
        const float hAbove = p.y - o.mn.y;
        if (solid < 0.01f) return;

        if (along >= 0.0f) {
            // ---- the lee -----------------------------------------------------
            const float wakeLen = height * settings.wakeLength;
            if (along > wakeLen) return;
            const float width = halfW + along * settings.wakeSpread;
            if (across > width * 1.8f) return;

            // The shear layer lifts as it travels, so the sheltered pocket is a
            // wedge, not a box.
            const float top = o.mx.y + along * 0.12f;
            if (p.y > top) {
                // Just over the crest the streamlines are squeezed and the air
                // is FASTER than the free stream. Standing on a roof in a gale
                // is worse than standing beside it, and this is why.
                const float over = saturate(1.0f - (p.y - top) / std::max(height * 0.5f, 0.5f));
                if (over > 0.0f && across < width)
                    w *= 1.0f + settings.crestSpeedUp * solid * over * (1.0f - along / wakeLen);
                return;
            }

            // Momentum deficit. It stays deep for the first body height or two
            // - a solid fence leaves a fifth of the wind behind it, which is
            // the whole reason people build them - and only then does the free
            // stream mix back in from the sides and the top.
            const float axial = 1.0f / (1.0f + std::pow(along / (2.5f * height), 1.5f));
            const float lateral = std::exp(-2.2f * sq(across / width));
            const float vert = 1.0f - smoothstep01((hAbove / std::max(top - o.mn.y, 0.1f) - 0.72f) * 3.6f);
            // ...and it has to reach zero AT the end of the lee, not step off a
            // cliff there, or there is a seam in the air at six body heights.
            const float tail = 1.0f - smoothstep01((along / wakeLen - 0.55f) / 0.45f);
            const float def = saturate(settings.wakeDeficit * solid * axial * lateral * vert * tail);
            w *= 1.0f - def;

            // Right behind a solid body the air actually runs backwards - the
            // standing eddy that collects leaves against the lee wall. It runs
            // at something like a sixth of the free stream, which is what makes
            // smoke drift back TOWARDS a wall it was just blown past.
            if (along < height * 0.9f) {
                const float rec = (1.0f - along / (height * 0.9f)) * lateral * vert * solid;
                w -= dir * (m_speed * profile(std::max(hAbove, 0.1f)) * 0.30f * rec);
            }
            shelter = std::max(shelter, def);
        } else {
            // ---- the face ----------------------------------------------------
            // Air piles up in front of a wall and climbs it. The updraught is
            // what lifts litter and snow up the windward side.
            const float front = -along;
            const float reach = height * 1.1f;
            if (front > reach || across > halfW * 1.5f || hAbove > o.mx.y - o.mn.y) return;
            const float f = (1.0f - front / reach) * (1.0f - saturate(across / (halfW * 1.5f)));
            const float sp = length(w);
            w *= 1.0f - 0.30f * solid * f;
            w += Vec3(0, 1, 0) * (sp * 0.35f * solid * f);
            shelter = std::max(shelter, 0.30f * solid * f);
        }
    };
    for (const WindObstacle& o : m_obs) hitOne(o);
    for (const WindObstacle& o : m_loose) hitOne(o);
    return shelter;
}

// ----------------------------------------------------------------- queries --
Vec3 Wind::velocity(const Vec3& p) const {
    float g = 0.0f, sigma = 0.0f;
    Vec3 w = freeField(p, &g, &sigma);
    const float shelter = applyObstacles(p, w);
    // A wake is not only slow, it is ragged: the momentum the body took out of
    // the mean flow went into eddies, and they are what shakes a flag standing
    // in the lee of a roof.
    if (shelter > 0.01f)
        w += turbulentPart(p * 1.7f + Vec3(11.0f, 5.0f, 7.0f), sigma * 0.9f * shelter);
    return w;
}

Vec3 Wind::velocityFast(const Vec3& p) const {
    return freeField(p, nullptr, nullptr);
}

WindSample Wind::sample(const Vec3& p) const {
    WindSample s;
    float g = 0.0f, sigma = 0.0f;
    Vec3 w = freeField(p, &g, &sigma);
    s.shelter = applyObstacles(p, w);
    if (s.shelter > 0.01f) {
        w += turbulentPart(p * 1.7f + Vec3(11.0f, 5.0f, 7.0f), sigma * 0.9f * s.shelter);
        sigma *= 1.0f + s.shelter;
    }
    s.velocity = w;
    s.speed = length(w);
    s.gust = g * m_gustiness;
    s.turbulence = s.speed > 0.05f ? saturate(sigma / s.speed) : 0.0f;
    s.pressure = 0.5f * settings.airDensity * s.speed * s.speed;
    return s;
}

float Wind::shelterAt(const Vec3& p) const {
    Vec3 w = m_flowDir * std::max(m_speed, 0.01f);
    return applyObstacles(p, w);
}

// ------------------------------------------------------------------ forces --
Vec3 Wind::force(const Vec3& p, float area, float cd) const {
    const Vec3 w = velocity(p);
    const float s = length(w);
    return w * (0.5f * settings.airDensity * cd * area * s);
}

Vec3 Wind::forceOn(const Vec3& p, const Vec3& objectVel, float area, float cd) const {
    const Vec3 rel = velocity(p) - objectVel;
    const float s = length(rel);
    return rel * (0.5f * settings.airDensity * cd * area * s);
}

float Wind::dynamicPressure(const Vec3& p) const {
    const float s = length(velocity(p));
    return 0.5f * settings.airDensity * s * s;
}

// ------------------------------------------------------------------ scales --
// The Beaufort scale is defined by v = 0.836 * B^1.5 m/s; inverted it gives a
// continuous force, which is more useful than the integer steps for blending.
float Wind::beaufort() const {
    const float v = length(m_mean);
    if (v <= 0.0f) return 0.0f;
    return clampf(std::pow(v / 0.836f, 2.0f / 3.0f), 0.0f, 12.0f);
}

const char* Wind::beaufortName(int force) {
    static const char* n[] = {
        "Calm", "Light air", "Light breeze", "Gentle breeze", "Moderate breeze",
        "Fresh breeze", "Strong breeze", "Near gale", "Gale", "Severe gale",
        "Storm", "Violent storm", "Hurricane"
    };
    return n[(force < 0) ? 0 : (force > 12 ? 12 : force)];
}

// The wind chill index, the real one (Environment Canada, 2001): below 10 C
// moving air strips the boundary layer off the skin and the body reads a lower
// temperature than the thermometer does. Outside its range it is not defined,
// and the plain temperature is the honest answer.
float Wind::chill(float tempC) const {
    const float v = length(m_mean) * 3.6f;           // km/h
    if (tempC > 10.0f || v < 4.8f) return tempC;
    const float f = std::pow(v, 0.16f);
    return 13.12f + 0.6215f * tempC - 11.37f * f + 0.3965f * tempC * f;
}

// Wind noise is aerodynamic: it climbs much faster than the speed does, and a
// wake roars where clean flow only hisses.
float Wind::loudness(const Vec3& p) const {
    const WindSample s = sample(p);
    const float base = saturate(std::pow(s.speed / 16.0f, 1.5f));
    return saturate(base * (1.0f + 0.35f * s.shelter));
}

// ============================================================================
//  Sway
// ============================================================================
void Sway::init(const SwayParams& p, uint32_t seed) {
    params = p;
    reset();
    m_phase = (float)(hashU(seed ? seed : 1u) & 0xFFFFu) * (TWO_PI / 65535.0f);
}

void Sway::step(const Vec3& drive, float dt) {
    const float omega = TWO_PI * std::max(params.freq, 0.01f);
    const float zeta = clampf(params.damping, 0.01f, 2.0f);
    // Semi implicit Euler: stable for this oscillator at the step sizes the
    // caller subdivides down to, and it costs four multiplies.
    m_vx += ((drive.x - m_x) * omega * omega - m_vx * (2.0f * zeta * omega)) * dt;
    m_vz += ((drive.z - m_z) * omega * omega - m_vz * (2.0f * zeta * omega)) * dt;
    m_x += m_vx * dt;
    m_z += m_vz * dt;

    // A branch bent flat cannot bend further; it stops there and stops moving
    // outwards, but it is still free to spring back.
    const float b = std::sqrt(m_x * m_x + m_z * m_z);
    const float maxB = std::max(params.maxBend, 0.01f);
    if (b > maxB) {
        const float k = maxB / b;
        m_x *= k; m_z *= k;
        const float outward = (m_vx * m_x + m_vz * m_z) / (maxB * maxB);
        if (outward > 0.0f) { m_vx -= m_x * outward; m_vz -= m_z * outward; }
    }
}

void Sway::update(const Wind& wind, const Vec3& pos, float dt) {
    if (dt > 0.0f) update(wind.sample(pos), dt);
}

void Sway::update(const WindSample& s, float dt) {
    dt = clampf(dt, 0.0f, 0.1f);
    if (dt <= 0.0f) return;

    const Vec3 flow = normalizeSafe(Vec3(s.velocity.x, 0.0f, s.velocity.z), Vec3(0, 0, 1));

    // The steady bend is the one the dynamic pressure would hold it at.
    Vec3 drive = flow * (params.response * s.pressure);

    // Flutter: the cross wind instability of a flexible edge. It shakes the
    // thing ACROSS the flow, it climbs with the speed, and it is far worse in
    // ragged air than in smooth - which is why a flag cracks in a gust and
    // hangs in a breeze.
    m_phase += dt * TWO_PI * (2.3f * std::max(params.freq, 0.01f) + 0.12f * s.speed);
    if (m_phase > TWO_PI * 1024.0f) m_phase -= TWO_PI * 1024.0f;
    const Vec3 sideDir = cross(Vec3(0, 1, 0), flow);
    drive += sideDir * (params.response * s.pressure * params.flutter *
                        0.35f * std::sin(m_phase) * (0.4f + s.gust + s.turbulence));

    // Substep so that a slow frame cannot outrun the oscillator: the spring is
    // only stable while omega * h stays small, and a 30 Hz twig at 10 fps is
    // not a small number.
    const int steps = 1 + (int)(dt * std::max(params.freq, 0.01f) * 12.0f);
    const float h = dt / (float)steps;
    for (int i = 0; i < steps; ++i) step(drive, h);
}

float Sway::bend() const { return std::sqrt(m_x * m_x + m_z * m_z); }

Vec3 Sway::axis() const {
    return normalizeSafe(Vec3(m_x, 0.0f, m_z), Vec3(0, 0, 1));
}

Quat Sway::lean() const {
    const float b = bend();
    if (b < 1.0e-5f) return Quat::identity();
    // Tilt +Y towards the bend direction: the rotation axis is the horizontal
    // one perpendicular to it.
    const Vec3 a = cross(Vec3(0, 1, 0), axis());
    if (lengthSq(a) < 1.0e-8f) return Quat::identity();
    return Quat::axisAngle(a, b);
}

Vec3 Sway::tip(const Vec3& base, float length) const {
    return base + rotate(lean(), Vec3(0, 1, 0)) * length;
}

} // namespace pm
