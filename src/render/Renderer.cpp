// Renderer.cpp - the game renderer on Vulkan (src/gpu/Gfx.h). See Renderer.h.
#include "Renderer.h"
#include "../anim/HairMotion.h"
#include "MeshOrient.h"
#include "Png.h"
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <algorithm>

namespace pm {

void GpuMesh::release() {
    if (vb) { vb->release(); vb = nullptr; }
    if (ib) { ib->release(); ib = nullptr; }
    indexCount = 0; vbBytes = ibBytes = 0;
}

template <class T> static void releaseObj(T*& p) { if (p) { p->release(); p = nullptr; } }

// ---------------------------------------------------------------------------
struct CBFrameGPU {
    Mat4  viewProj;
    Mat4  lightViewProj[kShadowCascades];
    float camPos[4];
    float lightDir[4];
    float lightColor[4];
    float fog[4];
    float sky[4];
    float camRight[4];
    float camUp[4];
    float camFwd[4];
    float cascadeSplits[4];
    float shadowTexel[4];
    float vehicleFloor[4], vehiclePlan[4], vehicleAxles[4];
};

// One light, as the shader sees it.
struct CBLightGPU {
    float posRange[4];   // xyz position, w range
    float color[4];      // rgb colour, w intensity
    float dirInner[4];   // xyz spot direction, w cos(inner)
    float cone[4];       // x cos(outer), y 1 if spot
};
struct CBLightsGPU {
    float count[4];
    CBLightGPU lights[kMaxLights];
    Mat4  spotViewProj[kMaxSpotShadows];
    float spotAtlas[kMaxSpotShadows][4];   // xy uv offset, zw uv scale
    // A cube map needs no matrix at shading time - the direction to the pixel
    // IS the lookup. All the shader has to be told is the projection the depth
    // was written with, which for a 90 degree face is just its near and far.
    float pointNearFar[kMaxPointShadows][4];
};

// The matrix the depth-only pass is projecting with. Its own buffer because it
// changes between passes, while the frame constants do not - and carrying the
// matrix rather than an index means one shadow shader serves both the sun's
// cascades and the spot lights.
struct CBShadowPassGPU {
    Mat4 viewProj;
};
struct CBObjectGPU {
    Mat4  world;
    float tint[4];
    float material[4];   // x roughness, y metallic, z ao, w reflectance
    float detail[4];     // x slice, y tiles per metre, z strength
    float surface[4];    // x tiles per metre, y normal strength, z on, w maps
    float slice[(int)Detail::Count][4];   // per material slice, see SurfaceArray
    TreePose tree;
};
static_assert(sizeof(TreePose) == 4 * sizeof(float), "gTree must match one float4");
struct CBBonesGPU {
    Mat4 bones[kMaxBones];
    HairPose hair;
};
static_assert(sizeof(HairPose) == 2 * 4 * sizeof(float), "CBBones hair must match two float4s");
static_assert(sizeof(WeatherConstants) == 7 * 4 * sizeof(float), "CBWeather must match b3");
struct CBSkyGPU {
    Mat4 previousViewProj;
    float drift[4]; // previous minus current XZ, history weight, unused
};
// Mirrors cbuffer CBWater (b6) in common.hlsli. The wave array is the contract
// between the water simulation and the surface shader - both evaluate the same
// components, which is the only reason a swimmer can float on what the GPU draws.
static_assert(sizeof(WaterConstants) == (11 + 2*kWaterImpulses + 2*kMaxWaves + 2*kMaxShoals*kFishPerShoal)*16, "CBWater must match b6");
static_assert(sizeof(WaterConstants) <= gpu::kCBRange, "Water exceeds Vulkan constant buffer range");

// ---------------------------------------------------------------------------
// The .hlsl sources: the source tree first when the exe was built from one,
// because that is where an edit is made and the SPIR-V is checked against it;
// otherwise beside the executable. A shipped build may have no sources at all
// and runs from its precompiled SPIR-V alone (see ShaderUtil.h).
bool Renderer::findShaderDir() {
#ifdef PM_SHADER_DIR
    {
        std::wstring cand = PM_SHADER_DIR;
        if (GetFileAttributesW((cand + L"skinned.hlsl").c_str()) != INVALID_FILE_ATTRIBUTES) {
            m_shaderDir = cand;
            return true;
        }
    }
#endif
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir(exePath);
    size_t slash = dir.find_last_of(L"\\/");
    dir = (slash == std::wstring::npos) ? L"." : dir.substr(0, slash);
    const wchar_t* rel[] = { L"\\shaders\\", L"\\..\\shaders\\", L"\\..\\..\\shaders\\",
                             L"\\..\\..\\..\\shaders\\" };
    for (const wchar_t* r : rel) {
        std::wstring cand = dir + r;
        if (GetFileAttributesW((cand + L"skinned.hlsl").c_str()) != INVALID_FILE_ATTRIBUTES) {
            m_shaderDir = cand;
            return true;
        }
    }
    // No sources anywhere: run from SPIR-V. The path only names the files.
    m_shaderDir = dir + L"\\shaders\\";
    return true;
}

bool Renderer::compileProgram(const wchar_t* file, const char* vsEntry, const char* psEntry,
                              const gpu::VertexElement* layout, uint32_t layoutCount, Program& out) {
    return compileGpuProgram(&m_gpu, m_shaderDir + file, vsEntry, psEntry, layout, layoutCount, out, m_lastError);
}

// ---------------------------------------------------------------------------
bool Renderer::init(HWND hwnd, int width, int height, int maxSamples) {
    m_hwnd = hwnd; m_width = width; m_height = height;

    // -vkvalidate: the Khronos validation layer, every message counted and, at
    // shutdown, written to vk_validation.txt. Scripted runs require it silent.
    m_validation = wcsstr(GetCommandLineW(), L"-vkvalidate") != nullptr;
    gpu::Device::Desc desc;
    desc.validation = m_validation;
    desc.window.display = GetModuleHandleW(nullptr);
    desc.window.window = hwnd;
    desc.width = width; desc.height = height;
    if (!m_gpu.init(desc)) { m_lastError = "Vulkan: " + m_gpu.lastError(); return false; }

    // The HDR back end decides the sample count, and the depth buffer has to
    // match it, so it is set up before any of the render targets.
    if (!findShaderDir()) return false;
    if (!m_postfx.init(&m_gpu, &m_gpu, m_shaderDir, width, height, maxSamples)) {
        m_lastError = m_postfx.lastError();
        return false;
    }
    if (!m_ibl.init(&m_gpu, &m_gpu, m_shaderDir)) {
        m_lastError = m_ibl.lastError();
        return false;
    }
    if (!m_ssao.init(&m_gpu, &m_gpu, m_shaderDir, width, height, m_postfx.sampleCount())) {
        m_lastError = m_ssao.lastError();
        return false;
    }
    if (!createDepth()) return false;

    // ---- shadow maps: the sun's cascades, the spot atlas, the point cubes ----
    {
        gpu::TextureDesc td;
        td.format = VK_FORMAT_D32_SFLOAT;
        td.usage = gpu::UsageSampled | gpu::UsageDepth;
        td.width = td.height = kShadowSize; td.layers = kShadowCascades;
        m_shadowTex = m_gpu.createTexture(td);
        td.width = td.height = kSpotAtlasSize; td.layers = 1;
        m_spotTex = m_gpu.createTexture(td);
        // Six layers per lamp, seen as a cube array: what makes the hardware
        // filter across the face seams, the one thing an atlas of six tiles
        // cannot do.
        td.width = td.height = kPointShadowSize; td.layers = kMaxPointShadows * 6; td.cube = true;
        m_pointTex = m_gpu.createTexture(td);
        if (!m_shadowTex || !m_spotTex || !m_pointTex) { m_lastError = "shadow map creation failed"; return false; }
        // Never drawn into until a light needs it, and read every frame: start
        // them as "nothing in the way".
        m_gpu.clearDepth(m_shadowTex->view(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 0, kShadowCascades), 1.0f);
        m_gpu.clearDepth(m_spotTex->target(), 1.0f);
        m_gpu.clearDepth(m_pointTex->view(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 0, kMaxPointShadows * 6), 1.0f);
    }

    // ---- samplers ----
    {
        gpu::SamplerDesc s;
        s.filter = VK_FILTER_LINEAR; s.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        s.address = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER; s.border = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        s.compare = true; s.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        m_sampShadow = m_gpu.sampler(s);

        // The blocker search reads raw depths rather than comparing them, so it
        // needs a plain sampler on the same texture.
        gpu::SamplerDesc p;
        p.filter = VK_FILTER_NEAREST; p.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        m_sampShadowPoint = m_gpu.sampler(p);

        // Detail maps tile across a surface many times per metre and are seen at
        // every grazing angle a body offers, which is exactly the case trilinear
        // filtering smears into mush.
        gpu::SamplerDesc d;
        d.address = VK_SAMPLER_ADDRESS_MODE_REPEAT; d.anisotropy = 8.0f;
        m_sampDetail = m_gpu.sampler(d);
    }

    m_cloudNoise = buildCloudNoise(&m_gpu);
    if (!m_cloudNoise) { m_lastError = "cloud volume creation failed"; return false; }
    gpu::SamplerDesc wrap;
    wrap.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    m_gpu.setSampler(4, m_gpu.sampler(wrap));
    m_gpu.setTexture(18, m_cloudNoise->srv());
    m_gpu.setSampler(5, m_gpu.sampler(gpu::SamplerDesc{}));
    gpu::TextureDesc mask;
    mask.width = mask.height = 256;
    mask.format = VK_FORMAT_R8G8_UNORM;
    mask.usage = gpu::UsageSampled | gpu::UsageColor;
    m_sunMask = m_gpu.createTexture(mask);
    m_cbSky = m_gpu.createConstantBuffer(sizeof(CBSkyGPU));
    if (!m_sunMask || !m_cbSky) { m_lastError = "sky resources failed"; return false; }
    const float clearSky[] = { 1, 0, 0, 0 };
    m_gpu.clearColor(m_sunMask->target(), clearSky);
    m_gpu.setTexture(19, m_sunMask->srv());

    m_cbFrame      = m_gpu.createConstantBuffer(sizeof(CBFrameGPU));
    m_cbObject     = m_gpu.createConstantBuffer(sizeof(CBObjectGPU));
    m_cbBones      = m_gpu.createConstantBuffer(sizeof(CBBonesGPU));
    m_cbWeather    = m_gpu.createConstantBuffer(sizeof(WeatherConstants));
    m_cbWater      = m_gpu.createConstantBuffer(sizeof(WaterConstants));
    m_cbShadowPass = m_gpu.createConstantBuffer(sizeof(CBShadowPassGPU));
    m_cbLights     = m_gpu.createConstantBuffer(sizeof(CBLightsGPU));
    setWeatherConstants(WeatherConstants());   // fair weather until told otherwise
    setWaterConstants(WaterConstants());       // ... and no sea at all

    if (!m_detail.build(&m_gpu, &m_gpu)) {
        m_lastError = "detail map generation failed"; return false;
    }

    if (!reloadShaders()) return false;
    return true;
}

bool Renderer::createDepth() {
    // Depth is shared with the HDR colour target, so it takes its sample count
    // from PostFX, not from the (single sampled) back buffer.
    gpu::TextureDesc td;
    td.width = (uint32_t)m_width; td.height = (uint32_t)m_height;
    td.format = VK_FORMAT_D32_SFLOAT;
    td.samples = (uint32_t)m_postfx.sampleCount();
    td.usage = gpu::UsageDepth;
    m_depthTex = m_gpu.createTexture(td);
    if (!m_depthTex) { m_lastError = "depth buffer creation failed"; return false; }
    td.width = (m_width + 1) / 2;
    td.height = (m_height + 1) / 2;
    td.samples = 1;
    td.format = VK_FORMAT_R16G16B16A16_SFLOAT;
    td.usage = gpu::UsageSampled | gpu::UsageColor;
    m_skyHistoryValid = m_skyReady = false;
    for (auto& t : m_skyHistory) {
        releaseObj(t);
        t = m_gpu.createTexture(td);
        if (!t) { m_lastError = "sky history allocation failed"; return false; }
    }
    return true;
}

bool Renderer::reloadShaders() {
    using E = gpu::VertexElement;
    static const E skinLayout[] = {
        { "POSITION",     0, VK_FORMAT_R32G32B32_SFLOAT,  0 },
        { "NORMAL",       0, VK_FORMAT_R32G32B32_SFLOAT, 12 },
        { "COLOR",        0, VK_FORMAT_R32G32B32_SFLOAT, 24 },
        { "BLENDINDICES", 0, VK_FORMAT_R8G8B8A8_UINT,    36 },
        { "BLENDWEIGHT",  0, VK_FORMAT_R8G8B8A8_UNORM,   40 },
        { "TEXCOORD",     0, VK_FORMAT_R8G8B8A8_UNORM,   44 },
        { "TEXCOORD",     1, VK_FORMAT_R32G32_SFLOAT,    48 },
        { "TANGENT",      0, VK_FORMAT_R8G8B8A8_SNORM,   56 },
    };
    static const E simpleLayout[] = {
        { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,  0 },
        { "NORMAL",   0, VK_FORMAT_R32G32B32_SFLOAT, 12 },
        { "COLOR",    0, VK_FORMAT_R32G32B32_SFLOAT, 24 },
        { "TEXCOORD", 1, VK_FORMAT_R32G32_SFLOAT,    36 },
        { "TANGENT",  0, VK_FORMAT_R8G8B8A8_SNORM,   44 },
    };
    static const E lineLayout[] = {
        { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,     0 },
        { "COLOR",    0, VK_FORMAT_R32G32B32A32_SFLOAT, 12 },
    };
    // Every element is per-instance: one particle per instance, four corners
    // generated from SV_VertexID.
    static const E particleLayout[] = {
        { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,     0, true },
        { "TEXCOORD", 0, VK_FORMAT_R32G32B32_SFLOAT,    12, true },
        { "TEXCOORD", 1, VK_FORMAT_R32G32B32A32_SFLOAT, 24, true },
    };

    // Post first: if only the HDR chain failed to compile there is no point in
    // rebuilding the scene shaders, and lastError should name the real culprit.
    if (!m_postfx.reloadShaders()) { m_lastError = m_postfx.lastError(); return false; }
    if (!m_ibl.reloadShaders())    { m_lastError = m_ibl.lastError();    return false; }
    if (!m_ssao.reloadShaders())   { m_lastError = m_ssao.lastError();   return false; }

    Program skin, ground, shSkin, shStatic, line, sky, particle, preSkin, preStatic, water, vehicle, glass, street;
    if (!compileProgram(L"skinned.hlsl", "VSMain", "PSMain", skinLayout, 8, skin))       return false;
    if (!compileProgram(L"ground.hlsl",  "VSMain", "PSMain", simpleLayout, 5, ground))   return false;
    if (!compileProgram(L"ground.hlsl", "VSMain", "PSVehicle", simpleLayout, 5, vehicle)) return false;
    if (!compileProgram(L"ground.hlsl", "VSMain", "PSGlass", simpleLayout, 5, glass)) return false;
    if (!compileProgram(L"ground.hlsl", "VSMain", "PSStreetCapture", simpleLayout, 5, street)) return false;
    if (!compileProgram(L"shadow.hlsl",  "VSSkin", "PSMain", skinLayout, 8, shSkin))     return false;
    if (!compileProgram(L"shadow.hlsl",  "VSStatic","PSMain", simpleLayout, 5, shStatic))return false;
    if (!compileProgram(L"line.hlsl",    "VSMain", "PSMain", lineLayout, 2, line))       return false;
    if (!compileProgram(L"sky.hlsl",     "VSMain", "PSMain", nullptr, 0, sky))           return false;
    Program sunMask, halfSky, skyResolve;
    if (!compileProgram(L"sky.hlsl", "VSMain", "PSSunMask", nullptr, 0, sunMask)) return false;
    if (!compileProgram(L"sky.hlsl", "VSMain", "PSHalfSky", nullptr, 0, halfSky)) return false;
    if (!compileProgram(L"sky.hlsl", "VSMain", "PSSkyResolve", nullptr, 0, skyResolve)) return false;
    if (!compileProgram(L"weather.hlsl", "VSMain", "PSMain", particleLayout, 3, particle))return false;
    if (!compileProgram(L"prepass.hlsl", "VSSkin",  "PSMain", skinLayout, 8, preSkin))   return false;
    if (!compileProgram(L"prepass.hlsl", "VSStatic","PSMain", simpleLayout, 5, preStatic))return false;
    if (!compileProgram(L"water.hlsl",   "VSMain", "PSMain", simpleLayout, 5, water))    return false;

    m_progParticle.release();     m_progParticle = particle;
    m_progSkin.release();         m_progSkin = skin;
    m_progGround.release();       m_progGround = ground;
    m_progVehicle.release();      m_progVehicle = vehicle;
    m_progGlass.release();        m_progGlass = glass;
    m_progStreetCapture.release(); m_progStreetCapture = street;
    m_haveStreet = false;
    m_progShadowSkin.release();   m_progShadowSkin = shSkin;
    m_progShadowStatic.release(); m_progShadowStatic = shStatic;
    m_progLine.release();         m_progLine = line;
    m_progSky.release();          m_progSky = sky;
    m_progSunMask.release();      m_progSunMask = sunMask;
    m_progHalfSky.release();      m_progHalfSky = halfSky;
    m_progSkyResolve.release();   m_progSkyResolve = skyResolve;
    m_skyHistoryValid = m_skyReady = false;
    m_progPrepassSkin.release();   m_progPrepassSkin = preSkin;
    m_progPrepassStatic.release(); m_progPrepassStatic = preStatic;
    m_progWater.release();         m_progWater = water;
    m_lastError.clear();
    return true;
}

void Renderer::resize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    m_width = width; m_height = height;
    m_gpu.resize(width, height);
    if (!m_postfx.resize(width, height)) m_lastError = m_postfx.lastError();
    if (!m_ssao.resize(width, height))   m_lastError = m_ssao.lastError();
    releaseObj(m_depthTex);
    createDepth();
}

