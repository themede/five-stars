#if !PM_VULKAN   // the Direct3D 11 backend; the Vulkan one is RendererVk.cpp
#include "Renderer.h"
#include "MeshOrient.h"
#include "Png.h"
#include <cstdio>
#include <cstring>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace pm {

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

void GpuMesh::release() { safeRelease(vb); safeRelease(ib); indexCount = 0; vbBytes = ibBytes = 0; }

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
};
struct CBWeatherGPU {
    float wet[4];
    float wind[4];
    float atmos[4];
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
    float waveA[kMaxWaves][4];
    float waveB[kMaxWaves][4];
};

// ---------------------------------------------------------------------------
bool Renderer::findShaderDir() {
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
#ifdef PM_SHADER_DIR
    {
        std::wstring cand = PM_SHADER_DIR;
        if (GetFileAttributesW((cand + L"skinned.hlsl").c_str()) != INVALID_FILE_ATTRIBUTES) {
            m_shaderDir = cand;
            return true;
        }
    }
#endif
    m_lastError = "shaders folder not found next to the executable";
    return false;
}

ID3D11Buffer* Renderer::createConstantBuffer(UINT size) {
    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = (size + 15) & ~15u;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ID3D11Buffer* b = nullptr;
    m_device->CreateBuffer(&bd, nullptr, &b);
    return b;
}

void Renderer::updateConstantBuffer(ID3D11Buffer* cb, const void* data, UINT size) {
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, data, size);
        m_ctx->Unmap(cb, 0);
    }
}

bool Renderer::compileProgram(const wchar_t* file, const char* vsEntry, const char* psEntry,
                              const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount,
                              Program& out) {
    return compileGpuProgram(m_device, m_shaderDir + file, vsEntry, psEntry,
                             layout, layoutCount, out, m_lastError);
}

