// StrandHair.cpp - see StrandHair.h. The structs here are those of hair_cs.hlsl, hair_face.hlsl and hair.hlsl.
#include "StrandHair.h"
#include "../hair/HairKernel.h"
#include <cstring>

namespace pm {
using namespace gpu;
namespace {
constexpr int kGrid = 48;                // cells of the light grid along a side, close up
constexpr uint32_t kFillEvery = 2;       // every n-th hair fills it
constexpr int kShadowHairs = 6000;       // go into a shadow map, that much wider

struct Two { uint32_t lo, hi; Two(uint64_t a = 0) : lo((uint32_t)a), hi((uint32_t)(a >> 32)) {} };
struct HairFrameGPU {
    hairk::HairMove move;
    float grid[4], sun[4], frizz[4], hat[4], wet[4];
    uint32_t draw[4];
    Two pos, was, vel, rest, aim, guide, solid, by, strand, line, cell, light, hats, copy;
};
struct HairPushGPU { uint64_t frame; uint32_t strand0, strands, points, line0, guide0, guides, kind, every; };
struct FacePushGPU { uint64_t mesh, hold, rest, pos; float turn[4], bind[3]; uint32_t stride, guide0, guides; };
struct HoldGPU { uint32_t v[3]; float a, b; };
static_assert(sizeof(HoldGPU) == 20 && sizeof(HairPushGPU) == 40, "hair_face.hlsl, hair_shared.hlsli");
struct CBHairGPU {
    Mat4 clip;
    float at[4], eye[4], nudge[4], colour[4], look[4], form[4];
    uint32_t count[4], first[4];
    Two line, strand;
};
hairk::float4 f4(const Quat& q) { return hairk::float4(q.x, q.y, q.z, q.w); }
hairk::float4 f4(const Vec3& v, float w) { return hairk::float4(v.x, v.y, v.z, w); }
Vec3 power(const Vec3& c, float e) { return Vec3(std::pow(c.x, e), std::pow(c.y, e), std::pow(c.z, e)); }

const HairColour kColours[] = {
    { "chestnut", Vec3(.205f, .104f, .054f), 0 },    { "black", Vec3(.030f, .022f, .018f), 0 },      { "darkbrown", Vec3(.085f, .046f, .026f), 0 },
    { "brown", Vec3(.150f, .080f, .043f), 0 },       { "lightbrown", Vec3(.290f, .170f, .092f), 0 }, { "darkblond", Vec3(.400f, .265f, .150f), 0 },
    { "blond", Vec3(.560f, .400f, .235f), 0 },       { "auburn", Vec3(.230f, .078f, .034f), 0 },     { "red", Vec3(.400f, .135f, .045f), 0 },
    { "salt", Vec3(.080f, .052f, .038f), .45f },     { "grey", Vec3(.200f, .180f, .160f), .85f },
};
} // namespace

const HairColour* hairColours(int& count) { count = (int)(sizeof(kColours)/sizeof(kColours[0])); return kColours; }
const HairColour& hairColour(const std::string& id) { for (const HairColour& c : kColours) if (id == c.id) return c; return kColours[0]; }

bool StrandHairKit::init(Renderer& gfx, std::string& error) {
    m_dev = gfx.device();
    if (!m_dev->vk().addresses()) { error = "hair: this card's shaders cannot read buffers by address"; return false; }
    VkDevice vd = m_dev->vk().device();
    VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(HairPushGPU) };
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pr;
    if (vkCreatePipelineLayout(vd, &pl, nullptr, &m_layout) != VK_SUCCESS) { error = "hair: pipeline layout"; return false; }
    static const char* const entry[Passes] = { "CSMove", "CSPush", "CSGrow", "CSSolid", "CSFill", "CSLight", "CSShade", "CSCopy" };
    // The face pass reads the pose of the face from b2, bound as RayScene binds it: set 2 of three, two of them empty.
    VkDescriptorSetLayoutCreateInfo sl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; vkCreateDescriptorSetLayout(vd, &sl, nullptr, &m_none);
    VkDescriptorSetLayoutBinding pb = {}; pb.binding = 2 - kDrawCBFirst; pb.descriptorCount = 1; pb.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; pb.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    sl.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR; sl.bindingCount = 1; sl.pBindings = &pb; vkCreateDescriptorSetLayout(vd, &sl, nullptr, &m_poseSet);
    const VkDescriptorSetLayout sets[3] = { m_none, m_none, m_poseSet };
    VkPushConstantRange fr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(FacePushGPU) }; VkPipelineLayoutCreateInfo fl = pl; fl.setLayoutCount = 3; fl.pSetLayouts = sets; fl.pPushConstantRanges = &fr;
    if (!m_none || !m_poseSet || vkCreatePipelineLayout(vd, &fl, nullptr, &m_faceLayout) != VK_SUCCESS) { error = "hair: face layout"; shutdown(); return false; }
    for (int n = 0; n <= Passes; ++n) {
        const bool face = n == Passes; const int i = face ? 0 : n; const char* const name = face ? "CSFace" : entry[i];
        std::vector<uint32_t> spv;
        if (!loadShaderStage(gfx.shaderDir() + (face ? L"hair_face.hlsl" : L"hair_cs.hlsl"), name, L"cs_6_5", spv, error)) { shutdown(); return false; }
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = spv.size()*4; mi.pCode = spv.data();
        VkShaderModule mod = VK_NULL_HANDLE;
        if (vkCreateShaderModule(vd, &mi, nullptr, &mod) != VK_SUCCESS) { error = std::string("hair: ") + name; shutdown(); return false; }
        VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
        ci.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = mod; ci.stage.pName = name;
        ci.layout = face ? m_faceLayout : m_layout;
        const VkResult r = vkCreateComputePipelines(vd, VK_NULL_HANDLE, 1, &ci, nullptr, face ? &m_face : &m_pipe[i]);
        vkDestroyShaderModule(vd, mod, nullptr);
        if (r != VK_SUCCESS) { error = std::string("hair: pipeline ") + name; shutdown(); return false; }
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
    if (m_face) vkDestroyPipeline(vd, m_face, nullptr);
    if (m_layout) vkDestroyPipelineLayout(vd, m_layout, nullptr);
    if (m_faceLayout) vkDestroyPipelineLayout(vd, m_faceLayout, nullptr);
    if (m_none) vkDestroyDescriptorSetLayout(vd, m_none, nullptr);
    if (m_poseSet) vkDestroyDescriptorSetLayout(vd, m_poseSet, nullptr);
    m_face = VK_NULL_HANDLE; m_faceLayout = VK_NULL_HANDLE; m_none = m_poseSet = VK_NULL_HANDLE;
    if (m_clock) vkDestroyQueryPool(vd, m_clock, nullptr);
    if (m_cb) m_cb->release();
    m_layout = VK_NULL_HANDLE; m_clock = VK_NULL_HANDLE; m_cb = nullptr; m_dev = nullptr;
}