void Renderer::shutdown() {
    if (!m_cbFrame && !m_postfx.sceneRTV()) { m_gpu.shutdown(); return; }
    m_gpu.flush();
    m_progSkin.release(); m_progGround.release(); m_progShadowSkin.release();
    m_progGlass.release(); m_progVehicle.release(); m_glass.clear();
    m_progStreetCapture.release();
    releaseObj(m_streetCube); releaseObj(m_streetDepth);
    m_haveStreet = false;
    m_progShadowStatic.release(); m_progLine.release(); m_progSky.release();
    m_progPrepassSkin.release(); m_progPrepassStatic.release();
    m_progParticle.release(); m_progWater.release();
    releaseObj(m_cbFrame); releaseObj(m_cbObject); releaseObj(m_cbBones);
    releaseObj(m_cbWeather); releaseObj(m_cbWater);
    releaseObj(m_cbShadowPass); releaseObj(m_cbLights);
    m_detail.shutdown();
    releaseObj(m_cloudNoise);
    releaseObj(m_sunMask);
    releaseObj(m_cbSky);
    for (auto& t : m_skyHistory) releaseObj(t);
    m_progSunMask.release(); m_progHalfSky.release(); m_progSkyResolve.release();
    releaseObj(m_irisTex);
    releaseObj(m_shadowTex); releaseObj(m_spotTex); releaseObj(m_pointTex);
    releaseObj(m_depthTex);
    m_ssao.shutdown();
    m_ibl.shutdown();
    m_postfx.shutdown();
    m_gpu.shutdown();
    if (m_validation) {
        // After the device is gone, so the layer's own report of anything
        // left alive is counted too.
        FILE* f = nullptr;
        if (fopen_s(&f, "vk_validation.txt", "w") == 0 && f) {
            fprintf(f, "messages %d\n", m_gpu.validationMessages());
            for (const std::string& m : m_gpu.vk().validationLog()) fprintf(f, "%s\n", m.c_str());
            fclose(f);
        }
    }
}

