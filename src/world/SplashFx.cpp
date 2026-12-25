#include "SplashFx.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
constexpr float kG = 9.81f;
// Drag of a water drop of this radius over its speed, 1/m.
float dropDrag(float r) { return 3.0f * 0.5f * 1.225f / (8.0f * r * 1000.0f); }
}

float SplashFx::rnd() {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return (float)(m_rng >> 8) * (1.0f / 16777216.0f);
}

double SplashFx::litresInAir() const {
    double s = 0.0;
    for (const WaterParcel& p : m_parcels) s += p.litres;
    return s;
}

void SplashFx::throwHit(const WaterHit& h, float dt, const Vec3& eye) {
    if (h.litres <= 0.0f) return;
    const float dist = length(h.pos - eye);
    if (dist > settings.farthest) return;

    // More water is more parcels up to a point and heavier ones past it. Far
    // away a few stand for the lot.
    float want = (h.kind == WaterHitKind::Tyre ? 5.0f : 12.0f) + 26.0f * std::sqrt(h.litres / 0.15f);
    want *= lerpf(1.0f, 0.25f, saturate((dist - 12.0f) / 45.0f));
    const int room = settings.maxParcels - (int)m_parcels.size();
    const int n = std::min(std::min((int)want, settings.maxPerHit), room);
    if (n <= 0) return;

    const float speed = length(h.vel);
    Vec3 flat(h.vel.x, 0.0f, h.vel.z);
    const float along = length(flat);
    const Vec3 dir = along > 0.05f ? flat * (1.0f / along) : Vec3(0, 0, 1);
    const Vec3 side(dir.z, 0.0f, -dir.x);
    const size_t first = m_parcels.size();
    float weights = 0.0f;

    for (int i = 0; i < n; ++i) {
        WaterParcel p;
        p.rnd = rnd();
        const float u = rnd(), sgn = (i & 1) ? 1.0f : -1.0f;
        float weight = 1.0f;
        if (h.kind == WaterHitKind::Tyre) {
            // It went on rolling during the frame: spread the start over its way,
            // or a fast wheel leaves a row of separate tufts.
            p.pos = h.pos - flat * (rnd() * dt) + side * (sgn * h.width * 0.5f);
            const float s = std::min(speed, 32.0f);
            if (u < 0.66f) {
                // The fan: squeezed out from under the tread, low and wide.
                const float e = rnd();
                const float out = s * lerpf(0.20f, 0.52f, e);
                p.vel = side * (sgn * out) + dir * (s * range(0.10f, 0.42f));
                p.vel.y = out * range(0.22f, 0.62f) + 0.35f;
                p.size = range(0.030f, 0.075f);
                p.drag = dropDrag(range(0.0012f, 0.0035f));
                p.grow = 0.16f + 0.020f * s;
                weight = 1.3f;
            } else if (u < 0.88f) {
                // The plume: carried up by the tread and let go behind.
                p.pos -= dir * range(0.10f, 0.35f);
                p.pos.y += range(0.02f, 0.22f);
                p.vel = dir * (s * range(0.20f, 0.60f)) + side * range(-0.5f, 0.5f);
                p.vel.y = s * range(0.05f, 0.20f) + 0.4f;
                p.size = range(0.025f, 0.060f);
                p.drag = dropDrag(range(0.0006f, 0.0018f));
                p.grow = 0.22f;
                weight = 0.6f;
            } else {
                p.mist = true;
                p.vel = dir * (s * range(0.25f, 0.65f)) + side * (sgn * s * range(0.05f, 0.25f));
                p.vel.y = s * range(0.03f, 0.10f) + 0.2f;
                p.size = range(0.07f, 0.16f);
                p.drag = dropDrag(0.00012f);
                p.grow = 0.55f;
                weight = 0.12f;
            }
        } else {
            // A shoe or a body: a crown all round, thrown on in the direction
            // it was moving. A body throws a wider and slower one.
            const bool body = h.kind == WaterHitKind::Body;
            const float s = std::min(speed, 9.0f);
            const float a = TWO_PI * ((float)i + rnd()) / (float)n;
            const Vec3 ray(std::cos(a), 0.0f, std::sin(a));
            const float rim = h.width * 0.5f * range(0.6f, 1.0f);
            p.pos = h.pos + ray * rim;
            const float out = s * (body ? range(0.18f, 0.42f) : range(0.14f, 0.40f)) + 0.25f;
            p.vel = ray * out + flat * range(0.05f, 0.35f);
            p.vel.y = s * (u * u * (body ? 0.42f : 0.40f) + 0.12f) + 0.40f;
            p.size = body ? range(0.030f, 0.080f) : range(0.020f, 0.046f);
            p.drag = dropDrag(range(0.0012f, 0.0030f));
            p.grow = body ? 0.18f : 0.13f;
            if (h.kind == WaterHitKind::Drip) { p.vel = p.vel * 0.45f; p.size *= 0.4f; }
        }
        p.pos.y += 0.015f;
        // Out of its own way: long enough to fall from the top of its arc.
        p.life = p.mist ? range(0.45f, 1.0f)
                        : 2.2f * p.vel.y / kG + 0.35f;
        p.litres = weight * range(0.6f, 1.4f);
        weights += p.litres;
        m_parcels.push_back(p);
    }
    // The shares are made to add up to the litres of the hit, whatever was drawn.
    const float k = h.litres / weights;
    for (size_t i = first; i < m_parcels.size(); ++i) {
        WaterParcel& p = m_parcels[i];
        p.litres *= k;
        // A film's size goes with the root of its volume, within what looks like water.
        const float share = p.litres * (float)n / 0.15f;
        p.size *= clampf(std::pow(std::max(share, 1.0e-4f), 0.25f), 0.45f, 1.7f);
    }
    m_thrown += h.litres;
}

