// =============================================================================
//  Renderer.h - Direct3D 11 renderer.
//    * swap chain + depth buffer
//    * runtime HLSL compilation (shaders can be edited without rebuilding)
//    * shadow map pass (orthographic, PCF)
//    * GPU skinning via a bone matrix palette
//    * debug line renderer (skeleton / IK visualisation)
//    * an HDR scene target with tone mapping and bloom (see PostFX)
//
//  The scene pass does not draw to the back buffer. It draws linear radiance
//  into a floating point target owned by PostFX, and present() runs the chain
//  that turns that into pixels. Multisampling lives on the HDR target rather
//  than on the swap chain, so the extra range survives the resolve.
// =============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "ShaderUtil.h"
#include "PostFX.h"
#include "Surface.h"
#include "IBL.h"
#include "Textures.h"
#include "SSAO.h"
#include "Shadows.h"
#include "GpuProfiler.h"

namespace pm {

constexpr int kMaxBones   = 96;
constexpr int kShadowSize = 2048;

// ------------------------------------------------------------- vertices -----
struct SkinVertex {
    Vec3     pos;
    Vec3     nrm;
    Vec3     col;
    uint8_t  bone[4]   = { 0, 0, 0, 0 };
    uint8_t  weight[4] = { 255, 0, 0, 0 };   // normalised bytes
    // Material, packed the same way: x roughness, y metallic, z ambient
    // occlusion, w detail map slice. It is per vertex because the body is one
    // mesh but skin, cloth, hair and leather are emphatically not one material.
    uint8_t  mat[4]    = { 180, 0, 255, 0 };
    // Metric UVs - both axes are in metres along the surface, so one tiling
    // rate per material works everywhere regardless of how thick the limb is.
    float    uv[2]     = { 0, 0 };
    // Tangent, signed bytes, w = bitangent handedness. Orthogonalised against
    // the final normal in the shader, since normals are recomputed after the
    // mesh is lofted.
    int8_t   tan[4]    = { 127, 0, 0, 1 };
};

struct SimpleVertex {
    Vec3    pos;
    Vec3    nrm;
    Vec3    col;
    float   uv[2]  = { 0, 0 };
    int8_t  tan[4] = { 127, 0, 0, 1 };
};

struct LineVertex {
    Vec3  pos;
    float col[4];
};

// One instance = one weather particle. The quad corners are generated in the
// vertex shader from SV_VertexID, so nothing but this struct travels per frame.
struct ParticleVertex {
    Vec3  pos;              // world position
    Vec3  vel;              // motion vector, already scaled to the streak length
    float size  = 0.02f;    // radius in metres
    float alpha = 1.0f;
    float kind  = 0.0f;     // 0 rain, 1 snow, 2 hail, 3 dust, 4 splash ring
    float rnd   = 0.0f;     // stable per-particle random, 0..1
};

// ---------------------------------------------------------------- lights ----
// Punctual lights - the lamps, signs and headlights the sun cannot stand in for.
// The nearest few of them cast shadows too - spots through an atlas tile,
// points through a cube map; the rest cast only light, which at night is still
// most of what they are there for.
constexpr int kMaxLights = 32;
// Spot lights that get a shadow map, and the tile grid of the atlas they share.
// Point lights are deliberately left unshadowed: they need a cube map each,
// which is six more passes per light for a source that is usually small and low.
constexpr int kMaxSpotShadows = 8;
constexpr int kSpotAtlasSize  = 2048;
constexpr int kSpotTile       = 512;   // 4x4 tiles

// Point lights get a real cube map each, six faces into one slice of a cube
// array. Two paraboloid tiles per light would be a third of the cost and is
// the standard temptation; the paraboloid warp is applied per VERTEX, and this
// scene's ground and walls are a handful of very large triangles, so the whole
// of the warp would fall between them and the shadow would simply be wrong.
constexpr int kMaxPointShadows = 4;
constexpr int kPointShadowSize = 512;

struct PunctualLight {
    Vec3  position  = Vec3(0, 2, 0);
    float range     = 10.0f;      // metres; beyond this the light is skipped
    Vec3  color     = Vec3(1, 1, 1);
    float intensity = 20.0f;      // radiant power, before the inverse square
    // A spot when outerDeg > 0, a point light otherwise.
    Vec3  direction = Vec3(0, -1, 0);
    float innerDeg  = 0.0f;
    float outerDeg  = 0.0f;
    bool  castsShadow = false;   // spots and points, while a slot is free
};

// ------------------------------------------------------------- materials ----
// Roughness is perceptual, not the GGX alpha - see pbr.hlsli. Applies to the
// draw calls that follow setMaterial(); the skinned character overrides it per
// vertex instead.
struct Material {
    float   roughness     = 0.6f;
    float   metallic      = 0.0f;
    float   ao            = 1.0f;
    float   reflectance   = 0.5f;   // dielectric F0 knob, 0.5 = the usual 4%
    Detail  detail        = Detail::Concrete;
    float   detailStrength = 0.0f;  // 0 = flat, 1 = the map's full relief
    // Radiance the surface emits on its own. Unbounded on purpose: a lamp that
    // is meant to bloom has to sit well above white before the threshold sees it.
    float   emissive       = 0.0f;
    // ---- foliage and grilles, all off by default ----
    // Alpha test against the bound surface's colour alpha, in every pass. Zero
    // is off and costs nothing.
    float   alphaCut       = 0.0f;
    // Light let through from behind: a leaf, an awning, a paper lamp. 0..1.
    float   translucency   = 0.0f;
    // Metres of sway at the top of an instanced mesh, driven by the weather
    // wind. Height above the instance origin is the weight. Instanced draws only.
    float   sway           = 0.0f;
    // Draw both sides, with the normal turned towards the viewer.
    bool    twoSided       = false;
};

namespace Materials {
    inline Material concrete() {
        Material m; m.roughness = 0.82f; m.detail = Detail::Concrete; m.detailStrength = 1.0f; return m;
    }
    inline Material dirt() {
        Material m; m.roughness = 0.94f; m.detail = Detail::Ground; m.detailStrength = 0.85f; return m;
    }
    inline Material gunmetal() {
        Material m; m.roughness = 0.34f; m.metallic = 1.0f; m.detail = Detail::Leather;
        m.detailStrength = 0.25f; return m;
    }
    inline Material polymer() {
        Material m; m.roughness = 0.55f; m.detail = Detail::Leather; m.detailStrength = 0.5f; return m;
    }
    inline Material wood() {
        Material m; m.roughness = 0.78f; m.detail = Detail::Leather; m.detailStrength = 0.65f; return m;
    }
    inline Material stone() {
        Material m; m.roughness = 0.88f; m.detail = Detail::Concrete; m.detailStrength = 0.70f; return m;
    }
}

// ---------------------------------------------------------- gpu resources ---
struct GpuMesh {
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ib = nullptr;
    uint32_t indexCount = 0;
    uint32_t stride = 0;
    // Bounding sphere in mesh space, filled in by createSkinMesh and
    // createSimpleMesh. A negative radius means "unknown" and is never culled,
    // which is what a mesh put together by hand gets.
    Vec3  boundsCenter;
    float boundsRadius = -1.0f;
    void release();
};

// ------------------------------------------------------------- instancing ---
// One copy of a mesh. The world matrix is stored as three rows of a 3x4 (the
// transposed upper part of the engine's Mat4), so an instance is 64 bytes.
struct InstanceData {
    float row0[4] = { 1, 0, 0, 0 };
    float row1[4] = { 0, 1, 0, 0 };
    float row2[4] = { 0, 0, 1, 0 };
    float tint[4] = { 1, 1, 1, 0 };   // rgb multiplies the colour, w is the module's own
    static InstanceData from(const Mat4& world, const Vec3& tint = Vec3(1, 1, 1),
                             float user = 0.0f);
    Vec3 origin() const { return Vec3(row0[3], row1[3], row2[3]); }
};

// A batch that does not change from frame to frame. Keeps a copy on the CPU so
// that a batch half outside the pass can be culled copy by copy.
struct GpuInstances {
    ID3D11Buffer* vb = nullptr;
    std::vector<InstanceData> cpu;
    Vec3  boundsCenter;              // over the instance origins
    float boundsRadius = 0.0f;
    float maxScale = 1.0f;
    uint32_t count() const { return (uint32_t)cpu.size(); }
    void release();
};

// ------------------------------------------------------- module programs ----
// Which pass the draw calls are landing in right now.
enum class RenderPass : int { None = 0, Shadow, SpotShadow, PointShadow, Prepass, Scene };

// A module's own shaders for the three kinds of pass. Registered once, compiled
// then and again on F5, and selected with setProgram() exactly like a material.
// shaders/passes.hlsli says what each entry point has to produce.
struct ShaderProgramDesc {
    const wchar_t* file = nullptr;          // file name inside the shaders folder
    const char* vsScene   = "VSMain";
    const char* psScene   = "PSMain";
    const char* vsPrepass = "VSPrepass";    // null = not in the prepass
    const char* psPrepass = "PSPrepass";
    const char* vsShadow  = "VSShadow";     // null = casts no shadow
    const char* psShadow  = nullptr;        // null = depth only, no pixel shader
    // Null = SimpleVertex, plus InstanceData in slot 1 when `instanced`.
    const D3D11_INPUT_ELEMENT_DESC* layout = nullptr;
    uint32_t layoutCount = 0;
    bool instanced = false;
    bool twoSided  = false;
};

// ------------------------------------------------------- frame constants ----
struct FrameConstants {
    Mat4  viewProj;
    float camPos[4]     = { 0, 0, 0, 0 };   // xyz, w = time
    float lightDir[4]   = { 0, 1, 0, 0 };   // xyz = direction TO the light, w = ambient
    float lightColor[4] = { 1, 1, 1, 1 };   // rgb, w = shadow strength
    float fog[4]        = { 25, 140, 0, 0 };// x = start, y = end
    float sky[4]        = { 0.55f, 0.68f, 0.86f, 0 };
    float camRight[4]   = { 1, 0, 0, 1 };   // xyz, w = tan(fov/2) * aspect
    float camUp[4]      = { 0, 1, 0, 1 };   // xyz, w = tan(fov/2)
    float camFwd[4]     = { 0, 0, 1, 0 };
};

// Weather state shared with every shader (b3). Zero here means "fair weather",
// so shaders behave exactly as before when no weather system is running.
struct WeatherConstants {
    float wet[4]   = { 0, 0, 0, 0 };   // x wetness, y snow cover, z lightning flash, w precip
    float wind[4]  = { 0, 0, 0, 0 };   // xyz wind velocity (m/s), w gust 0..1
    float atmos[4] = { 0, 20, 0, 0 };  // x fog density, y temperature C, z rain, w snow
};

// How many Gerstner components the surface is built from. Eight is already more
// than the eye can separate; the cost is per vertex, not per pixel.
constexpr int kMaxWaves = 8;

// Water state shared with every shader (b6). The defaults describe a world with
// no sea in it - the level is far below anything, and the wave count is zero -
// so every shader behaves exactly as it did before the water engine existed.
//
// The wave set is the CONTRACT between Water.cpp and shaders/water.hlsl: both
// evaluate the same components with the same formula, which is what lets a
// swimmer float on the surface the GPU is drawing.
struct WaterConstants {
    float params[4]  = { -1.0e6f, 0, 0, 0 };   // x level, y time, z camera submersion, w wave count
    float params2[4] = { 9.81f, 0.78f, 0, 0 }; // x gravity, y breaking ratio, z swash run-up, w rain
    float tint[4]    = { 0.016f, 0.075f, 0.105f, 0.10f }; // rgb deep water scatter, w surface roughness
    float absorb[4]  = { 0.45f, 0.09f, 0.035f, 1.0f };    // rgb extinction per metre, w foam amount
    float shore[4]   = { 0, 1, 26.0f, 13.0f };            // xy shore normal (xz), z distance, w max depth
    float shoreB[4]  = { 78.0f, 3.2f, 47.0f, 0.22f };     // x slope length, y wobble, z wobble length, w bed relief
    float waveA[kMaxWaves][4] = {};   // per wave: x dirX, y dirZ, z amplitude, w wave number (deep water)
    float waveB[kMaxWaves][4] = {};   // per wave: x omega, y phase, z steepness, w unused
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool init(HWND hwnd, int width, int height, int maxSamples = 4);
    void shutdown();
    void resize(int width, int height);
    bool reloadShaders();                  // hot reload, returns false on compile error

