// Depth-only pass rendered from the sun into the shadow map.
#include "common.hlsli"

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

struct StaticIn
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float3 col : COLOR;
    float2 uv : TEXCOORD1;
    float4 tan : TANGENT;
};

VSOut VSSkin(SkinIn i)
{
    VSOut o;
    float3 bindPos = i.pos;
    float3 bindNrm = i.nrm;
    applyFaceMotion(bindPos, bindNrm, i.mat.w);
    applyHairMotion(bindPos, i.mat.w, i.col);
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

VSOut VSStatic(StaticIn i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    float3 n = normalize(mul(float4(i.nrm, 0.0), gWorld).xyz);
    bendTree(wp,n,i.pos,i.uv,i.tan);
    anchorSeabed(wp,n,i.uv);
    o.clip = mul(float4(wp, 1.0), gShadowViewProj);
    o.uv = 0.0;
    o.slice = 0.0;
    return o;
}

void PSMain(VSOut i)
{
    if (hairCardClip(i.uv, i.slice)) clip(-1);
}
