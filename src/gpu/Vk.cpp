// Vk.cpp - see Vk.h.
#include "Vk.h"
#include <cstdio>
#include <cstring>
#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace pm { namespace gpu {

#define PM_VK_DEFINE(f) PFN_##f f = nullptr;
PM_VK_GLOBAL(PM_VK_DEFINE) PM_VK_INSTANCE(PM_VK_DEFINE) PM_VK_INSTANCE_PLATFORM(PM_VK_DEFINE) PM_VK_DEVICE(PM_VK_DEFINE)
#undef PM_VK_DEFINE
static PFN_vkGetInstanceProcAddr getInstanceProc = nullptr;

const char* resultName(VkResult r) {
    switch (r) {
        case VK_SUCCESS: return "VK_SUCCESS"; case VK_NOT_READY: return "VK_NOT_READY"; case VK_TIMEOUT: return "VK_TIMEOUT";
        case VK_INCOMPLETE: return "VK_INCOMPLETE"; case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY"; case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST"; case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
        case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT"; case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
        case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER"; case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
        case VK_SUBOPTIMAL_KHR: return "VK_SUBOPTIMAL_KHR"; default: return "VK_ERROR_(other)";
    }
}

static VKAPI_ATTR VkBool32 VKAPI_CALL onDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void* user) {
    static_cast<Context*>(user)->onValidation(sev, d && d->pMessage ? d->pMessage : "(no message)");
    return VK_FALSE;
}
void Context::onValidation(VkDebugUtilsMessageSeverityFlagBitsEXT sev, const char* msg) {
    if (sev < VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) return;
    ++m_vmsgs; if (m_vlog.size() < 64) m_vlog.push_back(msg);
    fprintf(stderr, "[vulkan %s] %s\n", sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ? "error" : "warning", msg);
}

static void* openLoader() {
#if defined(_WIN32)
    return (void*)LoadLibraryA("vulkan-1.dll");
#elif defined(__APPLE__)
    void* h = dlopen("libvulkan.1.dylib", RTLD_NOW | RTLD_LOCAL); if (!h) h = dlopen("libMoltenVK.dylib", RTLD_NOW | RTLD_LOCAL); return h;
#else
    void* h = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL); if (!h) h = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL); return h;
#endif
}
static void* loaderSym(void* lib, const char* name) {
#if defined(_WIN32)
    return (void*)GetProcAddress((HMODULE)lib, name);
#else
    return dlsym(lib, name);
#endif
}
static void closeLoader(void* lib) {
#if defined(_WIN32)
    FreeLibrary((HMODULE)lib);
#else
    dlclose(lib);
#endif
}

static const char* const kRayExtensions[3] = { VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME };

