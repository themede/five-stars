// =============================================================================
//  Wildlife.h - the population of animals, and the contract with the world.
//
//  Crowd.h is to a person what this is to an animal: it owns the list, it runs
//  the three passes in the right order (think -> resolve -> animate), it keeps
//  bodies out of each other and out of the scenery, and it is the only file the
//  rest of the game has to know about.
//
//  The contract with the world is deliberately the same one the crowd already
//  uses, so wiring it into main.cpp is four lines: circles with ids in, circles
//  with ids out. Wildlife is handed the people (the player and the crowd, as
//  one list), the cars (the same std::vector<VehicleSense> the pedestrians are
//  given), the solid blocks, a ground height function and the same Ground
//  the shoes already sample. It never learns what any of them are.
//
//  Two things the crowd does not have to do:
//
//  * ANIMALS SEE EACH OTHER. The senses list is rebuilt once a frame and every
//    brain reads the same one, so a dog scattering pigeons, a cat stalking a
//    rat and a gull mobbing the cat are all the same mechanism looked at from
//    three sides.
//
//  * SOME OF THEM ARE NOT ON THE GROUND. A bird carries its own surface: the
//    sea bed under it while it flies, the top of a block while it is sat on
//    one. That is what perchY is for.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "Animal.h"
#include "AnimalAI.h"

namespace pm {

class Ground;

struct WildAnimal {
    AnimalBody body;
    AnimalMind mind;
    bool  alive = true;
    float deadTime = 0.0f;
    Vec3  spawnHome;
};

class Wildlife {
public:
    void init(uint32_t seed);

    // Everything outside the animals. All of it optional - with nothing set
    // they live on a flat empty plane, which is exactly what a module test
    // wants.
    void setPeople(const std::vector<PersonSense>* people) { m_world.people = people; }
    void setCars(const std::vector<VehicleSense>* cars)    { m_world.cars = cars; }
    void setBlocks(const std::vector<Obstacle>* blocks)    { m_world.blocks = blocks; }
    void setGroundFn(float (*fn)(void*, float, float), void* user) {
        m_world.height = fn; m_world.heightUser = user;
    }
    // The same Ground the shoes already sample. Weather grip is only half
    // the story: sand holds less and sits lower than tarmac, and a crate
    // lid is still a lid. Optional - a test without one is a flat plane.
    void setGround(const Ground* g) { m_ground = g; }
    void setWaterLevel(float y) { m_world.waterY = y; }
    // Same weather grip the shoes and the wrecks already read. Hooves on
    // ice are not a second model: they hold less of the same Coulomb, then
    // the surface multiplies it.
    void setGrip(float g) { m_grip = clampf(g, 0.12f, 1.0f); }
    // Same air the shoes and the chassis already feel. Hooves hold it
    // as Coulomb; a bird's airspeed is through this, not through still air.
    void setWind(const Vec3& airVel) { m_wind = Vec3(airVel.x, 0.0f, airVel.z); }

    // One animal, placed. Returns its index.
    int  spawn(Species s, const Vec3& at, float homeRange = 22.0f);
    // A whole group of the species' usual size, scattered around a point.
    int  spawnGroup(Species s, const Vec3& at, float spread, float homeRange = 22.0f);

    // Fill a patch of world with what belongs in it: pigeons and rats and a
    // dog on the street, gulls at the water, deer and goats out past the
    // houses. `shoreZ` is where the sea starts; pass the same number the water
    // engine was given.
    void populate(const Vec3& centre, float radius, float shoreZ);

    // 1. senses, brains, and the motion each of them asked for.
    void think(float dt);
    // 2. settle every body against every other one and against the scenery.
    void resolve(float dt);
    // 3. animate on the settled positions, so no foot lags a push.
    void animate(float dt);

    // Whoever is a long way behind the camera comes back in front of it, out
    // of sight - the same trick the traffic and the crowd play, and for the
    // same reason. Does nothing until populate() has been called.
    void stream(const Vec3& viewPos, const Vec3& viewFwd);

    // A bang, a crash, a shot. Everything in earshot jumps, and what it does
    // next is its own business. Walls the wildlife already knows about eat the
    // bang (src/audio/Hearing.h): a pigeon behind a shed does not lift with
    // the ones in the square.
    void startle(const Vec3& at, float radius, float strength);

    // Something hit one of them. Returns true if that was the end of it.
    bool applyHit(int index, const Vec3& from, float damage);
    // The same hit, looked up by the entity id the weapon world was given.
    bool applyHitEntity(int entity, const Vec3& from, float damage);
    int  indexOfEntity(int entity) const;
    // A car, or anything else that arrives with momentum.
    bool knockDown(int index, const Vec3& dv, float height);

    int  count() const { return (int)m_animals.size(); }
    WildAnimal& at(int i) { return m_animals[(size_t)i]; }
    const WildAnimal& at(int i) const { return m_animals[(size_t)i]; }

    // Readouts, not state.
    int  countOf(Species s) const;
    int  flying() const;
    int  fleeing() const;
    int  hunting() const;
    int  catches() const { return m_catches; }
    // The nearest animal to a point, and how far away it is. -1 if there are none.
    int  nearest(const Vec3& p, float& dist) const;

    // The bind pose one species is drawn from: every animal of that species is
    // skinned onto this rig and scaled to its own size, exactly as the crowd
    // puts one body mesh on every height of person. Build the mesh from it.
    const AnimalRig& referenceRig(Species s) const { return m_ref[(int)s]; }

    // The senses list the brains read, exposed because a debug draw wants it.
    const std::vector<AnimalSense>& senses() const { return m_sense; }

    float cullRange = 130.0f;      // beyond this an animal is recycled
    int   entityBase = 4000;       // ids handed to the weapon world

private:
    void  buildSenses();
    void  settleOne(WildAnimal& a, float dt);
    float groundAt(float x, float z) const;
    Vec3  groundNormal(float x, float z) const;
    void  applyGround(WildAnimal& a);
    float rnd01();
    float rndRange(float a, float b);

    AnimalRig m_ref[(int)Species::Count];
    std::vector<WildAnimal>  m_animals;
    std::vector<AnimalSense> m_sense;
    AnimalWorld m_world;
    uint32_t m_rng = 1u;
    int   m_catches = 0;
    bool  m_populated = false;
    Vec3  m_centre;
    float m_radius = 60.0f;
    float m_shoreZ = 1.0e6f;
    float m_grip = 1.0f;
    Vec3  m_wind;
    const Ground* m_ground = nullptr;
};

} // namespace pm
