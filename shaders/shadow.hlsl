// Depth-only pass rendered from the sun into the shadow map.
#include "passes.hlsli"

struct SkinIn
{
    float3 pos    : POSITION;
    float3 nrm    : NORMAL;
    float3 col    : COLOR;
    uint4  bones  : BLENDINDICES;
    float4 weight : BLENDWEIGHT;
    float4 mat    : TEXCOORD0;
    float2 uv     : TEXCOORD1;
};

struct VSOut
{
    float4 clip  : SV_POSITION;
    float2 uv    : TEXCOORD0;
    float  slice : TEXCOORD1;
};

VSOut VSSkin(SkinIn i)
{
    VSOut o;
    float3 bindPos = i.pos;
    float3 bindNrm = i.nrm;
    applyFaceMotion(bindPos, bindNrm, i.mat.w);
    float3 dummy = bindNrm;
    applyFingerCurl(bindPos, bindNrm, dummy, i.mat.w);
    float3 p, n;
    skin(i.weight, i.bones, bindPos, bindNrm, p, n);
    applyClothBunch(p, n, i.mat.w);
    o.clip = mul(float4(p, 1.0), gShadowViewProj);
    o.uv = i.uv;
    o.slice = i.mat.w;
    return o;
}

VSOut VSStatic(PMVertex i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.clip = mul(float4(wp, 1.0), gShadowViewProj);
    o.uv = surfaceUv(i.uv, i.nrm, i.tan, (float3x3)gWorld);
    o.slice = 0.0;
    return o;
}

VSOut VSInst(PMVertex i, PMInstance inst)
{
    VSOut o;
    float3 wp = instancePoint(inst, i.pos);
    wp = swayPoint(wp, instanceOrigin(inst), gFx.z, gCamPos.w);
    o.clip = mul(float4(wp, 1.0), gShadowViewProj);
    o.uv = surfaceUv(i.uv, i.nrm, i.tan, instanceBasis(inst));
    o.slice = 0.0;
    return o;
}

void PSMain(VSOut i)
{
    if (hairCardClip(i.uv, i.slice)) clip(-1);
}

void PSCut(VSOut i)
{
    clip(surfaceAlpha(i.uv) - gFx.x);
}
