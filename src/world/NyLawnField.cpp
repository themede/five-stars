#include "NyLawnField.h"
#include "Terrain.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace pm {
namespace {
template <class T> void safeRelease(T*& p) { if (p) { p->release(); p = nullptr; } }

constexpr float kNear = 86.0f, kFar = 104.0f;                    // lawn.hlsl: from here to there the sheet takes over
constexpr int   kGrid = 8;                                       // squares along a tile that follows an edge
constexpr int   kUploads = 6;                                    // blocks a frame: 300 KB
int wrap(int a, int n) { a %= n; return a < 0 ? a + n : a; }
}

struct NyLawnField::Gpu {
    gpu::Texture *c0 = nullptr, *c1 = nullptr, *leaf = nullptr;
    gpu::DeviceBuffer *ib = nullptr, *inst = nullptr;
    gpu::ConstantBuffer* cb = nullptr;
    gpu::Sampler* repeat = nullptr;                              // the device's
    void release() { safeRelease(c0); safeRelease(c1); safeRelease(leaf); safeRelease(ib); safeRelease(inst); safeRelease(cb); }
};

// The thread that paints. What is wanted is told to it nearest first, whenever that changes.
struct NyLawnField::Painter {
    const NyLawns& lawns;
    std::mutex lock;
    std::condition_variable wake, done;
    std::vector<std::pair<int, int>> want;                       // the last is next
    std::deque<NyLawns::Block> out;
    bool stop = false, busy = false;
    std::pair<int, int> now{ 1 << 20, 0 };
    std::thread t;

    explicit Painter(const NyLawns& l) : lawns(l) {
        t = std::thread([this] {
            std::unique_lock<std::mutex> g(lock);
            for (;;) {
                wake.wait(g, [&] { return stop || (!want.empty() && out.size() < 32); });
                if (stop) return;
                now = want.back();
                want.pop_back();
                busy = true;
                g.unlock();
                NyLawns::Block b;
                lawns.bake(now.first, now.second, b);
                g.lock();
                out.push_back(std::move(b));
                busy = false;
                done.notify_all();
            }
        });
    }
    ~Painter() {
        { std::lock_guard<std::mutex> g(lock); stop = true; }
        wake.notify_all();
        t.join();
    }
};

NyLawnField::NyLawnField() = default;
NyLawnField::~NyLawnField() { release(); }

void NyLawnField::release() {
    m_painter.reset();
    if (m_gpu) { m_gpu->release(); delete m_gpu; m_gpu = nullptr; }
    m_slot.clear();
    m_whole = m_edge = 0;
}

size_t NyLawnField::gpuBytes() const {
    if (!m_gpu) return 0;
    const size_t c = (size_t)sq((float)(kSlots * NyLawns::kCells)), l = (size_t)sq((float)(kSlots * NyLawns::kLeafs));
    return c * 12 + l * 4 + m_gpu->ib->size() + (m_gpu->inst ? m_gpu->inst->size() : 0);
}

int NyLawnField::waiting() const {
    if (!m_painter) return 0;
    std::lock_guard<std::mutex> g(m_painter->lock);
    return (int)(m_painter->want.size() + m_painter->out.size()) + (m_painter->busy ? 1 : 0);
}

bool NyLawnField::create(Renderer& r, const CityTerrain& sets, NyLawns&& lawns, std::string& error) {
    release();
    if (!lawns.any()) { error = "lawns: none"; return false; }
    if (!sets.ready()) { error = "lawns: no soil to lay"; return false; }
    m_lawns = std::move(lawns);
    m_sets = &sets;
    m_gpu = new Gpu();
    auto fail = [&](const std::string& e) { error = e; release(); return false; };
    gpu::Device* dev = r.device();
    auto map = [&](int size, VkFormat f, size_t texel) {
        const std::vector<uint8_t> none((size_t)size * size * texel, 0);
        const void* px = none.data();
        gpu::TextureDesc td;
        td.width = td.height = (uint32_t)size;
        td.format = f;
        return dev->createTexture(td, &px);
    };
    m_gpu->c0 = map(kSlots * NyLawns::kCells, VK_FORMAT_R16G16B16A16_SNORM, 8);
    m_gpu->c1 = map(kSlots * NyLawns::kCells, VK_FORMAT_R8G8B8A8_UNORM, 4);
    m_gpu->leaf = map(kSlots * NyLawns::kLeafs, VK_FORMAT_R8G8B8A8_UNORM, 4);
    std::vector<uint32_t> idx;
    for (int n : { kGrid, 1 })
        for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
            const uint32_t w = (uint32_t)n + 1, a = (uint32_t)j * w + (uint32_t)i, q[6] = { a, a + w, a + 1, a + 1, a + w, a + w + 1 };
            idx.insert(idx.end(), q, q + 6);
        }
    m_gpu->ib = dev->createBuffer(idx.size() * 4, gpu::BufIndex, idx.data());
    m_gpu->cb = sets.windowConstants(r, { kSlots * NyLawns::kBlock, NyLawns::kLandRange });
    if (!m_gpu->c0 || !m_gpu->c1 || !m_gpu->leaf || !m_gpu->ib || !m_gpu->cb) return fail("lawns: nothing could be made on the card");
    gpu::SamplerDesc sd;
    sd.anisotropy = 0.0f;
    sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    m_gpu->repeat = dev->sampler(sd);
    if (m_prog < 0) {
        static const gpu::VertexElement layout[] = { { "TEXCOORD", 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0, true, 1 } };
        ShaderProgramDesc d;
        d.file = L"lawn.hlsl";
        d.vsScene = d.vsPrepass = "VSLawn";
        d.vsShadow = nullptr;
        d.layout = layout; d.layoutCount = 1;
        m_prog = r.registerProgram(d);
        if (m_prog < 0) return fail(r.lastError());
    }
    m_slot.assign((size_t)kSlots * kSlots, Slot{});
    m_painter = std::make_unique<Painter>(m_lawns);
    return true;
}