    // ---- frame flow ----
    void setFrameConstants(const FrameConstants& fc);
    void setWeatherConstants(const WeatherConstants& wc);
    // The sea, for every shader that has to know where it is: the surface pass
    // itself, the underwater fog in common.hlsli, and the caustics.
    void setWaterConstants(const WaterConstants& wc);
    const WaterConstants& waterConstants() const { return m_water; }
    // Must be called before the shadow passes: it decides where the cascades
    // sit and what goes into the frame constants.
    void fitShadowCascades(const CascadeView& v);
    void beginShadowPass(int cascade);

    // Depth and normals first. Fills the real depth buffer too, so the shading
    // pass that follows gets early-Z and does not clear it.
    void beginDepthPrepass();
    void endDepthPrepass();
    // Anything with levels of detail has to ask this: the prepass fills the depth
    // buffer the scene pass then tests against, so it must draw the SAME mesh,
    // while a shadow map is free to take a coarser one.
    bool inDepthPrepass() const { return m_prepassActive; }

    void beginScenePass();
    void drawSky();

    // Runs the HDR chain into the back buffer, then flips. dt drives the eye
    // adaptation, the one part of the renderer with state in time.
    void present(bool vsync, float dt);

    // Anything that has to be drawn on the finished image rather than in the
    // scene - the dev panel - hooks in here. It runs between the tone mapper
    // and the flip, on the back buffer, so it is not exposed, bloomed, blurred
    // by the depth of field or smeared by TAA, and it does land in a
    // screenshot, because a screenshot is read back from that same buffer.
    // The renderer knows nothing about what draws: one function pointer.
    using OverlayFn = void (*)(void* user, ID3D11RenderTargetView* rtv, int width, int height);
    void setOverlay(OverlayFn fn, void* user) { m_overlayFn = fn; m_overlayUser = user; }

