// =============================================================================
//  Water.cpp - the simulation half of the water engine. No renderer in here:
//  everything that touches D3D lives in WaterRender.cpp, so this file (and the
//  tests that drive it) build against nothing but Math.h.
// =============================================================================
#include "Water.h"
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
    m_drift = Vec3();
    m_parts.clear();
    m_shoals.clear();
    m_fishClock=0;
    m_windSpeed = m_windTarget = std::max(settings.windSpeed, 0.5f);
    m_windDir = m_windDirTarget = settings.windDirDeg * DEG2RAD;
    m_waveRng = m_rng;
    m_sprayRng = m_rng ^ 0x79A4B37u;
    m_siltRng = m_rng ^ 0x452dec21u;
    m_swimmer = Vec3(0,1000,0);
    m_wakePhase = m_sprayCredit = 0.f;
    m_fade = 1.f;
    m_rippleCount = 0;
    m_surfPhase = m_camSub = m_bubbleAccum = 0.f;
    m_bankSize = std::max(1, std::min(settings.waveCount, kWaveBank));
    buildSpectrum(m_banks[0]);
    advanceSpectrum(0.f);
}

// ---------------------------------------------------------------- spectrum --
// Amplitudes are not typed in: each component takes its energy from the PM
// spectrum at its own frequency, which is why raising the wind lengthens the
// waves as well as raising them. The set is then renormalised so the total
// variance matches the significant height the same spectrum predicts - that
// keeps a small set of waves honest about how rough it is.
void Water::buildSpectrum(GerstnerWave* bank) {
    m_builtSpeed = m_windSpeed;
    m_builtDir = m_windDir;
    // Particle emissions must never affect the next set of ocean waves.
    auto noise = [this]() {
        m_waveRng = m_waveRng * 1664525u + 1013904223u;
        return float(m_waveRng >> 8) / 16777216.f;
    };
    const float g = settings.gravity;
    const float U = std::max(m_windSpeed, 0.5f);
    const int count = m_bankSize;

    // Peak of the spectrum for this wind, and the height it implies.
    const float omegaP = 0.855f * g / U;
    const float hsTarget = 0.21f * U * U / g;

    // Components spread geometrically across the peak: the long swell below it
    // carries the shape of the sea, the short waves above it carry the detail.
    const float lo = 0.70f, hi = 2.40f;
    float variance = 0.0f;

    for (int i = 0; i < count; ++i) {
        const float t = (count > 1) ? (float)i / (float)(count - 1) : 0.5f;
        const float w = omegaP * (lo * std::pow(hi / lo, t));
        // Width of this component's slice of the spectrum, for S(w) dw.
        const float dw = w * (std::log(hi / lo) / (float)std::max(1, count - 1));

        const float wp4 = std::pow(omegaP / w, 4.0f);
        const float S = kPMAlpha * g * g / std::pow(w, 5.0f) * std::exp(-kPMBeta * wp4);
        float a = std::sqrt(std::max(2.0f * S * dw, 0.0f));

        GerstnerWave& gw = bank[i];
        gw.omega = w;
        gw.k = w * w / g;                       // deep water dispersion
        gw.amp = a;
        gw.phase = noise() * TWO_PI;

        // Directional spreading around the wind, alternating either side so a
        // short set never all points the same way.
        const float side = ((i & 1) ? 1.0f : -1.0f) * (0.35f + 0.65f * noise());
        const float ang = m_windDir + side * settings.spread * (0.4f + 0.6f * t);
        gw.dirX = std::sin(ang);
        gw.dirZ = std::cos(ang);

        variance += a * a * 0.5f;
    }

    // Hs = 4 sqrt(m0). Scale the set onto the height the wind asks for.
    const float hs = 4.0f * std::sqrt(std::max(variance, 1e-12f));
    const float scale = (hs > 1e-6f) ? hsTarget / hs : 1.0f;
    for (int i = 0; i < count; ++i) {
        GerstnerWave& gw = bank[i];
        gw.amp *= scale;
        // Chop, normalised so the crests sharpen without the surface folding
        // back through itself: sum(Q k A) is what has to stay under one.
        const float ka = std::max(gw.k * gw.amp, 1e-5f);
        gw.steep = clampf(settings.choppy * 0.85f / ((float)count * ka), 0.0f, 1.0f);
    }
}

