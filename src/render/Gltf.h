// =============================================================================
//  Gltf.h - glTF 2.0 import, static geometry.
//
//  Scope, stated plainly: MESHES, not characters. The engine animates on its
//  own 26 bone rig and every pose in it is computed, not played back, so an
//  imported skeleton would have to be retargeted onto that rig before a single
//  step could be taken. That is a stage of its own. What this does load is
//  everything that does not move by itself - props, vehicles, buildings,
//  scenery - which is what an engine with no asset pipeline is actually short
//  of.
//
//  Handles .gltf with an external .bin, .gltf with a base64 data: buffer, and
//  binary .glb.
//
//  Coordinates: glTF is right handed, Y up, -Z forward. This engine is LEFT
//  handed, Y up, +Z forward. So every imported position and normal has its Z
//  negated and every triangle has its winding reversed - do one without the
//  other and the model arrives inside out.
// =============================================================================
#pragma once
#include "Renderer.h"
#include "Png.h"
#include <string>
#include <vector>

namespace pm {

struct GltfPart {
    std::vector<SimpleVertex> verts;
    std::vector<uint32_t>     idx;
    Material                  material;
    std::string               name;
};

struct GltfModel {
    std::vector<GltfPart> parts;
    Vec3 boundsMin = Vec3(0, 0, 0);
    Vec3 boundsMax = Vec3(0, 0, 0);

    bool   empty() const { return parts.empty(); }
    size_t triangleCount() const;
    size_t vertexCount() const;
    Vec3   size() const { return boundsMax - boundsMin; }
};

// Loads every triangle primitive in the file's default scene, with each node's
// world transform already baked into the vertices. On failure `error` says why
// and the model comes back empty.
bool loadGltf(const std::string& path, GltfModel& out, std::string& error);

// Writes a single mesh out as a .gltf plus its .bin. It exists so the importer
// has something real to be tested against without shipping a binary fixture,
// and it is independently useful for taking the procedural geometry into a
// modelling tool.
bool saveGltf(const std::string& path, const std::vector<SimpleVertex>& verts,
              const std::vector<uint32_t>& idx, std::string& error);

// The same for several parts, each with its own material - one mesh, one
// primitive per part. Written because a single untextured blob cannot test
// the one thing an importer most needs testing on, which is whether the
// material of primitive 3 ends up on primitive 3.
bool saveGltf(const std::string& path, const std::vector<GltfPart>& parts,
              std::string& error);


// ---------------------------------------------------------------------------
// Skinned import: a character, rather than a prop.
//
// This is the piece that lets a model somebody else made walk around in here.
// The mesh brings its own skeleton, and this engine computes every pose on its
// OWN 26 bone rig, so the two have to be married: see anim/Retarget.h
// (`retargetToRig`, `foreignSkinningMatrices`, `mapJointsToHuman`).
//
// Handedness applies to the skeleton too and is easy to get half right. glTF is
// right handed; every position, every normal AND every joint matrix has to be
// converted, the last by conjugating with diag(1,1,-1). Convert the mesh and
// forget the matrices and the model arrives mirrored but posed correctly, which
// looks like an animation bug.
struct GltfJoint {
    std::string name;
    int   parent = -1;            // index into `joints`, -1 for a root
    Mat4  bindWorld;              // where this joint is in the bind pose
    Mat4  bindLocal;              // ... relative to its parent joint
    Mat4  inverseBind;            // from the skin, already converted
};

struct GltfSkinnedModel {
    std::vector<SkinVertex> verts;
    std::vector<uint32_t>   idx;
    std::vector<GltfJoint>  joints;
    Material                material;

    // The base colour image the material points at, already decoded. Empty when
    // the file has no texture or the format is one we cannot read.
    PngImage baseColor;
    PngImage normalMap;
    PngImage ormMap;

    Vec3 boundsMin = Vec3(0, 0, 0);
    Vec3 boundsMax = Vec3(0, 0, 0);

    bool  empty() const { return verts.empty() || joints.empty(); }
    Vec3  size()  const { return boundsMax - boundsMin; }
    float height() const { return boundsMax.y - boundsMin.y; }
};

// Loads the first skinned mesh in the file. Static-only files are rejected with
// a message rather than silently coming back empty - use loadGltf for those.
bool loadGltfSkinned(const std::string& path, GltfSkinnedModel& out, std::string& error);

} // namespace pm
