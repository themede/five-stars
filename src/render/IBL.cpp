#if !PM_VULKAN   // the Direct3D 11 backend; the Vulkan one is IBLVk.cpp
#include "IBL.h"
#include <cmath>
#include <algorithm>

namespace pm {

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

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

    return differs4(a.lightDir, b.lightDir) ||
           differs4(a.lightColor, b.lightColor) ||
           differs4(a.sky, b.sky) ||
           differs1(a.atmos[0], b.atmos[0]) ||   // fog density veils the sun disc
           differs1(a.wet[2], b.wet[2]);         // lightning lights the whole dome
}

// ---------------------------------------------------------------------------
bool IBL::init(ID3D11Device* dev, ID3D11DeviceContext* ctx, const std::wstring& shaderDir) {
    m_dev = dev; m_ctx = ctx; m_shaderDir = shaderDir;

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
    }
    {
        D3D11_SAMPLER_DESC sd = {};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        m_dev->CreateSamplerState(&sd, &m_samp);
    }
    {
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = sizeof(CBIblGPU);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_dev->CreateBuffer(&bd, nullptr, &m_cb);
    }

    if (!createResources()) return false;
    if (!reloadShaders()) return false;

    buildBrdfLut();   // scene independent: once is enough
    return true;
}

bool IBL::createResources() {
    // ---- sky capture: full mip chain, because the prefilter picks a mip per
    // sample to keep the sun disc from sparkling through the rough levels ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kSkySize;
        td.MipLevels = 0;
        td.ArraySize = 6;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        td.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE | D3D11_RESOURCE_MISC_GENERATE_MIPS;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_skyTex))) {
            m_err = "ibl: sky cube creation failed"; return false;
        }
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = td.Format;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
        sv.TextureCube.MipLevels = (UINT)-1;
        m_dev->CreateShaderResourceView(m_skyTex, &sv, &m_skySRV);

        for (int f = 0; f < 6; ++f) {
            D3D11_RENDER_TARGET_VIEW_DESC rv = {};
            rv.Format = td.Format;
            rv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
            rv.Texture2DArray.MipSlice = 0;
            rv.Texture2DArray.FirstArraySlice = (UINT)f;
            rv.Texture2DArray.ArraySize = 1;
            m_dev->CreateRenderTargetView(m_skyTex, &rv, &m_skyRTV[f]);
        }
    }

    // ---- prefiltered specular: one mip per roughness step ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kSpecSize;
        td.MipLevels = kSpecMips;
        td.ArraySize = 6;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        td.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_specTex))) {
            m_err = "ibl: specular cube creation failed"; return false;
        }
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = td.Format;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
        sv.TextureCube.MipLevels = kSpecMips;
        m_dev->CreateShaderResourceView(m_specTex, &sv, &m_specSRV);

        for (int m = 0; m < kSpecMips; ++m)
            for (int f = 0; f < 6; ++f) {
                D3D11_RENDER_TARGET_VIEW_DESC rv = {};
                rv.Format = td.Format;
                rv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
                rv.Texture2DArray.MipSlice = (UINT)m;
                rv.Texture2DArray.FirstArraySlice = (UINT)f;
                rv.Texture2DArray.ArraySize = 1;
                m_dev->CreateRenderTargetView(m_specTex, &rv, &m_specRTV[m][f]);
            }
    }

    // ---- irradiance: tiny, because a cosine convolution has no detail left ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kIrrSize;
        td.MipLevels = 1;
        td.ArraySize = 6;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        td.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_irrTex))) {
            m_err = "ibl: irradiance cube creation failed"; return false;
        }
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = td.Format;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
        sv.TextureCube.MipLevels = 1;
        m_dev->CreateShaderResourceView(m_irrTex, &sv, &m_irrSRV);

        for (int f = 0; f < 6; ++f) {
            D3D11_RENDER_TARGET_VIEW_DESC rv = {};
            rv.Format = td.Format;
            rv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
            rv.Texture2DArray.MipSlice = 0;
            rv.Texture2DArray.FirstArraySlice = (UINT)f;
            rv.Texture2DArray.ArraySize = 1;
            m_dev->CreateRenderTargetView(m_irrTex, &rv, &m_irrRTV[f]);
        }
    }

    // ---- BRDF LUT ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kLutSize;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_lutTex))) {
            m_err = "ibl: BRDF LUT creation failed"; return false;
        }
        m_dev->CreateShaderResourceView(m_lutTex, nullptr, &m_lutSRV);
        m_dev->CreateRenderTargetView(m_lutTex, nullptr, &m_lutRTV);
    }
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
    if (m_lutRTV) buildBrdfLut();
    m_haveCapture = false;      // force a recapture with the new shaders
    return true;
}

