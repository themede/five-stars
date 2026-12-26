// Renderer.cpp - the game renderer on Vulkan (src/gpu/Gfx.h). See Renderer.h.
#include "Renderer.h"
#include "../anim/FaceMotion.h"
#include "../anim/HairMotion.h"
#include "../anim/Hands.h"
#include "../anim/HelperBones.h"
#include "../anim/SoftFlesh.h"
#include "../anim/MuscleWork.h"
#include "../game/SkinState.h"
#include "../world/LandHeight.h"
#include "MeshOrient.h"
#include "Png.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace pm {

void GpuMesh::release() {
    if (vb && !piece) vb->release();
    if (ib && !piece) ib->release();
    vb = ib = nullptr; piece = false;
    indexCount = first = 0; vbBytes = ibBytes = 0;
    gaps.clear();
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
    float rt[4];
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
};
struct CBBonesGPU {
    Mat4 bones[kMaxBones];
    HairPose hair;
    FacePose face;
    FleshPose flesh;
    SkinLook skin;
    MusclePose muscle;
    float bodyWet[8] = {};   // last: who does not read it need not know
};
static_assert(sizeof(HairPose) == 2 * 4 * sizeof(float), "CBBones hair must match two float4s");
static_assert(sizeof(CBBonesGPU) <= gpu::kCBRange, "CBBones must fit in one constant buffer range");
static_assert(sizeof(FacePose) == 4 * 4 * sizeof(float), "CBBones face must match four float4s");
static_assert(sizeof(FleshPose) + sizeof(SkinLook) + sizeof(MusclePose) == 6 * 4 * sizeof(float), "CBBones flesh, skin and muscle must match six uint4s");
struct CBWeatherGPU {
    float wet[4];
    float wind[4];
    float atmos[4];
    float puddle[4];
    float land[8];     // relief: Kiln Hill, see landHeight() in common.hlsli
};
// Mirrors cbuffer CBWater (b6) in common.hlsli. The wave array is the contract
// between the water simulation and the surface shader - both evaluate the same
// components, which is the only reason a swimmer can float on what the GPU draws.
struct CBWaterGPU {
    float params[4];
    float params2[4];
    float tint[4];
    float absorb[4];
    float shore[4];
    float shoreB[4];
    float shoreC[4];
    float basin[4];
    float waveA[kMaxWaves][4];
    float waveB[kMaxWaves][4];
};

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
    m_profiler.init(&m_gpu);
    if (m_profiler.on()) m_postfx.setProfiler(&m_profiler);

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
        gpu::TextureDesc none;
        none.layers = 3;
        const uint32_t zero[1] = { 0 };
        const void* data[3] = { zero, zero, zero };
        m_noLightTex = m_gpu.createTexture(none, data);
        if (!m_shadowTex || !m_spotTex || !m_pointTex || !m_noLightTex) { m_lastError = "shadow map creation failed"; return false; }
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

    m_cbFrame      = m_gpu.createConstantBuffer(sizeof(CBFrameGPU));
    m_cbObject     = m_gpu.createConstantBuffer(sizeof(CBObjectGPU));
    m_cbBones      = m_gpu.createConstantBuffer(sizeof(CBBonesGPU));
    m_cbWeather    = m_gpu.createConstantBuffer(sizeof(CBWeatherGPU));
    m_cbWater      = m_gpu.createConstantBuffer(sizeof(CBWaterGPU));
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
        { "NORMAL",   0, VK_FORMAT_A2B10G10R10_SNORM_PACK32, 12 },
        { "COLOR",    0, VK_FORMAT_R32G32B32_SFLOAT, 16 },
        { "TEXCOORD", 1, VK_FORMAT_R32G32_SFLOAT,    28 },
        { "TANGENT",  0, VK_FORMAT_R8G8B8A8_SNORM,   36 },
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
    if (!m_rtfx.reloadShaders())   { m_lastError = m_rtfx.lastError();   return false; }

    Program skin, ground, vehicle, grime, shSkin, shStatic, line, sky, particle, preSkin, preStatic, water, lampAir;
    if (!compileProgram(L"skinned.hlsl", "VSMain", "PSMain", skinLayout, 8, skin))       return false;
    if (!compileProgram(L"ground.hlsl",  "VSMain", "PSMain", simpleLayout, 5, ground))   return false;
    if (!compileProgram(L"ground.hlsl",  "VSMain", "PSVehicle", simpleLayout, 5, vehicle)) return false;
    if (!compileProgram(L"grime.hlsl",   "VSMain", "PSMain", simpleLayout, 5, grime))    return false;
    if (!compileProgram(L"shadow.hlsl",  "VSSkin", "PSMain", skinLayout, 8, shSkin))     return false;
    if (!compileProgram(L"shadow.hlsl",  "VSStatic","PSMain", simpleLayout, 5, shStatic))return false;
    if (!compileProgram(L"line.hlsl",    "VSMain", "PSMain", lineLayout, 2, line))       return false;
    if (!compileProgram(L"sky.hlsl",     "VSMain", "PSMain", nullptr, 0, sky))           return false;
    if (!compileProgram(L"lamphaze.hlsl", "VSMain", "PSMain", nullptr, 0, lampAir))      return false;
    if (!compileProgram(L"weather.hlsl", "VSMain", "PSMain", particleLayout, 3, particle))return false;
    if (!compileProgram(L"prepass.hlsl", "VSSkin",  "PSMain", skinLayout, 8, preSkin))   return false;
    if (!compileProgram(L"prepass.hlsl", "VSStatic","PSMain", simpleLayout, 5, preStatic))return false;
    if (!compileProgram(L"water.hlsl",   "VSMain", "PSMain", simpleLayout, 5, water))    return false;

    m_progParticle.release();     m_progParticle = particle;
    m_progSkin.release();         m_progSkin = skin;
    m_progGround.release();       m_progGround = ground;
    m_progVehicle.release();      m_progVehicle = vehicle;
    m_progGrime.release();        m_progGrime = grime;
    m_progShadowSkin.release();   m_progShadowSkin = shSkin;
    m_progShadowStatic.release(); m_progShadowStatic = shStatic;
    m_progLine.release();         m_progLine = line;
    m_progSky.release();          m_progSky = sky;
    m_progLampHaze.release();     m_progLampHaze = lampAir;
    m_progPrepassSkin.release();   m_progPrepassSkin = preSkin;
    m_progPrepassStatic.release(); m_progPrepassStatic = preStatic;
    m_progWater.release();         m_progWater = water;
    for (ModuleProgram& m : m_modules) if (!compileModule(m)) return false;
    m_lastError.clear();
    return true;
}

