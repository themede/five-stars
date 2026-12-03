// =============================================================================
//  WeaponSystem.h - everything that leaves the barrel.
//
//  The system owns the bullets, the impact resolution (penetration, ricochet,
//  damage), the tracers and the event queue. Weapons post shots into it; the
//  game reads events out of it once per frame and turns them into sound, VFX,
//  decals and health changes.
//
//  The wind vector is a deliberate hook for the weather module: point it at
//  WeatherConstants::wind and long shots start drifting with the storm.
// =============================================================================
#pragma once
#include <vector>
#include "Ballistics.h"

namespace pm {

// ------------------------------------------------------------- events -------
enum class WeaponEventType {
    Fire, DryFire, ShellEject,
    ReloadStart, ReloadInsert, ReloadEnd,
    Equipped, Holstered, FireModeChanged,
    Impact, Penetrate, Ricochet, Damage, Explosion,
    Splash,        // a round broke the surface of water
    Whizz,         // a round went past close enough to hear: AI suppression
    ShotResult     // one trigger pull summed up, for the hitmarker
};

struct WeaponEvent {
    WeaponEventType type = WeaponEventType::Fire;
    int     shooter = -1;            // who pulled the trigger
    int     entity  = -1;            // who/what was hit (-1 = static world)
    Vec3    pos;
    Vec3    dir;                     // fire direction, or the impact normal
    Surface surface = Surface::Default;
    HitZone zone    = HitZone::Body;
    float   value   = 0.0f;          // damage, loudness or explosion radius
    float   impulse = 0.0f;          // N*s along `dir` (Damage events only)
    int     count   = 0;             // rounds inserted, fire mode index, ...
    int     shotId  = 0;             // trigger pull this came from, 0 = none
};

// --------------------------------------------------------- projectiles ------
struct Projectile {
    const AmmoSpec* ammo = nullptr;
    ProjectileKind  kind = ProjectileKind::Bullet;
    Vec3  pos, prevPos, vel;
    float energy    = 0.0f;          // J, drops with drag and with penetration
    float muzzleEnergy = 1.0f;
    float distance  = 0.0f;          // m travelled, drives damage falloff
    float life      = 0.0f;
    float fuse      = 0.0f;
    int   owner     = -1;
    int   penLeft   = 0;
    int   shotId    = 0;
    bool  tracer    = false;
    bool  active    = false;
    bool  resting   = false;         // grenades that came to a stop
    bool  inWater   = false;         // 800x the drag: it stops within metres
};

// A purely visual streak. Hitscan shots resolve instantly but still send one of
// these flying from the muzzle so the eye sees the round travel.
struct Tracer {
    Vec3  from, dir;
    float total = 0.0f, travelled = 0.0f, speed = 0.0f, length = 6.0f;
    bool  active = false;
};

// What the renderer needs to draw a round, whatever produced it.
struct TracerSegment {
    Vec3  a, b;
    float alpha = 1.0f;
};

// ---------------------------------------------------------- shot request ----
struct ShotRequest {
    const AmmoSpec* ammo = nullptr;
    Vec3  aimOrigin;                 // eye: decides where the shot lands
    Vec3  aimDir   = Vec3(0, 0, 1);
    Vec3  muzzlePos;                 // barrel: where it is seen coming from
    float spread   = 0.0f;           // cone half angle, radians
    float velocityMul = 1.0f;
    int   owner    = -1;
    float subDt    = 0.0f;           // sub frame age, keeps high RPM smooth
    Rng*  rng      = nullptr;        // the weapon's deterministic stream
};

// ------------------------------------------------------------- system -------
class WeaponSystem {
public:
    void init(IWorld* world, uint32_t seed = 1234u);

    void setWorld(IWorld* w) { m_world = w; }
    void setWind(const Vec3& w) { m_wind = w; }        // from the weather module
    void setGravity(float g) { m_gravity = g; }        // negative = down
    float gravity() const { return m_gravity; }
    const Vec3& wind() const { return m_wind; }

