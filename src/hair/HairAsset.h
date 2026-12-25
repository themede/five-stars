// =============================================================================
//  HairAsset.h - one hairstyle: roots on the skin, guides, hairs, and the head
//  and shoulders it must not enter. docs/anatomy/HAIR.md, section 2.
//
//  A root is a triangle of the skin mesh and a place in it, so a style fits any
//  head with that mesh: layOn() puts it there. All points are metres in the bind
//  pose, relative to the head bone (trunk: to the chest bone).
// =============================================================================
#pragma once
#include "../core/Math.h"
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

constexpr int kHairPoints = 16;             // HAIR_N of shaders/hair_sim.hlsli

struct HairRoot { uint32_t tri = 0; float u = 0, v = 0; };     // p = a + (b-a)u + (c-a)v
struct HairF4 { float x = 0, y = 0, z = 0, w = 0; };

// One hair as the card reads it, 32 bytes. shaders/hair_cs.hlsl unpacks it.
struct HairStrand {
    float    root[3];
    uint16_t guide[3];
    uint16_t seed;
    uint16_t share[2];                      // of guide 0 and 1, the rest is guide 2's
    uint8_t  length;                        // of its guides' length, /255
    uint8_t  keep;                          // how far it closes up to its lock, /255
    uint8_t  tint;                          // 128 = the person's colour
    uint8_t  stray;                         // how unruly
    uint32_t spare = 0;
};
static_assert(sizeof(HairStrand) == 32, "hair_cs.hlsl reads 32 bytes");

// Distance to a solid on a grid; negative inside.
struct HairSolid {
    Vec3 lo; float cell = 0.006f; int n[3] = { 0, 0, 0 };
    std::vector<float> d;
    float at(const Vec3& p) const;          // 1 outside the grid
    Vec3  out(const Vec3& p) const;
};

// A closed skin in the bind pose, world coordinates of the bind pose.
struct HairSkin {
    std::vector<Vec3> p, n;
    std::vector<uint32_t> tri;
    Vec3 head, chest;                       // where the two bones are
    Vec3 at(const HairRoot& r) const {
        const Vec3 &a = p[tri[r.tri*3]], &b = p[tri[r.tri*3 + 1]], &c = p[tri[r.tri*3 + 2]];
        return a + (b - a)*r.u + (c - a)*r.v;
    }
};

struct HairAsset {
    std::string name;
    std::vector<HairRoot> guideRoot, strandRoot;
    std::vector<HairF4> rest, aim;          // guides x kHairPoints, see hairStep()
    std::vector<float>  seg, phase;         // per guide: metres between points; a number of its own
    std::vector<HairStrand> strand;         // shuffled: the first n are an even sample
    HairSolid head, trunk;

    int guides() const { return (int)seg.size(); }
    bool save(const std::string& path) const;
    bool load(const std::string& path, std::string& error);
    // Moves every root to its place on this skin and makes the solids anew. The
    // guides go along and are pushed out of the head where it is larger.
    void layOn(const HairSkin& skin);
};

HairSolid makeHairSolid(const HairSkin& skin, const Vec3& origin, const Vec3& lo, const Vec3& hi, float cell, float yLow, float yHigh);

} // namespace pm