// ------------------------------------------------------------- modules -----
// All three or none: on F5 a module with an error in it keeps what it had.
bool Renderer::compileModule(ModuleProgram& m) {
    for (size_t i = 0; i < m.layout.size(); ++i) m.layout[i].semantic = m.semantics[i].c_str();
    Program scene, prepass, shadow;
    auto one = [&](const std::string& vs, const std::string& ps, Program& out) {
        return vs.empty() || compileProgram(m.file.c_str(), vs.c_str(), ps.empty() ? nullptr : ps.c_str(),
                                            m.layout.data(), (uint32_t)m.layout.size(), out);
    };
    if (!one(m.vsScene, m.psScene, scene) || !one(m.vsPrepass, m.psPrepass, prepass) || !one(m.vsShadow, m.psShadow, shadow)) {
        scene.release(); prepass.release(); shadow.release();
        return false;
    }
    m.scene.release();   m.scene = scene;
    m.prepass.release(); m.prepass = prepass;
    m.shadow.release();  m.shadow = shadow;
    return true;
}

int Renderer::registerProgram(const ShaderProgramDesc& d) {
    static const gpu::VertexElement simple[] = {
        { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,  0 },
        { "NORMAL",   0, VK_FORMAT_A2B10G10R10_SNORM_PACK32, 12 },
        { "COLOR",    0, VK_FORMAT_R32G32B32_SFLOAT, 16 },
        { "TEXCOORD", 1, VK_FORMAT_R32G32_SFLOAT,    28 },
        { "TANGENT",  0, VK_FORMAT_R8G8B8A8_SNORM,   36 },
    };
    if (!d.file) { m_lastError = "registerProgram: no file"; return -1; }
    const gpu::VertexElement* layout = d.layout ? d.layout : simple;
    const uint32_t n = d.layout ? d.layoutCount : 5u;
    auto str = [](const char* p) { return p ? std::string(p) : std::string(); };
    ModuleProgram m;
    m.file = d.file;
    m.vsScene = str(d.vsScene);     m.psScene = str(d.psScene);
    m.vsPrepass = str(d.vsPrepass); m.psPrepass = str(d.psPrepass);
    m.vsShadow = str(d.vsShadow);   m.psShadow = str(d.psShadow);
    m.twoSided = d.twoSided;
    m.layout.assign(layout, layout + n);
    for (uint32_t i = 0; i < n; ++i) m.semantics.push_back(layout[i].semantic);
    if (!compileModule(m)) return -1;
    m_modules.push_back(std::move(m));
    return (int)m_modules.size() - 1;
}

bool Renderer::bindProgram(int program) {
    if (m_pass == RenderPass::Rays) return false;
    if (program < 0 || program >= (int)m_modules.size()) return false;
    const ModuleProgram& m = m_modules[(size_t)program];
    const bool camera = m_pass == RenderPass::Prepass || m_pass == RenderPass::Scene;
    const Program& p = m_pass == RenderPass::Prepass ? m.prepass : (m_pass == RenderPass::Scene ? m.scene : m.shadow);
    if (m_pass == RenderPass::None || !p.prog) return false;
    if (camera) { if (m.twoSided && !m_wireframe) setNoCull(); else setSolid(); }
    m_gpu.setProgram(p.prog);
    m_gpu.setTopology(gpu::Topology::Triangles);
    return true;
}

void Renderer::endProgram() {
    if (m_pass == RenderPass::Prepass || m_pass == RenderPass::Scene) setSolid();
}

// Gribb-Hartmann, for a row vector matrix: the planes are sums of columns.
void Renderer::beginPass(RenderPass p, GpuPass timer, const Mat4& m, float texel) {
    m_pass = p;
    m_passTexel = texel;
    m_profiler.begin(timer);
    m_planeCount = p == RenderPass::Shadow ? 5 : 6;      // a caster behind the near plane still casts
    for (int i = 0; i < 4; ++i) {
        m_planes[0][i] = m.m[i][3] + m.m[i][0];
        m_planes[1][i] = m.m[i][3] - m.m[i][0];
        m_planes[2][i] = m.m[i][3] + m.m[i][1];
        m_planes[3][i] = m.m[i][3] - m.m[i][1];
        m_planes[4][i] = m.m[i][3] - m.m[i][2];
        m_planes[5][i] = m.m[i][2];
    }
    for (float* q : { m_planes[0], m_planes[1], m_planes[2], m_planes[3], m_planes[4], m_planes[5] }) {
        const float l = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
        const float inv = l > 1e-9f ? 1.0f / l : 0.0f;
        for (int i = 0; i < 4; ++i) q[i] *= inv;
    }
}

// How far away a thing still matters to a ray: a bollard ten metres off is a
// speck in a puddle, the tower at the end of the avenue is half of it.
static bool rayWorthy(float dist, float r) { return dist < std::min(35.0f + r * 26.0f, 420.0f); }

