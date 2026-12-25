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

struct FitVertex { float pos[3]; int16_t nrm[4]; int8_t tan[4]; float uv[2]; uint8_t bone[4], weight[4], seam[4], kind[4]; };      // 48 bytes, what cloth.hlsl reads
struct FitPart { std::vector<SkinVertex> v; std::vector<uint32_t> i; std::vector<uint16_t> cell; };

// The bare skin of one body with its net of cells, and a head.
struct FitBody {
    std::vector<BodyCell> cells;
    std::vector<std::vector<uint16_t>> beside;           // the cells round each cell
    FitPart skin[kFitLods], head[kFitLods];
    // `dir`: assets/character/wardrobe/man; `resident`: the folder of a resident.mesh, for the head.
    bool load(const std::string& dir, const std::string& resident, std::string& error);
};

struct WornPiece { int item; const ClothData* data; };
struct FitResult {
    std::vector<std::vector<FitVertex>> verts;           // by piece * kFitLods + level, in the order `on` has afterwards
    std::vector<std::vector<uint32_t>>  idx;
    std::vector<uint32_t>   skin[kFitLods];              // the triangles of the skin that still show
    std::vector<SkinVertex> head[kFitLods];              // the head with its hair pressed under the hat, if there is one
    bool hat = false;
};
// Sorts `on` from the inside out. Levels outside first..last stay empty.
void fitOutfit(const FitBody& body, std::vector<WornPiece>& on, FitResult& out, int first = 0, int last = kFitLods - 1, bool threads = true);

} // namespace pm
