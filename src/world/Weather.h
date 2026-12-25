// =============================================================================
//  Weather.h - weather engine: precipitation, wind, atmosphere, accumulation.
//
//  Three things live here:
//    1. A blended weather STATE (clear -> rain -> storm ...). Presets are
//       lerped field by field, so any transition is itself a valid weather.
//    2. A PARTICLE system - rain, snow, hail, dust, splashes - simulated inside
//       a box that follows the camera and wraps around it ("snow globe").
//    3. The ATMOSPHERE it implies: sky tint, sun colour, ambient, fog range,
//       lightning. Patched straight into FrameConstants, no app logic needed.
//
//  The wind is NOT one of them: it is its own engine (world/Wind.h), and the
//  weather only drives it - speed, direction, gustiness, turbulence - and hands
//  it the roofs as obstacles. Everything that wants air asks windField()
//  directly, and gets the field, not one global vector.
//
//  The rest of the game only ever asks questions:
//      windAt(p)    - cloth, hair, and the character's lean / balance
//      wetness()    - puddles, wet skin and cloth shading
//      snowCover()  - ground accumulation
//      traction()   - how slippery the ground is, drives the locomotion
//      chill()      - how hard the character should shiver / hunch
//
//  Units: metres, seconds, degrees Celsius. Same LH coords as the renderer.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../render/Renderer.h"
#include "Wind.h"

namespace pm {

// ------------------------------------------------------------------ kinds ---
enum class WeatherKind : int {
    Clear = 0, Cloudy, Overcast, Fog, Rain, Storm, Snow, Blizzard, Count
};
const char* weatherName(WeatherKind k);

// A preset is also the blend type - two of them lerped is still a preset.
struct WeatherPreset {
    float rain = 0.0f;              // 0..1 precipitation intensity
    float snow = 0.0f;
    float hail = 0.0f;
    float dust = 0.0f;              // motes, pollen, spindrift
    float windSpeed = 2.0f;         // m/s, before gusts
    float gustiness = 0.25f;        // 0..1
    float turbulence = 0.20f;       // 0..1, small scale swirl
    float cloudiness = 0.0f;        // 0..1, dims the sun
    float fogDensity = 0.05f;       // 0..1, maps onto the fog range
    float lightningPerMin = 0.0f;
    Vec3  skyColor = Vec3(0.55f, 0.68f, 0.86f);
    Vec3  sunColor = Vec3(1.05f, 1.00f, 0.92f);
    float ambient = 1.0f;
    float shadow = 1.0f;            // shadow strength, 0 = flat overcast light
    float temperature = 20.0f;      // decides rain vs snow, melting, chill
    // Multiplier on the physical evaporation rate, which already accounts for
    // temperature, wind and how much sun gets through the cloud. Use it for
    // what those three do not cover - a sheltered courtyard, damp ground.
    float evapScale = 1.0f;
};
WeatherPreset lerpPreset(const WeatherPreset& a, const WeatherPreset& b, float t);

// ------------------------------------------------------------- particles ----
enum class PKind : uint8_t { Rain = 0, Snow = 1, Hail = 2, Dust = 3, Splash = 4, Drip = 5, Count = 6 };

// What a drop came down on. It decides what the landing looks like.
enum class Landing : uint8_t { Dry = 0, Wet, Water, Roof, Ice };

struct Particle {
    Vec3  pos, vel;
    float life = 0.0f;              // seconds lived (splashes only)
    float maxLife = 0.0f;           // 0 = immortal, recycled by the volume
    float size = 0.02f;             // RENDER radius, metres - drawn fatter than life
    float radius = 0.001f;          // PHYSICAL radius, metres - what the drag sees
    float rnd = 0.0f;               // stable per-particle random, 0..1
    // Air drag, split into its two regimes. dragL is the Stokes term (1/s),
    // which dominates for anything dust sized; dragQ is the Newton term (1/m),
    // which dominates for anything that falls fast. The velocity relaxes at
    // dragL + dragQ * |v - wind|, and the terminal speed falls out of that -
    // it is never typed in anywhere.
    float dragL = 0.0f;
    float dragQ = 0.0f;
    PKind kind = PKind::Rain;
    Landing on = Landing::Dry;      // landings only
    // Rain lives in one of two boxes: a small dense one round the camera, where
    // single drops are seen, and the big one everything else uses.
    bool  close = false;
    Vec3  air;                      // rain and drips: the wind here, asked for now and then
};

// An edge that water runs off: an awning, a ledge, the rim of a crown.
struct DripEdge {
    Vec3  a, b;                     // the lip, world
    float store = 0.0f;             // 0..1, how much it still has to give
};

// A car, for the rain: a yawed box with a lower deck at both ends.
struct WetRoof {
    Vec3  pos;                      // middle of the footprint, on the ground
    Vec3  fwd = Vec3(0, 0, 1);
    float halfWidth = 0.9f, halfLength = 2.1f;
    float deck = 0.92f, roof = 1.42f;   // metres above pos
};

// Roofs / ledges. Precipitation is cut above them, splashes land on top.
struct Shelter {
    Vec3 mn, mx;                    // world AABB
};

// -------------------------------------------------------------- outputs -----
struct WeatherOutput {
    Vec3  skyColor = Vec3(0.55f, 0.68f, 0.86f);
    Vec3  sunColor = Vec3(1.05f, 1.00f, 0.92f);
    float ambient = 1.0f;
    float shadowStrength = 1.0f;
    float fogStart = 25.0f, fogEnd = 140.0f;
    float cloudiness = 0.0f;        // 0..1, how much of the sky is covered