bool Renderer::visible(const Vec3& c, float r) const {
    if (m_pass == RenderPass::Rays) return rayWorthy(length(c - m_rayEye) - r, r);
    for (int p = 0; p < m_planeCount; ++p) {
        const float* q = m_planes[p];
        if (q[0] * c.x + q[1] * c.y + q[2] * c.z + q[3] < -r) return false;
    }
    return !(m_passTexel > 0.0f && r < m_passTexel * 0.7f);
}

bool Renderer::visibleBox(const Vec3& mn, const Vec3& mx) const {
    const Vec3 c = (mn + mx) * 0.5f, e = (mx - mn) * 0.5f;
    if (m_pass == RenderPass::Rays) {
        const Vec3 q(clampf(m_rayEye.x, mn.x, mx.x), clampf(m_rayEye.y, mn.y, mx.y), clampf(m_rayEye.z, mn.z, mx.z));
        return rayWorthy(length(q - m_rayEye), length(e));
    }
    for (int p = 0; p < m_planeCount; ++p) {
        const float* q = m_planes[p];
        const float r = std::fabs(q[0]) * e.x + std::fabs(q[1]) * e.y + std::fabs(q[2]) * e.z;
        if (q[0] * c.x + q[1] * c.y + q[2] * c.z + q[3] < -r) return false;
    }
    return !(m_passTexel > 0.0f && length(e) < m_passTexel * 0.7f);
}

void Renderer::resize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    m_width = width; m_height = height;
    m_gpu.resize(width, height);
    if (!m_postfx.resize(width, height)) m_lastError = m_postfx.lastError();
    if (!m_ssao.resize(width, height))   m_lastError = m_ssao.lastError();
    m_rtfx.resize(width, height);
    releaseObj(m_depthTex);
    createDepth();
}