// ---------------------------------------------------------------------------
bool Renderer::init(HWND hwnd, int width, int height, int maxSamples) {
    m_hwnd = hwnd; m_width = width; m_height = height;

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount       = 2;
    sd.BufferDesc.Width  = width;
    sd.BufferDesc.Height = height;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 0;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage  = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    // The back buffer is single sampled on purpose: MSAA now lives on the HDR
    // target, because resolving after tone mapping would discard the range the
    // whole pipeline exists to keep.
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
    D3D_FEATURE_LEVEL got;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                               levels, 2, D3D11_SDK_VERSION, &sd, &m_swap,
                                               &m_device, &got, &m_ctx);
    if (FAILED(hr)) {
        // retry without the debug layer
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                           levels, 2, D3D11_SDK_VERSION, &sd, &m_swap,
                                           &m_device, &got, &m_ctx);
    }
    if (FAILED(hr)) { m_lastError = "D3D11CreateDeviceAndSwapChain failed"; return false; }

    // stop DXGI from swallowing alt+enter
    {
        IDXGIDevice* dxgiDev = nullptr;
        if (SUCCEEDED(m_device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDev))) {
            IDXGIAdapter* ad = nullptr;
            if (SUCCEEDED(dxgiDev->GetAdapter(&ad))) {
                IDXGIFactory* fac = nullptr;
                if (SUCCEEDED(ad->GetParent(__uuidof(IDXGIFactory), (void**)&fac))) {
                    fac->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
                    fac->Release();
                }
                ad->Release();
            }
            dxgiDev->Release();
        }
    }

    // The HDR back end decides the sample count, and the depth buffer has to
    // match it, so it is set up before any of the render targets.
    if (!findShaderDir()) return false;
    if (!m_postfx.init(m_device, m_ctx, m_shaderDir, width, height, maxSamples)) {
        m_lastError = m_postfx.lastError();
        return false;
    }
    if (!m_ibl.init(m_device, m_ctx, m_shaderDir)) {
        m_lastError = m_ibl.lastError();
        return false;
    }
    if (!m_ssao.init(m_device, m_ctx, m_shaderDir, width, height, m_postfx.sampleCount())) {
        m_lastError = m_ssao.lastError();
        return false;
    }

    if (!createSwapChainResources()) return false;

    // ---- shadow map ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = kShadowSize; td.Height = kShadowSize;
        td.MipLevels = 1; td.ArraySize = kShadowCascades;
        td.Format = DXGI_FORMAT_R32_TYPELESS;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_device->CreateTexture2D(&td, nullptr, &m_shadowTex))) {
            m_lastError = "shadow texture creation failed"; return false;
        }
        for (int i = 0; i < kShadowCascades; ++i) {
            D3D11_DEPTH_STENCIL_VIEW_DESC dvd = {};
            dvd.Format = DXGI_FORMAT_D32_FLOAT;
            dvd.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
            dvd.Texture2DArray.MipSlice = 0;
            dvd.Texture2DArray.FirstArraySlice = (UINT)i;
            dvd.Texture2DArray.ArraySize = 1;
            m_device->CreateDepthStencilView(m_shadowTex, &dvd, &m_shadowDSV[i]);
        }

        D3D11_SHADER_RESOURCE_VIEW_DESC svd = {};
        svd.Format = DXGI_FORMAT_R32_FLOAT;
        svd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        svd.Texture2DArray.MipLevels = 1;
        svd.Texture2DArray.ArraySize = kShadowCascades;
        m_device->CreateShaderResourceView(m_shadowTex, &svd, &m_shadowSRV);
    }

    // ---- spot shadow atlas ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kSpotAtlasSize;
        td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R32_TYPELESS;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(m_device->CreateTexture2D(&td, nullptr, &m_spotTex))) {
            m_lastError = "spot shadow atlas creation failed"; return false;
        }
        D3D11_DEPTH_STENCIL_VIEW_DESC dvd = {};
        dvd.Format = DXGI_FORMAT_D32_FLOAT;
        dvd.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        m_device->CreateDepthStencilView(m_spotTex, &dvd, &m_spotDSV);

        D3D11_SHADER_RESOURCE_VIEW_DESC svd = {};
        svd.Format = DXGI_FORMAT_R32_FLOAT;
        svd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        svd.Texture2D.MipLevels = 1;
        m_device->CreateShaderResourceView(m_spotTex, &svd, &m_spotSRV);
    }

    // ---- point shadow cube array ----
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kPointShadowSize;
        td.MipLevels = 1;
        td.ArraySize = kMaxPointShadows * 6;
        td.Format = DXGI_FORMAT_R32_TYPELESS;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        // Without this the six slices are six unrelated textures and the cube
        // SRV below fails - which is also what makes the hardware filter across
        // the face seams, the one thing an atlas of six tiles cannot do.
        td.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
        if (FAILED(m_device->CreateTexture2D(&td, nullptr, &m_pointTex))) {
            m_lastError = "point shadow cube array creation failed"; return false;
        }
        for (int i = 0; i < kMaxPointShadows * 6; ++i) {
            D3D11_DEPTH_STENCIL_VIEW_DESC dvd = {};
            dvd.Format = DXGI_FORMAT_D32_FLOAT;
            dvd.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
            dvd.Texture2DArray.MipSlice = 0;
            dvd.Texture2DArray.FirstArraySlice = (UINT)i;
            dvd.Texture2DArray.ArraySize = 1;
            m_device->CreateDepthStencilView(m_pointTex, &dvd, &m_pointDSV[i]);
        }
        D3D11_SHADER_RESOURCE_VIEW_DESC svd = {};
        svd.Format = DXGI_FORMAT_R32_FLOAT;
        svd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBEARRAY;
        svd.TextureCubeArray.MipLevels = 1;
        svd.TextureCubeArray.NumCubes = kMaxPointShadows;
        if (FAILED(m_device->CreateShaderResourceView(m_pointTex, &svd, &m_pointSRV))) {
            m_lastError = "point shadow cube SRV creation failed"; return false;
        }
    }

    // ---- states ----
    {
        D3D11_RASTERIZER_DESC rd = {};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_BACK;
        rd.FrontCounterClockwise = FALSE;
        rd.DepthClipEnable = TRUE;
        rd.MultisampleEnable = TRUE;
        rd.AntialiasedLineEnable = TRUE;
        m_device->CreateRasterizerState(&rd, &m_rsSolid);

        rd.CullMode = D3D11_CULL_NONE;
        m_device->CreateRasterizerState(&rd, &m_rsNoCull);

        rd.FillMode = D3D11_FILL_WIREFRAME;
        m_device->CreateRasterizerState(&rd, &m_rsWire);

        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        // Much smaller than it used to be: the normal offset in the shader does
        // most of the work now, and a large depth bias is what detaches a
        // shadow from the foot that casts it.
        rd.DepthBias = 250;
        rd.SlopeScaledDepthBias = 1.6f;
        rd.DepthBiasClamp = 0.01f;
        rd.MultisampleEnable = FALSE;
        rd.AntialiasedLineEnable = FALSE;
        m_device->CreateRasterizerState(&rd, &m_rsShadow);
    }
    {
        D3D11_DEPTH_STENCIL_DESC dd = {};
        dd.DepthEnable = TRUE;
        dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        m_device->CreateDepthStencilState(&dd, &m_dsDefault);

        dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        m_device->CreateDepthStencilState(&dd, &m_dsNoWrite);

        dd.DepthEnable = FALSE;
        m_device->CreateDepthStencilState(&dd, &m_dsNoDepth);
    }
    {
        D3D11_BLEND_DESC bd = {};
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        m_device->CreateBlendState(&bd, &m_bsOpaque);

        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        m_device->CreateBlendState(&bd, &m_bsAlpha);
    }
    {
        D3D11_SAMPLER_DESC sd2 = {};
        sd2.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
        sd2.AddressU = sd2.AddressV = sd2.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
        sd2.BorderColor[0] = sd2.BorderColor[1] = sd2.BorderColor[2] = sd2.BorderColor[3] = 1.0f;
        sd2.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
        sd2.MaxLOD = D3D11_FLOAT32_MAX;
        m_device->CreateSamplerState(&sd2, &m_sampShadow);

        // The blocker search reads raw depths rather than comparing them, so it
        // needs a plain sampler on the same texture.
        D3D11_SAMPLER_DESC sd4 = {};
        sd4.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd4.AddressU = sd4.AddressV = sd4.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd4.MaxLOD = D3D11_FLOAT32_MAX;
        m_device->CreateSamplerState(&sd4, &m_sampShadowPoint);
    }
    {
        // Detail maps tile across a surface many times per metre and are seen at
        // every grazing angle a body offers, which is exactly the case trilinear
        // filtering smears into mush.
        D3D11_SAMPLER_DESC sd3 = {};
        sd3.Filter = D3D11_FILTER_ANISOTROPIC;
        sd3.MaxAnisotropy = 8;
        sd3.AddressU = sd3.AddressV = sd3.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sd3.MaxLOD = D3D11_FLOAT32_MAX;
        m_device->CreateSamplerState(&sd3, &m_sampDetail);
    }

    m_cbFrame   = createConstantBuffer(sizeof(CBFrameGPU));
    m_cbObject  = createConstantBuffer(sizeof(CBObjectGPU));
    m_cbBones   = createConstantBuffer(sizeof(CBBonesGPU));
    m_cbWeather = createConstantBuffer(sizeof(CBWeatherGPU));
    m_cbWater   = createConstantBuffer(sizeof(CBWaterGPU));
    m_cbShadowPass = createConstantBuffer(sizeof(CBShadowPassGPU));
    m_cbLights     = createConstantBuffer(sizeof(CBLightsGPU));
    setWeatherConstants(WeatherConstants());   // fair weather until told otherwise
    setWaterConstants(WaterConstants());       // ... and no sea at all

    if (!m_detail.build(m_device, m_ctx)) {
        m_lastError = "detail map generation failed"; return false;
    }

    if (!reloadShaders()) return false;
    return true;
}