    Vec3  wind;                     // current mean wind vector, m/s
    float gust = 0.0f;              // 0..1 gust envelope
    float wetness = 0.0f;           // 0..1 surface water, for the shaders
    float snowCover = 0.0f;         // 0..1 settled snow, for the shaders
    float temperature = 20.0f;

    // The same two, in the units the simulation actually works in. The 0..1
    // pair above saturates early because a surface looks soaked long before it
    // is; these keep going, which is what melting and drying run on.
    float rainRate = 0.0f;          // mm/h falling right now
    float waterFilm = 0.0f;         // mm of standing water (sheet + puddles)
    float puddleDepth = 0.0f;       // mm gathered in hollows, drains slower
    float snowDepth = 0.0f;         // mm of settled snow (not water equivalent)
    float lightningFlash = 0.0f;    // 0..1 additive flash, this frame
    float precipitation = 0.0f;     // 0..1 rain + snow + hail combined
    float rainLoudness = 0.0f;      // audio hooks, 0..1
    float windLoudness = 0.0f;
};

// A thunderclap that became audible this frame.
struct ThunderEvent {
    bool  fired = false;
    float distance = 0.0f;          // metres to the strike
    float loudness = 0.0f;          // 0..1, already attenuated by distance
    Vec3  direction = Vec3(0, 0, 1);// unit, horizontal, camera -> strike
};

// Tuning that is about the simulation, not about the weather itself.
struct WeatherSettings {
    float volumeRadius = 22.0f;     // half extent of the sim box, XZ
    float volumeHeight = 26.0f;     // height of the box above the ground
    float volumeAhead = 9.0f;       // how far the box leads the camera
    int   maxRain = 7500;
    int   maxSnow = 4000;
    int   maxHail = 1200;
    int   maxDust = 600;
    int   maxSplash = 1600;
    int   maxDrip = 420;
    float closeShare = 0.68f;       // of the rain that falls in the small box
    float closeRadius = 7.5f;       // half extent of it, XZ
    float closeHeight = 11.0f;
    float closeAhead = 3.5f;
    float rainStreak = 0.030f;      // streak length = speed * this: the exposure, seconds
    float hailStreak = 0.025f;
    bool  farRain = true;           // the layers past the simulated drops
    // Air density, kg/m^3. Sea level at 15 C. Thin mountain air is about 0.9,
    // and everything falls measurably faster in it - the drag scales with it.
    float airDensity = 1.225f;
    // Multiplies the clock the water and snow balance run on. Puddles and
    // drifts are an hours-long process in reality and a minutes-long one in a
    // game; raise this when the player should not have to wait out the weather.
    float accumulationSpeed = 1.0f;
    float fogNear = 200.0f;         // fog end at density 0 (matches the old 140 at 0.10)
    float fogFar = 18.0f;           // fog end at density 1
};

// ---------------------------------------------------------------------------
class Weather {
public:
    using GroundHeightFn = float (*)(void* user, float x, float z);

    void init(uint32_t seed = 0x5EED1234u, WeatherKind start = WeatherKind::Clear);

    // ---- driving the weather ----
    void setKind(WeatherKind k, float blendSeconds = 12.0f);
    void forceKind(WeatherKind k);                  // no transition
    WeatherKind kind() const { return m_to; }
    WeatherKind previousKind() const { return m_from; }
    float transition() const { return m_blendT; }   // 0..1
    void setAutoCycle(bool on, float minSeconds = 60.0f, float maxSeconds = 240.0f);

