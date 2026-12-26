// LandHeight.h - how high dry land is, for those who must not know which city it is.
// Null means flat, which every place but New York is; NyRelief sets it (docs/city/RELIEF.md).
#pragma once
#include "../core/Math.h"

namespace pm {
struct Land {
    using Fn = float (*)(float x, float z);
    static inline Fn street = nullptr;         // the open ground: roads, pavements
    static inline Fn floor = nullptr;          // what is underfoot: as street, but level inside a house

    // All raised ground lies inside this and under `top`: who marches a ray asks only here.
    static inline float x0 = 0.0f, z0 = 0.0f, x1 = 0.0f, z1 = 0.0f, top = 0.0f;

    static float streetAt(float x, float z) { return street ? street(x, z) : 0.0f; }
    static float floorAt(float x, float z) { return floor ? floor(x, z) : 0.0f; }
    // A real place put back on the flat plan, for what is laid out there and lifted afterwards.
    static Vec3 plan(Vec3 p) { p.y -= streetAt(p.x, p.z); return p; }
    // How far a place is above its own ground: what tells a bridge from a hill.
    static float over(const Vec3& p) { return street ? p.y - street(p.x, p.z) : p.y; }
    // Rise per metre along a level direction.
    static float gradeAt(float x, float z, const Vec3& d) {
        constexpr float e = 0.25f;
        return street ? (street(x + d.x * e, z + d.z * e) - street(x - d.x * e, z - d.z * e)) / (2.0f * e) : 0.0f;
    }
};
} // namespace pm
