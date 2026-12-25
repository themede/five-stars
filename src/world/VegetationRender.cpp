// =============================================================================
//  VegetationRender.cpp - the plant meshes and the draws.
//
//  Separate from Vegetation.cpp so a headless test can grow a field, hang it
//  on the wind and measure the lean without a renderer. The meshes are unit
//  height; the instance scale is the plant.
// =============================================================================
#include "Vegetation.h"
#include "../render/Renderer.h"
#include "../render/MeshBuilder.h"
#include <initializer_list>

namespace pm {

struct Vegetation::Draw {
    GpuMesh foliage[(int)PlantKind::Count];
    struct Woody {
        GpuMesh wood, leaves;
        void release() { wood.release(); leaves.release(); }
    };
    static constexpr int hedgeVariants = 3;
    static constexpr int treeVariants = treeSpeciesCount * treeShapesPerSpecies;
    Woody tree[treeVariants][3];
    Woody hedge[hedgeVariants][3];
};

namespace {

#include "StreetTrees.inl"

#include "Hedges.inl"

void buildBlades(SimpleMeshData& m, bool reed) {
    ShapeNoise noise{42};
    for (int i = 0; i < (reed ? 4 : 31); ++i) {
        const Vec3 dir = radial(i*2.39996f);
        const Vec3 t(dir.z,0,-dir.x);
        const Vec3 base = dir*(.19f*noise.next());
        const float h = i == 0 ? 1.f : .44f+.48f*noise.next();
        const float w = reed ? .07f : .009f+.012f*noise.next();
        const Vec3 color = (reed ? Vec3(.82f,.91f,.59f) :
            lerp(Vec3(.24f,.49f,.16f),Vec3(.95f,.84f,.32f),noise.next()))*(.72f+.35f*noise.next());
        const float bend = reed ? .14f : .16f+.25f*noise.next();
        const int segments = reed ? 2 : 4;
        // Two faces per curved blade so a reverse view sees its back.
        for (float sign : {-1.f, 1.f}) {
            const uint32_t first = (uint32_t)m.verts.size();
            for (int j = 0; j <= segments; ++j) {
                const float f = float(j)/segments;
                const float width = w*(1.f-.92f*f*f);
                const Vec3 mid = base + Vec3(0,h*f,0) + dir*(bend*f*f);
                const Vec3 n = normalize(dir*h - Vec3(0,2.f*bend*f,0))*sign;
                for (float s : {-1.f,1.f})
                    vertex(m, mid+t*(s*sign*width), n, t*sign, color*(.4f+.8f*f), s*width,h*f);
            }
            for (int j=0; j<segments; ++j)
                connect(m, first+2*j, first+2*j+2, 1);
        }
    }
}

} // namespace

Vegetation::~Vegetation() {
    releaseMeshes();
    delete m_draw;
    m_draw = nullptr;
}

bool Vegetation::createMeshes(Renderer& r) {
    if (!m_draw) m_draw = new Draw();
    releaseMeshes();
    for (int i = 0; i < (int)PlantKind::Count; ++i) {
        SimpleMeshData leaves;
        const PlantKind kind = (PlantKind)i;
        if (kind != PlantKind::Grass && kind != PlantKind::Reed) continue;
        buildBlades(leaves, kind == PlantKind::Reed);
        m_draw->foliage[i] = r.createSimpleMesh(leaves.verts, leaves.idx);
        if (!m_draw->foliage[i].indexCount) {
            releaseMeshes();
            return false;
        }
    }
    auto upload = [&](auto& levels, auto build, int v) {
        int lod = 0;
        for (auto& t : levels) {
            SimpleMeshData wood, leaves;
            build(wood, leaves, v, lod++);
            t.wood = r.createSimpleMesh(wood.verts, wood.idx);
            t.leaves = r.createSimpleMesh(leaves.verts, leaves.idx);
            if (!t.wood.indexCount || !t.leaves.indexCount) return false;
        }
        return true;
    };
    for (int v=0; v<Draw::hedgeVariants; ++v) {
        if (!upload(m_draw->hedge[v], buildHedge, v)) {
            releaseMeshes();
            return false;
        }
    }
    for (int v=0; v<Draw::treeVariants; ++v) {
        if (!upload(m_draw->tree[v], buildTree, v)) {
            releaseMeshes();
            return false;
        }
    }
    return true;
}

void Vegetation::releaseMeshes() {
    if (!m_draw) return;
    for (auto& foliage : m_draw->foliage) foliage.release();
    for (auto& variant : m_draw->tree) for (auto& t : variant) t.release();
    for (auto& variant : m_draw->hedge) for (auto& t : variant) t.release();
}

void Vegetation::draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const {
    if (!m_draw) return;
    const float range2 = settings.drawRange * settings.drawRange;
    const bool shadows = shadowPass && !r.inDepthPrepass();
    auto visible = [&](const Plant& p, float d2) {
        if (d2 > range2) return false;
        if (p.kind != PlantKind::Sapling) return true;
        // Include the tips of bent limbs when testing a shadow cascade.
        const float extent = p.radius*1.78f + .29f*p.height;
        return r.visibleBounds(p.base-Vec3(extent,.24f,extent),
                               p.base+Vec3(extent,1.4f*p.height,extent),shadows);
    };

    auto worldOf = [](const Plant& p) {
        const Quat yaw = Quat::rotY(p.yaw);
        return matScale(Vec3(p.radius * 2.0f, p.height, p.radius * 2.0f)) *
               matFromQuatPos(p.kind == PlantKind::Sapling ? yaw : p.sway.lean() * yaw, p.base);
    };
    auto treePose = [](const Plant& p, bool leaves) -> TreePose {
        if (p.kind != PlantKind::Sapling) return {};
        const Vec3 tilt = p.sway.axis() * p.sway.bend();
        return {tilt.x, tilt.z, p.flutter, float(int(p.species)) * (leaves ? 1.f : -1.f)};
    };

    auto woodyOf = [&](const Plant& p, float distance2) -> const Draw::Woody& {
        if (p.kind == PlantKind::Hedge) {
            const int v = int(std::fabs(p.base.x*7.1f + p.base.z*11.3f)) % Draw::hedgeVariants;
            return m_draw->hedge[v][distance2 < 7*7 ? 0 : distance2 < 22*22 ? 1 : 2];
        }
        const int v = (int(p.species)-1)*treeShapesPerSpecies + p.treeShape;
        return m_draw->tree[v][distance2 < sq(3.2f*p.height) ? 0 :
                               distance2 < sq(7.5f*p.height) ? 1 : 2];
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
        if (p.kind != PlantKind::Sapling && p.kind != PlantKind::Hedge) continue;
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        const float d2 = dx*dx + dz*dz;
        if (!visible(p,d2)) continue;
        r.drawStatic(woodyOf(p,d2).wood, worldOf(p), Vec3(1, 1, 1), shadowPass, 0, treePose(p,false));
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
    // The open crown casts the same fine shadows as its colour geometry.
    if (!shadowPass) r.setSurface(m_bladeSurf);
    for (const Plant& p : m_plants) {
        if (p.kind != PlantKind::Sapling && p.kind != PlantKind::Hedge) continue;
        const float dx = p.base.x-viewPos.x, dz = p.base.z-viewPos.z;
        const float d2 = dx*dx + dz*dz;
        if (!visible(p,d2)) continue;
        const Vec3 tint = p.color * (p.kind==PlantKind::Sapling ? Vec3(2.56f,1.77f,3.54f) :
                          m_bladeSurf ? Vec3(2.22f,1.63f,4.1f) : Vec3(.21f,.29f,.115f));
        r.drawStatic(woodyOf(p,d2).leaves,worldOf(p),tint,shadowPass,0,treePose(p,true));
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
