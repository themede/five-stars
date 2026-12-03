// =============================================================================
//  Ballistics.h - world queries, material response and terminal ballistics.
//
//  The gunplay engine never touches the physics or the renderer. It asks an
//  IWorld for line traces and turns the answers into penetration, ricochet and
//  damage. Implement IWorld with whatever collision you have; TestWorld below
//  is a self contained analytic version (ground plane + boxes + capsules) so
//  the whole module runs and can be unit tested on its own.
// =============================================================================
#pragma once
#include <vector>
#include "WeaponTypes.h"

namespace pm {

// --------------------------------------------------------- atmosphere -------
// Air the round has to fly through. The weather module owns these numbers:
// cold dense air eats velocity, a hot thin day shoots flat.
struct Atmosphere {
    float temperatureC = 15.0f;
    float pressurePa   = 101325.0f;
    float density      = 1.2250f;    // kg/m^3, derived
    float speedOfSound = 340.3f;     // m/s, derived

    void recompute() {
        float T = std::max(temperatureC + 273.15f, 150.0f);
        density = pressurePa / (287.05f * T);          // ideal gas, dry air
        speedOfSound = 331.3f * std::sqrt(T / 273.15f);
    }
    // International Standard Atmosphere at a given altitude.
    static Atmosphere atAltitude(float metres, float seaLevelTempC = 15.0f);
};

// Drag coefficient of the G1 reference projectile at a given Mach number. The
// hump around Mach 1 is the transonic wall every bullet has to punch through.
float dragCoefficientG1(float mach);

// Aerodynamic deceleration, m/s^2 and never negative, for a round moving at
// `speed` through the given medium. Falls back to the simple AmmoSpec::dragK
// model when formFactor is 0.
float dragDecel(const AmmoSpec& ammo, float speed, const Atmosphere& air);

// The same thing as a vector, opposing `relVel`.
Vec3 dragAcceleration(const AmmoSpec& ammo, const Vec3& relVel, const Atmosphere& air);

// One stable step of pure quadratic drag: the closed form solution of
// dv/dt = -k*v^2, which never overshoots however large k*v*dt gets. Explicit
// Euler blows up here - under water k*v*dt is in the thousands.
float dragStepSpeed(float speed, float decel, float dt);

// The same closed form, but in path length rather than time: v(s) = v0 e^{-k s}
// and t(s) = (e^{k s} - 1) / (k v0). Hitscan uses these so a ray that resolves
// instantly still arrives with the energy (and the clock) of the real flight.
float dragSpeedAfter(float speed, float decel, float distance);
float dragFlightTime(float speed, float decel, float distance);

// One velocity step of a free-flying round: drag against the air (so wind
// bends it), gravity, then Litz spin drift. Position is the caller's - the
// simulator traces the chord, the solver just adds vel*dt. This is THE step
// WeaponSystem, the debug arc and the aim solver all share, so they cannot
// disagree about where a second of flight puts a .338.
void stepBallisticVelocity(Vec3& vel, float life, const AmmoSpec& ammo, float dt,
                           float gravity, const Vec3& wind, const Atmosphere& air);

// ------------------------------------------------------ recoil physics ------
// Free recoil of a gun, straight out of momentum conservation: the bullet and
// the powder gases leave, the gun goes the other way.
struct RecoilImpulse {
    float momentum    = 0.0f;   // kg*m/s of ejecta (bullet + gas)
    float gunVelocity = 0.0f;   // m/s the gun moves back before anything stops it
    float energy      = 0.0f;   // J of free recoil, the number rifle tables print
    float pitchRate   = 0.0f;   // rad/s of muzzle rise about the shoulder
};

// `gunMass` is the weapon plus attachments, `holdMass` the arms/shoulder that
// rotate with it, `boreHeight` the bore axis above the pivot (why guns climb),
// `gyrRadius` the radius of gyration of that whole system.
RecoilImpulse computeRecoil(const AmmoSpec& ammo, float gunMass, float holdMass,
                            float boreHeight, float gyrRadius, float gasMul = 1.0f);

// ------------------------------------------------------- surface table ------
struct SurfaceInfo {
    const char* name;
    float density;        // kg/m^3, only used for flavour/debug
    float resistance;     // J per metre of material per mm^2 of bullet area
    float ricochetDeg;    // grazing angles below this may deflect
    float maxThickness;   // m, assumed wall thickness when no exit trace exists
    float bounce;         // restitution for grenades
    float friction;       // tangential damping for grenades
    bool  solid;          // false = pass through freely (foliage, water surface)
};

const SurfaceInfo& surfaceInfo(Surface s);

// ---------------------------------------------------------- trace hit -------
struct TraceHit {
    bool    hit     = false;
    float   t       = 0.0f;         // distance along the ray, metres
    Vec3    pos;
    Vec3    normal  = Vec3(0, 1, 0);
    Surface surface = Surface::Default;
    int     entity  = -1;           // -1 = static world
    HitZone zone    = HitZone::Body;
    float   armor   = 0.0f;         // 0..1 damage reduction of the hit entity
};

// --------------------------------------------------------- overlap hit ------
// One candidate for area damage. `center` and `radius` describe the bounding
// sphere the blast is tested against.
struct OverlapHit {
    int   entity = -1;
    Vec3  center;
    float radius = 0.5f;
    float armor  = 0.0f;
};

// ------------------------------------------------------------- IWorld -------
class IWorld {
public:
    virtual ~IWorld() = default;