bool NyLawnField::within(const Vec3& eye) const {
    if (!m_gpu || eye.y > kFar + 14.0f) return false;
    const int bx = (int)std::floor(eye.x / NyLawns::kBlock), bz = (int)std::floor(eye.z / NyLawns::kBlock), n = (int)(kFar / NyLawns::kBlock) + 1;
    for (int z = -n; z <= n; ++z) for (int x = -n; x <= n; ++x) if (m_lawns.has(bx + x, bz + z)) return true;
    return false;
}

void NyLawnField::update(Renderer& r, const Vec3& eye, const Vec3& fwd, float fovY, float aspect, bool wait) {
    if (!m_gpu) return;
    m_sets->refresh(m_gpu->cb, { kSlots * NyLawns::kBlock, NyLawns::kLandRange });

    // ---- what the window should hold now
    const int cx = (int)std::floor(eye.x / NyLawns::kBlock + 0.5f), cz = (int)std::floor(eye.z / NyLawns::kBlock + 0.5f);
    std::vector<std::pair<int, int>> want;
    for (int z = cz - kSlots / 2; z < cz + kSlots / 2; ++z) for (int x = cx - kSlots / 2; x < cx + kSlots / 2; ++x) {
        Slot& s = m_slot[(size_t)wrap(z, kSlots) * kSlots + wrap(x, kSlots)];
        if (s.bx != x || s.bz != z) { s = Slot{}; s.bx = x; s.bz = z; s.ready = !m_lawns.has(x, z); }
        if (!s.ready) want.push_back({ x, z });
    }
    auto off = [&](const std::pair<int, int>& b) { return sq(((float)b.first + 0.5f) * NyLawns::kBlock - eye.x) + sq(((float)b.second + 0.5f) * NyLawns::kBlock - eye.z); };
    std::sort(want.begin(), want.end(), [&](const auto& a, const auto& b) { return off(a) > off(b); });
    std::vector<NyLawns::Block> got;
    {
        std::unique_lock<std::mutex> g(m_painter->lock);
        auto take = [&] {
            for (size_t n = 0; !m_painter->out.empty() && (wait || (int)n < kUploads); ++n) { got.push_back(std::move(m_painter->out.front())); m_painter->out.pop_front(); }
        };
        take();
        auto known = [&](const std::pair<int, int>& b) {
            if (m_painter->busy && m_painter->now == b) return true;
            for (const NyLawns::Block& o : got) if (o.bx == b.first && o.bz == b.second) return true;
            for (const NyLawns::Block& o : m_painter->out) if (o.bx == b.first && o.bz == b.second) return true;
            return false;
        };
        want.erase(std::remove_if(want.begin(), want.end(), known), want.end());
        m_painter->want = std::move(want);
        m_painter->wake.notify_all();
        while (wait && (m_painter->busy || !m_painter->want.empty() || !m_painter->out.empty())) {
            take();
            m_painter->wake.notify_all();
            if (m_painter->out.empty() && (m_painter->busy || !m_painter->want.empty())) m_painter->done.wait(g);
        }
        m_painter->wake.notify_all();
    }
    for (const NyLawns::Block& b : got) {
        const int sx = wrap(b.bx, kSlots), sz = wrap(b.bz, kSlots);
        Slot& s = m_slot[(size_t)sz * kSlots + sx];
        if (s.bx != b.bx || s.bz != b.bz) continue;                 // too late, somebody drove on
        // The masks are laid so that a place is its own remainder, half a window from the first texel.
        const uint32_t C = NyLawns::kCells, L = NyLawns::kLeafs, x = (uint32_t)wrap(b.bx + kSlots / 2, kSlots), z = (uint32_t)wrap(b.bz + kSlots / 2, kSlots);
        r.device()->updateTexture(m_gpu->c0, 0, x * C, z * C, C, C, b.c0.data());
        r.device()->updateTexture(m_gpu->c1, 0, x * C, z * C, C, C, b.c1.data());
        r.device()->updateTexture(m_gpu->leaf, 0, x * L, z * L, L, L, b.leaf.data());
        std::copy(std::begin(b.kind), std::end(b.kind), s.kind);
        std::copy(std::begin(b.y), std::end(b.y), s.y);
        std::copy(std::begin(b.grass), std::end(b.grass), s.grass);
        s.ready = true;
        s.some = false;
        for (const NyLawns::Kind k : b.kind) s.some = s.some || k != NyLawns::Kind::None;
    }

    // ---- what of it is in sight
    const Vec3 f = normalizeSafe(fwd, Vec3(0, 0, 1)), rt = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0)), up = cross(f, rt);
    const float th = std::tan(fovY * 0.5f), tw = th * aspect;
    const Vec3 pl[5] = { normalize(rt + f * tw), normalize(f * tw - rt), normalize(up + f * th), normalize(f * th - up), f };
    auto sees = [&](const Vec3& c, float rad) { for (const Vec3& n : pl) if (dot(c - eye, n) < -rad) return false; return true; };
    std::vector<float> whole;
    m_inst.clear();
    m_edge = m_whole = 0;
    for (const Slot& s : m_slot) {
        if (!s.ready || !s.some) continue;
        const Vec3 mid(((float)s.bx + 0.5f) * NyLawns::kBlock, eye.y, ((float)s.bz + 0.5f) * NyLawns::kBlock);
        if (lengthXZ(mid - eye) > kFar + 12.0f || !sees(Vec3(mid.x, 0, mid.z), 12.0f + 14.0f)) continue;
        for (int k = 0; k < 64; ++k) {
            if (s.kind[k] == NyLawns::Kind::None) continue;
            const float x = (float)s.bx * NyLawns::kBlock + (float)(k % 8) * NyLawns::kTile, z = (float)s.bz * NyLawns::kBlock + (float)(k / 8) * NyLawns::kTile;
            const Vec3 c(x + 1.0f, s.y[k], z + 1.0f);
            if (lengthSq(c - eye) > sq(kFar + 1.5f) || !sees(c, 1.5f)) continue;
            const bool edge = s.kind[k] == NyLawns::Kind::Edge;
            const float q[4] = { x, z, edge ? (float)kGrid : 1.0f, 0.0f };
            (edge ? m_inst : whole).insert((edge ? m_inst : whole).end(), q, q + 4);
            ++(edge ? m_edge : m_whole);
        }
    }
    m_inst.insert(m_inst.end(), whole.begin(), whole.end());
    const size_t bytes = m_inst.size() * sizeof(float);
    if (!bytes) return;
    if (!m_gpu->inst || m_gpu->inst->size() < bytes) {
        safeRelease(m_gpu->inst);
        m_gpu->inst = r.device()->createBuffer(bytes + bytes / 2 + 4096, gpu::BufVertex);
    }
    r.device()->updateBuffer(m_gpu->inst, m_inst.data(), bytes);
}

