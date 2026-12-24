// =============================================================================
//  SkinDent.h - where a car's sheet metal was rubbed and pressed in.
//
//  A door has half a dozen lattice nodes: they say how far the door went in,
//  not that a post drew a groove along it. Contact keeps that apart
//  (CarHybrid::dents, only ever added to until repair): strips of the car as
//  built, each pressed in like the side of a flat bowl. pressSkin() puts one
//  into a mesh as built, before the lattice carries it (SkinBind.h). The same
//  strips are where the paint is gone: `work` over the length says how badly.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "../core/Math.h"

namespace pm {

struct SkinDent {
    Vec3  a, b;             // from, to: car space as built; the same for a single dab
    Vec3  in;               // unit, into the car
    float depth = 0.0f;     // m
    float wide = 0.1f;      // m from its middle to where it is no deeper than the skin was
    float work = 0.0f;      // J of friction along it
    int   part = -1;        // index into VehicleDef::parts
};

// True if it moved anything.
template <class V>
bool pressSkin(std::vector<V>& verts, const SkinDent& d) {
    const Vec3 ab = d.b - d.a;
    const float l2 = lengthSq(ab), over = 1.0f / (d.wide * d.wide), far2 = 9.0f * d.wide * d.wide;
    bool any = false;
    for (V& v : verts) {
        const Vec3 p = v.pos - d.a;
        const float s = l2 > 1.0e-8f ? clampf(dot(p, ab) / l2, 0.0f, 1.0f) : 0.0f;
        const Vec3 r = p - ab * s;
        const float h = -dot(r, d.in), t2 = lengthSq(r) - h * h;
        if (t2 > far2) continue;
        // Whatever stands out past the bowl goes back to it, and what faces
        // away - the lining - to just behind it, or it would show through.
        // What stands far out is something else (a mirror).
        const float bowl = std::max(d.depth, 0.01f) * (t2 * over - 1.0f);
        const float most = dot(v.nrm, d.in) > -0.2f ? bowl - 0.02f : bowl;
        if (h <= most || h > most + 0.15f) continue;
        v.pos += d.in * (h - most);
        any = true;
    }
    return any;
}

} // namespace pm
