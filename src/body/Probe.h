// ============================================================================
//  Probe.h - a ray for the body: what is under a hand, a foot or a hip.
//
//  A part of a body often starts a little inside the thing it lies on.
//  StaticWorld::raycast then says only that it did: depth is 1 and the normal
//  looks back along the ray, so a stair tread seen from inside reads as a wall.
//  Here such a start gets the real depth in metres and the way out of the
//  thing; every other hit is the ray's own.
// ============================================================================
#pragma once
#include "../phys/Static.h"

namespace pm {

inline bool probeWorld(const StaticWorld& w, const Vec3& from, const Vec3& to, SurfaceHit& out) {
    if (!w.raycast(from, to, out)) return false;
    if (out.depth <= 0.0f) return true;
    SurfaceHit in;
    const bool is = out.shape < 0 ? w.sphereVsGround(out.point, 0.0f, 0.0f, in)
                                  : w.sphereVs(out.shape, out.point, 0.0f, 0.0f, in);
    if (is) { out.normal = in.normal; out.depth = in.depth; }
    return true;
}

} // namespace pm
