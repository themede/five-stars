// =============================================================================
//  NyGreen.h - the living ground of a New York park.
//
//  Takes a NyGreenPlan and lays over it the ground the old city has had all along
//  (CityTerrain, GrassField), with hedges that have leaves on them (HedgeField):
//  soil and grass that creep over the edges of the paths, blades that move with
//  the wind, trodden short cuts, bare earth and fallen leaves under the trees.
//
//  Without assets/city/ground it is not ready() and the flat lawn stays.
// =============================================================================
#pragma once
#include <string>
#include "Grass.h"
#include "Hedge.h"
#include "NyGreenPlan.h"
#include "Terrain.h"

namespace pm {

class Renderer;
class Wind;

class NyGreen {
public:
    // `city` for what stands on the lawn, `elsewhere` for the hedges of the rest of the
    // town: they want nothing but the noise and the wind that are here already. `dir`
    // is assets/city/ground.
    bool create(Renderer& r, const NewYork& city, const NyGreenPlan& plan, const std::vector<NyGreenPlan::Hedge>& elsewhere, const std::string& dir, bool plants, std::string& error);
    // Its ground alone, told to `to` and not yet baked: no graphics card needed.
    static void lay(const NewYork& city, const NyGreenPlan& plan, CityTerrain& to);
    void release();
    bool ready() const { return m_terrain.ready(); }
    const NyRect& lawn() const { return m_lawn; }

    // The day of the year, as NySeasons counts them.
    void setDay(int day);
    // True when something of it can be seen from here: only then is the rest of a
    // frame's work worth doing.
    bool within(const Vec3& eye) const;
    void setPushers(const GrassPusher* p, int count) { m_grass.setPushers(p, count); }
    void update(Renderer& r, float dt, const Wind& wind, const Vec3& eye, const Vec3& fwd, float fovY, float aspect);
    // In any pass. The ground itself only when `withGround`: it casts nothing.
    void draw(Renderer& r, bool withGround);

    GrassField&        grass()         { return m_grass; }
    const CityTerrain& terrain() const { return m_terrain; }
    std::string        report() const;
    enum Part { Ground = 1, Grass = 2, Hedges = 4, All = 7 };
    void               show(int parts) { m_shown = parts; }  // to measure what each costs

private:
    CityTerrain m_terrain;
    GrassField  m_grass;
    HedgeField  m_hedges;
    std::vector<Vec3> m_far;           // where the hedges elsewhere are
    NyRect      m_lawn = { 0, 0, 0, 0 };
    int         m_day = -1;
    bool        m_live = false;        // update() ran for this frame
    int         m_shown = All;
};

} // namespace pm
