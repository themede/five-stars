#include "Hedge.h"
#include "Grass.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
template <class T> void safeRelease(T*& p) { if (p) { p->release(); p = nullptr; } }

// Mirrored in hedge.hlsl.
constexpr int   kLeaves = 13000;
constexpr float kFull = 3.2f, kFall = 1.22f, kReach = 78.0f;
constexpr int   kU0 = 28, kS0 = 26, kU1 = 7, kS1 = 10;

constexpr float kLength = 2.0f;
constexpr float kLeafPrepass = 9.0f;         // leaves nearer than this are in the prepass too
constexpr float kCast = 110.0f;              // and hedges nearer than this throw a shadow, seen or not
constexpr float kStep = 0.68f;               // each class of distance has this share of the last one's leaves
}

struct HedgeField::Gpu {
    gpu::DeviceBuffer *leafIB = nullptr, *hullIB = nullptr, *inst = nullptr;
    uint32_t fineCount = 0, coarseCount = 0;
    void release() { safeRelease(leafIB); safeRelease(hullIB); safeRelease(inst); }
};

void HedgeField::add(const Vec3& a, const Vec3& b, float half, float high) {
    const float len = lengthXZ(b - a);
    if (len < 0.3f) return;
    const Vec3 d = (b - a) * (1.0f / len);
    const int n = std::max(1, (int)std::lround(len / kLength));
    const float step = len / (float)n, seed = std::fabs(std::sin(a.x * 12.9898f + a.z * 78.233f)) * 0.97f;
    for (int i = 0; i < n; ++i) {
        const Vec3 p = a + d * (step * (float)i);
        m_all.push_back(Length{ { p.x, p.z, d.x, d.z }, { step, half, high, step * (float)i }, { i == 0 ? 1.0f : 0.0f, i == n - 1 ? 1.0f : 0.0f, p.y, seed } });
    }
}

void HedgeField::release() {
    if (!m_gpu) return;
    m_gpu->release();
    delete m_gpu;
    m_gpu = nullptr;
}

bool HedgeField::create(Renderer& r, GrassField& grass, std::string& error) {
    release();
    if (m_all.empty()) { error = "hedges: none"; return false; }
    if (!grass.ready()) { error = "hedges: no grass to hang on"; return false; }
    m_grass = &grass;
    m_gpu = new Gpu();
    auto fail = [&](const std::string& e) { error = e; release(); return false; };
    gpu::Device* dev = r.device();
    {
        std::vector<uint32_t> idx;
        idx.reserve((size_t)kLeaves * 6);
        for (uint32_t k = 0; k < (uint32_t)kLeaves; ++k) {
            const uint32_t o = k * 4, q[6] = { o, o + 1, o + 2, o, o + 2, o + 3 };
            idx.insert(idx.end(), q, q + 6);
        }
        m_gpu->leafIB = dev->createBuffer(idx.size() * 4, gpu::BufIndex, idx.data());
        idx.clear();
        auto grid = [&](uint32_t base, uint32_t nu, uint32_t ns) {
            for (uint32_t s = 0; s < ns; ++s) for (uint32_t u = 0; u < nu; ++u) {
                const uint32_t o = base + s * (nu + 1) + u, w = nu + 1, q[6] = { o, o + w, o + 1, o + 1, o + w, o + w + 1 };
                idx.insert(idx.end(), q, q + 6);
            }
        };
        grid(0, kU0, kS0);
        m_gpu->fineCount = (uint32_t)idx.size();
        grid((kU0 + 1) * (kS0 + 1), kU1, kS1);
        m_gpu->coarseCount = (uint32_t)idx.size() - m_gpu->fineCount;
        m_gpu->hullIB = dev->createBuffer(idx.size() * 4, gpu::BufIndex, idx.data());
        if (!m_gpu->leafIB || !m_gpu->hullIB) return fail("hedges: index buffer creation failed");
    }
    if (m_progHull < 0) {
        static const gpu::VertexElement layout[] = {
            { "TEXCOORD", 0, VK_FORMAT_R32G32B32A32_SFLOAT,  0, true, 1 },
            { "TEXCOORD", 1, VK_FORMAT_R32G32B32A32_SFLOAT, 16, true, 1 },
            { "TEXCOORD", 2, VK_FORMAT_R32G32B32A32_SFLOAT, 32, true, 1 },
        };
        ShaderProgramDesc d;
        d.file = L"hedge.hlsl";
        d.twoSided = true;
        d.layout = layout; d.layoutCount = 3;
        d.vsScene = "VSHedgeLeaf"; d.psScene = "PSHedgeLeaf"; d.vsPrepass = "VSHedgeLeafPre"; d.psPrepass = "PSHedgeLeafPre"; d.vsShadow = nullptr;
        m_progLeaf = r.registerProgram(d);
        d.vsScene = "VSHedgeHull"; d.psScene = "PSHedgeHull"; d.vsPrepass = "VSHedgeHullPre"; d.psPrepass = "PSHedgeHullPre"; d.vsShadow = "VSHedgeHullShadow";
        m_progHull = m_progLeaf < 0 ? -1 : r.registerProgram(d);
        if (m_progHull < 0) return fail(r.lastError());
    }
    return true;
}