bool Context::init(const Options& o) {
    m_validation = false; m_vmsgs = 0; m_vlog.clear();
    m_pushDesc = false; m_maxPush = 0; m_memoryBudget = false; m_rayQuery = false; m_addresses = false;
    m_lib = openLoader(); if (!m_lib) return fail("no Vulkan loader (vulkan-1.dll / libvulkan) on this machine");
    getInstanceProc = (PFN_vkGetInstanceProcAddr)loaderSym(m_lib, "vkGetInstanceProcAddr"); if (!getInstanceProc) return fail("the Vulkan loader has no vkGetInstanceProcAddr");
#define PM_VK_LOAD_G(f) f = (PFN_##f)getInstanceProc(VK_NULL_HANDLE, #f);
    PM_VK_GLOBAL(PM_VK_LOAD_G)
#undef PM_VK_LOAD_G
    uint32_t api = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&api);
    if (api < VK_API_VERSION_1_3) return fail("the Vulkan loader is older than 1.3");

    std::vector<const char*> layers, exts;
    if (o.validation) {
        uint32_t n = 0; vkEnumerateInstanceLayerProperties(&n, nullptr); std::vector<VkLayerProperties> lp(n); vkEnumerateInstanceLayerProperties(&n, lp.data());
        for (auto& l : lp) if (!strcmp(l.layerName, "VK_LAYER_KHRONOS_validation")) { layers.push_back("VK_LAYER_KHRONOS_validation"); m_validation = true; }
    }
    { uint32_t n = 0; vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr); std::vector<VkExtensionProperties> ep(n); vkEnumerateInstanceExtensionProperties(nullptr, &n, ep.data());
      auto has = [&](const char* e) { for (auto& x : ep) if (!strcmp(x.extensionName, e)) return true; return false; };
      if (m_validation && has(VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
      if (o.surface) { exts.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
#if defined(_WIN32)
          exts.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
#endif
      } }
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = o.appName.c_str(); ai.pEngineName = "person"; ai.apiVersion = VK_API_VERSION_1_3;
    VkDebugUtilsMessengerCreateInfoEXT dm = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
    dm.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    dm.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    dm.pfnUserCallback = onDebug; dm.pUserData = this;
    VkInstanceCreateInfo ic = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ic.pApplicationInfo = &ai;
    ic.enabledLayerCount = (uint32_t)layers.size(); ic.ppEnabledLayerNames = layers.data(); ic.enabledExtensionCount = (uint32_t)exts.size(); ic.ppEnabledExtensionNames = exts.data();
    if (m_validation) ic.pNext = &dm;                       // also catches errors inside vkCreateInstance itself
    VkResult r = vkCreateInstance(&ic, nullptr, &m_instance); if (r != VK_SUCCESS) return fail(std::string("vkCreateInstance: ") + resultName(r));
#define PM_VK_LOAD_I(f) f = (PFN_##f)getInstanceProc(m_instance, #f);
    PM_VK_INSTANCE(PM_VK_LOAD_I) PM_VK_INSTANCE_PLATFORM(PM_VK_LOAD_I)
#undef PM_VK_LOAD_I
    if (m_validation && vkCreateDebugUtilsMessengerEXT) vkCreateDebugUtilsMessengerEXT(m_instance, &dm, nullptr, &m_messenger);

    // device: the first discrete GPU with a graphics+compute queue and Vulkan 1.3
    uint32_t nd = 0; vkEnumeratePhysicalDevices(m_instance, &nd, nullptr); if (!nd) return fail("no Vulkan GPU");
    std::vector<VkPhysicalDevice> pds(nd); vkEnumeratePhysicalDevices(m_instance, &nd, pds.data());
    int pick = -1; uint32_t family = 0;
    for (int pass = 0; pass < 2 && pick < 0; ++pass) for (uint32_t i = 0; i < nd; ++i) {
        if (o.deviceIndex >= 0 && (int)i != o.deviceIndex) continue;
        VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
        if (pass == 0 && o.deviceIndex < 0 && p.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) continue;
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &nq, nullptr); std::vector<VkQueueFamilyProperties> qf(nq); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &nq, qf.data());
        for (uint32_t q = 0; q < nq; ++q) if ((qf[q].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT) && qf[q].timestampValidBits) { pick = (int)i; family = q; break; }
        if (pick >= 0) break;
    }
    if (pick < 0) return fail("no Vulkan 1.3 GPU with a graphics and compute queue");
    m_phys = pds[pick]; m_family = family; vkGetPhysicalDeviceProperties(m_phys, &m_props); vkGetPhysicalDeviceMemoryProperties(m_phys, &m_mem);

    VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    VkPhysicalDeviceVulkan12Features f12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES }; f12.pNext = &f13;
    VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f12;
    vkGetPhysicalDeviceFeatures2(m_phys, &f2);
    if (!f13.dynamicRendering || !f13.synchronization2 || !f12.timelineSemaphore) return fail("the GPU lacks dynamic rendering, synchronization2 or timeline semaphores");
    // turn on what the engine uses, nothing more
    VkPhysicalDeviceVulkan13Features u13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; u13.dynamicRendering = VK_TRUE; u13.synchronization2 = VK_TRUE; u13.maintenance4 = f13.maintenance4;
    // Out of range image reads return zero, as D3D's did: the renderer's shaders were written against that.
    u13.robustImageAccess = f13.robustImageAccess;
    // HLSL discard compiles to a demote for Vulkan 1.3: the pixel stops writing but keeps feeding its neighbours derivatives.
    u13.shaderDemoteToHelperInvocation = f13.shaderDemoteToHelperInvocation;
    VkPhysicalDeviceVulkan12Features u12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES }; u12.pNext = &u13; u12.timelineSemaphore = VK_TRUE;
    u12.descriptorIndexing = f12.descriptorIndexing; u12.runtimeDescriptorArray = f12.runtimeDescriptorArray; u12.shaderSampledImageArrayNonUniformIndexing = f12.shaderSampledImageArrayNonUniformIndexing;
    u12.descriptorBindingPartiallyBound = f12.descriptorBindingPartiallyBound; u12.scalarBlockLayout = f12.scalarBlockLayout; u12.shaderFloat16 = f12.shaderFloat16; u12.storageBuffer8BitAccess = f12.storageBuffer8BitAccess;
    VkPhysicalDeviceFeatures2 u2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; u2.pNext = &u12;
    u2.features.samplerAnisotropy = f2.features.samplerAnisotropy; u2.features.textureCompressionBC = f2.features.textureCompressionBC; u2.features.fillModeNonSolid = f2.features.fillModeNonSolid;
    u2.features.shaderInt16 = f2.features.shaderInt16; u2.features.depthClamp = f2.features.depthClamp; u2.features.independentBlend = f2.features.independentBlend;
    u2.features.depthBiasClamp = f2.features.depthBiasClamp; u2.features.shaderStorageImageWriteWithoutFormat = f2.features.shaderStorageImageWriteWithoutFormat;
    u2.features.shaderStorageImageReadWithoutFormat = f2.features.shaderStorageImageReadWithoutFormat; u2.features.imageCubeArray = f2.features.imageCubeArray;
    // Ray tracing: the extensions first, then the features behind them, then all of it or nothing.
    VkPhysicalDeviceAccelerationStructureFeaturesKHR uAs = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
    VkPhysicalDeviceRayQueryFeaturesKHR uRq = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
    { uint32_t n = 0; vkEnumerateDeviceExtensionProperties(m_phys, nullptr, &n, nullptr); std::vector<VkExtensionProperties> ep(n); vkEnumerateDeviceExtensionProperties(m_phys, nullptr, &n, ep.data());
      int have = 0; for (auto& x : ep) for (const char* e : kRayExtensions) if (!strcmp(x.extensionName, e)) ++have;
      if (have == 3) {
          VkPhysicalDeviceRayQueryFeaturesKHR fRq = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
          VkPhysicalDeviceAccelerationStructureFeaturesKHR fAs = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR }; fAs.pNext = &fRq;
          VkPhysicalDeviceFeatures2 q = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; q.pNext = &fAs;
          vkGetPhysicalDeviceFeatures2(m_phys, &q);
          m_rayQuery = fAs.accelerationStructure && fRq.rayQuery && f12.bufferDeviceAddress && f2.features.shaderInt64 &&
                       f12.runtimeDescriptorArray && f12.shaderSampledImageArrayNonUniformIndexing && f12.descriptorBindingPartiallyBound;
      } }
    // PM_GFX_NO_RAYS=1: this card plays one without them, to see what such a player sees.
    char noRays[4] = {};
    if (GetEnvironmentVariableA("PM_GFX_NO_RAYS", noRays, sizeof(noRays)) > 0 && noRays[0] == '1') m_rayQuery = false;
    m_addresses = f12.bufferDeviceAddress && f2.features.shaderInt64;
    if (m_addresses) { u12.bufferDeviceAddress = VK_TRUE; u2.features.shaderInt64 = VK_TRUE; }
    if (m_rayQuery) {
        VkPhysicalDeviceAccelerationStructurePropertiesKHR ap = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR };
        VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 }; p2.pNext = &ap;
        vkGetPhysicalDeviceProperties2(m_phys, &p2); m_rayScratchAlign = ap.minAccelerationStructureScratchOffsetAlignment;

        uAs.accelerationStructure = VK_TRUE; uRq.rayQuery = VK_TRUE; uAs.pNext = &uRq; u13.pNext = &uAs;
    }
    m_feat = u2.features;
    float prio = 1; VkDeviceQueueCreateInfo qc = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qc.queueFamilyIndex = m_family; qc.queueCount = 1; qc.pQueuePriorities = &prio;
    std::vector<const char*> dexts; if (o.surface) dexts.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    if (m_rayQuery) for (const char* e : kRayExtensions) dexts.push_back(e);
    { uint32_t n = 0; vkEnumerateDeviceExtensionProperties(m_phys, nullptr, &n, nullptr); std::vector<VkExtensionProperties> ep(n); vkEnumerateDeviceExtensionProperties(m_phys, nullptr, &n, ep.data());
      for (auto& x : ep) {
          if (!strcmp(x.extensionName, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)) { dexts.push_back(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME); m_pushDesc = true; }
          if (!strcmp(x.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) && vkGetPhysicalDeviceMemoryProperties2) {
              dexts.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
              m_memoryBudget = true;
          }
      } }
    if (m_pushDesc) {
        VkPhysicalDevicePushDescriptorPropertiesKHR pd = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_DESCRIPTOR_PROPERTIES_KHR };
        VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 }; p2.pNext = &pd;
        vkGetPhysicalDeviceProperties2(m_phys, &p2); m_maxPush = pd.maxPushDescriptors;
    }
    VkDeviceCreateInfo dc = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dc.pNext = &u2; dc.queueCreateInfoCount = 1; dc.pQueueCreateInfos = &qc;
    dc.enabledExtensionCount = (uint32_t)dexts.size(); dc.ppEnabledExtensionNames = dexts.data();
    r = vkCreateDevice(m_phys, &dc, nullptr, &m_device); if (r != VK_SUCCESS) return fail(std::string("vkCreateDevice: ") + resultName(r));
