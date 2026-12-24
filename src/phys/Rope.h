// =============================================================================
//  Rope.h - a rope that is there: it hangs, lies on things, gets stepped on,
//  holds what is tied to it and parts when it is too much.
//
//  A row of short capsules (ordinary RigidBody, so they touch everything
//  bodies touch), joined end to end. The joints are solved together, end to
//  end (Constraint.cpp), so what hangs on it can weigh a thousand times more
//  than a link. What it is made of and how thick it is says the rest: weight,
//  give, stiffness, strength.
//
//  Its ends are tied to the world, to a body, or to nothing. What it is tied
//  to stays a separate thing: the rope lies on the crate it lifts, and two
//  crates on one rope hit each other. It passes through itself.
//
//  For a rope nobody can reach - a wire between poles - ropeCurve alone gives
//  the shape for nothing. For one that only has to hold - a tow line, a crane
//  cable that winds in - see jointRope and jointWinch in Constraint.h.
// =============================================================================
#pragma once
#include <vector>
#include "Rigid.h"

namespace pm {

enum class RopeKind : uint8_t { Rope, Cable, Chain, Wire };   // hemp or nylon, steel, links, flex

struct RopeSpec {
    float radius = 0.006f;      // m, to touch and to draw; a chain's is its links' half width
    float mass = 0.1f;          // kg per metre
    float stretch = 8.0e4f;     // N that would pull it out to twice its length (E A)
    float bend = 0.02f;         // N m^2, stiffness against bending (E I)
    float strength = 1.0e4f;    // N it parts at, 0 = never
    float friction = 0.5f;
    float settle = 0.002f;      // s: the damping of its stretch, as a time (c = k * settle)
    float link = 0.15f;         // m, about how long a piece of it stays straight
    uint8_t material = 0;       // PhysMat
};

// From the diameter (of the wire, for a chain) in metres.
RopeSpec ropeSpec(RopeKind kind, float diameter);

struct RopeEnd {
    Vec3 at;                    // world
    int  body = -1;             // tied to this body, or (-1) to the world
    bool tied = true;           // false: a loose end
};

struct Rope {
    RopeSpec spec;
    float length = 0.0f;
    std::vector<int> body;      // its pieces, from end a
    std::vector<int> joint;     // one before each piece and one after the last; -1 at a loose end
    std::vector<int> knot;      // the second one where something is tied in: it holds the piece after
    std::vector<float> along;   // m from end a to each of those
};

// A rope of `length` between two ends, hanging as it would (0: just taut).
Rope makeRope(RigidSet& rs, const RopeSpec& spec, const RopeEnd& a, const RopeEnd& b, float length = 0.0f);
// The same laid along a path, its ends at the path's: over a beam, in a heap.
Rope makeRopeAlong(RigidSet& rs, const RopeSpec& spec, const std::vector<Vec3>& path, const RopeEnd& a, const RopeEnd& b);
// Ties a body, standing where it is, into the rope `at` metres from end a: a
// lantern on a line, a plank of a bridge, a hand that takes hold. It is
// carried as the ends are, whatever it weighs, and holds on until untied. The
// knot goes between the two nearest pieces: which joint of the rope that is
// comes back, or -1: a rope of one piece has none, and a knot takes one body.
int tieRope(RigidSet& rs, Rope& rope, float at, int body);
// To take the body out of the world, untie it first: the rope would part there.
void untieRope(RigidSet& rs, Rope& rope, int knot);
void removeRope(RigidSet& rs, Rope& rope);
// Cuts it `at` metres from end a.
void cutRope(RigidSet& rs, Rope& rope, float at);
// N, at its most loaded point.
float ropeTension(const RigidSet& rs, const Rope& rope);

// Where it is, for drawing: the points between its pieces from end to end.
// `starts` has the index each part begins at: one, or more once it is cut.
void ropePoints(const RigidSet& rs, const Rope& rope, std::vector<Vec3>& points, std::vector<int>& starts);

// The curve a rope of this length hangs in between two points: n + 1 points,
// evenly spaced along it.
void ropeCurve(const Vec3& a, const Vec3& b, float length, int n, std::vector<Vec3>& out);

} // namespace pm
