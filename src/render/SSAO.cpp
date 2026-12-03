#include "SSAO.h"
#include <algorithm>

namespace pm {

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

// Must match cbuffer CBAO in ao.hlsl.
struct CBAOGPU {
    float params[4];   // x radius, y intensity, z contact length, w unused
    float screen[4];   // xy 1/size, zw size
};

bool SSAO::init(ID3D11Device* dev, ID3D11DeviceContext* ctx,
                const std::wstring& shaderDir, int width, int height, int samples) {
    m_dev = dev; m_ctx = ctx; m_shaderDir = shaderDir;
    m_samples = std::max(1, samples);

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
        // Point, not linear: a filtered normal or depth between two surfaces is
        // a value that exists on neither of them, and the horizon search reacts
        // to that as a hard occluder.
        D3D11_SAMPLER_DESC sd = {};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        m_dev->CreateSamplerState(&sd, &m_samp);
    }
    {
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = sizeof(CBAOGPU);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_dev->CreateBuffer(&bd, nullptr, &m_cb);
    }
    {
        const uint8_t white[4] = { 255, 255, 0, 255 };   // ao = 1, contact = 1
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = 1;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA sr = {};
        sr.pSysMem = white;
        sr.SysMemPitch = 4;
        if (FAILED(m_dev->CreateTexture2D(&td, &sr, &m_whiteTex))) {
            m_err = "ssao: white texture creation failed"; return false;
        }
        m_dev->CreateShaderResourceView(m_whiteTex, nullptr, &m_whiteSRV);
    }

    if (!createTargets(width, height)) return false;
    if (!reloadShaders()) return false;
    return true;
}

bool SSAO::createTargets(int width, int height) {
    m_width = std::max(1, width);
    m_height = std::max(1, height);

    // ---- prepass: world normal in rgb, view depth in a ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)m_width; td.Height = (UINT)m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;   // depth in metres needs the range
        td.SampleDesc.Count = (UINT)m_samples;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_gbufTex))) {
            m_err = "ssao: prepass target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_gbufTex, nullptr, &m_gbufRTV);

        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {};
        sv.Format = td.Format;
        if (m_samples > 1) {
            sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
        } else {
            sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            sv.Texture2D.MipLevels = 1;
        }
        m_dev->CreateShaderResourceView(m_gbufTex, &sv, &m_gbufSRV);
    }

    if (m_samples > 1) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)m_width; td.Height = (UINT)m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, &m_flatTex))) {
            m_err = "ssao: prepass resolve target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(m_flatTex, nullptr, &m_flatRTV);
        m_dev->CreateShaderResourceView(m_flatTex, nullptr, &m_flatSRV);
    }

    // ---- velocity ----
    for (int i = 0; i < (m_samples > 1 ? 2 : 1); ++i) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)m_width; td.Height = (UINT)m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R16G16_FLOAT;
        td.SampleDesc.Count = i == 0 ? (UINT)m_samples : 1u;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D** tex = i == 0 ? &m_velTex : &m_velFlatTex;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, tex))) {
            m_err = "ssao: velocity target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(*tex, nullptr, i == 0 ? &m_velRTV : &m_velFlatRTV);
        m_dev->CreateShaderResourceView(*tex, nullptr, i == 0 ? &m_velSRV : &m_velFlatSRV);
    }

    // ---- AO and its blurred copy ----
    for (int i = 0; i < 2; ++i) {
        ID3D11Texture2D** tex = i == 0 ? &m_aoTex : &m_blurTex;
        ID3D11RenderTargetView** rtv = i == 0 ? &m_aoRTV : &m_blurRTV;
        ID3D11ShaderResourceView** srv = i == 0 ? &m_aoSRV : &m_blurSRV;

        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)m_width; td.Height = (UINT)m_height;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_dev->CreateTexture2D(&td, nullptr, tex))) {
            m_err = "ssao: AO target creation failed"; return false;
        }
        m_dev->CreateRenderTargetView(*tex, nullptr, rtv);
        m_dev->CreateShaderResourceView(*tex, nullptr, srv);
    }
    return true;
}

void SSAO::releaseTargets() {
    safeRelease(m_gbufRTV); safeRelease(m_gbufSRV); safeRelease(m_gbufTex);
    safeRelease(m_flatRTV); safeRelease(m_flatSRV); safeRelease(m_flatTex);
    safeRelease(m_velRTV);  safeRelease(m_velSRV);  safeRelease(m_velTex);
    safeRelease(m_velFlatRTV); safeRelease(m_velFlatSRV); safeRelease(m_velFlatTex);
    safeRelease(m_aoRTV);   safeRelease(m_aoSRV);   safeRelease(m_aoTex);
    safeRelease(m_blurRTV); safeRelease(m_blurSRV); safeRelease(m_blurTex);
}

bool SSAO::resize(int width, int height) {
    if (width <= 0 || height <= 0) return true;
    releaseTargets();
    return createTargets(width, height);
}

