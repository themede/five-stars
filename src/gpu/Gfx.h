// =============================================================================
//  Gfx.h - the renderer's device on top of Vk.h: resources, frames, state.
//
//  The renderer was written against an immediate context: set a render target,
//  bind a texture to slot t5, a constant buffer to b1, draw. That shape is kept,
//  because it is what every pass in src/render is written in, and Vulkan does
//  the work underneath:
//
//  * Slots. b0..b11 are dynamic uniform buffers in descriptor set 0, pointing
//    into a per-frame ring; t0..t20 and s0..s5 are push descriptors in set 1.
//    Shaders keep their HLSL registers - the compiler maps register to binding
//    (see shaderArgs()). Vertex and pixel stage share one table, as the engine
//    never binds two different things to the same register in the two stages.
//  * Pipelines are built on first use from the state in force at the draw
//    (program, blend, fill mode, attachment formats, sample count) and cached.
//    Everything else - cull, depth test, bias, topology, viewport, vertex
//    stride - is dynamic state, so it costs no pipeline.
//  * Layouts and hazards are tracked per mip and layer of every texture, and
//    barriers are issued where a texture changes use. A render pass is opened
//    lazily at the first draw after the targets change, with clears folded
//    into its load operations.
//  * Two frames in flight. Constant buffers, transient vertices and staging
//    data come out of a ring per frame; uploads go in a command buffer that is
//    submitted ahead of the frame's own. Released objects are destroyed once
//    the GPU is past every frame that could still use them.
//  * Unbound texture slots read a 1x1 stand-in of the right type and read
//    zero, as an unbound D3D slot did.
// =============================================================================
#pragma once
#include "Vk.h"
#include "LoadGuard.h"
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <unordered_set>

