#include "Deform.h"
#include <cmath>

namespace pm {

// A smooth bump with zero value AND zero slope at the rim, so dents blend into
// undamaged metal without a visible ring. (1 - t^2)^2 is the cheapest thing
// that does both.
static inline float falloff(float t) {
    if (t >= 1.0f) return 0.0f;
    const float u = 1.0f - t * t;
    return u * u;
}

float crumpleNoise(const Vec3& p) {
    // Three decorrelated dot products through a fract-sin hash. Not good noise;
    // it only has to break symmetry, and being pure it survives a rebuild.
    const float a = std::sin(p.x * 37.19f + p.y * 11.73f + p.z * 63.31f) * 43758.5453f;
    const float b = std::sin(p.x * 91.07f + p.y * 57.41f + p.z * 19.83f) * 22578.1459f;
    const float f = (a - std::floor(a)) * 0.6f + (b - std::floor(b)) * 0.4f;
    return f * 2.0f - 1.0f;
}

void DentField::clear() {
    m_count = 0;
    m_total = 0.0f;
    ++m_version;
}

float DentField::worst() const {
    float w = 0.0f;
    for (int i = 0; i < m_count; ++i) w = std::max(w, m_dents[i].depth);
    return w;
}

// A new hit close to an old one, pushing roughly the same way, is the same
// fold being driven deeper - not a second crater on top of the first.
int DentField::findMergeable(const Vec3& p, const Vec3& dir, float radius) const {
    int best = -1;
    float bestD = 1.0e9f;
    for (int i = 0; i < m_count; ++i) {
        const float d = length(m_dents[i].center - p);
        if (d > 0.55f * std::min(radius, m_dents[i].radius)) continue;
        if (dot(m_dents[i].dir, dir) < 0.45f) continue;
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

int DentField::shallowest() const {
    int idx = 0;
    for (int i = 1; i < m_count; ++i)
        if (m_dents[i].depth < m_dents[idx].depth) idx = i;
    return idx;
}

float DentField::add(const Vec3& localPoint, const Vec3& localDir, float energy,
                     float radius, float maxDepth) {
    if (energy <= kElasticEnergy || maxDepth <= 0.0f) return 0.0f;
    radius = clampf(radius, 0.06f, 2.0f);
    const Vec3 dir = normalizeSafe(localDir, Vec3(0, -1, 0));

    // How deep this much energy gets into a panel of this size. The exponential
    // is the important part: the first joules fold the metal easily and the
    // last ones barely move it, because by then the crumple zone is packed
    // solid. A linear law would have a 100 km/h hit passing clean through.
    const float area  = PI * radius * radius;
    const float plastic = energy - kElasticEnergy;
    const float want  = maxDepth * (1.0f - std::exp(-plastic / (kCrushEnergy * area)));

    int i = findMergeable(localPoint, dir, radius);
    if (i < 0) {
        if (m_count < kMaxDents) {
            i = m_count++;
            m_dents[i] = Dent();
        } else {
            // Out of slots: the shallowest crease is the one nobody will miss.
            i = shallowest();
            m_total -= m_dents[i].depth;
            m_dents[i] = Dent();
        }
        m_dents[i].center = localPoint;
        m_dents[i].dir = dir;
        m_dents[i].radius = radius;
    }

    Dent& d = m_dents[i];
    const float before = d.depth;

    // Deepening an existing fold: what is already there has been paid for, so
    // only the extra travel costs energy. Two 20 km/h hits on the same wing are
    // not one 40 km/h hit.
    const float after = std::min(std::max(before, want), maxDepth);
    const float travel = after - before;

    // The crater also spreads and swings toward the new push, so a wing worked
    // over from several angles ends up folded rather than pockmarked.
    d.radius = lerpf(d.radius, std::max(d.radius, radius), 0.5f);
    d.dir = normalizeSafe(lerp(d.dir, dir, 0.35f * saturate(travel / maxDepth)), d.dir);
    d.center = lerp(d.center, localPoint, 0.30f * saturate(travel / maxDepth));
    d.depth = after;

    m_total += travel;
    ++m_version;

    // What the fold swallowed. The rest of the energy stayed in the car and is
    // the caller's to deal with.
    const float absorbed = kCrushEnergy * area * travel;
    return std::min(absorbed, energy);
}

Vec3 DentField::displace(const Vec3& localPos) const {
    if (m_count == 0) return Vec3();
    Vec3 sum;
    float deepest = 0.0f;
    for (int i = 0; i < m_count; ++i) {
        const Dent& d = m_dents[i];
        const float t = length(localPos - d.center) / std::max(d.radius, 1.0e-3f);
        const float w = falloff(t);
        if (w <= 0.0f) continue;
        // A quarter of the travel is wrinkle rather than fold: sheet steel
        // buckles into creases, it does not press like clay.
        const float wrinkle = 1.0f + 0.22f * crumpleNoise(localPos * 9.0f + d.center);
        sum += d.dir * (d.depth * w * wrinkle);
        deepest = std::max(deepest, d.depth);
    }
    // Overlapping dents must not add up to more travel than the deepest of them
    // could manage on its own, or a corner hit twice folds through the car.
    return clampLength(sum, deepest * 1.35f);
}

float DentField::depthAt(const Vec3& localPos) const {
    float worstHere = 0.0f;
    for (int i = 0; i < m_count; ++i) {
        const Dent& d = m_dents[i];
        const float t = length(localPos - d.center) / std::max(d.radius, 1.0e-3f);
        worstHere = std::max(worstHere, d.depth * falloff(t));
    }
    return worstHere;
}

} // namespace pm