#define PM_VK_LOAD_D(f) f = (PFN_##f)vkGetDeviceProcAddr(m_device, #f);
    PM_VK_DEVICE(PM_VK_LOAD_D)
#undef PM_VK_LOAD_D
    vkGetDeviceQueue(m_device, m_family, 0, &m_queue);
    VkCommandPoolCreateInfo pc = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pc.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pc.queueFamilyIndex = m_family;
    if (vkCreateCommandPool(m_device, &pc, nullptr, &m_pool) != VK_SUCCESS) return fail("vkCreateCommandPool");
    VkFenceCreateInfo fc = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; if (vkCreateFence(m_device, &fc, nullptr, &m_fence) != VK_SUCCESS) return fail("vkCreateFence");
    return true;
}

void Context::shutdown() {
    if (m_device) { vkDeviceWaitIdle(m_device); if (m_fence) vkDestroyFence(m_device, m_fence, nullptr); if (m_pool) vkDestroyCommandPool(m_device, m_pool, nullptr); vkDestroyDevice(m_device, nullptr); }
    m_fence = VK_NULL_HANDLE; m_pool = VK_NULL_HANDLE; m_device = VK_NULL_HANDLE;
    if (m_instance) { if (m_messenger && vkDestroyDebugUtilsMessengerEXT) vkDestroyDebugUtilsMessengerEXT(m_instance, m_messenger, nullptr); vkDestroyInstance(m_instance, nullptr); }
    m_messenger = VK_NULL_HANDLE; m_instance = VK_NULL_HANDLE;
    if (m_lib) { closeLoader(m_lib); m_lib = nullptr; }
}

