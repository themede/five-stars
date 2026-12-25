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
#include <vector>

namespace pm {

struct Vegetation::Draw {
    GpuMesh foliage[(int)PlantKind::Count];
    GpuMesh leafy[(int)PlantKind::Count];      // the same crowns, up close
    GpuMesh woody[(int)PlantKind::Count];
};

namespace {

// All four meshes are built once in plant space. Use a local sequence for
// shape and colour so changing the meshes never changes world placement.
struct ShapeNoise {
    uint32_t state;
    float next() {
        state = state * 1664525u + 1013904223u;
        return float(state >> 8) / 16777216.f;
    }
};

Vec3 radial(float angle) { return Vec3(std::sin(angle), 0, std::cos(angle)); }

void vertex(SimpleMeshData& m, Vec3 p, Vec3 n, Vec3 t, Vec3 c, float u, float v) {
    SimpleVertex a;
    a.pos = p;
    a.nrm = n;
    a.col = c;
    a.uv[0] = u;
    a.uv[1] = v;
    a.tan[0] = (int8_t)std::round(127.f * t.x);
    a.tan[1] = (int8_t)std::round(127.f * t.y);
    a.tan[2] = (int8_t)std::round(127.f * t.z);
    a.tan[3] = 127;
    m.verts.push_back(a);
}

// Rings include a second copy of the seam vertex for the bark/leaf UVs.
void connect(SimpleMeshData& m, uint32_t a, uint32_t b, int sides) {
    for (int i = 0; i < sides; ++i, ++a, ++b)
        m.idx.insert(m.idx.end(), {a, a+1, b, a+1, b+1, b});
}

struct Knot { Vec3 center; float radius; };

void limb(SimpleMeshData& m, int sides, std::initializer_list<Knot> path) {
    const Vec3 bark(.36f, .29f, .23f);
    const Knot* k = path.begin();
    const Vec3 along = normalize((path.end()-1)->center - k->center);
    const Vec3 sideways = normalize(cross(along, Vec3(0, 0, 1)));
    const Vec3 front = cross(sideways, along);
    const float circumference = TWO_PI * k->radius;
    float v = 0.f;
    for (; k != path.end(); ++k) {
        const uint32_t ring = (uint32_t)m.verts.size();
        if (k != path.begin()) {
            v += length(k->center - (k-1)->center);
            connect(m, ring - sides - 1, ring, sides);
        }
        for (int i = 0; i <= sides; ++i) {
            const float u = float(i) / sides;
            const Vec3 d = radial(TWO_PI * u);
            const Vec3 n = sideways*d.x + front*d.z;
            const Vec3 t = sideways*d.z - front*d.x;
            const float root = saturate(k->center.y * 9.f);
            vertex(m, k->center + n*k->radius, n, t, bark*(.55f+.45f*root), circumference*u, v);
        }
    }
}

// Irregular closed leaf clusters, with the underside shaded by the rest of
// the crown. Stagger rings and vary each radius to break up the silhouette.
void cluster(SimpleMeshData& m, Vec3 center, Vec3 size, int sides, ShapeNoise& noise) {
    const float twist = noise.next()*TWO_PI;
    const float hue = noise.next();
    const Vec3 color = lerp(Vec3(.43f,.57f,.46f), Vec3(.85f,.83f,.46f), hue);
    const uint32_t pole = (uint32_t)m.verts.size();
    vertex(m, center-Vec3(0,size.y,0), Vec3(0,-1,0), Vec3(1,0,0), color*.35f, 0,-size.y);
    const int rings = sides >= 7 ? 4 : 2;
    for (int j = 0; j < rings; ++j) {
        const float lat = PI*((j+1.f)/(rings+1.f)-.5f);
        const uint32_t ring = (uint32_t)m.verts.size();
        const float circumference = TWO_PI*size.x;
        for (int i = 0; i < sides; ++i) {
            const float u = float(i)/sides;
            const float angle = twist + TWO_PI*(u + .38f*(j % 2)/sides);
            const Vec3 d = radial(angle);
            const float h = lat + .25f*(noise.next()-.5f);
            const Vec3 n = d*std::cos(h) + Vec3(0,std::sin(h),0);
            const float r = .78f + .39f*noise.next();
            const Vec3 p = center + n*size*r;
            const float light = (.66f+.29f*n.y) * (.77f+.42f*noise.next());
            vertex(m, p, n, Vec3(d.z,0,-d.x), color*light,
                   (u-.5f)*circumference, size.y*lat);
        }
        SimpleVertex seam = m.verts[ring];
        seam.uv[0] += circumference;
        m.verts.push_back(seam);
        if (j == 0) {
            for (uint32_t i = ring; i < ring+sides; ++i)
                m.idx.insert(m.idx.end(), {pole, i+1, i});
        } else connect(m, ring-sides-1, ring, sides);
    }
    const uint32_t tip = (uint32_t)m.verts.size();
    vertex(m, center+Vec3(0,size.y,0), Vec3(0,1,0), Vec3(1,0,0), color, 0, size.y);
    for (uint32_t i = tip-sides-1; i < tip-1; ++i)
        m.idx.insert(m.idx.end(), {i, i+1, tip});
}

// Leaf fans break up the outline of the closed volumes. Use the local
// ellipsoid normal for lighting, so the small leaves read as one crown.
void sprays(SimpleMeshData& m, Vec3 center, Vec3 size, ShapeNoise& noise, int count) {
    for (int i=0;i<count;++i) {
        float a=i*2.39996f;
        float y=(i+.5f)*2/count-1;
        Vec3 n=radial(a)*std::sqrt(1-y*y)+Vec3(0,y,0);
        Vec3 root=center+size*n*.78f;
        Vec3 side=radial(a+PI*.5f), rise=cross(n,side);
        const float r=std::min(size.x,size.y);
        for (int k=0;k<4;++k) {
            float phi=1.57f*k+noise.next();
            Vec3 axis=normalize(n+side*std::cos(phi)+rise*std::sin(phi));
            Vec3 tangent=normalize(cross(axis,n));
            Vec3 tip=root+axis*(r*(.53f+.43f*noise.next()));
            Vec3 mid=lerp(root,tip,.54f)+n*(.06f*r);
            Vec3 across=tangent*(.21f*r);
            Vec3 tint=lerp(Vec3(.36f,.54f,.24f),Vec3(.95f,.97f,.50f),noise.next())*(.75f+y*.25f);
            uint32_t j=uint32_t(m.verts.size());
            vertex(m,root,n,tangent,tint*.54f,0,0);
            vertex(m,mid-across,n,tangent,tint,-.21f*r,.38f*r);
            vertex(m,tip,n,tangent,tint*1.17f,0,.8f*r);
            vertex(m,mid+across,n,tangent,tint,.21f*r,.38f*r);
            m.idx.insert(m.idx.end(),{j,j+1,j+2,j,j+2,j+3,j+2,j+1,j,j+3,j+2,j});
        }
    }
}

// One crown is a set of these. The volumes only say where leaves may hang.
struct Lobe { Vec3 center, size; };

// Leaves one by one. Up close a crown is not a surface with a leaf pattern on
// it: it is several thousand small blades with sky between them, each at its
// own angle. `stretch` undoes the instance scale so a leaf keeps its shape.
void foliage(SimpleMeshData& m, const std::vector<Lobe>& lobes, int count, float leaf,
             Vec3 stretch, ShapeNoise& noise) {
    float total = 0;
    for (const Lobe& l : lobes) total += l.size.x*l.size.y + l.size.y*l.size.z + l.size.x*l.size.z;
    Vec3 lo(9,9,9), hi(-9,-9,-9);
    for (const Lobe& l : lobes) {
        lo = Vec3(std::min(lo.x,l.center.x-l.size.x),std::min(lo.y,l.center.y-l.size.y),std::min(lo.z,l.center.z-l.size.z));
        hi = Vec3(std::max(hi.x,l.center.x+l.size.x),std::max(hi.y,l.center.y+l.size.y),std::max(hi.z,l.center.z+l.size.z));
    }
    const Vec3 mid = (lo+hi)*.5f, half = (hi-lo)*.5f;
    const Vec3 shrink(1.f/stretch.x,1.f/stretch.y,1.f/stretch.z);
    auto scaled = [&](const Vec3& v) { return Vec3(v.x*shrink.x,v.y*shrink.y,v.z*shrink.z); };
    for (const Lobe& l : lobes) {
        const float area = l.size.x*l.size.y + l.size.y*l.size.z + l.size.x*l.size.z;
        const int n = int(count*area/total);
        const float hue = noise.next();
        for (int i=0;i<n;++i) {
            const float y = noise.next()*2-1, a = noise.next()*TWO_PI;
            const Vec3 d = radial(a)*std::sqrt(std::max(0.f,1-y*y))+Vec3(0,y,0);
            const float depth = std::pow(noise.next(),.45f);
            const Vec3 root = l.center+Vec3(d.x*l.size.x,d.y*l.size.y,d.z*l.size.z)*(.52f+.56f*depth);
            // Light it as a point of the whole crown, tipped by its own angle.
            Vec3 out((root.x-mid.x)/half.x,(root.y-mid.y)/half.y,(root.z-mid.z)/half.z);
            const float reach = std::min(1.f,length(out));
            out = normalizeSafe(out,Vec3(0,1,0));
            const Vec3 any = normalizeSafe(Vec3(noise.next()-.5f,noise.next()-.5f,noise.next()-.5f),Vec3(1,0,0));
            const Vec3 axis = normalizeSafe(d*.75f+any*1.1f-Vec3(0,.42f,0),d);
            const Vec3 plane = normalizeSafe(cross(axis,normalizeSafe(out+any*.8f,out)),Vec3(1,0,0));
            const Vec3 facing = normalize(cross(plane,axis));
            const Vec3 nrm = normalizeSafe(out*.62f+(dot(facing,out)<0?-facing:facing)*.62f+Vec3(0,.16f,0),out);
            const float s = leaf*(.62f+.70f*noise.next());
            const float old = noise.next();
            Vec3 tint = lerp(Vec3(.70f,.90f,.62f),Vec3(1.12f,1.10f,.66f),.55f*hue+.45f*old);
            if (old>.975f) tint = Vec3(1.55f,1.10f,.38f);
            // Deep in the crown the rest of the crown is in the way.
            const float open = (.30f+.70f*reach*reach)*(.66f+.34f*depth)*(.80f+.20f*out.y);
            tint = tint*open*(.82f+.36f*noise.next());
            const float u = noise.next()*7, v = noise.next()*7;
            const uint32_t j = uint32_t(m.verts.size());
            const Vec3 fold = facing*(s*.09f);
            vertex(m,root,nrm,plane,tint*.72f,u,v);
            vertex(m,root+scaled(axis*(s*.46f)-plane*(s*.30f)+fold),nrm,plane,tint,u,v);
            vertex(m,root+scaled(axis*s),nrm,plane,tint*1.12f,u,v);
            vertex(m,root+scaled(axis*(s*.46f)+plane*(s*.30f)+fold),nrm,plane,tint,u,v);
            m.idx.insert(m.idx.end(),{j,j+1,j+2,j,j+2,j+3,j+2,j+1,j,j+3,j+2,j});
        }
    }
}

// The dark heart of a crown, so that the gaps between leaves look into depth
// and not straight through.
void heart(SimpleMeshData& m, const std::vector<Lobe>& lobes, float share, ShapeNoise& noise) {
    const size_t first = m.verts.size();
    for (const Lobe& l : lobes) cluster(m,l.center,l.size*(l.size.y < .08f ? share*.45f : share),6,noise);
    for (size_t i=first;i<m.verts.size();++i) m.verts[i].col = m.verts[i].col*.36f;
}

std::vector<Lobe> treeLobes() {
    ShapeNoise noise{139};
    const Vec3 fork(-.018f,.36f,.011f), leader(.032f,.56f,.012f);
    std::vector<Lobe> out{{Vec3(.012f,.85f,-.018f),Vec3(.218f,.15f,.223f)}};
    for (int i=0;i<11;++i) {
        const Vec3 dir = radial(i*2.39996f), side(dir.z,0,-dir.x);
        const float hi = i/10.f;
        (void)lerp(fork,leader,hi);
        const Vec3 crown = dir*(.293f-.116f*hi)+Vec3(0,.54f+.26f*hi+.072f*noise.next(),0);
        const Vec3 tip = crown+dir*.082f+side*.108f-Vec3(0,.035f,0);
        out.push_back({crown,Vec3(.185f,.112f,.195f)});
        out.push_back({tip,Vec3(.112f,.070f,.108f)});
        out.push_back({crown+dir*.128f-side*.106f,Vec3(.090f,.060f,.104f)});
    }
    return out;
}

// Branches and crown use the same endpoints. Tapered forks reach into
// the lower foliage and cast shadows through gaps between the lobes.
void buildTree(SimpleMeshData& wood, SimpleMeshData& leaves) {
    ShapeNoise noise{139};
    ShapeNoise sprayNoise{667};
    const Vec3 fork(-.018f,.36f,.011f), leader(.032f,.56f,.012f);
    limb(wood, 10, {{{0,-.015f,0},.083f}, {{.004f,.05f,0},.053f},
                   {{-.010f,.20f,-.009f},.047f}, {fork,.041f},
                   {leader,.026f}, {{.012f,.80f,-.018f},.012f}});
    cluster(leaves, Vec3(.012f,.85f,-.018f), Vec3(.218f,.15f,.223f), 9, noise);
    sprays(leaves,Vec3(.012f,.85f,-.018f),Vec3(.218f,.15f,.223f),sprayNoise,38);
    for (int i = 0; i < 11; ++i) {
        const float a = i*2.39996f;
        const Vec3 dir = radial(a);
        const Vec3 side(dir.z,0,-dir.x);
        const float hi = i / 10.f;
        const Vec3 start = lerp(fork,leader,hi);
        const Vec3 bend = start + dir*.128f + Vec3(0,.077f,0);
        const Vec3 crown = dir*(.293f-.116f*hi) + Vec3(0,.54f+.26f*hi+.072f*noise.next(),0);
        const Vec3 tip = crown + dir*.082f + side*.108f - Vec3(0,.035f,0);
        limb(wood, 6, {{start,.024f}, {bend,.018f}, {crown,.009f}});
        limb(wood, 4, {{bend,.011f}, {tip,.005f}});
        cluster(leaves, crown, Vec3(.195f,.119f,.205f), 8, noise);
        cluster(leaves, tip, Vec3(.118f,.076f,.113f), 6, noise);
        // Offset little sprays on the exposed edges, where the sky shows.
        cluster(leaves, crown + dir*.128f - side*.106f, Vec3(.094f,.064f,.11f), 6, noise);
        sprays(leaves,crown,Vec3(.195f,.119f,.205f),sprayNoise,28);
        sprays(leaves,tip,Vec3(.118f,.076f,.113f),sprayNoise,12);
        sprays(leaves,crown+dir*.128f-side*.106f,Vec3(.094f,.064f,.11f),sprayNoise,10);
    }
}

void buildHedge(SimpleMeshData& m) {
    ShapeNoise noise{388};
    cluster(m, Vec3(0,.47f,0), Vec3(.39f,.475f,.35f), 9, noise);
    for (int i = 0; i < 8; ++i) {
        Vec3 center = radial(TWO_PI*i/8.f)*.24f;
        center.y = .385f + .25f*noise.next();
        cluster(m, center, Vec3(.236f,.345f,.207f), 7, noise);
    }
}

void buildBlades(SimpleMeshData& m, bool reed) {
    ShapeNoise noise{42};
    for (int i = 0; i < (reed ? 4 : 7); ++i) {
        const Vec3 dir = radial(i*2.39996f);
        const Vec3 t(dir.z,0,-dir.x);
        const Vec3 base = dir*(.19f*noise.next());
        const float h = i == 0 ? 1.f : .44f+.48f*noise.next();
        const float w = reed ? .07f : .047f;
        const Vec3 color = Vec3(.82f,.91f,.59f)*(.72f+.35f*noise.next());
        // Two faces per curved blade so a reverse view sees its back.
        for (float sign : {-1.f, 1.f}) {
            const uint32_t first = (uint32_t)m.verts.size();
            for (int j = 0; j <= 2; ++j) {
                const float f = j*.5f;
                const float width = w*(1.f-.92f*f*f);
                const float bend = reed ? .14f : .31f;
                const Vec3 mid = base + Vec3(0,h*f,0) + dir*(bend*f*f);
                const Vec3 n = normalize(dir*h - Vec3(0,2.f*bend*f,0))*sign;
                for (float s : {-1.f,1.f})
                    vertex(m, mid+t*(s*sign*width), n, t*sign, color*(.4f+.8f*f), s*width,h*f);
            }
            connect(m, first, first+2, 1);
            connect(m, first+2, first+4, 1);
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
        SimpleMeshData wood, leaves;
        const PlantKind kind = (PlantKind)i;
        if (kind == PlantKind::Sapling) buildTree(wood, leaves);
        else if (kind == PlantKind::Hedge) buildHedge(leaves);
        else buildBlades(leaves, kind == PlantKind::Reed);
        m_draw->foliage[i] = r.createSimpleMesh(leaves.verts, leaves.idx);
        if (kind == PlantKind::Sapling || kind == PlantKind::Hedge) {
            SimpleMeshData close;
            ShapeNoise noise{911};
            if (kind == PlantKind::Sapling) {
                const std::vector<Lobe> lobes = treeLobes();
                // Only the middle of the crown: a dark lump behind every lobe
                // shows between the leaves for what it is.
                heart(close, {{Vec3(0,.76f,0),Vec3(.25f,.17f,.25f)}}, .80f, noise);
                foliage(close, lobes, 14500, .122f, Vec3(3.24f, 4.75f, 3.24f), noise);
            } else {
                std::vector<Lobe> lobes{{Vec3(0,.50f,0),Vec3(.44f,.48f,.42f)}};
                heart(close, lobes, .84f, noise);
                foliage(close, lobes, 3400, .058f, Vec3(.94f, 1.05f, .94f), noise);
            }
            m_draw->leafy[i] = r.createSimpleMesh(close.verts, close.idx);
            if (!m_draw->leafy[i].indexCount) { releaseMeshes(); return false; }
        }
        if (!wood.idx.empty()) m_draw->woody[i] = r.createSimpleMesh(wood.verts, wood.idx);
        if (!m_draw->foliage[i].indexCount || (!wood.idx.empty() && !m_draw->woody[i].indexCount)) {
            releaseMeshes();
            return false;
        }
    }
    return true;
}

void Vegetation::releaseMeshes() {
    if (!m_draw) return;
    for (int i = 0; i < (int)PlantKind::Count; ++i) {
        m_draw->foliage[i].release();
        m_draw->leafy[i].release();
        m_draw->woody[i].release();
    }
}

void Vegetation::draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const {
    if (!m_draw) return;
    // A lamp or the sun only needs the trees close by, whatever the eye can see.
    const bool shadowOnly = shadowPass && !r.inDepthPrepass();
    const float reach = shadowOnly ? std::min(settings.drawRange, 88.0f) : settings.drawRange;
    const float range2 = reach * reach;
    const Mat4& view = r.passViewProj();
    auto offscreen = [&](const Plant& p) {
        const Vec3 c = p.base + Vec3(0, 0.5f * p.height, 0);
        const float rad = 0.6f * p.height + p.radius;
        for (int k = 0; k < 2; ++k)
            for (float s : { -1.0f, 1.0f }) {
                const Vec3 n(view.m[0][3] + s * view.m[0][k], view.m[1][3] + s * view.m[1][k], view.m[2][3] + s * view.m[2][k]);
                if (dot(n, c) + view.m[3][3] + s * view.m[3][k] < -rad * length(n)) return true;
            }
        return false;
    };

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
        if (dx * dx + dz * dz > range2 || offscreen(p)) continue;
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
        if (p.kind != PlantKind::Reed && !(p.kind == PlantKind::Grass && settings.drawGrass)) continue;
        const GpuMesh& mesh = m_draw->foliage[(int)p.kind];
        if (!mesh.indexCount) continue;
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        if (dx * dx + dz * dz > range2 || offscreen(p)) continue;
        r.drawStatic(mesh, worldOf(p), p.color, shadowPass);
    }
    // One textured crown at every distance, shared by shadow, depth and colour passes.
    if (!shadowPass) r.setSurface(m_leafSurf);
    for (const Plant& p : m_plants) {
        if (p.kind != PlantKind::Hedge && p.kind != PlantKind::Sapling) continue;
        if (p.color.x < 0.0f) continue;                                    // bare in winter
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        const float d2 = dx * dx + dz * dz;
        if (d2 > range2 || offscreen(p)) continue;
        const float leafyTo = p.kind == PlantKind::Sapling ? 46.0f : 24.0f;
        const GpuMesh& mesh = d2 < leafyTo * leafyTo ? m_draw->leafy[(int)p.kind]
                                                     : m_draw->foliage[(int)p.kind];
        if (!mesh.indexCount) continue;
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
