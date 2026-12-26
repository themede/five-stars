// =============================================================================
//  NyGreenery.h - what is green in the parts of the city, told apart by its shape.
//
//  Whoever builds a yard draws a shrub as nymesh::ball() in NySkin::Grass, a clipped
//  hedge as a box and a lawn as a sheet: six words each, and a green stone to look at.
//  This finds them before the parts go to the card. The balls and boxes are taken out
//  and grow leaves instead (HedgeField); the sheets stay and are told to NyLawns,
//  which grows grass on them. So a yard needs nothing but those calls, and one that
//  wants to say more than a ball can may push to NyDetail::shrubs and ::hedges itself.
//
//  Left alone: whatever is in a room, and whatever is not green.
//  Plain meshes, no graphics card.
// =============================================================================
#pragma once
#include <vector>
#include "NyDetail.h"

namespace pm {

struct NyGreenery {
    struct Row   { Vec3 a, b; float half, high; Vec3 tint; };   // a hedge, on the ground from a to b
    struct Sheet { Vec3 p[3]; bool hill = false; };                                // a triangle of lawn, level

    std::vector<NyShrub> shrubs;
    std::vector<Row>     rows;
    std::vector<Sheet>   sheets;

    // Takes the shrubs and rows out of the parts and copies the lawns.
    void take(NyDetail& d);

    // How far its colour leads from the leaf that hedge.hlsl paints, a multiplier.
    static Vec3 leafTint(const Vec3& col);
};

} // namespace pm
