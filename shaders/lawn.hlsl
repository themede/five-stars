// =============================================================================
//  lawn.hlsl - the park's ground (terrain.hlsl) laid on any lawn of the city.
//
//  A tile of two metres is an instance: one square in the middle of a lawn, a fine
//  grid where it follows an edge down to the pavement. How high it lies comes from
//  the masks, which are a window of 256 metres that goes with the eye and is painted
//  as it goes (src/world/NyLawnField.h).
// =============================================================================
#define PM_LAWN
#define PM_LAWN_NEAR 86.0        // NyLawnField.cpp: kNear, kFar
#define PM_LAWN_FAR  104.0
#include "terrain.hlsl"

struct LawnIn { float4 at : TEXCOORD0; };       // x, z of the low corner, squares along a side, spare

VSOut VSLawn(uint vid : SV_VertexID, LawnIn i)
{
    const uint n = (uint)i.at.z, w = n + 1;
    const float2 p = i.at.xy + float2((float)(vid % w), (float)(vid / w)) * (2.0 / (float)n);
    VSOut o;
    o.wpos = float3(p.x, terLand(terFields(p)), p.y);
    o.nrm = float3(0, 1, 0);
    [branch] if (n > 1)
    {
        const float e = 0.25;
        float x = terLand(terFields(p + float2(e, 0))) - terLand(terFields(p - float2(e, 0)));
        float z = terLand(terFields(p + float2(0, e))) - terLand(terFields(p - float2(0, e)));
        // Outside of what is painted the height is nothing at all: no slope from there.
        if (abs(x) < 0.2 && abs(z) < 0.2) o.nrm = normalize(float3(-x, 2.0 * e, -z));
    }
    o.clip = mul(float4(o.wpos, 1.0), gViewProj);
    return o;
}
