// =============================================================================
//  Renderer.h - the game renderer, on Vulkan through the device in src/gpu/Gfx.h.
//    * swap chain (owned by gpu::Device) + depth buffer
//    * HLSL shaders as precompiled SPIR-V, recompiled at run time when edited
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
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "../core/Math.h"
#include "ShaderUtil.h"
#include "GpuProfiler.h"
#include "PostFX.h"
#include "Surface.h"
#include "IBL.h"
#include "Textures.h"
#include "SSAO.h"
#include "Shadows.h"
#include "RtEffects.h"
#include "../gpu/RayScene.h"

namespace pm {

struct HairPose;
struct FacePose;
struct HandPalette;
struct FleshPose;
struct SkinLook;
struct MusclePose;

constexpr int kMaxBones   = 112;   // MAX_BONES in common.hlsli; no more than kCBRange holds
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

// The same on the card: the normal in ten bits an axis. A city has fifty million of them.
struct PackedVertex {
    Vec3     pos;
    uint32_t nrm = 0;            // VK_FORMAT_A2B10G10R10_SNORM_PACK32
    Vec3     col;                // whole floats: RoadsRender keeps marks in it, far above 1
    float    uv[2] = { 0, 0 };
    int8_t   tan[4] = { 127, 0, 0, 1 };
};
static_assert(sizeof(PackedVertex) == 40, "rtStride and rtUvAt in rt_scene.hlsli, Terrain.cpp's layout");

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
constexpr int kMaxLights = 64;      // PM_MAX_LIGHTS in pbr.hlsli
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
    float sourceRadius = 0.0f;    // metres; spots only. How big the lit thing is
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
    bool    vehicleFinish = false;  // a car's mesh, which names its own finishes: PSVehicle
    bool    clearCoat     = false;  // lacquer over the paint: a car, not a toy
    Detail  detail        = Detail::Concrete;
    float   detailStrength = 0.0f;  // 0 = flat, 1 = the map's full relief
    // Radiance the surface emits on its own. Unbounded on purpose: a lamp that
    // is meant to bloom has to sit well above white before the threshold sees it.
    float   emissive       = 0.0f;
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
    gpu::DeviceBuffer* vb = nullptr;
    gpu::DeviceBuffer* ib = nullptr;
    uint32_t indexCount = 0;
    uint32_t first = 0;                     // where its indices begin: a piece of a mesh of many, see createSimplePieces
    uint32_t stride = 0;
    bool piece = false;                     // the buffers are the whole's, who frees them
    // Bytes the buffers can hold. Only meshes made by updateDynamicMesh grow;
    // an immutable mesh is exactly its own size.
    uint32_t vbBytes = 0, ibBytes = 0;
    bool twoSided = false;                  // open sheets (hair cards): drawSkinned does not cull them
    // Indices left out, sorted: something that was baked in here has gone elsewhere
    // (game/StreetHit.h). Drawn round, not copied.
    std::vector<std::pair<uint32_t, uint32_t>> gaps;      // from the start of the buffer: first, count
    void gap(uint32_t from, uint32_t count, bool on) {
        const std::pair<uint32_t, uint32_t> g(from, count);
        const auto at = std::lower_bound(gaps.begin(), gaps.end(), g);
        const bool have = at != gaps.end() && *at == g;
        if (on && !have && count) gaps.insert(at, g);
        if (!on && have) gaps.erase(at);
    }
    // The same buffers, only these indices. Not to be released.
    GpuMesh part(uint32_t from, uint32_t count) const { GpuMesh m; m.vb = vb; m.ib = ib; m.stride = stride; m.first = from; m.indexCount = count; return m; }
    template <class F> void runs(F f) const {
        uint32_t at = first;
        const uint32_t end = first + indexCount;
        for (const auto& g : gaps) {
            if (g.first >= end) break;
            if (g.first > at) f(at, g.first - at);
            at = std::max(at, g.first + g.second);
        }
        if (at < end) f(at, end - at);
    }
    void release();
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
    float puddle[4] = { 0, 0, 0, 0 };  // StreetWater::constants()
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
    float shoreC[4]  = { 0, 0, 90.0f, 0 };                // x far bank (0 none), y headland, z beach length
    float basin[4]   = { 0, 0, 0, 0 };                    // a dock cut into the far bank: x0 z0 x1 z1
    float waveA[kMaxWaves][4] = {};   // per wave: x dirX, y dirZ, z amplitude, w wave number (deep water)
    float waveB[kMaxWaves][4] = {};   // per wave: x omega, y phase, z steepness, w unused
};

