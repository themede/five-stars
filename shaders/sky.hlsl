// Fullscreen sky. No vertex buffer - the triangle is generated from SV_VertexID.
#include "common.hlsli"

struct VSOut
{
    float4 clip : SV_POSITION;
    float2 ndc  : TEXCOORD0;
};

VSOut VSMain(uint vid : SV_VertexID)
{
    VSOut o;
    float2 p = float2((vid << 1) & 2, vid & 2);   // (0,0) (2,0) (0,2)
    o.ndc  = p * 2.0 - 1.0;
    o.clip = float4(o.ndc, 1.0, 1.0);             // far plane
    return o;
}

float2 skyUV(float2 ndc) { return ndc*float2(.5,-.5)+.5; }

float2 PSSunMask(VSOut i) : SV_Target
{
    return projectClouds(maskCentre() + (skyUV(i.ndc)-.5)*4096.0);
}

float3 skyRay(float2 ndc)
{
    return normalize(gCamFwd.xyz + gCamRight.xyz*(ndc.x*gCamRight.w)
                                 + gCamUp.xyz*(ndc.y*gCamUp.w));
}

float3 sampleSky(VSOut i, float3 dir)
{
    // TAA averages different depths along the ray. With TAA off the pattern
    // stays still. The spatial offset breaks up bands on shallow rays.
    float jitter = frac(52.9829189 * frac(dot(i.clip.xy, float2(0.06711056, 0.00583715))) + gCamFwd.w);
    return skyColour(dir, jitter);
}

float4 finishSky(float3 c, float3 dir)
{
    // The narrow discharge must not be blurred into the cloud history.
    c += lightning(dir);
    // From under the surface there is no sky, only the far water: the mesh
    // covers most of the view, and this is what fills in past its edge.
    if (gWaterParams.z > 0.001)
    {
        float3 deep = underwaterScatter(dir, 30);
        c = lerp(c, deep, saturate(gWaterParams.z));
    }
    return float4(c, 1.0);
}

[earlydepthstencil]
float4 PSMain(VSOut i) : SV_Target
{
    float3 d = skyRay(i.ndc);
    return finishSky(gWaterParams.z >= 1.0 ? 0.0 : sampleSky(i,d), d);
}

cbuffer CBSky : register(b11)
{
    row_major float4x4 gPreviousSkyViewProj;
    float4 gSkyDrift; // xy previous minus current drift, z feedback
};
Texture2D<float4> gOldSky : register(t4);
Texture2D<float4> gSkyInput : register(t6); // prepass depth or filtered sky

float4 PSHalfSky(VSOut i) : SV_Target
{
    float2 uv = skyUV(i.ndc);
    // Four solid depth samples mean none of the covered pixels needs sky.
    if (all(gSkyInput.GatherAlpha(gAirClamp,uv) > 0.0)) return 0;
    float3 d = skyRay(i.ndc);
    float3 colour = sampleSky(i,d);
    if (gSkyDrift.z > 0.0)
    {
        float t = clamp((cloudBase(gClouds.x) + .4*cloudDepth - gCamPos.y) / max(.035,d.y), 1, 18000);
        float3 world = gCamPos.xyz + d*t;
        world.xz += gSkyDrift.xy;
        float4 prev = mul(float4(world,1),gPreviousSkyViewProj);
        float2 uvPrev = skyUV(prev.xy / max(prev.w,.001));
        if (prev.w > .001 && all(uvPrev>0) && all(uvPrev<1))
        {
            float4 old = gOldSky.SampleLevel(gAirClamp,uvPrev,0);
            float3 prior = old.rgb / max(.001,old.a);
            float change = length(colour - prior) / (.08 + length(colour));
            float weight = gSkyDrift.z * old.a * (1.0 - smoothstep(.08,.38,change));
            colour = lerp(colour,prior,weight);
        }
    }
    return float4(colour,1);
}

[earlydepthstencil]
float4 PSSkyResolve(VSOut i) : SV_Target
{
    float3 d = skyRay(i.ndc);
    float4 sky = gSkyInput.SampleLevel(gAirClamp,skyUV(i.ndc),0);
    // Normalize the valid taps along silhouettes. A subpixel MSAA gap can
    // be hidden from all four samples of the resolved prepass.
    float3 colour = sky.rgb / max(.001,sky.a);
    [branch] if (sky.a < .001) colour = sampleSky(i,d);
    return finishSky(colour,d);
}
