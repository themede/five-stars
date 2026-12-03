// =============================================================================
//  AnimalAI.h - what an animal wants, and what it is frightened of.
//
//  This is the module the whole thing exists for. A dog that walks perfectly
//  and then glides through a wall of traffic on a fixed path is furniture; an
//  animal reads as alive because of WHEN it stops, what it looks at, and how
//  far away it decides you are too close.
//
//  The brain is a small machine with a strict order of business. Every frame it
//  builds a picture of the world from circles - people, cars, other animals -
//  and then runs down a list of questions, taking the first one that answers
//  yes:
//
//      1. Is something about to hit me?        -> Dodge     (a car, one second out)
//      2. Is something dangerous too close?    -> Flee      (or take off)
//      3. Am I cornered and cross about it?    -> Threaten
//      4. Is there something I can catch?      -> Stalk / Chase
//      5. Am I exhausted?                      -> Rest
//      6. Am I hungry?                         -> Graze / Forage / Beg
//      7. Is my flock over there?              -> rejoin
//      8. Otherwise                            -> Wander, and be a bit idle
//
//  Three things do most of the work of making that look like an animal rather
//  than a list:
//
//  * FLIGHT INITIATION DISTANCE. Real animals do not flee at a fixed radius:
//    the distance is a species trait modified by how bold this individual is,
//    whether the thing is coming straight at them, how fast, whether they have
//    been startled recently, and whether their flock is already running. A roe
//    deer leaves at 26 metres and a town pigeon at 3, and that single number is
//    most of the difference between them.
//
//  * PANIC IS CONTAGIOUS. A frightened animal broadcasts, and the neighbours
//    of its own species take it. That is why one pigeon going up takes the
//    whole square with it, and it costs one line.
//
//  * NOBODY IS TOLD WHO ANYBODY IS. The decisions are made on mass, speed and
//    distance - huntsSpecies() is a mass comparison, threatOf() is a mass
//    ratio. Adding a fox to the species table makes cats afraid of it without
//    anybody writing the word fox in this file.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "Animal.h"
#include "Crowd.h"           // Obstacle - the blocks a body cannot walk through
#include "Pedestrian.h"      // VehicleSense - the same circles the crowd is given

namespace pm {

enum class AnimalAct : int {
    Idle = 0,   // standing about, looking around
    Wander,     // going somewhere for no particular reason
    Graze,      // head down, eating the ground
    Forage,     // working a patch of litter, pecking
    Watch,      // stopped, staring at what worries it
    Flee,       // going away, fast
    Dodge,      // a car is going to be here in a second
    Threaten,   // standing its ground, barking
    Stalk,      // low, slow, closing on something
    Chase,      // flat out after something
    Beg,        // sat in front of a person, hoping
    Follow,     // walking along with somebody
    Rest,       // lying down
    Takeoff,    // wings, going up
    Fly,        // in the air
    Land,       // coming down at a chosen spot
    Perch,      // sat on something high
    Count
};

const char* animalActName(AnimalAct a);

// One person, as far as an animal is concerned. `menace` is what the animal
// reads off them rather than what they are: somebody sprinting at you is a
// different thing from somebody walking past, whoever they are.
struct PersonSense {
    Vec3  pos;
    Vec3  vel;
    float radius = 0.35f;
    float menace = 0.0f;     // 0..1, raised by running, aiming, shouting
};

// One animal, as far as another animal is concerned.
struct AnimalSense {
    Vec3    pos;
    Vec3    vel;
    Species species = Species::Dog;
    float   mass = 1.0f;
    float   radius = 0.3f;
    float   fear = 0.0f;     // panic travels through this field
    bool    airborne = false;
    bool    alive = true;
};

// Everything outside one animal that it can perceive. Nothing in here is owned
// by the AI - they are all lists somebody else rebuilds every frame.
struct AnimalWorld {
    const std::vector<PersonSense>*  people  = nullptr;
    const std::vector<VehicleSense>* cars    = nullptr;
    const std::vector<Obstacle>*     blocks  = nullptr;   // also where a bird perches
    const std::vector<AnimalSense>*  animals = nullptr;

    // The ground, and the sea. Most animals will not go into water; a gull is
    // delighted to (waterShy).
    float (*height)(void* user, float x, float z) = nullptr;
    void*  heightUser = nullptr;
    float  waterY = -1.0e6f;
};

// The dice that make this individual different from the next one of its kind.
// Each is the species baseline nudged by up to +-0.25, so a bold cat and a shy
// cat are still both cats.
struct AnimalTraits {
    float boldness    = 0.5f;
    float sociability = 0.5f;
    float aggression  = 0.1f;
    float curiosity   = 0.4f;
    float appetite    = 0.4f;
    float energy      = 0.5f;   // how much of the day is spent moving at all
};

struct AnimalMind {
    AnimalTraits traits;
    AnimalAct    act = AnimalAct::Idle;
    float actTime = 0.0f;       // how long it has been doing this
    float hold    = 0.0f;       // ... and how long before it may reconsider

    Vec3  home;                 // the middle of its patch
    float range = 22.0f;        // and how far out it will go
    Vec3  goal;                 // where it is heading now
    bool  hasGoal = false;

    int   target = -1;          // the animal being chased, or -1
    int   threatAnimal = -1;    // the animal it is running from
    int   threatPerson = -1;
    Vec3  threatPos;            // ... wherever the threat is, whoever it is
    bool  hasThreat = false;

    float fear = 0.0f;          // 0..1
    float alert = 0.0f;
    float hunger = 0.35f;
    float content = 0.0f;       // a fed, unbothered animal is a relaxed one
    float startle = 0.0f;       // a bang: decays over a few seconds
    float boredom = 0.0f;

    // Birds
    float perchY = 0.0f;        // the surface it is sitting on
    bool  perched = false;
    float altWish = 0.0f;
    float airTime = 0.0f;

    float callTimer = 0.0f;     // seconds to the next bark / caw - for audio later
    bool  called = false;       // it called THIS frame
    uint32_t rng = 1u;
};

// Roll one individual out of its species.
void animalRoll(AnimalMind& m, const AnimalSpec& sp, uint32_t& rng);
// Put it somewhere and give it a patch to live in.
void animalStart(AnimalMind& m, const Vec3& home, float range);

// One animal, one frame. `self` is its own index in world.animals, so it can
// skip itself without the AI ever being handed a pointer to its own body.
void animalThink(AnimalMind& m, const AnimalBody& b, const AnimalWorld& w,
                 int self, float dt, AnimalDrive& out);

// A bang, a crash, a shot: everything within `radius` of `at` is frightened by
// `strength`. This is how the rest of the game talks to the animals.
void animalStartle(AnimalMind& m, const AnimalBody& b, const Vec3& at,
                   float radius, float strength);

} // namespace pm
