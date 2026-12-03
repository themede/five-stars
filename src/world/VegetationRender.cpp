// =============================================================================
//  VegetationRender.cpp - the plant meshes and the draws.
//
//  Separate from Vegetation.cpp so a headless test can grow a field, hang it
//  on the wind and measure the lean without linking D3D. The meshes are unit
//  height; the instance scale is the plant.
// =============================================================================
#include "Vegetation.h"
#include "../render/Renderer.h"
#include "../render/MeshBuilder.h"

namespace pm {

struct Vegetation::Draw {
    GpuMesh foliage[(int)PlantKind::Count];
    GpuMesh canopy[(int)PlantKind::Count];
    GpuMesh woody[(int)PlantKind::Count];
};

namespace {

void appendBox(SimpleMeshData& dst, const Vec3& center, const Vec3& half, const Vec3& color) {
    SimpleMeshData box;
    MeshBuilder::buildBox(half, color, box);
    const uint32_t base = (uint32_t)dst.verts.size();
    dst.verts.reserve(dst.verts.size() + box.verts.size());
    for (SimpleVertex v : box.verts) {
        v.pos += center;
        dst.verts.push_back(v);
    }
    dst.idx.reserve(dst.idx.size() + box.idx.size());
    for (uint32_t i : box.idx) dst.idx.push_back(base + i);
}

void appendCard(SimpleMeshData& dst, const Vec3& center, float w, float h,
                const Vec3& color, float yaw, float pitch) {
    SimpleMeshData box;
    MeshBuilder::buildBox(Vec3(w, h, 0.012f), color, box);
    const Quat q = Quat::rotY(yaw) * Quat::rotX(pitch);
    const uint32_t base = (uint32_t)dst.verts.size();
    dst.verts.reserve(dst.verts.size() + box.verts.size());
    for (SimpleVertex v : box.verts) {
        v.pos = rotate(q, v.pos) + center;
        v.nrm = rotate(q, v.nrm);
        const Vec3 t(v.tan[0] / 127.0f, v.tan[1] / 127.0f, v.tan[2] / 127.0f);
        const Vec3 tw = rotate(q, t);
        v.tan[0] = (int8_t)clampf(tw.x * 127.0f, -127.0f, 127.0f);
        v.tan[1] = (int8_t)clampf(tw.y * 127.0f, -127.0f, 127.0f);
        v.tan[2] = (int8_t)clampf(tw.z * 127.0f, -127.0f, 127.0f);
        dst.verts.push_back(v);
    }
    dst.idx.reserve(dst.idx.size() + box.idx.size());
    for (uint32_t i : box.idx) dst.idx.push_back(base + i);
}

// Four cards, irregular yaw, a little pitch. Three axis-aligned planes is a
// plus; even spacing with a tilt is a crown the silhouette does not give away.
void appendStar(SimpleMeshData& dst, const Vec3& center, float w, float h, const Vec3& color) {
    appendCard(dst, center, w,          h,          color,                              0.00f * PI,  0.08f);
    appendCard(dst, center, w * 0.88f,  h * 0.92f,  color * Vec3(0.92f, 0.96f, 0.90f),  0.28f * PI, -0.11f);
    appendCard(dst, center, w * 0.80f,  h * 0.86f,  color * Vec3(0.86f, 0.93f, 0.82f),  0.54f * PI,  0.07f);
    appendCard(dst, center, w * 0.74f,  h * 0.80f,  color * Vec3(0.80f, 0.90f, 0.76f),  0.79f * PI, -0.06f);
}

void buildCanopyMesh(PlantKind k, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    switch (k) {
    case PlantKind::Hedge:
        appendBox(out, Vec3(0.00f, 0.50f, 0.00f), Vec3(0.42f, 0.46f, 0.42f), Vec3(0.70f, 0.78f, 0.58f));
        appendBox(out, Vec3(0.16f, 0.62f, 0.08f), Vec3(0.22f, 0.28f, 0.22f), Vec3(0.64f, 0.74f, 0.52f));
        appendBox(out, Vec3(-0.14f, 0.40f, -0.10f), Vec3(0.20f, 0.24f, 0.20f), Vec3(0.60f, 0.70f, 0.48f));
        break;
    case PlantKind::Sapling:
        appendBox(out, Vec3( 0.00f, 0.78f,  0.00f), Vec3(0.38f, 0.24f, 0.38f), Vec3(0.62f, 0.72f, 0.48f));
        appendBox(out, Vec3( 0.14f, 0.96f, -0.08f), Vec3(0.22f, 0.18f, 0.22f), Vec3(0.58f, 0.70f, 0.44f));
        appendBox(out, Vec3(-0.14f, 0.66f,  0.12f), Vec3(0.20f, 0.16f, 0.20f), Vec3(0.54f, 0.66f, 0.40f));
        appendBox(out, Vec3( 0.02f, 0.88f,  0.14f), Vec3(0.16f, 0.14f, 0.16f), Vec3(0.56f, 0.68f, 0.42f));
        break;
    default:
        break;
    }
}

void buildFoliageMesh(PlantKind k, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    switch (k) {
    case PlantKind::Grass:
        appendBox(out, Vec3(0, 0.50f, 0), Vec3(0.045f, 0.50f, 0.012f), Vec3(1, 1, 1));
        appendBox(out, Vec3(0, 0.48f, 0), Vec3(0.012f, 0.48f, 0.045f), Vec3(0.92f, 0.95f, 0.88f));
        break;
    case PlantKind::Reed:
        appendBox(out, Vec3(0, 0.50f, 0), Vec3(0.018f, 0.50f, 0.018f), Vec3(1, 1, 1));
        appendBox(out, Vec3(0, 0.96f, 0.02f), Vec3(0.04f, 0.05f, 0.012f), Vec3(0.85f, 0.80f, 0.45f));
        break;
    case PlantKind::Hedge:
        appendStar(out, Vec3( 0.00f, 0.52f,  0.00f), 0.44f, 0.50f, Vec3(1, 1, 1));
        appendStar(out, Vec3( 0.20f, 0.70f,  0.06f), 0.30f, 0.30f, Vec3(0.88f, 0.96f, 0.82f));
        appendStar(out, Vec3(-0.18f, 0.62f, -0.08f), 0.26f, 0.26f, Vec3(0.80f, 0.92f, 0.72f));
        appendStar(out, Vec3( 0.04f, 0.38f,  0.16f), 0.22f, 0.22f, Vec3(0.84f, 0.94f, 0.76f));
        break;
    case PlantKind::Sapling:
        appendStar(out, Vec3( 0.00f, 0.70f,  0.00f), 0.32f, 0.22f, Vec3(1, 1, 1));
        appendStar(out, Vec3( 0.24f, 0.86f, -0.12f), 0.24f, 0.17f, Vec3(0.92f, 0.98f, 0.86f));
        appendStar(out, Vec3(-0.22f, 0.82f,  0.16f), 0.22f, 0.16f, Vec3(0.84f, 0.94f, 0.78f));
        appendStar(out, Vec3( 0.08f, 1.02f,  0.04f), 0.20f, 0.15f, Vec3(0.90f, 0.96f, 0.82f));
        appendStar(out, Vec3(-0.10f, 0.72f, -0.24f), 0.20f, 0.14f, Vec3(0.78f, 0.90f, 0.70f));
        appendStar(out, Vec3( 0.16f, 0.76f,  0.20f), 0.18f, 0.13f, Vec3(0.86f, 0.93f, 0.76f));
        appendStar(out, Vec3(-0.04f, 0.90f, -0.06f), 0.16f, 0.12f, Vec3(0.82f, 0.92f, 0.74f));
        appendStar(out, Vec3( 0.12f, 0.58f, -0.08f), 0.15f, 0.11f, Vec3(0.74f, 0.88f, 0.68f));
        break;
    default:
        break;
    }
}

void buildWoodyMesh(PlantKind k, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    if (k != PlantKind::Sapling) return;
    appendBox(out, Vec3(0, 0.24f, 0), Vec3(0.070f, 0.24f, 0.070f), Vec3(0.46f, 0.32f, 0.20f));
    appendBox(out, Vec3(0, 0.50f, 0), Vec3(0.048f, 0.10f, 0.048f), Vec3(0.42f, 0.30f, 0.18f));
}

} // namespace

Vegetation::~Vegetation() {
    releaseMeshes();
    delete m_draw;
    m_draw = nullptr;
}

bool Vegetation::createMeshes(Renderer& r) {
    if (!m_draw) m_draw = new Draw();
    for (int i = 0; i < (int)PlantKind::Count; ++i) {
        m_draw->foliage[i].release();
        m_draw->canopy[i].release();
        m_draw->woody[i].release();
    }
    for (int i = 0; i < (int)PlantKind::Count; ++i) {
        SimpleMeshData d;
        buildFoliageMesh((PlantKind)i, d);
        if (!d.idx.empty())
            m_draw->foliage[i] = r.createSimpleMesh(d.verts, d.idx);
        buildCanopyMesh((PlantKind)i, d);
        if (!d.idx.empty())
            m_draw->canopy[i] = r.createSimpleMesh(d.verts, d.idx);
        buildWoodyMesh((PlantKind)i, d);
        if (!d.idx.empty())
            m_draw->woody[i] = r.createSimpleMesh(d.verts, d.idx);
    }
    return m_draw->foliage[0].indexCount > 0;
}

void Vegetation::releaseMeshes() {
    if (!m_draw) return;
    for (int i = 0; i < (int)PlantKind::Count; ++i) {
        m_draw->foliage[i].release();
        m_draw->canopy[i].release();
        m_draw->woody[i].release();
    }
}

void Vegetation::draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const {
    if (!m_draw) return;
    const float range2 = settings.drawRange * settings.drawRange;

    auto worldOf = [](const Plant& p) {
        return matScale(Vec3(p.radius * 2.0f, p.height, p.radius * 2.0f)) *
               matFromQuatPos(p.sway.lean() * Quat::rotY(p.yaw), p.base);
    };

    if (!shadowPass) {
        Material bark;
        bark.roughness = 0.90f;
        bark.detail = Detail::Leather;
        bark.detailStrength = 0.45f;
        r.setMaterial(bark);
        r.setSurface(m_barkSurf);
    }
    for (const Plant& p : m_plants) {
        const GpuMesh& wood = m_draw->woody[(int)p.kind];
        if (!wood.indexCount) continue;
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        if (dx * dx + dz * dz > range2) continue;
        r.drawStatic(wood, worldOf(p), Vec3(1, 1, 1), shadowPass);
    }

    if (!shadowPass) {
        Material leaf;
        leaf.roughness = 0.88f;
        leaf.detail = Detail::Ground;
        leaf.detailStrength = 0.55f;
        r.setMaterial(leaf);
        r.setSurface(nullptr);
    }
    for (const Plant& p : m_plants) {
        if (p.kind != PlantKind::Grass && p.kind != PlantKind::Reed) continue;
        const GpuMesh& mesh = m_draw->foliage[(int)p.kind];
        if (!mesh.indexCount) continue;
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        if (dx * dx + dz * dz > range2) continue;
        r.drawStatic(mesh, worldOf(p), p.color, shadowPass);
    }
    // Volume first, no leaf scan: from across the park a crown has to be a
    // lump. The photographed cards go on after, and only close enough that
    // a leaf is bigger than a pixel - further out they are a Minecraft plus.
    for (const Plant& p : m_plants) {
        if (p.kind != PlantKind::Hedge && p.kind != PlantKind::Sapling) continue;
        const GpuMesh& mesh = m_draw->canopy[(int)p.kind];
        if (!mesh.indexCount) continue;
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        if (dx * dx + dz * dz > range2) continue;
        r.drawStatic(mesh, worldOf(p), p.color, shadowPass);
    }
    const float cardRange2 = 22.0f * 22.0f;
    if (!shadowPass) r.setSurface(m_leafSurf);
    for (const Plant& p : m_plants) {
        if (p.kind != PlantKind::Hedge && p.kind != PlantKind::Sapling) continue;
        const GpuMesh& mesh = m_draw->foliage[(int)p.kind];
        if (!mesh.indexCount) continue;
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        if (dx * dx + dz * dz > cardRange2) continue;
        r.drawStatic(mesh, worldOf(p), p.color, shadowPass);
    }
    if (!shadowPass) r.setSurface(nullptr);
}

void Vegetation::debugDraw(Renderer& r) const {
    for (const Plant& p : m_plants) {
        const Vec3 tip = p.sway.tip(p.base, p.height);
        const Vec3 col = (p.kind == PlantKind::Reed) ? Vec3(0.55f, 0.75f, 0.35f)
                       : (p.kind == PlantKind::Hedge) ? Vec3(0.25f, 0.55f, 0.22f)
                       : (p.kind == PlantKind::Sapling) ? Vec3(0.40f, 0.62f, 0.28f)
                       : Vec3(0.45f, 0.70f, 0.30f);
        r.line(p.base, tip, col, 0.85f);
    }
}

} // namespace pm
