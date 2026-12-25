// =============================================================================
//  rt_screen.hlsli - what the ray passes and their denoiser share: the
//  constants of render/RtEffects.cpp and the depth prepass read back.
// =============================================================================
#ifndef PM_RT_SCREEN_HLSLI
#define PM_RT_SCREEN_HLSLI
#include "common.hlsli"

cbuffer CBRt : register(b10)
{
    float4 gRtScreen;                       // xy 1/size, zw size
    float4 gRtFrame;                        // x frame number, y 1 = throw the history away
    float4 gRtTrace;                        // x bounce on, y occlusion reach, z roughest mirror, w debug view
    float4 gRtFilter;                       // see rt_denoise.hlsl
    row_major float4x4 gRtPrevViewProj;
    float4 gRtPrevCam;                      // xyz last frame's camera
    float4 gRtPrevRight, gRtPrevUp, gRtPrevFwd;   // its axes, scaled to a view depth of one
    float4 gRtPrevCam2;                     // xy its TAA nudge
};

Texture2D gRtGeo  : register(t11);          // the prepass: rg octahedral normal, b roughness and metal, a view depth

struct FullOut { float4 clip : SV_POSITION; };
FullOut VSFullscreen(uint vid : SV_VertexID)
{
    FullOut o;
    const float2 p = float2((vid << 1) & 2, vid & 2);
    o.clip = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    return o;
}

float ign(float2 p) { return frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715)))); }

float3 rtOctDecode(float2 e)
{
    float3 n = float3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

// The ray through a pixel, its forward part exactly one. The projection was
// nudged for TAA, and the nudge travels in gViewProj: undone here, or a ray
// would start up to half a pixel beside its surface.
float3 rtRay(float2 px)
{
    float2 ndc = float2(px.x * gRtScreen.x * 2.0 - 1.0, 1.0 - px.y * gRtScreen.y * 2.0);
    ndc -= gRt.zw;
    return gCamFwd.xyz + gCamRight.xyz * (ndc.x * gCamRight.w) + gCamUp.xyz * (ndc.y * gCamUp.w);
}

struct RtPixel { float3 P, N, ray; float z, rough, metal; };
RtPixel rtPixelAt(float2 px)
{
    const float4 g = gRtGeo.Load(int3((int2)px, 0));
    RtPixel p;
    p.z = g.a;
    const float3 r = rtRay(px);
    p.P = gCamPos.xyz + r * g.a;
    p.ray = normalize(r);
    p.N = rtOctDecode(g.rg);
    p.metal = g.b < 0.0 ? 1.0 : 0.0;
    p.rough = g.b < 0.0 ? -g.b - 1.0 : g.b;
    return p;
}
#endif
