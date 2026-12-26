// =============================================================================
//  Water.cpp - the simulation half of the water engine. No renderer in here:
//  everything that touches D3D lives in WaterRender.cpp, so this file (and the
//  tests that drive it) build against nothing but Math.h.
// =============================================================================
#include "Water.h"
#include "LandHeight.h"
#include <cmath>
#include <algorithm>

namespace pm {

// Pierson-Moskowitz, fully developed sea. The only two constants of the model.
static const float kPMAlpha = 0.0081f;
static const float kPMBeta  = 1.25f;

// ---------------------------------------------------------------------------
float Water::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFFu) / (float)0x1000000u;
}

void Water::init(uint32_t seed) {
    m_rng = seed ? seed : 1u;
    m_time = 0.0f;
    m_parts.clear();
    m_windSpeed = m_windTarget = std::max(settings.windSpeed, 0.5f);
    m_windDir = m_windDirTarget = settings.windDirDeg * DEG2RAD;
    buildSpectrum();
}

// ---------------------------------------------------------------- spectrum --
// Amplitudes are not typed in: each component takes its energy from the PM
// spectrum at its own frequency, which is why raising the wind lengthens the
// waves as well as raising them. The set is then renormalised so the total
// variance matches the significant height the same spectrum predicts - that
// keeps a six component sea honest about how rough it is.
void Water::buildSpectrum() {
    const float g = settings.gravity;
    const float U = std::max(m_windSpeed, 0.5f);
    m_waveCount = std::max(1, std::min(settings.waveCount, kMaxWaves));

    // Peak of the spectrum for this wind, and the height it implies.
    const float omegaP = 0.855f * g / U;
    const float hsTarget = 0.21f * U * U / g;

    // Components spread geometrically across the peak: the long swell below it
    // carries the shape of the sea, the short waves above it carry the detail.
    const float lo = 0.70f, hi = 2.40f;
    float variance = 0.0f;

    for (int i = 0; i < m_waveCount; ++i) {
        const float t = (m_waveCount > 1) ? (float)i / (float)(m_waveCount - 1) : 0.5f;
        const float w = omegaP * (lo * std::pow(hi / lo, t));
        // Width of this component's slice of the spectrum, for S(w) dw.
        const float dw = w * (std::log(hi / lo) / (float)std::max(1, m_waveCount - 1));

        const float wp4 = std::pow(omegaP / w, 4.0f);
        const float S = kPMAlpha * g * g / std::pow(w, 5.0f) * std::exp(-kPMBeta * wp4);
        float a = std::sqrt(std::max(2.0f * S * dw, 0.0f));

        GerstnerWave& gw = m_waves[i];
        gw.omega = w;
        gw.k = w * w / g;                       // deep water dispersion
        gw.amp = a;
        gw.phase = rnd01() * TWO_PI;

        // Directional spreading around the wind, alternating either side so a
        // short set never all points the same way.
        const float side = ((i & 1) ? 1.0f : -1.0f) * (0.35f + 0.65f * rnd01());
        const float ang = m_windDir + side * settings.spread * (0.4f + 0.6f * t);
        gw.dirX = std::sin(ang);
        gw.dirZ = std::cos(ang);

        variance += a * a * 0.5f;
    }

    // Hs = 4 sqrt(m0). Scale the set onto the height the wind asks for.
    const float hs = 4.0f * std::sqrt(std::max(variance, 1e-12f));
    const float scale = (hs > 1e-6f) ? hsTarget / hs : 1.0f;
    for (int i = 0; i < m_waveCount; ++i) {
        GerstnerWave& gw = m_waves[i];
        gw.amp *= scale;
        // Chop, normalised so the crests sharpen without the surface folding
        // back through itself: sum(Q k A) is what has to stay under one.
        const float ka = std::max(gw.k * gw.amp, 1e-5f);
        gw.steep = clampf(settings.choppy * 0.85f / ((float)m_waveCount * ka), 0.0f, 1.0f);
    }
}

float Water::significantHeight() const {
    float variance = 0.0f;
    for (int i = 0; i < m_waveCount; ++i) variance += m_waves[i].amp * m_waves[i].amp * 0.5f;
    return 4.0f * std::sqrt(std::max(variance, 0.0f));
}

