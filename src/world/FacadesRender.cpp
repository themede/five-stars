// =============================================================================
//  FacadesRender.cpp - the GPU half of Facades: the painted sets, one vertex and
//  one index buffer for every module at every level, and the draws.
//
//  A pass gathers the instances it wants into one list sorted by module and
//  level and draws each run of it at once. The two camera passes share a list;
//  the first sun cascade makes its own; everything else that casts a shadow
//  uses the shell, a wall with its openings pushed back and nothing in them.
// =============================================================================
#include "Facades.h"
#include "../render/BlockCompress.h"
#include "../render/Png.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <chrono>
#include <cstring>

namespace pm {
namespace {

constexpr int kModules = (int)FModule::Count;
constexpr int kKeys = kModules * kFacadeLods;

// In the order of FMat; the first three are 2048 and the rest 1024.
const char* const kSets[] = { "brick_face", "brick_common", "plaster",
                              "brownstone", "limestone", "granite", "wood_paint", "wood_varnish",
                              "iron", "metal", "roof_felt", "canvas", "cement" };
constexpr int kSetCount = (int)(sizeof(kSets) / sizeof(kSets[0])), kBigSets = 3;
static_assert(kSetCount == (int)FMat::Count, "one painted set to a material");

const gpu::VertexElement kLayout[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,     0 },
    { "ANCHOR",   0, VK_FORMAT_R16G16B16A16_SNORM,  12 },
    { "NORMAL",   0, VK_FORMAT_R8G8B8A8_SNORM,      20 },
    { "TANGENT",  0, VK_FORMAT_R8G8B8A8_SNORM,      24 },
    { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT,       28 },
    { "TEXCOORD", 1, VK_FORMAT_R8G8B8A8_UINT,       36 },
    { "TEXCOORD", 2, VK_FORMAT_R16G16_SNORM,        40 },
    { "INSTANCE", 0, VK_FORMAT_R32G32B32A32_SFLOAT,  0, true, 1 },
    { "INSTANCE", 1, VK_FORMAT_R32G32B32A32_SFLOAT, 16, true, 1 },
    { "INSTANCE", 2, VK_FORMAT_R32G32B32A32_SFLOAT, 32, true, 1 },
};
static_assert(sizeof(FacadeVertex) == 44 && sizeof(FacadeInstance) == 48, "read by shaders/facade.hlsl as they are");

// Lies in the opening or flat on the wall: nothing of it shows from behind.
bool flush(FModule m) {
    switch (m) {
    case FModule::Win11: case FModule::Win22: case FModule::Win66: case FModule::WinCross:
    case FModule::WinSmall: case FModule::WinArch: case FModule::ArchFill: case FModule::ArchBrick:
    case FModule::LintelJack: case FModule::Grille: case FModule::Door: case FModule::DoorPair:
    case FModule::BackDoor: case FModule::ShopFront: case FModule::RoseWindow: case FModule::Shutters:
    case FModule::FriezePanel: case FModule::WallVent: case FModule::MeterBox: return true;
    default: return false;
    }
}
// Metres past which nobody misses it.
float reach(FModule m) {
    switch (m) {
    case FModule::PipeClamp: case FModule::WallVent: return 45.0f;
    case FModule::PipeShoe: case FModule::MeterBox: case FModule::Lamp: return 90.0f;
    default: return 1e9f;
    }
}

} // namespace

struct Facades::Gpu {
    struct Span { uint32_t first = 0, count = 0; int32_t base = 0; };
    struct Run  { int key; uint32_t first, count; };
    struct Pick { std::vector<FacadeInstance> list; std::vector<Run> runs; };

    int prog = -1;                       // the renderer's
    gpu::DeviceBuffer *vb = nullptr, *ib = nullptr;
    Span module[kKeys], walls, proxy;
    gpu::Texture* tex[9] = {};           // three big arrays, three small ones, grunge, rooms, signs
    gpu::Texture* rows = nullptr;        // FacadeBuilding::constants, a row to a building
    gpu::ConstantBuffer* frame = nullptr;
    gpu::Sampler *wrap = nullptr, *clamp = nullptr;      // the device's

    Pick camera, sun;
    std::vector<uint32_t> count, at;     // scratch
    std::vector<int>      key;

    ~Gpu() {
        auto drop = [](auto*& p) { if (p) { p->release(); p = nullptr; } };
        drop(vb); drop(ib);
        for (gpu::Texture*& t : tex) drop(t);
        drop(rows); drop(frame);
    }
    bool loadTextures(gpu::Device* dev, const std::string& root, size_t& bytes, std::string& error);
    bool buildMeshes(gpu::Device* dev, const FacadeMesh& wallMesh, const FacadeMesh& proxyMesh, size_t& bytes);
    void gather(Renderer& r, const Facades& f, Pick& out, bool shadow);
    bool begin(Renderer& r, float night);
};

