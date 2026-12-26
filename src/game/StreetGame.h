// =============================================================================
//  StreetGame.h - the street that can be knocked down, as the game has it.
//
//  StreetHit knows what falls and where it lies. This is the rest: which things
//  the district has, taking a fallen one out of the meshes it was baked into and
//  drawing it where it lies, the water out of a hydrant, the papers out of a bin,
//  the lamp that does not burn any more. docs/physics/STREET.md, stage 1.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "CityEvents.h"
#include "StreetHit.h"
#include "../render/Renderer.h"

namespace pm {

class NewYork;
class NewYorkRender;
class CityRender;
class RoadNet;
class SurfaceTexture;
struct NyDetail;

class StreetGame {
public:
    ~StreetGame() { release(); }
    void init(const NewYork& city, RoadNet& roads, const NyDetail& detail, NewYorkRender& near_, CityRender& lamps,
              const SurfaceTexture* metal, StaticWorld::HeightFn ground, void* user);
    void release();
    bool ready() const { return m_ready; }
    StreetHit& hit() { return m_hit; }

    // The car's frame; what comes back is for the car (StreetHit.h). `lost` is where
    // on the body the blow landed.
    StreetPush update(float dt, const StreetCar* car, const Vec3& eye, const Vec3& look, const Vec3& wind);
    void dress(EventScene& s) const;                     // jets, spray, flashes, the hiss
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye);
    bool dark(const Vec3& lamp) const;                   // its post is down
    void reset() { m_hit.reset(); m_papers.clear(); }

    // For -knockdemo: a thing of that kind with a clear run up to it and beyond, near
    // `from`. `cars`: what stands at the kerbs. `way`: the direction to
    // drive, `side`: where one can stand and see it. `pick`: 0 the best
    // place, 1 the next (a stall or a stage may have been put up in the first).
    bool stage(StreetKind k, const Vec3& from, const NewYork& city, const std::vector<Vec3>& cars, int pick, Vec3& foot, Vec3& way, Vec3& side) const;

    std::function<void(int thing, bool down)> onChange;  // after the meshes have been seen to

private:
    struct Jet   { Vec3 foot; float age = 0.0f; };
    struct Paper { Vec3 pos, vel; float spin = 0, turn = 0, age = 0; bool lies = false; };
    struct Flash { Vec3 pos; float left = 0.0f; };
    struct Look  { StreetKind kind; float high; GpuMesh mesh; uint32_t split = 0; };
    const Look& look(Renderer& gfx, const StreetThing& t);
    static float power(const Jet& j);

    StreetHit m_hit;
    std::vector<std::unique_ptr<Look>> m_looks;
    GpuMesh   m_sheet, m_stump;
    std::vector<Jet>   m_jets;
    std::vector<Paper> m_papers;
    std::vector<Flash> m_flash;
    RoadNet*       m_roads = nullptr;
    NewYorkRender* m_near = nullptr;
    CityRender*    m_lamps = nullptr;
    const SurfaceTexture* m_metal = nullptr;
    uint32_t m_rng = 0x51A7u;
    double   m_time = 0.0;
    bool     m_ready = false;
};

} // namespace pm
