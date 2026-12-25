// =============================================================================
//  Wind.h - the wind engine: one air velocity field the whole game can ask.
//
//  Everything that moves in air wants the same question answered - "which way
//  is the air going, here, right now" - and every system used to answer it for
//  itself. This module answers it once, and answers it as a FIELD: the wind is
//  different at your ankles and at the roof line, different in the lee of a
//  wall, and different a second from now because the gust has not arrived yet.
//
//  What is modelled, and why each layer is there:
//
//    1. MEAN FLOW. A speed at the 10 m reference height (the height met data is
//       quoted at) and a direction, both of which wander slowly. This is the
//       weather's wind.
//    2. BOUNDARY LAYER. u(h) = u_ref * ln(h/z0) / ln(href/z0). Wind does not
//       fade linearly towards the ground; it falls off like a log, which is why
//       it is still breezy at head height when the grass is barely moving. The
//       direction also veers slightly with height (the Ekman spiral).
//    3. GUSTS. Not a global scalar: a pattern of lulls and squalls FROZEN into
//       the air and carried along by the mean flow (Taylor's hypothesis). A
//       gust therefore hits the tree first and the flag ten metres downwind a
//       second later, which is the whole reason a windy day looks alive.
//    4. TURBULENCE. A stack of divergence free Fourier modes, amplitudes in a
//       Kolmogorov -5/3 cascade, advected with the flow and rolling over at
//       their own turnover times. Divergence free is not decoration: a field
//       that compresses makes particles pile up in some places and evaporate
//       from others, and dust shows it immediately.
//    5. OBSTACLES. A bluff body has a slow, turbulent wake for several of its
//       own heights downwind, a stagnation zone in front, a recirculating eddy
//       right behind it, and accelerated flow over the crest. Hedges and tree
//       lines do the same but leak, which is what `porosity` is.
//
//  The field is a pure function of (position, time) plus the obstacle list -
//  no per frame state to keep in step, nothing to advance, any number of
//  threads can sample it, and two machines given the same seed get the same
//  gust at the same second.
//
//  Units: metres, seconds, m/s, Pascals, kilograms. Same left handed coords as
//  the renderer: +X right, +Y up, +Z forward. A direction of 0 degrees means
//  the wind blows TOWARDS +Z (Weather's convention, kept on purpose).
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

// ------------------------------------------------------------- roughness ----
// Roughness length z0: the height at which the log profile says the wind is
// zero. It is a property of the ground, not of the weather, and it is the one
// number that decides how sheltered the world feels down where the player is.
enum class Terrain : int { Water = 0, Grass, Farmland, Suburb, Forest, City, Count };
float roughnessLength(Terrain t);      // metres
const char* terrainName(Terrain t);

// What the weather (or anything else) drives the wind with. These are targets;
// the engine eases onto them, so they can be written every frame.
struct WindParams {
    float speed = 3.0f;             // m/s at the reference height, mean
    float directionDeg = 0.0f;      // 0 = blowing towards +Z
    float gustiness = 0.25f;        // 0..1
    float turbulence = 0.20f;       // 0..1
};

// Tuning of the model itself, not of the weather.
struct WindSettings {
    float refHeight    = 10.0f;     // m, height `speed` is quoted at
    float roughness    = 0.10f;     // z0, m. See roughnessLength()
    float airDensity   = 1.225f;    // kg/m^3, sea level at 15 C
    float speedLag     = 0.30f;     // 1/s, how fast the mean follows its target
    float dirLag       = 0.35f;     // 1/s, same for the direction
    float meanderRate  = 0.055f;    // Hz of the slow direction wander
    float meanderDeg   = 24.0f;     // its amplitude at turbulence 1
    float veerDeg      = 6.0f;      // direction veer across the boundary layer
    float squallSize   = 150.0f;    // m, the big lull/squall cells
    float gustSize     = 26.0f;     // m, the gusts inside them
    float gustDepth    = 0.90f;     // speed a full gust adds, as a fraction
    float lullFloor    = 0.45f;     // a full lull never falls below this
    float gustVeerDeg  = 14.0f;     // a gust arrives off the mean direction
    float turbScale    = 0.40f;     // turbulence 1 -> this intensity at ref height
    float eddySize     = 9.0f;      // m, the largest eddy in the stack
    float eddyLife     = 2.4f;      // s, turnover time of that eddy
    float wakeLength   = 6.0f;      // body heights the lee stretches
    float wakeDeficit  = 0.85f;     // speed the near wake loses, 0..1
    float wakeSpread   = 0.17f;     // how fast the lee widens with distance
    float crestSpeedUp = 0.30f;     // flow accelerating over the top edge
};

