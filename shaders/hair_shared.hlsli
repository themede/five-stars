// hair_shared.hlsli - what hair_cs.hlsl, hair_face.hlsl and hair.hlsl all know. The same
// structs are written out in src/render/StrandHair.cpp; change them together.
#ifndef PM_HAIR_SHARED
#define PM_HAIR_SHARED

struct HairStrandRaw { float3 root; uint g01, g2seed, share, look, kind; };   // HairStrand in HairAsset.h

// What one dispatch works on: a piece of hair of this head (scalp, brows, lashes, beard).
struct HairPush
{
    uint64_t frame;
    uint strand0, strands;        // which hairs
    uint points, line0;           // points of a hair as drawn now, and where its first one goes
    uint guide0, guides;
    uint kind, every;             // HairKind; every n-th hair fills the light grid
};

uint64_t hairAddr(uint2 a) { return ((uint64_t)a.y << 32) | (uint64_t)a.x; }
float hairHash(uint n)
{
    n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 0x27d4eb2du; n ^= n >> 15;
    return (float)(n & 0xffffffu) / 16777216.0;
}
#endif
