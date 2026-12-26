// =============================================================================
//  CityTrees.cpp - see CityTrees.h.
//
//  * one vertex buffer and one index buffer hold every mesh and every level, so
//    a pass is a short list of instanced draws with nothing rebound;
//  * levels cross-fade through a dither that the prepass and the scene share;
//    shadows take a coarse level and a plain alpha test;
//  * a leaf's alpha is turned into how many samples of the pixel it covers, the
//    same number in both camera passes (tree.hlsl), so its edge is antialiased.
// =============================================================================
#include "CityTrees.h"
#include "Vegetation.h"
#include "Water.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
namespace {

enum Group { gPlane = 0, gElm, gLocust, gGinkgo, gHedge, gBush, gTuft, gFlower, gBeach, gReed, gOak, gPear, gGroups };

#pragma pack(push, 1)
struct FileMesh {
    char name[16]; uint32_t group; int32_t impostor; float height, radius, trunk, impSize;
    struct { uint32_t barkI, barkN, leafI, leafN; } lod[3];
};
#pragma pack(pop)
constexpr uint32_t kVertexSize = 36;

const gpu::VertexElement kLayout[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,     0 },
    { "NORMAL",   0, VK_FORMAT_R8G8B8A8_SNORM,      12 },
    { "TANGENT",  0, VK_FORMAT_R8G8B8A8_SNORM,      16 },
    { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT,       20 },
    { "TEXCOORD", 1, VK_FORMAT_R8G8B8A8_UNORM,      28 },
    { "TEXCOORD", 2, VK_FORMAT_R8G8B8A8_UNORM,      32 },
    { "TEXCOORD", 4, VK_FORMAT_R32G32B32A32_SFLOAT,  0, true, 1 },
    { "TEXCOORD", 5, VK_FORMAT_R32G32B32A32_SFLOAT, 16, true, 1 },
    { "TEXCOORD", 6, VK_FORMAT_R32G32B32A32_SFLOAT, 32, true, 1 },
    { "TEXCOORD", 7, VK_FORMAT_R32G32B32A32_SFLOAT, 48, true, 1 },
    { "TEXCOORD", 8, VK_FORMAT_R32G32B32A32_SFLOAT, 64, true, 1 },
};

// The packs were written with DXGI's numbers.
VkFormat formatOf(uint32_t dxgi) {
    switch (dxgi) {
    case 71: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case 72: return VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
    case 77: return VK_FORMAT_BC3_UNORM_BLOCK;
    case 78: return VK_FORMAT_BC3_SRGB_BLOCK;
    case 83: return VK_FORMAT_BC5_UNORM_BLOCK;
    case 98: return VK_FORMAT_BC7_UNORM_BLOCK;
    case 99: return VK_FORMAT_BC7_SRGB_BLOCK;
    default: return VK_FORMAT_UNDEFINED;
    }
}

uint32_t hash2(float x, float z) {
    const int a = (int)std::floor(x * 8.0f + 0.5f), b = (int)std::floor(z * 8.0f + 0.5f);
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
float unit(uint32_t h, int k) {
    h += (uint32_t)k * 2654435761u;
    h = (h ^ (h >> 15)) * 2246822519u;
    h = (h ^ (h >> 13)) * 3266489917u;
    h ^= h >> 16;
    return (float)(h & 0xFFFFFFu) / (float)0xFFFFFFu;
}

bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) return false;
    std::fseek(f, 0, SEEK_END);
    const long n = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? (size_t)n : 0);
    const bool ok = n > 0 && std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}

int pick(const std::vector<int>& g, float u) {
    if (g.empty()) return -1;
    return g[(size_t)std::min((int)(u * (float)g.size()), (int)g.size() - 1)];
}

// The order of TreeKind.
constexpr int kGroupOf[(int)TreeKind::Count] = { gPlane, gElm, gLocust, gGinkgo, gOak, gPear };

struct TreeConstants {                                   // CBTree of tree.hlsl
    float samples, phase, fadeFrom, fadeTo;
    float unused[4];
    float fall[(int)TreeKind::Count * 3][4];
};

template <class T> void drop(T*& p) { if (p) { p->release(); p = nullptr; } }

} // namespace