    // Where the .hlsl files were found, for a pass that compiles its own.
    const std::wstring& shaderDir() const { return m_shaderDir; }

    // ---- geometry ----
    GpuMesh createSkinMesh(const std::vector<SkinVertex>& verts, const std::vector<uint32_t>& idx);
    GpuMesh createSimpleMesh(const std::vector<SimpleVertex>& verts, const std::vector<uint32_t>& idx);

    // Applies to every draw until the next call. The character ignores it: its
    // material travels per vertex.
    void setMaterial(const Material& m) { m_material = m; }
    // A scanned surface for the draws that follow, exactly like setMaterial.
    // Null goes back to the procedural detail maps, which is what everything
    // that has no scan of its own still uses.
    void setSurface(const SurfaceTexture* s) { m_surface = s; }
    const SurfaceTexture* surface() const { return m_surface; }
    // The per-slice scans for the skinned character. One draw call, one
    // array index per vertex - the same shape the detail maps already had.
    void setSurfaceArray(const SurfaceArray* a) { m_surfaceArray = a; }
    // Iris photograph for the skinned shader. Missing file leaves the
    // procedural iris in place.
    bool loadIris(const std::string& pngPath, std::string& error);

    // Rebuilt every frame by the app; uploaded once, before the scene pass.
    void clearLights() { m_lightCount = 0; }
    bool addLight(const PunctualLight& l);
    int  lightCount() const { return m_lightCount; }

