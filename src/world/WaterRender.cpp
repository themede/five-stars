// =============================================================================
//  WaterRender.cpp - everything in the water engine that touches the renderer:
//  the surface grid, the constants the shaders read, and the spray particles.
//
//  It is a separate file from Water.cpp so that the simulation can be built and
//  tested against nothing but Math.h - see tests/water_swim.cpp.
// =============================================================================
#include "Water.h"
#include "../render/MeshBuilder.h"
#include <cmath>

namespace pm {

// ---------------------------------------------------------------- meshes ----
bool Water::createMeshes(Renderer& r) {
    releaseMeshes();
    SimpleMeshData grid;
    // 181 x 181 vertices: 55 cm at the swimmer's face, growing to tens of metres
    // at the horizon, and about 230 m of sea in every direction.
    MeshBuilder::buildWaterGrid(m_gridStep, 90, settings.gridGrowth, grid);
    m_grid = r.createSimpleMesh(grid.verts, grid.idx);
    return m_grid.vb != nullptr;
}

void Water::releaseMeshes() {
    m_grid.release();
}

// ------------------------------------------------------------- constants ----
WaterConstants Water::constants() const {
    WaterConstants c;
    c.params[0] = settings.level;
    c.params[1] = m_time;
    c.params[2] = m_camSub;
    c.params[3] = (float)m_waveCount;

    c.params2[0] = settings.gravity;
    c.params2[1] = settings.breakRatio;
    c.params2[2] = swashRunUp();
    c.params2[3] = settings.rainRipple;

    for (int i = 0; i < 3; ++i) { c.tint[i] = settings.tint[i]; c.absorb[i] = settings.absorb[i]; }
    c.tint[3] = 0.055f;                       // surface roughness - all but a mirror

    c.absorb[3] = 1.0f;                       // foam amount

    c.shore[0] = m_shore.normal.x; c.shore[1] = m_shore.normal.z;
    c.shore[2] = m_shore.distance; c.shore[3] = m_shore.maxDepth;
    c.shoreB[0] = m_shore.slopeLen; c.shoreB[1] = m_shore.wobbleAmp;
    c.shoreB[2] = m_shore.wobbleLen; c.shoreB[3] = m_shore.ripple;
    c.shoreC[0] = m_shore.farBank; c.shoreC[1] = m_shore.headland; c.shoreC[2] = m_shore.beachLen;
    for (int i = 0; i < 4; ++i) c.basin[i] = m_shore.basin[i];

    for (int i = 0; i < kMaxWaves; ++i) {
        const bool live = i < m_waveCount;
        const GerstnerWave& w = m_waves[live ? i : 0];
        c.waveA[i][0] = live ? w.dirX : 0.0f;
        c.waveA[i][1] = live ? w.dirZ : 1.0f;
        c.waveA[i][2] = live ? w.amp : 0.0f;
        c.waveA[i][3] = live ? w.k : 1.0f;
        c.waveB[i][0] = live ? w.omega : 1.0f;
        c.waveB[i][1] = live ? w.phase : 0.0f;
        c.waveB[i][2] = live ? w.steep : 0.0f;
        c.waveB[i][3] = 0.0f;
    }
    return c;
}

// ------------------------------------------------------------- particles ----
void Water::buildParticleVerts(std::vector<ParticleVertex>& out) const {
    out.clear();
    out.reserve(m_parts.size());
    for (const WaterParticle& p : m_parts) {
        const float t = saturate(p.life / std::max(p.maxLife, 1e-4f));
        ParticleVertex v;
        v.pos = p.pos;
        v.vel = p.vel * 0.02f;               // the particle shader wants a streak
        v.size = p.size;
        v.kind = (float)(int)p.kind;
        v.rnd = p.rnd;

        switch (p.kind) {
        case WKind::Spray:
            // Droplets are thrown, seen, and gone: they fade only at the very end.
            v.alpha = 0.85f * saturate((1.0f - t) * 3.0f);
            break;
        case WKind::Bubble:
            v.alpha = 0.55f * saturate((1.0f - t) * 4.0f) * saturate(t * 8.0f);
            break;
        default:
            // Foam fades slowly and spreads while it does - that is what makes a
            // wake read as something the water is dissolving rather than as a
            // sprite switching off.
            v.alpha = 0.45f * (1.0f - t) * (1.0f - t);
            break;
        }
        out.push_back(v);
    }
}

void Water::renderSurface(Renderer& r, const Vec3& camPos) const {
    if (!m_grid.vb || m_waveCount <= 0) return;
    // The cell at distance d of the grid buildWaterGrid lays: 2 sqrt(step growth d).
    r.drawWater(m_grid, camPos, m_gridStep, 2.0f * std::sqrt(m_gridStep * settings.gridGrowth));
}

void Water::render(Renderer& r) const {
    buildParticleVerts(m_scratch);
    if (!m_scratch.empty()) r.drawParticles(m_scratch);
}

// ------------------------------------------------------------------ debug ----
void Water::debugDraw(Renderer& r) const {
    const Vec3 n = m_shore.normal;
    const Vec3 t(n.z, 0.0f, -n.x);

    // The water line and the contours the waves refract against, so the shape of
    // the basin can be seen without swimming it.
    for (int c = 0; c < 4; ++c) {
        const float wantDepth = (float)c * 1.5f;      // 0, 1.5, 3, 4.5 m
        const Vec3 col = (c == 0) ? Vec3(0.2f, 1.0f, 0.9f) : Vec3(0.15f, 0.45f, 0.75f);
        Vec3 prev;
        bool have = false;
        for (int i = -30; i <= 30; ++i) {
            const float along = (float)i * 2.5f;
            // Walk out from the shore until the bed is deep enough.
            float d = 0.0f;
            for (int s = 0; s < 64; ++s) {
                const Vec3 p = t * along + n * (m_shore.distance + (float)s * 1.5f);
                if (stillDepth(p.x, p.z) >= wantDepth) { d = m_shore.distance + (float)s * 1.5f; break; }
            }
            if (d <= 0.0f) { have = false; continue; }
            const Vec3 p = t * along + n * d;
            const Vec3 q(p.x, heightAt(p.x, p.z) + 0.03f, p.z);
            if (have) r.line(prev, q, col, 0.8f);
            prev = q; have = true;
        }
    }

    // The wave set: one arrow per component, length by amplitude.
    const Vec3 o = t * 0.0f + n * (m_shore.distance + 12.0f);
    const Vec3 base(o.x, settings.level + 1.5f, o.z);
    for (int i = 0; i < m_waveCount; ++i) {
        const GerstnerWave& w = m_waves[i];
        r.line(base, base + Vec3(w.dirX, 0.0f, w.dirZ) * (2.0f + w.amp * 12.0f),
               Vec3(1.0f, 0.85f, 0.25f), 0.9f);
    }
}

} // namespace pm