Facades::~Facades() { releaseGpu(); }

void Facades::releaseGpu() { delete m_gpu; m_gpu = nullptr; }

bool Facades::createGpu(Renderer& r, const std::string& assetRoot) {
    releaseGpu();
    m_err.clear();
    if (m_buildings.empty()) { m_err = "facades: nothing to draw"; return false; }
    if (m_buildings.size() > 127) { m_err = "facades: a wall vertex counts to 127 buildings"; return false; }
    const auto t0 = std::chrono::steady_clock::now();
    m_stats.textureBytes = m_stats.meshBytes = 0;
    gpu::Device* dev = r.device();
    Gpu* g = new Gpu;

    ShaderProgramDesc d;
    d.file = L"facade.hlsl";
    d.layout = kLayout;
    d.layoutCount = (uint32_t)(sizeof(kLayout) / sizeof(kLayout[0]));
    g->prog = r.registerProgram(d);
    if (g->prog < 0) { m_err = r.lastError(); delete g; return false; }

    std::vector<float> rows;
    for (const FacadeBuilding& b : m_buildings) rows.insert(rows.end(), &b.constants[0][0], &b.constants[0][0] + 40);
    gpu::TextureDesc td;
    td.width = 10; td.height = (uint32_t)m_buildings.size();
    td.format = VK_FORMAT_R32G32B32A32_SFLOAT;
    const void* px = rows.data();
    g->rows = dev->createTexture(td, &px);
    g->frame = dev->createConstantBuffer(16);
    gpu::SamplerDesc sd;
    sd.anisotropy = 8.0f;
    sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    g->wrap = dev->sampler(sd);
    g->clamp = dev->sampler(gpu::SamplerDesc());

    if (!g->loadTextures(dev, assetRoot + "\\city\\facades\\", m_stats.textureBytes, m_err)) { delete g; return false; }
    if (!g->rows || !g->frame || !g->buildMeshes(dev, m_walls, m_proxy, m_stats.meshBytes)) {
        m_err = "facades: buffers"; delete g; return false;
    }
    m_gpu = g;
    m_stats.loadMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return true;
}

bool Facades::Gpu::loadTextures(gpu::Device* dev, const std::string& root, size_t& bytes, std::string& error) {
    using namespace bc;
    static const char* const kMaps[6] = { "_Color", "_NormalDX", "_AmbientOcclusion", "_Displacement", "_Metallic", "_Roughness" };
    static const char* const kShared[3] = { "grunge", "rooms", "signs" };
    std::vector<std::string> path;
    for (const char* set : kSets) for (const char* map : kMaps) path.push_back(root + set + "\\" + set + map + ".png");
    for (const char* name : kShared) path.push_back(root + "_shared\\" + name + ".png");

    // Three images to a set - colour, normal, the packed rest - and the shared
    // ones after them.
    const std::string cache = root + "facades.cache";
    const uint64_t key = stampFiles(path);
    std::vector<Encoded> image;
    if (!readCache(cache, key, image) || image.size() != (size_t)kSetCount * 3 + 3) {
        std::vector<PngImage> img(path.size());
        std::vector<std::string> err(path.size());
        parallel((int)path.size(), [&](int i) {
            if (!loadPng(path[(size_t)i], img[(size_t)i], err[(size_t)i]) && err[(size_t)i].empty()) err[(size_t)i] = path[(size_t)i];
        });
        for (size_t i = 0; i < path.size(); ++i) {
            if (img[i].empty()) { error = "facades: " + err[i]; return false; }
            if (i >= (size_t)kSetCount * 6) continue;
            const PngImage& lead = img[i / 6 < (size_t)kBigSets ? 0 : (size_t)kBigSets * 6];
            if (img[i].width != lead.width || img[i].height != lead.height) { error = "facades: " + path[i] + " is not the size of the others"; return false; }
        }
        image.clear();
        auto add = [&](PngImage& m, MapKind kind) {
            Encoded e;
            e.w = m.width; e.h = m.height;
            e.mips = compress(Level{ m.width, m.height, std::move(m.rgba) }, kind, 1);
            image.push_back(std::move(e));
        };
        for (int s = 0; s < kSetCount; ++s) {
            PngImage* m = &img[(size_t)s * 6];
            for (size_t i = 0; i < m[2].rgba.size(); i += 4)      // occlusion, height, metal, roughness
                for (size_t c = 1; c < 4; ++c) m[2].rgba[i + c] = m[2 + c].rgba[i];
            add(m[0], MapKind::Colour); add(m[1], MapKind::Normal); add(m[2], MapKind::Orm);
        }
        for (int i = 0; i < 3; ++i) add(img[(size_t)(kSetCount * 6 + i)], i ? MapKind::Colour : MapKind::Orm);
        writeCache(cache, key, image);
    }

    const VkFormat fmt[3] = { VK_FORMAT_BC7_SRGB_BLOCK, VK_FORMAT_BC5_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK };
    for (int k = 0; k < 9; ++k) {
        const int first = k < 3 ? k : k < 6 ? kBigSets * 3 + k - 3 : kSetCount * 3 + k - 6;
        const int layers = k < 3 ? kBigSets : k < 6 ? kSetCount - kBigSets : 1;
        std::vector<Mips> slices;
        for (int s = 0; s < layers; ++s) slices.push_back(std::move(image[(size_t)(first + s * 3)].mips));
        tex[k] = upload(dev, image[(size_t)first].w, image[(size_t)first].h,
                        k < 6 ? fmt[k % 3] : k == 6 ? VK_FORMAT_BC7_UNORM_BLOCK : VK_FORMAT_BC7_SRGB_BLOCK, slices, bytes);
        if (!tex[k]) { error = "facades: texture upload failed"; return false; }
    }
    return true;
}

