// IBL.cpp - image based lighting. See IBL.h.
#include "IBL.h"
#include <cmath>
#include <algorithm>

namespace pm {

// Must match cbuffer CBIbl in ibl.hlsl and pbr.hlsli.
struct CBIblGPU {
    float gen[4];      // x face, y roughness, z source mip, w source size
    float params[4];   // x specular mip count, y intensity
};

// Only the values skyColour() actually reads count. Comparing the whole weather
// state instead looks safer but is not: snow cover and wetness change every
// frame while it is snowing and do not touch the sky at all, which had the
// environment rebuilding about twenty times a second for no change in output.
static bool skyMoved(const SkyState& a, const SkyState& b) {
    const float eps = 1.0e-3f;
    auto differs4 = [&](const float* x, const float* y) {
        for (int i = 0; i < 4; ++i) if (std::fabs(x[i] - y[i]) > eps) return true;
        return false;
    };
    auto differs1 = [&](float x, float y) { return std::fabs(x - y) > eps; };

    // A 128px cube cannot resolve sub-metre motion a kilometre up. Refresh
    // after about one texel of relative travel, or slow changes to the billows.
    if (differs1(a.clouds[0], b.clouds[0]) || differs1(a.cells[2], b.cells[2]) ||
        differs1(a.cells[3], b.cells[3]) || differs1(a.sunHeight,b.sunHeight)) return true;
    if (a.cells[2] > 0.f && (std::fabs(a.cells[0]-b.cells[0]) > 12.f ||
                             std::fabs(a.cells[1]-b.cells[1]) > 12.f)) return true;
    if (a.clouds[0] > 0.0f || a.cells[2] > 0.f) {
        const float dx = (a.eye[0] - a.clouds[1]) - (b.eye[0] - b.clouds[1]);
        const float dy = a.eye[1] - b.eye[1];
        const float dz = (a.eye[2] - a.clouds[2]) - (b.eye[2] - b.clouds[2]);
        if (dx*dx + dy*dy + dz*dz > 12.f*12.f || std::fabs(a.clouds[3] - b.clouds[3]) > 8.f)
            return true;
    }

    return differs4(a.lightDir, b.lightDir) ||
           differs4(a.lightColor, b.lightColor) ||
           differs4(a.sky, b.sky) ||
           differs1(a.atmos[0], b.atmos[0]) ||   // fog density veils the sun disc
           differs1(a.wet[2], b.wet[2]);         // lightning lights the whole dome
}

// ---------------------------------------------------------------------------
bool IBL::init(gpu::Device* dev, gpu::Device*, const std::wstring& shaderDir) {
    m_dev = dev; m_shaderDir = shaderDir;
    gpu::SamplerDesc sd;                 // trilinear, clamped
    m_samp = m_dev->sampler(sd);
    m_cb = m_dev->createConstantBuffer(sizeof(CBIblGPU));

    if (!createResources()) return false;
    if (!reloadShaders()) return false;

    buildBrdfLut();   // scene independent: once is enough
    return true;
}

bool IBL::createResources() {
    gpu::TextureDesc td;
    td.format = VK_FORMAT_R16G16B16A16_SFLOAT;
    td.usage = gpu::UsageSampled | gpu::UsageColor;
    td.layers = 6;
    td.cube = true;

    // ---- sky capture: full mip chain, because the prefilter picks a mip per
    // sample to keep the sun disc from sparkling through the rough levels ----
    td.width = td.height = kSkySize; td.mips = 0;
    m_skyTex = m_dev->createTexture(td);

    // ---- prefiltered specular: one mip per roughness step ----
    td.width = td.height = kSpecSize; td.mips = kSpecMips;
    m_specTex = m_dev->createTexture(td);

    // ---- irradiance: tiny, because a cosine convolution has no detail left ----
    td.width = td.height = kIrrSize; td.mips = 1;
    m_irrTex = m_dev->createTexture(td);

    // ---- BRDF LUT ----
    gpu::TextureDesc lt;
    lt.width = lt.height = kLutSize;
    lt.format = VK_FORMAT_R16G16_SFLOAT;
    lt.usage = gpu::UsageSampled | gpu::UsageColor;
    m_lutTex = m_dev->createTexture(lt);

    if (!m_skyTex || !m_specTex || !m_irrTex || !m_lutTex) { m_err = "ibl: texture creation failed"; return false; }
    return true;
}

bool IBL::reloadShaders() {
    const std::wstring path = m_shaderDir + L"ibl.hlsl";
    GpuProgram sky, pre, irr, lut;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSSkyFace",    nullptr, 0, sky, m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSPrefilter",  nullptr, 0, pre, m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSIrradiance", nullptr, 0, irr, m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSBrdfLut",    nullptr, 0, lut, m_err)) return false;

    m_progSkyFace.release();    m_progSkyFace    = sky;
    m_progPrefilter.release();  m_progPrefilter  = pre;
    m_progIrradiance.release(); m_progIrradiance = irr;
    m_progLut.release();        m_progLut        = lut;
    m_err.clear();

    // The LUT only depends on the BRDF, but the BRDF just changed under it.
    if (m_lutTex) buildBrdfLut();
    m_haveCapture = false;      // force a recapture with the new shaders
    return true;
}