namespace pm { namespace gpu {

constexpr int kCBSlots   = 12;       // b0..b11
// b1 (the object) and b2 (the bones) change with nearly every draw, so they
// live in a set of their own, set 2: a draw rebinds two offsets rather than
// twelve, and set 0 - everything else, which changes once a pass - stays bound.
constexpr int kDrawCBFirst = 1, kDrawCBCount = 2;
inline bool isDrawCB(int slot) { return slot >= kDrawCBFirst && slot < kDrawCBFirst + kDrawCBCount; }
constexpr int kTexSlots  = 21;       // t0..t20 (CMakeLists.txt binds the same)
constexpr int kSampSlots = 6;        // s0..s5
constexpr int kMaxTargets = 4;
constexpr uint32_t kCBRange = 8192;  // largest cbuffer a shader may declare
constexpr int kFrames = 2;

// The dxc arguments that put HLSL registers where the layout above expects
// them, plus the SPIR-V target. CMakeLists.txt passes the same set.
std::vector<std::wstring> shaderArgs();

class Device;

// ---------------------------------------------------------------- memory ---
// Bytes summed over device-local heaps. These may be shared with the CPU on
// integrated GPUs. Allocator totals include free space inside retained blocks.
struct MemoryStats {
    uint64_t localCapacity = 0;
    uint64_t localAllocated = 0, localPeak = 0;  // blocks owned by this Device since init
    bool hasBudget = false;
    uint64_t localUsage = 0, localBudget = 0;    // driver estimates for the process, only if hasBudget
    uint64_t vertices = 0, indices = 0, accels = 0, pictures = 0, targets = 0, rings = 0;    // what is alive, by kind
};

struct Allocation {
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkDeviceSize offset = 0, size = 0;
    void* map = nullptr;
    int block = -1;
};

// --------------------------------------------------------------- textures ---
enum Usage : uint32_t {
    UsageSampled = 1u << 0,
    UsageColor   = 1u << 1,     // render target
    UsageDepth   = 1u << 2,     // depth target
    UsageStorage = 1u << 3,
};

struct TextureDesc {
    uint32_t width = 1, height = 1, layers = 1;
    uint32_t mips = 1;          // 0 = the full chain down to 1x1
    uint32_t samples = 1;
    VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    uint32_t usage = UsageSampled;
    bool     cube = false;      // layers come in sixes and can be seen as cubes
};

class Texture;
struct View {
    Texture* tex = nullptr;
    VkImageView handle = VK_NULL_HANDLE;
    VkImageViewType type = VK_IMAGE_VIEW_TYPE_2D;
    uint32_t baseMip = 0, mipCount = 1, baseLayer = 0, layerCount = 1;
};

class Texture {
public:
    const TextureDesc& desc() const { return m_desc; }
    VkImage image() const { return m_image; }
    uint32_t width(uint32_t mip = 0) const { uint32_t w = m_desc.width >> mip; return w ? w : 1; }
    uint32_t height(uint32_t mip = 0) const { uint32_t h = m_desc.height >> mip; return h ? h : 1; }
    // The whole texture as a shader sees it: 2D, 2D array, cube, cube array or
    // multisampled 2D, all mips and layers.
    View* srv();
    // One mip of one layer, for rendering into or reading alone.
    View* target(uint32_t mip = 0, uint32_t layer = 0);
    // Any other window onto it. Views live as long as the texture.
    View* view(VkImageViewType type, uint32_t baseMip, uint32_t mips, uint32_t baseLayer, uint32_t layers);
    void release();
    uint64_t uid() const { return m_uid; }
private:
    friend class Device;
    uint64_t m_uid = 0;
    struct Sub { VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; VkPipelineStageFlags2 stage = 0; VkAccessFlags2 access = 0; bool written = false; };
    Device* m_dev = nullptr;
    TextureDesc m_desc;
    VkImage m_image = VK_NULL_HANDLE;
    Allocation m_alloc;
    VkImageAspectFlags m_aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    std::vector<Sub> m_sub;           // [layer * mips + mip]
    std::vector<View*> m_views;
    View* m_srv = nullptr;
    bool m_external = false;          // a swapchain image: not ours to free
};

// ---------------------------------------------------------------- buffers ---
enum BufferUsage : uint32_t { BufVertex = 1u << 0, BufIndex = 1u << 1, BufReadback = 1u << 2,
                              BufStorage = 1u << 3,       // shaders reach it by address (rays only)
                              BufAccel = 1u << 4 };       // holds an acceleration structure (rays only)

class DeviceBuffer {
public:
    VkBuffer handle() const { return m_buf; }
    VkDeviceSize size() const { return m_size; }
    // Never reused, unlike the pointer; and how often the contents were rewritten.
    uint64_t uid() const { return m_uid; }
    uint32_t version() const { return m_version; }
    VkAccelerationStructureKHR accel() const { return m_accel; }
    uint64_t accelAddress() const { return m_accelAddr; }
    // Host readable copies only (BufReadback): what the GPU last wrote.
    bool read(void* dst, size_t bytes, size_t offset = 0);
    void release();
private:
    friend class Device;
    Device* m_dev = nullptr;
    VkBuffer m_buf = VK_NULL_HANDLE;
    Allocation m_alloc;
    VkDeviceSize m_size = 0;
    uint32_t m_usage = 0;
    uint64_t m_uid = 0, m_addr = 0, m_accelAddr = 0;
    uint32_t m_version = 0;
    VkAccelerationStructureKHR m_accel = VK_NULL_HANDLE;    // lives and dies with the buffer
    bool m_bound = false;             // has been bound for drawing: later updates go in order with draws
};

// ------------------------------------------------------- constant buffers ---
// CPU side contents, copied into the frame's ring at the first draw that reads
// them after a change. Contents persist across frames like a D3D buffer's did.
class ConstantBuffer {
public:
    void update(const void* data, size_t bytes);
    uint32_t size() const { return (uint32_t)m_data.size(); }
    void release();
private:
    friend class Device;
    Device* m_dev = nullptr;
    std::vector<uint8_t> m_data;
    uint64_t m_frame = ~0ull;     // frame whose ring holds the current copy
    int      m_chunk = -1;
    uint32_t m_offset = 0;
    uint32_t m_ringBytes = 0;     // size of that copy (zero padded to what the shader reads)
    bool     m_dirty = true;
};

// --------------------------------------------------------------- samplers ---
struct SamplerDesc {
    VkFilter filter = VK_FILTER_LINEAR;                       // min and mag
    VkSamplerMipmapMode mip = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    VkSamplerAddressMode address = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    float anisotropy = 0.0f;                                  // 0 = off
    bool  compare = false;
    VkCompareOp compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    VkBorderColor border = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    float mipBias = 0.0f;                                     // kept to sixteenths
    float maxLod = 32.0f;                                     // kept to eighths; 32 = no limit
};
struct Sampler { VkSampler handle = VK_NULL_HANDLE; };

// --------------------------------------------------------------- programs ---
// One vertex input element, named by its HLSL semantic so the layout is matched
// to the shader by meaning, as D3D did, rather than by location.
struct VertexElement {
    const char* semantic;
    uint32_t    index;
    VkFormat    format;
    uint32_t    offset;
    bool        perInstance = false;
    uint32_t    stream = 0;       // 1 = setInstanceData / setInstanceBuffer
};

class Program {
public:
    uint32_t id() const { return m_id; }
    void release();
private:
    friend class Device;
    Device* m_dev = nullptr;
    uint32_t m_id = 0;
    VkShaderModule m_vs = VK_NULL_HANDLE, m_ps = VK_NULL_HANDLE;
    std::string m_vsEntry, m_psEntry;
    std::vector<VkVertexInputAttributeDescription> m_attrs;
    VkVertexInputRate m_rate[2] = { VK_VERTEX_INPUT_RATE_VERTEX, VK_VERTEX_INPUT_RATE_VERTEX };   // per stream
    uint32_t m_streams = 0;       // bit field of the streams the shader reads
    uint32_t m_cbMask = 0, m_texMask = 0, m_sampMask = 0;
    uint32_t m_cbBytes[kCBSlots] = {};
    VkImageViewType m_texType[kTexSlots] = {};
    bool m_texMS[kTexSlots] = {};
    bool m_usesRays = false;      // reads descriptor set 3 (HLSL space1)
};

// ------------------------------------------------------------------ state ---
enum class Blend : uint8_t { Opaque, Alpha, Additive, AlphaUI, Multiply, Count };
enum class Topology : uint8_t { Triangles, TriangleStrip, Lines };

struct RasterState {
    VkPolygonMode fill = VK_POLYGON_MODE_FILL;
    VkCullModeFlags cull = VK_CULL_MODE_BACK_BIT;
    float depthBias = 0.0f, slopeBias = 0.0f, biasClamp = 0.0f;
};
struct DepthState {
    bool test = true, write = true;
    VkCompareOp func = VK_COMPARE_OP_LESS_OR_EQUAL;
};

// ----------------------------------------------------------------- device ---
class Device {
public:
    struct Desc {
        bool validation = false;
        NativeWindow window;        // null window: headless, no swapchain
        int width = 1280, height = 720;
    };
    bool init(const Desc& d);
    void shutdown();
    ~Device() { shutdown(); }

