// =============================================================================
//  PostFX.h - the HDR back end.
//
//  The scene is drawn into an RGBA16F target that holds linear radiance and is
//  never clamped: the sun disc can sit at 40, a lamp at 200, and nothing is
//  lost. This stage is what turns that into an 8 bit image:
//
//      MSAA resolve -> metering -> eye adaptation -> bloom -> tone map -> sRGB
//
//  Two things follow from this that are easy to miss. First, no shader upstream
//  tone maps any more - they output light, not pixels. Second, the sRGB encode
//  at the very end is the only gamma in the engine, so all shading maths now
//  happens in linear space where adding two lights actually means adding two
//  lights.
// =============================================================================
#pragma once
#include "ShaderUtil.h"
#include "../core/Math.h"
#include <string>

namespace pm {

enum class Tonemapper : int { ACES = 0, Hable, Reinhard, None, Count };
const char* tonemapperName(Tonemapper t);

struct PostSettings {
    // ---- bloom ----
    bool  bloom          = true;
    float bloomStrength  = 0.055f;  // fraction of the blurred pyramid mixed in
    float bloomThreshold = 1.0f;    // luminance where the soft knee starts
    float bloomKnee      = 0.6f;    // 0 = hard cut, 1 = very gradual

    // ---- exposure ----
    // Where the metered average is placed - the photographic middle grey. It
    // only became the right default once the shading went physically based:
    // with a 1/PI diffuse and a real BRDF the relationship between scene
    // radiance and a correctly exposed image is the one a camera has.
    float middleGrey   = 0.18f;
    bool  autoExposure = true;
    float exposureComp = 0.0f;      // EV, user offset on top of the meter
    float manualEV     = 0.0f;      // used when autoExposure is off
    float adaptUp      = 2.2f;      // adaptation rate going brighter, per second
    float adaptDown    = 0.9f;      // ... and going darker: the eye is slower
    float minLogLum    = -6.0f;     // metering clamp, log2 luminance
    float maxLogLum    = 10.0f;
    // Hard stops on the exposure multiplier itself. Without them a night sky
    // that meters as a void, or a snow field that meters as a lamp, walks the
    // image to a place the tone mapper cannot pull back from.
    float minExposure  = 0.06f;
    float maxExposure  = 6.00f;
    float sceneEV      = 0.0f;      // lighting/weather hint, on top of exposureComp

    // ---- camera ----
    // A real lens focuses at one distance and a real shutter is open for a
    // finite time. The eye reads the absence of either as synthetic.
    bool  dof         = true;
    float focusDist   = 0.0f;    // metres; 0 = lock onto whatever is centre screen
    float focusRange  = 9.0f;    // how fast it goes soft either side of focus
    float maxCoc      = 0.009f;  // blur radius as a fraction of screen width

    bool  motionBlur     = true;
    float motionStrength = 0.6f;

    // ---- screen space reflections ----
    // Only worth it on smooth surfaces: rough ones would need a prefiltered
    // gather to be anything but noise, and IBL already covers them.
    bool  ssr          = true;
    float ssrMaxRough  = 0.32f;
    float ssrThickness = 0.45f;   // metres a depth sample is assumed to be solid
    float ssrStride    = 0.14f;   // first step, metres; grows geometrically
    float ssrIntensity = 1.0f;

    // ---- temporal antialiasing ----
    // The projection is nudged by a sub-pixel offset every frame and the
    // frames are averaged, so a pixel ends up sampled all over its own area.
    // It is also the only thing here that touches specular shimmer: MSAA
    // antialiases geometry edges and is blind to a highlight crawling along
    // a wet kerb, because that is inside one triangle.
    bool  taa         = true;
    float taaFeedback = 0.94f;   // how much of the history survives a frame

