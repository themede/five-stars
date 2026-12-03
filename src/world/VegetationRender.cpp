// =============================================================================
//  VegetationRender.cpp - what the plants look like.
//
//  Separate from Vegetation.cpp so a headless test can grow a field, hang it
//  on the wind and measure the lean without linking D3D.
//
//  Nothing is modelled here. tools/city_trees grows the plants and paints their
//  bark and leaves offline; this file loads the result (assets/city/trees),
//  decides which of the meshes every Plant wears, and draws them instanced:
//
//    * a Plant stays exactly what the simulation knows - a spot, a height, a
//      radius and a Sway. The mesh, its size and its colour are derived from
//      that and from a hash of the spot, so they are stable and cost no state.
//    * one vertex buffer and one index buffer hold every mesh and every level,
//      so a pass is a short list of instanced draws with nothing rebound.
//    * levels cross-fade through a dither that the prepass and the scene share;
//      shadows take the coarse level and a plain alpha test.
//    * leaves are cut out in the prepass only. The scene pass shades what the
//      depth buffer kept (EQUAL), see shaders/tree.hlsl.
// =============================================================================
#include "Vegetation.h"
#include "Water.h"
#include "Sidewalks.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <type_traits>

namespace pm {

namespace {

template <class T> void drop(T*& p) { if (p) { p->Release(); p = nullptr; } }

// ---------------------------------------------------------------- the files --
enum Group { gPlane = 0, gElm, gLocust, gGinkgo, gHedge, gBush, gTuft, gFlower, gBeach, gReed, gGroups };

#pragma pack(push, 1)
struct LodRec  { uint32_t barkI, barkN, leafI, leafN; };
struct MeshRec { char name[16]; uint32_t group; int32_t impostor; float height, radius, trunk, impSize; LodRec lod[3]; };
#pragma pack(pop)
constexpr uint32_t kVertexSize = 36;

// One plant of one draw. Matches TEXCOORD4..8 in tree.hlsl.
struct Inst {
    float base[3], sy;
    float sinY, cosY, sxz, height;
    float bendX, bendZ, wind, seed;
    float tint[3], fade;
    float leaf[3], pad;
};

// What a Plant looks like. Derived once; the simulation never sees it.
struct Look {
    int   mesh = -1;
    float sxz = 1.0f, sy = 1.0f;
    float seed = 0.0f;
    float bendScale = 1.0f;
    Vec3  tint = Vec3(1, 1, 1);
    Vec3  leaf = Vec3(1, 1, 1);
    float yaw = 0.0f;
    float radius = 1.0f, height = 1.0f;      // metres, for culling
    float l0 = 16.0f, l1 = 38.0f, l2 = 70.0f, end = 90.0f, band = 3.0f;
    bool  tree = false, tiny = false;
};

constexpr int kLods = 4;                     // three meshes and the impostor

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

// The matrix the current pass projects with, if this renderer says. Found by
// the shape of the class so this file builds against either.
template <class R>
auto passMatrix(const R& r, Mat4& out, int) -> decltype(r.passViewProj(), bool()) { out = r.passViewProj(); return true; }
template <class R>
bool passMatrix(const R&, Mat4&, long) { return false; }

struct Frustum {
    bool  on = false, lamp = false;
    float plane[5][4];                       // left right bottom top near
    float metresPerTexel = 0.0f;             // for an orthographic pass

