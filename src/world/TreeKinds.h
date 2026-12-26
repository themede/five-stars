// =============================================================================
//  TreeKinds.h - which tree stands on a spot, and what its leaves turn to.
//
//  Three places have to agree about it: the crown (CityTrees), the leaves that lie
//  under it (NySeasonsAutumn) and the generator that paints and grows them
//  (tools/city_trees). Pure data and pure functions, no renderer.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

enum class TreeKind : int { Plane = 0, Elm, Locust, Ginkgo, Oak, Pear, Count };

// The colours a crown goes through, linear. Never one at a time: leaf by leaf, from the
// outside in, so that a tree in October wears all of them and still some green.
// `green` is how bright its summer leaf is painted, so that a turned one keeps its light and dark.
struct TreeFall { Vec3 early, main, late; float green; };
inline const TreeFall& treeFall(TreeKind k) {
    static const TreeFall all[(int)TreeKind::Count] = {
        { { .235f, .250f, .042f }, { .345f, .215f, .038f }, { .175f, .098f, .042f }, .115f },     // plane: dull gold, then paper brown
        { { .360f, .290f, .035f }, { .410f, .150f, .022f }, { .170f, .062f, .030f }, .080f },     // elm: apricot, rust
        { { .420f, .400f, .045f }, { .520f, .345f, .030f }, { .330f, .200f, .045f }, .170f },     // locust: clear yellow to the end
        { { .430f, .430f, .050f }, { .600f, .430f, .035f }, { .420f, .290f, .060f }, .165f },     // ginkgo: the same, brighter
        { { .270f, .165f, .032f }, { .290f, .058f, .020f }, { .160f, .070f, .034f }, .092f },     // pin oak: red, then leather that hangs on
        { { .370f, .190f, .026f }, { .280f, .036f, .024f }, { .110f, .020f, .030f }, .086f },     // pear: orange, crimson, wine
    };
    return all[(int)k < 0 || (int)k >= (int)TreeKind::Count ? 0 : (int)k];
}

// `paint` is the colour the calendar gives this tree (seasonPaint, 0..4). The kind follows
// from it, so that what lies on the lawns of the park, tinted by the calendar alone, is still
// the colour of the tree above. A narrow place gets a narrow tree.
inline TreeKind treeKindOf(int paint, float height, float radius, uint32_t seed) {
    const bool narrow = radius < 0.30f * height;
    switch (paint) {
    case 0:  return TreeKind::Locust;
    case 1:  return TreeKind::Elm;
    case 2:  return narrow ? TreeKind::Pear : TreeKind::Oak;
    case 3:  return TreeKind::Plane;
    default: return (seed & 1u) ? TreeKind::Oak : TreeKind::Plane;
    }
}

// A leaf that has come down, or a bed of them: a corner of the mesh the trees' own shader
// draws (tree.hlsl), the same 36 bytes. x, y, z in the world; the colour is the leaf's own.
struct FallenVert {
    float   pos[3];
    int8_t  nrm[4];                // w: how much sky it sees
    int8_t  tan[4];                // w: handedness
    float   uv[2];
    uint8_t slice, r, g, b;        // the picture, and the colour (square root of linear)
    uint8_t rnd, hue, still, out;  // still: 255, the wind leaves it alone
};
static_assert(sizeof(FallenVert) == 36, "the vertex of tree.hlsl");

// The pictures of single leaves: sixteen in one slice of the foliage, four by four, the tip
// up. Those that lie in the street are painted grey and take the colour they are given.
constexpr int kLeafCells = 9, kLeafBed = 12;       // slices: single leaves, and leaves lying thick
struct LeafCells { int cell[3]; float size; };     // three pictures, metres long
inline const LeafCells& leafCells(TreeKind k) {
    static const LeafCells all[(int)TreeKind::Count] = {
        { { 0, 1, 2 }, .160f }, { { 4, 5, 5 }, .085f }, { { 10, 11, 10 }, .140f }, { { 6, 7, 6 }, .080f }, { { 3, 12, 3 }, .130f }, { { 13, 14, 13 }, .085f } };
    return all[(int)k < 0 || (int)k >= (int)TreeKind::Count ? 0 : (int)k];
}

} // namespace pm
