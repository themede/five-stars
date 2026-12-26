// PostFX.cpp - the HDR back end. See PostFX.h.
#include "PostFX.h"
#include "GpuProfiler.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace pm {

const char* tonemapperName(Tonemapper t) {
    switch (t) {
        case Tonemapper::ACES:     return "ACES";
        case Tonemapper::Hable:    return "Hable";
        case Tonemapper::Reinhard: return "Reinhard";
        default:                   return "none";
    }
}

// Must match cbuffer CBCamera in post.hlsl.
struct CBCameraGPU {
    Mat4  prevViewProj;
    Mat4  curViewProj;
    float ray0[4];    // xyz forward, w focus distance
    float rayX[4];    // xyz right,   w focus range
    float rayY[4];    // xyz up,      w max CoC
    float posT[4];    // xyz camera position, w motion blur strength
    float grade[4];   // x contrast, y saturation, z grain, w aspect
    float grade2[4];  // x elapsed time
    float ssr[4];     // x max roughness, y thickness, z stride, w intensity
    float taa[4];     // xy jitter in uv, z history feedback, w unused
    float rideNow[4][4];    // rows: axes, w half size; middle, w 1 when there is one
    float rideWas[4][4];
};

// Must match cbuffer CBPost in post.hlsl. Five float4 registers, no padding
// needed because every member lands inside one.
struct CBPostGPU {
    float texel[2];
    float bloomStrength;
    float bloomThreshold;

    float bloomKnee;
    float deltaTime;
    float adaptUp;
    float adaptDown;

    float minLogLum;
    float maxLogLum;
    float exposureComp;
    float manualEV;

    float autoExposure;
    float tonemapper;
    float dither;
    float lumTopMip;

    float middleGrey;
    float minExposure;
    float maxExposure;
    float sceneEV;
};

template <class T> static void releaseTex(T*& t) { if (t) { t->release(); t = nullptr; } }

// ---------------------------------------------------------------------------
bool PostFX::init(gpu::Device* dev, gpu::Device*, const std::wstring& shaderDir, int width, int height, int maxSamples) {
    m_dev = dev; m_shaderDir = shaderDir;

    // How much MSAA the device will give us on a float target. The back buffer
    // itself is single sampled: multisampling belongs to the HDR buffer,
    // because resolving after tone mapping is what would throw the extra range
    // away again.
    m_samples = 1;
    const int cap = (int)m_dev->maxSamples(VK_FORMAT_R16G16B16A16_SFLOAT);
    for (int want = (maxSamples > 4 ? 4 : maxSamples); want >= 2; want >>= 1)
        if (want <= cap) { m_samples = want; break; }

    gpu::SamplerDesc sd;                 // trilinear, clamped
    m_sampLinear = m_dev->sampler(sd);
    m_cb = m_dev->createConstantBuffer(sizeof(CBPostGPU));
    m_cbCamera = m_dev->createConstantBuffer(sizeof(CBCameraGPU));

    // A 1x1 black texture stands in for the bloom pyramid when bloom is off, so
    // the composite pass needs no second permutation.
    {
        const uint16_t zero[4] = { 0, 0, 0, 0 };   // half precision zeroes
        gpu::TextureDesc td; td.format = VK_FORMAT_R16G16B16A16_SFLOAT;
        const void* data[1] = { zero };
        m_blackTex = m_dev->createTexture(td, data);
        if (!m_blackTex) { m_err = "post: black texture creation failed"; return false; }
    }

    // ---- metering: a 256x256 log luminance pyramid, averaged by its mips ----
    {
        gpu::TextureDesc td;
        td.width = td.height = kLumSize;
        td.mips = 0;                        // 0 = full chain down to 1x1
        td.format = VK_FORMAT_R16_SFLOAT;
        td.usage = gpu::UsageSampled | gpu::UsageColor;
        m_lumTex = m_dev->createTexture(td);
        if (!m_lumTex) { m_err = "post: luminance texture creation failed"; return false; }
        m_lumMips = (int)m_lumTex->desc().mips;
    }

    // ---- adapted exposure: two 1x1 pixels, ping ponged ----
    for (int i = 0; i < 2; ++i) {
        gpu::TextureDesc td;
        td.format = VK_FORMAT_R32_SFLOAT;
        td.usage = gpu::UsageSampled | gpu::UsageColor;
        m_adaptTex[i] = m_dev->createTexture(td);
        if (!m_adaptTex[i]) { m_err = "post: adaptation texture creation failed"; return false; }
        // start already adapted to middle grey, so frame one is not a flash
        const float grey[4] = { -2.474f, 0.0f, 0.0f, 0.0f };   // log2(0.18)
        m_dev->clearColor(m_adaptTex[i]->target(), grey);
    }
    for (int i = 0; i < gpu::kFrames; ++i) {
        m_readback[i] = m_dev->createBuffer(4, gpu::BufReadback);
        m_readbackFrame[i] = ~0ull;
    }

    if (!createTargets(width, height)) return false;
    if (!reloadShaders()) return false;
    return true;
}