void Renderer::shutdown() {
    if (!m_cbFrame && !m_postfx.sceneRTV()) { m_gpu.shutdown(); return; }
    m_gpu.flush();
    m_profiler.shutdown();
    m_rayScene.shutdown();
    m_rtfx.shutdown();
    for (ModuleProgram& m : m_modules) { m.scene.release(); m.prepass.release(); m.shadow.release(); }
    m_modules.clear();
    m_progVehicle.release();
    m_progSkin.release(); m_progGround.release(); m_progGrime.release(); m_progShadowSkin.release();
    m_progShadowStatic.release(); m_progLine.release(); m_progSky.release(); m_progLampHaze.release();
    m_progPrepassSkin.release(); m_progPrepassStatic.release();
    m_progParticle.release(); m_progWater.release();
    releaseObj(m_cbFrame); releaseObj(m_cbObject); releaseObj(m_cbBones);
    releaseObj(m_cbWeather); releaseObj(m_cbWater);
    releaseObj(m_cbShadowPass); releaseObj(m_cbLights);
    m_detail.shutdown();
    releaseObj(m_irisTex);
    releaseObj(m_shadowTex); releaseObj(m_spotTex); releaseObj(m_pointTex); releaseObj(m_noLightTex);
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
void Renderer::setDecal(bool on, float slope) {
    if (!on) { setSolid(); return; }
    gpu::RasterState r;
    if (m_wireframe) { r.fill = VK_POLYGON_MODE_LINE; r.cull = VK_CULL_MODE_NONE; }
    r.depthBias = -14.0f; r.slopeBias = slope;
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
    mesh.runs([&](uint32_t first, uint32_t count) { m_gpu.drawIndexed(count, first); });
}

// ---------------------------------------------------------------------------
// A scan replaces the procedural detail for whatever maps it actually has. The
// bit field matters: a set with no occlusion map must be told so, or the shader
// samples a texture that was never bound and gets black, which reads as a
// surface in permanent shadow.
void Renderer::fillSurfaceConstants(float out[4]) const {
    if (!m_surface || !m_surface->valid()) {
        out[0] = 1.0f; out[1] = 1.0f; out[2] = 0.0f; out[3] = 0.0f;
        return;
    }
    out[0] = m_surface->tilesPerMetre();
    out[1] = m_surface->normalStrength();
    // 1 = replace colour, 2+mean = modulate. See applySurface in pbr.hlsli.
    out[2] = m_surface->modulates() ? (2.0f + m_surface->albedoMean()) : 1.0f;
    int maps = 0;
    if (m_surface->albedo()) maps |= 1;
    if (m_surface->normal()) maps |= 2;
    if (m_surface->orm())    maps |= 4;
    if (m_surface->fitsBox()) maps |= 8;
    if (m_surface->weathering()) maps |= 16;
    if (m_surface->foliage())    maps |= 32;
    if (m_surface->deep() > 0)   maps |= 256;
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

void Renderer::setFrameConstants(const FrameConstants& fc) {
    CBFrameGPU c;
    c.viewProj = fc.viewProj;
    m_cameraViewProj = m_passViewProj = fc.viewProj;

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
    memcpy(c.camPos, fc.camPos, sizeof(c.camPos));
    memcpy(c.lightDir, fc.lightDir, sizeof(c.lightDir));
    memcpy(c.lightColor, fc.lightColor, sizeof(c.lightColor));
    memcpy(c.fog, fc.fog, sizeof(c.fog));
    memcpy(c.sky, fc.sky, sizeof(c.sky));
    memcpy(c.camRight, fc.camRight, sizeof(c.camRight));
    memcpy(c.camUp, fc.camUp, sizeof(c.camUp));
    memcpy(c.camFwd, fc.camFwd, sizeof(c.camFwd));
    c.rt[0] = RtEffects::flags(m_rt); c.rt[1] = 0.0f;
    c.rt[2] = c.rt[3] = 0.0f;
    {
        float jx = 0.0f, jy = 0.0f;
        m_postfx.jitterPixels(jx, jy);
        c.rt[2] = 2.0f * jx / (float)m_width; c.rt[3] = -2.0f * jy / (float)m_height;
    }
    m_cbFrame->update(&c, sizeof(c));
    if (m_rt.any()) {
        m_frameBytes.assign((const uint8_t*)&c, (const uint8_t*)&c + sizeof(c));
        m_rtCam.viewProj = fc.viewProj;
        memcpy(m_rtCam.pos, fc.camPos, sizeof(m_rtCam.pos));
        memcpy(m_rtCam.right, fc.camRight, sizeof(m_rtCam.right));
        memcpy(m_rtCam.up, fc.camUp, sizeof(m_rtCam.up));
        memcpy(m_rtCam.fwd, fc.camFwd, sizeof(m_rtCam.fwd));
        m_rtCam.jitter[0] = c.rt[2]; m_rtCam.jitter[1] = c.rt[3];
    }
    m_night = fc.fog[3];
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
        m_frameViewProj = fc.viewProj;
    }

    // Remembered so the environment capture can tell whether the sky moved.
    memcpy(m_skyState.lightDir, fc.lightDir, sizeof(m_skyState.lightDir));
    memcpy(m_skyState.lightColor, fc.lightColor, sizeof(m_skyState.lightColor));
    memcpy(m_skyState.sky, fc.sky, sizeof(m_skyState.sky));
}

void Renderer::setWeatherConstants(const WeatherConstants& wc) {
    if (!m_cbWeather) return;
    CBWeatherGPU c;
    memcpy(c.wet, wc.wet, sizeof(c.wet));
    memcpy(c.wind, wc.wind, sizeof(c.wind));
    memcpy(c.atmos, wc.atmos, sizeof(c.atmos));
    memcpy(c.puddle, wc.puddle, sizeof(c.puddle));
    // relief: the heights at the crossings of Third Avenue. All zero = flat.
    for (int i = 0; i < 8; ++i) c.land[i] = Land::streetAt(430.0f, 320.0f + 80.0f * (float)i);
    m_gpu.setTexture(20, m_streetWater ? m_streetWater->srv() : nullptr);
    m_cbWeather->update(&c, sizeof(c));
    m_weatherBytes.assign((const uint8_t*)&c, (const uint8_t*)&c + sizeof(c));
    m_gpu.setCB(3, m_cbWeather);

    memcpy(m_skyState.wet, wc.wet, sizeof(m_skyState.wet));
    memcpy(m_skyState.atmos, wc.atmos, sizeof(m_skyState.atmos));
}

void Renderer::setWaterConstants(const WaterConstants& wc) {
    m_water = wc;
    if (!m_cbWater) return;
    CBWaterGPU c;
    memcpy(c.params,  wc.params,  sizeof(c.params));
    memcpy(c.params2, wc.params2, sizeof(c.params2));
    memcpy(c.tint,    wc.tint,    sizeof(c.tint));
    memcpy(c.absorb,  wc.absorb,  sizeof(c.absorb));
    memcpy(c.shore,   wc.shore,   sizeof(c.shore));
    memcpy(c.shoreB,  wc.shoreB,  sizeof(c.shoreB));
    memcpy(c.shoreC,  wc.shoreC,  sizeof(c.shoreC));
    memcpy(c.basin,   wc.basin,   sizeof(c.basin));
    memcpy(c.waveA,   wc.waveA,   sizeof(c.waveA));
    memcpy(c.waveB,   wc.waveB,   sizeof(c.waveB));
    m_cbWater->update(&c, sizeof(c));
    // Both stages: the surface displaces vertices with it, and every pixel
    // shader in the engine uses it for the underwater fog and the caustics.
    m_gpu.setCB(6, m_cbWater);
}

void Renderer::fitShadowCascades(const CascadeView& v) {
    // First call of the frame: what the rays do is settled here, so that the
    // shadow maps, the constants and the passes all speak of the same frame.
    const bool was = m_rt.any();
    m_rt = m_rtWanted;
    if (!m_rt.any() || !startRays()) m_rt = RtSettings();
    m_raysBuilt = false;
    if (was && !m_rt.any()) {                    // switched off: give the memory back
        m_gpu.setRaysActive(false);
        m_rayScene.shutdown();
        m_rtfx.resize(m_width, m_height);
    }
    m_postfx.setTracedReflections(m_rt.reflections);
    m_cascades.fit(v, kShadowSize, m_rt.sun);
}

void Renderer::beginShadowPass(int cascade) {
    cascade = (cascade < 0) ? 0 : (cascade >= kShadowCascades ? kShadowCascades - 1 : cascade);
    m_gpu.setTexture(0, nullptr);

    // First point in the frame where both the frame and the weather constants
    // are uploaded, which is exactly what the capture pass needs to call
    // skyColour(). It is a no-op on the frames where the sky has not moved.
    if (cascade == firstCascade()) { m_profiler.begin(GpuPass::Sky); m_ibl.update(m_skyState); }
    m_passCascade = cascade;
    beginPass(RenderPass::Shadow, GpuPass::Shadow, m_cascades.viewProj(cascade), m_cascades.texelWorld(cascade));

    CBShadowPassGPU sp = {};
    sp.viewProj = m_passViewProj = m_cascades.viewProj(cascade);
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
    beginPass(RenderPass::Prepass, GpuPass::Prepass, m_frameViewProj, 0.0f);
    m_passViewProj = m_cameraViewProj;
    m_gpu.clearTextures(0, 7);                 // t6 too: the rays are about to write what is in it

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
    m_pass = RenderPass::None;
    m_profiler.begin(GpuPass::AO);
    m_ssao.compute(!(m_rt.sun && m_rt.ambient));
    if (!m_raysBuilt) return;
    m_profiler.begin(GpuPass::Rays);
    m_ibl.bindForShading(m_skyState.lightDir[3]);
    uploadLights();
    m_rtfx.render(m_rt, m_rtCam, m_ssao.geometrySRV(), m_ssao.aoSRV());
}

// ------------------------------------------------------------------- rays ----
bool Renderer::startRays() {
    if (!m_gpu.hasRays() || m_raysBroken) return false;
    std::string why;
    if (!m_rtfx.ready() && !m_rtfx.init(&m_gpu, m_shaderDir, m_width, m_height)) why = m_rtfx.lastError();
    if (why.empty() && !m_rayScene.ready()) {
        std::vector<uint32_t> skin, bake;
        const std::wstring path = m_shaderDir + L"rt_skin.hlsl";
        if (loadShaderStage(path, "CSSkin", L"cs_6_5", skin, why) && loadShaderStage(path, "CSBake", L"cs_6_5", bake, why) &&
            m_rayScene.init(&m_gpu, skin, bake, why)) why.clear();
        else if (why.empty()) why = "rays: could not start";
    }
    if (!why.empty()) { m_raysBroken = true; m_lastError = why; return false; }
    m_gpu.setRaysActive(true);
    return true;
}

bool Renderer::beginRays(const Vec3& eye) {
    if (!m_rt.any()) return false;
    m_profiler.begin(GpuPass::RayBuild);
    m_pass = RenderPass::Rays;
    m_passTexel = 0.0f;
    m_rayEye = eye; m_rayOwner = 0; m_rayPose = 0;
    m_rayScene.begin();
    return true;
}

void Renderer::endRays() {
    if (m_pass != RenderPass::Rays) return;
    m_pass = RenderPass::None;
    m_rayScene.end(m_frameBytes.data(), m_frameBytes.size(), m_weatherBytes.data(), m_weatherBytes.size());
    m_raysBuilt = true;
}

static void rayMatrix(const Mat4& m, float out[12]) {
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) out[r * 4 + c] = m.m[c][r];
}