bool Renderer::reloadShaders() {
    static const D3D11_INPUT_ELEMENT_DESC skinLayout[] = {
        { "POSITION",     0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",       0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",        0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT,   0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDWEIGHT",  0, DXGI_FORMAT_R8G8B8A8_UNORM,  0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",     0, DXGI_FORMAT_R8G8B8A8_UNORM,  0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",     1, DXGI_FORMAT_R32G32_FLOAT,    0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TANGENT",      0, DXGI_FORMAT_R8G8B8A8_SNORM,  0, 56, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    static const D3D11_INPUT_ELEMENT_DESC simpleLayout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT,    0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TANGENT",  0, DXGI_FORMAT_R8G8B8A8_SNORM,  0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    static const D3D11_INPUT_ELEMENT_DESC lineLayout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    // Every element is per-instance: one particle per instance, four corners
    // generated from SV_VertexID.
    static const D3D11_INPUT_ELEMENT_DESC particleLayout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 12, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };

    // Post first: if only the HDR chain failed to compile there is no point in
    // rebuilding the scene shaders, and lastError should name the real culprit.
    if (!m_postfx.reloadShaders()) { m_lastError = m_postfx.lastError(); return false; }
    if (!m_ibl.reloadShaders())    { m_lastError = m_ibl.lastError();    return false; }
    if (!m_ssao.reloadShaders())   { m_lastError = m_ssao.lastError();   return false; }

    Program skin, ground, shSkin, shStatic, line, sky, particle, preSkin, preStatic, water;
    if (!compileProgram(L"skinned.hlsl", "VSMain", "PSMain", skinLayout, 8, skin))       return false;
    if (!compileProgram(L"ground.hlsl",  "VSMain", "PSMain", simpleLayout, 5, ground))   return false;
    if (!compileProgram(L"shadow.hlsl",  "VSSkin", "PSMain", skinLayout, 8, shSkin))     return false;
    if (!compileProgram(L"shadow.hlsl",  "VSStatic","PSMain", simpleLayout, 5, shStatic))return false;
    if (!compileProgram(L"line.hlsl",    "VSMain", "PSMain", lineLayout, 2, line))       return false;
    if (!compileProgram(L"sky.hlsl",     "VSMain", "PSMain", nullptr, 0, sky))           return false;
    if (!compileProgram(L"weather.hlsl", "VSMain", "PSMain", particleLayout, 3, particle))return false;
    if (!compileProgram(L"prepass.hlsl", "VSSkin",  "PSMain", skinLayout, 8, preSkin))   return false;
    if (!compileProgram(L"prepass.hlsl", "VSStatic","PSMain", simpleLayout, 5, preStatic))return false;
    if (!compileProgram(L"water.hlsl",   "VSMain", "PSMain", simpleLayout, 5, water))    return false;

    m_progParticle.release();     m_progParticle = particle;
    m_progSkin.release();         m_progSkin = skin;
    m_progGround.release();       m_progGround = ground;
    m_progShadowSkin.release();   m_progShadowSkin = shSkin;
    m_progShadowStatic.release(); m_progShadowStatic = shStatic;
    m_progLine.release();         m_progLine = line;
    m_progSky.release();          m_progSky = sky;
    m_progPrepassSkin.release();   m_progPrepassSkin = preSkin;
    m_progPrepassStatic.release(); m_progPrepassStatic = preStatic;
    m_progWater.release();         m_progWater = water;
    m_lastError.clear();
    return true;
}

bool Renderer::createSwapChainResources() {
    ID3D11Texture2D* back = nullptr;
    if (FAILED(m_swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back))) {
        m_lastError = "swap chain GetBuffer failed"; return false;
    }
    m_device->CreateRenderTargetView(back, nullptr, &m_rtv);

    D3D11_TEXTURE2D_DESC bd;
    back->GetDesc(&bd);
    back->Release();

    // Depth is shared with the HDR colour target, so it takes its sample count
    // from PostFX, not from the (single sampled) back buffer.
    D3D11_TEXTURE2D_DESC dd = {};
    dd.Width = bd.Width; dd.Height = bd.Height;
    dd.MipLevels = 1; dd.ArraySize = 1;
    dd.Format = DXGI_FORMAT_D32_FLOAT;
    dd.SampleDesc.Count = (UINT)m_postfx.sampleCount();
    dd.SampleDesc.Quality = 0;
    dd.Usage = D3D11_USAGE_DEFAULT;
    dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    if (FAILED(m_device->CreateTexture2D(&dd, nullptr, &m_depthTex))) {
        m_lastError = "depth buffer creation failed"; return false;
    }
    m_device->CreateDepthStencilView(m_depthTex, nullptr, &m_dsv);
    return true;
}

void Renderer::releaseSwapChainResources() {
    safeRelease(m_rtv);
    safeRelease(m_dsv);
    safeRelease(m_depthTex);
}

void Renderer::resize(int width, int height) {
    if (!m_swap || width <= 0 || height <= 0) return;
    m_width = width; m_height = height;
    m_ctx->OMSetRenderTargets(0, nullptr, nullptr);
    releaseSwapChainResources();
    m_swap->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    if (!m_postfx.resize(width, height)) m_lastError = m_postfx.lastError();
    if (!m_ssao.resize(width, height))   m_lastError = m_ssao.lastError();
    createSwapChainResources();
}

