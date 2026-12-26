// =============================================================================
//  NyLawns.h - the ground of every lawn outside the park.
//
//  Told the sheets of lawn the city is drawn with and everything that stands or lies on
//  them, it knows for any place how far the edge of the grass is, what is beyond it and
//  how high, and where something stands in the grass. From that it paints the same masks
//  CityTerrain paints for the park (see terrain.hlsl): soil and grass that creep over the
//  edge of a pavement, long tufts along a fence and round a gravestone, bare earth and
//  leaves under a tree.
//
//  A square kilometre of them would be two hundred megabytes. So only what is asked for
//  is painted, a block of sixteen metres at a time, on any thread (NyLawnField asks for
//  those round the eye), and what is kept is a few bits per tile of two metres.
//
//  Units: metres. No graphics card.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "NyGreenery.h"

namespace pm {

class NyLawns {
public:
    static constexpr float kTile = 2.0f, kBlock = 16.0f, kCell = 0.25f, kLeafCell = 1.0f;
    static constexpr int   kTiles = 8, kCells = 64, kLeafs = 16;                // along a block
    static constexpr float kPathRange = 1.5f, kHardRange = 4.0f, kPropRange = 2.0f, kLandRange = 16.0f;   // as in CityTerrain, but for the height

    // What a tile is drawn as: nothing, one flat square, a fine grid that follows an edge.
    enum class Kind : uint8_t { None, Whole, Edge };
    struct Block {
        int bx = 0, bz = 0;
        std::vector<int16_t> c0;           // kCells^2 x 4: to the edge, hard, props, height
        std::vector<uint8_t> c1, leaf;     // turf, wear, litter, wild; and kLeafs^2 x 4 the leaves lying
        Kind  kind[kTiles * kTiles] = {};
        float y[kTiles * kTiles] = {};
        bool  grass[kTiles * kTiles] = {};
    };

    // After NyGreenery::take(). Nothing inside `except`: the park has its own.
    void build(const NewYork& city, const NyDetail& d, const std::vector<NyGreenery::Sheet>& sheets, const NyRect& except);
    void clear();

    bool any() const { return !m_blocks.empty(); }
    // Whether something is drawn in the block that begins at (bx, bz) * kBlock.
    bool has(int bx, int bz) const { return m_blocks.count(key(bx, bz)) != 0; }
    // Paints it. Only reads: any number of threads at once.
    void bake(int bx, int bz, Block& out) const;

    // For tests and for anybody who wants to know: the lawn's height at a place, or false.
    bool on(float x, float z, float* y = nullptr) const;
    double area() const { return m_area; }
    size_t bytes() const;
    float buildSeconds() const { return m_sec; }
    const std::string& times() const { return m_times; }

private:
    static constexpr int kFine = 32, kCoarse = 16, kPer = 8;      // bits across a tile for the lawn and for what stands on it; heights
    struct Raw {
        float    y = 0.0f;                                        // of most of its lawn
        uint32_t lawn[kFine] = {};
        uint16_t hard[kCoarse] = {};
        int8_t   up[kPer * kPer], out[kPer * kPer];               // from y, in steps of a third of a centimetre: the lawn, and what lies beyond or over it
    };
    struct Cell { int32_t raw = -1; float y = -1e9f; };           // no raw: lawn all over when y is a height, otherwise nothing
    struct Patch { Cell t[kTiles * kTiles]; };
    struct Tree { float x, z, trunk, crown; Vec3 leaf; };

    static uint64_t key(int bx, int bz) { return (uint64_t)(uint32_t)bx << 32 | (uint32_t)bz; }
    const Cell* cellAt(int tx, int tz) const;
    Raw& rawAt(Cell& c);

    std::unordered_map<uint64_t, Patch> m_blocks;
    std::vector<Raw>  m_raw;
    std::unordered_map<uint64_t, std::vector<Tree>> m_trees;      // by block, all that reach it
    double m_area = 0.0;
    float  m_sec = 0.0f;
    std::string m_times;
};

} // namespace pm