    // Forward trace. Returns the closest hit between a and b, ignoring `ignore`.
    virtual bool trace(const Vec3& a, const Vec3& b, int ignore, TraceHit& out) const = 0;

    // Backwards trace used to find where a penetrating round leaves a solid.
    // The default walks the segment backwards with the forward trace, which is
    // good enough for convex geometry; override it if your collision can report
    // back faces directly.
    virtual bool traceExit(const Vec3& enter, const Vec3& dir, float maxDepth,
                           int ignore, TraceHit& out) const;

    // Everything damageable inside a sphere. Explosions need it; a game that
    // does not implement it simply gets the Explosion event and no area damage.
    virtual int overlapSphere(const Vec3& center, float radius, int ignore,
                              std::vector<OverlapHit>& out) const {
        (void)center; (void)radius; (void)ignore; out.clear();
        return 0;
    }
};

// ------------------------------------------------- damage & penetration -----
float hitZoneMultiplier(HitZone z);

// Damage at a given travelled distance, after falloff, armour and hit zone.
float computeDamage(const AmmoSpec& ammo, float distance, float energyFrac,
                    HitZone zone, float armor);

// Kinetic energy of a round, in joules.
inline float kineticEnergy(float mass, float speed) { return 0.5f * mass * speed * speed; }

// Energy required to cross `thickness` metres of a surface with this calibre.
float penetrationCost(const AmmoSpec& ammo, Surface s, float thickness);

// Does a round graze off? `cosIncidence` is dot(-dir, normal): 1 = head on.
bool rollRicochet(const AmmoSpec& ammo, Surface s, float cosIncidence, Rng& rng);

// Deflect a direction around a normal with some scatter (used after both
// ricochets and penetrations).
Vec3 deflect(const Vec3& dir, const Vec3& normal, float scatterRad, Rng& rng);

// Uniform sample inside a cone of half angle `halfAngle` around `dir`.
Vec3 sampleCone(const Vec3& dir, float halfAngle, Rng& rng);

// Analytic drop/drift of a round, used by the aiming reticle and by the AI to
// lead a target. Returns the aim direction that makes a round launched at
// `muzzleSpeed` pass through `target` from `from`, or `dir` unchanged if there
// is no solution.
//
// `gravity` here is the holdover sign: a positive number aims UP by ½ g t²
// in vacuum. The physical solver below takes WeaponSystem's gravity (negative
// down) and the real atmosphere.
Vec3 solveBallisticAim(const Vec3& from, const Vec3& target, float muzzleSpeed,
                       float gravity, const Vec3& targetVel, int iterations = 3);

// What the physical solver actually did, so a reticle can print the holdover
// and a test can check that a live round lands where it promised.
struct BallisticAim {
    Vec3  dir = Vec3(0, 0, 1);  // unit launch direction
    float time = 0.0f;          // s of flight to the target plane
    float drop = 0.0f;          // m of holdover the launch took, at target range
    float drift = 0.0f;         // m of holdoff into a right-hand drift / wind
    float impactSpeed = 0.0f;   // m/s left when it gets there
    float miss = 0.0f;          // m off the (led) target
    bool  reached = false;
};

// Same question as solveBallisticAim, but walked with the real drag, wind and
// spin. Iterate: fly, see the miss, aim off by that miss, lead the mover with
// the time of flight that actually happened - not dist/v0, which is what made
// a 300 m .338 print 1.8 mil of holdover when the bullet needed closer to 3.
BallisticAim solveBallisticAimEx(const Vec3& from, const Vec3& target,
                                 const AmmoSpec& ammo, float gravity,
                                 const Vec3& wind, const Atmosphere& air,
                                 const Vec3& targetVel, int iterations = 5);

// ---------------------------------------------------------- TestWorld -------
// A tiny analytic world: an infinite ground plane, axis aligned boxes and
// upright capsules (characters). Enough to exercise every code path in the
// weapon system without a physics engine.
class TestWorld : public IWorld {
public:
    struct Box {
        Vec3    mn, mx;
        Surface surface = Surface::Concrete;
        int     entity  = -1;
    };
    struct Capsule {
        Vec3  base;                 // feet
        float height = 1.8f;
        float radius = 0.35f;
        int   entity = 0;
        float armor  = 0.0f;
        float headFrom = 0.86f;     // fraction of the height where the head starts
    };

    float   groundY = 0.0f;
    Surface groundSurface = Surface::Dirt;
    // Optional: the infinite plane is not one material. A road, a beach and
    // a yard answer differently, and a round that hits the ground should too.
    using GroundSurfaceFn = Surface (*)(void* user, float x, float z);
    GroundSurfaceFn groundSurfaceFn = nullptr;
    void* groundSurfaceUser = nullptr;
    void setGroundSurfaceFn(GroundSurfaceFn fn, void* user) {
        groundSurfaceFn = fn;
        groundSurfaceUser = user;
    }
    std::vector<Box>     boxes;
    std::vector<Capsule> capsules;

    void addBox(const Vec3& center, const Vec3& halfSize, Surface s, int entity = -1);
    void addCharacter(const Vec3& feet, int entity, float armor = 0.0f);

    bool trace(const Vec3& a, const Vec3& b, int ignore, TraceHit& out) const override;
    int  overlapSphere(const Vec3& center, float radius, int ignore,
                       std::vector<OverlapHit>& out) const override;
};

} // namespace pm