// ------------------------------------------------------------------ loading ---
bool CityTrees::load(Renderer& r, const std::string& dir, std::string& error) {
    release();
    ShaderProgramDesc d;
    d.file = L"tree.hlsl";
    d.layout = kLayout;
    d.layoutCount = (uint32_t)(sizeof(kLayout) / sizeof(kLayout[0]));
    d.vsPrepass = "VSMain";                 // one shader moves every vertex
    d.psScene = "PSBark"; d.psPrepass = "PSPreBark";
    m_bark = r.registerProgram(d);
    d.vsScene = d.vsPrepass = "VSLeaf"; d.vsShadow = "VSShadowLeaf";
    d.psScene = "PSLeaf"; d.psPrepass = "PSPreLeaf"; d.psShadow = "PSShadowLeaf"; d.twoSided = true;
    m_leaf = m_bark < 0 ? -1 : r.registerProgram(d);
    d.vsScene = d.vsPrepass = "VSImpostor"; d.psScene = "PSImpostor"; d.psPrepass = "PSPreImpostor";
    d.vsShadow = d.psShadow = nullptr;
    d.layout = kLayout + 6; d.layoutCount = 5;
    m_card = m_leaf < 0 ? -1 : r.registerProgram(d);
    if (m_card < 0) { error = r.lastError(); return false; }

    if (!loadTextures(r, dir + "\\trees.pmtx", 0, 6, error) || !loadTextures(r, dir + "\\trees_imp.pmtx", 6, 3, error) ||
        !loadMeshes(r, dir + "\\trees.pmtm", error)) { release(); return false; }
    m_cb = r.device()->createConstantBuffer(sizeof(TreeConstants));
    m_numbered = !m_group[gOak].empty();
    gpu::SamplerDesc sd;
    sd.anisotropy = 8.0f;
    sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sd.mipBias = -0.4f;                     // TAA resolves a little more than one pixel's worth
    m_wrap = r.device()->sampler(sd);
    m_clamp = r.device()->sampler(gpu::SamplerDesc());
    if (!m_cb) { error = "trees: constant buffer"; release(); return false; }
    return true;
}

void CityTrees::release() {
    drop(m_vb); drop(m_ib); drop(m_cb);
    for (gpu::Texture*& t : m_tex) drop(t);
    m_meshes.clear(); m_looks.clear(); m_lists.clear(); m_seasons.clear(); m_kinds.clear();
    for (std::vector<int>& g : m_group) g.clear();
    m_shared = false;
}

// Block compressed arrays, every mip already built with its coverage kept, so
// loading is one read and one upload.
bool CityTrees::loadTextures(Renderer& r, const std::string& path, int first, int count, std::string& error) {
    std::vector<uint8_t> f;
    if (!readFile(path, f) || f.size() < 16) { error = "trees: cannot read " + path; return false; }
    uint32_t hd[4];
    memcpy(hd, f.data(), 16);
    size_t at = 16 + (size_t)hd[2] * 32;
    if (hd[0] != 0x58544D50u || hd[1] != 1u || hd[2] != (uint32_t)count || at > f.size()) { error = "trees: " + path + " is not the pack this build reads"; return false; }
    for (int t = 0; t < count; ++t) {
        uint32_t q[8];
        memcpy(q, f.data() + 16 + (size_t)t * 32, 32);
        gpu::TextureDesc td;
        td.format = formatOf(q[0]);
        td.width = q[1]; td.height = q[2]; td.mips = q[3]; td.layers = q[4];
        const size_t end = at + q[5], block = q[0] == 71 || q[0] == 72 ? 8 : 16;
        std::vector<const void*> data;
        if (td.format == VK_FORMAT_UNDEFINED || td.mips > 16 || td.layers > 64 || end > f.size()) { error = "trees: " + path + " is damaged"; return false; }
        for (uint32_t s = 0; s < td.layers; ++s) for (uint32_t m = 0; m < td.mips; ++m) {
            data.push_back(f.data() + at);
            at += (size_t)((std::max(1u, td.width >> m) + 3) / 4) * ((std::max(1u, td.height >> m) + 3) / 4) * block;
        }
        if (at != end) { error = "trees: " + path + " is damaged"; return false; }
        m_tex[first + t] = r.device()->createTextureMips(td, data.data());
        if (!m_tex[first + t]) { error = "trees: texture upload failed"; return false; }
    }
    return true;
}