// ---------------------------------------------------------------------------
// The rasterizer states D3D had as objects. Wireframe never culls.
void Renderer::setSolid() {
    gpu::RasterState r;
    if (m_wireframe) { r.fill = VK_POLYGON_MODE_LINE; r.cull = VK_CULL_MODE_NONE; }
    m_gpu.setRaster(r);
}
void Renderer::setNoCull() {
    gpu::RasterState r; r.cull = VK_CULL_MODE_NONE;
    m_gpu.setRaster(r);
}
void Renderer::setShadowRaster() {
    // Much smaller than it used to be: the normal offset in the shader does
    // most of the work now, and a large depth bias is what detaches a shadow
    // from the foot that casts it.
    gpu::RasterState r;
    r.cull = VK_CULL_MODE_NONE;
    r.depthBias = 250.0f; r.slopeBias = 1.6f; r.biasClamp = 0.01f;
    m_gpu.setRaster(r);
}
static const gpu::DepthState kDepthDefault = { true, true, VK_COMPARE_OP_LESS_OR_EQUAL };
static const gpu::DepthState kDepthNoWrite = { true, false, VK_COMPARE_OP_LESS_OR_EQUAL };
static const gpu::DepthState kDepthOff     = { false, false, VK_COMPARE_OP_LESS_OR_EQUAL };

void Renderer::drawMesh(const GpuMesh& mesh, const Program& p) {
    m_gpu.setProgram(p.prog);
    m_gpu.setTopology(gpu::Topology::Triangles);
    m_gpu.setVertexBuffer(mesh.vb, mesh.stride);
    m_gpu.setIndexBuffer(mesh.ib);
    m_gpu.drawIndexed(mesh.indexCount);
}

// ---------------------------------------------------------------------------
// A scan replaces the procedural detail for whatever maps it actually has. The
// bit field matters: a set with no occlusion map must be told so, or the shader
// samples a texture that was never bound and gets black, which reads as a
// surface in permanent shadow.
void Renderer::fillSurfaceConstants(float out[4]) const {
    const int overlay = (m_material.finish==StreetFinish::District || m_material.finish==StreetFinish::Seabed)
                      ? static_cast<int>(m_material.finish) : 0;
    if (!m_surface || !m_surface->valid()) {
        out[0] = 1.0f; out[1] = 1.0f; out[2] = 0.0f; out[3] = float(overlay);
        return;
    }
    out[0] = m_surface->tilesPerMetre();
    out[1] = m_surface->normalStrength();
    // 1 = replace colour, 2+mean = modulate. See applySurface in pbr.hlsli.
    out[2] = m_surface->modulates() ? (2.0f + m_surface->albedoMean()) : 1.0f;
    int maps = overlay;
    if (m_surface->albedo()) maps |= 1;
    if (m_surface->normal()) maps |= 2;
    if (m_surface->orm())    maps |= 4;
    if (m_surface->fitsBox()) maps |= 8;
    if (m_surface->weathering()) maps |= 16 | static_cast<int>(m_material.finish);
    maps |= static_cast<int>(m_surface->pattern()) << 12;
    if (m_material.finish==StreetFinish::Led) maps |= static_cast<int>(StreetFinish::Led);
    out[3] = (float)maps;
}

bool Renderer::loadIris(const std::string& pngPath, std::string& error) {
    releaseObj(m_irisTex);
    error.clear();
    PngImage img;
    if (!loadPng(pngPath, img, error)) return false;
    if (img.empty() || img.width < 2 || img.height < 2) {
        error = "iris: " + pngPath + " decoded empty";
        return false;
    }
    gpu::TextureDesc td;
    td.width = (uint32_t)img.width; td.height = (uint32_t)img.height;
    td.format = VK_FORMAT_R8G8B8A8_SRGB;
    const void* data[1] = { img.rgba.data() };
    m_irisTex = m_gpu.createTexture(td, data);
    if (!m_irisTex) { error = "iris: GPU upload failed"; return false; }
    return true;
}

void Renderer::bindSurface() {
    const bool s = m_surface && m_surface->valid();
    m_gpu.setTexture(10, s ? m_surface->albedo() : nullptr);
    m_gpu.setTexture(11, s ? m_surface->normal() : nullptr);
    m_gpu.setTexture(12, s ? m_surface->orm() : nullptr);
    const bool a = m_surfaceArray && m_surfaceArray->any();
    m_gpu.setTexture(13, a ? m_surfaceArray->albedo() : nullptr);
    m_gpu.setTexture(14, a ? m_surfaceArray->normal() : nullptr);
    m_gpu.setTexture(15, a ? m_surfaceArray->orm() : nullptr);
}

void Renderer::fillSliceConstants(float out[(int)Detail::Count][4]) const {
    if (m_surfaceArray && m_surfaceArray->any()) {
        memcpy(out, m_surfaceArray->sliceParams(), sizeof(float) * 4 * (int)Detail::Count);
        return;
    }
    for (int i = 0; i < (int)Detail::Count; ++i) {
        out[i][0] = 1.0f; out[i][1] = 1.0f; out[i][2] = 0.0f; out[i][3] = 0.0f;
    }
}

// Row-vector view projection, with depth in [0,w]. Reject a batch only when
// all eight corners are beyond the same plane of the current pass.
bool Renderer::visibleBounds(Vec3 lo,Vec3 hi,bool shadow) const {
    const auto& clip=(shadow || m_capturingStreet) ? m_passClip : m_sceneClip;
    const Vec3 c=(lo+hi)*.5f,h=(hi-lo)*.5f;
    for(int i=0;i<6;++i) {
        const int k=i/2;
        auto plane=[&](int row){
            const auto* m=clip.m[row];
            return (i==4?0.f:m[3]) + (i&1?-m[k]:m[k]);
        };
        Vec3 n(plane(0),plane(1),plane(2));
        const Vec3 extent(std::fabs(n.x),std::fabs(n.y),std::fabs(n.z));
        if (dot(n,c)+plane(3)+dot(extent,h)<-.003f) return false;
    }
    return true;
}

