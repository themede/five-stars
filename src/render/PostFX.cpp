#include "PostFX.h"
#include <cmath>
#include <algorithm>

namespace pm {

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

const char* tonemapperName(Tonemapper t) {
    switch (t) {
        case Tonemapper::ACES:     return "ACES";
        case Tonemapper::Hable:    return "Hable";
        case Tonemapper::Reinhard: return "Reinhard";
        case Tonemapper::Natural:  return "Natural";
        default:                   return "none";
    }
}

// Must match cbuffer CBPost in post.hlsl. Four float4 registers, no padding
// needed because every member lands inside one.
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
    float taa[4];     // xy jitter in uv, z history feedback, w frame number
    float lens[4];    // x sharpening, y vignette, z near blur, w velocity bound
};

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

// ---------------------------------------------------------------------------
bool PostFX::init(ID3D11Device* dev, ID3D11DeviceContext* ctx,
                  const std::wstring& shaderDir, int width, int height,
                  int maxSamples) {
    m_dev = dev; m_ctx = ctx; m_shaderDir = shaderDir;

    // How much MSAA the device will give us on a float target. The swap chain
    // itself is single sampled now: multisampling belongs to the HDR buffer,
    // because resolving after tone mapping is what would throw the extra range
    // away again.
    m_samples = 1;
    for (int want = (maxSamples > 4 ? 4 : maxSamples); want >= 2; want >>= 1) {
        UINT quality = 0;
        if (SUCCEEDED(dev->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_FLOAT,
                                                         (UINT)want, &quality)) && quality > 0) {
            m_samples = want;
            break;
        }
    }

    // ---- states ----
    {
        D3D11_RASTERIZER_DESC rd = {};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = FALSE;
        m_dev->CreateRasterizerState(&rd, &m_rs);
    }
    {
        D3D11_DEPTH_STENCIL_DESC dd = {};
        dd.DepthEnable = FALSE;
        dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        m_dev->CreateDepthStencilState(&dd, &m_dsOff);
    }
    {
        D3D11_BLEND_DESC bd = {};
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        m_dev->CreateBlendState(&bd, &m_bsOpaque);

        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend  = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOp   = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha  = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOpAlpha   = D3D11_BLEND_OP_ADD;
        m_dev->CreateBlendState(&bd, &m_bsAdd);
    }
    {
        D3D11_SAMPLER_DESC sd = {};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        m_dev->CreateSamplerState(&sd, &m_sampLinear);
    }
    {
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = sizeof(CBPostGPU);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_dev->CreateBuffer(&bd, nullptr, &m_cb);

        bd.ByteWidth = sizeof(CBCameraGPU);
        m_dev->CreateBuffer(&bd, nullptr, &m_cbCamera);
    }

    // A 1x1 black texture stands in for the bloom pyramid when bloom is off, so
    // the composite pass needs no second permutation.
    {
        const uint16_t zero[4] = { 0, 0, 0, 0 };   // half precision zeroes
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = 1;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA sr = {};
        sr.pSysMem = zero;
        sr.SysMemPitch = sizeof(zero);
        if (FAILED(m_dev->CreateTexture2D(&td, &sr, &m_blackTex))) {
            m_err = "post: black texture creation failed"; return false;
        }
        m_dev->CreateShaderResourceView(m_blackTex, nullptr, &m_blackSRV);
    }

    // ---- metering: a 256x256 log luminance pyramid, averaged by GenerateMips ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kLumSize;
        td.MipLevels = 0;                    // 0 = full chain down to 1x1
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16_FLOAT;   // weighted log luminance, weight
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_lumTex))) {
            m_err = "post: luminance texture creation failed"; return false;
        }
        D3D11_TEXTURE2D_DESC got;
        m_lumTex->GetDesc(&got);
        m_lumMips = (int)got.MipLevels;

        D3D11_RENDER_TARGET_VIEW_DESC rv = {};
        rv.Format = DXGI_FORMAT_R16G16_FLOAT;
        rv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        rv.Texture2D.MipSlice = 0;
        m_dev->CreateRenderTargetView(m_lumTex, &rv, &m_lumRTV);
        m_dev->CreateShaderResourceView(m_lumTex, nullptr, &m_lumSRV);
    }

    // ---- adapted exposure: two 1x1 pixels, ping ponged ----
    for (int i = 0; i < 2; ++i) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = 1;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R32_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_adaptTex[i]))) {
            m_err = "post: adaptation texture creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_adaptTex[i], nullptr, &m_adaptRTV[i]);
        m_dev->CreateShaderResourceView(m_adaptTex[i], nullptr, &m_adaptSRV[i]);

        // start already adapted to middle grey, so frame one is not a flash
        const float grey[4] = { -2.474f, 0.0f, 0.0f, 0.0f };   // log2(0.18)
        m_ctx->ClearRenderTargetView(m_adaptRTV[i], grey);
    }
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = 1;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R32_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_STAGING;
        td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        m_dev->CreateTexture2D(&td, nullptr, &m_readbackTex);
    }

    if (!createTargets(width, height)) return false;
    if (!reloadShaders()) return false;
    return true;
}