bool CityTrees::loadMeshes(Renderer& r, const std::string& path, std::string& error) {
    std::vector<uint8_t> f;
    if (!readFile(path, f) || f.size() < 32) { error = "trees: cannot read " + path; return false; }
    uint32_t hd[8];
    memcpy(hd, f.data(), 32);
    const size_t vertsAt = 32 + (size_t)hd[2] * sizeof(FileMesh), idxAt = vertsAt + (size_t)hd[3] * kVertexSize;
    if (hd[0] != 0x4D544D50u || hd[1] != 1u || hd[5] != kVertexSize || idxAt + (size_t)hd[4] * 4 != f.size()) {
        error = "trees: " + path + " is not the file this build reads";
        return false;
    }
    std::vector<uint32_t> idx(hd[4]);
    memcpy(idx.data(), f.data() + idxAt, idx.size() * 4);
    for (uint32_t i = 0; i < hd[2]; ++i) {
        FileMesh m;
        memcpy(&m, f.data() + 32 + (size_t)i * sizeof(FileMesh), sizeof(m));
        Mesh o;
        o.name.assign(m.name, strnlen(m.name, sizeof(m.name)));
        o.impostor = m.impostor;
        o.height = m.height; o.radius = m.radius; o.impSize = m.impSize;
        memcpy(o.lod, m.lod, sizeof(o.lod));
        for (const auto& l : o.lod)
            if ((size_t)l.barkI + l.barkN > idx.size() || (size_t)l.leafI + l.leafN > idx.size()) { error = "trees: " + path + " is damaged"; return false; }
        if (m.group < gGroups) m_group[m.group].push_back((int)i);
        m_meshes.push_back(o);
    }
    m_cardIndex = (uint32_t)idx.size();
    for (const uint32_t k : { 0u, 1u, 2u, 2u, 1u, 3u }) idx.push_back(k);
    m_vb = r.device()->createBuffer((size_t)hd[3] * kVertexSize, gpu::BufVertex, f.data() + vertsAt);
    m_ib = r.device()->createBuffer(idx.size() * 4, gpu::BufIndex, idx.data());
    if (!m_vb || !m_ib) { error = "trees: buffers"; return false; }
    return true;
}

