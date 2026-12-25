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
    bool init(gpu::Device* dev, gpu::Device* ctx,
              const std::wstring& shaderDir, int width, int height, int samples);
    void shutdown();
    bool reloadShaders();
    bool resize(int width, int height);

    // Target for the prepass geometry, multisampled to match the depth buffer.
    gpu::View* prepassRTV() const { return m_gbufTex ? m_gbufTex->target() : nullptr; }

    // Resolve, then AO, then blur. Leaves nothing bound.
    // `needed` false: only the resolve, somebody better does the rest.
    void compute(bool needed = true);

    // r = ambient occlusion, g = contact shadow. Never null once init succeeded.
    gpu::View* aoSRV() const;

    // rgb = world normal, a = view space depth, single sampled. Valid after
    // compute(), whether or not AO itself is enabled. The weather particles
    // read it to fade out where they meet solid geometry.
    gpu::View* geometrySRV() const;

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
};

} // namespace pm