bool StrandHair::load(Renderer& gfx, const std::vector<const HairAsset*>& pieces, const HairFaceMesh* face, std::string& error) {
    release();
    gpu::Device* dev = gfx.device();
    std::vector<HairF4> rest, aim, guide; std::vector<uint32_t> by; std::vector<HairStrand> strand; std::vector<float> solid; std::vector<HoldGPU> hold;
    size_t lines = 0; Vec3 lo(9, 9, 9), hi(-9, -9, -9);
    m_piece.clear();
    for (const HairAsset* a : pieces) {
        if (!a || !a->guides() || a->strand.empty() || a->rest.size() != (size_t)a->guides()*kHairPoints) { error = "hair: empty piece"; return false; }
        if (a->kind != HairKind::Scalp && !face) { error = "hair: " + a->name + " needs the mesh of the face"; return false; }
        Piece p; p.kind = a->kind; p.guide0 = (int)guide.size(); p.guides = a->guides(); p.strand0 = (int)strand.size(); p.strands = p.drawn = (int)a->strand.size(); p.points = p.drawnPoints = a->points; p.line0 = (int)lines; p.width = a->width;
        lines += (size_t)p.strands*p.points;
        const uint32_t first = (uint32_t)rest.size();
        rest.insert(rest.end(), a->rest.begin(), a->rest.end()); aim.insert(aim.end(), a->aim.begin(), a->aim.end());
        for (int g = 0; g < p.guides; ++g) { HairF4 q; q.x = a->seg[g]; q.y = a->phase[g]; q.z = a->hold[g]; guide.push_back(q); }
        for (size_t i = 0; i < a->rest.size()*2; ++i) by.push_back(i < a->by.size() && a->by[i] != ~0u ? a->by[i] + first : ~0u);
        for (HairStrand s : a->strand) { for (uint16_t& g : s.guide) g = (uint16_t)(g + p.guide0); s.kind = (uint32_t)a->kind; strand.push_back(s); }
        std::vector<HairHold> at(p.guides);
        if (a->kind == HairKind::Scalp) {
            m_curl = a->curl; m_curlLong = a->curlLong;
            m_headBox = a->head; m_trunkBox = a->trunk; m_trunkFirst = (uint32_t)a->head.d.size(); solid = a->head.d; solid.insert(solid.end(), a->trunk.d.begin(), a->trunk.d.end());
            for (const HairF4& q : a->rest) { lo = Vec3(std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z)); hi = Vec3(std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z)); }
        } else {
            std::vector<Vec3> root; for (int g = 0; g < p.guides; ++g) { const HairF4& q = a->rest[(size_t)g*kHairPoints]; root.push_back(Vec3(q.x, q.y, q.z) + face->head); }
            at = faceHold(root, face->p, face->tri);
        }
        for (const HairHold& h : at) hold.push_back({ { h.v[0], h.v[1], h.v[2] }, h.a, h.b });
        m_piece.push_back(p);
    }
    if (m_piece.empty()) { error = "hair: no pieces"; return false; }
    if (guide.size() > 65535) { error = "hair: too many guides"; m_piece.clear(); return false; }
    if (solid.empty()) solid.assign(8, 1.f);                    // brows alone: nothing to run into
    if (lo.x > hi.x) { lo = Vec3(-.1f, 0, -.1f); hi = Vec3(.1f, .2f, .1f); }
    m_mid = (lo + hi)*.5f; m_side = std::max(hi.x - lo.x, std::max(hi.y - lo.y, hi.z - lo.z)) + .06f;
    m_guides = (int)guide.size(); m_mesh = face ? face->mesh : nullptr; m_bind = face ? face->head : Vec3();
    const size_t P = rest.size(); std::vector<HairF4> zero(P);
    m_bytes = 0;
    auto make = [&](size_t bytes, const void* data) { m_bytes += bytes; return dev->createBuffer(bytes, gpu::BufStorage, data); };
    m_pos = make(P*16, rest.data()); m_was = make(P*16, rest.data()); m_vel = make(P*16, zero.data()); m_rest = make(P*16, rest.data()); m_aim = make(P*16, aim.data());
    m_guide = make(guide.size()*16, guide.data()); m_solid = make(solid.size()*4, solid.data()); m_by = make(by.size()*4, by.data()); m_strand = make(strand.size()*sizeof(HairStrand), strand.data());
    m_hold = make(hold.size()*sizeof(HoldGPU), hold.data());
    m_line = make(lines*16, nullptr); m_cell = make((size_t)kGrid*kGrid*kGrid*4, nullptr); m_light = make((size_t)kGrid*kGrid*kGrid*8, nullptr);
    for (gpu::DeviceBuffer* b : { m_pos, m_was, m_vel, m_rest, m_aim, m_guide, m_solid, m_by, m_strand, m_hold, m_line, m_cell, m_light }) if (!b) { error = "hair: no memory on the card"; release(); return false; }
    m_headBox.d.clear(); m_trunkBox.d.clear();
    m_first = true; return true;
}

