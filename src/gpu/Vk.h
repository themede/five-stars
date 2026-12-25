// =============================================================================
//  Vk.h - the engine's one low-level Vulkan layer. Everything that talks to the
//  GPU (the game renderer, the forge's bake and texture compression, tests)
//  goes through this, so there is one instance, one device, one way to make a
//  buffer, an image, a pipeline, and one way to submit work.
//
//  * Vulkan is loaded at run time (vulkan-1.dll, libvulkan.so.1, libvulkan.1.dylib
//    via MoltenVK), not linked: the build needs only the headers, and the
//    function table below is the whole surface the engine uses. Add a function
//    by adding one line to the X-macro list.
//  * Vulkan 1.3 is required: dynamic rendering (no render pass objects),
//    synchronization2 and timeline semaphores are in core there.
//  * Validation: Context::Options::validation turns on VK_LAYER_KHRONOS_validation
//    (Vulkan SDK) and counts every warning and error it reports. Tests require
//    the count to stay zero.
//  * Shaders are SPIR-V. They are written in HLSL and compiled with the SDK's
//    `dxc -spirv` (see docs/README.md, "GPU").
//  * Memory: one allocation per buffer or image for now. Simple and enough for
//    tools; the renderer will want sub-allocation, which goes behind Buffer and
//    Image without changing their users.
// =============================================================================
#pragma once
#define VK_NO_PROTOTYPES
#if defined(_WIN32)
#define VK_USE_PLATFORM_WIN32_KHR
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
#include <vector>
#include <functional>

namespace pm { namespace gpu {

// ------------------------------------------------------- function table ----
#define PM_VK_GLOBAL(X) \
    X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceExtensionProperties) X(vkEnumerateInstanceVersion)
#define PM_VK_INSTANCE(X) \
    X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) \
    X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceMemoryProperties2) \
    X(vkGetPhysicalDeviceFormatProperties) \
    X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) \
    X(vkCreateDebugUtilsMessengerEXT) X(vkDestroyDebugUtilsMessengerEXT) \
    X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
    X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkGetPhysicalDeviceProperties2)
#if defined(_WIN32)
#define PM_VK_INSTANCE_PLATFORM(X) X(vkCreateWin32SurfaceKHR)
#else
#define PM_VK_INSTANCE_PLATFORM(X)
#endif
#define PM_VK_DEVICE(X) \
    X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueSubmit2) X(vkQueueWaitIdle) \
    X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) \
    X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkUnmapMemory) X(vkFlushMappedMemoryRanges) X(vkInvalidateMappedMemoryRanges) \
    X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) \
    X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) \
    X(vkCreateComputePipelines) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
    X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkResetDescriptorPool) X(vkAllocateDescriptorSets) X(vkFreeDescriptorSets) X(vkUpdateDescriptorSets) \
    X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkResetCommandPool) X(vkAllocateCommandBuffers) X(vkFreeCommandBuffers) \
    X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
    X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdPushConstants) X(vkCmdDispatch) X(vkCmdPipelineBarrier2) \
    X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdFillBuffer) X(vkCmdClearColorImage) X(vkCmdBlitImage) \
    X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) \
    X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdSetViewport) X(vkCmdSetScissor) \
    X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) \
    X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkWaitSemaphores) \
    X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkGetQueryPoolResults) \
    X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) \
    X(vkCmdSetCullMode) X(vkCmdSetFrontFace) X(vkCmdSetPrimitiveTopology) X(vkCmdSetDepthTestEnable) X(vkCmdSetDepthWriteEnable) \
    X(vkCmdSetDepthCompareOp) X(vkCmdSetDepthBias) X(vkCmdSetDepthBiasEnable) X(vkCmdBindVertexBuffers2) X(vkCmdClearAttachments) \
    X(vkCmdClearDepthStencilImage) X(vkCmdCopyImage) X(vkCreatePipelineCache) X(vkDestroyPipelineCache) X(vkCmdPushDescriptorSetKHR) \
    X(vkGetBufferDeviceAddress) X(vkCreateAccelerationStructureKHR) X(vkDestroyAccelerationStructureKHR) \
    X(vkGetAccelerationStructureBuildSizesKHR) X(vkCmdBuildAccelerationStructuresKHR) X(vkCmdCopyAccelerationStructureKHR) \
    X(vkCmdWriteAccelerationStructuresPropertiesKHR) X(vkGetAccelerationStructureDeviceAddressKHR)

