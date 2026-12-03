// =============================================================================
//  MeshBuilder.h - procedural geometry. No asset files are needed: the character
//  body is lofted directly over the bind-pose skeleton and skinned to it.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "Renderer.h"
#include "../anim/Skeleton.h"

namespace pm {

struct SkinMeshData {
    std::vector<SkinVertex> verts;
    std::vector<uint32_t>   idx;
};
struct SimpleMeshData {
    std::vector<SimpleVertex> verts;
    std::vector<uint32_t>     idx;
};

// Per-character colours. The body is one mesh, so a crowd needs one mesh per
// palette rather than a per-instance tint - a tint can only shade the whole
// person, it cannot give them a different shirt.
struct BodyPalette {
    Vec3 shirt     = Vec3(0.30f, 0.38f, 0.52f);
    Vec3 shirtDark = Vec3(0.24f, 0.30f, 0.42f);
    Vec3 skin      = Vec3(0.78f, 0.62f, 0.50f);
    Vec3 pants     = Vec3(0.28f, 0.28f, 0.31f);
    Vec3 pantsDark = Vec3(0.22f, 0.22f, 0.25f);
    Vec3 shoe      = Vec3(0.14f, 0.13f, 0.13f);
    Vec3 hair      = Vec3(0.26f, 0.19f, 0.14f);
};

// A small spread of looks, indexed by variant.
BodyPalette bodyPalette(int variant);

namespace MeshBuilder {

// Body lofted over the rig in bind pose, with automatic joint weighting.
void buildCharacter(const HumanRig& rig, SkinMeshData& out,
                    const BodyPalette& pal = BodyPalette());

// Terrain height, sampled while the ground mesh is built. Null = the flat plane
// the engine had before there was a sea to walk into.
using HeightFn = float (*)(void* user, float x, float z);

void buildGround(float halfSize, int divisions, const Vec3& color, SimpleMeshData& out,
                 HeightFn height = nullptr, void* user = nullptr);

// The sea surface: a camera-following grid whose spacing grows with distance.
// Flat here - shaders/water.hlsl displaces it.
void buildWaterGrid(float innerStep, int halfCells, float growth, SimpleMeshData& out);

void buildBox(const Vec3& halfExtents, const Vec3& color, SimpleMeshData& out);

} // namespace MeshBuilder
} // namespace pm