    void from(const Mat4& m) {
        on = true;
        // Row vectors: the clip coordinates are dots with the columns.
        auto col = [&](int c, int k) { return m.m[k][c]; };
        for (int k = 0; k < 4; ++k) {
            plane[0][k] = col(3, k) + col(0, k);
            plane[1][k] = col(3, k) - col(0, k);
            plane[2][k] = col(3, k) + col(1, k);
            plane[3][k] = col(3, k) - col(1, k);
            plane[4][k] = col(2, k);
        }
        for (auto& p : plane) {
            const float l = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
            if (l > 1e-12f) for (float& v : p) v /= l;
        }
        const float w = std::fabs(m.m[0][3]) + std::fabs(m.m[1][3]) + std::fabs(m.m[2][3]);
        lamp = w > 1e-5f;
        const float sx = std::sqrt(sq(m.m[0][0]) + sq(m.m[1][0]) + sq(m.m[2][0]));
        metresPerTexel = (sx > 1e-9f) ? 2.0f / sx / (float)kShadowSize : 0.0f;
    }
    // An upright capsule of a sphere pair is more than this needs: one sphere.
    bool sees(const Vec3& c, float r, bool nearToo) const {
        if (!on) return true;
        for (int i = 0; i < (nearToo ? 5 : 4); ++i)
            if (plane[i][0] * c.x + plane[i][1] * c.y + plane[i][2] * c.z + plane[i][3] < -r) return false;
        return true;
    }
};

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

} // namespace

// ---------------------------------------------------------------------------
struct Vegetation::Draw {
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ib = nullptr;
    ID3D11Buffer* inst = nullptr;
    ID3D11Buffer* cb = nullptr;
    uint32_t      instCap = 0;
    ID3D11Texture2D*          tex[9] = {};
    ID3D11ShaderResourceView* srv[9] = {};
    ID3D11SamplerState*       samp[2] = {};
    ID3D11RasterizerState*    rsTwoSided = nullptr;
    ID3D11RasterizerState*    rsBack = nullptr;
    ID3D11DepthStencilState*  dsEqual = nullptr;
    GpuProgram preBark, preLeaf, shadowBark, shadowLeaf, bark, leaf, preImp, imp;
    bool ready = false;

    std::vector<MeshRec> meshes;
    std::vector<int> byGroup[gGroups];
    std::vector<Look> looks, streetLooks;
    size_t lookedAt = (size_t)-1, streetLookedAt = (size_t)-1;

    // Per-pass lists, kept as members so a frame allocates nothing.
    struct Bucket { uint32_t first = 0, count = 0; };
    std::vector<std::vector<Inst>> lists;    // mesh * kLods
    std::vector<Bucket> buckets;
    std::vector<Inst> packed;
    bool sceneListsFresh = false;
    uint32_t frame = 0;
    VegetationStats stats;

    void release() {
        drop(vb); drop(ib); drop(inst); drop(cb);
        for (auto& t : tex) drop(t);
        for (auto& s : srv) drop(s);
        for (auto& s : samp) drop(s);
        drop(rsTwoSided); drop(rsBack); drop(dsEqual);
        preBark.release(); preLeaf.release(); shadowBark.release(); shadowLeaf.release();
        bark.release(); leaf.release(); preImp.release(); imp.release();
        instCap = 0;
        ready = false;
        lookedAt = streetLookedAt = (size_t)-1;
    }