// -------------------------------------------------- what each plant wears ---
CityTrees::Look CityTrees::lookOf(const Vegetation& plants, int i) const {
    const Plant& p = plants.at(i);
    const uint32_t h = hash2(p.base.x, p.base.z);
    auto young = [&](bool grille) {
        Look L;
        const std::vector<int>& g = m_group[gGinkgo];
        if (g.empty()) return L;
        // the second half of the group stands in a grille
        L.kind = (int)TreeKind::Ginkgo;
        const int n = (int)g.size(), half = n / 2;
        const int k = (int)(unit(h, 2) * (float)half * 0.999f);
        L.mesh = g[(size_t)((grille ? half : 0) + std::min(k, half - 1))];
        L.sy = 0.80f + 0.20f * saturate((p.height - 1.6f) / 1.0f) + 0.06f * (unit(h, 3) - 0.5f);
        L.sxz = L.sy;
        L.bendScale = 0.45f;
        L.seed = unit(h, 4);
        L.yaw = grille ? p.yaw : unit(h, 5) * TWO_PI;
        const float v = unit(h, 6);
        L.leaf = Vec3(0.94f + 0.16f * v, 0.95f + 0.10f * unit(h, 7), 0.92f + 0.12f * unit(h, 8));
        L.l0 = 11.0f; L.l1 = 24.0f; L.l2 = 46.0f; L.end = 260.0f; L.band = 2.5f;
        return L;
    };
    Look L;
    L.seed = unit(h, 1);
    L.yaw = p.yaw;
    switch (p.kind) {
    case PlantKind::Sapling:
        if (p.height < 3.2f) {
            bool grille = false;
            for (const Vec3& pit : m_pits) grille = grille || lengthXZ(pit - p.base) < 0.3f;
            L = young(grille);
        } else {
            const float u = unit(h, 2);
            L.kind = (int)(u < 0.40f ? TreeKind::Plane : u < 0.62f ? TreeKind::Elm : u < 0.80f ? TreeKind::Locust : TreeKind::Oak);
            if ((size_t)i < m_kinds.size() && m_kinds[(size_t)i] >= 0) L.kind = m_kinds[(size_t)i];
            if (L.kind == (int)TreeKind::Ginkgo || m_group[kGroupOf[L.kind]].empty()) L.kind = L.kind == (int)TreeKind::Pear ? (int)TreeKind::Elm : (int)TreeKind::Plane;
            const int grp = kGroupOf[L.kind];
            L.mesh = pick(m_group[grp], unit(h, 3));
            if (L.mesh < 0) break;
            const Mesh& m = m_meshes[(size_t)L.mesh];
            // The plant is a lever arm for the wind, a few metres long;
            // the tree on that spot is a grown one.
            float tall = clampf(p.height * 2.35f, 9.0f, 12.6f) * (0.95f + 0.12f * unit(h, 4));
            if (grp == gLocust) tall *= 0.88f;
            if (grp == gPear) tall *= 0.80f;
            if (m_trueSize) tall = p.height;
            L.sy = tall / m.height;
            L.sxz = L.sy * (0.94f + 0.12f * unit(h, 5));
            // The city left room for this crown and no more; half as wide as it grew is a pole.
            if (m_trueSize) L.sxz = clampf(1.15f * p.radius / m.radius, 0.66f * L.sy, L.sxz);
            // A crown does not grow through a wall.
            for (const Box& k : m_walls) {
                const float dx = std::max(std::fabs(p.base.x - k.center.x) - k.half.x, 0.0f);
                const float dz = std::max(std::fabs(p.base.z - k.center.z) - k.half.z, 0.0f);
                const float room = std::sqrt(dx * dx + dz * dz) + 0.35f;
                L.sxz = std::min(L.sxz, std::max(room / m.radius, 0.45f));
            }
            L.sy = std::min(L.sy, L.sxz * 1.35f);
            L.bendScale = grp == gElm ? 0.26f : 0.22f;
            L.yaw = unit(h, 6) * TWO_PI;
            const float v = unit(h, 7) - 0.5f, w = unit(h, 8) - 0.5f;
            L.leaf = Vec3(1.0f + 0.16f * v + 0.06f * w, 1.0f + 0.09f * w, 1.0f - 0.10f * v);
            L.l0 = 17.0f; L.l1 = 38.0f; L.l2 = 74.0f; L.end = 420.0f; L.band = 4.0f;
        }
        break;
    case PlantKind::Hedge: {
        // A row is a hedge; one on its own is a bush.
        bool row = false;
        for (size_t j = 0; j < (size_t)plants.count() && !row; ++j) {
            if ((int)j == i || plants.at((int)j).kind != PlantKind::Hedge) continue;
            const Vec3 to = plants.at((int)j).base - p.base;
            row = to.x * to.x + to.z * to.z < 1.05f;
        }
        if (row) {
            L.mesh = pick(m_group[gHedge], unit(h, 3));
            L.sxz = clampf(2.0f * p.radius / 0.84f, 0.92f, 1.25f);
            L.sy = p.height;
            L.bendScale = 0.30f;
        } else {
            const std::vector<int>& g = m_group[gBush];
            const float u = unit(h, 4);
            if (!g.empty()) L.mesh = g[(size_t)std::min(u < 0.34f ? 0 : u < 0.56f ? 1 : u < 0.78f ? 2 : 3, (int)g.size() - 1)];
            L.sxz = p.radius * 2.35f * (0.95f + 0.15f * unit(h, 5));
            L.sy = p.height * (0.92f + 0.12f * unit(h, 6));
            L.bendScale = 0.45f;
        }
        static const Vec3 bloom[5] = { Vec3(0.86f, 0.30f, 0.55f), Vec3(0.90f, 0.46f, 0.50f),
                                       Vec3(0.97f, 0.94f, 0.93f), Vec3(0.62f, 0.42f, 0.80f), Vec3(0.50f, 0.56f, 0.88f) };
        L.tint = bloom[(int)(unit(h, 7) * 4.99f)];
        L.leaf = Vec3(0.92f + 0.18f * unit(h, 8), 0.94f + 0.12f * unit(h, 9), 0.95f);
        L.l0 = 10.0f; L.l1 = 24.0f; L.l2 = 1.0e6f; L.end = std::max(plants.settings.drawRange, 88.0f) + 20.0f; L.band = 2.0f;
        break;
    }
    case PlantKind::Reed:
        L.mesh = pick(m_group[gReed], unit(h, 3));
        L.sy = p.height * 1.5f;
        L.sxz = L.sy * (0.8f + 0.4f * unit(h, 4));
        L.bendScale = 0.9f;
        L.tiny = true;
        L.l0 = 9.0f; L.l1 = 22.0f; L.l2 = 1.0e6f; L.end = plants.settings.drawRange; L.band = 2.0f;
        break;
    default: {
        const bool shore = m_water && m_water->shoreDistance(p.base.x, p.base.z) > -9.0f &&
                           m_water->bedHeight(p.base.x, p.base.z) < 0.02f;
        // The beds round the fountain and along the walks are planted at
        // two exact sizes; everything else seeded itself.
        const bool bed = (std::fabs(p.height - 0.40f) < 1e-4f && std::fabs(p.radius - 0.16f) < 1e-4f) ||
                         (std::fabs(p.height - 0.38f) < 1e-4f && std::fabs(p.radius - 0.14f) < 1e-4f);
        if (!bed && !shore && !plants.settings.drawGrass) break;      // GrassField has the lawns
        const float u = unit(h, 2);
        if (bed) {
            const std::vector<int>& g = m_group[gFlower];
            // neighbours along a bed share a planting more often than not
            const uint32_t hb = hash2(std::floor(p.base.x / 7.0f), std::floor(p.base.z / 7.0f));
            L.mesh = pick(g, u < 0.6f ? unit(hb, 3) : unit(h, 3));
            L.sxz = 1.10f + 0.20f * unit(h, 4);
            L.sy = 1.0f;
            L.bendScale = 0.35f;
        } else if (shore) {
            L.mesh = pick(m_group[gBeach], unit(h, 3));
            L.sy = p.height * 1.9f;
            L.sxz = L.sy * 1.1f;
            L.bendScale = 0.75f;
        } else if (u < 0.80f) {
            L.mesh = pick(m_group[gTuft], unit(h, 3));
            L.sy = p.height * 1.05f;
            L.sxz = std::max(L.sy, 0.34f);
            L.bendScale = 0.75f;
        } else {
            const std::vector<int>& g = m_group[gFlower];
            L.mesh = g.empty() ? -1 : g[(size_t)(unit(h, 3) < 0.6f ? std::min(1, (int)g.size() - 1) : std::min(4, (int)g.size() - 1))];
            L.sxz = 0.50f + 0.15f * unit(h, 4);
            L.sy = 0.85f;
            L.bendScale = 0.5f;
        }
        static const Vec3 petal[7] = { Vec3(0.80f, 0.16f, 0.13f), Vec3(0.96f, 0.78f, 0.20f), Vec3(0.78f, 0.22f, 0.46f),
                                       Vec3(0.97f, 0.94f, 0.88f), Vec3(0.95f, 0.52f, 0.26f), Vec3(0.55f, 0.38f, 0.78f), Vec3(0.42f, 0.46f, 0.88f) };
        int pal = (int)(unit(h, 6) * 4.99f);
        if (L.mesh >= 0) {
            const char* nm = m_meshes[(size_t)L.mesh].name.c_str();
            if (!std::strcmp(nm, "lavender")) pal = 5;
            else if (!std::strcmp(nm, "daisies")) pal = 3;
            else if (!std::strcmp(nm, "pansies")) pal = unit(h, 6) < 0.5f ? 5 : 1;
            else if (!std::strcmp(nm, "cosmos")) pal = unit(h, 6) < 0.6f ? 2 : 3;
        }
        L.tint = petal[pal];
        L.leaf = Vec3(0.88f + 0.26f * unit(h, 8), 0.92f + 0.14f * unit(h, 9), 0.92f);
        L.tiny = true;
        L.l0 = 8.0f; L.l1 = 20.0f; L.l2 = 1.0e6f; L.end = plants.settings.drawRange * 0.85f; L.band = 2.0f;
        break;
    }
    }
    if (L.mesh >= 0) {
        const Mesh& m = m_meshes[(size_t)L.mesh];
        L.height = m.height * L.sy;
        L.radius = std::max(m.radius * L.sxz, 0.2f);
    }
    return L;
}