    // ---- output ----
    Tonemapper tonemap = Tonemapper::ACES;
    float contrast   = 1.06f;   // around middle grey, in log2
    float saturation = 1.05f;
    float grain      = 0.020f;
    bool  dither     = true;    // triangular noise, kills 8 bit banding
};

class PostFX {
public:
    // `maxSamples` caps the MSAA the device is asked for. 1 turns it off
    // entirely, which TAA makes a reasonable thing to want: the jitter
    // antialiases the same edges, and it is the cheaper of the two.
#if PM_VULKAN
    bool init(gpu::Device* dev, gpu::Device* ctx,
              const std::wstring& shaderDir, int width, int height,
              int maxSamples = 4);
#else
    bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx,
              const std::wstring& shaderDir, int width, int height,
              int maxSamples = 4);
#endif
    void shutdown();
    bool reloadShaders();
    bool resize(int width, int height);

    // The render target the scene pass draws into. MSAA if the device offers it.
#if PM_VULKAN
    gpu::View* sceneRTV() const { return m_hdrTex ? m_hdrTex->target() : nullptr; }
#else
    ID3D11RenderTargetView* sceneRTV() const { return m_hdrRTV; }
#endif
    int  sampleCount() const { return m_samples; }

    // Runs the whole chain and writes the finished image into `dst`.
    // The geometry buffer from the depth prepass (world normal, linear depth).
    // Depth of field and motion blur both need it; without it they switch off.
#if PM_VULKAN
    void setGeometry(gpu::View* geo) { m_geometry = geo; }
#else
    void setGeometry(ID3D11ShaderResourceView* geo) { m_geometry = geo; }
#endif
    // Last frame's view-projection, for the reprojection motion blur.
    void setCamera(const Mat4& prevViewProj, const Mat4& curViewProj, const Vec3& camPos,
                   const Vec3& fwd, const Vec3& right, const Vec3& up,
                   float aspect, float time);

#if PM_VULKAN
    void render(gpu::View* dst, int dstW, int dstH, float dt);
#else
    void render(ID3D11RenderTargetView* dst, int dstW, int dstH, float dt);
#endif

    // This frame's sub-pixel offset, in PIXELS, for the caller to fold into
    // its projection. Zero when TAA is off - a jitter nobody resolves is just
    // a wobble. The sequence only advances when a frame is actually resolved.
    void jitterPixels(float& x, float& y) const;
    // Throw the history away: the next frame starts from itself alone. For a
    // cut, a teleport, or anything else that makes the past a lie.
    void resetHistory() { m_taaReset = true; }

    PostSettings&       settings()       { return m_set; }
    const PostSettings& settings() const { return m_set; }
    const std::string&  lastError() const { return m_err; }

    // Last metered value, read back asynchronously - a few frames stale, which
    // is fine for a HUD and costs nothing.
    float meteredLogLum() const { return m_readbackLogLum; }
    float exposure() const;

private:
    static const int kBloomLevels = 6;
    static const int kLumSize     = 256;

    bool createTargets(int width, int height);
    void releaseTargets();
    void setConstants(float texelX, float texelY, float dt);
    void setCameraConstants();
    std::wstring m_shaderDir;
    std::string  m_err;
    PostSettings m_set;
    int m_width = 0, m_height = 0, m_samples = 1;

    GpuProgram m_progResolve, m_progLum, m_progAdapt;
    GpuProgram m_progPrefilter, m_progDown, m_progUp, m_progComposite;
    GpuProgram m_progMotionBlur, m_progDof, m_progSsr, m_progTaa;
    int   m_bloomLevels = 0;
    int   m_bloomW[kBloomLevels] = {};
    int   m_bloomH[kBloomLevels] = {};
    int   m_lumMips = 1;
    int   m_adaptIndex = 0;
    float m_readbackLogLum = -2.47f;
    int   m_taaIndex = 0;
    bool  m_taaReset = true;
    int   m_frameIndex = 0;
    Mat4  m_prevViewProj = Mat4::identity();
    Mat4  m_curViewProj  = Mat4::identity();
    Vec3  m_camPos, m_camFwd, m_camRight, m_camUp;
    float m_aspect = 1.777f, m_time = 0.0f;

#if PM_VULKAN
    void pass(gpu::View* rtv, int w, int h, const GpuProgram& prog);
    gpu::View* sceneSRV() const { return (m_samples > 1 ? m_resolvedTex : m_hdrTex)->srv(); }