void Water::setWind(const Vec3& wind) {
    const float s = lengthXZ(wind);
    if (s > 0.05f) {
        m_windTarget = clampf(s, 1.0f, 26.0f);
        m_windDirTarget = std::atan2(wind.x, wind.z);
    } else {
        m_windTarget = clampf(settings.windSpeed, 1.0f, 26.0f);
    }
}

// ------------------------------------------------------------- the basin -----
float Water::shoreDistance(float x, float z) const {
    const Vec3 n = m_shore.normal;
    // Along-shore coordinate, so the coast can wander instead of being a line.
    const float along = x * n.z - z * n.x;
    const float wobble = m_shore.wobbleAmp *
                         (std::sin(along / std::max(m_shore.wobbleLen, 1.0f)) * 0.7f +
                          std::sin(along / std::max(m_shore.wobbleLen * 0.37f, 1.0f)) * 0.3f);
    const float d = (x * n.x + z * n.z) - m_shore.distance + wobble;
    if (!m_shore.twoBanks()) return d;
    float quay, beach;
    farShore(x, z, quay, beach);
    return std::min(d, std::max(quay, beach));
}

void Water::farShore(float x, float z, float& quay, float& beach) const {
    const Vec3 n = m_shore.normal;
    const float* b = m_shore.basin;
    quay = std::max(m_shore.farBank - (x * n.x + z * n.z), std::min(b[2] - x, std::min(z - b[1], b[3] - z)));
    beach = (x * n.z - z * n.x) - m_shore.headland;
}

float Water::bedHeight(float x, float z) const {
    const float d = shoreDistance(x, z);
    if (d <= 0.0f) return Land::floorAt(x, z);       // dry land: flat, but for the hills of New York
    const float slope = std::max(m_shore.slopeLen, 1.0f);
    float y = -m_shore.maxDepth * (1.0f - std::exp(-d / slope));
    if (m_shore.twoBanks()) {
        // Whichever way out is the deeper: a quay drops at once, a beach slowly.
        float quay, beach;
        farShore(x, z, quay, beach);
        const float fall = std::max(1.0f - std::exp(-std::max(quay, 0.0f) / slope),
                                    1.0f - std::exp(-std::max(beach, 0.0f) / std::max(m_shore.beachLen, 1.0f)));
        y = std::max(y, -m_shore.maxDepth * fall);
    }
    // A little relief so the floor is not a drawing. Faded in from the shore so
    // the waterline itself stays exactly where the profile says it is.
    const float fade = saturate(d / 6.0f);
    y += m_shore.ripple * fade *
         std::sin(x * 0.21f + 1.3f) * std::sin(z * 0.17f - 0.7f);
    return y;
}

float Water::groundHeight(void* user, float x, float z) {
    const Water* w = (const Water*)user;
    return w ? w->bedHeight(x, z) : 0.0f;
}

float Water::precipitationHeight(void* user, float x, float z) {
    const Water* w = (const Water*)user;
    if (!w) return 0.0f;
    const float bed = w->bedHeight(x, z);
    // Still water, not the moving crest: a splash lives a fifth of a second
    // and riding every swell would just make the rings swim.
    if (w->settings.level > bed) return w->settings.level;
    return bed;
}

float Water::stillDepth(float x, float z) const {
    return settings.level - bedHeight(x, z);
}

