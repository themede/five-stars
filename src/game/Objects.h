// =============================================================================
//  Objects.h - the crates, barrels and benches that are not scenery.
//
//  A fence that you drive through becomes debris. A brownstone does not move
//  at all. Between those two is everything you should be able to shove: a
//  crate you walk into, a bin a bumper clips, a barrel a round knocks over.
//  They are the same rigid boxes Debris already solves. What this file adds
//  is the other half - they start as world solids, they take an impulse from
//  a body / a car / a round, and they stay in the lists the rest of the game
//  already reads, or leave them in the same instant when they take off.
//
//  The car asks through IBarrier, the same door a fence uses. A crate that
//  gives way returns the energy the car actually lost (two masses, not a
//  wall), and the solid is gone before the next sub step would bounce off
//  it. A body walking into one is the same exchange on a smaller scale.
//
//  Nothing here knows what a car looks like. It is handed the four lists a
//  prop already lives in, and a debris pool.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"
#include "../vehicle/Chassis.h"
#include "../damage/Debris.h"
#include "Crowd.h"

namespace pm {

class TestWorld;

// What the game has to unhook when a crate takes off, and write back when
// it settles. Same four lists a barrier already occupies - crowd, car,
// bullets - minus the renderer, which follows the debris piece instead.
struct LooseLinks {
    std::vector<Obstacle>* obstacles = nullptr;
    std::vector<SolidBox>* carBlocks = nullptr;
    TestWorld*             world = nullptr;
};

// Two IBarriers on one chassis pointer. The crate is asked first: if it
// gives way there is nothing left for the fence behind it to say.
class BarrierFork : public IBarrier {
public:
    IBarrier* first  = nullptr;
    IBarrier* second = nullptr;
    float barrierHit(int block, const Vec3& point, const Vec3& normal,
                     const Vec3& dir, float energy, float mass) override;
};

// A box of this size is something a person could shove, not a house and not
// a fence post. Buildings, roofs, platforms and breakable barriers stay out.
inline bool looksMovable(const Vec3& half) {
    const float vol = 8.0f * half.x * half.y * half.z;
    const float h = 2.0f * half.y;
    const float foot = 2.0f * std::max(half.x, half.z);
    if (vol < 0.015f || vol > 8.5f) return false;
    if (h < 0.26f || h > 2.55f) return false;
    if (std::min(half.x, half.z) < 0.11f && h > 0.70f) return false; // a post
    if (half.y < 0.20f && foot > 2.2f) return false;                 // a roof
    return true;
}

class LooseWorld : public IBarrier {
public:
    void init(DebrisSystem* debris, LooseLinks links);
    void reset();                                // back on their spawn marks

    // `mass` 0 derives it from the volume (hollow-ish wood). Returns the
    // loose index, or -1.
    int  add(int prop, const Vec3& center, const Vec3& half, const Vec3& tint,
             float mass = 0.0f);

    int  count() const { return (int)m_items.size(); }
    int  awake() const;
    bool ownsProp(int prop) const;
    int  propOf(int i) const;
    const DebrisPiece* pieceOf(int i) const;
    DebrisPiece*       pieceOf(int i);

    // Sleeping wreckage - a door on the pavement, a bay of fence - is not
    // scenery either. `base` is the first reserved slot in the same three
    // lists a prop already occupies; we rewrite those slots every sync().
    void setWreckage(int base, int slots);

    // After debris.update(): plant the ones that should be walls again,
    // leave the ones in the air out of the car and the crowd, and seat
    // sleeping wreckage in the reserved slots.
    void sync();
    // Before debris.update(): take every loose solid out of the car list so
    // a piece cannot collide with its own AABB.
    void buryCarSolids();

    // IBarrier: the chassis asks before it bounces. Energy eaten is what
    // two masses actually exchange, not what a wall would have taken.
    float barrierHit(int block, const Vec3& point, const Vec3& normal,
                     const Vec3& dir, float energy, float mass) override;

