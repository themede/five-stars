// =============================================================================
//  Water.h - the water engine: waves, the sea bed, buoyancy and spray.
//
//  Four things live here, and only the first of them is "graphics":
//
//    1. A WAVE FIELD. A handful of Gerstner waves whose amplitudes come from a
//       Pierson-Moskowitz spectrum for the current wind, so the sea state is a
//       function of the weather rather than a slider. The same evaluation runs
//       on the CPU (for anything that floats) and in the vertex shader (for the
//       surface itself) - see the header of shaders/water.hlsl for the contract.
//
//    2. A BASIN. The sea is a half plane past a shore line, and the bed falls
//       away from it. Every wave is then evaluated AT THE LOCAL DEPTH: the
//       dispersion relation slows it down near the beach, which by itself
//       produces shoaling (crests grow), refraction (crests turn to face the
//       shore whatever the wind is doing) and breaking (they turn to foam).
//       None of those three is scripted anywhere.
//
//    3. BUOYANCY. What fraction of a body is under the surface, and the
//       acceleration that follows from it. This is deliberately not
//       swimming-specific - a crate or a car would use the same call.
//
//    4. SPRAY. Splashes, wake foam and bubbles, as particles in the same
//       instance format the weather uses, so they share one shader.
//
//  The rest of the game only ever asks questions:
//      bedHeight(x,z)    - the sea floor, and 0 on dry land, so it doubles as
//                          the terrain height for everything that walks
//      sample(x,z)       - surface height, normal, water velocity, foam
//      transport(x,z)    - period-averaged leftover: Stokes minus undertow
//      submerged(p)      - is this point under water (waves included)
//      buoyancyAccel()   - what the water does to a body that is in it
//
//  Units: metres, seconds, kilograms. Same LH coords as the renderer:
//  +X right, +Y up, +Z forward.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../render/Renderer.h"
#include "Seabed.h"

namespace pm {

// --------------------------------------------------------------- the basin --
// A straight shore line with a wobble, and a bed that drops away from it. The
// exact same function is evaluated in the shader, so the water's edge, the sand
// under it and the ground mesh the character walks on cannot drift apart.
struct Shore {
    Vec3  normal   = Vec3(0, 0, 1);  // unit, horizontal, points OUT to sea
    float distance = 26.0f;          // where the bed starts to fall, along the normal
    float wobbleAmp = 3.2f;          // the coast is not a ruler
    float wobbleLen = 47.0f;
    float slopeLen  = 78.0f;         // e-folding distance of the drop off
    float maxDepth  = 13.0f;         // depth it settles at, far out
    float ripple    = 0.22f;         // metres of gentle relief on the bed
};

struct WaterSettings {
    // Still water level. It sits BELOW the land plane: that difference is the
    // beach, the strip the swash runs up and down.
    float level      = -0.35f;
    float gravity    = 9.81f;
    float density    = 1025.0f;      // sea water, kg/m^3
    float windSpeed  = 7.0f;         // m/s at 10 m - the sea state
    float windDirDeg = 12.0f;        // 0 = blowing towards +Z (Weather's convention)
    float choppy     = 1.0f;         // Gerstner steepness scale, 0 = round swell
    float spread     = 0.55f;        // directional spread of the spectrum, rad
    int   waveCount  = 6;            // components per spectrum, <= kWaveBank
    float swellFloor = 0.0f;         // residual swell, equivalent wind in m/s
    float breakRatio = 0.78f;        // H/d at which a wave breaks (McCowan)
    float currentSpeed = 0.28f;      // longshore drift, m/s at the surface
    float seaStateLag  = 0.020f;     // how fast the sea follows the wind, 1/s
    int   maxParticles = 1600;
    float rainRipple   = 0.0f;       // fed from the weather engine, 0..1
    bool  eelgrass = true, fish = true;
    float terrainHalfSize = 190.f;   // beyond the town mesh the sea provides its own floor
};

// One Gerstner component, in DEEP water. Everything shallow is derived from it
// per sample - the wave itself is never edited, the water it is in changes.
struct GerstnerWave {
    float dirX = 0.0f, dirZ = 1.0f;  // unit heading
    float amp  = 0.15f;              // metres, crest above still water
    float k    = 0.45f;              // rad/m, deep water wave number
    float omega = 2.1f;              // rad/s, omega^2 = g k
    float phase = 0.0f;
    float steep = 0.5f;              // 0..1, how much of the amplitude goes sideways
};

// What the water is doing over one column of the world.
struct WaterSample {
    float height = 0.0f;             // world y of the surface
    Vec3  normal = Vec3(0, 1, 0);
    Vec3  velocity;                  // orbital + Stokes + undertow + current, m/s
    float depth  = 0.0f;             // still depth here; <= 0 means dry land
    float foam   = 0.0f;             // 0..1, breakers and whitecaps
};

// Spray, bubbles and foam. Drawn through the weather particle shader, which is
// why the kinds continue its numbering rather than starting again at zero.
enum class WKind : uint8_t { Spray = 5, Bubble = 6, Foam = 7, Silt = 8 };

struct WaterParticle {
    Vec3  pos, vel;
    float life = 0.0f, maxLife = 1.0f;
    float size = 0.05f;
    float rnd  = 0.0f;
    WKind kind = WKind::Spray;
};

struct Shoal {
    struct Fish {
        Vec3 pos, velocity;
        float beat=0;
    };
    int x=0, z=0;
    Fish fish[kFishPerShoal];
};

// ---------------------------------------------------------------------------
class Water {
public:
    void init(uint32_t seed = 0x5EA0FFu);
    void setShore(const Shore& s) { m_shore = s; }
    const Shore& shore() const { return m_shore; }

