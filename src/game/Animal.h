// =============================================================================
//  Animal.h - what a species IS, and how one animal moves.
//
//  The town already had people in it. This is everything else that is alive:
//  dogs and cats on the pavements, rats along the kerbs, pigeons and gulls and
//  crows over the roofs, and goats and deer out where the asphalt stops.
//
//  Three files make an animal, split the same way a person is:
//
//      Animal.*    the species table, the body, and the motion integrator
//      AnimalAI.*  the brain - what it wants and what it is frightened of
//      Wildlife.*  the population: spawning, streaming, and the world contract
//
//  A species is a row of numbers, not a class. Everything an animal does is
//  read out of that row and out of the bones built from it - speeds, the gap
//  it keeps from a person, how far it can see, what it eats and what eats it.
//  Adding an animal means adding a row.
//
//  The motion integrator is deliberately NOT game/Character: that controller is
//  a pair of legs on a plane, and half of these animals have wings. This one
//  runs the same momentum model on the ground and then keeps going upwards -
//  a bird banks into its turns, trades height for speed and stalls if it tries
//  to climb too slowly, and none of that has anywhere to live in a walker.
// =============================================================================
#pragma once
#include <cstdint>
#include "../anim/AnimalRig.h"
#include "../anim/AnimalGait.h"

namespace pm {

enum class Species : int {
    Dog = 0, Cat, Rat, Goat, Deer, Pigeon, Seagull, Crow, Count
};

// Where a species belongs when the world is populated. An animal will leave
// its habitat - that is most of what makes one interesting - but this is where
// it is put down and where it goes home to.
enum class Habitat : int { Street = 0, Yard, Field, Shore, Roof };

struct AnimalSpec {
    const char* name   = "animal";
    const char* group  = "mammal";    // what it is, for a readout

    AnimalProportions body;
    AnimalGaitCfg     gait;

    float mass       = 20.0f;     // kg
    float walkSpeed  = 1.0f;      // m/s - the three speeds the brain asks for
    float trotSpeed  = 3.0f;
    float runSpeed   = 9.0f;
    float turnRate   = 4.0f;      // rad/s at a standstill
    float accel      = 8.0f;      // m/s^2 on the ground
    float stamina    = 18.0f;     // seconds of flat out running
    float recovery   = 0.12f;     // stamina recovered per second at rest, as a fraction

    // --- senses ---
    float sight      = 30.0f;     // metres
    float hearing    = 45.0f;
    float alertDist  = 14.0f;     // starts watching a person at this range
    float fleeDist   = 7.0f;      // ... and leaves at this one (flight initiation distance)
    float personalSpace = 0.8f;   // how close another animal may come

    // --- temperament, 0..1 baselines that the individual varies around ---
    float boldness    = 0.5f;     // small = flees early and far
    float sociability = 0.5f;     // flocks, packs, and puts up with a crowd
    float aggression  = 0.1f;     // will threaten or bite rather than run
    float curiosity   = 0.4f;     // comes to look at things
    float appetite    = 0.4f;     // how much of the day is spent eating

    // --- ecology ---
    bool  flies     = false;
    bool  grazes    = false;      // head down at the grass
    bool  scavenges = false;      // follows people, works bins and litter
    float huntsMass = 0.0f;       // hunts anything lighter than this, 0 = never
    float cruiseAlt = 0.0f;       // metres above ground in level flight
    float flySpeed  = 12.0f;      // cruising airspeed
    float flyMax    = 18.0f;      // ... and flat out, fleeing
    float flyClimb  = 3.5f;       // best climb rate, m/s
    float waterShy  = 1.0f;       // 1 = stays out of the sea, 0 = swims happily
    Habitat habitat = Habitat::Street;

    int   groupMin = 1, groupMax = 1;   // how many arrive together
    float sizeVar  = 0.10f;             // individual spread around the reference