bool PostFX::reloadShaders() {
    const std::wstring path = m_shaderDir + L"post.hlsl";
    GpuProgram resolve, lum, adapt, pre, down, up, comp;

    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSResolve",        nullptr, 0, resolve, m_err)) return false;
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

    m_progResolve.release();   m_progResolve   = resolve;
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

    // ---- scene colour ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = m_width; td.Height = m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = (UINT)m_samples;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_hdrTex))) {
            m_err = "post: HDR target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_hdrTex, nullptr, &m_hdrRTV);

        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        if (m_samples > 1) {
            sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
        } else {
            sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            sv.Texture2D.MipLevels = 1;
        }
        m_dev->CreateShaderResourceView(m_hdrTex, &sv, &m_hdrSRV);
    }

    // ---- resolve destination, only needed when the HDR target is multisampled ----
    if (m_samples > 1) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = m_width; td.Height = m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_resolvedTex))) {
            m_err = "post: resolve target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_resolvedTex, nullptr, &m_resolvedRTV);
        m_dev->CreateShaderResourceView(m_resolvedTex, nullptr, &m_resolvedSRV);
    }

    // ---- full resolution ping pong for the camera effects ----
    for (int i = 0; i < 2; ++i) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)m_width; td.Height = (UINT)m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_workTex[i]))) {
            m_err = "post: camera effect target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_workTex[i], nullptr, &m_workRTV[i]);
        m_dev->CreateShaderResourceView(m_workTex[i], nullptr, &m_workSRV[i]);
    }

    // ---- TAA history, one to read and one to write ----
    for (int i = 0; i < 2; ++i) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)m_width; td.Height = (UINT)m_height;
        td.MipLevels = td.ArraySize = 1;
        // Same float format as the scene: the history holds linear radiance,
        // and rounding it to 8 bit would put a floor under how much of a
        // sub-pixel difference the accumulation can still represent.
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_taaTex[i]))) {
            m_err = "post: TAA history creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_taaTex[i], nullptr, &m_taaRTV[i]);
        m_dev->CreateShaderResourceView(m_taaTex[i], nullptr, &m_taaSRV[i]);
    }
    // A resized history is a history of a different image.
    m_taaReset = true;

    // ---- bloom pyramid, each level half the previous one ----
    m_bloomLevels = 0;
    for (int i = 0; i < kBloomLevels; ++i) {
        int w = m_width >> (i + 1);
        int h = m_height >> (i + 1);
        if (w < 4 || h < 4) break;

        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)w; td.Height = (UINT)h;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R11G11B10_FLOAT;   // bloom is positive and blurry
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_bloomTex[i]))) break;
        m_dev->CreateRenderTargetView(m_bloomTex[i], nullptr, &m_bloomRTV[i]);
        m_dev->CreateShaderResourceView(m_bloomTex[i], nullptr, &m_bloomSRV[i]);
        m_bloomW[i] = w; m_bloomH[i] = h;
        m_bloomLevels = i + 1;
    }
    return true;
}