// Which pass is being recorded, for a module that draws with shaders of its own.
// Rays is no picture: everything opaque is walked once, and what would be drawn
// is handed to the ray scene instead (beginRays).
enum class RenderPass : int { None = 0, Shadow, SpotShadow, PointShadow, Prepass, Scene, Rays };

// A module's own shaders for the three kinds of pass. Registered once, compiled
// then and again on F5. shaders/passes.hlsli says what each entry point has to
// produce and which registers a module may use; every entry point also needs its
// line in shaders/spirv.txt.
struct ShaderProgramDesc {
    const wchar_t* file = nullptr;          // file name inside the shaders folder
    const char* vsScene   = "VSMain";
    const char* psScene   = "PSMain";
    const char* vsPrepass = "VSPrepass";    // null = not in the prepass
    const char* psPrepass = "PSPrepass";
    const char* vsShadow  = "VSShadow";     // null = casts no shadow
    const char* psShadow  = nullptr;        // null = depth only
    const gpu::VertexElement* layout = nullptr;   // null = SimpleVertex; stream 1 = instances
    uint32_t layoutCount = 0;
    bool twoSided = false;
};

class Renderer {
public:
    bool init(HWND hwnd, int width, int height, int maxSamples = 4);
    void shutdown();
    void resize(int width, int height);
    bool reloadShaders();                  // hot reload, returns false on compile error

    // ---- frame flow ----
    void setFrameConstants(const FrameConstants& fc);
    void setWeatherConstants(const WeatherConstants& wc);
    // The depth of the water in the street (world/StreetWater.h), t20 in every pass.
    void setStreetWater(gpu::Texture* t) { m_streetWater = t; }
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
    // What the current pass projects with - a cascade, a lamp's tile, one face of
    // its cube or the camera - so a large scene can leave out what it cannot show.
    const Mat4& passViewProj() const { return m_passViewProj; }

    void beginScenePass();
    void drawSky();
    // The light of the lamps in the haze between them and the eye. After everything solid, before the rain.
    void drawLampHaze();
    bool lampHaze = true;

    // ---- ray traced light (RtEffects.h, gpu/RayScene.h) ----
    // False on a card without ray queries. The switches below then do nothing.
    bool raysAvailable() const { return m_gpu.hasRays(); }
    RtSettings& rays() { return m_rtWanted; }
    // What this frame does, fixed when its cascades were fitted.
    const RtSettings& raysNow() const { return m_rt; }
    bool raysOn() const { return m_rt.any(); }
    // The nearer cascades are not needed when the sun is traced: the last one is
    // stretched over the whole range, for glass and rain, and is the only one drawn.
    int  firstCascade() const { return m_rt.sun ? kShadowCascades - 1 : 0; }
    // Between the two, draw everything solid as in the scene pass, before the
    // depth prepass and wherever it stands: behind the camera too. A module that
    // draws with a program of its own adds itself with addRay().
    bool beginRays(const Vec3& eye);
    void endRays();
    void addRay(const gpu::RayDraw& d) { m_rayScene.add(d); }
    uint32_t rayTexture(gpu::View* v) { return v ? m_rayScene.texture(v->tex) : ~0u; }
    // Whose skinned meshes come next: one structure is kept to a person.
    void setRayOwner(uint64_t id) { m_rayOwner = id; }
    const gpu::RayStats& rayStats() const { return m_rayScene.stats(); }
    uint64_t rayTargetBytes() const { return m_rtfx.bytes(); }

    // Runs the HDR chain into the back buffer, then flips. dt drives the eye
    // adaptation, the one part of the renderer with state in time.
    void present(bool vsync, float dt);
    // The last frame again with a fresh overlay: a menu over a stopped world.
    void presentHeld(bool vsync, float dt) { m_postfx.holdFrame(); present(vsync, dt); }