void Renderer::shutdown() {
    m_progSkin.release(); m_progGround.release(); m_progShadowSkin.release();
    m_progShadowStatic.release(); m_progLine.release(); m_progSky.release();
    m_progPrepassSkin.release(); m_progPrepassStatic.release();
    m_progParticle.release(); m_progWater.release();
    safeRelease(m_cbFrame); safeRelease(m_cbObject); safeRelease(m_cbBones); safeRelease(m_lineVB);
    safeRelease(m_cbWeather); safeRelease(m_cbWater);
    safeRelease(m_cbShadowPass); safeRelease(m_cbLights);
    safeRelease(m_particleVB); m_particleVBCapacity = 0;
    safeRelease(m_rsSolid); safeRelease(m_rsWire); safeRelease(m_rsShadow); safeRelease(m_rsNoCull);
    safeRelease(m_dsDefault); safeRelease(m_dsNoDepth); safeRelease(m_dsNoWrite);
    safeRelease(m_bsOpaque); safeRelease(m_bsAlpha); safeRelease(m_sampShadow);
    safeRelease(m_sampDetail);
    m_detail.shutdown();
    safeRelease(m_irisSRV);
    safeRelease(m_irisTex);
    safeRelease(m_shadowSRV);
    for (int i = 0; i < kShadowCascades; ++i) safeRelease(m_shadowDSV[i]);
    safeRelease(m_shadowTex);
    safeRelease(m_spotSRV); safeRelease(m_spotDSV); safeRelease(m_spotTex);
    safeRelease(m_pointSRV);
    for (int i = 0; i < kMaxPointShadows * 6; ++i) safeRelease(m_pointDSV[i]);
    safeRelease(m_pointTex);
    safeRelease(m_sampShadowPoint);
    m_ssao.shutdown();
    m_ibl.shutdown();
    m_postfx.shutdown();
    releaseSwapChainResources();
    safeRelease(m_swap);
    if (m_ctx) { m_ctx->ClearState(); m_ctx->Flush(); }
    safeRelease(m_ctx);
    safeRelease(m_device);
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
    out[3] = (float)maps;
}

bool Renderer::loadIris(const std::string& pngPath, std::string& error) {
    safeRelease(m_irisSRV);
    safeRelease(m_irisTex);
    error.clear();
    PngImage img;
    if (!loadPng(pngPath, img, error)) return false;
    if (img.empty() || img.width < 2 || img.height < 2) {
        error = "iris: " + pngPath + " decoded empty";
        return false;
    }
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)img.width;
    td.Height = (UINT)img.height;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = {};
    sd.pSysMem = img.rgba.data();
    sd.SysMemPitch = (UINT)img.width * 4;
    if (FAILED(m_device->CreateTexture2D(&td, &sd, &m_irisTex)) ||
        FAILED(m_device->CreateShaderResourceView(m_irisTex, nullptr, &m_irisSRV))) {
        error = "iris: GPU upload failed";
        safeRelease(m_irisSRV);
        safeRelease(m_irisTex);
        return false;
    }
    return true;
}

void Renderer::bindSurface() {
    ID3D11ShaderResourceView* srv[3] = { nullptr, nullptr, nullptr };
    if (m_surface && m_surface->valid()) {
        srv[0] = m_surface->albedo();
        srv[1] = m_surface->normal();
        srv[2] = m_surface->orm();
    }
    m_ctx->PSSetShaderResources(10, 3, srv);

    ID3D11ShaderResourceView* arr[3] = { nullptr, nullptr, nullptr };
    if (m_surfaceArray && m_surfaceArray->any()) {
        arr[0] = m_surfaceArray->albedo();
        arr[1] = m_surfaceArray->normal();
        arr[2] = m_surfaceArray->orm();
    }
    m_ctx->PSSetShaderResources(13, 3, arr);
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
    updateConstantBuffer(m_cbFrame, &c, sizeof(c));
    m_ctx->VSSetConstantBuffers(0, 1, &m_cbFrame);
    m_ctx->PSSetConstantBuffers(0, 1, &m_cbFrame);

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
}

void Renderer::setWeatherConstants(const WeatherConstants& wc) {
    if (!m_cbWeather) return;
    CBWeatherGPU c;
    memcpy(c.wet, wc.wet, sizeof(c.wet));
    memcpy(c.wind, wc.wind, sizeof(c.wind));
    memcpy(c.atmos, wc.atmos, sizeof(c.atmos));
    updateConstantBuffer(m_cbWeather, &c, sizeof(c));
    m_ctx->VSSetConstantBuffers(3, 1, &m_cbWeather);
    m_ctx->PSSetConstantBuffers(3, 1, &m_cbWeather);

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
    memcpy(c.waveA,   wc.waveA,   sizeof(c.waveA));
    memcpy(c.waveB,   wc.waveB,   sizeof(c.waveB));
    updateConstantBuffer(m_cbWater, &c, sizeof(c));
    // Both stages: the surface displaces vertices with it, and every pixel
    // shader in the engine uses it for the underwater fog and the caustics.
    m_ctx->VSSetConstantBuffers(6, 1, &m_cbWater);
    m_ctx->PSSetConstantBuffers(6, 1, &m_cbWater);
}

void Renderer::fitShadowCascades(const CascadeView& v) {
    m_cascades.fit(v, kShadowSize);
}

