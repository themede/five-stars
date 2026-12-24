// tilecheck.h - checks of a baked tile, made on the finished maps alone, so a
// new bake, a pinned one and the game's own files are judged the same way.
//
// Each check adds one line to a Report (check.h): a name, a level, the numbers.
// The thresholds stand in tilecheck.cpp next to each check, with the reason.
//
//   seam     a jump across the wrap, against the jumps the texture has inside
//   repeat   what the eye catches in a 4x4 repeat: blotches (tone areas wider
//            than an eighth of the tile) and lone spots (a crack, a stain that
//            has no lookalike elsewhere in the tile)
//   albedo   linear reflectance outside what real matter has
//   metal    a metalness map that says neither yes nor no, metal darker than metals get
//   rough    roughness: range, flat, mirror or chalk
//   maps     channels stuck at 0 or 255, empty maps
//   relief   slopes of the normal map, the height they add up to, and whether
//            any surface has such slopes
//   detail   texel size against viewing distance, resolution that holds nothing
//   mips     what is left of colour and relief from across the street
//   drift    mean colour against the version the game has now
//   time     seconds of a bake
#pragma once
#include "check.h"
#include "tile.h"

struct TileCheckInfo {
    float metres = 1;               // period of the tile
    bool panel = false;             // one picture on one object (window, door): it never repeats beside itself
    bool strip = false;             // laid once across and repeated along u only (a trench along the street)
    const TileMaps* game = nullptr; // the version in the game now; null: a new material
    double wall = -1, cpu = -1;     // seconds of the bake on the clock and of processor time; < 0: not measured
};
struct TileFindings {
    struct Spot { float u, v, size, strength; };    // centre and side, 0..1 of the tile
    std::vector<Spot> spots;                        // the loneliest first, none next to another
    float repeat = 0, blotches = 0, lone = 0;       // 1 = just visible
    float seam = 0;                                 // 1 = as strong as the strongest one line in a hundred inside
    Image blur;                                     // the blotches alone, contrast raised, one tile
    Image height;                                   // the relief behind the normal map, black low, white high
};
void checkTile(Report& r, const TileMaps& maps, const TileCheckInfo& info, TileFindings* found = nullptr);

// The tile lit from the upper left, from the maps alone (8 bit sRGB).
Image litFromMaps(const TileMaps& maps);
// Mean colour averaged in linear light, sRGB 0..255: what the game divides a tinted tile by.
Vec3 meanColour(const Image& colour);
