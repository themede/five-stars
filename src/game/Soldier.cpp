#include "../anim/HelperBones.h"
#include "Soldier.h"
#include "../anim/Hands.h"
#include <cstdio>

namespace pm {

namespace {

const uint32_t kMagic   = 0x4B534D50u;   // "PMSK"
const uint32_t kVersion = 1u;

struct File {
    FILE* f = nullptr;
    ~File() { if (f) fclose(f); }
    template <class T> bool read(T* dst, size_t n) { return fread(dst, sizeof(T), n, f) == n; }
};

bool loadMaps(Renderer& gfx, const std::string& dir, SurfaceTexture& out, std::string& error, bool packed) {
    SurfaceMaps maps;
    if (!findSurfaceMaps(dir, maps, error)) return false;
    maps.tilesPerMetre = -1.0f;          // own unwrap, see applyUniqueSurface
    maps.packed = packed;
    return out.load(gfx.device(), gfx.context(), maps, error);
}

} // namespace

bool Soldier::load(Renderer& gfx, const std::string& dir, std::string& error, const ForgeLook& look) {
    release();
    error.clear();

    File in;
    const std::string path = dir + "\\" + look.mesh;
    if (fopen_s(&in.f, path.c_str(), "rb") != 0 || !in.f) {
        error = "character: " + path + " is missing";
        return false;
    }
    uint32_t head[4] = {};
    // The vertex is written as the struct itself, so a build that changed the
    // struct has to say so rather than skin noise.
    if (!in.read(head, 4) || head[0] != kMagic || head[1] != kVersion ||
        head[2] != (uint32_t)sizeof(SkinVertex) || head[3] != (uint32_t)kLods) {
        error = "character: " + path + " was written for another build (rebuild it: forge/build.bat citizen, then forge/cli/residents.ps1)";
        return false;
    }

    std::vector<SkinVertex> depthVertices;
    std::vector<uint32_t> depthIndices;
    for (int l = 0; l < kLods; ++l) {
        for (int part = 0; part < look.parts; ++part) {
            uint32_t n[2] = {};
            if (!in.read(n, 2) || n[0] > 2000000u || n[1] > 12000000u) {
                error = "character: " + path + " is damaged"; release(); return false;
            }
            std::vector<SkinVertex> v(n[0]);
            std::vector<uint32_t> idx(n[1]);
            if (!in.read(v.data(), v.size()) || !in.read(idx.data(), idx.size())) {
                error = "character: " + path + " is truncated"; release(); return false;
            }
            for (uint32_t i : idx)
                if (i >= n[0]) { error = "character: " + path + " is damaged"; release(); return false; }

            const bool isHead = part == 1 && !look.headMaps.empty();
            if (part == 0 || isHead) {
                for (const SkinVertex& sv : v)
                    for (int b = 0; b < 4; ++b) {
                        if (isFingerBone(sv.bone[b])) m_fingers = true;
                        else if (sv.bone[b] >= kHumanSkinBoneCount) {
                            error = "character: weighted to a bone the rig does not have";
                            release();
                            return false;
                        }
                    }
                GpuMesh& mesh = isHead ? m_lod[l].head : m_lod[l].body;
                if (!v.empty() && part == 0 && v[0].mat[3] == 115)       // the anatomical body (kShadeBody): bends that keep their thickness
                    for (SkinVertex& sv : v) withHelpers(sv.pos, sv.bone, sv.weight);
                mesh = gfx.createSkinMesh(v, idx);
                mesh.twoSided = isHead;          // the hair is open cards
                if (!mesh.indexCount) {
                    error = "character: failed to upload " + path;
                    release();
                    return false;
                }
                // A shadow map needs the full silhouette but no head/body
                // atlas switch. Keep identical vertices for the depth prepass.
                if (look.crowd && l == kLods - 1) {
                    const uint32_t base = (uint32_t)depthVertices.size();
                    depthVertices.insert(depthVertices.end(), v.begin(), v.end());
                    for (uint32_t i : idx) depthIndices.push_back(i + base);
                }
            } else {
                // The rifle does not bend. Same file, plainer vertex.
                std::vector<SimpleVertex> sv(v.size());
                for (size_t i = 0; i < v.size(); ++i) {
                    sv[i].pos = v[i].pos;
                    sv[i].nrm = v[i].nrm;
                    sv[i].col = v[i].col;
                    sv[i].uv[0] = v[i].uv[0];
                    sv[i].uv[1] = v[i].uv[1];
                    for (int k = 0; k < 4; ++k) sv[i].tan[k] = v[i].tan[k];
                }
                m_lod[l].rifle = gfx.createSimpleMesh(sv, idx);
            }
        }
    }

    if ((!look.bodyMaps.empty() && !loadMaps(gfx, dir + "\\" + look.bodyMaps, m_bodyMaps, error, look.packed)) ||
        (look.parts > 1 && !loadMaps(gfx, dir + "\\" + (look.headMaps.empty() ? look.rifleMaps : look.headMaps),
                                     look.headMaps.empty() ? m_rifleMaps : m_headMaps, error, look.packed))) {
        release();
        return false;
    }
    if (!depthIndices.empty()) m_crowdDepth = gfx.createSkinMesh(depthVertices, depthIndices);
    return true;
}

void Soldier::release() {
    m_crowdDepth.release();
    m_fingers = false;
    for (Level& l : m_lod) { l.body.release(); l.rifle.release(); l.head.release(); l = Level(); }
    m_bodyMaps.release();
    m_rifleMaps.release();
    m_headMaps.release();
}

int Soldier::pick(const Renderer& gfx, float cameraDist, bool depthOnly) const {
    if (depthOnly && !gfx.inDepthPrepass()) return 2;
    return cameraDist < 9.0f ? 0 : (cameraDist < 30.0f ? 1 : 2);
}

void Soldier::drawBody(Renderer& gfx, float cameraDist, bool depthOnly, bool hideHead) const {
    const Level& lv = m_lod[pick(gfx, cameraDist, depthOnly)];
    gfx.setSurface(&m_bodyMaps);
    gfx.drawSkinned(lv.body, tone, depthOnly);
    if (!hideHead && lv.head.indexCount > 0) {
        gfx.setSurface(&m_headMaps);
        gfx.drawSkinned(lv.head, tone, depthOnly);
    }
    gfx.setSurface(nullptr);
}

void Soldier::drawHead(Renderer& gfx, float cameraDist, bool depthOnly, const GpuMesh* const other[3]) const {
    const int l = pick(gfx, cameraDist, depthOnly);
    gfx.setSurface(&m_headMaps);
    gfx.drawSkinned(other && other[l] ? *other[l] : m_lod[l].head, tone, depthOnly);
    gfx.setSurface(nullptr);
}

void Soldier::drawPedestrian(Renderer& gfx, float cameraDist, bool depthOnly,
                             int outfit, int complexion) const {
    // The scene and the camera depth prepass must choose the very same LOD.
    // Lamp and sun shadows can share the least expensive silhouette.
    const bool shadow = depthOnly && !gfx.inDepthPrepass();
    const int lod = shadow || cameraDist >= 15.0f ? 2 : (cameraDist >= 4.8f ? 1 : 0);
    const Level& lv = m_lod[lod];
    if (depthOnly) {
        gfx.setSurface(nullptr);
        if (lod == 2 && m_crowdDepth.indexCount) {
            gfx.drawSkinned(m_crowdDepth, Vec3(1), true);
        } else {
            gfx.drawSkinned(lv.body, Vec3(1), true);
            gfx.drawSkinned(lv.head, Vec3(1), true);
        }
        return;
    }

    // Independent clothing and head choices keep the same jacket from
    // always being paired with the same face. All share the two atlases.
    static const Vec3 cloth[kPedestrianLooks] = {
        {.65f,.12f,.087f}, {.11f,.32f,.59f}, {.76f,.52f,.17f}, {.11f,.33f,.24f},
        {.18f,.14f,.21f}, {.76f,.66f,.54f}, {.36f,.12f,.22f}, {.08f,.16f,.23f},
        {.16f,.50f,.51f}, {.44f,.48f,.30f}, {.78f,.35f,.19f}, {.42f,.41f,.51f}
    };
    static const Vec3 head[kPedestrianLooks] = {
        {.96f,.88f,.81f}, {.73f,.61f,.52f}, {1.09f,1.04f,.95f}, {.90f,.78f,.65f},
        {1.04f,.92f,.88f}, {.66f,.54f,.48f}, {.83f,.71f,.67f}, {1.11f,1.07f,1.04f},
        {.94f,.92f,.86f}, {.78f,.66f,.55f}, {1.06f,.98f,.90f}, {.86f,.83f,.79f}
    };
    gfx.setSurface(&m_bodyMaps);
    const Vec3 skin = head[complexion];
    gfx.drawSkinned(lv.body, cloth[outfit], false, &skin);
    gfx.setSurface(&m_headMaps);
    gfx.drawSkinned(lv.head, skin, false);
    gfx.setSurface(nullptr);
}

void Soldier::drawRifle(Renderer& gfx, const Mat4& world, float cameraDist, bool depthOnly) const {
    // The prepass reads roughness off the material, not off the maps; gunmetal
    // is close enough for it to know this is not a mirror.
    Material m;
    m.roughness = 0.45f;
    m.metallic = 0.5f;
    m.detailStrength = 0.0f;
    gfx.setMaterial(m);
    gfx.setSurface(&m_rifleMaps);
    gfx.drawStatic(m_lod[pick(gfx, cameraDist, depthOnly)].rifle, world, Vec3(1, 1, 1), depthOnly);
    gfx.setSurface(nullptr);
}

} // namespace pm
