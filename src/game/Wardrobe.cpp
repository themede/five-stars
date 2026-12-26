#include "../anim/HelperBones.h"
#include "Wardrobe.h"
#include "../anim/Hands.h"
#include "../anim/Skeleton.h"
#include "../render/BlockCompress.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <windows.h>

namespace pm {
namespace {

template <class T> void drop(T*& p) { if (p) { p->release(); p = nullptr; } }

struct File {
    FILE* f = nullptr;
    explicit File(const std::string& p) { if (fopen_s(&f, p.c_str(), "rb") != 0) f = nullptr; }
    ~File() { if (f) fclose(f); }
    template <class T> bool get(T* d, size_t n) { return !n || fread(d, sizeof(T), n, f) == n; }
};

// The vertex the shader reads.
const gpu::VertexElement kLayout[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },      { "NORMAL", 0, VK_FORMAT_R16G16B16A16_SNORM, 12 },
    { "TANGENT", 0, VK_FORMAT_R8G8B8A8_SNORM, 20 },        { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT, 24 },
    { "BLENDINDICES", 0, VK_FORMAT_R8G8B8A8_UINT, 32 },    { "BLENDWEIGHT", 0, VK_FORMAT_R8G8B8A8_UNORM, 36 },
    { "TEXCOORD", 1, VK_FORMAT_R8G8B8A8_UNORM, 40 },       { "TEXCOORD", 2, VK_FORMAT_R8G8B8A8_UINT, 44 },
};

struct ClothCB { WearMatCB m[6]; float thread[4]; };

float linear(int c) { const float v = c / 255.f; return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); }
void colour(uint32_t rgb, float out[4]) { for (int k = 0; k < 3; ++k) out[k] = linear((rgb >> (16 - 8 * k)) & 255); }


} // namespace

int findWearItem(const char* id) {
    for (int i = 0; i < kWearItems; ++i) if (!strcmp(wearItem(i).id, id)) return i;
    return -1;
}

Outfit defaultOutfit(bool woman) {
    Outfit o; auto put = [&](const char* id, int dye) { const int i = findWearItem(id); if (i >= 0) { o.item[wearItem(i).slot] = (int16_t)i; o.dye[wearItem(i).slot] = (uint8_t)dye; } };
    if (woman) { put("tee_crew", 0); put("denim_jacket", 2); put("jeans_skinny", 3); put("canvas_low", 0); }
    else       { put("tee_crew", 2); put("bomber", 0); put("jeans_straight", 0); put("court", 0); put("watch_leather", 0); }
    return o;
}

std::vector<std::string> outfitLines(const Outfit& o) {
    std::vector<std::string> out;
    for (int s = 0; s < WS_COUNT; ++s) {
        const bool on = o.item[s] >= 0 && o.item[s] < kWearItems;
        out.push_back(std::string(kWearSlotKeys[s]) + " " + (on ? wearItem(o.item[s]).id : "none") + " " + std::to_string(on ? (int)o.dye[s] : 0));
    }
    return out;
}

Outfit outfitFromList(const char* text) {
    Outfit o; std::string all = text; all += ',';
    for (size_t a = 0, b; (b = all.find(',', a)) != std::string::npos; a = b + 1) {
        const std::string w = all.substr(a, b - a); const size_t c = w.find(':'); const int i = findWearItem(w.substr(0, c).c_str()); if (i < 0) continue;
        const int s = wearItem(i).slot; o.item[s] = (int16_t)i;
        o.dye[s] = (uint8_t)(c == std::string::npos ? 0 : std::max(0, std::min(std::atoi(w.c_str() + c + 1), wearItem(i).dyes.count - 1)));
    }
    return o;
}

bool readOutfitLine(const char* text, Outfit& o) {
    char slot[16] = {}, id[48] = {}; int dye = 0;
    if (sscanf_s(text, "%15s %47s %d", slot, (unsigned)sizeof(slot), id, (unsigned)sizeof(id), &dye) < 2) return false;
    for (int s = 0; s < WS_COUNT; ++s) {
        if (strcmp(slot, kWearSlotKeys[s]) != 0) continue;
        const int i = findWearItem(id);
        if (i >= 0 && wearItem(i).slot != s) return false;
        if (i < 0 && strcmp(id, "none") != 0) return false;            // an item this build does not have: keep the default
        o.item[s] = (int16_t)i;
        o.dye[s] = (uint8_t)(i >= 0 ? std::max(0, std::min(dye, wearItem(i).dyes.count - 1)) : 0);
        return true;
    }
    return false;
}

// -------------------------------------------------------------------- files ---

