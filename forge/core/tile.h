// A repeating PBR surface. Both dimensions of the swatch are in metres.
#pragma once
#include "image.h"
#include "swatch.h"

struct TileRecipe {
    const char* name;
    float metres;
    int size;
    // Build a square swatch at the requested resolution and call finish()
    // before returning it. The same seed should reproduce the same tile.
    std::function<Swatch(int size, int seed)> build;
    // Metres from black to white of an extra tile_Height.png, white being the
    // highest point; 0: no such map. The game reads it for walls (tiles::Tile::deep).
    float depth = 0;
};

struct TileMaps {
    Image color, normal, roughness, occlusion;
    Image metallic;   // empty unless the swatch sets m somewhere
    Image height;     // empty unless the recipe asks for a depth
    Image lit;   // preview only, diffuse light from the upper left

    // The destination folder must already exist. Surface.cpp recognises
    // these names irrespective of the particular material's name.
    bool write(const std::string& folder) const;
};

inline bool tileSizeValid(int n) {
    return n >= 64 && n <= 2048 && (n & (n - 1)) == 0;
}

bool bakeTile(const TileRecipe& recipe, int size, int seed, TileMaps& out, std::string& error);