bool PostFX::reloadShaders() {
    const std::wstring path = m_shaderDir + L"post.hlsl";
    GpuProgram resolve, lum, adapt, pre, down, up, comp;

    if (m_samples > 1 &&
        !compileGpuProgram(m_dev, path, "VSFullscreen", "PSResolve",        nullptr, 0, resolve, m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSLuminance",      nullptr, 0, lum,     m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSAdapt",          nullptr, 0, adapt,   m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSBloomPrefilter", nullptr, 0, pre,     m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSBloomDown",      nullptr, 0, down,    m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSBloomUp",        nullptr, 0, up,      m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSComposite",      nullptr, 0, comp,    m_err)) return false;

    GpuProgram mb, dof;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSMotionBlur",     nullptr, 0, mb,      m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSDepthOfField",   nullptr, 0, dof,     m_err)) return false;
    GpuProgram ssr, taa;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSReflections",    nullptr, 0, ssr,     m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSTaa",            nullptr, 0, taa,     m_err)) return false;
    m_progMotionBlur.release(); m_progMotionBlur = mb;
    m_progTaa.release();        m_progTaa        = taa;
    m_progDof.release();        m_progDof        = dof;
    m_progSsr.release();        m_progSsr        = ssr;

    if (m_samples > 1) { m_progResolve.release(); m_progResolve = resolve; }
    m_progLum.release();       m_progLum       = lum;
    m_progAdapt.release();     m_progAdapt     = adapt;
    m_progPrefilter.release(); m_progPrefilter = pre;
    m_progDown.release();      m_progDown      = down;
    m_progUp.release();        m_progUp        = up;
    m_progComposite.release(); m_progComposite = comp;
    m_err.clear();
    return true;
}

bool PostFX::createTargets(int width, int height) {
    m_width = std::max(1, width);
    m_height = std::max(1, height);

    gpu::TextureDesc td;
    td.width = (uint32_t)m_width; td.height = (uint32_t)m_height;
    td.format = VK_FORMAT_R16G16B16A16_SFLOAT;
    td.usage = gpu::UsageSampled | gpu::UsageColor;

    // ---- scene colour, and its resolve destination when multisampled ----
    td.samples = (uint32_t)m_samples;
    m_hdrTex = m_dev->createTexture(td);
    if (!m_hdrTex) { m_err = "post: HDR target creation failed"; return false; }
    td.samples = 1;
    if (m_samples > 1) {
        m_resolvedTex = m_dev->createTexture(td);
        if (!m_resolvedTex) { m_err = "post: resolve target creation failed"; return false; }
    }

    // ---- full resolution ping pong for the camera effects ----
    for (int i = 0; i < 2; ++i) {
        m_workTex[i] = m_dev->createTexture(td);
        if (!m_workTex[i]) { m_err = "post: camera effect target creation failed"; return false; }
    }

    // ---- TAA history, one to read and one to write ----
    // Same float format as the scene: the history holds linear radiance, and
    // rounding it to 8 bit would put a floor under how much of a sub-pixel
    // difference the accumulation can still represent.
    for (int i = 0; i < 2; ++i) {
        m_taaTex[i] = m_dev->createTexture(td);
        if (!m_taaTex[i]) { m_err = "post: TAA history creation failed"; return false; }
    }
    // A resized history is a history of a different image.
    m_taaReset = true;

    // ---- bloom pyramid, each level half the previous one ----
    m_bloomLevels = 0;
    for (int i = 0; i < kBloomLevels; ++i) {
        const int w = m_width >> (i + 1);
        const int h = m_height >> (i + 1);
        if (w < 4 || h < 4) break;
        gpu::TextureDesc bd;
        bd.width = (uint32_t)w; bd.height = (uint32_t)h;
        bd.format = VK_FORMAT_B10G11R11_UFLOAT_PACK32;   // bloom is positive and blurry
        bd.usage = gpu::UsageSampled | gpu::UsageColor;
        m_bloomTex[i] = m_dev->createTexture(bd);
        if (!m_bloomTex[i]) break;
        m_bloomW[i] = w; m_bloomH[i] = h;
        m_bloomLevels = i + 1;
    }
    return true;
}