void Renderer::addStaticRay(const GpuMesh& mesh, const Mat4& world, const Vec3& tint) {
    // Where it is, from the matrix alone: meshes do not know their size.
    gpu::RayDraw d;
    d.vb = mesh.vb; d.ib = mesh.ib; d.stride = mesh.stride; d.count = mesh.indexCount; d.first = mesh.first;
    rayMatrix(world, d.world);
    gpu::RayRecord& r = d.rec;
    r.format = (uint32_t)gpu::RayFormat::Simple;
    r.tint[0] = tint.x; r.tint[1] = tint.y; r.tint[2] = tint.z;
    r.emissive = m_material.emissive;
    r.rough = m_material.roughness; r.metal = m_material.metallic; r.ao = m_material.ao; r.reflectance = m_material.reflectance;
    if (m_material.clearCoat) r.flags |= gpu::RayCoat;
    fillSurfaceConstants(r.uv);
    const float z = r.uv[2], maps = r.uv[3];
    r.uv[1] = z; r.uv[2] = maps; r.uv[3] = 0.0f;
    if (m_surface && m_surface->valid()) { r.tex[0] = rayTexture(m_surface->albedo()); r.tex[1] = rayTexture(m_surface->orm()); }
    if ((int)maps & 8) r.emissive = m_night;             // a tower's windows light up by themselves
    if ((int)maps & 32) r.flags |= gpu::RayLeaf;
    if (r.emissive > 1.5f && !(m_surface && m_surface->valid())) r.flags |= gpu::RayLamp;
    mesh.runs([&](uint32_t first, uint32_t count) { d.first = first; d.count = count; m_rayScene.add(d); });
}

void Renderer::addSkinnedRay(const GpuMesh& mesh, const Vec3& tint) {
    if (!m_rayPose) return;
    gpu::RayDraw d;
    d.vb = mesh.vb; d.ib = mesh.ib; d.stride = mesh.stride; d.count = mesh.indexCount;
    d.owner = m_rayOwner; d.pose = m_rayPose;
    gpu::RayRecord& r = d.rec;
    r.format = (uint32_t)gpu::RayFormat::Skin;
    r.tint[0] = tint.x; r.tint[1] = tint.y; r.tint[2] = tint.z;
    fillSurfaceConstants(r.uv);
    const float z = r.uv[2], maps = r.uv[3];
    r.uv[1] = z; r.uv[2] = maps; r.uv[3] = 0.0f;
    if (m_surface && m_surface->valid()) r.tex[0] = rayTexture(m_surface->albedo());
    m_rayScene.add(d);
}

bool Renderer::addLight(const PunctualLight& l) {
    if (m_lightCount >= kMaxLights) return false;
    m_lights[m_lightCount++] = l;
    return true;
}

