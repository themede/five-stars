// =============================================================================
//  NySeasonsLeaves.h - leaves that have come down.
//
//  A fallen leaf is the picture the tree above it wears (slice kLeafCells of the
//  foliage), bent the way paper dries, in the colour its kind falls in. Where they lie
//  thick there is a bank under them: a smooth low mound that shows a picture of leaves
//  lying several deep, never higher at its rim than the ground, so it has no edge.
//
//  Everything is drawn by CityTrees with the trees' own shader, so a leaf on the ground
//  gets wet, snowed on and lit through exactly like one that still hangs.
// =============================================================================
#pragma once
#include <functional>
#include "NySeasonsKit.h"

namespace pm {
namespace nyseason {

// Whose leaves: a TreeKind, or -1 for a street of all kinds.
TreeKind fallenKind(int kind, uint32_t& rng);
Vec3     fallenColour(TreeKind k, uint32_t& rng);

// One leaf at `c`, lying on whatever faces `up` (both in the frame of k). `size` scales
// it, `deep` 0..1 is how much sky the ones above have taken from it.
void layLeaf(Kit& k, const Vec3& c, const Vec3& up, TreeKind kind, uint32_t& rng, float size = 1.0f, float deep = 0.0f);
void layLeaf(Kit& k, const Vec3& c, const Vec3& up, int kind, uint32_t& rng, float size = 1.0f, float deep = 0.0f);

// One of solid paint, for what a hand holds or the air: five points and a stalk, a little
// hollow, seen from both sides. `s`: from its middle to its tip.
void cutLeaf(Kit& k, const Vec3& c, const Vec3& n, float s, const Vec3& col, uint32_t& rng);

// What has been laid so far and dips below the level y = 0 of `k` is pressed flat on it.
void pressDown(Kit& k);

// A bank of them: `at(u, v)` gives its surface for u, v in 0..1, nu by nv cells of it;
// `round`: u comes back to where it began. Towards v = 1, and towards both ends of u where it
// has any, it thins out leaf by leaf, unless something holds it together (`held`: a sack).
void leafBank(Kit& k, int kind, int nu, int nv, const std::function<Vec3(float, float)>& at, bool round = false, bool held = false);

// Smooth, -1..1, the same everywhere for the same place.
float drifting(float x, float z);

// The mound of bark round the foot of a street tree `high` tall, `r` from its stem.
float moundAt(float high, float r);

} // namespace nyseason
} // namespace pm
