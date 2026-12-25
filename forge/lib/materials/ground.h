// What lies underfoot: road, pavement, paving, soil, lawn.
// Each family of surfaces has its own file; the tools they share are in
// ground_tools.h. This file only lists the tiles.
#pragma once
#include "ground_road.h"
#include "ground_stone.h"
#include "ground_walk.h"
#include "ground_earth.h"
#include "ground_litter.h"
#include "ground_iron.h"

namespace materials {
inline void addGround(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        under::layered(plaza,.018f,under::paversTile),
        under::layered(pavement,.020f,under::sidewalkTile),
        under::layered(asphalt,.010f,under::asphaltTile),
        under::layered(soil,.020f,under::soilTile),
        under::layered(lawn,.012f,under::lawnTile),
        under::layered(setts,.022f,under::settsTile),
        under::layered(hexes,.012f,under::hexTile),
        under::layered(gravel,.018f,under::gravelTile),
        under::layered(leaves,.022f,under::leavesTile),
        under::layered(patched,.010f,under::patchedTile),
        under::layered(manhole,.012f,under::manholeTile),
    });
}
} // namespace materials