void Renderer::beginShadowPass(int cascade) {
    cascade = (cascade < 0) ? 0 : (cascade >= kShadowCascades ? kShadowCascades - 1 : cascade);

    ID3D11ShaderResourceView* nullSRV[1] = { nullptr };
    m_ctx->PSSetShaderResources(0, 1, nullSRV);

    // First point in the frame where both the frame and the weather constants
    // are uploaded, which is exactly what the capture pass needs to call
    // skyColour(). It is a no-op on the frames where the sky has not moved.
    if (cascade == 0) m_ibl.update(m_skyState);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_cascades.viewProj(cascade);
    updateConstantBuffer(m_cbShadowPass, &sp, sizeof(sp));
    m_ctx->VSSetConstantBuffers(7, 1, &m_cbShadowPass);

    m_ctx->OMSetRenderTargets(0, nullptr, m_shadowDSV[cascade]);
    m_ctx->ClearDepthStencilView(m_shadowDSV[cascade], D3D11_CLEAR_DEPTH, 1.0f, 0);

    D3D11_VIEWPORT vp = {};
    vp.Width = (float)kShadowSize; vp.Height = (float)kShadowSize; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->RSSetState(m_rsShadow);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
}

void Renderer::beginDepthPrepass() {
    ID3D11ShaderResourceView* none[6] = {};
    m_ctx->PSSetShaderResources(0, 6, none);

    ID3D11RenderTargetView* rtv = m_ssao.prepassRTV();
    m_ctx->OMSetRenderTargets(1, &rtv, m_dsv);
    // Depth of zero means sky to every screen space pass downstream, so the
    // clear colour is not arbitrary.
    float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    m_ctx->ClearRenderTargetView(rtv, clear);
    m_ctx->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);

    D3D11_VIEWPORT vp = {};
    vp.Width = (float)m_width; vp.Height = (float)m_height; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsSolid);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);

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

    ID3D11ShaderResourceView* none[8] = {};
    m_ctx->PSSetShaderResources(0, 8, none);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_spotViewProj[slot];
    updateConstantBuffer(m_cbShadowPass, &sp, sizeof(sp));
    m_ctx->VSSetConstantBuffers(7, 1, &m_cbShadowPass);

    m_ctx->OMSetRenderTargets(0, nullptr, m_spotDSV);
    // The whole atlas is cleared once, on the first tile; clearing per tile
    // would wipe the lamps already rendered beside it.
    if (slot == 0) m_ctx->ClearDepthStencilView(m_spotDSV, D3D11_CLEAR_DEPTH, 1.0f, 0);

    const int perRow = kSpotAtlasSize / kSpotTile;
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = (float)((slot % perRow) * kSpotTile);
    vp.TopLeftY = (float)((slot / perRow) * kSpotTile);
    vp.Width = (float)kSpotTile; vp.Height = (float)kSpotTile;
    vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->RSSetState(m_rsShadow);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
}

// The six faces of a D3D cube map, in the order the API numbers them:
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

    ID3D11ShaderResourceView* none[10] = {};
    m_ctx->PSSetShaderResources(0, 10, none);

    CBShadowPassGPU sp = {};
    sp.viewProj = m_pointViewProj[slot * 6 + face];
    updateConstantBuffer(m_cbShadowPass, &sp, sizeof(sp));
    m_ctx->VSSetConstantBuffers(7, 1, &m_cbShadowPass);

    ID3D11DepthStencilView* dsv = m_pointDSV[slot * 6 + face];
    m_ctx->OMSetRenderTargets(0, nullptr, dsv);
    // Each face is its own slice, so unlike the spot atlas every one of them
    // does get cleared.
    m_ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);

    D3D11_VIEWPORT vp = {};
    vp.Width = (float)kPointShadowSize; vp.Height = (float)kPointShadowSize;
    vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->RSSetState(m_rsShadow);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
}

void Renderer::beginScenePass() {
    // Linear radiance from here on: nothing in the scene shaders tone maps or
    // clamps, they just write light into a float target.
    ID3D11RenderTargetView* hdr = m_postfx.sceneRTV();
    m_ctx->OMSetRenderTargets(1, &hdr, m_dsv);
    float clear[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    m_ctx->ClearRenderTargetView(hdr, clear);
    // The prepass already laid down exact depths; clearing here would throw
    // away the early-Z it just paid for.
    if (!m_prepassDone) m_ctx->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
    m_prepassDone = false;

    D3D11_VIEWPORT vp = {};
    vp.Width = (float)m_width; vp.Height = (float)m_height; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsSolid);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);

    m_ctx->PSSetShaderResources(0, 1, &m_shadowSRV);
    m_ctx->PSSetSamplers(0, 1, &m_sampShadow);
    m_ctx->PSSetSamplers(3, 1, &m_sampShadowPoint);

    // Ambient is no longer a constant colour: it is the captured sky. The old
    // ambient scalar survives as an intensity, so the weather engine still has
    // a handle on how much the sky contributes.
    m_ibl.bindForShading(m_skyState.lightDir[3]);

    ID3D11ShaderResourceView* detail = m_detail.srv();
    m_ctx->PSSetShaderResources(4, 1, &detail);
    ID3D11ShaderResourceView* sssLut = m_detail.sssSrv();
    m_ctx->PSSetShaderResources(8, 1, &sssLut);
    m_ctx->PSSetSamplers(2, 1, &m_sampDetail);

    m_postfx.setGeometry(m_ssao.geometrySRV());

    ID3D11ShaderResourceView* ao = m_ssao.aoSRV();
    m_ctx->PSSetShaderResources(5, 1, &ao);
    m_ctx->PSSetShaderResources(7, 1, &m_spotSRV);
    m_ctx->PSSetShaderResources(9, 1, &m_pointSRV);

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
        updateConstantBuffer(m_cbLights, &lc, sizeof(lc));
        m_ctx->PSSetConstantBuffers(8, 1, &m_cbLights);
    }
}