uint32_t Context::memoryType(uint32_t bits, VkMemoryPropertyFlags want) const {
    for (uint32_t i = 0; i < m_mem.memoryTypeCount; ++i) if ((bits & (1u << i)) && (m_mem.memoryTypes[i].propertyFlags & want) == want) return i;
    return UINT32_MAX;
}

bool Context::submitAndWait(const std::function<void(VkCommandBuffer)>& rec) {
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = m_pool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
    VkCommandBuffer cb; if (vkAllocateCommandBuffers(m_device, &ai, &cb) != VK_SUCCESS) return fail("vkAllocateCommandBuffers");
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &bi); rec(cb); vkEndCommandBuffer(cb);
    VkCommandBufferSubmitInfo cs = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cs.commandBuffer = cb;
    VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cs;
    VkResult r = vkQueueSubmit2(m_queue, 1, &si, m_fence);
    if (r == VK_SUCCESS) r = vkWaitForFences(m_device, 1, &m_fence, VK_TRUE, UINT64_MAX);
    vkResetFences(m_device, 1, &m_fence); vkFreeCommandBuffers(m_device, m_pool, 1, &cb);
    return r == VK_SUCCESS ? true : fail(std::string("submit: ") + resultName(r));
}

// ---------------------------------------------------------------- buffers ---
bool Buffer::create(Context& c, VkDeviceSize n, VkBufferUsageFlags usage, Mem where) {
    size = n; VkBufferCreateInfo bc = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bc.size = n; bc.usage = usage; bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(c.device(), &bc, nullptr, &buf) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(c.device(), buf, &mr);
    VkMemoryPropertyFlags want = where == Mem::Device ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
                               : where == Mem::Upload ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
                               : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    uint32_t t = c.memoryType(mr.memoryTypeBits, want);
    if (t == UINT32_MAX && where == Mem::Readback) t = c.memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    if (t == UINT32_MAX) return false;
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = mr.size; ai.memoryTypeIndex = t;
    if (vkAllocateMemory(c.device(), &ai, nullptr, &mem) != VK_SUCCESS) return false;
    vkBindBufferMemory(c.device(), buf, mem, 0);
    if (where != Mem::Device && vkMapMemory(c.device(), mem, 0, VK_WHOLE_SIZE, 0, &map) != VK_SUCCESS) return false;
    return true;
}
void Buffer::destroy(Context& c) {
    if (map) vkUnmapMemory(c.device(), mem); if (buf) vkDestroyBuffer(c.device(), buf, nullptr); if (mem) vkFreeMemory(c.device(), mem, nullptr);
    buf = VK_NULL_HANDLE; mem = VK_NULL_HANDLE; map = nullptr; size = 0;
}
void Buffer::write(Context& c, const void* src, size_t n, size_t off) { (void)c; memcpy((char*)map + off, src, n); }
void Buffer::read(Context& c, void* dst, size_t n, size_t off) {
    VkMappedMemoryRange mr = { VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE }; mr.memory = mem; mr.offset = 0; mr.size = VK_WHOLE_SIZE;
    vkInvalidateMappedMemoryRanges(c.device(), 1, &mr); memcpy(dst, (const char*)map + off, n);
}

