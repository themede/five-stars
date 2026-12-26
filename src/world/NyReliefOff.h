// =============================================================================
//  NyReliefOff.h - keeps street life that only knows level ground off the hills.
//
//  Goes when stage 2 of docs/city/RELIEF.md is done. False everywhere with relief off.
// =============================================================================
#pragma once
#include <algorithm>
#include "NyRelief.h"

namespace pm {

// Is any of a box, seen from above, on raised ground or within `around` of it?
inline bool raisedIn(float x0, float z0, float x1, float z1, float around = 3.0f) {
    if (!NyRelief::on()) return false;
    x0 = std::max(x0, NyRelief::kX0 - around); x1 = std::min(x1, NyRelief::kX1 + around);
    z0 = std::max(z0, NyRelief::kZ0 - around); z1 = std::min(z1, NyRelief::kZ1 + around);
    if (x0 > x1 || z0 > z1) return false;
    const int nx = 1 + (int)((x1 - x0) / 4.0f), nz = 1 + (int)((z1 - z0) / 4.0f);
    for (int i = 0; i <= nx; ++i) for (int k = 0; k <= nz; ++k)
        if (NyRelief::raised(x0 + (x1 - x0) * (float)i / (float)nx, z0 + (z1 - z0) * (float)k / (float)nz, around)) return true;
    return false;
}
inline bool raisedIn(const Vec3& lo, const Vec3& hi, float around = 3.0f) { return raisedIn(lo.x, lo.z, hi.x, hi.z, around); }
// Any of a straight way?
inline bool raisedOn(const Vec3& a, const Vec3& b, float around = 3.0f) {
    if (!NyRelief::on()) return false;
    const int n = 1 + (int)(lengthXZ(b - a) / 4.0f);
    for (int i = 0; i <= n; ++i) if (NyRelief::raised(lerp(a, b, (float)i / (float)n), around)) return true;
    return false;
}

} // namespace pm