    // Picks which spots get an atlas tile this frame and builds their matrices.
    // Call once after the lights are submitted, before the shadow passes.
    int  prepareSpotShadows(const Vec3& cameraPos);
    int  spotShadowCount() const { return m_spotShadowCount; }
    void beginSpotShadowPass(int slot);

    // The same for point lights. A slot here is six passes, one per cube face,
    // so the caller loops slot x face.
    int  preparePointShadows(const Vec3& cameraPos);
    int  pointShadowCount() const { return m_pointShadowCount; }
    void beginPointShadowPass(int slot, int face);
    void setPointShadows(bool on) { m_pointShadowsOn = on; }
    bool pointShadows() const { return m_pointShadowsOn; }

    void setBones(const Mat4* bones, int count);
    void drawSkinned(const GpuMesh& mesh, const Vec3& tint, bool shadowPass);
    void drawStatic(const GpuMesh& mesh, const Mat4& world, const Vec3& tint, bool shadowPass,
                    float gridAmount = 0.0f);
    void drawGround(const GpuMesh& mesh);

    // ---- instancing: many copies of one mesh in one draw, in every pass ----
    // Takes the material, surface and program a drawStatic would take. Copies
    // outside the current pass are dropped here, so a module does not have to
    // know about cascades and cube faces.
    GpuInstances createInstances(const std::vector<InstanceData>& inst);
    void drawStaticInstanced(const GpuMesh& mesh, const GpuInstances& inst, bool shadowPass);
    // The same for copies that move: streamed through a ring buffer.
    void drawStaticInstanced(const GpuMesh& mesh, const InstanceData* inst, uint32_t count,
                             bool shadowPass);
    void drawStaticInstanced(const GpuMesh& mesh, const std::vector<Mat4>& worlds,
                             const Vec3& tint, bool shadowPass);