// ----------------------------------------------------------------- images ---
static VkImageAspectFlags aspectOf(VkFormat f) {
    return (f == VK_FORMAT_D32_SFLOAT || f == VK_FORMAT_D16_UNORM) ? VK_IMAGE_ASPECT_DEPTH_BIT
         : (f == VK_FORMAT_D24_UNORM_S8_UINT || f == VK_FORMAT_D32_SFLOAT_S8_UINT) ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) : VK_IMAGE_ASPECT_COLOR_BIT;
}
bool Image::create(Context& c, uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags usage, uint32_t m) {
    width = w; height = h; format = f; mips = m;
    VkImageCreateInfo ic = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ic.imageType = VK_IMAGE_TYPE_2D; ic.format = f; ic.extent = { w, h, 1 }; ic.mipLevels = m; ic.arrayLayers = 1;
    ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.tiling = VK_IMAGE_TILING_OPTIMAL; ic.usage = usage; ic.sharingMode = VK_SHARING_MODE_EXCLUSIVE; ic.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(c.device(), &ic, nullptr, &img) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(c.device(), img, &mr);
    uint32_t t = c.memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (t == UINT32_MAX) return false;
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = mr.size; ai.memoryTypeIndex = t;
    if (vkAllocateMemory(c.device(), &ai, nullptr, &mem) != VK_SUCCESS) return false;
    vkBindImageMemory(c.device(), img, mem, 0);
    VkImageViewCreateInfo vc = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vc.image = img; vc.viewType = VK_IMAGE_VIEW_TYPE_2D; vc.format = f;
    vc.subresourceRange = { aspectOf(f), 0, m, 0, 1 };
    return vkCreateImageView(c.device(), &vc, nullptr, &view) == VK_SUCCESS;
}
void Image::destroy(Context& c) {
    if (view) vkDestroyImageView(c.device(), view, nullptr); if (img) vkDestroyImage(c.device(), img, nullptr); if (mem) vkFreeMemory(c.device(), mem, nullptr);
    view = VK_NULL_HANDLE; img = VK_NULL_HANDLE; mem = VK_NULL_HANDLE;
}
void imageBarrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, uint32_t mips) {
    VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, 1 };
    VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &b; vkCmdPipelineBarrier2(cb, &d);
}
void memoryBarrier(VkCommandBuffer cb, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkMemoryBarrier2 b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da;
    VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &b; vkCmdPipelineBarrier2(cb, &d);
}

