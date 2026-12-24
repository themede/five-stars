// =============================================================================
//  PanelKit.h - the few shapes plain vehicle panels are made of
//  (VehiclePanels.cpp): pressed sheets with openings, rounded boxes, bars run
//  along a path, things turned on a lathe.
//
//  All of it is for bending: nothing has an edge much longer than `cell`, so a
//  lattice can fold a panel between its corners, and a sheet has two faces and
//  a rim, so it can be seen from inside once a door is off.
//
//  A shape is given in the pen's own frame and lands in the def's axes. Normals
//  are right, winding follows them (render/MeshOrient.h). UVs are metres along
//  the surface, so one square metre of any picture is as big on every panel.
// =============================================================================
#pragma once
#include <functional>
#include <vector>
#include "../core/Math.h"
#include "../render/MeshBuilder.h"

namespace pm {

struct P2 { float u = 0.0f, v = 0.0f; };
using Poly = std::vector<P2>;             // convex, counter-clockwise

Poly rectPoly(float u0, float u1, float v0, float v1);
Poly roundPoly(float u, float v, float r, int sides);
Poly hullPoly(std::vector<P2> pts);
// Every side moved in by `by`; empty if nothing is left.
Poly insetPoly(const Poly& p, float by);
Poly clipPoly(const Poly& p, const Poly& by);
// What is left of p on the left of a -> b.
Poly halfPoly(const Poly& p, const P2& a, const P2& b);
float polyArea(const Poly& p);            // positive: counter-clockwise

struct PanelSheet {
    Poly outline;
    std::vector<Poly> holes;              // may run over the outline
    std::function<Vec3(float u, float v)> at;   // the outer face, pen's frame
    Vec3  out = Vec3(0, 1, 0);            // which way it faces in the middle
    float thick = 0.02f;                  // the inner face lies this far behind
    float cell = 0.30f;
    Vec3  back = Vec3(0.10f, 0.10f, 0.11f);     // colour of the inner face
};

struct PanelPen {
    SimpleMeshData* mesh = nullptr;
    Vec3 col;
    Vec3 o;                               // the pen's frame in the def's axes
    Quat q = Quat::identity();
    float cell = 0.30f;                   // no edge along a bar or a box is longer

    void sheet(const PanelSheet& s);
    // Edges rounded by `r` (0: sharp).
    void box(const Vec3& lo, const Vec3& hi, float r = 0.0f);
    // A section carried along a path. Its u runs along `side`, which stays
    // square to the path; its v along cross(path, side).
    void sweep(const std::vector<Vec3>& path, const Vec3& side, const Poly& section, bool closed = false);
    void tube(const Vec3& a, const Vec3& b, float ra, float rb = -1.0f, int sides = 12);
    // Turned about the pen's X: u along it, v the radius.
    void lathe(const std::vector<P2>& profile, int sides);

private:
    uint32_t vert(const Vec3& p, const Vec3& n, float u, float v, const Vec3& c);
};

// The tangent frame of a mesh off its own UVs, as the shaders read it: tan.xyz
// the way u grows, cross(nrm, tan.xyz) * tan.w the way v does. That is what a
// DirectX normal map (green down the picture, v down too) needs.
void uvTangents(SimpleMeshData& m);

// A mesh bends at its vertices and nowhere else. Every edge longer than
// `longest` is halved until none is, on both sides of it alike, so no gaps
// open. With `rough`, a number for each vertex, only the edges that have an end
// of `over` or more; new vertices come at the end of both.
void refineMesh(SimpleMeshData& m, float longest, std::vector<float>* rough = nullptr, float over = 0.0f);

// The cracks of a laminated pane struck at the point of it nearest `at`: rays
// out from there and broken rings across them, thin strips lying a millimetre
// or two over the pane's outer face. The same pane, point and `seed` crack alike.
SimpleMeshData crackPane(const SimpleMeshData& pane, const Vec3& at, uint32_t seed);

// A rounded rectangle, for sweep().
Poly roundedRect(float hu, float hv, float r);

} // namespace pm
