// RayScene.cpp - see RayScene.h.
#include "RayScene.h"
#include <algorithm>
#include <chrono>
#include <cstring>

namespace pm { namespace gpu {

namespace {
constexpr VkPipelineStageFlags2 kBuild = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
constexpr VkPipelineStageFlags2 kFrag  = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
constexpr VkPipelineStageFlags2 kComp  = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
constexpr VkAccessFlags2 kAsR = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
constexpr VkAccessFlags2 kAsW = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;

struct SkinPush { uint64_t src, dst, idx; uint32_t count, stride; float half[3]; float speech; };

// A skinned structure is refitted this many times before it is built afresh: a
// box that has been stretched from a standing man to a fallen one is a bad box.
constexpr uint32_t kRefits = 48;
constexpr uint64_t kKeep = 600;              // frames an unused static structure lives
constexpr uint64_t kKeepPosed = 90;

double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
} // namespace

bool RayScene::init(Device* dev, const std::vector<uint32_t>& skinSpv, const std::vector<uint32_t>& bakeSpv, std::string& error) {
    if (!dev || !dev->hasRays()) { error = "no ray queries on this GPU"; return false; }
    m_dev = dev;
    VkDevice vd = dev->vk().device();
    auto layout = [&](const uint32_t* binding, uint32_t n, VkDescriptorSetLayoutCreateFlags flags) {
        VkDescriptorSetLayoutBinding b[4] = {};
        for (uint32_t i = 0; i < n; ++i) { b[i].binding = binding[i]; b[i].descriptorCount = 1; b[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; b[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT; }
        VkDescriptorSetLayoutCreateInfo ci = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; ci.flags = flags; ci.bindingCount = n; ci.pBindings = b;
        VkDescriptorSetLayout l = VK_NULL_HANDLE; vkCreateDescriptorSetLayout(vd, &ci, nullptr, &l); return l;
    };
    // The numbers shaderArgs() gives b0, b3 (set 0) and b2 (set 2).
    const uint32_t frameB[2] = { 0, 3 }, poseB[1] = { 2 - kDrawCBFirst };
    m_frameLayout = layout(frameB, 2, 0);
    m_emptyLayout = layout(nullptr, 0, 0);
    m_poseLayout  = layout(poseB, 1, VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    const VkDescriptorSetLayout sets[3] = { m_frameLayout, m_emptyLayout, m_poseLayout };
    VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(SkinPush) };
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pl.setLayoutCount = 3; pl.pSetLayouts = sets; pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pr;
    if (!m_frameLayout || !m_emptyLayout || !m_poseLayout || vkCreatePipelineLayout(vd, &pl, nullptr, &m_layout) != VK_SUCCESS) { error = "rays: pipeline layout"; shutdown(); return false; }
    auto pipeline = [&](const std::vector<uint32_t>& spv, const char* entry) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = spv.size() * 4; mi.pCode = spv.data();
        VkShaderModule mod = VK_NULL_HANDLE; VkPipeline p = VK_NULL_HANDLE;
        if (spv.empty() || vkCreateShaderModule(vd, &mi, nullptr, &mod) != VK_SUCCESS) return p;
        VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
        ci.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = mod; ci.stage.pName = entry;
        ci.layout = m_layout;
        vkCreateComputePipelines(vd, VK_NULL_HANDLE, 1, &ci, nullptr, &p);
        vkDestroyShaderModule(vd, mod, nullptr);
        return p;
    };
    m_skin = pipeline(skinSpv, "CSSkin"); m_bake = pipeline(bakeSpv, "CSBake");
    if (!m_skin || !m_bake) { error = "rays: compute pipelines"; shutdown(); return false; }

    const VkDescriptorPoolSize ps[5] = {
        { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, kFrames }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, kFrames },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, kFrames * Device::kRayTextures }, { VK_DESCRIPTOR_TYPE_SAMPLER, kFrames },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, kFrames * 2 } };
    VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = kFrames * 2; dp.poolSizeCount = 5; dp.pPoolSizes = ps;
    if (vkCreateDescriptorPool(vd, &dp, nullptr, &m_pool) != VK_SUCCESS) { error = "rays: descriptor pool"; shutdown(); return false; }
    SamplerDesc sd; sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    Sampler* samp = dev->sampler(sd);
    for (Slot& s : m_slots) {
        const VkDescriptorSetLayout two[2] = { dev->raySetLayout(), m_frameLayout };
        VkDescriptorSet out[2];
        VkDescriptorSetAllocateInfo ai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; ai.descriptorPool = m_pool; ai.descriptorSetCount = 2; ai.pSetLayouts = two;
        if (vkAllocateDescriptorSets(vd, &ai, out) != VK_SUCCESS) { error = "rays: descriptor sets"; shutdown(); return false; }
        s.set = out[0]; s.frameSet = out[1]; s.written.assign(Device::kRayTextures, 0);
        VkDescriptorImageInfo ii = { samp->handle, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = s.set; w.dstBinding = 3; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w.pImageInfo = &ii;
        vkUpdateDescriptorSets(vd, 1, &w, 0, nullptr);
        VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qi.queryType = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR; qi.queryCount = kQueries;
        if (vkCreateQueryPool(vd, &qi, nullptr, &s.sizes) != VK_SUCCESS) { error = "rays: query pool"; shutdown(); return false; }
    }
    m_tex.assign(Device::kRayTextures, TexSlot());
    return true;
}

void RayScene::drop(Blas& b) {
    if (b.as) b.as->release();
    if (b.pos) b.pos->release();
    b.as = b.pos = nullptr;
}

void RayScene::shutdown() {
    if (!m_dev) return;
    VkDevice vd = m_dev->vk().device();
    vkDeviceWaitIdle(vd);
    for (auto& e : m_blas) drop(e.second);
    m_blas.clear(); m_tex.clear(); m_texOf.clear(); m_draws.clear(); m_poses.clear(); m_poseBytes.clear();
    if (m_tlas) { m_tlas->release(); m_tlas = nullptr; }
    if (m_scratch) { m_scratch->release(); m_scratch = nullptr; }
    for (Slot& s : m_slots) { if (s.sizes) vkDestroyQueryPool(vd, s.sizes, nullptr); s = Slot(); }
    if (m_pool) vkDestroyDescriptorPool(vd, m_pool, nullptr);
    if (m_skin) vkDestroyPipeline(vd, m_skin, nullptr);
    if (m_bake) vkDestroyPipeline(vd, m_bake, nullptr);
    if (m_layout) vkDestroyPipelineLayout(vd, m_layout, nullptr);
    for (VkDescriptorSetLayout l : { m_frameLayout, m_emptyLayout, m_poseLayout }) if (l) vkDestroyDescriptorSetLayout(vd, l, nullptr);
    m_pool = VK_NULL_HANDLE; m_skin = m_bake = VK_NULL_HANDLE; m_layout = VK_NULL_HANDLE;
    m_frameLayout = m_emptyLayout = m_poseLayout = VK_NULL_HANDLE;
    m_tlasRoom = 0; m_open = false; m_dev = nullptr;
}

void RayScene::barrier(VkCommandBuffer cmd, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkMemoryBarrier2 b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da;
    VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cmd, &d);
}