// ---------------------------------------------------------------- one wave --
// Shoaling, refraction and breaking are all consequences of one thing: in
// shallow water the period is conserved but the speed is not. Solve the full
// dispersion relation for k at this depth and the rest follows.
Water::LocalWave Water::localise(const GerstnerWave& w, float depth) const {
    LocalWave o;
    o.dirX = w.dirX; o.dirZ = w.dirZ;
    o.k = w.k; o.amp = w.amp; o.breaking = 0.0f;

    const float g = settings.gravity;
    // Between two banks the waves keep the shape the channel's depth gives them and
    // are only cut down in the shallows: the coast has more than one side to turn to,
    // and a wave number that changed along it would tear the surface.
    const float d = m_shore.twoBanks() ? m_shore.maxDepth + settings.level : std::max(depth, 0.02f);

    // Deep water: nothing to do. kd > 3 is the usual cut, the error there is
    // under a percent.
    const float hCut = 0.5f * settings.breakRatio * std::max(depth, 0.0f);
    if (w.k * d > 3.0f) {
        if (m_shore.twoBanks() && o.amp > 0.62f * hCut) {
            o.breaking = saturate((o.amp / std::max(hCut, 1e-4f) - 0.62f) * 2.2f);
            o.amp = std::min(o.amp, hCut);
        }
        return o;
    }

    // w^2 = g k tanh(k d), by fixed point from the deep water k.
    float k = w.k;
    for (int it = 0; it < 4; ++it) {
        const float t = std::tanh(std::max(k * d, 1e-4f));
        k = w.omega * w.omega / (g * std::max(t, 1e-4f));
    }
    o.k = k;

    const float c0 = w.omega / std::max(w.k, 1e-5f);
    const float c  = w.omega / std::max(k, 1e-5f);

    // Group velocity: shoaling is the ratio of the two.
    const float kd2 = 2.0f * k * d;
    const float n = (kd2 > 20.0f) ? 0.5f : 0.5f * (1.0f + kd2 / std::sinh(kd2));
    const float shoal = std::sqrt(std::max(0.5f * c0 / std::max(n * c, 1e-5f), 0.0f));

    // Refraction. Snell against the depth contours, which run along the shore:
    // sin(theta)/c is conserved, so a wave slowing down turns to face the beach.
    const Vec3 N = m_shore.normal;
    const Vec3 T(N.z, 0.0f, -N.x);
    const float sin0 = w.dirX * T.x + w.dirZ * T.z;
    const float cos0 = -(w.dirX * N.x + w.dirZ * N.z);
    float refract = 1.0f;
    if (cos0 > 0.05f) {
        const float sin1 = clampf(sin0 * (c / std::max(c0, 1e-5f)), -0.999f, 0.999f);
        const float cos1 = std::sqrt(std::max(1.0f - sin1 * sin1, 1e-4f));
        o.dirX = T.x * sin1 - N.x * cos1;
        o.dirZ = T.z * sin1 - N.z * cos1;
        refract = std::sqrt(clampf(cos0 / cos1, 0.0f, 4.0f));
    }

    o.amp = w.amp * shoal * refract;

    // Breaking. A wave cannot be taller than about 0.78 of the water it is in;
    // past that it spills forward, which is where foam comes from. The white
    // water starts a little before the limit - a wave that is two thirds of the
    // way to breaking is already tearing along its crest.
    const float hMax = 0.5f * settings.breakRatio * std::max(depth, 0.0f);
    o.breaking = saturate((o.amp / std::max(hMax, 1e-4f) - 0.62f) * 2.2f);
    if (o.amp > hMax) o.amp = hMax;
    return o;
}

// Period-averaged surface transport. A Gerstner orbit does not close: the
// particle spends longer under the crest than in the trough, so there is a
// leftover A² ω k in the wave's direction (Stokes). The shore-normal part of
// that flux has to come back - in deep water the return is spread over the
// whole column and the surface barely feels it; in the surf the same volume
// is squeezed through a metre of water and the surface runs the other way.
// Height is left alone so the vertex shader stays a mirror of sample().
Vec3 Water::stokesField(float x, float z, float depth) const {
    (void)x; (void)z;
    if (depth <= 0.02f) return Vec3();

    Vec3 stokes;
    for (int i = 0; i < m_waveCount; ++i) {
        const GerstnerWave& w = m_waves[i];
        const LocalWave lw = localise(w, depth);
        const float us = lw.amp * lw.amp * w.omega * lw.k;
        stokes.x += lw.dirX * us;
        stokes.z += lw.dirZ * us;
    }

    const Vec3 N = m_shore.normal;
    const float shoreFlux = stokes.x * N.x + stokes.z * N.z;
    const float squeeze = saturate((3.2f - depth) / 3.2f);
    const float back = -shoreFlux * squeeze * 0.85f;
    stokes.x += N.x * back;
    stokes.z += N.z * back;
    return stokes;
}

Vec3 Water::transport(float x, float z) const {
    return stokesField(x, z, stillDepth(x, z));
}

// Hunt's rule of thumb: the run-up is about half the breaker height. The cap is
// the geometry of this world rather than oceanography - the land is one flat
// plane at y = 0, so water that climbed above it would not stop at a beach, it
// would flood everything to the horizon.
float Water::swashRunUp() const {
    if (m_waveCount <= 0) return 0.0f;
    return std::min(0.55f * 2.0f * m_waves[0].amp, std::max(-settings.level, 0.0f) * 0.85f);
}