#define PM_VK_DECLARE(f) extern PFN_##f f;
PM_VK_GLOBAL(PM_VK_DECLARE) PM_VK_INSTANCE(PM_VK_DECLARE) PM_VK_INSTANCE_PLATFORM(PM_VK_DECLARE) PM_VK_DEVICE(PM_VK_DECLARE)
#undef PM_VK_DECLARE

const char* resultName(VkResult r);

// ---------------------------------------------------------------- context ---
class Context {
public:
    struct Options {
        std::string appName = "person";
        bool validation = false;            // needs the Vulkan SDK's layer; silently off if absent
        bool surface = false;               // ask for the surface/swapchain extensions (a window will present)
        int  deviceIndex = -1;              // -1: the first discrete GPU, else the first one
    };
    bool init(const Options& o);
    void shutdown();
    ~Context() { shutdown(); }

    VkInstance       instance() const { return m_instance; }
    VkPhysicalDevice physical() const { return m_phys; }
    VkDevice         device()   const { return m_device; }
    VkQueue          queue()    const { return m_queue; }           // graphics + compute + transfer
    uint32_t         queueFamily() const { return m_family; }
    const VkPhysicalDeviceProperties& props() const { return m_props; }
    const std::string& lastError() const { return m_error; }
    bool  validationOn() const { return m_validation; }
    int   validationMessages() const { return m_vmsgs; }            // warnings + errors since init
    const std::vector<std::string>& validationLog() const { return m_vlog; }
    // Optional parts the renderer leans on, as found on this GPU and enabled.
    bool     pushDescriptors() const { return m_pushDesc; }        // VK_KHR_push_descriptor
    uint32_t maxPushDescriptors() const { return m_maxPush; }
    const VkPhysicalDeviceFeatures& features() const { return m_feat; }
    bool hasMemoryBudget() const { return m_memoryBudget; }         // VK_EXT_memory_budget
    const VkPhysicalDeviceMemoryProperties& memoryProperties() const { return m_mem; }
    // Acceleration structures, ray queries in any stage, and everything they
    // lean on (buffer addresses, 64 bit integers, bindless textures): all or none.
    bool rayQuery() const { return m_rayQuery; }
    // Shaders may read buffers by address: every Vulkan 1.3 card with 64 bit integers, rays or not.
    bool addresses() const { return m_addresses; }
    uint32_t rayScratchAlign() const { return m_rayScratchAlign; }

    // Memory type with all of `want` among the bits of `typeBits`; UINT32_MAX if none.
    uint32_t memoryType(uint32_t typeBits, VkMemoryPropertyFlags want) const;

    // Records with `rec` into a one-shot command buffer, submits it and waits.
    bool submitAndWait(const std::function<void(VkCommandBuffer)>& rec);
    // Nanoseconds per timestamp tick.
    double timestampPeriod() const { return m_props.limits.timestampPeriod; }

