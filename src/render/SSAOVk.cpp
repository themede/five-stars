// SSAOVk.cpp - depth prepass targets, ambient occlusion and contact shadows on
// the Vulkan backend. See SSAO.h.
#if PM_VULKAN
#include "SSAO.h"
#include <algorithm>

namespace pm {

// Must match cbuffer CBAO in ao.hlsl.
struct CBAOGPU {
    float params[4];   // x radius, y intensity, z contact length, w unused
    float screen[4];   // xy 1/size, zw size
};

bool SSAO::init(gpu::Device* dev, gpu::Device*, const std::wstring& shaderDir, int width, int height, int samples) {
    m_dev = dev; m_shaderDir = shaderDir;
    m_samples = std::max(1, samples);

    // Point, not linear: a filtered normal or depth between two surfaces is
    // a value that exists on neither of them, and the horizon search reacts
    // to that as a hard occluder.
    gpu::SamplerDesc sd;
    sd.filter = VK_FILTER_NEAREST; sd.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    m_samp = m_dev->sampler(sd);
    m_cb = m_dev->createConstantBuffer(sizeof(CBAOGPU));
    {
        const uint8_t white[4] = { 255, 255, 0, 255 };   // ao = 1, contact = 1
        gpu::TextureDesc td;
        const void* data[1] = { white };
        m_whiteTex = m_dev->createTexture(td, data);
        if (!m_whiteTex) { m_err = "ssao: white texture creation failed"; return false; }
    }

    if (!createTargets(width, height)) return false;
    if (!reloadShaders()) return false;
    return true;
}

bool SSAO::createTargets(int width, int height) {
    m_width = std::max(1, width);
    m_height = std::max(1, height);

    gpu::TextureDesc td;
    td.width = (uint32_t)m_width; td.height = (uint32_t)m_height;
    td.usage = gpu::UsageSampled | gpu::UsageColor;

    // ---- prepass: world normal in rgb, view depth in a ----
    td.format = VK_FORMAT_R16G16B16A16_SFLOAT;   // depth in metres needs the range
    td.samples = (uint32_t)m_samples;
    m_gbufTex = m_dev->createTexture(td);
    if (!m_gbufTex) { m_err = "ssao: prepass target creation failed"; return false; }
    td.samples = 1;
    if (m_samples > 1) {
        m_flatTex = m_dev->createTexture(td);
        if (!m_flatTex) { m_err = "ssao: prepass resolve target creation failed"; return false; }
    }

    // ---- AO and its blurred copy ----
    td.format = VK_FORMAT_R8G8B8A8_UNORM;
    m_aoTex = m_dev->createTexture(td);
    m_blurTex = m_dev->createTexture(td);
    if (!m_aoTex || !m_blurTex) { m_err = "ssao: AO target creation failed"; return false; }
    return true;
}

void SSAO::releaseTargets() {
    for (gpu::Texture** t : { &m_gbufTex, &m_flatTex, &m_aoTex, &m_blurTex })
        if (*t) { (*t)->release(); *t = nullptr; }
}

bool SSAO::resize(int width, int height) {
    if (width <= 0 || height <= 0) return true;
    releaseTargets();
    return createTargets(width, height);
}

bool SSAO::reloadShaders() {
    const std::wstring path = m_shaderDir + L"ao.hlsl";
    GpuProgram res, ao, blur;
    if (m_samples > 1 &&
        !compileGpuProgram(m_dev, path, "VSFullscreen", "PSResolve", nullptr, 0, res, m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSMain", nullptr, 0, ao,   m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSBlur", nullptr, 0, blur, m_err)) return false;

    if (m_samples > 1) { m_progResolve.release(); m_progResolve = res; }
    m_progAO.release();   m_progAO   = ao;
    m_progBlur.release(); m_progBlur = blur;
    m_err.clear();
    return true;
}

void SSAO::shutdown() {
    releaseTargets();
    if (m_whiteTex) { m_whiteTex->release(); m_whiteTex = nullptr; }
    m_progResolve.release(); m_progAO.release(); m_progBlur.release();
    if (m_cb) { m_cb->release(); m_cb = nullptr; }
    m_samp = nullptr;
    m_dev = nullptr;
}

gpu::View* SSAO::geometrySRV() const {
    // Single sampled by construction: the resolve above flattens the MSAA copy
    // every frame, so a caller can Load() this without a per-sample path.
    gpu::Texture* t = (m_samples > 1) ? m_flatTex : m_gbufTex;
    return t ? t->srv() : nullptr;
}

gpu::View* SSAO::aoSRV() const {
    // Always the full sized target, even when AO is off - it is cleared to white
    // instead. A 1x1 stand-in would look like the obvious saving and is a trap:
    // the shading pass reads this with Load(), which returns zero outside the
    // texture rather than clamping, so every pixel but one would come back
    // fully occluded.
    if (!m_aoTex) return m_whiteTex ? m_whiteTex->srv() : nullptr;
    return m_set.blur ? m_blurTex->srv() : m_aoTex->srv();
}

// ---------------------------------------------------------------------------
void SSAO::setConstants() {
    CBAOGPU c = {};
    c.params[0] = m_set.radius;
    c.params[1] = m_set.intensity;
    c.params[2] = m_set.contact ? m_set.contactLen : 0.0f;
    c.params[3] = 0.0f;
    c.screen[0] = 1.0f / (float)m_width;
    c.screen[1] = 1.0f / (float)m_height;
    c.screen[2] = (float)m_width;
    c.screen[3] = (float)m_height;
    m_cb->update(&c, sizeof(c));
}

void SSAO::pass(gpu::View* rtv, int w, int h, const GpuProgram& prog) {
    m_dev->setRenderTargets(&rtv, 1, nullptr);
    m_dev->setViewport(0, 0, (float)w, (float)h);
    m_dev->setProgram(prog.prog);
    m_dev->draw(3);
}

void SSAO::compute() {
    if (!m_progAO.prog) return;

    gpu::RasterState rs; rs.cull = VK_CULL_MODE_NONE;
    m_dev->setRaster(rs);
    gpu::DepthState ds; ds.test = false; ds.write = false;
    m_dev->setDepth(ds);
    m_dev->setBlend(gpu::Blend::Opaque);
    m_dev->setTopology(gpu::Topology::Triangles);
    m_dev->setSampler(1, m_samp);
    m_dev->setCB(10, m_cb);   // b10: b6 is the water
    setConstants();

    // ---- 1. flatten the multisampled prepass ----
    // Always, even with AO switched off: the geometry buffer is not only the
    // AO pass's input any more, the weather particles read it to fade out
    // where they meet solid geometry.
    if (m_samples > 1) {
        m_dev->setTexture(3, m_gbufTex->srv());
        pass(m_flatTex->target(), m_width, m_height, m_progResolve);
        m_dev->setTexture(3, nullptr);
    }
    gpu::View* geo = geometrySRV();

    if (!m_set.enabled) {
        const float unoccluded[4] = { 1.0f, 1.0f, 0.0f, 1.0f };
        m_dev->clearColor(m_aoTex->target(), unoccluded);
        m_dev->clearColor(m_blurTex->target(), unoccluded);
        return;
    }

    // ---- 2. AO and contact shadows ----
    m_dev->setTexture(2, geo);
    pass(m_aoTex->target(), m_width, m_height, m_progAO);

    // ---- 3. depth aware blur ----
    if (m_set.blur) {
        m_dev->setTexture(4, m_aoTex->srv());
        pass(m_blurTex->target(), m_width, m_height, m_progBlur);
        m_dev->setTexture(4, nullptr);
    }
    m_dev->setTexture(2, nullptr);
}

} // namespace pm
#endif // PM_VULKAN
