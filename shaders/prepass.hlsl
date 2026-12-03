// =============================================================================
//  prepass.hlsl - depth, normals and roughness, written before anything is shaded.
//
//  One RGBA16F target, packed:
//      rg  world normal, octahedral
//      b   roughness, or -(roughness+1) when the surface is metal
//      a   VIEW SPACE DEPTH, linear
//
//  Two decisions worth keeping in mind. The depth is linear rather than the
//  hardware depth buffer: a hardware buffer is non linear and needs the
//  projection constants to invert, while a linear depth sitting in the same
//  fetch as the normal lets every screen space pass reconstruct a world
//  position with one texture read and no matrices.
//
//  And the normal is octahedral rather than three plain channels. That is what
//  frees the third channel for roughness, which is what lets the reflections
//  know how sharp to be - without a second render target and a second resolve.
//
//  The pass also fills the real depth buffer, so the shading pass that follows
//  gets early-Z for free.
// =============================================================================
#include "passes.hlsli"

struct SkinIn
{
    float3 pos    : POSITION;
    float3 nrm    : NORMAL;
    uint4  bones  : BLENDINDICES;
    float4 weight : BLENDWEIGHT;
    float4 mat    : TEXCOORD0;   // x roughness, y metallic, w slice
    float2 uv     : TEXCOORD1;
};

struct VSOut
{
    float4 clip  : SV_POSITION;
    float3 nrm   : TEXCOORD0;
    float2 rm    : TEXCOORD1;    // x roughness, y metallic
    float3 wpos  : TEXCOORD2;
    float2 uv    : TEXCOORD3;
    float  slice : TEXCOORD4;
    float3 prev  : TEXCOORD5;    // where this point was last frame, world space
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

    // The same point under last frame's palette. The cloth bunching and the
    // face are left at this frame's shape: millimetres, and they cancel.
    float4x4 m = gPrevBones[i.bones.x] * i.weight.x;
    m += gPrevBones[i.bones.y] * i.weight.y;
    m += gPrevBones[i.bones.z] * i.weight.z;
    m += gPrevBones[i.bones.w] * i.weight.w;
    float3 before = mul(float4(bindPos, 1.0), m).xyz;
    float3 skinned = p;

    applyClothBunch(p, n, i.mat.w);
    o.nrm = n;
    o.rm  = float2(i.mat.x, i.mat.y);
    o.wpos = p;
    o.prev = before + (p - skinned);
    o.uv = i.uv;
    o.slice = i.mat.w;
    o.clip = mul(float4(p, 1.0), gViewProj);
    return o;
}

VSOut VSStatic(PMVertex i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.nrm = normalize(mul(float4(i.nrm, 0.0), gWorld).xyz);
    o.rm = float2(gMaterial.x, gMaterial.y);
    o.wpos = wp;
    o.prev = mul(float4(i.pos, 1.0), gPrevWorld).xyz;
    o.uv = surfaceUv(i.uv, i.nrm, i.tan, (float3x3)gWorld);
    o.slice = 0.0;
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

VSOut VSInst(PMVertex i, PMInstance inst)
{
    VSOut o;
    float3 wp = instancePoint(inst, i.pos);
    wp = swayPoint(wp, instanceOrigin(inst), gFx.z, gCamPos.w);
    o.nrm = normalize(instanceVector(inst, i.nrm));
    o.rm = float2(gMaterial.x, gMaterial.y);
    o.wpos = wp;
    o.prev = wp;
    o.uv = surfaceUv(i.uv, i.nrm, i.tan, instanceBasis(inst));
    o.slice = 0.0;
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

PrepassOut shade(VSOut i, float3 N)
{
    float rough = i.rm.x;
    float metal = i.rm.y;

    // Weather goes through the very same function the shading pass uses, so the
    // buffer and the picture agree about what is wet.
    float3 ignored = 1.0;
    applyWeatherSurface(ignored, rough, metal, N, i.wpos);

    // The detail maps also modulate roughness and are deliberately NOT applied:
    // this buffer decides how blurry a reflection is, and a per-texel wobble at
    // that scale would only make the reflection boil.
    return packPrepass(N, rough, metal, i.wpos, i.prev);
}

PrepassOut PSMain(VSOut i, bool front : SV_IsFrontFace)
{
    if (hairCardClip(i.uv, i.slice)) clip(-1);
    float3 N = normalize(i.nrm);
    if (gFx.w > 0.5 && !front) N = -N;
    return shade(i, N);
}

// Leaves, grilles, anything with holes in it.
PrepassOut PSCut(VSOut i, bool front : SV_IsFrontFace)
{
    clip(surfaceAlpha(i.uv) - gFx.x);
    float3 N = normalize(i.nrm);
    if (gFx.w > 0.5 && !front) N = -N;
    return shade(i, N);
}