void Wardrobe::Garment::release() {
    for (int l = 0; l < kLods; ++l) { drop(vb[l]); drop(ib[l]); count[l] = 0; }
    drop(cb);
}


bool Wardrobe::load(Renderer& gfx, const std::string& dir, const std::string& who, const std::string& resident, std::string& error, const Wardrobe* fabricsOf, bool packed) {
    release(); error.clear(); m_dir = dir + "\\" + who;
    if (!m_bare.load(m_dir, resident, error)) { release(); return false; }
    SurfaceMaps maps; if (!findSurfaceMaps((GetFileAttributesA((m_dir + "\\body").c_str()) == INVALID_FILE_ATTRIBUTES ? resident : m_dir) + "\\body", maps, error)) { release(); return false; }
    maps.tilesPerMetre = -1; maps.packed = packed; if (!m_skinMaps.load(gfx.device(), gfx.context(), maps, error)) { release(); return false; }

    if (fabricsOf && fabricsOf->m_fabN) { m_fabN = fabricsOf->m_fabN; m_fabM = fabricsOf->m_fabM; m_lentFabrics = true; }
    else {
    std::vector<bc::Encoded> img; std::string fab = dir + "\\fabrics.bin";
    if (GetFileAttributesA(fab.c_str()) == INVALID_FILE_ATTRIBUTES) fab = dir + "\\..\\wardrobe\\fabrics.bin";       // the fabrics know nothing of the body
    if (!bc::readCache(fab, FAB_COUNT, img) || img.size() != (size_t)FAB_COUNT * 2) { error = "wardrobe: " + fab + " is missing or from another build"; release(); return false; }
    auto send = [&](size_t first, VkFormat f) { std::vector<bc::Mips> s; for (size_t k = first; k < first + FAB_COUNT; ++k) s.push_back(std::move(img[k].mips)); return bc::upload(gfx.device(), img[first].w, img[first].h, f, s, m_fabBytes); };
    m_fabN = send(0, VK_FORMAT_BC5_UNORM_BLOCK); m_fabM = send(FAB_COUNT, VK_FORMAT_BC7_UNORM_BLOCK);
    }
    if (!m_fabN || !m_fabM) { error = "wardrobe: fabrics did not reach the graphics card"; release(); return false; }
    gpu::SamplerDesc sd; sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT; sd.anisotropy = 8; m_samp = gfx.device()->sampler(sd);
    if (m_program < 0) {
        ShaderProgramDesc d; d.file = L"cloth.hlsl"; d.layout = kLayout; d.layoutCount = (uint32_t)(sizeof(kLayout) / sizeof(kLayout[0])); d.twoSided = true;
        m_program = gfx.registerProgram(d); if (m_program < 0) { error = gfx.lastError(); release(); return false; }
    }
    m_ready = true; m_worn = Outfit(); fit(gfx);
    return true;
}

void Wardrobe::release() {
    for (auto& g : m_on) g->release();
    m_on.clear();
    for (int l = 0; l < kLods; ++l) { m_skin[l].release(); m_head[l].release(); m_skin[l] = GpuMesh(); m_head[l] = GpuMesh(); m_tris[l] = 0; }
    m_ray.release(); m_ray = GpuMesh(); m_rayV.clear(); m_rayI.clear(); m_rayOf.clear();
    m_skinMaps.release(); if (m_lentFabrics) { m_fabN = m_fabM = nullptr; m_lentFabrics = false; } drop(m_fabN); drop(m_fabM); m_bare = WardBody();
    m_ready = m_hat = false; m_bytes = m_fabBytes = 0;
}

bool Wardrobe::wear(Renderer& gfx, const Outfit& o, std::string& error) {
    if (!m_ready) { error = "wardrobe: not loaded"; return false; }
    if (o == m_worn) return true;
    bool cut = false, ok = true;
    for (int s = 0; s < WS_COUNT; ++s) {
        if (o.item[s] == m_worn.item[s]) continue;
        cut = true;
        for (size_t k = 0; k < m_on.size(); ++k) if (m_on[k]->slot == s) { m_on[k]->release(); m_on.erase(m_on.begin() + k); break; }
        if (o.item[s] < 0 || o.item[s] >= kWearItems || wearItem(o.item[s]).slot != s) continue;
        auto g = std::make_unique<Garment>(); g->item = o.item[s]; g->slot = s; g->id = wearItem(o.item[s]).id;
        if (!g->data.read(m_dir + "\\" + g->id + ".cloth", error) || (g->data.head.cells && g->data.head.cells != (uint32_t)m_bare.cells.size())) { if (error.empty()) error = "wardrobe: " + g->id + " was made for another body"; ok = false; continue; }
        m_on.push_back(std::move(g));
    }
    m_worn = o;
    if (cut) fit(gfx);
    for (auto& g : m_on) if (g->dye != o.dye[g->slot]) paint(gfx, *g, o.dye[g->slot]);
    rayCopy(gfx);
    return ok;
}