void NyLawnField::bind(Renderer& r) const { if (m_gpu) m_sets->bindOther(r, m_gpu->c0, m_gpu->c1, m_gpu->leaf, m_gpu->repeat, m_gpu->cb); }

void NyLawnField::tiles(const Vec3& eye, float reach, std::vector<Tile>& out) const {
    if (!m_gpu) return;
    for (const Slot& s : m_slot) {
        if (!s.ready || !s.some) continue;
        const float x0 = (float)s.bx * NyLawns::kBlock, z0 = (float)s.bz * NyLawns::kBlock;
        if (lengthXZ(Vec3(x0 + 8.0f - eye.x, 0, z0 + 8.0f - eye.z)) > reach + 12.0f) continue;
        for (int k = 0; k < 64; ++k) if (s.grass[k]) out.push_back({ x0 + (float)(k % 8) * NyLawns::kTile, s.y[k], z0 + (float)(k / 8) * NyLawns::kTile });
    }
}

void NyLawnField::draw(Renderer& r) const {
    const RenderPass pass = r.pass();
    if (!m_gpu || !m_gpu->inst || !(m_edge + m_whole) || (pass != RenderPass::Prepass && pass != RenderPass::Scene)) return;
    if (!r.bindProgram(m_prog)) return;
    bind(r);
    r.setDecal(true, 0.0f);                                        // over the sheet, from however far, and still under a line limed on it
    gpu::Device* dev = r.device();
    dev->setInstanceBuffer(m_gpu->inst, 16);
    dev->setIndexBuffer(m_gpu->ib);
    if (m_edge)  dev->drawIndexedInstanced(kGrid * kGrid * 6, m_edge, 0, 0, 0);
    if (m_whole) dev->drawIndexedInstanced(6, m_whole, kGrid * kGrid * 6, 0, m_edge);
    r.setDecal(false);
    r.endProgram();
}

} // namespace pm
