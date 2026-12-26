// =============================================================================
//  RayScene.h - the world as rays see it: acceleration structures over the very
//  vertex and index buffers the rasteriser draws from.
//
//  One bottom level structure (BLAS) per mesh, kept as long as somebody uses it:
//
//    static    built once for fast tracing, then compacted to about half.
//    rewritten a buffer the CPU keeps rewriting (a dented car): rebuilt, with
//              the quick build, in the frames its contents changed.
//    skinned   a person: a compute pass writes this frame's vertices, and the
//              structure is refitted to them, with a rebuild now and then.
//    baked     a facade module, whose corners move with the size of its hole:
//              one structure to a size, its vertices worked out once on the GPU.
//
//  One top level structure (TLAS) over all instances, rebuilt every frame, and
//  a record per instance that tells a ray's hit what it hit.
//
//  Building is rationed: static structures wait their turn, so a new district
//  costs a few frames of missing reflections rather than one long hitch.
//
//  Shaders reach all of it through descriptor set 3 (shaders/rt_scene.hlsli).
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "Gfx.h"

namespace pm { namespace gpu {

// How to read a vertex. Same numbers in rt_scene.hlsli.
enum class RayFormat : uint32_t { Simple = 0, Skin, Facade, Props, Tree, Road, Terrain };

enum RayFlags : uint32_t {
    RayLeaf    = 1u << 0,      // light comes through it
    RayCut     = 1u << 1,      // has holes: every candidate hit asks the texture
    RayCoat    = 1u << 2,      // lacquer over the paint
    RayPosed   = 1u << 3,      // `pos` holds the vertices, skinned
    RayTerrain = 1u << 4,
    RayLamp    = 1u << 5,      // glows, and its light is in the list of lamps: a bounce may not count it again
};

enum RayMask : uint32_t { RayMaskWorld = 1u, RayMaskFixture = 2u,      // a lamp does not stand in its own light
                          RayMaskCut = 4u };

// What the shaders read about an instance. Must match RtRecord in rt_scene.hlsli.
struct RayRecord {
    uint64_t vb = 0, ib = 0, pos = 0;        // filled in by RayScene
    uint32_t format = 0, flags = 0;
    float tint[3] = { 1, 1, 1 }, emissive = 0;
    float rough = 0.8f, metal = 0, ao = 1, reflectance = 0.5f;
    uint32_t tex[4] = { ~0u, ~0u, ~0u, ~0u };
    float uv[4] = { 0, 0, 0, 0 };
    float extra[4] = { 0, 0, 0, 0 };
};
static_assert(sizeof(RayRecord) == 112, "RtRecord in rt_scene.hlsli");

struct RayDraw {
    DeviceBuffer* vb = nullptr;
    DeviceBuffer* ib = nullptr;              // 32 bit indices
    uint32_t stride = 0, first = 0, count = 0;
    int32_t  base = 0;
    float    world[12] = { 1,0,0,0, 0,1,0,0, 0,0,1,0 };   // three rows, column vectors
    uint32_t mask = RayMaskWorld;
    bool     cullBack = false;               // rays pass through its back
    // A facade module: corners pushed out by these half sizes.
    bool     bake = false;
    float    half[3] = { 1, 1, 1 };
    // A skinned mesh: where its bones and its object constants are, and who it is.
    uint64_t owner = 0;
    uint32_t pose = 0;                       // 1 + index from addPose(), 0 = not skinned
    float    speech = 0;
    RayRecord rec;
};

struct RayStats {
    int instances = 0, waiting = 0, structures = 0, skinned = 0;
    int builtStatic = 0, builtDynamic = 0, refitted = 0;     // this frame
    uint64_t triangles = 0;                                  // in the instances
    uint64_t bytes = 0;                                      // all structures and pose buffers
    float cpuMs = 0;
};

class RayScene {
public:
    // False when the GPU has no ray queries: every other call is then a no-op.
    // `skinSpv` / `bakeSpv` are the two compute stages of rt_skin.hlsl.
    bool init(Device* dev, const std::vector<uint32_t>& skinSpv, const std::vector<uint32_t>& bakeSpv, std::string& error);
    void shutdown();
    bool ready() const { return m_dev != nullptr; }

    // ---- one frame ----
    void begin();
    uint32_t texture(Texture* t);                            // ~0u for null
    uint32_t addPose(const void* bones, size_t bytes);       // the bone constants, as the vertex shader has them
    void add(const RayDraw& d) { if (m_open) m_draws.push_back(d); }
    // Builds what is due and hands the set to the device. `frame` and `weather`
    // are the contents of b0 and b3.
    void end(const void* frame, size_t frameBytes, const void* weather, size_t weatherBytes);
    const RayStats& stats() const { return m_stats; }

    // Triangles of static structures built in one frame at most.
    uint32_t staticBudget = 1500000;

private:
    struct Blas {
        DeviceBuffer* as = nullptr;
        DeviceBuffer* pos = nullptr;         // skinned vertices, 16 bytes each
        uint32_t verts = 0, tris = 0, versionV = 0, versionI = 0;
        uint32_t rewrites = 0;               // times its buffers changed under it
        uint32_t age = 0;                    // refits since the last build
        uint64_t used = 0, built = 0;
        VkDeviceSize room = 0;               // bytes of `as`
        bool compact = false;                // waiting for its size
    };
    struct Key { uint64_t a = 0, b = 0, c = 0, d = 0;
                 bool operator==(const Key& o) const { return a == o.a && b == o.b && c == o.c && d == o.d; } };
    struct KeyHash { size_t operator()(const Key& k) const {
        uint64_t h = k.a * 0x9E3779B97F4A7C15ull; h = (h ^ (h >> 29) ^ k.b) * 0xBF58476D1CE4E5B9ull;
        h = (h ^ (h >> 32) ^ k.c) * 0x94D049BB133111EBull; return (size_t)((h ^ (h >> 31) ^ k.d) * 0x9E3779B97F4A7C15ull); } };
    struct TexSlot { Texture* tex = nullptr; uint64_t uid = 0, used = 0; };
    struct Slot {
        VkDescriptorSet set = VK_NULL_HANDLE, frameSet = VK_NULL_HANDLE;
        VkQueryPool sizes = VK_NULL_HANDLE;
        std::vector<Key> asked;              // whose compacted sizes are in `sizes`
        std::vector<uint64_t> written;       // texture uid per array element
    };
    static const uint32_t kQueries = 512;

    void collectSizes(Slot& s, VkCommandBuffer cmd);
    void drop(Blas& b);
    void barrier(VkCommandBuffer cmd, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da);

    Device* m_dev = nullptr;
    VkDescriptorPool m_pool = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_frameLayout = VK_NULL_HANDLE, m_emptyLayout = VK_NULL_HANDLE, m_poseLayout = VK_NULL_HANDLE;
    VkPipelineLayout m_layout = VK_NULL_HANDLE;
    VkPipeline m_skin = VK_NULL_HANDLE, m_bake = VK_NULL_HANDLE;
    Slot m_slots[kFrames];
    DeviceBuffer* m_tlas = nullptr;
    DeviceBuffer* m_scratch = nullptr;
    VkDeviceSize  m_tlasRoom = 0;
    std::unordered_map<Key, Blas, KeyHash> m_blas;
    std::vector<TexSlot> m_tex;
    std::unordered_map<uint64_t, uint32_t> m_texOf;
    std::vector<RayDraw> m_draws;
    std::vector<Device::Transient> m_poses;
    std::vector<size_t> m_poseBytes;
    uint64_t m_frame = 0;
    bool m_open = false;
    RayStats m_stats;
};

}} // namespace pm::gpu
