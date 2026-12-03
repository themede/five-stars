// mesh.h - skin weights and the one mesh file the forge writes.
//
// THE MESH FILE (.mesh, "PMSK" version 1). Little endian:
//   uint32 magic 'PMSK', version 1, sizeof(MeshVertex) = 60, level count L
//   then for each level 0..L-1, for each part (one per atlas, in atlas order):
//     uint32 vertexCount, indexCount; MeshVertex[vertexCount]; uint32[indexCount]
// Level 0 is the full mesh, 1 the mid one, 2 what the shadow maps see. Every
// piece of every level keeps the atlas rectangle level 0 was packed into, so
// all levels share the maps. MeshVertex is byte for byte the engine's
// SkinVertex (src/render/Renderer.h), so the game maps the file straight onto
// GPU buffers; a static mesh is the same file with every weight on bone 0.
#pragma once
#include "atlas.h"

// ---------------------------------------------------------------- weights ---
Wfn rigid(int bone);
// A chain of bones along y: bone k takes over from the ones before it around
// y_k over a blend of +-hw. `down`: the chain runs from the top down (limbs).
struct CJ { int bone; float y, hw; };
Wfn chain(std::vector<CJ> c, bool down);

// ------------------------------------------------------------------- file ---
struct MeshVertex {
    Vec3 pos, nrm, col;
    uint8_t bone[4], weight[4], mat[4];      // mat: roughness, metalness, occlusion, slice
    float uv[2];
    int8_t tan[4];                           // tangent, w = bitangent sign
};
static_assert(sizeof(MeshVertex) == 60, "MeshVertex must match the engine's SkinVertex");
const uint32_t kMeshMagic = 0x4B534D50u, kMeshVersion = 1u;

struct MeshPart { std::vector<MeshVertex> v; std::vector<uint32_t> ix; };
struct MeshFile { std::vector<std::vector<MeshPart>> lods; };      // [level][part]

// Flattens the pieces of one atlas into vertices and indices. Pieces smaller
// than minArea (W*H, m^2) are left out: buckles vanish from the shadow level.
void collectPart(int atlas, const std::vector<PieceRect>& rects, MeshPart& out, float minArea);
// Builds levels 0..2 by re-running `build` with LOD set (level 0 must already be
// built and baked) and writes the file. Logs one line per part.
// minArea: pieces smaller than this (W*H, m^2) leave the level. dist: metres the
// game switches to the level from (the soldier uses 9 and 30); the forge checks
// the silhouettes and picks the level of the 15 m shot with them.
struct LodSpec { float minArea[3] = {0, 6.0e-5f, 4.0e-4f}; float dist[3] = {0, 9, 30}; };
bool writeMeshLevels(const std::string& path, int parts, const std::function<void()>& build, const LodSpec& spec, FILE* log, const std::vector<std::string>& partNames);
// The version 1 header does not record the part count: the reader is told.
bool readMesh(const std::string& path, int parts, MeshFile& out, std::string& error);
