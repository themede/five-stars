// =============================================================================
//  ibl.hlsl - building the environment that lights everything.
//
//  There is no HDRI file in this engine and there does not need to be: the sky
//  is already an analytic function, so the environment is captured from
//  skyAmbient(), the same sky without the disc and with the skyline in it. That means the lighting is never out of sync with the
//  background - when the weather engine turns the sky to storm grey, the
//  ambient on the character goes grey in the same frame.
//
//  Four passes, in order:
//    PSSkyFace     one cube face of raw sky radiance
//    PSPrefilter   GGX prefilter, one mip per roughness
//    PSIrradiance  cosine convolution for the diffuse term
//    PSBrdfLut     the split sum DFG term, view independent, built once
// =============================================================================
#include "common.hlsli"

#define IBL_PI 3.14159265359

cbuffer CBIbl : register(b5)
{
    float4 gIblGen;      // x = face, y = roughness, z = source mip, w = source size
    float4 gIblParams;   // unused here
};

TextureCube  gSrcCube : register(t4);
SamplerState gSamp    : register(s1);

struct VSOut
{
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD0;
};

VSOut VSFullscreen(uint vid : SV_VertexID)
{
    VSOut o;
    float2 p = float2((vid << 1) & 2, vid & 2);
    o.uv   = p;
    o.clip = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    return o;
}

// D3D cube face order: +X -X +Y -Y +Z -Z.
float3 faceDirection(int face, float2 uv)
{
    float2 st = uv * 2.0 - 1.0;
    st.y = -st.y;
    if (face == 0) return normalize(float3( 1.0,  st.y, -st.x));
    if (face == 1) return normalize(float3(-1.0,  st.y,  st.x));
    if (face == 2) return normalize(float3( st.x,  1.0, -st.y));
    if (face == 3) return normalize(float3( st.x, -1.0,  st.y));
    if (face == 4) return normalize(float3( st.x, st.y,  1.0));
    return                normalize(float3(-st.x, st.y, -1.0));
}

// ------------------------------------------------------------ sky capture ---
float4 PSSkyFace(VSOut i) : SV_Target
{
    return float4(skyAmbient(faceDirection((int)gIblGen.x, i.uv)), 1.0);
}

// ------------------------------------------------------------- sampling -----
float radicalInverseVdC(uint bits)
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10;
}

float2 hammersley(uint i, uint n)
{
    return float2(float(i) / float(n), radicalInverseVdC(i));
}

// Local copies of the two BRDF terms. pbr.hlsli is not included here on
// purpose: it declares the IBL textures this file is busy producing, and a
// shader that both writes and reads them is a cycle waiting to happen.
float D_GGX_IBL(float NoH, float alpha)
{
    float a = NoH * alpha;
    float k = alpha / max(1.0 - NoH * NoH + a * a, 1e-7);
    return k * k * (1.0 / IBL_PI);
}

float V_Smith_IBL(float NoV, float NoL, float alpha)
{
    float a2 = alpha * alpha;
    float lv = NoL * sqrt(NoV * NoV * (1.0 - a2) + a2);
    float ll = NoV * sqrt(NoL * NoL * (1.0 - a2) + a2);
    return 0.5 / max(lv + ll, 1e-6);
}

float3x3 basisFrom(float3 n)
{
    float3 up = abs(n.z) < 0.999 ? float3(0, 0, 1) : float3(1, 0, 0);
    float3 tx = normalize(cross(up, n));
    float3 ty = cross(n, tx);
    return float3x3(tx, ty, n);
}

float3 importanceSampleGGX(float2 xi, float alpha)
{
    float phi = 2.0 * IBL_PI * xi.x;
    float cosTheta = sqrt((1.0 - xi.y) / (1.0 + (alpha * alpha - 1.0) * xi.y));
    float sinTheta = sqrt(max(1.0 - cosTheta * cosTheta, 0.0));
    return float3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
}

// ------------------------------------------------------------- prefilter ----
// The usual N = V = R simplification: it is what makes a single cubemap usable
// for every view direction, at the cost of losing the stretched grazing
// reflection. Everyone ships this.
#define PREFILTER_SAMPLES 128u