// ---------------------------------------------------------------- shaders ---
bool loadSpirv(const std::string& path, std::vector<uint32_t>& out, std::string& err) {
    FILE* f = nullptr;
#if defined(_WIN32)
    fopen_s(&f, path.c_str(), "rb");
#else
    f = fopen(path.c_str(), "rb");
#endif
    if (!f) { err = path + " is missing"; return false; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n <= 0 || n % 4) { fclose(f); err = path + " is not SPIR-V"; return false; }
    out.resize((size_t)n/4); size_t got = fread(out.data(), 1, (size_t)n, f); fclose(f);
    if (got != (size_t)n || out[0] != 0x07230203u) { err = path + " is not SPIR-V"; return false; }
    return true;
}
VkShaderModule createShader(Context& c, const std::vector<uint32_t>& code) {
    VkShaderModuleCreateInfo sc = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; sc.codeSize = code.size()*4; sc.pCode = code.data();
    VkShaderModule m = VK_NULL_HANDLE; vkCreateShaderModule(c.device(), &sc, nullptr, &m); return m;
}

bool ComputePipeline::create(Context& c, const std::vector<uint32_t>& spirv, const std::vector<VkDescriptorType>& b, uint32_t push, const char* entry) {
    bindings = b; pushBytes = push;
    std::vector<VkDescriptorSetLayoutBinding> lb; for (uint32_t i = 0; i < b.size(); ++i) { VkDescriptorSetLayoutBinding x = {}; x.binding = i; x.descriptorType = b[i]; x.descriptorCount = 1; x.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT; lb.push_back(x); }
    VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lc.bindingCount = (uint32_t)lb.size(); lc.pBindings = lb.data();
    if (vkCreateDescriptorSetLayout(c.device(), &lc, nullptr, &setLayout) != VK_SUCCESS) return false;
    VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, push };
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pl.setLayoutCount = 1; pl.pSetLayouts = &setLayout; pl.pushConstantRangeCount = push ? 1 : 0; pl.pPushConstantRanges = &pr;
    if (vkCreatePipelineLayout(c.device(), &pl, nullptr, &layout) != VK_SUCCESS) return false;
    VkShaderModule sm = createShader(c, spirv); if (!sm) return false;
    VkComputePipelineCreateInfo cc = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; cc.layout = layout;
    cc.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }; cc.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; cc.stage.module = sm; cc.stage.pName = entry;
    VkResult r = vkCreateComputePipelines(c.device(), VK_NULL_HANDLE, 1, &cc, nullptr, &pipe); vkDestroyShaderModule(c.device(), sm, nullptr);
    if (r != VK_SUCCESS) return false;
    std::vector<VkDescriptorPoolSize> ps; for (VkDescriptorType t : b) { bool f = false; for (auto& p : ps) if (p.type == t) { ++p.descriptorCount; f = true; } if (!f) ps.push_back({ t, 1 }); }
    if (!ps.empty()) {
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 1; dp.poolSizeCount = (uint32_t)ps.size(); dp.pPoolSizes = ps.data();
        if (vkCreateDescriptorPool(c.device(), &dp, nullptr, &pool) != VK_SUCCESS) return false;
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = pool; da.descriptorSetCount = 1; da.pSetLayouts = &setLayout;
        if (vkAllocateDescriptorSets(c.device(), &da, &set) != VK_SUCCESS) return false;
    }
    return true;
}
void ComputePipeline::destroy(Context& c) {
    if (pool) vkDestroyDescriptorPool(c.device(), pool, nullptr); if (pipe) vkDestroyPipeline(c.device(), pipe, nullptr);
    if (layout) vkDestroyPipelineLayout(c.device(), layout, nullptr); if (setLayout) vkDestroyDescriptorSetLayout(c.device(), setLayout, nullptr);
    pool = VK_NULL_HANDLE; pipe = VK_NULL_HANDLE; layout = VK_NULL_HANDLE; setLayout = VK_NULL_HANDLE; set = VK_NULL_HANDLE;
}
void ComputePipeline::bindBuffer(Context& c, uint32_t binding, const Buffer& b) {
    VkDescriptorBufferInfo bi = { b.buf, 0, VK_WHOLE_SIZE };
    VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = set; w.dstBinding = binding; w.descriptorCount = 1; w.descriptorType = bindings[binding]; w.pBufferInfo = &bi;
    vkUpdateDescriptorSets(c.device(), 1, &w, 0, nullptr);
}
void ComputePipeline::bindStorageImage(Context& c, uint32_t binding, const Image& im) {
    VkDescriptorImageInfo ii = { VK_NULL_HANDLE, im.view, VK_IMAGE_LAYOUT_GENERAL };
    VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = set; w.dstBinding = binding; w.descriptorCount = 1; w.descriptorType = bindings[binding]; w.pImageInfo = &ii;
    vkUpdateDescriptorSets(c.device(), 1, &w, 0, nullptr);
}
void ComputePipeline::dispatch(VkCommandBuffer cb, uint32_t gx, uint32_t gy, uint32_t gz, const void* push) const {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    if (set) vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, nullptr);
    if (push && pushBytes) vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, pushBytes, push);
    vkCmdDispatch(cb, gx, gy, gz);
}