    gpu::Device*  m_dev = nullptr;
    gpu::Texture* m_hdrTex = nullptr;       // multisampled when m_samples > 1
    gpu::Texture* m_resolvedTex = nullptr;  // only then
    gpu::Texture* m_bloomTex[kBloomLevels] = {};
    gpu::Texture* m_lumTex = nullptr;       // full mip chain: the average is its last mip
    gpu::Texture* m_adaptTex[2] = {};
    // The metered value comes back through a host readable copy per frame in
    // flight, read once the GPU is past the frame that wrote it.
    gpu::DeviceBuffer* m_readback[gpu::kFrames] = {};
    uint64_t      m_readbackFrame[gpu::kFrames] = {};
    gpu::Texture* m_blackTex = nullptr;
    gpu::Texture* m_taaTex[2] = {};
    gpu::Texture* m_workTex[2] = {};
    gpu::View*    m_geometry = nullptr;
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::ConstantBuffer* m_cbCamera = nullptr;
    gpu::Sampler* m_sampLinear = nullptr;
#else
    void pass(ID3D11RenderTargetView* rtv, int w, int h, const GpuProgram& prog);
    void unbindSRVs();
    ID3D11ShaderResourceView* sceneSRV() const { return m_samples > 1 ? m_resolvedSRV : m_hdrSRV; }

    ID3D11Device*        m_dev = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;

    // scene colour, possibly multisampled, plus its resolved copy
    ID3D11Texture2D*          m_hdrTex = nullptr;
    ID3D11RenderTargetView*   m_hdrRTV = nullptr;
    ID3D11ShaderResourceView* m_hdrSRV = nullptr;      // Texture2DMS when m_samples > 1
    ID3D11Texture2D*          m_resolvedTex = nullptr; // only when m_samples > 1
    ID3D11RenderTargetView*   m_resolvedRTV = nullptr;
    ID3D11ShaderResourceView* m_resolvedSRV = nullptr;

    // bloom pyramid, half resolution downwards
    ID3D11Texture2D*          m_bloomTex[kBloomLevels] = {};
    ID3D11RenderTargetView*   m_bloomRTV[kBloomLevels] = {};
    ID3D11ShaderResourceView* m_bloomSRV[kBloomLevels] = {};

    // metering pyramid and the 1x1 ping pong that holds adapted exposure
    ID3D11Texture2D*          m_lumTex = nullptr;
    ID3D11RenderTargetView*   m_lumRTV = nullptr;
    ID3D11ShaderResourceView* m_lumSRV = nullptr;

    ID3D11Texture2D*          m_adaptTex[2] = {};
    ID3D11RenderTargetView*   m_adaptRTV[2] = {};
    ID3D11ShaderResourceView* m_adaptSRV[2] = {};
    ID3D11Texture2D*          m_readbackTex = nullptr;
    bool                      m_readbackPending = false;

    ID3D11Texture2D*          m_blackTex = nullptr;
    ID3D11ShaderResourceView* m_blackSRV = nullptr;

    // TAA history, ping ponged: this frame reads one and writes the other.
    ID3D11Texture2D*          m_taaTex[2] = {};
    ID3D11RenderTargetView*   m_taaRTV[2] = {};
    ID3D11ShaderResourceView* m_taaSRV[2] = {};

    // Full resolution ping pong for the camera effects, which chain.
    ID3D11Texture2D*          m_workTex[2] = {};
    ID3D11RenderTargetView*   m_workRTV[2] = {};
    ID3D11ShaderResourceView* m_workSRV[2] = {};
    int                       m_workCur = -1;   // -1 = still the resolved copy

    ID3D11ShaderResourceView* m_geometry = nullptr;
    ID3D11Buffer*             m_cbCamera = nullptr;

    ID3D11Buffer*            m_cb = nullptr;
    ID3D11RasterizerState*   m_rs = nullptr;
    ID3D11DepthStencilState* m_dsOff = nullptr;
    ID3D11BlendState*        m_bsOpaque = nullptr;
    ID3D11BlendState*        m_bsAdd = nullptr;
    ID3D11SamplerState*      m_sampLinear = nullptr;
#endif
};

} // namespace pm