void StrandHair::release() {
    for (gpu::DeviceBuffer** b : { &m_pos, &m_was, &m_vel, &m_rest, &m_aim, &m_guide, &m_solid, &m_by, &m_strand, &m_hold, &m_line, &m_cell, &m_light, &m_copy }) { if (*b) (*b)->release(); *b = nullptr; }
    m_curl = 0; m_piece.clear(); m_headBox = m_trunkBox = HairSolid(); m_trunkFirst = 0;
}

void StrandHair::run(StrandHairKit& kit, VkCommandBuffer cmd, int pass, const Piece* p, uint32_t groups, uint32_t every) {
    HairPushGPU c = {}; c.frame = m_frame; c.every = every;
    if (p) { c.strand0 = (uint32_t)p->strand0; c.strands = (uint32_t)p->drawn; c.points = (uint32_t)p->drawnPoints; c.line0 = (uint32_t)p->line0; c.guide0 = (uint32_t)p->guide0; c.guides = (uint32_t)p->guides; c.kind = (uint32_t)p->kind; }
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, kit.m_pipe[pass]);
    vkCmdPushConstants(cmd, kit.m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof c, &c);
    vkCmdDispatch(cmd, groups, 1, 1);
}

void StrandHair::update(StrandHairKit& kit, Renderer& gfx, const StrandHairFrame& f) {
    if (!valid() || !kit.valid()) return;
    gpu::Device* dev = gfx.device();
    if (m_first) { m_head = f.head; m_chest = f.chest; m_headRot = f.headRot; m_chestRot = f.chestRot; }
    const float dt = clampf(f.dt, 1/1000.f, 1/10.f);
    // A step of more than a car's speed is a jump, not a motion.
    const bool jump = m_first || f.reset || length(f.head - m_head) > 90.f*dt + .2f;

    // ---- how much of it: by the height of the head on the screen ----
    const float px = headPixels(length(f.eye - f.head - rotate(f.headRot, Vec3(0, .06f, 0))), f.pixel);
    // Inside, everything is as large as in the bind pose: a tall person is seen from nearer by.
    const float inv = 1.f/clampf(f.size, .3f, 3.f); m_size = 1/inv;
    const float want = clampf(px/330.f, .035f, 1.f)*saturate(f.share);
    const int grid = px > 170 ? kGrid : px > 60 ? 32 : 20; const bool push = px > 120 && !jump;
    for (Piece& p : m_piece) {
        p.drawn = std::max(std::min(p.strands, 48), std::min(p.strands, (int)(p.strands*want)));
        // Even steps, so that the shadow maps can take every second point.
        const float k = px > 260 ? 1.f : px > 130 ? .75f : px > 60 ? .5f : .34f; p.drawnPoints = std::min(p.points, std::max(5, 2*(int)((p.points - 1)*k*.5f + .5f) + 1));
        p.wide = look.width*p.width*(float)p.strands/(float)p.drawn;
    }
    const Piece* scalp = nullptr; for (const Piece& p : m_piece) if (p.kind == HairKind::Scalp) scalp = &p;

    HairFrameGPU F = {};
    hairk::HairMove& m = F.move;
    m.headRot0 = f4(m_headRot); m.headRot1 = f4(f.headRot); m.travel = f4(jump ? Vec3(0, 0, 0) : (f.head - m_head)*inv, dt);
    m.trunkRot0 = f4(m_chestRot); m.trunkRot1 = f4(f.chestRot);
    m.trunkPos0 = f4((m_chest - m_head)*inv, 0); m.trunkPos1 = f4((f.chest - f.head)*inv, f.cloth);
    m.air = f4(f.wind*inv, std::fmod(f.clock, 600.f)); m.gravity = hairk::float4(0, -9.81f*inv, 0, f.gust);
    m.bend = hairk::hairBendDefault(); m.loss = hairk::hairLossDefault();
    // Wet hair is heavy: it bends more, the air moves it less, and it stops sooner.
    m_wet = saturate(f.wet);
    m.bend.x *= 1 - .45f*m_wet; m.bend.y *= 1 - .60f*m_wet; m.loss.x *= 1 + 1.5f*m_wet; m.loss.y *= 1 - .65f*m_wet; m.loss.z *= 1 - .65f*m_wet;
    m.count.x = (uint32_t)m_guides; m.count.y = (uint32_t)clampf(std::ceil(dt*120.f - .01f), 1.f, 12.f); m.count.z = jump ? 1u : 0u;
    auto box = [](const HairSolid& g, uint32_t first) { hairk::HairSolidBox b; b.lo = hairk::float4(g.lo.x, g.lo.y, g.lo.z, g.cell); b.size.x = (uint32_t)g.n[0]; b.size.y = (uint32_t)g.n[1]; b.size.z = (uint32_t)g.n[2]; b.size.w = first; return b; };
    m.head = box(m_headBox, 0); m.trunk = box(m_trunkBox, m_trunkFirst);

    const float cell = m_side/grid; const Vec3 lo = rotate(f.headRot, m_mid) - Vec3(1, 1, 1)*(.5f*m_side);
    F.grid[0] = lo.x; F.grid[1] = lo.y; F.grid[2] = lo.z; F.grid[3] = cell;
    const Vec3 sun = normalizeSafe(f.sun, Vec3(0, 1, 0)); F.sun[0] = sun.x; F.sun[1] = sun.y; F.sun[2] = sun.z; F.sun[3] = scalp ? scalp->wide : look.width;
    F.frizz[0] = look.frizz; F.frizz[1] = look.frizzWild; F.frizz[2] = look.lock; F.frizz[3] = .0012f; F.wet[0] = m_wet; F.wet[1] = m_curl; F.wet[2] = m_curlLong;
    F.draw[0] = (uint32_t)grid; F.draw[1] = push ? 1u : 0u;
    F.pos = dev->address(m_pos); F.was = dev->address(m_was); F.vel = dev->address(m_vel); F.rest = dev->address(m_rest); F.aim = dev->address(m_aim); F.guide = dev->address(m_guide); F.solid = dev->address(m_solid); F.by = dev->address(m_by);
    F.strand = dev->address(m_strand); F.line = dev->address(m_line); F.cell = dev->address(m_cell); F.light = dev->address(m_light); F.copy = m_copy ? dev->address(m_copy) : 0;

    VkCommandBuffer cmd = dev->frameCmd();
    if (f.hat && f.hatRows > 1 && f.hatCols > 1) {
        gpu::Device::Transient h; const size_t bytes = (size_t)f.hatRows*f.hatCols*4; if (!dev->transient(bytes, 256, h)) return;
        memcpy(h.ptr, f.hat, bytes); F.hats = h.address; F.draw[2] = (uint32_t)f.hatRows; F.draw[3] = (uint32_t)f.hatCols; F.hat[0] = f.hatMid.x; F.hat[1] = f.hatMid.y; F.hat[2] = f.hatMid.z; F.hat[3] = 1;
    }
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
    const uint32_t cells = (uint32_t)(grid*grid*grid);

    // ---- where the guides are ----
    if (scalp) { run(kit, cmd, StrandHairKit::Move, scalp, (uint32_t)(scalp->guides + 31)/32); }
    gpu::Device::Transient pose; uint32_t poseBytes = 0;
    if (m_mesh && m_mesh->vb && gfx.facePose(f.face, pose, poseBytes)) {
        FacePushGPU q = {}; q.mesh = dev->address(m_mesh->vb); q.hold = dev->address(m_hold); q.rest = dev->address(m_rest); q.pos = dev->address(m_pos);
        q.turn[0] = f.headRot.x; q.turn[1] = f.headRot.y; q.turn[2] = f.headRot.z; q.turn[3] = f.headRot.w; q.bind[0] = m_bind.x; q.bind[1] = m_bind.y; q.bind[2] = m_bind.z; q.stride = m_mesh->stride;
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, kit.m_face);
        VkDescriptorBufferInfo bi = { pose.buf, pose.offset, poseBytes }; VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; ws.dstBinding = 2 - kDrawCBFirst; ws.descriptorCount = 1; ws.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; ws.pBufferInfo = &bi;
        vkCmdPushDescriptorSetKHR(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, kit.m_faceLayout, 2, 1, &ws);
        for (const Piece& p : m_piece) if (p.kind != HairKind::Scalp) {
            q.guide0 = (uint32_t)p.guide0; q.guides = (uint32_t)p.guides; q.hold = dev->address(m_hold) + (uint64_t)p.guide0*sizeof(HoldGPU);
            vkCmdPushConstants(cmd, kit.m_faceLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof q, &q); vkCmdDispatch(cmd, (uint32_t)(p.guides + 31)/32, 1, 1);
        }
    }
    run(kit, cmd, StrandHairKit::Solid, nullptr, (cells + 63)/64);    // independent of the guides
    wait();
    if (push && scalp) { run(kit, cmd, StrandHairKit::Push, scalp, (uint32_t)(scalp->guides + 31)/32); wait(); }
    // ---- the hairs, and the light in them ----
    for (const Piece& p : m_piece) run(kit, cmd, StrandHairKit::Grow, &p, (uint32_t)(p.drawn + 31)/32);
    wait();
    if (scalp) { const uint32_t every = std::min(kFillEvery, (uint32_t)std::max(1, scalp->drawn/8000)); run(kit, cmd, StrandHairKit::Fill, scalp, ((uint32_t)(scalp->drawn/every)*scalp->drawnPoints + 63)/64, every); wait(); }
    run(kit, cmd, StrandHairKit::Light, nullptr, (cells + 63)/64); wait();
    for (const Piece& p : m_piece) run(kit, cmd, StrandHairKit::Shade, &p, (uint32_t)(p.drawn + 63)/64);
    if (m_copy) { wait(); run(kit, cmd, StrandHairKit::Copy, nullptr, (uint32_t)(m_guides*kHairPoints + 63)/64); }
    gpu::memoryBarrier(cmd, comp, wr, comp | vert, rd | wr);
    if (kit.m_clock) { vkCmdWriteTimestamp2(cmd, comp, kit.m_clock, (uint32_t)slot*2 + 1); kit.m_asked[slot] = true; }
    m_head = f.head; m_chest = f.chest; m_headRot = f.headRot; m_chestRot = f.chestRot; m_eye = f.eye; m_first = false;
}

