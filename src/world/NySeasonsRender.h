// =============================================================================
//  NySeasonsRender.h - the patches of NySeasons on the card.
//
//  The only file of the seasons that knows there is a graphics card. A patch goes up
//  when NySeasons has made it and comes down when the player has gone; at most two
//  go up in a frame. Drawn by material, like the rest of the district, with the same
//  tiles, so a wooden stall is of the same wood as the benches beside it.
//
//      dressed.create(tiles);                         // the NyTiles nycRender got
//      each frame:  dressed.update(gfx, seasons);     // after seasons.update
//      each pass:   dressed.draw(gfx, depthOnly, eye, lampDim);       // right after nycRender.draw
// =============================================================================
#pragma once
#include <vector>
#include "NewYorkRender.h"
#include "NySeasons.h"

namespace pm {
class CityTrees;

class NySeasonsRender {
public:
    ~NySeasonsRender();
    void create(const NyTiles& tiles) { m_tiles = tiles; }
    // Whoever has the picture of the leaves: without it none lie about.
    void setTrees(CityTrees* trees) { m_trees = trees; }
    // `more`: patches made elsewhere, the snow on the cars.
    void update(Renderer& gfx, const NySeasons& seasons, bool wait = false, const std::vector<const SeasonPatch*>* more = nullptr);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye, float lampDim);
    void release();
    struct Stats {
        int    patches = 0, drawn = 0, draws = 0;
        size_t tris = 0;
    };
    const Stats& stats() const { return m_stats; }

private:
    // One mesh a stuff: the skins, then paint, glass and glow.
    static constexpr int kPaint = (int)NySkin::Count, kGlass = kPaint + 1, kGlow = kPaint + 2, kMeshes = kPaint + 3;
    struct Up {
        uint32_t    id = 0, version = 0;
        GpuMesh     mesh[kMeshes];
        gpu::DeviceBuffer *leafVb = nullptr, *leafIb = nullptr;
        uint32_t    leafCount = 0;
        Vec3        lo, hi;
        float       range = 0.0f, drop = 0.0f;
        SeasonLayer layer = SeasonLayer::Stand;
        size_t      tris = 0;
        bool        kept = false, moves = false;
        Mat4        at = Mat4::identity();
    };
    static void drop(Up& u);
    bool        send(Renderer& gfx, Up& u, const SeasonPatch& p);
    NyTiles            m_tiles;
    CityTrees*         m_trees = nullptr;
    std::vector<Up>    m_up;
    std::vector<const Up*> m_seen;
    Stats              m_stats;
};

} // namespace pm