    // The weather engine owns the wind; the sea state follows it with a long
    // lag, because a sea takes hours to get up and hours to lie down.
    void setWind(const Vec3& wind);
    void setRain(float rate01) { settings.rainRipple = saturate(rate01); }

    void update(float dt, const Vec3& camPos);
    void setCamera(const Vec3& camPos);  // final view after the follow camera has moved
    void setSwimmer(const Vec3& centre, float yaw=0) { m_swimmer=centre; m_swimmerYaw=yaw; }

    // ---- the basin --------------------------------------------------------
    float shoreDistance(float x, float z) const;   // signed, + = out to sea
    float bedHeight(float x, float z) const;       // sea floor, 0 on dry land
    float diveFloor(float x, float z) const;       // local support including rounded rocks
    float stillDepth(float x, float z) const;      // level - bed, <= 0 on land
    float level() const { return settings.level; }
    // Terrain height for anything that walks. Same function, shaped for the
    // ground mesh builder and for Weather's ground hook.
    static float groundHeight(void* user, float x, float z);
    // Where rain and hail land: the dry ground, or the still water surface
    // over the basin. The sea bed is walkable terrain, not a splash plane.
    static float precipitationHeight(void* user, float x, float z);

    // ---- the surface ------------------------------------------------------
    WaterSample sample(float x, float z) const;
    // Same free surface and foam, velocity sampled at the body's elevation.
    WaterSample sampleAt(const Vec3& p) const;
    // Period-averaged transport at the surface: Stokes drift minus the
    // undertow that returns its shore-normal flux in the shallows. Orbital
    // motion averages to zero and is not in here - a float that sat still
    // through a swell would have this leftover, and nothing else.
    Vec3  transport(float x, float z) const;
    float heightAt(float x, float z) const;
    bool  submerged(const Vec3& p) const;
    // How deep a point is, in metres below the moving surface (< 0 = in the air).
    float submergedDepth(const Vec3& p) const;

    // ---- things that float ------------------------------------------------
    // Fraction of a body under the surface, modelled as a cylinder of
    // `halfHeight` about its centre - 0 in the air, 1 fully under.
    float submergedFraction(const Vec3& centre, float halfHeight) const;
    // Buoyancy over weight, plus the water's drag on the submerged part.
    // `dragArea` is the frontal area times the drag coefficient, m^2.
    Vec3  buoyancyAccel(const Vec3& centre, const Vec3& vel, float mass, float volume,
                        float halfHeight, float dragArea) const;

    // ---- spray ------------------------------------------------------------
    void splash(const Vec3& pos, float energy);            // an entry, a stroke
    void wake(const Vec3& pos, const Vec3& vel, float strength, float dt, float& phase);
    void wake(const Vec3& pos, const Vec3& vel, float strength, float dt) {
        wake(pos,vel,strength,dt,m_wakePhase);
    }
    void bubbles(const Vec3& pos, const Vec3& vel, float rate, float dt);
    void stirSand(const Vec3& at, const Vec3& velocity, float power, float dt, float& credit);
    int  particleCount() const { return (int)m_parts.size(); }

