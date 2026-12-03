#include "Soldier.h"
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

bool loadMaps(Renderer& gfx, const std::string& dir, SurfaceTexture& out, std::string& error) {
    SurfaceMaps maps;
    if (!findSurfaceMaps(dir, maps, error)) return false;
    maps.tilesPerMetre = -1.0f;          // own unwrap, see applyUniqueSurface
    return out.load(gfx.device(), gfx.context(), maps, error);
}

} // namespace

bool Soldier::load(Renderer& gfx, const std::string& dir, std::string& error, const ForgeLook& look) {
    release();
    error.clear();

    File in;
    const std::string path = dir + "\\" + look.mesh;
    if (fopen_s(&in.f, path.c_str(), "rb") != 0 || !in.f) {
        error = "soldier: " + path + " is missing";
        return false;
    }
    uint32_t head[4] = {};
    // The vertex is written as the struct itself, so a build that changed the
    // struct has to say so rather than skin noise.
    if (!in.read(head, 4) || head[0] != kMagic || head[1] != kVersion ||
        head[2] != (uint32_t)sizeof(SkinVertex) || head[3] != (uint32_t)kLods) {
        error = "soldier: " + path + " was written for another build (rebuild it: forge/build.bat soldier, then forge_soldier -hi -export)";
        return false;
    }

    for (int l = 0; l < kLods; ++l) {
        for (int part = 0; part < look.parts; ++part) {
            uint32_t n[2] = {};
            if (!in.read(n, 2) || n[0] > 2000000u || n[1] > 12000000u) {
                error = "soldier: " + path + " is damaged"; release(); return false;
            }
            std::vector<SkinVertex> v(n[0]);
            std::vector<uint32_t> idx(n[1]);
            if (!in.read(v.data(), v.size()) || !in.read(idx.data(), idx.size())) {
                error = "soldier: " + path + " is truncated"; release(); return false;
            }
            for (uint32_t i : idx)
                if (i >= n[0]) { error = "soldier: " + path + " is damaged"; release(); return false; }

            if (part == 0) {
                for (const SkinVertex& sv : v)
                    for (int b = 0; b < 4; ++b)
                        if (sv.bone[b] >= kHumanSkinBoneCount) {
                            error = "soldier: weighted to a bone the rig does not have";
                            release();
                            return false;
                        }
                m_lod[l].body = gfx.createSkinMesh(v, idx);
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

    if (!loadMaps(gfx, dir + "\\" + look.bodyMaps, m_bodyMaps, error) ||
        (look.parts > 1 && !loadMaps(gfx, dir + "\\" + look.rifleMaps, m_rifleMaps, error))) {
        release();
        return false;
    }
    return true;
}

void Soldier::release() {
    for (Level& l : m_lod) { l.body.release(); l.rifle.release(); l = Level(); }
    m_bodyMaps.release();
    m_rifleMaps.release();
}

int Soldier::pick(const Renderer& gfx, float cameraDist, bool depthOnly) const {
    if (depthOnly && !gfx.inDepthPrepass()) return 2;
    return cameraDist < 9.0f ? 0 : (cameraDist < 30.0f ? 1 : 2);
}

void Soldier::drawBody(Renderer& gfx, float cameraDist, bool depthOnly) const {
    gfx.setSurface(&m_bodyMaps);
    gfx.drawSkinned(m_lod[pick(gfx, cameraDist, depthOnly)].body, Vec3(1, 1, 1), depthOnly);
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
