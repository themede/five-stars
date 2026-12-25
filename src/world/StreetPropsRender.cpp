// =============================================================================
//  StreetPropsRender.cpp - the GPU half of StreetProps and Landmarks: loading
//  the mesh file and the painted atlas, and one instanced draw per model, level
//  and pass.
//
//  The atlas is block compressed on the way in (render/BlockCompress.h): two
//  4096 sets uncompressed are half a gigabyte of video memory for pavement
//  furniture, and an eighth of that as BC7 and BC5.
// =============================================================================
#include "StreetProps.h"
#include "../render/Renderer.h"
#include "../render/BlockCompress.h"
#include "../render/Png.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
using namespace bc;
namespace {

template <class T> void safeRelease(T*& p) { if (p) { p->release(); p = nullptr; } }

const uint32_t kMagic   = 0x4C504D50u;   // "PMPL"
const uint32_t kVersion = 1u;

struct FileVertex {
    float   pos[3];
    int16_t nrm[4];
    int8_t  tan[4];
    float   uv[2], duv[2];
    uint8_t c0[4], c1[4];
};
static_assert(sizeof(FileVertex) == 48, "the mesh file holds this struct as it is");

struct FileModel {
    char  name[32];
    float half[3], pivot[3], lo[3], hi[3];
    uint32_t lod[kPropLods][4];          // first, opaque, cut, base
};

// What one copy looks like to the shader. Rows of the transposed 3x4.
struct GpuInstance {
    float r[3][4];
    float tint[4];                       // rgb, w = emissive strength
    float misc[4];                       // x seed
};

const gpu::VertexElement kLayout[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
    { "NORMAL", 0, VK_FORMAT_R16G16B16A16_SNORM, 12 },
    { "TANGENT", 0, VK_FORMAT_R8G8B8A8_SNORM, 20 },
    { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT, 24 },
    { "TEXCOORD", 1, VK_FORMAT_R32G32_SFLOAT, 32 },
    { "COLOR", 0, VK_FORMAT_R8G8B8A8_UNORM, 40 },
    { "COLOR", 1, VK_FORMAT_R8G8B8A8_UNORM, 44 },
    { "INSTANCE", 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0, true, 1 },
    { "INSTANCE", 1, VK_FORMAT_R32G32B32A32_SFLOAT, 16, true, 1 },
    { "INSTANCE", 2, VK_FORMAT_R32G32B32A32_SFLOAT, 32, true, 1 },
    { "INSTANCE", 3, VK_FORMAT_R32G32B32A32_SFLOAT, 48, true, 1 },
    { "INSTANCE", 4, VK_FORMAT_R32G32B32A32_SFLOAT, 64, true, 1 },
};

} // namespace

