// QueensParkHill.h - the hill of graves: one rule for its shape, which the turf one sees,
// the boxes one stands on and everything that is set on it all follow.
#pragma once
#include "QueensParkKit.h"

namespace pm { namespace queenspart { namespace qpark {
// Level t (0 the foot, 1 the top) is two crossing boxes round a middle that wanders east.
// The turf is at 9t; the k-th step has the outline of the turf half a rise below its top,
// so a foot is never more than half a rise off the grass.
class Hill {
public:
    static constexpr float kHigh = 9.0f, kCross = .74f;
    static constexpr int   kSteps = 60;
    struct Level { float x, z, a, b; };
    static Level level(float t) { const float s = std::pow(1 - t, .92f); return { 2833.0f + 18.0f * t, 1081.0f - 1.0f * t, 9 + 110 * s,
        7 + 50 * s }; }
    float at(float x, float z) const;
    Vec3  on(float x, float z, float lift = 0) const { return Vec3(x, at(x, z) + lift, z); }
    Vec3  slope(float x, float z) const;                   // which way is out of the ground
    // Where a path stands that goes round at level t, by the angle from the west, southward first.
    static Vec3 round(float t, float a) { const Level l = level(t); return Vec3(l.x - .90f * l.a * std::cos(a), 0, l.z - .90f * l.b * std::sin(a)); }
    void draw(Grounds& g) const;
    void solids(NyDetail& d) const;
};
// QueensGravesStones.cpp
void monuments(Grounds& g, const Hill& hill);
void headstones(Grounds& g, const Hill& hill);
}}} // namespace pm::queenspart::qpark