void HedgeField::update(Renderer& r, const Vec3& cam, const Vec3& fwd, float fovY, float aspect) {
    if (!m_gpu) return;
    const Vec3 f = normalizeSafe(fwd, Vec3(0, 0, 1));
    const Vec3 rt = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0)), up = cross(f, rt);
    const float th = std::tan(fovY * 0.5f), tw = th * aspect, zoom = th / std::tan(30.0f * DEG2RAD);
    const Vec3 pl[5] = { normalize(rt + f * tw), normalize(f * tw - rt), normalize(up + f * th), normalize(f * th - up), f };
    struct Vis { size_t at; float d; int cls; };
    std::vector<Vis> seen;
    std::vector<size_t> cast;
    for (size_t i = 0; i < m_all.size(); ++i) {
        const Length& l = m_all[i];
        const Vec3 c(l.at[0] + l.at[2] * l.size[0] * 0.5f, l.ends[2] + l.size[2] * 0.5f, l.at[1] + l.at[3] * l.size[0] * 0.5f);
        const float rad = l.size[0] * 0.5f + 0.5f, away = std::max(0.0f, length(c - cam) - rad);
        if (away < kCast) cast.push_back(i);
        bool in = true;
        for (const Vec3& n : pl) in = in && dot(c - cam, n) > -rad;
        if (!in) continue;
        const float d = away * zoom, keep = d <= kFull ? 1.0f : std::pow(kFull / d, kFall);
        seen.push_back(Vis{ i, d, (int)std::floor(std::log(std::max(keep, 1e-4f)) / std::log(kStep)) });
    }
    std::sort(seen.begin(), seen.end(), [](const Vis& a, const Vis& b) { return a.cls != b.cls ? a.cls < b.cls : a.d != b.d ? a.d < b.d : a.at < b.at; });

    m_frame.clear();
    m_draws.clear();
    m_lastLeaves = 0;
    m_fine = m_coarse = Span{};
    for (size_t k = 0; k < seen.size();) {
        const int cls = seen[k].cls;
        Draw dr{ std::min(kLeaves, (int)std::ceil((float)kLeaves * std::pow(kStep, (float)cls))), (uint32_t)m_frame.size(), 0, 0 };
        for (; k < seen.size() && seen[k].cls == cls; ++k) {
            m_frame.push_back(m_all[seen[k].at]);
            if (seen[k].d < kReach) ++dr.count;                  // sorted, so these are the first of them
            if (seen[k].d < kLeafPrepass) ++dr.nearby;
            if (seen[k].d < 26.0f) ++m_fine.count; else ++m_coarse.count;
        }
        if (dr.count) { m_draws.push_back(dr); m_lastLeaves += (int)dr.count * dr.leaves; }
    }
    m_coarse.first = m_fine.count;
    m_cast = Span{ (uint32_t)m_frame.size(), (uint32_t)cast.size() };
    for (size_t i : cast) m_frame.push_back(m_all[i]);

    const size_t bytes = m_frame.size() * sizeof(Length);
    if (!bytes) return;
    if (!m_gpu->inst || m_gpu->inst->size() < bytes) {
        safeRelease(m_gpu->inst);
        m_gpu->inst = r.device()->createBuffer(bytes + bytes / 2 + 4096, gpu::BufVertex);
    }
    r.device()->updateBuffer(m_gpu->inst, m_frame.data(), bytes);
}

void HedgeField::draw(Renderer& r) {
    if (!m_gpu || m_frame.empty() || !m_gpu->inst) return;
    const RenderPass pass = r.pass();
    const bool camera = pass == RenderPass::Prepass || pass == RenderPass::Scene;
    if (!camera && pass != RenderPass::Shadow && pass != RenderPass::SpotShadow) return;
    gpu::Device* dev = r.device();
    m_grass->bindShared(r);

    if (r.bindProgram(m_progHull)) {
        dev->setInstanceBuffer(m_gpu->inst, sizeof(Length));
        dev->setIndexBuffer(m_gpu->hullIB);
        if (camera) {
            if (m_fine.count)   dev->drawIndexedInstanced(m_gpu->fineCount, m_fine.count, 0, 0, m_fine.first);
            if (m_coarse.count) dev->drawIndexedInstanced(m_gpu->coarseCount, m_coarse.count, m_gpu->fineCount, 0, m_coarse.first);
        } else if (m_cast.count) {
            const bool fine = pass == RenderPass::Shadow && r.shadowCascade() < 1;
            dev->drawIndexedInstanced(fine ? m_gpu->fineCount : m_gpu->coarseCount, m_cast.count, fine ? 0 : m_gpu->fineCount, 0, m_cast.first);
        }
    }
    if (camera && !m_draws.empty() && r.bindProgram(m_progLeaf)) {
        dev->setInstanceBuffer(m_gpu->inst, sizeof(Length));
        dev->setIndexBuffer(m_gpu->leafIB);
        for (const Draw& d : m_draws) {
            const uint32_t count = pass == RenderPass::Prepass ? d.nearby : d.count;
            if (count) dev->drawIndexedInstanced((uint32_t)d.leaves * 6, count, 0, 0, d.first);
        }
    }
    r.endProgram();
}

} // namespace pm