    // ---- a module's own shaders ----
    // Returns a handle, or -1 with lastError() set.
    int  registerProgram(const ShaderProgramDesc& desc);
    // Applies to the draws that follow until setProgram(-1).
    void setProgram(int program) { m_program = program; }
    int  program() const { return m_program; }
    // For a module that issues its own Draw through context(): binds shaders,
    // layout and states of that program for the current pass. False = this
    // program does not draw in this pass.
    bool bindProgram(int program);

    // ---- the current pass, for level of detail and culling ----
    RenderPass pass() const { return m_pass; }
    // False while this pass is being skipped this frame (a far cascade keeping
    // last frame's map). Draw calls are ignored anyway; asking first saves the
    // module walking its lists.
    bool passActive() const { return !m_passSkip; }
    // Is a sphere inside the pass being drawn? In a shadow pass also false for
    // a caster too small to fill a texel.
    bool visible(const Vec3& center, float radius) const;
    bool visibleBox(const Vec3& mn, const Vec3& mx) const;
    // World size of one shadow texel in this pass, 0 outside shadow passes.
    float passTexel() const { return m_passTexel; }
    const Vec3& cameraPos() const { return m_camPos; }
    uint32_t frameIndex() const { return m_frameCounter; }

    // ---- timings: GPU and CPU milliseconds, draws and triangles per pass ----
    const GpuProfiler& profiler() const { return m_profiler; }
    GpuProfiler&       profiler()       { return m_profiler; }

    // The sea surface. Transparent, drawn after everything opaque and NOT part
    // of the depth prepass: the water shader reads the prepass depth to find out
    // how much water the light had to travel through, which it could not do if
    // it had written itself over the sea bed first. The mesh is a grid centred
    // on the origin; it is moved onto the camera here, snapped so the vertices
    // do not crawl.
    void drawWater(const GpuMesh& mesh, const Vec3& camPos, float gridStep);

    // ---- weather particles (alpha blended, depth tested, no depth write) ----
    void drawParticles(const std::vector<ParticleVertex>& particles);

    // ---- debug lines ----
    void lineClear() { m_lines.clear(); }
    void line(const Vec3& a, const Vec3& b, const Vec3& color, float alpha = 1.0f);
    void lineCross(const Vec3& p, float size, const Vec3& color);
    void lineCircle(const Vec3& c, float radius, const Vec3& color, int segs = 24);
    void lineFlush(bool depthTest);

    // The frame that was last presented, written out as a 24 bit BMP. Read back
    // from the swap chain rather than grabbed off the screen: what lands in the
    // file is exactly what the renderer produced, whatever is sitting on top of
    // the window and whether or not anyone is looking at it.
    bool saveScreenshot(const wchar_t* path);

    void setWireframe(bool on) { m_wireframe = on; }
    bool wireframe() const { return m_wireframe; }

    // ---- HDR back end ----
    PostSettings& post() { return m_postfx.settings(); }
    PostFX&       postfx() { return m_postfx; }
    AOSettings&   ao()   { return m_ssao.settings(); }
    const PostFX& postfx() const { return m_postfx; }
    const IBL&    ibl()    const { return m_ibl; }

    ID3D11Device*        device()  { return m_device; }
    ID3D11DeviceContext* context() { return m_ctx; }
    const std::string&   lastError() const { return m_lastError; }

private:
    using Program = GpuProgram;

    struct CustomProgram;
    struct Motion;

