// =============================================================================
//  SSAO.h - depth prepass, ambient occlusion and contact shadows.
//
//  Owns the geometry buffer the screen space passes read: world normal in rgb,
//  view space depth in a. Linear depth rather than the hardware depth buffer,
//  so reconstructing a world position is one texture read and a multiply.
//
//  Frame order:
//      Renderer::beginDepthPrepass()   bind this target + the real depth buffer
//      ... draw everything, depth only ...
//      Renderer::endDepthPrepass()     resolve, AO, blur
//      Renderer::beginScenePass()      shading, with the depth buffer already
//                                      filled so opaque geometry gets early-Z
// =============================================================================
#pragma once
#include "ShaderUtil.h"
#include <string>

namespace pm {

struct AOSettings {
    bool  enabled = true;
    float radius     = 0.55f;   // metres; the scale of detail it can see
    float intensity  = 2.0f;
    float contactLen = 0.30f;   // metres the contact shadow ray travels
    bool  contact    = true;
    bool  blur       = true;
};

class SSAO {
public:
#if PM_VULKAN
    bool init(gpu::Device* dev, gpu::Device* ctx,
              const std::wstring& shaderDir, int width, int height, int samples);
#else
    bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx,
              const std::wstring& shaderDir, int width, int height, int samples);
#endif
    void shutdown();
    bool reloadShaders();
    bool resize(int width, int height);

    // Target for the prepass geometry, multisampled to match the depth buffer.
#if PM_VULKAN
    gpu::View* prepassRTV() const { return m_gbufTex ? m_gbufTex->target() : nullptr; }
#else
    ID3D11RenderTargetView* prepassRTV() const { return m_gbufRTV; }
#endif

    // Resolve, then AO, then blur. Leaves nothing bound.
    void compute();

    // r = ambient occlusion, g = contact shadow. Never null once init succeeded.
#if PM_VULKAN
    gpu::View* aoSRV() const;
#else
    ID3D11ShaderResourceView* aoSRV() const;
#endif

    // rgb = world normal, a = view space depth, single sampled. Valid after
    // compute(), whether or not AO itself is enabled. The weather particles
    // read it to fade out where they meet solid geometry.
#if PM_VULKAN
    gpu::View* geometrySRV() const;
#else
    ID3D11ShaderResourceView* geometrySRV() const;
#endif

    AOSettings&       settings()       { return m_set; }
    const AOSettings& settings() const { return m_set; }
    const std::string& lastError() const { return m_err; }

private:
    bool createTargets(int width, int height);
    void releaseTargets();
    void setConstants();

    std::wstring m_shaderDir;
    std::string  m_err;
    AOSettings   m_set;
    int m_width = 0, m_height = 0, m_samples = 1;

#if PM_VULKAN
    void pass(gpu::View* rtv, int w, int h, const GpuProgram& prog);
    gpu::Device*  m_dev = nullptr;
    gpu::Texture* m_gbufTex = nullptr;    // multisampled when samples > 1
    gpu::Texture* m_flatTex = nullptr;    // its single sampled copy, only then
    gpu::Texture* m_aoTex = nullptr;
    gpu::Texture* m_blurTex = nullptr;
    gpu::Texture* m_whiteTex = nullptr;
    GpuProgram m_progResolve, m_progAO, m_progBlur;
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::Sampler*        m_samp = nullptr;
#else
    void pass(ID3D11RenderTargetView* rtv, int w, int h, const GpuProgram& prog);
    ID3D11Device*        m_dev = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;

    // prepass target, plus its single sampled copy when multisampled
    ID3D11Texture2D*          m_gbufTex = nullptr;
    ID3D11RenderTargetView*   m_gbufRTV = nullptr;
    ID3D11ShaderResourceView* m_gbufSRV = nullptr;       // Texture2DMS when samples > 1
    ID3D11Texture2D*          m_flatTex = nullptr;
    ID3D11RenderTargetView*   m_flatRTV = nullptr;
    ID3D11ShaderResourceView* m_flatSRV = nullptr;

    // AO, and the blurred copy the shading pass actually reads
    ID3D11Texture2D*          m_aoTex = nullptr;
    ID3D11RenderTargetView*   m_aoRTV = nullptr;
    ID3D11ShaderResourceView* m_aoSRV = nullptr;
    ID3D11Texture2D*          m_blurTex = nullptr;
    ID3D11RenderTargetView*   m_blurRTV = nullptr;
    ID3D11ShaderResourceView* m_blurSRV = nullptr;

    // Stands in for the AO buffer when AO is switched off, so the shading pass
    // needs no second permutation.
    ID3D11Texture2D*          m_whiteTex = nullptr;
    ID3D11ShaderResourceView* m_whiteSRV = nullptr;

    GpuProgram m_progResolve, m_progAO, m_progBlur;

    ID3D11Buffer*            m_cb = nullptr;
    ID3D11RasterizerState*   m_rs = nullptr;
    ID3D11DepthStencilState* m_dsOff = nullptr;
    ID3D11BlendState*        m_bsOpaque = nullptr;
    ID3D11SamplerState*      m_samp = nullptr;
#endif
};

} // namespace pm
