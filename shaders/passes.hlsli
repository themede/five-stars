// =============================================================================
//  passes.hlsli - what a module's own program has to produce, pass by pass.
//
//  A module registers a file with Renderer::registerProgram and writes up to
//  three pairs of entry points in it:
//
//    scene     VS(...) -> SV_POSITION ...   PS -> float4 SV_Target
//              rgb = linear radiance, never clamped; a = packReflect(roughness,
//              metallic), or 1 for "no screen space reflection here".
//    prepass   PS -> PrepassOut. Must move the vertices EXACTLY as the scene
//              entry does: the scene pass tests against the depth written here.
//    shadow    VS writes mul(float4(world, 1), gShadowViewProj). A pixel shader
//              only if it clips.
//
//  Registers a module may use without asking:
//    t20..t31 textures, s5..s7 samplers, b9 and b13 constant buffers.
//  Everything below that belongs to the engine and is bound in every pass
//  (s2 = anisotropic wrap is usable in the shadow pass as well).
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

// Wind sway of a plant: nothing at the foot, gFx.z metres for every metre of
// height in a fresh breeze, and two frequencies so a row of them does not march.
float3 swayPoint(float3 wp, float3 origin, float amount, float time)
{
    if (amount <= 0.0) return wp;
    float h = max(wp.y - origin.y, 0.0);
    float2 w = gWind.xz;
    float speed = length(w);
    float2 dir = speed > 0.05 ? w / speed : float2(1.0, 0.0);
    float phase = dot(origin.xz, float2(0.71, 1.13));
    float slow = sin(time * 1.1 + phase);
    float fast = sin(time * 3.7 + phase * 2.3 + wp.x * 1.9 + wp.z * 1.4);
    float bend = amount * pow(h, 1.2) * saturate(0.10 + speed * 0.10);
    wp.xz += dir * bend * (0.55 + 0.45 * slow) + float2(-dir.y, dir.x) * bend * 0.35 * fast;
    wp.y  -= bend * bend * 0.35;
    return wp;
}

// ------------------------------------------------------------- prepass ------
struct PrepassOut
{
    float4 geo : SV_Target0;   // rg octahedral normal, b roughness/metal, a view depth
    float2 vel : SV_Target1;   // uv now minus uv last frame
};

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

float2 velocityOf(float3 worldNow, float3 worldBefore)
{
    float4 a = mul(float4(worldNow, 1.0), gViewProjClean);
    float4 b = mul(float4(worldBefore, 1.0), gPrevViewProj);
    if (b.w <= 1e-4) return float2(0.0, 0.0);
    float2 na = a.xy / max(a.w, 1e-4), nb = b.xy / b.w;
    return float2(na.x - nb.x, nb.y - na.y) * 0.5;
}

// N world space, worldBefore = worldNow for anything that does not move.
PrepassOut packPrepass(float3 N, float roughness, float metallic, float3 worldNow, float3 worldBefore)
{
    PrepassOut o;
    o.geo = float4(octEncode(normalize(N)), packRoughMetal(roughness, metallic), viewDepth(worldNow));
    o.vel = velocityOf(worldNow, worldBefore);
    return o;
}

#endif