    Context& vk() { return m_ctx; }
    const std::string& lastError() const { return m_err; }
    int validationMessages() const { return m_ctx.validationMessages(); }
    double lastGpuMs() const { return m_prof.lastGpuMs; }    // with PM_GFX_PROFILE=1: the newest frame that has come back
    MemoryStats memoryStats(bool kinds = false) const;     // `kinds`: and what it is spent on
    uint32_t maxSamples(VkFormat color) const;
    bool formatRenders(VkFormat f) const;

    // ---- resources ----
    // `data`, if given, holds mip 0 of every layer, tightly packed rows, one
    // pointer per layer; `genMips` then fills the rest of the chain.
    Texture* createTexture(const TextureDesc& d, const void* const* data = nullptr, bool genMips = false);
    // The same with every mip given, for block compressed sets and mips made
    // by a filter of their own: data[layer * mips + mip], tightly packed.
    Texture* createTextureMips(const TextureDesc& d, const void* const* data);
    DeviceBuffer*  createBuffer(VkDeviceSize bytes, uint32_t usage, const void* data = nullptr);
    void     updateBuffer(DeviceBuffer* b, const void* data, VkDeviceSize bytes);
    // Mip 0 of one layer, tightly packed rows, in order with the draws around it.
    void     updateTexture(Texture* t, uint32_t layer, const void* data);
    // The same for a rectangle of it.
    void     updateTexture(Texture* t, uint32_t layer, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void* data);
    ConstantBuffer* createConstantBuffer(uint32_t bytes);
    Sampler* sampler(const SamplerDesc& d);         // cached, owned by the device
    Program* createProgram(const std::vector<uint32_t>& vs, const char* vsEntry,
                           const std::vector<uint32_t>& ps, const char* psEntry,
                           const VertexElement* layout, uint32_t count, std::string& error);