    bool compile(ID3D11Device* dev, const std::wstring& dir, std::string& err);
    bool loadTextures(ID3D11Device* dev, const std::string& path, int from, std::string& err);
    bool loadMeshes(ID3D11Device* dev, const std::string& path, std::string& err);
    bool createStates(ID3D11Device* dev);
    bool uploadInstances(ID3D11Device* dev, ID3D11DeviceContext* ctx);
};

bool Vegetation::Draw::compile(ID3D11Device* dev, const std::wstring& dir, std::string& err) {
    static const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",   0, DXGI_FORMAT_R8G8B8A8_SNORM,     0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TANGENT",  0, DXGI_FORMAT_R8G8B8A8_SNORM,     0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 1, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 28, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 2, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 4, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 5, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 6, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 7, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 8, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
    const D3D11_INPUT_ELEMENT_DESC* instLayout = layout + 6;
    const std::wstring path = dir + L"tree.hlsl";
    GpuProgram p[8];
    struct Want { const char *vs, *ps; bool imp; };
    static const Want want[8] = {
        { "VSMain", "PSPreBark", false },     { "VSMain", "PSPreLeaf", false },
        { "VSShadow", "PSShadowBark", false }, { "VSShadow", "PSShadowLeaf", false },
        { "VSMain", "PSBark", false },        { "VSMain", "PSLeaf", false },
        { "VSImpostor", "PSPreImpostor", true }, { "VSImpostor", "PSImpostor", true },
    };
    // Eight programs, several of them with the whole lighting model inside: one
    // after another that is seconds of start-up, and they share nothing.
    std::string errs[8];
    bool ok[8] = {};
    {
        std::vector<std::thread> jobs;
        for (int i = 0; i < 8; ++i)
            jobs.emplace_back([&, i] {
                ok[i] = compileGpuProgram(dev, path, want[i].vs, want[i].ps, want[i].imp ? instLayout : layout,
                                          want[i].imp ? 5u : 11u, p[i], errs[i]);
            });
        for (std::thread& t : jobs) t.join();
    }
    for (int i = 0; i < 8; ++i) {
        if (ok[i]) continue;
        err = errs[i];
        for (GpuProgram& q : p) q.release();
        return false;
    }
    GpuProgram* dst[8] = { &preBark, &preLeaf, &shadowBark, &shadowLeaf, &bark, &leaf, &preImp, &imp };
    for (int i = 0; i < 8; ++i) { dst[i]->release(); *dst[i] = p[i]; }
    return true;
}

// Block compressed arrays, every mip already built with its coverage kept, so
// loading is one read and one upload.
bool Vegetation::Draw::loadTextures(ID3D11Device* dev, const std::string& path, int from, std::string& err) {
    std::vector<uint8_t> f;
    if (!readFile(path, f) || f.size() < 16) { err = "cannot read " + path; return false; }
    uint32_t hd[4];
    std::memcpy(hd, f.data(), 16);
    if (hd[0] != 0x58544D50u || hd[1] != 1u || hd[2] > 6u) { err = path + ": not a texture pack"; return false; }
    size_t rec = 16, at = 16 + (size_t)hd[2] * 32;
    for (uint32_t t = 0; t < hd[2]; ++t, rec += 32) {
        if (rec + 32 > f.size()) { err = path + ": truncated"; return false; }
        uint32_t q[8];
        std::memcpy(q, f.data() + rec, 32);
        const DXGI_FORMAT fmt = (DXGI_FORMAT)q[0];
        const uint32_t w = q[1], h = q[2], mips = q[3], slices = q[4], bytes = q[5];
        const uint32_t block = (fmt == DXGI_FORMAT_BC1_UNORM || fmt == DXGI_FORMAT_BC1_UNORM_SRGB) ? 8u : 16u;
        if (at + bytes > f.size() || !mips || !slices || from + (int)t >= 9) { err = path + ": truncated"; return false; }
        std::vector<D3D11_SUBRESOURCE_DATA> sub;
        sub.reserve((size_t)mips * slices);
        size_t o = at;
        for (uint32_t s = 0; s < slices; ++s) {
            uint32_t mw = w, mh = h;
            for (uint32_t m = 0; m < mips; ++m) {
                const uint32_t bw = std::max(1u, (mw + 3) / 4), bh = std::max(1u, (mh + 3) / 4);
                D3D11_SUBRESOURCE_DATA sd = {};
                sd.pSysMem = f.data() + o;
                sd.SysMemPitch = bw * block;
                sub.push_back(sd);
                o += (size_t)bw * bh * block;
                mw = std::max(1u, mw / 2); mh = std::max(1u, mh / 2);
            }
        }
        if (o != at + bytes) { err = path + ": size mismatch"; return false; }
        at = o;
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = w; td.Height = h; td.MipLevels = mips; td.ArraySize = slices;
        td.Format = fmt; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SHADER_RESOURCE_VIEW_DESC vd = {};
        vd.Format = fmt; vd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        vd.Texture2DArray.MipLevels = mips; vd.Texture2DArray.ArraySize = slices;
        const int k = from + (int)t;
        drop(tex[k]); drop(srv[k]);
        if (FAILED(dev->CreateTexture2D(&td, sub.data(), &tex[k])) ||
            FAILED(dev->CreateShaderResourceView(tex[k], &vd, &srv[k]))) {
            err = path + ": GPU upload failed";
            return false;
        }
    }
    return true;
}

bool Vegetation::Draw::loadMeshes(ID3D11Device* dev, const std::string& path, std::string& err) {
    std::vector<uint8_t> f;
    if (!readFile(path, f) || f.size() < 32) { err = "cannot read " + path; return false; }
    uint32_t hd[8];
    std::memcpy(hd, f.data(), 32);
    const size_t need = 32 + (size_t)hd[2] * sizeof(MeshRec) + (size_t)hd[3] * kVertexSize + (size_t)hd[4] * 4;
    if (hd[0] != 0x4D544D50u || hd[1] != 1u || hd[5] != kVertexSize || need != f.size()) {
        err = path + ": wrong format";
        return false;
    }
    meshes.resize(hd[2]);
    std::memcpy(meshes.data(), f.data() + 32, (size_t)hd[2] * sizeof(MeshRec));
    for (auto& g : byGroup) g.clear();
    for (int i = 0; i < (int)meshes.size(); ++i)
        if (meshes[(size_t)i].group < gGroups) byGroup[meshes[(size_t)i].group].push_back(i);

    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    D3D11_SUBRESOURCE_DATA sd = {};
    drop(vb); drop(ib);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.ByteWidth = hd[3] * kVertexSize;
    sd.pSysMem = f.data() + 32 + (size_t)hd[2] * sizeof(MeshRec);
    if (FAILED(dev->CreateBuffer(&bd, &sd, &vb))) { err = "vegetation vertex buffer"; return false; }
    bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    bd.ByteWidth = hd[4] * 4;
    sd.pSysMem = f.data() + 32 + (size_t)hd[2] * sizeof(MeshRec) + (size_t)hd[3] * kVertexSize;
    if (FAILED(dev->CreateBuffer(&bd, &sd, &ib))) { err = "vegetation index buffer"; return false; }
    return true;
}

bool Vegetation::Draw::createStates(ID3D11Device* dev) {
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_ANISOTROPIC;
    sd.MaxAnisotropy = 8;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    // TAA resolves a little more than one pixel's worth of texture.
    sd.MipLODBias = -0.4f;
    if (FAILED(dev->CreateSamplerState(&sd, &samp[0]))) return false;
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    if (FAILED(dev->CreateSamplerState(&sd, &samp[1]))) return false;

    D3D11_RASTERIZER_DESC rd = {};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    rd.MultisampleEnable = TRUE;
    if (FAILED(dev->CreateRasterizerState(&rd, &rsTwoSided))) return false;
    rd.CullMode = D3D11_CULL_BACK;
    if (FAILED(dev->CreateRasterizerState(&rd, &rsBack))) return false;

    D3D11_DEPTH_STENCIL_DESC dd = {};
    dd.DepthEnable = TRUE;
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = D3D11_COMPARISON_EQUAL;
    if (FAILED(dev->CreateDepthStencilState(&dd, &dsEqual))) return false;

    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = 32;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    return SUCCEEDED(dev->CreateBuffer(&bd, nullptr, &cb));
}

bool Vegetation::Draw::uploadInstances(ID3D11Device* dev, ID3D11DeviceContext* ctx) {
    const uint32_t need = (uint32_t)packed.size();
    if (!need) return false;
    if (need > instCap) {
        drop(inst);
        instCap = need + 512;
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = instCap * (UINT)sizeof(Inst);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(dev->CreateBuffer(&bd, nullptr, &inst))) { instCap = 0; return false; }
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (FAILED(ctx->Map(inst, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) return false;
    std::memcpy(ms.pData, packed.data(), packed.size() * sizeof(Inst));
    ctx->Unmap(inst, 0);
    return true;
}

// ---------------------------------------------------------------------------
Vegetation::~Vegetation() {
    releaseMeshes();
    delete m_draw;
    m_draw = nullptr;
}

bool Vegetation::createMeshes(Renderer& r) {
    if (!m_draw) m_draw = new Draw();
    m_draw->release();
    m_error.clear();

    std::string root = m_assetRoot;
    if (root.empty()) {
        // The working directory first (that is how the game is started), then
        // the folder the shaders were found beside.
        root = "assets/city/trees/";
        FILE* f = nullptr;
        if (fopen_s(&f, (root + "trees.pmtm").c_str(), "rb") != 0 || !f) {
            const std::wstring& sh = r.shaderDir();
            std::string s(sh.size(), '?');
            for (size_t i = 0; i < sh.size(); ++i) s[i] = (sh[i] < 128) ? (char)sh[i] : '?';
            root = s + "../assets/city/trees/";
        } else {
            std::fclose(f);
        }
    }
    ID3D11Device* dev = r.device();
    const bool ok = m_draw->createStates(dev) &&
                    m_draw->loadMeshes(dev, root + "trees.pmtm", m_error) &&
                    m_draw->loadTextures(dev, root + "trees.pmtx", 0, m_error) &&
                    m_draw->loadTextures(dev, root + "trees_imp.pmtx", 6, m_error) &&
                    m_draw->compile(dev, r.shaderDir(), m_error);
    m_draw->ready = ok;
    if (!ok) {
        // A town without trees is a better answer than no town.
        OutputDebugStringA(("[vegetation] " + m_error + "\n").c_str());
        std::fprintf(stderr, "[vegetation] %s\n", m_error.c_str());
    }
    return true;
}

bool Vegetation::reloadShaders(Renderer& r) {
    if (!m_draw || !m_draw->vb) return true;
    const bool ok = m_draw->compile(r.device(), r.shaderDir(), m_error);
    if (ok) m_draw->ready = true;
    return ok;
}

void Vegetation::releaseMeshes() {
    if (m_draw) m_draw->release();
}

const VegetationStats& Vegetation::stats() const {
    static const VegetationStats none;
    return m_draw ? m_draw->stats : none;
}

int Vegetation::addStreetTree(const Vec3& at, float yaw) {
    Plant p;
    p.kind = PlantKind::Sapling;
    p.base = at;
    p.yaw = yaw;
    const uint32_t h = hash2(at.x, at.z);
    p.height = 1.9f + 0.6f * unit(h, 1);
    p.radius = 0.40f;
    p.sway.init(plantSway(PlantKind::Sapling), h | 1u);
    m_street.push_back(p);
    return (int)m_street.size() - 1;
}

// ---------------------------------------------------------------------------
//  What each plant wears.
// ---------------------------------------------------------------------------
namespace {

int pick(const std::vector<int>& g, float u) {
    if (g.empty()) return -1;
    return g[(size_t)std::min((int)(u * (float)g.size()), (int)g.size() - 1)];
}

} // namespace

void Vegetation::buildLooks() const {
    Draw& d = *m_draw;

    auto finish = [&](Look& L, const Plant& p) {
        const MeshRec& m = d.meshes[(size_t)L.mesh];
        L.height = m.height * L.sy;
        L.radius = std::max(m.radius * L.sxz, 0.2f);
        (void)p;
    };

    auto young = [&](const Plant& p, bool grille) {
        Look L;
        const uint32_t h = hash2(p.base.x, p.base.z);
        const std::vector<int>& g = d.byGroup[gGinkgo];
        if (g.empty()) return L;
        // the second half of the group stands in a grille
        const int n = (int)g.size(), half = n / 2;
        const int k = (int)(unit(h, 2) * (float)half * 0.999f);
        L.mesh = g[(size_t)((grille ? half : 0) + std::min(k, half - 1))];
        L.tree = true;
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

    if (d.lookedAt != m_plants.size()) {
        d.lookedAt = m_plants.size();
        d.looks.assign(m_plants.size(), Look());
        for (size_t i = 0; i < m_plants.size(); ++i) {
            const Plant& p = m_plants[i];
            const uint32_t h = hash2(p.base.x, p.base.z);
            Look L;
            L.seed = unit(h, 1);
            L.yaw = p.yaw;
            switch (p.kind) {
            case PlantKind::Sapling:
                if (p.height < 3.2f) {
                    bool grille = false;
                    if (m_walk && m_walk->valid())
                        grille = lengthXZ(m_walk->nearestPavement(p.base) - p.base) < 2.0f;
                    L = young(p, grille);
                } else {
                    const float u = unit(h, 2);
                    const int grp = u < 0.46f ? gPlane : u < 0.74f ? gElm : gLocust;
                    L.mesh = pick(d.byGroup[grp], unit(h, 3));
                    if (L.mesh < 0) break;
                    const MeshRec& m = d.meshes[(size_t)L.mesh];
                    // The plant is a lever arm for the wind, a few metres long;
                    // the tree on that spot is a grown one.
                    float tall = clampf(p.height * 2.35f, 9.0f, 12.6f) * (0.95f + 0.12f * unit(h, 4));
                    if (grp == gLocust) tall *= 0.88f;
                    L.sy = tall / m.height;
                    L.sxz = L.sy * (0.94f + 0.12f * unit(h, 5));
                    // A crown does not grow through a wall.
                    for (const KeepOut& k : m_keep) {
                        if (k.center.y + k.half.y < 3.0f) continue;
                        const float dx = std::max(std::fabs(p.base.x - k.center.x) - k.half.x, 0.0f);
                        const float dz = std::max(std::fabs(p.base.z - k.center.z) - k.half.z, 0.0f);
                        const float room = std::sqrt(dx * dx + dz * dz) + 0.35f;
                        L.sxz = std::min(L.sxz, std::max(room / m.radius, 0.45f));
                    }
                    L.sy = std::min(L.sy, L.sxz * 1.35f);
                    L.tree = true;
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
                for (size_t j = 0; j < m_plants.size() && !row; ++j) {
                    if (j == i || m_plants[j].kind != PlantKind::Hedge) continue;
                    const Vec3 to = m_plants[j].base - p.base;
                    row = to.x * to.x + to.z * to.z < 1.05f;
                }
                if (row) {
                    L.mesh = pick(d.byGroup[gHedge], unit(h, 3));
                    L.sxz = clampf(2.0f * p.radius / 0.84f, 0.92f, 1.25f);
                    L.sy = p.height;
                    L.bendScale = 0.30f;
                } else {
                    const std::vector<int>& g = d.byGroup[gBush];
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
                L.l0 = 10.0f; L.l1 = 24.0f; L.l2 = 1.0e6f; L.end = std::max(settings.drawRange, 88.0f) + 20.0f; L.band = 2.0f;
                break;
            }
            case PlantKind::Reed:
                L.mesh = pick(d.byGroup[gReed], unit(h, 3));
                L.sy = p.height * 1.5f;
                L.sxz = L.sy * (0.8f + 0.4f * unit(h, 4));
                L.bendScale = 0.9f;
                L.tiny = true;
                L.l0 = 9.0f; L.l1 = 22.0f; L.l2 = 1.0e6f; L.end = settings.drawRange; L.band = 2.0f;
                break;
            default: {
                const bool shore = m_water && m_water->shoreDistance(p.base.x, p.base.z) > -9.0f &&
                                   m_water->bedHeight(p.base.x, p.base.z) < 0.02f;
                // The beds round the fountain and along the walks are planted at
                // two exact sizes; everything else seeded itself.
                const bool bed = (std::fabs(p.height - 0.40f) < 1e-4f && std::fabs(p.radius - 0.16f) < 1e-4f) ||
                                 (std::fabs(p.height - 0.38f) < 1e-4f && std::fabs(p.radius - 0.14f) < 1e-4f);
                const float u = unit(h, 2);
                if (bed) {
                    const std::vector<int>& g = d.byGroup[gFlower];
                    // neighbours along a bed share a planting more often than not
                    const uint32_t hb = hash2(std::floor(p.base.x / 7.0f), std::floor(p.base.z / 7.0f));
                    L.mesh = pick(g, u < 0.6f ? unit(hb, 3) : unit(h, 3));
                    L.sxz = 1.10f + 0.20f * unit(h, 4);
                    L.sy = 1.0f;
                    L.bendScale = 0.35f;
                } else if (shore) {
                    L.mesh = pick(d.byGroup[gBeach], unit(h, 3));
                    L.sy = p.height * 1.9f;
                    L.sxz = L.sy * 1.1f;
                    L.bendScale = 0.75f;
                } else if (u < 0.80f) {
                    L.mesh = pick(d.byGroup[gTuft], unit(h, 3));
                    L.sy = p.height * 1.05f;
                    L.sxz = std::max(L.sy, 0.34f);
                    L.bendScale = 0.75f;
                } else {
                    const std::vector<int>& g = d.byGroup[gFlower];
                    L.mesh = g.empty() ? -1 : g[(size_t)(unit(h, 3) < 0.6f ? std::min(1, (int)g.size() - 1) : std::min(4, (int)g.size() - 1))];
                    L.sxz = 0.50f + 0.15f * unit(h, 4);
                    L.sy = 0.85f;
                    L.bendScale = 0.5f;
                }
                static const Vec3 petal[7] = { Vec3(0.80f, 0.16f, 0.13f), Vec3(0.96f, 0.78f, 0.20f), Vec3(0.78f, 0.22f, 0.46f),
                                               Vec3(0.97f, 0.94f, 0.88f), Vec3(0.95f, 0.52f, 0.26f), Vec3(0.55f, 0.38f, 0.78f), Vec3(0.42f, 0.46f, 0.88f) };
                int pal = (int)(unit(h, 6) * 4.99f);
                if (L.mesh >= 0) {
                    const char* nm = d.meshes[(size_t)L.mesh].name;
                    if (!std::strcmp(nm, "lavender")) pal = 5;
                    else if (!std::strcmp(nm, "daisies")) pal = 3;
                    else if (!std::strcmp(nm, "pansies")) pal = unit(h, 6) < 0.5f ? 5 : 1;
                    else if (!std::strcmp(nm, "cosmos")) pal = unit(h, 6) < 0.6f ? 2 : 3;
                }
                L.tint = petal[pal];
                L.leaf = Vec3(0.88f + 0.26f * unit(h, 8), 0.92f + 0.14f * unit(h, 9), 0.92f);
                L.tiny = true;
                L.l0 = 8.0f; L.l1 = 20.0f; L.l2 = 1.0e6f; L.end = settings.drawRange * 0.85f; L.band = 2.0f;
                break;
            }
            }
            if (L.mesh >= 0) finish(L, p);
            d.looks[i] = L;
        }
    }
    if (d.streetLookedAt != m_street.size()) {
        d.streetLookedAt = m_street.size();
        d.streetLooks.assign(m_street.size(), Look());
        for (size_t i = 0; i < m_street.size(); ++i) {
            Look L = young(m_street[i], true);
            if (L.mesh >= 0) finish(L, m_street[i]);
            d.streetLooks[i] = L;
        }
    }
}

// ---------------------------------------------------------------------------
void Vegetation::draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const {
    if (!m_draw || !m_draw->ready) return;
    Draw& d = *m_draw;
    ID3D11DeviceContext* ctx = r.context();
    const bool prepass = r.inDepthPrepass();
    const bool shadow = shadowPass && !prepass;
    const bool scene = !shadowPass;

    buildLooks();

    // ---- which of them, at which level -------------------------------------
    // The scene pass repeats the prepass exactly: same lists, same buffer.
    const bool reuse = scene && d.sceneListsFresh;
    if (!reuse) {
        Frustum fr;
        Mat4 m;
        if (passMatrix(r, m, 0)) fr.from(m);
        const bool skipTiny = shadow && fr.on && (fr.lamp || fr.metresPerTexel > 0.045f);

        const size_t nLists = d.meshes.size() * kLods;
        if (d.lists.size() != nLists) { d.lists.assign(nLists, {}); d.buckets.assign(nLists, Draw::Bucket()); }
        for (auto& l : d.lists) l.clear();

        auto submit = [&](const Plant& p, const Look& L) {
            if (L.mesh < 0) return;
            if (skipTiny && L.tiny) return;
            const float dx = p.base.x - viewPos.x, dz = p.base.z - viewPos.z;
            const float dist = std::sqrt(dx * dx + dz * dz);
            const float end = shadow ? std::min(L.end, L.tiny ? 34.0f : 150.0f) : L.end;
            if (dist > end + L.band) return;
            const Vec3 mid(p.base.x, p.base.y + L.height * 0.5f, p.base.z);
            const float rad = std::sqrt(sq(L.radius) + sq(L.height * 0.5f)) + L.height * 0.06f;
            // A caster behind the near plane of a sun map still casts into it.
            if (!fr.sees(mid, rad, !shadow || fr.lamp)) return;

            Inst in;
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
            in.wind = (dist < settings.updateRange) ? saturate(std::sqrt(pa * 1.63f) / 13.0f) : 0.0f;
            in.seed = L.seed;
            in.tint[0] = L.tint.x; in.tint[1] = L.tint.y; in.tint[2] = L.tint.z;
            in.leaf[0] = L.leaf.x; in.leaf[1] = L.leaf.y; in.leaf[2] = L.leaf.z;
            in.pad = 0.0f;

            const MeshRec& mesh = d.meshes[(size_t)L.mesh];
            auto add = [&](int lod, float fade) {
                in.fade = fade;
                Inst q = in;
                if (lod == 3) { q.tint[0] = (float)mesh.impostor; q.tint[1] = mesh.impSize; }
                d.lists[(size_t)L.mesh * kLods + (size_t)lod].push_back(q);
            };
            if (shadow) {
                // The nearest map can show the middle level's cards; everything
                // else takes the coarse one.
                const int lod = (!fr.lamp && dist < L.l0 * 1.1f) ? 1 : 2;
                add(L.tiny ? std::max(lod, 1) : lod, 1.0f);
                return;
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
                    return;
                }
            }
            const float out = saturate((L.end + L.band - dist) / std::max(L.band * 2.0f, 0.1f));
            add(lod, out);
        };

        for (size_t i = 0; i < m_plants.size(); ++i) submit(m_plants[i], d.looks[i]);
        for (size_t i = 0; i < m_street.size(); ++i) submit(m_street[i], d.streetLooks[i]);

        d.packed.clear();
        for (size_t k = 0; k < nLists; ++k) {
            d.buckets[k].first = (uint32_t)d.packed.size();
            d.buckets[k].count = (uint32_t)d.lists[k].size();
            d.packed.insert(d.packed.end(), d.lists[k].begin(), d.lists[k].end());
        }
        d.sceneListsFresh = prepass;
        if (!d.packed.empty() && !d.uploadInstances(r.device(), ctx)) return;
    } else {
        d.sceneListsFresh = false;
    }
    if (d.packed.empty()) return;

    // ---- state ---------------------------------------------------------------
    ID3D11RasterizerState* oldRS = nullptr;
    ID3D11DepthStencilState* oldDS = nullptr;
    UINT oldRef = 0;
    ctx->RSGetState(&oldRS);
    ctx->OMGetDepthStencilState(&oldDS, &oldRef);
    if (scene && reuse) ctx->OMSetDepthStencilState(d.dsEqual, 0);

    {
        if (prepass || (scene && !reuse)) ++d.frame;
        float c[8] = {};
        c[0] = (float)r.postfx().sampleCount();
        c[1] = r.post().taa ? (float)(d.frame & 63u) : 0.0f;
        c[2] = (scene && !reuse) ? 1.0f : 0.0f;
        D3D11_MAPPED_SUBRESOURCE ms;
        if (SUCCEEDED(ctx->Map(d.cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
            std::memcpy(ms.pData, c, sizeof(c));
            ctx->Unmap(d.cb, 0);
        }
        ctx->VSSetConstantBuffers(13, 1, &d.cb);
        ctx->PSSetConstantBuffers(13, 1, &d.cb);
    }
    ctx->PSSetShaderResources(50, 9, d.srv);
    ctx->PSSetSamplers(10, 2, d.samp);

    ID3D11Buffer* vbs[2] = { d.vb, d.inst };
    const UINT strides[2] = { kVertexSize, (UINT)sizeof(Inst) };
    const UINT offsets[2] = { 0, 0 };
    ctx->IASetVertexBuffers(0, 2, vbs, strides, offsets);
    ctx->IASetIndexBuffer(d.ib, DXGI_FORMAT_R32_UINT, 0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    VegetationStats st;
    const size_t nMesh = d.meshes.size();
    for (int part = 0; part < 2; ++part) {
        const GpuProgram& p = shadow ? (part ? d.shadowLeaf : d.shadowBark)
                            : prepass ? (part ? d.preLeaf : d.preBark)
                                      : (part ? d.leaf : d.bark);
        ctx->IASetInputLayout(p.il);
        ctx->VSSetShader(p.vs, nullptr, 0);
        // Solid wood needs no pixel shader in a shadow map.
        ctx->PSSetShader((shadow && !part) ? nullptr : p.ps, nullptr, 0);
        if (!shadow) ctx->RSSetState(part ? d.rsTwoSided : d.rsBack);
        for (size_t k = 0; k < nMesh; ++k) {
            for (int lod = 0; lod < 3; ++lod) {
                const Draw::Bucket& b = d.buckets[k * kLods + (size_t)lod];
                if (!b.count) continue;
                const LodRec& L = d.meshes[k].lod[lod];
                const uint32_t n = part ? L.leafN : L.barkN, at = part ? L.leafI : L.barkI;
                if (!n) continue;
                ctx->DrawIndexedInstanced(n, b.count, at, 0, b.first);
                ++st.draws;
                st.triangles += (uint64_t)(n / 3) * b.count;
                if (part) st.instances += b.count;
            }
        }
    }
    if (!shadow) {
        const GpuProgram& p = prepass ? d.preImp : d.imp;
        ctx->IASetInputLayout(p.il);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        ctx->VSSetShader(p.vs, nullptr, 0);
        ctx->PSSetShader(p.ps, nullptr, 0);
        ctx->RSSetState(d.rsTwoSided);
        for (size_t k = 0; k < nMesh; ++k) {
            const Draw::Bucket& b = d.buckets[k * kLods + 3];
            if (!b.count) continue;
            ctx->DrawInstanced(4, b.count, 0, b.first);
            ++st.draws;
            st.instances += b.count;
            st.triangles += 2u * b.count;
        }
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }
    if (scene) d.stats = st;

    ID3D11Buffer* none = nullptr;
    const UINT zero = 0;
    ctx->IASetVertexBuffers(1, 1, &none, &zero, &zero);
    ctx->RSSetState(oldRS);
    ctx->OMSetDepthStencilState(oldDS, oldRef);
    drop(oldRS);
    drop(oldDS);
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
