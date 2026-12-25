// =============================================================================
//  CrashDoor.h - what a hand and a foot need of a front door, read off a
//  vehicle's description. Body space, the door shut.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include "CarBody.h"
#include "../vehicle/VehicleDef.h"

namespace pm {

// The door beside the wheel, or beside the seat next to it: a van has others.
inline int frontDoorPart(const VehicleDef& def, bool left) {
    const int wheel = def.firstOf(PartKind::SteerWheel);
    const float at = wheel < 0 ? 0.0f : def.parts[(size_t)wheel].center.z;
    int best = -1;
    float gap = 1.3f;
    for (size_t i = 0; i < def.parts.size(); ++i) {
        const PartDef& p = def.parts[i];
        if (p.kind != PartKind::Door || p.side != (left ? -1 : 1)) continue;
        const float d = std::fabs(p.center.z - at);
        if (d < gap) { gap = d; best = (int)i; }
    }
    return best;
}

// False: this vehicle has no door there that turns on a hinge.
inline bool frontDoor(const VehicleDef& def, bool left, CarBody::CityDoor& out, Vec3& hinge, Vec3& axis, float& open) {
    const int p = frontDoorPart(def, left);
    if (p < 0) return false;
    const PartDef& door = def.parts[(size_t)p];
    if (door.joint.at.empty() || std::fabs(door.joint.axis.y) < 0.5f) return false;
    hinge = Vec3();
    for (const Vec3& a : door.joint.at) hinge += a / (float)door.joint.at.size();
    hinge = def.toBody(hinge);
    axis = door.joint.axis;
    open = std::fabs(door.joint.open);
    const float side = left ? -1.0f : 1.0f;
    const Vec3 c = def.toBody(door.center), h = door.half;
    out = CarBody::CityDoor();
    out.hingeZ = hinge.z;
    out.rearZ = c.z - h.z;
    out.grip = Vec3(c.x + side * (h.x + 0.02f), c.y + 0.55f * h.y, out.rearZ + 0.16f);
    // A cab's handle can be over one's head: its lower edge then.
    out.grip.y = std::min(out.grip.y, 1.70f - def.totalCg().y);
    out.pull = Vec3(c.x - side * (h.x + 0.03f), c.y + 0.30f * h.y, c.z - 0.10f);
    out.sill = Vec3(c.x, c.y - h.y, c.z);
    const int seat = def.firstOf(PartKind::Seat, left ? -1 : 1), cell = def.firstOf(PartKind::Cabin);
    out.floorY = seat < 0 ? out.sill.y - 0.03f : def.toBody(def.parts[(size_t)seat].center).y - def.parts[(size_t)seat].half.y;
    const Vec3 cab = cell < 0 ? Vec3() : def.toBody(def.parts[(size_t)cell].center), half = cell < 0 ? Vec3() : def.parts[(size_t)cell].half;
    out.roofY = cell < 0 ? def.height - def.totalCg().y : cab.y + half.y - 0.06f;
    out.roofX = std::max(half.x, std::fabs(c.x)) - 0.17f;
    return true;
}

} // namespace pm