void PostFX::releaseTargets() {
    for (int i = 0; i < 2; ++i) {
        safeRelease(m_workRTV[i]); safeRelease(m_workSRV[i]); safeRelease(m_workTex[i]);
        safeRelease(m_taaRTV[i]);  safeRelease(m_taaSRV[i]);  safeRelease(m_taaTex[i]);
    }
    safeRelease(m_hdrRTV); safeRelease(m_hdrSRV); safeRelease(m_hdrTex);
    safeRelease(m_resolvedRTV); safeRelease(m_resolvedSRV); safeRelease(m_resolvedTex);
    for (int i = 0; i < kBloomLevels; ++i) {
        safeRelease(m_bloomRTV[i]); safeRelease(m_bloomSRV[i]); safeRelease(m_bloomTex[i]);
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
    safeRelease(m_lumRTV); safeRelease(m_lumSRV); safeRelease(m_lumTex);
    for (int i = 0; i < 2; ++i) {
        safeRelease(m_adaptRTV[i]); safeRelease(m_adaptSRV[i]); safeRelease(m_adaptTex[i]);
    }
    safeRelease(m_readbackTex);
    safeRelease(m_blackSRV); safeRelease(m_blackTex);
    m_progResolve.release(); m_progLum.release(); m_progAdapt.release();
    m_progPrefilter.release(); m_progDown.release(); m_progUp.release();
    m_progComposite.release();
    m_progMotionBlur.release(); m_progDof.release(); m_progSsr.release();
    m_progTaa.release();
    safeRelease(m_cb); safeRelease(m_cbCamera); safeRelease(m_rs); safeRelease(m_dsOff);
    safeRelease(m_bsOpaque); safeRelease(m_bsAdd); safeRelease(m_sampLinear);
    m_dev = nullptr; m_ctx = nullptr;
}

float PostFX::exposure() const {
    // The same partial adaptation the shader does, see exposureFromLogLum.
    const float logLum = lerpf(m_readbackLogLum, -1.6f, 0.22f);
    float autoExp   = m_set.middleGrey / std::max(std::exp2(logLum), 1e-5f);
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
    c.taa[3] = (float)(m_frameIndex % 64);
    c.lens[0] = m_set.sharpen;
    c.lens[1] = m_set.vignette;
    c.lens[2] = m_set.nearBlur;
    c.lens[3] = m_velocity ? 1.0f : 0.0f;

    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_cbCamera, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, &c, sizeof(c));
        m_ctx->Unmap(m_cbCamera, 0);
    }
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

    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, &c, sizeof(c));
        m_ctx->Unmap(m_cb, 0);
    }
}

void PostFX::pass(ID3D11RenderTargetView* rtv, int w, int h, const GpuProgram& prog) {
    m_ctx->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT vp = {};
    vp.Width = (float)w; vp.Height = (float)h; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->VSSetShader(prog.vs, nullptr, 0);
    m_ctx->PSSetShader(prog.ps, nullptr, 0);
    m_ctx->Draw(3, 0);

    // Release the target immediately. In a chain like this one the output of a
    // pass is the input of the next, and D3D11 silently nulls a shader resource
    // binding whose resource is still bound for output - which reads as a pass
    // that samples pure black rather than as an error.
    ID3D11RenderTargetView* noRTV[1] = { nullptr };
    m_ctx->OMSetRenderTargets(1, noRTV, nullptr);
}

void PostFX::unbindSRVs() {
    ID3D11ShaderResourceView* none[8] = {};
    m_ctx->PSSetShaderResources(0, 8, none);
}

