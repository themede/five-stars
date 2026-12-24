// =============================================================================
//  Constraint.h - making joints: ropes, rods, springs, sliders, doors,
//  pulleys, winches, gears, welds that give.
//
//  The joints themselves are RigidSet's (Rigid.h) and are solved in its loop;
//  these fill one in from what a level or a prop knows: two bodies and points
//  in the world, as they stand now. b < 0 is the world itself. What comes back
//  is the joint's number, for RigidSet::joint, wakeJoint and removeJoint.
//
//  Ropes, springs, pulleys and winches leave their two sides separate things
//  that hit each other. A slider, a hinge, a ball, a weld and a pair of gears
//  make them one group that does not, until it breaks.
//
//  A rope here is one row of the solver: no weight, no thickness, it cannot
//  lie on anything. The kind that can is Rope.h.
// =============================================================================
#pragma once
#include "Rigid.h"

namespace pm {

int jointBall(RigidSet& rs, int a, int b, const Vec3& at);
// The angle is a's turn about `axis` against b, 0 as it stands; lo and hi
// within -PI..PI, or left out: free.
int jointHinge(RigidSet& rs, int a, int b, const Vec3& at, const Vec3& axis, float lo = -PI, float hi = PI);
// The travel is a's along `axis` against b, 0 as it stands.
int jointSlider(RigidSet& rs, int a, int b, const Vec3& at, const Vec3& axis, float lo = -JointAxis::kFree,
                float hi = JointAxis::kFree);
// Welded, holding `force` N and `torque` N m; 0 = for ever.
int jointWeld(RigidSet& rs, int a, int b, const Vec3& at, float force = 0.0f, float torque = 0.0f);

// The distance between the two points: no further than `length` (a rope;
// 0 = as far as they are now), or exactly as it is (a rod).
int jointRope(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float length = 0.0f);
int jointRod(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb);
// A spring between the points, by how fast it swings what it holds (Hz and
// damping ratio, 1 = no swing), or by stiffness. rest < 0: as they are now.
int jointSpring(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float hertz, float zeta, float rest = -1.0f);
int jointSpringK(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float k, float c, float rest = -1.0f);

// One rope from a, up over the fixed point ga, across to gb and down to b.
// With ratio 2, b hangs in the bight: it moves half as far with twice the pull.
// b = -1: tied off at pb, and a is held by a rope that does not move.
int jointPulley(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, const Vec3& ga, const Vec3& gb,
                float ratio = 1.0f);
// A rope from a wound on a drum at pb; it stops with minLength still out. Set
// it going with jointMotor: speed < 0 winds in. What the motor cannot lift,
// the brake holds.
int jointWinch(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float maxForce, float minLength = 0.3f);
// Two hinges, or a hinge and a slider (a rack), moving together: joint ja's
// travel + ratio * jb's stays as it is, give or take `backlash` each way. Two
// wheels in mesh turn opposite ways: ratio = teeth b / teeth a.
int jointGear(RigidSet& rs, int ja, int jb, float ratio, float backlash = 0.0f);

// A motor on a hinge, slider, winch or pulley: at `speed` (rad/s, m/s), with
// `strength` at most (N m, N). Strength 0 switches it off; a winch then keeps
// the rope it has out.
void jointMotor(RigidSet& rs, int j, float speed, float strength);
// A spring to one place on a hinge or slider: a door that closes itself, a
// servo. `strength` is the most it pushes with.
void jointServo(RigidSet& rs, int j, float target, float hertz, float zeta, float strength = JointAxis::kFree);
// Dry friction: a door that stays where it is left.
void jointFriction(RigidSet& rs, int j, float friction);

// The two anchors in the world, for drawing. A pulley's fixed points are its
// joint's ga and gb.
Vec3 jointAnchorA(const RigidSet& rs, int j);
Vec3 jointAnchorB(const RigidSet& rs, int j);

} // namespace pm
