// =============================================================================
//  Blast.h - an explosion as loose things feel it: a shove.
//
//  The charge is given as so many kilograms of TNT, and at each patch of a
//  thing's surface that faces it the wave leaves an impulse per square metre
//  that depends on the distance alone. Everything else is geometry:
//
//    how much of a thing faces the charge says how hard it is shoved, and its
//    weight how fast it goes: a sheet of plywood flies, a safe stays;
//    a patch is pushed along its own inside, not away from the charge, and
//    where the patches do not balance about the middle the thing spins;
//    a patch that cannot see the charge gets what comes round the edge of
//    whatever is in between: little close behind it, more further off.
//
//  The wave is over in a few milliseconds, less than a step, so it is one
//  change of speed. What it does to a thing besides throwing it (cracks,
//  dents) is for whoever knows what it is made of: BlastHit has the pressure
//  and the impulse per area to go by.
// =============================================================================
#pragma once
#include <vector>
#include "Prop.h"

namespace pm {

struct Blast {
    Vec3  at;
    float tnt = 1.0f;               // kg: a hand grenade 0.2, a gas bottle 1 to 3
    // Close by, a fireball is no smooth ball: it comes in tongues, a fifth
    // stronger here and weaker there. That is why a row of crates does not
    // fly off in a row. 0 = the textbook.
    float rough = 0.25f;
};

// In the open, square on to it, `r` metres off.
struct BlastAt {
    float pressure = 0.0f;          // Pa over the air's own, in the passing wave
    float impulse = 0.0f;           // Pa s left on something a metre or so big that faces it
};
BlastAt blastAt(float tnt, float r);

// What one body gets of it.
struct BlastLoad {
    Vec3  impulse;                  // N s
    Vec3  turn;                     // N m s about its middle
    float pressure = 0.0f;          // Pa, the most any patch of it met
    float perArea = 0.0f;           // Pa s, the most
    float open = 0.0f;              // share of what faces the charge that sees it, 0..1
};
// Any body, in the world or not (a person: a capsule at their place). `self`
// is its number if it is in the world, so that it does not hide itself.
BlastLoad blastLoad(const PhysWorld& world, const Blast& blast, const RigidBody& b, int self = -1);

struct BlastHit {
    PropHandle prop;
    BlastLoad  load;
};
// Shoves every prop it reaches and says what each got (`out` may be null).
// Returns how many. One call for a bang, not one a step.
int blastProps(PropWorld& props, const Blast& blast, std::vector<BlastHit>* out = nullptr);

} // namespace pm
