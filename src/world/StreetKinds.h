// =============================================================================
//  StreetKinds.h - the things on the streets that a car knocks down.
//
//  A thing is known by where its foot stands: that is the same after a rebuild
//  or a loaded game, and whoever draws it, lights it or collides with it can say
//  so without a number handed round. What one is made of, and what holds it, is
//  streetDef() (docs/physics/STREET.md, section 3).
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

struct PropDef;

enum class StreetKind : uint8_t { Signal = 0, Hydrant, Bin, Lamp, Lantern, Cone, Barrier, Count };

struct StreetThing {
    StreetKind kind = StreetKind::Bin;
    Vec3  foot;
    float yaw = 0.0f;              // its +z, the way it faces
    float high = 1.0f;             // lamps: how high the light hangs
};

const char* streetName(StreetKind k);
StreetKind  streetKindOf(const char* name);          // Count: no such
// The upper part of a post, which can come off by itself, begins here. 0: one piece.
float   streetSplit(const StreetThing& t);
PropDef streetDef(const StreetThing& t);
// Two feet are the same foot.
inline bool sameFoot(const Vec3& a, const Vec3& b) { return std::fabs(a.x - b.x) < 0.04f && std::fabs(a.z - b.z) < 0.04f; }

} // namespace pm
