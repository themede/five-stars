// =============================================================================
//  SkinBind.h - a render mesh carried by a lattice (docs/physics/PLAN.md 3.6).
//
//  Every vertex is carried by the four lattice nodes nearest it, of the parts
//  it belongs to (a door by the door's nodes, the shell by the body's). Each
//  node moves it as the node moves and turns it as the node turns:
//
//      p = sum_i w_i (x_i + R_i (p0 - X_i))
//
//  with X_i the node as built, x_i where it is now, R_i the turn of the node's
//  own neighbourhood (its beams in its own part, by the rotation-extraction
//  iteration of Mueller et al. 2016, warm started from the last frame's). A
//  vertex half a metre from the metal - a glTF body that is not the lattice's
//  shape, a bumper bar under the rails - still goes where the metal around it
//  went, turned with it; a hanging door's skin hangs with its four nodes.
//
//  Weights fall to zero as a node stops being one of the four nearest (each is
//  1/(d^2+s^2) less the fifth nearest's), so two neighbouring vertices with
//  different nodes still move together: no seams in a crumple.
//
//  The bind is made once, against the lattice as it left the factory, in the
//  car's own space (+Z forward, origin at the centre of mass): the space
//  CarBody builds its meshes in. Skinning runs on the CPU and only while the
//  lattice moves: a car asleep is drawn from the vertices its last crash left.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "Soft.h"

namespace pm {

struct SkinBind {
    uint16_t n[4] = { 0, 0, 0, 0 };   // its nodes
    float    w[4] = { 0, 0, 0, 0 };   // and how much each carries it; they sum to 1
    float    reach = 0.0f;             // metres to its nearest node
};

// What turns each node: its neighbours along beams within its own part (or
// all its beams, for a node with too few there), and the turn last found.
struct SkinRig {
    std::vector<Vec3> rest;          // nodes as built, car space
    std::vector<int>  start, nbr;    // node i's neighbours: nbr[start[i] .. start[i+1])
    std::vector<Quat> q;             // each node's turn
};

void buildSkinRig(const SoftBody& b, const std::vector<Vec3>& rest, SkinRig& rig);
// Each node's turn, with the nodes now at `x` (car space).
void updateSkinRig(SkinRig& rig, const std::vector<Vec3>& x);

// The lattice's nodes of the given groups (negative entries are ignored).
std::vector<int> skinNodes(const SoftBody& b, const std::vector<int>& groups);

// Binds a vertex at `p` (the space `rig.rest` is in) to the nearest of `nodes`.
SkinBind bindVertex(const SkinRig& rig, const std::vector<int>& nodes, const Vec3& p);

// The vertex as the lattice holds it now (nodes at `x`, turns in `rig`), from
// where it was built (p0, unit n0 and t0).
void skinVertex(const SkinRig& rig, const std::vector<Vec3>& x, const SkinBind& s, const Vec3& p0,
                const Vec3& n0, const Vec3& t0, Vec3& pos, Vec3& nrm, Vec3& tan);

} // namespace pm