    // Anything that has to be drawn on the finished image rather than in the
    // scene - the dev panel - hooks in here. It runs between the tone mapper
    // and the flip, on the back buffer, so it is not exposed, bloomed, blurred
    // by the depth of field or smeared by TAA, and it does land in a
    // screenshot, because a screenshot is read back from that same buffer.
    // The renderer knows nothing about what draws: one function pointer. The
    // finished image is already bound as the render target when it is called,
    // so the hook names no API object at all.
    using OverlayFn = void (*)(void* user, int width, int height);
    void setOverlay(OverlayFn fn, void* user) { m_overlayFn = fn; m_overlayUser = user; }
    // A frame that is only the overlay: menus and loading, before there is a scene.
    void presentOverlay(bool vsync);
    // On: what is drawn next lies ON a surface (a pane in its wall, paint on a
    // deck) and is pulled a few steps of depth nearer, so distance cannot make
    // the two fight.
    void setDecal(bool on, float slope = -0.5f);
    // Dirt lying over what is already drawn (world/NyGrime.h): multiplies the picture, writes
    // no depth. `amount` 0 leaves everything clean, 1 is as it was laid.
    void drawGrime(const std::vector<const GpuMesh*>& sheets, float amount);

    // Where the .hlsl files were found, for a pass that compiles its own.
    const std::wstring& shaderDir() const { return m_shaderDir; }

    // ---- modules with shaders of their own ----
    // -1 on failure, with lastError.
    int  registerProgram(const ShaderProgramDesc& desc);
    // Puts the program's shaders for the pass being recorded on the device.
    // False when it has none there. What follows is the module's own business:
    // buffers, textures t10-t19, samplers s4 and s5, constants b9 and b11, the
    // draw. endProgram() afterwards puts the pass's raster state back.
    bool bindProgram(int program);
    void endProgram();

    RenderPass pass() const { return m_pass; }
    // Could a sphere, or a box, be seen in the pass being recorded? In a shadow
    // cascade nothing behind the light is dropped, and what is smaller than a
    // texel is: it would be one flickering dot.
    bool visible(const Vec3& center, float radius) const;
    bool visibleBox(const Vec3& mn, const Vec3& mx) const;
    // World size of a shadow texel, 0 in the camera passes.
    float passTexel() const { return m_passTexel; }
    int   shadowCascade() const { return m_passCascade; }     // in the Shadow pass

    const GpuProfiler& profiler() const { return m_profiler; }

    // ---- geometry ----
    GpuMesh createSkinMesh(const std::vector<SkinVertex>& verts, const std::vector<uint32_t>& idx);
    GpuMesh createSimpleMesh(const std::vector<SimpleVertex>& verts, const std::vector<uint32_t>& idx);
    // Several meshes in one pair of buffers: each can be drawn on its own, and in a pass that asks for no
    // material all of them at once as the mesh returned. The empty ones stay empty.
    struct SimplePiece { const std::vector<SimpleVertex>* verts; const std::vector<uint32_t>* idx; GpuMesh* to; };
    GpuMesh createSimplePieces(const std::vector<SimplePiece>& pieces);
    // What the two above had to turn round so far (MeshOrient.h): triangles
    // whose generator wound them against their own normals.
    // A mesh the CPU rewrites - a dented car body, a physics viewer's beams.
    // Creates the buffers on first use, grows them when the data outgrows
    // them, and uploads both. Turned to the winding rule like the others.
    void updateDynamicMesh(GpuMesh& mesh, const std::vector<SimpleVertex>& verts,
                           const std::vector<uint32_t>& idx);
    uint32_t orientedTriangles() const { return m_orient.triangles; }
    uint32_t orientFlipped() const { return m_orient.flipped; }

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

    // `hands`: how the fingers are bent (anim/Hands.h). Without it they hang open.
    void setBones(const Mat4* bones, int count, const HairPose* hair = nullptr,
                  const HandPalette* hands = nullptr, const FacePose* face = nullptr,
                  const float* bodyWet = nullptr,      // 8 numbers, game/WetBody.h; null = as wet as the street
                  const FleshPose* flesh = nullptr, const SkinLook* skin = nullptr, const MusclePose* muscle = nullptr);
    // For who draws other people's poses (StreetPeople): one bone of the palette set last is
    // changed by `first` in the bind pose, and the face is put on. Then the palette is sent again.
    void amendBones(int bone, const Mat4& first, const FacePose* face);
    // drawSkinned colours with a registered program until this is called with -1; depth stays as it is.
    void useSkinProgram(int program) { m_skinProgram = program; }
    // The same constants with nothing but a face in them, for a compute pass that moves what stands on it (StrandHair).
    bool facePose(const FacePose* face, gpu::Device::Transient& at, uint32_t& bytes);
    void drawSkinned(const GpuMesh& mesh, const Vec3& tint, bool shadowPass,
                     const Vec3* skin = nullptr);   // skin: complexion of the bare skin on a dyed body
    void drawStatic(const GpuMesh& mesh, const Mat4& world, const Vec3& tint, bool shadowPass,
                    float gridAmount = 0.0f);
    void drawGround(const GpuMesh& mesh);

