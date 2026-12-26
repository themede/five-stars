// See NySeasonsRender.h.
#include "NySeasonsRender.h"
#include "CityTrees.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {

NySeasonsRender::~NySeasonsRender() { release(); }

void NySeasonsRender::drop(Up& u) {
    for (GpuMesh& m : u.mesh) m.release();
    if (u.leafVb) u.leafVb->release();
    if (u.leafIb) u.leafIb->release();
    u.leafVb = u.leafIb = nullptr;
    u.leafCount = 0;
}
void NySeasonsRender::release() {
    for (Up& u : m_up) drop(u);
    m_up.clear();
    m_seen.clear();
}

bool NySeasonsRender::send(Renderer& gfx, Up& u, const SeasonPatch& p) {
    drop(u);
    bool good = true;
    auto up = [&](int slot, const SimpleMeshData& m) {
        if (m.idx.empty()) return;
        u.mesh[slot] = gfx.createSimpleMesh(m.verts, m.idx);
        good = good && u.mesh[slot].vb && u.mesh[slot].ib;
    };
    for (int i = 0; i < (int)NySkin::Count; ++i) up(i, p.part.skin[i]);
    up(kPaint, p.part.paint);
    up(kGlass, p.part.glass);
    up(kGlow, p.part.glow);
    if (const NyLeaves& l = p.part.leaves; !l.idx.empty()) {
        u.leafVb = gfx.device()->createBuffer(l.verts.size() * sizeof(FallenVert), gpu::BufVertex, l.verts.data());
        u.leafIb = gfx.device()->createBuffer(l.idx.size() * sizeof(uint32_t), gpu::BufIndex, l.idx.data());
        good = good && u.leafVb && u.leafIb;
        u.leafCount = u.leafVb && u.leafIb ? (uint32_t)l.idx.size() : 0;
    }
    u.id = p.id; u.version = p.version;
    u.lo = p.lo; u.hi = p.hi;
    u.range = p.range; u.layer = p.layer;
    u.tris = p.part.tris();
    return good;
}

void NySeasonsRender::update(Renderer& gfx, const NySeasons& seasons, bool wait, const std::vector<const SeasonPatch*>* more) {
    for (Up& u : m_up) u.kept = false;
    int sent = 0;
    auto one = [&](const SeasonPatch& p) {
        auto it = std::find_if(m_up.begin(), m_up.end(), [&](const Up& u) { return u.id == p.id; });
        if (it == m_up.end()) {
            if (sent >= 2 && !wait) return;                      // it comes with the next frame
            m_up.emplace_back();
            it = m_up.end() - 1;
        }
        // The old triangles stay until there is room in a frame for the new ones.
        if (it->version != p.version && (sent < 2 || wait)) { send(gfx, *it, p); ++sent; }
        it->kept = true;
        it->drop = p.drop;
        if (p.moves) { it->moves = true; it->at = p.at; it->lo = p.lo; it->hi = p.hi; }
    };
    seasons.each(one);
    if (more) for (const SeasonPatch* p : *more) one(*p);
    for (size_t i = 0; i < m_up.size();) {
        if (m_up[i].kept) { ++i; continue; }
        drop(m_up[i]);
        m_up[i] = m_up.back();
        m_up.pop_back();
    }
    m_seen.clear();                                              // it points into m_up
    m_stats.patches = (int)m_up.size();
}

void NySeasonsRender::draw(Renderer& gfx, bool depthOnly, const Vec3& eye, float lampDim) {
    if (m_up.empty()) return;
    const bool    shadow = depthOnly && !gfx.inDepthPrepass();
    const Frustum view(gfx.passViewProj());
    m_seen.clear();
    for (const Up& u : m_up) {
        const float dx = std::max(std::max(u.lo.x - eye.x, eye.x - u.hi.x), 0.0f), dz = std::max(std::max(u.lo.z - eye.z, eye.z - u.hi.z), 0.0f),
                    away = std::sqrt(dx * dx + dz * dz);
        if (away > u.range) continue;
        // What lies flat throws no shadow worth its cost, and small things none from far off.
        if (shadow &&
            (u.layer == SeasonLayer::Ridge || u.layer == SeasonLayer::Cap || u.layer == SeasonLayer::Fallen || u.layer == SeasonLayer::Frost))
            continue;
        if (shadow && away > (u.layer == SeasonLayer::Tall ? 120.0f : 45.0f)) continue;
        if (view.sees(u.lo - Vec3(0, u.drop, 0), u.hi)) m_seen.push_back(&u);
    }
    int    draws = 0;
    size_t tris = 0;
    auto each = [&](int slot) {
        for (const Up* u : m_seen) {
            const GpuMesh& m = u->mesh[slot];
            if (!m.vb) continue;
            Mat4 at = u->moves ? u->at : Mat4::identity();
            at.m[3][1] -= u->drop;
            gfx.drawStatic(m, at, Vec3(1), depthOnly);
            tris += m.indexCount / 3;
            ++draws;
        }
    };
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        if (!depthOnly) {
            gfx.setMaterial(nyMaterial((NySkin)s));
            gfx.setSurface(m_tiles.skin[s]);
        }
        each(s);
    }
    if (!shadow) {
        auto stuff = [&](float roughness, float emissive) {
            if (depthOnly) return;
            Material m;
            m.roughness = roughness;
            m.emissive = emissive;
            gfx.setMaterial(m);
            gfx.setSurface(nullptr);
        };
        gfx.setDecal(true);
        stuff(.14f, 0.0f);
        each(kGlass);
        stuff(.62f, 0.0f);
        each(kPaint);
        gfx.setDecal(false);
        // Bulbs burn by day as well, faintly: a string of dead ones looks like a string of dirt.
        stuff(.35f, .35f + 22.0f * lampDim);
        each(kGlow);
    }
    // A leaf on the ground throws no shadow that would be missed, and no ray looks for one.
    if (m_trees && (gfx.pass() == RenderPass::Prepass || gfx.pass() == RenderPass::Scene)) {
        std::vector<CityTrees::Lying> some;
        for (int l = 0; l < kSeasonLayers; ++l) {
            some.clear();
            for (const Up* u : m_seen)
                if (u->leafCount && (int)u->layer == l) { some.push_back({ u->leafVb, u->leafIb, u->leafCount }); tris += u->leafCount / 3; ++draws; }
            const float far_ = seasonRange((SeasonLayer)l);
            m_trees->drawLying(gfx, some, far_ * .70f, far_ * .97f);
        }
    }
    if (!depthOnly) { m_stats.drawn = (int)m_seen.size(); m_stats.draws = draws; m_stats.tris = tris; }
}

} // namespace pm
