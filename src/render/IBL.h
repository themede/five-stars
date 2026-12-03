// =============================================================================
//  IBL.h - image based lighting, captured from the engine's own sky.
//
//  Classic IBL starts from an HDRI photograph. This engine has no asset files
//  and does not need one: the sky is an analytic function, so the environment
//  is rendered from skyColour() straight into a cubemap. The payoff is that
//  lighting can never drift out of sync with the background - when the weather
//  engine turns the sky storm grey, the ambient on the character goes grey in
//  the same frame, with no second set of numbers to keep in step.
//
//  Produces three things the shaders consume:
//    t1  irradiance cube    - cosine convolved, already divided by PI
//    t2  prefiltered cube   - GGX, roughness increasing with the mip
//    t3  BRDF LUT           - split sum DFG term, scene independent, built once
// =============================================================================
#pragma once
#include "ShaderUtil.h"
#include <string>

namespace pm {

// Everything skyColour() reads. When none of it moves, the captured
// environment is still valid and the rebuild is skipped.
struct SkyState {
    float lightDir[4]   = { 0, 1, 0, 0 };
    float lightColor[4] = { 1, 1, 1, 1 };
    float sky[4]        = { 0, 0, 0, 0 };
    float wet[4]        = { 0, 0, 0, 0 };
    float atmos[4]      = { 0, 0, 0, 0 };
};

class IBL {
public:
#if PM_VULKAN
    bool init(gpu::Device* dev, gpu::Device* ctx, const std::wstring& shaderDir);
#else
    bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx, const std::wstring& shaderDir);
#endif
    void shutdown();
    bool reloadShaders();

    // Rebuilds the environment if the sky moved. Must run with the frame and
    // weather constant buffers already bound, since the capture pass calls
    // skyColour(). Returns true when a rebuild actually happened.
    bool update(const SkyState& sky, bool force = false);

    // Binds t1/t2/t3, the sampler and the IBL constants for the scene pass.
    void bindForShading(float intensity);

    int  specMips() const { return m_specMips; }
    int  rebuildCount() const { return m_rebuilds; }
    const std::string& lastError() const { return m_err; }

private:
    static const int kSkySize  = 128;
    static const int kSpecSize = 128;
    static const int kSpecMips = 6;
    static const int kIrrSize  = 16;
    static const int kLutSize  = 128;

    bool createResources();
    void setGenConstants(int face, float roughness, float sourceMip, float sourceSize);
    void buildBrdfLut();
#if PM_VULKAN
    void pass(gpu::View* rtv, int w, int h, const GpuProgram& prog);

    gpu::Device* m_dev = nullptr;
    std::wstring m_shaderDir;
    std::string  m_err;
    // Cubes are six layers seen as a cube; each face of each mip is rendered
    // through its own one-layer view.
    gpu::Texture* m_skyTex = nullptr;      // full mip chain, filled by blits
    gpu::Texture* m_specTex = nullptr;
    int           m_specMips = kSpecMips;
    gpu::Texture* m_irrTex = nullptr;
    gpu::Texture* m_lutTex = nullptr;
    GpuProgram m_progSkyFace, m_progPrefilter, m_progIrradiance, m_progLut;
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::Sampler*        m_samp = nullptr;
#else
    void pass(ID3D11RenderTargetView* rtv, int w, int h, const GpuProgram& prog);

    ID3D11Device*        m_dev = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;
    std::wstring m_shaderDir;
    std::string  m_err;

    ID3D11Texture2D*          m_skyTex = nullptr;
    ID3D11ShaderResourceView* m_skySRV = nullptr;
    ID3D11RenderTargetView*   m_skyRTV[6] = {};

    ID3D11Texture2D*          m_specTex = nullptr;
    ID3D11ShaderResourceView* m_specSRV = nullptr;
    ID3D11RenderTargetView*   m_specRTV[kSpecMips][6] = {};
    int                       m_specMips = kSpecMips;

    ID3D11Texture2D*          m_irrTex = nullptr;
    ID3D11ShaderResourceView* m_irrSRV = nullptr;
    ID3D11RenderTargetView*   m_irrRTV[6] = {};

    ID3D11Texture2D*          m_lutTex = nullptr;
    ID3D11ShaderResourceView* m_lutSRV = nullptr;
    ID3D11RenderTargetView*   m_lutRTV = nullptr;

    GpuProgram m_progSkyFace, m_progPrefilter, m_progIrradiance, m_progLut;

    ID3D11Buffer*            m_cb = nullptr;
    ID3D11RasterizerState*   m_rs = nullptr;
    ID3D11DepthStencilState* m_dsOff = nullptr;
    ID3D11BlendState*        m_bsOpaque = nullptr;
    ID3D11SamplerState*      m_samp = nullptr;
#endif

    SkyState m_captured;
    bool     m_haveCapture = false;
    int      m_rebuilds = 0;
};

} // namespace pm
