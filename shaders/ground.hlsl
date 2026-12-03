// Ground plane with a procedural, derivative-antialiased grid.
#include "pbr.hlsli"
#include "passes.hlsli"

struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 col  : TEXCOORD2;
    float2 uv   : TEXCOORD3;
    float4 tan  : TEXCOORD4;
};

VSOut VSMain(PMVertex i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.wpos = wp;
    o.nrm  = normalize(mul(float4(i.nrm, 0.0), gWorld).xyz);
    o.col  = i.col;

    // The UVs arrive in the mesh's own metres. gWorld carries a scale for the
    // props, so the tangent frame is transformed unnormalised first and its
    // lengths rescale the UVs - otherwise a box stretched to four metres would
    // show detail four times too large.
    float  hand = i.tan.w < 0.0 ? -1.0 : 1.0;
    float3 bL   = cross(i.nrm, i.tan.xyz) * hand;
    float3 tW   = mul(float4(i.tan.xyz, 0.0), gWorld).xyz;
    float3 bW   = mul(float4(bL, 0.0), gWorld).xyz;
    float  su   = max(length(tW), 1e-6);
    float  sv   = max(length(bW), 1e-6);
    // A unique unwrap is not a length and must not be rescaled: the packed
    // tangent is only unit to within a byte, and half a percent of a 2048
    // atlas is ten texels of somebody else's chart.
    o.uv   = gSurface.x < 0.0 ? i.uv : float2(i.uv.x * su, i.uv.y * sv);
    o.tan  = float4(tW / su, hand);
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

// The same vertex, placed by its instance instead of by gWorld.
VSOut VSInst(PMVertex i, PMInstance inst)
{
    VSOut o;
    float3 wp = instancePoint(inst, i.pos);
    wp = swayPoint(wp, instanceOrigin(inst), gFx.z, gCamPos.w);
    o.wpos = wp;
    o.nrm  = normalize(instanceVector(inst, i.nrm));
    o.col  = i.col * inst.tint.rgb;
    o.uv   = surfaceUv(i.uv, i.nrm, i.tan, instanceBasis(inst));
    float3 tW = instanceVector(inst, i.tan.xyz);
    o.tan  = float4(tW / max(length(tW), 1e-6), i.tan.w < 0.0 ? -1.0 : 1.0);
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

// Antialiased line mask with period `period` and half-width `width` (world units).
float gridMask(float2 p, float period, float width)
{
    float2 q = abs(frac(p / period - 0.5) - 0.5) * period;
    float2 fw = fwidth(p) + 1e-5;
    float2 m = 1.0 - smoothstep(width - fw, width + fw, q);
    return saturate(max(m.x, m.y));
}

float4 shadeStatic(VSOut i, bool front)
{
    float3 N = normalize(i.nrm);
    if (gFx.w > 0.5 && !front) N = -N;
    float2 p = i.wpos.xz;

    // distance based fade so the grid does not alias into noise far away
    float dist = distance(gCamPos.xyz, i.wpos);
    float fadeFine  = saturate(1.0 - (dist - 8.0) / 26.0);
    float fadeCoarse = saturate(1.0 - (dist - 35.0) / 90.0);

    float3 base = i.col;

    // The soft patches and the grid are both stand-ins for a surface: they
    // exist so the eye can read motion and scale across an otherwise blank
    // plane. A photographed surface is the thing they were standing in for,
    // so when one is bound they go.
    if (gSurface.z < 0.5)
    {
        float patch = sin(p.x * 0.11) * sin(p.y * 0.13) * 0.5 + 0.5;
        base *= lerp(0.94, 1.06, patch);

        float fine   = gridMask(p, 1.0,  0.010) * fadeFine * 0.35;
        float coarse = gridMask(p, 10.0, 0.030) * fadeCoarse * 0.55;

        float3 lineCol = float3(0.30, 0.36, 0.34);
        base = lerp(base, lineCol, saturate(fine + coarse) * gTint.a);   // gTint.a: 1 = ground, 0 = props
    }
    base *= gTint.rgb;

    // ---- weather ----------------------------------------------------------
    // Rain ripples: a few overlapping cells so a downpour is a stipple, not
    // a grid of identical rings. Puddles take a harder hit - standing water
    // rings further than a damp pavement.
    float rainAmt = saturate(gAtmos.z) * saturate(gWet.x) * fadeFine;
    if (rainAmt > 0.002)
    {
        float puddle = puddleMask(i.wpos, N);
        float hit = rainAmt * (0.85 + 1.35 * puddle);
        float2 grad = 0.0;
        [unroll] for (int k = 0; k < 3; ++k)
        {
            float scale = 1.7 + (float)k * 0.85;
            float2 cp = p * scale + float2((float)k * 3.1, (float)k * 1.7);
            float2 cell = floor(cp);
            float h = weatherHash(cell + float2((float)k, 2.3));
            float phase = frac(gCamPos.w * (1.15 + 0.22 * (float)k) + h);
            float2 fp = frac(cp) - 0.5;
            float d = length(fp) + 1e-4;
            float ring = sin((d - phase * 0.58) * 40.0) * exp(-d * 8.5) * (1.0 - phase);
            grad += fp / d * ring;
        }
        N = normalize(N + float3(grad.x, 0.0, grad.y) * 0.16 * hit);
    }

    float roughness = gMaterial.x;
    float metallic  = gMaterial.y;
    float ao        = gMaterial.z;

    // A scanned surface, when one is bound, instead of the procedural detail:
    // both perturb the same normal and modulate the same roughness, and
    // running them together would be photographed gravel with invented gravel
    // on top of it.
    if (gSurface.z > 0.5 && gSurface.x < 0.0)
    {
        N = applyUniqueSurface(N, i.tan.xyz, i.tan.w, i.uv, base, roughness, metallic, ao);
    }
    else if (gSurface.z > 0.5)
    {
        N = applySurface(N, i.tan.xyz, i.tan.w, i.uv, i.wpos, base, roughness, metallic, ao);
    }
    else
    {
        // Detail before weather: the wet layer should smooth over the micro
        // relief, not be roughened back up by it.
        N = applyDetail(N, i.tan.xyz, i.tan.w, i.uv,
                        gDetailParams.x, gDetailParams.y, gDetailParams.z, roughness, ao);
    }
    applyWeatherSurface(base, roughness, metallic, N, i.wpos);

    // The wet street mirroring the sky used to be a hand-written Fresnel over
    // skyColour(). It is not needed any more: a low roughness surface picks the
    // sharp mip of the prefiltered environment, and the Fresnel comes out of
    // the BRDF - correctly, including at grazing angles.
    float3 c = shadeSurface(N, i.wpos, base, roughness, metallic, ao, i.clip.xy, 0.0);

    // Emission is added after shading and before fog: a lamp is not lit by the
    // scene, it IS the scene's light, and it still has to sit behind the haze.
    c += base * gDetailParams.w;

    c = applyFog(c, i.wpos);
    return float4(c, packReflect(roughness, metallic));
}

float4 PSMain(VSOut i, bool front : SV_IsFrontFace) : SV_Target
{
    return shadeStatic(i, front);
}

// The prepass already wrote the depth of what survives the cut, so the test can
// run before this shader does - which is the whole saving on a tree's worth of
// overlapping leaves.
[earlydepthstencil]
float4 PSMainCut(VSOut i, bool front : SV_IsFrontFace) : SV_Target
{
    clip(surfaceAlpha(i.uv) - gFx.x);
    return shadeStatic(i, front);
}