void CityTrees::buildLooks(const Vegetation& plants) {
    if (m_looks.size() == (size_t)plants.count()) return;
    m_looks.clear();
    for (int i = 0; i < plants.count(); ++i) m_looks.push_back(lookOf(plants, i));
}

// ------------------------------------------------------------------ drawing ---
void CityTrees::gather(Renderer& r, const Vegetation& plants, const Vec3& viewPos) {
    const RenderPass pass = r.pass();
    const bool shadow = pass != RenderPass::Prepass && pass != RenderPass::Scene;
    const bool lamp = pass == RenderPass::SpotShadow || pass == RenderPass::PointShadow;
    const bool skipTiny = lamp || (shadow && r.passTexel() > 0.045f);

    m_lists.resize(m_meshes.size() * kLods);
    for (std::vector<Instance>& l : m_lists) l.clear();
    for (int i = 0; i < plants.count(); ++i) {
        const Plant& p = plants.at(i);
        const Look& L = m_looks[(size_t)i];
        if (L.mesh < 0 || (skipTiny && L.tiny)) continue;
        const float dist = lengthXZ(p.base - viewPos);
        if (dist > (shadow ? std::min(L.end, L.tiny ? 34.0f : 150.0f) : L.end) + L.band) continue;
        const Vec3 mid(p.base.x, p.base.y + L.height * 0.5f, p.base.z);
        if (!r.visible(mid, std::sqrt(sq(L.radius) + sq(L.height * 0.5f)) + L.height * 0.06f)) continue;

        Instance in;
        in.base[0] = p.base.x; in.base[1] = p.base.y; in.base[2] = p.base.z;
        in.sy = L.sy;
        in.sinY = std::sin(L.yaw); in.cosY = std::cos(L.yaw);
        in.sxz = L.sxz; in.height = L.height;
        const float b = p.sway.bend();
        const Vec3 ax = p.sway.axis();
        in.bendX = ax.x * b * L.bendScale;
        in.bendZ = ax.z * b * L.bendScale;
        // The wind this plant feels, recovered from how far it is pushed.
        const float pa = b / std::max(p.sway.params.response, 1.0e-4f);
        in.wind = (dist < plants.settings.updateRange) ? saturate(std::sqrt(pa * 1.63f) / 13.0f) : 0.0f;
        in.seed = L.seed;
        in.tint[0] = L.tint.x; in.tint[1] = L.tint.y; in.tint[2] = L.tint.z;
        const Season when = (size_t)i < m_seasons.size() ? m_seasons[(size_t)i] : Season();
        const Vec3 leaf = L.leaf * (m_numbered || L.kind < 0 ? when.green : when.tint);
        const float kindTurn = (float)std::max(L.kind, 0) + (m_numbered ? clampf(when.turned, 0.0f, 0.998f) : 0.0f);
        in.leaf[0] = leaf.x; in.leaf[1] = leaf.y; in.leaf[2] = leaf.z;
        in.bare = 1.0f - when.full;
        if (L.kind >= 0) in.tint[0] = kindTurn;

        const Mesh& mesh = m_meshes[(size_t)L.mesh];
        auto add = [&](int lod, float fade) {
            in.fade = fade;
            Instance q = in;
            if (lod == 3) { q.tint[0] = (float)mesh.impostor; q.tint[1] = mesh.impSize; q.tint[2] = kindTurn; }
            m_lists[(size_t)L.mesh * kLods + (size_t)lod].push_back(q);
        };
        if (shadow) {
            // The nearest map can show the middle level's cards; everything
            // else takes the coarse one.
            const int lod = (!lamp && dist < L.l0 * 1.1f) ? 1 : 2;
            add(L.tiny ? std::max(lod, 1) : lod, 1.0f);
            continue;
        }
        const bool hasImp = mesh.impostor >= 0;
        const float edge[4] = { L.l0, L.l1, hasImp ? L.l2 : 1.0e6f, L.end };
        int lod = 0;
        while (lod < 3 && dist > edge[lod] + L.band * 0.5f) ++lod;
        if (lod == 3 && !hasImp) lod = 2;
        // Between two levels both are drawn, each keeping the other's holes.
        if (lod < 3) {
            const float e = edge[lod];
            const float t = (dist - (e - L.band * 0.5f)) / L.band;
            if (t > 0.0f && !(lod == 2 && !hasImp)) {
                const float f = saturate(t);
                if (f < 0.999f) add(lod, 1.0f - f);
                add(lod + 1, -std::max(1.0f - f, 1.0e-3f));
                continue;
            }
        }
        const float out = saturate((L.end + L.band - dist) / std::max(L.band * 2.0f, 0.1f));
        add(lod, out);
    }

    m_packed.clear();
    m_runs.clear();
    for (const std::vector<Instance>& l : m_lists) {
        m_runs.push_back(Run{ (uint32_t)m_packed.size(), (uint32_t)l.size() });
        m_packed.insert(m_packed.end(), l.begin(), l.end());
    }
}

