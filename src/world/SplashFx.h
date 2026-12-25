// =============================================================================
//  SplashFx.h - water thrown into the air by whoever goes through it.
//
//  StreetWater knows that a wheel or a shoe has thrown so many litres from a
//  place. This is what those litres do next: a low fan to both sides of a tyre
//  and a plume behind it, a small crown round a shoe, a burst round somebody
//  who fell. Parcels of water fly under gravity, the air holds the fine ones
//  back and leaves the heavy ones alone, and where they come down there is a
//  landing like any raindrop's.
//
//  A parcel is not a drop: it is a share of the hit's litres, drawn as a torn
//  film that breaks into beads. The shares always add up to what was thrown, so
//  a deep puddle looks heavier and not merely busier.
//
//  Order in a frame: everybody pushes -> update(hits) -> landings to the
//  weather -> render() after the weather's own particles.
//  Units: metres, seconds, litres. No device needed except in render().
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../render/Renderer.h"
#include "StreetWater.h"

namespace pm {

struct WaterParcel {
    Vec3  pos, vel;
    float litres = 0.0f;
    float size = 0.03f;         // half width when born, metres
    float grow = 0.1f;          // m/s
    float drag = 0.05f;         // 1/m, of the drops it is made of
    float age = 0.0f, life = 0.6f;
    float rnd = 0.0f;
    bool  mist = false;
};

struct SplashLanding { Vec3 pos; float litres = 0.0f, speed = 0.0f; };

struct SplashSettings {
    int   maxParcels = 3600;
    int   maxPerHit = 44;
    int   maxLandings = 90;     // reported a frame, the rest just end
    float farthest = 75.0f;     // metres from the eye: nothing is thrown past it
};

class SplashFx {
public:
    using HeightFn = float (*)(void* user, float x, float z);
    using WindFn   = Vec3 (*)(void* user, const Vec3& p);

    void init(uint32_t seed = 0x5B1A54u) { m_rng = seed ? seed : 1u; clear(); }
    void clear() { m_parcels.clear(); m_landings.clear(); m_thrown = 0.0; m_landed = 0.0; }
    void setGround(HeightFn fn, void* user) { m_ground = fn; m_groundUser = user; }
    void setWind(WindFn fn, void* user) { m_wind = fn; m_windUser = user; }

    // Once a frame, after everybody has pushed.
    void update(float dt, const std::vector<WaterHit>& hits, const Vec3& eye);

    const std::vector<WaterParcel>& parcels() const { return m_parcels; }
    const std::vector<SplashLanding>& landings() const { return m_landings; }
    double litresThrown() const { return m_thrown; }    // since init, what was accepted
    double litresLanded() const { return m_landed; }
    double litresInAir() const;

    void buildVerts(std::vector<ParticleVertex>& out, const Vec3& eye) const;
    void render(Renderer& r, const Vec3& eye) const;

    SplashSettings settings;

private:
    float rnd();
    float range(float a, float b) { return a + (b - a) * rnd(); }
    void  throwHit(const WaterHit& h, float dt, const Vec3& eye);

    std::vector<WaterParcel> m_parcels;
    std::vector<SplashLanding> m_landings;
    HeightFn m_ground = nullptr; void* m_groundUser = nullptr;
    WindFn   m_wind = nullptr;   void* m_windUser = nullptr;
    double   m_thrown = 0.0, m_landed = 0.0;
    uint32_t m_rng = 1u;
    mutable std::vector<ParticleVertex> m_scratch;
};

} // namespace pm
