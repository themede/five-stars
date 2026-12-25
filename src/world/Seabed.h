#pragma once
#include "../core/Math.h"
#include <array>

namespace pm {
struct SimpleMeshData;

namespace seabed {
constexpr int variants = 8;
constexpr float tileSize = 12.f;

inline unsigned tileKey(int x, int z) {
    unsigned key = unsigned(x)*0x9e3779b9u ^ unsigned(z)*0x85ebca6bu ^ 0x57ea91u;
    key ^= key>>16;
    key *= 0x7feb352du;
    key ^= key>>15;
    return key;
}

struct Random {
    unsigned seed;
    float unit() {
        seed = seed*1664525u + 1013904223u;
        return float(seed>>8)/16777216.f;
    }
    Vec3 radial(float radius) {
        const float a=TWO_PI*unit();
        return Vec3(std::cos(a),0,std::sin(a))*radius;
    }
    Vec3 point() {
        const float x=unit()-.5f, z=unit()-.5f;
        return Vec3(x,0,z)*tileSize;
    }
};

// Collision and mesh construction use the same ellipses, independent of
// graphics settings and without having to create the Vulkan meshes first.
struct Rock {
    Vec3 centre, axis;
    float radius, width, height;
};
inline Rock formRock(Random& rng, Vec3 centre, float r) {
    return {centre,rng.radial(1),r,r*(.58f+.35f*rng.unit()),r*(.34f+.48f*rng.unit())};
}
using RockField=std::array<Rock,66>;
inline const RockField& rocks(unsigned variant) {
    static const auto fields=[] {
        std::array<RockField,variants> result;
        for (int v=0; v<variants; ++v) {
            Random rng{tileKey(v,-936)};
            auto it=result[v].begin();
            for (int j=0; j<6; ++j) {
                const Vec3 centre=rng.point();
                const float r=.33f+.58f*rng.unit();
                *it++=formRock(rng,centre,r);
                for (int k=0; k<10; ++k) {
                    const float s=.08f+.49f*rng.unit();
                    const Vec3 pos=centre+rng.radial(r*(.65f+1.42f*rng.unit()));
                    *it++=formRock(rng,pos,r*s);
                }
            }
        }
        return result;
    }();
    return fields[variant%variants];
}

// Local Y is the height above the analytic bed. UV.x = -1 stone,
// -2 sponge, -3 sea fan, 0..1 along eelgrass and 4..5 along kelp.
void buildTile(unsigned variant, SimpleMeshData& out, bool vegetation=true, bool fauna=true);
// Shoal vertices carry 2 + distance along each fish and its index in the group.
void buildShoal(SimpleMeshData& out);
// Ray UVs contain 7 + rest X and rest Z for the wing wave and markings.
void buildRay(SimpleMeshData& out);
} // namespace seabed
} // namespace pm