// ---------------------------------------------------------- platform seam ---
bool createSurface(Context& c, const NativeWindow& w, VkSurfaceKHR& out, std::string& err) {
    out = VK_NULL_HANDLE;
#if defined(_WIN32)
    if (!vkCreateWin32SurfaceKHR) { err = "no VK_KHR_win32_surface (create the context with Options::surface)"; return false; }
    VkWin32SurfaceCreateInfoKHR sc = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
    sc.hinstance = (HINSTANCE)w.display; sc.hwnd = (HWND)w.window;
    VkResult r = vkCreateWin32SurfaceKHR(c.instance(), &sc, nullptr, &out);
    if (r != VK_SUCCESS) { err = std::string("vkCreateWin32SurfaceKHR: ") + resultName(r); return false; }
#else
    (void)w; err = "no window surface on this platform yet (xcb/Wayland/Metal go here)"; return false;
#endif
    VkBool32 ok = VK_FALSE; vkGetPhysicalDeviceSurfaceSupportKHR(c.physical(), c.queueFamily(), out, &ok);
    if (!ok) { vkDestroySurfaceKHR(c.instance(), out, nullptr); out = VK_NULL_HANDLE; err = "the graphics queue cannot present to this window"; return false; }
    return true;
}

double timeGpu(Context& c, const std::function<void(VkCommandBuffer)>& rec) {
    VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = 2;
    VkQueryPool qp; if (vkCreateQueryPool(c.device(), &qc, nullptr, &qp) != VK_SUCCESS) return -1;
    bool ok = c.submitAndWait([&](VkCommandBuffer cb) {
        vkCmdResetQueryPool(cb, qp, 0, 2); vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, 0);
        rec(cb); vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, 1); });
    uint64_t t[2] = {0, 0};
    if (ok) vkGetQueryPoolResults(c.device(), qp, 0, 2, sizeof t, t, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    vkDestroyQueryPool(c.device(), qp, nullptr);
    return ok ? (double)(t[1]-t[0])*c.timestampPeriod()*1e-6 : -1;
}

}} // namespace pm::gpu