// To a ray a tree stands still but for the lean of its trunk: the swing of the
// blades is a vertex shader's, and following it would mean a structure per tree
// rebuilt every frame. rt_scene.hlsli leaves the first span of a ray to that.
void CityTrees::addRays(Renderer& r, const Vegetation& plants, const Vec3& viewPos) const {
    gpu::RayDraw d;
    d.vb = m_vb; d.ib = m_ib; d.stride = kVertexSize;
    d.rec.format = (uint32_t)gpu::RayFormat::Tree;
    for (int i = 0; i < plants.count(); ++i) {
        const Plant& p = plants.at(i);
        const Look& L = m_looks[(size_t)i];
        if (L.mesh < 0) continue;
        const float dist = lengthXZ(p.base - viewPos);
        if (dist > std::min(L.end, L.tiny ? 25.0f : 220.0f)) continue;
        if (!r.visible(Vec3(p.base.x, p.base.y + L.height * 0.5f, p.base.z), L.radius + L.height * 0.5f)) continue;
        const int lod = dist < L.l0 ? 0 : dist < L.l1 ? 1 : 2;
        const float s = std::sin(L.yaw), c = std::cos(L.yaw), b = p.sway.bend() * L.bendScale * 0.6f;
        const Vec3 ax = p.sway.axis();
        const float at[12] = { L.sxz * c, ax.x * b * L.sy, L.sxz * s, p.base.x,
                               0, L.sy, 0, p.base.y,
                               -L.sxz * s, ax.z * b * L.sy, L.sxz * c, p.base.z };
        memcpy(d.world, at, sizeof(at));
        const auto& m = m_meshes[(size_t)L.mesh].lod[lod];
        d.rec.flags = 0; d.rec.tex[0] = r.rayTexture(m_tex[0]->srv());
        d.first = m.barkI; d.count = m.barkN; d.mask = gpu::RayMaskWorld;
        if (d.count) r.addRay(d);
        d.rec.flags = gpu::RayLeaf | gpu::RayCut; d.rec.tex[0] = r.rayTexture(m_tex[3]->srv());
        const Season when = (size_t)i < m_seasons.size() ? m_seasons[(size_t)i] : Season();
        if (when.full < 0.3f) continue;                 // a ray would meet every leaf that has fallen
        const Vec3 one = inOne(L, when, m_numbered);
        d.rec.tint[0] = one.x; d.rec.tint[1] = one.y; d.rec.tint[2] = one.z;
        d.first = m.leafI; d.count = m.leafN; d.mask = gpu::RayMaskCut;
        if (d.count) r.addRay(d);
    }
}