void PostFX::releaseTargets() {
    for (int i = 0; i < 2; ++i) { releaseTex(m_workTex[i]); releaseTex(m_taaTex[i]); }
    releaseTex(m_hdrTex);
    releaseTex(m_resolvedTex);
    for (int i = 0; i < kBloomLevels; ++i) {
        releaseTex(m_bloomTex[i]);
        m_bloomW[i] = m_bloomH[i] = 0;
    }
    m_bloomLevels = 0;
}

bool PostFX::resize(int width, int height) {
    if (width <= 0 || height <= 0) return true;
    releaseTargets();
    return createTargets(width, height);
}

void PostFX::shutdown() {
    releaseTargets();
    releaseTex(m_lumTex);
    for (int i = 0; i < 2; ++i) releaseTex(m_adaptTex[i]);
    for (int i = 0; i < gpu::kFrames; ++i) releaseTex(m_readback[i]);
    releaseTex(m_blackTex);
    m_progResolve.release(); m_progLum.release(); m_progAdapt.release();
    m_progPrefilter.release(); m_progDown.release(); m_progUp.release();
    m_progComposite.release();
    m_progMotionBlur.release(); m_progDof.release(); m_progSsr.release();
    m_progTaa.release();
    releaseTex(m_cb); releaseTex(m_cbCamera);
    m_sampLinear = nullptr;
    m_dev = nullptr;
}

float PostFX::exposure() const {
    float autoExp   = m_set.middleGrey / std::max(std::exp2(m_readbackLogLum), 1e-5f);
    float manualExp = std::exp2(-m_set.manualEV);
    float e = (m_set.autoExposure ? autoExp : manualExp)
            * std::exp2(m_set.exposureComp + m_set.sceneEV);
    return clampf(e, std::max(m_set.minExposure, 1e-4f),
                  std::max(m_set.maxExposure, m_set.minExposure));
}

// ---------------------------------------------------------------------------
void PostFX::setCamera(const Mat4& prevViewProj, const Mat4& curViewProj, const Vec3& camPos,
                       const Vec3& fwd, const Vec3& right, const Vec3& up,
                       float aspect, float time) {
    m_prevViewProj = prevViewProj;
    m_curViewProj  = curViewProj;
    m_camPos = camPos; m_camFwd = fwd; m_camRight = right; m_camUp = up;
    m_aspect = aspect; m_time = time;
}

void PostFX::ride(int who, const Vec3& pos, const Quat& rot, const Vec3& half) {
    const Ride now{ who, pos, rot, half };
    m_rideWas = who >= 0 && m_ride.who == who && lengthSq(pos - m_ride.pos) < 25.0f ? m_ride : now;   // another car, or it was set down elsewhere
    m_ride = now;
}

// Halton is the usual choice for this and it earns it: any prefix of the
// sequence is already spread evenly over the pixel, so the average is
// unbiased after four frames as well as after eight. A regular grid would
// only be unbiased at the end of a full cycle and visibly crawl before then.
static float haltonAt(int index, int base) {
    float f = 1.0f, r = 0.0f;
    while (index > 0) {
        f /= (float)base;
        r += f * (float)(index % base);
        index /= base;
    }
    return r;
}

void PostFX::jitterPixels(float& x, float& y) const {
    if (!m_set.taa) { x = y = 0.0f; return; }
    const int n = (m_frameIndex % 8) + 1;    // index 0 of Halton is 0, 0
    x = haltonAt(n, 2) - 0.5f;
    y = haltonAt(n, 3) - 0.5f;
}

