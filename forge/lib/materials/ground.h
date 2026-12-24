// What lies underfoot: road, pavement, paving, soil, lawn.
// Each family of surfaces has its own file; the tools they share are in
// ground_tools.h. This file only lists the tiles.
#pragma once
#include "ground_road.h"
#include "ground_stone.h"
#include "ground_walk.h"
#include "ground_earth.h"

namespace materials {
inline void addGround(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        under::layered(plaza,.018f,under::paversTile),
        under::layered(pavement,.020f,under::sidewalkTile),
        under::layered(asphalt,.010f,under::asphaltTile),
        under::layered(soil,.020f,under::soilTile),
        under::layered(lawn,.012f,under::lawnTile),
    });
}
} // namespace materials
