// =============================================================================
//  WardrobeFile.h - the layout of a garment file (.cloth) and of the body cells.
//
//  Written by forge/recipes/person/wardrobe, read by src/game/Wardrobe.cpp.
//  Plain structs, no engine types, so both sides include the very same file.
// =============================================================================
#pragma once
#include <cstdint>

namespace pm {

const uint32_t kClothMagic = 0x4C434D50u;    // "PMCL"
const uint32_t kCellMagic  = 0x4C454D50u;    // "PMEL"
const uint32_t kClothVersion = 1u;
const int kHatRows = 24, kHatCols = 48;      // elevation from -30 to 90 degrees, azimuth

struct ClothVertex {
    uint16_t pos[3];         // x, z: (p + 1) / 2; y: p / 2; bind pose, metres
    int16_t  nrm[2];         // octahedral
    int8_t   tan[3];
    uint8_t  ao;
    uint16_t uv[2];          // (metres of the pattern + 1) / 8
    uint8_t  bone[4], weight[4];
    uint8_t  sa, sb;         // distance to the nearest seam and to the nearest open edge, 0..62.5 mm
    uint8_t  kind;           // low 3 bits: material slot, high 5: stitching
    uint8_t  wrinkle;
    uint16_t cell;           // the nearest body cell, 0xffff on the head
    int16_t  height;         // above the skin, 0.1 mm
};
static_assert(sizeof(ClothVertex) == 34, "the file holds this struct as it is");

// What one garment does over one body cell, millimetres. lo 255: not covered.
struct CellSpan { uint8_t lo, hi, depth, pad; };
struct BodyCell { float pos[3], nrm[3]; uint32_t part; };       // part: 0 trunk, 1/2 arms, 3/4 legs, left/right

struct ClothHeader {
    uint32_t magic, version, flags, cells, hat;
    struct { uint32_t vertices, indices; } level[3];
};

} // namespace pm
