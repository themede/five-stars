// =============================================================================
//  CarAsset.h - a glTF car fitted onto a ChassisSpec.
//
//  The chassis is still the physics. The lofted CarBody mesh is the fallback
//  look. This is the third thing: a model from assets/cars, scaled so its
//  wheelbase sits on the same axles the springs already use, with the four
//  named wheels pulled off so they can spin with the live hubs.
//
//  Drop a .glb / .gltf in assets/cars. Sports looks for vx220.glb then
//  sports.glb. Wheel nodes can use Kenney names (wheel-front-left) or GTA
//  names (wheel_lf / wheel_rf / wheel_lr / wheel_rr). RPF/YFT from a GTA
//  add-on will not load - export glTF from Blender first.
// =============================================================================
#pragma once
#include <string>
#include "../render/MeshBuilder.h"
#include "../vehicle/Chassis.h"

namespace pm {

struct CarAsset {
    SimpleMeshData body;
    SimpleMeshData wheel[WheelCount];
    Vec3  wheelFit[WheelCount];     // rest centres, body space (CG origin)
    bool  hasWheels = false;
    bool  starterMesh = false;       // flat-window fleet, superseded by the city body

    bool valid() const { return !body.verts.empty() && !body.idx.empty(); }
};

const char* carAssetFileName(CarKind k);
std::string carAssetPath(CarKind k, const std::string& assetRoot);

// Loads `path`, orients it +Z forward / +X right, and fits it onto `spec`.
// Vertex colours come from the file's colormap (baked at import).
bool loadCarAsset(const std::string& path, const ChassisSpec& spec,
                  CarAsset& out, std::string& error);

} // namespace pm
