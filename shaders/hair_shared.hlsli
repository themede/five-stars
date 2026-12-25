// hair_shared.hlsli - what hair_cs.hlsl and hair.hlsl both know. The same structs
// are written out in src/render/StrandHair.cpp; change them together.
#ifndef PM_HAIR_SHARED
#define PM_HAIR_SHARED

struct HairStrandRaw { float3 root; uint g01, g2seed, share, look, spare; };   // HairStrand in HairAsset.h

uint64_t hairAddr(uint2 a) { return ((uint64_t)a.y << 32) | (uint64_t)a.x; }
float hairHash(uint n)
{
    n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 0x27d4eb2du; n ^= n >> 15;
    return (float)(n & 0xffffffu) / 16777216.0;
}
#endif