float4 PSPrefilter(VSOut i) : SV_Target
{
    float3 N = faceDirection((int)gIblGen.x, i.uv);
    float roughness = gIblGen.y;

    if (roughness <= 0.0)
        return float4(gSrcCube.SampleLevel(gSamp, N, 0).rgb, 1.0);

    float alpha = roughness * roughness;
    float3x3 tbn = basisFrom(N);

    // Solid angle of one source texel, for the mip choice below.
    float srcSize = max(gIblGen.w, 1.0);
    float saTexel = 4.0 * IBL_PI / (6.0 * srcSize * srcSize);

    float3 sum = 0.0;
    float  wsum = 0.0;

    for (uint s = 0u; s < PREFILTER_SAMPLES; ++s)
    {
        float3 h = mul(importanceSampleGGX(hammersley(s, PREFILTER_SAMPLES), alpha), tbn);
        float3 L = reflect(-N, h);
        float NoL = dot(N, L);
        if (NoL <= 0.0) continue;

        // Sampling a mip chosen from the sample density instead of mip 0 is
        // what stops the sun disc - a handful of very bright texels - from
        // coming through the rough mips as a ring of sparkling dots.
        float NoH = saturate(dot(N, h));
        float pdf = D_GGX_IBL(NoH, alpha) * 0.25 + 1e-4;
        float saSample = 1.0 / (float(PREFILTER_SAMPLES) * pdf + 1e-4);
        float mip = 0.5 * log2(saSample / saTexel);

        sum  += gSrcCube.SampleLevel(gSamp, L, max(mip, 0.0)).rgb * NoL;
        wsum += NoL;
    }
    return float4(sum / max(wsum, 1e-4), 1.0);
}

// ------------------------------------------------------------ irradiance ----
// Cosine importance sampling, so the estimator is already E/PI - which is
// exactly the factor the Lambert term wants, and saves a divide per pixel in
// every shader that reads this map.
#define IRRADIANCE_SAMPLES 256u

float4 PSIrradiance(VSOut i) : SV_Target
{
    float3 N = faceDirection((int)gIblGen.x, i.uv);
    float3x3 tbn = basisFrom(N);
    float srcMip = gIblGen.z;

    float3 sum = 0.0;
    for (uint s = 0u; s < IRRADIANCE_SAMPLES; ++s)
    {
        float2 xi = hammersley(s, IRRADIANCE_SAMPLES);
        float phi = 2.0 * IBL_PI * xi.x;
        float cosTheta = sqrt(1.0 - xi.y);          // cosine weighted
        float sinTheta = sqrt(xi.y);
        float3 l = float3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
        sum += gSrcCube.SampleLevel(gSamp, mul(l, tbn), srcMip).rgb;
    }
    return float4(sum / float(IRRADIANCE_SAMPLES), 1.0);
}

// -------------------------------------------------------------- BRDF LUT ----
// Karis' split sum second half: scale and bias for F0, integrated once for
// every (NoV, roughness) pair. Independent of the scene, so this is built at
// startup and never touched again.
#define LUT_SAMPLES 512u

float2 integrateBRDF(float NoV, float roughness)
{
    float3 V = float3(sqrt(1.0 - NoV * NoV), 0.0, NoV);
    float alpha = roughness * roughness;

    float a = 0.0, b = 0.0;
    for (uint s = 0u; s < LUT_SAMPLES; ++s)
    {
        float3 h = importanceSampleGGX(hammersley(s, LUT_SAMPLES), alpha);
        float3 L = 2.0 * dot(V, h) * h - V;
        if (L.z <= 0.0) continue;

        float NoL = saturate(L.z);
        float NoH = saturate(h.z);
        float VoH = saturate(dot(V, h));

        float vis = V_Smith_IBL(NoV, NoL, alpha) * NoL * (4.0 * VoH / max(NoH, 1e-5));
        float fc = pow(1.0 - VoH, 5.0);
        a += (1.0 - fc) * vis;
        b += fc * vis;
    }
    return float2(a, b) / float(LUT_SAMPLES);
}

float4 PSBrdfLut(VSOut i) : SV_Target
{
    // x = NoV, y = roughness. The 0 edge of NoV is grazing and numerically
    // nasty, so it is nudged off the boundary.
    return float4(integrateBRDF(max(i.uv.x, 1e-3), max(i.uv.y, 1e-3)), 0.0, 1.0);
}
