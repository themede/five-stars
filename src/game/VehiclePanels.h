// =============================================================================
//  VehiclePanels.h - what a part of a VehicleDef looks like before anyone has
//  made a model for it.
//
//  Made from the def alone: the part's box, its kind, and what it has to leave
//  room for - a cab's side has the openings its doors and windows fill, an arch
//  over each wheel, a slope where the windscreen lies. So a new vehicle can be
//  looked at the moment its text file passes the check, and a model put in one
//  slot meets plain neighbours that fit it.
//
//  Built for judging structure, not for beauty: one silhouette per class.
// =============================================================================
#pragma once
#include <vector>
#include "../render/MeshBuilder.h"
#include "../vehicle/VehicleDef.h"

namespace pm {

enum class ShellLook : uint8_t { Paint = 0, Trim, Metal, Glass, Rubber, Lens, Cloth, Count };

struct PanelMesh {
    ShellLook look = ShellLook::Paint;
    SimpleMeshData mesh;                  // colours are in the vertices
};

// One part, in the def's axes, wound to its normals.
std::vector<PanelMesh> plainPart(const VehicleDef& d, int part, const Vec3& paint);
// One wheel station, in its slot's axes (+X its outside).
std::vector<PanelMesh> plainWheel(const VehicleDef& d, int station);

// Nothing on a panel of this vehicle that can fold has a longer straight run:
// as far apart as the bays of its frame.
float panelCell(const VehicleDef& d);

// The track of a rolling door: where what is at height `y` on a door as high as
// need be would be, def's axes. Straight up to the shut door's top, round a
// bend, then level and ahead under the roof.
constexpr float kRollBend = 0.15f;
Vec3 rollTrack(const PartDef& door, float y);

// The colour such a vehicle is usually in.
Vec3 usualPaint(const VehicleDef& d);

} // namespace pm