    // Everything a draw has to decide before it touches the GPU.
    bool cullMesh(const GpuMesh& mesh, const Mat4& world) const;
    void setPassFrustum(const Mat4& viewProj, bool dropNear);
    void beginPass(RenderPass p, GpuPass timer);
    void uploadObject(const Mat4& world, const Vec3& tint, float tintW, bool depthOnly);
    void drawIndexed(const GpuMesh& mesh, ID3D11VertexShader* vs, ID3D11PixelShader* ps,
                     ID3D11InputLayout* il, ID3D11Buffer* instVB, uint32_t instCount,
                     uint32_t instFirst, bool twoSided, bool noWrite);
    bool compileCustom(CustomProgram& c);
    ID3D11Buffer* streamInstances(const InstanceData* data, uint32_t count, uint32_t& first);
    uint32_t cullInstances(const GpuMesh& mesh, const InstanceData* src, uint32_t count,
                           std::vector<InstanceData>& out) const;
    void drawInstancedBuffer(const GpuMesh& mesh, ID3D11Buffer* vb, uint32_t first,
                             uint32_t count, bool shadowPass);
    bool depthOnlyPass(bool shadowPass) const;
    Mat4 previousWorld(const GpuMesh& mesh, const Mat4& world);
    void uploadPreviousBones(const GpuMesh& mesh);

    RenderPass m_pass = RenderPass::None;
    bool   m_passSkip = false;
    float  m_passTexel = 0.0f;
    float  m_planes[6][4] = {};
    int    m_planeCount = 0;
    Vec3   m_camPos;
    uint32_t m_frameCounter = 0;
    int    m_program = -1;
    std::vector<CustomProgram> m_custom;
    GpuProfiler m_profiler;
    Motion*     m_motion = nullptr;      // last frame's transforms, for velocity


    // A cascade that is not redrawn this frame keeps the matrix it was drawn
    // with, so what is sampled always matches what is in the map.
    struct CascadeSlot {
        Mat4  viewProj;
        float texel = 0.0f;
        float depth = 1.0f;
        Vec3  center;
        float radius = 0.0f;
        bool  drawn  = false;
        bool  redraw = true;
    };
    CascadeSlot m_cascadeSlot[kShadowCascades];

    Program m_progGroundInst, m_progGroundCut, m_progGroundInstCut;
    Program m_progPrepassInst, m_progPrepassStaticCut, m_progPrepassInstCut;
    Program m_progShadowInst, m_progShadowStaticCut, m_progShadowInstCut;

    ID3D11Buffer* m_instRing = nullptr;
    uint32_t      m_instRingSize = 0, m_instRingPos = 0;
    ID3D11Buffer* m_cbObjectSmall = nullptr;   // world only, for opaque shadow casters
    ID3D11Buffer* m_cbPrevBones = nullptr;
    Mat4          m_bonesCopy[kMaxBones];
    int           m_bonesCount = 0;
    Mat4          m_frameViewProj = Mat4::identity();
    Mat4          m_prevWorldForDraw = Mat4::identity();
    std::vector<InstanceData> m_instScratch;
    ID3D11RasterizerState* m_rsShadowTwoSided = nullptr;
    ID3D11BlendState*      m_bsAlphaKeepA = nullptr;

    bool createSwapChainResources();
    void releaseSwapChainResources();
    bool compileProgram(const wchar_t* file, const char* vsEntry, const char* psEntry,
                        const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount,
                        Program& out);
    bool findShaderDir();
    ID3D11Buffer* createConstantBuffer(UINT size);
    void updateConstantBuffer(ID3D11Buffer* cb, const void* data, UINT size);

    HWND m_hwnd = nullptr;
    int  m_width = 0, m_height = 0;

    ID3D11Device*           m_device = nullptr;
    ID3D11DeviceContext*    m_ctx = nullptr;
    IDXGISwapChain*         m_swap = nullptr;
    ID3D11RenderTargetView* m_rtv = nullptr;
    ID3D11DepthStencilView* m_dsv = nullptr;
    ID3D11Texture2D*        m_depthTex = nullptr;

    // Owns the HDR scene target, the bloom pyramid and the exposure state.
    PostFX m_postfx;

