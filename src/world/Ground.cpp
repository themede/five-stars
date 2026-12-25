#include "Ground.h"
#include "Water.h"
#include "Roads.h"
#include "Sidewalks.h"
#include <algorithm>

namespace pm {

float Ground::heightAt(float x, float z) const {
    float y = m_water ? m_water->bedHeight(x, z) : 0.0f;
    for (const Tread& t : m_treads)
        if (x >= t.min.x && x <= t.max.x && z >= t.min.z && z <= t.max.z)
            y = std::max(y, t.max.y);
    return y;
}

Vec3 Ground::normalAt(float x, float z) const {
    const float eps = 0.35f;
    return heightFieldNormal(heightAt(x - eps, z), heightAt(x + eps, z),
                             heightAt(x, z - eps), heightAt(x, z + eps), eps);
}

float Ground::heightCb(void* user, float x, float z) {
    return user ? static_cast<const Ground*>(user)->heightAt(x, z) : 0.0f;
}

Surface Ground::surfaceCb(void* user, float x, float z) {
    return user ? static_cast<const Ground*>(user)->surfaceAt(x, z) : Surface::Dirt;
}

bool Ground::onAsphalt(float x, float z) const {
    const Vec3 p(x, 0.0f, z);
    if (m_walk && m_walk->valid()) return m_walk->onRoadway(p);
    if (!m_roads || m_roads->linkCount() <= 0) return false;

    for (int li = 0; li < m_roads->linkCount(); ++li) {
        const RoadLink& L = m_roads->link(li);
        const Vec3 a = m_roads->node(L.a).pos;
        const Vec3 rel = p - a;
        const float along = dot(rel, L.dir);
        if (along < 0.0f || along > L.length) continue;
        if (L.halfWidth() - std::fabs(dot(rel, L.right)) > 0.0f) return true;
    }
    for (int n = 0; n < m_roads->nodeCount(); ++n) {
        const RoadNode& N = m_roads->node(n);
        if (lengthXZ(p - N.pos) < N.radius) return true;
    }
    return false;
}

void Ground::addLawn(float x0, float z0, float x1, float z1) {
    Lawn L;
    L.x0 = std::min(x0, x1);
    L.x1 = std::max(x0, x1);
    L.z0 = std::min(z0, z1);
    L.z1 = std::max(z0, z1);
    m_lawns.push_back(L);
}

bool Ground::onLawn(float x, float z) const {
    for (const Lawn& L : m_lawns) {
        if (x >= L.x0 && x <= L.x1 && z >= L.z0 && z <= L.z1)
            return true;
    }
    return false;
}

void Ground::addPath(float x0, float z0, float x1, float z1) {
    Lawn L;
    L.x0 = std::min(x0, x1);
    L.x1 = std::max(x0, x1);
    L.z0 = std::min(z0, z1);
    L.z1 = std::max(z0, z1);
    m_paths.push_back(L);
}

bool Ground::onPath(float x, float z) const {
    for (const Lawn& L : m_paths) {
        if (x >= L.x0 && x <= L.x1 && z >= L.z0 && z <= L.z1)
            return true;
    }
    return false;
}

bool Ground::onPavement(float x, float z) const {
    if (!m_walk || !m_walk->valid()) return false;
    const Vec3 p(x, 0.0f, z);
    if (m_walk->onRoadway(p)) return false;
    const Vec3 pav = m_walk->nearestPavement(p);
    // The footway is about a metre and a half wide, centred on the kerb
    // line WalkNet derived. Standing on it is stone; standing next to it
    // in the yard is dirt.
    return lengthXZ(pav - p) < 1.15f;
}

GroundSample Ground::sample(float x, float z) const {
    GroundSample out;
    out.height = heightAt(x, z);
    out.normal = normalAt(x, z);

    // Water wins: a road that has been built into the surf is still water,
    // and the tyre has to know before the asphalt test claims it.
    if (m_water) {
        const float depth = m_water->stillDepth(x, z);
        if (depth > 0.04f) {
            out.feel = groundFeel(Surface::Water);
            // Wading: the deeper the column, the less a push-off buys.
            const float drown = saturate((depth - 0.04f) / 0.90f);
            out.feel.traction *= lerpf(1.0f, 0.45f, drown);
            out.feel.sink     += drown * 0.06f;
            out.feel.slip      = std::max(out.feel.slip, lerpf(0.45f, 0.70f, drown));
            out.feel.roll     *= lerpf(1.0f, 1.8f, drown);
            return out;
        }
        // The beach is the strip where the bed has dropped but the still
        // water has not covered it yet. That is sand, wetter the closer it
        // sits to the waterline.
        if (out.height < -0.02f) {
            out.feel = groundFeel(Surface::Sand);
            const float wet = saturate((0.12f + depth) / 0.16f);   // depth is <= 0.04
            out.feel.traction *= lerpf(1.0f, 0.78f, wet);
            out.feel.slip      = std::max(out.feel.slip, lerpf(0.22f, 0.36f, wet));
            out.feel.roll     *= lerpf(1.0f, 1.35f, wet);
            out.feel.sink     += wet * 0.012f;
            return out;
        }
    }

    if (onAsphalt(x, z)) {
        out.feel = groundFeel(Surface::Concrete);
        return out;
    }
    if (onPavement(x, z)) {
        out.feel = groundFeel(Surface::Stone);
        return out;
    }
    if (onPath(x, z)) {
        out.feel = groundFeel(Surface::Stone);
        return out;
    }
    if (onLawn(x, z)) {
        out.feel = groundFeel(Surface::Grass);
        return out;
    }

    out.feel = groundFeel(Surface::Dirt);
    return out;
}

} // namespace pm