Vec3 CityTrees::inOne(const Look& l, const Season& s, bool numbered) {
    if (!numbered || l.kind < 0) return l.leaf * s.tint;
    const TreeFall& f = treeFall((TreeKind)l.kind);
    // against a green leaf of that brightness
    const Vec3 to(f.main.x / (0.90f * f.green), f.main.y / (1.35f * f.green), f.main.z / (0.25f * f.green));
    return l.leaf * lerp(s.green, to, saturate(s.turned * 1.6f));
}

bool CityTrees::bind(Renderer& r, int program, const std::vector<Instance>& who, float phase, float fadeFrom, float fadeTo) {
    if (!r.bindProgram(program)) return false;
    gpu::Device* dev = r.device();
    TreeConstants c = {};
    c.samples = (float)r.postfx().sampleCount();
    c.phase = r.post().taa ? phase : 0.0f;
    c.fadeFrom = fadeFrom; c.fadeTo = fadeTo;
    for (int k = 0; k < (int)TreeKind::Count; ++k) {
        const TreeFall& f = treeFall((TreeKind)k);
        const Vec3 all[3] = { f.early, f.main, f.late };
        for (int i = 0; i < 3; ++i) { float* q = c.fall[k * 3 + i]; q[0] = all[i].x; q[1] = all[i].y; q[2] = all[i].z; q[3] = f.green; }
    }
    m_cb->update(&c, sizeof(c));
    dev->setCB(11, m_cb);
    for (int i = 0; i < 9; ++i) dev->setTexture(10 + i, m_tex[i]->srv());
    dev->setSampler(4, m_wrap);
    dev->setSampler(5, m_clamp);
    if (!who.empty()) dev->setInstanceData(who.data(), who.size() * sizeof(Instance), sizeof(Instance));
    return true;
}

