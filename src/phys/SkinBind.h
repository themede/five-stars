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
//
//  A part that comes off goes on being drawn by its own nodes, wherever they
//  went: once beams have torn, dropTorn() has the rig stop asking the far side
//  of them which way a node has turned.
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
// Beams have torn since: neighbours across them no longer count. The turns
// found so far are kept.
void dropTorn(const SoftBody& b, SkinRig& rig);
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

// Normals off the triangles of a mesh, summed per vertex (it faces its
// normals, so a triangle's cross product points out), made unit; zero where
// there is no area to speak of: a slab's rim, a fan's centre.
template <class V>
void surfaceNormals(const std::vector<V>& v, const std::vector<uint32_t>& idx, std::vector<Vec3>& out) {
    out.assign(v.size(), Vec3());
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        const uint32_t a = idx[t], b = idx[t + 1], c = idx[t + 2];
        const Vec3 g = cross(v[b].pos - v[a].pos, v[c].pos - v[a].pos);
        out[a] += g; out[b] += g; out[c] += g;
    }
    for (Vec3& n : out) { const float a = lengthSq(n); n = a < 1.0e-12f ? Vec3() : n * (1.0f / std::sqrt(a)); }
}

// A whole mesh as the lattice holds it now: `x` the nodes, `rig` already
// updated to them, `n0` its surfaceNormals as built. A normal is the one the
// mesh was made with, turned, plus whatever the bending did to the surface
// since: a part carried whole keeps its own normals exactly, a crease shades
// as a crease.
template <class V>
void skinMesh(const std::vector<V>& v0, const std::vector<uint32_t>& idx, const std::vector<SkinBind>& binds,
              const std::vector<Vec3>& n0, const SkinRig& rig, const std::vector<Vec3>& x, std::vector<V>& out) {
    const size_t n = v0.size();
    static thread_local std::vector<Quat> turn;
    static thread_local std::vector<Vec3> n1;
    out.resize(n);
    turn.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const SkinBind& s = binds[i];
        Vec3 pos;
        Quat q(0, 0, 0, 0);
        for (int k = 0; k < 4; ++k) {
            const float w = s.w[k];
            if (w <= 0.0f) continue;
            const int j = s.n[k];
            Quat qj = rig.q[(size_t)j];
            pos += (x[(size_t)j] + rotate(qj, v0[i].pos - rig.rest[(size_t)j])) * w;
            if (dot(qj, q) < 0.0f) qj = Quat(-qj.x, -qj.y, -qj.z, -qj.w);
            q = Quat(q.x + qj.x * w, q.y + qj.y * w, q.z + qj.z * w, q.w + qj.w * w);
        }
        turn[i] = normalize(q);
        out[i] = v0[i];
        out[i].pos = pos;
    }
    surfaceNormals(out, idx, n1);
    for (size_t i = 0; i < n; ++i) {
        const Vec3 was = rotate(turn[i], normalizeSafe(v0[i].nrm, Vec3(0, 1, 0)));
        if (lengthSq(n0[i]) == 0.0f || lengthSq(n1[i]) == 0.0f) { out[i].nrm = was; continue; }
        out[i].nrm = normalizeSafe(was + n1[i] - rotate(turn[i], n0[i]), was);
    }
}

} // namespace pm