void Renderer::setFrameConstants(const FrameConstants& fc) {
    m_eye = Vec3(fc.camPos[0], fc.camPos[1], fc.camPos[2]);
    CBFrameGPU c;
    c.viewProj = fc.viewProj;
    memcpy(c.camFwd, fc.camFwd, sizeof(c.camFwd));

    // TAA's sub-pixel jitter goes in HERE, as a translation in clip space, so
    // that the scene pass and the depth prepass are offset by the same amount
    // and agree about what is where. The shadow passes project with their own
    // matrices and are deliberately left alone: a shadow map is filtered in
    // its own space and jittering it only makes its edges crawl.
    // Row vector convention, so this is viewProj FOLLOWED BY the offset, and
    // the offset multiplies w - which is what makes it a constant number of
    // pixels rather than something that shrinks with distance.
    {
        float jx = 0.0f, jy = 0.0f;
        m_postfx.jitterPixels(jx, jy);
        c.camFwd[3] = jx;  // reuse the Halton sequence for cloud ray offsets
        if (jx != 0.0f || jy != 0.0f) {
            c.viewProj = fc.viewProj * matTranslate(
                Vec3(2.0f * jx / (float)m_width, -2.0f * jy / (float)m_height, 0.0f));
        }
    }
    for (int i = 0; i < kShadowCascades; ++i) {
        c.lightViewProj[i]  = m_cascades.viewProj(i);
        c.cascadeSplits[i]  = m_cascades.split(i);
        c.shadowTexel[i]    = m_cascades.texelWorld(i);
    }
    m_sceneClip=c.viewProj;
    memcpy(c.camPos, fc.camPos, sizeof(c.camPos));
    memcpy(c.lightDir, fc.lightDir, sizeof(c.lightDir));
    memcpy(c.lightColor, fc.lightColor, sizeof(c.lightColor));
    memcpy(c.fog, fc.fog, sizeof(c.fog));
    memcpy(c.sky, fc.sky, sizeof(c.sky));
    memcpy(c.camRight, fc.camRight, sizeof(c.camRight));
    memcpy(c.camUp, fc.camUp, sizeof(c.camUp));
    memcpy(c.vehicleFloor,fc.vehicleFloor,sizeof(c.vehicleFloor));
    memcpy(c.vehiclePlan,fc.vehiclePlan,sizeof(c.vehiclePlan));
    memcpy(c.vehicleAxles,fc.vehicleAxles,sizeof(c.vehicleAxles));
    m_cbFrame->update(&c, sizeof(c));
    m_gpu.setCB(0, m_cbFrame);

    // The camera, for the reprojection motion blur and the depth of field. The
    // view-projection handed over is LAST frame's - this frame's becomes it.
    {
        const Vec3 camPos(fc.camPos[0], fc.camPos[1], fc.camPos[2]);
        const Vec3 fwd(fc.camFwd[0], fc.camFwd[1], fc.camFwd[2]);
        const Vec3 right = Vec3(fc.camRight[0], fc.camRight[1], fc.camRight[2]) * fc.camRight[3];
        const Vec3 up    = Vec3(fc.camUp[0], fc.camUp[1], fc.camUp[2]) * fc.camUp[3];
        const float aspect = (fc.camUp[3] > 1e-5f) ? fc.camRight[3] / fc.camUp[3] : 1.777f;
        m_postfx.setCamera(m_prevViewProj, fc.viewProj, camPos, fwd, right, up, aspect, fc.camPos[3]);
        m_prevViewProj = fc.viewProj;
    }

    // Remembered so the environment capture can tell whether the sky moved.
    memcpy(m_skyState.lightDir, fc.lightDir, sizeof(m_skyState.lightDir));
    memcpy(m_skyState.lightColor, fc.lightColor, sizeof(m_skyState.lightColor));
    memcpy(m_skyState.sky, fc.sky, sizeof(m_skyState.sky));
    memcpy(m_skyState.eye, fc.camPos, sizeof(m_skyState.eye));
    m_skyState.sunHeight = fc.fog[3];
}

void Renderer::setWeatherConstants(const WeatherConstants& wc) {
    if (!m_cbWeather) return;
    m_cbWeather->update(&wc, sizeof(wc));
    m_gpu.setCB(3, m_cbWeather);

    memcpy(m_skyState.wet, wc.wet, sizeof(m_skyState.wet));
    memcpy(m_skyState.atmos, wc.atmos, sizeof(m_skyState.atmos));
    memcpy(m_skyState.clouds, wc.clouds, sizeof(m_skyState.clouds));
    memcpy(m_skyState.cells, wc.cells, sizeof(m_skyState.cells));
}

void Renderer::setWaterConstants(const WaterConstants& wc) {
    m_water = wc;
    if (!m_cbWater) return;
    m_cbWater->update(&wc, sizeof(wc));
    // Both stages: the surface displaces vertices with it, and every pixel
    // shader in the engine uses it for the underwater fog and the caustics.
    m_gpu.setCB(6, m_cbWater);
}

void Renderer::fitShadowCascades(const CascadeView& v) {
    m_cascades.fit(v, kShadowSize);
}

void Renderer::beginShadowPass(int cascade) {
    cascade = (cascade < 0) ? 0 : (cascade >= kShadowCascades ? kShadowCascades - 1 : cascade);
    m_gpu.setTexture(0, nullptr);

    // First point in the frame where both the frame and the weather constants
    // are uploaded, which is exactly what the capture pass needs to call
    // skyColour(). It is a no-op on the frames where the sky has not moved.
    if (cascade == 0) {
        renderSunMask();
        m_ibl.update(m_skyState);
    }

    CBShadowPassGPU sp = {};
    sp.viewProj = m_cascades.viewProj(cascade);
    m_passClip=sp.viewProj;
    m_cbShadowPass->update(&sp, sizeof(sp));
    m_gpu.setCB(7, m_cbShadowPass);

    gpu::View* dsv = m_shadowTex->target(0, (uint32_t)cascade);
    m_gpu.setRenderTargets(nullptr, 0, dsv);
    m_gpu.clearDepth(dsv, 1.0f);
    m_gpu.setViewport(0, 0, (float)kShadowSize, (float)kShadowSize);
    setShadowRaster();
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);
}

void Renderer::beginDepthPrepass() {
    m_gpu.clearTextures(0, 6);

    gpu::View* rtv = m_ssao.prepassRTV();
    gpu::View* dsv = m_depthTex->target();
    m_gpu.setRenderTargets(&rtv, 1, dsv);
    // Depth of zero means sky to every screen space pass downstream, so the
    // clear colour is not arbitrary.
    const float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    m_gpu.clearColor(rtv, clear);
    m_gpu.clearDepth(dsv, 1.0f);
    m_gpu.setViewport(0, 0, (float)m_width, (float)m_height);
    setSolid();
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);

    m_prepassActive = true;
    m_prepassDone   = true;
}

void Renderer::endDepthPrepass() {
    m_prepassActive = false;
    m_ssao.compute();
}

bool Renderer::addLight(const PunctualLight& l) {
    if (m_lightCount >= kMaxLights) return false;
    m_lights[m_lightCount++] = l;
    return true;
}

int Renderer::prepareSpotShadows(const Vec3& cameraPos) {
    m_spotShadowCount = 0;

    // Nearest first. There are more lights than tiles in any real scene, and
    // the one behind the camera is the one nobody will miss.
    int order[kMaxLights];
    float dist[kMaxLights];
    int n = 0;
    for (int i = 0; i < m_lightCount; ++i) {
        const PunctualLight& l = m_lights[i];
        if (!l.castsShadow || l.outerDeg <= 0.01f || l.intensity <= 1e-4f) continue;
        order[n] = i;
        dist[n] = lengthSq(l.position - cameraPos);
        ++n;
    }
    for (int a = 1; a < n; ++a) {           // insertion sort: n is tiny
        int oi = order[a]; float od = dist[a];
        int b = a - 1;
        while (b >= 0 && dist[b] > od) { order[b + 1] = order[b]; dist[b + 1] = dist[b]; --b; }
        order[b + 1] = oi; dist[b + 1] = od;
    }

    const int perRow = kSpotAtlasSize / kSpotTile;
    const int slots = perRow * perRow < kMaxSpotShadows ? perRow * perRow : kMaxSpotShadows;

    for (int s = 0; s < n && s < slots; ++s) {
        const PunctualLight& l = m_lights[order[s]];

        Vec3 dir = normalizeSafe(l.direction, Vec3(0, -1, 0));
        // A lamp points straight down, which is exactly where the usual world
        // up degenerates, so the reference flips near the poles.
        Vec3 up = (std::fabs(dir.y) > 0.95f) ? Vec3(0, 0, 1) : Vec3(0, 1, 0);

        // The frustum has to cover the whole cone, so the field of view is the
        // full outer angle, not the half angle.
        const float fov = clampf(l.outerDeg * 2.0f * DEG2RAD, 0.15f, 2.9f);
        m_spotViewProj[s] = matLookAtLH(l.position, l.position + dir, up) *
                            matPerspectiveLH(fov, 1.0f, 0.15f, l.range);

        const int tx = s % perRow, ty = s / perRow;
        const float inv = 1.0f / (float)perRow;
        // Half a texel in from the tile edge: the comparison sampler filters
        // across the border otherwise and bleeds the neighbouring lamp in.
        const float pad = 1.5f / (float)kSpotAtlasSize;
        m_spotAtlas[s][0] = tx * inv + pad;
        m_spotAtlas[s][1] = ty * inv + pad;
        m_spotAtlas[s][2] = inv - pad * 2.0f;
        m_spotAtlas[s][3] = inv - pad * 2.0f;

        m_spotLightIndex[s] = order[s];
        ++m_spotShadowCount;
    }
    return m_spotShadowCount;
}

