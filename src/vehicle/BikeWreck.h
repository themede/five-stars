// =============================================================================
//  BikeWreck.h - a motorcycle that has gone down: a rigid body in PhysWorld.
//
//  Bike balances; what does not balance any more slides, tumbles, throws sparks
//  where metal is on the road, comes to rest and lies there. take() it in the
//  frame the Bike says Down, follow() it after every PhysWorld::step, and the
//  Bike's own questions (wheels, matrices, rider points) go on being answered.
//  pickUp() puts it back on its wheels and the body is gone from the world.
//
//  Its shapes are the def's parts, each with its own weight, and the two wheels
//  as they were turned: it lies on its bars, pegs and case, as one does.
// =============================================================================
#pragma once
#include <vector>
#include "Bike.h"
#include "../phys/World.h"

namespace pm {

class BikeWreck {
public:
    // False if it has not fallen, or is taken already. The world has to keep
    // its contacts (PhysWorld::keepContacts, set here) for the sparks.
    bool take(PhysWorld& world, Bike& bike);
    void follow(float dt);
    // Picked up: 0 as it lies, 1 on its stand, and whoever lifts it says how far
    // he has it. Let go of on the way, it falls back.
    void lift(float share);
    void letGo();
    void pickUp();                       // all of that at once
    void drop();                         // forgets it: the world is going away, or it is towed off

    bool taken() const { return m_body >= 0 || m_lifting; }
    int  body() const { return m_body; }          // -1 while it is lifted
    bool resting() const;
    float lying() const { return m_still; }      // s it has been at rest

    // Where it grinds along right now. Metal throws sparks, plastic leaves a mark.
    struct Scrape {
        Vec3  at, vel, normal;           // vel: the machine's there, m/s
        float power = 0.0f;              // W going into the road
        bool  metal = true;
        int   part = -1;                 // of the def; -1 a wheel
    };
    const std::vector<Scrape>& scrapes() const { return m_scrapes; }

private:
    PhysWorld* m_world = nullptr;
    Bike*      m_bike = nullptr;
    int        m_body = -1;
    float      m_still = 0.0f;
    bool       m_lifting = false;
    Quat       m_lay, m_stand;           // lying and standing, and where its wheels are on the road
    Vec3       m_layAt, m_standAt;
    std::vector<Scrape> m_scrapes;
};

} // namespace pm