bool Facades::Gpu::buildMeshes(gpu::Device* dev, const FacadeMesh& wallMesh, const FacadeMesh& proxyMesh, size_t& bytes) {
    std::vector<FacadeVertex> verts;
    std::vector<uint32_t> idx;
    auto append = [&](const FacadeMesh& m) {
        Span s{ (uint32_t)idx.size(), (uint32_t)m.idx.size(), (int32_t)verts.size() };
        verts.insert(verts.end(), m.verts.begin(), m.verts.end());
        idx.insert(idx.end(), m.idx.begin(), m.idx.end());
        return s;
    };
    walls = append(wallMesh);
    proxy = append(proxyMesh);
    for (int k = 0; k < kKeys; ++k) {
        FacadeMesh m;
        buildFacadeModule((FModule)(k / kFacadeLods), k % kFacadeLods, m);
        module[k] = append(m);
    }
    vb = dev->createBuffer(verts.size() * sizeof(FacadeVertex), gpu::BufVertex, verts.data());
    ib = dev->createBuffer(idx.size() * 4, gpu::BufIndex, idx.data());
    bytes = verts.size() * sizeof(FacadeVertex) + idx.size() * 4;
    return vb && ib;
}

void Facades::Gpu::gather(Renderer& r, const Facades& f, Pick& out, bool shadow) {
    count.assign((size_t)kKeys + 1, 0);
    key.clear(); at.clear();
    for (const FacadeBuilding& b : f.m_buildings) {
        if (!r.visibleBox(b.mn, b.mx)) continue;
        for (int s = 0; s < 5; ++s) {
            const FacadeFace& w = b.faces[s];
            const bool behind = !shadow && s < 4 && dot(f.m_cam - w.center, w.out) < 0.0f;
            for (int i = w.firstInstance; i < w.firstInstance + w.instanceCount; ++i) {
                const FModule m = (FModule)f.m_instModule[(size_t)i];
                if (behind && flush(m)) continue;
                const FacadeInstance& a = f.m_instances[(size_t)i];
                const float d = length(a.pos - f.m_cam) / f.lodBias;
                if (d > reach(m)) continue;
                const int lod = shadow ? 2 : d < 11.0f ? 0 : d < 38.0f ? 1 : 2;
                const int k = (int)m * kFacadeLods + lod;
                ++count[(size_t)k + 1];
                key.push_back(k); at.push_back((uint32_t)i);
            }
        }
    }
    // Slot 0 is the walls' own: in the world already, and no building of theirs.
    out.runs.clear();
    for (int k = 0; k < kKeys; ++k) {
        const uint32_t n = count[(size_t)k + 1];
        count[(size_t)k + 1] += count[(size_t)k];
        if (n && module[k].count) out.runs.push_back(Run{ k, count[(size_t)k] + 1, n });
    }
    out.list.resize(at.size() + 1);
    out.list[0] = FacadeInstance();
    out.list[0].building = -1.0f;
    for (size_t i = 0; i < at.size(); ++i) out.list[1 + count[(size_t)key[i]]++] = f.m_instances[at[i]];
}

bool Facades::Gpu::begin(Renderer& r, float night) {
    if (!r.bindProgram(prog)) return false;
    gpu::Device* dev = r.device();
    const float c[4] = { night, 0, 0, 0 };
    frame->update(c, sizeof(c));
    dev->setCB(11, frame);
    for (int i = 0; i < 9; ++i) dev->setTexture(10 + i, tex[i]->srv());
    dev->setTexture(19, rows->srv());
    dev->setSampler(4, wrap);
    dev->setSampler(5, clamp);
    dev->setVertexBuffer(vb, sizeof(FacadeVertex));
    dev->setIndexBuffer(ib);
    return true;
}