void Renderer::beginSpotShadowPass(int slot) {
    if (slot < 0 || slot >= m_spotShadowCount) return;
    m_gpu.clearTextures(0, 8);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_spotViewProj[slot];
    m_passClip=sp.viewProj;
    m_cbShadowPass->update(&sp, sizeof(sp));
    m_gpu.setCB(7, m_cbShadowPass);

    gpu::View* dsv = m_spotTex->target();
    m_gpu.setRenderTargets(nullptr, 0, dsv);
    // The whole atlas is cleared once, on the first tile; clearing per tile
    // would wipe the lamps already rendered beside it.
    if (slot == 0) m_gpu.clearDepth(dsv, 1.0f);

    const int perRow = kSpotAtlasSize / kSpotTile;
    m_gpu.setViewport((float)((slot % perRow) * kSpotTile), (float)((slot / perRow) * kSpotTile),
                      (float)kSpotTile, (float)kSpotTile);
    setShadowRaster();
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);
}

// The six faces of a cube map, in the order the API numbers them:
// +X -X +Y -Y +Z -Z. The engine is left handed with Y up and +Z forward, which
// is the convention these were written for, so they can be used as they are.
static const Vec3 kCubeFwd[6] = {
    Vec3( 1, 0, 0), Vec3(-1, 0, 0), Vec3(0,  1, 0),
    Vec3( 0,-1, 0), Vec3( 0, 0, 1), Vec3(0,  0,-1),
};
static const Vec3 kCubeUp[6] = {
    Vec3( 0, 1, 0), Vec3( 0, 1, 0), Vec3(0, 0,-1),
    Vec3( 0, 0, 1), Vec3( 0, 1, 0), Vec3(0, 1, 0),
};

// Capture the actual streetscape without the car, people or camera post FX.
// Only static geometry enters the cache. One colour cube and a shared depth
// target suffice, independent of traffic density. Alpha stores radial depth.
void Renderer::captureStreet(const FrameConstants& fc, Vec3 centre, const std::function<void()>& draw,
                             bool highResolution) {
    const Vec3 sky(fc.sky[0],fc.sky[1],fc.sky[2]);
    const int size=highResolution?512:256;
    if (size!=m_streetSize) {
        releaseObj(m_streetCube); releaseObj(m_streetDepth);
        m_haveStreet=false;
        m_streetSize=size;
    }
    if (m_haveStreet && lengthSq(centre-m_streetCentre)<49.f && lengthSq(sky-m_streetSky)<.0064f) return;
    if (!m_streetCube) {
        gpu::TextureDesc td;
        td.width=td.height=size;
        td.cube=true; td.layers=6; td.mips=0;
        td.format=VK_FORMAT_R16G16B16A16_SFLOAT;
        td.usage=gpu::UsageSampled | gpu::UsageColor;
        m_streetCube=m_gpu.createTexture(td);
    }
    if (!m_streetDepth) {
        gpu::TextureDesc td;
        td.width=td.height=size;
        td.format=VK_FORMAT_D32_SFLOAT;
        td.usage=gpu::UsageDepth;
        m_streetDepth=m_gpu.createTexture(td);
    }
    if (!m_streetCube || !m_streetDepth) return;
    m_capturingStreet=true;
    m_gpu.setTexture(17,nullptr);
    m_gpu.setTexture(0, m_shadowTex->srv());
    m_gpu.setSampler(0, m_sampShadow);
    m_gpu.setSampler(2,m_sampDetail);
    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setViewport(0,0,size,size);
    CBFrameGPU c{};
    memcpy(c.sky,fc.sky,sizeof(c.sky));
    memcpy(c.fog,fc.fog,sizeof(c.fog));
    memcpy(c.lightDir,fc.lightDir,sizeof(c.lightDir));
    memcpy(c.lightColor,fc.lightColor,sizeof(c.lightColor));
    auto cameraVector=[](float* d,Vec3 v,float w) {
        d[0]=v.x; d[1]=v.y; d[2]=v.z; d[3]=w;
    };
    cameraVector(c.camPos,centre,fc.camPos[3]);
    const Mat4 projection=matPerspectiveLH(PI*.5f,1.f,.12f,175.f);
    for (int i=0;i<6;++i) {
        c.viewProj=matLookAtLH(centre,centre+kCubeFwd[i],kCubeUp[i])*projection;
        m_passClip=c.viewProj;
        cameraVector(c.camRight,cross(kCubeUp[i],kCubeFwd[i]),1);
        cameraVector(c.camUp,kCubeUp[i],1);
        cameraVector(c.camFwd,kCubeFwd[i],0);
        m_cbFrame->update(&c,sizeof(c));
        m_gpu.setCB(0,m_cbFrame);
        gpu::View* color=m_streetCube->target(0,i);
        gpu::View* depth=m_streetDepth->target();
        m_gpu.setRenderTargets(&color,1,depth);
        m_gpu.clearDepth(depth,1.f);
        drawSky();
        draw();
    }
    m_gpu.setRenderTargets(nullptr,0,nullptr);
    m_gpu.generateMips(m_streetCube);
    m_capturingStreet=false;
    m_streetCentre=centre;
    m_streetSky=sky;
    m_haveStreet=true;
    setMaterial(Material());
    setSurface(nullptr);
}

int Renderer::preparePointShadows(const Vec3& cameraPos) {
    m_pointShadowCount = 0;
    if (!m_pointShadowsOn) return 0;

    // Nearest first, same as the spots - but the bar is higher, because a slot
    // here costs six depth passes rather than one. A lamp the far side of the
    // street contributes a shadow nobody can resolve for the price of a sixth
    // of the whole shadow budget.
    int order[kMaxLights];
    float dist[kMaxLights];
    int n = 0;
    for (int i = 0; i < m_lightCount; ++i) {
        const PunctualLight& l = m_lights[i];
        if (!l.castsShadow || l.outerDeg > 0.01f || l.intensity <= 1e-4f) continue;
        const float d2 = lengthSq(l.position - cameraPos);
        // Out of range of its own light: it cannot be lighting anything the
        // camera can see either.
        if (d2 > (l.range + 25.0f) * (l.range + 25.0f)) continue;
        order[n] = i;
        dist[n] = d2;
        ++n;
    }
    for (int a = 1; a < n; ++a) {           // insertion sort: n is tiny
        int oi = order[a]; float od = dist[a];
        int b = a - 1;
        while (b >= 0 && dist[b] > od) { order[b + 1] = order[b]; dist[b + 1] = dist[b]; --b; }
        order[b + 1] = oi; dist[b + 1] = od;
    }

    for (int s = 0; s < n && s < kMaxPointShadows; ++s) {
        const PunctualLight& l = m_lights[order[s]];
        // The near plane has to clear the geometry of the lamp housing itself,
        // and cannot be much smaller than that or the depth precision near the
        // bulb - which is exactly where the contact shadows are - goes.
        const float zn = 0.05f;
        const float zf = (l.range > zn + 0.1f) ? l.range : zn + 0.1f;
        for (int f = 0; f < 6; ++f) {
            m_pointViewProj[s * 6 + f] =
                matLookAtLH(l.position, l.position + kCubeFwd[f], kCubeUp[f]) *
                matPerspectiveLH(PI * 0.5f, 1.0f, zn, zf);
        }
        m_pointNearFar[s][0] = zn;
        m_pointNearFar[s][1] = zf;
        m_pointLightIndex[s] = order[s];
        ++m_pointShadowCount;
    }
    return m_pointShadowCount;
}