// ------------------------------------------------------------------ loading ---
bool PropLibrary::load(Renderer& gfx, const std::string& dir, const std::string& name,
                       const std::string& detail, std::string& error) {
    release();
    error.clear();
    const auto t0 = std::chrono::steady_clock::now();
    gpu::Device* dev = gfx.device();

    const std::string path = dir + "\\" + name + ".mesh";
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) { error = "props: " + path + " is missing"; return false; }
    uint32_t head[6] = {};
    bool ok = fread(head, 4, 6, f) == 6 && head[0] == kMagic && head[1] == kVersion &&
              head[2] == (uint32_t)sizeof(FileVertex) && head[3] < 512 && head[4] < 20000000u && head[5] < 60000000u;
    std::vector<FileModel> models;
    std::vector<FileVertex> verts;
    std::vector<uint32_t> idx;
    if (ok) {
        models.resize(head[3]); verts.resize(head[4]); idx.resize(head[5]);
        ok = fread(models.data(), sizeof(FileModel), models.size(), f) == models.size() &&
             fread(verts.data(), sizeof(FileVertex), verts.size(), f) == verts.size() &&
             fread(idx.data(), 4, idx.size(), f) == idx.size();
    }
    fclose(f);
    if (!ok || verts.empty() || idx.empty()) { error = "props: " + path + " is damaged or from another build (run tools/city_props)"; return false; }

    for (const FileModel& m : models) {
        PropModelInfo i;
        i.name.assign(m.name, strnlen(m.name, sizeof(m.name)));
        i.half  = Vec3(m.half[0], m.half[1], m.half[2]);
        i.pivot = Vec3(m.pivot[0], m.pivot[1], m.pivot[2]);
        i.lo = Vec3(m.lo[0], m.lo[1], m.lo[2]);
        i.hi = Vec3(m.hi[0], m.hi[1], m.hi[2]);
        i.centre = (i.lo + i.hi) * 0.5f;
        i.radius = length(i.hi - i.lo) * 0.5f;
        for (int l = 0; l < kPropLods; ++l) {
            i.lod[l].first = m.lod[l][0]; i.lod[l].opaque = m.lod[l][1];
            i.lod[l].cut = m.lod[l][2];   i.lod[l].base = m.lod[l][3];
            if ((size_t)i.lod[l].first + i.lod[l].opaque + i.lod[l].cut > idx.size() || i.lod[l].base >= verts.size()) {
                error = "props: " + path + " is damaged"; release(); return false;
            }
        }
        m_models.push_back(i);
    }
    m_vb = dev->createBuffer(verts.size() * sizeof(FileVertex), gpu::BufVertex, verts.data());
    m_ib = dev->createBuffer(idx.size() * 4, gpu::BufIndex, idx.data());
    m_gpuBytes += verts.size() * sizeof(FileVertex) + idx.size() * 4;
    if (!m_vb || !m_ib) { error = "props: buffers"; release(); return false; }

    // Five maps and the detail strip, decoded side by side.
    const char* suffix[5] = { "_Color.png", "_NormalDX.png", "_Roughness.png", "_AmbientOcclusion.png", "_Metallic.png" };
    std::vector<std::string> source;
    for (const char* x : suffix) source.push_back(dir + "\\" + name + x);
    source.push_back(detail);
    const uint64_t key = stampFiles(source);
    std::vector<Encoded> image;                      // colour, normal, packed, then the tiles
    if (!readCache(dir + "\\" + name + ".cache", key, image) || image.size() < 4) {
        PngImage img[6];
        std::string err[6];
        parallel(6, [&](int i) { loadPng(source[(size_t)i], img[i], err[i]); });
        for (int i = 0; i < 6; ++i)
            if (img[i].empty()) { error = err[i].empty() ? "props: a map is missing" : err[i]; release(); return false; }
        const int W = img[0].width, H = img[0].height;
        for (int i = 1; i < 5; ++i)
            if (img[i].width != W || img[i].height != H) { error = "props: maps of different sizes in " + dir; release(); return false; }

        Level colour{ W, H, std::move(img[0].rgba) }, normal{ W, H, std::move(img[1].rgba) }, orm;
        orm.w = W; orm.h = H; orm.rgba.resize((size_t)W * H * 4);
        for (size_t i = 0; i < (size_t)W * H; ++i) {
            orm.rgba[i * 4 + 0] = img[3].rgba[i * 4];
            orm.rgba[i * 4 + 1] = img[2].rgba[i * 4];
            orm.rgba[i * 4 + 2] = img[4].rgba[i * 4];
            orm.rgba[i * 4 + 3] = 255;
        }
        image.clear();
        image.push_back(Encoded{ W, H, compress(std::move(colour), MapKind::Colour, 32) });
        image.push_back(Encoded{ W, H, compress(std::move(normal), MapKind::Normal, 32) });
        image.push_back(Encoded{ W, H, compress(std::move(orm), MapKind::Orm, 32) });
        const int dw = img[5].width, n = img[5].height / std::max(1, dw);
        for (int s = 0; s < n; ++s) {
            Level l{ dw, dw, std::vector<uint8_t>(img[5].rgba.begin() + (size_t)s * dw * dw * 4, img[5].rgba.begin() + (size_t)(s + 1) * dw * dw * 4) };
            image.push_back(Encoded{ dw, dw, compress(std::move(l), MapKind::Detail, 4) });
        }
        writeCache(dir + "\\" + name + ".cache", key, image);
    }
    auto send = [&](size_t first, size_t end, VkFormat fmt) -> gpu::Texture* {
        if (first >= end) return nullptr;
        std::vector<Mips> slices;
        for (size_t i = first; i < end; ++i) slices.push_back(std::move(image[i].mips));
        return upload(dev, image[first].w, image[first].h, fmt, slices, m_gpuBytes);
    };
    m_albedo = send(0, 1, VK_FORMAT_BC7_SRGB_BLOCK);
    m_normal = send(1, 2, VK_FORMAT_BC5_UNORM_BLOCK);
    m_orm    = send(2, 3, VK_FORMAT_BC7_UNORM_BLOCK);
    m_detail = send(3, image.size(), VK_FORMAT_BC7_UNORM_BLOCK);
    if (!m_albedo || !m_normal || !m_orm || !m_detail) { error = "props: texture upload failed"; release(); return false; }
    m_loadMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return true;
}

