// charts.h - any triangle mesh into pieces with an unwrap, so a shape made from
// a field (or imported later) is painted and baked like every other piece.
//
// Triangles are grouped by the axis their face looks along (+-x, +-y, +-z) into
// connected charts; each chart is projected flat on its axis, in metres, and
// becomes one piece. Stretch from the projection (up to 1.7x on a 45 degree
// face) is recorded per vertex like any piece's, so bumps keep their height.
// The paint sees the usual S: position, normal, chart coordinates, and an edge
// factor from the surface curvature (1 on a rounded edge of 3 mm or less).
//
// Levels of detail keep the charts of level 0 and simplify inside each chart
// with its border held, so every level has the same pieces and the same unwrap.
#pragma once
#include "shape.h"
#include "field.h"

struct ChartOptions {
    float edgeRadius = .003f;          // curvature radius that counts as a full edge
    float lodErr[3] = {0, .0010f, .0040f};   // simplification error per level, m
    float minChartArea = 0;            // charts smaller than this (m^2) merge into a neighbour's axis
};
// Appends the mesh as pieces under the current context (paint, warp, weights, atlas).
// Returns the number of pieces added.
int addTriMesh(const TriMesh& m, const ChartOptions& o = ChartOptions());
// Convenience: mesh a field over [lo,hi] at step h, simplify to `err`, add as pieces.
int addField(const Field& f, Vec3 lo, Vec3 hi, float h, float err = .0003f, const ChartOptions& o = ChartOptions());