void Renderer::beginPointShadowPass(int slot, int face) {
    if (slot < 0 || slot >= m_pointShadowCount || face < 0 || face >= 6) return;
    m_gpu.clearTextures(0, 10);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_pointViewProj[slot * 6 + face];
    m_passClip=sp.viewProj;
    m_cbShadowPass->update(&sp, sizeof(sp));
    m_gpu.setCB(7, m_cbShadowPass);

    gpu::View* dsv = m_pointTex->target(0, (uint32_t)(slot * 6 + face));
    m_gpu.setRenderTargets(nullptr, 0, dsv);
    // Each face is its own layer, so unlike the spot atlas every one of them
    // does get cleared.
    m_gpu.clearDepth(dsv, 1.0f);
    m_gpu.setViewport(0, 0, (float)kPointShadowSize, (float)kPointShadowSize);
    setShadowRaster();
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);
}

// Project cloud extinction onto the ground once for the scene and shafts.
void Renderer::renderSunMask() {
    if (m_skyState.clouds[0] <= 0 && !m_skyState.cells[2]) return;
    m_gpu.setTexture(19, nullptr);
    gpu::View* target = m_sunMask->target();
    m_gpu.setRenderTargets(&target, 1, nullptr);
    m_gpu.setViewport(0,0,(float)m_sunMask->width(),(float)m_sunMask->height());
    setNoCull();
    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setDepth(kDepthOff);
    m_gpu.setTopology(gpu::Topology::Triangles);
    m_gpu.setProgram(m_progSunMask.prog);
    m_gpu.draw(3);
    m_gpu.setRenderTargets(nullptr,0,nullptr);
    m_gpu.setTexture(19, m_sunMask->srv());
}

void Renderer::renderHalfSky() {
    m_skyReady = m_prepassDone && !m_fullSky && m_water.params[2] < 1.f &&
                 (m_skyState.clouds[0] > 0 || m_skyState.cells[2] > 0) &&
                 m_skyHistory[0] && m_skyHistory[1];
    if (!m_skyReady) { m_skyHistoryValid = false; return; }

    CBSkyGPU cb = {};
    cb.previousViewProj = m_skyViewProj;
    const SkyState& s = m_skyState;
    const SkyState& old = m_previousSky;
    cb.drift[0] = old.clouds[1] - s.clouds[1];
    cb.drift[1] = old.clouds[2] - s.clouds[2];
    const Vec3 move(s.eye[0]-old.eye[0],s.eye[1]-old.eye[1],s.eye[2]-old.eye[2]);
    // Reproject small motions. A cut, a weather jump or a lightning flash
    // invalidates the history immediately, including the frame after a bolt.
    if (m_skyHistoryValid && lengthSq(move)<64.f && s.wet[2]+old.wet[2]<.002f &&
        std::fabs(s.clouds[0]-old.clouds[0])<.03f && s.cells[2]==old.cells[2] &&
        std::fabs(s.sunHeight-old.sunHeight)<.015f)
        cb.drift[2] = .82f;
    m_cbSky->update(&cb,sizeof(cb));
    m_gpu.setCB(11,m_cbSky);
    m_gpu.setTexture(4, m_skyHistoryValid ? m_skyHistory[m_skyIndex]->srv() : nullptr);
    m_gpu.setTexture(6, m_ssao.geometrySRV());
    m_skyIndex ^= 1;
    gpu::Texture* out = m_skyHistory[m_skyIndex];
    gpu::View* rtv = out->target();
    m_gpu.setRenderTargets(&rtv,1,nullptr);
    m_gpu.setViewport(0,0,(float)out->width(),(float)out->height());
    setNoCull();
    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setDepth(kDepthOff);
    m_gpu.setTopology(gpu::Topology::Triangles);
    m_gpu.setProgram(m_progHalfSky.prog);
    m_gpu.draw(3);
    m_gpu.setTexture(4,nullptr);
    m_gpu.setTexture(6,nullptr);
    m_skyHistoryValid = true;
    m_previousSky = s;
    m_skyViewProj = m_prevViewProj;
}

void Renderer::beginScenePass() {
    m_glass.clear();
    renderHalfSky();
    // Linear radiance from here on: nothing in the scene shaders tone maps or
    // clamps, they just write light into a float target.
    gpu::View* hdr = m_postfx.sceneRTV();
    gpu::View* dsv = m_depthTex->target();
    m_gpu.setRenderTargets(&hdr, 1, dsv);
    const float clear[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    m_gpu.clearColor(hdr, clear);
    // The prepass already laid down exact depths; clearing here would throw
    // away the early-Z it just paid for.
    if (!m_prepassDone) m_gpu.clearDepth(dsv, 1.0f);
    m_prepassDone = false;

    m_gpu.setViewport(0, 0, (float)m_width, (float)m_height);
    setSolid();
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);

    m_gpu.setTexture(0, m_shadowTex->srv());
    m_gpu.setSampler(0, m_sampShadow);
    m_gpu.setSampler(3, m_sampShadowPoint);

    // Ambient is no longer a constant colour: it is the captured sky. The old
    // ambient scalar survives as an intensity, so the weather engine still has
    // a handle on how much the sky contributes.
    m_ibl.bindForShading(m_skyState.lightDir[3]);
    m_gpu.setTexture(17,m_haveStreet ? m_streetCube->srv() : nullptr);

    m_gpu.setTexture(4, m_detail.srv());
    m_gpu.setTexture(8, m_detail.sssSrv());
    m_gpu.setSampler(2, m_sampDetail);

    m_postfx.setGeometry(m_ssao.geometrySRV());

    m_gpu.setTexture(5, m_ssao.aoSRV());
    m_gpu.setTexture(7, m_spotTex->srv());
    m_gpu.setTexture(9, m_pointTex->srv());

    // Lights, packed and uploaded once for the whole pass.
    {
        CBLightsGPU lc = {};
        lc.count[0] = (float)m_lightCount;
        for (int i = 0; i < m_lightCount; ++i) {
            const PunctualLight& s = m_lights[i];
            CBLightGPU& d = lc.lights[i];
            d.posRange[0] = s.position.x; d.posRange[1] = s.position.y;
            d.posRange[2] = s.position.z; d.posRange[3] = (s.range > 0.01f) ? s.range : 0.01f;
            d.color[0] = s.color.x; d.color[1] = s.color.y;
            d.color[2] = s.color.z; d.color[3] = s.intensity;
            Vec3 dir = normalizeSafe(s.direction, Vec3(0, -1, 0));
            d.dirInner[0] = dir.x; d.dirInner[1] = dir.y; d.dirInner[2] = dir.z;
            // Cones are authored in degrees and consumed as cosines, so the
            // shader never calls acos per pixel.
            const bool spot = s.outerDeg > 0.01f;
            d.dirInner[3] = std::cos(s.innerDeg * DEG2RAD);
            d.cone[0] = std::cos(s.outerDeg * DEG2RAD);
            d.cone[1] = spot ? 1.0f : 0.0f;
            d.cone[2] = -1.0f;                 // spot shadow slot, filled in below
            d.cone[3] = -1.0f;                 // point shadow slot, likewise
        }
        for (int s = 0; s < m_spotShadowCount; ++s) {
            lc.lights[m_spotLightIndex[s]].cone[2] = (float)s;
            lc.spotViewProj[s] = m_spotViewProj[s];
            for (int k = 0; k < 4; ++k) lc.spotAtlas[s][k] = m_spotAtlas[s][k];
        }
        for (int s = 0; s < m_pointShadowCount; ++s) {
            lc.lights[m_pointLightIndex[s]].cone[3] = (float)s;
            lc.pointNearFar[s][0] = m_pointNearFar[s][0];
            lc.pointNearFar[s][1] = m_pointNearFar[s][1];
        }
        m_cbLights->update(&lc, sizeof(lc));
        m_gpu.setCB(8, m_cbLights);
    }
}

void Renderer::drawSky() {
    // The far-plane triangle fails early depth behind opaque geometry.
    m_gpu.setDepth(kDepthNoWrite);
    setNoCull();
    const bool resolve = m_skyReady && !m_capturingStreet;
    if (resolve) m_gpu.setTexture(6,m_skyHistory[m_skyIndex]->srv());
    m_gpu.setProgram(resolve ? m_progSkyResolve.prog : m_progSky.prog);
    m_gpu.setTopology(gpu::Topology::Triangles);
    m_gpu.draw(3);
    if (resolve) m_gpu.setTexture(6,nullptr);
    m_gpu.setDepth(kDepthDefault);
    setSolid();
}