void PropLibrary::release() {
    safeRelease(m_vb); safeRelease(m_ib);
    safeRelease(m_albedo); safeRelease(m_normal); safeRelease(m_orm); safeRelease(m_detail);
    m_models.clear();
    m_gpuBytes = 0;
}

int PropLibrary::find(const char* name) const {
    for (size_t i = 0; i < m_models.size(); ++i)
        if (m_models[i].name == name) return (int)i;
    return -1;
}

bool PropSet::initPrograms(Renderer& gfx, std::string& error) {
    ShaderProgramDesc d;
    d.file = L"props.hlsl";
    d.layout = kLayout;
    d.layoutCount = (uint32_t)(sizeof(kLayout) / sizeof(kLayout[0]));
    m_prog = gfx.registerProgram(d);
    if (m_prog < 0) { error = gfx.lastError(); return false; }
    // The same with a hole punched through it: mesh, leaves.
    d.psScene = "PSMainCut"; d.psPrepass = "PSPrepassCut"; d.psShadow = "PSShadowCut";
    m_progCut = gfx.registerProgram(d);
    if (m_progCut < 0) { error = gfx.lastError(); return false; }

    // Anisotropic, and stopped two mips short of where the charts of the atlas
    // would run into each other.
    gpu::SamplerDesc sd;
    sd.anisotropy = 8.0f;
    sd.maxLod = 5.0f;
    sd.mipBias = -0.35f;
    m_samp = gfx.device()->sampler(sd);
    return true;
}

bool StreetProps::load(Renderer& gfx, const std::string& dir, std::string& error) {
    if (!m_lib.load(gfx, dir, "props", dir + "\\detail.png", error)) return false;
    return initPrograms(gfx, error);
}