int Renderer::prepareSpotShadows(const Vec3& cameraPos) {
    m_spotShadowCount = 0;
    if (m_rt.lamps) return 0;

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
    if (slot < 0 || slot >= m_spotShadowCount) { m_pass = RenderPass::None; return; }
    beginPass(RenderPass::SpotShadow, GpuPass::SpotShadow, m_spotViewProj[slot], 0.0f);
    m_gpu.clearTextures(0, 8);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_passViewProj = m_spotViewProj[slot];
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

int Renderer::preparePointShadows(const Vec3& cameraPos) {
    m_pointShadowCount = 0;
    if (!m_pointShadowsOn || m_rt.lamps) return 0;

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
    if (slot < 0 || slot >= m_pointShadowCount || face < 0 || face >= 6) { m_pass = RenderPass::None; return; }
    beginPass(RenderPass::PointShadow, GpuPass::PointShadow, m_pointViewProj[slot * 6 + face], 0.0f);
    m_gpu.clearTextures(0, 10);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_passViewProj = m_pointViewProj[slot * 6 + face];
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

void Renderer::beginScenePass() {
    beginPass(RenderPass::Scene, GpuPass::Scene, m_frameViewProj, 0.0f);
    m_passViewProj = m_cameraViewProj;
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

    m_gpu.setTexture(4, m_detail.srv());
    m_gpu.setTexture(8, m_detail.sssSrv());
    m_gpu.setSampler(2, m_sampDetail);

    m_postfx.setGeometry(m_ssao.geometrySRV());

    const bool traced = m_raysBuilt && m_rtfx.screenSRV() && m_rtfx.lightSRV();
    m_gpu.setTexture(5, traced ? m_rtfx.screenSRV() : m_ssao.aoSRV());
    bindTracedLight();
    m_gpu.setTexture(7, m_spotTex->srv());
    m_gpu.setTexture(9, m_pointTex->srv());
    uploadLights();
}

// Lights, packed and uploaded once for the whole pass.
void Renderer::uploadLights() {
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
            d.cone[1] = spot ? 1.0f + s.sourceRadius : 0.0f;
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
    m_gpu.setDepth(kDepthOff);
    setNoCull();
    m_gpu.setProgram(m_progSky.prog);
    m_gpu.setTopology(gpu::Topology::Triangles);
    m_gpu.draw(3);
    m_gpu.setDepth(kDepthDefault);
    setSolid();
}

void Renderer::drawLampHaze() {
    if (!lampHaze || !m_lightCount || !m_progLampHaze.prog) return;
    m_gpu.setDepth(kDepthOff);
    m_gpu.setBlend(gpu::Blend::Additive);
    setNoCull();
    m_gpu.setTexture(11, m_ssao.geometrySRV());
    m_gpu.setProgram(m_progLampHaze.prog);
    m_gpu.setTopology(gpu::Topology::Triangles);
    m_gpu.draw(3);
    m_gpu.setTexture(11, nullptr);
    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setDepth(kDepthDefault);
    setSolid();
}

void Renderer::presentOverlay(bool vsync) {
    gpu::View* bb = m_gpu.backbuffer()->target();
    const float black[4] = { 0, 0, 0, 1 };
    m_gpu.setRenderTargets(&bb, 1, nullptr);
    m_gpu.clearColor(bb, black);
    m_gpu.setViewport(0, 0, (float)m_width, (float)m_height);
    if (m_overlayFn) m_overlayFn(m_overlayUser, m_width, m_height);
    m_gpu.present(vsync);
}

void Renderer::present(bool vsync, float dt) {
    m_pass = RenderPass::None;
    gpu::View* bb = m_gpu.backbuffer()->target();
    m_postfx.render(bb, m_width, m_height, dt);
    if (m_rt.view > 0 && m_raysBuilt) {
        m_gpu.setRenderTargets(&bb, 1, nullptr);
        m_ibl.bindForShading(m_skyState.lightDir[3]);
        m_rtfx.view(m_rt, bb, m_ssao.geometrySRV());
    }
    if (m_overlayFn) {
        m_profiler.begin(GpuPass::Overlay);
        m_gpu.setRenderTargets(&bb, 1, nullptr);
        m_gpu.setViewport(0, 0, (float)m_width, (float)m_height);
        m_overlayFn(m_overlayUser, m_width, m_height);
    }
    m_profiler.endFrame();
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

static std::vector<PackedVertex> packed(const std::vector<SimpleVertex>& v) {
    std::vector<PackedVertex> out(v.size());
    auto ten = [](float x) { return (uint32_t)(int32_t)std::lround(clampf(x, -1.0f, 1.0f) * 511.0f) & 1023u; };
    for (size_t i = 0; i < v.size(); ++i) {
        const SimpleVertex& a = v[i];
        PackedVertex& b = out[i];
        b.pos = a.pos; b.col = a.col;
        b.nrm = ten(a.nrm.x) | ten(a.nrm.y) << 10 | ten(a.nrm.z) << 20;
        b.uv[0] = a.uv[0]; b.uv[1] = a.uv[1];
        std::memcpy(b.tan, a.tan, 4);
    }
    return out;
}

GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& idx) {
    GpuMesh m;
    if (v.empty() || idx.empty()) return m;
    std::vector<uint32_t> i = idx;
    m_orient.add(orientToNormals(v.data(), v.size(), i.data(), i.size()));
    m.vb = m_gpu.createBuffer(v.size() * sizeof(PackedVertex), gpu::BufVertex, packed(v).data());
    m.ib = m_gpu.createBuffer(i.size() * sizeof(uint32_t), gpu::BufIndex, i.data());
    if (!m.vb || !m.ib) { m.release(); return m; }
    m.indexCount = (uint32_t)i.size();
    m.stride = sizeof(PackedVertex);
    return m;
}

GpuMesh Renderer::createSimplePieces(const std::vector<SimplePiece>& pieces) {
    GpuMesh all;
    std::vector<PackedVertex> v;
    std::vector<uint32_t> idx;
    size_t nv = 0, ni = 0;
    for (const SimplePiece& p : pieces) if (!p.verts->empty() && !p.idx->empty()) { nv += p.verts->size(); ni += p.idx->size(); }
    if (!ni) return all;
    v.reserve(nv); idx.reserve(ni);
    all.stride = sizeof(PackedVertex);
    for (const SimplePiece& p : pieces) {
        *p.to = GpuMesh();
        if (p.verts->empty() || p.idx->empty()) continue;
        const uint32_t base = (uint32_t)v.size(), first = (uint32_t)idx.size();
        idx.insert(idx.end(), p.idx->begin(), p.idx->end());
        m_orient.add(orientToNormals(p.verts->data(), p.verts->size(), idx.data() + first, p.idx->size()));
        for (size_t i = first; i < idx.size(); ++i) idx[i] += base;
        const std::vector<PackedVertex> own = packed(*p.verts);
        v.insert(v.end(), own.begin(), own.end());
        p.to->first = first; p.to->indexCount = (uint32_t)p.idx->size(); p.to->stride = all.stride; p.to->piece = true;
    }
    all.vb = m_gpu.createBuffer(v.size() * sizeof(PackedVertex), gpu::BufVertex, v.data());
    all.ib = m_gpu.createBuffer(idx.size() * sizeof(uint32_t), gpu::BufIndex, idx.data());
    if (!all.vb || !all.ib) { all.release(); for (const SimplePiece& p : pieces) *p.to = GpuMesh(); return all; }
    all.indexCount = (uint32_t)idx.size();
    for (const SimplePiece& p : pieces) if (p.to->piece) { p.to->vb = all.vb; p.to->ib = all.ib; }
    return all;
}

void Renderer::updateDynamicMesh(GpuMesh& m, const std::vector<SimpleVertex>& v,
                                 const std::vector<uint32_t>& idx) {
    if (v.empty() || idx.empty()) { m.indexCount = 0; return; }
    std::vector<uint32_t> i = idx;
    orientToNormals(v.data(), v.size(), i.data(), i.size());
    const uint32_t vb = (uint32_t)(v.size() * sizeof(PackedVertex));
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
        m.stride = sizeof(PackedVertex);
    }
    m_gpu.updateBuffer(m.vb, packed(v).data(), vb);
    m_gpu.updateBuffer(m.ib, i.data(), ib);
    m.indexCount = (uint32_t)i.size();
}

bool Renderer::facePose(const FacePose* face, gpu::Device::Transient& at, uint32_t& bytes) {
    CBBonesGPU c; if (face) c.face = *face;
    bytes = (uint32_t)sizeof c;
    if (!m_gpu.transient(sizeof c, 256, at)) return false;
    memcpy(at.ptr, &c, sizeof c); return true;
}

void Renderer::setBones(const Mat4* bones, int count, const HairPose* hair, const HandPalette* hands,
                        const FacePose* face, const float* bodyWet, const FleshPose* flesh, const SkinLook* skin,
                        const MusclePose* muscle) {
    CBBonesGPU c;
    if (bodyWet) for (int i = 0; i < 8; ++i) c.bodyWet[i] = bodyWet[i];
    if (hair) c.hair = *hair;
    if (face) c.face = *face;
    if (flesh) c.flesh = *flesh;
    if (skin) c.skin = *skin;
    if (muscle) c.muscle = *muscle;
    int n = count < kMaxBones ? count : kMaxBones;
    for (int i = 0; i < n; ++i) c.bones[i] = bones[i];
    for (int i = n; i < kMaxBones; ++i) c.bones[i] = Mat4::identity();
    // Fingers ride on the hand bones, 11 and 16. A rig with more bones than a
    // person has (an imported one) keeps its own.
    static_assert(kHelperEnd <= kMaxBones, "fingers and helper bones fit in the palette");
    if (n > 16 && n <= kFingerFirst) placeFingers(bones[11], bones[16], hands, c.bones);
    if (n > 25 && n <= kFingerFirst) placeHelpers(c.bones);
    if (m_pass == RenderPass::Rays) { m_rayPose = m_rayScene.addPose(&c, sizeof(c)); return; }
    m_lastBones.assign((const uint8_t*)&c, (const uint8_t*)&c + sizeof(c));
    m_cbBones->update(&c, sizeof(c));
    m_gpu.setCB(2, m_cbBones);
}

void Renderer::amendBones(int bone, const Mat4& first, const FacePose* face) {
    if (m_lastBones.size() != sizeof(CBBonesGPU) || m_pass == RenderPass::Rays || bone < 0 || bone >= kMaxBones) return;
    CBBonesGPU& c = *(CBBonesGPU*)m_lastBones.data();
    c.bones[bone] = first * c.bones[bone];
    if (face) c.face = *face;
    m_cbBones->update(&c, sizeof(c));
    m_gpu.setCB(2, m_cbBones);
}

void Renderer::drawSkinned(const GpuMesh& mesh, const Vec3& tint, bool shadowPass, const Vec3* skin) {
    if (!mesh.vb) return;
    if (m_pass == RenderPass::Rays) { addSkinnedRay(mesh, tint); return; }
    CBObjectGPU o;
    o.world = Mat4::identity();
    o.tint[0] = tint.x; o.tint[1] = tint.y; o.tint[2] = tint.z;
    // 2 marks that gIris is bound. The skinned shader falls back to the
    // formula when this stays 1.
    o.tint[3] = m_irisTex ? 2.0f : 1.0f;
    o.material[0] = m_material.roughness; o.material[1] = m_material.metallic;
    o.material[2] = m_material.ao;        o.material[3] = m_material.reflectance + (m_material.clearCoat ? 2.0f : 0.0f);
    // The skinned pass has no use for these: the slices carry their own detail.
    const Vec3 bare = skin ? *skin : tint;
    o.detail[0] = bare.x; o.detail[1] = bare.y; o.detail[2] = bare.z;
    o.detail[3] = 0;
    fillSurfaceConstants(o.surface);
    fillSliceConstants(o.slice);
    m_cbObject->update(&o, sizeof(o));
    bindSurface();
    m_gpu.setTexture(16, m_irisTex ? m_irisTex->srv() : nullptr);
    m_gpu.setCB(1, m_cbObject);

    const Program& p = m_prepassActive ? m_progPrepassSkin
                                      : (shadowPass ? m_progShadowSkin
                                      : m_skinProgram >= 0 && m_skinProgram < (int)m_modules.size() ? m_modules[(size_t)m_skinProgram].scene : m_progSkin);
    const bool open = mesh.twoSided && (m_prepassActive || !shadowPass) && !m_wireframe;
    if (open) setNoCull();
    drawMesh(mesh, p);
    if (open) setSolid();
}

void Renderer::drawStatic(const GpuMesh& mesh, const Mat4& world, const Vec3& tint, bool shadowPass,
                          float gridAmount) {
    if (!mesh.vb) return;
    if (m_pass == RenderPass::Rays) { addStaticRay(mesh, world, tint); return; }
    CBObjectGPU o;
    o.world = world;
    o.tint[0] = tint.x; o.tint[1] = tint.y; o.tint[2] = tint.z; o.tint[3] = gridAmount;
    o.material[0] = m_material.roughness; o.material[1] = m_material.metallic;
    o.material[2] = m_material.ao;        o.material[3] = m_material.reflectance + (m_material.clearCoat ? 2.0f : 0.0f);
    o.detail[0] = (float)(int)m_material.detail;
    o.detail[1] = detailTilesPerMetre(m_material.detail);
    o.detail[2] = m_material.detailStrength;
    o.detail[3] = m_material.emissive;
    if (m_surface && m_surface->deep() > 0) {       // no procedural detail under a scan
        o.detail[0] = (float)m_surface->across();
        o.detail[1] = (float)m_surface->rows();
        o.detail[2] = m_surface->deep();
    }
    fillSurfaceConstants(o.surface);
    fillSliceConstants(o.slice);
    m_cbObject->update(&o, sizeof(o));
    bindSurface();
    m_gpu.setCB(1, m_cbObject);

    const Program& p = m_prepassActive ? m_progPrepassStatic
                                      : (shadowPass ? m_progShadowStatic
                                      : m_material.vehicleFinish ? m_progVehicle : m_progGround);
    drawMesh(mesh, p);
}

void Renderer::drawGrime(const std::vector<const GpuMesh*>& sheets, float amount) {
    if (sheets.empty() || amount <= 0.0f || m_prepassActive || m_pass == RenderPass::Rays) return;
    CBObjectGPU o{};
    o.world = Mat4::identity();
    o.detail[3] = amount;
    m_cbObject->update(&o, sizeof(o));
    m_gpu.setCB(1, m_cbObject);
    m_gpu.setBlend(gpu::Blend::Multiply);
    m_gpu.setDepth(kDepthNoWrite);
    setDecal(true);
    for (const GpuMesh* m : sheets) if (m->vb) drawMesh(*m, m_progGrime);
    setDecal(false);
    m_gpu.setDepth(kDepthDefault);
    m_gpu.setBlend(gpu::Blend::Opaque);
}

void Renderer::queueGlass(const GpuMesh& mesh, const Mat4& world) {
    if (mesh.vb && m_pass != RenderPass::Rays) m_glass.push_back({ &mesh, world });
}

void Renderer::flushGlass(const Vec3& eye) {
    if (m_glass.empty()) return;
    auto far2 = [&](const GlassPane& g) {
        return lengthSq(transformPoint(g.world, Vec3(0, 0, 0)) - eye);
    };
    std::stable_sort(m_glass.begin(), m_glass.end(),
                     [&](const GlassPane& a, const GlassPane& b) { return far2(a) > far2(b); });
    const Material before = m_material;
    Material pane;
    pane.roughness = 0.05f;
    pane.reflectance = 4.5f;                    // 4 and up: see carGlass in ground.hlsl
    setMaterial(pane);
    setSurface(nullptr);
    m_gpu.setBlend(gpu::Blend::Alpha);
    m_gpu.setDepth(kDepthNoWrite);
    if (m_wireframe) setSolid(); else setNoCull();
    for (const GlassPane& g : m_glass) drawStatic(*g.mesh, g.world, Vec3(1, 1, 1), false);
    m_glass.clear();
    m_gpu.setBlend(gpu::Blend::Opaque);
    m_gpu.setDepth(kDepthDefault);
    setSolid();
    setMaterial(before);
}

void Renderer::drawGround(const GpuMesh& mesh) {
    drawStatic(mesh, Mat4::identity(), Vec3(1, 1, 1), false, 1.0f);
}

// ---------------------------------------------------------------- water -----
void Renderer::drawWater(const GpuMesh& mesh, const Vec3& camPos, float gridStep, float cellGrowth) {
    if (!mesh.vb || !m_progWater.prog) return;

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
    o.tint[3] = cellGrowth;                           // cell width per root metre: gridCell in water.hlsl
    o.material[0] = 0.04f; o.material[1] = 0.0f;      // water is very smooth
    o.material[2] = 1.0f;  o.material[3] = 0.5f;      // and a plain dielectric
    o.detail[0] = 0.0f; o.detail[1] = 1.0f; o.detail[2] = 0.0f; o.detail[3] = 0.0f;
    o.surface[0] = 1.0f; o.surface[1] = 1.0f; o.surface[2] = 0.0f; o.surface[3] = 0.0f;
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

    bindTracedLight();
    m_gpu.setBlend(gpu::Blend::Opaque);
    setSolid();
}

// t6 is lent to the water and the particles for the depth of the prepass. Smoke may be
// drawn between two solid things, and the second still has to find its light there.
void Renderer::bindTracedLight() {
    const bool traced = m_raysBuilt && m_rtfx.screenSRV() && m_rtfx.lightSRV();
    m_gpu.setTexture(6, m_pass != RenderPass::Scene ? nullptr : traced ? m_rtfx.lightSRV() : m_noLightTex->srv());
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

    bindTracedLight();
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