void PostFX::setCameraConstants() {
    CBCameraGPU c = {};
    c.prevViewProj = m_prevViewProj;
    c.curViewProj  = m_curViewProj;
    c.ray0[0] = m_camFwd.x;   c.ray0[1] = m_camFwd.y;   c.ray0[2] = m_camFwd.z;
    c.ray0[3] = (m_set.focusDist > 0.01f) ? m_set.focusDist : 6.0f;
    c.rayX[0] = m_camRight.x; c.rayX[1] = m_camRight.y; c.rayX[2] = m_camRight.z;
    c.rayX[3] = m_set.focusRange;
    c.rayY[0] = m_camUp.x;    c.rayY[1] = m_camUp.y;    c.rayY[2] = m_camUp.z;
    c.rayY[3] = m_set.maxCoc;
    c.posT[0] = m_camPos.x;   c.posT[1] = m_camPos.y;   c.posT[2] = m_camPos.z;
    c.posT[3] = m_set.motionStrength;
    c.grade[0] = m_set.contrast;
    c.grade[1] = m_set.saturation;
    c.grade[2] = m_set.grain;
    c.grade[3] = m_aspect;
    c.grade2[0] = m_time;
    c.ssr[0] = m_set.ssrMaxRough;
    c.ssr[1] = m_set.ssrThickness;
    c.ssr[2] = m_set.ssrStride;
    c.ssr[3] = m_set.ssrIntensity;
    float jx = 0.0f, jy = 0.0f;
    jitterPixels(jx, jy);
    c.taa[0] = jx / (float)m_width;
    c.taa[1] = jy / (float)m_height;
    // On the first frame after a reset there is no history, and a history of
    // black is not "no history" - it is a dark frame that then takes a second
    // to fade out. Zero feedback for one frame instead.
    c.taa[2] = m_taaReset ? 0.0f : m_set.taaFeedback;
    if (m_ride.who >= 0) for (const bool was : { false, true }) {
        const Ride& r = was ? m_rideWas : m_ride;
        auto* m = was ? c.rideWas : c.rideNow;
        const Vec3 row[4] = { rotate(r.rot, Vec3(1, 0, 0)), rotate(r.rot, Vec3(0, 1, 0)), rotate(r.rot, Vec3(0, 0, 1)), r.pos };
        const float last[4] = { r.half.x, r.half.y, r.half.z, 1.0f };
        for (int i = 0; i < 4; ++i) { m[i][0] = row[i].x; m[i][1] = row[i].y; m[i][2] = row[i].z; m[i][3] = last[i]; }
    }
    m_cbCamera->update(&c, sizeof(c));
}

void PostFX::setConstants(float texelX, float texelY, float dt) {
    CBPostGPU c;
    c.texel[0] = texelX;
    c.texel[1] = texelY;
    c.bloomStrength  = m_set.bloom ? m_set.bloomStrength : 0.0f;
    c.bloomThreshold = m_set.bloomThreshold;
    c.bloomKnee      = m_set.bloomKnee;
    c.deltaTime      = dt;
    c.adaptUp        = m_set.adaptUp;
    c.adaptDown      = m_set.adaptDown;
    c.minLogLum      = m_set.minLogLum;
    c.maxLogLum      = m_set.maxLogLum;
    c.exposureComp   = m_set.exposureComp;
    c.manualEV       = m_set.manualEV;
    c.autoExposure   = m_set.autoExposure ? 1.0f : 0.0f;
    c.tonemapper     = (float)(int)m_set.tonemap;
    c.dither         = m_set.dither ? 1.0f : 0.0f;
    c.lumTopMip      = (float)(m_lumMips - 1);
    c.middleGrey     = m_set.middleGrey;
    c.minExposure    = m_set.minExposure;
    c.maxExposure    = m_set.maxExposure;
    c.sceneEV        = m_set.sceneEV;
    m_cb->update(&c, sizeof(c));
}