void RayScene::begin() {
    if (!m_dev) return;
    ++m_frame;
    m_draws.clear(); m_poses.clear(); m_poseBytes.clear();
    m_open = true;
}

uint32_t RayScene::texture(Texture* t) {
    if (!t || !m_open) return ~0u;
    auto it = m_texOf.find(t->uid());
    if (it != m_texOf.end()) { m_tex[it->second].used = m_frame; m_tex[it->second].tex = t; return it->second; }
    uint32_t at = ~0u;
    for (uint32_t i = 0; i < (uint32_t)m_tex.size(); ++i)      // free, or not asked for in a long while
        if (!m_tex[i].tex || m_tex[i].used + 120 < m_frame) { at = i; break; }
    if (at == ~0u) return ~0u;
    if (m_tex[at].uid) m_texOf.erase(m_tex[at].uid);
    m_tex[at] = TexSlot{ t, t->uid(), m_frame };
    m_texOf[t->uid()] = at;
    return at;
}

uint32_t RayScene::addPose(const void* bones, size_t bytes) {
    if (!m_open) return 0;
    Device::Transient t;
    if (!m_dev->transient(bytes, 256, t)) return 0;
    memcpy(t.ptr, bones, bytes);
    m_poses.push_back(t); m_poseBytes.push_back(bytes);
    return (uint32_t)m_poses.size();
}