void IBL::shutdown() {
    for (int f = 0; f < 6; ++f) { safeRelease(m_skyRTV[f]); safeRelease(m_irrRTV[f]); }
    for (int m = 0; m < kSpecMips; ++m)
        for (int f = 0; f < 6; ++f) safeRelease(m_specRTV[m][f]);
    safeRelease(m_skySRV);  safeRelease(m_skyTex);
    safeRelease(m_specSRV); safeRelease(m_specTex);
    safeRelease(m_irrSRV);  safeRelease(m_irrTex);
    safeRelease(m_lutRTV);  safeRelease(m_lutSRV); safeRelease(m_lutTex);
    m_progSkyFace.release(); m_progPrefilter.release();
    m_progIrradiance.release(); m_progLut.release();
    safeRelease(m_cb); safeRelease(m_rs); safeRelease(m_dsOff);
    safeRelease(m_bsOpaque); safeRelease(m_samp);
    m_dev = nullptr; m_ctx = nullptr;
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
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, &c, sizeof(c));
        m_ctx->Unmap(m_cb, 0);
    }
}

void IBL::pass(ID3D11RenderTargetView* rtv, int w, int h, const GpuProgram& prog) {
    m_ctx->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT vp = {};
    vp.Width = (float)w; vp.Height = (float)h; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->VSSetShader(prog.vs, nullptr, 0);
    m_ctx->PSSetShader(prog.ps, nullptr, 0);
    m_ctx->Draw(3, 0);

    // Same rule as in PostFX: the output of one pass is the input of the next,
    // and D3D11 drops a shader resource binding that is still bound for output.
    ID3D11RenderTargetView* noRTV[1] = { nullptr };
    m_ctx->OMSetRenderTargets(1, noRTV, nullptr);
}

void IBL::buildBrdfLut() {
    if (!m_progLut.ps) return;
    ID3D11Buffer* noVB[1] = { nullptr };
    UINT zero = 0;
    m_ctx->IASetInputLayout(nullptr);
    m_ctx->IASetVertexBuffers(0, 1, noVB, &zero, &zero);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->RSSetState(m_rs);
    m_ctx->OMSetDepthStencilState(m_dsOff, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
    m_ctx->PSSetConstantBuffers(5, 1, &m_cb);
    setGenConstants(0, 0.0f, 0.0f, (float)kSkySize);
    pass(m_lutRTV, kLutSize, kLutSize, m_progLut);
}

bool IBL::update(const SkyState& sky, bool force) {
    if (!m_progSkyFace.ps) return false;
    if (!force && m_haveCapture && !skyMoved(sky, m_captured)) return false;

    m_captured = sky;
    m_haveCapture = true;
    ++m_rebuilds;

    ID3D11Buffer* noVB[1] = { nullptr };
    UINT zero = 0;
    ID3D11ShaderResourceView* none = nullptr;

    m_ctx->IASetInputLayout(nullptr);
    m_ctx->IASetVertexBuffers(0, 1, noVB, &zero, &zero);
    m_ctx->IASetIndexBuffer(nullptr, DXGI_FORMAT_R32_UINT, 0);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->RSSetState(m_rs);
    m_ctx->OMSetDepthStencilState(m_dsOff, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
    m_ctx->PSSetSamplers(1, 1, &m_samp);
    m_ctx->PSSetConstantBuffers(5, 1, &m_cb);

    // ---- 1. capture the sky into a cube ----
    // The frame and weather constant buffers are already bound by the renderer,
    // so this really is the same skyColour() the background is drawn with.
    m_ctx->PSSetShaderResources(4, 1, &none);
    for (int f = 0; f < 6; ++f) {
        setGenConstants(f, 0.0f, 0.0f, (float)kSkySize);
        pass(m_skyRTV[f], kSkySize, kSkySize, m_progSkyFace);
    }
    m_ctx->GenerateMips(m_skySRV);

    // ---- 2. prefilter, roughness rising with the mip ----
    m_ctx->PSSetShaderResources(4, 1, &m_skySRV);
    for (int m = 0; m < m_specMips; ++m) {
        const float roughness = (m_specMips > 1) ? (float)m / (float)(m_specMips - 1) : 0.0f;
        const int size = std::max(1, kSpecSize >> m);
        for (int f = 0; f < 6; ++f) {
            setGenConstants(f, roughness, 0.0f, (float)kSkySize);
            pass(m_specRTV[m][f], size, size, m_progPrefilter);
        }
    }

    // ---- 3. diffuse irradiance ----
    // Convolving from mip 2 rather than mip 0: the result is a cosine lobe
    // either way, and the pre-blurred source needs far fewer samples to be
    // free of noise.
    for (int f = 0; f < 6; ++f) {
        setGenConstants(f, 0.0f, 2.0f, (float)kSkySize);
        pass(m_irrRTV[f], kIrrSize, kIrrSize, m_progIrradiance);
    }

    m_ctx->PSSetShaderResources(4, 1, &none);
    return true;
}

void IBL::bindForShading(float intensity) {
    CBIblGPU c = {};
    c.gen[0] = c.gen[1] = c.gen[2] = 0.0f;
    c.gen[3] = (float)kSkySize;
    c.params[0] = (float)m_specMips;
    c.params[1] = intensity;
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, &c, sizeof(c));
        m_ctx->Unmap(m_cb, 0);
    }
    ID3D11ShaderResourceView* srvs[3] = { m_irrSRV, m_specSRV, m_lutSRV };
    m_ctx->PSSetShaderResources(1, 3, srvs);
    m_ctx->PSSetSamplers(1, 1, &m_samp);
    m_ctx->PSSetConstantBuffers(5, 1, &m_cb);
}

} // namespace pm

#endif // !PM_VULKAN