// One full screen triangle into `rtv`. The constants are taken as they stand
// at the draw, so a pass sees exactly what was set just before it.
void PostFX::pass(gpu::View* rtv, int w, int h, const GpuProgram& prog) {
    m_dev->setRenderTargets(&rtv, 1, nullptr);
    m_dev->setViewport(0, 0, (float)w, (float)h);
    m_dev->setProgram(prog.prog);
    m_dev->draw(3);
}

void PostFX::render(gpu::View* dst, int dstW, int dstH, float dt) {
    if (!m_progComposite.prog) return;

    auto time = [&](GpuPass p) { if (m_profiler) m_profiler->begin(p); };
    time(GpuPass::Taa);

    // Nothing in this stage uses a vertex buffer, a depth buffer or culling.
    gpu::RasterState rs; rs.cull = VK_CULL_MODE_NONE;
    m_dev->setRaster(rs);
    gpu::DepthState ds; ds.test = false; ds.write = false;
    m_dev->setDepth(ds);
    m_dev->setBlend(gpu::Blend::Opaque);
    m_dev->setTopology(gpu::Topology::Triangles);
    m_dev->setSampler(1, m_sampLinear);
    m_dev->setCB(4, m_cb);

    const float texelX = 1.0f / (float)m_width;
    const float texelY = 1.0f / (float)m_height;

    // ---- 1. resolve -------------------------------------------------------
    if (m_samples > 1) {
        setConstants(texelX, texelY, dt);
        m_dev->setTexture(0, nullptr);
        m_dev->setTexture(1, m_hdrTex->srv());
        pass(m_resolvedTex->target(), m_width, m_height, m_progResolve);
        m_dev->setTexture(1, nullptr);
    }

    gpu::View* scene = sceneSRV();

    // ---- 1a. temporal AA --------------------------------------------------
    // Before the lens effects, not after. The history has to be of the SCENE:
    // accumulate after a depth of field pass and the blur compounds frame on
    // frame, because each frame blurs what the last one already blurred.
    if (m_set.taa && m_progTaa.prog && m_geometry) {
        m_dev->setCB(9, m_cbCamera);
        setCameraConstants();
        setConstants(texelX, texelY, dt);
        const int hist = m_taaIndex;
        const int next = m_taaIndex ^ 1;
        m_dev->setTexture(0, scene);
        m_dev->setTexture(5, m_geometry);
        m_dev->setTexture(6, m_taaTex[hist]->srv());
        pass(m_taaTex[next]->target(), m_width, m_height, m_progTaa);
        m_dev->setTexture(6, nullptr);
        m_dev->setTexture(5, nullptr);
        m_dev->setTexture(0, nullptr);
        m_taaIndex = next;
        m_taaReset = false;
        scene = m_taaTex[next]->srv();
    }

    // ---- 1b. camera effects ----------------------------------------------
    // Reflections, motion blur, then depth of field, chained through a ping
    // pong. All need the prepass geometry; without it they simply do not run,
    // which is what keeps the chain valid on the frames before the prepass has
    // filled it.
    if (m_geometry) {
        m_dev->setCB(9, m_cbCamera);
        m_dev->setTexture(5, m_geometry);
        setCameraConstants();
        int cur = -1;

        // Reflections first: they belong to the scene, so the lens effects that
        // follow have to blur them along with everything else.
        if (m_set.ssr && !m_traced && m_set.ssrIntensity > 1e-3f && m_progSsr.prog) {
            m_dev->setTexture(0, scene);
            time(GpuPass::Reflections);
            pass(m_workTex[0]->target(), m_width, m_height, m_progSsr);
            cur = 0;
            scene = m_workTex[0]->srv();
        }
        if (m_set.motionBlur && m_set.motionStrength > 1e-3f && m_progMotionBlur.prog) {
            const int next = (cur == 0) ? 1 : 0;
            m_dev->setTexture(0, scene);
            time(GpuPass::MotionBlur);
            pass(m_workTex[next]->target(), m_width, m_height, m_progMotionBlur);
            cur = next;
            scene = m_workTex[next]->srv();
        }
        if (m_set.dof && m_set.maxCoc > 1e-4f && m_progDof.prog) {
            const int next = (cur == 0) ? 1 : 0;
            m_dev->setTexture(0, scene);
            time(GpuPass::DepthOfField);
            pass(m_workTex[next]->target(), m_width, m_height, m_progDof);
            scene = m_workTex[next]->srv();
        }
        m_dev->setTexture(0, nullptr);
        m_dev->setTexture(5, nullptr);
    }

    // ---- 2. metering ------------------------------------------------------
    time(GpuPass::Bloom);
    setConstants(1.0f / (float)kLumSize, 1.0f / (float)kLumSize, dt);
    m_dev->setTexture(0, scene);
    pass(m_lumTex->target(), kLumSize, kLumSize, m_progLum);
    m_dev->setTexture(0, nullptr);
    // Box filtering the pyramid down to 1x1 is the average.
    m_dev->generateMips(m_lumTex);

    // ---- 3. eye adaptation, ping ponged so the read and the write differ ---
    const int prev = m_adaptIndex;
    const int cur  = m_adaptIndex ^ 1;
    m_dev->setTexture(3, m_lumTex->srv());
    m_dev->setTexture(4, m_adaptTex[prev]->srv());
    pass(m_adaptTex[cur]->target(), 1, 1, m_progAdapt);
    m_dev->setTexture(3, nullptr);
    m_adaptIndex = cur;

    // Everything downstream - the bloom threshold and the composite - reads the
    // exposure straight out of this pixel, so it stays bound for the rest of
    // the chain. Note it is the texture just written, not the one just read.
    m_dev->setTexture(4, m_adaptTex[cur]->srv());

    // Pull the value back for the HUD without ever waiting on it: the copy made
    // kFrames frames ago is finished by now (the device waited for that frame
    // before this one could start), so it is read, then the slot is reused.
    {
        const int slot = (int)(m_dev->frameNumber() % gpu::kFrames);
        if (m_readback[slot]) {
            float v = 0.0f;
            if (m_readbackFrame[slot] != ~0ull && m_readback[slot]->read(&v, sizeof(v)) && std::isfinite(v))
                m_readbackLogLum = v;
            m_dev->copyToBuffer(m_adaptTex[cur], 0, 0, m_readback[slot]);
            m_readbackFrame[slot] = m_dev->frameNumber();
        }
    }

    // ---- 4. bloom ---------------------------------------------------------
    gpu::View* bloomResult = m_blackTex->srv();
    if (m_set.bloom && m_bloomLevels > 0) {
        // down: level 0 thresholds the scene, the rest just shrink
        for (int i = 0; i < m_bloomLevels; ++i) {
            gpu::View* src = (i == 0) ? scene : m_bloomTex[i - 1]->srv();
            const float sx = (i == 0) ? texelX : 1.0f / (float)m_bloomW[i - 1];
            const float sy = (i == 0) ? texelY : 1.0f / (float)m_bloomH[i - 1];
            setConstants(sx, sy, dt);
            m_dev->setTexture(0, src);
            pass(m_bloomTex[i]->target(), m_bloomW[i], m_bloomH[i], (i == 0) ? m_progPrefilter : m_progDown);
        }
        // up: tent blur each level onto the one above it, accumulating
        m_dev->setBlend(gpu::Blend::Additive);
        for (int i = m_bloomLevels - 1; i >= 1; --i) {
            setConstants(1.0f / (float)m_bloomW[i], 1.0f / (float)m_bloomH[i], dt);
            m_dev->setTexture(0, m_bloomTex[i]->srv());
            pass(m_bloomTex[i - 1]->target(), m_bloomW[i - 1], m_bloomH[i - 1], m_progUp);
        }
        m_dev->setBlend(gpu::Blend::Opaque);
        bloomResult = m_bloomTex[0]->srv();
    }

    // ---- 5. tone map into the back buffer ---------------------------------
    time(GpuPass::Composite);
    setConstants(texelX, texelY, dt);
    m_dev->setTexture(0, scene);
    m_dev->setTexture(2, bloomResult);
    pass(dst, dstW, dstH, m_progComposite);
    m_dev->clearTextures(0, 6);

    // Advance the jitter here rather than where it is read, so that every
    // read within one frame - the projection, then this stage - gets the
    // same offset. A jitter that changed halfway through a frame would be
    // resolved against a projection that never existed.
    ++m_frameIndex;
}

} // namespace pm
