// =============================================================================
//  MeshOrient.h - one winding rule for every mesh the engine draws.
//
//  The rule: a triangle (a, b, c) is FRONT when cross(b - a, c - a) points the
//  way its vertex normals point, which for a solid is OUTWARD. The rasterizer
//  culls the other side (Renderer: FrontCounterClockwise = FALSE with this
//  engine's projection).
//
//  Before 2026-12-03 the engine had two conventions at once. The ground, the
//  glTF importer and everything new wound outward; buildBox, CarBody, the
//  torso and every tree made of boxes wound INTO the solid, so the far inner
//  faces were the ones drawn and houses, crates and cars looked inside out.
//  Flipping the rasterizer only swaps which half is wrong.
//
//  So the vertex normals are the authority. orientToNormals() turns every
//  triangle whose winding disagrees with the normals at its corners, and the
//  renderer runs it on every mesh it uploads. A generator therefore has to get
//  only its normals right. The consequence for two-sided pieces (hair cards,
//  the ear shell, leaf cards): they are TWO layers, the back one with its own
//  vertices and flipped normals, never one layer drawn from both sides.
//
//  Header only and free of D3D, so a module test can run it on raw arrays.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <cmath>
#include "../core/Math.h"

namespace pm {

struct OrientReport {
    uint32_t triangles = 0;
    uint32_t flipped   = 0;   // wound against their normals: turned round
    uint32_t unclear   = 0;   // degenerate, or normals edge-on to the face: left as they were
    uint32_t badIndex  = 0;   // an index past the vertex array: left as it was

    void add(const OrientReport& o) {
        triangles += o.triangles; flipped += o.flipped;
        unclear += o.unclear; badIndex += o.badIndex;
    }
};

// Cosine between the face normal and the summed corner normals below which a
// triangle counts as wound backwards. Not zero: on a sharp crease with smoothed
// normals a correct sliver can sit just past perpendicular, and turning it
// would punch a hole; a truly reversed face is near -1.
constexpr float kOrientFlipCos = -0.2f;

// Facing of one triangle against its corner normals, as a cosine. Returns 2 when
// the question has no answer (zero area, or normals that cancel).
template <class V>
inline float triangleFacing(const V& a, const V& b, const V& c) {
    const Vec3 g = cross(b.pos - a.pos, c.pos - a.pos);
    const Vec3 n = a.nrm + b.nrm + c.nrm;
    const float gl = length(g), nl = length(n);
    if (!(gl > 1e-12f) || !(nl > 1e-6f)) return 2.0f;
    return dot(g, n) / (gl * nl);
}

template <class V>
inline OrientReport orientToNormals(const V* verts, size_t vertCount,
                                    uint32_t* idx, size_t idxCount) {
    OrientReport r;
    for (size_t i = 0; i + 2 < idxCount; i += 3) {
        ++r.triangles;
        const uint32_t a = idx[i], b = idx[i + 1], c = idx[i + 2];
        if (a >= vertCount || b >= vertCount || c >= vertCount) { ++r.badIndex; continue; }
        const float f = triangleFacing(verts[a], verts[b], verts[c]);
        if (f > 1.5f) { ++r.unclear; continue; }
        if (f < kOrientFlipCos) {
            idx[i + 1] = c;
            idx[i + 2] = b;
            ++r.flipped;
        } else if (f < 0.0f) {
            ++r.unclear;
        }
    }
    return r;
}

template <class Mesh>
inline OrientReport orientToNormals(Mesh& m) {
    return orientToNormals(m.verts.data(), m.verts.size(), m.idx.data(), m.idx.size());
}

} // namespace pm
