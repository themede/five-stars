// =============================================================================
//  HairCards.h - a style of strand hair as a small mesh of cards, for people too
//  far away or too many for strands. docs/anatomy/HAIR.md.
//
//  A shell lies on the scalp under everything, so that no skin shows; on it lie
//  cards, one to a lock of hairs that grow and fall alike. Same file, same shape.
//  The mesh is SkinVertex with material tag 106 (the strand branch of
//  shaders/skinned.hlsl): draw it with Renderer::drawSkinned, the colour of the
//  hair as the tint, GpuMesh::twoSided set.
// =============================================================================
#pragma once
#include "HairAsset.h"
#include "../render/Renderer.h"

namespace pm {

struct HairCardSet { std::vector<SkinVertex> v; std::vector<uint32_t> index; };

constexpr int kHairCardLevels = 3;          // 0: 5-12 m, 1: 12-30 m, 2: beyond

// Vertices come out in the bind pose of the body, all on `headBone`. The same asset always
// gives the same mesh. False, and an empty set, for what has no business at these distances:
// brows, lashes, stubble; and beards beyond level 0.
bool makeHairCards(const HairAsset& a, int level, Vec3 headBind, int headBone, HairCardSet& out);

// One hair at rest as CSGrow of shaders/hair_cs.hlsl makes it, `points` points in head-bone
// space. Not `whole`: without its curl, its frizz and the push off the skin.
void hairCurve(const HairAsset& a, const HairStrand& s, int points, Vec3* out, bool whole = true);

} // namespace pm
