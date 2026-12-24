// =============================================================================
//  PropDef.h - a loose thing, described: what it is made of and how it holds
//  together.
//
//  A prop is PIECES and BONDS. A ball is one piece. A crate is six boards and
//  the nails between them; a fence bay is two posts bonded to the ground, two
//  rails and the pickets. While every bond holds, the prop is one rigid body
//  (or, bonded to the ground, part of the scenery, at no cost); when some
//  give, whatever is still joined goes on as one body and the rest as others.
//  A new prop is a new PropDef and nothing else.
//
//  Axes: +Y up, +Z forward, y = 0 is what the prop stands on.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"
#include "PhysMaterial.h"

namespace pm {

enum class PropShapeKind : uint8_t { Sphere, Capsule, Box, Hull };

struct PropShape {
    PropShapeKind kind = PropShapeKind::Box;
    Vec3  c;                                // centre, prop axes
    Quat  q = Quat::identity();
    Vec3  half = Vec3(0.1f, 0.1f, 0.1f);    // box; capsule: half.y = half length, along its Y
    float radius = 0.05f;                   // sphere, capsule
    std::vector<Vec3> points;               // hull: its corners, prop axes, around c
};

struct PropPiece {
    std::string name;                       // also the render part it carries
    std::vector<PropShape> shapes;          // one rigid thing, any number of convex shapes
    PhysMat material = PhysMat::Wood;
    float   mass = 0.0f;                    // kg; 0 = volume times density
};

struct PropBond {
    int   a = -1, b = -1;                   // pieces; b = -1 is the ground
    Vec3  at, normal = Vec3(0, 1, 0);       // where and which way it faces, from b into a
    float area = 0.01f;                     // m^2
    float tension = 0.0f;                   // N it holds pulled apart; 0 = from the material and area
    float shear = 0.0f;                     // N across; 0 = the same way
};

struct PropDef {
    std::string name;
    std::vector<PropPiece> pieces;
    std::vector<PropBond>  bonds;
    float hollow = 0.0f;                    // share of its outside volume that is air inside: how it floats
    float leak = 0.0f;                      // m^2 of gaps the water gets in by; 0 = that air stays in
};

} // namespace pm
