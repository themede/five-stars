// =============================================================================
//  Vegetation.h - plants that live in the wind field.
//
//  Wind already knew how to bend one thing (Sway). Nothing in the world hung
//  on it. A street without moving plants is a street the wind is only felt by
//  the rain: the same gust that arrives at a tree first and a flag ten metres
//  downwind a second later had nowhere to land.
//
//  Each plant has a height, a stiffness and a Sway driven by the local field.
//
//      Grass    high frequency, soft, a lot of them
//      Reed     the shore: taller, whippy, it will stand in a few centimetres
//               of water and nowhere else
//      Hedge    slower, stiffer, and a leaky obstacle the wind itself reads
//      Sapling  young or mature tree with species-specific wind response
//
//  Procedural placement avoids roads, pavements and deep water. Authored
//  street pits can occupy a pavement while still respecting the roadway.
//
//  Units: metres, seconds. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "Wind.h"
#include "TreeSpecies.h"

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
    TreeSpecies species = TreeSpecies::Auto;
    int treeShape = 0;
    float flutter = 0;             // filtered local airflow at the crown, 0..1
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

    // Apply the district mask to every generated stem, including each hedge
    // segment. Filtering after sampling keeps the seed stable across edits.
    template<class CanGrow>
    void populate(const Vec3& centre, float radius, CanGrow canGrow) {
        populate(centre, radius);
        m_plants.erase(std::remove_if(m_plants.begin(), m_plants.end(),
            [&](const Plant& p) { return !canGrow(p.base); }), m_plants.end());
    }

    // A planted bed provides its own soil inside an otherwise solid prop.
    // Return -1 on unsuitable ground or when the plant budget is exhausted.
    int plant(PlantKind k, const Vec3& at, float yaw = 0.0f, bool plantedBed = false,
              TreeSpecies species = TreeSpecies::Auto);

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
    bool createMeshes(Renderer& r);
    void releaseMeshes();
    void setLeafSurface(const SurfaceTexture* blade) { m_bladeSurf = blade; }
    void setBarkSurface(const SurfaceTexture* s) { m_barkSurf = s; }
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
    bool  tryAdd(PlantKind k, float x, float z, float yaw, bool plantedBed = false,
                 TreeSpecies species = TreeSpecies::Auto);
    void  addHedgeRow(float x, float z);

    const Water*   m_water = nullptr;
    const WalkNet* m_walk = nullptr;
    std::vector<KeepOut> m_keep;
    std::vector<Plant>   m_plants;
    uint32_t m_rng = 1u;
    float    m_maxBend = 0.0f;
    const SurfaceTexture* m_bladeSurf = nullptr;
    const SurfaceTexture* m_barkSurf = nullptr;

    // GPU meshes live in VegetationRender.cpp so a headless test never sees D3D.
    struct Draw;
    Draw* m_draw = nullptr;
};

SwayParams plantSway(PlantKind k);
const char* plantName(PlantKind k);

} // namespace pm
