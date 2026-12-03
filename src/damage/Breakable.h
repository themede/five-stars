// =============================================================================
//  Breakable.h - the parts of the world that do not survive being hit.
//
//  A destructible barrier is three things at once, and the reason they live in
//  one class is that all three have to change in the SAME instant:
//
//    1. a lump of material with a health bar,
//    2. a solid the car, the crowd and the bullets collide with,
//    3. a pile of chunks, once it is neither of the first two.
//
//  If the collision solid outlives the barrier by even one physics sub step,
//  the car bounces off a fence it has just demolished. So `BreakableWorld` is
//  itself the `IBarrier` the chassis consults DURING its collision solve: the
//  car asks "does this block survive me", the answer destroys it there and
//  then, and the car drives through the space where it used to be.
//
//  A fence is not a pile of independent boxes. Sections that touch share load:
//  breaking one pulls the next, a post that goes leaves its rail hanging, and
//  a piece shoved far enough past the vertical falls under its own weight.
//  That chain is why driving through a fence opens a hole instead of punching
//  a single neat gap.
//
//  The other half of a collapse is the mass that just came off. Flying chunks
//  are not scenery: a bay that comes apart throws its own timber, and that
//  timber can finish a neighbour that was too far away to share a post. Glass
//  shards do not - they skitter, they do not knock a wall down.
//
//  The game is told through one callback, because a solid is usually in more
//  than one list (the renderer's, the crowd's, the trace world's) and only the
//  game knows which.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "../core/Math.h"
#include "../vehicle/Chassis.h"
#include "Debris.h"

namespace pm {

enum class BreakMaterial : uint8_t { Wood, Plank, Glass, Plastic, Metal, Brick, Concrete };

// Joules per cubic metre needed to reduce this material to rubble, and what the
// pieces look like afterwards. Tuned against one benchmark: a 1.5 tonne car at
// 30 km/h carries ~52 kJ, and that should flatten a wooden fence, fold a guard
// rail and bounce off a concrete block.
struct BreakMaterialInfo {
    const char* name;
    float energyPerM3;
    float bulletScale;    // how much better a bullet is than raw energy suggests
    float chunkSize;      // target edge length of a piece, metres
    float density;        // kg/m^3
    float restitution;
    Vec3  tint;
};
const BreakMaterialInfo& breakMaterial(BreakMaterial m);

struct BreakableSpec {
    Vec3 center, half;
    BreakMaterial material = BreakMaterial::Wood;
    float health = 0.0f;      // 0 = derive it from the material and the volume
    int   block  = -1;        // index in the game's SolidBox list, -1 if none
    Vec3  tint   = Vec3(1, 1, 1);
};

struct Breakable {
    BreakableSpec spec;
    float health = 1.0f;      // joules of abuse left
    float maxHealth = 1.0f;
    float lean = 0.0f;        // radians a damaged post has been pushed over
    Vec3  leanAxis = Vec3(1, 0, 0);
    bool  broken = false;
    uint32_t wave = 0;        // last collapse event that already paid this piece

    float damage() const { return maxHealth > 0.0f ? saturate(1.0f - health / maxHealth) : 1.0f; }
};

// Told the moment something breaks, so the game can pull the solid out of every
// list it is in and stop drawing it.
using BreakSink = void (*)(void* user, int breakableIndex);

class BreakableWorld : public IBarrier {
public:
    void init(DebrisSystem* debris, uint32_t seed = 0xB4EAB0u);
    void setSink(BreakSink fn, void* user) { m_sink = fn; m_sinkUser = user; }
    void reset();                                // everything standing again

    int add(const BreakableSpec& s);
    int count() const { return (int)m_items.size(); }
    const Breakable& at(int i) const { return m_items[(size_t)i]; }

    // One concentrated hit - a round, or anything else that arrives at a point.
    // Returns true if it finished the job.
    bool hitPoint(const Vec3& worldPoint, const Vec3& dir, float energy, float radius = 0.08f);

    // An explosion. Returns how many it destroyed.
    int  blast(const Vec3& center, float radius, float energy);

    // IBarrier: the chassis asks before it bounces off. Returns the energy this
    // barrier cost to destroy, or -1 if it is still standing.
    float barrierHit(int block, const Vec3& point, const Vec3& normal, const Vec3& dir,
                     float energy, float mass) override;

    // Kill one outright and throw its pieces along `dir`. `energy` is the hit
    // that finished it; leftover after paying the remaining health is what
    // actually flings the chunks.
    void shatter(int i, const Vec3& point, const Vec3& dir, float energy);

    void update(float dt);

    // How much of the impact energy a barrier ate on its way down. The car is
    // slowed by this, which is what makes a concrete post feel different from a
    // picket fence even when both end up destroyed.
    float lastAbsorbed() const { return m_lastAbsorbed; }

    // What flying debris did this update: how many standing barriers it paid,
    // and how many of those payments finished the job. A HUD or a test reads
    // these; the game does not need them for the cascade to run.
    int lastDebrisStrikes() const { return m_lastDebrisStrikes; }
    int lastDebrisBreaks()  const { return m_lastDebrisBreaks; }

private:
    int   blockOwner(int block) const;
    float rnd01();
    void  beginWave();
    void  damageItem(int i, float energy, const Vec3& point, const Vec3& dir, bool bullet);
    void  damageItem(int i, float energy, const Vec3& point, const Vec3& dir,
                     bool bullet, int hop);
    void  spreadFrom(int src, float energy, const Vec3& point, const Vec3& dir,
                     int hop, bool srcFell);
    int   postsNear(int i, bool standingOnly) const;
    void  shatterInner(int i, const Vec3& point, const Vec3& dir, float leftover);
    void  applyDebrisStrikes();

    std::vector<Breakable> m_items;
    DebrisSystem* m_debris = nullptr;
    BreakSink m_sink = nullptr;
    void*     m_sinkUser = nullptr;
    float     m_lastAbsorbed = 0.0f;
    int      m_lastDebrisStrikes = 0;
    int      m_lastDebrisBreaks = 0;
    uint32_t  m_rng = 0xB4EAB0u;
    uint32_t  m_wave = 1;
};

} // namespace pm