    // Called by the debug messenger.
    void onValidation(VkDebugUtilsMessageSeverityFlagBitsEXT sev, const char* msg);
private:
    bool fail(const std::string& e) { m_error = e; return false; }
    void* m_lib = nullptr;
    VkInstance m_instance = VK_NULL_HANDLE; VkDebugUtilsMessengerEXT m_messenger = VK_NULL_HANDLE;
    VkPhysicalDevice m_phys = VK_NULL_HANDLE; VkDevice m_device = VK_NULL_HANDLE; VkQueue m_queue = VK_NULL_HANDLE;
    uint32_t m_family = 0; VkPhysicalDeviceProperties m_props = {}; VkPhysicalDeviceMemoryProperties m_mem = {};
    VkCommandPool m_pool = VK_NULL_HANDLE; VkFence m_fence = VK_NULL_HANDLE;
    bool m_validation = false; int m_vmsgs = 0; std::vector<std::string> m_vlog; std::string m_error;
    bool m_pushDesc = false; uint32_t m_maxPush = 0; VkPhysicalDeviceFeatures m_feat = {};
    bool m_memoryBudget = false;
    bool m_rayQuery = false, m_addresses = false; uint32_t m_rayScratchAlign = 256;
};

// ---------------------------------------------------------- platform seam ---
// What a window hands the GPU layer. Win32: display = HINSTANCE, window = HWND.
// Linux (xcb or Wayland) and macOS (a CAMetalLayer) fill the same two pointers,
// and createSurface() is the one function with a branch per platform.
struct NativeWindow { void* display = nullptr; void* window = nullptr; };
bool createSurface(Context& c, const NativeWindow& w, VkSurfaceKHR& out, std::string& error);

// ---------------------------------------------------------------- buffers ---
enum class Mem { Device, Upload, Readback };       // GPU only; CPU writes, GPU reads; GPU writes, CPU reads
struct Buffer {
    VkBuffer buf = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkDeviceSize size = 0; void* map = nullptr;
    bool create(Context& c, VkDeviceSize size, VkBufferUsageFlags usage, Mem where);
    void destroy(Context& c);
    // Host-visible buffers only: copy in or out of the persistent mapping.
    void write(Context& c, const void* src, size_t n, size_t offset = 0);
    void read(Context& c, void* dst, size_t n, size_t offset = 0);
};

// ----------------------------------------------------------------- images ---
struct Image {
    VkImage img = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED; uint32_t width = 0, height = 0, mips = 1;
    bool create(Context& c, uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags usage, uint32_t mips = 1);
    void destroy(Context& c);
};
// One synchronization2 image barrier over all mips: oldLayout -> newLayout, with
// the stages and accesses on either side.
void imageBarrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to,
                  VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                  VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, uint32_t mips = 1);
// Global memory barrier (buffers): everything `src` wrote is visible to `dst`.
void memoryBarrier(VkCommandBuffer cb, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                   VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);

// ---------------------------------------------------------------- shaders ---
bool loadSpirv(const std::string& path, std::vector<uint32_t>& out, std::string& error);
VkShaderModule createShader(Context& c, const std::vector<uint32_t>& spirv);

// A compute pipeline over one descriptor set of `bindings` (in binding order:
// storage buffers, storage images, sampled images with samplers) and up to 128
// bytes of push constants.
struct ComputePipeline {
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE; VkPipelineLayout layout = VK_NULL_HANDLE; VkPipeline pipe = VK_NULL_HANDLE;
    VkDescriptorPool pool = VK_NULL_HANDLE; VkDescriptorSet set = VK_NULL_HANDLE;
    std::vector<VkDescriptorType> bindings; uint32_t pushBytes = 0;
    bool create(Context& c, const std::vector<uint32_t>& spirv, const std::vector<VkDescriptorType>& bindings, uint32_t pushBytes, const char* entry = "main");
    void destroy(Context& c);
    // Points binding i at a buffer (storage buffer bindings).
    void bindBuffer(Context& c, uint32_t binding, const Buffer& b);
    // Points binding i at an image view in GENERAL layout (storage image bindings).
    void bindStorageImage(Context& c, uint32_t binding, const Image& im);
    // Binds the pipeline and set, pushes constants, dispatches groups.
    void dispatch(VkCommandBuffer cb, uint32_t gx, uint32_t gy, uint32_t gz, const void* push = nullptr) const;
};

// GPU time of what `rec` records, in milliseconds (two timestamps around it).
double timeGpu(Context& c, const std::function<void(VkCommandBuffer)>& rec);

}} // namespace pm::gpu