void SplashFx::update(float dt, const std::vector<WaterHit>& hits, const Vec3& eye) {
    m_landings.clear();
    dt = clampf(dt, 0.0f, 0.1f);
    if (dt <= 0.0f) return;

    for (size_t i = 0; i < m_parcels.size(); ) {
        WaterParcel& p = m_parcels[i];
        const Vec3 air = m_wind ? m_wind(m_windUser, p.pos) : Vec3();
        // The same law the rain falls by: gravity, and drag that grows with the
        // square of the speed through the air, taken implicitly.
        const float rate = p.drag * length(air - p.vel);
        const float inv = 1.0f / (1.0f + rate * dt);
        const Vec3 before = p.vel;
        p.vel = (p.vel + Vec3(0.0f, -kG * dt, 0.0f) + air * (rate * dt)) * inv;
        p.pos += (before + p.vel) * (0.5f * dt);
        p.age += dt;

        const float g = m_ground ? m_ground(m_groundUser, p.pos.x, p.pos.z) : 0.0f;
        const bool down = p.pos.y <= g && p.vel.y < 0.0f;
        if (down || p.age >= p.life) {
            if (down && !p.mist && (int)m_landings.size() < settings.maxLandings) {
                SplashLanding l;
                l.pos = Vec3(p.pos.x, g + 0.005f, p.pos.z);
                l.litres = p.litres; l.speed = length(p.vel);
                m_landings.push_back(l);
            }
            m_landed += p.litres;
            p = m_parcels.back();
            m_parcels.pop_back();
            continue;
        }
        ++i;
    }

    for (const WaterHit& h : hits) throwHit(h, dt, eye);
}

void SplashFx::buildVerts(std::vector<ParticleVertex>& out, const Vec3& eye) const {
    out.clear();
    out.reserve(m_parcels.size());
    for (const WaterParcel& p : m_parcels) {
        const float t = saturate(p.age / p.life);
        const float near01 = saturate((length(p.pos - eye) - 0.25f) / 0.6f);
        ParticleVertex v;
        v.pos  = p.pos;
        v.vel  = p.mist ? Vec3() : p.vel * 0.022f;      // the shutter
        v.size = p.size + p.grow * p.age;
        // The same water over a larger face is thinner.
        const float thin = p.size / v.size;
        v.alpha = near01 * (p.mist ? 0.22f * (1.0f - t) * std::min(1.0f, p.age / 0.08f)
                                   : (0.35f + 0.65f * thin) * saturate((1.0f - t) / 0.25f));
        v.kind = p.mist ? 10.0f : 9.0f;
        v.rnd  = std::floor(t * 15.0f) + p.rnd * 0.99f;
        if (v.alpha > 0.004f) out.push_back(v);
    }
}

void SplashFx::render(Renderer& r, const Vec3& eye) const {
    if (m_parcels.empty()) return;
    buildVerts(m_scratch, eye);
    r.drawParticles(m_scratch);
}

} // namespace pm