// The sizes asked for when this slot last ran are in by now: move every
// structure into a buffer of that size.
void RayScene::collectSizes(Slot& s, VkCommandBuffer cmd) {
    if (s.asked.empty()) return;
    std::vector<VkDeviceSize> size(s.asked.size());
    const VkResult r = vkGetQueryPoolResults(m_dev->vk().device(), s.sizes, 0, (uint32_t)size.size(), size.size() * sizeof(VkDeviceSize), size.data(),
                                             sizeof(VkDeviceSize), VK_QUERY_RESULT_64_BIT);
    for (size_t i = 0; i < s.asked.size(); ++i) {
        auto it = m_blas.find(s.asked[i]);
        if (it == m_blas.end() || !it->second.compact) continue;
        Blas& b = it->second;
        b.compact = false;
        if (r != VK_SUCCESS || !size[i] || size[i] >= b.room) continue;
        DeviceBuffer* small = m_dev->createAccel(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, size[i]);
        if (!small) continue;
        VkCopyAccelerationStructureInfoKHR ci = { VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR };
        ci.src = b.as->accel(); ci.dst = small->accel(); ci.mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR;
        vkCmdCopyAccelerationStructureKHR(cmd, &ci);
        b.as->release();
        b.as = small; b.room = size[i];
    }
    s.asked.clear();
}