void StrandHair::draw(StrandHairKit& kit, Renderer& gfx) {
    if (!valid() || m_first || !kit.valid() || !gfx.visible(m_head + rotate(m_headRot, m_mid)*m_size, m_side*.75f*m_size)) return;
    const RenderPass pass = gfx.pass(); const bool shadow = pass != RenderPass::Prepass && pass != RenderPass::Scene;
    if (pass == RenderPass::Rays) return;                                 // rays cannot meet a strip that faces the camera
    if (shadow && gfx.passTexel() > .02f) return;                         // a head of a few texels has its shadow from the head itself
    if (!gfx.bindProgram(kit.m_program)) return;
    gpu::Device* dev = gfx.device();
    // "From the head bone" to clip space, multiplied out in double: far from the
    // origin the hairs keep their tenth of a millimetre.
    const Mat4& vp = gfx.passViewProj(); CBHairGPU c = {};
    c.clip = vp; for (int k = 0; k < 4; ++k) c.clip.m[3][k] = (float)((double)m_head.x*vp.m[0][k] + (double)m_head.y*vp.m[1][k] + (double)m_head.z*vp.m[2][k] + (double)vp.m[3][k]);
    for (int r = 0; r < 3; ++r) for (int k = 0; k < 4; ++k) c.clip.m[r][k] *= m_size;
    c.at[0] = m_head.x; c.at[1] = m_head.y; c.at[2] = m_head.z;
    const Vec3 fwd(vp.m[0][3], vp.m[1][3], vp.m[2][3]), up(vp.m[0][1], vp.m[1][1], vp.m[2][1]);
    if (shadow) {
        const Vec3 d = lengthSq(fwd) > 1e-8f ? fwd : Vec3(vp.m[0][2], vp.m[1][2], vp.m[2][2]); const Vec3 e = normalizeSafe(d, Vec3(0, -1, 0))*-1.f;
        c.eye[0] = e.x; c.eye[1] = e.y; c.eye[2] = e.z; c.eye[3] = (gfx.passTexel() > 0 ? gfx.passTexel() : .004f)/m_size; c.nudge[2] = 1;
    } else {
        c.eye[3] = 2.f/std::max(1e-3f, length(up)*(float)dev->height());
    }
    if (!shadow) { const Vec3 e = (m_eye - m_head)*(1/m_size); c.eye[0] = e.x; c.eye[1] = e.y; c.eye[2] = e.z; }
    c.nudge[0] = m_size; c.nudge[3] = (float)(dev->frameNumber() & 1023);
    c.line = dev->address(m_line); c.strand = dev->address(m_strand);
    gpu::DepthState eq; eq.write = false; eq.func = VK_COMPARE_OP_EQUAL;
    if (pass == RenderPass::Scene) dev->setDepth(eq);
    dev->setTopology(gpu::Topology::TriangleStrip);
    for (const Piece& p : m_piece) {
        if (shadow && p.kind != HairKind::Scalp) continue;                // too short to throw one that shows
        // Water fills the gaps of a hair and lets it swallow light; the film on top shines.
        Vec3 colour = power(look.colour, 1 + .45f*m_wet); float tip = .25f, thins = .60f, root = .80f, spread = 1, rough = look.rough*(1 - .35f*m_wet), grey = look.grey;
        if (p.kind == HairKind::Brow)  { colour = power(look.colour, 1.35f); tip = .12f; thins = .35f; root = 1; spread = .7f; grey *= .4f; rough = .40f; }
        if (p.kind == HairKind::Lash)  { colour = lerp(Vec3(.016f, .011f, .009f), look.colour, .10f); tip = .06f; thins = .10f; root = 1; spread = .3f; grey = 0; rough = .45f; }
        if (p.kind == HairKind::Beard) { colour = power(look.colour, 1.05f); colour.x *= 1.12f; colour.y *= .98f; colour.z *= .92f; tip = .20f; thins = .45f; root = 1; grey = saturate(grey*1.2f); rough = .38f; }
        c.at[3] = p.wide;
        c.colour[0] = colour.x; c.colour[1] = colour.y; c.colour[2] = colour.z; c.colour[3] = rough;
        c.look[0] = look.shine*(1 + .6f*m_wet)*(p.kind == HairKind::Scalp ? 1.f : .22f); c.look[1] = look.through*(1 - .5f*m_wet); c.look[2] = grey; c.look[3] = (float)gfx.postfx().sampleCount();
        c.form[0] = tip; c.form[1] = thins; c.form[2] = root; c.form[3] = spread;
        c.count[0] = (uint32_t)p.drawnPoints; c.count[1] = shadow ? (uint32_t)std::max(1, p.drawn/kShadowHairs) : 1u; c.count[2] = shadow && p.drawnPoints > 8 ? 2u : 1u; c.count[3] = (uint32_t)p.strand0; c.first[0] = (uint32_t)p.line0;
        kit.m_cb->update(&c, sizeof c); dev->setCB(9, kit.m_cb);
        dev->drawInstanced((uint32_t)((p.drawnPoints - 1)/c.count[2] + 1)*2, (uint32_t)p.drawn/c.count[1]);
    }
    dev->setTopology(gpu::Topology::Triangles);
    if (pass == RenderPass::Scene) dev->setDepth(gpu::DepthState());
    gfx.endProgram();
}

bool StrandHair::readGuides(StrandHairKit& kit, Renderer& gfx, std::vector<HairF4>& out) {
    (void)kit; if (!valid()) return false;
    if (!m_copy) { m_copy = gfx.device()->createBuffer((size_t)m_guides*kHairPoints*16, gpu::BufReadback | gpu::BufStorage); return false; }     // from the next frame on
    gfx.device()->flush(); out.resize((size_t)m_guides*kHairPoints);
    return m_copy->read(out.data(), out.size()*16);
}

} // namespace pm