    // The sea surface. Transparent, drawn after everything opaque and NOT part
    // of the depth prepass: the water shader reads the prepass depth to find out
    // how much water the light had to travel through, which it could not do if
    // it had written itself over the sea bed first. The mesh is a grid centred
    // on the origin; it is moved onto the camera here, snapped so the vertices
    // do not crawl.
    void drawWater(const GpuMesh& mesh, const Vec3& camPos, float gridStep, float cellGrowth = 0.28f);

    // ---- panes you can see through -------------------------------------------
    // Queued with the object they belong to and drawn by flushGlass() after
    // everything opaque, far to near, so that what is behind them is there.
    void queueGlass(const GpuMesh& mesh, const Mat4& world);
    void flushGlass(const Vec3& eye);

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

    // The device, for the few things outside src/render that make GPU
    // resources of their own (SurfaceTexture::load, SurfaceArray::init,
    // DevUI::init). Both are the same object; two names keep the old calls.
    gpu::Device* device()  { return &m_gpu; }
    gpu::Device* context() { return &m_gpu; }
    // Validation layer messages since init (with -vkvalidate), for scripted runs.
    int validationMessages() const { return m_gpu.validationMessages(); }
    const std::string&   lastError() const { return m_lastError; }

private:
    using Program = GpuProgram;

    bool findShaderDir();
    void fillSurfaceConstants(float out[4]) const;
    void fillSliceConstants(float out[(int)Detail::Count][4]) const;
    void bindSurface();

    struct ModuleProgram {
        std::wstring file;
        std::string vsScene, psScene, vsPrepass, psPrepass, vsShadow, psShadow;
        std::vector<gpu::VertexElement> layout;
        std::vector<std::string> semantics;      // what the layout's names point at
        bool twoSided = false;
        Program scene, prepass, shadow;
    };
    bool compileModule(ModuleProgram& m);
    void beginPass(RenderPass p, GpuPass timer, const Mat4& viewProj, float texel);
    void uploadLights();
    void bindTracedLight();
    bool startRays();
    void addStaticRay(const GpuMesh& mesh, const Mat4& world, const Vec3& tint);
    void addSkinnedRay(const GpuMesh& mesh, const Vec3& tint);
    std::vector<ModuleProgram> m_modules;
    RenderPass  m_pass = RenderPass::None;
    float       m_planes[6][4] = {};
    int         m_planeCount = 0;
    float       m_passTexel = 0.0f;
    int         m_passCascade = 0;
    Mat4        m_frameViewProj = Mat4::identity();
    GpuProfiler m_profiler;

    HWND m_hwnd = nullptr;
    int  m_width = 0, m_height = 0;

    // Owns the HDR scene target, the bloom pyramid and the exposure state.
    PostFX m_postfx;

    // Owns the captured sky environment. Rebuilt from the frame and weather
    // constants, so it is refreshed at the top of the shadow pass - the first
    // point in the frame where both are already uploaded.
    IBL        m_ibl;
    SkyState   m_skyState;
    Material   m_material;
    Mat4       m_passViewProj, m_cameraViewProj;
    struct GlassPane { const GpuMesh* mesh; Mat4 world; };
    std::vector<GlassPane> m_glass;
    const SurfaceTexture* m_surface = nullptr;
    const SurfaceArray*   m_surfaceArray = nullptr;
    Mat4       m_prevViewProj = Mat4::identity();
    PunctualLight m_lights[kMaxLights];
    int           m_lightCount = 0;
    DetailMaps m_detail;

    // Depth prepass, ambient occlusion and contact shadows.
    SSAO m_ssao;
    bool m_prepassActive = false;   // overrides the program choice while drawing
    bool m_prepassDone   = false;   // tells the scene pass the depth is already there