void PostFX::render(ID3D11RenderTargetView* dst, int dstW, int dstH, float dt) {
    if (!m_progComposite.ps) return;

    // The scene target is still bound for output when we get here. It has to be
    // let go before anything binds it for reading, because D3D11 resolves that
    // conflict by dropping the shader resource binding - the pass then samples
    // black and nothing anywhere reports an error.
    ID3D11RenderTargetView* noRTV[1] = { nullptr };
    m_ctx->OMSetRenderTargets(1, noRTV, nullptr);

    // Nothing in this stage uses a vertex buffer or a depth buffer.
    ID3D11Buffer* noVB[1] = { nullptr };
    UINT zero = 0;
    m_ctx->IASetInputLayout(nullptr);
    m_ctx->IASetVertexBuffers(0, 1, noVB, &zero, &zero);
    m_ctx->IASetIndexBuffer(nullptr, DXGI_FORMAT_R32_UINT, 0);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->RSSetState(m_rs);
    m_ctx->OMSetDepthStencilState(m_dsOff, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
    m_ctx->PSSetSamplers(1, 1, &m_sampLinear);
    m_ctx->PSSetConstantBuffers(4, 1, &m_cb);

    const float texelX = 1.0f / (float)m_width;
    const float texelY = 1.0f / (float)m_height;
    ID3D11ShaderResourceView* none = nullptr;

    // Bound for the whole chain; a pass that does not read it does not care.
    m_ctx->PSSetShaderResources(7, 1, &m_velocity);

    // ---- 1. resolve -------------------------------------------------------
    mark(GpuPass::Taa);
    if (m_samples > 1) {
        setConstants(texelX, texelY, dt);
        m_ctx->PSSetShaderResources(0, 1, &none);
        m_ctx->PSSetShaderResources(1, 1, &m_hdrSRV);
        pass(m_resolvedRTV, m_width, m_height, m_progResolve);
        m_ctx->PSSetShaderResources(1, 1, &none);
    }

    ID3D11ShaderResourceView* scene = sceneSRV();

    // ---- 1a. reflections ---------------------------------------------------
    // Before the accumulation, not after: the ray is jittered inside the
    // surface's lobe and it is TAA that turns one ray a frame into a blur.
    if (m_geometry) {
        m_ctx->PSSetConstantBuffers(9, 1, &m_cbCamera);
        setCameraConstants();
        setConstants(texelX, texelY, dt);
        m_ctx->PSSetShaderResources(5, 1, &m_geometry);
        if (m_set.ssr && m_set.ssrIntensity > 1e-3f && m_progSsr.ps) {
            mark(GpuPass::Reflections);
            m_ctx->PSSetShaderResources(0, 1, &scene);
            pass(m_workRTV[0], m_width, m_height, m_progSsr);
            m_ctx->PSSetShaderResources(0, 1, &none);
            scene = m_workSRV[0];
            mark(GpuPass::Taa);
        }
    }

    // ---- 1b. temporal AA --------------------------------------------------
    // Before the lens effects, not after. The history has to be of the SCENE:
    // accumulate after a depth of field pass and the blur compounds frame on
    // frame, because each frame blurs what the last one already blurred.
    if (m_set.taa && m_progTaa.ps && m_geometry) {
        const int hist = m_taaIndex;
        const int next = m_taaIndex ^ 1;
        m_ctx->PSSetShaderResources(0, 1, &scene);
        m_ctx->PSSetShaderResources(6, 1, &m_taaSRV[hist]);
        pass(m_taaRTV[next], m_width, m_height, m_progTaa);
        m_ctx->PSSetShaderResources(6, 1, &none);
        m_ctx->PSSetShaderResources(0, 1, &none);
        m_taaIndex = next;
        m_taaReset = false;
        scene = m_taaSRV[next];
    }

    // ---- 1c. camera effects ----------------------------------------------
    // Motion blur then depth of field, chained through a ping pong. Both need
    // the prepass geometry; without it they simply do not run, which is what
    // keeps the chain valid on the frames before the prepass has filled it.
    if (m_geometry) {
        int cur = (scene == m_workSRV[0]) ? 0 : -1;
        if (m_set.motionBlur && m_set.motionStrength > 1e-3f && m_progMotionBlur.ps) {
            mark(GpuPass::MotionBlur);
            const int next = (cur == 0) ? 1 : 0;
            m_ctx->PSSetShaderResources(0, 1, &scene);
            pass(m_workRTV[next], m_width, m_height, m_progMotionBlur);
            m_ctx->PSSetShaderResources(0, 1, &none);
            cur = next;
            scene = m_workSRV[next];
        }
        if (m_set.dof && m_set.maxCoc > 1e-4f && m_progDof.ps) {
            mark(GpuPass::DepthOfField);
            const int next = (cur == 0) ? 1 : 0;
            m_ctx->PSSetShaderResources(0, 1, &scene);
            pass(m_workRTV[next], m_width, m_height, m_progDof);
            m_ctx->PSSetShaderResources(0, 1, &none);
            scene = m_workSRV[next];
        }
    }

    // ---- 2. metering ------------------------------------------------------
    mark(GpuPass::Bloom);
    setConstants(1.0f / (float)kLumSize, 1.0f / (float)kLumSize, dt);
    m_ctx->PSSetShaderResources(0, 1, &scene);
    pass(m_lumRTV, kLumSize, kLumSize, m_progLum);
    m_ctx->PSSetShaderResources(0, 1, &none);
    m_ctx->PSSetShaderResources(5, 1, &none);
    // Box filtering the pyramid down to 1x1 is the average. It has to happen
    // with mip 0 no longer bound as a target, which pass() has already taken
    // care of.
    m_ctx->GenerateMips(m_lumSRV);

    // ---- 3. eye adaptation, ping ponged so the read and the write differ ---
    const int prev = m_adaptIndex;
    const int cur  = m_adaptIndex ^ 1;
    m_ctx->PSSetShaderResources(3, 1, &m_lumSRV);
    m_ctx->PSSetShaderResources(4, 1, &m_adaptSRV[prev]);
    pass(m_adaptRTV[cur], 1, 1, m_progAdapt);
    m_ctx->PSSetShaderResources(3, 1, &none);
    m_adaptIndex = cur;

    // Everything downstream - the bloom threshold and the composite - reads the
    // exposure straight out of this pixel, so it stays bound for the rest of
    // the chain. Note it is the texture just written, not the one just read.
    m_ctx->PSSetShaderResources(4, 1, &m_adaptSRV[cur]);

    // Pull last frame's value back for the HUD. DO_NOT_WAIT means we never
    // stall the pipeline on it; if the copy is not ready we keep the old number.
    if (m_readbackTex) {
        if (m_readbackPending) {
            D3D11_MAPPED_SUBRESOURCE ms;
            if (m_ctx->Map(m_readbackTex, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &ms) == S_OK) {
                m_readbackLogLum = *(const float*)ms.pData;
                m_ctx->Unmap(m_readbackTex, 0);
                m_readbackPending = false;
            }
        }
        if (!m_readbackPending) {
            m_ctx->CopyResource(m_readbackTex, m_adaptTex[cur]);
            m_readbackPending = true;
        }
    }

    // ---- 4. bloom ---------------------------------------------------------
    ID3D11ShaderResourceView* bloomResult = m_blackSRV;
    if (m_set.bloom && m_bloomLevels > 0) {
        // down: level 0 thresholds the scene, the rest just shrink
        for (int i = 0; i < m_bloomLevels; ++i) {
            ID3D11ShaderResourceView* src = (i == 0) ? scene : m_bloomSRV[i - 1];
            float sx = (i == 0) ? texelX : 1.0f / (float)m_bloomW[i - 1];
            float sy = (i == 0) ? texelY : 1.0f / (float)m_bloomH[i - 1];
            setConstants(sx, sy, dt);
            m_ctx->PSSetShaderResources(0, 1, &src);
            pass(m_bloomRTV[i], m_bloomW[i], m_bloomH[i],
                 (i == 0) ? m_progPrefilter : m_progDown);
            m_ctx->PSSetShaderResources(0, 1, &none);
        }
        // up: tent blur each level onto the one above it, accumulating
        m_ctx->OMSetBlendState(m_bsAdd, bf, 0xFFFFFFFF);
        for (int i = m_bloomLevels - 1; i >= 1; --i) {
            setConstants(1.0f / (float)m_bloomW[i], 1.0f / (float)m_bloomH[i], dt);
            m_ctx->PSSetShaderResources(0, 1, &m_bloomSRV[i]);
            pass(m_bloomRTV[i - 1], m_bloomW[i - 1], m_bloomH[i - 1], m_progUp);
            m_ctx->PSSetShaderResources(0, 1, &none);
        }
        m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
        bloomResult = m_bloomSRV[0];
    }

    // ---- 5. tone map into the back buffer ---------------------------------
    mark(GpuPass::Composite);
    setConstants(texelX, texelY, dt);
    m_ctx->PSSetShaderResources(0, 1, &scene);
    m_ctx->PSSetShaderResources(2, 1, &bloomResult);
    pass(dst, dstW, dstH, m_progComposite);

    // The HDR target becomes a render target again next frame, so it must not
    // still be bound as a shader resource.
    unbindSRVs();
    m_ctx->PSSetShaderResources(7, 1, &none);
    m_ctx->OMSetRenderTargets(1, &dst, nullptr);

    // Advance the jitter here rather than where it is read, so that every
    // read within one frame - the projection, then this stage - gets the
    // same offset. A jitter that changed halfway through a frame would be
    // resolved against a projection that never existed.
    ++m_frameIndex;
}

} // namespace pm
