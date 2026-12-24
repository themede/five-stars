// =============================================================================
//  NewYorkRender.h - what the large district looks like, and what of it is loaded.
//
//  Every block has two halves. The far half - walls, roofs, window panes, water
//  towers, pavement - is on the card from the start and is all a block is beyond a
//  couple of hundred metres. The near half is the relief: sills, stoops, fire
//  escapes, shop fronts, hydrants. A worker thread builds it as the player comes
//  close and one block a frame goes up to the card.
//
//  Panes are in the far half only, so walking up to a building adds to it and
//  never swaps it.
// =============================================================================
#pragma once
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "CityRender.h"
#include "NewYork.h"

namespace pm {

struct NyTiles {
    const SurfaceTexture* skin[(int)NySkin::Count] = {};
    CityTiles city;
};

// The six planes of a view, for boxes.
struct Frustum {
    float p[6][4];
    explicit Frustum(const Mat4& viewProj);
    bool sees(const Vec3& lo, const Vec3& hi) const;
};

class NewYorkRender {
public:
    ~NewYorkRender();
    bool create(Renderer& gfx, const NewYork& city, const RoadNet& net, const NyTiles& tiles);
    // Once a frame: what to load, what to let go. `wait` finishes everything in
    // range before it returns - for the first frame and for pictures.
    void update(Renderer& gfx, const Vec3& eye, bool wait = false);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye, float lampDim);
    void addShopLight(Renderer& gfx, const Vec3& eye, float lampDim) const;
    void release();

    struct Stats { int chunks = 0, drawn = 0, nearBlocks = 0, draws = 0; size_t farTris = 0, nearTris = 0; };
    const Stats& stats() const { return m_stats; }

    // One mesh per material, over one piece of ground.
    struct Chunk {
        Vec3 lo = Vec3(1e9f, 1e9f, 1e9f), hi = Vec3(-1e9f, -1e9f, -1e9f);
        SimpleMeshData data[(int)NySkin::Count], glass, paint, glow;
        GpuMesh mesh[(int)NySkin::Count], panes, lines, lenses;
        void bound();
        size_t tris() const;
    };

private:
    struct Near {
        int block = -1;
        CityBatches data;
        CityRender render;
        std::atomic<int> state{ 0 };      // 0 queued, 1 baked, 2 on the card
        size_t tris = 0;
    };
    static void bakeFar(const NyBlock& b, int id, Chunk& out);
    static void bakeNear(const NyBlock& b, int id, CityBatches& out);
    void worker();
    bool uploadChunk(Renderer& gfx, Chunk& c);

    const NewYork* m_city = nullptr;
    NyTiles m_tiles;
    std::vector<Chunk> m_chunks;           // blocks first, in their own order
    std::vector<std::shared_ptr<Near>> m_near;
    std::vector<std::shared_ptr<Near>> m_queue;
    std::mutex m_lock;
    std::condition_variable m_wake;
    std::vector<std::thread> m_threads;
    bool m_quit = false;
    Stats m_stats;
};

// HighwayRender.cpp: decks, girders, columns, parapets and paint, in pieces.
void bakeHighways(const Decks& decks, const RoadNet& net, std::vector<NewYorkRender::Chunk>& out);
void bakeBridge(const NewYork& city, std::vector<NewYorkRender::Chunk>& out);

// Shared by the two files.
namespace nymesh {
void quad(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
void box(SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col, const Vec3* roof = nullptr);
void beam(SimpleMeshData& m, const Vec3& a, const Vec3& b, float half, const Vec3& col);
void drum(SimpleMeshData& m, const Vec3& c, float radius, float halfHigh, float cone, const Vec3& col, int sides = 14);
}

} // namespace pm
