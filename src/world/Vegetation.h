// =============================================================================
//  Vegetation.h - plants that live in the wind field.
//
//  Wind already knew how to bend one thing (Sway). Nothing in the world hung
//  on it. A street without moving plants is a street the wind is only felt by
//  the rain: the same gust that arrives at a tree first and a flag ten metres
//  downwind a second later had nowhere to land.
//
//  This is that missing layer. A plant is a height, a stiffness and a Sway
//  driven by the real field at its own spot. Four kinds, and the difference
//  between them is the oscillator, not a mesh:
//
//      Grass    high frequency, soft, a lot of them
//      Reed     the shore: taller, whippy, it will stand in a few centimetres
//               of water and nowhere else
//      Hedge    slower, stiffer, and a leaky obstacle the wind itself reads
//      Sapling  a small tree: low frequency, more mass, the gust hits the
//               crown not the roots
//
//  Placement is derived from the world that already exists. Asphalt and
//  pavement are keep-out. Deep water is keep-out except for reeds. A shed is
//  keep-out. Move a road or a shoreline and the next populate() grows
//  somewhere else; nothing here is authored.
//
//  Units: metres, seconds. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "Wind.h"

namespace pm {

class Water;
class WalkNet;
class Renderer;
class SurfaceTexture;

enum class PlantKind : int { Grass = 0, Reed, Hedge, Sapling, Count };

struct Plant {
    PlantKind kind = PlantKind::Grass;
    Vec3  base;                     // ground, world
    float height = 0.45f;
    float radius = 0.12f;
    float yaw = 0.0f;
    Vec3  color = Vec3(0.28f, 0.42f, 0.18f);
    Sway  sway;
};

struct VegetationSettings {
    float grassStep   = 2.55f;      // metres between candidate cells
    float grassChance = 0.16f;
    float hedgeChance = 0.018f;
    float treeChance  = 0.014f;
    float reedChance  = 0.38f;      // of the cells that are actually wet
    float reedMinDepth = 0.04f;
    float reedMaxDepth = 0.55f;
    float pavementKeep = 1.15f;     // metres off a kerb line
    float updateRange  = 72.0f;     // sway is only stepped this close to the camera
    float drawRange    = 88.0f;
    int   maxPlants    = 520;
};

// What the last scene pass drew. A readout for the panel and the viewer.
struct VegetationStats {
    uint32_t draws = 0;
    uint32_t instances = 0;
    uint64_t triangles = 0;
};

class Vegetation {
public:
    void init(uint32_t seed = 0x51A71u);
    void clear();
    ~Vegetation();
    Vegetation() = default;
    Vegetation(const Vegetation&) = delete;
    Vegetation& operator=(const Vegetation&) = delete;

    void setWater(const Water* w) { m_water = w; }
    void setWalk(const WalkNet* w) { m_walk = w; }

    // Extra boxes that must stay empty: sheds, fences, the player's parked
    // car at populate time. The road and the sea are queried live.
    void addKeepOut(const Vec3& center, const Vec3& half);
    void clearKeepOut() { m_keep.clear(); }

    // Grow a patch. Existing plants are thrown away. Hedges are remembered
    // so installObstacles() can tell the wind about them afterwards.
    void populate(const Vec3& centre, float radius);

    // One plant, exactly here. False if the ground is hard or the sea is too
    // deep for that kind. Tests and a scripted clump both use this.
    int plant(PlantKind k, const Vec3& at, float yaw = 0.0f);

    // Hedges (and a leaky sapling crown) become WindObstacles. Call once
    // after populate(), after the weather has already hung its roofs, or a
    // hedge and a shed fight over the same air.
    void installObstacles(Wind& wind) const;

    void update(float dt, const Wind& wind, const Vec3& viewPos);

    int count() const { return (int)m_plants.size(); }
    int countOf(PlantKind k) const;
    const Plant& at(int i) const { return m_plants[(size_t)i]; }
    Plant& at(int i) { return m_plants[(size_t)i]; }

    // The strongest bend this frame, radians. A readout, not state.
    float maxBend() const { return m_maxBend; }

    // ---- rendering --------------------------------------------------------
    // The meshes and the atlases come from assets/city/trees, grown and painted
    // by tools/city_trees. If they are missing nothing is drawn and lastError()
    // says why; the simulation does not care.
    bool createMeshes(Renderer& r);
    void releaseMeshes();
    bool reloadShaders(Renderer& r);           // tree.hlsl, for the hot reload key
    void setAssetRoot(const std::string& dir) { m_assetRoot = dir; }   // ends in a slash
    const std::string& lastError() const { return m_error; }
    const VegetationStats& stats() const;

    // A young tree in a pavement pit, stakes, grille and all. Only a picture: it
    // is not in count(), the wind does not see it and nothing collides with it.
    int  addStreetTree(const Vec3& at, float yaw);
    void clearStreetTrees() { m_street.clear(); }
    int  streetTrees() const { return (int)m_street.size(); }

    // Kept for the callers; the plants bring their own painted sets now.
    void setLeafSurface(const SurfaceTexture*) {}
    void setBarkSurface(const SurfaceTexture*) {}
    void draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const;
    void debugDraw(Renderer& r) const;

    VegetationSettings settings;

private:
    struct KeepOut { Vec3 center, half; };

    float rnd01();
    float rndRange(float a, float b) { return a + (b - a) * rnd01(); }
    bool  hardGround(float x, float z) const;
    bool  insideKeep(float x, float z) const;
    float groundY(float x, float z) const;
    float stillDepth(float x, float z) const;
    bool  tryAdd(PlantKind k, float x, float z, float yaw);
    void  addHedgeRow(float x, float z);
    void  buildLooks() const;                   // VegetationRender.cpp

    const Water*   m_water = nullptr;
    const WalkNet* m_walk = nullptr;
    std::vector<KeepOut> m_keep;
    std::vector<Plant>   m_plants;
    std::vector<Plant>   m_street;             // pictures only, see addStreetTree
    std::string m_assetRoot;
    std::string m_error;
    uint32_t m_rng = 1u;
    float    m_maxBend = 0.0f;

    // GPU meshes live in VegetationRender.cpp so a headless test never sees D3D.
    struct Draw;
    Draw* m_draw = nullptr;
};

SwayParams plantSway(PlantKind k);
const char* plantName(PlantKind k);

} // namespace pm