    ShadowCascades m_cascades;

    RtSettings    m_rtWanted, m_rt;
    RtEffects     m_rtfx;
    RtCamera      m_rtCam = {};
    gpu::RayScene m_rayScene;
    bool          m_raysBroken = false;     // said once, not every frame
    bool          m_raysBuilt = false;      // this frame
    Vec3          m_rayEye;
    uint64_t      m_rayOwner = 0;
    uint32_t      m_rayPose = 0;
    float         m_night = 0.0f;
    gpu::Texture* m_streetWater = nullptr;               // world/StreetWater owns it
    std::vector<uint8_t> m_frameBytes, m_weatherBytes;   // b0 and b3, for the compute passes

    Program m_progVehicle;
    Program m_progSkin, m_progGround, m_progGrime, m_progShadowSkin, m_progShadowStatic, m_progLine, m_progSky, m_progLampHaze;
    Program m_progWater;
    Program m_progPrepassSkin, m_progPrepassStatic;
    Program m_progParticle;

    WaterConstants m_water;

    // Spot shadow atlas: one texture, one tile per shadowed light.
    Mat4  m_spotViewProj[kMaxSpotShadows];
    float m_spotAtlas[kMaxSpotShadows][4];   // uv offset, uv scale
    int   m_spotLightIndex[kMaxSpotShadows] = {};
    int   m_spotShadowCount = 0;

    // Point shadow cube array: one slice of six faces per shadowed lamp.
    Mat4  m_pointViewProj[kMaxPointShadows * 6];
    float m_pointNearFar[kMaxPointShadows][2] = {};
    int   m_pointLightIndex[kMaxPointShadows] = {};
    int   m_pointShadowCount = 0;
    bool  m_pointShadowsOn = true;

    struct { uint32_t triangles = 0, flipped = 0, unclear = 0, badIndex = 0;
             template <class R> void add(const R& r) { triangles += r.triangles; flipped += r.flipped;
                                                       unclear += r.unclear; badIndex += r.badIndex; } } m_orient;

    OverlayFn m_overlayFn = nullptr;
    void*     m_overlayUser = nullptr;

    std::vector<LineVertex> m_lines;
    std::wstring m_shaderDir;
    std::string  m_lastError;
    bool m_wireframe = false;

    bool compileProgram(const wchar_t* file, const char* vsEntry, const char* psEntry,
                        const gpu::VertexElement* layout, uint32_t layoutCount, Program& out);
    bool createDepth();
    // The rasterizer states D3D had as objects, as the device's plain structs.
    void setSolid();                 // back faces culled, or wireframe
    void setNoCull();                // no culling, or wireframe
    void setShadowRaster();          // no culling, depth bias for the shadow maps
    void drawMesh(const GpuMesh& mesh, const Program& p);

    gpu::Device m_gpu;
    bool        m_validation = false;
    gpu::Texture* m_depthTex = nullptr;     // shares the HDR target's sample count
    gpu::Texture* m_irisTex = nullptr;
    gpu::Texture* m_shadowTex = nullptr;    // one layer per cascade
    gpu::Texture* m_spotTex = nullptr;      // the atlas
    gpu::Texture* m_pointTex = nullptr;     // cube array, six layers per lamp
    gpu::Texture* m_noLightTex = nullptr;   // what t6 holds without rays: the shaders want an array
    gpu::ConstantBuffer* m_cbFrame = nullptr;
    gpu::ConstantBuffer* m_cbObject = nullptr;
    gpu::ConstantBuffer* m_cbBones = nullptr;
    std::vector<uint8_t> m_lastBones;            // what m_cbBones holds, for amendBones
    int m_skinProgram = -1;
    gpu::ConstantBuffer* m_cbWeather = nullptr;
    gpu::ConstantBuffer* m_cbWater = nullptr;
    gpu::ConstantBuffer* m_cbShadowPass = nullptr;
    gpu::ConstantBuffer* m_cbLights = nullptr;
    gpu::Sampler* m_sampShadow = nullptr;
    gpu::Sampler* m_sampShadowPoint = nullptr;   // raw depth, for the blocker search
    gpu::Sampler* m_sampDetail = nullptr;        // anisotropic, wrapping
};

} // namespace pm
