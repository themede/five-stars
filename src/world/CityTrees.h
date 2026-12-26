// =============================================================================
//  CityTrees.h - grown trees, hedges, flower beds and reeds in place of the
//  meshes VegetationRender builds in code.
//
//  Vegetation stays the simulation: a Plant is a spot, a height, a radius and a
//  Sway in the wind field. This module only decides which of the plants that
//  tools/city_trees grew stands on that spot, how big and what colour, and draws
//  it. Everything it decides is a hash of the spot, so it is stable and costs no
//  state. Without assets/city/trees load() says why, and the game goes on with
//  Vegetation::draw().
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "TreeKinds.h"

namespace pm {
namespace gpu { class DeviceBuffer; class Texture; class ConstantBuffer; struct Sampler; }

class Renderer;
class Vegetation;
class Water;
struct Plant;

class CityTrees {
public:
    ~CityTrees() { release(); }
    CityTrees() = default;
    CityTrees(const CityTrees&) = delete;
    CityTrees& operator=(const CityTrees&) = delete;

    // `dir` holds trees.pmtm, trees.pmtx and trees_imp.pmtx.
    bool load(Renderer& r, const std::string& dir, std::string& error);
    void release();
    bool ready() const { return m_vb != nullptr; }

    // Before the first draw. A crown does not grow through a wall (posts and
    // fences are left out), and a young tree in a pavement pit wears its stakes
    // and grille.
    void addWall(const Vec3& center, const Vec3& half) {
        if (center.y + half.y > 3.0f && half.x > 0.5f && half.z > 0.5f) m_walls.push_back(Box{ center, half });
    }
    void addPit(const Vec3& at) { m_pits.push_back(at); }
    void setWater(const Water* w) { m_water = w; }
    // A tree's height and radius are its own, in metres. Off, a Plant of the first
    // city is only the lever arm the wind has, and its tree is taller.
    void setTrueSize(bool on) { m_trueSize = on; }
    // Which kind stands on the spot of plant `i`. Before the first draw; where nobody
    // says, a hash of the spot does.
    void setKind(int i, TreeKind k) {
        if (i < 0) return;
        if (m_kinds.size() <= (size_t)i) m_kinds.resize((size_t)i + 1, -1);
        m_kinds[(size_t)i] = (int8_t)k;
    }
    // The time of the year. `green` multiplies the leaves that are green yet, `turned` is
    // how far the crown has gone through its kind's colours and `full` how many of its
    // leaves are still up, all 0..1 (seasonCrown). `tint` is the same autumn in one
    // colour, for trees painted before leaves had numbers.
    void setSeason(int i, const Vec3& green, float turned, float full, const Vec3& tint) {
        if (i < 0) return;
        if (m_seasons.size() <= (size_t)i) m_seasons.resize((size_t)i + 1);
        m_seasons[(size_t)i] = Season{ green, tint, turned, full };
    }

    // The same call in every pass, in place of Vegetation::draw().
    void draw(Renderer& r, const Vegetation& plants, const Vec3& viewPos);
    bool hidden = false;                                 // to measure what they cost: nothing is drawn, no shadow either

    // Leaves that have come down (FallenVert), in the prepass and in the scene. They
    // thin out between the two distances.
    struct Lying { gpu::DeviceBuffer *vb, *ib; uint32_t count; };
    void drawLying(Renderer& r, const std::vector<Lying>& all, float fadeFrom, float fadeTo);

    struct Stats { uint32_t draws = 0, instances = 0; uint64_t triangles = 0; };
    const Stats& stats() const { return m_stats; }       // of the last scene pass

private:
    static constexpr int kLods = 4;                      // three meshes and the impostor
    struct Box { Vec3 center, half; };
    struct Season { Vec3 green = Vec3(1, 1, 1), tint = Vec3(1, 1, 1); float turned = 0.0f, full = 1.0f; };
    struct Mesh {
        std::string name;
        int   impostor = -1;
        float height = 1, radius = 1, impSize = 1;
        struct { uint32_t barkI, barkN, leafI, leafN; } lod[3] = {};
    };
    struct Look {
        int   mesh = -1;
        int   kind = -1;                                 // a TreeKind; -1: no tree
        float sxz = 1, sy = 1, seed = 0, yaw = 0, bendScale = 1;
        Vec3  tint = Vec3(1, 1, 1), leaf = Vec3(1, 1, 1);
        float radius = 1, height = 1;                    // metres, for culling
        float l0 = 16, l1 = 38, l2 = 70, end = 90, band = 3;
        bool  tiny = false;
    };
    struct Instance {                                    // TEXCOORD4..8 of tree.hlsl
        float base[3], sy;
        float sinY, cosY, sxz, height;
        float bendX, bendZ, wind, seed;
        float tint[3], fade;                             // a tree: x its kind + how far it has turned
        float leaf[3], bare;                             // the share of the leaves that is down
    };
    struct Run { uint32_t first = 0, count = 0; };

    bool loadMeshes(Renderer& r, const std::string& path, std::string& error);
    bool loadTextures(Renderer& r, const std::string& path, int first, int count, std::string& error);
    void buildLooks(const Vegetation& plants);
    void addRays(Renderer& r, const Vegetation& plants, const Vec3& viewPos) const;
    Look lookOf(const Vegetation& plants, int i) const;
    void gather(Renderer& r, const Vegetation& plants, const Vec3& viewPos);
    bool bind(Renderer& r, int program, const std::vector<Instance>& who, float phase, float fadeFrom, float fadeTo);
    // The leaf colour of a whole crown, for what cannot look at single leaves.
    static Vec3 inOne(const Look& l, const Season& s, bool numbered);

    std::vector<Mesh> m_meshes;
    std::vector<int>  m_group[12];
    std::vector<Look> m_looks;
    std::vector<Box>  m_walls;
    std::vector<Vec3> m_pits;
    std::vector<Season> m_seasons;                       // by plant; short or empty: summer
    std::vector<int8_t> m_kinds;                         // by plant; short, or -1: not said
    bool m_numbered = false;                             // the pack has a number for every leaf (oak and pear came with it)
    bool m_trueSize = false;
    const Water* m_water = nullptr;

    gpu::DeviceBuffer *m_vb = nullptr, *m_ib = nullptr;
    uint32_t m_cardIndex = 0;                            // the impostor's six indices
    gpu::Texture* m_tex[9] = {};
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::Sampler *m_wrap = nullptr, *m_clamp = nullptr;  // the device's
    int m_bark = -1, m_leaf = -1, m_card = -1;           // the renderer's

    std::vector<std::vector<Instance>> m_lists;          // mesh * kLods, scratch
    std::vector<Instance> m_packed;
    std::vector<Run>      m_runs;
    bool     m_shared = false;                           // the prepass left the scene its list
    uint32_t m_frame = 0, m_lyingFrame = 0;
    Stats    m_stats;
};

} // namespace pm
