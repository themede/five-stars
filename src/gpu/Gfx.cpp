// Gfx.cpp - see Gfx.h.
#include "Gfx.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <intrin.h>

namespace pm { namespace gpu {

static double profNow() {
    static double inv = 0.0;
    LARGE_INTEGER t, f;
    if (inv == 0.0) { QueryPerformanceFrequency(&f); inv = 1000.0 / (double)f.QuadPart; }
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * inv;
}

static const VkPipelineStageFlags2 kShaderStages = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
static const VkDeviceSize kBlockSize = 64ull << 20;
static const VkDeviceSize kChunkSize = 32ull << 20;
static const size_t kSpareChunks = 4;             // kept for the next busy frame; loading a city takes twenty, once
static const VkDeviceSize kFlushStaging = 256ull << 20;

static VkDeviceSize alignUp(VkDeviceSize v, VkDeviceSize a) { return a ? (v + a - 1) / a * a : v; }

std::vector<std::wstring> shaderArgs() {
    std::vector<std::wstring> a = { L"-spirv", L"-fspv-target-env=vulkan1.3", L"-fvk-use-dx-layout", L"-fvk-use-dx-position-w" };
    auto reg = [&](wchar_t kind, int r, int binding, int set, int space = 0) {
        wchar_t buf[16];
        a.push_back(L"-fvk-bind-register");
        swprintf(buf, 16, L"%c%d", kind, r); a.push_back(buf);
        a.push_back(space ? L"1" : L"0");
        swprintf(buf, 16, L"%d", binding); a.push_back(buf);
        swprintf(buf, 16, L"%d", set); a.push_back(buf);
    };
    for (int i = 0; i < kCBSlots; ++i) {
        if (isDrawCB(i)) reg(L'b', i, i - kDrawCBFirst, 2);
        else reg(L'b', i, i, 0);
    }
    for (int i = 0; i < kTexSlots; ++i)  reg(L't', i, i, 1);
    for (int i = 0; i < kSampSlots; ++i) reg(L's', i, kTexSlots + i, 1);
    for (int i = 0; i < 3; ++i) reg(L't', i, i, 3, 1);       // the ray scene: space1, set 3
    reg(L's', 0, 3, 3, 1);
    return a;
}

static bool isDepthFormat(VkFormat f) {
    return f == VK_FORMAT_D32_SFLOAT || f == VK_FORMAT_D16_UNORM || f == VK_FORMAT_D24_UNORM_S8_UINT || f == VK_FORMAT_D32_SFLOAT_S8_UINT;
}
static uint32_t texelBytes(VkFormat f) {
    switch (f) {
        case VK_FORMAT_R8_UNORM: return 1;
        case VK_FORMAT_R16_SFLOAT: case VK_FORMAT_R8G8_UNORM: case VK_FORMAT_D16_UNORM: return 2;
        case VK_FORMAT_R16_UINT: return 2;
        case VK_FORMAT_R16G16B16A16_SFLOAT: case VK_FORMAT_R32G32_SFLOAT:
        case VK_FORMAT_R16G16B16A16_SNORM: case VK_FORMAT_R16G16B16A16_UNORM: return 8;
        case VK_FORMAT_R32G32B32A32_SFLOAT: case VK_FORMAT_R32G32B32A32_UINT: return 16;
        default: return 4;
    }
}

// Bytes of a 4x4 block, zero for a format that is not block compressed.
static uint32_t blockBytes(VkFormat f) {
    if (f == VK_FORMAT_BC1_RGB_UNORM_BLOCK || f == VK_FORMAT_BC1_RGB_SRGB_BLOCK || f == VK_FORMAT_BC1_RGBA_UNORM_BLOCK ||
        f == VK_FORMAT_BC1_RGBA_SRGB_BLOCK || f == VK_FORMAT_BC4_UNORM_BLOCK || f == VK_FORMAT_BC4_SNORM_BLOCK) return 8;
    return f >= VK_FORMAT_BC2_UNORM_BLOCK && f <= VK_FORMAT_BC7_SRGB_BLOCK ? 16 : 0;
}

// ================================================================== memory ==
MemoryStats Device::memoryStats(bool kinds) const {
    MemoryStats s;
    if (!m_ctx.device()) return s;
    s.localAllocated = m_localAllocated;
    s.localPeak = m_localPeak;
    if (kinds) for (const DeviceBuffer* b : m_liveBuf)
        (b->m_usage & BufAccel ? s.accels : b->m_usage & BufIndex ? s.indices : s.vertices) += b->m_alloc.size;
    if (kinds) for (const Texture* t : m_liveTex)
        (t->m_desc.usage & (UsageColor | UsageDepth | UsageStorage) ? s.targets : s.pictures) += t->m_alloc.size;
    for (const Chunk& c : m_chunks) s.rings += c.size;
    s.hasBudget = m_ctx.hasMemoryBudget();
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT };
    if (s.hasBudget) {
        VkPhysicalDeviceMemoryProperties2 props = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2 };
        props.pNext = &budget;
        vkGetPhysicalDeviceMemoryProperties2(m_ctx.physical(), &props);
    }
    const auto& mp = m_ctx.memoryProperties();
    for (uint32_t i = 0; i < mp.memoryHeapCount; ++i) {
        if (!(mp.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)) continue;
        s.localCapacity += mp.memoryHeaps[i].size;
        s.localUsage += budget.heapUsage[i];
        s.localBudget += budget.heapBudget[i];
    }
    return s;
}

