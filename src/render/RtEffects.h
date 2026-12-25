// =============================================================================
//  RtEffects.h - ray traced light, in place of the tricks that stand in for it.
//
//    sun          the cascades' job, sharp at the foot and soft at the top
//    lamps        every lamp casts, not the nearest twelve; no shadow maps
//    ambient      occlusion, or with `bounce` the light off the walls as well
//    reflections  wet asphalt, glass, lacquer - and what is behind the camera
//
//  Each is a full screen pass of ray queries after the depth prepass (one ray
//  to a pixel), then a denoiser of our own. The scene shaders pick the results
//  up at t5 and t6 and otherwise do not change: shaders/common.hlsli, rtOn().
//  Any effect can be on without the others. With all of them off nothing here
//  runs, and the picture is what it was before there were rays.
//
//  The world the rays meet is gpu/RayScene.h. docs/render/RAYTRACING.md has the
//  whole design and the measurements.
// =============================================================================
#pragma once
#include <string>
#include "../core/Math.h"
#include "ShaderUtil.h"

namespace pm {

struct RtSettings {
    bool sun = false, lamps = false, ambient = false, bounce = false, reflections = false;
    float reach = 2.5f;          // metres an occlusion ray looks, without `bounce`
    float mirrorRough = 0.36f;   // rougher than this is not asked
    int   view = 0;              // -rtview: 1 shaded, 2 colour, 3 normals, 4 instances, 5 against the prepass
    bool any() const { return sun || lamps || ambient || reflections || view > 0; }
};

enum class RtPreset : int { Off = 0, Low, High };
// Low is what a street gains most from for the least time; High is everything.
void applyRtPreset(RtPreset p, RtSettings& s);
int  rtPresetFromName(const wchar_t* name);          // off, low, high; -1 otherwise
// The preset these switches amount to, or -1 for a mixture of one's own.
int  rtPresetOf(const RtSettings& s);

// The camera, as the shaders' frame constants have it.
struct RtCamera {
    Mat4  viewProj;                          // without the TAA nudge
    float pos[4], right[4], up[4], fwd[4];   // right and up scaled by the tangents
    float jitter[2];                         // the nudge, in NDC
};

class RtEffects {
public:
    bool init(gpu::Device* dev, const std::wstring& shaderDir, int width, int height);
    void shutdown();
    bool reloadShaders();
    void resize(int width, int height);
    bool ready() const { return m_trace[0].prog != nullptr; }

    // What the shaders are told in gRt.x for these settings.
    static float flags(const RtSettings& s);

    // After the prepass and the screen space occlusion. b0, b3, b5, b8, t1-t3
    // and s1 are bound, and the ray scene is built.
    void render(const RtSettings& s, const RtCamera& cam, gpu::View* geometry, gpu::View* ao);
    void view(const RtSettings& s, gpu::View* target, gpu::View* geometry);

    gpu::View* screenSRV() const { return m_screen ? m_screen->srv() : nullptr; }    // t5
    gpu::View* lightSRV()  const { return m_light ? m_light->srv() : nullptr; }      // t6

    // Bytes of the targets this keeps.
    uint64_t bytes() const { return m_bytes; }
    const std::string& lastError() const { return m_err; }

private:
    enum { Sun = 0, Lamps, Ambient, Mirror, Signals };
    struct Signal { gpu::Texture* colour[2] = {}; gpu::Texture* length[2] = {}; bool live = false; };

    bool make(gpu::Texture*& t, VkFormat f, uint32_t layers = 1);
    bool makeSignal(int s);
    void dropSignal(int s);
    void constants(const RtSettings& s, float x, float y, float z, float w, bool cut);
    void pass(gpu::View* const* rtv, int n, const GpuProgram& p);
    void denoise(int s, const RtSettings& set, int passes, gpu::View* out);
    void begin(gpu::View* geometry);
    void end();

    gpu::Device* m_dev = nullptr;
    std::wstring m_dir;
    std::string  m_err;
    int m_w = 0, m_h = 0, m_now = 0;
    uint32_t m_frame = 0;
    uint64_t m_bytes = 0;
    bool m_havePrev = false;
    RtCamera m_cam = {}, m_prev = {};
    Signal m_sig[Signals];
    gpu::Texture *m_raw = nullptr, *m_tmp[2] = {}, *m_prevZ = nullptr;
    gpu::Texture *m_screen = nullptr, *m_light = nullptr, *m_sunOut = nullptr;
    GpuProgram m_trace[Signals], m_view, m_temporal, m_atrous, m_resolve, m_keep;
    gpu::ConstantBuffer* m_cb = nullptr;
};

} // namespace pm