void Renderer::drawSky() {
    m_ctx->OMSetDepthStencilState(m_dsNoDepth, 0);
    m_ctx->RSSetState(m_rsNoCull);
    m_ctx->IASetInputLayout(nullptr);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11Buffer* nullVB[1] = { nullptr };
    UINT z0 = 0, z1 = 0;
    m_ctx->IASetVertexBuffers(0, 1, nullVB, &z0, &z1);
    m_ctx->VSSetShader(m_progSky.vs, nullptr, 0);
    m_ctx->PSSetShader(m_progSky.ps, nullptr, 0);
    m_ctx->Draw(3, 0);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsSolid);
}

void Renderer::present(bool vsync, float dt) {
    m_postfx.render(m_rtv, m_width, m_height, dt);
    if (m_overlayFn) {
        m_ctx->OMSetRenderTargets(1, &m_rtv, nullptr);
        m_overlayFn(m_overlayUser, m_width, m_height);
    }
    m_swap->Present(vsync ? 1 : 0, 0);
}

// ---------------------------------------------------------------------------
static ID3D11Buffer* makeVB(ID3D11Device* dev, const void* data, UINT bytes) {
    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = bytes;
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sr = {};
    sr.pSysMem = data;
    ID3D11Buffer* b = nullptr;
    dev->CreateBuffer(&bd, &sr, &b);
    return b;
}
static ID3D11Buffer* makeIB(ID3D11Device* dev, const void* data, UINT bytes) {
    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = bytes;
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sr = {};
    sr.pSysMem = data;
    ID3D11Buffer* b = nullptr;
    dev->CreateBuffer(&bd, &sr, &b);
    return b;
}

// Every mesh is turned to the one winding rule on its way to the GPU
// (MeshOrient.h): whatever a generator did, a triangle's front is the side its
// normals face.
GpuMesh Renderer::createSkinMesh(const std::vector<SkinVertex>& v, const std::vector<uint32_t>& idx) {
    GpuMesh m;
    if (v.empty() || idx.empty()) return m;
    std::vector<uint32_t> i = idx;
    m_orient.add(orientToNormals(v.data(), v.size(), i.data(), i.size()));
    m.vb = makeVB(m_device, v.data(), (UINT)(v.size() * sizeof(SkinVertex)));
    m.ib = makeIB(m_device, i.data(), (UINT)(i.size() * sizeof(uint32_t)));
    m.indexCount = (uint32_t)i.size();
    m.stride = sizeof(SkinVertex);
    return m;
}

GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& idx) {
    GpuMesh m;
    if (v.empty() || idx.empty()) return m;
    std::vector<uint32_t> i = idx;
    m_orient.add(orientToNormals(v.data(), v.size(), i.data(), i.size()));
    m.vb = makeVB(m_device, v.data(), (UINT)(v.size() * sizeof(SimpleVertex)));
    m.ib = makeIB(m_device, i.data(), (UINT)(i.size() * sizeof(uint32_t)));
    m.indexCount = (uint32_t)i.size();
    m.stride = sizeof(SimpleVertex);
    return m;
}

void Renderer::updateDynamicMesh(GpuMesh& m, const std::vector<SimpleVertex>& v,
                                 const std::vector<uint32_t>& idx) {
    if (v.empty() || idx.empty()) { m.indexCount = 0; return; }
    std::vector<uint32_t> i = idx;
    orientToNormals(v.data(), v.size(), i.data(), i.size());
    const UINT vb = (UINT)(v.size() * sizeof(SimpleVertex));
    const UINT ib = (UINT)(i.size() * sizeof(uint32_t));
    if (!m.vb || !m.ib || vb > m.vbBytes || ib > m.ibBytes) {
        m.release();
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = vb + vb / 2;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(m_device->CreateBuffer(&bd, nullptr, &m.vb))) { m.release(); return; }
        m.vbBytes = bd.ByteWidth;
        bd.ByteWidth = ib + ib / 2;
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        if (FAILED(m_device->CreateBuffer(&bd, nullptr, &m.ib))) { m.release(); return; }
        m.ibBytes = bd.ByteWidth;
        m.stride = sizeof(SimpleVertex);
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, v.data(), vb);
        m_ctx->Unmap(m.vb, 0);
    }
    if (SUCCEEDED(m_ctx->Map(m.ib, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, i.data(), ib);
        m_ctx->Unmap(m.ib, 0);
    }
    m.indexCount = (uint32_t)i.size();
}

void Renderer::setBones(const Mat4* bones, int count) {
    CBBonesGPU c;
    int n = count < kMaxBones ? count : kMaxBones;
    for (int i = 0; i < n; ++i) c.bones[i] = bones[i];
    for (int i = n; i < kMaxBones; ++i) c.bones[i] = Mat4::identity();
    updateConstantBuffer(m_cbBones, &c, sizeof(c));
    m_ctx->VSSetConstantBuffers(2, 1, &m_cbBones);
}