// ------------------------------------------------------------------ fitting ---
void Wardrobe::fit(Renderer& gfx) {
    const auto t0 = std::chrono::steady_clock::now();
    std::sort(m_on.begin(), m_on.end(), [](const std::unique_ptr<Garment>& a, const std::unique_ptr<Garment>& b) { return wearItem(a->item).rank < wearItem(b->item).rank; });
    std::vector<WornPiece> on; for (const auto& g : m_on) on.push_back({ g->item, &g->data });
    WardFit r; fitOutfit(m_bare, on, r);
    // Cloth over the anatomical body (tag 115) bends with it; all of the fitting counts in the plain bones.
    const bool bends = m_bare.bends();
    if (bends) bc::parallel((int)r.verts.size(), [&](int j) { for (WardVertex& q : r.verts[j]) withHelpers(Vec3(q.pos[0], q.pos[1], q.pos[2]), q.bone, q.weight); });
    const size_t G = m_on.size(); m_bytes = m_fabBytes; for (uint32_t& t : m_tris) t = 0;
    for (size_t k = 0; k < G; ++k) for (int l = 0; l < kLods; ++l) {
        Garment& g = *m_on[k]; drop(g.vb[l]); drop(g.ib[l]); const auto& v = r.verts[k * kLods + l]; const auto& ix = r.idx[k * kLods + l]; g.count[l] = (uint32_t)ix.size(); if (ix.empty()) continue;
        g.vb[l] = gfx.device()->createBuffer(v.size() * sizeof(WardVertex), gpu::BufVertex, v.data()); g.ib[l] = gfx.device()->createBuffer(ix.size() * 4, gpu::BufIndex, ix.data());
        m_bytes += v.size() * sizeof(WardVertex) + ix.size() * 4; m_tris[l] += g.count[l] / 3; if (!g.vb[l] || !g.ib[l]) g.count[l] = 0;
    }

    // The traced light takes plain skinned meshes only: the middle level of everything worn, in one.
    m_rayV.clear(); m_rayI.clear(); m_rayOf.clear();
    for (size_t k = 0; k < G; ++k) {
        const std::vector<WardVertex>& v = r.verts[k * kLods + 1]; const uint32_t base = (uint32_t)m_rayV.size();
        for (const WardVertex& q : v) { SkinVertex s; s.pos = Vec3(q.pos[0], q.pos[1], q.pos[2]); s.nrm = Vec3(q.nrm[0] / 32767.f, q.nrm[1] / 32767.f, q.nrm[2] / 32767.f); for (int b = 0; b < 4; ++b) { s.bone[b] = q.bone[b]; s.weight[b] = q.weight[b]; } m_rayV.push_back(s); m_rayOf.push_back((uint16_t)(k * 8 + q.kind[0])); }
        for (uint32_t i : r.idx[k * kLods + 1]) m_rayI.push_back(base + i);
    }

    for (int l = 0; l < kLods; ++l) {                    // the skin that still shows
        const WardPart& b = m_bare.skin[l]; const std::vector<uint32_t>& ix = r.skin[l];
        m_skin[l].release(); m_skin[l] = GpuMesh(); if (!ix.empty()) { std::vector<SkinVertex> v = b.v; if (bends) for (SkinVertex& q : v) withHelpers(q.pos, q.bone, q.weight); m_skin[l] = gfx.createSkinMesh(v, ix); } m_tris[l] += (uint32_t)ix.size() / 3; m_bytes += b.v.size() * sizeof(SkinVertex) + ix.size() * 4;
    }
    m_hatField.clear(); for (const WornPiece& q : on) if (wearItem(q.item).slot == WS_HEAD && q.data->hat.size() == (size_t)(kHatRows * kHatCols)) { m_hatField = q.data->hat; break; }
    m_shoulders = r.shoulders;
    m_hat = r.hat; for (GpuMesh& m : m_head) { m.release(); m = GpuMesh(); }
    if (m_hat) for (int l = 0; l < kLods; ++l) { m_head[l] = gfx.createSkinMesh(r.head[l], m_bare.head[l].i); m_head[l].twoSided = true; m_bytes += r.head[l].size() * sizeof(SkinVertex); }
    m_fitMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

void Wardrobe::rayCopy(Renderer& gfx) {
    m_ray.release(); m_ray = GpuMesh(); if (m_rayI.empty()) return;
    for (size_t a = 0; a < m_rayV.size(); ++a) {
        const Garment& g = *m_on[m_rayOf[a] / 8]; const WearItem& it = wearItem(g.item); const WearMat& w = it.m[std::min(m_rayOf[a] % 8, 5)]; float c[4] = {}; colour(it.dyes.dyes[g.dye].c[w.a], c);
        SkinVertex& s = m_rayV[a]; s.col = Vec3(c[0], c[1], c[2]); s.mat[0] = (uint8_t)std::lround(clampf(kFabrics[std::min<int>(w.fabric, FAB_COUNT - 1)].rough * w.rough, .04f, 1) * 255); s.mat[1] = (uint8_t)std::lround(clampf(w.metal, 0, 1) * 255);
    }
    m_ray = gfx.createSkinMesh(m_rayV, m_rayI);
}

// ------------------------------------------------------------------ colours ---
void wearMaterials(const WearItem& it, const uint32_t rgb[6], WearMatCB out[6]) {
    for (int s = 0; s < 6; ++s) {
        const WearMat& w = it.m[s]; WearMatCB& m = out[s]; const int f = std::min<int>(w.fabric, FAB_COUNT - 1); const FabricInfo& F = kFabrics[f];
        colour(rgb[w.a], m.a); colour(rgb[w.b], m.b); colour(rgb[w.c], m.c);
        m.a[3] = clampf(F.rough * w.rough, .04f, 1); m.b[3] = F.sheen; m.c[3] = w.metal;
        const float k = f == FAB_WEBBING && w.scale < 1 && w.pattern == PAT_NONE ? w.scale : 1.f;      // a cord is a fine webbing
        m.fab[0] = (float)f; m.fab[1] = 1 / (F.lx * k); m.fab[2] = 1 / (F.ly * k); m.fab[3] = F.bump;
        static const float crease[FAB_COUNT] = { .55f,.45f,.25f,.35f,.85f,.80f,.75f,.65f,.40f,.45f,.18f,.08f,.05f,.60f,.45f,.35f,.85f,.95f,.20f,.30f,.55f,.40f,0,0,.04f,1.0f,.70f,.05f,0,0,0,0 };
        m.pat[0] = w.pattern; m.pat[1] = w.scale; m.pat[2] = crease[f];
    }
}

void Wardrobe::paint(Renderer& gfx, Garment& g, int dye) {
    const WearItem& it = wearItem(g.item); dye = std::max(0, std::min(dye, it.dyes.count - 1)); const Dye& d = it.dyes.dyes[dye];
    ClothCB cb; memset(&cb, 0, sizeof(cb)); wearMaterials(it, d.c, cb.m);
    if (it.thread) { colour(it.thread, cb.thread); cb.thread[3] = 1; }
    if (!g.cb) g.cb = gfx.device()->createConstantBuffer(sizeof(cb));
    if (g.cb) g.cb->update(&cb, sizeof(cb));
    g.dye = (uint8_t)dye;
}

// ------------------------------------------------------------------ drawing ---
void Wardrobe::draw(Renderer& gfx, float cameraDist, bool depthOnly, bool noHead) const {
    if (!m_ready) return;
    const int lod = depthOnly && !gfx.inDepthPrepass() ? 2 : (cameraDist < 9 ? 0 : cameraDist < 30 ? 1 : 2);
    if (m_skin[lod].indexCount) { gfx.setSurface(&m_skinMaps); gfx.drawSkinned(m_skin[lod], tone, depthOnly); gfx.setSurface(nullptr); }
    if (gfx.pass() == RenderPass::Rays) { if (m_ray.indexCount) gfx.drawSkinned(m_ray, Vec3(1, 1, 1), false); return; }
    if (m_on.empty() || !gfx.bindProgram(m_program)) return;
    gpu::Device* dev = gfx.device();
    dev->setTexture(10, m_fabN->srv()); dev->setTexture(11, m_fabM->srv()); dev->setSampler(5, m_samp);
    for (const auto& g : m_on) {
        if (!g->count[lod] || !g->cb || (noHead && (g->slot == WS_HEAD || g->slot == WS_EYES || g->slot == WS_NECK))) continue;
        dev->setCB(9, g->cb); dev->setVertexBuffer(g->vb[lod], sizeof(WardVertex)); dev->setIndexBuffer(g->ib[lod]);
        dev->drawIndexed(g->count[lod]);
    }
    gfx.endProgram();
}

} // namespace pm