// The horizontal part of the Gerstner displacement - the thing that has to be
// inverted to answer "how high is the water over THIS column".
Vec3 Water::horizontalDisplacement(float x, float z, float depth) const {
    Vec3 d;
    for (int i = 0; i < m_waveCount; ++i) {
        const GerstnerWave& w = m_waves[i];
        const LocalWave lw = localise(w, depth);
        const float theta = lw.k * (lw.dirX * x + lw.dirZ * z) - w.omega * m_time + w.phase;
        const float q = w.steep * lw.amp * std::cos(theta);
        d.x += lw.dirX * q;
        d.z += lw.dirZ * q;
    }
    return d;
}

// ---------------------------------------------------------------- sampling --
WaterSample Water::sample(float x, float z) const {
    WaterSample s;
    const float depth = stillDepth(x, z);
    s.depth = depth;

    // A Gerstner surface is parametric: the vertex that ends up over (x,z)
    // started somewhere else. Three fixed point steps put it back.
    float px = x, pz = z;
    for (int it = 0; it < 3; ++it) {
        const Vec3 d = horizontalDisplacement(px, pz, depth);
        px = x - d.x;
        pz = z - d.z;
    }

    float y = settings.level;
    float nx = 0.0f, nz = 0.0f, fold = 0.0f, breaking = 0.0f, ampSum = 0.0f;
    Vec3 vel;

    for (int i = 0; i < m_waveCount; ++i) {
        const GerstnerWave& w = m_waves[i];
        const LocalWave lw = localise(w, depth);
        const float theta = lw.k * (lw.dirX * px + lw.dirZ * pz) - w.omega * m_time + w.phase;
        const float S = std::sin(theta), C = std::cos(theta);
        const float wa = lw.k * lw.amp;

        y += lw.amp * S;
        // GPU Gems' closed form normal for a sum of Gerstner waves: no cross
        // product and no finite differences, so it stays exact at any scale.
        nx -= lw.dirX * wa * C;
        nz -= lw.dirZ * wa * C;
        fold += w.steep * wa * S;

        // Orbital motion. A swimmer is carried by this, which is why a swell
        // moves you about even when you stop stroking.
        vel.y += -lw.amp * w.omega * C;
        vel.x += lw.dirX * w.steep * lw.amp * w.omega * S;
        vel.z += lw.dirZ * w.steep * lw.amp * w.omega * S;

        breaking = std::max(breaking, lw.breaking);
        ampSum += lw.amp;
    }

    // What breaks is the SEA, not one component of it. Six waves of fifteen
    // centimetres each are a metre of water moving, and a metre of water moving
    // through one metre of depth is the surf zone, even though no single
    // component is anywhere near its own limit. It is the CREST that goes
    // white, though: a trough stays clear right through the surf.
    const float crest = saturate((y - settings.level) / std::max(0.55f * ampSum, 0.05f));
    if (depth > 0.01f) {
        const float hs = 2.0f * ampSum;
        breaking = std::max(breaking,
                            saturate((hs / std::max(settings.breakRatio * depth, 1e-3f)
                                      - 0.70f) * 2.0f));
    }
    breaking *= crest;

    // ---- swash --------------------------------------------------------------
    // A broken wave does not stop at the still water line: it runs up the sand
    // as a bore and drains back. One oscillation at the peak period.
    if (m_waveCount > 0 && depth < 2.5f) {
        const GerstnerWave& w0 = m_waves[0];
        const float runUp = swashRunUp();
        const float dist = shoreDistance(x, z);
        const float shape = std::exp(-std::max(depth, 0.0f) / 0.9f);
        const float phase = w0.omega * m_time - dist * 0.10f + w0.phase;
        const float sw = std::sin(phase);
        y += runUp * sw * shape;
        vel.y += runUp * w0.omega * std::cos(phase) * shape;
        // The edge of the swash is the whitest water on the whole beach - but
        // only the last metre of it, where the sheet is thin.
        breaking = std::max(breaking,
                            std::exp(-std::max(depth, 0.0f) / 0.45f) *
                                saturate(0.35f + 0.65f * sw));
    }

    s.height = y;
    s.normal = normalizeSafe(Vec3(nx, 1.0f - fold, nz), Vec3(0, 1, 0));
    // Longshore drift: the water itself goes somewhere, slowly, along the coast.
    // Stokes / undertow is the leftover of the wave field, not of the weather.
    const Vec3 T(m_shore.normal.z, 0.0f, -m_shore.normal.x);
    const float shoreBand = saturate(1.0f - depth / 6.0f);
    s.velocity = vel + T * (settings.currentSpeed * shoreBand)
               + stokesField(x, z, depth);
    s.foam = saturate(breaking + saturate((fold - 0.72f) * 3.0f));
    return s;
}