// Each component retains its frequency, heading and phase throughout its
// life. Fade the old and new spectra at equal power over several seconds.
void Water::advanceSpectrum(float dt) {
    const float lag = std::max(0.f, settings.seaStateLag);
    m_windSpeed = damp(m_windSpeed, std::max(m_windTarget, settings.swellFloor), lag * 6.f, dt);
    m_windDir = dampAngle(m_windDir, m_windDirTarget, lag * 4.f, dt);
    if (dt > 0 && m_fade >= 1.f && (std::fabs(m_windSpeed - m_builtSpeed) > .28f ||
                                      std::fabs(wrapPi(m_windDir - m_builtDir)) > .14f)) {
        buildSpectrum(m_banks[1]);
        m_fade = 0.f;
    }
    if (m_fade < 1.f) {
        m_fade = std::min(1.f, m_fade + dt / 5.f);
        if (m_fade >= 1.f) std::swap(m_banks[0], m_banks[1]);
    }
    const int banks = m_fade < 1.f ? 2 : 1;
    const float angle = smoothstep01(m_fade) * (.5f * PI);
    m_waveCount = 0;
    for (int b = 0; b < banks; ++b) {
        const float weight = banks == 1 ? 1.f : (b ? std::sin(angle) : std::cos(angle));
        for (int i = 0; i < m_bankSize; ++i) {
            auto& w = m_banks[b][i];
            if (dt > 0) w.phase = wrapPi(w.phase - w.omega * dt);
            GerstnerWave& out = m_waves[m_waveCount++];
            out = w;
            out.amp *= weight;
        }
    }
    float variance = 0;
    for (int i=0; i<m_waveCount; ++i) variance += .5f*m_waves[i].amp*m_waves[i].amp;
    m_height = 4.f*std::sqrt(variance);
    m_surfPhase = wrapPi(m_surfPhase + dt * clampf(.855f*settings.gravity / m_windSpeed, .85f, 2.2f));
}

float Water::significantHeight() const { return m_height; }