    // Air the rounds fly through - the other half of the weather hook.
    void setAtmosphere(const Atmosphere& a) { m_air = a; m_air.recompute(); }
    void setWeather(float temperatureC, float pressurePa, const Vec3& wind) {
        m_air.temperatureC = temperatureC;
        m_air.pressurePa = pressurePa;
        m_air.recompute();
        m_wind = wind;
    }
    const Atmosphere& atmosphere() const { return m_air; }

    // Rounds passing this close to somebody raise a Whizz event: AI suppression
    // and the crack you hear when it misses. 0 turns it off.
    void setSuppressionRadius(float r) { m_suppressRadius = r; }

    // Id of the last shot fired, so the weapon can stamp its own events with it.
    int lastShotId() const { return m_shotId; }

    void fireShot(const ShotRequest& req);
    void spawnGrenade(const AmmoSpec& ammo, const Vec3& pos, const Vec3& vel, int owner);
    void update(float dt);
    void clear();

    void pushEvent(const WeaponEvent& e) { m_events.push_back(e); }
    const std::vector<WeaponEvent>& events() const { return m_events; }
    void clearEvents() { m_events.clear(); }

    const std::vector<Projectile>& projectiles() const { return m_projectiles; }
    void collectTracers(std::vector<TracerSegment>& out) const;
    int  liveProjectiles() const;

    // Where an aimed shot would land right now, for the crosshair / AI checks.
    // Straight look ray: "what is under the reticle", not where the bullet goes.
    bool aimPoint(const Vec3& origin, const Vec3& dir, float maxDist, int ignore,
                  TraceHit& out) const;

    // Walk the same path a live round would take - drag, drop, wind, spin -
    // and return the first surface it meets. Hitscan uses this walk too, so
    // the reticle, the debug arc and the bullet cannot disagree.
    bool predictImpact(const AmmoSpec& ammo, const Vec3& origin, const Vec3& dir,
                       int ignore, TraceHit& out, float* timeOut = nullptr) const;

    // Raw access to the collision world, used by Weapon for its muzzle check.
    bool traceLine(const Vec3& a, const Vec3& b, int ignore, TraceHit& out) const {
        return m_world && m_world->trace(a, b, ignore, out);
    }
    const IWorld* world() const { return m_world; }

private:
    // One round travelling through the world, shared by hitscan and simulation.
    struct Pass {
        Vec3  pos, dir;
        float energy = 0.0f;
        float muzzleEnergy = 1.0f;
        float distance = 0.0f;
        int   penLeft = 0;
        bool  alive = true;
        bool  inWater = false;
    };

    // Applies one surface hit: damage, penetration, ricochet or stop.
    // Returns false when the round died here.
    bool resolveSurface(Pass& st, const TraceHit& hit, const AmmoSpec& ammo, int owner);
    void traceHitscan(const AmmoSpec& ammo, const Vec3& origin, const Vec3& dir,
                      int owner, const Vec3& visualOrigin, bool tracer);
    void stepProjectile(Projectile& p, float dt);
    void explode(const Projectile& p);
    Projectile* allocProjectile();
    void spawnTracer(const Vec3& from, const Vec3& to, const AmmoSpec& ammo);
    // Raises a Whizz event for whoever the segment a->b passes close to.
    void reportNearMiss(const Vec3& a, const Vec3& b, int owner, float energy);
    void pushShotEvent(WeaponEvent& e);    // stamps the current shot id

    IWorld*    m_world = nullptr;
    Rng        m_rng;
    Vec3       m_wind;
    Atmosphere m_air;
    float      m_gravity = -9.81f;
    float      m_suppressRadius = 2.5f;
    int        m_roundCounter = 0;
    int        m_shotId = 0;

    // Running tally of the shot being resolved, drained into a ShotResult.
    int   m_shotHits = 0, m_shotHeadshots = 0;
    float m_shotDamage = 0.0f;

    std::vector<Projectile>  m_projectiles;
    std::vector<Tracer>      m_tracers;
    std::vector<WeaponEvent> m_events;
    std::vector<OverlapHit>  m_overlap;      // scratch for explosions
    std::vector<OverlapHit>  m_nearby;       // scratch for near miss checks
};

} // namespace pm
