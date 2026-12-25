// RtEffects.cpp - see RtEffects.h.
#include "RtEffects.h"
#include <algorithm>
#include <cstring>
#include <cwchar>

namespace pm {

namespace {
// Must match cbuffer CBRt in rt_screen.hlsli.
struct CBRtGPU {
    float screen[4], frame[4], trace[4], filter[4];
    Mat4  prevViewProj;
    float prevCam[4], prevRight[4], prevUp[4], prevFwd[4], prevCam2[4];
};
uint32_t bytesPerPixel(VkFormat f) {
    return f == VK_FORMAT_R16G16B16A16_SFLOAT ? 8 : f == VK_FORMAT_R16_SFLOAT ? 2 : 1;
}
} // namespace

void applyRtPreset(RtPreset p, RtSettings& s) {
    const int view = s.view;
    s = RtSettings();
    s.view = view;
    if (p == RtPreset::Off) return;
    s.sun = s.lamps = s.reflections = true;
    if (p == RtPreset::High) s.ambient = s.bounce = true;
}

int rtPresetFromName(const wchar_t* name) {
    static const wchar_t* const k[3] = { L"off", L"low", L"high" };
    for (int i = 0; i < 3; ++i) if (name && _wcsicmp(name, k[i]) == 0) return i;
    return -1;
}

int rtPresetOf(const RtSettings& s) {
    for (int i = 0; i < 3; ++i) {
        RtSettings q; applyRtPreset((RtPreset)i, q);
        if (q.sun == s.sun && q.lamps == s.lamps && q.ambient == s.ambient && q.reflections == s.reflections && (!q.ambient || q.bounce == s.bounce)) return i;
    }
    return -1;
}

float RtEffects::flags(const RtSettings& s) {
    return (float)((s.sun ? 1 : 0) | (s.lamps ? 2 : 0) | (s.ambient ? 4 : 0) | (s.reflections ? 8 : 0));
}

bool RtEffects::init(gpu::Device* dev, const std::wstring& dir, int w, int h) {
    m_dev = dev; m_dir = dir; m_w = std::max(1, w); m_h = std::max(1, h);
    m_cb = dev->createConstantBuffer(sizeof(CBRtGPU));
    return m_cb && reloadShaders();
}

bool RtEffects::reloadShaders() {
    if (!m_dev) return true;
    const std::wstring trace = m_dir + L"rt_trace.hlsl", noise = m_dir + L"rt_denoise.hlsl";
    struct { const std::wstring* file; const char* entry; GpuProgram* to; } all[] = {
        { &trace, "PSSun", &m_trace[Sun] }, { &trace, "PSLamps", &m_trace[Lamps] }, { &trace, "PSAmbient", &m_trace[Ambient] },
        { &trace, "PSReflect", &m_trace[Mirror] }, { &trace, "PSView", &m_view }, { &noise, "PSTemporal", &m_temporal },
        { &noise, "PSAtrous", &m_atrous }, { &noise, "PSResolve", &m_resolve }, { &noise, "PSKeep", &m_keep } };
    GpuProgram made[9];
    for (int i = 0; i < 9; ++i)
        if (!compileGpuProgram(m_dev, *all[i].file, "VSFullscreen", all[i].entry, nullptr, 0, made[i], m_err)) {
            for (int k = 0; k < i; ++k) made[k].release();
            return false;
        }
    for (int i = 0; i < 9; ++i) { all[i].to->release(); *all[i].to = made[i]; }
    m_err.clear();
    return true;
}

bool RtEffects::make(gpu::Texture*& t, VkFormat f, uint32_t layers) {
    if (t) return true;
    gpu::TextureDesc td;
    td.width = (uint32_t)m_w; td.height = (uint32_t)m_h; td.layers = layers; td.format = f;
    td.usage = gpu::UsageSampled | gpu::UsageColor;
    t = m_dev->createTexture(td);
    if (!t) { m_err = "rays: out of memory for the targets"; return false; }
    m_bytes += (uint64_t)m_w * m_h * layers * bytesPerPixel(f);
    return true;
}

bool RtEffects::makeSignal(int s) {
    Signal& g = m_sig[s];
    for (int i = 0; i < 2; ++i)
        if (!make(g.colour[i], VK_FORMAT_R16G16B16A16_SFLOAT) || !make(g.length[i], VK_FORMAT_R8_UNORM)) return false;
    return true;
}

void RtEffects::dropSignal(int s) {
    Signal& g = m_sig[s];
    for (int i = 0; i < 2; ++i) {
        if (g.colour[i]) { g.colour[i]->release(); g.colour[i] = nullptr; m_bytes -= (uint64_t)m_w * m_h * 8; }
        if (g.length[i]) { g.length[i]->release(); g.length[i] = nullptr; m_bytes -= (uint64_t)m_w * m_h; }
    }
    g.live = false;
}

void RtEffects::resize(int w, int h) {
    for (int i = 0; i < Signals; ++i) dropSignal(i);
    for (gpu::Texture** t : { &m_raw, &m_tmp[0], &m_tmp[1], &m_prevZ, &m_screen, &m_light, &m_sunOut })
        if (*t) { (*t)->release(); *t = nullptr; }
    m_bytes = 0; m_havePrev = false;
    m_w = std::max(1, w); m_h = std::max(1, h);
}

void RtEffects::shutdown() {
    if (!m_dev) return;
    resize(m_w, m_h);
    for (GpuProgram& p : m_trace) p.release();
    for (GpuProgram* p : { &m_view, &m_temporal, &m_atrous, &m_resolve, &m_keep }) p->release();
    if (m_cb) { m_cb->release(); m_cb = nullptr; }
    m_dev = nullptr;
}

void RtEffects::constants(const RtSettings& s, float x, float y, float z, float w, bool cut) {
    CBRtGPU c = {};
    c.screen[0] = 1.0f / m_w; c.screen[1] = 1.0f / m_h; c.screen[2] = (float)m_w; c.screen[3] = (float)m_h;
    c.frame[0] = (float)(m_frame & 1023); c.frame[1] = cut ? 1.0f : 0.0f;
    c.trace[0] = s.bounce ? 1.0f : 0.0f; c.trace[1] = s.reach; c.trace[2] = s.mirrorRough; c.trace[3] = (float)s.view;
    c.filter[0] = x; c.filter[1] = y; c.filter[2] = z; c.filter[3] = w;
    c.prevViewProj = m_prev.viewProj;
    memcpy(c.prevCam, m_prev.pos, sizeof(c.prevCam));
    memcpy(c.prevFwd, m_prev.fwd, sizeof(c.prevFwd));
    for (int i = 0; i < 3; ++i) { c.prevRight[i] = m_prev.right[i] * m_prev.right[3]; c.prevUp[i] = m_prev.up[i] * m_prev.up[3]; }
    c.prevCam2[0] = m_prev.jitter[0]; c.prevCam2[1] = m_prev.jitter[1];
    m_cb->update(&c, sizeof(c));
    m_dev->setCB(10, m_cb);
}

void RtEffects::pass(gpu::View* const* rtv, int n, const GpuProgram& p) {
    m_dev->setRenderTargets(rtv, n, nullptr);
    m_dev->setViewport(0, 0, (float)m_w, (float)m_h);
    m_dev->setProgram(p.prog);
    m_dev->draw(3);
}

void RtEffects::begin(gpu::View* geometry) {
    gpu::RasterState rs; rs.cull = VK_CULL_MODE_NONE;
    m_dev->setRaster(rs);
    m_dev->setDepth(gpu::DepthState{ false, false, VK_COMPARE_OP_LESS_OR_EQUAL });
    m_dev->setBlend(gpu::Blend::Opaque);
    m_dev->setTopology(gpu::Topology::Triangles);
    m_dev->setTexture(11, geometry);
}

void RtEffects::end() { m_dev->clearTextures(5, 2); m_dev->clearTextures(10, 6); }

// m_raw holds what the rays found. Ends up in `out`.
void RtEffects::denoise(int i, const RtSettings& s, int passes, gpu::View* out) {
    static const float kLongest[Signals] = { 14.0f, 28.0f, 48.0f, 32.0f };
    Signal& g = m_sig[i];
    const int was = m_now ^ 1;
    constants(s, 0.0f, (float)i, kLongest[i], 0.0f, !m_havePrev || !g.live);
    m_dev->setTexture(12, m_raw->srv());
    m_dev->setTexture(13, g.colour[was]->srv());
    m_dev->setTexture(14, g.length[was]->srv());
    m_dev->setTexture(15, m_prevZ->srv());
    gpu::View* two[2] = { g.colour[m_now]->target(), g.length[m_now]->target() };
    pass(two, 2, m_temporal);
    g.live = true;
    m_dev->clearTextures(12, 4);
    m_dev->setTexture(14, g.length[m_now]->srv());
    gpu::Texture* from = g.colour[m_now];
    for (int k = 0; k < passes; ++k) {
        const bool last = k + 1 == passes;
        constants(s, (float)(1 << k), (float)i, k == 0 ? 1.0f : 0.0f, last ? 1.0f : 0.0f, false);
        m_dev->setTexture(12, from->srv());
        gpu::View* to = last ? out : m_tmp[k & 1]->target();
        pass(&to, 1, m_atrous);
        m_dev->setTexture(12, nullptr);
        from = m_tmp[k & 1];
    }
    m_dev->setTexture(14, nullptr);
}

void RtEffects::render(const RtSettings& s, const RtCamera& cam, gpu::View* geometry, gpu::View* ao) {
    if (!ready()) return;
    const bool on[Signals] = { s.sun, s.lamps, s.ambient, s.reflections };
    const VkFormat f = VK_FORMAT_R16G16B16A16_SFLOAT;
    if (!make(m_raw, f) || !make(m_tmp[0], f) || !make(m_tmp[1], f) || !make(m_prevZ, VK_FORMAT_R16_SFLOAT) || !make(m_screen, f)) return;
    if (s.sun && !make(m_sunOut, f)) return;
    if (!make(m_light, f, 3)) return;
    for (int i = 0; i < Signals; ++i) { if (on[i]) { if (!makeSignal(i)) return; } else dropSignal(i); }

    m_cam = cam;
    ++m_frame; m_now ^= 1;
    begin(geometry);
    // Rays, and what is made of them, one effect after another: they share the
    // targets in between.
    static const int kPasses[Signals] = { 3, 4, 5, 3 };
    for (int i = 0; i < Signals; ++i) {
        if (!on[i]) continue;
        constants(s, 0, (float)i, 0, 0, false);
        gpu::View* raw = m_raw->target();
        pass(&raw, 1, m_trace[i]);
        denoise(i, s, kPasses[i], i == Sun ? m_sunOut->target() : m_light->target(0, i == Mirror ? 0u : i == Lamps ? 1u : 2u));
    }
    m_dev->setTexture(12, m_sunOut ? m_sunOut->srv() : nullptr);
    m_dev->setTexture(13, ao);
    gpu::View* t5 = m_screen->target();
    pass(&t5, 1, m_resolve);
    m_dev->clearTextures(12, 2);
    gpu::View* z = m_prevZ->target();
    pass(&z, 1, m_keep);
    end();
    m_prev = cam; m_havePrev = true;
}

void RtEffects::view(const RtSettings& s, gpu::View* target, gpu::View* geometry) {
    if (!ready()) return;
    begin(geometry);
    constants(s, 0, 0, 0, 0, true);
    pass(&target, 1, m_view);
    end();
}

} // namespace pm