// ------------------------------------------------------------------ drawing ---
void PropSet::draw(Renderer& gfx) {
    if (!valid()) return;
    const RenderPass pass = gfx.pass();
    const bool camera = pass == RenderPass::Prepass || pass == RenderPass::Scene;
    const bool lampPass = pass == RenderPass::SpotShadow || pass == RenderPass::PointShadow;
    m_stats = PropStats();
    m_stats.instances = (int)m_inst.size();

    if (pass == RenderPass::Rays) {
        for (const Instance& in : m_inst) {
            if (!in.shown || in.model < 0 || !gfx.visible(in.centre, in.radius)) continue;
            const float d = std::max(0.0f, in.lodDist - in.radius);
            const int lod = d < clampf(in.radius * 5.0f, 5.0f, 20.0f) ? 0 : d < clampf(in.radius * 20.0f, 16.0f, 70.0f) ? 1 : 2;
            const PropModelInfo::Lod& l = m_lib.m_models[(size_t)in.model].lod[lod];
            gpu::RayDraw q;
            q.vb = m_lib.m_vb; q.ib = m_lib.m_ib; q.stride = sizeof(FileVertex); q.base = (int32_t)l.base;
            for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) q.world[r * 4 + c] = in.world.m[c][r];
            q.mask = in.fixture > 0.0f ? gpu::RayMaskFixture : gpu::RayMaskWorld;
            q.rec.format = (uint32_t)gpu::RayFormat::Props;
            q.rec.tint[0] = in.tint.x; q.rec.tint[1] = in.tint.y; q.rec.tint[2] = in.tint.z;
            q.rec.emissive = in.fixture * m_night;
            q.rec.tex[0] = gfx.rayTexture(m_lib.m_albedo->srv()); q.rec.tex[1] = gfx.rayTexture(m_lib.m_orm->srv());
            if (l.opaque) { q.first = l.first; q.count = l.opaque; gfx.addRay(q); }
            if (l.cut) { q.first = l.first + l.opaque; q.count = l.cut; q.rec.flags |= gpu::RayCut; gfx.addRay(q); }
        }
        return;
    }

    // Pick: what is in the pass, at which level. The key sorts by model and
    // level, so one instanced draw takes one run of it.
    m_pick.clear();
    for (uint32_t i = 0; i < (uint32_t)m_inst.size(); ++i) {
        const Instance& in = m_inst[i];
        if (!in.shown || in.model < 0) continue;
        // A lamp does not stand in its own light.
        if (lampPass && in.fixture > 0.0f) continue;
        const float r = in.radius;
        if (!camera && in.lodDist > r * 45.0f + 12.0f) continue;
        if (camera && in.lodDist > r * 170.0f + 20.0f) continue;
        if (!gfx.visible(in.centre, r)) continue;
        // From the surface, not from the middle: the arch is eight metres thick
        // as far as a sphere knows.
        const float d = std::max(0.0f, in.lodDist - r);
        const float n0 = clampf(r * 5.0f, 5.0f, 20.0f), n1 = clampf(r * 20.0f, 16.0f, 70.0f);
        int lod = d < n0 ? 0 : (d < n1 ? 1 : 2);
        if (!camera) lod = std::max(lod, (pass == RenderPass::Shadow && gfx.passTexel() < 0.02f && d < n0) ? 1 : 2);
        m_pick.push_back(((uint32_t)in.model * 4u + (uint32_t)lod) << 16 | i);
    }
    if (m_pick.empty()) return;
    std::sort(m_pick.begin(), m_pick.end());

    // The copies this pass wants, out of the frame's ring: five rows each.
    gpu::Device* dev = gfx.device();
    const uint32_t n = (uint32_t)m_pick.size();
    m_rows.resize((size_t)n * sizeof(GpuInstance) / sizeof(float));
    GpuInstance* out = (GpuInstance*)m_rows.data();
    for (uint32_t k = 0; k < n; ++k) {
        const Instance& in = m_inst[m_pick[k] & 0xffffu];
        GpuInstance g;
        for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) {
            g.r[r][c] = in.world.m[c][r];
        }
        g.tint[0] = in.tint.x; g.tint[1] = in.tint.y; g.tint[2] = in.tint.z;
        g.tint[3] = in.fixture * m_night;
        g.misc[0] = in.seed; g.misc[1] = m_time; g.misc[2] = m_night; g.misc[3] = 0.0f;
        out[k] = g;
    }

    for (int cut = 0; cut < 2; ++cut) {
        bool bound = false;
        for (uint32_t k = 0; k < n;) {
            const uint32_t key = m_pick[k] >> 16;
            uint32_t e = k;
            while (e < n && (m_pick[e] >> 16) == key) ++e;
            const PropModelInfo& m = m_lib.m_models[key / 4u];
            const PropModelInfo::Lod& l = m.lod[key % 4u];
            const uint32_t count = cut ? l.cut : l.opaque;
            if (count) {
                if (!bound) {
                    if (!gfx.bindProgram(cut ? m_progCut : m_prog)) break;
                    dev->setVertexBuffer(m_lib.m_vb, sizeof(FileVertex));
                    dev->setIndexBuffer(m_lib.m_ib);
                    dev->setInstanceData(m_rows.data(), (size_t)n * sizeof(GpuInstance), sizeof(GpuInstance));
                    dev->setTexture(10, m_lib.m_albedo->srv());
                    dev->setTexture(11, m_lib.m_normal->srv());
                    dev->setTexture(12, m_lib.m_orm->srv());
                    dev->setTexture(13, m_lib.m_detail->srv());
                    dev->setSampler(5, m_samp);
                    bound = true;
                }
                dev->drawIndexedInstanced(count, e - k, l.first + (cut ? l.opaque : 0u), (int32_t)l.base, k);
                ++m_stats.draws;
                m_stats.triangles += count / 3 * (e - k);
            }
            k = e;
        }
    }
    gfx.endProgram();
    m_stats.drawn = (int)n;
}

} // namespace pm