bool SSAO::reloadShaders() {
    const std::wstring path = m_shaderDir + L"ao.hlsl";
    GpuProgram res, resVel, ao, blur;
    if (m_samples > 1 &&
        !compileGpuProgram(m_dev, path, "VSFullscreen", "PSResolve", nullptr, 0, res, m_err)) return false;
    if (m_samples > 1 &&
        !compileGpuProgram(m_dev, path, "VSFullscreen", "PSResolveVelocity", nullptr, 0, resVel, m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSMain", nullptr, 0, ao,   m_err)) return false;
    if (!compileGpuProgram(m_dev, path, "VSFullscreen", "PSBlur", nullptr, 0, blur, m_err)) return false;

    if (m_samples > 1) {
        m_progResolve.release();    m_progResolve = res;
        m_progResolveVel.release(); m_progResolveVel = resVel;
    }
    m_progAO.release();   m_progAO   = ao;
    m_progBlur.release(); m_progBlur = blur;
    m_err.clear();
    return true;
}

void SSAO::shutdown() {
    releaseTargets();
    safeRelease(m_whiteSRV); safeRelease(m_whiteTex);
    m_progResolve.release(); m_progResolveVel.release(); m_progAO.release(); m_progBlur.release();
    safeRelease(m_cb); safeRelease(m_rs); safeRelease(m_dsOff);
    safeRelease(m_bsOpaque); safeRelease(m_samp);
    m_dev = nullptr; m_ctx = nullptr;
}

ID3D11ShaderResourceView* SSAO::geometrySRV() const {
    // Single sampled by construction: the resolve above flattens the MSAA copy
    // every frame, so a caller can Load() this without a per-sample path.
    return (m_samples > 1) ? m_flatSRV : m_gbufSRV;
}

ID3D11ShaderResourceView* SSAO::aoSRV() const {
    // Always the full sized target, even when AO is off - it is cleared to white
    // instead. A 1x1 stand-in would look like the obvious saving and is a trap:
    // the shading pass reads this with Load(), which returns zero outside the
    // texture rather than clamping, so every pixel but one would come back
    // fully occluded.
    if (!m_aoSRV) return m_whiteSRV;
    return m_set.blur ? m_blurSRV : m_aoSRV;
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
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, &c, sizeof(c));
        m_ctx->Unmap(m_cb, 0);
    }
}

void SSAO::pass(ID3D11RenderTargetView* rtv, int w, int h, const GpuProgram& prog) {
    m_ctx->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT vp = {};
    vp.Width = (float)w; vp.Height = (float)h; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->VSSetShader(prog.vs, nullptr, 0);
    m_ctx->PSSetShader(prog.ps, nullptr, 0);
    m_ctx->Draw(3, 0);

    ID3D11RenderTargetView* noRTV[1] = { nullptr };
    m_ctx->OMSetRenderTargets(1, noRTV, nullptr);
}

void SSAO::compute() {
    if (!m_progAO.ps) return;

    // The prepass target is still bound for output here, exactly as in PostFX:
    // release it before anything binds it for reading, or D3D11 silently drops
    // the shader resource binding and every pass below samples black.
    ID3D11RenderTargetView* noRTV[1] = { nullptr };
    m_ctx->OMSetRenderTargets(1, noRTV, nullptr);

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
    // Not slot 6: that one is the sea's, and leaving these constants in it told
    // every shader of the scene pass that the camera was partly under water.
    m_ctx->PSSetConstantBuffers(10, 1, &m_cb);
    setConstants();

    // ---- 1. flatten the multisampled prepass ----
    // Always, even with AO switched off: the geometry buffer is not only the
    // AO pass's input any more, the weather particles read it to fade out
    // where they meet solid geometry.
    if (m_samples > 1) {
        m_ctx->PSSetShaderResources(3, 1, &m_gbufSRV);
        pass(m_flatRTV, m_width, m_height, m_progResolve);
        m_ctx->PSSetShaderResources(3, 1, &m_velSRV);
        pass(m_velFlatRTV, m_width, m_height, m_progResolveVel);
        m_ctx->PSSetShaderResources(3, 1, &none);
    }
    ID3D11ShaderResourceView* geo = geometrySRV();

    if (!m_set.enabled) {
        const float unoccluded[4] = { 1.0f, 1.0f, 0.0f, 1.0f };
        m_ctx->ClearRenderTargetView(m_aoRTV, unoccluded);
        m_ctx->ClearRenderTargetView(m_blurRTV, unoccluded);
        return;
    }

    // ---- 2. AO and contact shadows ----
    m_ctx->PSSetShaderResources(2, 1, &geo);
    pass(m_aoRTV, m_width, m_height, m_progAO);

    // ---- 3. depth aware blur ----
    if (m_set.blur) {
        m_ctx->PSSetShaderResources(4, 1, &m_aoSRV);
        pass(m_blurRTV, m_width, m_height, m_progBlur);
        m_ctx->PSSetShaderResources(4, 1, &none);
    }
    m_ctx->PSSetShaderResources(2, 1, &none);
}

} // namespace pm
