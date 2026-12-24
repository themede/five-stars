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

// Where a node takes a point p of the car as built: o + x p.x + y p.y + z p.z.
struct SkinFrame {
    Vec3 x = Vec3(1, 0, 0), y = Vec3(0, 1, 0), z = Vec3(0, 0, 1), o;
};

// What turns each node: its neighbours along beams within its own part (or
// all its beams, for a node with too few there), and the turn last found.
// Where even those do not tell - a bumper torn off, three nodes in a row -
// the nodes of the piece turn as one, and their roll about that row is only
// carried along. It is not read off how far the row is from straight: the
// first dent would turn the bumper over.
struct SkinRig {
    std::vector<Vec3> rest;          // nodes as built, car space
    std::vector<int>  start, from, to;   // node i is turned as the lines from[k] -> to[k], k in start[i] .. start[i+1]
    std::vector<int>  as;            // the node it turns with: itself, but for those pieces
    std::vector<Vec3> row;           // of such a piece, at its first node; zero for the rest
    std::vector<Quat> q;             // each node's turn
    std::vector<uint8_t> torn;       // by beam: no longer says anything
    std::vector<SkinFrame> at;       // and with where it is, for the vertices
};

void buildSkinRig(const SoftBody& b, const std::vector<Vec3>& rest, SkinRig& rig);
// Beams have torn since: neighbours across them no longer count. The turns
// found so far are kept. A part cut out of the lattice (SoftBody::cutOut) has
// every beam there broken, its own too, and goes on holding its shape in a
// body of its own. `home` says which one each node is in: a beam between two
// nodes that left together counts for as long as it did when they left.
void dropTorn(const SoftBody& b, SkinRig& rig, const std::vector<int>* home = nullptr);
// Each node's turn, with the nodes now at `x` (car space).
void updateSkinRig(SkinRig& rig, const std::vector<Vec3>& x);

// The lattice's nodes of the given groups (negative entries are ignored).
std::vector<int> skinNodes(const SoftBody& b, const std::vector<int>& groups);

// Binds a vertex at `p` (the space `rig.rest` is in) to the nearest of `nodes`.
SkinBind bindVertex(const SkinRig& rig, const std::vector<int>& nodes, const Vec3& p);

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

// A whole mesh as the lattice holds it since the rig's last update; `n0` its
// surfaceNormals as built. A normal is the one the
// mesh was made with, turned, plus whatever the bending did to the surface
// since: a part carried whole keeps its own normals exactly, a crease shades
// as a crease. The tangent turns along and stays square to it and a unit long:
// the shader reads the scale of the picture off its length.
template <class V>
void skinMesh(const std::vector<V>& v0, const std::vector<uint32_t>& idx, const std::vector<SkinBind>& binds,
              const std::vector<Vec3>& n0, const SkinRig& rig, std::vector<V>& out) {
    const size_t n = v0.size();
    static thread_local std::vector<Vec3> turned, n1, along;     // n0 as the nodes turned it; the tangent
    out.resize(n);
    turned.resize(n);
    along.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const SkinBind& s = binds[i];
        SkinFrame f = { Vec3(), Vec3(), Vec3(), Vec3() };
        for (int k = 0; k < 4; ++k) {
            const float w = s.w[k];
            if (w <= 0.0f) continue;
            const SkinFrame& j = rig.at[s.n[k]];
            f.x += j.x * w; f.y += j.y * w; f.z += j.z * w; f.o += j.o * w;
        }
        out[i] = v0[i];
        const Vec3 &p = v0[i].pos, &m = v0[i].nrm;
        out[i].pos = f.o + f.x * p.x + f.y * p.y + f.z * p.z;
        // Nodes turned apart give a frame that is a little short.
        const Vec3 was = f.x * m.x + f.y * m.y + f.z * m.z;
        const float l2 = lengthSq(was), one = l2 > 1.0e-8f ? 1.0f / std::sqrt(l2) : 0.0f;
        out[i].nrm = one > 0.0f ? was * one : m;
        turned[i] = (f.x * n0[i].x + f.y * n0[i].y + f.z * n0[i].z) * one;
        along[i] = f.x * (float)v0[i].tan[0] + f.y * (float)v0[i].tan[1] + f.z * (float)v0[i].tan[2];
    }
    surfaceNormals(out, idx, n1);
    for (size_t i = 0; i < n; ++i) {
        if (lengthSq(n0[i]) != 0.0f && lengthSq(n1[i]) != 0.0f)
            out[i].nrm = normalizeSafe(out[i].nrm + n1[i] - turned[i], out[i].nrm);
        const Vec3 t = along[i] - out[i].nrm * dot(out[i].nrm, along[i]);
        const float l2 = lengthSq(t);
        if (l2 < 1.0f) continue;
        const float k = 127.0f / std::sqrt(l2);
        for (int a = 0; a < 3; ++a) {
            const float c = k * (a == 0 ? t.x : a == 1 ? t.y : t.z);
            out[i].tan[a] = (int8_t)(c + (c < 0.0f ? -0.5f : 0.5f));
        }
    }
}

} // namespace pm
