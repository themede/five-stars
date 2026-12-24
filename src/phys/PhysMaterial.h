// =============================================================================
//  PhysMaterial.h - what things are made of, one table for all of it.
//
//  A crate is not "0.6 friction, 40 kg": it is planks, and its weight, its
//  grip, its bounce, the noise it makes and the way it breaks all follow from
//  that. Every shape in the physics world - static, rigid, a car's skin -
//  carries one of these as its `material` index; nothing else describes a
//  surface.
//
//  Two things touching: friction is the geometric mean of the two unless the
//  pair is an exception (ice is slippery under anything, rubber grips wood
//  better than a mean says); bounce is the livelier one's, less what a soft
//  floor keeps: a ball on grass comes back 0.6 as fast as off concrete, on
//  sand hardly at all.
//
//  The bounce in the table is a ball's. A box of the same stuff lands on one
//  corner after another and rattles the speed away: Prop.cpp takes that off
//  (propBounce), so the table keeps the number a handbook has.
// =============================================================================
#pragma once
#include <cstdint>

namespace pm {

enum class PhysMat : uint8_t {
    Default = 0,
    Asphalt, Concrete, Brick, Stone, Ceramic,
    Dirt, Sand, Grass, Snow, Ice,
    Wood, Plank, Chipboard, Cardboard, Paper,
    Steel, SheetSteel, Iron, Aluminium, Chain,
    Glass, TemperedGlass, Plastic, Rubber, Foam,
    Cloth, Flesh, Foliage, Count
};

// How it gives way once it does.
enum class BreakStyle : uint8_t {
    None = 0,       // it does not, or bends instead
    Splinter,       // long pieces along the grain
    Shatter,        // sharp plates running out from the blow
    Dice,           // the whole pane at once, into crumbs
    Crumble,        // blocks and dust
    Tear            // rips along a line and hangs
};

// Which family of sounds and puffs of dust it uses.
enum class MatSound : uint8_t { Soft = 0, Hard, Wood, Metal, SheetMetal, Glass, Plastic, Rubber, Cardboard, Flesh, Count };

struct PhysMaterial {
    const char* name;
    float density;          // kg/m^3 of the stuff itself, not of a hollow thing made of it
    float friction;         // sliding, against itself
    float restitution;      // bounce of a ball of it off something hard, 0..1
    float rolling;          // m, lever of the rolling resistance (RigidBody::rolling)
    float breakEnergy;      // J per m^2 of new crack
    float strength;         // Pa, tension at which a crack starts
    BreakStyle style;
    MatSound   sound;
};

const PhysMaterial& physMaterial(PhysMat m);
inline const PhysMaterial& physMaterial(uint8_t m) { return physMaterial((PhysMat)m); }
// -1 if there is no such name.
int physMaterialIndex(const char* name);

float physFriction(PhysMat a, PhysMat b);
float physRestitution(PhysMat a, PhysMat b);
// The share of a bounce a floor of this gives back: 1 = hard.
float physGive(PhysMat m);

} // namespace pm
