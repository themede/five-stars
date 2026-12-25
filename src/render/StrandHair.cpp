// StrandHair.cpp - see StrandHair.h. The structs here are those of hair_cs.hlsl and hair.hlsl.
#include "StrandHair.h"
#include "../hair/HairKernel.h"
#include <cstring>

namespace pm {
using namespace gpu;
namespace {
constexpr int kPoints = 24;              // of a drawn hair
constexpr int kGrid = 64;
constexpr float kCell = .0075f;
constexpr uint32_t kFillEvery = 2;       // every n-th hair fills the light grid
constexpr uint32_t kShadowEvery = 4;     // ... is drawn into the shadow maps, that much wider

struct Two { uint32_t lo, hi; Two(uint64_t a = 0) : lo((uint32_t)a), hi((uint32_t)(a >> 32)) {} };
struct HairFrameGPU {
    hairk::HairMove move;
    float grid[4], sun[4], frizz[4];
    uint32_t draw[4];
    Two pos, vel, rest, aim, guide, solid, strand, line, cell, light, copy, pad;
};
struct CBHairGPU {
    Mat4 clip;
    float at[4], eye[4], nudge[4], colour[4], look[4];
    uint32_t count[4];
    Two line, strand;
};
hairk::float4 f4(const Quat& q) { return hairk::float4(q.x, q.y, q.z, q.w); }
hairk::float4 f4(const Vec3& v, float w) { return hairk::float4(v.x, v.y, v.z, w); }
} // namespace

bool StrandHairKit::init(Renderer& gfx, std::string& error) {
    m_dev = gfx.device();
    if (!m_dev->vk().addresses()) { error = "hair: this card's shaders cannot read buffers by address"; return false; }
    VkDevice vd = m_dev->vk().device();
    VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 8 };
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pr;
    if (vkCreatePipelineLayout(vd, &pl, nullptr, &m_layout) != VK_SUCCESS) { error = "hair: pipeline layout"; return false; }
    static const char* const entry[Passes] = { "CSMove", "CSGrow", "CSSolid", "CSFill", "CSLight", "CSShade", "CSCopy" };
    for (int i = 0; i < Passes; ++i) {
        std::vector<uint32_t> spv;
        if (!loadShaderStage(gfx.shaderDir() + L"hair_cs.hlsl", entry[i], L"cs_6_5", spv, error)) { shutdown(); return false; }
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = spv.size()*4; mi.pCode = spv.data();
        VkShaderModule mod = VK_NULL_HANDLE;
        if (vkCreateShaderModule(vd, &mi, nullptr, &mod) != VK_SUCCESS) { error = std::string("hair: ") + entry[i]; shutdown(); return false; }
        VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
        ci.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = mod; ci.stage.pName = entry[i];
        ci.layout = m_layout;
        const VkResult r = vkCreateComputePipelines(vd, VK_NULL_HANDLE, 1, &ci, nullptr, &m_pipe[i]);
        vkDestroyShaderModule(vd, mod, nullptr);
        if (r != VK_SUCCESS) { error = std::string("hair: pipeline ") + entry[i]; shutdown(); return false; }
    }
    VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = 4;
    if (m_dev->vk().timestampPeriod() > 0) vkCreateQueryPool(vd, &qc, nullptr, &m_clock);

    static const gpu::VertexElement none = { "NONE", 0, VK_FORMAT_R32_SFLOAT, 0 };      // the points are pulled by number
    ShaderProgramDesc d; d.file = L"hair.hlsl"; d.vsScene = d.vsPrepass = d.vsShadow = "VSHair"; d.psScene = "PSHair"; d.psPrepass = "PSHairPre"; d.psShadow = "PSHairShadow";
    d.layout = &none; d.layoutCount = 0; d.twoSided = true;
    m_program = gfx.registerProgram(d);
    if (m_program < 0) { error = "hair: " + gfx.lastError(); shutdown(); return false; }
    m_cb = m_dev->createConstantBuffer(sizeof(CBHairGPU));
    return true;
}