float Water::heightAt(float x, float z) const {
    return sample(x, z).height;
}

float Water::submergedDepth(const Vec3& p) const {
    const float bed = bedHeight(p.x, p.z);
    if (settings.level <= bed) return -1.0f;          // dry land, no basin here
    return heightAt(p.x, p.z) - p.y;
}

bool Water::submerged(const Vec3& p) const {
    return submergedDepth(p) > 0.0f;
}

// ------------------------------------------------------------- buoyancy ------
float Water::submergedFraction(const Vec3& centre, float halfHeight) const {
    const float h = std::max(halfHeight, 1e-3f);
    if (settings.level <= bedHeight(centre.x, centre.z)) return 0.0f;   // no basin here
    const float surface = heightAt(centre.x, centre.z);
    return saturate((surface - (centre.y - h)) / (2.0f * h));
}

Vec3 Water::buoyancyAccel(const Vec3& centre, const Vec3& vel, float mass, float volume,
                          float halfHeight, float dragArea) const {
    const float f = submergedFraction(centre, halfHeight);
    if (f <= 0.0f) return Vec3(0.0f, -settings.gravity, 0.0f);

    // Archimedes on the submerged part, against the whole weight.
    const float up = settings.density * settings.gravity * volume * f / std::max(mass, 1e-3f);
    Vec3 a(0.0f, up - settings.gravity, 0.0f);

    // Drag is against the WATER, not against the world: a body in a current
    // that is not swimming still gets carried along by it.
    const WaterSample s = sample(centre.x, centre.z);
    const Vec3 rel = vel - s.velocity;
    const float speed = length(rel);
    if (speed > 1e-4f) {
        const float q = 0.5f * settings.density * dragArea * f / std::max(mass, 1e-3f);
        a -= rel * (q * speed);
    }
    return a;
}

// --------------------------------------------------------------- particles ---
void Water::splash(const Vec3& pos, float energy) {
    energy = clampf(energy, 0.0f, 3.0f);
    if (energy <= 0.02f) return;
    const int n = std::min(48, (int)(6.0f + energy * 26.0f));
    for (int i = 0; i < n; ++i) {
        if ((int)m_parts.size() >= settings.maxParticles) break;
        WaterParticle p;
        const float a = rnd01() * TWO_PI;
        const float r = 0.25f + 0.9f * rnd01();
        const float up = (1.4f + 2.6f * rnd01()) * (0.4f + energy);
        p.pos = pos + Vec3(std::cos(a) * 0.12f, 0.02f, std::sin(a) * 0.12f);
        p.vel = Vec3(std::cos(a) * r * energy, up, std::sin(a) * r * energy);
        p.maxLife = 0.5f + 0.7f * rnd01();
        p.size = 0.020f + 0.035f * rnd01();
        p.rnd = rnd01();
        p.kind = WKind::Spray;
        m_parts.push_back(p);
    }
    // The ring of foam the entry leaves behind on the surface.
    for (int i = 0; i < 4; ++i) {
        if ((int)m_parts.size() >= settings.maxParticles) break;
        WaterParticle p;
        p.pos = Vec3(pos.x, heightAt(pos.x, pos.z) + 0.02f, pos.z);
        p.vel = Vec3();
        p.maxLife = 1.2f + 1.4f * rnd01();
        p.size = 0.16f + 0.14f * energy + 0.11f * (float)i;
        p.rnd = rnd01();
        p.kind = WKind::Foam;
        m_parts.push_back(p);
    }
}

void Water::wake(const Vec3& pos, const Vec3& vel, float strength, float dt) {
    if (strength <= 0.01f || dt <= 0.0f) return;
    m_wakeAccum += dt * (2.0f + 9.0f * strength);
    while (m_wakeAccum >= 1.0f) {
        m_wakeAccum -= 1.0f;
        if ((int)m_parts.size() >= settings.maxParticles) break;
        WaterParticle p;
        const float a = rnd01() * TWO_PI;
        p.pos = Vec3(pos.x + std::cos(a) * 0.22f,
                     heightAt(pos.x, pos.z) + 0.02f,
                     pos.z + std::sin(a) * 0.22f);
        // Foam is left BEHIND: it keeps a fraction of the body's motion and
        // then belongs to the water, which is what makes a wake read as a trail
        // rather than as a cloud stuck to the swimmer.
        p.vel = vel * 0.25f;
        p.vel.y = 0.0f;
        p.maxLife = 1.0f + 1.8f * rnd01();
        p.size = 0.09f + 0.11f * rnd01() + strength * 0.07f;
        p.rnd = rnd01();
        p.kind = WKind::Foam;
        m_parts.push_back(p);
    }
}