    // --- looks ---
    Vec3  coatA = Vec3(0.42f, 0.34f, 0.26f);
    Vec3  coatB = Vec3(0.24f, 0.19f, 0.15f);
    Vec3  belly = Vec3(0.72f, 0.68f, 0.62f);
    float hornLength = 0.0f;      // goats and deer
    float furFluff   = 0.12f;     // how much the mesh is padded out over the bones
};

const AnimalSpec& animalSpec(Species s);
const char* speciesName(Species s);

// Does A hunt B? Predators take what they can carry: a cat will chase a rat
// and not a deer, and the number that decides it is mass, not a species list.
bool  huntsSpecies(Species a, Species b);
// How frightened B should be of A, 0..1. This is what makes a dog clear a
// street of pigeons without anyone writing "dog scares pigeons" anywhere.
float threatOf(Species predator, Species prey);

// ---------------------------------------------------------------------------
//  What the brain asks the body for. The same shape as PedDrive next door: a
//  direction and a gear, plus the two things only a flier needs.
// ---------------------------------------------------------------------------
struct AnimalDrive {
    Vec3  desired;              // world direction, zero = stand still
    int   gear = 0;             // 0 walk, 1 trot, 2 run
    bool  wantAir = false;      // take off / stay up
    float climbWish = 0.0f;     // m/s the flier is asking for
    bool  hasLook = false;
    Vec3  lookAt;

    // What the body should LOOK like it is feeling. The brain writes it here
    // and the gait reads it off the state - ears, tail, head carriage and how
    // low the body is carried are the whole of how a player reads an animal
    // from the other side of a street.
    float fear = 0.0f, alert = 0.0f, happy = 0.0f, crouch = 0.0f;
    bool  feeding = false, lying = false;
};

// One animal: a body, a rig built at its own size, a gait and a pose. The mind
// lives in AnimalAI.h and is glued on in Wildlife.h - this struct is what a
// renderer and a physics pass need and nothing more.
struct AnimalBody {
    Species  species = Species::Dog;
    AnimalRig  rig;
    AnimalGait gait;
    Pose       pose;
    std::vector<Mat4> bones;
    AnimalState st;             // position, mood, everything the gait reads

    float size   = 1.0f;        // against the species reference
    float mass   = 20.0f;
    float radius = 0.30f;       // body circle in XZ, for pushing things apart
    float health = 100.0f;
    float stamina = 1.0f;       // 1 = fresh
    int   entity = -1;          // id in the weapon world, -1 = not registered
    int   variant = 0;          // which coat mesh

    const AnimalSpec& spec() const { return animalSpec(species); }
    Vec3  pos() const { return st.pos; }
    // The height a car bumper or a fist meets this animal at.
    float bodyHeight() const { return rig.shoulderHeight * 0.75f; }

    void build(Species s, float sizeScale, uint32_t seed);
    // Call after this body has been copied or moved: the gait keeps a pointer
    // to the rig, and a copy leaves it pointing at the original.
    void rebind() { gait.setRig(&rig); }
    // Put the body somewhere and forget every step it had taken.
    void place(const Vec3& p, float yaw, float groundY);
    // The plane under the feet, and how much of it the pads can hold.
    // Same numbers the walker's shoes already use: without the normal
    // a beach is flat, and without the grip ice is dry dirt.
    void setGroundNormal(const Vec3& n);
    void setTraction(float t) { m_traction = clampf(t, 0.12f, 1.20f); }
    float traction() const { return m_traction; }
    // Metres into the crust. Same budget the shoes already use: a pad on
    // sand sits below the height field, a crate lid still wins as 0.
    void setSink(float s) { st.sink = clampf(s, 0.0f, 0.20f); }
    float sink() const { return st.sink; }
    // Air moving past the body, m/s. Same vector the shoes already read:
    // a headwind is work, a gale the pads cannot hold is a leftover.
    void setWind(const Vec3& airVel) { m_wind = Vec3(airVel.x, 0.0f, airVel.z); }
    const Vec3& wind() const { return m_wind; }
    // What the air sees. Shoulder times the body circle, then cut because
    // a deer is not a door. Cd lives at the call site, with the walker.
    float dragArea() const {
        return std::max(rig.shoulderHeight * radius * 1.20f, 0.02f);
    }
    // One frame of motion, then one frame of animation. Split because the
    // world has to settle every body against every other one in between.
    void move(const AnimalDrive& d, float dt);
    void animate(float dt, const Skeleton* meshBind, float meshScale);

private:
    Vec3 windAccel(const Vec3& vel) const;

    float m_traction = 1.0f;
    Vec3  m_wind;
};

} // namespace pm