void Renderer::present(bool vsync, float dt) {
    flushGlass();
    gpu::View* bb = m_gpu.backbuffer()->target();
    m_postfx.render(bb, m_width, m_height, dt);
    if (m_overlayFn) {
        m_gpu.setRenderTargets(&bb, 1, nullptr);
        m_gpu.setViewport(0, 0, (float)m_width, (float)m_height);
        m_overlayFn(m_overlayUser, m_width, m_height);
    }
    m_gpu.present(vsync);
}

// ---------------------------------------------------------------------------
// Every mesh is turned to the one winding rule on its way to the GPU
// (MeshOrient.h): whatever a generator did, a triangle's front is the side its
// normals face.
GpuMesh Renderer::createSkinMesh(const std::vector<SkinVertex>& v, const std::vector<uint32_t>& idx) {
    GpuMesh m;
    if (v.empty() || idx.empty()) return m;
    std::vector<uint32_t> i = idx;
    m_orient.add(orientToNormals(v.data(), v.size(), i.data(), i.size()));
    m.vb = m_gpu.createBuffer(v.size() * sizeof(SkinVertex), gpu::BufVertex, v.data());
    m.ib = m_gpu.createBuffer(i.size() * sizeof(uint32_t), gpu::BufIndex, i.data());
    if (!m.vb || !m.ib) { m.release(); return m; }
    m.indexCount = (uint32_t)i.size();
    m.stride = sizeof(SkinVertex);
    return m;
}

GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& idx) {
    GpuMesh m;
    if (v.empty() || idx.empty()) return m;
    std::vector<uint32_t> i = idx;
    m_orient.add(orientToNormals(v.data(), v.size(), i.data(), i.size()));
    m.vb = m_gpu.createBuffer(v.size() * sizeof(SimpleVertex), gpu::BufVertex, v.data());
    m.ib = m_gpu.createBuffer(i.size() * sizeof(uint32_t), gpu::BufIndex, i.data());
    if (!m.vb || !m.ib) { m.release(); return m; }
    m.indexCount = (uint32_t)i.size();
    m.stride = sizeof(SimpleVertex);
    return m;
}

void Renderer::updateDynamicMesh(GpuMesh& m, const std::vector<SimpleVertex>& v,
                                 const std::vector<uint32_t>& idx) {
    if (v.empty() || idx.empty()) { m.indexCount = 0; return; }
    std::vector<uint32_t> i = idx;
    orientToNormals(v.data(), v.size(), i.data(), i.size());
    const uint32_t vb = (uint32_t)(v.size() * sizeof(SimpleVertex));
    const uint32_t ib = (uint32_t)(i.size() * sizeof(uint32_t));
    if (!m.vb || !m.ib || vb > m.vbBytes || ib > m.ibBytes) {
        m.release();
        // Half again as much room, so a mesh that grows a little each frame
        // does not reallocate each frame.
        m.vb = m_gpu.createBuffer(vb + vb / 2, gpu::BufVertex);
        m.ib = m_gpu.createBuffer(ib + ib / 2, gpu::BufIndex);
        if (!m.vb || !m.ib) { m.release(); return; }
        m.vbBytes = vb + vb / 2;
        m.ibBytes = ib + ib / 2;
        m.stride = sizeof(SimpleVertex);
    }
    m_gpu.updateBuffer(m.vb, v.data(), vb);
    m_gpu.updateBuffer(m.ib, i.data(), ib);
    m.indexCount = (uint32_t)i.size();
}

void Renderer::setBones(const Mat4* bones, int count, const HairPose* hair) {
    CBBonesGPU c;
    if (hair) c.hair = *hair;
    int n = count < kMaxBones ? count : kMaxBones;
    for (int i = 0; i < n; ++i) c.bones[i] = bones[i];
    for (int i = n; i < kMaxBones; ++i) c.bones[i] = Mat4::identity();
    m_cbBones->update(&c, sizeof(c));
    m_gpu.setCB(2, m_cbBones);
}

void Renderer::drawSkinned(const GpuMesh& mesh, const Vec3& tint, bool shadowPass, float speech) {
    if (!mesh.vb) return;
    CBObjectGPU o;
    o.world = Mat4::identity();
    o.tint[0] = tint.x; o.tint[1] = tint.y; o.tint[2] = tint.z;
    // 2 marks that gIris is bound. The skinned shader falls back to the
    // formula when this stays 1.
    o.tint[3] = m_irisTex ? 2.0f : 1.0f;
    o.material[0] = m_material.roughness; o.material[1] = m_material.metallic;
    o.material[2] = m_material.ao;        o.material[3] = m_material.reflectance;
    o.detail[0] = (float)(int)m_material.detail;
    o.detail[1] = detailTilesPerMetre(m_material.detail);
    o.detail[2] = m_material.detailStrength;
    o.detail[3] = speech;  // skinned pass uses this slot for jaw activation
    fillSurfaceConstants(o.surface);
    fillSliceConstants(o.slice);
    m_cbObject->update(&o, sizeof(o));
    bindSurface();
    m_gpu.setTexture(16, m_irisTex ? m_irisTex->srv() : nullptr);
    m_gpu.setCB(1, m_cbObject);

    const Program& p = m_prepassActive ? m_progPrepassSkin
                                      : (shadowPass ? m_progShadowSkin : m_progSkin);
    drawMesh(mesh, p);
}

void Renderer::drawStatic(const GpuMesh& mesh, const Mat4& world, const Vec3& tint, bool shadowPass,
                          float gridAmount) {
    drawStatic(mesh, world, tint, shadowPass, gridAmount, {});
}

void Renderer::drawStatic(const GpuMesh& mesh, const Mat4& world, const Vec3& tint, bool shadowPass,
                          float gridAmount, const TreePose& tree) {
    if (!mesh.vb) return;
    CBObjectGPU o;
    o.world = world;
    o.tree = tree;
    o.tint[0] = tint.x; o.tint[1] = tint.y; o.tint[2] = tint.z; o.tint[3] = gridAmount;
    o.material[0] = m_material.roughness; o.material[1] = m_material.metallic;
    o.material[2] = m_material.ao;        o.material[3] = m_material.reflectance;
    o.detail[0] = (float)(int)m_material.detail;
    o.detail[1] = detailTilesPerMetre(m_material.detail);
    o.detail[2] = m_material.detailStrength;
    o.detail[3] = m_material.emissive;
    fillSurfaceConstants(o.surface);
    fillSliceConstants(o.slice);
    if (m_material.vehicleFinish || (int(o.surface[3]) & 8)) {
        o.slice[0][0]=m_streetCentre.x; o.slice[0][1]=m_streetCentre.y;
        o.slice[0][2]=m_streetCentre.z; o.slice[0][3]=m_haveStreet ? 1.f : 0.f;
    }
    m_cbObject->update(&o, sizeof(o));
    bindSurface();
    m_gpu.setCB(1, m_cbObject);

    const Program& p = m_capturingStreet ? m_progStreetCapture :
                       m_prepassActive ? m_progPrepassStatic : shadowPass ? m_progShadowStatic
                                      : m_material.vehicleFinish ? m_progVehicle : m_progGround;
    drawMesh(mesh, p);
}

void Renderer::queueGlass(const GpuMesh& mesh, const Mat4& world) {
    if (!mesh.vb || m_prepassActive) return;
    m_glass.push_back({ &mesh, world, lengthSq(transformPoint(world, Vec3()) - m_eye) });
}

void Renderer::flushGlass() {
    if (m_glass.empty()) return;
    std::stable_sort(m_glass.begin(), m_glass.end(), [](const GlassDraw& a, const GlassDraw& b) {
        return a.distanceSq > b.distanceSq;
    });
    m_gpu.setBlend(gpu::Blend::Alpha);
    m_gpu.setDepth(kDepthNoWrite);
    CBObjectGPU o{};
    o.slice[0][0]=m_streetCentre.x; o.slice[0][1]=m_streetCentre.y;
    o.slice[0][2]=m_streetCentre.z; o.slice[0][3]=m_haveStreet ? 1.f : 0.f;
    for (const GlassDraw& draw : m_glass) {
        o.world = draw.world;
        m_cbObject->update(&o, sizeof(o));
        m_gpu.setCB(1, m_cbObject);
        drawMesh(*draw.mesh, m_progGlass);
    }
    m_glass.clear();
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);
}

void Renderer::drawGround(const GpuMesh& mesh) {
    drawStatic(mesh, Mat4::identity(), Vec3(1, 1, 1), false, 1.0f);
}