    // Put a strike in the sky now, whatever the weather says the rate is. The
    // flash and the thunder that follows it are the same ones the storm fires,
    // so this is how the whole path gets exercised without waiting for one.
    void strike(float distanceMetres = 420.0f);

    // Shifts every preset's temperature (season, altitude). Rain turns into
    // snow on its own below freezing, with sleet in between.
    void setTemperatureBias(float deltaC) { m_tempBias = deltaC; }
    void setWindDirection(float degrees);           // 0 = blowing towards +Z
    void setWindScale(float s) { m_windScale = s; }

    // Read back what the weather was told to do, for a dev panel or a save.
    float temperatureBias() const { return m_tempBias; }
    float windDirection() const;                    // degrees, as set above
    float windScale() const { return m_windScale; }
    bool  autoCycle() const { return m_autoCycle; }

    // ---- per frame ----
    void update(float dt, const Vec3& camPos, const Vec3& camFwd);

    // ---- queries the rest of the engine uses ----
    // The wind engine itself, for anything that wants more than a vector:
    // the local gust, the shelter behind a wall, a Sway to hang on a flag.
    const Wind& windField() const { return m_wind; }
    Wind& windField() { return m_wind; }

    Vec3  windAt(const Vec3& p) const;              // gusts + turbulence included
    Vec3  windForce(const Vec3& p, float dragArea) const;
    float wetness() const { return m_out.wetness; }
    float snowCover() const { return m_out.snowCover; }
    float temperature() const { return m_out.temperature; }
    float precipitation() const { return m_out.precipitation; }
    float rainRate() const { return m_out.rainRate; }       // mm/h
    float waterFilm() const { return m_out.waterFilm; }     // mm
    float puddleDepth() const { return m_out.puddleDepth; } // mm
    float snowDepth() const { return m_out.snowDepth; }     // mm
    // Uncompacted fraction of the pack, and its bulk density. Fresh powder
    // and a settled crust are not the same snow - traction and lofting
    // both read these, the shaders approximate them from temperature.
    float snowFreshness() const;
    float snowDensity() const { return m_snowDensity; }
    float traction() const;                         // 1 = dry ground, ~0.45 = ice
    float chill() const;                            // 0..1 wind chill discomfort
    bool  sheltered(const Vec3& p) const;           // under a roof?

    const WeatherOutput& out() const { return m_out; }
    const WeatherPreset& current() const { return m_cur; }
    const ThunderEvent&  thunder() const { return m_thunder; }
    int   particleCount() const { return (int)m_parts.size(); }

    // ---- rendering ----
    void applyTo(FrameConstants& fc) const;         // sky / sun / fog / flash
    WeatherConstants constants() const;             // cb read by the shaders
    void buildParticleVerts(std::vector<ParticleVertex>& out, const Vec3& camPos) const;
    void render(Renderer& r, const Vec3& camPos) const;    // build + draw
    void debugDraw(Renderer& r) const;              // sim box, wind, shelters

    // ---- world hookup ----
    // The ground and the shelters are the wind's business too: the boundary
    // layer is measured from the ground up, and a roof that stops the rain is
    // the same box that stops the air.
    void setGroundHeightFn(GroundHeightFn fn, void* user) {
        m_groundFn = fn; m_groundUser = user;
        m_wind.setGroundHeightFn(fn, user);
    }
    // Where a drop actually lands. The wind's ground can be the sea bed
    // (walkable terrain); rain and hail must hit the water surface above it.
    // Null keeps landing on the same function as the wind.
    void setLandingHeightFn(GroundHeightFn fn, void* user) {
        m_landFn = fn; m_landUser = user;
    }
    void clearShelters() { m_shelters.clear(); m_wind.clearObstacles(); }
    void addShelter(const Vec3& mn, const Vec3& mx, float porosity = 0.0f) {
        m_shelters.push_back(Shelter{ mn, mx });
        edgesOf(m_shelters.back());
        m_wind.addObstacle(mn, mx, porosity);
    }
    // Crates and wreckage: rain lands on them where they are this frame,
    // not where they were authored. The same boxes now also take the wind.
    void setLooseShelters(const Shelter* s, int n);

    // How much water stands at a place, in mm (StreetWater::depthMM). Null:
    // the one number of the whole map decides whether a drop meets water.
    using WaterDepthFn = float (*)(void* user, float x, float z);
    void setWaterDepthFn(WaterDepthFn fn, void* user) { m_depthFn = fn; m_depthUser = user; }

    // Cars this frame. Rain lands on them; the wind does not care.
    void setWetRoofs(const WetRoof* r, int n);