void Renderer::drawSkinned(const GpuMesh& mesh, const Vec3& tint, bool shadowPass) {
    if (!mesh.vb) return;
    CBObjectGPU o;
    o.world = Mat4::identity();
    o.tint[0] = tint.x; o.tint[1] = tint.y; o.tint[2] = tint.z;
    // 2 marks that gIris is bound. The skinned shader falls back to the
    // formula when this stays 1.
    o.tint[3] = m_irisSRV ? 2.0f : 1.0f;
    o.material[0] = m_material.roughness; o.material[1] = m_material.metallic;
    o.material[2] = m_material.ao;        o.material[3] = m_material.reflectance;
    o.detail[0] = (float)(int)m_material.detail;
    o.detail[1] = detailTilesPerMetre(m_material.detail);
    o.detail[2] = m_material.detailStrength;
    o.detail[3] = m_material.emissive;
    fillSurfaceConstants(o.surface);
    fillSliceConstants(o.slice);
    updateConstantBuffer(m_cbObject, &o, sizeof(o));
    bindSurface();
    ID3D11ShaderResourceView* iris = m_irisSRV;
    m_ctx->PSSetShaderResources(16, 1, &iris);
    m_ctx->VSSetConstantBuffers(1, 1, &m_cbObject);
    m_ctx->PSSetConstantBuffers(1, 1, &m_cbObject);

    const Program& p = m_prepassActive ? m_progPrepassSkin
                                      : (shadowPass ? m_progShadowSkin : m_progSkin);
    UINT stride = mesh.stride, offset = 0;
    m_ctx->IASetInputLayout(p.il);
    m_ctx->IASetVertexBuffers(0, 1, &mesh.vb, &stride, &offset);
    m_ctx->IASetIndexBuffer(mesh.ib, DXGI_FORMAT_R32_UINT, 0);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->VSSetShader(p.vs, nullptr, 0);
    m_ctx->PSSetShader(p.ps, nullptr, 0);
    m_ctx->DrawIndexed(mesh.indexCount, 0, 0);
}

void Renderer::drawStatic(const GpuMesh& mesh, const Mat4& world, const Vec3& tint, bool shadowPass,
                          float gridAmount) {
    if (!mesh.vb) return;
    CBObjectGPU o;
    o.world = world;
    o.tint[0] = tint.x; o.tint[1] = tint.y; o.tint[2] = tint.z; o.tint[3] = gridAmount;
    o.material[0] = m_material.roughness; o.material[1] = m_material.metallic;
    o.material[2] = m_material.ao;        o.material[3] = m_material.reflectance;
    o.detail[0] = (float)(int)m_material.detail;
    o.detail[1] = detailTilesPerMetre(m_material.detail);
    o.detail[2] = m_material.detailStrength;
    o.detail[3] = m_material.emissive;
    fillSurfaceConstants(o.surface);
    fillSliceConstants(o.slice);
    updateConstantBuffer(m_cbObject, &o, sizeof(o));
    bindSurface();
    m_ctx->VSSetConstantBuffers(1, 1, &m_cbObject);
    m_ctx->PSSetConstantBuffers(1, 1, &m_cbObject);

    const Program& p = m_prepassActive ? m_progPrepassStatic
                                      : (shadowPass ? m_progShadowStatic : m_progGround);
    UINT stride = mesh.stride, offset = 0;
    m_ctx->IASetInputLayout(p.il);
    m_ctx->IASetVertexBuffers(0, 1, &mesh.vb, &stride, &offset);
    m_ctx->IASetIndexBuffer(mesh.ib, DXGI_FORMAT_R32_UINT, 0);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->VSSetShader(p.vs, nullptr, 0);
    m_ctx->PSSetShader(p.ps, nullptr, 0);
    m_ctx->DrawIndexed(mesh.indexCount, 0, 0);
}

void Renderer::drawGround(const GpuMesh& mesh) {
    drawStatic(mesh, Mat4::identity(), Vec3(1, 1, 1), false, 1.0f);
}

// ---------------------------------------------------------------- water -----
void Renderer::drawWater(const GpuMesh& mesh, const Vec3& camPos, float gridStep) {
    if (!mesh.vb || !m_progWater.vs) return;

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
    fillSliceConstants(o.slice);
    updateConstantBuffer(m_cbObject, &o, sizeof(o));
    m_ctx->VSSetConstantBuffers(1, 1, &m_cbObject);
    m_ctx->PSSetConstantBuffers(1, 1, &m_cbObject);

    // How much water the light came through is the difference between the sea
    // bed's depth and the surface's, so the pass reads the prepass it is not
    // part of. Loaded, never filtered: it must not blur across a silhouette.
    ID3D11ShaderResourceView* geo = m_ssao.geometrySRV();
    m_ctx->PSSetShaderResources(6, 1, &geo);

    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsAlpha, bf, 0xFFFFFFFF);
    // No culling: the surface is looked at from underneath as often as from
    // above, and there is only ever one layer of it in front of the eye.
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsNoCull);

    UINT stride = mesh.stride, offset = 0;
    m_ctx->IASetInputLayout(m_progWater.il);
    m_ctx->IASetVertexBuffers(0, 1, &mesh.vb, &stride, &offset);
    m_ctx->IASetIndexBuffer(mesh.ib, DXGI_FORMAT_R32_UINT, 0);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->VSSetShader(m_progWater.vs, nullptr, 0);
    m_ctx->PSSetShader(m_progWater.ps, nullptr, 0);
    m_ctx->DrawIndexed(mesh.indexCount, 0, 0);

    ID3D11ShaderResourceView* none = nullptr;
    m_ctx->PSSetShaderResources(6, 1, &none);
    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsSolid);
}