    // Owns the captured sky environment. Rebuilt from the frame and weather
    // constants, so it is refreshed at the top of the shadow pass - the first
    // point in the frame where both are already uploaded.
    IBL        m_ibl;
    SkyState   m_skyState;
    Material   m_material;
    const SurfaceTexture* m_surface = nullptr;
    const SurfaceArray*   m_surfaceArray = nullptr;
    ID3D11Texture2D*          m_irisTex = nullptr;
    ID3D11ShaderResourceView* m_irisSRV = nullptr;
    void fillSurfaceConstants(float out[4]) const;
    void fillSliceConstants(float out[(int)Detail::Count][4]) const;
    void bindSurface();
    Mat4       m_prevViewProj = Mat4::identity();
    PunctualLight m_lights[kMaxLights];
    int           m_lightCount = 0;
    DetailMaps m_detail;

    // Depth prepass, ambient occlusion and contact shadows.
    SSAO m_ssao;
    bool m_prepassActive = false;   // overrides the program choice while drawing
    bool m_prepassDone   = false;   // tells the scene pass the depth is already there

    ID3D11Texture2D*          m_shadowTex = nullptr;
    ID3D11DepthStencilView*   m_shadowDSV[kShadowCascades] = {};
    ID3D11ShaderResourceView* m_shadowSRV = nullptr;
    ShadowCascades            m_cascades;

    Program m_progSkin, m_progGround, m_progShadowSkin, m_progShadowStatic, m_progLine, m_progSky;
    Program m_progWater;
    Program m_progPrepassSkin, m_progPrepassStatic;
    Program m_progParticle;

    ID3D11Buffer* m_cbFrame   = nullptr;
    ID3D11Buffer* m_cbObject  = nullptr;
    ID3D11Buffer* m_cbBones   = nullptr;
    ID3D11Buffer* m_cbWeather = nullptr;
    ID3D11Buffer* m_cbWater   = nullptr;
    WaterConstants m_water;
    ID3D11Buffer* m_cbShadowPass = nullptr;
    ID3D11Buffer* m_cbLights = nullptr;

    // Spot shadow atlas: one texture, one tile per shadowed light.
    ID3D11Texture2D*          m_spotTex = nullptr;
    ID3D11DepthStencilView*   m_spotDSV = nullptr;
    ID3D11ShaderResourceView* m_spotSRV = nullptr;
    Mat4  m_spotViewProj[kMaxSpotShadows];
    float m_spotAtlas[kMaxSpotShadows][4];   // uv offset, uv scale
    int   m_spotLightIndex[kMaxSpotShadows] = {};
    int   m_spotShadowCount = 0;

    // Point shadow cube array: one slice of six faces per shadowed lamp.
    ID3D11Texture2D*          m_pointTex = nullptr;
    ID3D11DepthStencilView*   m_pointDSV[kMaxPointShadows * 6] = {};
    ID3D11ShaderResourceView* m_pointSRV = nullptr;
    Mat4  m_pointViewProj[kMaxPointShadows * 6];
    float m_pointNearFar[kMaxPointShadows][2] = {};
    int   m_pointLightIndex[kMaxPointShadows] = {};
    int   m_pointShadowCount = 0;
    bool  m_pointShadowsOn = true;
    ID3D11Buffer* m_lineVB    = nullptr;
    uint32_t      m_lineVBCapacity = 0;
    ID3D11Buffer* m_particleVB = nullptr;
    uint32_t      m_particleVBCapacity = 0;

    ID3D11RasterizerState*   m_rsSolid = nullptr;
    ID3D11RasterizerState*   m_rsWire = nullptr;
    ID3D11RasterizerState*   m_rsShadow = nullptr;
    ID3D11RasterizerState*   m_rsNoCull = nullptr;
    ID3D11DepthStencilState* m_dsDefault = nullptr;
    ID3D11DepthStencilState* m_dsNoDepth = nullptr;
    ID3D11DepthStencilState* m_dsNoWrite = nullptr;
    ID3D11BlendState*        m_bsOpaque = nullptr;
    ID3D11BlendState*        m_bsAlpha = nullptr;
    ID3D11SamplerState*      m_sampShadow = nullptr;
    ID3D11SamplerState*      m_sampShadowPoint = nullptr;   // raw depth, for the blocker search
    ID3D11SamplerState*      m_sampDetail = nullptr;   // anisotropic, wrapping

    OverlayFn m_overlayFn = nullptr;
    void*     m_overlayUser = nullptr;

    std::vector<LineVertex> m_lines;
    std::wstring m_shaderDir;
    std::string  m_lastError;
    bool m_wireframe = false;
};

} // namespace pm