// The modules are pushed out to the size of their hole in the vertex shader, so
// every size is a structure of its own - a few hundred in a neighbourhood - and
// a window is an instance of one.
void Facades::addRays(Renderer& r) const {
    gpu::RayDraw d;
    d.vb = m_gpu->vb; d.ib = m_gpu->ib; d.stride = sizeof(FacadeVertex);
    d.rec.format = (uint32_t)gpu::RayFormat::Facade;
    d.rec.tex[0] = r.rayTexture(m_gpu->tex[0]->srv()); d.rec.tex[1] = r.rayTexture(m_gpu->tex[3]->srv());
    d.rec.tex[2] = r.rayTexture(m_gpu->rows->srv());   d.rec.tex[3] = r.rayTexture(m_gpu->tex[8]->srv());
    d.rec.uv[1] = m_night;
    for (const FacadeBuilding& b : m_buildings) {
        if (!r.visibleBox(b.mn, b.mx)) continue;
        gpu::RayDraw w = d;
        w.first = m_gpu->walls.first + b.wallFirst; w.count = b.wallCount; w.base = m_gpu->walls.base;
        w.rec.uv[0] = -1.0f;
        if (w.count) r.addRay(w);
        for (int s = 0; s < 5; ++s) {
            const FacadeFace& f = b.faces[s];
            for (int i = f.firstInstance; i < f.firstInstance + f.instanceCount; ++i) {
                const FModule m = (FModule)m_instModule[(size_t)i];
                const FacadeInstance& a = m_instances[(size_t)i];
                const float dist = length(a.pos - m_cam) / lodBias;
                if (dist > std::min(reach(m), 160.0f)) continue;
                // The level the camera draws, or a sill is in its own shadow.
                const int lod = dist < 11.0f ? 0 : dist < 38.0f ? 1 : 2;
                const Gpu::Span& g = m_gpu->module[(int)m * kFacadeLods + lod];
                if (!g.count) continue;
                gpu::RayDraw q = d;
                q.first = g.first; q.count = g.count; q.base = g.base;
                q.bake = true; q.half[0] = a.half.x; q.half[1] = a.half.y; q.half[2] = a.half.z;
                const float at[12] = { a.c, 0, a.s, a.pos.x, 0, 1, 0, a.pos.y, -a.s, 0, a.c, a.pos.z };
                memcpy(q.world, at, sizeof(at));
                q.rec.uv[0] = a.building; q.rec.uv[2] = 0.0f; q.rec.uv[3] = a.misc;
                q.rec.extra[0] = a.half.x; q.rec.extra[1] = a.half.y; q.rec.extra[2] = a.seed; q.rec.extra[3] = a.lit;
                r.addRay(q);
            }
        }
    }
}

void Facades::draw(Renderer& r) {
    if (!m_gpu) return;
    if (r.pass() == RenderPass::Rays) { addRays(r); return; }
    const RenderPass pass = r.pass();
    const bool camera = pass == RenderPass::Prepass || pass == RenderPass::Scene;
    const bool shell = !camera && !(pass == RenderPass::Shadow && r.shadowCascade() == 0);
    Gpu::Pick& pick = camera ? m_gpu->camera : m_gpu->sun;
    if (camera ? !m_fresh : !shell) m_gpu->gather(r, *this, pick, !camera);
    if (camera) m_fresh = true;
    if (!m_gpu->begin(r, m_night)) return;

    gpu::Device* dev = r.device();
    FacadeInstance one;
    one.building = -1.0f;
    if (shell) dev->setInstanceData(&one, sizeof(one), sizeof(one));
    else dev->setInstanceData(pick.list.data(), pick.list.size() * sizeof(one), sizeof(one));

    m_stats.visible = m_stats.draws = 0;
    m_stats.triangles = 0;
    const Gpu::Span& mesh = shell ? m_gpu->proxy : m_gpu->walls;
    for (const FacadeBuilding& b : m_buildings) {
        const uint32_t n = shell ? b.proxyCount : b.wallCount;
        if (!n || !r.visibleBox(b.mn, b.mx)) continue;
        dev->drawIndexedInstanced(n, 1, mesh.first + (shell ? b.proxyFirst : b.wallFirst), mesh.base, 0);
        ++m_stats.visible; ++m_stats.draws;
        m_stats.triangles += n / 3;
    }
    if (!shell) for (const Gpu::Run& run : pick.runs) {
        const Gpu::Span& m = m_gpu->module[run.key];
        dev->drawIndexedInstanced(m.count, run.count, m.first, m.base, run.first);
        ++m_stats.draws;
        m_stats.triangles += m.count / 3 * run.count;
    }
    r.endProgram();
}

} // namespace pm