// A solid (or leaky) body the air has to get around. Porosity 0 is a wall,
// 0.4 a hedge, 0.6 a thin tree line; 1 would be invisible to the air.
struct WindObstacle {
    Vec3  mn, mx;
    float porosity = 0.0f;
};

// Everything a caller might want about one point, for the price of one query.
struct WindSample {
    Vec3  velocity;                 // m/s
    float speed = 0.0f;             // |velocity|
    float gust = 0.0f;              // 0..1 local gust envelope
    float turbulence = 0.0f;        // local intensity, sigma_u / U
    float shelter = 0.0f;           // 0..1, 1 = dead air behind a wall
    float pressure = 0.0f;          // dynamic pressure, Pa
};

// ---------------------------------------------------------------------------
class Wind {
public:
    using GroundHeightFn = float (*)(void* user, float x, float z);

    void init(uint32_t seed = 0x51CEE5D1u);

    // ---- driving it ----
    void setTarget(const WindParams& p) { m_target = p; }   // eased onto
    void forceParams(const WindParams& p);                  // no transition
    const WindParams& target() const { return m_target; }

    void update(float dt, const Vec3& focus = Vec3(0, 0, 0));

    // ---- the field ----
    // Full query: profile, gusts, turbulence and every obstacle.
    Vec3 velocity(const Vec3& p) const;
    // Same field minus the obstacle scan. For the thousands-of-particles case,
    // where a box test per body per particle is not worth what it buys.
    Vec3 velocityFast(const Vec3& p) const;
    WindSample sample(const Vec3& p) const;

    // ---- cheap scalars ----
    Vec3  mean() const { return m_mean; }          // at the reference height, gust included
    Vec3  steady() const { return m_steady; }      // the same without the gust
    Vec3  advection() const { return m_advect; }   // integrated steady flow, metres
    float gust() const { return m_gustNow; }       // 0..1 at the focus point
    float speed() const { return length(m_mean); }
    float directionDeg() const { return m_yaw * RAD2DEG; }
    float speedAt(float heightAboveGround) const;  // the log profile alone
    float gustAt(const Vec3& p) const;             // 0..1, advected with the flow
    float shelterAt(const Vec3& p) const;          // 0..1 wake depth
    float time() const { return m_time; }

    // ---- what the wind does to things ----
    // Drag on a body of this frontal area. cd 1.2 is a person or a flat plate,
    // 0.47 a sphere, 0.3 a car. Newtons.
    Vec3  force(const Vec3& p, float area, float cd = 1.2f) const;
    // The same for something that is itself moving: only the RELATIVE wind
    // pushes, which is why a car at 20 m/s feels a headwind standing still.
    Vec3  forceOn(const Vec3& p, const Vec3& objectVel, float area, float cd = 1.2f) const;
    float dynamicPressure(const Vec3& p) const;    // 1/2 rho v^2, Pa
    float beaufort() const;                        // 0..12, fractional
    static const char* beaufortName(int force);
    float chill(float tempC) const;                // apparent temperature, C
    float loudness(const Vec3& p) const;           // 0..1, for the audio mix

    // ---- world hookup ----
    void setGroundHeightFn(GroundHeightFn fn, void* user) { m_groundFn = fn; m_groundUser = user; }
    void setTerrain(Terrain t) { settings.roughness = roughnessLength(t); }
    void clearObstacles() { m_obs.clear(); m_obsTop = -1.0e9f; }
    void addObstacle(const Vec3& mn, const Vec3& mx, float porosity = 0.0f);
    // Crates and wreckage this frame. Does not touch the static roofs.
    void setLooseObstacles(const WindObstacle* o, int n);
    int  obstacleCount() const { return (int)m_obs.size(); }
    const WindObstacle& obstacle(int i) const { return m_obs[(size_t)i]; }

