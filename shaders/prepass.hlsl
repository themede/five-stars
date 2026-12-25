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
#include "common.hlsli"

struct SkinIn
{
    float3 pos    : POSITION;
    float3 nrm    : NORMAL;
    float3 col    : COLOR;
    uint4  bones  : BLENDINDICES;
    float4 weight : BLENDWEIGHT;
    float4 mat    : TEXCOORD0;   // x roughness, y metallic, w slice
    float2 uv     : TEXCOORD1;
};

struct StaticIn
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float2 uv : TEXCOORD1;
    float4 tan : TANGENT;
};

struct VSOut
{
    float4 clip  : SV_POSITION;
    float3 nrm   : TEXCOORD0;
    float3 zrm   : TEXCOORD1;    // x view depth, y roughness, z metallic
    float3 wpos  : TEXCOORD2;
    float2 uv    : TEXCOORD3;
    float  slice : TEXCOORD4;
};

// Distance along the camera's forward axis, not the distance to the camera.
// That is what makes the ray reconstruction later a plain multiply.
float viewDepth(float3 worldPos)
{
    return dot(worldPos - gCamPos.xyz, gCamFwd.xyz);
}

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
    o.nrm = n;
    o.zrm  = float3(viewDepth(p), i.mat.x, i.mat.y);
    o.wpos = p;
    o.uv = i.uv;
    o.slice = i.mat.w;
    o.clip = mul(float4(p, 1.0), gViewProj);
    return o;
}

VSOut VSStatic(StaticIn i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.nrm = normalize(mul(float4(i.nrm, 0.0), gWorld).xyz);
    bendTree(wp,o.nrm,i.pos,i.uv,i.tan);
    anchorSeabed(wp,o.nrm,i.uv);
    o.zrm = float3(viewDepth(wp), gMaterial.x, gMaterial.y);
    o.wpos = wp;
    o.uv = 0.0;
    o.slice = 0.0;
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

float4 PSMain(VSOut i) : SV_Target
{
    if (hairCardClip(i.uv, i.slice)) clip(-1);
    if (offshoreBed()) clipOffshore(i.wpos.xz);
    float3 N = normalize(i.nrm);
    float  rough = i.zrm.y;
    float  metal = i.zrm.z;

    // Weather HAS to be applied here, through the very same function the shading
    // pass uses. Rain is what turns a roughness of 0.9 into 0.08, and the
    // reflections decide whether to trace from this buffer - leave it out and a
    // wet street reports itself as dry chalk and gets no reflection at all.
    // Metallic travels with it: snow kills the metal, and SSR has to see that.
    float3 ignored = 1.0;
    applyWeatherSurface(ignored, rough, metal, N, i.wpos);

    // Water reads this depth to trace its own reflection. The later SSR
    // pass would otherwise reflect the swimmer again using the normal of
    // the submerged bed or equipment. Keep depth, reject only that ray.
    if (waterExists())
    {
        float2 q = i.wpos.xz-gBasin.xy;
        bool pool = gBasin.w>0 && dot(q,q)<gBasin.w*gBasin.w && i.wpos.y<gBasin.z;
        bool sea = i.wpos.y<gWaterParams.x+.08 && waterStillDepth(i.wpos.xz)>0;
        if (sea || pool) { rough = 1; metal = 0; }
    }

    // The detail maps also modulate roughness and are deliberately NOT applied:
    // this buffer decides how blurry a reflection is, and a per-texel wobble at
    // that scale would only make the reflection boil.
    return float4(octEncode(N), packRoughMetal(rough, metal), i.zrm.x);
}