// ---------------------------------------------------------------- water -----
void Renderer::drawWater(const GpuMesh& mesh, const Vec3& camPos, float gridStep, const GpuMesh* fountain) {
    if (!mesh.vb || !m_progWater.prog) return;

    // Freeze the opaque scene before drawing either liquid. Nothing reads
    // the colour target being written. Restore the resolve's texture slots.
    const float shore = camPos.x*m_water.shore[0]+camPos.z*m_water.shore[1]-m_water.shore[2];
    const bool refraction = fountain || shore > -90.f;
    if (refraction) {
        setNoCull();
        m_gpu.setDepth(kDepthOff);
        m_gpu.setBlend(gpu::Blend::Opaque);
        m_gpu.setTopology(gpu::Topology::Triangles);
        gpu::View* scene = m_postfx.copyOpaqueScene();
        gpu::View* hdr = m_postfx.sceneRTV();
        m_gpu.setRenderTargets(&hdr, 1, m_depthTex->target());
        m_gpu.setTexture(0, m_shadowTex->srv());
        m_ibl.bindForShading(m_skyState.lightDir[3]);
        m_gpu.setTexture(16, scene);
        m_gpu.setDepth(kDepthDefault);
    }

    // The grid follows the camera, snapped to its own spacing. Without the snap
    // the vertices slide through the wave field as the camera moves and the
    // crests visibly crawl, which is the one artefact that gives away that the
    // sea is a moving mesh rather than water.
    const float step = (gridStep > 1e-4f) ? gridStep : 1.0f;
    const float sx = std::floor(camPos.x / step) * step;
    const float sz = std::floor(camPos.z / step) * step;

    CBObjectGPU o;
    o.world = matTranslate(Vec3(sx, 0.0f, sz));
    o.tint[0] = o.tint[1] = o.tint[2] = 1.0f; o.tint[3] = 0.0f;
    o.material[0] = 0.04f; o.material[1] = 0.0f;      // water is very smooth
    o.material[2] = 1.0f;  o.material[3] = 0.5f;      // and a plain dielectric
    o.detail[0] = 0.0f; o.detail[1] = 1.0f; o.detail[2] = 0.0f; o.detail[3] = 0.0f;
    o.surface[0] = 1.0f; o.surface[1] = 1.0f; o.surface[2] = 0.0f; o.surface[3] = 0.0f;
    o.detail[1] = refraction ? 1.f : 0.f;
    fillSliceConstants(o.slice);
    m_cbObject->update(&o, sizeof(o));
    m_gpu.setCB(1, m_cbObject);

    // How much water the light came through is the difference between the sea
    // bed's depth and the surface's, so the pass reads the prepass it is not
    // part of. Loaded, never filtered: it must not blur across a silhouette.
    m_gpu.setTexture(6, m_ssao.geometrySRV());

    m_gpu.setBlend(gpu::Blend::Alpha);
    // No culling: the surface is looked at from underneath as often as from
    // above, and there is only ever one layer of it in front of the eye.
    if (m_wireframe) setSolid(); else setNoCull();
    drawMesh(mesh, m_progWater);
    if (fountain) {
        o.detail[0] = 1.f;
        m_cbObject->update(&o, sizeof(o));
        m_gpu.setCB(1, m_cbObject);
        drawMesh(*fountain, m_progWater);
    }
    m_gpu.setTexture(16, nullptr);

    m_gpu.setTexture(6, nullptr);
    m_gpu.setBlend(gpu::Blend::Opaque);
    setSolid();
}

// ------------------------------------------------------------ particles -----
void Renderer::drawParticles(const std::vector<ParticleVertex>& particles) {
    if (particles.empty() || !m_progParticle.prog) return;

    m_gpu.setBlend(gpu::Blend::Alpha);
    m_gpu.setDepth(kDepthNoWrite);   // sorted-free: no depth write
    setNoCull();

    // The prepass geometry, for the soft intersection with solid surfaces.
    m_gpu.setTexture(6, m_ssao.geometrySRV());

    // Particles are lit per particle, in the vertex shader - a raindrop covers
    // a handful of pixels, so shading it per pixel would be pure waste. That
    // means the shadow map has to be readable from the vertex stage. The two
    // stages share one table here, and the scene pass already put the shadow
    // map and its samplers in t0, s0 and s3 for the pixel shaders - which is
    // also why t0 is left alone afterwards.
    m_gpu.setTexture(0, m_shadowTex->srv());
    m_gpu.setSampler(0, m_sampShadow);
    m_gpu.setSampler(3, m_sampShadowPoint);

    m_gpu.setVertexData(particles.data(), particles.size() * sizeof(ParticleVertex), sizeof(ParticleVertex));
    m_gpu.setProgram(m_progParticle.prog);
    m_gpu.setTopology(gpu::Topology::TriangleStrip);
    m_gpu.drawInstanced(4, (uint32_t)particles.size());

    m_gpu.setTexture(6, nullptr);
    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setDepth(kDepthDefault);
    setSolid();
    m_gpu.setTopology(gpu::Topology::Triangles);
}

// ---------------------------------------------------------------- lines -----
void Renderer::line(const Vec3& a, const Vec3& b, const Vec3& c, float alpha) {
    LineVertex v0 { a, { c.x, c.y, c.z, alpha } };
    LineVertex v1 { b, { c.x, c.y, c.z, alpha } };
    m_lines.push_back(v0);
    m_lines.push_back(v1);
}

void Renderer::lineCross(const Vec3& p, float s, const Vec3& c) {
    line(p - Vec3(s, 0, 0), p + Vec3(s, 0, 0), c);
    line(p - Vec3(0, s, 0), p + Vec3(0, s, 0), c);
    line(p - Vec3(0, 0, s), p + Vec3(0, 0, s), c);
}

void Renderer::lineCircle(const Vec3& c, float r, const Vec3& col, int segs) {
    for (int i = 0; i < segs; ++i) {
        float a0 = TWO_PI * (float)i / segs;
        float a1 = TWO_PI * (float)(i + 1) / segs;
        line(c + Vec3(std::cos(a0) * r, 0, std::sin(a0) * r),
             c + Vec3(std::cos(a1) * r, 0, std::sin(a1) * r), col);
    }
}

void Renderer::lineFlush(bool depthTest) {
    if (m_lines.empty()) return;
    m_gpu.setBlend(gpu::Blend::Alpha);
    m_gpu.setDepth(depthTest ? kDepthNoWrite : kDepthOff);
    setNoCull();
    m_gpu.setVertexData(m_lines.data(), m_lines.size() * sizeof(LineVertex), sizeof(LineVertex));
    m_gpu.setProgram(m_progLine.prog);
    m_gpu.setTopology(gpu::Topology::Lines);
    m_gpu.draw((uint32_t)m_lines.size());

    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setTopology(gpu::Topology::Triangles);
    setSolid();
    m_lines.clear();
}

// ---------------------------------------------------------- screenshot -----
// The finished image read back, written out as the simplest file format that
// needs no library: a 24 bit BMP, bottom up, rows padded to four bytes.
bool Renderer::saveScreenshot(const wchar_t* path) {
    std::vector<uint8_t> rgba;
    if (!m_gpu.backbuffer() || !m_gpu.readPixels(m_gpu.backbuffer(), rgba)) return false;
    const int w = (int)m_gpu.backbuffer()->width(), h = (int)m_gpu.backbuffer()->height();
    const int rowBytes = w * 3;
    const int pad = (4 - (rowBytes & 3)) & 3;
    const int stride = rowBytes + pad;
    const uint32_t imageBytes = (uint32_t)(stride * h);

    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wb") != 0 || !f) return false;
    uint8_t header[54] = {};
    const uint32_t fileBytes = 54u + imageBytes;
    header[0] = 'B'; header[1] = 'M';
    std::memcpy(header + 2, &fileBytes, 4);
    const uint32_t offset = 54;
    std::memcpy(header + 10, &offset, 4);
    const uint32_t infoSize = 40;
    std::memcpy(header + 14, &infoSize, 4);
    const int32_t iw = w, ih = h;
    std::memcpy(header + 18, &iw, 4);
    std::memcpy(header + 22, &ih, 4);
    const uint16_t planes = 1, bits = 24;
    std::memcpy(header + 26, &planes, 2);
    std::memcpy(header + 28, &bits, 2);
    std::memcpy(header + 34, &imageBytes, 4);
    std::fwrite(header, 1, sizeof(header), f);

    // The image is RGBA; a BMP row is BGR, and its first row is the BOTTOM of
    // the image.
    std::vector<uint8_t> row((size_t)stride, 0);
    for (int y = h - 1; y >= 0; --y) {
        const uint8_t* src = rgba.data() + (size_t)y * (size_t)w * 4;
        for (int x = 0; x < w; ++x) {
            row[(size_t)x * 3 + 0] = src[x * 4 + 2];
            row[(size_t)x * 3 + 1] = src[x * 4 + 1];
            row[(size_t)x * 3 + 2] = src[x * 4 + 0];
        }
        std::fwrite(row.data(), 1, (size_t)stride, f);
    }
    std::fclose(f);
    return true;
}

} // namespace pm