// A mapped upload ring can also be in VRAM. Use the heap selected by Vulkan
// for the block, including when the allocator fell back to a host memory type.
static bool localHeap(const VkPhysicalDeviceMemoryProperties& mp, uint32_t type) {
    return (mp.memoryHeaps[mp.memoryTypes[type].heapIndex].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0;
}

bool Device::allocate(const VkMemoryRequirements& r, VkMemoryPropertyFlags want, bool linear, Allocation& out) {
    uint32_t type = m_ctx.memoryType(r.memoryTypeBits, want);
    if (type == UINT32_MAX) return false;
    auto carve = [&](int bi) -> bool {
        Block& b = m_blocks[(size_t)bi];
        for (auto it = b.free.begin(); it != b.free.end(); ++it) {
            const VkDeviceSize start = it->first, end = it->first + it->second;
            const VkDeviceSize off = alignUp(start, r.alignment);
            if (off + r.size > end) continue;
            b.free.erase(it);
            if (off > start) b.free[start] = off - start;
            if (off + r.size < end) b.free[off + r.size] = end - (off + r.size);
            out.mem = b.mem; out.offset = off; out.size = r.size; out.block = bi;
            out.map = b.map ? (char*)b.map + off : nullptr;
            return true;
        }
        return false;
    };
    const bool dedicated = r.size > kBlockSize / 2;
    if (!dedicated)
        for (int i = 0; i < (int)m_blocks.size(); ++i)
            if (m_blocks[(size_t)i].mem && !m_blocks[(size_t)i].dedicated && m_blocks[(size_t)i].type == type &&
                m_blocks[(size_t)i].linear == linear && carve(i)) return true;
    Block nb; nb.size = dedicated ? r.size : kBlockSize; nb.type = type; nb.linear = linear; nb.dedicated = dedicated;
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = nb.size; ai.memoryTypeIndex = type;
    VkMemoryAllocateFlagsInfo af = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO }; af.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    if (linear && m_ctx.addresses()) ai.pNext = &af;
    if (vkAllocateMemory(m_ctx.device(), &ai, nullptr, &nb.mem) != VK_SUCCESS) return false;
    const auto& mp = m_ctx.memoryProperties();
    if (localHeap(mp, type)) {
        m_localAllocated += nb.size;
        m_localPeak = std::max(m_localPeak, m_localAllocated);
    }
    if (mp.memoryTypes[type].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
        vkMapMemory(m_ctx.device(), nb.mem, 0, VK_WHOLE_SIZE, 0, &nb.map);
    nb.free[0] = nb.size;
    int slot = -1;
    for (int i = 0; i < (int)m_blocks.size(); ++i) if (!m_blocks[(size_t)i].mem) { slot = i; break; }
    if (slot < 0) { slot = (int)m_blocks.size(); m_blocks.push_back(Block()); }
    m_blocks[(size_t)slot] = nb;
    return carve(slot);
}

void Device::freeAllocation(Allocation& a) {
    if (a.block < 0 || a.block >= (int)m_blocks.size()) { a = Allocation(); return; }
    Block& b = m_blocks[(size_t)a.block];
    auto giveBack = [&] {
        if (b.map) vkUnmapMemory(m_ctx.device(), b.mem);
        vkFreeMemory(m_ctx.device(), b.mem, nullptr);
        if (localHeap(m_ctx.memoryProperties(), b.type)) m_localAllocated -= b.size;
        b = Block();
    };
    if (b.dedicated) { giveBack(); a = Allocation(); return; }
    VkDeviceSize off = a.offset, size = a.size;
    auto next = b.free.lower_bound(off);
    if (next != b.free.end() && off + size == next->first) { size += next->second; next = b.free.erase(next); }
    if (next != b.free.begin()) {
        auto prev = std::prev(next);
        if (prev->first + prev->second == off) { prev->second += size; off = prev->first; size = prev->second; }
        else b.free[off] = size;
    } else b.free[off] = size;
    a = Allocation();
    if (off == 0 && size == b.size) giveBack();          // nobody lives there any more
}

// ==================================================================== ring ==
int Device::newChunk(VkDeviceSize size) {
    Chunk c; c.size = size;
    VkBufferCreateInfo bc = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bc.size = size;
    bc.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    if (m_ctx.addresses()) bc.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (m_ctx.rayQuery()) bc.usage |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    if (vkCreateBuffer(m_ctx.device(), &bc, nullptr, &c.buf) != VK_SUCCESS) return -1;
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(m_ctx.device(), c.buf, &mr);
    // Prefer memory the GPU reads fast and the CPU can still write (resizable BAR);
    // plain host memory otherwise.
    if (!allocate(mr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, true, c.alloc) &&
        !allocate(mr, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, true, c.alloc)) {
        vkDestroyBuffer(m_ctx.device(), c.buf, nullptr); return -1;
    }
    vkBindBufferMemory(m_ctx.device(), c.buf, c.alloc.mem, c.alloc.offset);
    if (m_ctx.addresses()) { VkBufferDeviceAddressInfo da = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO }; da.buffer = c.buf; c.address = vkGetBufferDeviceAddress(m_ctx.device(), &da); }
    memset(c.alloc.map, 0, (size_t)kCBRange);        // the zero block unbound constant slots point at
    VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = m_pool; da.descriptorSetCount = 1; da.pSetLayouts = &m_set0;
    if (vkAllocateDescriptorSets(m_ctx.device(), &da, &c.set) != VK_SUCCESS) return -1;
    da.pSetLayouts = &m_set2;
    if (vkAllocateDescriptorSets(m_ctx.device(), &da, &c.set2) != VK_SUCCESS) return -1;
    VkDescriptorBufferInfo bi[kCBSlots]; VkWriteDescriptorSet w[kCBSlots];
    for (int i = 0; i < kCBSlots; ++i) {
        bi[i] = { c.buf, 0, kCBRange };
        w[i] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[i].dstSet = c.set; w[i].dstBinding = (uint32_t)i; w[i].descriptorCount = 1;
        w[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC; w[i].pBufferInfo = &bi[i];
    }
    vkUpdateDescriptorSets(m_ctx.device(), kCBSlots, w, 0, nullptr);
    for (int i = 0; i < kDrawCBCount; ++i) { w[i].dstSet = c.set2; w[i].dstBinding = (uint32_t)i; }
    vkUpdateDescriptorSets(m_ctx.device(), kDrawCBCount, w, 0, nullptr);
    for (int i = 0; i < (int)m_chunks.size(); ++i) if (!m_chunks[(size_t)i].buf) { m_chunks[(size_t)i] = c; return i; }
    m_chunks.push_back(c);
    return (int)m_chunks.size() - 1;
}

bool Device::ringAlloc(VkDeviceSize bytes, VkDeviceSize align, int& chunk, VkDeviceSize& offset, void*& ptr) {
    ensureFrame();
    Frame& f = m_frames[frameSlot()];
    // Every allocation leaves a constant buffer's range behind it, so any offset
    // can be handed to a dynamic uniform descriptor of kCBRange bytes.
    const VkDeviceSize need = std::max(bytes, (VkDeviceSize)kCBRange);
    for (;;) {
        Chunk& c = m_chunks[(size_t)f.chunks[(size_t)f.chunk]];
        VkDeviceSize off = alignUp(f.offset, align);
        if (off + need <= c.size) {
            chunk = f.chunks[(size_t)f.chunk]; offset = off; ptr = (char*)c.alloc.map + off;
            f.offset = off + bytes;
            return true;
        }
        if (f.chunk + 1 < (int)f.chunks.size()) { ++f.chunk; f.offset = kCBRange; continue; }
        int n = -1;
        if (need + kCBRange <= kChunkSize && !m_freeChunks.empty()) { n = m_freeChunks.back(); m_freeChunks.pop_back(); }
        else n = newChunk(std::max(kChunkSize, alignUp(need + 2 * kCBRange, 1 << 20)));
        if (n < 0) return false;
        f.chunks.push_back(n); f.chunk = (int)f.chunks.size() - 1; f.offset = kCBRange;
    }
}

// =============================================================== resources ==
View* Texture::srv() {
    if (!m_srv) {
        VkImageViewType t = VK_IMAGE_VIEW_TYPE_2D;
        if (m_desc.samples > 1) t = VK_IMAGE_VIEW_TYPE_2D;
        else if (m_desc.cube) t = m_desc.layers > 6 ? VK_IMAGE_VIEW_TYPE_CUBE_ARRAY : VK_IMAGE_VIEW_TYPE_CUBE;
        else if (m_desc.layers > 1) t = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
        m_srv = view(t, 0, m_desc.mips, 0, m_desc.layers);
    }
    return m_srv;
}
View* Texture::target(uint32_t mip, uint32_t layer) { return view(VK_IMAGE_VIEW_TYPE_2D, mip, 1, layer, 1); }
View* Texture::view(VkImageViewType type, uint32_t baseMip, uint32_t mips, uint32_t baseLayer, uint32_t layers) {
    for (View* v : m_views)
        if (v->type == type && v->baseMip == baseMip && v->mipCount == mips && v->baseLayer == baseLayer && v->layerCount == layers) return v;
    View* v = new View;
    v->tex = this; v->type = type; v->baseMip = baseMip; v->mipCount = mips; v->baseLayer = baseLayer; v->layerCount = layers;
    v->handle = m_dev->makeView(this, type, baseMip, mips, baseLayer, layers);
    m_views.push_back(v);
    return v;
}
void Texture::release() { if (m_dev) m_dev->destroyLater(this); }

bool DeviceBuffer::read(void* dst, size_t bytes, size_t offset) {
    if (!m_alloc.map || offset + bytes > m_size) return false;
    VkMappedMemoryRange r = { VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE }; r.memory = m_alloc.mem; r.offset = 0; r.size = VK_WHOLE_SIZE;
    vkInvalidateMappedMemoryRanges(m_dev->vk().device(), 1, &r);
    memcpy(dst, (const char*)m_alloc.map + offset, bytes);
    return true;
}
void DeviceBuffer::release() { if (m_dev) m_dev->destroyLater(this); }

void ConstantBuffer::update(const void* data, size_t bytes) {
    if (bytes > m_data.size()) m_data.resize(bytes);
    memcpy(m_data.data(), data, bytes);
    m_dirty = true;
}
void ConstantBuffer::release() { if (m_dev) m_dev->destroyLater(this); }
void Program::release() { if (m_dev) m_dev->destroyLater(this); }

VkImageView Device::makeView(Texture* t, VkImageViewType type, uint32_t baseMip, uint32_t mips, uint32_t baseLayer, uint32_t layers) {
    VkImageViewCreateInfo vc = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vc.image = t->m_image; vc.viewType = type; vc.format = t->m_desc.format;
    vc.subresourceRange = { t->m_aspect, baseMip, mips, baseLayer, layers };
    VkImageView v = VK_NULL_HANDLE;
    if (vkCreateImageView(m_ctx.device(), &vc, nullptr, &v) != VK_SUCCESS) fprintf(stderr, "[gfx] vkCreateImageView failed\n");
    return v;
}

Texture* Device::createTexture(const TextureDesc& desc, const void* const* data, bool genMips) {
    TextureDesc d = desc;
    if (d.mips == 0) { uint32_t m = 1, s = std::max(d.width, d.height); while (s > 1) { s >>= 1; ++m; } d.mips = m; }
    Texture* t = new Texture; t->m_dev = this; t->m_desc = d; t->m_uid = m_nextUid++;
    t->m_aspect = isDepthFormat(d.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    VkImageCreateInfo ic = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ic.imageType = VK_IMAGE_TYPE_2D; ic.format = d.format;
    ic.extent = { d.width, d.height, 1 }; ic.mipLevels = d.mips; ic.arrayLayers = d.layers; ic.samples = (VkSampleCountFlagBits)d.samples;
    ic.tiling = VK_IMAGE_TILING_OPTIMAL; ic.sharingMode = VK_SHARING_MODE_EXCLUSIVE; ic.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    ic.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    if (d.usage & UsageColor) ic.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (d.usage & UsageDepth) ic.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    if (d.usage & UsageStorage) ic.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
    if (d.cube) ic.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    if (vkCreateImage(m_ctx.device(), &ic, nullptr, &t->m_image) != VK_SUCCESS) { m_err = "vkCreateImage failed"; delete t; return nullptr; }
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(m_ctx.device(), t->m_image, &mr);
    if (!allocate(mr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, false, t->m_alloc)) {
        vkDestroyImage(m_ctx.device(), t->m_image, nullptr); m_err = "out of GPU memory for a texture"; delete t; return nullptr;
    }
    vkBindImageMemory(m_ctx.device(), t->m_image, t->m_alloc.mem, t->m_alloc.offset);
    t->m_sub.resize((size_t)d.layers * d.mips);
    m_liveTex.insert(t);

    if (data) {
        const VkDeviceSize layerBytes = (VkDeviceSize)d.width * d.height * texelBytes(d.format);
        int chunk; VkDeviceSize off; void* ptr;
        if (!ringAlloc(layerBytes * d.layers, 16, chunk, off, ptr)) { m_err = "staging ring exhausted"; return t; }
        for (uint32_t l = 0; l < d.layers; ++l) memcpy((char*)ptr + layerBytes * l, data[l], (size_t)layerBytes);
        VkCommandBuffer up = uploadCmd();
        use(up, t, 0, 1, 0, d.layers, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
        flushBarriers(up);
        std::vector<VkBufferImageCopy> regions(d.layers);
        for (uint32_t l = 0; l < d.layers; ++l) {
            VkBufferImageCopy& r = regions[l]; r = {};
            r.bufferOffset = off + layerBytes * l;
            r.imageSubresource = { t->m_aspect, 0, l, 1 };
            r.imageExtent = { d.width, d.height, 1 };
        }
        vkCmdCopyBufferToImage(up, m_chunks[(size_t)chunk].buf, t->m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, d.layers, regions.data());
        if (genMips && d.mips > 1) recordMips(up, t);
        use(up, t, 0, d.mips, 0, d.layers, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaderStages, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, false);
        flushBarriers(up);
        m_stagingBytes += layerBytes * d.layers;
        if (m_stagingBytes > kFlushStaging) flush();
    }
    return t;
}

Texture* Device::createTextureMips(const TextureDesc& desc, const void* const* data) {
    if (blockBytes(desc.format) && !m_ctx.features().textureCompressionBC) { m_err = "the GPU has no BC textures"; return nullptr; }
    Texture* t = createTexture(desc);
    if (!t || !data) return t;
    const TextureDesc& d = t->m_desc;
    const uint32_t block = blockBytes(d.format);
    auto mipBytes = [&](uint32_t m) -> VkDeviceSize {
        return block ? (VkDeviceSize)((t->width(m) + 3) / 4) * ((t->height(m) + 3) / 4) * block
                     : (VkDeviceSize)t->width(m) * t->height(m) * texelBytes(d.format);
    };
    // A layer at a time: a large array would not fit one staging chunk's worth.
    for (uint32_t l = 0; l < d.layers; ++l) {
        VkDeviceSize total = 0;
        for (uint32_t m = 0; m < d.mips; ++m) total += alignUp(mipBytes(m), 16);
        int chunk; VkDeviceSize off; void* ptr;
        if (!ringAlloc(total, 16, chunk, off, ptr)) { m_err = "staging ring exhausted"; t->release(); return nullptr; }
        std::vector<VkBufferImageCopy> regions(d.mips);
        VkDeviceSize at = 0;
        for (uint32_t m = 0; m < d.mips; ++m) {
            memcpy((char*)ptr + at, data[(size_t)l * d.mips + m], (size_t)mipBytes(m));
            VkBufferImageCopy& r = regions[m]; r = {};
            r.bufferOffset = off + at;
            r.imageSubresource = { t->m_aspect, m, l, 1 };
            r.imageExtent = { t->width(m), t->height(m), 1 };
            at += alignUp(mipBytes(m), 16);
        }
        VkCommandBuffer up = uploadCmd();
        use(up, t, 0, d.mips, l, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
        flushBarriers(up);
        vkCmdCopyBufferToImage(up, m_chunks[(size_t)chunk].buf, t->m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, d.mips, regions.data());
        use(up, t, 0, d.mips, l, 1, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaderStages, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, false);
        flushBarriers(up);
        m_stagingBytes += total;
        if (m_stagingBytes > kFlushStaging) flush();
    }
    return t;
}

DeviceBuffer* Device::createBuffer(VkDeviceSize bytes, uint32_t usage, const void* data) {
    DeviceBuffer* b = new DeviceBuffer; b->m_dev = this; b->m_size = bytes; b->m_usage = usage; b->m_uid = m_nextUid++;
    VkBufferCreateInfo bc = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bc.size = bytes ? bytes : 4; bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    bc.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    if (usage & BufVertex) bc.usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (usage & BufIndex)  bc.usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    const bool byAddress = m_ctx.addresses() && (usage & (BufVertex | BufIndex | BufStorage | BufAccel));
    if (byAddress) {
        bc.usage |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        if (usage & (BufVertex | BufIndex | BufStorage)) bc.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | (m_ctx.rayQuery() ? VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR : 0);
        if (usage & BufAccel) bc.usage |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR;
    }
    if (vkCreateBuffer(m_ctx.device(), &bc, nullptr, &b->m_buf) != VK_SUCCESS) { delete b; return nullptr; }
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(m_ctx.device(), b->m_buf, &mr);
    bool ok = (usage & BufReadback)
        ? (allocate(mr, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT, true, b->m_alloc) ||
           allocate(mr, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, true, b->m_alloc))
        : allocate(mr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, true, b->m_alloc);
    if (!ok) { vkDestroyBuffer(m_ctx.device(), b->m_buf, nullptr); delete b; m_err = "out of GPU memory for a buffer"; return nullptr; }
    vkBindBufferMemory(m_ctx.device(), b->m_buf, b->m_alloc.mem, b->m_alloc.offset);
    if (byAddress) { VkBufferDeviceAddressInfo da = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO }; da.buffer = b->m_buf; b->m_addr = vkGetBufferDeviceAddress(m_ctx.device(), &da); }
    m_liveBuf.insert(b);
    if (data && bytes) updateBuffer(b, data, bytes);
    return b;
}

void Device::updateBuffer(DeviceBuffer* b, const void* data, VkDeviceSize bytes) {
    if (!b || !data || !bytes) return;
    bytes = std::min(bytes, b->m_size);
    ++b->m_version;
    int chunk; VkDeviceSize off; void* ptr;
    if (!ringAlloc(bytes, 16, chunk, off, ptr)) return;
    memcpy(ptr, data, (size_t)bytes);
    VkBufferCopy c = { off, 0, bytes };
    if (!b->m_bound) {
        // Nothing has drawn from it yet: the copy can run ahead of the frame.
        vkCmdCopyBuffer(uploadCmd(), m_chunks[(size_t)chunk].buf, b->m_buf, 1, &c);
        m_stagingBytes += bytes;
        if (m_stagingBytes > kFlushStaging) flush();
        return;
    }
    // A mesh rewritten every frame: in order with the draws, as D3D's map was.
    endRendering();
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    const VkPipelineStageFlags2 rays = m_raysActive ? VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT : 0;
    memoryBarrier(cmd, VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT | rays, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkCmdCopyBuffer(cmd, m_chunks[(size_t)chunk].buf, b->m_buf, 1, &c);
    memoryBarrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT | rays,
                  VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT | (m_raysActive ? VK_ACCESS_2_SHADER_READ_BIT : 0));
}

void Device::updateTexture(Texture* t, uint32_t layer, const void* data) {
    if (t) updateTexture(t, layer, 0, 0, t->m_desc.width, t->m_desc.height, data);
}

void Device::updateTexture(Texture* t, uint32_t layer, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void* data) {
    if (!t || !data || layer >= t->m_desc.layers || !m_ready || !w || !h || x + w > t->m_desc.width || y + h > t->m_desc.height) return;
    const VkDeviceSize bytes = (VkDeviceSize)w * h * texelBytes(t->m_desc.format);
    int chunk; VkDeviceSize off; void* ptr;
    if (!ringAlloc(bytes, 16, chunk, off, ptr)) return;
    memcpy(ptr, data, (size_t)bytes);
    endRendering();
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    use(cmd, t, 0, 1, layer, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
    flushBarriers(cmd);
    VkBufferImageCopy r = {};
    r.bufferOffset = off; r.imageSubresource = { t->m_aspect, 0, layer, 1 }; r.imageOffset = { (int32_t)x, (int32_t)y, 0 }; r.imageExtent = { w, h, 1 };
    vkCmdCopyBufferToImage(cmd, m_chunks[(size_t)chunk].buf, t->m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    m_stagingBytes += bytes;
}

ConstantBuffer* Device::createConstantBuffer(uint32_t bytes) {
    ConstantBuffer* c = new ConstantBuffer; c->m_dev = this; c->m_data.assign(bytes, 0);
    m_liveCB.insert(c);
    return c;
}

Sampler* Device::sampler(const SamplerDesc& d) {
    uint64_t key = (uint64_t)d.filter | ((uint64_t)d.mip << 4) | ((uint64_t)d.address << 8) | ((uint64_t)(d.anisotropy * 4.0f) << 12) |
                   ((uint64_t)d.compare << 24) | ((uint64_t)d.compareOp << 28) | ((uint64_t)d.border << 36) |
                   ((uint64_t)(uint8_t)(int8_t)(d.mipBias * 16.0f) << 40) | ((uint64_t)(std::min(d.maxLod, 32.0f) * 8.0f) << 48);
    auto it = m_samplers.find(key);
    if (it != m_samplers.end()) return it->second;
    VkSamplerCreateInfo sc = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    sc.magFilter = sc.minFilter = d.filter; sc.mipmapMode = d.mip;
    sc.addressModeU = sc.addressModeV = sc.addressModeW = d.address;
    sc.anisotropyEnable = (d.anisotropy > 1.0f && m_ctx.features().samplerAnisotropy) ? VK_TRUE : VK_FALSE;
    sc.maxAnisotropy = std::min(d.anisotropy, m_ctx.props().limits.maxSamplerAnisotropy);
    sc.compareEnable = d.compare ? VK_TRUE : VK_FALSE; sc.compareOp = d.compareOp;
    sc.minLod = 0.0f; sc.maxLod = d.maxLod >= 32.0f ? VK_LOD_CLAMP_NONE : d.maxLod; sc.mipLodBias = d.mipBias; sc.borderColor = d.border;
    Sampler* s = new Sampler;
    vkCreateSampler(m_ctx.device(), &sc, nullptr, &s->handle);
    m_samplers[key] = s;
    return s;
}

// ------------------------------------------------------------ reflection ---
// Just enough SPIR-V to know what a stage reads: which slots, what kind of
// texture in each, how big each constant buffer is, and which semantic sits at
// which location.
namespace {
struct Spirv {
    struct Deco { int set = -1, binding = -1, location = -1, builtin = -1, arrayStride = 0; size_t locWord = 0; };
    struct MemberDeco { uint32_t offset = 0; uint32_t matrixStride = 0; bool rowMajor = false; };
    std::unordered_map<uint32_t, std::string> names;
    std::unordered_map<uint32_t, Deco> deco;
    std::unordered_map<uint64_t, MemberDeco> member;            // (struct << 32) | index
    std::unordered_map<uint32_t, std::vector<uint32_t>> types;  // id -> instruction words from the opcode on
    std::unordered_map<uint32_t, uint32_t> constants;
    struct Var { uint32_t id, type, storage; };
    std::vector<Var> vars;

    bool parse(const std::vector<uint32_t>& w) {
        if (w.size() < 5 || w[0] != 0x07230203u) return false;
        for (size_t i = 5; i < w.size();) {
            const uint32_t op = w[i] & 0xFFFFu, n = w[i] >> 16;
            if (n == 0 || i + n > w.size()) return false;
            const uint32_t* a = &w[i + 1];
            switch (op) {
                case 5: names[a[0]] = (const char*)&a[1]; break;                       // OpName
                case 71: {                                                             // OpDecorate
                    Deco& d = deco[a[0]];
                    if (a[1] == 33) d.binding = (int)a[2];
                    else if (a[1] == 34) d.set = (int)a[2];
                    else if (a[1] == 30) { d.location = (int)a[2]; d.locWord = i + 3; }
                    else if (a[1] == 11) d.builtin = (int)a[2];
                    else if (a[1] == 6) d.arrayStride = (int)a[2];
                    break;
                }
                case 72: {                                                             // OpMemberDecorate
                    MemberDeco& m = member[((uint64_t)a[0] << 32) | a[1]];
                    if (a[2] == 35) m.offset = a[3];
                    else if (a[2] == 7) m.matrixStride = a[3];
                    else if (a[2] == 4) m.rowMajor = true;
                    break;
                }
                case 43: if (n >= 4) constants[a[1]] = a[2]; break;                   // OpConstant
                case 59: vars.push_back({ a[1], a[0], a[2] }); break;                 // OpVariable
                default:
                    if (op >= 19 && op <= 39) types[a[0]] = std::vector<uint32_t>(&w[i], &w[i] + n);
                    break;
            }
            i += n;
        }
        return true;
    }
    const std::vector<uint32_t>* type(uint32_t id) const { auto it = types.find(id); return it == types.end() ? nullptr : &it->second; }
    uint32_t pointee(uint32_t ptrType) const { auto t = type(ptrType); return (t && ((*t)[0] & 0xFFFF) == 32) ? (*t)[3] : 0; }
    // Bytes a type covers in a constant buffer, padding included.
    uint32_t sizeOf(uint32_t id, uint32_t matrixStride = 0, bool rowMajor = false) const {
        auto t = type(id); if (!t) return 0;
        const uint32_t op = (*t)[0] & 0xFFFF;
        switch (op) {
            case 21: case 22: return (*t)[2] / 8;                                      // int, float
            case 23: return (*t)[3] * sizeOf((*t)[2]);                                 // vector
            case 24: {                                                                  // matrix
                auto col = type((*t)[2]); const uint32_t cols = (*t)[3], rows = col ? (*col)[3] : 4;
                return (rowMajor ? rows : cols) * (matrixStride ? matrixStride : 16);
            }
            case 28: {                                                                  // array
                auto c = constants.find((*t)[3]); const uint32_t len = c == constants.end() ? 1 : c->second;
                auto d = deco.find(id); const uint32_t stride = (d != deco.end() && d->second.arrayStride) ? (uint32_t)d->second.arrayStride : sizeOf((*t)[2], matrixStride, rowMajor);
                return len * stride;
            }
            case 30: {                                                                  // struct
                uint32_t end = 0;
                for (size_t m = 2; m < t->size(); ++m) {
                    auto md = member.find(((uint64_t)id << 32) | (uint32_t)(m - 2));
                    const uint32_t off = md == member.end() ? 0 : md->second.offset;
                    const uint32_t sz = sizeOf((*t)[m], md == member.end() ? 0 : md->second.matrixStride, md != member.end() && md->second.rowMajor);
                    end = std::max(end, off + sz);
                }
                return end;
            }
            default: return 0;
        }
    }
};

// "in.var.TEXCOORD1" -> ("TEXCOORD", 1)
static bool semanticOf(const std::string& name, const char* prefix, std::string& sem, uint32_t& index) {
    const size_t pl = strlen(prefix);
    if (name.compare(0, pl, prefix) != 0) return false;
    std::string s = name.substr(pl);
    size_t e = s.size(); while (e > 0 && s[e - 1] >= '0' && s[e - 1] <= '9') --e;
    index = e < s.size() ? (uint32_t)atoi(s.c_str() + e) : 0;
    sem = s.substr(0, e);
    for (char& c : sem) c = (char)toupper((unsigned char)c);
    return true;
}
} // namespace

Program* Device::createProgram(const std::vector<uint32_t>& vsCode, const char* vsEntry,
                               const std::vector<uint32_t>& psCodeIn, const char* psEntry,
                               const VertexElement* layout, uint32_t count, std::string& error) {
    Spirv vs, ps;
    if (!vs.parse(vsCode)) { error = "vertex shader is not SPIR-V"; return nullptr; }
    std::vector<uint32_t> psCode = psCodeIn;
    if (!psCode.empty() && !ps.parse(psCode)) { error = "pixel shader is not SPIR-V"; return nullptr; }

    Program* p = new Program; p->m_dev = this; p->m_id = m_nextProgramId++;
    p->m_vsEntry = vsEntry; p->m_psEntry = psEntry ? psEntry : "";

    // Resources of both stages: one table, as the layout has one.
    auto collect = [&](const Spirv& s) -> bool {
        for (const Spirv::Var& v : s.vars) {
            if (v.storage != 0 && v.storage != 2) continue;               // UniformConstant, Uniform
            auto d = s.deco.find(v.id); if (d == s.deco.end() || d->second.binding < 0) continue;
            const int set = d->second.set, b = d->second.binding;
            if (set == 3) {
                if (!m_set3) { error = "the shader traces rays and this GPU cannot"; return false; }
                p->m_usesRays = true; continue;
            }
            const uint32_t pt = s.pointee(v.type);
            auto t = s.type(pt); if (!t) continue;
            const uint32_t op = (*t)[0] & 0xFFFF;
            if (op == 30 && ((set == 0 && b < kCBSlots && !isDrawCB(b)) || (set == 2 && b < kDrawCBCount))) {
                const int slot = set == 2 ? kDrawCBFirst + b : b;
                p->m_cbMask |= 1u << slot;
                p->m_cbBytes[slot] = std::max(p->m_cbBytes[slot], s.sizeOf(pt));
                if (p->m_cbBytes[slot] > kCBRange) { error = "a constant buffer is larger than kCBRange"; return false; }
            } else if (set == 1 && op == 25 && b < kTexSlots) {               // OpTypeImage
                const uint32_t dim = (*t)[3], arrayed = (*t)[5], ms = (*t)[6];
                VkImageViewType vt = VK_IMAGE_VIEW_TYPE_2D;
                if (dim == 3) vt = arrayed ? VK_IMAGE_VIEW_TYPE_CUBE_ARRAY : VK_IMAGE_VIEW_TYPE_CUBE;
                else if (dim == 1) vt = arrayed ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
                else { error = "only 2D, 2D array and cube textures are supported"; return false; }
                p->m_texMask |= 1u << b; p->m_texType[b] = vt; p->m_texMS[b] = ms != 0;
            } else if (set == 1 && op == 26 && b >= kTexSlots && b < kTexSlots + kSampSlots) {
                p->m_sampMask |= 1u << (b - kTexSlots);
            } else {
                error = "a shader resource is outside the engine's slots (b0-b11, t0-t20, s0-s5)"; return false;
            }
        }
        return true;
    };
    if (!collect(vs) || (!psCode.empty() && !collect(ps))) { delete p; return nullptr; }

    // Vertex inputs, matched to the layout by semantic.
    for (const Spirv::Var& v : vs.vars) {
        if (v.storage != 1) continue;
        auto d = vs.deco.find(v.id); if (d == vs.deco.end() || d->second.builtin >= 0 || d->second.location < 0) continue;
        std::string sem; uint32_t idx = 0;
        auto nm = vs.names.find(v.id);
        if (nm == vs.names.end() || !semanticOf(nm->second, "in.var.", sem, idx)) { error = "vertex input without a semantic name"; delete p; return nullptr; }
        const VertexElement* e = nullptr;
        for (uint32_t i = 0; i < count; ++i) {
            std::string es = layout[i].semantic; for (char& c : es) c = (char)toupper((unsigned char)c);
            if (es == sem && layout[i].index == idx) { e = &layout[i]; break; }
        }
        if (!e) { error = "the vertex layout has no " + sem + std::to_string(idx) + " for " + vsEntry; delete p; return nullptr; }
        const uint32_t stream = e->stream ? 1u : 0u;
        p->m_attrs.push_back({ (uint32_t)d->second.location, stream, e->format, e->offset });
        p->m_streams |= 1u << stream;
        if (e->perInstance) p->m_rate[stream] = VK_VERTEX_INPUT_RATE_INSTANCE;
    }

    // Link the stages by semantic, as D3D does: a pixel shader input takes the
    // location the vertex shader wrote that semantic to.
    if (!psCode.empty()) {
        std::unordered_map<std::string, int> written;
        for (const Spirv::Var& v : vs.vars) {
            if (v.storage != 3) continue;
            auto d = vs.deco.find(v.id); auto nm = vs.names.find(v.id);
            if (d == vs.deco.end() || d->second.location < 0 || nm == vs.names.end()) continue;
            std::string sem; uint32_t idx;
            if (semanticOf(nm->second, "out.var.", sem, idx)) written[sem + std::to_string(idx)] = d->second.location;
        }
        for (const Spirv::Var& v : ps.vars) {
            if (v.storage != 1) continue;
            auto d = ps.deco.find(v.id); auto nm = ps.names.find(v.id);
            if (d == ps.deco.end() || d->second.location < 0 || nm == ps.names.end()) continue;
            std::string sem; uint32_t idx;
            if (!semanticOf(nm->second, "in.var.", sem, idx)) continue;
            auto w = written.find(sem + std::to_string(idx));
            if (w == written.end()) { error = std::string(psEntry) + " reads " + sem + std::to_string(idx) + " which " + vsEntry + " does not write"; delete p; return nullptr; }
            if (w->second != d->second.location) psCode[d->second.locWord] = (uint32_t)w->second;
        }
    }

    auto module = [&](const std::vector<uint32_t>& code) {
        VkShaderModuleCreateInfo sc = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; sc.codeSize = code.size() * 4; sc.pCode = code.data();
        VkShaderModule m = VK_NULL_HANDLE; vkCreateShaderModule(m_ctx.device(), &sc, nullptr, &m); return m;
    };
    p->m_vs = module(vsCode);
    if (!psCode.empty()) p->m_ps = module(psCode);
    if (!p->m_vs || (!psCode.empty() && !p->m_ps)) { error = "vkCreateShaderModule failed"; destroyNow({ 0, nullptr, nullptr, p, nullptr }); return nullptr; }
    m_liveProg.insert(p);
    return p;
}

// ============================================================ destruction ==
void Device::destroyLater(Texture* t) {
    if (!t) return;
    for (int i = 0; i < kTexSlots; ++i) if (m_tex[i] && m_tex[i]->tex == t) { m_tex[i] = nullptr; m_bindDirty = true; }
    for (int i = 0; i < m_rtCount; ++i) if (m_rt[i] && m_rt[i]->tex == t) { endRendering(); m_rt[i] = nullptr; }
    if (m_ds && m_ds->tex == t) { endRendering(); m_ds = nullptr; }
    for (int i = 0; i < kTexSlots; ++i) if (m_pushedTex[i] && m_pushedTex[i]->tex == t) { m_pushedTex[i] = nullptr; m_pushDirty = true; }
    m_dead.push_back({ m_frame, t, nullptr, nullptr, nullptr });
}
void Device::destroyLater(DeviceBuffer* b) {
    if (!b) return;
    if (m_vb == b->m_buf) m_vb = VK_NULL_HANDLE;
    if (m_ib == b->m_buf) m_ib = VK_NULL_HANDLE;
    if (m_boundVb == b->m_buf) m_boundVb = VK_NULL_HANDLE;
    if (m_boundIb == b->m_buf) m_boundIb = VK_NULL_HANDLE;
    m_dead.push_back({ m_frame, nullptr, b, nullptr, nullptr });
}
void Device::destroyLater(Program* p) {
    if (!p) return;
    if (m_program == p) m_program = nullptr;
    if (m_pushedFor == p) { m_pushedFor = nullptr; m_pushDirty = true; }
    m_dead.push_back({ m_frame, nullptr, nullptr, p, nullptr });
}
void Device::destroyLater(ConstantBuffer* c) {
    if (!c) return;
    for (int i = 0; i < kCBSlots; ++i) if (m_cb[i] == c) m_cb[i] = nullptr;
    m_dead.push_back({ m_frame, nullptr, nullptr, nullptr, c });
}
void Device::destroyNow(const Dead& d) {
    VkDevice dev = m_ctx.device();
    if (d.tex) {
        m_rdEpoch = 0;   // its views' addresses may come back as new ones
        for (View* v : d.tex->m_views) { if (v->handle) vkDestroyImageView(dev, v->handle, nullptr); delete v; }
        if (!d.tex->m_external) { if (d.tex->m_image) vkDestroyImage(dev, d.tex->m_image, nullptr); freeAllocation(d.tex->m_alloc); }
        m_liveTex.erase(d.tex);
        delete d.tex;
    }
    if (d.buf) { if (d.buf->m_accel) vkDestroyAccelerationStructureKHR(dev, d.buf->m_accel, nullptr); if (d.buf->m_buf) vkDestroyBuffer(dev, d.buf->m_buf, nullptr); freeAllocation(d.buf->m_alloc); m_liveBuf.erase(d.buf); delete d.buf; }
    if (d.prog) {
        for (auto it = m_pipes.begin(); it != m_pipes.end();) {
            if (it->first.program == d.prog->m_id) { vkDestroyPipeline(dev, it->second, nullptr); it = m_pipes.erase(it); }
            else ++it;
        }
        if (d.prog->m_vs) vkDestroyShaderModule(dev, d.prog->m_vs, nullptr);
        if (d.prog->m_ps) vkDestroyShaderModule(dev, d.prog->m_ps, nullptr);
        m_liveProg.erase(d.prog);
        delete d.prog;
    }
    if (d.cb) { m_liveCB.erase(d.cb); delete d.cb; }
}
void Device::collect(uint64_t completed) {
    size_t keep = 0;
    for (size_t i = 0; i < m_dead.size(); ++i) {
        if (m_dead[i].frame <= completed) destroyNow(m_dead[i]);
        else m_dead[keep++] = m_dead[i];
    }
    m_dead.resize(keep);
}

// ================================================================ device ===
uint32_t Device::maxSamples(VkFormat) const {
    const VkPhysicalDeviceLimits& l = m_ctx.props().limits;
    const VkSampleCountFlags c = l.framebufferColorSampleCounts & l.framebufferDepthSampleCounts & l.sampledImageColorSampleCounts;
    for (uint32_t s = 8; s > 1; s >>= 1) if (c & s) return s;
    return 1;
}
bool Device::formatRenders(VkFormat f) const {
    VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(m_ctx.physical(), f, &fp);
    return (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) != 0;
}

bool Device::init(const Desc& d) {
    m_width = std::max(1, d.width); m_height = std::max(1, d.height);
    Context::Options o; o.validation = d.validation; o.surface = d.window.window != nullptr;
    if (!m_ctx.init(o)) { m_err = m_ctx.lastError(); return false; }
    if (!m_ctx.pushDescriptors() || m_ctx.maxPushDescriptors() < (uint32_t)(kTexSlots + kSampSlots)) {
        m_err = "the GPU lacks VK_KHR_push_descriptor with enough descriptors"; return false;
    }
    m_uboAlign = std::max<VkDeviceSize>(16, m_ctx.props().limits.minUniformBufferOffsetAlignment);
    VkDevice dev = m_ctx.device();

    // ---- layouts: set 0 constant buffers, set 1 textures and samplers ----
    {
        VkDescriptorSetLayoutBinding b[kCBSlots];
        for (int i = 0; i < kCBSlots; ++i) {
            b[i] = {}; b[i].binding = (uint32_t)i; b[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
            b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lc.bindingCount = kCBSlots; lc.pBindings = b;
        if (vkCreateDescriptorSetLayout(dev, &lc, nullptr, &m_set0) != VK_SUCCESS) { m_err = "set 0 layout"; return false; }
    }
    {
        VkDescriptorSetLayoutBinding b[kTexSlots + kSampSlots];
        for (int i = 0; i < kTexSlots + kSampSlots; ++i) {
            b[i] = {}; b[i].binding = (uint32_t)i;
            b[i].descriptorType = i < kTexSlots ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLER;
            b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        lc.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR; lc.bindingCount = kTexSlots + kSampSlots; lc.pBindings = b;
        if (vkCreateDescriptorSetLayout(dev, &lc, nullptr, &m_set1) != VK_SUCCESS) { m_err = "set 1 layout"; return false; }
    }
    {
        VkDescriptorSetLayoutBinding b[kDrawCBCount];
        for (int i = 0; i < kDrawCBCount; ++i) {
            b[i] = {}; b[i].binding = (uint32_t)i; b[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
            b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lc.bindingCount = kDrawCBCount; lc.pBindings = b;
        if (vkCreateDescriptorSetLayout(dev, &lc, nullptr, &m_set2) != VK_SUCCESS) { m_err = "set 2 layout"; return false; }
    }
    {
        if (m_ctx.rayQuery() && m_ctx.props().limits.maxPerStageDescriptorSampledImages >= kRayTextures + kTexSlots) {
            VkDescriptorSetLayoutBinding b[4] = {};
            const VkDescriptorType types[4] = { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_SAMPLER };
            for (uint32_t i = 0; i < 4; ++i) { b[i].binding = i; b[i].descriptorType = types[i]; b[i].descriptorCount = i == 2 ? kRayTextures : 1; b[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; }
            const VkDescriptorBindingFlags bf[4] = { 0, 0, VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT, 0 };
            VkDescriptorSetLayoutBindingFlagsCreateInfo fi = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO }; fi.bindingCount = 4; fi.pBindingFlags = bf;
            VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lc.pNext = &fi; lc.bindingCount = 4; lc.pBindings = b;
            if (vkCreateDescriptorSetLayout(dev, &lc, nullptr, &m_set3) != VK_SUCCESS) m_set3 = VK_NULL_HANDLE;
        }
        VkDescriptorSetLayout sets[4] = { m_set0, m_set1, m_set2, m_set3 };
        VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pl.setLayoutCount = m_set3 ? 4 : 3; pl.pSetLayouts = sets;
        if (vkCreatePipelineLayout(dev, &pl, nullptr, &m_layout) != VK_SUCCESS) { m_err = "pipeline layout"; return false; }
        VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 64 * (kCBSlots + kDrawCBCount) };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        dp.maxSets = 128; dp.poolSizeCount = 1; dp.pPoolSizes = &ps;
        if (vkCreateDescriptorPool(dev, &dp, nullptr, &m_pool) != VK_SUCCESS) { m_err = "descriptor pool"; return false; }
        VkPipelineCacheCreateInfo pc = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
        vkCreatePipelineCache(dev, &pc, nullptr, &m_cache);
    }

    // ---- frames ----
    for (Frame& f : m_frames) {
        VkCommandPoolCreateInfo pc = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pc.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT; pc.queueFamilyIndex = m_ctx.queueFamily();
        if (vkCreateCommandPool(dev, &pc, nullptr, &f.pool) != VK_SUCCESS) { m_err = "command pool"; return false; }
        VkCommandBuffer cbs[2];
        VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = f.pool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 2;
        if (vkAllocateCommandBuffers(dev, &ai, cbs) != VK_SUCCESS) { m_err = "command buffers"; return false; }
        f.cmd = cbs[0]; f.upload = cbs[1];
        VkFenceCreateInfo fc = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fc.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        vkCreateFence(dev, &fc, nullptr, &f.fence);
        VkSemaphoreCreateInfo sc = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
        vkCreateSemaphore(dev, &sc, nullptr, &f.acquired);
        const int c = newChunk(kChunkSize);
        if (c < 0) { m_err = "upload ring"; return false; }
        f.chunks.push_back(c); f.chunk = 0; f.offset = kCBRange;
    }
    m_ready = true;
    m_load.start();
    {
        char v[8] = {};
        m_prof.on = GetEnvironmentVariableA("PM_GFX_PROFILE", v, sizeof(v)) > 0 && v[0] == '1';
        if (m_prof.on) {
            VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = 2 * kFrames;
            if (vkCreateQueryPool(dev, &qc, nullptr, &m_prof.pool) != VK_SUCCESS) m_prof.on = false;
        }
    }

    // ---- stand-ins for unbound slots ----
    {
        TextureDesc t; t.format = VK_FORMAT_R8G8B8A8_UNORM;
        m_dummy2D = createTexture(t);
        t.cube = true; t.layers = 6; m_dummyCube = createTexture(t);
        t.cube = false; t.layers = 1; t.samples = 4; t.usage = UsageSampled | UsageColor; m_dummyMS = createTexture(t);
        TextureDesc z; z.format = VK_FORMAT_D32_SFLOAT; z.usage = UsageSampled | UsageDepth;
        m_dummyArray = createTexture(z);
        z.cube = true; z.layers = 6; m_dummyCubeArray = createTexture(z);
        const float zero[4] = { 0, 0, 0, 0 };
        clearColor(m_dummy2D->srv(), zero); clearColor(m_dummyCube->view(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 0, 6), zero);
        clearColor(m_dummyMS->srv(), zero);
        clearDepth(m_dummyArray->srv(), 0.0f); clearDepth(m_dummyCubeArray->view(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 0, 6), 0.0f);
        SamplerDesc sd; m_dummySampler = sampler(sd);
    }

    // ---- the image the frame ends in, and the window it goes to ----
    resize(m_width, m_height);
    if (d.window.window) {
        if (!createSurface(m_ctx, d.window, m_surface, m_err)) return false;
        if (!createSwapchain(true)) return false;
    }
    return true;
}

void Device::shutdown() {
    if (!m_ctx.device()) return;
    VkDevice dev = m_ctx.device();
    vkDeviceWaitIdle(dev);
    m_frameOpen = false;
    if (m_stamps.pool) { vkDestroyQueryPool(dev, m_stamps.pool, nullptr); m_stamps = Stamps(); }
    if (m_prof.on) { writeProfile(); vkDestroyQueryPool(dev, m_prof.pool, nullptr); m_prof = Profile(); }
    for (Texture* t : { m_backbuffer, m_dummy2D, m_dummyArray, m_dummyCube, m_dummyCubeArray, m_dummyMS }) if (t) destroyLater(t);
    m_backbuffer = m_dummy2D = m_dummyArray = m_dummyCube = m_dummyCubeArray = m_dummyMS = nullptr;
    collect(~0ull);
    // What the owners never released: freed here, the objects kept with no
    // device so that a release() after this point does nothing.
    for (Texture* t : m_liveTex) {
        for (View* v : t->m_views) { if (v->handle) vkDestroyImageView(dev, v->handle, nullptr); v->handle = VK_NULL_HANDLE; }
        if (!t->m_external && t->m_image) vkDestroyImage(dev, t->m_image, nullptr);
        t->m_image = VK_NULL_HANDLE; t->m_alloc = Allocation(); t->m_dev = nullptr;
    }
    for (DeviceBuffer* b : m_liveBuf) { if (b->m_accel) vkDestroyAccelerationStructureKHR(dev, b->m_accel, nullptr); b->m_accel = VK_NULL_HANDLE; if (b->m_buf) vkDestroyBuffer(dev, b->m_buf, nullptr); b->m_buf = VK_NULL_HANDLE; b->m_alloc = Allocation(); b->m_dev = nullptr; }
    for (Program* p : m_liveProg) {
        if (p->m_vs) vkDestroyShaderModule(dev, p->m_vs, nullptr);
        if (p->m_ps) vkDestroyShaderModule(dev, p->m_ps, nullptr);
        p->m_vs = p->m_ps = VK_NULL_HANDLE; p->m_dev = nullptr;
    }
    for (ConstantBuffer* c : m_liveCB) c->m_dev = nullptr;
    m_liveTex.clear(); m_liveBuf.clear(); m_liveProg.clear(); m_liveCB.clear();
    for (auto& p : m_pipes) vkDestroyPipeline(dev, p.second, nullptr);
    m_pipes.clear();
    for (auto& s : m_samplers) { vkDestroySampler(dev, s.second->handle, nullptr); delete s.second; }
    m_samplers.clear();
    destroySwapchain();
    if (m_surface) vkDestroySurfaceKHR(m_ctx.instance(), m_surface, nullptr);
    m_surface = VK_NULL_HANDLE;
    for (Frame& f : m_frames) {
        if (f.pool) vkDestroyCommandPool(dev, f.pool, nullptr);
        if (f.fence) vkDestroyFence(dev, f.fence, nullptr);
        if (f.acquired) vkDestroySemaphore(dev, f.acquired, nullptr);
        f = Frame();
    }
    for (Chunk& c : m_chunks) if (c.buf) { vkDestroyBuffer(dev, c.buf, nullptr); freeAllocation(c.alloc); }
    m_chunks.clear(); m_freeChunks.clear();
    if (m_pool) vkDestroyDescriptorPool(dev, m_pool, nullptr);
    if (m_cache) vkDestroyPipelineCache(dev, m_cache, nullptr);
    if (m_layout) vkDestroyPipelineLayout(dev, m_layout, nullptr);
    if (m_set0) vkDestroyDescriptorSetLayout(dev, m_set0, nullptr);
    if (m_set1) vkDestroyDescriptorSetLayout(dev, m_set1, nullptr);
    if (m_set2) vkDestroyDescriptorSetLayout(dev, m_set2, nullptr);
    if (m_set3) vkDestroyDescriptorSetLayout(dev, m_set3, nullptr);
    m_set3 = VK_NULL_HANDLE; m_raySet = m_boundRaySet = VK_NULL_HANDLE; m_raysActive = m_muted = false;
    m_pool = VK_NULL_HANDLE; m_cache = VK_NULL_HANDLE; m_layout = VK_NULL_HANDLE; m_set0 = m_set1 = m_set2 = VK_NULL_HANDLE;
    for (Block& b : m_blocks) if (b.mem) { if (b.map) vkUnmapMemory(dev, b.mem); vkFreeMemory(dev, b.mem, nullptr); }
    m_blocks.clear();
    m_localAllocated = m_localPeak = 0;
    m_ready = false;
    m_ctx.shutdown();
}

// ============================================================= swapchain ===
bool Device::createSwapchain(bool vsync) {
    VkDevice dev = m_ctx.device();
    vkDeviceWaitIdle(dev);
    VkSurfaceCapabilitiesKHR caps; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_ctx.physical(), m_surface, &caps);
    VkExtent2D ext = caps.currentExtent;
    if (ext.width == 0xFFFFFFFFu) ext = { (uint32_t)m_width, (uint32_t)m_height };
    if (ext.width == 0 || ext.height == 0) { m_swapStale = true; return true; }   // minimised: try again later
    uint32_t nf = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(m_ctx.physical(), m_surface, &nf, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(nf); vkGetPhysicalDeviceSurfaceFormatsKHR(m_ctx.physical(), m_surface, &nf, fmts.data());
    VkSurfaceFormatKHR fmt = fmts.empty() ? VkSurfaceFormatKHR{ VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR } : fmts[0];
    for (auto& f : fmts) if ((f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { fmt = f; break; }
    uint32_t nm = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(m_ctx.physical(), m_surface, &nm, nullptr);
    std::vector<VkPresentModeKHR> modes(nm); vkGetPhysicalDeviceSurfacePresentModesKHR(m_ctx.physical(), m_surface, &nm, modes.data());
    VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
    if (!vsync) {
        for (auto m : modes) if (m == VK_PRESENT_MODE_MAILBOX_KHR) mode = m;
        for (auto m : modes) if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) mode = m;
    }
    uint32_t count = std::max(caps.minImageCount + 1, 3u);
    if (caps.maxImageCount) count = std::min(count, caps.maxImageCount);
    VkSwapchainCreateInfoKHR sc = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    sc.surface = m_surface; sc.minImageCount = count; sc.imageFormat = fmt.format; sc.imageColorSpace = fmt.colorSpace;
    sc.imageExtent = ext; sc.imageArrayLayers = 1; sc.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; sc.preTransform = caps.currentTransform;
    sc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; sc.presentMode = mode; sc.clipped = VK_TRUE; sc.oldSwapchain = m_swapchain;
    VkSwapchainKHR sw = VK_NULL_HANDLE;
    VkResult r = vkCreateSwapchainKHR(dev, &sc, nullptr, &sw);
    destroySwapchain();
    if (r != VK_SUCCESS) { m_err = std::string("vkCreateSwapchainKHR: ") + resultName(r); return false; }
    m_swapchain = sw; m_swapFormat = fmt.format; m_swapExtent = ext; m_swapVsync = vsync; m_swapStale = false;
    uint32_t ni = 0; vkGetSwapchainImagesKHR(dev, sw, &ni, nullptr); m_swapImages.resize(ni); vkGetSwapchainImagesKHR(dev, sw, &ni, m_swapImages.data());
    m_swapDone.resize(ni);
    for (auto& s : m_swapDone) { VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(dev, &si, nullptr, &s); }
    return true;
}

void Device::destroySwapchain() {
    VkDevice dev = m_ctx.device();
    for (auto s : m_swapDone) vkDestroySemaphore(dev, s, nullptr);
    m_swapDone.clear(); m_swapImages.clear();
    if (m_swapchain) vkDestroySwapchainKHR(dev, m_swapchain, nullptr);
    m_swapchain = VK_NULL_HANDLE;
}

void Device::resize(int width, int height) {
    if (width <= 0 || height <= 0) { m_swapStale = true; return; }
    m_width = width; m_height = height;
    if (m_backbuffer) m_backbuffer->release();
    TextureDesc t; t.width = (uint32_t)width; t.height = (uint32_t)height; t.format = VK_FORMAT_R8G8B8A8_UNORM; t.usage = UsageSampled | UsageColor;
    m_backbuffer = createTexture(t);
    m_swapStale = true;
}

// ============================================================ frame flow ===
void Device::resetCmdState() {
    m_rendering = false; m_boundPipe = VK_NULL_HANDLE; m_dynValid = false; m_boundChunk = -1; m_boundChunk2 = -1; m_boundRaySet = VK_NULL_HANDLE;
    m_rdEpoch = 0; m_pipeDirty = true;
    m_pushDirty = true; m_pushedFor = nullptr;
    m_boundVb = VK_NULL_HANDLE; m_boundVbOffset = ~0ull; m_boundStride = 0; m_boundIb = VK_NULL_HANDLE;
    m_boundVb1 = VK_NULL_HANDLE; m_boundVb1Offset = ~0ull; m_boundStride1 = 0;
}

void Device::ensureFrame() {
    if (m_frameOpen || !m_ready) return;
    Frame& f = m_frames[frameSlot()];
    const double t0 = m_prof.on ? profNow() : 0.0;
    vkWaitForFences(m_ctx.device(), 1, &f.fence, VK_TRUE, UINT64_MAX);
    if (m_prof.on) {
        if (m_frame == 120) { const Profile keep = m_prof; m_prof = Profile(); m_prof.on = true; m_prof.pool = keep.pool; m_prof.last = keep.last;
                              for (int i = 0; i < kFrames; ++i) m_prof.stamped[i] = keep.stamped[i]; }
        m_prof.waitMs += profNow() - t0;
        const uint32_t q = 2u * frameSlot();
        uint64_t ts[2];
        if (m_prof.stamped[frameSlot()] && vkGetQueryPoolResults(m_ctx.device(), m_prof.pool, q, 2, sizeof(ts), ts, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            m_prof.lastGpuMs = (double)(ts[1] - ts[0]) * m_ctx.timestampPeriod() * 1e-6;
            m_prof.gpuMs += m_prof.lastGpuMs; ++m_prof.gpuFrames;
        }
        m_prof.stamped[frameSlot()] = false;
    }
    if (uint32_t n = m_stamps.count[frameSlot()]) {
        // The fence is signalled: these are the stamps of kFrames frames ago.
        uint64_t raw[kStamps];
        if (vkGetQueryPoolResults(m_ctx.device(), m_stamps.pool, kStamps * (uint32_t)frameSlot(), n, sizeof(raw), raw, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            m_stamps.ns.resize(n);
            for (uint32_t i = 0; i < n; ++i) m_stamps.ns[i] = (double)(raw[i] - raw[0]) * m_ctx.timestampPeriod();
            m_stamps.frame = m_frame - kFrames; m_stamps.fresh = true;
        }
        m_stamps.count[frameSlot()] = 0;
    }
    vkResetFences(m_ctx.device(), 1, &f.fence);
    if (m_frame >= (uint64_t)kFrames) collect(m_frame - kFrames);
    // The ring: keep the frame's own chunk, hand the extras back.
    for (size_t i = 1; i < f.chunks.size(); ++i) {
        const int c = f.chunks[i];
        if (m_chunks[(size_t)c].size == kChunkSize && m_freeChunks.size() < kSpareChunks) m_freeChunks.push_back(c);
        else { const VkDescriptorSet sets[2] = { m_chunks[(size_t)c].set, m_chunks[(size_t)c].set2 }; vkFreeDescriptorSets(m_ctx.device(), m_pool, 2, sets); vkDestroyBuffer(m_ctx.device(), m_chunks[(size_t)c].buf, nullptr);
               freeAllocation(m_chunks[(size_t)c].alloc); m_chunks[(size_t)c] = Chunk(); }
    }
    f.chunks.resize(1); f.chunk = 0; f.offset = kCBRange;
    vkResetCommandPool(m_ctx.device(), f.pool, 0);
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(f.cmd, &bi);
    if (m_prof.on) {
        vkCmdResetQueryPool(f.cmd, m_prof.pool, 2u * frameSlot(), 2);
        vkCmdWriteTimestamp2(f.cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, m_prof.pool, 2u * frameSlot());
    }
    f.uploadOpen = false;
    m_frameOpen = true;
    m_stagingBytes = 0;
    resetCmdState();
}

VkCommandBuffer Device::uploadCmd() {
    ensureFrame();
    Frame& f = m_frames[frameSlot()];
    if (!f.uploadOpen) {
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(f.upload, &bi);
        // Whatever an earlier frame still reads from a buffer about to be rewritten.
        memoryBarrier(f.upload, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        f.uploadOpen = true;
    }
    return f.upload;
}

void Device::endFrameAndSubmit(bool presentIt, bool vsync) {
    ensureFrame();
    Frame& f = m_frames[frameSlot()];
    endRendering();
    uint32_t img = 0; bool acquired = false;
    if (presentIt && m_surface) {
        if (m_swapStale || vsync != m_swapVsync) createSwapchain(vsync);
        if (m_swapchain && !m_swapStale) {
            const double ta = m_prof.on ? profNow() : 0.0;
            VkResult r = vkAcquireNextImageKHR(m_ctx.device(), m_swapchain, UINT64_MAX, f.acquired, VK_NULL_HANDLE, &img);
            if (m_prof.on) m_prof.acquireMs += profNow() - ta;
            if (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR) acquired = true;
            if (r != VK_SUCCESS) m_swapStale = true;
        }
    }
    if (acquired) {
        use(f.cmd, m_backbuffer, 0, 1, 0, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, false);
        VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
        b.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; b.dstStageMask = VK_PIPELINE_STAGE_2_BLIT_BIT; b.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = m_swapImages[img]; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        m_barriers.push_back(b);
        flushBarriers(f.cmd);
        VkImageBlit bl = {};
        bl.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bl.dstSubresource = bl.srcSubresource;
        bl.srcOffsets[1] = { (int32_t)m_backbuffer->width(), (int32_t)m_backbuffer->height(), 1 };
        bl.dstOffsets[1] = { (int32_t)m_swapExtent.width, (int32_t)m_swapExtent.height, 1 };
        vkCmdBlitImage(f.cmd, m_backbuffer->m_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_swapImages[img], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST);
        b.srcStageMask = VK_PIPELINE_STAGE_2_BLIT_BIT; b.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        b.dstStageMask = VK_PIPELINE_STAGE_2_NONE; b.dstAccessMask = 0;
        b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        m_barriers.push_back(b);
        flushBarriers(f.cmd);
    }
    VkCommandBufferSubmitInfo cbs[2]; uint32_t ncb = 0;
    if (f.uploadOpen) {
        memoryBarrier(f.upload, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);
        vkEndCommandBuffer(f.upload);
        cbs[ncb] = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbs[ncb].commandBuffer = f.upload; ++ncb;
        f.uploadOpen = false;
    }
    if (m_prof.on) { vkCmdWriteTimestamp2(f.cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, m_prof.pool, 2u * frameSlot() + 1u); m_prof.stamped[frameSlot()] = true; }
    vkEndCommandBuffer(f.cmd);
    cbs[ncb] = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbs[ncb].commandBuffer = f.cmd; ++ncb;
    VkSemaphoreSubmitInfo wait = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, signal = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO };
    wait.semaphore = f.acquired; wait.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    if (acquired) { signal.semaphore = m_swapDone[img]; signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; }
    VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
    si.commandBufferInfoCount = ncb; si.pCommandBufferInfos = cbs;
    si.waitSemaphoreInfoCount = acquired ? 1 : 0; si.pWaitSemaphoreInfos = &wait;
    si.signalSemaphoreInfoCount = acquired ? 1 : 0; si.pSignalSemaphoreInfos = &signal;
    const double ts = m_prof.on ? profNow() : 0.0;
    VkResult r = vkQueueSubmit2(m_ctx.queue(), 1, &si, f.fence);
    if (m_prof.on) m_prof.submitMs += profNow() - ts;
    if (r != VK_SUCCESS) fprintf(stderr, "[gfx] vkQueueSubmit2: %s\n", resultName(r));
    if (acquired) {
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
        pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &m_swapDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &m_swapchain; pi.pImageIndices = &img;
        const double tp = m_prof.on ? profNow() : 0.0;
        VkResult pr = vkQueuePresentKHR(m_ctx.queue(), &pi);
        if (m_prof.on) m_prof.presentMs += profNow() - tp;
        if (pr != VK_SUCCESS) m_swapStale = true;
    }
    m_frameOpen = false;
    m_raySet = VK_NULL_HANDLE;
    ++m_frame;
}

void Device::present(bool vsync) {
    if (!m_ready) return;
    endFrameAndSubmit(true, vsync);
    if (m_prof.on) {
        const double now = profNow();
        if (m_prof.last > 0.0) { m_prof.frameMs += now - m_prof.last; ++m_prof.frames; }
        m_prof.last = now;
    }
    m_load.frame();
}

void Device::writeProfile() {
    FILE* fp = nullptr;
    if (fopen_s(&fp, "gfx_profile.txt", "w") != 0 || !fp) return;
    const double n = m_prof.frames ? (double)m_prof.frames : 1.0, g = m_prof.gpuFrames ? (double)m_prof.gpuFrames : 1.0;
    fprintf(fp, "frames %llu\nframe_ms %.3f\ngpu_ms %.3f\nwait_fence_ms %.3f\nacquire_ms %.3f\nsubmit_ms %.3f\npresent_ms %.3f\n",
            (unsigned long long)m_prof.frames, m_prof.frameMs / n, m_prof.gpuMs / g, m_prof.waitMs / n, m_prof.acquireMs / n, m_prof.submitMs / n, m_prof.presentMs / n);
    fprintf(fp, "draws %.1f\npipeline_binds %.1f\ndescriptor_pushes %.1f\nbarrier_calls %.1f\nbarriers %.1f\nrender_passes %.1f\npipelines_made %llu\n",
            m_prof.draws / n, m_prof.pipes / n, m_prof.pushes / n, m_prof.barrierCalls / n, m_prof.barriers / n, m_prof.passes / n, (unsigned long long)m_prof.pipeCreates);
    fclose(fp);
}

void Device::flush() {
    if (!m_ready) return;
    if (m_frameOpen) endFrameAndSubmit(false, false);
    vkQueueWaitIdle(m_ctx.queue());
    if (m_frame) collect(m_frame - 1);
}

// ============================================================== tracking ===
void Device::use(VkCommandBuffer cmd, Texture* t, uint32_t baseMip, uint32_t mips, uint32_t baseLayer, uint32_t layers,
                 VkImageLayout layout, VkPipelineStageFlags2 stage, VkAccessFlags2 access, bool write) {
    (void)cmd;
    const uint32_t nm = t->m_desc.mips;
    for (uint32_t m = baseMip; m < baseMip + mips; ++m) {
        // Consecutive layers that start from the same state share one barrier.
        uint32_t runStart = 0; Texture::Sub runFrom; bool inRun = false;
        auto close = [&](uint32_t endLayer) {
            if (!inRun) return;
            VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
            b.srcStageMask = runFrom.stage ? runFrom.stage : VK_PIPELINE_STAGE_2_NONE;
            b.srcAccessMask = runFrom.written ? runFrom.access : 0;
            b.dstStageMask = stage; b.dstAccessMask = access;
            b.oldLayout = runFrom.layout; b.newLayout = layout;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = t->m_image;
            b.subresourceRange = { t->m_aspect, m, 1, runStart, endLayer - runStart };
            m_barriers.push_back(b);
            inRun = false;
        };
        for (uint32_t l = baseLayer; l < baseLayer + layers; ++l) {
            Texture::Sub& s = t->m_sub[(size_t)l * nm + m];
            const bool need = s.layout != layout || s.written || write;
            if (!need) {
                close(l);
                s.stage |= stage; s.access |= access;
                continue;
            }
            ++m_layoutEpoch;
            if (inRun && (s.layout != runFrom.layout || s.stage != runFrom.stage || s.written != runFrom.written || s.access != runFrom.access)) close(l);
            if (!inRun) { inRun = true; runStart = l; runFrom = s; }
            s.layout = layout; s.stage = stage; s.access = access; s.written = write;
        }
        close(baseLayer + layers);
    }
}

void Device::flushBarriers(VkCommandBuffer cmd) {
    if (m_barriers.empty()) return;
    VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
    d.imageMemoryBarrierCount = (uint32_t)m_barriers.size(); d.pImageMemoryBarriers = m_barriers.data();
    vkCmdPipelineBarrier2(cmd, &d);
    if (m_prof.on) { ++m_prof.barrierCalls; m_prof.barriers += m_barriers.size(); }
    m_barriers.clear();
}

// ============================================================ render pass ===
static bool sameTarget(const View* a, const View* b) {
    return a == b || (a && b && a->tex == b->tex && a->baseMip == b->baseMip && a->baseLayer == b->baseLayer);
}

void Device::setRenderTargets(View* const* colors, int count, View* depth) {
    count = std::min(std::max(count, 0), kMaxTargets);
    bool same = count == m_rtCount && depth == m_ds;
    for (int i = 0; same && i < count; ++i) same = colors[i] == m_rt[i];
    if (same) return;
    endRendering();
    m_rdEpoch = 0; m_pipeDirty = true;
    m_rtCount = count;
    for (int i = 0; i < kMaxTargets; ++i) m_rt[i] = i < count ? colors[i] : nullptr;
    m_ds = depth;
}

void Device::clearColor(View* v, const float rgba[4]) {
    if (!v || !m_ready) return;
    ensureFrame();
    VkClearValue cv; memcpy(cv.color.float32, rgba, sizeof(float) * 4);
    for (int i = 0; i < m_rtCount; ++i) {
        if (!sameTarget(m_rt[i], v)) continue;
        if (m_rendering) {
            VkClearAttachment ca = { VK_IMAGE_ASPECT_COLOR_BIT, (uint32_t)i, cv };
            VkClearRect r = { { { 0, 0 }, { v->tex->width(v->baseMip), v->tex->height(v->baseMip) } }, 0, 1 };
            vkCmdClearAttachments(m_frames[frameSlot()].cmd, 1, &ca, 1, &r);
        } else { m_clearPending[i] = true; m_clearValue[i] = cv; }
        return;
    }
    endRendering();
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    use(cmd, v->tex, v->baseMip, v->mipCount, v->baseLayer, v->layerCount, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
    flushBarriers(cmd);
    VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, v->baseMip, v->mipCount, v->baseLayer, v->layerCount };
    vkCmdClearColorImage(cmd, v->tex->m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &cv.color, 1, &r);
}

void Device::clearDepth(View* v, float depth) {
    if (!v || !m_ready) return;
    ensureFrame();
    VkClearValue cv; cv.depthStencil = { depth, 0 };
    if (sameTarget(m_ds, v)) {
        if (m_rendering) {
            VkClearAttachment ca = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, cv };
            VkClearRect r = { { { 0, 0 }, { v->tex->width(v->baseMip), v->tex->height(v->baseMip) } }, 0, 1 };
            vkCmdClearAttachments(m_frames[frameSlot()].cmd, 1, &ca, 1, &r);
        } else { m_clearPending[kMaxTargets] = true; m_clearValue[kMaxTargets] = cv; }
        return;
    }
    endRendering();
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    use(cmd, v->tex, v->baseMip, v->mipCount, v->baseLayer, v->layerCount, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
    flushBarriers(cmd);
    VkImageSubresourceRange r = { VK_IMAGE_ASPECT_DEPTH_BIT, v->baseMip, v->mipCount, v->baseLayer, v->layerCount };
    vkCmdClearDepthStencilImage(cmd, v->tex->m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &cv.depthStencil, 1, &r);
}

void Device::beginRendering() {
    if (m_rendering) return;
    if (m_rtCount == 0 && !m_ds) return;
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    uint32_t w = UINT32_MAX, h = UINT32_MAX;
    VkRenderingAttachmentInfo col[kMaxTargets]; VkRenderingAttachmentInfo dep = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    for (int i = 0; i < m_rtCount; ++i) {
        View* v = m_rt[i];
        col[i] = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        if (!v) continue;
        use(cmd, v->tex, v->baseMip, 1, v->baseLayer, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true);
        col[i].imageView = v->handle; col[i].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        col[i].loadOp = m_clearPending[i] ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
        col[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE; col[i].clearValue = m_clearValue[i];
        w = std::min(w, v->tex->width(v->baseMip)); h = std::min(h, v->tex->height(v->baseMip));
    }
    if (m_ds) {
        View* v = m_ds;
        use(cmd, v->tex, v->baseMip, 1, v->baseLayer, 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true);
        dep.imageView = v->handle; dep.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        dep.loadOp = m_clearPending[kMaxTargets] ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
        dep.storeOp = VK_ATTACHMENT_STORE_OP_STORE; dep.clearValue = m_clearValue[kMaxTargets];
        w = std::min(w, v->tex->width(v->baseMip)); h = std::min(h, v->tex->height(v->baseMip));
    }
    flushBarriers(cmd);
    VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
    ri.renderArea = { { 0, 0 }, { w, h } }; ri.layerCount = 1;
    ri.colorAttachmentCount = (uint32_t)m_rtCount; ri.pColorAttachments = col;
    ri.pDepthAttachment = m_ds ? &dep : nullptr;
    vkCmdBeginRendering(cmd, &ri);
    if (m_prof.on) ++m_prof.passes;
    VkRect2D sc = { { 0, 0 }, { w, h } };
    vkCmdSetScissor(cmd, 0, 1, &sc);
    for (bool& c : m_clearPending) c = false;
    m_rendering = true;
}

void Device::endRendering() {
    if (!m_frameOpen) return;
    bool pending = false;
    for (bool c : m_clearPending) pending |= c;
    if (!m_rendering && pending) beginRendering();        // a clear nothing drew over still happens
    if (m_rendering) { vkCmdEndRendering(m_frames[frameSlot()].cmd); m_rendering = false; }
}

void Device::setViewport(float x, float y, float w, float h) {
    // Negative height: the engine's clip space is D3D's, y up, and this turns
    // it into Vulkan's without touching a shader or a matrix.
    const VkViewport v = { x, y + h, w, -h, 0.0f, 1.0f };
    if (memcmp(&v, &m_viewport, sizeof(v)) != 0) { m_viewport = v; m_dynDirty = true; }
}

// ================================================================== draws ===
void Device::setVertexBuffer(DeviceBuffer* b, uint32_t stride, uint32_t offset) {
    if (b) b->m_bound = true;
    m_vb = b ? b->m_buf : VK_NULL_HANDLE; m_vbOffset = offset; m_vbStride = stride;
}
void Device::setVertexData(const void* data, size_t bytes, uint32_t stride) {
    int chunk; VkDeviceSize off; void* ptr;
    if (!ringAlloc(bytes, 16, chunk, off, ptr)) return;
    memcpy(ptr, data, bytes);
    m_vb = m_chunks[(size_t)chunk].buf; m_vbOffset = off; m_vbStride = stride;
}
void Device::setInstanceData(const void* data, size_t bytes, uint32_t stride) {
    int chunk; VkDeviceSize off; void* ptr;
    if (!bytes || !ringAlloc(bytes, 16, chunk, off, ptr)) return;
    memcpy(ptr, data, bytes);
    m_vb1 = m_chunks[(size_t)chunk].buf; m_vb1Offset = off; m_vb1Stride = stride;
}
void Device::setInstanceBuffer(DeviceBuffer* b, uint32_t stride, uint32_t offset) {
    if (b) b->m_bound = true;
    m_vb1 = b ? b->m_buf : VK_NULL_HANDLE; m_vb1Offset = offset; m_vb1Stride = stride;
}
void Device::setIndexBuffer(DeviceBuffer* b) { if (b) b->m_bound = true; m_ib = b ? b->m_buf : VK_NULL_HANDLE; }
void Device::setCB(int slot, ConstantBuffer* cb) { if (slot >= 0 && slot < kCBSlots) m_cb[slot] = cb; }
void Device::setTexture(int slot, View* v) { if (slot >= 0 && slot < kTexSlots && m_tex[slot] != v) { m_tex[slot] = v; m_bindDirty = true; } }
void Device::setSampler(int slot, Sampler* s) { if (slot >= 0 && slot < kSampSlots && m_samp[slot] != s) { m_samp[slot] = s; m_bindDirty = true; } }

View* Device::resolveTexture(int slot, VkImageViewType want, bool ms) {
    View* v = m_tex[slot];
    if (v) {
        // D3D's rule, kept: a texture still bound for output reads as unbound.
        for (int i = 0; i < m_rtCount && v; ++i)
            if (m_rt[i] && m_rt[i]->tex == v->tex && m_rt[i]->baseMip >= v->baseMip && m_rt[i]->baseMip < v->baseMip + v->mipCount &&
                m_rt[i]->baseLayer >= v->baseLayer && m_rt[i]->baseLayer < v->baseLayer + v->layerCount) v = nullptr;
        if (v && m_ds && m_ds->tex == v->tex) v = nullptr;
        // A one-layer texture read as an array, a cube read as a cube array:
        // D3D allowed it from the one view, Vulkan wants a view of that type.
        if (v && v->type != want && !ms &&
            ((want == VK_IMAGE_VIEW_TYPE_2D_ARRAY && v->type == VK_IMAGE_VIEW_TYPE_2D) ||
             (want == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && v->type == VK_IMAGE_VIEW_TYPE_CUBE) ||
             (want == VK_IMAGE_VIEW_TYPE_2D && v->type == VK_IMAGE_VIEW_TYPE_2D_ARRAY && v->layerCount == 1)))
            v = v->tex->view(want, v->baseMip, v->mipCount, v->baseLayer, v->layerCount);
        if (v && (v->type != want || (v->tex->m_desc.samples > 1) != ms)) {
            static int warned = 0;
            if (warned++ < 8) fprintf(stderr, "[gfx] t%d: bound view does not match the shader's texture type\n", slot);
            v = nullptr;
        }
    }
    if (v) return v;
    if (ms) return m_dummyMS->srv();
    switch (want) {
        case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return m_dummyArray->view(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 0, 1);
        case VK_IMAGE_VIEW_TYPE_CUBE: return m_dummyCube->srv();
        case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY: return m_dummyCubeArray->view(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0, 1, 0, 6);
        default: return m_dummy2D->srv();
    }
}

bool Device::PipeKey::operator==(const PipeKey& o) const {
    return program == o.program && bits == o.bits && depth == o.depth && !memcmp(color, o.color, sizeof(color));
}
size_t Device::PipeHash::operator()(const PipeKey& k) const {
    size_t h = (size_t)k.program * 0x9E3779B97F4A7C15ull ^ (size_t)k.bits * 0xC2B2AE3D27D4EB4Full ^ (size_t)k.depth;
    for (VkFormat f : k.color) h = h * 31 + (size_t)f;
    return h;
}

VkPipeline Device::pipeline() {
    const Program* p = m_program;
    uint32_t samples = 1;
    if (m_rtCount > 0 && m_rt[0]) samples = m_rt[0]->tex->m_desc.samples;
    else if (m_ds) samples = m_ds->tex->m_desc.samples;
    const uint32_t topoClass = m_topology == Topology::Lines ? 1u : 0u;
    PipeKey key = {};
    key.program = p->m_id;
    key.bits = (m_raster.fill == VK_POLYGON_MODE_LINE ? 1u : 0u) | ((uint32_t)m_blend << 1) | (topoClass << 4) | (samples << 5) | ((uint32_t)m_rtCount << 10);
    for (int i = 0; i < kMaxTargets; ++i) key.color[i] = (i < m_rtCount && m_rt[i]) ? m_rt[i]->tex->m_desc.format : VK_FORMAT_UNDEFINED;
    key.depth = m_ds ? m_ds->tex->m_desc.format : VK_FORMAT_UNDEFINED;
    auto it = m_pipes.find(key);
    if (it != m_pipes.end()) return it->second;

    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
    st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = p->m_vs; st[0].pName = p->m_vsEntry.c_str();
    st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = p->m_ps; st[1].pName = p->m_psEntry.c_str();
    VkVertexInputBindingDescription vb[2]; uint32_t streams = 0;
    for (uint32_t s = 0; s < 2; ++s) if (p->m_streams & (1u << s)) vb[streams++] = { s, 0, p->m_rate[s] };
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    if (!p->m_attrs.empty()) {
        vi.vertexBindingDescriptionCount = streams; vi.pVertexBindingDescriptions = vb;
        vi.vertexAttributeDescriptionCount = (uint32_t)p->m_attrs.size(); vi.pVertexAttributeDescriptions = p->m_attrs.data();
    }
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    ia.topology = topoClass ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = 1; vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rs.polygonMode = m_raster.fill; rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = (VkSampleCountFlagBits)samples;
    VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    VkPipelineColorBlendAttachmentState ba[kMaxTargets];
    for (int i = 0; i < kMaxTargets; ++i) {
        VkPipelineColorBlendAttachmentState& b = ba[i]; b = {};
        b.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        b.colorBlendOp = b.alphaBlendOp = VK_BLEND_OP_ADD;
        switch (m_blend) {
            case Blend::Alpha:
                b.blendEnable = VK_TRUE; b.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; b.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
                b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; break;
            case Blend::Additive:
                b.blendEnable = VK_TRUE; b.srcColorBlendFactor = b.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
                b.srcAlphaBlendFactor = b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; break;
            case Blend::AlphaUI:
                b.blendEnable = VK_TRUE; b.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; b.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
                b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; break;
            case Blend::Multiply:                       // what is there times what is drawn; alpha stays
                b.blendEnable = VK_TRUE; b.srcColorBlendFactor = VK_BLEND_FACTOR_ZERO; b.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR;
                b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; break;
            default: break;
        }
    }
    VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cb.attachmentCount = (uint32_t)m_rtCount; cb.pAttachments = ba;
    const VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
                                   VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY, VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
                                   VK_DYNAMIC_STATE_DEPTH_COMPARE_OP, VK_DYNAMIC_STATE_DEPTH_BIAS, VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE,
                                   VK_DYNAMIC_STATE_VERTEX_INPUT_BINDING_STRIDE };
    VkPipelineDynamicStateCreateInfo dy = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dy.dynamicStateCount = (uint32_t)(sizeof(dyn) / sizeof(dyn[0])) - (p->m_attrs.empty() ? 1u : 0u); dy.pDynamicStates = dyn;   // no vertices: no stride to set
    VkPipelineRenderingCreateInfo rc = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    rc.colorAttachmentCount = (uint32_t)m_rtCount; rc.pColorAttachmentFormats = key.color; rc.depthAttachmentFormat = key.depth;
    VkGraphicsPipelineCreateInfo gc = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gc.pNext = &rc;
    gc.stageCount = p->m_ps ? 2u : 1u; gc.pStages = st; gc.pVertexInputState = &vi; gc.pInputAssemblyState = &ia; gc.pViewportState = &vp;
    gc.pRasterizationState = &rs; gc.pMultisampleState = &ms; gc.pDepthStencilState = &ds; gc.pColorBlendState = &cb; gc.pDynamicState = &dy;
    gc.layout = m_layout;
    VkPipeline pipe = VK_NULL_HANDLE;
    VkResult r = vkCreateGraphicsPipelines(m_ctx.device(), m_cache, 1, &gc, nullptr, &pipe);
    if (r != VK_SUCCESS) { fprintf(stderr, "[gfx] vkCreateGraphicsPipelines: %s\n", resultName(r)); return VK_NULL_HANDLE; }
    if (m_prof.on) ++m_prof.pipeCreates;
    m_pipes[key] = pipe;
    return pipe;
}

bool Device::prepareDraw() {
    if (!m_ready || !m_program || m_muted) return false;
    if (m_program->m_usesRays && !m_raySet) return false;
    ensureFrame();
    const Program* p = m_program;
    Frame& f = m_frames[frameSlot()];
    VkCommandBuffer cmd = f.cmd;
    if ((p->m_streams & 1u) && !m_vb) return false;
    if ((p->m_streams & 2u) && !m_vb1) return false;

    // ---- textures first: their barriers must come outside a render pass ----
    // Nothing rebound, same program, no transition since: the textures are
    // where the last draw left them, and so are the pushed descriptors.
    View* views[kTexSlots] = {};
    const bool same = m_rdEpoch == m_layoutEpoch && m_rdProg == p->m_id;
    const bool sameBind = same && !m_bindDirty && !m_pushDirty && m_pushedFor == p;
    for (int i = 0; i < kTexSlots && !sameBind; ++i) {
        if (!(p->m_texMask & (1u << i))) continue;
        if (same && m_tex[i] == m_rdIn[i]) { views[i] = m_rdOut[i]; continue; }
        View* v = resolveTexture(i, p->m_texType[i], p->m_texMS[i]);
        views[i] = v; m_rdIn[i] = m_tex[i]; m_rdOut[i] = v;
        use(cmd, v->tex, v->baseMip, v->mipCount, v->baseLayer, v->layerCount, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            kShaderStages, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, false);
    }
    if (!m_barriers.empty() && m_rendering) { vkCmdEndRendering(cmd); m_rendering = false; }
    flushBarriers(cmd);
    beginRendering();
    if (!m_rendering) return false;
    m_rdProg = p->m_id; m_rdEpoch = m_layoutEpoch;

    // ---- pipeline and dynamic state ----
    VkPipeline pipe = (m_pipeDirty || !m_boundPipe) ? pipeline() : m_boundPipe;
    if (!pipe) return false;
    m_pipeDirty = false;
    if (pipe != m_boundPipe) {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); m_boundPipe = pipe;
        if (m_prof.on) ++m_prof.pipes;
        // A pipeline without vertices has no dynamic stride, and binding it
        // forgets the one set before: the next one with vertices sets it again.
        if (p->m_attrs.empty()) m_boundVb = m_boundVb1 = VK_NULL_HANDLE;
    }
    if (!m_dynValid || m_dynDirty) {
        if (!m_dynValid || memcmp(&m_viewport, &m_dynViewport, sizeof(VkViewport)) != 0) { vkCmdSetViewport(cmd, 0, 1, &m_viewport); m_dynViewport = m_viewport; }
        if (!m_dynValid || m_raster.cull != m_dynRaster.cull) vkCmdSetCullMode(cmd, m_raster.cull);
        const bool bias = m_raster.depthBias != 0.0f || m_raster.slopeBias != 0.0f;
        const bool hadBias = m_dynRaster.depthBias != 0.0f || m_dynRaster.slopeBias != 0.0f;
        if (!m_dynValid || bias != hadBias) vkCmdSetDepthBiasEnable(cmd, bias ? VK_TRUE : VK_FALSE);
        if (!m_dynValid || m_raster.depthBias != m_dynRaster.depthBias || m_raster.slopeBias != m_dynRaster.slopeBias || m_raster.biasClamp != m_dynRaster.biasClamp)
            vkCmdSetDepthBias(cmd, m_raster.depthBias, m_raster.biasClamp, m_raster.slopeBias);
        m_dynRaster = m_raster;
        if (!m_dynValid || m_depthState.test != m_dynDepth.test) vkCmdSetDepthTestEnable(cmd, m_depthState.test ? VK_TRUE : VK_FALSE);
        if (!m_dynValid || m_depthState.write != m_dynDepth.write) vkCmdSetDepthWriteEnable(cmd, m_depthState.write ? VK_TRUE : VK_FALSE);
        if (!m_dynValid || m_depthState.func != m_dynDepth.func) vkCmdSetDepthCompareOp(cmd, m_depthState.func);
        m_dynDepth = m_depthState;
        if (!m_dynValid || m_topology != m_dynTopo) {
            vkCmdSetPrimitiveTopology(cmd, m_topology == Topology::Lines ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST
                                         : m_topology == Topology::TriangleStrip ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
            m_dynTopo = m_topology;
        }
        if (!m_dynValid) vkCmdSetFrontFace(cmd, VK_FRONT_FACE_CLOCKWISE);     // D3D's default, kept by the flipped viewport
        m_dynValid = true; m_dynDirty = false;
    }

    // ---- constant buffers: this frame's copy, all in one chunk ----
    uint32_t offs[kCBSlots] = {};
    int target = -1;
    for (int attempt = 0; attempt < 3; ++attempt) {
        target = f.chunks[(size_t)f.chunk];
        bool moved = false;
        for (uint32_t mask = p->m_cbMask; mask; mask &= mask - 1) {
            unsigned long bit; _BitScanForward(&bit, mask); const int i = (int)bit;
            offs[i] = 0;
            ConstantBuffer* c = m_cb[i];
            if (!c) continue;
            const uint32_t need = std::max(c->size(), p->m_cbBytes[i]);
            if (c->m_dirty || c->m_frame != m_frame || c->m_chunk != target || c->m_ringBytes < need) {
                int ch; VkDeviceSize off; void* ptr;
                if (!ringAlloc(need, m_uboAlign, ch, off, ptr)) return false;
                memcpy(ptr, c->m_data.data(), c->m_data.size());
                if (need > c->size()) memset((char*)ptr + c->size(), 0, need - c->size());
                c->m_frame = m_frame; c->m_chunk = ch; c->m_offset = (uint32_t)off; c->m_ringBytes = need; c->m_dirty = false;
                if (ch != target) moved = true;
            }
            offs[i] = c->m_offset;
        }
        if (!moved) break;
    }
    // Set 2 first, the one that moves; set 0 only when a per-pass buffer did.
    uint32_t drawOffs[kDrawCBCount];
    for (int i = 0; i < kDrawCBCount; ++i) { drawOffs[i] = offs[kDrawCBFirst + i]; offs[kDrawCBFirst + i] = 0; }
    if (target != m_boundChunk2 || memcmp(drawOffs, m_boundOffsets2, sizeof(drawOffs)) != 0) {
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 2, 1, &m_chunks[(size_t)target].set2, kDrawCBCount, drawOffs);
        m_boundChunk2 = target; memcpy(m_boundOffsets2, drawOffs, sizeof(drawOffs));
    }
    if (target != m_boundChunk || memcmp(offs, m_boundOffsets, sizeof(offs)) != 0) {
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 0, 1, &m_chunks[(size_t)target].set, kCBSlots, offs);
        m_boundChunk = target; memcpy(m_boundOffsets, offs, sizeof(offs));
    }

    if (p->m_usesRays && m_boundRaySet != m_raySet) {
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 3, 1, &m_raySet, 0, nullptr);
        m_boundRaySet = m_raySet;
    }

    // ---- textures and samplers: pushed when anything the program reads changed ----
    if (!sameBind) {
    Sampler* samps[kSampSlots] = {};
    bool changed = m_pushDirty || m_pushedFor != p;
    for (int i = 0; i < kTexSlots; ++i) if ((p->m_texMask & (1u << i)) && views[i] != m_pushedTex[i]) changed = true;
    for (int i = 0; i < kSampSlots; ++i) {
        if (!(p->m_sampMask & (1u << i))) continue;
        samps[i] = m_samp[i] ? m_samp[i] : m_dummySampler;
        if (samps[i] != m_pushedSamp[i]) changed = true;
    }
    if (changed) {
      if (p->m_texMask || p->m_sampMask) {
        VkDescriptorImageInfo ii[kTexSlots + kSampSlots]; VkWriteDescriptorSet w[kTexSlots + kSampSlots]; uint32_t n = 0;
        for (int i = 0; i < kTexSlots; ++i) {
            if (!(p->m_texMask & (1u << i))) continue;
            ii[n] = { VK_NULL_HANDLE, views[i]->handle, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
            w[n] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[n].dstBinding = (uint32_t)i; w[n].descriptorCount = 1;
            w[n].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[n].pImageInfo = &ii[n]; ++n;
        }
        for (int i = 0; i < kSampSlots; ++i) {
            if (!(p->m_sampMask & (1u << i))) continue;
            ii[n] = { samps[i]->handle, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
            w[n] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[n].dstBinding = (uint32_t)(kTexSlots + i); w[n].descriptorCount = 1;
            w[n].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[n].pImageInfo = &ii[n]; ++n;
        }
        vkCmdPushDescriptorSetKHR(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 1, n, w);
        if (m_prof.on) ++m_prof.pushes;
        memcpy(m_pushedTex, views, sizeof(views)); memcpy(m_pushedSamp, samps, sizeof(samps));
      }
        m_pushedFor = p; m_pushDirty = false;
    }
    m_bindDirty = false;
    }

    // ---- vertices ----
    if ((p->m_streams & 1u) && (m_vb != m_boundVb || m_vbOffset != m_boundVbOffset || m_vbStride != m_boundStride)) {
        VkDeviceSize stride = m_vbStride;
        vkCmdBindVertexBuffers2(cmd, 0, 1, &m_vb, &m_vbOffset, nullptr, &stride);
        m_boundVb = m_vb; m_boundVbOffset = m_vbOffset; m_boundStride = m_vbStride;
    }
    if ((p->m_streams & 2u) && (m_vb1 != m_boundVb1 || m_vb1Offset != m_boundVb1Offset || m_vb1Stride != m_boundStride1)) {
        VkDeviceSize stride = m_vb1Stride;
        vkCmdBindVertexBuffers2(cmd, 1, 1, &m_vb1, &m_vb1Offset, nullptr, &stride);
        m_boundVb1 = m_vb1; m_boundVb1Offset = m_vb1Offset; m_boundStride1 = m_vb1Stride;
    }
    if (m_prof.on) ++m_prof.draws;
    return true;
}

void Device::draw(uint32_t vertices, uint32_t first) {
    if (!prepareDraw()) return;
    vkCmdDraw(m_frames[frameSlot()].cmd, vertices, 1, first, 0);
}
void Device::drawIndexed(uint32_t indices, uint32_t first, int32_t baseVertex) {
    if (!m_ib || !prepareDraw()) return;
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    if (m_boundIb != m_ib) { vkCmdBindIndexBuffer(cmd, m_ib, 0, VK_INDEX_TYPE_UINT32); m_boundIb = m_ib; }
    vkCmdDrawIndexed(cmd, indices, 1, first, baseVertex, 0);
}
void Device::drawInstanced(uint32_t vertices, uint32_t instances, uint32_t firstInstance) {
    if (!prepareDraw()) return;
    vkCmdDraw(m_frames[frameSlot()].cmd, vertices, instances, 0, firstInstance);
}
void Device::drawIndexedInstanced(uint32_t indices, uint32_t instances, uint32_t first, int32_t baseVertex, uint32_t firstInstance) {
    if (!m_ib || !instances || !prepareDraw()) return;
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    if (m_boundIb != m_ib) { vkCmdBindIndexBuffer(cmd, m_ib, 0, VK_INDEX_TYPE_UINT32); m_boundIb = m_ib; }
    vkCmdDrawIndexed(cmd, indices, instances, first, baseVertex, firstInstance);
}

// ============================================================= timestamps ===
bool Device::enableStamps() {
    if (m_stamps.pool) return true;
    if (!m_ready || m_ctx.timestampPeriod() <= 0.0f) return false;
    VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = kStamps * kFrames;
    return vkCreateQueryPool(m_ctx.device(), &qc, nullptr, &m_stamps.pool) == VK_SUCCESS;
}
bool Device::stamp() {
    if (!m_stamps.pool) return false;
    ensureFrame();
    uint32_t& n = m_stamps.count[frameSlot()];
    if (n >= kStamps) return false;
    endRendering();
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    const uint32_t base = kStamps * (uint32_t)frameSlot();
    if (n == 0) vkCmdResetQueryPool(cmd, m_stamps.pool, base, kStamps);
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, m_stamps.pool, base + n);
    ++n;
    return true;
}
bool Device::readStamps(uint64_t& frame, std::vector<double>& ns) {
    if (!m_stamps.fresh) return false;
    m_stamps.fresh = false;
    frame = m_stamps.frame; ns = m_stamps.ns;
    return true;
}

// ============================================================ ray tracing ===
bool Device::transient(VkDeviceSize bytes, VkDeviceSize align, Transient& out) {
    int chunk; VkDeviceSize off; void* ptr;
    if (!bytes || !ringAlloc(bytes, align, chunk, off, ptr)) return false;
    const Chunk& c = m_chunks[(size_t)chunk];
    out.buf = c.buf; out.offset = off; out.ptr = ptr; out.address = c.address ? c.address + off : 0;
    return true;
}

DeviceBuffer* Device::createAccel(VkAccelerationStructureTypeKHR type, VkDeviceSize bytes) {
    // A structure sits at a multiple of 256 inside its buffer: at zero here.
    DeviceBuffer* b = createBuffer(bytes, BufAccel);
    if (!b) return nullptr;
    VkAccelerationStructureCreateInfoKHR ci = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
    ci.buffer = b->m_buf; ci.size = bytes; ci.type = type;
    if (vkCreateAccelerationStructureKHR(m_ctx.device(), &ci, nullptr, &b->m_accel) != VK_SUCCESS) { b->release(); return nullptr; }
    VkAccelerationStructureDeviceAddressInfoKHR ai = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR }; ai.accelerationStructure = b->m_accel;
    b->m_accelAddr = vkGetAccelerationStructureDeviceAddressKHR(m_ctx.device(), &ai);
    return b;
}

void Device::useForRays(Texture* t) {
    VkCommandBuffer cmd = frameCmd();
    use(cmd, t, 0, t->m_desc.mips, 0, t->m_desc.layers, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaderStages, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, false);
    flushBarriers(cmd);
}

// ================================================================= copies ===
void Device::recordMips(VkCommandBuffer cmd, Texture* t) {
    const TextureDesc& d = t->m_desc;
    for (uint32_t m = 1; m < d.mips; ++m) {
        use(cmd, t, m - 1, 1, 0, d.layers, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, false);
        use(cmd, t, m, 1, 0, d.layers, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
        flushBarriers(cmd);
        VkImageBlit b = {};
        b.srcSubresource = { t->m_aspect, m - 1, 0, d.layers }; b.dstSubresource = { t->m_aspect, m, 0, d.layers };
        b.srcOffsets[1] = { (int32_t)t->width(m - 1), (int32_t)t->height(m - 1), 1 };
        b.dstOffsets[1] = { (int32_t)t->width(m), (int32_t)t->height(m), 1 };
        vkCmdBlitImage(cmd, t->m_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, t->m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
    }
}

void Device::generateMips(Texture* t) {
    if (!t || !m_ready || t->m_desc.mips < 2) return;
    ensureFrame();
    endRendering();
    recordMips(m_frames[frameSlot()].cmd, t);
}

void Device::copyToBuffer(Texture* t, uint32_t mip, uint32_t layer, DeviceBuffer* dst) {
    if (!t || !dst || !m_ready) return;
    ensureFrame();
    endRendering();
    VkCommandBuffer cmd = m_frames[frameSlot()].cmd;
    use(cmd, t, mip, 1, layer, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, false);
    flushBarriers(cmd);
    VkBufferImageCopy r = {};
    r.imageSubresource = { t->m_aspect, mip, layer, 1 };
    r.imageExtent = { t->width(mip), t->height(mip), 1 };
    vkCmdCopyImageToBuffer(cmd, t->m_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst->m_buf, 1, &r);
    memoryBarrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
}

bool Device::readPixels(Texture* t, std::vector<uint8_t>& rgba) {
    if (!t || t->m_desc.samples != 1 || texelBytes(t->m_desc.format) != 4) return false;
    const size_t bytes = (size_t)t->width() * t->height() * 4;
    DeviceBuffer* b = createBuffer(bytes, BufReadback);
    if (!b) return false;
    copyToBuffer(t, 0, 0, b);
    flush();
    rgba.resize(bytes);
    const bool ok = b->read(rgba.data(), bytes);
    b->release();
    return ok;
}

}} // namespace pm::gpu