    // Water runs off these. Shelters that hang over the street (between two and
    // nine metres up) get their edges by themselves.
    void addDripEdge(const Vec3& a, const Vec3& b) { m_edges.push_back(DripEdge{ a, b, 0.0f }); }
    void addDripCrown(const Vec3& centre, float radius);     // a tree
    void clearDripEdges() { m_edges.clear(); }
    int  dripEdges() const { return (int)m_edges.size(); }
    int  dripCount() const { return m_count[(int)PKind::Drip]; }

    // Somebody else's drop has come down here (SplashFx, a wet sleeve).
    void landDrop(const Vec3& pos, float dropRadius, float speed) {
        addSplash(pos, dropRadius, speed, landingOn(pos.x, pos.z));
    }
    Landing landingOn(float x, float z) const;      // on the street, not on a roof

    WeatherPreset   presets[(int)WeatherKind::Count];
    WeatherSettings settings;

private:
    float groundAt(float x, float z) const;
    float landingAt(float x, float z) const;
    float rnd01();
    float rndRange(float a, float b);
    void  spawnOne(PKind k, bool atTop);
    void  recycle(Particle& p, bool atTop);
    void  retarget(PKind k, int want);
    void  integrate(float dt);
    void  updateWind(float dt);
    void  updateLightning(float dt);
    void  updateAccumulation(float dt);
    void  addSplash(const Vec3& pos, float dropRadius, float impactSpeed, Landing on);
    // 0 no, 1 a roof with a face worth a landing, 2 something too small or too
    // round for its box: the drop is gone, and nothing is drawn on the air.
    int   hitRoof(const Vec3& now, float& roofY) const;
    bool  hitCar(const Vec3& now, float& roofY) const;
    void  gatherNear();
    void  edgesOf(const Shelter& s);
    void  updateDrips(float dt);
    // Air velocity a particle of this size sees at this point: mean wind, the
    // ground boundary layer, turbulence, and the wake behind any shelter.
    Vec3  airAt(const Vec3& p) const;

    // blended state. m_fromPreset is a snapshot taken when the transition
    // started, so switching weather mid-transition never pops.
    WeatherKind m_from = WeatherKind::Clear, m_to = WeatherKind::Clear;
    WeatherPreset m_fromPreset;
    float m_blendT = 1.0f, m_blendSpeed = 0.0f;
    WeatherPreset m_cur;
    WeatherOutput m_out;
    float m_time = 0.0f;
    float m_tempBias = 0.0f;
    float m_windScale = 1.0f;

    // wind - the state is the engine's; what is left here is what the weather
    // itself decides: which way it has been told to blow.
    Wind  m_wind;
    float m_windYawTarget = 0.0f;

    // accumulation, in millimetres - the state the physical model integrates
    float m_filmMM = 0.0f;
    float m_puddleMM = 0.0f;        // standing water in hollows, above the sheet
    float m_snowMM = 0.0f;
    float m_snowFreshMM = 0.0f;     // the part that has not compacted yet
    float m_snowDensity = 80.0f;    // kg/m^3 of the current pack

    // lightning
    float m_strikeTimer = 0.0f;
    float m_flashTime = 1.0e9f, m_flashDur = 0.0f, m_flashPeak = 0.0f;
    float m_thunderTimer = -1.0f, m_thunderDist = 0.0f, m_thunderLoud = 0.0f;
    Vec3  m_thunderDir = Vec3(0, 0, 1);
    ThunderEvent m_thunder;

    // auto cycle
    bool  m_autoCycle = false;
    float m_cycleTimer = 0.0f, m_cycleMin = 60.0f, m_cycleMax = 240.0f;

    // particles. New splashes are queued, never pushed straight into m_parts:
    // integrate() holds a reference into that vector while it runs.
    std::vector<Particle> m_parts;
    std::vector<Particle> m_splashQueue;
    int  m_count[(int)PKind::Count] = {};
    Vec3 m_volCenter, m_closeCenter;
    Vec3 m_camPos;
    bool m_camSheltered = false;

    std::vector<Shelter> m_shelters;
    std::vector<Shelter> m_loose;
    std::vector<Shelter> m_near;            // the shelters that reach into the box now
    std::vector<WetRoof> m_cars;
    std::vector<DripEdge> m_edges;
    uint32_t m_tick = 0;
    WaterDepthFn m_depthFn = nullptr;
    void* m_depthUser = nullptr;
    GroundHeightFn m_groundFn = nullptr;
    void* m_groundUser = nullptr;
    GroundHeightFn m_landFn = nullptr;
    void* m_landUser = nullptr;

    uint32_t m_rng = 1u;
    mutable std::vector<ParticleVertex> m_scratch;
};

} // namespace pm