    // ---- frame ----
    // The window's size changed (or the swapchain must be rebuilt).
    void resize(int width, int height);
    // Ends the frame: the back buffer goes to the window and the frame is
    // submitted. Recording the next frame starts with the next call that records.
    void present(bool vsync);
    // Submits what is recorded and waits for the GPU to finish it.
    void flush();
    // The image present() puts on screen. RGBA8, single sampled, the size of the window.
    Texture* backbuffer() { return m_backbuffer; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    uint64_t frameNumber() const { return m_frame; }
    int frameSlot() const { return (int)(m_frame % kFrames); }

    // ---- state, in the immediate context's terms ----
    void setRenderTargets(View* const* colors, int count, View* depth);
    void clearColor(View* v, const float rgba[4]);
    void clearDepth(View* v, float depth);
    void setViewport(float x, float y, float w, float h);
    void setRaster(const RasterState& r) {
        if (r.fill != m_raster.fill) m_pipeDirty = true;
        if (r.cull != m_raster.cull || r.depthBias != m_raster.depthBias || r.slopeBias != m_raster.slopeBias || r.biasClamp != m_raster.biasClamp) m_dynDirty = true;
        m_raster = r;
    }
    void setDepth(const DepthState& d) {
        if (d.test != m_depthState.test || d.write != m_depthState.write || d.func != m_depthState.func) m_dynDirty = true;
        m_depthState = d;
    }
    void setBlend(Blend b) { if (b != m_blend) m_pipeDirty = true; m_blend = b; }
    void setTopology(Topology t) { if (t != m_topology) { m_pipeDirty = true; m_dynDirty = true; } m_topology = t; }
    void setProgram(const Program* p) { if (p != m_program) m_pipeDirty = true; m_program = p; }
    void setVertexBuffer(DeviceBuffer* b, uint32_t stride, uint32_t offset = 0);
    // Vertices that live for this draw only, out of the frame's ring.
    void setVertexData(const void* data, size_t bytes, uint32_t stride);
    void setIndexBuffer(DeviceBuffer* b);
    // The second vertex stream, read by the elements with stream = 1: out of
    // the frame's ring, or from a buffer that stays.
    void setInstanceData(const void* data, size_t bytes, uint32_t stride);
    void setInstanceBuffer(DeviceBuffer* b, uint32_t stride, uint32_t offset = 0);
    void setCB(int slot, ConstantBuffer* cb);
    void setTexture(int slot, View* v);
    void clearTextures(int first, int count) { for (int i = 0; i < count; ++i) setTexture(first + i, nullptr); }
    void setSampler(int slot, Sampler* s);

    void draw(uint32_t vertices, uint32_t first = 0);
    void drawIndexed(uint32_t indices, uint32_t first = 0, int32_t baseVertex = 0);
    void drawInstanced(uint32_t vertices, uint32_t instances, uint32_t firstInstance = 0);
    void drawIndexedInstanced(uint32_t indices, uint32_t instances, uint32_t first = 0, int32_t baseVertex = 0,
                              uint32_t firstInstance = 0);

    // ---- GPU time of parts of a frame (render/GpuProfiler.h) ----
    // Writes a timestamp once everything recorded so far has finished. False
    // when timestamps are off or this frame has used all of its kStamps.
    static const uint32_t kStamps = 96;
    bool enableStamps();
    bool stamp();
    // The stamps of the last frame that has come back, in nanoseconds. Never
    // waits: false when nothing new is there. `frame` says which frame.
    bool readStamps(uint64_t& frame, std::vector<double>& ns);

    // Box filters mip 0 of every layer down the chain, on the GPU.
    void generateMips(Texture* t);
    // One mip of one layer into a host readable buffer, in this frame.
    void copyToBuffer(Texture* t, uint32_t mip, uint32_t layer, DeviceBuffer* dst);
    // Waits for the GPU, then reads a single sampled RGBA8 texture's mip 0.
    bool readPixels(Texture* t, std::vector<uint8_t>& rgba);

    // ---- ray tracing (gpu/RayScene.h does the work) ----
    // Shaders see the ray scene as HLSL register space1, which is descriptor
    // set 3: t0 the top level structure, t1 the instance records, t2 every
    // texture a ray may hit, s0 their sampler. The set exists only on a GPU
    // with ray queries; a program that reads it draws nothing until a set is
    // given for the frame, and the set is forgotten when the frame ends.
    static constexpr uint32_t kRayTextures = 1024;
    bool hasRays() const { return m_set3 != VK_NULL_HANDLE; }
    VkDescriptorSetLayout raySetLayout() const { return m_set3; }
    void setRaySet(VkDescriptorSet s) { m_raySet = s; m_boundRaySet = VK_NULL_HANDLE; }
    // While on, a buffer rewritten in mid frame also waits for rays that read it.
    void setRaysActive(bool on) { m_raysActive = on; }
    // While on, draws are dropped: the ray scene is gathered by walking the
    // same code that draws it.
    void setMuted(bool on) { m_muted = on; }
    // The frame's command buffer outside any render pass, for builds and dispatches.
    VkCommandBuffer frameCmd() { ensureFrame(); endRendering(); return m_frames[frameSlot()].cmd; }
    uint64_t address(DeviceBuffer* b) { if (!b) return 0; b->m_bound = true; return b->m_addr; }
    struct Transient { VkBuffer buf = VK_NULL_HANDLE; VkDeviceSize offset = 0; void* ptr = nullptr; uint64_t address = 0; };
    bool transient(VkDeviceSize bytes, VkDeviceSize align, Transient& out);
    DeviceBuffer* createAccel(VkAccelerationStructureTypeKHR type, VkDeviceSize bytes);
    // Makes sure a texture can be sampled by rays this frame.
    void useForRays(Texture* t);

    // ---- internals the resource classes call ----
    void destroyLater(Texture* t);
    void destroyLater(DeviceBuffer* b);
    void destroyLater(Program* p);
    void destroyLater(ConstantBuffer* c);
    VkImageView makeView(Texture* t, VkImageViewType type, uint32_t baseMip, uint32_t mips, uint32_t baseLayer, uint32_t layers);

private:
    // ---- memory ----
    struct Block { VkDeviceMemory mem = VK_NULL_HANDLE; VkDeviceSize size = 0; void* map = nullptr;
                   uint32_t type = 0; bool linear = false, dedicated = false; std::map<VkDeviceSize, VkDeviceSize> free; };
    bool allocate(const VkMemoryRequirements& r, VkMemoryPropertyFlags want, bool linear, Allocation& out);
    void freeAllocation(Allocation& a);
    std::vector<Block> m_blocks;
    VkDeviceSize m_localAllocated = 0, m_localPeak = 0;

    // ---- ring ----
    struct Chunk { VkBuffer buf = VK_NULL_HANDLE; Allocation alloc; VkDeviceSize size = 0; VkDescriptorSet set = VK_NULL_HANDLE, set2 = VK_NULL_HANDLE; uint64_t address = 0; };
    struct Frame {
        VkCommandPool pool = VK_NULL_HANDLE;
        VkCommandBuffer cmd = VK_NULL_HANDLE, upload = VK_NULL_HANDLE;
        bool uploadOpen = false;
        VkFence fence = VK_NULL_HANDLE;
        VkSemaphore acquired = VK_NULL_HANDLE;
        std::vector<int> chunks;     // ring chunks this frame writes, first is its own
        int chunk = 0;               // index into chunks being filled
        VkDeviceSize offset = 0;
    };
    bool ringAlloc(VkDeviceSize bytes, VkDeviceSize align, int& chunk, VkDeviceSize& offset, void*& ptr);
    int  newChunk(VkDeviceSize size);
    std::vector<Chunk> m_chunks;
    std::vector<int> m_freeChunks;
    Frame m_frames[kFrames];

    // ---- frame flow ----
    void ensureFrame();
    VkCommandBuffer uploadCmd();
    void endFrameAndSubmit(bool present, bool vsync);
    void resetCmdState();
    void collect(uint64_t completedFrame);

    // ---- swapchain ----
    bool createSwapchain(bool vsync);
    void destroySwapchain();
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> m_swapImages;
    std::vector<VkSemaphore> m_swapDone;
    VkFormat m_swapFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D m_swapExtent = { 0, 0 };
    bool m_swapVsync = true, m_swapStale = false;

    // ---- tracking ----
    void use(VkCommandBuffer cmd, Texture* t, uint32_t baseMip, uint32_t mips, uint32_t baseLayer, uint32_t layers,
             VkImageLayout layout, VkPipelineStageFlags2 stage, VkAccessFlags2 access, bool write);
    void flushBarriers(VkCommandBuffer cmd);
    std::vector<VkImageMemoryBarrier2> m_barriers;
    void beginRendering();
    void endRendering();
    bool prepareDraw();
    VkPipeline pipeline();
    View* resolveTexture(int slot, VkImageViewType want, bool ms);
    void recordMips(VkCommandBuffer cmd, Texture* t);

    // ---- objects ----
    Context m_ctx;
    std::string m_err;
    bool m_ready = false;
    int m_width = 0, m_height = 0;
    VkDescriptorSetLayout m_set0 = VK_NULL_HANDLE, m_set1 = VK_NULL_HANDLE, m_set2 = VK_NULL_HANDLE, m_set3 = VK_NULL_HANDLE;
    VkDescriptorSet m_raySet = VK_NULL_HANDLE, m_boundRaySet = VK_NULL_HANDLE;
    bool m_raysActive = false, m_muted = false;
    uint64_t m_nextUid = 1;
    VkPipelineLayout m_layout = VK_NULL_HANDLE;
    VkDescriptorPool m_pool = VK_NULL_HANDLE;
    VkPipelineCache m_cache = VK_NULL_HANDLE;
    std::unordered_map<uint64_t, Sampler*> m_samplers;
    struct PipeKey { uint32_t program; uint32_t bits; VkFormat color[kMaxTargets]; VkFormat depth;
                     bool operator==(const PipeKey& o) const; };
    struct PipeHash { size_t operator()(const PipeKey& k) const; };
    std::unordered_map<PipeKey, VkPipeline, PipeHash> m_pipes;
    uint32_t m_nextProgramId = 1;
    Texture* m_backbuffer = nullptr;
    Texture* m_dummy2D = nullptr;      // RGBA8 zero
    Texture* m_dummyArray = nullptr;   // D32 zero, so a comparison sampler is valid on it
    Texture* m_dummyCube = nullptr;
    Texture* m_dummyCubeArray = nullptr;
    Texture* m_dummyMS = nullptr;
    Sampler* m_dummySampler = nullptr;
    VkDeviceSize m_uboAlign = 256;

    // deferred destruction, stamped with the frame that may still use it
    struct Dead { uint64_t frame; Texture* tex; DeviceBuffer* buf; Program* prog; ConstantBuffer* cb; };
    std::vector<Dead> m_dead;
    void destroyNow(const Dead& d);
    // Everything alive, so that shutdown can free what its owner never released
    // (the validation layer reports each leak as an error). The C++ objects are
    // then left behind with no device, which makes a late release() harmless.
    std::unordered_set<Texture*> m_liveTex;
    std::unordered_set<DeviceBuffer*> m_liveBuf;
    std::unordered_set<Program*> m_liveProg;
    std::unordered_set<ConstantBuffer*> m_liveCB;

    // ---- PM_GFX_PROFILE=1: where a frame goes, written to gfx_profile.txt ----
    // CPU time blocked in the device, GPU time between two timestamps around
    // the frame's command buffer, and per frame counts of the work recorded.
    // The first 120 frames (pipelines being made) are not counted.
    struct Profile {
        bool on = false;
        uint64_t frames = 0, gpuFrames = 0;
        double frameMs = 0, waitMs = 0, acquireMs = 0, submitMs = 0, presentMs = 0, gpuMs = 0, last = 0, lastGpuMs = 0;
        uint64_t draws = 0, pipes = 0, pushes = 0, barrierCalls = 0, barriers = 0, passes = 0, pipeCreates = 0;
        VkQueryPool pool = VK_NULL_HANDLE;
        bool stamped[kFrames] = {};
    } m_prof;
    void writeProfile();
    LoadGuard m_load;   // keeps a development build off the last 30% of the card

    struct Stamps {
        VkQueryPool pool = VK_NULL_HANDLE;
        uint32_t count[kFrames] = {};
        uint64_t frame = 0;
        std::vector<double> ns;
        bool fresh = false;
    } m_stamps;

    // ---- what the last draw found, so the next one need not look again ----
    // Thirteen thousand draws a frame mostly repeat the previous one's textures
    // and pipeline. Every layout or write transition bumps the epoch; while it
    // stands, a slot holding the same view as before is already in the state a
    // read wants, and the pipeline only changes when one of its inputs did.
    uint64_t m_layoutEpoch = 1, m_rdEpoch = 0;   // 0: nothing remembered
    uint32_t m_rdProg = 0;
    View* m_rdIn[kTexSlots] = {};
    View* m_rdOut[kTexSlots] = {};
    bool m_pipeDirty = true;

    // ---- frame and recording state ----
    uint64_t m_frame = 0;
    bool m_frameOpen = false;
    VkDeviceSize m_stagingBytes = 0;   // uploaded this frame, to flush huge loads early

    // logical state (persists across frames, like a D3D context's)
    View* m_rt[kMaxTargets] = {};
    int   m_rtCount = 0;
    View* m_ds = nullptr;
    bool  m_clearPending[kMaxTargets + 1] = {};
    VkClearValue m_clearValue[kMaxTargets + 1] = {};
    VkViewport m_viewport = {};
    RasterState m_raster;
    DepthState m_depthState;
    Blend m_blend = Blend::Opaque;
    Topology m_topology = Topology::Triangles;
    const Program* m_program = nullptr;
    VkBuffer m_vb = VK_NULL_HANDLE; VkDeviceSize m_vbOffset = 0; uint32_t m_vbStride = 0;
    VkBuffer m_vb1 = VK_NULL_HANDLE; VkDeviceSize m_vb1Offset = 0; uint32_t m_vb1Stride = 0;
    VkBuffer m_ib = VK_NULL_HANDLE;
    ConstantBuffer* m_cb[kCBSlots] = {};
    View* m_tex[kTexSlots] = {};
    Sampler* m_samp[kSampSlots] = {};

    // what the command buffer has (reset with each new command buffer)
    bool m_rendering = false;
    VkPipeline m_boundPipe = VK_NULL_HANDLE;
    bool m_dynValid = false;
    bool m_dynDirty = true;      // a dynamic state input changed since the last draw
    RasterState m_dynRaster; DepthState m_dynDepth; Topology m_dynTopo = Topology::Triangles;
    VkViewport m_dynViewport = {};
    int m_boundChunk = -1, m_boundChunk2 = -1;
    uint32_t m_boundOffsets2[kDrawCBCount] = {};
    uint32_t m_boundOffsets[kCBSlots] = {};
    bool m_pushDirty = true;
    bool m_bindDirty = true;     // a texture or sampler slot changed since the last push check
    const Program* m_pushedFor = nullptr;
    View* m_pushedTex[kTexSlots] = {};
    Sampler* m_pushedSamp[kSampSlots] = {};
    VkBuffer m_boundVb = VK_NULL_HANDLE; VkDeviceSize m_boundVbOffset = ~0ull; uint32_t m_boundStride = 0;
    VkBuffer m_boundVb1 = VK_NULL_HANDLE; VkDeviceSize m_boundVb1Offset = ~0ull; uint32_t m_boundStride1 = 0;
    VkBuffer m_boundIb = VK_NULL_HANDLE;
};

}} // namespace pm::gpu