void StrandHairKit::shutdown() {
    if (!m_dev) return;
    m_dev->flush();
    VkDevice vd = m_dev->vk().device();
    for (VkPipeline& p : m_pipe) { if (p) vkDestroyPipeline(vd, p, nullptr); p = VK_NULL_HANDLE; }
    if (m_layout) vkDestroyPipelineLayout(vd, m_layout, nullptr);
    if (m_clock) vkDestroyQueryPool(vd, m_clock, nullptr);
    if (m_cb) m_cb->release();
    m_layout = VK_NULL_HANDLE; m_clock = VK_NULL_HANDLE; m_cb = nullptr; m_dev = nullptr;
}

bool StrandHair::load(Renderer& gfx, const HairAsset& a, std::string& error) {
    release();
    gpu::Device* dev = gfx.device();
    const int G = a.guides(); const size_t P = (size_t)G*kHairPoints;
    if (!G || a.strand.empty() || a.rest.size() != P || a.aim.size() != P) { error = "hair: empty style"; return false; }
    m_guides = G; m_hairs = m_drawn = (int)a.strand.size();
    std::vector<float> two; for (int g = 0; g < G; ++g) { two.push_back(a.seg[g]); two.push_back(a.phase[g]); }
    std::vector<float> solid = a.head.d; solid.insert(solid.end(), a.trunk.d.begin(), a.trunk.d.end());
    std::vector<HairF4> zero(P);
    m_bytes = 0;
    auto make = [&](size_t bytes, const void* data) { m_bytes += bytes; return dev->createBuffer(bytes, gpu::BufStorage, data); };
    m_pos = make(P*16, a.rest.data()); m_vel = make(P*16, zero.data()); m_rest = make(P*16, a.rest.data()); m_aim = make(P*16, a.aim.data());
    m_guide = make(two.size()*4, two.data()); m_solid = make(solid.size()*4, solid.data()); m_strand = make(a.strand.size()*sizeof(HairStrand), a.strand.data());
    m_line = make((size_t)m_hairs*kPoints*16, nullptr); m_cell = make(kGrid*kGrid*kGrid*4, nullptr); m_light = make(kGrid*kGrid*kGrid*8, nullptr);
    for (gpu::DeviceBuffer* b : { m_pos, m_vel, m_rest, m_aim, m_guide, m_solid, m_strand, m_line, m_cell, m_light }) if (!b) { error = "hair: no memory on the card"; release(); return false; }
    m_headBox = a.head; m_trunkBox = a.trunk; m_headBox.d.clear(); m_trunkBox.d.clear();
    m_trunkFirst = (uint32_t)a.head.d.size();
    m_first = true; return true;
}

void StrandHair::release() {
    for (gpu::DeviceBuffer** b : { &m_pos, &m_vel, &m_rest, &m_aim, &m_guide, &m_solid, &m_strand, &m_line, &m_cell, &m_light, &m_copy }) { if (*b) (*b)->release(); *b = nullptr; }
}

void StrandHair::run(StrandHairKit& kit, VkCommandBuffer cmd, int pass, uint32_t groups) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, kit.m_pipe[pass]);
    vkCmdPushConstants(cmd, kit.m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, 8, &m_frame);
    vkCmdDispatch(cmd, groups, 1, 1);
}