void RayScene::end(const void* frame, size_t frameBytes, const void* weather, size_t weatherBytes) {
    if (!m_dev || !m_open) return;
    const double t0 = nowMs();
    m_open = false;
    VkDevice vd = m_dev->vk().device();
    Slot& slot = m_slots[m_dev->frameSlot()];
    VkCommandBuffer cmd = m_dev->frameCmd();
    m_stats = RayStats();

    // Whatever wrote a vertex or a structure before now is done before we read it.
    barrier(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, kBuild | kComp, kAsR | kAsW | VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_UNIFORM_READ_BIT);
    collectSizes(slot, cmd);

    // ---- which structure each draw wants, and what has to be done to it ----
    struct Work {
        Blas* b; Key key; VkAccelerationStructureGeometryKHR geo; VkAccelerationStructureBuildRangeInfoKHR range;
        VkBuildAccelerationStructureFlagsKHR flags; bool refit, fixed; VkDeviceSize scratch;
        const RayDraw* d; DeviceBuffer* baked;
    };
    std::vector<Work> work;
    std::vector<const Blas*> of(m_draws.size(), nullptr);
    std::unordered_map<uint64_t, uint32_t> nth;              // draws without an owner are told apart by order
    uint32_t spent = 0;
    for (size_t i = 0; i < m_draws.size(); ++i) {
        const RayDraw& d = m_draws[i];
        if (!d.vb || !d.ib || d.count < 3 || !d.stride) continue;
        const bool posed = d.pose != 0;
        Key k;
        k.a = d.vb->uid() << 24 | (uint64_t)(uint8_t)d.stride << 8 | ((d.rec.flags & RayCut) ? 1u : 0u);
        k.b = d.ib->uid();
        k.c = (uint64_t)d.first << 32 | d.count;
        k.d = (uint64_t)(uint32_t)d.base;
        if (d.bake) {
            // Sizes to a tenth of a millimetre, folded into what a module leaves free.
            uint64_t h = 1469598103934665603ull;
            for (float v : d.half) h = (h ^ (uint64_t)(int64_t)(v * 10000.0f + 0.5f)) * 1099511628211ull;
            k.d ^= h | 1ull << 63;
        }
        if (posed) {
            uint64_t who = d.owner;
            if (!who) who = 1ull << 40 | ++nth[k.a ^ k.b * 31u ^ k.c];
            k.d ^= who * 0x9E3779B97F4A7C15ull;
        }
        Blas& b = m_blas[k];
        const bool again = b.used == m_frame;                // another instance of the same
        b.used = m_frame;
        if (again) { if (b.as) of[i] = &b; continue; }
        b.tris = d.count / 3;
        const bool stale = b.as && (b.versionV != d.vb->version() || b.versionI != d.ib->version());
        if (stale) ++b.rewrites;
        const bool dynamic = posed || b.rewrites > 0;
        if (b.as && !stale && !posed) { of[i] = &b; continue; }
        if (!dynamic) {
            if (spent && spent + b.tris > staticBudget) { ++m_stats.waiting; continue; }
            if (work.size() >= 2048) { ++m_stats.waiting; continue; }
            spent += b.tris;
        }
        Work w = {};
        w.b = &b; w.key = k; w.d = &d; w.fixed = !dynamic;
        w.flags = !dynamic ? VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR
                : posed ? VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR
                        : VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
        const uint32_t verts = (uint32_t)(d.vb->size() / d.stride);
        w.geo = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
        w.geo.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        w.geo.flags = (d.rec.flags & RayCut) ? VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR : VK_GEOMETRY_OPAQUE_BIT_KHR;
        VkAccelerationStructureGeometryTrianglesDataKHR& t = w.geo.geometry.triangles;
        t = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR };
        t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        t.vertexData.deviceAddress = m_dev->address(d.vb); t.vertexStride = d.stride; t.maxVertex = verts ? verts - 1 : 0;
        t.indexType = VK_INDEX_TYPE_UINT32; t.indexData.deviceAddress = m_dev->address(d.ib);
        w.range.primitiveCount = d.count / 3; w.range.primitiveOffset = d.first * 4; w.range.firstVertex = (uint32_t)d.base;
        if (posed) {
            if (!b.pos || b.verts != verts) {
                if (b.pos) b.pos->release();
                b.pos = m_dev->createBuffer((size_t)verts * 16, BufStorage); b.verts = verts;
                b.age = kRefits;
            }
            if (!b.pos) continue;
            t.vertexData.deviceAddress = m_dev->address(b.pos); t.vertexStride = 16;
            w.refit = b.as && !stale && b.age < kRefits;
        }
        work.push_back(w);
        of[i] = &b;                                           // it will be there by the time of the TLAS
    }

    // ---- vertices worked out on the GPU ----
    {
        Device::Transient fr, we;
        bool bound = false;
        VkPipeline cur = VK_NULL_HANDLE;
        auto start = [&]() {
            if (bound) return true;
            if (!m_dev->transient(frameBytes, 256, fr) || !m_dev->transient(weatherBytes, 256, we)) return false;
            memcpy(fr.ptr, frame, frameBytes); memcpy(we.ptr, weather, weatherBytes);
            VkDescriptorBufferInfo bi[2] = { { fr.buf, fr.offset, frameBytes }, { we.buf, we.offset, weatherBytes } };
            VkWriteDescriptorSet w[2] = {};
            for (int k = 0; k < 2; ++k) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = slot.frameSet; w[k].dstBinding = k ? 3u : 0u; w[k].descriptorCount = 1;
                                          w[k].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[k].pBufferInfo = &bi[k]; }
            vkUpdateDescriptorSets(vd, 2, w, 0, nullptr);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 0, 1, &slot.frameSet, 0, nullptr);
            bound = true;
            return true;
        };
        for (Work& w : work) {
            const RayDraw& d = *w.d;
            if (!d.pose && !d.bake) continue;
            if (!start()) break;
            SkinPush p = {};
            p.src = m_dev->address(d.vb); p.stride = d.stride; p.speech = d.speech;
            memcpy(p.half, d.half, sizeof(p.half));
            VkPipeline want = d.pose ? m_skin : m_bake;
            if (want != cur) { vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, want); cur = want; }
            if (d.pose) {
                p.dst = m_dev->address(w.b->pos); p.count = w.b->verts;
                const Device::Transient& bones = m_poses[d.pose - 1];
                VkDescriptorBufferInfo bi = { bones.buf, bones.offset, m_poseBytes[d.pose - 1] };
                VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; ws.dstBinding = 2 - kDrawCBFirst; ws.descriptorCount = 1;
                ws.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; ws.pBufferInfo = &bi;
                vkCmdPushDescriptorSetKHR(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 2, 1, &ws);
            } else {
                // One vertex per index, in order: the range needs no other vertices.
                w.baked = m_dev->createBuffer((size_t)d.count * 12, BufStorage);
                if (!w.baked) { w.b = nullptr; continue; }
                p.dst = m_dev->address(w.baked); p.count = d.count;
                p.src = m_dev->address(d.vb) + (uint64_t)((int64_t)d.base * (int64_t)d.stride);
                VkAccelerationStructureGeometryTrianglesDataKHR& t = w.geo.geometry.triangles;
                t.vertexData.deviceAddress = p.dst; t.vertexStride = 12; t.maxVertex = d.count - 1;
                t.indexType = VK_INDEX_TYPE_NONE_KHR; t.indexData.deviceAddress = 0;
                w.range.primitiveOffset = 0; w.range.firstVertex = 0;
                p.idx = m_dev->address(d.ib) + (uint64_t)d.first * 4;
            }
            vkCmdPushConstants(cmd, m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(p), &p);
            vkCmdDispatch(cmd, (p.count + 63) / 64, 1, 1);
        }
        if (bound) barrier(cmd, kComp, VK_ACCESS_2_SHADER_WRITE_BIT, kBuild | kFrag, VK_ACCESS_2_SHADER_READ_BIT);
    }

    // ---- bottom level ----
    const VkDeviceSize align = std::max<VkDeviceSize>(m_dev->vk().rayScratchAlign(), 256);
    VkDeviceSize scratch = 0;
    std::vector<VkAccelerationStructureBuildGeometryInfoKHR> infos;
    std::vector<const VkAccelerationStructureBuildRangeInfoKHR*> ranges;
    std::vector<VkDeviceSize> at;
    infos.reserve(work.size()); ranges.reserve(work.size());
    std::vector<Work*> fixed;
    for (Work& w : work) {
        if (!w.b) continue;
        Blas& b = *w.b;
        if (w.d->bake && !w.baked) { continue; }
        VkAccelerationStructureBuildGeometryInfoKHR bi = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
        bi.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR; bi.flags = w.flags;
        bi.mode = w.refit ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        bi.geometryCount = 1; bi.pGeometries = &w.geo;
        VkAccelerationStructureBuildSizesInfoKHR sz = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
        vkGetAccelerationStructureBuildSizesKHR(vd, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &w.range.primitiveCount, &sz);
        if (!w.refit && (!b.as || b.room < sz.accelerationStructureSize || b.compact)) {
            if (b.as) b.as->release();
            // Room to grow for a mesh that is rewritten: a dent adds triangles.
            b.room = sz.accelerationStructureSize + (w.fixed ? 0 : sz.accelerationStructureSize / 4);
            b.as = m_dev->createAccel(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, b.room);
            b.compact = false;
            if (!b.as) { b.room = 0; continue; }
        }
        bi.dstAccelerationStructure = b.as->accel();
        bi.srcAccelerationStructure = w.refit ? b.as->accel() : VK_NULL_HANDLE;
        b.versionV = w.d->vb->version(); b.versionI = w.d->ib->version();
        b.age = w.refit ? b.age + 1 : (uint32_t)(w.key.d % (kRefits / 2));      // staggered, or a crowd is rebuilt all at once
        b.built = m_frame;
        at.push_back(scratch);
        const VkDeviceSize need = w.refit ? sz.updateScratchSize : sz.buildScratchSize;
        scratch = (scratch + need + align - 1) / align * align;
        infos.push_back(bi); ranges.push_back(&w.range);
        if (w.fixed) { ++m_stats.builtStatic; if (fixed.size() < kQueries) fixed.push_back(&w); }
        else if (w.refit) ++m_stats.refitted;
        else ++m_stats.builtDynamic;
    }

    // ---- top level: its size depends only on how many instances there are ----
    Device::Transient inst, recs;
    uint32_t n = 0;
    for (const Blas* b : of) if (b && b->as) ++n;
    VkAccelerationStructureGeometryKHR tg = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR };
    VkAccelerationStructureBuildGeometryInfoKHR ti = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
    ti.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR; ti.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    ti.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; ti.geometryCount = 1; ti.pGeometries = &tg;
    VkAccelerationStructureBuildSizesInfoKHR ts = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(vd, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &ti, &n, &ts);
    if (!m_tlas || m_tlasRoom < ts.accelerationStructureSize) {
        if (m_tlas) m_tlas->release();
        m_tlasRoom = ts.accelerationStructureSize + ts.accelerationStructureSize / 2;
        m_tlas = m_dev->createAccel(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, m_tlasRoom);
    }
    const VkDeviceSize whole = std::max(scratch, ts.buildScratchSize) + align;
    if (!m_scratch || m_scratch->size() < whole) {
        if (m_scratch) m_scratch->release();
        m_scratch = m_dev->createBuffer((size_t)(whole + whole / 4), BufStorage);
    }
    if (!m_tlas || !m_scratch) return;
    const uint64_t scratchAt = (m_dev->address(m_scratch) + align - 1) / align * align;

    if (!infos.empty()) {
        for (size_t i = 0; i < infos.size(); ++i) infos[i].scratchData.deviceAddress = scratchAt + at[i];
        vkCmdBuildAccelerationStructuresKHR(cmd, (uint32_t)infos.size(), infos.data(), ranges.data());
        barrier(cmd, kBuild, kAsW, kBuild, kAsR | kAsW);
    }
    if (!fixed.empty()) {
        std::vector<VkAccelerationStructureKHR> as;
        for (Work* w : fixed) { as.push_back(w->b->as->accel()); slot.asked.push_back(w->key); w->b->compact = true; }
        vkCmdResetQueryPool(cmd, slot.sizes, 0, (uint32_t)as.size());
        vkCmdWriteAccelerationStructuresPropertiesKHR(cmd, (uint32_t)as.size(), as.data(), VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR, slot.sizes, 0);
    }
    for (Work& w : work) if (w.baked) w.baked->release();

    // ---- instances and their records ----
    if (!m_dev->transient(std::max<size_t>(n, 1) * sizeof(VkAccelerationStructureInstanceKHR), 16, inst) ||
        !m_dev->transient(std::max<size_t>(n, 1) * sizeof(RayRecord), 256, recs)) return;
    VkAccelerationStructureInstanceKHR* io = (VkAccelerationStructureInstanceKHR*)inst.ptr;
    RayRecord* ro = (RayRecord*)recs.ptr;
    uint32_t k = 0;
    for (size_t i = 0; i < m_draws.size(); ++i) {
        const Blas* b = of[i];
        if (!b || !b->as) continue;
        const RayDraw& d = m_draws[i];
        VkAccelerationStructureInstanceKHR v = {};
        memcpy(&v.transform, d.world, sizeof(d.world));
        v.instanceCustomIndex = k; v.mask = d.mask;
        v.flags = d.cullBack ? 0 : VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
        v.accelerationStructureReference = b->as->accelAddress();
        RayRecord r = d.rec;
        r.vb = m_dev->address(d.vb) + (uint64_t)((int64_t)d.base * (int64_t)d.stride);
        r.ib = m_dev->address(d.ib) + (uint64_t)d.first * 4;
        if (d.pose) { r.pos = m_dev->address(b->pos) + (uint64_t)((int64_t)d.base * 16); r.flags |= RayPosed; ++m_stats.skinned; }
        io[k] = v; ro[k] = r;
        m_stats.triangles += b->tris;
        ++k;
    }
    m_stats.instances = (int)k;

    tg.geometry.instances.data.deviceAddress = inst.address;
    ti.dstAccelerationStructure = m_tlas->accel(); ti.scratchData.deviceAddress = scratchAt;
    VkAccelerationStructureBuildRangeInfoKHR tr = {}; tr.primitiveCount = k;
    const VkAccelerationStructureBuildRangeInfoKHR* trp = &tr;
    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &ti, &trp);
    barrier(cmd, kBuild, kAsW, kFrag, kAsR);

    // ---- what the shaders bind ----
    for (TexSlot& t : m_tex) if (t.tex && t.used == m_frame) m_dev->useForRays(t.tex);
    std::vector<VkDescriptorImageInfo> ii; ii.reserve(m_tex.size());
    std::vector<VkWriteDescriptorSet> w;
    for (uint32_t i = 0; i < (uint32_t)m_tex.size(); ++i) {
        const TexSlot& t = m_tex[i];
        if (!t.tex || t.used != m_frame || slot.written[i] == t.uid) continue;
        const TextureDesc& td = t.tex->desc();
        ii.push_back({ VK_NULL_HANDLE, t.tex->view(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, td.mips, 0, td.layers)->handle, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL });
        VkWriteDescriptorSet x = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; x.dstSet = slot.set; x.dstBinding = 2; x.dstArrayElement = i; x.descriptorCount = 1;
        x.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; x.pImageInfo = &ii.back();
        w.push_back(x);
        slot.written[i] = t.uid;
    }
    const VkAccelerationStructureKHR top = m_tlas->accel();
    VkWriteDescriptorSetAccelerationStructureKHR wa = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR }; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &top;
    VkDescriptorBufferInfo rb = { recs.buf, recs.offset, std::max<size_t>(k, 1) * sizeof(RayRecord) };
    VkWriteDescriptorSet x = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; x.dstSet = slot.set; x.descriptorCount = 1;
    x.dstBinding = 0; x.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; x.pNext = &wa; w.push_back(x);
    x.dstBinding = 1; x.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; x.pNext = nullptr; x.pBufferInfo = &rb; w.push_back(x);
    vkUpdateDescriptorSets(vd, (uint32_t)w.size(), w.data(), 0, nullptr);
    m_dev->setRaySet(slot.set);

    // ---- what nobody has asked for in a while goes ----
    for (auto it = m_blas.begin(); it != m_blas.end();) {
        Blas& b = it->second;
        m_stats.bytes += b.room + (b.pos ? b.pos->size() : 0);
        const uint64_t idle = m_frame - b.used;
        if (idle > (b.pos ? kKeepPosed : kKeep)) { drop(b); it = m_blas.erase(it); } else ++it;
    }
    m_stats.bytes += m_tlasRoom + m_scratch->size();
    m_stats.structures = (int)m_blas.size();
    m_stats.cpuMs = (float)(nowMs() - t0);
}

}} // namespace pm::gpu