void IBL::shutdown() {
    for (gpu::Texture** t : { &m_skyTex, &m_specTex, &m_irrTex, &m_lutTex })
        if (*t) { (*t)->release(); *t = nullptr; }
    m_progSkyFace.release(); m_progPrefilter.release();
    m_progIrradiance.release(); m_progLut.release();
    if (m_cb) { m_cb->release(); m_cb = nullptr; }
    m_samp = nullptr;
    m_dev = nullptr;
}

// ---------------------------------------------------------------------------
void IBL::setGenConstants(int face, float roughness, float sourceMip, float sourceSize) {
    CBIblGPU c = {};
    c.gen[0] = (float)face;
    c.gen[1] = roughness;
    c.gen[2] = sourceMip;
    c.gen[3] = sourceSize;
    c.params[0] = (float)m_specMips;
    c.params[1] = 1.0f;
    m_cb->update(&c, sizeof(c));
}

// A full screen triangle into one face of one mip. Nothing here reads depth,
// blends or culls.
void IBL::pass(gpu::View* rtv, int w, int h, const GpuProgram& prog) {
    m_dev->setRenderTargets(&rtv, 1, nullptr);
    m_dev->setViewport(0, 0, (float)w, (float)h);
    m_dev->setProgram(prog.prog);
    m_dev->draw(3);
}

static void fullscreenState(gpu::Device* dev) {
    gpu::RasterState rs; rs.cull = VK_CULL_MODE_NONE;
    dev->setRaster(rs);
    gpu::DepthState ds; ds.test = false; ds.write = false;
    dev->setDepth(ds);
    dev->setBlend(gpu::Blend::Opaque);
    dev->setTopology(gpu::Topology::Triangles);
}

void IBL::buildBrdfLut() {
    if (!m_progLut.prog) return;
    fullscreenState(m_dev);
    m_dev->setCB(5, m_cb);
    setGenConstants(0, 0.0f, 0.0f, (float)kSkySize);
    pass(m_lutTex->target(), kLutSize, kLutSize, m_progLut);
}

bool IBL::update(const SkyState& sky, bool force) {
    if (!m_progSkyFace.prog) return false;
    if (!force && m_haveCapture && !skyMoved(sky, m_captured)) return false;

    m_captured = sky;
    m_haveCapture = true;
    ++m_rebuilds;

    fullscreenState(m_dev);
    m_dev->setSampler(1, m_samp);
    m_dev->setCB(5, m_cb);

    // ---- 1. capture the sky into a cube ----
    // The frame and weather constant buffers are already bound by the renderer,
    // so this really is the same skyColour() the background is drawn with.
    m_dev->setTexture(4, nullptr);
    for (int f = 0; f < 6; ++f) {
        setGenConstants(f, 0.0f, 0.0f, (float)kSkySize);
        pass(m_skyTex->target(0, (uint32_t)f), kSkySize, kSkySize, m_progSkyFace);
    }
    m_dev->generateMips(m_skyTex);

    // ---- 2. prefilter, roughness rising with the mip ----
    m_dev->setTexture(4, m_skyTex->srv());
    for (int m = 0; m < m_specMips; ++m) {
        const float roughness = (m_specMips > 1) ? (float)m / (float)(m_specMips - 1) : 0.0f;
        const int size = std::max(1, kSpecSize >> m);
        for (int f = 0; f < 6; ++f) {
            setGenConstants(f, roughness, 0.0f, (float)kSkySize);
            pass(m_specTex->target((uint32_t)m, (uint32_t)f), size, size, m_progPrefilter);
        }
    }

    // ---- 3. diffuse irradiance ----
    // Convolving from mip 2 rather than mip 0: the result is a cosine lobe
    // either way, and the pre-blurred source needs far fewer samples to be
    // free of noise.
    for (int f = 0; f < 6; ++f) {
        setGenConstants(f, 0.0f, 2.0f, (float)kSkySize);
        pass(m_irrTex->target(0, (uint32_t)f), kIrrSize, kIrrSize, m_progIrradiance);
    }

    m_dev->setTexture(4, nullptr);
    return true;
}

void IBL::bindForShading(float intensity) {
    CBIblGPU c = {};
    c.gen[0] = c.gen[1] = c.gen[2] = 0.0f;
    c.gen[3] = (float)kSkySize;
    c.params[0] = (float)m_specMips;
    c.params[1] = intensity;
    m_cb->update(&c, sizeof(c));
    m_dev->setTexture(1, m_irrTex->srv());
    m_dev->setTexture(2, m_specTex->srv());
    m_dev->setTexture(3, m_lutTex->srv());
    m_dev->setSampler(1, m_samp);
    m_dev->setCB(5, m_cb);
}

} // namespace pm
