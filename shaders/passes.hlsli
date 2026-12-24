// =============================================================================
//  passes.hlsli - what a module's own program has to produce, pass by pass.
//
//  A module registers a file with Renderer::registerProgram and writes up to
//  three pairs of entry points in it:
//
//    scene     VS(...) -> SV_POSITION ...   PS -> float4 SV_Target
//              rgb = linear radiance, never clamped; a = 1.
//    prepass   PS -> float4 SV_Target, made by packPrepass(). Must move the
//              vertices EXACTLY as the scene entry does: the scene pass tests
//              against the depth written here.
//    shadow    VS writes mul(float4(world, 1), gShadowViewProj). A pixel shader
//              only if it clips.
//
//  Registers a module may use without asking:
//    t10..t19 textures, s4 and s5 samplers, b9 and b11 constant buffers.
//  t10..t16 are the material scans of pbr.hlsli: a shader that calls
//  applySurface() and its friends cannot have them. The compiler drops what an
//  entry point does not read, so sharing the numbers costs nothing. Both stages
//  see one table: a texture the vertex shader reads has its slot to itself too.
//  s2 (anisotropic wrap) is bound from the first scene pass on.
// =============================================================================
#ifndef PM_PASSES_HLSLI
#define PM_PASSES_HLSLI
#include "common.hlsli"

// The vertex and the instance, as Renderer lays them out.
struct PMVertex
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float3 col : COLOR;
    float2 uv  : TEXCOORD1;
    float4 tan : TANGENT;
};

struct PMInstance
{
    float4 r0   : INSTANCE0;
    float4 r1   : INSTANCE1;
    float4 r2   : INSTANCE2;
    float4 tint : INSTANCE3;   // rgb colour, w whatever the module put there
};

float3 instancePoint(PMInstance i, float3 p)
{
    float4 q = float4(p, 1.0);
    return float3(dot(i.r0, q), dot(i.r1, q), dot(i.r2, q));
}
float3 instanceVector(PMInstance i, float3 v)
{
    return float3(dot(i.r0.xyz, v), dot(i.r1.xyz, v), dot(i.r2.xyz, v));
}
float3 instanceOrigin(PMInstance i) { return float3(i.r0.w, i.r1.w, i.r2.w); }
float3x3 instanceBasis(PMInstance i)
{
    // Row vector convention, like gWorld: rows are the images of the axes.
    return float3x3(i.r0.x, i.r1.x, i.r2.x,
                    i.r0.y, i.r1.y, i.r2.y,
                    i.r0.z, i.r1.z, i.r2.z);
}

// ------------------------------------------------------------- prepass ------
// Distance along the camera's forward axis, not the distance to the camera.
// That is what makes the ray reconstruction later a plain multiply.
float viewDepth(float3 worldPos) { return dot(worldPos - gCamPos.xyz, gCamFwd.xyz); }

// Octahedral normal encoding: a unit vector folded onto a square. Two channels
// instead of three, and the error at 16 bits is far below anything a reflection
// or an occlusion term can show.
float2 octEncode(float3 n)
{
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;
}

// N in world space. The one target of the prepass, as prepass.hlsl packs it.
float4 packPrepass(float3 N, float roughness, float metallic, float3 worldPos)
{
    return float4(octEncode(normalize(N)), packRoughMetal(roughness, metallic), viewDepth(worldPos));
}

#endif