void CityTrees::drawLying(Renderer& r, const std::vector<Lying>& all, float fadeFrom, float fadeTo) {
    if (!ready() || !m_numbered || all.empty() || hidden) return;
    const RenderPass pass = r.pass();
    if (pass != RenderPass::Prepass && pass != RenderPass::Scene) return;
    // One tree of no size at the origin: the vertices are in the world already. The scene
    // must dither as the prepass did, so the phase turns with the scene, once it is over.
    static const std::vector<Instance> one = [] {
        Instance i = {};
        i.sy = i.sxz = i.cosY = i.height = i.fade = 1.0f;
        i.leaf[0] = i.leaf[1] = i.leaf[2] = 1.0f;
        return std::vector<Instance>{ i };
    }();
    if (!bind(r, m_leaf, one, (float)(m_lyingFrame & 63u), fadeFrom, fadeTo)) return;
    for (const Lying& l : all) {
        r.device()->setVertexBuffer(l.vb, kVertexSize);
        r.device()->setIndexBuffer(l.ib);
        r.device()->drawIndexedInstanced(l.count, 1, 0, 0, 0);
    }
    r.endProgram();
}

void CityTrees::draw(Renderer& r, const Vegetation& plants, const Vec3& viewPos) {
    if (!ready() || hidden) return;
    const RenderPass pass = r.pass();
    if (pass == RenderPass::Rays) { buildLooks(plants); addRays(r, plants, viewPos); return; }
    const bool camera = pass == RenderPass::Prepass || pass == RenderPass::Scene;
    if (pass == RenderPass::Scene) ++m_lyingFrame;
    buildLooks(plants);
    // The scene repeats the prepass exactly: the same list and the same dither.
    if (pass != RenderPass::Scene || !m_shared) {
        gather(r, plants, viewPos);
        if (camera) ++m_frame;
    }
    m_shared = pass == RenderPass::Prepass;
    if (m_packed.empty()) return;

    gpu::Device* dev = r.device();
    Stats st;
    bool bound = false;
    const std::vector<Instance> none;
    auto bindOwn = [&](int program) {
        if (!bind(r, program, bound ? none : m_packed, (float)(m_frame & 63u), 0.0f, 0.0f)) return false;
        dev->setVertexBuffer(m_vb, kVertexSize);
        dev->setIndexBuffer(m_ib);
        bound = true;
        return true;
    };
    auto submit = [&](uint32_t n, uint32_t first, const Run& run) {
        dev->drawIndexedInstanced(n, run.count, first, 0, run.first);
        ++st.draws;
        st.triangles += (uint64_t)(n / 3) * run.count;
    };
    for (int part = 0; part < 2; ++part) {
        if (!bindOwn(part ? m_leaf : m_bark)) break;
        for (size_t k = 0; k < m_meshes.size(); ++k) for (int lod = 0; lod < 3; ++lod) {
            const Run& run = m_runs[k * kLods + (size_t)lod];
            const auto& L = m_meshes[k].lod[lod];
            const uint32_t n = part ? L.leafN : L.barkN;
            if (run.count && n) submit(n, part ? L.leafI : L.barkI, run);
        }
    }
    if (camera && bindOwn(m_card))
        for (size_t k = 0; k < m_meshes.size(); ++k)
            if (m_runs[k * kLods + 3].count) submit(6, m_cardIndex, m_runs[k * kLods + 3]);
    r.endProgram();
    st.instances = (uint32_t)m_packed.size();
    if (pass == RenderPass::Scene) m_stats = st;
}

} // namespace pm