    // ---- rendering (WaterRender.cpp) --------------------------------------
    // The surface grid is the module's own mesh, the way the car owns its body:
    // its resolution is a property of the wave field, not of the game.
    void setFountain(const Vec3& centre) { m_fountain = centre; m_hasFountain = true; }
    bool createMeshes(Renderer& r);
    void releaseMeshes();
    WaterConstants constants() const;
    void renderBed(Renderer& r, const Vec3& eye, bool depth) const;
    void buildParticleVerts(std::vector<ParticleVertex>& out) const;
    void renderSurface(Renderer& r, const Vec3& camPos) const;   // the sea itself
    void render(Renderer& r) const;                              // spray, foam, bubbles
    void debugDraw(Renderer& r) const;

    // ---- state ------------------------------------------------------------
    const GerstnerWave* waves() const { return m_waves; }
    int   waveCount() const { return m_waveCount; }
    float seaState() const { return m_windSpeed; }         // m/s the spectrum is built for
    float significantHeight() const;                       // Hs, metres
    float cameraSubmersion() const { return m_camSub; }    // 0..1, for the post chain
    float time() const { return m_time; }
    const std::vector<Shoal>& shoals() const { return m_shoals; }

    WaterSettings settings;

private:
    // One wave, brought into the local depth: shoaling, refraction, breaking.
    struct LocalWave { float dirX, dirZ, k, amp, breaking; };
    LocalWave localise(const GerstnerWave& w, float depth) const;
    Vec3  returnFlow(Vec3 drift, float depth) const;

    void buildSpectrum(GerstnerWave* bank);
    void advanceSpectrum(float dt);
    float wavePhase(const GerstnerWave& w, float x, float z, float depth) const;
    void breakerSpray(float dt, const Vec3& eye);
    void updateShoals(float dt, const Vec3& eye);
    void steerShoal(Shoal& school, float time, float step) const;
    void disturb(const Vec3& pos, float amplitude, const Vec3& motion = Vec3(), float age = 0.f);
    void sampleRipples(float x, float z, float depth, float& y, float& nx, float& nz, float& vy, float& foam) const;
    // How far up the beach the broken waves run. Capped at the land plane, or a
    // flat world floods to the horizon; the shader is given the same number.
    float swashRunUp() const;
    float rnd01();

    Shore m_shore;
    GerstnerWave m_waves[kMaxWaves];
    int   m_waveCount = 0;
    GerstnerWave m_banks[2][kWaveBank];
    int m_bankSize = 0;
    float m_fade = 1, m_builtSpeed = 0, m_builtDir = 0;
    float m_surfPhase = 0, m_height = 0;
    struct Ripple {
        float x, z, age, amp;
        float dirX, dirZ, spread, width; // unit heading, lateral speed, along-track radius
    };
    Ripple m_ripples[kWaterImpulses] = {};
    int m_rippleCount = 0;
    float m_time = 0.0f;
    float m_windSpeed = 7.0f;         // the sea state actually built
    float m_windTarget = 7.0f;
    float m_windDir = 0.0f;           // radians, where the wind blows TO
    float m_windDirTarget = 0.0f;
    float m_camSub = 0.0f;
    uint32_t m_rng = 1u, m_waveRng = 1u;

    std::vector<WaterParticle> m_parts;
    std::vector<Shoal> m_shoals;
    float m_fishClock=0;
    float m_wakePhase = 0.f, m_bubbleAccum = 0.0f, m_sprayCredit = 0.0f;
    uint32_t m_sprayRng = 1u, m_siltRng = 1u;
    mutable std::vector<ParticleVertex> m_scratch;

    // The surface grid: dense at the camera, coarse at the horizon.
    GpuMesh m_grid, m_basin;
    GpuMesh m_bed[seabed::variants];
    GpuMesh m_shoal, m_ray, m_offshore;
    Vec3 m_swimmer = Vec3(0,1000,0);
    float m_swimmerYaw = 0;
    Vec3 m_fountain, m_camera, m_drift;
    bool m_hasFountain = false;
    static constexpr float kPoolHeight = .325f, kPoolRadius = 3.04f;
    void appendFountainSpray(std::vector<ParticleVertex>& out) const;
    float   m_gridStep = 0.14f;
};

} // namespace pm
