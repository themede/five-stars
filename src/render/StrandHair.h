// =============================================================================
//  StrandHair.h - the hair of one head as curves: hairstyle, brows, lashes and
//  beard. Moved, grown and lit by compute shaders (hair_cs.hlsl, hair_face.hlsl),
//  drawn as strips (hair.hlsl). docs/anatomy/HAIR.md.
//
//    StrandHairKit kit;  kit.init(gfx, err);           // once: pipelines
//    StrandHair hair;    hair.load(gfx, pieces, &face, err);   // once a head
//    every frame, after setFrameConstants and before the shadow passes:
//        hair.update(kit, gfx, frame);
//    in every shadow pass, in the prepass and in the scene pass:
//        hair.draw(kit, gfx);
//
//  How many hairs are drawn, of how many points, and how fine the light grid is
//  follows from how large the head is on the screen; shown() says when it is too
//  small for hairs at all and cards should take over (hair/HairCards.h).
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
    float shine = 1.6f, through = 2.4f;
    float grey = 0.0f;                          // share of hairs without pigment
    float width = .00015f;                      // metres at the root, with all hairs drawn
    float frizz = .0016f, frizzWild = .0080f;   // how far a tame and an unruly hair swing off, at the tip
    float lock = .92f;                          // how far a lock closes towards its ends
};
// Natural colours, as `-haircolour` and the character screen name them.
struct HairColour { const char* id; Vec3 colour; float grey; };
const HairColour* hairColours(int& count);
const HairColour& hairColour(const std::string& id);        // the first one when there is no such

// The mesh the hair of the face stands on, as the bind pose has it.
struct HairFaceMesh {
    const GpuMesh* mesh = nullptr;              // of SkinVertex
    std::vector<Vec3> p;                        // its vertices
    std::vector<uint32_t> tri;                  // the triangles that are skin
    Vec3 head;                                  // the head bone
};

struct StrandHairFrame {
    Vec3 head, chest;                 // the two bones in the world
    Quat headRot, chestRot;           // how far they are turned from the bind pose
    Vec3 wind; float gust = 0;        // m/s, 0..1
    Vec3 sun = Vec3(0, 1, 0);         // towards it
    Vec3 eye;                         // the camera of this frame
    float pixel = .00077f;            // size of a pixel one metre away
    float dt = 1/60.f, clock = 0;
    float share = 1;                  // of the hairs the distance asks for
    float wet = 0;                    // 0 dry .. 1 dripping
    float size = 1;                   // of this person against the bind pose
    float cloth = 0;                  // metres of clothes on the shoulders
    const FacePose* face = nullptr;
    const float* hat = nullptr;       // hatRows x hatCols distances from hatMid, 0 = open; Wardrobe::hatField()
    int hatRows = 0, hatCols = 0; Vec3 hatMid;      // hatMid relative to the head bone, bind pose
    bool reset = false;               // a jump: nothing is flung about
};

class StrandHairKit {
public:
    bool init(Renderer& gfx, std::string& error);
    void shutdown();
    bool valid() const { return m_layout != VK_NULL_HANDLE; }
private:
    friend class StrandHair;
    enum { Move, Push, Grow, Solid, Fill, Light, Shade, Copy, Passes };
    gpu::Device* m_dev = nullptr;
    VkPipelineLayout m_layout = VK_NULL_HANDLE, m_faceLayout = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_none = VK_NULL_HANDLE, m_poseSet = VK_NULL_HANDLE;
    VkPipeline m_pipe[Passes] = {}, m_face = VK_NULL_HANDLE;
    VkQueryPool m_clock = VK_NULL_HANDLE;
    bool m_asked[2] = {};
    int m_program = -1;
    gpu::ConstantBuffer* m_cb = nullptr;
};

class StrandHair {
public:
    ~StrandHair() { release(); }
    // `pieces`: at most one of each kind. `face` is needed for brows, lashes and beard.
    bool load(Renderer& gfx, const std::vector<const HairAsset*>& pieces, const HairFaceMesh* face, std::string& error);
    void release();
    bool valid() const { return m_pos != nullptr; }
    void update(StrandHairKit& kit, Renderer& gfx, const StrandHairFrame& f);
    void draw(StrandHairKit& kit, Renderer& gfx);
    // False when the head is so far off that hairs are a waste.
    static bool shown(float distance, float pixel) { return headPixels(distance, pixel) > 11.f; }
    static float headPixels(float distance, float pixel) { return .25f/std::max(1e-4f, distance*pixel); }
    // The guides as the card has them, relative to the head bone. Waits: for the check.
    bool readGuides(StrandHairKit& kit, Renderer& gfx, std::vector<HairF4>& out);
    // Milliseconds of the compute passes together, two frames ago; 0 = not known.
    float computeMs() const { return m_ms; }
    uint64_t bytes() const { return m_bytes; }
    int drawn() const { int n = 0; for (const Piece& p : m_piece) n += p.drawn; return n; }

    StrandHairLook look;

private:
    struct Piece { HairKind kind = HairKind::Scalp; int guide0 = 0, guides = 0, strand0 = 0, strands = 0, points = 24, line0 = 0; float width = 1; int drawn = 0, drawnPoints = 24; float wide = 0; };
    void run(StrandHairKit& kit, VkCommandBuffer cmd, int pass, const Piece* p, uint32_t groups, uint32_t every = 1);
    gpu::DeviceBuffer *m_pos = nullptr, *m_was = nullptr, *m_vel = nullptr, *m_rest = nullptr, *m_aim = nullptr, *m_guide = nullptr, *m_solid = nullptr, *m_by = nullptr,
                      *m_strand = nullptr, *m_line = nullptr, *m_cell = nullptr, *m_light = nullptr, *m_hold = nullptr, *m_copy = nullptr;
    std::vector<Piece> m_piece;
    const GpuMesh* m_mesh = nullptr; Vec3 m_bind;
    int m_guides = 0;
    HairSolid m_headBox, m_trunkBox;            // the numbers only
    uint32_t m_trunkFirst = 0;
    Vec3 m_mid; float m_side = .48f;            // of the light grid, round the drawn style
    float m_size = 1; Vec3 m_head, m_chest, m_eye; Quat m_headRot, m_chestRot;
    bool m_first = true;
    float m_wet = 0, m_curl = 0, m_curlLong = .03f;
    uint64_t m_frame = 0, m_bytes = 0;
    float m_ms = 0;
};

} // namespace pm
