// Shared by the material families: walls.h, ground.h, organic.h.
// The unit square repeats once per tile. Relief and joint sizes are in metres.
#pragma once
#include "../../core/tile.h"
#include "../../../src/render/MaterialTiles.h"

namespace materials {
using Pixel = Swatch::Px;
using Tile = pm::tiles::Tile;

template<class PaintFn>
TileRecipe surface(Tile spec, float radius, PaintFn paint) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        Swatch s;
        float L = spec.metres;
        s.begin(L, L, L/size);
        s.field([&](float x, float y, Pixel& p) {
            paint(x/L, y/L, seed, p);
        });
        s.finish(radius);
        return s;
    }};
}

} // namespace materials
