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
#include "NyDetail.h"
#include "SignLights.h"

namespace pm {

struct NyTiles {
    const SurfaceTexture* skin[(int)NySkin::Count] = {};
    CityTiles city;
};
// How each skin takes the light; its tile has the last word on roughness.
Material nyMaterial(NySkin s);

// The six planes of a view, for boxes.
struct Frustum {
    float p[6][4];
    explicit Frustum(const Mat4& viewProj);
    bool sees(const Vec3& lo, const Vec3& hi) const;
};

// The ground under everything: the land, a hand below the pavements laid on it and
// without the holes cut in it, and the bed of the river.
void bakeNyGround(const std::vector<NyRect>& cuts, SimpleMeshData& sheet);

class NewYorkRender {
public:
    ~NewYorkRender();
    // `detail.parts` is moved out of; the rest of it is somebody else's.
    bool create(Renderer& gfx, const NewYork& city, const RoadNet& net, const NyTiles& tiles, NyDetail& detail);
    // Something that moves. Returns its number; -1 when it will not go up.
    int  addModel(Renderer& gfx, NyPart&& part);
    // Where it is this frame, once per copy.
    void place(int model, const std::vector<Mat4>& at, bool plan = false);      // plan: a thing of the flat plan, to be lifted
    // Once a frame: what to load, what to let go. `wait` finishes everything in
    // range before it returns - for the first frame and for pictures.
    void update(Renderer& gfx, const Vec3& eye, bool wait = false);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye, float lampDim);
    // A thing that stood at `foot` (StreetKinds.h) has left its place, or is back in it.
    void hide(const Vec3& foot, bool on);
    // What of it was baked into the district's own parts, moved by `moved` (world to world).
    void drawOwned(Renderer& gfx, const Vec3& foot, const Mat4& moved, bool depthOnly) const;
    void addShopLight(Renderer& gfx, const Vec3& eye, float lampDim) const;
    // The signs and shop windows round the eye, as lamps: `most` of them. Returns how many.
    int  addSignLights(Renderer& gfx, const Vec3& eye, const Vec3& ahead, float lampDim, int most) const;
    const SignLights& signLights() const { return m_signs; }
    void release();

    float dirt = 1.0f;                     // how much of the dirt is shown: 0 a city just washed
    bool  plainTiles = false;              // -tilecost: each kind in the tile of its stand-in (nyBase)

    struct Stats { int chunks = 0, drawn = 0, nearBlocks = 0, draws = 0, asBases = 0; size_t farTris = 0, nearTris = 0;
                   int passDraws = 0; double cpuMs = 0; };      // of all the passes of the frame before: draws of chunks, and what draw() took
    const Stats& stats() const { return m_stats; }
    struct Chunk;
    // The far halves, for the map: the same meshes under other colours.
    const std::vector<Chunk>& chunks() const { return m_chunks; }

    // One mesh per material, over one piece of ground.
    struct Chunk : NyPart {
        Vec3 lo = Vec3(1e9f, 1e9f, 1e9f), hi = Vec3(-1e9f, -1e9f, -1e9f);
        SimpleMeshData dirt;                   // NyGrime.h
        GpuMesh mesh[(int)NySkin::Count], panes, lines, lenses, grime;
        std::vector<uint8_t> worn;             // which of them there are: a handful out of a hundred
        GpuMesh whole;                         // all of `mesh` in one draw, for the depth and the shadows; it holds their buffers
        uint32_t standing = 0;                 // its indices before the pavements and lawns, which cast nothing
        void bound();
        GpuMesh& meshOf(int sheet) { return sheet == kPaint ? lines : sheet == kGlow ? lenses : mesh[sheet]; }
    };

    // One block as meshes. Touches no graphics card, so a test can look at what it makes.
    static void bakeFar(const NyBlock& b, const std::vector<NyRect>& cuts, const RoadNet& net, int id, Chunk& out);

private:
    struct Near {
        int block = -1;
        CityBatches data;
        CityRender render;
        std::atomic<int> state{ 0 };      // 0 queued, 1 baked, 2 on the card
        size_t tris = 0;
    };
    static void bakeNear(const NyBlock& b, int id, CityBatches& out);
    void worker();
    bool uploadChunk(Renderer& gfx, Chunk& c);

    const NewYork* m_city = nullptr;
    NyTiles m_tiles;
    struct Moving { Chunk mesh; std::vector<Mat4> at; };
    std::vector<Moving> m_moving;
    std::vector<Chunk> m_chunks;           // blocks first, in their own order
    std::vector<const NyBlock*> m_blocks;          // both boroughs'
    std::vector<std::shared_ptr<Near>> m_near;
    std::vector<std::shared_ptr<Near>> m_queue;
    std::mutex m_lock;
    std::condition_variable m_wake;
    std::vector<std::thread> m_threads;
    bool m_quit = false;
    std::vector<Vec3> m_hidden;
    Stats m_stats;
    int m_passDraws = 0;
    double m_cpuMs = 0;
    SignLights m_signs;
};

// HighwayRender.cpp: decks, girders, columns, parapets and paint, in pieces.
void bakeHighways(const Decks& decks, const RoadNet& net, std::vector<NewYorkRender::Chunk>& out);
void bakeBridge(const NewYork& city, std::vector<NewYorkRender::Chunk>& out);


} // namespace pm
