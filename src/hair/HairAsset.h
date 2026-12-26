// =============================================================================
//  HairAsset.h - one piece of hair: a hairstyle, a pair of brows, lashes, a
//  beard. Guides, hairs between them, and the head and shoulders they must not
//  enter. docs/anatomy/HAIR.md, section 2.
//
//  All points are metres in the bind pose, relative to the head bone (trunk: to
//  the chest bone). A piece is grown on one head; layOn() moves it to another by
//  the nearest skin. Face pieces are held to the skin by faceHold().
// =============================================================================
#pragma once
#include "../core/Math.h"
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

constexpr int kHairPoints = 16;             // HAIR_N of shaders/hair_sim.hlsli

enum class HairKind : uint32_t { Scalp, Brow, Lash, Beard, Count };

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
    uint32_t kind = 0;                      // HairKind; set when the pieces of a head are put together
};
static_assert(sizeof(HairStrand) == 32, "hair_cs.hlsl reads 32 bytes");

// Distance to a solid on a grid; negative inside.
struct HairSolid {
    Vec3 lo; float cell = 0.006f; int n[3] = { 0, 0, 0 };
    std::vector<float> d;
    float at(const Vec3& p) const;          // 1 outside the grid
    Vec3  out(const Vec3& p) const;
};

// The line hair starts at, millimetres above the pupils by the direction seen from the middle of
// the head: the same curve the portraits were painted with (portrait/head.h hairline()), stretched to
// this head by the height of its crown.
inline float hairLine(float az, bool woman) {
    auto s = [](float a, float b, float x) { return smoothstep01((x - a)/(b - a)); };
    return woman ? 70 - 31*s(.10f,.78f,az) - 35*s(.84f,1.36f,az) + 13*s(1.39f,1.66f,az) - 78*s(1.76f,2.68f,az)
                 : 67 - 9*s(.3f,.89f,az) - 54*s(.87f,1.36f,az) + 13*s(1.39f,1.66f,az) - 78*s(1.76f,2.68f,az);
}
// Metres a point of the skin (bind pose, world) lies above that line; less than 0: none grows.
inline float aboveHairLine(const Vec3& p, float eyeY, bool woman) {
    const float mm = woman ? .001030f : .001085f, x = std::fabs(p.x)/(woman ? .000900f : .000950f), z = p.z/mm;
    return p.y - eyeY - hairLine(std::atan2(x/74.f, (z + 7)/92.f), woman)*mm;
}

// The skin of a person in the bind pose, world coordinates of the bind pose.
struct HairSkin {
    std::vector<Vec3> p, n;
    std::vector<uint32_t> tri;
    Vec3 head, chest;                       // where the two bones are
};

struct HairAsset {
    std::string name;
    HairKind kind = HairKind::Scalp;
    int   points = 24;                      // of a drawn hair: long ones need more
    float width = 1.0f;                     // thickness against the person's own hair
    float curl = 0, curlLong = .03f;        // hairs of a lock wind round it: how far out, metres, and how long a turn is
    std::vector<HairF4> rest, aim;          // guides x kHairPoints, see hairStep()
    std::vector<float>  seg, phase, hold;   // per guide: metres between points; a number of its own; points held in place from the root on
    std::vector<uint32_t> by;               // guides x kHairPoints x 2: the points of other locks beside each point, ~0 = none
    std::vector<HairStrand> strand;         // shuffled: the first n are an even sample
    HairSolid head, trunk;                  // scalp only

    int  guides() const { return (int)seg.size(); }
    bool save(const std::string& path) const;
    bool load(const std::string& path, std::string& error);
    // Moves the piece to another skin and makes the solids anew: every root goes
    // to the nearest skin, its hair with it.
    void layOn(const HairSkin& skin);
};

HairSolid makeHairSolid(const HairSkin& skin, const Vec3& origin, const Vec3& lo, const Vec3& hi, float cell, float yLow, float yHigh);
// The solids every scalp piece of this person shares.
void makeHairSolids(const HairSkin& skin, HairSolid& head, HairSolid& trunk);

// Which skin a guide of the face stands on: the corners of the triangle and the place in it.
struct HairHold { uint32_t v[3] = { 0, 0, 0 }; float a = 1, b = 0; };
// The nearest triangle of a mesh to every point.
std::vector<HairHold> faceHold(const std::vector<Vec3>& points, const std::vector<Vec3>& mesh, const std::vector<uint32_t>& tri);

} // namespace pm