// ------------------------------------------------------------ particles -----
void Renderer::drawParticles(const std::vector<ParticleVertex>& particles) {
    if (particles.empty() || !m_progParticle.vs) return;

    UINT needed = (UINT)particles.size();
    if (needed > m_particleVBCapacity) {
        safeRelease(m_particleVB);
        m_particleVBCapacity = needed + 2048;
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = m_particleVBCapacity * sizeof(ParticleVertex);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(m_device->CreateBuffer(&bd, nullptr, &m_particleVB))) {
            m_particleVBCapacity = 0;
            return;
        }
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_particleVB, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, particles.data(), particles.size() * sizeof(ParticleVertex));
        m_ctx->Unmap(m_particleVB, 0);
    }

    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsAlpha, bf, 0xFFFFFFFF);
    m_ctx->OMSetDepthStencilState(m_dsNoWrite, 0);   // sorted-free: no depth write
    m_ctx->RSSetState(m_rsNoCull);

    // The prepass geometry, for the soft intersection with solid surfaces.
    ID3D11ShaderResourceView* geo = m_ssao.geometrySRV();
    m_ctx->PSSetShaderResources(6, 1, &geo);

    // Particles are lit per particle, in the vertex shader - a raindrop covers
    // a handful of pixels, so shading it per pixel would be pure waste. That
    // means the shadow map has to be readable from the vertex stage, where
    // nothing else in the engine needs it.
    m_ctx->VSSetShaderResources(0, 1, &m_shadowSRV);
    m_ctx->VSSetSamplers(0, 1, &m_sampShadow);
    m_ctx->VSSetSamplers(3, 1, &m_sampShadowPoint);

    UINT stride = sizeof(ParticleVertex), offset = 0;
    m_ctx->IASetInputLayout(m_progParticle.il);
    m_ctx->IASetVertexBuffers(0, 1, &m_particleVB, &stride, &offset);
    m_ctx->IASetIndexBuffer(nullptr, DXGI_FORMAT_R32_UINT, 0);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    m_ctx->VSSetShader(m_progParticle.vs, nullptr, 0);
    m_ctx->PSSetShader(m_progParticle.ps, nullptr, 0);
    m_ctx->DrawInstanced(4, needed, 0, 0);

    // Let go of the prepass target: next frame it is a render target again, and
    // a stale read binding would make D3D quietly drop it.
    ID3D11ShaderResourceView* none = nullptr;
    m_ctx->PSSetShaderResources(6, 1, &none);
    m_ctx->VSSetShaderResources(0, 1, &none);

    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsSolid);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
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

// ---------------------------------------------------------- screenshot -----
// A staging copy of the back buffer, written out as the simplest file format
// that needs no library: a 24 bit BMP, bottom up, rows padded to four bytes.
bool Renderer::saveScreenshot(const wchar_t* path) {
    if (!m_swap || !m_device || !m_ctx) return false;

    ID3D11Texture2D* back = nullptr;
    if (FAILED(m_swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back)) || !back)
        return false;

    D3D11_TEXTURE2D_DESC desc = {};
    back->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;

    ID3D11Texture2D* staging = nullptr;
    bool ok = false;
    if (SUCCEEDED(m_device->CreateTexture2D(&desc, nullptr, &staging)) && staging) {
        m_ctx->CopyResource(staging, back);
        D3D11_MAPPED_SUBRESOURCE map = {};
        if (SUCCEEDED(m_ctx->Map(staging, 0, D3D11_MAP_READ, 0, &map))) {
            const int w = (int)desc.Width, h = (int)desc.Height;
            const int rowBytes = w * 3;
            const int pad = (4 - (rowBytes & 3)) & 3;
            const int stride = rowBytes + pad;
            const uint32_t imageBytes = (uint32_t)(stride * h);

            FILE* f = nullptr;
            if (_wfopen_s(&f, path, L"wb") == 0 && f) {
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

                // The swap chain is RGBA; a BMP row is BGR, and its first row is
                // the BOTTOM of the image.
                std::vector<uint8_t> row((size_t)stride, 0);
                const bool bgra = (desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM ||
                                   desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB);
                for (int y = h - 1; y >= 0; --y) {
                    const uint8_t* src = (const uint8_t*)map.pData + (size_t)y * map.RowPitch;
                    for (int x = 0; x < w; ++x) {
                        const uint8_t r = src[x * 4 + (bgra ? 2 : 0)];
                        const uint8_t g = src[x * 4 + 1];
                        const uint8_t b = src[x * 4 + (bgra ? 0 : 2)];
                        row[(size_t)x * 3 + 0] = b;
                        row[(size_t)x * 3 + 1] = g;
                        row[(size_t)x * 3 + 2] = r;
                    }
                    std::fwrite(row.data(), 1, (size_t)stride, f);
                }
                std::fclose(f);
                ok = true;
            }
            m_ctx->Unmap(staging, 0);
        }
        staging->Release();
    }
    back->Release();
    return ok;
}

void Renderer::lineFlush(bool depthTest) {
    if (m_lines.empty()) return;
    UINT needed = (UINT)m_lines.size();
    if (needed > m_lineVBCapacity) {
        safeRelease(m_lineVB);
        m_lineVBCapacity = needed + 4096;
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = m_lineVBCapacity * sizeof(LineVertex);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_device->CreateBuffer(&bd, nullptr, &m_lineVB);
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(m_ctx->Map(m_lineVB, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        memcpy(ms.pData, m_lines.data(), m_lines.size() * sizeof(LineVertex));
        m_ctx->Unmap(m_lineVB, 0);
    }

    float bf[4] = { 0, 0, 0, 0 };
    m_ctx->OMSetBlendState(m_bsAlpha, bf, 0xFFFFFFFF);
    m_ctx->OMSetDepthStencilState(depthTest ? m_dsNoWrite : m_dsNoDepth, 0);
    m_ctx->RSSetState(m_rsNoCull);

    UINT stride = sizeof(LineVertex), offset = 0;
    m_ctx->IASetInputLayout(m_progLine.il);
    m_ctx->IASetVertexBuffers(0, 1, &m_lineVB, &stride, &offset);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    m_ctx->VSSetShader(m_progLine.vs, nullptr, 0);
    m_ctx->PSSetShader(m_progLine.ps, nullptr, 0);
    m_ctx->Draw((UINT)m_lines.size(), 0);

    m_ctx->OMSetBlendState(m_bsOpaque, bf, 0xFFFFFFFF);
    m_ctx->OMSetDepthStencilState(m_dsDefault, 0);
    m_ctx->RSSetState(m_wireframe ? m_rsWire : m_rsSolid);
    m_lines.clear();
}

} // namespace pm

#endif // !PM_VULKAN