    // A body walking (or sprinting) into them. Moves the box this frame so
    // a shove is not a frame late, and wakes the solver for the rest.
    // Returns how much of the contact the box absorbed (0 = a wall, 1 = a
    // cone): the caller gives that fraction of the inward speed back so a
    // walk-push is a walk, not a stop.
    float shoveBody(const Vec3& pos, float radius, const Vec3& vel, float mass);

    // A concentrated hit - a round, or a fist. Same joules / kg m/s the
    // rest of the damage engine already speaks.
    bool hitPoint(const Vec3& worldPoint, const Vec3& dir, float energy);
    bool hitImpulse(const Vec3& worldPoint, const Vec3& j);
    int  blast(const Vec3& center, float radius, float energy);

    float lastAbsorbed() const { return m_lastAbsorbed; }

    // Traffic asks by slot, the same index the obstacle list already uses.
    // A flying crate is still "ours" so a second bumper can find it; the
    // caller skips anything that is not currently a wall.
    bool  isMovableSlot(int slot) const;
    float slotMass(int slot) const;
    Vec3  slotVelocity(int slot) const;

    // Highest walkable top under the feet. A crate you have jumped onto is
    // the ground for this step; a crate you are walking into is not.
    struct Support {
        bool  ok = false;
        float y = 0.0f;
        Vec3  normal = Vec3(0, 1, 0);
        Vec3  vel;
        int   slot = -1;
    };
    bool supportAt(const Vec3& feet, float radius, Support& out) const;
    // Same lid, no height window: a tyre or a wreck approaching from the
    // asphalt still finds the crate it is about to sit on.
    bool lidAt(float x, float z, Support& out) const;
    // The floor under a hop: the lid if the feet are at or above it.
    // Walking into the side is still a wall. Standing is supportAt.
    bool groundAt(const Vec3& feet, float radius, Support& out) const;

    // A body standing (or landing) on a crate: weight, walk friction, and
    // an optional downward impact speed from a hop. Same kilograms and
    // metres per second as everything else.
    bool load(int slot, const Vec3& at, float bodyM, const Vec3& bodyVel,
              float dt, float downSpeed = 0.0f);

    // After shoveBody(): the velocity change the body took, and the
    // impulse that produced it. A crate sliding into a standstill is
    // the other half of a walk-push.
    Vec3  lastShoveOnBody() const { return m_lastShoveOnBody; }
    float lastShoveJ() const { return m_lastShoveJ; }

private:
    struct Item {
        int   prop = -1;
        int   piece = -1;
        Vec3  home;
        Vec3  half;
        Vec3  tint = Vec3(1, 1, 1);
        float mass = 20.0f;
    };

    int   indexOfProp(int prop) const;
    void  bury(int prop);
    void  plant(int i);
    void  plantSlot(int slot, const DebrisPiece& p);
    void  writeWorld(int slot, const DebrisPiece& p);
    void  clearWorld(int slot);
    void  syncWreckage();
    bool  solidEnough(const DebrisPiece& p) const;
    void  wakeWith(int i, const Vec3& j, const Vec3& at);
    void  throwPiece(int piece, const Vec3& dir, float energy, float meff,
                     const Vec3& point);
    float shovePiece(int piece, int slot, const Vec3& pos, float radius,
                     const Vec3& vel, float bodyM);
    int   pickPiece(const Vec3& worldPoint, float pad) const;
    int   pieceIndexOfSlot(int slot) const;

    std::vector<Item> m_items;
    DebrisSystem* m_debris = nullptr;
    LooseLinks    m_links;
    float         m_lastAbsorbed = 0.0f;
    Vec3          m_lastShoveOnBody;
    float         m_lastShoveJ = 0.0f;
    int           m_wreckBase = -1;
    int           m_wreckSlots = 0;
    std::vector<int> m_wreckPiece;   // slot -> debris index, -1 empty
};

} // namespace pm
