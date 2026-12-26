// =============================================================================
//  NyGreen.h - the living ground of New York: its park, its lawns, its shrubs.
//
//  Takes a NyGreenPlan and lays over it the ground the old city has had all along
//  (CityTerrain, GrassField), with hedges that have leaves on them (HedgeField):
//  soil and grass that creep over the edges of the paths, blades that move with
//  the wind, trodden short cuts, bare earth and fallen leaves under the trees.
//
//  Every other lawn of the city gets the same ground where the eye is near it
//  (NyLawnField), and every shrub and box hedge somebody drew as a green ball or a
//  green box grows leaves (NyGreenery): both are found in the finished parts, nobody
//  has to call anything.
//
//  Without assets/city/ground it is not ready() and the flat lawn stays.
// =============================================================================
#pragma once
#include <string>
#include "Grass.h"
#include "Hedge.h"
#include "NyGreenPlan.h"
#include "NyLawnField.h"
#include "Terrain.h"

namespace pm {

class Renderer;
class Wind;

class NyGreen {
public:
    // `detail` before its parts go to the card: the park is its first green, and the shrubs
    // that are grown here are taken out of it. `dir` is assets/city/ground.
    bool create(Renderer& r, const NewYork& city, NyDetail& detail, const std::string& dir, bool plants, std::string& error);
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
    const NyLawnField& lawns() const   { return m_lawns; }
    bool patient = false;              // wait for every lawn in sight to be painted: for a picture
    std::string        report() const;
    enum Part { Ground = 1, Grass = 2, Hedges = 4, All = 7 };
    void               show(int parts) { m_shown = parts; }  // to measure what each costs

private:
    CityTerrain m_terrain;
    GrassField  m_grass;
    HedgeField  m_hedges;
    NyLawnField m_lawns;
    NyRect      m_lawn = { 0, 0, 0, 0 };
    int         m_day = -1;
    bool        m_live = false;        // update() ran for this frame
    int         m_shown = All;
    float       m_lawnSec = 0.0f;
};

} // namespace pm