void Water::setWind(const Vec3& wind) {
    const float s = lengthXZ(wind);
    if (s > 0.05f) {
        m_windTarget = clampf(s, 1.0f, 26.0f);
        m_windDirTarget = std::atan2(wind.x, wind.z);
    } else {
        m_windTarget = 1.f;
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
    return (x * n.x + z * n.z) - m_shore.distance + wobble;
}

float Water::bedHeight(float x, float z) const {
    const float d = shoreDistance(x, z);
    if (d <= 0.0f) return 0.0f;                     // dry land, the flat world
    const float slope = std::max(m_shore.slopeLen, 1.0f);
    float y = -m_shore.maxDepth * (1.0f - std::exp(-d / slope));
    // A little relief so the floor is not a drawing. Faded in from the shore so
    // the waterline itself stays exactly where the profile says it is.
    const float fade = saturate(d / 6.0f);
    y += m_shore.ripple * fade *
         std::sin(x * 0.21f + 1.3f) * std::sin(z * 0.17f - 0.7f);
    return y;
}

float Water::diveFloor(float x, float z) const {
    const float bed=bedHeight(x,z);
    const float fade=smoothstep01((settings.level-bed-.38f)/1.02f);
    if (fade<=0) return bed;
    // Rings of small stones can spill over tile boundaries. Undo the
    // quarter turns in renderBed and sample all overlapping patches.
    const float step=seabed::tileSize;
    const int cx=int(std::floor(x/step+.5f)), cz=int(std::floor(z/step+.5f));
    float h=0;
    for (int j=cz-1; j<=cz+1; ++j) for (int i=cx-1; i<=cx+1; ++i) {
        const float dx=x-i*step, dz=z-j*step;
        if (std::max(std::fabs(dx),std::fabs(dz))>9.5f) continue;
        const unsigned key=seabed::tileKey(i,j);
        Vec3 q(dx,0,dz);
        if (key&1u) q=Vec3(-dz,0,dx);
        if (key&2u) q=-q;
        for (const auto& stone:seabed::rocks(key>>2)) {
            if (stone.radius<.16f || stone.height*1.06f<h) continue;
            const Vec3 d=q-stone.centre;
            const float reach=stone.radius*1.1f+.20f;
            if (lengthSq(d)>reach*reach) continue;
            const float u=dot(d,stone.axis)/reach;
            const float v=(d.z*stone.axis.x-d.x*stone.axis.z)/(stone.width*1.1f+.20f);
            h=std::max(h,stone.height*1.06f*smoothstep01(1.16f-u*u-v*v));
        }
    }
    return bed+std::max(0.f,(h+.085f)*fade-.085f);
}

float Water::groundHeight(void* user, float x, float z) {
    const Water* w = (const Water*)user;
    return w ? w->bedHeight(x, z) : 0.0f;
}

float Water::precipitationHeight(void* user, float x, float z) {
    const Water* w = (const Water*)user;
    if (!w) return 0.0f;
    if (w->m_hasFountain) {
        const float dx=x-w->m_fountain.x, dz=z-w->m_fountain.z;
        if (dx*dx+dz*dz < kPoolRadius*kPoolRadius) return w->m_fountain.y+kPoolHeight;
    }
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

    const float d = std::max(depth, 0.02f);

    // Deep water: nothing to do. kd > 3 is the usual cut, the error there is
    // under a percent.
    if (w.k * d > 3.0f) return o;

    // Newton on u*tanh(u) = k0*d. A fixed-point iteration oscillates
    // between the two extremes on the last few centimetres of water.
    const float q = w.k * d;
    float u = std::sqrt(q * (1.f + q));
    for (int it = 0; it < 3; ++it) {
        const float t = std::tanh(u);
        u -= (u*t - q) / std::max(.0001f, t + u*(1.f - t*t));
    }
    const float k = u / d;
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
    // Share the breaker limit across the spectrum. Capping each component
    // independently can stack sixteen individually legal waves on the beach.
    const float share = saturate(2.828427f*w.amp / std::max(.0001f,m_height));
    o.amp = std::min(o.amp, hMax*share);
    return o;
}

// Period-averaged surface transport. A Gerstner orbit does not close: the
// particle spends longer under the crest than in the trough, so there is a
// leftover A² ω k in the wave's direction (Stokes). The shore-normal part of
// that flux has to come back - in deep water the return is spread over the
// whole column and the surface barely feels it; in the surf the same volume
// is squeezed through a metre of water and the surface runs the other way.
// Height is left alone so the vertex shader stays a mirror of sample().
Vec3 Water::returnFlow(Vec3 stokes, float depth) const {
    if (depth <= .02f) return Vec3();
    const Vec3 N = m_shore.normal;
    const float shoreFlux = stokes.x * N.x + stokes.z * N.z;
    const float squeeze = saturate((3.2f - depth) / 3.2f);
    // On a shoal the return flow is confined to a thin layer. Cancel
    // the normal flux as depth approaches zero, retaining the alongshore drift.
    const float back = -shoreFlux * (1.f - (1.f-squeeze)*(1.f-squeeze));
    stokes.x += N.x * back;
    stokes.z += N.z * back;
    return stokes;
}

Vec3 Water::transport(float x, float z) const {
    const float depth = stillDepth(x,z);
    if (depth <= .02f) return Vec3();
    Vec3 drift;
    for (int i=0; i<m_waveCount; ++i) {
        const LocalWave lw = localise(m_waves[i], depth);
        const float us = lw.amp*lw.amp*m_waves[i].omega*lw.k;
        drift.x += lw.dirX*us;
        drift.z += lw.dirZ*us;
    }
    return returnFlow(drift,depth);
}

// Hunt's rule of thumb: the run-up is about half the breaker height. The cap is
// the geometry of this world rather than oceanography - the land is one flat
// plane at y = 0, so water that climbed above it would not stop at a beach, it
// would flood everything to the horizon.
float Water::swashRunUp() const {
    if (m_waveCount <= 0) return 0.0f;
    return std::min(.24f * significantHeight(), std::max(-settings.level, 0.0f) * 0.85f);
}

// Approximate the integral of the excess shore-normal wave number
// through the shoal. Multiplying k(depth) by absolute world coordinates
// compresses the wave into stripes on beaches far from the origin.
float Water::wavePhase(const GerstnerWave& w, float x, float z, float depth) const {
    const float farPhase = w.k * (w.dirX*x + w.dirZ*z) + w.phase;
    const float q = std::max(depth, 0.f) * w.k;
    if (q >= 3.f) return farPhase;
    const float along = w.dirX*m_shore.normal.x + w.dirZ*m_shore.normal.z;
    const float slopeInv = std::min(10.f, m_shore.slopeLen / std::max(1.f,m_shore.maxDepth));
    return farPhase - along * slopeInv * 1.6f * (1.f-std::sqrt(q/(1.f+q))) * (1.f-q/3.f);
}

// ---------------------------------------------------------------- sampling --
WaterSample Water::sample(float x, float z) const {
    return sampleAt(Vec3(x,settings.level,z));
}

WaterSample Water::sampleAt(const Vec3& p) const {
    const float x=p.x, z=p.z;
    WaterSample s;
    const float depth = stillDepth(x, z);
    const float below=clampf(settings.level-p.y,0.f,std::max(depth,0.f));
    s.depth = depth;

    // The local dispersion solve depends only on this column's depth.
    // Reuse it for all three inversion steps, normals and Stokes drift.
    LocalWave local[kMaxWaves];
    for (int i=0; i<m_waveCount; ++i) local[i] = localise(m_waves[i],depth);
    float px=x, pz=z;
    for (int it=0; it<3; ++it) {
        Vec3 d;
        for (int i=0; i<m_waveCount; ++i) {
            const auto& w=m_waves[i];
            const float shift=w.steep*local[i].amp*std::cos(wavePhase(w,px,pz,depth));
            d.x += local[i].dirX*shift;
            d.z += local[i].dirZ*shift;
        }
        px=x-d.x;
        pz=z-d.z;
    }

    float y = settings.level;
    float nx = 0.0f, nz = 0.0f, fold = 0.0f, breaking = 0.0f, ampSum = 0.0f;
    Vec3 vel, drift;

    for (int i = 0; i < m_waveCount; ++i) {
        const GerstnerWave& w = m_waves[i];
        const LocalWave& lw = local[i];
        // Finite-depth orbital velocities. Write cosh(k(h-z))/cosh(kh)
        // and sinh(k(h-z))/sinh(kh) as exponentials with no positive
        // exponents. Long swell still moves the bottom horizontally.
        float horizontal=1, vertical=1;
        if (below>0) {
            const float incident=std::exp(-lw.k*below);
            const float reflected=std::exp(-2.f*lw.k*(depth-below));
            const float bed=reflected*incident*incident;
            horizontal=incident*(1+reflected)/(1+bed);
            vertical=incident*(1-reflected)/std::max(1.e-6f,1-bed);
        }
        const float us = lw.amp*lw.amp*w.omega*lw.k*(.5f*(sq(horizontal)+sq(vertical)));
        drift.x += lw.dirX*us;
        drift.z += lw.dirZ*us;
        const float theta = wavePhase(w, px, pz, depth);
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
        vel.y += -lw.amp * w.omega * C * vertical;
        vel.x += lw.dirX * w.steep * lw.amp * w.omega * S * horizontal;
        vel.z += lw.dirZ * w.steep * lw.amp * w.omega * S * horizontal;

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
    // A broken wave runs up the sand
    // as a bore and drains back. One oscillation at the peak period.
    const float surfaceLayer=below>0 ? std::exp(-below*4.f)*(1.f-below/depth) : 1.f;
    if (m_waveCount > 0 && depth < 2.5f) {
        const float along = x*m_shore.normal.z - z*m_shore.normal.x;
        const float runUp = swashRunUp();
        const float dist = shoreDistance(x, z);
        const float shape = std::exp(-std::max(depth, 0.0f) / 0.9f);
        const float phase = m_surfPhase + dist * .58f + .62f*std::sin(along*.47f);
        const float sw = std::sin(phase);
        y += runUp * sw * shape;
        vel.y += runUp * clampf(.855f*settings.gravity / m_windSpeed, .85f, 2.2f) * std::cos(phase) * shape * surfaceLayer;
        // The edge of the swash is the whitest water on the whole beach - but
        // only the last metre of it, where the sheet is thin.
        breaking = std::max(breaking,
                            std::exp(-std::max(depth, 0.0f) / 0.45f) *
                                saturate(0.35f + 0.65f * sw));
    }

    float rippleSpeed=0;
    sampleRipples(x,z,depth,y,nx,nz,rippleSpeed,breaking);
    vel.y+=rippleSpeed*surfaceLayer;
    s.height = y;
    s.normal = normalizeSafe(Vec3(nx, 1.0f - fold, nz), Vec3(0, 1, 0));
    // Longshore drift: the water itself goes somewhere, slowly, along the coast.
    // Stokes / undertow is the leftover of the wave field, not of the weather.
    const Vec3 T(m_shore.normal.z, 0.0f, -m_shore.normal.x);
    const float shoreBand = saturate(1.0f - depth / 6.0f);
    const float current=shoreBand*(1.f-.58f*below/std::max(.01f,depth));
    s.velocity = vel + T * (settings.currentSpeed * current)
               + returnFlow(drift, depth);
    s.foam = saturate(breaking + saturate((fold - 0.72f) * 3.0f));
    return s;
}

float Water::heightAt(float x, float z) const {
    return sample(x, z).height;
}

float Water::submergedDepth(const Vec3& p) const {
    const float bed = bedHeight(p.x, p.z);
    if (settings.level+swashRunUp() <= bed) return -1.f;
    const float y=heightAt(p.x,p.z);
    return y>bed ? y-p.y : -1.f;
}

bool Water::submerged(const Vec3& p) const {
    return submergedDepth(p) > 0.0f;
}

// ------------------------------------------------------------- buoyancy ------
float Water::submergedFraction(const Vec3& centre, float halfHeight) const {
    const float h = std::max(halfHeight, 1e-3f);
    const float bed=bedHeight(centre.x,centre.z);
    if (settings.level+swashRunUp() <= bed) return 0.f;
    const float surface=heightAt(centre.x,centre.z);
    return surface>bed ? saturate((surface-centre.y+h)/(2.f*h)) : 0.f;
}

Vec3 Water::buoyancyAccel(const Vec3& centre, const Vec3& vel, float mass, float volume,
                          float halfHeight, float dragArea) const {
    const float h = std::max(halfHeight, .001f);
    // Couple a float to the surface layer through the entire wave cycle.
    // Using the instantaneous crest here would weaken drag in one direction
    // more than the other, reversing the drift of a freely floating body.
    const float cover=settings.level-centre.y-h-.75f*m_height;
    const float t=smoothstep01(cover/std::max(.35f,h));
    const WaterSample s=sampleAt({centre.x,lerpf(settings.level,centre.y,t),centre.z});
    const float f = s.height > settings.level-s.depth ? saturate((s.height-centre.y+h)/(2.f*h)) : 0.f;
    if (f <= 0.0f) return Vec3(0.0f, -settings.gravity, 0.0f);

    // Archimedes on the submerged part, against the whole weight.
    const float up = settings.density * settings.gravity * volume * f / std::max(mass, 1e-3f);
    Vec3 a(0.0f, up - settings.gravity, 0.0f);

    // Drag is against the WATER, not against the world: a body in a current
    // that is not swimming still gets carried along by it.
    const Vec3 rel = vel - s.velocity;
    const float speed = length(rel);
    if (speed > 1e-4f) {
        const float q = 0.5f * settings.density * dragArea * f / std::max(mass, 1e-3f);
        // dragArea is broadside. For heave use the cylinder's horizontal
        // section, avoiding a broadside-sized force from vertical orbitals.
        const float heave = clampf(volume / std::max(2.f*h*dragArea, .001f), .25f, 1.f);
        a -= Vec3(rel.x, rel.y * heave, rel.z) * (q * speed);
    }
    return a;
}

// --------------------------------------------------------------- particles ---
// A finite packet of capillary-gravity waves. The CPU and shader evaluate
// the same moving envelope and its derivative at the point of interest.
void Water::disturb(const Vec3& p, float amplitude, const Vec3& motion, float age) {
    if (stillDepth(p.x, p.z) <= 0.f) return;
    int index = m_rippleCount;
    if (index == kWaterImpulses) {
        index = 0;
        for (int i=1; i<m_rippleCount; ++i)
            if (m_ripples[i].age > m_ripples[index].age) index = i;
    } else ++m_rippleCount;
    const float speed = lengthXZ(motion);
    Ripple r = {p.x, p.z, age, amplitude, 0, 0, 0, 0};
    if (speed > .15f) {
        r.dirX = motion.x/speed;
        r.dirZ = motion.z/speed;
        r.spread = .56f + .63f*saturate(speed/6.f);
        r.width = .46f + .90f*saturate(speed/12.f);
    }
    m_ripples[index] = r;
}

// A moving source pushes water to both sides. Successive ridges spread
// from the track, so a turn leaves the old wake in place. A point impact
// still sends out circular rings. See wakeSample in water.hlsl.
void Water::sampleRipples(float x, float z, float depth, float& y, float& nx,
                          float& nz, float& vy, float& foam) const {
    if (depth <= 0.f) return;
    for (int i=0; i<m_rippleCount; ++i) {
        const auto& r = m_ripples[i];
        const float dx=x-r.x, dz=z-r.z;
        const float fade = r.amp * saturate(depth*4.f) * saturate(r.age*12.f) * saturate((3.f-r.age)*3.f);
        if (r.spread > 0.f) {
            const float u = (dx*r.dirX+dz*r.dirZ)/r.width;
            if (std::fabs(u)>2.6f) continue;
            const float v = dx*r.dirZ-dz*r.dirX;
            const float side = std::sqrt(v*v+.0025f);
            const float d = side-.20f-r.age*r.spread;
            if (d>1.2f) continue;
            const float env = fade*std::exp(-u*u-1.05f*r.age);
            const float a = env*std::exp(-d*d*10.f);
            const float wave = a*std::cos(12.f*d);
            const float slope = -12.f*a*std::sin(12.f*d) - 20.f*d*wave;
            const float along = -2.f*u*wave/r.width;
            const float across = slope*v/side;
            y += wave;
            nx -= r.dirX*along+r.dirZ*across;
            nz -= r.dirZ*along-r.dirX*across;
            vy += -r.spread*slope-1.05f*wave;
            foam += 22.f*a + 18.f*env*std::exp(-4.5f*v*v);
        } else {
            const float radius=std::sqrt(dx*dx+dz*dz+.0025f);
            const float d = radius - .12f - r.age*1.65f;
            if (std::fabs(d) > 1.2f) continue;
            const float a = fade * std::exp(-r.age*1.4f-d*d*8.f);
            const float wave = a*std::sin(d*13.f);
            const float slope = 13.f*a*std::cos(d*13.f) - 16.f*d*wave;
            y += wave;
            nx -= dx*slope/radius;
            nz -= dz*slope/radius;
            vy += -1.65f*slope - 1.4f*wave;
            foam += std::fabs(slope)*1.4f;
        }
    }
}

void Water::splash(const Vec3& pos, float energy) {
    energy = clampf(energy, 0.0f, 3.0f);
    if (energy <= 0.02f) return;
    disturb(pos, .044f*std::sqrt(energy));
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
    if ((int)m_parts.size() >= settings.maxParticles) return;
    const float line = heightAt(pos.x,pos.z)+.02f;
    for (int i = 0; i < 4; ++i) {
        if ((int)m_parts.size() >= settings.maxParticles) break;
        WaterParticle p;
        p.pos = Vec3(pos.x,line,pos.z);
        p.vel = Vec3();
        p.maxLife = 1.2f + 1.4f * rnd01();
        p.size = 0.16f + 0.14f * energy + 0.11f * (float)i;
        p.rnd = rnd01();
        p.kind = WKind::Foam;
        m_parts.push_back(p);
    }
}

void Water::wake(const Vec3& pos, const Vec3& vel, float strength, float dt, float& phase) {
    const float speed = lengthXZ(vel);
    if (strength <= .01f || speed <= .15f || dt <= 0.f || stillDepth(pos.x,pos.z)<=0.f) {
        phase = 0.f;
        return;
    }
    // Each source has its own clock. Reconstruct the point of emission within
    // this frame, including the time the ridge has already been spreading.
    const float interval = 1.f / clampf(3.f + 1.6f*speed, 4.f, 13.f);
    strength = saturate(strength) * saturate(speed/1.15f);
    phase -= std::min(dt,.1f);
    while (phase < -1.e-6f) {
        const Vec3 at = pos + vel*phase;
        disturb(at,.031f*strength,vel,-phase);
        phase += interval;
        if ((int)m_parts.size() >= settings.maxParticles) continue;
        WaterParticle p;
        const float a = rnd01() * TWO_PI;
        p.pos = Vec3(at.x + std::cos(a)*.22f, heightAt(at.x,at.z)+.02f, at.z + std::sin(a)*.22f);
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

// Each kicker owns its fractional emission clock. Sand stays near the bed
// and has its own random stream, independent of waves, foam and bubbles.
void Water::stirSand(const Vec3& at, const Vec3& velocity, float power, float dt, float& credit) {
    if (dt<=0 || power<=0) return;
    const float bed=bedHeight(at.x,at.z);
    if (settings.level-bed<1.f || diveFloor(at.x,at.z)>bed+.12f) return;
    const float strength=saturate(power)*smoothstep01((1.05f-(at.y-bed))/.76f);
    credit+=std::min(dt,.1f)*strength*54.f;
    const int count=int(credit+1.e-6f);
    credit=std::max(0.f,credit-count);
    auto random=[this]() {
        m_siltRng=m_siltRng*1664525u+1013904223u;
        return float(m_siltRng>>8)/16777216.f;
    };
    for (int k=0; k<count && int(m_parts.size())<settings.maxParticles; ++k) {
        WaterParticle p;
        p.kind=WKind::Silt;
        const float a=TWO_PI*random();
        const Vec3 dir(std::cos(a),0,std::sin(a));
        p.pos=at+dir*(.04f+.18f*random());
        p.pos.y=bedHeight(p.pos.x,p.pos.z)+.04f+.08f*random();
        p.vel=dir*(.16f+.33f*random())-Vec3(velocity.x,0,velocity.z)*.23f;
        p.vel.y=(.19f+.54f*random())*(.54f+.66f*strength);
        p.size=.11f+.13f*random();
        p.maxLife=1.8f+1.7f*random();
        p.rnd=random();
        m_parts.push_back(p);
    }
}

// Lift small fans of spray from rising, breaking water close to the eye.
// Emission is visual only. It never writes back into the wave field or
// consumes the random sequence used by character impacts.
void Water::breakerSpray(float dt, const Vec3& eye) {
    const float d = shoreDistance(eye.x,eye.z);
    const float energy = saturate((m_height-.23f)*1.15f);
    const int budget = std::min(420,settings.maxParticles/3);
    if (energy<=0.f || d< -18.f || d>38.f || eye.y>16.f ||
        eye.y<settings.level-1.f || (int)m_parts.size()>=budget) return;
    const Vec3 n=m_shore.normal, tangent(n.z,0,-n.x);
    const Vec3 wind(std::sin(m_windDirTarget),0,std::cos(m_windDirTarget));
    auto rand01 = [this]() {
        m_sprayRng=m_sprayRng*1664525u+1013904223u;
        return float(m_sprayRng>>8)/16777216.f;
    };
    m_sprayCredit += dt*energy*510.f;
    while (m_sprayCredit >= 1.f) {
        m_sprayCredit-=1.f;
        const float along=(rand01()-.5f)*32.f;
        const float offshore=2.9f+rand01()*(5.f+4.f*energy);
        const Vec3 at=eye+tangent*along+n*(offshore-d);
        const WaterSample s=sample(at.x,at.z);
        if (s.depth<.15f || s.foam<.55f || s.velocity.y<-.06f ||
            s.height<settings.level+.04f) continue;
        const float kick=energy*s.foam;
        const Vec3 carry=wind*(.11f*m_windTarget)-n*(.66f+kick)+s.velocity*.42f;
        for (int k=0; k<6 && (int)m_parts.size()<budget; ++k) {
            WaterParticle p;
            p.pos=Vec3(at.x,s.height+.012f,at.z)+tangent*((rand01()-.5f)*.34f);
            p.vel=carry+tangent*(rand01()-.5f)+Vec3(0,.45f+kick*rand01()*1.98f,0);
            p.size=.007f+.017f*rand01();
            p.rnd=rand01();
            p.maxLife=.25f+.28f*rand01();
            m_parts.push_back(p);
        }
    }
}

// The moving feeding ground only biases the school. Each fish integrates
// its own velocity from a snapshot, so neighbour order cannot steer it.
void Water::steerShoal(Shoal& school, float time, float step) const {
    constexpr float span=seabed::tileSize;
    const unsigned key=seabed::tileKey(school.x,school.z);
    const float phase=TWO_PI*float(key>>16)/65536.f;
    const float omega=.156f+.037f*std::sin(phase);
    const float a=phase+time*omega;
    const Vec3 route(-4.6f*std::sin(a)*omega,0,3.3f*std::cos(a)*omega);
    Vec3 target(school.x*span+4.6f*std::cos(a),0,school.z*span+3.3f*std::sin(a));
    const float depth=stillDepth(target.x,target.z);
    target.y=settings.level-depth*(.53f+.12f*std::cos(phase)+.045f*std::sin(a*3));
    auto confine=[&](Shoal::Fish& f) {
        const float floor=bedHeight(f.pos.x,f.pos.z)+.92f;
        const float roof=settings.level-.75f;
        f.pos.y=clampf(f.pos.y,std::min(floor,roof),roof);
        if ((f.pos.y<=floor && f.velocity.y<0) || (f.pos.y>=roof && f.velocity.y>0))
            f.velocity.y=0;
    };
    if (step<=0) {
        seabed::Random rng{key};
        for (int j=0;j<kFishPerShoal;++j) {
            auto& f=school.fish[j];
            const float angle=phase+j*2.39996f, spread=.40f*std::sqrt(float(j));
            f.pos=target+Vec3(spread*std::sin(angle),.65f*(rng.unit()-.5f),spread*std::cos(angle));
            f.velocity=route+rng.radial(.14f);
            f.beat=TWO_PI*rng.unit();
            confine(f);
        }
        return;
    }
    const Shoal old=school;
    const Vec3 flow=sampleAt(target).velocity;
    for (int j=0;j<kFishPerShoal;++j) {
        auto& f=school.fish[j];
        Vec3 separate,align,gather;
        float neighbours=0;
        for (int k=0;k<kFishPerShoal;++k) {
            if (j==k) continue;
            const auto& other=old.fish[k];
            const Vec3 d=f.pos-other.pos;
            const float r2=lengthSq(d);
            if (r2>7.84f) continue;
            const float weight=1-r2/7.84f;
            gather-=d*weight;
            align+=other.velocity*weight;
            neighbours+=weight;
            separate+=d*(saturate(1-r2/.49f)/std::max(.035f,r2));
        }
        Vec3 desired=route+(target-f.pos)*.49f+separate*.76f;
        if (neighbours>.01f)
            desired+=(gather*.31f+align*.64f)/neighbours-f.velocity*.64f;
        const float mark=phase+2.4f*j;
        desired+=Vec3(.17f*std::cos(time*1.3f+mark),.16f*std::sin(time*1.7f+mark),
                      .19f*std::sin(time+mark))*1.05f;
        // Split around the diver, then reform as the alarm decays with distance.
        const Vec3 away=f.pos-m_swimmer;
        const float alarm=smoothstep01((3.5f-length(away))/2.48f);
        const Vec3 side(std::cos(m_swimmerYaw),0,-std::sin(m_swimmerYaw));
        const float turn=dot(away,side)>=0 ? 1.f : -1.f;
        desired+=(normalizeSafe(away,side)*2.9f+side*(turn*1.25f))*alarm;
        const Vec3 ahead=f.pos+f.velocity*.82f;
        const float gap=ahead.y-bedHeight(ahead.x,ahead.z);
        desired.y+=saturate((1.45f-gap)*1.7f)-saturate((ahead.y-settings.level+1.3f)*2);
        desired.y=clampf(desired.y,-.74f,.74f);
        desired*=std::min(1.f,(1.16f+alarm*1.18f)/std::max(.001f,length(desired)));
        f.velocity=dampV(f.velocity,desired,2.9f+3.4f*alarm,step);
        f.pos+=(f.velocity+flow*.32f)*step;
        confine(f);
        f.beat=wrapPi(f.beat+step*(6.8f+9.3f*length(f.velocity)+.7f*std::sin(mark)));
    }
}

void Water::updateShoals(float dt,const Vec3& eye) {
    constexpr float span=seabed::tileSize;
    if (!settings.fish || eye.y>25 || shoreDistance(eye.x,eye.z)<-14) {
        m_shoals.clear();
        m_fishClock=0;
        return;
    }
    const int cx=int(std::floor(eye.x/span+.5f)), cz=int(std::floor(eye.z/span+.5f));
    auto nearShoalTile=[&](int x,int z) {
        return sq(eye.x-x*span)+sq(eye.z-z*span)<sq(29.f);
    };
    m_shoals.erase(std::remove_if(m_shoals.begin(),m_shoals.end(),
        [&](const Shoal& s){ return !nearShoalTile(s.x,s.z); }),m_shoals.end());
    for (int z=cz-2;z<=cz+2;++z) for (int x=cx-2;x<=cx+2;++x) {
        if (m_shoals.size()>=kMaxShoals || !nearShoalTile(x,z) || ((seabed::tileKey(x,z)>>8)&3u)==0 ||
            stillDepth(x*span,z*span)<2.5f) continue;
        if (std::any_of(m_shoals.begin(),m_shoals.end(),
                        [&](const Shoal& s){ return s.x==x && s.z==z; })) continue;
        auto& s=m_shoals.emplace_back();
        s.x=x; s.z=z;
        steerShoal(s,m_time-dt-m_fishClock,0);
    }
    // A fixed step keeps the escape manoeuvre independent of render FPS.
    constexpr float step=1.f/60.f;
    m_fishClock+=dt;
    while (m_fishClock>=step-1.e-7f) {
        m_fishClock=std::max(0.f,m_fishClock-step);
        for (auto& s:m_shoals) steerShoal(s,m_time-m_fishClock,step);
    }
}

// ------------------------------------------------------------------ update ---
void Water::update(float dt, const Vec3& camPos) {
    dt = clampf(dt, 0.0f, 0.1f);
    m_time += dt;

    advanceSpectrum(dt);
    // Integrate instead of multiplying a changing wind vector by absolute time.
    m_drift += Vec3(std::sin(m_windDir),0,std::cos(m_windDir)) *
               (dt * (.24f+.06f*m_windSpeed));
    for (int i = m_rippleCount-1; i >= 0; --i) {
        Ripple& ring = m_ripples[i];
        ring.age += dt;
        if (ring.age >= 3.f) ring = m_ripples[--m_rippleCount];
    }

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
            // Rise relative to the surrounding water. Larger bubbles drift
            // off axis and their radius expands as pressure falls.
            const auto column=sampleAt(p.pos);
            const float size=saturate((p.size-.008f)/.020f);
            const float wobble=.034f+.12f*size;
            const float phase=m_time*(5.f+3.f*p.rnd)+p.rnd*33.f;
            const Vec3 lift(wobble*std::sin(phase),.28f+.34f*size,wobble*std::cos(phase*1.18f));
            p.vel=dampV(p.vel,column.velocity+lift,3.4f,dt);
            p.size*=1.f+dt*lift.y/(3.f*(10.1f+std::max(0.f,column.height-p.pos.y)));
            p.pos += p.vel * dt;
            if (p.pos.y > column.height - 0.01f) p.life = p.maxLife;
        } else if (p.kind==WKind::Silt) {
            const Vec3 current=sampleAt(p.pos).velocity;
            p.vel=dampV(p.vel,current-Vec3(0,.085f+.063f*p.rnd,0),1.24f,dt);
            p.pos+=p.vel*dt;
            p.size+=dt*(.14f+.12f*p.rnd);
            const float bed=bedHeight(p.pos.x,p.pos.z);
            if (p.pos.y<bed || p.pos.y>settings.level) p.life=p.maxLife;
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

    breakerSpray(dt,camPos);
    updateShoals(dt,camPos);
    setCamera(camPos);
}

void Water::setCamera(const Vec3& camPos) {
    m_camera = camPos;
    // Camera submersion, for the underwater post chain. Smoothed over a few
    // centimetres so breaking the surface is a crossfade, not a switch.
    const float d = submergedDepth(camPos);
    m_camSub = saturate(d / 0.12f);
}

} // namespace pm
