// =============================================================================
//  AnimalMesh.h - procedural geometry for an animal, lofted over its own rig.
//
//  Same idea as the character body next door in MeshBuilder: there is no model
//  file, the mesh is a set of tubes run along the bones of the bind pose and
//  weighted to them. Because the rig is built from proportions, this one
//  function draws a rat and a deer - and a gull, whose front limbs happen to
//  be flat.
//
//  The mesh belongs to the SPECIES, not to the animal: it is built once from
//  the reference rig and every individual is skinned onto it at its own size,
//  exactly as one body mesh covers every height in the crowd.
// =============================================================================
#pragma once
#include "MeshBuilder.h"
#include "../anim/AnimalRig.h"

namespace pm {

// What one species looks like. Kept separate from the species table so the
// renderer does not have to know what a species IS.
struct AnimalLook {
    Vec3  coatA = Vec3(0.42f, 0.34f, 0.26f);   // back and flanks
    Vec3  coatB = Vec3(0.24f, 0.19f, 0.15f);   // legs, muzzle, points
    Vec3  belly = Vec3(0.72f, 0.68f, 0.62f);
    float hornLength = 0.0f;                    // metres, 0 = hornless
    float fluff = 0.12f;                        // how far the coat stands off the bones
    float roughness = 0.82f;                    // fur is not shiny
    bool  feathered = false;                    // wings and a fanned tail
};

// Build the mesh of one species over its bind pose.
void buildAnimalMesh(const AnimalRig& rig, const AnimalLook& look, SkinMeshData& out);

} // namespace pm
