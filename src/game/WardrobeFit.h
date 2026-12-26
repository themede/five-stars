// =============================================================================
//  WardrobeFit.h - the layers of an outfit fitted over each other, on the processor.
//
//  Two draw what comes out: Wardrobe for the player, three levels of it, piece by
//  piece; StreetPeople for everybody in the street, sewn into one mesh a person.
//  Safe to call from several threads at once with the same body.
// =============================================================================
#pragma once
#include "WardrobeFile.h"
#include "../render/Renderer.h"
#include <string>
#include <vector>

namespace pm {

constexpr int kFitLods = 3;

// A garment as the file has it.
struct ClothData {
    ClothHeader head = {};
    std::vector<ClothVertex> v[3]; std::vector<uint16_t> i[3];
    std::vector<CellSpan> span; std::vector<float> hat;
    bool read(const std::string& path, std::string& error);
};

struct WardVertex { float pos[3]; int16_t nrm[4]; int8_t tan[4]; float uv[2]; uint8_t bone[4], weight[4], seam[4], kind[4]; };      // 48 bytes, what cloth.hlsl reads
struct WardPart { std::vector<SkinVertex> v; std::vector<uint32_t> i; std::vector<uint16_t> cell; };

// The bare skin of one body with its net of cells, and a head.
struct WardBody {
    std::vector<BodyCell> cells;
    std::vector<std::vector<uint16_t>> beside;           // the cells round each cell
    WardPart skin[kFitLods], head[kFitLods];
    // `dir`: assets/character/wardrobe/man; `resident`: the folder of a resident.mesh, for the head.
    bool load(const std::string& dir, const std::string& resident, std::string& error);
    bool bends() const { return !skin[0].v.empty() && skin[0].v[0].mat[3] == 115; }      // the anatomical one: helper bones in its joints
};

struct WornPiece { int item; const ClothData* data; };
struct WardFit {
    std::vector<std::vector<WardVertex>> verts;           // by piece * kFitLods + level, in the order `on` has afterwards
    std::vector<std::vector<uint32_t>>  idx;
    float shoulders = 0;                                 // how thick the clothes lie on them, metres
    std::vector<uint32_t>   skin[kFitLods];              // the triangles of the skin that still show
    std::vector<SkinVertex> head[kFitLods];              // the head with its hair pressed under the hat, if there is one
    bool hat = false;
};
// Sorts `on` from the inside out. Levels outside first..last stay empty.
void fitOutfit(const WardBody& body, std::vector<WornPiece>& on, WardFit& out, int first = 0, int last = kFitLods - 1, bool threads = true);
// Hair drawn in to the inside of a hat.
void pressUnderHat(const ClothData& hat, std::vector<SkinVertex>& v);

} // namespace pm
