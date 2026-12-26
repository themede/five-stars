// =============================================================================
//  NyShapes.h - forms for the small things that used to be bare boxes and lumps.
//
//  A box has edges no mason ever cut: light takes one face and drops the next
//  without anything between. Real stone, cast iron and planking catch a thin line
//  of light along every edge, and that line is what tells the eye how big a thing
//  is. These helpers give an edge to what stands within reach of the player, and
//  a broken outline to what nature left. All of them are plain geometry like
//  nymesh, share their points where the surface is round, and look outwards.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
namespace nymesh {

// An upright block with its corners and its upper edge cut off at 45 degrees by
// `cut` metres; the light on the cut turns from one face to the next. `under`
// cuts the lower edge as well, for what stands clear of the ground.
void dressed(SimpleMeshData& m, const Vec3& c, const Vec3& half, float cut, const Vec3& col, bool under = false);
// The same in a frame of its own: x, y, z are the three half extents, at right angles.
void dressed(SimpleMeshData& m, const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, float cut, const Vec3& col, bool under = false);
// A stone laid along a wall's top from a to b: weathered (its top slopes both ways
// from a flat ridge), wider than the wall by `over` on each side, with a groove's
// shadow under the overhang. `half` is the wall's half thickness, `right` across it.
void capping(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& right, float half, float over, float thick, const Vec3& col);
// Broken stone: flat faces of different sizes that meet in worn edges. half.y is
// its height over c; it goes a little into the ground.
void rock(SimpleMeshData& m, const Vec3& c, const Vec3& half, uint32_t seed, const Vec3& col, int sides = 14);
// What was tipped out and lies at its own slope: gravel, sand, earth, coal. Round, with a run-out foot.
void heap(SimpleMeshData& m, const Vec3& c, const Vec3& half, uint32_t seed, const Vec3& col);
// A full sack with its neck tied: sits flat, bulges where it is full, and gathers into folds
// below the knot. r is its half width, h its height to the knot. The same place always
// gets the same sack, so no maker has to draw for it.
void sack(SimpleMeshData& m, const Vec3& c, float r, float h, const Vec3& col);
// A tyre or a rim: a ring round `axis` with a body to it, `thick` wide across and as deep as r1 - r0.
void tyre(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r0, float r1, float thick, const Vec3& col, int sides);
// Netting or canvas tied at its corners and edges: a, b along the foot, c, d along the head. The wind
// pushes it out by about `slack`, its foot hangs in a bow. Seen from both sides.
void hung(SimpleMeshData& m, Vec3 a, Vec3 b, Vec3 c, Vec3 d, const Vec3& out, float slack, const Vec3& col);
// Round light for what is a lump and not a crystal: from vertex `first` on, sheets that
// meet at less than `degrees` share their normals at the points they have in common.
void soften(SimpleMeshData& m, size_t first, float degrees = 60.0f);
// A window in a wall: a frame, `across` by `up` panes with bars between, the glass
// set back. c is the middle of the opening, in the plane of the wall; `right` and
// `out` are unit vectors. `glass` and `frame` may be the same mesh.
void glazed(SimpleMeshData& glass, SimpleMeshData& frame, const Vec3& c, const Vec3& right, const Vec3& out, float halfWide, float halfHigh,
            int across, int up, float bar, const Vec3& pane, const Vec3& paint, float relief = 1.0f);

} // namespace nymesh
} // namespace pm
