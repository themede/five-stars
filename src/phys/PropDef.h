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
//
//  The same description as text is `phys_break 1` (docs/physics/PLAN.md, 5.3;
//  every word of it in docs/physics/break.md): propRead, propWrite, propCheck.
//  The things the game has today are built in code, from the sizes of real
//  ones: propBuild("crate").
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
    bool    laminated = false;              // glass with a film in it: it cracks and stays in one sheet
};

struct PropBond {
    int   a = -1, b = -1;                   // pieces; b = -1 is the ground
    Vec3  at, normal = Vec3(0, 1, 0);       // where and which way it faces, from b into a
    float area = 0.01f;                     // m^2
    float tension = 0.0f;                   // N it holds pulled apart; 0 = from the material and area
    float shear = 0.0f;                     // N across; 0 = the same way
    float moment = 0.0f;                    // N m it holds bent; 0 = from the tension and the size of the patch
    float energy = 0.0f;                    // J it eats in giving way; 0 = from the material and area
    // Bent past its moment it turns like a hinge and goes on holding (nails,
    // a strap, a real hinge) instead of letting go at once (glue, mortar).
    bool  hangs = false;
};

struct PropDef {
    std::string name;
    std::vector<PropPiece> pieces;
    std::vector<PropBond>  bonds;
    float hollow = 0.0f;                    // share of its outside volume that is air inside: how it floats
    float leak = 0.0f;                      // m^2 of gaps the water gets in by; 0 = that air stays in
    // What it is collided with while every piece is still in place: one box
    // for a crate of thirty boards. Empty: the pieces' own shapes.
    std::vector<PropShape> shell;
};

// ---- weight -----------------------------------------------------------------
struct SolidMass {
    float mass = 0.0f;
    Vec3  com;
    Vec3  I, P;                             // about the com: xx yy zz, and the products xy xz yz (as tensor entries)
};
float    propShapeVolume(const PropShape& s);
SolidMass pieceMass(const PropPiece& p);
SolidMass massAdd(const SolidMass& a, const SolidMass& b);
// Turns the axes so that the products vanish: v_prop = rotate(q, v_principal).
void     massAxes(const SolidMass& m, Quat& q, Vec3& I);
// A closed surface filled with something, triangles wound outwards.
SolidMass solidMass(const std::vector<Vec3>& p, const std::vector<int>& tri, float density);
// The faces of the convex hull of a few points (64 at most), as loops wound
// outwards.
void     propHullFaces(const std::vector<Vec3>& p, std::vector<std::vector<int>>& faces);
// The upright-in-its-own-frame box round a shape: what stands in for a hull
// where only boxes will do.
void     propShapeBox(const PropShape& s, Vec3& c, Quat& q, Vec3& half);

// ---- text -------------------------------------------------------------------
bool        propRead(const char* text, PropDef& out, std::string* error = nullptr);
std::string propWrite(const PropDef& d);
// Whether it can be used: sizes and names, every bond on both its pieces,
// everything joined (to the ground, if anything is), no piece inside another,
// the masses within 10% of what the material weighs, and, if the volume of the
// mesh it stands for is given, the pieces within 3% of it. Returns how many
// things are wrong; `said` gets a line about each.
int         propCheck(const PropDef& d, std::vector<std::string>* said = nullptr, float meshVolume = 0.0f);

// ---- the ones built in code -------------------------------------------------
const std::vector<const char*>& propNames();
PropDef propBuild(const char* name);        // no such name: a def without pieces

} // namespace pm
