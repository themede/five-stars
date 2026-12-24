// =============================================================================
//  BodyShape.h - the body as something that can be touched.
//
//  The crowd keeps people apart as upright cylinders. That is the right tool
//  for a street of them and the wrong one for two who meet: a cylinder is 30 cm
//  of air in front of a chest and nothing at all where an arm swings. This is
//  the same person as sixteen capsules on the bones of the FINISHED pose, so
//  "do they touch, where, how deep" is asked of what is drawn.
//
//  No state and no allocation: a shape is filled from a pose, compared, thrown
//  away. Cylinders stay as the broad phase; only pairs closer than an arm's
//  length need shapes.
// =============================================================================
#pragma once
#include "../body/BodyTypes.h"

namespace pm {

struct TouchCap { Vec3 a, b; float r = 0.0f; };

struct BodyShape {
    TouchCap cap[kPartCount];               // by Part
    Vec3  lo, hi;                           // box round all of them
    const TouchCap& at(Part p) const { return cap[(int)p]; }
};

// World transforms of the pose must be valid. Works standing, falling, lying.
void shapeFromPose(const HumanRig& rig, const Pose& pose, BodyShape& out);

// One place where two bodies meet. `normal` points from B into A: moving A
// along it by `depth` parts them. depth < 0 is a gap.
struct TouchContact {
    Part  a = Part::Chest, b = Part::Chest;
    Vec3  point, normal;
    float depth = 0.0f;
};

// Two capsules on their own (the parts in the answer mean nothing).
TouchContact touchCaps(const TouchCap& a, const TouchCap& b);
// Every pair of parts deeper than -margin, deepest first. Returns how many.
int touchBodies(const BodyShape& a, const BodyShape& b, float margin,
                TouchContact* out, int max);
// The closest pair, touching or not.
TouchContact nearestTouch(const BodyShape& a, const BodyShape& b);

// A ball (a fist, a knee) against a body: the closest part.
TouchContact touchBall(const BodyShape& b, const Vec3& centre, float radius);
// The ball moving from `from` to `to` in one frame: the first moment it meets
// skin, t in 0..1. False when it does not. A fist covers 12 cm in a frame at
// 60 Hz, so asking only where it ended up is how it goes through a head.
bool sweepBall(const BodyShape& b, const Vec3& from, const Vec3& to, float radius,
               float& t, TouchContact& at);

} // namespace pm