void StrandHair::update(StrandHairKit& kit, Renderer& gfx, const StrandHairFrame& f) {
    if (!valid() || !kit.valid()) return;
    gpu::Device* dev = gfx.device();
    if (m_first) { m_head = f.head; m_chest = f.chest; m_headRot = f.headRot; m_chestRot = f.chestRot; }
    const float dt = clampf(f.dt, 1/1000.f, 1/10.f);
    // A step of more than a car's speed is a jump, not a motion.
    const bool jump = m_first || f.reset || length(f.head - m_head) > 90.f*dt + .2f;
    m_drawn = std::max(64, std::min(m_hairs, (int)(m_hairs*saturate(f.share))));
    const float wide = look.width*(float)m_hairs/(float)m_drawn;

    HairFrameGPU F = {};
    hairk::HairMove& m = F.move;
    m.headRot0 = f4(m_headRot); m.headRot1 = f4(f.headRot); m.travel = f4(jump ? Vec3(0, 0, 0) : f.head - m_head, dt);
    m.trunkRot0 = f4(m_chestRot); m.trunkRot1 = f4(f.chestRot);
    m.trunkPos0 = f4(m_chest - m_head, 0); m.trunkPos1 = f4(f.chest - f.head, 0);
    m.air = f4(f.wind, std::fmod(f.clock, 600.f)); m.gravity = hairk::float4(0, -9.81f, 0, f.gust);
    m.bend = hairk::hairBendDefault(); m.loss = hairk::hairLossDefault();
    m.count.x = (uint32_t)m_guides; m.count.y = (uint32_t)clampf(std::ceil(dt*120.f - .01f), 1.f, 12.f); m.count.z = jump ? 1u : 0u; m.count.w = (uint32_t)m_drawn;
    auto box = [](const HairSolid& g, uint32_t first) { hairk::HairSolidBox b; b.lo = hairk::float4(g.lo.x, g.lo.y, g.lo.z, g.cell); b.size.x = (uint32_t)g.n[0]; b.size.y = (uint32_t)g.n[1]; b.size.z = (uint32_t)g.n[2]; b.size.w = first; return b; };
    m.head = box(m_headBox, 0); m.trunk = box(m_trunkBox, m_trunkFirst);

    const Vec3 mid = rotate(f.headRot, Vec3(0, .062f, .0f)), lo = mid - Vec3(1, 1, 1)*(.5f*kGrid*kCell);
    F.grid[0] = lo.x; F.grid[1] = lo.y; F.grid[2] = lo.z; F.grid[3] = kCell;
    const Vec3 sun = normalizeSafe(f.sun, Vec3(0, 1, 0)); F.sun[0] = sun.x; F.sun[1] = sun.y; F.sun[2] = sun.z; F.sun[3] = wide;
    F.frizz[0] = look.frizz; F.frizz[1] = look.frizzWild; F.frizz[2] = look.lock; F.frizz[3] = .0012f;
    F.draw[0] = (uint32_t)m_drawn; F.draw[1] = kPoints; F.draw[2] = kFillEvery;
    F.pos = dev->address(m_pos); F.vel = dev->address(m_vel); F.rest = dev->address(m_rest); F.aim = dev->address(m_aim); F.guide = dev->address(m_guide); F.solid = dev->address(m_solid);
    F.strand = dev->address(m_strand); F.line = dev->address(m_line); F.cell = dev->address(m_cell); F.light = dev->address(m_light); F.copy = m_copy ? dev->address(m_copy) : 0;

    VkCommandBuffer cmd = dev->frameCmd();
    gpu::Device::Transient t; if (!dev->transient(sizeof F, 256, t)) return;
    memcpy(t.ptr, &F, sizeof F); m_frame = t.address;

    const int slot = dev->frameSlot() & 1;
    if (kit.m_clock) {
        uint64_t q[2] = {};
        if (kit.m_asked[slot] && vkGetQueryPoolResults(dev->vk().device(), kit.m_clock, (uint32_t)slot*2, 2, sizeof q, q, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS && q[1] > q[0]) m_ms = (float)((q[1] - q[0])*dev->vk().timestampPeriod()*1e-6);
        vkCmdResetQueryPool(cmd, kit.m_clock, (uint32_t)slot*2, 2);
    }
    const VkPipelineStageFlags2 comp = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, vert = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
    const VkAccessFlags2 rd = VK_ACCESS_2_SHADER_READ_BIT, wr = VK_ACCESS_2_SHADER_WRITE_BIT;
    auto wait = [&] { gpu::memoryBarrier(cmd, comp, wr, comp, rd | wr); };
    gpu::memoryBarrier(cmd, comp | vert, wr, comp, rd | wr);          // the last frame has finished drawing them
    if (kit.m_clock) { vkCmdWriteTimestamp2(cmd, comp, kit.m_clock, (uint32_t)slot*2); }
    const uint32_t cells = kGrid*kGrid*kGrid;
    run(kit, cmd, StrandHairKit::Move, (uint32_t)(m_guides + 31)/32);
    run(kit, cmd, StrandHairKit::Solid, cells/64);                    // independent of the guides
    wait();
    run(kit, cmd, StrandHairKit::Grow, (uint32_t)(m_drawn + 31)/32); wait();
    run(kit, cmd, StrandHairKit::Fill, (uint32_t)(((uint32_t)m_drawn/kFillEvery)*kPoints + 63)/64); wait();
    run(kit, cmd, StrandHairKit::Light, cells/64); wait();
    run(kit, cmd, StrandHairKit::Shade, (uint32_t)(m_drawn + 63)/64);
    if (m_copy) { wait(); run(kit, cmd, StrandHairKit::Copy, (uint32_t)(m_guides*kHairPoints + 63)/64); }
    gpu::memoryBarrier(cmd, comp, wr, comp | vert, rd | wr);
    if (kit.m_clock) { vkCmdWriteTimestamp2(cmd, comp, kit.m_clock, (uint32_t)slot*2 + 1); kit.m_asked[slot] = true; }
    m_head = f.head; m_chest = f.chest; m_headRot = f.headRot; m_chestRot = f.chestRot; m_eye = f.eye; m_first = false;
}

void StrandHair::draw(StrandHairKit& kit, Renderer& gfx) {
    if (!valid() || m_first || !kit.valid() || !gfx.visible(m_head + Vec3(0, .05f, 0), .42f)) return;
    if (!gfx.bindProgram(kit.m_program)) return;
    gpu::Device* dev = gfx.device();
    const RenderPass pass = gfx.pass(); const bool shadow = pass != RenderPass::Prepass && pass != RenderPass::Scene;
    // "From the head bone" to clip space, multiplied out in double: far from the
    // origin the hairs keep their tenth of a millimetre.
    const Mat4& vp = gfx.passViewProj(); CBHairGPU c = {};
    c.clip = vp; for (int k = 0; k < 4; ++k) c.clip.m[3][k] = (float)((double)m_head.x*vp.m[0][k] + (double)m_head.y*vp.m[1][k] + (double)m_head.z*vp.m[2][k] + (double)vp.m[3][k]);
    c.at[0] = m_head.x; c.at[1] = m_head.y; c.at[2] = m_head.z; c.at[3] = look.width*(float)m_hairs/(float)m_drawn;
    const Vec3 fwd(vp.m[0][3], vp.m[1][3], vp.m[2][3]), up(vp.m[0][1], vp.m[1][1], vp.m[2][1]);
    if (shadow) {
        const Vec3 d = lengthSq(fwd) > 1e-8f ? fwd : Vec3(vp.m[0][2], vp.m[1][2], vp.m[2][2]); const Vec3 e = normalizeSafe(d, Vec3(0, -1, 0))*-1.f;
        c.eye[0] = e.x; c.eye[1] = e.y; c.eye[2] = e.z; c.eye[3] = gfx.passTexel() > 0 ? gfx.passTexel() : .004f; c.nudge[2] = 1;
    } else {
        c.eye[3] = 2.f/std::max(1e-3f, length(up)*(float)dev->height());
    }
    if (!shadow) { const Vec3 e = m_eye - m_head; c.eye[0] = e.x; c.eye[1] = e.y; c.eye[2] = e.z; }
    c.nudge[3] = (float)(dev->frameNumber() & 1023);
    c.colour[0] = look.colour.x; c.colour[1] = look.colour.y; c.colour[2] = look.colour.z; c.colour[3] = look.rough;
    c.look[0] = look.shine; c.look[1] = look.through; c.look[2] = look.grey; c.look[3] = (float)gfx.postfx().sampleCount();
    c.count[0] = kPoints; c.count[1] = shadow ? kShadowEvery : 1u;
    c.line = dev->address(m_line); c.strand = dev->address(m_strand);
    kit.m_cb->update(&c, sizeof c); dev->setCB(9, kit.m_cb);
    gpu::DepthState eq; eq.write = false; eq.func = VK_COMPARE_OP_EQUAL;
    if (pass == RenderPass::Scene) dev->setDepth(eq);
    dev->setTopology(gpu::Topology::TriangleStrip);
    dev->drawInstanced(kPoints*2, (uint32_t)m_drawn/c.count[1]);
    dev->setTopology(gpu::Topology::Triangles);
    if (pass == RenderPass::Scene) dev->setDepth(gpu::DepthState());
    gfx.endProgram();
}

bool StrandHair::readGuides(StrandHairKit& kit, Renderer& gfx, std::vector<HairF4>& out) {
    if (!valid()) return false;
    if (!m_copy) { m_copy = gfx.device()->createBuffer((size_t)m_guides*kHairPoints*16, gpu::BufReadback | gpu::BufStorage); return false; }     // from the next frame on
    gfx.device()->flush(); out.resize((size_t)m_guides*kHairPoints);
    return m_copy->read(out.data(), out.size()*16);
}

} // namespace pm
