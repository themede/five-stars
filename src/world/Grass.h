// =============================================================================
//  Grass.h - everything that grows on the ground and everything lying on it.
//
//  Two systems over the masks CityTerrain painted:
//
//    * BLADES. Nothing is stored: the world is cut into two metre tiles, a tile
//      is one instance, and the vertex shader makes the blades out of the vertex
//      number - where, how tall, which way, what colour - from the same masks
//      and the same tint the ground under them is drawn with. Further away a
//      tile simply draws fewer of them, always the first so many of the same
//      sequence, each wider, and the last ones sink into the ground as they go:
//      there is no ring to see, because nothing is ever swapped for anything.
//
//    * SCATTER. Real little meshes with instance lists: clover, dandelions,
//      plantain, tufts left to grow, dry stalks, fallen leaves of four trees,
//      twigs, pebbles, and what people drop along the edge of a lawn.
//
//  Both hang on the Wind field, sampled into a small texture that travels with
//  the camera, so a gust crosses the lawn as a wave. Feet bend what they stand in
//  and what they have stood on stays down for a while.
//
//  Units: metres, seconds. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

class CityTerrain;
class Renderer;
class Wind;

// Something standing in the grass: a foot, a wheel, a crate.
struct GrassPusher {
    Vec3  pos;                      // on the ground
    float radius = 0.20f;
};

struct GrassSettings {
    bool  blades        = true;
    bool  scatter       = true;
    float density       = 1.0f;     // blades, 1 = 4000 to the square metre at your feet
    float drawDistance  = 64.0f;    // metres, at a 60 degree lens
    float fullDistance  = 3.4f;     // everything is drawn up to here
    float falloff       = 1.45f;    // and thins out as (full / d) ^ this
    float recover       = 7.0f;     // seconds for trodden grass to stand up again
    float bladePrepass  = 7.0f;     // blades nearer than this also write the prepass
    float scatterScale  = 1.0f;     // of every scatter draw distance
};

// Another stretch of ground the same grass grows on, with masks of its own (NyLawnField).
class GrassGround {
public:
    struct Tile { float x, y, z; };          // the low corner of a tile of GrassField's size, and its height
    virtual ~GrassGround() = default;
    virtual void bind(Renderer& r) const = 0;             // what terrain.hlsl reads, in a pass
    virtual void tiles(const Vec3& eye, float reach, std::vector<Tile>& out) const = 0;
};

class GrassField {
public:
    static const int kMaxPushers = 16;
    static const int kSpecies = 20;

    GrassField() = default;
    ~GrassField();
    GrassField(const GrassField&) = delete;
    GrassField& operator=(const GrassField&) = delete;

    // Before create(): a hewn stone set in the ground, its top at `top`, its length
    // along x turned by yaw. And what colour a leaf lying at a place is (sRGB), for
    // a `roll` of its own, 0..1; without it they are all last year's brown.
    void addStone(const Vec3& top, float yaw, float scale, const Vec3& tint, float tilt, uint32_t seed);
    std::function<Vec3(float x, float z, float roll)> leafColour;
    // Any time: how many of the fallen leaves are there, 0..1.
    void setLeaves(float share) { m_leaves = share; }

    // After CityTerrain::createGpu. The terrain has to outlive this.
    bool create(Renderer& r, const CityTerrain& terrain, std::string& error);
    void release();
    bool ready() const { return m_gpu != nullptr; }
    // Blades on this as well as on the terrain; it has to outlive them. None: nullptr.
    void setMore(const GrassGround* g) { m_more = g; }

    // Every frame, before the passes. Feet first.
    void setPushers(const GrassPusher* p, int count);
    void update(Renderer& r, float dt, const Wind& wind, const Vec3& camPos, const Vec3& camFwd,
                float fovY, float aspect);

    // In any pass; after the terrain in the camera ones. Of the shadow passes
    // only the two nearest cascades see anything smaller than a tree.
    void draw(Renderer& r);
    // The ground's masks, the wind and the trodden places, for another module that
    // includes grass.hlsl (HedgeField). In a pass, after update().
    void bindShared(Renderer& r);

    int   tileCount() const    { return (int)m_tiles.size(); }
    int   scatterCount() const { return (int)m_inst.size(); }
    int   lastBlades() const   { return m_lastBlades; }
    int   lastScatter() const  { return m_lastScatter; }
    float buildSeconds() const { return m_buildSec; }

    GrassSettings settings;

private:
    struct Gpu;
    struct Tile { float x, z, cover; };
    struct Instance { Vec3 pos; float yaw; float scale; uint32_t tint; float tiltX, tiltZ; };
    struct Range { uint32_t first, count; };

    void buildTiles();
    void buildScatter();
    void updateWind(const Wind& wind, const Vec3& camPos);
    void updateTrample(float dt, const Vec3& camPos);
    void cull(const Vec3& camPos, const Vec3& camFwd, float fovY, float aspect);
    void upload(Renderer& r);
    void drawScatter(Renderer& r, bool shadowsOnly);

    const CityTerrain* m_terrain = nullptr;
    const GrassGround* m_more = nullptr;
    std::vector<Tile>  m_tiles;             // row by row, so a window of them is cheap to walk
    std::vector<int>   m_tileAt;            // grid -> index, -1 where nothing grows
    int   m_tileN = 0;
    float m_tileSize = 2.0f;

    std::vector<Instance> m_stones;         // as added
    float m_leaves = 1.0f;
    std::vector<Instance> m_inst;           // sorted by chunk, then species
    std::vector<Range>    m_ranges;         // chunk * kSpecies + species
    int   m_chunkN = 0;
    float m_chunkSize = 8.0f;

    GrassPusher m_push[kMaxPushers];
    int   m_pushCount = 0;

    // wind: a torus of cells round the camera, a few rows refreshed every frame
    static const int kWindN = 32;
    std::vector<float> m_wind;
    int   m_windRow = 0;
    bool  m_windPrimed = false;

    // trodden grass: another torus, finer
    static const int kTrampleN = 160;
    std::vector<float>   m_trample;
    std::vector<int>     m_trampleOwner;
    std::vector<uint8_t> m_trampleBytes;

    // what this frame draws
    static const int kClasses = 12;
    struct Draw { int segs; int blades; uint32_t first, count; bool nearby, more; };
    std::vector<float> m_tileInst;          // x, z, segments, dmin per visible tile
    std::vector<Draw>  m_draws;
    std::vector<Instance> m_visible;
    Range m_species[kSpecies] = {};
    Vec3  m_cam;
    float m_time = 0.0f, m_zoom = 1.0f, m_pixel = 0.0008f;
    int   m_lastBlades = 0, m_lastScatter = 0;
    float m_buildSec = 0.0f;
    int   m_progBlade = -1, m_progScatter = -1;

    Gpu* m_gpu = nullptr;
};

} // namespace pm