    WindSettings settings;

private:
    // One divergence free Fourier mode of the turbulence: velocity is
    //     amp * cos(k . x + omega t + phase) * dir,   with dir . k == 0,
    // whose divergence is identically zero however the modes are mixed.
    struct Mode {
        Vec3  k;                    // wavevector, rad/m
        Vec3  dir;                  // unit, perpendicular to k
        float omega = 0.0f;         // rad/s, eddy turnover
        float phase = 0.0f;
        float amp = 0.0f;           // relative, normalised at init
    };

    float groundAt(float x, float z) const;
    float profile(float heightAboveGround) const;   // log law, 0..~1.3
    Vec3  turbulentPart(const Vec3& p, float sigma) const;
    // The raw 0..1 gust envelope carried by the flow, and the direction shift
    // that comes with it.
    float gustRaw(const Vec3& p, float& veerOut) const;
    void  gustModulate(float g, float veer, float& multOut, float& yawOut) const;
    // Applies every obstacle to a velocity already built by the free field.
    // Returns the shelter factor 0..1.
    float applyObstacles(const Vec3& p, Vec3& w) const;
    Vec3  freeField(const Vec3& p, float* gustOut, float* sigmaOut) const;

    WindParams  m_target;

    float m_time = 0.0f;
    float m_speed = 3.0f;           // current mean speed at the reference height
    float m_yaw = 0.0f;             // current mean direction, radians
    float m_gustiness = 0.25f;
    float m_turbulence = 0.20f;
    float m_gustNow = 0.0f;         // gust envelope at the focus point
    Vec3  m_steady;                 // steady mean vector at the reference height
    Vec3  m_mean;                   // the same, with the focus point's gust in it
    Vec3  m_flowDir = Vec3(0, 0, 1);// unit, horizontal - what the wake test uses
    // How far the frozen gust/eddy pattern has been carried since the start.
    // Integrated, not speed * time: the wind changes, and a pattern that
    // jumped whenever it did would pop every gust in the world at once.
    Vec3  m_advect;

    std::vector<Mode> m_modes;
    float m_modeNorm = 1.0f;        // makes the mode stack have unit RMS

    std::vector<WindObstacle> m_obs;
    std::vector<WindObstacle> m_loose;
    float m_obsTop = -1.0e9f;       // highest obstacle, lets the scan bail out
    float m_looseTop = -1.0e9f;

    GroundHeightFn m_groundFn = nullptr;
    void* m_groundUser = nullptr;
    uint32_t m_seed = 1u;
};

// =============================================================================
//  Sway - what the field does to one flexible thing: a branch, a flag, a reed,
//  an aerial, a sign hanging off a wall.
//
//  It is a damped harmonic oscillator in the horizontal plane, pushed by the
//  dynamic pressure of the wind that is actually at that spot, plus a flutter
//  term across the flow (the edge instability that makes a flag crack). Because
//  the drive is the real field, a gust front rolling through a row of trees
//  bends them one after another, for free.
// =============================================================================
struct SwayParams {
    float freq = 1.0f;              // Hz, natural frequency of the thing
    float damping = 0.25f;          // ratio: 1 = no overshoot, 0.1 = whippy
    float response = 0.020f;        // radians per Pascal - area over stiffness
    float flutter = 0.30f;          // 0..1 cross wind flutter
    float maxBend = 1.20f;          // radians, where the thing is bent flat
};

class Sway {
public:
    void init(const SwayParams& p, uint32_t seed = 1u);
    void reset() { m_x = m_z = m_vx = m_vz = 0.0f; }

    void update(const Wind& wind, const Vec3& pos, float dt);
    void update(const WindSample& sample, float dt);

    float bend() const;                 // radians from upright
    Vec3  axis() const;                 // horizontal unit: which way it leans
    Quat  lean() const;                 // rotation that tilts +Y that way
    Vec3  tip(const Vec3& base, float length) const;   // where a rod's end lands

    SwayParams params;

private:
    void step(const Vec3& drive, float dt);
    float m_x = 0.0f, m_z = 0.0f;       // bend components, radians
    float m_vx = 0.0f, m_vz = 0.0f;     // their rates
    float m_phase = 0.0f;               // flutter phase, per object
};

} // namespace pm
