// =============================================================================
//  StrandHair.h - one head of hair as curves: moved, grown and lit by compute
//  shaders (hair_cs.hlsl), drawn as strips (hair.hlsl). docs/anatomy/HAIR.md.
//
//    StrandHairKit kit;  kit.init(gfx, err);           // once: pipelines
//    StrandHair hair;    hair.load(gfx, asset);        // once a head
//    every frame, after setFrameConstants and before the shadow passes:
//        hair.update(kit, gfx, frame);
//    in every shadow pass, in the prepass and in the scene pass:
//        hair.draw(kit, gfx);
//
//  Needs a card whose shaders read buffers by address (every Vulkan 1.3 card
//  with 64 bit integers); init() says so when it does not.
// =============================================================================
#pragma once
#include "../hair/HairAsset.h"
#include "Renderer.h"

namespace pm {

struct StrandHairLook {
    Vec3  colour = Vec3(.205f, .104f, .054f);   // what a hair lets through, linear: chestnut
    float rough = .30f;
    float shine = 2.2f, through = 2.6f;
    float grey = 0.0f;                          // share of hairs without pigment
    float width = .00015f;                      // metres at the root, with all hairs drawn
    float frizz = .0022f, frizzWild = .0085f;   // how far a tame and an unruly hair swing off, at the tip
    float lock = .90f;                          // how far a lock closes towards its ends
};

struct StrandHairFrame {
    Vec3 head, chest;                 // the two bones in the world
    Quat headRot, chestRot;           // how far they are turned from the bind pose
    Vec3 wind; float gust = 0;        // m/s, 0..1
    Vec3 sun = Vec3(0, 1, 0);         // towards it
    Vec3 eye;                         // the camera of this frame
    float dt = 1/60.f, clock = 0;
    float share = 1;                  // of the hairs that are drawn; the rest get wider for it
    bool reset = false;               // a jump: nothing is flung about
};

class StrandHairKit {
public:
    bool init(Renderer& gfx, std::string& error);
    void shutdown();
    bool valid() const { return m_layout != VK_NULL_HANDLE; }
private:
    friend class StrandHair;
    enum { Move, Grow, Solid, Fill, Light, Shade, Copy, Passes };
    gpu::Device* m_dev = nullptr;
    VkPipelineLayout m_layout = VK_NULL_HANDLE;
    VkPipeline m_pipe[Passes] = {};
    VkQueryPool m_clock = VK_NULL_HANDLE;
    bool m_asked[2] = {};
    int m_program = -1;
    gpu::ConstantBuffer* m_cb = nullptr;
};

class StrandHair {
public:
    ~StrandHair() { release(); }
    bool load(Renderer& gfx, const HairAsset& a, std::string& error);
    void release();
    bool valid() const { return m_pos != nullptr; }
    void update(StrandHairKit& kit, Renderer& gfx, const StrandHairFrame& f);
    void draw(StrandHairKit& kit, Renderer& gfx);
    // The guides as the card has them, relative to the head bone. Waits: for the check.
    bool readGuides(StrandHairKit& kit, Renderer& gfx, std::vector<HairF4>& out);
    // Milliseconds of the seven compute passes together, two frames ago; 0 = not known.
    float computeMs() const { return m_ms; }
    uint64_t bytes() const { return m_bytes; }
    int drawn() const { return m_drawn; }

    StrandHairLook look;

private:
    void run(StrandHairKit& kit, VkCommandBuffer cmd, int pass, uint32_t groups);
    gpu::DeviceBuffer *m_pos = nullptr, *m_vel = nullptr, *m_rest = nullptr, *m_aim = nullptr, *m_guide = nullptr, *m_solid = nullptr,
                      *m_strand = nullptr, *m_line = nullptr, *m_cell = nullptr, *m_light = nullptr, *m_copy = nullptr;
    int m_guides = 0, m_hairs = 0, m_drawn = 0;
    HairSolid m_headBox, m_trunkBox;            // the numbers only
    uint32_t m_trunkFirst = 0;
    Vec3 m_head, m_chest, m_eye; Quat m_headRot, m_chestRot;
    bool m_first = true;
    uint64_t m_frame = 0, m_bytes = 0;
    float m_ms = 0;
};

} // namespace pm
