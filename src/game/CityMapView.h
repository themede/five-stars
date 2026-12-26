// =============================================================================
//  CityMapView.h - the big map as a model of the city.
//
//  The far half of every block is on the card already (NewYorkRender.h), so the
//  map is the same houses, decks and bridges in plain colours under a sun of its
//  own, seen by CityMap's camera. What a map needs besides - water, land, roads by
//  what they are, trees - is laid here once.
//
//  It is drawn from the overlay hook, under CityMap::draw(): the scene is not
//  drawn at all while the map is open.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/Renderer.h"
#include "../world/NewYork.h"
#include "CityMap.h"

namespace pm {

class NewYorkRender;

class CityMapView {
public:
    ~CityMapView() { release(); }
    bool create(Renderer& gfx, const NewYorkRender& city, const NewYork& plan, const RoadNet& net,
                const std::vector<NyTree>& moreTrees);
    void release();
    bool ready() const { return m_city != nullptr; }
    // Into the back buffer, which is bound when the overlay hook runs.
    void render(const CityMap& map, int width, int height);

    struct Stats { int chunks = 0; size_t tris = 0, shadowTris = 0; };
    const Stats& stats() const { return m_stats; }
    const std::string& lastError() const { return m_err; }

private:
    bool targets(int width, int height);
    void casters(const Mat4& viewProj, const Vec3& eye, bool shadow);
    void tint(const NewYork& plan);

    Renderer* m_gfx = nullptr;
    const NewYorkRender* m_city = nullptr;
    GpuMesh m_sea, m_land, m_lawns, m_trees, m_roads[4];
    gpu::Texture *m_color = nullptr, *m_depth = nullptr, *m_shadow = nullptr, *m_reveal = nullptr;
    gpu::ConstantBuffer *m_cbView = nullptr, *m_cbThing = nullptr;
    gpu::Sampler* m_compare = nullptr;
    // What the houses of a chunk are painted: one entry for a district and a kind of house.
    struct Tint { float wall[3], roof[3]; };
    std::vector<Tint> m_tints;
    std::vector<int> m_wears;            // chunk -> tint
    GpuProgram m_solid, m_glass, m_caster, m_compose, m_ribbon, m_open;
    Stats m_stats;
    std::string m_err;
};

} // namespace pm