void Water::bubbles(const Vec3& pos, const Vec3& vel, float rate, float dt) {
    if (rate <= 0.01f || dt <= 0.0f) return;
    m_bubbleAccum += dt * rate * 30.0f;
    while (m_bubbleAccum >= 1.0f) {
        m_bubbleAccum -= 1.0f;
        if ((int)m_parts.size() >= settings.maxParticles) break;
        WaterParticle p;
        p.pos = pos + Vec3((rnd01() - 0.5f) * 0.20f, (rnd01() - 0.5f) * 0.20f,
                           (rnd01() - 0.5f) * 0.20f);
        p.vel = vel * 0.3f + Vec3(0.0f, 0.22f + 0.30f * rnd01(), 0.0f);
        p.maxLife = 2.5f + 2.0f * rnd01();
        p.size = 0.008f + 0.020f * rnd01();
        p.rnd = rnd01();
        p.kind = WKind::Bubble;
        m_parts.push_back(p);
    }
}

// ------------------------------------------------------------------ update ---
void Water::update(float dt, const Vec3& camPos) {
    dt = clampf(dt, 0.0f, 0.1f);
    m_time += dt;

    // The sea follows the wind with a long lag, and the spectrum is only
    // rebuilt when the state has actually moved - it is a dozen pow() calls.
    const float lag = settings.seaStateLag;
    const float prev = m_windSpeed;
    m_windSpeed = damp(m_windSpeed, m_windTarget, lag * 12.0f, dt);
    m_windDir = dampAngle(m_windDir, m_windDirTarget, lag * 8.0f, dt);
    if (std::fabs(m_windSpeed - prev) > 0.02f) buildSpectrum();

    // ---- particles ----
    const float g = settings.gravity;
    for (size_t i = 0; i < m_parts.size();) {
        WaterParticle& p = m_parts[i];
        p.life += dt;

        if (p.kind == WKind::Spray) {
            p.vel.y -= g * dt;
            p.vel -= p.vel * (0.9f * dt);              // air drag on a droplet
            p.pos += p.vel * dt;
            // A droplet dies when it rejoins the sea, not when a timer says so.
            if (p.pos.y < heightAt(p.pos.x, p.pos.z)) p.life = p.maxLife;
        } else if (p.kind == WKind::Bubble) {
            // Bubbles rise, wobble, and pop at the surface.
            p.vel.y = damp(p.vel.y, 0.25f + p.rnd * 0.35f, 3.0f, dt);
            p.vel.x += std::sin((m_time + p.rnd * 6.0f) * 7.0f) * 0.25f * dt;
            p.vel.z += std::cos((m_time + p.rnd * 4.0f) * 6.0f) * 0.25f * dt;
            p.vel.x = damp(p.vel.x, 0.0f, 1.5f, dt);
            p.vel.z = damp(p.vel.z, 0.0f, 1.5f, dt);
            p.pos += p.vel * dt;
            if (p.pos.y > heightAt(p.pos.x, p.pos.z) - 0.01f) p.life = p.maxLife;
        } else {
            // Foam floats: it is carried by the water it sits on.
            const WaterSample s = sample(p.pos.x, p.pos.z);
            p.vel = lerp(p.vel, Vec3(s.velocity.x, 0.0f, s.velocity.z), saturate(dt * 2.5f));
            p.pos += p.vel * dt;
            p.pos.y = s.height + 0.02f;
            p.size += dt * 0.07f;                      // foam spreads as it dies
        }

        if (p.life >= p.maxLife) {
            m_parts[i] = m_parts.back();
            m_parts.pop_back();
        } else {
            ++i;
        }
    }

    // Camera submersion, for the underwater post chain. Smoothed over a few
    // centimetres so breaking the surface is a crossfade, not a switch.
    const float d = submergedDepth(camPos);
    m_camSub = saturate(d / 0.12f);
}

} // namespace pm
