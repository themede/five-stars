// =============================================================================
//  MeshReduce.h - the same shape in fewer triangles, for a thing seen from afar.
//
//  Edges are folded together, the one that is missed least first (Garland's
//  quadrics). Corners keep the colour and finish of the triangle they belong to,
//  so a window stays dark up to its edge; shading is made anew from what is left,
//  sharp where the faces meet at more than `crease`.
// =============================================================================
#pragma once
#include "Renderer.h"
#include "MeshBuilder.h"

namespace pm {

struct ReduceHow {
    int   triangles = 1000;     // stop here, or when nothing more can go
    float small = 0;            // pieces that would fit into a ball this wide are left out, metres
    float weld = 0;             // corners nearer than this are one: closes the slits between panels, metres
    float crease = 48;          // degrees
};
SimpleMeshData reduceMesh(const SimpleMeshData& from, const ReduceHow& how);

} // namespace pm
